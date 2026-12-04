#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate and convert LUMEN artwork into flash-resident assets.

M1-A tooling. The art agent delivers PNGs plus a manifest; this validates them
against docs/art/M1A_ASSET_SPEC.md and converts them into a binary blob the
firmware links into flash, with a generated header describing what is inside.

WHY IT VALIDATES BEFORE IT CONVERTS

An asset that is one pixel too tall, or that uses 33 palette entries, or whose
transparency key has been anti-aliased into 40 nearly-magenta shades, will
convert "successfully" and then look wrong on hardware - at which point the
owner is debugging a renderer that is working correctly. Every constraint in the
specification is checked here, by name, with the offending coordinate reported.

NO THIRD-PARTY DEPENDENCIES

The project builds without network access and pins everything it uses, so this
reads PNG itself: non-interlaced, 8-bit, colour types 2 (RGB), 6 (RGBA) and
3 (indexed). That is the subset the specification requires the art agent to
deliver, and refusing anything else is a feature - a 16-bit interlaced PNG would
otherwise be silently truncated.

USAGE

    tools/asset_import.py validate   assets/manifest.json
    tools/asset_import.py build      assets/manifest.json --out assets/generated
    tools/asset_import.py inspect    some.png
    tools/asset_import.py self-test
"""

from __future__ import annotations

import argparse
import json
import os
import struct
import sys
import zlib

# --- Constraints from the specification ---------------------------------

LOGICAL_W = 240
LOGICAL_H = 240
PHYSICAL_W = 480
PHYSICAL_H = 480

# RGB565 magenta, the transparency key. Chosen because nothing in a medieval
# village is this colour, so a stray key pixel is visible rather than plausible.
KEY_RGB = (255, 0, 255)

MAX_PALETTE = 256
# Sprites and tiles are indexed into a shared palette; 32 is what the diagnostic
# assets use and what the budget in the specification assumes.
MAX_SPRITE_PALETTE = 32

KIND_BACKGROUND_RGB565 = "background_rgb565"
KIND_BACKGROUND_INDEXED = "background_indexed"
KIND_SPRITE_SHEET = "sprite_sheet"
KIND_TILESET = "tileset"
KIND_OCCLUSION_MASK = "occlusion_mask"
KIND_ANIMATION_OVERLAY = "animation_overlay"

KINDS = (
    KIND_BACKGROUND_RGB565,
    KIND_BACKGROUND_INDEXED,
    KIND_SPRITE_SHEET,
    KIND_TILESET,
    KIND_OCCLUSION_MASK,
    KIND_ANIMATION_OVERLAY,
)

# --- Character facing ----------------------------------------------------
#
# Four directions, in this order, always. The composition is a raised
# three-quarter view with a winding path, so characters move both across and up
# the screen; horizontal-only facing would look wrong the moment one walked
# toward the bridge.
#
# Eight directions was considered and rejected: it doubles the character art for
# a diorama whose paths are mostly one axis at a time, and diagonal movement
# renders perfectly acceptably using the dominant axis.
#
# The order is fixed rather than declared, because a sheet whose columns are in
# a different order than the manifest claims renders a character facing the
# wrong way - and that looks like an art mistake.
DIRECTIONS = ("down", "left", "right", "up")

# Storage formats an animation overlay may request. Indexed is the default and
# what every masked overlay should use: a mask paints only moving pixels, so
# there is no stationary scenery inside it to preserve and a few dozen water
# colours fit a palette comfortably.
#
# RGB565 exists for one specific case - an OPAQUE tile that contains approved
# background pixels. Those pixels must remain byte-identical to the background,
# the background is raw RGB565, and any quantisation changes pixels. The
# approved waterwheel crop holds 2,013 distinct RGB565 colours against an
# indexed ceiling of 256, so for it the two requirements are mutually
# exclusive and raw storage is the only representation that can satisfy them.
OVERLAY_FORMATS = ("indexed", "rgb565")

# Every key the manifest schema understands, per asset entry. Anything else is
# REJECTED rather than ignored: a manifest carrying a field the importer does
# not read builds successfully and silently drops it, which produces firmware
# that looks correct and animates by a rule the manifest does not state. There
# is no failure to find, only an absence. See risk R35.
ENTRY_KEYS = frozenset({
    "name", "kind", "file", "_path",
    "frame_width", "frame_height", "frames",
    "directions", "direction_order", "mirror_left_from_right",
    "foot_anchor", "tile_size", "logical_scale",
    "origin", "opaque", "format", "permitted_change_mask", "background",
    "walk_frame_ms", "walk_cycle_px", "walk_phase_px", "period_ms",
    "palette_limit",
    # E05 vegetation. `deduplicate` stores one copy of each distinct RGB565
    # frame and DERIVES the logical-phase -> runtime-frame sequence from the
    # pixels, so the mapping cannot disagree with the artwork. `rest_hold_ms`
    # extends the cycle's last phase; `phase_offset_ms` shifts the whole cycle.
    "deduplicate", "rest_hold_ms", "phase_offset_ms", "element_class",
})

# What kind of thing an overlay animates. Not an identity label - it selects the
# validation calibration, because a threshold calibrated on water flags correct
# smoke, and one calibrated on smoke flags correct vegetation.
ELEMENT_CLASSES = ("water", "smoke", "vegetation", "mechanism")

# Minimum clear rows above a chimney for smoke to rise through, in AUTHORED
# pixels of that asset. Candidate A's background has about 19 and the suggested
# figure was 20, which is the kind of thing worth checking mechanically rather
# than by eye.
MIN_SMOKE_CLEARANCE = 20

BLOB_MAGIC = b"LUMA"
BLOB_VERSION = 1


class AssetError(Exception):
    """A validation failure, phrased for whoever has to fix the asset."""


# --- Minimal PNG reader --------------------------------------------------


class Png:
    """A decoded PNG: width, height, and 8-bit RGBA pixels."""

    def __init__(self, width: int, height: int, rgba: bytearray,
                 palette: list[tuple[int, int, int, int]] | None,
                 indices: bytearray | None) -> None:
        self.width = width
        self.height = height
        self.rgba = rgba  # 4 bytes per pixel, row-major
        self.palette = palette  # present only for colour type 3
        self.indices = indices  # present only for colour type 3

    def pixel(self, x: int, y: int) -> tuple[int, int, int, int]:
        i = (y * self.width + x) * 4
        return (self.rgba[i], self.rgba[i + 1], self.rgba[i + 2], self.rgba[i + 3])


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def _unfilter(raw: bytes, width: int, height: int, bpp: int) -> bytearray:
    stride = width * bpp
    out = bytearray(stride * height)
    pos = 0
    for y in range(height):
        if pos >= len(raw):
            raise AssetError("PNG data ends early: the file is truncated")
        ftype = raw[pos]
        pos += 1
        line = raw[pos:pos + stride]
        if len(line) != stride:
            raise AssetError("PNG data ends early: the file is truncated")
        pos += stride
        base = y * stride
        prev = base - stride
        if ftype == 0:
            out[base:base + stride] = line
        elif ftype == 1:
            for i in range(stride):
                left = out[base + i - bpp] if i >= bpp else 0
                out[base + i] = (line[i] + left) & 0xFF
        elif ftype == 2:
            for i in range(stride):
                up = out[prev + i] if y > 0 else 0
                out[base + i] = (line[i] + up) & 0xFF
        elif ftype == 3:
            for i in range(stride):
                left = out[base + i - bpp] if i >= bpp else 0
                up = out[prev + i] if y > 0 else 0
                out[base + i] = (line[i] + ((left + up) >> 1)) & 0xFF
        elif ftype == 4:
            for i in range(stride):
                left = out[base + i - bpp] if i >= bpp else 0
                up = out[prev + i] if y > 0 else 0
                ul = out[prev + i - bpp] if (y > 0 and i >= bpp) else 0
                out[base + i] = (line[i] + _paeth(left, up, ul)) & 0xFF
        else:
            raise AssetError(f"PNG uses filter type {ftype}, which is not valid")
    return out


def read_png(path: str) -> Png:
    with open(path, "rb") as fh:
        data = fh.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise AssetError(f"{path} is not a PNG file")

    pos = 8
    width = height = 0
    depth = ctype = interlace = 0
    idat = bytearray()
    plte: list[tuple[int, int, int]] = []
    trns_index: set[int] = set()

    while pos + 8 <= len(data):
        (length,) = struct.unpack_from(">I", data, pos)
        ctag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length  # length + tag + body + crc

        if ctag == b"IHDR":
            width, height, depth, ctype, _comp, _filt, interlace = struct.unpack(
                ">IIBBBBB", body)
        elif ctag == b"PLTE":
            plte = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif ctag == b"tRNS":
            if ctype == 3:
                trns_index = {i for i, a in enumerate(body) if a == 0}
        elif ctag == b"IDAT":
            idat += body
        elif ctag == b"IEND":
            break

    if width == 0 or height == 0:
        raise AssetError(f"{path} has no IHDR, or zero dimensions")
    if depth != 8:
        raise AssetError(
            f"{path} is {depth}-bit. The specification requires 8 bits per channel")
    if interlace != 0:
        raise AssetError(f"{path} is interlaced. Save it without interlacing")
    # Colour types 0 and 4 (greyscale, greyscale+alpha) are accepted because a
    # permitted-change mask is naturally greyscale - an image-editing tool
    # exporting a 1-bit black/white mask will write type 0, and refusing it
    # would make the mask the one asset the pipeline could not read.
    if ctype not in (0, 2, 3, 4, 6):
        raise AssetError(
            f"{path} has PNG colour type {ctype}. Use greyscale, RGB, RGBA or "
            f"indexed")

    bpp = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    raw = _unfilter(zlib.decompress(bytes(idat)), width, height, bpp)

    rgba = bytearray(width * height * 4)
    indices = bytearray(width * height) if ctype == 3 else None
    pal_rgba: list[tuple[int, int, int, int]] | None = None

    if ctype == 3:
        if not plte:
            raise AssetError(f"{path} is indexed but has no palette")
        pal_rgba = [(r, g, b, 0 if i in trns_index else 255)
                    for i, (r, g, b) in enumerate(plte)]
        for i in range(width * height):
            idx = raw[i]
            if idx >= len(plte):
                raise AssetError(
                    f"{path} references palette entry {idx} but the palette has "
                    f"{len(plte)}")
            assert indices is not None
            indices[i] = idx
            r, g, b, a = pal_rgba[idx]
            rgba[i * 4:i * 4 + 4] = bytes((r, g, b, a))
    elif ctype in (0, 4):
        # Grey replicated across all three channels, so a mask reads the same
        # through pixel()[0] as any other image would.
        for i in range(width * height):
            src = i * bpp
            g = raw[src]
            a = raw[src + 1] if ctype == 4 else 255
            rgba[i * 4:i * 4 + 4] = bytes((g, g, g, a))
    else:
        for i in range(width * height):
            src = i * bpp
            r, g, b = raw[src], raw[src + 1], raw[src + 2]
            a = raw[src + 3] if bpp == 4 else 255
            rgba[i * 4:i * 4 + 4] = bytes((r, g, b, a))

    return Png(width, height, rgba, pal_rgba, indices)


def write_png(path: str, width: int, height: int,
              pixels: list[tuple[int, int, int, int]]) -> None:
    """Write an RGBA PNG. Used only by the self-test to make fixtures."""
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter type 0
        for x in range(width):
            raw += bytes(pixels[y * width + x])

    def chunk(tag: bytes, body: bytes) -> bytes:
        return (struct.pack(">I", len(body)) + tag + body
                + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF))

    with open(path, "wb") as fh:
        fh.write(b"\x89PNG\r\n\x1a\n")
        fh.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)))
        fh.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        fh.write(chunk(b"IEND", b""))


# --- Conversion ----------------------------------------------------------


def to_rgb565(r: int, g: int, b: int) -> int:
    """Truncating conversion, matching engine/include/lumen/color.h exactly."""
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def quantise_palette(png: Png, limit: int) -> tuple[list[int], bytearray]:
    """Map an image onto an indexed palette of RGB565 values.

    Entry 0 is always the transparency key. Fails rather than quantising if the
    image needs more than `limit` distinct colours: silently merging an artist's
    colours is not this tool's decision to make.
    """
    key = to_rgb565(*KEY_RGB)
    order: list[int] = [key]
    seen = {key: 0}
    indices = bytearray(png.width * png.height)

    for y in range(png.height):
        for x in range(png.width):
            r, g, b, a = png.pixel(x, y)
            value = key if a == 0 else to_rgb565(r, g, b)
            if value not in seen:
                if len(order) >= limit:
                    raise AssetError(
                        f"more than {limit} distinct colours (including the "
                        f"transparency key); first excess colour at ({x}, {y}) "
                        f"= #{r:02X}{g:02X}{b:02X}. Reduce the palette or raise "
                        f"the limit deliberately")
                seen[value] = len(order)
                order.append(value)
            indices[y * png.width + x] = seen[value]
    return order, indices


# --- Validation ----------------------------------------------------------


def _require(cond: bool, message: str) -> None:
    if not cond:
        raise AssetError(message)


def validate_asset(entry: dict, png: Png, root: str) -> list[str]:
    """Check one asset against the specification. Returns advisory notes."""
    notes: list[str] = []
    kind = entry["kind"]
    name = entry["name"]
    w, h = png.width, png.height

    if kind == KIND_BACKGROUND_RGB565:
        _require((w, h) == (PHYSICAL_W, PHYSICAL_H),
                 f"{name}: a native background must be exactly "
                 f"{PHYSICAL_W}x{PHYSICAL_H}, got {w}x{h}")
        opaque = all(png.pixel(x, y)[3] == 255 for y in range(0, h, 7)
                     for x in range(0, w, 7))
        _require(opaque, f"{name}: a background must be fully opaque")

    elif kind == KIND_BACKGROUND_INDEXED:
        _require((w, h) in ((LOGICAL_W, LOGICAL_H), (PHYSICAL_W, PHYSICAL_H)),
                 f"{name}: an indexed background must be {LOGICAL_W}x{LOGICAL_H} "
                 f"or {PHYSICAL_W}x{PHYSICAL_H}, got {w}x{h}")

    elif kind == KIND_SPRITE_SHEET:
        fw = int(entry["frame_width"])
        fh = int(entry["frame_height"])
        frames = int(entry["frames"])
        dirs = int(entry.get("directions", 1))
        mirror = bool(entry.get("mirror_left_from_right", False))
        _require(fw > 0 and fh > 0 and frames > 0,
                 f"{name}: frame_width, frame_height and frames must be positive")
        _require(dirs in (1, 3, 4),
                 f"{name}: directions must be 1, 3 or 4, got {dirs}. Four is the "
                 f"supported set {DIRECTIONS}; three means left is mirrored from "
                 f"right; one means the character has a single facing")
        _require(not mirror or dirs == 3,
                 f"{name}: mirror_left_from_right only applies to a 3-direction "
                 f"sheet")
        _require(dirs != 3 or mirror,
                 f"{name}: a 3-direction sheet must set "
                 f"mirror_left_from_right: true and omit the LEFT column; the "
                 f"order is then {DIRECTIONS[0]}, {DIRECTIONS[2]}, {DIRECTIONS[3]}")
        order = entry.get("direction_order")
        if order is not None:
            expected = ([DIRECTIONS[0], DIRECTIONS[2], DIRECTIONS[3]] if dirs == 3
                        else list(DIRECTIONS[:dirs]))
            _require(list(order) == expected,
                     f"{name}: direction_order must be {expected}; the column "
                     f"order is fixed, and a sheet whose columns disagree with it "
                     f"renders a character facing the wrong way")
        # Directions across, animation frames down. A 1-direction sheet is the
        # single-column layout the M0 diagnostic sprites use, unchanged.
        _require(w == fw * dirs,
                 f"{name}: sheet width {w} must be frame_width x directions "
                 f"= {fw * dirs} - directions run ACROSS, frames run DOWN")
        _require(h == fh * frames,
                 f"{name}: sheet height {h} must be frame_height x frames "
                 f"= {fh * frames}")
        anchor = entry.get("foot_anchor")
        _require(isinstance(anchor, list) and len(anchor) == 2,
                 f"{name}: foot_anchor must be [x, y] in frame coordinates")
        ax, ay = int(anchor[0]), int(anchor[1])
        _require(0 <= ax < fw and 0 <= ay < fh,
                 f"{name}: foot_anchor ({ax}, {ay}) is outside the "
                 f"{fw}x{fh} frame")
        # The anchor should sit on the character's lowest drawn row, or the
        # renderer's depth sort will order characters by the wrong number.
        lowest = -1
        for y in range(fh):
            if any(png.pixel(x, y)[3] != 0 for x in range(fw)):
                lowest = y
        if lowest >= 0 and ay < lowest:
            notes.append(
                f"{name}: foot_anchor y={ay} is above the lowest drawn row "
                f"{lowest} in frame 0. Depth sorting uses the anchor, so the "
                f"character may sort in front of scenery it should be behind")

    elif kind == KIND_TILESET:
        ts = int(entry["tile_size"])
        _require(ts > 0, f"{name}: tile_size must be positive")
        _require(w % ts == 0 and h % ts == 0,
                 f"{name}: {w}x{h} is not a whole number of {ts}x{ts} tiles")

    elif kind == KIND_ANIMATION_OVERLAY:
        fw = int(entry["frame_width"])
        fh = int(entry["frame_height"])
        frames = int(entry["frames"])
        origin = entry.get("origin")
        _require(fw > 0 and fh > 0 and frames >= 2,
                 f"{name}: frame_width, frame_height must be positive and frames "
                 f"must be at least 2 - a one-phase animation is a static asset")
        _require(w == fw,
                 f"{name}: overlay width {w} must equal frame_width {fw} - phases "
                 f"are stacked vertically, one column")
        _require(h == fh * frames,
                 f"{name}: overlay height {h} must be frame_height x frames "
                 f"= {fh * frames}")
        _require(isinstance(origin, list) and len(origin) == 2,
                 f"{name}: origin must be [x, y] - where the overlay sits on the "
                 f"background, in that background's authored coordinates")
        ox, oy = int(origin[0]), int(origin[1])
        _require(ox >= 0 and oy >= 0,
                 f"{name}: origin ({ox}, {oy}) must be non-negative")
        scale = int(entry.get("logical_scale", 1))
        canvas_w = LOGICAL_W if scale == 2 else PHYSICAL_W
        canvas_h = LOGICAL_H if scale == 2 else PHYSICAL_H
        _require(ox + fw <= canvas_w and oy + fh <= canvas_h,
                 f"{name}: the overlay at origin ({ox}, {oy}) sized {fw}x{fh} "
                 f"runs off a {canvas_w}x{canvas_h} canvas")
        # Water is opaque inside its rectangle; smoke is not. Declaring it is
        # what tells the renderer whether to skip transparent pixels.
        _require("opaque" in entry,
                 f"{name}: set \"opaque\": true for water (fills its rectangle) "
                 f"or false for smoke and other overlays with transparency")
        if entry["opaque"]:
            sampled_clear = sum(1 for y in range(0, h, 5) for x in range(0, w, 5)
                                if png.pixel(x, y)[3] == 0)
            _require(sampled_clear == 0,
                     f"{name}: declared opaque but has transparent pixels")

        fmt = entry.get("format", "indexed")
        _require(fmt in OVERLAY_FORMATS,
                 f"{name}: format {fmt!r} must be one of {OVERLAY_FORMATS}")
        # Rejecting unsupported combinations rather than accepting and mangling
        # them. A non-opaque RGB565 overlay would need per-pixel key comparison
        # in the renderer, which nothing requires yet - so it is refused with a
        # reason instead of silently rendering its key colour.
        _require(fmt == "indexed" or entry["opaque"],
                 f"{name}: format \"rgb565\" requires \"opaque\": true. A masked "
                 f"overlay stores indexed pixels with palette entry 0 as the "
                 f"transparency key; raw RGB565 has no key channel and the "
                 f"renderer has no key-comparison path for it")

        if "period_ms" in entry:
            pm = int(entry["period_ms"])
            _require(20 <= pm <= 10000,
                     f"{name}: period_ms {pm} must be between 20 and 10000. One "
                     f"phase shorter than a frame period cannot be seen, and one "
                     f"longer than ten seconds is not an animation")

        cls = entry.get("element_class")
        if cls is not None:
            _require(cls in ELEMENT_CLASSES,
                     f"{name}: element_class {cls!r} must be one of "
                     f"{ELEMENT_CLASSES}")

        if "rest_hold_ms" in entry:
            rh = int(entry["rest_hold_ms"])
            _require(0 <= rh <= 60000,
                     f"{name}: rest_hold_ms {rh} must be between 0 and 60000")
            _require("period_ms" in entry,
                     f"{name}: rest_hold_ms needs period_ms - a hold is defined "
                     f"as time beyond the last phase's own duration")
        if "phase_offset_ms" in entry:
            po = int(entry["phase_offset_ms"])
            _require(0 <= po <= 60000,
                     f"{name}: phase_offset_ms {po} must be between 0 and 60000")
        if entry.get("deduplicate"):
            _require(fmt == "rgb565",
                     f"{name}: deduplicate needs format \"rgb565\". Deduplication "
                     f"compares frames in the RUNTIME representation, and an "
                     f"indexed frame's identity depends on a palette built from "
                     f"the whole atlas")
            _require(frames >= 2,
                     f"{name}: deduplicate needs at least two frames")

        notes += _validate_permitted_change(entry, png, root, fw, fh, frames,
                                            ox, oy, name)
        if cls == "vegetation":
            notes += _validate_rest_frames(entry, png, root, fw, fh, frames,
                                           ox, oy, name)

    elif kind == KIND_OCCLUSION_MASK:
        _require((w, h) == (PHYSICAL_W, PHYSICAL_H),
                 f"{name}: an occlusion mask must be {PHYSICAL_W}x{PHYSICAL_H}, "
                 f"got {w}x{h}")
        for y in range(0, h, 3):
            for x in range(0, w, 3):
                r, g, b, a = png.pixel(x, y)
                _require(a == 0 or (r, g, b) in ((0, 0, 0), (255, 255, 255)),
                         f"{name}: occlusion masks must be black, white or fully "
                         f"transparent; ({x}, {y}) is #{r:02X}{g:02X}{b:02X}")
    else:
        raise AssetError(f"{name}: unknown kind {kind!r}; expected one of "
                         f"{', '.join(KINDS)}")

    # A nearly-key colour is almost always an anti-aliased edge against the key,
    # and it will show up on the panel as a magenta fringe.
    near = 0
    for y in range(0, h, 2):
        for x in range(0, w, 2):
            r, g, b, a = png.pixel(x, y)
            if a == 0:
                continue
            if r > 200 and b > 200 and g < 60 and (r, g, b) != KEY_RGB:
                near += 1
    if near:
        notes.append(
            f"{name}: {near} sampled pixels are nearly the magenta transparency "
            f"key. That is usually anti-aliasing against the key colour and will "
            f"show as a magenta fringe. Export with hard-edged transparency")

    _require(os.path.realpath(entry["_path"]).startswith(os.path.realpath(root)),
             f"{name}: source path escapes the manifest directory")
    return notes


# --- Manifest ------------------------------------------------------------

MANIFEST_SCHEMA = """{
  "schema": 1,
  "candidate": "A" | "B" | "C",
  "palette_limit": 32,                  // optional, sprites and tilesets
  "assets": [
    {
      "name": "cottage_bg",             // identifier: [a-z0-9_]+
      "kind": "background_rgb565",      // see KINDS
      "file": "candidate_b/cottage_bg.png",
      "frame_width": 16,                // sprite_sheet only
      "frame_height": 24,               // sprite_sheet only
      "frames": 4,                      // sprite_sheet only
      "foot_anchor": [8, 23],           // sprite_sheet only
      "tile_size": 16,                  // tileset only
      "logical_scale": 1                // 1 = native, 2 = 2x integer scaling
    }
  ]
}"""


# --- Animation regions ---------------------------------------------------
#
# Replaces preliminary_regions.json, which held estimates. These are AUTHORED
# coordinates the art agent is accountable for, validated here and emitted into
# the generated header so M1-C consumes numbers rather than guesses.

def _validate_permitted_change(entry: dict, png: "Png", root: str,
                               fw: int, fh: int, frames: int,
                               ox: int, oy: int, name: str) -> list[str]:
    """Prove that an overlay changes nothing outside its permitted-change mask.

    THE CHECK THIS REPLACES, AND WHY IT WAS NOT ENOUGH

    An earlier proposal compared animation phases against EACH OTHER and
    reported the pixels that differ. That cannot detect a region that is wrong
    in the same way in every frame: if all sixteen tiles render the stonework
    two shades darker than the background, every phase agrees with every other
    phase, the diff is empty - and the error is plainly visible on the panel as
    a rectangle of slightly wrong stone that never moves.

    So each frame is compared against the AUTHORITATIVE BACKGROUND, in the
    runtime representation (RGB565), bounded by an explicit mask of pixels the
    artwork is permitted to change. Outside that mask, every pixel of every
    frame must be identical to the background underneath it, or the import
    fails.

    The mask is also the asset's own statement of its moving footprint, which
    is why the ACTUAL footprint is reported separately: the difference between
    the two is how much of the mask was never needed.
    """
    notes: list[str] = []
    mask_file = entry.get("permitted_change_mask")
    if mask_file is None:
        return ["{}: no permitted_change_mask. Stationary pixels inside the "
                "overlay rectangle are unverified, so nothing prevents the "
                "artwork from altering approved background scenery".format(name)]

    bg_file = entry.get("background")
    _require(bg_file is not None,
             f"{name}: permitted_change_mask needs \"background\" naming the "
             f"authoritative background to compare against")

    mask_path = os.path.join(root, mask_file)
    bg_path = os.path.join(root, bg_file)
    for label, path in (("permitted_change_mask", mask_path), ("background", bg_path)):
        _require(os.path.isfile(path), f"{name}: {label} references missing file {path}")

    mask = read_png(mask_path)
    bg = read_png(bg_path)

    _require((mask.width, mask.height) == (fw, fh),
             f"{name}: permitted_change_mask is {mask.width}x{mask.height} but the "
             f"frame is {fw}x{fh}. The mask covers ONE frame, not the atlas")
    _require(ox + fw <= bg.width and oy + fh <= bg.height,
             f"{name}: the overlay at origin ({ox}, {oy}) sized {fw}x{fh} runs "
             f"outside the {bg.width}x{bg.height} background")

    permitted = [[mask.pixel(x, y)[0] >= 128 for x in range(fw)] for y in range(fh)]
    n_permitted = sum(sum(row) for row in permitted)
    _require(n_permitted > 0,
             f"{name}: permitted_change_mask is entirely black, so no pixel may "
             f"change and the animation cannot animate")

    bg565 = [[to_rgb565(*bg.pixel(ox + x, oy + y)[:3]) for x in range(fw)]
             for y in range(fh)]

    changed = [[False] * fw for _ in range(fh)]
    violations = 0
    first: tuple[int, int, int, int, int] | None = None
    for f in range(frames):
        base = f * fh
        for y in range(fh):
            row_bg = bg565[y]
            row_ch = changed[y]
            row_ok = permitted[y]
            for x in range(fw):
                c = to_rgb565(*png.pixel(x, base + y)[:3])
                if c != row_bg[x]:
                    row_ch[x] = True
                    if not row_ok[x]:
                        violations += 1
                        if first is None:
                            first = (f, x, y, c, row_bg[x])
    if violations:
        assert first is not None
        f, x, y, got, want = first
        _require(False,
                 f"{name}: {violations} pixel(s) outside the permitted-change "
                 f"mask differ from the background. First: frame {f} at "
                 f"({x}, {y}) - which is background ({ox + x}, {oy + y}) - is "
                 f"0x{got:04X} but the background there is 0x{want:04X}. "
                 f"Stationary scenery inside an animation tile must be "
                 f"byte-identical to the approved background")

    n_changed = sum(sum(row) for row in changed)
    xs = [x for y in range(fh) for x in range(fw) if changed[y][x]]
    ys = [y for y in range(fh) for x in range(fw) if changed[y][x]]
    if n_changed == 0:
        notes.append(f"{name}: no pixel differs from the background in any frame. "
                     f"The animation is identical to the still scene")
    else:
        bbox = [min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1]
        notes.append(
            f"{name}: moving footprint {n_changed} px, bbox within the frame "
            f"{bbox}, against a permitted mask of {n_permitted} px - "
            f"{n_permitted - n_changed} permitted pixels never change")
    return notes


def _validate_rest_frames(entry: dict, png: "Png", root: str,
                          fw: int, fh: int, frames: int,
                          ox: int, oy: int, name: str) -> list[str]:
    """Prove a vegetation element starts and ends at the approved background.

    WHY THIS IS STRONGER THAN THE PERMITTED-CHANGE CHECK, AND WHY ONLY HERE

    _validate_permitted_change() proves every frame equals the background
    OUTSIDE a mask. This proves two particular frames equal the background
    EVERYWHERE, inside the mask as well.

    Water and smoke cannot satisfy it and must not be asked to: they have no
    resting state, so frame 0 is a motion phase and disabling an element has to
    restore the background rather than draw frame 0. Vegetation does rest, and
    that changes what can be proven:

      - the scene at rest IS the approved artwork, pixel for pixel, not "very
        close to" it;
      - the cycle's last phase returns to exactly where it started, so a sway
        cannot leave a residue however many times it repeats;
      - turning the element off and drawing its resting frame are the same
        image, so restoration is exact by construction rather than by care.

    It also underwrites the renderer's cheapest property: if the resting frame
    is the background, a resting element contributes nothing at all.
    """
    notes: list[str] = []
    bg_file = entry.get("background")
    _require(bg_file is not None,
             f"{name}: element_class \"vegetation\" needs \"background\" naming "
             f"the authoritative background its resting frame must match")
    bg_path = os.path.join(root, bg_file)
    _require(os.path.isfile(bg_path),
             f"{name}: background references missing file {bg_path}")
    bg = read_png(bg_path)

    bg565 = [[to_rgb565(*bg.pixel(ox + x, oy + y)[:3]) for x in range(fw)]
             for y in range(fh)]

    for label, f in (("resting frame 0", 0), ("final phase", frames - 1)):
        base = f * fh
        diff = 0
        first: tuple[int, int, int, int] | None = None
        for y in range(fh):
            row = bg565[y]
            for x in range(fw):
                c = to_rgb565(*png.pixel(x, base + y)[:3])
                if c != row[x]:
                    diff += 1
                    if first is None:
                        first = (x, y, c, row[x])
        if diff:
            assert first is not None
            x, y, got, want = first
            _require(False,
                     f"{name}: {label} (frame {f}) differs from the approved "
                     f"background in {diff} pixel(s). First at ({x}, {y}) - "
                     f"background ({ox + x}, {oy + y}) - is 0x{got:04X} but the "
                     f"background there is 0x{want:04X}. Vegetation must rest at "
                     f"the approved artwork exactly: it is what makes return-to-"
                     f"rest residue-free and restoration exact")
    notes.append(f"{name}: resting frame 0 and final phase {frames - 1} are both "
                 f"byte-identical to the approved background over the whole "
                 f"{fw}x{fh} rectangle")
    return notes


def dedup_rgb565_frames(png: "Png", fw: int, fh: int,
                        frames: int) -> tuple[list[int], list[int]]:
    """Map source frames onto distinct RGB565 frames, deterministically.

    Returns (keep, sequence): `keep` lists the source frame indices retained, in
    first-occurrence order, and `sequence[i]` is the index into `keep` that
    source frame i resolves to.

    DETERMINISM IS THE REQUIREMENT, not compression. First-occurrence order
    means the mapping is a pure function of the atlas, so two builds of the same
    artwork produce the same blob, the same table and the same checksum - and
    frame 0 stays frame 0, which the resting-frame proof depends on.

    Comparison is in RGB565, the runtime representation, because two source
    pixels that differ in RGB888 and convert to the same RGB565 value ARE the
    same frame on this panel. Comparing in RGB888 would keep frames the hardware
    cannot distinguish.
    """
    seen: dict[tuple, int] = {}
    keep: list[int] = []
    sequence: list[int] = []
    for f in range(frames):
        base = f * fh
        key = tuple(to_rgb565(*png.pixel(x, base + y)[:3])
                    for y in range(fh) for x in range(fw))
        if key not in seen:
            seen[key] = len(keep)
            keep.append(f)
        sequence.append(seen[key])
    return keep, sequence


REGION_KINDS = ("water", "smoke", "walkable", "occlusion", "animated")


def validate_regions(manifest: dict) -> list[str]:
    """Check the regions block. Returns advisory notes."""
    notes: list[str] = []
    regions = manifest.get("regions")
    if regions is None:
        return ["no regions block: animation areas are undefined, so water, "
                "smoke and character routes cannot be implemented"]

    _require(isinstance(regions, dict),
             "manifest: 'regions' must be an object keyed by region kind")
    for key in regions:
        _require(key in REGION_KINDS,
                 f"manifest: unknown region kind {key!r}; expected one of "
                 f"{', '.join(REGION_KINDS)}")

    scale = int(manifest.get("region_scale", 1))
    _require(scale in (1, 2),
             "manifest: region_scale must be 1 (regions in 480x480 physical "
             "coordinates) or 2 (regions in 240x240 logical coordinates)")
    canvas_w = LOGICAL_W if scale == 2 else PHYSICAL_W
    canvas_h = LOGICAL_H if scale == 2 else PHYSICAL_H

    def check_rect(label: str, rect) -> tuple[int, int, int, int]:
        _require(isinstance(rect, list) and len(rect) == 4,
                 f"manifest: {label} rect must be [x, y, w, h]")
        x, y, rw, rh = (int(v) for v in rect)
        _require(rw > 0 and rh > 0, f"manifest: {label} has a non-positive size")
        _require(x >= 0 and y >= 0 and x + rw <= canvas_w and y + rh <= canvas_h,
                 f"manifest: {label} [{x}, {y}, {rw}, {rh}] runs outside the "
                 f"{canvas_w}x{canvas_h} region canvas")
        return x, y, rw, rh

    for i, r in enumerate(regions.get("water", [])):
        label = f"water[{i}] ({r.get('name', 'unnamed')})"
        _x, _y, rw, rh = check_rect(label, r.get("rect"))
        area = rw * rh
        # A water rectangle covering a large share of the canvas almost
        # certainly contains stationary scenery, which would then be redrawn
        # every phase change and appear to shimmer. The preliminary estimates
        # had exactly this problem.
        if area > (canvas_w * canvas_h) // 6:
            notes.append(
                f"{label} covers {100.0 * area / (canvas_w * canvas_h):.1f}% of "
                f"the canvas. Water rectangles should be tight: anything inside "
                f"one is recomposed on every phase change, so stationary "
                f"scenery caught in it will appear to move")
        _require("name" in r, f"manifest: {label} needs a 'name'")

    for i, r in enumerate(regions.get("smoke", [])):
        label = f"smoke[{i}] ({r.get('name', 'unnamed')})"
        _x, y, _rw, rh = check_rect(label, r.get("rect"))
        _require("name" in r, f"manifest: {label} needs a 'name'")
        clearance = int(r.get("clear_rows", rh))
        _require(clearance > 0, f"manifest: {label} clear_rows must be positive")
        if clearance < MIN_SMOKE_CLEARANCE:
            notes.append(
                f"{label} declares {clearance} clear rows above the chimney "
                f"against a minimum of {MIN_SMOKE_CLEARANCE}. Smoke will either "
                f"be cut off or overlap scenery")
        _require(y >= 0, f"manifest: {label} starts above the canvas")

    for i, r in enumerate(regions.get("walkable", [])):
        label = f"walkable[{i}] ({r.get('name', 'unnamed')})"
        pts = r.get("polyline")
        _require(isinstance(pts, list) and len(pts) >= 2,
                 f"manifest: {label} needs a polyline of at least two points")
        for j, pt in enumerate(pts):
            _require(isinstance(pt, list) and len(pt) == 2,
                     f"manifest: {label} point {j} must be [x, y]")
            px, py = int(pt[0]), int(pt[1])
            _require(0 <= px < canvas_w and 0 <= py < canvas_h,
                     f"manifest: {label} point {j} ({px}, {py}) is outside the "
                     f"{canvas_w}x{canvas_h} region canvas")
        width = int(r.get("width", 0))
        _require(width > 0, f"manifest: {label} needs a positive 'width'")
        # A route narrower than a character is a route the character cannot
        # stay on, which reads as the character walking through scenery.
        min_width = 16 if scale == 2 else 32
        if width < min_width:
            notes.append(
                f"{label} is {width} wide against a character roughly "
                f"{min_width} across at this scale. Characters will overlap the "
                f"scenery either side")
        # Segments must be axis-aligned or the renderer has to interpolate a
        # diagonal, which four-direction facing cannot express cleanly.
        for j in range(len(pts) - 1):
            ax, ay = int(pts[j][0]), int(pts[j][1])
            bx, by = int(pts[j + 1][0]), int(pts[j + 1][1])
            if ax != bx and ay != by:
                notes.append(
                    f"{label} segment {j} is diagonal ({ax},{ay})->({bx},{by}). "
                    f"With four-direction facing it will render using the "
                    f"dominant axis, which may look like sliding")

    for i, r in enumerate(regions.get("occlusion", [])):
        check_rect(f"occlusion[{i}]", r.get("rect"))

    return notes


def load_manifest(path: str) -> tuple[dict, str]:
    with open(path, "r", encoding="utf-8") as fh:
        manifest = json.load(fh)
    root = os.path.dirname(os.path.abspath(path)) or "."

    _require(manifest.get("schema") == 1,
             "manifest: 'schema' must be 1")
    _require(manifest.get("candidate") in ("A", "B", "C"),
             "manifest: 'candidate' must be \"A\", \"B\" or \"C\"")
    assets = manifest.get("assets")
    _require(isinstance(assets, list) and assets,
             "manifest: 'assets' must be a non-empty list")

    if "regions" in manifest or "region_scale" in manifest:
        validate_regions(manifest)

    names = set()
    for entry in assets:
        for field in ("name", "kind", "file"):
            _require(field in entry, f"manifest: an asset is missing '{field}'")
        name = entry["name"]
        _require(name.replace("_", "").isalnum() and name.islower(),
                 f"manifest: asset name {name!r} must be lowercase "
                 f"alphanumeric with underscores")
        _require(name not in names, f"manifest: duplicate asset name {name!r}")
        names.add(name)
        _require(entry["kind"] in KINDS,
                 f"manifest: {name} has unknown kind {entry['kind']!r}")
        # Rejected, not ignored. A field the importer does not read would
        # otherwise build successfully and be silently dropped - no failure to
        # find, only an absence. Risk R35.
        unknown = sorted(set(entry) - ENTRY_KEYS)
        _require(not unknown,
                 f"manifest: {name} has unknown key(s) {', '.join(unknown)}. "
                 f"Accepted keys: {', '.join(sorted(ENTRY_KEYS - {'_path'}))}")
        scale = int(entry.get("logical_scale", 1))
        _require(scale in (1, 2),
                 f"manifest: {name} logical_scale must be 1 or 2")
        entry["_path"] = os.path.join(root, entry["file"])
        _require(os.path.isfile(entry["_path"]),
                 f"manifest: {name} references missing file {entry['file']}")
    return manifest, root


# --- Blob and header emission -------------------------------------------


def build(manifest: dict, root: str, out_dir: str) -> dict:
    """Convert every asset and write the blob plus the generated header."""
    os.makedirs(out_dir, exist_ok=True)
    limit = int(manifest.get("palette_limit", MAX_SPRITE_PALETTE))
    _require(2 <= limit <= MAX_PALETTE,
             f"manifest: palette_limit {limit} must be between 2 and {MAX_PALETTE}")

    blob = bytearray()
    records: list[dict] = []
    notes: list[str] = []
    header_bytes = len(BLOB_MAGIC) + 4  # magic + version + count

    for entry in manifest["assets"]:
        png = read_png(entry["_path"])
        notes += validate_asset(entry, png, root)
        kind = entry["kind"]
        # Two different positions, and conflating them understates every size by
        # the header length: `start` is where the payload begins inside the blob
        # body, `offset` is where it begins in the LINKED SYMBOL, header
        # included, so the firmware indexes it directly with no arithmetic.
        start = len(blob)
        offset = header_bytes + start

        if kind == KIND_BACKGROUND_RGB565:
            for y in range(png.height):
                for x in range(png.width):
                    r, g, b, _ = png.pixel(x, y)
                    blob += struct.pack("<H", to_rgb565(r, g, b))
            payload = {"format": "rgb565", "palette": []}

        elif kind == KIND_OCCLUSION_MASK:
            # One bit per pixel, packed little-endian within each byte: 1 means
            # "foreground occludes a character here".
            bits = bytearray((png.width * png.height + 7) // 8)
            for y in range(png.height):
                for x in range(png.width):
                    r, _g, _b, a = png.pixel(x, y)
                    if a != 0 and r < 128:
                        i = y * png.width + x
                        bits[i >> 3] |= 1 << (i & 7)
            blob += bits
            payload = {"format": "bitmask", "palette": []}

        elif (kind == KIND_ANIMATION_OVERLAY
              and entry.get("format", "indexed") == "rgb565"):
            # Raw, truncating, deterministic - the same conversion color.h
            # performs, so a stationary pixel stored here equals the same pixel
            # stored in an rgb565 background. That equality is the whole point:
            # see _validate_permitted_change().
            fw_e = int(entry.get("frame_width", png.width))
            fh_e = int(entry.get("frame_height", png.height))
            n_src = int(entry.get("frames", 1))
            if entry.get("deduplicate"):
                keep, sequence = dedup_rgb565_frames(png, fw_e, fh_e, n_src)
                for f in keep:
                    base = f * fh_e
                    for y in range(fh_e):
                        for x in range(fw_e):
                            r, g, b, _ = png.pixel(x, base + y)
                            blob += struct.pack("<H", to_rgb565(r, g, b))
                saved = (n_src - len(keep)) * fw_e * fh_e * 2
                notes.append(
                    f'{entry["name"]}: {n_src} source frames -> '
                    f'{len(keep)} distinct runtime frames, sequence length '
                    f'{len(sequence)}, {saved} B saved '
                    f'({100.0 * saved / (n_src * fw_e * fh_e * 2):.1f}%); '
                    f'mapping {sequence}')
                payload = {"format": "rgb565", "palette": [],
                           "_dedup": {"keep": keep, "sequence": sequence}}
            else:
                for y in range(png.height):
                    for x in range(png.width):
                        r, g, b, _ = png.pixel(x, y)
                        blob += struct.pack("<H", to_rgb565(r, g, b))
                payload = {"format": "rgb565", "palette": []}

        else:
            palette, indices = quantise_palette(png, limit)
            blob += indices
            payload = {"format": "indexed8", "palette": palette}

        while len(blob) % 4:
            blob.append(0)

        dedup = payload.pop("_dedup", None)
        src_frames = int(entry.get("frames", 1))
        # `frames` means FRAMES IN THE BLOB, because that is what indexes the
        # atlas at run time. With deduplication the source count survives
        # separately as `source_frames` - conflating them would make the
        # renderer read past the payload.
        run_frames = len(dedup["keep"]) if dedup else src_frames
        atlas_h = (len(dedup["keep"]) * int(entry.get("frame_height", png.height))
                   if dedup else png.height)

        records.append({
            "name": entry["name"],
            "kind": kind,
            "width": png.width,
            "height": atlas_h,
            "offset": offset,
            "bytes": len(blob) - start,
            "logical_scale": int(entry.get("logical_scale", 1)),
            "frame_width": int(entry.get("frame_width", png.width)),
            "frame_height": int(entry.get("frame_height", png.height)),
            "frames": run_frames,
            "source_frames": src_frames,
            "sequence": dedup["sequence"] if dedup else [],
            "rest_hold_ms": int(entry.get("rest_hold_ms", 0)),
            "phase_offset_ms": int(entry.get("phase_offset_ms", 0)),
            "element_class": entry.get("element_class", ""),
            "directions": int(entry.get("directions", 1)),
            "mirror_left_from_right": bool(entry.get("mirror_left_from_right", False)),
            "origin": entry.get("origin", [0, 0]),
            "opaque": bool(entry.get("opaque", True)),
            "period_ms": int(entry.get("period_ms", 0)),
            "foot_anchor": entry.get("foot_anchor", [0, 0]),
            "tile_size": int(entry.get("tile_size", 0)),
            **payload,
        })

    header = BLOB_MAGIC + struct.pack("<HH", BLOB_VERSION, len(records))
    assert len(header) == header_bytes, "blob header size changed; fix the offsets"
    blob_path = os.path.join(out_dir, "assets.bin")
    with open(blob_path, "wb") as fh:
        fh.write(header)
        fh.write(bytes(blob))

    index = {
        "schema": 1,
        "candidate": manifest["candidate"],
        "regions": manifest.get("regions", {}),
        "region_scale": int(manifest.get("region_scale", 1)),
        "blob": os.path.basename(blob_path),
        "blob_bytes": len(header) + len(blob),
        "header_bytes": len(header),
        "palette_limit": limit,
        "assets": records,
    }
    with open(os.path.join(out_dir, "assets.json"), "w", encoding="utf-8") as fh:
        json.dump(index, fh, indent=2)
        fh.write("\n")

    _write_header(os.path.join(out_dir, "assets_generated.h"), index)
    _write_incbin(os.path.join(out_dir, "assets_blob.S"), blob_path,
                  _candidate_suffix(index))
    index["_notes"] = notes
    return index


def _candidate_suffix(index: dict) -> str:
    """Lowercase candidate letter, used in symbol and namespace names.

    Without this, three candidate blobs linked into one firmware would each
    define `lumen_asset_blob` and each declare `kEntries` in the same
    namespace - a link error at best and the wrong artwork at worst.
    """
    return str(index["candidate"]).lower()


def _sym(name: str) -> str:
    """An asset name as a C++ identifier fragment: e05_willow -> E05Willow."""
    return name.title().replace("_", "")


def _write_header(path: str, index: dict) -> None:
    suffix = _candidate_suffix(index)
    lines = [
        "// SPDX-License-Identifier: MIT",
        "// GENERATED by tools/asset_import.py. Do not edit.",
        "//",
        "// The pixel data lives in assets.bin, linked into flash through",
        "// assets_blob.S and addressed by offset from the blob symbol. Nothing",
        "// here allocates: every array is a flash offset and a size.",
        f"#ifndef LUMEN_ASSETS_GENERATED_{suffix.upper()}_H",
        f"#define LUMEN_ASSETS_GENERATED_{suffix.upper()}_H",
        "",
        "#include <cstdint>",
        "",
        f'extern "C" const unsigned char lumen_asset_blob_{suffix}[];',
        "",
        "namespace lumen {",
        "namespace assets {",
        f"namespace candidate_{suffix} {{",
        "",
        f"constexpr const unsigned char* kBlob = lumen_asset_blob_{suffix};",
        "",
        f'constexpr char kCandidate = \'{index["candidate"]}\';',
        f'constexpr std::uint32_t kBlobBytes = {index["blob_bytes"]}u;',
        f'constexpr std::uint32_t kBlobHeaderBytes = {index["header_bytes"]}u;',
        "",
        "struct Entry {",
        "    const char* name;",
        "    std::uint32_t offset;   // byte offset into kBlob, header INCLUDED",
        "    std::uint32_t bytes;",
        "    std::uint16_t width;",
        "    std::uint16_t height;",
        "    std::uint16_t frame_width;",
        "    std::uint16_t frame_height;",
        "    std::uint16_t frames;",
        "    std::uint16_t anchor_x;",
        "    std::uint16_t anchor_y;",
        "    std::uint8_t logical_scale;",
        "    std::uint8_t tile_size;",
        "    std::uint8_t directions;     // 1, 3 (left mirrored) or 4",
        "    std::uint8_t mirror_left;    // left is the mirror of right",
        "    std::uint16_t origin_x;      // overlays: where it sits on the background",
        "    std::uint16_t origin_y;",
        "    std::uint8_t opaque;         // overlays: fills its rectangle",
        "    std::uint8_t is_rgb565;      // 1 = raw RGB565 payload, 0 = indexed8",
        "    std::uint16_t period_ms;     // overlays: phase duration, 0 if unset",
        "    // E05: five quantities that are one thing for water and smoke.",
        "    // `frames` above is the RUNTIME count - frames present in the blob.",
        "    std::uint16_t source_frames;    // frames the artwork was authored as",
        "    std::uint16_t steps;            // logical phases; 0 = identity mapping",
        "    std::uint16_t rest_hold_ms;     // extra hold on the last phase",
        "    std::uint16_t phase_offset_ms;  // shifts this element's cycle",
        "    const std::uint8_t* sequence;   // logical phase -> runtime frame",
        "};",
        "",
    ]
    # Sequence tables come before kEntries because the entries point at them.
    for a in index["assets"]:
        if a.get("sequence"):
            vals = ", ".join(str(v) for v in a["sequence"])
            lines.append(
                f'constexpr std::uint8_t k{_sym(a["name"])}Sequence[] = {{{vals}}};')
    if any(a.get("sequence") for a in index["assets"]):
        lines.append("")
    lines += [
        f'constexpr int kEntryCount = {len(index["assets"])};',
        "constexpr Entry kEntries[kEntryCount] = {",
    ]
    for a in index["assets"]:
        anchor = a["foot_anchor"]
        origin = a.get("origin", [0, 0])
        lines.append(
            f'    {{"{a["name"]}", {a["offset"]}u, {a["bytes"]}u, '
            f'{a["width"]}, {a["height"]}, {a["frame_width"]}, '
            f'{a["frame_height"]}, {a["frames"]}, {anchor[0]}, {anchor[1]}, '
            f'{a["logical_scale"]}, {a["tile_size"]}, {a.get("directions", 1)}, '
            f'{1 if a.get("mirror_left_from_right") else 0}, '
            f'{origin[0]}, {origin[1]}, '
            f'{1 if a.get("opaque", True) else 0}, '
            f'{1 if a.get("format") == "rgb565" else 0}, '
            f'{a.get("period_ms", 0)}, '
            f'{a.get("source_frames", a["frames"])}, '
            f'{len(a.get("sequence") or [])}, '
            f'{a.get("rest_hold_ms", 0)}, '
            f'{a.get("phase_offset_ms", 0)}, '
            f'{("k" + _sym(a["name"]) + "Sequence") if a.get("sequence") else "nullptr"}}},')
    lines += ["};", ""]

    for a in index["assets"]:
        if a["palette"]:
            lines.append(
                f'constexpr int k{_sym(a["name"])}PaletteSize '
                f'= {len(a["palette"])};')
            vals = ", ".join(f"0x{v:04X}" for v in a["palette"])
            lines.append(
                f'constexpr std::uint16_t k{_sym(a["name"])}'
                f"Palette[] = {{{vals}}};")
            lines.append("")

    regions = index.get("regions") or {}
    if regions:
        lines += [
            "// Animation regions, authored and validated. Coordinates are in the",
            f"// region canvas: scale {index.get('region_scale', 1)} means"
            f" {'240x240 logical' if index.get('region_scale', 1) == 2 else '480x480 physical'}.",
            "struct Region { const char* name; std::uint16_t x, y, w, h; };",
            "",
        ]
        for kind in ("water", "smoke", "occlusion"):
            items = regions.get(kind, [])
            cname = kind.title()
            lines.append(f"constexpr int k{cname}RegionCount = {len(items)};")
            if items:
                lines.append(f"constexpr Region k{cname}Regions[k{cname}RegionCount] = {{")
                for r in items:
                    x, y, w_, h_ = (int(v) for v in r["rect"])
                    lines.append(f'    {{"{r.get("name", kind)}", {x}, {y}, {w_}, {h_}}},')
                lines.append("};")
            lines.append("")
        walk = regions.get("walkable", [])
        lines.append(f"constexpr int kWalkableRouteCount = {len(walk)};")
        for i, r in enumerate(walk):
            pts = r["polyline"]
            lines.append(f"constexpr int kWalkableRoute{i}PointCount = {len(pts)};")
            vals = ", ".join(f"{{{int(px)}, {int(py)}}}" for px, py in pts)
            lines.append(
                f"constexpr std::uint16_t kWalkableRoute{i}"
                f"[kWalkableRoute{i}PointCount][2] = {{{vals}}};")
            lines.append(f"constexpr std::uint16_t kWalkableRoute{i}Width = "
                         f"{int(r.get('width', 0))};")
        lines.append("")

    lines += [
        f"}}  // namespace candidate_{suffix}",
        "}  // namespace assets",
        "}  // namespace lumen",
        "",
        f"#endif  // LUMEN_ASSETS_GENERATED_{suffix.upper()}_H",
        "",
    ]
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines))


def _write_incbin(path: str, blob_path: str, suffix: str = "") -> None:
    rel = os.path.basename(blob_path)
    sym = f"lumen_asset_blob_{suffix}" if suffix else "lumen_asset_blob"
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(f"""/* SPDX-License-Identifier: MIT
 * GENERATED by tools/asset_import.py. Do not edit.
 *
 * Links assets.bin into flash as .rodata. .incbin is used rather than a C array
 * because a 460,800-byte background emitted as source literals is ~2.7 MB of
 * text that the compiler then has to parse - this is one assembler directive
 * and costs nothing.
 */
    .section .rodata.{sym}, "a"
    .balign 4
    .global {sym}
{sym}:
    .incbin "{rel}"
    .global {sym}_end
{sym}_end:
    .balign 4
""")


# --- Reporting -----------------------------------------------------------


def budget_report(index: dict) -> str:
    rows = [f"candidate {index['candidate']}: {len(index['assets'])} assets, "
            f"{index['blob_bytes']:,} bytes of flash", ""]
    rows.append(f"  {'asset':<24}{'kind':<22}{'size':>12}{'bytes':>12}")
    for a in index["assets"]:
        rows.append(f"  {a['name']:<24}{a['kind']:<22}"
                    f"{a['width']}x{a['height']:>7}{a['bytes']:>12,}")
    total = index["blob_bytes"]
    # 16 MB flash, with the M0 firmware occupying ~119 KB.
    rows += ["",
             f"  flash total          16,777,216",
             f"  assets               {total:>12,}  ({100.0 * total / 16777216:.2f}%)",
             "",
             "  SRAM cost of these assets: 0 bytes. They are read from flash in",
             "  place; only the 11,520-byte staging band is involved in drawing."]
    return "\n".join(rows)


# --- Conversion cross-check ---------------------------------------------


def expand565(value: int) -> tuple[int, int, int]:
    """RGB565 back to 8-bit by bit replication, as a panel effectively shows it.

    Replication, not shifting: 0x1F must become 0xFF, not 0xF8. Matches
    expand5()/expand6() in engine/include/lumen/color.h.
    """
    r5 = (value >> 11) & 0x1F
    g6 = (value >> 5) & 0x3F
    b5 = value & 0x1F
    return ((r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2))


def compare(src_path: str, sim_path: str, scale: int = 1) -> int:
    """Compare our RGB565 conversion of `src` against someone else's simulation.

    Answers one question: does the artwork the owner approved in a preview match
    the bytes this importer will actually put in flash? A simulation produced
    with different rounding would look right on a monitor and subtly wrong on
    the panel, and nobody would know which to trust.
    """
    src = read_png(src_path)
    sim = read_png(sim_path)

    if (src.width * scale, src.height * scale) != (sim.width, sim.height):
        raise AssetError(
            f"size mismatch: {src_path} is {src.width}x{src.height} at {scale}x "
            f"= {src.width * scale}x{src.height * scale}, but {sim_path} is "
            f"{sim.width}x{sim.height}")

    diff = 0
    worst = 0
    worst_at = (0, 0)
    for y in range(sim.height):
        for x in range(sim.width):
            sr, sg, sb, _ = src.pixel(x // scale, y // scale)
            ours = expand565(to_rgb565(sr, sg, sb))
            theirs = sim.pixel(x, y)[:3]
            if ours != theirs:
                diff += 1
                delta = max(abs(a - b) for a, b in zip(ours, theirs))
                if delta > worst:
                    worst = delta
                    worst_at = (x, y)

    total = sim.width * sim.height
    print(f"compared {total:,} pixels at {scale}x")
    print(f"  identical           : {total - diff:,} ({100.0 * (total - diff) / total:.4f}%)")
    print(f"  differing           : {diff:,}")
    if diff:
        x, y = worst_at
        sr, sg, sb, _ = src.pixel(x // scale, y // scale)
        ours = expand565(to_rgb565(sr, sg, sb))
        theirs = sim.pixel(x, y)[:3]
        print(f"  worst channel delta : {worst} at ({x}, {y})")
        print(f"    source   #{sr:02X}{sg:02X}{sb:02X}")
        print(f"    ours     #{ours[0]:02X}{ours[1]:02X}{ours[2]:02X}")
        print(f"    theirs   #{theirs[0]:02X}{theirs[1]:02X}{theirs[2]:02X}")
        if worst <= 8:
            print("  verdict: IMMATERIAL - within one RGB565 step; the two differ")
            print("           only in how they expand 5/6-bit values back to 8 bits")
        else:
            print("  verdict: MATERIAL - more than one quantisation step apart")
    else:
        print("  verdict: IDENTICAL")
    return 0


# --- Self-test -----------------------------------------------------------


def self_test() -> int:
    """Round-trip the tool against synthetic fixtures.

    The fixtures are flat colour fields and checkerboards generated here. They
    are TEST DATA, not artwork, and not a substitute for the art agent's
    deliverables - they exist so this tool's own arithmetic is verified.
    """
    import tempfile

    failures: list[str] = []

    def check(cond: bool, what: str) -> None:
        if cond:
            print(f"  ok    {what}")
        else:
            print(f"  FAIL  {what}")
            failures.append(what)

    def expect_error(fn, fragment: str, what: str) -> None:
        try:
            fn()
        except AssetError as exc:
            check(fragment in str(exc), f"{what} (reported: {str(exc)[:60]})")
        else:
            check(False, f"{what} - no error raised")

    with tempfile.TemporaryDirectory() as tmp:
        # RGB565 conversion matches the engine's truncating formula.
        check(to_rgb565(255, 255, 255) == 0xFFFF, "white converts to 0xFFFF")
        check(to_rgb565(0, 0, 0) == 0x0000, "black converts to 0x0000")
        check(to_rgb565(255, 0, 0) == 0xF800, "red converts to 0xF800")
        check(to_rgb565(0, 255, 0) == 0x07E0, "green converts to 0x07E0")
        check(to_rgb565(0, 0, 255) == 0x001F, "blue converts to 0x001F")
        check(to_rgb565(8, 4, 8) == to_rgb565(15, 7, 15),
              "truncation discards the low bits, as the engine does")

        # PNG round-trip, including a filter the writer does not use.
        px = [(x * 8 % 256, y * 8 % 256, 128, 255 if (x + y) % 2 else 0)
              for y in range(16) for x in range(16)]
        p = os.path.join(tmp, "rt.png")
        write_png(p, 16, 16, px)
        img = read_png(p)
        check((img.width, img.height) == (16, 16), "PNG round-trip preserves size")
        check(all(img.pixel(x, y) == px[y * 16 + x] for y in range(16)
                  for x in range(16)), "PNG round-trip preserves every pixel")

        # A background must be exactly 480x480 and opaque.
        bg = os.path.join(tmp, "bg.png")
        write_png(bg, PHYSICAL_W, PHYSICAL_H,
                  [(40, 90, 40, 255)] * (PHYSICAL_W * PHYSICAL_H))
        entry = {"name": "bg", "kind": KIND_BACKGROUND_RGB565, "file": "bg.png",
                 "_path": bg}
        notes = validate_asset(entry, read_png(bg), tmp)
        check(notes == [], "a conforming 480x480 opaque background validates")

        small = os.path.join(tmp, "small.png")
        write_png(small, 479, 480, [(0, 0, 0, 255)] * (479 * 480))
        expect_error(
            lambda: validate_asset(
                {"name": "small", "kind": KIND_BACKGROUND_RGB565,
                 "file": "small.png", "_path": small}, read_png(small), tmp),
            "must be exactly 480x480", "a background one pixel narrow is rejected")

        clear = os.path.join(tmp, "clear.png")
        write_png(clear, PHYSICAL_W, PHYSICAL_H,
                  [(0, 0, 0, 0)] * (PHYSICAL_W * PHYSICAL_H))
        expect_error(
            lambda: validate_asset(
                {"name": "clear", "kind": KIND_BACKGROUND_RGB565,
                 "file": "clear.png", "_path": clear}, read_png(clear), tmp),
            "fully opaque", "a transparent background is rejected")

        # Sprite sheet geometry and the foot anchor.
        sheet = os.path.join(tmp, "sheet.png")
        frames, fr_w, fr_h = 4, 16, 24
        sp = []
        for y in range(fr_h * frames):
            for x in range(fr_w):
                inside = 4 <= x < 12 and (y % fr_h) >= 4
                sp.append((200, 150, 100, 255) if inside else (0, 0, 0, 0))
        write_png(sheet, fr_w, fr_h * frames, sp)
        good = {"name": "villager", "kind": KIND_SPRITE_SHEET, "file": "sheet.png",
                "frame_width": fr_w, "frame_height": fr_h, "frames": frames,
                "foot_anchor": [8, 23], "_path": sheet}
        check(validate_asset(good, read_png(sheet), tmp) == [],
              "a conforming sprite sheet validates")

        bad = dict(good, frames=3)
        expect_error(lambda: validate_asset(bad, read_png(sheet), tmp),
                     "must be frame_height x frames",
                     "a sheet whose height disagrees with the frame count is rejected")

        high = dict(good, foot_anchor=[8, 2])
        notes = validate_asset(high, read_png(sheet), tmp)
        check(any("foot_anchor" in n for n in notes),
              "an anchor above the lowest drawn row is flagged")

        off = dict(good, foot_anchor=[99, 1])
        expect_error(lambda: validate_asset(off, read_png(sheet), tmp),
                     "outside the", "an anchor outside the frame is rejected")

        # Palette limit.
        many = os.path.join(tmp, "many.png")
        write_png(many, 32, 32,
                  [((x * 8) % 256, (y * 8) % 256, 0, 255)
                   for y in range(32) for x in range(32)])
        expect_error(lambda: quantise_palette(read_png(many), 8),
                     "more than 8 distinct colours",
                     "exceeding the palette limit is rejected, not quantised")

        pal, idx = quantise_palette(read_png(sheet), 32)
        check(pal[0] == to_rgb565(*KEY_RGB), "palette entry 0 is the transparency key")
        check(idx[0] == 0, "a transparent pixel indexes the key")
        check(len(pal) == 2, "the fixture needs exactly two palette entries")

        # Near-key colours are flagged.
        fringe = os.path.join(tmp, "fringe.png")
        write_png(fringe, 16, 16, [(250, 20, 250, 255)] * 256)
        notes = validate_asset(
            {"name": "fringe", "kind": KIND_TILESET, "file": "fringe.png",
             "tile_size": 16, "_path": fringe}, read_png(fringe), tmp)
        check(any("transparency key" in n for n in notes),
              "a nearly-magenta fill is flagged as probable anti-aliasing")

        # Occlusion mask.
        mask = os.path.join(tmp, "mask.png")
        write_png(mask, PHYSICAL_W, PHYSICAL_H,
                  [(0, 0, 0, 255) if (x // 8) % 2 else (255, 255, 255, 255)
                   for y in range(PHYSICAL_H) for x in range(PHYSICAL_W)])
        check(validate_asset(
            {"name": "occ", "kind": KIND_OCCLUSION_MASK, "file": "mask.png",
             "_path": mask}, read_png(mask), tmp) == [],
            "a black-and-white occlusion mask validates")

        coloured = os.path.join(tmp, "coloured.png")
        write_png(coloured, PHYSICAL_W, PHYSICAL_H,
                  [(10, 200, 10, 255)] * (PHYSICAL_W * PHYSICAL_H))
        expect_error(
            lambda: validate_asset(
                {"name": "occ2", "kind": KIND_OCCLUSION_MASK,
                 "file": "coloured.png", "_path": coloured},
                read_png(coloured), tmp),
            "black, white or fully", "a coloured occlusion mask is rejected")

        # End-to-end build, and the blob layout.
        man = {"schema": 1, "candidate": "B", "palette_limit": 32,
               "assets": [
                   {"name": "bg", "kind": KIND_BACKGROUND_RGB565, "file": "bg.png"},
                   {"name": "villager", "kind": KIND_SPRITE_SHEET,
                    "file": "sheet.png", "frame_width": fr_w, "frame_height": fr_h,
                    "frames": frames, "foot_anchor": [8, 23]},
               ]}
        man_path = os.path.join(tmp, "manifest.json")
        with open(man_path, "w", encoding="utf-8") as fh:
            json.dump(man, fh)
        loaded, root = load_manifest(man_path)
        out = os.path.join(tmp, "generated")
        index = build(loaded, root, out)

        expected_bg = PHYSICAL_W * PHYSICAL_H * 2
        bg_rec = next(a for a in index["assets"] if a["name"] == "bg")
        sp_rec = next(a for a in index["assets"] if a["name"] == "villager")
        check(bg_rec["bytes"] == expected_bg,
              f"the background occupies {expected_bg:,} bytes of flash")
        check(sp_rec["bytes"] == fr_w * fr_h * frames,
              "the sprite sheet occupies one byte per pixel")
        check(bg_rec["offset"] == index["header_bytes"],
              "the first asset's offset includes the blob header")
        check(sp_rec["offset"] % 4 == 0, "every asset is 4-byte aligned")
        check(os.path.isfile(os.path.join(out, "assets.bin")), "assets.bin written")
        check(os.path.isfile(os.path.join(out, "assets_generated.h")),
              "assets_generated.h written")
        check(os.path.isfile(os.path.join(out, "assets_blob.S")),
              "assets_blob.S written")

        with open(os.path.join(out, "assets.bin"), "rb") as fh:
            raw = fh.read()
        check(raw[:4] == BLOB_MAGIC, "the blob carries its magic")
        check(len(raw) == index["blob_bytes"],
              "the recorded blob size matches the file")
        # The background's first pixel must be the colour that went in.
        first = struct.unpack_from("<H", raw, bg_rec["offset"])[0]
        check(first == to_rgb565(40, 90, 40),
              "the background's first pixel survives conversion")

        hdr = open(os.path.join(out, "assets_generated.h"), encoding="utf-8").read()
        check("kEntryCount = 2" in hdr, "the header declares both entries")
        check("lumen_asset_blob" in hdr, "the header references the blob symbol")

        # Manifest validation.
        for bad_man, fragment, what in (
            ({"schema": 2, "candidate": "A", "assets": [{}]}, "'schema' must be 1",
             "an unknown schema version is rejected"),
            ({"schema": 1, "candidate": "D", "assets": [{}]}, "must be",
             "an unknown candidate is rejected"),
            ({"schema": 1, "candidate": "A", "assets": []}, "non-empty",
             "an empty asset list is rejected"),
            ({"schema": 1, "candidate": "A",
              "assets": [{"name": "Bad Name", "kind": KIND_TILESET,
                          "file": "sheet.png"}]}, "lowercase",
             "a non-conforming asset name is rejected"),
            ({"schema": 1, "candidate": "B",
              "assets": [{"name": "typo", "kind": KIND_TILESET, "file": "sheet.png",
                          "tile_size": 8, "walk_phase_pix": [1, 2]}]},
             "unknown key",
             "an unknown manifest key is REJECTED, not silently dropped"),
            ({"schema": 1, "candidate": "A",
              "assets": [{"name": "dup", "kind": KIND_TILESET, "file": "sheet.png"},
                         {"name": "dup", "kind": KIND_TILESET,
                          "file": "sheet.png"}]}, "duplicate",
             "a duplicate asset name is rejected"),
            ({"schema": 1, "candidate": "A",
              "assets": [{"name": "missing", "kind": KIND_TILESET,
                          "file": "nope.png"}]}, "missing file",
             "a missing source file is rejected"),
        ):
            bp = os.path.join(tmp, "bad.json")
            with open(bp, "w", encoding="utf-8") as fh:
                json.dump(bad_man, fh)
            expect_error(lambda path=bp: load_manifest(path), fragment, what)

        # --- Character facing and sheet layout ------------------------
        # Four directions across, frames down.
        dirs4 = os.path.join(tmp, "dirs4.png")
        d_px = []
        for y in range(fr_h * frames):
            for x in range(fr_w * 4):
                inside = (x % fr_w) >= 4 and (y % fr_h) >= 4
                d_px.append((180, 140, 90, 255) if inside else (0, 0, 0, 0))
        write_png(dirs4, fr_w * 4, fr_h * frames, d_px)
        base4 = {"name": "walker", "kind": KIND_SPRITE_SHEET, "file": "dirs4.png",
                 "frame_width": fr_w, "frame_height": fr_h, "frames": frames,
                 "directions": 4, "foot_anchor": [8, 23], "_path": dirs4}
        check(validate_asset(base4, read_png(dirs4), tmp) == [],
              "a four-direction sheet validates")

        check(DIRECTIONS == ("down", "left", "right", "up"),
              "the direction order is down, left, right, up")

        expect_error(
            lambda: validate_asset(dict(base4, directions=2), read_png(dirs4), tmp),
            "directions must be 1, 3 or 4", "two directions is rejected")

        expect_error(
            lambda: validate_asset(dict(base4, directions=3), read_png(dirs4), tmp),
            "must set", "a three-direction sheet without the mirror flag is rejected")

        expect_error(
            lambda: validate_asset(
                dict(base4, direction_order=["up", "down", "left", "right"]),
                read_png(dirs4), tmp),
            "direction_order must be", "a shuffled direction_order is rejected")

        # A four-direction sheet whose width is that of a single column.
        expect_error(
            lambda: validate_asset(
                dict(good, directions=4), read_png(sheet), tmp),
            "directions run ACROSS",
            "a four-direction sheet with one column of width is rejected")

        # The single-direction layout the M0 diagnostic sprites use still works.
        check(validate_asset(good, read_png(sheet), tmp) == [],
              "the original single-direction layout still validates")

        # --- Animation overlays (water phases, smoke) -----------------
        water = os.path.join(tmp, "water.png")
        phases, ww, wh = 4, 64, 32
        write_png(water, ww, wh * phases,
                  [(30, 90, 160, 255)] * (ww * wh * phases))
        wbase = {"name": "millpond", "kind": KIND_ANIMATION_OVERLAY,
                 "file": "water.png", "frame_width": ww, "frame_height": wh,
                 "frames": phases, "origin": [100, 300], "opaque": True,
                 "_path": water}
        wnotes = validate_asset(wbase, read_png(water), tmp)
        check(all("permitted_change_mask" in n for n in wnotes),
              "an opaque four-phase water overlay validates, with only the "
              "missing-mask note")
        check(any("permitted_change_mask" in n for n in wnotes),
              "an overlay with no permitted-change mask is flagged as unverified")

        # --- format combinations -------------------------------------
        check(validate_asset(dict(wbase, format="rgb565"),
                             read_png(water), tmp) is not None,
              "an opaque rgb565 overlay is accepted")
        expect_error(
            lambda: validate_asset(dict(wbase, format="argb"), read_png(water), tmp),
            "must be one of", "an unknown overlay format is rejected")
        expect_error(
            lambda: validate_asset(dict(wbase, format="rgb565", opaque=False),
                                   read_png(water), tmp),
            "requires", "a non-opaque rgb565 overlay is rejected")
        expect_error(
            lambda: validate_asset(dict(wbase, period_ms=5), read_png(water), tmp),
            "period_ms", "an absurdly short period is rejected")
        check(validate_asset(dict(wbase, period_ms=150),
                             read_png(water), tmp) is not None,
              "a sane period_ms is accepted")

        # --- permitted-change mask: the five negative cases ----------
        # A 40x30 background; a 20x10 overlay at (4, 6) with 3 frames.
        bgw, bgh = 40, 30
        mfw, mfh, mfr = 20, 10, 3
        mox, moy = 4, 6
        bgpath = os.path.join(tmp, "pc_bg.png")
        bgpx = [(((x * 7) % 251), ((y * 11) % 251), ((x + y) % 251), 255)
                for y in range(bgh) for x in range(bgw)]
        write_png(bgpath, bgw, bgh, bgpx)
        bgat = lambda x, y: bgpx[y * bgw + x]

        # Mask: the left half of the frame may change.
        mpath = os.path.join(tmp, "pc_mask.png")
        write_png(mpath, mfw, mfh,
                  [((255, 255, 255, 255) if x < mfw // 2 else (0, 0, 0, 255))
                   for y in range(mfh) for x in range(mfw)])

        def atlas(mutate=None, path="pc_atlas.png"):
            """Frames that equal the background, optionally mutated."""
            px = []
            for f in range(mfr):
                for y in range(mfh):
                    for x in range(mfw):
                        c = bgat(mox + x, moy + y)
                        if mutate is not None:
                            c = mutate(f, x, y, c)
                        px.append(c)
            fp = os.path.join(tmp, path)
            write_png(fp, mfw, mfh * mfr, px)
            return fp

        def pc_entry(apath, **kw):
            e = {"name": "wheel", "kind": KIND_ANIMATION_OVERLAY,
                 "file": os.path.basename(apath), "frame_width": mfw,
                 "frame_height": mfh, "frames": mfr, "origin": [mox, moy],
                 "opaque": True, "format": "rgb565",
                 "permitted_change_mask": "pc_mask.png",
                 "background": "pc_bg.png", "_path": apath}
            e.update(kw)
            return e

        # Baseline: identical to the background everywhere -> passes, and the
        # footprint report says nothing moves.
        clean = atlas()
        n = validate_asset(pc_entry(clean), read_png(clean), tmp)
        check(any("no pixel differs" in x for x in n),
              "an overlay identical to the background reports an empty footprint")

        # Permitted change inside the mask -> passes.
        inside = atlas(lambda f, x, y, c: (0, 0, 0, 255) if x < 3 else c, "pc_in.png")
        n = validate_asset(pc_entry(inside), read_png(inside), tmp)
        check(any("moving footprint" in x for x in n),
              "a change inside the permitted mask passes and is reported")

        # (1) a stationary pixel changed in ONE frame
        one = atlas(lambda f, x, y, c: (0, 0, 0, 255)
                    if (f == 1 and x == mfw - 1 and y == 0) else c, "pc_one.png")
        expect_error(lambda: validate_asset(pc_entry(one), read_png(one), tmp),
                     "outside the permitted-change mask",
                     "a stationary pixel changed in ONE frame is rejected")

        # (2) a stationary pixel changed IDENTICALLY IN EVERY FRAME - the case a
        #     phase-to-phase diff cannot see at all
        allf = atlas(lambda f, x, y, c: (0, 0, 0, 255)
                     if (x == mfw - 1 and y == 0) else c, "pc_all.png")
        expect_error(lambda: validate_asset(pc_entry(allf), read_png(allf), tmp),
                     "outside the permitted-change mask",
                     "a stationary pixel changed in EVERY frame is rejected - the "
                     "case a phase diff cannot detect")

        # (3) an incorrectly positioned tile: the artwork is right, the origin is
        #     wrong, so every stationary pixel lands on the wrong background pixel
        expect_error(
            lambda: validate_asset(pc_entry(clean, origin=[mox + 1, moy]),
                                   read_png(clean), tmp),
            "outside the permitted-change mask",
            "an incorrectly positioned animation tile is rejected")

        # (4) invalid mask dimensions
        badmask = os.path.join(tmp, "pc_badmask.png")
        write_png(badmask, mfw, mfh * mfr,
                  [(255, 255, 255, 255)] * (mfw * mfh * mfr))
        expect_error(
            lambda: validate_asset(
                pc_entry(clean, permitted_change_mask="pc_badmask.png"),
                read_png(clean), tmp),
            "covers ONE frame", "a mask sized like the atlas is rejected")

        # (5) invalid atlas dimensions
        shortatlas = os.path.join(tmp, "pc_short.png")
        write_png(shortatlas, mfw, mfh * (mfr - 1),
                  [(0, 0, 0, 255)] * (mfw * mfh * (mfr - 1)))
        expect_error(
            lambda: validate_asset(pc_entry(shortatlas), read_png(shortatlas), tmp),
            "overlay height", "an atlas with too few frames is rejected")

        # An all-black mask forbids every change, so nothing can animate.
        blackmask = os.path.join(tmp, "pc_black.png")
        write_png(blackmask, mfw, mfh, [(0, 0, 0, 255)] * (mfw * mfh))
        expect_error(
            lambda: validate_asset(
                pc_entry(clean, permitted_change_mask="pc_black.png"),
                read_png(clean), tmp),
            "entirely black", "an all-black permitted-change mask is rejected")

        expect_error(
            lambda: validate_asset(
                {k: v for k, v in pc_entry(clean).items() if k != "background"},
                read_png(clean), tmp),
            "background", "a mask without a declared background is rejected")

        # --- greyscale PNG support, which the mask needs --------------
        grey = os.path.join(tmp, "grey.png")
        import zlib as _z, struct as _s
        rawg = bytearray()
        for y in range(4):
            rawg.append(0)
            for x in range(4):
                rawg.append(0 if (x + y) % 2 else 255)
        def _ck(tag, body):
            return (_s.pack(">I", len(body)) + tag + body
                    + _s.pack(">I", _z.crc32(tag + body) & 0xFFFFFFFF))
        with open(grey, "wb") as gh:
            gh.write(b"\x89PNG\r\n\x1a\n")
            gh.write(_ck(b"IHDR", _s.pack(">IIBBBBB", 4, 4, 8, 0, 0, 0, 0)))
            gh.write(_ck(b"IDAT", _z.compress(bytes(rawg), 9)))
            gh.write(_ck(b"IEND", b""))
        gp = read_png(grey)
        check((gp.width, gp.height) == (4, 4) and gp.pixel(1, 0)[:3] == (0, 0, 0)
              and gp.pixel(0, 0)[:3] == (255, 255, 255),
              "a greyscale PNG is decoded, with grey replicated across channels")

        expect_error(
            lambda: validate_asset(
                {k: v for k, v in wbase.items() if k != "origin"},
                read_png(water), tmp),
            "origin must be", "an overlay without an origin is rejected")

        expect_error(
            lambda: validate_asset(
                {k: v for k, v in wbase.items() if k != "opaque"},
                read_png(water), tmp),
            "opaque", "an overlay that does not declare opacity is rejected")

        expect_error(
            lambda: validate_asset(dict(wbase, frames=1), read_png(water), tmp),
            "at least 2", "a single-phase overlay is rejected")

        expect_error(
            lambda: validate_asset(dict(wbase, origin=[460, 460]),
                                   read_png(water), tmp),
            "runs off", "an overlay running off the canvas is rejected")

        smoke_png = os.path.join(tmp, "smoke.png")
        write_png(smoke_png, 24, 40 * 4,
                  [(255, 255, 255, 0)] * (24 * 40 * 4))
        expect_error(
            lambda: validate_asset(
                {"name": "smoke", "kind": KIND_ANIMATION_OVERLAY,
                 "file": "smoke.png", "frame_width": 24, "frame_height": 40,
                 "frames": 4, "origin": [50, 20], "opaque": True,
                 "_path": smoke_png}, read_png(smoke_png), tmp),
            "declared opaque", "an overlay declared opaque with holes is rejected")

        # --- Animation regions ----------------------------------------
        good_regions = {
            "schema": 1, "candidate": "B", "region_scale": 1,
            "regions": {
                "water": [{"name": "millpond", "rect": [120, 300, 160, 90]}],
                "smoke": [{"name": "chimney", "rect": [200, 60, 24, 40],
                           "clear_rows": 40}],
                "walkable": [{"name": "path", "width": 40,
                              "polyline": [[60, 400], [240, 400], [240, 300]]}],
                "occlusion": [{"rect": [0, 380, 100, 100]}],
            },
        }
        check(validate_regions(good_regions) == [],
              "a complete regions block validates with no notes")

        check(validate_regions({"schema": 1, "candidate": "B"}) != [],
              "a manifest with no regions block is flagged")

        expect_error(
            lambda: validate_regions({
                "regions": {"water": [{"name": "w", "rect": [400, 400, 200, 200]}]}}),
            "runs outside", "a region off the canvas is rejected")

        expect_error(
            lambda: validate_regions({"regions": {"unknown": []}}),
            "unknown region kind", "an unknown region kind is rejected")

        expect_error(
            lambda: validate_regions({"region_scale": 3, "regions": {}}),
            "region_scale must be", "an invalid region scale is rejected")

        notes = validate_regions({
            "regions": {"smoke": [{"name": "c", "rect": [10, 10, 24, 19],
                                   "clear_rows": 19}]}})
        check(any("clear rows" in n for n in notes),
              "19 rows of chimney clearance is flagged against the minimum of 20")

        notes = validate_regions({
            "regions": {"walkable": [{"name": "p", "width": 12,
                                      "polyline": [[10, 10], [100, 10]]}]}})
        check(any("wide against a character" in n for n in notes),
              "a route narrower than a character is flagged")

        notes = validate_regions({
            "regions": {"walkable": [{"name": "p", "width": 40,
                                      "polyline": [[10, 10], [100, 80]]}]}})
        check(any("diagonal" in n for n in notes),
              "a diagonal route segment is flagged")

        notes = validate_regions({
            "regions": {"water": [{"name": "w", "rect": [0, 0, 400, 400]}]}})
        check(any("tight" in n for n in notes),
              "a water rectangle covering much of the canvas is flagged")

        # A truncated PNG must be refused, not half-decoded.
        trunc = os.path.join(tmp, "trunc.png")
        with open(bg, "rb") as fh:
            whole = fh.read()
        with open(trunc, "wb") as fh:
            fh.write(whole[:len(whole) // 2])
        try:
            read_png(trunc)
            check(False, "a truncated PNG is refused")
        except (AssetError, zlib.error):
            check(True, "a truncated PNG is refused")

        # --- E05: dedup, sequences, resting holds -------------------------
        #
        # The mechanism's whole value is that the mapping is DERIVED from the
        # pixels, so these checks are about determinism and about refusing
        # artwork that cannot rest.
        veg_w, veg_h, veg_n = 12, 9, 7
        veg_bg = os.path.join(tmp, "veg_bg.png")
        bgpx = [(((x * 7 + y * 13) & 0xFF), (x & 0xFF), (y & 0xFF), 255)
                for y in range(64) for x in range(64)]
        write_png(veg_bg, 64, 64, bgpx)

        def veg_frames(moving: bool, rest_last: bool = True):
            """Frame 0 and the last frame are the background crop; the middle
            frames differ inside a band. Frames 1 and 2 are deliberately
            IDENTICAL, so dedup has something to collapse."""
            out = []
            for f in range(veg_n):
                for y in range(veg_h):
                    for x in range(veg_w):
                        base = bgpx[(4 + y) * 64 + (4 + x)]
                        at_rest = (f == 0) or (rest_last and f == veg_n - 1)
                        in_band = 2 <= y < 7
                        if at_rest or not in_band or not moving:
                            out.append(base)
                        else:
                            k = 1 if f in (1, 2) else f
                            out.append((((x * 3 + k * 11) & 0xFF), 200, 40, 255))
            return out

        veg_atlas = os.path.join(tmp, "veg.png")
        write_png(veg_atlas, veg_w, veg_h * veg_n, veg_frames(True))
        veg_mask = os.path.join(tmp, "veg_mask.png")
        write_png(veg_mask, veg_w, veg_h,
                  [(255, 255, 255, 255) if 2 <= y < 7 else (0, 0, 0, 255)
                   for y in range(veg_h) for x in range(veg_w)])

        veg_entry = {
            "name": "veg", "kind": "animation_overlay",
            "element_class": "vegetation",
            "file": "veg.png", "_path": veg_atlas,
            "frame_width": veg_w, "frame_height": veg_h, "frames": veg_n,
            "origin": [4, 4], "opaque": True, "format": "rgb565",
            "deduplicate": True, "period_ms": 200,
            "rest_hold_ms": 1300, "phase_offset_ms": 440,
            "permitted_change_mask": "veg_mask.png", "background": "veg_bg.png",
            "logical_scale": 1,
        }
        notes = validate_asset(dict(veg_entry), read_png(veg_atlas), tmp)
        check(any("resting frame 0 and final phase" in n for n in notes),
              "a vegetation element's resting frame is proven against the background")

        keep, seq = dedup_rgb565_frames(read_png(veg_atlas), veg_w, veg_h, veg_n)
        check(seq == [0, 1, 1, 2, 3, 4, 0],
              f"dedup collapses identical frames and keeps frame 0 first ({seq})")
        check(len(keep) == 5, f"7 source frames become 5 runtime frames ({len(keep)})")
        check(keep[0] == 0, "the resting frame stays frame 0 after dedup")
        check(seq[-1] == 0, "the cycle ends at the resting frame")
        keep2, seq2 = dedup_rgb565_frames(read_png(veg_atlas), veg_w, veg_h, veg_n)
        check((keep, seq) == (keep2, seq2), "deduplication is deterministic")
        check(sorted(set(seq)) == list(range(len(keep))),
              "every runtime frame is reachable from the sequence")

        # A cycle that does NOT return to rest must be refused: the hold is
        # implemented as "keep showing the last step", so a last step that is
        # not the resting pose would hold a gust pose for seconds.
        veg_norest = os.path.join(tmp, "veg_norest.png")
        write_png(veg_norest, veg_w, veg_h * veg_n, veg_frames(True, rest_last=False))
        expect_error(
            lambda: validate_asset(dict(veg_entry, file="veg_norest.png",
                                        _path=veg_norest),
                                   read_png(veg_norest), tmp),
            "final phase",
            "a vegetation cycle that does not return to rest is refused")

        # And a resting frame that is merely close to the background is refused.
        veg_offrest = os.path.join(tmp, "veg_offrest.png")
        px = veg_frames(True)
        px[veg_w * 3 + 5] = (0, 0, 0, 255)
        write_png(veg_offrest, veg_w, veg_h * veg_n, px)
        expect_error(
            lambda: validate_asset(dict(veg_entry, file="veg_offrest.png",
                                        _path=veg_offrest),
                                   read_png(veg_offrest), tmp),
            "resting frame 0",
            "a resting frame that differs from the background is refused")

        expect_error(
            lambda: validate_asset(dict(veg_entry, format="indexed",
                                        opaque=True),
                                   read_png(veg_atlas), tmp),
            "deduplicate needs format",
            "deduplication of an indexed overlay is refused")
        expect_error(
            lambda: validate_asset(dict(veg_entry, element_class="shrubbery"),
                                   read_png(veg_atlas), tmp),
            "element_class",
            "an unknown element_class is rejected")
        no_period = dict(veg_entry)
        del no_period["period_ms"]
        expect_error(
            lambda: validate_asset(no_period, read_png(veg_atlas), tmp),
            "rest_hold_ms needs period_ms",
            "a resting hold without a phase duration is rejected")
        expect_error(
            lambda: validate_asset(dict(veg_entry, rest_hold_ms=600000),
                                   read_png(veg_atlas), tmp),
            "rest_hold_ms",
            "an absurd resting hold is rejected")

        # The build must store only the distinct frames, and say so.
        veg_manifest = {"schema": 1, "candidate": "T",
                        "assets": [dict(veg_entry)],
                        "regions": {"animated": [
                            {"name": "veg", "rect": [4, 4, veg_w, veg_h]}]}}
        out = build(veg_manifest, tmp, os.path.join(tmp, "vegout"))
        rec = out["assets"][0]
        check(rec["frames"] == 5 and rec["source_frames"] == veg_n,
              "the built record separates runtime frames from source frames")
        check(rec["bytes"] == 5 * veg_w * veg_h * 2,
              f"only the distinct frames are stored ({rec['bytes']} B)")
        check(rec["sequence"] == seq, "the sequence is emitted with the record")
        check(rec["rest_hold_ms"] == 1300 and rec["phase_offset_ms"] == 440,
              "the resting hold and cycle offset survive into the record")
        check(any("source frames ->" in n and "saved" in n for n in out["_notes"]),
              "the build reports source frames, runtime frames and bytes saved")
        gen = open(os.path.join(tmp, "vegout", "assets_generated.h"),
                   encoding="utf-8").read()
        check("kVegSequence[] = {" in gen,
              "the generated header carries the sequence table")
        check("const std::uint8_t* sequence;" in gen,
              "the generated Entry carries a sequence pointer")

    print()
    if failures:
        print(f"FAILED: {len(failures)} check(s)")
        return 1
    print("asset_import self-test: all checks passed")
    return 0


# --- Entry point ---------------------------------------------------------


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    v = sub.add_parser("validate", help="check a manifest and its assets")
    v.add_argument("manifest")

    b = sub.add_parser("build", help="validate, convert and emit")
    b.add_argument("manifest")
    b.add_argument("--out", default="assets/generated")

    i = sub.add_parser("inspect", help="report what a PNG contains")
    i.add_argument("png")

    c = sub.add_parser("compare",
                       help="check our RGB565 conversion against a simulation")
    c.add_argument("source", help="the authored PNG")
    c.add_argument("simulation", help="someone else's RGB565 rendering of it")
    c.add_argument("--scale", type=int, default=1,
                   help="integer scale the simulation was rendered at")

    sub.add_parser("schema", help="print the manifest schema")
    sub.add_parser("self-test", help="verify this tool against synthetic fixtures")

    args = ap.parse_args(argv)

    try:
        if args.cmd == "schema":
            print(MANIFEST_SCHEMA)
            return 0

        if args.cmd == "self-test":
            return self_test()

        if args.cmd == "compare":
            return compare(args.source, args.simulation, args.scale)

        if args.cmd == "inspect":
            png = read_png(args.png)
            print(f"{args.png}: {png.width}x{png.height}")
            opaque = sum(1 for y in range(png.height) for x in range(png.width)
                         if png.pixel(x, y)[3] == 255)
            total = png.width * png.height
            print(f"  fully opaque pixels : {opaque:,} of {total:,}")
            colours = {to_rgb565(*png.pixel(x, y)[:3])
                       for y in range(png.height) for x in range(png.width)
                       if png.pixel(x, y)[3] != 0}
            print(f"  distinct RGB565     : {len(colours):,}")
            print(f"  as raw RGB565       : {total * 2:,} bytes of flash")
            print(f"  as indexed 8bpp     : {total:,} bytes + palette")
            return 0

        manifest, root = load_manifest(args.manifest)

        if args.cmd == "validate":
            notes: list[str] = []
            for entry in manifest["assets"]:
                notes += validate_asset(entry, read_png(entry["_path"]), root)
            print(f"validated {len(manifest['assets'])} asset(s) for candidate "
                  f"{manifest['candidate']}")
            for n in notes:
                print(f"  note: {n}")
            return 0

        index = build(manifest, root, args.out)
        for n in index.pop("_notes", []):
            print(f"  note: {n}")
        print(budget_report(index))
        print(f"\nwrote {args.out}/assets.bin, assets.json, "
              f"assets_generated.h, assets_blob.S")
        return 0

    except AssetError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    except (OSError, json.JSONDecodeError, zlib.error) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

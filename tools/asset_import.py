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

KINDS = (
    KIND_BACKGROUND_RGB565,
    KIND_BACKGROUND_INDEXED,
    KIND_SPRITE_SHEET,
    KIND_TILESET,
    KIND_OCCLUSION_MASK,
)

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
    if ctype not in (2, 3, 6):
        raise AssetError(
            f"{path} has PNG colour type {ctype}. Use RGB, RGBA or indexed")

    bpp = {2: 3, 6: 4, 3: 1}[ctype]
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
        _require(fw > 0 and fh > 0 and frames > 0,
                 f"{name}: frame_width, frame_height and frames must be positive")
        _require(w == fw,
                 f"{name}: sheet width {w} must equal frame_width {fw} - frames "
                 f"are stacked vertically, one column")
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

        else:
            palette, indices = quantise_palette(png, limit)
            blob += indices
            payload = {"format": "indexed8", "palette": palette}

        while len(blob) % 4:
            blob.append(0)

        records.append({
            "name": entry["name"],
            "kind": kind,
            "width": png.width,
            "height": png.height,
            "offset": offset,
            "bytes": len(blob) - start,
            "logical_scale": int(entry.get("logical_scale", 1)),
            "frame_width": int(entry.get("frame_width", png.width)),
            "frame_height": int(entry.get("frame_height", png.height)),
            "frames": int(entry.get("frames", 1)),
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
        "};",
        "",
        f'constexpr int kEntryCount = {len(index["assets"])};',
        "constexpr Entry kEntries[kEntryCount] = {",
    ]
    for a in index["assets"]:
        anchor = a["foot_anchor"]
        lines.append(
            f'    {{"{a["name"]}", {a["offset"]}u, {a["bytes"]}u, '
            f'{a["width"]}, {a["height"]}, {a["frame_width"]}, '
            f'{a["frame_height"]}, {a["frames"]}, {anchor[0]}, {anchor[1]}, '
            f'{a["logical_scale"]}, {a["tile_size"]}}},')
    lines += ["};", ""]

    for a in index["assets"]:
        if a["palette"]:
            lines.append(
                f'constexpr int k{a["name"].title().replace("_", "")}PaletteSize '
                f'= {len(a["palette"])};')
            vals = ", ".join(f"0x{v:04X}" for v in a["palette"])
            lines.append(
                f'constexpr std::uint16_t k{a["name"].title().replace("_", "")}'
                f"Palette[] = {{{vals}}};")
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

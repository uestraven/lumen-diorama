#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - CH02 Traveler survey: foot placement and walkable surfaces.

Two questions the owner's brief asks be answered from the artwork rather than
asserted:

  1. "Validate foot placement and perceived foot sliding." Section FEET.
  2. "Inspect the authoritative background and identify valid walking
     surfaces." Section NAV.

READ-ONLY on all artwork. Writes only assets/ch02_prep/.

WHY THE STRIDE PROJECTION IS CHECKED AGAINST THE ARTWORK

The brief supplies initial stride projections - down 14, left 40, right 40, up
12 px per 1,200 ms cycle - and says plainly they are artistic projections rather
than approved speeds. The artwork itself implies a stride: during the stance
phase the planted foot is drawn sweeping BACKWARD through the frame, and the
distance it sweeps is how far the body should have travelled while that foot was
planted. If the world advances faster than that sweep, the foot slides forward;
slower, and it slides backward.

So the implied stride is measurable, and disagreeing with the projection is
worth knowing BEFORE the owner looks at the panel.
"""
from __future__ import annotations

import importlib.util
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ATLAS = os.path.join(ROOT, "assets", "ch02_traveler", "ch02_traveler_walk.png")
BG = os.path.join(ROOT, "assets", "m1a_review", "assets", "candidate_b", "background.png")
MANIFEST = os.path.join(ROOT, "assets", "manifest_candidate_b.json")
OUT = os.path.join(ROOT, "assets", "ch02_prep")

FW, FH = 32, 48
ROWS = 9
DIRS = ("down", "left", "right", "up")
ANCHOR = (16, 46)
PROJECTED_STRIDE = {"down": 14, "left": 40, "right": 40, "up": 12}
CYCLE_MS = 1200
WALK_ROWS = 8
W = H = 480


def _ai():
    spec = importlib.util.spec_from_file_location(
        "lumen_asset_import", os.path.join(ROOT, "tools", "asset_import.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


ai = _ai()


def load_rgba(path):
    png = ai.read_png(path)
    return png


# ========================= FEET =========================================

def frame_cell(atlas, cx, row):
    """Opaque mask and colours of one 32x48 cell."""
    mask = [[atlas.pixel(cx * FW + x, row * FH + y)[3] != 0 for x in range(FW)]
            for y in range(FH)]
    return mask


def lowest_row(mask):
    low = -1
    for y in range(FH):
        if any(mask[y]):
            low = y
    return low


def foot_components(mask, low, depth=4):
    """Connected components in the bottom `depth` rows - the separate feet.

    8-connected, because a foot drawn with a diagonal toe is still one foot.
    Without this the analysis tracks "the leftmost pixel on the bottom row",
    which jumps between the two feet and produces nonsense: the first version
    of this script reported an implied stride of -64 px for `down`.
    """
    ys = range(max(0, low - depth + 1), low + 1)
    pts = {(x, y) for y in ys for x in range(FW) if mask[y][x]}
    comps, seen = [], set()
    for p in sorted(pts):
        if p in seen:
            continue
        stack, comp = [p], []
        while stack:
            q = stack.pop()
            if q in seen or q not in pts:
                continue
            seen.add(q)
            comp.append(q)
            x, y = q
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    if dx or dy:
                        stack.append((x + dx, y + dy))
        comps.append(comp)
    return comps


def planted_foot(mask, low):
    """The component with the most pixels ON the anchor row - the planted foot.

    A lifted foot is drawn above the anchor row, so "touches the anchor row and
    has the most pixels there" identifies the one bearing weight.
    """
    if low != ANCHOR[1]:
        return None
    best, best_on = None, 0
    for comp in foot_components(mask, low):
        on = sum(1 for _x, y in comp if y == ANCHOR[1])
        if on > best_on:
            best, best_on = comp, on
    if best is None or best_on == 0:
        return None
    xs = [x for x, _y in best]
    return {"x0": min(xs), "x1": max(xs), "px": len(best), "on_anchor": best_on}


# Only the horizontal facings can be measured this way.
#
# For `down` and `up` the travel axis is y, while the only thing a sprite can
# show is the feet moving in x - the vertical sweep is dominated by the LIFT,
# not by travel. So the vertical strides are NOT derivable from the artwork and
# are reported as such rather than estimated. The first version of this script
# estimated them anyway and produced +-64 px per cycle, which is how the flaw
# was found.
MEASURABLE = {"left": +1, "right": -1}   # sign of the backward sweep in x


def feet_analysis(atlas):
    out = {}
    for cx, d in enumerate(DIRS):
        frames = []
        for row in range(ROWS):
            mask = frame_cell(atlas, cx, row)
            low = lowest_row(mask)
            pf = planted_foot(mask, low)
            frames.append({"row": row, "lowest": low, "planted": pf})
        stance = [f for f in frames[1:] if f["planted"] is not None]
        entry = {
            "stance_rows": [f["row"] for f in stance],
            "stance_frames": len(stance),
            "swing_frames": WALK_ROWS - len(stance),
            "planted_foot_x0": [f["planted"]["x0"] for f in stance],
            "planted_foot_x1": [f["planted"]["x1"] for f in stance],
            "projected_stride_px_per_cycle": PROJECTED_STRIDE[d],
            "world_advance_per_frame_px": round(PROJECTED_STRIDE[d] / WALK_ROWS, 3),
        }
        if d not in MEASURABLE or len(stance) < 3:
            entry["measurable"] = False
            entry["why"] = ("the travel axis is vertical, so the foot's sweep "
                            "along it cannot be seen in the sprite"
                            if d not in MEASURABLE else
                            "fewer than three stance frames to measure across")
            entry["worst_case_slide_per_frame_px"] = round(
                PROJECTED_STRIDE[d] / WALK_ROWS, 3)
            out[d] = entry
            continue

        sign = MEASURABLE[d]
        n = len(stance) - 1
        # Three independent estimates of the backward sweep per frame: the
        # foot's leading edge, its trailing edge and its centre. They bracket
        # the answer, and quoting one of them as THE figure would be a false
        # precision - the foot changes width as it rolls.
        lead = sign * (stance[-1]["planted"]["x1"] - stance[0]["planted"]["x1"])
        trail = sign * (stance[-1]["planted"]["x0"] - stance[0]["planted"]["x0"])
        c0 = (stance[0]["planted"]["x0"] + stance[0]["planted"]["x1"]) / 2.0
        c1 = (stance[-1]["planted"]["x0"] + stance[-1]["planted"]["x1"]) / 2.0
        cent = sign * (c1 - c0)
        # `sign` already makes a rearward sweep POSITIVE: for `right` the foot
        # moves towards -x, for `left` towards +x. Negating again here was a bug
        # in the first version and produced an implied stride of -35 px/cycle.
        per_lead, per_trail, per_cent = lead / n, trail / n, cent / n
        lo, hi = min(per_lead, per_trail), max(per_lead, per_trail)
        # Zero slide needs the body to advance exactly as far as the foot
        # sweeps back, every frame. One stance per cycle, so x8.
        entry.update({
            "measurable": True,
            "stance_intervals": n,
            "backward_sweep_per_frame_px": {
                "leading_edge": round(per_lead, 3),
                "trailing_edge": round(per_trail, 3),
                "centre": round(per_cent, 3),
            },
            "implied_stride_px_per_cycle": {
                "low": round(lo * WALK_ROWS, 2),
                "centre": round(per_cent * WALK_ROWS, 2),
                "high": round(hi * WALK_ROWS, 2),
            },
            "residual_slide_per_frame_px_at_projected_stride": round(
                PROJECTED_STRIDE[d] / WALK_ROWS - per_cent, 3),
            "worst_case_slide_per_frame_px": round(
                PROJECTED_STRIDE[d] / WALK_ROWS, 3),
        })
        out[d] = entry
    return out


def anchor_checks(atlas):
    """The fixed-anchor rule: nothing may draw below the anchor row."""
    below = []
    lows = {}
    for cx, d in enumerate(DIRS):
        for row in range(ROWS):
            mask = frame_cell(atlas, cx, row)
            low = lowest_row(mask)
            lows[f"{d}/{row}"] = low
            if low > ANCHOR[1]:
                below.append((d, row, low))
    at_anchor = sum(1 for v in lows.values() if v == ANCHOR[1])
    return {"anchor": list(ANCHOR), "frames": len(lows),
            "frames_reaching_anchor_row": at_anchor,
            "frames_drawing_below_anchor": len(below),
            "violations": below,
            "lowest_row_histogram": {str(k): sum(1 for v in lows.values() if v == k)
                                     for k in sorted(set(lows.values()))}}


# ========================= NAV ==========================================
#
# WALKABLE means: the character's GROUND-CONTACT ANCHOR may stand here.
# NOT "the sprite rectangle fits here" - the brief is explicit, and the
# difference is large: the sprite is 32x48 and the contact point is one pixel.

def classify(px):
    """Classify a background pixel into a navigation class.

    Deliberately conservative: anything not confidently a path or open ground
    is an obstacle, because a false "walkable" puts the Traveler inside a wall
    and a false "obstacle" only shrinks the route.
    """
    r, g, b = px
    # Water: the E06-C survey established the river is blue-dominant and LIGHT
    # (the tailrace is (170,213,250)); deeper water is (64,147,184).
    if b > r + 20 and b > g + 10 and b > 120:
        return "water"
    # Foliage and grass: green-dominant.
    if g > r + 8 and g > b + 8:
        return "vegetation"
    # Path and stone: warm, desaturated, mid-to-light.
    warm = r >= g >= b
    if warm and r > 120 and (r - b) < 90:
        return "path"
    # Dark structure: roofs, shadow, trunks.
    if r + g + b < 260:
        return "structure"
    return "other"


def nav_map(bg):
    cls = [[classify(bg.pixel(x, y)[:3]) for x in range(W)] for y in range(H)]
    counts = {}
    for row in cls:
        for c in row:
            counts[c] = counts.get(c, 0) + 1
    return cls, counts


def animated_rects():
    m = json.load(open(MANIFEST, encoding="utf-8"))
    return [(r["name"], tuple(r["rect"])) for r in m["regions"]["animated"]]


def walkable_mask(cls):
    """Where the ground-contact anchor may stand.

    A pixel is walkable when it is `path` AND the pixel below it is not water -
    standing on the very lip of the bank reads as standing in the river.
    """
    ok = [[False] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if cls[y][x] != "path":
                continue
            if y + 1 < H and cls[y + 1][x] == "water":
                continue
            ok[y][x] = True
    return ok


def longest_runs(ok, min_len):
    """Horizontal runs of walkable anchor positions, per row."""
    runs = []
    for y in range(H):
        x = 0
        while x < W:
            if ok[y][x]:
                x0 = x
                while x < W and ok[y][x]:
                    x += 1
                if x - x0 >= min_len:
                    runs.append({"y": y, "x0": x0, "x1": x - 1, "len": x - x0})
            else:
                x += 1
    return runs


def main():
    os.makedirs(OUT, exist_ok=True)
    atlas = load_rgba(ATLAS)
    if (atlas.width, atlas.height) != (FW * 4, FH * ROWS):
        raise SystemExit(f"atlas is {atlas.width}x{atlas.height}, expected 128x432")

    feet = feet_analysis(atlas)
    anch = anchor_checks(atlas)

    bg = load_rgba(BG)
    cls, counts = nav_map(bg)
    ok = walkable_mask(cls)
    walk_px = sum(1 for y in range(H) for x in range(W) if ok[y][x])
    runs = longest_runs(ok, 24)
    runs.sort(key=lambda r: -r["len"])

    report = {
        "atlas": {"size": [atlas.width, atlas.height], "frame": [FW, FH],
                  "rows": ROWS, "directions": list(DIRS)},
        "anchor": anch,
        "feet": feet,
        "navigation": {
            "class_counts": counts,
            "walkable_anchor_px": walk_px,
            "walkable_pct": round(100.0 * walk_px / (W * H), 2),
            "longest_runs": runs[:30],
        },
        "animated_rects": [{"name": n, "rect": list(r)} for n, r in animated_rects()],
    }
    json.dump(report, open(os.path.join(OUT, "ch02_survey.json"), "w",
                           encoding="utf-8"), indent=1)
    with open(os.path.join(OUT, "walkable_mask.pbm"), "wb") as f:
        f.write(b"P4\n%d %d\n" % (W, H))
        for y in range(H):
            row = bytearray((W + 7) // 8)
            for x in range(W):
                if not ok[y][x]:
                    row[x >> 3] |= 0x80 >> (x & 7)
            f.write(bytes(row))

    # ---- printed report ----
    print("=== ANCHOR (the fixed ground plane, not the lowest drawn row)")
    print(f"  anchor {tuple(ANCHOR)}")
    print(f"  frames reaching the anchor row: {anch['frames_reaching_anchor_row']} of {anch['frames']}")
    print(f"  frames drawing BELOW the anchor: {anch['frames_drawing_below_anchor']}"
          f"   {'OK - the rule holds' if not anch['frames_drawing_below_anchor'] else 'VIOLATION'}")
    print(f"  lowest-row histogram: {anch['lowest_row_histogram']}")

    print("\n=== FEET: implied stride from the artwork vs the projection")
    for d in DIRS:
        f = feet[d]
        print(f"\n  {d}  stance {f['stance_frames']} frames (rows {f['stance_rows']}),"
              f" swing {f['swing_frames']}")
        print(f"    projected stride      {f['projected_stride_px_per_cycle']} px/cycle"
              f"  = {f['world_advance_per_frame_px']} px per frame")
        if not f.get("measurable"):
            print(f"    NOT MEASURABLE from the artwork: {f['why']}")
            print(f"    worst-case slide, if the foot were static:"
                  f" {f['worst_case_slide_per_frame_px']} px/frame")
            continue
        sw = f["backward_sweep_per_frame_px"]
        im = f["implied_stride_px_per_cycle"]
        print(f"    planted foot x0 {f['planted_foot_x0']}  x1 {f['planted_foot_x1']}")
        print(f"    backward sweep/frame  leading {sw['leading_edge']},"
              f" trailing {sw['trailing_edge']}, centre {sw['centre']} px")
        print(f"    IMPLIED STRIDE        {im['low']} .. {im['high']} px/cycle"
              f"  (centre {im['centre']})")
        print(f"    residual slide at the projected stride:"
              f" {f['residual_slide_per_frame_px_at_projected_stride']} px/frame")
        print(f"    worst case if the foot were static:"
              f" {f['worst_case_slide_per_frame_px']} px/frame")

    print("\n=== NAVIGATION (the ANCHOR may stand here, not the sprite rectangle)")
    for k, v in sorted(counts.items(), key=lambda kv: -kv[1]):
        print(f"  {k:11s} {v:7d} px  {100.0*v/(W*H):5.1f}%")
    print(f"  walkable anchor positions: {walk_px} px ({report['navigation']['walkable_pct']}%)")
    print("\n  longest walkable runs (>= 24 px):")
    for r in runs[:15]:
        print(f"    y={r['y']:3d}  x {r['x0']:3d}..{r['x1']:3d}  ({r['len']} px)")
    print(f"\nwrote {os.path.relpath(OUT, ROOT)}/ch02_survey.json and walkable_mask.pbm")
    return 0


if __name__ == "__main__":
    sys.exit(main())

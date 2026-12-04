#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - E06-C bird survey of the APPROVED Candidate B background.

WHY THIS IS A SCRIPT AND NOT A TABLE OF NUMBERS IN A DOCUMENT

E03 taught this lesson at cost: four of the first river rectangles overlapped
something, and a coordinate table did not show it - the annotated picture did.
Every figure in docs/art/M1A_E06C_CONTRACT.md is produced here, from the
approved artwork, so it cannot drift from the picture it describes and can be
recomputed by anyone.

It reads the background READ-ONLY and writes only to assets/e06c_prep/.

WHAT "SKY" MEANS HERE

Not "blue". The question a bird needs answered is *can a sprite be drawn at
this position without overlapping scenery that would make it look wrong* - so
the classifier works from the artwork's own structure: for each column, the
topmost row at which the picture stops being open sky. Anything above that line
in that column is free; anything below is some kind of scenery, whether it is a
roof, a canopy, a hill or a wall.

OPEN SKY IS THE REGION CONNECTED TO THE TOP EDGE, not a colour range and not
"everything above a horizon". Both of those were tried first and both were
wrong; the reasons are recorded above is_skyish() and column_spans(), because
each would have authorised a bird to fly somewhere it must not.

A corridor is then a horizontal band in which a sprite of a given height fits
entirely inside open sky at every column along its length.
"""
from __future__ import annotations

import importlib.util
import json
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BG = os.path.join(ROOT, "assets", "m1a_review", "assets", "candidate_b", "background.png")
MANIFEST = os.path.join(ROOT, "assets", "manifest_candidate_b.json")
OUT = os.path.join(ROOT, "assets", "e06c_prep")

W = H = 480


def _import_asset_import():
    spec = importlib.util.spec_from_file_location(
        "lumen_asset_import", os.path.join(ROOT, "tools", "asset_import.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def load_background():
    ai = _import_asset_import()
    png = ai.read_png(BG)
    if (png.width, png.height) != (W, H):
        raise SystemExit(f"background is {png.width}x{png.height}, expected {W}x{H}")
    px = [[(0, 0, 0)] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            r, g, b, _a = png.pixel(x, y)
            px[y][x] = (r, g, b)
    return px


def animated_rects():
    m = json.load(open(MANIFEST, encoding="utf-8"))
    if m.get("region_scale") != 1:
        raise SystemExit("region_scale is not 1; the rects are not native pixels")
    return [(r["name"], tuple(r["rect"])) for r in m["regions"]["animated"]]


# --- sky classification --------------------------------------------------
#
# TWO FALSE STARTS, BOTH RECORDED BECAUSE THEY ARE INSTRUCTIVE
#
# 1. "Sky is blue" does not work. Measured on the approved background, the
#    tailrace at (116, 294) is (170, 213, 250) and open sky at (300, 40) is
#    (113, 180, 252): THE WATER IS LIGHTER AND BLUER THAN THE SKY. A
#    colour-only test classified 40.9% of the tailrace rectangle and 35.3% of
#    the lower outflow as "sky", which would have authorised a flight corridor
#    along the river at row 437 - a bird swimming.
#
# 2. "Sky is the region above the first non-sky pixel in each column" inherits
#    the same error wherever scenery sits above water.
#
# OPEN SKY IS THE REGION CONNECTED TO THE TOP EDGE. That is structural rather
# than chromatic: the river is blue, but it is not reachable from row 0 without
# passing through roofs, hills and foliage. A flood fill from the top edge over
# sky-coloured pixels gives exactly the region a bird can occupy, and the river
# is excluded by construction rather than by a colour threshold that happens to
# work.

def is_skyish(rgb):
    """Candidate sky by colour - the flood fill decides what is actually sky.

    Deliberately permissive: this only has to admit the sky gradient and the
    soft cloud tones. Anything it wrongly admits that is NOT connected to the
    top edge is rejected by the fill, and anything it wrongly admits that IS
    connected would have to be sky-coloured and sky-adjacent.
    """
    r, g, b = rgb
    if b < 140:
        return False
    if b <= r + 8:          # sky is clearly blue-dominant
        return False
    if b <= g + 2:
        return False
    if r + g + b < 330:     # not a dark pixel
        return False
    return True


def open_sky_mask(px):
    """Sky-coloured pixels 4-connected to the top edge of the frame.

    4-connected, not 8: a diagonal thread one pixel wide is not a gap a bird
    can be drawn through, and 8-connectivity would leak the fill through
    single-pixel diagonal seams in the foliage.
    """
    cand = [[is_skyish(px[y][x]) for x in range(W)] for y in range(H)]
    mask = [[False] * W for _ in range(H)]
    stack = [(x, 0) for x in range(W) if cand[0][x]]
    for x, y in stack:
        mask[y][x] = True
    while stack:
        x, y = stack.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < W and 0 <= ny < H and cand[ny][nx] and not mask[ny][nx]:
                mask[ny][nx] = True
                stack.append((nx, ny))
    return mask, cand


def column_spans(mask):
    """Per column, every contiguous run of open sky as (y0, y1) inclusive.

    A SINGLE "HORIZON" PER COLUMN IS THE WRONG MODEL FOR THIS ARTWORK, and the
    first version of this script used one. It asked "what is the first row from
    the top that is not sky", which returns 0 for every column whose row 0 is
    foliage - 276 of the 480 columns here, because the great tree reaches the
    top edge on the left. That made 57.5% of the panel look skyless when in fact
    those columns have plenty of sky a little lower down, reached laterally.
    Worse, it cannot describe a gap between a roof and an overhanging branch at
    all, and a gap is exactly where a bird looks best.

    So: spans, not a horizon. Everything downstream works from these.
    """
    spans = []
    for x in range(W):
        col, y = [], 0
        while y < H:
            if mask[y][x]:
                y0 = y
                while y < H and mask[y][x]:
                    y += 1
                col.append((y0, y - 1))
            else:
                y += 1
        spans.append(col)
    return spans


def column_sky_depth(spans):
    """Per column, the total open-sky rows and its deepest sky row."""
    total, deepest = [], []
    for col in spans:
        total.append(sum(b - a + 1 for a, b in col))
        deepest.append(max((b for _a, b in col), default=-1))
    return total, deepest


# --- corridors -----------------------------------------------------------

def corridor_runs(mask, h):
    """For every top row y, the longest run of columns where a sprite of
    height h fits entirely in OPEN SKY.

    Uses the mask rather than the per-column horizon, because a column's sky is
    not necessarily one unbroken run: a gap between a roof and an overhanging
    branch is sky that the horizon figure cannot describe.
    """
    rows = []
    for y in range(0, H - h + 1):
        run = cur = best_start = start = 0
        total = 0
        for x in range(W):
            ok = True
            for yy in range(y, y + h):
                if not mask[yy][x]:
                    ok = False
                    break
            if ok:
                total += 1
                if cur == 0:
                    start = x
                cur += 1
                if cur > run:
                    run = cur
                    best_start = start
            else:
                cur = 0
        rows.append({"y": y, "longest_run": run, "run_x0": best_start,
                     "clear_columns": total})
    return rows


def corridor_segments(mask, h, min_len):
    """Every contiguous corridor segment, per altitude: (y, x0, x1).

    This is what the contract needs rather than a single "widest run" figure:
    a bird needs somewhere to enter, a path, and somewhere to leave, and the
    panel has more than one usable band.
    """
    segs = []
    for y in range(0, H - h + 1):
        cur = None
        for x in range(W):
            ok = True
            for yy in range(y, y + h):
                if not mask[yy][x]:
                    ok = False
                    break
            if ok:
                if cur is None:
                    cur = x
            else:
                if cur is not None and x - cur >= min_len:
                    segs.append((y, cur, x - 1))
                cur = None
        if cur is not None and W - cur >= min_len:
            segs.append((y, cur, W - 1))
    return segs


def edge_openings(mask, h):
    """Rows at which a sprite of height h can sit flush against each edge.

    Entry and exit must be at a frame boundary - a bird that fades in mid-sky
    is a pop, not an arrival - so the question is specifically whether the
    LEFTMOST and RIGHTMOST columns have h rows of open sky.
    """
    def runs_at(x):
        out, y = [], 0
        while y < H:
            if mask[y][x]:
                y0 = y
                while y < H and mask[y][x]:
                    y += 1
                if y - y0 >= h:
                    out.append((y0, y - 1))
            else:
                y += 1
        return out
    return {"left": runs_at(0), "right": runs_at(W - 1)}


def top_edge_openings(mask):
    """Contiguous column spans where row 0 is open sky - the other entry."""
    out, x = [], 0
    while x < W:
        if mask[0][x]:
            x0 = x
            while x < W and mask[0][x]:
                x += 1
            out.append((x0, x - 1))
        else:
            x += 1
    return out


def leftmost_reach(mask, h):
    """Per altitude, the leftmost column at which height h fits in open sky."""
    out = {}
    for y in range(0, H - h + 1):
        for x in range(W):
            ok = all(mask[yy][x] for yy in range(y, y + h))
            if ok:
                out[y] = x
                break
    return out


def largest_clear_box(mask):
    """Largest axis-aligned rectangle entirely inside open sky.

    The figure that bounds a FLOCK: three to five birds need a region, not a
    line, and this says how much room the artwork actually offers.
    Maximal-rectangle-in-histogram, run per row.
    """
    best = (0, 0, 0, 0, 0)  # area, x, y, w, h
    heights = [0] * W
    for y in range(H):
        for x in range(W):
            heights[x] = heights[x] + 1 if mask[y][x] else 0
        stack = []
        for x in range(W + 1):
            cur = heights[x] if x < W else 0
            start = x
            while stack and stack[-1][1] >= cur:
                sx, sh = stack.pop()
                area = sh * (x - sx)
                if area > best[0]:
                    best = (area, sx, y - sh + 1, x - sx, sh)
                start = sx
            stack.append((start, cur))
    return {"area": best[0], "rect": [best[1], best[2], best[3], best[4]]}


def main():
    os.makedirs(OUT, exist_ok=True)
    px = load_background()
    rects = animated_rects()
    mask, cand = open_sky_mask(px)
    spans = column_spans(mask)
    col_total, col_deepest = column_sky_depth(spans)
    cand_total = sum(sum(1 for v in row if v) for row in cand)
    sky_total = sum(sum(1 for v in row if v) for row in mask)

    report = {
        "panel": [W, H],
        "sky_coloured_pixels": cand_total,
        "open_sky_pixels": sky_total,
        "rejected_by_connectivity": cand_total - sky_total,
        "open_sky_fraction_pct": round(100.0 * sky_total / (W * H), 2),
        "deepest_open_sky_row": max(col_deepest),
        "columns_with_no_sky": sum(1 for t in col_total if t == 0),
        "columns_with_sky_at_row0": sum(1 for x in range(W) if mask[0][x]),
        "mean_sky_rows_per_column": round(sum(col_total) / W, 1),
        "max_sky_rows_in_a_column": max(col_total),
        "columns_with_more_than_one_span": sum(1 for c in spans if len(c) > 1),
    }

    # Sky per 30-row band, from the CONNECTED mask.
    bands = []
    for b in range(16):
        y0, y1 = b * 30, (b + 1) * 30
        n = sum(1 for y in range(y0, y1) for x in range(W) if mask[y][x])
        bands.append({"rows": [y0, y1 - 1], "sky_px": n,
                      "pct": round(100.0 * n / (30 * W), 1)})
    report["bands_of_30_rows"] = bands

    heights = [8, 10, 12, 14, 16, 18, 20, 24]

    # Can a sprite of height h cross the WHOLE panel at one altitude?
    full = {}
    for h in heights:
        ok_y = []
        for y in range(0, H - h + 1):
            good = True
            for x in range(W):
                for yy in range(y, y + h):
                    if not mask[yy][x]:
                        good = False
                        break
                if not good:
                    break
            if good:
                ok_y.append(y)
        full[str(h)] = ok_y
    report["full_width_altitudes"] = full

    # The widest corridor at each height, and every usable segment at the
    # recommended height.
    corr = {}
    for h in heights:
        rows = corridor_runs(mask, h)
        best = max(rows, key=lambda r: r["longest_run"])
        corr[str(h)] = {"best": best,
                        "altitudes_with_any_clear":
                            sum(1 for r in rows if r["clear_columns"] > 0)}
    report["widest_corridor_per_height"] = corr

    REC = 12
    report["edge_openings_h12"] = edge_openings(mask, REC)
    report["top_edge_openings"] = top_edge_openings(mask)
    lr = leftmost_reach(mask, REC)
    report["leftmost_reach_h12"] = lr
    report["leftmost_reach_min"] = min(lr.values()) if lr else None
    report["leftmost_reach_min_at_y"] = (
        [y for y, x in lr.items() if x == min(lr.values())] if lr else [])
    report["largest_clear_box"] = largest_clear_box(mask)
    segs = corridor_segments(mask, REC, 60)
    # Collapse to the maximal segments: for the contract, the distinct bands.
    report["corridor_segments_h12_count"] = len(segs)
    report["corridor_segments_h12_longest"] = sorted(
        segs, key=lambda s3: -(s3[2] - s3[1]))[:12]

    # Animated-rectangle overlap with OPEN SKY - which elements a corridor
    # necessarily crosses.
    inter = []
    for name, (rx, ry, rw, rh) in rects:
        n = sum(1 for y in range(ry, ry + rh) for x in range(rx, rx + rw)
                if mask[y][x])
        inter.append({"name": name, "rect": [rx, ry, rw, rh],
                      "open_sky_px_inside": n,
                      "pct_open_sky": round(100.0 * n / (rw * rh), 1)})
    report["animated_rects"] = inter

    json.dump(report, open(os.path.join(OUT, "survey.json"), "w",
                           encoding="utf-8"), indent=1)
    json.dump({"column_spans": spans},
              open(os.path.join(OUT, "sky_spans.json"), "w", encoding="utf-8"))
    with open(os.path.join(OUT, "open_sky_mask.pbm"), "wb") as f:
        f.write(b"P4\n%d %d\n" % (W, H))
        for y in range(H):
            row = bytearray((W + 7) // 8)
            for x in range(W):
                if not mask[y][x]:          # PBM: 1 = black = NOT sky
                    row[x >> 3] |= 0x80 >> (x & 7)
            f.write(bytes(row))

    print(json.dumps({k: v for k, v in report.items()
                      if k not in ("bands_of_30_rows", "animated_rects",
                                   "widest_corridor_per_height",
                                   "full_width_altitudes",
                                   "corridor_segments_h12_longest",
                                   "edge_openings_h12")}, indent=1))
    print("\nOPEN SKY per 30-row band:")
    for b in bands:
        print(f"  rows {b['rows'][0]:3d}-{b['rows'][1]:3d}  {b['sky_px']:6d} px  {b['pct']:5.1f}%")
    print("\nFull-width crossing altitudes (sprite fits at EVERY column):")
    for h in heights:
        ys = full[str(h)]
        print(f"  h={h:2d}  {('%d altitudes, y=%s' % (len(ys), ys[:6])) if ys else 'NONE'}")
    print("\nWidest corridor per height:")
    for h in heights:
        bb = corr[str(h)]["best"]
        print(f"  h={h:2d}  {bb['longest_run']:3d} px wide at y={bb['y']:3d}, x {bb['run_x0']}..{bb['run_x0']+bb['longest_run']-1}"
              f"   ({corr[str(h)]['altitudes_with_any_clear']} altitudes have some clear column)")
    print("\nEdge openings for h=12 (where a bird can enter/leave flush):")
    eo = report["edge_openings_h12"]
    print("  left  x=0  :", eo["left"] or "NONE - no entry at the left edge")
    print("  right x=479:", eo["right"] or "NONE - no exit at the right edge")
    print("\nTop-edge openings (columns where row 0 is open sky):")
    print("  ", report["top_edge_openings"])
    print("\nLeftmost column reachable at h=12, per altitude (sample):")
    for y in sorted(lr)[::10]:
        print(f"  y={y:3d}  leftmost x={lr[y]:3d}")
    print(f"  minimum over all altitudes: x={report['leftmost_reach_min']} "
          f"at y={report['leftmost_reach_min_at_y']}")
    print("\nLargest rectangle entirely inside open sky (bounds a flock):")
    print("  ", report["largest_clear_box"])
    print("\nLongest corridor segments at h=12 (min 60 px):")
    for y, x0, x1 in report["corridor_segments_h12_longest"]:
        print(f"  y={y:3d}  x {x0:3d}..{x1:3d}  ({x1 - x0 + 1} px)")
    print("\nAnimated rectangles, open-sky content - which a corridor may cross:")
    for i in inter:
        flag = "  <-- IN THE SKY" if i["pct_open_sky"] > 20 else ""
        print(f"  {i['name']:20s} {str(i['rect']):22s} {i['open_sky_px_inside']:5d} px ({i['pct_open_sky']:5.1f}%){flag}")


if __name__ == "__main__":
    main()

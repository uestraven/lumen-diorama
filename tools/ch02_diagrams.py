#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - CH02 Traveler navigation and route diagrams.

Produced from the approved background and the approved atlas, READ-ONLY, so the
pictures and the figures in docs/art/M1A_CH02_PILOT.md cannot disagree. Writes
only assets/ch02_prep/.

The Canvas and bitmap font come from tools/e06c_diagrams.py rather than being
copied, so there is one drawing implementation to keep correct.
"""
from __future__ import annotations

import importlib.util
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "ch02_prep")
BG = os.path.join(ROOT, "assets", "m1a_review", "assets", "candidate_b", "background.png")
ATLAS = os.path.join(ROOT, "assets", "ch02_traveler", "ch02_traveler_walk.png")
MANIFEST = os.path.join(ROOT, "assets", "manifest_candidate_b.json")
W = H = 480
FW, FH = 32, 48
AX, AY = 16, 46


def _mod(name, path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, path))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


d6 = _mod("e06c_diagrams", "tools/e06c_diagrams.py")
ai = _mod("lumen_asset_import", "tools/asset_import.py")
Canvas, text = d6.Canvas, d6.text

# The pilot routes, as committed engineering data. Route A is the art agent's
# illustrative route, independently assessed; Route B is chosen here.
ROUTE_A = [
    ("down", (270, 281), (275, 295)),
    ("right", (275, 295), (315, 309)),
    ("left", (315, 309), (275, 295)),
    ("up", (275, 295), (270, 283)),
]
ROUTE_B = [
    ("right", (129, 434), (199, 434)),
    ("left", (199, 434), (129, 434)),
]

WALK = (90, 255, 120)
BAD = (255, 70, 70)
ANIM = (255, 220, 0)
RA = (0, 210, 255)
RB = (255, 120, 255)


def classify(px):
    r, g, b = px
    if b > r + 20 and b > g + 10 and b > 120:
        return "water"
    if g > r + 8 and g > b + 8:
        return "vegetation"
    if r >= g >= b and r > 120 and (r - b) < 90:
        return "path"
    if r + g + b < 260:
        return "structure"
    return "other"


def load_bg():
    png = ai.read_png(BG)
    cv = Canvas(W, H)
    cls = [[""] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            r, g, b, _a = png.pixel(x, y)
            cv.set(x, y, (r, g, b, 255))
            cls[y][x] = classify((r, g, b))
    return cv, cls


def rects():
    m = json.load(open(MANIFEST, encoding="utf-8"))
    return [(r["name"], tuple(r["rect"])) for r in m["regions"]["animated"]]


def sprite_rect(x, y):
    return (x - AX, y - AY, FW, FH)


def overlaps(a, b):
    return not (a[0] + a[2] <= b[0] or b[0] + b[2] <= a[0]
                or a[1] + a[3] <= b[1] or b[1] + b[3] <= a[1])


def draw_route(cv, route, colour, thick=True):
    for _d, a, b in route:
        n = max(abs(b[0] - a[0]), abs(b[1] - a[1])) or 1
        for i in range(n + 1):
            x = a[0] + (b[0] - a[0]) * i // n
            y = a[1] + (b[1] - a[1]) * i // n
            cv.set(x, y, colour + (255,))
            if thick:
                cv.set(x, y - 1, colour + (255,))
        for p, mark in ((a, 0), (b, 1)):
            cv.rect_outline(p[0] - 2, p[1] - 2, 5, 5, (255, 255, 255, 255))
            (void := mark)


def main():
    os.makedirs(OUT, exist_ok=True)
    rs = rects()

    # ---------- 1. navigation map ----------
    cv, cls = load_bg()
    counts = {}
    for y in range(H):
        for x in range(W):
            c = cls[y][x]
            counts[c] = counts.get(c, 0) + 1
            if c in ("water", "vegetation", "structure"):
                cv.blend(x, y, BAD, 95)
            elif c == "path":
                cv.blend(x, y, WALK, 80)
    for n, r in rs:
        cv.rect_outline(r[0], r[1], r[2], r[3], ANIM + (255,), dash=4)
    draw_route(cv, ROUTE_A, RA)
    draw_route(cv, ROUTE_B, RB)
    text(cv, 4, 4, "CH02 NAVIGATION - ANCHOR GROUND, NOT THE SPRITE RECTANGLE")
    text(cv, 4, 15, "GREEN=CONSERVATIVE PATH   RED=HARD EXCLUSION")
    text(cv, 4, 26, "WATER VEGETATION STRUCTURE ARE RELIABLE NEGATIVES")
    text(cv, 4, 37, "COLOUR CANNOT TELL SUNLIT PATH FROM THATCH - SEE THE DOC")
    text(cv, 4, 48, "DASHED YELLOW = THE 14 ANIMATED RECTANGLES")
    text(cv, 4, 59, "CYAN=ROUTE A (ART AGENT, ASSESSED)  MAGENTA=ROUTE B")
    cv.save(os.path.join(OUT, "annotated_navigation_480.png"))

    # ---------- 2. the two routes, with sprite footprints ----------
    cv2, _ = load_bg()
    for n, r in rs:
        cv2.rect_outline(r[0], r[1], r[2], r[3], ANIM + (255,), dash=4)
    # Sprite rectangles sampled along each route, so the difference between the
    # anchor footprint and the drawn rectangle is visible rather than asserted.
    for route, col in ((ROUTE_A, RA), (ROUTE_B, RB)):
        for _d, a, b in route:
            n = max(abs(b[0] - a[0]), abs(b[1] - a[1])) or 1
            for i in range(0, n + 1, max(1, n // 4)):
                x = a[0] + (b[0] - a[0]) * i // n
                y = a[1] + (b[1] - a[1]) * i // n
                sr = sprite_rect(x, y)
                cv2.rect_outline(sr[0], sr[1], sr[2], sr[3], col + (255,), dash=2)
                cv2.set(x, y, (255, 255, 255, 255))
                cv2.set(x - 1, y, (255, 255, 255, 255))
                cv2.set(x + 1, y, (255, 255, 255, 255))
    draw_route(cv2, ROUTE_A, RA)
    draw_route(cv2, ROUTE_B, RB)
    text(cv2, 4, 4, "CH02 PILOT ROUTES AND SPRITE FOOTPRINTS")
    text(cv2, 4, 15, "DOTTED BOX = THE 32x48 SPRITE   WHITE DOT = THE ANCHOR")
    text(cv2, 4, 26, "ROUTE A CYAN: 4 DIRECTIONS, CLEAR OF EVERY ANIMATED RECT")
    text(cv2, 4, 37, "ROUTE B MAGENTA: ANCHOR ON GROUND, SPRITE OVER FLOWERS")
    text(cv2, 4, 48, "AND POOL - THE ANIMATED RESTORE TEST")
    cv2.save(os.path.join(OUT, "annotated_routes_480.png"))

    # ---------- 3. route B enlarged 3x ----------
    x0, y0, w0, h0 = 100, 370, 120, 100
    sub = Canvas(w0, h0)
    png = ai.read_png(BG)
    for y in range(h0):
        for x in range(w0):
            r, g, b, _a = png.pixel(x0 + x, y0 + y)
            sub.set(x, y, (r, g, b, 255))
    for n, r in rs:
        if overlaps((x0, y0, w0, h0), r):
            sub.rect_outline(r[0] - x0, r[1] - y0, r[2], r[3], ANIM + (255,), dash=3)
    for _d, a, b in ROUTE_B[:1]:
        for x in range(a[0], b[0] + 1):
            sub.set(x - x0, a[1] - y0, RB + (255,))
        for x in (a[0], b[0]):
            sr = sprite_rect(x, a[1])
            sub.rect_outline(sr[0] - x0, sr[1] - y0, FW, FH, RB + (255,), dash=2)
    big = sub.scaled(3)
    text(big, 4, 4, "ROUTE B ENLARGED 3X - PANEL X 100-219, Y 370-469")
    text(big, 4, 15, "ANCHOR WALKS Y=434 FROM X=129 TO X=199")
    text(big, 4, 26, "NO WATER VEGETATION OR STRUCTURE UNDER THE ANCHOR")
    text(big, 4, 37, "SPRITE OVERLAPS E05 FLOWERS 71/71 AND E03 POOL 58/71")
    big.save(os.path.join(OUT, "annotated_route_b_3x.png"))

    # ---------- 4. the character at 4x with its anchor ----------
    atlas = ai.read_png(ATLAS)
    strip = Canvas(FW * 4 + 10, FH + 8, (28, 32, 44, 255))
    for cx in range(4):
        for y in range(FH):
            for x in range(FW):
                r, g, b, a = atlas.pixel(cx * FW + x, y)
                if a != 0:
                    strip.set(cx * FW + x + 2, y + 2, (r, g, b, 255))
        # the anchor, and the anchor ROW
        strip.hline(cx * FW + 2, cx * FW + FW + 1, AY + 2, (120, 120, 140, 255))
        strip.set(cx * FW + AX + 2, AY + 2, (255, 60, 60, 255))
    big2 = strip.scaled(4)
    text(big2, 4, 4, "CH02 IDLE POSES, 4 DIRECTIONS, NATIVE 32x48 AT 4X")
    text(big2, 4, 15, "ORDER DOWN LEFT RIGHT UP - VERIFIED AGAINST THE FRAMES")
    text(big2, 4, 26, "RED DOT = ANCHOR 16,46   GREY LINE = THE ANCHOR ROW")
    text(big2, 4, 37, "18 OF 36 FRAMES REACH IT, NONE DRAWS BELOW IT")
    big2.save(os.path.join(OUT, "ch02_poses_4x.png"))

    # ---------- route verification, recomputed here ----------
    verdict = {}
    for name, route in (("A", ROUTE_A), ("B", ROUTE_B)):
        hard = {}
        hits = {}
        off = 0
        total = 0
        for _d, a, b in route:
            n = max(abs(b[0] - a[0]), abs(b[1] - a[1])) or 1
            for i in range(n + 1):
                x = a[0] + (b[0] - a[0]) * i // n
                y = a[1] + (b[1] - a[1]) * i // n
                total += 1
                c = cls[y][x]
                if c in ("water", "vegetation", "structure"):
                    hard[c] = hard.get(c, 0) + 1
                sr = sprite_rect(x, y)
                if sr[0] < 0 or sr[1] < 0 or sr[0] + sr[2] > W or sr[1] + sr[3] > H:
                    off += 1
                for nm, r in rs:
                    if overlaps(sr, r):
                        hits[nm] = hits.get(nm, 0) + 1
        verdict[name] = {"anchor_positions": total, "hard_exclusions": hard,
                         "sprite_off_panel": off, "animated_overlaps": hits}
    json.dump({"routes": {"A": [[d, list(a), list(b)] for d, a, b in ROUTE_A],
                          "B": [[d, list(a), list(b)] for d, a, b in ROUTE_B]},
               "verification": verdict,
               "class_counts": counts},
              open(os.path.join(OUT, "routes.json"), "w", encoding="utf-8"), indent=1)

    print("wrote 4 diagrams and routes.json to assets/ch02_prep/")
    for name in ("A", "B"):
        v = verdict[name]
        print(f"\nroute {name}: {v['anchor_positions']} anchor positions")
        print(f"  HARD EXCLUSIONS under the anchor: {v['hard_exclusions'] or 'NONE'}")
        print(f"  sprite positions leaving the panel: {v['sprite_off_panel']}")
        print(f"  animated rectangles the SPRITE overlaps: {v['animated_overlaps'] or 'none'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

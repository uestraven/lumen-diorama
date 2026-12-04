#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - CH02-P2 depth-calibration diagrams and curve.

READ-ONLY on the artwork; writes only assets/ch02_prep/.

The one measured calibration point is the cottage door: 28 x 54 px, threshold at
y = 243. A 1.9 m door gives 28.4 px/m there, and the project's character scale -
48 px at 1.7 m, derived independently - is 28.2 px/m. They agree within 1%, so a
character standing at the door is drawn at its authored size.

The GRADIENT is not measured and is not presented as if it were. Three attempts
at a second human-scale reference failed; docs/art/M1A_CH02_PERSPECTIVE.md S2
records them.
"""
import importlib.util, json, os
ROOT="/local/home/paulcoh/workplace/lumen/lumen-diorama"
def mod(n,p):
    s=importlib.util.spec_from_file_location(n,os.path.join(ROOT,p))
    m=importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
ai=mod("ai","tools/asset_import.py"); d6=mod("d6","tools/e06c_diagrams.py")
Canvas,text=d6.Canvas,d6.text
bg=ai.read_png(os.path.join(ROOT,"assets/m1a_review/assets/candidate_b/background.png"))
OUT=os.path.join(ROOT,"assets/ch02_prep")
FAR,NEAR,UNITY,MN,MX=193,436,243,42,54
def ideal(y):
    y=max(FAR,min(NEAR,y))
    if y<=UNITY: return MN+((48-MN)*(y-FAR)+(UNITY-FAR)//2)//(UNITY-FAR)
    return 48+((MX-48)*(y-UNITY)+(NEAR-UNITY)//2)//(NEAR-UNITY)
def wfor(h): return (h*32+24)//48
ROUTE_C=[(300,210),(305,250),(322,277),(325,292),(325,295),(324,299),(361,342),
         (319,346),(318,347),(306,351),(235,368),(234,369),(212,387),(211,394),
         (199,436),(246,470)]
SHOW=[("FAR",307,209),("DOOR",282,246),("MID",327,348),("NEAR",213,464)]
cv=Canvas(480,480)
for y in range(480):
    for x in range(480):
        r,g,b,_=bg.pixel(x,y); cv.set(x,y,(r,g,b,255))
# depth bands: one tint per destination height
for y in range(FAR,NEAR+1):
    h=ideal(y)
    shade=(h-MN)*255//(MX-MN)
    for x in range(0,26):
        cv.set(x,y,(shade,255-shade,120,255))
# the measured door: its box and threshold
cv.rect_outline(266,190,28,54,(255,255,0,255))
cv.hline(250,320,243,(255,255,0,255),dash=3)
# route C
for a,b in zip(ROUTE_C,ROUTE_C[1:]):
    n=max(abs(b[0]-a[0]),abs(b[1]-a[1])) or 1
    for i in range(n+1):
        x=a[0]+(b[0]-a[0])*i//n; y=a[1]+(b[1]-a[1])*i//n
        cv.set(x,y,(0,210,255,255)); cv.set(x,y-1,(0,210,255,255))
for x,y in ROUTE_C:
    cv.rect_outline(x-2,y-2,5,5,(255,255,255,255))
# showcase: the sprite box at its perspective size
for lab,x,y in SHOW:
    h=ideal(y); w=wfor(h)
    ax=(16*w+16)//32; ay=(46*h+24)//48
    cv.rect_outline(x-ax,y-ay,w,h,(255,120,255,255))
    for k in range(-3,4):
        cv.set(x+k,y,(255,255,0,255)); cv.set(x,y+k,(255,255,0,255))
text(cv,30,4,"CH02-P2 DEPTH CALIBRATION")
text(cv,30,15,"YELLOW BOX = THE COTTAGE DOOR, 28x54 PX")
text(cv,30,26,"DOOR 54 PX FOR 1.9 M = 28.4 PX/M")
text(cv,30,37,"CHARACTER 48 PX FOR 1.7 M = 28.2 PX/M")
text(cv,30,48,"THEY AGREE WITHIN 1 PERCENT - SO UNITY IS Y=243")
text(cv,30,59,"THE ANCHOR IS MEASURED. THE GRADIENT IS NOT.")
text(cv,30,70,"LEFT STRIP = DEST HEIGHT 42 (GREEN) TO 54 (RED)")
text(cv,30,81,"CYAN = ROUTE C DEPTH SWEEP, 16 WAYPOINTS")
text(cv,30,92,"MAGENTA = SPRITE AT ITS PERSPECTIVE SIZE")
for lab,x,y in SHOW:
    h=ideal(y)
    text(cv,min(x+6,400),max(y-8,100),"%s %dPX %d%%"%(lab,h,(h*100+24)//48))
cv.save(os.path.join(OUT,"annotated_depth_calibration_480.png"))
# the curve, as a plot
pl=Canvas(300,150,(22,24,32,255))
for i,y in enumerate(range(FAR,NEAR+1)):
    px=(y-FAR)*299//(NEAR-FAR)
    h=ideal(y)
    py=149-(h-MN)*149//(MX-MN)
    pl.set(px,py,(90,255,140,255)); pl.set(px,py+1,(90,255,140,255))
ux=(UNITY-FAR)*299//(NEAR-FAR)
pl.vline(ux,0,149,(255,255,0,255),dash=4)
big=pl.scaled(3)
text(big,4,4,"DEST HEIGHT VS GROUND Y - TWO SEGMENTS")
text(big,4,15,"X: Y=193 FAR TO Y=436 NEAR")
text(big,4,26,"Y: 42 PX BOTTOM TO 54 PX TOP")
text(big,4,37,"YELLOW = THE MEASURED UNITY DEPTH 243, 48 PX")
text(big,4,48,"A SINGLE LINE WOULD GIVE 44 PX THERE - THE ONE")
text(big,4,59,"FIGURE THAT IS MEASURED IS THE ONE IT WOULD MISS")
big.save(os.path.join(OUT,"perspective_curve_3x.png"))
json.dump({"far_y":FAR,"near_y":NEAR,"unity_y":UNITY,"min_height":MN,"max_height":MX,
 "door":{"rect":[266,190,28,54],"threshold_y":243,"px_per_m_at_1_90m":round(54/1.90,2)},
 "character_px_per_m":round(48/1.7,2),
 "heights":{str(y):ideal(y) for y in range(FAR,NEAR+1)},
 "route_c":[list(p) for p in ROUTE_C],
 "showcase":[{"label":l,"x":x,"y":y,"height":ideal(y),"width":wfor(ideal(y))} for l,x,y in SHOW]},
 open(os.path.join(OUT,"perspective.json"),"w"),indent=1)
print("wrote annotated_depth_calibration_480.png, perspective_curve_3x.png, perspective.json")
for l,x,y in SHOW:
    h=ideal(y); print(f"  {l:5s} ({x},{y}) -> {wfor(h)}x{h} px, {(h*100+24)//48}%")

# Case v5 concepts (outside only, for review): white + black + blue, M3 screws.
#  C "Instrument"  - white faceplate screwed onto a black tray, black screen pod, blue keys (visible-screw instrument style)
#  D "Field unit"  - black wedge with white screwed-on corner bumpers and a carry handle (field-radio style)
#  E "Sentinel II" - the stand-up unit in white with a black base
import math, os, sys, cadquery as cq
from pulse_case import box, cyl, rrect
from concepts import cone_cut
import concepts_v4 as v4
from concepts_v4 import render, screw_z, pt, XL, XR, YB, YT, Z_MID, Z_BACK, Z_FRONT, x0, x1, y0, y1, BLACK, BLUE, STEEL
WHITE = "#ebe9e3"
MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
v4.OUT = OUT = "../renders/v5_concepts"; os.makedirs(OUT, exist_ok=True)


def mtext(word, size, z_top, x, y, depth=0.6, font=MONO, mirror_x=None):
    t = (cq.Workplane("XY").workplane(offset=z_top - depth).text(word, size, depth + 2, fontPath=font, halign="center", valign="center")
         .translate((x, y, 0)))
    return t.mirror("YZ", (mirror_x, 0, 0)) if mirror_x is not None else t


def mtext_back(word, size, x, y, depth=0.6):       # engraved into the back face (reads correctly from behind)
    t = (cq.Workplane("XY").workplane(offset=Z_BACK - 2).text(word, size, 2 + depth, fontPath=MONO, halign="center", valign="center")
         .translate((x, y, 0)))
    return t.mirror("YZ", (x, 0, 0))


def radar_insert(parts, b, colour=BLUE):
    wx0, wx1, wy0, wy1 = pt.WIN
    b = b.cut(rrect(wx0 - 4, wx1 + 4, wy0 - 4, wy1 + 4, Z_BACK - 1, Z_BACK + pt.WIN_T, 4))
    ins = rrect(wx0 - 4.2, wx1 + 4.2, wy0 - 4.2, wy1 + 4.2, Z_BACK, Z_BACK + pt.WIN_T, 4).faces("<Z").edges().chamfer(0.6)
    for k in range(5):                                      # shallow rings: a radar "lens" look on the outside only
        r = 6 + k * 5
        ring = cq.Workplane("XY").circle(r + 0.5).circle(r).extrude(0.5).translate(((wx0 + wx1) / 2, (wy0 + wy1) / 2, Z_BACK))
        ins = ins.cut(ring)
    parts.append((ins, colour))
    return b


# ------------------------------------------------------------------ C: Instrument
def concept_c():
    parts = []
    ZP = Z_MID - 3.0                                          # faceplate 3 mm thick, on top of the tray
    tray = rrect(XL, XR, YB, YT, Z_BACK, ZP, 6).faces("<Z").edges().chamfer(2.5).faces(">Z").edges().chamfer(0.6)
    tray = tray.cut(box(XL - 1, XR + 1, YB - 1, YB + 0.6, -14, -12.6)).cut(box(XL - 1, XR + 1, YT - 0.6, YT + 1, -14, -12.6))
    tray = tray.cut(box(XR - 0.6, XR + 1, YB, YT, -14, -12.6))
    plate = rrect(XL, XR, YB, YT, ZP, Z_MID, 6).faces(">Z").edges().chamfer(0.8)
    plate = plate.cut(rrect(-58.4, 58.4, -17.4, 48.4, ZP - 1, Z_MID + 1, 5.2))
    # dot grid over the battery side (decor + it shows where the power bank sits)
    pts = [(-125 + i * 6.0, -33 + j * 6.0) for i in range(11) for j in range(12)]
    dots = cq.Workplane("XY").workplane(offset=Z_MID - 0.8).pushPoints(pts).circle(1.3).extrude(2)
    plate = plate.cut(dots)
    plate = plate.cut(mtext("PULSE", 9, Z_MID, -95, 43.0, 0.7))
    plate = plate.cut(mtext("PEOPLE RADAR / 24 GHz", 2.4, Z_MID, -95, -44.5, 0.5))
    plate = plate.cut(mtext("BY LUCA TUREA", 2.4, Z_MID, 41, -44.5, 0.5))
    for i, (bx, w) in enumerate(zip(pt.BTN_X, pt.LABELS)):
        plate = plate.cut(cyl(bx, pt.BTN_Y, ZP - 1, Z_MID + 1, 9.6))
        plate = plate.cut(mtext(w, 2.3, Z_MID, bx, pt.BTN_Y - 9.0, 0.5))
        plate = plate.cut(mtext(f"0{i + 1}", 2.0, Z_MID, bx, pt.BTN_Y + 8.4, 0.4))
        cap = cyl(bx, pt.BTN_Y, ZP + 0.5, Z_MID + 2.4, 9.0).faces(">Z").edges().fillet(1.2)
        parts.append((cap, BLUE))
    for sx, sy in ((XL + 7, YT - 7), (XL + 7, YB + 7), (XR - 7, YT - 7), (XR - 7, YB + 7), (-68, YT - 7), (-68, YB + 7), (25, YB + 7), (62.5 - 7, 0)):
        plate = plate.cut(cyl(sx, sy, Z_MID - 1.2, Z_MID + 2, 6.2))
        parts.append((screw_z(sx, sy, Z_MID - 1.2), STEEL))
    pod = rrect(-58, 58, -17, 48, ZP - 0.5, Z_FRONT, 5).faces(">Z").edges().chamfer(1.4)
    pod = pod.cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 2)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2))
    for k in range(13):
        tx = x0 + 2 + k * (x1 - x0 - 4) / 12
        pod = pod.cut(box(tx - 0.3, tx + 0.3, y0 - 4.6 - (1.0 if k % 3 == 0 else 0), y0 - 3.0, Z_FRONT - 0.5, Z_FRONT + 2))
    pod = pod.cut(mtext("0 m", 1.9, Z_FRONT, x0 + 2.5, y0 - 7.2, 0.4)).cut(mtext("6 m", 1.9, Z_FRONT, x1 - 2.5, y0 - 7.2, 0.4))
    for sx, sy in ((-53, 43), (53, 43), (-53, -12), (53, -12)):
        pod = pod.cut(cyl(sx, sy, Z_FRONT - 1.2, Z_FRONT + 2, 6.2)); parts.append((screw_z(sx, sy, Z_FRONT - 1.2), STEEL))
    tray = radar_insert(parts, tray)
    tray = tray.cut(mtext_back("PULSE / LD2450 + LD2412 / UCL CASA0016", 2.6, 30, -42))
    parts[:0] = [(tray, BLACK), (plate, WHITE), (pod, BLACK)]
    return parts, (((x0 + x1) / 2, (y0 + y1) / 2, 18.4), (0, 0, 1), (61.0, 45.0))


# ------------------------------------------------------------------ D: Field unit
def concept_d():
    parts, screen = v4.concept_a()
    body = parts[0][0]
    keep = []
    for s, c in parts[1:]:                                    # drop A's side rail: the handle replaces it
        bb = s.val().BoundingBox()
        if c == BLUE and bb.xmin > XR - 2:
            continue
        keep.append((s, c))
    body = body.union(box(XR - 1.3, XR, -36, 36, -19, 5))   # fill the rail pocket
    # white corner bumpers (screwed on): wrap each corner of the body
    bumpers = []
    for cx, sx in ((XR, 1), (XL, -1)):
        for cy, sy in ((YT, 1), (YB, -1)):
            ztop = Z_MID + 0.5 if sx > 0 else 0.5
            outer = box(min(cx, cx - sx * 22), max(cx, cx - sx * 22), min(cy, cy - sy * 22), max(cy, cy - sy * 22), Z_BACK - 1.6, ztop)
            outer = outer.translate((sx * 2.2, sy * 2.2, 0)).edges("|Z").fillet(5).faces(">Z or <Z").edges().chamfer(1.0)
            shell = outer.cut(rrect(XL, XR, YB, YT, Z_BACK - 0.01, ztop + 5, 6).union(body))
            for k in range(3):
                g = 6 + k * 4
                shell = shell.cut(box(cx - sx * g - 0.6, cx - sx * g + 0.6, min(cy, cy + sy * 3) - 0, max(cy, cy + sy * 3), Z_BACK - 3, ztop + 2)) if False else shell
            bumpers.append((shell, WHITE))
            hx = cx - sx * 11 + sx * 2.2 * 0
            keep.append((cq.Workplane("XZ").circle(2.75).extrude(-3.0 if sy > 0 else 3.0).translate((hx, cy + sy * 2.2 + (0 if sy > 0 else 0), (Z_BACK + ztop) / 2)), STEEL))
    # white carry handle along the top edge, on two screwed posts
    hz0, hz1 = -17.0, -3.0
    hy0 = YT + 2.0
    handle = (rrect(-104, 26, hy0 + 10, hy0 + 18, hz0, hz1, 3).edges("|Z").fillet(0.01) if False else
              box(-104, 26, hy0 + 10, hy0 + 18, hz0, hz1).edges("|X").fillet(3.0))
    for px in (-96, 18):
        handle = handle.union(box(px - 8, px + 8, hy0 - 2.2, hy0 + 11, hz0, hz1).edges("|Y").fillet(2.5))
    for k in range(7):
        gx = -84 + k * 14
        handle = handle.cut(box(gx - 0.7, gx + 0.7, hy0 + 17.2, hy0 + 19, hz0 - 1, hz1 + 1))
    bumpers.append((handle, WHITE))
    for px in (-96, 18):
        keep.append((cq.Workplane("XZ").circle(2.75).extrude(-3.0).translate((px, hy0 + 18 + 3.0, (hz0 + hz1) / 2)), STEEL))
    body = radar_insert(keep, body)
    return [(body, BLACK)] + bumpers + keep, screen


# ------------------------------------------------------------------ E: Sentinel II
def concept_e():
    parts, screen = v4.concept_b()
    out = []
    for i, (s, c) in enumerate(parts):
        bb = s.val().BoundingBox()
        if c == BLACK and bb.zmax > 60:      # the body -> white
            c = WHITE
        elif c == BLUE and bb.zmax > 60 and bb.ymin < -10 and (bb.xmax - bb.xmin) > 60:   # screen bezel -> black
            c = BLACK
        out.append((s, c))
    return out, screen


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "cde"
    if "c" in which:
        p, s = concept_c()
        render(p, s, "C_instrument_front", [(40, -230, 260), (-34, 0, 0), (0, 1, 0)])
        render(p, s, "C_instrument_back", [(-60, -150, -290), (-34, 0, -10), (0, 1, 0)])
    if "d" in which:
        p, s = concept_d()
        render(p, s, "D_field_front", [(40, -250, 250), (-34, 10, 0), (0, 1, 0)])
        render(p, s, "D_field_back", [(-60, -170, -290), (-34, 10, -10), (0, 1, 0)])
    if "e" in which:
        p, s = concept_e()
        render(p, s, "E_sentinel2_front", [(170, -300, 170), (0, 0, 70), (0, 0, 1)])
        render(p, s, "E_sentinel2_back", [(-200, 280, 160), (0, 0, 65), (0, 0, 1)])

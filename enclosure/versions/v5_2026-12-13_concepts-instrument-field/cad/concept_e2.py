# Refined concept E: tablet wedge with details (outside only, for review)
import math, os, cadquery as cq
import pulse_case as pc
from pulse_case import box, cyl, rrect, Z_FRONT, Z_BACK
from concepts import cone_cut, text
from concepts_tablet import render, XL, XR, YB, YT, Z_MID
x0, x1, y0, y1 = pc.SCREEN_WIN
FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
A = math.degrees(math.atan2(Z_MID + 1 - (-2.0), -80 - (XL - 1)))   # slope angle of the wedge


def on_slope(x_from, x_to, ya, yb_, depth=0.7):
    """Groove following the wedge surface between two x positions."""
    L = (x_to - x_from) / math.cos(math.radians(A))
    zs = -2.0 + (x_from - (XL - 1)) * math.tan(math.radians(A))
    return box(0, L, ya, yb_, -depth, 6).rotate((0, 0, 0), (0, 1, 0), -A).translate((x_from, 0, zs))


def trace(pts, y0w, z, w=1.2, d=0.6):
    out = None
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        L = math.hypot(bx - ax, by - ay); ang = math.degrees(math.atan2(by - ay, bx - ax))
        s = box(0, L, -w / 2, w / 2, z - d, z + 2).rotate((0, 0, 0), (0, 0, 1), ang).translate((ax, y0w + ay, 0))
        out = s if out is None else out.union(s)
    for ax, ay in pts:
        out = out.union(cyl(ax, y0w + ay, z - d, z + 2, w))
    return out


def e2():
    b = rrect(XL, XR, YB, YT, Z_BACK, Z_MID, 10).faces(">Z").edges().chamfer(3.0).faces("<Z").edges().fillet(5.0)
    cut = (cq.Workplane("XZ").polyline([(-66, Z_MID + 1), (-80, Z_MID + 1), (XL - 1, -2.0), (XL - 1, Z_MID + 20), (-66, Z_MID + 20)])
           .close().extrude(-(YT - YB + 10)).translate((0, YB - 5, 0)))
    b = b.cut(cut)
    # shadow line where the halves meet
    b = b.cut(rrect(XL - 2, XR + 2, YB - 2, YT + 2, -6.8, -5.2, 10).cut(rrect(XL + 0.8, XR - 0.8, YB + 0.8, YT - 0.8, -8, -4, 9.2)))
    # screen housing with chamfer, bolt heads, range ticks and a sun visor
    head = rrect(-58, 58, -15, YT - 3, Z_MID - 1, Z_FRONT, 6).faces(">Z").edges().chamfer(2.5)
    b = b.union(head).cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 2)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2))
    vis = (cq.Workplane("YZ").polyline([(y1 + 0.5, Z_FRONT - 0.5), (YT - 3.5, Z_FRONT - 0.5), (YT - 3.5, Z_FRONT + 4.5), (y1 + 2.5, Z_FRONT + 1.6)])
           .close().extrude(x1 - x0 + 12).translate((x0 - 6, 0, 0)))
    vis = vis.edges("|Y").chamfer(1.2) if False else vis
    b = b.union(vis)
    for hx, hy in ((-52, YT - 9), (52, YT - 9), (-52, -9), (52, -9)):
        b = b.union(cyl(hx, hy, Z_FRONT - 1, Z_FRONT + 0.9, 5.5)).cut(box(hx - 2, hx + 2, hy - 0.45, hy + 0.45, Z_FRONT + 0.4, Z_FRONT + 2))
    for k in range(13):
        tx = x0 + 2 + k * (x1 - x0 - 4) / 12
        b = b.cut(box(tx - 0.35, tx + 0.35, y0 - 4.2 - (1.2 if k % 3 == 0 else 0), y0 - 2.6, Z_FRONT - 0.5, Z_FRONT + 2))
    b = b.cut(text("24 GHz", 2.6, Z_FRONT, x1 - 4, y0 - 7.5, 0.5))
    b = b.cut(text("RANGE", 2.6, Z_FRONT, x0 + 5, y0 - 7.5, 0.5))
    # button guard + labels
    bar = rrect(pc.BTN_X[0] - 7, pc.BTN_X[-1] + 7, pc.BTN_Y - 7, pc.BTN_Y + 7, Z_MID - 1, Z_MID + 2.5, 3).faces(">Z").edges().chamfer(0.8)
    b = b.union(bar)
    for bx, w in zip(pc.BTN_X, ["FAR", "NEAR", "PAGE", "ACTION"]):
        b = b.cut(rrect(bx - 4.6, bx + 4.6, pc.BTN_Y - 4.6, pc.BTN_Y + 4.6, Z_MID + 1.0, Z_MID + 5, 1.5))
        b = b.union(rrect(bx - 3.6, bx + 3.6, pc.BTN_Y - 3.6, pc.BTN_Y + 3.6, Z_MID + 1.0, Z_MID + 3.2, 1.0))
        b = b.cut(text(w, 2.8, Z_MID, bx + (0.8 if w == "ACTION" else 0), pc.BTN_Y - 10.5, 0.6))
    # logo + name on the flat strip
    b = b.cut(text("PULSE", 11, Z_MID, -54, -24, 0.8))
    b = b.cut(text("BY LUCA TUREA", 3.4, Z_MID, -54, -33.5, 0.6))
    # heartbeat trace along the bottom, from the wedge to the right edge
    pts = [(-78, 0), (-62, 0), (-58, 2.0), (-55.5, -1.2), (-52.5, 6.5), (-49.5, -2.6), (-46.5, 1.6), (-44, 0), (56, 0)]
    b = b.cut(trace(pts, -46.5, Z_MID))
    # wedge: grip grooves (long/short), radar sweep badge
    for k in range(9):
        yy = -40 + k * 9.5
        b = b.cut(on_slope(XL + 6 if k % 2 == 0 else XL + 16, -90, yy - 1.0, yy + 1.0))
    # armour blocks on the right corners
    for cy_ in (YT, YB):
        s = 1 if cy_ > 0 else -1
        arm = rrect(XR - 14, XR + 1.8, cy_ - s * 22 if s > 0 else cy_, cy_ if s > 0 else cy_ + 22, Z_BACK + 4, Z_MID - 4, 4).edges(">X").chamfer(1.0) \
            if False else rrect(XR - 2, XR + 1.8, min(cy_, cy_ - s * 24), max(cy_, cy_ - s * 24), Z_BACK + 5, Z_MID - 5, 1.5)
        for k in range(3):
            g0 = min(cy_, cy_ - s * 24) + 6 + k * 5
            arm = arm.cut(box(XR, XR + 3, g0, g0 + 1.4, Z_BACK, Z_MID))
        b = b.union(arm)
    # vent grooves on the right side near the ESP32
    for k in range(6):
        zz = -18 + k * 3.4
        b = b.cut(box(XR - 0.8, XR + 3, -14, 16, zz, zz + 1.4))
    return b


if __name__ == "__main__":
    s = e2()
    render(s, "E2_tablet_wedge", [(-70, -250, 250), (-34, 0, -3), (0, 1, 0)])
    render(s, "E2_tablet_wedge_close", [(-90, -110, 110), (-40, -20, 5), (0, 1, 0)])
    render(s, "E2_tablet_wedge_front", [(-34, -20, 420), (-34, 0, 0), (0, 1, 0)])

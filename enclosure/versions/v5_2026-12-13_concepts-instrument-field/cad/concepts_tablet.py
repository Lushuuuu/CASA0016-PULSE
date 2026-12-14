# Quick outside-only concepts: power bank beside the board (tablet layout). Not printable parts.
import cadquery as cq, pyvista as pv, os
import pulse_case as pc
from pulse_case import box, cyl, rrect, Z_FRONT, Z_BACK
from concepts import cone_cut, text, OUT
pv.OFF_SCREEN = True
x0, x1, y0, y1 = pc.SCREEN_WIN
XL, XR, YB, YT = -132.0, 63.6, -51.0, 51.0      # outside: bank 97 x 64 on the left, board on the right
Z_MID = 13.0


def tablet(wedge):
    b = rrect(XL, XR, YB, YT, Z_BACK, Z_MID, 10).faces(">Z").edges().chamfer(3.0).faces("<Z").edges().fillet(5.0)
    if wedge:   # the bank side is much thinner: the front slopes down from the board to the left edge
        cut = (cq.Workplane("XZ").polyline([(-66, Z_MID + 1), (-80, Z_MID + 1), (XL - 1, -2.0), (XL - 1, Z_MID + 20), (-66, Z_MID + 20)])
               .close().extrude(-(YT - YB + 10)).translate((0, YB - 5, 0)))
        b = b.cut(cut)
    # raised screen head over the board
    head = rrect(-58, 58, -15, YT - 3, Z_MID - 1, Z_FRONT, 6).faces(">Z").edges().chamfer(2.5)
    b = b.union(head).cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 2)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2))
    visor = (cq.Workplane("YZ").polyline([(y1 - 2, Z_FRONT - 0.5), (YT - 3, Z_FRONT - 0.5), (YT - 3, Z_FRONT + 5), (y1 + 1, Z_FRONT + 2.5)])
             .close().extrude(x1 - x0 + 16).translate((x0 - 8, 0, 0)))
    b = b.union(visor)
    for hx, hy in ((-52, YT - 9), (52, YT - 9), (-52, -9), (52, -9)):
        b = b.union(cyl(hx, hy, Z_FRONT - 1, Z_FRONT + 1.0, 5.5)).cut(box(hx - 2, hx + 2, hy - 0.45, hy + 0.45, Z_FRONT + 0.5, Z_FRONT + 2))
    # buttons in a guard bar with labels
    bar = rrect(pc.BTN_X[0] - 7, pc.BTN_X[-1] + 7, pc.BTN_Y - 7, pc.BTN_Y + 7, Z_MID - 1, Z_MID + 2.5, 3).faces(">Z").edges().chamfer(0.8)
    b = b.union(bar)
    for bx, w in zip(pc.BTN_X, ["FAR", "NEAR", "PAGE", "ACTION"]):
        b = b.cut(rrect(bx - 4.6, bx + 4.6, pc.BTN_Y - 4.6, pc.BTN_Y + 4.6, Z_MID + 1.0, Z_MID + 5, 1.5))
        b = b.union(rrect(bx - 3.6, bx + 3.6, pc.BTN_Y - 3.6, pc.BTN_Y + 3.6, Z_MID + 1.0, Z_MID + 3.2, 1.0))
        b = b.cut(text(w, 2.8, Z_MID, bx, pc.BTN_Y - 10.5, 0.6))
    # bank side: radar badge + logo + grip ribs on the left edge
    zf = -2.0 if wedge else Z_MID
    cx, cy = -98.0, 8.0
    if not wedge:
        badge = cyl(cx, cy, Z_MID - 1, Z_MID + 2.5, 44).faces(">Z").edges().chamfer(1.0)
        b = b.union(badge)
        for r in (7, 13, 19):
            b = b.cut(cyl(cx, cy, Z_MID + 1.9, Z_MID + 4, 2 * r + 1.2).cut(cyl(cx, cy, Z_MID, Z_MID + 6, 2 * r - 1.2)))
        b = b.cut(box(cx - 0.6, cx + 0.6, cy, cy + 21, Z_MID + 1.9, Z_MID + 4))
        b = b.cut(text("PULSE", 9, Z_MID, cx, -32, 0.7))
    else:
        for k in range(7):
            yy = -36 + k * 12
            b = b.cut(rrect(-128, -86, yy - 1.2, yy + 1.2, -20, 30, 1.1).rotate((-100, yy, 0), (-100, yy + 1, 0), -13))
        b = b.cut(text("PULSE", 8, 13.0, -40, -45, 0.6))
    # corner bumpers
    for (cxx, cyy) in ((XL, YT), (XL, YB), (XR, YT), (XR, YB)):
        b = b.union(cyl(cxx - (6 if cxx > 0 else -6), cyy - (6 if cyy > 0 else -6), Z_BACK + 3, (Z_MID if cxx > 0 or not wedge else -4) - 3, 16)
                    .cut(cyl(cxx - (6 if cxx > 0 else -6), cyy - (6 if cyy > 0 else -6), Z_BACK, Z_FRONT + 30, 13.6)
                    ).intersect(box(min(cxx, cxx + (-14 if cxx > 0 else 14)), max(cxx, cxx + (-14 if cxx > 0 else 14)) + (2 if cxx > 0 else 0) - (0 if cxx > 0 else 2),
                                    min(cyy, cyy + (-14 if cyy > 0 else 14)) - (0 if cyy > 0 else 2), max(cyy, cyy + (-14 if cyy > 0 else 14)) + (2 if cyy > 0 else 0),
                                    Z_BACK - 1, Z_FRONT + 2)))
    return b


def render(shape, name, cam, size=(1700, 1100)):
    f = f"/tmp/{name}.stl"
    cq.exporters.export(shape, f, tolerance=0.05, angularTolerance=0.15)
    m = pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=35)
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#f4f4f2", top="#d9dbe0")
    p.add_mesh(m, color="#ecebe6", smooth_shading=True, specular=0.08, ambient=0.28, diffuse=0.75)
    cq.exporters.export(box(x0 + 0.5, x1 - 0.5, y0 + 0.5, y1 - 0.5, 18.0, 18.2), "/tmp/scr.stl")
    p.add_mesh(pv.read("/tmp/scr.stl"), color="#0c1512", specular=0.8)
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(OUT, name + ".png")); p.close(); print("saved", name)


cam = [(30, -230, 300), (-34, 0, -3), (0, 1, 0)]
render(tablet(False), "D_tablet_flat", cam)
render(tablet(True), "E_tablet_wedge", [(-60, -260, 260), (-34, 0, -3), (0, 1, 0)])

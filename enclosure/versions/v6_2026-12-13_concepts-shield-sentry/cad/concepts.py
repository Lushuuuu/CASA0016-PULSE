# Quick outside-only concept models for the PULSE case (style exploration, not printable parts).
import math, os
import cadquery as cq
import pyvista as pv
import pulse_case as pc
from pulse_case import box, cyl, rrect, prism, W, WG, TOP, BOT, Z_FRONT, Z_BACK

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "renders", "concepts")
os.makedirs(OUT, exist_ok=True)
pv.OFF_SCREEN = True
FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
x0, x1, y0, y1 = pc.SCREEN_WIN


def cone_cut(xa, xb, ya, yb, z_in, depth, r=2.0):
    return (cq.Workplane("XY").workplane(offset=z_in).sketch().rect(xb - xa, yb - ya).vertices().fillet(r).finalize()
            .extrude(depth, taper=-40).translate(((xa + xb) / 2, (ya + yb) / 2, 0)))


def step_grip(body, z_grip, y_top=-46.0, y_bot=-60.0, z_from=None):
    z_from = Z_FRONT if z_from is None else z_from
    pts = [(y_top, 90), (y_top, z_from + 0.01), (y_bot, z_grip), (-300, z_grip), (-300, 90)]
    cut = cq.Workplane("YZ").polyline(pts).close().extrude(300).translate((-150, 0, 0))
    return body.cut(cut)


# The screen glass is 18 mm above the board, the button tips only 5 mm. So the screen "head" is the tallest
# part (front at 21) and everything below the screen steps down: button deck at 13, grip lower still.
Z_MID = 13.0
Y_HEAD = -16.0


def text(word, size, z, x, y, depth=0.8):
    return (cq.Workplane("XY").workplane(offset=z - depth)
            .text(word, size, depth + 2, fontPath=FONT, halign="center", valign="center").translate((x, y, 0)))


# ---------------------------------------------------------------- A: tactical scanner
def concept_a():
    b = prism(0, Z_BACK, Z_MID).faces(">Z").edges().chamfer(4.0).faces("<Z").edges().chamfer(4.0)
    b = step_grip(b, 6.0, -48, -55, Z_MID)
    # screen head: an armoured block standing out of the body, with a sun visor over the top
    head = rrect(-W + 2, W - 2, Y_HEAD, TOP + 2, Z_MID - 1, Z_FRONT, 6).faces(">Z").edges().chamfer(3.0)
    head = head.edges("|Z").fillet(1.0) if False else head
    visor = (cq.Workplane("YZ").polyline([(y1 - 2, Z_FRONT - 0.5), (TOP + 2, Z_FRONT - 0.5), (TOP + 2, Z_FRONT + 7), (y1 + 1, Z_FRONT + 3)])
             .close().extrude(x1 - x0 + 20).translate((x0 - 10, 0, 0)))
    b = b.union(head).union(visor)
    b = b.cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 2)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2))
    # bolt heads on the head corners
    for hx, hy in ((-W + 9, TOP - 6), (W - 9, TOP - 6), (-W + 9, Y_HEAD + 6), (W - 9, Y_HEAD + 6)):
        b = b.union(cyl(hx, hy, Z_FRONT - 1, Z_FRONT + 1.2, 6.0)).cut(box(hx - 2.2, hx + 2.2, hy - 0.5, hy + 0.5, Z_FRONT + 0.6, Z_FRONT + 2))
    # button guard bar with dividers on the lower deck
    bar = rrect(pc.BTN_X[0] - 7, pc.BTN_X[-1] + 7, pc.BTN_Y - 7, pc.BTN_Y + 7, Z_MID - 1, Z_MID + 3, 3).faces(">Z").edges().chamfer(1.0)
    b = b.union(bar)
    for bx in pc.BTN_X:
        b = b.cut(rrect(bx - 4.6, bx + 4.6, pc.BTN_Y - 4.6, pc.BTN_Y + 4.6, Z_MID + 1.5, Z_MID + 5, 1.5))
        b = b.union(rrect(bx - 3.6, bx + 3.6, pc.BTN_Y - 3.6, pc.BTN_Y + 3.6, Z_MID + 1.5, Z_MID + 3.6, 1.0))
    # corner bumpers on the top section
    for sx in (-1, 1):
        for yy0, yy1 in ((22, TOP), (-44, -26)):
            bump = rrect(sx * W - 2.6, sx * W + 2.6, yy0, yy1, Z_BACK + 4, Z_MID - 3, 2.0)
            for k in range(3):
                bump = bump.cut(box(sx * W - 3, sx * W + 3, yy0 + 4 + k * 4, yy0 + 5.2 + k * 4, Z_BACK, Z_FRONT))
            b = b.union(bump)
    # grip ribs
    for sx in (-1, 1):
        for k in range(6):
            yy = -68 - k * 7
            b = b.union(rrect(sx * WG - 1.6, sx * WG + 1.6, yy - 1.2, yy + 1.2, Z_BACK + 5, 2, 1.1))
    # antenna stub on the top left
    stub = cyl(-44, TOP + 6, -16, -2, 9).rotate((-44, TOP, -9), (1, TOP, -9), 0)
    stub = cq.Workplane("XZ").circle(4.5).extrude(-14).translate((-44, TOP - 2, -9)).faces(">Y").chamfer(1.5)
    b = b.union(stub)
    # grip front: stencil logo + vent slots
    b = b.cut(text("PULSE", 13, 6.0, 0, -88))
    for k in range(5):
        b = b.cut(rrect(-30 + k * 13, -22 + k * 13, -72, -66, 4.5, 8, 1.0))
    return b


# ---------------------------------------------------------------- B: retro-tech
def concept_b():
    b = prism(0, Z_BACK, Z_MID).faces(">Z").edges().fillet(6.0).faces("<Z").edges().fillet(5.0)
    zt = Z_FRONT + 1.0
    slab = rrect(-52, x1 + 10, Y_HEAD, TOP - 3, Z_MID - 1, zt, 3).faces(">Z").edges().chamfer(0.8)
    b = b.union(slab).cut(rrect(x0, x1, y0, y1, zt - 6, zt + 10, 1.5))
    b = b.cut(text("PULSE  24 GHZ", 3.2, zt, -40, y0 - 2, 0.6).rotate((-40, y0 - 2, 0), (-40, y0 - 2, 1), 90))
    for bx in pc.BTN_X:
        b = b.union(cyl(bx, pc.BTN_Y, Z_MID - 1, Z_MID + 2.5, 10.5)).cut(cyl(bx, pc.BTN_Y, Z_MID + 1, Z_MID + 4, 8.0))
        b = b.union(cyl(bx, pc.BTN_Y, Z_MID + 1, Z_MID + 3.5, 7.0))
    dial = cyl(22, -80, Z_MID - 1, Z_MID + 3.5, 40).faces(">Z").edges().chamfer(1.0)
    b = b.union(dial)
    for r in (6, 12, 18):
        b = b.cut(cyl(22, -80, Z_MID + 2.8, Z_MID + 5, 2 * r + 1.2).cut(cyl(22, -80, Z_MID, Z_MID + 6, 2 * r - 1.2)))
    b = b.cut(box(21.4, 22.6, -80, -61, Z_MID + 2.8, Z_MID + 5))
    for i in range(5):
        for j in range(8):
            b = b.cut(cyl(-40 + i * 6, -56 - j * 6, Z_MID - 0.8, Z_MID + 1, 2.2))
    return b


# ---------------------------------------------------------------- C: sculpted
def concept_c():
    b = prism(0, Z_BACK, Z_MID).faces(">Z").edges().fillet(9.0).faces("<Z").edges().fillet(6.0)
    b = step_grip(b, 4.0, -46, -62, Z_MID)
    mound = (cq.Workplane("XY").workplane(offset=Z_MID - 1).sketch().rect(118, 60).vertices().fillet(14).finalize()
             .extrude(Z_FRONT - Z_MID + 1, taper=22).translate((0, 13, 0)))
    try:
        mound = mound.faces(">Z").edges().fillet(3.0)
    except Exception:
        pass
    b = b.union(mound).cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 3)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2, 3))
    for bx in pc.BTN_X:
        b = b.cut(cyl(bx, pc.BTN_Y, Z_MID - 1.5, Z_MID + 2, 10.5))
        b = b.union(cyl(bx, pc.BTN_Y, Z_MID - 1.5, Z_MID + 0.8, 8.0).faces(">Z").edges().fillet(1.2))
    thumb = cq.Workplane("XY").sphere(40).translate((0, -84, 4.0 + 38.5))
    b = b.cut(thumb)
    b = b.cut(text("PULSE", 9, 4.0, 0, -104, 0.6))
    return b


def render(shape, name, cam):
    f = f"/tmp/concept_{name}.stl"
    cq.exporters.export(shape, f, tolerance=0.05, angularTolerance=0.15)
    m = pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=35)
    p = pv.Plotter(off_screen=True, window_size=(1400, 1400), lighting="light kit")
    p.set_background("#f4f4f2", top="#d9dbe0")
    p.add_mesh(m, color="#ecebe6", smooth_shading=True, specular=0.08, ambient=0.28, diffuse=0.75)
    sc = box(x0 + 0.5, x1 - 0.5, y0 + 0.5, y1 - 0.5, 18.0, 18.2)
    cq.exporters.export(sc, "/tmp/concept_screen.stl")
    p.add_mesh(pv.read("/tmp/concept_screen.stl"), color="#0c1512", specular=0.8)
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(OUT, name + ".png"))
    p.close()
    print("saved", name)


if __name__ == "__main__":
    cam = [(200, -40, 330), (0, -34, 0), (0, 1, 0)]
    render(concept_a(), "A_tactical", cam)
    render(concept_b(), "B_retro_tech", cam)
    render(concept_c(), "C_sculpted", cam)

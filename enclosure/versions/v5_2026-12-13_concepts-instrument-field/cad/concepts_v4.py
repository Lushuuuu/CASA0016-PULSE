# Case v4 concepts (outside only, for review): black PLA with separate blue parts, M3 screws.
# A "Wedge Mk2": the proven tablet layout restyled.  B "Sentinel": a new stand-up shape.
import math, os, sys, cadquery as cq, pyvista as pv
from pulse_case import box, cyl, rrect
from concepts import cone_cut, text
import pulse_tablet as pt
XL, XR, YB, YT, Z_MID = pt.XL, pt.XR, pt.YB, pt.YT, pt.Z_MID
FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
A_SLOPE = math.degrees(math.atan2(Z_MID + 1 - (-2.0), -80 - (XL - 1)))


def on_slope(x_from, x_to, ya, yb_, depth=0.7):
    L = (x_to - x_from) / math.cos(math.radians(A_SLOPE))
    zs = -2.0 + (x_from - (XL - 1)) * math.tan(math.radians(A_SLOPE))
    return box(0, L, ya, yb_, -depth, 6).rotate((0, 0, 0), (0, 1, 0), -A_SLOPE).translate((x_from, 0, zs))
OUT = "../renders/v4_concepts"; os.makedirs(OUT, exist_ok=True)
Z_BACK, Z_FRONT, Z_SPLIT = pt.Z_BACK, pt.Z_FRONT, pt.Z_SPLIT
x0, x1, y0, y1 = pt.SCREEN_WIN
BLACK, BLUE, STEEL, GLASS = "#26272b", "#1e6fe0", "#a9abb0", "#0b0f0d"


def hexsocket(x, y, z, axis="z"):
    return cq.Workplane("XY").polygon(6, 2.9).extrude(2).translate((x, y, z - 1.6))


def screw_z(x, y, z):            # M3 socket head lying on a face that points +Z
    return cyl(x, y, z, z + 3.0, 5.5).faces(">Z").edges().fillet(0.5).cut(hexsocket(x, y, z + 3.0))


# ------------------------------------------------------------------ concept A: Wedge Mk2
def concept_a():
    parts = []
    b = rrect(XL, XR, YB, YT, Z_BACK, Z_MID, 6).faces(">Z").edges().chamfer(3.5).faces("<Z").edges().chamfer(2.5)
    cut = (cq.Workplane("XZ").polyline([(-66, Z_MID + 1), (-80, Z_MID + 1), (XL - 1, -2.0), (XL - 1, Z_MID + 20), (-66, Z_MID + 20)])
           .close().extrude(-(YT - YB + 10)).translate((0, YB - 5, 0)))
    b = b.cut(cut)
    b = b.cut(rrect(XL - 2, XR + 2, YB - 2, YT + 2, Z_SPLIT - 0.6, Z_SPLIT + 0.6, 4).cut(rrect(XL + 0.7, XR - 0.7, YB + 0.7, YT - 0.7, -9, -3, 3.3)))
    head = rrect(-58, 58, -17, 48, Z_MID - 1, Z_FRONT, 5).faces(">Z").edges().chamfer(2.6)
    b = b.union(head)
    b = b.cut(rrect(x0, x1, y0, y1, Z_FRONT - 6, Z_FRONT + 20, 2)).cut(cone_cut(x0, x1, y0, y1, Z_FRONT - 2.0, 2.2))
    # vents running down the slope
    for k in range(7):
        yy = -36 + k * 12
        b = b.cut(on_slope(-128, -84, yy - 1.2, yy + 1.2, 0.9))
    # button island + engraved labels
    isl = rrect(pt.BTN_X[0] - 7, pt.BTN_X[-1] + 7, pt.BTN_Y - 7, pt.BTN_Y + 7, Z_MID - 1, Z_MID + 1.6, 2).faces(">Z").edges().chamfer(0.8)
    b = b.union(isl)
    for bx, w in zip(pt.BTN_X, pt.LABELS):
        b = b.cut(rrect(bx - 4.8, bx + 4.8, pt.BTN_Y - 4.8, pt.BTN_Y + 4.8, Z_MID - 0.5, Z_MID + 5, 1.5))
        b = b.cut(text(w, 2.6, Z_MID, bx + (0.8 if w == "ACTION" else 0), pt.BTN_Y - 11.5, 0.6))
        parts.append((rrect(bx - 3.9, bx + 3.9, pt.BTN_Y - 3.9, pt.BTN_Y + 3.9, Z_MID, Z_MID + 3.4, 1.2).faces(">Z").edges().chamfer(0.7), BLUE))
    b = b.cut(text("PULSE", 9.5, Z_MID, 41, -27, 0.8)).cut(text("BY LUCA TUREA", 3.0, Z_MID, 41, -36.5, 0.6))
    # blue side rail in a pocket on the right edge
    b = b.cut(box(XR - 1.2, XR + 2, -36, 36, -19, 5))
    parts.append((box(XR - 1.2, XR + 0.6, -35.6, 35.6, -18.6, 4.6).edges("|X").chamfer(0.5), BLUE))
    # deck screws (M3 from the front into back-shell pillars)
    for sx, sy in ((XR - 8, YT - 8), (XR - 8, YB + 8), (-70, YT - 7), (-70, YB + 7)):
        b = b.cut(cyl(sx, sy, Z_MID - 1.6, Z_MID + 5, 6.2))
        parts.append((screw_z(sx, sy, Z_MID - 1.6), STEEL))
    # blue bezel around the screen, held by 4 screws
    bz = rrect(-55, 55, -14, 45, Z_FRONT, Z_FRONT + 2.4, 3).faces(">Z").edges().chamfer(1.2)
    bz = bz.cut(rrect(x0 - 2.5, x1 + 2.5, y0 - 2.5, y1 + 2.5, Z_FRONT - 1, Z_FRONT + 5, 2.5))
    for k in range(9):                                       # range ticks along the top band of the bezel
        tx = x0 + 2 + k * 4.0
        bz = bz.cut(box(tx - 0.35, tx + 0.35, 39.5 - (1.4 if k % 4 == 0 else 0), 43.0, Z_FRONT + 1.8, Z_FRONT + 4))
    bz = bz.cut(text("24 GHz mmWave", 2.4, Z_FRONT + 2.4, 33, 41.5, 0.5))
    for sx, sy in ((-50, 40), (50, 40), (-50, -9), (50, -9)):
        bz = bz.cut(cyl(sx, sy, Z_FRONT + 0.8, Z_FRONT + 5, 6.2))
        parts.append((screw_z(sx, sy, Z_FRONT + 0.8), STEEL))
    parts.append((bz, BLUE))
    # back: radar window with a blue frame, kickstand outline
    wx0, wx1, wy0, wy1 = pt.WIN
    b = b.cut(rrect(wx0, wx1, wy0, wy1, Z_BACK - 1, Z_BACK + 1.0, 3))
    fr = rrect(wx0 - 6, wx1 + 6, wy0 - 6, wy1 + 6, Z_BACK - 2.0, Z_BACK + 0.01, 4).faces("<Z").edges().chamfer(0.8)
    fr = fr.cut(rrect(wx0, wx1, wy0, wy1, Z_BACK - 3, Z_BACK + 1, 3))
    cxw = (wx0 + wx1) / 2
    lab = (cq.Workplane("XY").workplane(offset=Z_BACK - 3.0).text("RADAR", 2.6, 1.5, fontPath=FONT, halign="center", valign="center")
           .translate((cxw, wy0 - 3.2, 0)).mirror("YZ", (cxw, 0, 0)))
    fr = fr.cut(lab)
    parts.append((fr, BLUE))
    b = b.cut(rrect(pt.KS_XC - 22, pt.KS_XC + 22, -38, 43.5, Z_BACK - 1, Z_BACK + 1.2, 3))
    leg = rrect(pt.KS_XC - 21.4, pt.KS_XC + 21.4, -37.4, 43.1, Z_BACK + 0.2, Z_BACK + 1.2, 2.6).faces("<Z").edges().chamfer(0.4)
    for k in range(6):                                         # grip ribs on the blue leg
        gy = -30 + k * 6
        leg = leg.cut(box(pt.KS_XC - 15, pt.KS_XC + 15, gy - 0.6, gy + 0.6, Z_BACK - 1, Z_BACK + 0.6))
    parts.append((leg, BLUE))
    for k in range(9):                                         # fine grooves across the PCB side of the back
        gy = -40 + k * 10
        b = b.cut(box(12, XR - 8, gy - 0.5, gy + 0.5, Z_BACK - 1, Z_BACK + 0.6))
    nm = (cq.Workplane("XY").workplane(offset=Z_BACK - 1).text("PULSE", 8, 1.6, fontPath=FONT, halign="center", valign="center")
          .translate((-24, -44, 0)).mirror("YZ", (-24, 0, 0)))
    b = b.cut(nm)
    parts.insert(0, (b, BLACK))
    screen = ((x0 + x1) / 2, (y0 + y1) / 2, 18.4), (0, 0, 1), (61.0, 45.0)
    return parts, screen


# ------------------------------------------------------------------ concept B: Sentinel (stands by itself)
TILT = -12.0          # the body leans back, away from the user


def concept_b():
    parts = []
    W, D, H = 66.0, 24.0, 116.0          # body half-width, half-depth, height
    base = rrect(-74, 74, -46, 46, 0, 20, 8).faces(">Z").edges().chamfer(3.0).faces("<Z").edges().chamfer(1.5)
    for k in range(5):                                          # grip grooves on the base sides
        base = base.cut(box(-80, 80, -50 + 0, -50 + 0, 0, 0)) if False else base
    for sx in (-62, 62):
        for sy in (-34, 34):
            base = base.cut(cyl(sx, sy, 17.6, 25, 6.2)); parts.append((screw_z(sx, sy, 17.6), STEEL))
    base = base.cut(text("PULSE", 7, 20, 0, -37, 0.7)).cut(text("BY LUCA TUREA", 2.8, 20, 0, -43.0, 0.5))
    parts.append((base, BLACK))
    band = rrect(-70, 70, -30, 30, 20, 23.5, 6).faces(">Z").edges().chamfer(1.0)
    parts.append((band, BLUE))
    # body built upright (front face = -Y toward the user), then tilted about the hinge line
    body = box(-W, W, -D, D, 0, H).edges("|Y").chamfer(6.0).edges("|Z").chamfer(2.0)
    sx0, sx1, sz0, sz1 = -31.5, 31.5, 52, 97.5                  # screen window on the front face
    body = body.cut(box(sx0, sx1, -D - 5, -D + 6, sz0, sz1).edges("|Y").fillet(2.0))
    # buttons row under the screen + labels engraved on the front face
    # buttons sit over the PCB's switches: 11.5 mm apart, 43.5 mm below the screen centre (as on the board)
    scx = (pt.SCREEN_WIN[0] + pt.SCREEN_WIN[1]) / 2
    bzc = (sz0 + sz1) / 2 - (((pt.SCREEN_WIN[2] + pt.SCREEN_WIN[3]) / 2) - pt.BTN_Y)
    isl = box(pt.BTN_X[0] - scx - 7.5, pt.BTN_X[-1] - scx + 7.5, -D - 1.6, -D + 0.01, bzc - 7.5, bzc + 7.5).edges("|Y").fillet(2.5).faces("<Y").edges().chamfer(0.6)
    body = body.union(isl)
    for bxw, w in zip(pt.BTN_X, pt.LABELS):
        bxp = bxw - scx
        body = body.cut(box(bxp - 4.8, bxp + 4.8, -D - 3, -D + 3, bzc - 4.8, bzc + 4.8).edges("|Y").fillet(1.5))
        cap = box(bxp - 3.9, bxp + 3.9, -D - 3.4, -D + 1, bzc - 3.9, bzc + 3.9).edges("|Y").fillet(1.2).faces("<Y").edges().chamfer(0.6)
        parts.append(("B", cap, BLUE))
        lab = (cq.Workplane("XY").text(w, 2.6, 1.2, fontPath=FONT, halign="center", valign="center")
               .rotate((0, 0, 0), (1, 0, 0), 90).translate((bxp + (0.8 if w == "ACTION" else 0), -D + 0.6, bzc - 11.5)))
        body = body.cut(lab)
    for k in range(6):                                         # fins on both sides
        zz = 14 + k * 14
        body = body.cut(box(-W - 2, -W + 1.2, -D + 8, D - 8, zz, zz + 2.2)).cut(box(W - 1.2, W + 2, -D + 8, D - 8, zz, zz + 2.2))
    nm = (cq.Workplane("XY").text("PULSE", 11, 1.3, fontPath=FONT, halign="center", valign="center")
          .rotate((0, 0, 0), (1, 0, 0), 90).mirror("YZ").translate((0, D + 0.5, 96)))
    body = body.cut(nm)
    # top ridge with range ticks
    ridge = box(-40, 40, -10, 10, H - 0.01, H + 5).faces(">Z").edges("|X").chamfer(2.5)
    for k in range(9):
        tx = -32 + k * 8
        ridge = ridge.cut(box(tx - 0.4, tx + 0.4, -12, -6.5, H + 2, H + 6))
    body = body.union(ridge)
    # back face: radar window + blue frame + 4 screws
    rw0, rw1, rz0, rz1 = -28, 28, 30, 78
    body = body.cut(box(rw0, rw1, D - 1.0, D + 5, rz0, rz1).edges("|Y").fillet(3))
    fr = box(rw0 - 7, rw1 + 7, D - 0.01, D + 2.2, rz0 - 7, rz1 + 7).edges("|Y").fillet(5).faces(">Y").edges().chamfer(0.8)
    fr = fr.cut(box(rw0, rw1, D - 1, D + 4, rz0, rz1).edges("|Y").fillet(3))
    parts.append(("B", fr, BLUE))
    for qx in (rw0 - 3.5, rw1 + 3.5):
        for qz in (rz0 - 3.5, rz1 + 3.5):
            parts.append(("B", screw_z(0, 0, 0).rotate((0, 0, 0), (1, 0, 0), -90).translate((qx, D + 1.0, qz)), STEEL))
    # front bezel (blue) with 4 screws
    bz = box(-40, 40, -D - 2.4, -D + 0.01, 44, 104).edges("|Y").fillet(4).faces("<Y").edges().chamfer(1.0)
    bz = bz.cut(box(sx0 - 1.5, sx1 + 1.5, -D - 4, -D + 2, sz0 - 1.5, sz1 + 1.5).edges("|Y").fillet(2.5))
    parts.append(("B", bz, BLUE))
    for qx in (-35.5, 35.5):
        for qz in (48, 100):
            parts.append(("B", screw_z(0, 0, 0).rotate((0, 0, 0), (1, 0, 0), 90).translate((qx, -D - 1.2, qz)), STEEL))
    parts.append(("B", body, BLACK))
    # tilt everything marked "B" about the hinge (y=0, z=0) and lift onto the band
    out = []
    for p in parts:
        if p[0] == "B":
            s = p[1].rotate((0, 0, 0), (1, 0, 0), TILT).translate((0, 2, 23.5))
            out.append((s, p[2]))
        else:
            out.append(p)
    t = math.radians(TILT)
    cy, cz = -D - 0.6, (sz0 + sz1) / 2
    centre = (0.0, 2 + cy * math.cos(t) - cz * math.sin(t), 23.5 + cy * math.sin(t) + cz * math.cos(t))
    normal = (0.0, -math.cos(t), -math.sin(t))
    return out, (centre, normal, (61.0, 43.0))


# ------------------------------------------------------------------ render
def render(parts, screen, name, cam, size=(1700, 1150), tex_flip=False):
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#eef0f3", top="#c9ced6")
    for i, (s, col) in enumerate(parts):
        f = f"/tmp/v4_{name}_{i}.stl"
        cq.exporters.export(s, f, tolerance=0.04, angularTolerance=0.12)
        m = pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=32)
        if col == BLACK:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.35, specular_power=18, ambient=0.22, diffuse=0.8)
        elif col == STEEL:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.9, specular_power=40, ambient=0.25)
        else:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.3, specular_power=20, ambient=0.25, diffuse=0.85)
    c, n, (w, h) = screen
    pl = pv.Plane(center=c, direction=n, i_size=w, j_size=h)
    pl.texture_map_to_plane(inplace=True)
    tex = pv.read_texture("/tmp/scr_tex.png")
    if tex_flip: tex = tex.flip_x()
    p.add_mesh(pl, texture=tex, ambient=0.9, diffuse=0.2)
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(OUT, name + ".png")); p.close(); print("saved", name)


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "ab"
    if "a" in which:
        pa, sa = concept_a()
        render(pa, sa, "A_wedge_front", [(40, -230, 260), (-34, 0, 0), (0, 1, 0)])
        render(pa, sa, "A_wedge_back", [(-60, -150, -290), (-34, 0, -10), (0, 1, 0)])
    if "b" in which:
        pb, sb = concept_b()
        render(pb, sb, "B_sentinel_front", [(170, -300, 170), (0, 0, 70), (0, 0, 1)])
        render(pb, sb, "B_sentinel_back", [(-200, 280, 160), (0, 0, 65), (0, 0, 1)])

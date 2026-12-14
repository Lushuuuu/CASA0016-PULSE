# Case v6 concepts: forms taken from real field radars, not boxes.
#  F "Shield"  - two-handed wall-press radar (through-wall radar idea): octagonal body, white radar face, D-grips that are also its feet
#  G "Sentry"  - mini ground-surveillance radar: faceted head on a tilting yoke (M3 pivots, blue knobs), tripod base holding the battery
# World frame: X width, Z up, -Y = operator side (screen), +Y = room side (radar face).
import math, os, sys, cadquery as cq
from pulse_case import box, cyl
import concepts_v4 as v4
from concepts_v4 import render, BLACK, BLUE, STEEL
import pulse_tablet as pt
WHITE = "#ece9e2"
FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
v4.OUT = OUT = "../renders/v6_concepts"; os.makedirs(OUT, exist_ok=True)
SW, SH = 63.0, 45.5                                     # screen window
SCX_OFF = (pt.SCREEN_WIN[0] + pt.SCREEN_WIN[1]) / 2     # screen centre relative to the PCB centre
SCZ_OFF = (pt.SCREEN_WIN[2] + pt.SCREEN_WIN[3]) / 2
BTN_DZ = SCZ_OFF - pt.BTN_Y                             # buttons sit this far below the screen centre


def octagon_xz(w, h, c, y0, y1):
    pts = [(-w / 2 + c, 0), (w / 2 - c, 0), (w / 2, c), (w / 2, h - c), (w / 2 - c, h), (-w / 2 + c, h), (-w / 2, h - c), (-w / 2, c)]
    return cq.Workplane("XZ").polyline(pts).close().extrude(-(y1 - y0)).translate((0, y0, 0))


def text_on_y(word, size, x, z, y_face, depth, facing):  # engraved text on a face whose normal is +Y or -Y
    t = cq.Workplane("XY").text(word, size, depth + 1, fontPath=FONT, halign="center", valign="center")
    if facing < 0:          # read from -Y
        t = t.rotate((0, 0, 0), (1, 0, 0), 90).translate((x, y_face + depth, z))
    else:                   # read from +Y
        t = t.rotate((0, 0, 0), (1, 0, 0), 90).mirror("YZ").translate((x, y_face + depth + 1 - (depth + 1), z)).translate((0, -1 + 0, 0))
        t = t.translate((0, 1 - depth + depth, 0))
    return t


def screw_y(x, z, y_face, facing):                      # socket head on a face pointing -Y (facing=-1) or +Y
    s = v4.screw_z(0, 0, 0).rotate((0, 0, 0), (1, 0, 0), 90 if facing < 0 else -90)
    return s.translate((x, y_face, z))


def operator_panel(parts, body, y_back, scx, scz, hood=True):
    """Screen window + hood + blue buttons on the operator face (normal -Y)."""
    body = body.cut(box(scx - SW / 2, scx + SW / 2, y_back - 1, y_back + 8, scz - SH / 2, scz + SH / 2).edges("|Y").fillet(2))
    if hood:   # sun hood: top and sides, like a field display
        hd = box(scx - SW / 2 - 9, scx + SW / 2 + 9, y_back - 14, y_back + 0.01, scz - SH / 2 - 6, scz + SH / 2 + 9)
        hd = hd.cut(box(scx - SW / 2 - 3, scx + SW / 2 + 3, y_back - 20, y_back + 1, scz - SH / 2 - 10, scz + SH / 2 + 3))
        cutter = (cq.Workplane("YZ").polyline([(y_back - 14.5, scz - SH / 2 - 7), (y_back - 14.5, scz + SH / 2 - 8), (y_back - 3, scz - SH / 2 - 7)]).close()
                  .extrude(SW + 30).translate((scx - SW / 2 - 15, 0, 0)))
        hd = hd.cut(cutter).edges("|Y").fillet(1.0)
        parts.append((hd, BLACK))
    bz = scz - BTN_DZ
    for bx in pt.BTN_X:
        x = scx - SCX_OFF + bx
        body = body.cut(box(x - 4.8, x + 4.8, y_back - 1, y_back + 4, bz - 4.8, bz + 4.8).edges("|Y").fillet(1.5))
        cap = box(x - 3.9, x + 3.9, y_back - 2.6, y_back + 1.5, bz - 3.9, bz + 3.9).edges("|Y").fillet(1.3).faces("<Y").edges().chamfer(0.6)
        parts.append((cap, BLUE))
    for bx, w in zip(pt.BTN_X, pt.LABELS):
        x = scx - SCX_OFF + bx + (0.8 if w == "ACTION" else 0)
        body = body.cut(text_on_y(w, 2.6, x, bz - 9.5, y_back, 0.6, -1))
    return body, ((scx, y_back + 1.5, scz), (0, -1, 0), (61.0, 44.0))


# ------------------------------------------------------------------ F: Shield
def concept_f():
    parts = []
    W, H, C = 150.0, 112.0, 24.0
    YB_, YF = -32.0, 32.0                                 # operator face, radar face
    body = octagon_xz(W, H, C, YB_, YF)
    body = body.faces(">Y").edges().chamfer(3.0).faces("<Y").edges().chamfer(2.0)
    # white radar face: an inset octagon plate, the full front (uniform thickness)
    body = body.cut(octagon_xz(W - 16, H - 16, C - 6, YF - 4, YF + 1).translate((0, 0, 8)))
    face = octagon_xz(W - 16.6, H - 16.6, C - 6.2, YF - 4, YF - 0.3).translate((0, 0, 8.3))
    parts.append((face, WHITE))
    # blue ring between face and armour, 8 screws
    ring = octagon_xz(W - 8, H - 8, C - 3, YF - 0.01, YF + 2.0).translate((0, 0, 4)).cut(octagon_xz(W - 22, H - 22, C - 8, YF - 2, YF + 4).translate((0, 0, 11)))
    parts.append((ring, BLUE))
    for (x, z) in ((-46, 8), (46, 8), (-46, 104), (46, 104), (-71, 42), (71, 42), (-71, 70), (71, 70)):
        parts.append((screw_y(x, z, YF + 2.0, +1), STEEL))
    # D-grips on both sides; their flat bottoms are the feet it stands on
    for s in (-1, 1):
        xo = s * (W / 2)
        loop = box(min(xo, xo + s * 30), max(xo, xo + s * 30), -14, 14, 0, 96).edges("|Y").fillet(13.0)
        loop = loop.cut(box(min(xo, xo + s * 17), max(xo, xo + s * 17), -20, 20, 14, 82).edges("|Y").fillet(6.0))
        loop = loop.edges("|Z or |X").fillet(4.0) if False else loop
        loop = loop.cut(box(-500, 500, -500, 500, -10, 0))
        parts.append((loop, BLACK))
        grip = box(min(xo + s * 15.5, xo + s * 32), max(xo + s * 15.5, xo + s * 32), -16, 16, 24, 72).edges("|Z").fillet(6.0)
        grip = grip.cut(box(min(xo + s * 17.6, xo), max(xo + s * 17.6, xo), -20, 20, 10, 90))       # open on the inside of the loop
        for k in range(5):
            zz = 28 + k * 9
            grip = grip.cut(box(min(xo + s * 30.8, xo + s * 34), max(xo + s * 30.8, xo + s * 34), -18, 18, zz, zz + 1.6))
        parts.append((grip, BLUE))
        for zz in (8, 88):
            parts.append((screw_y(xo + s * 23, zz, -14, -1), STEEL))
    # operator side
    body, screen = operator_panel(parts, body, YB_, 0.0, 66.0)
    body = body.cut(text_on_y("PULSE", 6, 0, 104, YB_, 0.6, -1))
    parts.insert(0, (body, BLACK))
    return parts, screen


# ------------------------------------------------------------------ G: Sentry
TILT_G = 8.0     # head tilted up a little


def concept_g():
    parts = []
    # head: front (radar face) smaller than the back, chamfered sides -> a radar head, not a box
    Wb, Hb, Wf, Hf, D = 138.0, 104.0, 118.0, 86.0, 58.0
    y0, y1 = -D / 2, D / 2
    head = (cq.Workplane("XZ").workplane(offset=-y0).rect(Wb, Hb).workplane(offset=-D).rect(Wf, Hf).loft()).edges("|Y").chamfer(1) if False else None
    back = cq.Workplane("XZ").workplane(offset=-y0).rect(Wb, Hb)
    head = back.workplane(offset=-D).rect(Wf, Hf).loft(combine=True)
    head = head.edges().chamfer(2.0)
    # radar face: white plate inset into the front, blue trim, screws
    head = head.cut(box(-Wf / 2 + 7, Wf / 2 - 7, y1 - 3.7, y1 + 1, -Hf / 2 + 7, Hf / 2 - 7).edges("|Y").fillet(5))
    parts.append(("H", box(-Wf / 2 + 7.3, Wf / 2 - 7.3, y1 - 3.7, y1 - 0.2, -Hf / 2 + 7.3, Hf / 2 - 7.3).edges("|Y").fillet(4.8), WHITE))
    trim = box(-Wf / 2 + 2, Wf / 2 - 2, y1 - 0.01, y1 + 1.6, -Hf / 2 + 2, Hf / 2 - 2).edges("|Y").fillet(7).cut(box(-Wf / 2 + 9, Wf / 2 - 9, y1 - 1, y1 + 3, -Hf / 2 + 9, Hf / 2 - 9).edges("|Y").fillet(4))
    parts.append(("H", trim, BLUE))
    for x in (-Wf / 2 + 5.5, Wf / 2 - 5.5):
        for z in (-Hf / 2 + 5.5, Hf / 2 - 5.5):
            parts.append(("H", screw_y(x, z, y1 + 1.6, +1), STEEL))
    # top fin with range ticks
    fin = box(-30, 30, -10, 18, Hb / 2 - 6, Hb / 2 + 6).faces(">Z").edges("|X").chamfer(4)
    for k in range(7):
        fin = fin.cut(box(-24 + k * 8 - 0.4, -24 + k * 8 + 0.4, 15, 20, Hb / 2 + 1, Hb / 2 + 8))
    head = head.union(fin)
    head, screen = operator_panel(parts, head, y0, 0.0, 10.0)
    parts.insert(0, ("H", head, BLACK))
    # pivot bosses on the sides
    for s in (-1, 1):
        parts.append(("H", cq.Workplane("YZ").circle(11).extrude(6).translate((s * (Wb / 2 - 1) - (6 if s < 0 else 0), 0, 0)), BLACK))
    # tilt the head (marked "H") about the pivot axis (X), then lift it
    ZP = 150.0
    out = []
    for p in parts:
        s, c = p[-2], p[-1]          # everything in this list belongs to the head
        s = s.rotate((0, 0, 0), (1, 0, 0), TILT_G).translate((0, 0, ZP))
        out.append((s, c))
    t = math.radians(TILT_G)
    (cx, cy, cz), n, sz = screen
    rot = lambda y, z: (y * math.cos(t) - z * math.sin(t), y * math.sin(t) + z * math.cos(t))
    ry, rz = rot(cy, cz); ny, nz = rot(n[1], n[2])
    screen = ((cx, ry, rz + ZP), (0, ny, nz), sz)
    # yoke: U-bracket from the base up to the pivots, M3 pivot screws under blue tilt knobs
    Wy = Wb + 14
    yoke = box(-Wy / 2 - 8, Wy / 2 + 8, -14, 14, 60, 72).edges("|Y").fillet(5)
    for s in (-1, 1):
        arm = box(s * Wy / 2 - (8 if s > 0 else 0), s * Wy / 2 + (8 if s < 0 else 0) + (0 if s < 0 else 0), -14, 14, 60, ZP + 16)
        arm = box(min(s * Wy / 2, s * (Wy / 2 + 8)), max(s * Wy / 2, s * (Wy / 2 + 8)), -14, 14, 60, ZP + 16).edges("|X").fillet(6)
        yoke = yoke.union(arm)
        knob = cq.Workplane("YZ").polygon(8, 26).extrude(10).edges("|X").fillet(2.5).translate((s * (Wy / 2 + 8) - (10 if s < 0 else 0), 0, ZP))
        out.append((knob, BLUE))
        out.append((v4.screw_z(0, 0, 0).rotate((0, 0, 0), (0, 1, 0), 90 * s).translate((s * (Wy / 2 + 18), 0, ZP)), STEEL))
    yoke = yoke.union(cyl(0, 0, 40, 61, 36))
    out.append((yoke, BLACK))
    # base hub (holds the power bank) + three legs
    hub = cyl(0, 0, 18, 44, 132).faces(">Z").edges().chamfer(4).faces("<Z").edges().chamfer(2)
    hub = hub.cut(cyl(0, 0, 43, 46, 112).cut(cyl(0, 0, 40, 47, 104)))
    hub = hub.cut(text_on_y("PULSE", 8, 0, 31, -66, 0.0, -1).translate((0, 0, 0))) if False else hub
    out.append((hub, BLACK))
    out.append((cyl(0, 0, 44, 47, 108).cut(cyl(0, 0, 40, 50, 100)), BLUE))
    for k in range(3):
        a = math.radians(90 + k * 120 + 180)
        leg = box(40, 128, -8, 8, 0, 14).faces(">Z").edges("|Y").chamfer(5).edges("|Z").fillet(3)
        leg = leg.union(box(116, 132, -10, 10, 0, 6).edges("|Z").fillet(4))
        leg = leg.rotate((0, 0, 0), (0, 0, 1), math.degrees(a))
        out.append((leg, WHITE))
        out.append((v4.screw_z(0, 0, 0).translate((48 * math.cos(a), 48 * math.sin(a), 14)), STEEL))
    return out, screen


import pyvista as pv


def render(parts, screen, name, cam, size=(1700, 1150)):
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#eef0f3", top="#c9ced6")
    for i, (s, col) in enumerate(parts):
        f = f"/tmp/v6_{name}_{i}.stl"
        cq.exporters.export(s, f, tolerance=0.04, angularTolerance=0.12)
        m = pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=32)
        if col == BLACK:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.35, specular_power=18, ambient=0.22, diffuse=0.8)
        elif col == STEEL:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.9, specular_power=40, ambient=0.25)
        else:
            p.add_mesh(m, color=col, smooth_shading=True, specular=0.3, specular_power=20, ambient=0.25, diffuse=0.85)
    (cx, cy, cz), n, (w, h) = screen
    pl = pv.Plane(center=(0, 0, 0), direction=(0, 0, 1), i_size=w, j_size=h)
    pl.texture_map_to_plane(inplace=True)
    ang = math.degrees(math.atan2(-n[1], n[2]))
    pl = pl.rotate_x(ang, inplace=False).translate((cx, cy, cz), inplace=False)
    p.add_mesh(pl, texture=pv.read_texture("/tmp/scr_tex.png"), ambient=0.9, diffuse=0.2)
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(OUT, name + ".png")); p.close(); print("saved", name)


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "fg"
    if "f" in which:
        p, s = concept_f()
        render(p, s, "F_shield_operator", [(150, -330, 170), (0, 0, 55), (0, 0, 1)])
        render(p, s, "F_shield_radar", [(-190, 330, 150), (0, 0, 55), (0, 0, 1)])
    if "g" in which:
        p, s = concept_g()
        render(p, s, "G_sentry_operator", [(220, -380, 300), (0, 0, 110), (0, 0, 1)], size=(1500, 1300))
        render(p, s, "G_sentry_radar", [(-230, 400, 260), (0, 0, 110), (0, 0, 1)], size=(1500, 1300))


# ------------------------------------------------------------------ H: Shield on the Sentry mount
# The bracket holds the Shield by its handles: the handles are the pivots. Knobs off = lift it out by the handles.
def mount(ZP, arm_x, out):
    yoke = box(-arm_x - 10, arm_x + 10, -14, 14, 60, 72).edges("|Y").fillet(5)
    for s in (-1, 1):
        arm = box(min(s * arm_x, s * (arm_x + 10)), max(s * arm_x, s * (arm_x + 10)), -14, 14, 60, ZP + 16).edges("|X").fillet(6)
        arm = arm.union(cq.Workplane("YZ").circle(16).extrude(10).translate((min(s * arm_x, s * (arm_x + 10)), 0, ZP)))
        yoke = yoke.union(arm)
        knob = cq.Workplane("YZ").polygon(8, 28).extrude(11).edges("|X").fillet(2.5).translate((s * (arm_x + 10) - (11 if s < 0 else 0), 0, ZP))
        out.append((knob, BLUE))
        out.append((v4.screw_z(0, 0, 0).rotate((0, 0, 0), (0, 1, 0), 90 * s).translate((s * (arm_x + 21), 0, ZP)), STEEL))
    yoke = yoke.union(cyl(0, 0, 44, 61, 40))
    out.append((yoke, BLACK))
    hub = cyl(0, 0, 18, 44, 140).faces(">Z").edges().chamfer(4).faces("<Z").edges().chamfer(2)
    hub = hub.cut(cyl(0, 0, 43, 46, 120).cut(cyl(0, 0, 40, 47, 110)))
    out.append((hub, BLACK))
    out.append((cyl(0, 0, 44, 47, 116).cut(cyl(0, 0, 40, 50, 106)), BLUE))          # turntable ring: the top turns (pan)
    for k in range(3):
        a = math.radians(90 + k * 120 + 180)
        leg = box(42, 140, -8, 8, 0, 14).faces(">Z").edges("|Y").chamfer(5).edges("|Z").fillet(3)
        leg = leg.union(box(126, 144, -11, 11, 0, 6).edges("|Z").fillet(4))
        out.append((leg.rotate((0, 0, 0), (0, 0, 1), math.degrees(a)), WHITE))
        out.append((v4.screw_z(0, 0, 0).translate((52 * math.cos(a), 52 * math.sin(a), 14)), STEEL))


def concept_h(tilt=8.0):
    parts, screen = concept_f()
    ZP, ZPIV = 140.0, 48.0                       # pivot height on the stand; pivot height on the Shield (handle middle)
    out = [(s.translate((0, 0, -ZPIV)).rotate((0, 0, 0), (1, 0, 0), tilt).translate((0, 0, ZP)), c) for s, c in parts]
    for s in (-1, 1):                            # pivot bosses through the middle of each handle bar
        out.append((cq.Workplane("YZ").circle(8).extrude(6).translate((s * 107 - (6 if s < 0 else 0), 0, ZP)), BLACK))
    mount(ZP, 114.0, out)
    t = math.radians(tilt)
    (cx, cy, cz), n, sz = screen
    cz -= ZPIV
    ry, rz = cy * math.cos(t) - cz * math.sin(t), cy * math.sin(t) + cz * math.cos(t)
    ny, nz = n[1] * math.cos(t) - n[2] * math.sin(t), n[1] * math.sin(t) + n[2] * math.cos(t)
    return out, ((cx, ry, rz + ZP), (0, ny, nz), sz)


if __name__ == "__main__" and "h" in (sys.argv[1] if len(sys.argv) > 1 else ""):
    p, s = concept_h()
    render(p, s, "H_shield_sentry_operator", [(260, -460, 330), (0, 0, 120), (0, 0, 1)], size=(1500, 1300))
    render(p, s, "H_shield_sentry_radar", [(-280, 470, 300), (0, 0, 120), (0, 0, 1)], size=(1500, 1300))
    render(p, s, "H_shield_sentry_side", [(520, -120, 190), (0, 0, 110), (0, 0, 1)], size=(1500, 1300))

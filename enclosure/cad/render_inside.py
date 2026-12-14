# Cutaway renders of case v7 with the electronics model inside, labelled.
import os, cadquery as cq, pyvista as pv
import pulse_shield as ps
import check_shield as ck
OUT = "../renders"; os.makedirs(OUT, exist_ok=True)
BLACK, WHITE, BLUE = "#2e2f34", "#ece9e2", "#1e6fe0"
sp = ps.shield_parts()
EL = {  # electronics colours
    "board": "#1f7a43", "display module + glass": "#111418", "display header": "#444444",
    "ESP32 DevKit": "#3b3f46", "LD2412": "#2a5bd7", "INA219": "#7b4bd1", "LD2450 cable plug J5": "#999999",
    "power bank": "#9aa1aa", "LD2450 module": "#e0a526", "LD2450 parts + cable plug": "#b07f12",
}
cache = {}


def mesh(shape, key):
    if key not in cache:
        f = "/tmp/v7in_" + "".join(c if c.isalnum() else "_" for c in key) + ".stl"
        cq.exporters.export(shape, f, tolerance=0.03, angularTolerance=0.12)
        cache[key] = pv.read(f).clean().triangulate()
    return cache[key]


def cut(m, normal, origin):
    try:
        c = m.clip_closed_surface(normal=normal, origin=origin)
        if c.n_points:
            return c.compute_normals(split_vertices=True, feature_angle=32)
    except Exception:
        pass
    return m.clip(normal=normal, origin=origin, invert=False)


def turn(q, off):
    """swing the lifted-off plate round so its inside face (with the LD2450) faces the camera"""
    if not off:
        return q
    yc = ps.Y_RIM + off
    return q.rotate((0, yc, 0), (0, yc, 1), 150)


def scene(p, normal=None, origin=None, skip=(), plate_off=0.0):
    def add(shape, key, color, **kw):
        m = mesh(shape, key)
        if normal is not None:
            m = cut(m, normal, origin)
        if m.n_points:
            p.add_mesh(m, color=color, smooth_shading=True, ambient=0.28, diffuse=0.8, specular=0.25, **kw)
    col = dict(tub=BLACK, plate=WHITE, ring=BLUE, hood=BLACK, handle_L=BLACK, handle_R=BLACK, sleeve_L=BLUE, sleeve_R=BLUE,
               plungers=BLUE, knob_L=BLUE, knob_R=BLUE)
    for k, v in sp.items():
        if k in skip:
            continue
        for i, q in enumerate(v if isinstance(v, list) else [v]):
            if k in ("plate", "ring"):
                q = turn(q.translate((0, plate_off, 0)), plate_off)
            add(q, f"{k}{i}_{plate_off}", col[k])
    for k, m in ck.model.items():
        if "USB" in k or "switch" in k:
            continue
        mm = turn(m.translate((0, plate_off, 0)), plate_off) if k.startswith("LD2450") else m
        add(mm, f"el_{k}_{plate_off}", EL.get(k, "#666666"))
    for bx in ps.BTN_X:   # switches
        add(ck.model[f"switch {bx}"], f"sw{bx}", "#222222")


def labels(p, pts):
    p.add_point_labels([q for q, _ in pts], [t for _, t in pts], font_size=22, point_size=10, point_color="#ff3b30",
                       text_color="#111111", shape_color="#ffffff", shape_opacity=0.85, margin=4, always_visible=True)


if False:
  pass
# 1) slice through the middle (x = -7.25, through a button, the LD2412 and the LD2450), seen from the right
p = pv.Plotter(off_screen=True, window_size=(1900, 1250), lighting="light kit"); p.set_background("#f2f3f5")
scene(p, normal=(-1, 0, 0), origin=(-7.25, 0, 0), skip=("handle_R", "sleeve_R", "knob_R", "knob_L"))
X = -7.0
labels(p, [((X, -34.5, 92), "operator wall (2.5 mm)"),
           ((X, -45, 99), "sun hood"),
           ((X, -24.0, 60), "display (glass 1 mm from wall)"),
           ((X, -13.7, 82), "PCB on 4 printed posts"),
           ((X, -29, 23.8), "blue button plunger in guide tube"),
           ((X, -6.0, 60), "LD2412 (looks out through the plate)"),
           ((X, 22.0, 36), "LD2450 clipped 6.25 mm behind the plate"),
           ((X, 33.4, 75), "white plate 3.7 mm = half a wavelength"),
           ((X, 36.5, 96), "blue ring clamps the plate"),
           ((X, 0.0, 8), "power bank on the floor"),
           ((X, 2.0, 99.5), "USB slot (ESP32 port below)")])
p.camera_position = [(330, 10, 55), (X, 0, 52), (0, 0, 1)]
p.enable_anti_aliasing("ssaa"); p.screenshot(os.path.join(OUT, "v7_inside_section.png")); p.close(); print("saved section")

import math
def _turned(x, y, z, off=95.0, a=150):
    yc = ps.Y_RIM + off; y = y + off; r = math.radians(a)
    return (x * math.cos(r) - (y - yc) * math.sin(r), yc + x * math.sin(r) + (y - yc) * math.cos(r), z)
LD_LBL = _turned(0, ps.Y_RIM - ps.LD50_GAP - 4, 36)
PL_LBL = _turned(-45, ps.Y_RIM - 0.5, 75)
# 2) opened from the radar side: plate + ring + LD2450 lifted 90 mm off, looking in
p = pv.Plotter(off_screen=True, window_size=(1900, 1300), lighting="light kit"); p.set_background("#f2f3f5")
scene(p, plate_off=95.0)
labels(p, [((37, 2, 62), "ESP32-S3 DevKit (USB up to the top slot)"),
           ((-19, -6, 60), "LD2412 radar"),
           ((8, -6, 79), "INA219"),
           ((-10, -8, 88), "J5: LD2450 cable"),
           ((-56, -10, 90), "PCB screwed onto posts"),
           ((-30, 26, 94), "screw bosses for the ring (x8)"),
           (LD_LBL, "LD2450 in its clip-in cradle"),
           (PL_LBL, "white radar plate (inside face)"),
           ((90, 0, 50), "handle: grip + pivot stub")])
p.camera_position = [(300, 360, 240), (20, 60, 50), (0, 0, 1)]
p.enable_anti_aliasing("ssaa"); p.screenshot(os.path.join(OUT, "v7_inside_open.png")); p.close(); print("saved open")

# 3) slice across at the LD2450 height (z = 36), seen from above: the depth stack front to back
p = pv.Plotter(off_screen=True, window_size=(1900, 1150), lighting="light kit"); p.set_background("#f2f3f5")
scene(p, normal=(0, 0, -1), origin=(0, 0, 36.0), skip=("knob_L", "knob_R"))
labels(p, [((-10, -34.5, 37), "operator wall"),
           ((-10, -24, 37), "display"),
           ((-50, -13.7, 37), "PCB"),
           ((37, -3, 37), "ESP32 behind the PCB"),
           ((0, 23, 37), "LD2450"),
           ((-40, 33.4, 37), "white plate"),
           ((-98, 0.6, 37), "grip"),
           ((98, 0.6, 37), "grip")])
p.camera_position = [(0, -30, 420), (0, 0, 30), (0, 1, 0)]
p.enable_anti_aliasing("ssaa"); p.screenshot(os.path.join(OUT, "v7_inside_plan.png")); p.close(); print("saved plan")

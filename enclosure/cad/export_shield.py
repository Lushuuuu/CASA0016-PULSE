# Export every v7 part in its print orientation (flat side on the bed), check each for floating regions,
# and write a STEP of the assembly. Output: ../print/
import os, math, cadquery as cq, numpy as np, trimesh
from shapely.ops import unary_union
import pulse_shield as ps

OUT = "../print"; os.makedirs(OUT, exist_ok=True)
sp, st = ps.shield_parts(), ps.stand_parts()
RX = lambda s, a: s.rotate((0, 0, 0), (1, 0, 0), a)
RY = lambda s, a: s.rotate((0, 0, 0), (0, 1, 0), a)
# name: (shape, how to lay it on the bed, colour, count)
jobs = {
    "01_body_BLACK":          (sp["tub"], lambda s: RX(s, 90), "black", 1),            # operator face down
    "02_radar_plate_WHITE":   (sp["plate"], lambda s: RX(s, -90), "white", 1),         # outside face down
    "03_radar_ring_BLUE":     (sp["ring"], lambda s: RX(s, -90), "blue", 1),           # front face down
    "04_screen_hood_BLACK":   (sp["hood"], lambda s: RX(s, -90), "black", 1),          # flange down
    "05_handle_left_BLACK":   (sp["handle_L"], lambda s: RX(s, 90), "black", 1),       # lying flat
    "06_handle_right_BLACK":  (sp["handle_R"], lambda s: RX(s, 90), "black", 1),
    "07_grip_sleeve_left_BLUE":  (sp["sleeve_L"], lambda s: RY(s, -90), "blue", 1),   # outer face down
    "08_grip_sleeve_right_BLUE": (sp["sleeve_R"], lambda s: RY(s, 90), "blue", 1),
    "09_button_plunger_BLUE_x4": (sp["plungers"][0], lambda s: RX(s, 90), "blue", 4),  # cap down
    "10_tilt_knob_BLUE_x2":   (sp["knob_R"], lambda s: RY(s, -90), "blue", 2),         # screw side down
    "11_stand_bracket_BLACK": (st["yoke"], lambda s: RX(s, 90), "black", 1),           # lying flat
    "12_turn_puck_BLUE":      (st["puck"], lambda s: s, "blue", 1),
    "13_stand_hub_BLACK":     (st["hub"], lambda s: s, "black", 1),
    "14_stand_leg_WHITE_x3":  (st["legs"][0], lambda s: s, "white", 3),
}


def islands(m):
    z0, z1 = m.bounds[:, 2]; prev = None; bad = []
    for z in np.arange(z0 + 0.3, z1, 0.2):
        sct = m.section(plane_origin=[0, 0, z], plane_normal=[0, 0, 1])
        if sct is None:
            prev = None; continue
        T = np.eye(4); T[2, 3] = -z
        p, _ = sct.to_2D(to_2D=T)
        polys = [q for q in p.polygons_full if q.area > 0.5]
        if prev is not None:
            pu = unary_union(prev).buffer(0.8)
            bad += [round(z, 1) for q in polys if not q.intersects(pu)]
        prev = polys
    return bad


grams = {"black": 0.0, "white": 0.0, "blue": 0.0}
print(f"{'part':30s} {'bed size mm':>18s} {'height':>6s}  floating  ~g")
for name, (shape, lay, colour, n) in jobs.items():
    s = lay(shape)
    bb = s.val().BoundingBox()
    s = s.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))
    f = os.path.join(OUT, name + ".stl")
    cq.exporters.export(s, f, tolerance=0.02, angularTolerance=0.1)
    m = trimesh.load(f)
    fl = islands(m)
    # rough filament use: 2 walls + 15% infill ~ 45% of the solid for chunky parts, solid for thin ones
    vol = s.val().Volume() / 1000.0
    fill = 0.95 if vol < 12 or "plate" in name or "ring" in name or "body" in name or "hood" in name else 0.45
    g = vol * 1.24 * fill * n
    grams[colour] += g
    bb = s.val().BoundingBox()
    print(f"{name:30s} {bb.xlen:7.1f} x {bb.ylen:6.1f} {bb.zlen:6.1f}  {'none' if not fl else fl[:4]}  {g:5.0f}")
print("filament estimate (g):", {k: round(v) for k, v in grams.items()})
asm = cq.Assembly()
for k, v in list(sp.items()) + list(st.items()):
    for i, q in enumerate(v if isinstance(v, list) else [v]):
        asm.add(q if k in st else ps.to_stand(q, 0), name=f"{k}{i}")
asm.save(os.path.join(OUT, "PULSE_v7_assembly.step"))
print("saved STLs + assembly STEP to", OUT)

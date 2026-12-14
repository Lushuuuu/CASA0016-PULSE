import os, math, cadquery as cq, pyvista as pv
import pulse_shield as ps
import check_shield as ck            # electronics model (runs the fit check on import)
OUT = "../renders"; os.makedirs(OUT, exist_ok=True)
BLACK, WHITE, BLUE, STEEL, PCB, BANK = "#26272b", "#ece9e2", "#1e6fe0", "#a9abb0", "#1f6b3a", "#3a3a3a"
sp, st = ps.shield_parts(), ps.stand_parts()
COL = dict(tub=BLACK, plate=WHITE, ring=BLUE, hood=BLACK, handle_L=BLACK, handle_R=BLACK, sleeve_L=BLUE, sleeve_R=BLUE,
           plungers=BLUE, knob_L=BLUE, knob_R=BLUE, yoke=BLACK, puck=BLUE, hub=BLACK, legs=WHITE)
cache = {}


def mesh(shape, key):
    if key not in cache:
        f = "/tmp/v7_" + "".join(ch if ch.isalnum() else "_" for ch in key) + ".stl"; cq.exporters.export(shape, f, tolerance=0.03, angularTolerance=0.12)
        cache[key] = pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=32)
    return cache[key]


def screws(shield_tf):
    """socket heads where the screws show: ring lugs and tilt knobs"""
    out = []
    head = lambda: cq.Workplane("XY").circle(2.75).extrude(3.0).faces(">Z").edges().fillet(0.4).cut(
        cq.Workplane("XY").polygon(6, 2.9).extrude(2).translate((0, 0, 1.6)))
    for bx, bz in ps.RIM_BOSSES:
        out.append(shield_tf(head().rotate((0, 0, 0), (1, 0, 0), -90).translate((bx, ps.Y_RIM + 2.0, bz))))
    for s in (-1, 1):
        out.append(shield_tf(head().rotate((0, 0, 0), (0, 1, 0), 90 * s).translate((s * (ps.ARM_X1 + 2.5), ps.PIV_Y, ps.PIV_Z))))
    return out


def plot(name, cam, on_stand=True, tilt=8.0, explode=0.0, inside=False, size=(1600, 1250)):
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#eef0f3", top="#c9ced6")
    tf = (lambda s: ps.to_stand(s, tilt)) if on_stand else (lambda s: s)
    ex = dict(plate=(0, 2.2, 0), ring=(0, 3.0, 0), hood=(0, -1.5, 0), handle_L=(-1.2, 0, 0), handle_R=(1.2, 0, 0),
              sleeve_L=(-1.6, 0, 0), sleeve_R=(1.6, 0, 0), plungers=(0, -2.2, 0), knob_L=(-2.2, 0, 0), knob_R=(2.2, 0, 0))
    for k, v in sp.items():
        for i, q in enumerate(v if isinstance(v, list) else [v]):
            d = ex.get(k, (0, 0, 0))
            q2 = tf(q.translate(tuple(explode * c for c in d)))
            kw = dict(color=COL[k], smooth_shading=True, ambient=0.24, diffuse=0.82, specular=0.3, specular_power=18)
            p.add_mesh(mesh(q2, f"{name}_{k}{i}"), **kw)
    if on_stand:
        for k, v in st.items():
            for i, q in enumerate(v if isinstance(v, list) else [v]):
                p.add_mesh(mesh(q, f"st_{k}{i}"), color=COL[k], smooth_shading=True, ambient=0.24, diffuse=0.82, specular=0.3, specular_power=18)
    if not explode:
        for i, s in enumerate(screws(tf)):
            p.add_mesh(mesh(s, f"{name}_scr{i}"), color=STEEL, smooth_shading=True, specular=0.9, specular_power=40, ambient=0.25)
    if inside:
        for k, m in ck.model.items():
            c = PCB if k == "board" else BANK if k in ("power bank",) else "#2b62c9" if "LD2450" in k or "LD2412" in k else "#555555"
            if "USB" in k:
                continue
            p.add_mesh(mesh(tf(m), f"{name}_m_{k}"), color=c, smooth_shading=True, ambient=0.3)
    # screen picture on the display glass
    sx0, sx1, sz0, sz1 = ps.SCREEN_WIN
    c = ((sx0 + sx1) / 2, ps.YBT - 18.05, ps.ZC + (sz0 + sz1) / 2)
    pl = pv.Plane(center=(0, 0, 0), direction=(0, 0, 1), i_size=61.0, j_size=44.0)
    pl.texture_map_to_plane(inplace=True)
    pl = pl.rotate_x(90, inplace=False).translate(c, inplace=False)
    if on_stand:
        pl = pl.translate((0, -ps.PIV_Y, -ps.PIV_Z), inplace=False).rotate_x(tilt, inplace=False).translate((0, ps.PIV_Y, ps.ZP), inplace=False)
    if not explode:
        p.add_mesh(pl, texture=pv.read_texture("/tmp/scr_tex.png"), ambient=0.9, diffuse=0.2)
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(OUT, name + ".png")); p.close(); print("saved", name)


#plot("v7_stand_operator", [(300, -480, 320), (0, 0, 110), (0, 0, 1)])
#plot("v7_stand_radar", [(-320, 480, 300), (0, 0, 110), (0, 0, 1)])
#plot("v7_shield_standing", [(220, -330, 170), (0, 0, 50), (0, 0, 1)], on_stand=False, size=(1600, 1100))
plot("v7_exploded_inside", [(330, -420, 260), (0, 10, 50), (0, 0, 1)], on_stand=False, explode=18.0, inside=True, size=(1700, 1250))

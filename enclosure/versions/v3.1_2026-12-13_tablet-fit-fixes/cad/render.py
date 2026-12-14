# Export STL files and render preview pictures of the PULSE case.
import os
import cadquery as cq
import pyvista as pv
import pulse_case as pc
from pulse_case import box, cyl

HERE = os.path.dirname(os.path.abspath(__file__))
PRINT = os.path.join(HERE, "..", "print")
REND = os.path.join(HERE, "..", "renders")
TMP = "/tmp/pulse_render"
os.makedirs(PRINT, exist_ok=True); os.makedirs(REND, exist_ok=True); os.makedirs(TMP, exist_ok=True)
pv.OFF_SCREEN = True

parts = pc.build()

# ---- print files (STL, millimetres)
flip = lambda w: w.rotate((0, 0, 0), (1, 0, 0), 180)   # print orientation: screen face on the plate
plates = {
    "pulse_front_shell": flip(parts["front"]),
    "pulse_back_shell": parts["back"],
    "pulse_kickstand": parts["leg"],
    "pulse_fit_test_frame": flip(parts["test"]),
}
pl4 = None
for i, bx in enumerate((0, 12, 24, 36)):
    p = parts["plunger"].translate((bx, 0, 0))
    pl4 = p if pl4 is None else pl4.union(p)
plates["pulse_button_plungers_x4"] = flip(pl4)   # caps down
for name, shape in plates.items():
    cq.exporters.export(shape, os.path.join(PRINT, name + ".stl"), tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(shape, os.path.join(PRINT, name + ".step"))
for old in ("front", "back", "plunger", "leg", "test"):
    f = os.path.join(PRINT, f"pulse_{old}.step")
    if os.path.exists(f): os.remove(f)


def mesh(shape, name):
    f = os.path.join(TMP, name + ".stl")
    cq.exporters.export(shape, f, tolerance=0.05, angularTolerance=0.15)
    m = pv.read(f).clean()
    return m.compute_normals(split_vertices=True, feature_angle=35, auto_orient_normals=False)


WHITE = "#efeeea"
case_front = mesh(parts["front"], "front")
case_back = mesh(parts["back"], "back")
leg = mesh(parts["leg"], "leg")
leg_open = mesh(parts["leg"].rotate((0, pc.PIVOT_Y, pc.PIVOT_Z), (1, pc.PIVOT_Y, pc.PIVOT_Z), 25), "leg_open")
plungers = mesh(pl4.translate((pc.BTN_X[0], pc.BTN_Y, 0)), "plungers_dummy")
pls = None
for bx in pc.BTN_X:
    p = parts["plunger"].translate((bx, pc.BTN_Y, 0))
    pls = p if pls is None else pls.union(p)
plungers = mesh(pls, "plungers")
x0, x1, y0, y1 = pc.SCREEN_WIN
glass = mesh(box(x0 - 2, x1 + 2, y0 - 2, y1 + 2, 17.6, 18.0), "glass")
ui = mesh(box(x0 + 3, x1 - 3, y0 + 3, y1 - 3, 18.0, 18.05), "ui")
board = mesh(box(-60, 60, -40, 40, -1.6, 0).edges("|Z").fillet(3), "board")
display = mesh(box(-43, 43, -13, 37, 8.0, 17.6), "display")
esp = mesh(box(21.8, 52.8, -24, 40, -16, -10), "esp")
ld12 = mesh(box(-33, -5, -0.4, 10.6, -11.5, -10.5), "ld12")
ld50 = mesh(box(pc.LD50_C[0] - 22, pc.LD50_C[0] + 22, pc.LD50_C[1] - 7.5, pc.LD50_C[1] + 7.5, pc.Z_LD50, pc.Z_LD50 + 1.0), "ld50")
bank = mesh(box(pc.BANK_X0, pc.BANK_X1, pc.BANK_Y0, pc.BANK_Y1, pc.BANK_Z0, pc.BANK_Z1).edges("|Z").fillet(5.5), "bank")


def plotter(size=(1600, 1200)):
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#f6f6f4", top="#dcdde2")
    return p


def add_case(p, off=(0, 0, 0), leg_mesh=None, back_off=(0, 0, 0)):
    kw = dict(smooth_shading=True, specular=0.08, specular_power=10, ambient=0.28, diffuse=0.75)
    p.add_mesh(case_front.translate(off, inplace=False), color=WHITE, **kw)
    p.add_mesh(case_back.translate(back_off, inplace=False), color=WHITE, **kw)
    p.add_mesh(plungers.translate(off, inplace=False), color="#e2e1dc", **kw)
    p.add_mesh((leg_mesh or leg).translate(back_off, inplace=False), color="#e6e5e0", **kw)


def save(p, name, cam):
    p.camera_position = cam
    p.enable_anti_aliasing("ssaa")
    p.screenshot(os.path.join(REND, name))
    p.close()
    print("saved", name)


# 1. front three-quarter view
p = plotter()
add_case(p)
p.add_mesh(glass, color="#0b0f14", specular=0.9, specular_power=60)
p.add_mesh(ui, color="#0e2f2a")
p.add_mesh(bank, color="#1b1b1b")
save(p, "pulse_case_front.png", [(190, 60, 330), (0, -34, 0), (0, 1, 0)])

# 1b. close-up of the button deck and labels
p = plotter((1500, 1000))
add_case(p)
p.add_mesh(glass, color="#0b0f14", specular=0.9, specular_power=60)
p.add_mesh(ui, color="#0e2f2a")
save(p, "pulse_case_buttons.png", [(40, -120, 150), (0, -36, 15), (0, 1, 0)])

# 2. back view, kickstand open
p = plotter()
add_case(p, leg_mesh=leg_open)
p.add_mesh(bank, color="#1b1b1b")
save(p, "pulse_case_back.png", [(-230, 40, -320), (0, -34, -10), (0, 1, 0)])

# 3. exploded view
p = plotter((1600, 1300))
kw = dict(smooth_shading=True, specular=0.08, ambient=0.28, diffuse=0.75)
p.add_mesh(case_front.translate((0, 0, 70), inplace=False), color=WHITE, **kw)
p.add_mesh(plungers.translate((0, 0, 50), inplace=False), color="#e2e1dc", **kw)
p.add_mesh(glass.translate((0, 0, 0), inplace=False), color="#0b0f14")
p.add_mesh(display, color="#c8352b")
p.add_mesh(board, color="#2f7d3f")
p.add_mesh(esp, color="#1f3f8a")
p.add_mesh(ld12, color="#2a62c9")
p.add_mesh(ld50.translate((0, 0, -35), inplace=False), color="#2a62c9")
p.add_mesh(case_back.translate((0, 0, -60), inplace=False), color=WHITE, **kw)
p.add_mesh(leg.translate((0, 0, -80), inplace=False), color="#e6e5e0", **kw)
p.add_mesh(bank.translate((110, 0, -60), inplace=False), color="#1b1b1b")
save(p, "pulse_case_exploded.png", [(320, -520, 300), (0, -34, -5), (0, 0, 1)])

# 4. side view standing on the kickstand
p = plotter((1400, 1100))
add_case(p, leg_mesh=leg_open)
p.add_mesh(glass, color="#0b0f14")
p.add_mesh(bank, color="#1b1b1b")
save(p, "pulse_case_side.png", [(-420, -34, -5), (0, -34, -5), (0, 1, 0)])

# 5. right side and bottom: power bank port, cable clips, bank opening
p = plotter((1500, 1200))
add_case(p)
p.add_mesh(bank.translate((0, -45, 0), inplace=False), color="#1b1b1b")
save(p, "pulse_case_right_bottom.png", [(330, -330, 150), (0, -40, -5), (0, 0.4, 0.9)])

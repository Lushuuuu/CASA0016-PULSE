# Export print files and render pictures of the tablet case.
import os, cadquery as cq, pyvista as pv
import pulse_tablet as pt
from pulse_case import box
HERE = os.path.dirname(os.path.abspath(__file__))
PRINT = os.path.join(HERE, "..", "print_tablet"); REND = os.path.join(HERE, "..", "renders", "tablet")
os.makedirs(PRINT, exist_ok=True); os.makedirs(REND, exist_ok=True)
pv.OFF_SCREEN = True
parts = pt.build()
flip = lambda w: w.rotate((0, 0, 0), (1, 0, 0), 180)
pl4 = None
for i in range(4):
    p = parts["plunger"].translate((i * 12, 0, 0)); pl4 = p if pl4 is None else pl4.union(p)
plates = {
    "pulse_tablet_front_shell": parts["front"],          # open side down (supports inside)
    "pulse_tablet_back_shell": parts["back"],            # back face down
    "pulse_tablet_kickstand": parts["leg"],
    "pulse_tablet_button_plungers_x4": flip(pl4),        # caps down
    "pulse_tablet_fit_test": parts["test"],              # posts down (supports)
}
for n, s in plates.items():
    cq.exporters.export(s, os.path.join(PRINT, n + ".stl"), tolerance=0.02, angularTolerance=0.1)
    cq.exporters.export(s, os.path.join(PRINT, n + ".step"))


def mesh(shape, name, tol=0.05):
    f = f"/tmp/tab_{name}.stl"; cq.exporters.export(shape, f, tolerance=tol, angularTolerance=0.15)
    return pv.read(f).clean().compute_normals(split_vertices=True, feature_angle=35)


WHITE = "#ecebe6"
F = mesh(parts["front"], "front"); B = mesh(parts["back"], "back"); L = mesh(parts["leg"], "leg")
LO = mesh(parts["leg"].rotate((0, pt.PIVOT_Y, pt.PIVOT_Z), (1, pt.PIVOT_Y, pt.PIVOT_Z), 25), "legopen")
pls = None
for bx in pt.BTN_X:
    p = parts["plunger"].translate((bx, pt.BTN_Y, 0)); pls = p if pls is None else pls.union(p)
P = mesh(pls, "pl")
x0, x1, y0, y1 = pt.SCREEN_WIN
SCR = mesh(box(x0 - 1, x1 + 1, y0 - 1, y1 + 1, 17.8, 18.0), "scr")
BANK = mesh(box(pt.BANK_X0, pt.BANK_X1, pt.BANK_Y0, pt.BANK_Y1, pt.BANK_Z0, pt.BANK_Z1).edges("|Z").fillet(5.5), "bank")
BOARD = mesh(box(-60, 60, -40, 40, -1.6, 0).edges("|Z").fillet(3), "board")
DISP = mesh(box(-43, 43, -13, 37, 8.0, 17.6), "disp")
ESP = mesh(box(21.8, 52.8, -24, 40, -16, -10), "esp")
LD12 = mesh(box(-33, -5, -0.4, 10.6, -11.5, -10.5), "ld12")
LD50 = mesh(box(pt.LD50_C[0] - 22, pt.LD50_C[0] + 22, pt.LD50_C[1] - 7.5, pt.LD50_C[1] + 7.5, pt.Z_LD50, pt.Z_LD50 + 1), "ld50")
KW = dict(smooth_shading=True, specular=0.08, specular_power=10, ambient=0.28, diffuse=0.75)


def plotter(size=(1700, 1150)):
    p = pv.Plotter(off_screen=True, window_size=size, lighting="light kit")
    p.set_background("#f4f4f2", top="#d9dbe0"); return p


def case(p, leg=L, off_f=(0, 0, 0), off_b=(0, 0, 0)):
    p.add_mesh(F.translate(off_f, inplace=False), color=WHITE, **KW)
    p.add_mesh(P.translate(off_f, inplace=False), color="#e0dfda", **KW)
    p.add_mesh(B.translate(off_b, inplace=False), color=WHITE, **KW)
    p.add_mesh(leg.translate(off_b, inplace=False), color="#e2e1dc", **KW)


def save(p, n, cam):
    p.camera_position = cam; p.enable_anti_aliasing("ssaa"); p.screenshot(os.path.join(REND, n)); p.close(); print("saved", n)


p = plotter(); case(p); p.add_mesh(SCR, color="#0c1512", specular=0.8)
save(p, "tablet_front.png", [(-60, -250, 260), (-34, 0, -3), (0, 1, 0)])
p = plotter(); case(p); p.add_mesh(SCR, color="#0c1512", specular=0.8)
save(p, "tablet_close.png", [(-95, -115, 115), (-40, -20, 5), (0, 1, 0)])
p = plotter(); case(p, leg=LO); p.add_mesh(BANK, color="#1b1b1b")
save(p, "tablet_back.png", [(-120, -200, -300), (-34, 0, -10), (0, 1, 0)])
p = plotter((1700, 1300))
p.add_mesh(F.translate((0, 0, 70), inplace=False), color=WHITE, **KW); p.add_mesh(P.translate((0, 0, 55), inplace=False), color="#e0dfda", **KW)
for m, c in ((BOARD, "#2f7d3f"), (DISP, "#c8352b"), (ESP, "#1f3f8a"), (LD12, "#2a62c9"), (SCR, "#0c1512")):
    p.add_mesh(m, color=c)
p.add_mesh(LD50.translate((0, 0, -30), inplace=False), color="#2a62c9")
p.add_mesh(BANK.translate((0, -70, -40), inplace=False), color="#1b1b1b")
p.add_mesh(B.translate((0, 0, -60), inplace=False), color=WHITE, **KW); p.add_mesh(L.translate((0, 0, -80), inplace=False), color="#e2e1dc", **KW)
save(p, "tablet_exploded.png", [(-20, -560, 300), (-34, -10, -5), (0, 0, 1)])
p = plotter((1500, 1000)); case(p, leg=LO); p.add_mesh(SCR, color="#0c1512")
save(p, "tablet_side_standing.png", [(-500, -10, -5), (-34, -10, -5), (0, 1, 0)])

# Interference check for the tablet case against a model of the assembled board and the power bank.
import cadquery as cq
import pulse_tablet as pt
from pulse_case import box, cyl

parts = pt.build()
front, back = parts["front"], parts["back"]
board = box(-60, 60, -40, 40, -1.6, 0).edges("|Z").fillet(3)
for hx, hy in pt.HOLES:
    board = board.cut(cyl(hx, hy, -3, 3, 3.2))
model = {
    "board": board,
    "display module + glass": box(-43, 43, -13, 37, 2.0, 18.0),
    "display header (front)": box(-43, -31, -13, 37, 0, 10.5),
    "ESP32 DevKit (back)": box(21.8, 52.8, -24, 40, -20.4, -1.6),
    "LD2412 (back)": box(-33, -5, -0.4, 10.6, -11.5, -1.6),
    "INA219 (back)": box(-3, 20, 11, 37, -13, -1.6),
    "LD2450 plugs on J5 (back)": box(-14, -7, 22, 35, -20.4, -1.6),
    "front disc caps C10-C13": box(-24, 16, -24, -21, 0, 9.0),
    "front resistors R1-R4": box(-27, 17, -19, -16, 0, 3.5),
    "front cap C8 (tall)": box(-51.2, -44.8, 22.8, 29.2, 0, 12.0),
    "front parts left (C9, JP5, R5/R6)": box(-58, -44, -10, 30, 0, 9.0),
    "expansion header J8": box(-54, -38, -21, -17, 0, 9.0),
    "LD2450 in cradle": box(pt.LD50_C[0] - 22, pt.LD50_C[0] + 22, pt.LD50_C[1] - 7.5, pt.LD50_C[1] + 7.5, pt.Z_LD50, pt.Z_LD50 + 1.0),
    "LD2450 parts on top": box(pt.LD50_C[0] - 20, pt.LD50_C[0] + 20, pt.LD50_C[1] - 6, pt.LD50_C[1] + 6, pt.Z_LD50 + 1.0, pt.Z_LD50 + 7.0),
    "power bank": box(pt.BANK_X0, pt.BANK_X1, pt.BANK_Y0, pt.BANK_Y1, pt.BANK_Z0, pt.BANK_Z1).edges("|Z").fillet(5.5),
}
for bx in pt.BTN_X:
    model[f"switch {bx}"] = box(bx - 3, bx + 3, pt.BTN_Y - 3, pt.BTN_Y + 3, 0, pt.BTN_TIP_Z)


def vol(a, b):
    try:
        return a.intersect(b).val().Volume()
    except Exception:
        return 0.0


print("front shell x back shell: %.2f mm3" % vol(front, back))
for name, m in model.items():
    vf, vb = vol(front, m), vol(back, m)
    print(f"{name:34s} front {vf:7.2f}  back {vb:7.2f} mm3{'' if vf + vb < 0.5 else '   <-- touches'}")
pl = None
for bx in pt.BTN_X:
    p = parts["plunger"].translate((bx, pt.BTN_Y, 0)); pl = p if pl is None else pl.union(p)
print("plungers x front shell: %.2f mm3" % vol(pl, front))
print("leg closed x back: %.2f mm3 (detents only)" % vol(parts["leg"], back))
for ang in (20, 24, 26, 30):
    lo = parts["leg"].rotate((0, pt.PIVOT_Y, pt.PIVOT_Z), (1, pt.PIVOT_Y, pt.PIVOT_Z), ang)
    print(f"leg open {ang} deg x back: %.2f mm3" % vol(lo, back))
bb = front.union(back).val().BoundingBox()
print("case: %.1f x %.1f x %.1f mm" % (bb.xlen, bb.ylen, bb.zlen))
# thinnest wall check: sample the front shell thickness along the wedge
import math

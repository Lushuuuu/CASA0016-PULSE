# Interference check: case parts against a simple model of the assembled PULSE board
# (boxes from the KiCad positions + the measurements of 5 Dec 2026).
import cadquery as cq
import pulse_case as pc
from pulse_case import box, cyl

parts = pc.build()
front, back = parts["front"], parts["back"]

board = box(-60, 60, -40, 40, -1.6, 0).edges("|Z").fillet(3)
for hx, hy in pc.HOLES:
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
    "LD2450 in cradle": box(pc.LD50_C[0] - 22, pc.LD50_C[0] + 22, pc.LD50_C[1] - 7.5, pc.LD50_C[1] + 7.5, pc.Z_LD50, pc.Z_LD50 + 1.0),
    "LD2450 parts on top": box(pc.LD50_C[0] - 20, pc.LD50_C[0] + 20, pc.LD50_C[1] - 6, pc.LD50_C[1] + 6, pc.Z_LD50 + 1.0, pc.Z_LD50 + 7.0),
    "power bank": box(pc.BANK_X0, pc.BANK_X1, pc.BANK_Y0, pc.BANK_Y1, pc.BANK_Z0, pc.BANK_Z1).edges("|Z").fillet(5.5),
}
for bx in pc.BTN_X:
    model[f"switch {bx}"] = box(bx - 3, bx + 3, pc.BTN_Y - 3, pc.BTN_Y + 3, 0, pc.BTN_TIP_Z)


def vol(a, b):
    try:
        return a.intersect(b).val().Volume()
    except Exception:
        return 0.0


print("front shell x back shell: %.2f mm3" % vol(front, back))
for name, m in model.items():
    vf, vb = vol(front, m), vol(back, m)
    flag = "" if vf + vb < 0.5 else "   <-- touches"
    print(f"{name:28s} front {vf:7.2f}  back {vb:7.2f} mm3{flag}")
pl = None
for bx in pc.BTN_X:
    p = parts["plunger"].translate((bx, pc.BTN_Y, 0))
    pl = p if pl is None else pl.union(p)
print("plungers x front shell: %.2f mm3 (0 = free)" % vol(pl, front))
for bx in pc.BTN_X:
    print("plunger tip gap above switch %.2f mm" % (pc.BTN_TIP_Z + 0.6 - pc.BTN_TIP_Z))
print("leg (closed) x back shell: %.2f mm3 (only the 2 detents should touch)" % vol(parts["leg"], back))
for ang in (20, 24, 26, 30):
    leg_o = parts["leg"].rotate((0, pc.PIVOT_Y, pc.PIVOT_Z), (1, pc.PIVOT_Y, pc.PIVOT_Z), ang)
    print(f"leg opened {ang} deg x back shell: %.2f mm3" % vol(leg_o, back))
bb = front.union(back).val().BoundingBox()
print("case size: %.1f wide x %.1f tall x %.1f thick mm" % (bb.xlen, bb.ylen, bb.zlen))

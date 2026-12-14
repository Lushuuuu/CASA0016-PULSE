# Fit check for case v7: every part against a model of the assembled board, LD2450, power bank and USB plug,
# parts against each other, tilt clearance on the stand, and screw engagement.
import math, cadquery as cq
import pulse_shield as ps
from pulse_shield import box, cyl, bbox_board, bw

sp, st = ps.shield_parts(), ps.stand_parts()
B = ps.bbox_board
board = box(-60, 60, ps.YBT, ps.YBT + 1.6, ps.ZC - 40, ps.ZC + 40).edges("|Y").fillet(3)
for hx, hy in ps.HOLES:
    x, _, z = bw(hx, hy, 0); board = board.cut(ps.cyl_y(x, z, ps.YBT - 1, ps.YBT + 3, 3.2))
model = {
    "board": board,
    # front (display) side, board coordinates, heights measured on the build (v3 model)
    "display module + glass": B(-43, 43, -13, 37, 2.0, 18.0),
    "display header": B(-43, -31, -13, 37, 0, 10.5),
    "front disc caps C10-C13": B(-24, 16, -24, -21, 0, 9.0),
    "front resistors R1-R4": B(-27, 17, -19, -16, 0, 3.5),
    "front cap C8 (tall)": B(-51.2, -44.8, 22.8, 29.2, 0, 12.0),
    "front parts left (C9, JP5, R5/R6)": B(-58, -44, -10, 30, 0, 9.0),
    "expansion header J8": B(-54, -38, -21, -17, 0, 9.0),
    # back side (board z negative), from the KiCad footprints
    "ESP32 DevKit": B(21.8, 52.8, -24, 40, -20.4, -1.6),
    "LD2412": B(-33, -5, -0.4, 10.6, -11.5, -1.6),
    "INA219": B(-3, 20, 11, 37, -13, -1.6),
    "LD2450 cable plug J5": B(-14, -7, 22, 38, -20.4, -1.6),
    "C6 radial (back)": B(-12.5, -5.5, 11.0, 18.0, -13.6, -1.6),
    "C1 radial (back)": B(3.0, 10.0, -5.0, 2.0, -13.6, -1.6),
    "C2/C5/C7 discs, JP1 (back)": B(-18, 15.5, -6.5, 16.5, -11.0, -1.6).cut(B(-12.5, -5.5, 11.0, 18.0, -14, -1)),
    "USB-C plug in ESP32 (outside)": B(21.0, 54.0, 40, 52, -23.5, -14.0),
    "power bank": box(-ps.BANK[0] / 2 + 0.5, ps.BANK[0] / 2 - 0.5, ps.Y_OP_IN + 0.5, ps.Y_OP_IN + 0.5 + 64.0, ps.BANK_Z0, ps.BANK_Z0 + 10.5).edges("|Y").fillet(5),
    "LD2450 module": box(ps.LD50_C[0] - ps.LD50[0] / 2, ps.LD50_C[0] + ps.LD50[0] / 2, ps.Y_RIM - ps.LD50_GAP - 1.2, ps.Y_RIM - ps.LD50_GAP,
                         ps.LD50_C[1] - ps.LD50[1] / 2, ps.LD50_C[1] + ps.LD50[1] / 2),
    "LD2450 parts + cable plug": box(ps.LD50_C[0] - 20, ps.LD50_C[0] + 20, ps.Y_RIM - ps.LD50_GAP - 8.0, ps.Y_RIM - ps.LD50_GAP - 1.2,
                                     ps.LD50_C[1] - 6, ps.LD50_C[1] + 6),
}
# LD2450 ends, seen in the photo: cable plug on one end with the cable leaving past the end; pin header on the other.
# Which end is which depends on how it is clipped in, so both ends are checked both ways.
_L, _W = ps.LD50; _cx, _cz = ps.LD50_C; _yb = ps.Y_RIM - ps.LD50_GAP - 1.2
for _s in (-1, 1):
    _e = _cx + _s * _L / 2
    model[f"LD2450 cable plug + cable ({'right' if _s > 0 else 'left'} end)"] = box(*sorted((_e - _s * 7.0, _e + _s * 14.0)), _yb - 6.5, _yb, _cz - 4.5, _cz + 4.5)
    model[f"LD2450 pin header ({'right' if _s > 0 else 'left'} end)"] = box(*sorted((_e - _s * 7.0, _e - _s * 0.5)), _yb - 9.5, _yb, _cz - 5.2, _cz + 5.2)
for bx in ps.BTN_X:
    model[f"switch {bx}"] = B(bx - 3.1, bx + 3.1, ps.BTN_Y - 3.1, ps.BTN_Y + 3.1, 0, ps.BTN_TIP_Z)


def vol(a, b):
    try:
        return a.intersect(b).val().Volume()
    except Exception:
        return 0.0


def flat(d):
    out = {}
    for k, v in d.items():
        if isinstance(v, list):
            for i, q in enumerate(v): out[f"{k}{i + 1}"] = q
        else:
            out[k] = v
    return out


S = flat(sp)
bad = 0
print("== parts x electronics (mm3, should be 0)")
for pn, p in S.items():
    for mn, m in model.items():
        if mn == "USB-C plug in ESP32 (outside)" and pn != "tub":
            continue
        v = vol(p, m)
        if v > 0.05:
            bad += 1; print(f"  {pn:10s} x {mn:32s} {v:8.2f}  <--")
print("== parts x parts")
names = list(S)
for i in range(len(names)):
    for j in range(i + 1, len(names)):
        v = vol(S[names[i]], S[names[j]])
        if v > 0.05:
            bad += 1; print(f"  {names[i]:10s} x {names[j]:10s} {v:8.2f}  <--")
print("== solids per part (1 = one piece)")
for pn, p in list(S.items()) + list(flat(st).items()):
    n = len(p.solids().vals())
    if n != 1:
        bad += 1
    print(f"  {pn:10s} {n}")
print("== stand: tilt sweep")
shield = None
for pn in ("tub", "ring", "hood", "handle_L", "handle_R", "plate"):
    shield = S[pn] if shield is None else shield.union(S[pn])
STD = flat(st)
for tilt in (-25, -15, 0, 15, 25):
    sh = ps.to_stand(shield, tilt)
    hits = [(k, vol(sh, v)) for k, v in STD.items()]
    hits = [(k, round(v, 2)) for k, v in hits if v > 0.05]
    print(f"  tilt {tilt:+3d} deg: {'clear' if not hits else hits}")
    bad += len(hits)
# the stub must sit in the notch and the knob must press on the arm, not bottom out on the stub
stub_end = ps.BAR_X[1] + ps.STUB_L
print(f"== pivot: stub end x={stub_end:.1f}, arm outer x={ps.ARM_X1:.1f} -> knob clamps the arm: {stub_end < ps.ARM_X1}")
print(f"   screw M3x8 thread into the stub: {8 - 2.5 - (ps.ARM_X1 - stub_end):.1f} mm (pilot {10.5} mm deep)")
bb = shield.val().BoundingBox()
print("Shield: %.0f x %.0f x %.0f mm; on the stand %.0f mm tall" % (bb.xlen, bb.ylen, bb.zlen, ps.ZP + (ps.H - ps.PIV_Z)))
print("RESULT:", "ALL CLEAR" if bad == 0 else f"{bad} problems")

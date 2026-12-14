# PULSE handheld case v3 - "tablet wedge" (power bank beside the board) - parametric CadQuery model
# -----------------------------------------------------------------------------
# Coordinates (mm), looking at the screen: X right, Y up, Z towards you. Board centre = (0, 0),
# board front face Z = 0. Board 120 x 80, M3 holes at (+-56, +-36).
# Measured on the device: screen glass 18 mm above the board, switch tips 5 mm (fit test),
# deepest back part 20.4 mm below the board front.
#
# Layout: the power bank (97 x 64 x 10.5) stands on the left, under a sloped grip ("wedge").
# The screen sits in a raised head (front at Z 21); the rest of the front is a deck at Z 13.
# Two shells split at Z = -6 and snap together (hooks on the back shell, windows in the front shell).
# Print: back shell back-face down, no supports. Front shell open side down WITH tree supports.
# -----------------------------------------------------------------------------
import math, os
import cadquery as cq
from pulse_case import box, cyl, cyl_x, rrect

FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"

# ---------------------------------------------------------------- outside
XL, XR, YB, YT = -132.0, 63.6, -51.0, 51.0
R_CORNER = 6.0     # crisp corners (also leaves room for the power bank in the bottom-left corner)
WALL = 2.2
Z_BACK = -27.1; BACK_T = 2.4; Z_BACK_IN = Z_BACK + BACK_T     # -24.7
Z_MID = 13.0                    # front of the deck (buttons, logo)
Z_FRONT = 21.0                  # front of the screen head
FRONT_T = 2.0
Z_HEAD_IN = Z_FRONT - FRONT_T   # 19.0: screen glass at ~18
Z_DECK_IN = Z_MID - FRONT_T     # 11.0: tallest front parts under the deck reach ~9-10
FRONT_CH, BACK_R = 3.0, 5.0
Z_SPLIT = -6.0
HEAD = (-58.0, 58.0, -17.0, 48.0)            # raised screen head
SLOPE_TOP_X, SLOPE_Z_TOP, SLOPE_Z_EDGE = -80.0, Z_MID + 1.0, -2.0   # wedge: from x=-80 down to the left edge

# ---------------------------------------------------------------- board features
HOLES = [(-56, 36), (56, 36), (-56, -36), (56, -36)]
BTN_X = [-18.75, -7.25, 4.25, 15.75]; BTN_Y = -30.75
BTN_TIP_Z = 5.0
LABELS = ["FAR", "NEAR", "PAGE", "ACTION"]
SCREEN_WIN = (-27.0, 36.0, -10.0, 35.5)
USB_SLOT = (21.0, 54.0, -23.5, -14.0)

# radar window + LD2450 cradle (same as v1/v2, relative to the board)
WIN = (-52.0, 4.0, -32.0, 16.0)
WIN_T = 3.7
Z_WIN_IN = Z_BACK + WIN_T
LD50_C = (-24.0, -18.5); LD50_L, LD50_W = 44.5, 15.5
Z_LD50 = Z_WIN_IN + 6.25

# power bank: 64 wide (X) x 97 tall (Y) x 10.5; slides in from the bottom edge; USB-C port faces up
BANK_W, BANK_H, BANK_T = 64.0, 97.0, 10.5
BANK_X1 = -62.6; BANK_X0 = BANK_X1 - BANK_W          # -126.6
BANK_Y1 = YT - WALL - 2.3; BANK_Y0 = BANK_Y1 - BANK_H   # room above it for snap arms; its bottom end sits in the opening
BANK_Z1 = Z_SPLIT - 0.2; BANK_Z0 = BANK_Z1 - BANK_T  # top just under the joint: ribs on the front shell hold it down
BANK_XC = (BANK_X0 + BANK_X1) / 2
ZC_BANK = (BANK_Z0 + BANK_Z1) / 2

# kickstand on the back of the bank side
KS_XC, KS_W = BANK_XC - 2.0, 44.0
PIVOT_Y = 41.0; PIVOT_Z = Z_BACK + 1.7
KS_Y_TOP = PIVOT_Y + 2.5
LEG_W, LEG_T, LEG_HEEL, LEG_LEN = 43.4, 3.0, 1.3, 76.0
KS_Y_BOT = PIVOT_Y - LEG_LEN - 3.0
KS_DEPTH = 3.6
PIN_D = 1.9

# snap hooks: arms on the back shell, windows in the front shell walls (top and bottom edges only;
# the board is too close to the right edge, the wedge too thin at the left edge)
HOOK_W, HOOK_T, HOOK_LEN, BARB = 8.0, 1.4, 8.5, 0.8
# v3.1 fit fixes (v3 closed badly): more clearance where the shells meet
LIP_CLEAR = 0.4        # lip to front-shell wall, per side (v3: 0.2 - too tight for a 195 mm FDM part)
LIP_LEAD = 0.8         # chamfer on the lip's top outer edge so the front shell finds its way on
RIB_GAP = 0.7          # power-bank ribs stop this far above the bank's nominal top (v3: 0.2 - a slightly thick bank held the case open)
WIN_SLACK = 0.5        # snap window extends this far below the barb's catch (v3: 0.2 - hooks failed to click if anything held the shells 0.2 mm apart)
HOOKS = [("T", -78), ("T", -40), ("T", 0), ("B", -40), ("B", 0), ("B", 40)]   # left of -78 the slope is too low; -103..-86 is the bank's plug


# ---------------------------------------------------------------- helpers
def slab(x0, x1, y0, y1, z0, z1, r, off=0.0):
    return rrect(x0 + off, x1 - off, y0 + off, y1 - off, z0, z1, max(0.5, r - off))


def wedge_cutter(dz=0.0):
    pts = [(-66, SLOPE_Z_TOP + 20), (-66, SLOPE_Z_TOP + dz), (SLOPE_TOP_X, SLOPE_Z_TOP + dz),
           (XL - 1, SLOPE_Z_EDGE + dz), (XL - 1, SLOPE_Z_TOP + 20)]
    return cq.Workplane("XZ").polyline(pts).close().extrude(-(YT - YB + 20)).translate((0, YB - 10, 0))


SLOPE_A = math.degrees(math.atan2(SLOPE_Z_TOP - SLOPE_Z_EDGE, SLOPE_TOP_X - (XL - 1)))


def text(word, size, z, x, y, depth=0.7, rot=0):
    t = (cq.Workplane("XY").workplane(offset=z - depth)
         .text(word, size, depth + 3, fontPath=FONT, halign="center", valign="center"))
    if rot:
        t = t.rotate((0, 0, 0), (0, 0, 1), rot)
    return t.translate((x, y, 0))


def trace(pts, y0w, z, w=1.2, d=0.6):
    out = None
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        L = math.hypot(bx - ax, by - ay); ang = math.degrees(math.atan2(by - ay, bx - ax))
        s = box(0, L, -w / 2, w / 2, z - d, z + 3).rotate((0, 0, 0), (0, 0, 1), ang).translate((ax, y0w + ay, 0))
        out = s if out is None else out.union(s)
    for ax, ay in pts:
        out = out.union(cyl(ax, y0w + ay, z - d, z + 3, w))
    return out


def on_slope(x_from, x_to, ya, yb_, depth=0.7):
    L = (x_to - x_from) / math.cos(math.radians(SLOPE_A))
    zs = SLOPE_Z_EDGE + (x_from - (XL - 1)) * math.tan(math.radians(SLOPE_A))
    return box(0, L, ya, yb_, -depth, 8).rotate((0, 0, 0), (0, 1, 0), -SLOPE_A).translate((x_from, 0, zs))


def hook_frame(side, pos):
    if side == "T": return YT - WALL, +1, pos
    return YB + WALL, -1, pos


def yb_box(n0, n1, t0, t1, z0, z1):
    return box(t0, t1, min(n0, n1), max(n0, n1), z0, z1)


# ---------------------------------------------------------------- body
def outer_body():
    b = slab(XL, XR, YB, YT, Z_BACK, Z_MID, R_CORNER).faces(">Z").edges().chamfer(FRONT_CH).faces("<Z").edges().fillet(BACK_R)
    b = b.cut(wedge_cutter())
    x0, x1, y0, y1 = HEAD
    head = slab(x0, x1, y0, y1, Z_MID - 1, Z_FRONT, 6.0).faces(">Z").edges().chamfer(2.5)
    b = b.union(head)
    # sun visor ridge above the screen
    sx0, sx1, sy0, sy1 = SCREEN_WIN
    vis = (cq.Workplane("YZ").polyline([(sy1 + 0.5, Z_FRONT - 0.5), (y1 - 2.6, Z_FRONT - 0.5), (y1 - 2.6, Z_FRONT + 4.5), (sy1 + 2.5, Z_FRONT + 1.6)])
           .close().extrude(sx1 - sx0 + 12).translate((sx0 - 6, 0, 0)))
    b = b.union(vis)
    # bolt-head details on the head
    for hx, hy in ((-52, 41.5), (52, 41.5), (-52, -11), (52, -11)):
        b = b.union(cyl(hx, hy, Z_FRONT - 1, Z_FRONT + 0.9, 5.5))
    # button guard bar
    bar = slab(BTN_X[0] - 7, BTN_X[-1] + 7, BTN_Y - 7, BTN_Y + 7, Z_MID - 1, Z_MID + 2.5, 3).faces(">Z").edges().chamfer(0.8)
    b = b.union(bar)
    # armour pieces on the right corners (chamfered underneath so they print without support)
    for ya, yb_ in ((25.0, 41.0), (-41.0, -25.0)):
        arm = (cq.Workplane("XZ").polyline([(XR - 2, -23.8), (XR + 1.8, -20.0), (XR + 1.8, 8.0), (XR - 2, 8.0)])
               .close().extrude(-(yb_ - ya)).translate((0, ya, 0)))
        for k in range(3):
            g0 = ya + 3.5 + k * 4.0
            arm = arm.cut(box(XR + 0.6, XR + 3, g0, g0 + 1.4, -30, 10))
        b = b.union(arm)
    return b


def cavity():
    c = slab(XL, XR, YB, YT, Z_BACK_IN, Z_DECK_IN, R_CORNER, WALL)
    c = c.faces("<Z").edges().fillet(BACK_R - WALL).faces(">Z").edges().chamfer(1.4)   # keeps ~1.8 mm at the front chamfer
    x0, x1, y0, y1 = HEAD
    c = c.union(slab(x0, x1, y0, y1, Z_DECK_IN - 0.5, Z_HEAD_IN, 6.0, 2.0).faces(">Z").edges().chamfer(1.0))
    c = c.cut(wedge_cutter(dz=-FRONT_T / math.cos(math.radians(SLOPE_A))))
    return c


# ---------------------------------------------------------------- snap hooks
def hook_arm(side, pos):
    inner, s, t = hook_frame(side, pos)
    t0, t1 = t - HOOK_W / 2, t + HOOK_W / 2
    na, nb = inner - s * (0.2 + HOOK_T), inner - s * 0.2
    root = yb_box(na, inner, t0, t1, Z_SPLIT - 3.4, Z_SPLIT + 0.01)   # stays 0.3 mm above the power bank
    arm = yb_box(na, nb, t0, t1, Z_SPLIT - 0.01, Z_SPLIT + HOOK_LEN)
    zt = Z_SPLIT + HOOK_LEN
    nt = nb + s * BARB
    pts = [(nb, zt - 2.0), (nt, zt - 2.0), (nt, zt - 1.6), (nb, zt)]   # catch underneath, ramp on top
    barb = cq.Workplane("YZ").polyline(pts).close().extrude(HOOK_W).translate((t0, 0, 0))
    return root.union(arm).union(barb)


def hook_window(side, pos):
    inner, s, t = hook_frame(side, pos)
    zt = Z_SPLIT + HOOK_LEN
    return yb_box(inner - s * 0.5, inner + s * (WALL + 3), t - HOOK_W / 2 - 0.5, t + HOOK_W / 2 + 0.5, zt - 2.0 - WIN_SLACK, zt + 0.4)


# ---------------------------------------------------------------- shells
def build():
    body = outer_body()
    cav = cavity()
    shell = body.cut(cav)
    # shadow line at the joint, and vent grooves on the right side
    ring = slab(XL, XR, YB, YT, Z_SPLIT - 0.8, Z_SPLIT + 0.8, R_CORNER, -3).cut(slab(XL, XR, YB, YT, Z_SPLIT - 2, Z_SPLIT + 2, R_CORNER, 0.8))
    shell = shell.cut(ring)
    for k in range(6):
        zz = -18 + k * 3.4
        if abs(zz + 0.7 - Z_SPLIT) < 1.6:
            continue
        shell = shell.cut(box(XR - 0.8, XR + 3, -14, 16, zz, zz + 1.4))
    big = 500
    front = shell.intersect(box(-big, big, -big, big, Z_SPLIT, 100))
    back = shell.intersect(box(-big, big, -big, big, -100, Z_SPLIT))
    front = make_front(front, body)
    back = make_back(back, front)
    return dict(front=front, back=back, plunger=make_plunger(), leg=make_leg(), test=make_test(front))


def make_front(front, body):
    inside = body.intersect(box(-500, 500, -500, 500, BANK_Z1 + 0.2, 100))
    feats = None
    def add(s):
        nonlocal feats
        feats = s if feats is None else feats.union(s)
    for hx, hy in HOLES:                                   # posts onto the board + locating pins
        add(cyl(hx, hy, 0.0, Z_HEAD_IN + 0.5, 6.5))
    for bx in BTN_X:                                       # button guide tubes
        add(cyl(bx, BTN_Y, 8.4, Z_DECK_IN + 0.5, 10.4))
    for rx in (-118.0, -104.0, -90.0, -76.0):              # ribs holding the power bank down
        add(box(rx - 0.8, rx + 0.8, BANK_Y0 + 4, BANK_Y1 - 4, BANK_Z1 + RIB_GAP, 40))
    front = front.union(feats.intersect(inside))
    for hx, hy in HOLES:
        front = front.union(cq.Workplane("XY").circle(1.35).extrude(1.4).faces("<Z").chamfer(0.4).translate((hx, hy, -1.4)))
    # screen window with a 40-degree chamfer
    sx0, sx1, sy0, sy1 = SCREEN_WIN
    front = front.cut(rrect(sx0, sx1, sy0, sy1, Z_HEAD_IN - 2, Z_FRONT + 10, 2.0))
    cone = (cq.Workplane("XY").workplane(offset=Z_HEAD_IN - 0.01).sketch().rect(sx1 - sx0, sy1 - sy0).vertices().fillet(2.0).finalize()
            .extrude(FRONT_T + 0.02, taper=-40).translate(((sx0 + sx1) / 2, (sy0 + sy1) / 2, 0)))
    front = front.cut(cone)
    # buttons: holes through deck and bar, round pockets in the bar
    for bx in BTN_X:
        front = front.cut(cyl(bx, BTN_Y, 7.0, Z_MID + 5, 7.4))
        front = front.cut(cyl(bx, BTN_Y, Z_MID + 1.0, Z_MID + 5, 9.4))
    # bolt slots, range ticks, labels, logo, name, heartbeat, wedge grooves
    for hx, hy in ((-52, 41.5), (52, 41.5), (-52, -11), (52, -11)):
        front = front.cut(box(hx - 2, hx + 2, hy - 0.45, hy + 0.45, Z_FRONT + 0.4, Z_FRONT + 2))
    for k in range(13):
        tx = sx0 + 2 + k * (sx1 - sx0 - 4) / 12
        front = front.cut(box(tx - 0.35, tx + 0.35, sy0 - 3.8 - (0.9 if k % 3 == 0 else 0), sy0 - 2.4, Z_FRONT - 0.5, Z_FRONT + 3))
    front = front.cut(text("24 GHz", 2.8, Z_FRONT, 47.0, -3.0, 0.5))
    for bx, w in zip(BTN_X, LABELS):
        front = front.cut(text(w, 2.9, Z_MID, bx + (0.8 if w == "ACTION" else 0), BTN_Y - 10.5, 0.6))
    front = front.cut(text("PULSE", 11, Z_MID, -54, -24, 0.8))
    front = front.cut(text("BY LUCA TUREA", 3.4, Z_MID, -54, -33.5, 0.6))
    pts = [(-78, 0), (-62, 0), (-58, 2.0), (-55.5, -1.0), (-52.5, 6.5), (-49.5, -1.2), (-46.5, 1.5), (-44, 0), (56, 0)]
    front = front.cut(trace(pts, -46.3, Z_MID))
    for k in range(9):
        yy = -40 + k * 9.5
        front = front.cut(on_slope(XL + 6 if k % 2 == 0 else XL + 16, -90, yy - 1.0, yy + 1.0))
    # snap windows
    for side, pos in HOOKS:
        front = front.cut(hook_window(side, pos))
    return front


def make_back(back, front):
    # lip that the front shell slides over (gaps at the hooks and the bottom opening; trimmed under the wedge)
    lip = slab(XL, XR, YB, YT, Z_SPLIT - 0.01, Z_SPLIT + 3, R_CORNER, WALL + LIP_CLEAR).faces(">Z").edges().chamfer(LIP_LEAD)
    lip = lip.cut(slab(XL, XR, YB, YT, Z_SPLIT - 1, Z_SPLIT + 4, R_CORNER, WALL + LIP_CLEAR + 1.2))
    for side, pos in HOOKS:
        inner, s, t = hook_frame(side, pos)
        lip = lip.cut(yb_box(inner - s * 6, inner + s * 1, t - 5.5, t + 5.5, Z_SPLIT - 1, Z_SPLIT + 4))
    lip = lip.cut(box(BANK_X0 - 1.5, BANK_X1 + 1.5, YB - 1, YB + WALL + 4, Z_SPLIT - 1, Z_SPLIT + 4))
    lip = lip.cut(front)
    back = back.union(lip)
    for side, pos in HOOKS:
        back = back.union(hook_arm(side, pos))
    # posts under the board
    for hx, hy in HOLES:
        back = back.union(cyl(hx, hy, Z_BACK_IN - 0.5, -1.6, 5.4))
    # radar window (uniform 3.7 mm) + groove + label
    wx0, wx1, wy0, wy1 = WIN
    back = back.union(box(wx0, wx1, wy0, wy1, Z_BACK_IN - 0.5, Z_WIN_IN))
    ring = rrect(wx0 - 1.6, wx1 + 1.6, wy0 - 1.6, wy1 + 1.6, Z_BACK - 1, Z_BACK + 0.5, 4.0).cut(
        rrect(wx0 - 0.8, wx1 + 0.8, wy0 - 0.8, wy1 + 0.8, Z_BACK - 2, Z_BACK + 1, 3.2))
    back = back.cut(ring)
    lbl = (cq.Workplane("XY").workplane(offset=Z_BACK - 2).text("RADAR", 3.5, 2.6, fontPath=FONT, halign="center", valign="center")
           .mirror("YZ").translate(((wx0 + wx1) / 2, wy0 - 5.0, 0)))     # mirrored: reads correctly from behind
    back = back.cut(lbl)
    # LD2450 cradle
    cx, cy = LD50_C
    lx0, lx1, ly0, ly1 = cx - LD50_L / 2, cx + LD50_L / 2, cy - LD50_W / 2, cy + LD50_W / 2
    for yy0, yy1 in ((ly0 - 1.2, ly0), (ly1, ly1 + 1.2)):
        back = back.union(box(lx0 + 6, lx1 - 6, yy0, yy1, Z_WIN_IN - 0.1, Z_LD50 + 2.5))
    for xx0, xx1 in ((lx0, lx0 + 2.0), (lx1 - 2.0, lx1)):
        back = back.union(box(xx0, xx1, ly0, ly1, Z_WIN_IN - 0.1, Z_LD50))
    for yy0, yy1 in ((ly0, ly0 + 0.4), (ly1 - 0.4, ly1)):
        back = back.union(box(cx - 3, cx + 3, yy0, yy1, Z_LD50 + 1.15, Z_LD50 + 1.8))
    for gy in (-5.0, 25.0):                                   # LD2450 cable guides (left of the board)
        for gx in (-57.5, -53.0):
            back = back.union(cyl(gx, gy, Z_BACK_IN - 0.5, Z_BACK_IN + 7, 2.2))
    # ESP32 USB-C slot in the top edge
    ux0, ux1, uz0, uz1 = USB_SLOT
    back = back.cut(box(ux0, ux1, YT - WALL - 1, YT + 2, uz0, uz1).edges("|Y").fillet(2.5))
    # ---- power bank pocket (left): floor, divider wall, bottom opening, port hole in the top edge
    gx0 = XL + WALL
    back = back.union(box(gx0 - 0.5, BANK_X1 + 1.8, YB + WALL - 0.5, YT - WALL + 0.5, Z_BACK_IN - 0.5, BANK_Z0 - 0.2))
    back = back.union(box(BANK_X1 + 0.4, BANK_X1 + 1.8, YB + WALL - 0.5, YT - WALL + 0.5, Z_BACK_IN - 0.5, Z_SPLIT - 0.2))
    for sx0, sx1 in ((BANK_X0 + 0.5, BANK_XC - 9.5), (-72.0, BANK_X1 + 0.5)):   # stops above the bank's top end (clear of plug and snap arm)
        back = back.union(box(sx0, sx1, BANK_Y1 + 0.2, YT - WALL + 0.5, BANK_Z0 - 0.2, BANK_Z1 - 2.5))
    back = back.cut(box(BANK_X0 - 0.6, BANK_X1 + 0.6, YB - 2, YB + WALL + 1, BANK_Z0 - 0.2, Z_SPLIT + 1))
    back = back.cut(cyl(BANK_XC, YB, Z_BACK - 1, Z_SPLIT + 1, 22.0))
    back = back.cut(box(BANK_XC - 7.5, BANK_XC + 7.5, YT - WALL - 1, YT + 2, ZC_BANK - 4.75, ZC_BANK + 4.75).edges("|Y").fillet(3.0))
    # ---- kickstand recess, finger notch, hinge pin hole (from the left edge), detents
    kx0, kx1 = KS_XC - KS_W / 2, KS_XC + KS_W / 2
    back = back.cut(box(kx0, kx1, KS_Y_BOT, KS_Y_TOP, Z_BACK - 1, Z_BACK + KS_DEPTH))
    back = back.cut(cyl(KS_XC, KS_Y_BOT, Z_BACK - 1, Z_BACK + KS_DEPTH, 18.0))
    back = back.cut(cyl_x(PIVOT_Y, PIVOT_Z, XL - 2, kx1 + 2.0, PIN_D))
    for sx in (-1, 1):
        xe = KS_XC + sx * KS_W / 2
        back = back.union(box(xe - (0.4 if sx > 0 else 0), xe + (0 if sx > 0 else 0.4), KS_Y_BOT + 8, KS_Y_BOT + 12, Z_BACK + 0.3, Z_BACK + 1.0))
    # ---- cable clips on the top edge for the power cable (bank port -> ESP32)
    for cxp in (-60.0, -25.0, 5.0):
        # starts above the rounded back edge (a clip starting lower would float in mid-air when printing)
        prof = cq.Workplane("YZ").polyline([(YT - 0.6, -21.0), (YT + 5.4, -15.0), (YT + 5.4, Z_SPLIT - 0.5), (YT - 0.6, Z_SPLIT - 0.5)]).close().extrude(8)
        clip = prof.translate((cxp - 4, 0, 0))
        clip = clip.cut(cyl_x(YT + 2.6, ZC_BANK, cxp - 5, cxp + 5, 4.4))
        clip = clip.cut(box(cxp - 5, cxp + 5, YT + 1.1, YT + 4.1, ZC_BANK, 0))
        back = back.union(clip)
    return back


def make_plunger():
    shaft = cq.Workplane("XY").circle(3.5).extrude(Z_MID + 2.2 - 8.2).translate((0, 0, 8.2)).faces(">Z").chamfer(0.5)
    flange = cyl(0, 0, 7.0, 8.2, 9.6)
    tip = cyl(0, 0, BTN_TIP_Z + 0.7, 7.0, 3.0)
    return shaft.union(flange).union(tip)


def make_leg():
    y_top = PIVOT_Y + LEG_HEEL
    y_bot = PIVOT_Y - LEG_LEN
    leg = box(KS_XC - LEG_W / 2, KS_XC + LEG_W / 2, y_bot, y_top, Z_BACK + 0.2, Z_BACK + 0.2 + LEG_T)
    leg = leg.edges("|Z and <Y").fillet(6.0)
    leg = leg.cut(cyl_x(PIVOT_Y, PIVOT_Z, KS_XC - LEG_W, KS_XC + LEG_W, PIN_D))
    for k in range(3):
        leg = leg.cut(box(KS_XC - 12, KS_XC + 12, y_bot + 5 + k * 2.2, y_bot + 5.8 + k * 2.2, Z_BACK - 1, Z_BACK + 0.6))
    return leg


def make_test(front):
    keep = box(-63, 66, -55, 60, 8.0, 40)
    for hx, hy in HOLES:
        keep = keep.union(cyl(hx, hy, -3, 30, 7.5))
    return front.intersect(keep)


if __name__ == "__main__":
    parts = build()
    for name, p in parts.items():
        print(name, "volume %.1f cm3" % (p.val().Volume() / 1000), "valid", p.val().isValid())

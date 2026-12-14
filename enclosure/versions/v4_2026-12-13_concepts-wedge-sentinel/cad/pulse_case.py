# PULSE handheld case v1 - parametric CadQuery model
# -----------------------------------------------------------------------------
# Coordinates (mm), looking at the screen:
#   X  = across the board (board centre = 0, right = +)
#   Y  = up (board centre = 0; the grip with the power bank is below, Y < -40)
#   Z  = towards you (board front/top copper face = 0, screen glass at +18, back parts down to -20.4)
# Board: 120 x 80 mm, M3 holes 4 mm from each corner -> (+-56, +-36).
# Measured on the real device (5 Dec 2026): screen glass 18 mm above the board, button tips 7 mm,
# deepest back part 20.4 mm below the board's front face.
# Parts: front shell, back shell (snap together), 4 button plungers, kickstand, fit-test frame.
# Run: python3 pulse_case.py  -> STEP + STL in ../print, renders made by render.py
# -----------------------------------------------------------------------------
import cadquery as cq
import math, os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "print")

# ---------------------------------------------------------------- main sizes
W = 63.6            # half width of the case (board half width 60 + 1.4 gap + 2.2 wall)
TOP = 43.6          # top outer edge (board top edge at 40)
BOT = -111.6        # bottom outer edge (grip with the power bank)
R_CORNER = 8.0      # corner radius seen from the front
WALL = 2.2          # side walls
Z_FRONT_IN = 19.0   # inside of the front wall (screen glass at ~18 -> 1 mm gap)
FRONT_T = 2.0
Z_FRONT = Z_FRONT_IN + FRONT_T          # 21.0 front face
Z_BACK_IN = -24.7   # inside of the back wall (deepest back part at -20.4 -> 4.3 mm gap)
BACK_T = 2.4
Z_BACK = Z_BACK_IN - BACK_T             # -27.1 back face
EDGE_R = 5.0        # rounding of the back face edges (comfortable in the hand)
FRONT_CH = 3.5      # crisp 45-degree chamfer around the front face
SEAM = (0.8, 1.6)   # shadow-line groove around the case at the joint: depth, height
DECK = dict(depth=1.2, pad=1.2)   # recessed button deck around the 4 buttons
LABELS = ["FAR", "NEAR", "PAGE", "ACTION"]   # engraved under the buttons (UP, DOWN, SEL, BACK on the board)
LABEL_SIZE = 3.0
Z_SPLIT = -6.0      # front shell above, back shell below
# grip: narrower than the top (seen from the front), joined by a smooth S-curve
WG = 52.9            # half width of the grip (power bank 97 mm + snap arms + walls)
Y_WAIST = -64.0      # S-curve from Y_WAIST (grip width) up to Y_WAIST + 20 (full width)
R_WAIST = 12.0

# board features
HOLES = [(-56, 36), (56, 36), (-56, -36), (56, -36)]
BTN_X = [-18.75, -7.25, 4.25, 15.75]; BTN_Y = -30.75
BTN_TIP_Z = 5.0      # top of the switch stems. Was 7.0 from a ruler; the fit test showed ~2 mm gap -> 6x6x5 mm switches
CAP_PROUD = 2.0      # how far the button caps stand above the recessed button deck (0.8 above the main face)
SCREEN_WIN = (-27.0, 36.0, -10.0, 35.5)        # x0, x1, y0, y1 of the visible screen window
SCREEN_BEZEL = 2.0                              # recessed frame around the window
USB_SLOT = (21.0, 54.0, -23.5, -14.0)           # x0, x1, z0, z1 in the top wall (both ESP32 USB-C ports)

# radar window (back): LD2412 X -33..-5, Y -0.4..10.6; LD2450 below it in a cradle
WIN = (-52.0, 4.0, -32.0, 16.0)
WIN_T = 3.7          # = half a wavelength at 24 GHz in PLA (eps ~2.8): the wall looks almost transparent
Z_WIN_IN = Z_BACK + WIN_T                       # -23.4
LD50_C = (-24.0, -18.5); LD50_L, LD50_W = 44.5, 15.5   # LD2450 44 x 15 mm + clearance
LD50_ANT_GAP = 6.25  # antenna to window = half a wavelength in air
Z_LD50 = Z_WIN_IN + LD50_ANT_GAP                # -17.15 underside (antenna side) of the LD2450

# power bank (Vetter MagBank Elite 5s, measured 97 x 64 x 10.5): slides up into the grip from an
# opening in the bottom; its USB-C port (middle of the right short end) faces a hole in the right wall.
# With the cable plugged in, the bank cannot slide out.
BANK_L, BANK_H, BANK_T = 97.0, 64.0, 10.5
BANK_X0, BANK_X1 = -BANK_L / 2, BANK_L / 2
BANK_Y1 = -43.2                                 # top end (rests against the pocket top wall)
BANK_Y0 = BANK_Y1 - BANK_H                      # -107.2
BANK_Z0 = -20.2; BANK_Z1 = BANK_Z0 + BANK_T     # -9.7
# kickstand (recess in the back of the grip, filament hinge pin along X)
KS_W = 44.0; KS_Y_TOP = -47.5; KS_DEPTH = 3.6
PIVOT_Y = -50.0; PIVOT_Z = Z_BACK + 1.7        # -25.4
LEG_W = 43.4; LEG_T = 3.0; LEG_HEEL = 1.3; LEG_LEN = 55.0
PIN_D = 1.9          # for a piece of 1.75 mm filament

# snap hooks: front-shell arms reaching down into windows in the back shell
HOOK_W, HOOK_T, HOOK_LEN, BARB = 8.0, 1.4, 8.5, 0.8
HOOKS = [("R", 20), ("R", -20), ("L", 20), ("L", -20), ("L", -80), ("L", -100), ("R", -95), ("T", -40), ("T", 5)]


# ---------------------------------------------------------------- helpers
def outline(off=0.0):
    """Case outline seen from the front (full width at the top, narrower grip), shrunk by `off`."""
    r, rc = R_CORNER, R_WAIST
    D = W - WG
    phi = math.acos(1 - D / (2 * rc))
    k = math.sqrt(0.5)
    ya = Y_WAIST
    yb = ya + 2 * rc * math.sin(phi)
    def side(sg):   # points from the grip up to the top along one side (sg = +1 right, -1 left)
        c1 = (sg * (WG + rc), ya)
        m1 = (c1[0] - sg * rc * math.cos(phi / 2), ya + rc * math.sin(phi / 2))
        p1 = (c1[0] - sg * rc * math.cos(phi), ya + rc * math.sin(phi))
        c2 = (c1[0] - sg * 2 * rc * math.cos(phi), ya + 2 * rc * math.sin(phi))
        m2 = (c2[0] + sg * rc * math.cos(phi / 2), c2[1] - rc * math.sin(phi / 2))
        p2 = (sg * W, yb)
        return m1, p1, m2, p2
    rm1, rp1, rm2, rp2 = side(+1)
    lm1, lp1, lm2, lp2 = side(-1)
    q = 1 - k
    wp = (cq.Workplane("XY").moveTo(-WG + r, BOT).lineTo(WG - r, BOT)
          .threePointArc((WG - r * q, BOT + r * q), (WG, BOT + r)).lineTo(WG, ya)
          .threePointArc(rm1, rp1).threePointArc(rm2, rp2).lineTo(W, TOP - r)
          .threePointArc((W - r * q, TOP - r * q), (W - r, TOP)).lineTo(-W + r, TOP)
          .threePointArc((-W + r * q, TOP - r * q), (-W, TOP - r)).lineTo(-W, yb)
          .threePointArc(lm2, lp1).threePointArc(lm1, (-WG, ya)).lineTo(-WG, BOT + r)
          .threePointArc((-WG + r * q, BOT + r * q), (-WG + r, BOT)).close())
    if off:
        wp = wp.offset2D(-off, kind="arc")
    return wp


def prism(off, z0, z1):
    return outline(off).extrude(z1 - z0).translate((0, 0, z0))


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def cyl_x(y, z, x0, x1, d):
    return cq.Workplane("YZ").circle(d / 2).extrude(x1 - x0).translate((x0, y, z))


def rrect(x0, x1, y0, y1, z0, z1, r):
    return box(x0, x1, y0, y1, z0, z1).edges("|Z").fillet(r)


def hook_frame(side, pos):
    """(inner wall coordinate, outward sign, axis) for a hook."""
    half = W if pos > Y_WAIST + 20 else WG
    if side == "R": return half - WALL, +1, "x", pos
    if side == "L": return -(half - WALL), -1, "x", pos
    if side == "T": return TOP - WALL, +1, "y", pos
    return BOT + WALL, -1, "y", pos


def place(n0, n1, t0, t1, z0, z1, axis):
    """box from wall-normal range n, along-wall range t."""
    if axis == "x": return box(min(n0, n1), max(n0, n1), t0, t1, z0, z1)
    return box(t0, t1, min(n0, n1), max(n0, n1), z0, z1)


# ---------------------------------------------------------------- shells
def fillet_near(shape, r, test):
    try:
        return shape.edges(cq.selectors.BoxSelector(*test)).fillet(r)
    except Exception as e:
        print("fillet skipped", r, test, e)
        return shape


def make_shell():
    body = prism(0, Z_BACK, Z_FRONT).faces(">Z").edges().chamfer(FRONT_CH).faces("<Z").edges().fillet(EDGE_R)
    cav = prism(WALL, Z_BACK_IN, Z_FRONT_IN).faces(">Z").edges().chamfer(FRONT_CH - 1.37).faces("<Z").edges().fillet(EDGE_R - WALL)
    shell = body.cut(cav)
    # shadow line at the joint between the two halves
    d, h = SEAM
    ring = prism(-2, Z_SPLIT - h / 2, Z_SPLIT + h / 2).cut(prism(d, Z_SPLIT - h, Z_SPLIT + h))
    return shell.cut(ring)


def split(shell):
    big = 400
    front = shell.intersect(box(-big, big, -big, big, Z_SPLIT, 100))
    back = shell.intersect(box(-big, big, -big, big, -100, Z_SPLIT))
    return front, back


def hook_arm(side, pos):
    inner, s, axis, t = hook_frame(side, pos)
    t0, t1 = t - HOOK_W / 2, t + HOOK_W / 2
    # root block glued to the front shell wall (below the board: board back face is at -1.6)
    root = place(inner - s * (0.2 + HOOK_T), inner, t0, t1, Z_SPLIT, -2.0, axis)
    arm = place(inner - s * (0.2 + HOOK_T), inner - s * 0.2, t0, t1, Z_SPLIT - HOOK_LEN, Z_SPLIT + 0.01, axis)
    # barb: flat catch on top, ramp underneath (it slides over the back shell edge, then clicks into the window)
    zb, zc = Z_SPLIT - HOOK_LEN, Z_SPLIT - HOOK_LEN + 2.0
    nb = inner - s * 0.2
    nt = nb + s * BARB
    pts = [(nb, zb), (nt, zc - 0.4), (nt, zc), (nb, zc)]
    if axis == "x":
        barb = cq.Workplane("XZ").polyline(pts).close().extrude(-HOOK_W).translate((0, t0, 0))
    else:
        barb = cq.Workplane("YZ").polyline(pts).close().extrude(HOOK_W).translate((t0, 0, 0))
    return root.union(arm).union(barb)


def hook_window(side, pos):
    inner, s, axis, t = hook_frame(side, pos)
    zc = Z_SPLIT - HOOK_LEN + 2.0
    return place(inner - s * 0.5, inner + s * (WALL + 3.0), t - HOOK_W / 2 - 0.5, t + HOOK_W / 2 + 0.5,
                 Z_SPLIT - HOOK_LEN - 0.4, zc + 0.2, axis)


def lip_gaps():
    g = None
    for side, pos in HOOKS:
        inner, s, axis, t = hook_frame(side, pos)
        b = place(inner - s * 6, inner + s * 1, t - 5.5, t + 5.5, Z_SPLIT - 1, Z_SPLIT + 4, axis)
        g = b if g is None else g.union(b)
    return g.union(box(BANK_X0 - 1.5, BANK_X1 + 1.5, BOT - 1, BOT + WALL + 4, Z_SPLIT - 1, Z_SPLIT + 4))


def make_front(front):
    # screen: window + recessed bezel
    x0, x1, y0, y1 = SCREEN_WIN
    front = front.cut(rrect(x0, x1, y0, y1, Z_FRONT_IN - 1, Z_FRONT + 1, 2.0))
    # 45-degree chamfered opening: the screen looks closer to the surface and nothing shades its edges
    cone = (cq.Workplane("XY").workplane(offset=Z_FRONT_IN - 0.01)
            .sketch().rect(x1 - x0, y1 - y0).vertices().fillet(2.0).finalize()
            .extrude(FRONT_T + 0.02, taper=-45).translate(((x0 + x1) / 2, (y0 + y1) / 2, 0)))
    front = front.cut(cone)
    # buttons: holes + guide tubes
    dx0, dx1 = BTN_X[0] - 5.75, BTN_X[-1] + 5.75
    dy0, dy1 = BTN_Y - 6.25, BTN_Y + 6.25
    front = front.union(rrect(dx0 - 1, dx1 + 1, dy0 - 1, dy1 + 1, Z_FRONT_IN - DECK["pad"], Z_FRONT_IN + 0.5, 6.0))  # thicker wall under the deck
    front = front.cut(rrect(dx0, dx1, dy0, dy1, Z_FRONT - DECK["depth"], Z_FRONT + 1, 6.249))                       # the deck
    for bx in BTN_X:
        front = front.union(cyl(bx, BTN_Y, 10.0, Z_FRONT_IN - DECK["pad"] + 0.5, 10.4))
        front = front.cut(cyl(bx, BTN_Y, 9.0, Z_FRONT + 1, 7.4))
    font_l = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
    for bx, word in zip(BTN_X, LABELS):
        t = (cq.Workplane("XY").workplane(offset=Z_FRONT - 0.6)
             .text(word, LABEL_SIZE, 2, fontPath=font_l, halign="center", valign="center")
             .translate((bx + (1.2 if word == "ACTION" else -0.3 if word == "PAGE" else 0), dy0 - 3.0, 0)))
        front = front.cut(t)
    # posts that press the board onto the back-shell posts, with a locating pin in each M3 hole
    for hx, hy in HOLES:
        front = front.union(cyl(hx, hy, 0.0, Z_FRONT_IN + 0.5, 6.5))
        pin = cq.Workplane("XY").circle(1.35).extrude(1.4).faces("<Z").chamfer(0.4).translate((hx, hy, -1.4))
        front = front.union(pin)
    # snap arms
    for side, pos in HOOKS:
        front = front.union(hook_arm(side, pos))
    # logo on the grip
    font = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
    logo = (cq.Workplane("XY").workplane(offset=Z_FRONT - 0.8)
            .text("PULSE", 15, 3, fontPath=font, halign="center", valign="center").translate((0, -82, 0)))
    sub = (cq.Workplane("XY").workplane(offset=Z_FRONT - 0.5)
           .text("R F   S E N S I N G", 3.6, 3, fontPath=font, halign="center", valign="center").translate((0, -93, 0)))
    front = front.cut(logo).cut(sub)
    # a "pulse" trace across the grip
    pts = [(-38, 0), (-13, 0), (-9, 2.5), (-5.5, -1.5), (-2, 9.0), (2, -7.0), (5.5, 2.0), (9, 0), (38, 0)]
    y0w, wdt = -62.0, 1.3
    for (ax, ay), (bx_, by_) in zip(pts, pts[1:]):
        L = math.hypot(bx_ - ax, by_ - ay); ang = math.degrees(math.atan2(by_ - ay, bx_ - ax))
        seg = (box(0, L, -wdt / 2, wdt / 2, Z_FRONT - 0.6, Z_FRONT + 1)
               .rotate((0, 0, 0), (0, 0, 1), ang).translate((ax, y0w + ay, 0)))
        front = front.cut(seg)
    for ax, ay in pts:
        front = front.cut(cyl(ax, y0w + ay, Z_FRONT - 0.6, Z_FRONT + 1, wdt))
    # ribs that hold the power bank down in its pocket (and stiffen the grip)
    for rx in (-36.0, -12.0, 12.0, 36.0):
        front = front.union(box(rx - 0.8, rx + 0.8, BANK_Y0 + 3, BANK_Y1 - 3, BANK_Z1 + 0.2, Z_FRONT_IN + 0.5))
    return front


def make_back(back):
    # lip that the front shell slides over (with gaps at the snap arms)
    lip = prism(WALL + 0.2, Z_SPLIT, Z_SPLIT + 3).cut(prism(WALL + 1.4, Z_SPLIT - 1, Z_SPLIT + 4))
    lip = lip.cut(lip_gaps())
    back = back.union(lip)
    for side, pos in HOOKS:
        back = back.cut(hook_window(side, pos))
    # posts under the board
    for hx, hy in HOLES:
        back = back.union(cyl(hx, hy, Z_BACK_IN - 0.5, -1.6, 5.4))
    # radar window: thicker, flat, uniform; a thin groove marks it on the outside
    wx0, wx1, wy0, wy1 = WIN
    back = back.union(box(wx0, wx1, wy0, wy1, Z_BACK_IN - 0.5, Z_WIN_IN))
    ring = rrect(wx0 - 1.6, wx1 + 1.6, wy0 - 1.6, wy1 + 1.6, Z_BACK - 1, Z_BACK + 0.5, 4.0).cut(
        rrect(wx0 - 0.8, wx1 + 0.8, wy0 - 0.8, wy1 + 0.8, Z_BACK - 2, Z_BACK + 1, 3.2))
    back = back.cut(ring)
    font = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"
    lbl = (cq.Workplane("XY").workplane(offset=Z_BACK - 1)
           .text("RADAR", 3.5, 1.4, fontPath=font, halign="center", valign="center")
           .mirror("YZ").translate(((wx0 + wx1) / 2, wy0 - 5.0, 0)))   # mirrored: read from behind
    back = back.cut(lbl)
    # LD2450 cradle: long side walls + low end ledges; antenna side 6.25 mm from the window
    cx, cy = LD50_C
    lx0, lx1, ly0, ly1 = cx - LD50_L / 2, cx + LD50_L / 2, cy - LD50_W / 2, cy + LD50_W / 2
    for yy0, yy1 in ((ly0 - 1.2, ly0), (ly1, ly1 + 1.2)):
        back = back.union(box(lx0 + 6, lx1 - 6, yy0, yy1, Z_WIN_IN - 0.1, Z_LD50 + 2.5))
    for xx0, xx1 in ((lx0, lx0 + 2.0), (lx1 - 2.0, lx1)):
        back = back.union(box(xx0, xx1, ly0, ly1, Z_WIN_IN - 0.1, Z_LD50))
    for yy0, yy1 in ((ly0, ly0 + 0.4), (ly1 - 0.4, ly1)):        # snap bumps over the board's long edges
        back = back.union(box(cx - 3, cx + 3, yy0, yy1, Z_LD50 + 1.15, Z_LD50 + 1.8))
    # cable guides for the LD2450 cable on the left (pairs of pins, cable goes between them)
    for gy in (-5.0, 25.0):
        for gx in (-57.5, -53.0):
            back = back.union(cyl(gx, gy, Z_BACK_IN - 0.5, Z_BACK_IN + 7, 2.2))
    # USB-C slot in the top wall for the ESP32 (both ports)
    ux0, ux1, uz0, uz1 = USB_SLOT
    back = back.cut(box(ux0, ux1, TOP - WALL - 1, TOP + 2, uz0, uz1).edges("|Y").fillet(2.5))
    # ---- power bank pocket: floor + top stop wall; the bank slides up from the bottom opening
    gi = WG - WALL
    back = back.union(box(-gi, gi, BOT + WALL - 0.5, BANK_Y1 + 1.0, Z_BACK_IN - 0.5, BANK_Z0 - 0.2))     # floor
    back = back.union(box(-(W - WALL), W - WALL, BANK_Y1 + 0.2, BANK_Y1 + 1.8, Z_BACK_IN - 0.5, BANK_Z1 + 0.3))  # stop
    zc = (BANK_Z0 + BANK_Z1) / 2
    # bottom opening, open up to the split line so nothing has to bridge
    back = back.cut(box(BANK_X0 - 0.6, BANK_X1 + 0.6, BOT - 2, BOT + WALL + 1, BANK_Z0 - 0.2, Z_SPLIT + 1))
    # finger notch to pull the bank out
    back = back.cut(cyl(0, BOT, Z_BACK - 1, Z_SPLIT + 1, 22.0))
    # hole for the bank's USB-C plug in the right wall
    yc = (BANK_Y0 + BANK_Y1) / 2
    back = back.cut(box(gi - 1, WG + 2, yc - 7.5, yc + 7.5, zc - 4.75, zc + 4.75).edges("|X").fillet(3.0))
    # ---- kickstand recess + hinge pin hole
    back = back.cut(box(-KS_W / 2, KS_W / 2, BOT - 2, KS_Y_TOP, Z_BACK - 1, Z_BACK + KS_DEPTH))
    back = back.cut(cyl_x(PIVOT_Y, PIVOT_Z, -W - 2, KS_W / 2 + 2.0, PIN_D))   # enters from the left side
    for sx in (-1, 1):   # detents that hold the leg closed
        back = back.union(box(sx * KS_W / 2 - (0.4 if sx > 0 else 0), sx * KS_W / 2 + (0 if sx > 0 else 0.4),
                              -101, -97, Z_BACK + 0.3, Z_BACK + 1.0))
    # ---- cable clips on the right side for the power cable (outside)
    for cy_ in (32.0, 0.0, -32.0):
        prof = cq.Workplane("XZ").polyline([(W - 0.6, -26.0), (W + 5.4, -20.0), (W + 5.4, -10.0), (W - 0.6, -10.0)]).close().extrude(-8)
        clip = prof.translate((0, cy_ - 4, 0))
        clip = clip.cut(cq.Workplane("XZ").circle(2.2).extrude(-10).translate((W + 2.6, cy_ - 5, zc)))
        clip = clip.cut(box(W + 1.1, W + 4.1, cy_ - 5, cy_ + 5, zc, -9))
        back = back.union(clip)
    return back


def make_plunger():
    top = Z_FRONT + CAP_PROUD - DECK["depth"]   # measured from the deck floor
    cap = cq.Workplane("XY").circle(3.5).extrude(top - 9.8).translate((0, 0, 9.8)).faces(">Z").chamfer(0.5)
    flange = cyl(0, 0, 8.6, 9.8, 9.6)
    tip = cyl(0, 0, BTN_TIP_Z + 0.7, 8.6, 3.0)     # 0.7 mm above the switch at rest
    return cap.union(flange).union(tip)


def make_leg():
    y_top = PIVOT_Y + LEG_HEEL
    y_bot = PIVOT_Y - LEG_LEN
    leg = box(-LEG_W / 2, LEG_W / 2, y_bot, y_top, Z_BACK + 0.2, Z_BACK + 0.2 + LEG_T)
    leg = leg.edges("|Z and <Y").fillet(5.0)
    leg = leg.cut(cyl_x(PIVOT_Y, PIVOT_Z, -LEG_W, LEG_W, PIN_D))
    # finger grip lines near the tip
    for k in range(3):
        leg = leg.cut(box(-12, 12, y_bot + 4 + k * 2.2, y_bot + 4.8 + k * 2.2, Z_BACK + 0.2 - 1, Z_BACK + 0.6))
    return leg


def make_test_frame(front):
    keep = box(-80, 80, -44, 60, Z_FRONT_IN - 3.0, 40)
    for hx, hy in HOLES:
        keep = keep.union(cyl(hx, hy, -3, 30, 7.5))
    for bx in BTN_X:
        keep = keep.union(cyl(bx, BTN_Y, 9, 30, 11.4))
    return front.intersect(keep)


def build():
    shell = make_shell()
    f, b = split(shell)
    front = make_front(f)
    back = make_back(b)
    return dict(front=front, back=back, plunger=make_plunger(), leg=make_leg(), test=make_test_frame(front))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    parts = build()
    for name, p in parts.items():
        cq.exporters.export(p, os.path.join(OUT, f"pulse_{name}.step"))
        print(name, "volume %.1f cm3" % (p.val().Volume() / 1000), "valid", p.val().isValid())

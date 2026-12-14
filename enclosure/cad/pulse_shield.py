# PULSE case v7 "Shield + Sentry stand" - printable parts.
#
# Shield frame (mm): X across, Z up (Z=0 = underside of the body), -Y = operator side (screen), +Y = room side (radar).
# Stand frame: table at Z=0, the Shield pivots about the X axis at (0, 0, ZP).
#
# Every screw joint is designed for SHORT M3 screws (4, 6 or 8 mm) threading straight into printed plastic:
#   pilot holes 2.5 mm, at least 10 mm deep (longer screws up to ~12 mm also fit), clearance holes 3.4 mm,
#   counterbores 6.6 mm wide (fits socket, button and pan heads). Clamp thickness under every head <= 3 mm,
#   so an M3x8 always bites >= 5 mm; joints marked "x6" also work with M3x6.
import math
import cadquery as cq
from pulse_case import box, cyl

# ------------------------------------------------------------------ fasteners
PILOT, CLEAR, CBORE = 2.5, 3.4, 6.6
FONT = "/usr/share/fonts/opentype/inter/InterDisplay-Bold.otf"

# ------------------------------------------------------------------ body (octagon in the XZ plane)
W, H, C = 150.0, 100.5, 10.0          # outside width, height, corner chamfer
WALL = 2.5
YB = -36.0                            # operator face (outside)
Y_OP_IN = YB + WALL                   # -33.5
Y_RIM = 31.5                          # open rim of the tub = inside face of the radar plate
PLATE_T = 3.7                         # radar plate: half a wavelength of 24 GHz in PLA
RING_T = 2.0
Y_FACE = Y_RIM + PLATE_T              # 35.2: outside of the radar plate
Y_RING = Y_FACE + RING_T              # 37.2

# ------------------------------------------------------------------ electronics (from the KiCad board and the checked v3 model)
ZC = 54.5                             # board centre height
YBT = -14.5                           # plane of the board's top (display) side; display glass 18 mm above it -> 1 mm below the operator wall
BOARD = (120.0, 80.0, 1.6)
HOLES = [(-56, 36), (56, 36), (-56, -36), (56, -36)]           # M3 (3.2 mm) mounting holes, board coordinates
BTN_X = [-18.75, -7.25, 4.25, 15.75]; BTN_Y = -30.75; BTN_TIP_Z = 5.0
LABELS = ["FAR", "NEAR", "PAGE", "ACTION"]
SCREEN_WIN = (-27.0, 36.0, -10.0, 35.5)                         # display active area window, board coordinates
USB = (21.0, 54.0, -23.5, -14.0)                                # ESP32 USB-C ports on the board's top edge: x range, board-z range
BANK = (98.0, 65.0, 11.0)                                       # power bank envelope (97 x 64 x 10.5 + clearance)
BANK_Z0 = WALL + 0.5                                            # bank lies on the floor of the body, under the board
LD50 = (44.5, 15.5)                                             # LD2450 board; antennas face the radar plate
LD50_GAP = 6.25                                                 # antenna face to plate inside face
LD50_C = (0.0, 36.0)                                            # LD2450 centre (x, z) - below the LD2412, clear of its view


def bw(x, y, z):
    """board coordinates -> Shield coordinates (board x, board y = up, board z = towards the screen)."""
    return (x, YBT - z, ZC + y)


def bbox_board(x0, x1, y0, y1, z0, z1):
    """a box given in board coordinates, as a Shield-frame solid"""
    return box(x0, x1, YBT - z1, YBT - z0, ZC + y0, ZC + y1)


# ------------------------------------------------------------------ octagon helpers
def oct_pts(d=0.0, w=W, h=H, c=C):
    a, b0, b1 = w / 2 - d, d, h - d
    cc = c - d * (2 - math.sqrt(2))
    return [(-a + cc, b0), (a - cc, b0), (a, b0 + cc), (a, b1 - cc), (a - cc, b1), (-a + cc, b1), (-a, b1 - cc), (-a, b0 + cc)]


def octa(d, y0, y1):
    """octagon prism (offset d inwards) between y0 and y1"""
    return cq.Workplane("XZ").polyline(oct_pts(d)).close().extrude(-(y1 - y0)).translate((0, y0, 0))


def corner_mid(d, sx, top):
    """middle of a chamfer face of the octagon offset d"""
    p = oct_pts(d)
    if top:
        a, b = (p[3], p[4]) if sx > 0 else (p[5], p[6])
    else:
        a, b = (p[1], p[2]) if sx > 0 else (p[7], p[0])
    return ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)


def cyl_y(x, z, y0, y1, d):
    return cq.Workplane("XZ").circle(d / 2).extrude(-(y1 - y0)).translate((x, y0, z))


def cyl_x(y, z, x0, x1, d):
    return cq.Workplane("YZ").circle(d / 2).extrude(x1 - x0).translate((x0, y, z))


def text_y(word, size, x, z, y_face, depth, read_from):
    """engraving cutter for a face whose normal is -Y (read_from=-1) or +Y (read_from=+1)"""
    t = cq.Workplane("XY").text(word, size, depth + 2, fontPath=FONT, halign="center", valign="center")
    t = t.translate((0, 0, -depth)).rotate((0, 0, 0), (1, 0, 0), 90)        # now occupies y in [-2, depth], reads from -Y
    if read_from > 0:
        t = t.mirror("YZ").mirror("XZ")                                     # reads from +Y, occupies y in [-depth, 2]
    return t.translate((x, y_face, z))


def text_z(word, size, x, y, z_face, depth):
    """engraving cutter for the top face (normal +Z), reading with its top towards +Y"""
    return (cq.Workplane("XY").workplane(offset=z_face - depth).text(word, size, depth + 2, fontPath=FONT, halign="center", valign="center")
            .translate((x, y, 0)))


# ------------------------------------------------------------------ positions shared by several parts
RIM_BOSS_D = 10.0
RIM_BOSSES = [corner_mid(6.5, s, t) for s in (-1, 1) for t in (False, True)] + [(-30.0, H - 6.5), (30.0, H - 6.5), (-68.5, 50.0), (68.5, 50.0)]
_r2 = 1 / math.sqrt(2)
RIM_BOSS_OUT = [(s * _r2, (1 if t else -1) * _r2) for s in (-1, 1) for t in (False, True)] + [(0, 1), (0, 1), (-1, 0), (1, 0)]   # towards the wall
HOOD = (-52.0, 61.0, 38.0, 96.0)                                # hood flange outline on the operator face (x0, x1, z0, z1)
HOOD_SCREWS = [(-48.0, 50.0), (-48.0, 70.0), (57.0, 50.0), (57.0, 72.0)]
HANDLE_Y = (-13.4, 14.6)                                        # handle thickness (centred on the body depth)
PIV_Y = sum(HANDLE_Y) / 2
ARM_Z = [(15.0, 26.0), (79.5, 90.5)]                            # handle arms meet the straight part of the side walls
PIV_Z = (ARM_Z[0][1] + ARM_Z[1][0]) / 2                         # 50.75: pivot in the middle of the grip
BAR_X = (92.0, 105.0)                                           # handle grip bar (outer), |x|
SLEEVE_T = 1.6
STUB_D, STUB_L = 12.0, 11.8                                     # pivot stub on the grip bar
ARM_SCREWS = [(-6.0 + PIV_Y), (7.0 + PIV_Y)]                    # y of the two screws in each handle arm


# ================================================================== SHIELD PARTS
def make_tub():
    """Main body: operator face + walls, open on the radar side. Printed operator face down, no supports."""
    tub = octa(0, YB, Y_RIM).faces("<Y").edges().chamfer(2.0)
    tub = tub.cut(octa(WALL, Y_OP_IN, Y_RIM + 1))
    inner = octa(WALL, Y_OP_IN - 0.01, Y_RIM)                 # features are trimmed to the inside of the walls
    feats = None

    def add(s):
        nonlocal feats
        feats = s if feats is None else feats.union(s)
    # PCB standoffs: from the operator wall to the board's display side (board screwed on from the back, M3x6/x8)
    for hx, hy in HOLES:
        x, _, z = bw(hx, hy, 0)
        add(cyl_y(x, z, Y_OP_IN - 0.5, YBT, 7.0))
    # button guide tubes
    for bx in BTN_X:
        x, _, z = bw(bx, BTN_Y, 0)
        add(cyl_y(x, z, Y_OP_IN - 0.5, YBT - 8.4, 10.4))
    # bosses for the radar ring screws, at the rim, with a 45-degree underside (prints without support)
    for (bx, bz), (ox, oz) in zip(RIM_BOSSES, RIM_BOSS_OUT):
        add(cyl_y(bx, bz, Y_RIM - 12, Y_RIM, RIM_BOSS_D))
        # 45-degree cone under the boss whose tip lands on the wall (prints without support)
        add(cq.Workplane("XZ").circle(RIM_BOSS_D / 2).workplane(offset=9.5).center(ox * 4.6, oz * 4.6).circle(1.0).loft()
            .translate((bx, Y_RIM - 12, bz)))
    # (handle arms and the hood are screwed from inside straight through the 2.5 mm wall: no pads needed)
    tub = tub.union(feats.intersect(octa(0, YB, Y_RIM)))
    # holes -------------------------------------------------------------------------------------------
    for hx, hy in HOLES:
        x, _, z = bw(hx, hy, 0)
        tub = tub.cut(cyl_y(x, z, YBT - 10, YBT + 1, PILOT))
    for bx in BTN_X:
        x, _, z = bw(bx, BTN_Y, 0)
        tub = tub.cut(cyl_y(x, z, YB - 1, YBT, 7.4))
    for bx, bz in RIM_BOSSES:
        tub = tub.cut(cyl_y(bx, bz, Y_RIM - 10.5, Y_RIM + 1, PILOT))
    for hx, hz in HOOD_SCREWS:
        tub = tub.cut(cyl_y(hx, hz, YB - 1, Y_OP_IN + 1, CLEAR))
    for s in (-1, 1):                                          # handle arm screws: clearance through the wall + pad, heads inside
        for z0, z1 in ARM_Z:
            for y in ARM_SCREWS:
                tub = tub.cut(cyl_x(y, (z0 + z1) / 2, *sorted((s * (W / 2 - WALL - 1.0), s * (W / 2 + 1))), CLEAR))
    # screen window with a 40-degree chamfer on the outside
    sx0, sx1, sz0, sz1 = SCREEN_WIN
    tub = tub.cut(box(sx0, sx1, YB - 1, Y_OP_IN + 1, ZC + sz0, ZC + sz1).edges("|Y").fillet(2.0))
    cham = (cq.Workplane("XZ").workplane(offset=-(YB + 1.0)).sketch().rect(sx1 - sx0, sz1 - sz0).vertices().fillet(2.0).finalize()
            .extrude(-2.2, taper=-40).translate(((sx0 + sx1) / 2, 0, ZC + (sz0 + sz1) / 2)))
    tub = tub.cut(cham)
    # ESP32 USB-C slot in the top wall (plug the power-bank cable in from outside, as in v3)
    ux0, ux1, uz0, uz1 = USB
    tub = tub.cut(box(ux0 - 1.5, ux1 + 1.5, YBT - uz1 - 1.0, YBT - uz0 + 1.0, H - WALL - 1, H + 1).edges("|Z").fillet(2.5))
    # power-bank port opening, lower right corner (the bank's port end goes to the right)
    tub = tub.cut(box(W / 2 - 30, W / 2 + 5, -8.0, 7.0, BANK_Z0 + 1.0, BANK_Z0 + BANK[2] - 1.0).edges("|X").fillet(2.0))
    # engraving: button labels and the name on the operator face, PULSE on top
    for bx, w in zip(BTN_X, LABELS):
        x, _, z = bw(bx, BTN_Y, 0)
        tub = tub.cut(text_y(w, 2.8, x + (0.8 if w == "ACTION" else 0), z - 9.8, YB, 0.6, -1))
    tub = tub.cut(text_y("BY LUCA TUREA", 3.0, 45.0, 16.0, YB, 0.5, -1))
    tub = tub.cut(text_z("PULSE", 9.0, -38.0, -2.0, H, 0.7))
    return tub


def make_plate():
    """Radar plate (WHITE): uniform 3.7 mm. Printed outside face down; the LD2450 clip-in cradle grows up from it."""
    p = octa(1.0, Y_RIM, Y_FACE).edges("|Y").fillet(1.0)
    for (bx, bz), (ox, oz) in zip(RIM_BOSSES, RIM_BOSS_OUT):
        # clearance for the ring lug, opened into a notch towards the edge (no thin sliver at the edge)
        p = p.cut(cyl_y(bx, bz, Y_RIM - 1, Y_FACE + 1, 11.0))
        ang = math.degrees(math.atan2(oz, ox))
        notch = box(0, 12, Y_RIM - 1, Y_FACE + 1, -5.5, 5.5).rotate((0, 0, 0), (0, 1, 0), -ang).translate((bx, 0, bz))
        p = p.cut(notch)
    # cradle (as in the v3 case): two rails along the long edges with a clip in the middle, and small pads under the
    # four corners that set the antenna gap. Both ends stay open above the board: the cable plug sits on one end and
    # its cable leaves straight out past the end; the pin header stands up at the other end.
    L, Wd = LD50
    cx, cz = LD50_C
    y_ant = Y_RIM - LD50_GAP                   # antenna face of the module
    t_pcb = 1.2
    y_top = y_ant - t_pcb - 1.3                # rails reach 1.3 mm past the board's back face
    for sz in (-1, 1):
        ez = cz + sz * (Wd / 2 + 0.2)          # board edge + 0.2 mm clearance
        p = p.union(box(cx - L / 2 + 6, cx + L / 2 - 6, y_top, Y_RIM, *sorted((ez, ez + sz * 1.6))))
        # clip lip over the board's back edge, middle 8 mm of the rail, with a lead-in slope
        lip = (cq.Workplane("YZ").polyline([(y_ant - t_pcb - 0.15, 0), (y_top, 0), (y_top, -0.7), (y_ant - t_pcb - 0.15, -0.5)]).close()
               .extrude(8.0).translate((cx - 4.0, 0, 0)))
        if sz < 0:
            lip = lip.mirror("XY")
        p = p.union(lip.translate((0, 0, ez)))
        for sx in (-1, 1):                     # corner pads under the board (antenna side)
            ex = cx + sx * L / 2
            p = p.union(box(*sorted((ex, ex - sx * 3.0)), y_ant, Y_RIM, *sorted((cz + sz * Wd / 2, cz + sz * (Wd / 2 - 3.0)))))
    # key: "TOP" arrow on the inside, so the plate goes on the right way round
    p = p.union(box(-6, 6, Y_RIM - 1.0, Y_RIM + 0.01, H - 14, H - 8))
    return p


def make_ring():
    """Radar ring (BLUE): clamps the plate; 8 lugs reach through the plate to the bosses. Printed face down."""
    r = octa(0, Y_FACE, Y_RING).faces(">Y").edges().chamfer(0.8)
    r = r.cut(octa(9.0, Y_FACE - 1, Y_RING + 1))
    for bx, bz in RIM_BOSSES:
        r = r.union(cyl_y(bx, bz, Y_FACE, Y_RING, 14.0).faces(">Y").edges().chamfer(0.8))      # bolt lobes
        r = r.union(cyl_y(bx, bz, Y_RIM + 0.05, Y_FACE + 0.01, 10.0))                            # lug through the plate
        r = r.cut(cyl_y(bx, bz, Y_RIM - 1, Y_RING + 1, CLEAR))
        r = r.cut(cyl_y(bx, bz, Y_RIM + 2.0, Y_RING + 1, CBORE))                                 # 2 mm under the head
    r = r.intersect(octa(0, Y_RIM, Y_RING + 1))
    r = r.cut(text_y("PULSE  24 GHz", 3.2, 0, 4.6, Y_RING, 0.5, +1))
    return r


def make_hood():
    """Sun hood (BLACK) around the screen; screwed from inside the body (M3x6 or x8 into 6 mm). Printed flange down."""
    x0, x1, z0, z1 = HOOD
    sx0, sx1, sz0, sz1 = SCREEN_WIN
    wx0, wx1, wz0, wz1 = sx0 - 3.0, sx1 + 3.0, ZC + sz0 - 3.0, ZC + sz1 + 3.0
    flange = box(x0, x1, YB - 6.0, YB, z0, z1).edges("|Y").fillet(5.0)
    flange = flange.cut(box(wx0, wx1, YB - 7, YB + 1, wz0, wz1).edges("|Y").fillet(3.0))
    # top and side walls that shade the screen; depth tapers from 16 at the top to 6 at the bottom
    prof = [(YB - 6.0, z0), (YB - 6.0, z1), (YB - 20.0, z1), (YB - 20.0, z1 - 4.0), (YB - 8.0, z0)]
    side = cq.Workplane("YZ").polyline(prof).close().extrude(3.0)
    hood = flange.union(side.translate((wx0 - 3.0, 0, 0))).union(side.translate((wx1, 0, 0)))
    hood = hood.union(box(wx0 - 3.0, wx1 + 3.0, YB - 20.0, YB - 6.0, wz1, z1).intersect(
        cq.Workplane("YZ").polyline(prof).close().extrude(200).translate((-100, 0, 0))))
    for hx, hz in HOOD_SCREWS:
        hood = hood.cut(cyl_y(hx, hz, YB - 5.5, YB + 0.5, PILOT))
    return hood


def make_handle(s):
    """D-grip (BLACK), s = -1 left / +1 right. Two arms screw to the body from inside; the grip bar carries the
    pivot stub for the stand. Printed lying flat; tree support under the stub only."""
    y0, y1 = HANDLE_Y
    bx0, bx1 = BAR_X
    xa, xb = W / 2, bx1
    lo, hi = (xa, xb) if s > 0 else (-xb, -xa)
    bar = box(*(sorted((s * bx0, s * bx1))), y0, y1, 0.0, H - 4.0).edges("|Y and >Z").fillet(6.0).faces("<Z").edges().chamfer(0.8)
    h = bar
    for z0, z1 in ARM_Z:
        h = h.union(box(*(sorted((s * xa, s * (bx0 + 1)))), y0, y1, z0, z1))
    # pivot stub
    stub = cyl_x(PIV_Y, PIV_Z, *(sorted((s * bx1, s * (bx1 + STUB_L)))), STUB_D).faces("<X" if s < 0 else ">X").edges().chamfer(0.8)
    h = h.union(stub)
    h = h.cut(cyl_x(PIV_Y, PIV_Z, *(sorted((s * (bx1 + STUB_L - 10.5), s * (bx1 + STUB_L + 1)))), PILOT))
    # pilots for the arm screws (from inside the body)
    for z0, z1 in ARM_Z:
        for y in ARM_SCREWS:
            h = h.cut(cyl_x(y, (z0 + z1) / 2, *(sorted((s * (W / 2 - 1), s * (W / 2 + 12)))), PILOT))
    return h


def make_sleeve(s):
    """Grip sleeve (BLUE): C-shaped, clips over the grip bar between the arms; a hole lets the pivot stub through."""
    y0, y1 = HANDLE_Y
    bx0, bx1 = BAR_X
    z0, z1 = ARM_Z[0][1] + 1.0, ARM_Z[1][0] - 1.0
    o = box(*(sorted((s * (bx0 + 2.0), s * (bx1 + SLEEVE_T)))), y0 - SLEEVE_T, y1 + SLEEVE_T, z0, z1).edges("|Z").fillet(2.0)
    o = o.cut(box(*(sorted((s * (bx0 - 1), s * bx1))), y0 - 0.1, y1 + 0.1, z0 - 1, z1 + 1))     # 0.1 clearance (a drop of glue if loose)
    o = o.cut(cyl_x(PIV_Y, PIV_Z, *(sorted((s * (bx1 - 1), s * (bx1 + 5)))), STUB_D + 1.0))
    for k in range(5):                                       # grip grooves on the outside
        zz = z0 + 6 + k * (z1 - z0 - 12) / 4
        if abs(zz - PIV_Z) < 9:
            continue
        o = o.cut(box(*(sorted((s * (bx1 + SLEEVE_T - 0.5), s * (bx1 + 5)))), y0 - 5, y1 + 5, zz - 0.8, zz + 0.8))
    return o


def make_plunger():
    """Button plunger (BLUE), same retention as v3: flange inside the tube, round cap through the operator wall."""
    y_tip = YBT - (BTN_TIP_Z + 0.7)
    shaft = cyl_y(0, 0, YB - 2.5, YBT - 8.2, 7.0)
    shaft = shaft.faces("<Y").edges().chamfer(0.6)
    flange = cyl_y(0, 0, YBT - 8.2, YBT - 7.0, 9.6)
    tip = cyl_y(0, 0, YBT - 7.0, y_tip, 3.0)
    return shaft.union(flange).union(tip)


def make_knob():
    """Tilt knob (BLUE): clamps the stand's arm against the grip; one M3x8 into the pivot stub."""
    k = cq.Workplane("YZ").polygon(8, 30).extrude(9.0).edges("|X").fillet(3.0).faces(">X").edges().chamfer(1.0)
    k = k.cut(cyl_x(0, 0, -1, 10, CLEAR)).cut(cyl_x(0, 0, 2.5, 10, CBORE))     # 2.5 mm under the screw head
    return k


# ================================================================== STAND PARTS
ARM_T = 10.0
ARM_X0 = BAR_X[1] + SLEEVE_T + 0.4             # inner face of each stand arm
ARM_X1 = ARM_X0 + ARM_T
YOKE_Y = (PIV_Y - 14.0, PIV_Y + 14.0)
DROP = 80.0                                    # pivot to underside of the cross bar
HUB_D, HUB_H, BORE_D, BORE_H = 110.0, 26.0, 40.8, 14.0
PUCK_D, PUCK_H = 40.0, 20.0
ZP = (HUB_H - BORE_H) + PUCK_H + DROP          # pivot height above the table (109)


def make_yoke():
    """Stand bracket (BLACK) in stand coordinates (pivot at y=PIV_Y, z=ZP). Printed lying flat."""
    y0, y1 = YOKE_Y
    zb = ZP - DROP
    cross = box(-ARM_X1, ARM_X1, y0, y1, zb, zb + 12.0)
    yk = cross
    for s in (-1, 1):
        arm = box(*(sorted((s * ARM_X0, s * ARM_X1))), y0, y1, zb, ZP + 18.0)
        yk = yk.union(arm)
        # open-top notch for the pivot stub (lift the Shield straight out after removing the knobs)
        yk = yk.cut(box(*(sorted((s * (ARM_X0 - 1), s * (ARM_X1 + 1)))), PIV_Y - (STUB_D + 0.4) / 2, PIV_Y + (STUB_D + 0.4) / 2, ZP, ZP + 30))
        yk = yk.cut(cyl_x(PIV_Y, ZP, *(sorted((s * (ARM_X0 - 1), s * (ARM_X1 + 1)))), STUB_D + 0.4))
    # screws down into the turning puck (counterbored: 3 mm under the head)
    for x in (-10.0, 10.0):
        yk = yk.cut(cyl(x, PIV_Y, zb - 1, zb + 13, CLEAR)).cut(cyl(x, PIV_Y, zb + 3.0, zb + 13, CBORE))
    return yk


def make_puck():
    """Turning puck (BLUE): screwed under the bracket, turns in the hub's socket (pan)."""
    p = cyl(0, PIV_Y, HUB_H - BORE_H, HUB_H - BORE_H + PUCK_H, PUCK_D).faces("<Z").chamfer(1.0)
    for x in (-10.0, 10.0):
        p = p.cut(cyl(x, PIV_Y, HUB_H - BORE_H + PUCK_H - 11, HUB_H - BORE_H + PUCK_H + 1, PILOT))
    return p


LEG_W, LEG_T, LEG_R0, LEG_R1 = 18.0, 8.0, 20.0, 138.0


def make_hub():
    """Base hub (BLACK): socket for the puck, three pockets underneath for the legs."""
    hb = cyl(0, PIV_Y, 0, HUB_H, HUB_D).faces(">Z").edges().chamfer(4.0).faces("<Z").edges().chamfer(1.0)
    hb = hb.cut(cyl(0, PIV_Y, HUB_H - BORE_H, HUB_H + 1, BORE_D)).cut(
        cq.Workplane("XY").circle(BORE_D / 2 + 1.5).workplane(offset=1.5).circle(BORE_D / 2).loft().translate((0, PIV_Y, HUB_H - 1.5)))
    for k in range(3):
        a = 90 + k * 120
        pocket = box(LEG_R0 - 0.2, HUB_D, -LEG_W / 2 - 0.2, LEG_W / 2 + 0.2, -1, LEG_T + 0.2).rotate((0, 0, 0), (0, 0, 1), a).translate((0, PIV_Y, 0))
        hb = hb.cut(pocket)
        for r in (30.0, 44.0):
            x, y = r * math.cos(math.radians(a)), r * math.sin(math.radians(a))
            hb = hb.cut(cyl(x, PIV_Y + y, LEG_T, LEG_T + 11, PILOT))
    return hb


def make_leg(k=0):
    """Leg (WHITE): slides into a hub pocket, two screws from underneath (3 mm under the head)."""
    lg = box(LEG_R0, LEG_R1, -LEG_W / 2, LEG_W / 2, 0, LEG_T).edges("|Z").fillet(3.0)
    lg = lg.union(box(LEG_R1 - 16, LEG_R1, -LEG_W / 2 - 3, LEG_W / 2 + 3, 0, 5).edges("|Z").fillet(5.0))
    for r in (30.0, 44.0):
        lg = lg.cut(cyl(r, 0, -1, LEG_T + 1, CLEAR)).cut(cyl(r, 0, -1, LEG_T - 3.0, CBORE))
    a = 90 + k * 120
    return lg.rotate((0, 0, 0), (0, 0, 1), a).translate((0, PIV_Y, 0))


# ================================================================== assembly helpers
def shield_parts():
    return dict(tub=make_tub(), plate=make_plate(), ring=make_ring(), hood=make_hood(),
                handle_L=make_handle(-1), handle_R=make_handle(1), sleeve_L=make_sleeve(-1), sleeve_R=make_sleeve(1),
                plungers=[make_plunger().translate((bw(bx, BTN_Y, 0)[0], 0, bw(bx, BTN_Y, 0)[2])) for bx in BTN_X],
                knob_L=make_knob().translate((ARM_X1, PIV_Y, PIV_Z)).mirror("YZ"),
                knob_R=make_knob().translate((ARM_X1, PIV_Y, PIV_Z)))


def to_stand(shape, tilt=0.0):
    """Shield frame -> stand frame (pivot at the stand's pivot, tilted by `tilt` degrees, radar face up for +)"""
    return shape.translate((0, -PIV_Y, -PIV_Z)).rotate((0, 0, 0), (1, 0, 0), tilt).translate((0, PIV_Y, ZP))


def stand_parts():
    return dict(yoke=make_yoke(), puck=make_puck(), hub=make_hub(), legs=[make_leg(k) for k in range(3)])

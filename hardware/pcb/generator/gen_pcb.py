#!/usr/bin/env python3
"""Build the PULSE carrier PCB (placement, outline, zones, silkscreen) with KiCad's pcbnew API.

Usage (KiCad 9 python): python3 gen_pcb.py <repo_root> <netlist.net from kicad-cli sch export netlist>
Routing is done afterwards by route.sh (Freerouting via Specctra DSN/SES).
"""
import os
import sys
import uuid as _uuid

import pcbnew
import design as D

ROOT = os.path.abspath(sys.argv[1])
PRJ = os.path.join(ROOT, "hardware", "pcb", "kicad", D.PROJECT)
PCB = os.path.join(PRJ, D.PROJECT + ".kicad_pcb")
FPDIRS = {"PULSE": os.path.join(ROOT, "hardware", "pcb", "libraries", "PULSE.pretty")}
SYS_FP = "/usr/share/kicad/footprints"
OX, OY = 100.0, 100.0          # board origin on the KiCad canvas (mm)
_ns = _uuid.UUID("7b1f0c2e-5a1d-4c8e-9b77-50a5e0000001")


def mm(x):
    return pcbnew.FromMM(x)


def P(x, y):
    return pcbnew.VECTOR2I(mm(OX + x), mm(OY + y))


def sym_uuid(ref):
    return str(_uuid.uuid5(_ns, "/".join(["sym", ref])))


# start from an empty board file so the .kicad_pro (net classes, rules) is picked up
with open(PCB, "w") as f:
    f.write('(kicad_pcb (version 20241229) (generator "pcbnew") (generator_version "9.0")\n'
            ' (general (thickness 1.6) (legacy_teardrops no))\n (paper "A4")\n'
            ' (layers (0 "F.Cu" signal) (2 "B.Cu" signal) (9 "F.Adhes" user "F.Adhesive")'
            ' (11 "B.Adhes" user "B.Adhesive") (13 "F.Paste" user) (15 "B.Paste" user)'
            ' (5 "F.SilkS" user "F.Silkscreen") (7 "B.SilkS" user "B.Silkscreen") (1 "F.Mask" user)'
            ' (3 "B.Mask" user) (17 "Dwgs.User" user "User.Drawings") (19 "Cmts.User" user "User.Comments")'
            ' (25 "Edge.Cuts" user) (27 "Margin" user) (31 "F.CrtYd" user "F.Courtyard")'
            ' (29 "B.CrtYd" user "B.Courtyard") (35 "F.Fab" user) (33 "B.Fab" user))\n'
            ' (setup (stackup (layer "F.SilkS" (type "Top Silk Screen") (color "White"))'
            ' (layer "F.Paste" (type "Top Solder Paste"))'
            ' (layer "F.Mask" (type "Top Solder Mask") (color "Black") (thickness 0.01))'
            ' (layer "F.Cu" (type "copper") (thickness 0.035))'
            ' (layer "dielectric 1" (type "core") (thickness 1.51) (material "FR4") (epsilon_r 4.5)'
            ' (loss_tangent 0.02))'
            ' (layer "B.Cu" (type "copper") (thickness 0.035))'
            ' (layer "B.Mask" (type "Bottom Solder Mask") (color "Black") (thickness 0.01))'
            ' (layer "B.Paste" (type "Bottom Solder Paste"))'
            ' (layer "B.SilkS" (type "Bottom Silk Screen") (color "White"))'
            ' (copper_finish "HAL lead-free") (dielectric_constraints no))'
            ' (pad_to_mask_clearance 0.1) (allow_soldermask_bridges_in_footprints no)'
            ' (pcbplotparams (layerselection 0x00010fc_ffffffff) (outputdirectory "")))\n'
            ' (net 0 "")\n)\n')
board = pcbnew.LoadBoard(PCB)

# ---------------------------------------------------------------- stackup / title
tb = board.GetTitleBlock()
tb.SetTitle("PULSE carrier PCB")
tb.SetRevision(D.REVISION)
tb.SetCompany("UCL CASA0016 - PULSE project")
tb.SetComment(0, "PRELIMINARY - NOT APPROVED FOR FABRICATION")
tb.SetComment(1, "2L FR-4 1.6 mm 1 oz, black mask, white legend, LF-HASL or ENIG (UK quick-turn fab TBC)")
board.SetCopperLayerCount(2)
ds = board.GetDesignSettings()
ds.SetBoardThickness(mm(1.6))
# physical stackup (FR-4 1.6 mm, 1 oz Cu, black mask, white legend, LF HASL) is in the file template above

# ---------------------------------------------------------------- nets (from the schematic netlist)
from sexpr import loads, find, first  # noqa: E402
NETLIST = sys.argv[2]
nl = loads(open(NETLIST).read())
pinnet = {}
for net in find(first(nl, "nets"), "net"):
    name = str(first(net, "name")[1])
    for node in find(net, "node"):
        pinnet[(str(first(node, "ref")[1]), str(first(node, "pin")[1]))] = name
nets = {}
for name in sorted(set(pinnet.values())):
    ni = pcbnew.NETINFO_ITEM(board, name)
    board.Add(ni)
    nets[name] = ni

# ---------------------------------------------------------------- footprints
fps = {}
for p in D.P:
    lib, name = p["fp"].split(":")
    path = FPDIRS.get(lib, os.path.join(SYS_FP, lib + ".pretty"))
    fp = pcbnew.FootprintLoad(path, name)
    if fp is None:
        raise SystemExit("footprint not found: " + p["fp"])
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    fp.SetReference(p["ref"])
    fp.SetValue(p["value"])
    fp.SetPath(pcbnew.KIID_PATH("/" + sym_uuid(p["ref"])))
    fp.SetSheetname("Root") if hasattr(fp, "SetSheetname") else None
    fp.SetSheetfile(D.PROJECT + ".kicad_sch") if hasattr(fp, "SetSheetfile") else None
    board.Add(fp)
    x, y, rot, side = p["pcb"]
    fp.SetPosition(P(x, y))
    fp.SetOrientationDegrees(rot)
    if side == "B":      # back-side part: mirror about its anchor (KiCad flips the courtyard/silk layers too)
        fp.Flip(fp.GetPosition(), pcbnew.FLIP_DIRECTION_LEFT_RIGHT)
    # silkscreen strokes >= 0.16 mm (JLCPCB: >= 0.153 mm)
    for g_ in fp.GraphicalItems():
        if g_.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS) and g_.Type() == pcbnew.PCB_SHAPE_T:
            if g_.GetWidth() < mm(0.16):
                g_.SetWidth(mm(0.16))
    for pad in fp.Pads():
        net = pinnet.get((p["ref"], pad.GetNumber()))
        if net:
            pad.SetNet(nets[net])
    # keep reference text readable, small and clear of neighbouring parts
    ref = fp.Reference()
    ref.SetTextSize(pcbnew.VECTOR2I(mm(1.0), mm(1.0)))
    ref.SetTextThickness(mm(0.18))
    ref.SetTextAngleDegrees(0)
    fp.Value().SetVisible(False)
    xs = [pcbnew.ToMM(pd.GetPosition().x) - OX for pd in fp.Pads()]
    ys = [pcbnew.ToMM(pd.GetPosition().y) - OY for pd in fp.Pads()]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    r = p["ref"]
    fpn = p["fp"]
    if r in getattr(D, "REF_POS", {}):
        ref.SetPosition(P(*D.REF_POS[r]))
    elif r.startswith(("TP", "H", "J", "U")):
        ref.SetVisible(False)        # these carry a combined "REF function" silkscreen label instead
    elif "R_Axial" in fpn or "C_Disc" in fpn or "D_DO-41" in fpn:
        ref.SetPosition(P(cx, cy))
        if rot in (90, 270):     # vertical part: run the reference along the body so it stays inside
            ref.SetTextAngleDegrees(90)
    elif "CP_Radial" in fpn:
        ref.SetPosition(P(cx, min(ys) - 4.1))
    elif "SW_PUSH" in fpn:
        ref.SetPosition(P(cx, cy))
    elif "SW_Slide" in fpn:
        ref.SetPosition(P(cx, min(ys) - 2.6))
    elif rot == 90 and r.startswith("JP"):      # horizontal header row: ref to the left of pin 1
        ref.SetPosition(P(min(xs) - 1.6, cy))
        ref.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_RIGHT)
    else:                # vertical: above pin 1
        ref.SetPosition(P(cx, min(ys) - 2.0))
    fps[p["ref"]] = fp

# ---------------------------------------------------------------- outline (rounded rectangle)
W, H, R = D.BOARD_W, D.BOARD_H, D.CORNER_R


def seg(a, b, layer=pcbnew.Edge_Cuts, w=0.1):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(P(*a)); s.SetEnd(P(*b))
    s.SetLayer(layer); s.SetWidth(mm(w))
    board.Add(s)


def arc(c, start, angle):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_ARC)
    s.SetCenter(P(*c)); s.SetStart(P(*start))
    s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(angle, pcbnew.DEGREES_T), True)
    s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1))
    board.Add(s)


seg((R, 0), (W - R, 0)); seg((W, R), (W, H - R)); seg((W - R, H), (R, H)); seg((0, H - R), (0, R))
arc((W - R, R), (W - R, 0), 90)
arc((W - R, H - R), (W, H - R), 90)
arc((R, H - R), (R, H), 90)
arc((R, R), (0, R), 90)


# ---------------------------------------------------------------- zones
def zone(layer, net, pts, name, keepout=False):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    if keepout:
        z.SetIsRuleArea(True)
        z.SetDoNotAllowCopperPour(True)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False)
        ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu)
        z.SetLayerSet(ls)
    else:
        z.SetNet(nets[D.knet(net)])
        z.SetLocalClearance(mm(0.5))      # generous pour gap around pads for hand soldering
        z.SetMinThickness(mm(0.3))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetThermalReliefGap(mm(0.4))
        z.SetThermalReliefSpokeWidth(mm(0.5))
    z.SetZoneName(name)
    ol = z.Outline()
    ol.NewOutline()
    for x, y in pts:
        ol.Append(mm(OX + x), mm(OY + y))
    board.Add(z)
    return z


m = 0.5
rect = [(m, m), (W - m, m), (W - m, H - m), (m, H - m)]
zone(pcbnew.F_Cu, "GND", rect, "GND_TOP")
zone(pcbnew.B_Cu, "GND", rect, "GND_BOT")
# antenna keep-out: no copper below/near the WROOM PCB antenna end of the DevKit
ax0, ay0, ax1, ay1 = D.ANTENNA_KEEPOUT
zone(pcbnew.F_Cu, None, [(ax0, ay0), (ax1, ay0), (ax1, ay1), (ax0, ay1)], "ANTENNA_KEEPOUT", keepout=True)
# make sure back-side references are on the back silkscreen and readable from the back
for f_ in fps.values():
    if f_.IsFlipped():
        f_.Reference().SetLayer(pcbnew.B_SilkS)
        f_.Reference().SetMirrored(True)


# ---------------------------------------------------------------- silkscreen
def text(s, x, y, size=1.2, layer=pcbnew.F_SilkS, bold=False, rot=0, just=None):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s)
    t.SetPosition(P(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    t.SetTextThickness(mm(max(0.18, size * (0.2 if bold else 0.15))))
    if rot:
        t.SetTextAngleDegrees(rot)
    if just == "left":
        t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_LEFT)
    elif just == "right":
        t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_RIGHT)
    if layer == pcbnew.B_SilkS:
        t.SetMirrored(True)
    board.Add(t)


for x, y, s, size, kw in D.SILK:
    kw = dict(kw)
    if kw.pop("layer", "F") == "B":
        kw["layer"] = pcbnew.B_SilkS
    j = kw.pop("just", None)
    text(s, x, y, size, just="right" if j == "right" else j, **kw)

pcbnew.SaveBoard(PCB, board)
print("saved", PCB, "footprints:", len(fps), "nets:", len(nets))

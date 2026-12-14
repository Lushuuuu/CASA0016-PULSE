#!/usr/bin/env python3
"""Write a copy of the board with a 50 mm scale bar on User.Drawings, for the 1:1 fit-check print.

Usage (KiCad 9 python): python3 make_print.py <board.kicad_pcb> <out.kicad_pcb>
The original board is not modified.
"""
import sys

import pcbnew

b = pcbnew.LoadBoard(sys.argv[1])
OX, OY = 100.0, 100.0


def P(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(OX + x), pcbnew.FromMM(OY + y))


def seg(a, c, layer):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(P(*a)); s.SetEnd(P(*c))
    s.SetLayer(layer); s.SetWidth(pcbnew.FromMM(0.3))
    b.Add(s)


y = 86.0
# one copy per face: the back page is printed mirrored (as seen from the back), so its text is mirrored too
for layer, x0, side in ((pcbnew.F_Fab, 0.0, "FRONT (screen side)"), (pcbnew.B_Fab, 70.0, "BACK (radar side)")):
    seg((x0, y), (x0 + 50, y), layer)
    seg((x0, y - 1.5), (x0, y + 1.5), layer)
    seg((x0 + 50, y - 1.5), (x0 + 50, y + 1.5), layer)
    for i, txt in enumerate(("SCALE CHECK: this line must measure exactly 50 mm",
                             "Print at 100 % / actual size. View: " + side)):
        t = pcbnew.PCB_TEXT(b)
        t.SetText(txt)
        t.SetPosition(P(x0 + 25, y + 3.0 + 2.6 * i))
        t.SetLayer(layer)
        t.SetTextSize(pcbnew.VECTOR2I(pcbnew.FromMM(1.6), pcbnew.FromMM(1.6)))
        t.SetTextThickness(pcbnew.FromMM(0.25))
        if layer == pcbnew.B_Fab:
            t.SetMirrored(True)
        b.Add(t)
pcbnew.SaveBoard(sys.argv[2], b)

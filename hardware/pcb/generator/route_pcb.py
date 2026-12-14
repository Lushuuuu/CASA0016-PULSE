#!/usr/bin/env python3
"""Specctra round trip for autorouting with Freerouting.

  route_pcb.py export <board.kicad_pcb> <out.dsn>   # before Freerouting
  route_pcb.py import <board.kicad_pcb> <in.ses>    # after Freerouting; refills zones and saves
"""
import sys

import pcbnew

mode, pcb, path = sys.argv[1:4]
board = pcbnew.LoadBoard(pcb)
if mode == "export":
    print("DSN export ok:", pcbnew.ExportSpecctraDSN(board, path))
elif mode == "import":
    print("SES import ok:", pcbnew.ImportSpecctraSES(board, path))
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    pcbnew.SaveBoard(pcb, board)
    tracks = list(board.GetTracks())
    vias = [t for t in tracks if t.Type() == pcbnew.PCB_VIA_T]
    print("tracks:", len(tracks) - len(vias), "vias:", len(vias))
else:
    raise SystemExit(__doc__)

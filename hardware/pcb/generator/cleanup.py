#!/usr/bin/env python3
"""Post-route clean-up driven by KiCad's own DRC: remove GND stitching vias reported as dangling and
give pads reported as thermally starved a solid zone connection (documented override), then refill.

Usage: cleanup.py <board.kicad_pcb> <drc.json>
Only GND vias that the router added for stitching are removed; signal vias are never touched.
"""
import json
import sys

import pcbnew

pcb, rpt = sys.argv[1:3]
data = json.load(open(rpt))
spots, starved = [], []
for v in data.get("violations", []) + data.get("unconnected_items", []):
    for it in v.get("items", []):
        pos = it.get("pos", {})
        if v.get("type") == "via_dangling" or (v.get("type") == "unconnected_items"
                                               and "Via [GND]" in it.get("description", "")):
            spots.append((pos.get("x"), pos.get("y")))
        elif v.get("type") == "starved_thermal" and "PTH pad" in it.get("description", ""):
            starved.append((pos.get("x"), pos.get("y")))
board = pcbnew.LoadBoard(pcb)
# pads whose thermal relief cannot get 2 spokes into the main pour: solid connection instead
# (done before any removal: removing items invalidates pcbnew's SWIG footprint iterators)
solid = []
for fp in list(board.GetFootprints()):
    for pad in list(fp.Pads()):
        x, y = pcbnew.ToMM(pad.GetPosition().x), pcbnew.ToMM(pad.GetPosition().y)
        if any(abs(x - sx) < 0.01 and abs(y - sy) < 0.01 for sx, sy in starved):
            pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
            solid.append("%s.%s" % (fp.GetReference(), pad.GetNumber()))
removed = 0
for t in list(board.GetTracks()):
    if t.Type() != pcbnew.PCB_VIA_T or t.GetNetname() != "GND":
        continue
    x, y = pcbnew.ToMM(t.GetPosition().x), pcbnew.ToMM(t.GetPosition().y)
    if any(abs(x - sx) < 0.01 and abs(y - sy) < 0.01 for sx, sy in spots):
        board.Remove(t)
        removed += 1
board.BuildConnectivity()        # removing items leaves stale connectivity; refill after rebuilding
pcbnew.ZONE_FILLER(board).Fill(board.Zones())
pcbnew.SaveBoard(pcb, board)
print("removed dangling GND vias:", removed, "| solid zone connection on:", solid or "none")

#!/usr/bin/env python3
"""Hand-soldering check: list part pairs whose courtyards are closer than a limit (default 1.5 mm)."""
import itertools
import sys

import pcbnew

pcb = sys.argv[1]
limit = float(sys.argv[2]) if len(sys.argv) > 2 else 1.5
b = pcbnew.LoadBoard(pcb)
bx = {}
side = {}
for f in b.GetFootprints():
    r = f.GetReference()
    if r.startswith("H"):               # mounting holes have no body
        continue
    xs, ys = [], []
    crt = pcbnew.B_CrtYd if f.IsFlipped() else pcbnew.F_CrtYd
    for g in f.GraphicalItems():
        if g.GetLayer() == crt:
            bb = g.GetBoundingBox()
            xs += [bb.GetLeft(), bb.GetRight()]
            ys += [bb.GetTop(), bb.GetBottom()]
    if not xs:                          # footprint without courtyard: use its body outline
        bb = f.GetBoundingBox(False)
        xs, ys = [bb.GetLeft(), bb.GetRight()], [bb.GetTop(), bb.GetBottom()]
    side[r] = f.IsFlipped()
    bx[r] = [pcbnew.ToMM(min(xs)), pcbnew.ToMM(min(ys)), pcbnew.ToMM(max(xs)), pcbnew.ToMM(max(ys))]
close = []
for a, c in itertools.combinations(sorted(bx), 2):
    if side[a] != side[c]:              # parts on opposite faces cannot touch
        continue
    A, B = bx[a], bx[c]
    dx = max(B[0] - A[2], A[0] - B[2], 0)
    dy = max(B[1] - A[3], A[1] - B[3], 0)
    d = (dx * dx + dy * dy) ** 0.5
    if d < limit:
        close.append((round(d, 2), a, c))
# through-hole pads go through both faces: flag pads of different parts that nearly touch
pads = [(f.GetReference(), pd) for f in b.GetFootprints() for pd in f.Pads()]
pad_clash = []
for (ra, pa), (rb, pb) in itertools.combinations(pads, 2):
    if ra == rb:
        continue
    d = (pa.GetPosition() - pb.GetPosition()).EuclideanNorm()
    gap = pcbnew.ToMM(d) - (max(pcbnew.ToMM(pa.GetSize().x), pcbnew.ToMM(pa.GetSize().y)) +
                            max(pcbnew.ToMM(pb.GetSize().x), pcbnew.ToMM(pb.GetSize().y))) / 2
    if gap < 1.0:
        pad_clash.append((round(gap, 2), ra + "." + pa.GetNumber(), rb + "." + pb.GetNumber()))
print("pads of different parts closer than 1.0 mm (any face): %s" % (sorted(pad_clash) or "none"))
# a pin tail on one face must not sit under the body of a LOW part on the other face (modules on sockets
# stand ~8.5-11 mm off the board, so tails under them are fine)
MODULES = ("U1", "J2", "J4", "J5", "J6")
under = []
for r, (x0, y0, x1, y1) in bx.items():
    if r.startswith(MODULES):
        continue
    for rb, pd in pads:
        if rb == r or side[r] == next(f.IsFlipped() for f in b.GetFootprints() if f.GetReference() == rb):
            continue
        px, py = pcbnew.ToMM(pd.GetPosition().x), pcbnew.ToMM(pd.GetPosition().y)
        rad = max(pcbnew.ToMM(pd.GetSize().x), pcbnew.ToMM(pd.GetSize().y)) / 2
        if x0 - rad < px < x1 + rad and y0 - rad < py < y1 + rad:
            under.append((r, rb + "." + pd.GetNumber()))
print("pin tails under a low part on the other face: %s" % (sorted(set(under)) or "none"))
print("parts closer than %.1f mm (courtyard to courtyard): %s" % (limit, sorted(close) or "none"))
sys.exit(1 if (close or pad_clash or under) else 0)

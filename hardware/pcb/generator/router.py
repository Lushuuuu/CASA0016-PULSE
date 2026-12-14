#!/usr/bin/env python3
"""Small grid-based A* router for the PULSE carrier (2 layers, THT parts).

Why this exists: the project needed a reproducible, scriptable first-pass route without
third-party binaries. KiCad's DRC remains the authority - this router only proposes copper.

Method
  * 0.05 mm raster of all copper per layer (pads via pcbnew HitTest), board-edge distance field.
  * For each net and track width, legal centre-line cells = distance to foreign copper
    >= half-width + clearance, and distance to board edge >= half-width + edge clearance.
  * A* over a 0.635 mm grid aligned to the ESP32 socket pins (so tracks pass mid-gap), 8-way moves,
    through vias between layers, F.Cu prefers horizontal and B.Cu vertical runs, bend penalty.
  * Multi-pin nets grow a Steiner-ish tree pad by pad. Nets that fail are moved to the front and
    the whole board is re-routed (simple rip-up-and-retry), up to MAX_ITER times.
  * GND pads are joined by a best-effort 0.5 mm tree routed straight after the supplies; both
    layers also carry GND pours tied together with a 3.81 mm lattice of stitching vias.

Usage (KiCad 9 python with numpy+scipy): router.py <board.kicad_pcb>
"""
import heapq
import math
import sys
import time

import numpy as np
from scipy import ndimage
import pcbnew

sys.path.insert(0, __file__.rsplit("/", 1)[0])
import design as D  # noqa: E402

PCB = sys.argv[1]


def FM(v):
    return pcbnew.FromMM(float(v))

RES = 0.05            # raster resolution (mm)
CLR = 0.30            # copper clearance (project preference; PCB Train hard limit is 0.20)
EDGE = 0.50           # copper to board edge
MARGIN = 0.06         # raster safety margin (covers 0.05 mm quantisation on diagonals)
GRID = 0.635          # routing grid (mm)
G0 = (D.U1_X, D.U1_Y)         # grid origin = ESP32 socket pin 1
VIA_COST = 6.0
BEND_COST = 0.6
OFFDIR = 1.8          # cost multiplier for non-preferred direction
MAX_ITER = 10
OX, OY = 100.0, 100.0
W, H, RAD = D.BOARD_W, D.BOARD_H, D.CORNER_R

WIDTH = {n: 0.6 for n in D.NETCLASS_POWER}
WIDTH["GND"] = 0.5
WIDTH.update({n: 0.5 for n in D.NETCLASS_3V3})
VIA = {"default": (1.2, 0.6), "power": (1.4, 0.7)}

board = pcbnew.LoadBoard(PCB)
for t in list(board.GetTracks()):
    board.Remove(t)

nx, ny = int(round(W / RES)) + 1, int(round(H / RES)) + 1
XS = np.arange(nx) * RES
YS = np.arange(ny) * RES

# ------------------------------------------------------------------ board edge distance field
gx, gy = np.meshgrid(XS, YS)
qx = np.clip(gx, RAD, W - RAD)
qy = np.clip(gy, RAD, H - RAD)
corner = np.hypot(gx - qx, gy - qy)
inside_edge = np.minimum.reduce([gx, W - gx, gy, H - gy])
edge_dist = np.where((gx < RAD) | (gx > W - RAD), np.where((gy < RAD) | (gy > H - RAD), RAD - corner, inside_edge),
                     inside_edge)

# ------------------------------------------------------------------ copper raster
netcode = {}
for name, ni in board.GetNetsByName().items():
    if str(name):
        netcode[str(name)] = ni.GetNetCode()
code2name = {v: k for k, v in netcode.items()}
LAYERS = [pcbnew.F_Cu, pcbnew.B_Cu]
base = [np.zeros((ny, nx), np.int32) for _ in LAYERS]   # 0 = free, -1 = no-net copper, >0 net
pad_cells = {}   # pad id -> boolean mask (both layers, THT)
pads = []
for fp in board.GetFootprints():
    for pad in fp.Pads():
        pads.append(pad)
for k, pad in enumerate(pads):
    bb = pad.GetBoundingBox()
    x0 = max(0, int((pcbnew.ToMM(bb.GetLeft()) - OX) / RES) - 1)
    x1 = min(nx - 1, int((pcbnew.ToMM(bb.GetRight()) - OX) / RES) + 2)
    y0 = max(0, int((pcbnew.ToMM(bb.GetTop()) - OY) / RES) - 1)
    y1 = min(ny - 1, int((pcbnew.ToMM(bb.GetBottom()) - OY) / RES) + 2)
    nc = pad.GetNetCode() or -1
    for j in range(y0, y1 + 1):
        for i in range(x0, x1 + 1):
            if pad.HitTest(pcbnew.VECTOR2I(FM(OX + i * RES), FM(OY + j * RES))):
                for L in range(2):
                    if pad.IsOnLayer(LAYERS[L]) or pad.GetAttribute() == pcbnew.PAD_ATTRIB_PTH:
                        base[L][j, i] = nc
    # drilled hole of a no-net pad (mounting tabs) is an obstacle on both layers anyway

# keep-out rule areas (antenna)
keep = np.zeros((ny, nx), bool)
for z in board.Zones():
    if z.GetIsRuleArea() and z.GetDoNotAllowTracks():
        bb = z.GetBoundingBox()
        x0 = int((pcbnew.ToMM(bb.GetLeft()) - OX) / RES); x1 = int((pcbnew.ToMM(bb.GetRight()) - OX) / RES)
        y0 = int((pcbnew.ToMM(bb.GetTop()) - OY) / RES); y1 = int((pcbnew.ToMM(bb.GetBottom()) - OY) / RES)
        keep[max(0, y0):y1 + 1, max(0, x0):x1 + 1] = True

# drilled holes (hole-to-hole rule) and the via-free branding area on the back
HOLE2HOLE = 0.5
holes0 = np.zeros((ny, nx), bool)


def paint_hole(arr, x, y, r):
    ri = int(math.ceil(r / RES))
    ci, cj = int(round(x / RES)), int(round(y / RES))
    yy, xx = np.mgrid[-ri:ri + 1, -ri:ri + 1]
    disk = (xx * xx + yy * yy) * RES * RES <= r * r
    a0, a1 = max(0, ci - ri), min(nx, ci + ri + 1)
    b0, b1 = max(0, cj - ri), min(ny, cj + ri + 1)
    arr[b0:b1, a0:a1] |= disk[(b0 - cj + ri):(b1 - cj + ri), (a0 - ci + ri):(a1 - ci + ri)]


for pad in pads:
    if pad.HasHole():
        ds = pad.GetDrillSize()
        paint_hole(holes0, pcbnew.ToMM(pad.GetPosition().x) - OX, pcbnew.ToMM(pad.GetPosition().y) - OY,
                   max(pcbnew.ToMM(ds.x), pcbnew.ToMM(ds.y)) / 2)
novia = np.zeros((ny, nx), bool)
bx0, by0, bx1, by1 = D.BRAND_KEEPOUT
novia[int(by0 / RES):int(by1 / RES) + 1, int(bx0 / RES):int(bx1 / RES) + 1] = True


def via_legal(vmaps, holes, vdr):
    hd = ndimage.distance_transform_edt(~holes) * RES
    return vmaps[0] & vmaps[1] & (hd >= vdr / 2 + HOLE2HOLE + MARGIN) & ~novia


keep_dist = ndimage.distance_transform_edt(~keep) * RES


# ------------------------------------------------------------------ grid
gi0 = -int(math.floor(G0[0] / GRID)); gj0 = -int(math.floor(G0[1] / GRID))
NI = int((W - (G0[0] + gi0 * GRID)) / GRID) + 1
NJ = int((H - (G0[1] + gj0 * GRID)) / GRID) + 1


def node_xy(i, j):
    return G0[0] + (i + gi0) * GRID, G0[1] + (j + gj0) * GRID


NODE_X = np.array([node_xy(i, 0)[0] for i in range(NI)])
NODE_Y = np.array([node_xy(0, j)[1] for j in range(NJ)])
NODE_RI = np.clip(np.round(NODE_X / RES).astype(int), 0, nx - 1)
NODE_RJ = np.clip(np.round(NODE_Y / RES).astype(int), 0, ny - 1)

DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]


def legal_maps(copper, net, hw):
    """Boolean raster per layer: True where a track centre of half-width hw is legal."""
    out = []
    for L in range(2):
        foreign = (copper[L] != 0) & (copper[L] != net)
        dist = ndimage.distance_transform_edt(~foreign) * RES
        ok = (dist >= hw + CLR + MARGIN) & (edge_dist >= hw + EDGE + MARGIN) & (keep_dist >= hw + MARGIN)
        out.append(ok)
    return out


def edge_tables(ok):
    """E[k][j, i] True if the straight move from node (i, j) in direction k stays on legal raster."""
    tabs = []
    II, JJ = np.meshgrid(np.arange(NI), np.arange(NJ))
    for di, dj in DIRS:
        n = int(math.ceil(GRID * math.hypot(di, dj) / RES)) + 1
        e = np.ones((NJ, NI), bool)
        i2, j2 = II + di, JJ + dj
        e &= (i2 >= 0) & (i2 < NI) & (j2 >= 0) & (j2 < NJ)
        for t in np.linspace(0, 1, n):
            xs = NODE_X[np.clip(II, 0, NI - 1)] + di * GRID * t
            ys = NODE_Y[np.clip(JJ, 0, NJ - 1)] + dj * GRID * t
            e &= ok[np.clip(np.round(ys / RES).astype(int), 0, ny - 1), np.clip(np.round(xs / RES).astype(int), 0, nx - 1)]
        tabs.append(e)
    return tabs


def seg_ok(ok, x0, y0, x1, y1):
    n = max(2, int(math.hypot(x1 - x0, y1 - y0) / RES) + 1)
    xs = np.clip(np.round(np.linspace(x0, x1, n) / RES).astype(int), 0, nx - 1)
    ys = np.clip(np.round(np.linspace(y0, y1, n) / RES).astype(int), 0, ny - 1)
    return bool(ok[ys, xs].all())


def paint_seg(arr, net, x0, y0, x1, y1, hw):
    n = max(2, int(math.hypot(x1 - x0, y1 - y0) / RES) + 1)
    r = int(math.ceil(hw / RES))
    yy, xx = np.mgrid[-r:r + 1, -r:r + 1]
    disk = (xx * xx + yy * yy) * RES * RES <= hw * hw + 1e-9
    for t in np.linspace(0, 1, n):
        ci = int(round((x0 + (x1 - x0) * t) / RES)); cj = int(round((y0 + (y1 - y0) * t) / RES))
        a0, a1 = max(0, ci - r), min(nx, ci + r + 1)
        b0, b1 = max(0, cj - r), min(ny, cj + r + 1)
        sub = disk[(b0 - cj + r):(b1 - cj + r), (a0 - ci + r):(a1 - ci + r)]
        region = arr[b0:b1, a0:a1]
        region[sub & (region == 0)] = net


def pad_nodes(pad):
    """Grid nodes whose position lies inside the pad copper."""
    bb = pad.GetBoundingBox()
    l, r = pcbnew.ToMM(bb.GetLeft()) - OX, pcbnew.ToMM(bb.GetRight()) - OX
    t, b = pcbnew.ToMM(bb.GetTop()) - OY, pcbnew.ToMM(bb.GetBottom()) - OY
    res = []
    for i in range(NI):
        if not (l <= NODE_X[i] <= r):
            continue
        for j in range(NJ):
            if t <= NODE_Y[j] <= b and pad.HitTest(
                    pcbnew.VECTOR2I(FM(OX + NODE_X[i]), FM(OY + NODE_Y[j]))):
                res.append((i, j))
    return res


PADNODES = {id(p): pad_nodes(p) for p in pads}
for p in pads:
    if p.GetNetCode() and not PADNODES[id(p)]:
        print("WARNING no grid node inside pad", p.GetParentFootprint().GetReference(), p.GetNumber())


def astar(etab, viaok, sources, targets, tcenter):
    """sources/targets: sets of (L,i,j). Returns list of (L,i,j) or None."""
    tx, ty = tcenter
    def h(i, j):
        x, y = NODE_X[i], NODE_Y[j]
        dx, dy = abs(x - tx) / GRID, abs(y - ty) / GRID
        return (max(dx, dy) - min(dx, dy)) + 1.414 * min(dx, dy)
    openh = []
    best = {}
    came = {}
    for s in sources:
        st = (s[0], s[1], s[2], -1)
        best[st] = 0.0
        heapq.heappush(openh, (h(s[1], s[2]), 0.0, st))
    pops = 0
    while openh:
        f, g, st = heapq.heappop(openh)
        if g > best.get(st, 1e18) + 1e-9:
            continue
        L, i, j, d = st
        if (L, i, j) in targets:
            path = [(L, i, j)]
            while st in came:
                st = came[st]
                path.append(st[:3])
            return path[::-1]
        pops += 1
        if pops > 400000:
            return None
        for k, (di, dj) in enumerate(DIRS):
            i2, j2 = i + di, j + dj
            if not (0 <= i2 < NI and 0 <= j2 < NJ):
                continue
            if not etab[L][k][j, i]:
                continue
            diag = di != 0 and dj != 0
            step = 1.414 if diag else 1.0
            pref = (dj == 0) if L == 0 else (di == 0)
            c = step * (1.0 if pref else (OFFDIR if not diag else 1.25))
            if d not in (-1, k):
                c += BEND_COST
            ns = (L, i2, j2, k)
            ng = g + c
            if ng < best.get(ns, 1e18):
                best[ns] = ng
                came[ns] = st
                heapq.heappush(openh, (ng + h(i2, j2), ng, ns))
        # layer change through a via
        L2 = 1 - L
        if viaok[NODE_RJ[j], NODE_RI[i]]:
            ns = (L2, i, j, -1)
            ng = g + VIA_COST
            if ng < best.get(ns, 1e18):
                best[ns] = ng
                came[ns] = st
                heapq.heappush(openh, (ng + h(i, j), ng, ns))
    return None


def bare(n):
    return n[1:] if n.startswith("/") else n


def net_pads():
    d = {}
    for p in pads:
        n = p.GetNetname()
        if n:
            d.setdefault(n, []).append(p)   # includes the J3 row-A/row-B duplicates of unused pins
    return {k: v for k, v in d.items() if len(v) > 1}


NETPADS = net_pads()


def route_all(order):
    copper = [b.copy() for b in base]
    holes = holes0.copy()
    results, failed = {}, []
    for net in order:
        nc = netcode[net]
        plist = NETPADS[net]
        done = False
        wn = WIDTH.get(bare(net), 0.3)
        floor = 0.5 if (wn >= 0.5 and (net == "GND" or wn >= 0.6)) else 0.3  # supply/GND never < 0.5 mm
        for w in ([wn] + [x for x in (0.5, 0.3) if floor <= x < wn]):
            hw = w / 2
            okm = legal_maps(copper, nc, hw)
            etab = [edge_tables(okm[0]), edge_tables(okm[1])]
            vd, vdr = VIA["power"] if w >= 0.6 else VIA["default"]
            vmaps = legal_maps(copper, nc, vd / 2)
            viaok = via_legal(vmaps, holes, vdr)
            # remove pad duplicates by position (same-numbered pads still need copper between them)
            tree = set()
            first = plist[0]
            for (i, j) in PADNODES[id(first)]:
                tree.add((0, i, j)); tree.add((1, i, j))
            remaining = list(plist[1:])
            paths = []
            ok = True
            while remaining:
                # nearest remaining pad to the tree
                def dist(p):
                    px, py = pcbnew.ToMM(p.GetPosition().x) - OX, pcbnew.ToMM(p.GetPosition().y) - OY
                    return min(math.hypot(NODE_X[i] - px, NODE_Y[j] - py) for (_, i, j) in tree)
                remaining.sort(key=dist)
                tgt = remaining.pop(0)
                tn = PADNODES[id(tgt)]
                # already touching (overlapping pads of same net)
                if any((L, i, j) in tree for (i, j) in tn for L in (0, 1)):
                    continue
                targets = {(L, i, j) for (i, j) in tn for L in (0, 1)}
                tc = (pcbnew.ToMM(tgt.GetPosition().x) - OX, pcbnew.ToMM(tgt.GetPosition().y) - OY)
                path = astar(etab, viaok, tree, targets, tc)
                if path is None:
                    if net == "GND":      # best effort: the pours may still reach this pad
                        continue
                    ok = False
                    break
                paths.append(path)
                for s in path:
                    tree.add(s)
                for (i, j) in tn:
                    tree.add((0, i, j)); tree.add((1, i, j))
            if ok:
                results[net] = (w, (vd, vdr), paths)
                for path in paths:
                    for a, b in zip(path, path[1:]):
                        if a[0] == b[0]:
                            paint_seg(copper[a[0]], nc, NODE_X[a[1]], NODE_Y[a[2]], NODE_X[b[1]], NODE_Y[b[2]], hw)
                        else:
                            for L in range(2):
                                paint_seg(copper[L], nc, NODE_X[a[1]], NODE_Y[a[2]], NODE_X[a[1]], NODE_Y[a[2]],
                                          vd / 2)
                            paint_hole(holes, NODE_X[a[1]], NODE_Y[a[2]], vdr / 2)
                done = True
                break
        if not done:
            failed.append(net)
    return results, failed


def hpwl(net):
    xs = [pcbnew.ToMM(p.GetPosition().x) for p in NETPADS[net]]
    ys = [pcbnew.ToMM(p.GetPosition().y) for p in NETPADS[net]]
    return (max(xs) - min(xs)) + (max(ys) - min(ys))


power = [D.knet(n) for n in D.NETCLASS_POWER + D.NETCLASS_3V3 if D.knet(n) in NETPADS and n != "GND"]
links = [n for n in NETPADS if n.startswith("unconnected-")]       # J3 row A/B duplicate links
signals = sorted([n for n in NETPADS if n not in power and n != "GND" and n not in links], key=hpwl,
                 reverse=True)
# GND pad tree right after the supplies (0.5 mm, best effort) so no GND pad gets boxed in by
# signal tracks; the two pours and stitching vias provide the low-impedance return path.
order = links + power + ["GND"] + signals
t0 = time.time()
best = None
for it in range(MAX_ITER):
    res, failed = route_all(order)
    print("iteration %d: routed %d/%d nets, failed: %s (%.0fs)" % (it, len(res), len(order), failed,
                                                                    time.time() - t0))
    if best is None or len(failed) < len(best[1]):
        best = (res, failed)
    if not failed:
        break
    keep_first = [n for n in links + ["GND"] if n not in failed]
    order = keep_first + failed + [n for n in order if n not in failed and n not in keep_first]
res, failed = best


# ------------------------------------------------------------------ write tracks and vias
def simplify(path):
    """Merge collinear moves; return list of (layer, (x0,y0), (x1,y1)) and via points."""
    segs, vias = [], []
    run = [path[0]]
    for a, b in zip(path, path[1:]):
        if a[0] != b[0]:
            if len(run) > 1:
                segs.append((run[0][0], run[0], run[-1]))
            vias.append(a)
            run = [b]
            continue
        if len(run) >= 2:
            p, q = run[-2], run[-1]
            if (q[1] - p[1], q[2] - p[2]) != (b[1] - a[1], b[2] - a[2]):
                segs.append((run[0][0], run[0], run[-1]))
                run = [a]
        run.append(b)
    if len(run) > 1:
        segs.append((run[0][0], run[0], run[-1]))
    return segs, vias


def V(x, y):
    return pcbnew.VECTOR2I(FM(OX + x), FM(OY + y))


nets_by_name = board.GetNetsByName()
ntr = nvia = 0
for net, (w, (vd, vdr), paths) in res.items():
    ni = nets_by_name[net]
    for path in paths:
        segs, vias = simplify(path)
        for L, a, b in segs:
            t = pcbnew.PCB_TRACK(board)
            t.SetStart(V(NODE_X[a[1]], NODE_Y[a[2]])); t.SetEnd(V(NODE_X[b[1]], NODE_Y[b[2]]))
            t.SetWidth(FM(w)); t.SetLayer(LAYERS[L]); t.SetNet(ni)
            board.Add(t); ntr += 1
        for v in vias:
            via = pcbnew.PCB_VIA(board)
            via.SetPosition(V(NODE_X[v[1]], NODE_Y[v[2]]))
            via.SetViaType(pcbnew.VIATYPE_THROUGH)
            via.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
            via.SetWidth(pcbnew.F_Cu, FM(vd)); via.SetDrill(FM(vdr)); via.SetNet(ni)
            board.Add(via); nvia += 1

# ------------------------------------------------------------------ GND stitching vias
copper = [b.copy() for b in base]
for t in board.GetTracks():
    L = 0 if t.GetLayer() == pcbnew.F_Cu else 1
    x0, y0 = pcbnew.ToMM(t.GetStart().x) - OX, pcbnew.ToMM(t.GetStart().y) - OY
    x1, y1 = pcbnew.ToMM(t.GetEnd().x) - OX, pcbnew.ToMM(t.GetEnd().y) - OY
    if t.Type() == pcbnew.PCB_VIA_T:
        for LL in range(2):
            paint_seg(copper[LL], t.GetNetCode(), x0, y0, x0, y0, pcbnew.ToMM(t.GetWidth(pcbnew.F_Cu)) / 2)
    else:
        paint_seg(copper[L], t.GetNetCode(), x0, y0, x1, y1, pcbnew.ToMM(t.GetWidth()) / 2)
gnd = netcode["GND"]
holes = holes0.copy()
for t in board.GetTracks():
    if t.Type() == pcbnew.PCB_VIA_T:
        paint_hole(holes, pcbnew.ToMM(t.GetPosition().x) - OX, pcbnew.ToMM(t.GetPosition().y) - OY,
                   pcbnew.ToMM(t.GetDrillValue()) / 2)
vm = legal_maps(copper, gnd, 0.6 + 0.35)   # extra 0.35 mm so pour can flow around the via
vok = via_legal(vm, holes, 0.6)
nst = 0
STEP = 3.81
y = 2.0
while y < H - 2:
    x = 2.0 + (STEP / 2 if int(round((y - 2.0) / STEP)) % 2 else 0)
    while x < W - 2:
        ci, cj = int(round(x / RES)), int(round(y / RES))
        if vok[cj, ci]:
            via = pcbnew.PCB_VIA(board)
            via.SetPosition(V(x, y)); via.SetViaType(pcbnew.VIATYPE_THROUGH)
            via.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
            via.SetWidth(pcbnew.F_Cu, FM(1.2)); via.SetDrill(FM(0.6)); via.SetNet(nets_by_name["GND"])
            board.Add(via); nst += 1
        x += STEP
    y += STEP
print("stitching vias:", nst)

pcbnew.ZONE_FILLER(board).Fill(board.Zones())
pcbnew.SaveBoard(PCB, board)
print("written %d track segments, %d vias; unrouted nets: %s" % (ntr, nvia, failed))

"""Load symbols from KiCad libraries and compute pin geometry."""
import copy
import os
import math
from sexpr import loads, first, find, Sym, QStr

SYMDIR = os.environ.get("KICAD9_SYMBOL_DIR", "/usr/share/kicad/symbols")
_cache = {}


def load_lib(name, path=None):
    if name not in _cache:
        p = path or os.path.join(SYMDIR, name + ".kicad_sym")
        with open(p) as f:
            _cache[name] = loads(f.read())
    return _cache[name]


def get_symbol(lib_id, extra_libs=None):
    """Return a symbol definition renamed to lib_id, with 'extends' resolved."""
    lib, name = lib_id.split(":")
    path = (extra_libs or {}).get(lib)
    tree = load_lib(lib, path)
    sym = None
    for s in find(tree, "symbol"):
        if s[1] == name:
            sym = copy.deepcopy(s)
    if sym is None:
        raise KeyError(lib_id)
    ext = first(sym, "extends")
    if ext is not None:
        parent = get_symbol(lib + ":" + ext[1], extra_libs)
        # keep child's properties, parent's graphics/pins
        props = {p[1]: p for p in find(sym, "property")}
        new = [Sym("symbol"), QStr(lib_id)]
        for x in parent[2:]:
            if isinstance(x, list) and x[0] == "property" and x[1] in props:
                new.append(props.pop(x[1]))
            elif isinstance(x, list) and x[0] == "symbol":
                y = copy.deepcopy(x)
                y[1] = QStr(str(y[1]).replace(ext[1] if False else str(parent[1]).split(":")[1], name, 1))
                new.append(y)
            else:
                new.append(x)
        for p in props.values():
            new.append(p)
        return new
    sym[1] = QStr(lib_id)
    return sym


def pins(sym):
    """Yield (number, name, type, x, y, angle) for every pin (lib coords, y up)."""
    out = []
    for sub in find(sym, "symbol"):
        for p in find(sub, "pin"):
            at = first(p, "at")
            num = first(p, "number")[1]
            nm = first(p, "name")[1]
            out.append((str(num), str(nm), str(p[1]), float(at[1]), float(at[2]), float(at[3])))
    return out


def pin_endpoint(px, py, pang, sx, sy, srot=0):
    """Pin connection point and outward unit vector in schematic coords."""
    # rotate lib coords by symbol rotation (counter-clockwise in lib space)
    a = math.radians(srot)
    rx = px * math.cos(a) - py * math.sin(a)
    ry = px * math.sin(a) + py * math.cos(a)
    pa = math.radians(pang + srot)
    ox, oy = -math.cos(pa), -math.sin(pa)
    # flip y for schematic
    return (round(sx + rx, 4), round(sy - ry, 4)), (round(ox), round(-oy))

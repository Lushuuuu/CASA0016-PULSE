#!/usr/bin/env python3
"""Generate the PULSE carrier KiCad 9 project: libraries, schematic, project file, rules.

Usage: python3 gen_project.py <repo_root>
The PCB is produced afterwards by gen_pcb.py (needs KiCad's pcbnew module).
"""
import json
import os
import sys
import uuid as _uuid

from sexpr import Sym as S, QStr as Q, dumps
import design as D
from libs import get_symbol, pins, pin_endpoint

ROOT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "../../..")
LIBDIR = os.path.join(ROOT, "hardware", "pcb", "libraries")
PRJDIR = os.path.join(ROOT, "hardware", "pcb", "kicad", D.PROJECT)
os.makedirs(os.path.join(LIBDIR, "PULSE.pretty"), exist_ok=True)
os.makedirs(PRJDIR, exist_ok=True)

_ns = _uuid.UUID("7b1f0c2e-5a1d-4c8e-9b77-50a5e0000001")


def U(*key):
    """Deterministic UUIDs so regenerated files diff cleanly in Git."""
    return Q(str(_uuid.uuid5(_ns, "/".join(map(str, key)))))


def font(size=1.27, bold=False):
    f = [S("font"), [S("size"), size, size]]
    if bold:
        f.append([S("bold"), S("yes")])
    return f


def eff(size=1.27, justify=None, hide=False, bold=False):
    e = [S("effects"), font(size, bold)]
    if justify:
        e.append([S("justify")] + [S(j) for j in justify.split()])
    if hide:
        e.append([S("hide"), S("yes")])
    return e


# =================================================================== custom library
def devkit_symbol():
    name = "ESP32-S3-DevKitC-1"
    body = [S("symbol"), Q(name + "_0_1"),
            [S("rectangle"), [S("start"), -15.24, 29.21], [S("end"), 15.24, -29.21],
             [S("stroke"), [S("width"), 0.254], [S("type"), S("default")]],
             [S("fill"), [S("type"), S("background")]]],
            [S("text"), Q("J1"), [S("at"), -11.43, 30.48, 0], eff(1.27)],
            [S("text"), Q("J3"), [S("at"), 11.43, 30.48, 0], eff(1.27)],
            [S("text"), Q("ANTENNA END"), [S("at"), 0, 26.67, 0], eff(1.0)],
            [S("text"), Q("USB END"), [S("at"), 0, -26.67, 0], eff(1.0)]]
    pins_ = [S("symbol"), Q(name + "_1_1")]
    for num, nm, typ, net, why in D.DEVKIT_PINS:
        n = int(num)
        if n <= 22:
            x, ang, y = -17.78, 0, 26.67 - (n - 1) * 2.54
        else:
            x, ang, y = 17.78, 180, 26.67 - (n - 23) * 2.54
        pins_.append([S("pin"), S(typ), S("line"), [S("at"), x, round(y, 2), ang], [S("length"), 2.54],
                      [S("name"), Q(nm), eff()], [S("number"), Q(num), eff()]])
    props = [
        ("Reference", "U", (0, 31.75), False),
        ("Value", name, (0, -31.75), False),
        ("Footprint", D.FP["devkit"], (0, -34.29), True),
        ("Datasheet", "https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html", (0, -36.83), True),
        ("Description", "Espressif ESP32-S3-DevKitC-1 development board, 2x22 pin headers (J1 = pins 1-22, J3 = pins 23-44)", (0, -39.37), True),
    ]
    sym = [S("symbol"), Q(name), [S("pin_names"), [S("offset"), 1.016]], [S("exclude_from_sim"), S("no")],
           [S("in_bom"), S("yes")], [S("on_board"), S("yes")]]
    for k, v, (x, y), hide in props:
        sym.append([S("property"), Q(k), Q(v), [S("at"), x, y, 0], eff(1.27, hide=hide)])
    sym += [body, pins_]
    return sym


def write_symbol_lib():
    lib = [S("kicad_symbol_lib"), [S("version"), 20241209], [S("generator"), Q("pulse_gen")],
           [S("generator_version"), Q("9.0")], devkit_symbol()]
    with open(os.path.join(LIBDIR, "PULSE.kicad_sym"), "w") as f:
        f.write(dumps(lib) + "\n")


def pad(num, x, y, shape):
    # 2.0 x 1.5 mm oval (0.25 mm annular ring across the row) leaves a 1.04 mm gap between
    # adjacent pins, so one 0.3 mm track with 0.3 mm clearance can pass between every pin pair.
    return [S("pad"), Q(num), S("thru_hole"), S("rect" if shape == "rect" else "oval"), [S("at"), x, y],
            [S("size"), 2.0, 1.5],
            [S("drill"), 1.0], [S("layers"), Q("*.Cu"), Q("*.Mask")], [S("remove_unused_layers"), S("no")]]


def line(x1, y1, x2, y2, layer, w=0.16):
    return [S("fp_line"), [S("start"), x1, y1], [S("end"), x2, y2],
            [S("stroke"), [S("width"), w], [S("type"), S("solid")]], [S("layer"), Q(layer)]]


def fptext(kind, txt, x, y, layer, size=1.0, hide=False):
    t = [S("fp_text"), S(kind), Q(txt), [S("at"), x, y], [S("layer"), Q(layer)]]
    if hide:
        t.append([S("hide"), S("yes")])
    t.append([S("effects"), [S("font"), [S("size"), size, size], [S("thickness"), 0.18]]])
    return t


def fp_header(name, descr, ref_at=(0, -3)):
    return [S("footprint"), Q(name), [S("version"), 20241229], [S("generator"), Q("pulse_gen")],
            [S("layer"), Q("F.Cu")], [S("descr"), Q(descr)], [S("tags"), Q("PULSE plug-in module socket")],
            [S("property"), Q("Reference"), Q("REF**"), [S("at"), ref_at[0], ref_at[1], 0], [S("layer"), Q("F.SilkS")],
             [S("effects"), [S("font"), [S("size"), 1, 1], [S("thickness"), 0.15]]]],
            [S("property"), Q("Value"), Q(name), [S("at"), ref_at[0], ref_at[1] - 1.5, 0], [S("layer"), Q("F.Fab")],
             [S("hide"), S("yes")], [S("effects"), [S("font"), [S("size"), 1, 1], [S("thickness"), 0.18]]]],
            [S("attr"), S("through_hole")]]


def rect(fp, x0, y0, x1, y1, layer, w):
    for a in ((x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)):
        fp.append(line(*a, layer, w))


def tpad(num, x, y, shape, sx, sy, drill=1.0):
    return [S("pad"), Q(num), S("thru_hole"), S(shape), [S("at"), round(x, 3), round(y, 3)], [S("size"), sx, sy],
            [S("drill"), drill], [S("layers"), Q("*.Cu"), Q("*.Mask")], [S("remove_unused_layers"), S("no")]]


def mhole(x, y, drill=3.5, size=6.0):
    """Unconnected plated mounting hole (oversized 3.5 mm for an M3 screw: absorbs ruler error)."""
    return [S("pad"), Q(""), S("thru_hole"), S("circle"), [S("at"), round(x, 3), round(y, 3)], [S("size"), size, size],
            [S("drill"), drill], [S("layers"), Q("*.Cu"), Q("*.Mask")], [S("remove_unused_layers"), S("no")]]


def save_fp(fp, name):
    fp.append([S("embedded_fonts"), S("no")])
    with open(os.path.join(LIBDIR, "PULSE.pretty", name + ".kicad_mod"), "w") as f:
        f.write(dumps(fp) + "\n")


def write_devkit_footprint():
    """Single J3 row at 25.40 mm: measured on the delivered Diymore board (27 Nov 2026, ~25 mm)."""
    L = 21 * 2.54  # 53.34
    name = "ESP32-S3-DevKitC-1_Socket_25.4mm"
    fp = fp_header(name, "ESP32-S3-DevKitC-1 copy on 2x 1x22 2.54 mm female sockets, rows 25.40 mm apart "
                         "(measured on the delivered board). J1 row at x=0, J3 row at x=25.40.", (12.7, -9.5))
    rect(fp, -1.27, -1.27, 1.27, L + 1.27, "F.SilkS", 0.16)
    rect(fp, 24.13, -1.27, 26.67, L + 1.27, "F.SilkS", 0.16)
    fp.append(fptext("user", "J1", 0, -2.6, "F.SilkS", 1.0))
    fp.append(fptext("user", "J3", 25.4, -2.6, "F.SilkS", 1.0))
    fp.append(fptext("user", "${REFERENCE}", 12.7, 26.67, "F.Fab", 1.0))
    rect(fp, -2.54, -4.7, 27.94, 58.04, "F.Fab", 0.1)            # DevKit outline (~27.9 x 62.7 mm)
    rect(fp, -2.8, -5.0, 28.2, 59.0, "F.CrtYd", 0.05)            # nothing else under the DevKit
    for n in range(1, 23):
        fp.append(pad(str(n), 0.0, round((n - 1) * 2.54, 2), "rect" if n == 1 else "circle"))
    for n in range(23, 45):
        fp.append(pad(str(n), 25.40, round((n - 23) * 2.54, 2), "rect" if n == 23 else "circle"))
    for x in (0.0, 25.4):
        fp.append([S("model"), Q("${KICAD9_3DMODEL_DIR}/Connector_PinSocket_2.54mm.3dshapes/"
                                   "PinSocket_1x22_P2.54mm_Vertical.step"),
                   [S("offset"), [S("xyz"), x, 0, 0]], [S("scale"), [S("xyz"), 1, 1, 1]],
                   [S("rotate"), [S("xyz"), 0, 0, 0]]])
    save_fp(fp, name)


def write_module_footprints():
    # --- Hailege 2.8in red ILI9341 module, 86 x 50 mm, seen from the screen side (module on top of the
    # board, header pins down). Pin 1 (VCC) at the origin, pins downwards. Holes measured 27 Nov 2026:
    # 76 x 44 mm pattern, header-end holes ~5.0 mm from the pin column and 5.49 mm above pin 1.
    name = "Hailege_TFT2.8_ILI9341_Socket"
    fp = fp_header(name, "Hailege 2.8in ILI9341/XPT2046 red module (86 x 50 mm) plugged into a 1x14 2.54 mm "
                         "female socket, plus 4 mounting holes (76 x 44 mm). Dimensions measured by ruler on the "
                         "delivered module; holes oversized to 3.5 mm.", (-1.5, -2.5))
    for n in range(1, 15):
        fp.append(tpad(str(n), 0, (n - 1) * 2.54, "rect" if n == 1 else "oval", 2.0, 1.5))
    hx, hy = 5.0, -5.49
    for dx in (0, 76.0):
        for dy in (0, 44.0):
            fp.append(mhole(hx + dx, hy + dy))
    x0, y0 = hx - 7.8, hy - 3.0                                      # module outline 86 x 50
    rect(fp, x0, y0, x0 + 86, y0 + 50, "F.Fab", 0.1)
    rect(fp, x0, y0, x0 + 86, y0 + 50, "F.CrtYd", 0.05)            # nothing on this side under the display
    rect(fp, -1.45, -1.45, 1.45, 13 * 2.54 + 1.45, "F.SilkS", 0.16)
    fp.append(line(x0, y0 + 12, x0, y0 + 38, "F.SilkS"))          # header-end edge of the display outline
    fp.append(fptext("user", "Hailege 2.8in TFT: screen faces up", x0 + 43, y0 + 25, "F.Fab", 1.5))
    fp.append([S("model"), Q("${KICAD9_3DMODEL_DIR}/Connector_PinSocket_2.54mm.3dshapes/"
                               "PinSocket_1x14_P2.54mm_Vertical.step"),
               [S("offset"), [S("xyz"), 0, 0, 0]], [S("scale"), [S("xyz"), 1, 1, 1]], [S("rotate"), [S("xyz"), 0, 0, 0]]])
    save_fp(fp, name)

    # --- HLK-LD2450 (delivered V1.1 board, 15 x 44 mm) via its 2x4 2.54 mm header, seen from the antenna
    # side (module on top, chip side and header facing the board). Header measured from the chip side:
    # 5V pin ~5 mm from the header-end edge and ~4 mm from the long edge; RX column one pitch nearer the end.
    # Pads: 1 5V, 2 RX, 3 3.3V, 4 TX, 5 PA9, 6 DP, 7 GND, 8 DM (odd = 5V column, even = RX column).
    name = "HLK-LD2450_Socket_2x4"
    fp = fp_header(name, "HLK-LD2450 24 GHz radar (15 x 44 mm, V1.1 board) plugged by its 2x4 2.54 mm header into a "
                         "2x4 female socket; antenna side faces away from the board. Outline origin = module corner.",
                   (22, 7.5))
    for r in range(4):
        y = 4.0 + r * 2.54
        fp.append(tpad(str(2 * r + 1), 5.0, y, "rect" if r == 0 else "circle", 1.7, 1.7))
        fp.append(tpad(str(2 * r + 2), 2.46, y, "circle", 1.7, 1.7))
    rect(fp, 0, 0, 44, 15, "F.Fab", 0.1)
    rect(fp, 0, 0, 44, 15, "F.CrtYd", 0.05)
    rect(fp, 1.0, 2.6, 6.4, 13.0, "F.SilkS", 0.16)
    fp.append(fptext("user", "LD2450: antenna side OUT", 22, 10.5, "F.Fab", 1.2))
    save_fp(fp, name)

    # --- INA219 breakout (blue Adafruit-style, ~26 x 23 mm), seen from the component side (header pins go
    # down into the board). Pins L->R: Vcc, Gnd, Scl, Sda, Vin-, Vin+. Outline estimated from a ruler photo.
    name = "INA219_Breakout_Socket_1x6"
    fp = fp_header(name, "INA219 breakout (Vcc Gnd Scl Sda Vin- Vin+) plugged by its 1x6 header into a 1x6 2.54 mm "
                         "female socket; outline ~26 x 23 mm estimated from photo.", (6.35, -10))
    for n in range(1, 7):
        fp.append(tpad(str(n), (n - 1) * 2.54, 0, "rect" if n == 1 else "oval", 1.5, 2.0))
    rect(fp, -6.65, -20.0, 19.35, 3.0, "F.Fab", 0.1)
    rect(fp, -6.65, -20.0, 19.35, 3.0, "F.CrtYd", 0.05)
    rect(fp, -1.27, -1.5, 13.97, 1.5, "F.SilkS", 0.16)
    fp.append(fptext("user", "INA219: components OUT", 6.35, -12, "F.Fab", 1.0))
    save_fp(fp, name)

    # --- Hi-Link LD2412 (11 x 28 mm) on a 1x3 + 1x4 pair of 2.54 mm female sockets, seen from the antenna side
    # (module on top, pins down). Positions from the seller's dimension drawing (28 Nov 2026, not yet measured on
    # the part): 3-pin end OUT/GND/+5V, 0.90 mm from the edge, OUT 2.96 mm from the top; 4-pin end TX/RX/G/3V3,
    # 0.90 mm from the edge, TX 1.69 mm from the top. Pads: 1 OUT, 2 GND, 3 +5V, 4 TX, 5 RX, 6 G, 7 3V3.
    name = "HLK-LD2412_Socket_1x3_1x4"
    fp = fp_header(name, "Hi-Link LD2412 24 GHz radar (11 x 28 mm) on a 1x3 and a 1x4 2.54 mm female socket; antenna "
                         "side faces away from the board. From the seller's dimension drawing: verify on the part.",
                   (14, 5.5))
    for i, y in enumerate((2.96, 5.50, 8.04)):
        fp.append(tpad(str(i + 1), 0.9, y, "rect" if i == 2 else "circle", 1.7, 1.7))
    for i, y in enumerate((1.69, 4.23, 6.77, 9.31)):
        fp.append(tpad(str(i + 4), 27.1, y, "rect" if i == 0 else "circle", 1.7, 1.7))
    rect(fp, 0, 0, 28, 11, "F.Fab", 0.1)
    rect(fp, 0, 0, 28, 11, "F.CrtYd", 0.05)
    rect(fp, -0.6, 1.5, 2.4, 9.5, "F.SilkS", 0.16)
    rect(fp, 25.6, 0.2, 28.6, 10.8, "F.SilkS", 0.16)
    fp.append(fptext("user", "LD2412: antenna side OUT", 14, 7.5, "F.Fab", 1.0))
    save_fp(fp, name)


# =================================================================== schematic
EXTRA = {"PULSE": os.path.join(LIBDIR, "PULSE.kicad_sym")}
ROOT_UUID = U("root")


class Sch:
    def __init__(self):
        self.items = []
        self.libsyms = {}
        self.pwr_n = 0

    def lib(self, lib_id):
        if lib_id not in self.libsyms:
            self.libsyms[lib_id] = get_symbol(lib_id, EXTRA)
        return self.libsyms[lib_id]

    def symbol(self, lib_id, ref, value, x, y, rot=0, fp="", fields=None, in_bom=True, hide_ref=False,
               dnp=False, value_at=None, hide_value=False):
        sym = self.lib(lib_id)
        pinlist = pins(sym)
        eps = [(p[0], p[1]) + pin_endpoint(p[3], p[4], p[5], x, y, rot) for p in pinlist]
        e = [S("symbol"), [S("lib_id"), Q(lib_id)], [S("at"), x, y, rot], [S("unit"), 1],
             [S("exclude_from_sim"), S("no")], [S("in_bom"), S("yes" if in_bom else "no")],
             [S("on_board"), S("yes")], [S("dnp"), S("yes" if dnp else "no")], [S("uuid"), U("sym", ref)]]
        outs = {o for *_, o in eps}
        ys = [pt[1] for _, _, pt, _ in eps] or [y]
        if value_at is not None:
            rpos, vpos, just = (x, y), value_at[:2], value_at[2]
        elif (-1, 0) in outs and (1, 0) in outs:
            top, bot = min(ys) - 3.81, max(ys) + 3.81
            if lib_id.startswith("PULSE:"):
                top, bot = y - 31.75, y + 31.75
            if (0, 1) in outs:          # a pin points down: stack both fields above
                rpos, vpos = (x, top - 2.54), (x, top)
            else:
                rpos, vpos = (x, top), (x, bot)
            just = None
        else:
            rpos, vpos, just = (x + 3.81, y - 1.27), (x + 3.81, y + 1.27), "left"
        props = [("Reference", ref, rpos, hide_ref, just), ("Value", value, vpos, hide_value, just),
                 ("Footprint", fp, (x, y), True, None), ("Datasheet", "", (x, y), True, None),
                 ("Description", "", (x, y), True, None)]
        for k, v in (fields or {}).items():
            props.append((k, v, (x, y), True, None))
        for k, v, (px, py), hide, j in props:
            fa = 90 if rot in (90, 270) else 0   # keep field text horizontal on rotated symbols
            e.append([S("property"), Q(k), Q(v), [S("at"), round(px, 2), round(py, 2), fa],
                      eff(1.27, justify=j, hide=hide)])
        for p in pinlist:
            e.append([S("pin"), Q(p[0]), [S("uuid"), U("pin", ref, p[0])]])
        e.append([S("instances"), [S("project"), Q(D.PROJECT),
                                   [S("path"), Q("/" + ROOT_UUID), [S("reference"), Q(ref)], [S("unit"), 1]]]])
        self.items.append(e)
        return eps

    def wire(self, a, b):
        self.items.append([S("wire"), [S("pts"), [S("xy"), a[0], a[1]], [S("xy"), b[0], b[1]]],
                           [S("stroke"), [S("width"), 0], [S("type"), S("default")]], [S("uuid"), U("w", a, b)]])

    def label(self, name, at, out):
        ang = {(-1, 0): 180, (1, 0): 0, (0, -1): 90, (0, 1): 270}[out]
        just = "right bottom" if ang in (180, 270) else "left bottom"
        self.items.append([S("label"), Q(name), [S("at"), at[0], at[1], ang], [S("fields_autoplaced"), S("yes")],
                           eff(1.27, justify=just), [S("uuid"), U("lbl", name, at)]])

    def power(self, net, at, out=(0, -1)):
        """Power symbol whose body points away from the pin (out = outward direction)."""
        self.pwr_n += 1
        ref = "#PWR%03d" % self.pwr_n
        gnd = net == "GND"
        # rotation (CCW deg) taking the symbol's natural body direction onto `out`
        rot = {True: {(0, 1): 0, (1, 0): 90, (0, -1): 180, (-1, 0): 270},
               False: {(0, -1): 0, (-1, 0): 90, (0, 1): 180, (1, 0): 270}}[gnd][out]
        d = 5.08
        if out[1] == 0:
            # horizontal pin: a global label carries the power net name (global labels join the
            # power symbol's global net of the same name), avoiding rotated power-symbol text
            ang = 180 if out[0] < 0 else 0
            self.items.append([S("global_label"), Q(net), [S("shape"), S("passive")],
                               [S("at"), at[0], at[1], ang], [S("fields_autoplaced"), S("yes")],
                               eff(1.27, justify="right" if ang == 180 else "left"),
                               [S("uuid"), U("glbl", net, at)],
                               [S("property"), Q("Intersheetrefs"), Q("${INTERSHEET_REFS}"),
                                [S("at"), at[0], at[1], 0], eff(1.27, hide=True)]])
            return
        vx, vy = at[0], at[1] + out[1] * (d + (0.6 if out[1] > 0 else 0))
        self.symbol(D.POWER_NETS[net], ref, net, at[0], at[1], rot, hide_ref=True, in_bom=False,
                    value_at=(vx, vy, None))

    def flag(self, at, key):
        self.pwr_n += 1
        self.symbol("power:PWR_FLAG", "#FLG%03d" % self.pwr_n, "PWR_FLAG", at[0], at[1], 0, hide_ref=True,
                    in_bom=False)

    def noconnect(self, at):
        self.items.append([S("no_connect"), [S("at"), at[0], at[1]], [S("uuid"), U("nc", at)]])

    def text(self, s, x, y, size=1.27, bold=False):
        self.items.append([S("text"), Q(s), [S("exclude_from_sim"), S("no")], [S("at"), x, y, 0],
                           eff(size, justify="left bottom", bold=bold), [S("uuid"), U("txt", s, x, y)]])

    def box(self, x1, y1, x2, y2, title):
        self.items.append([S("rectangle"), [S("start"), x1, y1], [S("end"), x2, y2],
                           [S("stroke"), [S("width"), 0.2], [S("type"), S("dash")]],
                           [S("fill"), [S("type"), S("none")]], [S("uuid"), U("box", title)]])
        self.text(title, x1 + 1.27, y1 + 3.81, 2.0, True)

    def dump(self, path):
        tb = [S("title_block"), [S("title"), Q("PULSE carrier PCB")], [S("date"), Q("2026-11-24")],
              [S("rev"), Q(D.REVISION)], [S("company"), Q("UCL CASA0016 - PULSE project")],
              [S("comment"), 1, Q("PRELIMINARY - NOT APPROVED FOR FABRICATION")],
              [S("comment"), 2, Q("See hardware/verification/hardware-verification.md for UNVERIFIED items")],
              [S("comment"), 3, Q("Generated by hardware/pcb/generator (KiCad 9.0); edit freely in KiCad afterwards")]]
        doc = [S("kicad_sch"), [S("version"), 20250114], [S("generator"), Q("eeschema")],
               [S("generator_version"), Q("9.0")], [S("uuid"), ROOT_UUID], [S("paper"), Q("A3")], tb,
               [S("lib_symbols")] + list(self.libsyms.values())]
        doc += self.items
        doc += [[S("sheet_instances"), [S("path"), Q("/"), [S("page"), Q("1")]]], [S("embedded_fonts"), S("no")]]
        with open(path, "w") as f:
            f.write(dumps(doc) + "\n")


def build_schematic():
    sch = Sch()
    STUB = 2.54
    nc_notes = []
    flags = {}
    for p in D.P:
        x, y, rot = p["sch"]
        fields = dict(p["fields"])
        if p["ref"].startswith("U1"):
            pass
        eps = sch.symbol(p["lib"], p["ref"], p["value"], x, y, rot, p["fp"], fields,
                         in_bom=not p["ref"].startswith(("H", "TP")))
        placed = []  # (net, out, end) of power stubs already given a symbol
        for num, name, (px, py), out in eps:
            net = p["pins"].get(num, "__missing__")
            if net == "__missing__":
                raise SystemExit("%s pin %s unassigned" % (p["ref"], num))
            if net is None:
                sch.noconnect((px, py))
                continue
            end = (round(px + out[0] * STUB, 2), round(py + out[1] * STUB, 2))
            sch.wire((px, py), end)
            if net in D.POWER_NETS:
                # join to an adjacent stub of the same net instead of drawing a second symbol
                buddy = None
                for n2, o2, e2 in placed:
                    if n2 == net and o2 == out and abs(e2[0] - end[0]) + abs(e2[1] - end[1]) <= 2.55:
                        buddy = e2
                if buddy:
                    sch.wire(buddy, end)
                else:
                    sch.power(net, end, out)
                placed.append((net, out, end))
            else:
                sch.label(net, end, out)
    # power flags: GND (only power_in pins + supply symbols) and nets fed purely by passive parts
    fx = 345.44
    for i, net in enumerate(["GND"]):
        x0, y0 = fx + i * 20.32, 40.64
        sch.flag((x0, y0), net)
        end = (x0, y0 + 5.08)
        sch.wire((x0, y0), end)
        if net in D.POWER_NETS:
            sch.power(net, end, (0, 1))
        else:
            sch.label(net, end, (0, 1))
    # block frames and notes
    sch.box(25.4, 25.4, 165.1, 200.66, "MCU - ESP32-S3-DevKitC-1 (plugs in, back of board)")
    sch.box(185.42, 25.4, 405.13, 69.85, "5 V RAIL (from the DevKit 5V pin, USB powered)")
    sch.box(185.42, 69.85, 353.06, 105.41, "INA219 CURRENT MONITOR (breakout plugs in) + I2C")
    sch.box(185.42, 110.49, 304.8, 205.74, "24 GHz RADAR MODULES (plug in, back of board)")
    sch.box(306.07, 110.49, 405.13, 205.74, "2.8in ILI9341 TFT + TOUCH (plugs in, front)")
    sch.box(25.4, 205.74, 165.1, 281.94, "USER BUTTONS (active low, RC debounced)")
    sch.box(185.42, 210.82, 405.13, 274.32, "EXPANSION, TEST POINTS, MOUNTING")
    notes = [
        "Design notes (v0.2 PRELIMINARY, plug-in):",
        "1. +5V comes from the DevKit 5V pin (USB powered; IN-OUT jumper bridged, 4.83 V measured).",
        "   The INA219 sits high-side between +5V and +5V_MEAS, so it measures radar + display current.",
        "   JP1 bypasses it: fit a link ONLY when the INA219 is unplugged. Per-module current: unplug the others.",
        "2. All module logic is 3.3 V (LD2412/LD2450 UART 3.3 V; red ILI9341 module I/O 3.3 V, VCC 5 V via its own LDO).",
        "3. GPIO0/3/45/46 (strapping), 19/20 (USB), 35-37 (octal PSRAM), 38/48 (RGB LED), 43/44 (console) unused.",
        "4. No external power input in v0.2: never feed 5 V into the board while USB is connected.",
        "5. J4 (LD2412) is a PLACEHOLDER until the module arrives and its pins are checked.",
    ]
    yy = 172.72
    for i, n in enumerate(notes):
        sch.text(n, 27.94, yy + i * 3.3, 1.1, bold=(i == 0))
    sch.dump(os.path.join(PRJDIR, D.PROJECT + ".kicad_sch"))


# =================================================================== project / tables / rules
def write_tables():
    with open(os.path.join(PRJDIR, "sym-lib-table"), "w") as f:
        f.write('(sym_lib_table\n\t(version 7)\n\t(lib (name "PULSE")(type "KiCad")'
                '(uri "${KIPRJMOD}/../../libraries/PULSE.kicad_sym")(options "")'
                '(descr "PULSE project symbols"))\n)\n')
    with open(os.path.join(PRJDIR, "fp-lib-table"), "w") as f:
        f.write('(fp_lib_table\n\t(version 7)\n\t(lib (name "PULSE")(type "KiCad")'
                '(uri "${KIPRJMOD}/../../libraries/PULSE.pretty")(options "")'
                '(descr "PULSE project footprints"))\n)\n')


DRU = """(version 1)
# Conservative manufacturing baseline for UK quick-turn 2-layer fabs (Daleba, Wrekin, GSPK; PCB Train
# compatible). Every rule is at or above the strictest published limit we have seen (PCB Train:
# track/gap 0.2 mm, drill 0.5-6.5 mm, all holes plated, no internal cut-outs, 2.0 mm router).
# Project preferences (stricter): track >= 0.3, clearance >= 0.3, drill >= 0.6.

(rule "Min drill (preferred 0.6)"
\t(constraint hole_size (min 0.6mm) (max 6.5mm)))

(rule "Min track (preferred 0.3)"
\t(constraint track_width (min 0.3mm)))

(rule "Copper clearance (preferred 0.3)"
\t(condition "A.Type != 'Zone' && B.Type != 'Zone'")
\t(constraint clearance (min 0.3mm)))

(rule "Zone clearance"
\t(condition "A.Type == 'Zone' || B.Type == 'Zone'")
\t(constraint clearance (min 0.4mm)))

(rule "Copper to board edge (2.0 mm router, single pass)"
\t(constraint edge_clearance (min 0.5mm)))

(rule "Annular ring"
\t(constraint annular_width (min 0.25mm)))

(rule "Hole to hole"
\t(constraint hole_to_hole (min 0.5mm)))

(rule "Power tracks"
\t# nominal 0.6 mm (net class), never narrower than 0.5 mm: >1 A at 10 C rise on 1 oz outer copper
\t# (IPC-2221) against an expected peripheral load of ~0.4 A
\t(condition "A.NetClass == 'Power'")
\t(constraint track_width (min 0.5mm)))
"""


def write_project():
    pro = {
        "board": {
            "design_settings": {
                "defaults": {"board_outline_line_width": 0.1, "copper_line_width": 0.2,
                             "copper_text_size_h": 1.5, "copper_text_size_v": 1.5, "copper_text_thickness": 0.3,
                             "silk_line_width": 0.16, "silk_text_size_h": 1.0, "silk_text_size_v": 1.0,
                             "silk_text_thickness": 0.18},
                "rules": {"min_clearance": 0.3, "min_track_width": 0.3, "min_through_hole_diameter": 0.6,
                          "min_via_diameter": 1.2, "min_via_annular_width": 0.25, "min_hole_to_hole": 0.5,
                          "min_copper_edge_clearance": 0.5, "min_hole_clearance": 0.3,
                          "min_silk_clearance": 0.0, "min_text_height": 1.0, "min_text_thickness": 0.16,
                          "min_microvia_diameter": 0.2, "min_microvia_drill": 0.1, "allow_microvias": False,
                          "allow_blind_buried_vias": False, "solder_mask_to_copper_clearance": 0.0},
                "track_widths": [0.0, 0.3, 0.4, 0.6, 0.8, 1.0],
                "via_dimensions": [{"diameter": 0.0, "drill": 0.0}, {"diameter": 1.2, "drill": 0.6}],
            },
        },
        "boards": [],
        "meta": {"filename": D.PROJECT + ".kicad_pro", "version": 3},
        "net_settings": {
            "classes": [
                {"name": "Default", "clearance": 0.3, "track_width": 0.3, "via_diameter": 1.2, "via_drill": 0.6,
                 "microvia_diameter": 0.3, "microvia_drill": 0.1, "diff_pair_gap": 0.25, "diff_pair_width": 0.3,
                 "diff_pair_via_gap": 0.25, "wire_width": 6, "bus_width": 12, "line_style": 0,
                 "schematic_color": "rgba(0, 0, 0, 0.000)", "pcb_color": "rgba(0, 0, 0, 0.000)", "priority": 2147483647},
                {"name": "Power", "clearance": 0.3, "track_width": 0.6, "via_diameter": 1.4, "via_drill": 0.7,
                 "microvia_diameter": 0.3, "microvia_drill": 0.1, "diff_pair_gap": 0.25, "diff_pair_width": 0.3,
                 "diff_pair_via_gap": 0.25, "wire_width": 6, "bus_width": 12, "line_style": 0,
                 "schematic_color": "rgba(194, 0, 0, 1.000)", "pcb_color": "rgba(0, 0, 0, 0.000)", "priority": 0},
                {"name": "3V3", "clearance": 0.3, "track_width": 0.5, "via_diameter": 1.2, "via_drill": 0.6,
                 "microvia_diameter": 0.3, "microvia_drill": 0.1, "diff_pair_gap": 0.25, "diff_pair_width": 0.3,
                 "diff_pair_via_gap": 0.25, "wire_width": 6, "bus_width": 12, "line_style": 0,
                 "schematic_color": "rgba(0, 120, 200, 1.000)", "pcb_color": "rgba(0, 0, 0, 0.000)", "priority": 1},
            ],
            "meta": {"version": 4},
            "net_colors": None,
            "netclass_assignments": None,
            "netclass_patterns": [{"netclass": "Power", "pattern": D.knet(n)} for n in D.NETCLASS_POWER]
            + [{"netclass": "3V3", "pattern": D.knet(n)} for n in D.NETCLASS_3V3],
        },
        "pcbnew": {"last_paths": {}, "page_layout_descr_file": ""},
        "schematic": {"legacy_lib_dir": "", "legacy_lib_list": []},
        "sheets": [[str(ROOT_UUID), "Root"]],
        "text_variables": {"REVISION": D.REVISION},
    }
    with open(os.path.join(PRJDIR, D.PROJECT + ".kicad_pro"), "w") as f:
        json.dump(pro, f, indent=2)
    with open(os.path.join(PRJDIR, D.PROJECT + ".kicad_dru"), "w") as f:
        f.write(DRU)


if __name__ == "__main__":
    write_symbol_lib()
    write_devkit_footprint()
    write_module_footprints()
    write_tables()
    write_project()
    build_schematic()
    print("project written to", PRJDIR)

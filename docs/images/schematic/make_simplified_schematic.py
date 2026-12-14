# Draws the simplified PULSE schematic (SVG) from the carrier PCB v0.2 netlist as built.
# Signals are drawn as wires; power and ground are drawn as labelled rail tags, as in a normal schematic.
# Run: python3 make_simplified_schematic.py && rsvg-convert -z 2 pulse_simplified_schematic.svg -o pulse_simplified_schematic.png
W, H = 1600, 1220
FONT = "Inter, DejaVu Sans, Arial, sans-serif"
C = dict(uart="#1f6fd1", spi="#178a4c", i2c="#7a3fc4", btn="#444a55", p5="#c62828", p5m="#e06a00", p33="#c2185b",
         gnd="#111111", box="#ffffff", edge="#2b2f36", text="#1b1e23", dim="#5d636e", esp="#eef2f7", mod="#fbfaf7")
out = []


def t(x, y, s, size=15, anchor="start", weight=400, col=None, italic=False):
    st = ' font-style="italic"' if italic else ""
    out.append(f'<text x="{x}" y="{y}" font-family="{FONT}" font-size="{size}" font-weight="{weight}" '
               f'text-anchor="{anchor}" fill="{col or C["text"]}"{st}>{s}</text>')


def box(x, y, w, h, title, sub="", fill=None):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{fill or C["mod"]}" stroke="{C["edge"]}" stroke-width="2"/>')
    t(x + w / 2, y + 26, title, 18, "middle", 700)
    if sub:
        t(x + w / 2, y + 45, sub, 12.5, "middle", 400, C["dim"])


def wire(x1, y, x2, col, label="", arrow=None):
    out.append(f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="{col}" stroke-width="2.4"/>')
    if arrow:   # arrow head at x = arrow (direction of data)
        d = 1 if arrow > (x1 + x2) / 2 else -1
        ax = arrow
        out.append(f'<path d="M{ax},{y} l{-10 * d},-5 l0,10 z" fill="{col}"/>')
    for x in (x1, x2):
        out.append(f'<circle cx="{x}" cy="{y}" r="3.2" fill="{col}"/>')
    if label:
        t((x1 + x2) / 2, y - 6, label, 12, "middle", 600, col)


def rail(x, y, name, col, side):
    """Power/ground tag at a module pin. side = -1 tag to the left of x, +1 to the right."""
    L = 18
    x2 = x + side * L
    out.append(f'<line x1="{x}" y1="{y}" x2="{x2}" y2="{y}" stroke="{col}" stroke-width="2.4"/>')
    if name == "GND":
        gx = x2 + side * 2
        out.append(f'<line x1="{gx}" y1="{y - 8}" x2="{gx}" y2="{y + 8}" stroke="{col}" stroke-width="2.4"/>')
        out.append(f'<line x1="{gx + side * 4}" y1="{y - 5}" x2="{gx + side * 4}" y2="{y + 5}" stroke="{col}" stroke-width="2.4"/>')
        out.append(f'<line x1="{gx + side * 8}" y1="{y - 2}" x2="{gx + side * 8}" y2="{y + 2}" stroke="{col}" stroke-width="2.4"/>')
        t(gx + side * 14, y + 5, "GND", 12.5, "end" if side < 0 else "start", 700, col)
    else:
        w = len(name) * 8.2 + 14
        rx = x2 - w if side < 0 else x2
        out.append(f'<rect x="{rx}" y="{y - 10}" width="{w}" height="20" rx="10" fill="white" stroke="{col}" stroke-width="2"/>')
        t(rx + w / 2, y + 4.5, name, 12, "middle", 700, col)


def pin(x, y, name, side):
    """pin name written inside a module box next to its edge (side = edge the pin is on: -1 left, +1 right)."""
    t(x - side * 8, y + 4.5, name, 13.5, "end" if side > 0 else "start", 500)


# ------------------------------------------------------------------ title
t(40, 46, "PULSE: simplified schematic", 28, weight=700)
t(40, 72, "Carrier PCB v0.2 as built. Signals are drawn as wires; power and ground as labelled rails. "
          "Full KiCad schematic: pulse_carrier_v0.2_schematic.png", 14, col=C["dim"])

# ------------------------------------------------------------------ ESP32 in the middle
EX0, EX1, EY0, EY1 = 640, 940, 110, 860
box(EX0, EY0, EX1 - EX0, EY1 - EY0, "ESP32-S3 DevKitC-1", "N16R8 (Diymore), plugs into the back", C["esp"])
for k, line_ in enumerate(["microcontroller,", "Wi-Fi access point and", "web server for the", "phone viewer"]):
    t((EX0 + EX1) / 2, 572 + 18 * k, line_, 13, "middle", col=C["dim"])

# ------------------------------------------------------------------ display (left, top)
DX0, DX1 = 150, 430
rows_d = [("CS", "GPIO10", C["spi"], None), ("RESET", "GPIO14", C["spi"], None), ("DC", "GPIO9", C["spi"], None),
          ("SDI (MOSI) + T_DIN", "GPIO11", C["spi"], None), ("SCK + T_CLK", "GPIO12", C["spi"], None),
          ("T_DO (touch MISO)", "GPIO13", C["spi"], None), ("T_CS (touch)", "GPIO47", C["spi"], None),
          ("T_IRQ (touch)", "GPIO39", C["spi"], None)]
y0 = 190
box(DX0, 120, DX1 - DX0, 60 + 34 * len(rows_d) + 70, "2.8\" ILI9341 display", "Hailege, XPT2046 touch; front, J6")
for i, (pn, g, col, _) in enumerate(rows_d):
    y = y0 + 34 * i
    pin(DX1, y, pn, +1)
    wire(DX1, y, EX0, col, g)
    pin(EX0, y, g, -1)
yb = y0 + 34 * len(rows_d) + 4
rail(DX0, yb - 20, "+5V_MEAS", C["p5m"], -1); t(DX0 + 8, yb - 15, "VCC", 13.5, weight=500)
rail(DX0, yb + 6, "GND", C["gnd"], -1); t(DX0 + 8, yb + 11, "GND", 13.5, weight=500)
rail(DX0, yb + 32, "3V3 (JP5 1-2)", C["p33"], -1); t(DX0 + 8, yb + 37, "LED (backlight)", 13.5, weight=500)
t((DX0 + DX1) / 2, 120 + 60 + 34 * len(rows_d) + 92, "SDO (MISO) not connected: JP6 left open", 12, "middle", col=C["dim"], italic=True)

# ------------------------------------------------------------------ buttons (left, bottom)
BY0 = 660
box(DX0, BY0 - 50, DX1 - DX0, 230, "Buttons", "on the front; to GND when pressed")
for i, (lab, g) in enumerate([("FAR (UP)", "GPIO4"), ("NEAR (DOWN)", "GPIO5"), ("PAGE (SELECT)", "GPIO6"), ("ACTION = CLEAR (BACK)", "GPIO7")]):
    y = BY0 + 34 * i + 20
    # switch symbol near the left edge, to GND
    sx = DX0 + 16
    out.append(f'<line x1="{DX0}" y1="{y}" x2="{sx + 14}" y2="{y}" stroke="{C["btn"]}" stroke-width="2.4"/>')
    out.append(f'<line x1="{sx + 14}" y1="{y}" x2="{sx + 34}" y2="{y - 9}" stroke="{C["btn"]}" stroke-width="2.4"/>')
    out.append(f'<line x1="{sx + 36}" y1="{y}" x2="{sx + 50}" y2="{y}" stroke="{C["btn"]}" stroke-width="2.4"/>')
    out.append(f'<line x1="{sx + 50}" y1="{y}" x2="{DX1}" y2="{y}" stroke="{C["btn"]}" stroke-width="2.4"/>')
    t(sx + 60, y - 6, lab, 12.5, weight=500)
    rail(DX0, y, "GND", C["gnd"], -1)
    wire(DX1, y, EX0, C["btn"], g)
    pin(EX0, y, g, -1)
t((DX0 + DX1) / 2, BY0 + 168, "internal pull-ups; R1-R4, C10-C13 not fitted", 11.5, "middle", col=C["dim"], italic=True)

# ------------------------------------------------------------------ right side modules
RX0, RX1 = 1150, 1430


def module(y_top, title, sub, sig, pw, note=""):
    h = 60 + 34 * len(sig) + 30 * len(pw) + (26 if note else 6)
    box(RX0, y_top, RX1 - RX0, h, title, sub)
    for i, (pn, g, col, arrow_to_esp) in enumerate(sig):
        y = y_top + 80 + 34 * i
        pin(RX0, y, pn, -1)
        wire(EX1, y, RX0, col, g, arrow=(EX1 + 4) if arrow_to_esp is True else (RX0 - 4) if arrow_to_esp is False else None)
        pin(EX1, y, g, +1)
    for j, (pn, rn, col) in enumerate(pw):
        y = y_top + 80 + 34 * len(sig) + 30 * j - 4
        t(RX1 - 8, y + 4.5, pn, 13.5, "end", 500)
        rail(RX1, y, rn, col, +1)
    if note:
        t((RX0 + RX1) / 2, y_top + h - 10, note, 11.5, "middle", col=C["dim"], italic=True)
    return y_top + h


yy = module(120, "HLK-LD2450 radar", "24 GHz, tracks up to 3 people (x, y, speed)",
            [("TX", "GPIO16 (RX)", C["uart"], True), ("RX", "GPIO15 (TX)", C["uart"], False)],
            [("5V", "+5V_MEAS", C["p5m"]), ("GND", "GND", C["gnd"])],
            "own cable to J5 holes 1, 2, 4, 7; 256000 baud")
yy = module(yy + 30, "HLK-LD2412 radar", "24 GHz, presence: moving / still + distance",
            [("TX", "GPIO18 (RX)", C["uart"], True), ("RX", "GPIO17 (TX)", C["uart"], False), ("OUT", "GPIO8", C["uart"], True)],
            [("+5V", "+5V_MEAS", C["p5m"]), ("GND", "GND", C["gnd"])],
            "plugs into J4; baud found automatically")
yy = module(yy + 30, "INA219 power monitor", "measures current to both radars + display",
            [("SDA", "GPIO41 (SDA)", C["i2c"], None), ("SCL", "GPIO42 (SCL)", C["i2c"], None)],
            [("Vcc", "3V3", C["p33"]), ("GND", "GND", C["gnd"]), ("Vin+", "+5V", C["p5"]), ("Vin-", "+5V_MEAS", C["p5m"])],
            "plugs into J2; R5, R6 not fitted")

# ESP32 power pins (bottom of the box)
for i, (pn, rn, col) in enumerate([("5V", "+5V", C["p5"]), ("3V3", "3V3", C["p33"]), ("GND", "GND", C["gnd"])]):
    x = EX0 + 70 + 80 * i
    out.append(f'<line x1="{x}" y1="{EY1}" x2="{x}" y2="{EY1 + 22}" stroke="{col}" stroke-width="2.4"/>')
    t(x, EY1 - 10, pn, 13.5, "middle", 500)
    if rn == "GND":
        for k, w in enumerate((16, 10, 4)):
            out.append(f'<line x1="{x - w / 2}" y1="{EY1 + 24 + 4 * k}" x2="{x + w / 2}" y2="{EY1 + 24 + 4 * k}" stroke="{col}" stroke-width="2.4"/>')
    else:
        w = len(rn) * 8.2 + 14
        out.append(f'<rect x="{x - w / 2}" y="{EY1 + 22}" width="{w}" height="20" rx="10" fill="white" stroke="{col}" stroke-width="2"/>')
        t(x, EY1 + 36.5, rn, 12, "middle", 700, col)

# ------------------------------------------------------------------ power path strip
PY = 1000
t(40, PY - 34, "Power path", 18, weight=700)
steps = [("USB power bank", "97 x 64 x 10.5 mm", C["edge"]), ("USB-C cable", "into the ESP32", C["edge"]),
         ("ESP32 5V pin", "net +5V (IN-OUT jumper bridged)", C["p5"]), ("INA219 shunt", "Vin+ to Vin- (0.1 ohm)", C["p5"]),
         ("+5V_MEAS", "LD2450, LD2412, display", C["p5m"])]
bx = 40
for i, (a, b, col) in enumerate(steps):
    w = 250
    out.append(f'<rect x="{bx}" y="{PY}" width="{w}" height="62" rx="8" fill="white" stroke="{col}" stroke-width="2.2"/>')
    t(bx + w / 2, PY + 26, a, 15.5, "middle", 700, col)
    t(bx + w / 2, PY + 46, b, 12.5, "middle", col=C["dim"])
    if i < len(steps) - 1:
        out.append(f'<line x1="{bx + w}" y1="{PY + 31}" x2="{bx + w + 52}" y2="{PY + 31}" stroke="{C["p5"]}" stroke-width="2.4"/>')
        out.append(f'<path d="M{bx + w + 60},{PY + 31} l-11,-6 l0,12 z" fill="{C["p5"]}"/>')
    bx += w + 62
t(40, PY + 100, "The ESP32's own regulator makes 3V3 for its logic, the INA219 and the display backlight. "
               "Bulk capacitors: C1 47 uF on +5V; C6, C8 22 uF on +5V_MEAS. JP1 bypasses the INA219 when it is unplugged.", 13, col=C["dim"])

# legend
lx, ly = 40, 1150
t(lx, ly + 13, "Key", 16, weight=700)
for i, (n, col) in enumerate([("UART (radars)", C["uart"]), ("SPI (display, touch)", C["spi"]), ("I2C (INA219)", C["i2c"]),
                              ("Buttons", C["btn"]), ("+5V / +5V_MEAS / 3V3", C["p5m"])]):
    x = lx + 70 + 230 * i
    out.append(f'<line x1="{x}" y1="{ly + 8}" x2="{x + 34}" y2="{ly + 8}" stroke="{col}" stroke-width="3"/>')
    t(x + 44, ly + 12.5, n, 13)
t(lx + 70 + 230 * 5, ly + 12.5, "arrow = direction of data", 13, col=C["dim"])

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
       f'<rect width="{W}" height="{H}" fill="#ffffff"/>' + "".join(out) + "</svg>")
open("pulse_simplified_schematic.svg", "w").write(svg)
print("written pulse_simplified_schematic.svg")

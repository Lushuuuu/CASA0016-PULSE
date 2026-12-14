"""PULSE carrier PCB v0.2 (plug-in) — single source of truth for parts, nets and placement.

Every pin assignment here is traceable to hardware/verification/hardware-verification.md.
Coordinates: schematic in mm on an A3 sheet (1.27 mm grid); PCB in mm relative to the
board's top-left corner (KiCad y axis points down).
"""

PROJECT = "pulse_carrier"
REVISION = "v0.2-PRELIM"

# ---------------------------------------------------------------- footprints
FP = {
    "devkit": "PULSE:ESP32-S3-DevKitC-1_Socket_25.4mm",
    "tft": "PULSE:Hailege_TFT2.8_ILI9341_Socket",
    "ld2450": "PULSE:HLK-LD2450_Socket_2x4",
    "ina219": "PULSE:INA219_Breakout_Socket_1x6",
    "ld2412": "PULSE:HLK-LD2412_Socket_1x3_1x4",
    "xh2": "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical",
    "xh4": "Connector_JST:JST_XH_B4B-XH-A_1x04_P2.50mm_Vertical",
    "xh5": "Connector_JST:JST_XH_B5B-XH-A_1x05_P2.50mm_Vertical",
    "h2": "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical",
    "h3": "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical",
    "h4": "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical",
    "h6": "Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical",
    "h5": "Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical",
    "h14": "Connector_PinHeader_2.54mm:PinHeader_1x14_P2.54mm_Vertical",
    "R": "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal",
    "C": "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm",
    "CP": "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm",
    "D": "Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal",
    "slide": "Button_Switch_THT:SW_Slide_SPDT_Straight_CK_OS102011MS2Q",
    "push": "Button_Switch_THT:SW_PUSH_6mm",
    "tp": "TestPoint:TestPoint_THTPad_D2.0mm_Drill1.0mm",
    "mh": "MountingHole:MountingHole_3.2mm_M3_Pad",
}

# ---------------------------------------------------------------- DevKit pin map
# J1 (pins 1-22) and J3 (pins 23-44 = J3.1-J3.22), names per Espressif user guide v1.1.
DEVKIT_PINS = [
    # num, name, electrical type, net (None = deliberately unconnected), reason
    ("1", "3V3", "power_out", "+3V3", ""),
    ("2", "3V3", "passive", "+3V3", ""),
    ("3", "RST", "input", None, "EN: reset button on DevKit"),
    ("4", "GPIO4", "bidirectional", "BTN_UP", ""),
    ("5", "GPIO5", "bidirectional", "BTN_DOWN", ""),
    ("6", "GPIO6", "bidirectional", "BTN_SELECT", ""),
    ("7", "GPIO7", "bidirectional", "BTN_BACK", ""),
    ("8", "GPIO15", "bidirectional", "ESP_TX_LD2450", ""),
    ("9", "GPIO16", "bidirectional", "ESP_RX_LD2450", ""),
    ("10", "GPIO17", "bidirectional", "ESP_TX_LD2412", ""),
    ("11", "GPIO18", "bidirectional", "ESP_RX_LD2412", ""),
    ("12", "GPIO8", "bidirectional", "LD2412_OUT", ""),
    ("13", "GPIO3", "bidirectional", None, "strapping pin (JTAG source)"),
    ("14", "GPIO46", "bidirectional", None, "strapping pin (ROM log / boot)"),
    ("15", "GPIO9", "bidirectional", "TFT_DC", ""),
    ("16", "GPIO10", "bidirectional", "TFT_CS", ""),
    ("17", "GPIO11", "bidirectional", "SPI_MOSI", ""),
    ("18", "GPIO12", "bidirectional", "SPI_SCK", ""),
    ("19", "GPIO13", "bidirectional", "SPI_MISO", ""),
    ("20", "GPIO14", "bidirectional", "TFT_RST", ""),
    ("21", "5V", "power_out", "+5V", ""),
    ("22", "GND", "power_in", "GND", ""),
    ("23", "GND", "power_in", "GND", ""),
    ("24", "GPIO43/TX", "bidirectional", None, "UART0 console via USB-UART bridge"),
    ("25", "GPIO44/RX", "bidirectional", None, "UART0 console via USB-UART bridge"),
    ("26", "GPIO1", "bidirectional", "EXP_IO1", "spare on J8 (ADC1_CH0, usable with Wi-Fi on)"),
    ("27", "GPIO2", "bidirectional", "EXP_IO2", "spare on J8 (ADC1_CH1)"),
    ("28", "GPIO42", "bidirectional", "I2C_SCL", ""),
    ("29", "GPIO41", "bidirectional", "I2C_SDA", ""),
    ("30", "GPIO40", "bidirectional", "TFT_BL_PWM", "via JP5 to display LED pin"),
    ("31", "GPIO39", "bidirectional", "TOUCH_IRQ", "XPT2046 T_IRQ"),
    ("32", "GPIO38", "bidirectional", None, "RGB LED on DevKitC-1 v1.1"),
    ("33", "GPIO37", "bidirectional", None, "octal PSRAM (N8R8) - unusable"),
    ("34", "GPIO36", "bidirectional", None, "octal PSRAM (N8R8) - unusable"),
    ("35", "GPIO35", "bidirectional", None, "octal PSRAM (N8R8) - unusable"),
    ("36", "GPIO0", "bidirectional", None, "BOOT strapping pin / BOOT button"),
    ("37", "GPIO45", "bidirectional", None, "strapping pin (VDD_SPI)"),
    ("38", "GPIO48", "bidirectional", None, "RGB LED on DevKitC-1 v1.0"),
    ("39", "GPIO47", "bidirectional", "TOUCH_CS", "XPT2046 T_CS"),
    ("40", "GPIO21", "bidirectional", None, "spare (display SD not connected in v0.2)"),
    ("41", "GPIO20/USB_D+", "bidirectional", None, "native USB D+"),
    ("42", "GPIO19/USB_D-", "bidirectional", None, "native USB D-"),
    ("43", "GND", "power_in", "GND", ""),
    ("44", "GND", "power_in", "GND", ""),
]

# ---------------------------------------------------------------- parts
# ref, lib_id, value, footprint, sch(x,y,rot), pcb(x,y,rot), {pin: net}, extra fields
P = []


def part(ref, lib, value, fp, sch, pcb, pins, **fields):
    P.append(dict(ref=ref, lib=lib, value=value, fp=FP.get(fp, fp), sch=sch, pcb=pcb,
                  pins=pins, fields=fields))


U1PINS = {n: net for n, _, _, net, _ in DEVKIT_PINS}
part("U1", "PULSE:ESP32-S3-DevKitC-1", "ESP32-S3-DevKitC-1 N16R8 (Diymore)", "devkit",
     (90.17, 129.54, 0), None, U1PINS,
     MPN="Diymore ESP32-S3-DevKitC-1 N16R8 (WROOM-1-N16R8), soldered pins, on 2x 1x22 female sockets",
     Verification="DevKitC-1 copy: pinout, orientation and row spacing to be checked on the delivered board")

# --- 5 V rail and INA219 current monitor (breakout plugs into a 1x6 socket on the back) -------
part("C1", "Device:C_Polarized", "47uF 16V", "CP", (317.5, 49.53, 0), None, {"1": "+5V", "2": "GND"})
part("C2", "Device:C", "100nF", "C", (332.74, 49.53, 0), None, {"1": "+5V", "2": "GND"})
part("J2", "Connector_Generic:Conn_01x06", "INA219 breakout", "ina219", (204.47, 87.63, 0), None,
     {"1": "+3V3", "2": "GND", "3": "I2C_SCL", "4": "I2C_SDA", "5": "+5V_MEAS", "6": "+5V"},
     Note="Plug-in: Vcc Gnd Scl Sda Vin- Vin+ (labels read on the delivered breakout, 27 Nov 2026)")
part("JP1", "Jumper:Jumper_2_Open", "SHUNT BYPASS", "h2", (294.64, 87.63, 0), None,
     {"1": "+5V", "2": "+5V_MEAS"}, Note="Fit a link ONLY when the INA219 is not plugged in")
part("R5", "Device:R", "4k7", "R", (317.5, 85.09, 0), None, {"1": "+3V3", "2": "I2C_SDA"})
part("R6", "Device:R", "4k7", "R", (330.2, 85.09, 0), None, {"1": "+3V3", "2": "I2C_SCL"})
part("C14", "Device:C", "100nF", "C", (342.9, 85.09, 0), None, {"1": "+3V3", "2": "GND"})

# --- radar LD2412 (1x3 + 1x4 sockets from the seller drawing; check on the part when it arrives) ---
part("C5", "Device:C", "100nF", "C", (248.92, 143.51, 0), None, {"1": "+5V_MEAS", "2": "GND"})
part("J4", "Connector_Generic:Conn_01x07", "HLK-LD2412", "ld2412", (289.56, 140.97, 0), None,
     {"1": "LD2412_OUT", "2": "GND", "3": "+5V_MEAS", "4": "ESP_RX_LD2412", "5": "ESP_TX_LD2412", "6": None, "7": None},
     Note="Module pins: 1 OUT, 2 GND, 3 +5V, 4 TX, 5 RX, 6 G (NC), 7 3V3 (NC: never power both 5V and 3V3)")

# --- radar LD2450 (plugs in by its 2x4 header; continuity to its socket verified 27 Nov 2026) ----
part("C6", "Device:C_Polarized", "22uF 25V", "CP", (233.68, 184.15, 0), None, {"1": "+5V_MEAS", "2": "GND"})
part("C7", "Device:C", "100nF", "C", (248.92, 184.15, 0), None, {"1": "+5V_MEAS", "2": "GND"})
part("J5", "Connector_Generic:Conn_02x04_Odd_Even", "HLK-LD2450", "ld2450", (289.56, 181.61, 0), None,
     {"1": "+5V_MEAS", "2": "ESP_TX_LD2450", "3": None, "4": "ESP_RX_LD2450", "5": None, "6": None,
      "7": "GND", "8": None},
     Note="Module 2x4 header: 1 5V, 2 RX, 3 3.3V (NC), 4 TX, 5 PA9 (NC), 6 DP (NC), 7 GND, 8 DM (NC)")

# --- display: Hailege 2.8in ILI9341 red module plugs into a 1x14 socket on the front -------------
part("C8", "Device:C_Polarized", "22uF 25V", "CP", (340.36, 132.08, 0), None, {"1": "+5V_MEAS", "2": "GND"})
part("C9", "Device:C", "100nF", "C", (350.52, 132.08, 0), None, {"1": "+5V_MEAS", "2": "GND"})
part("J6", "Connector_Generic:Conn_01x14", "Hailege 2.8in TFT", "tft", (383.54, 146.05, 0), None,
     {"1": "+5V_MEAS", "2": "GND", "3": "TFT_CS", "4": "TFT_RST", "5": "TFT_DC", "6": "SPI_MOSI",
      "7": "SPI_SCK", "8": "TFT_LED", "9": "TFT_MISO", "10": "SPI_SCK", "11": "TOUCH_CS",
      "12": "SPI_MOSI", "13": "SPI_MISO", "14": "TOUCH_IRQ"},
     Note="Header order verified on the delivered module silkscreen (27 Nov 2026)")
part("JP5", "Jumper:Jumper_3_Open", "BL SELECT", "h3", (332.74, 167.64, 0), None,
     {"1": "+3V3", "2": "TFT_LED", "3": "TFT_BL_PWM"}, Note="1-2 always on (default), 2-3 GPIO40 PWM")
part("JP6", "Jumper:Jumper_2_Open", "TFT MISO", "h2", (332.74, 190.5, 0), None,
     {"1": "TFT_MISO", "2": "SPI_MISO"},
     Note="Leave OPEN by default: these modules' ILI9341 SDO can disturb touch on the shared MISO")

# --- user buttons -------------------------------------------------------------------
for i, (net, gpio) in enumerate([("BTN_UP", 4), ("BTN_DOWN", 5), ("BTN_SELECT", 6), ("BTN_BACK", 7)]):
    sx = 50.8 + i * 33.02
    part("R%d" % (i + 1), "Device:R", "10k", "R", (sx, 228.6, 0), None, {"1": "+3V3", "2": net})
    part("C%d" % (10 + i), "Device:C", "100nF", "C", (sx + 12.7, 243.84, 0), None, {"1": net, "2": "GND"})
    part("SW%d" % (i + 1), "Switch:SW_Push", net.replace("BTN_", ""), "push", (sx, 259.08, 90), None,
         {"1": net, "2": "GND"}, Note="GPIO%d, active low" % gpio)

# --- expansion & test points -----------------------------------------------------------
part("J8", "Connector_Generic:Conn_01x06", "EXPANSION", "h6", (243.84, 236.22, 0), None,
     {"1": "GND", "2": "+3V3", "3": "I2C_SDA", "4": "I2C_SCL", "5": "EXP_IO1", "6": "EXP_IO2"},
     Note="I2C (Qwiic order) + GPIO1/GPIO2 (ADC1-capable spares); optional")
TPS = [("TP1", "+5V"), ("TP2", "+5V_MEAS"), ("TP3", "+3V3"), ("TP4", "GND")]
for i, (ref, net) in enumerate(TPS):
    part(ref, "Connector:TestPoint", net, "tp", (284.48 + i * 25.4, 223.52, 0), None, {"1": net})
for i in range(4):
    part("H%d" % (i + 1), "Mechanical:MountingHole", "M3", "mh", (365.76 + i * 10.16, 264.16, 0), None, {})


def knet(n):
    """KiCad net name as produced by the schematic: local labels get the root-sheet prefix."""
    return n if (n in ("GND", "+5V", "+3V3")) else "/" + n


POWER_NETS = {"GND": "power:GND", "+5V": "power:+5V", "+3V3": "power:+3V3"}

# board enlarged in v0.1c for hand soldering: >= ~1.5 mm between part outlines, labelled pins
BOARD_W, BOARD_H = 120.0, 80.0
CORNER_R = 3.0

NETCLASS_POWER = ["+5V", "+5V_MEAS", "GND"]
NETCLASS_3V3 = ["+3V3"]

# ---------------------------------------------------------------- PCB placement (v0.2, plug-in)
# Front (screen side, faces the user): display on a 1x14 socket, buttons below it, small parts at the
# left edge. Back (faces the scene): ESP32 DevKit, both radars (antennas outward) and the INA219.
# Placement tuple: (x, y, rotation, side) in front-view board coordinates; side "B" = back.
U1_X, U1_Y = 84.6, 59.0          # J1 row x, pin-1 y; DevKit on the back, USB at the top edge
TFT_X, TFT_Y = 19.8, 11.49       # display pin 1 (VCC)
PCB_PLACE = {
    "U1": (U1_X, U1_Y, 180, "B"),
    "J6": (TFT_X, TFT_Y, 0, "F"),
    # back: LD2450 (top left), LD2412 reserved area, INA219 beside the DevKit near its 5V pin
    "J5": (53.0, 3.5, 0, "B"),
    "C6": (51.0, 25.5, 90, "B"), "C7": (44.5, 26.5, 90, "B"),
    "J4": (55.0, 29.4, 0, "B"),
    "C5": (59.0, 37.0, 90, "B"),
    "J2": (77.0, 9.65, 270, "B"),
    "C1": (66.5, 41.5, 90, "B"), "C2": (73.0, 41.5, 90, "B"), "JP1": (59.5, 44.0, 90, "B"),
    # front left edge: display decoupling, backlight/MISO jumpers, I2C parts
    "C8": (12.0, 14.0, 90, "F"), "C9": (12.0, 24.0, 90, "F"),
    "JP5": (4.5, 12.0, 0, "F"), "JP6": (12.0, 28.5, 0, "F"),
    "C14": (4.5, 27.0, 90, "F"), "R5": (4.5, 43.5, 90, "F"), "R6": (12.0, 43.5, 90, "F"),
    # front bottom left: expansion header and test points
    "J8": (8.0, 59.0, 90, "F"),
    "TP1": (9.0, 70.0, 0, "F"), "TP2": (14.0, 70.0, 0, "F"), "TP3": (19.0, 70.0, 0, "F"), "TP4": (24.0, 70.0, 0, "F"),
    # M3 mounting holes (enclosure)
    "H1": (4.0, 4.0, 0, "F"), "H2": (116.0, 4.0, 0, "F"), "H3": (116.0, 76.0, 0, "F"), "H4": (4.0, 76.0, 0, "F"),
}
for _i in range(4):
    _x = 38.0 + 11.5 * _i
    PCB_PLACE["SW%d" % (_i + 1)] = (_x, 68.5, 0, "F")
    PCB_PLACE["R%d" % (_i + 1)] = (_x - 0.5, 57.5, 0, "F")
    PCB_PLACE["C%d" % (10 + _i)] = (_x + 0.75, 62.5, 0, "F")
for _p in P:
    _p["pcb"] = PCB_PLACE[_p["ref"]]

# copper keep-out below the antenna end of the DevKit (on the back, mirrored), down to the board edge
ANTENNA_KEEPOUT = (U1_X - 2.2, U1_Y + 2.6, U1_X + 27.6, BOARD_H)
BRAND_KEEPOUT = (29.0, 45.0, 61.0, 56.3)   # back side: no vias or pads so the branding stays whole

# silkscreen: (x, y, text, size, kwargs)
SILK = [
    (58.0, 54.8, "PULSE " + REVISION + " - PRELIMINARY, NOT FOR FABRICATION", 1.0, {}),
    (24.8, 0.9, "DISPLAY: screen faces you", 1.0, {"just": "left"}),
    (4.5, 9.0, "JP5 BL", 1.0, {}), (12.0, 26.1, "JP6 MISO", 1.0, {}),
    (8.25, 33.7, "I2C pull-ups", 1.0, {}),
    (8.0, 56.4, "J8 EXP", 1.0, {"just": "left"}),
    (97.3, 73.0, "ANTENNA KEEP-OUT", 1.0, {}), (97.3, 75.0, "no copper in this area", 1.0, {}),
    # back side: module outlines are on the fab layer; labels here tell which way each module faces
    (31.0, 1.4, "LD2450 - antenna side OUT", 1.0, {"layer": "B", "bold": True}),
    (41.0, 42.0, "LD2412 - antenna side OUT", 1.0, {"layer": "B", "bold": True}),
    (68.5, 1.4, "INA219", 1.0, {"layer": "B", "bold": True}),
    (97.3, 1.6, "ESP32-S3 DevKit (USB up)", 1.0, {"layer": "B", "bold": True}),
    (66.0, 46.5, "JP1: link ONLY without INA219", 1.0, {"layer": "B"}),
    (45.0, 47.6, "PULSE", 3.0, {"layer": "B", "bold": True}),
    (45.0, 50.4, "Designed by Luca Turea", 1.3, {"layer": "B", "bold": True}),
    (45.0, 52.6, "RF environmental sensing demonstrator", 1.0, {"layer": "B"}),
    (45.0, 54.8, "UCL CASA0016 | 2026 | " + REVISION + " | lab use only", 1.0, {"layer": "B"}),
]
for _i, _t in enumerate(["VCC", "GND", "CS", "RST", "DC", "MOSI", "SCK", "LED", "MISO", "TCK", "TCS",
                         "TDI", "TDO", "IRQ"]):
    SILK.append((TFT_X + 1.6, TFT_Y + 2.54 * _i, _t, 1.0, {"just": "left"}))
for _i, _t in enumerate(["GND", "3V3", "SDA", "SCL", "IO1", "IO2"]):
    SILK.append((8.0 + 2.54 * _i, 61.6, _t, 1.0, {"rot": 90, "just": "right"}))
for _x, _t in zip((9.0, 14.0, 19.0, 24.0), ("5V", "MEAS", "3V3", "GND")):
    SILK.append((_x, 72.8, _t, 1.0, {}))
for _i, _t in enumerate(["UP", "DOWN", "SEL", "BACK"]):
    SILK.append((41.25 + 11.5 * _i, 75.8, _t, 1.0, {"bold": True}))
REF_POS = {}
SILK = [x for x in SILK if x[3] > 0.1 and x[2]]

# Breadboard wiring (matches PCB v0.2 pin map)

Written 28 Nov 2026, while the PCB was being made, to test the modules on a breadboard with the same pins.

![Breadboard layout for the v0.2 pin map](images/breadboard-wiring-v0.2.png)

The layout drawing is also in [`images/breadboard-wiring-v0.2.svg`](images/breadboard-wiring-v0.2.svg). In practice the LD2450 and the display were tested on a breadboard; when the LD2412 arrived, it was wired straight to the ESP32 with jumper wires, and from 4 Dec everything ran on the PCB.

Rails: ESP32 GND → GND; 3V3 → 3V3; 5Vin → INA219 Vin+; INA219 Vin− → 5V MEAS (without INA219: link 5Vin → 5V MEAS). 47 µF + 100 nF on 5V MEAS; 4.7 kΩ pull-ups 3V3 → GPIO41 and GPIO42.

| Module pin | ESP32 / rail |
|---|---|
| TFT VCC / GND / CS / RESET / DC | 5V MEAS / GND / GPIO10 / GPIO14 / GPIO9 |
| TFT SDI(MOSI) + T_DIN | GPIO11 |
| TFT SCK + T_CLK | GPIO12 |
| TFT LED | 3V3 (GPIO40 later) |
| TFT SDO(MISO) | not connected |
| TFT T_CS / T_DO / T_IRQ | GPIO47 / GPIO13 / GPIO39 |
| LD2450 5V / GND / TX / RX | 5V MEAS / GND / GPIO16 / GPIO15 (256000 baud); 3.3V, PA9, DP, DM not connected |
| LD2412 +5V / GND / OUT / TX / RX | 5V MEAS / GND / GPIO8 / GPIO18 / GPIO17 (115200); 3V3, G not connected |
| INA219 Vcc / Gnd / Scl / Sda / Vin+ / Vin− | 3V3 / GND / GPIO42 / GPIO41 / 5Vin / 5V MEAS |
| Buttons UP / DOWN / SEL / BACK | GPIO4 / 5 / 6 / 7 to GND; 10 kΩ to 3V3 and 100 nF to GND on each GPIO |

Test order: rails → buttons → display + touch → INA219 → LD2450 → LD2412 → everything. Record readings in `testing/data/`.

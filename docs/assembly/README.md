# Soldering guide: carrier PCB v0.2

This is the order the carrier board was soldered in on 4 Dec 2026, one part at a time. Each image is a photo of the real board with the part to fit marked in red. Low parts go on first, so the board lies flat while you solder; sockets go on last.

"BACK" is the side with *Designed by Luca Turea* on it (ESP32, radars, INA219). "FRONT" is the display side.

| Overview: back | Overview: front |
|---|---|
| ![All parts marked on the back](images/00_overview_back.jpg) | ![All parts marked on the front](images/00_overview_front.jpg) |

## Steps

| Step | Side | Part | Notes | Image |
|---|---|---|---|---|
| 1 | Back | C2, 100 nF (marked 104) | Not polarised | [step01_C2.jpg](images/step01_C2.jpg) |
| 2 | Back | C5, 100 nF | | [step02_C5.jpg](images/step02_C5.jpg) |
| 3 | Back | C7, 100 nF | | [step03_C7.jpg](images/step03_C7.jpg) |
| 4 | Back | C1, 47 µF | Polarised: long leg in the square pad | [step04_C1.jpg](images/step04_C1.jpg) |
| 5 | Back | C6, 22 µF | Polarised: long leg in the square pad | [step05_C6.jpg](images/step05_C6.jpg) |
| 6 | Front | C14, 100 nF | | [step06_C14.jpg](images/step06_C14.jpg) |
| 7 | Front | C9, 100 nF | | [step07_C9.jpg](images/step07_C9.jpg) |
| 8 | Front | C8, 22 µF | Polarised: long leg in the square pad | [step08_C8.jpg](images/step08_C8.jpg) |
| 9 | Front | JP5, 3 pins | Backlight on = pins 1–2 joined. No jumper cap was available, so a short wire link from the square pad to the middle pad was used instead | [step09_JP5.jpg](images/step09_JP5.jpg) |
| 10 | Back | ESP32 sockets (2 rows) | Sockets, not the board itself, so the ESP32 can be replaced | [step10_ESP32.jpg](images/step10_ESP32.jpg) |
| 12 | Back | INA219 socket, 6 holes | | [step12_INA219.jpg](images/step12_INA219.jpg) |
| 13 | Front | Display socket, 14 holes | | [step13_display.jpg](images/step13_display.jpg) |
| 14 | Back | LD2412 sockets (1×3 + 1×4) | | [step14_LD2412.jpg](images/step14_LD2412.jpg) |
| 15 | Back | LD2450: pins in J5 holes 1, 2, 4 and 7 only | The module's header does not fit J5, so it is connected with its own cable (see [hardware notes](../../hardware/README.md)) | [step15_LD2450.jpg](images/step15_LD2450.jpg) |
| — | Front | 4 push buttons | Soldered last | [16_buttons.jpg](images/16_buttons.jpg) |

There is no step 11 image: the numbering was kept as it was used at the bench, and no picture was made for that number.

R1–R6 and C10–C13 were not fitted. The board works without them; see the assembly notes in [`hardware/README.md`](../../hardware/README.md).

## Before the modules go in

1. Check the ESP32's IN-OUT solder jumper is bridged (its 5 V pin is dead otherwise).
2. With nothing plugged in, beep-test 5 V to GND and 3V3 to GND: there should be no beep.
3. Plug in the ESP32 alone and measure 5 V and 3.3 V on the carrier, then add the other modules.

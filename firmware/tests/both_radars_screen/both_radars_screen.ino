// PULSE test: LD2450 + LD2412 on the display (no Wi-Fi, nothing saved)
// ---------------------------------------------------------------------------
// Wiring (minimal breadboard version):
//   Display  VCC->3V3  LED->3V3 (2nd pin)  GND->GND  CS->10  DC->9  RESET->14  SDI->11  SCK->12
//   LD2450   5V->5V rail  GND->GND  TX->16  RX->15            (256000 baud)
//   LD2412   +5V->5V rail GND->GND  TX->18  RX->17  OUT->8    (3V3 and G empty)
// Libraries: "Adafruit ILI9341" + "Adafruit GFX Library".
// Board: ESP32S3 Dev Module, PSRAM "OPI PSRAM" (smooth screen; works without, but flickers).
//
// Screen: top = LD2450 radar view (dots = people/objects, 1 m rings, 6 m max)
//         bottom = LD2412 presence: state, moving/still distance, energy bars, OUT pin.
// The LD2412 speed is not confirmed yet, so the sketch tries several baud rates
// until it finds valid frames, and shows which one worked.
// Serial Monitor (115200) prints a one-line summary every second.
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13;
static const int LD50_RX = 16, LD50_TX = 15;           // ESP pin <- radar TX, ESP pin -> radar RX
static const int LD12_RX = 18, LD12_TX = 17, LD12_OUT = 8;
static const bool MIRROR = false;                      // set true if left/right look swapped
static const int RANGE_MM = 6000;

HardwareSerial ld50(2), ld12(1);
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;
Adafruit_GFX *g = nullptr;                             // draws to canvas if PSRAM, else straight to screen

const uint16_t C_BG = ILI9341_BLACK, C_GRID = 0x0300, C_TXT = 0xFFFF, C_OK = 0x07E0,
               C_BAD = 0xF800, C_DIM = 0x7BEF, C_BAR = 0x05FF;
const uint16_t C_T[3] = {0xF9A9, 0xFE89, 0x5DDF};

// ---------------------------------------------------------------- LD2450
struct Target { bool on; int x, y, v; };
Target t50[3];
uint32_t last50 = 0, frames50 = 0, fps50 = 0, bytes50 = 0;
uint8_t f50[30]; int i50 = 0;

int dec50(uint16_t raw) { int m = raw & 0x7FFF; return (raw & 0x8000) ? m : -m; }

void read50() {
  static const uint8_t H[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (ld50.available()) {
    uint8_t b = ld50.read(); bytes50++;
    if (i50 < 4) {
      if (b == H[i50]) f50[i50++] = b; else if (b == 0xAA) { f50[0] = b; i50 = 1; } else i50 = 0;
      continue;
    }
    f50[i50++] = b;
    if (i50 == 30) {
      if (f50[28] == 0x55 && f50[29] == 0xCC) {
        for (int k = 0; k < 3; k++) {
          const uint8_t *p = f50 + 4 + k * 8;
          uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), rr = p[6] | (p[7] << 8);
          t50[k].on = !(rx == 0 && ry == 0 && rs == 0 && rr == 0);
          t50[k].x = dec50(rx); t50[k].y = dec50(ry); t50[k].v = dec50(rs);
        }
        frames50++; last50 = millis();
      }
      i50 = 0;
    }
  }
}

// ---------------------------------------------------------------- LD2412
// Frame: F4 F3 F2 F1 | len(2) | type(01/02) AA | state | mov cm(2) | mov energy | still cm(2) | still energy ... | F8 F7 F6 F5
const uint32_t BAUDS[] = {115200, 256000, 57600, 38400, 9600};
const int N_BAUDS = 5;
int baudIdx = 0;
bool baudLocked = false;
uint32_t baudTried = 0;
uint8_t st12 = 0; int mov12 = 0, still12 = 0; uint8_t movE12 = 0, stillE12 = 0;
uint32_t last12 = 0, frames12 = 0, fps12 = 0, bytes12 = 0;
uint8_t f12[64]; int i12 = 0, len12 = 0;
uint8_t raw12[16]; int rawN = 0;                       // last bytes seen, for troubleshooting
const char *ST_TXT[] = {"nobody", "moving", "still", "moving + still"};

void startBaud(int idx) {
  ld12.end();
  ld12.setRxBufferSize(1024);
  ld12.begin(BAUDS[idx], SERIAL_8N1, LD12_RX, LD12_TX);
  baudTried = millis(); i12 = 0;
}

void read12() {
  static const uint8_t H[4] = {0xF4, 0xF3, 0xF2, 0xF1};
  while (ld12.available()) {
    uint8_t b = ld12.read(); bytes12++;
    raw12[rawN % 16] = b; rawN++;
    if (i12 < 4) {
      if (b == H[i12]) f12[i12++] = b; else if (b == 0xF4) { f12[0] = b; i12 = 1; } else i12 = 0;
      continue;
    }
    f12[i12++] = b;
    if (i12 == 6) { len12 = f12[4] | (f12[5] << 8); if (len12 < 9 || len12 > 50) i12 = 0; continue; }
    if (i12 > 6 && i12 == 6 + len12 + 4) {
      const uint8_t *d = f12 + 6;
      bool tail = f12[i12 - 4] == 0xF8 && f12[i12 - 3] == 0xF7 && f12[i12 - 2] == 0xF6 && f12[i12 - 1] == 0xF5;
      if (tail && d[1] == 0xAA) {
        st12 = d[2] & 3; mov12 = d[3] | (d[4] << 8); movE12 = d[5];
        still12 = d[6] | (d[7] << 8); stillE12 = d[8];
        frames12++; last12 = millis();
        if (!baudLocked) { baudLocked = true; Serial.printf("# LD2412 found at %lu baud\n", (unsigned long)BAUDS[baudIdx]); }
      }
      i12 = 0;
    }
  }
  // not locked: move to the next speed every 1.5 s. Locked but silent for 3 s: start searching again.
  if (!baudLocked && millis() - baudTried > 1500) { baudIdx = (baudIdx + 1) % N_BAUDS; startBaud(baudIdx); }
  if (baudLocked && millis() - last12 > 3000) { baudLocked = false; startBaud(baudIdx); }
}

// ---------------------------------------------------------------- drawing
static const int CX = 160, CY = 168, RR = 148;

void toScreen(int x, int y, int &sx, int &sy) {
  float s = (float)RR / RANGE_MM;
  sx = CX + (int)((MIRROR ? -x : x) * s); sy = CY - (int)(y * s);
}

void arc(int r) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += 5) {
    float t = a * DEG_TO_RAD;
    int x = CX + (int)(r * sinf(t)), y = CY - (int)(r * cosf(t));
    if (a > -60) g->drawLine(px, py, x, y, C_GRID);
    px = x; py = y;
  }
}

void bar(int x, int y, int w, int h, int val, int maxv, uint16_t col) {
  g->drawRect(x, y, w, h, C_DIM);
  int fw = constrain(val, 0, maxv) * (w - 2) / maxv;
  if (fw > 0) g->fillRect(x + 1, y + 1, fw, h - 2, col);
}

void draw() {
  g->fillScreen(C_BG);
  g->setTextSize(1);
  // header
  g->fillRect(0, 0, 320, 14, 0x0841);
  g->setTextColor(C_TXT); g->setCursor(4, 3); g->print("PULSE radar test");
  bool ok50 = millis() - last50 < 1000;
  g->setTextColor(ok50 ? C_OK : C_BAD); g->setCursor(140, 3);
  if (ok50) g->printf("LD2450 OK %u frames/s", (unsigned)fps50);
  else g->printf("LD2450 NO DATA (%lu bytes)", (unsigned long)bytes50);

  // LD2450 radar view
  for (int m = 1; m <= RANGE_MM / 1000; m++) {
    int r = RR * m * 1000 / RANGE_MM; arc(r);
    g->setTextColor(C_GRID); g->setCursor(CX + 3, CY - r + 2); g->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) {
    float t = a * DEG_TO_RAD;
    g->drawLine(CX, CY, CX + (int)(RR * sinf(t)), CY - (int)(RR * cosf(t)), C_GRID);
  }
  int shown = 0;
  if (ok50) for (int k = 0; k < 3; k++) {
    if (!t50[k].on) continue;
    int sx, sy; toScreen(t50[k].x, t50[k].y, sx, sy);
    g->fillCircle(sx, sy, 5, C_T[k]);
    g->setTextColor(C_T[k]); g->setCursor(sx + 8, sy - 4);
    g->printf("%.1fm %dcm/s", hypotf(t50[k].x, t50[k].y) / 1000.0f, t50[k].v);
    shown++;
  }
  g->setTextColor(C_DIM); g->setCursor(4, 20); g->printf("targets: %d", shown);

  // LD2412 panel
  g->drawFastHLine(0, 174, 320, C_GRID);
  bool ok12 = baudLocked && millis() - last12 < 2000;
  g->setCursor(4, 180);
  if (ok12) {
    g->setTextColor(C_OK);
    g->printf("LD2412 OK %lu baud %u frames/s", (unsigned long)BAUDS[baudIdx], (unsigned)fps12);
  } else {
    g->setTextColor(C_BAD);
    g->printf("LD2412 searching... trying %lu baud (%lu bytes)", (unsigned long)BAUDS[baudIdx], (unsigned long)bytes12);
  }
  g->setTextSize(2); g->setCursor(4, 193);
  g->setTextColor(ok12 && st12 ? C_OK : C_TXT);
  g->print(ok12 ? ST_TXT[st12] : "-");
  g->setTextSize(1);
  g->setTextColor(C_TXT);
  g->setCursor(4, 214); g->printf("moving %4.2fm", mov12 / 100.0f);
  g->setCursor(4, 227); g->printf("still  %4.2fm", still12 / 100.0f);
  bar(92, 213, 110, 10, ok12 ? movE12 : 0, 100, C_BAR);
  bar(92, 226, 110, 10, ok12 ? stillE12 : 0, 100, C_BAR);
  g->setTextColor(C_DIM);
  g->setCursor(206, 214); g->printf("energy %3u", ok12 ? movE12 : 0);
  g->setCursor(206, 227); g->printf("energy %3u", ok12 ? stillE12 : 0);
  int out = digitalRead(LD12_OUT);
  g->setTextColor(out ? C_OK : C_DIM); g->setCursor(206, 196); g->printf("OUT pin: %s", out ? "HIGH" : "low");

  if (canvas) tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

// ---------------------------------------------------------------- serial summary
void printSummary() {
  Serial.printf("LD2450 %ufps", (unsigned)fps50);
  for (int k = 0; k < 3; k++)
    if (t50[k].on) Serial.printf(" | T%d x=%d y=%d v=%d", k + 1, t50[k].x, t50[k].y, t50[k].v);
  Serial.printf("  ||  LD2412 %s %lu baud: %s mov=%dcm(%u) still=%dcm(%u) OUT=%d bytes=%lu\n",
                baudLocked ? "OK" : "searching", (unsigned long)BAUDS[baudIdx], ST_TXT[st12],
                mov12, movE12, still12, stillE12, digitalRead(LD12_OUT), (unsigned long)bytes12);
  if (!baudLocked && rawN > 0) {                       // help find the problem if no frames are recognised
    Serial.print("   LD2412 last bytes:");
    int n = rawN < 16 ? rawN : 16;
    for (int k = 0; k < n; k++) Serial.printf(" %02X", raw12[(rawN - n + k) % 16]);
    Serial.println();
  }
}

// ---------------------------------------------------------------- setup / loop
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n# PULSE radar test: LD2450 + LD2412 on screen");
  pinMode(LD12_OUT, INPUT);
  ld50.setRxBufferSize(4096);
  ld50.begin(256000, SERIAL_8N1, LD50_RX, LD50_TX);
  startBaud(baudIdx);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(20000000);
  tft.setRotation(3);   // 3 = picture the right way up with the buttons BELOW the screen (1 = the other way)
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(40, 110); tft.print("Starting radars...");

  canvas = new GFXcanvas16(320, 240);
  if (canvas && canvas->getBuffer()) g = canvas;
  else {
    delete canvas; canvas = nullptr; g = &tft;
    Serial.println("# no PSRAM for a screen buffer: drawing directly (flickers). Tools > PSRAM > OPI PSRAM fixes it.");
  }
}

void loop() {
  read50();
  read12();
  uint32_t now = millis();
  static uint32_t tDraw = 0, tSec = 0, f50prev = 0, f12prev = 0;
  if (now - tSec >= 1000) {
    tSec = now;
    fps50 = frames50 - f50prev; f50prev = frames50;
    fps12 = frames12 - f12prev; f12prev = frames12;
    printSummary();
  }
  if (now - tDraw >= (canvas ? 66u : 250u)) { tDraw = now; draw(); }
}

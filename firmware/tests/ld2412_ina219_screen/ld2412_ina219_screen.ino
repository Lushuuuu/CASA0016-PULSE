// PULSE test: LD2412 presence radar + INA219 current monitor on the display (no Wi-Fi, nothing saved)
// ---------------------------------------------------------------------------
// Pins (same as the PULSE carrier PCB v0.2):
//   Display  CS 10, DC 9, RESET 14, SDI/MOSI 11, SCK 12   (VCC from MEAS, backlight via JP5 link)
//   LD2412   TX -> GPIO18, RX <- GPIO17, OUT -> GPIO8      (powered from MEAS)
//   INA219   SDA GPIO41, SCL GPIO42, Vcc 3V3               (measures everything on MEAS: display + radars)
// Libraries: "Adafruit ILI9341" + "Adafruit GFX Library". No INA219 library needed (raw registers).
// Board: ESP32S3 Dev Module, PSRAM "OPI PSRAM" (smooth screen; works without, but flickers).
//
// Screen: radar view. LD2412 gives distance only, so a person shows as a glowing arc at their distance
//         (orange = moving, blue = still, thicker = stronger signal). Bottom strip = INA219 V, mA, W.
// The LD2412 speed is not confirmed yet, so the sketch tries several baud rates until it finds frames.
// Serial Monitor (115200) prints one summary line per second.
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13;
static const int LD12_RX = 18, LD12_TX = 17, LD12_OUT = 8;
static const int I2C_SDA = 41, I2C_SCL = 42;
static const float SHUNT_OHMS = 0.1f;                  // R100 on the INA219 board

Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;
Adafruit_GFX *g = nullptr;
HardwareSerial ld12(1);

const uint16_t C_BG = ILI9341_BLACK, C_GRID = 0x39E7, C_TXT = 0xFFFF, C_OK = 0x07E0, C_BAD = 0xF800,
               C_DIM = 0x7BEF, C_MOV = 0xFD20, C_STILL = 0x5DDF, C_PWR = 0xFFE0;

// ---------------------------------------------------------------- LD2412
const uint32_t BAUDS[] = {115200, 256000, 57600, 38400, 9600};
const int N_BAUDS = 5;
int baudIdx = 0;
bool baudLocked = false;
uint32_t baudTried = 0;
uint8_t st12 = 0; int mov12 = 0, still12 = 0; uint8_t movE12 = 0, stillE12 = 0;
uint32_t last12 = 0, frames12 = 0, fps12 = 0, bytes12 = 0;
uint8_t f12[64]; int i12 = 0, len12 = 0;
uint8_t raw12[16]; int rawN = 0;
const char *ST_TXT[] = {"nobody", "moving", "still", "moving+still"};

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
  if (!baudLocked && millis() - baudTried > 1500) { baudIdx = (baudIdx + 1) % N_BAUDS; startBaud(baudIdx); }
  if (baudLocked && millis() - last12 > 3000) { baudLocked = false; startBaud(baudIdx); }
}

// ---------------------------------------------------------------- INA219 (raw registers, no library)
uint8_t inaAddr = 0;
bool inaOk = false;
float busV = 0, shuntmV = 0, curmA = 0, powmW = 0, minmA = 1e9, maxmA = -1e9;
char scanTxt[64] = "";

bool inaWrite16(uint8_t reg, uint16_t v) {
  Wire.beginTransmission(inaAddr); Wire.write(reg); Wire.write((uint8_t)(v >> 8)); Wire.write((uint8_t)(v & 0xFF));
  return Wire.endTransmission() == 0;
}
bool inaRead16(uint8_t reg, uint16_t &out) {
  Wire.beginTransmission(inaAddr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(inaAddr, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read(), lo = Wire.read();
  out = (uint16_t)((hi << 8) | lo);
  return true;
}

void i2cScan() {
  int n = 0; scanTxt[0] = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      n++;
      size_t L = strlen(scanTxt);
      if (L < sizeof(scanTxt) - 6) snprintf(scanTxt + L, sizeof(scanTxt) - L, "0x%02X ", a);
      if (!inaAddr && (a == 0x40 || a == 0x41 || a == 0x44 || a == 0x45)) inaAddr = a;
    }
  }
  if (n == 0) snprintf(scanTxt, sizeof(scanTxt), "nothing found");
  Serial.printf("# I2C scan: %s\n", scanTxt);
}

void inaBegin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  i2cScan();
  if (inaAddr) inaOk = inaWrite16(0x00, 0x399F);       // default config: 32 V range, +-320 mV shunt, 12-bit, continuous
  Serial.printf("# INA219 %s (address 0x%02X)\n", inaOk ? "found" : "NOT found", inaAddr);
}

void inaUpdate() {
  if (!inaOk) return;
  uint16_t sh, bus;
  if (!inaRead16(0x01, sh) || !inaRead16(0x02, bus)) { inaOk = false; return; }
  shuntmV = (int16_t)sh * 0.01f;                        // 10 uV per bit
  busV = (bus >> 3) * 0.004f;                           // 4 mV per bit (voltage on Vin-, i.e. the MEAS rail)
  curmA = shuntmV / SHUNT_OHMS;                         // mV / ohm = mA
  powmW = busV * curmA;
  if (curmA < minmA) minmA = curmA;
  if (curmA > maxmA) maxmA = curmA;
}

// ---------------------------------------------------------------- drawing (radar style)
// The LD2412 measures distance only (no left/right), so a person is drawn as a glowing ARC at their
// distance across the whole field of view: orange = moving, blue = still. Arc thickness = signal energy.
static const int CX = 160, CY = 204, RR = 186;          // apex bottom-centre, 6 m = RR pixels
static const int MAX_CM = 600;

void arc(int r, uint16_t col) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += 3) {
    float t = a * DEG_TO_RAD;
    int x = CX + (int)(r * sinf(t)), y = CY - (int)(r * cosf(t));
    if (a > -60) g->drawLine(px, py, x, y, col);
    px = x; py = y;
  }
}

void ray(float deg, int r0, int r1, uint16_t col) {
  float t = deg * DEG_TO_RAD;
  g->drawLine(CX + (int)(r0 * sinf(t)), CY - (int)(r0 * cosf(t)), CX + (int)(r1 * sinf(t)), CY - (int)(r1 * cosf(t)), col);
}

void target(int cm, uint8_t energy, uint16_t col, const char *what, int labelRow) {
  int r = constrain(cm, 0, MAX_CM) * RR / MAX_CM;
  int th = 2 + energy / 12;                              // 2..10 px thick
  float pulse = 0.5f + 0.5f * sinf(millis() / 160.0f);    // gentle blink
  for (int k = -th / 2; k <= th / 2; k++) if (r + k > 4) arc(r + k, col);
  if (pulse > 0.5f) { arc(r - th / 2 - 3, col); arc(r + th / 2 + 3, col); }
  // label in the top corners (outside the fan)
  g->setTextColor(col); g->setTextSize(2);
  g->setCursor(labelRow == 0 ? 4 : 262, 38);
  g->printf("%.1fm", cm / 100.0f);
  g->setTextSize(1);
  g->setCursor(labelRow == 0 ? 4 : 262, 56); g->print(what);
}

void draw() {
  g->fillScreen(C_BG);
  g->setTextSize(1);
  bool ok12 = baudLocked && millis() - last12 < 2000;

  // grid: 1 m rings, 30 degree spokes, labels
  for (int m = 1; m <= 6; m++) {
    int r = RR * m / 6; arc(r, 0x0300);
    g->setTextColor(0x0400); g->setCursor(CX + 3, CY - r + 2); g->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) ray(a, 0, RR, 0x0300);

  // sweep with a fading trail
  static float last = 0; static int dir = 1;
  float sw = sinf(millis() / 900.0f) * 60.0f;
  dir = (sw >= last) ? 1 : -1; last = sw;
  const uint16_t trail[4] = {0x07E0, 0x0560, 0x03A0, 0x0200};
  for (int k = 3; k >= 0; k--) ray(sw - dir * k * 3.0f, 0, RR, trail[k]);

  // targets
  if (ok12 && (st12 & 1)) target(mov12, movE12, C_MOV, "MOVING", 0);
  if (ok12 && (st12 & 2)) target(still12, stillE12, C_STILL, "STILL", 1);

  // header / status
  g->fillRect(0, 0, 320, 14, 0x0841);
  g->setTextColor(C_TXT); g->setCursor(4, 3); g->print("PULSE  LD2412 radar");
  g->setCursor(150, 3);
  if (ok12) { g->setTextColor(C_OK); g->printf("OK %lu baud %ufps", (unsigned long)BAUDS[baudIdx], (unsigned)fps12); }
  else { g->setTextColor(C_BAD); g->printf("searching %lu baud...", (unsigned long)BAUDS[baudIdx]); }
  int out = digitalRead(LD12_OUT);
  g->setTextColor(out ? C_OK : C_DIM); g->setCursor(4, 20); g->printf("OUT %s", out ? "HIGH" : "low");
  if (ok12 && st12 == 0) { g->setTextColor(C_DIM); g->setCursor(4, 38); g->setTextSize(2); g->print("clear"); g->setTextSize(1); }
  g->setTextColor(C_DIM); g->setCursor(232, 20); g->print("distance only");

  // INA219 strip along the bottom
  g->fillRect(0, 210, 320, 30, 0x0841);
  if (!inaOk) {
    g->setTextColor(C_BAD); g->setCursor(4, 214); g->print("INA219 not found");
    g->setTextColor(C_DIM); g->setCursor(4, 226); g->printf("I2C scan: %s", scanTxt);
  } else {
    g->setTextSize(2); g->setTextColor(C_PWR); g->setCursor(4, 217);
    g->printf("%4.2fV %4.0fmA %4.2fW", busV, curmA, powmW / 1000.0f);
    g->setTextSize(1); g->setTextColor(C_DIM); g->setCursor(256, 214); g->printf("max %.0f", maxmA);
    g->setCursor(256, 226); g->printf("min %.0f", minmA);
  }
  if (canvas) tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

// ---------------------------------------------------------------- serial summary
void printSummary() {
  Serial.printf("LD2412 %s %lu baud %ufps: %s mov=%dcm(E%u) still=%dcm(E%u) OUT=%d bytes=%lu",
                baudLocked ? "OK" : "searching", (unsigned long)BAUDS[baudIdx], (unsigned)fps12, ST_TXT[st12],
                mov12, movE12, still12, stillE12, digitalRead(LD12_OUT), (unsigned long)bytes12);
  if (inaOk) Serial.printf("  ||  INA219 %.3f V  %.1f mA  %.0f mW\n", busV, curmA, powmW);
  else Serial.printf("  ||  INA219 not found (scan: %s)\n", scanTxt);
  if (!baudLocked && rawN > 0) {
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
  Serial.println("\n# PULSE test: LD2412 + INA219 on screen");
  pinMode(LD12_OUT, INPUT);
  startBaud(baudIdx);
  inaBegin();

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(20000000);
  tft.setRotation(3);   // 3 = picture the right way up with the buttons BELOW the screen (1 = the other way)
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(40, 110); tft.print("Starting...");

  canvas = new GFXcanvas16(320, 240);
  if (canvas && canvas->getBuffer()) g = canvas;
  else {
    delete canvas; canvas = nullptr; g = &tft;
    Serial.println("# no PSRAM for a screen buffer: drawing directly (flickers). Tools > PSRAM > OPI PSRAM fixes it.");
  }
}

void loop() {
  read12();
  uint32_t now = millis();
  static uint32_t tDraw = 0, tSec = 0, tIna = 0, f12prev = 0;
  if (now - tIna >= 250) { tIna = now; inaUpdate(); }
  if (now - tSec >= 1000) {
    tSec = now;
    fps12 = frames12 - f12prev; f12prev = frames12;
    printSummary();
  }
  if (now - tDraw >= (canvas ? 66u : 250u)) { tDraw = now; draw(); }
}

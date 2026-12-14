// =====================================================================================
// PULSE handheld firmware v6.3  (UCL CASA0016, by Luca Turea)  -  simple version: two radars + live web viewer
// =====================================================================================
// HOW IT WORKS
//  * LD2450 (tracking radar): every 0.1 s it reports up to 3 targets as x, y on the floor. These are
//    drawn as people standing on a 3D floor. This is the same reading code as the first test sketch.
//    Small, safe clean-up only: a point must appear in 3 frames before it is drawn (removes one-frame
//    blips), its position is smoothed a little, and it disappears after 0.5 s without reports.
//  * LD2412 (presence radar): its own built-in decision, "nobody / moving / still" + distance, is used
//    for two simple things:
//      1. Someone standing still: the LD2450 stops reporting people who stand still. If the LD2412
//         still sees someone at about the same distance, the person stays on screen, marked "still".
//      2. Nobody there: if the LD2412 has said "nobody" for 3 s, LD2450 points are not drawn
//         (both radars must say someone is there). Set LD2412_CAN_HIDE = false to switch this off.
//  * Nothing is saved. The radars are only sent a restart (CLEAR) or what you type in the Serial Monitor.
//
// BUTTONS (the screen always shows what each button does, right above it)
//   FAR    (UP)     show people up to 5 m
//   NEAR   (DOWN)   show people up to 2.5 m (fewest stray points: best for a demo)
//   PAGE   (SELECT) next page: VIEW -> HELP -> TEST (each radar's raw data) -> VIEW
//   ACTION (BACK)   CLEAR: after moving PULSE to a new spot. Wipes the screen, restarts the LD2450, waits 2.5 s
//
// IMPORTANT: radars find people by what CHANGES. While PULSE itself moves, the whole room "changes" and
// both radars see ghosts. Put it down, press CLEAR, then watch (on the screen or the live web viewer).
//
// LIVE WEB VIEWER: phone/laptop joins Wi-Fi "PULSE-radar" (password pulse1234), opens http://192.168.4.1
//   (or set WIFI_SSID / WIFI_PASS below to use your home Wi-Fi; the address is on the HELP page).
//
// SERIAL MONITOR (115200)
//   d  print what both radars report, once a second (on/off)
//   L  test log: one CSV line per second (time, people drawn, raw points, LD2412 state, positions) for
//      evaluation tests; save it on the laptop and run tools/test_analysis/analyse.py
//   1  LD2450: single-target mode (tracks 1 person, far fewer ghosts)   3  LD2450: multi-target (up to 3)
//   Z  (press twice) reset BOTH radars to factory settings = undo any setting older firmware sent them
//   f  turn the picture 180 degrees (to keep it: SCREEN_UPSIDE_DOWN below)
//
// Pins (carrier PCB v0.2):
//   LD2450  radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud
//   LD2412  radar TX -> GPIO18, radar RX <- GPIO17 (baud found automatically)
//   ILI9341 CS 10, DC 9, RST 14, MOSI 11, SCK 12; touch CS 47 held high
//   Buttons UP 4, DOWN 5, SELECT 6, BACK 7 (to GND when pressed)
// Libraries: "Adafruit ILI9341", "Adafruit GFX Library". Board: ESP32S3 Dev Module, PSRAM: OPI PSRAM.
// The radars measure floor position and distance: the height of the figures is drawn, not measured.
// Use only with people who know they are being sensed.
// =====================================================================================
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// Types used as function return values must come before the first function (Arduino IDE prototypes).
struct P3 { int x, y; float d; bool ok; };   // a 3D point projected to the screen
struct Target { bool on; int x, y, v; };      // raw report: mm, mm, cm/s
// what is drawn: one person per LD2450 slot
struct Person {
  bool shown = false, still = false, held = false, ghost = false;   // ghost: edge of view or behind someone
  float x = 0, y = 0; int v = 0;
  int hits = 0, miss = 0; uint32_t slowSince = 0, heldUntil = 0;
  int16_t hx[12], hy[12]; uint8_t hn = 0;
  float range() const { return sqrtf(x * x + y * y); }
};

// ------------------------------------------------------------------ settings
static const int RANGE_FAR_MM = 5000, RANGE_NEAR_MM = 2500;   // FAR and NEAR buttons
#define RANGE_FAR_TXT "5"
#define RANGE_NEAR_TXT "2.5"
static const bool USE_LD2412 = true;          // false = LD2450 only (the LD2412 is ignored completely)
static const bool LD2412_CAN_HIDE = true;     // LD2412 says "nobody" for 3 s -> LD2450 points are not drawn
static const bool SCREEN_UPSIDE_DOWN = false; // picture upside down? set true
static const bool MIRROR_LEFT_RIGHT = false;  // people appear on the wrong side? set true
static const int KEY_X[4] = {31, 95, 159, 223}, KEY_W = 60;   // on-screen labels: centre x above each button
// Live web viewer. Empty WIFI_SSID = PULSE makes its own Wi-Fi network (works anywhere):
// join "PULSE-radar" (password pulse1234) and open http://192.168.4.1 . Or fill in your home Wi-Fi
// (2.4 GHz) and open the address shown on the HELP page. The viewer is live only: nothing is recorded.
static const char *WIFI_SSID = "";
static const char *WIFI_PASS = "";
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";
static const uint32_t SETTLE_MS = 2500;       // after CLEAR: nothing is drawn for this long (set it down, step back)
static const uint32_t TFT_SPI_HZ = 40000000;  // drop to 20000000 if the screen shows noise

static const int SHOW_FRAMES = 3;             // LD2450 frames before a point is drawn
static const int GONE_FRAMES = 5;             // frames without it before it disappears (0.5 s)...
static const int GONE_FRAMES_SLOW = 15;       // ...or 1.5 s if they were (almost) standing still: the LD2450 reports still people less often
static const int SAME_PERSON_MM = 1200;       // a jump bigger than this in one slot = a different target
static const int STILL_MATCH_MM = 900;        // LD2412 distance this close to a person = the same person
static const uint32_t STILL_GRACE_MS = 1500;  // a "still" person is dropped this long after the LD2412 stops agreeing
static const uint32_t NOBODY_MS = 3000;       // LD2412 "nobody" this long -> hide LD2450 points
static const float EDGE_DEG = 57;             // points further to the side than this are not drawn (the LD2450 is noisiest at its edges)
static const float BEHIND_DEG = 10;           // a point within this angle directly behind a drawn person...
static const int BEHIND_MM = 500;             // ...and this much further away is a reflection off them (a body blocks 24 GHz)

// ------------------------------------------------------------------ pins
static const int LD50_RX = 16, LD50_TX = 15, LD12_RX = 18, LD12_TX = 17;
static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13, TOUCH_CS = 47;
static const int BTN_PINS[4] = {4, 5, 6, 7};
enum { B_FAR, B_NEAR, B_PAGE, B_ACTION };

HardwareSerial ld50(2), ld12(1);
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;
Adafruit_GFX *g = nullptr;
bool debugLine = false, testLog = false;   // testLog: one CSV line per second for evaluation tests (Serial 'L')
String webAddr = "starting...", webHint = "";   // live web viewer address (set in startWeb)

// ================================================================== LD2450 (same as the test sketch)
Target t50[3];
uint32_t last50 = 0, frames50 = 0, fps50 = 0;
uint8_t f50[30]; int i50 = 0;
bool new50 = false;

int dec50(uint16_t raw) { int m = raw & 0x7FFF; return (raw & 0x8000) ? m : -m; }

void read50() {
  static const uint8_t H[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (ld50.available()) {
    uint8_t b = ld50.read();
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
        frames50++; last50 = millis(); new50 = true;
      }
      i50 = 0;
    }
  }
}
bool ld50Alive() { return millis() - last50 < 1000; }

// ================================================================== LD2412 (same as the test sketch)
// Frame: F4 F3 F2 F1 | len | type AA | state | moving cm (2) | energy | still cm (2) | energy ... | F8 F7 F6 F5
const uint32_t BAUDS[] = {115200, 256000, 57600, 38400, 9600};
int baudIdx = 0; bool baudLocked = false; uint32_t baudTried = 0;
uint8_t st12 = 0; int mov12 = 0, still12 = 0; uint8_t movE12 = 0, stillE12 = 0;
uint32_t last12 = 0, frames12 = 0, fps12 = 0, someone12Since = 0, nobody12Since = 0;
uint8_t f12[96]; int i12 = 0, len12 = 0;
const char *ST_TXT[] = {"nobody", "moving", "still", "moving + still"};

void startBaud(int idx) {
  ld12.end(); ld12.setRxBufferSize(1024);
  ld12.begin(BAUDS[idx], SERIAL_8N1, LD12_RX, LD12_TX);
  baudTried = millis(); i12 = 0;
}
void read12() {
  static const uint8_t H[4] = {0xF4, 0xF3, 0xF2, 0xF1};
  while (ld12.available()) {
    uint8_t b = ld12.read();
    if (i12 < 4) {
      if (b == H[i12]) f12[i12++] = b; else if (b == 0xF4) { f12[0] = b; i12 = 1; } else i12 = 0;
      continue;
    }
    f12[i12++] = b;
    if (i12 == 6) { len12 = f12[4] | (f12[5] << 8); if (len12 < 9 || len12 > 80) i12 = 0; continue; }
    if (i12 > 6 && i12 == 6 + len12 + 4) {
      const uint8_t *d = f12 + 6;
      bool tail = f12[i12 - 4] == 0xF8 && f12[i12 - 3] == 0xF7 && f12[i12 - 2] == 0xF6 && f12[i12 - 1] == 0xF5;
      if (tail && d[1] == 0xAA) {
        st12 = d[2] & 3; mov12 = d[3] | (d[4] << 8); movE12 = d[5];
        still12 = d[6] | (d[7] << 8); stillE12 = d[8];
        frames12++; last12 = millis();
        if (st12) { nobody12Since = 0; if (!someone12Since) someone12Since = last12; }
        else { someone12Since = 0; if (!nobody12Since) nobody12Since = last12; }
        if (!baudLocked) { baudLocked = true; Serial.printf("# LD2412 found at %lu baud\n", (unsigned long)BAUDS[baudIdx]); }
      }
      i12 = 0;
    }
  }
  if (!baudLocked && millis() - baudTried > 1500) { baudIdx = (baudIdx + 1) % 5; startBaud(baudIdx); }
  if (baudLocked && millis() - last12 > 3000) { baudLocked = false; startBaud(baudIdx); }
}
bool ld12Alive() { return USE_LD2412 && baudLocked && millis() - last12 < 2000; }
// Does the LD2412 see someone about `mm` away right now?
bool ld12SeesAt(float mm) {
  if (!ld12Alive()) return false;
  if ((st12 & 2) && fabsf(still12 * 10.0f - mm) < STILL_MATCH_MM) return true;
  if ((st12 & 1) && fabsf(mov12 * 10.0f - mm) < STILL_MATCH_MM) return true;
  return false;
}
// Has the LD2412 said "nobody" for a while? (then LD2450 points are stray reflections)
bool ld12SaysNobody() { return LD2412_CAN_HIDE && ld12Alive() && nobody12Since && millis() - nobody12Since > NOBODY_MS; }

// ================================================================== radar commands (only on request)
// Frame: FD FC FB FA | length | command | value | 04 03 02 01. Answer: command | 0x0100, status 0 = OK.
bool radarCmd(HardwareSerial &s, uint8_t cmd, const uint8_t *val, uint8_t n) {
  const uint8_t head[8] = {0xFD, 0xFC, 0xFB, 0xFA, (uint8_t)(2 + n), 0x00, cmd, 0x00};
  const uint8_t foot[4] = {0x04, 0x03, 0x02, 0x01};
  while (s.available()) s.read();
  s.write(head, 8); if (n) s.write(val, n); s.write(foot, 4); s.flush();
  uint8_t buf[72]; int i = 0, len = 0; uint32_t t0 = millis();
  while (millis() - t0 < 500) {
    if (!s.available()) { delay(1); continue; }
    uint8_t b = s.read();
    if (i < 4) { if (b == head[i]) buf[i++] = b; else if (b == 0xFD) { buf[0] = b; i = 1; } else i = 0; continue; }
    buf[i++] = b;
    if (i == 6) { len = buf[4] | (buf[5] << 8); if (len < 4 || len > 58) i = 0; continue; }
    if (i > 6 && i == 6 + len + 4) {
      if (buf[6] == cmd && buf[7] == 0x01) return buf[8] == 0 && buf[9] == 0;
      i = 0;
    }
  }
  return false;
}
bool radarDo(HardwareSerial &s, uint8_t cmd, bool restart) {   // enable config, command, (restart), end config
  const uint8_t on[2] = {0x01, 0x00};
  if (!radarCmd(s, 0xFF, on, 2)) return false;
  bool ok = radarCmd(s, cmd, nullptr, 0);
  if (restart) radarCmd(s, 0xA3, nullptr, 0); else radarCmd(s, 0xFE, nullptr, 0);
  return ok;
}

// ================================================================== people (what is drawn)
Person P[3];
int rangeMm = RANGE_FAR_MM;

uint32_t settleUntil = 0;                      // CLEAR: start fresh at a new position
bool settling() { return (int32_t)(settleUntil - millis()) > 0; }
// one LD2450 frame: each of its 3 slots updates the person in the same slot
void updatePeople() {
  uint32_t now = millis();
  if (settling()) { for (Person &p : P) p = Person(); return; }
  for (int k = 0; k < 3; k++) {
    Person &p = P[k]; const Target &t = t50[k];
    float r = sqrtf((float)t.x * t.x + (float)t.y * t.y);
    bool valid = t.on && t.y > 100 && r < rangeMm + 300;
    if (valid) {
      if ((p.shown || p.hits > 0) && hypotf(t.x - p.x, t.y - p.y) > SAME_PERSON_MM) { p = Person(); }   // slot reused
      bool first = p.hits == 0 && !p.shown;
      float a = abs(t.v) >= 5 ? 0.5f : 0.25f;                       // moving: follow fast; slow: smooth more
      if (first) { p.x = t.x; p.y = t.y; } else { p.x += a * (t.x - p.x); p.y += a * (t.y - p.y); }
      p.v = t.v; p.miss = 0; p.held = false;
      if (p.hits < 20) p.hits++;
      if (abs(t.v) >= 5) p.slowSince = 0; else if (!p.slowSince) p.slowSince = now;
      p.still = p.slowSince && now - p.slowSince > 1500;
      if (p.hits >= SHOW_FRAMES) p.shown = true;
      memmove(p.hx + 1, p.hx, sizeof(int16_t) * 11); memmove(p.hy + 1, p.hy, sizeof(int16_t) * 11);
      p.hx[0] = (int16_t)p.x; p.hy[0] = (int16_t)p.y; if (p.hn < 12) p.hn++;
    } else {
      p.miss++;
      if (!p.shown) { if (p.hits > 0) p.hits--; continue; }
      if (p.miss < (p.slowSince ? GONE_FRAMES_SLOW : GONE_FRAMES)) continue;
      // the LD2450 lost them: keep them if the LD2412 still sees someone at that distance (standing still)
      if (ld12SeesAt(p.range())) { p.held = true; p.still = true; p.heldUntil = now + STILL_GRACE_MS; }
      else if (!p.held || now > p.heldUntil) p = Person();
    }
  }
  // two simple ghost rules, checked every frame
  for (int k = 0; k < 3; k++) {
    Person &p = P[k];
    p.ghost = fabsf(atan2f(p.x, p.y)) * RAD_TO_DEG > EDGE_DEG;
    for (int j = 0; j < 3 && !p.ghost; j++) {
      const Person &o = P[j];
      if (j == k || !o.shown || o.ghost) continue;
      float da = fabsf(atan2f(p.x, p.y) - atan2f(o.x, o.y)) * RAD_TO_DEG;
      if (da < BEHIND_DEG && p.range() > o.range() + BEHIND_MM) p.ghost = true;
    }
  }
}
bool drawn(const Person &p) { return p.shown && !p.ghost && !settling() && !ld12SaysNobody() && p.range() <= rangeMm + 300; }
int peopleCount() { int n = 0; for (const Person &p : P) if (drawn(p)) n++; return n; }

// ================================================================== buttons
uint8_t btnStable[4] = {1, 1, 1, 1}, btnLast[4] = {1, 1, 1, 1};
uint32_t btnT[4] = {0, 0, 0, 0};
bool btnPressed[4] = {false, false, false, false};
void readButtons() {
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) {
    uint8_t r = digitalRead(BTN_PINS[i]);
    if (r != btnLast[i]) { btnLast[i] = r; btnT[i] = now; }
    if (now - btnT[i] > 30 && r != btnStable[i]) { btnStable[i] = r; if (r == LOW) btnPressed[i] = true; }
  }
}
bool took(int i) { bool p = btnPressed[i]; btnPressed[i] = false; return p; }

// ================================================================== screen
enum Page { PG_VIEW, PG_HELP, PG_TEST };
int page = PG_VIEW;
float viewMm = RANGE_FAR_MM;                  // follows rangeMm smoothly: a range change is seen as a zoom
bool screenRot3 = !SCREEN_UPSIDE_DOWN;
char toastTxt[56] = ""; uint32_t toastUntil = 0; uint16_t toastCol = 0;
const uint16_t C_TXT = 0x7FF6, C_RED = ILI9341_RED, C_GREEN = 0x07E8, C_YEL = 0xFFE0, C_WHITE = 0xFFFF;
const uint16_t C_DIM = 0x7BEF, C_BAR = 0x0841, C_KEY = 0x10A2, C_KEYON = 0x0320, C_MOV = 0xFD20, C_STILL = 0x5DDF;
const uint16_t C_T[3] = {0xF9A9, 0xFE89, 0x07FF};

static inline int imax(int a, int b) { return a > b ? a : b; }
uint16_t darker(uint16_t c) { return (c >> 1) & 0x7BEF; }
void textC(const char *s, int cx, int y, int size, uint16_t col) {
  g->setTextSize(size); g->setTextColor(col);
  g->setCursor(cx - (int)strlen(s) * 3 * size, y); g->print(s);
}
void toast(const char *txt, uint16_t col) {
  snprintf(toastTxt, sizeof toastTxt, "%s", txt); toastUntil = millis() + 1800; toastCol = col;
  Serial.printf("# %s\n", txt);
}
void drawToast() {
  if (millis() > toastUntil || !toastTxt[0]) return;
  int w = (int)strlen(toastTxt) * 6 + 20; if (w > 316) w = 316;
  g->fillRoundRect(160 - w / 2, 34, w, 20, 5, 0x0000); g->drawRoundRect(160 - w / 2, 34, w, 20, 5, toastCol);
  textC(toastTxt, 160, 40, 1, toastCol);
}
// one label per button, directly above it; highlighted = the current choice
void softKeys(const char *a[4], const char *b[4], uint8_t onMask) {
  for (int i = 0; i < 4; i++) {
    int x = KEY_X[i] - KEY_W / 2; bool on = onMask & (1 << i);
    g->fillRoundRect(x, 213, KEY_W, 27, 4, on ? C_KEYON : C_KEY);
    if (on) g->drawRoundRect(x, 213, KEY_W, 27, 4, C_GREEN);
    bool two = b[i] && b[i][0];
    textC(a[i], KEY_X[i], two ? 215 : 219, 2, on ? C_WHITE : C_TXT);
    if (two) textC(b[i], KEY_X[i], 231, 1, on ? C_WHITE : C_DIM);
  }
  int x = KEY_X[3] + KEY_W / 2 + 6;                  // corner: are both radars sending data?
  g->setTextSize(1);
  g->setTextColor(ld50Alive() ? C_GREEN : C_RED); g->setCursor(x, 216); g->print(ld50Alive() ? "2450 ok" : "2450 --");
  if (USE_LD2412) { g->setTextColor(ld12Alive() ? C_GREEN : C_RED); g->setCursor(x, 228); g->print(ld12Alive() ? "2412 ok" : "2412 --"); }
  else { g->setTextColor(C_DIM); g->setCursor(x, 228); g->print("2412 off"); }
}
// PAGE goes VIEW -> HELP -> TEST -> VIEW; its label says where the next press goes
void keysFor(int pg) {
  const char *a[4] = {"FAR", "NEAR", pg == PG_VIEW ? "HELP" : pg == PG_HELP ? "TEST" : "BACK", "CLEAR"};
  const char *b[4] = {RANGE_FAR_TXT " m", RANGE_NEAR_TXT " m", "", "restart"};
  uint8_t on = rangeMm == RANGE_FAR_MM ? 1 : 2;
  if (pg != PG_VIEW) on |= 4;
  softKeys(a, b, on);
}

// ------------------------------------------------------------------ 3D view
float camYaw = 0;
P3 proj(float X, float Y, float Z) {
  float s = viewMm / 6000.0f;
  if (MIRROR_LEFT_RIGHT) X = -X;
  float piv = viewMm * 0.45f;
  float cyw = cosf(camYaw), syw = sinf(camYaw), py = Y - piv;
  float rx = X * cyw - py * syw, ry = X * syw + py * cyw + piv;
  float dy = ry + 1500 * s, dz = Z - 2600 * s;       // camera behind and above
  const float c = 0.788f, sn = 0.616f;               // looking down 38 degrees
  P3 p; p.d = dy * c - dz * sn; p.ok = p.d > 150 * s;
  if (!p.ok) return p;
  float yc = dy * sn + dz * c;
  p.x = 160 + (int)(150.0f * rx / p.d); p.y = 128 - (int)(150.0f * yc / p.d);
  return p;
}
void line3(float x0, float y0, float z0, float x1, float y1, float z1, uint16_t col) {
  P3 a = proj(x0, y0, z0), b = proj(x1, y1, z1);
  if (a.ok && b.ok) g->drawLine(a.x, a.y, b.x, b.y, col);
}
void floorArc(float r, uint16_t col) {
  for (int a = -60; a < 60; a += 5) {
    float t0 = a * DEG_TO_RAD, t1 = (a + 5) * DEG_TO_RAD;
    line3(r * sinf(t0), r * cosf(t0), 0, r * sinf(t1), r * cosf(t1), 0, col);
  }
}
void fillEll(int cx, int cy, int rx, int ry, uint16_t col) {
  if (rx < 1 || ry < 1) return;
  for (int dy = -ry; dy <= ry; dy++) {
    float f = 1.0f - (float)(dy * dy) / (float)(ry * ry);
    int w = (int)(rx * sqrtf(fmaxf(0, f)));
    g->drawFastHLine(cx - w, cy + dy, 2 * w + 1, col);
  }
}

void drawFloor(uint32_t now) {
  float R = viewMm;
  camYaw = 0.10f * sinf(now / 2400.0f);
  P3 o = proj(0, 0, 0);
  for (int a = -60; a < 60; a += 10) {
    float t0 = a * DEG_TO_RAD, t1 = (a + 10) * DEG_TO_RAD;
    P3 p0 = proj(R * sinf(t0), R * cosf(t0), 0), p1 = proj(R * sinf(t1), R * cosf(t1), 0);
    if (o.ok && p0.ok && p1.ok) g->fillTriangle(o.x, o.y, p0.x, p0.y, p1.x, p1.y, 0x0102);
  }
  int step = rangeMm > 3000 ? 1000 : 500;
  for (int r = step; r <= (int)R + 1; r += step) {
    floorArc(r, 0x0340);
    P3 lp = proj(r * sinf(50 * DEG_TO_RAD), r * cosf(50 * DEG_TO_RAD), 0);
    if (lp.ok) {
      g->setTextSize(1); g->setTextColor(0x0480); g->setCursor(lp.x + 2, lp.y - 4);
      if (r % 1000) g->printf("%.1fm", r / 1000.0f); else g->printf("%dm", r / 1000);
    }
  }
  floorArc(R, 0x05E0);
  for (int a = -60; a <= 60; a += 30) {
    float t = a * DEG_TO_RAD;
    line3(0, 0, 0, R * sinf(t), R * cosf(t), 0, (a == -60 || a == 60) ? 0x0460 : 0x0220);
  }
  float sw = sinf(now / 900.0f) * 60.0f * DEG_TO_RAD;
  for (int k = 0; k < 3; k++) {
    float t = sw - k * 0.04f; uint16_t col = k == 0 ? 0x07E0 : k == 1 ? 0x0560 : 0x0300;
    line3(0, 0, 0, R * sinf(t), R * cosf(t), 0, col);
  }
  if (o.ok) { g->fillTriangle(o.x - 7, o.y + 4, o.x + 7, o.y + 4, o.x, o.y - 6, C_TXT); textC("PULSE", o.x, o.y + 8, 1, C_DIM); }
}

void drawPeople(uint32_t now) {
  int order[3], n = 0; float depth[3];
  for (int i = 0; i < 3; i++) {
    if (!drawn(P[i])) continue;
    P3 b = proj(P[i].x, P[i].y, 0); if (!b.ok) continue;
    depth[i] = b.d; order[n++] = i;
  }
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++)
    if (depth[order[b]] > depth[order[a]]) { int t = order[a]; order[a] = order[b]; order[b] = t; }   // far ones first
  float k = sqrtf(viewMm / 6000.0f);
  for (int i = 0; i < n; i++) {
    const Person &p = P[order[i]];
    uint16_t col = C_T[order[i]];
    for (int h = p.hn - 1; h >= 1; h--) { P3 q = proj(p.hx[h], p.hy[h], 0); if (q.ok) g->fillCircle(q.x, q.y, 1, darker(col)); }
    P3 base = proj(p.x, p.y, 0), top = proj(p.x, p.y, 1400 * k);
    if (!base.ok || !top.ok) continue;
    int H = base.y - top.y, maxH = base.y - 46;
    if (H > maxH) H = imax(12, maxH);
    int w = imax(5, (int)(150.0f * 330 * k / base.d)); if (w > H * 2 / 7) w = imax(5, H * 2 / 7);
    int hr = imax(2, w * 3 / 8), headY = base.y - H + hr, bodyTop = headY + hr;
    fillEll(base.x, base.y, w, imax(1, w / 4), 0x0000);
    int ring = p.still ? (int)(w * (1.25f + 0.25f * sinf(now / 450.0f))) : (int)(w * (1.1f + 0.6f * ((now / 90) % 10) / 10.0f));
    int ry = imax(1, ring / 4);
    for (int a = 0; a < 360; a += 10) { float u = a * DEG_TO_RAD; g->drawPixel(base.x + (int)(ring * cosf(u)), base.y + (int)(ry * sinf(u)), col); }
    g->fillRoundRect(base.x - w / 2, bodyTop, w, imax(2, base.y - bodyTop), imax(1, w / 3), col);
    g->fillRect(base.x, bodyTop + 2, w / 2 - 1, imax(0, base.y - bodyTop - 4), darker(col));
    g->fillCircle(base.x, headY, hr, col);
    char lbl[20]; snprintf(lbl, sizeof lbl, "%.1f m%s", p.range() / 1000.0f, p.still ? " still" : "");
    textC(lbl, base.x, headY - hr - 11, 1, col);
  }
}

void drawView() {
  uint32_t now = millis();
  viewMm += (rangeMm - viewMm) * 0.25f;
  drawFloor(now);
  drawPeople(now);
  g->fillRect(0, 0, 320, 28, C_BAR);
  int n = peopleCount(); char big[24]; uint16_t col = C_DIM;
  if (settling()) { snprintf(big, sizeof big, "STARTING FRESH"); col = C_YEL; }
  else if (!ld50Alive()) { snprintf(big, sizeof big, "LD2450 NO DATA"); col = C_RED; }
  else if (n == 0) snprintf(big, sizeof big, "NOBODY IN VIEW");
  else { snprintf(big, sizeof big, n == 1 ? "1 PERSON" : "%d PEOPLE", n); col = C_GREEN; }
  g->setTextSize(2); g->setTextColor(col); g->setCursor(6, 7); g->print(big);
  g->setTextSize(1); g->setTextColor(C_DIM); g->setCursor(238, 10);
  g->printf("range %s m", rangeMm == RANGE_FAR_MM ? RANGE_FAR_TXT : RANGE_NEAR_TXT);
  if (now < 3000) {                                   // splash for the first seconds
    g->fillRoundRect(30, 60, 260, 90, 8, 0x0000); g->drawRoundRect(30, 60, 260, 90, 8, C_TXT);
    textC("PULSE", 160, 70, 3, C_TXT);
    textC("radar people sensing", 160, 100, 1, C_DIM);
    textC("by Luca Turea", 160, 114, 1, C_DIM);
  }
  keysFor(PG_VIEW);
  drawToast();
}

// TEST: exactly what each radar reports, no filtering (like the first test sketch)
void drawTest() {
  g->fillRect(0, 0, 320, 14, C_BAR);
  g->setTextSize(1); g->setTextColor(C_TXT); g->setCursor(4, 3); g->print("TEST: raw radar data, nothing filtered");
  // top: LD2450 seen from above, 6 m
  const int CX = 160, CY = 128, RR = 110;
  for (int m = 1; m <= 6; m++) {
    int r = RR * m / 6, px = 0, py = 0;
    for (int a = -60; a <= 60; a += 6) {
      float t = a * DEG_TO_RAD; int x = CX + (int)(r * sinf(t)), y = CY - (int)(r * cosf(t));
      if (a > -60) g->drawLine(px, py, x, y, 0x0300);
      px = x; py = y;
    }
    g->setTextColor(0x0400); g->setCursor(CX + 2, CY - r + 1); g->printf("%dm", m);
  }
  for (int k = 0; k < 3; k++) {
    const Target &t = t50[k];
    int tx = MIRROR_LEFT_RIGHT ? -t.x : t.x;
    g->setTextColor(C_T[k]); g->setCursor(4, 18 + k * 10);
    if (!ld50Alive()) { g->setTextColor(C_RED); g->print(k == 0 ? "LD2450: no data (TX->16, RX->15, 5V)" : ""); continue; }
    if (!t.on) { g->printf("T%d  -", k + 1); continue; }
    g->printf("T%d  x %5d  y %5d mm  %4d cm/s", k + 1, t.x, t.y, t.v);
    int sx = CX + tx * RR / 6000, sy = CY - t.y * RR / 6000;
    if (sy > 14 && sy < 140) { g->fillCircle(sx, sy, 4, C_T[k]); if (drawn(P[k])) g->drawCircle(sx, sy, 7, C_WHITE); }
  }
  g->setTextColor(C_DIM); g->setCursor(226, 114); g->printf("%lu frames/s", (unsigned long)fps50);
  g->setCursor(208, 126); g->print("white ring = drawn");
  // bottom: LD2412 own decision
  int y = 146;
  g->drawFastHLine(0, y - 4, 320, 0x2104);
  if (!USE_LD2412) {
    g->setTextColor(C_DIM); g->setCursor(4, y); g->print("LD2412: switched off in the code (USE_LD2412 = false)");
  } else if (!ld12Alive()) {
    g->setTextColor(C_RED); g->setCursor(4, y); g->printf("LD2412: no data, trying %lu baud (TX->18, RX->17)", (unsigned long)BAUDS[baudIdx]);
  } else {
    g->setTextColor(st12 ? C_GREEN : C_DIM); g->setTextSize(2); g->setCursor(4, y); g->printf("LD2412: %s", ST_TXT[st12]);
    g->setTextSize(1); y += 22;
    g->setTextColor(C_MOV); g->setCursor(4, y); g->printf("moving %4.1f m", mov12 / 100.0f);
    g->drawRect(100, y - 1, 120, 9, C_DIM); g->fillRect(101, y, (st12 & 1) ? movE12 * 118 / 100 : 0, 7, C_MOV);
    g->setCursor(226, y); g->printf("energy %d", movE12); y += 13;
    g->setTextColor(C_STILL); g->setCursor(4, y); g->printf("still  %4.1f m", still12 / 100.0f);
    g->drawRect(100, y - 1, 120, 9, C_DIM); g->fillRect(101, y, (st12 & 2) ? stillE12 * 118 / 100 : 0, 7, C_STILL);
    g->setCursor(226, y); g->printf("energy %d", stillE12);
    if (ld12SaysNobody()) { g->setTextColor(C_YEL); g->setCursor(4, y + 12); g->print("says nobody for 3 s: LD2450 points not drawn"); }
  }
  keysFor(PG_TEST);
  drawToast();
}

void drawHelp() {
  g->fillRect(0, 0, 320, 20, C_BAR);
  g->setTextSize(2); g->setTextColor(C_TXT); g->setCursor(6, 3); g->print("HELP");
  g->setTextSize(1); g->setTextColor(C_DIM); g->setCursor(70, 7); g->print("nothing is recorded or saved");
  int y = 28;
  auto line = [&](uint16_t c, const char *s) { g->setTextColor(c); g->setCursor(6, y); g->print(s); y += 11; };
  line(C_WHITE, "Each figure = a person the LD2450 radar tracks.");
  line(C_WHITE, "The number above it = distance from PULSE.");
  line(C_WHITE, "\"still\" = standing still. The LD2450 sees still");
  line(C_WHITE, "  people less well: they may fade after 1.5 s.");
  line(C_DIM,   "Height is drawn; the radar measures floor position.");
  y += 6;
  line(C_GREEN, "FAR   show people up to " RANGE_FAR_TXT " m");
  line(C_GREEN, "NEAR  show people up to " RANGE_NEAR_TXT " m (best for a demo)");
  line(C_GREEN, "PAGE  help -> radar test -> back");
  line(C_GREEN, "CLEAR start fresh after moving PULSE");
  y += 6;
  line(C_YEL, "Radar only works while PULSE is NOT moving:");
  line(C_YEL, "  put it down, press CLEAR, then watch.");
  line(C_TXT, (String("Live view: ") + webHint).c_str());
  line(C_TXT, (String("  then open http://") + webAddr).c_str());
  keysFor(PG_HELP);
  drawToast();
}

void drawDisplay() {
  if (!g) return;
  g->fillScreen(ILI9341_BLACK);
  if (page == PG_HELP) drawHelp(); else if (page == PG_TEST) drawTest(); else drawView();
  if (canvas) tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

// ================================================================== input
// CLEAR: for a new position. Wipes everyone, restarts the LD2450 (fresh internal tracking) and waits a
// moment so the device can be put down before anything is drawn again.
void clearAll() {
  for (Person &p : P) p = Person();
  page = PG_VIEW;
  const uint8_t on[2] = {0x01, 0x00};
  bool ok = radarCmd(ld50, 0xFF, on, 2) && radarCmd(ld50, 0xA3, nullptr, 0);   // config mode, restart
  settleUntil = millis() + SETTLE_MS;
  toast(ok ? "Cleared. Put PULSE down and step back" : "Cleared (radar restart not confirmed)", C_GREEN);
}
uint32_t zPressed = 0;
void handleInput() {
  readButtons();
  if (took(B_FAR)) { rangeMm = RANGE_FAR_MM; toast("Showing people up to " RANGE_FAR_TXT " m", C_GREEN); }
  if (took(B_NEAR)) { rangeMm = RANGE_NEAR_MM; toast("Showing people up to " RANGE_NEAR_TXT " m", C_GREEN); }
  if (took(B_PAGE)) page = (page + 1) % 3;                     // VIEW -> HELP -> TEST -> VIEW
  if (took(B_ACTION)) clearAll();
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'd') debugLine = !debugLine;
  if (c == 'L') { testLog = !testLog; if (testLog) Serial.println("LOG,ms,drawn,raw50,ld12,mov_cm,still_cm,range_mm,x1,y1,x2,y2,x3,y3"); }
  if (c == 'f') { screenRot3 = !screenRot3; tft.setRotation(screenRot3 ? 3 : 1); }
  if (c == '1') toast(radarDo(ld50, 0x80, false) ? "LD2450: single-target mode" : "LD2450 did not answer (RX wire?)", C_YEL);
  if (c == '3') toast(radarDo(ld50, 0x90, false) ? "LD2450: multi-target mode" : "LD2450 did not answer (RX wire?)", C_YEL);
  if (c == 'Z') {
    if (millis() - zPressed > 5000) { zPressed = millis(); Serial.println("# press Z again within 5 s to reset BOTH radars to factory settings"); return; }
    zPressed = 0;
    bool a = radarDo(ld50, 0xA2, true), b = USE_LD2412 ? radarDo(ld12, 0xA2, true) : true;
    Serial.printf("# factory reset: LD2450 %s, LD2412 %s. They restart now.\n", a ? "OK" : "no answer", b ? "OK" : "no answer");
    toast(a && b ? "Both radars reset to factory settings" : "Reset: a radar did not answer", a && b ? C_GREEN : C_RED);
    baudLocked = false; startBaud(baudIdx);
  }
}

// Evaluation test log: positions only (no identities). Printed to the laptop over USB; PULSE saves nothing.
void printTestLog() {
  int raw = 0; for (const Target &t : t50) if (t.on) raw++;
  Serial.printf("LOG,%lu,%d,%d,%d,%d,%d,%d", (unsigned long)millis(), peopleCount(), ld50Alive() ? raw : -1,
                ld12Alive() ? st12 : -1, mov12, still12, rangeMm);
  for (const Person &p : P) { if (drawn(p)) Serial.printf(",%d,%d", (int)p.x, (int)p.y); else Serial.print(",,"); }
  Serial.println();
}
void printDebug() {
  Serial.printf("LD2450 %lu/s:", (unsigned long)fps50);
  for (int k = 0; k < 3; k++) {
    if (t50[k].on) Serial.printf(" T%d x=%d y=%d v=%d%s", k + 1, t50[k].x, t50[k].y, t50[k].v, drawn(P[k]) ? " DRAWN" : "");
    else if (drawn(P[k])) Serial.printf(" T%d (held: still)", k + 1);
    else Serial.printf(" T%d -", k + 1);
  }
  if (!USE_LD2412) Serial.println(" | LD2412 off");
  else if (ld12Alive()) Serial.printf(" | LD2412 %s mov=%dcm(%u) still=%dcm(%u)%s\n", ST_TXT[st12], mov12, movE12, still12, stillE12,
                                 ld12SaysNobody() ? " -> hiding LD2450 points" : "");
  else Serial.println(" | LD2412 no data");
}

// ================================================================== live web viewer
// The page asks /data 10 times a second and draws the same 3D view in the browser. Nothing is stored.
WebServer server(80);
const char PAGE[] = R"rawliteral(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>PULSE live</title>
<style>
html,body{margin:0;height:100%;background:#020a06;color:#8fffc4;font-family:ui-monospace,Menlo,Consolas,monospace}
#top{display:flex;flex-wrap:wrap;align-items:baseline;gap:6px 18px;padding:10px 16px;background:#06180e;border-bottom:1px solid #134d2c}
#count{font-size:28px;font-weight:bold;white-space:nowrap}#st{font-size:13px;color:#6b9}
#c{width:100%;height:calc(100% - 150px);display:block}
#bot{display:flex;gap:8px 14px;align-items:center;padding:8px 16px;font-size:12px;color:#6b9;flex-wrap:wrap}
button{background:#0b2a1a;color:#8fffc4;border:1px solid #2f8a5a;border-radius:6px;padding:6px 12px;font:inherit}
</style></head><body>
<div id="top"><span id="count">connecting...</span><span id="st"></span></div>
<canvas id="c"></canvas>
<div id="bot"><button id="raw">show raw radar points</button>
<span>Live view only: nothing is recorded or saved. Height of figures is drawn; the radar measures floor position.</span></div>
<script>
const c=document.getElementById('c'),g=c.getContext('2d');
const COL=['#ff5a4a','#ffd24a','#3cf0ff'];
let W=0,H=0,D=null,last=0,view=5000,showRaw=false,ok=false;
let disp=[null,null,null],trail=[[],[],[]];
document.getElementById('raw').onclick=e=>{showRaw=!showRaw;e.target.textContent=showRaw?'hide raw radar points':'show raw radar points';};
function size(){const r=devicePixelRatio||1;W=c.width=c.clientWidth*r;H=c.height=c.clientHeight*r;}
addEventListener('resize',size);size();
function proj(X,Y,Z,yaw){const s=view/6000,piv=view*0.45,cy=Math.cos(yaw),sy=Math.sin(yaw),py=Y-piv;
 if(D&&D.mir)X=-X;const rx=X*cy-py*sy,ry=X*sy+py*cy+piv,dy=ry+1500*s,dz=Z-2600*s,d=dy*0.788-dz*0.616;
 if(d<150*s)return null;const yc=dy*0.616+dz*0.788,f=Math.min(H*0.62,W*0.47);return{x:W/2+f*rx/d,y:H*0.55-f*yc/d,d};}
function line3(a,b,yaw){const p=proj(a[0],a[1],a[2],yaw),q=proj(b[0],b[1],b[2],yaw);if(p&&q){g.beginPath();g.moveTo(p.x,p.y);g.lineTo(q.x,q.y);g.stroke();}}
function arc(r,yaw){g.beginPath();let first=true;for(let a=-60;a<=60;a+=3){const t=a*Math.PI/180,p=proj(r*Math.sin(t),r*Math.cos(t),0,yaw);if(!p)continue;if(first){g.moveTo(p.x,p.y);first=false;}else g.lineTo(p.x,p.y);}g.stroke();}
function draw(t){
 const k=(devicePixelRatio||1);
 if(D)view+=(D.range-view)*0.15;
 const yaw=0.10*Math.sin(t/2400),R=view;
 g.fillStyle='#020a06';g.fillRect(0,0,W,H);
 // floor
 g.beginPath();const o=proj(0,0,0,yaw);g.moveTo(o.x,o.y);
 for(let a=-60;a<=60;a+=3){const u=a*Math.PI/180,p=proj(R*Math.sin(u),R*Math.cos(u),0,yaw);if(p)g.lineTo(p.x,p.y);}
 g.closePath();g.fillStyle='#062314';g.fill();
 const step=(D&&D.range<=3000)?500:1000;g.lineWidth=k;g.font=(12*k)+'px monospace';
 for(let r=step;r<=R+1;r+=step){g.strokeStyle='#1d6b40';arc(r,yaw);const u=50*Math.PI/180,p=proj(r*Math.sin(u),r*Math.cos(u),0,yaw);
  if(p){g.fillStyle='#3a9a64';g.fillText((r%1000?(r/1000).toFixed(1):r/1000)+' m',p.x+4*k,p.y-4*k);}}
 g.strokeStyle='#3fd27f';g.lineWidth=2*k;arc(R,yaw);g.lineWidth=k;
 for(const a of[-60,-30,0,30,60]){const u=a*Math.PI/180;g.strokeStyle=Math.abs(a)==60?'#2a8a52':'#123d24';line3([0,0,0],[R*Math.sin(u),R*Math.cos(u),0],yaw);}
 const sw=Math.sin(t/900)*60*Math.PI/180;for(let i=0;i<4;i++){g.strokeStyle=['#5dff9a','#2fbf6a','#1a7a44','#0f4a2a'][i];g.lineWidth=(2-i*0.4)*k;
  const u=sw-i*0.04;line3([0,0,0],[R*Math.sin(u),R*Math.cos(u),0],yaw);}g.lineWidth=k;
 g.fillStyle='#8fffc4';g.beginPath();g.moveTo(o.x-9*k,o.y+5*k);g.lineTo(o.x+9*k,o.y+5*k);g.lineTo(o.x,o.y-8*k);g.fill();
 g.fillStyle='#6b9';g.textAlign='center';g.fillText('PULSE',o.x,o.y+20*k);
 const fresh=D&&performance.now()-last<1500&&D.age<1000;
 if(fresh&&showRaw)D.raw.forEach((q,i)=>{if(!q)return;const p=proj(q[0],q[1],0,yaw);if(!p)return;g.strokeStyle=COL[i];g.beginPath();g.ellipse(p.x,p.y,7*k,3*k,0,0,7);g.stroke();
  g.fillStyle=COL[i];g.fillText('raw T'+(i+1),p.x,p.y+16*k);});
 // people, far first
 const people=[];
 for(let i=0;i<3;i++){const q=fresh?D.p.find(e=>e[3]==i):null;
  if(!q){disp[i]=null;trail[i]=[];continue;}
  if(!disp[i])disp[i]={x:q[0],y:q[1]};disp[i].x+=(q[0]-disp[i].x)*0.25;disp[i].y+=(q[1]-disp[i].y)*0.25;
  const b=proj(disp[i].x,disp[i].y,0,yaw);if(b)people.push({i,b,still:q[2],x:disp[i].x,y:disp[i].y});}
 people.sort((a,b)=>b.b.d-a.b.d);
 const kk=Math.sqrt(view/6000);
 for(const P of people){const col=COL[P.i],b=P.b,top=proj(P.x,P.y,1400*kk,yaw);if(!top)continue;
  trail[P.i].forEach((q,j)=>{const p=proj(q[0],q[1],0,yaw);if(!p)return;g.globalAlpha=0.15+0.5*j/trail[P.i].length;g.fillStyle=col;g.beginPath();g.arc(p.x,p.y,2*k,0,7);g.fill();});g.globalAlpha=1;
  let h=b.y-top.y;const maxH=b.y-H*0.12;if(h>maxH)h=Math.max(20,maxH);
  let w=Math.max(8*k,Math.min(h*0.29,(Math.min(H*0.62,W*0.47))*330*kk/b.d));const hr=w*0.38,headY=b.y-h+hr,bodyTop=headY+hr;
  g.fillStyle='rgba(0,0,0,0.7)';g.beginPath();g.ellipse(b.x,b.y,w,w/4,0,0,7);g.fill();
  const ring=P.still?w*(1.25+0.25*Math.sin(t/450)):w*(1.1+0.6*((t/90)%10)/10);g.strokeStyle=col;g.beginPath();g.ellipse(b.x,b.y,ring,ring/4,0,0,7);g.stroke();
  const grd=g.createLinearGradient(b.x-w/2,0,b.x+w/2,0);grd.addColorStop(0,col);grd.addColorStop(0.55,col);grd.addColorStop(1,'#000');
  g.fillStyle=grd;g.beginPath();g.roundRect(b.x-w/2,bodyTop,w,b.y-bodyTop,w/3);g.fill();
  g.fillStyle=col;g.beginPath();g.arc(b.x,headY,hr,0,7);g.fill();
  g.font='bold '+(13*k)+'px monospace';g.fillText((Math.hypot(P.x,P.y)/1000).toFixed(1)+' m'+(P.still?'  still':''),b.x,headY-hr-8*k);g.font=(12*k)+'px monospace';}
 g.textAlign='left';
 if(D&&D.settle){g.fillStyle='#ffe066';g.font='bold '+(18*k)+'px monospace';g.textAlign='center';g.fillText('Starting fresh: put PULSE down and step back',W/2,H*0.12);g.textAlign='left';}
 requestAnimationFrame(draw);}
async function poll(){
 try{const r=await fetch('/data',{cache:'no-store'});D=await r.json();last=performance.now();ok=true;
  D.p.forEach(q=>{const tr=trail[q[3]];tr.push([q[0],q[1]]);if(tr.length>14)tr.shift();});
  const n=D.n;document.getElementById('count').textContent=D.settle?'STARTING FRESH':D.age>1000?'LD2450 NO DATA':n==0?'NOBODY IN VIEW':n==1?'1 PERSON':n+' PEOPLE';
  document.getElementById('count').style.color=D.settle?'#ffe066':D.age>1000?'#ff5a4a':n?'#5dff9a':'#6b9';
  document.getElementById('st').textContent='range '+(D.range/1000)+' m   |   LD2450 '+(D.age<1000?'ok':'no data')+'   |   LD2412 '+D.l12;
 }catch(e){ok=false;document.getElementById('count').textContent='connection lost';document.getElementById('count').style.color='#ff5a4a';
  document.getElementById('st').textContent='is this phone/laptop still on the PULSE Wi-Fi?';}
 setTimeout(poll,100);}
poll();requestAnimationFrame(draw);
</script></body></html>)rawliteral";

void handleData() {
  char buf[400];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"range\":%d,\"mir\":%d,\"settle\":%d,\"n\":%d,\"l12\":\"%s\",\"p\":[",
                   (unsigned long)(millis() - last50), rangeMm, MIRROR_LEFT_RIGHT ? 1 : 0, settling() ? 1 : 0, peopleCount(),
                   !USE_LD2412 ? "off" : !ld12Alive() ? "no data" : ST_TXT[st12]);
  bool firstP = true;
  for (int k = 0; k < 3; k++) {
    const Person &p = P[k]; if (!drawn(p)) continue;
    n += snprintf(buf + n, sizeof buf - n, "%s[%d,%d,%d,%d]", firstP ? "" : ",", (int)p.x, (int)p.y, p.still ? 1 : 0, k);
    firstP = false;
  }
  n += snprintf(buf + n, sizeof buf - n, "],\"raw\":[");
  for (int k = 0; k < 3; k++) {
    if (t50[k].on && ld50Alive()) n += snprintf(buf + n, sizeof buf - n, "%s[%d,%d,%d]", k ? "," : "", t50[k].x, t50[k].y, t50[k].v);
    else n += snprintf(buf + n, sizeof buf - n, "%snull", k ? "," : "");
  }
  snprintf(buf + n, sizeof buf - n, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void startWeb() {
  bool home = false;
  if (strlen(WIFI_SSID) > 0) {
    tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(20, 100); tft.print("Joining Wi-Fi...");
    WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID, WIFI_PASS);
    for (int i = 0; i < 20 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    home = WiFi.status() == WL_CONNECTED;
  }
  if (home) { webAddr = WiFi.localIP().toString(); webHint = String("same Wi-Fi as PULSE (") + WIFI_SSID + ")"; }
  else {
    WiFi.disconnect(true); WiFi.mode(WIFI_AP); WiFi.softAP(AP_SSID, AP_PASS);
    webAddr = WiFi.softAPIP().toString(); webHint = String("join Wi-Fi ") + AP_SSID + " / " + AP_PASS;
  }
  MDNS.begin("pulse");                          // also http://pulse.local on most laptops and iPhones
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/data", handleData);
  server.begin();
  Serial.printf("# live viewer: %s, then open http://%s\n", webHint.c_str(), webAddr.c_str());
}

// ================================================================== setup / loop
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_CS, OUTPUT); digitalWrite(TOUCH_CS, HIGH);   // keep the touch chip off the display's SPI bus
  for (int i = 0; i < 4; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  ld50.setRxBufferSize(4096); ld50.begin(256000, SERIAL_8N1, LD50_RX, LD50_TX);
  if (USE_LD2412) startBaud(0);
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(TFT_SPI_HZ); tft.setRotation(screenRot3 ? 3 : 1);
  tft.fillScreen(ILI9341_BLACK);
  canvas = new GFXcanvas16(320, 240);
  if (canvas && canvas->getBuffer()) g = canvas;
  else { delete canvas; canvas = nullptr; g = &tft; Serial.println("# no PSRAM for a screen buffer: set Tools > PSRAM > OPI PSRAM"); }
  startWeb();
  Serial.printf("# PULSE v6.3: LD2450%s.", USE_LD2412 ? " + LD2412" : " only (LD2412 off)");
  Serial.println(" d = print radar data, 1/3 = LD2450 single/multi target, Z Z = factory reset radars");
}

void loop() {
  read50();
  if (USE_LD2412) read12();
  server.handleClient();
  handleInput();
  if (new50) { new50 = false; updatePeople(); }
  uint32_t now = millis();
  static uint32_t tDraw = 0, tSec = 0, framesBefore = 0;
  if (now - tSec >= 1000) { tSec = now; fps50 = frames50 - framesBefore; framesBefore = frames50; if (debugLine) printDebug(); if (testLog) printTestLog(); }
  if (now - tDraw >= (canvas ? 66u : 250u)) { tDraw = now; drawDisplay(); }
}

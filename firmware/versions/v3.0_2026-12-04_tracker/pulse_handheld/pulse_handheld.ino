// =====================================================================================
// PULSE handheld firmware v3  (UCL CASA0016)  -  one program for the whole device
// =====================================================================================
// What changed from v2 (reliability):
//  * LD2450: a real tracker. Each radar report is matched to the nearest existing track (not the radar's
//    slot number), positions are smoothed, a target must be seen in 3 reports before it is shown, and a
//    track survives short dropouts (0.7 s) instead of blinking. Labels: person (moving), still,
//    static? (has not moved for 30 s: furniture/fan/reflection), object? (too fast for a person).
//  * LD2412: moving/still must be reported in 2/3 frames in a row to switch on, and absent for
//    0.8 s / 1.5 s to switch off. Distances are smoothed.
//  * Wi-Fi: only the 52 real subcarriers are used (DC and guard bands skipped); motion is a robust spread
//    (median absolute deviation) over 1 s, so single glitches do not trigger it; threshold from the still
//    calibration; 3 checks in a row to switch on, 10 to switch off.
//  * Summary line: "movement out of view" is only shown if neither radar has seen anyone for 2 s
//    (stops false alarms just after someone walks out of the radar's view) and is held for 3 s.
//    New "MOVEMENT NEARBY" when the LD2412 sees motion that the LD2450 does not.
//  * Buttons are the main controls. Tapping the screen also changes page, but touch switches itself
//    off if its pin looks stuck. Display SPI at 40 MHz (faster, smoother).
//  * Serial key d = live debug line once a second (shown only, never saved).
//
// Sensors (pins as on carrier PCB v0.2):
//   HLK-LD2450  tracking radar   UART2  radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud
//   HLK-LD2412  presence radar   UART1  radar TX -> GPIO18, radar RX <- GPIO17, OUT -> GPIO8 (baud auto)
//   Wi-Fi CSI   motion sensing   one-device mode (pings your router) or beacon mode (csi_tx.ino)
//   INA219      current monitor  I2C SDA GPIO41, SCL GPIO42
//   ILI9341     2.8" display     CS 10, DC 9, RST 14, MOSI 11, SCK 12; touch CS 47 (held high), IRQ 39
//   Buttons     UP 4, DOWN 5, SELECT 6, BACK 7 (to GND when pressed)
//
// Buttons:   SEL = next page.  RADAR page: UP/DOWN = range 3/6 m, BACK = mirror left/right.
//            WI-FI page: BACK = recalibrate (keep the room still for 10 s).
//            STATUS page: BACK = forget static spots and restart the tracker.
// Serial (115200): s page, r range, m mirror, c recalibrate, d debug line on/off.
//
// Nothing is saved or logged. Libraries: "Adafruit ILI9341", "Adafruit GFX Library".
// Board: ESP32S3 Dev Module | PSRAM: OPI PSRAM | Flash 16MB | Partition: default.
// Honesty: labels are movement rules, not a person classifier; the LD2412 gives distance only;
// Wi-Fi senses motion, not position, and only works while the device itself is not moving.
// Use only with people who know they are being sensed.
// =====================================================================================
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include "ping/ping_sock.h"
#include <algorithm>

// ------------------------------------------------------------------ settings
static const char *WIFI_SSID = "";          // <- your home Wi-Fi name (2.4 GHz). Empty = beacon mode
static const char *WIFI_PASS = "";          // <- its password (keep it in this file only)
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";
static const uint32_t TFT_SPI_HZ = 40000000;  // drop to 20000000 if the screen shows noise
static const bool TOUCH_ENABLED = true;       // tap the screen = next page

// LD2450 tracker
static const int MAX_RANGE_MM = 6500, MIN_Y_MM = 200;
static const float MAX_ANGLE_DEG = 62;        // the radar's view is about +-60 degrees
static const int GATE_MM = 800;               // a report further than this from every track starts a new one
static const int CONFIRM_HITS = 3;            // reports needed before a track is shown
static const uint32_t COAST_MS = 700;         // keep a track through dropouts this long
static const float SMOOTH = 0.4f;             // position smoothing (0..1, higher = follows faster)
static const int MOVE_CMS = 8;                // radar speed above this = moving
static const int ANCHOR_MM = 200;             // moving further than this from the last resting point = moving
static const uint32_t STILL_AFTER_MS = 1500;  // no movement this long -> "still"
static const uint32_t STATIC_AFTER_MS = 30000;// no movement this long -> "static?" (not counted as a person)
static const int FAST_CMS = 300;              // faster than this -> "object?"

// LD2412 filtering
static const uint32_t LD2412_BAUDS[] = {115200, 256000, 57600, 38400, 9600};
static const int MOV12_ON = 2, STILL12_ON = 3;          // frames in a row to switch on
static const uint32_t MOV12_OFF_MS = 800, STILL12_OFF_MS = 1500;

// Wi-Fi CSI
static const uint8_t CSI_CHANNEL = 6;
static const uint32_t PING_MS = 10, CSI_CAL_MS = 10000;
static const float CSI_P95_MULT = 1.5f;
static const int CSI_ON_HITS = 3, CSI_OFF_HITS = 10;
static const int CSI_MIN_PPS = 20;

// summary line
static const uint32_t HOLD_IN_MS = 1000, HOLD_OUT_MS = 3000, RADAR_GUARD_MS = 2000;

// ------------------------------------------------------------------ pins
static const int LD2450_RX = 16, LD2450_TX = 15, LD2412_RX = 18, LD2412_TX = 17, LD2412_OUT = 8;
static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13;
static const int TOUCH_CS = 47, TOUCH_IRQ = 39;
static const int I2C_SDA = 41, I2C_SCL = 42;
static const int BTN_PINS[4] = {4, 5, 6, 7};
enum { B_UP, B_DOWN, B_SEL, B_BACK };

HardwareSerial ld50(2), ld12(1);
WebServer server(80);
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;
Adafruit_GFX *g = nullptr;
bool debugLine = false;

// ================================================================== LD2450: parser
uint32_t last50 = 0, frames50 = 0, fps50 = 0;
uint8_t f50[30]; int i50 = 0;
struct Meas { int x, y, v; };
// (types are defined before any function so the Arduino IDE's automatic declarations compile)
enum Label : uint8_t { L_NONE, L_PERSON, L_STILL, L_STATIC, L_FAST };
const char *LABEL_TXT[] = {"", "person", "still", "static?", "object?"};
static const int MAX_TRK = 4, TRAIL = 16;
struct Track {
  bool used = false, confirmed = false;
  uint8_t id = 0, label = L_NONE;
  float x = 0, y = 0;  int v = 0;
  int hits = 0;
  uint32_t born = 0, seen = 0, restSince = 0;
  float ax = 0, ay = 0;                    // resting point (anchor)
  int16_t hx[TRAIL], hy[TRAIL]; uint8_t hn = 0;
};
Track trk[MAX_TRK];
uint8_t nextId = 1;
uint32_t tracksMade = 0;
void onFrame50(const Meas *m, int n);

int dec50(uint16_t raw) { int v = raw & 0x7FFF; return (raw & 0x8000) ? v : -v; }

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
        Meas m[3]; int n = 0;
        for (int t = 0; t < 3; t++) {
          const uint8_t *p = f50 + 4 + t * 8;
          uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), rr = p[6] | (p[7] << 8);
          if (rx == 0 && ry == 0 && rs == 0 && rr == 0) continue;
          int x = dec50(rx), y = dec50(ry), v = dec50(rs);
          float range = hypotf(x, y), ang = atan2f(fabsf(x), y) * RAD_TO_DEG;
          if (y < MIN_Y_MM || range > MAX_RANGE_MM || ang > MAX_ANGLE_DEG) continue;   // outside the useful view
          m[n++] = {x, y, v};
        }
        frames50++; last50 = millis();
        onFrame50(m, n);
      }
      i50 = 0;
    }
  }
}

// ================================================================== LD2450: tracker

void labelTrack(Track &t, uint32_t now) {
  if (abs(t.v) > FAST_CMS) { t.label = L_FAST; return; }
  if (hypotf(t.x - t.ax, t.y - t.ay) > ANCHOR_MM) { t.ax = t.x; t.ay = t.y; t.restSince = now; }
  bool moving = abs(t.v) >= MOVE_CMS || now - t.restSince < STILL_AFTER_MS;
  if (moving) t.label = L_PERSON;
  else if (now - t.restSince > STATIC_AFTER_MS) t.label = L_STATIC;
  else t.label = L_STILL;
}

void onFrame50(const Meas *m, int n) {
  uint32_t now = millis();
  bool mUsed[3] = {false, false, false}, tUsed[MAX_TRK] = {false};
  // greedy nearest-neighbour matching: repeatedly take the closest (track, report) pair inside the gate
  for (;;) {
    int bt = -1, bm = -1; float bd = GATE_MM;
    for (int t = 0; t < MAX_TRK; t++) {
      if (!trk[t].used || tUsed[t]) continue;
      for (int k = 0; k < n; k++) {
        if (mUsed[k]) continue;
        float d = hypotf(m[k].x - trk[t].x, m[k].y - trk[t].y);
        if (d < bd) { bd = d; bt = t; bm = k; }
      }
    }
    if (bt < 0) break;
    Track &t = trk[bt]; const Meas &r = m[bm];
    tUsed[bt] = mUsed[bm] = true;
    t.x += SMOOTH * (r.x - t.x); t.y += SMOOTH * (r.y - t.y);
    t.v = (t.v + r.v) / 2;
    t.hits++; t.seen = now;
    if (t.hits >= CONFIRM_HITS) t.confirmed = true;
    memmove(t.hx + 1, t.hx, sizeof(int16_t) * (TRAIL - 1)); t.hx[0] = (int16_t)t.x;
    memmove(t.hy + 1, t.hy, sizeof(int16_t) * (TRAIL - 1)); t.hy[0] = (int16_t)t.y;
    if (t.hn < TRAIL) t.hn++;
    labelTrack(t, now);
  }
  // reports nobody claimed start new (unconfirmed) tracks
  for (int k = 0; k < n; k++) {
    if (mUsed[k]) continue;
    int slot = -1;
    for (int t = 0; t < MAX_TRK; t++) if (!trk[t].used) { slot = t; break; }
    if (slot < 0) {                                       // full: replace the oldest unconfirmed track, if any
      uint32_t oldest = 0;
      for (int t = 0; t < MAX_TRK; t++) if (!trk[t].confirmed && now - trk[t].seen >= oldest) { oldest = now - trk[t].seen; slot = t; }
      if (slot < 0) continue;
    }
    Track &t = trk[slot];
    t = Track();
    t.used = true; t.id = nextId++; if (nextId == 0) nextId = 1;
    t.x = t.ax = m[k].x; t.y = t.ay = m[k].y; t.v = m[k].v;
    t.hits = 1; t.born = t.seen = t.restSince = now;
    t.hx[0] = m[k].x; t.hy[0] = m[k].y; t.hn = 1;
    tracksMade++;
  }
}

void tracksHousekeeping() {
  uint32_t now = millis();
  for (int t = 0; t < MAX_TRK; t++) {
    if (!trk[t].used) continue;
    uint32_t age = now - trk[t].seen;
    if (age > COAST_MS || (!trk[t].confirmed && age > 400)) trk[t].used = false;
    else labelTrack(trk[t], now);
  }
}
void resetTracks() { for (int t = 0; t < MAX_TRK; t++) trk[t].used = false; }
bool countsAsPerson(const Track &t) { return t.used && t.confirmed && (t.label == L_PERSON || t.label == L_STILL); }

// ================================================================== LD2412
struct { uint8_t state = 0; int movCm = 0, stillCm = 0; uint8_t movE = 0, stillE = 0; uint32_t last = 0, frames = 0; } p12;
uint8_t f12[64]; int i12 = 0, len12 = 0;
int b12Idx = 0; bool b12Locked = false; uint32_t b12Tried = 0;
bool moving12 = false, still12 = false;
float movCmF = 0, stillCmF = 0;
int movRun = 0, stillRun = 0;
uint32_t lastMov12 = 0, lastStill12 = 0;
const char *P12_TXT[] = {"nobody", "moving", "still", "moving + still"};

void start12() {
  ld12.end(); ld12.setRxBufferSize(2048);
  ld12.begin(LD2412_BAUDS[b12Idx], SERIAL_8N1, LD2412_RX, LD2412_TX);
  b12Tried = millis(); i12 = 0;
}

void onFrame12() {
  uint32_t now = millis();
  if (p12.state & 1) {
    movRun++; lastMov12 = now;
    movCmF = (movRun == 1 || !moving12) ? p12.movCm : movCmF + 0.35f * (p12.movCm - movCmF);
    if (movRun >= MOV12_ON) moving12 = true;
  } else movRun = 0;
  if (p12.state & 2) {
    stillRun++; lastStill12 = now;
    stillCmF = (stillRun == 1 || !still12) ? p12.stillCm : stillCmF + 0.25f * (p12.stillCm - stillCmF);
    if (stillRun >= STILL12_ON) still12 = true;
  } else stillRun = 0;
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
    if (i12 == 6) { len12 = f12[4] | (f12[5] << 8); if (len12 < 9 || len12 > 50) i12 = 0; continue; }
    if (i12 > 6 && i12 == 6 + len12 + 4) {
      const uint8_t *d = f12 + 6;
      bool tail = f12[i12 - 4] == 0xF8 && f12[i12 - 3] == 0xF7 && f12[i12 - 2] == 0xF6 && f12[i12 - 1] == 0xF5;
      if (tail && d[1] == 0xAA) {
        p12.state = d[2] & 3; p12.movCm = d[3] | (d[4] << 8); p12.movE = d[5];
        p12.stillCm = d[6] | (d[7] << 8); p12.stillE = d[8]; p12.last = millis(); p12.frames++;
        if (!b12Locked) { b12Locked = true; Serial.printf("# LD2412 found at %lu baud\n", (unsigned long)LD2412_BAUDS[b12Idx]); }
        onFrame12();
      }
      i12 = 0;
    }
  }
  uint32_t now = millis();
  if (!b12Locked && now - b12Tried > 1500) { b12Idx = (b12Idx + 1) % 5; start12(); }
  if (b12Locked && now - p12.last > 3000) { b12Locked = false; start12(); }
  if (moving12 && now - lastMov12 > MOV12_OFF_MS) moving12 = false;
  if (still12 && now - lastStill12 > STILL12_OFF_MS) still12 = false;
  if (!b12Locked) moving12 = still12 = false;
}
bool ld12Alive() { return b12Locked && millis() - p12.last < 2000; }

// ================================================================== Wi-Fi CSI
uint8_t TX_MAC[6] = {0x1a, 0x00, 0x00, 0x00, 0x00, 0x01};
static const int CSI_N = 128, CSI_WIN = 100;
portMUX_TYPE csiMux = portMUX_INITIALIZER_UNLOCKED;
volatile float csiBuf[CSI_N];
volatile int csiHead = 0;
volatile uint32_t csiCount = 0;
volatile int csiRssi = 0;
enum CsiState : uint8_t { CSI_NO_TX, CSI_CAL, CSI_STILL, CSI_MOTION };
const char *CSI_TXT[] = {"no signal", "calibrating", "still", "MOTION"};
uint8_t csiState = CSI_NO_TX;
float csiMotion = 0, csiThr = 0;
uint32_t csiPps = 0, calStart = 0;
int calN = 0;
bool routerMode = false;

void csiCallback(void *ctx, wifi_csi_info_t *info) {
  if (!info || !info->buf || memcmp(info->mac, TX_MAC, 6) != 0) return;
  int n = info->len / 2; if (n > 64) n = 64;
  int k0 = info->first_word_invalid ? 2 : 0;
  float sum = 0, sum2 = 0; int cnt = 0;
  for (int k = k0; k < n; k++) {
    if (k == 0 || (k >= 27 && k <= 37)) continue;     // DC and guard-band subcarriers carry no signal
    int im = info->buf[2 * k], re = info->buf[2 * k + 1];
    float a = sqrtf((float)(im * im + re * re));
    sum += a; sum2 += a * a; cnt++;
  }
  if (cnt < 20 || sum <= 0) return;
  float mean = sum / cnt;
  float turb = sqrtf(fmaxf(sum2 / cnt - mean * mean, 0)) / mean;   // spread across subcarriers, gain-independent
  portENTER_CRITICAL(&csiMux);
  csiBuf[csiHead] = turb; csiHead = (csiHead + 1) % CSI_N; csiCount++; csiRssi = info->rx_ctrl.rssi;
  portEXIT_CRITICAL(&csiMux);
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void espNowRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) { const uint8_t *mac = info->src_addr;
#else
void espNowRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (!routerMode && len >= 5 && memcmp(data, "PULSE", 5) == 0 && memcmp(mac, TX_MAC, 6) != 0) memcpy(TX_MAC, mac, 6);
}

void startCsi() {
  esp_now_init();
  esp_now_register_recv_cb(espNowRecv);
  wifi_csi_config_t cfg = {};
  cfg.lltf_en = true; cfg.htltf_en = false; cfg.stbc_htltf2_en = false; cfg.ltf_merge_en = true;
  cfg.channel_filter_en = false; cfg.manu_scale = false; cfg.shift = 0;
  esp_wifi_set_csi_config(&cfg);
  esp_wifi_set_csi_rx_cb(csiCallback, nullptr);
  esp_wifi_set_csi(true);
}

void startPing() {
  esp_ping_config_t pc = ESP_PING_DEFAULT_CONFIG();
  IPAddress gw = WiFi.gatewayIP();
  IP_ADDR4(&pc.target_addr, gw[0], gw[1], gw[2], gw[3]);
  pc.count = ESP_PING_COUNT_INFINITE; pc.interval_ms = PING_MS; pc.timeout_ms = 1000;
  pc.data_size = 1; pc.task_stack_size = 4096;
  esp_ping_callbacks_t cbs = {};
  esp_ping_handle_t h;
  if (esp_ping_new_session(&pc, &cbs, &h) == ESP_OK) esp_ping_start(h);
}

float median(float *v, int n) { std::sort(v, v + n); return (n & 1) ? v[n / 2] : 0.5f * (v[n / 2 - 1] + v[n / 2]); }

void updateCsi() {
  static uint32_t lastCount = 0, lastT = 0;
  static float calVals[160];
  static int above = 0, below = 0;
  uint32_t now = millis();
  if (now - lastT >= 1000) { csiPps = csiCount - lastCount; lastCount = csiCount; lastT = now; }
  if (csiPps < (uint32_t)CSI_MIN_PPS) { csiState = CSI_NO_TX; calN = 0; return; }
  float v[CSI_WIN], dev[CSI_WIN];
  portENTER_CRITICAL(&csiMux);
  int head = csiHead;
  for (int i = 0; i < CSI_WIN; i++) v[i] = csiBuf[(head - 1 - i + CSI_N) % CSI_N];
  portEXIT_CRITICAL(&csiMux);
  // robust spread over the last second: 1.4826 x median absolute deviation (ignores single spikes)
  float med = median(v, CSI_WIN);
  for (int i = 0; i < CSI_WIN; i++) dev[i] = fabsf(v[i] - med);
  float sigma = 1.4826f * median(dev, CSI_WIN);
  csiMotion = sigma * sigma * 1000.0f;
  if (csiState == CSI_NO_TX) { csiState = CSI_CAL; calStart = now; calN = 0; }
  if (csiState == CSI_CAL) {
    if (calN < 160) calVals[calN] = csiMotion;
    calN++;
    if (now - calStart >= CSI_CAL_MS && calN > 5) {
      int n = calN < 160 ? calN : 160;
      std::sort(calVals, calVals + n);
      csiThr = fmaxf(CSI_P95_MULT * calVals[(int)(0.95f * (n - 1))], 0.01f);
      csiState = CSI_STILL; above = below = 0;
    }
    return;
  }
  if (csiMotion > csiThr) { above++; below = 0; } else { below++; above = 0; }
  if (csiState == CSI_STILL && above >= CSI_ON_HITS) csiState = CSI_MOTION;
  else if (csiState == CSI_MOTION && below >= CSI_OFF_HITS) csiState = CSI_STILL;
}

// ================================================================== INA219 (raw registers)
uint8_t inaAddr = 0;
float inaBusV = 0, inaMa = 0;
bool inaRead16(uint8_t reg, int16_t &out) {
  Wire.beginTransmission(inaAddr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(inaAddr, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read(), lo = Wire.read();
  out = (int16_t)((hi << 8) | lo);
  return true;
}
void inaBegin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  for (uint8_t a : {0x40, 0x41, 0x44, 0x45}) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) { inaAddr = a; break; } }
}
void inaUpdate() {
  if (!inaAddr) return;
  int16_t sh, bus;
  if (inaRead16(0x01, sh)) inaMa = sh * 0.01f / 0.1f;
  if (inaRead16(0x02, bus)) inaBusV = ((uint16_t)bus >> 3) * 0.004f;
}

// ================================================================== summary line
enum Scene : uint8_t { S_RADAR_ONLY, S_QUIET, S_IN_VIEW, S_MOVING_NEAR, S_STILL_NEAR, S_OUT_OF_VIEW };
const char *SCENE_TXT[] = {"RADAR ONLY", "ALL QUIET", "PERSON IN VIEW", "MOVEMENT NEARBY", "SOMEONE STILL NEAR",
                           "MOVEMENT OUT OF VIEW"};
uint8_t scene = S_QUIET;
int peopleInView = 0;
uint32_t lastOutOfView = 0, lastRadarActivity = 0;
static const int HIST = 60;
float csiHist[HIST]; int histHead = 0;

void updateScene() {
  uint32_t now = millis();
  bool fresh50 = now - last50 < 1000;
  int n = 0;
  if (fresh50) for (int t = 0; t < MAX_TRK; t++) if (countsAsPerson(trk[t])) n++;
  static uint32_t lastInView = 0; static int heldN = 0;
  if (n > 0 || moving12) lastRadarActivity = now;
  if (n > 0) { scene = S_IN_VIEW; lastInView = now; heldN = n; peopleInView = n; }
  else if (lastInView && now - lastInView < HOLD_IN_MS) { scene = S_IN_VIEW; peopleInView = heldN; }
  else if (moving12) scene = S_MOVING_NEAR;
  else if (still12) scene = S_STILL_NEAR;
  else if (csiState == CSI_MOTION && now - lastRadarActivity > RADAR_GUARD_MS) { scene = S_OUT_OF_VIEW; lastOutOfView = now; }
  else if (lastOutOfView && now - lastOutOfView < HOLD_OUT_MS) scene = S_OUT_OF_VIEW;
  else scene = (csiState < CSI_STILL) ? S_RADAR_ONLY : S_QUIET;
  if (scene != S_IN_VIEW) peopleInView = 0;
  static uint32_t lastH = 0;
  if (now - lastH >= 500) {
    lastH = now;
    csiHist[histHead] = (csiState >= CSI_STILL && csiThr > 0) ? csiMotion / csiThr : 0;
    histHead = (histHead + 1) % HIST;
  }
}

// ================================================================== buttons + touch
uint8_t btnStable[4] = {1, 1, 1, 1}, btnLast[4] = {1, 1, 1, 1};
uint32_t btnT[4] = {0, 0, 0, 0};
bool btnPressed[4] = {false, false, false, false};
bool touchOk = TOUCH_ENABLED;
void readButtons() {
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) {
    uint8_t r = digitalRead(BTN_PINS[i]);
    if (r != btnLast[i]) { btnLast[i] = r; btnT[i] = now; }
    if (now - btnT[i] > 30 && r != btnStable[i]) { btnStable[i] = r; if (r == LOW) btnPressed[i] = true; }
  }
}
bool took(int i) { bool p = btnPressed[i]; btnPressed[i] = false; return p; }
bool tapped() {                                         // touch IRQ low for 60 ms = one tap; stuck low = disable
  static uint32_t lowSince = 0; static bool fired = false;
  if (!touchOk) return false;
  uint32_t now = millis();
  if (digitalRead(TOUCH_IRQ) == LOW) {
    if (!lowSince) lowSince = now;
    if (now - lowSince > 5000) { touchOk = false; Serial.println("# touch pin stuck low: tap disabled, use the buttons"); }
    if (!fired && now - lowSince > 60) { fired = true; return true; }
  } else { lowSince = 0; fired = false; }
  return false;
}

// ================================================================== display
enum Screen { SC_RADAR, SC_WIFI, SC_STATUS, SC_COUNT };
const char *SCREEN_TXT[] = {"RADAR", "WI-FI", "STATUS"};
int screen = SC_RADAR, rangeMm = 6000;
bool mirror = false;
static const int CX = 160, CY = 204, RR = 186;
const uint16_t C_GRID = 0x0300, C_SWEEP = 0x07E8, C_TXT = 0x7FF6, C_RED = ILI9341_RED, C_GREEN = ILI9341_GREEN;
const uint16_t C_MOV = 0xFD20, C_STILL = 0x5DDF, C_DIM = 0x7BEF, C_YEL = 0xFFE0;
const uint16_t C_T[4] = {0xF9A9, 0xFE89, 0xF81F, 0x07FF};

void toScreen(float x, float y, int &sx, int &sy) {
  float s = (float)RR / rangeMm; sx = CX + (int)((mirror ? -x : x) * s); sy = CY - (int)(y * s);
}
void arc(int r, uint16_t col) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += 3) {
    float t = a * DEG_TO_RAD; int x = CX + (int)(r * sinf(t)), y = CY - (int)(r * cosf(t));
    if (a > -60) g->drawLine(px, py, x, y, col);
    px = x; py = y;
  }
}
void ray(float deg, int r0, int r1, uint16_t col) {
  float t = deg * DEG_TO_RAD;
  g->drawLine(CX + (int)(r0 * sinf(t)), CY - (int)(r0 * cosf(t)), CX + (int)(r1 * sinf(t)), CY - (int)(r1 * cosf(t)), col);
}
void ring12(float cm, uint8_t energy, uint16_t col) {
  int mm = (int)(cm * 10);
  if (mm <= 0 || mm > rangeMm) return;
  int r = mm * RR / rangeMm, th = 2 + energy / 14;
  for (int k = -th / 2; k <= th / 2; k++) if (r + k > 4) arc(r + k, col);
}
String webAddress() { return routerMode ? WiFi.localIP().toString() : String("192.168.4.1 (PULSE-radar)"); }

void header() {
  g->fillRect(0, 0, 320, 14, 0x0841);
  g->setTextSize(1); g->setTextColor(C_TXT); g->setCursor(4, 3); g->printf("PULSE  %s", SCREEN_TXT[screen]);
  bool ok50 = millis() - last50 < 1000;
  g->setCursor(140, 3); g->setTextColor(ok50 ? C_GREEN : C_RED); g->print("2450");
  g->setCursor(176, 3); g->setTextColor(ld12Alive() ? C_GREEN : C_RED); g->print("2412");
  g->setCursor(212, 3); g->setTextColor(csiState >= CSI_STILL ? C_GREEN : (csiState == CSI_CAL ? C_YEL : C_RED)); g->print("WiFi");
  g->setTextColor(C_DIM); g->setCursor(266, 3); g->print("SEL >");
}

void drawRadar() {
  for (int m = 1; m <= rangeMm / 1000; m++) {
    int r = RR * m * 1000 / rangeMm; arc(r, C_GRID);
    g->setTextColor(0x0400); g->setCursor(CX + 3, CY - r + 2); g->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) ray(a, 0, RR, C_GRID);
  static float lastSw = 0;
  float sw = sinf(millis() / 900.0f) * 60.0f; int dir = (sw >= lastSw) ? 1 : -1; lastSw = sw;
  const uint16_t trail[4] = {0x07E0, 0x0560, 0x03A0, 0x0200};
  for (int k = 3; k >= 0; k--) ray(sw - dir * k * 3.0f, 0, RR, trail[k]);
  // LD2412 arcs (distance only), filtered
  if (moving12) ring12(movCmF, p12.movE, C_MOV);
  if (still12) ring12(stillCmF, p12.stillE, C_STILL);
  // LD2450 confirmed tracks
  bool fresh = millis() - last50 < 1000;
  for (int i = 0; i < MAX_TRK; i++) {
    Track &t = trk[i];
    if (!fresh || !t.used || !t.confirmed) continue;
    uint16_t col = C_T[t.id % 4];
    for (int k = t.hn - 1; k >= 1; k--) { int sx, sy; toScreen(t.hx[k], t.hy[k], sx, sy); g->fillCircle(sx, sy, 1, col); }
    int sx, sy; toScreen(t.x, t.y, sx, sy);
    if (t.label == L_PERSON) g->fillCircle(sx, sy, 7, col);
    else if (t.label == L_STILL) { g->fillCircle(sx, sy, 7, col); g->fillCircle(sx, sy, 3, ILI9341_BLACK); }
    else g->drawCircle(sx, sy, 7, C_DIM);
    g->setTextColor(t.label == L_STATIC || t.label == L_FAST ? C_DIM : col);
    g->setCursor(sx + 10, sy - 10);
    g->printf("%.1fm %s", hypotf(t.x, t.y) / 1000.0f, LABEL_TXT[t.label]);
  }
  // corners
  g->setTextSize(1);
  bool a12 = ld12Alive();
  g->setTextColor(a12 ? C_DIM : C_RED); g->setCursor(4, 20); g->print(a12 ? "LD2412" : "LD2412 no data");
  if (moving12) {
    g->setTextColor(C_MOV); g->setTextSize(2); g->setCursor(4, 32); g->printf("%.1fm", movCmF / 100.0f);
    g->setTextSize(1); g->setCursor(4, 50); g->print("moving");
  }
  if (still12) {
    g->setTextColor(C_STILL); g->setTextSize(2); g->setCursor(262, 32); g->printf("%.1fm", stillCmF / 100.0f);
    g->setTextSize(1); g->setCursor(262, 50); g->print("still");
  }
  if (!fresh) { g->setTextColor(C_RED); g->setCursor(4, 64); g->print("LD2450 no data"); }
  g->setTextColor(C_DIM); g->setCursor(262, 20); g->printf("%dm%s", rangeMm / 1000, mirror ? " mir" : "");
  // summary line
  g->fillRect(0, 210, 320, 30, 0x0841);
  uint16_t col = C_DIM; char line[32];
  switch (scene) {
    case S_IN_VIEW: col = C_GREEN;
      if (peopleInView > 1) snprintf(line, sizeof line, "%d PEOPLE IN VIEW", peopleInView); else snprintf(line, sizeof line, "PERSON IN VIEW");
      break;
    case S_MOVING_NEAR: col = C_MOV; snprintf(line, sizeof line, "MOVEMENT NEARBY"); break;
    case S_STILL_NEAR: col = C_STILL; snprintf(line, sizeof line, "SOMEONE STILL NEAR"); break;
    case S_OUT_OF_VIEW: col = (millis() / 300) % 2 ? C_RED : 0xFBEF; snprintf(line, sizeof line, "MOVEMENT OUT OF VIEW"); break;
    default: snprintf(line, sizeof line, "%s", SCENE_TXT[scene]); break;
  }
  g->setTextSize(2); g->setTextColor(col); g->setCursor(4, 217); g->print(line);
  g->setTextSize(1); g->setTextColor(C_DIM);
  g->setCursor(258, 214); g->printf("WiFi %s", csiState == CSI_MOTION ? "MOVE" : csiState == CSI_STILL ? "still" : csiState == CSI_CAL ? "cal" : "off");
  g->setCursor(258, 227); if (inaAddr) g->printf("%.0f mA", inaMa); else g->print("no INA");
}

void drawWifi() {
  g->setTextColor(csiState == CSI_MOTION ? C_RED : C_TXT); g->setTextSize(3);
  g->setCursor(10, 24); g->print(CSI_TXT[csiState]);
  g->setTextSize(1); g->setTextColor(C_TXT); g->setCursor(10, 54);
  g->printf("level %.3f  threshold %.3f  %u pk/s  %d dBm", csiMotion, csiThr, (unsigned)csiPps, csiRssi);
  if (csiState == CSI_CAL) { g->setTextColor(C_YEL); g->setCursor(10, 66); g->printf("keep the room still... %lu s", (unsigned long)((millis() - calStart) / 1000)); }
  int gx = 10, gy = 80, gw = 300, gh = 110;
  g->drawRect(gx, gy, gw, gh, C_GRID);
  int thrY = gy + gh - gh / 3; g->drawFastHLine(gx, thrY, gw, C_GRID);
  for (int i = 0; i < HIST; i++) {
    float r = csiHist[(histHead + i) % HIST];
    int h = (int)fminf(gh - 2, r * gh / 3.0f), x = gx + 2 + i * (gw - 4) / HIST;
    g->fillRect(x, gy + gh - 1 - h, (gw - 4) / HIST - 1, h, r > 1 ? C_RED : C_SWEEP);
  }
  g->setTextColor(C_DIM); g->setCursor(10, 196); g->print("last 30 s, line = threshold");
  g->setCursor(10, 210); g->print(routerMode ? "source: home router. Keep the DEVICE still." : "source: beacon board (csi_tx)");
  g->setCursor(10, 224); g->print("BACK = recalibrate (room still for 10 s)");
}

void drawStatus() {
  g->setTextSize(1); int y = 20;
  auto line = [&](uint16_t col, const String &s) { g->setTextColor(col); g->setCursor(6, y); g->print(s); y += 13; };
  bool ok50 = millis() - last50 < 1000;
  int shown = 0, tent = 0;
  for (int t = 0; t < MAX_TRK; t++) if (trk[t].used) { if (trk[t].confirmed) shown++; else tent++; }
  line(ok50 ? C_GREEN : C_RED, String("LD2450: ") + (ok50 ? "OK " + String(fps50) + " frames/s, tracks " + String(shown) + " (+" + String(tent) + " unconfirmed)" : "no data (check TX->16, RX->15, 5V)"));
  line(ld12Alive() ? C_GREEN : C_RED, String("LD2412: ") + (ld12Alive() ? "OK " + String(LD2412_BAUDS[b12Idx]) + " baud, raw: " + String(P12_TXT[p12.state]) : "searching " + String(LD2412_BAUDS[b12Idx]) + " baud, OUT=" + String(digitalRead(LD2412_OUT))));
  line(csiState >= CSI_STILL ? C_GREEN : C_RED, String("Wi-Fi: ") + CSI_TXT[csiState] + ", " + String(csiPps) + " pk/s, " + String(csiRssi) + " dBm");
  line(C_TXT, String("Mode: ") + (routerMode ? "home router" : "beacon (PULSE-radar network)"));
  line(C_TXT, String("Web: http://") + webAddress());
  if (inaAddr) line(C_TXT, String("INA219: ") + String(inaBusV, 2) + " V  " + String(inaMa, 0) + " mA  " + String(inaBusV * inaMa / 1000.0f, 2) + " W");
  else line(C_DIM, "INA219: not found");
  line(C_TXT, String("Touch: ") + (touchOk ? "on (tap = next page)" : "off (use the buttons)"));
  line(C_TXT, "Saving: nothing (live view only)");
  line(C_DIM, String("Memory free: ") + String(ESP.getFreeHeap() / 1024) + " kB, PSRAM " + String(ESP.getFreePsram() / 1024) + " kB");
  line(C_DIM, String("Uptime: ") + String(millis() / 1000) + " s");
  y += 6;
  line(C_DIM, "SEL: page   UP/DOWN: range   BACK: mirror (radar)");
  line(C_DIM, "BACK here: restart the LD2450 tracker");
}

void drawDisplay() {
  if (!g) return;
  g->fillScreen(ILI9341_BLACK);
  header();
  switch (screen) {
    case SC_RADAR: drawRadar(); break;
    case SC_WIFI: drawWifi(); break;
    default: drawStatus(); break;
  }
  if (canvas) tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

void handleInput() {
  readButtons();
  if (took(B_SEL) || tapped()) screen = (screen + 1) % SC_COUNT;
  bool up = took(B_UP), down = took(B_DOWN), back = took(B_BACK);
  switch (screen) {
    case SC_RADAR: if (up || down) rangeMm = (rangeMm == 6000) ? 3000 : 6000; if (back) mirror = !mirror; break;
    case SC_WIFI: if (back) csiState = CSI_NO_TX; break;
    default: if (back) resetTracks(); break;
  }
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'c') csiState = CSI_NO_TX;
    if (c == 's') screen = (screen + 1) % SC_COUNT;
    if (c == 'r') rangeMm = (rangeMm == 6000) ? 3000 : 6000;
    if (c == 'm') mirror = !mirror;
    if (c == 'd') debugLine = !debugLine;
  }
}

void printDebug() {
  Serial.printf("2450 %ufps", (unsigned)fps50);
  for (int t = 0; t < MAX_TRK; t++) if (trk[t].used)
    Serial.printf(" | #%u %s%s x=%.0f y=%.0f v=%d", trk[t].id, trk[t].confirmed ? "" : "?", LABEL_TXT[trk[t].label], trk[t].x, trk[t].y, trk[t].v);
  Serial.printf(" || 2412 raw=%s mov=%d still=%d -> %s%s || wifi %s %.3f/%.3f %upk/s || %s\n",
                P12_TXT[p12.state], p12.movCm, p12.stillCm, moving12 ? "MOV " : "", still12 ? "STILL" : "",
                CSI_TXT[csiState], csiMotion, csiThr, (unsigned)csiPps, SCENE_TXT[scene]);
}

// ================================================================== web
const char PAGE[] = R"rawliteral(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>PULSE radar</title>
<style>body{margin:0;background:#06120c;color:#7cffb2;font-family:monospace;text-align:center}
canvas{width:100%;max-width:720px}#info{white-space:pre;font-size:15px;line-height:1.5}
button{background:#0b2a1a;color:#7cffb2;border:1px solid #2f8a5a;padding:8px 14px;margin:6px;font-family:monospace;font-size:14px}</style></head>
<body><canvas id="c" width="720" height="420"></canvas>
<div><button id="m">mirror left/right</button><button id="r">range: 6 m</button></div>
<div id="info">waiting for radar...</div>
<script>
const c=document.getElementById('c'),g=c.getContext('2d');
const W=720,H=420,cx=W/2,cy=H-20,R=H-40,cols=['#ff5a5a','#ffd24a','#5ab8ff'],LBL=['','person','still','static?','object?'];
let mirror=false,range=6000,ang=0,trails=[[],[],[]],last={t:[null,null,null],age:99999};
document.getElementById('m').onclick=()=>{mirror=!mirror;};
document.getElementById('r').onclick=e=>{range=(range==6000)?3000:6000;e.target.textContent='range: '+range/1000+' m';};
function toXY(x,y){const s=R/range;return [cx+(mirror?-x:x)*s,cy-y*s];}
function draw(){
 g.fillStyle='rgba(6,18,12,0.30)';g.fillRect(0,0,W,H);
 g.strokeStyle='#1f6b45';g.lineWidth=1;g.fillStyle='#2f8a5a';g.font='12px monospace';
 for(let i=1;i<=range/1000;i++){const r=R*i*1000/range;g.beginPath();g.arc(cx,cy,r,Math.PI*7/6,Math.PI*11/6);g.stroke();g.fillText(i+' m',cx+4,cy-r+13);}
 for(const a of [-60,-30,0,30,60]){const t=(a-90)*Math.PI/180;g.beginPath();g.moveTo(cx,cy);g.lineTo(cx+R*Math.cos(t),cy+R*Math.sin(t));g.stroke();}
 ang+=0.025;const t=(Math.sin(ang)*60-90)*Math.PI/180;
 g.strokeStyle='#7cffb2';g.lineWidth=2;g.beginPath();g.moveTo(cx,cy);g.lineTo(cx+R*Math.cos(t),cy+R*Math.sin(t));g.stroke();
 last.t.forEach((p,i)=>{if(!p)return;
  trails[i].forEach((q,k)=>{const [X,Y]=toXY(q[0],q[1]);g.globalAlpha=0.5*(k+1)/trails[i].length;g.fillStyle=cols[i];g.beginPath();g.arc(X,Y,3,0,7);g.fill();});
  g.globalAlpha=1;const [X,Y]=toXY(p[0],p[1]);g.fillStyle=cols[i];g.beginPath();g.arc(X,Y,8,0,7);g.fill();g.font='14px monospace';g.fillText('T'+(i+1)+' '+LBL[p[3]],X+11,Y-9);});
 g.globalAlpha=1;requestAnimationFrame(draw);}
async function poll(){
 try{const r=await fetch('/t',{cache:'no-store'});last=await r.json();
  last.t.forEach((p,i)=>{if(p){trails[i].push(p);if(trails[i].length>25)trails[i].shift();}else trails[i]=[];});
  let s=last.age>1000?'NO RADAR DATA - check the radar wires\n':'';if(last.ld12)s+='LD2412: '+last.ld12+'\n';if(last.scene)s+='>> '+last.scene+(last.ago>=0&&last.scene.indexOf('OUT')<0?'   (last out-of-view movement '+last.ago+' s ago)':'')+'\n\n';const CS=['no TX','calibrating','still','MOTION'];if(last.csi)s+='Wi-Fi CSI: '+CS[last.csi[3]]+'   motion '+last.csi[1].toFixed(2)+' / threshold '+last.csi[2].toFixed(2)+'   '+last.csi[0]+' packets/s\n';
  last.t.forEach((p,i)=>{s+='T'+(i+1)+': '+(p?(Math.hypot(p[0],p[1])/1000).toFixed(2)+' m   '+
   Math.round(Math.atan2(mirror?-p[0]:p[0],p[1])*180/Math.PI)+'°   '+(p[2]/100).toFixed(2)+' m/s   '+LBL[p[3]]:'-')+'\n';});
  document.getElementById('info').textContent=s;
 }catch(e){document.getElementById('info').textContent='connection lost - is your device still on PULSE-radar?';}
 setTimeout(poll,100);}
poll();draw();
</script></body></html>)rawliteral";
void handleData() {
  char buf[420];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", (unsigned long)(millis() - last50));
  int out = 0;
  for (int t = 0; t < MAX_TRK && out < 3; t++) {
    if (!trk[t].used || !trk[t].confirmed) continue;
    n += snprintf(buf + n, sizeof buf - n, "%s[%d,%d,%d,%d]", out ? "," : "", (int)trk[t].x, (int)trk[t].y, trk[t].v, trk[t].label);
    out++;
  }
  for (; out < 3; out++) n += snprintf(buf + n, sizeof buf - n, "%snull", out ? "," : "");
  n += snprintf(buf + n, sizeof buf - n, "],\"csi\":[%u,%.3f,%.3f,%u],\"scene\":\"%s\",\"ago\":%ld,\"ld12\":\"%s%s%s\"}",
                (unsigned)csiPps, csiMotion, csiThr, csiState, SCENE_TXT[scene],
                lastOutOfView ? (long)((millis() - lastOutOfView) / 1000) : -1L,
                ld12Alive() ? "" : "no data", moving12 ? "moving " : "", still12 ? "still" : (ld12Alive() && !moving12 ? "nobody" : ""));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

// ================================================================== setup / loop
void bootMsg(const char *a, const char *b = "") {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(20, 90); tft.print(a);
  tft.setTextSize(1); tft.setTextColor(0x7BEF); tft.setCursor(20, 120); tft.print(b);
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_CS, OUTPUT); digitalWrite(TOUCH_CS, HIGH);   // keep the touch chip off the display's SPI bus
  pinMode(TOUCH_IRQ, INPUT_PULLUP);
  for (int i = 0; i < 4; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  pinMode(LD2412_OUT, INPUT);
  delay(300);
  ld50.setRxBufferSize(4096); ld50.begin(256000, SERIAL_8N1, LD2450_RX, LD2450_TX);
  start12();
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(TFT_SPI_HZ); tft.setRotation(1);
  bootMsg("PULSE starting...", "v3");
  canvas = new GFXcanvas16(320, 240);
  if (canvas && canvas->getBuffer()) g = canvas;
  else { delete canvas; canvas = nullptr; g = &tft; Serial.println("# no PSRAM for a screen buffer: set Tools > PSRAM > OPI PSRAM"); }
  inaBegin();
  if (strlen(WIFI_SSID) > 0) {
    bootMsg("Joining Wi-Fi...", WIFI_SSID);
    WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.begin(WIFI_SSID, WIFI_PASS);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) { delay(500); read50(); read12(); }
    routerMode = WiFi.status() == WL_CONNECTED;
    if (!routerMode) { bootMsg("Wi-Fi failed", "check name/password, 2.4 GHz. Using PULSE-radar network."); delay(2000); }
  }
  if (routerMode) { memcpy(TX_MAC, WiFi.BSSID(), 6); startCsi(); startPing(); }
  else { WiFi.disconnect(true); WiFi.mode(WIFI_AP); WiFi.softAP(AP_SSID, AP_PASS, CSI_CHANNEL); startCsi(); }
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/t", handleData);
  server.begin();
  Serial.printf("# PULSE handheld v3 | %s | web http://%s | INA219 %s | nothing is saved | d = debug line\n",
                routerMode ? "home router" : "beacon mode", webAddress().c_str(), inaAddr ? "found" : "not found");
}

void loop() {
  read50();
  read12();
  server.handleClient();
  handleInput();
  uint32_t now = millis();
  static uint32_t tHk = 0, tCsi = 0, tDraw = 0, tFps = 0, tIna = 0, f0 = 0;
  if (now - tHk >= 50) { tHk = now; tracksHousekeeping(); }
  if (now - tCsi >= 100) { tCsi = now; updateCsi(); updateScene(); }
  if (now - tIna >= 500) { tIna = now; inaUpdate(); }
  if (now - tFps >= 1000) { tFps = now; fps50 = frames50 - f0; f0 = frames50; if (debugLine) printDebug(); }
  if (now - tDraw >= (canvas ? 66u : 250u)) { tDraw = now; read50(); read12(); drawDisplay(); }
}

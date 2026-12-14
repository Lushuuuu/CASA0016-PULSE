// =====================================================================================
// PULSE handheld firmware v4  (UCL CASA0016)  -  one program for the whole device
// =====================================================================================
// What changed from v3 (people standing still in front were lost):
//  * The two radars are now FUSED (see fusion.h): the LD2450 says where people are, the LD2412's 14
//    distance gates say whether someone is still there. When the LD2450 stops reporting a person who
//    stood still, the track is kept ("still*") for as long as the LD2412 sees energy at that distance.
//  * The LD2412 is switched to engineering mode (energy per gate) and its background is learned with
//    the LD2450 running, because the LD2450 raises the LD2412's noise when they sit side by side.
//    It learns for 6 s at start (carefully: loud gates are skipped in case someone is there), keeps
//    adjusting quiet gates, and never learns gates where a track is. FUSION page: BACK = learn again.
//  * LD2412 set to 0.5 m gates (once, the module remembers): it now sees from 0.5 m instead of 0.75 m
//    and places distance twice as finely. Set LD2412_HALF_METRE_GATES = false to leave it alone.
//  * LD2450 set to multi-target mode and any zone filter saved in it (HLK app) is switched off.
//  * Tracker: predicts where each person will be (velocity), established tracks win close calls,
//    a second report right next to someone is treated as the radar splitting them (ignored).
//  * "static?" is now only given when the LD2412 sees nothing there for 20 s, or the LD2450 reports
//    it with no wobble at all for 20 s (a reflection). v3 marked anyone still for 30 s as static.
//  * Energy in most gates at once = the device itself is moving: "HOLD THE DEVICE STILL".
//  * New FUSION page shows the LD2412 gates, their learned thresholds and which gates belong to tracks.
//
// Sensors (pins as on carrier PCB v0.2):
//   HLK-LD2450  tracking radar   UART2  radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud
//   HLK-LD2412  presence radar   UART1  radar TX -> GPIO18, radar RX <- GPIO17, OUT -> GPIO8 (baud auto)
//   Wi-Fi CSI   motion sensing   one-device mode (pings your router) or beacon mode (csi_tx.ino)
//   INA219      current monitor  I2C SDA GPIO41, SCL GPIO42
//   ILI9341     2.8" display     CS 10, DC 9, RST 14, MOSI 11, SCK 12; touch CS 47 (held high), IRQ 39
//   Buttons     UP 4, DOWN 5, SELECT 6, BACK 7 (to GND when pressed)
//
// Pages: RADAR (top-down map), 3D (the same people standing on a 3D floor), FUSION, WI-FI, STATUS.
// Hold PAGE for 1 s (or Serial 'f') to turn the picture 180 degrees.
// Buttons (labels on the case; board names in brackets):
//            FAR (UP) = 6 m range, NEAR (DOWN) = 3 m range, PAGE (SEL) = next page,
//            ACTION (BACK) = the page's action: RADAR mirror left/right, FUSION learn the room
//            (everyone out of view, 10 s), WI-FI recalibrate (room still 10 s), STATUS restart tracker.
// Serial (115200): s page, r range, m mirror, l learn room, c Wi-Fi recalibrate, d debug line, g gate line.
//
// Nothing is saved or logged (the radars' own settings above are radar configuration, not data).
// Libraries: "Adafruit ILI9341", "Adafruit GFX Library". Keep fusion.h in this folder.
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
#include "fusion.h"

// Types used as function return values must come before the first function, or the Arduino IDE's
// automatic prototypes refer to them before they exist.
struct P3 { int x, y; float d; bool ok; };   // a 3D point projected to the screen (3D page)

// ------------------------------------------------------------------ settings
static const char *WIFI_SSID = "";          // <- your home Wi-Fi name (2.4 GHz). Empty = beacon mode
static const char *WIFI_PASS = "";          // <- its password (keep it in this file only)
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";
static const uint32_t TFT_SPI_HZ = 40000000;  // drop to 20000000 if the screen shows noise
static const bool TOUCH_ENABLED = true;       // tap the screen = next page
static const bool LD2412_HALF_METRE_GATES = true;   // 0.5 m gates: sees from 0.5 m, finer distance (to 7 m)
static const uint32_t LD2412_BAUDS[] = {115200, 256000, 57600, 38400, 9600};
// (tracker and fusion settings are at the top of fusion.h)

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
bool debugLine = false, gateLine = false;
fusion::Fusion F;                              // the fused tracker (fusion.h)
using fusion::Track;
using fusion::MAX_TRK;
using fusion::GATES;

// ================================================================== radar commands (both radars)
// Frame: FD FC FB FA | length (2) | command (2) | value | 04 03 02 01. The answer has the same frame,
// command | 0x0100, then status (0 = OK), then any value. `ack` receives the whole answer frame.
bool radarCmd(HardwareSerial &s, uint8_t cmd, const uint8_t *val, uint8_t n, uint8_t *ack = nullptr, int ackMax = 0,
              uint32_t timeoutMs = 400) {
  const uint8_t head[8] = {0xFD, 0xFC, 0xFB, 0xFA, (uint8_t)(2 + n), 0x00, cmd, 0x00};
  const uint8_t foot[4] = {0x04, 0x03, 0x02, 0x01};
  while (s.available()) s.read();
  s.write(head, 8); if (n) s.write(val, n); s.write(foot, 4); s.flush();
  uint8_t buf[72]; int i = 0, len = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (!s.available()) { delay(1); continue; }
    uint8_t b = s.read();
    if (i < 4) {
      if (b == head[i]) buf[i++] = b; else if (b == 0xFD) { buf[0] = b; i = 1; } else i = 0;
      continue;
    }
    buf[i++] = b;
    if (i == 6) { len = buf[4] | (buf[5] << 8); if (len < 4 || len > 58) i = 0; continue; }
    if (i > 6 && i == 6 + len + 4) {
      bool tail = buf[i - 4] == 0x04 && buf[i - 3] == 0x03 && buf[i - 2] == 0x02 && buf[i - 1] == 0x01;
      if (tail && buf[6] == cmd && buf[7] == 0x01) {
        if (ack) memcpy(ack, buf, i < ackMax ? i : ackMax);
        return buf[8] == 0 && buf[9] == 0;
      }
      i = 0;
    }
  }
  return false;
}
bool radarConfigMode(HardwareSerial &s, bool on) {
  const uint8_t one[2] = {0x01, 0x00};
  for (int k = 0; k < 3; k++) if (on ? radarCmd(s, 0xFF, one, 2) : radarCmd(s, 0xFE, nullptr, 0)) return true;
  return false;
}

// ================================================================== LD2450
uint32_t last50 = 0, frames50 = 0, fps50 = 0;
uint8_t f50[30]; int i50 = 0;
bool need50Config = false, cfg50Done = false;
String cfg50Txt = "not yet";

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
        fusion::Meas m[3]; int n = 0;
        for (int t = 0; t < 3; t++) {
          const uint8_t *p = f50 + 4 + t * 8;
          uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), rr = p[6] | (p[7] << 8);
          if (rx == 0 && ry == 0 && rs == 0 && rr == 0) continue;       // empty slot
          int x = dec50(rx), y = dec50(ry), v = dec50(rs);
          float range = hypotf(x, y), ang = atan2f(fabsf(x), y) * RAD_TO_DEG;
          if (y < fusion::MIN_Y_MM || range > fusion::MAX_RANGE_MM || ang > fusion::MAX_ANGLE_DEG) continue;
          m[n++] = {x, y, v};
        }
        frames50++; last50 = millis();
        if (!cfg50Done) need50Config = true;
        F.on2450(m, n, last50);
      }
      i50 = 0;
    }
  }
}

// multi-target mode + switch off any zone filter stored in the radar (it can hide people)
void config50() {
  cfg50Done = true; need50Config = false;
  if (!radarConfigMode(ld50, true)) { cfg50Txt = "no answer (radar RX wire? data still used)"; i50 = 0; return; }
  uint8_t ack[72] = {};
  String t;
  if (radarCmd(ld50, 0xC1, nullptr, 0, ack, sizeof ack)) {
    if (ack[10] != 0) {
      uint8_t off[26] = {};                     // type 0 = no zone filter, all corners 0
      t += radarCmd(ld50, 0xC2, off, 26) ? "zone filter removed, " : "zone filter could not be removed, ";
    } else t += "no zone filter, ";
  }
  t += radarCmd(ld50, 0x90, nullptr, 0) ? "multi-target" : "multi-target not confirmed";
  radarConfigMode(ld50, false);
  cfg50Txt = t; i50 = 0;
  Serial.printf("# LD2450: %s\n", t.c_str());
}

// ================================================================== LD2412
struct { uint8_t state = 0; int movCm = 0, stillCm = 0; uint8_t movE = 0, stillE = 0; uint32_t last = 0, frames = 0; bool eng = false; } p12;
uint8_t f12[96]; int i12 = 0, len12 = 0;
int b12Idx = 0; bool b12Locked = false; uint32_t b12Tried = 0;
bool need12Config = false, cfg12Done = false;
String cfg12Txt = "not yet";
const char *P12_TXT[] = {"nobody", "moving", "still", "moving + still"};

void start12() {
  ld12.end(); ld12.setRxBufferSize(2048);
  ld12.begin(LD2412_BAUDS[b12Idx], SERIAL_8N1, LD2412_RX, LD2412_TX);
  b12Tried = millis(); i12 = 0;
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
      // d[0] type (1 engineering, 2 normal), d[1] AA, d[2] state, d[3..4] moving cm, d[5] energy,
      // d[6..7] still cm, d[8] energy; engineering: d[11..24] moving energy per gate, d[25..38] still
      const uint8_t *d = f12 + 6;
      bool tail = f12[i12 - 4] == 0xF8 && f12[i12 - 3] == 0xF7 && f12[i12 - 2] == 0xF6 && f12[i12 - 1] == 0xF5;
      if (tail && d[1] == 0xAA && d[len12 - 2] == 0x55) {
        fusion::Report12 r;
        r.state = d[2] & 3; r.movCm = d[3] | (d[4] << 8); r.movE = d[5]; r.stillCm = d[6] | (d[7] << 8); r.stillE = d[8];
        r.eng = d[0] == 0x01 && len12 >= 41;
        if (r.eng) for (int k = 0; k < GATES; k++) { r.mov[k] = d[11 + k]; r.still[k] = d[25 + k]; }
        p12.state = r.state; p12.movCm = r.movCm; p12.stillCm = r.stillCm; p12.movE = r.movE; p12.stillE = r.stillE;
        p12.eng = r.eng; p12.last = millis(); p12.frames++;
        if (!b12Locked) {
          b12Locked = true;
          Serial.printf("# LD2412 found at %lu baud\n", (unsigned long)LD2412_BAUDS[b12Idx]);
          if (!cfg12Done) need12Config = true;
        }
        F.on2412(r, p12.last);
      }
      i12 = 0;
    }
  }
  uint32_t now = millis();
  if (!b12Locked && now - b12Tried > 1500) { b12Idx = (b12Idx + 1) % 5; start12(); }
  if (b12Locked && now - p12.last > 3000) { b12Locked = false; start12(); }
}
bool ld12Alive() { return b12Locked && millis() - p12.last < 2000; }

// 0.5 m gates, nearest gate 1, engineering mode (energy per gate)
void config12() {
  cfg12Done = true; need12Config = false;
  if (!radarConfigMode(ld12, true)) { cfg12Txt = "no answer (radar RX wire?): using its own decision"; i12 = 0; return; }
  uint8_t ack[72] = {};
  String t;
  int res = -1;
  if (radarCmd(ld12, 0x11, nullptr, 0, ack, sizeof ack)) res = ack[10];          // 0 = 0.75 m, 1 = 0.5 m, 3 = 0.2 m
  if (LD2412_HALF_METRE_GATES && res >= 0 && res != 0x01) {
    const uint8_t half[6] = {0x01, 0, 0, 0, 0, 0};
    if (radarCmd(ld12, 0x01, half, 6)) {
      radarCmd(ld12, 0xA3, nullptr, 0);        // restart so the new gates apply
      uint32_t t0 = millis(); while (millis() - t0 < 2000) { while (ld12.available()) ld12.read(); delay(5); }
      radarConfigMode(ld12, true);
      if (radarCmd(ld12, 0x11, nullptr, 0, ack, sizeof ack)) res = ack[10];
      t += "gates set to 0.5 m, ";
    }
  }
  F.resMm = res == 0x01 ? 500 : res == 0x03 ? 200 : 750;
  if (res < 0) t += "gate size unknown (0.75 m assumed), "; else t += String("gate ") + String(F.resMm / 1000.0f, 2) + " m, ";
  if (radarCmd(ld12, 0x12, nullptr, 0, ack, sizeof ack)) {   // min gate, max gate, hold (s), OUT level
    uint8_t minG = ack[10], maxG = ack[11];
    if (minG > 1) {
      const uint8_t v[5] = {1, maxG, ack[12], ack[13], ack[14]};
      if (radarCmd(ld12, 0x02, v, 5)) t += "nearest gate 1, "; else t += String("nearest gate stays ") + String(minG) + ", ";
    } else t += String("nearest gate ") + String(minG) + ", ";
  }
  bool eng = radarCmd(ld12, 0x62, nullptr, 0);
  t += eng ? "gate energies on" : "no gate energies (module's own decision used)";
  radarConfigMode(ld12, false);
  F.resetBackground(); F.learning = false; F.bootLearnDone = false;   // learn again with the right gates
  cfg12Txt = t; i12 = 0;
  Serial.printf("# LD2412: %s\n", t.c_str());
}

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
enum Scene : uint8_t { S_RADAR_ONLY, S_QUIET, S_IN_VIEW, S_MOVING_NEAR, S_STILL_NEAR, S_OUT_OF_VIEW, S_SHAKE };
const char *SCENE_TXT[] = {"RADAR ONLY", "ALL QUIET", "PERSON IN VIEW", "MOVEMENT NEARBY", "SOMEONE STILL NEAR",
                           "MOVEMENT OUT OF VIEW", "HOLD THE DEVICE STILL"};
uint8_t scene = S_QUIET;
int peopleInView = 0;
uint32_t lastOutOfView = 0, lastRadarActivity = 0;
static const int HIST = 60;
float csiHist[HIST]; int histHead = 0;

void updateScene() {
  uint32_t now = millis();
  bool fresh50 = now - last50 < 1000;
  int n = fresh50 ? F.people() : 0;
  static uint32_t lastInView = 0; static int heldN = 0;
  bool anyEnergy = false;
  for (const Track &t : F.trk) if (t.used && now - t.lastSupport < 1000) anyEnergy = true;
  if (n > 0 || F.ux.active || anyEnergy || F.shaking) lastRadarActivity = now;
  if (F.shaking) scene = S_SHAKE;
  else if (n > 0) { scene = S_IN_VIEW; lastInView = now; heldN = n; peopleInView = n; }
  else if (lastInView && now - lastInView < HOLD_IN_MS) { scene = S_IN_VIEW; peopleInView = heldN; }
  else if (F.ux.active) scene = F.ux.moving ? S_MOVING_NEAR : S_STILL_NEAR;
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
bool screenRot3 = true;                       // which way up the picture is; hold PAGE 1 s (or Serial 'f') to flip
uint32_t selDown = 0; bool selLong = false;
void flipScreen() {
  screenRot3 = !screenRot3;
  tft.setRotation(screenRot3 ? 3 : 1);
  Serial.printf("# screen turned 180 degrees (rotation %d)\n", screenRot3 ? 3 : 1);
}
void readButtons() {
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) {
    uint8_t r = digitalRead(BTN_PINS[i]);
    if (r != btnLast[i]) { btnLast[i] = r; btnT[i] = now; }
    if (now - btnT[i] > 30 && r != btnStable[i]) {
      btnStable[i] = r;
      if (i == B_SEL) {                       // PAGE: short press = next page (on release), long press = flip
        if (r == LOW) { selDown = now; selLong = false; } else if (!selLong) btnPressed[i] = true;
      } else if (r == LOW) btnPressed[i] = true;
    }
    if (i == B_SEL && btnStable[i] == LOW && !selLong && now - selDown > 800) { selLong = true; flipScreen(); }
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
enum Screen { SC_RADAR, SC_3D, SC_FUSION, SC_WIFI, SC_STATUS, SC_COUNT };
const char *SCREEN_TXT[] = {"RADAR", "3D", "FUSION", "WI-FI", "STATUS"};
int screen = SC_RADAR, rangeMm = 6000;
bool mirror = false;
static const int CX = 160, CY = 204, RR = 186;
const uint16_t C_GRID = 0x0300, C_SWEEP = 0x07E8, C_TXT = 0x7FF6, C_RED = ILI9341_RED, C_GREEN = ILI9341_GREEN;
const uint16_t C_MOV = 0xFD20, C_STILL = 0x5DDF, C_DIM = 0x7BEF, C_YEL = 0xFFE0, C_WHITE = 0xFFFF;
const uint16_t C_T[4] = {0xF9A9, 0xFE89, 0xF81F, 0x07FF};

void toScreen(float x, float y, int &sx, int &sy) {
  float s = (float)RR / rangeMm; sx = CX + (int)((mirror ? -x : x) * s); sy = CY - (int)(y * s);
}
void arc(int r, uint16_t col, int step = 3) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += step) {
    float t = a * DEG_TO_RAD; int x = CX + (int)(r * sinf(t)), y = CY - (int)(r * cosf(t));
    if (a > -60) g->drawLine(px, py, x, y, col);
    px = x; py = y;
  }
}
void dashedArc(int r, uint16_t col) {          // LD2412-only: a distance with no direction
  for (int a = -60; a < 60; a += 8) for (int k = 0; k < 4; k++) {
    float t = (a + k) * DEG_TO_RAD;
    g->drawPixel(CX + (int)(r * sinf(t)), CY - (int)(r * cosf(t)), col);
    g->drawPixel(CX + (int)((r + 1) * sinf(t)), CY - (int)((r + 1) * cosf(t)), col);
  }
}
void ray(float deg, int r0, int r1, uint16_t col) {
  float t = deg * DEG_TO_RAD;
  g->drawLine(CX + (int)(r0 * sinf(t)), CY - (int)(r0 * cosf(t)), CX + (int)(r1 * sinf(t)), CY - (int)(r1 * cosf(t)), col);
}
String webAddress() { return routerMode ? WiFi.localIP().toString() : String("192.168.4.1 (PULSE-radar)"); }

void header() {
  g->fillRect(0, 0, 320, 14, 0x0841);
  g->setTextSize(1); g->setTextColor(C_TXT); g->setCursor(4, 3); g->printf("PULSE  %s", SCREEN_TXT[screen]);
  bool ok50 = millis() - last50 < 1000;
  g->setCursor(140, 3); g->setTextColor(ok50 ? C_GREEN : C_RED); g->print("2450");
  g->setCursor(176, 3); g->setTextColor(ld12Alive() ? (p12.eng ? C_GREEN : C_YEL) : C_RED); g->print("2412");
  g->setCursor(212, 3); g->setTextColor(csiState >= CSI_STILL ? C_GREEN : (csiState == CSI_CAL ? C_YEL : C_RED)); g->print("WiFi");
  g->setTextColor(C_DIM); g->setCursor(266, 3); g->print("PAGE >");
}

void summaryStrip() {
  g->fillRect(0, 210, 320, 30, 0x0841);
  uint16_t col = C_DIM; char line[32];
  switch (scene) {
    case S_IN_VIEW: col = C_GREEN;
      if (peopleInView > 1) snprintf(line, sizeof line, "%d PEOPLE IN VIEW", peopleInView); else snprintf(line, sizeof line, "PERSON IN VIEW");
      break;
    case S_MOVING_NEAR: col = C_MOV; snprintf(line, sizeof line, "MOVEMENT NEARBY"); break;
    case S_STILL_NEAR: col = C_STILL; snprintf(line, sizeof line, "SOMEONE STILL NEAR"); break;
    case S_OUT_OF_VIEW: col = (millis() / 300) % 2 ? C_RED : 0xFBEF; snprintf(line, sizeof line, "MOVEMENT OUT OF VIEW"); break;
    case S_SHAKE: col = C_YEL; snprintf(line, sizeof line, "HOLD DEVICE STILL"); break;
    default: snprintf(line, sizeof line, "%s", SCENE_TXT[scene]); break;
  }
  g->setTextSize(2); g->setTextColor(col); g->setCursor(4, 217); g->print(line);
  g->setTextSize(1); g->setTextColor(C_DIM);
  g->setCursor(258, 214); g->printf("WiFi %s", csiState == CSI_MOTION ? "MOVE" : csiState == CSI_STILL ? "still" : csiState == CSI_CAL ? "cal" : "off");
  g->setCursor(258, 227); if (inaAddr) g->printf("%.0f mA", inaMa); else g->print("no INA");
}

void drawRadar() {
  uint32_t now = millis();
  for (int m = 1; m <= rangeMm / 1000; m++) {
    int r = RR * m * 1000 / rangeMm; arc(r, C_GRID);
    g->setTextColor(0x0400); g->setCursor(CX + 3, CY - r + 2); g->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) ray(a, 0, RR, C_GRID);
  static float lastSw = 0;
  float sw = sinf(now / 900.0f) * 60.0f; int dir = (sw >= lastSw) ? 1 : -1; lastSw = sw;
  const uint16_t trail[4] = {0x07E0, 0x0560, 0x03A0, 0x0200};
  for (int k = 3; k >= 0; k--) ray(sw - dir * k * 3.0f, 0, RR, trail[k]);
  // LD2412-only: someone at a distance the LD2450 cannot place
  if (F.ux.active && F.ux.rangeMm <= rangeMm) {
    int r = F.ux.rangeMm * RR / rangeMm; uint16_t col = F.ux.moving ? C_MOV : C_STILL;
    dashedArc(r, col); dashedArc(r + 3, col);
    g->setTextColor(col); g->setCursor(CX - 60, CY - r - 12);
    g->printf("%s ~%.1fm, no position", F.ux.moving ? "moving" : "someone", F.ux.rangeMm / 1000.0f);
  }
  // fused tracks
  bool fresh = now - last50 < 1000;
  bool anyHeld = false;
  for (int i = 0; i < MAX_TRK; i++) {
    const Track &t = F.trk[i];
    if (!fresh || !t.used || !t.confirmed) continue;
    uint16_t col = C_T[t.id % 4];
    for (int k = t.hn - 1; k >= 1; k--) { int sx, sy; toScreen(t.hx[k], t.hy[k], sx, sy); g->fillCircle(sx, sy, 1, col); }
    int sx, sy; toScreen(t.x, t.y, sx, sy);
    switch (t.label) {
      case fusion::L_PERSON: g->fillCircle(sx, sy, 7, col); break;
      case fusion::L_STILL: g->fillCircle(sx, sy, 7, col); g->fillCircle(sx, sy, 3, ILI9341_BLACK); break;
      case fusion::L_HELD: {                   // kept by the LD2412: pulsing ring
        anyHeld = true;
        int r = 7 + (int)(2 * sinf(now / 200.0f));
        g->drawCircle(sx, sy, r, col); g->drawCircle(sx, sy, r + 1, col); g->fillCircle(sx, sy, 2, col);
        break;
      }
      default: g->drawCircle(sx, sy, 7, C_DIM); break;
    }
    bool dim = t.label == fusion::L_STATIC || t.label == fusion::L_FAST;
    g->setTextColor(dim ? C_DIM : col); g->setCursor(sx + 10, sy - 10);
    g->printf("%.1fm %s", t.rangeMm() / 1000.0f, fusion::LABEL_TXT[t.label]);
  }
  // corners
  g->setTextSize(1);
  bool a12 = ld12Alive();
  g->setTextColor(a12 ? C_DIM : C_RED); g->setCursor(4, 20);
  g->print(!a12 ? "LD2412 no data" : F.learning ? "LD2412 learning..." : p12.eng ? "LD2412 gates" : "LD2412 basic");
  if (anyHeld) { g->setTextColor(C_DIM); g->setCursor(4, 32); g->print("* kept by LD2412"); }
  if (!fresh) { g->setTextColor(C_RED); g->setCursor(4, 64); g->print("LD2450 no data"); }
  g->setTextColor(C_DIM); g->setCursor(262, 20); g->printf("%dm%s", rangeMm / 1000, mirror ? " mir" : "");
  if (F.shaking) { g->setTextColor(C_YEL); g->setTextSize(2); g->setCursor(70, 90); g->print("DEVICE MOVING"); g->setTextSize(1); }
  summaryStrip();
}

// ================================================================== 3D view
// The floor in front of the device seen from behind and above, with people as figures standing at
// their tracked position. The LD2450 measures position on the floor only: figure height is drawn.
float camYaw = 0;
P3 proj(float X, float Y, float Z) {
  float s = rangeMm / 6000.0f;
  if (mirror) X = -X;
  float piv = rangeMm * 0.45f;                       // the camera slowly orbits around mid-range
  float cyw = cosf(camYaw), syw = sinf(camYaw), py = Y - piv;
  float rx = X * cyw - py * syw, ry = X * syw + py * cyw + piv;
  float dy = ry + 1500 * s, dz = Z - 2600 * s;       // camera 1.5 m behind and 2.6 m above (scaled with range)
  const float c = 0.788f, sn = 0.616f;               // looking down 38 degrees
  P3 p; p.d = dy * c - dz * sn; p.ok = p.d > 200 * s;
  if (!p.ok) return p;
  float yc = dy * sn + dz * c;
  p.x = 160 + (int)(150.0f * rx / p.d); p.y = 110 - (int)(150.0f * yc / p.d);
  return p;
}
void line3(float x0, float y0, float z0, float x1, float y1, float z1, uint16_t col) {
  P3 a = proj(x0, y0, z0), b = proj(x1, y1, z1);
  if (a.ok && b.ok) g->drawLine(a.x, a.y, b.x, b.y, col);
}
void floorArc(float r, uint16_t col, bool dashed = false) {
  for (int a = -60; a < 60; a += 5) {
    if (dashed && (a / 5) % 2) continue;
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
static inline int imax(int a, int b) { return a > b ? a : b; }
uint16_t darker(uint16_t c) { return (c >> 1) & 0x7BEF; }

void draw3D() {
  uint32_t now = millis();
  float s = rangeMm / 6000.0f, R = rangeMm;
  camYaw = 0.12f * sinf(now / 2200.0f);                // gentle sway so the depth reads
  // floor of the radar's view (fan of triangles) + grid
  P3 o = proj(0, 0, 0);
  for (int a = -60; a < 60; a += 10) {
    float t0 = a * DEG_TO_RAD, t1 = (a + 10) * DEG_TO_RAD;
    P3 p0 = proj(R * sinf(t0), R * cosf(t0), 0), p1 = proj(R * sinf(t1), R * cosf(t1), 0);
    if (o.ok && p0.ok && p1.ok) g->fillTriangle(o.x, o.y, p0.x, p0.y, p1.x, p1.y, 0x0102);
  }
  int stepMm = rangeMm > 3000 ? 1000 : 500;
  for (int r = stepMm; r <= rangeMm; r += stepMm) {
    floorArc(r, r % 1000 ? 0x0200 : 0x0340);
    P3 lp = proj(R > 0 ? r * sinf(62 * DEG_TO_RAD) : 0, r * cosf(62 * DEG_TO_RAD), 0);
    if (r % 1000 == 0 && lp.ok) { g->setTextColor(0x0400); g->setCursor(lp.x + 2, lp.y - 4); g->printf("%dm", r / 1000); }
  }
  for (int a = -60; a <= 60; a += 30) {
    float t = a * DEG_TO_RAD;
    line3(0, 0, 0, R * sinf(t), R * cosf(t), 0, a == -60 || a == 60 ? 0x0460 : 0x0260);
  }
  // sweep: a beam turning across the floor with a faint wall
  float sw = sinf(now / 900.0f) * 60.0f * DEG_TO_RAD;
  for (int k = 0; k < 4; k++) {
    float t = sw - k * 0.04f; uint16_t col = k == 0 ? 0x07E0 : k == 1 ? 0x0560 : 0x0300;
    line3(0, 0, 0, R * sinf(t), R * cosf(t), 0, col);
    if (k == 0) line3(R * sinf(t), R * cosf(t), 0, R * sinf(t), R * cosf(t), 400 * s, 0x0400);
  }
  // the device itself
  if (o.ok) g->fillTriangle(o.x - 6, o.y + 3, o.x + 6, o.y + 3, o.x, o.y - 5, C_TXT);
  // LD2412-only: a curtain at the distance it reports (direction unknown)
  if (F.ux.active && F.ux.rangeMm <= rangeMm) {
    float r = F.ux.rangeMm; uint16_t col = F.ux.moving ? C_MOV : C_STILL;
    floorArc(r, col, true);
    for (int a = -55; a <= 55; a += 11) {
      float t = a * DEG_TO_RAD;
      line3(r * sinf(t), r * cosf(t), 0, r * sinf(t), r * cosf(t), 900 * s, darker(col));
    }
    g->setTextColor(col); g->setCursor(4, 186);
    g->printf("curtain: LD2412 %s at ~%.1f m, direction unknown", F.ux.moving ? "movement" : "someone", r / 1000.0f);
  }
  // people, far ones first
  bool fresh = now - last50 < 1000;
  int order[MAX_TRK], n = 0; float depth[MAX_TRK];
  for (int i = 0; i < MAX_TRK; i++) {
    const Track &t = F.trk[i];
    if (!fresh || !t.used || !t.confirmed || t.rangeMm() > rangeMm) continue;
    P3 b = proj(t.x, t.y, 0); if (!b.ok) continue;
    depth[i] = b.d; order[n++] = i;
  }
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) if (depth[order[b]] > depth[order[a]]) { int tmp = order[a]; order[a] = order[b]; order[b] = tmp; }
  for (int k = 0; k < n; k++) {
    const Track &t = F.trk[order[k]];
    uint16_t col = C_T[t.id % 4];
    bool dim = t.label == fusion::L_STATIC || t.label == fusion::L_FAST;
    if (dim) col = C_DIM;
    for (int h = t.hn - 1; h >= 1; h--) { P3 q = proj(t.hx[h], t.hy[h], 0); if (q.ok) g->fillCircle(q.x, q.y, 1, darker(col)); }
    P3 base = proj(t.x, t.y, 0), top = proj(t.x, t.y, 1200 * s);
    if (!base.ok || !top.ok) continue;
    int w = imax(4, (int)(150.0f * 380 * s / base.d));
    int hr = imax(2, w * 3 / 8), bodyTop = top.y + 2 * hr;
    fillEll(base.x, base.y, w, imax(1, w / 4), 0x0000);                          // shadow
    int ring = (int)(w * (1.2f + 0.4f * ((now / 120) % 8) / 8.0f));             // radar ping on the floor
    if (t.label != fusion::L_STATIC) { int ry = imax(1, ring / 4); for (int a = 0; a < 360; a += 12) { float u = a * DEG_TO_RAD; g->drawPixel(base.x + (int)(ring * cosf(u)), base.y + (int)(ry * sinf(u)), col); } }
    if (t.label == fusion::L_HELD || dim) {                                     // outline only: kept by LD2412 / not counted
      int pulse = t.label == fusion::L_HELD ? (int)(1.5f * sinf(now / 200.0f)) : 0;
      g->drawRoundRect(base.x - w / 2 - pulse, bodyTop - pulse, w + 2 * pulse, base.y - bodyTop + pulse, imax(1, w / 3), col);
      g->drawCircle(base.x, top.y + hr, hr + pulse, col);
    } else {                                                                     // solid two-tone figure
      g->fillRoundRect(base.x - w / 2, bodyTop, w, base.y - bodyTop, imax(1, w / 3), col);
      g->fillRect(base.x, bodyTop + 2, w / 2 - 1, imax(0, base.y - bodyTop - 4), darker(col));
      g->fillCircle(base.x, top.y + hr, hr, col);
      if (t.label == fusion::L_STILL) g->fillRect(base.x - w / 2 + 2, bodyTop + (base.y - bodyTop) / 2, w - 4, 2, ILI9341_BLACK);
    }
    g->setTextColor(col); g->setCursor(base.x - 18, top.y - 10);
    g->printf("%.1fm %s", t.rangeMm() / 1000.0f, fusion::LABEL_TXT[t.label]);
  }
  // corners
  g->setTextSize(1);
  bool a12 = ld12Alive();
  g->setTextColor(a12 ? C_DIM : C_RED); g->setCursor(4, 20);
  g->print(!a12 ? "LD2412 no data" : F.learning ? "LD2412 learning..." : "LD2412 ok");
  if (!fresh) { g->setTextColor(C_RED); g->setCursor(4, 32); g->print("LD2450 no data"); }
  g->setTextColor(C_DIM); g->setCursor(262, 20); g->printf("%dm%s", rangeMm / 1000, mirror ? " mir" : "");
  g->setCursor(4, 198); g->print("height drawn, not measured");
  if (F.shaking) { g->setTextColor(C_YEL); g->setTextSize(2); g->setCursor(70, 90); g->print("DEVICE MOVING"); g->setTextSize(1); }
  summaryStrip();
}

// LD2412 gates as bars: still energy (blue) and moving energy (orange), white tick = learned threshold
void drawFusion() {
  uint32_t now = millis();
  g->setTextSize(1);
  if (!ld12Alive()) { g->setTextColor(C_RED); g->setCursor(10, 30); g->print("LD2412: no data"); summaryStrip(); return; }
  g->setTextColor(C_TXT); g->setCursor(6, 20);
  g->printf("LD2412 gates %.2f m  %s", F.resMm / 1000.0f, p12.eng ? "" : " (no gate energies)");
  const int x0 = 8, y0 = 186, h = 140, w = 21;            // bars from y0 upwards, energy 0..100
  for (int gi = 0; gi < GATES; gi++) {
    int x = x0 + gi * (w + 1);
    bool taken = (int32_t)(F.coveredUntil[gi] - now) > 0;
    if (taken) g->fillRect(x, y0 - h, w, h, 0x0841);
    if (gi == 0) g->fillRect(x, y0 - h, w, h, 0x2104);      // gate 0 = the module itself, not used
    if (p12.eng) {
      int hs = (int)(fminf(100, F.eStill[gi]) * h / 100), hm = (int)(fminf(100, F.eMov[gi]) * h / 100);
      g->fillRect(x + 1, y0 - hs, w / 2 - 1, hs, F.exStill(gi) > 0 ? C_STILL : 0x2945);
      g->fillRect(x + w / 2, y0 - hm, w / 2 - 1, hm, F.exMov(gi) > 0 ? C_MOV : 0x4200);
      int ts = y0 - (int)(fminf(100, F.thrStill(gi)) * h / 100), tm = y0 - (int)(fminf(100, F.thrMov(gi)) * h / 100);
      g->drawFastHLine(x + 1, ts, w / 2 - 1, C_WHITE);
      g->drawFastHLine(x + w / 2, tm, w / 2 - 1, C_WHITE);
      if (!F.learnedGate[gi] && gi > 0) g->drawPixel(x + w / 2, y0 - h + 2, C_YEL);   // not learned yet
    }
    g->setTextColor(C_DIM); g->setCursor(x + 3, y0 + 4);
    if (gi % 2 == 1) g->printf("%.0f", (gi + 0.5f) * F.resMm / 1000.0f);
  }
  g->setCursor(x0 + GATES * (w + 1) - 4, y0 + 4); g->print("m");
  // which gates the tracks sit in
  for (const Track &t : F.trk) {
    if (!t.used || !t.confirmed) continue;
    int gi = F.gateOf(t.rangeMm()); int x = x0 + gi * (w + 1) + w / 2;
    g->fillTriangle(x - 4, y0 - h - 10, x + 4, y0 - h - 10, x, y0 - h - 3, C_T[t.id % 4]);
  }
  if (F.ux.active) {
    int gi = F.gateOf(F.ux.rangeMm); int x = x0 + gi * (w + 1);
    g->drawRect(x - 1, y0 - h - 1, w + 2, h + 2, F.ux.moving ? C_MOV : C_STILL);
  }
  g->setTextColor(C_DIM); g->setCursor(6, 32);
  if (F.learning) {
    g->setTextColor(C_YEL); g->printf("learning the room %d%%  (%s)", (int)(100 * F.learnProgress(now)), F.cautious ? "start-up" : "stay out of view");
  } else g->print("dark = track there, white = threshold, ACTION = learn");
  summaryStrip();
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
  g->setCursor(10, 224); g->print("ACTION = recalibrate (room still for 10 s)");
}

void drawStatus() {
  g->setTextSize(1); int y = 20;
  auto line = [&](uint16_t col, const String &s) { g->setTextColor(col); g->setCursor(6, y); g->print(s); y += 12; };
  bool ok50 = millis() - last50 < 1000;
  int shown = 0, tent = 0, held = 0;
  for (const Track &t : F.trk) if (t.used) { if (t.confirmed) shown++; else tent++; if (t.held) held++; }
  line(ok50 ? C_GREEN : C_RED, String("LD2450: ") + (ok50 ? "OK " + String(fps50) + "/s, tracks " + String(shown) + " (" + String(held) + " kept, +" + String(tent) + " new)" : "no data (check TX->16, RX->15, 5V)"));
  line(C_DIM, String("  setup: ") + cfg50Txt);
  line(ld12Alive() ? C_GREEN : C_RED, String("LD2412: ") + (ld12Alive() ? "OK " + String(LD2412_BAUDS[b12Idx]) + " baud, own decision: " + String(P12_TXT[p12.state]) : "searching " + String(LD2412_BAUDS[b12Idx]) + " baud, OUT=" + String(digitalRead(LD2412_OUT))));
  line(C_DIM, String("  setup: ") + cfg12Txt.substring(0, 46));
  if (cfg12Txt.length() > 46) line(C_DIM, String("  ") + cfg12Txt.substring(46, 92));
  line(C_DIM, String("  fusion: kept ") + String(F.holds) + "x, regained " + String(F.regains) + "x, splits ignored " + String(F.splitsIgnored));
  line(csiState >= CSI_STILL ? C_GREEN : C_RED, String("Wi-Fi: ") + CSI_TXT[csiState] + ", " + String(csiPps) + " pk/s, " + String(csiRssi) + " dBm, " + (routerMode ? "router" : "beacon"));
  line(C_TXT, String("Web: http://") + webAddress());
  if (inaAddr) line(C_TXT, String("INA219: ") + String(inaBusV, 2) + " V  " + String(inaMa, 0) + " mA  " + String(inaBusV * inaMa / 1000.0f, 2) + " W");
  else line(C_DIM, "INA219: not found");
  line(C_TXT, String("Touch: ") + (touchOk ? "on (tap = next page)" : "off (use the buttons)") + "   Saving: nothing");
  line(C_DIM, String("Memory free ") + String(ESP.getFreeHeap() / 1024) + " kB, PSRAM " + String(ESP.getFreePsram() / 1024) + " kB, up " + String(millis() / 1000) + " s");
  y += 4;
  line(C_DIM, "FAR 6 m  NEAR 3 m  PAGE next (hold 1 s: flip screen)");
  line(C_DIM, "ACTION: mirror (RADAR, 3D)");
  line(C_DIM, "learn room (FUSION)  recalibrate (WI-FI)  reset (here)");
}

void drawDisplay() {
  if (!g) return;
  g->fillScreen(ILI9341_BLACK);
  header();
  switch (screen) {
    case SC_RADAR: drawRadar(); break;
    case SC_3D: draw3D(); break;
    case SC_FUSION: drawFusion(); break;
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
    case SC_RADAR: case SC_3D: if (up) rangeMm = 6000; if (down) rangeMm = 3000; if (back) mirror = !mirror; break;
    case SC_FUSION: if (back && ld12Alive() && p12.eng) F.startLearn(millis()); break;
    case SC_WIFI: if (back) csiState = CSI_NO_TX; break;
    default: if (back) F.resetTracks(); break;
  }
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'c') csiState = CSI_NO_TX;
    if (c == 's') screen = (screen + 1) % SC_COUNT;
    if (c == 'r') rangeMm = (rangeMm == 6000) ? 3000 : 6000;
    if (c == 'm') mirror = !mirror;
    if (c == 'l' && ld12Alive() && p12.eng) { F.startLearn(millis()); Serial.println("# learning the room for 10 s: stay out of view"); }
    if (c == 'd') debugLine = !debugLine;
    if (c == 'g') gateLine = !gateLine;
    if (c == 'f') flipScreen();
  }
}

void printDebug() {
  Serial.printf("2450 %ufps", (unsigned)fps50);
  for (const Track &t : F.trk) if (t.used)
    Serial.printf(" | #%u %s%s x=%.0f y=%.0f v=%d 2412=%+.0f", t.id, t.confirmed ? "" : "?", fusion::LABEL_TXT[t.label], t.x, t.y, t.v, t.support);
  Serial.printf(" || 2412 %s own=%s", p12.eng ? "gates" : "basic", P12_TXT[p12.state]);
  if (F.ux.active) Serial.printf(" only-2412=%s@%dmm", F.ux.moving ? "moving" : "still", F.ux.rangeMm);
  if (F.learning) Serial.print(" LEARNING");
  if (F.shaking) Serial.print(" DEVICE-MOVING");
  Serial.printf(" || wifi %s %.3f/%.3f %upk/s || %s\n", CSI_TXT[csiState], csiMotion, csiThr, (unsigned)csiPps, SCENE_TXT[scene]);
}
void printGates() {                            // energy - threshold per gate (moving/still), + = above
  Serial.print("gates mov/still above threshold:");
  for (int gi = 1; gi < GATES; gi++) Serial.printf(" %d:%+.0f/%+.0f", gi, F.exMov(gi), F.exStill(gi));
  Serial.println();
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
const W=720,H=420,cx=W/2,cy=H-20,R=H-40,cols=['#ff5a5a','#ffd24a','#5ab8ff'],LBL=['','person','still','still (kept by LD2412)','static?','object?'];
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
  char buf[520];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", (unsigned long)(millis() - last50));
  int out = 0;
  for (int t = 0; t < MAX_TRK && out < 3; t++) {
    const Track &k = F.trk[t];
    if (!k.used || !k.confirmed) continue;
    n += snprintf(buf + n, sizeof buf - n, "%s[%d,%d,%d,%d]", out ? "," : "", (int)k.x, (int)k.y, k.v, k.label);
    out++;
  }
  for (; out < 3; out++) n += snprintf(buf + n, sizeof buf - n, "%snull", out ? "," : "");
  char l12[64];
  if (!ld12Alive()) snprintf(l12, sizeof l12, "no data");
  else if (F.learning) snprintf(l12, sizeof l12, "learning the room");
  else if (F.ux.active) snprintf(l12, sizeof l12, "%s at %.1f m that the LD2450 cannot place", F.ux.moving ? "movement" : "someone still", F.ux.rangeMm / 1000.0f);
  else snprintf(l12, sizeof l12, "nothing outside the tracks");
  n += snprintf(buf + n, sizeof buf - n, "],\"csi\":[%u,%.3f,%.3f,%u],\"scene\":\"%s\",\"ago\":%ld,\"ld12\":\"%s\"}",
                (unsigned)csiPps, csiMotion, csiThr, csiState, SCENE_TXT[scene],
                lastOutOfView ? (long)((millis() - lastOutOfView) / 1000) : -1L, l12);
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
  tft.begin(TFT_SPI_HZ); tft.setRotation(screenRot3 ? 3 : 1);   // 3 = upright with the buttons below the screen; hold PAGE 1 s to flip
  bootMsg("PULSE starting...", "v4  radar fusion");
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
  Serial.printf("# PULSE handheld v4 | %s | web http://%s | INA219 %s | nothing is saved | d debug, g gates, l learn\n",
                routerMode ? "home router" : "beacon mode", webAddress().c_str(), inaAddr ? "found" : "not found");
}

void loop() {
  read50();
  read12();
  server.handleClient();
  handleInput();
  uint32_t now = millis();
  static uint32_t tHk = 0, tCsi = 0, tDraw = 0, tFps = 0, tIna = 0, f0 = 0;
  if (need50Config) config50();                 // once, after the first LD2450 frame
  if (need12Config) config12();                 // once, after the LD2412's baud rate is found
  if (now - tHk >= 50) { tHk = now; F.tick(now, now - last50 < 1000, ld12Alive()); }
  if (now - tCsi >= 100) { tCsi = now; updateCsi(); updateScene(); }
  if (now - tIna >= 500) { tIna = now; inaUpdate(); }
  if (now - tFps >= 1000) { tFps = now; fps50 = frames50 - f0; f0 = frames50; if (debugLine) printDebug(); if (gateLine) printGates(); }
  if (now - tDraw >= (canvas ? 66u : 250u)) { tDraw = now; read50(); read12(); drawDisplay(); }
}

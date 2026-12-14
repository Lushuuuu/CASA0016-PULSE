// =====================================================================================
// PULSE handheld firmware v1  (UCL CASA0016)  -  one program for the whole device
// =====================================================================================
// Sensors (pins as on carrier PCB v0.2):
//   HLK-LD2450  tracking radar   UART2  radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud
//   HLK-LD2412  presence radar   UART1  radar TX -> GPIO18, radar RX <- GPIO17, OUT -> GPIO8
//   Wi-Fi CSI   motion sensing   one-device mode (pings your router) or beacon mode (csi_tx.ino)
//   INA219      current monitor  I2C SDA GPIO41, SCL GPIO42 (address 0x40 or 0x41, found by scan)
//   ILI9341     2.8" display     CS 10, DC 9, RST 14, MOSI 11, SCK 12 (LED to 3V3)
//   Buttons     UP 4, DOWN 5, SELECT 6, BACK 7 (active low)
//
// Screens (SELECT = next screen):
//   RADAR   LD2450 dots + LD2412 presence + plain-language summary.  UP/DOWN: range 3/6 m.  BACK: mirror.
//   WI-FI   motion level and 30 s history.                          BACK: recalibrate (keep still 10 s).
//   RECORD  label + record experiments to flash.                    UP/DOWN: label.     BACK: start/stop.
//   STATUS  sensor health, packets/s, current draw, web address.
// Recordings are CSV files in flash: download from the web page (http://<address>/log).
// Serial (115200) prints the same lines live. Lines: R = LD2450 target, P = LD2412, C = Wi-Fi, I = current.
//
// Libraries: "Adafruit ILI9341", "Adafruit GFX Library" (Library Manager).
// Board: ESP32S3 Dev Module | PSRAM: OPI PSRAM | Flash 16MB | Partition: any scheme with SPIFFS/LittleFS.
//
// Honesty notes: radar labels are movement rules, not a person classifier; Wi-Fi CSI senses motion,
// not position; LD2412 protocol details are from the reseller/LD2410 family and are checked on arrival.
// Use only with people who know they are being sensed (authorised, consenting tests).
// =====================================================================================
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include "ping/ping_sock.h"

// ------------------------------------------------------------------ settings
static const char *WIFI_SSID = "";          // <- your home Wi-Fi name (2.4 GHz). Empty = beacon mode
static const char *WIFI_PASS = "";          // <- its password (keep it in this file only)
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";
static const uint32_t LD2412_BAUD = 115200; // reseller figure: check when the module arrives
static const int MIN_Y_MM = 150;
static const uint32_t NEW_MS = 1000;
static const float PERSON_PATH_MM = 300;
static const int PERSON_MIN_CMS = 10, OBJECT_MAX_CMS = 300, JUMP_MM = 800;
static const uint8_t CSI_CHANNEL = 6;       // beacon mode channel (same as csi_tx.ino)
static const uint32_t PING_MS = 10, CSI_CAL_MS = 10000;
static const float CSI_K = 3.0f;
static const size_t LOG_MAX_BYTES = 1200000;
const char *LABELS[] = {"empty room", "walk in view", "sit in view", "walk out of view",
                        "walk behind wall", "sit behind wall", "two people", "other"};
static const int N_LABELS = 8;

// ------------------------------------------------------------------ pins
static const int LD2450_RX = 16, LD2450_TX = 15, LD2412_RX = 18, LD2412_TX = 17, LD2412_OUT = 8;
static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13;
static const int I2C_SDA = 41, I2C_SCL = 42;
static const int BTN_PINS[4] = {4, 5, 6, 7};   // UP, DOWN, SELECT, BACK
enum { B_UP, B_DOWN, B_SEL, B_BACK };

HardwareSerial ld50(2), ld12(1);
WebServer server(80);
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;

// ------------------------------------------------------------------ LD2450 tracking
enum Label : uint8_t { L_NONE, L_NEW, L_PERSON, L_OBJECT, L_STILL };
const char *LABEL_TXT[] = {"", "new", "person", "object?", "still?"};
static const int TRAIL = 20;
struct Track {
  bool on = false; int x = 0, y = 0, v = 0;
  uint32_t first = 0; float path = 0; uint8_t label = L_NONE;
  int tx[TRAIL], ty[TRAIL], tn = 0;
};
Track tr[3];
uint32_t ld50Last = 0, ld50Frames = 0, ld50Fps = 0;
uint8_t f50[30]; int i50 = 0;

int decode50(uint16_t raw) { int v = raw & 0x7FFF; return (raw & 0x8000) ? v : -v; }

void updateTrack(Track &k, bool on, int x, int y, int v) {
  uint32_t now = millis();
  if (!on || y < MIN_Y_MM) { k.on = false; k.tn = 0; k.label = L_NONE; return; }
  float jump = k.on ? hypotf(x - k.x, y - k.y) : 0;
  if (!k.on || jump > 1500) { k.first = now; k.path = 0; k.tn = 0; jump = 0; }
  k.path += jump; k.on = true; k.x = x; k.y = y; k.v = v;
  if (k.tn < TRAIL) k.tn++;
  memmove(k.tx + 1, k.tx, sizeof(int) * (TRAIL - 1)); k.tx[0] = x;
  memmove(k.ty + 1, k.ty, sizeof(int) * (TRAIL - 1)); k.ty[0] = y;
  int sp = abs(v);
  if (now - k.first < NEW_MS) k.label = L_NEW;
  else if (sp > OBJECT_MAX_CMS || jump > JUMP_MM) k.label = L_OBJECT;
  else if (k.path > PERSON_PATH_MM || sp >= PERSON_MIN_CMS) k.label = L_PERSON;
  else k.label = L_STILL;
}

void readLD2450() {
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
        for (int t = 0; t < 3; t++) {
          const uint8_t *p = f50 + 4 + t * 8;
          uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), rr = p[6] | (p[7] << 8);
          updateTrack(tr[t], !(rx == 0 && ry == 0 && rs == 0 && rr == 0), decode50(rx), decode50(ry), decode50(rs));
        }
        ld50Frames++; ld50Last = millis();
      }
      i50 = 0;
    }
  }
}

// ------------------------------------------------------------------ LD2412 presence
// Basic report frame (LD2410 family): F4 F3 F2 F1 | len(2) | type 02, AA | state, mov dist(2), mov energy,
// still dist(2), still energy, ... | 55 00 | F8 F7 F6 F5.  state: 0 none, 1 moving, 2 still, 3 both.
struct { uint8_t state = 0; int movCm = 0, stillCm = 0; uint8_t movE = 0, stillE = 0; uint32_t last = 0, frames = 0; } p12;
uint8_t f12[64]; int i12 = 0, len12 = 0;
const char *P12_TXT[] = {"nobody", "moving", "still", "moving + still"};

void readLD2412() {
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
      bool tailOk = f12[i12 - 4] == 0xF8 && f12[i12 - 3] == 0xF7 && f12[i12 - 2] == 0xF6 && f12[i12 - 1] == 0xF5;
      if (tailOk && d[1] == 0xAA) {
        p12.state = d[2] & 3; p12.movCm = d[3] | (d[4] << 8); p12.movE = d[5];
        p12.stillCm = d[6] | (d[7] << 8); p12.stillE = d[8]; p12.last = millis(); p12.frames++;
      }
      i12 = 0;
    }
  }
}
bool ld12Alive() { return millis() - p12.last < 2000; }
bool ld12Present() { return ld12Alive() ? p12.state != 0 : digitalRead(LD2412_OUT) == HIGH; }

// ------------------------------------------------------------------ Wi-Fi CSI
uint8_t TX_MAC[6] = {0x1a, 0x00, 0x00, 0x00, 0x00, 0x01};
static const int CSI_N = 128, CSI_WIN = 50;
portMUX_TYPE csiMux = portMUX_INITIALIZER_UNLOCKED;
volatile float csiBuf[CSI_N];
volatile int csiHead = 0;
volatile uint32_t csiCount = 0;
volatile int csiRssi = 0;
enum CsiState : uint8_t { CSI_NO_TX, CSI_CAL, CSI_STILL, CSI_MOTION };
const char *CSI_TXT[] = {"no signal", "calibrating", "still", "MOTION"};
uint8_t csiState = CSI_NO_TX;
float csiMotion = 0, csiThr = 0, calSum = 0;
uint32_t csiPps = 0, calStart = 0, calN = 0;
bool routerMode = false;

void csiCallback(void *ctx, wifi_csi_info_t *info) {
  if (!info || !info->buf || memcmp(info->mac, TX_MAC, 6) != 0) return;
  int n = info->len / 2; if (n > 64) n = 64;
  float sum = 0, sum2 = 0; int cnt = 0;
  for (int k = 0; k < n; k++) {
    int im = info->buf[2 * k], re = info->buf[2 * k + 1];
    float a = sqrtf((float)(im * im + re * re));
    if (a < 1) continue;
    sum += a; sum2 += a * a; cnt++;
  }
  if (cnt < 10) return;
  float mean = sum / cnt;
  float turb = sqrtf(fmaxf(sum2 / cnt - mean * mean, 0)) / mean;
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

void updateCsi() {
  static uint32_t lastCount = 0, lastT = 0;
  uint32_t now = millis();
  if (now - lastT >= 1000) { csiPps = csiCount - lastCount; lastCount = csiCount; lastT = now; }
  float v[CSI_WIN]; int head;
  portENTER_CRITICAL(&csiMux);
  head = csiHead;
  for (int i = 0; i < CSI_WIN; i++) v[i] = csiBuf[(head - 1 - i + CSI_N) % CSI_N];
  portEXIT_CRITICAL(&csiMux);
  if (csiPps < 10) { csiState = CSI_NO_TX; calN = 0; return; }
  float m = 0, m2 = 0;
  for (int i = 0; i < CSI_WIN; i++) { m += v[i]; m2 += v[i] * v[i]; }
  m /= CSI_WIN;
  csiMotion = fmaxf(m2 / CSI_WIN - m * m, 0) * 1000.0f;
  if (csiState == CSI_NO_TX) { csiState = CSI_CAL; calStart = now; calSum = 0; calN = 0; }
  if (csiState == CSI_CAL) {
    calSum += csiMotion; calN++;
    if (now - calStart >= CSI_CAL_MS && calN > 0) { csiThr = fmaxf(CSI_K * calSum / calN, 0.02f); csiState = CSI_STILL; }
    return;
  }
  csiState = (csiMotion > csiThr) ? CSI_MOTION : CSI_STILL;
}

// ------------------------------------------------------------------ INA219 (no library: raw registers)
uint8_t inaAddr = 0;
float inaBusV = 0, inaMa = 0;
bool inaRead16(uint8_t reg, int16_t &out) {
  Wire.beginTransmission(inaAddr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)inaAddr, 2) != 2) return false;
  out = (int16_t)((Wire.read() << 8) | Wire.read());
  return true;
}
void inaBegin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  for (uint8_t a : {0x40, 0x41, 0x44, 0x45}) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) { inaAddr = a; break; } }
}
void inaUpdate() {
  if (!inaAddr) return;
  int16_t sh, bus;
  if (inaRead16(0x01, sh)) inaMa = sh * 0.01f / 0.1f;              // shunt LSB 10 uV, R = 0.1 ohm -> mA
  if (inaRead16(0x02, bus)) inaBusV = ((uint16_t)bus >> 3) * 0.004f; // bus LSB 4 mV
}

// ------------------------------------------------------------------ scene summary
static const int HIST = 60;
float csiHist[HIST]; int histHead = 0;
uint32_t lastOutOfView = 0;
enum Scene : uint8_t { S_RADAR_ONLY, S_QUIET, S_IN_VIEW, S_STILL_NEAR, S_OUT_OF_VIEW };
const char *SCENE_TXT[] = {"Radar only (Wi-Fi not ready)", "All quiet", "Person in view",
                           "Someone still nearby", "MOVEMENT OUT OF VIEW"};
uint8_t scene = S_QUIET;
int peopleInView = 0;

void updateScene() {
  bool stale = millis() - ld50Last > 1000;
  peopleInView = 0;
  if (!stale) for (int t = 0; t < 3; t++)
    if (tr[t].on && tr[t].label != L_OBJECT) peopleInView++;
  bool still12 = ld12Present() && (!ld12Alive() || p12.state >= 2);
  if (peopleInView > 0) scene = S_IN_VIEW;
  else if (still12) scene = S_STILL_NEAR;
  else if (csiState == CSI_MOTION) { scene = S_OUT_OF_VIEW; lastOutOfView = millis(); }
  else scene = (csiState < CSI_STILL) ? S_RADAR_ONLY : S_QUIET;
  static uint32_t lastH = 0;
  if (millis() - lastH >= 500) {
    lastH = millis();
    csiHist[histHead] = (csiState >= CSI_STILL && csiThr > 0) ? csiMotion / csiThr : 0;
    histHead = (histHead + 1) % HIST;
  }
}

// ------------------------------------------------------------------ recording
bool fsOk = false, recording = false;
File logFile;
int labelIdx = 0;
uint32_t recStart = 0, recLines = 0;

void logLine(const char *line) {
  Serial.println(line);
  if (recording && logFile) {
    if (logFile.size() > LOG_MAX_BYTES) { recording = false; logFile.close(); Serial.println("# recording stopped: flash log full"); return; }
    logFile.println(line); recLines++;
  }
}
size_t logSize() {                     // cached: checked at most once a second
  static size_t sz = 0; static uint32_t t = 0;
  if (millis() - t > 1000 || t == 0) {
    t = millis();
    if (recording && logFile) sz = logFile.size();
    else { File f = LittleFS.open("/log.csv", "r"); sz = f ? f.size() : 0; if (f) f.close(); }
  }
  return sz;
}
void toggleRecording() {
  if (!fsOk) return;
  if (recording) { recording = false; logFile.close(); Serial.println("# recording stopped"); return; }
  logFile = LittleFS.open("/log.csv", "a");
  if (!logFile) return;
  if (logFile.size() == 0) logFile.println("type,ms,label,a,b,c,d,e,f,g");
  char b[96]; snprintf(b, sizeof b, "M,%lu,%s,start", (unsigned long)millis(), LABELS[labelIdx]);
  recording = true; recStart = millis(); recLines = 0; logLine(b);
}

void logTick() {
  char b[128]; unsigned long now = millis(); const char *lab = LABELS[labelIdx];
  for (int t = 0; t < 3; t++) if (tr[t].on) {
    snprintf(b, sizeof b, "R,%lu,%s,%d,%d,%d,%d,%d,%s", now, lab, t + 1, tr[t].x, tr[t].y, tr[t].v,
             (int)hypotf(tr[t].x, tr[t].y), LABEL_TXT[tr[t].label]);
    logLine(b);
  }
  snprintf(b, sizeof b, "P,%lu,%s,%d,%d,%d,%d,%d,%d", now, lab, ld12Alive() ? p12.state : -1, p12.movCm, p12.movE,
           p12.stillCm, p12.stillE, digitalRead(LD2412_OUT));
  logLine(b);
  snprintf(b, sizeof b, "C,%lu,%s,%u,%.3f,%.3f,%s,%d,%s", now, lab, (unsigned)csiPps, csiMotion, csiThr,
           CSI_TXT[csiState], csiRssi, SCENE_TXT[scene]);
  logLine(b);
  if (inaAddr) { snprintf(b, sizeof b, "I,%lu,%s,%.3f,%.1f", now, lab, inaBusV, inaMa); logLine(b); }
}

// ------------------------------------------------------------------ buttons
uint8_t btnStable[4] = {1, 1, 1, 1}, btnLast[4] = {1, 1, 1, 1};
uint32_t btnT[4] = {0, 0, 0, 0};
bool btnPressed[4] = {false, false, false, false};
void readButtons() {
  for (int i = 0; i < 4; i++) {
    uint8_t r = digitalRead(BTN_PINS[i]);
    if (r != btnLast[i]) { btnLast[i] = r; btnT[i] = millis(); }
    if (millis() - btnT[i] > 30 && r != btnStable[i]) { btnStable[i] = r; if (r == LOW) btnPressed[i] = true; }
  }
}
bool took(int i) { bool p = btnPressed[i]; btnPressed[i] = false; return p; }

// ------------------------------------------------------------------ display
enum Screen { SC_RADAR, SC_WIFI, SC_REC, SC_STATUS, SC_COUNT };
const char *SCREEN_TXT[] = {"RADAR", "WI-FI", "RECORD", "STATUS"};
int screen = SC_RADAR, rangeMm = 6000;
bool mirror = false;
static const int CX = 160, CY = 232, RR = 172;
const uint16_t C_GRID = 0x0300, C_SWEEP = 0x07E8, C_TXT = 0x7FF6, C_RED = ILI9341_RED;
const uint16_t C_T[3] = {0xF9A9, 0xFE89, 0x5DDF};

void toScreen(int x, int y, int &sx, int &sy) {
  float s = (float)RR / rangeMm; sx = CX + (int)((mirror ? -x : x) * s); sy = CY - (int)(y * s);
}
void arc(int r, uint16_t col) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += 4) {
    float t = a * DEG_TO_RAD; int x = CX + r * sinf(t), y = CY - r * cosf(t);
    if (a > -60) canvas->drawLine(px, py, x, y, col);
    px = x; py = y;
  }
}
String webAddress() { return routerMode ? WiFi.localIP().toString() : String("192.168.4.1 (PULSE-radar)"); }

void header() {
  canvas->fillRect(0, 0, 320, 14, 0x0841);
  canvas->setTextSize(1); canvas->setTextColor(C_TXT); canvas->setCursor(4, 3);
  canvas->printf("PULSE  %s", SCREEN_TXT[screen]);
  if (recording) { canvas->fillCircle(250, 7, 4, C_RED); canvas->setTextColor(C_RED); canvas->setCursor(258, 3); canvas->print("REC"); }
  canvas->setTextColor(C_GRID); canvas->setCursor(292, 3); canvas->print("SEL>");
}

void drawRadar() {
  for (int m = 1; m <= rangeMm / 1000; m++) {
    int r = RR * m * 1000 / rangeMm; arc(r, C_GRID);
    canvas->setTextColor(C_GRID); canvas->setCursor(CX + 3, CY - r + 2); canvas->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) { float t = a * DEG_TO_RAD; canvas->drawLine(CX, CY, CX + RR * sinf(t), CY - RR * cosf(t), C_GRID); }
  float sw = sinf(millis() / 700.0f) * 60 * DEG_TO_RAD;
  canvas->drawLine(CX, CY, CX + RR * sinf(sw), CY - RR * cosf(sw), C_SWEEP);
  bool stale = millis() - ld50Last > 1000;
  for (int t = 0; t < 3; t++) {
    Track &k = tr[t];
    if (!k.on || stale) continue;
    for (int i = k.tn - 1; i >= 1; i--) { int sx, sy; toScreen(k.tx[i], k.ty[i], sx, sy); canvas->drawPixel(sx, sy, C_T[t]); }
    int sx, sy; toScreen(k.x, k.y, sx, sy);
    if (k.label == L_PERSON) canvas->fillCircle(sx, sy, 6, C_T[t]); else canvas->drawCircle(sx, sy, 6, C_T[t]);
    canvas->setTextColor(C_T[t]); canvas->setCursor(sx + 8, sy - 10);
    canvas->printf("%.1fm %s", hypotf(k.x, k.y) / 1000.0f, LABEL_TXT[k.label]);
  }
  // LD2412 presence (top left) and Wi-Fi bar (top right)
  canvas->setTextColor(ld12Present() ? C_SWEEP : C_GRID); canvas->setCursor(4, 20);
  if (ld12Alive()) canvas->printf("LD2412: %s %s", P12_TXT[p12.state],
                                  p12.state ? (String(p12.state >= 2 ? p12.stillCm : p12.movCm) + "cm").c_str() : "");
  else canvas->printf("LD2412 OUT: %s", ld12Present() ? "present" : "-");
  canvas->setTextColor(csiState == CSI_MOTION ? C_RED : C_GRID); canvas->setCursor(214, 20);
  canvas->printf("Wi-Fi %s", CSI_TXT[csiState]);
  if (stale) { canvas->setTextColor(C_RED); canvas->setCursor(4, 31); canvas->print("LD2450: no data"); }
  // summary (bottom left, outside the fan)
  bool alert = scene == S_OUT_OF_VIEW;
  canvas->setTextColor(alert ? C_RED : C_TXT); canvas->setTextSize(alert ? 2 : 1);
  canvas->setCursor(4, alert ? 192 : 205);
  if (alert) { canvas->print("MOVEMENT"); canvas->setCursor(4, 209); canvas->print("OUT OF VIEW"); }
  else if (scene == S_IN_VIEW) canvas->printf("%d in view", peopleInView);
  else canvas->print(SCENE_TXT[scene]);
  canvas->setTextSize(1);
  canvas->setTextColor(C_GRID); canvas->setCursor(250, 228); canvas->printf("%dm %s", rangeMm / 1000, mirror ? "mir" : "");
}

void drawWifi() {
  canvas->setTextColor(csiState == CSI_MOTION ? C_RED : C_TXT); canvas->setTextSize(3);
  canvas->setCursor(10, 30); canvas->print(CSI_TXT[csiState]);
  canvas->setTextSize(1); canvas->setTextColor(C_TXT); canvas->setCursor(10, 62);
  canvas->printf("level %.2f   threshold %.2f   %u packets/s   %d dBm", csiMotion, csiThr, (unsigned)csiPps, csiRssi);
  int gx = 10, gy = 80, gw = 300, gh = 120;
  canvas->drawRect(gx, gy, gw, gh, C_GRID);
  int thrY = gy + gh - gh / 3; canvas->drawFastHLine(gx, thrY, gw, C_GRID);
  for (int i = 0; i < HIST; i++) {
    float r = csiHist[(histHead + i) % HIST];
    int h = (int)fminf(gh - 2, r * gh / 3.0f), x = gx + 2 + i * (gw - 4) / HIST;
    canvas->fillRect(x, gy + gh - 1 - h, (gw - 4) / HIST - 1, h, r > 1 ? C_RED : C_SWEEP);
  }
  canvas->setTextColor(C_GRID); canvas->setCursor(10, 206); canvas->print("last 30 s    line = motion threshold");
  canvas->setCursor(10, 220);
  canvas->print(routerMode ? "source: home router (keep the device still)" : "source: beacon board (csi_tx)");
  canvas->setCursor(10, 230); canvas->print("BACK = recalibrate (room still for 10 s)");
}

void drawRec() {
  canvas->setTextSize(1); canvas->setTextColor(C_GRID); canvas->setCursor(10, 24); canvas->print("Experiment label (UP/DOWN):");
  canvas->setTextSize(2); canvas->setTextColor(C_TXT); canvas->setCursor(10, 40); canvas->print(LABELS[labelIdx]);
  canvas->setTextSize(3); canvas->setCursor(10, 80);
  if (!fsOk) { canvas->setTextColor(C_RED); canvas->setTextSize(1); canvas->print("Flash storage not available (partition scheme)"); }
  else if (recording) {
    canvas->setTextColor(C_RED); canvas->printf("REC %lus", (unsigned long)((millis() - recStart) / 1000));
    canvas->setTextSize(1); canvas->setTextColor(C_TXT); canvas->setCursor(10, 115); canvas->printf("%lu lines this run", (unsigned long)recLines);
  } else { canvas->setTextColor(C_SWEEP); canvas->print("ready"); }
  canvas->setTextSize(1); canvas->setTextColor(C_GRID);
  if (fsOk) { canvas->setCursor(10, 140); canvas->printf("log file: %u kB of %u kB", (unsigned)(logSize() / 1024), (unsigned)(LOG_MAX_BYTES / 1024)); }
  canvas->setCursor(10, 160); canvas->print("BACK = start / stop recording");
  canvas->setCursor(10, 174); canvas->print("Download: http://"); canvas->print(webAddress()); canvas->print("/log");
  canvas->setCursor(10, 200); canvas->print("Only record people who have agreed to take part.");
}

void drawStatus() {
  canvas->setTextSize(1); int y = 24;
  auto line = [&](uint16_t col, const String &s) { canvas->setTextColor(col); canvas->setCursor(10, y); canvas->print(s); y += 14; };
  bool ok50 = millis() - ld50Last < 1000;
  line(ok50 ? C_SWEEP : C_RED, String("LD2450: ") + (ok50 ? "OK  " + String(ld50Fps) + " frames/s" : "no data (check TX->GPIO16, 5V)"));
  line(ld12Alive() ? C_SWEEP : C_RED, String("LD2412: ") + (ld12Alive() ? "OK  " + String(P12_TXT[p12.state]) : "no data at " + String(LD2412_BAUD) + " baud (OUT pin " + String(digitalRead(LD2412_OUT)) + ")"));
  line(csiState >= CSI_STILL ? C_SWEEP : C_RED, String("Wi-Fi CSI: ") + CSI_TXT[csiState] + "  " + String(csiPps) + " pk/s  " + String(csiRssi) + " dBm");
  line(C_TXT, String("Mode: ") + (routerMode ? "one device (home router)" : "beacon (PULSE-radar network)"));
  line(C_TXT, String("Web: http://") + webAddress());
  if (inaAddr) line(C_TXT, String("INA219 0x") + String(inaAddr, HEX) + ": " + String(inaBusV, 2) + " V  " + String(inaMa, 0) + " mA (radars+display)");
  else line(C_GRID, "INA219: not found");
  line(fsOk ? C_TXT : C_RED, fsOk ? "Flash log: OK" : "Flash log: unavailable");
  line(C_GRID, String("Free memory: ") + String(ESP.getFreeHeap() / 1024) + " kB  PSRAM " + String(ESP.getFreePsram() / 1024) + " kB");
  line(C_GRID, String("Uptime: ") + String(millis() / 1000) + " s");
}

void drawDisplay() {
  if (!canvas) return;
  canvas->fillScreen(ILI9341_BLACK);
  header();
  switch (screen) {
    case SC_RADAR: drawRadar(); break;
    case SC_WIFI: drawWifi(); break;
    case SC_REC: drawRec(); break;
    default: drawStatus(); break;
  }
  tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

void handleButtons() {
  if (took(B_SEL)) screen = (screen + 1) % SC_COUNT;
  bool up = took(B_UP), down = took(B_DOWN), back = took(B_BACK);
  switch (screen) {
    case SC_RADAR: if (up || down) rangeMm = (rangeMm == 6000) ? 3000 : 6000; if (back) mirror = !mirror; break;
    case SC_WIFI: if (back) csiState = CSI_NO_TX; break;
    case SC_REC:
      if (!recording) { if (up) labelIdx = (labelIdx + 1) % N_LABELS; if (down) labelIdx = (labelIdx + N_LABELS - 1) % N_LABELS; }
      if (back) toggleRecording();
      break;
    default: break;
  }
}

// ------------------------------------------------------------------ web
const char PAGE[] = R"rawliteral(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>PULSE radar</title>
<style>body{margin:0;background:#06120c;color:#7cffb2;font-family:monospace;text-align:center}
canvas{width:100%;max-width:720px}#info{white-space:pre;font-size:15px;line-height:1.5}
button{background:#0b2a1a;color:#7cffb2;border:1px solid #2f8a5a;padding:8px 14px;margin:6px;font-family:monospace;font-size:14px}</style></head>
<body><canvas id="c" width="720" height="420"></canvas>
<div><button id="m">mirror left/right</button><button id="r">range: 6 m</button></div>
<div id="info">waiting for radar...</div><p><a style="color:#7cffb2" href="/log">download recorded data (CSV)</a></p>
<script>
const c=document.getElementById('c'),g=c.getContext('2d');
const W=720,H=420,cx=W/2,cy=H-20,R=H-40,cols=['#ff5a5a','#ffd24a','#5ab8ff'],LBL=['','new','person','object?','still?'];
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
  char buf[400];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", (unsigned long)(millis() - ld50Last));
  for (int t = 0; t < 3; t++) {
    if (tr[t].on) n += snprintf(buf + n, sizeof buf - n, "[%d,%d,%d,%d]", tr[t].x, tr[t].y, tr[t].v, tr[t].label);
    else n += snprintf(buf + n, sizeof buf - n, "null");
    if (t < 2) n += snprintf(buf + n, sizeof buf - n, ",");
  }
  n += snprintf(buf + n, sizeof buf - n, "],\"csi\":[%u,%.3f,%.3f,%u],\"scene\":\"%s\",\"ago\":%ld,\"ld12\":\"%s\"}",
                (unsigned)csiPps, csiMotion, csiThr, csiState, SCENE_TXT[scene],
                lastOutOfView ? (long)((millis() - lastOutOfView) / 1000) : -1L,
                ld12Alive() ? P12_TXT[p12.state] : "no data");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}
void handleLog() {
  if (!fsOk || !LittleFS.exists("/log.csv")) { server.send(404, "text/plain", "no recording yet"); return; }
  if (recording && logFile) logFile.flush();
  File f = LittleFS.open("/log.csv", "r");
  server.sendHeader("Content-Disposition", "attachment; filename=pulse_log.csv");
  server.streamFile(f, "text/csv");
  f.close();
}
void handleClear() {
  if (recording) { recording = false; logFile.close(); }
  if (fsOk) LittleFS.remove("/log.csv");
  server.send(200, "text/plain", "log cleared");
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  Serial.begin(115200);
  delay(1200);
  for (int i = 0; i < 4; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  pinMode(LD2412_OUT, INPUT);
  ld50.setRxBufferSize(4096); ld50.begin(256000, SERIAL_8N1, LD2450_RX, LD2450_TX);
  ld12.setRxBufferSize(2048); ld12.begin(LD2412_BAUD, SERIAL_8N1, LD2412_RX, LD2412_TX);
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(20000000); tft.setRotation(1); tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(40, 100); tft.print("PULSE starting...");
  canvas = new GFXcanvas16(320, 240);
  if (!canvas->getBuffer()) { delete canvas; canvas = nullptr; Serial.println("!! no memory for screen buffer: set PSRAM to OPI PSRAM"); }
  inaBegin();
  fsOk = LittleFS.begin(true);
  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.begin(WIFI_SSID, WIFI_PASS);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) delay(500);
    routerMode = WiFi.status() == WL_CONNECTED;
  }
  if (routerMode) { memcpy(TX_MAC, WiFi.BSSID(), 6); startCsi(); startPing(); }
  else { WiFi.disconnect(true); WiFi.mode(WIFI_AP); WiFi.softAP(AP_SSID, AP_PASS, CSI_CHANNEL); startCsi(); }
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/t", handleData);
  server.on("/log", handleLog);
  server.on("/clear", handleClear);
  server.begin();
  Serial.printf("# PULSE handheld v1 | %s | web http://%s | INA219 %s | flash log %s\n",
                routerMode ? "one-device (router)" : "beacon mode", webAddress().c_str(),
                inaAddr ? "found" : "not found", fsOk ? "ok" : "unavailable");
  Serial.println("# R,ms,label,target,x_mm,y_mm,speed_cms,dist_mm,radar_label");
  Serial.println("# P,ms,label,ld2412_state(-1=no data),moving_cm,moving_energy,still_cm,still_energy,out_pin");
  Serial.println("# C,ms,label,csi_pps,csi_motion,csi_threshold,csi_state,rssi_dbm,scene");
  Serial.println("# I,ms,label,bus_V,current_mA");
}

void loop() {
  readLD2450();
  readLD2412();
  server.handleClient();
  readButtons();
  handleButtons();
  if (Serial.available()) { char c = Serial.read(); if (c == 'c') csiState = CSI_NO_TX; if (c == 'r') toggleRecording(); }
  uint32_t now = millis();
  static uint32_t tCsi = 0, tDraw = 0, tLog = 0, tFps = 0, tIna = 0, f0 = 0;
  if (now - tCsi >= 100) { tCsi = now; updateCsi(); updateScene(); }
  if (now - tIna >= 500) { tIna = now; inaUpdate(); }
  if (now - tFps >= 1000) { tFps = now; ld50Fps = ld50Frames - f0; f0 = ld50Frames; }
  if (now - tLog >= 100) { tLog = now; logTick(); }
  if (now - tDraw >= 60) { tDraw = now; drawDisplay(); }
}

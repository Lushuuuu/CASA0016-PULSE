// PULSE radar + CSI v2: HLK-LD2450 targets and Wi-Fi CSI motion on the 2.8" display and in a web browser.
// ONE-DEVICE MODE (default): type your home Wi-Fi name and password into WIFI_SSID / WIFI_PASS below.
//   The handheld joins your router and pings it 100 times a second; CSI is measured on the router's
//   replies, so no second board is needed. Wi-Fi sensing only works while the handheld is held still
//   or put down (moving it changes the signal by itself). The web page is at the IP shown on screen.
// BEACON MODE: leave WIFI_SSID empty ("") and run csi_tx.ino on the spare ESP32. The handheld then
//   makes its own network "PULSE-radar" (password pulse1234, http://192.168.4.1).
// CSI calibrates for 10 s when packets first arrive: keep the room still then.
// Send "c" in the Serial Monitor to calibrate again.
// - Display: same pins as PCB v0.2 (CS 10, DC 9, RST 14, MOSI 11, SCK 12; LED to 3V3).
// - Web: join Wi-Fi "PULSE-radar" (password pulse1234), open http://192.168.4.1
// - Serial (115200), 10 times a second: "R,..." lines per radar target and one "C,..." CSI line.
// Libraries (Library Manager): "Adafruit ILI9341" and "Adafruit GFX Library".
// Board: ESP32S3 Dev Module, PSRAM: OPI PSRAM, Flash 16MB.
//
// About the labels: the LD2450 itself ignores things that do not move (furniture, walls).
// The labels below are simple rules on how a target moves, NOT a proven person detector:
//   new     = seen for less than 1 s
//   person  = has moved like a person (walked > 0.3 m, or speed 0.1-3 m/s)
//   still?  = present for > 1 s but hardly moving (a person standing still, or a reflection)
//   object? = moves too fast or jumps around (fan, swinging door, radar glitch)
// The thresholds are at the top so they can be tuned against measured data.
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include "ping/ping_sock.h"

// ---- pins (PCB v0.2) ----
static const int LD2450_RX_PIN = 16, LD2450_TX_PIN = 15;
static const int TFT_CS = 10, TFT_DC = 9, TFT_RST = 14, TFT_MOSI = 11, TFT_SCK = 12, TFT_MISO = 13;
// ---- settings ----
static const bool MIRROR = false;          // set true if left/right are swapped on screen
static const int RANGE_MM = 6000;          // radar screen range
static const int MIN_Y_MM = 150;           // ignore anything closer than this (near-field noise)
static const uint32_t NEW_MS = 1000;       // how long before a target gets a label
static const float PERSON_PATH_MM = 300;   // walked at least this far
static const int PERSON_MIN_CMS = 10;      // or moving at least this fast (cm/s)
static const int OBJECT_MAX_CMS = 300;     // faster than this: not a walking person
static const int JUMP_MM = 800;            // position jump between frames: glitch or another target
static const char *WIFI_SSID = "";          // <- your home Wi-Fi name (2.4 GHz), e.g. as shown on your phone
static const char *WIFI_PASS = "";          // <- its password (keep it in this file only; do not share it)
static const uint32_t PING_MS = 10;         // router ping interval: 100 per second
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";
// ---- CSI settings ----
static const uint8_t CSI_CHANNEL = 6;                                    // same as csi_tx.ino
uint8_t TX_MAC[6] = {0x1a, 0x00, 0x00, 0x00, 0x00, 0x01};   // same as csi_tx.ino (updated if it sends from another MAC)
static const int CSI_N = 128, CSI_WIN = 50;    // ring buffer, window (~0.5 s at 100 packets/s)
static const uint32_t CSI_CAL_MS = 10000;      // calibration time (room still)
static const float CSI_K = 3.0f;               // motion threshold = K x calibrated baseline

enum Label : uint8_t { L_NONE, L_NEW, L_PERSON, L_OBJECT, L_STILL };
const char *LABEL_TXT[] = {"", "new", "person", "object?", "still?"};

HardwareSerial radar(2);
WebServer server(80);
Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);
GFXcanvas16 *canvas = nullptr;

static const int TRAIL = 20;
struct Track {
  bool on = false; int x = 0, y = 0, v = 0;
  uint32_t first = 0; float path = 0; uint8_t label = L_NONE;
  int tx[TRAIL], ty[TRAIL], tn = 0;
};
Track tr[3];

// ---- CSI state ----
portMUX_TYPE csiMux = portMUX_INITIALIZER_UNLOCKED;
volatile float csiBuf[CSI_N];
volatile int csiHead = 0;
volatile uint32_t csiCount = 0;
volatile int csiRssi = 0;
enum CsiState : uint8_t { CSI_NO_TX, CSI_CAL, CSI_STILL, CSI_MOTION };
const char *CSI_TXT[] = {"no TX", "calibrating", "still", "MOTION"};
uint8_t csiState = CSI_NO_TX;
float csiMotion = 0, csiThr = 0, calSum = 0;
uint32_t csiPps = 0, calStart = 0, calN = 0;

// Called by the Wi-Fi driver for every received packet: keep it short.
void csiCallback(void *ctx, wifi_csi_info_t *info) {
  if (!info || !info->buf || memcmp(info->mac, TX_MAC, 6) != 0) return;
  int n = info->len / 2;
  if (n > 64) n = 64;                          // L-LTF: 64 subcarriers, 2 bytes (imag, real) each
  float sum = 0, sum2 = 0; int cnt = 0;
  for (int k = 0; k < n; k++) {
    int im = info->buf[2 * k], re = info->buf[2 * k + 1];
    float a = sqrtf((float)(im * im + re * re));
    if (a < 1) continue;                       // skip null/guard subcarriers
    sum += a; sum2 += a * a; cnt++;
  }
  if (cnt < 10) return;
  float mean = sum / cnt;
  float turb = sqrtf(fmaxf(sum2 / cnt - mean * mean, 0)) / mean;   // spread across subcarriers, gain-free
  portENTER_CRITICAL(&csiMux);
  csiBuf[csiHead] = turb; csiHead = (csiHead + 1) % CSI_N; csiCount++; csiRssi = info->rx_ctrl.rssi;
  portEXIT_CRITICAL(&csiMux);
}

// If the transmitter could not use the fixed MAC, learn its real MAC from its "PULSE" packets.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void espNowRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) { const uint8_t *mac = info->src_addr;
#else
void espNowRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len >= 5 && memcmp(data, "PULSE", 5) == 0 && memcmp(mac, TX_MAC, 6) != 0) memcpy(TX_MAC, mac, 6);
}

void startCsi() {
  esp_now_init();                              // lets the driver accept the ESP-NOW packets
  esp_now_register_recv_cb(espNowRecv);
  wifi_csi_config_t cfg = {};
  cfg.lltf_en = true; cfg.htltf_en = false; cfg.stbc_htltf2_en = false; cfg.ltf_merge_en = true;
  cfg.channel_filter_en = false; cfg.manu_scale = false; cfg.shift = 0;
  esp_wifi_set_csi_config(&cfg);
  esp_wifi_set_csi_rx_cb(csiCallback, nullptr);
  esp_wifi_set_csi(true);
}

// One-device mode: ping the router continuously; its replies carry the CSI we measure.
void startPing() {
  esp_ping_config_t pc = ESP_PING_DEFAULT_CONFIG();
  IPAddress gw = WiFi.gatewayIP();
  IP_ADDR4(&pc.target_addr, gw[0], gw[1], gw[2], gw[3]);
  pc.count = ESP_PING_COUNT_INFINITE;
  pc.interval_ms = PING_MS;
  pc.timeout_ms = 1000;
  pc.data_size = 1;
  pc.task_stack_size = 4096;
  esp_ping_callbacks_t cbs = {};
  esp_ping_handle_t h;
  if (esp_ping_new_session(&pc, &cbs, &h) == ESP_OK) esp_ping_start(h);
  else Serial.println("!! ping could not start");
}

// Motion = variance of the turbulence over the last ~0.5 s (x 1000 to make readable numbers)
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

// ---- team mode: combine what the radar sees with what Wi-Fi senses ----
static const int HIST = 60;                    // 30 s of history, one point every 0.5 s
float csiHist[HIST]; int histHead = 0;
uint32_t lastOutOfView = 0;
enum Scene : uint8_t { S_RADAR_ONLY, S_QUIET, S_IN_VIEW, S_IN_VIEW_ONLY, S_OUT_OF_VIEW };
const char *SCENE_TXT[] = {"Radar only (Wi-Fi not ready)", "All quiet", "Person in view",
                           "Person in view, Wi-Fi quiet", "MOVEMENT OUT OF VIEW"};
uint8_t scene = S_RADAR_ONLY;
int peopleInView = 0;

void updateScene(bool radarStale) {
  peopleInView = 0;
  if (!radarStale) for (int t = 0; t < 3; t++)
    if (tr[t].on && (tr[t].label == L_PERSON || tr[t].label == L_NEW || tr[t].label == L_STILL)) peopleInView++;
  if (csiState < CSI_STILL) scene = S_RADAR_ONLY;
  else if (peopleInView > 0) scene = (csiState == CSI_MOTION) ? S_IN_VIEW : S_IN_VIEW_ONLY;
  else if (csiState == CSI_MOTION) { scene = S_OUT_OF_VIEW; lastOutOfView = millis(); }
  else scene = S_QUIET;
  static uint32_t lastH = 0;
  if (millis() - lastH >= 500) {
    lastH = millis();
    csiHist[histHead] = (csiState >= CSI_STILL && csiThr > 0) ? csiMotion / csiThr : 0;
    histHead = (histHead + 1) % HIST;
  }
}
uint32_t lastFrameMs = 0, frames = 0, fps = 0, fpsCount = 0, fpsT = 0;
uint8_t frame[30];
int idx = 0;

int decode(uint16_t raw) { int v = raw & 0x7FFF; return (raw & 0x8000) ? v : -v; }

void updateTrack(Track &k, bool on, int x, int y, int v) {
  uint32_t now = millis();
  if (!on || y < MIN_Y_MM) { k.on = false; k.tn = 0; k.label = L_NONE; return; }
  float jump = k.on ? hypotf(x - k.x, y - k.y) : 0;
  if (!k.on || jump > 1500) { k.first = now; k.path = 0; k.tn = 0; jump = 0; }   // new target
  k.path += jump;
  k.on = true; k.x = x; k.y = y; k.v = v;
  if (k.tn < TRAIL) k.tn++;
  memmove(k.tx + 1, k.tx, sizeof(int) * (TRAIL - 1)); k.tx[0] = x;
  memmove(k.ty + 1, k.ty, sizeof(int) * (TRAIL - 1)); k.ty[0] = y;
  int sp = abs(v);
  if (now - k.first < NEW_MS) k.label = L_NEW;
  else if (sp > OBJECT_MAX_CMS || jump > JUMP_MM) k.label = L_OBJECT;
  else if (k.path > PERSON_PATH_MM || sp >= PERSON_MIN_CMS) k.label = L_PERSON;
  else k.label = L_STILL;
}

void parseFrame() {
  for (int t = 0; t < 3; t++) {
    const uint8_t *p = frame + 4 + t * 8;
    uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), res = p[6] | (p[7] << 8);
    bool on = !(rx == 0 && ry == 0 && rs == 0 && res == 0);
    updateTrack(tr[t], on, decode(rx), decode(ry), decode(rs));
  }
  frames++; fpsCount++; lastFrameMs = millis();
}

void readRadar() {
  static const uint8_t header[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (radar.available()) {
    uint8_t b = radar.read();
    if (idx < 4) {
      if (b == header[idx]) frame[idx++] = b;
      else if (b == 0xAA) { frame[0] = b; idx = 1; }
      else idx = 0;
      continue;
    }
    frame[idx++] = b;
    if (idx == 30) { if (frame[28] == 0x55 && frame[29] == 0xCC) parseFrame(); idx = 0; }
  }
}

// ---------------- display ----------------
static const int CX = 160, CY = 232, RR = 178;   // radar fan: bottom centre, radius in pixels
const uint16_t C_GRID = 0x0300, C_SWEEP = 0x07E8, C_TXT = 0x7FF6;
const uint16_t C_T[3] = {0xF9A9, 0xFE89, 0x5DDF};

void toScreen(int x, int y, int &sx, int &sy) {
  float s = (float)RR / RANGE_MM;
  sx = CX + (int)((MIRROR ? -x : x) * s); sy = CY - (int)(y * s);
}

void drawArc(int r, uint16_t col) {
  int px = 0, py = 0;
  for (int a = -60; a <= 60; a += 4) {
    float t = a * DEG_TO_RAD; int x = CX + r * sinf(t), y = CY - r * cosf(t);
    if (a > -60) canvas->drawLine(px, py, x, y, col);
    px = x; py = y;
  }
}

void drawDisplay() {
  if (!canvas) return;
  canvas->fillScreen(ILI9341_BLACK);
  for (int m = 1; m <= RANGE_MM / 1000; m++) {
    int r = RR * m * 1000 / RANGE_MM; drawArc(r, C_GRID);
    canvas->setTextColor(C_GRID); canvas->setCursor(CX + 3, CY - r + 2); canvas->printf("%dm", m);
  }
  for (int a = -60; a <= 60; a += 30) {
    float t = a * DEG_TO_RAD; canvas->drawLine(CX, CY, CX + RR * sinf(t), CY - RR * cosf(t), C_GRID);
  }
  float sw = sinf(millis() / 700.0f) * 60 * DEG_TO_RAD;
  canvas->drawLine(CX, CY, CX + RR * sinf(sw), CY - RR * cosf(sw), C_SWEEP);
  bool stale = millis() - lastFrameMs > 1000;
  canvas->setTextColor(C_TXT); canvas->setTextSize(1);
  for (int t = 0; t < 3; t++) {
    Track &k = tr[t];
    canvas->setCursor(4, 4 + t * 11);
    if (!k.on || stale) { canvas->setTextColor(C_GRID); canvas->printf("T%d  -", t + 1); continue; }
    for (int i = k.tn - 1; i >= 1; i--) { int sx, sy; toScreen(k.tx[i], k.ty[i], sx, sy); canvas->drawPixel(sx, sy, C_T[t]); }
    int sx, sy; toScreen(k.x, k.y, sx, sy);
    if (k.label == L_PERSON) canvas->fillCircle(sx, sy, 6, C_T[t]); else canvas->drawCircle(sx, sy, 6, C_T[t]);
    canvas->setTextColor(C_T[t]);
    canvas->setCursor(sx + 8, sy - 10); canvas->printf("T%d %s", t + 1, LABEL_TXT[k.label]);
    canvas->setCursor(4, 4 + t * 11);
    canvas->printf("T%d %4.2fm %4ddeg %5.2fm/s %s", t + 1, hypotf(k.x, k.y) / 1000.0f,
                   (int)roundf(atan2f(MIRROR ? -k.x : k.x, k.y) * RAD_TO_DEG), k.v / 100.0f, LABEL_TXT[k.label]);
  }
  updateScene(stale);
  // plain-language summary (bottom left, outside the radar fan)
  canvas->setTextColor(scene == S_OUT_OF_VIEW ? ILI9341_RED : C_TXT);
  canvas->setTextSize(scene == S_OUT_OF_VIEW ? 2 : 1);
  canvas->setCursor(4, scene == S_OUT_OF_VIEW ? 190 : 200);
  if (scene == S_OUT_OF_VIEW) { canvas->print("MOVEMENT"); canvas->setCursor(4, 207); canvas->print("OUT OF VIEW"); }
  else if (scene == S_IN_VIEW || scene == S_IN_VIEW_ONLY) canvas->printf("%d in view", peopleInView);
  else canvas->print(SCENE_TXT[scene]);
  canvas->setTextSize(1);
  if (scene != S_OUT_OF_VIEW && lastOutOfView) {
    canvas->setTextColor(C_GRID); canvas->setCursor(4, 212);
    canvas->printf("out-of-view %lus ago", (unsigned long)((millis() - lastOutOfView) / 1000));
  }
  // Wi-Fi motion history: last 30 s, dashed line = threshold
  canvas->fillRect(246, 62, 72, 34, ILI9341_BLACK);
  canvas->drawRect(246, 62, 72, 34, C_GRID);
  canvas->drawFastHLine(247, 79, 70, C_GRID);
  for (int i = 0; i < HIST; i++) {
    float r = csiHist[(histHead + i) % HIST];
    int h = (int)fminf(32, r * 16);                  // threshold = 16 px high
    canvas->drawFastVLine(247 + i + 5, 95 - h, h, r > 1 ? ILI9341_RED : C_SWEEP);
  }
  canvas->setTextColor(C_GRID); canvas->setCursor(246, 98); canvas->print("Wi-Fi 30s");
  canvas->setTextColor(stale ? ILI9341_RED : C_GRID);
  canvas->setCursor(250, 4); canvas->print(stale ? "NO RADAR" : "LD2450");
  canvas->setCursor(250, 15); canvas->printf("%2u fps", (unsigned)fps);
  canvas->setTextColor(csiState == CSI_MOTION ? ILI9341_RED : C_TXT);
  canvas->setCursor(214, 30); canvas->printf("CSI %-11s", CSI_TXT[csiState]);
  canvas->drawRect(214, 41, 102, 8, C_GRID);
  if (csiState >= CSI_STILL) {
    int w = (int)fminf(100.0f, 50.0f * csiMotion / csiThr);    // half-way = threshold
    canvas->fillRect(215, 42, w, 6, csiState == CSI_MOTION ? ILI9341_RED : C_SWEEP);
    canvas->drawFastVLine(264, 40, 10, C_TXT);
  }
  canvas->setTextColor(C_GRID); canvas->setCursor(214, 52); canvas->printf("%3upk/s %4ddBm", (unsigned)csiPps, csiRssi);
  canvas->setTextColor(C_GRID); canvas->setCursor(4, 230);
  canvas->print(WiFi.getMode() == WIFI_STA ? WiFi.localIP().toString() : String("PULSE-radar 192.168.4.1"));
  tft.drawRGBBitmap(0, 0, canvas->getBuffer(), 320, 240);
}

// ---------------- web ----------------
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
  let s=last.age>1000?'NO RADAR DATA - check the radar wires\n':'';if(last.scene)s+='>> '+last.scene+(last.ago>=0&&last.scene.indexOf('OUT')<0?'   (last out-of-view movement '+last.ago+' s ago)':'')+'\n\n';const CS=['no TX','calibrating','still','MOTION'];if(last.csi)s+='Wi-Fi CSI: '+CS[last.csi[3]]+'   motion '+last.csi[1].toFixed(2)+' / threshold '+last.csi[2].toFixed(2)+'   '+last.csi[0]+' packets/s\n';
  last.t.forEach((p,i)=>{s+='T'+(i+1)+': '+(p?(Math.hypot(p[0],p[1])/1000).toFixed(2)+' m   '+
   Math.round(Math.atan2(mirror?-p[0]:p[0],p[1])*180/Math.PI)+'°   '+(p[2]/100).toFixed(2)+' m/s   '+LBL[p[3]]:'-')+'\n';});
  document.getElementById('info').textContent=s;
 }catch(e){document.getElementById('info').textContent='connection lost - is your device still on PULSE-radar?';}
 setTimeout(poll,100);}
poll();draw();
</script></body></html>)rawliteral";

void handleData() {
  char buf[300];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", (unsigned long)(millis() - lastFrameMs));
  for (int t = 0; t < 3; t++) {
    if (tr[t].on) n += snprintf(buf + n, sizeof buf - n, "[%d,%d,%d,%d]", tr[t].x, tr[t].y, tr[t].v, tr[t].label);
    else n += snprintf(buf + n, sizeof buf - n, "null");
    if (t < 2) n += snprintf(buf + n, sizeof buf - n, ",");
  }
  snprintf(buf + n, sizeof buf - n, "],\"csi\":[%u,%.3f,%.3f,%u],\"scene\":\"%s\",\"ago\":%ld}", (unsigned)csiPps,
           csiMotion, csiThr, csiState, SCENE_TXT[scene], lastOutOfView ? (long)((millis() - lastOutOfView) / 1000) : -1L);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  radar.setRxBufferSize(4096);               // the screen update takes ~60 ms: keep radar bytes meanwhile
  radar.begin(256000, SERIAL_8N1, LD2450_RX_PIN, LD2450_TX_PIN);
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.begin(20000000);                       // 20 MHz: safe with jumper wires
  tft.setRotation(1);                        // landscape, 320 x 240
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2); tft.setCursor(20, 100); tft.print("PULSE radar starting");
  canvas = new GFXcanvas16(320, 240);
  if (!canvas->getBuffer()) { delete canvas; canvas = nullptr; Serial.println("!! not enough memory for the screen buffer: set PSRAM to OPI PSRAM"); }
  bool routerMode = false;
  if (strlen(WIFI_SSID) > 0) {                      // one-device mode: join the home router
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);                           // keep the radio awake for steady CSI
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.printf("# joining Wi-Fi \"%s\"", WIFI_SSID);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
    Serial.println();
    routerMode = (WiFi.status() == WL_CONNECTED);
    if (!routerMode) Serial.println("!! could not join the home Wi-Fi: check name/password (2.4 GHz). Using beacon mode.");
  }
  if (routerMode) {
    memcpy(TX_MAC, WiFi.BSSID(), 6);                // only use CSI from the router's own packets
    startCsi();
    startPing();
    Serial.printf("# one-device mode: router %s on channel %d, web page http://%s\n", WiFi.BSSIDstr().c_str(),
                  WiFi.channel(), WiFi.localIP().toString().c_str());
  } else {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS, CSI_CHANNEL);
    startCsi();
    Serial.printf("# beacon mode: run csi_tx.ino on the spare board. Web: join \"%s\" (password %s), open http://%s\n",
                  AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  }
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/t", handleData);
  server.begin();
  Serial.println("# R,ms,target,x_mm,y_mm,speed_cms,distance_mm,angle_deg,label");
  Serial.println("# C,ms,csi_packets_per_s,csi_motion,csi_threshold,csi_state,rssi_dbm");
}

void loop() {
  readRadar();
  server.handleClient();
  if (Serial.available() && Serial.read() == 'c') { csiState = CSI_NO_TX; Serial.println("# CSI: recalibrating"); }
  uint32_t now = millis();
  static uint32_t lastCsi = 0;
  if (now - lastCsi >= 100) { lastCsi = now; updateCsi(); }
  static uint32_t lastDraw = 0, lastLog = 0;
  if (now - fpsT >= 1000) { fps = fpsCount; fpsCount = 0; fpsT = now; }
  if (now - lastDraw >= 50) { lastDraw = now; drawDisplay(); }
  if (now - lastLog >= 100) {
    lastLog = now;
    for (int t = 0; t < 3; t++) if (tr[t].on)
      Serial.printf("R,%lu,%d,%d,%d,%d,%d,%d,%s\n", (unsigned long)now, t + 1, tr[t].x, tr[t].y, tr[t].v,
                    (int)hypotf(tr[t].x, tr[t].y), (int)roundf(atan2f(tr[t].x, tr[t].y) * RAD_TO_DEG),
                    LABEL_TXT[tr[t].label]);
    Serial.printf("C,%lu,%u,%.3f,%.3f,%s,%d\n", (unsigned long)now, (unsigned)csiPps, csiMotion, csiThr,
                  CSI_TXT[csiState], csiRssi);
  }
}

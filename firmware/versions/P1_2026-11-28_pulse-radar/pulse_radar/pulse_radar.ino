// PULSE radar v1: HLK-LD2450 targets on the 2.8" ILI9341 display AND in a web browser.
// - Display: same pins as PCB v0.2 (CS 10, DC 9, RST 14, MOSI 11, SCK 12; LED to 3V3).
// - Web: join Wi-Fi "PULSE-radar" (password pulse1234), open http://192.168.4.1
// - Serial (115200): one CSV line per target, 10 times a second, for logging measured data.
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
static const char *AP_SSID = "PULSE-radar", *AP_PASS = "pulse1234";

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
  canvas->setTextColor(stale ? ILI9341_RED : C_GRID);
  canvas->setCursor(250, 4); canvas->print(stale ? "NO RADAR" : "LD2450");
  canvas->setCursor(250, 15); canvas->printf("%2u fps", fps);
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
  let s=last.age>1000?'NO RADAR DATA - check the radar wires\n':'';
  last.t.forEach((p,i)=>{s+='T'+(i+1)+': '+(p?(Math.hypot(p[0],p[1])/1000).toFixed(2)+' m   '+
   Math.round(Math.atan2(mirror?-p[0]:p[0],p[1])*180/Math.PI)+'°   '+(p[2]/100).toFixed(2)+' m/s   '+LBL[p[3]]:'-')+'\n';});
  document.getElementById('info').textContent=s;
 }catch(e){document.getElementById('info').textContent='connection lost - is your device still on PULSE-radar?';}
 setTimeout(poll,100);}
poll();draw();
</script></body></html>)rawliteral";

void handleData() {
  char buf[240];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", (unsigned long)(millis() - lastFrameMs));
  for (int t = 0; t < 3; t++) {
    if (tr[t].on) n += snprintf(buf + n, sizeof buf - n, "[%d,%d,%d,%d]", tr[t].x, tr[t].y, tr[t].v, tr[t].label);
    else n += snprintf(buf + n, sizeof buf - n, "null");
    if (t < 2) n += snprintf(buf + n, sizeof buf - n, ",");
  }
  snprintf(buf + n, sizeof buf - n, "]}");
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
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/t", handleData);
  server.begin();
  Serial.printf("# PULSE radar v1. Web: join \"%s\" (password %s), open http://%s\n", AP_SSID, AP_PASS,
                WiFi.softAPIP().toString().c_str());
  Serial.println("ms,target,x_mm,y_mm,speed_cms,distance_mm,angle_deg,label");
}

void loop() {
  readRadar();
  server.handleClient();
  uint32_t now = millis();
  static uint32_t lastDraw = 0, lastLog = 0;
  if (now - fpsT >= 1000) { fps = fpsCount; fpsCount = 0; fpsT = now; }
  if (now - lastDraw >= 50) { lastDraw = now; drawDisplay(); }
  if (now - lastLog >= 100) {
    lastLog = now;
    for (int t = 0; t < 3; t++) if (tr[t].on)
      Serial.printf("%lu,%d,%d,%d,%d,%d,%d,%s\n", (unsigned long)now, t + 1, tr[t].x, tr[t].y, tr[t].v,
                    (int)hypotf(tr[t].x, tr[t].y), (int)roundf(atan2f(tr[t].x, tr[t].y) * RAD_TO_DEG),
                    LABEL_TXT[tr[t].label]);
  }
}

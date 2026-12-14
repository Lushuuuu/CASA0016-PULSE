// PULSE quick radar: HLK-LD2450 targets shown live on a radar screen in a web browser.
// The ESP32 makes its own Wi-Fi network (no router or internet needed):
//   network "PULSE-radar", password "pulse1234", then open http://192.168.4.1
// Pins as on PCB v0.2: radar TX -> GPIO16, radar RX <- GPIO15, 256000 baud.
// Board: ESP32S3 Dev Module. No extra libraries needed.
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

static const int LD2450_RX_PIN = 16;   // ESP32 receives (wire from radar TX)
static const int LD2450_TX_PIN = 15;   // ESP32 sends (wire to radar RX)
static const char *AP_SSID = "PULSE-radar";
static const char *AP_PASS = "pulse1234";

HardwareSerial radar(2);
WebServer server(80);

struct Target { int x, y, v; bool on; };
Target tg[3];
unsigned long lastFrameMs = 0, frames = 0, bytesIn = 0;
uint8_t frame[30];
int idx = 0;

int decode(uint16_t raw) {               // LD2450: top bit set = positive, other 15 bits = size
  int v = raw & 0x7FFF;
  return (raw & 0x8000) ? v : -v;
}

void parseFrame() {
  for (int t = 0; t < 3; t++) {
    const uint8_t *p = frame + 4 + t * 8;
    uint16_t rx = p[0] | (p[1] << 8), ry = p[2] | (p[3] << 8), rs = p[4] | (p[5] << 8), res = p[6] | (p[7] << 8);
    tg[t].on = !(rx == 0 && ry == 0 && rs == 0 && res == 0);
    tg[t].x = decode(rx); tg[t].y = decode(ry); tg[t].v = decode(rs);
  }
  frames++;
  lastFrameMs = millis();
}

void readRadar() {
  static const uint8_t header[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (radar.available()) {
    uint8_t b = radar.read();
    bytesIn++;
    if (idx < 4) {
      if (b == header[idx]) frame[idx++] = b;
      else if (b == 0xAA) { frame[0] = b; idx = 1; }
      else idx = 0;
      continue;
    }
    frame[idx++] = b;
    if (idx == 30) {
      if (frame[28] == 0x55 && frame[29] == 0xCC) parseFrame();
      idx = 0;
    }
  }
}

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
const W=720,H=420,cx=W/2,cy=H-20,R=H-40,cols=['#ff5a5a','#ffd24a','#5ab8ff'];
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
  g.globalAlpha=1;const [X,Y]=toXY(p[0],p[1]);g.fillStyle=cols[i];g.beginPath();g.arc(X,Y,8,0,7);g.fill();g.font='14px monospace';g.fillText('T'+(i+1),X+11,Y-9);});
 g.globalAlpha=1;requestAnimationFrame(draw);}
async function poll(){
 try{const r=await fetch('/t',{cache:'no-store'});last=await r.json();
  last.t.forEach((p,i)=>{if(p){trails[i].push(p);if(trails[i].length>25)trails[i].shift();}else trails[i]=[];});
  let s=last.age>1000?'NO RADAR DATA - check the radar wires\n':'';
  last.t.forEach((p,i)=>{s+='T'+(i+1)+': '+(p?(Math.hypot(p[0],p[1])/1000).toFixed(2)+' m   '+
   Math.round(Math.atan2(mirror?-p[0]:p[0],p[1])*180/Math.PI)+'°   '+(p[2]/100).toFixed(2)+' m/s':'-')+'\n';});
  document.getElementById('info').textContent=s;
 }catch(e){document.getElementById('info').textContent='connection lost - is your device still on PULSE-radar?';}
 setTimeout(poll,100);}
poll();draw();
</script></body></html>)rawliteral";

void handleData() {
  char buf[200];
  int n = snprintf(buf, sizeof buf, "{\"age\":%lu,\"t\":[", millis() - lastFrameMs);
  for (int t = 0; t < 3; t++) {
    if (tg[t].on) n += snprintf(buf + n, sizeof buf - n, "[%d,%d,%d]", tg[t].x, tg[t].y, tg[t].v);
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
  radar.begin(256000, SERIAL_8N1, LD2450_RX_PIN, LD2450_TX_PIN);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/t", handleData);
  server.begin();
  Serial.printf("PULSE radar ready. Join Wi-Fi \"%s\" (password %s), open http://%s\n",
                AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
}

void loop() {
  readRadar();
  server.handleClient();
  static unsigned long lastStat = 0;
  if (millis() - lastStat > 5000) {
    lastStat = millis();
    Serial.printf("-- %lu bytes, %lu frames, page: http://%s\n", bytesIn, frames, WiFi.softAPIP().toString().c_str());
  }
}

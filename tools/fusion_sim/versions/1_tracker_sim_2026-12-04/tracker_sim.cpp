
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <random>
static uint32_t T=0; uint32_t millis(){return T;}
struct Meas { int x, y, v; };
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

// ================================================================== LD2450: tracker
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


int main(){
  std::mt19937 rng(1); std::normal_distribution<float> N(0,60);
  int shownFrames=0, flicker=0, ghostsShown=0, idChanges=0; int lastIdA=-1, lastIdB=-1; bool prevShown=false;
  for(int f=0; f<300; f++){   // 30 s at 10 Hz
    T=f*100;
    Meas m[3]; int n=0;
    // person A walks left->right at y=2500, then stands still from frame 150
    float ax = f<150 ? -1500 + f*20 : 1500;  int av = f<150 ? 50 : 0;
    // person B walks towards the radar from y=4500 starting frame 50, crossing A's path region
    float bx = 200, by = 4500 - (f-50)*15; bool bOn = f>=50 && f<200;
    bool dropA = (f%17==0);           // occasional dropout
    if(!dropA) m[n++]={(int)(ax+N(rng)),(int)(2500+N(rng)),av};
    if(bOn) m[n++]={(int)(bx+N(rng)),(int)(by+N(rng)),-40};
    if(f%37==5) m[n++]={-2000,1000,0};  // one-frame ghost
    onFrame50(m,n); tracksHousekeeping();
    int shown=0, idA=-1, idB=-1;
    for(int t=0;t<MAX_TRK;t++) if(trk[t].used&&trk[t].confirmed){ shown++;
      if(fabsf(trk[t].y-2500)<500 && fabsf(trk[t].x-ax)<500) idA=trk[t].id;
      else if(bOn && fabsf(trk[t].x-bx)<500 && fabsf(trk[t].y-by)<500) idB=trk[t].id;
      else if(fabsf(trk[t].x+2000)<300 && fabsf(trk[t].y-1000)<300) ghostsShown++; }
    if(idA>=0 && lastIdA>=0 && idA!=lastIdA) idChanges++;
    if(idB>=0 && lastIdB>=0 && idB!=lastIdB) idChanges++;
    if(f>5 && lastIdA>=0 && idA<0) flicker++;
    if(idA>=0) lastIdA=idA; if(idB>=0) lastIdB=idB;
    if(f==140||f==170||f==250){ for(int t=0;t<MAX_TRK;t++) if(trk[t].used) printf("f=%d #%d %s conf=%d x=%.0f y=%.0f v=%d\n",f,trk[t].id,LABEL_TXT[trk[t].label],trk[t].confirmed,trk[t].x,trk[t].y,trk[t].v); }
  }
  printf("A lost-while-present frames: %d\nID changes: %d\nghost frames shown: %d\ntracks made: %u\n",flicker,idChanges,ghostsShown,(unsigned)tracksMade);
}

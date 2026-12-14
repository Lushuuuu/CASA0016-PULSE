// =====================================================================================
// PULSE radar fusion: LD2450 (where) + LD2412 (is anyone still there?)
// =====================================================================================
// Plain C++ with no Arduino calls, so exactly the same code runs on the ESP32 and in the computer
// simulation (tools/fusion_sim). Times are in milliseconds and are passed in.
//
// Why fuse:
//  * The LD2450 gives X/Y for up to 3 people but loses people who stand still: their reports
//    become patchy and then stop.
//  * The LD2412 gives distance only, but it measures energy in 14 distance "gates" and sees the tiny
//    movements of a still person (breathing, posture) well.
//  * Two 24 GHz radars side by side disturb each other: the LD2412 sees extra energy while the LD2450
//    runs. So the LD2412 is not trusted on fixed thresholds: it learns what each gate looks like
//    with nobody there, with the LD2450 running, and only counts energy above that.
//
// How they are combined:
//  1. LD2450 reports go into a tracker (nearest-neighbour association, smoothing, 3 reports to
//     confirm, short coasting). A report next to a person who already has a track is treated as the
//     radar splitting one person in two and is ignored.
//  2. For every track, the LD2412 gates at the track's distance (+-1 gate) are checked for energy
//     above the learned background = "support".
//  3. When the LD2450 stops reporting a track that was slow and not at the edge of the view, the
//     track is HELD at its last position for as long as the LD2412 still supports it. This is the
//     fix for people disappearing when they stand still in front of the device.
//  4. A track that has not moved for 20 s and has had no LD2412 support for 20 s is marked
//     "static?" (furniture, a reflection) and is not counted.
//  5. LD2412 energy at a distance where there is no track = someone the LD2450 cannot place
//     ("someone at 1.8 m, no position"), after it has lasted 1 s.
//  6. Gates near a track are never learned into the background, so a person is not "learned away".
//  7. When energy rises in most gates at once, the device itself is moving (hand-held): nothing new
//     is reported until it settles.
//  8. SHOWING (what the screen draws) is stricter than tracking, so ghosts do not reach the screen:
//     a track is only shown after the LD2450 has followed it for 1 s AND the LD2412 has energy at the
//     same distance (both radars agree), it is inside the chosen range and not at the very edge of
//     the view, it is not directly behind someone already shown (a body blocks the radar, so a point
//     there is a reflection), and it is not "static?" or too fast. Once shown it stays until the
//     track ends, so real people do not flicker.
// =====================================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

namespace fusion {

// ------------------------------------------------------------------ settings
static const int MAX_RANGE_MM = 6500, MIN_Y_MM = 150;
static const float MAX_ANGLE_DEG = 62;          // the LD2450 sees about +-60 degrees
static const int GATE_MM = 800;                 // a report this close to a track belongs to it
static const int HELD_GATE_MM = 1200;           // ...a held track may be picked up again from further away
static const int SPLIT_MM = 550;                // unclaimed report this close to a track = the same person
static const int MERGE_MM = 300;                // two tracks closer than this for MERGE_MS become one
static const uint32_t MERGE_MS = 1500;
static const int CONFIRM_HITS = 3;              // reports before a track is shown
static const uint32_t COAST_MS = 800;           // keep a track through dropouts this long
static const uint32_t UNCONFIRMED_DROP_MS = 400;
static const float SMOOTH_MOVING = 0.5f, SMOOTH_STILL = 0.15f;    // position smoothing (alpha)
static const float VEL_GAIN = 0.15f;            // how fast the velocity estimate follows (beta)
static const float MAX_VEL = 2500;              // mm/s, fastest walking we expect
static const float AGE_BONUS_MM = 12;           // per report seen (max 20): established tracks win close calls
static const int MOVE_CMS = 8;                  // LD2450 speed above this = moving
static const int ANCHOR_MM = 250;               // moved further than this from its resting point = moving
static const uint32_t STILL_AFTER_MS = 1500;
static const int FAST_CMS = 300;                // faster than a person
static const int HOLD_MIN_HITS = 8;             // a track must have been seen this often to be held
static const float HOLD_MAX_CMS = 25;           // ...and been slow
static const float HOLD_EDGE_DEG = 50;          // ...and not about to leave the side of the view
static const uint32_t HOLD_RELEASE_MS = 2500;   // held track dropped after this long without support
static const uint32_t STATIC_AFTER_MS = 20000;  // still + unsupported this long -> "static?"
static const float STATIC_JITTER_MM = 35;       // ...or still, reported steadily, and this steady = a reflection

// LD2412 gates
static const int GATES = 14;
static const float E_SMOOTH = 0.3f;             // energy smoothing per report (single spikes do not count)
static const int SUPPORT_RUN = 2;               // reports in a row with energy before it counts as support
static const float MARGIN_MOV = 12, MARGIN_STILL = 10, DEV_K = 3;
static const float ADAPT_FAST = 1.0f / 80;      // background follows quiet gates (about 8 s)
static const float ADAPT_SLOW = 1.0f / 1800;    // ...and busy gates with nobody tracked (about 3 min)
static const uint32_t LEARN_MS = 10000;         // "learn the room"
static const uint32_t BOOT_LEARN_MS = 6000;     // automatic short learn at start
static const uint32_t COVER_MS = 3000;          // a gate stays "taken" this long after a track was there
static const int UX_FRAMES = 10;                // LD2412-only detection must last this many reports (~1 s)
static const float UX_EXTRA = 5;                // ...and be this much above the threshold
static const uint32_t UX_HOLD_MS = 1500;
static const int SHAKE_GATES = 6;               // this many gates moving at once = the device is moving
static const uint32_t SHAKE_HOLD_MS = 1500;

// showing (what the screen draws)
static const int SHOW_HITS = 10;                // LD2450 reports before someone is shown...
static const uint32_t SHOW_AFTER_MS = 1000;     // ...over at least this long
static const uint32_t SHOW_SUPPORT_MS = 1500;   // the LD2412 must agree (energy at that distance) this recently...
static const float SHOW_SUPPORT_RATE = 0.5f;    // ...and in at least half of its recent reports
static const float SHOW_SEEN_RATE = 0.7f;       // the LD2450 must report it steadily (ghosts flicker)
static const uint32_t SHARED_AFTER_MS = 3000;   // someone shown at the same distance explains the LD2412 energy:
static const float SHARED_SEEN_RATE = 0.8f;     // ...then wait longer and be steadier
static const int SHOW_MIN_MM = 300;
static const float SHOW_MAX_DEG = 55, KEEP_MAX_DEG = 61;   // the LD2450 invents most ghosts at the edges
static const int KEEP_EXTRA_MM = 400;           // once shown, kept a little beyond the range setting
static const float BEHIND_DEG = 12;             // a new point within this angle behind a shown person...
static const int BEHIND_MM = 500;               // ...and this much further away = a reflection off them
static const uint32_t KEEP_LIFELESS_MS = 8000;  // a shown, still person with no LD2412 energy this long is removed

enum Label : uint8_t { L_NONE, L_PERSON, L_STILL, L_HELD, L_STATIC, L_FAST };
static const char *const LABEL_TXT[] = {"", "person", "still", "still*", "static?", "object?"};

struct Meas { int x, y, v; };                   // mm, mm, cm/s (positive = moving away)

static const int MAX_TRK = 4, TRAIL = 16;
struct Track {
  bool used = false, confirmed = false, held = false, shown = false;
  uint8_t id = 0, label = L_NONE;
  float x = 0, y = 0; int v = 0; float vAbs = 0;   // v: radar speed (cm/s); vAbs: its recent average
  float vx = 0, vy = 0;                         // estimated velocity, mm/s (for predicting the next position)
  int supportRun = 0; float supRate = 0;         // supRate: share of recent LD2412 reports with energy here
  float rate = 0, jitter2 = 0; float seenRate = 0;   // seenRate: fast share of recent LD2450 frames that report it                  // share of LD2450 frames that report it; spread of its reports (mm^2)
  int hits = 0;
  uint32_t born = 0, seen = 0, restSince = 0, lastSupport = 0, heldSince = 0;
  float ax = 0, ay = 0;                         // resting point
  float support = -99;                          // LD2412 energy above threshold at this distance (last report)
  int16_t hx[TRAIL], hy[TRAIL]; uint8_t hn = 0;
  float rangeMm() const { return sqrtf(x * x + y * y); }
  float px(uint32_t now) const { return held ? x : x + vx * fminf(0.5f, (now - seen) / 1000.0f); }   // predicted
  float py(uint32_t now) const { return held ? y : y + vy * fminf(0.5f, (now - seen) / 1000.0f); }
  float angleDeg() const { return atan2f(fabsf(x), y) * 57.29578f; }
};

// One LD2412 report
struct Report12 {
  uint8_t state = 0;                            // bit0 moving, bit1 still (the module's own decision)
  int movCm = 0, stillCm = 0; uint8_t movE = 0, stillE = 0;
  bool eng = false;                             // per-gate energies present (engineering mode)
  uint8_t mov[GATES] = {}, still[GATES] = {};
};

// What the LD2412 sees that no track explains
struct Unexplained { bool active = false, moving = false; int rangeMm = 0; float excess = 0; };

class Fusion {
 public:
  Track trk[MAX_TRK];
  int resMm = 750;                               // LD2412 gate size (set after reading the module)
  bool alive12 = false, eng12 = false;           // LD2412 reporting / with gate energies
  // per-gate state
  float eMov[GATES] = {}, eStill[GATES] = {};    // smoothed energies
  float bgMov[GATES], bgStill[GATES], devMov[GATES], devStill[GATES];
  float defMov[GATES], defStill[GATES];          // thresholds used before anything is learned
  bool learnedGate[GATES] = {};
  uint32_t coveredUntil[GATES] = {};
  int uxRun[GATES] = {};
  // learning
  bool learning = false, cautious = false; uint32_t learnStart = 0, learnLen = 0; bool bootLearnDone = false;
  bool tainted[GATES] = {};
  float lSum[2][GATES], lSum2[2][GATES], lMax[2][GATES]; int lN[GATES];
  // outputs
  Unexplained ux; uint32_t uxSeen = 0;
  bool shaking = false; uint32_t shakeSeen = 0;
  uint32_t tracksMade = 0, holds = 0, regains = 0, splitsIgnored = 0, merges = 0;
  uint8_t nextId = 1;
  Report12 last12;
  uint32_t nearSince[MAX_TRK][MAX_TRK] = {};
  int fallbackRun = 0;

  Fusion() { resetBackground(); }

  // ---------------------------------------------------------------- helpers
  void resetBackground() {
    for (int g = 0; g < GATES; g++) {
      float d = (g + 0.5f) * resMm;              // until learned: factory-like levels, stricter up close
      float tm = d < 1000 ? 45 : d < 2000 ? 35 : d < 3000 ? 25 : 18;
      float ts = d < 1000 ? 40 : d < 2000 ? 30 : d < 3000 ? 25 : 20;
      defMov[g] = tm; defStill[g] = ts;
      bgMov[g] = tm - MARGIN_MOV; bgStill[g] = ts - MARGIN_STILL; devMov[g] = devStill[g] = 0;
      learnedGate[g] = false; uxRun[g] = 0;
    }
  }
  float thrMov(int g) const { return bgMov[g] + fmaxf(MARGIN_MOV, DEV_K * devMov[g]); }
  float thrStill(int g) const { return bgStill[g] + fmaxf(MARGIN_STILL, DEV_K * devStill[g]); }
  float exMov(int g) const { return eMov[g] - thrMov(g); }
  float exStill(int g) const { return eStill[g] - thrStill(g); }
  int gateOf(float mm) const { int g = (int)(mm / resMm); return g < 0 ? 0 : (g >= GATES ? GATES - 1 : g); }
  int gateCentreMm(int g) const { return (int)((g + 0.5f) * resMm); }

  // LD2412 energy above the background near distance mm (+-1 gate). Gate 0 is the module itself.
  float supportAt(float mm) const {
    if (!alive12) return -99;
    if (eng12) {
      int g0 = gateOf(mm); float best = -99;
      for (int g = g0 - 1; g <= g0 + 1; g++) {
        if (g < 1 || g >= GATES) continue;
        best = fmaxf(best, fmaxf(exMov(g), exStill(g)));
      }
      return best;
    }
    // no gate energies: use the module's own decision and its two distances
    float tol = 1.5f * resMm, best = -99;
    if ((last12.state & 1) && fabsf(last12.movCm * 10.0f - mm) < tol) best = 1;
    if ((last12.state & 2) && fabsf(last12.stillCm * 10.0f - mm) < tol) best = 1;
    return best;
  }

  bool countsAsPerson(const Track &t) const {
    return t.used && t.confirmed && (t.label == L_PERSON || t.label == L_STILL || t.label == L_HELD);
  }
  int people() const { int n = 0; for (const Track &t : trk) if (countsAsPerson(t)) n++; return n; }
  int shownCount() const { int n = 0; for (const Track &t : trk) if (t.used && t.shown) n++; return n; }
  int showMaxMm = 5000;                          // the range setting (FAR / NEAR)
  bool autoLearn = true;                         // false = the firmware runs a guided room scan at start instead
  bool expect12 = true;                          // false = the LD2412 is missing: show on LD2450 rules alone
  uint32_t learnDoneAt = 0;                      // LD2412 agreement only counts after the room was learned

  // Why a track is not on the screen (nullptr = it is shown). Used by updateShown() and the Serial debug line.
  const char *hideWhy(const Track &t, uint32_t now) const {
    if (!t.used) return "gone";
    if (!t.confirmed) return "new";
    if (t.label == L_STATIC) return "static (no sign of life)";
    if (t.label == L_FAST) return "too fast for a person";
    if (t.label == L_NONE) return "no label yet";
    float r = t.rangeMm(), a = t.angleDeg();
    if (r < SHOW_MIN_MM) return "too close";
    bool use12 = expect12 && alive12;
    if (t.shown) {                               // already accepted: only the outer limits apply (no flicker)
      if (r > showMaxMm + KEEP_EXTRA_MM) return "outside the range setting";
      if (a > KEEP_MAX_DEG) return "left the view";
      if (use12 && t.label != L_PERSON && now - (t.lastSupport > t.restSince ? t.lastSupport : t.restSince) > KEEP_LIFELESS_MS)
        return "still, and no sign of life for 8 s";
      return nullptr;
    }
    if (expect12 && !alive12) return "waiting for the LD2412";
    if (expect12 && eng12 && !bootLearnDone) return "getting ready (learning the room)";
    if (r > showMaxMm) return "outside the range setting";
    if (a > SHOW_MAX_DEG) return "at the edge of the view";
    if (learning) return "room scan running";
    if (shaking) return "device moving";
    if (t.held) return "kept by LD2412 but never confirmed";
    if (t.hits < SHOW_HITS || now - t.born < SHOW_AFTER_MS) return "waiting to confirm";
    if (t.seenRate < SHOW_SEEN_RATE) return "reported unsteadily (ghost?)";
    if (use12 && !(t.lastSupport > learnDoneAt && now - t.lastSupport < SHOW_SUPPORT_MS && (!eng12 || t.supRate >= SHOW_SUPPORT_RATE)))
      return "LD2412 does not agree";
    for (const Track &o : trk) {
      if (&o == &t || !o.used || !o.shown) continue;
      float da = fabsf(atan2f(t.x, t.y) - atan2f(o.x, o.y)) * 57.29578f;
      if (da < BEHIND_DEG && r > o.rangeMm() + BEHIND_MM) return "behind someone (reflection)";
      if (use12 && fabsf(r - o.rangeMm()) < 1.5f * resMm && (now - t.born < SHARED_AFTER_MS || t.seenRate < SHARED_SEEN_RATE))
        return "same distance as someone shown: waiting";
    }
    return nullptr;
  }
  void updateShown(uint32_t now) {
    for (int pass = 0; pass < 2; pass++)         // shown people first, so "behind someone" sees them
      for (Track &t : trk) if (t.shown == (pass == 0)) t.shown = t.used && hideWhy(t, now) == nullptr;
  }

  void resetTracks() { for (Track &t : trk) t.used = false; }

  // full learn (button, everyone out of view) or cautious (at start: someone may be standing there,
  // so a gate that is louder than the factory level is left alone)
  // A full learn trusts the person that nobody is in view, so it learns every gate, even where the
  // LD2450 shows a track (that track is then a reflection).
  void startLearn(uint32_t now, uint32_t len = LEARN_MS, bool isCautious = false) {
    learning = true; cautious = isCautious; learnStart = now; learnLen = len;
    for (int g = 0; g < GATES; g++) { lN[g] = 0; tainted[g] = false; for (int k = 0; k < 2; k++) { lSum[k][g] = lSum2[k][g] = 0; lMax[k][g] = 0; } }
  }
  float learnProgress(uint32_t now) const { return learning ? fminf(1.0f, (float)(now - learnStart) / learnLen) : 1.0f; }

  // ---------------------------------------------------------------- LD2450
  void on2450(const Meas *m, int n, uint32_t now) {
    bool mUsed[3] = {false, false, false}, tUsed[MAX_TRK] = {};
    // greedy nearest-neighbour association (closest pair first)
    for (;;) {
      int bt = -1, bm = -1; float bd = 1e9f;
      for (int t = 0; t < MAX_TRK; t++) {
        if (!trk[t].used || tUsed[t]) continue;
        float gate = trk[t].held ? HELD_GATE_MM : GATE_MM;
        float tx = trk[t].px(now), ty = trk[t].py(now);
        float bonus = AGE_BONUS_MM * (trk[t].hits < 20 ? trk[t].hits : 20);
        for (int k = 0; k < n; k++) {
          if (mUsed[k]) continue;
          float d = hypotf(m[k].x - tx, m[k].y - ty);
          if (d >= gate) continue;
          float cost = d - bonus;                // established tracks win close calls
          if (cost < bd) { bd = cost; bt = t; bm = k; }
        }
      }
      if (bt < 0) break;
      tUsed[bt] = mUsed[bm] = true;
      update(trk[bt], m[bm], now);
    }
    for (int t = 0; t < MAX_TRK; t++) if (trk[t].used && trk[t].confirmed) trk[t].rate = 0.95f * trk[t].rate + (tUsed[t] ? 0.05f : 0);
    for (int t = 0; t < MAX_TRK; t++) if (trk[t].used) trk[t].seenRate = 0.8f * trk[t].seenRate + (tUsed[t] ? 0.2f : 0);
    // unclaimed reports: a split of someone already tracked, or a new track
    for (int k = 0; k < n; k++) {
      if (mUsed[k]) continue;
      bool dup = false;
      for (int t = 0; t < MAX_TRK; t++)
        if (trk[t].used && (tUsed[t] || trk[t].confirmed) &&
            (hypotf(m[k].x - trk[t].x, m[k].y - trk[t].y) < SPLIT_MM || hypotf(m[k].x - trk[t].px(now), m[k].y - trk[t].py(now)) < SPLIT_MM)) dup = true;
      if (dup) { splitsIgnored++; continue; }
      int slot = -1;
      for (int t = 0; t < MAX_TRK; t++) if (!trk[t].used) { slot = t; break; }
      if (slot < 0) {                            // full: replace the stalest unconfirmed track
        uint32_t oldest = 0;
        for (int t = 0; t < MAX_TRK; t++) if (!trk[t].confirmed && now - trk[t].seen >= oldest) { oldest = now - trk[t].seen; slot = t; }
        if (slot < 0) continue;
      }
      Track &t = trk[slot];
      t = Track();
      t.used = true; t.id = nextId++; if (nextId == 0) nextId = 1;
      t.x = t.ax = (float)m[k].x; t.y = t.ay = (float)m[k].y; t.v = m[k].v; t.vAbs = (float)abs(m[k].v);
      t.hits = 1; t.born = t.seen = t.restSince = now; t.seenRate = 0.2f;
      t.hx[0] = (int16_t)m[k].x; t.hy[0] = (int16_t)m[k].y; t.hn = 1;
      tracksMade++;
    }
  }

  void update(Track &t, const Meas &r, uint32_t now) {
    float dt = (now - t.seen) / 1000.0f; if (dt < 0.05f) dt = 0.05f; if (dt > 0.5f) dt = 0.5f;
    float pxv = t.px(now), pyv = t.py(now);
    if (t.held) { t.held = false; regains++; t.vx = t.vy = 0; pxv = t.x; pyv = t.y; }
    float ex = r.x - pxv, ey = r.y - pyv, jump = hypotf(ex, ey);
    bool movingNow = abs(r.v) >= MOVE_CMS || jump > 300;
    float a = movingNow ? SMOOTH_MOVING : SMOOTH_STILL;
    t.x = pxv + a * ex; t.y = pyv + a * ey;
    if (!movingNow) t.jitter2 = 0.95f * t.jitter2 + 0.05f * (ex * ex + ey * ey); else t.jitter2 = 1e5f;
    if (movingNow) { t.vx += VEL_GAIN * ex / dt; t.vy += VEL_GAIN * ey / dt; }
    else { t.vx *= 0.7f; t.vy *= 0.7f; }          // a still person has no velocity to predict with
    float sp = hypotf(t.vx, t.vy); if (sp > MAX_VEL) { t.vx *= MAX_VEL / sp; t.vy *= MAX_VEL / sp; }
    t.v = (t.v + r.v) / 2;
    t.vAbs = 0.8f * t.vAbs + 0.2f * abs(r.v);
    t.hits++; t.seen = now;
    if (t.hits >= CONFIRM_HITS) t.confirmed = true;
    memmove(t.hx + 1, t.hx, sizeof(int16_t) * (TRAIL - 1)); t.hx[0] = (int16_t)t.x;
    memmove(t.hy + 1, t.hy, sizeof(int16_t) * (TRAIL - 1)); t.hy[0] = (int16_t)t.y;
    if (t.hn < TRAIL) t.hn++;
    label(t, now);
  }

  void label(Track &t, uint32_t now) {
    if (t.held) { t.label = L_HELD; return; }
    if (abs(t.v) > FAST_CMS) { t.label = L_FAST; return; }
    if (hypotf(t.x - t.ax, t.y - t.ay) > ANCHOR_MM) { t.ax = t.x; t.ay = t.y; t.restSince = now; }
    bool moving = abs(t.v) >= MOVE_CMS || now - t.restSince < STILL_AFTER_MS;
    if (moving) { t.label = L_PERSON; return; }
    uint32_t calm = now - (t.lastSupport > t.restSince ? t.lastSupport : t.restSince);
    // "static?" = the LD2412 looked (with gate energies) and found nothing there for 20 s, or the LD2450
    // has reported it steadily without the tiny wobble a standing person has, for 20 s
    bool noLife = alive12 && eng12 && calm > STATIC_AFTER_MS;
    bool tooSteady = now - t.restSince > STATIC_AFTER_MS && t.rate > 0.5f && t.jitter2 < STATIC_JITTER_MM * STATIC_JITTER_MM;
    t.label = (noLife || tooSteady) ? L_STATIC : L_STILL;
  }

  // ---------------------------------------------------------------- LD2412
  void on2412(const Report12 &r, uint32_t now) {
    last12 = r; alive12 = true; eng12 = r.eng;
    if (r.eng) {
      for (int g = 0; g < GATES; g++) {
        eMov[g] += E_SMOOTH * (r.mov[g] - eMov[g]);
        eStill[g] += E_SMOOTH * (r.still[g] - eStill[g]);
      }
    }
    // gates near a track are "taken": not learned, not reported as unexplained
    for (const Track &t : trk) {
      if (!t.used || !t.confirmed) continue;
      int g0 = gateOf(t.rangeMm());
      for (int g = g0 - 1; g <= g0 + 1; g++) if (g >= 0 && g < GATES) coveredUntil[g] = now + COVER_MS;
    }
    // device moving? (energy jumps in most gates at once)
    if (r.eng) {
      int busy = 0;
      for (int g = 1; g < GATES; g++) if (exMov(g) > 0) busy++;
      if (busy >= SHAKE_GATES) shakeSeen = now;
    }
    shaking = shakeSeen && now - shakeSeen < SHAKE_HOLD_MS;
    // support for each track
    for (Track &t : trk) {
      if (!t.used) continue;
      t.support = supportAt(t.rangeMm());
      t.supportRun = t.support > 0 ? t.supportRun + 1 : 0;
      t.supRate = 0.85f * t.supRate + (t.support > 0 ? 0.15f : 0);
      if (t.supportRun >= SUPPORT_RUN || (!eng12 && t.support > 0)) t.lastSupport = now;
    }
    if (r.eng) { learn(now); adapt(now); }
    else if (learning) { learning = false; bootLearnDone = true; learnDoneAt = now; }   // nothing to learn without gate energies
    findUnexplained(now);
  }

  void learn(uint32_t now) {
    if (autoLearn && !bootLearnDone && !learning) startLearn(now, BOOT_LEARN_MS, true);
    if (!learning) return;
    for (int g = 0; g < GATES; g++) {
      if (cautious && (int32_t)(coveredUntil[g] - now) > 0) continue;   // someone is there: do not learn them
      float v[2] = {(float)last12.mov[g], (float)last12.still[g]};
      if (cautious && (v[0] > defMov[g] || v[1] > defStill[g])) tainted[g] = true;
      for (int k = 0; k < 2; k++) { lSum[k][g] += v[k]; lSum2[k][g] += v[k] * v[k]; if (v[k] > lMax[k][g]) lMax[k][g] = v[k]; }
      lN[g]++;
    }
    if (now - learnStart < learnLen) return;
    for (int g = 0; g < GATES; g++) {
      if (lN[g] < 20 || tainted[g]) continue;     // not enough free reports, or maybe a person: keep the old values
      float *bg[2] = {&bgMov[g], &bgStill[g]}, *dv[2] = {&devMov[g], &devStill[g]};
      for (int k = 0; k < 2; k++) {
        float mean = lSum[k][g] / lN[g], sd = sqrtf(fmaxf(0, lSum2[k][g] / lN[g] - mean * mean));
        *bg[k] = mean;
        *dv[k] = fmaxf(sd, (lMax[k][g] - mean) / DEV_K);   // threshold always above the loudest quiet moment
      }
      learnedGate[g] = true; uxRun[g] = 0;
      eMov[g] = fminf(eMov[g], bgMov[g]); eStill[g] = fminf(eStill[g], bgStill[g]);
    }
    learning = false; bootLearnDone = true; learnDoneAt = now;
    for (Track &t : trk) t.supportRun = 0;
  }

  void adapt(uint32_t now) {
    if (learning || shaking) return;
    for (int g = 1; g < GATES; g++) {
      if ((int32_t)(coveredUntil[g] - now) > 0) continue;
      float v[2] = {(float)last12.mov[g], (float)last12.still[g]};
      float *bg[2] = {&bgMov[g], &bgStill[g]}, *dv[2] = {&devMov[g], &devStill[g]};
      float thr[2] = {thrMov(g), thrStill(g)};
      for (int k = 0; k < 2; k++) {
        if (v[k] <= thr[k]) {                     // quiet: follow the room
          *bg[k] += ADAPT_FAST * (v[k] - *bg[k]);
          *dv[k] += ADAPT_FAST * (fabsf(v[k] - *bg[k]) - *dv[k]);
        } else {                                  // busy and nobody tracked here: absorb very slowly
          *bg[k] += ADAPT_SLOW * (v[k] - *bg[k]);
        }
      }
    }
  }

  void findUnexplained(uint32_t now) {
    int best = -1; float bestEx = 0; bool bestMov = false;
    if (eng12) {
      for (int g = 1; g < GATES; g++) {
        bool free = (int32_t)(coveredUntil[g] - now) <= 0;
        float em = exMov(g), es = exStill(g), ex = fmaxf(em, es);
        if (free && !shaking && !learning && ex > UX_EXTRA) { if (uxRun[g] < 50) uxRun[g]++; }
        else if (uxRun[g] > 0) uxRun[g] -= 2;
        if (uxRun[g] < 0) uxRun[g] = 0;
        if (uxRun[g] >= UX_FRAMES && ex > bestEx) { best = g; bestEx = ex; bestMov = em >= es; }
      }
      if (best >= 0) { ux.active = true; ux.rangeMm = gateCentreMm(best); ux.moving = bestMov; ux.excess = bestEx; uxSeen = now; }
    } else {
      // fallback: the module's own decision at a distance no track explains
      int &run = fallbackRun;
      int mm = (last12.state & 1) ? last12.movCm * 10 : (last12.state & 2) ? last12.stillCm * 10 : 0;
      int g = gateOf((float)mm);
      bool free = mm > 0 && (int32_t)(coveredUntil[g] - now) <= 0;
      run = free ? run + 1 : 0;
      if (run >= UX_FRAMES) { ux.active = true; ux.rangeMm = mm; ux.moving = last12.state & 1; ux.excess = 1; uxSeen = now; }
    }
    if (ux.active && now - uxSeen > UX_HOLD_MS) ux.active = false;
  }

  // ---------------------------------------------------------------- every 50 ms
  void tick(uint32_t now, bool alive50, bool alive12now) {
    if (!alive12now) { alive12 = false; eng12 = false; ux.active = false; shaking = false; }
    for (Track &t : trk) {
      if (!t.used) continue;
      uint32_t age = now - t.seen;
      if (!t.confirmed) { if (age > UNCONFIRMED_DROP_MS) t.used = false; continue; }
      if (t.held) {
        if (!alive12 || now - t.lastSupport > HOLD_RELEASE_MS) t.used = false;
        else t.label = L_HELD;
        continue;
      }
      if (age > COAST_MS) {
        bool canHold = alive50 && alive12 && t.hits >= HOLD_MIN_HITS && t.vAbs < HOLD_MAX_CMS &&
                       t.angleDeg() < HOLD_EDGE_DEG && now - t.lastSupport < 1000;
        if (canHold) { t.held = true; t.heldSince = now; t.label = L_HELD; holds++; }
        else t.used = false;
        continue;
      }
      label(t, now);
    }
    // the LD2450 sometimes reports one person as two: two confirmed tracks that stay together merge
    for (int a = 0; a < MAX_TRK; a++) for (int b = a + 1; b < MAX_TRK; b++) {
      Track &A = trk[a], &B = trk[b];
      uint32_t &since = nearSince[a][b];
      if (!A.used || !B.used || !A.confirmed || !B.confirmed || hypotf(A.x - B.x, A.y - B.y) >= MERGE_MM) { since = 0; continue; }
      if (!since) since = now ? now : 1;
      if (now - since < MERGE_MS) continue;
      Track &young = (A.born > B.born) ? A : B, &old = (A.born > B.born) ? B : A;   // keep the older ID
      old.hits += young.hits;
      if (young.seen > old.seen) { old.seen = young.seen; old.held = false; }
      if (young.lastSupport > old.lastSupport) old.lastSupport = young.lastSupport;
      old.shown = old.shown || young.shown;
      young.used = false; since = 0; merges++;
    }
    updateShown(now);
  }
};

}  // namespace fusion

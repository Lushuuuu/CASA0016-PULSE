// Computer simulation of the PULSE radar fusion (firmware/versions/v5.0_2026-12-07_guided-scan/pulse_handheld/fusion.h, used by firmware v4.0 to v5.0).
// The radars are replaced by simple, pessimistic models of what they were seen to do:
//  * LD2450: reports moving people every frame (10 Hz) with ~60 mm noise; once someone stands still
//    the reports thin out after 2.5 s and stop after 8 s; sometimes one person is reported twice.
//  * LD2412: 14 gates of energy, noise floor raised by the LD2450 running next to it (with random
//    spikes); a still person adds still energy at their distance, a moving one adds moving energy.
// Build: g++ -O2 -std=c++17 -I../../firmware/versions/v5.0_2026-12-07_guided-scan/pulse_handheld fusion_sim.cpp -o fusion_sim && ./fusion_sim
// These are models, not measurements: they check the logic, not the real-world accuracy.
#include <cstdio>
#include <random>
#include <vector>
#include <cmath>
#include "fusion.h"
using namespace fusion;

std::mt19937 rng(7);
bool blind50 = false;
bool noEng = false;
bool no12 = false;
bool clutter = false;                             // scenario G: the kinds of misreads seen on real LD2450s                                // LD2450 alone (how v3 behaved)                               // scenario H: LD2412 without gate energies                             // scenario D: the LD2450 never reports the person
float gauss(float sd) { return std::normal_distribution<float>(0, sd)(rng); }
bool chance(float p) { return std::uniform_real_distribution<float>(0, 1)(rng) < p; }

struct Person { float x, y, vx, vy; uint32_t stillSince; bool present; };

struct Result { int secondsPresent = 0, secondsCounted = 0, secondsNoticed = 0, secondsWrongCount = 0, falseSeconds = 0, uxFalse = 0, ids = 0, oldFalse = 0, shownSeconds = 0, shownExtra = 0; };

// run one scenario; people(t) fills the people list; returns stats
template <class F>
Result run(const char *name, uint32_t durMs, F scenario, bool ghost, bool shakeAt20 = false, bool verbose = false, uint32_t learnAt = 0) {
  Fusion f; f.resMm = 500; f.resetBackground(); f.expect12 = !no12; f.autoLearn = false;   // like the firmware: guided full scan at start (1-7 s, nobody in view)
  std::vector<Person> P;
  Result R; std::vector<int> seenIds;
  int lastCount = -1, changes = 0;
  for (uint32_t t = 0; t <= durMs; t += 50) {
    scenario(t, P);
    for (Person &p : P) {                         // stillness bookkeeping
      bool moving = fabsf(p.vx) + fabsf(p.vy) > 0.05f;
      if (moving || !p.present) p.stillSince = t;
    }
    if (t % 100 == 0) {                           // LD2450 frame
      Meas m[3]; int n = 0;
      for (Person &p : P) {
        if (!p.present || n >= 3) continue;
        uint32_t st = t - p.stillSince;
        float pr = blind50 ? 0.0f : st < 2500 ? 1.0f : st < 8000 ? 0.15f : 0.0f;
        if (!chance(pr)) continue;
        float j = st < 2500 ? 60 : 200;
        float v = (p.x * p.vx + p.y * p.vy) / fmaxf(1, hypotf(p.x, p.y)) * 100;   // radial speed, cm/s
        m[n++] = {(int)(p.x + gauss(j)), (int)(p.y + gauss(j)), (int)v};
        if (n < 3 && chance(0.08f)) m[n++] = {(int)(p.x + 400 + gauss(80)), (int)(p.y + gauss(80)), (int)v};   // split
      }
      if (ghost && n < 3 && chance(0.6f)) m[n++] = {(int)(1500 + gauss(20)), (int)(3200 + gauss(20)), 0};       // wall reflection
      if (clutter) {
        static int blip = 0; static float bx, by;
        if (!blip && chance(0.03f)) { blip = 2 + rng() % 8; float a = (chance(0.5f) ? 1 : -1) * (20 + rng() % 42) * 0.01745f, r = 800 + rng() % 5000; bx = r * sinf(a); by = r * cosf(a); }
        if (blip && n < 3) { m[n++] = {(int)(bx + gauss(80)), (int)(by + gauss(80)), (int)gauss(20)}; blip--; }   // short random ghost
        for (Person &p : P) if (p.present && n < 3 && t - p.stillSince < 2500 && chance(0.4f)) {           // reflection behind a walker
          float r = hypotf(p.x, p.y), k = (r + 1300) / r; m[n++] = {(int)(p.x * k + gauss(100)), (int)(p.y * k + gauss(100)), 0};
        }
        if (n < 3 && chance(0.5f)) m[n++] = {(int)(3600 + gauss(150)), (int)(1500 + gauss(150)), (int)(chance(0.5f) ? 15 : -15)};   // edge ghost at ~67 deg
        if (n < 3 && chance(0.3f)) m[n++] = {(int)(-1800 + gauss(300)), (int)(2600 + gauss(300)), (int)(gauss(30))};   // slow wobbly ghost (curtain, plant)
      }
      f.on2450(m, n, t);
    }
    if (t % 100 == 50 && !no12) {                 // LD2412 frame (engineering mode)
      Report12 r; r.eng = true;
      for (int g = 0; g < GATES; g++) {
        float base = g < 2 ? 30 : 18 - g * 0.6f;  // near gates louder; raised by the LD2450 next to it
        r.mov[g] = (uint8_t)fmaxf(0, fminf(100, base + gauss(3) + (chance(0.04f) ? 14 : 0)));
        r.still[g] = (uint8_t)fmaxf(0, fminf(100, base + 2 + gauss(3) + (chance(0.04f) ? 12 : 0)));
      }
      for (Person &p : P) {
        if (!p.present) continue;
        float d = hypotf(p.x, p.y); int g = (int)(d / 500);
        bool moving = t - p.stillSince < 300;
        for (int k = -1; k <= 1; k++) {
          int gg = g + k; if (gg < 0 || gg >= GATES) continue;
          float add = (k == 0 ? 40 : 15) * (d < 4500 ? 1.0f : 0.5f) + gauss(6);
          if (moving) r.mov[gg] = (uint8_t)fminf(100, r.mov[gg] + add + 10); else r.still[gg] = (uint8_t)fminf(100, r.still[gg] + add);
        }
      }
      if (noEng) {                              // the module's own decision instead of gate energies
        r.eng = false; r.state = 0;
        for (Person &p : P) if (p.present) {
          int cm = (int)(hypotf(p.x, p.y) / 10 + gauss(15));
          if (t - p.stillSince < 300) { r.state |= 1; r.movCm = cm; } else { r.state |= 2; r.stillCm = cm; }
        }
      }
      if (shakeAt20 && t > 20000 && t < 22000) for (int g = 1; g < GATES; g++) r.mov[g] = (uint8_t)fminf(100, r.mov[g] + 40);
      f.on2412(r, t);
    }
    if (t == 1000 && !no12) f.startLearn(t, 6000);
    if (learnAt && t == learnAt) f.startLearn(t);   // the BACK button on the FUSION page
    f.tick(t, true, !no12);
    if (t % 1000 == 0 && t >= 8000) {             // score once a second (after the start-up learn)
      int truth = 0; for (Person &p : P) if (p.present) truth++;
      int got = f.shownCount();
      int old = f.people();
      if (old > truth) R.oldFalse++;
      if (truth && got) R.shownSeconds++;
      if (got > truth) R.shownExtra++;
      if (truth) { R.secondsPresent++; if (got > 0) R.secondsCounted++; if (got > 0 || f.ux.active) R.secondsNoticed++; }
      if (got != truth) R.secondsWrongCount++;
      if (!truth && got) R.falseSeconds++;      // nobody there but someone drawn
      if (!truth && f.ux.active) R.uxFalse++;
      if (got != lastCount) { changes++; lastCount = got; }
      if (verbose) {
        printf("  t=%3us truth=%d shown=%d", t / 1000, truth, got);
        for (Track &k : f.trk) if (k.used && k.confirmed) { const char *w = f.hideWhy(k, t); printf(" | #%u %s %.1fm %s", k.id, LABEL_TXT[k.label], k.rangeMm() / 1000, w ? w : "SHOWN"); }
        if (f.ux.active) printf(" | 2412-only %s %.1fm", f.ux.moving ? "moving" : "still", f.ux.rangeMm / 1000.0);
        if (f.shaking) printf(" | DEVICE MOVING");
        printf("\n");
      }
    }
    for (Track &k : f.trk) if (k.used && k.confirmed) { bool s = false; for (int i : seenIds) s |= i == k.id; if (!s) seenIds.push_back(k.id); }
  }
  R.ids = (int)seenIds.size();
  printf("%-44s present %3ds | shown %3.0f%% of it | extra people shown %2ds (before: %2ds) | wrong count %2ds\n",
         name, R.secondsPresent, R.secondsPresent ? 100.0 * R.shownSeconds / R.secondsPresent : 100.0,
         R.shownExtra, R.oldFalse, R.secondsWrongCount);
  return R;
}

int main(int argc, char **) {
  bool v = argc > 1;
  // A: walk in, stand still 1.2 m in front for 60 s, walk out to the side
  run("A still person in front (60 s)", 95000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({0, 4000, 0, 0, 0, false});
    Person &p = P[0];
    if (t < 8000) { p.present = false; return; }
    p.present = true;
    if (t < 12000) { p.vx = 0; p.vy = -0.07f; p.y = 4000 - (t - 8000) * 0.7f; p.x = 0; }      // 2.8 m in 4 s
    else if (t < 72000) { p.vx = p.vy = 0; p.y = 1200; }
    else if (t < 78000) { p.vx = 0.1f; p.vy = 0; p.x = (t - 72000) * 1.0f; }                   // walks right
    else p.present = false;
  }, false, false, v);
  // B: empty room, one wall reflection the LD2450 keeps reporting
  run("B empty room + LD2450 reflection", 60000, [](uint32_t, std::vector<Person> &P) { P.clear(); }, true, false, v);
  run("B2 same, after 'learn the room' at 10 s", 60000, [](uint32_t, std::vector<Person> &P) { P.clear(); }, true, false, v, 10000);
  // C: two people walking around and crossing
  run("C two people walking, crossing", 60000, [](uint32_t t, std::vector<Person> &P) {
    if (P.size() < 2) { P.clear(); P.push_back({-2000, 2500, 0, 0, 0, true}); P.push_back({2000, 3000, 0, 0, 0, true}); }
    float s = t / 1000.0f;
    P[0].x = -2000 + 1500 * sinf(s * 0.3f) + 1500; P[0].y = 2500 + 500 * sinf(s * 0.5f); P[0].vx = 0.1f; P[0].vy = 0.05f;
    P[1].x = 2000 - 1500 * sinf(s * 0.3f) - 1500;  P[1].y = 3000 + 400 * cosf(s * 0.4f); P[1].vx = -0.1f; P[1].vy = 0.05f;
    P[0].present = P[1].present = t >= 8000;
  }, false, false, v);
  // D: someone already standing still 1.5 m in front when the device starts; the LD2450 never reports them
  blind50 = true;
  run("D still person present at start, LD2450 blind", 60000, [](uint32_t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({300, 1500, 0, 0, 0, true});
    P[0].stillSince = 0;                         // never "moving"
  }, false, false, v);
  blind50 = false;
  // E: device waved around at 20-22 s with one person walking
  run("E person walking, device moved at 20-22 s", 40000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({0, 2000, 0.05f, 0, 0, true});
    P[0].x = 1000 * sinf(t / 3000.0f); P[0].present = t >= 8000;   // walks in after the start-up scan
  }, false, true, v);
  // F: person sits still 2.5 m away for 3 minutes (long stillness)
  run("F still person 3 min at 2.5 m", 200000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({-500, 4500, 0, 0, 0, false});
    Person &p = P[0];
    if (t < 8000) { p.present = false; return; }
    p.present = true;
    if (t < 11000) { p.vy = -0.07f; p.y = 4500 - (t - 8000) * 0.66f; } else { p.vy = 0; p.y = 2520; }
  }, false, false, v);
  // G: one person walks around, then stands still; random ghosts, reflections behind them, edge ghosts
  clutter = true;
  run("G walker + lots of LD2450 ghosts", 90000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({0, 3000, 0, 0, 0, false});
    Person &p = P[0]; float s = t / 1000.0f;
    p.present = t >= 8000 && t < 80000;
    if (t < 50000) { p.x = 1200 * sinf(s * 0.25f); p.y = 2500 + 700 * sinf(s * 0.17f); p.vx = 0.1f; p.vy = 0.05f; }
    else { p.vx = p.vy = 0; }
  }, false, false, v);
  run("G2 empty room, lots of LD2450 ghosts", 60000, [](uint32_t, std::vector<Person> &P) { P.clear(); }, false, false, v);
  clutter = false;
  no12 = true;
  run("A0 as A, LD2450 alone (no fusion, like v3)", 95000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({0, 4000, 0, 0, 0, false});
    Person &p = P[0];
    if (t < 8000) { p.present = false; return; }
    p.present = true;
    if (t < 12000) { p.vx = 0; p.vy = -0.07f; p.y = 4000 - (t - 8000) * 0.7f; p.x = 0; }
    else if (t < 72000) { p.vx = p.vy = 0; p.y = 1200; }
    else if (t < 78000) { p.vx = 0.1f; p.vy = 0; p.x = (t - 72000) * 1.0f; }
    else p.present = false;
  }, false, false, v);
  no12 = false;
  noEng = true;
  run("H as A, LD2412 without gate energies", 95000, [](uint32_t t, std::vector<Person> &P) {
    if (P.empty()) P.push_back({0, 4000, 0, 0, 0, false});
    Person &p = P[0];
    if (t < 8000) { p.present = false; return; }
    p.present = true;
    if (t < 12000) { p.vx = 0; p.vy = -0.07f; p.y = 4000 - (t - 8000) * 0.7f; p.x = 0; }
    else if (t < 72000) { p.vx = p.vy = 0; p.y = 1200; }
    else if (t < 78000) { p.vx = 0.1f; p.vy = 0; p.x = (t - 72000) * 1.0f; }
    else p.present = false;
  }, false, false, v);
  return 0;
}

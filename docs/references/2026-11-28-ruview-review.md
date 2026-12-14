# RuView (ruvnet/RuView): code and claims review, 28 Nov 2026

Reviewed: shallow clone of `main` at commit 20fba4d (25 Nov 2026), read-only (no code executed), plus public coverage.

## Headline claims (README)
"See through walls with WiFi": detect people, measure breathing and heart rate, track movement, and monitor rooms through walls; 17-keypoint pose; $9 ESP32.

## What the repository itself says (PROOF.md, README "Model weights: what's real", benchmark docs)
- On-device pose model `pose_v1`: PCK@20 = 3.0 % (target >= 35 %); its runtime path is a stub that returns confidence = 0.
- The "82.69 % pose" result is on the MM-Fi public dataset (research-router CSI, 3 antennas x 114 subcarriers, not ESP32) with `random_split`, which the project's own study calls leakage-inflated. Its honest zero-shot numbers: cross-subject pose 64 %, cross-environment ~10 %; action recognition cross-subject 10 % (near chance).
- Presence model: "82.3 % temporal-triplet accuracy" is a self-supervised embedding metric, not a presence detection rate. The earlier "100 % presence" claim was retracted (measured on a single-class recording).
- Vital signs: implemented as band-pass filters (breathing 0.1-0.5 Hz, heart 0.8-2.0 Hz) with zero-crossing/autocorrelation BPM. The ground-truth agreement module (ADR-293) exists, but the validation records state that heartbeat, respiration, pose, identity and person count are NOT qualified against labelled ground truth; the vitals tests are synthetic.
- Firmware heart rate was stuck at ~45 BPM regardless of the real heartbeat until a fix (#987, v0.7.1).
- When an mmWave radar (Seeed MR60BHA2 60 GHz or HLK-LD2410) is attached, the reported heart/breathing rate is 80 % radar + 20 % Wi-Fi (`edge_processing.c`).
- Through-wall: a propagation model and a `ThroughWall` label exist in the ground-truth schema; no measured through-wall detection or localisation result was found. One validation record states that "adjacent room rejection" remains unmeasured.
- The "unified RF world model" accuracy is stated as synthetic until real-data validation.

## What is real
- ESP32 firmware (ESP-IDF) captures CSI with the CSI callback and generates traffic by pinging the router (same approach as Espressif's csi_recv_router, and as PULSE's `pulse_radar_csi.ino`). Mock CSI is compile-time opt-in.
- A large Rust workspace with many tests; a reproducible DSP pipeline proof on a labelled synthetic reference signal.
- Honest negatives are documented in-repo (retractions, near-chance zero-shot results).

## Context
- README includes a creator affiliate programme (25 % commission on Cognitum hardware sales referred by TikTok/Instagram/YouTube creators); viral videos may be promotional.
- Public discussion reports no independent real-world demonstration; one user reported the outputs looked close to random in practice (GitHub discussion #493).

## Relevance to PULSE
- Confirms the feasible scope: single-link CSI gives motion/presence; vitals need a still subject and ground truth; pose and through-wall localisation are not validated on ESP32.
- RuView's own vitals rely mainly on an mmWave radar when present, which supports PULSE's radar + Wi-Fi design.
- Any PULSE vitals claim must be validated against a reference (counted breaths, chest strap), as RuView's own ADR-293 recommends.

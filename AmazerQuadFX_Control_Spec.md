# AmazerQuad FX Control Spec (frozen build contract)

Frozen 2026-12-14. Implements `AmazerQuadFX_Design_Spec.md`
(decisions FX Q1–Q8). Manifest version must meet the VCV Rack ABI
major requirement (currently major 2; use 2.0.0) — suite AGENTS.md
packaging gate.

## Parameter IDs (creation order = panel order; 55 params)

Filters & Drive (9):
LADDER_FREQ_PARAM (log 20Hz–12kHz def 800Hz), LADDER_RES_PARAM
(0–100% def 10%), LADDER_BYPASS_PARAM CKSS {Off, On} def Off
(bypass OFF = ladder in circuit; switch label semantics: On =
bypassed — frozen here: switch On means Bypass active),
DRIVE_PARAM (0–100% def 0%), DRIVE_BYPASS_PARAM CKSS def Off,
MULTI_FREQ_PARAM (log def 8kHz), MULTI_RES_PARAM (def 10%),
MULTI_MODE_PARAM selector {LP, BP, HP1, HP2, BS, PK} def LP,
MULTI_BYPASS_PARAM CKSS def Off.
(Switch spoken names: "Ladder Bypass", "Drive Bypass",
"Multimode Bypass"; On = section bypassed.)

Modulation (30):
ENV1_A_PARAM, ENV1_D_PARAM, ENV1_S_PARAM, ENV1_R_PARAM (log times
1ms–10s defs 10ms/200ms/300ms, sustain % def 50%),
ENV1_DEST_PARAM selector (17-entry list below, def 0 Ladder Freq),
ENV1_AMOUNT_PARAM (−100…+100% def 100%); ENV2_* same block;
LFO1_RATE_PARAM (log 0.01–100Hz def 1Hz), LFO1_WAVE_PARAM selector
{Sine, Triangle, Saw, Square, Pulse, Ramp, Random Stepped, Random
Smooth} def Sine, LFO1_DEST_PARAM (17-entry, def 0), LFO1_AMOUNT_PARAM
(−100…+100% def 50%); LFO2_* same block;
ASSIGN1_DEST_PARAM (16-entry CV list below, def 0 Env 1 Attack),
ASSIGN1_AMOUNT_PARAM (−100…+100% def 100%), ASSIGN2_* (def LFO 1
Rate), ASSIGN3_* (def Chorus Rate);
LADDER_CV_AMOUNT_PARAM, MULTI_CV_AMOUNT_PARAM, DRIVE_CV_AMOUNT_PARAM,
DELAY_CV_AMOUNT_PARAM (fixed-CV attenuators LADDER/MULTI/DRIVE/
DELAY, 4), each −100…+100% def 100%, in the Modulation band.

Effects (16):
CHORUS_RATE_PARAM (log 0.05–10Hz def 0.5Hz), CHORUS_DEPTH_PARAM
(0–100% def 50%), CHORUS_MIX_PARAM (0–100% def 50%),
CHORUS_SEND_PARAM (0–100% def 0%);
DELAY_TIME_PARAM (log 1ms–2000ms def 300ms), DELAY_SYNC_PARAM
selector {Free, 1/4, 1/4T, 1/8, 1/8T, 1/16} def Free,
DELAY_FEEDBACK_PARAM (0–95% def 35%), DELAY_PINGPONG_PARAM
(0–100% def 50%), DELAY_MIX_PARAM (def 30%), DELAY_SEND_PARAM
(def 0%);
REVERB_DECAY_PARAM (log 0.2–10s def 2.5s), REVERB_PREDELAY_PARAM
(0–100ms def 10ms), REVERB_TONE_PARAM (0–100% def 70%),
REVERB_MIX_PARAM (def 30%), REVERB_SEND_PARAM (def 0%);
MAIN_LEVEL_PARAM (0–200% def 100%).

PARAMS_LEN = 55. Spoken names: "Ladder Frequency", "Ladder
Resonance", "Ladder Bypass", "Drive", "Drive Bypass",
"Multimode Frequency", "Multimode Resonance", "Multimode Mode",
"Multimode Bypass", "Envelope 1 Attack" …, "Envelope 1
Destination", "Envelope 1 Amount", "LFO 1 Rate" …, "Assign CV 1
Destination", "Assign CV 1 Amount", "Ladder CV Amount",
"Multimode CV Amount", "Drive CV Amount", "Delay CV Amount",
"Chorus Rate/Depth/Mix/Send", "Delay Time/Sync/Feedback/
Ping-Pong/Mix/Send", "Reverb Decay/Pre-delay/Tone/Mix/Send",
"Main Level".

### Modulation destination list (Env 1/2, LFO 1/2 selectors, 17)

0 Ladder Frequency, 1 Ladder Resonance, 2 Drive, 3 Multimode
Frequency, 4 Multimode Resonance, 5 Chorus Rate, 6 Chorus Depth,
7 Chorus Mix, 8 Delay Time, 9 Delay Feedback, 10 Delay Mix,
11 Reverb Decay, 12 Reverb Mix, 13 Main Level, 14 Chorus Send,
15 Delay Send, 16 Reverb Send — 17 entries (0–16), default 0.

### Assignable CV destination list (Assign CV 1–3 selectors, 16)

0 Env 1 Attack, 1 Env 1 Decay, 2 Env 1 Sustain, 3 Env 1 Release,
4 Env 2 Attack, 5 Env 2 Decay, 6 Env 2 Sustain, 7 Env 2 Release,
8 LFO 1 Rate, 9 LFO 2 Rate, 10 Chorus Rate, 11 Chorus Depth,
12 Delay Feedback, 13 Reverb Decay, 14 Ladder Resonance,
15 Multimode Resonance. Contribution = amount × clamp(cv,−10,10)/10
in the destination's normalised domain (log-fraction for times/
rates/frequencies, linear fraction elsewhere), clamped.

## Input/output IDs (creation order = panel order)

Inputs (17): AUDIO_LEFT_INPUT, AUDIO_RIGHT_INPUT (right = left =
mono sum when right unpatched, same convention as sends),
CHORUS_SEND_LEFT_INPUT, CHORUS_SEND_RIGHT_INPUT,
DELAY_SEND_LEFT_INPUT, DELAY_SEND_RIGHT_INPUT,
REVERB_SEND_LEFT_INPUT, REVERB_SEND_RIGHT_INPUT, GATE_INPUT,
CLOCK_INPUT, LADDER_CV_INPUT, MULTI_CV_INPUT, DRIVE_CV_INPUT,
DELAY_TIME_CV_INPUT, ASSIGN1_CV_INPUT, ASSIGN2_CV_INPUT,
ASSIGN3_CV_INPUT.
Outputs (2): MAIN_LEFT_OUTPUT, MAIN_RIGHT_OUTPUT.
LIGHTS_LEN = 0.

## Panel coordinates (px, panel 720 × 380; SVG 243.8 mm × 128.5 mm)

Section bands (controls left→right, spacing 52px from x=45):
- Filters & Drive row y=55: Ladder Freq 45, Ladder Res 97, Ladder
  Bypass (CKSS) 149, Drive 201, Drive Bypass 253, Multimode Freq
  305, Multimode Res 357, Multimode Mode (selector) 409,
  Multimode Bypass 461. Main Out strip at x=680: Main L y=55,
  Main R y=93 (labels "Main L"/"Main R" above/left as builder
  detail — widgets clear of all knobs by ≥25px radii sum).
- Modulation row 1 (envelopes) y=110: Env1 A45 D97 S149 R201 Dest253
  Amt305; Env2 A357 D409 S461 R513 Dest565 Amt617.
- Modulation row 2 (LFOs + assign) y=155: LFO1 Rate45 Wave97 Dest149
  Amt201; LFO2 Rate253 Wave305 Dest357 Amt409; Assign1 Dest461
  Amt513; Assign2 Dest565 Amt617.
- Modulation row 3 y=195: Assign3 Dest45 Amt97; Ladder CV Amt149;
  Multimode CV Amt201; Drive CV Amt253; Delay CV Amt305.
- Chorus row y=240: Rate45 Depth97 Mix149 Send201.
- Delay row y=280: Time45 Sync97 Feedback149 PingPong201 Mix253
  Send305.
- Reverb row y=318: Decay45 PreDelay97 Tone149 Mix201 Send253;
  Main Level 305.
- Jack row y=350 (labels BELOW the jacks at y≈372, clear of the
  Reverb row): Audio L35, Audio R72, Chorus Send L109, Chorus
  Send R146, Delay Send L183, Delay Send R220, Reverb Send L257,
  Reverb Send R294, Gate 331, Clock 368, Ladder CV 405, Multimode
  CV 442, Drive CV 479, Delay CV 516, Assign CV1 553, Assign CV2
  590, Assign CV3 627.
Creation order: strict (y, x) reading order across the panel
(Main L/R created at their y positions in the right strip).
Screws at box corners (sized from `box.size`).

## Engine rules (summary; builder detail in Implementation Plan)

- Stereo insert: per-channel ladder (ZDF, saturation) → drive
  waveshaper (level-compensated) → SVF multimode; bypasses true
  (signal passes unprocessed per section). Same DSP families as
  AmazerQuad voice filters (shared code patterns, stereo).
- Chorus: modulated-delay stereo chorus (opposite L/R phases).
  Delay: stereo ping-pong (crossfeed by Ping-Pong amount); time
  from knob×CV law (time × 2^(cv·amount) clamped 1–4000ms) or
  clock divisions (Clock In Schmitt edges × Sync selector;
  selector Free = knob). Reverb: algorithmic stereo network
  (builder comb/allpass FDN), decay/pre-delay/tone.
- Envelopes: exponential segments `1−exp(−4/(T·sr))`, retrigger
  from current, Gate-triggered both; LFOs free-run always.
  Destinations normalised-domain as AmazerQuad Control Spec.
- Sends: internal taps post-multimode × Send knobs sum with
  external send inputs (left-mono rule per pair) at each effect
  input bus; returns × Mix sum into Main Out with dry insert
  signal, × Main Level, clamped ±10 V. All inputs sanitised.

## Builder freezes (review additions, 2026-12-14)

- **Chorus:** stereo modulated delay, depth law: modulation swing
  = Depth% × ±2.5 ms around a fixed 12 ms base delay, LFO phases
  opposite on L/R; Mix blends wet chorus against the effect input
  bus signal (post-send-sum).
- **Delay:** stereo ping-pong delay lines (L→R→L crossfeed scaled
  by Ping-Pong amount; 0% = independent stereo delays). Time law:
  knob ms × 2^(Delay CV amount × clamp(cv,−10,10)/10), clamped
  1–4000 ms. Sync: selector ≠ Free AND Clock In connected →
  division × measured clock period (Schmitt edges, last interval
  held when unplugged... clock input has no unplug tempo memory
  beyond last measured interval — builder: keep last interval);
  selector Free → knob law regardless of clock.
- **Reverb:** algorithmic stereo network (4 comb + 2 allpass per
  channel, builder-tuned Freeverb-family constants), Decay maps
  comb feedback, Tone = input lowpass coefficient, Pre-delay =
  0–100 ms input delay buffer.
- **Envelopes:** ADSR exponential segments, Gate rise retriggers
  from current level, gate fall in any stage releases, sustain
  held while gate high. Both envelopes share the Gate input.
- **LFOs:** free-running from module creation, shaped waveforms
  (Random Smooth = one-pole-slewed stepped random, tau = 1/rate).
- **Destination domains:** Ladder/Multimode Frequency + Delay
  Time + Chorus Rate = log-fraction (rates exponential); Reverb
  Decay = log-fraction; resonances/Drive/Mixes/Sends/Main Level =
  linear fraction; amounts bipolar ±100%, contributions clamped.
- **Effective-value speaking:** engine stores last effective value
  per modulatable parameter; quantities speak effective values in
  real units (Hz/ms/%/s) under envelope/LFO/CV, knob values
  otherwise.
- **Audio input mono rule:** Audio Right unpatched → right channel
  mirrors left input (dual mono into the stereo insert); both
  patched → true stereo. (Distinct from send pairs, whose left
  jack carries the L+R mono sum when right is unpatched.)
- **Bypass switch semantics:** On = section bypassed (spoken
  names "Ladder Bypass" etc.); bypassed sections pass audio
  unprocessed at unity.

## Context menu (owner-approved additions, 2026-12-14 review)

Housekeeping actions only, each a history-wrapped single
`history::ModuleChange` on this module:

- **Reset modulation destinations to defaults**: Env 1/2 and
  LFO 1/2 Destination + Amount and Assign CV 1–3 Destination +
  Amount restore the Control Spec defaults above.
- **Randomize modulation**: randomizes envelope stage times,
  LFO rates/amounts, and destination selections within ranges
  (fixed filter/FX knob values unchanged); seeded builder RNG
  documented in code.

No performance controls move to menus; the full-live panel keeps
every live control (FW Q4).

## Manifest

slug `AmazerQuadFX`, name `AmazerQuad FX`, version `2.0.0`,
brand/author Warrior Audio Labs, licence GPL-3.0-or-later, one
module slug `AmazerQuadFX`, tags ["Effect", "Filter", "Utility"]
(confirm Delay/Reverb tag validity at build; do not invent tags).

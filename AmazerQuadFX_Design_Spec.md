# AmazerQuad FX — Design Spec

Version 1 design, co-designed with the owner on 2026-12-14 (design
session FX Q1–Q8, after the AmazerQuad design session). Build
contract. Original clean-room implementation; no third-party code
or assets copied.

## Identity

- Module name (spoken): **AmazerQuad FX** (owner choice Q7)
- Plugin slug: `AmazerQuadFX` (no spaces)
- Brand: **Warrior Audio Labs**
- Tags: Effect, Filter, Utility (Delay/Reverb tags to confirm
  against Rack's tag registry at build)
- A stereo multi-effects processor and the companion return unit
  for AmazerQuad: a copied filter/overdrive insert section with
  its own envelopes and LFOs, plus chorus, delay, and reverb
  working both as internal sends from the insert path and as
  external stereo send returns (the AmazerQuad send pairs),
  RackAccess-first with a full-live panel.

## Owner decisions (design session 2026-12-14, FX Q1–Q8)

- **Q1 Format (hybrid):** main stereo Audio In → Ladder →
  Overdrive → Multimode → parallel chorus/delay/reverb internal
  sends → Main Out, **plus** Chorus/Delay/Reverb stereo send
  inputs summing into each effect's send bus (left jack = mono
  sum when right unpatched, matching AmazerQuad pairs).
- **Q2 Filter section:** fixed series Ladder → Drive → Multimode
  with per-section bypass switches (Ladder Bypass, Drive Bypass,
  Multimode Bypass), always live. No keytrack.
- **Q3 Modulation:** 2 assignable envelopes (ADSR) + 2 assignable
  LFOs, each with Destination selector + amount; destinations
  cover filter/drive and chorus/delay/reverb parameters (list in
  Control Spec). Gate input triggers envelopes; LFOs free-run.
- **Q4 Panel:** full-live sectioned panel (Filters & Drive /
  Modulation / Chorus / Delay / Reverb), no focused editor.
- **Q5 Delay timing:** free-running time knob + CV, plus Clock
  input with Sync division selector; patched clock overrides the
  knob, unpatched knob rules; no internal BPM knob.
- **Q6 Assignable CVs:** **three** assignable CV inputs (owner
  choice over the recommended two), Destination + attenuverter
  each in the Modulation section; destinations are envelope/LFO
  and effects parameters (list in Control Spec). Fixed CVs:
  Ladder Freq, Multimode Freq, Drive, Delay Time.
- **Q7 Name:** AmazerQuad FX (slug AmazerQuadFX).
- **Q8 Presets:** starter factory set (~6), built after the engine.

## Signal path (frozen)

`Audio In L/R → Ladder LP (stereo linked) → Overdrive →
Multimode SVF → dry insert path → Main Out (dry + Σ effect returns × Mix)`

- Post-filter dry signal taps internally into each effect through
  its internal Send knob (Chorus Send / Delay Send / Reverb Send).
- External send inputs (AmazerQuad pairs) sum at unity into the
  same per-effect input buses.
- Each effect's wet return is mixed by its Mix knob into Main Out.
- Filter section is a copy of the AmazerQuad voice filter design
  (ZDF transistor-ladder model, level-compensated overdrive
  waveshaper, 2-pole SVF multimode LP/BP/HP1/HP2/BS/PK), stereo
  linked (one control set, matched channels), per-section bypass.

## Effects (builder algorithms, original implementations)

- **Chorus:** stereo modulated-delay chorus (opposite-phase L/R
  modulation), Rate (log Hz), Depth, Mix, internal Send.
- **Delay:** stereo ping-pong delay, Time (ms knob + CV, or clock
  sync divisions Q5), Feedback, Ping-Pong crossfeed, Mix, Send.
- **Reverb:** algorithmic stereo reverb (comb/allpass network,
  builder tuning), Decay, Pre-delay, Tone (damping), Mix, Send.
- **Modulation:** Env 1/Env 2 ADSR (exponential segments,
  retrigger from current level, Gate-triggered), LFO 1/LFO 2
  (8 waveforms as AmazerQuad), destinations normalised-domain
  (log-fraction for frequencies/times/rates, linear elsewhere),
  amounts bipolar ±100%. Assignable CVs (Q6) add external CV to
  envelope/LFO/effects destinations with attenuverters.

## Panel (Q4 frozen pattern)

Full-live section bands on a wide panel (exact size/coords in
Control Spec): Filters & Drive, Modulation (Env 1, Env 2, LFOs,
Assign CVs), Chorus, Delay, Reverb + Main Level, and a jack row
(Audio In, send inputs, Gate, Clock, CVs, Main Out). Creation
order equals panel order; scripted audit gate before packaging;
SVG generated from final coordinates with a label above every
widget. Context menu holds only modulation housekeeping (reset
destinations to defaults, randomize modulation; owner-approved
2026-12-14), each a history-wrapped ModuleChange.

## Persistence and presets

All state is panel parameters plus preset files (Q8 starter set
after engine tuning). No module JSON beyond defaults in v1; plain
numbers only, cross-machine safe.

## Out of scope

Per-voice processing (this is one stereo processor), sequencer/
tempo generation (external Clock In only), MIDI device menu
(MIDI-Map natively), granular/distortion/looper effects,
sidechain ducking, per-effect dry/wet insert switching beyond Mix.

## Acceptance (by ear, RackAccess)

In the Acceptance Checklist (insert path character per filter mode
and bypass, drive, envelope/LFO destinations incl. effects
parameters, chorus/delay/reverb characters, clock sync behaviour,
assignable CV destinations, send-input summing and left-mono rule,
wet/dry mixes, presets, full tab walk).

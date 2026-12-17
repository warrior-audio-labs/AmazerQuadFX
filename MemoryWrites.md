# AmazerQuadFX MemoryWrites

Project folder `AmazerQuadFX` (renamed from the MultiFX working
folder at Q7, 2026-12-14). Companion multi-effects module to AmazerQuad:
stereo insert processor plus chorus/delay/reverb send returns,
with a copy of the AmazerQuad filter section (ladder + overdrive +
multimode) and envelopes/LFOs modulating filters and effects.
Design session in progress 2026-12-14, one question at a time;
documents to be written at session end (Design Spec, Control Spec,
Implementation Plan, Acceptance Checklist, AGENTS, README with
owner description pending).

- FX Q1 DECIDED 2026-12-14 (owner agreed recommendation): hybrid
  format — main stereo Audio In → Ladder → Overdrive → Multimode →
  parallel chorus/delay/reverb internal sends → Main Out, PLUS
  three stereo FX Send inputs (Chorus/Delay/Reverb, left = mono-sum
  when right unpatched, matching AmazerQuad send pairs) summing
  into each effect's send bus. Standalone as a processor and as
  the AmazerQuad companion return unit.
- FX Q2 DECIDED 2026-12-14 (owner agreed recommendation): insert
  filter section fixed series Ladder → Overdrive → Multimode with
  per-section bypass switches (Ladder Bypass, Drive Bypass,
  Multimode Bypass), always-live. No keytrack (audio processor;
  cutoff via manual/envelope/LFO/CV modulation).
- FX Q3 DECIDED 2026-12-14 (owner agreed recommendation): full
  assignable modulation — 2 envelopes (ADSR) + 2 LFOs (waveform
  selectors), each with Destination selector + amount; destinations
  cover Ladder/Multimode freq+res, Drive, Chorus rate/depth, Delay
  time/feedback, Reverb decay (list frozen in Control Spec);
  Gate input triggers envelopes, LFOs free-run; selected CV inputs
  for filter/drive as usual.
- FX Q4 DECIDED 2026-12-14 (owner agreed recommendation): full-live
  sectioned panel (Filters & Drive / Modulation / Chorus / Delay /
  Reverb), no focused editor; jack groups contiguous.
- FX Q5 DECIDED 2026-12-14 (owner agreed recommendation): delay
  time free (ms knob + CV) plus Clock input with Sync division
  selector (1/4, 1/4T, 1/8, 1/8T, 1/16, 1/32); clock patched takes
  precedence over the knob, unpatched knob rules; no internal BPM.
- FX Q6 DECIDED 2026-12-14 (owner): THREE assignable CV inputs
  (owner choice over the recommended two), each with Destination
  selector + attenuverter in the Modulation section; destinations
  = envelope stages, LFO rates, chorus/delay/reverb parameters,
  filter resonances (list frozen in Control Spec). Fixed CVs for
  Ladder Freq, Multimode Freq, Drive, Delay Time as designed.
- FX Q7 DECIDED 2026-12-14 (owner): module name **AmazerQuad FX**
  (spoken name; slug `AmazerQuadFX`), companion-paired with
  AmazerQuad. Working folder renamed MultiFX -> AmazerQuadFX.
- FX Q8 DECIDED 2026-12-14 (owner agreed recommendation): starter
  factory preset set (~6: filter-sweep insert, drive grit, chorus
  wash, tempo-delay throw, reverb space, combined AmazerQuad-send
  setting), built/tuned after the engine.
- DESIGN SET COMPLETE 2026-12-14 (owner design session FX Q1–Q8):
  AmazerQuadFX_Design_Spec.md, AmazerQuadFX_Control_Spec.md (55
  params full-live sections, 17 inputs, 2 outputs, 660x380 coords,
  17-entry modulation destinations + 16-entry assignable-CV
  destinations), AmazerQuadFX_Implementation_Plan.md,
  AmazerQuadFX_Acceptance_Checklist.md, AGENTS.md, README.md
  (owner description pending). Awaiting owner review of both
  AmazerQuad and AmazerQuadFX design docs, then build go-ahead
  (AmazerQuad first, then FX, one at a time).
- OWNER DESCRIPTION inserted in README 2026-12-14 with dictation/spelling corrections only (solutionand/find.And spacing, OpenCode capitalisation); owner directed removal of the word "flange" from his draft (no flanger in the frozen design — chorus/delay/reverb + two filters only). Description locked locally in README.md (module not yet built or published). Awaiting owner review of design docs, then build go-ahead (AmazerQuad first, then FX, one at a time).
- DESIGN REVIEW ADDITIONS 2026-12-14 (owner-requested full review): removed drafting artifact in Modulation param list; fixed destination-list count refs (17 entries); panel corrected to 720x380 with Main L/R moved to a clear right strip (680,55/93 — previous (610,97) overlapped Env 2 Amount knob) and jack row relaid at y=350 with labels below (previous labels collided with Reverb row); Control Spec gained Builder-freezes section (chorus depth law, delay sync/free precedence + ping-pong topology, reverb network/decay/tone law, envelope trigger semantics, Random Smooth slew, destination domains, effective-value speaking, audio-input mono rule, bypass semantics). Geometry audit clean (74 widgets). Still awaiting owner review, then build go-ahead after AmazerQuad.
- CONTEXT MENU ADDITIONS 2026-12-14 (owner-approved review proposal): Control Spec + Design Spec gained Context menu sections — Reset modulation destinations to defaults, Randomize modulation (envelope times, LFO rates/amounts, destination selections; filter/FX knob values unchanged); each a single history::ModuleChange. No performance controls moved off-panel.
- ON ICE 2026-12-14 (owner decision): AmazerQuadFX design set complete and build-ready, but parked — explicitly NOT in the current build queue. No build started. Resume only on owner word (after AmazerQuad, per earlier order).
- BUILD PHASE 1-2 COMPLETE 2026-12-14 (owner go-ahead, built after AmazerQuad, one at a time): scaffold (slug AmazerQuadFX, version 2.0.0) + full module implemented per frozen Control Spec — stereo insert Ladder→Drive→SVF with per-section bypasses (On = bypassed), chorus (12ms base, depth ±2.5ms, opposite L/R), ping-pong delay (free knob×CV law, clock-sync divisions via Schmitt/EMA interval, crossfeed by Ping-Pong), algorithmic reverb (4 comb + 2 allpass/channel, decay/tone/pre-delay laws), 2 Gate ADSRs + 2 free LFOs → 17-entry destinations, 3 assignable CVs (16-entry), 4 fixed CVs with attenuators, sends summing internal post-filter taps with external pairs (left-only dual mono), full-live 720x380 panel (74 widgets, panel audit clean, strict y,x creation order), context-menu modulation reset/randomize as single ModuleChanges, 6 starter factory presets. Compile clean, spotchecks pass, Rack Scanner 0 blockers/0 warnings (2 generic heuristic suggestions only: full-live panel by design Q4). Accessibility sweep fix applied during build: SignedPercent setDisplayValue clamp corrected to quantity range (Main Level >100% typing) and effective-value speaking extended to all modulated linear params + envelope stages + LFO rates (effLin/effEnvStage/effLfoRateFrac members published each sample; quantities speak effective Hz/ms/%/s under modulation). Buffers preallocated in ctor at 44.1k so first audio block never allocates. Phase checkpoint: sweeps/package/publish pending.
- BUILD COMPLETE+PUBLISHED 2026-12-14 (owner go-ahead): completion cycle done — bug sweep (incl. effective-value speaking gaps found+fixed as above, Main Level typing clamp, delay/reverb feedback safety clamps ±50/±20, onReset zero-fill in place instead of audio-thread realloc, buffer preallocation), behaviour-preserving cleanup (explicit modulation config lines for auditability, trimmed includes, panel-generator tidy) with clean rebuild, accessibility/stability/reliability sweep (panel audit 74 widgets clean, spotchecks pass, Rack Scanner 0 blockers/0 warnings, manifest 2.0.0 vs Rack ABI major 2 verified, tags Effect/Filter/Utility confirmed valid against published suite usage). Installed hash-verified SHA-256 19d86456086810915d4de672a8f9566b1f62c2fbbfbd6238538da80713751ea3; plain packages in default test-build location (AmazerQuadFX/) and live-machine folder (AmazerQuadFX/). GitHub warrior-audio-labs/AmazerQuadFX v2.0.0 published (4 assets; mac-x64 CI runner cancellations needed failed-only reruns). Included in Battlestation v1.9.8 (224 assets, 55 plugins). Restart Rack; owner ear tests pending per Acceptance Checklist (filter/drive character, chorus/delay/reverb, sync behaviour, send summing, full tab walk).

# AmazerQuad FX — Implementation Plan

Build plan for `AmazerQuadFX_Design_Spec.md` +
`AmazerQuadFX_Control_Spec.md` (frozen 2026-12-14, decisions FX
Q1–Q8). Single-file C++ module (plus panel/tools), suite scaffold
pattern. Build only on owner go-ahead, after AmazerQuad; compile
per phase; mandatory per-build completion cycle (bug sweep +
fixes, behaviour-preserving cleanup, accessibility/stability/
reliability sweep, safe refinements) before packaging; GitHub
publish and live-machine copy only on owner explicit
go-ahead/request.

## Phase 1 — Scaffold and frozen enums

- Folder `AmazerQuadFX/` with `src/`, `res/`, `tools/`, suite
  Makefile, `plugin.json` (Warrior Audio Labs, slug `AmazerQuadFX`,
  version 2.0.0 per ABI-major gate, Effect/Filter/Utility tags —
  confirm registry names at build), `plugin.hpp/cpp` registering
  `modelAmazerQuadFX`.
- Param/Input/Output enums frozen per Control Spec (55 params,
  17 inputs, 2 outputs, no lights). Explicit per-control
  config/widget lines (scanner-clean pattern); every control read
  in process() (dead-control gate).

## Phase 2 — Engines

- Filter section: stereo ZDF ladder (saturating, shared code
  pattern with AmazerQuad voice ladder), level-compensated drive
  waveshaper, stereo SVF multimode (LP/BP/HP1/HP2/BS/PK),
  per-section true bypass.
- Modulation: exponential ADSR envelopes x2 (Gate-triggered,
  retrigger-from-current), 8-waveform LFOs x2 free-running,
  destination routing in normalised domains (17-entry list),
  fixed CVs (Ladder/Multimode/Drive/Delay Time) + 3 assignable
  CVs (16-entry list), all sanitised/clamped.
- Effects: stereo modulated-delay chorus; stereo ping-pong delay
  (free time x CV law, or Clock In divisions when Sync selected);
  algorithmic stereo reverb (comb/allpass network). Send summing:
  internal post-filter taps x Send knobs + external send inputs
  (left-mono rule) at each effect bus; returns x Mix into Main Out
  with dry insert signal x Main Level, clamped.

## Phase 3 — Panel, artwork, audit

- Panel 660 × 380 px per Control Spec coordinates; SVG generated
  from final coordinates (mm units), label above every widget plus
  section headers.
- Scripted audit gate: bounds/duplicates/overlaps (knobs r14,
  switches/jacks r11), monotonic (y,x) creation order, label
  correspondence, dead-control scan. Any hit blocks packaging.

## Phase 4 — Verification and packaging

- Clean build; Rack Scanner source mode (expect 0 blockers/
  0 warnings; dead-space suggestions from frozen spacing only).
- Logic spot-checks (python replicas): ladder/drive endpoint
  behaviour, SVF mode responses at DC/centre/Nyquist, chorus
  modulation depth law, delay sync division times at given BPMs,
  reverb decay time scaling, destination routing table, assignable
  CV destination table, send left-mono summing rule.
- Starter factory presets (Q8, ~6) generated after engine tuning
  and checked against the acceptance sounds.
- Mandatory completion sweeps per suite AGENTS.md (incl. manifest
  ABI-major gate); plain-named test package to default test-build
  location, clean-install SHA-256 verified. GitHub publish and
  live-machine copy only on owner explicit go-ahead/request.
  Owner ear tests per Acceptance Checklist at build-cycle end.

# AmazerQuadFX — project notes

Accessible stereo multi-effects processor and AmazerQuad companion
return unit (filter/overdrive insert copied from the AmazerQuad
voice filters, plus chorus/delay/reverb sends; envelopes/LFOs
modulate filters and effects), Warrior Audio Labs, slug
`AmazerQuadFX`. Design contract: `AmazerQuadFX_Design_Spec.md`;
frozen controls: `AmazerQuadFX_Control_Spec.md`; build phases:
`AmazerQuadFX_Implementation_Plan.md`; owner ear tests:
`AmazerQuadFX_Acceptance_Checklist.md`. Companion module:
`../AmazerQuad/` (send pairs format agreed there: stereo pairs,
left = mono sum when right unpatched).

Suite rules in the workspace root AGENTS.md apply in full
(RackAccess first, standard widgets only, creation order = panel
order, real-unit spoken values, append-only enums, manifest
ABI-major packaging gate, mandatory per-build completion cycle
including GitHub publish only on owner explicit go-ahead and
live-machine copy only on owner explicit request).

Key decisions (2026-12-14 design session FX Q1–Q8): hybrid format
(stereo insert Ladder → Drive → Multimode → parallel
chorus/delay/reverb → Main Out, plus Chorus/Delay/Reverb stereo
send inputs summing into each effect bus); fixed filter series
with per-section bypass switches, no keytrack; modulation = 2
assignable ADSR envelopes + 2 assignable LFOs (17-entry
destinations incl. effects parameters), Gate-triggered envs,
free-running LFOs; full-live sectioned panel (no focused editor);
delay free time + Clock In sync divisions (clock patched
overrides knob); THREE assignable CV inputs (owner choice) with
destination selectors + attenuators, fixed CVs for Ladder Freq,
Multimode Freq, Drive, Delay Time; name AmazerQuad FX (slug
AmazerQuadFX); starter factory presets (~6) after engine tuning.
Filters here are copies of the AmazerQuad voice filters — the
voice module keeps its own (owner clarification, 2026-12-14).

## Mandatory build completion cycle
After every build of this module, without exception: complete bug sweep of the whole build and fix every issue found; behaviour-preserving code cleanup (tidy code, re-verify by rebuilding so the build is not broken); complete accessibility/stability/reliability sweep; then safe refinements checked to introduce no new bugs. Only when all sweeps pass: confirm the `plugin.json` MAJOR version matches the Rack ABI major, publish to GitHub, clean-install hash-verified into `~/Library/Application Support/Rack2/plugins-mac-arm64/<Slug>/`, and copy the plain-named package to `/Users/studiomac/Desktop/test builds/mac/vcv rack plugins/<Project>/` and `/Users/studiomac/Desktop/vcv rack live machine/vcv plugins/warrior audio labs/<Plugin>/`. Full rule: suite AGENTS.md `## Mandatory per-build completion cycle`. Never mark the build complete or publish before the sweeps pass; if any step cannot be completed, say so plainly in the report.

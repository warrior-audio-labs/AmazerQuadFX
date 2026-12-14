# AmazerQuad FX

This is the AmazerQuad FX, a plugin module for VCV Rack. It is a multi-effects unit with delay, reverb, chorus, and two filter types. All of these can be modulated by LFOs and envelopes which are built into the unit. It also has three CV inputs which are assignable, so you can modulate it from outside with other modules. It is fully compatible with the Rack Access accessibility solution and should be 100% usable by blind users using screen readers. It was vibe-coded with AI, OpenCode specifically. I am not a software developer and I do not claim to be. If you are a user, feel free to enjoy this plugin and submit any bug reports or errors that you find. And if you are a developer and feel that you can improve this plugin in a meaningful way and make a meaningful contribution towards its development, then please feel free to submit your contributions for review.

An accessible stereo multi-effects processor for VCV Rack, built
RackAccess-first, and the companion return unit for AmazerQuad. A
copied analog-style filter section (transistor ladder, overdrive,
multimode) sits in the stereo insert path with its own envelopes
and LFOs, followed by parallel chorus, ping-pong delay (free time
or clock-synced), and algorithmic reverb. Patch the AmazerQuad
send pairs straight into the Chorus/Delay/Reverb send inputs, or
run any audio through the whole unit as a standalone processor.

## Using AmazerQuad FX with VoiceOver and RackAccess

Tab order follows the panel sections: Filters & Drive first
(ladder frequency/resonance/bypass, drive and its bypass,
multimode frequency/resonance/mode/bypass, Main outputs), then
Modulation (Envelope 1 and 2 with destinations and amounts, LFO 1
and 2 with waveforms and destinations, Assign CV destinations and
amounts, fixed-CV attenuators), then Chorus, Delay, and Reverb
rows, then the jack row along the bottom (Audio In, the three
send pairs, Gate, Clock, CV inputs). Every control is always
live; values speak in real units (Hz, ms/s, percent), including
effective values while envelopes, LFOs, or CV are moving them.

- **Insert path:** Audio In (right jack mirrors left when
  unpatched) runs Ladder → Drive → Multimode into the Main
  outputs, with internal sends tapping post-filter signal into
  each effect.
- **Sends:** patch AmazerQuad’s Chorus/Delay/Reverb send pairs
  into the matching inputs — left jack alone carries the mono
  sum. Each effect’s Mix blends its return into the Main output.
- **Delay sync:** with Clock In patched and Sync set above Free,
  echoes lock to the clock division; otherwise the Time knob
  (with its CV) rules.

Full control, destination, and coordinate lists:
AmazerQuadFX_Control_Spec.md.

## Building from source

Requirements: VCV Rack 2.x and the Rack SDK for your platform, plus
GNU Make and a C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/AmazerQuadFX-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json` — the MAJOR
version must match the Rack ABI major, currently 2).

## Installation

Manual install: unzip the `.vcvplugin` package into Rack's user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence

AmazerQuad FX is free software under the **GNU General Public License v3.0 or
later** (see the `LICENSE` file). Original clean-room implementation.

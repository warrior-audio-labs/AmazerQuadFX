#!/usr/bin/env python3
"""Replica spot-checks for AmazerQuadFX frozen FX maths."""
import math
fails = []
def chk(name, cond):
    print(("PASS " if cond else "FAIL ") + name)
    if not cond: fails.append(name)

def clamp01(v): return max(0.0, min(1.0, v))
def logfrac(v, mn, mx): return clamp01(math.log(max(mn, min(mx, v)) / mn) / math.log(mx / mn))
def fromlog(f, mn, mx): return mn * (mx / mn) ** clamp01(f)

# Delay free-time CV law: knob ms * 2^(amount * cv/10), clamped 1..4000
def delay_ms(knob_f, cv, amt):
    ms = fromlog(knob_f, 0.001, 2.0) * 1000 * 2 ** (amt * max(-10, min(10, cv)) / 10)
    return max(1.0, min(4000.0, ms))
chk("delay free 300ms default", abs(delay_ms(logfrac(0.3, 0.001, 2.0), 0, 1) - 300) < 0.5)
chk("delay +5V amt100% = x sqrt2", abs(delay_ms(logfrac(0.3, 0.001, 2.0), 5, 1) - 424.264) < 0.5)
chk("delay +10V amt100% doubles", abs(delay_ms(logfrac(0.3, 0.001, 2.0), 10, 1) - 600.0) < 0.5)
chk("delay clamp 4000 max", delay_ms(logfrac(2.0, 0.001, 2.0), 10, 1) == 4000.0)

# Clock sync divisions: quarter-note period = 0.5 s at 120 BPM
QN = [0, 1, 2/3, 0.5, 1/3, 0.25]
chk("sync 1/4 of 500ms = 500ms", abs(0.5 * QN[1] * 1000 - 500) < 1e-9)
chk("sync 1/8T of 500ms = 166.7ms", abs(0.5 * QN[4] * 1000 - 166.6667) < 0.001)
chk("sync 1/16 of 500ms = 125ms", abs(0.5 * QN[5] * 1000 - 125) < 1e-9)
# Clock EMA interval update (0.7 old + 0.3 measured)
chk("clock EMA", abs((0.7 * 22050 + 0.3 * 44100) - 28665) < 1e-9)

# Ladder frequency log-frac effective value
chk("ladder 800Hz frac roundtrip", abs(fromlog(logfrac(800, 20, 12000), 20, 12000) - 800) < 1e-6)
chk("ladder dest +0.25 frac raises octave-ish", fromlog(clamp01(logfrac(800, 20, 12000) + 0.25), 20, 12000) > 3000)

# Chorus depth law: 12ms base +/- depth*2.5ms, opposite phases
def chor_delay(phase, depth, ch):
    s = math.sin(2 * math.pi * phase) * (1 if ch == 0 else -1)
    return max(1.0, 12.0 + s * depth * 2.5)
chk("chorus phase .25 depth100 L = 14.5ms", abs(chor_delay(0.25, 1, 0) - 14.5) < 1e-9)
chk("chorus phase .25 depth100 R = 9.5ms", abs(chor_delay(0.25, 1, 1) - 9.5) < 1e-9)
chk("chorus depth0 = 12ms both", chor_delay(0.7, 0, 0) == chor_delay(0.7, 0, 1) == 12.0)

# Ping-pong crossfeed formula
def pp_new(inL, inR, tapL, tapR, fb, pp):
    return inL + fb * ((1 - pp) * tapL + pp * tapR), inR + fb * ((1 - pp) * tapR + pp * tapL)
chk("pingpong 0 = independent", pp_new(1, 0, 0.5, 0.25, 0.5, 0) == (1.25, 0.125))
chk("pingpong 1 = crossed", pp_new(1, 0, 0.5, 0.25, 0.5, 1) == (1.125, 0.25))
chk("pingpong .5 averages", abs(pp_new(0, 0, 1, 0, 1, 0.5)[0] - 0.5) < 1e-12)

# Send-pair mono rules at FX inputs
def ext_pair(lv, rv, lc, rc):
    if lc and rc: return lv, rv
    if lc: return lv, lv
    if rc: return 0.0, rv
    return 0.0, 0.0
chk("send left-only dual mono", ext_pair(0.4, 0, True, False) == (0.4, 0.4))
chk("send right-only right channel", ext_pair(0, -0.3, False, True) == (0.0, -0.3))
chk("send stereo both", ext_pair(0.1, 0.2, True, True) == (0.1, 0.2))

# Audio right mirror
chk("audio right unpatched mirrors left", (lambda l, rc: l if not rc else 9)(0.7, False) == 0.7)

# Reverb comb feedback from decay: g = exp(-6.9078 * combDelay / decay)
def comb_g(decay_sec, comb_samples=1557, sr=44100):
    return max(0.0, min(0.98, math.exp(-6.907755 * (comb_samples / sr) / decay_sec)))
chk("reverb decay 2.5s comb g ~0.91", abs(comb_g(2.5) - 0.907) < 0.01)
chk("reverb decay 0.2s comb g lower", 0.2 < comb_g(0.2) < 0.4)
chk("reverb decay 10s comb g clamped high", comb_g(10) > 0.95)

# Envelope one-pole timing (same family as AmazerQuad)
def seg_inc(sec, sr=48000): return 1 - math.exp(-4 / (max(sec, 0.001) * sr))
lvl, c = 0.0, seg_inc(0.2)
for _ in range(int(0.1 * 48000)): lvl += (1 - lvl) * c
chk(f"env attack at T/2 = {lvl:.3f} (~0.865)", abs(lvl - (1 - math.exp(-2))) < 0.002)

print("FAILURES:", fails if fails else "none")
raise SystemExit(1 if fails else 0)

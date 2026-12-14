#!/usr/bin/env python3
"""Generate AmazerQuadFX factory presets (55 params, Control Spec defaults)."""
import json, math, pathlib

def logfrac(v, mn, mx): return max(0.0, min(1.0, math.log(v / mn) / math.log(mx / mn)))
def timefrac(s): return logfrac(s, 0.001, 10.0)

# Param ids in Control Spec creation order
IDS = ["LADDER_FREQ","LADDER_RES","LADDER_BYPASS","DRIVE","DRIVE_BYPASS","MULTI_FREQ","MULTI_RES","MULTI_MODE","MULTI_BYPASS",
       "ENV1_A","ENV1_D","ENV1_S","ENV1_R","ENV1_DEST","ENV1_AMOUNT","ENV2_A","ENV2_D","ENV2_S","ENV2_R","ENV2_DEST","ENV2_AMOUNT",
       "LFO1_RATE","LFO1_WAVE","LFO1_DEST","LFO1_AMOUNT","LFO2_RATE","LFO2_WAVE","LFO2_DEST","LFO2_AMOUNT",
       "ASSIGN1_DEST","ASSIGN1_AMOUNT","ASSIGN2_DEST","ASSIGN2_AMOUNT","ASSIGN3_DEST","ASSIGN3_AMOUNT",
       "LADDER_CV_AMOUNT","MULTI_CV_AMOUNT","DRIVE_CV_AMOUNT","DELAY_CV_AMOUNT",
       "CHORUS_RATE","CHORUS_DEPTH","CHORUS_MIX","CHORUS_SEND",
       "DELAY_TIME","DELAY_SYNC","DELAY_FEEDBACK","DELAY_PINGPONG","DELAY_MIX","DELAY_SEND",
       "REVERB_DECAY","REVERB_PREDELAY","REVERB_TONE","REVERB_MIX","REVERB_SEND","MAIN_LEVEL"]
assert len(IDS) == 55
IDX = {n: i for i, n in enumerate(IDS)}

def defaults():
    d = [0.0] * 55
    d[IDX["LADDER_FREQ"]] = logfrac(800, 20, 12000)
    d[IDX["LADDER_RES"]] = 0.1
    d[IDX["MULTI_FREQ"]] = logfrac(8000, 20, 12000)
    d[IDX["MULTI_RES"]] = 0.1
    for pre in ("ENV1", "ENV2"):
        d[IDX[pre + "_A"]] = timefrac(0.01); d[IDX[pre + "_D"]] = timefrac(0.2)
        d[IDX[pre + "_S"]] = 0.5; d[IDX[pre + "_R"]] = timefrac(0.3)
        d[IDX[pre + "_DEST"]] = 0; d[IDX[pre + "_AMOUNT"]] = 1.0
    for pre in ("LFO1", "LFO2"):
        d[IDX[pre + "_RATE"]] = logfrac(1.0, 0.01, 100.0); d[IDX[pre + "_WAVE"]] = 0
        d[IDX[pre + "_DEST"]] = 0; d[IDX[pre + "_AMOUNT"]] = 0.5
    d[IDX["ASSIGN1_DEST"]] = 0; d[IDX["ASSIGN1_AMOUNT"]] = 1.0
    d[IDX["ASSIGN2_DEST"]] = 8; d[IDX["ASSIGN2_AMOUNT"]] = 1.0
    d[IDX["ASSIGN3_DEST"]] = 10; d[IDX["ASSIGN3_AMOUNT"]] = 1.0
    for n in ("LADDER_CV_AMOUNT", "MULTI_CV_AMOUNT", "DRIVE_CV_AMOUNT", "DELAY_CV_AMOUNT"):
        d[IDX[n]] = 1.0
    d[IDX["CHORUS_RATE"]] = logfrac(0.5, 0.05, 10.0); d[IDX["CHORUS_DEPTH"]] = 0.5
    d[IDX["CHORUS_MIX"]] = 0.5; d[IDX["CHORUS_SEND"]] = 0.0
    d[IDX["DELAY_TIME"]] = logfrac(0.3, 0.001, 2.0); d[IDX["DELAY_SYNC"]] = 0
    d[IDX["DELAY_FEEDBACK"]] = 0.35; d[IDX["DELAY_PINGPONG"]] = 0.5
    d[IDX["DELAY_MIX"]] = 0.3; d[IDX["DELAY_SEND"]] = 0.0
    d[IDX["REVERB_DECAY"]] = logfrac(2.5, 0.2, 10.0); d[IDX["REVERB_PREDELAY"]] = 0.1
    d[IDX["REVERB_TONE"]] = 0.7; d[IDX["REVERB_MIX"]] = 0.3; d[IDX["REVERB_SEND"]] = 0.0
    d[IDX["MAIN_LEVEL"]] = 1.0
    return d

def preset(name, mutate):
    d = defaults()
    mutate(d)
    params = [{"id": i, "value": float(d[i])} for i in range(55)]
    doc = {"plugin": "AmazerQuadFX", "model": "AmazerQuadFX", "version": "2.0.0", "params": params}
    outdir = pathlib.Path(__file__).resolve().parent.parent / "presets" / "AmazerQuadFX"
    outdir.mkdir(parents=True, exist_ok=True)
    (outdir / f"{name}.vcvpreset").write_text(json.dumps(doc, indent=1))
    print("wrote", name)

def set_(d, name, v): d[IDX[name]] = v

def sweep(d):
    set_(d, "LADDER_BYPASS", 0); set_(d, "MULTI_BYPASS", 0); set_(d, "DRIVE_BYPASS", 1)
    set_(d, "LADDER_RES", 0.55); set_(d, "MULTI_FREQ", logfrac(2500, 20, 12000))
    set_(d, "LFO1_RATE", logfrac(0.3, 0.01, 100.0)); set_(d, "LFO1_DEST", 0); set_(d, "LFO1_AMOUNT", 0.65)

def grit(d):
    set_(d, "DRIVE", 0.55); set_(d, "DRIVE_BYPASS", 0)
    set_(d, "LADDER_FREQ", logfrac(4500, 20, 12000)); set_(d, "LADDER_RES", 0.2)

def chorus_wash(d):
    set_(d, "CHORUS_SEND", 0.8); set_(d, "CHORUS_MIX", 0.6)
    set_(d, "CHORUS_RATE", logfrac(0.35, 0.05, 10.0)); set_(d, "CHORUS_DEPTH", 0.75)

def tempo_delay(d):
    set_(d, "DELAY_SEND", 0.8); set_(d, "DELAY_MIX", 0.45)
    set_(d, "DELAY_FEEDBACK", 0.5); set_(d, "DELAY_PINGPONG", 0.8)
    set_(d, "DELAY_SYNC", 3)  # 1/8 (selector)

def reverb_space(d):
    set_(d, "REVERB_SEND", 0.8); set_(d, "REVERB_MIX", 0.55)
    set_(d, "REVERB_DECAY", logfrac(4.5, 0.2, 10.0)); set_(d, "REVERB_PREDELAY", 0.25)
    set_(d, "REVERB_TONE", 0.55)

def combined(d):
    set_(d, "CHORUS_SEND", 0.35); set_(d, "CHORUS_MIX", 0.4)
    set_(d, "DELAY_SEND", 0.4); set_(d, "DELAY_MIX", 0.35); set_(d, "DELAY_TIME", logfrac(0.45, 0.001, 2.0))
    set_(d, "REVERB_SEND", 0.5); set_(d, "REVERB_MIX", 0.4)
    set_(d, "MULTI_FREQ", logfrac(6000, 20, 12000))

preset("Filter Sweep Insert", sweep)
preset("Drive Grit", grit)
preset("Chorus Wash", chorus_wash)
preset("Tempo Delay Throw", tempo_delay)
preset("Reverb Space", reverb_space)
preset("Combined Send", combined)
print("done")

#!/usr/bin/env python3
"""Panel audit for AmazerQuadFX: parse widget creation lines from the
C++ source; check bounds (720x380), pairwise overlap, strict (y,x)
creation order, counts, tokens, SVG labels, manifest version."""
import itertools, json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
cpp = (ROOT / "src" / "AmazerQuadFX.cpp").read_text()
svg = (ROOT / "res" / "AmazerQuadFX.svg").read_text()
fail = []
W, H = 720, 380

pat = re.compile(r"add(Param|Input|Output)\(create(?:Param|Input|Output)Centered<[^>]+>\(Vec\((\d+(?:\.\d*)?)f, (\d+(?:\.\d*)?)f\), module, AmazerQuadFX::(\w+)\)\)")
widgets = []
for kind, xs, ys, ident in pat.findall(cpp):
    x, y = float(xs), float(ys)
    r = 14 if kind == "Param" else 11
    widgets.append((ident, x, y, r, kind))

if len(widgets) != 74:
    fail.append(f"widget count {len(widgets)} != 74 (55 params + 17 inputs + 2 outputs)")

for lab, x, y, r, kind in widgets:
    if x - r < 0 or x + r > W or y - r < 0 or y + r > H:
        fail.append(f"OOB {lab} ({x},{y}) r{r}")
for a, b in itertools.combinations(widgets, 2):
    if abs(a[1] - b[1]) < a[3] + b[3] and abs(a[2] - b[2]) < a[3] + b[3]:
        fail.append(f"OVERLAP {a[0]} / {b[0]}")

keys = [(y, x) for _l, x, y, _r, _k in widgets]
if keys != sorted(keys):
    fail.append("creation order is not strict (y,x)")

for tok in ["LADDER_FREQ_PARAM", "MAIN_LEVEL_PARAM", "ASSIGN3_CV_INPUT", "MAIN_RIGHT_OUTPUT",
            "resetModulationDefaults", "randomizeModulation", "withHistoryFX",
            "Audio Left Input", "Delay Sync", "Reverb Pre-delay", "Assign CV 3"]:
    if tok not in cpp:
        fail.append(f"missing token {tok}")

for lab in ["Ladder Freq", "Main L", "Main R", "Env1 A", "PingPong", "Assign 3", "Audio L", "Clock"]:
    if lab not in svg:
        fail.append(f"SVG label missing {lab}")

man = json.loads((ROOT / "plugin.json").read_text())
if man.get("version") != "2.0.0" or man.get("slug") != "AmazerQuadFX":
    fail.append(f"manifest {man.get('slug')} {man.get('version')}")

if fail:
    print("AUDIT FAIL:")
    for f in fail:
        print(" -", f)
    sys.exit(1)
print(f"AUDIT CLEAN: {len(widgets)} widgets in {W}x{H}, bounds/overlaps/order/counts/tokens/labels OK")

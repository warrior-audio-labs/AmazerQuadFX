#!/usr/bin/env python3
"""Generate res/AmazerQuadFX.svg from frozen panel coordinates (720x380)."""
import pathlib

PX_W, PX_H = 720.0, 380.0
MM_W, MM_H = 243.8, 128.5
FX, FY = MM_W / PX_W, MM_H / PX_H

def text(x_px, y_px, s, size=2.2, anchor="middle", bold=False, fill="#d7dde2"):
    w = ' font-weight="bold"' if bold else ""
    return (f'<text x="{x_px * FX:.2f}" y="{y_px * FY:.2f}" font-family="Arial, sans-serif" '
            f'font-size="{size}" fill="{fill}" text-anchor="{anchor}"{w}>{s}</text>')

parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{MM_W}mm" height="{MM_H}mm" viewBox="0 0 {MM_W} {MM_H}">',
         f'<rect width="{MM_W}" height="{MM_H}" fill="#1f2630"/>',
         f'<rect x="0.3" y="0.3" width="{MM_W - 0.6:.1f}" height="{MM_H - 0.6:.1f}" fill="none" stroke="#4a5560"/>',
         text(PX_W / 2, 16, "AmazerQuad FX", size=4, bold=True, fill="#f0f0f0")]

rows = [
    (55, [(45, "Ladder Freq"), (97, "Lad Res"), (149, "Lad Byp"), (201, "Drive"), (253, "Drv Byp"),
          (305, "Multi Freq"), (357, "Multi Res"), (409, "Multi Mode"), (461, "Multi Byp")]),
    (110, [(45, "Env1 A"), (97, "D"), (149, "S"), (201, "R"), (253, "Dest"), (305, "Amt"),
           (357, "Env2 A"), (409, "D"), (461, "S"), (513, "R"), (565, "Dest"), (617, "Amt")]),
    (155, [(45, "LFO1 Rate"), (97, "Wave"), (149, "Dest"), (201, "Amt"),
           (253, "LFO2 Rate"), (305, "Wave"), (357, "Dest"), (409, "Amt"),
           (461, "As1 Dest"), (513, "Amt"), (565, "As2 Dest"), (617, "Amt")]),
    (195, [(45, "As3 Dest"), (97, "Amt"), (149, "Ladder CV"), (201, "Multi CV"), (253, "Drive CV"), (305, "Delay CV")]),
    (240, [(45, "Rate"), (97, "Depth"), (149, "Mix"), (201, "Send")]),
    (280, [(45, "Time"), (97, "Sync"), (149, "Feedbk"), (201, "PingPong"), (253, "Mix"), (305, "Send")]),
    (318, [(45, "Decay"), (97, "Pre-dly"), (149, "Tone"), (201, "Mix"), (253, "Send"), (305, "Main")]),
]

# Labels below each control row
for y, cols in rows:
    for x, lab in cols:
        parts.append(text(x, y + 22, lab, size=1.9))

# Main output labels (left of jacks)
parts.append(text(680, 34, "Main L", size=1.9))
parts.append(text(680, 72, "Main R", size=1.9))

# Jack row labels BELOW jacks (y ~372)
jacks = [(35, "Audio L"), (72, "Audio R"), (109, "Chor L"), (146, "Chor R"),
         (183, "Delay L"), (220, "Delay R"), (257, "Rev L"), (294, "Rev R"),
         (331, "Gate"), (368, "Clock"), (405, "Ladder CV"), (442, "Multi CV"),
         (479, "Drive CV"), (516, "Delay CV"), (553, "Assign 1"), (590, "Assign 2"), (627, "Assign 3")]
for x, lab in jacks:
    parts.append(text(x, 372, lab, size=1.7))

parts.append("</svg>")
out = pathlib.Path(__file__).resolve().parent.parent / "res" / "AmazerQuadFX.svg"
out.write_text("\n".join(parts) + "\n")
print("wrote", out)

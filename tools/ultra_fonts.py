"""Generate only the Inter glyphs needed for the Ultra dashboard."""
from pathlib import Path
import sys
from mkvlw import build, load

source = Path(sys.argv[1])
lines = ["#pragma once"]
for name, size, weight, chars in [
    ("U_DIGITS", 64, 900, "0123456789-"),
    ("W_TEMP", 45, 850, "0123456789-C"+chr(176)),
    ("W_TIME", 49, 850, "0123456789-:AMP"),
    ("U_FULL", 44, 900, "10"),
    ("U_LABEL", 18, 700, "5-hourWeekly "),
    ("U_TIMER", 22, 700, "0123456789dhm %Wek"),
    ("U_BRAND", 24, 740, "ChatGPT"),
    ("U_STATUS", 15, 600, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .<-:%/"),
]:
    font = load(source, size, weight)
    def width(s):
        return sum(round(font.getlength(c)) for c in s)
    if name == "W_TIME":
        advances = {c: round(font.getlength(c)) for c in chars}
        widest = max(sum(advances[c] for c in f"{h}:{m:02d}{period}") + 8
                     for h in range(1, 13) for m in range(60) for period in ("AM", "PM"))
        assert widest <= 224, widest
    if name == "U_DIGITS":
        assert max(width(str(n)) for n in range(100)) <= 92
    if name == "U_FULL":
        assert width("100") <= 94
    if name == "U_TIMER":
        # Match Classic's 96 px budget and its compact fallback in usageface.h.
        advances = {c: round(font.getlength(c)) for c in chars}
        for minute in range(7 * 24 * 60 + 1):
            hours = (minute + 59) // 60
            if minute >= 1440:
                label = f"{hours // 24}d {hours % 24}h"
            elif minute >= 60:
                label = f"{minute // 60}h {minute % 60}m"
            else:
                label = f"{minute}m"
            if sum(advances[c] for c in label) > 96:
                label = label.replace(" ", "")
            assert sum(advances[c] for c in label) <= 96, label
    if name == "U_LABEL":
        assert max(width("5-hour"), width("Weekly")) <= 96
    data = build(font, size, chars)
    lines.append("const uint8_t " + name + "[] PROGMEM = {" + ",".join(map(str, data)) + "};")
Path(sys.argv[2] if len(sys.argv) > 2 else "firmware/include/ultra_fonts.h").write_text("\n".join(lines) + "\n")

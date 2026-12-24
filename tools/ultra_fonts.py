"""Generate only the Inter glyphs needed for the Ultra dashboard."""
from pathlib import Path
import sys
from mkvlw import build, load

source = Path(sys.argv[1])
lines = ["#pragma once"]
for name, size, weight, chars in [
    ("U_DIGITS", 64, 900, "0123456789-"),
    ("U_FULL", 44, 900, "10"),
    ("U_LABEL", 18, 700, "5-hourWeekly "),
    ("U_TIMER", 22, 700, "0123456789dhm "),
    ("U_BRAND", 24, 740, "ChatGPT"),
    ("U_STATUS", 15, 600, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .<-"),
]:
    font = load(source, size, weight)
    def width(s):
        return sum(round(font.getlength(c)) for c in s)
    if name == "U_DIGITS":
        assert max(width(str(n)) for n in range(100)) <= 92
    if name == "U_FULL":
        assert width("100") <= 94
    if name == "U_TIMER":
        assert max(width(f"{h}h {m}m") for h in range(24) for m in range(60)) <= 96
        assert max(width(f"{d}d {h}h") for d in range(8) for h in range(24)) <= 96
    if name == "U_LABEL":
        assert max(width("5-hour"), width("Weekly")) <= 96
    data = build(font, size, chars)
    lines.append("const uint8_t " + name + "[] PROGMEM = {" + ",".join(map(str, data)) + "};")
Path("firmware/include/ultra_fonts.h").write_text("\n".join(lines) + "\n")

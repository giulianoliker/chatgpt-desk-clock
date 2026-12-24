"""Turn a transparent Blossom PNG into a compact 1-bit image."""
from pathlib import Path
import sys
from PIL import Image

source = Image.open(sys.argv[1]).convert("RGBA")
alpha = source.getchannel("A")
if alpha.getextrema() == (255, 255) or alpha.getbbox() is None:
    raise SystemExit("Expected a transparent logo PNG; image appears opaque or empty")
alpha.thumbnail((26, 26), Image.Resampling.LANCZOS)
canvas = Image.new("L", (32, 32))
canvas.paste(alpha, ((32 - alpha.width) // 2, (32 - alpha.height) // 2))
frames = []
for frame in range(1):
    image = canvas.rotate(-frame * 5, resample=Image.Resampling.BICUBIC)
    pixels = image.load()
    packed = []
    for y in range(32):
        for byte in range(4):
            value = 0
            for bit in range(8):
                if pixels[byte * 8 + bit, y] >= 100:
                    value |= 0x80 >> bit
            packed.append(value)
    frames.append("{" + ",".join(map(str, packed)) + "}")
Path("firmware/include/ultra_logo.h").write_text(
    "#pragma once\n#include <pgmspace.h>\nconst uint8_t ULTRA_LOGO[1][128] PROGMEM = {\n"
    + ",\n".join(frames) + "\n};\n")

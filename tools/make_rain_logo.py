#!/usr/bin/env python3
"""Jungle Breaker: SCREEN FX "AS LOGO": the start picture's sign, 32 x 32, 4 bits a pixel, into app/ui/common.c
(LOAF_PAL: black to the sign's yellow; LOAF_PX: 0 none). Usage: tools/make_rain_logo.py art/jungle_breaker_logo.png"""
import re, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageChops

im = Image.open(sys.argv[1]).convert("RGBA")
bg = Image.new("RGBA", im.size, "white")
im = Image.alpha_composite(bg, im).convert("RGB")
# the sign alone: what lies outside its triangle left out
mask = Image.new("L", im.size, 0)
d = ImageDraw.Draw(mask)
tri = [(468, 108), (500, 92), (532, 108), (962, 850), (962, 882), (925, 906), (75, 906), (38, 882), (38, 850)]
d.polygon(tri, fill=255)
box = (36, 92, 966, 908)
im, mask = im.crop(box), mask.crop(box)
h = round(32 * im.size[1] / im.size[0])
small = Image.new("RGB", im.size, "black")
small.paste(im, (0, 0), mask)
small = small.resize((32, h), Image.LANCZOS)
ms = mask.resize((32, h), Image.LANCZOS)
top = (32 - h) // 2
px = [0] * (32 * 32)
for y in range(h):
    for x in range(32):
        a = ms.getpixel((x, y))
        if a < 110:
            continue
        r, g, b = small.getpixel((x, y))
        lum = min(1.0, max(0.0, (r + g) / 2 / 235.0 * 255.0 / max(a, 1)))
        lum = min(1.0, max(0.0, (lum - 0.5) * 1.35 + 0.5))
        px[(y + top) * 32 + x] = 1 + round(lum * 14)
pal = []
for i in range(15):
    t = i / 14
    r, g, b = round(10 + t * (254 - 10)), round(10 + t * (210 - 10)), round(10 - t * 8)
    pal.append((r >> 3) << 11 | (g >> 2) << 5 | b >> 3)
rows = []
for y in range(32):
    rows.append("    " + " ".join("0x%02Xu," % (px[y * 32 + x] | px[y * 32 + x + 1] << 4) for x in range(0, 32, 2)))
p = Path(__file__).resolve().parent.parent / "app/ui/common.c"
s = p.read_text()
s = re.sub(r"static const uint16_t LOAF_PAL\[15\] = \{[^}]*\};",
           "static const uint16_t LOAF_PAL[15] = {%s};" % ", ".join("0x%04Xu" % v for v in pal), s)
s = re.sub(r"static const uint8_t LOAF_PX\[512\] = \{[^}]*\};",
           "static const uint8_t LOAF_PX[512] = {\n" + "\n".join(rows) + "\n};", s)
p.write_text(s)

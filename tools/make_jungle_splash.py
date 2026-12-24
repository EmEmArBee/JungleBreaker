#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Jungle Breaker's start-up and update pictures: art/jungle_breaker_logo.png -> app/splash_data.h and
app/loader/ldr_loaf.h, in 16 shades from black to the logo's yellow. Needs Pillow.

  tools/make_jungle_splash.py
"""
import re
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
YELLOW = (253, 208, 8)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

src = Image.open(ROOT / "art/jungle_breaker_logo.png").convert("RGBA")
src = src.crop(src.getchannel("A").point(lambda a: 255 if a > 40 else 0).getbbox())
flat = Image.new("RGBA", src.size, (0, 0, 0, 255))
flat.alpha_composite(src)
# brightness relative to the yellow: yellow and lighter -> 255, black -> 0; the median drops the finest specks
mark = flat.convert("L").point(lambda v: min(255, v * 255 // 200)).filter(ImageFilter.MedianFilter(3))


def fit(img, w, h):
    k = min(w / img.width, h / img.height)
    return img.resize((round(img.width * k), round(img.height * k)), Image.LANCZOS)


# the start-up picture: 196 x 228, the sign above, the name from row 164 (screen.c SPLASH_LOGO_ROW)
splash = Image.new("L", (196, 228), 0)
m = fit(mark, 196, 160)
splash.paste(m, ((196 - m.width) // 2, 1))
d = ImageDraw.Draw(splash)
for text, top in (("JUNGLE", 166), ("BREAKER", 197)):
    size = 40
    while True:
        f = ImageFont.truetype(FONT, size)
        l, t, r, b = d.textbbox((0, 0), text, font=f)
        if r - l <= 190 and b - t <= 27:
            break
        size -= 1
    d.text(((196 - (r - l)) // 2 - l, top - t), text, font=f, fill=255)

# the update screen: the sign alone, 150 rows high at most
update = fit(mark, 160, 140)

build = ROOT / "app/build"
build.mkdir(parents=True, exist_ok=True)


def header(img, out, name, extra):
    png = build / f"{name.lower()}.png"
    Image.merge("RGBA", (img, img, img, Image.new("L", img.size, 255))).save(png)
    subprocess.check_call([sys.executable, str(ROOT / "tools/make_egg.py"), str(png), str(out), "--name", name,
                           "--fit", f"{img.width}x{img.height}"] + extra)
    pal = []
    for i in range(16):
        r, g, b = (round(c * i / 15) for c in YELLOW)
        pal.append("0x%04Xu" % (((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)))
    text, n = re.subn(rf"({name}_PAL\[16\] = \{{)[^}}]*\}}", lambda x: x[1] + ", ".join(pal) + "}", out.read_text())
    assert n == 1
    text = text.replace("GLOUPI BREAKS:", "Jungle Breaker (tools/make_jungle_splash.py):")
    out.write_text(text)


header(splash, ROOT / "app/splash_data.h", "SPLASH", ["--ac"])
header(update, ROOT / "app/loader/ldr_loaf.h", "LDR_LOAF", [])

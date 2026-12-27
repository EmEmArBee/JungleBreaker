#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Jungle Breaker's web site: one page, the break loader (app/site/breaks.html, LOAF BREAKER's, from CHOPPAH's break
manager), in Jungle Breaker's look, with the breaks built into the firmware as its library.

  tools/jb_site.py OUTDIR            (.github/workflows/pages.yml)
"""
import re
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).parent))
import break_lib  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "app" / "site"

# ASFALTO, as on the FM-1: #FED202 road yellow, #8E8E8E grey, #DFFF18 acid, on asphalt
LOOK = """
:root { --bg: #18181a; --panel: #202023; --raise: #2a2a2e; --line: #3a3a3f; --fg: #f5f5f0; --dim: #a2a2a2;
  --faint: #8e8e8e; --amber: #fed202; --amber-soft: rgba(254, 210, 2, .10); --hot: #dfff18; --pad: #8e8e8e; }
.brk button { background: #2a2a2e; color: var(--hot); box-shadow: inset 0 -2px 0 #0d0d0e; }
.brk button:hover:not(:disabled) { background: #3a3a3f; }
.brk button.go, .brk button[aria-pressed="true"] { background: #fed202; color: #111; }
.brk button.go:hover:not(:disabled), .brk button[aria-pressed="true"]:hover:not(:disabled) { background: #dfff18; }
.brk button.warn { color: #ffb4a0; }
.jbtop { display: flex; align-items: center; gap: 14px; max-width: 1160px; margin: 0 auto; padding: 18px 20px;
  border-bottom: 4px solid #fed202; }
.jbtop img { width: 56px; height: 56px; }
.jbtop b { font: 800 30px/1 var(--f-display); letter-spacing: .05em; text-transform: uppercase; color: #fed202; }
.jbfoot { max-width: 1160px; margin: 50px auto 0; padding: 22px 20px; border-top: 1px solid var(--line);
  color: var(--faint); font: 400 14px/1.5 var(--f-body); }
.jbfoot a { color: var(--dim); }
"""
HEADER = '<header class="jbtop"><img src="logo.png" alt=""><b>Jungle Breaker</b></header>'
FOOT = ('<footer class="jbfoot">Jungle Breaker by drag0n · based on '
        '<a href="https://github.com/FLEXOR-R/loaf-breaker">LOAF BREAKER</a> by FLEXOR and '
        '<a href="https://github.com/profikid/fm1-break-choppah">CHOPPAH</a> by Laurens Profittlich · '
        '<a href="https://github.com/EmEmArBee/JungleBreaker">Source</a></footer>\n')
INTRO = """<div class="intro-lb"><div class="eyebrow">Sample loader</div><h1>Load your breaks</h1>
<p>Drop a loop, hear it chopped, and <b>send it to your FM-1</b>: up to eight of your own, after the built-in ones.
Sending needs the FM-1 plugged in by USB, in Chrome or Edge on a computer.</p></div>

"""


def swap(s, pattern, new):
    s, n = re.subn(pattern, lambda _: new, s, count=1, flags=re.S)
    if n != 1:
        raise SystemExit(f"jb_site: not found in breaks.html: {pattern}")
    return s


def main(outdir):
    out = Path(outdir) / "breaks"
    out.mkdir(parents=True, exist_ok=True)
    page = (SITE / "breaks.html").read_text(encoding="utf-8")
    page = swap(page, r'<div class="intro-lb">.*?(?=<section class="card" aria-labelledby="h-dev">)', INTRO)
    page = swap(page, r'<p class="sub">Every break of the project.*?</p>',
                '<p class="sub">The breaks built into the firmware, to hear as the FM-1 plays them.</p>')
    page = swap(page, r'<h2 id="h-lib">3\. The library</h2>', '<h2 id="h-lib">3. Built-in breaks</h2>')
    page = page.replace("LOAF BREAKER 0.9.32 or later", "Jungle Breaker").replace("LOAF BREAKER", "Jungle Breaker")
    css = (SITE / "site.css").read_text(encoding="utf-8")
    fonts = ('<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow+Condensed:wght@600;800'
             '&family=Barlow:wght@400;500;600&family=JetBrains+Mono:wght@400;500&display=swap">\n')
    page = swap(page, r"<style>/\*SITE_CSS\*/", fonts + "<style>" + css)
    page = swap(page, r"</style>", LOOK + "</style>")          # (last: over the page's own colours)
    page = swap(page, r"<!--HEADER-->", HEADER)
    page = swap(page, r"</body>", FOOT + "</body>")
    (out / "index.html").write_text(page, encoding="utf-8")
    Image.open(ROOT / "art" / "jungle_breaker_logo.png").convert("RGBA").resize((160, 160)).save(out / "logo.png")
    break_lib.main(out / "lib", built_only=True)
    # the site's front door: straight to the loader
    (Path(outdir) / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><title>Jungle Breaker</title>'
        '<meta http-equiv="refresh" content="0; url=breaks/"><a href="breaks/">Sample loader</a>\n', encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])

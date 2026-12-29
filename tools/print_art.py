#!/usr/bin/env python3
"""Build Collateral's print art pack: box (front & back), cartridge labels
(front & end), the 18x24 movie poster, and the 18x24 Four Incarnations
Selvage star-chart poster.

    python3 tools/print_art.py             # capture screens + compose + render PDFs/PNGs/thumbs
    python3 tools/print_art.py --screens   # only capture real cartridge screens into build/print/
    python3 tools/print_art.py --render    # only write HTML + render PDFs/PNGs/thumbs with Chrome

Outputs in downloads/:
  collateral-box.pdf, collateral-box-front.png, collateral-box-back.png
  collateral-label.pdf, collateral-label.png
  collateral-label-end.pdf, collateral-label-end.png
  collateral-poster.pdf, collateral-poster.png
  collateral-chart-poster.pdf, collateral-chart-poster.png

Web thumbnails in assets/:
  extra-box.jpg, extra-label.jpg, extra-poster.jpg, extra-chart-poster.jpg
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, "build", "print")
DOWN = os.path.join(ROOT, "downloads")
ART = os.path.join(ROOT, "art")
ASSETS = os.path.join(ROOT, "assets")
CHROME = os.environ.get(
    "CHROME",
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
)

# Authentic Stella NTSC 128-colour palette (hue 0..15 x luma 0..7, indexed by byte >> 1)
NTSC_RGB = [
    # 0x00 grey
    (0,0,0),(26,26,26),(57,57,57),(89,89,89),(124,124,124),(161,161,161),(200,200,200),(236,236,236),
    # 0x10 gold
    (65,32,0),(102,61,0),(141,94,0),(179,130,22),(212,167,56),(236,199,92),(250,225,130),(255,245,172),
    # 0x20 amber/orange
    (82,20,0),(124,48,0),(165,78,0),(202,112,24),(232,146,56),(248,178,94),(255,208,136),(255,234,178),
    # 0x30 red-orange
    (96,12,0),(140,36,0),(180,62,16),(214,94,44),(240,128,76),(252,162,114),(255,194,152),(255,224,190),
    # 0x40 red/crimson
    (102,0,18),(144,18,42),(184,42,66),(216,74,94),(238,108,124),(250,144,156),(255,180,188),(255,214,220),
    # 0x50 magenta
    (86,0,66),(124,18,104),(162,44,142),(194,76,176),(220,112,204),(238,148,224),(248,184,238),(255,216,248),
    # 0x60 purple
    (54,0,112),(84,22,150),(116,50,186),(148,82,216),(178,116,238),(206,152,248),(228,186,255),(244,218,255),
    # 0x70 indigo
    (22,0,128),(46,24,168),(74,54,204),(104,88,232),(136,122,248),(168,158,255),(198,190,255),(226,220,255),
    # 0x80 blue
    (0,12,126),(16,40,168),(40,72,204),(68,106,232),(100,140,248),(136,174,255),(172,204,255),(208,230,255),
    # 0x90 sky blue
    (0,30,104),(12,62,144),(34,94,182),(62,128,214),(94,162,236),(130,192,248),(168,218,255),(204,240,255),
    # 0xA0 cyan
    (0,46,72),(12,78,108),(34,112,146),(62,146,182),(94,180,212),(130,210,236),(168,232,248),(204,248,255),
    # 0xB0 teal
    (0,56,38),(14,88,68),(36,122,100),(64,156,134),(96,188,166),(132,216,196),(170,236,220),(206,250,238),
    # 0xC0 green
    (0,58,8),(20,90,28),(44,124,52),(74,158,82),(106,190,114),(142,218,148),(178,238,182),(212,250,214),
    # 0xD0 yellow-green
    (22,54,0),(50,86,8),(80,120,28),(114,154,56),(148,186,88),(182,214,124),(212,236,162),(236,250,200),
    # 0xE0 olive/ochre
    (46,44,0),(80,74,0),(116,108,16),(152,142,42),(186,174,74),(216,204,110),(238,228,150),(252,246,192),
    # 0xF0 warm amber
    (68,32,0),(106,60,0),(144,92,12),(182,126,36),(214,160,68),(238,194,106),(252,222,146),(255,242,188),
]


def ntsc(b):
    return NTSC_RGB[(b & 0xFE) >> 1]


def load_zone_of():
    path = os.path.join(ROOT, "rom", "build", "gen", "title_zone.inc")
    lines = [ln.split(";")[0] for ln in open(path)]
    nums = [int(x) for x in re.findall(r"\b\d+\b", "\n".join(lines))]
    assert len(nums) == 80, len(nums)
    return nums


def render_ram_pic(lab, zone_of=None, color_byte=0xCA):
    """Render RAM_PIC (96x80) at authentic 2600 aspect (112x160 -> 560x480)."""
    lit = lab.picture()
    zc = [lab.z("zc", i) for i in range(30)] if zone_of else None
    w, h = 112, 160
    im = Image.new("RGB", (w, h), (0, 0, 0))
    px = im.load()
    for row in range(80):
        cb = zc[zone_of[79 - row]] if zone_of else color_byte
        col = ntsc(cb)
        col_dim = tuple(max(0, int(c * 0.72)) for c in col)
        y = row * 2
        for x in range(96):
            if (x, row) in lit:
                px[x + 8, y] = col
                px[x + 8, y + 1] = col_dim
    return im.resize((w * 5, h * 3), Image.NEAREST)


def render_chart(lab):
    """Render the live Chart room (8x8 per-sector colours from RAM banks 1-2,
    white symbols from SYM0..11, and green 2-line HUD from RAM_PIC)."""
    sys.path.insert(0, os.path.join(ROOT, "rom", "tests"))
    from test_chart import rom_symbols  # noqa: E402

    sym = lab.sym
    ckc = [ntsc(lab.z("ckc0")), ntsc(lab.z("ckc1")), ntsc(lab.z("ckc2"))]
    op_map = {0x8D: 0, 0x8E: 1, 0x8C: 2}
    # Read 8x8 sector colour levels from the patched kernel in RAM banks 1 & 2
    grid = [[0] * 8 for _ in range(8)]
    for row in range(8):
        bank = 1 if row < 4 else 2
        off = (sym[f"CkBE{row & 3}"] - 0xF000) & 0x3FF
        ram = lab.m.e3ram[bank]
        for col in range(8):
            grid[row][col] = op_map.get(ram[off + col * 3], 0)

    syms = rom_symbols(lab)
    text_lit = lab.picture()
    w, h = 112, 160
    im = Image.new("RGB", (w, h), (0, 0, 0))
    px = im.load()
    # Map area: 8 sector rows, each 16 TV lines (alternating colour line & symbol line)
    for sr in range(8):
        for sc in range(8):
            bg = ckc[grid[sr][sc]]
            bg_sym = tuple(max(0, int(c * 0.28)) for c in bg)
            x0 = 8 + sc * 12
            y0 = sr * 16
            for line in range(16):
                c = bg if (line % 2 == 0) else bg_sym
                for dx in range(12):
                    px[x0 + dx, y0 + line] = c
    # Symbols: 96x56 (7 lines per sector, centered on the symbol lines)
    white = ntsc(0x0E)
    for sx, sy in syms:
        sr = sy // 7
        sl = sy % 7
        y = sr * 16 + sl * 2 + 1
        px[8 + sx, y] = white
        if y + 1 < 128:
            px[8 + sx, y + 1] = white
    # Text rows 64..79 in green
    green = ntsc(0xCA)
    green_dim = tuple(max(0, int(c * 0.72)) for c in green)
    for row in range(64, 80):
        y = row * 2
        for x in range(96):
            if (x, row) in text_lit:
                px[8 + x, y] = green
                px[8 + x, y + 1] = green_dim
    return im.resize((w * 5, h * 3), Image.NEAREST)


def capture_screens():
    """Drive the real downloads/collateral.bin ROM in labtest to capture crisp
    screens: Title, Port, Event Card, and all four Chart overlays."""
    sys.path.insert(0, ROOT)
    sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
    sys.path.insert(0, os.path.join(ROOT, "rom", "tools"))
    sys.path.insert(0, os.path.join(ROOT, "rom", "tests"))
    from labtest import Lab  # noqa: E402
    from test_chart import SYM, settle  # noqa: E402

    rom = os.path.join(DOWN, "collateral.bin")
    zone_of = load_zone_of()
    os.makedirs(OUT, exist_ok=True)

    # 1. Title screen
    lab = Lab(rom, SYM)
    for _ in range(45):
        lab.frame()
    render_ram_pic(lab, zone_of=zone_of).save(os.path.join(OUT, "shot-title.png"))
    print("print_art: captured shot-title.png")

    # 2. Start a game and advance a few turns so patrol, Sable, Wake, grain & a shortage exist
    lab.press(fire=True)
    for _ in range(400):
        lab.frame()
        if lab.z("room") == 1 and lab.z("clearing") == 0 and lab.z("over") == 0 and settle(lab, limit=1):
            break
    assert settle(lab)

    # Set up an iconic mid-game state on the live ROM so all 4 overlays shine:
    # Suppress random cards during setup hop, set 8 GRAIN aboard, Nobody's
    # short of GRAIN (+36), Patrol at C3, Sable at F4, Wake at E7, Lamps 0+1 lit
    LEDGER, HIST = 3, 4
    L_SHORT, L_PATROL, L_WAKE, L_SBSEC, L_EV = 0x1B, 0x24, 0x29, 0x2A, 0x74
    for k in range(5):
        lab.m.e3ram[LEDGER][L_EV + 3 + k] = 0xFF
    lab.m.ram[(lab.sym["goods"] & 0x7F) + 0] = 8     # 8 GRAIN aboard
    lab.m.ram[lab.sym["lamps"] & 0x7F] = 0b1011      # Lantern Row + CH + Last Lamp lit (lights blue relay zones!)
    for slot in range(16):
        base = slot * 64
        lab.m.e3ram[HIST][base + L_SHORT + 8] = 36   # good 0 (GRAIN) * 64 + 36
        lab.m.e3ram[HIST][base + L_PATROL] = 2 + 2 * 8    # C3
        lab.m.e3ram[HIST][base + L_WAKE] = 4 + 6 * 8      # E7
        lab.m.e3ram[HIST][base + L_SBSEC] = 5 + 3 * 8     # F4
    lab.m.e3ram[LEDGER][L_SHORT + 8] = 36
    lab.m.e3ram[LEDGER][L_PATROL] = 2 + 2 * 8
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 3            # patrol cooling
    lab.m.e3ram[LEDGER][L_WAKE] = 4 + 6 * 8
    lab.m.e3ram[LEDGER][L_SBSEC] = 5 + 3 * 8
    # Start 1 sector north of Plenty (F5) and fly south to F6 (Plenty, 2 sectors
    # from lit Last Lamp G7) so the Lamps overlay lights up wide blue relay zones!
    lab.m.ram[lab.sym["ship"] & 0x7F] = 5 + 4 * 8    # F5
    lab.m.ram[lab.sym["cursor"] & 0x7F] = 5 + 4 * 8
    lab.press("D")
    lab.press(fire=True)
    for _ in range(300):
        lab.frame()
        if (lab.z("room") == 1 and lab.z("tstage") == 0 and lab.z("nwork") == 0
                and settle(lab, limit=1)):
            break
    assert settle(lab)

    # Move cursor to a meaningful sector for each overlay and capture all 4 incarnations!
    def move_to(tx, ty):
        while True:
            c = lab.z("cursor")
            cx, cy = c & 7, c >> 3
            if (cx, cy) == (tx, ty):
                break
            if cx < tx:
                lab.press("R")
            elif cx > tx:
                lab.press("L")
            elif cy < ty:
                lab.press("D")
            else:
                lab.press("U")
        assert settle(lab)

    rpat = lab.z("rpat")
    pat_xy = (rpat & 7, rpat >> 3) if rpat != 0xFF else (2, 2)
    targets = [
        ("danger", pat_xy),   # exact patrol report sector -> "PATROL nT"
        ("news",   (6, 3)),   # G4 (Nobody's, news age)
        ("market", (6, 3)),   # G4 (Nobody's, live Grain shortage forecast!)
        ("lamps",  (1, 1)),   # B2 (Counting House -> "nT NOT mT" relay savings!)
    ]
    for i, (ov_name, (tx, ty)) in enumerate(targets):
        if i > 0:
            lab.press(select=True)
            for _ in range(120):
                lab.frame()
                if lab.z("nwork") == 0 and settle(lab, limit=1):
                    break
        # If cursor is already on (tx, ty) right after SELECT, nudge away and back
        # so the SELECT banner clears and Line 1 displays the live overlay fact!
        cur = lab.z("cursor")
        if (cur & 7, cur >> 3) == (tx, ty):
            lab.press("L" if tx > 0 else "R")
            assert settle(lab)
        move_to(tx, ty)
        # Ensure cursor blink is visible (frame & 16 == 0)
        for _ in range(32):
            if (lab.z("frame") & 16) == 0 and settle(lab, limit=1):
                break
            lab.frame()
        render_chart(lab).save(os.path.join(OUT, f"shot-ov-{ov_name}.png"))
        print(f"print_art: captured shot-ov-{ov_name}.png")

    # 3. Dock at Plenty (F6) for real Port screen (or Halfway)
    move_to(5, 5)
    lab.press(fire=True)   # dock at Plenty
    for _ in range(300):
        lab.frame()
        if (lab.z("room") == 2 and lab.z("clearing") == 0
                and lab.z("psel") != 0xFF and lab.z("plines") == 0 and lab.z("plines", 1) == 0):
            break
    render_ram_pic(lab).save(os.path.join(OUT, "shot-port.png"))
    print("print_art: captured shot-port.png")

    # 4. Trigger the iconic Fort Patience hail card (card 0) for real Event Card screen
    lab.m.e3ram[LEDGER][0x74 + 3 + 5] = 0   # L_EVCARD = 0 (fort-hail)
    lab.m.ram[lab.sym["nextroom"] & 0x7F] = 3
    for _ in range(250):
        lab.frame()
        if lab.z("room") == 3 and lab.z("clearing") == 0 and lab.z("cstep") == 32:
            break
    lab.press("L")   # highlight "THE WAR IS OVER"
    for _ in range(10):
        lab.frame()
    render_ram_pic(lab, zone_of=zone_of).save(os.path.join(OUT, "shot-card.png"))
    print("print_art: captured shot-card.png")


def prep_art():
    """Trim bottom 5% off limn paintings (removes model corner scribbles) and
    save clean JPEGs into build/print/ for HTML embedding."""
    for name in ("boxart", "posterart"):
        src = os.path.join(ART, name + ".png")
        im = Image.open(src).convert("RGB")
        im = im.crop((0, 0, im.width, round(im.height * 0.95)))
        im.save(os.path.join(OUT, name + ".jpg"), quality=94, optimize=True)


HEAD = """<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>{title}</title>
<link href="https://fonts.googleapis.com/css2?family=Anton&family=Barlow:wght@400;600;700&family=Barlow+Condensed:wght@600;700&display=swap" rel="stylesheet">
<style>
:root {{
  --ink: #070b12; --panel: #0d1420; --line: #1f2c40;
  --paper: #eef0e8; --dim: #9aa4b4;
  --red: #ce3628; --amber: #c48a1c; --green: #2c742c; --fresh: #78d2ec; --blue: #3468b0;
  --gold: #e6d250;
  --display: "Anton", Impact, Haettenschweiler, "Arial Narrow Bold", sans-serif;
  --cond: "Barlow Condensed", "Arial Narrow", sans-serif;
  --body: "Barlow", system-ui, -apple-system, sans-serif;
}}
* {{ box-sizing: border-box; margin: 0; padding: 0; }}
html, body {{ background: var(--ink); color: var(--paper); font-family: var(--body);
  -webkit-print-color-adjust: exact; print-color-adjust: exact; }}
@page {{ size: {w}in {h}in; margin: 0; }}
.page {{ width: {w}in; height: {h}in; position: relative; overflow: hidden; break-after: page; }}
.page:last-child {{ break-after: auto; }}
html[data-only] .page {{ display: none; }}
html[data-only="a"] .page:nth-of-type(1), html[data-only="b"] .page:nth-of-type(2) {{ display: block; }}
.bands {{ background: linear-gradient(var(--red) 0 20%, var(--amber) 0 40%, var(--green) 0 60%, var(--fresh) 0 80%, var(--blue) 0); }}
.pix {{ image-rendering: pixelated; display: block; background: #000; }}
h1, h2, h3 {{ font-family: var(--display); font-weight: 400; text-transform: uppercase; line-height: .9; }}
.over {{ font: 700 1em/1 var(--cond); letter-spacing: .3em; text-transform: uppercase; }}
{css}
</style>
<script>if (location.hash) document.documentElement.dataset.only = location.hash.slice(1);</script>
</head><body>
"""


def write_page(name, title, w, h, css, body):
    with open(os.path.join(OUT, name + ".html"), "w") as f:
        f.write(HEAD.format(title=title, w=w, h=h, css=css) + body + "\n</body></html>\n")


# ---- 1. Box (front and back, 5.625 x 7.5 in) ------------------------------

BOX_CSS = """
.page { font-size: 11px; }
.front { background: #000 url(boxart.jpg) center 62% / cover no-repeat; }
.front::before { content: ""; position: absolute; inset: 0;
  background: linear-gradient(180deg, rgba(7,11,18,.94) 0%, rgba(7,11,18,.68) 22%, rgba(7,11,18,0) 40%, rgba(7,11,18,0) 84%, rgba(7,11,18,.92) 100%); }
.front .brand { position: absolute; left: .3in; top: .24in; color: var(--paper); font-size: 10px; letter-spacing: .34em; }
.front .title { position: absolute; left: .3in; right: .3in; top: .46in; }
.front h1 { font-size: 98px; line-height: .88; letter-spacing: .01em; color: var(--paper); text-shadow: 0 5px 0 #000; }
.front .bands { height: .17in; margin: .12in 0 .1in; }
.front .sub { color: var(--gold); font-size: 11px; letter-spacing: .2em; text-shadow: 0 2px 4px #000; }
.burst { position: absolute; right: .18in; top: 2.38in; width: 1.5in; height: 1.5in; display: grid; place-items: center; text-align: center;
  background: var(--red); color: #fff; font: 400 18px/1.02 var(--display); text-transform: uppercase; transform: rotate(10deg);
  clip-path: polygon(50% 0%,61% 12%,75% 6%,79% 21%,94% 21%,91% 36%,100% 50%,91% 64%,94% 79%,79% 79%,75% 94%,61% 88%,50% 100%,39% 88%,25% 94%,21% 79%,6% 79%,9% 64%,0% 50%,9% 36%,6% 21%,21% 21%,25% 6%,39% 12%); }
.burst b { display: block; font-size: 34px; color: var(--gold); font-weight: 400; }
.front .foot { position: absolute; left: 0; right: 0; bottom: 0; background: rgba(7,11,18,.92); padding: .1in .3in;
  display: flex; justify-content: space-between; font: 700 10px/1.2 var(--cond); letter-spacing: .2em; text-transform: uppercase; }
.front .foot + .bands { position: absolute; left: 0; right: 0; bottom: .3in; height: .1in; margin: 0; }

.back { padding: .3in .32in; }
.back .bands.top { position: absolute; left: 0; right: 0; top: 0; height: .14in; }
.back h2 { font-size: 40px; margin-top: .14in; }
.back h2 span { color: var(--gold); }
.back .lede { font-size: 11.5px; line-height: 1.48; margin: .12in 0 .18in; color: var(--paper); }
.back .shots { display: grid; grid-template-columns: repeat(3, 1fr); gap: .1in; }
.back .shots img { width: 100%; border: 3px solid var(--paper); }
.back .shots figcaption { font: 700 8.5px/1.25 var(--cond); letter-spacing: .08em; text-transform: uppercase; color: var(--dim); padding-top: .04in; }
.back .grid { display: grid; grid-template-columns: 1fr 1fr; gap: .14in .18in; margin: .2in 0 .18in; }
.back .grid div { border-left: 5px solid var(--c); padding-left: .08in; }
.back .grid b { font: 400 16px/1.05 var(--display); color: var(--c); letter-spacing: .02em; text-transform: uppercase; display: block; }
.back .grid p { font-size: 10.2px; line-height: 1.35; color: var(--dim); margin-top: .03in; }
.back .how { font-size: 10.6px; line-height: 1.42; margin-bottom: .09in; }
.back .how b { color: var(--gold); }
.back .small { position: absolute; left: .32in; right: .32in; bottom: .26in; font-size: 7.4px; line-height: 1.4; color: var(--dim); border-top: 1px solid var(--line); padding-top: .07in; }
.back .small b { color: var(--paper); font: 400 13px/1 var(--display); letter-spacing: .03em; display: block; margin-bottom: .04in; }
"""


def make_box():
    body = """<div class="page front">
  <div class="brand over">Retroverse Studios</div>
  <div class="title">
    <h1>Collateral</h1>
    <div class="bands"></div>
    <div class="sub over">You owe the bank for the ship. The ship is the security.</div>
  </div>
  <div class="burst"><span><b>39</b>cards!<br>12 endings!</span></div>
  <div class="foot"><span>1 player &middot; joystick</span><span>For the Atari 2600</span><span>128K &middot; 3E</span></div>
  <div class="bands"></div>
</div>
<div class="page back">
  <div class="bands top"></div>
  <h2>Out here, <span>all news is old.</span></h2>
  <p class="lede">You captain <i>Collateral</i>, a small mortgaged freighter on the Selvage: sixty-four sectors
  at the edge of settled space. Nothing travels faster than a ship, including prices, job boards and patrol
  reports. Plot courses across the chart, read four overlays, keep four misfit crew aboard, and pay off the
  Ledger before turn 40 &mdash; or lose the ship.</p>
  <div class="shots">
    <figure><img class="pix" src="shot-ov-danger.png" alt=""><figcaption>64-sector chart &amp; overlays</figcaption></figure>
    <figure><img class="pix" src="shot-port.png" alt=""><figcaption>Trade, jobs &amp; upgrades</figcaption></figure>
    <figure><img class="pix" src="shot-card.png" alt=""><figcaption>39 event cards &amp; crew</figcaption></figure>
  </div>
  <div class="grid">
    <div style="--c:var(--red)"><b>The Squeeze</b><p>A 40-turn loan with interest, a patrol cutter on your tail, and rival Captain Ferro Sable racing you on the same board.</p></div>
    <div style="--c:var(--fresh)"><b>News at Ship Speed</b><p>Every price and report is as old as its distance. Relight dark Guild lamps to bring word across the chart in a single turn.</p></div>
    <div style="--c:var(--gold)"><b>Plot &amp; Trade</b><p>Nine ports, fading shortages and multi-sector course plotting that skirts the Choir nebula automatically.</p></div>
    <div style="--c:var(--green)"><b>Crew &amp; Consequences</b><p>Wren, Moss, Tonne and Pell remember your choices. Answers echo back turns later across 39 cards and 12 endings.</p></div>
  </div>
  <p class="how"><b>How to play.</b> Move the cursor with the stick and press fire to fly, plot a course or dock.
  SELECT steps through Danger, News Age, Market and Lamps overlays. Left difficulty switch toggles scanlines and flicker live.</p>
  <p class="how"><b>What you need.</b> An Atari 2600 and a joystick on a Harmony, UnoCart or PlusCart, or play in
  Stella or your browser. 128K, cartridge type 3E, pure 6507, Ship's Log restore codes included.</p>
  <div class="small"><b>collateral.retroverse.studio</b>
  &copy; 2026 Michael Borck &middot; Retroverse Studios. Code and ROM under MIT; artwork and writing under CC BY-NC-SA 4.0.
  Atari 2600 is a trademark of Atari Interactive, Inc. This game is an independent work, not made or endorsed by Atari.</div>
</div>"""
    write_page("box", "COLLATERAL: the box", 5.625, 7.5, BOX_CSS, body)


# ---- 2. Cartridge labels (front 3.65x3.0, end 3.0x0.65) -------------------

LABEL_CSS = """
.page.front { background: #000; }
.front .art { position: absolute; left: 0; right: 0; top: .76in; bottom: .48in; background: url(boxart.jpg) center 68% / cover no-repeat; }
.front .name { position: absolute; left: .24in; right: .24in; top: .19in; display: flex; align-items: baseline; justify-content: space-between; }
.front h1 { font-size: 40px; letter-spacing: .015em; color: var(--paper); }
.front .brand { font-size: 6.5px; letter-spacing: .3em; color: var(--gold); }
.front .bands { position: absolute; left: 0; right: 0; top: .64in; height: .12in; }
.front .foot { position: absolute; left: .24in; right: .24in; bottom: .2in; display: flex; justify-content: space-between;
  font: 700 7.2px/1 var(--cond); letter-spacing: .2em; text-transform: uppercase; color: var(--paper); }
.end { background: #000; }
.end .bands { position: absolute; left: 0; right: 0; top: 0; height: .1in; }
.end h1 { position: absolute; left: .2in; top: .21in; font-size: 25px; letter-spacing: .02em; }
.end .brand { position: absolute; right: .2in; top: .29in; font-size: 6.2px; letter-spacing: .3em; color: var(--gold); }
"""


def make_labels():
    front = """<div class="page front">
  <div class="name"><h1>Collateral</h1><span class="brand over">Retroverse Studios</span></div>
  <div class="bands"></div>
  <div class="art"></div>
  <div class="foot"><span>You owe the bank for the ship</span><span>128K &middot; 3E</span></div>
</div>"""
    write_page("label", "COLLATERAL: front label", 3.65, 3.0, LABEL_CSS, front)

    end = """<div class="page end">
  <div class="bands"></div>
  <h1>Collateral</h1><span class="brand over">Retroverse Studios</span>
</div>"""
    write_page("label-end", "COLLATERAL: end label", 3.0, 0.65, LABEL_CSS, end)


# ---- 3. Movie Poster (18 x 24 in): Painting + 4 Selvage Incarnations ------

POSTER_CSS = """
.page { background: var(--ink); font-size: 22px; }
.hero-art { position: absolute; left: 0; right: 0; top: .45in; height: 15.6in;
  background: url(posterart.jpg) center 44% / cover no-repeat; }
.hero-art::before { content: ""; position: absolute; inset: 0;
  background: linear-gradient(180deg,
    rgba(7,11,18,.96) 0%,
    rgba(7,11,18,.72) 17%,
    rgba(7,11,18,.08) 36%,
    rgba(7,11,18,0) 64%,
    rgba(7,11,18,.86) 88%,
    rgba(7,11,18,1) 100%); }
.top { position: relative; z-index: 2; height: .45in; }
.bottom { position: absolute; left: 0; right: 0; bottom: 0; height: .45in; z-index: 4; }
.head { position: relative; z-index: 3; padding: .42in .85in 0; text-align: center; }
.head .over { color: var(--gold); font-size: 26px; letter-spacing: .38em; }
.head h1 { font-size: 288px; line-height: .88; letter-spacing: .015em; margin-top: .12in;
  color: var(--paper); text-shadow: 0 12px 0 rgba(7,11,18,.92), 0 0 40px rgba(7,11,18,.8); }
.head .tag { font: 700 44px/1.1 var(--cond); letter-spacing: .16em; text-transform: uppercase;
  color: var(--gold); margin-top: .16in; text-shadow: 0 4px 12px #000; }

.strip-wrap { position: absolute; left: .75in; right: .75in; bottom: 2.38in; z-index: 3; }
.strip-title { display: flex; justify-content: space-between; align-items: baseline; margin-bottom: .18in; }
.strip-title .over { font-size: 24px; color: var(--fresh); letter-spacing: .34em; }
.strip-title .note { font: 600 22px/1 var(--cond); letter-spacing: .16em; text-transform: uppercase; color: var(--dim); }
.incarnations { display: grid; grid-template-columns: repeat(4, 1fr); gap: .26in; }
.inc { background: rgba(13,20,32,.92); border: 4px solid var(--c); padding: .14in; }
.inc img { width: 100%; aspect-ratio: 7 / 6; object-fit: contain; background: #000; border: 2px solid #1b2434; }
.inc .lbl { display: flex; justify-content: space-between; align-items: baseline; margin-top: .12in; }
.inc b { font: 400 36px/1 var(--display); color: var(--c); letter-spacing: .03em; }
.inc span { font: 700 18px/1 var(--cond); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); }
.inc p { font: 600 20px/1.25 var(--body); color: var(--paper); margin-top: .08in; }

.credits { position: absolute; left: .75in; right: .75in; bottom: .68in; z-index: 3; text-align: center;
  border-top: 2px solid var(--line); padding-top: .22in; }
.credits .cast { font: 700 24px/1.35 var(--cond); letter-spacing: .18em; text-transform: uppercase; color: var(--paper); }
.credits .cast i { font-style: normal; color: var(--dim); font-size: 18px; margin: 0 .06in; }
.credits .meta { font: 700 22px/1.4 var(--cond); letter-spacing: .24em; text-transform: uppercase; color: var(--dim); margin-top: .08in; }
.credits .meta b { color: var(--gold); }
"""


def make_movie_poster():
    cards = [
        ("var(--red)",   "DANGER",   "OVERLAY 01", "shot-ov-danger.png", "Patrol hunt zone &amp; Choir"),
        ("var(--fresh)", "NEWS AGE", "OVERLAY 02", "shot-ov-news.png",   "How old each sector's word is"),
        ("var(--gold)",  "MARKET",   "OVERLAY 03", "shot-ov-market.png", "Best buyers &amp; live shortages"),
        ("var(--blue)",  "LAMPS",    "OVERLAY 04", "shot-ov-lamps.png",  "Relay beacons &amp; turns saved"),
    ]
    inc_html = "".join(f"""
    <div class="inc" style="--c:{c}">
      <img class="pix" src="{img}" alt="">
      <div class="lbl"><b>{name}</b><span>{num}</span></div>
      <p>{desc}</p>
    </div>""" for c, name, num, img, desc in cards)

    body = f"""<div class="page">
  <div class="bands top"></div>
  <div class="hero-art"></div>
  <div class="head">
    <p class="over">Retroverse Studios presents &middot; an Atari 2600 strategy cartridge</p>
    <h1>Collateral</h1>
    <p class="tag">You owe the bank for the ship. The ship is the security.</p>
  </div>
  <div class="strip-wrap">
    <div class="strip-title">
      <span class="over">Four incarnations of the Selvage</span>
      <span class="note">64 sectors &middot; actual Atari 2600 display overlays</span>
    </div>
    <div class="incarnations">{inc_html}
    </div>
  </div>
  <div class="credits">
    <div class="cast"><i>STARRING</i> WREN <i>PILOT</i> &middot; MOSS <i>ENGINEER</i> &middot; TONNE <i>LOADER</i> &middot; PELL <i>PURSER</i> &middot; <i>AND</i> CAPT. FERRO SABLE</div>
    <div class="meta">OUT HERE, ALL NEWS IS OLD &middot; 40 TURNS &middot; 9 PORTS &middot; 39 CARDS &middot; 12 ENDINGS &middot; <b>COLLATERAL.RETROVERSE.STUDIO</b></div>
  </div>
  <div class="bands bottom"></div>
</div>"""
    write_page("poster", "COLLATERAL: movie poster", 18, 24, POSTER_CSS, body)


# ---- 4. Four Incarnations Star-Chart Poster (18 x 24 in, 2x2 Warhol grid) -

CHART_POSTER_CSS = """
.page { background: var(--ink); font-size: 22px; }
.top { height: .45in; }
.bottom { position: absolute; left: 0; right: 0; bottom: 0; height: .45in; }
.head { padding: .48in .85in .28in; display: flex; justify-content: space-between; align-items: end; border-bottom: 3px solid var(--line); }
.head .over { color: var(--gold); font-size: 24px; letter-spacing: .34em; }
.head h1 { font-size: 164px; line-height: .88; margin-top: .08in; }
.head .right { text-align: right; max-width: 6.4in; }
.head .right .shout { font: 700 38px/1.15 var(--cond); letter-spacing: .08em; text-transform: uppercase; color: var(--gold); }
.head .right p { font-size: 25px; line-height: 1.35; color: var(--dim); margin-top: .08in; }

.quad { display: grid; grid-template-columns: 1fr 1fr; grid-template-rows: 1fr 1fr; gap: .34in; padding: .34in .85in 0; height: 17.1in; }
.panel { background: var(--panel); border: 5px solid var(--c); padding: .22in .24in; display: flex; flex-direction: column; justify-content: space-between; }
.panel .ptop { display: flex; justify-content: space-between; align-items: baseline; }
.panel h2 { font-size: 56px; color: var(--c); letter-spacing: .02em; }
.panel .num { font: 700 22px/1 var(--cond); letter-spacing: .24em; text-transform: uppercase; color: var(--dim); }
.panel .mapwrap { position: relative; margin: .14in 0; background: #000; border: 3px solid var(--paper); padding: .08in; }
.panel img { width: 100%; aspect-ratio: 7 / 6; object-fit: contain; }
.panel .swatches { display: flex; gap: .24in; align-items: center; margin-top: .06in; }
.sw { display: flex; align-items: center; gap: .09in; font: 700 20px/1 var(--cond); letter-spacing: .12em; text-transform: uppercase; color: var(--paper); }
.sw i { display: inline-block; width: 24px; height: 24px; border: 2px solid var(--paper); background: var(--s); }

.ports { position: absolute; left: .85in; right: .85in; bottom: .72in; border-top: 3px solid var(--line); padding-top: .24in;
  display: grid; grid-template-columns: 1.45fr .55fr; gap: .4in; align-items: end; }
.plist { display: grid; grid-template-columns: repeat(3, 1fr); gap: .1in .28in; font: 600 21px/1.25 var(--cond); letter-spacing: .06em; text-transform: uppercase; }
.plist b { color: var(--gold); margin-right: .08in; }
.plist span { color: var(--dim); font-weight: 400; text-transform: none; margin-left: .06in; }
.pwho { text-align: right; }
.pwho .over { font-size: 20px; color: var(--fresh); letter-spacing: .24em; }
.pwho b { display: block; font: 400 46px/1.05 var(--display); color: var(--gold); letter-spacing: .02em; margin-top: .06in; }
.pwho p { font: 600 20px/1.2 var(--cond); letter-spacing: .14em; text-transform: uppercase; color: var(--dim); margin-top: .06in; }
"""


def make_chart_poster():
    panels = [
        ("var(--red)",   "I. Danger",   "SELECT 1 · PATROL &amp; CHOIR", "shot-ov-danger.png",
         [("#ce3628", "Last seen"), ("#c48a1c", "Hunt reach"), ("#2c742c", "Clear")]),
        ("var(--fresh)", "II. News Age", "SELECT 2 · LIGHT-CONE",        "shot-ov-news.png",
         [("#78d2ec", "0–2T fresh"), ("#3468b0", "3–6T old"), ("#162860", "7T+ stale")]),
        ("var(--gold)",  "III. Market",  "SELECT 3 · CARGO &amp; SHORTAGES", "shot-ov-market.png",
         [("#e6d250", "Top buyer"), ("#2c742c", "Buys hold"), ("#393939", "No buyer")]),
        ("var(--blue)",  "IV. Lamps",    "SELECT 4 · RELAY GUILD",       "shot-ov-lamps.png",
         [("#f0c85c", "Lit lamp"), ("#3468b0", "Relay reach"), ("#393939", "Dark / direct")]),
    ]
    p_html = ""
    for c, title, sub, img, swatches in panels:
        sw_html = "".join(f'<span class="sw"><i style="--s:{sc}"></i>{sl}</span>' for sc, sl in swatches)
        p_html += f"""
    <div class="panel" style="--c:{c}">
      <div class="ptop"><h2>{title}</h2><span class="num">{sub}</span></div>
      <div class="mapwrap"><img class="pix" src="{img}" alt=""></div>
      <div class="swatches">{sw_html}</div>
    </div>"""

    ports = [
        ("B2", "Counting House", "Bank"),
        ("D5", "Halfway", "Hub"),
        ("E1", "Lantern Row", "Lamps"),
        ("A7", "Fort Patience", "War"),
        ("F6", "Plenty", "Grain"),
        ("G6", "Thin Soup", "Ore"),
        ("C8", "Dry Well", "Ice"),
        ("H8", "Tonne's Yard", "Parts"),
        ("G4", "Nobody's", "Off-book"),
    ]
    ports_html = "".join(f"<div><b>{sec}</b>{name}<span>({tag})</span></div>" for sec, name, tag in ports)

    body = f"""<div class="page">
  <div class="bands top"></div>
  <div class="head">
    <div>
      <p class="over">The Selvage &middot; 64 Sectors &middot; A1 to H8</p>
      <h1>Collateral</h1>
    </div>
    <div class="right">
      <div class="shout">One quadrant. Four incarnations.</div>
      <p>Every sector on the Atari 2600 chart shifts colour under SELECT &mdash; revealing the patrol's reach, the age of news, live shortages, and the Lamp Guild's relays.</p>
    </div>
  </div>
  <div class="quad">{p_html}
  </div>
  <div class="ports">
    <div class="plist">{ports_html}</div>
    <div class="pwho">
      <span class="over">128K &middot; 3E Cartridge</span>
      <b>collateral.retroverse.studio</b>
      <p>Retroverse Studios &middot; Atari 2600</p>
    </div>
  </div>
  <div class="bands bottom"></div>
</div>"""
    write_page("chart-poster", "COLLATERAL: four incarnations of the Selvage", 18, 24, CHART_POSTER_CSS, body)


def chrome(out_file, *args):
    if os.path.exists(out_file):
        os.remove(out_file)
    with tempfile.TemporaryDirectory(prefix="chrome-print-") as tmpdir:
        try:
            res = subprocess.run(
                [CHROME, "--headless=new", "--hide-scrollbars", "--disable-gpu",
                 f"--user-data-dir={tmpdir}",
                 "--virtual-time-budget=6000", *args],
                capture_output=True,
                timeout=35,
            )
            rc = res.returncode
            err = res.stderr.decode("utf-8", "replace")
        except subprocess.TimeoutExpired as e:
            rc = -1
            err = (e.stderr or b"").decode("utf-8", "replace")
    if not (os.path.exists(out_file) and os.path.getsize(out_file) > 0):
        sys.stderr.write(err)
        raise RuntimeError(f"Chrome failed to write {out_file} (exit {rc})")


def render(name, w, h, dpi, pages=1):
    html = Path(os.path.join(OUT, name + ".html")).as_uri()
    pdf = os.path.join(DOWN, f"collateral-{name}.pdf")
    chrome(pdf, "--no-pdf-header-footer", f"--print-to-pdf={pdf}", html)
    made = [pdf]
    win_w = max(320, round(w * 96))
    win_h = max(160, round(h * 96))
    want_w, want_h = round(w * dpi), round(h * dpi)
    for n, part in zip(range(pages), "ab"):
        suffix = "" if pages == 1 else "-" + ("front", "back")[n]
        png = os.path.join(DOWN, f"collateral-{name}{suffix}.png")
        chrome(
            png,
            f"--window-size={win_w},{win_h}",
            f"--force-device-scale-factor={dpi / 96}",
            f"--screenshot={png}",
            html + (f"#{part}" if pages > 1 else ""),
        )
        im = Image.open(png)
        if im.size != (want_w, want_h):
            im.crop((0, 0, min(want_w, im.width), min(want_h, im.height))).save(png)
        made.append(png)
    for f in made:
        print(f"print_art: {os.path.relpath(f, ROOT)}, {os.path.getsize(f) // 1024}K")
    return made[1:]


def thumb(png, name, width=640):
    im = Image.open(png).convert("RGB")
    im = im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)
    im.save(os.path.join(ASSETS, name), quality=88, optimize=True)
    print(f"print_art: assets/{name}, {os.path.getsize(os.path.join(ASSETS, name)) // 1024}K")


def main():
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(DOWN, exist_ok=True)
    only_screens = "--screens" in sys.argv
    only_render = "--render" in sys.argv
    if not only_render:
        capture_screens()
        prep_art()
        make_box()
        make_labels()
        make_movie_poster()
        make_chart_poster()
    if only_screens:
        return
    if not os.path.exists(CHROME):
        sys.exit(f"Chrome not found at {CHROME}. Set $CHROME.")
    thumb(render("box", 5.625, 7.5, 300, pages=2)[0], "extra-box.jpg")
    thumb(render("label", 3.65, 3.0, 300)[0], "extra-label.jpg")
    render("label-end", 3.0, 0.65, 300)
    thumb(render("poster", 18, 24, 150)[0], "extra-poster.jpg")
    thumb(render("chart-poster", 18, 24, 150)[0], "extra-chart-poster.jpg")


if __name__ == "__main__":
    main()

"""Concept mock-ups of Collateral's screens, drawn at 2600 geometry.

    python3 tools/mock_screens.py docs/mocks/screens.png

Not kernel output. Each panel is what the eye should see on a CRT (or with
phosphor on), drawn on the 2600's grid: 160 colour clocks across, two TV
lines a picture row, a clock about 1.6 times as wide as a line is tall.
Colours are rough NTSC guesses. The font is the lab kit's 3 by 5.
"""
import importlib.util
import os
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
KIT_FONT = os.path.join(HERE, "..", "..", "atari-lab-kit", "tools", "make_font.py")
spec = importlib.util.spec_from_file_location("kitfont", KIT_FONT)
kitfont = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kitfont)
GLYPH = kitfont.G

SX, SY = 5, 3            # one clock -> 5 px, one TV line -> 3 px
X0 = 32                  # the 96-dot picture starts at clock 32, as in the kit
LINES = 160              # 80 rows of 2 lines

BLACK = (0, 0, 0)
WHITE = (236, 236, 236)
PALE = (214, 214, 170)
GREY = (120, 120, 120)
YELLOW = (230, 210, 80)

SAFE = (44, 116, 44)
CAUTION = (196, 138, 28)
DANGER = (206, 54, 40)
CHOIR = (150, 64, 176)

FRESH = (120, 210, 236)
OLD = (52, 104, 176)
STALE = (30, 44, 96)


class Screen:
    def __init__(self):
        self.px = [[BLACK] * 160 for _ in range(LINES)]

    def dot(self, x, line, c):
        if 0 <= x < 160 and 0 <= line < LINES:
            self.px[line][x] = c

    def text(self, row, col, s, c):
        """Lab kit text: 4-dot cells, 24 a line, 5 rows of 2 lines each."""
        for i, ch in enumerate(s.upper()):
            g = GLYPH.get(ch, GLYPH[" "])
            for r in range(5):
                for k in range(3):
                    if g[r][k] == "#":
                        x = X0 + (col + i) * 4 + k
                        for l in range(2):
                            self.dot(x, (row + r) * 2 + l, c)

    def image(self):
        im = Image.new("RGB", (160, LINES))
        im.putdata([c for line in self.px for c in line])
        im = im.crop((X0 - 8, 0, X0 + 96 + 8, LINES))
        return im.resize((im.width * SX, im.height * SY), Image.NEAREST)


# ------------------------------------------------------------------ the map
# 8 by 8 sectors, each 12 clocks wide and 16 lines (8 rows) tall: rows 0-63.
PLACES = {
    (1, 1): "port",     # The Counting House
    (3, 4): "port",     # Halfway
    (4, 0): "lamp", (5, 0): "lamp", (6, 0): "dark",   # Lantern Row
    (7, 0): "dark",     # Last Lamp
    (0, 6): "port",     # Fort Patience
    (5, 5): "port",     # Plenty
    (6, 5): "port",     # Thin Soup
    (2, 7): "port",     # Dry Well
    (7, 7): "port",     # Tonne's Yard
    (6, 3): "port",     # Nobody's
    (4, 6): "wake",     # The Wake
}
CHOIR_SECTORS = {(1, 3), (2, 3), (1, 4)}
SHIP, RIVAL = (2, 5), (5, 4)
PATROL_SEEN, PATROL_AGE = (5, 2), 3
CURSOR = (3, 4)

ICONS = {   # 9 wide, 7 tall, drawn on the symbol lines
    "port": [".........", "...###...", "..#...#..", "..#...#..", "..#...#..", "...###...", "........."],
    "lamp": ["....#....", "..#.#.#..", "...###...", ".#######.", "...###...", "..#.#.#..", "....#...."],
    "dark": [".........", ".........", "...#.#...", "....#....", "...#.#...", ".........", "........."],
    "wake": ["#...#....", "......#..", "..#......", ".....#..#", ".#.......", "....#..#.", "#........"],
    "ship": ["....#....", "...###...", "...###...", "..#####..", "..#####..", ".##.#.##.", ".#.....#."],
    "rival": ["....#....", "...#.#...", "..#...#..", ".#.....#.", "..#...#..", "...#.#...", "....#...."],
    "patrol": [".#.....#.", "..#...#..", "...#.#...", "....#....", "...#.#...", "..#...#..", ".#.....#."],
}


def dist(a, b):
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


def danger(s):
    if s in CHOIR_SECTORS:
        return CHOIR
    d = dist(s, PATROL_SEEN)
    if d <= 1:
        return DANGER       # where the patrol most likely is by now
    if d <= PATROL_AGE:
        return CAUTION      # where it could have got to since the report
    if PLACES.get(s) == "wake":
        return CAUTION
    return SAFE


def news_age(s):
    """Turns since you last heard from a sector: distance from the ship,
    except along the lit lamps of Lantern Row, which pass news in a turn."""
    age = dist(s, SHIP)
    lit = [k for k, v in PLACES.items() if v == "lamp"]
    age = min([age] + [1 + dist(s, k) for k in lit if dist(s, k) <= 1])
    if PLACES.get(s) == "dark":
        return STALE
    if age <= 2:
        return FRESH
    if age <= 5:
        return OLD
    return STALE


def chart(colour_of, label1, label2):
    """Each sector: a black grid line, then colour lines and symbol lines in
    turn. The colour lines are the 'colour zone' lines (the background
    colour changed 8 times across the line); the symbol lines are the
    96-dot picture with the background black."""
    s = Screen()
    for sy in range(8):
        for sx in range(8):
            sec = (sx, sy)
            c = colour_of(sec)
            icon = PLACES.get(sec)
            if sec == SHIP:
                icon = "ship"
            elif sec == RIVAL:
                icon = "rival"
            elif colour_of is danger and sec == PATROL_SEEN:
                icon = "patrol"
            for ln in range(1, 16):
                line = sy * 16 + ln
                for k in range(12):
                    x = X0 + sx * 12 + k
                    if ln % 2 == 1:
                        s.dot(x, line, c)          # colour zone line
                    elif icon and 1 <= k <= 9:
                        r = ln // 2 - 1            # symbol lines 2..14 -> icon rows 0..6
                        if ICONS[icon][r][k - 1] == "#":
                            s.dot(x, line, WHITE)
    # the cursor: a white box round one sector (the ball and missiles)
    cx, cy = CURSOR
    for k in range(-1, 13):
        s.dot(X0 + cx * 12 + k, cy * 16, WHITE)
        s.dot(X0 + cx * 12 + k, cy * 16 + 16, WHITE)
    for ln in range(0, 17):
        s.dot(X0 + cx * 12 - 1, cy * 16 + ln, WHITE)
        s.dot(X0 + cx * 12 + 12, cy * 16 + ln, WHITE)
    s.text(65, 0, label1, YELLOW)
    s.text(73, 0, label2, PALE)
    return s


# ------------------------------------------------------------------ the bridge
def bar(s, slot, label, value, c):
    row = slot * 6
    s.text(row, 0, label, c)
    for k in range(64):
        x = X0 + 24 + k
        for r in range(1, 4):
            on = k < value * 4 or (k % 2 == 0 and r == 2)
            if on:
                for l in range(2):
                    s.dot(x, (row + r) * 2 + l, c)


def bridge():
    s = Screen()
    bar(s, 0, "FUEL", 6, CAUTION)
    bar(s, 1, "HULL", 12, (90, 180, 90))
    bar(s, 2, "HOLD", 9, (90, 140, 220))
    bar(s, 3, "CRED", 3, YELLOW)
    s.text(30, 0, "PLENTY GRAIN 14  9 OLD", STALE)
    s.text(36, 0, "HALFWAY GRAIN 22 FRESH", FRESH)
    s.text(48, 0, "THE GRAIN PRICE YOU HAVE", PALE)
    s.text(54, 0, "IS NINE DAYS OLD. THE", PALE)
    s.text(60, 0, "BUYER KNOWS IT.", PALE)
    s.text(68, 0, "> SELL NOW", YELLOW)
    s.text(74, 0, "  WAIT", GREY)
    return s


# ------------------------------------------------------------------ flicker
def flicker_panel():
    """The same three lines of text, one frame each way, then as seen."""
    src = Screen()
    src.text(0, 0, "THE GRAIN PRICE YOU HAVE", PALE)
    src.text(6, 0, "IS NINE DAYS OLD. THE", PALE)
    src.text(12, 0, "BUYER KNOWS IT.", PALE)

    def frame(keep):
        s = Screen()
        for line in range(36):
            for x in range(X0, X0 + 96):
                col = (x - X0) // 8
                if keep(line, col):
                    s.px[line][x] = src.px[line][x]
        return s

    today = frame(lambda line, col: col % 2 == 0)
    trick = frame(lambda line, col: col % 2 == line % 2)
    seen = frame(lambda line, col: True)
    out = Screen()
    for i, s in enumerate((today, trick, seen)):
        for line in range(36):
            out.px[i * 50 + 4 + line] = s.px[line]
    return out


def main(path):
    panels = [
        ("CHART, danger overlay", "Patrol seen 3 turns ago: red where it likely is, amber where it could be",
         chart(danger, "DANGER    SELECT: NEXT", "C4 HALFWAY  PATROL 3 OLD").image()),
        ("CHART, news-age overlay", "Same map, same kernel, other colour table: bright = fresh news",
         chart(news_age, "NEWS AGE  SELECT: NEXT", "LAMPS LIT ON LANTERN ROW").image()),
        ("BRIDGE, 96 by 80 text", "Colour a row: gauges, and old news dimmer than fresh",
         bridge().image()),
        ("Flicker, one frame", "Top: today's kernel. Middle: line-interleaved. Bottom: as the eye sees both",
         flicker_panel().image()),
    ]
    pad, head = 24, 64
    w = panels[0][2].width
    h = panels[0][2].height
    page = Image.new("RGB", (pad + len(panels) * (w + pad), head + h + pad), (28, 28, 32))
    d = ImageDraw.Draw(page)
    try:
        f1 = ImageFont.load_default(size=20)
        f2 = ImageFont.load_default(size=13)
    except TypeError:
        f1 = f2 = ImageFont.load_default()
    for i, (title, sub, im) in enumerate(panels):
        x = pad + i * (w + pad)
        d.text((x, 10), title, fill=(240, 240, 240), font=f1)
        d.text((x, 38), sub, fill=(170, 170, 170), font=f2)
        page.paste(im, (x, head))
    page.save(path)
    print("wrote", path, page.size)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "screens.png")

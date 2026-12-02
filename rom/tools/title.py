"""The title screen's picture and its colours.

    python3 tools/title.py OUTDIR [--png FILE]

Writes OUTDIR/title_pic.inc, the top PIC_ROWS rows of the kit's 96 by 80
picture (the logo, the rule, the stars and the ship) as twelve 8-dot
columns, and OUTDIR/title_zone.inc, the zone of each row and each zone's
colour. The words are drawn by the ROM with the kit's font, not here.

Each row of the picture has one colour: its zone's. The title room keeps
the zones' colours in zero page, so it can light the chosen entry and run
a shine down the logo. ZoneOf is in the kernel's order, index 79 - row.
--png draws a rough preview, without the words.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import zones as Z  # noqa: E402

W, H = 96, 80

# The logo: 8 by 11 letters, 1 dot apart.
LETTERS = {
    "C": [" ###### ", "########", "###  ###", "###     ", "###     ", "###     ",
          "###     ", "###     ", "###  ###", "########", " ###### "],
    "O": [" ###### ", "########", "###  ###", "###  ###", "###  ###", "###  ###",
          "###  ###", "###  ###", "###  ###", "########", " ###### "],
    "L": ["###     ", "###     ", "###     ", "###     ", "###     ", "###     ",
          "###     ", "###     ", "###     ", "########", "########"],
    "A": [" ###### ", "########", "###  ###", "###  ###", "###  ###", "########",
          "########", "###  ###", "###  ###", "###  ###", "###  ###"],
    "T": ["########", "########", "  ####  ", "  ####  ", "  ####  ", "  ####  ",
          "  ####  ", "  ####  ", "  ####  ", "  ####  ", "  ####  "],
    "E": ["########", "########", "###     ", "###     ", "######  ", "######  ",
          "###     ", "###     ", "###     ", "########", "########"],
    "R": ["####### ", "########", "###  ###", "###  ###", "########", "####### ",
          "### ### ", "###  ###", "###  ###", "###  ###", "###  ###"],
}
LOGO = "COLLATERAL"
LOGO_TOP = 2
LOGO_H = 11
RULE_ROW = 14

# The ship, Collateral: a bulk freighter with a lit row of ports, its drive
# to the left. Rows from SHIP_TOP, dots from SHIP_LEFT.
SHIP = [
    "                                       ######        ",
    "                                     ##########      ",
    "                                    ### ## ## ###    ",
    "        ####                       ##############    ",
    "      ###########################################    ",
    "    ##                                         ##### ",
    "-- ### ##### ##### ##### ##### ##### ##### ##########",
    "--- ## ##### ##### ##### ##### ##### ##### ######### ",
    "---### ##### ##### ##### ##### ##### ##### ######    ",
    "--- ##                                         ##### ",
    "--   ############################################    ",
    "       #######        ############        #######    ",
    "         ###                                ###      ",
]
SHIP_TOP = 25
SHIP_LEFT = 21
SCENE = (17, 44)                # the stars' rows
PIC_ROWS = 45                   # rows 0-44 come from here

# The rows of words, drawn by the ROM: the tagline and the three entries.
TEXT_ROWS = (48, 57, 64, 73)

# Zones: 0-10 the logo's rows, 11 the rule, 12-15 the scene in four bands,
# 16 the tagline, 17 to 19 the three entries.
BANDS = [(17, 24), (25, 29), (30, 34), (35, 44)]
COLOURS = (
    [0x1E, 0x1E, 0x1C, 0x1A, 0x2A, 0x28, 0x38, 0x36, 0x46, 0x44, 0x44]   # gold to red
    + [0x86]                                  # the rule: the chart's blue
    + [0x0A, 0x0E, 0x2A, 0x08]                # stars, the bridge, the cargo, the keel and stars
    + [0xAC]                                  # the tagline: light blue
    + [0x08, 0x08, 0x08]                      # the entries; the room lights the chosen one
)


def picture():
    lit = set()
    x = (W - (len(LOGO) * 9 - 1)) // 2
    for ch in LOGO:
        for r, row in enumerate(LETTERS[ch]):
            for c, v in enumerate(row):
                if v == "#":
                    lit.add((x + c, LOGO_TOP + r))
        x += 9
    for c in range(W):
        lit.add((c, RULE_ROW))
    ship = set()
    for r, row in enumerate(SHIP):
        for c, v in enumerate(row):
            if v == "#" or (v == "-" and (c + r) % 2 == 0):
                ship.add((SHIP_LEFT + c, SHIP_TOP + r))
    lit |= ship
    rnd = random.Random(7)
    stars = 0
    while stars < 34:
        p = (rnd.randrange(W), rnd.randrange(SCENE[0], SCENE[1] + 1))
        near = any((p[0] + dx, p[1] + dy) in lit for dx in (-2, -1, 0, 1, 2) for dy in (-1, 0, 1))
        if not near:
            lit.add(p)
            stars += 1
    return lit


def old_zone_of_row(r):
    """The title's own zones, before the card shared ZoneOf (tools/zones.py).
    Kept to check that every lit row keeps its colour."""
    if LOGO_TOP <= r < LOGO_TOP + LOGO_H:
        return r - LOGO_TOP
    if r == RULE_ROW:
        return 11
    for i, (a, b) in enumerate(BANDS):
        if a <= r <= b:
            return 12 + i
    for i, t in enumerate(TEXT_ROWS):
        if t - 2 <= r <= t + 5:
            return 16 + i
    return 0                    # nothing lit in this row


def zone_of_row(r):
    return Z.ZONES[r]


# The shared zones the title's own were cut into, and what each was part
# of: they take that zone's colour. 20-24 are rows the title leaves blank.
SPLIT = {25: 12, 26: 12, 27: 16, 28: 18, 29: 19}
COLOURS = COLOURS + [0x00] * 5 + [COLOURS[SPLIT[z]] for z in range(25, 30)]
NZONES = len(COLOURS)
assert NZONES == Z.N


def check_zones(lit):
    """Every row the title lights, logo, scene or words, keeps its colour."""
    rows = {y for _, y in lit} | {t + k for t in TEXT_ROWS for k in range(5)}
    for r in rows:
        assert COLOURS[zone_of_row(r)] == COLOURS[old_zone_of_row(r)], r


def columns(lit):
    """Twelve columns, each PIC_ROWS bytes, byte j is row PIC_ROWS-1-j."""
    out = []
    for k in range(12):
        col = []
        for j in range(PIC_ROWS):
            r = PIC_ROWS - 1 - j
            b = 0
            for i in range(8):
                if (k * 8 + i, r) in lit:
                    b |= 0x80 >> i
            col.append(b)
        out.append(col)
    return out


def write(outdir):
    lit = picture()
    assert all(r < PIC_ROWS for _, r in lit)
    with open(os.path.join(outdir, "title_pic.inc"), "w") as f:
        f.write("; Made by tools/title.py: the title's picture, rows 0-%d.\n" % (PIC_ROWS - 1))
        f.write("TI_ROWS = %d\n" % PIC_ROWS)
        for k, col in enumerate(columns(lit)):
            f.write("TiCol%d\n" % k)
            for i in range(0, PIC_ROWS, 16):
                f.write("        .byte " + ",".join("$%02X" % b for b in col[i:i + 16]) + "\n")
        f.write("TiColLo .byte " + ",".join("<TiCol%d" % k for k in range(12)) + "\n")
        f.write("TiColHi .byte " + ",".join(">TiCol%d" % k for k in range(12)) + "\n")
        f.write("NZONES = %d\n" % NZONES)
        f.write("ZoneCol .byte " + ",".join("$%02X" % c for c in COLOURS) + "\n")
        f.write("TiRow   .byte " + ",".join(str(r) for r in TEXT_ROWS) + "\n")
    with open(os.path.join(outdir, "title_zone.inc"), "w") as f:
        Z.write(f)
    with open(os.path.join(outdir, "card_zone.inc"), "w") as f:
        Z.write_card(f)
    check_zones(lit)
    return lit


def preview(lit, path):
    from PIL import Image
    img = Image.new("RGB", (W, H), (0, 0, 0))
    for x, y in lit:
        img.putpixel((x, y), (230, 210, 80))
    img.resize((W * 6, H * 6), Image.NEAREST).save(path)


if __name__ == "__main__":
    lit = write(sys.argv[1])
    if "--png" in sys.argv:
        preview(lit, sys.argv[sys.argv.index("--png") + 1])

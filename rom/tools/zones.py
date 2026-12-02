"""The zones of the 96 by 80 picture, shared by the title and the card.

The kernel in the fixed slice (TitleKern) gives every row its zone's colour,
from ZoneOf (a row's zone) and zc (each zone's colour, in the room's zero
page). There is room in the fixed slice for one ZoneOf, so the title and the
card room share it: its zones are cut wherever either screen needs a new
colour, and each room sets the colours of the zones it uses.

    The title (tools/title.py)          The card (src/card.inc)
    rows 2-12   the logo, a zone a row  rows 0-23   four gauge bands of 6
    row  14     the rule                rows 24-49  the picture, 6 zones
    rows 17-44  the scene, 4 bands      rows 50-67  three lines of words
    rows 46-53  the tagline             rows 68-73  the left answer
    rows 55-78  the three entries       rows 74-79  the right answer

An ending has five lines from row 50, in the same zones.
"""

# The zone of each row, 0-79.
ZONES = ([0, 0, 0] + list(range(1, 11))     # rows 0-12
         + [20, 11, 21, 21, 25]              # 13-17
         + [26] * 6                          # 18-23
         + [12] + [13] * 5 + [14] * 5 + [15] * 10 + [22] + [27] * 4   # 24-49
         + [16] * 4 + [23] + [17] * 8        # 50-62
         + [18] * 5 + [28] * 2 + [24] + [29] * 3   # 63-73
         + [19] * 5 + [0])                   # 74-79
N = 30
assert len(ZONES) == 80 and max(ZONES) == N - 1 and len(set(ZONES)) == N

# The card's groups of zones: rows that always share a colour. Only the rows
# with dots in them count; a text line's sixth row is blank.
CARD_GROUPS = [
    ("BAND0", range(0, 6)),
    ("BAND1", range(6, 12)),
    ("BAND2", range(12, 18)),
    ("BAND3", range(18, 24)),
    ("PIC0", range(24, 25)),
    ("PIC1", range(25, 30)),
    ("PIC2", range(30, 35)),
    ("PIC3", range(35, 45)),
    ("PIC4", range(45, 46)),
    ("PIC5", range(46, 50)),
    ("WORDS", range(50, 55)),       # the first line's 5 lit rows: an ending's own line
    ("WORDS2", range(56, 67)),
    ("LEFT", range(68, 73)),
    ("RIGHT", range(74, 79)),
]
# The picture's colour bands, by row: what tools/pics.py colours.
PIC_BANDS = [r for name, r in CARD_GROUPS if name.startswith("PIC")]


def card_zones():
    """Each card group's zones, checked to be its own."""
    out, seen = [], {}
    for name, rows in CARD_GROUPS:
        zs = sorted({ZONES[r] for r in rows})
        for z in zs:
            assert z not in seen or seen[z] == name, f"zone {z} in {seen[z]} and {name}"
            seen[z] = name
        out.append((name, zs))
    return out


def write(f):
    """dasm source: ZoneOf for the kernel (index 79 - row), and the card's
    groups as lists of zones ending in $FF."""
    f.write("; Made by tools/zones.py: the zone of each row, by the kernel's index 79 - row.\n")
    f.write("ZoneOf\n")
    zs = [ZONES[79 - i] for i in range(80)]
    for i in range(0, 80, 16):
        f.write("        .byte " + ",".join(str(z) for z in zs[i:i + 16]) + "\n")


def write_card(f):
    f.write("; Made by tools/zones.py: the card's groups of zones, each ending in $FF.\n")
    f.write(f"N_ZONES = {N}\n")
    groups = card_zones()
    for i, (name, zs) in enumerate(groups):
        f.write(f"ZG_{name} = {i}\n")
        f.write(f"ZList{i} .byte " + ",".join(str(z) for z in zs) + ",$FF\n")
    f.write("ZGroupLo .byte " + ",".join(f"<ZList{i}" for i in range(len(groups))) + "\n")
    f.write("ZGroupHi .byte " + ",".join(f">ZList{i}" for i in range(len(groups))) + "\n")

"""The cartridge's font: the kit's, with the card's gauge glyphs.

    python3 tools/font.py OUT.inc

The kit draws characters in cells 4 dots wide, from five tables of 64 (ASCII
32 to 95), a nibble a row: three dots and a gap. A gauge's bar has no gaps,
so its glyphs use all four dots. They stand where characters no words use
were: tools/deck.py refuses a card that writes one.

    [  a full cell of bar: 2 points      ^  a trust pip
    \\  half a cell: 1 point              @  an empty pip (trust lost)
    ]  bar not filled: a dotted track
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "kit", "tools"))
from make_font import G as KIT  # noqa: E402

GAUGE = {
    "[": ["....", "####", "####", "####", "...."],
    "\\": ["....", "##..", "##..", "##..", "...."],
    "]": ["....", "....", "#...", "....", "...."],
    "^": [".#..", "###.", "###.", ".#..", "...."],
    "@": [".#..", "#.#.", "#.#.", ".#..", "...."],
}
SPARE = set(GAUGE)

# Every character's rows as 4 dots, '#' lit. The kit's have a blank fourth dot.
G4 = {ch: [r + "." for r in rows] for ch, rows in KIT.items()}
G4.update(GAUGE)

# The first three dots of each, as labtest's Lab.text reads a cell.
G = {ch: [r[:3] for r in rows] for ch, rows in G4.items()}
assert len({tuple(rows) for rows in G.values()}) == len(G), "two characters read alike"


def row_bits(r):
    return sum(1 << (3 - i) for i, ch in enumerate(r) if ch == "#")


def main(path):
    with open(path, "w") as f:
        f.write("; made by tools/font.py. Do not edit.\n")
        f.write("; Five tables of 64, one per row of the characters ASCII 32-95, a nibble each.\n")
        for r in range(5):
            f.write(f"FontR{r}\n")
            vals = [row_bits(G4[chr(code)][r]) for code in range(32, 96)]
            for i in range(0, 64, 16):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + 16]) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])

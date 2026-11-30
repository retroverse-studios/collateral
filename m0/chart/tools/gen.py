"""Data for test ROM 2: the chart's symbols and two overlays.

    python3 tools/gen.py OUTDIR

Writes OUTDIR/ck_sym_a.inc (rows 1-4 of the map, with labels SYM0-SYM11),
OUTDIR/ck_sym_b.inc (rows 5-8, the same layout without labels) and
OUTDIR/ck_over.inc (the two overlays' levels, 0-2, 64 bytes each).

The map and its symbols are the mock-up's (../../tools/mock_screens.py).
Each sector row has 7 symbol lines; a bank holds 4 sector rows, so 28 lines.
The kernel counts its index down, so index 27 is the top line of a bank.
Twelve arrays of 28 bytes, one for each 8-dot column; nine fit in one page
and the other three start the next, so no array crosses a page.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools"))
import mock_screens as M  # noqa: E402

LINES = 7


def dots():
    """The set of lit (dot, symbol line) for the whole map, 96 by 56."""
    lit = set()
    for sy in range(8):
        for sx in range(8):
            sec = (sx, sy)
            icon = M.PLACES.get(sec)
            if sec == M.SHIP:
                icon = "ship"
            elif sec == M.RIVAL:
                icon = "rival"
            elif sec == M.PATROL_SEEN:
                icon = "patrol"
            if not icon:
                continue
            for r, row in enumerate(M.ICONS[icon]):
                for k, ch in enumerate(row):
                    if ch == "#":
                        lit.add((sx * 12 + 1 + k, sy * LINES + r))
    return lit


def bank(lit, first_row, labels):
    out = []
    for col in range(12):
        if labels:
            out.append(f"SYM{col}")
        vals = []
        for i in range(28):
            line = first_row * LINES + (27 - i)
            b = 0
            for bit in range(8):
                if (col * 8 + bit, line) in lit:
                    b |= 0x80 >> bit
            vals.append(b)
        for j in range(0, 28, 14):
            out.append("        .byte " + ",".join(f"${v:02X}" for v in vals[j:j + 14]))
        if col == 8:
            out.append("        ds 4, 0                 ; to the next page")
    return "\n".join(out) + "\n"


def level_danger(s):
    c = M.danger(s)
    return {M.SAFE: 0, M.CAUTION: 1, M.CHOIR: 1, M.DANGER: 2}[c]


def level_news(s):
    c = M.news_age(s)
    return {M.FRESH: 0, M.OLD: 1, M.STALE: 2}[c]


def overlays():
    out = []
    for name, f in (("OvDanger", level_danger), ("OvNews", level_news)):
        out.append(f"{name}")
        for sy in range(8):
            out.append("        .byte " + ",".join(str(f((sx, sy))) for sx in range(8)))
    return "\n".join(out) + "\n"


def main(outdir):
    os.makedirs(outdir, exist_ok=True)
    lit = dots()
    head = "; made by tools/gen.py. Do not edit.\n"
    with open(os.path.join(outdir, "ck_sym_a.inc"), "w") as f:
        f.write(head + bank(lit, 0, True))
    with open(os.path.join(outdir, "ck_sym_b.inc"), "w") as f:
        f.write(head + bank(lit, 4, False))
    with open(os.path.join(outdir, "ck_over.inc"), "w") as f:
        f.write(head + overlays())


if __name__ == "__main__":
    main(sys.argv[1])

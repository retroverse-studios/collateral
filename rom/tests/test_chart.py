"""The chart's half of the tests: the map's symbols, read from the kernel's
RAM banks and drawn from the model. tests/test_game.py uses these; it is
the test to run.
"""
import argparse
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
from labtest import Lab, report      # noqa: E402
from font import G as FONT           # noqa: E402  (tools/font.py: the kit's and the gauge glyphs)
from model import game as GM         # noqa: E402
from model import places as P        # noqa: E402
import map as MAP                    # noqa: E402

ROM = os.path.join(HERE, "..", "build", "collateral.bin")
SYM = os.path.join(HERE, "..", "build", "collateral.sym")
LEVEL_OF_ROM = {0: 1, 1: 2, 2: 0}    # the ROM's NORMAL, HARD, EASY; the model's index
MSG = {k: i + 1 for i, (k, _) in enumerate(MAP.MESSAGES)}
MSG_TEXT = {i + 1: m for i, (_, m) in enumerate(MAP.MESSAGES)}


class M2Game(GM.Game):
    """The model as far as the ROM goes: all of it, since M6's Sable."""


def settle(lab, limit=400):
    """Frames until the room has drawn everything it owes."""
    for _ in range(limit):
        done = (lab.z("over") != 0xFF and lab.z("ckstep") >= 40 and lab.z("ldirty") == 0
                and not any(lab.z("pdirty", i) for i in range(4)))
        if done:
            return True
        lab.frame()
    return False


def sector_icon(g, s, rpat=None, rwake=None, rsable=None):
    if s == g.ship:
        return "ship"
    if s == rpat:
        return "patrol"
    if s == rsable:
        return "rival"
    if s in P.PORT_AT:
        return "port"
    if s in P.LAMPS:
        return "lamp" if g.lamps >> P.LAMPS.index(s) & 1 else "dark"
    if s == rwake:
        return "wake"
    return "blank"


def expected_symbols(g, cursor, blink):
    from model import news as N
    rp, rw, rs = N.report(g, "patrol"), N.report(g, "wake"), N.report(g, "sable")
    rpat, rwake = (rp[0] if rp else None), (rw[0] if rw else None)
    rsable = rs[0] if rs else None
    lit = set()
    for y in range(8):
        for x in range(8):
            rows = MAP.icon_rows(sector_icon(g, (x, y), rpat, rwake, rsable))
            if blink and cursor == (x, y):
                rows = ["".join("#" if "#" in (a, b) else "." for a, b in zip(r, c))
                        for r, c in zip(rows, MAP.CURSOR)]
            for r, row in enumerate(rows):
                for k, ch in enumerate(row):
                    if ch == "#":
                        lit.add((x * 12 + k, y * 7 + r))
    return lit


def rom_symbols(lab):
    lit = set()
    sym = lab.sym
    for bank, top in ((1, 0), (2, 28)):
        ram = lab.m.e3ram[bank]
        for c in range(12):
            base = (sym[f"SYM{c}"] - 0xF000) & 0x3FF
            for i in range(28):
                b = ram[base + i]
                line = top + 27 - i
                for bit in range(8):
                    if b & (0x80 >> bit):
                        lit.add((c * 8 + bit, line))
    return lit



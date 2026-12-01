"""The chart's tables, made from the model, so the two cannot disagree.

    python3 tools/map.py OUTDIR

Writes three files into OUTDIR:

  map_const.inc  equates only: the numbers of a new game, the icons, the messages
  map_chart.inc  for the chart's slice: what is in each sector, its colour
                 level, and the icons, already shifted for an even or odd column
  map_game.inc   for the game's slice: the loans, the Wake's starts, the
                 patrol's beat, and the words line 1 shows

A sector is 12 dots wide, so two sectors share three bytes of the 96-dot
picture: the even one has all of the first byte and the high half of the
second, the odd one the low half of the second and all of the third. An
icon is 9 dots wide and sits 1 dot in, as the mocks drew it. Each icon is
given as 7 lines of two bytes for each place, bottom line first, which is
the order the room writes them into the kernel's bank.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
from model import game as G       # noqa: E402
from model import places as P     # noqa: E402
import mock_screens as M          # noqa: E402

# Icons, in the order of the ICON_ constants below. The cursor is ORed over
# whatever is in the sector, so it is drawn as corners round the 12 by 7.
ICONS = ["blank", "port", "lamp", "dark", "ship", "cursor"]
CURSOR = ["##........##", "#..........#", "............", "............",
          "............", "#..........#", "##........##"]


MESSAGES = [
    ("REACH", "ONE SECTOR AT A TIME"),
    ("FUEL", "NOT ENOUGH FUEL"),
    ("PORT", "PORTS OPEN IN THE NEXT"),
    ("STRANDED", "STRANDED. FIRE: TITLE"),
    ("SEIZED", "SEIZED. FIRE: TITLE"),
]


def icon_rows(name):
    """7 rows of 12 dots for a sector, as strings."""
    if name == "cursor":
        return CURSOR
    if name == "blank":
        return ["." * 12] * 7
    return ["." + r + ".." for r in M.ICONS[name]]


def shifted(name, odd):
    """7 lines, bottom first, of (byte a, byte b) for an even or odd sector."""
    out = []
    for row in reversed(icon_rows(name)):
        bits = 0
        for k, ch in enumerate(row):
            if ch == "#":
                bits |= 1 << (11 - k)
        if odd:                         # dots 4-15 of a 16-dot pair of bytes
            out.append(((bits >> 8) & 0x0F, bits & 0xFF))
        else:                           # dots 0-11
            out.append((bits >> 4, (bits << 4) & 0xF0))
    return out


def names():
    """The words for line 1 after the sector's letter and number: one list
    of names, and for each sector the index of its name (0: none)."""
    words = [""]
    of = []
    for y in range(P.H):
        for x in range(P.W):
            n = P.name((x, y))[3:]
            if n not in words:
                words.append(n)
            of.append(words.index(n))
    return words, of


def beat_len():
    return len(P.PATROL_BEAT)


def main(outdir):
    os.makedirs(outdir, exist_ok=True)
    head = "; Made by tools/map.py from model/. Do not edit."
    const, chart, game = [head, ""], [head, ""], [head, ""]
    traded = sum(1 for g in range(P.N_GOODS) for i in range(P.N_PORTS) if P.BASE_PRICE[g][i])
    consts = {
        "FUEL_START": G.FUEL_START, "HULL_START": G.HULL_START,
        "CREDIT_START": G.CREDIT_START, "LOAN_TURNS": G.LOAN_TURNS,
        "CHOIR_FUEL": G.CHOIR_FUEL, "N_TRADED": traded,
        "INTEREST_EVERY": G.INTEREST_EVERY,
        "N_LAMPS": len(P.LAMPS), "N_WAKE": len(P.WAKE_STARTS), "BEAT_LEN": beat_len(),
        "START_SEC": P.PORTS[P.HALFWAY][1][1] * 8 + P.PORTS[P.HALFWAY][1][0],
    }
    for i, n in enumerate(ICONS):
        consts["ICON_" + n.upper()] = i
    for i, (k, m) in enumerate(MESSAGES):
        consts["MSG_" + k] = i + 1
    for k, v in consts.items():
        const.append(f"{k:14}= {v}")

    # The levels as the ROM orders them: NORMAL (0 at power on), HARD, EASY.
    loans = [G.LOANS[i] for i in (1, 2, 0)]
    game.append("; What is owed at the start, by the ROM's level: NORMAL, HARD, EASY")
    game.append("LoanLo  .byte " + ",".join(f"<{v}" for v in loans))
    game.append("LoanHi  .byte " + ",".join(f">{v}" for v in loans))
    game.append("; The Wake's possible starts and the patrol's beat, as sectors")
    game.append("WakeAt  .byte " + ",".join(str(y * 8 + x) for x, y in P.WAKE_STARTS))
    game.append("BeatAt  .byte " + ",".join(str(y * 8 + x) for x, y in P.PATROL_BEAT))
    words, of = names()
    game.append("; Line 1's name for each sector, after its letter and number")
    game.append("SecName")
    for y in range(P.H):
        game.append("        .byte " + ",".join(str(n) for n in of[y * 8:y * 8 + 8]))
    width = max(len(w) for w in words)
    assert width <= 21, width
    game.append(f"NAME_LEN = {width}")
    for i, w in enumerate(words):
        game.append(f"Name{i:<4} .byte \"{w.ljust(width)}\"")
    game.append("NameLo  .byte " + ",".join(f"<Name{i}" for i in range(len(words))))
    game.append("NameHi  .byte " + ",".join(f">Name{i}" for i in range(len(words))))
    game.append("; Line 1's messages, 24 characters each, numbered from 1 by MSG_")
    for i, (k, m) in enumerate(MESSAGES):
        assert len(m) <= 24, m
        game.append(f"Msg{i + 1:<5} .byte \"{m.ljust(24)}\"")
    game.append("MsgLo   .byte 0," + ",".join(f"<Msg{i + 1}" for i in range(len(MESSAGES))))
    game.append("MsgHi   .byte 0," + ",".join(f">Msg{i + 1}" for i in range(len(MESSAGES))))

    kind = []
    for y in range(P.H):
        for x in range(P.W):
            s = (x, y)
            k = 0
            if s in P.PORT_AT:
                k = 0x80 | P.PORT_AT[s]            # a port: bit 7, and its number
            elif s in P.LAMPS:
                k = 0x40 | P.LAMPS.index(s)        # a lamp: bit 6, and its number
            kind.append(k)
    chart.append("; Each sector, by y * 8 + x: $80 + port, $40 + lamp, or 0")
    chart.append("SecKind")
    for y in range(P.H):
        chart.append("        .byte " + ",".join(f"${k:02X}" for k in kind[y * 8:y * 8 + 8]))
    chart.append("; Each sector's colour level on the chart: the Choir is 1")
    chart.append("SecLevel")
    for y in range(P.H):
        chart.append("        .byte " + ",".join("1" if (x, y) in P.CHOIR else "0" for x in range(P.W)))
    chart.append("; The icons: for each, 14 bytes for an even sector (a, b by line,")
    chart.append("; bottom first) and then 14 for an odd one. IconOf gives each icon's start.")
    chart.append("Icons")
    for n in ICONS:
        for odd in (0, 1):
            flat = [v for ab in shifted(n, odd) for v in ab]
            chart.append("        .byte " + ",".join(f"${v:02X}" for v in flat)
                         + f"   ; {n}, {'odd' if odd else 'even'}")
    chart.append("IconOf  .byte " + ",".join(str(28 * i) for i in range(len(ICONS))))

    for name, lines in (("map_const.inc", const), ("map_chart.inc", chart), ("map_game.inc", game)):
        with open(os.path.join(outdir, name), "w") as f:
            f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])

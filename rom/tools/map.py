"""The chart's tables, made from the model, so the two cannot disagree.

    python3 tools/map.py OUTDIR

Writes four files into OUTDIR:

  map_const.inc  equates only: the model's numbers, the icons, the messages
  map_chart.inc  for the chart's slice: what is in each sector, its colour
                 level, and the icons, already shifted for an even or odd column
  map_rules.inc  for the rules' slice: the loans, the Wake's starts, the
                 patrol's beat, the ports and their prices, the coin's tables
  map_words.inc  for the words' slice: the names and messages
  map_port.inc   for the port room's slice: the prices and the ports' sectors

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
ICONS = ["blank", "port", "lamp", "dark", "ship", "cursor", "patrol", "wake", "rival"]
CURSOR = ["##........##", "#..........#", "............", "............",
          "............", "#..........#", "##........##"]


MESSAGES = [
    ("LOWFUEL", "STOPPED: LOW FUEL"),
    ("FUEL", "NOT ENOUGH FUEL"),
    ("OV0", "DANGER (SELECT: NEXT)"),
    ("OV1", "NEWS AGE (SELECT: NEXT)"),
    ("OV2", "MARKET:"),            # and the good: news.inc, NFact
    ("OV3", "LAMPS (SELECT: NEXT)"),
    ("PATROL", "PATROL FINED $50"),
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


ENDINGS = ["STRANDED", "SEIZED", "PAID", "BROKE UP",     # over = 1 + index
           "ALONE", "NOBODYS", "CLERK"]                 # and the cards' (tools/deck.py)


def rng_tables():
    """Eight steps of model/rng.py's register at once: the bits shifted out
    are the low byte's own, since the feedback ($B400) lands at bit 10 or
    above and moves down at most 7. So s' = (s >> 8) ^ T[s & $FF]."""
    t = []
    for b in range(256):
        v = 0
        for j in range(8):
            if b >> j & 1:
                v ^= 0xB400 >> (7 - j)
        t.append(v)
    return t


def table(out, label, values, per=16, fmt="{}"):
    out.append(label)
    for i in range(0, len(values), per):
        out.append("        .byte " + ",".join(fmt.format(v) for v in values[i:i + per]))


def main(outdir):
    os.makedirs(outdir, exist_ok=True)
    head = "; Made by tools/map.py from model/. Do not edit."
    const, chart, rules, words = [head, ""], [head, ""], [head, ""], [head, ""]
    consts = {
        "FUEL_START": G.FUEL_START, "HULL_START": G.HULL_START,
        "CREDIT_START": G.CREDIT_START, "LOAN_TURNS": G.LOAN_TURNS,
        "CHOIR_FUEL": G.CHOIR_FUEL, "CHOIR_HULL": G.CHOIR_HULL,
        "CHOIR_HULL_CHANCE": G.CHOIR_HULL_CHANCE,
        "LOW_FUEL_STOP": G.LOW_FUEL_STOP,
        "INTEREST_EVERY": G.INTEREST_EVERY, "WAKE_EVERY": G.WAKE_EVERY,
        "N_LAMPS": len(P.LAMPS), "N_WAKE": len(P.WAKE_STARTS), "BEAT_LEN": beat_len(),
        "N_PORTS": P.N_PORTS, "N_GOODS": P.N_GOODS,
        "COUNTING_HOUSE": P.COUNTING_HOUSE, "YARD": G.YARD,
        "CH_SEC": P.PORTS[P.COUNTING_HOUSE][1][1] * 8 + P.PORTS[P.COUNTING_HOUSE][1][0],
        "START_SEC": P.PORTS[P.HALFWAY][1][1] * 8 + P.PORTS[P.HALFWAY][1][0],
        "HOLD_MAX": G.HOLD_MAX, "FUEL_MAX": G.FUEL_MAX,
        "HOLD_UP": G.HOLD_UP, "HOLD_UP_PRICE": G.HOLD_UP_PRICE,
        "TANK_UP": G.TANK_UP, "TANK_UP_PRICE": G.TANK_UP_PRICE,
        "FUEL_PRICE": G.FUEL_PRICE, "REPAIR_PRICE": G.REPAIR_PRICE,
        "DRIFT_LIMIT": G.DRIFT_LIMIT, "TRADE_PUSH": G.TRADE_PUSH,
        "SHORT_CHANCE": G.SHORT_CHANCE, "SHORT_START": G.SHORT_START,
        "SHORT_FALL": G.SHORT_FALL, "SHORT_FILL": G.SHORT_FILL,
        "JOB_POST_CHANCE": G.JOB_POST_CHANCE, "JOB_PAY": G.JOB_PAY,
        "CREDIT_MAX": G.CREDIT_MAX, "HULL_MAX": G.HULL_MAX,
        "MAX_DELAY": G.MAX_DELAY, "FINE": G.FINE, "CHASE_TURNS": G.CHASE_TURNS, "COOL_TURNS": G.COOL_TURNS,
    }
    for i, n in enumerate(ICONS):
        consts["ICON_" + n.upper()] = i
    for i, (k, m) in enumerate(MESSAGES):
        consts["MSG_" + k] = i + 1
    for i, e in enumerate(ENDINGS):
        consts["END_" + e.replace(" ", "")] = i + 1
    for k, v in consts.items():
        const.append(f"{k:18}= {v}")

    # ---- the rules' slice
    # The coin's tables first, so they start on a page with no gap before.
    t = rng_tables()
    rules.append("; The coin: eight steps at once (see rng_tables in tools/map.py)")
    rules.append("        ALIGN 256")
    table(rules, "RngLo", [v & 0xFF for v in t], 16, "${:02X}")
    table(rules, "RngHi", [v >> 8 for v in t], 16, "${:02X}")
    loans = [G.LOANS[i] for i in (1, 2, 0)]     # the ROM's order: NORMAL, HARD, EASY
    rules.append("; What is owed at the start, by the ROM's level: NORMAL, HARD, EASY")
    rules.append("LoanLo  .byte " + ",".join(f"<{v}" for v in loans))
    rules.append("LoanHi  .byte " + ",".join(f">{v}" for v in loans))
    rules.append("; The Wake's possible starts and the patrol's beat, as sectors")
    rules.append("WakeAt  .byte " + ",".join(str(y * 8 + x) for x, y in P.WAKE_STARTS))
    rules.append("BeatAt  .byte " + ",".join(str(y * 8 + x) for x, y in P.PATROL_BEAT))
    rules.append("; Each port's sector, column and row")
    rules.append("PortSec .byte " + ",".join(str(p[1][1] * 8 + p[1][0]) for p in P.PORTS))
    rules.append("PortX   .byte " + ",".join(str(p[1][0]) for p in P.PORTS))
    rules.append("PortY   .byte " + ",".join(str(p[1][1]) for p in P.PORTS))
    rules.append("; By port * 3 + good: the base price (0: not traded), whether the")
    rules.append("; port sells it, and whether it can run short of it")
    table(rules, "BasePrice", [P.BASE_PRICE[g][i] for i in range(P.N_PORTS) for g in range(P.N_GOODS)], 9)
    table(rules, "Sells", [int((g, i) in P.SELLS) for i in range(P.N_PORTS) for g in range(P.N_GOODS)], 9)
    table(rules, "CanShort", [int(bool(G.can_be_short(i, g))) for i in range(P.N_PORTS) for g in range(P.N_GOODS)], 9)
    blocked = [int((x, y) in P.PORT_AT or (x, y) in P.LAMPS) for y in range(P.H) for x in range(P.W)]
    table(rules, "Blocked", blocked, 8)

    # ---- the words' slice
    names_, of = names()
    words.append("; Line 1's name for each sector, after its letter and number")
    table(words, "SecName", of, 8)
    width = max(len(w) for w in names_)
    assert width <= 21, width
    words.append(f"NAME_LEN = {width}")
    for i, w in enumerate(names_):
        words.append(f"Name{i:<4} .byte \"{w.ljust(width)}\"")
    words.append("NameLo  .byte " + ",".join(f"<Name{i}" for i in range(len(names_))))
    words.append("NameHi  .byte " + ",".join(f">Name{i}" for i in range(len(names_))))
    words.append("; Each port's name, 14 characters")
    for i, (n, _) in enumerate(P.PORTS):
        assert len(n) <= 14
        words.append(f"PName{i}  .byte \"{n.ljust(14)}\"")
    words.append("PNameLo .byte " + ",".join(f"<PName{i}" for i in range(P.N_PORTS)))
    words.append("PNameHi .byte " + ",".join(f">PName{i}" for i in range(P.N_PORTS)))
    words.append("; The goods' names, 6 characters")
    words.append("GoodName .byte " + ",".join(f'"{g.ljust(6)}"' for g in P.GOODS))
    words.append("; Line 1's messages, 24 characters each, numbered from 1 by MSG_")
    for i, (k, m) in enumerate(MESSAGES):
        assert len(m) <= 24, m
        words.append(f"Msg{i + 1:<5} .byte \"{m.ljust(24)}\"")
    words.append("MsgLo   .byte 0," + ",".join(f"<Msg{i + 1}" for i in range(len(MESSAGES))))
    words.append("MsgHi   .byte 0," + ",".join(f">Msg{i + 1}" for i in range(len(MESSAGES))))
    words.append("; The endings' words, 8 characters, by over - 1")
    words.append("EndWord .byte " + ",".join(f'"{e.ljust(8)}"' for e in ENDINGS))

    # ---- the chart's slice
    kind = []
    for y in range(P.H):
        for x in range(P.W):
            sec = (x, y)
            k = 0
            if sec in P.PORT_AT:
                k = 0x80 | P.PORT_AT[sec]          # a port: bit 7, and its number
            elif sec in P.LAMPS:
                k = 0x40 | P.LAMPS.index(sec)      # a lamp: bit 6, and its number
            kind.append(k)
    chart.append("; Each sector, by y * 8 + x: $80 + port, $40 + lamp, or 0")
    table(chart, "SecKind", kind, 8, "${:02X}")
    chart.append("; Each sector's colour level on the chart: the Choir is 1")
    table(chart, "SecLevel", [int((x, y) in P.CHOIR) for y in range(P.H) for x in range(P.W)], 8)
    # ---- the symbols' slice (src/syms.inc): its own copy of what is in each sector
    syms = [head, ""]
    table(syms, "SySecKind", kind, 8, "${:02X}")
    syms.append("; The icons: for each, 14 bytes for an even sector (a, b by line,")
    syms.append("; bottom first) and then 14 for an odd one. IconOf gives each icon's start.")
    syms.append("Icons")
    for n in ICONS:
        for odd in (0, 1):
            flat = [v for ab in shifted(n, odd) for v in ab]
            syms.append("        .byte " + ",".join(f"${v:02X}" for v in flat)
                        + f"   ; {n}, {'odd' if odd else 'even'}")
    syms.append("IconOf  .byte " + ",".join(str(28 * i) for i in range(len(ICONS))))

    # ---- the port's slice, and the words': their own copies of the prices
    port = [head, ""]
    base = [P.BASE_PRICE[g][i] for i in range(P.N_PORTS) for g in range(P.N_GOODS)]
    sells = [int((g, i) in P.SELLS) for i in range(P.N_PORTS) for g in range(P.N_GOODS)]
    table(port, "PBase", base, 9)
    table(port, "PSells", sells, 9)
    port.append("PSec    .byte " + ",".join(str(p[1][1] * 8 + p[1][0]) for p in P.PORTS))
    table(words, "WBase", base, 9)
    news = [head, ""]
    news.append("NBeatAt .byte " + ",".join(str(y * 8 + x) for x, y in P.PATROL_BEAT))
    news.append("NLampAt .byte " + ",".join(str(y * 8 + x) for x, y in P.LAMPS))
    news.append("NPortSec .byte " + ",".join(str(p[1][1] * 8 + p[1][0]) for p in P.PORTS))
    table(news, "NBase", base, 9)
    secs = [(x, y) for y in range(P.H) for x in range(P.W)]
    table(news, "NChoir", [int(s in P.CHOIR) for s in secs], 8)
    table(news, "NSecPort", [P.PORT_AT.get(s, 255) for s in secs], 8)
    table(news, "NSecLamp", [P.LAMPS.index(s) if s in P.LAMPS else 255 for s in secs], 8)

    auto = [head, ""]
    table(auto, "AuChoir", [int((x, y) in P.CHOIR) for y in range(P.H) for x in range(P.W)], 8)

    for name, lines in (("map_const.inc", const), ("map_chart.inc", chart), ("map_syms.inc", syms),
                        ("map_rules.inc", rules), ("map_words.inc", words),
                        ("map_port.inc", port), ("map_news.inc", news), ("map_auto.inc", auto)):
        with open(os.path.join(outdir, name), "w") as f:
            f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])

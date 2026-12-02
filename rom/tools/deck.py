"""The deck compiler: deck/deck.toml into the cartridge, and the proof that
every card can be shown and every ending reached (spec, "Events").

    python3 tools/deck.py OUTDIR            write the tables
    python3 tools/deck.py --check [GAMES]   play the model and prove the deck

The model reads the same file and compiles the same conditions and effects
(model/events.py); this packs them.

The events slice (src/events.inc) holds every card's kind and conditions:

    EvKind    a byte a card: bit 0 sure, bit 1 lead, bit 2 again
    EvCond    each card's conditions, (value, lo, hi) three bytes each, then $FF
    EvCondLo/Hi

The card slices hold the words, CARD_REC bytes a card, CARDS_PER a slice,
after a 16-byte routine every data slice starts with (CdGet):

    0        the picture
    1-72     three lines of 24
    73-96    the left answer's line, 97-120 the right's
    121-131  the left answer's effects, (op, argument) pairs, then $FF
    132-142  the right's

The endings slice: CdGet, then END_REC bytes an ending: its reason (END_),
the flags it needs, its picture (top bit: it needs word that Sable has paid
in full), then three lines of 24.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, ROOT)
sys.path.insert(0, HERE)
from model import events as E     # noqa: E402
import font as F                  # noqa: E402

CARD_REC = 144
STUB = 16
CARDS_PER = (2048 - STUB) // CARD_REC
END_REC = 3 + 72
MAX_EFFECTS = 5
SHOWN_BYTES = 5                  # bits for 40 cards, in the ledger
MAX_CARDS = SHOWN_BYTES * 8
# Why a game ended, as the cartridge numbers it (tools/map.py has the first four).
END_CODE = {"STRANDED": 1, "SEIZED": 2, "PAID": 3, "BROKE UP": 4,
            "ALONE": 5, "NOBODYS": 6, "CLERK": 7}
assert set(END_CODE) == set(E.REASONS)
import map as MAP_                # noqa: E402
assert all(END_CODE[r] == 1 + MAP_.ENDINGS.index(r) for r in END_CODE), "tools/map.py's ENDINGS"


def line(s):
    if len(s) > 24:
        raise E.DeckError(f"{s!r} is longer than 24")
    bad = set(s) & F.SPARE
    if bad:
        raise E.DeckError(f"{s!r}: {''.join(bad)} is a gauge glyph, not a letter")
    if any(not 32 <= ord(c) < 96 for c in s):
        raise E.DeckError(f"{s!r}: the font has capitals, digits and punctuation only")
    return s.ljust(24)


def lines(text, n, what):
    ls = E.wrap(text)
    if len(ls) > n:
        raise E.DeckError(f"{what}: more than {n} lines: {ls}")
    return [line(x) for x in ls + [""] * (n - len(ls))]


def answer_line(words, side):
    if len(words) > 22:
        raise E.DeckError(f"answer {words!r} is longer than 22")
    return line(("< " if side == 0 else "> ") + words)


def effect_bytes(effects, what):
    if len(effects) > MAX_EFFECTS:
        raise E.DeckError(f"{what}: more than {MAX_EFFECTS} effects")
    out = []
    for op, n in effects:
        if op == E.E_END:
            n = END_CODE[E.REASONS[n]]
        out += [op, n & 0xFF]
    return out + [0xFF] + [0] * (2 * MAX_EFFECTS - 2 * len(effects))


def card_records(deck, pics):
    recs = []
    for c in deck.cards:
        if c.pic not in pics:
            raise E.DeckError(f"card {c.id}: no picture {c.pic!r} (tools/pics.py)")
        r = [pics.index(c.pic)]
        for ln in lines(c.text, 3, c.id):
            r += [ord(ch) for ch in ln]
        for side in (0, 1):
            r += [ord(ch) for ch in answer_line(c.words[side], side)]
        for side in (0, 1):
            r += effect_bytes(c.effects[side], f"{c.id}'s answer {side}")
        r += [0] * (CARD_REC - len(r))
        assert len(r) == CARD_REC
        recs.append(r)
    return recs


def ending_records(deck, pics):
    recs = []
    for e in deck.endings:
        pic = e.pic if e.pic in pics else "ship"
        r = [END_CODE[e.reason], e.need, pics.index(pic) | (0x80 if e.sable else 0)]
        for ln in lines(e.text, 3, f"the ending for {e.reason}"):
            r += [ord(ch) for ch in ln]
        assert len(r) == END_REC
        recs.append(r)
    return recs


def stub(f):
    f.write("""; CdGet: ckcn bytes (1-24) from ckcsrc in this slice to ckcdst in zero
; page. Every data slice starts with it, so a room can FarCall it at $F000.
CdGet   ldy ckcn
        dey
.c      lda (ckcsrc),y
        sta (ckcdst),y
        dey
        bpl .c
        rts
        ds {pad}, 0
""".format(pad=STUB - 11))


def write(outdir):
    import pics as PICS
    deck = E.DECK
    if len(deck.cards) > MAX_CARDS:
        raise E.DeckError(f"{len(deck.cards)} cards: the ledger has room to mark {MAX_CARDS}")
    names = PICS.NAMES
    crecs = card_records(deck, names)
    erecs = ending_records(deck, names)
    n_slices = (len(crecs) + CARDS_PER - 1) // CARDS_PER
    with open(os.path.join(outdir, "deck_const.inc"), "w") as f:
        f.write("; Made by tools/deck.py from deck/deck.toml. Do not edit.\n")
        f.write(f"N_CARDS = {len(crecs)}\nN_ENDINGS = {len(erecs)}\nN_FLAGS = {len(deck.flags)}\n")
        f.write(f"CARD_REC = {CARD_REC}\nCARDS_PER = {CARDS_PER}\nCARD_SLICES = {n_slices}\n")
        f.write(f"END_REC = {END_REC}\nSHOWN_BYTES = {SHOWN_BYTES}\nCD_STUB = {STUB}\n")
        f.write(f"EVENT_CHANCE = {E.EVENT_CHANCE}\nTRUST_START = {E.TRUST_START}\n")
        for name in ("E_FUEL", "E_HULL", "E_CREDIT", "E_OWED", "E_GOOD", "E_TRUST", "E_LEAVE",
                     "E_SET", "E_CLEAR", "E_LIGHT", "E_NEXT", "E_END",
                     "E_PATROL", "E_SHORT", "E_SABLE", "LOG_FLAGS",
                     "V_FUEL", "V_HULL", "V_HOLD", "V_ROOM", "V_TURN", "V_GOOD", "V_CREDIT",
                     "V_OWED", "V_PORT", "V_DOCKED", "V_CHOIR", "V_WAKE", "V_LAMP", "V_JOBS",
                     "V_TRUST", "V_GONE", "V_FLAG", "V_SABLE"):
            f.write(f"{name} = {getattr(E, name)}\n")
        from model import places as P_
        for i, (x, y) in enumerate(P_.LAMPS):
            f.write(f"LAMP_SEC{i} = {y * 8 + x}\n")
        for i, fl in enumerate(deck.flags):
            f.write(f"; flag {i}: {fl}\n")
    with open(os.path.join(outdir, "deck_tables.inc"), "w") as f:
        from model import places as P
        import map as MAP
        f.write("; Made by tools/deck.py: the events slice's tables, from model/places.py.\n")
        t = MAP.rng_tables()
        f.write("        ALIGN 256\n")
        for label, vals in (("EvRngLo", [v & 0xFF for v in t]), ("EvRngHi", [v >> 8 for v in t])):
            f.write(label + "\n")
            for i in range(0, 256, 16):
                f.write("        .byte " + ",".join(f"${v:02X}" for v in vals[i:i + 16]) + "\n")
        sec = lambda q: q[1] * 8 + q[0]
        # Lists the events slice searches, smaller than a table a sector:
        # each port's sector; and the Choir's and the lamps' (0: the Choir,
        # else the lamp's bit)
        f.write("EvPortSec .byte " + ",".join(str(sec(q)) for _, q in P.PORTS) + "\n")
        spots = [(sec(q), 0) for q in sorted(P.CHOIR)] + [(sec(q), 1 << i) for i, q in enumerate(P.LAMPS)]
        f.write(f"N_SPOTS = {len(spots)}\n")
        f.write("EvSpotSec .byte " + ",".join(str(s) for s, _ in spots) + "\n")
        f.write("EvSpotWhat .byte " + ",".join(str(w) for _, w in spots) + "\n")
        base = [P.BASE_PRICE[g][i] for i in range(P.N_PORTS) for g in range(P.N_GOODS)]
        f.write("EvBase  .byte " + ",".join(str(v) for v in base) + "\n")
    with open(os.path.join(outdir, "deck_events.inc"), "w") as f:
        f.write("; Made by tools/deck.py: each card's kind and conditions.\n")
        f.write("EvKind  .byte " + ",".join(str(int(c.sure) | int(c.lead) << 1 | int(c.again) << 2)
                                           for c in deck.cards) + "\n")
        for c in deck.cards:
            b = [x for cond in c.conds for x in cond] + [0xFF]
            f.write(f"EvC{c.index} .byte " + ",".join(str(x) for x in b) + f"   ; {c.id}\n")
        f.write("EvCondLo .byte " + ",".join(f"<EvC{c.index}" for c in deck.cards) + "\n")
        f.write("EvCondHi .byte " + ",".join(f">EvC{c.index}" for c in deck.cards) + "\n")
    with open(os.path.join(outdir, "deck_cards.inc"), "w") as f:
        f.write("; Made by tools/deck.py: the cards' words and effects, a slice at a time.\n")
        for s in range(n_slices):
            f.write(f"        org (SL_CARDS + {s}) * $800\n        rorg $F000\n        SUBROUTINE\n")
            stub(f)
            for i in range(s * CARDS_PER, min(len(crecs), (s + 1) * CARDS_PER)):
                f.write(f"; card {i}: {deck.cards[i].id}\n")
                for k in range(0, CARD_REC, 24):
                    f.write("        .byte " + ",".join(str(x) for x in crecs[i][k:k + 24]) + "\n")
    with open(os.path.join(outdir, "deck_ends.inc"), "w") as f:
        f.write("; Made by tools/deck.py: the endings, after CdGet.\n")
        f.write("        SUBROUTINE\n")
        stub(f)
        for i, r in enumerate(erecs):
            f.write(f"; ending {i}: {deck.endings[i].reason} {deck.endings[i].when_src}\n")
            for k in range(0, END_REC, 33):
                f.write("        .byte " + ",".join(str(x) for x in r[k:k + 33]) + "\n")


# -------------------------------------------------------------- the proof
def check(games):
    import random
    from collections import Counter
    from model import game as G
    from model import places as P
    from model.players import Careful, Careless, Story, route

    class Reckless(Story):
        """Flies about the Choir and never mends the hull: the proof that a
        ship can break up."""
        def choose(self, g):
            a = self.pick(g)
            return a if a in g.legal() else ("wait",)

        def pick(self, g):
            if g.card is not None:
                tries = []
                for i in (0, 1):
                    c = g.clone()
                    c.act(("answer", i))
                    tries.append((c.hull, i))
                return ("answer", min(tries)[1])
            hw = P.PORTS[P.HALFWAY][1]
            if g.fuel < 6 or (g.docked and g.fuel < g.fuel_max):
                if g.ship == hw:
                    if not g.docked:
                        return ("dock",)
                    refuel = [a for a in g.legal() if a[0] == "refuel"]
                    return refuel[0] if refuel else ("fly", (2, 4))
                flies = [a for a in g.legal() if a[0] == "fly"]
                if not flies:
                    return ("wait",)
                return min(flies, key=lambda a: (G.dist(a[1], hw), g.fly_cost(a[1])))
            for t in sorted(P.CHOIR):
                if G.dist(t, g.ship) == 1 and g.fuel >= 2:
                    return ("fly", t)
            step, _ = route(g, (2, 3), avoid_danger=False)
            return ("fly", step) if ("fly", step) in g.legal() else ("wait",)

    deck = E.DECK

    def needs(c):
        return {deck.flags[v - E.V_FLAG] for v, lo, _ in c.conds
                if E.V_FLAG <= v < E.V_FLAG + E.MAX_FLAGS and lo == 1}

    def line_of(flags):
        """The cards a story line runs through to set these flags: those that
        set one, those whose conditions need such a flag (added as they are
        found), and the cards that lead to any of them. -> (cards, flags)."""
        flags, cards = set(flags), set()
        grew = True
        while grew:
            grew = False
            for c in deck.cards:
                sets = {deck.flags[n] for eff in c.effects for op, n in eff if op == E.E_SET}
                leads = {deck.cards[n].id for eff in c.effects for op, n in eff if op == E.E_NEXT}
                if c.id not in cards and (sets & flags or leads & cards):
                    cards.add(c.id)
                    flags |= needs(c)
                    grew = True
        return cards, flags

    lines = {}
    for e in deck.endings:              # each ending's story line
        cards, flags = line_of(set(e.when_src) - {"sable free"})
        if cards:                       # an ending that needs only Sable's news has no line
            lines["line:" + "+".join(e.when_src)] = (cards, flags)
    for c in deck.cards:                # and each card that needs a flag: what comes back
        if needs(c) and not any(c.id in v[0] for v in lines.values()):
            cards, flags = line_of(needs(c))
            lines["line:" + c.id] = (cards | {c.id}, flags)
    lines = [(k, lambda s, only=v[0], wants=v[1]: Story(s, curious=True, only=only, rich=900,
                                                      wants={deck.flags.index(f) for f in wants}))
             for k, v in lines.items()]
    players = lines + [("careful", Careful), ("careless", Careless),
               ("story", lambda s: Story(s)),
               ("unkind", lambda s: Story(s, unkind=True)),
               ("reckless", lambda s: Reckless(s))]
    shown, ends = Counter(), Counter()
    for name, mk in players:
        how = Counter()
        for seed in range(1, games + 1):
            g = G.Game(seed)
            p = mk(seed)
            n = 0
            while not g.over:
                g.act(p.choose(g))
                n += 1
                assert n < 5000, (name, seed)
            for a in g.log:
                if a[0] == "card":
                    shown[a[1]] += 1
            ends[deck.ending(g)[0]] += 1
            how[g.over] += 1
        print(f"  {name:10} " + ", ".join(f"{k} {v}" for k, v in how.most_common()))
    never = [c.id for c in deck.cards if not shown[c.id]]
    unreached = [f"{e.reason} {e.when_src}" for i, e in enumerate(deck.endings) if not ends[i]]
    print(f"  cards shown in {games * len(players)} games: "
          + ", ".join(f"{k} {v}" for k, v in sorted(shown.items(), key=lambda x: x[1])))
    print("  endings: " + ", ".join(f"{e.reason}{'+' + '+'.join(e.when_src) if e.when_src else ''} {ends[i]}"
                                    for i, e in enumerate(deck.endings)))
    ok = not never and not unreached
    if never:
        print("  NEVER SHOWN:", ", ".join(never))
    if unreached:
        print("  NEVER REACHED:", "; ".join(unreached))
    print("THE DECK IS PROVED" if ok else "THE DECK FAILS")
    return ok


if __name__ == "__main__":
    if sys.argv[1] == "--check":
        sys.exit(0 if check(int(sys.argv[2]) if len(sys.argv) > 2 else 500) else 1)
    write(sys.argv[1])

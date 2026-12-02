"""Event cards and endings (spec, "Events" and "Endings"; decisions 28).

The deck is `deck/deck.toml`. This file reads it, compiles each condition and
effect to the numbers the cartridge uses (rom/tools/deck.py packs these same
tuples), draws a card at the end of a turn, and applies an answer.

The draw, after the turn's endings are checked (`game.Game._end_turn`):

1. Go through the cards in the file's order. Skip a lead card, and a card
   already shown this game unless it may come `again`. Skip one whose
   conditions do not all hold.
2. The first sure card left is shown, and no coin is drawn.
3. Otherwise, if any pool card is left: 1 coin, true EVENT_CHANCE times in
   256, for whether one is shown; if it is, 1 more coin picks one of the n
   left, `below(n)`, counted in the file's order.

Every value a condition reads is a byte (`value`), so the cartridge can test
each condition with two compares.
"""

import os
import tomllib

from . import places as P

EVENT_CHANCE = 48              # tune: in 256, a turn with a pool card to show
TRUST_START, TRUST_MAX = 2, 3
CREW = ["WREN", "MOSS", "TONNE", "PELL"]        # fuel, hull, hold, credit
MAX_FLAGS = 16                 # 0-7 the story lines, which the ship's log and the
                               # endings keep; 8-15 what the world remembers
LOG_FLAGS = 8
MAX_CARDS = 64

DECK_PATH = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                         "deck", "deck.toml")

# The values conditions read. Each is a byte; the cartridge works them out
# the same way.
V_FUEL, V_HULL, V_HOLD, V_ROOM, V_TURN = 0, 1, 2, 3, 4
V_GOOD = 5                     # 5, 6, 7: grain, ore, parts aboard
V_CREDIT, V_OWED = 8, 9        # in 16s, 255 at most
V_PORT = 10                    # the port in the ship's sector, or 255
V_DOCKED, V_CHOIR, V_WAKE, V_LAMP, V_JOBS = 11, 12, 13, 14, 15
V_TRUST = 16                   # 16-19
V_GONE = 20                    # 20-23: 1 if gone
V_FLAG = 24                    # 24-39: 1 if set
V_SABLE = 40                   # 1 once word that Sable has paid in full has reached the ship
N_VALUES = 41

NAMED = {"fuel": V_FUEL, "hull": V_HULL, "hold": V_HOLD, "room": V_ROOM, "turn": V_TURN,
         "grain": V_GOOD, "ore": V_GOOD + 1, "parts": V_GOOD + 2, "jobs": V_JOBS}
SIXTEENS = {"credit": V_CREDIT, "owed": V_OWED}

# Effects: (op, argument), the argument a signed byte.
E_FUEL, E_HULL, E_CREDIT, E_OWED = 0, 1, 2, 3
E_GOOD = 4                     # 4, 5, 6
E_TRUST = 7                    # 7-10
E_LEAVE, E_SET, E_CLEAR, E_LIGHT, E_NEXT, E_END = 11, 12, 13, 14, 15, 16
# The world's (decisions 30): the patrol, a port's market, Sable's purse.
E_PATROL = 17                  # +N: the cutter hunts the ship N turns; -N: leaves it alone N
E_SHORT = 18                   # port * 4 + good: that port runs short of it, now
E_SABLE = 19                   # Sable's credit, in tens
PATROL_MOST = 15
GAUGE_STEP = 6                 # a gauge moves by -6 to +6 at most
TENS = 127                     # credit and owed: -1270 to +1270

# Why a game ended. The first four are the rules' own (game.ENDINGS).
REASONS = ["PAID", "SEIZED", "STRANDED", "BROKE UP", "ALONE", "NOBODYS", "CLERK"]


class DeckError(Exception):
    pass


def port_index(name):
    for i, (n, _) in enumerate(P.PORTS):
        if n == name:
            return i
    raise DeckError(f"no port called {name!r}")


def crew_index(name):
    name = name.upper()
    if name not in CREW:
        raise DeckError(f"no crew member called {name!r}")
    return CREW.index(name)


def span(s):
    a, _, b = s.partition("-")
    return int(a), int(b or a)


class Card:
    def __init__(self, index, d, flags):
        self.index = index
        self.id = d["id"]
        self.pic = d.get("pic", "ship")
        self.sure = d.get("sure", False)
        self.lead = d.get("lead", False)
        self.again = d.get("again", False)
        self.text = d["text"]
        self.when_src = d.get("when", [])
        self.answers_src = [d["left"], d["right"]]
        self.flags = flags
        self.conds = []
        for c in self.when_src:
            self.conds += compile_cond(c, flags)
        self.words = [a[0] for a in self.answers_src]
        self.effects = None     # compiled once every card's id is known

    def matches(self, g):
        return all(lo <= value(g, v) <= hi for v, lo, hi in self.conds)

    def __repr__(self):
        return f"Card({self.id})"


def flag_bit(name, flags):
    if name not in flags:
        if len(flags) == MAX_FLAGS:
            raise DeckError(f"more than {MAX_FLAGS} flags: {name!r}")
        flags.append(name)
    return flags.index(name)


def compile_cond(src, flags):
    w = src.split()
    k = w[0]
    if k == "docked":
        out = [(V_DOCKED, 1, 1)]
        if len(w) > 1:
            p = port_index(" ".join(w[1:]))
            out.append((V_PORT, p, p))
        return out
    if k == "at":
        p = port_index(" ".join(w[1:]))
        return [(V_PORT, p, p), (V_DOCKED, 0, 0)]
    if k == "space":
        return [(V_PORT, 255, 255)]
    if k == "choir":
        return [(V_CHOIR, 1, 1)]
    if k == "wake":
        return [(V_WAKE, 1, 1)]
    if k == "lamp":
        n = {"dark": 1, "lit": 2}[w[1]]
        return [(V_LAMP, n, n)]
    if k in NAMED:
        a, b = span(w[1])
        return [(NAMED[k], a, min(b, 255))]
    if k in SIXTEENS:
        a, b = span(w[1])
        return [(SIXTEENS[k], (a + 15) // 16, min(255, b // 16))]
    if k.upper() in CREW and len(w) == 2:
        a, b = span(w[1])
        return [(V_TRUST + crew_index(k), a, b)]
    if k in ("here", "gone"):
        n = int(k == "gone")
        return [(V_GONE + crew_index(w[1]), n, n)]
    if k == "sable":
        n = {"free": 1, "owes": 0}[w[1]]
        return [(V_SABLE, n, n)]
    if k == "not":
        return [(V_FLAG + flag_bit(w[1], flags), 0, 0)]
    if len(w) == 1:
        return [(V_FLAG + flag_bit(k, flags), 1, 1)]
    raise DeckError(f"what condition is {src!r}?")


def signed(s, limit, what):
    n = int(s)
    if not -limit <= n <= limit:
        raise DeckError(f"{what} {s}: the most is {limit}")
    return n


def compile_effect(src, flags, ids, reasons):
    w = src.split()
    k = w[0]
    if k in ("fuel", "hull"):
        return (E_FUEL if k == "fuel" else E_HULL, signed(w[1], GAUGE_STEP, k))
    if k in ("credit", "owed"):
        n = int(w[1])
        if n % 10:
            raise DeckError(f"{src}: credit and owed move in tens")
        return (E_CREDIT if k == "credit" else E_OWED, signed(n // 10, TENS, k))
    if k in ("grain", "ore", "parts"):
        return (E_GOOD + P.GOODS.index(k.upper()), signed(w[1], 24, k))
    if k.upper() in CREW:
        return (E_TRUST + crew_index(k), signed(w[1], TRUST_MAX, k))
    if k == "leave":
        return (E_LEAVE, crew_index(w[1]))
    if k in ("set", "clear"):
        return (E_SET if k == "set" else E_CLEAR, flag_bit(w[1], flags))
    if k == "patrol":
        n = signed(w[1], PATROL_MOST, k)
        if not n:
            raise DeckError(f"{src}: patrol +N or -N")
        return (E_PATROL, n)
    if k == "short":
        good = w[-1].upper()
        if good not in P.GOODS:
            raise DeckError(f"{src}: short PORT GOOD")
        p, gd = port_index(" ".join(w[1:-1])), P.GOODS.index(good)
        if not P.BASE_PRICE[gd][p] or (gd, p) in P.SELLS:     # as game.can_be_short
            raise DeckError(f"{src}: that port cannot run short of {good}")
        return (E_SHORT, p * 4 + gd)
    if k == "sable":
        n = int(w[1])
        if n % 10:
            raise DeckError(f"{src}: Sable's credit moves in tens")
        return (E_SABLE, signed(n // 10, TENS, k))
    if k == "light":
        return (E_LIGHT, 0)
    if k == "next":
        if w[1] not in ids:
            raise DeckError(f"next {w[1]}: no such card")
        return (E_NEXT, ids[w[1]])
    if k == "end":
        r = " ".join(w[1:])
        if r not in reasons:
            raise DeckError(f"end {r}: no ending has that reason")
        return (E_END, reasons.index(r))
    raise DeckError(f"what effect is {src!r}?")


class Ending:
    def __init__(self, d, flags):
        self.reason = d["reason"]
        if self.reason not in REASONS:
            raise DeckError(f"no reason {self.reason!r}")
        self.when_src = d.get("when", [])
        self.need = 0
        self.sable = "sable free" in self.when_src
        for f in self.when_src:
            if f == "sable free":
                continue
            if f not in flags:
                raise DeckError(f"ending for {self.reason}: flag {f!r} is never set")
            if flags.index(f) >= LOG_FLAGS:
                raise DeckError(f"ending for {self.reason}: flag {f!r} is not one of the first "
                                f"{LOG_FLAGS}, which the endings keep")
            self.need |= 1 << flags.index(f)
        self.text = d["text"]
        self.pic = d.get("pic", "ship")


class Deck:
    def __init__(self, path=DECK_PATH):
        with open(path, "rb") as f:
            d = tomllib.load(f)
        self.flags = list(d.get("story", []))
        if len(self.flags) > LOG_FLAGS:
            raise DeckError(f"more than {LOG_FLAGS} story flags")
        self.cards = [Card(i, c, self.flags) for i, c in enumerate(d["card"])]
        if len(self.cards) > MAX_CARDS:
            raise DeckError(f"{len(self.cards)} cards: the most is {MAX_CARDS}")
        ids = {}
        for c in self.cards:
            if c.id in ids:
                raise DeckError(f"two cards called {c.id}")
            ids[c.id] = c.index
        self.ids = ids
        for c in self.cards:
            c.effects = [[compile_effect(e, self.flags, ids, REASONS) for e in a[1:]]
                         for a in c.answers_src]
        self.endings = [Ending(e, self.flags) for e in d["ending"]]
        for r in REASONS:
            if not any(e.reason == r and not e.need for e in self.endings):
                raise DeckError(f"no ending for {r} that needs no flags")

    def card(self, ident):
        return self.cards[self.ids[ident]]

    def ending(self, g):
        """The ending shown: the first for the reason whose flags are set."""
        for i, e in enumerate(self.endings):
            if e.reason == g.over and e.need & g.flags == e.need and (not e.sable or sable_heard(g)):
                return i, e
        raise DeckError(f"no ending for {g.over}")


DECK = Deck()


def value(g, v):
    """What a condition reads, as the cartridge works it out."""
    if v == V_FUEL:
        return g.fuel
    if v == V_HULL:
        return g.hull
    if v == V_HOLD:
        return g.hold_used()
    if v == V_ROOM:
        return g.room()
    if v == V_TURN:
        return g.turn
    if V_GOOD <= v < V_GOOD + 3:
        return g.goods[v - V_GOOD]
    if v == V_CREDIT:
        return min(255, g.credit >> 4)
    if v == V_OWED:
        return min(255, g.owed >> 4)
    if v == V_PORT:
        p = g.port_here()
        return 255 if p is None else p
    if v == V_DOCKED:
        return int(g.docked)
    if v == V_CHOIR:
        return int(g.ship in P.CHOIR)
    if v == V_WAKE:
        return int(g.ship == g.wake)
    if v == V_LAMP:
        if g.ship not in P.LAMPS:
            return 0
        return 2 if g.lamps >> P.LAMPS.index(g.ship) & 1 else 1
    if v == V_JOBS:
        return len(g.cargo_jobs)
    if V_TRUST <= v < V_TRUST + 4:
        return g.trust[v - V_TRUST]
    if V_GONE <= v < V_GONE + 4:
        return g.gone >> (v - V_GONE) & 1
    if V_FLAG <= v < V_FLAG + MAX_FLAGS:
        return g.flags >> (v - V_FLAG) & 1
    if v == V_SABLE:
        return sable_heard(g)
    raise ValueError(v)


def sable_heard(g):
    """1 if the Counting House's news, as old as it reaches the ship, has
    Sable paid in full (the history keeps whether Sable owes anything)."""
    from . import news as N
    snap, _ = N.seen(g, P.PORTS[P.COUNTING_HOUSE][1])
    return int(snap.sable_free)


def draw(g):
    """The card shown at the end of a turn, or None (the draw above)."""
    pool = []
    for c in DECK.cards:
        if c.lead or (not c.again and g.shown >> c.index & 1):
            continue
        if not c.matches(g):
            continue
        if c.sure:
            return c.index
        pool.append(c.index)
    if pool and g.rng.chance(EVENT_CHANCE):
        return pool[g.rng.below(len(pool))]
    return None


def apply(g, effects):
    """An answer's effects, in order. Returns the next card's index or None."""
    from . import game as G
    nxt = None
    for op, n in effects:
        if op == E_FUEL:
            g.fuel = max(0, min(g.fuel_max, g.fuel + n))
        elif op == E_HULL:
            g.hull = max(0, min(G.HULL_MAX, g.hull + n))
        elif op == E_CREDIT:
            g.credit = max(0, min(G.CREDIT_MAX, g.credit + 10 * n))
        elif op == E_OWED:
            g.owed = max(0, g.owed + 10 * n)
        elif E_GOOD <= op < E_GOOD + 3:
            k = op - E_GOOD
            if n > 0:
                g.goods[k] += min(n, g.room())
            else:
                g.goods[k] = max(0, g.goods[k] + n)
        elif E_TRUST <= op < E_TRUST + 4:
            c = op - E_TRUST
            g.trust[c] = max(0, min(TRUST_MAX, g.trust[c] + n))
        elif op == E_LEAVE:
            g.gone |= 1 << n
        elif op == E_SET:
            g.flags |= 1 << n
        elif op == E_CLEAR:
            g.flags &= ~(1 << n)
        elif op == E_LIGHT:
            if g.ship in P.LAMPS:
                g.lamps |= 1 << P.LAMPS.index(g.ship)
        elif op == E_NEXT:
            nxt = n
        elif op == E_END:
            g.over = REASONS[n]
        elif op == E_PATROL:
            if n > 0:
                g.chase, g.cool = n, 0
            else:
                g.chase, g.cool = 0, -n
        elif op == E_SHORT:
            g.short[n >> 2] = (n & 3, G.SHORT_START)
        elif op == E_SABLE:
            g.sable["credit"] = max(0, min(G.CREDIT_MAX, g.sable["credit"] + 10 * n))
    return nxt


def wrap(text, width=24):
    """Words to lines of at most `width`, as the compiler wraps them."""
    lines, cur = [], ""
    for w in text.split():
        if len(w) > width:
            raise DeckError(f"{w!r} is longer than a line")
        if not cur:
            cur = w
        elif len(cur) + 1 + len(w) <= width:
            cur += " " + w
        else:
            lines.append(cur)
            cur = w
    if cur:
        lines.append(cur)
    return lines

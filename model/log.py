"""The ship's log: a code to come back to a game later (decisions N).

At the Counting House, with no jobs aboard, the port's SHIP'S LOG shows a
code of 19 characters. Typed on the title, it puts the ship back, docked at
the Counting House, in a world dealt afresh from a seed in the code: prices,
jobs, the Wake and the patrol start again. Nothing is saved by itself.

The code is twelve bytes (LAYOUT), 96 bits, of which the first 95 are
written 5 to a character: the last bit is always 0. Credit is kept in
tens, rounded down; what is owed in tens, rounded up, so a code never gains
a captain anything. Byte 10 is a check: bytes 0-9 and 11 put through
c = rotate_left(c) ^ byte, from 0. A mistyped or changed code fails it, or
names something no game could have, and is refused.

The cards shown are not kept, so a card that shows once may show again;
the first eight story flags keep each story line where it was. The other
eight are what the world remembers of the captain (grudges, favours, a
dispatch aboard), and the new world, dealt afresh, has forgotten them.
"""

from . import game as G
from . import places as P

ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"     # no I, O, 0 or 1
LENGTH = 19

# The twelve bytes, top bit first. credit and owed are in tens; a field's
# high bits may sit in another byte (.9 is bit 9). "0" is a bit always 0.
LAYOUT = [
    [("level", 2), ("turn", 6)],
    [("fuel", 5), ("upg", 2), ("credit.9", 1)],
    [("hull", 5), ("owed.8", 1), ("credit.8", 1), ("0", 1)],
    [("credit", 8)],
    [("owed", 8)],
    [("grain", 5), ("lamps.3", 3)],                 # lamps' bits 3-1
    [("ore", 5), ("lamps.0", 1), ("gone.3", 2)],    # gone's bits 3-2
    [("trust", 8)],
    [("flags", 8)],
    [("seed", 8)],
    [("check", 8)],
    [("parts", 5), ("gone.1", 2), ("0", 1)],        # gone's bits 1-0; the last bit is not written
]

def can_log(g):
    """The port offers the log at the Counting House, docked, with no jobs aboard."""
    return (not g.over and g.docked and g.port_here() == P.COUNTING_HOUSE
            and not g.cargo_jobs and g.card is None)


def check_of(b):
    c = 0
    for i in list(range(10)) + [11]:
        c = ((c << 1) | (c >> 7)) & 255
        c ^= b[i]
    return c


def fields(g):
    return {"level": g.level, "turn": g.turn, "fuel": g.fuel, "hull": g.hull,
            "credit": g.credit // 10, "owed": (g.owed + 9) // 10,
            "grain": g.goods[0], "ore": g.goods[1], "parts": g.goods[2],
            "upg": (g.hold_max != G.HOLD_MAX) | (g.fuel_max != G.FUEL_MAX) << 1,
            "lamps": g.lamps, "trust": sum(t << 2 * c for c, t in enumerate(g.trust)),
            "gone": g.gone, "flags": g.flags & 255, "seed": g.rng.s & 255}


def _part(name):
    """(field, the bit its piece starts at, counted from the field's bottom)."""
    f, _, top = name.partition(".")
    return f, top


def pack(v):
    """The fields into the twelve bytes."""
    out = []
    for parts in LAYOUT:
        b, used = 0, 0
        for name, n in parts:
            f, top = _part(name)
            if f == "0" or f == "check":
                x = 0
            elif top:
                x = v[f] >> (int(top) - n + 1) & ((1 << n) - 1)
            else:
                x = v[f] & ((1 << n) - 1)
            b = b << n | x
            used += n
        assert used == 8
        out.append(b)
    out[10] = check_of(out)
    return out


def unpack(b):
    v = {}
    for byte, parts in zip(b, LAYOUT):
        left = 8
        for name, n in parts:
            left -= n
            x = byte >> left & ((1 << n) - 1)
            f, top = _part(name)
            if f == "0":
                v.setdefault("zero", 0)
                v["zero"] |= x
            elif top:
                v[f] = v.get(f, 0) | x << (int(top) - n + 1)
            else:
                v[f] = v.get(f, 0) | x
    return v


def code(g):
    v = fields(g)
    for f, n in (("credit", 10), ("owed", 9)):
        assert v[f] < 1 << n, (f, v[f])
    bits = "".join(format(x, "08b") for x in pack(v))[:5 * LENGTH]
    return "".join(ALPHABET[int(bits[i:i + 5], 2)] for i in range(0, 5 * LENGTH, 5))


def shown(c):
    """As the port shows it: in fives."""
    return " ".join(c[i:i + 5] for i in range(0, LENGTH, 5))


def read(c):
    """The fields of a code, or None if it is refused."""
    c = c.replace(" ", "")
    if len(c) != LENGTH or any(ch not in ALPHABET for ch in c):
        return None
    bits = "".join(format(ALPHABET.index(ch), "05b") for ch in c) + "0"
    b = [int(bits[i:i + 8], 2) for i in range(0, 96, 8)]
    v = unpack(b)
    if b[10] != check_of(b) or v.get("zero"):
        return None
    if not (v["level"] < 3 and 1 <= v["turn"] <= G.LOAN_TURNS and v["hull"] <= G.HULL_MAX
            and v["credit"] * 10 <= G.CREDIT_MAX and v["owed"] > 0):
        return None
    return v


def world_seed(s8):
    """The new world's seed from the code's byte."""
    return (s8 << 8 | s8) or 1


def restore(c):
    """The game a code puts back, or None (as the cartridge does it: a new
    game dealt from the code's seed and level, then the ship as the code
    has it, docked at the Counting House, and the history filled again)."""
    v = read(c)
    if v is None:
        return None
    g = G.Game(world_seed(v["seed"]), v["level"])
    g.turn = v["turn"]
    g.fuel, g.hull = v["fuel"], v["hull"]
    g.credit, g.owed = v["credit"] * 10, v["owed"] * 10
    g.goods = [v["grain"], v["ore"], v["parts"]]
    if v["upg"] & 1:
        g.hold_max += G.HOLD_UP
    if v["upg"] & 2:
        g.fuel_max += G.TANK_UP
    g.lamps = v["lamps"] | 1                 # Lantern Row is always lit
    g.trust = [v["trust"] >> 2 * k & 3 for k in range(4)]
    g.gone, g.flags = v["gone"], v["flags"]
    g.ship = P.PORTS[P.COUNTING_HOUSE][1]
    g.docked, g.dock_turn = True, g.turn
    g.history = [G.Snapshot(g)] * G.HISTORY
    return g

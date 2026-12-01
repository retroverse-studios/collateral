"""What the player knows, and the chart's four overlays.

Everything here reads the history, never the live world: what you see of a
sector is the history entry delay(s) turns old (spec, "News and history").
The ROM's chart must match `overlay()` sector for sector.
"""

from . import places as P
from .game import delay, dist, MAX_DELAY, SHORT_FALL, price_of

DIM, MIDDLE, BRIGHT = 0, 1, 2
OVERLAYS = ("DANGER", "NEWS AGE", "MARKET", "LAMPS")


def sector_delay(g, s):
    return delay(s, g.ship, g.lamps)


def seen(g, s):
    """The history entry the player sees for sector s, and its age."""
    k = sector_delay(g, s)
    return g.history[k], k


def known_price(g, port, good):
    """(price, age) as the player knows it. Price 0: the port does not trade it."""
    snap, k = seen(g, P.PORTS[port][1])
    return snap.price(port, good), k


def known_short(g, port):
    """The port's shortage as last heard: (good, extra then, age), or None."""
    snap, k = seen(g, P.PORTS[port][1])
    sh = snap.short[port]
    return (sh[0], sh[1], k) if sh else None


def forecast(g, port, good, trip):
    """What the port will pay for the good if the ship gets there in `trip`
    turns, as far as the player can tell: the last price heard, with any
    shortage aged by the report's age plus the trip. The drift is a coin, so
    it is left as it was heard. This is the sum the port line shows (decisions 18)."""
    snap, k = seen(g, P.PORTS[port][1])
    sh = snap.short[port]
    if sh:
        extra = sh[1] - SHORT_FALL * (k + trip)
        sh = (sh[0], extra) if extra > 0 else None
    return price_of(port, good, snap.offsets[port][good], sh)


def known_job(g, port):
    snap, k = seen(g, P.PORTS[port][1])
    return snap.jobs[port], k


def report(g, field):
    """Where the patrol (or the Wake) was last reported, and how old that is.

    The newest entry k turns old in which it was somewhere whose delay is k
    or less. None if nothing has reached the ship in 16 turns.
    """
    for k in range(MAX_DELAY + 1):
        pos = getattr(g.history[k], field)
        if pos is not None and sector_delay(g, pos) <= k:
            return pos, k
    return None


def overlay(g, name):
    """64 levels, row by row from A1: DIM, MIDDLE or BRIGHT."""
    out = []
    if name == "DANGER":
        patrol = report(g, "patrol")
        wake = report(g, "wake")
        for y in range(P.H):
            for x in range(P.W):
                s = (x, y)
                lv = DIM
                if s in P.CHOIR or (wake and s == wake[0]):
                    lv = MIDDLE
                if patrol:
                    d = dist(s, patrol[0])
                    if d <= 1:
                        lv = BRIGHT
                    elif d <= patrol[1]:
                        lv = max(lv, MIDDLE)
                out.append(lv)
    elif name == "NEWS AGE":
        for y in range(P.H):
            for x in range(P.W):
                k = sector_delay(g, (x, y))
                out.append(BRIGHT if k <= 2 else MIDDLE if k <= 6 else DIM)
    elif name == "MARKET":
        # The good you hold most of; ties go to the first in GOODS.
        good = max(range(P.N_GOODS), key=lambda i: (g.goods[i], -i)) if any(g.goods) else None
        prices = {}
        if good is not None:
            for i in range(P.N_PORTS):
                p, _ = known_price(g, i, good)
                if p:
                    prices[P.PORTS[i][1]] = p
        best = max(prices.values()) if prices else None
        for y in range(P.H):
            for x in range(P.W):
                p = prices.get((x, y))
                out.append(DIM if not p else BRIGHT if p == best else MIDDLE)
    elif name == "LAMPS":
        lit = {p for i, p in enumerate(P.LAMPS) if g.lamps >> i & 1}
        for y in range(P.H):
            for x in range(P.W):
                s = (x, y)
                if s in lit:
                    out.append(BRIGHT)
                elif s in P.LAMPS:
                    out.append(DIM)
                elif sector_delay(g, s) < min(dist(s, g.ship), MAX_DELAY):
                    out.append(MIDDLE)      # the lamps bring its news sooner
                else:
                    out.append(DIM)
    else:
        raise ValueError(name)
    return out

"""Sable: the rival captain (spec, "Sable"; decisions 2; M6).

Captain Ferro Sable flies the same map by the same rules. Each turn, after
the player's, the game swaps Sable's ship into its own ship fields
(`game.Game._sable_turn`) and applies Sable's choices through the same
actions the player's go through: free ones while docked, then one that takes
the turn. So Sable cannot do anything the player cannot, and sees the world
by the same news rule, from Sable's own sector: `news.py` reads `g.ship`.

The first version, as the spec has it: take the best-paid job in reach,
fly the shortest way, refuel when fuel is under 5. Sable trades no goods,
has no loan and no crew, and draws no coins of its own, so the cartridge can
follow it exactly. The whole of `choose` is meant to be written in 6507 code.
"""

from . import game as G
from . import news as N
from . import places as P

START = P.PORTS[8][1]          # Nobody's: off the Ledger's books
FUEL_LOW = 5                   # refuel when under this
MAX_ACTIONS = 6                # a turn: a few free actions, then one that takes the turn


def start():
    return {"ship": START, "fuel": G.FUEL_START, "hull": G.HULL_START,
            "credit": G.CREDIT_START, "owed": 0, "goods": [0] * P.N_GOODS,
            "cargo_jobs": [], "news": [], "docked": True, "dock_turn": 0,
            "hold_max": G.HOLD_MAX, "fuel_max": G.FUEL_MAX}


def target(g):
    """Where Sable is going: (port, why), or None.

    With jobs aboard, the port of the one due soonest. Low on fuel, the
    nearest port. Otherwise the port whose job, as Sable last heard of it,
    pays best and can be reached on the fuel aboard; the nearer on a tie.
    """
    here = g.ship
    if g.cargo_jobs:
        j = min(g.cargo_jobs, key=lambda j: (j.due, j.dest))
        return j.dest
    if g.fuel < FUEL_LOW:
        return min(range(P.N_PORTS), key=lambda i: (G.dist(here, P.PORTS[i][1]), i))
    best = None
    for i in range(P.N_PORTS):
        job, _ = N.known_job(g, i)
        if job is None or job in g.cargo_jobs:
            continue
        d = G.dist(here, P.PORTS[i][1])
        if d > g.fuel or job.units > g.room():
            continue
        key = (job.pay, -d, -i)
        if best is None or key > best[0]:
            best = (key, i)
    return None if best is None else best[1]


def choose(g):
    """Sable's next action. g holds Sable's ship (see the module's note)."""
    acts = g.legal()
    port = g.port_here()
    if port is not None and g.docked:
        if ("deliver",) in acts:
            return ("deliver",)
        if ("take",) in acts:
            return ("take",)
        if g.fuel < FUEL_LOW or (g.fuel < g.fuel_max and g.fuel < 2 * FUEL_LOW):
            refuel = [a for a in acts if a[0] == "refuel"]
            if refuel:
                return refuel[0]
    to = target(g)
    if to is None or (to == port and g.docked):
        return ("wait",)
    dest = P.PORTS[to][1]
    if g.ship == dest:
        return ("dock",)
    step = G.step_toward(g.ship, dest)
    if ("fly", step) in acts:
        return ("fly", step)
    return ("wait",)

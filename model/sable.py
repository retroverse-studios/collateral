"""Sable: the rival captain (spec, "Sable"; decisions 2; M6).

Captain Ferro Sable flies the same map by the same rules. Each turn, after
the player's, the game swaps Sable's ship into its own ship fields
(`game.Game._sable_turn`) and applies Sable's choices through the same
actions the player's go through: free ones while docked, then one that takes
the turn. So Sable cannot do anything the player cannot, and sees the world
by the same news rule, from Sable's own sector: `news.py` reads `g.ship`.

Sable races the player (decisions 29): it owes the Ledger what the player
owes, with the same interest, and pays at the Counting House. Paying first
does not end the player's game, but the news reaches the player at the
delay, a card says so, and the endings know. It takes jobs and trades goods
(plan), keeps to a goal until it gets there (choose), refuels under 5 fuel
and flies the shortest way. It has no crew and draws no coins of its own,
so the cartridge can follow it exactly; every sum is a compare, an add or a
small multiply, meant to be written in 6507 code.
"""

from . import game as G
from . import news as N
from . import places as P

START = P.PORTS[8][1]          # Nobody's: off the Ledger's books
FUEL_LOW = 5                   # refuel when under this
RESERVE = 60                   # credit Sable keeps back for fuel
START_CREDIT = 500             # better dressed: Sable starts richer than the player
                               # (300 paid off in 15% of games, 500 in 39%; decisions 29)
MAX_ACTIONS = 6                # a turn: a few free actions, then one that takes the turn


def start(level=None):
    """Sable's ship at the start: as the player's, owing what the player owes."""
    owed = G.LOAN_START if level is None else G.LOANS[level]
    return {"ship": START, "fuel": G.FUEL_START, "hull": G.HULL_START,
            "credit": START_CREDIT, "owed": owed, "goods": [0] * P.N_GOODS,
            "cargo_jobs": [], "news": [], "docked": True, "dock_turn": 0,
            "hold_max": G.HOLD_MAX, "fuel_max": G.FUEL_MAX, "goal": None}


def pos(i):
    return P.PORTS[i][1]


def buyer(g, gd):
    """The port that pays best for the good, as Sable last heard: (price,
    port), the nearer on a tie; (0, None) if none buys it."""
    best = None
    for b in range(P.N_PORTS):
        pb, _ = N.known_price(g, b, gd)
        if pb:
            key = (pb, -G.dist(g.ship, pos(b)), -b)
            if best is None or key > best[0]:
                best = (key, pb, b)
    return (best[1], best[2]) if best else (0, None)


def plan(g):
    """Sable's plan from here: (port to go to, what for), or None.

    In order: deliver the jobs aboard (the one due soonest first); sell the
    goods aboard where they fetch most; refuel when low; pay the loan once
    the purse covers it, or whatever it has when time is short; else the
    best of the jobs and trade runs heard of, by what it pays for each turn
    it takes (compared by multiplying across, no division).
    """
    here = g.ship
    ch = pos(P.COUNTING_HOUSE)
    if g.cargo_jobs:
        j = min(g.cargo_jobs, key=lambda j: (j.due, j.dest))
        return j.dest, "deliver"
    for gd in range(P.N_GOODS):            # sell where it pays most a turn
        if g.goods[gd]:
            best = None
            for b in range(P.N_PORTS):
                pb, _ = N.known_price(g, b, gd)
                if pb and b != g.port_here():
                    best = better(best, (pb * g.goods[gd], G.dist(here, pos(b)) + 1, b, "sell"))
            if best is not None:
                return best[2], "sell"
    if g.fuel < FUEL_LOW:
        return min(range(P.N_PORTS), key=lambda i: (G.dist(here, pos(i)), i)), "fuel"
    if g.owed:
        late = g.turn + G.dist(here, ch) + 1 >= G.LOAN_TURNS and g.credit > RESERVE
        if g.credit - RESERVE >= g.owed or late:
            return P.COUNTING_HOUSE, "pay"
    best = None                    # (gain, turns, port, why)
    for i in range(P.N_PORTS):     # jobs as heard
        job, _ = N.known_job(g, i)
        if job is None or job.units > g.room():
            continue
        d = G.dist(here, pos(i))
        if d > g.fuel:
            continue
        cand = (job.pay, d + G.dist(pos(i), pos(job.dest)) + 2, i, "take")
        best = better(best, cand)
    cash = g.credit - RESERVE
    for gd, a in sorted(P.SELLS):  # trade runs as heard
        pa, _ = N.known_price(g, a, gd)
        if not pa or cash < pa or G.dist(here, pos(a)) > g.fuel:
            continue
        units = min(g.room(), cash // pa)
        for b in range(P.N_PORTS):
            pb, _ = N.known_price(g, b, gd)
            if pb <= pa:
                continue
            cand = (units * (pb - pa), G.dist(here, pos(a)) + G.dist(pos(a), pos(b)) + 2, a, "buy")
            best = better(best, cand)
    return None if best is None else (best[2], best[3])


def better(best, cand):
    """The candidate that pays more a turn: gain / turns, by multiplying across."""
    if best is None:
        return cand
    if cand[0] * best[1] > best[0] * cand[1]:
        return cand
    return best


def choose(g):
    """Sable's next action. g holds Sable's ship (see the module's note).

    Sable keeps to its goal until it gets there, so news that changes on the
    way does not turn it about. Docked at its goal it does what it came for
    (delivering whatever is due here first, and paying whenever it is at the
    Counting House), then plans afresh. Without the fuel to get to its goal
    it goes for fuel first."""
    acts = g.legal()
    port = g.port_here()
    if g.goal is None:
        g.goal = plan(g)
    came = g.goal if g.goal is not None and port == g.goal[0] and g.docked else None
    if port is not None and g.docked:
        if ("deliver",) in acts:
            return ("deliver",)
        if came and came[1] == "sell":
            for gd in range(P.N_GOODS):
                if g.goods[gd] and g.price(port, gd):
                    return ("sell", gd, g.goods[gd])
        pay = [a for a in acts if a[0] == "pay"]
        if pay and g.credit > RESERVE:
            n = min(g.owed, g.credit - RESERVE)
            if n > 0:
                return ("pay", n)
        if came and came[1] == "take" and ("take",) in acts:
            return ("take",)
        if came and came[1] == "buy":
            for a in acts:
                if a[0] == "buy" and (a[1], port) in P.SELLS:
                    n = min(a[2], (g.credit - RESERVE) // g.price(port, a[1]))
                    if n > 0:
                        g.goal = None
                        return ("buy", a[1], n)
        if g.fuel < FUEL_LOW or (g.fuel < g.fuel_max and g.fuel < 2 * FUEL_LOW):
            refuel = [a for a in acts if a[0] == "refuel"]
            if refuel:
                return refuel[0]
        if came:                            # done here: plan afresh, but not
            g.goal = p = plan(g)            # to stay where it is
            if p is not None and p[0] == port:
                g.goal = None
                return ("wait",)
    p = g.goal
    if p is not None and p[1] != "fuel" and G.dist(g.ship, pos(p[0])) > g.fuel:
        g.goal = p = (min(range(P.N_PORTS), key=lambda i: (G.dist(g.ship, pos(i)), i)), "fuel")
    if p is None or (p[0] == port and g.docked):
        g.goal = None
        return ("wait",)
    dest = pos(p[0])
    if g.ship == dest:
        return ("dock",)
    step = G.step_toward(g.ship, dest)
    if ("fly", step) in acts:
        return ("fly", step)
    return ("wait",)

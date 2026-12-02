"""Two captains for the simulator: a careless one and a careful one.

Both see the world only through `news.py`, as the player does: prices and job
boards as old as they are far away. Neither reads the live world, except at
the port the ship is in, where the news is fresh anyway.

They choose from `Game.legal()`, the list Sable will choose from too.
"""

import heapq
import random

from . import events as E
from . import places as P
from . import game as G
from . import news as N
from .rng import Rng

DIRS = ((0, -1), (0, 1), (-1, 0), (1, 0))


def route(g, to, avoid_danger=True):
    """(first sector to fly to, fuel the whole way costs), or (None, 0) if here."""
    if g.ship == to:
        return None, 0
    danger = set()
    if avoid_danger:
        rep = N.report(g, "patrol")
        if rep:
            danger = {(x, y) for x in range(P.W) for y in range(P.H)
                      if G.dist((x, y), rep[0]) <= 1}
    # Dijkstra: weight is fuel, plus a toll for the Choir's hull and the patrol.
    best = {g.ship: 0}
    first = {g.ship: None}
    fuel = {g.ship: 0}
    q = [(0, 0, g.ship)]
    n = 0
    while q:
        w, _, s = heapq.heappop(q)
        if s == to:
            return first[s], fuel[s]
        if w > best[s]:
            continue
        for dx, dy in DIRS:
            t = (s[0] + dx, s[1] + dy)
            if not (0 <= t[0] < P.W and 0 <= t[1] < P.H):
                continue
            f = G.CHOIR_FUEL if t in P.CHOIR else 1
            cost = 4 * f + (24 if t in P.CHOIR else 0) + (1 if t in danger and t != to else 0)
            if w + cost < best.get(t, 1 << 30):
                best[t] = w + cost
                first[t] = t if s == g.ship else first[s]
                fuel[t] = fuel[s] + f
                n += 1
                heapq.heappush(q, (w + cost, n, t))
    return None, 0


def port_pos(i):
    return P.PORTS[i][1]


def worth(g):
    """How well placed a ship is, for choosing a card's answer."""
    if g.over and g.over != "PAID":
        return -100000
    return (4 * g.fuel + 3 * g.hull + (g.credit - g.owed) // 4 + 8 * sum(g.goods)
            + 15 * sum(g.trust) - 200 * bin(g.gone).count("1"))


def best_answer(g):
    """The answer that leaves the ship best placed, as far as one card shows.
    A careful player sees what each answer does, which a person has to guess
    from the words (as in Many Worlds' careful player)."""
    tries = []
    for i in (0, 1):
        c = g.clone()
        c.act(("answer", i))
        tries.append((worth(c), -i))
    return ("answer", -max(tries)[1])


class Careless:
    """Picks a port at random, flies straight at it, and does whatever it
    feels like when it gets there. Never checks the fuel."""

    name = "careless"

    def __init__(self, seed):
        self.r = random.Random(seed * 7919 + 1)
        self.target = None

    def choose(self, g):
        if g.card is not None:
            return ("answer", self.r.randrange(2))
        acts = g.legal()
        port = g.port_here()
        if port is not None and (self.target is None or port == self.target):
            here = [a for a in acts if a[0] not in ("fly", "wait")]
            if here and self.r.random() < 0.6:
                return self.r.choice(here)
            self.target = self.r.randrange(P.N_PORTS)
        if self.target is None:
            self.target = self.r.randrange(P.N_PORTS)
        to = G.step_toward(g.ship, port_pos(self.target))
        if ("fly", to) in acts:
            return ("fly", to)
        flies = [a for a in acts if a[0] == "fly"]
        return self.r.choice(flies) if flies else ("wait",)


class Careful:
    """Trades on the best margin it knows of, keeps fuel for the trip, takes
    a job when it pays, and pays the loan down whenever it is at the Counting
    House. Heads home in time to pay it all by the last turn.

    It decides afresh every turn from what it knows, so it has no plan to
    go stale."""

    name = "careful"
    KEEP = 40          # credit kept back for fuel and repairs
    WORK = 360         # kept back when paying early: a full hold and its fuel
    MAX_JOBS = 2
    HOLD_BY = 14       # buy the bigger hold at the Yard up to this turn
    TANK_BY = 0        # never: see decisions 17

    def __init__(self, seed):
        pass

    def choose(self, g):
        if g.card is not None:
            return best_answer(g)
        port = g.port_here()
        target = self.target(g)
        if port is not None:
            a = self.at_port(g, port, target)
            if a:
                return a if g.docked else ("dock",)
        if target is None or target[0] == port:
            return ("wait",)
        step, need = route(g, port_pos(target[0]))
        if g.fuel < need:
            # Short of fuel: fly the straight way if that is enough.
            straight = G.dist(g.ship, port_pos(target[0]))
            step = G.step_toward(g.ship, port_pos(target[0]))
            if g.fuel < straight or g.fly_cost(step) > g.fuel:
                return ("wait",)
        return ("fly", step)

    def turns_left(self, g):
        return G.LOAN_TURNS - g.turn

    def home_fuel(self, g):
        return route(g, port_pos(P.COUNTING_HOUSE))[1]

    def must_go_home(self, g):
        return self.turns_left(g) <= self.home_fuel(g) + 4

    def at_port(self, g, port, target):
        """What to do here, docked or not: docking first is the caller's job."""
        acts = g.port_actions(port)
        has = {a[0]: a for a in acts}
        if "deliver" in has:
            return has["deliver"]
        for gd in range(P.N_GOODS):
            if g.goods[gd] and g.price(port, gd):
                if (target is None or target[0] == port or target[1] != "sell"
                        or self.must_go_home(g) or port == P.COUNTING_HOUSE):
                    return ("sell", gd, g.goods[gd])
        if port == P.COUNTING_HOUSE and "pay" in has:
            spare = g.credit if g.credit >= g.owed or self.must_go_home(g) else g.credit - self.WORK
            if spare > 0:
                return ("pay", min(spare, g.owed))
        if g.hull < 8 and "repair" in has and g.credit > self.KEEP + 4 * G.REPAIR_PRICE:
            return ("repair", min(G.HULL_MAX - g.hull, (g.credit - self.KEEP) // G.REPAIR_PRICE))
        # Fuel for where we are going next, with some spare.
        need = route(g, port_pos(target[0]))[1] + 3 if target and target[0] != port else 8
        if g.fuel < need and "refuel" in has:
            want = min(g.fuel_max, need + 6) - g.fuel
            return ("refuel", max(1, min(has["refuel"][1], want)))
        if self.must_go_home(g):
            return None
        for kind, price, by in (("hold", G.HOLD_UP_PRICE, self.HOLD_BY), ("tank", G.TANK_UP_PRICE, self.TANK_BY)):
            if ("upgrade", kind) in acts and g.turn <= by and g.credit - price >= self.WORK:
                return ("upgrade", kind)
        if "take" in has and len(g.cargo_jobs) < self.MAX_JOBS:
            job = g.jobs[port]
            d = max(G.dist(g.ship, port_pos(job.dest)), route(g, port_pos(job.dest))[1])
            run = self.best_run(g)
            if (g.turn + d + 1 <= job.due and g.turn + d + 1 < G.LOAN_TURNS
                    and job.pay * 4 // (d + 2) >= (run[0] * 2 // 3 if run else 0)):
                return has["take"]
        if target and target[0] == port and target[1] == "buy":
            gd = target[2]
            p = g.price(port, gd)
            n = min(g.room(), (g.credit - self.KEEP) // p)
            if n > 0:
                return ("buy", gd, n)
        return None

    def sell_value(self, g, i):
        trip = G.dist(g.ship, port_pos(i))
        return sum(g.goods[gd] * N.forecast(g, i, gd, trip) for gd in range(P.N_GOODS))

    def sell_target(self, g):
        """The buyer that pays best for the trip, as far as we know. Here,
        if no other port beats this one by more than the fuel and the turns."""
        here = g.port_here()
        floor = self.sell_value(g, here) if here is not None else 0
        best, choice = 0, (here, "sell", None) if floor else None
        for i in range(P.N_PORTS):
            d = G.dist(g.ship, port_pos(i))
            if i == here:
                continue
            gain = self.sell_value(g, i) - floor - G.FUEL_PRICE * d - 10 * d
            rate = gain * 4 // (d + 1)
            if gain > 0 and rate > best:
                best, choice = rate, (i, "sell", None)
        return choice

    def target(self, g):
        """(port, why, good): where to go next and what for.

        Home if time is short or the purse covers the loan. Otherwise every
        choice is scored in credits a turn (times 4), and the best wins:
        delivering a job aboard, selling the goods aboard, a trade run if the
        hold is free of goods, and paying down the loan once the spare credit
        is worth the trip."""
        if g.owed and (self.must_go_home(g) or g.credit - self.KEEP >= g.owed):
            return (P.COUNTING_HOUSE, "pay", None)
        cands = []
        for j in g.cargo_jobs:
            d = max(G.dist(g.ship, port_pos(j.dest)), route(g, port_pos(j.dest))[1])
            if g.turn + d <= j.due:
                cands.append((j.pay * 4 // (d + 1), (j.dest, "deliver", None)))
        if any(g.goods):
            sell = self.sell_target(g)
            if sell:
                d = G.dist(g.ship, port_pos(sell[0]))
                cands.append((self.sell_value(g, sell[0]) * 4 // (d + 1), sell))
        else:
            run = self.best_run(g)
            if run:
                cands.append(run)
        if not cands:
            return None
        return max(cands, key=lambda c: c[0])[1]

    def best_run(self, g):
        """The best trade run known: (rate, (port to buy at, "buy", good))."""
        here = g.ship
        ch = port_pos(P.COUNTING_HOUSE)
        best = None
        cash = g.credit - self.KEEP
        for gd, a in sorted(P.SELLS):
            pa, _ = N.known_price(g, a, gd)
            if not pa or cash < pa:
                continue
            units = min(g.room(), cash // pa)
            for b in range(P.N_PORTS):
                pb = N.forecast(g, b, gd, G.dist(here, port_pos(a)) + G.dist(port_pos(a), port_pos(b)))
                if pb <= pa:
                    continue
                d1, d2 = G.dist(here, port_pos(a)), G.dist(port_pos(a), port_pos(b))
                if g.turn + d1 + d2 + 2 + G.dist(port_pos(b), ch) >= G.LOAN_TURNS:
                    continue
                profit = units * (pb - pa) - G.FUEL_PRICE * (d1 + d2)
                rate = profit * 4 // (d1 + d2 + 2)
                if rate > 0 and (best is None or rate > best[0]):
                    best = (rate, (a, "buy", gd))
        return best


class Heading(Careful):
    """The careful captain, sent to one port first. Used by the oracle."""

    def __init__(self, seed, to=None):
        self.to = to

    def choose(self, g):
        if g.card is not None:
            return best_answer(g)
        if self.to is not None:
            if g.ship == port_pos(self.to):
                self.to = None
            else:
                step, need = route(g, port_pos(self.to))
                here = g.port_here()
                if g.fuel < need + 2 and here is not None:
                    # fuel for the trip first, as the careful captain would
                    if not g.docked:
                        return ("dock",)
                    refuel = [a for a in g.legal() if a[0] == "refuel"]
                    if refuel:
                        return ("refuel", max(1, min(refuel[0][1], need + 4 - g.fuel)))
                if step is not None and g.fuel >= need:
                    return ("fly", step)
                self.to = None
        return Careful.choose(self, g)


def score(g):
    if g.over == "PAID":
        return 100000 - 100 * g.turn + g.credit
    return g.credit - g.owed


class Oracle(Careful):
    """A ceiling, not a fair player. Each time it is about to leave a port,
    and before an upgrade, it tries every port as the next place to go, plays
    each try to the end with the careful captain, and takes the best. The
    tries run on copies of the game, so it sees the coins to come: no player
    can do better. A seed the oracle cannot pay from is a seed the numbers
    make impossible; one it pays and the careful captain does not is a seed
    the careful captain plays badly (decisions B)."""

    name = "oracle"

    def __init__(self, seed):
        self.go = Heading(seed)

    def rollout(self, g, first, to):
        c = g.clone()
        cap = Heading(0, to)
        if first:
            c.act(first)
        guard = 0
        while not c.over and guard < 3000:
            c.act(cap.choose(c))
            guard += 1
        return score(c)

    def choose(self, g):
        if g.card is not None:
            return best_answer(g)
        a = self.go.choose(g) if self.go.to is not None else Careful.choose(self, g)
        port = g.port_here()
        if port is None or self.go.to is not None:
            return a
        tries = []
        if a[0] in ("fly", "wait"):
            tries = [(self.rollout(g, None, None), None, None)]
            for i in range(P.N_PORTS):
                if i != port:
                    tries.append((self.rollout(g, None, i), None, i))
        elif a[0] != "upgrade" and g.docked and any(x[0] == "upgrade" for x in g.legal()):
            ups = [x for x in g.legal() if x[0] == "upgrade"]
            tries = [(self.rollout(g, a, None), a, None)]
            tries += [(self.rollout(g, u, None), u, None) for u in ups]
        if not tries:
            return a
        best = max(tries, key=lambda t: t[0])
        if best[1] is not None:
            return best[1]
        if best[2] is not None:
            self.go.to = best[2]
            return self.go.choose(g)
        return a


class Planner(Oracle):
    """A fair version of the oracle: the best play we can model for a good
    player. It tries every next port the same way, but each try runs in a
    world rebuilt from what the ship knows: every port as last heard, its
    shortage aged by the report's age, the patrol where last reported, and
    coins it cannot know, drawn fresh. It averages SAMPLES such worlds.
    What it lacks is only what a person could not know (decisions 21)."""

    name = "planner"
    SAMPLES = 3

    def __init__(self, seed):
        Oracle.__init__(self, seed)
        self.seed = seed

    def imagine(self, g, sample):
        c = g.clone()
        here = g.port_here()
        for i in range(P.N_PORTS):
            if i == here:
                continue
            snap, k = N.seen(g, port_pos(i))
            c.offsets[i] = list(snap.offsets[i])
            sh = snap.short[i]
            if sh and sh[1] - G.SHORT_FALL * k > 0:
                c.short[i] = (sh[0], sh[1] - G.SHORT_FALL * k)
            else:
                c.short[i] = None
            job = snap.jobs[i]
            # A job the ship already carries, or one past its time, is not
            # on the board, whatever the old report says.
            if job is not None and (job in g.cargo_jobs or g.turn > job.due):
                job = None
            c.jobs[i] = job
        rep = N.report(g, "patrol")
        if rep:
            c.patrol = rep[0]
        c.rng = Rng((self.seed * 7919 + g.turn * 131 + sample * 17 + len(g.log)) & 0xFFFF or 1)
        return c

    def choose(self, g):
        if g.card is not None:
            return best_answer(g)
        # Once the purse covers the loan, or time is short, go and pay: no
        # more detours on the strength of old news.
        if g.owed and self.go.to is None and (
                self.must_go_home(g) or g.credit - self.KEEP >= g.owed):
            return Careful.choose(self, g)
        return Oracle.choose(self, g)

    def rollout(self, g, first, to):
        total = 0
        for sample in range(self.SAMPLES):
            c = self.imagine(g, sample)
            cap = Heading(0, to)
            if first:
                c.act(first)
            guard = 0
            while not c.over and guard < 3000:
                c.act(cap.choose(c))
                guard += 1
            total += score(c)
        return total // self.SAMPLES


PLACE_VALUES = (E.V_PORT, E.V_DOCKED, E.V_CHOIR, E.V_WAKE, E.V_LAMP)


def card_places(g, conds):
    """The sectors where a card's place conditions hold, or None if it can
    be shown anywhere."""
    d = {v: (lo, hi) for v, lo, hi in conds if v in PLACE_VALUES}
    if E.V_PORT in d and d[E.V_PORT][0] != 255:
        return [port_pos(d[E.V_PORT][0])]
    if d.get(E.V_DOCKED) == (1, 1):
        return [port_pos(i) for i in range(P.N_PORTS)]
    if E.V_CHOIR in d:
        return sorted(P.CHOIR)
    if E.V_WAKE in d:
        return [g.wake]
    if E.V_LAMP in d:
        lit = d[E.V_LAMP][0] == 2
        return [s for i, s in enumerate(P.LAMPS) if bool(g.lamps >> i & 1) == lit]
    return None


class Story(Careful):
    """Plays for the stories, not the loan: the deck compiler's way of
    showing that every card can come up and every ending can be reached
    (rom/tools/deck.py). It goes where a card not yet shown is waiting (a
    port, the Choir, the Wake, a dark lamp) once every other condition of
    that card holds, and answers by coin, or unkindly: the answer that
    leaves the crew trusting it least. Otherwise it plays as the careful
    captain."""

    name = "story"

    def __init__(self, seed, unkind=False, reach=99, curious=False, only=None, rich=0,
                 wants=None):
        self.r = random.Random(seed * 31 + 7)
        self.unkind = unkind
        self.curious = curious      # answers as the careful captain, but for the story
        self.reach = reach          # goes no further than this for a card
        self.only = only            # the ids of the cards it goes for, or None: any
        self.rich = rich            # trades until it has this much before going for one
        self.wants = wants          # the flags it answers to set, or None: any
        self.tried = set()
        self.go = Heading(seed)

    def answer(self, g):
        if self.curious:
            card = E.DECK.cards[g.card]
            on = [any(op == E.E_NEXT or (op == E.E_SET and (self.wants is None or n in self.wants))
                      for op, n in eff) for eff in card.effects]
            if on[0] != on[1]:
                return ("answer", on.index(True))
            return best_answer(g)
        if not self.unkind:
            return ("answer", self.r.randrange(2))
        tries = []
        for i in (0, 1):
            c = g.clone()
            c.act(("answer", i))
            tries.append((sum(c.trust) - 4 * bin(c.gone).count("1"), self.r.random(), i))
        return ("answer", min(tries)[2])

    def wanted(self, g):
        out = []
        for c in E.DECK.cards:
            if c.lead or g.shown >> c.index & 1:     # what it has seen, even if it may come again
                continue
            if self.only is not None and c.id not in self.only:
                continue
            rest = [x for x in c.conds if x[0] not in PLACE_VALUES]
            if not all(lo <= E.value(g, v) <= hi for v, lo, hi in rest):
                continue
            for s in card_places(g, c.conds) or []:
                if (s, c.index) not in self.tried and G.dist(g.ship, s) <= self.reach:
                    out.append((G.dist(g.ship, s), s, c))
        return out

    def choose(self, g):
        if g.card is not None:
            return self.answer(g)
        if self.go.to is not None:                  # on the way to a card's port
            if g.ship == port_pos(self.go.to) and not g.docked:
                self.go.to = None
                return ("dock",)
            return self.go.choose(g)
        # When time is short, or the purse covers the loan, pay it first.
        home = g.owed and (self.must_go_home(g) or g.credit - self.KEEP >= g.owed)
        want = [] if home or g.credit < self.rich else self.wanted(g)
        if want:
            if self.unkind:                 # the nearest card, to hurry the crew out
                _, s, c = min(want, key=lambda t: t[:2])
            else:                           # story beats first
                _, s, c = min(want, key=lambda t: (not t[2].sure, t[0], t[1]))
            dock = any(v == E.V_DOCKED and lo == 1 for v, lo, _ in c.conds)
            if g.ship == s:
                self.tried.add((s, c.index))
                if dock and not g.docked:
                    return ("dock",)
                if not dock:
                    return ("wait",)
            elif dock:
                self.tried.add((s, c.index))
                self.go.to = P.PORT_AT[s]
                return self.go.choose(g)
            elif not self.curious:
                step, need = route(g, s)
                if step is not None and g.fuel >= need + self.SPARE:
                    return ("fly", step)
        return Careful.choose(self, g)

    SPARE = 6          # fuel left on arrival, to get on to a port


def play(seed, player_cls, trace=False, level=None):
    g = G.Game(seed, level)
    p = player_cls(seed)
    guard = 0
    while not g.over:
        a = p.choose(g)
        if trace:
            print(g.turn, g.ship, g.line2(), a)
        g.act(a)
        guard += 1
        assert guard < 5000
    return g

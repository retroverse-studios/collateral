"""The rules of Collateral, in whole numbers. This is the reference.

When the ROM and this file differ, one of them has a bug. Every rule here is
something the 6507 can do: adds, compares, shifts, small multiplies by a
constant, tables. Nothing divides except by 50 (interest) and by 4 (shifts).

A turn, in this order (spec, "Turns"):

1. The player's action. Flying into the Choir draws 1 coin.

A port visit (decisions 15): DOCK is the turn. While docked, buying, selling,
refuelling, repairs, paying, jobs and news are free, as many as the player
likes, and draw no coins. WAIT while docked is a turn and stays docked.
Flying away undocks.

2. Sable's turn (`sable.py`): Sable's ship is swapped into the game's ship
   fields and Sable's choices go through the same actions as the player's,
   free ones first, then one that takes the turn. No coins of its own; a
   flight into the Choir draws its coin as the player's does.
3. The patrol: learns, moves, inspects. No coins.
4. The world: for each port in order, for each good it trades, 1 coin of drift.
   Then shortages fade (no coin), and 1 coin for whether a new one starts:
   if it does, 1 coin for the port and 1 for the good (see `_shortages`).
   Then for each port in order: an old job expires (no coin); an empty board
   draws 1 coin to post a job, and 2 more if it does. Then, if the turn is a
   multiple of 4, 1 coin for the Wake.
5. Interest, if the turn is a multiple of 5.
6. The history records the world.
7. The turn counter goes up, and the endings are checked.
8. If the game goes on, an event card may be drawn (`events.draw`): 0 coins
   if a sure card shows, else 1 for whether a pool card shows and 1 more
   for which. While a card is up, the only actions are its two answers.

Numbers marked "tune" are for the simulator (`sim.py`) to set.
"""

from . import events as E
from . import places as P
from .rng import Rng

# Gauges (open question C, as proposed in the spec)
FUEL_MAX, FUEL_START = 20, 12
HULL_MAX, HULL_START = 20, 16
HOLD_MAX = 16

# Upgrades, bought once each at Tonne's Yard (decisions 17)
YARD = 7
HOLD_UP, HOLD_UP_PRICE = 8, 150      # tune: the hold becomes 24
TANK_UP, TANK_UP_PRICE = 10, 150     # tune: the tank becomes 30
CREDIT_START, CREDIT_MAX = 300, 9999   # tune

# The loan (open question B)
# The level, chosen on the title (decisions 22): what is owed at the start.
LEVELS = ("EASY", "NORMAL", "HARD")
LOANS = (1000, 1250, 1500)   # tune: see model/README.md for each level's figures
LOAN_START = LOANS[1]        # what a game owes when no level is given
LOAN_TURNS = 40              # tune: owed in full by the end of this turn
INTEREST_EVERY = 5           # owed += owed // 50 (2%), rounded down

# Prices
FUEL_PRICE = 4               # tune: a unit of fuel at any port
REPAIR_PRICE = 10            # tune: a point of hull
DRIFT_LIMIT = 9              # a price wanders at most this far from its base
TRADE_PUSH = 4               # every 4 units bought or sold moves the price by 1

# Shortages (decisions 18): a port pays far over the odds for one good, and
# the extra falls by a fixed amount a turn, so an old report can be aged by
# the player: extra now = extra reported - SHORT_FALL * its age.
SHORT_CHANCE = 48            # tune: in 256, a turn, that a shortage starts
SHORT_START = 40             # tune: the extra on the price when it starts
SHORT_FALL = 4               # tune: less each turn; gone in 10 turns
SHORT_FILL = 2               # each unit sold into it takes this off the extra

# Flying
CHOIR_FUEL = 2
CHOIR_HULL = 2               # hull lost on a bad coin in the Choir
CHOIR_HULL_CHANCE = 128      # in 256

# Jobs
JOB_POST_CHANCE = 64         # tune: in 256, per empty board per turn
JOB_PAY = 9                  # tune: pay = JOB_PAY * dist * (units + 4)
MAX_JOBS = 4                 # jobs aboard at once: the cartridge keeps four

# News as cargo
NEWS_PRICE = 10              # tune
NEWS_RATE = 8                # tune: credits per turn of freshness gained
PORT_NEWS_SLOW = 2           # tune: see `port_delay`

# The patrol
FINE = 50                    # tune
CHASE_TURNS = 3
COOL_TURNS = 3               # after an inspection the patrol leaves you alone

WAKE_EVERY = 4
HISTORY = 16
MAX_DELAY = 15

ENDINGS = tuple(E.REASONS)    # the rules' four, then those the crew and the cards bring


def dist(a, b):
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


def step_toward(a, b):
    """One sector from a toward b: along the longer axis, x on a tie."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    if dx == 0 and dy == 0:
        return a
    if abs(dx) >= abs(dy):
        return (a[0] + (1 if dx > 0 else -1), a[1])
    return (a[0], a[1] + (1 if dy > 0 else -1))


def lit_lamps(mask):
    return [p for i, p in enumerate(P.LAMPS) if mask >> i & 1]


def lamp_route(a, b, mask, slow=1):
    """Turns for news from a to b through the lamps, or None if none are lit.

    The spec's min over lit lamps x, y of dist(a, x) + 1 + dist(y, b) splits
    into two separate minimums, which is what the ROM should do.
    """
    lit = lit_lamps(mask)
    if not lit:
        return None
    return (slow * min(dist(a, x) for x in lit) + 1
            + slow * min(dist(y, b) for y in lit))


def delay(s, ship, mask):
    """How many turns the news of sector s takes to reach the ship."""
    d = dist(s, ship)
    via = lamp_route(s, ship, mask)
    if via is not None:
        d = min(d, via)
    return min(d, MAX_DELAY)


def port_delay(p, q, mask):
    """How old port q's own news of port p is.

    Ports hear of each other only by passing traffic, which is slower than a
    ship that flies straight there. Without this, news carried by the ship
    could never be fresher than what the buyer already has, and NEWS would
    never pay (see `docs/decisions.md`, K).
    """
    d = PORT_NEWS_SLOW * dist(p, q)
    via = lamp_route(p, q, mask, PORT_NEWS_SLOW)
    if via is not None:
        d = min(d, via)
    return min(d, MAX_DELAY)


class Snapshot:
    """What the history keeps of one turn: what the player can learn."""
    __slots__ = ("offsets", "short", "jobs", "patrol", "sable", "wake", "lamps", "sable_free")

    def __init__(self, s):
        self.offsets = tuple(tuple(r) for r in s.offsets)
        self.short = tuple(s.short)
        self.jobs = tuple(s.jobs)
        self.patrol = s.patrol
        self.sable = s.sable["ship"] if hasattr(s, "sable") else None
        self.sable_free = hasattr(s, "sable") and s.sable["owed"] == 0
        self.wake = s.wake
        self.lamps = s.lamps

    def price(self, port, good):
        return price_of(port, good, self.offsets[port][good], self.short[port])


def price_of(port, good, offset, short=None):
    """A port's price. `short` is the port's shortage, (good, extra) or None."""
    base = P.BASE_PRICE[good][port]
    if not base:
        return 0
    extra = short[1] if short and short[0] == good else 0
    return max(1, base + offset) + extra


def can_be_short(port, good):
    """A shortage needs a port that buys the good and does not make it."""
    return P.BASE_PRICE[good][port] and (good, port) not in P.SELLS


class Job:
    __slots__ = ("dest", "units", "pay", "due")

    def __init__(self, dest, units, pay, due):
        self.dest, self.units, self.pay, self.due = dest, units, pay, due

    def __repr__(self):
        return f"Job(to {P.PORTS[self.dest][0]}, {self.units}u, {self.pay}, by {self.due})"


class Game:
    def __init__(self, seed, level=None):
        self.rng = Rng(seed)
        self.seed = self.rng.s                # as the ending shows it (decisions 19)
        self.level = 1 if level is None else level
        self.turn = 1
        self.ship = P.PORTS[P.HALFWAY][1]
        self.fuel, self.hull = FUEL_START, HULL_START
        self.credit = CREDIT_START
        self.owed = LOAN_START if level is None else LOANS[level]
        self.goods = [0] * P.N_GOODS          # units of each good aboard
        self.cargo_jobs = []                  # jobs taken, not yet delivered
        self.news = []                        # (port, turn bought), a unit each
        self.offsets = [[0] * P.N_GOODS for _ in range(P.N_PORTS)]
        self.short = [None] * P.N_PORTS        # (good, extra) or None
        self.hold_max, self.fuel_max = HOLD_MAX, FUEL_MAX
        self.jobs = [None] * P.N_PORTS
        self.patrol = P.PATROL_BEAT[0]
        self.beat_i, self.beat_dir = 1, 1     # the beat sector it heads for next
        self.chase = 0
        self.cool = COOL_TURNS                # it leaves a new ship alone at first (decisions 25)
        self.wake = P.WAKE_START
        self.lamps = P.LAMPS_LIT_AT_START
        self.docked = False
        self.dock_turn = 0
        self.goal = None                      # Sable's: where it is going (sable.py)
        self.over = None
        self.inspections = 0
        self.log = []
        # The cards (decisions 28): story flags, each crew member's trust and
        # who has gone, the cards shown this game (bit i, card i), and the card
        # waiting for an answer.
        from . import sable as S
        self.sable = S.start(level)
        self.sable_paid = None                # the turn Sable paid off its loan
        self.sable_log = []
        self.flags = 0
        self.trust = [E.TRUST_START] * len(E.CREW)
        self.gone = 0
        self.shown = 0
        self.card = None
        # Start the world: seeded prices and a first job board, then a history
        # of 16 copies, as if nothing had changed before the game began.
        for i in range(P.N_PORTS):
            for g in range(P.N_GOODS):
                if P.BASE_PRICE[g][i]:
                    self.offsets[i][g] = self.rng.below(2 * DRIFT_LIMIT + 1) - DRIFT_LIMIT
        # No two games alike (decisions 22): 1 coin for which other lamp is
        # lit beside Lantern Row, 1 for where the Wake starts, 1 for where on
        # its beat the patrol starts.
        self.lamps = 1 | 2 << self.rng.below(len(P.LAMPS) - 1)
        self.wake = P.WAKE_STARTS[self.rng.below(len(P.WAKE_STARTS))]
        j = self.rng.below(len(P.PATROL_BEAT) - 1)
        self.patrol, self.beat_i, self.beat_dir = P.PATROL_BEAT[j], j + 1, 1
        self._post_jobs()
        snap = Snapshot(self)
        self.history = [snap] * HISTORY       # history[k] is k turns old

    def clone(self):
        """A copy to try moves on. The history's entries never change, so
        they are shared."""
        c = Game.__new__(Game)
        c.__dict__.update(self.__dict__)
        c.rng = Rng(self.rng.s)
        c.goods = list(self.goods)
        c.cargo_jobs = list(self.cargo_jobs)
        c.news = list(self.news)
        c.offsets = [list(r) for r in self.offsets]
        c.short = list(self.short)
        c.jobs = list(self.jobs)
        c.history = list(self.history)
        c.trust = list(self.trust)
        c.sable = dict(self.sable, goods=list(self.sable["goods"]),
                       cargo_jobs=list(self.sable["cargo_jobs"]), news=list(self.sable["news"]))
        c.sable_log = []
        c.log = []
        return c

    # -- what the ship holds -------------------------------------------------

    def hold_used(self):
        return sum(self.goods) + sum(j.units for j in self.cargo_jobs) + len(self.news)

    def room(self):
        return self.hold_max - self.hold_used()

    def port_here(self):
        return P.PORT_AT.get(self.ship)

    def price(self, port, good):
        return price_of(port, good, self.offsets[port][good], self.short[port])

    # -- the player's actions ------------------------------------------------

    def legal(self):
        """Every action the player could take now. Sable will use this too."""
        if self.over:
            return []
        if self.card is not None:
            return [("answer", 0), ("answer", 1)]
        acts = [("wait",)]
        for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
            to = (self.ship[0] + dx, self.ship[1] + dy)
            if 0 <= to[0] < P.W and 0 <= to[1] < P.H and self.fuel >= self.fly_cost(to):
                acts.append(("fly", to))
        port = self.port_here()
        if port is None:
            return acts
        if not self.docked:
            return acts + [("dock",)]
        return acts + self.port_actions(port)

    def port_actions(self, port):
        """What can be done at a port once docked. These do not take a turn."""
        acts = []
        for g in range(P.N_GOODS):
            p = self.price(port, g)
            if (g, port) in P.SELLS and self.room() and self.credit >= p:
                acts.append(("buy", g, min(self.room(), self.credit // p)))
            if p and self.goods[g]:
                acts.append(("sell", g, self.goods[g]))
        if self.fuel < self.fuel_max and self.credit >= FUEL_PRICE:
            acts.append(("refuel", min(self.fuel_max - self.fuel, self.credit // FUEL_PRICE)))
        if port == YARD:
            if self.hold_max == HOLD_MAX and self.credit >= HOLD_UP_PRICE:
                acts.append(("upgrade", "hold"))
            if self.fuel_max == FUEL_MAX and self.credit >= TANK_UP_PRICE:
                acts.append(("upgrade", "tank"))
        if self.hull < HULL_MAX and self.credit >= REPAIR_PRICE:
            acts.append(("repair", min(HULL_MAX - self.hull, self.credit // REPAIR_PRICE)))
        if port == P.COUNTING_HOUSE and self.credit:
            acts.append(("pay", min(self.credit, self.owed)))
        job = self.jobs[port]
        if job and job.units <= self.room() and len(self.cargo_jobs) < MAX_JOBS:
            acts.append(("take",))
        if any(j.dest == port for j in self.cargo_jobs):
            acts.append(("deliver",))
        if self.room() and self.credit >= NEWS_PRICE:
            acts.append(("buynews",))
        if any(src != port for src, _ in self.news):
            acts.append(("sellnews",))
        return acts

    FREE = ("buy", "sell", "refuel", "repair", "pay", "take", "deliver", "buynews", "sellnews",
            "upgrade")

    def fly_cost(self, to):
        return CHOIR_FUEL if to in P.CHOIR else 1

    def act(self, a):
        """Apply one action, then the rest of the turn."""
        assert not self.over, "the game is over"
        kind = a[0]
        port = self.port_here()
        if kind == "answer":
            assert self.card is not None, "no card to answer"
            nxt = E.apply(self, E.DECK.cards[self.card].effects[a[1]])
            self.log.append(("answer", self.card, a[1]))
            self.card = None
            if not self.over:
                self._check_endings()
            if nxt is not None and not self.over:      # an ending first, then the card it led to
                self._show(nxt)
            return
        assert self.card is None, "a card is waiting for an answer"
        self._do(a)
        self.log.append(a)
        if kind in self.FREE:
            self._check_endings()     # paying off the loan ends the game at once
        else:
            self._end_turn()

    def _do(self, a):
        """The action itself, for whichever ship is in the game's fields: the
        player's, or Sable's during Sable's turn (`_sable_turn`)."""
        kind = a[0]
        port = self.port_here()
        if kind == "fly":
            to = a[1]
            assert dist(to, self.ship) == 1, a
            assert 0 <= to[0] < P.W and 0 <= to[1] < P.H, a
            cost = self.fly_cost(to)
            assert self.fuel >= cost, "not enough fuel"
            self.fuel -= cost
            self.ship = to
            self.docked = False
            if to in P.CHOIR and self.rng.chance(CHOIR_HULL_CHANCE):
                self.hull = max(0, self.hull - CHOIR_HULL)
        elif kind == "wait":
            pass
        elif kind == "dock":
            assert port is not None and not self.docked, "no port to dock at"
            self.docked = True
            self.dock_turn = self.turn
        else:
            assert port is not None and self.docked, "not docked"
            if kind == "buy":
                g, n = a[1], a[2]
                assert (g, port) in P.SELLS and 0 < n <= self.room()
                cost = n * self.price(port, g)
                assert cost <= self.credit
                self.credit -= cost
                self.goods[g] += n
                self._push(port, g, n // TRADE_PUSH)
            elif kind == "sell":
                g, n = a[1], a[2]
                p = self.price(port, g)
                assert p and 0 < n <= self.goods[g]
                self.goods[g] -= n
                self._add_credit(n * p)
                self._push(port, g, -(n // TRADE_PUSH))
                sh = self.short[port]
                if sh and sh[0] == g:             # the goods ease the shortage
                    left = sh[1] - SHORT_FILL * n
                    self.short[port] = (g, left) if left > 0 else None
            elif kind == "refuel":
                n = a[1]
                assert 0 < n <= self.fuel_max - self.fuel and n * FUEL_PRICE <= self.credit
                self.fuel += n
                self.credit -= n * FUEL_PRICE
            elif kind == "repair":
                n = a[1]
                assert 0 < n <= HULL_MAX - self.hull and n * REPAIR_PRICE <= self.credit
                self.hull += n
                self.credit -= n * REPAIR_PRICE
            elif kind == "pay":
                n = a[1]
                assert port == P.COUNTING_HOUSE and 0 < n <= min(self.credit, self.owed)
                self.credit -= n
                self.owed -= n
            elif kind == "take":
                job = self.jobs[port]
                assert job and job.units <= self.room() and len(self.cargo_jobs) < MAX_JOBS
                self.cargo_jobs.append(job)
                self.jobs[port] = None
            elif kind == "deliver":
                keep = []
                for j in self.cargo_jobs:
                    if j.dest == port:
                        if self.turn <= j.due:
                            self._add_credit(j.pay)
                    else:
                        keep.append(j)
                assert len(keep) < len(self.cargo_jobs)
                self.cargo_jobs = keep
            elif kind == "upgrade":
                assert port == YARD
                if a[1] == "hold":
                    assert self.hold_max == HOLD_MAX and self.credit >= HOLD_UP_PRICE
                    self.credit -= HOLD_UP_PRICE
                    self.hold_max += HOLD_UP
                else:
                    assert self.fuel_max == FUEL_MAX and self.credit >= TANK_UP_PRICE
                    self.credit -= TANK_UP_PRICE
                    self.fuel_max += TANK_UP
            elif kind == "buynews":
                assert self.room() and self.credit >= NEWS_PRICE
                self.credit -= NEWS_PRICE
                self.news.append((port, self.turn))
            elif kind == "sellnews":
                keep = []
                for src, t in self.news:
                    if src == port:
                        keep.append((src, t))
                    else:
                        self._add_credit(self.news_value(src, t, port))
                assert len(keep) < len(self.news)
                self.news = keep
            else:
                raise ValueError(a)

    def news_value(self, src, bought, port):
        """What news of port src, bought on turn `bought`, fetches at `port`."""
        gain = port_delay(P.PORTS[src][1], P.PORTS[port][1], self.lamps) - (self.turn - bought)
        return max(0, gain) * NEWS_RATE

    def _add_credit(self, n):
        self.credit = min(CREDIT_MAX, self.credit + n)

    def _push(self, port, good, n):
        o = self.offsets[port][good] + n
        self.offsets[port][good] = max(-DRIFT_LIMIT, min(DRIFT_LIMIT, o))

    # -- the rest of the turn ------------------------------------------------

    def _end_turn(self):
        self._sable_turn()
        self._patrol_turn()
        self._world_turn()
        if self.turn % INTEREST_EVERY == 0:
            self.owed += self.owed // 50
            self.sable["owed"] += self.sable["owed"] // 50
        self.history = [Snapshot(self)] + self.history[:HISTORY - 1]
        self.turn += 1
        self._check_endings()
        if not self.over:
            c = E.draw(self)
            if c is not None:
                self._show(c)

    def _show(self, c):
        self.card = c
        self.shown |= 1 << c
        self.log.append(("card", E.DECK.cards[c].id))

    # The ship's own state: what Sable has its own of. Swapped in for Sable's
    # turn, so Sable acts through the player's code (decisions 2).
    SHIP_FIELDS = ("ship", "fuel", "hull", "credit", "owed", "goods", "cargo_jobs", "news",
                   "docked", "dock_turn", "hold_max", "fuel_max", "goal")

    def _swap(self):
        for f in self.SHIP_FIELDS:
            mine = getattr(self, f)
            setattr(self, f, self.sable[f])
            self.sable[f] = mine

    SABLE = True                # the cartridge's test turns Sable off until M6 is built there

    def _sable_turn(self):
        from . import sable as S
        if not self.SABLE:
            return
        self._swap()
        try:
            for _ in range(S.MAX_ACTIONS):
                a = S.choose(self)
                self._do(a)
                self.sable_log.append(a)
                if self.owed == 0 and self.sable_paid is None:
                    self.sable_paid = self.turn
                if a[0] not in self.FREE:
                    break
        finally:
            self._swap()

    def _patrol_turn(self):
        if self.cool:
            self.cool -= 1
        elif dist(self.patrol, self.ship) <= 2:
            self.chase = CHASE_TURNS
        if self.chase:
            self.chase -= 1
            self.patrol = step_toward(self.patrol, self.ship)
        else:
            if self.patrol == P.PATROL_BEAT[self.beat_i]:
                if not 0 <= self.beat_i + self.beat_dir < len(P.PATROL_BEAT):
                    self.beat_dir = -self.beat_dir
                self.beat_i += self.beat_dir
            self.patrol = step_toward(self.patrol, P.PATROL_BEAT[self.beat_i])
        if self.patrol == self.ship and not self.cool:
            self.inspections += 1
            self.credit -= min(self.credit, FINE)
            self.chase, self.cool = 0, COOL_TURNS

    def _world_turn(self):
        for i in range(P.N_PORTS):
            for g in range(P.N_GOODS):
                if P.BASE_PRICE[g][i]:
                    r = self.rng.rand8() & 3
                    o = self.offsets[i][g]
                    if r == 0:
                        o -= 1
                    elif r == 1:
                        o += 1
                    elif r == 2:
                        o -= (o > 0) - (o < 0)     # back toward the base price
                    self.offsets[i][g] = max(-DRIFT_LIMIT, min(DRIFT_LIMIT, o))
        self._shortages()
        self._post_jobs()
        if self.turn % WAKE_EVERY == 0:
            d = self.rng.below(4)
            dx, dy = ((0, -1), (0, 1), (-1, 0), (1, 0))[d]
            to = (self.wake[0] + dx, self.wake[1] + dy)
            if (0 <= to[0] < P.W and 0 <= to[1] < P.H
                    and to not in P.PORT_AT and to not in P.LAMPS):
                self.wake = to

    def _shortages(self):
        """Old shortages fade; then 1 coin for a new one, and if it comes up,
        1 for the port and 1 for the good. It starts only where that port
        buys the good, does not make it, and has no shortage already."""
        for i in range(P.N_PORTS):
            sh = self.short[i]
            if sh:
                left = sh[1] - SHORT_FALL
                self.short[i] = (sh[0], left) if left > 0 else None
        if self.rng.chance(SHORT_CHANCE):
            i = self.rng.below(P.N_PORTS)
            gd = self.rng.below(P.N_GOODS)
            if self.short[i] is None and can_be_short(i, gd):
                self.short[i] = (gd, SHORT_START)

    def _post_jobs(self):
        for i in range(P.N_PORTS):
            job = self.jobs[i]
            here = P.PORTS[i][1]
            if job and self.turn + dist(here, P.PORTS[job.dest][1]) > job.due:
                self.jobs[i] = job = None
            if job is None and self.rng.chance(JOB_POST_CHANCE):
                dest = self.rng.below(P.N_PORTS - 1)
                if dest >= i:
                    dest += 1
                units = 2 + self.rng.below(4)
                d = dist(here, P.PORTS[dest][1])
                self.jobs[i] = Job(dest, units, JOB_PAY * d * (units + 4),
                                   self.turn + 2 * d + 4)

    def _check_endings(self):
        if self.owed == 0:
            self.over = "PAID"
        elif self.hull == 0:
            self.over = "BROKE UP"
        elif self.gone == (1 << len(E.CREW)) - 1:
            self.over = "ALONE"
        elif self._stranded():
            self.over = "STRANDED"
        elif self.turn > LOAN_TURNS and not self._grace():
            self.over = "SEIZED"

    def _grace(self):
        """Docked at the Counting House on the last turn, the ship may still
        pay before it leaves; any turn after that, the Ledger takes it
        (decisions B, 2026-12-01)."""
        return (self.docked and self.port_here() == P.COUNTING_HOUSE
                and self.dock_turn == LOAN_TURNS and self.turn == LOAN_TURNS + 1)

    def _stranded(self):
        if self.fuel >= 1:
            return False
        port = self.port_here()
        if port is None:
            return True
        if self.credit >= FUEL_PRICE:
            return False
        sellable = any(self.goods[g] and self.price(port, g) for g in range(P.N_GOODS))
        deliverable = any(j.dest == port and self.turn <= j.due for j in self.cargo_jobs)
        news = any(src != port and self.news_value(src, t, port) for src, t in self.news)
        return not (sellable or deliverable or news)

    # -- the screen ----------------------------------------------------------

    def line2(self):
        """The chart's second text line: gauges and the turn. 24 characters at most."""
        s = f"F{self.fuel} H{self.hull} C{self.hold_used()} ${self.credit} TURN {self.turn}"
        if len(s) > 24:
            s = s.replace("TURN ", "T")
        return s

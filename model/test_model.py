"""Tests for the rules model.  python3 -m pytest model  (or python3 -m model.test_model)"""

import random

from . import game as G
from . import news as N
from . import places as P
from .players import Careful, Careless, play
from .rng import Rng

ALL = [(x, y) for y in range(P.H) for x in range(P.W)]


def test_rng_is_a_16_bit_lfsr():
    r = Rng(0)
    assert r.s == 1                      # zero would lock the register
    seen = set()
    for _ in range(70000):
        r.step()
        seen.add(r.s)
    assert len(seen) == 65535            # maximal length: every state but 0
    a, b = Rng(1234), Rng(1234)
    assert [a.rand8() for _ in range(50)] == [b.rand8() for _ in range(50)]
    assert all(0 <= Rng(s).below(9) < 9 for s in range(1, 500))


def test_same_seed_same_game():
    for seed in (1, 77, 4242):
        a, b = play(seed, Careful), play(seed, Careful)
        assert a.log == b.log and a.over == b.over and a.credit == b.credit
        assert a.rng.s == b.rng.s


def test_delay_is_distance_without_lamps():
    for s in ALL:
        for ship in ALL[::7]:
            assert G.delay(s, ship, 0) == min(G.dist(s, ship), G.MAX_DELAY)


def test_lamp_route_matches_the_spec_formula():
    """The spec's min over pairs of lit lamps, done the cheap way."""
    for mask in range(1, 16):
        lit = G.lit_lamps(mask)
        for s in ALL:
            for ship in ALL[::5]:
                brute = min(G.dist(s, a) + 1 + G.dist(b, ship) for a in lit for b in lit)
                assert G.lamp_route(s, ship, mask) == brute
                assert G.delay(s, ship, mask) == min(G.dist(s, ship), brute, G.MAX_DELAY)


def test_interest_every_five_turns():
    g = G.Game(5)
    while g.turn <= 5:
        g.act(("wait",))
    assert g.owed == G.LOAN_START + G.LOAN_START // 50


def test_patrol_walks_its_beat_and_back():
    g = G.Game(9)
    g.ship = (7, 7)                      # far away: no chase
    beat = P.PATROL_BEAT
    g.patrol, g.beat_i, g.beat_dir = beat[0], 1, 1   # a new game starts it anywhere on the beat
    seen = []
    for _ in range(2 * len(beat)):
        g._patrol_turn()
        seen.append(g.patrol)
    assert seen[:len(beat) - 1] == beat[1:]
    assert seen[len(beat) - 1] == beat[-2]   # turned round at Halfway


def test_inspection_fines_once_then_cools():
    g = G.Game(3)
    assert g.cool == G.COOL_TURNS       # a new ship is left alone at first
    g.ship = g.patrol = (3, 2)
    g.chase, g.cool = 1, 0
    g.credit = 500
    g._patrol_turn()
    assert g.inspections == 1 and g.credit == 500 - G.FINE and g.cool == G.COOL_TURNS
    for _ in range(G.COOL_TURNS - 1):
        g.patrol = g.ship
        g._patrol_turn()
    assert g.inspections == 1


def test_report_follows_the_definition():
    rnd = random.Random(1)
    for seed in range(1, 60):
        g = G.Game(seed)
        p = Careless(seed)
        for _ in range(rnd.randrange(5, 30)):
            if g.over:
                break
            g.act(p.choose(g))
        rep = N.report(g, "patrol")
        ks = [k for k in range(16) if G.delay(g.history[k].patrol, g.ship, g.lamps) <= k]
        assert rep == ((g.history[ks[0]].patrol, ks[0]) if ks else None)


def test_overlays_have_64_levels():
    g = play(11, Careful)
    for name in N.OVERLAYS:
        o = N.overlay(g, name)
        assert len(o) == 64 and set(o) <= {N.DIM, N.MIDDLE, N.BRIGHT}
    rep = N.report(g, "patrol")
    if rep:
        o = N.overlay(g, "DANGER")
        assert o[rep[0][1] * 8 + rep[0][0]] == N.BRIGHT


def check_invariants(g):
    assert 0 <= g.fuel <= g.fuel_max
    assert 0 <= g.hull <= G.HULL_MAX
    assert 0 <= g.hold_used() <= g.hold_max
    assert 0 <= g.credit <= G.CREDIT_MAX
    assert g.owed >= 0
    assert all(abs(o) <= G.DRIFT_LIMIT for row in g.offsets for o in row)
    assert len(g.history) == G.HISTORY
    assert 0 <= g.ship[0] < 8 and 0 <= g.ship[1] < 8
    assert len(g.line2()) <= 24, g.line2()


def test_random_legal_play_never_breaks_a_rule():
    rnd = random.Random(2)
    for seed in range(1, 400):
        g = G.Game(seed)
        while not g.over:
            check_invariants(g)
            g.act(rnd.choice(g.legal()))
        check_invariants(g)
        assert g.over in G.ENDINGS


def test_shortage_fades_as_the_forecast_says():
    """Decisions 18: the extra falls SHORT_FALL a turn, so the news can be aged."""
    g = G.Game(5)
    port, good = next((i, gd) for i in range(P.N_PORTS) for gd in range(P.N_GOODS)
                      if G.can_be_short(i, gd))
    G.SHORT_CHANCE, saved = 0, G.SHORT_CHANCE
    try:
        g.short[port] = (good, G.SHORT_START)
        g.history = [G.Snapshot(g)] + g.history[:G.HISTORY - 1]
        for t in range(1, 12):
            g.act(("wait",))
            want = max(0, G.SHORT_START - G.SHORT_FALL * t)
            sh = g.short[port]
            assert (sh[1] if sh else 0) == want
    finally:
        G.SHORT_CHANCE = saved


def test_forecast_ages_a_heard_shortage():
    g = G.Game(5)
    port, good = next((i, gd) for i in range(P.N_PORTS) for gd in range(P.N_GOODS)
                      if G.can_be_short(i, gd))
    snap = G.Snapshot(g)
    object.__setattr__(snap, "short", tuple((good, 40) if i == port else None
                                            for i in range(P.N_PORTS)))
    g.history = [snap] * G.HISTORY
    k = N.sector_delay(g, P.PORTS[port][1])
    plain = G.price_of(port, good, snap.offsets[port][good])
    for trip in range(6):
        extra = max(0, 40 - G.SHORT_FALL * (k + trip))
        assert N.forecast(g, port, good, trip) == plain + extra


def test_upgrades_once_each_at_the_yard():
    g = G.Game(3)
    g.ship, g.credit, g.docked = P.PORTS[G.YARD][1], 1000, True
    assert ("upgrade", "hold") in g.legal() and ("upgrade", "tank") in g.legal()
    g.act(("upgrade", "hold"))
    g.act(("upgrade", "tank"))
    assert g.hold_max == G.HOLD_MAX + G.HOLD_UP and g.fuel_max == G.FUEL_MAX + G.TANK_UP
    assert g.credit == 1000 - G.HOLD_UP_PRICE - G.TANK_UP_PRICE
    assert not any(a[0] == "upgrade" for a in g.legal())
    assert g.turn == 1                   # free while docked


def test_oracle_pays_where_careful_does_not():
    from .players import Oracle
    # a seed the careful captain loses and the oracle pays: there is one early
    assert any(play(s, Careful).over != "PAID" and play(s, Oracle).over == "PAID"
               for s in range(1, 15))


def test_new_games_differ():
    """Decisions 22: lamps, the Wake and the patrol's start vary by seed."""
    starts = {(G.Game(s).lamps, G.Game(s).wake, G.Game(s).patrol) for s in range(1, 200)}
    assert len(starts) > 20
    for s in range(1, 200):
        g = G.Game(s)
        assert g.lamps & 1 and bin(g.lamps).count("1") == 2
        assert g.patrol in P.PATROL_BEAT


def test_levels_set_the_loan():
    assert [G.Game(1, lv).owed for lv in range(3)] == list(G.LOANS)


def test_last_turn_grace():
    """Docked at the Counting House on the last turn: pay, or be seized on
    the next turn. Never longer."""
    g = G.Game(4)
    g.ship, g.turn, g.credit = P.PORTS[P.COUNTING_HOUSE][1], G.LOAN_TURNS, 0
    g.act(("dock",))
    assert g.over is None and g.turn == G.LOAN_TURNS + 1
    g.act(("wait",))
    assert g.over == "SEIZED"
    g = G.Game(4)
    g.ship, g.turn, g.credit = P.PORTS[P.COUNTING_HOUSE][1], G.LOAN_TURNS, 5000
    g.act(("dock",))
    g.act(("pay", g.owed))
    assert g.over == "PAID"


def test_careful_pays_most_games():
    """A guard while the numbers are tuned. M1 wants every seed (decisions B)."""
    paid = sum(play(s, Careful).over == "PAID" for s in range(1, 201))
    assert paid >= 130


def test_careless_does_not_pay():
    assert not any(play(s, Careless).over == "PAID" for s in range(1, 201))


if __name__ == "__main__":
    for name, f in list(globals().items()):
        if name.startswith("test_"):
            f()
            print("ok", name)


def test_line1_fits():
    for p in P.PORTS:
        assert len(P.name(p[1])) <= 14
    for seed in range(1, 40):
        g = G.Game(seed)
        p = Careful(seed)
        while not g.over:
            for name in N.OVERLAYS:
                for y in range(P.H):
                    for x in range(P.W):
                        line = N.line1(g, (x, y), name)
                        assert len(line) <= 24, line
                        f = N.fact(g, (x, y), name)
                        assert not f or line.endswith(" " + f)
            g.act(p.choose(g))


# -- the cards (decisions 28) ---------------------------------------------------

from . import events as E    # noqa: E402


def docked_at(g, port):
    g.ship = P.PORTS[port][1]
    g.docked = True


def test_sure_card_draws_no_coin():
    g = G.Game(3)
    docked_at(g, 3)                                     # Fort Patience
    s = g.rng.s
    assert E.draw(g) == E.DECK.ids["fort-hail"]
    assert g.rng.s == s


def test_pool_draw_takes_two_coins_or_one():
    g = G.Game(5)
    g.ship, g.docked = (4, 2), False                    # open space
    pool = [c.index for c in E.DECK.cards
            if not c.lead and not c.sure and c.matches(g)]
    assert pool
    s = g.rng.s
    c = E.draw(g)
    r = G.Rng(s)
    first = r.rand8()
    if first < E.EVENT_CHANCE:
        assert c == pool[r.below(len(pool))]
    else:
        assert c is None
    assert g.rng.s == r.s


def test_answer_leads_on_and_clamps():
    g = G.Game(3)
    docked_at(g, 3)
    g._show(E.DECK.ids["fort-hail"])
    assert g.legal() == [("answer", 0), ("answer", 1)]
    g.act(("answer", 0))                                # THE WAR IS OVER
    assert g.card == E.DECK.ids["fort-laugh"]
    g.act(("answer", 0))                                # I'LL FETCH IT
    assert g.card is None and g.flags >> E.DECK.flags.index("fetch") & 1
    g.trust[3] = 3
    E.apply(g, [(E.E_TRUST + 3, 3), (E.E_FUEL, 6), (E.E_CREDIT, -127)])
    assert g.trust[3] == 3 and g.fuel <= g.fuel_max and g.credit >= 0


def test_endings_by_flag():
    g = G.Game(3)
    g.over = "PAID"
    assert E.DECK.ending(g)[1].when_src == []
    g.flags |= 1 << E.DECK.flags.index("peace")
    assert E.DECK.ending(g)[1].when_src == ["peace"]
    g.gone = 15
    g.over = None
    g._check_endings()
    assert g.over == "ALONE"


def test_deck_fits_the_screen():
    for c in E.DECK.cards:
        assert len(E.wrap(c.text)) <= 3, c.id
        assert all(len(w) <= 22 for w in c.words), c.id
    for e in E.DECK.endings:
        assert len(E.wrap(e.text)) <= 3, e.reason


# -- the ship's log (decisions N) ----------------------------------------------

from . import log as L       # noqa: E402


def test_log_round_trip_and_refusals():
    from .players import Careful
    seen = 0
    for seed in range(1, 120):
        g = G.Game(seed)
        p = Careful(seed)
        while not g.over:
            if L.can_log(g):
                c = L.code(g)
                assert len(c) == L.LENGTH and len(L.shown(c)) == 22
                r = L.restore(c)
                assert r is not None
                assert (r.turn, r.fuel, r.hull, r.goods, r.lamps, r.trust, r.gone, r.flags) == \
                       (g.turn, g.fuel, g.hull, g.goods, g.lamps | 1, g.trust, g.gone, g.flags & 255)
                assert r.credit == g.credit // 10 * 10 and r.owed >= g.owed > r.owed - 10
                assert r.ship == P.PORTS[P.COUNTING_HOUSE][1] and r.docked
                bad = c[:7] + L.ALPHABET[(L.ALPHABET.index(c[7]) + 1) % 32] + c[8:]
                assert L.read(bad) is None
                seen += 1
            g.act(p.choose(g))
    assert seen > 50


# -- Sable (M6, decisions 29) ------------------------------------------------

def test_sable_plays_by_the_rules_and_races():
    """Sable's actions go through the player's own code (Game._do asserts each
    rule), it is the same game twice from a seed, and it pays off its loan
    in some games, never more than it owed."""
    from .players import Careful
    paid = 0
    for seed in range(1, 60):
        a, b = play(seed, Careful), play(seed, Careful)
        assert a.sable_log == b.sable_log and a.turn == b.turn
        assert all(x[0] in ("fly", "wait", "dock") + G.Game.FREE for x in a.sable_log)
        paid += a.sable_paid is not None
        if a.sable_paid:
            assert a.sable["owed"] == 0
    assert 5 < paid < 50


def test_history_keeps_sable():
    g = G.Game(7)
    for _ in range(6):
        g.act(("wait",))
    assert g.history[0].sable == g.sable["ship"]
    assert g.history[0].sable_free == (g.sable["owed"] == 0)


# -- multi-sector course plotting (decisions 31) -----------------------------

def test_course_step_skirts_choir():
    """Counting House (1,1) -> Halfway (3,4) and -> Fort Patience (0,6) skirt
    the Choir without adding distance."""
    for start, dest in [((1, 1), (3, 4)), ((3, 4), (1, 1)),
                        ((1, 1), (0, 6)), ((0, 6), (1, 1))]:
        pos, path = start, [start]
        while pos != dest:
            nxt = G.course_step(pos, dest)
            assert G.dist(pos, nxt) == 1
            assert G.dist(nxt, dest) == G.dist(pos, dest) - 1
            pos = nxt
            path.append(pos)
        assert not any(p in P.CHOIR for p in path), (start, dest, path)


def test_course_stop_rules():
    """Autopilot stops on arrival, low fuel mid-course, patrol fine, or card."""
    no_cards = (1 << len(E.DECK.cards)) - 1
    # Arrival (3 sectors from Halfway (3,4) to Plenty (5,5))
    g = G.Game(7)
    g.shown = no_cards
    g.fuel = 20
    hops, reason = g.fly_course((5, 5))
    assert hops == 3 and reason == "ARRIVED" and g.ship == (5, 5)

    # Low fuel stops mid-course before leaving ship stranded in empty space
    g = G.Game(7)
    g.shown = no_cards
    g.fuel = 4
    hops, reason = g.fly_course((7, 7))   # 7 sectors away; stops at fuel <= 2
    assert hops == 2 and reason == "LOWFUEL" and g.fuel == 2

    # Fuel 2, destination port 2 sectors away: final hop is allowed when nxt == dest
    g = G.Game(7)
    g.shown = no_cards
    g.ship = (3, 5)
    g.fuel = 2
    g.patrol, g.cool = (0, 0), 3
    hops, reason = g.fly_course((5, 5))   # Plenty, 2 sectors east of (3,5)
    assert hops == 2 and reason == "ARRIVED" and g.ship == (5, 5) and g.fuel == 0

    # Patrol inspection stops the course
    g = G.Game(7)
    g.ship = (3, 3)
    g.patrol, g.cool = (3, 3), G.COOL_TURNS
    assert g.course_next((1, 1), started=True) == ("stop", "PATROL")

    # An active event card stops the course
    g = G.Game(7)
    g.card = 0
    assert g.course_next((5, 5), started=True) == ("stop", "CARD")


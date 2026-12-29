"""Tests for Option B polish (decisions 31):
  1. Live left difficulty switch (SWCHB bit 6) toggling SCANLINES / FLICKER
     across Title (with live redraw), Chart (preserving chart flicker), and Port.
  2. Multi-sector course plotting (autopilot): Choir-avoiding path matching
     model/game.py bit-for-bit, arrival, low-fuel auto-stop, patrol-fine
     auto-stop, player cancel mid-course, and event-card auto-stop.

Run:  python3 tests/test_polish.py
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
sys.path.insert(0, HERE)

from labtest import Lab, report      # noqa: E402
from font import G as FONT           # noqa: E402
from model import game as GM         # noqa: E402
from model import places as P        # noqa: E402
from model import events as E        # noqa: E402
from test_chart import ROM, SYM, M2Game, settle  # noqa: E402

LEDGER = 3
SNDB = 7
AUTO_POS = 0x42
L_PATROL = 0x24
L_EV = 0x74


def step(lab, left_a=False, **kw):
    lines = lab.run.frame(left_a=left_a, **kw)
    if lines != 262:
        lab.bad_frames.append((lab.n, lines))
    lab.n += 1


def press(lab, left_a=False, **kw):
    for _ in range(3):
        step(lab, left_a=left_a, **kw)
    for _ in range(3):
        step(lab, left_a=left_a)


def wait_title(lab, left_a=False, limit=60):
    for _ in range(limit):
        if lab.z("room") == 0 and lab.z("clearing") == 0 and lab.z("tstep") >= 12 and lab.z("tdirty") == 0:
            return True
        step(lab, left_a=left_a)
    return False


def wait_port(lab, left_a=False, limit=200):
    for _ in range(limit):
        if (lab.z("room") == 2 and lab.z("clearing") == 0
                and lab.z("psel") != 0xFF and lab.z("plines") == 0 and lab.z("plines", 1) == 0):
            return True
        step(lab, left_a=left_a)
    return False


def start_game(seed_frames=40, suppress_cards=True):
    lab = Lab(ROM, SYM)
    for _ in range(seed_frames):
        step(lab)
    press(lab, fire=True)
    # Wait for chart room to finish dealing
    for _ in range(400):
        step(lab)
        if lab.z("room") == 1 and lab.z("clearing") == 0 and lab.z("over") == 0 and settle(lab, limit=1):
            break
    assert settle(lab), "chart did not settle after start"
    seed = lab.z("seed") | (lab.z("seed", 1) << 8)
    g = M2Game(seed, 1)
    if suppress_cards:
        # Mark all cards as already shown (no non-again cards fire)
        nbytes = (len(E.DECK.cards) + 7) // 8
        for i in range(nbytes):
            lab.m.e3ram[LEDGER][L_EV + 3 + i] = 0xFF
        g.shown = (1 << len(E.DECK.cards)) - 1
    return lab, g


def move_cursor(lab, target):
    """Push stick to move cursor from current sector to target (x, y)."""
    tx, ty = target
    while True:
        cur = lab.z("cursor")
        cx, cy = cur & 7, cur >> 3
        if (cx, cy) == (tx, ty):
            break
        if cx < tx:
            lab.press("R")
        elif cx > tx:
            lab.press("L")
        elif cy < ty:
            lab.press("D")
        else:
            lab.press("U")
    assert settle(lab)


def rom_auto(lab):
    return lab.m.e3ram[SNDB][AUTO_POS]


def wait_course(lab, limit=1200):
    """Run frames until autopilot clears (or room changes), recording visited sectors."""
    seen = [lab.z("ship")]
    for _ in range(limit):
        lab.frame()
        s = lab.z("ship")
        if s != seen[-1]:
            seen.append(s)
        if lab.z("room") != 1:
            return seen, "ROOM"
        if (rom_auto(lab) == 0xFF and lab.z("tstage") == 0 and lab.z("nwork") == 0
                and lab.z("ldirty") == 0 and lab.z("lstate") == 0
                and not any(lab.z("pdirty", i) for i in range(4))):
            return seen, "DONE"
    return seen, "TIMEOUT"


def check_parity(lab, g):
    ship = lab.z("ship")
    rx, ry = ship & 7, ship >> 3
    credit = lab.z("credit") | (lab.z("credit", 1) << 8)
    owed = lab.z("owed") | (lab.z("owed", 1) << 8)
    rng = lab.z("rng") | (lab.z("rng", 1) << 8)
    errs = []
    if (rx, ry) != g.ship:
        errs.append(f"ship {(rx, ry)} != {g.ship}")
    if lab.z("turn") != g.turn:
        errs.append(f"turn {lab.z('turn')} != {g.turn}")
    if lab.z("fuel") != g.fuel:
        errs.append(f"fuel {lab.z('fuel')} != {g.fuel}")
    if lab.z("hull") != g.hull:
        errs.append(f"hull {lab.z('hull')} != {g.hull}")
    if credit != g.credit:
        errs.append(f"credit {credit} != {g.credit}")
    if owed != g.owed:
        errs.append(f"owed {owed} != {g.owed}")
    if rng != g.rng.s:
        errs.append(f"rng {rng:04X} != {g.rng.s:04X}")
    return errs


def test_diff_switch(results):
    lab = Lab(ROM, SYM)
    ok = wait_title(lab, left_a=False)
    t0 = lab.text(73, FONT).strip()
    f0 = lab.z("flicker")
    # Flip left difficulty switch to A -> flicker
    for _ in range(3):
        step(lab, left_a=True)
    ok &= wait_title(lab, left_a=True)
    t1 = lab.text(73, FONT).strip()
    f1 = lab.z("flicker")
    # Flip back to B -> scanlines
    for _ in range(3):
        step(lab, left_a=False)
    ok &= wait_title(lab, left_a=False)
    t2 = lab.text(73, FONT).strip()
    f2 = lab.z("flicker")
    # Enter Chart, flip switch to A (chart stays flicker=1, picture bit0 becomes 1)
    press(lab, left_a=False, fire=True)
    for _ in range(400):
        step(lab, left_a=False)
        if (lab.z("room") == 1 and lab.z("clearing") == 0 and lab.z("over") == 0
                and lab.z("ckstep") >= 40 and lab.z("tstage") == 0 and lab.z("nwork") == 0):
            break
    for _ in range(4):
        step(lab, left_a=True)
    f_chart = lab.z("flicker")
    # Suppress cards so docking goes straight to Port
    nbytes = (len(E.DECK.cards) + 7) // 8
    for i in range(nbytes):
        lab.m.e3ram[LEDGER][L_EV + 3 + i] = 0xFF
    # Dock at Halfway -> enter Port (should inherit flicker=1 from switch flip on Chart)
    press(lab, left_a=True, fire=True)
    ok &= wait_port(lab, left_a=True)
    f_port_a = lab.z("flicker")
    # Flip switch back to B live inside Port -> flicker=0 immediately
    for _ in range(3):
        step(lab, left_a=False)
    f_port_b = lab.z("flicker")

    good = (ok and f0 == 0 and "SCANLINES" in t0
            and f1 == 1 and "FLICKER" in t1
            and f2 == 0 and "SCANLINES" in t2
            and f_chart == 1 and f_port_a == 1 and f_port_b == 0)
    results.append((good, f"left difficulty switch: title ({f0}:{t0} -> {f1}:{t1} -> {f2}:{t2}), "
                          f"chart={f_chart}, port ({f_port_a}->{f_port_b})"))
    lab.finish(results)


def test_course_arrival_and_choir(results):
    lab, g = start_game(40, suppress_cards=True)
    # Give enough fuel for round trip and keep patrol clear
    g.fuel = 20
    lab.m.ram[lab.sym["fuel"] & 0x7F] = 20
    g.patrol, g.cool = (7, 0), 3
    lab.m.e3ram[LEDGER][L_PATROL] = 7
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 3

    # Leg 1: Halfway (3,4) -> Counting House (1,1)
    move_cursor(lab, (1, 1))
    lab.press(fire=True)
    seen1, status1 = wait_course(lab)
    hops1, reason1 = g.fly_course((1, 1))
    errs1 = check_parity(lab, g)
    choir_hit1 = [s for s in seen1 if (s & 7, s >> 3) in P.CHOIR]

    # Leg 2: Counting House (1,1) -> Halfway (3,4) (would hit Choir without skirting!)
    g.patrol, g.cool = (7, 0), 3
    lab.m.e3ram[LEDGER][L_PATROL] = 7
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 3
    move_cursor(lab, (3, 4))
    lab.press(fire=True)
    seen2, status2 = wait_course(lab)
    hops2, reason2 = g.fly_course((3, 4))
    errs2 = check_parity(lab, g)
    choir_hit2 = [s for s in seen2 if (s & 7, s >> 3) in P.CHOIR]

    good = (status1 == "DONE" and reason1 == "ARRIVED" and not errs1 and not choir_hit1
            and status2 == "DONE" and reason2 == "ARRIVED" and not errs2 and not choir_hit2)
    results.append((good, f"course round-trip CH<->HW: leg1 {hops1} hops ({status1}, choir={choir_hit1}, errs={errs1}); "
                          f"leg2 {hops2} hops ({status2}, choir={choir_hit2}, errs={errs2})"))
    lab.finish(results)


def test_course_low_fuel(results):
    lab, g = start_game(55, suppress_cards=True)
    g.fuel = 4
    lab.m.ram[lab.sym["fuel"] & 0x7F] = 4
    g.patrol, g.cool = (0, 0), 3
    lab.m.e3ram[LEDGER][L_PATROL] = 0
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 3

    move_cursor(lab, (7, 7))
    lab.press(fire=True)
    seen, status = wait_course(lab)
    hops, reason = g.fly_course((7, 7))
    errs = check_parity(lab, g)
    line1 = lab.text(64, FONT).strip()

    good = (status == "DONE" and reason == "LOWFUEL" and hops == 2
            and not errs and line1 == "STOPPED: LOW FUEL")
    results.append((good, f"course low-fuel stop: hops={hops}, reason={reason}, line1={line1!r}, errs={errs}"))
    lab.finish(results)


def test_course_patrol_fine(results):
    lab, g = start_game(63, suppress_cards=True)
    # Place patrol at (3,2) with cool=0, beat_i=0 -> within 2 of (3,3) after hop 1, chases onto (3,3) and fines!
    g.patrol, g.beat_i, g.beat_dir, g.chase, g.cool = (3, 2), 0, 1, 0, 0
    lab.m.e3ram[LEDGER][L_PATROL + 0] = 3 + 2 * 8
    lab.m.e3ram[LEDGER][L_PATROL + 1] = 0
    lab.m.e3ram[LEDGER][L_PATROL + 2] = 1
    lab.m.e3ram[LEDGER][L_PATROL + 3] = 0
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 0

    move_cursor(lab, (3, 1))
    lab.press(fire=True)
    seen, status = wait_course(lab)
    hops, reason = g.fly_course((3, 1))
    errs = check_parity(lab, g)
    line1 = lab.text(64, FONT).strip()

    good = (status == "DONE" and reason == "PATROL" and hops == 1
            and not errs and line1 == "PATROL FINED $50")
    results.append((good, f"course patrol-fine stop: hops={hops}, reason={reason}, line1={line1!r}, errs={errs}"))
    lab.finish(results)


def test_course_cancel(results):
    lab, g = start_game(44, suppress_cards=True)
    g.patrol, g.cool = (7, 0), 3
    lab.m.e3ram[LEDGER][L_PATROL] = 7
    lab.m.e3ram[LEDGER][L_PATROL + 4] = 3

    start_ship = lab.z("ship")
    move_cursor(lab, (1, 1))
    lab.press(fire=True)
    # Wait until hop 1 finishes and chart is in the inter-hop pause
    for _ in range(120):
        lab.frame()
        if (lab.z("ship") != start_ship and lab.z("tstage") == 0 and lab.z("nwork") == 0
                and lab.z("ldirty") == 0 and lab.z("lstate") == 0
                and not any(lab.z("pdirty", i) for i in range(4))):
            break
    ship_after_1 = lab.z("ship")
    active_before = rom_auto(lab) != 0xFF
    # Press Fire once to cancel (must NOT re-plot!)
    lab.press(fire=True)
    lab.frames(40)
    cancelled = rom_auto(lab) == 0xFF and lab.z("ship") == ship_after_1

    results.append((active_before and cancelled,
                    f"course fire cancel: active_before={active_before}, auto=${rom_auto(lab):02X}, stayed={lab.z('ship') == ship_after_1}"))
    lab.finish(results)


def test_course_stops_on_card(results):
    lab, g = start_game(48, suppress_cards=False)
    # Put ship at (1,6), ensure lamp 2 at (2,6) is dark and parts=1 -> dark-lamp sure card pops on hop 1!
    g.ship = (1, 6)
    g.lamps = 0b0011       # lamp 2 (bit 2, at (2,6)) is dark
    g.goods[P.PARTS] = 1
    lab.m.ram[lab.sym["ship"] & 0x7F] = 1 + 6 * 8
    lab.m.ram[lab.sym["lamps"] & 0x7F] = 0b0011
    lab.m.ram[(lab.sym["goods"] & 0x7F) + P.PARTS] = 1
    lab.m.ram[lab.sym["cursor"] & 0x7F] = 1 + 6 * 8
    settle(lab)

    # Plot course to (4,6) crossing dark lamp (2,6)
    move_cursor(lab, (4, 6))
    lab.press(fire=True)
    seen, status = wait_course(lab)
    opened_card = (status == "ROOM" and lab.z("room") == 3)
    # Wait for card to finish drawing, choose right ("FLY ON"), return to Chart
    for _ in range(200):
        lab.frame()
        if lab.z("room") == 3 and lab.z("clearing") == 0 and lab.z("cstep") == 32:
            break
    lab.press("R")
    lab.press(fire=True)
    for _ in range(200):
        lab.frame()
        if lab.z("room") == 1 and lab.z("clearing") == 0 and settle(lab, limit=1):
            break
    ship_after_card = lab.z("ship")
    lab.frames(40)
    stayed = (rom_auto(lab) == 0xFF and lab.z("ship") == ship_after_card and ship_after_card == (2 + 6 * 8))

    results.append((opened_card and stayed,
                    f"course card stop: opened_card={opened_card}, auto=${rom_auto(lab):02X}, ship={ship_after_card & 7},{ship_after_card >> 3}"))
    lab.finish(results)


def main():
    results = []
    test_diff_switch(results)
    test_course_arrival_and_choir(results)
    test_course_low_fuel(results)
    test_course_patrol_fine(results)
    test_course_cancel(results)
    test_course_stops_on_card(results)
    report(results)


if __name__ == "__main__":
    main()

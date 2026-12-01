"""M2: the chart, driven by the joystick beside the model.

    python3 tests/test_chart.py [--games N] [--steps N]

Each game: set sail from the title at a different frame (so a different
seed), then push the stick and fire at random. After every push the ROM's
state, its two text lines and every dot of the map's symbols must match the
model's. The model plays without the patrol and without the Choir's coin
for the hull, which come with the world's turn in M3 and M4.
"""
import argparse
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
from labtest import Lab, report      # noqa: E402
from make_font import G as FONT      # noqa: E402
from model import game as GM         # noqa: E402
from model import places as P        # noqa: E402
import map as MAP                    # noqa: E402

ROM = os.path.join(HERE, "..", "build", "collateral.bin")
SYM = os.path.join(HERE, "..", "build", "collateral.sym")
LEVEL_OF_ROM = {0: 1, 1: 2, 2: 0}    # the ROM's NORMAL, HARD, EASY; the model's index
MSG = {k: i + 1 for i, (k, _) in enumerate(MAP.MESSAGES)}
MSG_TEXT = {i + 1: m for i, (_, m) in enumerate(MAP.MESSAGES)}


class M2Game(GM.Game):
    """The model as far as M2 goes: no patrol yet."""

    def _patrol_turn(self):
        pass


def settle(lab, limit=400):
    """Frames until the room has drawn everything it owes."""
    for _ in range(limit):
        done = (lab.z("over") != 0xFF and lab.z("ckstep") >= 40 and lab.z("ldirty") == 0
                and not any(lab.z("pdirty", i) for i in range(4)))
        if done:
            return True
        lab.frame()
    return False


def sector_icon(g, s):
    if s == g.ship:
        return "ship"
    if s in P.PORT_AT:
        return "port"
    if s in P.LAMPS:
        return "lamp" if g.lamps >> P.LAMPS.index(s) & 1 else "dark"
    return "blank"


def expected_symbols(g, cursor, blink):
    lit = set()
    for y in range(8):
        for x in range(8):
            rows = MAP.icon_rows(sector_icon(g, (x, y)))
            if blink and cursor == (x, y):
                rows = ["".join("#" if "#" in (a, b) else "." for a, b in zip(r, c))
                        for r, c in zip(rows, MAP.CURSOR)]
            for r, row in enumerate(rows):
                for k, ch in enumerate(row):
                    if ch == "#":
                        lit.add((x * 12 + k, y * 7 + r))
    return lit


def rom_symbols(lab):
    lit = set()
    sym = lab.sym
    for bank, top in ((1, 0), (2, 28)):
        ram = lab.m.e3ram[bank]
        for c in range(12):
            base = (sym[f"SYM{c}"] - 0xF000) & 0x3FF
            for i in range(28):
                b = ram[base + i]
                line = top + 27 - i
                for bit in range(8):
                    if b & (0x80 >> bit):
                        lit.add((c * 8 + bit, line))
    return lit


def line1(g, cursor, msg):
    if msg:
        return MSG_TEXT[msg]
    return P.name(cursor)


def play(seed_frame, steps, rnd, results, label, script=None):
    lab = Lab(ROM, SYM)
    lab.frames(seed_frame)
    lab.press(fire=True)                 # SET SAIL
    if not settle(lab):
        results.append((False, f"{label}: the chart never settled"))
        return lab
    seed = lab.z("seed") | lab.z("seed", 1) << 8
    g = M2Game(seed, LEVEL_OF_ROM[lab.z("level")])
    cursor, msg = g.ship, 0
    bad = []

    def check(step):
        ship = lab.z("ship")
        got = {"ship": (ship & 7, ship >> 3), "fuel": lab.z("fuel"), "hull": lab.z("hull"),
               "turn": lab.z("turn"), "credit": lab.z("credit") | lab.z("credit", 1) << 8,
               "owed": lab.z("owed") | lab.z("owed", 1) << 8, "lamps": lab.z("lamps"),
               "cursor": (lab.z("cursor") & 7, lab.z("cursor") >> 3), "msg": lab.z("msg")}
        want = {"ship": g.ship, "fuel": g.fuel, "hull": g.hull, "turn": g.turn,
                "credit": g.credit, "owed": g.owed, "lamps": g.lamps, "cursor": cursor, "msg": msg}
        for k in want:
            if got[k] != want[k]:
                bad.append(f"step {step}: {k} ROM {got[k]} model {want[k]}")
        t1, t2 = lab.text(64, FONT).rstrip(), lab.text(72, FONT).rstrip()
        if t1 != line1(g, cursor, msg):
            bad.append(f"step {step}: line 1 ROM {t1!r} model {line1(g, cursor, msg)!r}")
        if t2 != g.line2():
            bad.append(f"step {step}: line 2 ROM {t2!r} model {g.line2()!r}")
        if rom_symbols(lab) != expected_symbols(g, cursor, lab.z("blink")):
            bad.append(f"step {step}: the map's symbols differ")

    # what a new game deals before its first turn
    w = (lab.z("wake") & 7, lab.z("wake") >> 3)
    p = (lab.z("patrol") & 7, lab.z("patrol") >> 3)
    if (w, p, lab.z("beati")) != (g.wake, g.patrol, g.beat_i):
        bad.append(f"deal: Wake, patrol, beat ROM {(w, p, lab.z('beati'))} model {(g.wake, g.patrol, g.beat_i)}")
    check(0)
    plan = []
    for step in range(1, steps + 1):
        if g.over:
            break
        if not plan and script:
            plan = list(script)
            script = None
        if not plan:
            if rnd.random() < 0.6:
                # steer to the ship or a sector next to it, then fire
                x, y = g.ship
                to = rnd.choice([(x, y), (x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)])
                to = (min(7, max(0, to[0])), min(7, max(0, to[1])))
                cx, cy = cursor
                plan = (["R"] * (to[0] - cx) + ["L"] * (cx - to[0])
                        + ["D"] * (to[1] - cy) + ["U"] * (cy - to[1]) + ["F"])
            else:
                plan = [rnd.choice("UDLRF")]
        a = plan.pop(0)
        if a == "F":
            lab.press(fire=True)
            if cursor == g.ship:
                if g.ship in P.PORT_AT:
                    msg = MSG["PORT"]
                else:
                    g.act(("wait",))
                    msg = 0
            elif GM.dist(cursor, g.ship) == 1:
                if g.fuel >= g.fly_cost(cursor):
                    g.act(("fly", cursor))
                    msg = 0
                else:
                    msg = MSG["FUEL"]
            else:
                msg = MSG["REACH"]
            if g.over:
                msg = MSG[g.over if g.over != "SEIZED" else "SEIZED"]
        else:
            lab.press(a)
            dx, dy = {"U": (0, -1), "D": (0, 1), "L": (-1, 0), "R": (1, 0)}[a]
            to = (cursor[0] + dx, cursor[1] + dy)
            if 0 <= to[0] < 8 and 0 <= to[1] < 8:
                cursor, msg = to, 0
        if not settle(lab):
            bad.append(f"step {step}: the chart never settled")
            break
        check(step)
        if len(bad) > 6:
            break
    results.append((not bad, f"{label}: seed {seed}, {g.turn - 1} turns, ended {g.over or 'playing'}"
                     + ("" if not bad else "; " + "; ".join(bad[:6]))))
    return lab


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--games", type=int, default=4)
    ap.add_argument("--steps", type=int, default=120)
    a = ap.parse_args()
    GM.CHOIR_HULL_CHANCE = 0                # the Choir's coin for the hull: M3
    rnd = random.Random(2026)
    results = []
    lab = None
    for n in range(a.games):
        lab = play(40 + 37 * n, a.steps, rnd, results, f"game {n + 1}")
        lab.finish(results)
    # Wait out the loan at sea: seized on the turn after the last.
    lab = play(55, 60, rnd, results, "waiting out the loan", script="DF" + "F" * 40)
    lab.finish(results)
    report(results)


if __name__ == "__main__":
    main()

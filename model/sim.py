"""Play many games with each captain and report how they end.

    python3 -m model.sim                 # 10,000 seeds each
    python3 -m model.sim --games 500
    python3 -m model.sim --trace 42      # one careful game, turn by turn

M1 is done when the careful captain pays the loan from every seed, the
careless one mostly does not, and a game is 30 to 45 turns (spec, "Milestones").
"""

import argparse
from collections import Counter

from . import game as G
from .players import Careful, Careless, Oracle, Planner, play


def run(player_cls, seeds):
    endings, turns, paid_turns, inspections, credit_left = Counter(), [], [], 0, []
    losses = []
    for seed in seeds:
        g = play(seed, player_cls)
        endings[g.over] += 1
        turns.append(g.turn - 1)
        inspections += g.inspections
        if g.over == "PAID":
            paid_turns.append(g.turn - 1)
            credit_left.append(g.credit)
        else:
            losses.append((seed, g.over, g.owed))
    return endings, turns, paid_turns, inspections, credit_left, losses


def pct(n, d):
    return f"{100 * n / d:.1f}%" if d else "-"


def spread(xs):
    if not xs:
        return "-"
    xs = sorted(xs)
    q = lambda f: xs[min(len(xs) - 1, int(f * len(xs)))]
    return f"min {xs[0]}, 10% {q(.1)}, median {q(.5)}, 90% {q(.9)}, max {xs[-1]}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--games", type=int, default=10000)
    ap.add_argument("--trace", type=int, help="print one careful game")
    ap.add_argument("--oracle", type=int, default=0,
                    help="also play this many seeds with the planner and the oracle (about 2 s a game)")
    args = ap.parse_args()
    if args.trace is not None:
        g = play(args.trace, Careful, trace=True)
        print(g.over, "turn", g.turn - 1, "owed", g.owed, "credit", g.credit)
        return
    seeds = range(1, args.games + 1)
    plan = [(Careful, seeds), (Careless, seeds)]
    if args.oracle:
        plan.append((Planner, range(1, args.oracle + 1)))
        plan.append((Oracle, range(1, args.oracle + 1)))
    for cls, seeds in plan:
        endings, turns, paid, insp, left, losses = run(cls, seeds)
        n = len(seeds)
        print(f"{cls.name}: {n} games")
        for e in G.ENDINGS:
            print(f"  {e:9} {endings[e]:6}  {pct(endings[e], n)}")
        print(f"  game length   {spread(turns)}")
        print(f"  paid on turn  {spread(paid)}")
        print(f"  credit left   {spread(left)}")
        print(f"  inspections   {insp / n:.2f} a game")
        if cls is not Careless and losses:
            print(f"  first losses  {losses[:8]}")
        print()


if __name__ == "__main__":
    main()

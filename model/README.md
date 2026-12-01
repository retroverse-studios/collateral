# The model

M1 of the spec: the rules of Collateral in Python, in whole numbers. It is the reference. When the ROM and this model differ, one of them has a bug.

```
python3 -m model.sim                  # 10,000 games with each captain
python3 -m model.sim --games 500
python3 -m model.sim --trace 42       # one careful game, turn by turn
python3 -m model.sim --games 500 --oracle 200   # and the oracle on 200 seeds
python3 -m pytest model               # the tests
```

## Files

| File | What |
| --- | --- |
| `places.py` | The fixed map: ports, lamps, the Choir, the Wake, goods and base prices, the patrol's beat. The deck compiler will read it too |
| `rng.py` | The seeded coin: a 16-bit LFSR, the 16-bit form of SwipeVerse's |
| `game.py` | The state and the rules of a turn, with every number to tune at the top |
| `news.py` | What the player knows: delay, the history, reports of the patrol and the Wake, the four overlays |
| `players.py` | A careless captain and a careful one, who see only what `news.py` lets them, and the oracle, which tries every next port on copies of the game and so sees the coins to come: the ceiling of what a player could do |
| `sim.py` | Plays many games and reports how they end |
| `test_model.py` | The tests |

## What is in, and what is not yet

In: the map, flying, fuel, the Choir, hull, the loan and its interest, docking as a turn with free trading while docked, upgrades at Tonne's Yard, prices that drift, shortages that fade, trade, jobs, news and history (16 turns), lamps in the delay, news as cargo, the patrol with its beat, chase and inspections, the Wake's drift, the four overlays, line 2 of the chart, four endings.

Not yet: Sable (M6), event cards and flags (M5), crew trust, relighting a lamp, salvage at the Wake, quiet cargo. History records Sable as nowhere.

## The order of a turn, and of the coins

The ROM has to draw the coins in the same order or the two drift apart. `game.py`'s header has the full list. In short: the player's action (1 coin for a flight into the Choir), the patrol (none), each traded price in port order (1 coin each), shortages (1 coin, and 2 more if one comes up), each empty job board in port order (1 coin, and 2 more if it posts a job), the Wake every 4th turn (1), interest every 5th turn, the history, then the endings. A new game draws a coin for each traded price, then posts the first job boards.

## Where the numbers stand, 2026-12-01

With the provisional numbers in `game.py` (prices three times the first table, 300 credits to start, a loan of 1,250, the bigger hold at 150), docking as one turn with free trading while docked (decisions 15), shortages (18) and the lamps one a quarter (L):

| | Oracle, 400 games | Careful, 2,000 | Careless, 2,000 |
| --- | --- | --- | --- |
| Loan paid | 99.2% | 72% | 0% |
| Seized | 0.8% | 28% | 27% |
| Stranded | 0% | 0.4% | 73% |
| Paid on turn | median 27, 10% to 90%: 21 to 34 | median 29, 24 to 37 | |

The oracle sees the coins to come, so it is the most any player could do. Every seed the careful captain lost at a loan of 1,000 the oracle paid, so those losses were the captain's, not the rules'. The loan went up to 1,250 to bring the oracle's games near 30 turns. At 1,500 the oracle paid 92% (median turn 32) and the careful captain 52%.

Nobody buys the bigger hold, even at 75 credits. The hold does fill (93% of purchases after turn 10), but the careful captain makes about 1.6 trade runs a game, so 8 more units do not pay for the trip to the Yard in the corner. The upgrade will matter once there are more, shorter runs.

The spec's numbers (200 credits, 1,500 owed) gave the careful captain 0%. The spec's test for M1 is that the careful captain pays from every seed. It does not yet. See `docs/decisions.md`, B, K and L.

The careful captain is a heuristic, not the best play. Its losses miss by little (often under 300 credits), and it makes only one or two trade runs a game. A better captain would raise the figure without any change to the rules, so tune the captain and the numbers together.

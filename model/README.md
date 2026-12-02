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
| `events.py` | The event cards and endings from `deck/deck.toml`: conditions and effects compiled to bytes, the draw, an answer's effects (decisions 28) |
| `log.py` | The ship's log: the code the Counting House gives, and the game it puts back (decisions N) |
| `sable.py` | Sable, the rival captain: its plan (jobs, trade runs, paying its loan) and its next action, applied through the player's code (decisions 29) |
| `players.py` | A careless captain and a careful one, who see only what `news.py` lets them, and the oracle, which tries every next port on copies of the game and so sees the coins to come: the ceiling of what a player could do. The story captain goes where cards are waiting, for the deck's proof (`rom/tools/deck.py`) |
| `sim.py` | Plays many games and reports how they end |
| `test_model.py` | The tests |

## What is in, and what is not yet

In: the map, flying, fuel, the Choir, hull, the loan and its interest, docking as a turn with free trading while docked, upgrades at Tonne's Yard, prices that drift, shortages that fade, trade, jobs, news and history (16 turns), lamps in the delay, the patrol with its beat, chase and inspections, the Wake's drift, the four overlays, line 2 of the chart. The event cards (M5): story flags, the crew's trust and leaving, relighting a lamp and salvage at the Wake by a card, the crate as quiet cargo, and seven ways to end. Answers that reach the world (the patrol, a shortage, Sable's credit) and sixteen flags, eight of them what the world remembers (decisions 30).

Sable (M6, decisions 29): races the player to pay its own loan, taking jobs and trading. The history records Sable's sector and whether it still owes. A crew member who has gone does not yet make their gauge cost more.

## The order of a turn, and of the coins

The ROM has to draw the coins in the same order or the two drift apart. `game.py`'s header has the full list. In short: the player's action (1 coin for a flight into the Choir), the patrol (none), each traded price in port order (1 coin each), shortages (1 coin, and 2 more if one comes up), each empty job board in port order (1 coin, and 2 more if it posts a job), the Wake every 4th turn (1), interest every 5th turn, the history, then the endings, then the draw of a card (0 coins for a story beat, else 1 for whether a pool card shows and 1 for which). An answer draws none. A new game draws a coin for each traded price, then 1 for the second lit lamp, 1 for where the Wake starts and 1 for where the patrol starts on its beat, then posts the first job boards.

## Where the numbers stand, 2026-12-02

Provisional numbers in `game.py`: prices three times the first table, 300 credits to start, the bigger hold at 150. Docking is one turn and trading while docked is free (decisions 15); shortages fade (18); the lamps stand one a quarter (L); a new game varies the second lamp, the Wake and the patrol's start (22). A ship that docks at the Counting House on turn 40 may still pay before it leaves (decisions B). The patrol leaves a new ship alone for three turns (25).

The three levels (decisions 22), loan paid:

| Level, owed | Oracle, 300 games | Planner, 300 | Careful, 2,000 | Careless, 2,000 |
| --- | --- | --- | --- | --- |
| EASY, 1,000 | 100% (median turn 24) | 86% | 88% (turn 26) | 0% |
| NORMAL, 1,250 | 99% (turn 27) | 69% | 72% (turn 29); 77% with the cards (turn 27) | 0% |
| HARD, 1,500 | 93% (turn 32) | 37% | 52% (turn 33) | 0% |

The oracle sees the coins to come, so it is the most any player could do. Every seed the careful captain lost at a loan of 1,000 the oracle paid, so those losses were the captain's, not the rules'.

The planner (decisions 21) is meant to stand for a good player: it plans like the oracle in worlds rebuilt from what the ship knows. It does not yet beat the careful captain it builds on. Old news makes detours look better than they turn out, so it chases them. Three fixes so far: jobs the ship already holds are dropped from its imagined worlds, it fuels up before a trip, and it goes home once it can pay. Still open: imagined worlds that let prices drift for as long as the news is old, and paying down the loan whenever it passes the Counting House, as the careful captain does.

Nobody buys the bigger hold, even at 75 credits. The hold does fill (93% of purchases after turn 10), but the careful captain makes about 1.6 trade runs a game, so 8 more units do not pay for the trip to the Yard in the corner. The upgrade will matter once there are more, shorter runs.

The spec's numbers (200 credits, 1,500 owed) gave the careful captain 0%. The spec's test for M1 is that the careful captain pays from every seed. It does not yet. See `docs/decisions.md`, B, K and L.

The careful captain is a heuristic, not the best play. Its losses miss by little (often under 300 credits), and it makes only one or two trade runs a game. A better captain would raise the figure without any change to the rules, so tune the captain and the numbers together.

# The game cartridge

Collateral itself, as it is built: a 128K 3E cartridge on the lab kit. `../m0/chart/` was the test ROM that proved the chart; this grew from it.

```
make            # build/collateral.bin
make test       # plays it with the joystick beside the model (tests/test_game.py)
make check      # the atari-2600 checker: timing and screenshots
```

In Stella or another emulator, set the cartridge type to 3E: a 3E cartridge cannot be told from its size.

## What works (M2 and M3: the chart and the ports)

- **The title.** SET SAIL, LEVEL (NORMAL, HARD, EASY) and PICTURE (scanlines or flicker). The seed is the count of frames since power on when fire is pressed on SET SAIL, so no two games are alike (decisions 22).
- **A new game** as the model deals one: the loan for the level, every price's starting drift, the second lamp, the Wake, the patrol's start, and the first job boards.
- **The chart.** The real map from `model/places.py`: rings for ports, a star for a lit lamp, a small cross for a dark one, the Choir in amber, the ship. The cursor's corners blink round its sector. The stick moves the cursor; fire flies to a sector next to the ship for a fuel (two into the Choir, with a coin for the hull), waits a turn on the ship's own, or docks at a port.
- **The world's turn.** After every action, as the model: each price drifts by a coin, shortages fade and start, job boards expire and post, the Wake drifts, interest is charged. It runs in stages, a few frames for a turn.
- **The port.** Docking is the turn; everything in port is free (decisions 15). One line for each thing the port offers: each good it trades, refuel, repair, PAY at the Counting House, BIGGER HOLD or TANK at Tonne's Yard, the job on its board, LEAVE. Up and down choose, left and right change the amount, which starts at the useful one (decisions 19), fire does it. Jobs for the port are delivered on arrival. Prices move as you trade, and selling into a shortage eases it.
- **The endings.** Paid, broken up, stranded or seized, in the model's order. Line 1 says how close a loss was: "SEIZED: 126 SHORT". A ship that docks at the Counting House on turn 40 may still pay (decisions B).

`make test` (`tests/test_game.py`) plays whole games: it flies to ports, docks, trades, refuels, takes jobs and pays. After every push it checks the state, the ledger in RAM bank 3 (every price's drift, the shortages, the boards, the jobs aboard), every line of text on the screen, and on the chart every dot of the map, against the model. The model plays without the patrol, which comes with M4.

Not yet: news and the patrol and the overlays (M4), event cards (M5), Sable (M6), the ship's log code (decisions N).

## How it is laid out

| Slice | What |
| --- | --- |
| 0 | The title room, and the kit's table of rooms (`ROOMTAB_SLICE`) |
| 2 | The kit's data slice (no help pages) |
| 3 | The chart room: input, drawing the symbols, the kernel's set-up |
| 4 | The chart kernel's image, copied into RAM banks 1 and 2 |
| 5 | The rules: the coin, a new game and the world's turn in stages |
| 6 | The words: every line of text the chart and the port show |
| 7 | The port room |
| 63 | The fixed slice: the kit, the two kernels' entries, `CkCopy`, `RamLoad`, `CkPatch`, `FarCall` |

| RAM bank | What |
| --- | --- |
| 0 | The kit's picture |
| 1, 2 | The chart's kernel and its symbols |
| 3 | The ledger: each price's drift, the shortages, the nine job boards, the jobs aboard (`src/main.asm`) |

**The game's state** is in zero page from `ROOMZP`, before either room's own variables, so it lasts while the player moves between rooms (`src/main.asm`).

**FarCall** (fixed slice) runs a routine in another slice and comes back, so a room's code is not limited to its own 2K. The `FAR` macro sets it up. It gives back X and Y but not A. The rules and the words are reached this way.

**The ledger** is cartridge RAM, which only the fixed slice can reach. `RamLoad` copies a piece of it into zero page and `CkCopy` copies it back, so the rules work on the world a record at a time in `buf`.

**The coin** is the model's 16-bit register, eight steps at a time by two tables of 256: the eight bits shifted out are the low byte's own, so the steps collapse to `s' = (s >> 8) ^ T[s & $FF]`. Checked against the model for all 65,535 states.

**Zero page is full.** The chart room has 3 bytes to spare and the port room 2, with the stack 13 bytes deep at most. Scratch that lasts one unit borrows the kit's bytes that only its text routines use (`chart_zp.inc`).

**The symbols** are drawn into the kernel's RAM banks a pair of sectors at a time, because two 12-dot sectors share three bytes (`ChPair`). The room builds the pair's 21 bytes in zero page and `CkCopy` copies them in: it takes zero page as a source, since any slice can read it.

**Everything the map shows comes from the model.** `tools/map.py` writes the tables from `model/places.py` and `model/game.py`: what is in each sector, the names, the loans, the Wake's starts, the patrol's beat, the starting numbers. Change the model and rebuild.

## Measured

| | Ticks of 64 cycles |
| --- | --- |
| Building a port line | 39.8 |
| A piece of the kernel's copy | 36.3 |
| Building a chart line | 32.2 |
| Setting up the port | 31.3 |
| A pair of sectors | 30.7 |
| A stage of a new game | 28.1 |
| Half a line of text | 27.5 |
| A stage of the world's turn | 19.9 |

Every unit asks for its measured time and 2 more. Every frame is 262 lines in every test.

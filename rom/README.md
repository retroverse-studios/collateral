# The game cartridge

Collateral itself, as it is built: a 128K 3E cartridge on the lab kit. `../m0/chart/` was the test ROM that proved the chart; this grew from it.

```
make            # build/collateral.bin
make test       # plays it with the joystick beside the model (tests/test_game.py)
make check      # the atari-2600 checker: timing and screenshots
```

In Stella or another emulator, set the cartridge type to 3E: a 3E cartridge cannot be told from its size.

## What works (M2 to M7 and v1.1 polish)

- **The title.** SET SAIL, LEVEL (NORMAL, HARD, EASY) and PICTURE (scanlines or flicker). The seed is the count of frames since power on when fire is pressed on SET SAIL, so no two games are alike (decisions 22).
- **A new game** as the model deals one: the loan for the level, every price's starting drift, the second lamp, the Wake, the patrol's start, and the first job boards.
- **The chart.** The real map from `model/places.py`: rings for ports, a star for a lit lamp, a small cross for a dark one, the Choir in amber, the ship. The cursor's corners blink round its sector. The stick moves the cursor; fire flies to a sector next to the ship for a fuel (two into the Choir, with a coin for the hull), waits a turn on the ship's own, or docks at a port.
- **The world's turn.** After every action, as the model: each price drifts by a coin, shortages fade and start, job boards expire and post, the Wake drifts, interest is charged. It runs in stages, a few frames for a turn.
- **The port.** Docking is the turn; everything in port is free (decisions 15). The header is the port and what is owed, then the gauges and the turn (decisions 26). One line for each thing the port offers: each good it trades, refuel, repair, PAY at the Counting House, BIGGER HOLD or TANK at Tonne's Yard, the job on its board, LEAVE. Up and down choose, left and right change the amount, which starts at the useful one (decisions 19), fire does it. Jobs for the port are delivered on arrival. Prices move as you trade, and selling into a shortage eases it.
- **The patrol and the news (M4).** The Ledger's cutter walks its beat, chases, fines and cools, in the world's turn. It leaves a new ship alone for its first three turns (decisions 25). Every turn is filed in a 16-turn history (RAM bank 4), and the delay of every sector from the ship is worked out (bank 5). The chart shows the patrol and the Wake where they were last reported. SELECT steps four overlays: danger round the patrol's report, the age of each sector's news, the known prices of the good most aboard, and the lamps' reach (decisions 24). Line 1 says what the overlay knows of the sector under the cursor: `PATROL 3T`, `6T OLD`, `$54 3T`, a shortage's extra when you could get there (`ORE +40`), `3T NOT 7T` for what the lamps save (decisions 27).
- **The endings.** Paid, broken up, stranded or seized, in the model's order. Line 1 says how close a loss was: "SEIZED: 126 SHORT". A ship that docks at the Counting House on turn 40 may still pay (decisions B).

`make test` (`tests/test_game.py`) plays whole games: it flies to ports, docks, trades, refuels, takes jobs and pays. After every push it checks the state, the ledger in RAM bank 3 (every price's drift, the shortages, the boards, the jobs aboard), every line of text on the screen, and on the chart every dot of the map, against the model. It checks the patrol, the history, the delay map, the reports and the overlays the same way.

- **The cards (M5).** After every turn, as the model draws them, a card may come up: the card room shows the gauges as bands, a picture, the words and two answers (decisions 28). Left and right choose, and the bands the answer would move brighten; fire gives it. Its effects, then the endings, then the card it leads to, or back to the chart, or on into the port if the ship just docked. Every ending is a screen of its own: its picture, the cartridge's line of how it ended, and the deck's four lines. Fire goes to the title.

`make` packs `deck/deck.toml` and proves it by playing the model (`tools/deck.py`): it stops if a card can never be shown or an ending never reached. The test plays the cards too: every line of the card screen, the answer chosen, and the cards' state in the ledger, against the model. A game draws few cards, so the test also puts every card up and gives each answer, then plays on (decisions 30).

- **The ship's log (decisions N).** At the Counting House, with no jobs aboard, SHIP'S LOG shows a code of 19 characters. On the title, FROM THE SHIP'S LOG takes it back: the stick sets the letters, fire sails. The chart reads it before it deals (`src/log.inc`): a new world from the code's seed, then the ship as the code has it, docked at the Counting House. A code that fails its check goes back to the title, which says so.
- **The seed (decisions 19).** Every ending's last line is the game's seed and level. Once a game has been played, the title's first entry offers SAIL AGAIN: the same seed again.

- **Sable (M6; decisions 29).** After every action Sable takes its turn first: it plans from the prices it has heard, from its own sector, trades, takes the job where it docks, refuels and pays its own loan at the Counting House. Its ship is swapped into the game's ship fields for its turn (`src/sable.inc`, `sable_act.inc`). The chart shows it as a diamond where it was last reported. When word that it has paid in full reaches the ship, a card says so, and the endings know.

- **Course plotting and live display switch (v1.1; decisions 31).** Firing on any distant sector on the chart plots a multi-sector course (`src/auto.inc`, slice 23; state in RAM bank 7 at `$42-$43`). The ship flies one turn at a time with a brief beat between hops, skirting the Choir when an equal-length clear step exists, and stops automatically on arrival, an event card or ending, a patrol fine (`PATROL FINED $50`), low fuel mid-course (`STOPPED: LOW FUEL`), or any stick/button press. Flipping the console's left difficulty switch (`SWCHB` bit 6) toggles scanlines and flicker live across all rooms (`src/sound.inc`, `DiffSwitch`), updating the Title's `PICTURE` line on screen while keeping the chart kernel's symbols flickering.

`make test` runs `tests/test_polish.py` (course plotting and live difficulty switch) and `tests/test_game.py` (full games, Sable, Ship's Log round-trip, all 39 cards and 74 answers, SAIL AGAIN, and all 7 sound cues) against the Python model.

## How it is laid out

| Slice | What |
| --- | --- |
| 0 | The title room, and the kit's table of rooms (`ROOMTAB_SLICE`) |
| 2 | The kit's data slice (no help pages) |
| 3 | The chart room: input, drawing the symbols, the kernel's set-up |
| 4 | The chart kernel's image, copied into RAM banks 1 and 2 |
| 5 | The rules: the coin, a new game, the world's turn in stages, the patrol |
| 6 | The words: every line of text the chart and the port show |
| 7 | The port room |
| 8 | The news: the history, the delay map, the reports, the overlays, line 1's facts |
| 9 | The card room: the bands, the picture, the words |
| 10 | The events: how a turn ends (`EvEnds`, `Stranded`) and the draw, as the turn's last stages, with each card's conditions |
| 11-13 | The cards' words and effects, 14 a slice (`tools/deck.py`) |
| 14 | The endings |
| 15, 16 | The pictures, six a slice (`tools/pics.py`) |
| 17 | The ship's log: making a code, reading it, the ship put back, and typing it on the title |
| 18, 19 | Sable's turn: the swap, what Sable knows and its plan; then choosing and a port's actions |
| 20 | The chart's symbols, a pair of sectors at a time (moved out of the chart's slice for room) |
| 21 | The sound: the effects, a frame of them at a time, and the live left difficulty switch (`src/sound.inc`) |
| 22 | An answer's effects, the ship's and the world's (`src/effects.inc`, decisions 30) |
| 23 | Multi-sector course plotting / autopilot (`src/auto.inc`, decisions 31) |
| 63 | The fixed slice: the kit, the two kernels' entries, `CkCopy`, `RamLoad`, `CkPatch`, `FarCall`, `Snd` |

| RAM bank | What |
| --- | --- |
| 0 | The kit's picture |
| 1, 2 | The chart's kernel and its symbols |
| 3 | The ledger: each price's drift, the shortages, the patrol, the Wake, the nine job boards, the jobs aboard, the cards' state: story flags, trust, who has gone, the cards shown, word of Sable, the flags 8-15, and a note that a card has lit a lamp (`src/main.asm`) |
| 4 | The history: the ledger's first 42 bytes for each of the last 16 turns |
| 5 | What the ship knows: each sector's delay, rings of where the patrol and the Wake were, the market's known prices, the age of the Wake's report |
| 6 | The ship's log: the code typed on the title, and its bytes once read |
| 7 | Sable's knowledge: each price as Sable has heard it, worked out at the start of its turn; at $40, the sound's two bytes; and at $42, autopilot's destination and hop timer |

**The game's state** is in zero page from `ROOMZP`, before either room's own variables, so it lasts while the player moves between rooms (`src/main.asm`).

**FarCall** (fixed slice) runs a routine in another slice and comes back, so a room's code is not limited to its own 2K. The `FAR` macro sets it up. It gives back X and Y but not A. The rules and the words are reached this way.

**The sound** is one effect at a time on channel 0, a run of notes (`src/sound.inc`). A room calls `Snd` in the fixed slice with Y = an effect to start one, or Y = $FF once a frame, before its units, to play the next frame of it. The chart, the port and the title start the flying, docking, cash and sailing sounds; the card room starts a card's, and over an ending the sound slice plays the win (PAID) or the loss instead. The port plays its frame in its second spell, as fire in its first may already have started one. The test counts each effect as it starts and fails if one is never heard.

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

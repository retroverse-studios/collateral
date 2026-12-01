# The game cartridge

Collateral itself, as it is built: a 128K 3E cartridge on the lab kit. `../m0/chart/` was the test ROM that proved the chart; this grew from it.

```
make            # build/collateral.bin
make test       # drives it with the joystick beside the model (tests/test_chart.py)
make check      # the atari-2600 checker: timing and screenshots
```

In Stella or another emulator, set the cartridge type to 3E: a 3E cartridge cannot be told from its size.

## What works (M2, the chart)

- **The title.** SET SAIL, LEVEL (NORMAL, HARD, EASY) and PICTURE (scanlines or flicker). The seed is the count of frames since power on when fire is pressed on SET SAIL, so no two games are alike (decisions 22).
- **A new game** as the model deals one: the loan for the level, and by the seeded coin, which second lamp is lit, where the Wake starts and where the patrol starts on its beat.
- **The chart.** The real map from `model/places.py`: rings for ports, a star for a lit lamp, a small cross for a dark one, the Choir in amber, the ship. The cursor's corners blink round its sector.
- **Moving.** The stick moves the cursor a sector a push. Fire on a sector next to the ship flies there for a fuel (two into the Choir). Fire on the ship's own sector waits a turn, or at a port says ports come next.
- **The lines.** Line 1 names the sector under the cursor, or says why fire did nothing. Line 2 is the model's `line2()`: `F12 H16 C0 $300 TURN 1`.
- **The loan.** Interest every 5 turns. Stranded with no fuel away from a port; seized after turn 40.

`make test` plays seven games from different seeds and checks after every push that the ROM's state, both lines of text and every dot of the map's symbols match the model. The model plays without the patrol and without the Choir's coin for the hull, which come with the world's turn.

Not yet: ports (M3), the world's turn and its coins, news, the patrol and the overlays (M4), event cards (M5), Sable (M6), the ship's log code (decisions N).

## How it is laid out

| Slice | What |
| --- | --- |
| 0 | The title room, and the kit's table of rooms (`ROOMTAB_SLICE`) |
| 2 | The kit's data slice (no help pages) |
| 3 | The chart room: input, drawing the symbols, the kernel's set-up |
| 4 | The chart kernel's image, copied into RAM banks 1 and 2 |
| 5 | The game: a new game, the rules of a turn, the words of the two lines |
| 63 | The fixed slice: the kit, the two kernels' entries, `CkCopy`, `CkPatch`, `FarCall` |

**The game's state** is in zero page from `ROOMZP`, before either room's own variables, so it lasts while the player moves between rooms (`src/main.asm`).

**FarCall** (fixed slice) runs a routine in another slice and comes back, so a room's code is not limited to its own 2K. The `FAR` macro sets it up. The game's slice holds what the rooms share. The fixed slice has 1 byte left: anything more that must live there has to come out of something else.

**The symbols** are drawn into the kernel's RAM banks a pair of sectors at a time, because two 12-dot sectors share three bytes (`ChPair`). The room builds the pair's 21 bytes in zero page and `CkCopy` copies them in: it takes zero page as a source, since any slice can read it.

**Everything the map shows comes from the model.** `tools/map.py` writes the tables from `model/places.py` and `model/game.py`: what is in each sector, the names, the loans, the Wake's starts, the patrol's beat, the starting numbers. Change the model and rebuild.

## Measured

| | Ticks of 64 cycles |
| --- | --- |
| A piece of the kernel's copy | 36.3 |
| Building a line of text | 31.1 |
| A pair of sectors | 30.5 |
| Half a line of text | 26.0 |
| A piece of a new game | 17.2 |

Every unit asks for its measured time and 2 more. Every frame is 262 lines in every test.

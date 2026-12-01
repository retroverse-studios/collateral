# Test ROM 2: a colour a sector

The spec's M0, test 2. Can the chart give each of its 64 sectors its own colour? It can, in two emulators.

![Danger overlay, two frames laid together](docs-look-danger.png)

## Build and run

```
make            # build/chart.bin, a 32K 3E cartridge
make check      # the atari-2600 checker: timing, screenshots
python3 ../../kit/tools/run_rom.py build/chart.bin build/chart.sym --frames 400 fire@20 fire@170
```

Press fire on the menu to open the room. Fire switches between the danger and news-age overlays. In Stella, set the cartridge type to 3E and turn phosphor on.

The menu's second entry, SCANLINES OR FLICKER, switches the kit's picture (`KIT_DISPLAY_SWITCH`). Scanlines, at power on, draw the whole menu every frame, each dot one line tall with a dark line under it. Flicker draws half the columns a frame, with solid dots, and wants phosphor on. The chart room itself always flickers: its kernel draws the symbols half a frame each, timed for the players' flicker places, so it turns flicker on when it starts and the menu puts the player's choice back. A chart that does not flicker needs a kernel of its own (`docs/decisions.md`, 12).

## How it works

`src/ck_image.inc` has the whole story in its header. In short:

- The kernel runs from cartridge RAM. The room copies it into RAM banks 1 and 2 when it starts, 64 bytes a unit, over about 16 frames.
- A colour line stores the background colour 8 times, 4 cycles apart, which is one 12-dot sector each. The opcode of each store (`sta`, `stx` or `sty`) picks one of three colours held in A, X and Y. Changing an overlay rewrites only those 64 opcodes (twice, for even and odd frames).
- Symbol lines between the colour lines draw the 96-dot picture on black, with the kit's timing.
- Bank 1 holds sector rows 1 to 4, bank 2 rows 5 to 8. The kernel switches banks on the grid line under row 4 and carries on, because the code is the same in both.
- A reflected black playfield hides the background colour outside the map.
- The fixed slice gives 5 routines: the kernel's entry, the copy, the patch, the menu's start and the picture's switch. With both of the kit's kernels in it, 92 bytes are left.

## Measured

| | |
| --- | --- |
| Frames of 262 lines | 400 of 400 in the kit's 6507, with 5 overlay switches; the checker's emulator shows its usual 260 at frame 51 only |
| Bad reads, bad writes | 0, 0 |
| Kernel in RAM | 468 bytes of the 512 set aside; symbols 340 bytes |
| Longest work in a spell | 3,533 cycles of about 3,600 |
| A 64-byte copy | 2,266 cycles |
| One sector row's opcodes | 555 cycles |

The colour zones start 1 dot left of the sector grid: zone *k* covers dots 12*k* - 1 to 12*k* + 10. The symbols are placed inside the zones, so it does not show. It could be moved by a cycle (3 dots) if it matters.

## Not yet tried

- A Harmony cartridge on a real console. This is the real test of running code from 3E RAM and switching RAM banks mid-frame.
- Stella and Gopher2600. Gopher2600's runner here cannot press fire to leave the menu.
- How the striped colour looks on a CRT and on a flat screen.
- A cursor. The kit's cursor is the ball; the chart will need a box round a sector, drawn into the symbols or with the missiles.

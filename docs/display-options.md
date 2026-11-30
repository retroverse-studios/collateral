# Display options, a review

Written 2026-11-30, after Michael said colour is fine after all and that he prefers the highest resolution the cartridge allows. Nothing here is built. The picture `docs/mocks/screens.png` comes from `tools/mock_screens.py` and shows what the eye should see, not what a kernel has drawn.

![Concept mock-ups](mocks/screens.png)

## Resolution

96 dots across is the ceiling for a 3E cartridge with no ARM chip. Finer needs bus-stuffing or a processor in the cartridge (`../game-of-life/docs/01-feasibility-review.md`, section 4). Taller rows of one TV line each are possible, but 3 by 5 letters do not get easier to read. So keep 96 by 80, and spend the effort on colour and on the flicker.

## Three ideas

### 1. A line-interleaved kernel, to tame the flicker

Today's kit kernel draws the even 8-dot columns on one frame and the odd ones on the next. On a screen with no phosphor, half the text is missing in every frame, and whole columns strobe.

batari Basic's title-screen kit has a "96x2" kernel that splits the halves by line instead. Each picture row is two TV lines. The first line shows the even columns, then an HMOVE moves both sprites 8 dots right, the second line shows the odd columns, and an HMOVE at cycle 74 moves them back. The next frame swaps which line gets which half. A copy is in the atari-2600 skill at `references/bb/games/wal_rush/titlescreen/asm/96x2_2_kernel.asm`.

The result is that every frame carries the whole picture, combed: a column sits one line above or below its neighbour. The flicker becomes a fine twinkle a line high in place of columns that blink. The bottom right panel of the mock shows one frame each way.

A choice to make by eye: leave out the swap and nothing flickers at all, at the price of a fixed comb. That could be a difficulty switch.

Not known yet: whether the sprite moves fit beside the kit's reads from cartridge RAM and SwipeVerse's colour a row. The 96x2 kernel reads ROM and sets a colour a row, so it is close. Credit the title-screen kit's author if the technique goes in, and write our own code.

The other trick in the sibling folders is in the player, not the cartridge. `../ai-on-the-2600/play/index.html` starts Stellerator with `phosphorLevel: 0.5`, which blends each frame with the last. SwipeVerse's player does the same. It helps in a browser and does nothing for a Harmony cartridge on a flat-screen TV.

### 2. A chart screen with a colour a sector

The kit's picture has one colour a row, so a full-width map can colour a row of sectors but not one sector. Per-sector colour needs the colour changed in the middle of a line.

One way: a sector 12 dots wide is 4 CPU cycles of beam. `sta.w COLUBK`, `stx.w COLUBK` and `sty.w COLUBK` take 4 cycles each. Eight of them in a row paint eight sectors, from three colours held in A, X and Y. The black grid line between sector rows has time to load the next row's three colours. Three colours is enough: safe, caution and danger, or fresh, ageing and stale.

Each sector row needs its own order of the three stores. 6,561 orders is too many for ROM, so write the eight stores into cartridge RAM once a turn and run them from there. The 6507 fetches instructions with ordinary reads, so this should work on 3E. Test it in Gopher2600 and on a Harmony before trusting it.

One catch, from `KIT.md`: the 2K window holds a ROM slice or a RAM bank, never both, and only the fixed slice is always there. So the chart's whole kernel and its symbols have to sit in one RAM bank, entered from a few bytes of the fixed slice. The spec's M0 has the budget.

The colour lines carry no sprites, so they alternate with symbol lines, which draw the ports, the ship, the rival and the patrol with the 96-dot picture on black. That is the striped look in the mock. The cursor is the ball and missiles. The two text lines under the map are the kit's own, through its "kernel of your own" hook, which already hands rows 64 to 79 back to the kit.

### 3. Overlays: flick through information, not screens

The chart kernel draws whatever 64 colours it is given. SELECT steps through colour tables over the same map, and the bottom line names the one showing:

| Overlay | Colours say |
| --- | --- |
| Danger | Where the patrol could be now, the Choir, the Wake |
| News age | How old your news of each sector is |
| Market | Where the cargo in your hold sells best, as far as you know |
| Lamps | Lit and dark beacons, and how far news reaches in a turn |

The danger overlay is stale like everything else. The patrol was last seen three turns ago, so the red spreads one sector a turn from where it was seen: likely here, could be anywhere in amber. Travelling with old news then looks like what it is. This puts the brief's main rule on the screen.

## Layout

Drop the two-by-two panels of 48 by 40. A 12-character panel holds 5 lines, which is too little for an event card. Use whole screens and flip between them:

- **Chart.** Idea 2 and the overlays. Two text lines under it.
- **Bridge.** 96 by 80 text with a colour a row, as SwipeVerse draws it: four gauge bars, news lines dimmer the older they are, the event card and its two answers.
- **Portrait, later if ROM allows.** A 48-dot picture with a colour a line and no flicker, for a crew member or a port, the screen SwipeVerse's first spec had and later dropped.

Use SwipeVerse's font with the wide M and W. The mock uses the kit's font, and its M reads as N.

## What to try first

1. A test ROM for idea 1: the same page of text drawn the kit's way and the 96x2 way, swapped and unswapped. Run the checker for 262 lines, then look in Stella with phosphor off and on a Harmony with a CRT and with a flat screen.
2. A test ROM for idea 2: eight sector rows of three colours from code in cartridge RAM, with symbol lines between. The same checks.
3. Choose by eye, then write the display part of `01-spec.md`.

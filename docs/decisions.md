# Decisions

Settled choices and open questions. Add to this file as things are decided. Start a session by reading it and `01-spec.md`.

## Settled

**1. One ship and a crew, not fleets.** Michael, 2026-11-29. It suits the setting, puts the ROM into story, and needs no clever computer player.

**2. A computer-run rival ship that plays by the player's rules.** Michael, 2026-11-29. Sable's turn produces the moves a joystick would, and the game applies them through the player's code. Sable cannot cheat, the Python model can play both ships, and a second player can take Sable's ship later.

**3. Two players later, not in the first build.** Michael, 2026-11-29. Nothing is built for it beyond decision 2.

**4. No ARM chip.** Michael, 2026-11-29. Extra ROM and RAM are fine, because the console's 6507 still does every sum.

**5. Colour is allowed.** Michael, 2026-11-30. This replaces "one colour and a detailed picture" from the brief. Detail still comes first: the picture stays at 96 dots across, and colour is spent on information (danger, the age of news, gauges), not decoration.

**6. 96 by 80 is the resolution.** 2026-11-30. 96 dots across is the most a 3E cartridge without a processor can draw. Finer needs bus-stuffing or an ARM chip. `display-options.md`, "Resolution".

**7. The whole map is the home screen.** Michael, 2026-11-30, choosing layout A of `mocks/layouts.png`. All 64 sectors on one screen with two lines of text under it. Line 1 describes the sector under the cursor, line 2 the gauges in short form and the turn. Rejected: a close view of a few sectors that scrolls, because it hides the stale news, which is the game's main rule; and the concept note's four panels of 48 by 40, because 12 characters a line cannot hold an event card and the map's cells would be 6 by 5 dots.

**8. Three screens.** Michael, 2026-11-30. The chart (home), the event card (shown after a move when something happens), and the port (when docked). No scrolling. The player is never more than one button from the chart. Spec, "Screens".

**9. Overlays on the chart.** Michael, 2026-11-30. SELECT steps through colour tables over the same map: danger, news age, market, lamps. The bottom line names the one showing.

**10. Danger is old news too.** Michael, 2026-11-30. The patrol and Sable are shown where they were last reported. Around that, the danger overlay spreads one sector for each turn the report is old.

**11. The event card screen is SwipeVerse's card screen.** 2026-11-30. Four gauge bands, a 96 by 25 picture, three lines of words and two answers, as `../many-worlds` draws them. It is built and tested there.

**12. Fix the flicker in the cartridge if a test ROM says it can be done.** 2026-11-30. Try the line-interleaved kernel (`display-options.md`, idea 1). The web player also blends frames, as the AI lab's does. Choose by eye on a real console.

  2026-12-01: the menu and text have the kit's scanlines, idea 1 without the swap, with flicker as a choice on the menu (`KIT_DISPLAY_SWITCH`). Michael asked for it after seeing the menu flicker in the browser. The chart's own kernel still flickers its symbols. The sector colours are painted every frame and do not flicker. Its scanline form is the next display test: each picture row needs two symbol lines, which the 16-line sector row does not have room for as it is.

  2026-12-01, later: the test ROM opens on a title with a colour a row, in both pictures (`m0/chart/README.md`, "The title"). Michael asked for a cooler title and menu.

**13. The maze game shares the setting.** Michael, 2026-11-29. `../wake-diver` is set in the Selvage, boarding wrecks in the Wake. A change to a place or a name here has to be made there as well. Nothing passes between the cartridges.

**14. The name is Collateral.** Michael, 2026-11-30. The ship's name, and the stakes: the ship is the loan's security. Short and dry, like the game. The folder and the repository are `collateral`, and the page is collateral.retroverse.studio. Quadrant was the working title. No search of AtariAge for a clash yet (see I).

**15. One port visit does several things.** Michael, 2026-12-01. Docking takes a turn. While docked, buying, selling, refuelling, repairs, paying the loan, jobs and news are free, as many as the player likes, then LEAVE. The model found that a turn for each port action made trade runs too slow to pay the loan. With this, 2,000 games: the careful captain pays in 86% (was 80%), median turn 25 (was 30).

**16. Ports before news.** Michael, 2026-12-01. The ROM's order is now the chart (M2), then ports, trade, refuel, the loan and its endings (M3), which is a game you can win or lose, then news, the patrol, jobs and the overlays (M4). Spec, "Milestones".

## Open

**A. How the chart's colour a sector is drawn.** Michael likes the mocks (2026-11-30). Test ROM 2 (`m0/chart/`) does it, 2026-11-30: every frame 262 lines in two emulators, both overlays, kernel run from cartridge RAM across two banks. Still to try on a Harmony and a real television before this is settled. The fallback, if hardware disagrees, is one colour a row with danger shown by fill patterns.

**B. How long the loan is, and what else ends a game.** The setting suggests 40 turns. The Python model sets it. First run, 2026-11-30: with the spec's numbers (200 credits to start, 1,500 owed, the first price table) the careful captain never paid. Every port action costs a turn and ports are about 5 sectors apart, so a trade run takes 8 turns or more. Provisional now: prices three times the first table, 300 to start, 1,000 owed, 40 turns. The careful captain pays in 80% of 2,000 games, median turn 30; the careless one never. Not settled. Other levers: let one port visit do more than one thing a turn, or move ports closer. `model/README.md` has the figures.

**C. Gauges.** Settled, Michael, 2026-12-01: four bars (fuel, hull, hold, credit), and the crew's trust shown at ports.

**D. Which story lines go in the first build.** The brief suggests the loan, the war that ended, and the rival.

**E. A fixed map or a generated one.** Proposed: a fixed map, since the places are named and shared with the maze game, with jobs and prices shuffled by a seed.

**F. How clever Sable is.** Start with "take the best-paid job in reach" and measure.

**G. Tunes for the crew.** The kit has no sound driver.

**H. Voice commands through Hey Stella.** Only after the game plays fully on a joystick.

**I. Is this a first?** Nothing on the 2600 that two web searches found is about one ship, a crew and jobs. Search AtariAge properly before claiming it.

**J. A git repository and a licence.** Done: the repository exists, code under MIT (`LICENSE`), writing under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

**K. News as cargo never pays under the delay rule.** Found by the model, 2026-11-30. If ports hear each other's news at a sector a turn, the same speed as the ship, news the ship carries is never fresher than what the buyer already has. The model makes ports hear each other at half that speed (`PORT_NEWS_SLOW = 2`: traffic is slower than a ship flying straight), so carried news gains up to a turn per sector. To settle.

**L. The lamps barely change the delay where they are.** Settled 2026-12-01 (Michael left it to the recommendation). The four lamps were side by side on row 1, so with all lit the mean delay over the map fell only from 5.25 turns to 5.13. Now one stands in each quarter, with Lantern Row as the hub and Last Lamp near the far corner (`model/places.py`). All lit, the mean delay is 3.97. The mocks still show the old row.

**M. Line 2 overflows at the top of its ranges.** `F20 H20 C16 $9999 TURN 40` is 25 characters. The model writes `T40` when `TURN 40` does not fit.

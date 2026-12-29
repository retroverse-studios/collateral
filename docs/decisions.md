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

**13. The maze game shares the setting.** Michael, 2026-11-29. `../wake-diver` began in the Selvage, boarding wrecks in the Wake. Since 2026-12-01 Wake Diver stands alone in Earth's oceans (`../wake-diver/docs/decisions.md`, 11), so the two cartridges no longer share places or names.

**14. The name is Collateral.** Michael, 2026-11-30. The ship's name, and the stakes: the ship is the loan's security. Short and dry, like the game. The folder and the repository are `collateral`, and the page is collateral.retroverse.studio. Quadrant was the working title. No search of AtariAge for a clash yet (see I).

**15. One port visit does several things.** Michael, 2026-12-01. Docking takes a turn. While docked, buying, selling, refuelling, repairs, paying the loan, jobs and news are free, as many as the player likes, then LEAVE. The model found that a turn for each port action made trade runs too slow to pay the loan. With this, 2,000 games: the careful captain pays in 86% (was 80%), median turn 25 (was 30).

**16. Ports before news.** Michael, 2026-12-01. The ROM's order is now the chart (M2), then ports, trade, refuel, the loan and its endings (M3), which is a game you can win or lose, then news, the patrol, jobs and the overlays (M4). Spec, "Milestones".

**17. Upgrades for the ship.** Michael, 2026-12-01, from `prior-art.md`, proposal 1. At Tonne's Yard, once each: a bigger hold (16 to 24) and a bigger tank (20 to 30). Credit spent on them is credit not paid to the bank, which is the choice the middle of the game was missing. Prices are for the model to tune (`model/game.py`).

**18. Shortages, and the sum shown for you.** Michael, 2026-12-01, proposal 2. Now and then a port runs short of a good it buys and does not make, and pays a large extra for it. The extra falls by a fixed amount each turn, and each unit sold into it takes some off, so the first ship there gets the best of it. You hear of it as late as the delay says. Because the fall is fixed, an old report can be aged exactly: extra when you arrive = extra heard - fall x (age of the news + turns to fly there). Michael asked how a player would know whether the trip is worth it. The game does the sum: with the cursor on such a port, line 1 shows what the extra should be when you get there. Only the price's ordinary drift is left unknown. The model's captains use the same sum (`news.forecast`).

**19. With the screens: sensible amounts, how close, the seed, Sable's jobs.** Michael, 2026-12-01, proposals 3, 4, 6 and 7. The port screen starts each amount at the useful one (as much as fits and you can afford; sell all), and the stick changes it. The ending says how close a loss came ("SEIZED, 126 SHORT"). The game's seed is shown, so a game can be played again or compared. Sable's jobs are in the news, at the delay, so its moves can be read.

  The seed, built 2026-12-02: every ending's last line is the game's seed in hex and its level (`SEED 3F2A  NORMAL`), and once a game has been played the title's first entry offers SAIL AGAIN, which deals that seed again at the level showing. An ending's own words are three lines now, to make room.

**20. An oracle in the model.** 2026-12-01, proposal 5. `players.Oracle` tries every port as its next stop on copies of the game, plays each to the end with the careful captain, and takes the best. It sees the coins to come, so it is a ceiling, not a fair player: a seed it cannot pay from is one the numbers make impossible.

**21. A fair planner in the model.** Michael asked for a better model of a good player, 2026-12-01. `players.Planner` plans like the oracle (every next port, played out to the end) but in worlds rebuilt from what the ship knows: ports as last heard, shortages aged, the patrol where last reported, and coins it cannot know drawn fresh, three worlds a try. It is meant to stand for a good player, and does not yet: on NORMAL it pays 69% to the careful captain's 72% (2026-12-02), because old news makes detours look better than they turn out (`model/README.md`). The oracle stays as the ceiling.

**22. Levels, and no two games alike.** Michael, 2026-12-01: replayable, with levels, never the same game twice. The title offers EASY, NORMAL and HARD, which set what is owed (1,000, 1,250, 1,500 to start; `model/README.md` has each level's figures). Each new game also draws which second lamp is lit, where the Wake starts and where the patrol starts on its beat, on top of the prices, jobs and shortages that already vary. The seed comes from the frame count at the first press, so no two games are alike, and the seed shown (decisions 19) lets a game be played again. The map and its places stay fixed, since they are named and shared with Wake Diver.

**23. What the cartridge needed of the rules.** 2026-12-01, building the ports. At most four jobs aboard at once (`MAX_JOBS`), since the cartridge keeps four slots; the model has the same limit. Jobs for a port are delivered as the ship docks there, with nothing to choose, since there is no reason not to. Paying at the Counting House pays as much as the credit covers. The rest of the port is as the spec has it, with docking as the turn (15) and amounts that start at the useful one (19).

**24. SELECT is the chart's, not the kit's.** 2026-12-01. The spec has SELECT step through the overlays, and the kit sent SELECT back to the menu from every room. The kit gained `KIT_KEEP_SELECT` (its commit d5a8b8d, made in its own repository and copied in): with it, rooms read SELECT themselves. The chart steps the overlays with it; RESET goes back to the title.

**25. The patrol leaves a new ship alone at first.** Michael, 2026-12-02. The ship starts at Halfway, one end of the patrol's beat, so in many games the patrol was next door on turn 1 and fined the ship before the player had done anything. Now a new game starts the patrol in its three-turn cool-down (`COOL_TURNS`), as after an inspection.

**26. The loan moves into the port's header.** Michael, 2026-12-02. Line 0 is the port and what is owed (`HALFWAY        OWED 1250`), line 1 the gauges and the turn (`F12 H16 C4/16 $300 T12`), so the items get eight lines, not seven. The Counting House and Halfway already used all seven, and the Counting House needs one more for the ship's log (N). The loan's last turn is always 40, so it is not repeated.

**27. Line 1 tells you what the overlay knows, and the chart has short names.** Michael, 2026-12-02. Line 1 is the sector and its name, and at the right what the overlay showing knows of it, over the end of the name if it must be. T is turns, as in the port's header.

| Overlay | Line 1 | When |
| --- | --- | --- |
| DANGER | `PATROL 3T`, `SABLE 2T`, `WAKE 5T` | the patrol, Sable (M6) or the Wake was last reported here, that long ago |
| NEWS AGE | `6T OLD`, `NOW` | always: how old this sector's news is |
| MARKET | `ORE +40` | a port with a shortage heard of: the extra it should still pay when the ship could get there (18) |
| MARKET | `$54 3T` | else a port that buys the good the overlay is for: its price as known, and how old |
| LAMPS | `LIT`, `DARK` | a lamp |
| LAMPS | `3T NOT 7T` | a sector whose news the lamps bring sooner: how old it is, and how old it would be without them |

Just after SELECT onto MARKET, line 1 names the good: `MARKET: GRAIN`, or `MARKET: NOTHING ABOARD`. For the fact to fit, the two long names are shortened on the chart, as a captain would write them: COUNT-HOUSE for the Counting House and THE FORT for Fort Patience (`places.CHART_NAME`). The port screen, the manual and Wake Diver keep the full names.

**28. The cards, as first built (M5).** 2026-12-02, Michael asked for M5 to go ahead. What was chosen in building it:

- **The deck** is `deck/deck.toml`: 27 cards and ten endings. Four story lines (the war that ended, the crate, Wren's packet, Plenty and Thin Soup, which settles D for now), cards for the crew, the crew leaving, and two cards that end a game early (staying on Nobody's, a desk at the Ledger). The model reads the file (`model/events.py`) and so does the cartridge's compiler (`rom/tools/deck.py`).
- **The draw.** After a turn's endings, the cards whose conditions all hold. A story beat (`sure`) is shown first, with no coin. Otherwise one coin, 48 in 256, for whether a pool card shows, and one for which. A card shows once a game unless it may come `again`. A lead card shows only when an answer leads to it. So cards come now and then, not every turn.
- **What a card can test:** the place (a port, docked or not, the Choir, the Wake, a lamp lit or dark), each gauge, the hold, goods aboard, the turn, credit and owed (in 16s), each crew member's trust, who has gone, and eight story flags. **What an answer can do:** move fuel and hull by up to 6, credit and owed in tens, goods, trust; set or clear a flag; light the lamp the ship is on; send a crew member away; lead to another card; end the game.
- **Trust** is 0 to 3 for each of the crew, starting at 2. At 0, the next time the ship docks a card asks whether they go, or whether you pay to keep them. When all four have gone the game ends (ALONE). A gone crew member's gauge does not yet cost more to keep up (spec, "Gauges"): left for tuning.
- **Endings.** Seven reasons: the rules' four, ALONE, and the two the cards end on. The ending shown is the first for the reason whose flags are set, so paying off the loan after making peace at the Fort reads differently. Its first line is the cartridge's own ("SEIZED: 126 SHORT"), the four under it the deck's.
- **The proof.** The compiler plays the model with the careful and careless captains, a captain that chases every story, one that is unkind to the crew, one that flies the Choir and never mends the hull, and one for each ending that needs flags, which chases only the cards of that story line. The build stops if any card is never shown or any ending never reached. It found that the war line did not pay: the Fort's fare was 250, and a captain who did it never paid the loan, so it is 500.
- **The screen** is Many Worlds' layout with two changes. The bands are words and glyphs in the kit's font (FUEL, HULL and HOLD as bars of ten cells, CASH and OWE as sums, three pips of trust), not icons. And there is one zone table in the fixed slice, so the title and the card share it: its zones are cut wherever either needs a new colour (`rom/tools/zones.py`), and the picture has six bands of colour, not one a row.

With the cards, the careful captain pays on NORMAL in 77% of 2,000 games (was 72%), since several answers pay.

**29. Sable races you, and trades.** Michael, 2026-12-02, choosing from the model's first measures. Built as the spec first had it (jobs only), Sable took about three jobs a game and changed nothing: the careful captain paid in 76.8% of games with Sable and 77% without.

- **The race.** Sable owes the Ledger what the player owes at the level, with the same interest, and pays at the Counting House. Sable paying first does not end the player's game. The history keeps whether Sable still owes; when the Counting House's news, as old as it reaches the ship, says Sable has paid, a card says so, and the endings know it (PAID or SEIZED with Sable free first).
- **Trade too.** Sable takes jobs and trades goods: it buys where a good is made and sells where it pays most a turn, as it last heard, so it moves prices and eases shortages before the player gets there. It keeps to a goal until it gets there, so news that changes on the way does not turn it about.
- **Fair, and better dressed.** Every action goes through the player's own rules (the model swaps Sable's ship into the game's ship fields and calls the same code), and Sable draws no coins of its own. Paying down early was tried and lost it the race: the trips to the Counting House cost more than the interest saved.
- **Jobs where it docks.** The cartridge's history keeps each port's prices but not its job board, so Sable plans its trips by trade, as it hears of prices, and takes the job on the board wherever it docks. That made it weaker (17% paid off with 500 credits), so it starts with 800 to the player's 300: it pays off in about a third of games (median turn 24).
- **In the cartridge** (2026-12-02). Sable's turn runs first in the turn, in two slices of its own (`rom/src/sable.inc`, `sable_act.inc`). Its ship is swapped into the game's ship fields for its turn, so the Choir's coin hits Sable's hull through the player's own code; a port's actions, written for the port's screen, are written again for Sable to the same rules, and the game test holds both to the model every turn. Sable is shown on the chart as a diamond where it was last reported, and the history keeps whether it still owes.

With Sable racing, the careful captain pays on NORMAL in about 75% of games (77% without).

**30. Answers have consequences out in the world.** Michael, 2026-12-02: "want the world to feel like decisions have consequences". Until now a card changed only the ship: its gauges, money, cargo, the crew's trust and the story flags. Now an answer can reach the world, and the world can remember it.

- **Three effects on the world.** `patrol +N` sets the Ledger's cutter hunting the ship for N turns, and `patrol -N` has it leave the ship alone for N. `short PORT GOOD` starts a shortage there and then, as one starts by itself, so the market and Sable both answer to it. `sable +N` and `sable -N` move Sable's credit, which moves the race. Each is something the player sees later, at the delay: the cutter on the chart, the extra on the market, word that Sable has paid or has not.
- **Sixteen flags.** The first eight are the story lines, as before: the endings and the ship's log keep them. The other eight are what the world remembers of the captain: Thin Soup fed or turned away, a loan to Sable, a word against Sable, a dispatch aboard, a dispatch sold, Pell's error kept quiet. The ship's log forgets these, as it lets prices, the patrol and Sable start afresh. The deck names the story flags first (`story` in `deck.toml`), so they keep their places.
- **What comes back.** Three cards now carry on: turning Thin Soup away leaves it short of grain (which a cynical captain can sell into) and it tells the Ledger; keeping quiet about Pell's error brings an auditor; running from the scrap order sets the cutter on you. Eleven new cards: Thin Soup's thanks or spite; Sable asking for a loan, and paying it back with a tip; a clerk asking about Sable's cargo, and Sable's revenge; a dispatch for Fort Patience, which pays, or buys a pass from the cutter, or sells at Nobody's and comes back as a bigger loan. Most of what comes back is a pool card, so it arrives some turns later, not on the next.
- **News as cards, not cargo.** News as cargo is dropped (K). The dispatch and the tip are news with a decision in them.
- **In the cartridge.** The answer's effects moved to a slice of their own (`rom/src/effects.inc`), which has room for the world's; the card room's slice had 12 bytes. A third slice of cards (39 now, of 40 the ledger can mark). The events slice's three 64-byte tables of sectors became short lists it searches, to fit the conditions of the new cards. The flags 8-15 are in the ledger after the word of Sable, and the draw reads them beside it.
- **A lamp lit by a card.** The model's news is sooner from a lamp the moment it is lit; the cartridge's delay map waited for the next turn. The every-card test found it. Now the card leaves a note in the ledger, and the chart, when it is back, works the delay map out again before it takes input (`NLamp`).
- **Tested.** `make test` now also puts every card up and gives each answer, against the model, then plays on, so the effects a game seldom draws are checked too. The deck proof plays a captain for each flag a card needs, so every card that comes back is shown.

**31. Multi-sector course plotting and live left difficulty switch (v1.1).** Michael, 2026-12-29 (closing the two UX questions opened on 2026-12-02 after M7).

- **Multi-sector course plotting.** Firing on a sector more than one step from the ship plots a course instead of saying `ONE SECTOR AT A TIME`. Each hop runs the normal single-sector move and full turn, with a 16-frame (~0.27s) beat between hops so the player watches the ship cross the chart, the overlays update, and Line 1's news age tick down toward the destination. When both an X and a Y shortest-path step exist, the path skirts the Choir (`model/game.py`, `course_step`; `rom/src/auto.inc`, `AuStep`). Autopilot stops automatically on arrival, on any event card or game ending, on a patrol inspection (`PATROL FINED $50`), when the next hop cannot be afforded (`NOT ENOUGH FUEL`), when fuel falls to 2 or less before a non-final hop (`STOPPED: LOW FUEL`), or immediately on any stick push, Fire, SELECT or RESET. State lives in two bytes of RAM bank 7 (`AUTO_POS = $42`), using no zero-page or fixed-slice bytes.
- **Live left difficulty switch.** Flipping the console's left difficulty switch (`SWCHB` bit 6) toggles between scanlines and flicker live in every room (`rom/src/sound.inc`, `DiffSwitch`), using unused bits 6–7 of `picture` (zero extra ZP or fixed-slice bytes). The Title's `PICTURE` line redraws live; the chart kernel keeps flickering its symbols while remembering the new choice for Port, Card and Title. The browser player exposes a `Picture` console-switch button alongside `Select` and `Reset`.
- **Tested.** `rom/tests/test_polish.py` (run by `make test`) verifies the live difficulty switch across Title, Chart and Port, Choir-avoiding round trips against the model, low-fuel stops, patrol-fine stops, Fire cancellation, and event-card stops, with every frame at 262 lines.

## Open

**A. How the chart's colour a sector is drawn.** Michael likes the mocks (2026-11-30). Test ROM 2 (`m0/chart/`) does it, 2026-11-30: every frame 262 lines in two emulators, both overlays, kernel run from cartridge RAM across two banks. Still to try on a Harmony and a real television before this is settled. The fallback, if hardware disagrees, is one colour a row with danger shown by fill patterns.

**B. How long the loan is, and what else ends a game.** Settled at 40 turns, 1,000 / 1,250 / 1,500 across EASY / NORMAL / HARD (decisions 22), with last-turn grace at the Counting House and 77.5% careful / 0% careless win rates on NORMAL (99% oracle). Kept here for history: first run, 2026-11-30, with the spec's numbers (200 credits to start, 1,500 owed, the first price table) the careful captain never paid. Every port action costs a turn and ports are about 5 sectors apart, so a trade run takes 8 turns or more. Provisional now: prices three times the first table, 300 to start, 1,000 owed, 40 turns. The careful captain pays in 80% of 2,000 games, median turn 30; the careless one never. Other levers: let one port visit do more than one thing a turn, or move ports closer. `model/README.md` has the figures.

  2026-12-01: the oracle (decisions 20) pays from every seed the careful captain lost, so the spec's test for M1 ("the careful captain pays from every seed") was testing the captain. Proposed test instead: the oracle pays from 99% of seeds or more, the careful captain from most, the careless from none. A loan of 1,250 gives 99.2%, 72% and 0%, with the oracle paying by turn 27 (median). Provisional, with the bigger hold at 150, which no captain yet buys (`model/README.md`).

  2026-12-01, later: docking takes the turn, so a ship that reached the Counting House on turn 40 with the money was seized before it could pay. Now a ship that docks there on the last turn may pay before it leaves; any turn after that, the Ledger takes it (`model/game.py`, `_grace`).

**C. Gauges.** Settled, Michael, 2026-12-01: four bars (fuel, hull, hold, credit), and the crew's trust shown at ports.

**D. Which story lines go in the first build.** The brief suggests the loan, the war that ended, and the rival. 2026-12-02: the first deck has the war that ended, the crate, Wren's packet, and Plenty and Thin Soup, with the loan underneath (28). The rival comes with Sable (M6).

**E. A fixed map or a generated one.** Settled: fixed map (`model/places.py`), with prices, jobs, shortages, second lamp, Wake start and patrol start seeded each game (decisions 22). A generated galaxy went into the sibling game `../long-haul`.

**F. How clever Sable is.** Settled in decisions 29: Sable trades by heard prices, takes jobs where it docks, refuels, and races the player to pay off its own loan.

**G. Tunes for the crew.** Settled for v1.x: seven short TIA cues on channel 0 (`rom/src/sound.inc`): flying, docking, a card, credits changing hands, win, loss and setting sail.

**H. Voice commands through Hey Stella.** Only after the game plays fully on a joystick.

**I. Is this a first?** Nothing on the 2600 that two web searches found is about one ship, a crew and jobs. Search AtariAge properly before claiming it.

**J. A git repository and a licence.** Done: the repository exists, code under MIT (`LICENSE`), writing under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

**K. News as cargo never pays under the delay rule.** Found by the model, 2026-11-30. If ports hear each other's news at a sector a turn, the same speed as the ship, news the ship carries is never fresher than what the buyer already has. The model makes ports hear each other at half that speed (`PORT_NEWS_SLOW = 2`: traffic is slower than a ship flying straight), so carried news gains up to a turn per sector. To settle.

  2026-12-02, measured. No captain bought news until now. A careful captain that fills spare room with news earns about 300 a game from it, but pays the loan no more often (NORMAL, 1,000 games: 72.5% with news, 73.1% without), because news takes hold space the goods needed. A unit of news carried between two ports nets 17 credits on average (38 at best, on the longest trips; 10 of the 72 pairs lose), where a unit of goods on a trade run makes 30 to 36. So as tuned, news is worth carrying only in room that goods cannot fill for want of cash, and the careful captain's buys almost always fill the hold anyway (2.5 credits a game from news then). Dropping it would cost no wins; keeping it costs a rule that has to be propped up (half-speed traffic) and a port line.

  2026-12-02: left out of the cartridge for now, Michael, to revisit. The model keeps it. His point for keeping it: a weak option still asks the player to judge what matters. It is worth more early, when cash is short and the hold has room, and on long trips, so it may be the poor captain's cargo rather than a trap.

  2026-12-02, settled: dropped, from the model too. It was trade at half the pay, it needed a rule of its own (ports hearing each other at half speed) to pay at all, and it asked for no decision the goods did not already ask. News stays in the game as what the player sees at the delay, and as cards: a dispatch to carry, a tip to sell or keep, each with what follows from it (30).

**L. The lamps barely change the delay where they are.** Settled 2026-12-01 (Michael left it to the recommendation). The four lamps were side by side on row 1, so with all lit the mean delay over the map fell only from 5.25 turns to 5.13. Now one stands in each quarter, with Lantern Row as the hub and Last Lamp near the far corner (`model/places.py`). All lit, the mean delay is 3.97. The mocks still show the old row.

**M. Line 2 overflows at the top of its ranges.** `F20 H20 C16 $9999 TURN 40` is 25 characters. The model writes `T40` when `TURN 40` does not fit.

**N. Coming back to a game later.** Settled, Michael, 2026-12-01: a code from the Counting House, when the player asks for it. A SHIP'S LOG item on the Counting House's port screen shows the code; nothing is saved by itself. Typing the code on the title puts the ship back, docked at the Counting House. It holds what the ship owns: the turn, the level, fuel, hull, credit and the loan (in tens), the hold, the upgrades, the lit lamps, and later the crew's trust, the story flags and Sable's state, about 80 to 100 bits, 16 to 20 characters, with a check so a mistyped or edited code is refused. Prices, jobs and the patrol start afresh from a seed in the code, and jobs aboard have to be delivered first. Agar and Deep Six chose codes too, with no SaveKey. Built with the port screens.

  Built 2026-12-02 (`model/log.py`, `rom/src/log.inc`). The code is 19 characters from 32 (no I, O, 0 or 1), shown in fives: twelve bytes, five to eight characters, with a check byte, so the 6507 can make and read it quickly. It holds the level, the turn, fuel and hull, credit (in tens, rounded down) and what is owed (in tens, rounded up, so a code never gains a captain anything), the three goods, the upgrades, the lit lamps, each crew member's trust, who has gone, the story flags, and a byte of seed for the new world. It does not hold which cards have been shown, so a card that shows once may show again; the flags keep each story line where it was. On the title, left and right on the first entry choose FROM THE SHIP'S LOG; fire, then the stick sets the letters. A code the check refuses comes back to the title saying THAT IS NOT A SHIP'S LOG. The test types codes the cartridge made into a fresh cartridge and plays on against the model.

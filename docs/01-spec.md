# Collateral: spec

Written 2026-11-30, for a session that has not seen the conversation it came from. Read `decisions.md` first. Figures here are targets until a build measures them. Game numbers are starting points for the Python model to tune.

## The game in a paragraph

A turn-based game for the Atari 2600. You captain *Collateral*, a small ship you still owe the bank for, on the Selvage, an 8 by 8 map of sectors at the edge of settled space. You take jobs, keep the ship flying and the crew aboard, and try to pay off the loan before the bank, the patrol or a rival captain gets the better of you. News travels at the speed of ships, so everything you know about a sector is as old as it is far away. A game lasts about 20 minutes. There is no saved game.

The setting, the crew, the places and the story lines are in `setting-ideas.md`. `../BRIEF.md` says why the game is built this way.

## Screens

Three screens. The player is never more than one button from the chart. Nothing scrolls.

### The chart (home)

![Layout A](mocks/layouts.png)

Layout A in `mocks/layouts.png`. Rows 0 to 63 are the map: 8 by 8 sectors, each 12 dots wide and 8 rows (16 TV lines) tall. Columns are lettered A to H from the left, rows numbered 1 to 8 from the top, so the top left sector is A1.

Each sector shows a colour from the current overlay and, at most, one symbol:

| Symbol | What |
| --- | --- |
| Ship | *Collateral*. Always where it is |
| Diamond | Sable's ship, where it was last reported |
| Cross | The patrol, where it was last reported. Danger overlay only |
| Ring | A port |
| Star | A lit lamp |
| Small cross | A dark lamp |
| Scatter | The Wake, where it was last reported |

A white box round one sector is the cursor.

Rows 64 to 79 are the kit's two text lines of 24 characters:

- **Line 1** describes the sector under the cursor: its name and what you know of it, with its age, for the overlay showing. For two seconds after SELECT it names the overlay in place of that. Decisions 27 has what it says for each overlay.
- **Line 2** shows the gauges and the turn: `F6 H12 C9 $340  TURN 9`.

**Controls.** The stick moves the cursor one sector a push, in four directions. Fire acts on the cursor's sector:

- a sector next to the ship: fly there, which ends the turn;
- the ship's own sector, with a port: dock, which opens the port screen;
- the ship's own sector, with no port: wait a turn;
- any other sector: line 1 says it is out of reach.

SELECT steps to the next overlay. RESET starts a new game, after a second press to confirm.

**The title** offers three entries: how to start, the level and the picture. Left and right on the first choose SET SAIL (a new seed), SAIL AGAIN (the last game's seed, once there is one) or FROM THE SHIP'S LOG (a code from the Counting House, decisions N).

### The event card

After a move, if an event card's conditions match (see "Events"), the card screen opens by itself. It is SwipeVerse's card screen (`../many-worlds/docs/how-it-works.md`, "The screen"), unchanged in layout:

| Rows | What |
| --- | --- |
| 0 to 23 | Four gauge bands, six rows each: an icon, a name, a bar |
| 24 to 48 | A picture of 96 by 25 dots: a crew member, a port, a ship |
| 50 to 66 | Three lines of words |
| 68 to 72 | The left answer |
| 74 to 78 | The right answer |

Push left or right to choose, then fire. A gauge band brightens when the chosen answer would move it, as in SwipeVerse. After the answer the chart comes back, unless the answer leads to another card.

### The port

When docked. Built in the same kernel as the card: the four gauge bands at the top, the port's name, then a menu of up to six lines. Up and down choose, fire takes. LEAVE goes back to the chart without using a turn.

| Item | What |
| --- | --- |
| JOBS | The job board, as old as the port's news. Take one, or deliver one |
| TRADE | Buy and sell. Each price shows how old it is where it was learned elsewhere |
| NEWS | Buy the port's news to carry, or sell news you carry |
| REFUEL | Fuel and repairs, for credit |
| PAY LOAN | At the Counting House only |
| UPGRADE | At Tonne's Yard only: a bigger hold, a bigger tank, once each (decisions 17) |
| LEAVE | Back to the chart |

Docking uses the turn. While docked, the items are free: buy, sell, refuel and pay as much as you like, then LEAVE (decisions 15).

## Overlays

SELECT steps through four colour tables over the same map. Each overlay has exactly three levels, so the chart kernel needs exactly three colours (see "M0").

| Overlay | Bright | Middle | Dim |
| --- | --- | --- | --- |
| Danger | The patrol's last reported sector and its neighbours (red) | Where the patrol could have got to since (amber). The Choir. The Wake | Nothing known (green) |
| News age | News 0 to 2 turns old | 3 to 6 | 7 or more, or none |
| Market | A port where the cargo in your hold sells best, as far as you know | A port that buys it | No buyer known, or no port |
| Lamps | A lit lamp | A sector whose news reaches you in one turn through the lamps | A dark lamp |

The colours are tables, not code. Choose them by eye on a real television.

## The rules

All rules are whole numbers that the 6507 can match exactly. The Python model (`model/`) holds the same rules and is the reference: when the ROM and the model differ, one of them has a bug.

### Turns

One action is one turn: fly to the sector next door, wait, or dock. What you do while docked is free. After the player's turn, in this order: Sable's turn, the patrol's move, the world's turn (prices drift, the Wake drifts, interest), the history records the turn, then the events are checked.

### Gauges

Proposed (open question C):

| Gauge | Range | Starts | Crew | At 0 |
| --- | --- | --- | --- | --- |
| Fuel | 0 to 20 | 12 | Wren | Stranded: the game ends unless a card rescues you |
| Hull | 0 to 20 | 16 | Moss | The ship breaks up: the game ends |
| Hold | 0 to 16 units | empty | Tonne | Not an ending. Full stops buying |
| Credit | 0 to 9,999 | 200 | Pell | Not an ending. The loan is what ends the game |

Flying one sector costs 1 fuel. Into the Choir it costs 2 and may cost hull.

Trust: each of the four crew has a trust of 0 to 3. Cards raise or lower it. At 0 that crew member leaves at the next port, and their gauge is shown dimmed and costs more to keep up. Trust is shown on the port screen, not as a fifth bar.

### The loan

Owed at the start: 1,500 credits. Interest: 2% of what is owed, added every 5 turns, rounded down. Paid at the Counting House in any amount. Owed in full by turn 40, or the Ledger takes the ship. These numbers are for the model to tune, so that a careful player pays it off and a careless one does not.

### News and history

This is the rule that makes the game its own. Keep it if anything has to go.

**History.** Every turn the world's state that the player can learn about is written into a ring of the last 16 turns: each port's prices and job board, the patrol's sector, Sable's sector, the Wake's sector, which lamps are lit. It lives in a RAM bank of the cartridge.

**Delay.** The delay of a sector `s` is how many turns its news takes to reach the ship:

```
dist(a, b)  = |ax - bx| + |ay - by|
delay(s)    = dist(s, ship)
if any lamps are lit:
    delay(s) = min(delay(s), min over lit lamps a, b of dist(s, a) + 1 + dist(b, ship))
delay(s)    = min(delay(s), 15)
```

**What you know.** What the player sees of sector `s` is the history entry `delay(s)` turns old. A port next door is one turn old. Halfway, eight sectors off, is eight turns old. Fly toward a port and its news gets fresher two turns at a time; fly away and it stays as it was when you left.

**The patrol and Sable.** Their last report is the newest history entry `k` turns old for which `delay` of where they were then is `k` or less. The chart shows them there. The danger overlay paints red on that sector and its neighbours, and amber on every sector within `k` of it, since that is where they could be now.

**News as cargo.** At a port, NEWS sells you the port's news for this turn, which is a hold unit. Sold at another port, it pays by how much older that port's own news of the first port is. It is worth less each turn you carry it.

**Shortages.** A port may run short of a good it buys and does not make, and pay an extra that falls each turn and as goods are sold into it. You hear of it at the delay. Line 1 shows what the extra should be by the time you could get there (decisions 18).

**Lamps.** A lit lamp is part of a chain that passes news in one turn. Relighting a dark lamp is a job (take a lamp part from Lantern Row to it), and it makes the whole map's news fresher.

### The patrol

A Ledger cutter. It moves one sector a turn along a fixed beat between the Counting House and Halfway, and turns toward the ship for three turns when it learns where the ship is (when its own delay to the ship's sector is 2 or less). It leaves a new ship alone for its first three turns, as after an inspection (decisions 25). If it ends a turn in the ship's sector, an inspection card is drawn: a fine, or worse if the hold has quiet cargo.

### Sable

Sable's ship flies the same map by the same rules. Sable's turn is a function that returns a joystick move or a menu choice. The game applies it through the player's own code, so Sable cannot do anything the player cannot. First version: take the best-paid job in reach, fly the shortest way, refuel when fuel is under 5. Measure how often Sable wins in the model and tune.

Sable sees the world by the same news rule, from Sable's own sector.

### The map

Fixed, from `setting-ideas.md` (open question E). Twelve places; their sectors are chosen in `model/places.py`, which the deck compiler also reads. The Wake drifts a sector every 4 turns. The Choir is three sectors. Jobs and starting prices are shuffled by a seed set from the frame count when the player first presses fire.

### Events

Each turn, after the move, the game looks for the cards whose conditions match: the place (a sector, a kind of place, or anywhere), gauges (each with a range), the hold (a good is or is not aboard), flags (set or clear), the turn (a range). From those it picks one with the seeded coin, as SwipeVerse does (`how-it-works.md`, "The draw"). If none match, no card is shown.

A card is two answers. An answer can change each gauge by -6 to +6, change credit by a signed amount, change a crew member's trust, set or clear a flag, add or remove cargo, and lead to another card or an ending.

Cards are written in a deck file like SwipeVerse's `deck.toml` (`deck/deck.toml`), compiled by a tool that also plays the model thousands of times and stops the build if any card is never shown or a story line can never end. Decisions 28 has the draw, what a card can test and do, and the proof as built. Add no flag the compiler cannot check (`../../swipeverse/docs/deck-state-roadmap.md`).

### Endings

Twelve endings of five lines each, as SwipeVerse has. At least: loan paid; ship seized; stranded; ship broke up; crew all gone; and one for each story line in the build.

## The machine

- **A 3E cartridge of 128K.** ROM in 64 slices of 2K, RAM in banks of 1K, no processor in the cartridge.
- **The lab kit**, copied into `kit/` with `../atari-lab-kit/tools/vendor.py` and never edited there. Read `../atari-lab-kit/KIT.md`.
- **Start from SwipeVerse's cartridge** (`../many-worlds/src/`): its kernel `SvKernel` with a colour a row, its copy routines in the fixed slice, its card drawing, its font with a wide M and W, its deck compiler. The game is the kit's room 0, as there, which also means the kit does not take SELECT away from it.
- **The window.** Only one thing is in the 2K window at `$F000` at a time: a ROM slice or a RAM bank. Code in a room's slice cannot read cartridge RAM. Only the fixed slice (`$F800-$FFFF`) is always there, and SwipeVerse left 46 bytes of it free. Everything below has to fit that.
- **RAM banks.** Bank 0 is the kit's picture. Others hold the history ring (about 600 bytes), the game's state beyond zero page, and the chart's kernel and symbols if M0 goes that way.
- **Time.** About 3,600 cycles with the picture off before it and 3,200 after, each frame. A turn's rules, Sable's turn and redrawing are cut into units that fit, as SwipeVerse does. A turn may take several frames. Target: the chart redrawn within a quarter of a second of the press.

## M0: two test ROMs before anything else

The display is the risk. Prove it first, by eye, before game code.

### Test ROM 1: the line-interleaved text kernel

The same page of text drawn three ways: the kit's kernel (even 8-dot columns one frame, odd the next), and a kernel that puts even columns on the first line of each row and odd on the second, with the halves swapped each frame and not swapped. The technique is in batari Basic's title-screen kit, its "96x2" kernel: a normal HMOVE moves both players 8 dots right between the two lines, and an HMOVE at cycle 74 with no motion set moves them 8 back. A copy is in the atari-2600 skill under `references/bb/games/wal_rush/titlescreen/asm/`. Learn it from there and write our own; credit the kit's author.

Pass: every frame is 262 lines; the kernel keeps SwipeVerse's colour a row; it fits the fixed slice in place of `SvKernel`; and on a Harmony cartridge, on a CRT and on a flat screen, it reads better than the kit's. Michael judges the last.

### Test ROM 2: a colour a sector

A sector is 12 dots, which is 4 CPU cycles of the beam. `sta.w COLUBK`, `stx.w COLUBK` and `sty.w COLUBK` take 4 cycles each, so eight of them in a row paint eight sectors in up to three colours held in A, X and Y. Which register each sector uses changes every turn, so the stores are written as code into a RAM bank and run from there.

Lines alternate: a colour line (the eight stores, no players drawn) and a symbol line (the players draw the sector symbols on black). A black playfield over the two margins hides the background colour outside the map. Because of the window, the chart's kernel and its symbols both have to be in that one RAM bank, entered from a few bytes in the fixed slice. Budget: 8 sector rows of colour code at about 30 bytes, and 8 rows of 5 symbol lines of 12 bytes, about 720 bytes of the bank's 1,024.

Pass: 262 lines a frame; the eight zones line up with the 96-dot picture's columns; the code runs from RAM in Gopher2600 and on a Harmony cartridge; the kit's two text lines below still draw. Fallback if it fails: SwipeVerse's kernel with one colour a row, and danger shown by fill patterns in each sector.

## Milestones

| | What | Done when |
| --- | --- | --- |
| M0 | The two test ROMs | Michael has chosen by eye; `decisions.md` records it |
| M1 | The model | `model/` plays whole games in Python: map, moves, fuel, news and history, the patrol, the loan, a careless and a careful player. 10,000 games say the loan can be paid from every seed and a game is 30 to 45 turns |
| M2 | The chart | The ROM shows the fixed map, the cursor and the two text lines. Moves and fuel work, checked against the model turn by turn. Done 2026-12-01 (`rom/`) |
| M3 | Ports | Docking, trade, refuel, the loan and its endings: the first build you can win or lose (decisions 16). Done 2026-12-01 (`rom/`), with jobs, shortages and the upgrades |
| M4 | News | History, delay, the patrol, jobs and the four overlays in the ROM, matching the model. Done 2026-12-02 (`rom/`), with line 1's facts (decisions 27). News as cargo is left out for now (K) |
| M5 | Events | The deck compiler, the card screen, the first story lines, endings. Done 2026-12-02 (`deck/`, `rom/`): 27 cards, four story lines, ten endings (decisions 28) |
| M6 | Sable | Sable's turn through the player's code, in the model and the ROM. Done 2026-12-02: Sable races the player to pay its own loan, trading and taking jobs (decisions 29) |
| M7 | Finish | Title, tunes, the manual, the web player with phosphor, a real console. The title, the manual, the web player and the sound cues are done (2026-12-02, decisions G); a real console needs a person |

M1 can run beside M0.

## How it is tested

The kit's pattern, as SwipeVerse used it:

1. The rules in Python, in whole numbers.
2. The ROM driven by the joystick in the kit's cycle-exact 6507 (`kit/tools/labtest.py`), beside the model, comparing state every turn and the picture dot for dot.
3. Every frame 262 lines, no stray reads or writes, the stack clear.
4. The model played thousands of times by a coin and by a careful player, to tune the numbers and prove every story line can end.
5. Pictures checked with the atari-2600 skill's checker (`--cart 3E`) and Gopher2600.

What these cannot check, and a person has to: how it looks on a real television, how the sound sounds, and whether it is fun.

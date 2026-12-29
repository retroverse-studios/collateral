# Collateral, a brief

A turn-based strategy game for the Atari 2600. You captain one mortgaged ship and its crew on the outer edge of settled space, an 8 by 8 map of sectors. You take jobs, keep the ship flying, and try to pay off the loan before a rival crew or the bank gets the better of you. The game is named after the ship, *Collateral*, because it is. Its page will be collateral.retroverse.studio.

**Status, 2026-12-29:** kept as the original design brief. The game itself is built through M7 and v1.1 polish (`rom/`, `model/`, `deck/`, `docs/decisions.md`). Where this brief differs from `docs/decisions.md` (for example colour, port turns, and dropping news as cargo), `decisions.md` is newer.

The idea came from `docs/00-original-concept.md`, a note that covers three games. This is game 1 of that note and the one to build first.

## What is settled

Michael settled these on 2026-11-29.

| Choice | Reason |
| --- | --- |
| One ship and a crew, not fleets | It suits the setting, puts the ROM into story, and needs no clever computer player |
| A computer-run rival ship that plays by the player's rules | It gives an opponent without a fleet commander to write and balance |
| A second player may take the rival's ship later | Not in the first build. See "The rival" for the one thing to do now |
| No ARM chip | With one, the cartridge does the thinking and the Atari only drives the screen. Extra ROM and RAM are fine, because the console's 6507 still does every sum |
| One colour and a detailed picture | He prefers detail to colour. Shade with patterns of lit and unlit dots |

## Why this one first

Nothing on the screen moves by itself. The picture changes only when the player acts, and that is the case the lab kit's 96 by 80 picture was made for. SwipeVerse already proved the kit can carry a whole game this way, so most of the display work exists.

## What exists already

*Stellar Track*, which Atari made for Sears around 1980, is the 1971 mainframe *Star Trek* game squeezed onto a 2600. You hunt enemies sector by sector and read cramped text. Nothing on the 2600 that I could find is about one ship, a crew and jobs. Two web searches prove little. Search AtariAge properly before the spec claims this is a first.

## The game

The setting is in `docs/setting-ideas.md`: the Selvage, the ship *Collateral*, a crew of four, twelve places and twelve story lines. The tone is Firefly's frame with Guardians of the Galaxy's humour, on the old Star Trek game's board. Every name is original. Treat that file as material to choose from. The spec decides how much of it fits.

**A turn.** Move a sector, scan, dock, trade, or take a job. Jobs are hauling, carrying news, ferrying a passenger, salvage, relighting a beacon, and cargo you are paid not to open.

**Gauges.** Fuel, hull, cargo, credit, and the crew's trust. Each crew member looks after one. Run one to nothing and the game ends or a crew member leaves.

**The pressure.** There are three sources, and all three are simple rules.

- The loan. Pay off the ship within a set number of turns or the bank takes it.
- The patrol. A cutter that moves a sector a turn and fines what it catches.
- The rival. See below.

**Old news.** News travels at the speed of a ship. A report from eight sectors away is eight turns old. The job board, prices and distress calls are all stale by distance, and news is a cargo you can carry and sell. A chain of lit beacons passes news along in one turn, so relighting dark beacons is a goal on the map. This rule is what makes the game its own. Keep it if anything has to go.

**Events.** Each turn the game finds the event cards that match the place, the gauges and the story flags, and picks one with a seeded coin. A card is a few lines and two answers, the shape SwipeVerse uses.

A game should last about 20 minutes. The cartridge's RAM forgets everything at power off, so there is no saved game.

## The rival

Captain Ferro Sable flies a second ship on the same map. Sable takes jobs, moves a sector a turn, and races the player to ports. The computer runs Sable in the first build.

Write Sable's turn so that it produces the same moves a joystick would: a direction, or a choice from a menu. The game then applies those moves through the code that applies the player's. Three things follow.

- Sable cannot cheat, because Sable has no rules of its own.
- The Python model can play both ships, which is how the game gets tested.
- A second player can replace the computer later by reading the other joystick in the same place.

Do nothing else for two players now. One catch to remember for later: both players would see one screen, so each side's own stale news cannot stay secret without a turn where the other player looks away.

## How it works underneath

There are three layers, and only the middle one does sums.

1. **Tables in ROM.** The map, ports, base prices, the job list and every event card. Looked up, never worked out.
2. **Rules that run each turn.** Fuel burned, loan interest, prices drifting, news ageing, the patrol and the rival moving. About a dozen small rules in whole numbers.
3. **The event picker.** Described above.

The game feels rich when the cards read the numbers. The same card plays one way with grain in the hold and another way without.

Memory is not the limit. A whole game's state is a few hundred bytes. The limit is ROM for words. An event card is about 100 bytes, so a few hundred should fit in 128K beside the code. That is an estimate until a build measures it.

## The screen

The concept note proposes four panels of 48 by 40 dots: map, stats, resources, comms. The sums hold. An 8 by 8 map at 6 by 5 dots a cell is 48 by 40. With one ship, stats and resources are one panel of gauges, which frees a panel for a picture of the port or the crew member speaking.

Facts from the kit that shape the layout:

- **One colour a row, across the whole width.** That is fine, since one colour is the choice. Row colour is a free extra from SwipeVerse's kernel. One use is to dim old news and brighten fresh.
- **Text lines are 8 rows apart in the kit**, so a 40-row panel holds 5 lines of 12 characters. The note says 6. Six needs a tighter text routine.
- **The picture flickers at 30 Hz**, because each frame draws half the columns. Stella needs phosphor on. A player looks at this screen for 20 minutes, so judge the flicker early on a real mock.
- **M and W take two cells each** in SwipeVerse's font. Short names help.

Shade pictures with patterns of lit and unlit dots. `../wake-diver/BRIEF.md` has the notes on shading and what to test. Draw pictures by hand at this size. SwipeVerse found that paintings shrunk down came out as noise.

Draw the layouts as pictures in Python before any assembly. Compare the note's two by two against a full-width map with a strip under it, and pick by eye.

## Machine

- A 3E cartridge. ROM in 2K slices, RAM in 1K banks, no processor in the cartridge.
- The lab kit, copied in unchanged. Read `../atari-lab-kit/KIT.md`.
- A room gets 86 bytes of its own. The map, the news each port last sent and the story flags go in cartridge RAM, where 31 banks sit unused.
- About 3,600 cycles of work before the picture and 3,200 after, each frame. A turn's rules and the rival's move have to be cut into units that fit. A turn may take several frames.

`../many-worlds/docs/how-it-works.md` shows how SwipeVerse added a colour per row to the kit's kernel, a wider M and W to its font, and a deck of cards with endings. Start from that cartridge's kernel and card code, not from the bare kit.

## How to prove it works

Follow the kit's pattern. Write the rules as a Python model in whole numbers, drive the ROM with the joystick, and compare the two exactly, every turn.

The model has a second use. Play it thousands of times, with a careful player and a careless one against Sable. That shows whether the loan can be paid from every start, whether each story line can reach an ending, and how long a game runs.

Story lines need flags, which record what has happened. SwipeVerse put flags off until a proof could show every deck can still be finished. See `../swipeverse/docs/deck-state-roadmap.md`. The same rule holds here: add no flag or rule the model cannot check.

## Open questions

1. How many turns is the loan, and what else ends a game?
2. Five gauges or four? SwipeVerse stacks four.
3. Which story lines go in the first build? I would start with the loan, the war that ended, and the rival.
4. Is the map fixed with a seeded shuffle of jobs, or generated?
5. How clever is Sable? Start with "take the best-paid job in reach" and measure.
6. Tunes for the crew. The kit has no sound driver, so this is new work.
7. Voice commands through Hey Stella. The game must play fully on a joystick first.
8. None left on the maze game. Michael settled on 2026-11-29 that `../wake-diver` is set in the Selvage too, boarding wrecks in the Wake. The two share places and names, and nothing passes between the cartridges. A change to a place or a name here has to be made there as well.

## Next step

Write `docs/01-spec.md` and start `docs/decisions.md`, in the shape `../cartographer` uses. Put the settled choices above in as the first decisions. Another model may write the code, so the spec has to stand alone. Cycle and byte figures in it are targets until a build measures them.

Writing here follows the plain-writing rules: no em dashes, plain words, sentence-case headings.

# Collateral

A turn-based game for the Atari 2600. You captain *Collateral*, a small ship you still owe the bank for, on the Selvage, an 8 by 8 map of sectors at the edge of settled space. Take jobs, keep the ship flying and the crew aboard, and pay off the loan before the bank, the patrol or a rival captain gets the better of you. News travels at the speed of ships, so everything you know is as old as it is far away.

![The chart in the game cartridge: the ship at Halfway in the cursor's corners](assets/chart-m2.png)

**Status, 2026-12-29 (v1.1):** complete and playable. Every milestone from M0 through M7 and v1.1 polish is built and tested against the Python model (`model/`): the title with three levels, `SAIL AGAIN` and `FROM THE SHIP'S LOG`, the 8 by 8 per-sector colour chart with four SELECT overlays, multi-sector course plotting that skirts the Choir, live left-difficulty-switch display toggle, nine ports with trade, shortages, jobs and upgrades, 16-turn delayed news and relay lamps, the patrol cutter, 39 event cards with world consequences and twelve endings, rival Captain Sable, Ship's Log restore codes, seven sound cues and the player manual. Page: [collateral.retroverse.studio](https://collateral.retroverse.studio/).

## Read

| File | What |
| --- | --- |
| `BRIEF.md` | Why the game is built this way |
| `docs/manual.md` | The player's manual: the Selvage, the crew, the nine ports, controls and rules |
| `docs/strategy-guide.md` | Captain's Almanac: trade tables, tips, three simulated voyages and spoiler-marked story notes |
| `pages/`, `style.css` | The list and template that turn the documents into pages of the site, and its look. After a change to a document, run `node ../landing-kit/pages.mjs`, then the same with `check` |
| `art/README.md` | Box art, cartridge labels and 18×24 posters: `limn` prompts, seeds and print pipeline |
| `docs/decisions.md` | What is settled and what is open. Start here |
| `docs/01-spec.md` | The spec: screens, rules, the cartridge, milestones |
| `docs/setting-ideas.md` | The Selvage, the crew, twelve places, twelve story lines |
| `docs/display-options.md` | The review of resolution, colour and flicker |
| `docs/prior-art.md` | Earlier trading games, and what design knows now |
| `rom/README.md` | The game cartridge: what works and how it is laid out |
| `model/README.md` | The rules in Python, and how the numbers stand |
| `m0/chart/README.md` | Test ROM 2: a colour a sector |

## Build the game

Needs dasm and Python 3 with Pillow.

```
cd rom
make            # build/collateral.bin, a 128K 3E cartridge
make test       # plays it beside the model
```

In Stella, set the cartridge type to 3E.

## Build the test ROM

```
cd m0/chart
make
```

`build/chart.bin` is a 32K 3E cartridge. In Stella, set the cartridge type to 3E and turn phosphor on. It opens on a title. Fire on OPEN THE CHART shows the map; fire again switches overlays, and SELECT goes back. The title's second entry switches the picture between scanlines and flicker.

## The page

`index.html` is the landing page, served by GitHub Pages from `main`. `play/` is the browser player (Stellerator, see `play/LICENSE-stellerator.md`): `play/player.js` runs the ROM for both the landing page, which shows it with the controls beside it as Wake Diver's does, and `play/index.html`, the player by itself. And `downloads/collateral.bin` is the ROM it runs, the game cartridge. After rebuilding it, copy it there: `cp rom/build/collateral.bin downloads/collateral.bin`. `downloads/collateral-chart-test.bin` is the chart test ROM, kept for reference. `python3 kit/tools/check_page.py` checks in headless Chrome that the player boots it.

## Related

- `../long-haul`, the open-world space-trader sibling that took Collateral's slow-news rule to a 256-quadrant seeded galaxy. Collateral is the tight, 20-minute turn-based strategy game; Long Haul is the long open-world exploration campaign.
- `../wake-diver`, which started in the Selvage and moved to Earth's oceans on 2026-12-01.
- The lab kit (`kit/`), copied unchanged from retroverse-studios/atari-lab-kit.
- Many Worlds (`../many-worlds`), whose card screen and kernel this game started from.

## How this is made

Michael Borck had the idea and sets the direction. The code, the model, the test ROMs, the mock-ups and the documents were written with generative AI under his direction. [`AI-USE.md`](AI-USE.md) has the full account.

## Licence

Code under the MIT License (`LICENSE`). Writing, pictures and the setting under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

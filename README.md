# Collateral

A turn-based game for the Atari 2600. You captain *Collateral*, a small ship you still owe the bank for, on the Selvage, an 8 by 8 map of sectors at the edge of settled space. Take jobs, keep the ship flying and the crew aboard, and pay off the loan before the bank, the patrol or a rival captain gets the better of you. News travels at the speed of ships, so everything you know is as old as it is far away.

![The chart, from the test ROM](m0/chart/docs-look-danger.png)

**Status, 2026-11-30:** a brief, a spec, the first test ROM, and the start of M1: the rules model in `model/`, which plays whole games. No ROM game yet. The picture above is that test ROM: every sector has its own colour, here the danger overlay. Page: [collateral.retroverse.studio](https://collateral.retroverse.studio/), where the test ROM runs in the browser.

## Read

| File | What |
| --- | --- |
| `BRIEF.md` | Why the game is built this way |
| `docs/decisions.md` | What is settled and what is open. Start here |
| `docs/01-spec.md` | The spec: screens, rules, the cartridge, milestones |
| `docs/setting-ideas.md` | The Selvage, the crew, twelve places, twelve story lines |
| `docs/display-options.md` | The review of resolution, colour and flicker |
| `m0/chart/README.md` | Test ROM 2: a colour a sector |
| `model/README.md` | M1: the rules in Python, and how the numbers stand |

## Build the test ROM

Needs dasm and Python 3 with Pillow.

```
cd m0/chart
make
```

`build/chart.bin` is a 32K 3E cartridge. In Stella, set the cartridge type to 3E and turn phosphor on. It opens on a title. Fire on OPEN THE CHART shows the map; fire again switches overlays, and SELECT goes back. The title's second entry switches the picture between scanlines and flicker.

## The page

`index.html` is the landing page, served by GitHub Pages from `main`. `play/` is the browser player (Stellerator, see `play/LICENSE-stellerator.md`): `play/player.js` runs the ROM for both the landing page, which shows it with the controls beside it as Wake Diver's does, and `play/index.html`, the player by itself. And `downloads/collateral-chart-test.bin` is the ROM it runs. After rebuilding the test ROM, copy it there: `cp m0/chart/build/chart.bin downloads/collateral-chart-test.bin`. `python3 kit/tools/check_page.py` checks in headless Chrome that the player boots it.

## Related

- `../wake-diver`, set in the same Selvage: boarding wrecks in the Wake.
- The lab kit (`kit/`), copied unchanged from retroverse-studios/atari-lab-kit.
- Many Worlds (`../many-worlds`), whose card screen and kernel this game starts from.

## Licence

Code under the MIT License (`LICENSE`). Writing, pictures and the setting under CC BY-NC-SA 4.0 (`LICENSE-DOCS`).

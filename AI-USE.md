# How AI was used to make Collateral

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## What generative AI models did

- Wrote the brief, the spec, the list of decisions, the setting notes, the prior-art notes and the manual, in [`BRIEF.md`](BRIEF.md) and [`docs/`](docs/).
- Wrote the rules model in Python ([`model/`](model/)): the game, the news, the event cards, the rival captain Sable, and the captains that play it.
- Wrote the game cartridge in 6502 assembly ([`rom/`](rom/)), its sound effects, and the Python tools that make its font, map, title, pictures and packed deck.
- Wrote the event cards and endings in [`deck/deck.toml`](deck/deck.toml): the story text and each card's effects.
- Wrote the chart test ROM described in [`m0/chart/`](m0/chart/), and the mock-up screens drawn by the scripts in [`tools/`](tools/).
- Wrote the tests, the README and the landing page ([`index.html`](index.html)), and the strategy guide. The site's pages for the manual, the guide and the other documents are made from the files in this repo with [landing-kit](https://github.com/retroverse-studios/landing-kit).
- Generated the base paintings for the box, cartridge labels and movie poster locally using `limn` (SwarmUI + SDXL `juggernautXL_v9`), documented with prompts and seeds in [`art/README.md`](art/README.md); composed the print PDFs and PNGs in [`tools/print_art.py`](tools/print_art.py).

The lab kit in [`kit/`](kit/) is copied unchanged from [atari-lab-kit](https://github.com/retroverse-studios/atari-lab-kit), another of my projects. It was also made with generative AI models.

## What I did

I had the idea and I set the direction. [`docs/decisions.md`](docs/decisions.md) records the choices I made along the way, such as levels, games that are never the same twice, and a better model of a good player. I check the work by playing it. I do not review the code line by line; the automated checks below do that job. I am a long-time watcher of the scene, not a 2600 expert.

## The trailer

The trailer at the top of the game's page was made with [Trailerwright](https://github.com/retroverse-studios/trailerwright). The gameplay in it is recorded from the cartridge, played by a program. Generative AI models wrote the narration and made the paintings, the music and the voice. Michael Borck chose the style, watched the first versions of the studio's trailers and asked for changes. [How the trailers are made](https://trailerwright.retroverse.studio/making-trailers.html).

## The song

*The Bank Holds the Ship*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the cartridge's manual and README, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## What AI did not make

- The tools the game is built and run with were written by people: the [dasm](https://dasm-assembler.github.io/) assembler, the [Stella](https://stella-emu.github.io/) emulator, Python and Pillow.
- The browser player in [`play/`](play/) is Stellerator, from the 6502.ts project by Christian Speckner and contributors, release 1.1.2, unchanged. See [`play/LICENSE-stellerator.md`](play/LICENSE-stellerator.md).
- The earlier trading games this one learns from are listed with their authors in [`docs/prior-art.md`](docs/prior-art.md). Some facts there are marked "not checked".

## How the work is checked

- I have played Collateral in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, at each stage as it was built. I also have an UnoCart and a Wi-Fi cartridge, and will test on those next.
- The Python model is the reference for the rules. It has 28 tests of its own (`model/test_model.py`), and it plays many whole games with captains from careless to an oracle to show how games end at each level.
- `make test` in `rom/` plays the cartridge with the joystick beside the model. After every push it compares the game's state, the ledger, every line of text on screen and every dot of the chart with the model.
- The build stops if a card in the deck can never be shown or an ending can never be reached.
- `kit/tools/check_page.py` checks in headless Chrome that the browser player starts the ROM.
- Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/collateral/issues) or send a pull request.

## The project history

Every commit so far carries a co-author line that names the model which helped. Treat the whole of Collateral as made with AI help.

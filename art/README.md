# Art: Collateral

The paintings for the box, the cartridge labels, the movie poster and the web page. Made with a generative image model run on the author's own machine: `limn`, through SwarmUI, with the SDXL model `juggernautXL_v9`.

The model cannot spell, so the prompts ask for no lettering and all type, bands, starbursts and real cartridge screens are set afterwards by [`tools/print_art.py`](../tools/print_art.py). `print_art.py` trims the bottom 5% of each painting before laying it onto the box, labels and poster, where SDXL tends to leave a faint corner scribble.

## Prompt and parameters

    STYLE="1981 vintage video game box art, epic airbrushed painting, rich saturated gouache and airbrush, dramatic rim light, 1980s pulp sci-fi illustration, no text"
    NEG="text, letters, numbers, words, typography, logo, watermark, signature, frame, border, photo, 3d render, anime, cartoon, blurry"
    limn -m juggernautXL_v9 -s 896x1152 --seed SEED --negative "$NEG" -o OUT.png "$STYLE, PROMPT"

| File | Size | Seed | Used on | Prompt |
| --- | --- | --- | --- | --- |
| `boxart.png` | 896×1152 | 77 | Box front, cartridge front label | a small battered boxy space freighter with weathered grey hull, bold amber and red stripes, and warm glowing engine vents flying diagonally through deep starry space past a swirling amber and crimson nebula, a bright golden relay beacon shining in the distance, a sleek dark rival ship and a red-lit patrol cutter pursuing through a field of wrecked hulks below, vast cosmic scale, deep shadows, Chris Foss and Robert McCall style |
| `posterart.png` | 896×1152 | 19 | 18×24 movie poster | same prompt as `boxart.png` |

Three seeds were generated (`40`, `77`, `19`) and two kept:

- **Seed 77 (`boxart.png`):** the weathered red-and-grey freighter sweeps cleanly across the middle with dark starry space behind the title, a sleek rival ship climbing past a glowing beacon above, and frontier port domes below.
- **Seed 19 (`posterart.png`):** the freighter lifts off on twin red thrusters over a frontier landing field with a heavy mining rig silhouette below, a dagger-like rival overhead, and a sweeping golden ring across the sky.

## Rebuilding the print pack

```
python3 tools/print_art.py             # capture real ROM screens + render PDFs/PNGs/thumbs
python3 tools/print_art.py --screens   # capture real ROM screens and write HTML only
python3 tools/print_art.py --render    # render PDFs, PNGs and thumbnails with headless Chrome
```

Outputs in `downloads/`:

- `collateral-box.pdf`, `collateral-box-front.png`, `collateral-box-back.png` (5⅝ × 7½ in, 300 DPI)
- `collateral-label.pdf`, `collateral-label.png` (3.65 × 3.0 in with ⅛ in bleed, 300 DPI)
- `collateral-label-end.pdf`, `collateral-label-end.png` (3.0 × 0.65 in, 300 DPI)
- `collateral-poster.pdf`, `collateral-poster.png` (18 × 24 in movie poster, 150 DPI)
- `collateral-chart-poster.pdf`, `collateral-chart-poster.png` (18 × 24 in Four Incarnations Selvage star-chart poster, 150 DPI)

## Licence

Artwork and print layouts are under CC BY-NC-SA 4.0 ([`LICENSE-DOCS`](../LICENSE-DOCS)).

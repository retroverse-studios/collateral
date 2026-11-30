"""Three ways to lay out Collateral's main screen, drawn side by side.

    python3 tools/mock_layouts.py docs/mocks/layouts.png

A: the whole 8 by 8 map, with a two-line status strip under it.
B: a close view of the 3 by 3 sectors round the ship, which scrolls.
C: the concept note's four panels of 48 by 40.

Concept pictures, not kernel output. See mock_screens.py for the grid.
"""
import sys

from PIL import Image, ImageDraw, ImageFont

import mock_screens as M


def layout_a():
    return M.chart(M.danger, "C4 HALFWAY  PATROL 3 OLD", "F6 H12 C9 $340  TURN 9")


def layout_b():
    """3 by 3 sectors, 32 dots by 30 rows each, names and big icons."""
    s = M.Screen()
    sx0, sy0 = M.SHIP[0] - 1, M.SHIP[1] - 1
    names = {(1, 4): "CHOIR", (2, 4): "", (3, 4): "HALFWAY", (1, 5): "", (2, 5): "",
             (3, 5): "", (1, 6): "", (2, 6): "", (3, 6): ""}
    for j in range(3):
        for i in range(3):
            sec = (sx0 + i, sy0 + j)
            c = M.danger(sec)
            icon = M.PLACES.get(sec)
            if sec == M.SHIP:
                icon = "ship"
            top = j * 21                     # picture rows
            for r in range(1, 21):
                for k in range(32):
                    x = M.X0 + i * 32 + k
                    for l in range(2):
                        line = (top + r) * 2 + l
                        if line % 2 == 1 and 1 <= k <= 30:
                            s.dot(x, line, c)
            name = names.get(sec, "")
            if name:
                s.text(top + 2, i * 8, name.center(8), M.WHITE)
            if icon:
                for r, rowbits in enumerate(M.ICONS[icon]):
                    for k, ch in enumerate(rowbits):
                        if ch == "#":
                            for dx in range(2):
                                for dl in range(4):
                                    s.dot(M.X0 + i * 32 + 7 + k * 2 + dx, (top + 8 + r) * 2 + dl, M.WHITE)
    s.text(65, 0, "B5 OPEN SPACE  ^ SCROLL", M.YELLOW)
    s.text(73, 0, "F6 H12 C9 $340  TURN 9", M.PALE)
    return s


def layout_c():
    """Four 48 by 40 panels. One colour a row across the whole width."""
    s = M.Screen()
    # map: 8 by 8 cells of 6 by 5 dots, top left
    for sy in range(8):
        for sx in range(8):
            sec = (sx, sy)
            x0, r0 = M.X0 + sx * 6, sy * 5
            pts = []
            if sec == M.SHIP:
                pts = [(1, 1), (2, 1), (3, 1), (1, 2), (2, 2), (3, 2), (1, 3), (2, 3), (3, 3)]
            elif sec in M.PLACES:
                pts = [(2, 2)] if M.PLACES[sec] != "port" else [(1, 1), (3, 1), (1, 3), (3, 3), (2, 2)]
            elif sec == M.RIVAL:
                pts = [(2, 1), (1, 2), (3, 2), (2, 3)]
            for (dx, dr) in pts:
                for l in range(2):
                    s.dot(x0 + dx, (r0 + dr) * 2 + l, M.PALE)
            for l in range(2):
                s.dot(x0, r0 * 2 + l, M.GREY)       # grid corners
    # stats, top right: 12 characters, 5 lines (rows 8 apart)
    for n, t in enumerate(["FUEL 6", "HULL 12", "HOLD 9/16", "CRED 340", "TURN 9/40"]):
        s.text(n * 8, 12, t, M.PALE)
    # picture, bottom left: a dithered port
    for r in range(40, 80):
        for k in range(48):
            if (k + r) % 2 == 0 and 8 < k < 40 and 48 < r < 72:
                for l in range(2):
                    s.dot(M.X0 + k, r * 2 + l, M.PALE)
    # comms, bottom right
    for n, t in enumerate(["THE GRAIN", "PRICE YOU", "HAVE IS NINE", "DAYS OLD.", "SELL   WAIT"]):
        s.text(40 + n * 8, 12, t, M.PALE)
    return s


def main(path):
    panels = [
        ("A. Whole map + status strip", "All 64 sectors at once. Two text lines: where you are, the gauges",
         layout_a().image()),
        ("B. Close view, scrolling", "3 by 3 sectors round the ship. Bigger, but you lose the map",
         layout_b().image()),
        ("C. Four panels, 48 by 40", "Everything at once. Map cells 6 by 5 dots, text 12 characters",
         layout_c().image()),
    ]
    pad, head = 24, 64
    w, h = panels[0][2].width, panels[0][2].height
    page = Image.new("RGB", (pad + len(panels) * (w + pad), head + h + pad), (28, 28, 32))
    d = ImageDraw.Draw(page)
    try:
        f1, f2 = ImageFont.load_default(size=20), ImageFont.load_default(size=13)
    except TypeError:
        f1 = f2 = ImageFont.load_default()
    for i, (title, sub, im) in enumerate(panels):
        x = pad + i * (w + pad)
        d.text((x, 10), title, fill=(240, 240, 240), font=f1)
        d.text((x, 38), sub, fill=(170, 170, 170), font=f2)
        page.paste(im, (x, head))
    page.save(path)
    print("wrote", path, page.size)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "layouts.png")

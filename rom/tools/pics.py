"""The card's pictures: 96 dots by 25 rows, picture rows 24-48.

    python3 tools/pics.py OUTDIR [--png SHEET.png]

Each picture is drawn here from small shapes and text art, with a colour for
each of the six bands the card's zones give the picture (tools/zones.py,
PIC_BANDS): row 0, rows 1-5, 6-10, 11-20, 21 and 22-24.

OUTDIR/pics.inc holds them PICS_PER a slice, after the CdGet every data slice
starts with: PIC_REC bytes each, twelve columns of 25 (byte j is row 24 - j,
as the picture's RAM runs), then the six colours.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import zones as Z  # noqa: E402

W, H = 96, 25
TOP = 24
BANDS = [(r.start - TOP, r.stop - TOP) for r in Z.PIC_BANDS]
PIC_REC = 12 * H + len(BANDS)
STUB = 16
PICS_PER = (2048 - STUB) // PIC_REC


class Pic:
    def __init__(self, colours):
        assert len(colours) == len(BANDS)
        self.lit = set()
        self.colours = colours

    def dot(self, x, y):
        if 0 <= x < W and 0 <= y < H:
            self.lit.add((x, y))

    def box(self, x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.dot(x, y)

    def frame(self, x0, y0, x1, y1):
        for x in range(x0, x1 + 1):
            self.dot(x, y0)
            self.dot(x, y1)
        for y in range(y0, y1 + 1):
            self.dot(x0, y)
            self.dot(x1, y)

    def line(self, x0, y0, x1, y1):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            self.dot(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n))

    def disc(self, cx, cy, r, ring=False):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - 2 * r, cx + 2 * r + 1):   # dots are twice as tall as wide
                d = ((x - cx) / 2) ** 2 + (y - cy) ** 2
                if d <= r * r + r * 0.6 and (not ring or d >= (r - 1) ** 2 + (r - 1) * 0.6):
                    self.dot(x, y)

    def art(self, x0, y0, rows):
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch == "#":
                    self.dot(x0 + x, y0 + y)

    def stars(self, n, seed, avoid=1):
        import random
        r = random.Random(seed)
        k = 0
        while k < n:
            p = (r.randrange(W), r.randrange(H))
            if not any((p[0] + dx, p[1] + dy) in self.lit
                       for dx in range(-avoid - 1, avoid + 2) for dy in (-1, 0, 1)):
                self.dot(*p)
                k += 1


# Colours, NTSC: hue in the top nibble, brightness in the bottom.
SKY, DIM, GREY, WHITE = 0x84, 0x06, 0x0A, 0x0E
GOLD, AMBER, RED, GREEN, BLUE, TEAL = 0x1C, 0x28, 0x44, 0xC8, 0x86, 0xA8


def ship():
    p = Pic([DIM, GREY, 0x0E, 0x2A, GREY, DIM])
    p.art(20, 6, [
        "                                       ######        ",
        "                                     ##########      ",
        "                                    ### ## ## ###    ",
        "        ####                       ##############    ",
        "      ###########################################    ",
        "    ##                                         ##### ",
        "   ### ##### ##### ##### ##### ##### ##### ##########",
        "    ## ##### ##### ##### ##### ##### ##### ######### ",
        "   ### ##### ##### ##### ##### ##### ##### ######    ",
        "    ##                                         ##### ",
        "      ############################################    ",
        "       #######        ############        #######    ",
        "         ###                                ###      ",
    ])
    for y in (11, 12, 13):
        p.box(12, y, 17, y)
    p.stars(22, 1)
    return p


def fort():
    p = Pic([DIM, RED, AMBER, 0x26, 0x24, 0x22])
    p.line(30, 0, 30, 5)                                  # the flag
    p.box(31, 0, 37, 3)
    for x in range(14, 82, 8):                            # battlements
        p.box(x, 6, x + 4, 8)
    p.box(14, 9, 81, 21)
    for x in (24, 44, 64):                                # loopholes
        p.box(x, 12, x + 1, 15)
    p.box(44, 16, 51, 21)                                 # the gate
    p.line(82, 14, 92, 10)                                # a gun, still aimed
    p.line(82, 15, 92, 11)
    p.box(0, 22, 95, 24)
    return p


def ledger():
    p = Pic([GREY, GOLD, 0x1A, 0x18, 0x16, 0x14])
    p.line(48, 0, 18, 6)                                  # the Counting House's pediment
    p.line(48, 0, 78, 6)
    p.box(16, 6, 80, 7)
    for x in range(20, 78, 10):                           # columns
        p.box(x, 9, x + 3, 20)
    p.box(16, 21, 80, 22)
    p.box(12, 23, 84, 24)
    p.art(44, 2, ["###", "#  ", "###", "  #", "###"])      # a sign on it, of course
    return p


def crate():
    p = Pic([DIM, AMBER, 0x2A, 0x28, 0x26, 0x24])
    p.frame(30, 4, 66, 22)
    p.frame(31, 5, 65, 21)
    for y in (10, 16):
        p.line(31, y, 65, y)
    p.line(31, 5, 65, 21)
    p.art(70, 6, ["#  #", " ## ", "", "# ##", " #  "])    # it knocks
    p.art(20, 9, ["## #", "  # ", "", " ## ", "#  #"])
    p.box(0, 23, 95, 24)
    return p


def bit():
    p = Pic([DIM, TEAL, 0xAC, 0xAA, 0xA8, 0xA6])
    p.line(48, 0, 48, 3)
    p.disc(48, 0, 1)
    p.frame(38, 4, 58, 13)                                # head
    p.box(42, 7, 45, 9)                                   # eyes, large
    p.box(51, 7, 54, 9)
    p.box(45, 11, 51, 11)
    p.frame(40, 14, 56, 21)                               # body
    p.box(46, 16, 50, 18)
    p.line(39, 15, 32, 19)                                # arms, waving
    p.line(57, 15, 64, 11)
    p.box(42, 22, 45, 24)
    p.box(51, 22, 54, 24)
    return p


def wren():
    p = Pic([DIM, 0x26, 0x3A, 0x3C, 0x38, 0x36])
    p.disc(48, 10, 8)                                     # the head
    for x in range(30, 66):                               # the helmet's rim
        if (x - 48) ** 2 < 300:
            p.dot(x, 3)
    p.box(36, 8, 46, 11)                                  # goggles, pushed up? no: on
    p.box(50, 8, 60, 11)
    p.lit -= {(x, y) for x in range(38, 45) for y in (9, 10)}
    p.lit -= {(x, y) for x in range(52, 59) for y in (9, 10)}
    p.box(34, 19, 62, 21)                                 # the scarf
    p.line(62, 20, 80, 23)
    p.line(62, 21, 78, 24)
    p.box(28, 22, 68, 24)
    return p


def moss():
    p = Pic([DIM, GREEN, 0xCA, 0xC6, 0xC4, 0xC2])
    import random
    r = random.Random(4)
    for _ in range(9):
        p.disc(r.randrange(20, 76), r.randrange(8, 20), r.randrange(2, 5))
    p.lit -= {(x, y) for x in range(40, 44) for y in (11, 12)}   # it looks back
    p.lit -= {(x, y) for x in range(52, 56) for y in (11, 12)}
    for x in range(10, 90, 7):                            # tendrils on the pipes
        p.line(x, 24, x + r.randrange(-3, 4), 20 + r.randrange(0, 3))
    return p


def tonne():
    p = Pic([DIM, AMBER, 0x2A, 0x18, 0x16, 0x06])
    p.box(36, 2, 60, 4)                                   # the cab
    p.frame(34, 5, 62, 16)
    p.box(39, 8, 44, 11)                                  # one eye, counting
    p.art(50, 8, ["# #", " # ", "# #", "   "])
    p.line(62, 8, 76, 4)                                  # the arm and its claw
    p.line(76, 4, 82, 10)
    p.art(80, 10, ["# #", "# #", " # "])
    p.frame(28, 17, 68, 22)                               # treads
    for x in range(30, 68, 4):
        p.dot(x, 19)
        p.dot(x + 1, 20)
    p.box(0, 23, 95, 24)
    return p


def pell():
    p = Pic([DIM, BLUE, 0x8A, 0x88, 0x86, 0x84])
    p.disc(40, 8, 6)
    for x0 in (30, 42):                                   # spectacles, cut out of the face
        p.lit -= {(x, y) for x in range(x0, x0 + 8) for y in (6, 9)}
        p.lit -= {(x, y) for x in (x0, x0 + 7) for y in range(6, 10)}
    p.lit -= {(x, 12) for x in range(37, 44)}             # a thin smile
    p.box(30, 16, 50, 24)                                 # a dark coat
    p.frame(56, 10, 78, 22)                               # the ledger, open
    p.line(67, 10, 67, 22)
    for y in range(13, 21, 2):
        p.line(58, y, 65, y)
        p.line(69, y, 76, y)
    p.line(50, 18, 56, 16)
    return p


def port():
    p = Pic([DIM, GREY, TEAL, 0x0C, 0x0A, DIM])
    p.disc(48, 12, 10, ring=True)                         # the ring
    p.disc(48, 12, 3)                                     # the hub
    for dx in (-1, 1):                                    # spokes and docking arms
        p.line(48 + 6 * dx, 12, 48 + 16 * dx, 12)
        p.line(48 + 20 * dx, 12, 48 + 34 * dx, 12)
        p.box(min(48 + 34 * dx, 48 + 38 * dx), 10, max(48 + 34 * dx, 48 + 38 * dx), 14)
    p.line(48, 2, 48, 0)
    p.line(48, 22, 48, 24)
    p.stars(18, 3)
    return p


def wake():
    p = Pic([DIM, GREY, 0x08, 0x26, 0x06, DIM])
    p.art(4, 3, ["      ##########", "    ###  ##  ####", "  ###  ##  ##  ##", " ##   ##  ##   #",
                 "##############", " #  #   #"])      # half a hull, torn off
    p.art(36, 10, ["################", "# ## ## ## ## ## ##", "#  #  #  #  #  #  ##",
                   "#####################", "  #   #       #"])
    p.art(66, 2, ["   #######", "  ##  #  ##", " ##  ###", "##  ##", "####"])
    p.art(72, 15, ["#########", " ##  #  ####", "  #####  #", "     #"])
    p.art(14, 16, ["####", "#  ###", "####"])
    p.stars(24, 9)
    return p


def lamp():
    p = Pic([GOLD, 0x1E, 0x1A, 0x16, 0x14, DIM])
    p.disc(48, 4, 3)                                      # the light
    for dx, dy in ((-16, -2), (16, -2), (-14, 4), (14, 4), (-18, 1), (18, 1)):
        p.line(48 + dx // 3, 4 + dy // 3, 48 + dx, 4 + dy)
    p.box(44, 8, 52, 9)
    p.line(45, 10, 41, 24)                                # the tower
    p.line(51, 10, 55, 24)
    for y in (13, 17, 21):
        p.line(48 - (y - 10) // 3 - 3, y, 48 + (y - 10) // 3 + 3, y)
    p.stars(14, 5)
    return p


PICTURES = [("ship", ship), ("fort", fort), ("ledger", ledger), ("crate", crate),
            ("bit", bit), ("wren", wren), ("moss", moss), ("tonne", tonne),
            ("pell", pell), ("port", port), ("wake", wake), ("lamp", lamp)]
NAMES = [n for n, _ in PICTURES]


def columns(p):
    out = []
    for k in range(12):
        col = []
        for j in range(H):
            y = H - 1 - j
            b = 0
            for i in range(8):
                if (k * 8 + i, y) in p.lit:
                    b |= 0x80 >> i
            col.append(b)
        out.append(col)
    return out


def write(outdir):
    pics = [(n, f()) for n, f in PICTURES]
    with open(os.path.join(outdir, "pics.inc"), "w") as f:
        f.write("; Made by tools/pics.py: the card's pictures. Do not edit.\n")
        f.write(f"PIC_REC = {PIC_REC}\nPICS_PER = {PICS_PER}\nN_PICS = {len(pics)}\n")
        f.write(f"PIC_SLICES = {(len(pics) + PICS_PER - 1) // PICS_PER}\n")
        for i, (n, p) in enumerate(pics):
            if i % PICS_PER == 0:
                f.write(f"        org (SL_PICS + {i // PICS_PER}) * $800\n        rorg $F000\n")
                f.write("        SUBROUTINE\n")
                f.write("CdGetP{0}  ldy ckcn\n        dey\n.c      lda (ckcsrc),y\n"
                        "        sta (ckcdst),y\n        dey\n        bpl .c\n        rts\n"
                        "        ds {1}, 0\n".format(i // PICS_PER, STUB - 11))
            f.write(f"; picture {i}: {n}\n")
            for col in columns(p):
                f.write("        .byte " + ",".join(f"${b:02X}" for b in col) + "\n")
            f.write("        .byte " + ",".join(f"${c:02X}" for c in p.colours) + "\n")
    return pics


def sheet(pics, path):
    from PIL import Image
    pal = {}
    img = Image.new("RGB", (W * 3 + 8, (H + 4) * ((len(pics) + 2) // 3)), (20, 20, 20))
    for i, (n, p) in enumerate(pics):
        ox, oy = (i % 3) * (W + 4), (i // 3) * (H + 4)
        for bi, (a, b) in enumerate(BANDS):
            c = p.colours[bi]
            lum = 40 + (c & 0x0F) * 13
            hue = {0: (1, 1, 1), 1: (1, .9, .3), 2: (1, .7, .3), 3: (1, .5, .3), 4: (1, .4, .4),
                   8: (.5, .6, 1), 10: (.4, .9, .9), 12: (.5, 1, .5)}.get(c >> 4, (1, 1, 1))
            pal[bi] = tuple(min(255, int(lum * h)) for h in hue)
            for (x, y) in p.lit:
                if a <= y < b:
                    img.putpixel((ox + x, oy + y), pal[bi])
    img.resize((img.width * 4, img.height * 8), Image.NEAREST).save(path)


if __name__ == "__main__":
    pics = write(sys.argv[1])
    if "--png" in sys.argv:
        sheet(pics, sys.argv[sys.argv.index("--png") + 1])

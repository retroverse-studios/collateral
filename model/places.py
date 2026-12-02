"""The fixed map of the Selvage (open question E: fixed, jobs and prices seeded).

The deck compiler will read this file too. Positions come from the mock
(`tools/mock_screens.py`), which Michael approved on 2026-11-30.

A sector is (x, y): x is the column 0..7 (A..H), y the row 0..7 (1..8), so the
top left is A1 = (0, 0). Port numbers are the order of PORTS and are the index
the ROM's tables use. Names are at most 14 characters, for the 24-character line.
"""

W = H = 8

PORTS = [
    ("COUNTING HOUSE", (1, 1)),   # 0  the Ledger's office; pay the loan here
    ("HALFWAY", (3, 4)),          # 1  the market station; the game starts here
    ("LANTERN ROW", (4, 0)),      # 2  the Lamp Guild; also a lit lamp
    ("FORT PATIENCE", (0, 6)),    # 3
    ("PLENTY", (5, 5)),           # 4  grain
    ("THIN SOUP", (6, 5)),        # 5  ore; hungry
    ("DRY WELL", (2, 7)),         # 6
    ("TONNES YARD", (7, 7)),      # 7  parts
    ("NOBODYS", (6, 3)),          # 8
]
COUNTING_HOUSE = 0
HALFWAY = 1
N_PORTS = len(PORTS)
PORT_AT = {pos: i for i, (_, pos) in enumerate(PORTS)}

# Lamps, one in each quarter of the map, so that a lit chain carries news
# across it (decisions L, settled 2026-12-01). Lantern Row, the Guild's home,
# is the hub. Last Lamp is the far one, near the map's corner. Lit at the
# start: Lantern Row and the lamp by the Counting House; the lamps go dark
# from the edge inward. All four lit, the mean delay over the map is 3.97
# turns; none, 5.25. The old row of four along row 1 gave 5.13.
LAMPS = [(4, 0), (1, 2), (2, 6), (6, 6)]
LAMPS_LIT_AT_START = 0b0011          # bit i = LAMPS[i] is lit. A new game lights
                                     # Lantern Row and one other, by a coin

CHOIR = {(1, 3), (2, 3), (1, 4)}
WAKE_START = (4, 6)
# Where the Wake may start; a new game draws one (decisions 22).
WAKE_STARTS = [(4, 6), (3, 6), (5, 7), (1, 5)]

# Goods. The price a port pays you; a port in SELLS also sells at that price.
# 0 means the port does not trade it. Prices drift around these (`game.py`).
GOODS = ["GRAIN", "ORE", "PARTS"]
GRAIN, ORE, PARTS = 0, 1, 2
N_GOODS = len(GOODS)

#               CH  HW  LR  FP  PL  TS  DW  TY  NB
BASE_PRICE = [
    [42, 36, 0, 48, 18, 30, 45, 0, 54],    # grain: Plenty grows it; Thin Soup
                                           # is next door and hungry but poor,
                                           # and Nobody's, three on, pays best
    [48, 42, 54, 0, 0, 24, 0, 51, 0],      # ore: mined at Thin Soup
    [0, 45, 54, 60, 48, 0, 57, 30, 51],    # parts: broken out at Tonne's Yard
]
SELLS = {
    (GRAIN, 4),
    (ORE, 5),
    (PARTS, 7),
}

# The patrol's beat: the Counting House to Halfway and back, columns first.
def _beat():
    (x, y), (tx, ty) = PORTS[COUNTING_HOUSE][1], PORTS[HALFWAY][1]
    path = [(x, y)]
    while x != tx:
        x += 1 if tx > x else -1
        path.append((x, y))
    while y != ty:
        y += 1 if ty > y else -1
        path.append((x, y))
    return path

PATROL_BEAT = _beat()


# What a captain writes on the chart, where the full name is too long for
# line 1 (decisions 27). The port screen and Wake Diver keep the full names.
CHART_NAME = {"COUNTING HOUSE": "COUNT-HOUSE", "FORT PATIENCE": "THE FORT"}


def name(pos):
    """What line 1 calls a sector: at most 14 characters."""
    col = "ABCDEFGH"[pos[0]] + str(pos[1] + 1)
    if pos in PORT_AT:
        n = PORTS[PORT_AT[pos]][0]
        return col + " " + CHART_NAME.get(n, n)
    if pos in LAMPS:
        return col + (" LAST LAMP" if pos == LAMPS[-1] else " LAMP")
    if pos in CHOIR:
        return col + " THE CHOIR"
    return col

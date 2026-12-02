"""The game, driven by the joystick beside the model: the chart and the port.

    python3 tests/test_game.py [--games N] [--steps N] [--seed N]

Each game sets sail at a different frame, so from a different seed, then
plays: it picks a port, flies there a sector a turn, docks, and in the port
chooses items, changes their amounts and fires, then leaves. After every
push it compares, with the model:

- the game's state in zero page;
- the ledger in RAM bank 3: every price's drift, the shortages, the job
  boards and the jobs aboard;
- every line of text on the screen, and on the chart every dot of the map.

The model plays all its rules, the patrol's included.
"""
import argparse
from collections import Counter
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
sys.path.insert(0, HERE)
from labtest import Lab, report      # noqa: E402
from font import G as FONT           # noqa: E402  (tools/font.py: the kit's and the gauge glyphs)
from model import game as GM         # noqa: E402
from model import places as P        # noqa: E402
from model import news as N          # noqa: E402
from model import events as E        # noqa: E402
from model import log as LOG         # noqa: E402
import map as MAP                    # noqa: E402
from test_chart import (ROM, SYM, LEVEL_OF_ROM, MSG, MSG_TEXT, M2Game,   # noqa: E402
                        expected_symbols, rom_symbols)

IT_FUEL, IT_REPAIR, IT_PAY, IT_UPG, IT_JOB, IT_LEAVE, IT_LOG = 3, 4, 5, 6, 7, 8, 9
LEDGER = 3
C_DONE = 32
SABLE_WHY = ["deliver", "sell", "fuel", "pay", "buy"]      # tools/sable.py
L_EV = 0x74
CARD_ROWS = [0, 6, 12, 18, 50, 56, 62, 68, 74]


def s8(b):
    return b - 256 if b >= 128 else b


# ------------------------------------------------------------------ the model's side
def port_of(g):
    return P.PORT_AT.get(g.ship)


def hold_max(g):
    return g.hold_max


def can_buy(price, cap, credit):
    n = 0
    while n < cap and (n + 1) * price <= credit:
        n += 1
    return n


def items_of(g, port):
    out = [gd for gd in range(3) if P.BASE_PRICE[gd][port]]
    out += [IT_FUEL, IT_REPAIR]
    if port == P.COUNTING_HOUSE:
        out.append(IT_PAY)
    if port == GM.YARD:
        out.append(IT_UPG)
    if g.jobs[port] is not None:
        out.append(IT_JOB)
    if port == P.COUNTING_HOUSE:
        out.append(IT_LOG)
    out.append(IT_LEAVE)
    return out


def buy_max(g, port, gd):
    if (gd, port) not in P.SELLS:
        return 0
    return can_buy(g.price(port, gd), g.room(), g.credit)


def default_amount(g, port, item):
    if item < 3:
        if g.goods[item]:
            return -g.goods[item]
        return buy_max(g, port, item)
    if item == IT_FUEL:
        return can_buy(GM.FUEL_PRICE, g.fuel_max - g.fuel, g.credit)
    if item == IT_REPAIR:
        return can_buy(GM.REPAIR_PRICE, GM.HULL_MAX - g.hull, g.credit)
    if item == IT_UPG:
        return 1 if g.hold_max != GM.HOLD_MAX else 0
    return 0


def amount_range(g, port, item):
    if item < 3:
        return -g.goods[item], buy_max(g, port, item)
    if item == IT_FUEL:
        return 0, can_buy(GM.FUEL_PRICE, g.fuel_max - g.fuel, g.credit)
    if item == IT_REPAIR:
        return 0, can_buy(GM.REPAIR_PRICE, GM.HULL_MAX - g.hull, g.credit)
    return None


def end_line(g):
    if g.over == "PAID":
        return "PAID. THE SHIP IS YOURS"
    return f"{g.over}: {max(0, g.owed - g.credit)} SHORT"


def band_lines(g):
    """The card's four gauge bands (src/card.inc, CdBand)."""
    def cells(v, top, a, b):
        out = ""
        for k in range(a, b):
            d = v - 2 * k
            out += "[" if d >= 2 else "\\" if d == 1 else "]" if 2 * k < top else " "
        return out

    def pips(c):
        if g.gone >> c & 1:
            return "OUT"
        return "^" * g.trust[c] + "@" * (3 - g.trust[c])
    lines = []
    for b, (name, v, top) in enumerate((("FUEL", g.fuel, g.fuel_max), ("HULL", g.hull, GM.HULL_MAX),
                                        ("HOLD", g.hold_used(), g.hold_max))):
        lines.append(f"{name} {cells(v, top, 0, 7)}{cells(v, top, 7, 10)} {v:3}  {pips(b)}")
    lines.append(f"CASH{('$' + str(g.credit)).rjust(7)} OWE {g.owed:4} {pips(3)}")
    return lines


def card_lines(g):
    """Every line of the card room: the bands, then the card's words and
    answers, or the ending's five lines."""
    lines = band_lines(g)
    if g.over:
        _, e = E.DECK.ending(g)
        lines.append(end_line(g))
        lines += (E.wrap(e.text) + [""] * 3)[:3]
        lines.append(f"SEED {g.seed:04X}  {GM.LEVELS[g.level]}")
    else:
        c = E.DECK.cards[g.card]
        lines += (E.wrap(c.text) + [""] * 3)[:3]
        lines += ["< " + c.words[0], "> " + c.words[1]]
    return [x.rstrip() for x in lines]


def port_lines(g, port, items, sel, amt, board):
    name = P.PORTS[port][0]
    lines = [f"{name.ljust(14)} OWED {g.owed}",
             f"F{g.fuel} H{g.hull} C{g.hold_used()}/{g.hold_max} ${g.credit} T{g.turn}"]
    for i in range(8):
        if i >= len(items):
            lines.append("")
            continue
        it = items[i]
        a = ">" if i == sel else " "
        if it < 3:
            n = amt if i == sel else 0
            price = g.price(port, it)
            verb = f"BUY {n} " if n > 0 else f"SELL {-n} " if n < 0 else ""
            t = f"{verb}{P.GOODS[it]} AT {price}"
        elif it == IT_FUEL:
            t = f"REFUEL{' ' + str(amt) if i == sel else ''} AT {GM.FUEL_PRICE}"
        elif it == IT_REPAIR:
            t = f"REPAIR{' ' + str(amt) if i == sel else ''} AT {GM.REPAIR_PRICE}"
        elif it == IT_PAY:
            t = f"PAY {min(g.credit, g.owed)}"
        elif it == IT_UPG:
            kind, bit = ("TANK", 2) if amt and i == sel else ("HOLD", 1)
            owned = (g.fuel_max != GM.FUEL_MAX) if bit == 2 else (g.hold_max != GM.HOLD_MAX)
            t = f"BIGGER {kind}" + (": DONE" if owned else f" {GM.HOLD_UP_PRICE}")
        elif it == IT_JOB:
            if board is None:
                t = "NO JOB HERE"
            else:
                t = f"{board.units} TO {P.PORTS[board.dest][0][:9].rstrip()} ${board.pay}"
        elif it == IT_LOG:
            if g.cargo_jobs:
                t = "LOG: JOBS ABOARD"
            elif amt and i == sel:
                t = LOG.shown(LOG.code(g))
            else:
                t = "SHIP'S LOG"
        else:
            t = "LEAVE"
        lines.append(f"{a} {t}")
    return [ln.rstrip() for ln in lines]


# ------------------------------------------------------------------ the ROM's side
def ledger(lab):
    ram = lab.m.e3ram[LEDGER]
    offs = [s8(ram[i]) for i in range(27)]
    short = [ram[0x1B + i] for i in range(9)]
    patrol = tuple(ram[0x24:0x29])
    wake = ram[0x29]
    jobs = [tuple(ram[0x30 + 5 * i: 0x35 + 5 * i]) for i in range(9)]
    cargo = [tuple(ram[0x60 + 5 * i: 0x65 + 5 * i]) for i in range(4)]
    return offs, short, jobs, cargo, patrol, wake


def model_ledger(g):
    offs = [g.offsets[i][gd] for i in range(9) for gd in range(3)]
    short = [0 if s is None else s[0] * 64 + s[1] for s in g.short]
    return offs, short


def job_rec(j):
    return (j.dest, j.units, j.pay & 255, j.pay >> 8, j.due)


def settle(lab, limit=600):
    for _ in range(limit):
        room = lab.z("room")
        if lab.z("nextroom") == 0xFF and lab.z("clearing") == 0:
            if room == 1:
                if (lab.z("over") != 0xFF and lab.z("tstage") == 0 and lab.z("ckstep") >= 40
                        and lab.z("nwork") == 0
                        and lab.z("ldirty") == 0 and not any(lab.z("pdirty", i) for i in range(4))):
                    return True
            elif room == 2:
                if lab.z("psel") != 0xFF and lab.z("plines") == 0 and lab.z("plines", 1) == 0:
                    return True
            elif room == 3:
                if lab.z("cstep") == C_DONE:
                    return True
        lab.frame()
    return False


SOUNDS = ("FLY", "DOCK", "CARD", "CASH", "WIN", "LOSE", "TITLE")


def listen(lab, heard):
    """Count the sound effects as they start: the first note of one is a
    write to AUDV0 just after the tick has stepped past its id (sound.inc)."""
    starts = {lab.sym["SND_" + k] + 4: k for k in SOUNDS}
    pos = lab.sym["tptr"] & 0x7F

    def on(line, landing, reg, v, pc):
        if reg == 0x19 and v:
            k = starts.get(lab.m.ram[pos])
            if k:
                heard[k] += 1
    lab.m.on_tia = on


class Game:
    def __init__(self, seed_frame, rnd, rich=False, code=None, lab=None):
        self.lab = lab or Lab(ROM, SYM)
        self.heard = Counter()
        listen(self.lab, self.heard)
        self.rnd = rnd
        self.bad = []
        if lab:
            # SAIL AGAIN: from an ending, fire for the title, the first entry
            # stepped to SAIL AGAIN, and fire: the last game's seed again
            seed = lab.z("seed") | lab.z("seed", 1) << 8
            lab.press(fire=True)
            lab.frames(40)
            lab.press("R")
            lab.frames(20)
            shown = lab.text(57, FONT).rstrip()
            if shown != f"> SAIL AGAIN: SEED {seed:04X}":
                self.bad.append(f"the title's first entry {shown!r}, not SAIL AGAIN with seed {seed:04X}")
            lab.press(fire=True)
            self.ok = settle(self.lab)
            self.seed = seed
            self.g = M2Game(seed, LEVEL_OF_ROM[self.lab.z("level")])
            self.ovl_start = self.lab.z("ovl")        # the overlay the last game left showing
        elif code:
            type_log(self.lab, code)
            self.ok = settle(self.lab)
            self.g = LOG.restore(code)
            self.seed = self.g.rng.s
        else:
            self.lab.frames(seed_frame)
            self.lab.press(fire=True)
            self.ok = settle(self.lab)
            seed = self.lab.z("seed") | self.lab.z("seed", 1) << 8
            self.seed = seed
            self.g = M2Game(seed, LEVEL_OF_ROM[self.lab.z("level")])
        self.cursor = self.g.ship
        self.msg = 0
        self.target = None
        self.step = 0
        # the port room's state, mirrored
        self.items = None
        self.sel = 0
        self.amt = 0
        self.board = None
        self.ovl = getattr(self, "ovl_start", 0)
        self.csel = None            # the card room's chosen answer
        self.pending_port = False   # docked with a card first: the port after it
        self.rich = rich
        if rich and self.ok:
            # 5,000 credits in the ROM and the model alike: a game that pays
            v = 5000
            self.lab.m.ram[(self.lab.sym["credit"] & 0x7F)] = v & 255
            self.lab.m.ram[(self.lab.sym["credit"] & 0x7F) + 1] = v >> 8
            self.g.credit = v
            self.lab.m.ram[self.lab.sym["ldirty"] & 0x7F] = 3   # draw the lines again
            settle(self.lab)

    @classmethod
    def from_log(cls, code, rnd):
        return cls(0, rnd, code=code)

    def push(self, stick="", fire=False):
        self.lab.press(stick, fire=fire)
        self.step += 1
        self.trail = (getattr(self, "trail", []) + [(stick or ("F" if fire else "-"), self.lab.z("room"))])[-10:]
        if not settle(self.lab):
            self.bad.append(f"step {self.step}: never settled (room {self.lab.z('room')})")

    # -------------------------------------------------- checks
    def check(self):
        lab, g = self.lab, self.g
        z = lab.z
        ship = z("ship")
        got = {"ship": (ship & 7, ship >> 3), "fuel": z("fuel"), "hull": z("hull"), "turn": z("turn"),
               "credit": z("credit") | z("credit", 1) << 8, "owed": z("owed") | z("owed", 1) << 8,
               "goods": [z("goods", i) for i in range(3)], "docked": z("docked") & 1,
               "upg": z("upg"), "cargo": z("cargo")}
        want = {"ship": g.ship, "fuel": g.fuel, "hull": g.hull, "turn": g.turn, "credit": g.credit,
                "owed": g.owed, "goods": g.goods, "docked": int(g.docked),
                "upg": (g.hold_max != GM.HOLD_MAX) | (g.fuel_max != GM.FUEL_MAX) << 1,
                "cargo": sum(j.units for j in g.cargo_jobs)}
        for k in want:
            if got[k] != want[k]:
                self.bad.append(f"step {self.step}: {k} ROM {got[k]} model {want[k]}")
        offs, short, jobs, cargo, patrol, wake = ledger(lab)
        mp = (g.patrol[1] * 8 + g.patrol[0], g.beat_i, g.beat_dir & 255, g.chase, g.cool)
        if patrol != mp:
            self.bad.append(f"step {self.step}: patrol ROM {patrol} model {mp}")
        if wake != g.wake[1] * 8 + g.wake[0]:
            self.bad.append(f"step {self.step}: Wake ROM {wake} model {g.wake}")
        self.check_news()
        moffs, mshort = model_ledger(g)
        if offs != moffs:
            self.bad.append(f"step {self.step}: drift ROM {offs} model {moffs}")
        if short != mshort:
            self.bad.append(f"step {self.step}: shortages ROM {short} model {mshort}")
        for i in range(9):
            j = g.jobs[i]
            if (j is None) != (jobs[i][0] == 0xFF) or (j is not None and jobs[i] != job_rec(j)):
                self.bad.append(f"step {self.step}: board {i} ROM {jobs[i]} model {j}")
        rc = sorted(c for c in cargo if c[0] != 0xFF)
        mc = sorted(job_rec(j) for j in g.cargo_jobs)
        if rc != mc:
            self.bad.append(f"step {self.step}: jobs aboard ROM {rc} model {mc}")
        ev = lab.m.e3ram[LEDGER][L_EV:L_EV + 8] + lab.m.e3ram[LEDGER][L_EV + 10:L_EV + 11]
        if z("room") == 3 and z("cstep") >= C_DONE:      # the card room keeps them while it runs
            ev[0], ev[1], ev[2], ev[8] = z("cfl"), z("ctr"), z("cgo"), z("cfl2")
        mev = ([g.flags & 255, sum(t << 2 * c for c, t in enumerate(g.trust)), g.gone]
               + [g.shown >> 8 * i & 255 for i in range(5)] + [g.flags >> 8])
        if list(ev) != mev:
            self.bad.append(f"step {self.step}: the cards' state ROM {list(ev)} model {mev}")
        self.check_sable()
        if z("lamps") != g.lamps:
            self.bad.append(f"step {self.step}: lamps ROM {z('lamps')} model {g.lamps}")
        if g.over or g.card is not None:
            if z("room") != 3:
                self.bad.append(f"step {self.step}: the model shows {'an ending' if g.over else 'a card'},"
                                f" the ROM is in room {z('room')}")
            else:
                self.check_card()
        elif z("room") == 1:
            self.check_chart()
        elif z("room") == 2:
            self.check_port()
        else:
            self.bad.append(f"step {self.step}: the ROM is in room {z('room')}, the model on the chart")

    def check_news(self):
        """The history, the delay map, the rings and the reports."""
        lab, g = self.lab, self.g
        sec = lambda p: p[1] * 8 + p[0]
        news = lab.m.e3ram[5]
        hist = lab.m.e3ram[4]
        delay = [news[i] for i in range(64)]
        want = [N.sector_delay(g, (i & 7, i >> 3)) for i in range(64)]
        # The map is redone when a card lights a lamp, by the chart: docked
        # at the lamp on a port, it waits for the chart (news.inc, NLamp).
        if delay != want and lab.z("room") == 1:
            self.bad.append(f"step {self.step}: delay map ROM {delay} model {want}")
        for k in range(16):
            slot = (g.turn - 1 - k) & 15
            h = g.history[k]
            if news[0x40 + slot] != sec(h.patrol) or news[0x50 + slot] != sec(h.wake):
                self.bad.append(f"step {self.step}: ring {k} back ROM {news[0x40 + slot]},{news[0x50 + slot]}"
                                f" model {h.patrol},{h.wake}")
                break
            offs = [s8(hist[slot * 64 + i]) for i in range(27)]
            short = [hist[slot * 64 + 27 + i] for i in range(9)]
            moffs = [h.offsets[i][gd] for i in range(9) for gd in range(3)]
            mshort = [0 if s is None else s[0] * 64 + s[1] for s in h.short]
            if offs != moffs or short != mshort:
                self.bad.append(f"step {self.step}: history {k} back differs")
                break
        if lab.z("room") == 1:
            rp, rw = N.report(g, "patrol"), N.report(g, "wake")
            rs = N.report(g, "sable")
            got = (lab.z("rpat"), lab.z("rpatk"), lab.z("rwake"), lab.z("rsable"))
            want = (((sec(rp[0]), rp[1]) if rp else (255, 255)) + ((sec(rw[0]),) if rw else (255,))
                    + ((sec(rs[0]),) if rs else (255,)))
            if got != want:
                self.bad.append(f"step {self.step}: reports ROM {got} model {want}")

    def check_chart(self):
        lab, g = self.lab, self.g
        t1, t2 = lab.text(64, FONT).rstrip(), lab.text(72, FONT).rstrip()
        ovl = N.OVERLAYS[self.ovl]
        if g.over:
            want1 = end_line(g)
        elif self.msg:
            want1 = MSG_TEXT[self.msg]
            if self.msg == MSG["OV2"]:
                want1 = N.select_line(g, ovl, want1)
        else:
            want1 = N.line1(g, self.cursor, ovl)
        if t1 != want1:
            self.bad.append(f"step {self.step}: line 1 ROM {t1!r} model {want1!r}")
        if t2 != g.line2():
            self.bad.append(f"step {self.step}: line 2 ROM {t2!r} model {g.line2()!r}")
        if rom_symbols(lab) != expected_symbols(g, self.cursor, lab.z("frame") >> 4 & 1):
            self.bad.append(f"step {self.step}: the map's symbols differ")
        level = {0x8D: 0, 0x8E: 1, 0x8C: 2}
        got = []
        for r in range(8):
            ram = lab.m.e3ram[1 if r < 4 else 2]
            base = lab.sym[f"CkBE{r & 3}"] - 0xF000
            got += [level.get(ram[base + 3 * i], "?") for i in range(8)]
        want = N.overlay(g, N.OVERLAYS[self.ovl])
        if got != want:
            self.bad.append(f"step {self.step}: overlay {N.OVERLAYS[self.ovl]} ROM {got} model {want}")
        if lab.z("ovl") != self.ovl:
            self.bad.append(f"step {self.step}: overlay ROM {lab.z('ovl')} model {self.ovl}")

    def check_sable(self):
        """Sable's ship, goal and jobs aboard in the ledger, and where the
        history keeps it, against the model's (model/sable.py)."""
        lab, g = self.lab, self.g
        ram = lab.m.e3ram[LEDGER]
        sb = g.sable
        r = ram[0x80:0x90]
        got = {"ship": (r[0] & 7, r[0] >> 3), "fuel": r[1], "hull": r[2], "credit": r[3] | r[4] << 8,
               "owed": r[5] | r[6] << 8, "docked": r[7] & 1, "goods": list(r[9:12]), "cargo": r[12],
               "goal": None if r[14] == 0xFF else (r[14], SABLE_WHY[r[15]])}
        want = {"ship": sb["ship"], "fuel": sb["fuel"], "hull": sb["hull"], "credit": sb["credit"],
                "owed": sb["owed"], "goods": sb["goods"], "cargo": sum(j.units for j in sb["cargo_jobs"]),
                "docked": int(sb["docked"]), "goal": sb["goal"]}
        for k in want:
            if got[k] != want[k]:
                self.bad.append(f"step {self.step}: Sable's {k} ROM {got[k]} model {want[k]}")
        rc = sorted(tuple(ram[0x90 + 5 * i: 0x95 + 5 * i]) for i in range(4) if ram[0x90 + 5 * i] != 0xFF)
        mc = sorted(job_rec(j) for j in sb["cargo_jobs"])
        if rc != mc:
            self.bad.append(f"step {self.step}: Sable's jobs ROM {rc} model {mc}")
        h = g.history[0]
        slot = (g.turn - 1) & 15
        hist = lab.m.e3ram[4]
        got = (hist[slot * 64 + 42], hist[slot * 64 + 43], lab.m.e3ram[5][0x70 + slot])
        want = (h.sable[1] * 8 + h.sable[0], int(not h.sable_free), h.sable[1] * 8 + h.sable[0])
        if got != want:
            self.bad.append(f"step {self.step}: Sable in the history ROM {got} model {want}")

    def check_card(self):
        lab, g = self.lab, self.g
        want = card_lines(g)
        for k, row in enumerate(CARD_ROWS):
            got = lab.text(row, FONT).rstrip()
            if got != want[k]:
                self.bad.append(f"step {self.step}: card line {k} ROM {got!r} model {want[k]!r}")
        if not g.over:
            if lab.z("ccard") != g.card:
                self.bad.append(f"step {self.step}: card ROM {lab.z('ccard')} model {g.card}")
            sel = 0xFF if self.csel is None else self.csel
            if lab.z("csel") != sel:
                self.bad.append(f"step {self.step}: answer chosen ROM {lab.z('csel')} model {sel}")
        self.cards = getattr(self, "cards", Counter())
        self.cards[("END " + g.over) if g.over else E.DECK.cards[g.card].id] += 1

    def check_port(self):
        lab, g = self.lab, self.g
        port = port_of(g)
        if self.items is None or port is None:
            self.bad.append(f"step {self.step}: the ROM is in port and the model is not")
            return
        want = port_lines(g, port, self.items, self.sel, self.amt, self.board)
        rows = [8 * k for k in range(8)] + [64, 72]
        for k, row in enumerate(rows):
            got = lab.text(row, FONT).rstrip()
            if got != want[k]:
                self.bad.append(f"step {self.step}: port line {k} ROM {got!r} model {want[k]!r}")
        if lab.z("psel") != self.sel or s8(lab.z("pamt")) != self.amt:
            self.bad.append(f"step {self.step}: port choice ROM {lab.z('psel')},{s8(lab.z('pamt'))}"
                            f" model {self.sel},{self.amt}")

    # -------------------------------------------------- playing
    def steer(self, to):
        """Pushes that move the cursor to a sector."""
        while self.cursor != to and not self.bad:
            cx, cy = self.cursor
            if to[0] > cx:
                d, self.cursor = "R", (cx + 1, cy)
            elif to[0] < cx:
                d, self.cursor = "L", (cx - 1, cy)
            elif to[1] > cy:
                d, self.cursor = "D", (cx, cy + 1)
            else:
                d, self.cursor = "U", (cx, cy - 1)
            self.msg = 0
            self.push(d)
            self.check()

    def enter_port(self):
        g = self.g
        self.msg = 0                # back on the chart, line 1 starts afresh
        port = port_of(g)
        if any(j.dest == port for j in g.cargo_jobs):
            g.act(("deliver",))
        self.items = items_of(g, port)
        self.board = g.jobs[port]
        self.sel = 0
        self.amt = default_amount(g, port, self.items[0])

    def chart_turn(self):
        """One action on the chart: fly toward the target, dock, or wait.
        Now and then SELECT first, for the next overlay."""
        g, rnd = self.g, self.rnd
        if rnd.random() < 0.3:
            self.ovl = (self.ovl + 1) & 3
            self.msg = MSG[f"OV{self.ovl}"]
            self.lab.press(select=True)
            self.step += 1
            self.trail = (getattr(self, "trail", []) + [("SEL", self.lab.z("room"))])[-10:]
            if not settle(self.lab):
                self.bad.append(f"step {self.step}: never settled after SELECT")
            self.check()
        if self.rich:
            self.target = P.COUNTING_HOUSE
        elif self.target is None or rnd.random() < 0.05:
            self.target = rnd.randrange(P.N_PORTS)
        tpos = P.PORTS[self.target][1]
        if g.ship == tpos or (port_of(g) is not None and not self.rich and rnd.random() < 0.25):
            # dock here, or go back in if docked
            self.steer(g.ship)
            was = g.docked
            if not was:
                g.act(("dock",))
            self.push(fire=True)
            if not g.over:
                if g.card is None:
                    self.enter_port()
                else:
                    self.pending_port = True
            self.target = None
            return
        to = GM.step_toward(g.ship, tpos)
        if rnd.random() < 0.08:
            to = g.ship                     # wait a turn (or dock, at a port)
            if port_of(g) is not None:
                to = GM.step_toward(g.ship, tpos)
        self.steer(to)
        if to == g.ship:
            g.act(("wait",))
            self.msg = 0
        elif g.fuel >= g.fly_cost(to):
            g.act(("fly", to))
            self.msg = 0
        else:
            self.msg = MSG["FUEL"]
        self.push(fire=True)

    def card_round(self, i=None):
        """Choose an answer, sometimes the other first, and give it."""
        g, rnd = self.g, self.rnd
        if i is None:
            i = rnd.randrange(2)
        if rnd.random() < 0.3:
            self.csel = 1 - i
            self.push("L" if self.csel == 0 else "R")
            self.check()
        self.csel = i
        self.push("L" if i == 0 else "R")
        self.check()
        g.act(("answer", i))
        self.csel = None
        self.msg = 0
        self.push(fire=True)
        if not g.over and g.card is None and self.pending_port:
            self.pending_port = False
            self.enter_port()

    def port_round(self):
        """A few things in the port, then LEAVE."""
        g, rnd = self.g, self.rnd
        port = port_of(g)
        for k in range(rnd.randrange(2 if self.rich else 1, 5)):
            if g.over or self.bad:
                return
            want = rnd.randrange(len(self.items))
            if k == 0 and g.fuel < 8 and rnd.random() < 0.8:
                want = self.items.index(IT_FUEL)        # a captain who refuels
            if self.rich and IT_PAY in self.items and k == 1:
                want = self.items.index(IT_PAY)
            if k == 0 and IT_LOG in self.items and not g.cargo_jobs and rnd.random() < 0.7:
                want = self.items.index(IT_LOG)     # the ship's log, to try it later
            self.choose(want)
            r = amount_range(g, port, self.items[self.sel])
            if r and rnd.random() < 0.5:
                for _ in range(rnd.randrange(1, 4)):
                    d = rnd.choice((-1, 1))
                    if self.items[self.sel] == IT_UPG:
                        pass
                    if r[0] <= self.amt + d <= r[1]:
                        self.amt += d
                    self.push("L" if d < 0 else "R")
                    self.check()
            elif self.items[self.sel] == IT_UPG and rnd.random() < 0.5:
                self.amt ^= 1
                self.push("R")
                self.check()
            if self.items[self.sel] == IT_LEAVE:
                break
            self.fire_item()
            if not g.over:
                self.check()
        if not g.over and not self.bad:
            self.choose(len(self.items) - 1)
            self.push(fire=True)
            self.items = None

    def choose(self, want):
        g = self.g
        port = port_of(g)
        while self.sel != want and not self.bad:
            d = "D" if want > self.sel else "U"
            self.sel += 1 if d == "D" else -1
            self.amt = default_amount(g, port, self.items[self.sel])
            self.push(d)
            self.check()

    def fire_item(self):
        g = self.g
        port = port_of(g)
        it, n = self.items[self.sel], self.amt
        if it < 3:
            if n > 0:
                g.act(("buy", it, n))
            elif n < 0:
                g.act(("sell", it, -n))
        elif it == IT_FUEL and n:
            g.act(("refuel", n))
        elif it == IT_REPAIR and n:
            g.act(("repair", n))
        elif it == IT_PAY and min(g.credit, g.owed):
            g.act(("pay", min(g.credit, g.owed)))
        elif it == IT_UPG:
            kind = "tank" if n else "hold"
            if ("upgrade", kind) in g.legal():
                g.act(("upgrade", kind))
        elif it == IT_JOB:
            if ("take",) in g.legal():
                g.act(("take",))
                self.board = None
        elif it == IT_LOG:
            self.push(fire=True)
            if LOG.can_log(g):
                self.amt = 1
                self.logs = getattr(self, "logs", []) + [(LOG.code(g), self.step)]
            return
        self.push(fire=True)
        if not g.over:
            self.amt = default_amount(g, port, self.items[self.sel])

    def poke(self, name, v):
        self.lab.m.ram[self.lab.sym[name] & 0x7F] = v

    def mark(self, s):
        """ChMark: the sector's pair is to be drawn again, as ChMove does for
        the sector the cursor leaves, or its corners stay."""
        q = (s >> 3) * 4 + (s & 7) // 2
        a = self.lab.sym["pdirty"] + (q >> 3)
        self.lab.m.ram[a & 0x7F] |= 1 << (q & 7)

    def probe(self):
        """Line 1 for every sector under every overlay, against the model, by
        setting the cursor and the overlay directly: the random play rarely
        puts the cursor on a shortage, the Wake or a far sector. Only line 1
        is drawn again, and both are put back."""
        lab, g = self.lab, self.g
        if lab.z("room") != 1 or g.over or self.msg:
            return
        self.probes = getattr(self, "probes", Counter())
        cur, ovl = lab.z("cursor"), lab.z("ovl")
        for o in range(4):
            self.poke("ovl", o)
            for s in range(64):
                self.mark(lab.z("cursor"))
                self.poke("cursor", s)
                self.poke("ldirty", 1)
                if not settle(lab):
                    self.bad.append(f"step {self.step}: line 1 never settled")
                    return
                pos = (s & 7, s >> 3)
                want = N.line1(g, pos, N.OVERLAYS[o])
                got = lab.text(64, FONT).rstrip()
                f = N.fact(g, pos, N.OVERLAYS[o])
                self.probes[(N.OVERLAYS[o], "".join("n" if c.isdigit() else c for c in f).replace("nn", "n"))] += 1
                if got != want:
                    self.bad.append(f"step {self.step}: probe line 1 ROM {got!r} model {want!r}")
                    return
        self.poke("ovl", ovl)
        self.mark(lab.z("cursor"))
        self.poke("cursor", cur)
        self.mark(cur)
        self.poke("ldirty", 1)
        settle(lab)

    def play(self, steps):
        self.check()
        probed = 0
        while self.step < steps and not self.g.over and len(self.bad) < 6:
            if self.g.card is not None and self.lab.z("room") != 3:
                break                       # the model shows a card the ROM does not (checked)
            if self.lab.z("room") == 3:
                self.card_round()
            elif self.lab.z("room") == 2:
                self.port_round()
            else:
                if self.step >= probed + 40:
                    probed = self.step
                    self.probe()
                self.chart_turn()
            if not self.g.over:
                self.check()
        if self.g.over and not self.bad:
            self.check()


def every_card(rnd):
    """Each card put up as the draw would leave it, in the ROM and the model
    alike, and each answer given (but one that ends the game), the state
    compared after each; then turns more, as the answers left the world
    (decisions 30). A game draws few of the cards; this shows them all."""
    game = Game(40, rnd)
    lab, g = game.lab, game.g
    given, cards = 0, 0
    for c in E.DECK.cards:
        for i in (0, 1):
            effs = c.effects[i]
            if any(op == E.E_END for op, _ in effs):
                continue
            if any(op == E.E_LEAVE for op, _ in effs) and bin(g.gone).count("1") >= 2:
                continue                        # not the last of the crew
            if game.bad or g.over or not game.ok or lab.z("room") != 1:
                break
            for name, top in (("fuel", 12), ("hull", 12)):   # enough to go on with
                if getattr(g, name) < top:
                    setattr(g, name, top)
                    lab.m.ram[lab.sym[name] & 0x7F] = top
            lab.m.e3ram[LEDGER][L_EV + 3 + 5] = c.index     # L_EVCARD
            lab.m.ram[lab.sym["nextroom"] & 0x7F] = 3       # the card room
            g.card = c.index
            if not settle(lab):
                game.bad.append(f"card {c.id}: the card room never settled")
                break
            game.check()
            game.card_round(i)
            given += 1
            while g.card is not None and not g.over and not game.bad:
                game.card_round()                           # the card it led to
            if not g.over:
                game.check()
        else:
            cards += 1
            continue
        break
    n = given
    if game.ok and not g.over and not game.bad:
        game.play(game.step + 80)
    results = [(cards == len(E.DECK.cards) and not game.bad,
                f"every card: {cards} of {len(E.DECK.cards)}, {n} answers, then turn {g.turn}, "
                f"ended {g.over or 'playing'}" + ("" if not game.bad else "; " + "; ".join(game.bad[:4])))]
    game.lab.finish(results)
    return results, game.heard


def type_log(lab, code):
    """On the title: FROM THE SHIP'S LOG, the code typed, fire."""
    lab.frames(30)
    lab.press("R")
    lab.press(fire=True)
    lab.frames(20)
    cur = "AAAAAAAAAAAAAAAAAAA"
    lab_code = cur
    for i, ch in enumerate(code):
        k = (LOG.ALPHABET.index(ch) - LOG.ALPHABET.index(lab_code[i])) % 32
        for _ in range(k if k <= 16 else 32 - k):
            lab.press("U" if k <= 16 else "D")
        lab.press("R")
    lab.press(fire=True)


def log_round_trip(codes, rnd):
    """Each code typed into a fresh cartridge: the game it puts back, against
    model/log.py's, and a few turns more. Then a code with a letter changed,
    which the title must refuse."""
    results = []
    for code in codes:
        game = Game.from_log(code, rnd)
        if game.ok:
            game.play(game.step + 60)
        g = game.g
        results.append((not game.bad and game.ok,
                        f"from the log {LOG.shown(code)}: turn {g.turn}, ended {g.over or 'playing'}"
                        + ("" if not game.bad else "; " + "; ".join(game.bad[:4]))))
    if codes:
        code = codes[0]
        bad = code[:4] + LOG.ALPHABET[(LOG.ALPHABET.index(code[4]) + 3) % 32] + code[5:]
        lab = Lab(ROM, SYM)
        type_log(lab, bad)
        left = False
        for _ in range(600):
            lab.frame()
            left |= lab.z("room") != 0
            if left and lab.z("room") == 0 and lab.z("tdirty") == 0 and lab.z("clearing") == 0:
                break
        got = lab.text(64, FONT).rstrip()
        results.append((got == "THAT IS NOT A SHIP'S LOG" and lab.z("room") == 0,
                        f"a code with a letter changed is refused: {got!r}"))
        lab.finish(results)
    return results


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--games", type=int, default=4)
    ap.add_argument("--steps", type=int, default=400)
    ap.add_argument("--seed", type=int, default=2026)
    a = ap.parse_args()
    rnd = random.Random(a.seed)
    results = []
    probes, cards, logs, heard = Counter(), Counter(), [], Counter()
    first = None
    for n in range(a.games + 1):
        game = Game(40 + 29 * n, rnd, rich=(n == a.games))   # the last: a rich one that pays
        if game.ok:
            game.play(a.steps)
        g = game.g
        results.append((not game.bad and game.ok,
                        f"game {n + 1}: seed {game.seed}, turn {g.turn}, {game.step} pushes, "
                        f"ended {g.over or 'playing'}, owed {g.owed}, credit {g.credit}; "
                        + ", ".join(f"{k} {v}" for k, v in sorted(Counter(x[0] for x in g.log).items()))
                        + ("" if not game.bad else "; " + "; ".join(game.bad[:6])
                           + f"; last pushes {getattr(game, 'trail', [])}")))
        game.lab.finish(results)
        probes += getattr(game, "probes", Counter())
        cards += getattr(game, "cards", Counter())
        heard += game.heard
        if first is None and game.g.over and not game.bad:
            first = game.lab
        logs += [c for c, _ in getattr(game, "logs", [])]
    results += log_round_trip(logs[:2], rnd)
    r, h = every_card(rnd)
    results += r
    heard += h
    if first is not None:                 # SAIL AGAIN, on the first game's cartridge
        again = Game(0, rnd, lab=first)
        if again.ok:
            again.play(60)
        results.append((not again.bad and again.ok,
                        f"sail again: seed {again.seed:04X}, turn {again.g.turn}"
                        + ("" if not again.bad else "; " + "; ".join(again.bad[:4]))))
    results.append((all(heard[k] for k in SOUNDS),
                    "sounds heard: " + ", ".join(f"{k} {heard[k]}" for k in SOUNDS)))
    print("cards seen:", ", ".join(f"{k} {v}" for k, v in sorted(cards.items())))
    print("line 1 probed:", ", ".join(f"{o} {k or '-'} {v}" for (o, k), v in sorted(probes.items())))
    report(results)


if __name__ == "__main__":
    main()

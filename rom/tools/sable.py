"""Sable's tables for the cartridge, from the model (model/sable.py, places.py).

    python3 tools/sable.py OUTDIR      writes OUTDIR/sable_tables.inc
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
from model import game as G       # noqa: E402
from model import places as P     # noqa: E402
from model import sable as S      # noqa: E402

WHY = ["deliver", "sell", "fuel", "pay", "buy"]


def main(outdir):
    sec = lambda p: p[1] * 8 + p[0]
    sells = sorted(P.SELLS)
    out = ["; Made by tools/sable.py from model/. Do not edit.",
           f"SB_START_SEC   = {sec(S.START)}",
           f"SB_START_CRED  = {S.START_CREDIT}",
           f"SB_RESERVE     = {S.RESERVE}",
           f"SB_FUEL_LOW    = {S.FUEL_LOW}",
           f"SB_MAX_ACTIONS = {S.MAX_ACTIONS}",
           f"N_SELLS        = {len(sells)}"]
    out += [f"WHY_{w.upper()} = {i}" for i, w in enumerate(WHY)]
    out.append("; The tables, laid down in each of Sable's slices with its prefix.")
    out.append("        MAC SBTABLES")
    out.append("{1}Base  .byte " + ",".join(str(P.BASE_PRICE[g][i])
                                          for i in range(P.N_PORTS) for g in range(P.N_GOODS)))
    out.append("{1}PortSec .byte " + ",".join(str(sec(p)) for _, p in P.PORTS))
    out.append("{1}LampSec .byte " + ",".join(str(sec(p)) for p in P.LAMPS))
    out.append("{1}SellG .byte " + ",".join(str(g) for g, _ in sells))
    out.append("{1}SellP .byte " + ",".join(str(a) for _, a in sells))
    # the good each port makes (sells), or $FF
    makes = [next((g for g, a in sells if a == i), 0xFF) for i in range(P.N_PORTS)]
    out.append("{1}Makes .byte " + ",".join(str(m) for m in makes))
    choir = [int((s % 8, s // 8) in P.CHOIR) for s in range(64)]
    out.append("{1}Choir")
    for i in range(0, 64, 16):
        out.append("        .byte " + ",".join(str(c) for c in choir[i:i + 16]))
    out.append("        ENDM")
    with open(os.path.join(outdir, "sable_tables.inc"), "w") as f:
        f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])

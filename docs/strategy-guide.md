# Collateral: Captain's Almanac, Tips & Strategy Guide

*Compiled from the Counting House's public tariff rolls, Lamp Guild charts, and five hundred simulated voyages on the Selvage.*

Everything up to **Field Notes (Spoilers)** is safe to read before your first run. The final section discusses specific event cards, delayed consequences, and story endings.

---

## 1. Welcome to the Selvage (a trader's note)

The Ledger will tell you the Selvage is a simple market: nine ports, three goods, forty turns to pay back what you borrowed for the hull. Pell, who used to audit the Ledger's own books before they struck him off, will tell you there are three things the brochure leaves out:

1. **You never buy or sell on today's prices unless you are already docked.** Every number on the chart is as old as the trip it took to reach you.
2. **Interest is smaller than you think; wasted turns are larger.** Over forty turns, an untouched loan grows by only about 17%. Making an early trip across the map just to shave $20 in interest usually costs you an entire trade run worth $500.
3. **Captain Ferro Sable is not decoration.** Sable starts at Nobody's with $800 in pocket and plays the same market you do. If you hear about a fat shortage eight sectors away and dawdle, Sable will drain it before you dock.

---

## 2. The numbers at a glance

From 500 simulated games at each difficulty level played by the model's careful captain (the heuristic trader in `model/players.py`, which sees only stale news just as a human captain does):

| Level | Starting loan | If left untouched to turn 40 | Careful captain win rate | Median winning turn | Sable pays off |
| --- | --- | --- | --- | --- | --- |
| **EASY** | $1,000 | $1,168 (+$168) | 88.2% | Turn 27 (90% by turn 33) | 41.4% |
| **NORMAL** | $1,250 | $1,462 (+$212) | 75.0% | Turn 28 (90% by turn 37) | 33.0% |
| **HARD** | $1,500 | $1,754 (+$254) | 57.8% | Turn 33 (90% by turn 38) | 26.6% |

The model's oracle (which cheats by seeing future dice rolls) pays off **100%** of EASY seeds, **99%** of NORMAL seeds, and **93%** of HARD seeds. If you lose on NORMAL, the seed was almost certainly winnable — write down the hex seed on the ending screen and try `SAIL AGAIN` on the title with a different route.

---

## 3. Trade routes and the Eastern Loop

Only three ports produce goods: **Plenty** (grain), **Thin Soup** (ore), and **Tonne's Yard** (parts). Prices wander up to ±9 from their base each turn, and every 4 units traded moves the local price by 1.

Here are the base margins ranked by **credits per unit per turn** (including 1 turn to dock):

### Grain from Plenty (`F6`, base $18)
| Buyer | Sector | Base price | Base margin | Distance | Margin / turn |
| --- | --- | --- | --- | --- | --- |
| **Nobody's** | G4 | $54 | **+$36/u** | 3 | **~$9.0/u** |
| Thin Soup | G6 | $30 | +$12/u | 1 | ~$6.0/u |
| Dry Well | C8 | $45 | +$27/u | 5 | ~$4.5/u |
| Halfway | D5 | $36 | +$18/u | 3 | ~$4.5/u |
| Fort Patience | A7 | $48 | +$30/u | 6 | ~$4.3/u |
| Counting House | B2 | $42 | +$24/u | 8 | ~$2.7/u |

### Ore from Thin Soup (`G6`, base $24)
| Buyer | Sector | Base price | Base margin | Distance | Margin / turn |
| --- | --- | --- | --- | --- | --- |
| **Tonne's Yard** | H8 | $51 | **+$27/u** | 3 | **~$6.8/u** |
| Lantern Row | E1 | $54 | +$30/u | 7 | ~$3.8/u |
| Halfway | D5 | $42 | +$18/u | 4 | ~$3.6/u |
| Counting House | B2 | $48 | +$24/u | 9 | ~$2.4/u |

### Parts from Tonne's Yard (`H8`, base $30)
| Buyer | Sector | Base price | Base margin | Distance | Margin / turn |
| --- | --- | --- | --- | --- | --- |
| **Dry Well** | C8 | $57 | **+$27/u** | 5 | **~$4.5/u** |
| Plenty | F6 | $48 | +$18/u | 4 | ~$3.6/u |
| Nobody's | G4 | $51 | +$21/u | 5 | ~$3.5/u |
| Fort Patience | A7 | $60 | +$30/u | 8 | ~$3.3/u |
| Lantern Row | E1 | $54 | +$24/u | 10 | ~$2.2/u |
| Halfway | D5 | $45 | +$15/u | 7 | ~$1.9/u |

### The strongest opening on the board
You start at **Halfway (`D5`)** with **$300** and **12 fuel**. Plenty (`F6`) is only 3 sectors away.
- **Step 1:** Plot a course straight to **Plenty** (arrive turn 4), dock, and buy a full hold of **grain** (16 units at ~$18 ≈ $288).
- **Step 2:** Haul 3 sectors north to **Nobody's (`G4`)**. Selling 16 grain there at ~$54 turns $300 into **$850–$950** by turn 8 — and Nobody's sits far from the Ledger's patrol beat.
- **Step 3 (the Eastern Loop):** From Nobody's, either grab a fat job heading northwest toward the **Counting House**, or drop 2 sectors south to **Thin Soup (`G6`)**, fill up on **ore**, and haul 3 sectors southeast to **Tonne's Yard (`H8`)** for another **+$400 to +$600**.

Two clean eastern runs plus one or two jobs heading toward `B2` will clear a NORMAL loan with ten turns to spare.

---

## 4. Seven practical rules for beating Turn 40

1. **Keep working capital; pay the loan in one or two trips.**
   Interest is 2% every 5 turns. On NORMAL, waiting until turn 25–30 to pay in one lump sum costs only ~$150 extra, whereas burning 12 turns flying empty to the Counting House at turn 15 costs you a $500 cargo run. Only visit the Counting House early if a job or a shortage already pays for the trip there.
2. **Use `MARKET` for shortage forecasts, not guesswork.**
   A shortage starts at **+$40/unit** and falls by **$4 every turn** (and $2 per unit sold into it). When you press `SELECT` to the `MARKET` overlay and put the cursor on a port, Line 1 already subtracts the news age *and* your flight time (`ORE +24`). If it still shows `+16` or better, it is worth chasing — unless Sable was last reported next door to it.
3. **Relight dark lamps if you are passing by with parts.**
   With only two starting lamps lit, average news delay across the map is **4.8 to 5.2 turns**. With all four lit it drops to **3.76 turns**. Carry 1 unit of parts out of Tonne's Yard if you plan to cross the southern lamps (`C7` or `G7`): stepping onto a dark lamp triggers Wren's repair card (`+1` Wren trust, fresher market and patrol reports for the rest of the game).
4. **Stay out of the Counting House–Halfway corridor when you can.**
   The Ledger's patrol cutter walks between `B2` and `D5`. Check the `DANGER` overlay before crossing the middle of the map: red is where it was last seen, amber is how far it could have moved since. One fine is only $50, but four or five fines quietly eat your margin (see Voyage 3 below).
5. **Respect the Choir (`B4`, `C4`, `B5`).**
   Each Choir sector costs **2 fuel** and flips a 50/50 coin to take **2 hull** ($20 in repairs). Multi-sector course plotting automatically skirts the Choir whenever an equal-length clear step exists — only enter it deliberately if you want Moss's Choir event.
6. **Stack jobs onto routes you are already flying.**
   Job pay scales with distance and cargo (`9 × distance × (units + 4)`), and you can hold up to four jobs at once. A 4-unit job from Tonne's Yard to the Counting House pays **~$864** — more than half a NORMAL loan — and still leaves 12 units of hold free for goods. Always check the due turn before taking one: late deliveries pay nothing.
7. **Tonne's Yard upgrades are situational.**
   `BIGGER HOLD` ($150 for +8 cargo) pays for itself in a single grain or ore run *only* if you buy it before turn 20 and still have at least two full runs left. `BIGGER TANK` ($150 for +10 fuel) is rarely needed on NORMAL unless you plan long diagonal runs without refuelling.

---

## 5. Three simulated voyages

Every voyage below was played by the Python model's careful captain on **NORMAL ($1,250 loan)** with full rules, patrol, event cards, and rival Captain Sable active.

### Voyage 1 — The textbook sprint (`SEED 000A`)
**Result:** `PAID` on **Turn 17**, **$333** cash left, **1** patrol fine, Sable still in debt.

- **T02:** Moss grows over the fuel gauge; captain leaves it (`+1` Moss trust, `-1` fuel).
- **T04–T05:** Docks at **Plenty (`F6`)**, buys **16 grain** ($300 → $92).
- **T08–T09:** Docks at **Nobody's (`G4`)**. Takes the wet-coat crate job for **+$150** upfront, sells all 16 grain into a hot market (**$242 → $1,170**!), and picks up a **5-unit job to Counting House** paying **$567** (due T20).
- **T11:** Patrol catches the ship at `E3` (`-$50`).
- **T16–T17:** Docks at **Counting House (`B2`)**, delivers the job (**$1,092 → $1,659**), and pays off the full **$1,326** loan on Turn 17 — 23 turns ahead of deadline.

**Takeaway:** The Plenty → Nobody's grain run plus one Counting House return job can win a game in under twenty turns. Do not overthink a clean seed.

---

### Voyage 2 — The Eastern Loop & Sable race (`SEED 001F`)
**Result:** `PAID` on **Turn 32**, **$534** cash left, **2** patrol fines, **Sable paid first on Turn 22**.

- **T04–T09:** Classic opening — **Plenty** (16 grain) → **Nobody's** (takes crate `+$150`, sells grain for $752, grabs a $432 job to Dry Well). Takes a $50 patrol fine at `G4`.
- **T11–T16:** Pivots straight into the second half of the Eastern Loop: docks at **Thin Soup (`G6`)**, buys **14 ore**, pays $100 to clear Tonne's scrap order along the way, sells all 14 ore at **Tonne's Yard (`H8`)** ($484 → $1,198), and grabs an **$864 job to Counting House** (due T35).
- **T19–T22:** The crate starts knocking — opens it and lets **Bit** stay (`+1` Tonne trust). At **Dry Well (`C8`)**, the buyer sees the empty box; the captain shows him out (`-3` hull instead of paying $150 back). Delivers the Dry Well job late (T22 vs due T21 — zero pay!), so the $864 Counting House job is now the whole run.
- **T26–T27:** Another $50 patrol fine at `A5`. Word arrives that **Sable paid off on Turn 22**; the crew raises a glass (`-$20`, `+1` Pell trust).
- **T31–T32:** Docks at **Counting House**, declines the Ledger's desk offer, delivers the $864 job (**$1,076 → $1,940**), and clears **$1,406** with $534 left over.

**Takeaway:** Two lessons in one run: (1) chaining **Plenty → Nobody's → Thin Soup → Tonne's Yard** generates huge cash even when you eat fines, a scrap fee, and a missed job deadline; (2) **Sable winning the race does not end your game** — stay steady and finish your contract.

---

### Voyage 3 — Death by five fines (`SEED 0016`)
**Result:** `SEIZED` on **Turn 41**, **$208 short**, **5** patrol fines, Sable did not pay.

- **T04–T09:** Great start — Plenty (12 grain) → Nobody's (`+$150` crate, sells grain to $906, takes $441 job to Counting House).
- **T11–T17:** Pays $100 for Tonne's scrap order, takes a $50 patrol fine at `D2`, docks at **Counting House** on T16, delivers the job ($1,157), and **pays $797 down early** (reducing owed from $1,326 to $529, leaving only $360 in pocket).
- **T18–T31:** Stuck hovering around the middle of the map with thin cash, the ship crosses the patrol corridor over and over — taking **four more patrol fines** (`C3`, `Halfway`, `D2`, `Lantern Row`: another **-$200**!) while chasing a small $270 job to Lantern Row instead of rebuilding cargo capital in the east.
- **T36–T37:** Docks at **Counting House**, refuses the desk, pays the remaining $366 — leaving **$204** owed ($208 after T40 interest) with $0 cash and 3 turns left. Seized on Turn 41.

**Takeaway:** Five patrol fines (**$250**) exceeded the entire **$208** shortfall. Paying down half the loan on Turn 17 starved the hold of buying cash right when a single 16-unit grain run would have ended the game cleanly.

---

## 6. Field notes: stories, consequences & endings (SPOILERS)

> **Spoiler warning:** Stop reading here if you want to discover the Selvage's story cards and twelve endings on your own.

### The four main story arcs
1. **The war that ended (`Fort Patience` → `Counting House` → `Fort Patience`):**
   Dock at Fort Patience (`A7`) and tell the Major the war is over, then offer to fetch stamped proof. Buy the treaty at the Counting House for **$120** and bring it back to Fort Patience. Offering a lift home pays **+$500** (`+1` Wren trust) and unlocks the special **peace** victory ending.
2. **The crate (`Nobody's` → open space → `Dry Well`):**
   At Nobody's (turns 3–32), taking the crate pays **+$150** upfront. Delivering it unopened to Dry Well pays a **+$100** bonus (or `+1` Pell trust). If it starts knocking in space and you open it, **Bit** the small robot climbs out — letting Bit stay unlocks special Bit endings (both win and loss!), though the Dry Well buyer will demand $150 back or knock 3 off your hull.
3. **Wren's sealed packet (open space → `Dry Well`):**
   Between turns 5 and 30, agree to deliver Wren's 12-year-old packet to Dry Well for trust (`+1` to `+2`) and **+$60**.
4. **Moss's Choir map (`The Choir` → `The Wake`):**
   Flying through the Choir with Moss aboard can draw a map card. Following it into the Wake's current sector lets you cut **+4 parts** out of a wreck at the cost of `-3` hull.

### Delayed world consequences (Decisions 30)
Several answers change the live world or come back turns later:
- **Thin Soup's grain (`docked THIN SOUP` with ≥ 4 grain):** Giving them 4 grain earns crew trust and a later freighter hail offering either **10 turns of patrol immunity** or **+6 fuel**. Turning them away triggers an immediate **grain shortage at Thin Soup** (which a ruthless captain can sell into!) — but Thin Soup later reports you to the Ledger (`patrol +8` or a $100 apology).
- **Sable's loan & tip:** Lending Sable **$100** boosts Sable's credit (helping it in the race), but Sable's mate later repays your $100 *plus* creates a **parts shortage at Fort Patience** that you hear of first.
- **Reporting Sable at the Counting House:** Turning Sable in knocks **$200** off Sable's cash and pays you **$50**, but Sable later sets the patrol cutter on you (`patrol +10` or `$150` bribe).
- **The Harbourmaster's dispatch (`Halfway` → `Fort Patience` or `Nobody's`):** Deliver it to Fort Patience for **$200** or a **15-turn patrol pass (+$60)** — or sell it at Nobody's for **$300** (just don't expect the Counting House to forget; the Ledger adds **$300** to your loan when you dock there).
- **Pell's Ledger error:** Keeping quiet shaves **$50** off your loan immediately, but a cutter auditor may catch up later (`+$100` to your loan or `-3` Pell trust).

### All twelve endings
- **PAID (4 variants):** With peace at Fort Patience; after Sable paid first; with Bit aboard; or standard crew victory.
- **SEIZED (3 variants):** With Bit left behind; with Sable buying *Collateral* at auction; or standard drink at Halfway.
- **STRANDED / BROKE UP / ALONE:** Zero fuel with no way to refuel; zero hull; or all four crew members gone.
- **NOBODY'S / CLERK (2 story bail-outs):** Late in the game (turn 28+ at Nobody's or turn 32+ at Counting House) while still owing $400+, you can walk away from the race — settle permanently on Nobody's, or sign on for a desk job at the Ledger.

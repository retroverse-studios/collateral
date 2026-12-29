# Collateral: the manual

You captain *Collateral*, a small freighter you still owe the bank for, on the Selvage, the edge of settled space. The Ledger lent you the money and holds the ship as security. Pay it all back at the Counting House by the end of turn 40, or the Ledger takes the ship.

Out here, news travels at the speed of ships. Everything you know about a sector is as old as it is far away.

For trade tables, overlay tactics, three simulated voyages and spoiler-marked story notes, see [`strategy-guide.md`](strategy-guide.md).

---

## The Selvage

A selvage is the woven edge of a cloth, the strip that keeps it from fraying. This outermost quadrant — sixty-four sectors, from A1 to H8 — is where the core's charts run out. Most people here were sent, or ran, or were born to someone who did.

**The Ledger** is the core's bank and the only government this far out. It holds the note on your ship, runs one branch office at the Counting House, and keeps a patrol cutter walking the lane to Halfway. Its orders arrive thirty turns stale from the core, so its clerks and officers improvise.

**The Lamp Guild** keeps the four relay beacons scattered across the Selvage. News normally moves no faster than a hull can carry it, except through a chain of lit lamps, which passes word across the map in a single turn. Half the lamps have gone dark from the edge inward.

**The Choir** is a three-sector nebula in the western quadrant that sings on every radio channel. Engines burn double fuel crossing it and instruments misread inside it. Ships that linger come out with the tune stuck in the crew.

**The Wake** is a drifting field of dead hulls and salvage that shifts a sector every few turns. It is never quite where the last report put it.

---

## The ship and the crew

The freighter is named *Collateral*, because it is. Four misfits keep it flying; each looks after one gauge and has their own reasons for staying at the edge of the map.

| Crew | Role | Gauge | Background |
| --- | --- | --- | --- |
| **Wren** | Pilot | Fuel | Ran from the Ledger's courier service with a sealed packet she never delivered. It is twelve years late. |
| **Moss** | Engineer | Hull | A colony of lichen living in the engine room. Speaks in pictures, gets along well with the Choir, and is slowly growing over the ship. |
| **Tonne** | Loader | Hold | A retired mining rig with a Ledger scrap order against it. Counts the cargo and the crew; is always one out. |
| **Pell** | Purser | Credit | A former Ledger auditor, struck off for finding an error in the books that the Ledger preferred to leave unfound. |

**Captain Ferro Sable** flies a rival ship on the same map, owes the Ledger the same loan, and is considerably better dressed. Sable plays by your rules — trading on stale news, taking jobs, and racing you to pay off the Counting House first.

---

## The nine ports

| Sector | Port | What it is |
| --- | --- | --- |
| **B2** | **Counting House** | The Ledger's branch office. Pay down the loan and record a Ship's Log code here. |
| **D5** | **Halfway** | The market hub where every game starts. Everyone owes Halfway and Halfway owes the Ledger. |
| **E1** | **Lantern Row** | Home of the Lamp Guild and the permanently lit hub beacon. Buys ore and parts. |
| **A7** | **Fort Patience** | An old garrison still fighting a war the core ended years ago. Nobody has brought them stamped proof. |
| **F6** | **Plenty** | A farm moon with barns full of cheap grain and not enough ships to move it. |
| **G6** | **Thin Soup** | A mining world one sector from Plenty. Mines cheap ore and is perpetually short of grain. |
| **C8** | **Dry Well** | An ice mine that ran dry. The town refuses to leave; pays well for grain and parts. |
| **H8** | **Tonne's Yard** | The breaker's yard in the far corner. Sells cheap parts and installs bigger holds and fuel tanks. |
| **G4** | **Nobody's** | A port missing from the Ledger's books. No tax, no loans, no questions, and top prices for grain. |

---

## Starting

The title has three entries. Push up and down to choose one, and press fire.

- **SET SAIL** starts a new game. Push left or right on it for the other ways to start:
  - **SAIL AGAIN** deals the last game's seed again, so you can try the same game another way. It shows once you have played a game.
  - **FROM THE SHIP'S LOG** puts back a game saved as a code at the Counting House (see "The ship's log").
- **LEVEL** sets what you owe: EASY 1,000, NORMAL 1,250, HARD 1,500.
- **PICTURE** chooses scanlines (steady) or flicker (sharper on a television with phosphor). You can also flip the console's left difficulty switch (`F5`/`F6` in Stella, or the **Picture** button in the browser player) at any time to switch live.

---

## The chart

The chart is the whole map: 64 sectors, eight by eight, columns A to H and rows 1 to 8. Your ship is where it is. Everything else is shown as it was last reported.

| Symbol | What |
| --- | --- |
| Ship | *Collateral* |
| Ring | A port |
| Star | A lit lamp |
| Small cross | A dark lamp |
| Cross | The Ledger's patrol, where last reported |
| Diamond | Sable's ship, where last reported |
| Scatter | The Wake, a drifting field of wrecks, where last reported |

The amber sectors are the Choir, a nebula that sings on every channel.

**The stick** moves the cursor, the box round one sector. **Fire** acts on the cursor's sector:

- **next to the ship:** fly there. That is a turn and costs a fuel, or two into the Choir, where the hull may take damage.
- **more than one sector away:** plot a course there. The ship flies one turn at a time along a shortest path that skirts the Choir when a clear step exists. It stops automatically when you arrive, if an event card opens, if the patrol fines you (`PATROL FINED $50`), if fuel runs low mid-course (`STOPPED: LOW FUEL` at 2 or less before a non-final hop), or as soon as you press fire or push the stick.
- **on the ship, at a port:** dock. That is a turn too. Once docked, fire on the ship again goes back into the port without using a turn.
- **on the ship, anywhere else:** wait a turn.

**SELECT** steps the chart's colours through four overlays. **RESET** goes back to the title. **Left difficulty switch** toggles scanlines and flicker live (the chart always flickers its symbols, and the choice takes effect on the title, port and card screens).

### The two lines under the map

Line 1 names the sector under the cursor and, at the right, what the overlay showing knows of it. `T` is turns.

| Overlay | What the colours show | What line 1 adds |
| --- | --- | --- |
| DANGER | Red where the patrol was last seen, amber as far as it could have got since | `PATROL 3T`, `SABLE 2T`, `WAKE 5T`: reported here, that long ago |
| NEWS AGE | Bright for fresh news, dim for old | `NOW`, or `6T OLD` |
| MARKET | The ports that buy the good you carry most of, brightest where it pays best | `$54 3T`: the price as you heard it, and how old. `ORE +40`: a shortage, and the extra it should still pay when you could get there |
| LAMPS | Lit and dark lamps, and the sectors whose news they bring faster | `LIT`, `DARK`, or `3T NOT 7T`: how old the news is, and how old it would be without the lamps |

Line 2 is your gauges and the turn: fuel, hull, cargo, credit. `F12 H16 C4 $300 TURN 9`.

---

## News and the lamps

A port next door is one turn old; one eight sectors off is eight turns old. Fly toward a port and its news gets fresher two turns at a time. Prices, job boards, the patrol and Sable may all have moved on since the news you have.

Lit lamps pass news along in a single turn, so a sector near a lit lamp is fresh even when it is far away. A dark lamp can be lit again with a unit of parts, if you fly onto it carrying some.

---

## The port

Docking takes the turn. While docked, everything is free: buy, sell, refuel, repair, take jobs and pay as much as you like, then choose LEAVE.

The top two lines are the port and what you owe, then your gauges and the turn. Under them, one line for each thing the port offers. Push up and down to choose, left and right to change the amount, and fire to do it. Each amount starts at the useful one: sell all you carry, buy as much as fits and you can pay for, fill the tank.

| Line | What |
| --- | --- |
| A good, `GRAIN AT 42` | Buy or sell it. Every 4 units you trade moves the price a step |
| `REFUEL` | 4 credits a unit |
| `REPAIR` | 10 credits a point of hull |
| `PAY` | At the Counting House: pay down the loan |
| `BIGGER HOLD`, `BIGGER TANK` | At Tonne's Yard, 150 each, once: a hold of 24, a tank of 30 |
| A job, `4 TO PLENTY $180` | Carry cargo to another port in time. Jobs for this port are delivered automatically as you dock |
| `SHIP'S LOG` | At the Counting House: a code to come back to this game later |
| `LEAVE` | Back to the chart, no turn used |

Prices drift every turn. Now and then a port runs short of a good and pays a large extra for it, which falls each turn and as goods are sold into it. The first ship there gets the best of it.

---

## The loan

What you owe gains 2% every 5 turns (rounded down). Pay it all at the Counting House by the end of turn 40. If you dock there on turn 40 with the money, you may still pay before you leave.

---

## The patrol

The Ledger's cutter walks its beat between the Counting House and Halfway. When it learns where you are (within 2 sectors), it chases you for three turns. If it ends a turn in your sector, it fines you 50 credits, then leaves you alone for three turns. It leaves a new ship alone for its first three turns.

---

## Sable

Captain Ferro Sable flies the same map by the same rules, owes the Ledger as much as you do, and starts with more working cash. Sable trades and takes jobs, so a shortage or a job you heard of may be gone when you arrive. You see Sable's ship where it was last reported. If word reaches you that Sable has paid in full, you will hear of it. Your game goes on.

---

## The crew and the cards

Now and then, after a turn, an event card comes up: a hail, a knock in the hold, an offer at a port. It shows your gauges at the top, a picture, what has happened and two answers.

Push left or right to choose an answer; the gauges it would change brighten. Press fire to give it. The pips beside each gauge are that crew member's trust (0 to 3). A crew member whose trust runs out asks to leave the next time you dock; you can pay them to stay.

Some cards start stories that run over several ports. What you answer is remembered. A port you turn away, a rival you report, a favour you do: it comes back, some turns later, as a card, the cutter on your tail, a shortage, or a debt. A few answers reach the world at once: the patrol hunts you, or leaves you be, or a port runs short of something.

---

## Endings

The game ends when you pay off the loan, when the Ledger takes the ship, when you are stranded with no fuel and no way to get any, when the hull gives way, or when the last of the crew has gone. A few stories end it their own way. The ending's first line says how close a loss came, and its last line is the game's seed and level, so you can compare games or sail the same one again.

---

## The ship's log

There is no battery save. At the Counting House, with no jobs aboard, choose `SHIP'S LOG` and press fire for a code of 19 letters and digits. Write it down.

To come back, choose `FROM THE SHIP'S LOG` on the title and press fire. Push left and right to move along the code, up and down to change a letter, and fire to sail. You are back at the Counting House with your ship, cargo, money, debt, crew and stories as they were. Prices, jobs, the patrol and Sable start afresh, and the world forgets its grudges and favours. A code with a letter wrong is refused.

---

## Sound

Short cues, one at a time: a rush of engine as you fly, a chime as you dock, three rising notes when a card comes up, a blip when credits change hands, and a few notes when the game ends, rising if you paid and falling if you did not.

---

## How this was made

Michael Borck had the idea and sets the direction. The game, its tests and this manual were written with generative AI under his direction. See [`AI-USE.md`](../AI-USE.md) for the full account.

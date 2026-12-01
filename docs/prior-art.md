# What came before

Written 2026-12-01, when Michael asked what earlier trading games can teach this one, and what game design knows now that it did not then. Facts marked "not checked" are from memory and should be checked before anything public relies on them.

## The family tree

Collateral is a space trading game with a debt and a deadline. That is one of the oldest shapes in computer games.

| Game | Year | What it added |
| --- | --- | --- |
| *Star Trader*, Dave Kaufman | 1974 | The first space trading game: a BASIC listing in the People's Computer Company newsletter. Six goods, star systems, text only |
| *Taipan!*, Art Canfil | 1979 | Trading between Asian ports, from Clavell's novel. A moneylender, pirates, a bank and a warehouse (not checked). Wozniak called it his favourite game |
| *Utopia*, Don Daglow, Intellivision | 1981 | An economic strategy game on a console with a controller, not a keyboard |
| *Starmaster*, Activision, 2600 | 1982 | A galactic chart of sectors on the 2600, though the game itself is real-time combat |
| *M.U.L.E.*, Ozark Softscape | 1983 | A market that answers supply and demand, and the player in last place gets the advantage (not checked) |
| *Drug Wars*, John E. Dell | 1984 | *Taipan!* cut to the bone: buy low, sell high, a loan shark charging interest, a fixed number of days (the number not checked) |
| *Elite*, Braben and Bell | 1984 | Trading pays for a better ship. Money becomes power you can see |
| *Trade Wars*, Chris Sherrick | 1984 | *Star Trader* crossed with *Risk* and *Hunt the Wumpus*, played by many people on a BBS |
| *Sid Meier's Pirates!* | 1987 | Many small activities in one open map, and a career that ends by age |
| *Merchant of Venus*, Avalon Hill | 1988 | A board game where finding the trade routes is part of the game |
| *FTL*, Subset Games | 2012 | A short run across a map of beacons, with a fleet closing in behind you a jump at a time. Events with two or three answers |
| *Firefly: The Game*, Gale Force Nine | 2013 | The board game closest to this one: a ship, a crew, jobs, an Alliance cruiser and a Reaver cutter that players move about the map |
| *Sunless Sea*, Failbetter | 2015 | Storylets: short scenes that appear when the ship's qualities allow them |
| *Reigns* | 2016 | A card, two answers, four gauges. SwipeVerse's model, and so this game's card screen |
| *Into the Breach*, Subset Games | 2018 | Shows the enemy's next move before you commit. Losing feels fair |

On the 2600 itself, two searches found no turn-based trading game, homebrew or original. An AtariAge thread proposed a 2D *Elite* for the 2600; nothing in the results shows it was built. Open question I still stands: search AtariAge properly.

The stale-news rule has few ancestors. Games about light-speed delay exist (*Slower Than Light* is the clearest), but none found make old news the centre of a trading game. That is still this game's own idea.

## What worked, and why

**A debt with a deadline.** *Taipan!*, *Drug Wars* and *FTL* all have a clock that does not care what you are doing. It gives every turn a cost, so a detour is a real choice. Collateral has this in the loan and the turn limit. Keep it.

**A small, cheap core loop.** *Drug Wars* is famous for how little it is: a few places, a few goods, a few events. The loop of see a price, move, sell is fun on its own. Everything else decorates it. This is why ports come before news (decisions 16): the loop has to be fun first.

**Events that interrupt the plan.** Pirates in *Taipan!*, the police in *Drug Wars*, the cruiser and the Reavers in *Firefly*. A trade run is a plan, and the event is the plan meeting the world. Collateral's patrol and event cards do this.

**Money turned into something you can see.** In *Elite* trading buys a better ship. In *Taipan!* and *Drug Wars* you are offered more room to carry (not checked in detail). The middle of a trading game goes flat when money only piles up. Collateral today has nothing to spend on except fuel, repairs and the loan. See proposal 1.

**A shared market with a rival in it.** *M.U.L.E.* is remembered for its multiplayer market. *Firefly*'s common complaint is that players barely touch each other. Sable racing the player for the same jobs is where the interaction is.

**What did not last.** *Star Trader* and *Taipan!* were text with typed numbers ("How much will you buy?"). On a joystick that becomes a counter you push up and down, so the port screen should default to the useful amount: as much as fits, as much as you can afford, sell all. *Stellar Track* shows what happens when a mainframe game is squeezed onto a 2600 with no rethinking: cramped text no one remembers fondly.

## What design knows now that it did not then

**Two kinds of luck.** Sid Meier described a game as "a series of interesting decisions". Later writers, among them Elias, Garfield and Gutschera in *Characteristics of Games* (2012), split randomness in two. Input randomness is shown before you decide, like a hand of cards, and gives you a problem to solve. Output randomness comes after, like a dice roll to hit, and can feel like being robbed. Old trading games used a lot of the second kind (a pirate attack out of nowhere). Collateral's stale news is a third kind and a good one: the world is not hidden at random, it is hidden by a rule you understand. You can reason about how wrong your information probably is. Lean on that, and keep surprise coins to a few.

**Show the threat before it lands.** *Into the Breach* shows every enemy's next move, and players accept a loss as their own fault. Its makers said they would give up a cool idea for clarity every time. Collateral can be honest in the same way: the danger overlay shows where the patrol could be by now, not where it is. The rule is fair as long as the picture is accurate about its own doubt. Sable's moves should be readable too: a rival you can predict is one you can outplay.

**Feedback loops.** Adams and Dormans (*Game Mechanics: Advanced Game Design*, 2012) give designers a way to draw an economy as loops. More money buys more cargo, which makes more money: that loop runs away. Interest pulls the other way. A hold capped at 16 units cuts the runaway loop, which keeps the game even but can make the middle flat. An upgrade (proposal 1) puts the loop back, slowly, and makes "invest or pay down" the central choice.

**Storylets.** Failbetter's quality-based narrative, and Emily Short's writing on it since 2016, name what the spec already plans: short cards that appear when the state allows them. Two lessons from that work. Agree on a short list of qualities first (the gauges, a few flags) and write every card against it; then a new card can be added without breaking others. And choosing the card for the player, as Collateral does with its seeded coin, is what Short calls salience-based. It needs enough cards that the pick feels apt, not random.

**Testing by machine.** The kit's way, a model in Python played thousands of times, is now normal practice. One lesson from it: a simple captain shows what a simple player does, not what the game allows. The careful captain misses the loan in 14% of games by a few hundred credits, and that may be the captain's fault, not the game's. A captain that searches ahead would show the real ceiling and find any trade loop that breaks the game (proposal 5).

**Losses loom larger than gains.** Kahneman and Tversky's prospect theory (1979) found that people feel a loss about twice as much as an equal gain. A debt is a loss already on the books, which is why the loan works as pressure. It also means a near miss should be shown: "seized, 126 short" invites another game in a way "seized" does not.

**Short runs and seeds.** Roguelikes taught that losing the whole game is fine when a game is short and the next one differs. Collateral has no save and a 20 to 30 minute game, which fits. Players also like to replay or compare a seed.

## Proposals

None of these is decided. Each would go into the model first.

1. **One or two upgrades for the ship**, bought at Tonne's Yard: a bigger hold, a bigger tank. Credit spent on them is credit not paid to the bank. Cost: a model change and a port item.
2. **Price spikes as news.** Now and then a port pays far over the odds for a few turns. You hear of it as late as the delay says, so it may be over when you arrive. This makes the stale-news rule bite in the trading loop itself, without waiting for event cards.
3. **Quantities that default to the useful amount** on the port screen, with up and down to change them.
4. **Show how close a loss was** on the ending screen.
5. **A captain that searches ahead** in the model, to test the numbers rather than a heuristic.
6. **The seed on the title or the ending**, so a game can be played again or compared.
7. **Sable announces its jobs** in the news, at the delay, so its moves can be read.

## Sources

- [Star Trader, Wikipedia](https://en.wikipedia.org/wiki/Star_Trader)
- [Trade Wars 2002, IF50](https://if50.substack.com/p/1991-trade-wars-2002)
- [Taipan!, Wikipedia](https://www.wikipedia.com/wiki/Taipan!)
- [Taipan, MobyGames](https://mobygames.com/game/80687/taipan)
- [Drug Wars, Wikipedia](https://en.wikipedia.org/wiki/Drug_Wars_(video_game))
- [Firefly: The Game, Wikipedia](https://en.wikipedia.org/wiki/Firefly:_The_Game)
- [Firefly: The Game review, GeekDad](https://geekdad.com/2014/12/firefly-the-game/)
- [Beyond branching: quality-based and salience-based narrative, Emily Short](https://emshort.blog/2016/04/12/beyond-branching-quality-based-and-salience-based-narrative-structures/)
- [StoryNexus developer diary 2, Failbetter](https://www.failbettergames.com/news/storynexus-developer-diary-2-fewer-spreadsheets-less-swearing)
- [Into the Breach dev on UI design, Game Developer](https://gamedeveloper.com/design/-i-into-the-breach-i-dev-on-ui-design-sacrifice-cool-ideas-for-the-sake-of-clarity-every-time-)
- [Road to the IGF: Into the Breach, Game Developer](https://gamedeveloper.com/game-platforms/road-to-the-igf-subset-games-i-into-the-breach-i-)
- [Elite on Atari VCS 2600, AtariAge forums](https://forums.atariage.com/topic/338427-elite-on-atari-vcs-2600/)
- [Time-delay and signal mechanics, Slower Than Light](http://www.slowerthanlightgame.com/time-delay-and-signal-mechanics/)

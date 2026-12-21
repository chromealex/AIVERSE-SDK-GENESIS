# Culture of the planet's people: tools, building, trade, war

`src/Culture.h` gives the villages of a people (`src/Settlement.h`, [realm.md](realm.md)) a material
culture and a history between them, in game time: techniques that the planet allows, workshops,
kilns, forges, markets, watchtowers, stone walls, stone circles and roads, traders and carts that
carry each village's goods to its partners, and quarrels over shared land that turn to raids, wars,
peace, conquest and tribute. C++ header only (no plugin method), renderer-free, deterministic
integer arithmetic: the same in both numeric modes and on every OS.

## Using it

`realm::Realm` runs it when `Config::culture` is on (the default) and the people are present:

```cpp
realm::Config cfg;
cfg.startVillages=3;        // three clans of one people at the start (default 1)
cfg.historyYears=3;         // the clans lived 3 years before the game: tools, workshops, roads, old wars
realm::Realm game(world,climate,mind,env,cfg,seed);
...
for (auto& e:game.takeEvents())
    if (e.kind==realm::EventKind::culture) puts(culture::Culture::describe(e.culture).c_str());
const auto& lore=game.culture();
lore.knows(village,culture::Tech::metal);          // what a village knows
lore.folk()[village].sites;                        // its workshops, markets, walls, roads
lore.tie(a,b)->relation;                           // -1000..1000, war, trades, raids
lore.travellers(game.people(),game.peopleMs(),64,out);   // traders, carts, warbands on the road now
```

`Realm::peopleMs()` is the people's clock (game time plus `historyYears`): pass it to
`Settlements::folk` and `Culture::travellers`. Standalone use (as in `tests/Culture.cpp`): build a
`settlement::Settlements` and a `culture::Culture` from the same mind, environment and
`settlement::Config`, set `Context::imports` to `culture.imports(v)`, and call
`culture.advance(settlements,context,ms)` after each `settlements.advance(ms,context)`.

## Techniques

| Technique | Needs on the planet | Knowledge | Era | Gives |
| --- | --- | --- | --- | --- |
| knapping | stone, bone, shell or coral | 0 | forager | +2 % food |
| hafting | knapping and a shaft (wood, bone, kelp) | 800 | forager | +6 % food, weapons +15 %, workshop |
| weaving | fibre or kelp | 2000 | forager | +4 % food (storage: doubles in drought) |
| ranged (bow, sling) | land, not a beak, hafting, wood or fibre | 3500 | forager | +6 % food, weapons +30 % |
| pottery | a fire (land, at least 16 % oxygen in the air, not a beak) and clay | 5500 | fire keeper | +6 % food (storage), kiln |
| masonry | productive land, stone, coral or ice | 8000 | villager | stone huts, walls, stone circle |
| metal | a fire in air with at least 18 % oxygen (`src/Fire.h`), stone (ore), pottery | 12000 | farmer | +8 % food, weapons +40 %, forge |
| wheel | land, gravity up to 2.5 g, wood, hafting | 15000 | farmer | +4 % food, carts, reach x1.5 |

Knowledge is the village's own (`Settlement.h`: it grows with the square root of the people); a
workshop adds a tenth, trade adds more. Food from techniques enters the village's harvest as
`Context::imports` (permille of its need). What the tests print for other worlds:

| World | Techniques the people can reach |
| --- | --- |
| Earth and the presets | all eight |
| Earth's people, 13 % oxygen | no pottery, no metal (no fire hot enough) |
| Earth's people, 3 g | no wheel |
| Earth's people, -20 C | no pottery or metal (no clay); walls of stone |

Fire follows the oxygen share of the air, not its partial pressure (`src/Fire.h`; Harper et al. 2016): a thick air with 15 % oxygen does not burn even with more O2 per square metre than Earth's. A sea people never fires pots or smelts metal; a beaked one never draws a bow.

## Building

At most one building a step per village, on a ring just outside its huts:

- **workshop** once it hafts (an open shed with a work stone), **kiln** with pottery (a clay dome,
  fire and smoke), **forge** with metal (a stone smithy, chimney and fire);
- **market** once two partners have traded with it four times (stalls under awnings in the
  village's colour);
- **watchtower** during a war (posts, platform, roof, banner); **stone wall** with masonry when at
  war or threatened (a ring with a gate);
- **stone circle** (a shrine) with masonry after half a year of food to spare;
- **road** to a partner after six trades (packed earth, stone with masonry), along the pair's land
  route;
- huts are rebuilt in stone with a thatched roof once the village knows masonry.

## Trade

Villages within `reachTerritories` (4) territory radii meet (x1.5 if both know the wheel). Each
makes one good, picked per village from what its land and crafts allow, so neighbours differ:
food, hides (grazer-rich land), fish (water near), tools (hafting), pots (pottery), metal. Every
`tradeEvery` (10) steps of a pair, the better-fed side sends traders (or a cart):

- food, hides and fish become a flow of food into the partner (about a sixth of its need while the
  trades go on), the sender spends a third of it; a hungry partner always gets food first;
- tools, pots and metal raise the partner's traded tools (more food, a little more weapons; they
  wear out in about four years); pots also bring some food;
- the less learned village catches up a sixteenth of the gap in knowledge; both learn a little;
- relation +40.

In the trade test a village on poor land ends six years with 48 people next to a fed partner
against 31 alone, and its knowledge rises from 15.6k to 22.8k.

## Conflict

Every step a pair's relation drifts: overlapping territories (closer than two radii) cost up to
30, a hungry village beside a fed one that does not share costs 8, the people's aggression a
little, warm ties cool slowly, grudges fade slowly, tribute breeds resentment. Crossing -250 is a
quarrel (`tension`), -500 is **war** (both at least fire keepers, not during a truce).

Every `raidEvery` (6) steps of a war, the stronger side (fighters = a quarter of the people,
times weapons, against the other's walls: palisade +30 %, stone wall +60 %, watchtower +15 %)
sends a warband. It wins with its share of the strength: the defender loses 8 % of its people, the
attacker 3 %, the attacker loots a tenth of the defender's food and burns up to two huts (rebuilt
by `Settlement.h` once the fire is out); a beaten raid costs the attacker 8 %. The war ends:

- in **conquest** when the defender has fallen below a third of the attacker: it pays 8 % of its
  food as tribute until it is four fifths as many as its overlord (or the ties have warmed), then
  throws it off (`freed`);
- in **peace** when a side has lost a quarter of its people or after a year and a half: a truce
  for a year (`truceYearsPermille`); the side that lost more leaves the contested land and moves
  2.5 territory radii away (`retreated`, its huts and fields rebuilt there, its roads left behind).

A gift from the player to a village at war cools its enemies towards the player (trust -120).

## Routes

Every pair keeps a land route (`Tie::path`): straight when the line stays dry, else the shortest way
around the water on a coarse grid (A*, 8 neighbours, integer costs, cells of a fortieth of the
distance and at least 15 m), straightened where the ground allows. It is kept until a village
moves. Traders, carts, warbands and roads follow it; with no way on land the trade still happens but
nobody is seen on the road. In the trade test a lake lies between the villages: the route has four
points and every leg stays dry.

## Travellers

`Culture::travellers` places the trips now: traders with a staff and a pack of goods on the way
out, carts once both villages know the wheel, warbands two abreast with spears and shields in their
village's colour, home with loot. A pure function of the trips and the time, for a renderer.

## In genesis_wild

`examples/scene/RealmSetup.h` starts three clans with `GENESIS_WILD_HISTORY` (3) years behind
them; the nearest clan shares part of the first one's land, so most worlds open with an old war,
a watchtower and a moved village. `RealmDraw.h` draws every building and traveller (with the
humanoid figure close by). `GENESIS_WILD_SCRIPT=culture` tours the villages and follows the
travellers; T prints the culture with the villages, and each culture event is printed as it
happens.

## Tests

CTest `culture_0`, `culture_1`, `culture_parity` (`tests/Culture.cpp`): the Earth ladder (all
eight techniques in order, workshop, kiln and forge, stone huts), what each world allows, a fed
village feeding a hungry one across a lake (a road around it, travellers, knowledge spread), two crowded villages that
quarrel, raid, make peace and part, and a full realm with three villages over six game years with
a snapshot taken at year three that replays to the same digest. The digests match across modes.

## Model limitations

One people per planet (no second species to meet or trade with), diplomacy only between pairs, no
individual warriors or traders in the simulation (trips only), one good per village, numbers are a
game density. The land is taken as in balance during `historyYears` (the people's culls and fires
start with the game).

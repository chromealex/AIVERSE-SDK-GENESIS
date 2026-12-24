# Quests in the living world: field journal, village tasks, goals

`src/Quest.h` gives the player of the living world (`src/Realm.h`) things to do that come from
the world itself: a field journal of the planet's species that fills as the player watches them,
tasks that the villages of the planet's people post from their own needs, and milestones of a
playthrough. C++ header only (no plugin method), renderer-free, deterministic.

Quests read the realm's public state after each step (hot animals, companions, harvest, the
realm's ledger, villages, weather, the chronicle). They need no hook inside the world, so they
stay the same in both numeric modes and on every OS, and `digest()` covers them.

## Using it

`kit::Game` ([`src/KitGame.h`](../src/KitGame.h)) sets this up for a game in one call; by hand:

```cpp
#include "Quest.h"
using namespace aiverse::genesis;

realm::Realm game(world,climate,mind,env,realm::Config{},seed);     // as in docs/realm.md
quest::Quests quests(game,quest::Config{},seed);

quest::Play{game,quests}.step();               // instead of game.step(): the realm, then the quests
for (auto& e:quests.takeEvents()) ...           // facts learnt, species studied, tasks posted/heard/done/rewarded/expired, goals
quests.journal();                               // one Entry per species of the world
quests.page(game,species);                      // a journal page as text, with the numbers behind each fact
quests.tasks();                                 // every task ever posted, with its state
quests.board(game);                             // the open tasks as text
quests.reached(quest::Goal::friend_);           // milestones
```

In a session use `sync::QuestSim{realm,quests}` instead of `sync::RealmSim`: inputs are the same,
the digest and snapshots cover the quests too. `quest::Play::snapshot/restore` wraps the realm's
snapshot and the quests' state.

## Field journal

Every present species of the world has a page with nine facts. A fact is learnt from what the
player sees, and reveals the numbers the simulation runs on:

| Fact | Learnt when | Reveals |
| --- | --- | --- |
| sighted | an animal within `sightM` (40 m) of an active player | first time seen, how often |
| measured | close (`closeM`, 12 m) for `closeMs` (3 s) in all | length, height, mass |
| herd | `herdSeen` (3) in sight at once | group size, density per km² |
| flight | one seen alert or fleeing | alert and flight distance from a walker |
| diet | a grazer seen calm, a predator stalking or attacking, or any species watched for `watchScans` (10 s) | what it eats |
| young | a young animal in sight | litter, gestation, care |
| social | a display, a mother defending, a charge | mating system, leader, display |
| tamed | a companion of the species | trust needed, trust per feeding |
| specimen | one hunted (the world's harvest) | how many were taken |

A species with `studyFacts` (5) facts is studied (event `studied`). Field names are seeded
syllables (`quest::fieldName`), stable for a world seed.

## Village tasks

A living village without an open task posts one from its state as soon as it is founded, then at
most every `1/postParts` of a game year (24 a year) after its last task, in this order:

| Task | When | Done when |
| --- | --- | --- |
| amends | the village is hostile (trust ≤ -400) | its trust is back at 0 or more (gifts) |
| cull | predators are dense at the village (cell level ≥ 1.2) and are not its totem | `cullNeed` predators killed in its territory (realm ledger) |
| hunt | it is hungry (food < 80 %) and the grazer is not its totem | `huntNeed` grazers killed in its territory |
| plant | it is hungry and the grazer is its totem, or its land burnt | `plantNeed` plantings in its territory |
| study | content; a species is not yet studied | that species has `studyFacts` facts |
| tame | content; its totem animal can be tamed | a companion of the totem species within `companionM` of the village |
| scout | content | a player within `scoutM` of a point 1.5 territories out, on dry land |

The content village picks study, tame or scout by a seeded draw. A task is `posted`, `heard`
when a player comes within `talkM` (35 m) of the village, `done` when the world shows it, and
`rewarded` when a player returns: the village receives `rewardGifts` gifts (realm action gift, +150
trust each, Settlement.h) and the party gains renown. A posted or heard task expires at its deadline
(half a game year); a task of an abandoned village expires with it. Kills and plantings count only
after the task was posted (the ledger count then is kept as its base).

## Goals

First species, every species studied, a first companion, a first ride, a friendly village
(trust ≥ 400), three tasks rewarded, a storm lived through (an active player during a storm),
the village festival seen (within 150 m of a village in its festival month), the player's own
hand in the chronicle (a consequence caused by the player's hunting, fire or planting), a lost
forest planted back.

## In genesis_wild

The window steps `quest::Play` when the realm runs, prints quest events to the console, and
`Y` prints the journal pages, the task board and the goals.

## Model limitations

- The journal and tasks belong to the party: in a session every active player observes and every
  player's deeds count; rewards are given in player 0's name.
- One open task per village; no chains, no rewards other than trust and renown.
- Kill and plant tasks count the realm ledger of the village's territory, so a kill there by any
  means the game books (`Realm::killed`) counts.
- Texts are English templates; a game translates from `TaskKind`, `Fact` and `Goal`.
- The culture layer of the villages (tools, trade, war) does not post tasks yet.

## Test

CTest `quest_0`, `quest_1`, `quest_parity` (tests/Quest.cpp, Earth): a player watches, measures,
tames and hunts a grazer until it is studied; a task left alone expires; a village made hostile
asks for amends; seven tasks of five kinds are heard, done and rewarded (trust from hostile to
1000, three tasks goal); a stripped land makes the next task about food; a snapshot of the realm
with its quests restores to the same digest 30 s later. The journal and task digests are compared
across numeric modes.

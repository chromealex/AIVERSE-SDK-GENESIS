# Saved games

`src/Save.h` keeps a game in a file that later builds of the SDK can read. It covers the living world
(`living::World`), the realm with its weather, fires, villages and culture (`realm::Realm`), the quests
(`quest::Play`) and any struct of your own.

`World::snapshot()` is something else: bare bytes in field order for a late joiner or a rollback, valid only in
the build that wrote them. Do not write it to disk.

## Saving

```cpp
#include "Save.h"

struct Setup {                       // what your world is built from
    living::Config world;
    std::int64_t densityPermille=1000;
    template<class A> void io(A& a) { a("world",world); a("densityPermille",densityPermille); }
};

save::Info info;
info.numeric=AIVERSE_NUMERIC_FLOAT;
info.world=request;                  // what you sent to `world`
info.reply=reply;                    // and what it answered: the planet's animals as they are
info.seed=seed;
info.game["place"]="North shore";    // notes for the list of slots
save::Writer w(info);
w.add("setup",setup);
w.add("play",quest::Play{realm,quests});   // or the Realm, or the World alone
w.add("hero",hero);                        // your own state
std::string why;
if (!save::store("slot1.gsave",w.finish(),&why)) show(why);
```

`store()` writes a second file and renames it over the old one, so a crash in the middle leaves the last save whole.

## Loading

```cpp
const auto bytes=save::fetch("slot1.gsave");
auto f=bytes ? save::File::read(*bytes,&why) : std::nullopt;   // nullopt: not a save, damaged, or from a later format
if (!f) { show(why); return; }
Setup setup;
f->get("setup",setup);
kit::Planet planet;
kit::read(f->info().reply,planet,&why);
living::World world(setup.world,kit::species(planet,setup.densityPermille),ground,f->info().seed);
realm::Realm realm(world, ...);                // built the way it was built for the new game
quest::Quests quests(realm, ...);
if (!f->load("play",quest::Play{realm,quests},&why)) show(why);
```

The state goes into a world that is built the same way as the saved one. Three things decide that:

- **The planet's animals.** Read them from `info().reply`. Asking `world` again may give other animals after an update.
- **The settings.** `living::Config` has `io()`, so it can be a field of your setup and does not change with new defaults.
- **The ground.** It is a function of your game and is not in the file. Save what it is made from.

`load()` refuses a world with another seed, other species, or regions and ecology cells of another size. It
also puts the simulation back as it was when anything goes wrong. A save of the same build must restore to the same
digest, otherwise the world was built another way and the load is refused; for a save of another build that cannot be asked.

A save from a deterministic build (`AIVERSE_NUMERIC_FLOAT=0`) loads in a float build and the other way round.

## What an update changes

The state is kept: the calendar, herds near the player, companions with their genes, what was hunted, villages, trade and
wars, burnt ground, weather, journal, tasks. After an update these may differ:

- Country that is not loaded is generated again when the player comes back. If the new SDK places herds differently, they
  stand elsewhere there. Losses, trust and fear of a herd carry over only while its place in the region and its size are the same.
- Behaviour follows the new code from the moment of loading.
- Settings of the realm and the quests (`realm::Config`, `quest::Config`) come from the code that builds them, not from the save.

## Changing saved state

Fields are found by name, in any order. A type lists them once, and the same list serves snapshots and saves:

| Change | What to do |
|---|---|
| New field | Add `a("name",field)`. An old save leaves the default there, so the default must suit an old world. |
| Renamed field | Keep the old name behind the new one: `a("kilos|weight",kilos)`. |
| Field no longer needed | Drop the line. Old saves carry it and it is passed over. |
| Another number type | Nothing. A value that does not fit is an error that names the field. |
| New value of an enum | Add it at the end. Values are stored as numbers. |
| Another meaning | Take a new name. |

A field must be written for every element of a list or for none; `finish()` throws otherwise. A new list with one entry
per herd member needs filling in for old saves: do it in `World::settle()`, which runs after every load.

`tests/Save.cpp` loads every file in `tests/data/saves`, plays on for 30 seconds and fails when a field of an old
save is no longer read. When the state has grown, add a new sample beside the old ones with
`save0 --write tests/data/saves/<date>.gsave`. Never replace or delete the old ones: they are the saves players have.

`File::missing()` and `File::lost()` name the fields that were new or no longer read in the last section.

## Build ids

`save::build()` (`src/Build.h`) is the SDK version with a hash of the sources in `src/`, for instance
`0.1.0+3f9c1a0b7d52`. It is the same for a commit on every system, in the whole repository and in the light SDK. A save records it, `File::foreign()` tells
whether another build wrote the file, and `sync::Ticket` sends it, so
`sync::accept(ticket,AIVERSE_NUMERIC_FLOAT)` refuses a peer with other sources.

CMake writes the hash into the build:

```cmake
include("${GENESIS_DIR}/cmake/GenesisBuild.cmake")
genesis_build_stamp("${GENESIS_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
include_directories("${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
```

The template game and this repository do so already, and the zip of the [light SDK](package.md) brings its id with it. Without either the id is `0.1.0+unstamped`, and two such builds
pass for the same. The hash does not cover your own code: add a version of your game to `Ticket::version` if your
code changes the world.

## Limits

- The checksum finds damage. It does not protect against a file made on purpose, and there is no encryption.
- Files are not compressed. The sample (an Earth with three villages) takes about 170 KB, 46 KB of it the reply of `world`.
- Everything is in memory while saving and loading.

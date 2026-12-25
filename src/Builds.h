#pragma once
// Bodies that are none of the lineages of Bestiary.h come here, each in a file of its own beside this one: a shell, quills, whatever else a way of life
// asks for. Bestiary.h asks every one of them about every land of every part of a planet, after all other kinds: so a new build changes nobody's number,
// body or name, and builds do not change each other, for each has dice of its own.
//
// To add one:
//   1. a name at the END of Build (Bestiary.h),
//   2. src/Mine.h with a function like shelled(): it looks at the Ground and gives none, one or a few Offers,
//   3. a row at the END of kBuilds below,
//   4. what its body needs at the end of creature::Genome, and its geometry in a file of its own that Creature.h calls once,
//   5. words of `called` and `line` in examples/atlas/lang (tests/alien.py reads the files included below),
//   6. the files in the list of the plugin (CMakeLists.txt); no folders under src: the packer of the engine takes none.
// The caller gives the kind its part of the globe, warmth, woods and coat, and draws the body anew when it is too like another.
// For the water: Waters.h, where new forms go to the end of Form and new kinds behind those of all parts.
#include "Rollers.h"
#include "Shelled.h"
#include "Spiny.h"
#include "Woolly.h"
#include "Trades.h"      // one kind for every way to move and food: asked once for the whole planet
#include "Strange.h"      // not a build: what all of one planet have in common

namespace aiverse::genesis::bestiary {
struct BuildRow { Build build; void (*offers)(const Ground&, creature::Dice&, const Give&); };
inline constexpr BuildRow kBuilds[]{{Build::shelled,builds::shelled},{Build::spiny,builds::spiny},{Build::woolly,builds::woolly},{Build::hoop,builds::hoop},{Build::tumbler,builds::tumbler},{Build::rider,builds::rider}};
} // namespace aiverse::genesis::bestiary

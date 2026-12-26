#pragma once
// One animal as Herd.h draws it. Apart from the drawing, so that the rules of who lives where are checked without a renderer.
#include "../planet/Tile.h"
#include "../../src/Self.h"
#include "../../src/Wardrobe.h"
#include <cstdint>

namespace genesis::world {
using planet::Vec; namespace wardrobe=aiverse::genesis::wardrobe;

/// What an animal does; the pose goes from `was` to `act` with `blend`.
/// Forage: the walk with the muzzle in the grass; Alert: the head up, all ears; Shake: head and neck, rain or flies off; Groom: the teeth at its own
/// flank; Spar: the head down against another's; Lie: the legs folded under the body;
/// Work: hands busy with a thing before it, of folk whose model has a clip of that name;
/// Carry: walks with a load in its arms; Dig, Build: with a stick in the earth, with a hammer at a wall; Sit: on the ground, hands to the fire; Talk: with its hands;
/// Greet, Threat, Fear, Play, Rest: as the body of that people shows it (src/MoodPoses.h); without such a clip they stand.
enum class Deed : std::uint8_t { Stand, Walk, Graze, Look, Fly, Glide, Run, Forage, Alert, Shake, Groom, Spar, Lie, Work, Guard, Carry, Dig, Build, Sit, Talk, Greet, Threat, Fear, Play, Rest };      // Guard: armed ones draw in, curl up or raise their quills (Guard.h)
constexpr int kDeeds=25;
/// The feet carry it on: the pose goes by `phase`.
constexpr bool strides(Deed d) { return d==Deed::Walk || d==Deed::Run || d==Deed::Forage || d==Deed::Carry; }

/// What there is to get dirty with where one lives (src/Grime.h): the colour of the bare ground, linear, and shares of it that are sand, under grass and wet by a water.
struct Dirt { bool known=false; float rgb[3]{}, sand=0, grass=0, shore=0, snow=0; std::uint32_t seed=0; };

struct Beast {
    std::uint32_t id=0;             // the same animal in every frame: keeps its place on the ground while it stands
    int kind=0;                     // index given by Herd::kind()
    Vec dir{0,1,0};                 // unit, own axes of the body
    double lift=0;                  // metres over the ground, for birds
    bool flies=false; double high=0;        // a bird: metres over the radius, its own way, whatever ground is drawn under it
    double heading=0;               // radians from north towards east
    double phase=0;                 // steps walked, whole cycles: metres walked / Herd::stride(kind) / size
    float size=1;                   // of the grown animal
    float tint[3]{1,1,1};           // of the whole hide; of one with a self: of its clothes alone
    aiverse::genesis::selves::Self self;      // how it differs from the body of its people (src/Selves.h)
    aiverse::genesis::wardrobe::Need need;      // what it has dressed for (src/Wardrobe.h); of a kind that has something to choose from
    Deed was=Deed::Stand, act=Deed::Stand;
    float blend=1;
    bool rooted=false;              // stands upright on any slope and never steps
    bool low=false;                 // rooted and wider than tall: lies along the ground instead
    bool led=false;                 // sent by hand: may appear before the eye
    double rolled=0; float curl=0;  // metres it has rolled, over its size; how far it has closed to a wheel (Rolling.h), or drawn up the legs it pushes with
    float gape=0;                   // how far its mouth is open: 0 shut, 1 as wide as it goes
    float look=0, raise=0, bend=0;  // radians the neck and head are turned to the left of the body and raised, beside what the deed does; how far the trunk and tail are bowed to the left, as in a turn
    float butts=1;                  // in a fight: 1 the head down against the other's, 0 thrown up to roar
    std::uint8_t why=0;             // what the last call was for: 0 its own, 1 alarm, 2 threat, 3 a child (src/Call.h)
    std::uint32_t cry=0;            // how many times it has called so far; another number than before: it begins to call now
    float force=1, voice=1;         // of that call: 1 a roar, less for a grunt; seconds it lasts
    float gaze=0, nod=0;            // radians the head is turned from the way of the body to what it looks at: to its left, down
    bool stalks=false;              // its eyes are on stalks: most of that they do alone
    float open=1;                   // share of sun and sky that reaches it: 0 in a closed room
    Vec lamp;                       // metres from its feet to the lamp of the room, along its own side (left), up and ahead
    Dirt dirt;                      // of the land of its herd
    float glow[3]{0,0,0};           // what a white thing a metre from that lamp shines with, in units of the picture; 0: no lamp
};

} // namespace genesis::world

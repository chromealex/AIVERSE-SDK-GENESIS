#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Rig-agnostic procedural walk cycle. See docs/gait.md for the plugin contract.
// Metres, +Y up, +X forward, +Z = right side. Every bone's rest rotation is
// identity, so local rotations are expressed in world-aligned rest frames.
namespace aiverse::genesis::gait {

struct double3 {
    double x=0, y=0, z=0;
};

struct Bone {
    std::string name;
    int parent=-1;      // index of an earlier bone, -1 for the root
    double3 rest;       // absolute rest position in metres
};

struct Rig {
    std::vector<Bone> bones;            // parent-first
    std::vector<std::vector<int>> legs; // bone indices hip -> tip, 3..7 bones each
    int body=-1;                        // translation keys (bob, sway); -1 = first root
    int head=-1;                        // optional counter-nod
    int tail=-1;                        // optional swing
};

// A standing posture held by the legs (emotion poses, src/MorphEmotion.h): the
// body drops (or rises, negative) by `drop` hip heights, pitches nose-down by
// `pitch` rad about the hips, sways sideways `sway` hip heights once per period
// and trembles `tremble` hip heights at `trembleHz`. Every foot stays planted.
struct Pose {
    std::string name;
    double drop=0, pitch=0, sway=0, tremble=0, trembleHz=8, period=2;
    int frames=96;
};

struct Options {
    double gravity=1;   // in Earth g
    int frames=48;      // keys per cycle, 16..240
    double froude=.25;  // walking Froude number, .05..1
    bool gaits=false;   // also faster gaits and the transitions between them (docs/gait.md)
    double massKg=0;    // body mass for the gait ladder; 0 = from hip height (500 kg/m^3 * L^3)
    bool actions=false; // also Jump, Climb, Dig and Paddle (docs/gait.md)
    std::vector<Pose> poses;  // also one looping clip per pose, last
    double maxCrouch=.08;     // deepest walking crouch, of hip height, that buys reach before the cadence rises (upright walkers: less)
};

using Rotation=std::array<int64_t,4>;    // local XYZW scaled by 1e6
using Translation=std::array<int64_t,3>; // local translation in micrometres

struct Clip {
    std::string name;
    bool loop=true;
    std::vector<int64_t> timesUs;
    std::vector<std::pair<int,std::vector<Rotation>>> rotations;       // bone, keys
    std::vector<std::pair<int,std::vector<Translation>>> translations; // bone, keys
};

struct Leg {
    int chain=0;
    int side=1;           // sign of the rest tip z (0 counts as +1)
    int order=0;          // rank on its side, front (largest hip x) first
    double phase=0;       // footfall phase in [0,1)
};

struct Checks {
    double maxStanceSlip=0;  // metres, keyed tips against a floor at constant speed
    double maxLengthError=0; // metres, forward kinematics of the integer keys
    int minContacts=0;
    int unreachable=0;       // clamped or unmet IK targets over all keys
};

// One rung of the gait ladder: what a creature of this size and gravity can do.
struct Gait {
    std::string name;      // clip name: Walk, Trot, Amble, Gallop, Bound, Run, Hop
    std::string pattern;
    double froude=0, speed=0, stride=0, cycle=0, duty=0;
    bool reachLimited=false;
};

struct Result {
    std::string pattern;
    double duty=0, cycle=0, stride=0, speed=0, froude=0, hipHeight=0;
    double crouch=0;          // walk-only body drop (m) that lengthens the reach
    bool reachLimited=false;  // stride capped by leg reach; cadence raised, Froude speed kept
    std::vector<Leg> legs;
    std::vector<Clip> clips;  // Walk, WalkRootMotion, Idle; with gaits: one per faster gait, then transitions;
                              // with actions: Jump, Climb, Dig, Paddle
    Checks checks;            // over every clip
    // With Options::gaits: the ladder from Walk up, the mass it assumed and the
    // load g*(M/500 kg)^(1/3) that decided how far it goes.
    std::vector<Gait> gaits;
    double mass=0, load=0;
    // With Options::actions: the standing jump (apex above standing height, the
    // distance the host moves the creature while it is airborne, time in the air).
    double jumpHeight=0, jumpDistance=0, jumpAir=0;
    double climbSpeed=0, paddleSpeed=0;
};

// Throws std::invalid_argument on a malformed rig or options. Deterministic.
Result solve(const Rig& rig,const Options& options);

// JSON layer for the plugin `gait` method (request and reply per docs/gait.md).
std::string reply(const std::string& args);

} // namespace aiverse::genesis::gait

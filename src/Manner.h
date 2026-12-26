#pragma once
// How one of a people behaves near by, in numbers a body and a town can use: Signals.h reckons them, Bestiary.h puts them into the genome, the makers of bodies turn them
// into clips (Greet, Threat, Fear, Play, Rest), Dwellers.h lives by them. Plain memory: it goes over from the worker as it lies.
#include <algorithm>
#include <array>
#include <cstdint>

namespace aiverse::genesis {
namespace manners {      // for names that others have too
/// With what a feeling is shown. Weapon: teeth, horns or claws, whichever they strike with; Feelers: tentacles, beards, antennae that touch and taste.
enum class Part : std::uint8_t { Stance, Face, Ears, Crest, Ruff, Colour, Light, Arms, Weapon, Tail, Wings, Feelers, Voice, Scent, Touch, Current, count };
enum class Mood : std::uint8_t { Greet, Anger, Fear, Play, count };
inline constexpr int kParts=int(Part::count), kMoods=int(Mood::count);
/// How two of them find out who the other is: Show: stand face to face and look; Sniff: noses together; Touch: limbs or feelers laid on each other; Call: from some way off; Beside: side by side in each other's field.
enum class Meet : std::uint8_t { Show, Sniff, Touch, Call, Beside };
enum class Strike : std::uint8_t { Arms, Teeth, Horns, Claws, Body };
/// How one turns to what it attends to. Ahead: the face to it; Aside: one eye to it, the head turned away by `turn`; Sway: one eye, the head goes to and fro to measure how far it is; Stalks: only the eyes move;
/// Round: eyes all round, nothing moves; Listen: no eyes, an ear to it; Nose: no eyes, the nose to it.
enum class Gaze : std::uint8_t { Ahead, Aside, Sway, Stalks, Round, Listen, Nose };
enum class Repose : std::uint8_t { Sat, Curled, Spread, Watch };      // Curled: little skin to the cold; Spread: much of it to the air; Watch: on their feet, ready to run

struct Manner {
    bool known=false, draws=false; Meet meet=Meet::Show; Strike strike=Strike::Arms; Gaze gaze=Gaze::Ahead; Repose repose=Repose::Sat;      // draws: pulls itself in under its shell
    std::array<Part,kMoods> first{}, second{}; float face=0, turn=0, meetM=1.6f, roomM=8, shy=0;      // first, second: by what each mood is told best; face: how far a face can move, 0..1; turn: radians between the way of the head and what an eye looks at; meetM: metres between two who greet; roomM: within so many metres a stranger is watched; shy: 0..1, runs rather than stands
    /// How much of the part a mood takes, 0..1.
    double use(Mood m, Part p) const { return !known ? 0 : first[std::size_t(m)]==p ? 1 : second[std::size_t(m)]==p ? .7 : 0; }
};
} // namespace manners
using manners::Manner;
} // namespace aiverse::genesis

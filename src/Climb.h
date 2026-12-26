#pragma once
// GENESIS, life in the crowns: what holds a body on a tree, how far out it may go, what a fall does. No engine, no pictures, no random numbers. Descent.h asks it for every body.
//
// Three things decide, and none of them asks what the animal is called:
//   hold     the force with which its limbs close round a branch or hook into bark, against its weight. Force grows with the section of muscle and weight with the mass, so size ends climbing by itself.
//   twig     a branch grows thin towards its tip, and leaves and fruit are at the tip. How near one comes is set by the branch that still bears it, and, for who cannot close a foot
//            round it, by the branch broad enough not to roll off. That second limit is what a grasping foot is worth (Cartmill 1974).
//   fall     how hard it lands: speed after the fall, or the speed air allows, taken up over the length of its legs, against the strength of its bones.
// Sources and what is set by hand: docs/crowns.md.
#include "Embryo.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::climb {
using embryo::power; using embryo::kPi;

inline constexpr double kPull=3e5;                // Pa, muscle; as in Descent.h
// GIVEN(bark): skin on bark holds six tenths of what presses it on, and the roughness a claw hooks into is some 4 mm deep; by the trees of the planet.
inline constexpr double kRub=.6, kRough=.004;
// GIVEN(branch): a branch is a hundredth of a metre thick a metre from its tip and grows with the power 1.5 (McMahon and Kronauer 1976 for the power); green wood breaks at 50 MPa and is trusted with a quarter of it.
inline constexpr double kTaper=.01, kTrust=1.25e7;
// GIVEN(tips): leaves and fruit get fewer by e with every metre from the tips inwards.
inline constexpr double kFood=1;
// GIVEN(falls): who holds well falls hard once in fifty years, as chimpanzees do by their healed bones and causes of death; oftener as the square of what is lacking in the hold.
inline constexpr double kFalls=.02;

/// What one limb holds, N: `ends` it splits into, `grip` the force of its last joint, `thin` half the breadth of its tip, m.
inline double holds(double grip, int ends, bool soft, double thin, double hard) {
    if (ends>=2 || soft) return 2*kRub*grip;                                // closes from two sides
    const double hook=.8*grip*std::min(1.,hard*10)/(1+power(thin/kRough,2)), sticks=2e3*kPi*thin*thin; return std::max(hook,sticks); }      // a point hooks in if it is finer than the bark is rough; a soft sole sticks with 2 kPa, as a tree frog's

/// How far from the tip a branch bears a weight, m. It hangs at x, and the bending is worst 9/7 x from the tip, where the branch is not yet much thicker.
inline double bears(double weightN) { return power(std::max(weightN,1e-12)*(2./7)*32/(kPi*kTaper*kTaper*kTaper*kTrust*power(9./7,4.5)),1/3.5); }
/// The same on the boughs of a wood that grew by itself (fodder::Belt): as thick as the distance from the tip to the power two thirds, trusted with a quarter of what breaks them; who is too heavy for the foot of one stays at the stem, `out` from the leaves. Without boughs all stay there.
inline double bears(double weightN, double boughM, double footM, double strongPa, double out) {
    if (boughM<=0 || footM<=0 || strongPa<=0) return out; const double x=std::max(weightN,1e-12)*32*boughM*boughM/(kPi*.25*strongPa*footM*footM*footM); return x<boughM ? std::min(x,out) : out; }
/// How far from the tip a branch is so broad that a body whose middle is `high` over it does not roll off when it leans a fifth, m.
inline double broad(double high) { return power(.4*std::max(high,0.)/kTaper,1/1.5); }

/// Landing after a fall of h metres: the force over that of standing. legs: length over which it stops; floats: weight over area and air, the square of the greatest speed of falling, m2/s2.
inline double lands(double h, double g, double legs, double floats) { const double v2=floats*(1-dmath::exp(-2*g*h/std::max(floats,1e-9))); return 1+v2/(2*g*std::max(legs,1e-6)); }
/// Who dies of it: stress is the share of its strength that standing takes. Of chimpanzees that fall eight metres one in four or five.
inline double kills(double stress, double times) { const double k=stress*times/2.5; return k*k/(1+k*k); }

/// How much of a hunt is left when the hunter reaches no nearer the tips than `twig` and the hunted sits `perch` from them, m; 0: not in the crowns.
inline double follows(double twig, double perch) { return perch>0 ? dmath::exp(-std::max(0.,twig-perch)/kFood) : 1; }

/// To go up: J/kg/m, the same for all within the scatter (Hanna and Schmitt 2011, five primates of .16 to 1.4 kg, 107 M^-.119); follows gravity.
inline double cost(double kg, double g) { return std::max(g/.22,107.4*power(std::max(kg,1e-6),-.119)*g/9.81); }

} // namespace aiverse::genesis::climb

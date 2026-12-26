#pragma once
// GENESIS, what a body carries inside and how much room it takes. No list of human organs: only works that flesh has to do once it is too thick for things to soak through,
// each as large as that work asks for. Embryo.h lays them along the trunk where the genes say and grows the wall round them, so a chest, a belly, a waist and a neck
// are where something lies or does not. Descent.h asks what they do there.
//
//   breath   the tissue that takes up oxygen, by a gene; a lung is mostly air, and air takes room but weighs nothing
//   pump     moves what the breath takes up: as strong as that flow against its pressure asks for
//   clears   takes apart and washes out what the cells leave: goes with how fast they burn
//   gut      what is being digested and its wall, by a gene
//   wits     nerves of the front end, by a gene
//   lining   skin, gullet, windpipe, vessels, cord: runs along everywhere, so no place is thinner than that
//
// Shares of the mass of the body. SI units.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::viscera {
inline double power(double x, double p) { return x>0 ? dmath::exp(p*dmath::log(x)) : 0; }

/// W a kilogram of lung feeds at the most in air like ours: 116 M^.79 ml of oxygen a minute in wild mammals over lungs of .0113 M. Larger bodies have wider bubbles, so less surface in a kilogram.
inline double lungW(double kg) { return 3400*power(std::clamp(kg,1e-3,1e5),-.2); }
/// m3 of air a kilogram of lung holds: 53.5 ml/kg of body [Stahl 1967] over .0113.
inline constexpr double kAir=4.7e-3;
/// J that a m3 of blood brings: a fifth of its volume is oxygen, three quarters of it are left in the flesh at full work, 20.1 kJ a litre.
inline constexpr double kBloodJ=.2*.75*20.1e6;
/// Pressure of the pump, Pa: 4 kPa in cold bodies, 13 in those that burn to be warm, whose flesh is finer meshed. In water nothing has to be lifted, on land the head is above: see lifts().
inline double presses(double warm) { return 4e3+9e3*std::min(1.,warm); }
/// Beats a second at full work: 3.2 in people, 10 in mice; the exponent -.12 to -.19 (Bishop 1999: -.12).
inline double beats(double kg, double warm) { return 6*power(std::clamp(kg,1e-6,1e5),-.15)*(.3+.7*std::min(1.,warm)); }
/// J that a kilogram of pump gives in a beat: people move .1 kg at 16 kPa with .35 kg, and a fifth more through the lungs.
inline constexpr double kBeatJ=5.5;
/// Pump for so many W of oxygen, kg.
inline double pump(double watt, double kg, double warm) { return 1.2*watt/kBloodJ*presses(warm)/(kBeatJ*beats(kg,warm)); }
// GIVEN(clears): livers and kidneys, .040 M^.87 kg in mammals, 1.9 times less in lizards of their weight (Else & Hulbert 1985); by what cells of them can do.
inline double clears(double kg, double warm) { return .021*power(std::clamp(kg,1e-6,1e5),-.13)*(1+.9*std::min(1.,warm)); }
/// W a kilogram of pump and of lung burns in a warm body at rest, 440 and 12 kcal a day in people [Elia 1992, there lungs go with what is left over]: a pump greater than a life asks for is dear, and the more lung, the greater the pump.
inline constexpr double kPumpW=21, kBreathW=.6;
/// The wall of the gut works hard and is made anew every few days: 1.9 kg of it in lambs of 26 kg empty, .6 to 1.1 micromol of oxygen a minute in a gram [Burrin et al. 1990], a fifth to a quarter of all that the living sheep burns [Burrin et al. 1989],
/// so five times what the rest of the body does in a kilogram at rest; in people nine times. With the food in it (herbivores carry some 14 % of themselves) a third of a full gut is wall.
/// What a body burns at rest was measured with a gut in it, so only what goes beyond a usual one, a twentieth of the body in wall, is added, and a smaller one saves.
// GIVEN(usual gut): a twentieth; between people, .017, and lambs, .073.
inline constexpr double kWall=1./3, kWallBurns=5, kUsualWall=.05;
/// What the gut burns above the usual one, as a share of what the whole body burns at rest.
inline double digesting(double gut) { return kWallBurns*(kWall*gut-kUsualWall); }
// GIVEN(lining): a twelfth of the body runs evenly along the trunk.
inline constexpr double kLining=.08;
/// Share of the flow that still reaches a head `up` metres above the pump, which was built for its pressure and has to lift a column of blood as well.
inline double lifts(double up, double g, double warm) { const double p=presses(warm); return p/(p+1050*g*std::max(0.,up)); }

struct Asks { double breath=0, air=0, pump=0, clears=0, gut=0, wits=0; double all() const { return breath+pump+clears+gut+wits; } };      // shares of the mass; air: m3 a kg of body
inline Asks asks(double kg, double warm, double breath, double lung, double gut, double brain) {
    Asks a; a.breath=breath; a.air=breath*lung*kAir; a.gut=gut; const double watt=breath*kg*(lung*lungW(kg)+(1-lung)*500); a.pump=std::min(.05,pump(watt,kg,warm)/kg); a.clears=clears(kg,warm); a.wits=.06*power(kg,-.25)*brain; if (a.wits>.12) a.wits=.12; return a; }
} // namespace aiverse::genesis::viscera

#pragma once
// What a strange body part or a partner costs and what it brings, in watts: whether a beast can live by it at all.
//
//   light     what the star sends, over day, night and cloud; of it the part a pigment can use, from the colour of the star (Planck) and the longest wave
//             photosynthesis takes here (Environment::edge_nm)
//   yield     a leaf keeps 3.5 % of the usable light as food after its own breath, so 1.6 % of the Sun's: the best fields of the Earth come to 1-2 %.
//             Algae in a skin sit in half shade and share with their host, a third of that
//   spends    field metabolism, Nagy 2005 (J. Exp. Biol. 208, 1621): 4.82 M^0.734 kJ a day for warm blood, 0.196 M^0.889 for cold, M in grams; that of the
//             cold-blooded doubles with every ten degrees or so (Gillooly et al. 2001)
//   heat      what a bare thin part loses to the air by wind and radiation: 10 W for a square metre and a degree in the air of the Earth, seven tenths of
//             which the blood that comes back takes home. A body with cold blood loses none, but freezes where the air does
//   breath    of all it spends, some 2 % go into breathing on Earth, more where oxygen is scarce; air that runs straight through saves half of it
//   gut       microbes that ferment leaves: room for them grows with the mass, need slower, so they feed a cow for three quarters and a hare for a quarter
//
// So nothing is forbidden by a list: a mammoth with leaves on its back would get less than a hundredth of its food from them and lose far more in heat.
#include "BodyPlan.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::bargain {
struct Climate { double sunW=1361, starK=5772, edgeNm=750, airC=15, oxygenBar=.21, airKg=1.2; };      // sunW: of the star above the air, square on
struct Beast { double kg=1; bool warm=false; };
/// One deal: what comes in and what goes out, watts, and the same as shares of all the beast spends.
struct Deal { double gain=0, loss=0, spends=1; double brings() const { return gain/spends; } double costs() const { return loss/spends; } double net() const { return brings()-costs(); } };

inline Climate climate(const bodyplan::Environment& e, double starK, double airKg, double airC) { return {1361*double(e.light_permille)/1000,starK,double(e.edge_nm),airC,double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000,airKg}; }
/// On a level square metre, over the whole year: a quarter for the round world and its night, half of that through air and cloud.
inline double light(const Climate& c) { return c.sunW/4*.52; }
/// Share of the star's energy between 400 nm and the edge.
inline double usable(const Climate& c) {
    const auto planck=[&](double nm) { const double x=14387769/(nm*c.starK); return x>600 ? 0. : 1/(std::pow(nm/1000,5)*(std::exp(x)-1)); }; double in=0, all=0;
    for (double nm=105;nm<40000;nm*=1.02) { const double e=planck(nm)*nm; all+=e; if (nm>=400 && nm<=c.edgeNm) in+=e; } return all>0 ? in/all : 0; }
inline double spends(const Beast& b, const Climate& c) {
    const double g=std::max(b.kg,1e-6)*1000; return b.warm ? 4.82*std::pow(g,.734)*1000/86400 : .196*std::pow(g,.889)*1000/86400*std::pow(2.1,std::clamp(c.airC-25,-25.,15.)/10); }
inline double heat(const Beast& b, const Climate& c, double area) { return b.warm ? std::max(0.,37-c.airC)*10*std::pow(std::max(c.airKg,.05)/1.2,.4)*.3*area : 0; }
/// A bare part with cold blood in it is ice where the air is.
inline bool freezes(const Beast& b, const Climate& c) { return !b.warm && c.airC<3; }

inline constexpr double kLeaf=.035, kSkin=.012;
/// Leaves of so many square metres, seen from above.
inline Deal leaves(const Beast& b, const Climate& c, double area) { return {light(c)*usable(c)*kLeaf*area,heat(b,c,2*area),spends(b,c)}; }
/// Algae within the skin of the back, or in the fur over it: neither has more skin than before, so no heat is lost.
/// One that lies in the sun for most of the day spends as it does at rest, some two fifths of the usual.
inline constexpr double kIdle=.4;
inline Deal algae(const Beast& b, const Climate& c, double back, bool fur=false, bool idle=false) { return {light(c)*usable(c)*kSkin*back*(fur ? .3 : 1),0,spends(b,c)*(idle ? kIdle : 1)}; }
/// Open tubes with so many square metres of wall.
inline Deal breath(const Beast& b, const Climate& c, double wall) { const double all=spends(b,c); return {all*.01*std::pow(.21/std::max(c.oxygenBar,.03),1.3),heat(b,c,wall),all}; }
/// Whatever else is bare and thin: arms round the mouth, a bladder that speaks. It brings food or mates, which this file does not count; it must be cheap.
inline Deal bare(const Beast& b, const Climate& c, double area) { return {0,heat(b,c,area),spends(b,c)}; }
/// Share of its food that a plant eater has from the microbes of its gut.
inline double gut(const Beast& b) { return std::clamp((b.warm ? .20 : .26)*std::pow(std::max(b.kg,.01),.22),0.,.75); }
} // namespace aiverse::genesis::bargain

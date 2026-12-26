// What of its planet a body can build hard parts with: lime, phosphate, silica and iron, from the rock, the rain, the warmth, the air and the sea. No lists of planets:
// everything follows from bodyplan::Environment, the age of the surface and the density of the planet. All of it against the Earth, which is 1. Sources: docs/skeleton.md.
#pragma once
#include "BodyPlan.h"
#include "ExoplanetInterior.h"
#include "ExoplanetOcean.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::salts {

/// How easily a body comes by each, and pH of the water about it (sea) or 0.
struct Salts { double lime=1, phosphate=1, silica=1, iron=1, pH=0, calcium=0, granite=.6; };      // calcium: mol/kg of sea water; granite: share of the crust
enum class Mineral { lime, silica, iron };

/// Rock in shares of its weight: basalt of the sea floor and the upper crust of continents [White, Geochemistry, tables 12.1 and 12.4].
struct Rock { double lime, phosphorus, silica, iron; };
inline constexpr Rock kBasalt{.113,.00153,.504,.102}, kGranite{.042,.00068,.655,.042};
/// What the planet is made of, as far as its density tells. core: share of its mass that is iron core; feo, lime, phosphorus: in its mantle, against the Earth's.
/// Iron that did not sink into the core stayed in the rock as rust-like oxide, and where there was oxygen for that, phosphorus stayed as well; where the core took all the iron it took
/// the phosphorus with it [Walton et al., Nature Astronomy: the chemical habitability of rocky planets]. Two planets are known well enough to draw the line: the Earth, 8.05 % FeO and
/// .021 % P2O5 over a core that the radii of Zeng et al. 2016 read as .323, and Mars, 14.7 %, .17 % and 2.88 % of lime against 3.55 % [Yoshizaki & McDonough 2020] over .216. A third
/// one was not used and fits: Mercury, .71, has hardly any iron in its rock.
struct Make { double core=.323, feo=1, lime=1, phosphorus=1; };
inline Make make(double core) {
    Make o; o.core=std::clamp(core,.165,.95); const double k=(.323-o.core)/(.323-.216), feo=std::clamp(8.05+6.65*k,.5,18.); o.feo=feo/8.05; o.lime=std::clamp(1-.19*k,.8,1.1); o.phosphorus=std::clamp(dmath::pow(o.feo,3.47),.05,9.); return o; }      // 3.47 leads from the Earth to Mars; GIVEN(salts-core): no more than nine times ours, for by then the core has taken nothing, and no less than a twentieth
/// gravityG, radiusKm: the planet's. One too light for bare rock is wrapped in water or gas, and its density says nothing about the rock: then it is taken for one like ours, as Exoplanet.h does.
inline Make made(double gravityG, double radiusKm) {
    if (!(radiusKm>0) || !(gravityG>0)) return {}; namespace in=exoplanet::interior; const double R=radiusKm/6371, M=gravityG*R*R; if (M<.03 || M>32 || R>in::radius(M,0,0)) return {}; double lo=0, hi=1; for (int i=0;i<40;++i) { const double c=.5*(lo+hi); (in::radius(M,c,0)>R ? lo : hi)=c; } return make(lo); }

/// A melt takes its iron, lime and phosphorus from the mantle it came out of, and granite comes out of molten basalt.
inline Rock rock(double granite, const Make& of={}) { const auto m=[&](double Rock::*k) { return kBasalt.*k*(1-granite)+kGranite.*k*granite; }; return {m(&Rock::lime)*of.lime,m(&Rock::phosphorus)*of.phosphorus,m(&Rock::silica),m(&Rock::iron)*of.feo}; }

/// under: it lives in the sea; springs: hot springs feed it, as under the ice of a moon; of: what the planet is made of.
inline Salts look(const bodyplan::Environment& e, double ageGyr, bool under, bool springs=false, const Make& of={}) {
    Salts o; const double sea=double(e.ocean_permille)/1000, land=1-sea, rain=std::max(0.,double(e.rain_mm)), C=double(e.temperature_C), o2=double(e.pressure_Pa)*double(e.oxygen_permille)/1000; const auto near=[](double v) { return std::clamp(v,.15,4.); };
    o.granite=sea>.02 && ageGyr>=1 ? .6 : 0; const Rock r=rock(o.granite,of), ours=rock(.6);      // as Mineral.h: no water, no granite
    // Rock falls apart by warmth and running water, .09 a degree and as its runoff^.65 (Exoplanet.h).
    const double wears=dmath::exp(.09*std::clamp(C-15,-30.,25.))*dmath::pow(std::max(rain,20.)/900,.65), washed=1300/(400+rain);      // washed: what long rain has left in a soil, by the law of Mineral.h for clay
    // What feeds a sea with phosphorus is dry land: without any it gets 440 times less [Glaser et al. 2020]. Living things stretch what they have, so their flesh is only a third power poorer.
    const double given=r.phosphorus/ours.phosphorus*(land/.29*wears+1./440); o.phosphate=near(dmath::pow(under ? given : r.phosphorus/ours.phosphorus*washed,1./3));      // GIVEN(salts-stretch): the third power; plankton holds up to three times less phosphorus where there is thirty times less of it
    if (under) {
        const auto s=exoplanet::ocean::solve(C+273.15,std::max(1.,double(e.pressure_Pa)*double(e.carbon_ppm)*1e-6),exoplanet::ocean::seaWater); o.pH=s.pH; o.calcium=s.calcium;
        // Lime is laid down in a drop of water that the body keeps at pH 9.3 [Cai et al. 2016: 8.65 to 9.7]; two protons go out for each, the steeper the sourer the sea.
        const double steep=2*dmath::log(10.)*std::max(.1,9.3-s.pH)-dmath::log(std::max(s.calcium,1e-6)/.0103), here=2*dmath::log(10.)*(9.3-8.07); o.lime=near(here/std::max(steep,.3*here));
        o.silica=near(dmath::pow(r.silica/ours.silica*(land/.29*wears+.15),1./3));      // GIVEN(salts-springs): springs of the sea floor give a seventh of the silica that rivers do
    } else { o.lime=near(1/(.5+.5/(r.lime/ours.lime*washed))); o.silica=near(std::sqrt(r.silica/ours.silica*wears)); }      // GIVEN(salts-gather): on land half of the price of lime is to find it in food and soil
    o.iron=near(r.iron/ours.iron*(springs || o2<200 ? 4 : 1)); return o; }      // iron dissolves only where there is no oxygen (Mineral.h: above 200 Pa it rusts); GIVEN(salts-iron): four times as easy to come by then

/// Of three stones the one that makes the cheapest crust: its thickness goes as 1/sqrt(strength), its price with weight and with how scarce it is.
struct Stone { Mineral of=Mineral::lime; double strong=3e7, dense=2700, joules=1.5e6; };
inline Stone stone(Mineral m) { return m==Mineral::lime ? Stone{m,3e7,2700,1.5e6} : m==Mineral::silica ? Stone{m,4.5e7,2100,3e6} : Stone{m,5e7,4900,2.5e6}; }      // GIVEN(salts-stones): lime laid in layers 30 MPa; silica and rust by like stones, dearer because a body must gather them from thin water
inline Stone cheapest(const Salts& s) { Stone best; double least=1e30; for (auto m:{Mineral::lime,Mineral::silica,Mineral::iron}) { const Stone q=stone(m); const double have=m==Mineral::lime ? s.lime : m==Mineral::silica ? s.silica : s.iron, price=q.dense*q.joules/have/std::sqrt(q.strong); if (price<least) { least=price; best=q; } } return best; }
}

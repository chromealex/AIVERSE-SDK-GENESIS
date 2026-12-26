#pragma once
// GENESIS, what a people does to its own planet, on purpose and by the way, from the first gardens to a town as wide as the land: woods, soil, air, warmth, ice, sea, wild kinds.
// And what of it comes back to them: food, drowned shores. No engine, no files; Nation.h owns the history of the people and calls step() beside its growth.
//
//   footprint::Place place{...};  footprint::Mark mark;                       // once for a planet; the untouched planet
//   const auto back=footprint::step(mark,place,deeds,5);                      // every step of the history; back.feeds multiplies what the land gives
//
// The way they live decides: who grows houses keeps woods as gardens, who melts the ground burns them. Balances of land, carbon and heat are counted;
// shares of land for one head, losses of soil and the will to mend are assumed and named so below. Plausible for a game, not a forecast.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::footprint {

struct Place {
    double radius=6.371e6, gravity=9.81, land=.3;           // m, m/s2, share of the ball that is dry
    double sunWm2=1361, co2Pa=30;                           // light at the planet; carbon dioxide before them
    double woods=.4, iceM=60;                               // share of the land under woods or other dense growth; metres of sea its land ice would make
};
/// The people in the years of one step. era, craft: numbers of nation::Era and nation::Craft.
struct Deeds { double people=0, watts=0; int era=0, craft=0; double built=0, burns=-1, heats=1; };      // built: share of the land under towns, if the history tells it; burns: share of their force out of old fuel, -1: by step and craft; heats: share of it that is heat the planet had not anyway
struct Mark {
    double cleared=0;                       // share of the land taken from the wild
    double woods=1, soil=1, kinds=1;        // of what there was: woods, good soil, wild kinds
    double co2Pa=0, warmK=0;                // over the untouched air, and the warmth it brought
    double heatWm2=0, ice=1, seaM=0;        // their own heat, spread over the ball; land ice left; rise of the sea, metres
    double tamed=0, lit=0;                  // share of the rivers dammed or led; share of the land with lights at night
    double mend=0;                          // 0..1: how much of their strength goes into putting it right
};
struct Back { double feeds=1, drownedM=0; };        // feeds: what the land gives against the untouched; drownedM: shores below that are lost

inline constexpr int kEras=10;
/// Assumed. Square metres of land one head takes, by the step it has reached (fields and pasture on Earth: near 14000 in 1900, near 6000 now; what comes later is a guess); the share of its force that comes out of burning, for those who have fire.
inline constexpr std::array<double,kEras> kTakes{0,20000,15000,14000,8000,6000,4500,3500,2500,400}, kBurns{.9,.9,.8,.7,.45,.25,.1,.05,0,0};
/// Assumed, by craft (cast, grown, spun, frozen, carved, reef, built): how much of the land they take is lost to the wild; how much they burn; how much soil goes.
inline constexpr std::array<double,7> kWild{1,.25,.5,.4,.7,.35,1}, kFire{1,0,.15,.05,.3,.1,1.15}, kWear{1,.15,.6,.3,.8,.2,1};

namespace detail {
inline double log2(double v) { return dmath::log(v)/0.6931471805599453; }
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
/// Towards a goal, e times nearer in `years`.
inline double nearer(double v, double goal, double dt, double years) { return goal+(v-goal)*dmath::exp(-dt/years); }
}

inline Back step(Mark& m, const Place& p, const Deeds& d, double years) {
    using namespace detail; const double year=3.156e7, ball=4*3.14159265358979*p.radius*p.radius, dry=std::max(ball*p.land,1.); const auto e=std::size_t(std::clamp(d.era,0,kEras-1)), c=std::size_t(std::clamp(d.craft,0,6));
    // Land. They take the fertile part first, so woods go faster than land; left alone it grows back in about a century.
    const double want=std::min(.92,d.people*kTakes[e]*kWild[c]/dry+d.built), was=m.woods; m.cleared=nearer(m.cleared,want,years,want>m.cleared ? 25 : 90);
    m.woods=nearer(m.woods,std::clamp(1-1.15*m.cleared*(1-.35*m.mend),.02,1.),years,60);
    m.soil=std::clamp(m.soil-years*4e-4*m.cleared*kWear[c]*(1-m.mend)+years*(1-m.soil)*(1-m.cleared)/900+years*(1-m.soil)*m.mend/250,.2,1.);
    // Carbon: ten kilograms of it in a square metre of woods, and what is burnt, 10.6 MJ for a kilogram of carbon dioxide (coal). Seas and rock take nine tenths of it back in some three centuries, the last tenth stays for longer than any history here.
    const double kg=(was-m.woods)*p.woods*dry*10*44/12+d.watts*(d.burns<0 ? kBurns[e]*kFire[c] : d.burns)*(1-m.mend)*year*years/1.06e7, over=kg*p.gravity/ball*29/44; m.co2Pa=nearer(m.co2Pa,.1*m.co2Pa,years,3000)+over; m.co2Pa=m.co2Pa>0 ? m.co2Pa-m.co2Pa*(1-dmath::exp(-years/300))*.9 : nearer(m.co2Pa,0,years,300);
    m.co2Pa=std::max(m.co2Pa-m.mend*m.co2Pa*years/200,-.35*p.co2Pa);
    // Warmth: three degrees for twice the gas (IPCC AR6, 2.5 to 4), and their own heat at 1.2 W/m2 a degree; the seas delay it by decades.
    m.heatWm2=d.watts*d.heats/ball; m.warmK=nearer(m.warmK,3*log2(std::max(1+m.co2Pa/std::max(p.co2Pa,1.),.3))+m.heatWm2/1.2,years,45);
    m.ice=nearer(m.ice,1-ramp(.8,7,m.warmK),years,2500); m.seaM=p.iceM*(1-m.ice)+.35*std::max(m.warmK,-3.);
    // Wild kinds by the law of areas (a quarter power), over a few centuries; what is gone does not come back. Hunters take the largest first. Warming adds its part.
    const double room=dmath::pow(std::max(.02,1-m.cleared),.25)*(e>0 || d.people>1e5 ? .96 : 1)*(1-.03*std::max(0.,m.warmK-1)); m.kinds=std::min(m.kinds,nearer(m.kinds,std::clamp(room,.05,1.),years,250));
    m.tamed=nearer(m.tamed,ramp(0,.5,m.cleared)*(e>=2 ? .8 : .25),years,60); m.lit=e<3 ? 0 : nearer(m.lit,std::min(1.,d.people*(e>=9 ? 900. : 500.)/dry),years,30);
    // Who can speak over any distance sees the whole planet, and begins to mend it as the harm grows.
    const double harm=std::max({ramp(.8,3,std::fabs(m.warmK)),ramp(.9,.6,m.soil),ramp(.9,.6,m.kinds)}); m.mend=nearer(m.mend,e<4 ? 0 : harm*(.35+.65*ramp(4,8,double(e))),years,60);
    Back b; b.drownedM=std::max(0.,m.seaM); b.feeds=std::clamp(m.soil*(1-.07*std::max(0.,std::fabs(m.warmK)-1))*(.75+.25*m.kinds)*(1-.0025*b.drownedM),.15,1.); return b;
}

} // namespace aiverse::genesis::footprint

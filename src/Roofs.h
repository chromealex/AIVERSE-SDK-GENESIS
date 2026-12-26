#pragma once
// GENESIS, what stands on the roofs of a city (docs/facade.md): heads of shafts, what gives the heat away, tanks, plates that make power out of the star, beds. Nobody is told what a roof looks like;
// every number is what costs least in hours for the air, the heat and the water of those below.
//
//   const auto l=facade::look(place);  const auto r=facade::roofs(place,l);
//   r.shaftM, r.everyM        a head so wide, one for so many metres of house
//   r.fan(m2,dark)            m2 of wind wheels for so much floor;  r.fanM   how wide one is
//   r.tankM3, r.mainsM        water kept for a m2 of floor, in houses higher than that
//   r.sun, r.garden           shares of the open roof under plates and under beds
//
// Rough: one air change for all rooms, one hot day, no noise. No engine, no files.
#include "Facade.h"

namespace aiverse::genesis::facade {
/// lived, dark: m2 of wind wheels for a m2 of floor where they live, and where machines and stores are. plate: hours a year a m2 of plates brings.
struct Roofs { double shaftM=.5, everyM=40, draftMps=4, lived=0, darkM2=0, fanM=2, tankM3=0, mainsM=50, sun=0, garden=0, plate=0; double fan(double m2, bool dark) const { return m2*(dark ? darkM2 : lived); } };

/// storeys, deepM: of a common house. The air of a body goes with the heat it makes; the whole of it is to hold no more than a thousandth of what they breathe out.
inline Roofs roofs(const Place& p, const Look& l, double storeys=9, double deepM=15) {
    Roofs r; const auto& s=p.sky; const auto& f=p.folk; const double rho=1.2*s.bars*288/std::max(s.warmC+273.,120.), room=p.floor/p.storeyM;      // hours a year for a m3 indoors
    // GIVEN(roof-air): a watt of a body breathes out 4e-8 m3 a second of what must go; a thousandth of it in the air of a room is the most. Ducts rub with .02, a fan makes use of .6 of its power.
    const double each=f.watts*4e-8/.001/std::max(p.roomM2,1.), rubs=.02/.4*.5*rho/.6*31.5*p.mjHours; r.draftMps=std::clamp(std::cbrt(room/std::max(2*rubs,1e-9)),1.,9.);      // a wide duct takes room, a narrow one power; over nine metres a second it howls
    // Few shafts: long ducts under every ceiling. Many: walls of shafts. GIVEN(roof-shaft): an hour and a half of work for a m2 of a shaft's wall; over rooms the air goes no faster than two metres a second, or it is heard.
    const double run=deepM*each, high=storeys*p.storeyM; r.everyM=40; for (int i=0;i<6;++i) { const double a=run*r.everyM*storeys/r.draftMps, wall=4*std::sqrt(a)*high*1.5*(p.rate+1/60.)+a*high*room; r.everyM=std::clamp(std::sqrt(wall/std::max(storeys*run/(4*2)*room,1e-12)),12.,90.); } r.shaftM=std::sqrt(run*r.everyM*storeys/r.draftMps)+.5;
    // The heat of the hottest hours goes into the air outside, ten degrees warmer than it came. GIVEN(roof-heat): three times the mean of the year then; machines and stores make 12 W a m2.
    const double year=(l.side[1][0].cool+l.side[1][1].cool+l.side[1][2].cool)/3*2/std::max(deepM,1.), away=(p.pumps ? 1.33 : 1)/(rho*1005*10*3); r.lived=year*1e6/3.156e7*3*away; r.darkM2=12*away; r.fanM=std::clamp(1.3*f.heightM,.8,2.6);      // as wide as two can carry up a stair
    // The mains push water to where the lowest tap still bears it; above that a tank is filled by night. A day of theirs, less by night than by day: a third of it is kept.
    r.mainsM=tier(s.gravity)*5/6; r.tankM3=.1*f.heightM/1.7*(1/kPi)/std::max(p.roomM2,1.)*(p.sky.dayHours/24);      // GIVEN(roof-water): a hundred litres a day
    // Beds and plates want the same light: a bed goes as far as its next m2 still brings more than plates there.
    const double flat=.25*1361*s.light*(1-.55*s.cloud)*.72*(s.locked ? 4*dmath::sin(s.sunHigh*kPi/180) : 1); r.plate=std::max(0.,(p.pumps ? 1 : 0)*(flat*.28*31.5*p.mjHours*.6-3*(p.rate+1/30.)));      // GIVEN(roof-plates): .28 of the light, three hours of work for a m2 that lasts thirty years; noon has more power than takers, so it is worth .6
    const double was=std::clamp(l.garden.roof,0.,.95), v=was>0 ? 1.3/((1-was)*(1-was)) : 0; r.garden=v>1.3+r.plate ? 1-std::sqrt((1.3+r.plate)/v) : 0; if (r.plate<=0) r.garden=was; else r.sun=.85*(1-r.garden); return r;      // the rest is for feet
}
} // namespace aiverse::genesis::facade

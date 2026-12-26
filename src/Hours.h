#pragma once
// GENESIS: the weather that a place has by its hour, its season and its lie, out of the climate of Biome.h and the air over the ground of Daily.h. docs/turning.md, "Погода по часам".
//   Place p=biome::dayAt(...); hours::Day d=hours::day(p); d.at(15.5): warmth, wind, damp and how much the ground lifts at half past three
//   hours::fog(d,h,damp,calm)         how much water hangs in the air as fog, g/m3
//   hours::thunders(...)           whether a cloud of that height is a thunderstorm
//   hours::shift(...)              how much more cloud a month or an hour has than the mean
// No list of ready weathers: each follows from water, warmth and wind. Chance decides only which day is damper than the mean (luck).
#include "Daily.h"

namespace aiverse::genesis::hours {
inline double steam(double C) { return 611*dmath::exp(17.27*C/(C+237.3)); }      // Pa over water (Magnus)
inline double dewOf(double pa) { const double x=dmath::log(std::max(pa,.01)/611)/17.27; return 237.3*x/(1-x); }
inline double rise(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }

struct Now { double airC=0, skinC=0, windMps=0, stirredM=0, dewC=0, damp=0, heaps=0; };      // damp: 0..1 of what the air can hold; heaps: 0..1, how far the air that the ground lifts comes over the height where its water condenses
struct Day {
    daily::Course course{}; double vapourPa=0, baseK=125, molar=.029, meanHeaps=0, swingK=0;      // baseK: metres that air rises for every K between its warmth and its dew until its water condenses
    Now at(double hour) const {
        hour-=24*std::floor(hour/24);
        const double x=hour-.5+24, f=x-std::floor(x); const auto &a=course[std::size_t(x)%24], &b=course[(std::size_t(x)+1)%24]; Now n;
        const auto mix=[&](double p, double q) { return p+(q-p)*f; }; n.airC=mix(a.airC,b.airC); n.skinC=mix(a.skinC,b.skinC); n.windMps=mix(a.windMps,b.windMps); n.stirredM=mix(a.stirredM,b.stirredM);
        n.damp=vapourPa>0 ? std::min(1.,vapourPa/steam(n.airC)) : 0; n.dewC=vapourPa>0 ? std::min(dewOf(vapourPa),n.airC) : -200; n.heaps=heapsOf(n.airC,n.stirredM); return n;
    }
    double heapsOf(double airC, double stirredM) const { if (vapourPa<=0) return 0;
        const double base=std::max(baseK*(airC-dewOf(vapourPa)),50.); return rise(.5,1.5,stirredM/base); }
};
// GIVEN(hours-damp): the air of a month holds three tenths of what it can over bare desert and nine tenths over soaked ground, by the root of how wet the soil is: July and January of ten towns of the Earth, missed by 9 % of what the air can hold; replaced by the vapour that the winds of the planet carry.
inline Day day(const daily::Place& p) {
    Day d; d.molar=p.molar; const auto s=daily::oneSwing(p,144,&d.course); d.swingK=s.air; const bool wet=p.rainMm>0 && p.meanC>-90 && p.meanC<200;
    d.vapourPa=wet ? steam(p.meanC)*(.3+.6*std::sqrt(daily::wetness(p))) : 0; const double g=9.80665*std::max(.02,p.gravityG), cp=3.5*8.314/p.molar; d.baseK=1/std::max(g/cp-.0018*g/9.80665,1e-4);
    for (const auto& h:d.course) d.meanHeaps+=d.heapsOf(h.airC,h.stirredM)/24;
    return d;
}
/// The wind of one day against the mean one, for a luck 0..1: speeds are spread as those of any wind that blows from all sides (Rayleigh).
inline double gust(double luck) { return std::sqrt(-dmath::log(1-std::clamp(luck,1e-4,1-1e-4))/.7853982); }
/// Water hanging as fog at an hour, g/m3. damp, calm: the luck of this night among others, 0..1: how much vapour it has, how strong its wind is. A night that cools the air under its dew leaves the excess in it; nine tenths of that settle as dew, and a wind stirs the rest away.
// GIVEN(hours-fog): a tenth of the excess hangs, wind over 3 m/s ends it, damp strays by a fifth from night to night, as over the Earth; replaced by drops that grow and settle in the column of Daily.h.
inline double fog(const Day& d, double hour, double damp, double calm) {
    if (d.vapourPa<=0) return 0;
    const auto n=d.at(hour); damp=std::clamp(damp,1e-4,1-1e-4); const double stray=.2*(dmath::log(damp/(1-damp))/1.7);
    const double over=d.vapourPa*dmath::exp(stray)-steam(n.airC); if (over<=0) return 0;
    return .1*std::min(over,.3*d.vapourPa)*.018/(8.314*(n.airC+273.15))*1000*(1-rise(1.5,3.,n.windMps*gust(calm)));
}
/// How far one sees in it, as the loss of light a km (Kunkel 1984).
inline double fogPerKm(double gramsM3) { return gramsM3<=0 ? 0 : 144.7*dmath::pow(gramsM3,.88); }
/// 0..1: a cloud makes lightning where ice and freezing drops rub against each other: its base must be warm enough for drops and its top colder than twenty below (Price & Rind 1992; MacGorman & Rust 1998). topM over the ground.
inline double thunders(double groundC, double topM, double gravityG=1) { const double top=groundC-6.5e-3*gravityG*topM; return rise(-20,-45,top)*rise(3,12,groundC); }

/// How many spreads the mean has to move for a thing that happens in a share a of cases to happen in a share b: so clouds of a month that has twice the rain pour twice as often.
inline double quantile(double p) { p=std::clamp(p,1e-4,1-1e-4); const bool low=p<.5; const double t=std::sqrt(-2*dmath::log(low ? p : 1-p)), x=t-(2.515517+.802853*t+.010328*t*t)/(1+1.432788*t+.189269*t*t+.001308*t*t*t); return low ? -x : x; }
inline double shift(double a, double b) { return quantile(b)-quantile(a); }
} // namespace aiverse::genesis::hours

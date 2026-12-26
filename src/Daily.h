#pragma once
// Day against night at one place, and how reliable its rain is. Months, belts of rain and the year's warmth are in Biome.h; this is what
// happens inside a day and from one year to the next.
//
//   daily::Place p; p.latDeg=30; p.meanC=25; p.rainMm=60; p.cloud=.15; p.dayHours=24;
//   const auto d=daily::swing(p);       // d.air: K from the coldest to the warmest of the day, at the height of a body; d.ground; d.coldC, d.warmC
//   const auto r=daily::rains(p);       // r.varies: spread from year to year over the mean; r.drought: chance of a year with less than half of it
//
//   sun        by the hour, from the latitude and where the sun stands; clouds and thick air take their share
//   ground     warms and cools through its own depth: flux = inertia * sqrt(i w) * T. The inertia of grains comes from the gas between
//              them (60 in a vacuum, 250 on Mars, 600 of a dry soil here) and from water (2000)
//   radiation  4 sigma T^3, less what the sky sends back
//   air        wind carries heat between the ground and the layer it stirs; the layer is as deep as a day's warmth can stir up against
//              the still air above, sqrt(2 H / (gamma rho cp)), at most the whole air; over a long day the winds of the planet mend it
//   snow       is white and lets hardly any warmth into the ground, and under it the air lies in layers, four times as hard to stir
//   winds      bring warmer and colder air from elsewhere: all there is of day and night where the sun does not rise
//   water      what is wet spends the same turbulence on evaporation: s/gamma times as much as on warmth
//   All of it is linear in T, so each of six harmonics of the sun is solved by itself, without steps in time.
//   rain       comes in storms. n storms a year, each of a random size, give a year that varies by sqrt(2/n) (Eagleson 1978). A storm drops
//              what stands in the air above it a few times over, and that doubles every 12 degrees.
//
// Compared with stations in tests/Turning.cpp. Not in it: sea breezes, fog, valleys that fill with cold air, El Nino.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::daily {
inline constexpr double kPi=3.14159265358979323846, kSigma=5.670374419e-8, kSun=1361;

struct Place {
    double latDeg=45, leanDeg=0;         // leanDeg: where the sun stands over, north or south, that day
    double meanC=15, rainMm=900;         // of the time asked about; rain of a year
    double cloud=.5, flux=1;             // share of the sky; light of the star, of ours
    double gravityG=1, airPa=101325, molar=.02897, windMps=3.5;
    double dayHours=24, radiusM=6.371e6;
    double slopeK=0;                     // how much colder it is a degree of latitude nearer to the pole, that time of the year: what winds from there and back bring
    bool sea=false, locked=false;
};
struct Swing { double air=0, ground=0, coldC=0, warmC=0, coldHour=0, warmHour=0, frostC=0, bareC=0; };      // hours: share of the day after midnight; frostC, bareC: the ground itself at its coldest and warmest

/// 0..1: how much of what the sun could dry up falls as rain (Budyko's curve).
inline double wetness(const Place& p) {
    if (p.sea) return 1;
    if (p.rainMm<=0) return 0;
    const double dries=1450*std::max(.05,p.flux)*(1-.6*p.cloud)/.7*std::clamp((p.meanC+12)/27,.05,1.6), r=dries/p.rainMm; return 1/std::sqrt(1+r*r);
}
/// 0..1: whether snow lies.
inline double snow(const Place& p) { return p.sea || p.rainMm<=0 || p.airPa<600 ? 0 : std::clamp(-p.meanC/4,0.,1.); }
/// K from the coldest to the warmest hour that a day of changing winds brings, without any sun. Whirls of the middle latitudes are as wide as air can
/// sink and rise over while the planet turns a radian (Rossby's radius, N H / 2 w sin(latitude)); over that way they mix warm and cold, and pass over with the wind aloft.
inline double passes(const Place& p) {
    if (p.sea || p.locked || p.slopeK<=0 || p.airPa<600) return 0;
    const double T=std::max(30.,p.meanC+273.15), g=9.80665*std::max(.02,p.gravityG), cp=3.5*8.314/p.molar, high=8.314*T/(p.molar*g), rises=std::sqrt(.35*g*g/(cp*T)), spin=4*kPi/(p.dayHours*3600)*std::fabs(dmath::sin(p.latDeg*kPi/180));
    const double wide=std::min(rises*high/std::max(spin,1e-12),.25*p.radiusM), spread=p.slopeK*wide/(p.radiusM*kPi/180);      // the spread of warmth that they make
    return 2*std::sqrt(2.)*spread*(1-dmath::exp(-3*p.windMps*p.dayHours*3600/(kPi*wide)));      // a wave of that spread, seen for as long as a day lasts
}
/// J/(m2 K sqrt(s)) of the ground.
inline double inertia(const Place& p) { const double dry=60+560*p.airPa/(p.airPa+1200); const double bare=dry+(2050-dry)*wetness(p)*(p.airPa>600 ? 1 : 0); return bare+(250-bare)*snow(p); }      // 250: fresh snow

inline Swing swing(const Place& p) {
    Swing o; o.coldC=o.warmC=o.frostC=o.bareC=p.meanC;
    if (p.locked || p.dayHours<=0) return o;
    const double T=std::max(30.,p.meanC+273.15), w=2*kPi/(p.dayHours*3600), g=9.80665*std::max(.02,p.gravityG), cp=3.5*8.314/p.molar, rho=p.airPa*p.molar/(8.314*T), column=p.airPa/g, bar=column/10330;
    const double rad=kPi/180, a=dmath::sin(p.latDeg*rad)*dmath::sin(p.leanDeg*rad), b=dmath::cos(p.latDeg*rad)*dmath::cos(p.leanDeg*rad), wet=wetness(p);
    // GIVEN(daily-snow): of the light on snowy land half goes back, as where woods stand out of the snow (bare snow gives back seven tenths); by the plants of the place.
    const double full=kSun*p.flux*(1-.6*p.cloud)*dmath::exp(-.2*std::sqrt(bar))*(p.sea ? .94 : (.72+.1*wet)*(1-snow(p))+.5*snow(p));
    // Heat that the ground gives the air over a day, about a third of the light where it is dry; what stirs.
    constexpr int N=48; std::array<double,N> sun{}; double all=0; for (int i=0;i<N;++i) { sun[std::size_t(i)]=full*std::max(0.,a+b*dmath::cos(2*kPi*(i+.5)/N-kPi)); all+=sun[std::size_t(i)]/N; }
    const double heat=all*p.dayHours*3600*.35*(1-.6*wet), still=(.5+1.5*snow(p))*g/cp;
    // GIVEN(daily-night): the layer that shares the night's cold is a third of the one the day stirs, and at night the ground lets go of the air, so that over the
    // whole day it holds it half as well as by day; by the wind of the night.
    const double stirred=rho>1e-6 ? std::min(std::sqrt(2*heat/std::max(still*rho*cp,1e-9))/3,column/rho) : 0, holds=stirred*rho*cp;
    const double turb=rho*cp*.004*p.windMps*.5, mends=holds*3*p.windMps/p.radiusM;
    const double steam=611*dmath::exp(17.27*p.meanC/(p.meanC+237.3)), rises=steam*4098/((p.meanC+237.3)*(p.meanC+237.3)), dries=p.meanC>-40 && p.meanC<200 ? std::min(wet*rises/std::max(66*p.airPa/101325,1.),20.) : 0;
    const double sky=std::clamp(.35*std::min(1.,std::sqrt(bar))+.25*std::min(1.,std::sqrt(steam*wet/1700))+.3*p.cloud,0.,.95), glow=4*kSigma*T*T*T*(1-.6*sky);
    const double soil=inertia(p), blend=p.airPa>50 ? .62 : 0;      // blend: how far a body's height is on the way from the ground to the stirred air, by the logarithm of heights
    std::array<double,N> ground{}, air{};
    struct C { double re, im; }; const auto over=[](C x, C y) { const double m=y.re*y.re+y.im*y.im; return C{(x.re*y.re+x.im*y.im)/m,(x.im*y.re-x.re*y.im)/m}; };
    for (int k=1;k<=6;++k) {
        C f{0,0}; for (int i=0;i<N;++i) { const double x=2*kPi*k*(i+.5)/N; f.re+=sun[std::size_t(i)]*dmath::cos(x)*2/N; f.im-=sun[std::size_t(i)]*dmath::sin(x)*2/N; }
        const double W=w*k, deep=p.sea ? 0 : soil*std::sqrt(W/2), mixed=p.sea ? 4.19e6*8*W : 0;      // the sea stirs its top eight metres by day
        const C layer{mends,W*holds}, both{turb+mends,W*holds}, hand=turb>0 ? over(C{turb,0},both) : C{0,0};      // hand: of the ground's warmth, what the layer has
        const C series{turb*(hand.re*layer.re-hand.im*layer.im)/std::max(turb,1e-9),turb*(hand.re*layer.im+hand.im*layer.re)/std::max(turb,1e-9)};
        const C holdsBack{glow+deep+turb*dries+series.re,deep+mixed+series.im}, t=over(f,holdsBack), up{t.re*(1-blend)+blend*(t.re*hand.re-t.im*hand.im),t.im*(1-blend)+blend*(t.re*hand.im+t.im*hand.re)};
        for (int i=0;i<N;++i) { const double x=2*kPi*k*(i+.5)/N, c=dmath::cos(x), s=dmath::sin(x); ground[std::size_t(i)]+=t.re*c-t.im*s; air[std::size_t(i)]+=up.re*c-up.im*s; }
    }
    // No ground gets hotter than what gives back all the light of its noon; without air the linear answer would.
    const double noon=std::max(0.,a+b), most=std::sqrt(std::sqrt(full*noon/kSigma+T*T*T*T*.6*sky))-T; const double top=*std::max_element(ground.begin(),ground.end());
    if (top>most && top>0) { const double less=std::max(most,0.)/top; for (int i=0;i<N;++i) { auto& q=ground[std::size_t(i)]; auto& u=air[std::size_t(i)]; if (q>0) q*=less; if (u>0) u*=less; } }
    const auto [l,h]=std::minmax_element(ground.begin(),ground.end()); o.ground=*h-*l; o.frostC=p.meanC+*l; o.bareC=p.meanC+*h; const auto [c,m]=std::minmax_element(air.begin(),air.end()); o.air=*m-*c; o.coldC=p.meanC+*c; o.warmC=p.meanC+*m; o.coldHour=(double(c-air.begin())+.5)/N; o.warmHour=(double(m-air.begin())+.5)/N;
    // The sun's swing and that of the winds do not know of each other: their squares add.
    const double winds=passes(p), more=(std::sqrt(o.air*o.air+winds*winds)-o.air)/2; o.air+=2*more; o.ground+=2*more; o.coldC-=more; o.frostC-=more; o.warmC+=more; o.bareC+=more; return o;
}

// GIVEN(daily-storm): 9 mm fall from a storm at 15 C, as over the Earth; by how fast its air rises.
inline double storm(double meanC) { return 9*dmath::exp(.0289*std::clamp(meanC-15,-30.,30.)); }
/// Spread of a year's rain over its mean, where that mean is so much.
inline double varies(double rainMm, double meanC, double yearHours=8766) { return std::sqrt(2/std::max(rainMm*yearHours/8766/storm(meanC),.2)); }
struct Rains { double storms=0, varies=0, drought=0; };
/// The rain of a year against that of others. drought: chance that a year brings less than half of the mean.
inline Rains rains(const Place& p, double yearHours=8766) {
    Rains r; if (p.rainMm<=0) { r.drought=1; return r; }
    r.varies=varies(p.rainMm,p.meanC,yearHours); r.storms=2/(r.varies*r.varies);
    // Sizes and numbers of storms by chance give a year close to a gamma law; its foot below one half, by the normal law of cube roots (Wilson & Hilferty).
    const double shape=r.storms/2, z=(dmath::pow(.5,1./3)-1+1/(9*shape))*3*std::sqrt(shape), t=1/(1+.2316419*std::fabs(z)), tail=.3989423*dmath::exp(-z*z/2)*t*(.3193815+t*(-.3565638+t*(1.781478+t*(-1.821256+t*1.330274)))); r.drought=std::clamp(z<0 ? tail : 1-tail,0.,1.); return r;
}
} // namespace aiverse::genesis::daily

#pragma once
// How a planet turns: the length of its day, the lean of its axis, and whether its star has stopped it.
//
//   spin::World w; w.starKg=...; w.semiM=...; w.massKg=...; w.radiusM=...; w.ageGyr=4.5; w.seed=7;
//   const auto s=spin::of(w);                   // s.dayHours, s.tiltDeg, s.state, s.told
//
//   birth      a rocky planet gets its spin from the last few great blows, and they come from all sides: every direction of the
//              axis is as likely, so half of the planets turn backwards and upright axes are rare. How fast is not settled:
//              great blows alone leave 0.7 of the spin that would tear it apart (Kokubo & Genda 2010, ApJ 714, L21), growth
//              out of small bodies leaves days of a hundred hours and more (Miguel & Brunini 2010, MNRAS 406, 1935). Between.
//   THIS IS A DRAW, NOT A PREDICTION. What the blows left is not to be known for one planet; the seed takes one planet out
//   of the spread. `of` always answers the same for the same seed. Numbers that are measured should be used instead.
//   star       slows it: t = w a^6 I Q / (3 G M*^2 k2 R^5) (Gladman et al. 1996), Q = 100, k2 = 0.3, I = 0.33 m R^2
//   shed       a fluid ball turns at 0.58 of the breaking spin at most (Maclaurin). What a blow gave above that flies off into a
//              disc, and half of the disc gathers into a moon (Ida, Canup & Stewart 1997, Nature 389, 353). Over six Earths
//              the blow makes steam, whose drag brings the disc down again (Nakajima et al. 2022, Nat. Commun. 13, 568).
//   moon       a large moon takes spin away and goes farther out; what the planet loses the moon has (exactly conserved)
//   the end    once the star has stopped it: on an eccentric orbit it may stay at three turns in two years, where the
//              pull near the star keeps it (sum of the tidal terms of the orbit, constant Q); air that the sun warms at
//              the ground is pushed on by the star and turns the planet on, forwards or backwards: that is Venus
//              (Leconte et al. 2015, Science 347, 632, with their table of tides by pressure and light); else one side
//              faces the star for good and the axis stands upright.
//
// Not in it: planets that swing each other's axes (Mars wanders between 0 and 60 degrees, Laskar et al. 2004: the draw is
// wider than that), the tides of an ocean raised by the star (three times those of rock on Earth: a sea planet locks sooner).
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace aiverse::genesis::spin {
inline constexpr double kPi=3.14159265358979323846, kG=6.674e-11, kGyr=3.15576e16;
inline constexpr double kEarthKg=5.972e24, kEarthM=6.371e6, kSunKg=1.989e30, kAU=1.495978707e11;
inline constexpr double kSheds=.58;          // of the breaking spin: a fluid ball turns no faster (Maclaurin's limit, w^2 = .449 pi G rho); what is over becomes a disc and its moons
inline constexpr double kInertia=.33, kLove=.3, kQ=100;

enum class State : std::uint8_t { Free, Locked, ThreeTwo, Air };       // Air: air warmed by the star keeps it turning
inline const char* name(State s) { return s==State::Free ? "free" : s==State::Locked ? "locked" : s==State::ThreeTwo ? "three-two" : "air"; }

struct World {
    double starKg=kSunKg, semiM=kAU, eccentricity=0, massKg=kEarthKg, radiusM=kEarthM, ageGyr=4.5;
    bool giant=false;           // mostly gas
    double airPa=0;             // at the ground
    double fluxWm2=1361;        // of the star, at the top of the air
    double lit=.5;              // share of that light which the ground takes up; a deck like that of Venus leaves .026
    double moonKg=-1;           // of its largest moon; 0: none that counts; -1: nobody knows, then what the last blow threw off is taken
    bool sea=true;              // tides of an ocean carry a moon away faster than those of rock
    double bornHours=0, bornTilt=0;     // where the first day is known or asked about; 0: drawn
    std::uint64_t seed=0;
};
struct Spin {
    double bornHours=0, bornTilt=0;      // a turn against the stars, after the last blow
    double turnHours=0, dayHours=24;     // against the stars, and from noon to noon
    double tiltDeg=0;                    // over 90: it turns backwards
    double lockGyr=0;                    // until the star would have stopped it
    double moonKg=0, moonM=0;            // the moon that slowed it, and how far it has gone
    State state=State::Free;
};

namespace detail {
inline std::uint64_t mix(std::uint64_t x) { x=(x^(x>>30))*0xbf58476d1ce4e5b9ull; x=(x^(x>>27))*0x94d049bb133111ebull; return x^(x>>31); }
inline double chance(std::uint64_t seed,std::uint64_t which) { return (double(mix(seed+which*0x9e3779b97f4a7c15ull)>>11)+.5)/9007199254740992.0; }
}
/// A seed out of a name, where a planet has no number of its own.
inline std::uint64_t seedOf(std::string_view name) { std::uint64_t h=1469598103934665603ull; for (const char c:name) h=(h^std::uint8_t(c))*1099511628211ull; return h; }

/// Turns at which its equator would fly off, radians a second.
inline double breaking(const World& w) { return std::sqrt(kG*w.massKg/(w.radiusM*w.radiusM*w.radiusM)); }
inline double inertia(const World& w) { return kInertia*w.massKg*w.radiusM*w.radiusM; }
/// Radians a second that the star takes away every second.
inline double braking(const World& w) {
    const double A3=w.semiM*w.semiM*w.semiM, R=w.radiusM;
    return 3*kG*w.starKg*w.starKg*kLove*R*R*R*R*R/(A3*A3*inertia(w)*kQ);
}
inline double orbital(const World& w) { return std::sqrt(kG*w.starKg/(w.semiM*w.semiM*w.semiM)); }

/// Whether tides hold it at three turns in two years: the terms that push it on there against those that hold it back.
inline bool threeTwo(double e) {
    const double e2=e*e, back=1-2.5*e2+13./16*e2*e2, late=-.5*e+e*e2/16, on1=3.5*e-123./16*e*e2, on2=8.5*e2-115./6*e2*e2, on3=845./48*e*e2;
    return e<.5 && on1*on1+on2*on2+on3*on3>back*back+late*late;       // the series is good to about a half
}
/// Radians a second between its turning and its year where air holds it, 0: air is too weak and it locks.
inline double airTurn(const World& w) {
    if (w.airPa<=0 || w.giant || w.lit<=0) return 0;
    // Their runs: 1180 Pa and 890 Pa at 1 bar under 1366 and 450 W/m2, 4050 and 2960 at 10; the lag falls off at 2.30e-6 .. 7.17e-7 a second. In between by powers.
    // Venus is one of them, 201 Pa at 3.77e-7: under its deck little light comes down, and the tide goes with that light.
    const double bar=std::min(w.airPa/1e5,92.), sun=w.fluxWm2/1366; const bool deck=w.lit<.1;
    const double q=deck ? 201*(w.lit/.026)*(w.fluxWm2/2610)*std::sqrt(bar/92) : 1180*dmath::pow(bar,.53)*dmath::pow(sun,.27);
    const double lag=deck ? 3.77e-7 : 2.30e-6*dmath::pow(bar,-.2)*dmath::pow(sun,.62);
    const double dense=w.massKg/(4./3*kPi*w.radiusM*w.radiusM*w.radiusM);
    const double least=dmath::pow(10*kPi/3,1./6)*dmath::pow(kG*w.starKg*dense*w.radiusM*w.radiusM*kLove/(q*kQ),1./3), r=w.semiM/least, r3=r*r*r;
    return r<=1 ? 0 : lag*(r3+std::sqrt(r3*r3-1));
}

/// Its moon's way out and what that cost: angular momentum is kept.
// GIVEN(spin-sea): k2/Q = .0088, what took our Moon to where it is in 4.5 Gyr (a third of what the seas of today do); by the shape of the seas.
inline double moonAway(const World& w,double moonKg,double gyr) {
    if (moonKg<=0 || gyr<=0) return 0;
    const double R=w.radiusM, R5=R*R*R*R*R, near=3.8*R;
    return dmath::pow(dmath::pow(near,6.5)+6.5*3*(w.sea ? .0088 : kLove/kQ)*(moonKg/w.massKg)*R5*std::sqrt(kG*w.massKg)*gyr*kGyr,2./13);
}

inline Spin of(const World& w) {
    using namespace detail; Spin s; const double most=breaking(w), n=orbital(w); double turn=0;
    if (w.giant) {
        // GIVEN(spin-giants): .13 to .4 of the breaking spin and a lean about 25 degrees wide, by the four giants of the Sun and those measured at other stars (Bryan et al. 2018); by how gas falls in.
        turn=most*.13*dmath::exp(chance(w.seed,1)*dmath::log(.4/.13)); s.bornTilt=std::min(180.,25*std::sqrt(-2*dmath::log(chance(w.seed,2))));
    } else {
        // GIVEN(spin-lot): between .7 of the breaking spin and a turn in 150 hours every power of ten is as likely; by a reckoning of the blows themselves.
        // A share of 0.7 is a root mean square of runs that let nothing fly off; what is over kSheds does.
        const double over=.7*dmath::exp(chance(w.seed,1)*dmath::log(2*kPi/(150*3600.)/(.7*most))); turn=most*std::min(kSheds,over);
        const double up=(chance(w.seed,3)<.5 ? 1 : -1)*chance(w.seed,2); s.bornTilt=180/kPi*dmath::atan2(std::sqrt(1-up*up),up);      // the cosine is drawn, not the angle
        if (w.moonKg<0 && over>kSheds && w.massKg<6*kEarthKg) s.moonKg=.5*inertia(w)*most*(over-kSheds)/std::sqrt(kG*w.massKg*3*w.radiusM);
    }
    if (w.moonKg>=0) s.moonKg=w.moonKg;
    if (w.bornHours>0) { turn=2*kPi/(w.bornHours*3600); s.bornTilt=w.bornTilt; }
    s.bornHours=2*kPi/turn/3600; s.tiltDeg=s.bornTilt; const double brake=braking(w); s.lockGyr=turn/brake/kGyr;
    if (s.moonKg>0) {
        const double root=std::sqrt(kG*w.massKg), had=inertia(w)*turn+s.moonKg*root*std::sqrt(3.8*w.radiusM); s.moonM=moonAway(w,s.moonKg,w.ageGyr);
        // It stops going where a month is a day.
        const auto left=[&](double a) { return (had-s.moonKg*root*std::sqrt(a))/inertia(w); }; const auto month=[&](double a) { return root/(a*std::sqrt(a)); };
        if (left(s.moonM)<month(s.moonM)) { double lo=3.8*w.radiusM, hi=s.moonM; for (int i=0;i<60;++i) { const double m=(lo+hi)/2; (left(m)<month(m) ? hi : lo)=m; } s.moonM=lo; }
        turn=std::max(left(s.moonM),month(s.moonM));
    }
    const bool backwards=s.tiltDeg>90; const double held=airTurn(w), end=n+held, can=brake*w.ageGyr*kGyr;      // the star, or the air it warms, draws it to `end`, at most so far in its age
    if (std::fabs(turn-end)<=can) {
        if (!w.giant && threeTwo(w.eccentricity)) { s.state=State::ThreeTwo; s.tiltDeg=0; s.turnHours=2*kPi/(1.5*n)/3600; s.dayHours=2*kPi/(.5*n)/3600; return s; }
        if (held>0) { s.state=State::Air; const double t=backwards ? n-held : n+held; s.tiltDeg=t<0 ? 180 : 0; s.turnHours=2*kPi/std::max(std::fabs(t),1e-12)/3600; s.dayHours=2*kPi/held/3600; return s; }
        s.state=State::Locked; s.tiltDeg=0; s.turnHours=s.dayHours=2*kPi/n/3600; return s;
    }
    const double now=turn>end ? turn-can : turn;
    s.turnHours=2*kPi/now/3600; s.dayHours=2*kPi/std::max(backwards ? now+n : now-n,1e-12)/3600; return s;
}
} // namespace aiverse::genesis::spin

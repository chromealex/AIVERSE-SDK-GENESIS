#pragma once
// GENESIS, the current, the storm and the tide of a sea, out of its planet: wind by the light and the air (BodyPlan.h), waves' fetch by the spin, tides by the moons and the star, the shelf by its depth. Nothing here is set by hand for one planet; what is guessed stands in SeaSky, measured on the Earth.
//
//   SeaPlace at; at.gravity=8.9; at.radiusKm=5989; at.dayHours=22; at.pulls={{7.3e22,384400,27.3,.055},star(1,1,365)};
//   const auto w=seaWeather(at);      // w.current m/s, w.windM m/s of the storm, w.fetchKm, w.tideM between low and high water
//
// Sources: docs/reef-town.md. Not here: resonance of a real basin, straits, the great ocean currents, which side of the sea one lives on.
#include "BodyPlan.h"
#include <vector>

namespace aiverse::genesis {
/// One that raises tides: kilograms, kilometres off, days in which it comes round, how long its orbit is drawn out.
struct Pull { double kg=0, km=1, days=1, ecc=0; };
inline Pull star(double suns, double au, double days, double ecc=0) { return {1.989e30*suns,1.496e8*au,days,ecc}; }
/// A moon by its radius, at the density the orbits of the project take.
inline Pull moon(double radiusKm, double km, double days, double ecc=0) { return {4./3*3.14159265358979*radiusKm*radiusKm*radiusKm*1e9*3000,km,days,ecc}; }

struct SeaPlace { double gravity=9.81, radiusKm=6371, dayHours=24, warmC=20, airPa=101325, light=1, oceanM=3700, deepM=20; bool locked=false; std::vector<Pull> pulls; };      // deepM: of the shoal; oceanM: of the open sea
struct SeaWeather { double current=0, windM=0, fetchKm=0, tideM=0, mean=0, drift=0, stream=0; bool cyclone=false; };      // mean: the wind of common days; drift, stream: the current by the wind and by the tide

// GIVEN(sea-sky): the seas of the Earth. windM: mean over the open sea; storm: the wind that comes once in decades, against the mean; fetchKm: of a storm at our spin; shelfKm: how wide the shallows are; yields: what the ground leaves of a tide; air, bed: drag of the wind on the water and of the water on its bed; half: of the wind a cyclone could have, what blows over its fetch, eyeKm; spin: the longest day, hours, that still turns one up.
struct SeaSky { double windM=6.6, storm=3.8, fetchKm=300, shelfKm=75, yields=.69, air=1.3e-3, bed=2.5e-3, half=.5, eyeKm=100, spin=240, warmC=26.5; };
inline constexpr SeaSky kSeaSky{};

inline SeaWeather seaWeather(const SeaPlace& p) {
    const auto& k=kSeaSky; constexpr double pi=3.14159265358979, G=6.674e-11; const double g=std::max(.1,p.gravity), h=std::clamp(p.deepM,3.,200.), R=p.radiusKm*1000, dense=1.22*p.airPa/101325*288/(273+p.warmC); SeaWeather o;
    bodyplan::Environment e; e.gravity_mg=std::llround(g/9.81*1000); e.pressure_Pa=std::llround(p.airPa); e.temperature_C=std::llround(p.warmC); e.light_permille=std::llround(p.light*1000); e.day_hours=std::llround(p.dayHours); e.locked=p.locked; e.wind_permille=0; o.mean=k.windM*double(bodyplan::surfaceWind(e,std::llround(dense/1.22*1000)))/1000;
    // The storm: that of the fronts, wider the slower the planet turns, or over warm water a cyclone, as strong as the heat of the vapour lets it be (Emanuel). Whose waves are higher counts: they go with U*sqrt(fetch).
    o.windM=k.storm*o.mean; o.fetchKm=std::min(k.fetchKm*std::sqrt((273+p.warmC)/288)*p.dayHours/24,std::min(1200.,p.radiusKm*.2));
    if (p.warmC>=k.warmC && p.dayHours<=k.spin && !p.locked) { const double vapour=.622*611*dmath::exp(17.6*p.warmC/(p.warmC+243))/p.airPa, U=k.half*std::sqrt(.5*.9*.25*2.5e6*vapour); if (U*std::sqrt(k.eyeKm)>o.windM*std::sqrt(o.fetchKm)) { o.windM=U; o.fetchKm=k.eyeKm; o.cyclone=true; } }
    // The wind drags the water along the shore until the bed holds it back as hard; two thirds of the wind blows along it.
    o.drift=o.mean*std::sqrt(dense*k.air/(1025*k.bed))*2/pi;
    // A tide: the pull across the planet, raised where the water grows shallow (Green), but only as far as the wave is short enough to feel the shelf. One that hangs still in the sky raises none, save as it comes nearer and goes off.
    double range2=0, stream2=0; const double shoal=dmath::pow(std::max(1.,p.oceanM/h),.25), c=std::sqrt(g*h);
    for (const auto& q:p.pulls) { const double d=q.km*1000, rise=1.5*G*q.kg*R*R/(d*d*d)/g*k.yields, day=p.dayHours/24, turn=std::fabs(1/day-1/q.days); const bool still=p.locked || turn*q.days<.02; const double T=still ? q.days*86400 : 43200/turn, size=still ? 3*q.ecc*rise : rise, feels=std::min(1.,2*pi/T*k.shelfKm*1000/c), range=size*(1+(shoal-1)*feels), u=range/2*std::sqrt(g/h)*feels*2/pi; range2+=range*range; stream2+=u*u; }
    o.tideM=std::min(std::sqrt(range2),h*.5); o.stream=std::sqrt(stream2); o.current=std::clamp(std::hypot(o.drift,o.stream),.005,1.5); return o;
}
} // namespace aiverse::genesis

#pragma once
// GENESIS: how wet things are out of doors: rain, dew, fog and frost come to them, sun, wind and dry air take the water away. docs/weather.md, "Роса, капли и высыхание".
//   wet::Air a{airC,dewC,windMps,rainMmh,fogG,sunWm2,cover,groundC};
//   wet::Film f; wet::step(f,wet::kLeaf,a,hours);       // f.water, f.rime: millimetres of water and of white frost on the thing
//   wet::covers(f.water)        share of it under water, 0..1
// One balance of warmth does all of it (Penman 1948; Monteith & Unsworth, Principles of Environmental Physics): a thing takes the light of the star and of the sky, gives
// its own, trades warmth with the air by the wind and with what it lies on. Vapour goes from it or to it by the same wind. A thin leaf under a clear sky is colder than the
// air at night, so dew comes to it first; a rock keeps the day's warmth and stays dry; an animal is too warm for dew.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::wet {
struct Air { double airC=15, dewC=5, windMps=2, rainMmh=0, fogG=0, sunWm2=0, cover=0, groundC=15, airPa=101325, molar=.02897; };      // windMps: ten metres up; fogG: water of a fog, g/m3; sunWm2: on level ground; cover: share of the sky under cloud; groundC: of the ground below
/// holdsMm: more runs off. wideM: across the wind. drinks: share of the star's light it takes. tied: W/m2 for a degree between it and what it lies on, `own`: that is at such a warmth, C, instead of the ground's.
struct Thing { double holdsMm=.2, wideM=.03, drinks=.5, tied=0, own=-300; };
inline constexpr Thing kLeaf{.2,.03,.5,0}, kRoof{.35,.5,.65,2.5}, kStone{.3,.3,.65,22}, kSoil{1.2,1,.75,30}, kHair{.5,.05,.7,4,30};      // hair: a coat lets through some 4 W/m2 a degree at its tips
struct Film { double water=0, rime=0; };
struct Trade { double mmh=0, thingC=0; };      // mmh: water that goes off it while it is wet; below 0: that comes as dew or frost

inline double steam(double C) { return C<0 ? 611*dmath::exp(22.46*C/(C+272.62)) : 611*dmath::exp(17.27*C/(C+237.3)); }
/// 0..1 of it is under drops or a film.
inline double covers(double mm) { return mm<=0 ? 0 : 1-dmath::exp(-mm/.05); }

inline Trade trade(const Thing& t, const Air& a) {
    constexpr double sigma=5.670374419e-8, latent=2.45e6; const double T=a.airC+273.15, e=std::min(steam(a.dewC),steam(a.airC)), D=steam(a.airC)-e, slope=(steam(a.airC+.5)-steam(a.airC-.5));
    // Near the ground and among leaves the wind is a third of that ten metres up; still air carries warmth by its own rising.
    const double h=std::max(5.5*std::sqrt(.35*std::max(a.windMps,0.)/t.wideM),3.)*std::sqrt(a.airPa/101325), glow=4*sigma*T*T*T;
    // A clear sky sends back less than the air at our height, the less the drier it is (Brutsaert 1975); clouds send as much.
    const double sky=std::min(1.24*dmath::pow(std::max(e,1.)/100/T,1./7),1.), shines=(sky+(1-sky)*a.cover-1)*sigma*T*T*T*T, below=t.own>-273 ? t.own : a.groundC;
    const double Q=t.drinks*a.sunWm2+.8*shines+t.tied*(below-a.airC), gamma=a.airPa*(3.5*8.314/a.molar)*a.molar/(latent*.018), x=(Q-h*D/gamma)/(h+glow+t.tied+h*slope/gamma);
    return {h/gamma*(D+slope*x)/latent*3600,a.airC+x};
}
/// So many hours go by. The step is cut so that no film dries or grows past its end in one.
inline void step(Film& f, const Thing& t, const Air& a, double hours) {
    for (int n=0;hours>1e-9 && n<64;++n) {
        const auto d=trade(t,a); const bool frost=d.thingC<0; const double dt=n<63 ? std::min(hours,.25) : hours; hours-=dt;
        // Drops take only a share of what a wet face would lose (Deardorff 1978); fog settles by a twentieth of the wind.
        const double all=f.water+f.rime, comes=(std::max(a.rainMmh,0.)+(d.mmh<0 ? -d.mmh : 0)+a.fogG*.05*std::max(a.windMps,.2)*3.6)*dt, goes=std::min(d.mmh>0 ? d.mmh*dmath::pow(std::min(all/t.holdsMm,1.),2./3)*dt : 0,all);
        if (all>0) { const double k=1-goes/all; f.water*=k; f.rime*=k; }
        if (frost) { f.rime+=comes*(a.airC<1 ? 1 : 0)+f.water; f.water=a.airC<1 ? 0 : comes; } else { const double melts=std::min(f.rime,std::max(d.thingC,.3)*4*dt); f.rime-=melts; f.water+=comes+melts; }
        f.water=std::min(f.water,t.holdsMm); f.rime=std::min(f.rime,.6);
        if (f.water<1e-5) f.water=0; if (f.rime<1e-5) f.rime=0;
    }
}
} // namespace aiverse::genesis::wet

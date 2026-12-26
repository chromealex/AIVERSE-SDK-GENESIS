#pragma once
// Day against night at one place, and how reliable its rain is. Months, belts of rain and the year's warmth are in Biome.h; this is what
// happens inside a day and from one year to the next.
//
//   daily::Place p; p.latDeg=30; p.meanC=25; p.rainMm=60; p.cloud=.15; p.dayHours=24;
//   const auto d=daily::swing(p);       // d.air: K from the coldest to the warmest of the day, at the height of a body; d.ground; d.coldC, d.warmC
//   const auto r=daily::rains(p);       // r.varies: spread from year to year over the mean; r.drought: chance of a year with less than half of it
//
//   sun        by the hour, from the latitude and where the sun stands; clouds and thick air take their share
//   ground     warms and cools through its own depth, under a skin of plants or snow. The inertia of grains comes from the gas between
//              them (60 in a vacuum, 250 on Mars, 600 of a dry soil here) and from water (2000)
//   radiation  sigma T^4 up, and down what vapour and clouds send back
//   air        nine layers up to two kilometres, stirred by the wind that the turning of the planet and the rubbing of the ground make
//              (Blackadar 1962, Louis 1979). By day the warm ground stirs them deeper; at night the cold ground stills the wind over
//              it, the air near it is cut off and cools by itself: that is why a clear night over snow is so cold
//   snow       is white and lets hardly any warmth into the ground
//   winds      bring warmer and colder air from elsewhere, from the poles and from a sea near by: all there is of day and night where
//              the sun does not rise
//   water      what is wet spends the same turbulence on evaporation: s/gamma times as much as on warmth, held back by leaves
//   All of it goes round in small steps until one day is like the next.
//   rain       comes in storms. n storms a year, each of a random size, give a year that varies by sqrt(2/n) (Eagleson 1978). A storm drops
//              what stands in the air above it a few times over, and that doubles every 12 degrees.
//
// Compared with stations in tests/Turning.cpp. Not in it: sea breezes, fog, valleys that fill with cold air, months when the sky is now clear and now closed, El Nino.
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
    double seaKm=-1, seaC=0;             // how far the open sea is and how warm its air, that time of the year; -1: too far, or nobody has said
    double white=-1, snowKg=60, dense=280;      // share of the ground under snow, -1: by the mean warmth alone; how much of it lies on a square metre and how dense it is, kg (biome::PlaceYear has all three)
    bool sea=false, locked=false, dust=false;      // dust: the ground is settled dust, as the winds of a dry world leave it over wide plains
};
struct Swing { double air=0, ground=0, coldC=0, warmC=0, coldHour=0, warmHour=0, frostC=0, bareC=0, soilC=0; };      // hours: share of the day after midnight; frostC, bareC: the ground itself at its coldest and warmest, soilC: its mean

/// 0..1: how much of what the sun could dry up falls as rain (Budyko's curve).
inline double wetness(const Place& p) {
    if (p.sea) return 1;
    if (p.rainMm<=0) return 0;
    const double dries=1450*std::max(.05,p.flux)*(1-.6*p.cloud)/.7*std::clamp((p.meanC+12)/27,.05,1.6), r=dries/p.rainMm; return 1/std::sqrt(1+r*r);
}
/// 0..1: whether snow lies.
inline double snow(const Place& p) { return p.white>=0 ? p.white : p.sea || p.rainMm<=0 || p.airPa<600 ? 0 : std::clamp(-p.meanC/4,0.,1.); }
/// How wide the whirls are that carry warmth to and from the poles, m: as wide as air can sink and rise over while the planet turns a radian (Rossby's radius, N H / 2 w sin(latitude)), at most a quarter of its radius.
inline double reach(const Place& p) {
    const double T=std::max(30.,p.meanC+273.15), g=9.80665*std::max(.02,p.gravityG), cp=3.5*8.314/p.molar, spin=4*kPi/(p.dayHours*3600)*std::fabs(dmath::sin(p.latDeg*kPi/180));
    return std::min(std::sqrt(.35*g*g/(cp*T))*8.314*T/(p.molar*g)/std::max(spin,1e-12),.25*p.radiusM);
}
/// K that the days of a month stray from its mean, for the whirls carry the air of other latitudes over their width.
inline double strays(const Place& p) { return p.sea || p.locked || p.airPa<600 ? 0 : std::max(p.slopeK,0.)*reach(p)/(p.radiusM*kPi/180); }
/// K from the coldest to the warmest hour that a day of changing winds brings, without any sun. The whirls mix warm and cold over their width, and pass over with the wind aloft. Where a sea lies
/// within their reach, now its air is there and now that of the land: as often as a bell of that width reaches so far.
inline double passes(const Place& p) {
    if (p.sea || p.locked || p.airPa<600) return 0;
    const double wide=reach(p), ns=strays(p), x=p.seaKm*1000/wide, often=p.seaKm>=0 && x<6 ? .5*dmath::exp(-.717*x-.416*x*x) : 0, coast=(p.seaC-p.meanC)*std::sqrt(often*(1-often));
    return 2*std::sqrt(2.)*std::sqrt(ns*ns+coast*coast)*(1-dmath::exp(-3*p.windMps*p.dayHours*3600/(kPi*wide)));      // a wave of that spread, seen for as long as a day lasts
}
/// J/(m2 K sqrt(s)) of the ground.
// GIVEN(daily-dust): settled dust holds 60 (less than 75 on Mars: Putzig & Mellon, LPSC 2007, 2184); replaced by the size of the grains that the wind of the place can lift.
inline double inertia(const Place& p) { if (p.dust) return 60; const double dry=60+560*p.airPa/(p.airPa+1200); const double bare=dry+(2050-dry)*wetness(p)*(p.airPa>600 ? 1 : 0); return bare+(std::sqrt(2.22*dmath::pow(p.dense/917,1.88)*p.dense*2100)-bare)*snow(p); }      // snow leads warmth by how dense it is (Yen 1981)

/// N: steps of a day; the answer must not hang on it, which tests/Turning.cpp asks.
/// What the air near the ground does hour by hour on a day of the mean; the first hour begins at midnight.
struct Hour { double airC=0, skinC=0, windMps=0, stirredM=0; };      // at two metres, of the ground itself, at ten metres; how high air goes that the ground has warmed, 0: the ground is the colder one
using Course=std::array<Hour,24>;

inline Swing oneSwing(const Place& p, int N, Course* told24=nullptr) {
    if (told24) { const double up=p.locked ? std::max(0.,dmath::sin(p.latDeg*kPi/180)) : 0; told24->fill({p.meanC,p.meanC+4*up,p.windMps,1800*std::min(1.,2*up)}); }      // under a star that stands still (latDeg: its height there) the ground lifts the air for ever
    Swing o; o.coldC=o.warmC=o.frostC=o.bareC=o.soilC=p.meanC;
    if (p.locked || p.dayHours<=0) return o;
    constexpr int L=9, days=14, told=4; static constexpr double z[L]{2,6,15,35,80,180,400,900,1800};      // middle of the layers, m; days until it goes round alike, the last ones count
    const bool airy=p.airPa>50; const double T=std::max(30.,p.meanC+273.15), w=2*kPi/(p.dayHours*3600), g=9.80665*std::max(.02,p.gravityG), cp=3.5*8.314/p.molar, rho=p.airPa*p.molar/(8.314*T), bar=p.airPa/g/10330;
    const double rad=kPi/180, a=dmath::sin(p.latDeg*rad)*dmath::sin(p.leanDeg*rad), b=dmath::cos(p.latDeg*rad)*dmath::cos(p.leanDeg*rad), wet=wetness(p), white=snow(p);
    // GIVEN(daily-snow): snow gives back seven tenths of the light; woods that stand out of it would make that less; by the plants of the place.
    const double full=kSun*p.flux*(1-.6*p.cloud)*dmath::exp(-.2*std::sqrt(bar))*(p.sea ? .94 : (.72+.1*wet)*(1-white)+.3*white);
    // What the sky sends down of what the ground sends up: clear air by its vapour (Brutsaert 1975), clouds close seven tenths of the rest.
    const double steam=611*dmath::exp(17.27*p.meanC/(p.meanC+237.3)), rises=steam*4098/((p.meanC+237.3)*(p.meanC+237.3)), vapour=steam*(.3+.6*wet);
    const double clear=std::min(1.,std::sqrt(bar))*std::min(.95,1.24*dmath::exp(dmath::log(std::max(vapour/100,.02)/T)/7)), sky=(clear+(1-clear)*.7*p.cloud)*kSigma*T*T*T*T;
    const double dries=p.meanC>-40 && p.meanC<200 ? std::min(wet*rises/std::max(66*p.airPa/101325,1.),20.) : 0;
    const double soil=inertia(p)/std::sqrt(2*w)+(p.sea ? 4.19e6*8 : 0), dt=p.dayHours*3600/N;      // ground as one body that a day warms, over a deep one of the mean of the day (Bhumralkar 1975); the sea stirs its top eight metres
    // GIVEN(daily-skin): W/(m2 K) from the outermost skin into the ground, 15 bare, 10 under plants, 7 through snow, and leaves hold water back by 70 s/m, as in the forecasts of ECMWF and in FAO's rule for grass; by the plants of the place.
    const double skin=p.sea || !airy ? 1e6 : (15-5*wet)*(1-white)+7*white, leaves=p.sea ? 0 : 70;
    const double turns=2*w*std::fabs(dmath::sin(p.latDeg*rad)), aloft=2*p.windMps, lapse=.5*g/cp, fresh=dt*3*p.windMps/reach(p);      // the wind over the rubbing of the ground is twice that near it; fresh: share of the air that a step brings from elsewhere
    const double mixes=std::clamp(.00027*aloft/std::max(turns,3e-5),20.,300.), spin=dmath::sin(turns*dt), keeps=dmath::cos(turns*dt), rough=.4/(dmath::log(z[0])+(4.34*(1-wet)+2.3*wet)*(1-white)+6.65*white);      // logarithms of how rough it is: 13 mm bare, a tenth of a metre under plants, 1.3 mm snow (as in the forecasts of ECMWF)
    std::array<double,L> warm{}, u{}, v{}, hold{}, rubs{}, len{}, thick{}, c{}, d{};
    for (int i=0;i<L;++i) { const auto n=std::size_t(i); const double under=i ? z[i-1] : 0, over=i<L-1 ? z[i+1] : 2*z[i], mid=std::sqrt(under*z[i]); warm[n]=lapse*z[i]; u[n]=aloft*std::min(1.,.3+.1*i); thick[n]=(over-(i ? under : -z[0]))/2; len[n]=.4*mid/(1+.4*mid/mixes); }
    const auto stir=[&](std::array<double,L>& x, double ground, double brings, double base) {      // what is stirred between the layers and the ground, solved for the end of the step
        for (int i=0;i<L;++i) { const auto n=std::size_t(i); const double m=dt/thick[n], down=m*hold[n], up=i<L-1 ? m*hold[n+1] : 0; double all=1+down+up+brings, has=x[n]+brings*(base+lapse*z[i]); if (!i) has+=down*ground; else { all+=down*c[n-1]; has+=down*d[n-1]; } c[n]=-up/all; d[n]=has/all; }
        for (int i=L-1;i>=0;--i) { const auto n=std::size_t(i); x[n]=d[n]-(i<L-1 ? c[n]*x[n+1] : 0); } };
    const double melts=std::max(-p.meanC,0.);      // snow gets no warmer than its melting: the rest of the noon goes into water
    // What melts at noon stays between the grains, as much as they hold (Anderson 1976, as in the forecasts of ECMWF), and gives its warmth back when it freezes at night.
    const double holds=p.snowKg*(.03+.07*std::max(0.,1-p.dense/200))*3.34e5*white; double water=0;      // J/m2
    double skinK=0, groundK=0, deepK=0, comes=0;      // all against the mean
    for (int day=0;day<days;++day) {
        double mean=0, below=0, skins=0, cold=1e9, hot=-1e9, frost=1e9, bare=-1e9; int coldAt=0, hotAt=0;
        for (int i=0;i<N;++i) {
            // How strongly wind stirs, and how a cold ground stills it (Louis 1979; Blackadar 1962): it stops where the pull of the layers outweighs the shear.
            if (airy) for (int k=0;k<L;++k) {
                const auto n=std::size_t(k); const double du=k ? u[n]-u[n-1] : u[0], dv=k ? v[n]-v[n-1] : v[0], shear=std::max(du*du+dv*dv,.01), gap=z[k]-(k ? z[k-1] : 0), rich=g/T*(warm[n]-(k ? warm[n-1] : skinK))*gap/shear;
                const double plain=std::sqrt(shear)*(k ? len[n]*len[n]/(gap*gap) : rough*rough), root=std::sqrt(1+5*std::max(rich,0.));
                hold[n]=(hold[n]+plain*(rich<=0 ? std::sqrt(1-16*rich) : 1/(1+15*rich*root)))/2; rubs[n]=(rubs[n]+plain*(rich<=0 ? std::sqrt(1-16*rich) : 1/(1+10*rich/root)))/2;
            }
            const double sun=full*std::max(0.,a+b*dmath::cos(2*kPi*(i+.5)/N-kPi));
            const double wets=skinK>warm[0] ? 1+dries/(1+leaves*hold[0]) : 1, gives=airy ? rho*cp*hold[0]*wets : 0, at=std::max(T+skinK,20.), glow=4*kSigma*at*at*at, lost=kSigma*at*at*at*at-glow*skinK;
            const double body=soil/dt+soil*w, had=soil/dt*groundK+soil*w*deepK, through=skin*body/(skin+body);
            skinK=(sun+sky-lost+gives*warm[0]+through*had/body)/(glow+gives+through); if (white>0) { const double turnsTo=(glow+gives+through)*dt*white, over=(skinK-melts)*turnsTo; if (over>0) { skinK+=(melts-skinK)*white; water=std::min(water+over,holds); } else if (water>0) { const double back=std::min(water,-over); water-=back; skinK+=back/turnsTo*white; } } groundK=(skin*skinK+had)/(skin+body);
            if (airy) {
                stir(warm,skinK,fresh,comes);
                for (int k=0;k<L;++k) { const auto n=std::size_t(k); const double x=u[n]-aloft, y=v[n]; u[n]=aloft+x*keeps+y*spin; v[n]=y*keeps-x*spin; }
                const auto still=[&](std::array<double,L>& x) { for (int k=0;k<L;++k) { const auto n=std::size_t(k); const double m=dt/thick[n], down=m*rubs[n], up=k<L-1 ? m*rubs[n+1] : 0; const double all=1+down+up+(k ? down*c[n-1] : 0); c[n]=-up/all; d[n]=(x[n]+(k ? down*d[n-1] : 0))/all; } for (int k=L-1;k>=0;--k) { const auto n=std::size_t(k); x[n]=d[n]-(k<L-1 ? c[n]*x[n+1] : 0); } };
                still(u); still(v); u[L-1]=aloft; v[L-1]=0;
            }
            if (told24 && day==days-1) {      // comes: the winds have brought the mean to that of the place
                auto& h=(*told24)[std::size_t(i*24/N)]; if (i==0 || (i-1)*24/N!=i*24/N) h={}; const double k=24./N; int up=0; if (skinK>warm[0]+.3) while (up<L && warm[std::size_t(up)]<skinK) ++up;
                const auto speed=[&](std::size_t n) { return std::sqrt(u[n]*u[n]+v[n]*v[n]); };
                h.airC+=k*(p.meanC+(airy ? warm[0] : skinK)); h.skinC+=k*(p.meanC+skinK); h.windMps+=airy ? k*(.44*speed(1)+.56*speed(2)) : 0; h.stirredM+=airy && up>0 ? k*z[up-1] : 0;
            }
            const double here=airy ? warm[0] : skinK; mean+=here/N; below+=groundK/N; skins+=skinK/N; if (here<cold) { cold=here; coldAt=i; } if (here>hot) { hot=here; hotAt=i; } frost=std::min(frost,skinK); bare=std::max(bare,skinK);
        }
        deepK=below; comes-=mean;      // the winds bring what keeps the place as warm as it is known to be
        if (day>=days-told) { o.air+=(hot-cold)/told; o.ground+=(bare-frost)/told; o.coldC+=(cold-mean)/told; o.warmC+=(hot-mean)/told; const double off=airy ? mean : skins; o.frostC+=(frost-off)/told; o.soilC+=(skins-off)/told; o.bareC+=(bare-off)/told; o.coldHour=(coldAt+.5)/N; o.warmHour=(hotAt+.5)/N; }
    }
    // The sun's swing and that of the winds do not know of each other: their squares add.
    const double winds=passes(p), more=(std::sqrt(o.air*o.air+winds*winds)-o.air)/2; o.air+=2*more; o.ground+=2*more; o.coldC-=more; o.frostC-=more; o.warmC+=more; o.bareC+=more; return o;
}

inline Swing swing(const Place& p, int N=144) {
    // Snow melts on the warm days of a month whose mean is a frost, and a day that melts is evener: two days, as far off the mean as days stray, stand for all.
    const double white=snow(p), off=strays(p); if (white<=0 || off<=0 || p.meanC+2*off<0) return oneSwing(p,N);
    auto warm=p, cold=p; warm.white=cold.white=white; warm.meanC+=off; cold.meanC-=off; auto o=oneSwing(warm,N); const auto c=oneSwing(cold,N);
    o.air=(o.air+c.air)/2; o.ground=(o.ground+c.ground)/2; o.coldC=(o.coldC+c.coldC)/2; o.warmC=(o.warmC+c.warmC)/2; o.frostC=(o.frostC+c.frostC)/2; o.bareC=(o.bareC+c.bareC)/2; o.soilC=(o.soilC+c.soilC)/2; return o;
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

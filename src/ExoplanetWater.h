#pragma once
// Is there water on this planet, and which measurement would tell? The signs
// an observer can go after, each with what it can and cannot say (docs/water.md):
//
//   density   radius against mass on the composition curves of Zeng et al. (2016,
//             Table 2: iron, silicate rock, 25, 50 and 100 % water). Lighter
//             than rock without any iron: the planet needs water or a gas
//             envelope. Heavier: no water is needed, which does not mean there
//             is none: an ocean like Earth's changes the radius by ~0.01 %.
//   dayside   the heat of the day side in the secondary eclipse, as a bare rock
//             and under airs, in JWST's 15 um filter (MIRI F1500W): the
//             redistribution of Koll (2022) and this model's own column. A hot
//             day side means no thick air, so no sea; a cool one is needed for
//             water but bright rock gives it too.
//   vapour    the band water adds to a transit is computed in ExoplanetForecast.h
//             and joined in the reply (ExoplanetReply.h).
//   spots     cool spots on the star hold water vapour themselves: the false
//             signal they add to a transit (Rackham et al. 2018), against the
//             size of an atmosphere's own signal.
//
// None of them sees a sea. Doubles with DetMath only: same bits everywhere.
#include "DetMath.h"
#include "Exoplanet.h"
#include "ExoplanetUncertainty.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::exoplanet::water {
namespace ref {
inline constexpr const char* zeng16="Zeng, Sasselov & Jacobsen 2016, ApJ 819, 127: mass-radius of iron, rock and water planets (Table 2)";
inline constexpr const char* koll22="Koll 2022, ApJ 924, 134: day-night heat redistribution on locked rocky planets";
inline constexpr const char* connors25="Connors et al. 2025, ApJL (arXiv:2507.02052): uniform reanalysis of JWST 15 um eclipses, measured stellar fluxes";
inline constexpr const char* rackham18="Rackham, Apai & Giampapa 2018, ApJ 853, 122: the transit light source effect, spots of M dwarfs";
}
inline double cube(double x) { return x*x*x; }

// ---- density -----------------------------------------------------------------
// Zeng et al. (2016) Table 2: radii (Earth's) at 0.125 .. 32 Earth masses, a
// factor 2 apart. Iron shares 0 (rock), 20, 25, 30, 50, 100 %; water 0, 25, 50, 100 %.
inline constexpr int masses=9;
inline constexpr double ironShare[6]={0,0.20,0.25,0.30,0.50,1};
inline constexpr double ironR[6][masses]={
    {0.580,0.711,0.872,1.067,1.30,1.57,1.88,2.22,2.58},
    {0.558,0.685,0.840,1.026,1.25,1.50,1.79,2.11,2.45},
    {0.553,0.679,0.832,1.016,1.23,1.49,1.77,2.08,2.42},
    {0.547,0.672,0.823,1.005,1.22,1.47,1.75,2.06,2.38},
    {0.523,0.645,0.789,0.961,1.164,1.40,1.66,1.94,2.25},
    {0.445,0.550,0.676,0.823,0.990,1.176,1.38,1.59,1.82}};
inline constexpr double waterShare[4]={0,0.25,0.50,1};
inline constexpr double waterR[4][masses]={
    {0.580,0.711,0.872,1.067,1.30,1.57,1.88,2.22,2.58},
    {0.649,0.793,0.969,1.182,1.44,1.74,2.07,2.45,2.85},
    {0.697,0.851,1.039,1.270,1.54,1.85,2.21,2.61,3.04},
    {0.776,0.952,1.163,1.410,1.71,2.05,2.45,2.90,3.36}};
inline constexpr double earthIron=0.325;       // Earth's core share of its mass
inline constexpr double earthOcean=2.3e-4;     // Earth's oceans over its mass

// One composition's radius at a mass: linear in log R over log M, the end
// slopes carried on outside the table.
template<std::size_t N>
inline double curve(const double (&t)[N][masses],const double (&shares)[N],double share,double mass) {
    const double x=dmath::log(mass)/0.69314718055994531+3;
    const int i=std::clamp(int(std::floor(x)),0,masses-2);
    std::size_t k=0;
    while (k+2<N && share>shares[k+1]) ++k;
    const double w=std::clamp((share-shares[k])/(shares[k+1]-shares[k]),0.0,1.0);
    auto at=[&](std::size_t row) { const double a=dmath::log(t[row][i]); return dmath::exp(a+(x-i)*(dmath::log(t[row][i+1])-a)); };
    return at(k)+w*(at(k+1)-at(k));
}
// Radius of a planet with `iron` of its solid part iron and `water` of its
// mass water. The table's water planets have rock below; an iron core takes
// away the volume it takes from a dry planet, in proportion to the solid part
// (an assumption; exact where either share is 0).
inline double radius(double mass,double iron,double water) {
    const double rock=curve(ironR,ironShare,0,mass), core=curve(ironR,ironShare,iron,mass);
    return std::cbrt(cube(curve(waterR,waterShare,water,mass))-(1-water)*(cube(rock)-cube(core)));
}
// The mass at which this composition has the radius (radius grows with mass).
inline double massAt(double r,double iron,double water) {
    double lo=0.01, hi=200;
    for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); if (radius(m,iron,water)<r) lo=m; else hi=m; }
    return std::sqrt(lo*hi);
}
// The water share that explains mass and radius over a solid part with this
// iron: 0 when none is needed, 1 when even pure water is too dense.
inline double shareAt(double mass,double r,double iron) {
    if (r<=radius(mass,iron,0)) return 0;
    if (r>=radius(mass,iron,1)) return 1;
    double lo=0, hi=1;
    for (int i=0;i<40;++i) { const double w=(lo+hi)/2; if (radius(mass,iron,w)<r) lo=w; else hi=w; }
    return (lo+hi)/2;
}
// Semi-amplitude of the star's wobble (m/s) for m sin i = mass.
inline double wobble(double mass,double starMass,double days,double e) {
    return 28.4329*(mass/317.83)*dmath::pow(starMass,-2.0/3)*dmath::pow(days/365.25,-1.0/3)/std::sqrt(1-e*e);
}

struct Density {
    bool ok=false, massMeasured=false, radiusMeasured=false;
    double mass=0, radius=0;
    // Masses that decide, at the measured radius (low, high: its error).
    struct Limit { double mass=0, low=0, high=0, wobble=0; };
    Limit earthLike, noIron, quarterWater, halfWater;
    double wobbleErrorNeeded=0;        // m/s: tells Earth-like rock from half water at 3 sigma
    // With a measured mass: water shares, and the shares of the error samples.
    double water=0, waterMax=0;        // over an Earth-like and over a half-iron solid part
    double needsWater=0, tooLight=0, denserThanEarthLike=0;   // 0..1
    double hiddenOceans=0;             // Earth oceans that hide inside the errors (one sigma)
    const char* verdict="mass-unknown";
};
inline Density density(const Input& in,const Planet& p) {
    using uncertainty::detail::normalQuantile;
    Density d;
    d.massMeasured=known(in.massEarth) || known(in.minimumMassEarth);
    d.radiusMeasured=known(in.radiusEarth);
    if (!d.radiusMeasured) { d.verdict="radius-unknown"; return d; }
    d.ok=true;
    d.radius=in.radiusEarth;
    d.mass=exoplanet::value(p,"massEarth");
    auto error=[&](const char* key) { const auto it=in.errors.find(key); return it==in.errors.end() ? Spread{} : it->second; };
    const Spread er=error("radiusEarth"), em=error("massEarth");
    const double star=exoplanet::value(p,"starMassSun"), days=exoplanet::value(p,"periodDays"), e=exoplanet::value(p,"eccentricity");
    auto limit=[&](double iron,double w) {
        Density::Limit l;
        l.mass=massAt(d.radius,iron,w);
        l.low=massAt(std::max(d.radius-er.minus,0.05),iron,w); l.high=massAt(d.radius+er.plus,iron,w);
        l.wobble=wobble(l.mass,star,days,e);
        return l;
    };
    d.earthLike=limit(earthIron,0); d.noIron=limit(0,0); d.quarterWater=limit(earthIron,0.25); d.halfWater=limit(earthIron,0.5);
    d.wobbleErrorNeeded=(d.earthLike.wobble-d.halfWater.wobble)/3;
    const double mass=d.massMeasured ? d.mass : d.earthLike.mass;
    // One sigma of radius and of mass (R ~ M^0.27) against the first per cent of water.
    const double sr=(er.minus+er.plus)/2, sm=known(in.massEarth) ? 0.27*d.radius*(em.minus+em.plus)/2/mass : 0;
    const double slope=(radius(mass,earthIron,0.01)-radius(mass,earthIron,0))/0.01;
    d.hiddenOceans=std::sqrt(sr*sr+sm*sm)/slope/earthOcean;
    if (!known(in.massEarth)) { if (d.massMeasured) d.verdict="minimum-mass"; return d; }
    d.water=shareAt(d.mass,d.radius,earthIron);
    d.waterMax=shareAt(d.mass,d.radius,0.5);
    // Independent split-normal errors on a grid of equal-probability cells.
    constexpr int n=48;
    int needs=0, light=0, dense=0;
    auto draw=[](double x,const Spread& s,int i) { const double z=normalQuantile((i+0.5)/n); return x+z*(z<0 ? s.minus : s.plus); };
    for (int i=0;i<n;++i) {
        const double m=std::max(draw(d.mass,em,i),0.01), rock=radius(m,0,0), all=radius(m,0,1), earth=radius(m,earthIron,0);
        for (int j=0;j<n;++j) {
            const double r=draw(d.radius,er,j);
            needs+=r>rock; light+=r>all; dense+=r<earth;
        }
    }
    d.needsWater=double(needs)/(n*n); d.tooLight=double(light)/(n*n); d.denserThanEarthLike=double(dense)/(n*n);
    d.verdict=d.tooLight>0.5 ? "gas-envelope" : d.needsWater>0.975 ? "water-or-gas" : d.needsWater<0.025 ? "rock-suffices" : "undecided";
    return d;
}

// ---- day-side heat -----------------------------------------------------------
// The filter: MIRI F1500W, 13.5-16.6 um, is the column's bands 600-740 cm^-1.
inline constexpr int filterFrom=4, filterTo=8;
inline double planckFilter(double T) {
    double s=0;
    for (int b=filterFrom;b<filterTo;++b) s+=column::detail::planckBand(T,b);
    return s;
}
// A red star at 15 um is fainter than a black body at its effective
// temperature: the measured fluxes (Connors et al. 2025) over that black body
// for TRAPPIST-1 (2.528 mJy), LHS 1140 (9.177) and TOI-1468 (10.54), linear
// in temperature between them; hotter stars rise to 1 at 3800 K.
inline double starFactor(double teff) {
    constexpr double t[]={2566,3096,3382,3800}, f[]={0.663,0.851,0.949,1};
    if (teff<=t[0]) return f[0];
    for (int i=1;i<4;++i) if (teff<=t[i]) return f[i-1]+(teff-t[i-1])/(t[i]-t[i-1])*(f[i]-f[i-1]);
    return 1;
}
// Star at 15 um in mJy at Earth.
inline double starMilliJansky(double teff,double radiusSun,double parsec) {
    const double nu=2.99792458e8/15e-6, h=6.62607015e-34, k=1.380649e-23, c=2.99792458e8;
    const double B=2*h*nu*nu*nu/(c*c)/(dmath::exp(h*nu/(k*teff))-1), x=radiusSun*6.957e8/(parsec*3.0856775815e16);
    return starFactor(teff)*B*detail::pi*x*x*1e29;
}
struct Side {
    double f=2.0/3;               // share of the starlight's heat the day side shows (2/3 bare, 1/4 even)
    double emittedK=0;            // black body with the same heat
    double brightnessK=0;         // black body with the same light in the filter
    double depthPpm=0;            // of the eclipse at 15 um
};
// starlight: at the planet (W/m2); size: planet over star radius.
inline Side finish(double f,double heat,double inFilter,double teff,double size) {
    Side s;
    s.f=f; s.emittedK=std::sqrt(std::sqrt(heat/detail::sigma));
    double lo=30, hi=4000;
    for (int i=0;i<50;++i) { const double t=(lo+hi)/2; if (planckFilter(t)<inFilter) lo=t; else hi=t; }
    s.brightnessK=(lo+hi)/2;
    s.depthPpm=1e6*size*size*inFilter/(starFactor(teff)*planckFilter(teff));
    return s;
}
inline Side bareSide(double starlight,double albedo,double teff,double size) {
    const double heat=2.0/3*starlight*(1-albedo);
    return finish(2.0/3,heat,planckFilter(std::sqrt(std::sqrt(heat/detail::sigma))),teff,size);
}
// Under an air: the day-side column that sends out the heat the winds leave there.
// clouds: the share of the emission they hold back (0: clear).
inline Side airSide(column::Air air,double starlight,double albedo,double clouds,double teff,double size) {
    const double absorbed=starlight*(1-albedo)/4, pa=air.backgroundPa+air.co2Pa+air.ch4Pa+air.h2Pa;
    double f=0.25, heat=0;
    column::Result r;
    for (int pass=0;pass<4;++pass) {
        heat=f*starlight*(1-albedo);
        const double skin=detail::skin(heat);
        double lo=60, hi=1500;
        for (int i=0;i<28;++i) {
            air.surfaceK=(lo+hi)/2;
            r=column::olr(air,skin);
            if (r.olr*(1-clouds)<heat) lo=air.surfaceK; else hi=air.surfaceK;
        }
        f=detail::redistribution(r.tau,pa,absorbed);
    }
    double inFilter=0;
    for (int b=filterFrom;b<filterTo;++b) inFilter+=r.band[b];
    return finish(f,heat,inFilter,teff,size);
}
// One eclipse's error at 15 um (ppm): photons, scaled from the joint fits of
// Connors et al. (2025): error x sqrt(eclipses x mJy x hours) is 249 and 268 for
// TRAPPIST-1 b and c, 236 for TOI-1468 b, 197 for LHS 1140 c; their mean.
inline constexpr double eclipseNoise=238;

struct Dayside {
    bool ok=false;
    const char* skipped="";
    double sizeRatio=0, hours=0;             // planet over star, central eclipse
    Side bare, own, carbon1, carbon10;       // bare rock (albedo 0.1), this model's air, 1 and 10 bar of CO2
    bool hasOwn=false;
    double starMilliJansky=0, noisePpm=0;    // 0: distance unknown
    double eclipses=0, years=0;              // to tell the bare rock from 1 bar of CO2 at 3 sigma
    double eclipsesOwn=0;                    // ... from this model's air
    double coolest=0;
};
inline Dayside dayside(const Input& in,const Planet& p) {
    Dayside d;
    const std::string surface=p.surface;
    if (!known(in.radiusEarth)) { d.skipped="no-transit"; return d; }
    if (surface=="envelope" || surface=="hycean") { d.skipped="no-surface"; return d; }
    if (!p.env.locked) { d.skipped="not-locked"; return d; }
    d.ok=true;
    const double teff=exoplanet::value(p,"starTemperatureK"), lum=exoplanet::value(p,"starLuminositySun");
    const double rs=known(in.radiusSun) ? in.radiusSun : std::sqrt(lum)*(detail::solarK/teff)*(detail::solarK/teff);
    const double a=exoplanet::value(p,"semiMajorAU"), days=exoplanet::value(p,"periodDays");
    const double starlight=exoplanet::value(p,"fluxEarth")*detail::earthFlux, g=9.80665*exoplanet::value(p,"gravityG");
    d.sizeRatio=in.radiusEarth*6.371e6/(rs*6.957e8);
    d.hours=days*24/detail::pi*rs*6.957e8/(a*1.495978707e11);
    d.bare=bareSide(starlight,0.1,teff,d.sizeRatio);
    auto carbon=[&](double pa) { column::Air air; air.g=g; air.backgroundPa=0; air.co2Pa=pa; air.wet=0; return airSide(air,starlight,0.1,0,teff,d.sizeRatio); };
    d.carbon1=carbon(1e5); d.carbon10=carbon(1e6);
    const double pa=exoplanet::value(p,"pressurePa");
    if (pa>1e3) {
        d.hasOwn=true;
        column::Air air;
        air.g=g; air.co2Pa=pa*std::min(exoplanet::value(p,"carbonDioxidePpm")*1e-6,1.0); air.backgroundPa=pa-air.co2Pa;
        air.wet=p.liquidWater ? std::sqrt(std::clamp(exoplanet::value(p,"oceanPermille")/710,0.0,1.0)) : 0;
        d.own=airSide(air,starlight,exoplanet::value(p,"bondAlbedo"),detail::cloudLongwave*air.wet,teff,d.sizeRatio);
    }
    if (known(in.distancePc)) {
        d.starMilliJansky=starMilliJansky(teff,rs,in.distancePc);
        d.noisePpm=eclipseNoise/std::sqrt(d.starMilliJansky*d.hours);
        auto needed=[&](const Side& s) { const double x=3*d.noisePpm/std::max(std::fabs(d.bare.depthPpm-s.depthPpm),1e-6); return std::max(1.0,std::ceil(x*x)); };
        d.eclipses=needed(d.carbon1); d.years=d.eclipses*days/365.25;
        if (d.hasOwn) d.eclipsesOwn=needed(d.own);
    }
    return d;
}

// ---- water in the star's spots ---------------------------------------------------
// Rackham et al. (2018): M dwarfs M0-M9, the mean false change of the transit
// depth over the water bands relative to the depth (their Table 6, Earth-twin)
// at the mean spot cover, and the span of covers that fit the same brightness
// variations (their Table 3): few giant spots or many small ones (Sun-like).
// The false signal is taken proportional to the cover inside the span.
struct SpotRow { double teff, giant, giantMean, giantLow, giantHigh, small, smallMean, smallLow, smallHigh; };
inline constexpr SpotRow spotRows[]={
    {2300,35.0/13000,0.009,0.005,0.021,400.0/13000,0.10,0.06,0.28},
    {2400,20.0/6900,0.009,0.006,0.023,230.0/6900,0.11,0.05,0.30},
    {2500,15.0/5800,0.008,0.006,0.023,210.0/5800,0.11,0.06,0.30},
    {2600,9.4/3700,0.008,0.005,0.015,180.0/3700,0.13,0.06,0.28},
    {2800,6.5/2100,0.010,0.006,0.023,73.0/2100,0.11,0.07,0.43},
    {3100,4.0/1200,0.008,0.005,0.019,56.0/1200,0.11,0.05,0.30},
    {3250,2.0/550,0.010,0.006,0.022,19.0/550,0.10,0.06,0.30},
    {3400,1.6/430,0.011,0.006,0.028,19.0/430,0.12,0.07,0.42},
    {3600,1.3/350,0.011,0.006,0.029,21.0/350,0.17,0.08,0.46},
    {3800,0.8/220,0.011,0.007,0.026,15.0/220,0.20,0.10,0.50}};
struct Spots {
    bool ok=false;
    const char* skipped="";
    double depthPpm=0;                           // the transit
    double scaleHeightKm=0, airPpm=0;            // a clear air of this planet, five scale heights
    double hydrogenPpm=0;                        // the same if the air were hydrogen
    double giantPpm=0, smallPpm=0, lowPpm=0, highPpm=0;   // false water: few giant, many small spots, the span
    double correction=0;                         // the share of the star's false signal that may stay (1/3 of the air's)
};
inline Spots spots(const Input& in,const Planet& p) {
    Spots s;
    const double teff=exoplanet::value(p,"starTemperatureK"), lum=exoplanet::value(p,"starLuminositySun");
    if (!known(in.radiusEarth)) { s.skipped="no-transit"; return s; }
    if (teff<2250 || teff>3900) { s.skipped="star-outside-table"; return s; }
    s.ok=true;
    const double rs=(known(in.radiusSun) ? in.radiusSun : std::sqrt(lum)*(detail::solarK/teff)*(detail::solarK/teff))*6.957e8;
    const double rp=in.radiusEarth*6.371e6, g=9.80665*exoplanet::value(p,"gravityG"), T=exoplanet::value(p,"equilibriumK");
    s.depthPpm=1e6*rp*rp/(rs*rs);
    const double mu=p.env.molar_mg>0 ? p.env.molar_mg/1000.0 : 28.0, H=8.314462618*T/(mu*1e-3*g);
    s.scaleHeightKm=H/1000;
    s.airPpm=1e6*2*rp*5*H/(rs*rs);
    s.hydrogenPpm=s.airPpm*mu/2.3;
    const SpotRow* near=&spotRows[0];
    for (const auto& r : spotRows) if (std::fabs(r.teff-teff)<std::fabs(near->teff-teff)) near=&r;
    s.giantPpm=near->giant*s.depthPpm; s.smallPpm=near->small*s.depthPpm;
    s.lowPpm=s.giantPpm*near->giantLow/near->giantMean; s.highPpm=s.smallPpm*near->smallHigh/near->smallMean;
    s.correction=std::min(1.0,s.airPpm/3/s.smallPpm);
    return s;
}
} // namespace aiverse::genesis::exoplanet::water

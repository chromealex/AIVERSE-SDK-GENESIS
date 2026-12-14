#pragma once
// GENESIS from real planets: catalogue numbers in, the planet's conditions and
// its life out.
//
// The other models (BodyPlan.h, PlantPlan.h, Biome.h, Evolution.h) take
// surface conditions: gravity, air, temperature, light, rain. Astronomers
// measure something else: the star's temperature and luminosity, the orbit,
// the planet's mass and radius. This header derives the surface conditions
// from those measurements with textbook planetary physics, says for every
// number whether it was observed, derived or assumed, and decides how far life
// can get there: nothing, life under the ice or rock, microbes, plants,
// animals. Docs and sources: docs/exoplanet.md.
//
//   star       L = R^2 (T/5772)^4; mass from L on the main sequence
//   orbit      Kepler's third law; orbit-mean flux S = L / a^2 / sqrt(1-e^2)
//   body       Earth-like rock R = M^0.27 (Zeng et al. 2016); a radius above
//              that line is water, then a gas envelope (no surface)
//   zone       habitable-zone edges S_eff(T_eff) (Kopparapu et al. 2013,
//              erratum values), runaway edge x M^0.044 (Kopparapu et al. 2014)
//   air kept   cumulative XUV against escape velocity^4: the cosmic shoreline
//              (Zahnle & Catling 2017); XUV saturated at 1e-3 L_bol, then
//              t^-1.23 (Ribas et al. 2005), saturation longer for small stars
//   water      energy-limited loss ~ XUV R^3 / M^2, Mars calibrated (~85 % lost)
//   CO2        carbonate-silicate weathering balances outgassing (Walker et al.
//              1981; Abbot et al. 2012 temperature and runoff terms)
//   climate    grey greenhouse Ts = Teq (1 + tau)^1/4: CO2 band ~ p^0.3
//              broadened by total pressure, water vapour by Clausius-Clapeyron;
//              calibrated on Earth (15 C), checked on Mars and Venus
//   O2         oxygenic photosynthesis: photons of 400-750 nm (chlorophyll a
//              to far-red chlorophyll f) set how fast the air oxidises; Earth
//              took ~3.9 Gyr after life to reach 21 %
//   spin       tidal locking time (Gladman et al. 1996) against the age
//
// Smooth in every input: no planet is looked up by name, and Earth's own
// numbers give Earth's air, climate and so Earth's life. Doubles with only
// +, -, *, /, sqrt and the portable exp/log of DetMath.h, so every platform and
// both numeric modes give the same reply.
#include "BodyPlan.h"
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet {
inline constexpr double unknown=std::numeric_limits<double>::quiet_NaN();
inline bool known(double x) { return !std::isnan(x); }

// Catalogue values. NaN: not measured. Units are those of the NASA Exoplanet
// Archive (st_teff, st_lum as a ratio, pl_orbsmax, pl_bmasse, pl_rade...).
struct Input {
    std::string name;
    // Star.
    double teffK=unknown, luminositySun=unknown, radiusSun=unknown, massSun=unknown, ageGyr=unknown;
    // Orbit.
    double semiMajorAU=unknown, periodDays=unknown, eccentricity=unknown;
    // Planet. minimumMassEarth is m sin i from radial velocities.
    double massEarth=unknown, minimumMassEarth=unknown, radiusEarth=unknown;
    double rotationHours=unknown, tiltDeg=unknown;
    int locked=-1;                      // -1 derive, 0 spinning, 1 tidally locked
    // Surface, when measured (Solar System planets).
    double pressurePa=unknown, carbonDioxidePpm=unknown, oxygenPpm=unknown;
    double temperatureC=unknown, bondAlbedo=unknown, oceanPermille=unknown, magneticPermille=unknown;
    // Volatiles: Earth oceans of water before losses; atmosphere inventory vs Earth.
    double waterOceans=unknown, volatilesPermille=unknown;
    // Biology. The red edge of oxygenic photosynthesis: 750 nm is Earth's
    // (chlorophyll f); up to 1100 nm imagines pigments that use the near infrared
    // with more photons per O2 (Wolstencroft & Raven 2002).
    double photosynthesisEdgeNm=750;
    // derived: the planet keeps what the shoreline and water loss leave;
    // retained: assume it kept an Earth-like atmosphere and ocean (a what-if).
    bool retained=false;
};

enum class Source { observed, derived, assumed };
inline const char* name(Source s) { return s==Source::observed ? "observed" : s==Source::derived ? "derived" : "assumed"; }

struct Quantity {
    const char* key;
    double value;
    Source source;
    const char* unit;
};

enum class Stage { none, subsurface, microbial, plants, animals };
inline const char* name(Stage s) {
    switch (s) {
        case Stage::none: return "none";
        case Stage::subsurface: return "subsurface";
        case Stage::microbial: return "microbial";
        case Stage::plants: return "plants";
        case Stage::animals: return "animals";
    }
    return "none";
}

struct Planet {
    std::string name;
    std::vector<Quantity> quantities;     // every number with its provenance, in order
    std::vector<std::string> notes;       // the reasoning, for people
    // Values for the life models.
    bodyplan::Environment env;
    double tiltTenths=234, dayHours=24, orbitMilliAU=1000, eccentricityPermille=17;
    // Verdict.
    const char* surface="rocky";          // rocky, water-world, envelope
    const char* climate="temperate";      // temperate, frozen, runaway, airless, envelope
    bool liquidWater=false;
    Stage stage=Stage::none;
    double habitablePermille=0;           // liquid-water share of the surface, rough
    double photosynthesisPermille=0;      // oxygenic productivity vs Earth
};

namespace detail {
using dmath::exp;
using dmath::log;
using dmath::pow;
inline constexpr double sigma=5.670374419e-8, solarK=5772, earthFlux=1361, pi=3.14159265358979323846;
inline constexpr double earthPa=101325, earthCo2Pa=420e-6*101325, earthAgeGyr=4.57;
inline constexpr double c2=0.014387769;           // second radiation constant, m K
inline double clampd(double x,double lo,double hi) { return std::min(std::max(x,lo),hi); }

// Planck spectral radiance shape, energy per wavelength (any scale).
inline double planck(double nm,double T) {
    const double l=nm*1e-9;
    return 1/(l*l*l*l*l)/(exp(c2/(l*T))-1);
}
// Integral over [lo, hi] nm by Simpson's rule (1 nm steps); photons weight by wavelength.
inline double band(double lo,double hi,double T,bool photons) {
    const int n=int(hi-lo);
    double s=0;
    for (int i=0;i<=n;++i) {
        const double nm=lo+i, w=(i==0 || i==n) ? 1 : (i%2 ? 4 : 2);
        s+=w*planck(nm,T)*(photons ? nm : 1);
    }
    return s/3;
}
// Whole-spectrum integral of the same shape: (T/c2)^4 pi^4/15 per m (energy), times 1e-9 for the nm grid.
inline double bolometric(double T) {
    const double x=T/c2;
    return x*x*x*x*pi*pi*pi*pi/15*1e-9;
}
// Red share of 380-780 nm above 565 nm (the `redPermille` of every model), Sun 501.
inline double redShare(double T) { return band(565,780,T,false)/band(380,780,T,false); }
// Photons of 400 nm .. edge per unit of bolometric flux, relative to the Sun's 400-750 nm.
inline double parPhotons(double T,double edge) {
    static const double sun=band(400,750,solarK,true)/bolometric(solarK);
    return band(400,edge,T,true)/bolometric(T)/sun;
}

// Kopparapu et al. (2013) eq. 2, Table 3 as corrected in the 2013 erratum
// (the values of the HZ calculator): S_eff = S0 + a T + b T^2 + c T^3 + d T^4,
// T = T_eff - 5780 K, fitted for 2600..7200 K.
struct Edge { double s0,a,b,c,d; };
inline constexpr Edge recentVenus{1.7763,1.4335e-4,3.3954e-9,-7.6364e-12,-1.1950e-15};
inline constexpr Edge runaway{1.0385,1.2456e-4,1.4612e-8,-7.6345e-12,-1.7511e-15};
inline constexpr Edge maxGreenhouse{0.3507,5.9578e-5,1.6707e-9,-3.0058e-12,-5.1925e-16};
inline constexpr Edge earlyMars{0.3207,5.4471e-5,1.5275e-9,-2.1709e-12,-3.8282e-16};
inline double seff(const Edge& e,double teff) {
    const double t=clampd(teff,2600,7200)-5780;
    return e.s0+t*(e.a+t*(e.b+t*(e.c+t*e.d)));
}

// XUV: saturated at 1e-3 of the bolometric light until t_sat, then t^-1.23
// (Ribas et al. 2005). Saturation lasts ~0.1 Gyr for the Sun and longer for
// small stars (Jackson et al. 2012; West et al. 2008 activity lifetimes of
// late M dwarfs of several Gyr): t_sat = 0.1 Gyr M^-2, at most 7 Gyr.
inline double saturation(double massSun) { return clampd(0.1/(massSun*massSun),0.03,7); }
inline double xuvTotal(double age,double tsat) {      // Gyr of saturated output
    if (age<=tsat) return age;
    return tsat+tsat/0.23*(1-pow(age/tsat,-0.23));
}
inline double xuvNow(double age,double tsat) { return age<=tsat ? 1 : pow(age/tsat,-1.23); }

// Saturation vapour pressure ratio to 288 K (Clausius-Clapeyron, L/Rv = 5420 K).
inline double vapour(double T) { return exp(5420*(1/288.15-1/clampd(T,150,650))); }
// Boiling point of water at pressure p (same relation, 373 K at 1 atm).
inline double boiling(double p) { return 1/(1/373.15-log(std::max(p,612.0)/earthPa)/5420); }
// Snow and sea ice raise the albedo below ~262 K (smooth). Ice absorbs the near
// infrared, so under a red star it brightens the planet less (Shields et al. 2013).
inline double ice(double T) { return 1/(1+exp((T-262)/5)); }
inline double iceAlbedo(double red) { return 0.25*clampd(1-1.2*(red-0.5),0.2,1.2); }
// The warmest belt above the global mean: the tropics (~15 K) of a spinning
// planet; the substellar point of a locked one, hotter the less air carries heat
// to the night side (eyeball planets, Pierrehumbert 2011; Yang et al. 2013).
inline double warmest(bool locked,double column) {
    return locked ? 25+25/(1+column) : 15;
}
// Grey optical depth of CO2 and of water vapour (wet: how much water there is to evaporate).
// Absorber paths are columns (partial pressure / g); total pressure broadens the CO2 band.
inline double tauCo2(double co2Pa,double pPa,double g) {
    return 0.20*pow(std::max(co2Pa,1e-6)/g/earthCo2Pa,0.3)*std::sqrt(std::max(pPa,0.0)/earthPa);
}
// Above ~315 K the vapour column no longer adds grey opacity (the outgoing
// radiation approaches the Simpson-Nakajima limit); the runaway itself is the
// flux edge of the habitable zone, not this grey model.
inline double tauWater(double T,double pPa,double g,double wet,double k) {
    return k*std::sqrt(vapour(std::min(T,315.0)))*wet*pow(std::max(pPa,0.0)/earthPa/g,0.25);
}
inline double albedo(double base,double T,double wet,bool fixed,double iceGain=0.25) { return fixed ? base : base+iceGain*wet*ice(T); }
// Earth's water-vapour coefficient: the value that puts Earth (S 1, A 0.30, 420 ppm, 1 atm, wet) at 15 C.
inline double earthWaterK() {
    const double A=albedo(0.30,288.15,1,false);
    const double teq=std::sqrt(std::sqrt(earthFlux/4*(1-A)/sigma));
    const double r=288.15/teq;
    return (r*r*r*r-1-tauCo2(earthCo2Pa,earthPa,1))/std::sqrt(vapour(288.15));
}
// Silicate weathering vs Earth at the same CO2: temperature (activation) and runoff.
inline double weathering(double T,double land) {
    const double dT=T-288.15;
    return (0.1+0.9*clampd(land/0.29,0,1.5))*exp(0.09*dT)*pow(std::max(1+0.045*dT,0.05),0.65);
}
// Oxygen rise: slow for most of the time (Earth's Proterozoic), then fast.
inline double logistic(double x) { const double x2=x*x, x4=x2*x2, x8=x4*x4; return x8/(1+x8); }
inline double warmth(double c) { return std::max(0.0,1-(c-20)*(c-20)/3600); }

struct Recorder {
    Planet& p;
    double add(const char* key,double v,Source s,const char* unit) {
        p.quantities.push_back({key,v,s,unit});
        return v;
    }
};
inline std::string fmt(const char* f,double v) { char b[96]; std::snprintf(b,sizeof b,f,v); return b; }
} // namespace detail

inline Planet derive(const Input& in) {
    using namespace detail;
    Planet p;
    p.name=in.name;
    Recorder q{p};
    auto& notes=p.notes;
    auto pick=[&](const char* key,double observed,double derived,bool derivedOk,double assumed,const char* unit) {
        if (known(observed)) return q.add(key,observed,Source::observed,unit);
        if (derivedOk) return q.add(key,derived,Source::derived,unit);
        return q.add(key,assumed,Source::assumed,unit);
    };

    // ---- star ----------------------------------------------------------------
    double teff=in.teffK, lum=in.luminositySun, rad=in.radiusSun;
    if (!known(teff) && known(lum) && known(rad)) teff=solarK*std::sqrt(std::sqrt(lum/(rad*rad)));
    teff=pick("starTemperatureK",in.teffK,teff,known(teff),solarK,"K");
    if (!known(lum) && known(rad)) lum=rad*rad*pow(teff/solarK,4.0);
    // Main sequence: L ~ M^4 above 0.43 M_sun, 0.23 M^2.3 below (textbook fit).
    double mstar=in.massSun;
    if (!known(mstar) && known(lum)) mstar=lum>0.033 ? pow(lum,0.25) : pow(lum/0.23,1/2.3);
    if (!known(lum) && known(mstar)) lum=mstar>0.43 ? pow(mstar,4.0) : 0.23*pow(mstar,2.3);
    lum=pick("starLuminositySun",in.luminositySun,lum,known(lum),1,"L_sun");
    mstar=pick("starMassSun",in.massSun,mstar,known(mstar),1,"M_sun");
    const double age=pick("ageGyr",in.ageGyr,0,false,earthAgeGyr,"Gyr");
    if (!known(in.ageGyr)) notes.push_back("Star age unknown: assumed 4.57 Gyr, the Sun's.");
    const double red=q.add("redPermille",1000*redShare(teff)*0.5/redShare(solarK),Source::derived,"permille");

    // ---- orbit ---------------------------------------------------------------
    double a=in.semiMajorAU, period=in.periodDays;
    if (!known(a) && known(period)) a=std::cbrt(mstar*(period/365.25)*(period/365.25));
    if (!known(period) && known(a)) period=365.25*std::sqrt(a*a*a/mstar);
    a=pick("semiMajorAU",in.semiMajorAU,a,known(a),1,"AU");
    period=pick("periodDays",in.periodDays,period,known(period),365.25,"d");
    const double e=pick("eccentricity",in.eccentricity,0,false,0,"");
    const double flux=q.add("fluxEarth",lum/(a*a)/std::sqrt(1-e*e),Source::derived,"S_earth");

    // ---- body ----------------------------------------------------------------
    double mass=in.massEarth, radius=in.radiusEarth;
    Source massSource=Source::observed;
    if (!known(mass) && known(in.minimumMassEarth)) {
        // m sin i: the median inclination of random orbits has sin i = sqrt(3)/2.
        mass=in.minimumMassEarth*2/std::sqrt(3.0);
        massSource=Source::derived;
        notes.push_back("Only the minimum mass is measured: the median orientation (sin i = 0.866) is assumed.");
    }
    if (!known(mass) && known(radius)) {
        mass=pow(radius,1/0.27);
        massSource=Source::derived;
        notes.push_back("Mass not measured: an Earth-like rock of this radius is assumed (Zeng et al. 2016).");
    }
    if (!known(mass)) { mass=1; massSource=Source::assumed; }
    q.add("massEarth",mass,massSource,"M_earth");
    const double rock=pow(mass,0.27);          // Earth-like composition, 33 % iron core
    radius=pick("radiusEarth",in.radiusEarth,rock,true,1,"R_earth");
    const double g=q.add("gravityG",mass/(radius*radius),Source::derived,"g");
    const double vesc=q.add("escapeKmS",11.186*std::sqrt(mass/radius),Source::derived,"km/s");
    q.add("densityEarth",mass/(radius*radius*radius),Source::derived,"rho_earth");
    // Radius above the rock line: up to ~25 % more is water (50 % water by mass at
    // +25 %, Zeng et al. 2016), beyond that a hydrogen envelope. 2 % is the
    // rock line's own uncertainty (iron fraction).
    const double excess=radius/rock-1;
    const double waterFraction=q.add("waterMassPermille",1000*clampd((excess-0.02)/0.25*0.5,0,0.5),Source::derived,"permille");
    const bool envelope=excess>0.30;
    p.surface=envelope ? "envelope" : waterFraction>2 ? "water-world" : "rocky";
    if (envelope) notes.push_back("The radius is "+fmt("%.0f",excess*100)+
        " % above an Earth-like rock of this mass: a hydrogen-helium envelope, no solid or liquid surface to live on.");
    else if (waterFraction>2) notes.push_back("The radius is "+fmt("%.0f",excess*100)+
        " % above an Earth-like rock: about "+fmt("%.0f",waterFraction/10)+" % water by mass, a global ocean over high-pressure ice.");

    // ---- habitable zone ------------------------------------------------------
    const double massRunaway=pow(clampd(mass,0.1,5),0.044);
    const double inner=q.add("runawayFluxEarth",seff(runaway,teff)*massRunaway,Source::derived,"S_earth");
    const double outer=q.add("maxGreenhouseFluxEarth",seff(maxGreenhouse,teff),Source::derived,"S_earth");
    q.add("zonePermille",1000*(inner-flux)/(inner-outer),Source::derived,"permille");
    if (teff<2600 || teff>7200) notes.push_back("Star outside 2600-7200 K: habitable-zone edges extrapolated at the nearest end.");

    // ---- XUV history and the cosmic shoreline -----------------------------------
    const double tsat=saturation(mstar);
    const double earthXuv=xuvTotal(earthAgeGyr,saturation(1));
    const double xuv=q.add("xuvTotalEarth",lum/(a*a)*xuvTotal(age,tsat)/earthXuv,Source::derived,"x_earth");
    const double xuvNowRel=q.add("xuvNowEarth",lum/(a*a)*xuvNow(age,tsat)/xuvNow(earthAgeGyr,saturation(1)),Source::derived,"x_earth");
    // Shoreline: I_xuv ~ v_esc^4. 4.2 puts Mars on the line (r = 0.4: a ~600 Pa
    // air), Earth well inside (r = 4.2). Kept share r^4 / (1 + r^4), Earth 1.
    const double v4=pow(vesc/11.186,4.0);
    const double shore=q.add("shorelinePermille",1000*4.2*v4/xuv,Source::derived,"permille");
    auto keep=[](double r) { const double r4=r*r*r*r; return r4/(1+r4); };
    const double kept=in.retained ? 1 : keep(shore/1000)/keep(4.2);

    // ---- spin ----------------------------------------------------------------
    // Gladman et al. (1996): t = w a^6 I Q / (3 G M*^2 k2 R^5), I = 0.33 m R^2,
    // Q = 100, k2 = 0.3, initial day 12 h.
    int locked=in.locked;
    if (locked<0 && !known(in.rotationHours)) {
        const double G=6.674e-11, au=1.495978707e11, me=5.972e24, re=6.371e6, ms=1.989e30;
        const double A=a*au, m=mass*me, R=radius*re, M=mstar*ms, w=2*pi/(12*3600.0);
        const double A3=A*A*A;
        const double t=w*A3*A3*0.33*m*R*R*100/(3*G*M*M*0.3*R*R*R*R*R)/3.15576e16;   // Gyr
        q.add("lockingGyr",std::min(t,1e6),Source::derived,"Gyr");
        locked=t<age ? 1 : 0;
    }
    if (locked<0) locked=0;
    p.env.locked=locked;
    q.add("locked",locked,in.locked>=0 ? Source::observed : known(in.rotationHours) ? Source::observed : Source::derived,"");
    p.dayHours=locked ? period*24 : pick("dayHours",in.rotationHours,0,false,24,"h");
    if (locked) q.add("dayHours",p.dayHours,Source::derived,"h");
    p.tiltTenths=10*(locked ? q.add("tiltDeg",0,Source::derived,"deg") : pick("tiltDeg",in.tiltDeg,0,false,23.44,"deg"));
    if (locked) notes.push_back("Tidally locked: one side always faces the star, life sits in the day-side ring.");
    else if (!known(in.tiltDeg)) notes.push_back("Axial tilt unknown: assumed Earth's 23.4 degrees.");

    // ---- water ---------------------------------------------------------------
    // Energy-limited escape lost ~ XUV R^3 / M^2. 0.4 per unit leaves Mars ~15 %
    // of its water. Never more than the planet started with.
    const double w0=known(in.waterOceans) ? in.waterOceans : 1;
    const double lossIndex=xuv*radius*radius*radius/(mass*mass);
    double water=in.retained ? w0 : w0*exp(std::min(0.0,-0.4*(lossIndex-1)));
    if (waterFraction>2) water=std::max(water,waterFraction/1000/2.3e-4);   // Earth's oceans are 0.023 % of its mass
    water=q.add("waterOceans",water,known(in.waterOceans) || waterFraction>2 ? Source::derived :
                in.retained ? Source::assumed : Source::derived,"oceans");

    // ---- atmosphere ----------------------------------------------------------
    // Inventory per unit mass like Earth's: column ~ M / R^2, pressure ~ g^2.
    const double volatiles=known(in.volatilesPermille) ? in.volatilesPermille/1000 : 1;
    const double background=earthPa*(1-420e-6)*g*g*volatiles*kept;
    const bool fixedAlbedo=known(in.bondAlbedo);
    // Redder light: less Rayleigh scattering and darker ice (Shields et al. 2013).
    const double baseAlbedo=fixedAlbedo ? in.bondAlbedo : 0.30*(1-0.5*(red/1000-0.5));
    // Water on the surface, 0..1 (1 = Earth's or more).
    double ocean=known(in.oceanPermille) ? in.oceanPermille/1000 : 1-exp(-1.238*water*g);
    if (envelope) ocean=0;
    const double wetMax=std::sqrt(clampd(ocean/0.71,0,1));
    const double outgassing=mass*pow(age/earthAgeGyr,-0.5);   // radiogenic heat fades
    const double carbonMax=90e5*g*g*volatiles*kept;           // Earth's crustal carbon as CO2, ~90 bar
    const double kw=earthWaterK();
    const double iceGain=iceAlbedo(red/1000);
    auto hot=[&](double T,double pPa) { return T+warmest(locked,pPa/std::max(g,0.05)/earthPa); };
    // A measured CO2 share is of the measured pressure, or else of the derived air.
    const double co2Share=known(in.carbonDioxidePpm) ? std::min(in.carbonDioxidePpm*1e-6,0.999) : 0;
    double co2=!known(in.carbonDioxidePpm) ? earthCo2Pa : known(in.pressurePa) ? co2Share*in.pressurePa
              : co2Share/(1-co2Share)*background;
    double T=288.15, pressure=background+co2;
    bool runaway=false;
    const bool wetPlanet=water>1e-3 && !envelope;
    if (wetPlanet && flux>inner && !in.retained) runaway=true;
    if (wetPlanet && flux>inner && in.retained) runaway=true;
    auto surfaceT=[&](double co2Pa,double pPa,double wet,double Tguess) {
        double t=Tguess;
        for (int i=0;i<200;++i) {
            const double A=albedo(baseAlbedo,t,wet,fixedAlbedo,iceGain);
            const double teq=std::sqrt(std::sqrt(flux*earthFlux/4*(1-A)/sigma));
            const double tau=tauCo2(co2Pa,pPa,g)+tauWater(t,pPa,g,wet,kw);
            const double next=teq*std::sqrt(std::sqrt(1+tau));
            t=0.5*t+0.5*std::min(next,2000.0);
        }
        return t;
    };
    double wet=0;
    if (runaway) {
        // The ocean boils off, hydrogen escapes, carbon stays in the air (Venus).
        ocean=0;
        co2=known(in.carbonDioxidePpm) ? co2 : carbonMax;
        pressure=known(in.pressurePa) ? in.pressurePa : background+co2;
        T=surfaceT(co2,pressure,0,700);
        notes.push_back("Flux "+fmt("%.2f",flux)+" S_earth is above the runaway-greenhouse edge "+fmt("%.2f",inner)+
                        ": the oceans boil away and the carbon stays in the air, as on Venus.");
    } else if (known(in.pressurePa)) {
        pressure=in.pressurePa;
        if (!known(in.carbonDioxidePpm)) co2=0.95*pressure;
        wet=pressure>611 ? wetMax : 0;
        T=surfaceT(co2,pressure,wet,250);
    } else {
        // Weathering needs liquid water: solve CO2 and temperature together.
        // Without it (frozen or airless) outgassed CO2 stays in the air.
        const double land=1-ocean;
        const double frozen=carbonMax/(1+99*clampd(water/0.01,0,1));
        const double cap=std::min(carbonMax,8e5);   // ~8 bar: beyond it CO2 condenses (max greenhouse)
        auto wetAt=[&](double c) { return background+c>611 ? wetMax : 0; };
        // Radiative balance at a given surface temperature (one evaluation, no feedback loop).
        auto balance=[&](double t,double c) {
            const double pp=background+c, w=wetAt(c);
            const double A=albedo(baseAlbedo,t,w,fixedAlbedo,iceGain);
            const double teq=std::sqrt(std::sqrt(flux*earthFlux/4*(1-A)/sigma));
            return teq*std::sqrt(std::sqrt(1+tauCo2(c,pp,g)+tauWater(t,pp,g,w,kw)));
        };
        auto weathered=[&](double t) { return clampd(earthCo2Pa*pow(outgassing/weathering(t,land),2.0),1e-3,cap); };
        if (known(in.carbonDioxidePpm)) {
            pressure=background+co2;
            wet=wetAt(co2);
            T=surfaceT(co2,pressure,wet,330);
        } else {
            // 1. Thermostat: the temperature where weathering at that temperature
            //    leaves just the CO2 that keeps it there (bisection; unique root).
            double lo=150, hi=450;
            for (int i=0;i<80;++i) {
                const double mid=(lo+hi)/2;
                (balance(mid,weathered(mid))>mid ? lo : hi)=mid;
            }
            T=(lo+hi)/2;
            co2=weathered(T);
            const double edge=273+3-warmest(locked,(background+co2)/std::max(g,0.05)/earthPa);
            if (wetMax==0 || flux<outer || hot(T,background+co2)<276) {
                // 2. Too cold to weather. If the CO2 a frozen planet keeps would
                //    thaw it, it hovers at the thaw edge (snowball cycles, Menou
                //    2015); otherwise it stays frozen with that CO2.
                double clo=log(1e-3), chi=log(cap);
                for (int i=0;i<80;++i) {
                    const double mid=(clo+chi)/2;
                    (balance(edge,exp(mid))>edge ? chi : clo)=mid;
                }
                const double needed=exp((clo+chi)/2);
                if (wetMax>0 && flux>=outer && needed<std::min(frozen,cap)*0.999) {
                    T=edge;
                    co2=needed;
                    notes.push_back("Weathering is too weak for this light: the planet hovers at the edge of a snowball, thawing only in its warmest belt.");
                } else {
                    if (wetMax>0 && flux<outer) notes.push_back("Flux "+fmt("%.2f",flux)+" S_earth is beyond the maximum-greenhouse edge "+
                        fmt("%.2f",outer)+": even a thick CO2 air cannot keep water liquid.");
                    co2=clampd(frozen,1e-3,cap);
                    T=surfaceT(co2,background+co2,wetAt(co2),wetMax>0 ? 250 : 330);
                }
            }
            pressure=background+co2;
            wet=wetAt(co2);
        }
        pressure=background+co2;
    }
    if (known(in.temperatureC)) T=in.temperatureC+273.15;
    q.add("pressurePa",pressure,known(in.pressurePa) ? Source::observed : in.retained ? Source::assumed : Source::derived,"Pa");
    q.add("carbonDioxidePpm",pressure>0 ? co2/pressure*1e6 : 0,known(in.carbonDioxidePpm) ? Source::observed : Source::derived,"ppm");
    const double A=albedo(baseAlbedo,T,wet,fixedAlbedo,iceGain);
    q.add("bondAlbedo",A,fixedAlbedo ? Source::observed : Source::derived,"");
    const double teq=q.add("equilibriumK",std::sqrt(std::sqrt(flux*earthFlux/4*(1-A)/sigma)),Source::derived,"K");
    q.add("surfaceK",T,known(in.temperatureC) ? Source::observed : Source::derived,"K");
    q.add("greenhouseK",T-teq,Source::derived,"K");

    // ---- liquid water, light, oxygen ---------------------------------------------------
    const double boil=boiling(pressure);
    // Share that thaws: the warmest belt must pass 273 K; a mean of 288 K and up thaws all.
    const double hottest=q.add("warmestK",hot(T,pressure),Source::derived,"K");
    const double thaw=clampd((hottest-273)/30,0,1)*clampd((boil-T)/15,0,1);
    const bool liquid=!envelope && !runaway && pressure>611 && ocean>0.002 && thaw>0;
    p.liquidWater=liquid;
    p.habitablePermille=liquid ? 1000*thaw*clampd(0.3+ocean,0,1) : 0;
    ocean=liquid || T<273 ? ocean : 0;
    q.add("oceanPermille",1000*ocean,known(in.oceanPermille) ? Source::observed : Source::derived,"permille");
    const double edge=clampd(in.photosynthesisEdgeNm,600,1100);
    // A longer edge needs more photons per O2: 8 photons at 700 nm, ~edge/700 times more beyond.
    const double photons=q.add("photonsEarth",flux*parPhotons(teff,edge)*std::min(1.0,750/edge),Source::derived,"x_earth");
    // Producers live in the thawed belt, between the mean and the warmest temperature.
    const double tc=(std::max(T,std::min(hottest,273.15))+hottest)/2-273.15;
    const double warm=warmth(tc)/warmth((288.15+303.15)/2-273.15);    // Earth's belt is 1
    const double rain=liquid ? clampd(900*flux*(1-A)/0.70*exp(0.02*(T-288.15))*std::sqrt(clampd(ocean/0.71,0,1.4)),0,6000) : 0;
    const double rainWater=std::sqrt(clampd(rain/900,0,1.5));
    // Sea producers need no rain: water is the larger of rain and sea cover.
    const double prod=liquid ? photons*warm*std::max(rainWater,std::min(ocean/0.71,1.0))*thaw : 0;
    p.photosynthesisPermille=1000*prod;
    q.add("photosynthesisPermille",1000*prod,Source::derived,"permille");
    double o2;
    // Life from ~0.7 Gyr; oxygenation time ~2.8 Gyr / productivity, slower with
    // stronger volcanic sinks. Earth at 4.57 Gyr is 21 %; at most 35 % (fires).
    // Earth sits on the plateau (x = 1.4): its oxygen has been steady since the
    // Phanerozoic, so a slightly dimmer or older world is not suddenly anoxic.
    const double tox=(earthAgeGyr-0.7)/1.4*std::sqrt(std::max(outgassing,0.05))/std::max(prod,1e-6);
    const double earthS=logistic(1.4);
    if (known(in.oxygenPpm)) o2=in.oxygenPpm/1e6;
    else o2=prod>0 ? std::min(0.35,0.2095*logistic(std::max(age-0.7,0.0)/tox)/earthS) : 0;
    o2=q.add("oxygenPermille",1000*o2,known(in.oxygenPpm) ? Source::observed : Source::derived,"permille")/1000;
    const double o2Pa=o2*pressure;
    // When the air could first carry large animals (O2 at 2.1 kPa), on this model's clock.
    if (prod>0.02 && !known(in.oxygenPpm) && pressure>0) {
        const double need=2100/pressure/0.2095*earthS;
        if (need<0.99) {
            const double x=std::sqrt(std::sqrt(std::sqrt(need/(1-need))));
            q.add("animalsFromAgeGyr",0.7+x*tox,Source::derived,"Gyr");
        }
    }

    // ---- shielding -----------------------------------------------------------------
    const double column=pressure/std::max(g,0.05)/earthPa;    // vs Earth's 10.3 t/m2
    const double radiation=q.add("radiationPermille",clampd(1000*pow(std::max(xuvNowRel,1e-6),0.25)*1.05/(column+0.05),0,5000),Source::derived,"permille");
    const double spin=locked ? period*24 : known(in.rotationHours) ? in.rotationHours : 24;
    const double magnetic=pick("magneticPermille",in.magneticPermille,
        clampd(1000*std::sqrt(mass)*std::min(1.0,pow(24/std::max(spin,1.0),0.2)),0,5000),true,1000,"permille");

    // ---- verdict ----------------------------------------------------------------------
    if (envelope) { p.climate="envelope"; p.stage=Stage::none; }
    else if (runaway) { p.climate="runaway"; p.stage=Stage::none; }
    else if (pressure<611) {
        p.climate="airless";
        p.stage=water>0.01 ? Stage::subsurface : Stage::none;
        notes.push_back("Surface pressure "+fmt("%.0f",pressure)+" Pa is below water's triple point (611 Pa): ice sublimates, no liquid water on the surface."+
                        (water>0.01 ? " Brines and ice below ground could still hold microbes." : ""));
    } else if (!liquid) {
        p.climate=T<273 ? "frozen" : "dry";
        p.stage=water>0.01 ? Stage::subsurface : Stage::none;
        notes.push_back(T<273 ? "Frozen over: liquid water only under the ice, where life could live on chemical energy."
                               : "No surface water left: life could survive only underground.");
    } else {
        p.climate="temperate";
        p.stage=Stage::microbial;
        if (prod>0.02) p.stage=Stage::plants;
        // Complex animals need oxygen: ~10 % of today's partial pressure (Catling et al. 2005).
        if (prod>0.02 && o2Pa>2100) p.stage=Stage::animals;
        if (p.stage==Stage::microbial) notes.push_back("Liquid water but too little usable light for oxygenic photosynthesis: microbial mats only.");
        else if (p.stage==Stage::plants) notes.push_back("Plants (oxygenic photosynthesis) but the air has not yet gained enough oxygen ("+
                        fmt("%.0f",o2Pa)+" Pa O2) for large animals.");
    }

    // ---- conditions for the life models ---------------------------------------------
    auto I=[](double x) { return bodyplan::I(std::llround(x)); };
    auto& env=p.env;
    env.gravity_mg=I(1000*g);
    env.pressure_Pa=I(pressure);
    env.oxygen_permille=I(1000*o2);
    env.temperature_C=I(T-273.15);
    env.light_permille=I(1000*flux);
    env.red_permille=I(red);
    env.radiation_permille=I(radiation);
    env.magnetic_permille=I(magnetic);
    env.ocean_permille=I(1000*ocean);
    env.rain_mm=I(rain);
    env.carbon_ppm=pressure>0 ? I(co2/pressure*1e6) : 0;
    env.nitrogen_permille=std::max<bodyplan::I>(0,I(1000*(1-o2))-9-env.carbon_ppm/1000);
    q.add("rainMm",rain,Source::derived,"mm/yr");
    p.orbitMilliAU=1000*a;
    p.eccentricityPermille=1000*e;
    return p;
}

// The planet's conditions as the keys of a `world` request (other methods take them too).
inline std::string request(const Planet& p) {
    const auto& e=p.env;
    auto n=[](double v) { return std::to_string(std::llround(v)); };
    return "{\"gravityMilliG\":"+n(double(e.gravity_mg))+",\"pressurePa\":"+n(double(e.pressure_Pa))+
        ",\"oxygenPermille\":"+n(double(e.oxygen_permille))+",\"temperatureC\":"+n(double(e.temperature_C))+
        ",\"lightPermille\":"+n(double(e.light_permille))+",\"redPermille\":"+n(double(e.red_permille))+
        ",\"radiationPermille\":"+n(double(e.radiation_permille))+",\"magneticPermille\":"+n(double(e.magnetic_permille))+
        ",\"oceanPermille\":"+n(double(e.ocean_permille))+",\"rainMm\":"+n(double(e.rain_mm))+
        ",\"locked\":"+n(double(e.locked))+",\"carbonDioxidePpm\":"+n(double(e.carbon_ppm))+
        ",\"orbitMilliAU\":"+n(p.orbitMilliAU)+",\"eccentricityPermille\":"+n(p.eccentricityPermille)+
        ",\"dayHours\":"+n(p.dayHours)+",\"tiltTenths\":"+n(p.tiltTenths)+"}";
}

// Shortest round-trip-safe decimal with 4 significant digits, fixed for every platform.
inline std::string number(double v) {
    if (!std::isfinite(v)) return "null";
    char b[64];
    const double a=std::fabs(v);
    if (a!=0 && (a<1e-3 || a>=1e7)) std::snprintf(b,sizeof b,"%.4g",v);
    else std::snprintf(b,sizeof b,"%.*f",a>=1000 ? 0 : a>=100 ? 1 : a>=10 ? 2 : 3,v);
    return b;
}
} // namespace aiverse::genesis::exoplanet

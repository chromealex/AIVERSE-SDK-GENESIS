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
//   body       Earth-like rock on the curves of Zeng et al. (2016); a radius above
//              that line is water, then a gas envelope (no surface)
//   zone       habitable-zone edges S_eff(T_eff) and the runaway edge for
//              0.1-5 Earth masses as published (Kopparapu et al. 2014)
//   air kept   cumulative XUV against escape velocity^4: the cosmic shoreline
//              (Zahnle & Catling 2017); XUV saturated at 1e-3 L_bol, then
//              t^-1.23 (Ribas et al. 2005), saturation longer for small stars;
//              measured X-ray (King et al. 2018 EUV) sets today's output;
//              a global magma ocean hides its volatiles in the melt (Nguyen
//              et al. 2026)
//   water      energy-limited loss ~ XUV R^3 / M^2, Mars calibrated (~85 % lost)
//   CO2        carbonate-silicate weathering balances outgassing (Walker et al.
//              1981; Abbot et al. 2012 temperature and runoff terms)
//   climate    radiative-convective column (ExoplanetColumn.h): H2O, CO2,
//              CH4 bands on a moist adiabat; shortwave in 14 bands (RRTMG-SW
//              tables: Rayleigh, vapour, CO2, ozone, clouds) under the star.s
//              own spectrum; the warm stable state is kept (a young planet
//              starts hot); lines from HITRAN, clouds from Earth's measured
//              radiation budget (CERES), not tuned to any planet's temperature;
//              checked on Earth, Mars, Venus, THAI TRAPPIST-1e (docs/validation.md)
//   locked     day-night heat redistribution (Koll 2022)
//   CH4        biogenic methane against oxygen, solved with the climate
//   O2         oxygenic photosynthesis: photons of 400-750 nm (chlorophyll a
//              to far-red chlorophyll f) set how fast the air oxidises; Earth
//              took ~3.9 Gyr after life to reach 21 %
//   spin       tidal locking time (Gladman et al. 1996) against the age
//   system     more stars (Input::companions) and a planet the body circles as a
//              moon (Input::host): stable orbits, mixed light, X-ray of every star,
//              eclipses, light and heat of the planet, tides (ExoplanetSystem.h)
//
// Smooth in every input: no planet is looked up by name, and Earth's own
// numbers give Earth's air, climate and so Earth's life. Doubles with only
// +, -, *, /, sqrt and the portable exp/log of DetMath.h, so every platform and
// both numeric modes give the same reply.
#include "ExoplanetInterior.h"
#include "BodyPlan.h"
#include "DetMath.h"
#include "ExoplanetColumn.h"
#include "ExoplanetEnvelope.h"
#include "ExoplanetSolvent.h"
#include "ExoplanetSystem.h"
#include "ExoplanetTide.h"
#include "Spin.h"
#include "ExoplanetTracks.h"
#include "Pigment.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet {
inline constexpr double unknown=std::numeric_limits<double>::quiet_NaN();
inline bool known(double x) { return !std::isnan(x); }

// A catalogue value's one-sigma error, minus and plus (asymmetric as published).
struct Spread { double minus=0, plus=0; };

// Another star of the system. Its orbit is against everything inside it: closer
// in than the planet, the planet circles both; further out, only its own star.
struct Companion {
    double massSun=unknown, teffK=unknown, luminositySun=unknown, radiusSun=unknown;
    double semiMajorAU=unknown, periodDays=unknown, eccentricity=unknown;
};
// The planet a moon circles. The Input's body is then the moon, its semiMajorAU,
// periodDays and eccentricity stay the planet's orbit round the star.
struct Host {
    double massEarth=unknown, radiusEarth=unknown;                          // of the planet
    double distanceKm=unknown, periodDays=unknown, eccentricity=unknown;    // the moon's orbit
    double bondAlbedo=unknown, internalWm2=unknown;                         // of the planet
    bool retrograde=false;
};

// Catalogue values. NaN: not measured. Units are those of the NASA Exoplanet
// Archive (st_teff, st_lum as a ratio, pl_orbsmax, pl_bmasse, pl_rade...).
struct Input {
    std::string name;
    // Star.
    double teffK=unknown, luminositySun=unknown, radiusSun=unknown, massSun=unknown, ageGyr=unknown;
    // The age to model the planet at (default: ageGyr, when the star was measured).
    // The star brightens with age; air, water, carbon and oxygen follow.
    double atAgeGyr=unknown;
    // Orbit.
    double semiMajorAU=unknown, periodDays=unknown, eccentricity=unknown;
    // Planet. minimumMassEarth is m sin i from radial velocities.
    double massEarth=unknown, minimumMassEarth=unknown, radiusEarth=unknown;
    double rotationHours=unknown, tiltDeg=unknown;
    int locked=-1;                      // -1 derive, 0 spinning, 1 tidally locked
    std::uint64_t spinSeed=0;           // which of the possible days and leans an unmeasured planet gets (Spin.h); 0: by its name
    // Surface, when measured (Solar System planets).
    double pressurePa=unknown, carbonDioxidePpm=unknown, oxygenPpm=unknown;
    // Hydrogen in the air (ppm of the surface pressure), when measured or
    // posed: H2 pairs with N2, CO2 and itself absorb the far infrared
    // (ExoplanetPairs.h; early Mars, Titan, hydrogen greenhouses).
    double hydrogenPpm=unknown;
    // Abiotic methane (ppm of the surface pressure), when measured (Titan 5.7 %
    // at the ground; Niemann et al. 2010): it condenses where the air is cold
    // and pairs with N2 in the far infrared. Biogenic methane comes on top.
    double methanePpm=unknown;
    // Share of the absorbed sunlight taken up by a high haze that is clear in
    // the infrared, when measured (Titan ~0.5: 80 % of the light absorbed, 40 %
    // of it below 80 km; Tomasko et al. 2008). It heats the upper air, which
    // sends half of it back to space: the anti-greenhouse (McKay et al. 1991).
    double hazeAbsorbedShare=unknown;
    double temperatureC=unknown, bondAlbedo=unknown, oceanPermille=unknown, magneticPermille=unknown;
    // Reflectance of the bare ground under the air (not the planet's Bond
    // albedo): clouds, ice and the Rayleigh layer still come on top. For model
    // intercomparisons with a prescribed surface (THAI: 0.3 rock, 0.06 sea).
    double surfaceAlbedo=unknown;
    // Venus-type air, when measured: water vapour of a dry air (ppm, Venus ~30,
    // Bezard & de Bergh 2007) and a sulfuric-acid cloud deck (1 = Venus's,
    // ExoplanetCloud.h; only 0 or 1: the deck's temperature floor in the column
    // is for an optically thick deck). Not derived on other planets yet.
    double distancePc=unknown;          // to the star: only the counts of observations need it (ExoplanetForecast.h, ExoplanetWater.h)
    double waterVapourPpm=unknown, acidClouds=unknown;
    // Volatiles: Earth oceans of water before losses; atmosphere inventory vs Earth.
    double waterOceans=unknown, volatilesPermille=unknown;
    // Biology. The red edge of oxygenic photosynthesis: 750 nm is Earth's
    // (chlorophyll f); up to 1100 nm imagines pigments that use the near infrared
    // with more photons per O2 (Wolstencroft & Raven 2002).
    double photosynthesisEdgeNm=750;
    // derived: the planet keeps what the shoreline and water loss leave;
    // retained: assume it kept an Earth-like atmosphere and ocean (a what-if).
    bool retained=false;
    // youngWaterLoss: take the water lost in the young star's bright phase out of the oceans
    // (early(); off by default: always reported as youngRunawayMyr, youngWaterLossOceans).
    bool youngWaterLoss=false;
    // inventoryNow: waterOceans and volatilesPermille are what the planet has today, not what it was born with, and
    // all the water there is, whatever the density says (without it a planet too light for rock gets the water that
    // makes it so light). No more of either than such a body can hold is taken: holds().
    bool inventoryNow=false;
    // lifeless: the same planet had life never started (ExoplanetLifeless.h): no
    // photosynthesis, no biogenic methane, and rock weathering without roots,
    // soils and microbes at `bareWeathering` of its rate with them (Berner &
    // Kothavala 2001: 0.25 before land plants; 0.5 in COPSE, down to 0.01-0.1 in
    // Schwartzman & Volk 1989), so more CO2 stays in the air.
    bool lifeless=false;
    double bareWeathering=0.25;
    // hycean: pose the hypothesis of a thin hydrogen air over a water ocean
    // (Madhusudhan et al. 2021) instead of a deep envelope. Only the layer is
    // posed (1 bar unless pressurePa is given, Earth's CO2 unless given, the
    // rest H2): the ocean's temperature, whether it stays liquid and the life
    // come from the same column and rules as on every planet. The reply also
    // scans the layer's pressure for the thickest that keeps the ocean liquid.
    bool hycean=false;
    // The cosmic shoreline r = scale (v_esc / v_earth)^exponent / XUV dose
    // (Earth's r = scale). Not request keys: fitted by
    // tools/validation/Shoreline.cpp on 13 JWST/Spitzer bare rocks, Mercury,
    // the Moon, Mars, Earth, Venus and the lava worlds 55 Cnc e and TOI-561 b:
    // 18 of 20 right held out (docs/validation.md); was 4.2 and 4, then 2.0,
    // 2.5 and 2 before magma oceans.
    double shorelineScale=2.82, shorelineExponent=3.25;
    double saturationExponent=2.5;      // XUV saturation lasts 0.1 Gyr M^-exponent
    // The star's measured X-ray luminosity today (erg/s, ~0.1-2.4 keV, log10),
    // when an X-ray telescope has seen it; xrayLimit: only an upper limit. The
    // EUV, which no telescope sees for other stars, is scaled from it (King et
    // al. 2018); it sets today's XUV (Exoplanet.h, activity()).
    double logXrayErgS=unknown;
    // The star's flare frequency: log nu = flareIntercept - flareSlope log E, nu flares per day
    // with bolometric energy >= E erg (catalogue fits: Howard et al. 2018, Glazer et al. 2020).
    double flareSlope=unknown, flareIntercept=unknown;
    bool xrayLimit=false;
    bool xrayHistory=false;             // also anchor the lifetime dose on it (scores worse)
    // Air dissolved in a global magma ocean per unit in the air: escape reaches
    // only the air, the melt gives back what is lost (Nguyen et al. 2026).
    double meltShield=400;
    double keptShare=unknown;           // calibration only: impose the kept share of the air
    double cloudCover=unknown;          // overcast share of a planet with an ocean (Earth ~0.49), posed: a drier one keeps less of it
    std::vector<Companion> companions;  // the other stars of the system (ExoplanetSystem.h)
    std::vector<Host> host;             // one entry: the body is a moon of this planet
    double starMetals=unknown;          // iron of the star against the Sun's, [Fe/H], dex: what its planets are made of (Lithos.h)
    double volcanism=unknown;           // posed: outgassing against what the mass and the age give (1)
    // Published one-sigma errors by request key (starTemperatureK, massEarth...):
    // the `uncertainty` option samples them (ExoplanetUncertainty.h). The model
    // itself reads only the values above.
    std::map<std::string,Spread> errors;
    // Where a catalogue value comes from when it is not the planet's main
    // reference (the star's age, its X-ray): by reply key (ageGyr, eccentricity,
    // xuvTodayPerBolPpm...). The reply cites it instead of the entry's reference.
    std::map<std::string,const char*> cites;
};

enum class Source { observed, derived, assumed };
inline const char* name(Source s) { return s==Source::observed ? "observed" : s==Source::derived ? "derived" : "assumed"; }

struct Quantity {
    const char* key;
    double value;
    Source source;
    const char* unit;
};

// The furthest stage of life the conditions allow (not a claim that it is there: ExoplanetOdds.h).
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

// What each level of life needs. One set of limits for the verdict's `stage`, the
// samples of ExoplanetUncertainty.h, the chances of ExoplanetOdds.h, the clocks of
// ExoplanetBiosphere.h and the groups of ExoplanetOrganisms.h.
namespace limits {
inline constexpr double lifeK=273.15+122;       // the hottest known growth (Takai et al. 2008)
inline constexpr double animalK=273.15+50;      // the hottest animals (Clarke 2014)
inline constexpr double animalCo2Pa=5070;       // fish die acutely at 0.03-0.05 bar (Schwieterman et al. 2019)
inline constexpr double largeAnimalO2Pa=2100;   // ~10 % of today's (Catling et al. 2005)
inline constexpr double photosynthesis=0.02;    // oxygenic productivity, share of Earth's
}
// Which of those needs a planet meets now. A temperature limit is met if any part of the
// surface meets it. No dates of Earth's history here: the stage adds them, the odds
// put a waiting time in their place.
struct Allows {
    bool life=false;                    // liquid water at the surface, no hotter than 122 C
    bool photosynthesis=false;          // and light enough for oxygenic photosynthesis
    bool animalAir=false;               // CO2 and heat within the limits of Earth's animals (O2 apart)
    bool animals=false;                 // photosynthesis, animalAir and O2 for large animals
};

// One conclusion and why: the numbers that decided it and where the physics comes from.
struct Reason {
    const char* topic;
    std::string text;
    std::vector<const char*> sources;
};
// What life would be made of here: the liquid it would use, the temperature
// class of its chemistry, how fast it would run and which light it would catch.
struct Biochemistry {
    const char* solvent="none";          // water, water-under-ice, ammonia-water, methane-ethane, none
    const char* temperatureClass="";     // psychrophile, mesophile, thermophile, hyperthermophile
    bool speculative=false;              // no known life uses it
    const char* alternative="";          // a speculative surface liquid besides water under the ice
    double beltC=0;                      // where producers would live
    double paceEarth=0;                  // metabolic rate vs Earth's producer belt, 22.5 C (Arrhenius, 0.65 eV)
    double pigmentPeakNm=0;              // the star's photon peak (top of the air, Wien)
    pigment::Result leaf;                // pigments placed by the light at the ground (Pigment.h)
    std::string chemistry;
};

struct Planet {
    std::string name;
    std::vector<Quantity> quantities;     // every number with its provenance, in order
    std::vector<std::string> notes;       // the reasoning, for people
    std::vector<Reason> why;              // every conclusion with its numbers and sources
    Biochemistry biochemistry;
    // Every liquid life could use, ranked, and the places life could be (ExoplanetSolvent.h).
    std::vector<SolventState> solvents;
    std::vector<Habitat> habitats;
    // Values for the life models.
    bodyplan::Environment env;
    double tiltTenths=234, dayHours=24, orbitMilliAU=1000, eccentricityPermille=17;
    // Verdict.
    const char* surface="rocky";          // rocky, water-world, envelope
    const char* climate="temperate";      // temperate, frozen, runaway, airless, envelope
    bool liquidWater=false;
    Stage stage=Stage::none;
    Allows allows;
    double habitablePermille=0;           // liquid-water share of the surface, rough
    double photosynthesisPermille=0;      // oxygenic productivity vs Earth
    // Several stars, a moon's planet: what the reply says about them.
    struct Sun { double teffK=0, massSun=0, luminositySun=0; orbits::Body orbit; double fluxEarth=0; bool remnant=false; };
    std::vector<Sun> suns;                // at the modelled age; one entry for a single star
    orbits::Room room;                    // the star that limits the orbit
    bool orbitStable=true;                // false: no such orbit lasts, so the verdict is no life
    bool moon=false;
    double lightK=0;                      // the colour temperature of all the starlight together
    bool landPlants=true;                 // false: producers stay in the water (no ozone against the star's UV)
};

namespace detail {
using dmath::exp;
using dmath::log;
using dmath::pow;
inline constexpr double sigma=5.670374419e-8, solarK=5772, earthFlux=1361, pi=3.14159265358979323846;
inline constexpr double earthPa=101325, earthCo2Pa=420e-6*101325, earthAgeGyr=4.57;
inline constexpr double earthKg=5.972e24, oceanKg=1.39e21, iceSafeK=170;      // colder than the snow line of a young disc ice does not leave (Hayashi 1981, PThPS 70, 35)
inline constexpr double c2=0.014387769;           // second radiation constant, m K
inline constexpr double lifeFromGyr=0.7, oxygenicFromGyr=1.5;   // Dodd et al. 2017; Planavsky et al. 2014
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

// Kopparapu et al. (2014) eq. 4, Table 1 (the values of the HZ calculator):
// S_eff = S0 + a T + b T^2 + c T^3 + d T^4, T = T_eff - 5780 K, fitted for
// 2600..7200 K. The runaway edge for 0.1, 1 and 5 Earth masses; the outer
// edges do not depend on the mass. Taken as published: no 3D factor
// (docs/validation.md, "habitable zone", checks this edge against the column).
struct Edge { double s0,a,b,c,d; };
inline constexpr Edge recentVenus{1.776,2.136e-4,2.533e-8,-1.332e-11,-3.097e-15};
inline constexpr Edge runawayLight{0.99,1.209e-4,1.404e-8,-7.418e-12,-1.713e-15};     // 0.1 M_earth
inline constexpr Edge runaway{1.107,1.332e-4,1.58e-8,-8.308e-12,-1.931e-15};            // 1 M_earth
inline constexpr Edge runawayHeavy{1.188,1.433e-4,1.707e-8,-8.968e-12,-2.084e-15};    // 5 M_earth
inline constexpr Edge maxGreenhouse{0.356,6.171e-5,1.698e-9,-3.198e-12,-5.575e-16};
inline constexpr Edge earlyMars{0.32,5.547e-5,1.526e-9,-2.874e-12,-5.011e-16};
inline double seff(const Edge& e,double teff) {
    const double t=clampd(teff,2600,7200)-5780;
    return e.s0+t*(e.a+t*(e.b+t*(e.c+t*e.d)));
}
// The runaway edge of a planet of `mass` Earth masses: the three published
// fits, linear in log mass between them, the end fits held outside 0.1..5.
inline double runawayEdge(double mass,double teff) {
    const double x=log(clampd(mass,0.1,5));
    if (x<=0) return seff(runaway,teff)+x/log(10.0)*(seff(runaway,teff)-seff(runawayLight,teff));
    return seff(runaway,teff)+x/log(5.0)*(seff(runawayHeavy,teff)-seff(runaway,teff));
}

// Where a flux lies. Conservative zone: runaway greenhouse .. maximum CO2
// greenhouse, limits of climate models. Optimistic zone: recent Venus .. early
// Mars, empirical (no liquid water on Venus for the last 1 Gyr, water on Mars
// 3.8 Gyr ago), as named in Kopparapu et al. (2013). It contains the
// conservative one at every star temperature and mass of the fits.
struct Zone {
    double conservativeInner=0, conservativeOuter=0, optimisticInner=0, optimisticOuter=0;   // S_earth
    bool conservative(double s) const { return s<=conservativeInner && s>=conservativeOuter; }
    bool optimistic(double s) const { return s<=optimisticInner && s>=optimisticOuter; }
    const char* name(double s) const { return conservative(s) ? "conservative" : optimistic(s) ? "optimistic" : "outside"; }
    // Which way out of the conservative zone: "hot", "cold" or "" inside it.
    const char* side(double s) const { return s>conservativeInner ? "hot" : s<conservativeOuter ? "cold" : ""; }
};

// XUV: saturated at 1e-3 of the bolometric light until t_sat, then t^-1.23
// (Ribas et al. 2005). Saturation lasts ~0.1 Gyr for the Sun and longer for
// small stars (Jackson et al. 2012; West et al. 2008 activity lifetimes of
// late M dwarfs of several Gyr): t_sat = 0.1 Gyr M^-q, at most 7 Gyr, q = 2.5
// fitted with the shoreline (docs/validation.md).
inline double saturation(double massSun,double exponent=2) { return clampd(0.1*pow(massSun,-exponent),0.03,7); }
// After saturation the output falls as t^-beta (1.23 for the Sun).
inline double xuvTotal(double age,double tsat,double beta=1.23) {      // Gyr of saturated output
    if (age<=tsat) return age;
    if (std::fabs(beta-1)<1e-6) return tsat*(1+log(age/tsat));
    return tsat+tsat/(beta-1)*(1-pow(age/tsat,1-beta));
}
inline double xuvNow(double age,double tsat,double beta=1.23) { return age<=tsat ? 1 : pow(age/tsat,-beta); }

// Measured X-ray luminosity -> X-ray + EUV over the bolometric light. The EUV
// (0.0136-0.1 keV) from the X-ray (0.1-2.4 keV) surface flux, King et al.
// (2018) table 4: F_EUV / F_X = 460 F_X^-0.425 (erg/s/cm2); it gives the
// Sun 3.7e-6 and TRAPPIST-1 7.4e-4 (Wheatley et al. 2017: 6-9e-4).
inline double xuvPerBol(double logLx,double lumSun,double radSun) {
    const double lx=pow(10.0,logLx), r=radSun*6.957e10, fx=lx/(4*pi*r*r);
    return lx*(1+460*pow(fx,-0.425))/(lumSun*3.828e33);
}
// The Sun over its cycle: 10^26.8..10^27.9 erg/s in the ROSAT band (Judge,
// Solomon & Ayres 2003); the middle in log.
inline constexpr double sunLogXray=27.35;
// The star's XUV track in the model's units (1 = saturated, then t^-beta).
// Measured X-ray gives today's output: the Sun's present output sits at
// xuvNow(4.57, 0.1), so a star at n times the Sun's XUV / L_bol is at
// n xuvNow(4.57, 0.1) (`today`). An upper limit counts only when it is below
// the estimate. The lifetime dose stays on the mass scaling: it is set by the
// saturated youth, which today's quiet does not date (fully convective M
// dwarfs stay active for Gyr, then spin down fast, Pass et al. 2022), and one
// X-ray epoch varies up to ~8 times (LTT 1445 A). With Input::xrayHistory the
// track is anchored on today instead: still saturated (n >= 1) the level is
// n; past saturation the decline is the power law from saturation down to
// n; saturated by the scaling but measured below it, t_sat = age n^(1/1.23).
// That scores worse in leave-one-out (docs/validation.md).
// `floor`: a star that a close companion keeps spinning never falls below it (orbits::activityFloor).
struct Track { double tsat=0.1, level=1, beta=1.23, today=-1, perBol=0, floor=0; bool measured=false, limit=false; };
inline double activityNow(const Track& t,double age) { return std::max(xuvNow(age,t.tsat,t.beta),t.floor); }
inline double activityTotal(const Track& t,double age) {
    const double meets=t.floor>0 ? t.tsat*pow(t.floor,-1/t.beta) : 0;
    return t.floor>0 && age>meets ? xuvTotal(meets,t.tsat,t.beta)+t.floor*(age-meets) : xuvTotal(age,t.tsat,t.beta);
}
inline Track activity(const Input& in,double teff,double lum,double mstar,double now) {
    Track t;
    t.tsat=saturation(mstar,in.saturationExponent);
    if (!known(in.logXrayErgS)) return t;
    const double rad=known(in.radiusSun) ? in.radiusSun : std::sqrt(lum)*(solarK/teff)*(solarK/teff);
    t.perBol=xuvPerBol(in.logXrayErgS,lum,rad);
    const double n=t.perBol/xuvPerBol(sunLogXray,1,1)*xuvNow(earthAgeGyr,saturation(1));
    t.limit=in.xrayLimit;
    if (in.xrayLimit && n>=xuvNow(now,t.tsat)) return t;
    t.measured=!in.xrayLimit;
    t.today=n;
    if (!in.xrayHistory) return t;
    if (n>=1) { t.level=n; t.tsat=std::max(now,t.tsat); }
    else if (now>t.tsat) t.beta=clampd(log(1/n)/log(now/t.tsat),0.3,5);
    else t.tsat=now*pow(n,1/1.23);
    return t;
}

// Flares: a power-law frequency log nu = b - s log E (nu per day of flares >= E erg, bolometric).
// Energy is counted from 10^30.5 to 10^34 erg (Tilley et al. 2019's range; Proxima's largest seen
// is 10^33.5). Proxima Centauri, with its superflare: s = 0.98, b = 30.6 (Howard et al. 2018);
// TRAPPIST-1: s = 0.61, b = 18.1 (Glazer et al. 2020).
namespace flare {
inline constexpr double proximaSlope=0.98, proximaIntercept=30.6, proximaAU=0.04848;
inline constexpr double lowErg=3.1622776601683795e30, highErg=1e34;
// Flares per day with energy >= e.
inline double rate(double s,double b,double e) { return pow(10.0,b-s*log10(e)); }
// Flare energy per day between lowErg and highErg, per AU^2 at distance aAU: the integral of E dnu.
inline double dose(double s,double b,double aAU) {
    const double k=pow(10.0,b);
    const double e=std::fabs(1-s)<1e-6 ? s*k*log(highErg/lowErg) : s*k/(1-s)*(pow(highErg,1-s)-pow(lowErg,1-s));
    return e/(aAU*aAU);
}
}
// The young star's bright phase (pre-main sequence): a planet that is below the runaway edge today
// may have been above it while the star contracted, with its water in the air where XUV splits
// it and hydrogen escapes (Luger & Barnes 2015). L(t) from the BHAC15 tracks (ExoplanetTracks.h)
// scaled to the star's luminosity today; T_eff(t) from the tracks sets the runaway edge
// (Kopparapu et al. 2014, this planet's mass, non-locked as in Barnes et al. 2016). From
// 10 Myr (disc gone, as in Bourrier et al. 2017) until the planet leaves the runaway, energy-limited
// escape of hydrogen, oxygen left behind (9 kg of water per kg of hydrogen):
//   dM/dt = 9 eps pi F_XUV R^3 / (G M), eps = 0.15, F_XUV = 1e-3 L(t) / (4 pi a^2 sqrt(1-e^2))
// on the star's own XUV track (saturated until t_sat, then t^-beta). That is the capacity. The
// loss itself follows Luger & Barnes 2015 (their eqs 5-8, 13): hydrogen at the energy-limited
// reference flux F_ref = eps F_XUV R / (4 G M m_H) drags oxygen along only when the crossover mass
// m_c reaches m_O; then F_H = F_ref / (1 + (X_O/X_H)(m_O/m_H)(m_c - m_O)/(m_c - m_H)). Below it
// oxygen stays and builds up, and hydrogen must diffuse through it:
//   F_H = min(F_ref, b g (m_O - m_H) / (k T (1 + X_O/X_H))), b = 4.8e17 T^0.75 cm^-1 s^-1, T = 400 K,
// X_H = 2/3, X_O = 1/3 (5.35 bar of O2 per Myr on an Earth, their eq 15). The cap applies at once,
// where they apply it after the first oxygen has gathered.
struct Early { double runawayMyr=0, lostOceans=0, capacityOceans=0, diffusionMyr=0, oxygenOceans=0; bool still=false; };
// Hydrogen escape from a steam atmosphere (Luger & Barnes 2015), atoms per m^2 per s.
struct SteamEscape { double reference=0, hydrogen=0, diffusion=0; bool drag=false, limited=false; };
inline SteamEscape steamEscape(double fxuv,double massEarth,double radiusEarth) {
    SteamEscape r;
    const double G=6.674e-11, k=1.380649e-23, mH=1.6735e-27, T=400, XoXh=0.5, mO=16*mH;
    const double rm=radiusEarth*6.371e6, mkg=massEarth*5.9722e24, g=G*mkg/(rm*rm);
    const double b=4.8e19*pow(T,0.75);                       // m^-1 s^-1 (4.8e17 cm^-1 s^-1)
    r.reference=0.15*fxuv*rm/(4*G*mkg*mH);
    r.diffusion=b*g*(mO-mH)/(k*T*(1+XoXh));
    const double mc=r.reference<10*b*g*mH/(k*T) ? mH+3*k*T*r.reference/(2*b*g) : 43.0/3*mH+k*T*r.reference/(6*b*g);
    r.drag=mc>=mO;
    if (r.drag) r.hydrogen=r.reference/(1+XoXh*(mO/mH)*(mc-mO)/(mc-mH));
    else { r.hydrogen=std::min(r.reference,r.diffusion); r.limited=r.diffusion<r.reference; }
    return r;
}
inline double trackAt(const float (&v)[tracks::nm][tracks::na],double m,double logAge) {
    m=clampd(m,tracks::mass[0],tracks::mass[tracks::nm-1]);
    int k=0;
    while (k<tracks::nm-2 && tracks::mass[k+1]<m) ++k;
    const double wm=(m-tracks::mass[k])/(tracks::mass[k+1]-tracks::mass[k]);
    const double x=clampd((logAge-tracks::logAge0)/tracks::logAgeStep,0,tracks::na-1.000001);
    const int i=int(x);
    const double wa=x-i;
    auto at=[&](int mk) { return v[mk][i]+wa*(v[mk][i+1]-v[mk][i]); };
    return at(k)+wm*(at(k+1)-at(k));
}
// The rest of the light of a young system: the other stars (their share of the runaway edge and
// their XUV, in the units of L / a^2) and the glow of a young giant planet on its moon (share of the edge).
struct OtherStar { double mass=1, lumNow=0, weight=0; Track track; bool remnant=false; };
struct Others {
    std::vector<OtherStar> stars;
    double hostEarth=0, hostRadiusM=0, moonM=0;      // the planet of a moon, 0: none
    double glowEarth(double ageGyr) const {          // as starlight that would heat as much (S_earth), albedo 0.3
        return hostEarth>0 ? orbits::heatW(1,0,orbits::glowW(hostEarth,ageGyr),hostRadiusM,moonM)*4/0.7/earthFlux : 0;
    }
    bool any() const { return !stars.empty() || hostEarth>0; }
};
inline double trackAt(const float (&v)[tracks::nm][tracks::na],double m,double logAge);
inline double youngLum(double mass,double starAgeGyr,double lumNow,double logAge) {
    const double logNow=log(std::max(starAgeGyr,0.011)*1e9)/log(10.0);
    return lumNow*pow(10.0,trackAt(tracks::logL,mass,logAge)-trackAt(tracks::logL,mass,logNow));
}
inline Early early(double mstar,double starAgeGyr,double lumNow,double aAU,double e,double massEarth,double radiusEarth,
                   const Track& xuvTrack,double untilGyr,const Others& others={}) {
    Early r;
    const double logNow=log(std::max(starAgeGyr,0.011)*1e9)/log(10.0);
    const double scale=lumNow/pow(10.0,trackAt(tracks::logL,mstar,logNow));
    const double G=6.674e-11, lsun=3.828e26, au=1.495978707e11, ocean=1.39e21, yr=3.15576e7;
    const double fluxOf=1/(aAU*aAU*std::sqrt(std::max(1-e*e,1e-6))), wide=1/std::sqrt(std::max(1-e*e,1e-6));
    const double rm=radiusEarth*6.371e6, mkg=massEarth*5.9722e24;
    const double logEnd=log(std::max(untilGyr,0.011)*1e9)/log(10.0);
    const double step=0.002;
    double lt=7.0;   // 10 Myr
    bool was=false;
    for (;lt<logEnd;lt+=step) {
        const double L=scale*pow(10.0,trackAt(tracks::logL,mstar,lt+step/2));
        const double edge=runawayEdge(massEarth,trackAt(tracks::teff,mstar,lt+step/2));
        if (!others.any()) { if (L*fluxOf<=edge) break; }
        else {
            double share=L*fluxOf/edge+others.glowEarth(pow(10.0,lt+step/2)/1e9)/edge;
            for (const auto& o : others.stars) {
                const double l=o.remnant ? o.lumNow : youngLum(o.mass,starAgeGyr,o.lumNow,lt+step/2);
                share+=l*o.weight*wide/runawayEdge(massEarth,trackAt(tracks::teff,o.mass,lt+step/2));
            }
            if (share<=1) break;
        }
        was=true;
        const double t=pow(10.0,lt), dt=pow(10.0,lt+step)-t, tg=pow(10.0,lt+step/2)/1e9;
        const double decay=std::max(tg<=xuvTrack.tsat ? 1 : pow(tg/xuvTrack.tsat,-xuvTrack.beta),xuvTrack.floor);
        double fx=1e-3*xuvTrack.level*decay*L*lsun*fluxOf/(4*pi*au*au);
        for (const auto& o : others.stars) if (!o.remnant)
            fx+=1e-3*activityNow(o.track,tg)*youngLum(o.mass,starAgeGyr,o.lumNow,lt+step/2)*lsun*o.weight*wide/(4*pi*au*au);
        r.capacityOceans+=9*0.15*pi*fx*rm*rm*rm/(G*mkg)*dt*yr/ocean;
        const auto esc=steamEscape(fx,massEarth,radiusEarth);
        r.lostOceans+=9*esc.hydrogen*1.6735e-27*4*pi*rm*rm*dt*yr/ocean;
        // Oxygen the lost water left behind, in oceans' worth: half an atom per
        // hydrogen, less what a fast wind dragged out with it.
        const double left=std::max(0.0,1-(esc.reference-esc.hydrogen)/(8*std::max(esc.hydrogen,1e-30)));
        r.oxygenOceans+=left*9*esc.hydrogen*1.6735e-27*4*pi*rm*rm*dt*yr/ocean;
        if (esc.limited) r.diffusionMyr+=dt/1e6;
    }
    r.still=lt<logEnd ? false : was;
    r.runawayMyr=was ? pow(10.0,std::min(lt,logEnd))/1e6 : 0;
    return r;
}
// Earth oceans of water a steam air loses between two ages on the main sequence
// (Gyr): the escape of early() with the star's light lum0 x bright(t).
template<class Bright>
inline double steamLost(double lum0,Bright&& bright,double aAU,double e,double massEarth,double radiusEarth,const Track& xuvTrack,double from,double to,const Others& others={}) {
    if (!(to>from)) return 0;
    const double lsun=3.828e26, au=1.495978707e11, ocean=1.39e21, yr=3.15576e7, rm=radiusEarth*6.371e6;
    constexpr int n=200;
    const double step=log(to/from)/n;
    double lost=0;
    for (int i=0;i<n;++i) {
        const double t=from*exp((i+0.5)*step), dt=from*(exp((i+1)*step)-exp(i*step));
        double fx=1e-3*xuvTrack.level*activityNow(xuvTrack,t)*lum0*bright(t)*lsun/(4*pi*au*au*aAU*aAU*std::sqrt(std::max(1-e*e,1e-6)));
        for (const auto& o : others.stars) if (!o.remnant)
            fx+=1e-3*activityNow(o.track,t)*o.lumNow*lsun*o.weight/(4*pi*au*au*std::sqrt(std::max(1-e*e,1e-6)));
        lost+=9*steamEscape(fx,massEarth,radiusEarth).hydrogen*1.6735e-27*4*pi*rm*rm*dt*1e9*yr/ocean;
    }
    return lost;
}
// Dry peridotite solidus at 1 bar, 1120 C (Hirschmann 2000).
inline constexpr double solidusK=1393;

// Water's triple point: no liquid water at a lower pressure.
inline constexpr double waterTriplePa=611;
// Boiling point of water at pressure p (same relation, 373 K at 1 atm).
inline double boiling(double p) { return 1/(1/373.15-log(std::max(p,612.0)/earthPa)/5420); }
// Snow and sea ice raise the albedo below ~262 K (smooth). Ice absorbs the near
// infrared, so under a red star it brightens the planet less (Shields et al. 2013).
inline double ice(double T) { return 1/(1+exp((T-262)/5)); }
inline double iceAlbedo(double red) { return 0.25*clampd(1-1.2*(red-0.5),0.2,1.2); }
// Skin (stratosphere) temperature of an air absorbing `asr` W/m2: (ASR / 2 sigma)^1/4.
inline double skin(double asr) { return std::sqrt(std::sqrt(std::max(asr,1e-3)/sigma*0.5)); }
// Heat redistribution on a tidally locked planet (Koll 2022, eq. 10):
// f = 2/3 - 5/12 X / (k + X), X = tau^1/3 (p / 1 bar)^2/3 (T_eq / 600 K)^-4/3,
// k ~ 2. f = 2/3 is a bare rock (no transport), 1/4 a uniform planet. The
// day side then runs (4 f)^1/4 times the mean; the substellar point another
// ~10 % above the day-side mean when nothing carries heat away. Dry scaling:
// a moist air also moves latent heat, so it is an upper bound on the contrast.
inline double redistribution(double tau,double pPa,double asr) {
    const double teq=std::sqrt(std::sqrt(std::max(asr,1e-3)/sigma));
    const double x=pow(std::max(tau,1e-9),1.0/3)*pow(std::max(pPa,1e-3)/1e5,2.0/3)*pow(teq/600,-4.0/3);
    return 2.0/3-5.0/12*x/(2+x);
}
inline double lockedDay(double tau,double pPa,double asr) {
    const double f=redistribution(tau,pPa,asr);
    return std::sqrt(std::sqrt(4*f))*(1+0.107*(f-0.25)/(5.0/12));
}
// Share of the evenly spread heat that reaches the night, eps = X / (2 + X):
// f = 2/3 - 5/12 eps is the day side as a distant observer sees it, weighted
// towards the substellar point, so 2 - 4 f is not what is left for the night
// (it goes to zero at eps = 0.4 already). The night side sends out eps / 4 of
// the starlight, eps^1/4 of the mean temperature (Cowan & Agol 2011, eqs 4-5).
inline double nightShare(double tau,double pPa,double asr) {
    return clampd((2.0/3-redistribution(tau,pPa,asr))*12/5,0,1);
}
inline double lockedNight(double tau,double pPa,double asr) { return std::sqrt(std::sqrt(nightShare(tau,pPa,asr))); }
// Average over the sphere of the temperature, against the mean. The same field
// place by place: the ground at zenith angle z sends out eps / 4 + (1 - eps) cos z
// of the starlight; its disc average is f above, its sphere average 1/4.
inline double lockedArea(double tau,double pPa,double asr) {
    const double e=nightShare(tau,pPa,asr), night=std::sqrt(std::sqrt(e)), hot=4-3*e;
    const double day=e>0.9999 ? 1 : (hot*std::sqrt(std::sqrt(hot))-e*night)/(5*(1-e));
    return (day+night)/2;
}
// Clouds from Earth's measured radiation budget, not from its temperature
// (CERES EBAF Ed4.0, Loeb et al. 2018, 2005-2015 means of 340.0 W/m2 incoming):
// clouds reflect 45.8 W/m2 more sunlight than the clear sky and cut the
// clear-sky emission of 268.1 W/m2 by 27.9 W/m2. A water planet carries them in
// proportion to its wetness; a dry one has none. No cloud feedback: cover and
// cloud reflection stay Earth's at every temperature. What a cloud reflects depends on the
// star: the shortwave tables (ExoplanetColumn.h, RRTMG-SW) hold a liquid deck,
// whose drops and the vapour above them absorb the near infrared of a red star.
inline constexpr double cloudShortwave=45.8/340.0;
inline constexpr double cloudLongwave=27.9/268.1;
// Ozone column vs Earth's from the O2 share (Segura et al. 2003: ~40 % at 1 %
// of today's O2, ~60 % at 10 %), the oxygen axis of the shortwave tables.
inline double ozone(double o2Share) { return o2Share>0 ? clampd(pow(o2Share/0.2095,0.2),0,1) : 0; }
struct Shortwave { double ground=0, cover=0; };
// Ground reflectance from Earth's measured clear-sky albedo (53.3 / 340 W/m2,
// same source) and the cloud cover that gives Earth's 45.8 W/m2 of cloud
// reflection, both on today's Earth column under the Sun (~0.15 and ~0.5).
inline const Shortwave& earthShortwave() {
    static const Shortwave value=[] {
        column::Air a;
        a.surfaceK=288.15; a.backgroundPa=earthPa-earthCo2Pa; a.co2Pa=earthCo2Pa; a.g=9.80665; a.wet=1;
        const auto star=column::starBands(solarK);
        const double iceNow=iceAlbedo(0.5)*ice(288.15);
        double lo=0, hi=1;
        for (int i=0;i<50;++i) {
            const double m=(lo+hi)/2;
            (column::reflect(a,1,m+iceNow,solarK,star).clear<53.3/340.0 ? lo : hi)=m;
        }
        Shortwave s;
        s.ground=(lo+hi)/2;
        const auto r=column::reflect(a,1,s.ground+iceNow,solarK,star);
        s.cover=cloudShortwave/(r.overcast-r.clear);
        return s;
    }();
    return value;
}
inline double groundAlbedo() { return earthShortwave().ground; }
// Day-side clouds of a tidally locked water planet: convection under the star
// builds a cloud deck that thickens with the stellar flux and shields the day
// side (Yang, Cowan & Abbot 2013). Its cover is fitted on the cloud-permitting
// simulations of Yang et al. (2023): TRAPPIST-1e (900 W/m2, albedo 0.18) and
// K2-72e (1510 W/m2, 0.37), not on the GCMs with parameterised clouds (THAI,
// CAM3, ExoCAM), which reflect more and are the check (tools/validation/Clouds.cpp).
inline constexpr double lockedCoverAt900=0.398, lockedCoverPerKw=0.679;
// Free-tropospheric relative humidity of a locked planet's night side (Yang &
// Abbot 2014, Table 1, from CAM3): it dries the radiator fin.
inline constexpr double nightHumidity=0.30;
inline double lockedCover(double fluxWm2) {
    return clampd(lockedCoverAt900+lockedCoverPerKw*(fluxWm2-900)/1000,0,1);
}
// Silicate weathering vs Earth at the same CO2: temperature (activation) and runoff.
inline double weathering(double T,double land) {
    const double dT=T-288.15;
    return (0.1+0.9*clampd(land/0.29,0,1.5))*exp(0.09*dT)*pow(std::max(1+0.045*dT,0.05),0.65);
}
// Oxygen rise: slow for most of the time (Earth's Proterozoic), then fast.
inline double logistic(double x) { const double x2=x*x, x4=x2*x2, x8=x4*x4; return x8/(1+x8); }
inline double warmth(double c) { return std::max(0.0,1-(c-20)*(c-20)/3600); }

// The literature behind each step (cited in `why`).
namespace ref {
inline constexpr const char* kippenhahn="Kippenhahn, Weigert & Weiss 2012, Stellar Structure and Evolution (Springer): main-sequence mass-luminosity";
inline constexpr const char* gough81="Gough 1981, Solar Physics 74, 21: the Sun brightens on the main sequence (70 % at birth)";
inline constexpr const char* dodd17="Dodd et al. 2017, Nature 543, 60: earliest traces of life, >= 3.77 Ga";
inline constexpr const char* planavsky14="Planavsky et al. 2014, Nature Geoscience 7, 283: oxygenic photosynthesis by 3.0 Ga";
inline constexpr const char* kopparapu13="Kopparapu et al. 2013, ApJ 765, 131 (+ erratum): habitable-zone edges, doi:10.1088/0004-637X/765/2/131";
inline constexpr const char* leconte13="Leconte et al. 2013, Nature 504, 268: 3D runaway threshold ~10 % above the 1D one; Wolf & Toon 2015, JGR 120, 5775";
inline constexpr const char* segura03="Segura et al. 2003, Astrobiology 3, 689: ozone shield vs O2 level";
inline constexpr const char* rugheimer15="Rugheimer et al. 2015, ApJ 809, 57: UV at the surface of planets around F-M stars";
inline constexpr const char* kopparapu14="Kopparapu et al. 2014, ApJL 787, L29: planet-mass dependence of the inner edge";
inline constexpr const char* zeng16="Zeng, Sasselov & Jacobsen 2016, ApJ 819, 127: mass-radius of rock and water";
inline constexpr const char* zahnle17="Zahnle & Catling 2017, ApJ 843, 122: the cosmic shoreline";
inline constexpr const char* ribas05="Ribas et al. 2005, ApJ 622, 680: XUV history of Sun-like stars";
inline constexpr const char* king18="King et al. 2018, MNRAS 478, 1193: EUV from X-ray surface flux, F_EUV / F_X = 460 F_X^-0.425";
inline constexpr const char* judge03="Judge, Solomon & Ayres 2003, ApJ 593, 534: the Sun's X-ray luminosity over its cycle, 10^26.8-27.9 erg/s";
inline constexpr const char* pass22="Pass et al. 2022, ApJ 936, 109: fully convective M dwarfs spin fast for Gyr, then spin down quickly";
inline constexpr const char* nguyen26="Nguyen et al. 2026, ApJL (doi:10.3847/2041-8213/ae9743): magma oceans hide volatiles from escape, the cosmic sandbar";
inline constexpr const char* hirschmann00="Hirschmann 2000, G-cubed 1, 1042: peridotite solidus, 1120 C at 1 bar";
inline constexpr const char* wheatley17="Wheatley et al. 2017, MNRAS 465, L74: TRAPPIST-1 X-ray, L_X / L_bol 2-4e-4";
inline constexpr const char* ribas17="Ribas et al. 2017, A&A 603, A58: Proxima Centauri X-ray to infrared";
inline constexpr const char* foster22="Foster et al. 2022, A&A 661, A23: X-ray of planet hosts (LHS 1140, 55 Cnc)";
inline constexpr const char* fuhrmeister24="Fuhrmeister et al. 2024, A&A 691, A208: Teegarden's Star X-ray";
inline constexpr const char* rukdee26="Rukdee et al. 2026, A&A 707, A219: K2-18 X-ray";
inline constexpr const char* diamondlowe21="Diamond-Lowe et al. 2021, AJ 162, 10: LHS 3844 X-ray upper limit";
inline constexpr const char* diamondlowe24="Diamond-Lowe et al. 2024, A&A: LTT 1445 A and GJ 486 X-ray";
inline constexpr const char* moralescalderon24="Morales-Calderon et al. 2024, A&A 688, A45: GJ 1132 X-ray";
inline constexpr const char* poppenhaeger24="Poppenhaeger et al. 2024, A&A 689, A188: GJ 367 X-ray";
inline constexpr const char* sanzforcada11="Sanz-Forcada et al. 2011, A&A 532, A6: 55 Cnc X-ray";
inline constexpr const char* jackson12="Jackson, Davis & Wheatley 2012, MNRAS 422, 2024: X-ray saturation time vs stellar mass";
inline constexpr const char* luger15="Luger & Barnes 2015, Astrobiology 15, 119: extreme water loss of planets in M-dwarf habitable zones during the pre-main sequence";
inline constexpr const char* baraffe15="Baraffe, Homeier, Allard & Chabrier 2015, A&A 577, A42: evolutionary tracks of low-mass stars";
inline constexpr const char* barnes16="Barnes et al. 2016, arXiv:1608.06919: Proxima b spent 169 +- 13 Myr in a runaway greenhouse";
inline constexpr const char* bourrier17="Bourrier et al. 2017, AJ 154, 121: when the TRAPPIST-1 planets entered the habitable zone, and their water loss";
inline constexpr const char* howard18="Howard et al. 2018, ApJL 860, L30: the first naked-eye superflare from Proxima Centauri; its flares strip 90 % of an Earth-like ozone column in 5 years";
inline constexpr const char* glazer20="Glazer et al. 2020, ApJ 900, 27: Evryscope and K2 superflare rate of TRAPPIST-1";
inline constexpr const char* tilley19="Tilley et al. 2019, Astrobiology 19, 64: repeated M-dwarf flares with proton events deplete ozone; electromagnetic flares alone barely";
inline constexpr const char* hunten73="Hunten 1973, J. Atmos. Sci. 30, 1481: the escape of light gases from planetary atmospheres (diffusion limit)";
inline constexpr const char* ramirez14="Ramirez et al. 2014, Nature Geoscience 7, 59: warming early Mars with CO2 and H2 (diffusion-limited escape 1.6e13 f cm-2 s-1, Earth volcanic H2 ~1e10)";
inline constexpr const char* watson81="Watson, Donahue & Walker 1981, Icarus 48, 150: energy-limited hydrodynamic escape";
inline constexpr const char* kahn85="Kahn 1985, Icarus 62, 175: the evolution of CO2 on Mars (carbonates form until the air nears water's triple point)";
inline constexpr const char* cowan11="Cowan & Agol 2011, ApJ 729, 54: albedo and heat recirculation, day and night temperatures";
inline constexpr const char* agol21="Agol et al. 2021, PSJ 2, 1: TRAPPIST-1 masses and radii; dry rock with 21 % iron or an Earth-like core under 3-6 % of water";
inline constexpr const char* walker81="Walker, Hays & Kasting 1981, JGR 86, 9776: carbonate-silicate thermostat";
inline constexpr const char* abbot12="Abbot, Cowan & Ciesla 2012, ApJ 756, 178: weathering on partly ocean-covered planets";
inline constexpr const char* manabe67="Manabe & Wetherald 1967, J. Atmos. Sci. 24, 241: radiative-convective column, fixed relative humidity";
inline constexpr const char* pierrehumbert10="Pierrehumbert 2010, Principles of Planetary Climate (CUP), ch. 4-5: band and continuum absorption";
inline constexpr const char* forster21="Forster et al. 2021, IPCC AR6 WG1 ch. 7: CO2 and CH4 forcing used for calibration";
inline constexpr const char* karman19="Karman et al. 2019, Icarus 328, 160: HITRAN collision-induced absorption update (CO2-CO2)";
inline constexpr const char* richard12="Richard et al. 2012, JQSRT 113, 1276: HITRAN collision-induced absorption (N2-N2, N2-H2, H2-H2 pairs)";
inline constexpr const char* borysow93="Borysow & Tang 1993, Icarus 105, 175: far-infrared collision-induced absorption of N2-CH4 pairs (HITRAN CIA)";
inline constexpr const char* perrin89="Perrin & Hartmann 1989, JQSRT 42, 311: sub-Lorentzian far wings of CO2 lines";
inline constexpr const char* niemann10="Niemann et al. 2010, JGR 115, E12006: Titan's lower atmosphere from the Huygens GCMS (CH4 5.7 %, H2 0.1 %)";
inline constexpr const char* tomasko08="Tomasko et al. 2008, PSS 56, 648: heat balance in Titan's atmosphere (sunlight absorbed by height)";
inline constexpr const char* mckay91="McKay, Pollack & Courtin 1991, Science 253, 1118: the greenhouse and antigreenhouse effects on Titan";
inline constexpr const char* turbet20="Turbet, Boulet & Karman 2020, Icarus 346, 113762: CO2-H2 and CO2-CH4 collision-induced absorption, early Mars";
inline constexpr const char* gordon17="Gordon et al. 2017, JQSRT 203, 3: the HITRAN 2016 line list (H2O, CO2 correlated-k tables)";
inline constexpr const char* mlawer12="Mlawer et al. 2012, Phil. Trans. R. Soc. A 370, 2520: MT_CKD water vapour continuum";
inline constexpr const char* koll18="Koll & Cronin 2018, PNAS 115, 10293: PyRADS line by line, clear-sky emission ~2.2 W/m2/K";
inline constexpr const char* loeb18="Loeb et al. 2018, J. Climate 31, 895: CERES EBAF Ed4.0, clear-sky albedo and cloud radiative effects";
inline constexpr const char* turbet22="Turbet et al. 2022, PSJ 3, 211: THAI I, dry TRAPPIST-1e in four GCMs";
inline constexpr const char* sergeev22="Sergeev et al. 2022, PSJ 3, 212: THAI II, ocean TRAPPIST-1e in four GCMs";
inline constexpr const char* iacono08="Iacono et al. 2008, JGR 113, D13103: RRTMG, the AER shortwave k-distributions (shortwave tables)";
inline constexpr const char* yang13="Yang, Cowan & Abbot 2013, ApJL 771, L45: thick day-side clouds of locked planets";
inline constexpr const char* yang23="Yang et al. 2023, Nature Astronomy 7, 1070: cloud-permitting simulations of locked rocky planets";
inline constexpr const char* yang14="Yang, Boue, Fabrycky & Abbot 2014, ApJL 787, L2: inner edge of locked and slowly rotating planets";
inline constexpr const char* hansen74="Hansen & Travis 1974, Space Sci. Rev. 16, 527: Rayleigh optical depth";
inline constexpr const char* goldblatt13="Goldblatt et al. 2013, Nature Geoscience 6, 661: runaway greenhouse and steam atmospheres";
inline constexpr const char* hoffman98="Hoffman et al. 1998, Science 281, 1342: a Neoproterozoic snowball Earth, CO2 builds up under the ice";
inline constexpr const char* kite09="Kite, Manga & Gaidos 2009, ApJ 700, 1732: plate tectonics and volcanism on massive and small planets";
inline constexpr const char* marty98="Marty & Tolstikhin 1998, Chem. Geol. 145, 233: CO2 fluxes from mid-ocean ridges, arcs and plumes";
inline constexpr const char* menou15="Menou 2015, EPSL 429, 20: limit cycles at the snowball edge";
inline constexpr const char* shields13="Shields et al. 2013, Astrobiology 13, 715: ice-albedo feedback under M-dwarf light";
inline constexpr const char* kokubo10="Kokubo & Genda 2010, ApJ 714, L21: spins left by giant impacts, Gaussian by component, any lean alike";
inline constexpr const char* gladman96="Gladman et al. 1996, Icarus 122, 166: tidal despinning time";
inline constexpr const char* yang14b="Yang & Abbot 2014, ApJ 784, 155: two-column model of locked planets, the dry night side as a radiator fin";
inline constexpr const char* koll22="Koll 2022, ApJ 924, 134: day-night heat redistribution on locked rocky planets";
inline constexpr const char* kharecha05="Kharecha, Kasting & Siefert 2005, Geobiology 3, 53: methane of an anoxic biosphere";
inline constexpr const char* arney16="Arney et al. 2016, Astrobiology 16, 873: organic haze above CH4/CO2 ~ 0.1";
inline constexpr const char* lehmer18="Lehmer et al. 2018, ApJ 859, 171: photon-limited oxygenic photosynthesis around M dwarfs";
inline constexpr const char* lyons14="Lyons, Reinhard & Planavsky 2014, Nature 506, 307: the slow rise of oxygen on Earth";
inline constexpr const char* catling05="Catling et al. 2005, Astrobiology 5, 415: oxygen needed by large animals";
inline constexpr const char* kiang07="Kiang et al. 2007, Astrobiology 7, 222: pigments tuned to the star's photon peak";
inline constexpr const char* kiang07b="Kiang et al. 2007, Astrobiology 7, 252: pigments under F, K and M stars through their planets' air, doi:10.1089/ast.2006.0108";
inline constexpr const char* lehmer21="Lehmer et al. 2021, Front. Astron. Space Sci. 8, 689441: peak absorbance of pigments around other stars, doi:10.3389/fspas.2021.689441";
inline constexpr const char* turbet17="Turbet, Forget, Leconte, Charnay & Tobie 2017, EPSL 476, 11: CO2 condensation limits the deglaciation of Earth-like planets, arXiv:1703.04624";
inline constexpr const char* zhang20="Zhang & Yang 2020, ApJL 901, L36: background air pressure and the inner edge of the habitable zone in 3D (albedo 0.40 at 0.25 bar, 0.44 at 1 bar), arXiv:2010.01466";
inline constexpr const char* schwieterman19="Schwieterman et al. 2019, ApJ 878, 19: CO2 limits for complex life (fish die acutely at 0.03-0.05 bar), doi:10.3847/1538-4357/ab1d52";
inline constexpr const char* clarke14="Clarke 2014, Int. J. Astrobiology 13, 141: the thermal limits to life on Earth (animals to ~50 C), doi:10.1017/S1473550413000438";
inline constexpr const char* takai08="Takai et al. 2008, PNAS 105, 10949: growth at 122 C, the upper limit known";
inline constexpr const char* mykytczuk13="Mykytczuk et al. 2013, ISME J 7, 1211: growth at -15 C, the lower limit known";
inline constexpr const char* gillooly01="Gillooly et al. 2001, Science 293, 2248: metabolic rate vs temperature (0.65 eV)";
inline constexpr const char* nrc07="National Research Council 2007, The Limits of Organic Life in Planetary Systems: other solvents";
inline constexpr const char* bains04="Bains 2004, Astrobiology 4, 137: ammonia and other solvents for life";
inline constexpr const char* stevenson15="Stevenson, Lunine & Clancy 2015, Science Advances 1, e1400067: membranes in liquid methane (azotosomes)";
inline constexpr const char* sandstrom20="Sandstrom & Rahm 2020, Science Advances 6, eaax0272: azotosomes would not self-assemble";
inline constexpr const char* mccollom13="McCollom & Seewald 2013, Elements 9, 129: serpentinisation, H2 for life under ice";
}

struct Recorder {
    Planet& p;
    double add(const char* key,double v,Source s,const char* unit) {
        p.quantities.push_back({key,v,s,unit});
        return v;
    }
};
using solvent::fmt;
} // namespace detail

inline double value(const Planet& p,const char* key);
inline Planet derive(const Input& measured,double methanePpm,double oxygenGuess=0) {
    // Surface measurements hold at the age they were made: at any other age the
    // air, sea, temperature and albedo are derived like an exoplanet's.
    Input in=measured;
    const bool otherAge=known(in.atAgeGyr) && (!known(in.ageGyr) ? in.atAgeGyr!=4.57 : in.atAgeGyr!=in.ageGyr);
    const bool hadSurface=known(in.pressurePa) || known(in.carbonDioxidePpm) || known(in.hydrogenPpm) || known(in.methanePpm) || known(in.oxygenPpm) || known(in.temperatureC) ||
                          known(in.bondAlbedo) || known(in.oceanPermille);
    if (otherAge) in.pressurePa=in.carbonDioxidePpm=in.hydrogenPpm=in.methanePpm=in.oxygenPpm=in.temperatureC=in.bondAlbedo=in.oceanPermille=
                  in.waterVapourPpm=in.acidClouds=in.hazeAbsorbedShare=unknown;
    // A hycean layer: posed, so marked assumed (not observed) in the reply.
    const bool hycean=in.hycean;
    if (hycean) {
        if (!known(in.pressurePa)) in.pressurePa=1e5;
        if (!known(in.carbonDioxidePpm)) in.carbonDioxidePpm=420;
        if (!known(in.hydrogenPpm)) in.hydrogenPpm=std::max(0.0,1e6-in.carbonDioxidePpm-(known(in.methanePpm) ? in.methanePpm : 0));
    }
    auto posed=[&](double given,double used) { return !known(given) && known(used) && hycean; };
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
    const double lumNow=lum;
    const double now=pick("ageGyr",in.ageGyr,0,false,earthAgeGyr,"Gyr");
    if (!known(in.ageGyr)) notes.push_back("Star age unknown: assumed 4.57 Gyr, the Sun's.");
    // Main-sequence life ~10 Gyr M^-2.5; on it a star brightens as hydrogen turns
    // to helium in its core: L(t) = L0 / (1 - 0.625 t / t_ms), which is Gough's
    // (1981) solar law L0 / (1 - 0.4 / 1.4 t / 4.57 Gyr) scaled to the star's
    // lifetime (the young Sun 70 % as bright). Red dwarfs barely change.
    // The other stars: the same relations, a white dwarf (smaller than 0.03 R_sun) neither ages nor flares.
    struct Other { Companion c; bool remnant=false; double lifetime=0, lumThen=0; orbits::Body orbit; };
    std::vector<Other> others;
    for (Companion c : in.companions) {
        Other o;
        if (!known(c.luminositySun) && known(c.radiusSun) && known(c.teffK)) c.luminositySun=c.radiusSun*c.radiusSun*pow(c.teffK/solarK,4.0);
        if (!known(c.massSun)) c.massSun=known(c.luminositySun) ? (c.luminositySun>0.033 ? pow(c.luminositySun,0.25) : pow(c.luminositySun/0.23,1/2.3)) : 1;
        if (!known(c.luminositySun)) c.luminositySun=c.massSun>0.43 ? pow(c.massSun,4.0) : 0.23*pow(c.massSun,2.3);
        // Main-sequence radius ~ M^0.8 where neither the radius nor the temperature is given.
        if (!known(c.teffK)) c.teffK=solarK*std::sqrt(std::sqrt(c.luminositySun)/(known(c.radiusSun) ? c.radiusSun : pow(c.massSun,0.8)));
        const double size=std::sqrt(c.luminositySun)*(solarK/c.teffK)*(solarK/c.teffK);
        o.remnant=size<0.03;
        o.lifetime=o.remnant ? 1e4 : std::min(10*pow(c.massSun,-2.5),1e4);
        if (!known(c.eccentricity)) c.eccentricity=0;
        o.c=c;
        others.push_back(o);
    }
    const double lifetime=q.add("mainSequenceGyr",std::min(10*pow(mstar,-2.5),1e4),Source::derived,"Gyr");
    const double age=known(in.atAgeGyr) ? q.add("atAgeGyr",in.atAgeGyr,Source::assumed,"Gyr") : now;
    bool giant=age>lifetime;
    auto bright=[&](double t) { return 1/(1-0.625*std::min(t/lifetime,1.0)); };
    if (known(in.atAgeGyr)) {
        lum*=bright(age)/bright(now);
        q.add("luminosityAtAgeSun",lum,Source::derived,"L_sun");
    }
    for (auto& o : others) {
        auto at=[&](double t) { return 1/(1-0.625*std::min(t/o.lifetime,1.0)); };
        o.lumThen=o.c.luminositySun*(known(in.atAgeGyr) && !o.remnant ? at(age)/at(now) : 1);
    }
    if (otherAge && hadSurface) notes.push_back("Surface measurements are of today: at "+fmt("%.3g",age)+" Gyr the air, sea and temperature are derived.");
    if (giant) notes.push_back("At "+fmt("%.3g",age)+" Gyr the star has used up the hydrogen in its core (main sequence "+
                               fmt("%.3g",lifetime)+" Gyr): it swells into a red giant and scorches or swallows its inner planets.");
    q.add("redPermille",0,Source::derived,"permille");      // filled in below, when every star's share is known

    // ---- orbit ---------------------------------------------------------------
    double a=in.semiMajorAU, period=in.periodDays;
    double central=mstar;                       // what the planet circles: its star and every star inside its orbit
    std::vector<orbits::Body> bodies{{mstar}};
    if (!others.empty()) {
        // Orbits given by their period need the mass inside them, so the closest first.
        double inside=mstar;
        std::vector<std::size_t> order;
        for (std::size_t i=0;i<others.size();++i) order.push_back(i);
        auto size=[&](std::size_t i) { const auto& c=others[i].c; return known(c.semiMajorAU) ? c.semiMajorAU : std::cbrt((mstar+c.massSun)*(c.periodDays/365.25)*(c.periodDays/365.25)); };
        std::stable_sort(order.begin(),order.end(),[&](auto x,auto y) { return size(x)<size(y); });
        for (auto i : order) {
            auto& c=others[i].c;
            if (!known(c.semiMajorAU)) c.semiMajorAU=std::cbrt((inside+c.massSun)*(c.periodDays/365.25)*(c.periodDays/365.25));
            inside+=c.massSun;
        }
        for (const auto& o : others) bodies.push_back({o.c.massSun,o.c.semiMajorAU,o.c.eccentricity});
        // The stars inside the orbit depend on the orbit: from the period alone, twice is enough.
        double guess=known(a) ? a : std::cbrt(mstar*(period/365.25)*(period/365.25));
        for (int i=0;i<2;++i) {
            auto v=bodies;
            central=orbits::centralMass(v,guess);
            if (!known(a)) guess=std::cbrt(central*(period/365.25)*(period/365.25));
            if (i==1) bodies=v;
        }
        orbits::weigh(bodies,guess);
    }
    if (!known(a) && known(period)) a=std::cbrt(central*(period/365.25)*(period/365.25));
    if (!known(period) && known(a)) period=365.25*std::sqrt(a*a*a/central);
    a=pick("semiMajorAU",in.semiMajorAU,a,known(a),1,"AU");
    period=pick("periodDays",in.periodDays,period,known(period),365.25,"d");
    const double pulled=others.empty() ? 0 : orbits::forced(bodies,a);
    const double e=pick("eccentricity",in.eccentricity,pulled,!others.empty(),0,"");
    // The mean square distance from the common centre takes the first star out of it.
    double starFlux=others.empty() ? lum/(a*a)/std::sqrt(1-e*e) : lum*bodies[0].weight/std::sqrt(1-e*e);
    p.suns.push_back({teff,mstar,lum,bodies[0],starFlux,false});
    for (std::size_t i=0;i<others.size();++i) {
        const auto& o=others[i];
        const double f=o.lumThen*bodies[i+1].weight/std::sqrt(1-e*e);
        p.suns.push_back({o.c.teffK,o.c.massSun,o.lumThen,bodies[i+1],f,o.remnant});
        starFlux+=f;
    }
    // Every star's share of the light, and averages of its colour with it.
    auto mixed=[&](auto&& of) {
        if (others.empty()) return of(teff);
        double s=0;
        for (const auto& x : p.suns) s+=x.fluxEarth/starFlux*of(x.teffK);
        return s;
    };
    // Edges of the zone: each star's light counts by its own edge, 1 / S = sum of share_i / S_i.
    auto edgeOf=[&](auto&& of) { return others.empty() ? of(teff) : 1/mixed([&](double t) { return 1/of(t); }); };
    // The single temperature with the colour of the mixture, for what takes one star.
    double lightK=teff;
    if (!others.empty()) {
        const double visible=mixed([](double t) { return band(380,780,t,false)/bolometric(t); });
        const double share=mixed([](double t) { return band(565,780,t,false)/bolometric(t); })/visible;
        double lo=1000, hi=50000;
        for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); (redShare(m)>share ? lo : hi)=m; }
        lightK=q.add("lightTemperatureK",std::sqrt(lo*hi),Source::derived,"K");
    }
    p.lightK=lightK;
    const double red=1000*redShare(lightK)*0.5/redShare(solarK);
    for (auto& x : p.quantities) if (std::string(x.key)=="redPermille") x.value=red;
    if (!others.empty()) {
        std::vector<double> lums;
        for (const auto& x : p.suns) lums.push_back(x.luminositySun);
        const auto swing=orbits::swing(bodies,lums,a,e);
        q.add("fluxFaintestEarth",swing.low,Source::derived,"S_earth");
        q.add("fluxBrightestEarth",swing.high,Source::derived,"S_earth");
        q.add("otherStarsFluxEarth",starFlux-p.suns[0].fluxEarth,Source::derived,"S_earth");
        p.room=orbits::room(bodies,a,central);
        q.add("orbitLimitAU",p.room.criticalAU,Source::derived,"AU");
        q.add("orbitRoom",p.room.ratio,Source::derived,"x");
        if (p.room.ratio<1-orbits::stabilityDoubt) {
            p.orbitStable=false;
            notes.push_back(std::string("No planet could stay here: the other star throws it out. The ")+(p.room.around ? "closest" : "widest")+" lasting orbit is about "+
                            fmt("%.3g",p.room.criticalAU)+" AU, this one is "+fmt("%.3g",a)+" AU.");
        } else if (p.room.ratio<1+orbits::stabilityDoubt)
            notes.push_back("The orbit is within 10 % of the limit of stability ("+fmt("%.3g",p.room.criticalAU)+" AU): whether it lasts depends on resonances this model leaves out.");
        for (std::size_t i=0;i<others.size();++i) {
            const auto& o=others[i];
            if (o.remnant || age<=o.lifetime) continue;
            // At the tip of the red giant branch a star shines ~2500 times the Sun.
            if (2500*bodies[i+1].weight>1) giant=true;
            notes.push_back("At "+fmt("%.3g",age)+" Gyr the star of "+fmt("%.2g",o.c.massSun)+" M_sun has used up the hydrogen in its core: "+
                            (2500*bodies[i+1].weight>1 ? "as a red giant it scorches the planet too." : "it is too far to scorch the planet, but its light here is that of its last calm years."));
        }
        notes.push_back("The orbits are taken to lie in one plane. A star on a strongly tilted orbit would swing the planet's eccentricity and with it the climate.");
    }

    // ---- moon ----------------------------------------------------------------
    // The body is a moon: its planet's shadow, light and heat (ExoplanetSystem.h).
    p.moon=!in.host.empty();
    double flux=starFlux, planetW=0, moonDays=0, moonE=0, moonM=0, hostR=0, hostMass=0;
    if (p.moon) {
        const auto& h=in.host.front();
        hostMass=q.add("hostMassEarth",h.massEarth,Source::observed,"M_earth");
        hostR=6.371e6*pick("hostRadiusEarth",h.radiusEarth,orbits::radiusOf(hostMass),true,1,"R_earth");
        const double pull=orbits::G*(hostMass+(known(in.massEarth) ? in.massEarth : 0))*earthKg;
        moonM=known(h.distanceKm) ? h.distanceKm*1000 : std::cbrt(pull*pow(h.periodDays*86400/(2*pi),2.0));
        moonDays=known(h.periodDays) ? h.periodDays : 2*pi*std::sqrt(moonM*moonM*moonM/pull)/86400;
        q.add("moonDistanceKm",moonM/1000,known(h.distanceKm) ? Source::observed : Source::derived,"km");
        q.add("moonPeriodDays",moonDays,known(h.periodDays) ? Source::observed : Source::derived,"d");
        moonE=pick("moonEccentricity",h.eccentricity,0,false,0,"");
        if (!known(h.eccentricity)) notes.push_back("The eccentricity of the moon's orbit is not given: a circle is assumed, so tides do not heat it. Even 0.005 makes Io the most volcanic body known.");
        const double hill=orbits::hillM(a,hostMass,central);
        const double most=q.add("moonFarthestKm",orbits::farthestM(hill,e,moonE,h.retrograde)/1000,Source::derived,"km");
        const double lean=known(in.tiltDeg) ? in.tiltDeg : 23.44;
        const double dark=q.add("eclipsePermille",1000*orbits::eclipsed(hostR,moonM,lean),Source::derived,"permille")/1000;
        const double shine=pick("hostBondAlbedo",h.bondAlbedo,0,false,hostMass>10 ? 0.4 : 0.3,"");
        const double back=q.add("hostLightEarth",starFlux*orbits::reflected(shine,hostR,moonM),Source::derived,"S_earth");
        const double inner=known(h.internalWm2) ? h.internalWm2*4*pi*hostR*hostR : orbits::glowW(hostMass,age);
        planetW=q.add("hostHeatWm2",orbits::heatW(shine,starFlux*earthFlux,inner,hostR,moonM),Source::derived,"W/m2");
        flux=starFlux*(1-dark)+back;
        if (moonM/1000>most) {
            if (moonM/1000>most*(1+orbits::stabilityDoubt)) p.orbitStable=false;
            notes.push_back("The star pulls the moon away: the farthest lasting orbit round this planet is about "+fmt("%.3g",most)+" km, this one is "+fmt("%.3g",moonM/1000)+" km."+
                            (p.orbitStable ? " It is within the 10 % this limit is good to." : ""));
        }
    }
    q.add("fluxEarth",flux,Source::derived,"S_earth");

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
        mass=interior::massAt(radius,interior::earthIron,0);
        massSource=Source::derived;
        notes.push_back("Mass not measured: an Earth-like rock of this radius is assumed (Zeng et al. 2016).");
    }
    if (!known(mass)) { mass=1; massSource=Source::assumed; }
    q.add("massEarth",mass,massSource,"M_earth");
    const double rock=interior::radius(mass,interior::earthIron,0);     // Earth-like composition, 32.5 % iron core
    radius=pick("radiusEarth",in.radiusEarth,rock,true,1,"R_earth");
    const double g=q.add("gravityG",mass/(radius*radius),Source::derived,"g");
    const double vesc=q.add("escapeKmS",11.186*std::sqrt(mass/radius),Source::derived,"km/s");
    q.add("densityEarth",mass/(radius*radius*radius),Source::derived,"rho_earth");
    double tideW=0;      // heat of a moon's tides through its surface, W/m2
    if (p.moon) {
        const auto& h=in.host.front();
        const double nearest=q.add("moonNearestKm",std::max(orbits::rocheM(hostMass,mass,radius*6.371e6),hostR)/1000,Source::derived,"km");
        if (moonM*(1-moonE)/1000<nearest) {
            p.orbitStable=false;
            notes.push_back("Too close: inside "+fmt("%.3g",nearest)+" km the planet's tides would pull the moon apart into a ring.");
        }
        if (mass>hostMass/10) notes.push_back("The moon has over a tenth of its planet's mass: the two would circle each other as a double planet, which this model treats only roughly.");
        const double life=q.add("moonLifeGyr",std::min(orbits::lifeGyr(hostMass,hostR,mass,value(p,"moonFarthestKm")*1000),1e6),Source::derived,"Gyr");
        if (life<age) notes.push_back("Tides would have moved this moon away or down into its planet within "+fmt("%.2g",life)+" Gyr, less than its age: such a moon must be younger, or its planet less yielding than assumed (Q / k2 = "+
                                      (hostMass>10 ? "2e5" : "330")+", known to a factor of ten).");
        if (h.retrograde) notes.push_back("The moon circles against its planet's spin: it was captured, and tides bring it down.");
        const auto t=tide::equilibrium({mass*5.9722e24,radius*6.371e6,moonDays*86400,moonE});
        if (t.stable && moonE>0) tideW=t.fluxW;
    }
    const double innerW=planetW+tideW;     // what warms a moon besides starlight
    // Water by mass: only where the density needs it, that is where even rock
    // without iron is too small (ExoplanetInterior.h); half at most, as in the ices
    // a planet can gather. A radius over 30 % above rock is a hydrogen envelope.
    const double excess=radius/rock-1;
    const double lightness=q.add("waterMassPermille",1000*std::min(interior::neededWater(mass,radius),0.5),Source::derived,"permille");
    const double waterFraction=in.inventoryNow && known(in.waterOceans) ? 0 : lightness;       // what of it is taken for water
    const double waterAllowed=q.add("waterMassAllowedPermille",1000*std::min(interior::shareAt(mass,radius,interior::earthIron),0.5),Source::derived,"permille");
    const bool envelope=excess>0.30 && !hycean;
    p.surface=envelope ? "envelope" : hycean ? "hycean" : waterFraction>2 ? "water-world" : "rocky";
    if (hycean) notes.push_back("Hycean hypothesis (posed): a "+fmt("%.3g",in.pressurePa/1e5)+" bar hydrogen air over a water ocean instead of a deep envelope. "
        "The spectra also fit a gas-rich envelope with no surface (the default reply).");
    if (envelope) notes.push_back("The radius is "+fmt("%.0f",excess*100)+
        " % above an Earth-like rock of this mass: a hydrogen-helium envelope, no solid or liquid surface to live on.");
    else if (lightness>2 && waterFraction==0) notes.push_back("The radius is "+fmt("%.0f",excess*100)+" % above an Earth-like rock, which usually means much water. Here the water is given, so the planet is taken for a light dry rock where it is little.");
    else if (waterFraction>2) notes.push_back("The radius is "+fmt("%.0f",excess*100)+
        " % above an Earth-like rock: about "+fmt("%.0f",waterFraction/10)+" % water by mass, a global ocean over high-pressure ice.");
    else if (waterAllowed>2 && !hycean) notes.push_back("The radius is "+fmt("%.1f",excess*100)+" % above an Earth-like rock: "+fmt("%.2g",waterAllowed/10)+
        " % of water over a core like Earth's would explain it, and so would a dry rock with less iron. The density does not decide, so no more water is assumed than Earth had.");

    // ---- habitable zone ------------------------------------------------------
    // Runaway and maximum-greenhouse edges of one-dimensional cloud-free models
    // (Kopparapu et al. 2014), as published. 3D models with unsaturated
    // subtropics put the runaway ~10 % further in (Leconte et al. 2013; Wolf &
    // Toon 2015); the column's own Simpson-Nakajima limit lands within 7 % of
    // the 1D edge (docs/validation.md), so no factor is added here.
    const double inner=q.add("runawayFluxEarth",edgeOf([&](double t) { return detail::runawayEdge(mass,t); }),Source::derived,"S_earth");
    const double outer=q.add("maxGreenhouseFluxEarth",edgeOf([](double t) { return seff(maxGreenhouse,t); }),Source::derived,"S_earth");
    const Zone zone{inner,outer,q.add("recentVenusFluxEarth",edgeOf([](double t) { return seff(recentVenus,t); }),Source::derived,"S_earth"),
                    q.add("earlyMarsFluxEarth",edgeOf([](double t) { return seff(earlyMars,t); }),Source::derived,"S_earth")};
    q.add("zonePermille",1000*(inner-flux)/(inner-outer),Source::derived,"permille");
    if (teff<2600 || teff>7200) notes.push_back("Star outside 2600-7200 K: habitable-zone edges extrapolated at the nearest end.");

    // ---- XUV history and the cosmic shoreline -----------------------------------
    // Measured X-ray: the star's own activity track (its saturation time, or
    // its saturated level if it is still saturated), else the mass scaling.
    Track track=activity(in,teff,lumNow,mstar,now);
    // Stars that turn once an orbit in a close pair stay active for good.
    Others company;
    if (!others.empty()) {
        std::size_t close=0;
        for (std::size_t i=1;i<bodies.size();++i) if (bodies[i].inner && (close==0 || bodies[i].a<bodies[close].a)) close=i;
        double spun=close ? orbits::periodDays(bodies[close].a,mstar+bodies[close].mass) : 0;
        if (spun>orbits::synchronousDays) spun=0;
        if (spun>0) {
            track.floor=orbits::activityFloor(mstar,spun);
            notes.push_back("The two close stars turn once in "+fmt("%.3g",spun)+" days, held by tides: they never calm down, so the planet's air faces their X-rays for all its life.");
        }
        for (std::size_t i=0;i<others.size();++i) {
            Input star;
            star.saturationExponent=in.saturationExponent;
            OtherStar o{others[i].c.massSun,others[i].c.luminositySun,bodies[i+1].weight,activity(star,others[i].c.teffK,others[i].c.luminositySun,others[i].c.massSun,now),others[i].remnant};
            if (spun>0 && i+1==close) o.track.floor=orbits::activityFloor(o.mass,spun);
            company.stars.push_back(o);
        }
    }
    if (p.moon) { company.hostEarth=hostMass; company.hostRadiusM=hostR; company.moonM=moonM; }
    // The first star's place in the light, 1 / a^2 when it is alone.
    const double ownPlace=others.empty() ? 1/(a*a) : bodies[0].weight;
    // XUV of all the other stars, in L_sun / AU^2 of saturated output: over their life or at an age.
    auto restXuv=[&](double t,bool total,bool today) {
        double s=0;
        for (std::size_t i=0;i<others.size();++i) if (!others[i].remnant)
            s+=(today ? others[i].c.luminositySun : others[i].lumThen)*bodies[i+1].weight*(total ? activityTotal(company.stars[i].track,t) : activityNow(company.stars[i].track,t));
        return s;
    };
    auto place=[&](double l) { return others.empty() ? l/(a*a) : l*ownPlace; };
    if (track.measured) q.add("xuvTodayPerBolPpm",1e6*track.perBol,Source::observed,"ppm");
    if (track.limit) notes.push_back("The star's X-ray luminosity is only an upper limit: today's XUV is the lower of the mass scaling and the limit.");
    const double tsat=track.tsat;
    const double earthXuv=xuvTotal(earthAgeGyr,saturation(1));
    const Source xuvSource=track.measured ? Source::observed : Source::derived;
    q.add("saturationGyr",tsat,Source::derived,"Gyr");
    q.add("xuvDeclineIndex",track.beta,in.xrayHistory ? xuvSource : Source::derived,"");
    const double xuv=q.add("xuvTotalEarth",place(lum)*track.level*activityTotal(track,age)/earthXuv+restXuv(age,true,false)/earthXuv,Source::derived,"x_earth");
    // Today's output is measured only at the star's present age.
    const double nowLevel=track.today>=0 && age==now ? track.today : track.level*activityNow(track,age);
    const double xuvNowRel=q.add("xuvNowEarth",place(lum)*nowLevel/xuvNow(earthAgeGyr,saturation(1))+restXuv(age,false,false)/xuvNow(earthAgeGyr,saturation(1)),
                                 track.measured && age==now ? Source::observed : Source::derived,"x_earth");
    // Shoreline: r = 2.82 (v_esc / v_earth)^3.25 / XUV dose, fitted on the bodies
    // whose air is known (ExoplanetShoreline.h): the JWST bare rocks below it,
    // Mars just on it (~6 mbar), Earth, Venus and the lava worlds inside. Zahnle & Catling's
    // v^4 was fitted on the Solar System alone. Kept share r^4 / (1 + r^4), Earth 1.
    const double vp=pow(vesc/11.186,in.shorelineExponent);
    auto keep=[](double r) { const double r4=r*r*r*r; return r4/(1+r4); };
    // A thin air measured today (Mars) pins the shoreline: at any other age the
    // planet's own distance from it is used, so that its air passes through
    // today's value instead of the fit's scatter. The share kept today is the
    // pressure over what the whole inventory would give (the gas and the 1 % of the
    // carbon that is not in carbonates, below); the dose at each age does the rest.
    double pinned=1;
    if (otherAge && known(measured.pressurePa) && !in.retained && !known(in.keptShare)) {
        const double stock=(known(in.volatilesPermille) ? in.volatilesPermille/1000 : 1)*g*g, whole=stock*(earthPa+90e5/100);
        if (measured.pressurePa<0.5*stock*earthPa) {
            const double share=std::max(measured.pressurePa,1e-3)/whole*keep(in.shorelineScale);
            const double doseNow=place(lumNow)*track.level*activityTotal(track,now)/earthXuv+restXuv(now,true,true)/earthXuv;
            pinned=std::sqrt(std::sqrt(share/(1-share)))/(in.shorelineScale*vp/doseNow);
        }
    }
    const double shore=q.add("shorelinePermille",1000*in.shorelineScale*vp/xuv*pinned,Source::derived,"permille");
    // A global magma ocean (the whole surface above the peridotite solidus even
    // when the heat is spread round the planet) keeps most of its volatiles
    // dissolved: escape only reaches the thin share in the air, so the same
    // XUV dose strips (1 + meltShield) times less of the inventory: the cosmic
    // "sandbar" of Nguyen et al. (2026), where 55 Cnc e and TOI-561 b have air.
    const double meltK=q.add("meltEquilibriumK",std::sqrt(std::sqrt((flux*earthFlux+4*innerW)/(4*sigma))),Source::derived,"K");
    const bool magma=meltK>=solidusK;
    q.add("magmaOcean",magma,Source::derived,"");
    const double shield=magma ? 1+in.meltShield : 1;
    double kept=in.retained ? 1 : known(in.keptShare) ? in.keptShare : keep(shield*shore/1000)/keep(in.shorelineScale);
    // What a body can have today: of the air a hundred times the Earth's share, as much as the shoreline leaves; the water
    // that escape leaves of a thousand oceans, where ice is safe from the star all of it, never more than half of its mass
    // (as in the ices a planet can gather). Next to nothing counts as nothing.
    double heldAir=1e5, heldWater=1000;
    if (in.inventoryNow) {
        const double teq=std::sqrt(std::sqrt(flux*earthFlux*0.7/(4*sigma))), index=xuv*radius*radius*radius/(mass*mass);
        heldAir*=std::min(1.0,kept); if (heldAir<10) heldAir=0;
        if (teq>=iceSafeK && !in.retained) heldWater*=exp(std::min(0.0,-0.4*(index-1)));
        heldWater=std::min(heldWater,0.5*mass*earthKg/oceanKg); if (heldWater<1e-6) heldWater=0;
        kept=1;
        q.add("volatilesHeldPermille",heldAir,Source::derived,"permille"); q.add("waterHeldOceans",heldWater,Source::derived,"oceans");
    }
    if (in.retained && known(in.pressurePa) && !hycean) notes.push_back("The surface pressure is given ("+fmt("%.3g",in.pressurePa)+
        " Pa), so assuming that the air was retained changes nothing in it. Leave the pressure out to try that.");
    if (magma && !in.retained) notes.push_back("Hot enough for a global magma ocean ("+fmt("%.0f",meltK)+" K with the heat spread round the planet): "
        "the melt holds most of the volatiles and gives back what escapes, so air survives a dose that strips a solid rock.");

    // ---- spin ----------------------------------------------------------------
    // What is not measured is taken from src/Spin.h: the day and the lean that the blows of its birth left are a draw
    // out of their spread, the same for the same planet; the star's braking since then is a calculation.
    int locked=p.moon ? 0 : in.locked;       // a moon keeps its face to its planet: the star still rises and sets
    spin::World turning;
    turning.starKg=central*spin::kSunKg; turning.semiM=a*spin::kAU; turning.massKg=mass*spin::kEarthKg; turning.radiusM=radius*spin::kEarthM;
    turning.ageGyr=age; turning.giant=envelope && mass>10; turning.seed=in.spinSeed ? in.spinSeed : spin::seedOf(in.name);
    spin::Spin turns=spin::of(turning);
    if (locked<0 && !known(in.rotationHours)) {
        q.add("lockingGyr",std::min(turns.lockGyr,1e6),Source::derived,"Gyr");
        locked=turns.state!=spin::State::Free ? 1 : 0;
    }
    if (locked<0) locked=0;
    p.env.locked=locked;
    q.add("locked",locked,in.locked>=0 ? Source::observed : known(in.rotationHours) ? Source::observed : Source::derived,"");
    // Noon to noon on a moon: its orbit against the planet's year.
    const double moonDay=p.moon ? 24*moonDays/std::max(std::fabs(1-(in.host.front().retrograde ? -1 : 1)*moonDays/period),1e-3) : 0;
    p.dayHours=locked ? period*24 : pick("dayHours",in.rotationHours,moonDay,p.moon,clampd(turns.dayHours,1,1e5),"h");
    if (locked) q.add("dayHours",p.dayHours,Source::derived,"h");
    p.tiltTenths=10*(locked ? q.add("tiltDeg",0,Source::derived,"deg") : pick("tiltDeg",in.tiltDeg,0,false,turns.tiltDeg,"deg"));
    if (locked) notes.push_back(envelope ? "Tidally locked: one side always faces the star." : "Tidally locked: one side always faces the star, any life at the surface would sit in the day-side ring.");
    else if (!known(in.tiltDeg)) notes.push_back(p.moon ? "The tilt of the moon's orbit to its planet's year is unknown: "+fmt("%.0f",turns.tiltDeg)+" degrees, drawn from what giant impacts leave, for its seasons and its eclipses." :
        "Axial tilt unknown: "+fmt("%.0f",turns.tiltDeg)+" degrees, drawn from what giant impacts leave; any other lean is as possible.");
    if (!locked && !p.moon && !known(in.rotationHours)) notes.push_back("Length of the day unknown: "+fmt("%.3g",p.dayHours)+" h, drawn from the spins giant impacts leave and slowed by "+(turns.moonKg>0 ? "the star and a moon made of the debris." : "the star."));
    if (locked && others.size() && starFlux-p.suns[0].fluxEarth>0.001*starFlux) notes.push_back(bodies[1].inner ? "Two suns swing about the point overhead: the ring of dusk moves with them." :
        "The other star also rises over the night side: with "+fmt("%.2g",(starFlux-p.suns[0].fluxEarth)/starFlux*100)+" % of the light. The day and night of this reply count it as spread evenly.");

    // ---- water ---------------------------------------------------------------
    // Energy-limited escape lost ~ XUV R^3 / M^2. 0.4 per unit leaves Mars ~15 %
    // of its water. Never more than the planet started with.
    const double w0=known(in.waterOceans) ? in.waterOceans : 1;
    const double lossIndex=xuv*radius*radius*radius/(mass*mass);
    double water=in.retained ? w0 : in.inventoryNow ? std::min(w0,heldWater) : w0*exp(std::min(0.0,-0.4*(lossIndex-1)));
    // The star's bright youth (early() above): water lost while the planet sat above the runaway
    // edge. Reported always; with youngWaterLoss the planet keeps the lower of the two estimates
    // (they count the same early XUV).
    Early young;
    if (!in.retained && !in.inventoryNow && !envelope) {
        young=early(mstar,now,lumNow,others.empty() ? a : 1/std::sqrt(ownPlace),e,mass,radius,track,age,company);
        if (young.runawayMyr>0 && !young.still) {
            q.add("youngRunawayMyr",young.runawayMyr,Source::derived,"Myr");
            q.add("youngWaterLossOceans",young.lostOceans,Source::derived,"oceans");
            q.add("youngWaterLossCapacityOceans",young.capacityOceans,Source::derived,"oceans");
            q.add("youngOxygenKept",young.lostOceans>0 ? young.oxygenOceans/young.lostOceans : 0,Source::derived,"");
            if (young.diffusionMyr>0) q.add("youngDiffusionMyr",young.diffusionMyr,Source::derived,"Myr");
            const double left=std::max(0.0,w0-young.lostOceans);
            if (in.youngWaterLoss && left<water) {
                notes.push_back("While the young star was brighter the planet sat above the runaway edge until "+fmt("%.3g",young.runawayMyr)+
                                " Myr: escape could remove "+fmt("%.3g",young.lostOceans)+" Earth oceans of water then"+
                                (left<=0 ? ", more than it started with." : "."));
                water=left;
            }
        }
    }
    if (waterFraction>2) water=std::max(water,waterFraction/1000/2.3e-4);   // Earth's oceans are 0.023 % of its mass
    water=q.add("waterOceans",water,known(in.waterOceans) || waterFraction>2 ? Source::derived :
                in.retained ? Source::assumed : Source::derived,"oceans");

    // ---- atmosphere ----------------------------------------------------------
    // Inventory per unit mass like Earth's: column ~ M / R^2, pressure ~ g^2.
    const double volatiles=std::min(known(in.volatilesPermille) ? in.volatilesPermille : 1000,in.inventoryNow ? heldAir : 1e9)/1000;
    const double background=earthPa*(1-420e-6)*g*g*volatiles*kept;
    const bool fixedAlbedo=known(in.bondAlbedo);
    // Water on the surface, 0..1 (1 = Earth's or more).
    // Of a small body the same water covers more, and its hollows are not deeper for ever.
    double ocean=known(in.oceanPermille) ? in.oceanPermille/1000 : 1-exp(-1.238*water*(in.inventoryNow ? std::max(g,0.35)/(radius*radius) : g));
    if (envelope) ocean=0;
    const double wetMax=std::sqrt(clampd(ocean/0.71,0,1));
    if (known(in.starMetals)) q.add("starMetallicity",in.starMetals,Source::observed,"dex");
    const double fire=known(in.volcanism) ? q.add("volcanismEarth",in.volcanism,Source::assumed,"x") : 1;
    const double outgassing=mass*pow(age/earthAgeGyr,-0.5)*fire;   // radiogenic heat fades
    const double carbonMax=90e5*g*g*volatiles*kept;           // Earth's crustal carbon as CO2, ~90 bar
    // Where nothing weathers the rock that carbon is in the air, unless the air is given as it is today: then no more than half as much again.
    const double carbonLoose=in.inventoryNow ? std::min(carbonMax,0.5*background) : carbonMax;
    const double iceGain=iceAlbedo(red/1000);
    const double ch4=methanePpm*1e-6*(background+earthCo2Pa)+
                     (known(in.methanePpm) ? clampd(in.methanePpm*1e-6,0,0.999)*(known(in.pressurePa) ? in.pressurePa : background+earthCo2Pa) : 0);
    const double haze=known(in.hazeAbsorbedShare) ? clampd(in.hazeAbsorbedShare,0,1) : 0;
    // The column (ExoplanetColumn.h): Rayleigh albedo of this air under this
    // star stacked on the ground (Earth's clear-sky albedo), clouds on top as
    // on Earth in proportion to the water, and the outgoing longwave radiation
    // of the radiative-convective profile under those clouds.
    const double rest=known(in.surfaceAlbedo) ? in.surfaceAlbedo : groundAlbedo();
    auto star=column::starBands(teff);
    if (!others.empty()) for (std::size_t b=0;b<star.w.size();++b) star.w[b]=0;
    if (!others.empty()) for (const auto& x : p.suns) {
        const auto w=column::starBands(x.teffK);
        for (std::size_t b=0;b<star.w.size();++b) star.w[b]+=x.fluxEarth/starFlux*w.w[b];
    }
    const double cover=known(in.cloudCover) ? in.cloudCover : locked ? lockedCover(flux*1361) : earthShortwave().cover;
    // Oxygen shapes the ozone of the shortwave: measured, or this model's own
    // from the previous pass (derive() below).
    const double oxygenShare=known(in.oxygenPpm) ? in.oxygenPpm/1e6 : oxygenGuess;
    // Hydrogen takes its share of the air out of the background (N2).
    const double h2Share=known(in.hydrogenPpm) ? clampd(in.hydrogenPpm*1e-6,0,0.999) : 0;
    auto airAt=[&](double t,double c,double w,double bg) {
        column::Air air;
        air.surfaceK=t; air.co2Pa=c; air.ch4Pa=ch4; air.g=9.80665*g; air.wet=w;
        bg=std::max(bg,0.0);
        air.h2Pa=std::min(h2Share*(bg+c+ch4),bg);
        air.backgroundPa=bg-air.h2Pa;
        return air;
    };
    // `deck`: the thick day-side clouds of a locked planet instead of Earth's.
    auto albedoWith=[&](double t,double c,double w,double bg,double cover,bool deck) {
        if (fixedAlbedo) return in.bondAlbedo;
        column::Air air=airAt(t,c,w,bg);
        const double ground=rest+iceGain*w*ice(locked ? t+15 : t), ox=ozone(oxygenShare);
        const auto r=column::reflect(air,ox,ground,lightK,star);
        // No cloud feedback: what the cloud adds is taken at Earth's 288 K, so
        // only the star, the air and the ground change it, not the warming.
        air.surfaceK=288.15;
        const auto k=column::reflect(air,ox,ground,lightK,star);
        return r.clear+std::min(cover*w,1.0)*((deck ? k.thick : k.overcast)-k.clear);
    };
    const double acidDeck=known(in.acidClouds) && in.acidClouds>=0.5 ? 1 : 0;
    const double vapourPpm=known(in.waterVapourPpm) ? std::max(in.waterVapourPpm,0.0) : 0;
    auto albedoAt=[&](double t,double c,double w,double bg) { return albedoWith(t,c,w,bg,cover,locked); };
    auto asrAt=[&](double t,double c,double w,double bg) { return flux*earthFlux/4*(1-albedoAt(t,c,w,bg)); };
    // Absorbed minus emitted at surface temperature t (> 0: the planet warms).
    auto net=[&](double t,double c,double w,double bg,double* tau=nullptr) {
        const double asr=asrAt(t,c,w,bg)+innerW;
        column::Air air=airAt(t,c,w,bg);
        air.acidDeck=acidDeck; air.vapourPpm=vapourPpm;
        // A haze clear in the infrared re-emits half of what it absorbs to space.
        const auto r=column::olr(air,skin(asr));
        if (tau) *tau=r.tau;
        return asr*(1-haze/2)-r.olr*(1-cloudLongwave*w);
    };
    // The warmest stable balance below `hi`, found cooling down from `hi` in 4 %
    // steps: a young planet starts hot, so of the two states that ice makes
    // possible (open sea or snowball) it keeps the warm one when it exists.
    // From `hi` the planet must first be cooling (net < 0): a wet column's
    // emission falls again on the steam branch, which is not a state the
    // planet reaches from below the runaway edge. Then bisection.
    //   Under an air that is steam from the ground up (`steam`) the emission is the
    // flat steam limit, which a 0.2 % change of sunlight meets anywhere from 310 to
    // 420 K when the air is thin. A balance inside that branch counts only when there
    // is none below it: a sea that has its own stays there.
    auto warmRoot=[](auto&& f,auto&& steam,double lo,double hi) {
        double a=hi, flat=0;
        bool cooling=f(a)<=0;
        while (a>lo) {
            double b=std::max(a/1.04,lo);
            const double next=b;
            const bool c=f(b)<=0;
            if (cooling && !c) {
                for (int i=0;i<24;++i) { const double m=(a+b)/2; if (f(m)>0) b=m; else a=m; }
                if (!steam(a) || !steam(b)) return (a+b)/2;
                if (flat==0) flat=(a+b)/2;
                cooling=false;
            } else cooling=cooling || c;
            a=next;
        }
        return flat>0 ? flat : cooling ? lo : hi;
    };
    // The balance of a planet whose air at temperature t holds co2At(t) and is as wet as wetOf(co2).
    auto balance=[&](auto&& co2At,auto&& wetOf,double bg,double lo,double hi) {
        return warmRoot([&](double t) { const double c=co2At(t); return net(t,c,wetOf(c),bg); },
                        [&](double t) { const double c=co2At(t); return column::steam(airAt(t,c,wetOf(c),bg)); },lo,hi);
    };
    constexpr double searchFloor=40, thermostatTop=420;    // K, the ends of the searches
    auto surfaceT=[&](double c,double w,double bg) {
        return balance([&](double) { return c; },[&](double) { return w; },bg,searchFloor,w>0 ? 400.0 : 2500.0);
    };
    // The warmest belt above the global mean: the tropics (~15 K) of a spinning
    // planet; on a locked one the day side, from the heat-redistribution scaling
    // of Koll (2022) with this column's longwave optical depth.
    auto offset=[&](double t,double tau,double asr,double pPa) {
        return locked ? std::max(15.0,t*(lockedDay(tau,pPa,asr)-1)) : 15.0;
    };
    // A measured CO2 share is of the measured pressure, or else of the derived air.
    const double co2Share=known(in.carbonDioxidePpm) ? std::min(in.carbonDioxidePpm*1e-6,0.999) : 0;
    double co2=!known(in.carbonDioxidePpm) ? earthCo2Pa : known(in.pressurePa) ? co2Share*in.pressurePa
              : co2Share/(1-co2Share)*background;
    double T=288.15, pressure=background+co2, bg=background;
    bool runaway=false;
    const bool wetPlanet=water>1e-3 && !envelope;
    // The day-side deck of a locked planet shields it, and its night side is a
    // radiator fin (Yang & Abbot 2014): the saturated day side emits at most
    // what a planet with Earth's clouds emits at the 1D edge, while the clear,
    // dry night side (free-tropospheric relative humidity 30 %, their GCM-based
    // two-column model; the same temperatures aloft as the day side, which a
    // weak-gradient air carries round) keeps emitting more as the day side heats
    // towards it (taken at 330 K, the end of the shortwave tables). The planet
    // runs away where it absorbs more than the two halves can emit.
    double runawayEdge=inner;
    if (locked && wetPlanet && !fixedAlbedo && !hycean) {
        const double wm=std::max(wetMax,0.05), earthCover=earthShortwave().cover;
        auto absorbed=[&](double s,double cov,bool deck) { return s*(1-albedoWith(300,earthCo2Pa,wm,background,cov,deck)); };
        column::Air night=airAt(330,earthCo2Pa,wm*nightHumidity/0.77,background);
        const double nightOlr=column::olr(night,skin(absorbed(inner,earthCover,false)*earthFlux/4)).olr;
        const double limit=0.5*absorbed(inner,earthCover,false)+0.5*nightOlr/(earthFlux/4);
        q.add("nightRadiatorWm2",nightOlr,Source::derived,"W/m2");
        double s=inner;
        auto coverAt=[&](double f) { return known(in.cloudCover) ? in.cloudCover : lockedCover(f*1361); };
        while (s<10*inner && absorbed(s*1.01,coverAt(s*1.01),true)<=limit) s*=1.01;
        runawayEdge=q.add("lockedRunawayFluxEarth",s,Source::derived,"S_earth");
    }
    // The runaway edges are for N2-H2O air; under a posed hydrogen layer the
    // column itself says whether the ocean stays below boiling.
    // Heat that is not starlight fills the same limit: counted as the sunlight that would be absorbed as much.
    const double heatFlux=innerW>0 ? innerW*4/earthFlux/(1-(wetPlanet ? albedoWith(300,earthCo2Pa,std::max(wetMax,0.05),background,cover,locked) : 0.3)) : 0;
    if (p.moon) q.add("heatAsFluxEarth",heatFlux,Source::derived,"S_earth");
    if (wetPlanet && flux+heatFlux>runawayEdge && !hycean) runaway=true;
    double wet=0;
    const char* regime="thermostat";
    bool collapsed=false;    // CO2 frozen out on the ground
    auto boilOff=[&] {
        regime="runaway";
        // The ocean boils off, hydrogen escapes, carbon stays in the air (Venus).
        ocean=0;
        co2=known(in.carbonDioxidePpm) ? co2 : wetPlanet ? carbonMax : carbonLoose;      // the steam of a sea bakes the carbon out of the rock
        pressure=known(in.pressurePa) ? in.pressurePa : background+co2;
        bg=std::max(pressure-co2-ch4,0.0);
        wet=0;
        T=surfaceT(co2,0,bg);
    };
    if (runaway) {
        boilOff();
        if (flux<=runawayEdge) notes.push_back("Starlight alone ("+fmt("%.2f",flux)+" S_earth) would leave the oceans, but the heat of the planet and of the tides, "+fmt("%.3g",innerW)+
                        " W/m2, takes the moon over the runaway-greenhouse edge "+fmt("%.2f",runawayEdge)+": they boil away.");
        else notes.push_back("Flux "+fmt("%.2f",flux)+" S_earth is above the runaway-greenhouse edge "+fmt("%.2f",runawayEdge)+
                        ": the oceans boil away and the carbon stays in the air, as on Venus.");
    } else if (known(in.pressurePa)) {
        regime="measured";
        pressure=in.pressurePa;
        if (!known(in.carbonDioxidePpm)) co2=0.95*pressure;
        bg=std::max(pressure-co2-ch4,0.0);
        wet=pressure>611 ? wetMax : 0;
        T=surfaceT(co2,wet,bg);
    } else {
        // Weathering needs liquid water: solve CO2 and temperature together.
        // Without it (frozen or airless) outgassed CO2 stays in the air.
        const double land=1-ocean;
        // A frozen planet stops weathering but not its volcanoes: on a planet
        // whose plates recycle carbonate into the mantle, CO2 builds up in the
        // air (snowball Earth: ~0.1 bar in ~10 Myr, Hoffman et al. 1998). Earth
        // degasses ~6e12 mol CO2 a year (Marty & Tolstikhin 1998), 0.05 bar per
        // Myr, fading as t^-1/2 like the outgassing above: integrated over the
        // age, 2 sqrt(4.57 Gyr x age) x 50 bar/Gyr, scaled like the inventory.
        // Mars-size planets keep a stagnant lid (Kite et al. 2009): their
        // carbonates stay buried and only 1 % of the carbon is in the air. The
        // ramp between them (0.3-0.6 Earth masses) is an assumption.
        // Without water nothing weathered it in the first place: all of it.
        const double recycling=clampd((mass-0.3)/0.3,0,1);
        const double degassed=recycling*50e5*2*std::sqrt(earthAgeGyr*age)*g*g*volatiles*kept*fire;
        const double frozen=std::min(carbonLoose,std::max(carbonMax/(1+99*clampd(water/0.01,0,1)),std::min(degassed,carbonMax)));
        const double cap=std::min(carbonMax,8e5);   // ~8 bar: beyond it CO2 condenses (max greenhouse)
        auto wetAt=[&](double c) { return background+c>waterTriplePa ? wetMax : 0; };
        const double rooted=in.lifeless ? in.bareWeathering : 1;
        // Below 611 Pa there is no liquid water to weather anything: the CO2 that
        // volcanoes give then stays, so weathering cannot take the air under
        // water's triple point (Kahn 1985 for Mars, whose air sits there).
        const double floor=clampd(waterTriplePa-background,1e-3,cap);
        auto weathered=[&](double t) { return clampd(earthCo2Pa*pow(outgassing/(rooted*weathering(t,land)),2.0),floor,cap); };
        if (known(in.carbonDioxidePpm)) {
            regime="measured";
            pressure=background+co2;
            wet=wetAt(co2);
            T=surfaceT(co2,wet,background);
        } else {
            // 1. Thermostat: the temperature where weathering at that temperature
            //    leaves just the CO2 that keeps it there (bisection; unique root).
            T=balance(weathered,wetAt,background,150.0,thermostatTop);
            co2=weathered(T);
            double tau=0;
            net(T,co2,wetAt(co2),background,&tau);
            const bool cold=T+offset(T,tau,asrAt(T,co2,wetAt(co2),background),background+co2)<276;
            if (wetMax==0 || flux+heatFlux<outer || cold) {
                // 2. Too cold to weather. If the CO2 a frozen planet keeps would
                //    thaw it, it hovers at the thaw edge (snowball cycles, Menou
                //    2015); otherwise it stays frozen with that CO2. The edge is
                //    the mean temperature whose warmest belt is at 276 K.
                double clo=log(1e-3), chi=log(cap), edge=261;
                for (int i=0;i<48;++i) {
                    const double mid=(clo+chi)/2, c=exp(mid), w=wetAt(c);
                    double t=0;
                    net(edge,c,w,background,&t);
                    edge=276-offset(edge,t,asrAt(edge,c,w,background),background+c);
                    (net(edge,c,w,background)>0 ? chi : clo)=mid;
                }
                const double needed=exp((clo+chi)/2);
                if (wetMax>0 && flux+heatFlux>=outer && needed<std::min(frozen,cap)*0.999) {
                    T=edge;
                    co2=needed;
                    regime="snowball-edge";
                    notes.push_back("Weathering is too weak for this light: the planet hovers at the edge of a snowball, thawing only in its warmest belt.");
                } else {
                    if (wetMax>0 && flux+heatFlux<outer) notes.push_back("Flux "+fmt("%.2f",flux)+" S_earth is beyond the maximum-greenhouse edge "+
                        fmt("%.2f",outer)+": even a thick CO2 air cannot keep water liquid.");
                    co2=clampd(frozen,1e-3,cap);
                    regime="frozen";
                    // The air holds no more CO2 than is saturated over the ground: the rest
                    // freezes out as on Mars's poles (Turbet et al. 2017). The global mean
                    // is taken, so the colder poles and night side would trap still more.
                    const double given=co2;
                    auto held=[&](double t) { return std::min(given,column::detail::frostCo2Pa(t)); };
                    T=balance(held,wetAt,background,searchFloor,wetAt(given)>0 ? 400.0 : 2500.0);
                    co2=held(T);
                    collapsed=co2<0.99*given;
                    if (collapsed) notes.push_back("So cold that CO2 freezes onto the ground: the air holds only "+fmt("%.3g",co2)+" Pa of it, the rest lies as ice.");
                }
            } else if (!wetPlanet && T>=thermostatTop*0.999) {
                // The search ended at its top: hotter than any weathering with next to
                // no water left. Nothing takes the CO2 out of the air, and the balance
                // is that of a dry planet.
                co2=frozen;
                regime="dry";
                bg=background;
                T=surfaceT(co2,0,background);
            }
            pressure=background+co2;
            wet=std::string(regime)=="dry" ? 0 : wetAt(co2);
            if (std::string(regime)=="thermostat" && wetMax>0 && pressure<=waterTriplePa*(1+1e-9)) regime="triple-point";
        }
        pressure=background+co2;
        bg=background;
    }
    // Just inside a locked planet's edge the one-column climate, which has no
    // dry night side, finds no wet balance below the steam branch: it runs away.
    // The same end for a spinning one whose thermostat finds no balance: the top of
    // the search is not a temperature.
    if (!runaway && wetPlanet && wet>0 && T>=419 && !known(in.temperatureC)) {
        runaway=true;
        boilOff();
        notes.push_back(!locked ? "The air holds no stable wet balance at this light: the oceans boil away." :
                        "The day side's air holds no stable wet balance this close to the runaway edge: the oceans boil away.");
    }
    // Under a posed hydrogen layer the wet column finds no balance below the
    // steam branch (the 400 K top of its search): the ocean boils.
    if (hycean && !runaway && wet>0 && T>=399.9 && !known(in.temperatureC)) {
        runaway=true;
        boilOff();
        notes.push_back("Under "+fmt("%.3g",pressure/1e5)+" bar of hydrogen the ocean finds no stable temperature below boiling: it turns to steam.");
    }
    const bool triple=std::string(regime)=="triple-point";
    if (!known(in.pressurePa)) pressure+=ch4;
    // Above the runaway edge the sea is steam and its hydrogen leaves: from the
    // age the planet crossed the edge (from the start where it always was above it)
    // the escape of early() runs on. Vapour measured in the air says what is left.
    if (runaway && !envelope && !in.retained && !in.inventoryNow && !magma) {
        double left=water;
        if (known(in.waterVapourPpm)) {
            const double rm=radius*6.371e6, xc=pressure>0 ? clampd(co2/pressure,0,1) : 0;
            left=pressure/(9.80665*g)*in.waterVapourPpm*1e-6*18.015/(44.01*xc+28.013*(1-xc))*4*pi*rm*rm/1.39e21;
        } else if (young.still) left=std::max(0.0,(waterFraction>2 ? water : w0)-young.lostOceans);
        else {
            const double limit=std::min(runawayEdge,flux+heatFlux);
            auto above=[&](double t) { return flux*bright(t)/bright(age)+heatFlux>=limit; };
            double lo=0.01, hi=age;
            if (above(lo)) hi=lo; else for (int i=0;i<40;++i) { const double m=(lo+hi)/2; (above(m) ? hi : lo)=m; }
            left=std::max(0.0,water-steamLost(lum/bright(age),bright,others.empty() ? a : 1/std::sqrt(ownPlace),e,mass,radius,track,hi,age,company));
        }
        water=std::min(water,left);
        for (auto& x : p.quantities) if (std::string(x.key)=="waterOceans") { x.value=water; x.source=known(in.waterVapourPpm) ? Source::observed : Source::derived; }
    }
    if (known(in.temperatureC)) T=in.temperatureC+273.15;
    q.add("pressurePa",pressure,posed(measured.pressurePa,in.pressurePa) ? Source::assumed : known(in.pressurePa) ? Source::observed : in.retained ? Source::assumed : Source::derived,"Pa");
    q.add("carbonDioxidePpm",pressure>0 ? co2/pressure*1e6 : 0,posed(measured.carbonDioxidePpm,in.carbonDioxidePpm) ? Source::assumed :
          known(in.carbonDioxidePpm) ? Source::observed : Source::derived,"ppm");
    q.add("methanePpm",pressure>0 ? ch4/pressure*1e6 : 0,known(in.methanePpm) ? Source::observed : Source::derived,"ppm");
    if (h2Share>0) q.add("hydrogenPpm",h2Share*1e6,posed(measured.hydrogenPpm,in.hydrogenPpm) ? Source::assumed : Source::observed,"ppm");
    if (haze>0) q.add("hazeAbsorbedShare",haze,Source::observed,"");
    const double A=albedoAt(T,co2,wet,bg);
    q.add("bondAlbedo",A,fixedAlbedo ? Source::observed : Source::derived,"");
    const double teq=q.add("equilibriumK",std::sqrt(std::sqrt(flux*earthFlux/4*(1-A)/sigma)),Source::derived,"K");
    q.add("surfaceK",T,known(in.temperatureC) ? Source::observed : Source::derived,"K");
    q.add("greenhouseK",T-teq,Source::derived,"K");
    // The thickest hydrogen layer that still leaves a liquid ocean: the same
    // column at 0.1-100 bar (8 steps a decade), CO2 at its share, the mean
    // surface between 258 K (the warm belt thaws) and boiling.
    if (hycean && !fixedAlbedo && !known(in.temperatureC)) {
        const double share=pressure>0 ? co2/pressure : 0;
        double thickest=0, thinnest=0;
        for (int i=0;i<=24;++i) {
            const double P=1e4*pow(10.0,i/8.0), c=share*P, b=std::max(P-c-ch4,0.0);
            const double t=surfaceT(c,wetMax,b);
            if (t<399.9 && t<boiling(P) && t>258) { thickest=P; if (thinnest==0) thinnest=P; }
        }
        q.add("hyceanLiquidMinPa",thinnest,Source::derived,"Pa");
        q.add("hyceanLiquidMaxPa",thickest,Source::derived,"Pa");
        // Liquid down to the thinnest layer tried: its lower limit is not found.
        notes.push_back(thickest>0 && thinnest<1.01e4 ? "A liquid ocean needs a hydrogen layer thinner than "+fmt("%.2g",thickest/1e5)+
                                     " bar: thicker, its greenhouse boils the ocean. At 0.1 bar, the thinnest tried, it is still liquid." :
                        thickest>0 ? "A liquid ocean needs a hydrogen layer of "+fmt("%.2g",thinnest/1e5)+"-"+fmt("%.2g",thickest/1e5)+
                                     " bar: thicker, its greenhouse boils the ocean; thinner, it freezes."
                                   : "No hydrogen layer of 0.1-100 bar leaves a liquid ocean at this light: too thin freezes, thicker boils.");
    }
    // ---- can the planet keep its hydrogen? ---------------------------------------------
    // A posed H2 share escapes at the lower of two limits (Hunten 1973; Ramirez et al. 2014):
    //   diffusion   phi = b f / (1 + f) / H_a, b / H_a = 2.5e13 cm-2 s-1 on Earth (b ~ 1.9e19 at
    //               250 K), scaled by g, the air's molecular mass and T^-1/4 (b ~ T^0.75, H ~ T),
    //               homopause at the skin temperature T_eq 2^-1/4 (early Mars, CO2 at 160 K:
    //               1.6e13, Ramirez et al.'s own number)
    //   energy      eps F_XUV R / (4 G M m_H2), eps = 0.15, F_XUV today's (Earth 4.6 mW/m2)
    // The air keeps its share only while volcanoes or the interior resupply it: the supply in
    // Earth's volcanic H2 (~1e10 cm-2 s-1, Ramirez et al. 2014), the lifetime without it.
    if (h2Share>0 && !envelope) {
        const double h2=h2Share*pressure, n2=std::max(pressure-co2-ch4-h2,0.0);
        const double mu=pressure>0 ? (44*co2+16*ch4+2*h2+28*n2)/std::max(co2+ch4+h2+n2,1e-9) : 28;   // by partial pressure
        const double homo=std::max(teq*pow(2.0,-0.25),100.0);
        const double diffusion=2.5e13*g*(mu/28)*pow(homo/250,-0.25)*h2Share/(1+h2Share);
        const double energy=0.15*4.6e-3*xuvNowRel*radius*6.371e6/(4*6.674e-11*mass*5.9722e24*3.347e-27)*1e-4;   // cm-2 s-1
        const double esc=q.add("hydrogenEscape",std::min(diffusion,energy),Source::derived,"cm-2 s-1");
        q.add("hydrogenSupplyEarth",esc/1e10,Source::derived,"x_earth");
        const double h2Column=h2/(mu*1.6605e-27*9.80665*g)*1e-4;   // H2 molecules per cm^2
        const double life=q.add("hydrogenLifetimeMyr",h2Column/std::max(esc,1e-30)/3.156e13,Source::derived,"Myr");
        notes.push_back("Its "+fmt("%.2g",100*h2Share)+" % hydrogen escapes at "+fmt("%.2g",esc)+" molecules/cm2/s ("+(diffusion<=energy ? "diffusion" : "XUV energy")+
                        " limited): it lasts "+fmt("%.2g",life)+" Myr unless the interior resupplies "+fmt("%.2g",esc/1e10)+" times Earth's volcanic hydrogen.");
    }

    // ---- liquid water, light, oxygen ---------------------------------------------------
    const double boil=boiling(pressure);
    // Share that thaws: the warmest belt must pass 273 K; a mean of 288 K and up thaws all.
    double tauLw=0;
    net(T,co2,wet,bg,&tauLw);
    q.add("longwaveTau",tauLw,Source::derived,"");
    const double asrNow=asrAt(T,co2,wet,bg);
    // A spinning planet's coldest belt is not modelled: its range starts at the mean.
    double coldest=T;
    const double hottest=q.add("warmestK",T+offset(T,tauLw,asrNow,pressure),Source::derived,"K");
    if (locked) {
        coldest=std::min(T,q.add("nightK",T*lockedNight(tauLw,pressure,asrNow),Source::derived,"K"));
        // What a 3D model or a thermometer network would average over the
        // sphere: below the mean, for the heat goes with T^4.
        q.add("areaMeanK",T*lockedArea(tauLw,pressure,asrNow),Source::derived,"K");
    }
    const double thaw=clampd((hottest-273)/30,0,1)*clampd((boil-T)/15,0,1);
    const bool liquid=!envelope && !runaway && !triple && pressure>waterTriplePa && ocean>0.002 && thaw>0;
    p.liquidWater=liquid;
    p.habitablePermille=liquid ? 1000*thaw*clampd(0.3+ocean,0,1) : 0;
    ocean=liquid || T<273 ? ocean : 0;
    q.add("oceanPermille",1000*ocean,known(in.oceanPermille) ? Source::observed : Source::derived,"permille");
    const double edge=clampd(in.photosynthesisEdgeNm,600,1100);
    // A longer edge needs more photons per O2: 8 photons at 700 nm, ~edge/700 times more beyond.
    const double photons=q.add("photonsEarth",flux*mixed([&](double t) { return parPhotons(t,edge); })*std::min(1.0,750/edge),Source::derived,"x_earth");
    // Producers live in the thawed belt, between the mean and the warmest temperature.
    const double tc=(std::max(T,std::min(hottest,273.15))+hottest)/2-273.15;
    const double warm=warmth(tc)/warmth((288.15+303.15)/2-273.15);    // Earth's belt is 1
    const double rain=liquid ? clampd(900*flux*(1-A)/0.70*exp(0.02*(T-288.15))*std::sqrt(clampd(ocean/0.71,0,1.4)),0,6000) : 0;
    const double rainWater=std::sqrt(clampd(rain/900,0,1.5));
    // Sea producers need no rain: water is the larger of rain and sea cover.
    const double prod=liquid && !in.lifeless ? photons*warm*std::max(rainWater,std::min(ocean/0.71,1.0))*thaw : 0;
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
    // In an air of more hydrogen than twice the oxygen, O2 + 2 H2 -> 2 H2O: the
    // oxygen photosynthesis makes is burnt to water before it can build up.
    const bool reducing=!known(in.oxygenPpm) && h2Share>2*o2 && h2Share>0.01;
    if (reducing && o2>0) notes.push_back("The air is "+fmt("%.3g",100*h2Share)+" % hydrogen: the oxygen of any photosynthesis burns to water (O2 + 2 H2), so it never builds up.");
    if (reducing) o2=0;
    o2=q.add("oxygenPermille",1000*o2,known(in.oxygenPpm) ? Source::observed : Source::derived,"permille")/1000;
    const double o2Pa=o2*pressure;
    // When the air first has the oxygen of large animals (2.1 kPa), on this model's clock.
    // Oxygen alone: CO2 or heat may still keep them out (the `future` block of a reply tells).
    if (prod>0.02 && !known(in.oxygenPpm) && pressure>0) {
        const double need=limits::largeAnimalO2Pa/pressure/0.2095*earthS;
        if (need<0.99) {
            const double x=std::sqrt(std::sqrt(std::sqrt(need/(1-need))));
            q.add("animalsFromAgeGyr",0.7+x*tox,Source::derived,"Gyr");
        }
    }

    // ---- shielding -----------------------------------------------------------------
    const double column=pressure/std::max(g,0.05)/earthPa;    // vs Earth's 10.3 t/m2
    const double radiation=q.add("radiationPermille",clampd(1000*pow(std::max(xuvNowRel,1e-6),0.25)*1.05/(column+0.05),0,5000),Source::derived,"permille");
    // ---- flares ----------------------------------------------------------------------
    // Where the star's flare frequency is measured (flareSlope, flareIntercept): its flare energy
    // reaching the planet against Proxima b's, whose flares and their proton events strip 90 % of
    // an Earth-like ozone column in 5 years (Howard et al. 2018 with Tilley et al. 2019's model;
    // 40 % with their weaker proton scaling). Electromagnetic flares alone barely touch ozone:
    // the protons do. Reported, not applied to the verdict.
    if (known(in.flareSlope) && known(in.flareIntercept) && !envelope) {
        q.add("flareSuperPerYear",flare::rate(in.flareSlope,in.flareIntercept,1e33)*365.25,Source::observed,"per yr");
        const double dose=q.add("flareDoseProxima",flare::dose(in.flareSlope,in.flareIntercept,a)/flare::dose(flare::proximaSlope,flare::proximaIntercept,flare::proximaAU),Source::derived,"x_proxima_b");
        const double loss=q.add("flareOzoneLossPermille",1000*(1-pow(0.1,dose)),Source::derived,"permille");
        notes.push_back("The star's flares bring "+fmt("%.2g",dose)+" times the flare energy that reaches Proxima b: if each carries proton events as there, "
                        "an Earth-like ozone layer loses about "+fmt("%.0f",loss/10)+" % in 5 years ("+fmt("%.0f",100*(1-pow(0.6,dose)))+" % with weaker protons), "
                        "letting more ultraviolet reach the ground.");
    }
    const double spin=p.moon ? p.dayHours : locked ? period*24 : known(in.rotationHours) ? in.rotationHours : p.dayHours;
    const double magnetic=pick("magneticPermille",in.magneticPermille,
        clampd(1000*std::sqrt(mass)*std::min(1.0,pow(24/std::max(spin,1.0),0.2)),0,5000),true,1000,"permille");

    // ---- what the conditions allow ----------------------------------------------------
    p.allows.life=liquid && !giant && coldest<=limits::lifeK;
    p.allows.photosynthesis=p.allows.life && prod>limits::photosynthesis;
    p.allows.animalAir=p.allows.life && co2<=limits::animalCo2Pa && coldest<=limits::animalK;
    // The oxygen counts photosynthesis that began as early as on Earth.
    const bool oxygenated=p.allows.photosynthesis && age>=oxygenicFromGyr && o2Pa>limits::largeAnimalO2Pa;
    p.allows.animals=oxygenated && p.allows.animalAir;
    if (!p.orbitStable) p.allows={};
    // What besides oxygen keeps large animals out.
    std::string unfit;
    if (p.allows.life && co2>limits::animalCo2Pa) unfit+=" The "+fmt("%.3g",co2/1000)+" kPa of CO2 in the air would kill large animals (fish die at 3-5 kPa).";
    if (p.allows.life && coldest>limits::animalK) unfit+=" Even the coolest part of the surface, "+fmt("%.0f",coldest-273.15)+" C, is hotter than any animal stands (50 C).";

    // ---- verdict ----------------------------------------------------------------------
    if (giant) { p.climate="giant-star"; p.stage=Stage::none; }
    else if (envelope) { p.climate="envelope"; p.stage=Stage::none; }
    else if (runaway) { p.climate="runaway"; p.stage=Stage::none; }
    else if (pressure<waterTriplePa || triple) {
        p.climate="airless";
        p.stage=water>0.01 ? Stage::subsurface : Stage::none;
        if (triple) notes.push_back("Weathering has taken the air down to water's triple point (611 Pa) and stopped there: any lower and no liquid water is left to weather rock, any higher and it goes on."+
                        std::string(water>0.01 ? " Brines and ice below ground could still hold microbes." : ""));
        else notes.push_back("Surface pressure "+fmt("%.0f",pressure)+" Pa is below water's triple point (611 Pa): ice sublimates, no liquid water on the surface."+
                        (water>0.01 ? " Brines and ice below ground could still hold microbes." : ""));
    } else if (!liquid) {
        p.climate=T<273 ? "frozen" : "dry";
        p.stage=water>0.01 ? Stage::subsurface : Stage::none;
        notes.push_back(T<273 ? (water>0.01 ? "Frozen over: liquid water only under the ice, where life could live on chemical energy."
                                            : "Frozen and nearly dry: what little water is left is ice, with no ocean under it.")
                               : water<=0.01 ? "Almost no water left: too little for life even underground."
                               : "No surface water left: life could survive only underground.");
    } else {
        p.climate="temperate";
        p.stage=p.allows.life ? Stage::microbial : Stage::none;
        // Oxygenic photosynthesis took Earth ~1.5 Gyr to invent (by ~3.0 Ga).
        if (p.allows.photosynthesis && age>=oxygenicFromGyr) p.stage=Stage::plants;
        // Large animals need oxygen, and die of CO2 and heat.
        if (p.allows.animals) p.stage=Stage::animals;
        if (p.stage==Stage::none) notes.push_back("Liquid water under pressure, but even the coolest part of the surface, "+fmt("%.0f",coldest-273.15)+
                        " C, is hotter than any known life stands (122 C).");
        else if (p.stage==Stage::microbial && prod>0.02) notes.push_back("Light enough for oxygenic photosynthesis, but at "+fmt("%.2g",age)+
                        " Gyr too early for it on Earth's clock (~1.5 Gyr): conditions allow microbial mats only.");
        else if (p.stage==Stage::microbial) notes.push_back("Liquid water but too little usable light for oxygenic photosynthesis: conditions allow microbial mats only.");
        else if (p.stage==Stage::plants && oxygenated) notes.push_back("Conditions allow plants (oxygenic photosynthesis) and "+fmt("%.0f",o2Pa)+
                        " Pa of O2, but no large animals."+unfit);
        else if (p.stage==Stage::plants) notes.push_back("Conditions allow plants (oxygenic photosynthesis), but by now their air would not hold enough oxygen ("+
                        fmt("%.0f",o2Pa)+" Pa O2) for large animals."+unfit);
    }

    // Land needs a UV shield: ozone forms once O2 passes ~1 % of today's
    // (Segura et al. 2003). A cool star's photosphere makes little UV-B
    // (280-315 nm) to begin with (Rugheimer et al. 2015), so its land can
    // green without ozone.
    const double uvb=flux*mixed([](double t) { return band(280,315,t,false)/bolometric(t); })/(band(280,315,solarK,false)/bolometric(solarK));
    q.add("uvbEarthTop",uvb,Source::derived,"x_earth");
    p.landPlants=o2>=0.002 || uvb<0.1;
    if (p.stage>=Stage::plants && !p.landPlants)
        notes.push_back("No ozone layer yet against the star's ultraviolet: producers could live in water only, the land would stay bare or crusted with microbes.");

    if (!p.orbitStable) { p.stage=Stage::none; p.habitablePermille=0; }

    // Life itself needs time: Earth's oldest traces are ~0.7-0.8 Gyr after it formed.
    if (age<lifeFromGyr && p.stage>Stage::none) {
        p.stage=Stage::none;
        notes.push_back("At "+fmt("%.2g",age)+" Gyr the planet is too young: life appeared on Earth ~0.7 Gyr after it formed.");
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
    env.edge_nm=I(edge);
    // Mean molar mass of the dry air for its density: O2, CO2, H2, up to Earth's
    // 0.93 % argon, the rest N2 (Earth 28.97 g/mol, Mars and Venus 43-44).
    {
        const double xc=pressure>0 ? clampd(co2/pressure,0,1) : 0, xh=std::min(h2Share,std::max(0.0,1-xc));
        const double xo=std::min(clampd(o2,0,1),std::max(0.0,1-xc-xh));
        const double rest=std::max(0.0,1-xc-xh-xo), xa=std::min(0.0093,rest);
        env.molar_mg=I(1000*(xo*31.999+xc*44.010+xh*2.016+xa*39.948+(rest-xa)*28.013));
    }
    env.day_hours=I(std::max(p.dayHours,1.0));
    // A representative place's annual swing: tilt drives it, the sea damps it (Earth 10 C).
    env.swing_C=locked ? 0 : I(std::min(p.tiltTenths,1800-p.tiltTenths)/234.0*10*(1-0.5*ocean)/0.645);
    // ---- biochemistry -----------------------------------------------------------------
    auto& bio=p.biochemistry;
    // Photon-count Wien peak (3670 um K); past ~1100 nm water vapour absorbs and
    // photons are too weak to drive water splitting (Kiang et al. 2007).
    bio.pigmentPeakNm=clampd(3.6697e6/lightK,350,1100);
    {
        // The light at the ground: the star through this air (ozone from its oxygen,
        // water vapour from its warmth and seas), as land plants would get it.
        pigment::Light l;
        l.starK=lightK; l.pressurePa=pressure; l.gravityG=g; l.oxygen=o2; l.temperatureC=T-273.15;
        l.ocean=ocean; l.flux=flux; l.edgeNm=edge;
        bio.leaf=pigment::of(l);
    }
    bio.beltC=tc;
    // Boltzmann-Arrhenius pace, E = 0.65 eV: about twice as fast every 10 K near 15 C.
    auto pace=[&](double c) { return exp(0.65/8.617333e-5*(1/288.15-1/(c+273.15))); };
    const double minC=-15, maxC=122;
    // Other liquids at the surface (no known life uses them): ammonia-water brine
    // stays liquid down to its 176 K eutectic; methane and ethane are liquid at
    // 91-184 K under a thick air, as on Titan.
    const char* exotic="";
    const char* exoticChemistry="";
    if (!envelope && !runaway && !liquid && T>=176 && T<273 && pressure>=611 && water>0.01) {
        exotic="ammonia-water";
        exoticChemistry="Only if the ice holds ammonia: ammonia-water brine stays liquid down to 176 K. Ultraviolet light destroys ammonia in the air, so it would have to come from below.";
    } else if (!envelope && T>=91 && T<=184 && pressure>=1e4) {
        exotic="methane-ethane";
        exoticChemistry="Liquid methane and ethane, as on Titan: any life would need membranes that work in a non-polar cold liquid, and there is no evidence that they can form.";
    }
    if (liquid) {
        bio.solvent="water";
        const double c=clampd(tc,minC,maxC);
        bio.paceEarth=pace(c)/pace(22.5);
        bio.temperatureClass=c<5 ? "psychrophile" : c<45 ? "mesophile" : c<80 ? "thermophile" : "hyperthermophile";
        bio.chemistry=c<5 ? "Carbon chemistry in water, as on Earth, tuned to cold: antifreeze proteins, unsaturated fatty membranes, salty brines." :
                      c<45 ? "Carbon chemistry in water, as on Earth: proteins, DNA/RNA, phospholipid membranes." :
                      c<80 ? "Carbon chemistry in hot water: heat-stable proteins and saturated membranes, like Earth's thermophiles." :
                             "Carbon chemistry at the edge of water life: only archaea-like cells with ether-lipid membranes.";
    } else if (p.stage==Stage::subsurface && water>0.01) {
        bio.solvent="water-under-ice";
        bio.temperatureClass="psychrophile";
        bio.beltC=0;
        bio.paceEarth=pace(0)/pace(22.5);
        bio.chemistry="Chemolithotrophs in water under ice or rock, living on hydrogen from water-rock reactions (no sunlight).";
        if (*exotic) {
            bio.alternative=exotic;
            bio.chemistry+=std::string(" At the surface, speculatively: ")+exoticChemistry;
        }
    } else if (*exotic) {
        bio.solvent=exotic;
        bio.speculative=true;
        bio.beltC=T-273.15;
        bio.paceEarth=pace(T-273.15)/pace(22.5);
        bio.chemistry=exoticChemistry;
    } else {
        bio.chemistry=envelope ? "No surface to live on: a deep hydrogen envelope. Life in water needs the hycean hypothesis (request hycean: true)." :
                      runaway || T>=273+maxC ? "Too hot: no known chemistry of life survives above 122 C." :
                      pressure<611 ? "No liquid of any kind at the surface: the air is too thin." :
                                     "No liquid that life could use at these temperatures.";
    }

    // ---- why: each conclusion with its numbers and sources ----------------------------
    auto& why=p.why;
    auto got=[&](const char* key) { for (const auto& x : p.quantities) if (std::string(x.key)==key) return x.value; return 0.0; };
    why.push_back({"star","A "+fmt("%.0f",teff)+" K star of "+fmt("%.2f",mstar)+" M_sun at "+fmt("%.3g",age)+" Gyr: "+fmt("%.3g",lum)+
        " L_sun (it brightens over its "+fmt("%.3g",lifetime)+" Gyr on the main sequence); "+
        fmt("%.0f",red/10)+" % of its visible light is red (the Sun gives 50 %).",{ref::kippenhahn,ref::gough81}});
    if (!others.empty()) {
        std::string t=std::to_string(p.suns.size())+" stars light the planet:";
        for (const auto& x : p.suns) t+=" "+fmt("%.0f",x.teffK)+" K, "+fmt("%.3g",x.luminositySun)+" L_sun"+(x.remnant ? " (a white dwarf)" : "")+", "+fmt("%.3g",x.fluxEarth)+" of Earth's sunlight;";
        t.back()='.';
        t+=std::string(" It circles ")+(bodies.size()>1 && std::any_of(bodies.begin()+1,bodies.end(),[](const auto& b) { return b.inner; }) ? "them together" : "one of them")+
           ". The light goes from "+fmt("%.3g",got("fluxFaintestEarth"))+" to "+fmt("%.3g",got("fluxBrightestEarth"))+" as the stars and the planet move. The "+
           (p.room.around ? "closest" : "widest")+" orbit that lasts is about "+fmt("%.3g",p.room.criticalAU)+" AU, the planet is at "+fmt("%.3g",a)+" AU: "+
           (p.room.ratio<1-orbits::stabilityDoubt ? "it would be thrown out." : p.room.ratio<1+orbits::stabilityDoubt ? "at the edge of what lasts." : "it lasts.");
        why.push_back({"stars",t,{orbits::ref::holman99,orbits::ref::haghighipour13,orbits::ref::heppenheimer78,orbits::ref::moriwaki04}});
    }
    if (p.moon) {
        auto km=[](double x) { return x>=1e6 ? fmt("%.3g",x/1e6)+" million" : fmt("%.0f",x>=1e4 ? std::round(x/1e3)*1e3 : x); };
        why.push_back({"moon","A moon "+km(moonM/1000)+" km from a planet of "+fmt("%.3g",hostMass)+" M_earth, once round in "+fmt("%.3g",moonDays)+" days. It can stay between "+
            km(got("moonNearestKm"))+" km (torn apart) and "+km(got("moonFarthestKm"))+" km (taken by the star). The planet's shadow takes "+fmt("%.2g",got("eclipsePermille")/10)+
            " % of its starlight, the planet's reflected light gives "+fmt("%.2g",100*got("hostLightEarth")/starFlux)+" % back, its heat "+fmt("%.2g",planetW)+" W/m2 and tides "+fmt("%.2g",tideW)+
            " W/m2.",{orbits::ref::domingos06,orbits::ref::heller13,orbits::ref::barnes02,tide::ref::barr18}});
    }
    {
        std::string t="The planet gets "+fmt("%.3g",flux)+" times Earth's sunlight. For this star the conservative habitable zone is "+
            fmt("%.2f",outer)+" (maximum CO2 greenhouse) to "+fmt("%.2f",inner)+" (runaway greenhouse), the optimistic one "+
            fmt("%.2f",zone.optimisticOuter)+" (early Mars) to "+fmt("%.2f",zone.optimisticInner)+" (recent Venus): the planet is ";
        const bool hot=flux>inner;
        t+=zone.conservative(flux) ? "in the conservative zone." :
           zone.optimistic(flux) ? std::string("only in the optimistic zone, at its ")+(hot ? "hot" : "cold")+" edge." :
                                   std::string("outside both, too ")+(hot ? "hot." : "cold.");
        const double lockedEdge=got("lockedRunawayFluxEarth");
        if (hot && lockedEdge>=flux) t+=" It is tidally locked: its day-side clouds move this model's own runaway edge out to "+fmt("%.2f",lockedEdge)+", so the starlight alone would not boil an ocean.";
        if (envelope) t+=" The zone is about starlight only: this planet has no surface.";
        why.push_back({"zone",t,{ref::kopparapu14,ref::kopparapu13}});
    }
    why.push_back({"body",envelope ? "Radius "+fmt("%.2f",radius)+" R_earth is "+fmt("%.0f",excess*100)+" % larger than rock of "+fmt("%.2f",mass)+
                                     " M_earth can be: a hydrogen-helium envelope, no surface." :
                         waterFraction>2 ? "Radius "+fmt("%.2f",radius)+" R_earth is "+fmt("%.0f",excess*100)+" % above rock of this mass: about "+
                                     fmt("%.0f",waterFraction/10)+" % of the mass is water, a deep global ocean." :
                                     "Mass "+fmt("%.2f",mass)+" M_earth and radius "+fmt("%.2f",radius)+" R_earth fit Earth-like rock: surface gravity "+
                                     fmt("%.2f",g)+" g.",{ref::zeng16,ref::agol21}});
    {
        std::vector<const char*> s{ref::zahnle17,ref::ribas05,ref::jackson12};
        std::string t=in.inventoryNow ? "The air is given as it is today: "+fmt("%.0f",pressure)+" Pa, no more than the planet can hold." :
                      in.retained ? "Assumed to have kept an Earth-like inventory of air (what-if): "+fmt("%.0f",pressure)+" Pa." :
            "The star's lifetime X-ray and ultraviolet dose is "+fmt("%.3g",xuv)+" times Earth's; against escape velocity "+fmt("%.1f",11.186*std::sqrt(mass/radius))+
            " km/s that keeps "+fmt("%.0f",100*kept)+" % of an Earth-like air (shoreline index "+fmt("%.2f",shore/1000)+", Earth "+fmt("%.1f",in.shorelineScale)+"). Surface pressure "+
            fmt("%.0f",pressure)+" Pa.";
        if (track.measured) {
            t+=" Today's output is measured: X-ray plus the EUV it implies is "+fmt("%.2g",track.perBol)+" of the starlight ("+fmt("%.2g",track.perBol/xuvPerBol(sunLogXray,1,1))+" times the Sun's share).";
            s.push_back(ref::king18);
        } else if (track.limit) t+=" Only an X-ray upper limit is known for the star.";
        if (magma && !in.retained) {
            t+=" A global magma ocean ("+fmt("%.0f",meltK)+" K above the 1393 K solidus) keeps most volatiles dissolved and gives back what escapes.";
            s.push_back(ref::nguyen26); s.push_back(ref::hirschmann00);
        }
        why.push_back({"air",t,s});
    }
    why.push_back({"water","Water left: "+fmt("%.3g",water)+" Earth oceans (escape index "+fmt("%.2f",lossIndex)+", Earth 1); "+
        fmt("%.0f",100*ocean)+" % of the surface is open water.",{ref::watson81}});
    {
        std::string t="Mean surface "+fmt("%.0f",T-273.15)+" C: absorbed sunlight gives "+fmt("%.0f",teq)+" K, the greenhouse adds "+
            fmt("%.0f",T-teq)+" K ("+(envelope ? std::string("at a notional surface; ") : std::string())+"CO2 "+fmt(pressure>0 && co2/pressure>1e-4 ? "%.0f" : "%.2g",pressure>0 ? co2/pressure*1e6 : 0)+" ppm"+(wet>0 ? ", water vapour" : "")+", longwave optical depth "+fmt("%.2f",tauLw)+").";
        std::vector<const char*> s{ref::manabe67,ref::pierrehumbert10,ref::forster21,ref::hansen74,ref::iacono08};
        if (envelope) t+=" There is no surface: the real ground, if any, lies under a deep hydrogen envelope.";
        else if (std::string(regime)=="runaway") { t+=" Above the runaway edge the oceans evaporated and the carbon stayed in the air."; s.push_back(ref::goldblatt13); s.push_back(ref::kopparapu14); }
        else if (hycean && std::string(regime)=="measured") { t+=" The hydrogen layer over the ocean is posed (hycean hypothesis); its temperature is solved, with H2 pairs absorbing the far infrared."; s.push_back(solvent::ref::madhusudhan21); s.push_back(solvent::ref::leconte24); }
        else if (std::string(regime)=="measured") t+=" The air's pressure or CO2 is measured; only the temperature is solved.";
        else if (triple) { t+=" Weathering took CO2 out until the air reached water's triple point, where liquid water and weathering end."; s.push_back(ref::walker81); s.push_back(ref::kahn85); }
        else if (std::string(regime)=="dry" || (std::string(regime)=="thermostat" && !liquid)) t+=" Too little water is left to make seas: what remains is frozen or trapped, so the surface stays dry.";
        else if (std::string(regime)=="thermostat") { t+=" Rock weathering in rain removes CO2 faster when warm, so CO2 settles where outgassing and weathering balance."; s.push_back(ref::walker81); s.push_back(ref::abbot12); }
        else if (std::string(regime)=="snowball-edge") { t+=" Too little light for weathering to stop: CO2 builds up under ice until the warmest belt thaws, so the planet hovers at the snowball edge."; s.push_back(ref::menou15); s.push_back(ref::shields13); }
        else if (collapsed) { t+=" Without liquid water nothing weathers the CO2, but at this cold it freezes onto the ground: the air holds only "+fmt("%.3g",co2)+" Pa of it."; s.push_back(ref::turbet17); s.push_back(ref::hoffman98); }
        else { t+=" Without liquid water nothing weathers the CO2: volcanoes fill the air with it, yet even so the surface stays frozen."; s.push_back(ref::walker81); s.push_back(ref::hoffman98); s.push_back(ref::shields13); }
        why.push_back({"climate",t,s});
    }
    if (locked) why.push_back({"spin","Tides stopped the spin ("+(known(in.rotationHours) || in.locked>=0 ? std::string("observed") :
        "despinning takes "+fmt("%.2g",got("lockingGyr"))+" Gyr of the star's "+fmt("%.2g",age)+"")+"): one side always faces the star. The air carries "+
        fmt("%.0f",100*(2.0/3-redistribution(tauLw,pressure,asrNow))/(2.0/3-0.25))+" % of the possible heat to the night side, so the warmest point is "+
        fmt("%.0f",hottest-273.15)+" C and the night side "+fmt("%.0f",got("nightK")-273.15)+" C.",{ref::gladman96,ref::koll22}});
    else if (p.moon) why.push_back({"spin","The moon keeps one face to its planet, but the star rises and sets: a day lasts "+fmt("%.3g",p.dayHours)+" h, so heat spreads around it; its tropics run ~15 K above the mean.",{ref::gladman96,orbits::ref::heller13}});
    else why.push_back({"spin","The planet still spins (day "+fmt("%.3g",p.dayHours)+" h), so heat spreads around it; its tropics run ~15 K above the mean.",{ref::gladman96}});
    if (ch4>0) why.push_back({"methane","If microbes that make methane live there, they keep "+fmt("%.3g",ch4/pressure*1e6)+" ppm of CH4 in the air (the climate counts it); oxygen destroys it, so the less O2, the more CH4 (an anoxic biosphere keeps hundreds of ppm, like the young Earth).",{ref::kharecha05,ref::arney16}});
    why.push_back({"oxygen",!liquid ? "No liquid water at the surface: no photosynthesis, no oxygen in the air." :
        "Photosynthesis, if life has begun, gets "+fmt("%.2f",photons)+" times Earth's usable photons (400-"+fmt("%.0f",edge)+" nm) and makes "+fmt("%.0f",100*prod)+
        " % of Earth's output; over "+fmt("%.2g",age)+" Gyr that gives "+fmt("%.2g",o2*100)+" % O2 ("+fmt("%.0f",o2Pa)+" Pa). Earth needed ~3.9 Gyr of life to reach 21 %.",
        {ref::lehmer18,ref::lyons14}});
    why.push_back({"life",std::string("Conditions allow ")+(p.stage==Stage::none ? "no life" : p.stage==Stage::subsurface ? "microbes under ice or rock" : p.stage==Stage::microbial ? "microbes" : p.stage==Stage::plants ? "life up to plants" : "life up to animals")+", which is not a claim that it is there: "+(p.stage==Stage::animals ? "liquid water, light for producers and, if they have been at work as long as on Earth, enough oxygen (above 2.1 kPa) for large animals. Its CO2 and heat are within what animals stand (5 kPa, 50 C)." :
        p.stage==Stage::plants && oxygenated ? "liquid water, light for producers and "+fmt("%.0f",o2Pa)+" Pa of O2, but no large animals."+unfit :
        p.stage==Stage::plants ? "liquid water and light for producers, but large animals need about 2.1 kPa of O2 and the air would have "+fmt("%.0f",o2Pa)+" Pa."+unfit :
        p.stage==Stage::microbial ? (prod>0.02 ? "liquid water and light, but on Earth's clock it is too early for oxygenic photosynthesis."
                                               : "liquid water, but too little usable light for oxygenic photosynthesis.") :
        p.stage==Stage::subsurface ? "the surface is hostile, but water under the ice or rock could host microbes fed by rock chemistry." :
        giant ? "the star has become a red giant." : liquid && age<lifeFromGyr ? "liquid water, but the planet is too young for life to have begun." :
        liquid ? "liquid water under pressure, but even the coolest part of the surface is hotter than any known life stands (122 C)." :
        "no liquid water anywhere this model can see.")+" Age "+fmt("%.3g",age)+" Gyr (life from ~"+fmt("%.1f",lifeFromGyr)+
        ", oxygenic photosynthesis from ~"+fmt("%.1f",oxygenicFromGyr)+" Gyr, as on Earth)." +(p.stage>=Stage::plants ? (p.landPlants ? std::string(" Land plants: an ozone layer or a star weak in UV-B ("+fmt("%.2g",uvb)+" of Earth's) would let them leave the water.")
                                              : std::string(" Producers would stay in the water: the star's UV-B is "+fmt("%.2g",uvb)+" of Earth's and there is no ozone yet.")) : std::string()),
        {ref::catling05,ref::schwieterman19,ref::clarke14,ref::dodd17,ref::planavsky14,ref::segura03,ref::rugheimer15}});
    {
        std::vector<const char*> s{ref::gillooly01,ref::kiang07,ref::kiang07b,ref::lehmer21};
        if (bio.solvent==std::string("water")) { s.push_back(ref::takai08); s.push_back(ref::mykytczuk13); }
        if (bio.solvent==std::string("water-under-ice")) s.push_back(ref::mccollom13);
        if (bio.speculative || *bio.alternative) { s.push_back(ref::nrc07); s.push_back(ref::bains04); }
        if (bio.solvent==std::string("methane-ethane") || bio.alternative==std::string("methane-ethane")) { s.push_back(ref::stevenson15); s.push_back(ref::sandstrom20); }
        why.push_back({"biochemistry",std::string("Solvent: ")+bio.solvent+". "+bio.chemistry+
            (bio.paceEarth>0 ? " Metabolism would run at "+fmt("%.2g",bio.paceEarth)+" times the pace of Earth's life (at "+fmt("%.0f",bio.beltC)+" C where producers would live)." : std::string())+
            " The star's photons peak near "+fmt("%.0f",bio.pigmentPeakNm)+" nm (the Sun's: 636 nm); through this air the light at the ground peaks at "+
            std::to_string(bio.leaf.peakNm)+" nm (Earth: ~685 nm), where a light-harvesting pigment would absorb, with its reaction centre near "+
            std::to_string(bio.leaf.coreNm)+" nm and a red edge at "+std::to_string(bio.leaf.redEdgeNm)+" nm (photosynthesis edge "+fmt("%.0f",edge)+
            " nm). Leaves would look "+pigment::words(bio.leaf.leaf)+(bio.leaf.broadPermille>500 ? ": usable photons are scarce, so the antenna would spread over all the light there is" : "")+".",s});
    }
    q.add("rainMm",rain,Source::derived,"mm/yr");
    // ---- solvents and habitats (ExoplanetSolvent.h) ------------------------------------
    {
        Facts f{T,hottest,pressure,co2,std::max(pressure-co2-ch4,0.0),water,mass,radius,age,flux,teq,envelope,runaway,liquid,T<273.15};
        // Tidal heat of an eccentric orbit: a locked rocky planet flexed once per orbit (ExoplanetTide.h).
        const double flexE=p.moon ? moonE : e, flexS=(p.moon ? moonDays : period)*86400;
        if ((locked || p.moon) && flexE>0 && !envelope) {
            f.eccentricity=flexE; f.periodS=flexS;
            const auto tid=tide::equilibrium({mass*5.9722e24,radius*6.371e6,flexS,flexE});
            if (tid.stable) {
                f.tidalMilliW=1000*tid.fluxW;
                q.add("tidalHeatMilliW",f.tidalMilliW,Source::derived,"mW/m2");
                q.add("mantleK",tid.mantleK,Source::derived,"K");
                const double rad=solvent::radiogenicMilliW(f);
                if (f.tidalMilliW>rad)
                    notes.push_back("Tides of the eccentric orbit (e = "+fmt("%.3g",flexE)+") heat the interior with "+fmt("%.3g",f.tidalMilliW)+
                                    " mW/m2, more than its radioactivity ("+fmt("%.0f",rad)+")"+
                                    (tid.fluxW>=1 ? (p.moon ? ": a world of volcanoes, as Io is." : ": as much as Io's, a planet of volcanoes.") : "."));
            } else notes.push_back("The eccentric orbit (e = "+fmt("%.3g",flexE)+") finds no stable tidal equilibrium in the mantle: no tidal heat is added (Barr et al. 2018).");
        }
        auto r=solvent::assess(f);
        q.add("heatFluxMilliW",r.heatFluxMilliW,Source::derived,"mW/m2");
        if (r.iceShellKm>0) q.add("iceShellKm",r.iceShellKm,Source::derived,"km");
        if (r.shellTideMilliW>0) q.add("shellTidalMilliW",r.shellTideMilliW,Source::derived,"mW/m2");
        if (r.cloudDeckPa>0) q.add("cloudDeckPa",r.cloudDeckPa,Source::derived,"Pa");
        p.solvents=std::move(r.solvents);
        p.habitats=std::move(r.habitats);
        if (hycean) for (auto& h : p.habitats) {
            h.speculative=true;
            h.sources.push_back(solvent::ref::madhusudhan21); h.sources.push_back(solvent::ref::leconte24); h.sources.push_back(solvent::ref::hu25);
        }
        if (hycean && liquid) bio.speculative=true;
        std::string t;
        std::vector<const char*> s{solvent::ref::nist,solvent::ref::schulze08};
        for (const auto& h : p.habitats) {
            t+=(t.empty() ? "" : " ")+std::string(h.where)+" ("+h.solvent+(h.speculative ? ", speculative" : "")+"): "+h.because;
            for (const char* x : h.sources) if (std::find(s.begin(),s.end(),x)==s.end()) s.push_back(x);
        }
        if (t.empty()) t="No liquid that life could use anywhere this model can see: "+
            (p.solvents.empty() ? std::string() : std::string(p.solvents.front().liquid->formula)+" is "+p.solvents.front().phase+" here.");
        why.push_back({"habitats",t,s});
    }
    // ---- the gases a spectrum sees above a hydrogen air (ExoplanetEnvelope.h) --------
    if (envelope || hycean) {
        envelope::Input ei;
        ei.massEarth=mass; ei.gravityG=g; ei.equilibriumK=teq; ei.hycean=hycean;
        ei.internalK=std::sqrt(std::sqrt(std::max(got("heatFluxMilliW"),1.0)/1000/sigma));
        ei.surfaceK=T; ei.surfacePa=pressure;
        const auto ch=envelope::chemistry(ei);
        q.add("envelopeMetallicity",ch.metallicity,Source::derived,"x_solar");
        if (!hycean) {
            q.add("quenchCarbonK",ch.quenchCarbonK,Source::derived,"K");
            q.add("quenchCarbonBar",ch.quenchCarbonBar,Source::derived,"bar");
            q.add("quenchNitrogenK",ch.quenchNitrogenK,Source::derived,"K");
        } else q.add("liquidOceanKm",ch.oceanKm,Source::derived,"km");
        if (ch.coldTrapK>0) q.add("coldTrapK",ch.coldTrapK,Source::derived,"K");
        const auto& u=ch.upper;
        q.add("spectrumMethanePpm",1e6*u.ch4,Source::derived,"ppm");
        q.add("spectrumCarbonDioxidePpm",1e6*u.co2,Source::derived,"ppm");
        q.add("spectrumCarbonMonoxidePpm",1e6*u.co,Source::derived,"ppm");
        q.add("spectrumWaterPpm",1e6*u.h2o,Source::derived,"ppm");
        q.add("spectrumAmmoniaPpm",1e6*u.nh3,Source::derived,"ppm");
        std::string t="Above the clouds a spectrum would see "+fmt("%.2g",100*u.h2)+" % H2 with CH4 "+fmt("%.2g",1e6*u.ch4)+" ppm, CO2 "+fmt("%.2g",1e6*u.co2)+
            " ppm, CO "+fmt("%.2g",1e6*u.co)+" ppm, H2O "+fmt("%.2g",1e6*u.h2o)+" ppm and NH3 "+fmt("%.2g",1e6*u.nh3)+" ppm: metals "+fmt("%.3g",ch.metallicity)+
            " times solar for "+fmt("%.3g",mass)+" M_earth, ";
        std::vector<const char*> s{envelope::ref::thorngren16,envelope::ref::asplund09,envelope::ref::janaf98};
        if (!hycean) {
            t+="carbon frozen at "+fmt("%.0f",ch.quenchCarbonK)+" K ("+fmt("%.3g",ch.quenchCarbonBar)+" bar) and nitrogen at "+fmt("%.0f",ch.quenchNitrogenK)+
               " K, where mixing outruns the chemistry, then water cold-trapped at "+fmt("%.0f",ch.coldTrapK)+" K.";
            s.push_back(envelope::ref::guillot10); s.push_back(envelope::ref::zahnle14);
        } else {
            t+="in equilibrium over a "+fmt("%.3g",ch.oceanKm)+" km liquid ocean that dissolves the soluble gases (ammonia most), then water cold-trapped at "+fmt("%.0f",ch.coldTrapK)+" K.";
            s.push_back(envelope::ref::sander15); s.push_back(envelope::ref::wagner11);
        }
        why.push_back({"spectrum",t,s});
    }
    p.orbitMilliAU=1000*a;
    p.eccentricityPermille=1000*e;
    return p;
}

// Biogenic methane, solved with the climate in two passes: the planet without
// it, then with what its biosphere would keep in the air. Methanogens make
// CH4 wherever there is life and liquid water; oxygen destroys it (lifetime
// ~10 years in today's air, the longer the less O2), so an oxygen-rich
// biosphere keeps ~1.8 ppm and an anoxic productive one ~1000 ppm (the Archean
// Earth: Kharecha et al. 2005; Catling & Zahnle 2020): 1000 / (1 + 554 O2/O2_earth)
// ppm per unit of Earth's productivity. Above CH4/CO2 ~0.1 an organic haze forms and cools
// the planet (Arney et al. 2016): this model stops at that ratio.
inline double value(const Planet& p,const char* key) {
    for (const auto& q : p.quantities) if (std::string(q.key)==key) return q.value;
    return 0;
}
inline double biogenicMethanePpm(const Planet& p) {
    if (p.stage<Stage::microbial) return 0;
    const double prod=std::max(p.photosynthesisPermille/1000,0.01), o2=value(p,"oxygenPermille")/1000;
    const double ppm=prod*1000/(1+554*o2/0.2095);
    return std::min(ppm,0.1*value(p,"carbonDioxidePpm"));
}
// Methane warms, warmth feeds the biosphere, its oxygen destroys methane: the
// kept CH4 falls as CH4 rises, so there is one consistent value, found by
// bisection between the planet without methane (upper bound) and with that
// much (lower bound), in log steps, to 2 %.
inline Planet derive(const Input& in) {
    // Oxygen comes after the climate, yet its ozone absorbs sunlight: one
    // pass without it gives the oxygen the climate is then solved with.
    Planet p=derive(in,0);
    if (in.lifeless) return p;
    const double ox=known(in.oxygenPpm) ? 0 : value(p,"oxygenPermille")/1000;
    if (ox>0) p=derive(in,0,ox);
    const double top=biogenicMethanePpm(p);
    if (top<=0) return p;
    p=derive(in,top,ox);
    const double bottom=biogenicMethanePpm(p);
    if (bottom>=top*0.98) return p;
    double lo=detail::log(std::max(bottom,1e-6)), hi=detail::log(top);
    for (int i=0;i<12 && hi-lo>0.02;++i) {
        const double mid=(lo+hi)/2;
        p=derive(in,detail::exp(mid),ox);
        (biogenicMethanePpm(p)>detail::exp(mid) ? lo : hi)=mid;
    }
    return derive(in,detail::exp((lo+hi)/2),ox);
}

// Where the light of all the stars crosses an edge of the zone (AU from what the planet
// circles), `edge(teffK)` in S_earth; NaN where it does not between the stars. The other
// stars stay where they are, so next to one star of a pair the zone can have no outer end.
template<class Edge>
inline double zoneAU(const Planet& p,Edge&& edge) {
    const double e=value(p,"eccentricity");
    double lo=1e-4, hi=1e4;
    for (std::size_t i=1;i<p.suns.size();++i) {
        const auto& b=p.suns[i].orbit;
        if (b.inner) lo=std::max(lo,1.05*b.a); else hi=std::min(hi,0.9*b.a);
    }
    auto light=[&](double a) {
        std::vector<orbits::Body> v;
        for (const auto& x : p.suns) { v.push_back(x.orbit); }
        orbits::weigh(v,a);
        double s=0;
        for (std::size_t i=0;i<v.size();++i) s+=p.suns[i].luminositySun*v[i].weight/std::sqrt(1-e*e)/edge(p.suns[i].teffK);
        return s;
    };
    if (light(lo)<1 || light(hi)>1) return unknown;
    for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); (light(m)>1 ? lo : hi)=m; }
    return std::sqrt(lo*hi);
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
        ",\"dayHours\":"+n(p.dayHours)+",\"tiltTenths\":"+n(p.tiltTenths)+
        (e.edge_nm!=750 ? ",\"photosynthesisEdgeNm\":"+n(double(e.edge_nm)) : std::string())+"}";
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

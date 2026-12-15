#pragma once
// Validation of the exoplanet model (Exoplanet.h, ExoplanetColumn.h) against
// references it was not fitted to. Every check is a row: what was computed,
// what the reference says, the band it must land in and where the reference
// comes from. tests/ExoplanetValidation.cpp asserts the rows; `genesis_exoplanet
// --validate` prints them as the table of docs/validation.md.
//
//   column   the column's emission against line-by-line HITRAN 2016 + MT_CKD
//            (PyRADS) on the same profiles: 85 airs, 210-360 K, 0-1 % CO2,
//            0.3-3 bar, wet and dry (ExoplanetReference.h)
//   Earth    from astronomy alone, nothing tuned to its temperature: surface
//            temperature, the warming of doubled CO2 (IPCC AR6)
//   planets  Mars, Venus with their measured air and albedo; Titan, outside
//            the model (no N2-N2 / H2 collision absorption, no haze)
//   THAI     TRAPPIST-1e in the four GCMs of THAI I (dry) and II (ocean)
//   JWST     rocky planets whose thermal emission shows no thick air: the
//            model's cosmic shoreline should leave them thin or bare
//
// Bands are the reference spread widened by what a one-dimensional global mean
// can claim; a row marked `known` is a recorded disagreement, asserted as such
// so that a change to it shows up in review.
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetReference.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::validation {

struct Row {
    std::string group, item;
    double model=0, reference=0, lo=0, hi=0;
    const char* unit="";
    const char* source="";
    bool known=false;          // a documented disagreement: pass means "still disagrees"
    bool pass() const { return known ? !(model>=lo && model<=hi) : model>=lo && model<=hi; }
};

namespace detail {
inline double solveT(const Input& in) { return value(derive(in),"surfaceK"); }
inline double areaMean(const Input& in) { return value(derive(in),"areaMeanK"); }
inline Input earthAstronomy() {
    Input p=catalog::sun({});
    p.name="Earth (astronomy only)";
    p.semiMajorAU=1; p.eccentricity=0.0167; p.massEarth=1; p.radiusEarth=1; p.rotationHours=24; p.tiltDeg=23.44;
    return p;
}
// TRAPPIST-1e as THAI sets it: 900 W/m2, 1 bar, locked, prescribed surface.
inline Input thai(bool co2World,bool ocean) {
    Input p=catalog::trappist1e();
    p.name="THAI";
    p.semiMajorAU=std::sqrt(p.luminositySun/(900.0/1361.0));
    p.eccentricity=0; p.locked=1;
    p.pressurePa=1e5; p.carbonDioxidePpm=co2World ? 1e6 : 400;
    p.oxygenPpm=0;
    p.surfaceAlbedo=ocean ? 0.06 : 0.30;
    p.oceanPermille=ocean ? 1000 : 0;
    p.waterOceans=ocean ? 1 : 0;
    p.retained=true;
    return p;
}
struct Rocky { const char* name; double teff, logL, mstar, rstar, age, a, days, mass, radius; const char* ref; };
// Default parameter sets of the NASA Exoplanet Archive (age NaN: unknown).
inline const std::vector<Rocky>& rocky() {
    static const std::vector<Rocky> v={
        {"TRAPPIST-1 b",2566,-3.26,0.0898,0.1192,7.6,0.01154,1.510826,1.374,1.116,"Greene et al. 2023; Ducrot et al. 2025; Gillon et al. 2025"},
        {"TRAPPIST-1 c",2566,-3.26,0.0898,0.1192,7.6,0.01580,2.421937,1.308,1.097,"Zieba et al. 2023; Gillon et al. 2025"},
        {"LHS 3844 b",3080,-2.57,0.151,0.189,7.8,0.00624,0.4629297,2.37,1.286,"Kreidberg et al. 2019"},
        {"GJ 1132 b",3270,-2.36,0.181,0.207,unknown,0.0153,1.62893,1.62,1.16,"Xue et al. 2024"},
        {"GJ 486 b",3317,-1.939,0.312,0.3243,unknown,0.01714,1.46712127,2.77,1.289,"Weiner Mansfield et al. 2024"},
        {"LTT 1445 A b",3340,-2.046,0.257,0.265,unknown,0.03813,5.3587657,2.87,1.305,"Wachiraphan et al. 2025"},
        {"GJ 367 b",3522,-1.54,0.455,0.458,unknown,0.00709,0.3219225,0.633,0.699,"Zhang et al. 2024"},
        {"LHS 1140 c",3096,-2.4,0.1844,0.2159,unknown,0.0270,3.77794,1.91,1.272,"Fortune et al. 2025"}};
    return v;
}
}

inline std::vector<Row> rows() {
    using namespace detail;
    std::vector<Row> out;
    auto add=[&](Row r) { out.push_back(std::move(r)); };

    // ---- the column against line by line ---------------------------------------
    double sum2=0, worst=0;
    for (const auto& c : reference::cases) {
        column::Air a;
        a.surfaceK=c.surfaceK; a.co2Pa=c.co2Pa; a.backgroundPa=c.backgroundPa; a.wet=c.wet; a.g=9.81;
        const double d=column::olr(a,200).olr-c.olr;
        sum2+=d*d; worst=std::max(worst,std::fabs(d)/c.olr);
    }
    const double n=sizeof(reference::cases)/sizeof(reference::cases[0]);
    add({"column","OLR rms error, 85 airs",std::sqrt(sum2/n),0,0,5,"W/m2","PyRADS line by line (Koll & Cronin 2018), HITRAN 2016, MT_CKD 3.2"});
    add({"column","largest relative OLR error",100*worst,0,0,5,"%","same"});
    auto olrAt=[](double T,double co2Pa) {
        column::Air a; a.surfaceK=T; a.co2Pa=co2Pa; a.backgroundPa=1e5; a.wet=1; a.g=9.81;
        return column::olr(a,200).olr;
    };
    add({"column","clear-sky feedback dOLR/dT at 280-300 K",(olrAt(300,28)-olrAt(280,28))/20,reference::slope290,
         reference::slope290-0.3,reference::slope290+0.3,"W/m2/K","line by line on the same profiles; Koll & Cronin 2018 ~2.2"});
    add({"column","CO2 280 -> 560 ppm at 290 K (instantaneous)",olrAt(290,28)-olrAt(290,56),reference::doubling290Converged,
         0.9*reference::doubling290Converged,1.1*reference::doubling290Converged,"W/m2","line by line on the same profiles at 0.01 cm-1"});
    auto olrCh4=[](double ppm) {
        column::Air a; a.surfaceK=290; a.co2Pa=28; a.ch4Pa=ppm*0.1; a.backgroundPa=1e5; a.wet=1; a.g=9.81;
        return column::olr(a,200).olr;
    };
    add({"column","CH4 0.72 -> 1.87 ppm at 290 K",olrCh4(0.72)-olrCh4(1.87),0.54,0.35,0.75,"W/m2",
         "IPCC AR6 0.54 W/m2 (Forster et al. 2021); CH4 has no line tables and is scaled to this: a calibration, not a check"});

    // ---- Earth from astronomy alone -------------------------------------------------
    const Planet earth=derive(earthAstronomy());
    add({"Earth","surface temperature, astronomy only",value(earth,"surfaceK"),288.15,283.15,293.15,"K",
         "observed 288 K; nothing in the model is tuned to it; +-5 K for a 1D global mean"});
    add({"Earth","Bond albedo",value(earth,"bondAlbedo"),0.291,0.27,0.31,"","CERES EBAF Ed4.0 (Loeb et al. 2018)"});
    Input e=catalog::earth();
    e.temperatureC=unknown; e.bondAlbedo=unknown;
    const double t1=solveT(e);
    e.carbonDioxidePpm=840;
    add({"Earth","warming of doubled CO2 at fixed clouds",solveT(e)-t1,2.36,1.5,3.0,"K",
         "1D fixed relative humidity, fixed clouds: Manabe & Wetherald 1967 2.36 K; AR6 ECS 3 K (2-5) adds cloud and ice feedbacks the model lacks"});

    // ---- Solar System, measured air -------------------------------------------------
    Input mars=catalog::mars();
    mars.temperatureC=unknown;
    add({"planets","Mars surface temperature (measured air and albedo)",solveT(mars),210,200,225,"K","observed global mean ~210 K"});
    Input venus=catalog::venus();
    venus.temperatureC=unknown;
    {
        Row r{"planets","Venus surface temperature (measured air and albedo)",solveT(venus),737,690,780,"K",
              "observed 737 K; no sulfuric-acid cloud opacity, SO2, H2O or far-wing CO2 continuum in the column"};
        r.known=true;
        add(r);
    }
    Input titan;
    titan.name="Titan"; titan.teffK=5772; titan.luminositySun=1; titan.massSun=1; titan.ageGyr=4.57;
    titan.semiMajorAU=9.54; titan.massEarth=0.0225; titan.radiusEarth=0.404; titan.rotationHours=382.7;
    titan.pressurePa=146700; titan.carbonDioxidePpm=1; titan.bondAlbedo=0.27; titan.waterOceans=0;
    {
        Row r{"planets","Titan surface temperature (outside the model)",solveT(titan),93.7,88,100,"K",
              "observed 93.7 K; no N2-N2/H2 collision absorption, no haze anti-greenhouse, CH4 not prescribed"};
        r.known=true;
        add(r);
    }

    // ---- THAI TRAPPIST-1e ------------------------------------------------------------
    // Area means of the sphere (areaMeanK) against the GCMs' global means, +-10 K.
    {
        Row r{"THAI","Ben1 dry, N2 + 400 ppm CO2",areaMean(thai(false,false)),216.5,203,230,"K",
              "THAI I GCMs 213-220 K (Turbet et al. 2022); Koll's scaling moves too little heat to the night of a thin dry air"};
        r.known=true;
        add(r);
    }
    add({"THAI","Ben2 dry, 1 bar CO2",areaMean(thai(true,false)),242,229,255,"K","THAI I GCMs 239-245 K"});
    add({"THAI","Hab1 ocean, N2 + 400 ppm CO2",areaMean(thai(false,true)),240.9,221.6,255.6,"K","THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022)"});
    add({"THAI","Hab2 ocean, 1 bar CO2",areaMean(thai(true,true)),282.6,260.9,305.2,"K","THAI II GCMs 270.9-295.2 K"});
    {
        Row r{"THAI","Hab1 planetary albedo",value(derive(thai(false,true)),"bondAlbedo"),0.25,0.19,0.31,"",
              "THAI II GCMs 0.22-0.28; Earth's cloud reflection is kept under a red star whose near infrared vapour and clouds absorb"};
        r.known=true;
        add(r);
    }
    add({"THAI","Hab2 planetary albedo",value(derive(thai(true,true)),"bondAlbedo"),0.18,0.12,0.24,"","THAI II GCMs 0.15-0.21"});

    // ---- JWST: no thick air on hot rocky planets -------------------------------------
    for (const auto& r : rocky()) {
        Input p;
        p.name=r.name; p.teffK=r.teff; p.luminositySun=std::pow(10.0,r.logL); p.massSun=r.mstar; p.radiusSun=r.rstar;
        p.ageGyr=r.age; p.semiMajorAU=r.a; p.periodDays=r.days; p.massEarth=r.mass; p.radiusEarth=r.radius;
        const double bar=value(derive(p),"pressurePa")/1e5;
        Row row{"JWST",std::string(r.name)+" surface pressure",bar,0,0,0.1,"bar",r.ref};
        row.known=std::string(r.name)=="LTT 1445 A b";
        add(row);
    }
    return out;
}

inline std::string markdown(const std::vector<Row>& rs) {
    std::string s="| group | check | model | reference | band | unit | result | source |\n|---|---|---|---|---|---|---|---|\n";
    char buf[512];
    for (const auto& r : rs) {
        const char* verdict=r.known ? (r.pass() ? "known miss" : "now agrees") : (r.pass() ? "pass" : "FAIL");
        std::snprintf(buf,sizeof buf,"| %s | %s | %.4g | %.4g | %.4g..%.4g | %s | %s | %s |\n",r.group.c_str(),r.item.c_str(),
                      r.model,r.reference,r.lo,r.hi,r.unit,verdict,r.source);
        s+=buf;
    }
    return s;
}
}

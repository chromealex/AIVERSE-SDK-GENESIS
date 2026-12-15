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
//   planets  Mars, Venus, Titan with their measured air and albedo; early
//            Mars with 2 bar CO2 + 6 % H2 against Turbet et al. (2020)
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
#include "ExoplanetShoreline.h"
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

// Yang et al. (2023) aqua planets: N2 1e4 kg/m2, 355 ppm CO2, ocean, locked.
inline Input aqua(double teff,double wm2,double radius,double gravity,double days) {
    Input p=catalog::trappist1e();
    p.name="aqua"; p.teffK=teff;
    p.semiMajorAU=std::sqrt(p.luminositySun/(wm2/1361.0));
    p.eccentricity=0; p.locked=1; p.periodDays=days;
    p.radiusEarth=radius; p.massEarth=gravity*radius*radius;
    p.pressurePa=1e4*9.81*gravity; p.carbonDioxidePpm=355; p.oxygenPpm=0;
    p.surfaceAlbedo=0.06; p.oceanPermille=1000; p.waterOceans=1; p.retained=true;
    return p;
}
inline Input trappistSam() { return aqua(2566,900,0.91,0.93,6.1); }
inline Input k2_72Sam() { return aqua(3400,1510,1.29,1.29,24.2); }
// The flux sweep of Yang et al. (2023): 3300 K star, Earth size, no CO2.
inline Input sweepSam(double wm2,double days) { Input p=aqua(3300,wm2,1,1,days); p.carbonDioxidePpm=1e-3; return p; }
// Yang et al. (2014a): Earth-like locked planet of a 3400 K star at `flux` S_earth.
inline Input yang14(double flux) {
    Input e=catalog::trappist1e();
    e.teffK=3400; e.luminositySun=0.0204; e.massSun=0.416; e.radiusSun=0.416; e.locked=1; e.retained=true;
    e.semiMajorAU=std::sqrt(e.luminositySun/flux);
    return e;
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
        a.pairs=false;    // PyRADS has no N2-N2 pairs
        const double d=column::olr(a,200).olr-c.olr;
        sum2+=d*d; worst=std::max(worst,std::fabs(d)/c.olr);
    }
    const double n=sizeof(reference::cases)/sizeof(reference::cases[0]);
    add({"column","OLR rms error, 85 airs",std::sqrt(sum2/n),0,0,5,"W/m2","PyRADS line by line (Koll & Cronin 2018), HITRAN 2016, MT_CKD 3.2"});
    add({"column","largest relative OLR error",100*worst,0,0,5,"%","same"});
    // The pairs' k-distribution against their own line-by-line emission (HITRAN CIA
    // at 0.5 cm-1, tools/validation/cia_pairs.py) on dry N2/H2 columns.
    double pairWorst=0;
    for (const auto& c : pairs::cases) {
        column::Air a;
        a.surfaceK=c.surfaceK; a.co2Pa=0; a.wet=0; a.g=c.g;
        a.h2Pa=c.h2Share*c.surfacePa; a.backgroundPa=c.surfacePa-a.h2Pa;
        const double m=column::olr(a,c.skinK).olr;
        pairWorst=std::max(pairWorst,std::fabs(m/c.olr-1));
    }
    add({"column","N2/H2 pairs: largest relative OLR error, 5 dry airs",100*pairWorst,0,0,5,"%",
         "line by line on the same profiles with HITRAN CIA (Richard et al. 2012): Titan, 3-10 bar N2, N2+H2, 5 bar H2"});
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
    titan.pressurePa=146700; titan.carbonDioxidePpm=1; titan.hydrogenPpm=1000; titan.bondAlbedo=0.27; titan.waterOceans=0;
    add({"planets","Titan surface temperature (measured air and albedo)",solveT(titan),93.7,88,100,"K",
         "observed 93.7 K (Huygens); N2-N2 and N2-H2 pairs (H2 0.1 %, Niemann et al. 2010) carry the greenhouse. "
         "Two missing terms partly cancel: N2-CH4 pairs (warming) and the haze anti-greenhouse (~9 K cooling, McKay et al. 1991)"});
    // Early Mars under the faint young Sun (75 % of today's light), 2 bar of CO2
    // with 6 % H2 over a 0.2 ground: Turbet et al. (2020) reach 273 K with the
    // same CO2-H2 pairs. Dry here (they hold 80 % humidity without clouds).
    Input early=catalog::mars();
    early.name="early Mars";
    early.luminositySun=0.75; early.pressurePa=2e5; early.carbonDioxidePpm=940000; early.hydrogenPpm=60000;
    early.temperatureC=unknown; early.bondAlbedo=unknown; early.oxygenPpm=0; early.surfaceAlbedo=0.2;
    early.oceanPermille=0; early.waterOceans=1; early.retained=true;
    add({"planets","early Mars, 2 bar CO2 + 6 % H2 at 75 % sunlight",solveT(early),273,263,283,"K",
         "Turbet et al. 2020 (Icarus 346, 113762) 1D: 6 % H2 brings 2 bar CO2 to 273 K; their CO2-H2 pairs; dry here, no clouds"});

    // ---- THAI TRAPPIST-1e ------------------------------------------------------------
    // Area means of the sphere (areaMeanK) against the GCMs' global means, +-10 K.
    add({"THAI","Ben1 dry, N2 + 400 ppm CO2",areaMean(thai(false,false)),216.5,203,230,"K",
         "THAI I GCMs 213-220 K (Turbet et al. 2022); at the cold edge: Koll's scaling moves little heat to the night of a thin dry air"});
    {
        Row r{"THAI","Ben2 dry, 1 bar CO2",areaMean(thai(true,false)),242,229,255,"K",
              "THAI I GCMs 239-245 K; too warm although its albedo agrees: the longwave or the day-night transport of a thick CO2 air"};
        r.known=true;
        add(r);
    }
    add({"THAI","Hab1 ocean, N2 + 400 ppm CO2",areaMean(thai(false,true)),240.9,221.6,255.6,"K","THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022)"});
    add({"THAI","Hab2 ocean, 1 bar CO2",areaMean(thai(true,true)),282.6,260.9,305.2,"K","THAI II GCMs 270.9-295.2 K"});
    // Planetary albedo, +-0.03 around the GCMs. The dry cases have no clouds: a
    // clean check of the shortwave (Rayleigh, CO2 and the M-dwarf spectrum).
    add({"THAI","Ben1 planetary albedo",value(derive(thai(false,false)),"bondAlbedo"),0.285,0.24,0.33,"","THAI I GCMs 0.27-0.30"});
    add({"THAI","Ben2 planetary albedo",value(derive(thai(true,false)),"bondAlbedo"),0.20,0.15,0.25,"",
         "THAI I GCMs 0.18-0.22: 1 bar of CO2 absorbs the star's near infrared"});
    {
        Row r{"THAI","Hab1 planetary albedo",value(derive(thai(false,true)),"bondAlbedo"),0.25,0.19,0.31,"",
              "THAI II GCMs 0.22-0.28, parameterised clouds; the day-side deck here follows the cloud-permitting SAM, which gives this planet 0.18 (Yang et al. 2023)"};
        r.known=true;
        add(r);
    }
    add({"THAI","Hab2 planetary albedo",value(derive(thai(true,true)),"bondAlbedo"),0.18,0.12,0.24,"","THAI II GCMs 0.15-0.21"});

    // ---- Locked water planets: day-side clouds ------------------------------------------
    // The deck's cover is fitted on the two cloud-permitting SAM planets (calibration
    // rows); the flux sweep and the inner edge are checks.
    add({"locked","TRAPPIST-1e aqua planet albedo (calibration)",value(derive(trappistSam()),"bondAlbedo"),0.18,0.15,0.21,"",
         "SAM 4 km, Yang et al. 2023 (CAM3 0.29, ExoCAM 0.22): fitted"});
    add({"locked","K2-72e aqua planet albedo (calibration)",value(derive(k2_72Sam()),"bondAlbedo"),0.37,0.34,0.40,"",
         "SAM 4 km, Yang et al. 2023 (CAM3 0.47, ExoCAM 0.39): fitted"});
    add({"locked","albedo rise 1000 -> 1400 W/m2, 3300 K star",value(derive(sweepSam(1400,22.12)),"bondAlbedo")-value(derive(sweepSam(1000,28.47)),"bondAlbedo"),
         0.08,0.04,0.12,"","SAM flux sweep, Yang et al. 2023: ~0.08 per 400 W/m2 (a small-domain run, Lefevre et al. 2021: ~0.03)"});
    {
        Row r{"locked","inner edge, 3400 K star",value(derive(yang14(1)),"lockedRunawayFluxEarth"),1.626,1.46,1.79,"S_earth",
              "Yang et al. 2014a (CAM3) 1.626; the deck moves the edge from the 1D 0.94 but the absorbed-flux threshold stays the 1D one"};
        r.known=true;
        add(r);
    }

    // ---- Cosmic shoreline: the calibration sample (tools/validation/Shoreline.cpp) ----
    // JWST rocky planets, airless and thin-aired Solar System bodies; the shoreline
    // was fitted on all but the lava worlds, whose air is likely outgassed (known).
    for (const auto& b : shoreline::bodies()) {
        const double bar=value(derive(b.input),"pressurePa")/1e5;
        const bool solar=b.name=="Mercury" || b.name=="Moon" || b.name=="Mars" || b.name=="Earth" || b.name=="Venus";
        Row row{solar ? "shoreline" : "JWST",b.name+" surface pressure",bar,0,b.lo/1e5,b.hi/1e5,"bar",b.ref};
        row.known=b.lava;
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

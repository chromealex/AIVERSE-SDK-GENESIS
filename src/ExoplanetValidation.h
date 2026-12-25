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
//   planets  Mars, Venus (also its water vapour and sulfuric-acid deck),
//            Titan with their measured air and albedo; early Mars with
//            2 bar CO2 + 6 % H2 against Turbet et al. (2020)
//   THAI     TRAPPIST-1e in the four GCMs of THAI I (dry) and II (ocean)
//   zone     habitable-zone edges: the column's own runaway (Simpson-Nakajima)
//            and maximum-greenhouse limits and the model's freezing edge
//            against Kopparapu et al. (2014); locked planets against Yang et al. (2014a)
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
// Habitable-zone edges the way the 1D models of Kopparapu et al. (2013, 2014)
// find them, but with this column: 1 bar N2, 330 ppm CO2, saturated water,
// ground 0.32 (their surface albedo), no clouds.
// Steam limit: the emission of a saturated column whose surface is far past
// the runaway (600 K), where it no longer depends on the surface.
inline double steamLimit() {
    column::Air a; a.surfaceK=600; a.backgroundPa=1e5; a.co2Pa=33; a.wet=1/0.77; a.g=9.81;
    return column::olr(a,200).olr;
}
// Runaway edge: the flux whose absorbed share equals the steam limit, albedo
// of a hot (330 K, the shortwave table's warm end) wet column.
inline double columnInner(double teff) {
    column::Air h; h.surfaceK=330; h.backgroundPa=1e5; h.co2Pa=33; h.wet=1/0.77; h.g=9.81;
    const double A=column::reflect(h,0,0.32,teff,column::starBands(teff)).clear;
    return steamLimit()/((1-A)*1361/4);
}
// Maximum greenhouse: a 273 K surface under 8 bar of CO2 (where the model caps
// CO2; Kopparapu's minimum lies at ~8 bar), stratosphere at the skin of what it absorbs.
inline double columnOuter(double teff) {
    column::Air a; a.surfaceK=273.15; a.backgroundPa=1e5; a.co2Pa=8e5; a.wet=1/0.77; a.g=9.81;
    const double A=column::reflect(a,0,0.32,teff,column::starBands(teff)).clear;
    double s=0.5;
    for (int i=0;i<40;++i) {
        const double asr=s*(1-A)*1361/4;
        s=column::olr(a,std::sqrt(std::sqrt(asr/(2*5.670374419e-8)))).olr/((1-A)*1361/4);
    }
    return s;
}
// An Earth twin (1 M_earth, 24 h day, Earth's water and carbon, air kept) of a
// star of `teff` at `flux` S_earth.
inline Input twin(double teff,double flux) {
    Input p=catalog::sun({});
    p.name="twin"; p.teffK=teff;
    p.semiMajorAU=std::sqrt(1/flux); p.eccentricity=0; p.massEarth=1; p.radiusEarth=1;
    p.rotationHours=24; p.tiltDeg=23.44; p.locked=0; p.retained=true;
    return p;
}
// The model's own outer edge: the lowest flux where the twin is not frozen over
// (carbonate-silicate thermostat, snowball-edge state included).
inline double modelOuter(double teff) {
    double lo=0.1, hi=1;
    for (int i=0;i<14;++i) { const double m=std::sqrt(lo*hi); (std::string(derive(twin(teff,m)).climate)=="frozen" ? lo : hi)=m; }
    return std::sqrt(lo*hi);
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
        a.co2Self=false;  // nor CO2 self broadening or far wings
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
        a.h2Pa=c.h2Share*c.surfacePa; a.ch4Pa=c.ch4Share*c.surfacePa; a.backgroundPa=c.surfacePa-a.h2Pa-a.ch4Pa;
        const double m=column::olr(a,c.skinK).olr;
        pairWorst=std::max(pairWorst,std::fabs(m/c.olr-1));
    }
    add({"column","N2/H2/CH4 pairs: largest relative OLR error, 6 dry airs",100*pairWorst,0,0,5,"%",
         "line by line on the same profiles with HITRAN CIA (Richard et al. 2012): Titan with and without its CH4, 3-10 bar N2, N2+H2, 5 bar H2"});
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
    add({"planets","Venus surface temperature (measured air, albedo, 30 ppm H2O, acid deck)",solveT(venus),737,690,780,"K",
         "observed 737 K; deck of Haus et al. 2016 in 19 bands (Mie, Palmer & Williams 1975), sunlight absorbed in it as measured"});
    {
        Input bare=venus;
        bare.acidClouds=0;
        add({"planets","Venus greenhouse of the acid deck",solveT(venus)-solveT(bare),140,90,200,"K",
             "Bullock & Grinspoon 2001 model, clouds removed: -140 K (ISSI Sci. Rep. 11, 2013, Table 3.2)"});
    }
    Input titan;
    titan.name="Titan"; titan.teffK=5772; titan.luminositySun=1; titan.massSun=1; titan.ageGyr=4.57;
    titan.semiMajorAU=9.54; titan.massEarth=0.0225; titan.radiusEarth=0.404; titan.rotationHours=382.7;
    titan.pressurePa=146700; titan.carbonDioxidePpm=1; titan.hydrogenPpm=1000; titan.methanePpm=57000; titan.hazeAbsorbedShare=0.5;
    titan.bondAlbedo=0.27; titan.waterOceans=0;
    add({"planets","Titan surface temperature (measured air and albedo)",solveT(titan),93.7,88,100,"K",
         "observed 93.7 K (Huygens); N2-N2, N2-H2 and N2-CH4 pairs (H2 0.1 %, CH4 5.7 % at the ground and cold-trapped above, "
         "Niemann et al. 2010) carry the greenhouse; the haze takes half the absorbed light high up (Tomasko et al. 2008): the anti-greenhouse"});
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
         "THAI I GCMs 213-220 K (Turbet et al. 2022); night side after Cowan & Agol 2011 with Koll's share of heat"});
    {
        Row r{"THAI","Ben2 dry, 1 bar CO2",areaMean(thai(true,false)),242,229,255,"K",
              "THAI I GCMs 239-245 K; too warm, now with the GCMs' albedo: the GCMs heat the upper air with the near infrared CO2 absorbs "
              "there and their night side cools its ground under a warmer air; one column with a stratosphere at the skin temperature and "
              "Koll's day-night scaling has neither (a solved radiative equilibrium is still to do)"};
        r.known=true;
        add(r);
    }
    {
        Row r{"THAI","Hab1 ocean, N2 + 400 ppm CO2",areaMean(thai(false,true)),240.9,221.6,255.6,"K",
              "THAI II GCMs 231.6-245.6 K (Sergeev et al. 2022); too warm since the night side gets the heat that the air carries: with colder nights "
              "this row passed (250.7 K) because the cold night hid the dark day (albedo 0.18, below)"};
        r.known=true; add(std::move(r));
    }
    {
        Input dim=thai(false,true); dim.bondAlbedo=0.25;
        add({"THAI","Hab1 ocean, with the GCMs' own albedo 0.25",areaMean(dim),240.9,221.6,255.6,"K","THAI II GCMs 231.6-245.6 K: what is left without the difference in clouds"});
    }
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

    // ---- Habitable-zone edges ------------------------------------------------------------
    // Kopparapu et al. (2014) for 1 M_earth. The model takes their runaway edge as
    // published; these rows ask whether its own column would put the edges there.
    add({"zone","steam-atmosphere emission limit",steamLimit(),280,260,300,"W/m2",
         "1D models ~280 (Kopparapu et al. 2014), 282 (Goldblatt et al. 2013); the column overshoots to ~340 W/m2 near 350 K before it"});
    for (double teff : {2600.0,3400.0,5780.0,7200.0}) {
        const double k=exoplanet::detail::seff(exoplanet::detail::runaway,teff);
        Row r{"zone","runaway edge from the column, "+std::to_string(int(teff))+" K star",columnInner(teff),k,0.9*k,1.1*k,"S_earth",
              "Kopparapu et al. 2014, 1 M_earth, +-10 %; albedo of a 330 K column (the shortwave table's end)"};
        if (teff>7000) { r.source="Kopparapu et al. 2014: the hot star's light meets a steam air whose Rayleigh albedo the table (<= 330 K) lacks, so the edge comes out low"; r.known=true; }
        add(r);
    }
    for (double teff : {3400.0,5780.0}) {
        const double k=exoplanet::detail::seff(exoplanet::detail::maxGreenhouse,teff);
        Row r{"zone","maximum-greenhouse edge from the column (8 bar CO2), "+std::to_string(int(teff))+" K star",columnOuter(teff),k,0.9*k,1.1*k,"S_earth",
              "Kopparapu et al. 2014, +-10 %; CO2 self-broadened with sub-Lorentzian far wings (Perrin & Hartmann 1989), condensing aloft"};
        if (teff<4000) { r.source="Kopparapu et al. 2014; 13 % inside under the M dwarf: past the table's 3 Earth columns Rayleigh scattering sits on top of the absorbing air and reflects more of a red star's light (ExoRT two-stream on the whole column: albedo 0.23 vs 0.29)"; r.known=true; }
        add(r);
    }
    for (double teff : {3400.0,5780.0}) {
        const double k=exoplanet::detail::seff(exoplanet::detail::maxGreenhouse,teff);
        Row r{"zone","Earth twin freezes over below, "+std::to_string(int(teff))+" K star",modelOuter(teff),k,0.9*k,1.1*k,"S_earth",
              "Kopparapu et al. 2014 maximum greenhouse, +-10 %; frozen, the planet's volcanoes build up CO2 until its warmest belt thaws (8 bar at most)"};
        if (teff<4000) r.source="Kopparapu et al. 2014 maximum greenhouse, +-10 %; BT-Settl light of the M dwarf, CO2's near infrared from ExoRT";
        add(r);
    }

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
        // Where the planet's own climate runs away (the night-side radiator in
        // the edge; just inside it the one-column climate has no wet balance).
        double lo=1, hi=2.5;
        for (int i=0;i<14;++i) { const double m=std::sqrt(lo*hi); (std::string(derive(yang14(m)).climate)=="runaway" ? hi : lo)=m; }
        Row r{"locked","inner edge, 3400 K star",std::sqrt(lo*hi),1.626,1.46,1.79,"S_earth",
              "Yang et al. 2014a (CAM3) 1.626; the deck shields the day side and the dry night side radiates (Yang & Abbot 2014, 30 % humidity)"};
        add(r);
    }

    // ---- Cosmic shoreline: the calibration sample (tools/validation/Shoreline.cpp) ----
    // JWST rocky planets, airless and thin-aired Solar System bodies, and the
    // lava worlds, whose air the magma ocean shelters (Nguyen et al. 2026).
    for (const auto& b : shoreline::bodies()) {
        const double bar=value(derive(b.input),"pressurePa")/1e5;
        const bool solar=b.name=="Mercury" || b.name=="Moon" || b.name=="Mars" || b.name=="Earth" || b.name=="Venus";
        Row row{solar ? "shoreline" : "JWST",b.name+" surface pressure",bar,0,b.lo/1e5,b.hi/1e5,"bar",b.ref};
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

#pragma once
// Which liquids a planet has, and where life could use them.
//
// Exoplanet.h derives a planet's surface temperature and pressure. This header
// asks, for each liquid that astrobiology discusses as a medium for life
// (Bains 2004; NRC 2007; Schulze-Makuch & Irwin 2008), whether it is liquid
// there, how wide its liquid range is at that pressure, whether the planet
// would have it at all, and what chemistry it allows. Then it lists the
// habitats: the surface, water under the ice (with the depth of the ice from
// the planet's internal heat), a temperate cloud layer above a hot surface,
// and an ocean under a hydrogen envelope.
//
//   phases     melting point (pressure ignored); boiling point from the
//              Clausius-Clapeyron relation through a measured point of the
//              vapour curve, at most the critical point; above the critical
//              temperature and pressure the fluid is supercritical
//   ice shell  conductive ice, thickness = k (273 K - T_surface) / q, k = 2.5 W/m/K,
//              q = Earth's mean 87 mW/m^2 scaled by M / R^2 and (age / 4.57 Gyr)^-0.5,
//              plus the tidal heat of an eccentric locked orbit (ExoplanetTide.h)
//   clouds     dry adiabat T = T_s (p / p_s)^(R / c_p), R / c_p from the CO2 share
//              (0.19 for CO2, 0.286 for N2): the level where it is 300 K
//
// Physical data are textbook values (NIST Chemistry WebBook, CRC Handbook).
// The rank of a solvent is a heuristic of the literature's criteria (liquid
// range, polarity, temperature for chemistry, whether known life uses it),
// not a measured probability.
#include "DetMath.h"
#include "ExoplanetTide.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet {

struct Liquid {
    const char* id;
    const char* formula;
    double meltK;          // melting point (eutectic for a mixture)
    double refK, refPa;    // a point on the vapour-pressure curve (normal boiling point, or triple point for CO2)
    double heatJmol;       // heat of vaporisation; 0: boiling point taken as fixed
    double triplePa;       // below this total pressure the liquid cannot exist
    double critK, critPa;  // critical point
    double dielectric;     // relative permittivity near the melting point: >15 dissolves ions like water
    double viscosityMPaS;  // near the melting point: diffusion, so how fast molecules meet
    bool knownLife;        // Earth's life uses it
};

// NIST Chemistry WebBook / CRC Handbook values. Sulfuric acid: 98 % acid
// (boils with decomposition at 610 K; Venus cloud droplets are 75-98 %).
// Ammonia-water: the eutectic (~33 % NH3) melts at 176 K; above 273 K it is
// simply water with ammonia, so its range ends there.
inline constexpr Liquid liquids[]={
    {"water","H2O",273.15,373.15,101325,40650,611.657,647.1,22.064e6,88,1.79,true},
    {"ammonia-water","NH3*nH2O",176,373.15,101325,40650,611.657,647.1,22.064e6,40,4.0,false},
    {"ammonia","NH3",195.4,239.8,101325,23350,6060,405.4,11.33e6,22,0.25,false},
    {"sulfuric-acid","H2SO4",283.5,610,101325,0,0,925,6.4e6,100,26.7,false},
    {"carbon-dioxide","CO2",216.58,216.58,518000,15300,518000,304.13,7.377e6,1.6,0.25,false},
    {"ethane","C2H6",90.35,184.6,101325,14690,1.1,305.3,4.872e6,1.9,1.3,false},
    {"methane","CH4",90.69,111.65,101325,8190,11700,190.56,4.599e6,1.7,0.2,false},
    {"nitrogen","N2",63.15,77.36,101325,5570,12520,126.2,3.396e6,1.4,0.16,false},
};

// What one liquid does on this planet.
struct SolventState {
    const Liquid* liquid=nullptr;
    const char* phase="gas";       // liquid, solid, gas, supercritical
    double boilK=0;                // boiling point at the surface pressure
    double rangeK=0;               // liquid range at that pressure (boiling - melting)
    double marginK=0;              // distance to the nearest phase edge; < 0: not liquid by that much
    bool present=false;            // the planet would have this substance at the surface
    bool presenceAssumed=false;    // present only if a condition this model does not track holds
    std::string presence;          // why it is or is not there
    double rankPermille=0;         // heuristic suitability for life where it is liquid and present
    bool beltOnly=false;           // liquid only in the warmest belt (the mean is too cold)
};

// Where life could be, and on what.
struct Habitat {
    const char* where;             // surface, subsurface, clouds, under-envelope
    const char* solvent;
    double temperatureC=0, pressurePa=0, depthKm=0;
    const char* energy="";
    bool knownLife=false;          // conditions Earth's life tolerates
    bool speculative=false;
    std::string because;
    std::vector<const char*> sources;
};

// What the solvent model needs from the planet.
struct Facts {
    double surfaceK, warmestK, pressurePa, co2Pa, backgroundPa, waterOceans, massEarth, radiusEarth, ageGyr, flux, equilibriumK;
    bool envelope, runaway, liquidWater, frozen;
    double tidalMilliW=0;   // tidal heat of an eccentric locked orbit (ExoplanetTide.h)
    double eccentricity=0, periodS=0;   // set for a locked orbit: tides inside an ice shell
};

namespace solvent {
namespace ref {
inline constexpr const char* nist="NIST Chemistry WebBook, SRD 69 (Linstrom & Mallard, eds.): phase-change data, https://webbook.nist.gov/chemistry/";
inline constexpr const char* schulze08="Schulze-Makuch & Irwin 2008, Life in the Universe: Expectations and Constraints (Springer), ch. 7: alternative solvents";
inline constexpr const char* kuhn79="Kuhn & Atreya 1979, Icarus 37, 207: ammonia is photolysed in an atmosphere within decades";
inline constexpr const char* mckay05="McKay & Smith 2005, Icarus 178, 274: methanogenic life in liquid methane on Titan (acetylene + H2)";
inline constexpr const char* budisa14="Budisa & Schulze-Makuch 2014, Life 4, 331: supercritical CO2 as a solvent for life";
inline constexpr const char* hallsworth21="Hallsworth et al. 2021, Nature Astronomy 5, 665: water activity of Venus's clouds (0.004) is far below life's limit";
inline constexpr const char* stevenson17="Stevenson et al. 2017, Environmental Microbiology 19, 687: cell division down to water activity 0.585";
inline constexpr const char* seager21="Seager et al. 2021, Astrobiology 21, 1206: a proposed life cycle for an aerial biosphere in Venus's clouds";
inline constexpr const char* seager23="Seager et al. 2023, PNAS 120, e2220007120: nucleic-acid bases are stable in concentrated sulfuric acid";
inline constexpr const char* madhusudhan21="Madhusudhan, Piette & Constantinou 2021, ApJ 918, 1: hycean worlds, oceans under hydrogen";
inline constexpr const char* shorttle24="Shorttle et al. 2024, ApJL 962, L8: K2-18 b's spectrum fits a magma ocean too";
inline constexpr const char* leconte24="Leconte et al. 2024, A&A (doi:10.1051/0004-6361/202348928): 3D climate of K2-18 b, an ocean under its hydrogen needs a Bond albedo above ~0.5";
inline constexpr const char* hu25="Hu et al. 2025: JWST NIRSpec of K2-18 b, CH4 and CO2 in hydrogen, no NH3, a water-rich interior";
inline constexpr const char* wogan24="Wogan et al. 2024, ApJL 963, L7: K2-18 b fits a gas-rich mini-Neptune with no habitable surface";
inline constexpr const char* davies10="Davies & Davies 2010, Solid Earth 1, 5: Earth's surface heat flow, 87 mW/m2 on average";
inline constexpr const char* petrenko99="Petrenko & Whitworth 1999, Physics of Ice (OUP): thermal conductivity of ice ~2.5 W/m/K";
}

using dmath::exp;
using dmath::log;
using dmath::pow;

inline double boiling(const Liquid& l,double p) {
    if (l.heatJmol<=0) return l.refK;
    const double inv=1/l.refK-8.314462618*log(std::max(p,1e-3)/l.refPa)/l.heatJmol;
    return inv>0 ? std::min(1/inv,l.critK) : l.critK;
}

inline SolventState state(const Liquid& l,double T,double p) {
    SolventState s;
    s.liquid=&l;
    s.boilK=boiling(l,p);
    s.rangeK=std::max(0.0,s.boilK-l.meltK);
    // Supercritical only while still dense (below ~1.2 T_c): far above it, it is just a gas.
    if (T>l.critK && p>l.critPa && T>1.2*l.critK) { s.phase="gas"; s.marginK=1.2*l.critK-T; return s; }
    if (T>l.critK && p>l.critPa) { s.phase="supercritical"; s.marginK=std::min(T-l.critK,(p-l.critPa)/l.critPa*l.critK); return s; }
    if (p<l.triplePa) { s.phase=T<l.meltK ? "solid" : "gas"; s.marginK=-std::max(l.meltK-T,0.0)-1; return s; }
    if (T<l.meltK) { s.phase="solid"; s.marginK=T-l.meltK; return s; }
    if (T>s.boilK) { s.phase="gas"; s.marginK=s.boilK-T; return s; }
    s.phase="liquid";
    s.marginK=std::min(T-l.meltK,s.boilK-T);
    return s;
}

// A number for a sentence: %g turns 4140 into "4.14e+03", a reader wants "4140". Above 1e5 the exponent stays.
inline std::string fmt(const char* f,double v) {
    char b[96];
    std::snprintf(b,sizeof b,f,v);
    const std::string s=b;
    const auto e=s.find("e+0");
    if (e==std::string::npos || e+4!=s.size() || s[e+3]>'5') return s;
    std::snprintf(b,sizeof b,"%.0f",std::strtod(s.c_str(),nullptr));
    return b;
}

// Would the planet have this substance at its surface at all?
inline void presence(SolventState& s,const Facts& f) {
    const std::string id=s.liquid->id;
    const double T=f.surfaceK;
    if (f.envelope) { s.presence="no surface: a deep hydrogen envelope"; return; }
    if (id=="water") {
        s.present=f.liquidWater || (f.waterOceans>1e-3 && !f.runaway && T<273.15);
        s.presence=f.runaway ? "the oceans boiled off above the runaway-greenhouse edge" :
                   s.present ? fmt("%.3g",f.waterOceans)+" Earth oceans of water are left" :
                   f.waterOceans>1e-3 ? "the little water left is vapour or trapped in rock, not seas" : "the water escaped to space";
    } else if (id=="ammonia" || id=="ammonia-water") {
        // Icy bodies carry a few % NH3 in their water ice (comets ~1 %); in an
        // air, ultraviolet light splits it within decades (Kuhn & Atreya 1979).
        s.present=f.waterOceans>0.01 && T<273;
        s.presenceAssumed=s.present;
        s.presence=s.present ? "only if the ice holds ammonia, as icy moons do: in the air ultraviolet light destroys it within decades"
                             : f.waterOceans<=0.01 ? "too little water and ice for ammonia ices" : "warmer than ice: any ammonia dissolves in the sea and photolyses in the air";
    } else if (id=="sulfuric-acid") {
        // Venus: volcanic SO2 + water vapour + sunlight make H2SO4 clouds over
        // a dry CO2 surface; the droplets, not the ground, are the liquid.
        s.present=f.runaway || (f.co2Pa>1e6 && !f.liquidWater && T>373);
        s.presence=s.present ? "volcanic SO2 and the last water vapour make sulfuric-acid clouds over a dry, hot surface, as on Venus"
                             : "needs a dry, hot, sulfur-rich air (a Venus): here water or cold takes the sulfur out of the air";
    } else if (id=="carbon-dioxide") {
        s.present=f.co2Pa>s.liquid->triplePa;
        s.presence=s.present ? fmt("%.3g",f.co2Pa/1e5)+" bar of CO2 in the air" : fmt("%.2g",f.co2Pa)+" Pa of CO2: below its triple point, it cannot be liquid";
    } else if (id=="methane" || id=="ethane") {
        // This model's outgassed carbon is CO2; a cold world whose carbon is
        // reduced (Titan) keeps CH4, and sunlight makes ethane from it.
        s.present=T<200 && f.pressurePa>=1e4;
        s.presenceAssumed=s.present;
        s.presence=s.present ? "only if the planet's carbon stayed reduced (as on Titan): this model outgasses CO2"
                             : T>=200 ? "too warm: methane and ethane stay gas" : "too thin an air to hold liquid hydrocarbons";
    } else if (id=="nitrogen") {
        s.present=f.backgroundPa>s.liquid->triplePa;
        s.presence=s.present ? "the air is mostly nitrogen" : "too little nitrogen in the air";
    }
}

// Heuristic suitability (permille) of the literature's criteria: a wide liquid
// range (it survives climate swings), polarity (dissolves salts and makes
// membranes self-assemble), a temperature where chemistry is neither frozen
// nor torn apart, and whether known life uses it.
inline double rank(const SolventState& s,double T) {
    if (std::string(s.phase)!="liquid" && std::string(s.phase)!="supercritical") return 0;
    if (!s.present) return 0;
    const auto& l=*s.liquid;
    const double range=std::string(s.phase)=="supercritical" ? 0.6 : std::min(1.0,s.rangeK/100);
    const double polar=l.dielectric>=15 ? 1 : 0.35;
    const double warm=T<150 ? 0.4 : T<240 ? 0.7 : T<=395 ? 1 : T<=500 ? 0.5 : 0.1;
    return 1000*range*polar*warm*(l.knownLife ? 1 : 0.6)*(s.presenceAssumed ? 0.7 : 1);
}

// Life's chemistry in this liquid, in words.
inline const char* chemistry(const Liquid& l) {
    const std::string id=l.id;
    if (id=="water") return "carbon chemistry in water: proteins, nucleic acids, lipid-bilayer membranes";
    if (id=="ammonia-water" || id=="ammonia")
        return "ammonia dissolves ions like water but is a stronger base: amide and amine chemistry instead of acids; NH bonds take the role of OH";
    if (id=="sulfuric-acid")
        return "concentrated acid destroys most Earth biochemistry, though some nucleic-acid bases and amino acids survive it; any life would need acid-stable polymers";
    if (id=="carbon-dioxide")
        return "supercritical CO2 dissolves non-polar organics and keeps some enzymes working, but not ions: water pockets would still be needed";
    return "a cold non-polar liquid: no ions, no self-assembling bilayers; polymers would need polar backbones and 'inside-out' membranes, which may not form";
}

// Conductive ice shell over a liquid layer: k dT / q.
inline double radiogenicMilliW(const Facts& f) {
    return 87*f.massEarth/(f.radiusEarth*f.radiusEarth)*pow(std::max(f.ageGyr,0.05)/4.57,-0.5);
}
inline double heatFluxMilliW(const Facts& f) { return radiogenicMilliW(f)+f.tidalMilliW; }
inline double iceShellKm(const Facts& f) {
    const double q=heatFluxMilliW(f)/1000;
    return std::max(0.0,2.5*(273.15-f.surfaceK)/std::max(q,1e-4))/1000;
}
// The shell with its own tidal heat (tide::shell): an eccentric locked orbit flexes it.
inline tide::Shell tidalShell(const Facts& f) {
    if (!(f.eccentricity>0) || !(f.periodS>0)) return {};
    return tide::shell({f.massEarth*5.9722e24,f.radiusEarth*6.371e6,f.periodS,f.eccentricity},std::max(heatFluxMilliW(f)/1000,1e-4),f.surfaceK);
}

// The level of a hot thick air where it is 300 K, along a dry adiabat.
inline double cloudPa(const Facts& f) {
    const double share=f.pressurePa>0 ? f.co2Pa/f.pressurePa : 0;
    const double kappa=0.286+(0.19-0.286)*std::min(std::max(share,0.0),1.0);
    return f.pressurePa*pow(300/f.surfaceK,1/kappa);
}

struct Result {
    std::vector<SolventState> solvents;
    std::vector<Habitat> habitats;
    double iceShellKm=0, heatFluxMilliW=0, cloudDeckPa=0;
    double shellTideMilliW=0;   // tidal heat made inside the ice shell (per m^2 of surface)
};

inline Result assess(const Facts& f) {
    Result r;
    const double T=f.surfaceK, p=f.pressurePa;
    for (const auto& l : liquids) {
        // Condensable liquids feel the whole air; CO2 and N2 their own partial pressure.
        const std::string id=l.id;
        const double own=id=="carbon-dioxide" ? f.co2Pa : id=="nitrogen" ? f.backgroundPa : p;
        auto s=state(l,T,own);
        // Frozen on average but liquid in the warmest belt (tropics, the day side).
        if (std::string(s.phase)=="solid" && f.warmestK>T) {
            auto w=state(l,f.warmestK,own);
            if (std::string(w.phase)=="liquid") { s=w; s.beltOnly=true; }
        }
        presence(s,f);
        // A cold mixture is liquid only below water's melting point (above it, it is water).
        if (id=="ammonia-water" && !f.envelope && T>=273.15 && std::string(s.phase)=="liquid") { s.phase="liquid"; s.present=false; s.presence="above 273 K this is ordinary water"; }
        s.rankPermille=rank(s,s.beltOnly ? f.warmestK : T);
        r.solvents.push_back(s);
    }
    std::stable_sort(r.solvents.begin(),r.solvents.end(),[](const SolventState& a,const SolventState& b) { return a.rankPermille>b.rankPermille; });
    r.heatFluxMilliW=heatFluxMilliW(f);

    // ---- surface ----
    if (f.liquidWater) {
        Habitat h{"surface","water",T-273.15,p};
        h.energy="starlight, then chemistry";
        h.knownLife=true;
        h.because="Liquid water at the surface: the habitat of Earth's own life.";
        r.habitats.push_back(h);
    } else if (!f.envelope) {
        for (const auto& s : r.solvents) {
            // Sulfuric acid is a cloud liquid, never a sea (habitat "clouds" below).
            if (s.rankPermille<=0 || s.liquid->knownLife || std::string(s.liquid->id)=="sulfuric-acid") continue;
            Habitat h{"surface",s.liquid->id,T-273.15,p};
            h.speculative=true;
            h.energy=std::string(s.liquid->id)=="methane" || std::string(s.liquid->id)=="ethane" ? "acetylene and hydrogen from sunlit air (Titan's proposed chemistry)" :
                     f.flux>0.01 ? "starlight" : "chemistry";
            h.because=std::string(std::string(s.phase)=="liquid" ? "Liquid " : "Supercritical ")+s.liquid->formula+" at the surface ("+s.phase+", "+fmt("%.0f",s.marginK)+" K from a phase edge; "+s.presence+"): "+
                      chemistry(*s.liquid)+". No known life uses it.";
            h.sources={ref::nist,ref::schulze08};
            if (std::string(s.liquid->id)=="methane" || std::string(s.liquid->id)=="ethane") h.sources.push_back(ref::mckay05);
            if (std::string(s.liquid->id)=="carbon-dioxide") h.sources.push_back(ref::budisa14);
            if (std::string(s.liquid->id).rfind("ammonia",0)==0) h.sources.push_back(ref::kuhn79);
            r.habitats.push_back(h);
            break;
        }
    }
    // ---- water under the ice ----
    if (!f.envelope && !f.runaway && !f.liquidWater && f.waterOceans>0.01 && T<273.15) {
        Habitat h{"subsurface","water",0,0};
        r.iceShellKm=iceShellKm(f);
        const auto sh=tidalShell(f);
        if (sh.tideW*1000>=.01) { r.shellTideMilliW=sh.tideW*1000; r.iceShellKm=sh.thicknessM/1000; }
        h.depthKm=r.iceShellKm;
        h.pressurePa=p+917*9.80665*f.massEarth/(f.radiusEarth*f.radiusEarth)*h.depthKm*1000;
        h.energy="hydrogen from water-rock reactions (serpentinisation), no light";
        h.knownLife=true;
        h.because="Internal heat "+fmt("%.0f",r.heatFluxMilliW)+" mW/m2 (Earth 87"+(f.tidalMilliW>0 ? ", "+fmt("%.0f",f.tidalMilliW)+" of it tidal" : std::string())+")"+
                  (r.shellTideMilliW>0 ? " and "+fmt("%.2g",r.shellTideMilliW)+" mW/m2 of tides in the ice itself" : std::string())+" keeps water liquid under "+fmt("%.2g",h.depthKm)+
                  " km of ice (conduction through ice from "+fmt("%.0f",T-273.15)+" C to 0 C). Ice this thick blocks starlight: life there would feed on rock chemistry.";
        h.sources={ref::davies10,ref::petrenko99};
        r.habitats.push_back(h);
    }
    // ---- temperate clouds above a hot surface ----
    if (!f.envelope && T>373 && p>2e5) {
        r.cloudDeckPa=cloudPa(f);
        if (r.cloudDeckPa>1e4) {
            Habitat h{"clouds",f.runaway || !f.liquidWater ? "sulfuric-acid" : "water",26.85,r.cloudDeckPa};
            h.speculative=true;
            h.energy="starlight inside the cloud deck";
            h.because="The air cools upward: at "+fmt("%.2g",r.cloudDeckPa/1e5)+" bar it is 27 C, as in Venus's middle clouds (~55 km). "
                      "But clouds over a dry hot planet are concentrated sulfuric acid: water activity ~0.004, far below the 0.585 at which any known cell divides. "
                      "Only a life that does not need free water could live there.";
            h.sources={ref::hallsworth21,ref::stevenson17,ref::seager21,ref::seager23};
            r.habitats.push_back(h);
        }
    }
    // ---- an ocean under a hydrogen envelope ----
    if (f.envelope) {
        Habitat h{"under-envelope","water",0,0};
        h.speculative=true;
        h.energy="starlight through the hydrogen, if the envelope is thin";
        const bool cool=f.equilibriumK<500;
        h.because=cool ? "Equilibrium temperature "+fmt("%.0f",f.equilibriumK)+" K: if the envelope were only a thin layer of hydrogen over a water ocean (a 'hycean' world), the ocean could be temperate. "
                         "The same spectra fit a deep gas envelope or a magma ocean, so this is a hypothesis, not a finding."
                       : "Equilibrium temperature "+fmt("%.0f",f.equilibriumK)+" K: too hot even for a hycean ocean (it needs under ~500 K).";
        h.temperatureC=f.equilibriumK-273.15;
        h.sources={ref::madhusudhan21,ref::shorttle24,ref::wogan24};
        if (cool) r.habitats.push_back(h);
    }
    return r;
}
} // namespace solvent
} // namespace aiverse::genesis::exoplanet

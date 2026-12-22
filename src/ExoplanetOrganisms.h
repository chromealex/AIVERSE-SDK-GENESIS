#pragma once
// Which of Earth's organisms could stay alive under a planet's conditions.
//
// The `exoplanet` verdict asks whether there is liquid water. This header asks
// the narrower question of Apai et al. (2025, PSJ 6, 165): given the habitat
// the model derives, is it inside the measured limits of a real group of
// organisms? Each limit is the most extreme condition at which growth (or, where
// said, metabolism) has been measured, with its source.
//
// What it does not say: that such organisms, or any life, are there. A group
// is "viable" if its members could live on once brought there. Its chances of
// arising are not part of this number.
//
//   temperature   the global mean (what a one-temperature model compares) and
//                 the range from the coldest to the warmest part of the surface
//   brine         below 0 C pure water is ice: what stays liquid between the
//                 grains is brine in equilibrium with it, whose water activity
//                 is the ratio of the vapour pressures of ice and supercooled
//                 water (Murphy & Koop 2005): 0.86 at -15 C, 0.82 at -20 C
//   pressure      the air at the surface; under ice the weight of the ice too
//   light         photosynthetic photons at the surface against the lowest
//                 light that algae have been seen to grow in
//   air           O2 and CO2 for animals
//   acidity       pH of the water. On a planet it is a range (ExoplanetOcean.h);
//                 a group is ruled out only if the whole range is outside its
//                 limits, and `acidityOpen` says that part of it is
//
// Limits are taken one at a time, as the literature measures them. Organisms at
// two limits at once usually fail earlier (Harrison et al. 2013, Trends Microbiol. 21, 204), so "viable"
// is the optimistic side. Not modelled: salts that destroy membranes
// (chaotropic Mg and Ca), ultraviolet, nutrients, toxic gases other than CO2.
#include "DetMath.h"
#include "Exoplanet.h"
#include "ExoplanetOcean.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::organisms {

namespace ref {
inline constexpr const char* apai25="Apai et al. 2025, PSJ 6, 165: a terminology and quantitative framework for assessing habitability, doi:10.3847/PSJ/addda8";
inline constexpr const char* rivkina07="Rivkina et al. 2007, FEMS Microbiol. Ecol. 61, 1: methane formed in permafrost down to -16.5 C, doi:10.1111/j.1574-6941.2007.00315.x";
inline constexpr const char* takai08="Takai et al. 2008, PNAS 105, 10949: Methanopyrus kandleri grows at 122 C, doi:10.1073/pnas.0712334105";
inline constexpr const char* miller88="Miller et al. 1988: Methanococcus jannaschii makes methane at 75 MPa (as cited by Apai et al. 2025)";
inline constexpr const char* oren99="Oren 1999, Microbiol. Mol. Biol. Rev. 63, 334: salt limits by metabolism, doi:10.1128/mmbr.63.2.334-348.1999";
inline constexpr const char* mykytczuk13="Mykytczuk et al. 2013, ISME J. 7, 1211: Planococcus halocryophilus divides at -15 C, doi:10.1038/ismej.2013.8";
inline constexpr const char* clarke14="Clarke 2014, Int. J. Astrobiology 13, 141: the thermal limits to life on Earth, doi:10.1017/S1473550413000438";
inline constexpr const char* kusube17="Kusube et al. 2017, Int. J. Syst. Evol. Microbiol. 67: Colwellia marinimaniae grows at 140 MPa, doi:10.1099/ijsem.0.001671";
inline constexpr const char* schuerger13="Schuerger et al. 2013, Astrobiology 13, 115: Serratia liquefaciens grows at 7 mbar, 0 C, in CO2, doi:10.1089/ast.2011.0811";
inline constexpr const char* stevenson15="Stevenson et al. 2015, ISME J. 9, 1333: water-activity limits of the three domains of life, doi:10.1038/ismej.2014.219";
inline constexpr const char* stevenson17="Stevenson et al. 2017, Environ. Microbiol. 19, 687: cell division down to water activity 0.585";
inline constexpr const char* miller98="Miller, Wingard & Castenholz 1998, Appl. Environ. Microbiol. 64, 3893: hot-spring Synechococcus, photosynthetic life ends at ~73 C, doi:10.1128/aem.64.10.3893-3899.1998";
inline constexpr const char* hoppe24="Hoppe et al. 2024, Nature Communications 15, 7385: Arctic microalgae grow at <= 0.04 umol photons/m2/s, doi:10.1038/s41467-024-51636-8";
inline constexpr const char* mills14="Mills et al. 2014, PNAS 111, 4168: a sponge lives at 0.5 % of today's O2, doi:10.1073/pnas.1400547111";
inline constexpr const char* schwieterman19="Schwieterman et al. 2019, ApJ 878, 19: CO2 limits for complex life (fish die acutely at 0.03-0.05 bar), doi:10.3847/1538-4357/ab1d52";
inline constexpr const char* brauer06="Brauer et al. 2006, Nature 442, 192: a peat-bog methanogen, little methane left at pH 4.0, doi:10.1038/nature04810";
inline constexpr const char* khomyakova23="Khomyakova et al. 2023, Front. Microbiol. 14, 1233691: a soda-lake methanogen grows at pH 7.7-10.2, doi:10.3389/fmicb.2023.1233691";
inline constexpr const char* merino19="Merino et al. 2019, Front. Microbiol. 10, 780: limits of life; Picrophilus at pH -0.06 (Schleper et al. 1996), Serpentinomonas at 12.5 (Suzuki et al. 2014), https://pmc.ncbi.nlm.nih.gov/articles/PMC6476344";
inline constexpr const char* hynek18="Hynek et al. 2018, Astrobiology 18, 923: Acidiphilium alive in a crater lake at pH 0.29, doi:10.1089/ast.2017.1719";
inline constexpr const char* brock73="Brock 1973, Science 179, 480: no cyanobacteria below pH 4-5, where algae flourish, doi:10.1126/science.179.4072.480";
inline constexpr const char* yi24="Yi et al. 2024, Environ. Microbiol. Rep. 16, e13323: soda-lake cyanobacteria grow up to pH 11.4, doi:10.1111/1758-2229.13323";
inline constexpr const char* toplin08="Toplin et al. 2008, Appl. Environ. Microbiol. 74, 2822: red algae (Cyanidiales) at pH 0.2-4 and up to 56 C, https://pmc.ncbi.nlm.nih.gov/articles/PMC2394875";
inline constexpr const char* roesler02="Roesler et al. 2002, Limnol. Oceanogr. 47, 440: the green alga Picocystis grows at pH 4-12, https://pubs.usgs.gov/publication/70185661";
inline constexpr const char* weisse13="Weisse et al. 2013, Freshwater Biology 58, 1008: a rotifer of acid mining lakes grows at pH 2.7, doi:10.1111/fwb.12104";
inline constexpr const char* shih19="Shih et al. 2019, Current Biology 29, 3339: nematodes in Mono Lake, pH 10, doi:10.1016/j.cub.2019.08.024";
inline constexpr const char* murphy05="Murphy & Koop 2005, Q. J. R. Meteorol. Soc. 131, 1539: vapour pressures of ice and supercooled water, doi:10.1256/qj.04.94";
}

// One group of organisms and the ends of its measured range. 0 on a minimum, or
// a huge maximum: no such limit applies or none was found. Two ends are borrowed:
// the 7 mbar minimum was measured on a bacterium and is used for every group (pure
// water boils at 0 C just below it anyway), and the animals' water activity is the
// lowest of any eukaryote (a fungus), so it is generous to them. Animals live at
// the bottom of the deepest trench (~110 MPa).
struct Group {
    const char* id;
    const char* what;
    double minK, maxK;
    double minActivity;              // water activity
    double minPa, maxPa;
    double minPH, maxPH;
    double minPhotons=0;             // umol photons / m2 / s, daily mean
    double minOxygenPa=0;
    double maxCarbonDioxidePa=1e300;
    std::vector<const char*> sources;
};

inline const std::vector<Group>& groups() {
    static const std::vector<Group> all{
        {"methanogens","methane-making archaea; they need H2 (volcanoes, water on rock) or methyl compounds, no light, no O2",
         273.15-16.5,limits::lifeK,0.80,700,75e6,4.0,10.2,0,0,1e300,{ref::rivkina07,ref::takai08,ref::miller88,ref::oren99,ref::brauer06,ref::khomyakova23}},
        {"bacteria","bacteria living on chemistry or organic matter",
         273.15-15,273.15+100,0.748,700,140e6,0.29,12.5,0,0,1e300,{ref::mykytczuk13,ref::clarke14,ref::kusube17,ref::schuerger13,ref::stevenson15,ref::hynek18,ref::merino19}},
        {"cyanobacteria","oxygen-making bacteria",
         273.15,273.15+73,0.755,700,140e6,4.0,11.4,0.04,0,1e300,{ref::apai25,ref::miller98,ref::oren99,ref::hoppe24,ref::brock73,ref::yi24}},
        {"algae","single-celled plants (eukaryotes)",
         273.15-2,273.15+56,0.739,700,140e6,0.2,12,0.04,0,1e300,{ref::clarke14,ref::stevenson15,ref::hoppe24,ref::toplin08,ref::roesler02}},
        {"animals","many-celled animals, from sponges and worms up; large active ones need far more O2 (the model's 2.1 kPa)",
         273.15-2,limits::animalK,0.632,700,110e6,2.7,10,0,0.005*21230,limits::animalCo2Pa,{ref::clarke14,ref::stevenson15,ref::mills14,ref::schwieterman19,ref::weisse13,ref::shih19}},
        {"any-cell","the outer envelope of every group measured: no single organism reaches all its ends",
         273.15-16.5,limits::lifeK,0.585,700,140e6,-0.06,12.5,0,0,1e300,{ref::rivkina07,ref::takai08,ref::stevenson17,ref::kusube17,ref::merino19}},
    };
    return all;
}

// Water activity of brine in equilibrium with ice at T (1 at and above 0 C):
// e_ice / e_water, Murphy & Koop (2005) eqs. 7 and 10 (110-273 K; 123-332 K).
inline double iceActivity(double T) {
    if (T>=273.15) return 1;
    T=std::max(T,125.0);
    const double l=dmath::log(T);
    const double ice=9.550426-5723.265/T+3.53068*l-0.00728332*T;
    const double x=0.0415*(T-218.8), e=dmath::exp(-2*x), tanh=(1-e)/(1+e);
    const double water=54.842763-6763.22/T-4.210*l+0.000367*T+tanh*(53.878-1331.22/T-9.44523*l+0.014025*T);
    return std::min(1.0,dmath::exp(ice-water));
}

// The conditions one habitat offers. NaN: not known, not judged.
struct Conditions {
    double meanK=0, coldestK=0, warmestK=0;
    double pressurePa=0;
    double activity=1;               // of the liquid itself; ice lowers it further
    double photons=1e3;
    double oxygenPa=unknown, carbonDioxidePa=unknown;
    double lowPH=unknown, highPH=unknown;    // the range the water's pH may lie in
    bool water=true;                 // there is water at all (liquid, or ice with brine)
};

struct Viability {
    bool mean=false;                 // at the global mean temperature
    bool anywhere=false;             // somewhere between the coldest and the warmest part
    std::string limit;               // everything that rules the group out (empty if viable anywhere)
    bool acidityOpen=false;          // viable, but part of the water's possible pH is outside the limits
};

inline bool temperatureFits(const Group& g,const Conditions& c,double T,double boilK) {
    return T>=g.minK && T<=std::min(g.maxK,boilK) && std::min(c.activity,iceActivity(T))>=g.minActivity;
}

inline Viability judge(const Group& g,const Conditions& c) {
    Viability v;
    if (!c.water) { v.limit="no water"; return v; }
    auto out=[&](bool bad,const char* why) { if (bad) v.limit+=(v.limit.empty() ? "" : ", ")+std::string(why); };
    out(c.pressurePa<g.minPa,"pressure too low");
    out(c.pressurePa>g.maxPa,"pressure too high");
    out(c.activity<g.minActivity,"too salty or dry");
    out(c.photons<g.minPhotons,"too dark");
    out(known(c.oxygenPa) && c.oxygenPa<g.minOxygenPa,"too little O2");
    out(known(c.carbonDioxidePa) && c.carbonDioxidePa>g.maxCarbonDioxidePa,"too much CO2");
    out(known(c.highPH) && c.highPH<g.minPH,"too acid");
    out(known(c.lowPH) && c.lowPH>g.maxPH,"too alkaline");
    if (!v.limit.empty()) return v;
    // Below 0 C activity falls with temperature, so the group's window is one interval.
    const double boil=detail::boiling(c.pressurePa);
    double lo=g.minK, hi=std::min(g.maxK,boil);
    if (iceActivity(lo)<g.minActivity) {
        double a=lo, b=273.15;
        for (int i=0;i<40;++i) { const double m=(a+b)/2; (iceActivity(m)<g.minActivity ? a : b)=m; }
        lo=b;
    }
    v.mean=temperatureFits(g,c,c.meanK,boil);
    v.anywhere=v.mean || (c.warmestK>=lo && c.coldestK<=hi);
    v.acidityOpen=v.anywhere && ((known(c.lowPH) && c.lowPH<g.minPH) || (known(c.highPH) && c.highPH>g.maxPH));
    if (!v.anywhere) v.limit=c.warmestK<lo ? "too cold" : "too hot";
    return v;
}

// Earth's surface photosynthetic light, global daily mean: ~185 W/m2 of sunlight
// x 0.45 x 4.57 umol/J. The dimmest light algae use is 10^4 times less, so an
// error of a factor of a few here changes nothing.
inline constexpr double earthPhotons=380;

// The surface of a derived planet.
inline Conditions surface(const Planet& p) {
    Conditions c;
    const std::string climate=p.climate;
    c.meanK=value(p,"surfaceK");
    c.warmestK=std::max(c.meanK,value(p,"warmestK"));
    // A spinning planet's coldest belt is not modelled: its range starts at the mean.
    bool night=false;
    for (const auto& q : p.quantities) if (std::string(q.key)=="nightK") night=true;
    c.coldestK=night ? std::min(c.meanK,value(p,"nightK")) : c.meanK;
    c.pressurePa=value(p,"pressurePa");
    c.photons=earthPhotons*value(p,"photonsEarth");
    c.oxygenPa=c.pressurePa*value(p,"oxygenPermille")/1000;
    c.carbonDioxidePa=c.pressurePa*value(p,"carbonDioxidePpm")*1e-6;
    const auto acid=ocean::acidity(p);
    c.lowPH=acid.low; c.highPH=acid.high;
    // Ice counts as water: brine lives in it below 0 C. Boiled-off, enveloped
    // and dry planets have none.
    c.water=p.liquidWater || (climate=="frozen" && value(p,"waterOceans")>0.01);
    // Where the planet has no liquid water by its own verdict, only the brine in
    // the ice counts, however hot a dry noon gets.
    if (!p.liquidWater) for (double* t : {&c.meanK,&c.warmestK,&c.coldestK}) *t=std::min(*t,273.1);
    return c;
}

// One group on one planet.
struct Outcome {
    const Group* group=nullptr;
    Viability surface;
    bool underIce=false;             // in the water below the ice, if the planet has any
};

inline std::vector<Outcome> assess(const Planet& p) {
    std::vector<Outcome> out;
    const auto c=surface(p);
    const Habitat* deep=nullptr;
    for (const auto& h : p.habitats) if (std::string(h.where)=="subsurface" && std::string(h.solvent)=="water") deep=&h;
    for (const auto& g : groups()) {
        Outcome o{&g,judge(g,c),false};
        if (deep) {
            Conditions d;
            d.meanK=d.coldestK=d.warmestK=273.15+deep->temperatureC;
            d.pressurePa=deep->pressurePa;
            d.photons=0;
            d.oxygenPa=0;            // no light, no photosynthesis to make it
            o.underIce=judge(g,d).anywhere;
        }
        out.push_back(o);
    }
    return out;
}
} // namespace aiverse::genesis::exoplanet::organisms

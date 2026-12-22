#pragma once
// Minds from a planet's data: the chance of a thinking species, when it would
// come, where it would live and how far its technology could go there.
//
// Three layers, each with how sure it is:
//   odds      the intelligence step of the biosphere chain (ExoplanetBiosphere.h)
//             under both readings of Earth's record; `hard` (Carter 1983;
//             Snyder-Beattie et al. 2021) is the default, `gated` (Mills et al.
//             2025) is shown beside it. Absolute odds depend on the prior, so
//             each reading also gives the chance against Earth's own.
//   habitat   land or sea: land needs dry ground (not a water world, an ocean
//             that leaves land) and an ozone shield for land plants; otherwise
//             the minds are aquatic.
//   ceiling   a ladder of technology, each rung with a physical gate, checked in
//             the air of the age the minds would come (median of the default
//             reading): tools; fire (land, fuel, O2 >= 16 % of the air, sure
//             from 18 %, Balbi & Frank 2024); metal (fire at >= 18 %, rock with
//             ore); industry (fossil fuel: land plants buried for >= 0.3 Gyr
//             before the minds, game-level); astronomy (stars seen through the
//             air); spaceflight (chemical rockets up to escape ~27 km/s, about
//             10 Earth masses: Hippke 2019). Sea minds stop before fire: no
//             metal under water.
// Body hints (size from gravity, legs, the light the eyes take, the leading
// sense, days) are game-level analogies, tagged so.
//
// Every number is tagged: physics (no assumption about biology), evidence
// (measured on Earth), hypothesis (argued, not tested) or game.
#include "Exoplanet.h"
#include "ExoplanetBiosphere.h"
#include "Fire.h"
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::minds {
using plugins::json::Value;
using exoplanet::detail::fmt;
using I=std::int64_t;

enum class Rung { none, tools, fire, metal, industry, astronomy, spaceflight };
inline const char* name(Rung r) {
    switch (r) {
        case Rung::none: return "none";
        case Rung::tools: return "tools";
        case Rung::fire: return "fire";
        case Rung::metal: return "metal";
        case Rung::industry: return "industry";
        case Rung::astronomy: return "astronomy";
        case Rung::spaceflight: return "spaceflight";
    }
    return "none";
}

namespace ref {
inline constexpr const char* carter83="Carter 1983, Phil. Trans. R. Soc. A 310, 347: the anthropic principle and the hard steps of evolution";
inline constexpr const char* snyder21="Snyder-Beattie, Sandberg, Drexler & Bonsall 2021, Astrobiology 21, 265: the timing of evolutionary transitions suggests intelligent life is rare";
inline constexpr const char* mills25="Mills, Macalady, Frank & Wright 2025, Science Advances (doi:10.1126/sciadv.ads5698): a reassessment of the hard-steps model";
inline constexpr const char* balbi24="Balbi & Frank 2024, Nature Astronomy (doi:10.1038/s41550-023-02112-8): oxygen and the possibility of technospheres (open-air fire from ~18 % O2, combustion not below ~16 %)";
inline constexpr const char* hippke18="Hippke 2019, Int. J. Astrobiology 18, 393: spaceflight from super-Earths is difficult";
inline constexpr const char* catling05="Catling et al. 2005, Astrobiology 5, 415: oxygen needed by large animals";
inline constexpr const char* arney16="Arney et al. 2016, Astrobiology 16, 873: organic haze above CH4/CO2 ~ 0.1";
}

// Thresholds, one place for the whole SDK (Culture.h and Sapience.h use the same).
inline constexpr double fireOxygen=fire::burnPermille/1000.0, sureFireOxygen=fire::surePermille/1000.0, metalOxygen=fire::metalPermille/1000.0;
inline constexpr double chemicalEscapeKmS=27;      // ~10 Earth masses at an Earth-like density (Hippke 2019)
inline constexpr double exhaustKmS=4.4;            // hydrogen-oxygen, the best chemical rocket
inline constexpr double earthOrbitDvKmS=9.4;       // low orbit with gravity and drag losses
inline constexpr double earthEscapeKmS=11.186;
inline constexpr double fossilGyr=0.3;             // land plants buried before the minds (Earth: Devonian to now ~0.4)
inline constexpr double starsPressurePa=1e6;       // above ~10 bar the sky is a glow, not stars (hypothesis)

struct Odds {
    const char* reading="hard";
    double byAge=0, ever=0;          // P(minds by the planet's age), P(before the window closes)
    double vsEarth=0;                // ever / Earth's ever under the same reading
    double medianGyr=std::numeric_limits<double>::quiet_NaN(), lowGyr=medianGyr, highGyr=medianGyr;
};

struct Gate {
    Rung rung;
    bool passed=false;
    std::string because;
    const char* basis="physics";     // physics, evidence, hypothesis, game
    std::vector<const char*> sources;
};

struct Body {
    double sizeVsEarth=1;            // linear size vs an Earth mind (bones carry weight ~ g)
    int supportLegs=2;
    double visionLowNm=400, visionHighNm=700;
    std::string sense, days;
};

struct Report {
    Odds hard, gated;
    const char* habitat="none";      // land, sea, under-ice, none
    std::string habitatWhy;
    double atGyr=0;                  // age the ceiling is checked at
    Rung ceiling=Rung::none;
    std::string stoppedBy;
    std::vector<Gate> ladder;
    Body body;
    double escapeKmS=0, fuelVsEarth=0;
};

namespace detail {
inline const biosphere::StepResult& step(const biosphere::Result& r,biosphere::Step s) {
    for (const auto& x : r.steps) if (x.step==s) return x;
    return r.steps.back();
}
inline Odds odds(const biosphere::Result& r,double earthEver) {
    const auto& s=step(r,biosphere::intelligence);
    Odds o;
    o.reading=biosphere::name(r.hypothesis);
    o.byAge=s.byNow;
    o.ever=s.ever;
    o.vsEarth=earthEver>0 ? s.ever/earthEver : 0;
    o.medianGyr=s.median; o.lowGyr=s.low; o.highGyr=s.high;
    return o;
}
// Earth's own chance of minds before its window closes, per reading (cached).
inline double earthEver(biosphere::Hypothesis h) {
    static const double v[2]={
        step(biosphere::predict(biosphere::earthTrack(),biosphere::defaultPosterior(biosphere::Hypothesis::gated),biosphere::Settings{},4.57,false),biosphere::intelligence).ever,
        step(biosphere::predict(biosphere::earthTrack(),biosphere::defaultPosterior(biosphere::Hypothesis::hard),biosphere::Settings{},4.57,false),biosphere::intelligence).ever};
    return v[h==biosphere::Hypothesis::gated ? 0 : 1];
}
inline std::string pct(double x) { return fmt("%.0f",100*x)+" %"; }
inline double rocketFuel(double dv) { return dmath::exp(dv/exhaustKmS)-1; }
}

// The technology ladder of minds living in `r.habitat` on planet `p` (the planet
// at the minds' age); `buried`: Gyr of land plants before the minds. Fills
// r.ladder, r.ceiling, r.stoppedBy, r.escapeKmS and r.fuelVsEarth.
inline void ladder(Report& r,const Planet& p,double buried) {
    r.ladder.clear();
    r.ceiling=Rung::none;
    r.stoppedBy.clear();
    const bool possible=std::string(r.habitat)!="none";
    const double pressure=value(p,"pressurePa"), o2=value(p,"oxygenPermille")/1000, vesc=value(p,"escapeKmS");
    r.escapeKmS=vesc;
    // ---- ladder ----------------------------------------------------------------------------
    const bool land=std::string(r.habitat)=="land";
    auto add=[&](Rung rung,bool ok,std::string why,const char* basis,std::vector<const char*> src) {
        r.ladder.push_back({rung,ok,std::move(why),basis,std::move(src)});
    };
    add(Rung::tools,possible,possible ? "Hands or their like and stone, shell or bone: tool use is widespread among Earth's animals."
                                      : "No minds to use them.","evidence",{});
    // Fire follows the O2 share, not the partial pressure (Fire.h).
    const auto o2p=I(std::llround(o2*1000)), pa=I(std::llround(pressure));
    const auto level=fire::burns(o2p,pa);
    const bool lit=land && level!=fire::Level::none;
    const bool thin=pa<fire::measuredPa;
    add(Rung::fire,lit,
        !land ? std::string("No fire ")+(std::string(r.habitat)=="sea" || std::string(r.habitat)=="under-ice" ? "under water." : "without minds.")
              : pa<fire::floorPa ? "Air of "+fmt("%.2g",pressure/1000)+" kPa: below the lowest pressure at which anything was seen to burn."
              : o2<fireOxygen ? "Oxygen "+detail::pct(o2)+" of the air: wood does not keep burning below about 16 %, however dense the air."
              : level==fire::Level::hard ? "Oxygen "+detail::pct(o2)+": fire burns but is hard to light below 18 %."+(thin ? " (Thin air: thresholds measured above 41 kPa.)" : "")
              : "Oxygen "+detail::pct(o2)+" and dry wood: open fire lights and keeps burning."+(thin ? " (Thin air: thresholds measured above 41 kPa.)" : ""),
        "evidence",{ref::balbi24,fire::belcher10,fire::harper16});
    const bool metal=lit && fire::smelts(o2p,pa) && std::string(p.surface)=="rocky";
    add(Rung::metal,metal,
        !lit ? std::string("No fire to smelt with.")
              : o2<metalOxygen ? "Oxygen "+detail::pct(o2)+": a charcoal fire does not reach copper's 1083 C below about 18 %."
              : "A charcoal fire reaches copper's 1083 C and iron's 1535 C; ores in the rock.",
        "evidence",{ref::balbi24});
    const bool industry=metal && buried>=fossilGyr;
    add(Rung::industry,industry,
        !metal ? std::string("No metal to build engines from.")
               : buried<fossilGyr ? "Land plants for only "+fmt("%.2g",buried)+" Gyr before the minds: little coal or oil buried."
               : "Land plants for "+fmt("%.2g",buried)+" Gyr before the minds: coal and oil to burn.",
        "game",{});
    const double co2=value(p,"carbonDioxidePpm"), ch4=value(p,"methanePpm");
    const bool haze=co2>0 && ch4/co2>=0.1, deck=value(p,"cloudDeckPa")>0;
    const bool stars=industry && pressure<=starsPressurePa && !haze && !deck;
    add(Rung::astronomy,stars,
        !industry ? std::string("No industry to build instruments.")
                  : deck ? std::string("A cloud deck over the whole planet hides the sky.")
                  : haze ? std::string("Methane haze hides the stars.")
                  : pressure>starsPressurePa ? "Air of "+fmt("%.0f",pressure/1e5)+" bar scatters the sky into a glow."
                  : "Clear skies show the stars"+std::string(value(p,"locked")>0 ? " (from the night side or the terminator)." : "."),
        "hypothesis",{haze ? ref::arney16 : nullptr});
    if (r.ladder.back().sources.front()==nullptr) r.ladder.back().sources.clear();
    const double dv=earthOrbitDvKmS*vesc/earthEscapeKmS;
    r.fuelVsEarth=detail::rocketFuel(dv)/detail::rocketFuel(earthOrbitDvKmS);
    const bool space=stars && vesc<=chemicalEscapeKmS;
    add(Rung::spaceflight,space,
        !stars ? std::string("No astronomy to aim for.")
               : vesc>chemicalEscapeKmS ? "Escape velocity "+fmt("%.0f",vesc)+" km/s: chemical rockets cannot reach orbit beyond about 27 km/s."
               : "Escape velocity "+fmt("%.1f",vesc)+" km/s: a rocket needs "+fmt("%.2g",r.fuelVsEarth)+" times Earth's fuel per kilogram in orbit.",
        "physics",{ref::hippke18});
    for (const auto& x : r.ladder) {
        if (!x.passed) { r.stoppedBy=x.because; break; }
        r.ceiling=x.rung;
    }

}

// The minds of a planet. `in` is the planet's request (its own age or atAgeGyr).
inline Report assess(const Input& in) {
    namespace bio=biosphere;
    Report r;
    const auto t=bio::track(in);
    const Planet now=derive(in);
    const double age=known(in.atAgeGyr) ? in.atAgeGyr : t.nowGyr;
    const bio::Settings s;
    const auto hard=bio::predict(t,bio::defaultPosterior(bio::Hypothesis::hard),s,age,false);
    const auto gated=bio::predict(t,bio::defaultPosterior(bio::Hypothesis::gated),s,age,false);
    r.hard=detail::odds(hard,detail::earthEver(bio::Hypothesis::hard));
    r.gated=detail::odds(gated,detail::earthEver(bio::Hypothesis::gated));

    // The planet as it would be when the minds come: the default reading's median
    // (else the gated one's, else the planet's own age).
    double when=age;
    if (known(r.hard.medianGyr)) when=r.hard.medianGyr;
    else if (known(r.gated.medianGyr)) when=r.gated.medianGyr;
    r.atGyr=when;
    Input later=in;
    later.atAgeGyr=when;
    const Planet p=std::abs(when-age)<1e-9 ? now : derive(later);
    const double pressure=value(p,"pressurePa"), ocean=value(p,"oceanPermille")/1000, g=value(p,"gravityG");

    // ---- habitat ---------------------------------------------------------------------------
    const bool possible=r.hard.ever>0 || r.gated.ever>0;
    if (!possible) {
        r.habitat="none";
        r.habitatWhy=t.endGyr<=t.onsetGyr || !(t.liquidGyr>0) ? "The planet is never habitable: no liquid water for life to start."
            : std::isfinite(t.endGyr) ? "The chain of life does not reach minds before the window closes ("+std::string(t.endWhy)+")."
                                      : std::string("The chain of life does not reach minds within 20 Gyr: the conditions for its last steps do not come.");
    } else if (!p.liquidWater && std::string(p.climate)=="frozen") {
        r.habitat="under-ice";
        r.habitatWhy="Frozen at the minds' age: only an ocean under the ice, with no air to burn in.";
    } else if (std::string(p.surface)=="water-world" || ocean>=0.995) {
        r.habitat="sea";
        r.habitatWhy=std::string("A global ocean")+(std::string(p.surface)=="water-world" ? " over high-pressure ice" : "")+": no dry land for minds to walk on.";
    } else if (!p.landPlants) {
        r.habitat="sea";
        r.habitatWhy="No ozone shield against the star's ultraviolet, so producers and the minds that eat them stay in the water.";
    } else {
        r.habitat="land";
        r.habitatWhy="Dry land ("+detail::pct(1-ocean)+" of the surface) "
            +(value(p,"oxygenPermille")>=2 ? "under an ozone shield" : "under a star too weak in ultraviolet to need an ozone shield")+", with land plants.";
    }

    const auto& animalAir=detail::step(known(r.hard.medianGyr) ? hard : gated,bio::animalAir);
    ladder(r,p,known(animalAir.median) ? when-animalAir.median : 0);

    const bool land=std::string(r.habitat)=="land";
    if (!possible) return r;
    // ---- body hints (game) ----------------------------------------------------------------
    r.body.sizeVsEarth=std::clamp(1/std::max(g,0.1),0.4,2.5);
    r.body.supportLegs=g>1.5 ? 4 : 2;
    const double peak=2.898e6/value(p,"starTemperatureK");
    r.body.visionLowNm=std::clamp(peak*0.8,300.0,1000.0);
    r.body.visionHighNm=std::clamp(peak*1.4,r.body.visionLowNm+100,1100.0);
    r.body.sense=!land ? "hearing and echolocation" : pressure>3e5 ? "hearing (dense air carries sound far)"
                : value(p,"photonsEarth")<0.1 ? "vision with large eyes (dim light)" : "vision";
    r.body.days=value(p,"locked")>0 ? "no days: lives along the terminator ring" : "days of "+fmt("%.3g",p.dayHours)+" h";
    return r;
}

inline Value json(const Report& r) {
    auto num=[](double x) { return std::isfinite(x) ? Value::number(number(x)) : Value{}; };
    auto odds=[&](const Odds& o) {
        auto y=Value::object();
        y.set("byAge",num(o.byAge)).set("ever",num(o.ever)).set("vsEarth",num(o.vsEarth))
         .set("medianGyr",num(o.medianGyr)).set("lowGyr",num(o.lowGyr)).set("highGyr",num(o.highGyr));
        return y;
    };
    auto out=Value::object();
    out.set("reading",Value::string("hard")).set("hard",odds(r.hard)).set("gated",odds(r.gated))
       .set("habitat",Value::string(r.habitat)).set("habitatWhy",Value::string(r.habitatWhy))
       .set("atGyr",num(r.atGyr)).set("ceiling",Value::string(name(r.ceiling)));
    if (!r.stoppedBy.empty()) out.set("stoppedBy",Value::string(r.stoppedBy));
    auto ladder=Value::array();
    for (const auto& g : r.ladder) {
        auto y=Value::object();
        y.set("rung",Value::string(name(g.rung))).set("passed",Value::boolean_(g.passed)).set("because",Value::string(g.because))
         .set("basis",Value::string(g.basis));
        auto src=Value::array();
        for (const char* x : g.sources) src.push(Value::string(x));
        y.set("sources",std::move(src));
        ladder.push(std::move(y));
    }
    out.set("ladder",std::move(ladder));
    auto body=Value::object();
    auto vision=Value::array();
    vision.push(num(r.body.visionLowNm)); vision.push(num(r.body.visionHighNm));
    body.set("sizeVsEarth",num(r.body.sizeVsEarth)).set("supportLegs",Value::number(int64_t(r.body.supportLegs)))
        .set("visionNm",std::move(vision)).set("sense",Value::string(r.body.sense)).set("days",Value::string(r.body.days))
        .set("basis",Value::string("game"));
    if (std::string(r.habitat)!="none") out.set("body",std::move(body));
    auto rocket=Value::object();
    rocket.set("escapeKmS",num(r.escapeKmS)).set("fuelVsEarth",num(r.fuelVsEarth));
    out.set("rocket",std::move(rocket));
    auto src=Value::array();
    for (const char* x : {ref::carter83,ref::snyder21,ref::mills25,ref::balbi24,ref::hippke18}) src.push(Value::string(x));
    out.set("sources",std::move(src));
    out.set("note",Value::string("Odds: the intelligence step of the biosphere chain; hard (default) is conditioned on our own existence, "
                                 "gated takes Earth's waits as typical. vsEarth = chance before the window closes against Earth's. "
                                 "The ladder is checked in the air of the age the minds would come (atGyr)."));
    return out;
}

}  // namespace aiverse::genesis::exoplanet::minds

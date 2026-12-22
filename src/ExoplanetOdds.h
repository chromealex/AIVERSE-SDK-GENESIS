#pragma once
// How likely life is on a planet, without claiming that it is there.
//
// The verdict's `stage` says how far the conditions would let life go. It is
// not a chance of life: "plants" on Proxima b means water and light, no more.
// This header keeps apart the three numbers a reader needs, for each of three
// levels (life at all, oxygenic photosynthesis, large animals):
//
//   conditions   the share of the catalogue-error samples (ExoplanetUncertainty.h)
//                in which the planet has what the level needs now. Its low end
//                counts the one process the model reports but leaves out by
//                default although it can take a whole ocean: the water lost
//                while a young red dwarf was brighter (youngWaterLoss)
//   given        the chance that the level is there now if the conditions are
//                right, from the waiting times of Earth's history
//                (ExoplanetBiosphere.h), as a range over both readings of that
//                history (gated, hard) and 5-95 % of their rate posteriors
//   givenLife    the same, if life has already begun there
//
// The origin of life is an assumption, not a result. One planet with life
// cannot bound its rate from below: the low end of `given` is set by the prior
// (no step takes longer than 1000 Gyr on average) and falls without limit with
// a wider one (Spiegel & Turner 2012). So `given` is always a range with the
// assumption beside it, and no single "chance of life" is given.
//
// A sample can meet the conditions now and still have boiled when it was young:
// its clocks start again at zero chance, as in ExoplanetBiosphere.h.
//
// Animals need more here than for the stage `animals`: beside the oxygen, the CO2
// and temperature limits measured on Earth's animals (ExoplanetOrganisms.h).
//
// Water under ice or rock is reported as conditions only: Earth's record holds
// no origin of life there to learn a rate from.
//
// Not in the numbers: the model's own error, and any observation of the planet.
//
// Deterministic on every platform: fixed seeds, sums in a fixed order.
#include "Exoplanet.h"
#include "ExoplanetBiosphere.h"
#include "ExoplanetOrganisms.h"
#include "ExoplanetUncertainty.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::odds {

namespace ref {
inline constexpr const char* spiegel12="Spiegel & Turner 2012, PNAS 109, 395 (doi:10.1073/pnas.1111694108): life's early start on Earth fits an arbitrarily low rate of origin";
inline constexpr const char* kipping20="Kipping 2020, PNAS 117, 11995 (arXiv:2005.09008): an objective Bayesian analysis of life's early start and our late arrival";
inline constexpr const char* snyder21="Snyder-Beattie, Sandberg, Drexler & Bonsall 2021, Astrobiology 21, 265: the timing of evolutionary transitions suggests intelligent life is rare";
inline constexpr const char* mills25="Mills, Macalady, Frank & Wright 2025, Science Advances (doi:10.1126/sciadv.ads5698): a reassessment of the hard-steps model";
inline constexpr const char* luger15="Luger & Barnes 2015, Astrobiology 15, 119: extreme water loss on planets of young M dwarfs";
}
inline constexpr const char* sources[]={ref::spiegel12,ref::kipping20,ref::snyder21,ref::mills25,ref::luger15};

inline constexpr const char* assumption=
    "How often life begins is not known: Earth is the only case. The ranges assume that no step takes longer than 1000 Gyr on average; "
    "that choice, not data, sets their low end, and Earth's record allows life to be rarer still.";

enum Kind { life, photosynthesis, animals, kindCount };
inline constexpr const char* names[kindCount]={"life","photosynthesis","animals"};
inline constexpr const char* needs[kindCount]={
    "liquid water at the surface, no hotter than 122 C",
    "liquid water and enough light",
    "at least 2.1 kPa of oxygen if photosynthesis started as early as on Earth, at most 5 kPa of CO2 and no more than 50 C"};
inline constexpr biosphere::Step steps[kindCount]={biosphere::life,biosphere::oxygenic,biosphere::animals};
inline constexpr biosphere::Hypothesis readings[2]={biosphere::Hypothesis::gated,biosphere::Hypothesis::hard};

inline constexpr double none=std::numeric_limits<double>::quiet_NaN();
struct Range { double mean=none, low=none, high=none; };   // 5-95 % of the rate posterior

struct Level {
    double conditions=0;            // share of samples
    double conditionsLow=0;         // the lower share with the young star's water loss counted
    std::array<Range,2> given;      // per reading; NaN: the conditions hold in no sample
    std::array<Range,2> givenLife;
    // Over both readings, their posterior means included.
    double low(bool begun=false) const { const auto& g=begun ? givenLife : given; return std::min({g[0].low,g[1].low,g[0].mean,g[1].mean}); }
    double high(bool begun=false) const { const auto& g=begun ? givenLife : given; return std::max({g[0].high,g[1].high,g[0].mean,g[1].mean}); }
    bool estimated() const { return known(given[0].mean); }
};

struct Report {
    int samples=0;
    double atGyr=0;
    std::array<Level,kindCount> levels;
    double hidden=0;                // share of samples with water under ice or rock, within known life's limits
};

// What a level needs, met now.
inline bool allows(const Planet& p,Kind k) {
    if (!p.liquidWater) return false;
    if (k==life) return value(p,"surfaceK")<=273.15+122;   // the hottest known growth (Takai et al. 2008)
    if (!(p.photosynthesisPermille>20)) return false;
    if (k==photosynthesis) return true;
    if (!(value(p,"oxygenPermille")/1000*value(p,"pressurePa")>2100)) return false;
    // The verdict's stage looks at oxygen only; animals also die of heat and CO2.
    const auto fits=organisms::assess(p);
    for (std::size_t i=0;i<fits.size();++i)
        if (std::string(organisms::groups()[i].id)=="animals") return fits[i].surface.anywhere;
    return false;
}
inline bool hiddenWater(const Planet& p) {
    for (const auto& h : p.habitats) if (std::string(h.where)=="subsurface" && h.knownLife) return true;
    return false;
}

namespace detail {
// Spread of a per-rate-set value, each set with its weight. 5-95 %, not paper B's 16-84 %: the
// chance of life is either near one or falls steeply at about a sixth of the rate sets, so its
// 16th percentile jumps between 5 and 55 % with the random draw; the 5th stays at 1-3 %.
inline Range range(const std::vector<std::pair<double,double>>& v) {
    double sum=0, total=0;
    for (const auto& [x,w] : v) { sum+=x*w; total+=w; }
    if (!(total>0)) return {};
    return {sum/total,biosphere::detail::weightedQuantile(v,0.05),biosphere::detail::weightedQuantile(v,0.95)};
}
} // namespace detail

inline constexpr int defaultSamples=64;
inline constexpr std::size_t tracksPerLevel=8;   // samples whose whole history is run, per level
inline constexpr int trackAges=10;

inline Report assess(const Input& in,int samples=defaultSamples) {
    const auto varied=uncertainty::plan(in);
    Report r;
    r.samples=varied.empty() ? 1 : samples;       // nothing to vary: one planet
    r.atGyr=known(in.atAgeGyr) ? in.atAgeGyr : known(in.ageGyr) ? in.ageGyr : 4.57;
    const auto inputs=uncertainty::sample(in,varied,r.samples,0x9E3779B97F4A7C15ull);
    const auto planets=uncertainty::deriveAll(inputs);
    // The same samples with the young star's water loss taken out, where there was any.
    auto dried=planets;
    if (!in.youngWaterLoss && !in.retained) {
        std::vector<Input> again;
        std::vector<std::size_t> which;
        for (std::size_t i=0;i<inputs.size();++i) if (value(planets[i],"youngWaterLossOceans")>0) {
            again.push_back(inputs[i]);
            again.back().youngWaterLoss=true;
            which.push_back(i);
        }
        auto p=uncertainty::deriveAll(again);
        for (std::size_t i=0;i<which.size();++i) dried[which[i]]=std::move(p[i]);
    }
    const double n=double(inputs.size());
    for (const auto& p : planets) r.hidden+=hiddenWater(p) ? 1/n : 0;
    // The strata are shuffled, so the first samples that qualify are a fair draw of them.
    std::array<std::vector<std::size_t>,kindCount> chosen;
    std::vector<std::size_t> used;
    for (int k=0;k<kindCount;++k) {
        int yes=0, still=0;
        for (std::size_t i=0;i<planets.size();++i) {
            still+=allows(dried[i],Kind(k)) ? 1 : 0;
            if (!allows(planets[i],Kind(k))) continue;
            ++yes;
            if (chosen[std::size_t(k)].size()<tracksPerLevel) {
                chosen[std::size_t(k)].push_back(i);
                if (std::find(used.begin(),used.end(),i)==used.end()) used.push_back(i);
            }
        }
        r.levels[std::size_t(k)].conditions=yes/n;
        r.levels[std::size_t(k)].conditionsLow=std::min(yes,still)/n;
    }
    if (used.empty()) return r;
    // The clocks of each of those planets up to the age asked for.
    std::vector<biosphere::Track> tracks(planets.size());
    std::vector<double> until(planets.size());
    for (std::size_t i : used) {
        const double at=known(in.atAgeGyr) ? in.atAgeGyr : known(inputs[i].ageGyr) ? inputs[i].ageGyr : 4.57;
        std::vector<double> ages;
        for (int a=1;a<=trackAges;++a) ages.push_back(at*a/trackAges);
        tracks[i]=biosphere::track(inputs[i],ages);
        until[i]=at;
    }
    const biosphere::Settings s;
    const auto paths=biosphere::draws(s,s.paths,s.seed^0xD4A3ull);
    for (std::size_t h=0;h<2;++h) {
        std::array<std::vector<std::pair<double,double>>,kindCount> all, begun;
        for (const auto& rates : biosphere::defaultPosterior(readings[h]).draws) {
            std::vector<std::array<double,biosphere::stepCount>> chance(planets.size());
            for (std::size_t i : used) for (const auto& d : paths) {
                const auto c=biosphere::chance(tracks[i],rates,d,until[i]);
                for (std::size_t j=0;j<c.size();++j) chance[i][j]+=c[j]/double(paths.size());
            }
            for (std::size_t k=0;k<kindCount;++k) {
                if (chosen[k].empty()) continue;
                double there=0, alive=0;
                for (std::size_t i : chosen[k]) { there+=chance[i][std::size_t(steps[k])]; alive+=chance[i][std::size_t(biosphere::life)]; }
                there/=double(chosen[k].size()); alive/=double(chosen[k].size());
                all[k].push_back({there,1});
                begun[k].push_back({alive>0 ? there/alive : 0,alive});
            }
        }
        for (std::size_t k=0;k<kindCount;++k) {
            r.levels[k].given[h]=detail::range(all[k]);
            if (k!=life) r.levels[k].givenLife[h]=detail::range(begun[k]);
        }
    }
    return r;
}

// ---- words ---------------------------------------------------------------------------
// Percent of a chance: never 0 or 100, which would claim certainty.
inline std::string percent(double x) {
    if (x<0.01) return "<1";
    if (x>0.99) return ">99";
    return exoplanet::detail::fmt("%.0f",100*x);
}
inline std::string span(double lo,double hi) {
    const auto a=percent(lo), b=percent(hi);
    return a==b ? a+" %" : a+" to "+b+" %";
}
// A share of samples can be all or none of them.
inline std::string share(double lo,double hi) {
    auto one=[](double x) { return x<=0 ? std::string("0") : x>=1 ? std::string("100") : percent(x); };
    const auto a=one(lo), b=one(hi);
    return a==b ? a+" %" : a+" to "+b+" %";
}
inline std::string text(const Report& r,Kind k,bool observed) {
    const auto& l=r.levels[std::size_t(k)];
    static constexpr const char* what[kindCount]={"life","oxygenic photosynthesis","large animals"};
    if (observed) return std::string("Observed: ")+what[k]+" is known here. The model alone would give an Earth twin "+span(l.low(),l.high())+".";
    std::string t="Conditions for "+std::string(what[k])+" ("+needs[k]+") hold in "+share(l.conditionsLow,l.conditions)+" of the samples";
    if (l.conditionsLow<l.conditions) t+=" (the low end if the water lost under the young star is counted)";
    if (!l.estimated()) return t+": no chance is given.";
    t+=std::string(". If they hold, the chance that ")+(k==animals ? "they are" : "it is")+" there now is "+span(l.low(),l.high())+", a range set by what is assumed about how often life begins";
    if (k!=life) t+="; if life has begun, "+span(l.low(true),l.high(true));
    return t+".";
}
} // namespace aiverse::genesis::exoplanet::odds

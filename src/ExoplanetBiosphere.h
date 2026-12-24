#pragma once
// When life would reach each stage on a planet, as probabilities instead of
// Earth's dates (paper B). Exoplanet.h places life at 0.7 Gyr and oxygenic
// photosynthesis at 1.5 Gyr on every world, as on Earth. Here each step of
// Earth's history is a waiting time whose rate is learnt from Earth's record,
// and each planet supplies its own clock: the years it had liquid water, light
// enough for oxygenic photosynthesis and an oxygen source strong enough against
// its volcanic sinks.
//
// The chain, each link waiting for the one before (and for its gate):
//   life          exponential wait on the liquid-water clock, from the onset of
//                 habitability (ocean condensed, pre-main-sequence runaway over)
//   oxygenic      exponential wait on the light clock (liquid water and photons
//                 enough: photosynthesisPermille > 20), from life
//   oxygen        a geochemical delay, not a chance event: the Great Oxidation
//                 comes when the oxygen made since oxygenic photosynthesis has
//                 outrun the sinks; it runs on the oxygen clock (productivity /
//                 sqrt(outgassing), the scaling of Exoplanet.h), lognormal
//   complex cells exponential wait on the liquid clock, from oxygen (eukaryotes
//                 respire it)
//   animal air    a second geochemical delay from oxygen (Earth's
//                 Neoproterozoic rise to ~10 % of today's oxygen)
//   animals       exponential wait on the animal clock (liquid water, CO2 and heat within the
//                 limits of Earth's animals: Exoplanet.h's `allows.animalAir`), from the
//                 later of complex cells and animal air
//   intelligence  exponential wait on the animal clock, from animals
// The window closes when the planet runs away, loses its air or its last water
// (nothing liquid at the surface and none left under ice: then nothing lives on
// either) or its star leaves the main sequence. A frozen spell over an ocean only
// stops the clocks: life came through Earth's snowballs (Hoffman et al. 1998).
//
// The rates are unknown, so two readings of Earth's single history are kept
// side by side (the subject of the paper):
//   gated  (Mills et al. 2025): the steps are fast once their environment
//          allows them; Earth's waits are typical, rates learnt from them
//          with a log-uniform prior and no observer selection.
//   hard   (Carter 1983; Snyder-Beattie et al. 2021): we exist, so Earth's
//          chain finished inside Earth's window whatever the rates were; the
//          likelihood is conditioned on that, and slow rates stay possible.
// Both priors are log-uniform in rate between 1/slowestGyr and 1/fastestGyr.
// The posterior is drawn by importance sampling from the prior (Latin
// hypercube, fixed seed); Earth's own window and clocks come from the same
// model (derive() of the catalogue Earth at every age).
//
// Probabilities by an age are computed by sequential importance sampling: each
// wait is drawn conditioned on ending before that age and the path is weighted
// by that chance, so a probability of 1e-12 comes out as 1e-12, not as 0.
//
// Deterministic on every platform: DetMath exp/log, integer seeds, fixed
// sample counts, sums in a fixed order.
#include "DetMath.h"
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <exception>
#include <thread>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::biosphere {

enum Step { life, oxygenic, oxygen, complexCells, animalAir, animals, intelligence, stepCount };
inline constexpr const char* stepKeys[stepCount]={"life","oxygenic","oxygen","complexCells","animalAir","animals","intelligence"};
// The five chance steps, in order, and the step each one is.
inline constexpr int chanceCount=5;
inline constexpr Step chanceSteps[chanceCount]={life,oxygenic,complexCells,animals,intelligence};

enum class Hypothesis { gated, hard };
inline const char* name(Hypothesis h) { return h==Hypothesis::gated ? "gated" : "hard"; }

// Earth's record, Gyr after the Solar System formed (4.567 Ga). Each event lies
// uniformly in its interval; the gates of Earth's steps are taken from the record
// too, so calibration does not lean on the model's own oxygen curve.
struct Interval { double lo, hi; const char* source; };
struct Record {
    Interval habitable{0.17,0.17,"Wilde et al. 2001: liquid water by 4.4 Ga"};
    Interval life{0.17,0.87,"Rosing 1999; Ohtomo et al. 2014; Dodd et al. 2017: life by 3.7 Ga"};
    // Taken between 3.5 and 2.95 Ga: oxygen whiffs by 3.0-2.95 Ga (Planavsky et
    // al. 2014; Crowe et al. 2013); older claims are contested. With life as
    // the lower bound instead, the gated posterior makes it near-instant.
    Interval oxygenic{1.067,1.617,"Crowe et al. 2013; Planavsky et al. 2014: oxygenic photosynthesis by 3.0-2.95 Ga"};
    Interval oxygen{2.137,2.347,"Poulton et al. 2021: Great Oxidation 2.43-2.22 Ga"};
    Interval complexCells{2.667,2.967,"Javaux & Lepot 2018: eukaryotes by 1.9-1.6 Ga"};
    Interval animalAir{3.567,3.867,"Lyons et al. 2014: Neoproterozoic oxygenation ~1.0-0.7 Ga"};
    Interval animals{3.767,3.997,"Lyons et al. 2014: animals 0.8-0.57 Ga"};
    Interval intelligence{4.5668,4.5668,"Homo sapiens ~0.2 Ma"};
};

struct Settings {
    double fastestGyr=1e-3, slowestGyr=1e3;   // prior on each expected wait (1/rate)
    // Geochemical delays on the oxygen clock, lognormal (median, sigma of ln).
    // Median 0: measured on Earth's own clock between its recorded events (the
    // Great Oxidation 2.33 Ga after the first oxygen 3.2 Ga, Planavsky et al.
    // 2014, Poulton et al. 2021; animal air 0.85 Ga after the Great Oxidation,
    // Lyons et al. 2014). The sigmas span those records' spread.
    double oxygenDelayGyr=0, oxygenSigma=0.5, animalAirDelayGyr=0, animalAirSigma=0.25;
    int priorDraws=65536;      // importance draws of the rates (Latin hypercube over the prior)
    int draws=512;             // posterior rate sets used for a planet
    int paths=16;              // histories per rate set (delays and waits)
    // Earth's histories drawn from the record intervals for the likelihood. 256
    // left the hard-steps posterior seed-dependent (life's wait 0.13-2.3 Gyr).
    int earthHistories=1024;
    std::uint64_t seed=0x6B1E5EEDull;
};

// A planet's clocks through its life, on an age grid.
struct Track {
    std::vector<double> age;        // Gyr
    // Cumulative clocks (Gyr of the kind that counts) at each age.
    std::vector<double> liquid, light, oxygen, animal;
    double onsetGyr=0;               // habitability begins (ocean, pre-main-sequence runaway over)
    double endGyr=std::numeric_limits<double>::infinity();   // window closes (runaway, airless, giant star)
    const char* endWhy="";           // climate that closed it
    double nowGyr=4.57;              // the planet's age (star's measured age)
    double preMainSequenceGyr=0;     // how long the star took to settle
    double liquidGyr=0, lightGyr=0, animalGyr=0;  // totals inside the window
};

// Pre-main-sequence: a contracting star is brighter than on the main sequence,
// L ~ L_ms (t / t_pms)^-0.5 until t_pms ~ 0.045 Gyr M^-1.4 (a rough fit to the
// tracks of Baraffe et al. 2015: 45 Myr for the Sun, ~1 Gyr at 0.1 M_sun). A
// planet in a red dwarf's habitable zone starts in a runaway greenhouse and
// becomes habitable only when the star has faded below its runaway flux
// (Luger & Barnes 2015). Water lost meanwhile is not counted here.
inline double preMainSequenceGyr(double massSun) { return 0.045*dmath::pow(std::max(massSun,0.07),-1.4); }

namespace detail {
using exoplanet::detail::clampd;
inline std::uint64_t splitmix(std::uint64_t& s) {
    std::uint64_t z=(s+=0x9E3779B97F4A7C15ull);
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;
    z=(z^(z>>27))*0x94D049BB133111EBull;
    return z^(z>>31);
}
// Uniform in (0, 1), never 0 or 1.
inline double uniform(std::uint64_t& s) { return (double(splitmix(s)>>11)+0.5)*(1.0/9007199254740992.0); }
// 1 - e^-x for x >= 0, accurate for small x.
inline double oneMinusExp(double x) {
    if (x<1e-5) return x*(1-x*(0.5-x/6));
    return 1-dmath::exp(-x);
}
// -ln(1 - y) for 0 <= y < 1, accurate for small y.
inline double minusLogOneMinus(double y) {
    if (y<1e-5) return y*(1+y*(0.5+y/3));
    return -dmath::log(1-y);
}
// Acklam's inverse normal (as ExoplanetUncertainty.h), DetMath's log.
inline double normalQuantile(double p) {
    static constexpr double a[]={-3.969683028665376e+01,2.209460984245205e+02,-2.759285104469687e+02,
                                 1.383577518672690e+02,-3.066479806614716e+01,2.506628277459239e+00};
    static constexpr double b[]={-5.447609879822406e+01,1.615858368580409e+02,-1.556989798598866e+02,
                                 6.680131188771972e+01,-1.328068155288572e+01};
    static constexpr double c[]={-7.784894002430293e-03,-3.223964580411365e-01,-2.400758277161838e+00,
                                 -2.549732539343734e+00,4.374664141464968e+00,2.938163982698783e+00};
    static constexpr double d[]={7.784695709041462e-03,3.224671290700398e-01,2.445134137142996e+00,3.754408661907416e+00};
    constexpr double low=0.02425;
    if (p<low) {
        const double q=std::sqrt(-2*dmath::log(p));
        return (((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q+c[5])/((((d[0]*q+d[1])*q+d[2])*q+d[3])*q+1);
    }
    if (p>1-low) {
        const double q=std::sqrt(-2*dmath::log(1-p));
        return -(((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q+c[5])/((((d[0]*q+d[1])*q+d[2])*q+d[3])*q+1);
    }
    const double q=p-0.5, r=q*q;
    return (((((a[0]*r+a[1])*r+a[2])*r+a[3])*r+a[4])*r+a[5])*q/(((((b[0]*r+b[1])*r+b[2])*r+b[3])*r+b[4])*r+1);
}
inline double quantile(const std::vector<double>& sorted,double q) {
    if (sorted.empty()) return std::numeric_limits<double>::quiet_NaN();
    const double h=q*double(sorted.size()-1);
    const auto i=std::size_t(h);
    if (i+1>=sorted.size()) return sorted.back();
    return sorted[i]+(h-double(i))*(sorted[i+1]-sorted[i]);
}
// Weighted quantile (weights sum > 0), values sorted with their weights.
inline double weightedQuantile(std::vector<std::pair<double,double>> v,double q) {
    if (v.empty()) return std::numeric_limits<double>::quiet_NaN();
    std::sort(v.begin(),v.end());
    double total=0;
    for (const auto& x : v) total+=x.second;
    if (!(total>0)) return std::numeric_limits<double>::quiet_NaN();
    double run=0;
    for (const auto& x : v) { run+=x.second; if (run>=q*total) return x.first; }
    return v.back().first;
}
} // namespace detail

// The planet's clocks from the model at every age. The grid: 0.05 Gyr steps to
// 2 Gyr, 0.25 Gyr to 20 Gyr (or until the star leaves the main sequence).
inline std::vector<double> grid() {
    std::vector<double> a;
    for (int i=1;i<=40;++i) a.push_back(0.05*i);
    for (int i=1;i<=72;++i) a.push_back(2+0.25*i);
    return a;
}

// `ages`: rising; a coarse ladder is enough for the clocks up to one age (ExoplanetOdds.h).
inline Track track(const Input& planet,const std::vector<double>& ages=grid()) {
    Track t;
    // The present: the star's measured age (Exoplanet.h assumes the Sun's when unknown).
    t.nowGyr=known(planet.ageGyr) ? planet.ageGyr : 4.57;
    double massSun=std::numeric_limits<double>::quiet_NaN(), runaway=0, flux0=0;
    // The oxygen clock's pace is productivity / sqrt(outgassing): 1 for Earth today.
    struct Sample { double age; bool liquid, light, animal, closed; double pace; const char* climate; };
    // Every age is independent: run them on all cores, gather in order.
    std::vector<Planet> planets(ages.size());
    {
        std::atomic<std::size_t> next{0};
        std::exception_ptr error;
        std::atomic<bool> failed{false};
        auto work=[&] {
            try {
                for (std::size_t i; (i=next.fetch_add(1))<ages.size() && !failed;) {
                    Input in=planet;
                    in.atAgeGyr=ages[i];
                    in.errors.clear();
                    planets[i]=derive(in);
                }
            } catch (...) { if (!failed.exchange(true)) error=std::current_exception(); }
        };
        const std::size_t threads=std::min<std::size_t>(ages.size(),std::max(1u,std::thread::hardware_concurrency()));
        std::vector<std::thread> pool;
        for (std::size_t k=1;k<threads;++k) pool.emplace_back(work);
        work();
        for (auto& k : pool) k.join();
        if (error) std::rethrow_exception(error);
    }
    std::vector<Sample> s;
    for (std::size_t i=0;i<ages.size();++i) {
        const double age=ages[i];
        const Planet& p=planets[i];
        if (s.empty()) {
            massSun=value(p,"starMassSun");
            runaway=value(p,"runawayFluxEarth");
            flux0=value(p,"fluxEarth");
        }
        const std::string c=p.climate;
        // Dry: neither a sea nor water under ice or rock (0.01 Earth oceans, as in
        // Exoplanet.h's verdict). A frozen planet with an ocean under its ice stays open.
        const bool dry=!p.liquidWater && value(p,"waterOceans")<=0.01;
        const bool closed=dry || c=="runaway" || c=="giant-star" || c=="airless" || c=="envelope";
        const double prod=p.photosynthesisPermille/1000;
        const double mass=value(p,"massEarth");
        // Outgassing as in Exoplanet.h: mass x (age / 4.57 Gyr)^-0.5.
        const double posed=std::any_of(p.quantities.begin(),p.quantities.end(),[](const auto& q) { return std::string(q.key)=="volcanismEarth"; }) ? value(p,"volcanismEarth") : 1;
        const double outgassing=mass*dmath::pow(std::max(age,0.05)/4.57,-0.5)*posed;
        const double pace=p.liquidWater ? prod/std::sqrt(std::max(outgassing,0.05)) : 0;
        s.push_back({age,p.allows.life,p.allows.photosynthesis,p.allows.animalAir,closed,pace,p.climate});
        if (c=="giant-star") break;
    }
    // Onset: the ocean has condensed (Earth: 0.17 Gyr, Wilde et al. 2001) and the
    // pre-main-sequence star has faded below the runaway flux.
    t.preMainSequenceGyr=preMainSequenceGyr(std::isfinite(massSun) ? massSun : 1);
    double onset=0.17;
    // Contracting, the star gives flux0 (t / t_pms)^-0.5: above the runaway flux
    // until t = t_pms (flux0 / runaway)^2. A planet over it even on the main
    // sequence is closed by the scan below.
    if (runaway>0 && flux0>0 && flux0<runaway) onset=std::max(onset,t.preMainSequenceGyr*(flux0/runaway)*(flux0/runaway));
    t.onsetGyr=onset;
    // The window closes at the first closed climate after the onset.
    for (const auto& x : s) if (x.age>=onset && x.closed) { t.endGyr=x.age; t.endWhy=x.climate; break; }
    t.age.push_back(0);
    t.liquid.push_back(0); t.light.push_back(0); t.oxygen.push_back(0); t.animal.push_back(0);
    double prev=0;
    for (std::size_t i=0;i<s.size();++i) {
        const double a=s[i].age, from=std::max(prev,onset), to=std::min(a,t.endGyr);
        const double dt=std::max(to-from,0.0);
        // The state at the grid age holds over the step that ends there.
        t.age.push_back(a);
        t.liquid.push_back(t.liquid.back()+(s[i].liquid ? dt : 0));
        t.light.push_back(t.light.back()+(s[i].light ? dt : 0));
        t.oxygen.push_back(t.oxygen.back()+s[i].pace*dt);
        t.animal.push_back(t.animal.back()+(s[i].animal ? dt : 0));
        prev=a;
    }
    t.liquidGyr=t.liquid.back();
    t.lightGyr=t.light.back();
    t.animalGyr=t.animal.back();
    return t;
}

// Clock value at an age (linear between grid ages; flat past the grid).
inline double clockAt(const std::vector<double>& age,const std::vector<double>& c,double t) {
    if (t<=age.front()) return c.front();
    if (t>=age.back()) return c.back();
    const auto it=std::upper_bound(age.begin(),age.end(),t);
    const std::size_t i=std::size_t(it-age.begin());
    const double f=(t-age[i-1])/(age[i]-age[i-1]);
    return c[i-1]+f*(c[i]-c[i-1]);
}
// The first age the clock reaches a value (infinity: never on the grid).
inline double ageAt(const std::vector<double>& age,const std::vector<double>& c,double v) {
    if (v<=c.front()) return age.front();
    if (v>c.back()) return std::numeric_limits<double>::infinity();
    const auto it=std::lower_bound(c.begin(),c.end(),v);
    const std::size_t i=std::size_t(it-c.begin());
    if (i==0) return age.front();
    const double d=c[i]-c[i-1];
    return d>0 ? age[i-1]+(v-c[i-1])/d*(age[i]-age[i-1]) : age[i];
}

// One set of rates (per Gyr of each step's clock) with its weight.
struct Rates { std::array<double,chanceCount> rate{}; double weight=1; };

struct Posterior {
    Hypothesis hypothesis=Hypothesis::gated;
    std::vector<Rates> draws;            // equal-weight after resampling
    double effectiveSamples=0;           // of the importance sample (hard)
    double earthWindowGyr=0;             // Earth's window end, from the model
};

namespace detail {
// Earth's histories consistent with the record (stratified, fixed seed): the
// waits of the five chance steps measured on Earth's clocks from their gates.
struct EarthHistory { std::array<double,chanceCount> wait{}; };
inline std::vector<EarthHistory> earthHistories(const Record& r,int n,std::uint64_t seed) {
    std::vector<EarthHistory> out;
    std::uint64_t s=seed;
    auto in=[&](const Interval& i) { return i.lo+(i.hi-i.lo)*uniform(s); };
    for (int k=0;(int)out.size()<n && k<n*64;++k) {
        const double h=in(r.habitable), l=in(r.life);
        const double ox=in(r.oxygenic);
        const double goe=in(r.oxygen), euk=in(r.complexCells), air=in(r.animalAir), an=in(r.animals), me=in(r.intelligence);
        if (l<h || ox<l || goe<ox || euk<goe || an<std::max(euk,air) || me<an) continue;
        EarthHistory e;
        e.wait={l-h,ox-l,euk-goe,an-std::max(euk,air),me-an};
        out.push_back(e);
    }
    return out;
}
// Log-likelihood of one step's rate given Earth's waits: the mean density over histories.
inline double stepLikelihood(const std::vector<EarthHistory>& h,int step,double rate) {
    double sum=0;
    for (const auto& e : h) sum+=rate*dmath::exp(-rate*e.wait[std::size_t(step)]);
    return sum/double(h.size());
}
} // namespace detail

// The chance that a chain with these rates finishes on a track by an age, for
// every chance step k (out[k] = P(steps up to k done by `by`)), by sequential
// importance sampling. delays: lognormal draws of the two geochemical delays.
struct Draw { double oxygenDelay, airDelay; std::array<double,chanceCount> u{}; };

inline std::array<double,stepCount> chance(const Track& t,const Rates& r,const Draw& d,double by,std::array<double,stepCount>* when=nullptr) {
    using detail::oneMinusExp;
    using detail::minusLogOneMinus;
    std::array<double,stepCount> p{};
    const double inf=std::numeric_limits<double>::infinity();
    if (when) when->fill(inf);
    by=std::min(by,t.endGyr);
    if (by<=t.onsetGyr) return p;
    double w=1, gate=t.onsetGyr;
    auto wait=[&](const std::vector<double>& clock,double rate,double u,double& at) {
        const double c0=clockAt(t.age,clock,gate), room=clockAt(t.age,clock,by)-c0;
        if (!(room>0)) { w=0; return; }
        const double pass=oneMinusExp(rate*room);
        w*=pass;
        if (!(w>0)) { w=0; return; }
        const double dc=minusLogOneMinus(u*pass)/rate;
        at=std::min(ageAt(t.age,clock,c0+std::min(dc,room)),by);
    };
    double at=0;
    // life
    wait(t.liquid,r.rate[0],d.u[0],at);
    if (!(w>0)) return p;
    p[life]=w; if (when) (*when)[life]=at; gate=at;
    // oxygenic
    wait(t.light,r.rate[1],d.u[1],at);
    if (!(w>0)) return p;
    p[oxygenic]=w; if (when) (*when)[oxygenic]=at; gate=at;
    // oxygen: a delay on the oxygen clock
    const double goe=ageAt(t.age,t.oxygen,clockAt(t.age,t.oxygen,gate)+d.oxygenDelay);
    if (!(goe<=by)) return p;
    p[oxygen]=w; if (when) (*when)[oxygen]=goe;
    const double air=ageAt(t.age,t.oxygen,clockAt(t.age,t.oxygen,goe)+d.airDelay);
    // complex cells
    gate=goe;
    wait(t.liquid,r.rate[2],d.u[2],at);
    if (!(w>0)) return p;
    p[complexCells]=w; if (when) (*when)[complexCells]=at;
    if (!(air<=by)) return p;
    p[animalAir]=w; if (when) (*when)[animalAir]=air;
    gate=std::max(at,air);
    wait(t.animal,r.rate[3],d.u[3],at);
    if (!(w>0)) return p;
    p[animals]=w; if (when) (*when)[animals]=at; gate=at;
    wait(t.animal,r.rate[4],d.u[4],at);
    if (!(w>0)) return p;
    p[intelligence]=w; if (when) (*when)[intelligence]=at;
    return p;
}

// One unconditioned history: every wait drawn in full (infinity: never in the window).
inline std::array<double,stepCount> history(const Track& t,const Rates& r,const Draw& d) {
    const double inf=std::numeric_limits<double>::infinity();
    std::array<double,stepCount> at; at.fill(inf);
    auto wait=[&](const std::vector<double>& clock,double rate,double u,double gate) {
        const double c=clockAt(t.age,clock,gate)-dmath::log(u)/rate;
        const double a=ageAt(t.age,clock,c);
        return a<t.endGyr ? a : inf;
    };
    at[life]=wait(t.liquid,r.rate[0],d.u[0],t.onsetGyr);
    if (!std::isfinite(at[life])) return at;
    at[oxygenic]=wait(t.light,r.rate[1],d.u[1],at[life]);
    if (!std::isfinite(at[oxygenic])) return at;
    const double goe=ageAt(t.age,t.oxygen,clockAt(t.age,t.oxygen,at[oxygenic])+d.oxygenDelay);
    if (!(goe<t.endGyr)) return at;
    at[oxygen]=goe;
    const double air=ageAt(t.age,t.oxygen,clockAt(t.age,t.oxygen,goe)+d.airDelay);
    at[complexCells]=wait(t.liquid,r.rate[2],d.u[2],goe);
    if (air<t.endGyr) at[animalAir]=air;
    if (!std::isfinite(at[complexCells]) || !std::isfinite(at[animalAir])) return at;
    at[animals]=wait(t.animal,r.rate[3],d.u[3],std::max(at[complexCells],air));
    if (!std::isfinite(at[animals])) return at;
    at[intelligence]=wait(t.animal,r.rate[4],d.u[4],at[animals]);
    return at;
}

inline const Track& earthTrack();
// The delays' medians on the oxygen clock: given, or Earth's own between its records.
inline std::pair<double,double> delayMedians(const Settings& s) {
    double ox=s.oxygenDelayGyr, air=s.animalAirDelayGyr;
    if (!(ox>0) || !(air>0)) {
        const Track& e=earthTrack();
        auto c=[&](double t) { return clockAt(e.age,e.oxygen,t); };
        const double firstOxygen=4.567-3.2, goe=4.567-2.33, noe=4.567-0.85;
        if (!(ox>0)) ox=c(goe)-c(firstOxygen);
        if (!(air>0)) air=c(noe)-c(goe);
    }
    return {ox,air};
}
inline std::vector<Draw> draws(const Settings& s,int n,std::uint64_t seed) {
    const auto [ox,air]=delayMedians(s);
    std::vector<Draw> out(static_cast<std::size_t>(std::max(n,1)));
    std::uint64_t z=seed;
    for (auto& d : out) {
        d.oxygenDelay=ox*dmath::exp(s.oxygenSigma*detail::normalQuantile(detail::uniform(z)));
        d.airDelay=air*dmath::exp(s.animalAirSigma*detail::normalQuantile(detail::uniform(z)));
        for (auto& u : d.u) u=detail::uniform(z);
    }
    return out;
}

// Earth's own track (the catalogue Earth through its life), computed once.
inline const Track& earthTrack() {
    static const Track t=[] {
        const auto* e=find("earth");
        return track(e->make());
    }();
    return t;
}

// The rates learnt from Earth's record under a hypothesis. Steps out of `use`
// (a bit per chance step) keep their prior: the leave-one-out check.
inline Posterior posterior(Hypothesis h,const Settings& s=Settings{},const Record& rec=Record{},unsigned use=0x1F,const Track* earth=nullptr) {
    Posterior post;
    post.hypothesis=h;
    const Track& et=earth ? *earth : earthTrack();
    post.earthWindowGyr=et.endGyr;
    const auto hist=detail::earthHistories(rec,s.earthHistories,s.seed^0xEA27Bull);
    const double lo=dmath::log(1/s.slowestGyr), hi=dmath::log(1/s.fastestGyr);
    // Latin hypercube over the five log-rates.
    const int n=s.priorDraws;
    std::vector<std::vector<int>> strata(chanceCount,std::vector<int>(static_cast<std::size_t>(n)));
    std::uint64_t z=s.seed^(h==Hypothesis::gated ? 0x6A7EDull : 0x4A2Dull);
    for (auto& v : strata) {
        for (int i=0;i<n;++i) v[std::size_t(i)]=i;
        for (int i=n-1;i>0;--i) std::swap(v[std::size_t(i)],v[std::size_t(detail::splitmix(z)%std::uint64_t(i+1))]);
    }
    std::vector<Rates> all(static_cast<std::size_t>(n));
    std::vector<double> logw(static_cast<std::size_t>(n));
    for (int i=0;i<n;++i) {
        auto& r=all[std::size_t(i)];
        double lw=0;
        for (int k=0;k<chanceCount;++k) {
            const double x=(strata[std::size_t(k)][std::size_t(i)]+detail::uniform(z))/double(n);
            r.rate[std::size_t(k)]=dmath::exp(lo+(hi-lo)*x);
            if (use>>k & 1u) lw+=dmath::log(std::max(detail::stepLikelihood(hist,k,r.rate[std::size_t(k)]),1e-300));
        }
        if (h==Hypothesis::hard) {
            // Observer selection: divide by the chance Earth's chain finishes in Earth's window.
            // Each rate set gets its own delays and paths: shared ones made one
            // seed's few delays shift the whole posterior.
            const auto own=draws(s,s.paths*2,s.seed^0x5E1Eull^(0x9E3779B97F4A7C15ull*std::uint64_t(i+1)));
            double done=0;
            for (const auto& d : own) done+=chance(et,r,d,et.endGyr)[intelligence];
            done/=double(own.size());
            lw-=dmath::log(std::max(done,1e-300));
        }
        logw[std::size_t(i)]=lw;
    }
    double top=-1e300;
    for (double x : logw) top=std::max(top,x);
    double sum=0, sum2=0;
    for (int i=0;i<n;++i) {
        const double w=dmath::exp(logw[std::size_t(i)]-top);
        all[std::size_t(i)].weight=w;
        sum+=w; sum2+=w*w;
    }
    post.effectiveSamples=sum*sum/std::max(sum2,1e-300);
    // Systematic resampling to equal weights.
    const int m=s.draws;
    double u=detail::uniform(z)/m, run=0;
    for (int i=0;i<n && (int)post.draws.size()<m;++i) {
        run+=all[std::size_t(i)].weight/sum;
        while ((int)post.draws.size()<m && u<run) {
            auto r=all[std::size_t(i)];
            r.weight=1;
            post.draws.push_back(r);
            u+=1.0/m;
        }
    }
    while ((int)post.draws.size()<m) post.draws.push_back(post.draws.empty() ? all.back() : post.draws.back());
    return post;
}

// The answer for one planet under one hypothesis.
struct StepResult {
    Step step;
    double byNow=0;          // P(reached by the planet's age, window still open)
    double ever=0;           // P(reached before the window closes or 20 Gyr)
    // Age when it happens, given it happens before the window closes (weighted quantiles).
    double median=std::numeric_limits<double>::quiet_NaN(), low=median, high=median;
    // Spread over the rate posterior of P(by now): 16 and 84 % of the posterior.
    double byNowLow=0, byNowHigh=0;
};
struct Result {
    Hypothesis hypothesis;
    double atGyr=0;
    std::vector<StepResult> steps;
    std::vector<double> curveAge;                        // ages of the curves
    std::vector<std::array<double,stepCount>> curve;     // P(reached by age)
};

inline Result predict(const Track& t,const Posterior& post,const Settings& s,double atGyr,bool curves) {
    Result res;
    res.hypothesis=post.hypothesis;
    res.atGyr=atGyr;
    const auto ds=draws(s,s.paths,s.seed^0xD4A3ull);
    const double horizon=std::min(t.endGyr,20.0);
    std::array<double,stepCount> now{}, ever{};
    std::array<std::vector<double>,stepCount> perDraw;
    std::array<std::vector<std::pair<double,double>>,stepCount> times;
    for (const auto& r : post.draws) {
        std::array<double,stepCount> mine{};
        for (const auto& d : ds) {
            const auto a=chance(t,r,d,atGyr);
            std::array<double,stepCount> when{};
            const auto e=chance(t,r,d,horizon,&when);
            for (int k=0;k<stepCount;++k) {
                mine[std::size_t(k)]+=a[std::size_t(k)];
                ever[std::size_t(k)]+=e[std::size_t(k)];
                if (e[std::size_t(k)]>0) times[std::size_t(k)].push_back({when[std::size_t(k)],e[std::size_t(k)]});
            }
        }
        for (int k=0;k<stepCount;++k) {
            now[std::size_t(k)]+=mine[std::size_t(k)];
            perDraw[std::size_t(k)].push_back(mine[std::size_t(k)]/double(ds.size()));
        }
    }
    const double n=double(post.draws.size()*ds.size());
    for (int k=0;k<stepCount;++k) {
        StepResult x;
        x.step=Step(k);
        x.byNow=atGyr<t.endGyr ? now[std::size_t(k)]/n : 0;
        x.ever=ever[std::size_t(k)]/n;
        auto& v=perDraw[std::size_t(k)];
        std::sort(v.begin(),v.end());
        x.byNowLow=atGyr<t.endGyr ? detail::quantile(v,0.15865525) : 0;
        x.byNowHigh=atGyr<t.endGyr ? detail::quantile(v,0.84134475) : 0;
        if (!times[std::size_t(k)].empty()) {
            x.median=detail::weightedQuantile(times[std::size_t(k)],0.5);
            x.low=detail::weightedQuantile(times[std::size_t(k)],0.15865525);
            x.high=detail::weightedQuantile(times[std::size_t(k)],0.84134475);
        }
        res.steps.push_back(x);
    }
    if (curves) {
        // Curves on a coarse ladder: fewer rate sets keep them cheap.
        for (double a=0.25;a<=20.001;a+=a<4 ? 0.25 : 0.5) res.curveAge.push_back(a);
        const std::size_t stride=std::max<std::size_t>(1,post.draws.size()/128);
        for (double a : res.curveAge) {
            std::array<double,stepCount> c{};
            double m=0;
            for (std::size_t i=0;i<post.draws.size();i+=stride) for (const auto& d : ds) {
                const auto p=chance(t,post.draws[i],d,a);
                for (int k=0;k<stepCount;++k) c[std::size_t(k)]+=p[std::size_t(k)];
                m+=1;
            }
            for (auto& x : c) x=a<t.endGyr ? x/m : 0;
            res.curve.push_back(c);
        }
    }
    return res;
}

// The two posteriors with the default settings, learnt once per process.
inline const Posterior& defaultPosterior(Hypothesis h) {
    static const Posterior gated=posterior(Hypothesis::gated);
    static const Posterior hard=posterior(Hypothesis::hard);
    return h==Hypothesis::gated ? gated : hard;
}

// One history for a game: a rate set and a path drawn by an integer seed
// (the same seed gives the same history on every platform).
inline std::array<double,stepCount> sample(const Track& t,const Posterior& post,const Settings& s,std::uint64_t seed) {
    std::uint64_t z=seed^0x5A3B1Eull;
    const auto& r=post.draws[std::size_t(detail::splitmix(z)%post.draws.size())];
    const auto d=draws(s,1,detail::splitmix(z));
    return history(t,r,d.front());
}

// The expected wait (1/rate, Gyr) of each chance step: median and 16-84 % of a posterior.
struct WaitStats { double median, low, high; };
inline std::array<WaitStats,chanceCount> waits(const Posterior& p) {
    std::array<WaitStats,chanceCount> out{};
    for (int k=0;k<chanceCount;++k) {
        std::vector<double> v;
        for (const auto& r : p.draws) v.push_back(1/r.rate[std::size_t(k)]);
        std::sort(v.begin(),v.end());
        out[std::size_t(k)]={detail::quantile(v,0.5),detail::quantile(v,0.15865525),detail::quantile(v,0.84134475)};
    }
    return out;
}

// Leave-one-out on Earth: learn the rates without step k's record, predict
// step k's wait from its gate as an exchangeable step (rates pooled from the
// other steps' posteriors), and give where Earth's recorded wait falls in that
// prediction (PIT: 0.5 = right at the median; < 0.05 or > 0.95 = a miss).
struct Holdout { int step; double pitLow, pitHigh; double predictedMedian, predictedLow, predictedHigh; double recordLow, recordHigh; };
inline std::vector<Holdout> leaveOneOut(Hypothesis h,const Settings& s=Settings{},const Record& rec=Record{}) {
    std::vector<Holdout> out;
    const auto hist=detail::earthHistories(rec,s.earthHistories,s.seed^0xEA27Bull);
    for (int k=0;k<chanceCount;++k) {
        const auto post=posterior(h,s,rec,0x1Fu & ~(1u<<k));
        // Pool: every other step's rate, in turn, stands in for the held-out one.
        std::vector<double> rates;
        for (const auto& r : post.draws) for (int j=0;j<chanceCount;++j) if (j!=k) rates.push_back(r.rate[std::size_t(j)]);
        // Predictive wait distribution: mixture of exponentials.
        auto cdf=[&](double w) {
            double c=0;
            for (double r : rates) c+=detail::oneMinusExp(r*w);
            return c/double(rates.size());
        };
        double wlo=1e300, whi=0;
        for (const auto& e : hist) { wlo=std::min(wlo,e.wait[std::size_t(k)]); whi=std::max(whi,e.wait[std::size_t(k)]); }
        // Quantiles of the predictive by bisection in log wait.
        auto q=[&](double p) {
            double a=dmath::log(1e-6), b=dmath::log(1e4);
            for (int i=0;i<80;++i) { const double m=(a+b)/2; (cdf(dmath::exp(m))<p ? a : b)=m; }
            return dmath::exp((a+b)/2);
        };
        out.push_back({k,cdf(wlo),cdf(whi),q(0.5),q(0.15865525),q(0.84134475),wlo,whi});
    }
    return out;
}

} // namespace aiverse::genesis::exoplanet::biosphere

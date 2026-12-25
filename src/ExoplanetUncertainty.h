#pragma once
// How sure the `exoplanet` answer is, given how well the planet is measured.
// Every catalogue value with a published one-sigma error (ExoplanetCatalog.h,
// or `errors` in a request) is sampled, the whole model runs once per sample,
// and every derived number gets its spread: median and the 16-84 % and
// 2.5-97.5 % ranges; the verdicts (climate, the stage of life the conditions
// allow, liquid water) get their share of the samples. A share of samples says
// how sure the conditions are, not how likely life is: see ExoplanetOdds.h.
//
// Sampling: a Latin hypercube (each input's range cut into N equal-probability
// strata, each stratum used once, strata shuffled per input by a fixed seed),
// mapped through a split normal (the published minus error below the value,
// plus error above, as archives quote asymmetric errors). Inputs are taken as
// independent: archive tables carry no covariances. Values are clipped to the
// physical range of the request keys (an age to 13.8 Gyr). Only a minimum
// mass measured (radial velocities): the orbit's inclination is sampled too,
// isotropic (cos i uniform), so the true mass m sin i / sin i spreads upward.
// A luminosity without a published error takes it from the radius and
// temperature errors (L = R^2 T^4).
//
// Deterministic on every platform: integer shuffles, the inverse normal
// through DetMath's log, a fixed seed; the model itself is already bit-exact.
#include "DetMath.h"
#include "Exoplanet.h"
#include "ExoplanetOrganisms.h"
#include <algorithm>
#include <atomic>
#include <exception>
#include <thread>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::uncertainty {

struct Param { const char* key; double Input::* member; double lo, hi; };
inline constexpr Param params[]={
    {"starTemperatureK",&Input::teffK,2000,50000},
    {"starLuminositySun",&Input::luminositySun,1e-6,1e6},
    {"starRadiusSun",&Input::radiusSun,0.05,100},
    {"starMassSun",&Input::massSun,0.07,100},
    {"ageGyr",&Input::ageGyr,0.01,13.8},
    {"semiMajorAU",&Input::semiMajorAU,0.001,1000},
    {"eccentricity",&Input::eccentricity,0,0.95},
    {"massEarth",&Input::massEarth,0.001,5000},
    {"minimumMassEarth",&Input::minimumMassEarth,0.001,5000},
    {"radiusEarth",&Input::radiusEarth,0.05,25},
};
inline const Param* param(const std::string& key) {
    for (const auto& p : params) if (key==p.key) return &p;
    return nullptr;
}

// One varied input.
struct Varied {
    std::string key;          // request key, or "inclination"
    double value=0;           // catalogue or request value
    Spread error;
    const char* how="";       // published, propagated, isotropic
};

struct Stats { double median=0, low=0, high=0, low95=0, high95=0; int count=0; };

struct Result {
    int samples=0;
    std::uint64_t seed=0;
    std::vector<Varied> varied;
    std::vector<std::string> fixed;                            // measured, no error known
    std::vector<std::pair<std::string,Stats>> quantities;      // in the model's order
    std::vector<std::pair<std::string,int>> climate, stage;    // samples per verdict
    int liquidWater=0;
    Stats habitablePermille;
    // Samples inside each organism group's limits (ExoplanetOrganisms.h).
    struct Organism { std::string id; int mean=0, anywhere=0, underIce=0; };
    std::vector<Organism> organisms;
};

namespace detail {
inline std::uint64_t splitmix(std::uint64_t& s) {
    std::uint64_t z=(s+=0x9E3779B97F4A7C15ull);
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;
    z=(z^(z>>27))*0x94D049BB133111EBull;
    return z^(z>>31);
}
// Acklam's rational approximation of the inverse normal CDF (relative error
// < 1.2e-9), with DetMath's log so it is the same on every platform.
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
// Linear interpolation between order statistics (type 7, numpy's default).
inline double quantile(const std::vector<double>& sorted,double q) {
    const double h=q*double(sorted.size()-1);
    const auto i=std::size_t(h);
    if (i+1>=sorted.size()) return sorted.back();
    return sorted[i]+(h-double(i))*(sorted[i+1]-sorted[i]);
}
inline Stats stats(std::vector<double> v) {
    Stats s;
    v.erase(std::remove_if(v.begin(),v.end(),[](double x) { return !std::isfinite(x); }),v.end());
    s.count=int(v.size());
    if (v.empty()) return s;
    std::sort(v.begin(),v.end());
    s.median=quantile(v,0.5); s.low=quantile(v,0.15865525); s.high=quantile(v,0.84134475);
    s.low95=quantile(v,0.025); s.high95=quantile(v,0.975);
    return s;
}
inline void count(std::vector<std::pair<std::string,int>>& v,const std::string& key) {
    for (auto& [k,n] : v) if (k==key) { ++n; return; }
    v.push_back({key,1});
}
} // namespace detail

// What would be sampled for this input (no model runs).
inline std::vector<Varied> plan(const Input& in,std::vector<std::string>* fixed=nullptr) {
    std::vector<Varied> out;
    for (const auto& p : params) {
        const double v=in.*(p.member);
        if (!known(v)) continue;
        const auto it=in.errors.find(p.key);
        Spread e=it!=in.errors.end() ? it->second : Spread{};
        const char* how="published";
        if (std::string(p.key)=="starLuminositySun" && e.minus<=0 && e.plus<=0) {
            // L = 4 pi R^2 sigma T^4: relative errors add in quadrature.
            const auto r=in.errors.find("starRadiusSun"), t=in.errors.find("starTemperatureK");
            if (r!=in.errors.end() && t!=in.errors.end() && known(in.radiusSun) && known(in.teffK)) {
                auto rel=[](const Spread& s,double x,double k,bool plus) { return k*(plus ? s.plus : s.minus)/x; };
                const double lo=std::hypot(rel(r->second,in.radiusSun,2,false),rel(t->second,in.teffK,4,false));
                const double hi=std::hypot(rel(r->second,in.radiusSun,2,true),rel(t->second,in.teffK,4,true));
                e={v*lo,v*hi};
                how="propagated from the star's radius and temperature";
            }
        }
        if (e.minus<=0 && e.plus<=0) { if (fixed) fixed->push_back(p.key); continue; }
        out.push_back({p.key,v,e,how});
    }
    if (known(in.minimumMassEarth) && !known(in.massEarth))
        out.push_back({"inclination",0,{},"isotropic: cos i uniform, true mass = m sin i / sin i"});
    return out;
}

// The sampled inputs of a plan. `seed` only shuffles the strata.
inline std::vector<Input> sample(const Input& in,const std::vector<Varied>& varied,int samples,std::uint64_t seed) {
    const std::size_t dims=varied.size(), n=std::size_t(samples);
    // One shuffled column of strata per varied input.
    std::vector<std::vector<int>> strata(dims,std::vector<int>(n));
    std::uint64_t state=seed;
    for (auto& column : strata) {
        for (std::size_t i=0;i<n;++i) column[i]=int(i);
        for (std::size_t i=n-1;i>0;--i) std::swap(column[i],column[std::size_t(detail::splitmix(state)%(i+1))]);
    }
    std::vector<Input> inputs(n,in);
    for (std::size_t s=0;s<n;++s) {
        Input& x=inputs[s];
        for (std::size_t d=0;d<dims;++d) {
            const auto& v=varied[d];
            const double u=(strata[d][s]+0.5)/double(n);
            if (v.key=="inclination") {
                const double cosi=u, sini=std::sqrt(std::max(1-cosi*cosi,0.0));
                x.massEarth=std::min(x.minimumMassEarth/std::max(sini,1e-3),5000.0);
                continue;
            }
            const auto* p=param(v.key);
            const double z=detail::normalQuantile(u);
            x.*(p->member)=std::clamp(v.value+z*(z<0 ? v.error.minus : v.error.plus),p->lo,p->hi);
        }
        // The inclination is the last column, so it divides the sampled m sin i.
    }
    return inputs;
}

// The planets of independent inputs: run on all cores, gathered in order.
inline std::vector<Planet> deriveAll(const std::vector<Input>& inputs) {
    const std::size_t n=inputs.size();
    std::vector<Planet> planets(n);
    std::atomic<std::size_t> next{0};
    std::exception_ptr error;
    std::atomic<bool> failed{false};
    auto work=[&] {
        try {
            for (std::size_t i; (i=next.fetch_add(1))<n && !failed;) planets[i]=derive(inputs[i]);
        } catch (...) { if (!failed.exchange(true)) error=std::current_exception(); }
    };
    const std::size_t threads=std::min<std::size_t>(n,std::max(1u,std::thread::hardware_concurrency()));
    std::vector<std::thread> pool;
    for (std::size_t t=1;t<threads;++t) pool.emplace_back(work);
    work();
    for (auto& t : pool) t.join();
    if (error) std::rethrow_exception(error);
    return planets;
}

// Sampled inputs and their planets. The odds of life read the same ones (ExoplanetOdds.h),
// so both keys of a reply speak of the same worlds.
inline constexpr std::uint64_t defaultSeed=0x9E3779B97F4A7C15ull;
struct Draw {
    std::uint64_t seed=0;
    std::vector<Input> inputs;
    std::vector<Planet> planets;
};
inline Draw draw(const Input& in,int samples,std::uint64_t seed=defaultSeed) {
    Draw d;
    d.seed=seed;
    d.inputs=sample(in,plan(in),samples,seed);
    d.planets=deriveAll(d.inputs);
    return d;
}

// The spread over a draw of samples.
inline Result run(const Input& in,const Draw& drawn) {
    const auto& planets=drawn.planets;
    const int samples=int(planets.size());
    Result r;
    r.samples=samples;
    r.seed=drawn.seed;
    r.varied=plan(in,&r.fixed);
    std::vector<std::vector<double>> values;
    std::vector<double> habitable;
    for (const auto& g : organisms::groups()) r.organisms.push_back({g.id});
    for (const auto& f : planets) {
        const auto life=organisms::assess(f);
        for (std::size_t i=0;i<life.size();++i) {
            r.organisms[i].mean+=life[i].surface.mean ? 1 : 0;
            r.organisms[i].anywhere+=life[i].surface.anywhere ? 1 : 0;
            r.organisms[i].underIce+=life[i].underIce ? 1 : 0;
        }
        for (const auto& q : f.quantities) {
            std::size_t i=0;
            while (i<r.quantities.size() && r.quantities[i].first!=q.key) ++i;
            if (i==r.quantities.size()) { r.quantities.push_back({q.key,{}}); values.emplace_back(); }
            values[i].push_back(q.value);
        }
        detail::count(r.climate,f.climate);
        detail::count(r.stage,name(f.stage));
        r.liquidWater+=f.liquidWater ? 1 : 0;
        habitable.push_back(f.habitablePermille);
    }
    for (std::size_t i=0;i<r.quantities.size();++i) r.quantities[i].second=detail::stats(std::move(values[i]));
    r.habitablePermille=detail::stats(std::move(habitable));
    return r;
}
// Runs the model `samples` times.
inline Result run(const Input& in,int samples,std::uint64_t seed) { return run(in,draw(in,samples,seed)); }
} // namespace aiverse::genesis::exoplanet::uncertainty

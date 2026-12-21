#pragma once
// How far a body follows from its planet (docs/evidence.md; `ensemble` key of the atlas).
//
// One run of evolution on one set of prices gives one animal. The prices are
// estimates, so that animal alone says little. Here the same niche is played
// many times, and every trait gets three shares of the runs:
//
//   share      this planet, prices uncertain. Every price of BodyPlan.h and
//              PlantPlan.h and the mass of the niche are multiplied by their own
//              factor, log-uniform between 1/spread and spread (2 by default: the
//              band docs/body-validation.md grants the model on Earth data), and
//              evolution starts from a new seed.
//   chance     no planet at all. The same bodies are allowed, the same evolution
//              runs, but the prices are dealt to the bodies at random. What a trait
//              scores here it owes to the rules of the niche and to luck.
//   elsewhere  other planets. The planet itself is drawn at random (`anyPlanet`),
//              prices uncertain as in `share`. What a trait scores here, most
//              planets would give it too.
//
// A trait stands for something only above `chance`; it tells about this planet
// only above `elsewhere`. For numbers (size, eyes, proportions) a run agrees when
// it lands within a stated factor of the body shown, and dealing prices means
// nothing, so their `chance` is `elsewhere`.
//
// Limits: the spread is a choice, not a measured error; the planet's own numbers
// are taken as known; each biome evolves alone, without neighbours or
// catastrophes (History.h). A high share means "robust in this model", never
// "true".
//
// Integers only: identical in both numeric modes and on every platform.
#include "BodyPlan.h"
#include "Evolution.h"
#include "PlantPlan.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <exception>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace aiverse::genesis::ensemble {
using bodyplan::I;
using bodyplan::Environment;
using bodyplan::Niche;
using bodyplan::Option;
using evolution::Random;

struct Settings {
    int runs=0;                // 0: off
    I spreadPercent=200;       // prices lie within this factor either way, 100..400
    std::uint64_t seed=0;
};

// A factor between 1/spread and spread, even in the logarithm (steps of 2^(1/12)).
inline I draw(Random& r,I spreadPercent) {
    I steps=0;
    while (steps<24 && plantplan::exp2Twelfths(steps+1)<=spreadPercent*10) ++steps;
    return plantplan::exp2Twelfths(r.below(2*steps+1)-steps);
}

// ---- animals -------------------------------------------------------------------
// One factor for every number of the cost model that was set by hand.
struct Weights {
    std::array<I,3> skeleton{}, wings{};       // wings: one flapping pair, two pairs, gliding skin
    std::array<I,2> warmth{};                  // warm, cold blood
    std::array<I,7> cover{};
    std::array<I,bodyplan::formCount> legs{}, life{};
    std::array<I,5> mass{};
    I load=1000, eye=1000;
};
inline Weights weights(Random& r,I spread) {
    Weights w;
    const auto fill=[&](auto& a) { for (auto& x:a) x=draw(r,spread); };
    fill(w.skeleton); fill(w.wings); fill(w.warmth); fill(w.cover); fill(w.legs); fill(w.life); fill(w.mass);
    w.load=draw(r,spread);
    w.eye=draw(r,spread);
    return w;
}
inline I price(const bodyplan::Setting& c,const Option& o,const Weights& w) {
    const auto k=bodyplan::costs(c,o);
    const std::size_t wing=o.form==bodyplan::Form::gliding ? 2 : o.wingPairs==2 ? 1 : 0;
    return (k.skeleton*w.skeleton[std::size_t(o.skeleton)]+k.legs*w.legs[std::size_t(o.form)]+k.load*w.load+k.wings*w.wings[wing]+
            k.warmth*w.warmth[std::size_t(o.thermo)]+k.cover*w.cover[std::size_t(o.cover)]+k.life*w.life[std::size_t(o.form)])/1000;
}

// The body that holds a niche at the end of one run.
struct Sample {
    Option form;
    I massMg=0, eyePermille=0, limbPermille=0;   // limb: legs or wings against the trunk
};
struct Runs {
    int runs=0;
    std::array<std::vector<Sample>,5> held;      // one entry per run that filled the niche
};

inline I limb(const bodyplan::Plan& p) {
    return (p.wingPairs ? p.wingMm : p.legMm)*1000/std::max<I>(p.lengthMm,1);
}

namespace detail {
inline void byPrice(std::vector<Option>& v) {
    std::stable_sort(v.begin(),v.end(),[](const Option& a,const Option& b){ return a.cost<b.cost; });
}
// Plays one evolution and records who holds each niche.
class Player {
public:
    explicit Player(const Environment& e) : env_(e) {
        for (auto n:bodyplan::niches) {
            base_.push_back(bodyplan::setting(n,e));
            options_.push_back(bodyplan::options(base_.back()));
        }
    }
    void uncertain(std::uint64_t seed,I spread,Runs& out) {
        Random r(seed);
        const auto w=weights(r,spread);
        evolution::Prices p;
        for (auto n:bodyplan::niches) {
            const auto i=std::size_t(n);
            auto c=base_[i];
            c.massMg=std::max<I>(bodyplan::mul(c.massMg,w.mass[i]),1);
            c.lengthMm=bodyplan::length(n,c.massMg);
            c.flightPermille=bodyplan::flight(c.f,c.lengthMm);
            p.viable[i]=(n==Niche::flyer ? c.flightPermille<=4000 : c.viable);
            p.table[i]=options_[i];
            for (auto& o:p.table[i]) o.cost=price(c,o,w);
            byPrice(p.table[i]);
        }
        play(p,r.next(),w,out);
    }
    // The prices of each niche dealt to its bodies at random.
    void dealt(std::uint64_t seed,Runs& out) {
        Random r(seed);
        evolution::Prices p;
        for (std::size_t i=0;i<5;++i) {
            p.viable[i]=base_[i].viable;
            p.table[i]=options_[i];
            for (std::size_t k=p.table[i].size();k>1;--k)
                std::swap(p.table[i][k-1].cost,p.table[i][std::size_t(r.below(I(k)))].cost);
            byPrice(p.table[i]);
        }
        play(p,r.next(),{},out);
    }
private:
    void play(const evolution::Prices& prices,std::uint64_t seed,const Weights& w,Runs& out) {
        const auto h=evolution::run(prices,{seed,1024,0,-1,{}});
        ++out.runs;
        for (auto n:bodyplan::niches) {
            const int id=h.species[std::size_t(n)];
            if (id<0) continue;
            Sample s;
            s.form=h.lines[std::size_t(id)].form;
            const auto& g=grown(n,s.form);
            const I m=w.mass[std::size_t(n)], eye=w.eye;
            s.massMg=m ? std::max<I>(bodyplan::mul(g.massMg,m),1) : g.massMg;
            s.eyePermille=g.eyePermille*1000/bodyplan::sqrtP(eye);
            s.limbPermille=limb(g);
            out.held[std::size_t(n)].push_back(s);
        }
    }
    const bodyplan::Plan& grown(Niche n,const Option& o) {
        const auto key=std::to_string(int(n))+evolution::topology(o);
        auto it=plans_.find(key);
        if (it==plans_.end()) it=plans_.emplace(key,bodyplan::develop(n,env_,o)).first;
        return it->second;
    }
    Environment env_;
    std::vector<bodyplan::Setting> base_;
    std::vector<std::vector<Option>> options_;
    std::map<std::string,bodyplan::Plan> plans_;
};
inline std::uint64_t seed(const Settings& s,std::uint64_t stream,int run) {
    return (s.seed+1)*0x9e3779b97f4a7c15ull^(stream<<32)^std::uint64_t(run);
}
} // namespace detail

// A planet that could be any planet with water and air: each number on its own,
// even in the logarithm where it spans factors.
inline Environment anyPlanet(Random& r) {
    const auto between=[&](I lo,I hi) { return lo+r.below(hi-lo+1); };
    const auto factor=[&](I base,int twelfths) { return base*plantplan::exp2Twelfths(between(-twelfths,twelfths))/1000; };
    Environment e;
    e.gravity_mg=factor(1000,19);                  // 0.33 .. 3 g
    e.pressure_Pa=factor(101325,40);               // 0.1 .. 10 bar
    e.oxygen_permille=between(100,350);
    e.temperature_C=between(-15,40);
    e.light_permille=factor(1000,19);
    e.red_permille=between(400,900);
    e.radiation_permille=factor(1000,24);
    e.magnetic_permille=between(0,1500);
    e.ocean_permille=between(100,950);
    e.rain_mm=factor(900,36);                      // 110 .. 7200 mm
    e.locked=r.below(4)==0;
    e.carbon_ppm=factor(420,36);
    e.day_hours=factor(24,24);
    e.swing_C=between(0,20);
    return e;
}

namespace detail {
// Runs in blocks on every core, joined in order: the same reply on any machine.
template<class F> Runs blocks(int runs,F play) {
    constexpr int block=32;
    std::vector<Runs> parts(std::size_t((runs+block-1)/block));
    std::atomic<std::size_t> next{0};
    std::exception_ptr error;
    std::mutex lock;
    const auto work=[&] {
        try {
            for (std::size_t k;(k=next.fetch_add(1))<parts.size();) play(int(k)*block,std::min(runs,int(k+1)*block),parts[k]);
        } catch (...) { std::lock_guard<std::mutex> g(lock); error=std::current_exception(); }
    };
    std::vector<std::thread> pool;
    const std::size_t cores=std::min<std::size_t>(std::max(1u,std::thread::hardware_concurrency()),parts.size());
    for (std::size_t t=1;t<cores;++t) pool.emplace_back(work);
    work();
    for (auto& t:pool) t.join();
    if (error) std::rethrow_exception(error);
    Runs out;
    for (const auto& p:parts) {
        out.runs+=p.runs;
        for (std::size_t n=0;n<5;++n) out.held[n].insert(out.held[n].end(),p.held[n].begin(),p.held[n].end());
    }
    return out;
}
} // namespace detail

inline Runs here(const Environment& e,const Settings& s,std::uint64_t stream) {
    return detail::blocks(s.runs,[&](int from,int to,Runs& out) {
        detail::Player player(e);
        for (int k=from;k<to;++k) player.uncertain(detail::seed(s,stream,k),s.spreadPercent,out);
    });
}
inline Runs chance(const Settings& s) {
    return detail::blocks(s.runs,[&](int from,int to,Runs& out) {
        detail::Player player{Environment{}};
        for (int k=from;k<to;++k) player.dealt(detail::seed(s,0xc4a9ce,k),out);
    });
}
inline Runs elsewhere(const Settings& s) {
    return detail::blocks(s.runs,[&](int from,int to,Runs& out) {
        for (int k=from;k<to;++k) {
            Random r(detail::seed(s,0xe15e,k));
            detail::Player(anyPlanet(r)).uncertain(r.next(),s.spreadPercent,out);
        }
    });
}

// ---- plants --------------------------------------------------------------------
struct PlantSample { plantplan::Form form; I heightMm=0; };
struct PlantRuns {
    int runs=0;
    std::array<std::vector<PlantSample>,4> held;
};
namespace detail {
inline bool grows(plantplan::Layer l,I height,const plantplan::Factors& f) {
    using plantplan::Layer;
    if (f.ocean>=1000 && l!=Layer::aquatic) return false;
    switch (l) {
        case Layer::canopy: return height>=2500 && f.productivity>=120;
        case Layer::shrub: return height>=250 && f.productivity>=60;
        case Layer::ground: return f.productivity>=20 && f.temperature>=-30;
        case Layer::aquatic: return f.ocean>=20 && f.temperature>-2 && f.temperature<45 && f.light>=50;
    }
    return false;
}
inline void plantRun(const plantplan::Factors& f,Random& r,I spread,PlantRuns& out) {
    ++out.runs;
    for (auto l:plantplan::layers) {
        const I size=draw(r,spread);
        const plantplan::Form* best=nullptr;
        static const std::array<std::vector<plantplan::Form>,4> all{plantplan::forms(plantplan::Layer::canopy),
            plantplan::forms(plantplan::Layer::shrub),plantplan::forms(plantplan::Layer::ground),plantplan::forms(plantplan::Layer::aquatic)};
        I low=0, mean=0;
        for (const auto& form:all[std::size_t(l)]) mean+=plantplan::info(form.leaf,l).base;
        mean/=I(all[std::size_t(l)].size());
        for (const auto& form:all[std::size_t(l)]) {
            // The best leaf of good conditions is priced 0 by convention, and no factor moves a
            // zero: the error of a base price is at least that of the layer's mean base price.
            const auto k=plantplan::costs(form,l,f);
            I c=k[0]*1000+std::max(k[0],mean)*(draw(r,spread)-1000);
            for (std::size_t t=1;t<k.size();++t) c+=k[t]*draw(r,spread);
            if (!best || c<low) { best=&form; low=c; }
        }
        const I h=std::max<I>(bodyplan::mul(plantplan::height(l,*best,f),size),1);
        if (grows(l,h,f)) out.held[std::size_t(l)].push_back({*best,h});
    }
}
} // namespace detail
inline PlantRuns plantsHere(const Environment& e,const Settings& s,std::uint64_t stream) {
    PlantRuns out;
    const auto f=plantplan::factors(e);
    for (int k=0;k<s.runs;++k) { Random r(detail::seed(s,stream^0x500000,k)); detail::plantRun(f,r,s.spreadPercent,out); }
    return out;
}
inline PlantRuns plantsElsewhere(const Settings& s) {
    PlantRuns out;
    for (int k=0;k<s.runs;++k) {
        Random r(detail::seed(s,0xe15e,k));
        const auto f=plantplan::factors(anyPlanet(r));
        detail::plantRun(f,r,s.spreadPercent,out);
    }
    return out;
}

// ---- shares --------------------------------------------------------------------
struct Count {
    int agree=0, of=0;
    I permille() const { return of ? (I(agree)*1000+of/2)/of : 0; }
};
// More often in `a` than in `b`: by a tenth of the runs and by three standard errors.
inline bool above(const Count& a,const Count& b) {
    if (!a.of || !b.of) return false;
    const I p=a.permille(), q=b.permille(), d=p-q;
    return d>=100 && d*d>=9*(p*(1000-p)/a.of+q*(1000-q)/b.of);
}
// rule    the niche allows (almost) nothing else, so the trait says nothing
// chance  no more often than with prices dealt at random
// general above chance, but most planets would give it
// planet  above chance and above other planets: this planet speaks
inline const char* verdict(const Count& share,const Count& chance,const Count& elsewhere) {
    if (chance.permille()>=950) return "rule";
    if (!above(share,chance)) return "chance";
    return above(share,elsewhere) ? "planet" : "general";
}
template<class T,class F> Count count(const std::vector<T>& v,F agrees) {
    Count c;
    c.of=int(v.size());
    for (const auto& x:v) c.agree+=agrees(x) ? 1 : 0;
    return c;
}
// Within a factor (permille) either way.
inline bool near(I a,I b,I factor) { return a*1000<=b*factor && b*1000<=a*factor; }

// The bodies of a niche by how often they win, most frequent first.
struct Variant { Option form; int runs=0; I massMg=0; };   // mass: median of its runs
inline std::vector<Variant> variants(const std::vector<Sample>& v) {
    std::map<std::string,std::pair<Variant,std::vector<I>>> by;
    for (const auto& s:v) {
        auto& x=by[evolution::topology(s.form)];
        x.first.form=s.form;
        ++x.first.runs;
        x.second.push_back(s.massMg);
    }
    std::vector<Variant> out;
    for (auto& [_,x]:by) {
        std::nth_element(x.second.begin(),x.second.begin()+std::ptrdiff_t(x.second.size()/2),x.second.end());
        x.first.massMg=x.second[x.second.size()/2];
        out.push_back(x.first);
    }
    std::stable_sort(out.begin(),out.end(),[](const Variant& a,const Variant& b){ return a.runs>b.runs; });
    return out;
}
} // namespace aiverse::genesis::ensemble

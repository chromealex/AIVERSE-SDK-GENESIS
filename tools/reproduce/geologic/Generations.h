#pragma once
// GPU-TWIN: exempt — optional offline ecological reference.
// S12 consumer generations, selection, finite populations and food budgets.
// Units and numerical limits in docs/geologic-generations.md.
#include "../diversity/Biosphere.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace geologic::gen {
using Map=std::array<double,256>;
struct Environment { Map tempC{},oxygenMgL{},meanPAR{}; };
struct Config {
    bool evolve=true,drift=true,cost=true;
    double speed=1;
    std::uint64_t seed=1;
    double mutationScale=1;
};
struct Result {
    int alive=0;
    double biomassC=0,diversity=0,adaptationC=0,assimilatedC=0,otherLossC=0,budgetErrorC=0;
};

namespace detail {
using diversity::biosphere::detail::check;
using diversity::biosphere::detail::seedC;
constexpr int count=256;
constexpr double floorFraction=.001;
using Traits=std::array<double,3>;
struct Population {
    Traits p{};
    std::array<int,4> range{};
    double x=1,width=0,oxygen=0,years=0,size=0;
};

// Counter sampling: matched runs keep the same random inputs even after
// different extinctions. SplitMix64 finalizer, top 53 bits in [0,1).
inline std::uint64_t mix(std::uint64_t z) {
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return z^(z>>31);
}
inline double sample(std::uint64_t seed,std::uint64_t step,int species,int axis) {
    const auto index=(step*count+species)*3+axis;
    return (mix(mix(seed)+0x9e3779b97f4a7c15ULL*(index+1))>>11)*0x1p-53;
}

struct Change { double end,average; };
// Exact means for deterministic dp/dg = s p(1-p) + m(1-2p) at frozen s.
// Factor the largest eigenvalue out of the two-type growth matrix.
// Integral of the favoured frequency = log(total growth)/abs(s).
inline Change deterministic(double p,double s,double m,double g) {
    if (g==0 || (m==0 && (p==0 || p==1))) return {p,p};
    if (s==0) {
        if (m==0) return {p,p};
        const double a=2*m*g;
        return {.5+(p-.5)*std::exp(-a),.5-(p-.5)*std::expm1(-a)/a};
    }
    const double r=std::abs(s),h=s>0 ? p : 1-p;
    const double gap=std::sqrt(r*r+4*m*m),lambda=(r+gap)/2;
    const double w=std::exp(-gap*g),k=-std::expm1(-gap*g)/gap;
    const double hi=w*h+k*(lambda*h+m*(1-h));
    const double lo=w*(1-h)+k*((m/lambda)*m*(1-h)+m*h);
    if (hi+lo==0) return {p,p}; // exact fixation with no mutation
    const double next=(s>0 ? hi : lo)/(hi+lo);
    const double average=r*g<1e-7 ? (p+next)/2 :
        std::clamp(((lambda-m)+std::log(hi+lo)/g)/r,0.,1.);
    return {next,r*g<1e-7 || s>0 ? average : 1-average};
}

// Match the old finite-population variance with an effective neutral
// exposure. At zero selection and mutation this is exactly rate*g.
inline double exposureTime(double rate,double g,double relaxation) {
    if (relaxation==0 || rate==0) return rate*g;
    const double r=rate+2*relaxation;
    return -std::log1p((rate/r)*std::expm1(-r*g));
}

// A constant-rate marked Poisson process on cumulative drift exposure.
// One jump has E[p']=p, E[H']=H(1-1/K). The Poisson count with mean
// K * exposure therefore gives E[H_end]=H_start*exp(-exposure).
struct Drift {
    static constexpr int K=16;
    double wait=0;
    std::uint64_t cursor=0;
    double advance(double p,double exposure,std::uint64_t seed,int species,int axis) {
        if (exposure==0 || p<=0 || p>=1) return p;
        auto uniform=[&]() { return sample(seed,cursor++,species,axis); };
        const auto next=[&]() { return -std::log1p(-uniform())/K; };
        if (cursor==0) wait=next();
        while (wait<=exposure) {
            exposure-=wait;
            int votes=0;
            for (int k=0;k<K;++k) votes+=uniform()<p;
            p=static_cast<double>(votes)/K;
            wait=next();
            // The residual waiting time after absorption is exponential.
            // If mutation later restores variation, resume with a fresh wait.
            if (votes==0 || votes==K) return p;
        }
        wait-=exposure;
        return p;
    }
};

struct Turnover { double end,integral,crowding,removed; };
// x=B/K, dx/dg=x(r-x). The stock integral also gives the intake integral.
// Stop feeding at the instant the stock first crosses the extinction floor.
inline Turnover turnover(double x,double r,double g) {
    const double z=r*g;
    double next=0,integral=0;
    if (z>0) {
        const double a=std::exp(-z),den=a-x*std::expm1(-z)/r;
        next=x/den;
        integral=z+std::log(den);
    } else {
        const double t=r==0 ? g : std::expm1(z)/r;
        next=x*std::exp(z)/(1+x*t);
        integral=std::log1p(x*t);
    }
    const bool lost=next<floorFraction;
    if (lost) {
        next=floorFraction;
        integral=std::log((x-r)/(next-r));
    }
    const double crowding=r*integral+x-next;
    check(integral>=-1e-12 && integral<=g+1e-8 && crowding>=-1e-10 && next<=1+1e-12,
          "generations: turnover");
    return {lost ? 0. : next,std::max(0.,integral),std::max(0.,crowding),lost ? next : 0.};
}

inline double surplus(double par) {
    check(par>=0 && std::isfinite(par),"generations: PAR");
    return 365*production::plants::evaluate(par*.5*.85,1.,.5).availableGCm2Day;
}
struct Resources { Map algae{},debris{}; };
inline Resources grants(const std::array<Population,count>& pop,const Resources& supply,
                        const std::array<Traits,count>& traits) {
    Resources demand;
    for (int j=0;j<count;++j) if (pop[j].x>0) {
        const double det=.1+.8*traits[j][2],reserve=2*seedC/(pop[j].years*4);
        for (int i:pop[j].range) {
            demand.algae[i]+=reserve*(1-det);
            demand.debris[i]+=reserve*det;
        }
    }
    for (int i=0;i<count;++i) {
        const auto grant=[](double cap,double total) { return total>0 ? std::min(1.,cap/total) : 0.; };
        demand.algae[i]=grant(supply.algae[i],demand.algae[i]);
        demand.debris[i]=grant(supply.debris[i],demand.debris[i]);
    }
    return demand;
}

struct Exposure { std::array<double,4> thermal2{},need{}; };
inline Exposure exposure(const Population& s,const Environment& initial,const Environment& e) {
    Exposure x;
    for (int k=0;k<4;++k) {
        const int i=s.range[k];
        const double dt=e.tempC[i]-initial.tempC[i],z=dt/s.width;
        x.thermal2[k]=z*z;
        x.need[k]=s.oxygen*std::exp2(dt/10)/std::max(1e-10,e.oxygenMgL[i]);
    }
    return x;
}

// Marginal log recruitment at the same reference phenotype (.5,.5,.5)
// for every block. Resource grants are those faced by a rare variant.
inline Traits gradient(const Population& s,const Exposure& x,const Resources& food,bool cost) {
    double viable=0;
    Traits benefit{};
    for (int k=0;k<4;++k) {
        const int i=s.range[k];
        const double shortage=.8*x.need[k]-1;
        const double retention=std::exp(-.5*x.thermal2[k]-std::max(0.,shortage));
        const double gain=.5*(food.algae[i]+food.debris[i])*retention;
        viable+=gain;
        benefit[0]+=.4*x.thermal2[k]*gain;
        if (shortage>0) benefit[1]+=.4*x.need[k]*gain;
        benefit[2]+=.8*(food.debris[i]-food.algae[i])*retention;
    }
    for (auto& b:benefit) b=(viable>1e-100 ? b/viable : 0.)-(cost ? .04/.94 : 0.);
    return benefit;
}
} // namespace detail

class World {
    Environment initial_;
    Config config_;
    std::array<detail::Population,detail::count> pop_{};
    Map store_{};
    std::array<std::array<detail::Drift,3>,detail::count> drift_{};
    Result ledger_{};

    static void validate(const Environment& e) {
        for (int i=0;i<detail::count;++i)
            detail::check(e.tempC[i]>=0 && e.tempC[i]<=40 && e.oxygenMgL[i]>=0 &&
                          std::isfinite(e.oxygenMgL[i]),"generations: water outside model");
    }

public:
    World(const Environment& initial,Config config):initial_(initial),config_(config) {
        using namespace detail;
        validate(initial);
        check(config.speed>0 && config.speed<=100 && config.mutationScale>=0 &&
              config.mutationScale<=100,"generations: clock");
        const diversity::biosphere::detail::Network founders;
        constexpr double periods[]={1./12,1.,6.},sizes[]={100,1000,10000};
        for (int i=0;i<count;++i) {
            const auto& f=founders.species[i];
            const auto& p=f.phenotype;
            pop_[i]={{p.heat,p.hypoxia,p.diet},f.range,1.,f.width,f.requirement,periods[i%3],sizes[(i/3)%3]};
            store_[i]=.3*surplus(initial.meanPAR[i]);
        }
    }

    void step(const Environment& e,double years) {
        using namespace detail;
        validate(e);
        check(years>0 && years<=2e6,"generations: duration");
        Resources supply;
        std::array<Traits,count> average{};
        std::array<Exposure,count> x{};
        double available=0;
        for (int i=0;i<count;++i) {
            const double production=surplus(e.meanPAR[i]);
            const double change=(.3*production-store_[i])*(-std::expm1(-years));
            store_[i]+=change;
            const double release=.3*production-change/years;
            check(store_[i]>=0 && release>=-1e-10,"generations: detrital stock");
            supply.algae[i]=.07*production;
            supply.debris[i]=.1*std::max(0.,release);
            available+=(supply.algae[i]+supply.debris[i])*years;
            average[i]=pop_[i].p;
            if (pop_[i].x>0) x[i]=exposure(pop_[i],initial_,e);
        }
        if (config_.evolve) {
            const auto start=grants(pop_,supply,average);
            for (int j=0;j<count;++j) if (pop_[j].x>0) {
                auto& s=pop_[j];
                const auto gain=gradient(s,x[j],start,config_.cost);
                const double g=years*config_.speed/s.years,m=1e-4*config_.mutationScale;
                const double rate=config_.drift ? -std::log1p(-.5/std::max(2.,s.size*s.x)) : 0.;
                for (int a=0;a<3;++a) {
                    const auto change=deterministic(s.p[a],gain[a],m,g);
                    const double relax=std::sqrt(gain[a]*gain[a]+4*m*m);
                    const double elapsed=exposureTime(rate,g,relax);
                    s.p[a]=drift_[j][a].advance(change.end,elapsed,config_.seed,j,a);
                    average[j][a]=change.average;
                    check(s.p[a]>=0 && s.p[a]<=1,"generations: frequency");
                }
            }
        }
        const auto food=grants(pop_,supply,average);
        double intake=0,paid=0,lost=0,delta=0;
        for (int j=0;j<count;++j) if (pop_[j].x>0) {
            auto& s=pop_[j];
            const auto& p=average[j];
            const double det=.1+.8*p[2],width=.8+.4*p[0];
            const double fee=config_.cost ? .04*(p[0]+p[1]+p[2]) : 0.;
            double eaten=0,recruit=0;
            for (int k=0;k<4;++k) {
                const int i=s.range[k];
                const double ration=.5*((1-det)*food.algae[i]+det*food.debris[i]);
                const double hot=.5*x[j].thermal2[k]/(width*width);
                const double hypoxic=std::max(0.,x[j].need[k]*(1-.4*p[1])-1);
                eaten+=ration;
                recruit+=ration*(1-fee)*std::exp(-hot-hypoxic);
            }
            const auto t=turnover(s.x,recruit-1,years/s.years);
            const double integral=seedC*t.integral;
            intake+=eaten*integral;
            paid+=fee*eaten*integral;
            lost+=(1+eaten*(1-fee)-recruit)*integral+seedC*(t.crowding+t.removed);
            delta+=seedC*(t.end-s.x);
            s.x=t.end;
        }
        check(intake<=available+1e-8 && paid>=0 && lost>=0 &&
              std::abs(intake-paid-lost-delta)<=1e-9*std::max(1.,intake),"generations: carbon budget");
        ledger_.assimilatedC+=intake;
        ledger_.adaptationC+=paid;
        ledger_.otherLossC+=lost;
    }

    Result read() const {
        Result r=ledger_;
        for (const auto& s:pop_) if (s.x>0) {
            ++r.alive;
            r.biomassC+=detail::seedC*s.x;
            for (double p:s.p) r.diversity+=2*p*(1-p);
        }
        if (r.alive) r.diversity/=3*r.alive;
        r.budgetErrorC=r.assimilatedC-r.adaptationC-r.otherLossC+detail::count*detail::seedC-r.biomassC;
        return r;
    }
};

namespace detail {
struct Neutral { double diversity=0; int absorbed=0; };
inline Neutral neutral(double ne,int blocks) {
    constexpr int draws=4096;
    const double g=80./blocks,rate=-std::log1p(-.5/ne);
    Neutral result;
    for (int seed=1;seed<=draws;++seed) {
        Drift clock,reference;
        double p=.5;
        for (int i=0;i<blocks;++i)
            p=clock.advance(p,exposureTime(rate,g,0),seed,0,0);
        check(p==reference.advance(.5,80*rate,seed,0,0),"generations: subdivision drift");
        result.diversity+=2*p*(1-p)/draws;
        result.absorbed+=p==0 || p==1;
    }
    return result;
}
} // namespace detail

inline void verify() {
    using namespace detail;
    for (double n:{20.,2000.}) {
        const double rate=-std::log1p(-.5/n);
        for (int blocks:{1,16,256}) {
            const double g=80./blocks;
            for (double p:{0.,.01,.31,.5,.95,1.}) {
                Drift clock;
                const double t=exposureTime(rate,g,0);
                const double expected=2*p*(1-p)*std::pow(1-.5/n,g);
                check(std::abs(2*p*(1-p)*std::exp(-t)-expected)<1e-12,
                      "generations: drift moment");
                if (p==0 || p==1) check(clock.advance(p,t,1,0,0)==p,"generations: absorbing boundary");
            }
            const double reference=.5*std::pow(1-.5/n,80.);
            check(std::abs(neutral(n,blocks).diversity-reference)<.02,"generations: neutral ensemble");
        }
    }
    for (double s:{-.07,0.,.17}) {
        for (double u:{0.,1e-4}) {
            auto a=deterministic(.32,s,u,5);
            auto b=deterministic(a.end,s,u,8);
            auto c=deterministic(.32,s,u,13);
            check(std::abs(b.end-c.end)<1e-12 &&
                  std::abs((5*a.average+8*b.average)/13-c.average)<1e-12,
                  "generations: trait composition");
        }
        check(deterministic(0,s,0,1e6).end==0 && deterministic(1,s,0,1e6).end==1 &&
              deterministic(0,s,1e-4,100).end>0 && deterministic(1,s,1e-4,100).end<1,
              "generations: mutation recovery");
    }
    for (double r:{-1.,-.01,0.,.5,1.}) {
        const auto whole=turnover(.7,r,2);
        const auto a=turnover(.7,r,.3),b=turnover(a.end,r,1.7);
        check(std::abs(whole.end-b.end)<1e-12 &&
              std::abs(whole.integral-a.integral-b.integral)<1e-12,
              "generations: growth composition");
    }
    Environment base;
    base.meanPAR.fill(3e20);
    base.tempC.fill(15);
    base.oxygenMgL.fill(8);
    Config fixed;
    fixed.evolve=false;
    fixed.drift=false;
    fixed.mutationScale=0;
    auto year=[&](Config c,int steps) {
        World w(base,c);
        for (int i=0;i<steps;++i) w.step(base,1./steps);
        return w.read();
    };
    const auto frozen=year(fixed,12),fine=year(fixed,24);
    auto free=fixed;
    free.cost=false;
    const auto uncharged=year(free,12);
    check(frozen.alive==count && frozen.diversity==World(base,{}).read().diversity &&
          frozen.adaptationC>0 && uncharged.adaptationC==0 && uncharged.biomassC>frozen.biomassC &&
          std::abs(frozen.biomassC-fine.biomassC)<1e-10 &&
          std::abs(frozen.adaptationC-fine.adaptationC)<1e-10 &&
          std::abs(frozen.budgetErrorC)<1e-10,"generations: fixed clock and costs");
    const auto first=year({},12),again=year({},12);
    check(first.biomassC==again.biomassC && first.diversity==again.diversity &&
          first.adaptationC>0 && first.diversity!=frozen.diversity,"generations: replay");
    Environment dark=base;
    dark.meanPAR.fill(0);
    World starved(dark,{});
    starved.step(dark,1e6);
    check(starved.read().alive==0 && starved.read().diversity==0 &&
          starved.read().assimilatedC==0,"generations: starvation");
    starved.step(base,1.);
    check(starved.read().alive==0,"generations: resurrection");
}
} // namespace geologic::gen

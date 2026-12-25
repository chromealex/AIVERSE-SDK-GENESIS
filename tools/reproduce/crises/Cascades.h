#pragma once
// GPU-TWIN: exempt — optional offline ecological reference.
// S13 one-way trophic transfers and matched consumer histories.
// See docs/crises-cascades.md for rates, timing and accounting.
#include "../geologic/Generations.h"
#include <array>
#include <cmath>
#include <vector>

namespace crises::web {
using Map=std::array<double,256>;
struct Environment { Map tempC{},oxygenMgL{},meanPAR{},calcifierStress{},sulfideStress{}; };
struct Config {
    bool cascades=true,drift=true;
    double mutationScale=1;
    std::uint64_t seed=1;
};
struct Result {
    int alive=0,primary=0,secondary=0,bottlenecks=0;
    double biomassC=0,diversity=0,minDiversity=0,organicC=0;
    std::array<int,3> survivors{};
    std::array<double,3> biomass{};
    int biomassRecovered=0,geneticLoss=0,geneticRecovered=0;
    double neutral=0,founderDiversity=0;
};

namespace detail {
namespace gen=geologic::gen;
namespace g=gen::detail;
using g::check;
inline constexpr int starts[]={0,192,240,256};
inline constexpr double ceiling[]={g::seedC,.08,.06},period[]={1./12,1.,6.};
inline constexpr double fraction=.2;
inline int level(int j) { return j<192 ? 0 : j<240 ? 1 : 2; }
inline double heterozygosity(double p) { return 2*p*(1-p); }

struct Line {
    g::Population s;
    std::array<g::Drift,4> clock{};
    double marker=.5;
    bool bottleneck=false,geneticLoss=false;
    void census() {
        if (s.x<=0) return;
        bottleneck|=s.x<=.1;
        geneticLoss|=bottleneck && heterozygosity(marker)<=.125;
    }
};

// For each tier, each prey contributes to two consumers exactly once each.
// The apex guilds use the local and the eastern community respectively.
inline int prey(int j,int guild,int k) {
    if (j<240) {
        const int group=(j-192)/3,local=(j-192)%3;
        return 12*group+4*((local+guild)%3)+k;
    }
    const int group=j-240,east=(group/4)*4+(group+1)%4;
    return 192+3*(guild ? east : group)+k;
}

struct Diet {
    std::array<double,4> a{},b{};
    double reserveA=0,reserveB=0;
    void divide(double request,double preference) {
        a.fill(std::min(1.,reserveA/(request*(1-preference))));
        b.fill(std::min(1.,reserveB/(request*preference)));
    }
};

inline double preference(double p) { return .1+.8*p; }
inline void validate(const Environment& e) {
    for (int i=0;i<256;++i)
        check(e.tempC[i]>=0 && e.tempC[i]<=40 && e.oxygenMgL[i]>=0 && std::isfinite(e.oxygenMgL[i])
              && e.calcifierStress[i]>=0 && e.calcifierStress[i]<=1 && e.sulfideStress[i]>=0 &&
              e.sulfideStress[i]<=1,"cascades: water or stress outside domain");
}

struct Rates { double intake=0,recruit=0; g::Traits gain{}; };
inline Rates rates(const g::Population& s,const g::Traits& p,const Diet& f,
                   const g::Exposure& x,const Environment& e,bool calcifier,bool gradients) {
    const double det=preference(p[2]),width=.8+.4*p[0];
    const double fee=.04*(p[0]+p[1]+p[2]);
    Rates r;
    for (int k=0;k<4;++k) {
        const int i=s.range[k];
        const double ration=.5*((1-det)*f.a[k]+det*f.b[k]);
        const double shortage=x.need[k]*(1-.4*p[1])-1;
        const double retention=std::exp(-.5*x.thermal2[k]/(width*width)-std::max(0.,shortage))
                               *(calcifier ? 1-.8*e.calcifierStress[i] : 1.)*(1-e.sulfideStress[i]);
        const double settled=ration*retention;
        r.intake+=ration;
        r.recruit+=settled;
        if (gradients) {
            r.gain[0]+=.4*x.thermal2[k]*settled;
            if (shortage>0) r.gain[1]+=.4*x.need[k]*settled;
            r.gain[2]+=.4*(f.b[k]-f.a[k])*retention;
        }
    }
    if (gradients) for (double& value:r.gain)
        value=(r.recruit>1e-100 ? value/r.recruit : 0.)-.04/.94;
    r.recruit*=1-fee;
    return r;
}

inline double update(Line& line,int id,int axis,double p,double gain,double size,double steps,
                     const Config& cfg) {
    const double m=1e-4*cfg.mutationScale;
    const auto change=g::deterministic(p,gain,m,steps);
    const double rate=cfg.drift ? -std::log1p(-.5/std::max(2.,size)) : 0.;
    const double elapsed=g::exposureTime(rate,steps,std::sqrt(gain*gain+4*m*m));
    // The S12 sampler has three axes. Use a separate key for the neutral marker.
    const auto key=axis==3 ? cfg.seed^0x6034a5b179d023f7ULL : cfg.seed;
    const double end=line.clock[axis].advance(change.end,elapsed,key,id,axis%3);
    check(end>=0 && end<=1,"cascades: frequency");
    if (axis==3) line.marker=end;
    else line.s.p[axis]=end;
    return change.average;
}

struct Flow { double input=0,losses=0,turnover=0,change=0; };
inline Flow advance(Line& line,int id,const g::Exposure& x,Diet diet,const Environment& e,
                    const Config& cfg,double years,bool linked) {
    auto& s=line.s;
    if (s.x==0) return {};
    const int tier=level(id);
    const double K=ceiling[tier],steps=years/s.years;
    if (linked) diet.divide(2*K*steps,.5);
    const auto selection=rates(s,{.5,.5,.5},diet,x,e,id%2==0,true);
    g::Traits mean{};
    for (int axis=0;axis<3;++axis)
        mean[axis]=update(line,id,axis,s.p[axis],selection.gain[axis],s.size*s.x,steps,cfg);
    if (linked) diet.divide(2*K*steps,preference(mean[2]));
    const auto r=rates(s,mean,diet,x,e,id%2==0,false);
    const auto t=g::turnover(s.x,r.recruit-1,steps);
    const double stockTime=t.integral*K;
    Flow out{r.intake*stockTime,(1+r.intake-r.recruit)*stockTime+K*(t.crowding+t.removed),
             stockTime,K*(t.end-s.x)};
    check(out.input>=0 && out.losses>=0 &&
          std::abs(out.input-out.losses-out.change)<1e-9*std::max(1.,out.input),"cascades: growth");
    s.x=t.end;
    if (s.x>0) update(line,id,3,line.marker,0,s.size*t.integral/steps,steps,cfg);
    line.census();
    return out;
}
} // namespace detail

// Only direct algal export enters the ocean. Consumer mortality cannot
// simultaneously feed predators and enter the water a second time.
inline Map exportRate(const Environment& e) {
    Map out{};
    for (int i=0;i<256;++i) out[i]=detail::fraction*detail::g::surplus(e.meanPAR[i]);
    return out;
}

class World {
    Config cfg_;
    geologic::gen::Environment initial_;
    std::vector<detail::Line> pop_{256},reference_{64};
    Map detritus_{};
    double minimum_=.5,organic_=0;
public:
    World(const Environment& e,Config cfg):cfg_(cfg),initial_{e.tempC,e.oxygenMgL,e.meanPAR} {
        using namespace detail;
        validate(e);
        check(cfg.mutationScale>=0 && cfg.mutationScale<=100,"cascades: mutation scale");
        const diversity::biosphere::detail::Network founders;
        constexpr double sizes[]={100.,1000.,10000.};
        for (int j=0;j<256;++j) {
            const int tier=level(j),n=tier==0 ? 12 : tier==1 ? 3 : 1;
            const int local=j-starts[tier],group=local/n;
            const int slot=local%n+(tier==0 ? 0 : tier==1 ? 12 : 15);
            const int rotated=(slot+group)%16;
            const int cell=64*(group/4)+4*(group%4)+16*(rotated/4)+rotated%4;
            const auto& f=founders.species[cell];
            const auto& p=f.phenotype;
            pop_[j].s={{p.heat,p.hypoxia,p.diet},f.range,1.,f.width,f.requirement,period[tier],sizes[j%3]};
            if (tier>0) reference_[j-192]=pop_[j];
            detritus_[j]=.3*(1-fraction)*g::surplus(e.meanPAR[j]);
        }
        minimum_=read().diversity;
    }

    Map step(const Environment& e,double years) {
        using namespace detail;
        validate(e);
        check(years>0 && years<=1e6,"cascades: duration");
        const auto exported=exportRate(e);
        const gen::Environment water{e.tempC,e.oxygenMgL,e.meanPAR};
        // Every cell is reserved against all four-patch primary consumers.
        // Reserving each guild's maximum possible diet share also bounds
        // demand when a population changes preference within the interval.
        Map reserve{},basal{},detrital{},turnover{};
        for (int j=0;j<192;++j) if (pop_[j].s.x>0)
            for (int i:pop_[j].s.range) reserve[i]+=.9*2*ceiling[0]/(4*period[0]);
        double available=0;
        for (int i=0;i<256;++i) {
            const double gross=exported[i]/fraction;
            const double net=gross-exported[i];
            const double delta=(.3*net-detritus_[i])*(-std::expm1(-years));
            const double release=.3*net-delta/years;
            detritus_[i]+=delta;
            const double balance=gross-exported[i]-.7*net-release-delta/years;
            check(detritus_[i]>=0 && release>=-1e-10 && std::abs(balance)<1e-9,"cascades: export");
            organic_+=exported[i]*years;
            available+=.1*(.7*net+release)*years;
            if (reserve[i]>0) {
                basal[i]=std::min(1.,.07*net/reserve[i]);
                detrital[i]=std::clamp(.1*release/reserve[i],0.,1.);
            }
        }
        double input=0,losses=0,change=0;
        for (int tier=0;tier<3;++tier) {
            double intake=0,removed=0;
            for (int j=starts[tier];j<starts[tier+1];++j) {
                const auto& s=pop_[j].s;
                const auto x=g::exposure(s,initial_,water);
                Diet diet;
                const bool linked=tier>0 && cfg_.cascades;
                if (tier==0) {
                    for (int k=0;k<4;++k) {
                        diet.a[k]=basal[s.range[k]];
                        diet.b[k]=detrital[s.range[k]];
                    }
                } else {
                    diet.a.fill(1);
                    diet.b.fill(1);
                    if (linked) {
                        advance(reference_[j-192],j,x,diet,e,cfg_,years,false);
                        for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                            diet.reserveA+=.05*turnover[prey(j,0,k)];
                            diet.reserveB+=.05*turnover[prey(j,1,k)];
                        }
                    }
                }
                const auto f=advance(pop_[j],j,x,diet,e,cfg_,years,linked);
                turnover[j]=f.turnover;
                removed+=f.turnover;
                change+=f.change;
                losses+=f.losses;
                intake+=f.input;
            }
            if (tier==0 || !cfg_.cascades) input+=intake;
            else losses-=intake;
            if (tier==0 || cfg_.cascades)
                check(intake<=available+1e-8,"cascades: repeated food allocation");
            available=.1*removed;
        }
        check(losses>=0 && std::abs(input-losses-change)<1e-8*std::max(1.,input),
              "cascades: linked food budget");
        minimum_=std::min(minimum_,read().diversity);
        return exported;
    }

    Result read() const {
        using namespace detail;
        Result r;
        r.organicC=organic_;
        r.minDiversity=minimum_;
        for (int j=0;j<256;++j) {
            const auto& a=pop_[j];
            r.bottlenecks+=a.bottleneck;
            r.geneticLoss+=a.geneticLoss;
            if (a.s.x==0) {
                if (j>=192 && cfg_.cascades && reference_[j-192].s.x>0) ++r.secondary;
                else ++r.primary;
                continue;
            }
            const int tier=level(j);
            ++r.alive;
            ++r.survivors[tier];
            const double carbon=a.s.x*ceiling[tier];
            r.biomass[tier]+=carbon;
            r.biomassC+=carbon;
            for (double p:a.s.p) r.diversity+=heterozygosity(p);
            const double h=heterozygosity(a.marker);
            r.neutral+=h;
            r.biomassRecovered+=a.bottleneck && a.s.x>=.8;
            r.geneticRecovered+=a.geneticLoss && h>=.4;
        }
        r.founderDiversity=r.neutral/256;
        if (r.alive) {
            r.neutral/=r.alive;
            r.diversity/=3*r.alive;
        }
        return r;
    }
};

inline void verify() {
    using namespace detail;
    std::array<int,240> uses{};
    for (int j=192;j<256;++j)
        for (int a=0;a<2;++a) for (int k=0;k<(j<240 ? 4 : 3);++k) {
            const int i=prey(j,a,k);
            check(i>=0 && i<240 && level(i)+1==level(j),"cascades: trophic link");
            ++uses[i];
        }
    for (int n:uses) check(n==2,"cascades: unequal prey split");
    Environment light;
    light.tempC.fill(15);
    light.oxygenMgL.fill(8);
    light.meanPAR.fill(3e20);
    auto dark=light;
    dark.meanPAR.fill(0);
    World empty(dark,{}),protectedPredators(dark,{false});
    empty.step(dark,1000);
    protectedPredators.step(dark,1000);
    const auto a=empty.read(),b=protectedPredators.read();
    check(a.primary==192 && a.secondary==64 && a.alive==0 && a.organicC==0 &&
          b.alive==64 && b.secondary==0 && b.primary==192,"cascades: food attribution");
    empty.step(light,1000);
    const auto gone=empty.read();
    check(gone.alive==0 && gone.biomassC==0 && gone.neutral==0 &&
          gone.founderDiversity==0,"cascades: resurrection");

    // Brief loss of all light after detrital stock has equilibrated.
    // Restoring supply can raise biomass while more predators disappear.
    auto shock=[&](int blocks) {
        World w(light,{});
        for (int i=0;i<blocks;++i) w.step(dark,3.5/blocks);
        const auto trough=w.read();
        for (int i=0;i<blocks;++i) w.step(light,20./blocks);
        const auto end=w.read();
        check(trough.bottlenecks>0 && end.biomassRecovered>0 && end.secondary>0 &&
              end.biomassC>trough.biomassC && end.alive<trough.alive &&
              end.primary+end.secondary+end.alive==256 && end.neutral<.5 &&
              std::abs(end.organicC-20*256*exportRate(light)[0])<1e-6,
              "cascades: irreversible lineage loss and biomass rebound");
        return end;
    };
    const auto coarse=shock(24),again=shock(24),fine=shock(48);
    check(coarse.biomassC==again.biomassC && coarse.neutral==again.neutral &&
          coarse.alive==again.alive && std::abs(coarse.alive-fine.alive)/256.<.05,
          "cascades: replay or resolution");

    // Separate actual fixation in a small population from later
    // mutation-driven recovery after its effective size rebounds.
    int fixed=0;
    for (int seed=1;seed<=256;++seed) {
        Line l;
        Config cfg;
        cfg.seed=seed;
        cfg.mutationScale=0;
        update(l,0,3,l.marker,0,5,100,cfg);
        if (heterozygosity(l.marker)>0) continue;
        ++fixed;
        l.s.x=.05;
        l.census();
        check(l.bottleneck && l.geneticLoss,"cascades: missing loss history");
        cfg.drift=false;
        l.s.x=.9;
        update(l,0,3,l.marker,0,10000,1e5,cfg);
        check(heterozygosity(l.marker)==0,"cascades: lost variant reappeared without mutation");
        cfg.mutationScale=1;
        update(l,0,3,l.marker,0,10000,1e5,cfg);
        check(heterozygosity(l.marker)>.4,"cascades: marker recovery");
    }
    check(fixed>200,"cascades: weak bottleneck check");
}
} // namespace crises::web

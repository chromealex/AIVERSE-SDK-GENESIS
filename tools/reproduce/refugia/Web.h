#pragma once
// GPU-TWIN: exempt — optional offline ecological reference.
// S14 paired S13 habitats. See docs/refugia-web.md.
#include "../crises/Cascades.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace refugia::web {
using Grid=std::array<double,256>;
using Layer=crises::web::Environment;
struct Environment { std::array<Layer,2> layers{}; Grid refuge{}; };
struct Config { bool switching=true,migration=true; std::uint64_t seed=1; };
struct Result {
    int alive=0,occupied=0,links=0,recolonizations=0,established=0,transient=0,restoredLinks=0,switches=0;
    double biomassC=0,movedC=0,settledC=0,lostC=0,organicC=0;
    std::array<int,3> survivors{};
    std::array<int,2> local{},activeLinks{};
    std::array<std::array<int,16>,3> latitude{};
    std::array<double,3> biomass{};
    std::array<int,2> localTop{};
};
inline Grid exportRate(const Environment& e) { return crises::web::exportRate(e.layers[0]); }

namespace detail {
namespace old=crises::web::detail;
namespace g=geologic::gen::detail;
using old::check;
constexpr double persistence=10;

inline Layer contact(const Environment& e) {
    Layer r=e.layers[0];
    const auto& d=e.layers[1];
    for (int i=0;i<256;++i) {
        const double f=e.refuge[i];
        check(f>=0 && f<=1,"refugia: invalid access");
        const auto blend=[f](double a,double b) { return a+f*(b-a); };
        r.tempC[i]=blend(r.tempC[i],d.tempC[i]);
        r.oxygenMgL[i]=blend(r.oxygenMgL[i],d.oxygenMgL[i]);
        r.calcifierStress[i]=blend(r.calcifierStress[i],d.calcifierStress[i]);
        r.sulfideStress[i]=blend(r.sulfideStress[i],d.sulfideStress[i]);
    }
    return r;
}

// Preserve the S13 mapping from consumer ID to home cell.
inline int anchor(int id) {
    const int tier=old::level(id),n=tier==0 ? 12 : tier==1 ? 3 : 1;
    const int local=id-old::starts[tier],group=local/n;
    const int slot=local%n+(tier==0 ? 0 : tier==1 ? 12 : 15);
    const int rotated=(slot+group)%16;
    return 64*(group/4)+4*(group%4)+16*(rotated/4)+rotated%4;
}

// Reserve each inherited ration first. Substitute only unused prey supply.
// Returns the gross substitute draw, including the 10% handling charge.
inline double allocate(old::Diet& diet,double total,double preference,bool switching) {
    const double needA=total*(1-preference),needB=total*preference;
    const double a=std::min(diet.reserveA,needA),b=std::min(diet.reserveB,needB);
    const double fromB=switching ? std::min(diet.reserveB-b,(needA-a)/.9) : 0.;
    const double fromA=switching ? std::min(diet.reserveA-a,(needB-b)/.9) : 0.;
    check(a+fromA<=diet.reserveA+1e-10 && b+fromB<=diet.reserveB+1e-10,
          "refugia: prey reused");
    diet.a.fill(std::min(1.,(a+.9*fromB)/needA));
    diet.b.fill(std::min(1.,(b+.9*fromA)/needB));
    return fromA+fromB;
}

struct Site {
    g::Exposure x{};
    old::Diet diet{};
};
struct Link {
    bool active=true,interrupted=false;
    double age=0;
    void observe(bool feeding,double years) {
        if (!feeding) interrupted=true;
        age=feeding && active ? age+years : 0.;
        active=feeding;
    }
    bool restored() const { return active && interrupted && age>=persistence; }
};
struct Colony {
    old::Line line;
    double age=-1; // original population or empty
    void observe(double years,Result& ledger) {
        if (age<0) return;
        if (line.s.x>0) age+=years;
        else {
            ledger.transient+=age<persistence;
            age=-1;
        }
    }
};

// Stocks are fractions of equal local ceilings, each half the S13 ceiling.
// Emigration and arrival use the same donor frequencies and different masses.
inline void move(Colony& source,Colony& target,double fraction,double ceiling,bool suitable,Result& ledger) {
    auto& a=source.line.s;
    auto& b=target.line.s;
    if (a.x<=b.x || a.x<=g::floorFraction) return;
    const double removed=std::min(fraction*(a.x-b.x),a.x-g::floorFraction);
    const double received=.9*removed;
    if (received<=0 || (b.x==0 && (!suitable || received<g::floorFraction))) return;
    const double before=a.x+b.x;
    const auto blend=[&](double x,double y) { return (x*received+y*b.x)/(received+b.x); };
    for (int k=0;k<3;++k) b.p[k]=blend(a.p[k],b.p[k]);
    target.line.marker=blend(source.line.marker,target.line.marker);
    if (b.x==0) { ++ledger.recolonizations; target.age=0; }
    a.x-=removed;
    b.x+=received;
    ledger.movedC+=ceiling*removed;
    ledger.settledC+=ceiling*received;
    ledger.lostC+=ceiling*(removed-received);
    check(a.x>0 && b.x>0 && b.x<=1+1e-12 && std::abs(before-a.x-b.x-removed+received)<1e-12,
          "refugia: migration balance");
}

struct Habitat {
    std::vector<Colony> colonies;
    std::vector<Site> sites;
    std::array<Link,480> links{};
    geologic::gen::Environment initial;
    Grid storage{};
    crises::web::Config config{};

    Habitat(const Layer& e,std::uint64_t seed):colonies(256),sites(256),
        initial{e.tempC,e.oxygenMgL,e.meanPAR} {
        old::validate(e);
        config.seed=seed;
        const diversity::biosphere::detail::Network founders;
        constexpr double sizes[]={50,500,5000};
        for (int j=0;j<256;++j) {
            const auto& f=founders.species[anchor(j)];
            const auto& p=f.phenotype;
            colonies[j].line.s={{p.heat,p.hypoxia,p.diet},f.range,1.,f.width,f.requirement,
                                old::period[old::level(j)],sizes[j%3]};
            storage[j]=.3*(1-old::fraction)*g::surplus(e.meanPAR[j]);
        }
    }

    bool suitable(const Colony& donor,int j,const Layer& e,double years,bool switching) const {
        const auto& c=colonies[j].line.s;
        if (c.x>0) return true;
        const auto& p=donor.line.s.p;
        auto diet=sites[j].diet;
        const int tier=old::level(j);
        if (tier>0) allocate(diet,2*old::ceiling[tier]*years/c.years,old::preference(p[2]),switching);
        return old::rates(c,p,diet,sites[j].x,e,j%2==0,false).recruit>1.;
    }

    // S13 selection gradient and turnover, now with diet substitution at
    // both the reference and the realized preference. Charge handling
    // losses separately so the source budget sees the gross prey draw.
    old::Flow feed(int id,const Layer& e,double years,bool switching,Result& ledger) {
        auto& line=colonies[id].line;
        auto& s=line.s;
        const auto& site=sites[id];
        const int tier=old::level(id);
        if (tier==0 || !switching)
            return old::advance(line,id,site.x,site.diet,e,config,years,tier>0);
        if (s.x==0) return {};
        const double K=old::ceiling[tier],steps=years/s.years;
        auto diet=site.diet;
        allocate(diet,2*K*steps,.5,true);
        const auto gradient=old::rates(s,{.5,.5,.5},diet,site.x,e,id%2==0,true).gain;
        g::Traits mean{};
        for (int k=0;k<3;++k)
            mean[k]=old::update(line,id,k,s.p[k],gradient[k],s.size*s.x,steps,config);
        const double extra=allocate(diet,2*K*steps,old::preference(mean[2]),true);
        const auto r=old::rates(s,mean,diet,site.x,e,id%2==0,false);
        const auto t=g::turnover(s.x,r.recruit-1,steps);
        const double charge=.1*extra*t.integral/steps,integral=K*t.integral;
        ledger.switches+=extra>1e-12*K*steps && t.integral>0;
        old::Flow flow{r.intake*integral+charge,(1+r.intake-r.recruit)*integral+charge+
                       K*(t.crowding+t.removed),integral,K*(t.end-s.x)};
        s.x=t.end;
        if (s.x>0) old::update(line,id,3,line.marker,0,s.size*t.integral/steps,steps,config);
        return flow;
    }

    void advance(const Layer& e,const Grid& exported,double years,bool switching,Result& ledger) {
        old::validate(e);
        const geologic::gen::Environment env{e.tempC,e.oxygenMgL,e.meanPAR};
        Grid reserve{},plants{},detritus{},turnover{};
        constexpr double share=.9*2*old::ceiling[0]/(4*old::period[0]);
        for (int j=0;j<192;++j) if (colonies[j].line.s.x>0)
            for (int i:colonies[j].line.s.range) reserve[i]+=share;
        // Internal stock and flow units are twice physical grams throughout
        // each habitat. The identical virtual ration splits the surface flux.
        double available=0;
        for (int i=0;i<256;++i) {
            const double supply=exported[i]*(1/old::fraction-1);
            const double change=(.3*supply-storage[i])*(-std::expm1(-years));
            storage[i]+=change;
            const double release=.3*supply-change/years;
            check(storage[i]>=0 && release>=-1e-10,"refugia: negative detritus");
            const double cap=std::max(share,reserve[i]);
            plants[i]=std::min(1.,.07*supply/cap);
            detritus[i]=std::clamp(.1*release/cap,0.,1.);
            available+=.1*(.7*supply+release)*years;
        }
        int index=0;
        double input=0,loss=0,delta=0;
        for (int tier=0;tier<3;++tier) {
            double removed=0,intake=0;
            for (int j=old::starts[tier];j<old::starts[tier+1];++j) {
                auto& site=sites[j];
                const auto& s=colonies[j].line.s;
                site.x=g::exposure(s,initial,env);
                auto& diet=site.diet;
                diet={};
                if (tier==0) for (int k=0;k<4;++k) {
                    diet.a[k]=plants[s.range[k]];
                    diet.b[k]=detritus[s.range[k]];
                } else for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                    diet.reserveA+=.05*turnover[old::prey(j,0,k)];
                    diet.reserveB+=.05*turnover[old::prey(j,1,k)];
                }
                const auto flow=feed(j,e,years,switching,ledger);
                colonies[j].observe(years,ledger);
                turnover[j]=flow.turnover;
                removed+=flow.turnover;
                intake+=flow.input;
                loss+=flow.losses;
                delta+=flow.change;
                if (tier>0) for (int guild=0;guild<2;++guild) for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                    const int source=old::prey(j,guild,k);
                    const bool feeding=s.x>0 && colonies[source].line.s.x>0 && turnover[source]>0;
                    links[index++].observe(feeding,years);
                }
            }
            check(intake<=available+1e-8,"refugia: food cap");
            if (tier==0) input+=intake;
            else loss-=intake;
            available=.1*removed;
        }
        check(index==480 && loss>=0 && std::abs(input-loss-delta)<1e-8*std::max(1.,input),
              "refugia: network budget");
    }
};
} // namespace detail

class World {
    Config cfg_;
    Grid mask_;
    std::array<detail::Habitat,2> patch_;
    Result ledger_{};
public:
    World(const Environment& e,Config cfg):cfg_(cfg),mask_(e.refuge),
        patch_{{{e.layers[0],cfg.seed},{detail::contact(e),cfg.seed^0x7d3e48bc39d14e21ULL}}} {}

    Grid step(const Environment& e,double years) { return step(e,years,years); }

    // Fixed-calendar diagnostic: zero skips an inserted midpoint. On the
    // next scheduled date only migration uses the whole elapsed interval.
    Grid step(const Environment& e,double years,double movementYears) {
        using namespace detail;
        check(years>0 && years<=1e6 && movementYears>=0 && movementYears<=1e6 &&
              e.refuge==mask_,"refugia: invalid duration or changed access");
        const auto food=exportRate(e);
        const auto shelter=contact(e);
        ledger_.switches=0;
        patch_[0].advance(e.layers[0],food,years,cfg_.switching,ledger_);
        patch_[1].advance(shelter,food,years,cfg_.switching,ledger_);
        const double fraction=-.5*std::expm1(-.2*movementYears);
        for (int j=0;j<256;++j) {
            ledger_.organicC+=food[j]*years;
            if (!cfg_.migration || movementYears==0) continue;
            const int d=patch_[0].colonies[j].line.s.x>=patch_[1].colonies[j].line.s.x ? 0 : 1;
            auto& donor=patch_[d].colonies[j];
            auto& target=patch_[1-d].colonies[j];
            if (donor.line.s.x==0) continue;
            const bool suitable=patch_[1-d].suitable(donor,j,d==0 ? shelter : e.layers[0],years,cfg_.switching);
            move(donor,target,fraction,.5*old::ceiling[old::level(j)],suitable,ledger_);
        }
        check(std::abs(ledger_.movedC-ledger_.settledC-ledger_.lostC)<1e-10*std::max(1.,ledger_.movedC),
              "refugia: migration budget");
        return food;
    }

    Result read() const {
        using namespace detail;
        Result r=ledger_;
        for (int j=0;j<256;++j) {
            const int tier=old::level(j);
            bool live=false;
            for (int h=0;h<2;++h) {
                const auto& c=patch_[h].colonies[j];
                if (c.line.s.x<=0) continue;
                live=true;
                ++r.local[h];
                r.established+=c.age>=persistence;
                r.localTop[h]+=tier==2;
                r.biomass[tier]+=.5*old::ceiling[tier]*c.line.s.x;
            }
            if (live) {
                ++r.alive;
                ++r.survivors[tier];
                ++r.latitude[tier][anchor(j)/16];
            }
        }
        for (int h=0;h<2;++h) for (const auto& link:patch_[h].links) {
            r.activeLinks[h]+=link.active;
            r.restoredLinks+=link.restored();
        }
        r.links=r.activeLinks[0]+r.activeLinks[1];
        r.occupied=r.local[0]+r.local[1];
        for (double b:r.biomass) r.biomassC+=b;
        return r;
    }
};

inline void verify() {
    using namespace detail;
    // The flexible predator can use a spare half-ration. It pays the
    // handling cost even when the substitutes are abundant.
    old::Diet rigid;
    rigid.reserveA=0;
    rigid.reserveB=1;
    auto flexible=rigid;
    const auto fixedDraw=allocate(rigid,1,.5,false),extra=allocate(flexible,1,.5,true);
    check(fixedDraw==0 && rigid.a[0]==0 && rigid.b[0]==1 && extra==.5 &&
          std::abs(flexible.a[0]-.9)<1e-12 && flexible.b[0]==1,"refugia: diet substitution");

    Colony donor,recipient;
    Result ledger;
    donor.line.s.p={.8,.4,.7};
    donor.line.marker=.1;
    recipient.line.s.x=0;
    move(donor,recipient,.0001,.5,true,ledger);
    move(donor,recipient,.25,.5,false,ledger);
    check(donor.line.s.x==1 && recipient.line.s.x==0 && ledger.movedC==0,
          "refugia: invalid settlement");
    move(donor,recipient,.25,.5,true,ledger);
    check(donor.line.s.x==.75 && recipient.line.s.x==.225 &&
          std::abs(recipient.line.marker-.1)<1e-12 && ledger.recolonizations==1 &&
          std::abs(ledger.lostC-.0125)<1e-12,"refugia: founder or charge");
    recipient.line.marker=.8;
    const double before=.75*.1+.225*.8;
    move(donor,recipient,.25,.5,true,ledger);
    const double after=donor.line.s.x*donor.line.marker+recipient.line.s.x*recipient.line.marker;
    check(std::abs(before-after-(.75-.225)*.25*.1*.1)<1e-12,"refugia: mixture");
    recipient.observe(4,ledger);
    recipient.line.s.x=0;
    recipient.observe(2,ledger);
    check(ledger.transient==1 && recipient.age<0,"refugia: transient colony");
    Link link;
    link.observe(false,1);
    link.observe(true,100);
    check(!link.restored(),"refugia: unobserved persistence");
    link.observe(true,10);
    check(link.restored(),"refugia: link duration");
    link.observe(false,1);
    check(!link.restored(),"refugia: loss after recovery");

    Environment initial;
    initial.refuge.fill(1);
    for (auto& h:initial.layers) {
        h.tempC.fill(15);
        h.oxygenMgL.fill(8);
    }
    initial.layers[0].meanPAR.fill(3e20);
    const auto start=World(initial,{}).read();
    check(start.alive==256 && start.occupied==512 && start.links==960 &&
          std::abs(start.biomassC-14.4)<1e-10,"refugia: duplicated biomass");
    World baseline(initial,{});
    baseline.step(initial,1e6);
    check(baseline.read().alive==256 && baseline.read().localTop[1]>0,
          "refugia: uniform food-rich background");

    // A single, unbroken year of complete surface reproductive failure
    // isolates the subsequent recolonization clock from within-pulse rescue.
    auto shock=initial;
    shock.layers[0].sulfideStress.fill(1);
    auto experiment=[&](Config cfg,int n) {
        World w(initial,cfg);
        w.step(shock,1.);
        const auto dip=w.read();
        check(dip.alive==256 && dip.occupied<512 && dip.links<960,"refugia: lost local web");
        for (int i=0;i<2*n;++i) w.step(initial,1./n);
        auto early=w.read();
        check(early.established==0 && early.restoredLinks==0,"refugia: premature recovery");
        for (int i=0;i<18*n;++i) w.step(initial,1./n);
        const auto r=w.read();
        check(r.alive<=dip.alive && r.alive<=r.occupied &&
              std::abs(r.organicC-21*256*exportRate(initial)[0])<1e-5,
              "refugia: export or resurrection");
        return r;
    };
    const auto a=experiment({},24),b=experiment({},24),c=experiment({},48);
    const auto isolated=experiment({true,false},24),fixed=experiment({false,true},24);
    check(a.established>0 && a.restoredLinks>0 && a.occupied>isolated.occupied &&
          a.biomassC==b.biomassC && a.lostC==b.lostC && a.alive==c.alive &&
          std::abs(c.biomassC-a.biomassC)<.01 && std::abs(a.lostC-.1*a.movedC)<1e-10,
          "refugia: recolonization or replay");
    check(isolated.recolonizations==0 && isolated.movedC==0 && isolated.established==0 &&
          fixed.switches==0 && a.switches>0 && a.biomassC>fixed.biomassC,"refugia: control leakage");
    World scheduled(initial,{}),reference(initial,{true,false});
    scheduled.step(shock,1.,0.);
    reference.step(shock,1.);
    check(scheduled.read().movedC==0 && scheduled.read().occupied==reference.read().occupied,
          "refugia: unscheduled migration");
    scheduled.step(initial,1.,2.);
    check(scheduled.read().movedC>0 && scheduled.read().recolonizations>0 &&
          scheduled.read().established==0,"refugia: movement calendar");
    auto closed=shock;
    closed.refuge.fill(0);
    World empty(closed,{});
    empty.step(closed,100);
    closed.layers[0].sulfideStress.fill(0);
    empty.step(closed,100);
    const auto gone=empty.read();
    check(gone.alive==0 && gone.biomassC==0 && gone.recolonizations==0 && gone.links==0,
          "refugia: restored globally absent species");
}
} // namespace refugia::web

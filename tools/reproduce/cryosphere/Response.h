#pragma once
// GPU-TWIN: exempt — optional offline ecological experiment.
// S15. The live stock includes its fuel reserve. See docs/cryosphere-response.md.
#include "../refugia/Web.h"

namespace cryosphere::web {
using Grid=refugia::web::Grid;
using Layer=refugia::web::Layer;
struct Environment { std::array<Layer,2> layers{}; Grid refuge{},exportC{}; };
struct Config {
    bool thermoregulation=true,dormancy=true,migration=true;
    std::uint64_t seed=1;
};
struct Result : refugia::web::Result {
    double thermalC=0,thermalO2=0,restingC=0,reserveC=0,maintenanceC=0;
    double respirationC=0,oxygenRequestO2=0,reserveLossC=0;
    int dormant=0,hibernating=0,arrested=0,banked=0,awakenings=0,restDeaths=0,activeSpecies=0;
};
inline Grid exportRate(const Environment& e) {
    for (double f:e.exportC)
        if (!(f>=0 && std::isfinite(f))) throw std::invalid_argument("response: invalid export");
    return e.exportC;
}

namespace detail {
namespace r=refugia::web::detail;
namespace old=crises::web::detail;
namespace g=geologic::gen::detail;
using old::check;
inline constexpr double o2PerC=32./12;
enum Mode { active,winter,arrest,bank };
struct State {
    r::Colony colony;
    r::Site site;
    Mode mode=active;
    double reserve=.1,entry=0,acclimation=0;
    double needed=0,paid=0;
    bool feeding() const { return mode==active && colony.line.s.x>0; }
};

inline void validate(const Layer& e) {
    for (int i=0;i<256;++i)
        check(e.tempC[i]>=-3 && e.tempC[i]<=40 && e.oxygenMgL[i]>=0 &&
              std::isfinite(e.oxygenMgL[i]) && e.calcifierStress[i]>=0 && e.calcifierStress[i]<=1 &&
              e.sulfideStress[i]>=0 && e.sulfideStress[i]<=1,"response: invalid water");
}

// Dormant bodies neither feed nor reproduce. Charge ongoing demand against
// the surviving fraction of the entry stock, so splitting a step does not
// reset the burn rate. All local x and reserve quantities are fractions of K.
inline void rest(State& a,int id,double food,double oxygen,double delta,double years,Result& out) {
    auto& x=a.colony.line.s.x;
    if (x==0) return;
    const double K=.5*old::ceiling[old::level(id)],before=a.reserve;
    const bool waking=a.mode!=active && food>=.25 && oxygen>=2 &&
                      (a.mode!=winter || delta>=-3);
    double burn=0;
    if (waking) {
        burn=std::min(.01*x,a.reserve);
        if (a.reserve<.01*x) x=0;
        else { x-=burn; a.reserve-=burn; }
    } else {
        if (a.mode==active) {
            if (id<192 && (food<.1 || oxygen<1)) a.mode=id%3==0 ? bank : id%3==1 ? arrest : active;
            if (id>=192 && food<.1 && delta<=-6) a.mode=winter;
            if (a.mode==active) return;
            const double retained=a.mode==bank ? .3 : a.mode==arrest ? .5 : 1.;
            x*=retained;
            a.reserve*=retained;
            a.entry=x;
        }
        const double upkeep=a.mode==bank ? .0005 : a.mode==arrest ? .01 : .05;
        const double hazard=a.mode==bank ? .01 : a.mode==arrest ? .05 : .10;
        const double duration=a.reserve/(upkeep*a.entry);
        const double time=std::min(years,duration),survival=std::exp(-hazard*time);
        burn=upkeep*a.entry*(-std::expm1(-hazard*time))/hazard;
        // At the nominal exhaustion date repeated subtractions can leave
        // a few ulps of fuel. Compare times to about three milliseconds.
        x=years+1e-10>=duration ? 0. : (x-upkeep*a.entry*time)*survival;
        a.reserve=(a.reserve-upkeep*a.entry*time)*survival;
        a.entry*=survival;
    }
    if (x<g::floorFraction) {
        x=a.reserve=0;
        a.mode=active;
        ++out.restDeaths;
    } else if (waking) {
        ++out.awakenings;
        a.mode=active;
    }
    out.maintenanceC+=burn*K;
    out.reserveLossC+=(before-a.reserve)*K;
    out.respirationC=out.maintenanceC+out.thermalC;
}

inline double exchange(double years) {
    // d(Bhigh-Blow)/dt=-(1+.9)*.1*(Bhigh-Blow), with 10% transit loss.
    return -std::expm1(-.19*years)/1.9;
}
inline void transfer(State& a,State& b,double years,double K,bool suitable,Result& ledger) {
    if (!a.feeding() || b.mode!=active) return;
    const double x=a.colony.line.s.x,y=b.colony.line.s.x;
    r::move(a.colony,b.colony,exchange(years),K,suitable,ledger);
    const double removed=x-a.colony.line.s.x,received=b.colony.line.s.x-y;
    const double ratio=a.reserve/x;
    a.reserve-=ratio*removed;
    b.reserve+=ratio*received;
    ledger.reserveLossC+=K*ratio*(removed-received);
}

struct Habitat {
    std::vector<State> rows{256};
    std::array<r::Link,480> links{};
    Grid baseline{},supply{},debris{};
    crises::web::Config evolution{};

    Habitat(const Layer& e,const Grid& initial,std::uint64_t seed):baseline(e.tempC),supply(initial) {
        validate(e);
        evolution.seed=seed;
        const diversity::biosphere::detail::Network founders;
        constexpr double sizes[]={50,500,5000};
        for (int i=0;i<256;++i) {
            const auto& f=founders.species[r::anchor(i)];
            const auto& p=f.phenotype;
            rows[i].colony.line.s={{p.heat,p.hypoxia,p.diet},f.range,1.,f.width,f.requirement,
                                   old::period[old::level(i)],sizes[i%3]};
            debris[i]=.3*(1/old::fraction-1)*initial[i];
        }
    }

    void prepare(int id,const Layer& e,const Grid& available,double years,Config cfg,Result& out) {
        auto& a=rows[id];
        const auto& s=a.colony.line.s;
        double delta=0,oxygen=0,now=0,start=0;
        for (int i:s.range) {
            delta+=(e.tempC[i]-baseline[i])/4;
            oxygen+=e.oxygenMgL[i]/4;
            now+=available[i];
            start+=supply[i];
        }
        if (cfg.dormancy) rest(a,id,start>0 ? now/start : (now>0 ? 1. : 0.),oxygen,delta,years,out);
        // Bounded reversible acclimation changes thermal performance but
        // does not change the actual water or the organism's metabolic Q10.
        const bool regulate=cfg.thermoregulation && a.feeding();
        const double target=regulate ? std::clamp(.25*delta,-2.,2.) : 0.;
        const double change=target-a.acclimation;
        const double mean=target+change*std::expm1(-years)/years;
        a.acclimation-=change*std::expm1(-years);
        const double cap=id<192 ? 0. : id<240 ? 1. : 3.;
        const double want=regulate ? std::min(cap,std::max(0.,-delta)) : 0.;
        const double added=want*oxygen/(oxygen+2.);
        const double accl=regulate ? mean : 0.;
        a.needed=.02*std::abs(accl)+.05*want;
        a.paid=.02*std::abs(accl)+.05*added;
        a.site.diet={};
        for (int k=0;k<4;++k) {
            const int i=s.range[k];
            const double body=e.tempC[i]-baseline[i]+added,z=(body-accl)/s.width;
            a.site.x.thermal2[k]=z*z;
            a.site.x.need[k]=s.oxygen*std::exp2(body/10)*(1+a.paid)/std::max(1e-10,e.oxygenMgL[i]);
        }
    }

    // Use S13 food and selection and S14 switching. Pay the thermal
    // charge before evaluating the S12 logistic stock integral.
    old::Flow feed(int id,const Layer& e,double years,Result& ledger) {
        auto& a=rows[id];
        if (!a.feeding()) return {};
        auto& line=a.colony.line;
        auto& s=line.s;
        const int tier=old::level(id);
        const double K=old::ceiling[tier],steps=years/s.years;
        auto diet=a.site.diet;
        if (tier) r::allocate(diet,2*K*steps,.5,true);
        const auto gain=old::rates(s,{.5,.5,.5},diet,a.site.x,e,id%2==0,true).gain;
        g::Traits mean{};
        for (int k=0;k<3;++k)
            mean[k]=old::update(line,id,k,s.p[k],gain[k],s.size*s.x,steps,evolution);
        const double extra=tier ? r::allocate(diet,2*K*steps,old::preference(mean[2]),true) : 0.;
        const auto rates=old::rates(s,mean,diet,a.site.x,e,id%2==0,false);
        const double recruit=rates.recruit*(1-a.paid);
        const auto t=g::turnover(s.x,recruit-1,steps);
        const double charge=.1*extra*t.integral/steps,integral=K*t.integral;
        ledger.switches+=extra>1e-12*K*steps && t.integral>0;
        const double gross=.5*rates.recruit*integral;
        ledger.thermalC+=a.paid*gross;
        ledger.thermalO2=ledger.thermalC*o2PerC;
        ledger.oxygenRequestO2+=a.needed*gross*o2PerC;
        ledger.respirationC=ledger.maintenanceC+ledger.thermalC;
        old::Flow flow{rates.intake*integral+charge,(1+rates.intake-recruit)*integral+charge+
                       K*(t.crowding+t.removed),integral,K*(t.end-s.x)};
        // Fuel is a subset of the live stock. A tenth of newly retained
        // biomass replenishes fuel, capped at a tenth of the current stock.
        const double next=std::min(.1*t.end,a.reserve+.1*recruit*t.integral);
        ledger.reserveLossC+=.5*K*std::max(0.,a.reserve-next);
        a.reserve=next;
        s.x=t.end;
        if (s.x>0) old::update(line,id,3,line.marker,0,s.size*t.integral/steps,steps,evolution);
        return flow;
    }

    bool suitable(const State& donor,int j,const Layer& e,double years) const {
        const auto& a=rows[j];
        if (a.mode!=active) return false;
        if (a.feeding()) return true;
        const auto& s=a.colony.line.s;
        const auto& p=donor.colony.line.s.p;
        auto diet=a.site.diet;
        const int tier=old::level(j);
        if (tier) r::allocate(diet,2*old::ceiling[tier]*years/s.years,old::preference(p[2]),true);
        return old::rates(s,p,diet,a.site.x,e,j%2==0,false).recruit*(1-a.paid)>1.;
    }

    void advance(const Layer& e,const Grid& exported,double years,Config cfg,Result& ledger) {
        validate(e);
        Grid reserve{},plants{},detritus{},turnover{};
        constexpr double share=.9*2*old::ceiling[0]/(4*old::period[0]);
        for (int i=0;i<256;++i) {
            prepare(i,e,exported,years,cfg,ledger);
            if (i<192 && rows[i].feeding())
                for (int k:rows[i].colony.line.s.range) reserve[k]+=share;
        }
        double available=0;
        for (int i=0;i<256;++i) {
            const double net=exported[i]*(1/old::fraction-1);
            const double change=(.3*net-debris[i])*(-std::expm1(-years));
            debris[i]+=change;
            const double release=.3*net-change/years;
            check(debris[i]>=0 && release>=-1e-10,"response: negative detritus");
            const double cap=std::max(share,reserve[i]);
            plants[i]=std::min(1.,.07*net/cap);
            detritus[i]=std::clamp(.1*release/cap,0.,1.);
            available+=.1*(.7*net+release)*years;
        }
        int index=0;
        double input=0,loss=0,delta=0;
        for (int tier=0;tier<3;++tier) {
            double removed=0,intake=0;
            for (int j=old::starts[tier];j<old::starts[tier+1];++j) {
                auto& a=rows[j];
                auto& diet=a.site.diet;
                if (tier==0) for (int k=0;k<4;++k) {
                    const int i=a.colony.line.s.range[k];
                    diet.a[k]=plants[i];
                    diet.b[k]=detritus[i];
                } else for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                    diet.reserveA+=.05*turnover[old::prey(j,0,k)];
                    diet.reserveB+=.05*turnover[old::prey(j,1,k)];
                }
                const auto f=feed(j,e,years,ledger);
                a.colony.observe(years,ledger);
                turnover[j]=f.turnover;
                removed+=f.turnover;
                intake+=f.input;
                loss+=f.losses;
                delta+=f.change;
                if (tier>0) for (int guild=0;guild<2;++guild) for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                    const int source=old::prey(j,guild,k);
                    links[index++].observe(a.feeding() && rows[source].feeding() && turnover[source]>0,years);
                }
            }
            check(intake<=available+1e-8,"response: food cap");
            if (tier==0) input+=intake;
            else loss-=intake;
            available=.1*removed;
        }
        check(index==480 && loss>=0 && std::abs(input-loss-delta)<1e-8*std::max(1.,input),
              "response: network budget");
    }
};
inline Layer shelter(const Environment& e) { return r::contact({e.layers,e.refuge}); }
} // namespace detail

class World {
    Config cfg_;
    Grid mask_;
    std::array<detail::Habitat,2> patch_;
    Result ledger_{};
public:
    World(const Environment& e,Config cfg):cfg_(cfg),mask_(e.refuge),
        patch_{{{e.layers[0],exportRate(e),cfg.seed},{detail::shelter(e),e.exportC,cfg.seed^0x7d3e48bc39d14e21ULL}}} {}

    Grid step(const Environment& e,double years) { return step(e,years,years); }
    Grid step(const Environment& e,double years,double movementYears) {
        using namespace detail;
        check(years>0 && years<=1e6 && movementYears>=0 && movementYears<=1e6 &&
              e.refuge==mask_,"response: invalid duration or changed access");
        const auto food=exportRate(e);
        const auto lower=shelter(e);
        ledger_.switches=0;
        patch_[0].advance(e.layers[0],food,years,cfg_,ledger_);
        patch_[1].advance(lower,food,years,cfg_,ledger_);
        for (int j=0;j<256;++j) {
            ledger_.organicC+=food[j]*years;
            if (!cfg_.migration || movementYears==0) continue;
            const int d=patch_[0].rows[j].colony.line.s.x>=patch_[1].rows[j].colony.line.s.x ? 0 : 1;
            auto& donor=patch_[d].rows[j];
            auto& target=patch_[1-d].rows[j];
            if (!donor.feeding() || target.mode!=active) continue;
            const bool ok=patch_[1-d].suitable(donor,j,d==0 ? lower : e.layers[0],years);
            transfer(donor,target,movementYears,.5*old::ceiling[old::level(j)],ok,ledger_);
        }
        check(ledger_.thermalO2<=ledger_.oxygenRequestO2+1e-9*std::max(1.,ledger_.oxygenRequestO2) &&
              std::abs(ledger_.movedC-ledger_.settledC-ledger_.lostC)<1e-10*std::max(1.,ledger_.movedC),
              "response: energy or migration");
        return food;
    }

    Result read() const {
        using namespace detail;
        Result result=ledger_;
        for (int j=0;j<256;++j) {
            const int tier=old::level(j);
            bool live=false,feeding=false;
            for (int h=0;h<2;++h) {
                const auto& a=patch_[h].rows[j];
                const auto& c=a.colony;
                if (c.line.s.x<=0) continue;
                live=true;
                ++result.local[h];
                result.established+=c.age>=r::persistence;
                result.localTop[h]+=tier==2;
                const double K=.5*old::ceiling[tier];
                result.biomass[tier]+=K*c.line.s.x;
                check(a.reserve>=-1e-12 && a.reserve<=.1*c.line.s.x+1e-10,"response: reserve");
                result.reserveC+=K*a.reserve;
                feeding|=a.feeding();
                if (a.mode!=active) {
                    ++result.dormant;
                    result.hibernating+=a.mode==winter;
                    result.arrested+=a.mode==arrest;
                    result.banked+=a.mode==bank;
                    result.restingC+=K*c.line.s.x;
                }
            }
            if (live) {
                ++result.alive;
                ++result.survivors[tier];
                ++result.latitude[tier][r::anchor(j)/16];
            }
            result.activeSpecies+=feeding;
        }
        for (int h=0;h<2;++h) for (const auto& link:patch_[h].links) {
            result.activeLinks[h]+=link.active;
            result.restoredLinks+=link.restored();
        }
        result.links=result.activeLinks[0]+result.activeLinks[1];
        result.occupied=result.local[0]+result.local[1];
        for (double b:result.biomass) result.biomassC+=b;
        return result;
    }
};

inline void verify() {
    using namespace detail;
    auto close=[](double a,double b) { return std::abs(a-b)<1e-11; };
    for (int id:{0,1,192}) {
        const double duration=id==0 ? 200 : id==1 ? 10 : 2;
        for (int n:{1,2,4,8}) for (double offset:{-1e-6,0.,1e-6}) {
            State body{};
            body.colony.line.s.x=1;
            Result out;
            const int count=static_cast<int>(duration)*n*24;
            for (int j=0;j<count;++j) rest(body,id,0.,8.,-10.,(duration+offset)/count,out);
            check((body.colony.line.s.x>0)==(offset<0) && out.restDeaths==(offset>=0),
                  "response: fuel deadline");
            rest(body,id,1.,8.,0.,.1,out);
            check(body.colony.line.s.x==0 && out.awakenings==0 && out.restDeaths==1,
                  "response: resurrection or free exit");
        }
        State a{},b{};
        a.colony.line.s.x=b.colony.line.s.x=1;
        Result one,many;
        rest(a,id,0.,8.,-10.,1.,one);
        for (int j=0;j<24;++j) rest(b,id,0.,8.,-10.,1./24,many);
        check(!a.feeding() && a.mode==(id==0 ? bank : id==1 ? arrest : winter) &&
              close(a.colony.line.s.x,b.colony.line.s.x) && close(a.reserve,b.reserve) &&
              close(one.maintenanceC,many.maintenanceC),"response: resting integral");
        rest(a,id,1.,1.5,0.,.1,one);
        check(!a.feeding(),"response: early exit");
        const double x=a.colony.line.s.x;
        rest(a,id,1.,8.,0.,.1,one);
        check(a.feeding() && one.awakenings==1 && close(a.colony.line.s.x,.99*x),
              "response: recovery fee");
    }
    for (int n:{1,2,16,256}) {
        State a{},b{};
        a.colony.line.s.x=1;
        b.colony.line.s.x=.2;
        b.reserve=.02;
        Result out;
        for (int j=0;j<n;++j) transfer(a,b,20./n,.5,true,out);
        const double sent=.8*(1-std::exp(-.19*20))/1.9;
        check(close(a.colony.line.s.x,1-sent) && close(b.colony.line.s.x,.2+.9*sent) &&
              close(out.lostC,.05*sent) && close(out.movedC,.5*sent) &&
              close(out.settledC,.45*sent) && close(out.reserveLossC,.005*sent) &&
              close(a.reserve+b.reserve,.12-.01*sent),"response: exchange semigroup");
        a.mode=bank;
        const double before=out.movedC;
        transfer(a,b,20.,.5,true,out);
        check(before==out.movedC,"response: dormant donor");
    }

    Environment base;
    base.refuge.fill(1);
    base.exportC.fill(54);
    for (auto& layer:base.layers) { layer.tempC.fill(15); layer.oxygenMgL.fill(8); }
    auto cold=base;
    cold.layers[0].tempC.fill(-2);
    cold.layers[1].tempC.fill(-2);
    cold.exportC.fill(0);
    World w(base,{}),noRest(base,{true,false});
    w.step(cold,.5);
    noRest.step(cold,.5);
    const auto night=w.read();
    check(night.dormant==384 && night.links==0 && night.activeSpecies<=64 &&
          night.restingC>0 && night.reserveC<night.biomassC &&
          noRest.read().dormant==0,"response: cold pulse");
    w.step(base,.25);
    check(w.read().awakenings==384 && w.read().alive<=night.alive,"response: recovery");
    auto cool=base;
    cool.layers[0].tempC.fill(12);
    World regulated(base,{}),off(base,{false}),stationary(base,{true,true,false});
    for (auto* p:{&regulated,&off,&stationary}) p->step(cool,1.);
    const auto warm=regulated.read();
    check(warm.thermalC>0 && warm.thermalO2<warm.oxygenRequestO2 &&
          close(warm.thermalO2,o2PerC*warm.thermalC) && off.read().thermalC==0 &&
          off.read().oxygenRequestO2==0 && stationary.read().movedC==0 &&
          warm.movedC>0,"response: regulation controls");
}
} // namespace cryosphere::web

#pragma once
// GPU-TWIN: exempt — optional offline ecological experiment.
// S16. See docs/winter-web.md for units, stage cues and oxygen boundary.
#include "../cryosphere/Response.h"

namespace winter::web {
using cryosphere::web::Environment;
using cryosphere::web::Grid;
using cryosphere::web::Layer;
using cryosphere::web::exportRate;
struct Config {
    bool thermoregulation=true,dormancy=true,migration=true;
    std::uint64_t seed=1;
    bool stagger=true,detritus=true,alternative=true,legacyExit=false;
};
struct Result : cryosphere::web::Result {
    double debrisC=0,releasedC=0,detritusIntakeC=0,alternativeIntakeC=0;
    double detritusO2=0,decayC=0;
    int partial=0,activeLocal=0;
};

namespace detail {
namespace s15=cryosphere::web::detail;
namespace old=crises::web::detail;
namespace g=geologic::gen::detail;
namespace r=refugia::web::detail;
using old::check;
using s15::State;

// All three shares experience the same hazards while dormant. Store them
// together and partition their actual surviving mass when an exit is due.
struct Bank {
    State pool{};
    int released=0;
    Bank() { pool.colony.line.s.x=pool.reserve=0; }
    double mass() const { return pool.colony.line.s.x; }
    void advance(State& live,int id,double food,double oxygen,double delta,double years,
                 Config cfg,Result& ledger) {
        auto& current=live.colony.line.s;
        if (mass()==0) {
            if (!live.feeding()) return;
            s15::rest(live,id,food,oxygen,delta,years,ledger);
            if (live.mode==s15::active) return;
            pool=live;
            released=0;
            live.mode=s15::active;
            current.x=live.entry=live.reserve=0;
            return;
        }
        int ready=0;
        if (oxygen>=2) {
            if (cfg.legacyExit) ready=food>=.25 && (pool.mode!=s15::winter || delta>=-3) ? 3 : 0;
            else if (!cfg.stagger) ready=food>=.5 && delta>=-3 ? 3 : 0;
            else ready=(food>=.25 && delta>=-6)+(food>=.5 && delta>=-3)+(food>=.75 && delta>=-1);
        }
        if (ready>released) {
            const double share=double(ready-released)/(3-released);
            State waking=pool;
            auto& w=waking.colony.line.s;
            w.x*=share;
            waking.reserve*=share;
            pool.colony.line.s.x-=w.x;
            pool.reserve-=waking.reserve;
            pool.entry*=1-share;
            released=ready;
            // Admission was tested above. Pay the S15 exit fee only on
            // this share. Sleeping siblings retain their original burn rate.
            s15::rest(waking,id,1.,oxygen,0.,years,ledger);
            if (w.x>0) {
                auto mix=[&](double& to,double from) {
                    to=(current.x*to+w.x*from)/(current.x+w.x);
                };
                for (int k=0;k<3;++k) mix(current.p[k],w.p[k]);
                mix(live.colony.line.marker,waking.colony.line.marker);
                current.x+=w.x;
                live.reserve+=waking.reserve;
            }
        }
        if (mass()>0) s15::rest(pool,id,0.,oxygen,delta,years,ledger);
        check(current.x+mass()<=1+1e-10,"winter: overfilled stock");
    }
};

struct Breakdown { double direct,alternative,respired; };
inline Breakdown mobilize(double& stock,double input,double oxygen,double years,bool indirect) {
    // Exact first-order discharge during uniform input, per m². Oxygen
    // controls the rate, without drawing a second time on the S14 column.
    const double z=years*(oxygen/(oxygen+2.)),released=-std::expm1(-z);
    const double incoming=input*years;
    const double q=stock*released+incoming*(z>0 ? 1-released/z : 0.);
    const double before=stock;
    stock=stock*(1-released)+incoming*(z>0 ? released/z : 1.);
    const double direct=.1*q,alt=indirect ? .3*.25*.1*q : 0.;
    const double decay=q-direct-alt;
    check(q>=0 && stock>=0 && decay>=0 &&
          std::abs(stock+q-before-incoming)<1e-10*std::max(1.,before+incoming),
          "winter: detrital balance");
    return {direct,alt,decay};
}

// Ordinary feeding, including switching, has priority. The supplementary
// channel fills a fraction of each unmet ration, never the gross request.
inline double supplement(old::Diet& diet,double request,double preference,double grant) {
    const double unmet=request*((1-preference)*(1-diet.a[0])+preference*(1-diet.b[0]));
    if (unmet<=0 || grant<=0) return 0.;
    const double fill=std::min(1.,grant/unmet);
    diet.a.fill(diet.a[0]+(1-diet.a[0])*fill);
    diet.b.fill(diet.b[0]+(1-diet.b[0])*fill);
    return fill*unmet;
}

struct Habitat : s15::Habitat {
    std::vector<Bank> banks{256};
    Habitat(const Layer& e,const Grid& initial,Config cfg)
        :s15::Habitat(e,initial,cfg.seed) {
        if (!cfg.detritus) debris.fill(0.);
    }

    void stage(int id,const Layer& e,const Grid& exported,double years,Config cfg,Result& ledger) {
        if (cfg.dormancy) {
            double delta=0,oxygen=0,now=0,start=0;
            for (int k:rows[id].colony.line.s.range) {
                delta+=(e.tempC[k]-baseline[k])/4;
                oxygen+=e.oxygenMgL[k]/4;
                now+=exported[k];
                start+=supply[k];
            }
            const double ratio=start>0 ? now/start : (now>0 ? 1. : 0.);
            banks[id].advance(rows[id],id,ratio,oxygen,delta,years,cfg,ledger);
        }
        prepare(id,e,exported,years,{cfg.thermoregulation,false,cfg.migration,cfg.seed},ledger);
    }

    // The S15 feeding integral, with separate accounts for the two
    // detrital rations and capacity reserved by dormant siblings.
    old::Flow feed(int id,const Layer& e,double years,double grant,Result& ledger,
                   double& direct,double& via) {
        auto& a=rows[id];
        if (!a.feeding()) return {};
        auto& line=a.colony.line;
        auto& s=line.s;
        const int tier=old::level(id);
        const double K=old::ceiling[tier],steps=years/s.years;
        auto diet=a.site.diet;
        if (tier) {
            r::allocate(diet,2*K*steps,.5,true);
            supplement(diet,2*K*steps,.5,grant);
        }
        const auto gain=old::rates(s,{.5,.5,.5},diet,a.site.x,e,id%2==0,true).gain;
        g::Traits mean{};
        for (int k=0;k<3;++k)
            mean[k]=old::update(line,id,k,s.p[k],gain[k],s.size*s.x,steps,evolution);
        const double extra=tier ? r::allocate(diet,2*K*steps,old::preference(mean[2]),true) : 0.;
        const double det=old::preference(mean[2]);
        const double alt=tier ? supplement(diet,2*K*steps,det,grant) : 0.;
        const auto rates=old::rates(s,mean,diet,a.site.x,e,id%2==0,false);
        const double recruit=rates.recruit*(1-a.paid);
        const auto t=g::turnover(s.x,recruit-1,steps);
        const double charge=.1*extra*t.integral/steps,integral=K*t.integral;
        if (tier==0) for (double d:diet.b) direct+=.5*det*d*integral;
        via+=alt*t.integral/steps;
        ledger.switches+=extra>1e-12*K*steps && t.integral>0;
        const double gross=.5*rates.recruit*integral;
        ledger.thermalC+=a.paid*gross;
        ledger.thermalO2=ledger.thermalC*s15::o2PerC;
        ledger.oxygenRequestO2+=a.needed*gross*s15::o2PerC;
        ledger.respirationC=ledger.maintenanceC+ledger.thermalC;
        old::Flow flow{rates.intake*integral+charge,(1+rates.intake-recruit)*integral+charge+
                       K*(t.crowding+t.removed),integral,K*(t.end-s.x)};
        // Fuel is a subset of the live stock. A tenth of newly retained
        // biomass replenishes fuel, capped at a tenth of the current stock.
        const double limited=std::min(t.end,1-banks[id].mass());
        flow.change-=K*(t.end-limited);
        flow.losses+=K*(t.end-limited);
        const double next=std::min(.1*limited,a.reserve+.1*recruit*t.integral);
        ledger.reserveLossC+=.5*K*std::max(0.,a.reserve-next);
        a.reserve=next;
        s.x=limited;
        if (s.x>0) old::update(line,id,3,line.marker,0,s.size*t.integral/steps,steps,evolution);
        return flow;
    }

    void advance(const Layer& e,const Grid& exported,double years,Config cfg,Result& ledger) {
        s15::validate(e);
        Grid reserve{},plants{},detritus{},turnover{},predators{},grants{};
        constexpr double share=.9*2*old::ceiling[0]/(4*old::period[0]);
        for (int i=0;i<256;++i) {
            stage(i,e,exported,years,cfg,ledger);
            if (i<240 && rows[i].feeding())
                for (int k:rows[i].colony.line.s.range) {
                    if (i<192) reserve[k]+=share;
                    else ++predators[k];
                }
        }
        double algae=0,directCap=0,altCap=0,respired=0;
        for (int i=0;i<256;++i) {
            const double net=exported[i]*(1/old::fraction-1);
            const auto part=mobilize(debris[i],cfg.detritus ? .3*net : 0.,e.oxygenMgL[i],years,cfg.alternative);
            const double cap=std::max(share,reserve[i]);
            plants[i]=std::min(1.,.07*net/cap);
            detritus[i]=std::min(1.,part.direct/(years*cap));
            grants[i]=part.alternative/std::max(1.,predators[i]);
            algae+=.07*net*years;
            directCap+=part.direct;
            altCap+=part.alternative;
            respired+=part.respired;
        }
        int index=0;
        double input=0,loss=0,delta=0,direct=0,via=0,available=0;
        for (int tier=0;tier<3;++tier) {
            double removed=0,intake=0;
            for (int j=old::starts[tier];j<old::starts[tier+1];++j) {
                auto& a=rows[j];
                auto& diet=a.site.diet;
                double grant=0;
                if (tier==0) for (int k=0;k<4;++k) {
                    const int i=a.colony.line.s.range[k];
                    diet.a[k]=plants[i];
                    diet.b[k]=detritus[i];
                } else {
                    if (tier==1) for (int i:a.colony.line.s.range) grant+=grants[i];
                    for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                        diet.reserveA+=.05*turnover[old::prey(j,0,k)];
                        diet.reserveB+=.05*turnover[old::prey(j,1,k)];
                    }
                }
                const auto f=feed(j,e,years,grant,ledger,direct,via);
                if (banks[j].mass()==0) a.colony.observe(years,ledger);
                else if (a.colony.age>=0) a.colony.age+=years;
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
            if (tier==0) {
                check(direct<=directCap+1e-8 && intake-direct<=algae+1e-8,"winter: plant cap");
                input+=intake;
            } else {
                const double external=tier==1 ? via : 0.;
                check(intake-external<=available+1e-8 && via<=altCap+1e-8,"winter: prey cap");
                loss-=intake-external;
                input+=external;
            }
            available=.1*removed;
        }
        check(index==480 && loss>=0 && std::abs(input-loss-delta)<1e-8*std::max(1.,input),
              "winter: network budget");
        // Each network represents half the area and half the ceiling.
        ledger.releasedC+=.5*(directCap+altCap+respired);
        ledger.decayC+=.5*respired;
        ledger.detritusO2=ledger.decayC*s15::o2PerC;
        ledger.detritusIntakeC+=.5*direct;
        ledger.alternativeIntakeC+=.5*via;
    }
};
} // namespace detail

class World {
    Config cfg_;
    Grid mask_;
    std::array<detail::Habitat,2> patch_;
    Result ledger_{};
    static Config other(Config cfg) {
        cfg.seed^=0x7d3e48bc39d14e21ULL;
        return cfg;
    }
public:
    World(const Environment& e,Config cfg):cfg_(cfg),mask_(e.refuge),
        patch_{{{e.layers[0],exportRate(e),cfg},
                 {detail::s15::shelter(e),e.exportC,other(cfg)}}} {}

    Grid step(const Environment& e,double years) { return step(e,years,years); }
    Grid step(const Environment& e,double years,double movementYears) {
        using namespace detail;
        check(years>0 && years<=1e6 && movementYears>=0 && movementYears<=1e6 &&
              e.refuge==mask_,"winter: invalid duration or changed access");
        const auto food=exportRate(e);
        const auto lower=s15::shelter(e);
        ledger_.switches=0;
        patch_[0].advance(e.layers[0],food,years,cfg_,ledger_);
        patch_[1].advance(lower,food,years,cfg_,ledger_);
        for (int j=0;j<256;++j) {
            ledger_.organicC+=food[j]*years;
            if (!cfg_.migration || movementYears==0) continue;
            const int d=patch_[0].rows[j].colony.line.s.x>=patch_[1].rows[j].colony.line.s.x ? 0 : 1;
            auto& donor=patch_[d].rows[j];
            auto& target=patch_[1-d].rows[j];
            if (!donor.feeding() || patch_[0].banks[j].mass()>0 || patch_[1].banks[j].mass()>0)
                continue;
            const bool ok=patch_[1-d].suitable(donor,j,d==0 ? lower : e.layers[0],years);
            s15::transfer(donor,target,movementYears,.5*old::ceiling[old::level(j)],ok,ledger_);
        }
        check(ledger_.thermalO2<=ledger_.oxygenRequestO2+1e-9*std::max(1.,ledger_.oxygenRequestO2) &&
              std::abs(ledger_.movedC-ledger_.settledC-ledger_.lostC)<1e-10*std::max(1.,ledger_.movedC),
              "winter: energy or migration");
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
                const auto& bank=patch_[h].banks[j];
                result.debrisC+=.5*patch_[h].debris[j];
                if (c.line.s.x<=0 && bank.mass()==0) continue;
                live=true;
                ++result.local[h];
                result.established+=c.age>=r::persistence;
                result.localTop[h]+=tier==2;
                const double K=.5*old::ceiling[tier];
                result.biomass[tier]+=K*(c.line.s.x+bank.mass());
                check(a.reserve>=-1e-12 && a.reserve<=.1*c.line.s.x+1e-10,"winter: reserve");
                result.reserveC+=K*(a.reserve+bank.pool.reserve);
                result.activeLocal+=a.feeding();
                result.partial+=a.feeding() && bank.mass()>0;
                feeding|=a.feeding();
                if (bank.mass()>0) {
                    ++result.dormant;
                    result.hibernating+=bank.pool.mode==s15::winter;
                    result.arrested+=bank.pool.mode==s15::arrest;
                    result.banked+=bank.pool.mode==s15::bank;
                    result.restingC+=K*bank.mass();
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
    auto close=[](double a,double b) {
        return std::abs(a-b)<=1e-10*std::max(1.,std::max(std::abs(a),std::abs(b)));
    };
    for (int n:{1,8,64}) {
        double stock=4,sum=0;
        for (int j=0;j<n;++j) {
            const auto part=mobilize(stock,3.,2.,2./n,true);
            sum+=part.direct+part.alternative+part.respired;
            check(close(part.alternative,.075*part.direct),"winter: independent rations");
        }
        check(close(stock,6-2*std::exp(-1.)) && close(stock+sum,10.),"winter: release integral");
    }
    double stock=4;
    const auto anoxic=mobilize(stock,1.,0.,2.,true);
    check(stock==6 && anoxic.direct+anoxic.alternative+anoxic.respired==0,
          "winter: release in anoxia");
    const auto direct=mobilize(stock,0.,1.,1.,false);
    check(direct.alternative==0 && close(direct.respired,9*direct.direct),"winter: direct only");
    old::Diet diet{};
    diet.a.fill(1);
    diet.b.fill(.5);
    check(close(supplement(diet,2.,.5,.1),.1) && close(diet.b[0],.6) &&
          close(supplement(diet,2.,.5,2.),.4) && supplement(diet,2.,.5,2.)==0,
          "winter: ordinary prey priority");

    for (int n:{1,4,16}) {
        State live{};
        Bank bank;
        Result ledger;
        auto interval=[&](double food,double oxygen,double delta) {
            for (int k=0;k<n;++k) bank.advance(live,0,food,oxygen,delta,1./n,{},ledger);
        };
        interval(0.,8.,-10.);
        interval(1.,1.,0.);
        interval(1.,8.,-7.);
        check(ledger.awakenings==0 && !live.feeding(),"winter: premature emergence");
        double active=0;
        for (int j=1;j<=3;++j) {
            interval(.25*j,8.,j==1 ? -6 : j==2 ? -3 : -1);
            // Stock at the start of the jth emergence interval.
            const double t=2+j;
            active+=.99*.1*(1-.0005*t)*std::exp(-.01*t);
            check(close(live.colony.line.s.x,active) && ledger.awakenings==j &&
                  (bank.mass()>0)==(j<3),"winter: unequal emergence");
        }
    }

    Environment base;
    base.refuge.fill(1);
    base.exportC.fill(54);
    for (auto& h:base.layers) { h.tempC.fill(15); h.oxygenMgL.fill(8); }
    auto dim=base;
    dim.exportC.fill(0.);
    for (auto& h:dim.layers) h.tempC.fill(-2.);
    auto thaw=base;
    thaw.exportC.fill(18.);
    for (auto& h:thaw.layers) h.tempC.fill(10.);

    Config sync{},legacy{},bare{},ordinary{},noRest{};
    sync.stagger=false;
    legacy.legacyExit=true;
    bare.detritus=false;
    ordinary.alternative=false;
    noRest.dormancy=false;
    for (auto cfg:{Config{},sync,legacy,bare,ordinary,noRest}) {
        World w(base,cfg);
        const auto initial=w.read();
        w.step(dim,.5);
        const auto night=w.read();
        w.step(thaw,.01,0.);
        const auto after=w.read();
        check(after.activeLocal+after.dormant-after.partial==after.occupied &&
              after.activeSpecies<=after.alive && after.alive<=night.alive &&
              after.occupied<=night.occupied && after.restingC<=after.biomassC &&
              close(after.debrisC+after.releasedC,
                    initial.debrisC+(cfg.detritus ? 1.2*after.organicC : 0.)) &&
              close(after.detritusO2,after.decayC*s15::o2PerC) &&
              after.detritusIntakeC+after.alternativeIntakeC+after.decayC<=after.releasedC+1e-8,
              "winter: census or carbon");
        if (!cfg.detritus) check(after.releasedC==0 && after.detritusO2==0,"winter: no detritus");
        if (!cfg.alternative) check(after.alternativeIntakeC==0,"winter: no alternative");
        if (!cfg.dormancy)
            check(after.dormant==0 && after.awakenings==0 && after.alternativeIntakeC>0,
                  "winter: no rest");
        else if (cfg.legacyExit)
            check(after.partial==0 && after.awakenings==256,"winter: legacy cue");
        else if (!cfg.stagger)
            check(after.partial==0 && after.awakenings==0,"winter: uniform cue");
        else check(after.partial==384 && after.awakenings==384,"winter: partial emergence");
    }
    World gone(base,{});
    gone.step(dim,500.);
    check(gone.read().alive==0,"winter: exhaustion");
    gone.step(base,1000.);
    check(gone.read().alive==0 && gone.read().links==0,"winter: global return");
}
} // namespace winter::web

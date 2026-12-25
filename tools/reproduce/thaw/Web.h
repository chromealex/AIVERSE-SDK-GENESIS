#pragma once
// GPU-TWIN: exempt — optional offline ecological experiment.
// S17. Local hydrothermal sources and realized meals, on the S16 grid.
#include "../winter/Web.h"
#include <ostream>
#include <string_view>

namespace thaw::web {
using winter::web::Grid;
using winter::web::Layer;
using winter::web::exportRate;
struct Environment : winter::web::Environment {
    Grid geothermalWm2{};
};
struct Config {
    bool thermoregulation=true,dormancy=true,migration=true;
    std::uint64_t seed=1;
    bool vents=true,chemo=true,omnivory=true,switching=true,heating=true;

    winter::web::Config response() const { return {thermoregulation,dormancy,migration,seed}; }
};
struct Result : winter::web::Result {
    double chemoC=0,chemoIntakeC=0,chemoO2=0,omnivoreIntakeC=0,switchCostC=0;
    double geoHeatJ=0,donorJ=0;
    int feedingLinks=0,returningLinks=0,altLinks=0,persistentExtra=0;
    double primaryIntakeRate=0,chemicalRate=0,apexIntakeRate=0,apexBypassRate=0;
};

namespace detail {
namespace s16=winter::web::detail;
namespace s15=cryosphere::web::detail;
namespace old=crises::web::detail;
namespace g=geologic::gen::detail;
namespace r=refugia::web::detail;
using old::check;
constexpr double seconds=365.*86400;

// Rates per unit surface cell per year. Heat and donors have disjoint
// budgets. The local warm patch exports heat outside the climate domain.
struct Source { double temperature,heat,donor,oxygen,carbon; };
inline Source source(double q,double ambient,double oxygen,Config cfg) {
    check(q>=0 && std::isfinite(q) && oxygen>=0 && std::isfinite(oxygen) &&
          ambient>=-3 && ambient<=40,"thaw: invalid source");
    if (!cfg.vents) q=0;
    constexpr double exchange=5*.001;
    const double heat=cfg.heating ? std::min(.95*q,exchange*std::max(0.,12-ambient)) : 0.;
    const double donor=cfg.chemo ? std::min({.05*q*seconds,12500.*oxygen,40000./.15}) : 0.;
    const double carbon=.15*donor/40000.;
    check(heat*seconds+donor<=q*seconds+1e-8 && carbon<=1+1e-12 &&
          donor/12500<=oxygen+1e-12,"thaw: source budget");
    return {ambient+heat/exchange,heat*seconds,donor,donor/12500.,carbon};
}

struct Patch {
    Layer water;
    Grid fixed{};
    Patch(const Environment& e,Config cfg,double years,Result& ledger):water(s15::shelter(e)) {
        for (int i=0;i<256;++i) {
            const auto v=source(e.geothermalWm2[i]*e.refuge[i],water.tempC[i],water.oxygenMgL[i],cfg);
            water.tempC[i]=v.temperature;
            fixed[i]=v.carbon;
            ledger.geoHeatJ+=years*v.heat;
            ledger.donorJ+=years*v.donor;
            ledger.chemoO2+=years*v.oxygen;
            ledger.chemoC+=years*v.carbon;
        }
    }
};

// A realized link needs positive intake and two live endpoints.
// An initially idle link cannot qualify as a return on its first use.
struct Feeding {
    r::Link edge{false,false,0.};
    bool seen=false;
    void observe(bool used,double years) {
        if (!used && !seen) return;
        edge.observe(used,years);
        seen|=used;
    }
};

struct Offer {
    double extra=0,bypass=0,fromA=0,fromB=0,substitution=0;
    double cost() const { return .1*substitution+.2*bypass; }
};
// Supplement only unmet demand. Preserve spatial variation within basal
// rations. Each of the four feeding sites has one quarter of the request.
inline double fill(old::Diet& diet,double request,double p,double offer) {
    if (offer<=0) return 0;
    double room=0;
    for (int k=0;k<4;++k) room+=.25*request*((1-p)*(1-diet.a[k])+p*(1-diet.b[k]));
    if (room<=0) return 0;
    const double fraction=std::min(1.,offer/room);
    for (int k=0;k<4;++k) {
        diet.a[k]+=fraction*(1-diet.a[k]);
        diet.b[k]+=fraction*(1-diet.b[k]);
    }
    return room*fraction;
}
inline Offer ration(old::Diet& diet,int tier,double request,double p,double extra,
                    double bypass,Config cfg) {
    Offer offer;
    if (tier) {
        offer.substitution=r::allocate(diet,request,p,cfg.switching);
        const double needA=request*(1-p),needB=request*p;
        offer.fromA=std::min(diet.reserveA,needA);
        offer.fromB=std::min(diet.reserveB,needB);
        if (diet.reserveA>needA) offer.fromA+=offer.substitution;
        else offer.fromB+=offer.substitution;
    }
    offer.extra=fill(diet,request,p,extra);
    if (cfg.omnivory) offer.bypass=fill(diet,request,p,.8*bypass)/.8;
    return offer;
}

struct Account {
    Grid plants{},primary{},turnover{};
    double direct=0,via=0,chemo=0,omnivore=0,cost=0;
};
struct Habitat : s16::Habitat {
    std::array<Feeding,480> meals{};
    struct Trace {
        double first=-1,gross=0,apex=0;
        void observe(double year,double flow,double total) {
            if (flow<=0) first=-1;
            else if (first<0) first=year;
            gross=flow;
            apex=total;
        }
    };
    std::array<Trace,192> trace{};
    double year=0;
    int bypassLinks=0;
    Habitat(const Layer& e,const Grid& initial,Config cfg,const Grid& fixed={})
        :s16::Habitat(e,initial,cfg.response()) {
        // Only the lower habitat receives the extra carbon. Convert it
        // to an equivalent export rate solely for dormancy cues.
        for (int i=0;i<256;++i) supply[i]+=.5*fixed[i];
    }

    old::Flow consume(int id,const Layer& e,double years,double grant,double bypass,
                      Config cfg,Result& ledger,Account& acc,Offer& used) {
        auto& a=rows[id];
        if (!a.feeding()) return {};
        auto& line=a.colony.line;
        auto& s=line.s;
        const int tier=old::level(id);
        const double K=old::ceiling[tier],steps=years/s.years;
        auto diet=a.site.diet;
        ration(diet,tier,2*K*steps,.5,grant,bypass,cfg);
        const auto gain=old::rates(s,{.5,.5,.5},diet,a.site.x,e,id%2==0,true).gain;
        g::Traits mean{};
        for (int k=0;k<3;++k)
            mean[k]=old::update(line,id,k,s.p[k],gain[k],s.size*s.x,steps,evolution);
        const double det=old::preference(mean[2]);
        diet=a.site.diet;
        used=ration(diet,tier,2*K*steps,det,grant,bypass,cfg);
        const auto rates=old::rates(s,mean,diet,a.site.x,e,id%2==0,false);
        const double recruit=rates.recruit*(1-a.paid);
        const auto t=g::turnover(s.x,recruit-1,steps);
        const double fraction=t.integral/steps,integral=K*t.integral;
        used.fromA*=fraction;
        used.fromB*=fraction;
        used.extra*=fraction;
        used.bypass*=fraction;
        used.substitution*=fraction;
        const double charge=used.cost();
        if (tier==0) {
            for (int k=0;k<4;++k) {
                acc.direct+=.5*det*a.site.diet.b[k]*integral;
                acc.plants[s.range[k]]-=.5*(1-det)*a.site.diet.a[k]*integral;
            }
            acc.chemo+=used.extra;
        } else {
            check(std::abs(used.fromA+used.fromB+used.extra+used.bypass-rates.intake*integral-charge)
                  <1e-9*std::max(1.,integral),"thaw: actual meal");
            acc.via+=used.extra;
        }
        acc.omnivore+=used.bypass;
        acc.cost+=charge;
        ledger.switches+=used.substitution>1e-12*K*steps;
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


    bool admits(const s15::State& donor,int j,const Layer& e,double years,Config cfg) const {
        const auto& a=rows[j];
        if (a.feeding()) return true;
        const auto& s=a.colony.line.s;
        const auto& p=donor.colony.line.s.p;
        auto diet=a.site.diet;
        const int tier=old::level(j);
        if (tier) r::allocate(diet,2*old::ceiling[tier]*years/s.years,old::preference(p[2]),cfg.switching);
        return old::rates(s,p,diet,a.site.x,e,j%2==0,false).recruit*(1-a.paid)>1.;
    }

    void advance(const Layer& e,const Grid& exported,const Grid& fixed,double years,
                 Config cfg,Result& ledger) {
        s15::validate(e);
        Account acc{};
        Grid cue{},reserve{},plants{},detritus{},basal{},predators{},grants{};
        constexpr double share=.9*2*old::ceiling[0]/(4*old::period[0]);
        for (int i=0;i<256;++i) cue[i]=exported[i]+.5*fixed[i];
        for (int i=0;i<256;++i) {
            stage(i,e,cue,years,cfg.response(),ledger);
            if (i<240 && rows[i].feeding())
                for (int k:rows[i].colony.line.s.range) {
                    if (i<192) { reserve[k]+=share; ++basal[k]; }
                    else ++predators[k];
                }
        }
        double algae=0,directCap=0,altCap=0,respired=0,chemCap=0;
        for (int i=0;i<256;++i) {
            const double net=exported[i]*(1/old::fraction-1);
            const auto part=s16::mobilize(debris[i],.3*net,e.oxygenMgL[i],years,true);
            const double cap=std::max(share,reserve[i]);
            plants[i]=std::min(1.,.07*net/cap);
            detritus[i]=std::min(1.,part.direct/(years*cap));
            grants[i]=part.alternative/std::max(1.,predators[i]);
            acc.plants[i]=.07*net*years;
            algae+=acc.plants[i];
            directCap+=part.direct;
            altCap+=part.alternative;
            respired+=part.respired;
            // 50% accessible × two for the half-area accounting.
            chemCap+=fixed[i]*years;
        }
        int index=0;
        bypassLinks=0;
        year+=years;
        double input=0,loss=0,delta=0,available=0;
        for (int tier=0;tier<3;++tier) {
            double removed=0,intake=0,diverted=0;
            for (int j=old::starts[tier];j<old::starts[tier+1];++j) {
                auto& a=rows[j];
                auto& diet=a.site.diet;
                double grant=0,bypass=0;
                if (tier==0) for (int k=0;k<4;++k) {
                    const int i=a.colony.line.s.range[k];
                    diet.a[k]=plants[i];
                    diet.b[k]=detritus[i];
                    grant+=fixed[i]*years/std::max(1.,basal[i]);
                } else {
                    if (tier==1) for (int i:a.colony.line.s.range) {
                        grant+=grants[i];
                        bypass+=acc.plants[i]/std::max(1.,predators[i]);
                    }
                    // One apex predator per disjoint block of 12 primary species.
                    if (tier==2) for (int k=0;k<12;++k) bypass+=acc.primary[12*(j-240)+k];
                    for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                        diet.reserveA+=.05*acc.turnover[old::prey(j,0,k)];
                        diet.reserveB+=.05*acc.turnover[old::prey(j,1,k)];
                    }
                }
                Offer used{};
                const auto f=consume(j,e,years,grant,bypass,cfg,ledger,acc,used);
                check(used.extra<=grant+1e-8 && used.bypass<=bypass+1e-8,"thaw: grant");
                diverted+=used.bypass;
                if (banks[j].mass()==0) a.colony.observe(years,ledger);
                else if (a.colony.age>=0) a.colony.age+=years;
                acc.turnover[j]=f.turnover;
                if (tier==0) acc.primary[j]=.1*f.turnover;
                removed+=f.turnover;
                intake+=f.input;
                loss+=f.losses;
                delta+=f.change;
                if (tier>0) for (int guild=0;guild<2;++guild) {
                    const double cap=guild ? diet.reserveB : diet.reserveA;
                    const double drawn=guild ? used.fromB : used.fromA;
                    check(drawn<=cap+1e-8,"thaw: prey double use");
                    for (int k=0;k<(tier==1 ? 4 : 3);++k) {
                        const int source=old::prey(j,guild,k);
                        const double offer=.05*acc.turnover[source];
                        const double amount=cap>0 ? offer*(drawn/cap) : 0.;
                        if (tier==1) acc.primary[source]-=amount;
                        const bool live=a.feeding() && rows[source].feeding() && offer>0;
                        links[index].observe(live,years);
                        meals[index++].observe(live && amount>0,years);
                    }
                }
                if (tier==2) for (int k=0;k<12;++k) {
                    const int source=12*(j-240)+k;
                    const bool feeding=a.feeding() && used.bypass>0 && rows[source].feeding();
                    const double gross=feeding ? .5*used.bypass/years*acc.primary[source]/bypass : 0.;
                    trace[source].observe(year,gross,.5*f.input/years);
                    bypassLinks+=gross>0;
                }
            }
            if (tier==0) {
                check(acc.direct<=directCap+1e-8 && intake-acc.direct-acc.chemo<=algae+1e-8 &&
                      acc.chemo<=chemCap+1e-8,"thaw: primary cap");
                for (double& v:acc.plants) {
                    check(v>=-1e-8,"thaw: reused plants");
                    v=std::max(0.,v);
                }
                ledger.primaryIntakeRate+=.5*intake/years;
                ledger.chemicalRate+=.5*acc.chemo/years;
                input+=intake;
            } else {
                if (tier==2) {
                    ledger.apexIntakeRate+=.5*intake/years;
                    ledger.apexBypassRate+=.5*diverted/years;
                }
                const double external=tier==1 ? acc.via+diverted : 0.;
                check(intake-(tier==1 ? external : diverted)<=available+1e-8 &&
                      acc.via<=altCap+1e-8,"thaw: prey cap");
                loss-=intake-external;
                input+=external;
                if (tier==1) for (double& v:acc.primary) {
                    check(v>=-1e-8,"thaw: reused primary prey");
                    v=std::max(0.,v);
                }
            }
            available=.1*removed;
        }
        check(index==480 && loss>=0 && std::abs(input-loss-delta)<1e-8*std::max(1.,input),
              "thaw: network budget");
        ledger.releasedC+=.5*(directCap+altCap+respired);
        ledger.decayC+=.5*respired;
        ledger.detritusO2=ledger.decayC*s15::o2PerC;
        ledger.detritusIntakeC+=.5*acc.direct;
        ledger.alternativeIntakeC+=.5*acc.via;
        ledger.omnivoreIntakeC+=.5*acc.omnivore;
        ledger.switchCostC+=.5*acc.cost;
        ledger.chemoIntakeC+=.5*acc.chemo;
    }
};
} // namespace detail

class World {
    Config cfg_;
    Grid mask_;
    Result ledger_{};
    std::array<detail::Habitat,2> patch_;
    static Config other(Config cfg) {
        cfg.seed^=0x7d3e48bc39d14e21ULL;
        return cfg;
    }
    detail::Habitat lowerHabitat(const Environment& e,Config cfg) {
        const detail::Patch p(e,cfg,0,ledger_);
        return {p.water,e.exportC,other(cfg),p.fixed};
    }
public:
    World(const Environment& e,Config cfg):cfg_(cfg),mask_(e.refuge),
        patch_{{{e.layers[0],exportRate(e),cfg},
                 lowerHabitat(e,cfg)}} {}

    Grid step(const Environment& e,double years) { return step(e,years,years); }
    Grid step(const Environment& e,double years,double movementYears) {
        using namespace detail;
        check(years>0 && years<=1e6 && movementYears>=0 && movementYears<=1e6 &&
              e.refuge==mask_,"thaw: invalid duration or changed access");
        const auto food=exportRate(e);
        const Patch lower(e,cfg_,years,ledger_);
        ledger_.switches=0;
        ledger_.primaryIntakeRate=ledger_.chemicalRate=0;
        ledger_.apexIntakeRate=ledger_.apexBypassRate=0;
        patch_[0].advance(e.layers[0],food,{},years,cfg_,ledger_);
        patch_[1].advance(lower.water,food,lower.fixed,years,cfg_,ledger_);
        for (int j=0;j<256;++j) {
            ledger_.organicC+=food[j]*years;
            if (!cfg_.migration || movementYears==0) continue;
            const int d=patch_[0].rows[j].colony.line.s.x>=patch_[1].rows[j].colony.line.s.x ? 0 : 1;
            auto& donor=patch_[d].rows[j];
            auto& target=patch_[1-d].rows[j];
            if (!donor.feeding() || patch_[0].banks[j].mass()>0 || patch_[1].banks[j].mass()>0)
                continue;
            const bool ok=patch_[1-d].admits(donor,j,d==0 ? lower.water : e.layers[0],years,cfg_);
            s15::transfer(donor,target,movementYears,.5*old::ceiling[old::level(j)],ok,ledger_);
        }
        check(ledger_.thermalO2<=ledger_.oxygenRequestO2+1e-9*std::max(1.,ledger_.oxygenRequestO2) &&
              std::abs(ledger_.movedC-ledger_.settledC-ledger_.lostC)<1e-10*std::max(1.,ledger_.movedC),
              "thaw: energy or migration");
        return food;
    }

    // Final positive apex-to-primary bypasses only. The assigned rates
    // are proportional to each source's unclaimed turnover in the block.
    void writeMeals(std::ostream& out,std::string_view variant,int n,bool forced,int seed) const {
        for (int h=0;h<2;++h) for (int i=0;i<192;++i) {
            const auto& t=patch_[h].trace[i];
            if (t.gross<=0) continue;
            const int apex=240+i/12;
            const double stock=patch_[h].rows[apex].colony.line.s.x;
            out<<variant<<','<<n<<','<<int(forced)<<','<<seed<<','<<h<<','<<apex<<','<<i<<','
               <<t.first<<','<<t.gross<<','<<t.apex<<','<<stock<<'\n';
        }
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
                check(a.reserve>=-1e-12 && a.reserve<=.1*c.line.s.x+1e-10,"thaw: reserve");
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
        for (const auto& patch:patch_) {
            result.altLinks+=patch.bypassLinks;
            for (const auto& t:patch.trace)
                result.persistentExtra+=t.first>=0 && patch.year-t.first>=r::persistence;
            for (const auto& flow:patch.meals) {
                result.feedingLinks+=flow.edge.active;
                result.returningLinks+=flow.edge.restored();
            }
        }
        check(result.returningLinks<=result.feedingLinks && result.feedingLinks<=
              result.activeLinks[0]+result.activeLinks[1] &&
              result.chemoIntakeC<=.5*result.chemoC+1e-8*std::max(1.,result.chemoC),
              "thaw: realized link or producer budget");
        result.links=result.activeLinks[0]+result.activeLinks[1];
        result.occupied=result.local[0]+result.local[1];
        for (double b:result.biomass) result.biomassC+=b;
        return result;
    }
};

inline void verify() {
    using namespace detail;
    auto close=[](double x,double y) {
        return std::abs(x-y)<=1e-10*std::max(1.,std::max(std::abs(x),std::abs(y)));
    };
    Config off{},noHeat{},noChemo{},noSwitch{},noOmni{};
    off.vents=noHeat.heating=noChemo.chemo=noSwitch.switching=noOmni.omnivory=false;
    const auto full=source(.1,-2,8,{});
    check(close(full.temperature,12.) && full.heat>0 && full.donor>0 && close(full.oxygen,8.) &&
          close(full.carbon,.15*full.donor/40000.) &&
          full.heat+full.donor<.1*seconds,"thaw: partition");
    for (double oxygen:{0.,.1,10.,30.}) {
        const auto v=source(.1,-2,oxygen,{});
        const auto a=source(.1,-2,oxygen,noHeat),b=source(.1,-2,oxygen,noChemo);
        const auto empty=source(.1,-2,oxygen,off);
        check(v.oxygen<=oxygen && v.donor<=.005*seconds+1e-9 &&
              a.temperature==-2 && a.carbon==v.carbon && a.heat==0 &&
              b.carbon==0 && b.heat==v.heat && b.temperature==v.temperature &&
              empty.heat==0 && empty.donor==0 &&
              (oxygen>0 || v.carbon==0),"thaw: independent sources");
    }
    const auto capped=source(10.,15.,100.,{});
    check(close(capped.carbon,1.) && capped.heat==0,"thaw: carbon or heat ceiling");

    auto meal=[](Config cfg) {
        old::Diet diet{};
        diet.reserveB=2;
        return ration(diet,2,2.,.5,0.,2.,cfg);
    };
    const auto ordinary=meal({}),fixed=meal(noSwitch),strict=meal(noOmni);
    check(close(ordinary.fromB,2.) && close(ordinary.substitution,1.) &&
          close(ordinary.bypass,.125) && close(ordinary.cost(),.125) &&
          fixed.substitution==0 && close(fixed.fromB,1.) && close(fixed.bypass,1.25) &&
          strict.bypass==0 && close(strict.cost(),.1),"thaw: ration costs");
    Feeding f;
    f.observe(false,100.);
    f.observe(true,1.);
    f.observe(true,20.);
    check(!f.edge.restored(),"thaw: first feeding is not recovery");
    f.observe(false,1.);
    f.observe(true,100.);
    check(!f.edge.restored(),"thaw: backdated recovery");
    f.observe(true,10.);
    check(f.edge.restored(),"thaw: observed recovery");

    Environment base;
    base.refuge.fill(1);
    base.geothermalWm2.fill(.1);
    base.exportC.fill(54);
    for (auto& h:base.layers) { h.tempC.fill(15); h.oxygenMgL.fill(8); }
    auto dim=base;
    dim.exportC.fill(0.);
    for (auto& h:dim.layers) h.tempC.fill(-2.);
    Result previous;
    for (int n:{24,48}) {
        World w(base,{});
        check(w.read().feedingLinks==0,"thaw: no initial meal");
        w.step(base,.25);
        check(w.read().feedingLinks==960,"thaw: illuminated meals");
        for (int i=0;i<n;++i) w.step(dim,1./n,(i+1)%(n/24)==0 ? 1./24 : 0.);
        const auto pulse=w.read();
        check(close(pulse.organicC,256*.25*54) && close(pulse.geoHeatJ,256*full.heat) &&
              close(pulse.donorJ,256*1.25*full.donor) &&
              close(pulse.chemoO2*12500,pulse.donorJ) &&
              close(pulse.chemoC*40000,.15*pulse.donorJ) &&
              pulse.chemoIntakeC>0 && pulse.omnivoreIntakeC>0 &&
              pulse.switchCostC>=.2*pulse.omnivoreIntakeC-1e-10 &&
              pulse.feedingLinks<960 && pulse.persistentExtra==0 && pulse.altLinks>0 &&
              pulse.apexBypassRate>0 && pulse.apexBypassRate<=pulse.apexIntakeRate &&
              pulse.chemicalRate>0 && pulse.chemicalRate<=pulse.primaryIntakeRate,"thaw: coupled pulse");
        if (n==48)
            check(previous.alive==pulse.alive && previous.feedingLinks==pulse.feedingLinks &&
                  std::abs(previous.biomassC-pulse.biomassC)<.01,"thaw: pulse resolution");
        previous=pulse;
        w.step(base,.25);
        check(w.read().returningLinks==0,"thaw: brief meal");
        for (int j=0;j<15;++j) w.step(base,1.);
        const auto recovered=w.read();
        check(recovered.returningLinks>0 && recovered.alive<=pulse.alive,
              "thaw: local meal recovery");
    }
    World gone(base,off);
    gone.step(dim,500.);
    gone.step(base,1000.);
    const auto dead=gone.read();
    check(dead.alive==0 && dead.feedingLinks==0 && dead.altLinks==0 &&
          dead.geoHeatJ==0 && dead.donorJ==0,"thaw: no spontaneous recolonization");
}
} // namespace thaw::web

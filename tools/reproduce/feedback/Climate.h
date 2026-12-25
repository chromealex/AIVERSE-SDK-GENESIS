// GPU-TWIN: exempt — optional scalar offline reference, outside SDK simulation.
#pragma once
#include "Web.h"
#include "../persistence/Cycle.h"

namespace feedback {
namespace n = persistence::nutrients;
namespace p = production::plants;
using persistence::check;
using persistence::oxygenPerC;

constexpr double ppm0 = 280, carbonPerPpm = 4.16, oxygenAir = 2.3e6;
struct Air {
    // Anomalies per m². Even for a fixed boundary, record the external
    // transfers for closure. Both columns see the same old atmosphere.
    persistence::Sum carbon, oxygen;
    double temperature = 0;
    double ratioC() const { return 1 + carbon.value/(ppm0*carbonPerPpm); }
    double ratioO() const { return 1 + oxygen.value/oxygenAir; }
    void advance(double dt, bool fixed, double fluxC, double fluxO) {
        const double target = fixed ? 0 : .8 * 5.35 * std::log(ratioC());
        temperature += -std::expm1(-dt/365.) * (target-temperature);
        carbon += fluxC;
        oxygen += fluxO;
        check(ratioC()>0 && ratioO()>0 && std::isfinite(temperature),"invalid atmosphere");
    }
};

struct Column : persistence::Patch {
    web::Genes genes{};
    web::Traits phenotype{};
    std::array<traits::Selection,2> gains{};
    double par=0, uva=0, uvb=0;
    double minimum=0, detritusEaten=0, reward=0, enzyme=0;
    void refresh() {
        for (int i=0;i<2;++i) phenotype[i] = traits::mean(genes[i]);
    }
};

inline Column read(std::istream& in, const char* expected) {
    std::string source;
    Column c;
    auto& s=c.nutrients;
    auto& h=c.animals;
    check((in>>source) && source==expected, "missing or reordered S8 source");
    for (double* x : {&c.par,&c.uva,&c.uvb,&s.dissolvedC,&s.dissolvedN,&s.dissolvedP,
                      &c.algae,&s.detritusC,&s.reducersC,&h.carbon[0],&h.carbon[1],
                      &h.algaeDamage,&h.damage[0],&h.damage[1],&c.oxygen})
        check((in>>*x) && std::isfinite(*x) && *x>=0, "invalid S8 field");
    check(c.algae>0 && c.par>0 && h.carbon[0]>0 && h.carbon[1]>0 &&
          std::max({h.algaeDamage,h.damage[0],h.damage[1]})<=1,"invalid S8 state");
    c.minimum=c.oxygen;
    return c;
}

struct Gas { double carbon, oxygen; };
inline Gas step(Column& c, const Air& air, double dt, double illumination, bool warm,
                bool fixed, bool versatile, bool symbiosis) {
    auto& s=c.nutrients;
    auto& h=c.animals;
    const auto& ph=c.phenotype;
    const double temp=air.temperature + (warm?8:0);
    // Linearised DIC response to atmospheric CO2 at constant buffering.
    const double targetC=24*(1 + ((fixed?1:air.ratioC())-1)/10);
    const double toWaterC=(targetC-s.dissolvedC)*(-std::expm1(-dt/30));
    s.dissolvedC+=toWaterC;
    const double targetO=8*(fixed?1:air.ratioO())*std::exp(-.02*temp)*(warm?.5:1);
    const double toWaterO=(targetO-c.oxygen)*(-std::expm1(-.5*dt));
    c.oxygen+=toWaterO;
    const double retained=persistence::animals::stress(h,dt,c.uva*illumination,c.uvb*illumination);
    const double stock=c.algae;
    double potential=0;
    if (illumination>0 && stock>0) {
        const double intercept=-std::expm1(std::log1p(-p::interception)*stock);
        const double effective=c.par*illumination*(intercept/(stock*p::interception));
        potential=p::evaluate(effective).grossGCm2Day*stock*retained*dt;
    }
    const double gross=n::fix(s,potential);
    const double algaeAsk=stock*24*p::respirationPerHour*dt;
    const double animalAsk=web::oxygenRequest(h,dt,ph,temp);
    const double totalAsk=algaeAsk+animalAsk+n::demand(s,dt);
    const double share=totalAsk>0?std::min(1.,(c.oxygen/oxygenPerC+gross)/totalAsk):1.;
    const double algaeResp=algaeAsk*share;
    const double before=s.detritusC;
    const auto recycled=n::recycle(s,dt,share);
    const double dead=stock*dt/p::replacementDays;
    c.algae+=gross-algaeResp-dead;
    // Diffusion-limited consumer uptake below 4 g/m³. Unused O2 stays dissolved.
    const double access=std::min(1., c.oxygen/4.);
    const auto f=web::advance(h,dt,c.algae,before-recycled.processedC,s.reducersC,
                              animalAsk*share*access,ph,temp,versatile,symbiosis);
    c.algae-=f.algaeC;
    s.detritusC-=f.detritusC;
    s.reducersC+=f.rewardC-f.enzymeC;
    n::deposit(s,dead+f.wasteC);
    n::respire(s,algaeResp+f.respiredC);
    for (int i=0;i<2;++i) c.gains[i]+=f.gain[i];
    c.detritusEaten+=f.detritusC;
    c.reward+=f.rewardC;
    c.enzyme+=f.enzymeC;
    const double respiration=algaeResp+f.respiredC+recycled.respiredC;
    c.fixed+=gross;
    c.respired+=respiration;
    c.oxygen+=oxygenPerC*(gross-respiration);
    check(c.oxygen>=-1e-12 && c.algae>=0 && s.dissolvedC>=0 && s.dissolvedN>=0 &&
          s.dissolvedP>=0 && s.reducersC>=0 && s.detritusC>=0 &&
          h.carbon[0]>=0 && h.carbon[1]>=0,"negative reservoir");
    c.oxygen=std::max(0.,c.oxygen);
    c.minimum=std::min(c.minimum,c.oxygen);
    return {-toWaterC,-toWaterO};
}

struct Pair {
    Column left,right;
    Air air;
    traits::Barrier barrier[2]{};
    double compatibility[2]{1,1}, flow[2]{}, maxAirK=0, migrated=0;
    int returns=0;
    std::array<persistence::Sum,7> means{};
    Pair(const Column& initial,bool swap,bool flip) : left(initial), right(initial) {
        for (auto c:{&left,&right}) {
            for (int i=0;i<2;++i) c->genes[i]=traits::founder(swap?1-i:i,flip);
            c->refresh();
        }
    }
    void annual(std::string_view scenario) {
        auto& l=left.animals;
        auto& r=right.animals;
        auto wasLeft=l.carbon, wasRight=r.carbon;
        const bool assortment=scenario!="random_mating";
        for (auto c:{&left,&right}) {
            for (int i=0;i<2;++i) {
                if (scenario!="fixed_traits" && c->animals.carbon[i]>0)
                    traits::evolve(c->genes[i],c->gains[i]);
                c->gains[i]={};
            }
        }
        const auto m=web::migrate(l,r,left.genes,right.genes,scenario!="no_migration",assortment);
        for (int i=0;i<2;++i) {
            returns+=(wasLeft[i]==0 && l.carbon[i]>0)+(wasRight[i]==0 && r.carbon[i]>0);
            migrated+=m.toRight[i]+m.toLeft[i];
            compatibility[i]=traits::compatibility(left.genes[i],right.genes[i],assortment);
            flow[i]=std::max(m.flowLeft[i],m.flowRight[i]);
            traits::observe(barrier[i],compatibility[i],flow[i],l.carbon[i]>0 && r.carbon[i]>0);
        }
        left.refresh();
        right.refresh();
    }
};

inline void output(std::ostream& out, const Pair& pair, const Column& input,
                   std::string_view name, int steps, int day) {
    const auto& l=pair.left;
    const auto& r=pair.right;
    const auto& air=pair.air;
    const auto initial=input.totals(), a=l.totals(), b=r.totals();
    const double dc=.5*(a.carbon+b.carbon)-initial.carbon+air.carbon.value;
    const double dn=.5*(a.nitrogen+b.nitrogen)-initial.nitrogen;
    const double dp=.5*(a.phosphorus+b.phosphorus)-initial.phosphorus;
    const double gross=.5*(l.fixed.value+r.fixed.value);
    const double resp=.5*(l.respired.value+r.respired.value);
    const double oxygen=.5*(l.oxygen+r.oxygen);
    const double ox=oxygen-input.oxygen+air.oxygen.value-oxygenPerC*(gross-resp);
    for(double d:{dc,dn,dp,ox}) check(std::abs(d)<1e-6,"budget drift");
    const auto& x=l.animals.carbon;
    const auto& y=r.animals.carbon;
    const auto& g=l.phenotype;
    const auto& h=r.phenotype;
    out<<name<<','<<steps<<','<<day;
    auto put=[&](double v){ check(std::isfinite(v),"nonfinite output"); out<<','<<v; };
    put(name=="fixed_air"?ppm0:ppm0*air.ratioC());
    put(air.oxygen.value); put(air.temperature); put(pair.maxAirK);
    put(.5*(l.algae+r.algae)); put(.5*(l.nutrients.detritusC+r.nutrients.detritusC));
    put(.5*(l.nutrients.reducersC+r.nutrients.reducersC)); put(oxygen);
    put(std::min(l.minimum,r.minimum));
    put(x[0]); put(y[0]); put(x[1]); put(y[1]);
    put((x[0]+y[0]==0)+(x[1]+y[1]==0)); put(pair.barrier[0].split+pair.barrier[1].split);
    put(pair.migrated); put(pair.returns); put(.5*(l.detritusEaten+r.detritusEaten));
    put(.5*(l.reward+r.reward)); put(.5*(l.enzyme+r.enzyme));
    put(gross); put(resp);
    put(g[0].diet); put(h[0].diet); put(g[1].diet); put(h[1].diet);
    put(.5*(g[0].hypoxia+h[0].hypoxia)); put(.5*(g[1].hypoxia+h[1].hypoxia));
    for (double v:{pair.compatibility[0],pair.compatibility[1],pair.flow[0],pair.flow[1],dc,dn,dp,ox})
        put(v);
    for (const auto& sum:pair.means) put(day==36500?sum.value/(3650*steps):-1);
    out<<'\n';
}

inline void run(std::ostream& out, std::string_view name, const Column& source, int steps) {
    auto has=[&](std::string_view label){ return name.find(label)!=name.npos; };
    Pair pair(source,has("swap"),has("flip"));
    const bool warm=has("warm"), dark=has("dark"), fixed=name=="fixed_air";
    const bool versatile=name!="algae_only", symbiosis=name!="no_symbiosis";
    const double dt=1./steps;
    int day=0;
    for (int stop:{1,30,180,365,730,3650,36500}) {
        while(day<stop) {
            for(int i=0;i<steps;++i) {
                const double light=i>=steps/2 ? 0 : dark && day<365 ? .002 : 2;
                const bool hot=warm && day<3650;
                const auto a=step(pair.left,pair.air,dt,light,hot,fixed,versatile,symbiosis);
                const auto b=step(pair.right,pair.air,dt,.25*light,hot,fixed,versatile,symbiosis);
                pair.air.advance(dt,fixed,.5*(a.carbon+b.carbon),.5*(a.oxygen+b.oxygen));
                pair.maxAirK=std::max(pair.maxAirK,std::abs(pair.air.temperature));
                if (day>=32850) {
                    const auto& l=pair.left;
                    const auto& r=pair.right;
                    int j=0;
                    for(double v:{.5*(l.algae+r.algae),.5*(l.nutrients.detritusC+r.nutrients.detritusC),
                                  .5*(l.nutrients.reducersC+r.nutrients.reducersC),
                                  l.animals.carbon[0],r.animals.carbon[0],
                                  l.animals.carbon[1],r.animals.carbon[1]})
                        pair.means[j++]+=v;
                }
            }
            if (++day%365==0) pair.annual(name);
        }
        output(out,pair,source,name,steps,day);
    }
}

inline void scan(std::istream& in,std::ostream& out,bool refine) {
    const auto solar=read(in,"solar"), near=read(in,"near"), miller=read(in,"miller");
    check((in>>std::ws).eof(),"trailing S8 input");
    out<<"case,steps,day,ppm,air_oxygen_delta,feedback_k,max_abs_k,algae,detritus,reducers,"
         "oxygen,min_o2,small_l,small_r,large_l,large_r,extinct,isolated,migrated,returns,"
         "eaten,reward,enzyme,gross,respired,diet_s_l,diet_s_r,diet_l_l,diet_l_r,hypoxia_s,"
         "hypoxia_l,compat_s,compat_l,flow_s,flow_l,error_c,error_n,error_p,error_o,"
         "mean_algae,mean_detritus,mean_reducers,mean_small_l,mean_small_r,"
         "mean_large_l,mean_large_r\n";
    for(std::string_view name:{"control","swapped","warm","warm_swap","dark",
                               "dark_swap","no_migration","no_symbiosis","algae_only","fixed_traits",
                               "random_mating","fixed_air","near","miller","control_flip",
                               "swapped_flip","warm_flip","warm_swap_flip","dark_flip","dark_swap_flip"})
        for(int steps:{4,8,16,32,64,128})
            if (refine==(steps>8)) run(out,name,name=="near"?near:name=="miller"?miller:solar,steps);
}

inline void verify() {
    traits::verify();
    web::verify();
    Air air;
    air.advance(1,false,ppm0*carbonPerPpm,0);
    check(air.temperature==0,"explicit mixing lag");
    air.advance(365,false,0,0);
    const double expected=.8*5.35*std::log(2.)*(1-std::exp(-1.));
    check(std::abs(air.temperature-expected)<1e-12,"CO2 doubling response");
    Air fixed;
    fixed.advance(1,true,1,1);
    fixed.advance(1,true,1,1);
    Column source;
    source.par=1e20;
    source.oxygen=8;
    source.minimum=8;
    source.nutrients.dissolvedC=24;
    Pair test(source,false,false);
    const auto first=step(test.left,Air{},.125,2,false,false,true,true);
    const auto second=step(test.left,Air{},.125,2,false,false,true,true);
    check(first.carbon==0 && second.carbon<0 && second.oxygen>0,
          "photosynthesis should draw carbon and release oxygen");
    check(fixed.temperature==0 && fixed.carbon.value==2,"passive ledger");
}
} // namespace feedback

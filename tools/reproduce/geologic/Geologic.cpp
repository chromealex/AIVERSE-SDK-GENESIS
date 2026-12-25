// GPU-TWIN: exempt — bounded offline investigation of geological stress.
#include "Climate.h"
#include "Generations.h"
#include "../regions/Geology.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <locale>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace geologic {
using climate::Forcing;
using climate::State;
using regions::geology::Event;
using std::string_view;

void require(bool ok) {
    if (!ok) throw std::invalid_argument("invalid experiment input or invariant");
}
double read(double lo, double hi) {
    double v;
    require((std::cin>>v) && std::isfinite(v) && lo<=v && v<=hi);
    return v;
}
Forcing load() {
    Forcing f{};
    f.windPa=read(0,1e-4);
    for (double& v:f.fluxWm2) v=read(0,1e5);
    for (double& v:f.par) v=read(0,1e25);
    return f;
}

State initial(const Forcing& f,double age,double trans,double albedo) {
    auto state=climate::setup(f,age);
    climate::step(state,f,age,0,1,10000,trans,albedo,0);
    return state;
}
void grid(std::ostream& out,const Forcing& f) {
    out<<"transport,albedo,cell,temp_c\n";
    for (int i=2;i<=8;++i) for (int j=13;j<=17;++j) {
        const auto s=initial(f,0,i*.25,j/50.);
        for (size_t k=0;k<s.tempC.size();++k)
            out<<i*.25<<','<<j/50.<<','<<k<<','<<s.tempC[k]<<'\n';
    }
}

void wind(std::ostream& out,Forcing f,string_view system,double trans,double albedo) {
    const auto base=initial(f,0,trans,albedo);
    for (const auto& test:std::array<std::array<double,2>,7>{{
            {0,0},{.0001,0},{.01,0},{1,0},{.01,3.1e-6},{.01,31e-6},{.01,-1}}}) {
        auto z=base;
        auto air=f;
        if (test[1]<0) air.windPa=0;
        const double field=std::max(0.,test[1]);
        climate::step(z,air,0,0,1,1e6,trans,albedo,test[0],field);
        out<<system<<','<<air.windPa<<','<<test[0]<<','<<field<<','<<z.obstacleR<<','
           <<z.incidentW<<','<<z.windKgS<<','<<z.escapeKgS<<','<<z.actualKgS<<','
           <<base.massKg<<','<<z.lostKg<<','<<z.massKg<<'\n';
    }
}

gen::Environment environment(const State& s) {
    return {s.waterC,s.oxygenMgL,s.meanPAR};
}
gen::Config configure(string_view variant,int seed) {
    gen::Config c;
    c.seed=seed;
    c.cost=variant!="no_cost";
    c.evolve=variant!="fixed";
    c.drift=c.evolve && variant!="no_drift";
    c.mutationScale=c.evolve && variant!="no_mutation" ? 1 : 0;
    c.speed=variant=="slow" ? .5 : variant=="fast" ? 2 : 1;
    return c;
}

// Integral from 0 to x of a symmetric triangular pulse, unit peak.
double triangle(double x) {
    return x<.5 ? x*x : .5-(1-x)*(1-x);
}
double mean(const climate::Grid& g) {
    return std::accumulate(g.begin(),g.end(),0.)/g.size();
}

void run(std::ostream& out,const Forcing& f,const Event& e,string_view duration,double years,
         int blocks,string_view climateCase,bool forced,double trans,double albedo) {
    if (climateCase=="no_transport") trans=0;
    auto s=initial(f,e.ageMa,trans,albedo);
    const auto env=environment(s);
    std::vector<string_view> variants;
    if (climateCase=="base") {
        variants={"full","fixed"};
        if (blocks==64) variants.insert(variants.end(),{"no_mutation","no_cost","no_drift","slow","fast"});
    } else variants={climateCase};
    std::vector<gen::World> world;
    world.reserve(4*variants.size());
    for (const auto variant:variants)
        for (int i=1;i<=4;++i) world.emplace_back(env,configure(variant,i));
    const double efficiency=climateCase=="no_erosion" ? 0 : .01;
    const double initialMass=s.massKg;
    const auto initialCarbon=world.front().read().biomassC;
    double prior=0,integrated=0,maxResidual=0,clippedYears=0;
    for (int i=0;i<=blocks;++i) {
        const double t=1+(years-1)*i/blocks;
        const double area=years*(triangle(t/years)-triangle(prior/years));
        integrated+=area;
        const double dt=t-prior;
        const double anomaly=forced ? e.deltaK*area/dt : 0;
        const double light=forced && i==0 ? e.lightFraction : 1;
        climate::step(s,f,e.ageMa,anomaly,light,dt,trans,albedo,efficiency);
        maxResidual=std::max(maxResidual,std::abs(s.heatResidualWm2));
        const auto clipped=std::count_if(s.tempC.begin(),s.tempC.end(),
                                        [](double x){return x<0 || x>40;});
        clippedYears+=dt*clipped;
        const auto now=environment(s);
        for (size_t j=0;j<world.size();++j) {
            const auto variant=variants[j/4];
            const auto seed=1+j%4;
            auto& w=world[j];
            w.step(now,dt);
            if (i% (blocks/4)!=0) continue;
            const auto v=w.read();
            out<<e.id<<','<<duration<<','<<years<<','<<blocks<<','<<variant<<','<<forced
               <<','<<seed<<','<<i<<','<<t<<','<<anomaly<<','<<light<<','<<mean(s.tempC)
               <<','<<mean(s.waterC)<<','<<mean(s.oxygenMgL)<<','<<mean(s.meanPAR)
               <<','<<clipped<<','<<clippedYears/(t*256)<<','<<maxResidual<<','
               <<initialMass<<','<<s.massKg<<','<<s.lostKg<<','<<v.alive<<','<<v.biomassC
               <<','<<v.diversity<<','<<v.adaptationC<<','<<v.assimilatedC<<','<<v.otherLossC
               <<','<<initialCarbon<<','<<v.budgetErrorC<<'\n';
        }
        prior=t;
    }
    require(std::abs(integrated/years-.5)<1e-12 && std::abs(prior-years)<1e-8);
}

void scan(std::ostream& out,const Forcing& sun,const Forcing& binary,double trans,double albedo) {
    out<<"[wind]\nsystem,pressure_pa,efficiency,field_t,obstacle_r,incident_w,wind_kg_s,"
          "escape_kg_s,actual_kg_s,initial_kg,lost_kg,final_kg\n";
    wind(out,sun,"solar",trans,albedo);
    wind(out,binary,"kepler16",trans,albedo);
    out<<"[series]\nevent,duration,years,blocks,variant,forced,seed,block,elapsed_years,"
          "forcing_k,light,temp_c,water_c,oxygen_mg_l,par_m2_s,clipped_cells,clipped_fraction,"
          "max_heat_residual_w_m2,initial_kg,air_kg,lost_kg,alive,biomass_c,diversity,"
          "adaptation_c,assimilated_c,other_loss_c,initial_c,budget_error_c\n";
    for (const Event& e:regions::geology::events)
        for (string_view duration:{"short","nominal","long"}) {
            const double years=duration=="short" ? 1000 : duration=="long" ? 1e6 : e.durationKyr*1000;
            for (int blocks:{64,128})
                for (string_view v:{"base","no_transport","no_erosion"}) {
                    if (v!="base" && (blocks!=64 || duration!="nominal")) continue;
                    for (bool forced:{false,true})
                        run(out,sun,e,duration,years,blocks,v,forced,trans,albedo);
                }
        }
}

void verify() {
    climate::verify();
    gen::verify();
    regions::geology::verify();
    require(triangle(1)==.5 && triangle(.5)==.25 && triangle(.25)+triangle(.75)==.5);
    require(!configure("fixed",1).evolve && !configure("fixed",2).drift &&
            configure("fixed",3).mutationScale==0 && configure("fixed",4).cost);
}
} // namespace geologic

int main(int argc,char** argv) {
    using namespace geologic;
    try {
        const string_view mode=argc==2 ? argv[1] : "";
        std::cin.imbue(std::locale::classic());
        std::ostringstream data;
        data.imbue(std::locale::classic());
        data<<std::setprecision(17);
        if (mode=="--verify") verify();
        else if (mode=="--grid" || mode=="--scan") {
            const auto sun=load();
            if (mode=="--grid") {
                require((std::cin>>std::ws).eof());
                grid(data,sun);
            } else {
                const auto binary=load();
                const auto trans=geologic::read(.5,2);
                const auto albedo=geologic::read(.26,.34);
                require((std::cin>>std::ws).eof());
                scan(data,sun,binary,trans,albedo);
            }
        } else throw std::invalid_argument("use --verify, --grid or --scan");
        std::cout<<data.str();
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Geological study failed: "<<e.what()<<'\n';
        return 1;
    }
}

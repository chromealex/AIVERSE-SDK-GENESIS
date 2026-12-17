// GPU-TWIN: exempt — optional offline ecological experiment.
#include "../crises/Pulse.h"
#include "Layers.h"
#include "Web.h"
#include <iomanip>
#include <iostream>
#include <sstream>

namespace refugia {
using crises::ensure;
using crises::mean;
using crises::Grid;
using std::string_view;

constexpr string_view variants[]={"full","no_access","no_vent","neither","cluster",
    "no_switch","no_migration","half_transfer","double_transfer","half_mix","double_mix"};

Grid mask(bool clustered) {
    Grid map{};
    for (int i=0;i<256;++i) {
        const int col=i%16;
        map[i]=clustered ? col>=6 && col<=9 : (col-i/32)%4==0;
    }
    return map;
}

web::Environment environment(const ocean::State& sea,const crises::Point& p,const Grid& access) {
    web::Environment result{};
    result.refuge=access;
    for (int i=0;i<2;++i) {
        const auto& a=sea.layers[i];
        result.layers[i]={a.tempC,a.oxygenMgL,i==0 ? p.climate.meanPAR : Grid{},
                          a.calcifierStress,a.sulfideStress};
    }
    return result;
}

double carbon(const ocean::State& s) {
    return 1025*12*(50*mean(s.layers[0].dicMolKg)+450*mean(s.layers[1].dicMolKg))+
           mean(s.sedimentGCm2)+mean(s.buriedGCm2);
}
double oxygen(const ocean::State& s) {
    const auto inventory=[](const auto& a) { return mean(a.oxygenMgL)-2*mean(a.sulfideMgL); };
    return 50*inventory(s.layers[0])+450*inventory(s.layers[1]);
}
struct Ledger {
    double c0=0,o0=0,gasC=0,gasO=0,deposits=0,organic=0,recycled=0,err=0;
    void add(const ocean::State& s,double exportC) {
        gasC+=s.gasGCm2;
        gasO+=s.gasGO2m2;
        deposits+=s.depositedGCm2;
        organic+=s.organicGCm2;
        recycled+=s.recycledGCm2;
        const double deltaC=carbon(s)-c0-gasC;
        const double deltaO=oxygen(s)-o0-gasO-(organic-recycled)*32/12;
        err=std::max({err,s.carbonResidual,s.oxygenResidual,std::abs(deltaC)/std::max(1.,organic),
                      std::abs(deltaO)/std::max(1.,organic*32/12),
                      std::abs(s.organicGCm2-exportC)/std::max(1.,exportC)});
        ensure(err<1e-8);
    }
};
struct Sample {
    web::Result bio;
    int switches;
};
struct Trial {
    std::array<std::vector<Sample>,4> trials;
    std::ostringstream ocean,winter;
};

Trial simulate(const crises::History& h,crises::Event event,int n,string_view v,bool forced) {
    const Grid m=mask(v=="cluster");
    const Grid vent=v=="no_vent" || v=="neither" ? Grid{} : m;
    const Grid access=v=="no_access" || v=="neither" ? Grid{} : m;
    const double transfer=v=="half_transfer" ? .5 : v=="double_transfer" ? 2 : 1;
    const double mix=v=="half_mix" ? .5 : v=="double_mix" ? 2 : 1;
    const auto& p0=h.front();
    auto sea=ocean::setup(p0.climate,event.ageMa,p0.ppm);
    const auto initial=web::exportRate(environment(sea,p0,access));
    ocean::step(sea,p0.climate,event.ageMa,p0.ppm,initial,10000,vent,transfer,mix);
    sea.buriedGCm2.fill(0);
    Ledger budget{carbon(sea),oxygen(sea)};
    const auto reference=environment(sea,p0,access);
    Trial result{};
    std::vector<web::World> worlds;
    for (std::uint64_t seed=1;seed<=4;++seed)
        worlds.emplace_back(environment(sea,p0,access),web::Config{v!="no_switch",v!="no_migration",seed});

    for (std::size_t j=0;j<h.size();++j) {
        const auto& p=h[j];
        const double dt=j ? p.year-h[j-1].year : 0.;
        // Surface supply depends only on current PAR. Both recipients see
        // exactly this interval, including during abrupt light changes.
        const auto supply=web::exportRate(environment(sea,p,access));
        if (j) {
            ocean::step(sea,p.climate,event.ageMa,p.ppm,supply,dt,vent,transfer,mix);
            budget.add(sea,mean(supply)*dt);
        }
        auto e=environment(sea,p,access);
        // Post-run diagnostic. Leave physical conditions and all other
        // ecological drivers unchanged, including temperature-derived O2.
        if (v=="fixed_temperature") for (int k=0;k<2;++k)
            e.layers[k].tempC=reference.layers[k].tempC;
        // Post-run diagnostic of physical exposure, independent of the
        // four repeated sets of founders. The range of a species can
        // extend beyond the latitude of its anchor.
        if (event.id=="kpg" && v=="full" && n==1 && p.year<=20) for (int polar:{0,1}) {
            auto& out=result.winter;
            out<<std::setprecision(17)<<forced<<','<<p.year<<','<<polar;
            const auto summarize=[&](const Grid& g) {
                double sum=0;
                int count=0;
                for (int i=0;i<256;++i) {
                    const int row=i/16;
                    if (polar ? row==0 || row==15 : row>=6 && row<=9) {
                        ++count;
                        sum+=g[i];
                    }
                }
                out<<','<<sum/count;
            };
            summarize(p.climate.tempC);
            summarize(p.climate.waterC);
            summarize(sea.layers[1].tempC);
            summarize(p.climate.meanPAR);
            summarize(supply);
            summarize(sea.layers[0].oxygenMgL);
            summarize(sea.layers[1].oxygenMgL);
            out<<'\n';
        }
        for (int i=0;i<4;++i) {
            if (j) {
                // In the diagnostic, update the network twice per original
                // block but allow dispersal only at its original endpoint.
                const double move=v=="fixed_calendar" ? (j%2 ? 0. : p.year-h[j-2].year) : dt;
                ensure(worlds[i].step(e,dt,move)==supply);
            }
            const auto b=worlds[i].read();
            auto& t=result.trials[i];
            ensure(!j || t.back().bio.alive>=b.alive);
            ensure(std::abs(b.organicC/256-budget.organic)<=1e-9*std::max(1.,budget.organic));
            t.push_back({b,b.switches+(j ? t.back().switches : 0)});
        }
        if (j==0 || j+1==h.size() || ((v=="full" || v=="fixed_temperature") && n==1 && (j%16==0 || p.year==1 || p.year==300000))) {
            auto& o=result.ocean;
            o<<std::setprecision(17)<<event.id<<','<<v<<','<<n<<','<<forced<<','<<p.year;
            for (const auto& l:sea.layers)
                o<<','<<mean(l.oxygenMgL)<<','<<std::count(l.oxygenMgL.begin(),l.oxygenMgL.end(),0.)
                 <<','<<mean(l.sulfideMgL)<<','<<mean(l.pH)<<','<<mean(l.tempC);
            o<<','<<carbon(sea)<<','<<oxygen(sea)<<','<<budget.gasC<<','<<budget.gasO<<','
             <<budget.organic<<','<<budget.recycled<<','<<budget.deposits<<','<<mean(sea.sedimentGCm2)
             <<','<<mean(sea.buriedGCm2)<<','<<budget.err<<'\n';
        }
    }
    return result;
}

struct Tables {
    std::ostringstream trials,ocean,latitude,trajectory,winter;
    Tables() {
        trials<<std::setprecision(17)<<"event,variant,n,forced,year,seed,alive,occupied,links,biomass,basal,mid,top,"
            "upper,other,top_upper,top_other,upper_links,other_links,arrivals,established,transient,"
            "restored,switch_steps,moved_c,settled_c,lost_c,export_c,viable\n";
        ocean<<"event,variant,n,forced,year,surface_o2,surface_anoxic,surface_s,surface_ph,surface_c,"
            "deep_o2,deep_anoxic,deep_s,deep_ph,deep_c,total_carbon,redox,gas_c,gas_o,organic_c,"
            "recycled_c,deposits_c,sediment_c,buried_c,max_error\n";
        winter<<"forced,year,polar,surface_c,water_c,deep_c,par,export_rate,surface_o2,deep_o2\n";
        trajectory<<std::setprecision(17)<<"event,variant,n,forced,year,seed,alive,links,biomass\n";
        latitude<<"event,variant,n,forced,year,seed,row,basal,mid,top\n";
    }

    void add(const Trial& t,const crises::History& h,crises::Event event,int n,string_view v,bool forced) {
        ocean<<t.ocean.str();
        winter<<t.winter.str();
        for (int i=0;i<4;++i) {
            const auto& run=t.trials[i];
            for (std::size_t j=0;j<run.size();++j) {
                const auto& b=run[j].bio;
                const double y=h[j].year;
                const auto key=[&](auto& o) {o<<event.id<<','<<v<<','<<n<<','<<forced<<','<<y<<','<<i+1;};
                if (v=="full" || v=="fixed_calendar") {
                    key(trajectory);
                    trajectory<<','<<b.alive<<','<<b.links<<','<<b.biomassC<<'\n';
                }
                if (y==1e6 || y==300000 || y==0 || y==1) {
                    key(trials);
                    const bool viable=b.alive>=128 && b.localTop[0]>0 && b.localTop[1]>0;
                    trials<<','<<b.alive<<','<<b.occupied<<','<<b.links<<','<<b.biomassC;
                    for (int x:b.survivors) trials<<','<<x;
                    for (auto pair:{b.local,b.localTop,b.activeLinks}) trials<<','<<pair[0]<<','<<pair[1];
                    trials<<','<<b.recolonizations<<','<<b.established<<','<<b.transient<<','<<b.restoredLinks
                          <<','<<run[j].switches<<','<<b.movedC<<','<<b.settledC<<','<<b.lostC<<','
                          <<b.organicC<<','<<viable<<'\n';
                }
                if ((y==1e6 || y==0) && event.id=="kpg") for (int row=0;row<16;++row) {
                    key(latitude);
                    latitude<<','<<row;
                    for (const auto& tier:b.latitude) latitude<<','<<tier[row];
                    latitude<<'\n';
                }
            }
        }
    }
};

void scan(const crises::Background& b,bool controls) {
    Tables tables;
    for (bool forced:{false,true}) {
        if (forced && controls) break;
        for (int i=0;i<3;++i) for (int n:{1,2}) {
            const auto e=crises::events[i];
            const auto h=crises::climate(b,e,n,forced,forced);
            for (auto v:variants) if (n==1 || v=="full")
                tables.add(simulate(h,e,n,v,forced),h,e,n,v,forced);
            if (n==1 && e.id=="kpg")
                tables.add(simulate(h,e,n,"fixed_temperature",forced),h,e,n,"fixed_temperature",forced);
            if (n==2) tables.add(simulate(h,e,n,"fixed_calendar",forced),h,e,n,"fixed_calendar",forced);
        }
    }
    std::cout<<"[trials]\n"<<tables.trials.str()<<"[ocean]\n"<<tables.ocean.str()
             <<"[latitude]\n"<<tables.latitude.str()<<"[trajectory]\n"<<tables.trajectory.str()<<"[winter]\n"<<tables.winter.str();
}

void verify() {
    crises::verifyPhysics();
    ocean::verify();
    web::verify();
    for (bool clustered:{false,true}) {
        auto m=mask(clustered);
        for (int row=0;row<16;++row)
            ensure(std::count(m.begin()+16*row,m.begin()+16*row+16,1.)==4);
    }
}
} // namespace refugia

int main(int argc,char** argv) {
    using namespace refugia;
    try {
        const string_view mode=argc==2 ? argv[1] : "";
        if (mode=="--verify") verify();
        else if (mode=="--controls" || mode=="--scan") {
            crises::Background b{};
            std::cin.imbue(std::locale::classic());
            const auto input=[](double& v,double max) {
                ensure((std::cin>>v) && std::isfinite(v) && v>=0 && v<=max);
            };
            input(b.forcing.windPa,1e-4);
            for (auto& v:b.forcing.fluxWm2) input(v,1e5);
            for (auto& v:b.forcing.par) input(v,1e25);
            input(b.transport,2);
            input(b.albedo,1);
            ensure((std::cin>>std::ws).eof());
            scan(b,mode=="--controls");
        } else throw std::invalid_argument("use --verify, --controls or --scan");
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Refuge replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

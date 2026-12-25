// GPU-TWIN: exempt — optional offline experiment for paired scenarios.
#include "Pulse.h"
#include "Winter.h"
#include "Ocean.h"
#include "Cascades.h"
#include <iostream>
#include <iomanip>
#include <locale>
#include <sstream>

namespace crises {
constexpr string_view alternatives[]{"full","no_carbon","no_dust","no_acid","no_sulfide",
                                     "no_anoxia","no_cascades","no_drift","no_mutation"};

struct Sample {
    web::Result bio;
    double ph,omega,oxygen,sulfide,h2s,anoxia,bounded,residual;
    double applied,deeper,transferError;
};
using Population=std::vector<Sample>;
struct Tables {
    std::ostringstream profiles,pairs,paths;
    Tables() {
        for (auto p:{&profiles,&pairs,&paths}) {
            p->imbue(std::locale::classic());
            *p<<std::setprecision(17);
        }
        profiles<<"event,refinement,year,input_pg_c,air_pg_c,sink_pg_c,co2_ppm,greenhouse_w_m2,"
                  "light,control_c,forced_c,heat_residual_w_m2,air_lost_kg,ph,omega,oxygen_mg_l,"
                  "sulfide_mg_s_l,h2s_um,anoxia,bounded,residual\n";
        pairs<<"event,refinement,variant,seed,base_alive,alive,primary,secondary,bottlenecks,"
               "mass_recovered,marker_loss,marker_recovered,base_g_c,g_c,neutral,founder_h,"
               "mass_ratio_min,mass_low_year,mass_return_year,h_ratio_min,h_low_year,h_return_year,"
               "base_grazers,base_mid,base_top,grazers,mid,top,export_c,peak_secondary,peak_anoxia,"
               "peak_sulfide_mg_s_l,min_ph,peak_h2s_um,max_residual\n";
        paths<<"event,refinement,seed,forced,year,alive,grazers,mid,top,bottom_c,mid_c,top_c,"
               "primary,secondary,biomass_c,diversity,min_diversity,neutral,founder_h,bottlenecks,"
               "mass_recovered,marker_loss,marker_recovered,organic_c\n";
    }
    void write(std::ostream& out) const {
        out<<"[profiles]\n"<<profiles.str()<<"[pairs]\n"<<pairs.str()<<"[paths]\n"<<paths.str();
    }
};

inline web::Environment environment(const Point& p,const ocean::State& s,string_view v) {
    return {p.climate.waterC,v=="no_anoxia"? p.climate.oxygenMgL:s.oxygenMgL,
            p.climate.meanPAR,s.calcifierStress,s.sulfideStress};
}

Population biology(const History& path,Event e,string_view v,int seed,double share=-1) {
    const web::Config config{v!="no_cascades",v!="no_drift",v=="no_mutation" ? 0. : 1.,
                             static_cast<std::uint64_t>(seed)};
    auto water=ocean::setup(path[0].climate,e.ageMa,path[0].ppm);
    Grid rate=web::exportRate(environment(path[0],water,v));
    const auto step=[&](const Point& p,double years) {
        Grid organic=rate;
        if (share>=0) for (auto& x:organic) x*=share;
        ocean::step(water,p.climate,e.ageMa,p.ppm,organic,years,v!="no_acid",
                    v!="no_sulfide",v!="no_anoxia");
    };
    step(path[0],10000);
    web::World world(environment(path[0],water,v),config);
    Population trajectory;
    double applied=0,deeper=0,transferError=0;
    trajectory.reserve(path.size());
    for (size_t j=0;j<path.size();++j) {
        if (j>0) {
            const double dt=path[j].year-path[j-1].year;
            if (share>=0) rate=web::exportRate(environment(path[j],water,v));
            step(path[j],dt);
            rate=world.step(environment(path[j],water,v),dt);
            const double supply=mean(rate)*dt;
            const double removed=(share<0 ? 0 : (1-share)*supply);
            applied+=water.organicGCm2;
            deeper+=removed;
            transferError=std::max(transferError,std::abs(supply-water.organicGCm2-removed)/
                                   std::max(1.,supply));
        }
        const auto bio=world.read();
        if (share>=0) ensure(transferError<1e-10 && std::abs((applied+deeper)*256-bio.organicC)
                            <=1e-9*std::max(1.,bio.organicC));
        ensure(bio.alive+bio.primary+bio.secondary==256 &&
               (j==0 || bio.alive<=trajectory.back().bio.alive));
        const double residual=std::max({water.oxygenResidual,water.sulfurResidual,water.carbonResidual});
        ensure(residual<1e-8);
        trajectory.push_back({bio,mean(water.pH),mean(water.omega),mean(water.oxygenMgL),
            mean(water.sulfideMgL),mean(water.h2sMicromolar),mean(water.anoxicFraction),
            water.boundedFraction,residual,256*applied,256*deeper,transferError});
    }
    return trajectory;
}

// Negative sentinel years distinguish no depression (-1), incomplete
// recovery (-2) and loss of the reference population (-3).
struct Recovery { double minimum=1,low=-1,restored=-1; };
template<class Measure>
Recovery recovery(const History& h,const Population& a,const Population& b,Measure measure) {
    Recovery r;
    for (size_t j=0;j<a.size();++j) {
        const double base=measure(a[j].bio);
        if (!(base>0)) return {-3,-3,-3};
        const double ratio=measure(b[j].bio)/base;
        if (ratio<r.minimum) {
            r.minimum=ratio;
            if (ratio<.90) { r.low=h[j].year; r.restored=-2; }
        }
        if (r.restored==-2 && ratio>=.90) r.restored=h[j].year;
    }
    return r;
}

void archive(Tables& t,Event e,int n,string_view v,int seed,const History& base,
             const History& test,const Population& a,const Population& b,bool snapshots=true) {
    int peak=0;
    double anoxia=0,sulfide=0,h2s=0,ph=14,residual=0;
    for (size_t j=0;j<test.size();++j) {
        const auto& w=b[j];
        const auto& p=test[j];
        peak=std::max(peak,w.bio.secondary);
        anoxia=std::max(anoxia,w.anoxia);
        sulfide=std::max(sulfide,w.sulfide);
        h2s=std::max(h2s,w.h2s);
        ph=std::min(ph,w.ph);
        residual=std::max({residual,w.residual,a[j].residual});
        if (v!="full" || !snapshots) continue;
        if (seed==1) {
            t.profiles<<e.id<<','<<n<<','<<p.year<<','<<p.carbon.total<<','<<p.carbon.air<<','
                      <<p.carbon.sink<<','<<p.ppm<<','<<p.radiative<<','<<p.light<<','
                      <<mean(base[j].climate.tempC)<<','<<mean(p.climate.tempC)<<','
                      <<p.climate.heatResidualWm2<<','<<p.climate.lostKg<<','<<w.ph<<','<<w.omega
                      <<','<<w.oxygen<<','<<w.sulfide<<','<<w.h2s<<','<<w.anoxia<<','
                      <<w.bounded<<','<<w.residual<<'\n';
        }
        // Keep reporting snapshots small. Recovery uses every block above.
        if (p.year==0 || p.year==1 || p.year==2 || p.year==5 || p.year==10 ||
            p.year==20 || p.year==50000 || p.year==100000 || p.year==300000 ||
            p.year==500000 || p.year==1e6 || j%(16*n)==0)
            for (int forced:{0,1}) {
                const auto& r=forced?w.bio:a[j].bio;
                t.paths<<e.id<<','<<n<<','<<seed<<','<<forced<<','<<p.year<<','<<r.alive;
                for (auto count:r.survivors) t.paths<<','<<count;
                for (auto value:r.biomass) t.paths<<','<<value;
                t.paths<<','<<r.primary<<','<<r.secondary<<','<<r.biomassC<<','<<r.diversity<<','
                       <<r.minDiversity<<','<<r.neutral<<','<<r.founderDiversity<<','<<r.bottlenecks
                       <<','<<r.biomassRecovered<<','<<r.geneticLoss<<','<<r.geneticRecovered
                       <<','<<r.organicC<<'\n';
            }
    }
    const auto& x=a.back().bio;
    const auto& y=b.back().bio;
    t.pairs<<e.id<<','<<n<<','<<v<<','<<seed<<','<<x.alive<<','<<y.alive<<','<<y.primary
           <<','<<y.secondary<<','<<y.bottlenecks<<','<<y.biomassRecovered<<','<<y.geneticLoss
           <<','<<y.geneticRecovered<<','<<x.biomassC<<','<<y.biomassC<<','<<y.neutral<<','<<y.founderDiversity;
    for (const auto key:{&web::Result::biomassC,&web::Result::founderDiversity}) {
        const auto r=recovery(test,a,b,[=](const auto& state){return state.*key;});
        t.pairs<<','<<r.minimum<<','<<r.low<<','<<r.restored;
    }
    for (int value:x.survivors) t.pairs<<','<<value;
    for (int value:y.survivors) t.pairs<<','<<value;
    t.pairs<<','<<y.organicC<<','<<peak<<','<<anoxia<<','<<sulfide<<','<<ph<<','<<h2s<<','<<residual<<'\n';
}

void scan(std::ostream& out,const Background& in) {
    Tables tables;
    for (const auto e:events) for (int n:{1,2}) {
        const auto base=climate(in,e,n,false,false);
        const auto full=climate(in,e,n,true,true);
        const auto carbon=e.dust>0 && e.pgC>0 && n==1 ? climate(in,e,n,true,false):History{};
        const auto dust=e.dust>0 && e.pgC>0 && n==1 ? climate(in,e,n,false,true):History{};
        for (int seed=1;seed<=4;++seed) {
            const auto background=biology(base,e,"full",seed);
            const auto perturbed=biology(full,e,"full",seed);
            archive(tables,e,n,"full",seed,base,full,background,perturbed);
            if (n==2) continue;
            for (auto v:alternatives) {
                if (v=="full") continue;
                if (v=="no_carbon" || v=="no_dust") {
                    const bool gas=v=="no_dust" && e.pgC>0;
                    const bool shade=v=="no_carbon" && e.dust>0;
                    const auto& path=!(gas || shade) ? base :
                        (e.dust==0 || e.pgC==0) ? full : gas ? carbon : dust;
                    const auto trial=biology(path,e,v,seed);
                    archive(tables,e,n,v,seed,base,path,background,trial);
                } else {
                    const auto a=biology(base,e,v,seed);
                    const auto b=biology(full,e,v,seed);
                    archive(tables,e,n,v,seed,base,full,a,b);
                }
            }
        }
    }
    tables.write(out);
}

void diagnose(std::ostream& out,const Background& in) {
    out<<std::setprecision(17)<<"[winter]\n";
    winter(in,out);
    Tables t;
    out<<"[retention]\nretention,applied_g_c,deeper_g_c,supply_g_c,max_step_error,initial_oxygen,"
          "initial_anoxic,initial_sulfide,bottom_return,mid_return,top_return,base_bottom_300k,base_predator_300k,bottom_300k,predator_300k,"
       <<t.pairs.str();
    for (const auto e:events) for (int n:{1,2}) {
        const auto base=climate(in,e,n,false,false);
        const auto full=climate(in,e,n,true,true);
        const auto at300=std::find_if(base.begin(),base.end(),[](auto& p){return p.year==300000;})-base.begin();
        const auto carbon=e.dust>0 && e.pgC>0 && n==1 ? climate(in,e,n,true,false):History{};
        const auto dust=e.dust>0 && e.pgC>0 && n==1 ? climate(in,e,n,false,true):History{};
        for (double share:{0.,.10,.25,.50,1.}) for (int seed=1;seed<=4;++seed)
            for (string_view v:{"full","no_acid","no_sulfide","no_anoxia","no_cascades","no_carbon","no_dust"}) {
                if (v!="full" && (n==2 || (share!=.1 && share!=.25))) continue;
                const auto a=biology(base,e,v,seed,share);
                const auto& path=v=="no_carbon" ? (e.dust==0 ? base : e.pgC==0 ? full : dust)
                                : v=="no_dust" ? (e.pgC==0 ? base : e.dust==0 ? full : carbon) : full;
                const auto b=biology(path,e,v,seed,share);
                const auto& z=b.back();
                out<<share<<','<<z.applied<<','<<z.deeper<<','<<z.bio.organicC<<','<<z.transferError<<','
                   <<b.front().oxygen<<','<<b.front().anoxia<<','<<b.front().sulfide;
                for (int level=0;level<3;++level) {
                    const auto metric=[=](const auto& state){return state.biomass[level];};
                    const auto r=recovery(full,a,b,metric);
                    // Exclude missing controls and lineages lost before the endpoint.
                    const auto when=r.restored==-3 ? -3. : metric(z.bio)<=0 ? -4. : r.restored;
                    out<<','<<when;
                }
                for (auto r:{a[at300].bio,b[at300].bio})
                    out<<','<<r.survivors[0]<<','<<r.survivors[1]+r.survivors[2];
                t.pairs.str("");
                archive(t,e,n,v,seed,base,path,a,b,false);
                out<<','<<t.pairs.str();
            }
    }
}
} // namespace crises

int main(int argc,char** argv) {
    using namespace crises;
    try {
        const string_view mode=argc==2 ? argv[1] : "";
        if (mode=="--verify") { verifyPhysics(); ocean::verify(); web::verify(); }
        else if (mode=="--lagged" || mode=="--sync") {
            Background b{};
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
            std::ostringstream result;
            result.imbue(std::locale::classic());
            if (mode=="--lagged") scan(result,b);
            else diagnose(result,b);
            std::cout<<result.str();
        } else throw std::invalid_argument("use --verify, --sync or --lagged");
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Crisis replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

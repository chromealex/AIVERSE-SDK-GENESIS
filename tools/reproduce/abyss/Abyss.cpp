// GPU-TWIN: exempt — optional offline satellite scenarios.
#include "Ocean.h"
#include "Orbits.h"
#include "Vents.h"
#include <iostream>
#include <map>
#include <string_view>

namespace abyss {
using ocean::check;
using std::string_view;
constexpr string_view names[]={"io","europa","ganymede","callisto","enceladus"};
constexpr string_view variants[]={"full","no_resonance","no_torque","weak_tides","strong_tides",
    "low_rock","high_rock","no_radio","no_pressure","fresh","salty",
    "no_volcanism","no_hydro","no_exchange","no_radiolysis","slow","fast","low_donors","high_donors",
    "low_surface","high_surface","stress_min","stress_max",
    "strong_no_volcanism","strong_no_hydro","no_pressure_energy"};
constexpr double surface[]={110,100,110,134,75};
constexpr double yearS=31557600;

struct Output {
    std::ostringstream paths,orbits,transport;
    Output() {
        transport<<std::setprecision(17)<<"body,n,ice_m,path_m,source_kg_s,delivery_kg_s,flow_ratio,"
          "hydro_w,chemical_w,usable_w,power_ratio\n";
        paths<<std::setprecision(17)<<"body,variant,n,bins,year,axis_m,e,tidal_w,core_w,mantle_w,ocean_w,"
          "ice_w,radio_w,exchange_w,tidal_j,radius_m,depth_m,floor_mpa,ice_m,liquid_m,deep_ice_m,"
          "water_k,salinity_g_kg,liquid_kg,salt_kg,trapped_kg,loss_w,energy_j,heat_j,loss_j,"
          "volcanic_w,hydro_w,vent_kg_s,chemical_w,usable_w,carbon_kg_yr,source_kg_yr,delivery_kg_yr,"
          "used_kg_yr,lost_kg_yr,ice_o2_kg,ocean_o2_kg,donor_j,donor_loss_w,produced_kg,delivered_kg,"
          "reacted_kg,lost_kg,generated_j,used_j,lost_j,carbon_kg,wet,contact,powered,"
          "wet_years,contact_years,powered_years,longest_years,first_year,end_run_years,"
          "heat_error,salt_error,o2_error,donor_error,magmatic_years,magmatic_j,rock_j\n";
        orbits<<std::setprecision(17)<<"variant,n,year,jupiter_spin,saturn_spin,spin_loss_j,"
          "planet_heat_j,moon_heat_j,orbit_gain_j,available_j,work_j,energy_error,angular_error,"
          "partition_error,dione_axis_m,dione_e,dione_exchange_w,dione_tidal_j\n";
    }
};

inline double factor(string_view variant,string_view low,string_view high) {
    return variant==low ? .1 : variant==high ? 10. : 1.;
}

struct Totals {
    double magma=0,magmatic=0,rockJ=0;
    double wet=0,contact=0,good=0,first=-1,heat=0,loss=0,heatError=0,saltError=0;
    double produced=0,delivered=0,demand=0,lost=0,generated=0,used=0,donorLoss=0,fixed=0;

    void accumulate(const ocean::State& w,const vent::State& v,double incoming,double year,double dt) {
        if (v.wet) wet+=dt;
        if (v.contact && v.volcanicW>0) {
            magma+=dt;
            magmatic+=v.volcanicW*dt*yearS;
        }
        if (v.contact) contact+=dt;
        if (v.habitable) {
            good+=dt;
            if (first<0) first=year;
        }
        heat+=incoming*dt*yearS;
        loss+=w.lossW*dt*yearS;
        heatError=std::max(heatError,w.thermalError);
        saltError=std::max(saltError,w.saltError);
        produced+=v.producedO2*dt;
        delivered+=v.transportO2*dt;
        demand+=v.demandO2*dt;
        lost+=v.lostO2*dt;
        generated+=v.chemicalW*dt*yearS;
        used+=v.usableW*dt*yearS;
        donorLoss+=v.lostW*dt*yearS;
        fixed+=v.fixedKgYear*dt;
    }
};

inline bool archive(double year) {
    return year==50000 || year==1e5 || year==5e5 || year==1e6 || std::fmod(year,5e6)==0;
}


void probe(Output& out,const vent::Environment& e,int n) {
    std::vector<double> paths{e.iceM};
    if (e.id==1) paths.insert(paths.end(),{19000,29000,39000});
    else paths.insert(paths.end(),{14000,20000,26000,25000,27000,29000});
    double flow=0,power=0;
    for (double path:paths) {
        auto v=vent::setup(e);
        for (int j=0;j<2000*n;++j) vent::pathProbe(v,e,50000./n,path);
        if (path==e.iceM) {
            flow=v.transportO2;
            power=v.usableW;
            check(flow>0 && power>0,"empty transport control");
        }
        out.transport<<names[e.id]<<','<<n<<','<<e.iceM<<','<<path<<','<<v.producedO2/yearS
                     <<','<<v.transportO2/yearS<<','<<v.transportO2/flow<<','<<v.hydroW
                     <<','<<v.chemicalW<<','<<v.usableW<<','<<v.usableW/power<<'\n';
    }
}

void scan(Output& out,int n,bool fullOnly) {
    const double years=50000./n;
    const int steps=2000*n;
    std::map<int,std::vector<orbit::State>> paths;
    std::map<int,ocean::Table> tables;
    for (string_view variant:variants) {
        if (fullOnly && variant!="full") continue;
        const bool strong=variant=="strong_no_volcanism" || variant=="strong_no_hydro";
        const double tides=strong ? 10. : factor(variant,"weak_tides","strong_tides");
        const int run=variant=="no_resonance" ? 1 : variant=="no_torque" ? 2 :
                      tides<1 ? 3 : tides>1 ? 4 : 0;
        auto& path=paths[run];
        if (path.empty()) {
            auto s=orbit::setup(run!=1,tides,run==2 ? 0. : 1.);
            path.reserve(steps+1);
            path.push_back(s);
            for (int j=1;j<=steps;++j) {
                orbit::step(s,years);
                path.push_back(s);
            }
            for (int j=0;j<=steps;++j) if (archive(j*years)) {
                const auto& b=path[j];
                const auto& d=b.bodies[5];
                out.orbits<<variant<<','<<n<<','<<j*years<<','<<b.spinJupiter<<','<<b.spinSaturn
                    <<','<<b.spinLostJ<<','<<b.planetHeatJ<<','<<b.moonHeatJ<<','<<b.orbitalGainJ
                    <<','<<b.availableJ<<','<<b.workJ<<','<<b.energyError<<','<<b.angularError
                    <<','<<b.partitionError<<','<<d.axisM<<','<<d.e<<','<<d.exchangeW<<','<<d.energyJ<<'\n';
            }
        }
        const vent::Config cfg{variant!="no_volcanism" && variant!="strong_no_volcanism",
            variant!="no_hydro" && variant!="strong_no_hydro",variant!="no_exchange",
            variant!="no_radiolysis",factor(variant,"slow","fast"),
            factor(variant,"low_donors","high_donors"),variant=="low_surface" ? .5 : variant=="high_surface" ? 1.5 : factor(variant,"stress_min","stress_max")};
        const int oceanCase=variant=="fresh" ? 1 : variant=="salty" ? 2 : (variant=="no_pressure" || variant=="no_pressure_energy") ? 3 : 0;
        const double rock=variant=="low_rock" ? .5 : variant=="high_rock" ? 2 : 1;
        for (int bins:{1024,2048}) {
            if (bins==2048 && (n==1 || variant!="full")) continue;
            for (int i=0;i<5;++i) {
                const auto& initial=path.front().bodies[i];
                const ocean::Table* tab=nullptr;
                if (i) {
                    const int key=bins*100+oceanCase*10+i;
                    tab=&tables.try_emplace(key,initial.radiusM,initial.massKg,surface[i],
                        oceanCase==1 ? 0. : oceanCase==2 ? 10. : 3.5,oceanCase!=3,bins).first->second;
                }
                ocean::State w=tab ? tab->start() : ocean::State{};
                if (tab && variant=="no_pressure_energy") {
                    ocean::State initialEnergy{};
                    initialEnergy.joules=tables.at(bins*100+i).start().joules;
                    w=tab->advance(initialEnergy,0,0);
                }
                const double startJ=w.joules;
                ocean::ice::Interior interior{};
                interior.rockKg=tab ? tab->geometry.b.rockKg : initial.massKg;
                vent::State v{};
                Totals m{};
                for (int j=0;j<=steps;++j) {
                    auto b=path[j].bodies[i];
                    const double dt=j ? years : 0.,year=j*years;
                    orbit::repartition(b,w.liquidM>0,rock);
                    const double radio=variant=="no_radio" ? 0. :
                        ocean::ice::radioactive(interior,4500+(year-dt)/1e6,dt/1e6);
                    const double heat=b.tidalW+radio;
                    check(std::abs(b.coreW+b.mantleW+b.oceanW+b.iceW-b.tidalW)<
                          1e-8*std::max(1.,b.tidalW),"partition");
                    if (tab && j) w=tab->advance(w,heat,years);
                    if (!tab) w.lossW=heat; // dry Io, instantaneous steady heat proxy
                    const vent::Environment e{i,b.radiusM,b.coreW,b.mantleW,radio,w.liquidM,
                        w.iceM,w.deepIceM,tab ? tab->floorMPa : 0.,w.waterK,w.salinity};
                    if (j) vent::step(v,e,dt);
                    else v=vent::setup(e,cfg);
                    m.accumulate(w,v,heat,year,dt);
                    m.rockJ+=(b.coreW+b.mantleW+radio)*dt*yearS;
                    check(std::abs(startJ+m.heat-m.loss-w.joules)<1e-8*std::max(1.,startJ+m.heat),
                          "long thermal budget");
                    if (!fullOnly && j==steps && variant=="full" && bins==1024 && (i==1 || i==4))
                        probe(out,e,n);
                    if (!archive(year)) continue;
                    out.paths<<names[i]<<','<<variant<<','<<n<<','<<bins<<','<<year
                        <<','<<b.axisM<<','<<b.e<<','<<b.tidalW<<','<<b.coreW<<','<<b.mantleW
                        <<','<<b.oceanW<<','<<b.iceW<<','<<radio<<','<<b.exchangeW<<','<<b.energyJ
                        <<','<<b.radiusM<<','<<(tab ? tab->depth : 0.)<<','<<e.floorMPa
                        <<','<<w.iceM<<','<<w.liquidM<<','<<w.deepIceM<<','<<w.waterK<<','<<w.salinity
                        <<','<<w.liquidKg<<','<<(tab ? tab->saltKg : 0.)<<','<<w.trappedKg
                        <<','<<w.lossW<<','<<w.joules<<','<<m.heat<<','<<m.loss
                        <<','<<v.volcanicW<<','<<v.hydroW<<','<<v.ventKgS<<','<<v.chemicalW<<','<<v.usableW
                        <<','<<v.fixedKgYear<<','<<v.producedO2<<','<<v.transportO2<<','<<v.demandO2
                        <<','<<v.lostO2<<','<<v.iceO2<<','<<v.oceanO2<<','<<v.donorJ<<','<<v.lostW
                        <<','<<m.produced<<','<<m.delivered<<','<<m.demand<<','<<m.lost
                        <<','<<m.generated<<','<<m.used<<','<<m.donorLoss<<','<<m.fixed
                        <<','<<v.wet<<','<<v.contact<<','<<v.habitable<<','<<m.wet<<','<<m.contact
                        <<','<<m.good<<','<<v.longestYears<<','<<m.first<<','<<v.consecutiveYears
                        <<','<<m.heatError<<','<<m.saltError<<','<<v.error<<','<<v.donorError
                        <<','<<m.magma<<','<<m.magmatic<<','<<m.rockJ<<'\n';
                }
            }
        }
    }
}

// Supplemental replay for the nearly frozen Enceladus column. Solve the
// nonlinear budget directly on depth, without interpolating enthalpy.
void edge(std::ostream& out) {
    out<<std::setprecision(17)<<"n,years,min_liquid_m,liquid_m,contact_years,margin_j,heat_error\n";
    for (int n:{1,2,4}) {
        auto s=orbit::setup();
        const auto& b=s.bodies[4];
        const ocean::Table column(b.radiusM,b.massKg,surface[4],3.5,true,1024);
        auto w=column.start();
        const double dt=50000./n,seconds=dt*yearS;
        double minimum=w.liquidM,contact=0,error=0;
        for (int j=0;j<n*2000;++j) {
            orbit::step(s,dt);
            const double watts=b.tidalW+ocean::ice::radioactive(column.geometry.b,4500+j*dt/1e6,dt/1e6);
            const double goal=w.joules+seconds*watts;
            double lo=1e-8,hi=2;
            for (int k=0;k<50;++k) {
                const double x=(lo+hi)*.5;
                w=column.sample(column.cap*std::min(x,1.),std::max(0.,x-1));
                if (w.joules+seconds*w.lossW>goal) lo=x;
                else hi=x;
            }
            error=std::max(error,std::abs(w.joules+seconds*w.lossW-goal)/goal);
            minimum=std::min(minimum,w.liquidM);
            if (w.liquidM>0 && w.deepIceM==0) contact+=dt;
        }
        out<<n<<','<<dt<<','<<minimum<<','<<w.liquidM<<','<<contact
           <<','<<w.joules-column.sample(column.cap,0).joules<<','<<error<<'\n';
    }
}
} // namespace abyss

int main(int argc,char** argv) {
    try {
        const std::string_view mode=argc==2 ? argv[1] : "";
        if (mode=="--verify") {
            abyss::orbit::verify();
            abyss::ocean::verify();
            abyss::vent::verify();
        } else if (mode=="--scan" || mode=="--full") {
            abyss::Output out;
            abyss::scan(out,1,mode=="--full");
            if (mode=="--scan") abyss::scan(out,2,false);
            std::cout<<"[paths]\n"<<out.paths.str()<<"[orbits]\n"<<out.orbits.str();
            if (mode=="--scan") { std::cout<<"[transport]\n"<<out.transport.str()<<"[edge]\n"; abyss::edge(std::cout); }
        } else throw std::invalid_argument("use --scan, --full or --verify");
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Abyss replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

#include "atmospheric/Column.h"
#include "SeasonalClimate.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace aiverse::genesis;
using namespace atm;
using Timer=std::chrono::steady_clock;
namespace fs=std::filesystem;
constexpr double mu=2./3;
constexpr int years=12;
constexpr int monthDays[]={31,28,31,30,31,30,31,31,30,31,30,31};
fs::path out;
std::ofstream timers;
std::ofstream csv(std::string name,std::string header) {
    std::ofstream file(out/(name+".csv"));
    file.exceptions(std::ios::failbit|std::ios::badbit);
    file<<std::fixed<<std::setprecision(10)<<header<<'\n';
    return file;
}
void timing(std::string label,int steps,Timer::time_point start) {
    const double seconds=std::chrono::duration<double>(Timer::now()-start).count();
    timers<<label<<','<<steps<<','<<seconds<<','<<seconds*1e6/steps<<'\n';
}
void check(bool pass) {
    if(!pass) throw std::runtime_error("Atmospheric regression failed");
}
void budget(const Column& c) {
    check(c.audit.pressure<1e-7 && c.audit.mass<1e-8 && c.audit.convective<.005);
    if(!c.s.lowPrecision) check(c.audit.heat<1e-6);
}
void vertical(const Column& c,const Radiation& f) {
    auto file=csv("column","level,p_Pa,height_m,rho_kg_m3,T_K,M_g_mol,dry_kg_m2,cp_J_kgK,g_m_s2,vapor_kg_m2,RH,vapor_kg_m3,dry_K_km,wetLimit_K_km,SWabs_W_m2,LWgain_W_m2");
    auto flux=csv("edges","edge,p_Pa,SWdown,SWup,LWdown,LWup,netDown");
    double bottom=c.surfacePa(),z=0;
    for(int i=0;i<=c.s.count;++i) {
        flux<<i<<','<<bottom<<','<<f.sw.down[i]<<','<<f.sw.up[i]<<','<<f.lw.down[i]<<','<<f.lw.up[i]<<','<<f.net(i)<<'\n';
        if(i==c.s.count) break;
        const auto g=c.geometry(i,bottom,z);
        const auto& a=c.air[i];
        file<<i<<','<<a.pPa<<','<<g.height<<','<<g.rho<<','<<a.temperatureK<<','<<g.molar
            <<','<<a.massKgM2<<','<<c.cp<<','<<c.s.gravity<<','<<a.vaporKgM2<<','<<g.rh<<','<<g.absolute
            <<','<<1000*c.s.gravity/c.cp<<','<<1000*g.gamma
            <<','<<(f.sw.down[i+1]-f.sw.up[i+1])-(f.sw.down[i]-f.sw.up[i])
            <<','<<(f.lw.down[i+1]-f.lw.up[i+1])-(f.lw.down[i]-f.lw.up[i])<<'\n';
    }
    const auto night=c.radiation(0,mu);
    check(night.lw.up==f.lw.up && night.lw.down==f.lw.down && night.sw.up.back()==0);
}
void vaporFeedback(const Column& initial) {
    auto csvOut=csv("feedback","co2ppm,vapor_active,Ts_K,vapor_kg_m2,R_W_m2,L_W_m2,N_W_m2,maxHeat_W_m2,maxMass_kg_m2");
    for(double ppm:{400.,800.}) for(bool active:{false,true}) {
        auto c=initial;
        c.s.waterExchange=active;
        c.s.gas.co2ppm=ppm; // fixed dry thermodynamics for this optical perturbation
        for(int i=0;i<years*365*4;++i) c.step(day/4,340,mu);
        budget(c);
        auto f=c.radiation(340,mu);
        if(!active) check(c.vapor()==initial.vapor());
        csvOut<<ppm<<','<<active<<','<<c.ts<<','<<c.vapor()<<','<<f.sw.up.back()<<','<<f.lw.up.back()
              <<','<<f.net(c.s.count)<<','<<c.audit.heat<<','<<c.audit.mass<<'\n';
    }
}
void cases() {
    auto file=csv("cases","test,parent,change,layers,hours,S_W_m2,R_W_m2,L_W_m2,N_W_m2,Ts_K,lowest_K,deep_K,ice_ocean,vapor_kg_m2,CREsw,CRElw,dTs_K_last_year,drift_max_K,steady,maxHeat_W_m2,maxMass_kg_m2,maxHydro_Pa,maxConv_J_m2,evap_kg_m2,rain_kg_m2,meanConv_W_m2,Csurface_J_m2K,Cdeep_J_m2K");
    auto trace=csv("history","test,year,Ts_K,ice_ocean,S_W_m2,R_W_m2,L_W_m2,N_W_m2");
    auto run=[&](std::string name,std::string parent,std::string change,Settings s,double solar=340,int sub=4) {
        std::cerr<<name<<' '<<std::flush;
        const auto start=Timer::now();
        Column c(s);
        double drift=0,delta=0;
        for(int y=1;y<=years;++y) {
            const Column previous=c;
            for(int i=0;i<365*sub;++i) c.step(day/sub,solar,mu);
            delta=c.ts-previous.ts;
            drift=std::max(std::abs(delta),std::abs(c.deep-previous.deep));
            for(int i=0;i<s.count;++i)
                drift=std::max(drift,std::abs(c.air[i].temperatureK-previous.air[i].temperatureK));
            const auto f=c.radiation(solar,mu);
            trace<<name<<','<<y<<','<<c.ts<<','<<c.ice<<','<<solar<<','<<f.sw.up.back()<<','<<f.lw.up.back()<<','<<f.net(s.count)<<'\n';
        }
        timing(name,years*365*sub,start);
        budget(c);
        const auto f=c.radiation(solar,mu);
        const bool steady=std::abs(f.net(s.count))<.1 && drift<.05;
        file<<name<<','<<parent<<','<<change<<','<<s.count<<','<<24./sub<<','<<solar<<','<<f.sw.up.back()<<','<<f.lw.up.back()<<','<<f.net(s.count)
            <<','<<c.ts<<','<<c.air[0].temperatureK<<','<<c.deep<<','<<c.ice<<','<<c.vapor()
            <<','<<f.clearR-f.sw.up.back()<<','<<f.clearL-f.lw.up.back()<<','<<delta<<','<<drift<<','<<steady
            <<','<<c.audit.heat<<','<<c.audit.mass<<','<<c.audit.pressure<<','<<c.audit.convective
            <<','<<c.audit.evap<<','<<c.audit.rain<<','<<c.audit.transport/(day*365*years)<<','<<c.cs<<','<<c.cd<<'\n';
        if(name=="earth") {
            vertical(c,f);
            vaporFeedback(c);
            check(steady);
        }
    };
    Settings base,p;
    run("earth","-","baseline",base);
    for(int n:{12,48}) {
        p=base; p.count=n;
        run("levels"+std::to_string(n),"earth","layers",p);
    }
    for(int sub:{2,8,16}) run("sub"+std::to_string(sub),"earth","substeps",base,340,sub);
    p=base; p.lowPrecision=true; run("float","earth","T_storage",p);
    p=base; p.midpoint=true; run("mid","earth","flux_method",p);
    p=base; p.convection=false; run("radiative","earth","no_adjustment",p);
    p=base; p.moist=false; run("dryLimit","earth","dry_lapse",p);
    p=base; p.cloud=0; run("clear","earth","zero_cover",p);
    p.water=0; run("dry","clear","zero_stock",p);
    p=base; p.water=1; run("limited","earth","stock1",p);
    p=base; p.humidity=.5; run("rh50","earth","humidity",p);
    p=base; p.gas.co2ppm=800; run("double","earth","co2ppm800",p);
    p=base; p.exchange=.7; run("coupled","earth","deep_exchange",p);
    p=base; p.mixedM=50; run("thick","earth","mixed50m",p);
    p=base; p.fixedIce=1; run("ice","earth","ice_cover",p);
    p.iceType=Surface::Snow; run("snow","ice","snow_surface",p);
    const double young=340*forcing::sun(1.04).luminositySolar;
    run("faint","earth","age1.04Gyr",base,young);
    Settings early=base;
    early.solar.ozoneDU=early.gas.o3ppm=0;
    run("noOzone","faint","ozone_SW_LW",early,young);
    early.backgroundM=28.0134;
    run("nitrogen","noOzone","N2_background",early,young);
    early.gas.co2ppm=10000;
    run("early","nitrogen","co2ppm10000",early,young);
    p=early; p.dryPa=60000; run("thin","early","600hPa",p,young);
    p=early; p.dryPa=150000; run("dense","early","1500hPa",p,young);
    p=early; p.land=.1; run("land10","early","land",p,young);
    p=early; p.cloud=.3; run("cloud30","early","cover",p,young);
    p=early; p.gas.ch4ppm=1000; run("methane","early","ch4ppm1000",p,young);
    p=early; p.gas.h2ppm=10000; run("hydrogen","early","h2ppm10000",p,young);
    p=early; p.feedback=true; run("snowball","early","phase_active",p,young);
    p=base; p.feedback=true; run("warm","earth","phase_active",p);
    p.initialK=240; run("cold","warm","cold_start",p);
    for(int power:{375,410,445,480}) run("thaw"+std::to_string(power),"cold","solar",p,power);
    std::cerr<<'\n';
}

// Preserve each daily global mean when remapping the SDK's 32 bands.
template<int N>
std::array<double,N> forcingDay(int d) {
    season::Inputs p;
    p.luminositySolar=340/forcing::Orbit{1,1,p.eccentricity}.meanWm2();
    const auto src=season::daily(p,(d+.5-2)/365.);
    std::array<double,N> result{};
    for(int i=0;i<N;++i) for(int j=0;j<32;++j) {
        const int weight=std::max(0,std::min((i+1)*32,(j+1)*N)-std::max(i*32,j*N));
        result[i]+=src[31-j]*weight/32;
    }
    check(std::abs(std::accumulate(result.begin(),result.end(),0.)/N-
          std::accumulate(src.begin(),src.end(),0.)/32)<1e-9);
    return result;
}
struct Record {
    double ts{},air{},ice{},solar{},r{},l{},sw{},lw{},z{},h{};
};
template<int N>
void seasonRun(std::ofstream& table,std::ofstream& grids,bool feedback=false) {
    const auto start=Timer::now();
    Settings s;
    s.feedback=feedback;
    constexpr int sub=4;
    constexpr double dt=day/sub;
    std::vector<Column> cols(N,Column(s));
    std::array<std::array<double,N>,365> days;
    for(int d=0;d<365;++d) days[d]=forcingDay<N>(d);
    double drift=0,maxTransport=0,heat=0,mass=0,hydro=0,conv=0;
    auto label="zones"+std::to_string(N)+(feedback ? "_ice" : "");
    std::ofstream profile;
    if(N==12 && !feedback) profile=csv("pressure","month,zone,level,p_Pa,air_K");
    for(int y=1;y<=years;++y) {
        const auto initial=cols;
        int d=0;
        for(int month=1;month<=12;++month) {
            std::array<Record,N> stats{};
            std::vector<std::vector<Layer>> mean(N,std::vector<Layer>(s.count));
            const int duration=monthDays[month-1];
            for(int date=0;date<duration;++date,++d) for(int k=0;k<sub;++k) {
                std::array<double,N> t;
                for(int i=0;i<N;++i) t[i]=cols[i].ts;
                const auto mixed=planetary::diffuseHeat(t,cols[0].cs,.6,dt);
                double sum=0;
                for(int i=0;i<N;++i) {
                    auto& c=cols[i];
                    const double lateral=(mixed[i]-t[i])*c.cs/dt;
                    sum+=lateral;
                    auto f=c.step(dt,days[d][i],mu,lateral);
                    if(y!=years) continue;
                    auto& a=stats[i];
                    a.ts+=c.ts;
                    a.air+=c.air.front().temperatureK;
                    a.ice+=c.ice;
                    a.solar+=days[d][i];
                    a.r+=f.sw.up.back();
                    a.l+=f.lw.up.back();
                    a.sw+=f.clearR-f.sw.up.back();
                    a.lw+=f.clearL-f.lw.up.back();
                    a.h+=lateral;
                    double bottom=c.surfacePa(),z=0;
                    a.z+=c.geometry(0,bottom,z).height;
                    for(int j=0;j<s.count;++j) {
                        auto& m=mean[i][j];
                        m.pPa+=c.air[j].pPa;
                        m.temperatureK+=c.air[j].temperatureK;
                    }
                }
                maxTransport=std::max(maxTransport,std::abs(sum/N));
            }
            if(y!=years) continue;
            for(int i=0;i<N;++i) {
                const double n=duration*sub;
                const auto& a=stats[i];
                table<<label<<','<<month<<','<<i<<','<<duration<<','<<a.ts/n<<','<<a.air/n<<','<<a.z/n
                     <<','<<a.ice/n<<','<<a.solar/n<<','<<a.r/n<<','<<a.l/n<<','<<(a.solar-a.r-a.l)/n
                     <<','<<a.sw/n<<','<<a.lw/n<<','<<a.h/n<<'\n';
                if(profile.is_open()) for(int j=0;j<s.count;++j)
                    profile<<month<<','<<i<<','<<j<<','<<mean[i][j].pPa/n<<','<<mean[i][j].temperatureK/n<<'\n';
            }
        }
        drift=0;
        for(int i=0;i<N;++i) {
            const auto& c=cols[i];
            budget(c);
            drift=std::max(drift,std::abs(c.ts-initial[i].ts));
            heat=std::max(heat,c.audit.heat);
            mass=std::max(mass,c.audit.mass);
            hydro=std::max(hydro,c.audit.pressure);
            conv=std::max(conv,c.audit.convective);
        }
    }
    check(maxTransport<1e-8);
    grids<<label<<','<<N<<','<<drift<<','<<heat<<','<<mass<<','<<hydro<<','<<conv<<','<<maxTransport<<'\n';
    timing(label,years*365*sub*N,start);
}
void zones() {
    auto table=csv("seasonal","test,month,zone,days,skin_K,lowest_K,height_m,ice_ocean,S_W_m2,R_W_m2,L_W_m2,N_W_m2,CREsw,CRElw,lateral_W_m2");
    auto grids=csv("conservation","test,zones,max_dTs_K_year,maxHeat_W_m2,maxMass_kg_m2,maxHydro_Pa,maxConv_J_m2,maxTransport_W_m2");
    seasonRun<6>(table,grids);
    seasonRun<12>(table,grids);
    seasonRun<24>(table,grids);
    seasonRun<12>(table,grids,true);
}
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    out=argv[1];
    timers=csv("timing","test,column_steps,seconds,us_step");
    cases();
    zones();
}

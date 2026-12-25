// GPU-TWIN: exempt — optional offline four-body sensitivity study.
#include "Carbon.h"
#include "Climate.h"
#include "Moons.h"
#include "Web.h"
#include "../cryosphere/Optics.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace horizons {
using carbon::check;
using std::string_view;
constexpr double horizon=1e8;
constexpr std::array<string_view,5> bodies{"earth","snowball","mars","europa","enceladus"};
constexpr string_view switches[]={"full","no_source","no_weather","no_recycle","no_floor","fixed_gas",
                                  "no_ash","no_leads","no_ash_or_leads","low_strain","high_strain"};

struct Tables {
    std::ostringstream benchmark,planets,icy,environments,webs,pulse,isolated;
    std::array<web::Environment,5> habitat{};
    Tables() {
        benchmark<<std::setprecision(17)<<"body,n,year,solar,pa,albedo,olr,surface_k,open,liquid,error\n";
        planets<<std::setprecision(17)<<"body,variant,n,source,sink,ash,year,done,limit,solar,pa,surface_k,"
            "water_k,open,liquid,ice_m,leads,albedo,olr,ash_stock,deposited,ash_lost,atmosphere,mantle,crust,"
            "emitted,buried_land,buried_floor,recycled,per_pa,wet_years,mild_years,thaw_start,error,budget\n";
        icy<<std::setprecision(17)<<"body,n,tidal_factor,initial_ice,year,ice_m,water_m,depth_m,surface_k,"
            "water_k,tidal_w,radio_w,heat_w,loss_w,area_m2,leads,wet_years,error,instant_radio_w\n";
        environments<<std::setprecision(17)<<"body,year,censored,wet,temp_k,export_c,oxygen_mg_l,geo_w_m2\n";
        webs<<std::setprecision(17);
        pulse<<std::setprecision(17)<<"variant,n,year,pa,surface_k,open,leads,ice_m,ash_stock,error\n";
    }
    void assign(int i,double year,bool censored,bool wet,double k,double exportC,double oxygen,double geo) {
        check(!wet || (k>=240 && k<=330));
        habitat[i]={wet,k,wet ? exportC : 0,wet ? oxygen : 0,wet ? geo : 0};
        const auto& e=habitat[i];
        environments<<bodies[i]<<','<<year<<','<<censored<<','<<wet<<','<<k<<','<<e.exportC
                    <<','<<e.oxygenMgL<<','<<e.geoWm2<<'\n';
    }
    void dump() const {
        std::cout<<"[benchmark]\n"<<benchmark.str()<<"[planets]\n"<<planets.str()
                 <<"[moons]\n"<<icy.str()<<"[environments]\n"<<environments.str()
                 <<"[web]\n"<<webs.str()<<"[pulse]\n"<<pulse.str()<<"[isolated]\n"<<isolated.str();
    }
};

inline bool archive(double y) {
    return y==50000 || y==1e6 || y==5e6 || std::fmod(y,10e6)==0;
}

void benchmark(Tables& t) {
    for (int i:{0,2}) for (int n:{1,2}) {
        const double solar=i ? 586 : 1361,p=i ? 570 : 39;
        auto s=climate::setup(solar,i==2,0);
        double error=0;
        for (int j=1;j<=100*n;++j) {
            climate::step(s,100./n,p,0,0);
            error=std::max(error,s.error);
            if (j==1 || j==10*n || j==100*n)
                t.benchmark<<bodies[i]<<','<<n<<','<<j*100./n<<','<<solar<<','<<p<<','<<s.albedo
                           <<','<<s.olrWm2<<','<<s.surfaceK<<','<<s.open<<','<<s.liquid<<','<<error<<'\n';
        }
    }
}

void planet(Tables& t,int i,int n,carbon::Scenario v,double solarPAR,double end=horizon) {
    const bool mars=i==2;
    const auto tag=v.variant;
    const double solar=mars ? 586. : i ? 1361*.94 : 1361.;
    const double strain=tag=="low_strain" ? .01 : tag=="high_strain" ? 1 : .1;
    const bool ash=tag!="no_ash" && tag!="no_ash_or_leads";
    const bool fractures=tag!="no_leads" && tag!="no_ash_or_leads";
    auto s=climate::setup(solar,mars,i==1 ? 25 : 0);
    carbon::Inventory c(mars);
    double y=0,error=0,wet=0,mild=0,thaw=-1;
    while (y<end && !c.stopped) {
        const double dt=c.advance(v,std::min(end-y,50000./n),s.open,s.liquid,s.surfaceK);
        const double p=std::clamp(c.pressure(),carbon::lower,carbon::upper);
        climate::step(s,dt,p,.001*v.ash,strain,tag!="fixed_gas",ash,fractures);
        y+=dt;
        error=std::max(error,s.error);
        check(error<1e-8 && s.open>=0 && s.open<=1 && s.liquid>=0 && s.liquid<=1);
        if (s.liquid>0) {
            wet+=dt;
            if (s.open>=.01 && s.surfaceK>=273.15 && s.surfaceK<=323.15) mild+=dt;
        }
        if (s.open<=.5) thaw=-1;
        else if (thaw<0) thaw=y;
        const bool done=y>=end || c.stopped;
        if (done || (tag!="ensemble" && archive(y))) {
            t.planets<<bodies[i]<<','<<tag<<','<<n<<','<<v.source<<','<<v.sink<<','<<v.ash
                    <<','<<y<<','<<done<<','<<c.stopped<<','<<solar<<','<<p<<','<<s.surfaceK<<','<<s.waterK
                    <<','<<s.open<<','<<s.liquid<<','<<s.iceM<<','<<s.leads<<','<<s.albedo<<','<<s.olrWm2
                    <<','<<s.ashKgM2<<','<<s.depositedKgM2<<','<<s.lostKgM2<<','<<c.air<<','<<c.mantle
                    <<','<<c.crust<<','<<c.emitted<<','<<c.continental<<','<<c.submarine<<','<<c.recycled
                    <<','<<c.perPa<<','<<wet<<','<<mild<<','<<thaw<<','<<error<<','<<c.residual<<'\n';
        }
    }
    if (tag=="full" && n==1) {
        const double cover=1-s.open;
        const bool wetNow=s.liquid>0;
        const double food=wetNow ? cryosphere::optics::evaluate(solarPAR*solar/1361.,
                 cover>0 ? s.iceM : 0,cover).exportC : 0;
        t.assign(i,y,c.stopped,wetNow,s.waterK,food,mars ? .1 : 8,.1);
    }
}

void moon(Tables& t,int i,int n,double tide,double frozen) {
    auto s=moons::setup(i==4,tide,frozen);
    double wet=0;
    for (int j=0;j<=2000*n;++j) {
        const double dt=50000./n,year=j*dt;
        if (j>0) {
            moons::step(s,dt);
            if (s.waterM>0) wet+=dt;
        }
        if (archive(year))
            t.icy<<bodies[i]<<','<<n<<','<<tide<<','<<frozen<<','<<year<<','<<s.iceM<<','<<s.waterM
                 <<','<<s.depthM<<','<<s.surfaceK<<','<<s.waterK<<','<<s.tidalW<<','<<s.radioW
                 <<','<<s.heatW<<','<<s.lossW<<','<<s.areaM2<<','<<s.leads<<','<<wet<<','<<s.error<<','
                 <<history::ice::radioactive(s.interior,4500+year/1e6)<<'\n';
    }
    if (n==1 && tide==1 && frozen==.5)
        t.assign(i,horizon,false,s.waterM>0,s.waterK,0,.1,s.heatW/s.areaM2);
}

void rapid(Tables& t) {
    for (double ash:{.001,.01}) for (int n:{1,4,12}) {
        auto s=climate::setup(1361*.94,false,25);
        carbon::Inventory c(false);
        double error=0;
        for (int j=1;j<=1000*n;++j) {
            const bool before=s.open>.5;
            const double dt=c.advance({"full"},1./n,s.open,s.liquid,s.surfaceK);
            check(!c.stopped);
            climate::step(s,dt,c.pressure(),ash,.1);
            error=std::max({error,c.residual,s.error});
            if (j==1 || j%n==0 || before!=(s.open>.5))
                t.pulse<<(ash==.001 ? "full" : "high_ash")<<','<<n<<','<<double(j)/n<<','<<c.pressure()
                       <<','<<s.surfaceK<<','<<s.open<<','<<s.leads<<','<<s.iceM<<','<<s.ashKgM2<<','<<error<<'\n';
        }
    }
}

void scan(double par,bool sample) {
    Tables t;
    benchmark(t);
    for (int i:{0,1,2}) {
        planet(t,i,1,{"full"},par);
        if (sample) continue;
        for (auto v:switches) for (int n:{1,2})
            if (v!="full" || n!=1) planet(t,i,n,{v},par);
        for (int n:{1,2}) {
            if (i==2) {
                for (double source:{.1,1.,10.})
                    planet(t,i,n,{"ensemble",source,1,1},par);
            } else {
                for (double source:{.5,1.,2.}) for (double sink:{.5,1.,2.}) for (double ash:{.1,1.,10.})
                    planet(t,i,n,{"ensemble",source,sink,ash},par);
            }
        }
        // Independently labelled convergence diagnostics after the primary scan.
        if (i!=2) for (int n=4;n<=4096;n*=2)
            planet(t,i,n,{"no_source"},par);
        if (i==1) for (int n:{4,8,64,512,4096}) {
            const double span=n>8 ? 5e6 : horizon;
            planet(t,i,n,{"high_strain"},par,span);
            planet(t,i,n,{"high_ash",1,1,10},par,span);
        }
    }
    for (int i:{3,4}) {
        if (sample) moon(t,i,1,1,.5);
        else for (int n:{1,2}) for (double tide:{0.,.1,1.,10.}) for (double frozen:{.1,.5,1.})
            moon(t,i,n,tide,frozen);
    }
    if (!sample) {
        rapid(t);
        moons::unforced(t.isolated);
        web::run(t.webs,t.habitat);
    }
    t.dump();
}
} // namespace horizons

int main(int argc,char** argv) {
    using namespace horizons;
    try {
        const string_view mode=argc==2 ? argv[1] : "";
        if (mode=="--verify") {
            carbon::verify();
            climate::verify();
            moons::verify();
            cryosphere::optics::verify();
            web::verify();
        } else if (mode=="--scan" || mode=="--environments") {
            double par=0;
            check((std::cin>>par) && std::isfinite(par) && par>0 && par<1e25 && (std::cin>>std::ws).eof());
            scan(par,mode=="--environments");
        } else throw std::invalid_argument("use --scan, --environments or --verify");
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Horizon replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

// GPU-TWIN: exempt — optional offline ice and consumer experiment.
#include "../winter/Dust.h"
#include "Carbon.h"
#include "Web.h"
#include "../cryosphere/Optics.h"
#include "../crises/Pulse.h"
#include "../refugia/Layers.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace thaw {
namespace dust=winter::dust;
namespace physics=winter::physics;
namespace ice=cryosphere::ice;
namespace optics=cryosphere::optics;
using crises::ensure;
using crises::mean;
using crises::Grid;
using std::string_view;
namespace ocean=refugia::ocean;
namespace cl=geologic::climate;
constexpr string_view variants[]={"full",
                                  "no_feedback",
                                  "no_seasons",
                                  "no_tilt",
                                  "no_clouds",
                                  "no_gases",
                                  "no_vapour",
                                  "no_vents",
                                  "no_heating",
                                  "no_chemo",
                                  "no_omnivory",
                                  "no_switching",
                                  "fixed_no_vents",
                                  "fixed_no_heating",
                                  "fixed_no_chemo",
                                  "fixed_no_omnivory",
                                  "fixed_no_switching"};

Grid mask() {
    Grid m{};
    for (int i=0;i<256;++i) m[i]=(i%16-i/32)%4==0;
    return m;
}

struct Tables {
    std::ostringstream glacial,maps,physics,trials,paths,latitude,snow,transition,seasons,polar,meals;
    Tables() {
        glacial<<std::setprecision(17)<<"n,delta,cell,legacy_c,legacy_air_c,water_c,cover,ice_m,salinity,error,air_c,albedo\n";
        maps<<std::setprecision(17)<<"year,cell,air_c,skin_c,water_c,lower_c,salinity,ice_m,cover,"
            "incident,transmitted,gross,ice_gross,export_rate,o2,light,tau,albedo\n";
        physics<<std::setprecision(17)<<"variant,n,forced,year,water_c,ice_m,cover,salinity,carbon_g_m2,"
            "gas_c,stable_gas_c,organic_c,heat_j_m2,latent_j_m2,energy_j_m2,moved_m3,frozen_m,melted_m,incident,"
            "transmitted,gross,ice_gross,export_rate,heat_error,salt_error,mass_error,ocean_error,air_c,light,alb,exchange_wm2,transport_wm2,quad_error,absorbed_j,outgoing_j,basal_j,co2_w,ch4_w,vapour_w,cloud,cloud_sw,cloud_lw,seasonal\n";
        trials<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,occupied,links,biomass,basal,mid,top,"
            "top_upper,top_other,arrivals,established,transient,restored,moved_c,settled_c,lost_c,export_c,viable,"
            "thermal_c,thermal_o2,resting_c,reserve_c,maintenance_c,respiration_c,request_o2,reserve_loss_c,"
            "dormant,hibernating,arrested,banked,awakenings,rest_deaths,debris,released,detritus,alternative,detritus_o2,decay,partial,active_local,chemo_c,chemo_intake,chemo_o2,omnivore_c,switch_c,geo_heat_j,donor_j,feeding,returning,extra,primary_rate,chemical_rate,apex_rate,bypass_rate,persistent_extra\n";
        paths<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,links,biomass,dormant,"
            "resting_c,reserve_c,awakenings,feeding,returning,extra,basal,mid,top\n";
        snow<<std::setprecision(17)<<"variant,n,year,sun,ppm,co2_w,cover,ice_m,water_c,air_c,albedo,opening,"
            "start,thaw,censored,emitted,air,sequestered,weathered,carbon_error,heat_error\n";
        seasons<<std::setprecision(17)<<"variant,n,delta,step,row,sun_w,air_c,water_c,cover,albedo,cloud,vapour_w\n";
        transition<<std::setprecision(17)<<"variant,n,bin,cell,water_c,cover,ppm,ppb,error\n";
        polar<<std::setprecision(17)<<"variant,n,year,mean_open,peak_open,local_open,polar_open,ice_m,water_c,error\n";
        meals<<std::setprecision(17)<<"variant,n,forced,seed,habitat,predator,prey,first_year,gross_c_year,apex_total_c_year,stock_fraction\n";
        latitude<<"variant,n,forced,seed,row,basal,mid,top\n";
    }
    void dump() const {
        std::cout<<"[glacial]\n"<<glacial.str()<<"[maps]\n"<<maps.str()<<"[physics]\n"<<physics.str()
                 <<"[trials]\n"<<trials.str()<<"[paths]\n"<<paths.str()<<"[latitude]\n"<<latitude.str()<<"[snow]\n"<<snow.str()
                 <<"[seasons]\n"<<seasons.str()<<"[transition]\n"<<transition.str()<<"[polar]\n"<<polar.str()<<"[meals]\n"<<meals.str();
    }
};

Grid clearSky() {
    Grid g;
    g.fill(1);
    return g;
}

void glacial(Tables& t,const crises::Background& b) {
    for (int n:{1,2}) for (double delta:{0.,-6.,2.}) {
        auto legacy=physics::setup(b.forcing,0,b.transport,b.albedo);
        auto s=climate::setup(b.forcing,0,b.transport,b.albedo);
        double error=0;
        for (int i=0;i<100*n;++i) {
            physics::step(legacy,clearSky(),100./n,delta,true,true,true,true,false);
            climate::step(s,clearSky(),100./n,delta,280,700,1,23.44,false,true,true,true,12,false);
            error=std::max({error,s.heatError,s.airError,s.oceanError,s.massError,s.saltError});
        }
        ensure(error<1e-8);
        for (int k=0;k<256;++k)
            t.glacial<<n<<','<<delta<<','<<k<<','<<legacy.ice.waterC[k]<<','<<legacy.airC[k]<<','<<s.ice.waterC[k]<<','
                     <<s.ice.concentration[k]<<','<<s.ice.iceM[k]<<','<<s.ice.salinity[k]<<','<<error<<','
                     <<s.airC[k]<<','<<s.albedo[k]<<'\n';
    }
}

void polar(Tables& t,const climate::State& cold) {
    for (string_view id:{"full","no_seasons","no_tilt","no_feedback"}) for (int n:{12,24,48}) {
        auto s=cold;
        s.phase=0;
        for (int y=1;y<=100;++y) {
            double peak=0,avg=0,local=0,high=0,error=0;
            for (int i=0;i<n;++i) {
                climate::step(s,clearSky(),1./n,0,10000,700,.94,id=="no_tilt" ? 0. : 23.44,
                              id!="no_seasons",true,true,true,n,false,id!="no_feedback");
                const auto& c=s.ice.concentration;
                const double open=1-mean(c);
                avg+=open;
                peak=std::max(peak,open);
                local=std::max(local,1-*std::min_element(c.begin(),c.end()));
                const double polar=1-(std::accumulate(c.begin(),c.begin()+16,0.)+
                                      std::accumulate(c.end()-16,c.end(),0.))/32;
                high=std::max(high,polar);
                error=std::max({error,s.heatError,s.massError,s.saltError});
            }
            ensure(error<1e-8);
            t.polar<<id<<','<<n<<','<<y<<','<<avg/n<<','<<peak<<','<<local<<','<<high<<','
                   <<mean(s.ice.iceM)<<','<<mean(s.ice.waterC)<<','<<error<<'\n';
        }
    }
}

void snowballs(Tables& t,const crises::Background& b) {
    for (auto v:carbon::cases) for (int n:{1,2}) {
        auto s=climate::setup(b.forcing,0,b.transport,b.albedo);
        climate::snowball(s,25);
        carbon::Carbon c;
        const bool fixed=v=="fixed" || v=="modern_fixed" || v=="fixed_no_source";
        const double sun=v=="modern_sun" || v=="modern_fixed" ? 1 : .94;
        double y=0,error=0,opening=-1,start=-1;
        int j=0;
        while (y<carbon::horizon && !c.limited) {
            const double dt=c.advance(v,std::min(10000./n,carbon::horizon-y),mean(s.ice.concentration));
            y+=dt;
            climate::step(s,clearSky(),dt,0,c.ppm(),700,sun,23.44,false,true,v!="no_gas",true,12,false,!fixed);
            error=std::max({error,s.heatError,s.massError,s.saltError,s.airError,s.oceanError});
            ensure(error<1e-8);
            const double cover=mean(s.ice.concentration);
            if (v=="full" && n==1 && c.limited) polar(t,s);
            const bool cross=(cover<.99 && opening<0) || ((cover<.5)!=(start>=0));
            if (cover<.99 && opening<0) opening=y;
            if (cover>=.5) start=-1;
            else if (start<0) start=y;
            // Keep each transition and the first, last and 100 kyr checkpoints.
            ++j;
            if (cross || j==1 || y==carbon::horizon || c.limited || std::fmod(y,1e5)==0)
                t.snow<<v<<','<<n<<','<<y<<','<<sun<<','<<c.ppm()<<','<<s.co2Wm2<<','<<cover<<','
                      <<mean(s.ice.iceM)<<','<<mean(s.ice.waterC)<<','<<mean(s.airC)<<','<<mean(s.albedo)<<','
                      <<opening<<','<<start<<','<<(start>=0 && y-start>=1e5)<<','<<c.limited<<','
                      <<c.emitted<<','<<c.air<<','<<c.sequestered<<','<<c.weathered<<','<<c.error<<','<<error<<'\n';
        }
    }
}

void transition(Tables& t,const crises::Background& b) {
    for (int n:{1,2}) for (string_view v:{"full","constant","co2","ch4"}) {
        const double dt=100./n;
        auto s=climate::setup(b.forcing,0,b.transport,b.albedo);
        for (int i=0;i<100*n;++i)
            climate::step(s,clearSky(),dt,0,190,380,1,23.44,false,true,true,true,12,false);
        for (int bin=9;bin>=0;--bin) {
            Grid water{};
            double cover=0,co2=0,ch4=0,error=0;
            const int count=20*n;
            for (int i=0;i<count;++i) {
                const double bp=(bin+1)*2000-(i+.5)*dt;
                const double u=std::clamp((18000-bp)/7000.,0.,1.);
                const double a=190+(v=="full" || v=="co2" ? 90*u : 0);
                const double m=380+(v=="full" || v=="ch4" ? 320*u : 0);
                climate::step(s,clearSky(),dt,0,a,m,1,23.44,false,true,true,true,12,false);
                co2+=a/count;
                ch4+=m/count;
                cover+=mean(s.ice.concentration)/count;
                for (int k=0;k<256;++k) water[k]+=s.ice.waterC[k]/count;
                error=std::max({error,s.heatError,s.massError,s.saltError});
            }
            ensure(error<1e-8);
            for (int k=0;k<256;++k)
                t.transition<<v<<','<<n<<','<<bin<<','<<k<<','<<water[k]<<','<<cover<<','<<co2<<','<<ch4<<','<<error<<'\n';
        }
    }
}

void seasons(Tables& t,const crises::Background& b) {
    for (int n:{1,2}) for (double delta:{0.,-6.,2.}) {
        auto s=climate::setup(b.forcing,0,b.transport,b.albedo);
        for (int i=0;i<100*n;++i)
            climate::step(s,clearSky(),100./n,delta,280,700,1,23.44,false,true,true,true,12,false);
        for (string_view v:{"full","no_seasons","no_tilt"}) {
            auto a=s;
            for (int j=0;j<120*n;++j) {
                climate::step(a,clearSky(),1./(12*n),delta,280,700,1,v=="no_tilt" ? 0. : 23.44,
                              v!="no_seasons",true,true,true,12*n,false);
                ensure(std::max({a.heatError,a.saltError,a.massError})<1e-8);
                if (j<108*n) continue;
                for (int i=0;i<16;++i) {
                    const auto zonal=[i](const Grid& g) {
                        return std::accumulate(g.begin()+16*i,g.begin()+16*(i+1),0.)/16;
                    };
                    t.seasons<<v<<','<<n<<','<<delta<<','<<j-108*n+1<<','<<i<<','<<zonal(a.sunlightWm2)<<','
                             <<zonal(a.airC)<<','<<zonal(a.ice.waterC)<<','<<zonal(a.ice.concentration)<<','
                             <<zonal(a.albedo)<<','<<zonal(a.cloud)<<','<<zonal(a.vapourWm2)<<'\n';
                }
            }
        }
    }
}


struct Environment {
    web::Environment bio;
    Grid par{},gross{},underGross{};
};
// Reevaluate S14 gas exchange without subtracting nearly equal dissolved
// concentrations. The chord slope dDIC/dCO2 is exact across the two H
// roots. The upper and lower inventories here are from BEFORE the step.
double exchange(const ocean::State& sea,const Grid& top,const Grid& bottom,const Grid& sediment,
                const Grid& rate,const Grid& vent,double dt,double ppm) {
    using namespace ocean::detail;
    double sum=0;
    for (int i=0;i<256;++i) {
        const auto& layer=sea.layers[0];
        const auto c=constants(layer,i,ppm);
        const double x=c.k1*c.co2/alk;
        const double h0=.5*(x+std::sqrt(x*(x+8*c.k2)));
        const double h=std::pow(10.,-layer.pH[i]);
        const double dic0=alk-alk*c.k2/(h0+2*c.k2)+c.co2;
        const double slope=1+c.k1*c.k2/(h*h0+2*c.k2*(h+h0));
        const double m=dt*25*(1+4*vent[i]),r=m/(lower+m);
        const double f=rate[i]*dt,deposit=std::pow(5.,-.858)*f;
        const double returned=f-deposit+(1-burial)*std::max(0.,deposit-(sea.sedimentGCm2[i]-sediment[i]));
        const double excess=upper*(top[i]-dic0)+r*lower*(bottom[i]-dic0)+(r*returned-f)/unit;
        const double k=velocities(layer.tempC[i],1).carbon*dt;
        sum-=unit*k*excess/(k+(upper+r*lower)*slope);
    }
    return sum/256;
}

struct Column {
    climate::State model;
    const ice::State& frozen;
    Grid light=clearSky();
    double quadError=0,absorbed=0,outgoing=0,basal=0;
    ocean::State sea;
    Grid lower{};
    double heat=0,latent=0,moved=0,frozenM=0,meltedM=0,gas=0,stable=0,organic=0;
    double heatError=0,massError=0,saltError=0,oceanError=0;
    double age;
    string_view v;
    Grid vent;
    Column(const crises::Background& b,string_view variant)
        :model(climate::setup(b.forcing,0,b.transport,b.albedo)),frozen(model.ice),age(66),v(variant),vent(mask()) {}

    void step(double dt,bool spinup) {
        climate::step(model,light,dt,0,560,700,1,v=="no_tilt" ? 0 : 23.44,v!="no_seasons",
                      v!="no_clouds",v!="no_gases",v!="no_vapour",12,!spinup,
                      v!="no_feedback" && !v.starts_with("fixed_"));
        heatError=std::max({heatError,model.heatError,model.airError,model.oceanError});
        saltError=std::max(saltError,model.saltError);
        massError=std::max(massError,model.massError);
    }

    Environment advance(double year,double years,bool forced) {
        const bool initial=year==0;
        if (initial) {
            for (int k=0;k<100;++k) step(100,true);
        } else {
            if (forced) {
                const double dir=1;
                light=dust::light(year-years,year,dir);
                const auto finer=dust::light(year-years,year,dir,2);
                for (int i=0;i<256;++i) quadError=std::max(quadError,std::abs(light[i]-finer[i]));
                ensure(quadError<1e-8);
            }
            step(years,false);
        }
        auto chemistry=model.climate;
        const double ppm=560;
        Environment e{};
        e.bio.refuge=vent;
        Grid surplus{};
        const double o2=regions::geology::evaluate(age).o2Pct*chemistry.massKg/cl::initialMassKg;
        for (int i=0;i<256;++i) {
            e.bio.geothermalWm2[i]=.1*vent[i];
            const double w=frozen.waterC[i];
            ensure(w>=-3 && w<=40);
            // The S14 exchange parameterization retains its warm limit.
            // Physical water and consumer temperatures never take this floor.
            chemistry.waterC[i]=std::max(0.,w);
            chemistry.oxygenMgL[i]=regions::geology::detail::saturation(w,o2);
            const double destination=std::max(ice::detail::freezing(frozen.salinity[i]),w-8);
            const double m=years*25*(1+4*vent[i]);
            lower[i]=initial ? destination : (450*lower[i]+m*destination)/(450+m);
            const auto light=optics::evaluate(model.climate.meanPAR[i],frozen.iceM[i],
                                              frozen.concentration[i]);
            e.par[i]=light.transmitted;
            e.gross[i]=light.gross;
            e.underGross[i]=light.underGross;
            surplus[i]=light.exportC;
            ensure(std::abs(light.transmitted+light.reflectedOrAbsorbed-model.climate.meanPAR[i])<
                   1e-12*std::max(1.,model.climate.meanPAR[i]));
        }
        if (initial) sea=ocean::setup(chemistry,age,ppm);
        // Avoid loss of relative precision in the long near-equilibrium
        // gas exchange solves. One external rate throughout each interval.
        const int steps=static_cast<int>(std::ceil(years/1250.));
        for (int j=0;j<steps;++j) {
            const double dt=years/steps;
            const auto upper=sea.layers[0].dicMolKg,deep=sea.layers[1].dicMolKg,sediment=sea.sedimentGCm2;
            ocean::step(sea,chemistry,age,ppm,surplus,dt,vent);
            if (!initial) {
                organic+=sea.organicGCm2;
                gas+=sea.gasGCm2;
                stable+=exchange(sea,upper,deep,sediment,surplus,vent,dt,ppm);
            }
            oceanError=std::max({oceanError,sea.carbonResidual,sea.oxygenResidual,
                    std::abs(sea.organicGCm2-mean(surplus)*dt)/std::max(1.,sea.organicGCm2)});
        }
        if (initial) sea.buriedGCm2.fill(0);
        else {
            heat+=model.externalJm2;
            absorbed+=model.absorbedJm2;
            outgoing+=model.outgoingJm2;
            basal+=model.basalJm2;
            latent+=frozen.latentJm2;
            moved+=frozen.volumeMoved;
            frozenM+=frozen.frozenM;
            meltedM+=frozen.meltedM;
        }
        ensure(std::max({heatError,saltError,massError,oceanError})<1e-8);
        e.bio.exportC=surplus;
        for (int i=0;i<2;++i) {
            const auto& a=sea.layers[i];
            e.bio.layers[i]={i==0 ? frozen.waterC : lower,a.oxygenMgL,i==0 ? e.par : Grid{},
                             a.calcifierStress,a.sulfideStress};
        }
        return e;
    }

    void emit(Tables& t,double y,const Environment& e,int n,bool forced) const {
        const double carbon=1025.*12*(50*mean(sea.layers[0].dicMolKg)+450*mean(sea.layers[1].dicMolKg))
                            +mean(sea.sedimentGCm2)+mean(sea.buriedGCm2);
        t.physics<<v<<','<<n<<','<<forced<<','<<y<<','<<mean(frozen.waterC)<<','<<mean(frozen.iceM)<<','
                 <<mean(frozen.concentration)<<','<<mean(frozen.salinity)<<','<<carbon<<','<<gas<<','<<stable<<','<<organic
                 <<','<<heat<<','<<latent<<','<<model.energyJm2<<','<<moved<<','<<frozenM
                 <<','<<meltedM<<','<<mean(model.climate.meanPAR)<<','<<mean(e.par)<<','<<mean(e.gross)<<','
                 <<mean(e.underGross)<<','<<mean(e.bio.exportC)<<','<<heatError<<','<<saltError<<','
                 <<massError<<','<<oceanError<<','<<mean(model.airC)<<','<<mean(light)
                 <<','<<mean(model.albedo)<<','<<model.exchangeWm2<<','<<model.transportedWm2<<','<<quadError
                 <<','<<absorbed<<','<<outgoing<<','<<basal<<','<<model.co2Wm2<<','<<model.ch4Wm2
                 <<','<<mean(model.vapourWm2)<<','<<mean(model.cloud)<<','<<model.meanCloudSW<<','
                 <<model.meanCloudLW<<','<<model.seasonalFraction<<'\n';
        if (v=="full" && n==1 && forced && (y==0 || y==1./24 || y==.25 || y==1 || y==5 || y==10 || y==20 || y==1e6)) {
            for (int i=0;i<256;++i)
                t.maps<<y<<','<<i<<','<<model.airC[i]<<','<<frozen.tempC[i]<<','<<frozen.waterC[i]<<','
                      <<lower[i]<<','<<frozen.salinity[i]<<','<<frozen.iceM[i]<<','<<frozen.concentration[i]<<','
                      <<model.climate.meanPAR[i]<<','<<e.par[i]<<','<<e.gross[i]<<','<<e.underGross[i]<<','
                      <<e.bio.exportC[i]<<','<<sea.layers[0].oxygenMgL[i]<<','<<light[i]<<','
                      <<(y ? dust::depth(y)[i] : 0)<<','<<model.albedo[i]<<'\n';
        }
    }
};
void simulate(Tables& t,const crises::Background& bkg,string_view v,int n,bool forced) {
    Column column(bkg,v);
    const auto start=column.advance(0,10000,false);
    std::vector<web::World> worlds;
    for (std::uint64_t seed=1;seed<=4;++seed)
        worlds.emplace_back(start.bio,web::Config{true,true,true,seed,!v.ends_with("no_vents"),
              !v.ends_with("no_chemo"),!v.ends_with("no_omnivory"),!v.ends_with("no_switching"),
              !v.ends_with("no_heating")});
    const auto calendar=crises::boundaries(1);
    const auto times=crises::boundaries(n);
    std::size_t date=1;
    std::array<int,4> count{256,256,256,256};
    for (std::size_t j=0;j<times.size();++j) {
        const double y=times[j],dt=j ? y-times[j-1] : 0.;
        auto e=j ? column.advance(y,dt,forced) : start;
        double elapsed=0;
        if (j && y==calendar.at(date)) {
            elapsed=y-calendar[date-1];
            ++date;
        }
        const bool checkpoint=y==0 || y==1 || y==5 || y==10 || y==20 || y==1e6;
        column.emit(t,y,e,n,forced);
        for (int i=0;i<4;++i) {
            if (j) {
                ensure(worlds[i].step(e.bio,dt,elapsed)==e.bio.exportC);
            }
            const auto b=worlds[i].read();
            ensure(count[i]>=b.alive && b.alive>=b.activeSpecies);
            count[i]=b.alive;
            ensure(std::abs(b.organicC/256-column.organic)<=1e-9*std::max(1.,column.organic));
            t.paths<<v<<','<<n<<','<<forced<<','<<y<<','<<i+1<<','<<b.alive<<','<<b.activeSpecies
                       <<','<<b.links<<','<<b.biomassC<<','<<b.dormant<<','<<b.restingC<<','
                       <<b.reserveC<<','<<b.awakenings<<','<<b.feedingLinks<<','<<b.returningLinks
                       <<','<<b.altLinks<<','<<b.survivors[0]<<','<<b.survivors[1]<<','<<b.survivors[2]<<'\n';
            if (checkpoint) {
                const bool valid=b.alive>=128 && b.localTop[0]>0 && b.localTop[1]>0;
                t.trials<<v<<','<<n<<','<<forced<<','<<y<<','<<i+1<<','<<b.alive<<','<<b.activeSpecies<<','
                        <<b.occupied<<','<<b.links<<','<<b.biomassC;
                for (int value:b.survivors) t.trials<<','<<value;
                t.trials<<','<<b.localTop[0]<<','<<b.localTop[1]<<','<<b.recolonizations<<','<<b.established
                        <<','<<b.transient<<','<<b.restoredLinks<<','<<b.movedC<<','<<b.settledC<<','
                        <<b.lostC<<','<<b.organicC<<','<<valid<<','<<b.thermalC<<','<<b.thermalO2<<','
                        <<b.restingC<<','<<b.reserveC<<','<<b.maintenanceC<<','<<b.respirationC<<','
                        <<b.oxygenRequestO2<<','<<b.reserveLossC<<','<<b.dormant<<','<<b.hibernating
                        <<','<<b.arrested<<','<<b.banked<<','<<b.awakenings<<','<<b.restDeaths<<','
                        <<b.debrisC<<','<<b.releasedC<<','<<b.detritusIntakeC<<','<<b.alternativeIntakeC
                        <<','<<b.detritusO2<<','<<b.decayC<<','<<b.partial<<','<<b.activeLocal<<','
                        <<b.chemoC<<','<<b.chemoIntakeC<<','<<b.chemoO2<<','<<b.omnivoreIntakeC<<','
                        <<b.switchCostC<<','<<b.geoHeatJ<<','<<b.donorJ<<','<<b.feedingLinks<<','
                        <<b.returningLinks<<','<<b.altLinks<<','
                        <<b.primaryIntakeRate<<','<<b.chemicalRate<<','<<b.apexIntakeRate<<','<<b.apexBypassRate
                        <<','<<b.persistentExtra<<'\n';
            }
            if (y==1e6 && forced && (v=="full" || v=="no_feedback"))
                worlds[i].writeMeals(t.meals,v,n,forced,i+1);
            if (y==1e6) for (int row=0;row<16;++row) {
                t.latitude<<v<<','<<n<<','<<forced<<','<<i+1<<','<<row;
                for (const auto& tier:b.latitude) t.latitude<<','<<tier[row];
                t.latitude<<'\n';
            }
        }
    }
    ensure(date==calendar.size());
}

void scan(const crises::Background& b,bool controls) {
    Tables t;
    for (bool forced:{false,true}) {
        if (controls && forced) break;
        for (auto v:variants) simulate(t,b,v,1,forced);
        for (auto v:{"full","no_feedback"}) simulate(t,b,v,2,forced);
    }
    if (!controls) {
        glacial(t,b);
        snowballs(t,b);
        seasons(t,b);
        transition(t,b);
    }
    t.dump();
}

void verify() {
    dust::verify();
    climate::verify();
    carbon::verify();
    ocean::verify();
    optics::verify();
    web::verify();
}
} // namespace thaw

int main(int argc,char** argv) {
    using namespace thaw;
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
        std::cerr<<"Thaw replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

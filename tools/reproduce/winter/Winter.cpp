// GPU-TWIN: exempt — optional offline ice and consumer experiment.
#include "Dust.h"
#include "Physics.h"
#include "Web.h"
#include "../cryosphere/Optics.h"
#include "../crises/Pulse.h"
#include "../refugia/Layers.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace winter {
namespace ice=cryosphere::ice;
namespace optics=cryosphere::optics;
using crises::ensure;
using crises::mean;
using crises::Grid;
using std::string_view;
namespace ocean=refugia::ocean;
namespace cl=geologic::climate;
constexpr string_view variants[]={"full",
                                  "uniform",
                                  "opposite",
                                  "no_feedback",
                                  "no_currents",
                                  "no_diffusion",
                                  "no_coupling",
                                  "no_stagger",
                                  "no_detritus",
                                  "no_alternative",
                                  "no_rest",
                                  "no_migration",
                                  "no_regulation",
                                  "legacy_exit",
                                  "fixed_legacy_exit","fixed_no_stagger","fixed_no_detritus","fixed_no_alternative"};

Grid mask() {
    Grid m{};
    for (int i=0;i<256;++i) m[i]=(i%16-i/32)%4==0;
    return m;
}

struct Tables {
    std::ostringstream glacial,maps,physics,trials,paths,latitude,restart;
    Tables() {
        glacial<<std::setprecision(17)<<"n,delta,cell,legacy_c,clipped_c,water_c,cover,ice_m,salinity,error,air_c,albedo\n";
        maps<<std::setprecision(17)<<"year,cell,air_c,skin_c,water_c,lower_c,salinity,ice_m,cover,"
            "incident,transmitted,gross,ice_gross,export_rate,o2,light,tau,albedo\n";
        physics<<std::setprecision(17)<<"variant,n,forced,year,water_c,ice_m,cover,salinity,carbon_g_m2,"
            "gas_c,organic_c,heat_j_m2,latent_j_m2,energy_j_m2,moved_m3,frozen_m,melted_m,incident,"
            "transmitted,gross,ice_gross,export_rate,heat_error,salt_error,mass_error,ocean_error,air_c,light,alb,exchange_wm2,transport_wm2,quad_error,absorbed_j,outgoing_j,basal_j\n";
        trials<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,occupied,links,biomass,basal,mid,top,"
            "top_upper,top_other,arrivals,established,transient,restored,moved_c,settled_c,lost_c,export_c,viable,"
            "thermal_c,thermal_o2,resting_c,reserve_c,maintenance_c,respiration_c,request_o2,reserve_loss_c,"
            "dormant,hibernating,arrested,banked,awakenings,rest_deaths,debris,released,detritus,alternative,detritus_o2,decay,partial,active_local\n";
        paths<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,links,biomass,dormant,"
            "resting_c,reserve_c,awakenings\n";
        restart<<std::setprecision(17)<<"n,feedback,phase,year,water_c,cover,ice_m,albedo,absorbed_wm2,"
                                        "outgoing_wm2,basal_wm2,net_wm2,energy_j_m2,error\n";
        latitude<<"variant,n,forced,seed,row,basal,mid,top\n";
    }
    void dump() const {
        std::cout<<"[glacial]\n"<<glacial.str()<<"[maps]\n"<<maps.str()<<"[physics]\n"<<physics.str()
                 <<"[trials]\n"<<trials.str()<<"[paths]\n"<<paths.str()<<"[latitude]\n"<<latitude.str()<<"[restart]\n"<<restart.str();
    }
};

Grid clearSky() {
    Grid g;
    g.fill(1);
    return g;
}

void glacial(Tables& t,const crises::Background& b) {
    for (int n:{1,2}) for (double delta:{0.,-6.,2.}) {
        auto c=cl::setup(b.forcing,0);
        cl::step(c,b.forcing,0,delta,1,10000,b.transport,b.albedo,0);
        auto legacy=ice::setup(c);
        auto s=physics::setup(b.forcing,0,b.transport,b.albedo);
        double error=0;
        for (int i=0;i<100*n;++i) {
            ice::step(legacy,c,100./n);
            physics::step(s,clearSky(),100./n,delta,true,true,true,true,false);
            error=std::max({error,s.heatError,s.airError,s.oceanError,s.massError,s.saltError});
        }
        ensure(error<1e-8);
        for (int k=0;k<256;++k)
            t.glacial<<n<<','<<delta<<','<<k<<','<<legacy.waterC[k]<<','<<c.waterC[k]<<','<<s.ice.waterC[k]<<','
                     <<s.ice.concentration[k]<<','<<s.ice.iceM[k]<<','<<s.ice.salinity[k]<<','<<error<<','
                     <<s.airC[k]<<','<<s.albedo[k]<<'\n';
    }
}

// Post-run audit. Keep modern, cooling and restart as distinct snapshots.
// Phase 0 uses the original modern start. Phases 1 and 2 form a second
// trajectory from that same start, retaining the ice inventory at restart.
void restart(Tables& t,const crises::Background& b) {
    for (int n:{1,2}) for (bool feedback:{false,true}) {
        auto s=physics::setup(b.forcing,0,b.transport,b.albedo);
        for (int stage=0;stage<3;++stage) {
            if (stage==1) s=physics::setup(b.forcing,0,b.transport,b.albedo);
            for (int i=1;i<=100*n;++i) {
                const double dt=100./n;
                physics::step(s,clearSky(),dt,stage==1 ? -6 : 0,feedback,true,true,true,false);
                const double error=std::max({s.heatError,s.airError,s.oceanError,s.massError,s.saltError});
                ensure(error<1e-8);
                const double seconds=dt*cl::detail::year;
                t.restart<<n<<','<<feedback<<','<<stage<<','<<i*dt<<','<<mean(s.ice.waterC)<<','
                    <<mean(s.ice.concentration)<<','<<mean(s.ice.iceM)<<','<<mean(s.albedo)<<','
                    <<s.absorbedJm2/seconds<<','<<s.outgoingJm2/seconds<<','<<s.basalJm2/seconds<<','
                    <<s.netWm2<<','<<s.energyJm2<<','<<error<<'\n';
            }
        }
    }
}

struct Environment {
    web::Environment bio;
    Grid par{},gross{},underGross{};
};
struct Column {
    physics::State model;
    const ice::State& frozen;
    Grid light=clearSky();
    double quadError=0,absorbed=0,outgoing=0,basal=0;
    ocean::State sea;
    Grid lower{};
    double heat=0,latent=0,moved=0,frozenM=0,meltedM=0,gas=0,organic=0;
    double heatError=0,massError=0,saltError=0,oceanError=0;
    double age;
    string_view v;
    Grid vent;
    Column(const crises::Background& b,string_view variant)
        :model(physics::setup(b.forcing,66,b.transport,b.albedo)),frozen(model.ice),age(66),v(variant),vent(mask()) {}

    void step(double dt,bool spinup) {
        physics::step(model,light,dt,0,v!="no_feedback" && !v.starts_with("fixed_"),v!="no_currents",v!="no_diffusion",v!="no_coupling",!spinup);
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
                const double dir=v=="uniform" ? 0 : v=="opposite" ? -1 : 1;
                light=dust::light(year-years,year,dir);
                const auto finer=dust::light(year-years,year,dir,2);
                for (int i=0;i<256;++i) quadError=std::max(quadError,std::abs(light[i]-finer[i]));
                ensure(quadError<1e-8);
            }
            step(years,false);
        }
        auto chemistry=model.climate;
        const double ppm=regions::geology::evaluate(age).co2Ppm;
        Environment e{};
        e.bio.refuge=vent;
        Grid surplus{};
        const double o2=regions::geology::evaluate(age).o2Pct*chemistry.massKg/cl::initialMassKg;
        for (int i=0;i<256;++i) {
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
            ocean::step(sea,chemistry,age,ppm,surplus,dt,vent);
            if (!initial) {
                organic+=sea.organicGCm2;
                gas+=sea.gasGCm2;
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
                 <<mean(frozen.concentration)<<','<<mean(frozen.salinity)<<','<<carbon<<','<<gas<<','<<organic
                 <<','<<heat<<','<<latent<<','<<model.energyJm2<<','<<moved<<','<<frozenM
                 <<','<<meltedM<<','<<mean(model.climate.meanPAR)<<','<<mean(e.par)<<','<<mean(e.gross)<<','
                 <<mean(e.underGross)<<','<<mean(e.bio.exportC)<<','<<heatError<<','<<saltError<<','
                 <<massError<<','<<oceanError<<','<<mean(model.airC)<<','<<mean(light)
                 <<','<<mean(model.albedo)<<','<<model.exchangeWm2<<','<<model.transportedWm2<<','<<quadError
                 <<','<<absorbed<<','<<outgoing<<','<<basal<<'\n';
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
        worlds.emplace_back(start.bio,web::Config{v!="no_regulation",v!="no_rest",v!="no_migration",seed,
              !v.ends_with("no_stagger"),!v.ends_with("no_detritus"),!v.ends_with("no_alternative"),v.ends_with("legacy_exit")});
    const auto calendar=crises::boundaries(1);
    std::vector<double> times{0};
    for (std::size_t k=1;k<calendar.size();++k) {
        const int steps=n==4 && calendar[k-1]>=40 ? 1 : n;
        for (int j=1;j<=steps;++j)
            times.push_back(j==steps ? calendar[k] : calendar[k-1]+(calendar[k]-calendar[k-1])*j/steps);
    }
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
                       <<b.reserveC<<','<<b.awakenings<<'\n';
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
                        <<','<<b.detritusO2<<','<<b.decayC<<','<<b.partial<<','<<b.activeLocal<<'\n';
            }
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
        for (int n:{2,4}) for (auto v:{"full","no_feedback"}) simulate(t,b,v,n,forced);
    }
    if (!controls) {
        glacial(t,b);
        restart(t,b);
    }
    t.dump();
}

void verify() {
    dust::verify();
    physics::verify();
    ocean::verify();
    optics::verify();
    web::verify();
}
} // namespace winter

int main(int argc,char** argv) {
    using namespace winter;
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
        std::cerr<<"Winter replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

// GPU-TWIN: exempt — optional offline ice and consumer experiment.
#include "Ice.h"
#include "Optics.h"
#include "Response.h"
#include "../crises/Pulse.h"
#include "../refugia/Layers.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace cryosphere {
using crises::ensure;
using crises::mean;
using crises::Grid;
using std::string_view;
namespace ocean=refugia::ocean;
namespace cl=geologic::climate;
constexpr string_view variants[]={"full","no_drift","transparent","no_regulation","no_rest",
                                  "no_migration","no_access","no_vent","fixed_temperature","no_adaptation"};

Grid mask() {
    Grid m{};
    for (int i=0;i<256;++i) m[i]=(i%16-i/32)%4==0;
    return m;
}

struct Tables {
    std::ostringstream glacial,maps,physics,trials,paths,latitude;
    Tables() {
        glacial<<std::setprecision(17)<<"n,cooling,cell,reservoir_c,clipped_c,water_c,cover,ice_m,salinity,error\n";
        maps<<std::setprecision(17)<<"year,cell,reservoir_c,skin_c,water_c,lower_c,salinity,ice_m,cover,"
            "incident,transmitted,gross,ice_gross,export_rate,o2\n";
        physics<<std::setprecision(17)<<"variant,n,forced,year,water_c,ice_m,cover,salinity,carbon_g_m2,"
            "gas_c,organic_c,heat_j_m2,latent_j_m2,energy_j_m2,moved_m3,frozen_m,melted_m,incident,"
            "transmitted,gross,ice_gross,export_rate,heat_error,salt_error,mass_error,ocean_error\n";
        trials<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,occupied,links,biomass,basal,mid,top,"
            "top_upper,top_other,arrivals,established,transient,restored,moved_c,settled_c,lost_c,export_c,viable,"
            "thermal_c,thermal_o2,resting_c,reserve_c,maintenance_c,respiration_c,request_o2,reserve_loss_c,"
            "dormant,hibernating,arrested,banked,awakenings,rest_deaths\n";
        paths<<std::setprecision(17)<<"variant,n,forced,year,seed,alive,active,links,biomass,dormant,"
            "resting_c,reserve_c,awakenings\n";
        latitude<<"variant,n,forced,seed,row,basal,mid,top\n";
    }
    void dump() const {
        std::cout<<"[glacial]\n"<<glacial.str()<<"[maps]\n"<<maps.str()<<"[physics]\n"<<physics.str()
                 <<"[trials]\n"<<trials.str()<<"[paths]\n"<<paths.str()<<"[latitude]\n"<<latitude.str();
    }
};

void glacial(Tables& t,const crises::Background& b) {
    // Prescribed thermal contrast applied once to the S12 source.
    for (int n:{1,2}) for (double cooling:{0.,6.}) {
        auto c=cl::setup(b.forcing,0);
        cl::step(c,b.forcing,0,-cooling,1,10000,b.transport,b.albedo,0);
        auto s=ice::setup(c);
        double error=0;
        for (int i=0;i<100*n;++i) {
            ice::step(s,c,100./n);
            error=std::max({error,s.heatError,s.massError,s.saltError});
        }
        ensure(error<1e-8);
        for (int k=0;k<256;++k)
            t.glacial<<n<<','<<cooling<<','<<k<<','<<c.tempC[k]<<','<<c.waterC[k]<<','<<s.waterC[k]<<','
                     <<s.concentration[k]<<','<<s.iceM[k]<<','<<s.salinity[k]<<','<<error<<'\n';
    }
}

struct Environment {
    web::Environment bio;
    Grid par{},gross{},underGross{};
};
struct Column {
    ice::State frozen;
    ocean::State sea;
    Grid lower{};
    double heat=0,latent=0,moved=0,frozenM=0,meltedM=0,gas=0,organic=0;
    double heatError=0,massError=0,saltError=0,oceanError=0;
    double age;
    string_view v;
    Grid vent;
    Column(const crises::Point& first,double ageMa,string_view variant)
        :frozen(ice::setup(first.climate)),age(ageMa),v(variant),vent(v=="no_vent" ? Grid{} : mask()) {}

    Environment advance(const crises::Point& p,double years,bool initial) {
        ice::step(frozen,p.climate,years,v!="no_drift");
        auto chemistry=p.climate;
        Environment e{};
        e.bio.refuge=v=="no_access" ? Grid{} : mask();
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
            const auto light=optics::evaluate(p.climate.meanPAR[i],frozen.iceM[i],
                                              frozen.concentration[i],v=="transparent",
                                              v=="clear_ice" ? .75 : v=="dim_ice" ? 3. : 1.5);
            e.par[i]=light.transmitted;
            e.gross[i]=light.gross;
            e.underGross[i]=light.underGross;
            surplus[i]=light.exportC;
            ensure(std::abs(light.transmitted+light.reflectedOrAbsorbed-p.climate.meanPAR[i])<
                   1e-12*std::max(1.,p.climate.meanPAR[i]));
        }
        if (initial) sea=ocean::setup(chemistry,age,p.ppm);
        ocean::step(sea,chemistry,age,p.ppm,surplus,years,vent);
        if (initial) sea.buriedGCm2.fill(0);
        else {
            organic+=sea.organicGCm2;
            gas+=sea.gasGCm2;
            heat+=frozen.externalJm2;
            latent+=frozen.latentJm2;
            moved+=frozen.volumeMoved;
            frozenM+=frozen.frozenM;
            meltedM+=frozen.meltedM;
        }
        heatError=std::max(heatError,frozen.heatError);
        saltError=std::max(saltError,frozen.saltError);
        massError=std::max(massError,frozen.massError);
        oceanError=std::max({oceanError,sea.carbonResidual,sea.oxygenResidual,
                    std::abs(sea.organicGCm2-mean(surplus)*years)/std::max(1.,sea.organicGCm2)});
        ensure(std::max({heatError,saltError,massError,oceanError})<1e-8);
        e.bio.exportC=surplus;
        for (int i=0;i<2;++i) {
            const auto& a=sea.layers[i];
            e.bio.layers[i]={i==0 ? frozen.waterC : lower,a.oxygenMgL,i==0 ? e.par : Grid{},
                             a.calcifierStress,a.sulfideStress};
        }
        return e;
    }

    void emit(Tables& t,const crises::Point& p,const Environment& e,int n,bool forced) const {
        const double y=p.year;
        const double carbon=1025.*12*(50*mean(sea.layers[0].dicMolKg)+450*mean(sea.layers[1].dicMolKg))
                            +mean(sea.sedimentGCm2)+mean(sea.buriedGCm2);
        t.physics<<v<<','<<n<<','<<forced<<','<<y<<','<<mean(frozen.waterC)<<','<<mean(frozen.iceM)<<','
                 <<mean(frozen.concentration)<<','<<mean(frozen.salinity)<<','<<carbon<<','<<gas<<','<<organic
                 <<','<<heat<<','<<latent<<','<<ice::detail::totals(frozen).energy<<','<<moved<<','<<frozenM
                 <<','<<meltedM<<','<<mean(p.climate.meanPAR)<<','<<mean(e.par)<<','<<mean(e.gross)<<','
                 <<mean(e.underGross)<<','<<mean(e.bio.exportC)<<','<<heatError<<','<<saltError<<','
                 <<massError<<','<<oceanError<<'\n';
        if (v=="full" && n==1 && forced && (y==0 || y==1 || y==5 || y==10 || y==20 || y==1e6)) {
            for (int i=0;i<256;++i)
                t.maps<<y<<','<<i<<','<<p.climate.tempC[i]<<','<<frozen.tempC[i]<<','<<frozen.waterC[i]<<','
                      <<lower[i]<<','<<frozen.salinity[i]<<','<<frozen.iceM[i]<<','<<frozen.concentration[i]<<','
                      <<p.climate.meanPAR[i]<<','<<e.par[i]<<','<<e.gross[i]<<','<<e.underGross[i]<<','
                      <<e.bio.exportC[i]<<','<<sea.layers[0].oxygenMgL[i]<<'\n';
        }
    }
};

void simulate(Tables& t,const crises::History& h,string_view v,int n,bool forced) {
    Column column(h.front(),crises::events[2].ageMa,v);
    const auto start=column.advance(h.front(),10000,true);
    std::vector<web::World> worlds;
    for (std::uint64_t seed=1;seed<=4;++seed)
        worlds.emplace_back(start.bio,web::Config{v!="no_regulation" && v!="no_adaptation",
             v!="no_rest" && v!="no_adaptation",v!="no_migration",seed});
    const auto calendar=crises::boundaries(1);
    std::size_t date=1;
    std::array<int,4> count{256,256,256,256};
    for (std::size_t j=0;j<h.size();++j) {
        const auto& p=h[j];
        const double dt=j ? p.year-h[j-1].year : 0.;
        auto e=j ? column.advance(p,dt,false) : start;
        if (v=="fixed_temperature") for (int k=0;k<2;++k)
            e.bio.layers[k].tempC=start.bio.layers[k].tempC;
        const double y=p.year;
        double elapsed=v=="every_step" ? dt : 0.;
        if (j && y==calendar.at(date)) {
            if (v!="every_step") elapsed=y-calendar[date-1];
            ++date;
        }
        const bool checkpoint=y==0 || y==1 || y==5 || y==10 || y==20 || y==1e6;
        if (checkpoint || v=="full") column.emit(t,p,e,n,forced);
        for (int i=0;i<4;++i) {
            if (j) {
                ensure(worlds[i].step(e.bio,dt,elapsed)==e.bio.exportC);
            }
            const auto b=worlds[i].read();
            ensure(count[i]>=b.alive && b.alive>=b.activeSpecies);
            count[i]=b.alive;
            ensure(std::abs(b.organicC/256-column.organic)<=1e-9*std::max(1.,column.organic));
            if (v=="full" || v=="every_step" || n==1)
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
                        <<','<<b.arrested<<','<<b.banked<<','<<b.awakenings<<','<<b.restDeaths<<'\n';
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

// Preserve every original S13 boundary as an exchange date. At n>2,
// refine only the early transient. A variant changes one input at a time.
crises::History diagnostic(const crises::Background& b,int n,string_view v,bool forced) {
    auto h=crises::climate(b,crises::events[2],1,false,false);
    const auto base=crises::boundaries(1);
    h.resize(1);
    const double tau=v=="short_dust" ? .75 : v=="long_dust" ? 3. : 1.5;
    const double depth=!forced ? 0 : v=="thin_dust" ? 6. : v=="thick_dust" ? 24. : 12.;
    auto p=h.front();
    for (std::size_t j=1;j<base.size();++j) {
        const int count=base[j-1]<40 ? n : 1;
        for (int k=1;k<=count;++k) {
            const double end=k==count ? base[j] : base[j-1]+(base[j]-base[j-1])*k/count;
            const double dt=end-p.year;
            p.light=0;
            for (double u:{.5-.5/std::sqrt(3.),.5+.5/std::sqrt(3.)})
                p.light+=.5*std::exp(-depth*std::exp(-(p.year+dt*u)/tau));
            p.year=end;
            cl::step(p.climate,b.forcing,crises::events[2].ageMa,0,p.light,dt,b.transport,b.albedo,.01);
            ensure(p.climate.heatResidualWm2<1e-8 && p.light>0 && p.light<=1);
            h.push_back(p);
        }
    }
    return h;
}

void scan(const crises::Background& b,bool controls) {
    Tables t;
    for (bool forced:{false,true}) {
        if (controls && forced) break;
        for (int n:{1,2}) {
            const auto h=crises::climate(b,crises::events[2],n,forced,forced);
            if (n==1) for (auto v:variants) simulate(t,h,v,n,forced);
            else for (auto v:{"full","every_step"}) simulate(t,h,v,n,forced);
        }
        for (int n:{4,8}) simulate(t,diagnostic(b,n,"full",forced),"full",n,forced);
        for (auto v:{"thin_dust","thick_dust","short_dust","long_dust","clear_ice","dim_ice"})
            simulate(t,diagnostic(b,1,v,forced),v,1,forced);
    }
    if (!controls) glacial(t,b);
    t.dump();
}

void verify() {
    crises::verifyPhysics();
    ocean::verify();
    ice::verify();
    optics::verify();
    web::verify();
}
} // namespace cryosphere

int main(int argc,char** argv) {
    using namespace cryosphere;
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
        std::cerr<<"Ice replay failed: "<<e.what()<<'\n';
        return 1;
    }
}

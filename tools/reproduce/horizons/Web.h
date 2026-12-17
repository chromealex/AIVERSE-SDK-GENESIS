#pragma once
// GPU-TWIN: exempt — optional offline ecological experiment.
#include "../thaw/Web.h"
#include <iomanip>
#include <sstream>
#include <utility>

namespace horizons::web {
struct Environment {
    bool wet;
    double tempK,exportC,oxygenMgL,geoWm2;
};

namespace detail {
using thaw::web::detail::check;
using geologic::gen::detail::sample;
constexpr double floorC=1e-10, o2PerC=32./12;
constexpr int count=48;
constexpr const char* names[]={"earth","snowball","mars","europa","enceladus"};
enum Variant { full,noInnovation,clones,noVent,noOxygen,noChange,oxygenLow,oxygenHigh,fine };
constexpr const char* variants[]={"full","no_innovation","clones","no_vent","no_oxygen",
                                  "no_change","oxygen_low","oxygen_high","fine"};

// One square metre. Incoming oxygen and reduced material are external
// boundary conditions, not inventories deducted twice from the moon.
struct Supply {
    double plants{},fixed{},donor{},oxygen{},ventO2{},mortality{};
    Supply(Environment e,Variant v) {
        check(std::isfinite(e.tempK) && std::isfinite(e.exportC) && e.exportC>=0 &&
              std::isfinite(e.oxygenMgL) && e.oxygenMgL>=0 &&
              std::isfinite(e.geoWm2) && e.geoWm2>=0,"horizons: invalid habitat");
        if (!e.wet) return;
        check(e.tempK>=240 && e.tempK<=330,"horizons: water outside scenario range");
        oxygen=e.oxygenMgL*(v==noOxygen ? 0. : v==oxygenLow ? .1 : v==oxygenHigh ? 10. : 1.);
        plants=.07*4*e.exportC;
        // S17 donor cap only. Water temperature is already supplied.
        thaw::web::Config cfg{};
        cfg.heating=false;
        cfg.chemo=v!=noVent;
        const auto src=thaw::web::detail::source(e.geoWm2,0.,.25*oxygen,cfg);
        fixed=src.carbon;
        donor=src.donor;
        ventO2=src.oxygen;
        mortality=.2*std::exp2((e.tempK-283.15)/20.);
    }
};

struct Line {
    double mass{},attack{},food{},prey{},loss{},years{},chainYears{};
    int parent=-1;
};
struct Track {
    double food{},breath{},waste{},animalO2{},splitLoss{},removed{},error{};
    double reference{},originalYears{},first=-1,firstChain=-1,peak{},peakChain{};
    bool vacated=false,oldChain=false;
    int births=0,established=0,firstId=-1;
};
struct World {
    Supply supply;
    std::array<Line,count> lines{};
    Track t;
    Variant variant;
    int seed;
    double initial{},originalChainYears{};
    World(Environment e,Variant v,int s):supply(e,v),variant(v),seed(s) {
        if (e.wet) {
            lines[0].mass=.01;      // primary prey
            lines[1]={.001,.25};    // potential founder
            lines[2]={.0005,1.};    // removed middle specialist
            lines[3]={.00005,1.};   // apex
        }
        initial=biomass();
    }
    int size() const { return 4+t.births; }
    double biomass() const {
        double value=0;
        for (int i=0;i<size();++i) value+=lines[i].mass;
        return value;
    }
    void branch(int year) {
        if (variant==noInnovation || year<=100 || year%25!=0) return;
        double pool=0;
        for (int i=1;i<size();++i) if (i==1 || i>=4) pool+=lines[i].mass;
        if (pool<=0) return;
        double pick=pool*sample(seed,year,1,0);
        for (int i=1;i<size();++i) if (i==1 || i>=4) {
            auto& a=lines[i];
            if (pick>=a.mass) { pick-=a.mass; continue; }
            const double moved=.05*a.mass;
            if (.9*moved<floorC || a.mass-moved<floorC) return;
            check(size()<count,"horizons: exhausted lineage slots");
            auto& b=lines[size()];
            a.mass-=moved;
            t.splitLoss+=.1*moved;
            b.mass=.9*moved;
            b.parent=i;
            b.attack=variant==clones ? a.attack :
                std::clamp(a.attack+.9*(sample(seed,year,1,1)-.5),0.,1.);
            ++t.births;
            return;
        }
    }

    // Holding the intake rate constant over this step permits an exact
    // stock update. Turnover is measured before applying the census floor.
    void grow(Line& a,double intake,double years,double& respiration,double& turnover) const {
        if (a.mass<=0) return;
        const double yield=.5-.1*a.attack*(1-a.attack);
        const double retained=yield*intake;
        const double removed=-std::expm1(-supply.mortality*years);
        const double next=a.mass*(1-removed)+retained*removed/supply.mortality;
        a.loss=std::max(0.,a.mass+years*retained-next);
        respiration+=years*(intake-retained);
        turnover+=a.loss;
        a.mass=next;
        if (next<floorC) { turnover+=next; a.mass=0; }
    }

    void step(double start,double years) {
        if (start==100 && variant!=noChange) {
            t.removed=lines[2].mass;
            t.vacated=t.removed>0 && t.originalYears>=50 && t.reference>0;
            t.oldChain=t.vacated && originalChainYears>=50;
            lines[2].mass=0;
        }
        if (start==std::floor(start)) branch(static_cast<int>(start));
        const double end=start+years;
        double primary=0,secondary=0;
        for (int i=0;i<size();++i) {
            auto& a=lines[i];
            a.food=a.prey=a.loss=0;
            if (i==3) continue;
            primary+=a.mass*(1-a.attack);
            secondary+=a.mass*a.attack;
        }
        // Each live gram requests 1 g C/yr. At most .525 g is respired
        // per gram taken. Allocate that oxygen before admitting demand.
        const auto ratio=[](double cap,double demand) {
            return demand>0 ? std::min(1.,cap/demand) : 0.;
        };
        const double air=ratio(supply.oxygen-supply.ventO2,.525*o2PerC*biomass());
        const double available=supply.plants+.5*supply.fixed;
        const double plant=std::min(air,ratio(available,primary));
        double respiration=0,turnover=0;
        auto& basal=lines[0];
        basal.food=basal.mass*plant;
        grow(basal,basal.food,years,respiration,turnover);
        const double harvest=std::min(air,ratio(.1*basal.loss/years,secondary));
        double preyUse=0,middle=0;
        for (int i=1;i<size();++i) if (i!=3) {
            auto& a=lines[i];
            a.food=a.mass*(1-a.attack)*plant;
            a.prey=a.mass*a.attack*harvest;
            preyUse+=a.prey;
            grow(a,a.food+a.prey,years,respiration,turnover);
            if (a.attack>.5) middle+=.1*a.loss;
        }
        auto& apex=lines[3];
        apex.prey=std::min(air*apex.mass,middle/years);
        grow(apex,apex.prey,years,respiration,turnover);
        const double recycled=(preyUse+apex.prey)*years;
        check(air>=0 && primary*plant<=available+1e-12 && recycled<=turnover+1e-12 &&
              respiration*o2PerC<=years*(supply.oxygen-supply.ventO2)+1e-12,
              "horizons: ration or oxygen budget");
        t.food+=primary*plant*years;
        t.waste+=turnover-recycled;
        t.breath+=respiration;
        t.animalO2=t.breath*o2PerC;
        const double total=initial+t.food;
        const double diff=total-(biomass()+t.waste+t.breath+t.removed+t.splitLoss);
        t.error=std::max(t.error,std::abs(diff)/std::max(1.,total));
        check(t.error<1e-8,"horizons: stock budget");

        if (end<=100) {
            t.reference=lines[2].prey;
            const bool used=basal.mass>0 && lines[2].mass>0 && t.reference>0;
            t.originalYears=used ? t.originalYears+years : 0.;
            originalChainYears=used && apex.mass>0 && apex.prey>0 ?
                               originalChainYears+years : 0.;
        }
        for (int i=4;i<size();++i) {
            auto& a=lines[i];
            const bool use=t.vacated && a.mass>0 && basal.mass>0 && a.prey>a.food &&
                           a.prey>=.1*t.reference;
            const bool chain=use && t.oldChain && a.attack>.5 && a.loss>0 &&
                             apex.prey>0 && apex.mass>0;
            const auto prior=a.years;
            a.years=use ? prior+years : 0.;
            a.chainYears=chain ? a.chainYears+years : 0.;
            t.peak=std::max(t.peak,a.years);
            t.peakChain=std::max(t.peakChain,a.chainYears);
            if (a.years>=50 && prior<50) {
                ++t.established;
                if (t.first<0) { t.first=end; t.firstId=i; }
            }
            if (a.chainYears>=50 && t.firstChain<0) t.firstChain=end;
        }
    }
};
inline void write(std::ostream& out,const World& w,int body,Environment e,int year) {
    const auto& t=w.t;
    const auto& s=w.supply;
    int original=0,live=0,active=0,filled=0,chain=0,id=-1;
    double prey=0,trait=0,proportion=0,pool=0;
    for (int i=1;i<w.size();++i)
        if (i!=3 && w.lines[i].attack>.5) pool+=w.lines[i].loss;
    for (int i=0;i<w.size();++i) {
        const auto& a=w.lines[i];
        if (a.mass<=0) continue;
        original+=i<4;
        live+=i>=4;
        active+=a.food+a.prey>0;
        filled+=a.years>=50;
        chain+=a.chainYears>=50;
        if (a.years>=50 && (id<0 ||
            std::pair{a.chainYears>=50,a.prey}>
            std::pair{w.lines[id].chainYears>=50,prey})) {
            id=i;
            prey=a.prey;
            trait=a.attack;
            proportion=a.prey/(a.prey+a.food);
        }
    }
    const double onward=id>=0 && trait>.5 && pool>0 ? w.lines[3].prey*w.lines[id].loss/pool : 0.;
    out<<names[body]<<','<<variants[w.variant]<<','<<w.seed<<','<<year<<','<<int(e.wet)
       <<','<<e.tempK<<','<<e.exportC<<','<<s.oxygen<<','<<e.geoWm2<<','<<s.fixed<<','
       <<s.donor<<','<<s.ventO2<<','<<t.animalO2<<','<<w.initial<<','<<t.food<<','
       <<t.breath<<','<<t.waste<<','<<t.splitLoss<<','<<t.removed<<','<<w.biomass()<<','
       <<t.error<<','<<original<<','<<t.births<<','<<live<<','<<active<<','<<int(t.vacated)
       <<','<<int(t.oldChain)<<','<<t.reference<<','<<t.first<<','<<t.firstChain<<','
       <<t.peak<<','<<t.peakChain<<','<<filled<<','<<chain<<','<<id<<','
       <<(id<0 ? -1 : w.lines[id].parent)<<','<<trait<<','<<prey<<','<<proportion<<','
       <<w.lines[2].mass<<','<<w.lines[3].mass<<','<<w.lines[3].prey<<','
       <<(id<0 ? 0. : w.lines[w.lines[id].parent].attack)<<','<<(id<0 ? 0. : w.lines[id].mass)
       <<','<<onward<<','<<(id<0 ? 0. : w.lines[id].years)<<'\n';
}
} // namespace detail

inline void run(std::ostream& out,const std::array<Environment,5>& inputs) {
    using namespace detail;
    std::ostringstream data;
    data.imbue(std::locale::classic());
    data<<std::setprecision(17)
        <<"body,variant,seed,year,wet,temp_k,export_c,oxygen_mg_l,geo_w_m2,fixed_rate,"
          "donor_j_year,vent_o2_rate,animal_o2,initial_c,intake_c,respired_c,unused_c,"
          "split_loss_c,removed_c,stock_c,error,founders,births,descendants,active,vacated,"
          "old_chain,reference_rate,first,first_chain,peak,peak_chain,filled,chain,line,"
          "parent,attack,prey_rate,share,original_middle_c,apex_c,apex_rate,parent_attack,line_stock_c,to_apex_rate,duration\n";
    for (int i=0;i<5;++i) for (int v=0;v<=fine;++v) for (int seed=1;seed<=4;++seed) {
        World w(inputs[i],static_cast<Variant>(v),seed);
        const int n=v==fine ? 2 : 1;
        int now=0;
        for (int y:{0,100,101,125,150,200,400,800,1200}) {
            while (now<n*y) { w.step(double(now)/n,1./n); ++now; }
            write(data,w,i,inputs[i],y);
        }
    }
    out<<data.str();
}

inline void verify() {
    using namespace detail;
    constexpr Environment wet{true,283.15,.1,8.,.1};
    World dim(wet,noOxygen,1),dry({false,190,0,0,0},full,1);
    World a(wet,full,1),b(wet,full,1),fixed(wet,noInnovation,1),intact(wet,noChange,1);
    for (int i=0;i<1200;++i) {
        for (auto* w:{&dim,&dry,&a,&b,&fixed,&intact}) w->step(i,1.);
        check(a.biomass()==b.biomass() && a.t.first==b.t.first,"horizons: replay");
        if (i>=100) check(a.lines[2].mass==0,"horizons: vanished identity");
    }
    check(!dim.biomass() && !dry.biomass() && !dry.t.births && !fixed.t.births &&
          !fixed.t.established && !intact.t.vacated,"horizons: control");
}
} // namespace horizons::web

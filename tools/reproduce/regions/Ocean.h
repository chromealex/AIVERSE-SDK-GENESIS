// GPU-TWIN: exempt — optional offline reference calculation.
#pragma once
#include "Geology.h"
#include "../feedback/Climate.h"
#include <vector>

namespace regions {
namespace n = persistence::nutrients;
namespace a = persistence::animals;
namespace p = production::plants;
namespace f = feedback;
using f::check;
constexpr int width=16, size=width*width;
constexpr std::array<std::string_view,9> cases{
    "background","full","no_temperature","no_light","no_oxygen","no_migration","no_scaling",
    "background_no_migration","background_no_scaling"};
constexpr double pi=3.14159265358979323846;

struct Patch : f::Column {
    double temp=0, saturation=0, light=0;
};
using Ocean=std::vector<Patch>;
template<class Visit>
inline void neighbors(int i,Visit visit) {
    visit(i%width==0?i+width-1:i-1);
    visit(i%width==width-1?i-width+1:i+1);
    if(i>=width) visit(i-width);
    if(i<size-width) visit(i+width);
}

struct Movement {
    double total=0;
    int returns=0;
};
inline void disperse(Ocean& cells,Movement& ledger) {
    // All edges use the old stocks. Admit a colony only if its combined
    // arrivals reach the original S8 threshold. Rejections stay home.
    constexpr double share=.00125;
    for (int k=0;k<2;++k) {
        const double minimum=a::wetG[k]*a::carbonFraction/a::habitatM2;
        std::array<double,size> offer{}, incoming{}, damage{}, outgoing{};
        for(int i=0;i<size;++i) {
            double c=cells[i].animals.carbon[k];
            if (c*(1-4*share)>=minimum) offer[i]=share*c;
        }
        for(int i=0;i<size;++i) {
            neighbors(i,[&](int j){ incoming[i]+=offer[j]; });
            if (cells[i].animals.carbon[k]==0 && incoming[i]<minimum) {
                incoming[i]=0;
                continue;
            }
            neighbors(i,[&](int j){
                outgoing[j]+=offer[j];
                damage[i]+=offer[j]*cells[j].animals.damage[k];
            });
        }
        double massError=0,damageError=0;
        for(int i=0;i<size;++i) {
            auto& h=cells[i].animals;
            const double retained=h.carbon[k]-outgoing[i];
            const double next=retained+incoming[i];
            ledger.total+=outgoing[i];
            ledger.returns+=h.carbon[k]==0 && next>0;
            massError+=next-h.carbon[k];
            damageError+=damage[i]-outgoing[i]*h.damage[k];
            if (next>0) h.damage[k]=(retained*h.damage[k]+damage[i])/next;
            h.carbon[k]=next;
        }
        check(std::abs(massError)<1e-10 && std::abs(damageError)<1e-10,"dispersal budget");
    }
}

struct Weather {
    double dt,scale,carbonExchange,oxygenExchange,ratioC,ratioO;
    Weather(double h,double capacity,const geology::Environment& e):
        dt(h),scale(capacity),carbonExchange(-std::expm1(-h/30)),oxygenExchange(-std::expm1(-h/2)),
        ratioC(e.co2Ppm/f::ppm0),ratioO(e.o2Pct/20.95) {}
};

inline f::Gas advance(Patch& c,const Weather& w,const f::Air& air,bool day) {
    // Preserve S9's allocation order. Here both gas targets vary by event,
    // dissolved O2 additionally by region, Pmax by the training-only scale.
    const double dt=w.dt;
    auto& s=c.nutrients;
    auto& h=c.animals;
    const double targetC=24*(1+(w.ratioC*air.ratioC()-1)/10);
    const double targetO=c.saturation*air.ratioO()*std::exp(-.02*air.temperature);
    const double inC=(targetC-s.dissolvedC)*w.carbonExchange;
    const double inO=(targetO-c.oxygen)*w.oxygenExchange;
    s.dissolvedC+=inC;
    c.oxygen+=inO;
    const double temp=std::clamp(c.temp+air.temperature,-10.,15.);
    const double light=day?2*c.light:0;
    const double retained=a::stress(h,dt,c.uva*light,c.uvb*light);
    const double stock=c.algae;
    double potential=0;
    if (light && stock>0) {
        const double intercepted=-std::expm1(std::log1p(-p::interception)*stock);
        const double par=c.par*light*(intercepted/(stock*p::interception));
        potential=p::evaluate(par,w.scale).grossGCm2Day*stock*retained*dt;
    }
    const double gross=n::fix(s,potential);
    const double algaeAsk=stock*24*p::respirationPerHour*dt;
    const double animals=f::web::oxygenRequest(h,dt,c.phenotype,temp);
    const double demand=algaeAsk+animals+n::demand(s,dt);
    const double fraction=demand>0?std::min(1.,(c.oxygen/f::oxygenPerC+gross)/demand):1.;
    const double algaeResp=algaeAsk*fraction;
    const double previous=s.detritusC;
    const auto recycled=n::recycle(s,dt,fraction);
    const double dead=stock*dt/p::replacementDays;
    c.algae+=gross-algaeResp-dead;
    const auto flux=f::web::advance(h,dt,c.algae,previous-recycled.processedC,s.reducersC,
                    animals*fraction*std::min(1.,c.oxygen/4.),c.phenotype,temp,true,true);
    c.algae-=flux.algaeC;
    s.detritusC-=flux.detritusC;
    s.reducersC+=flux.rewardC-flux.enzymeC;
    n::deposit(s,dead+flux.wasteC);
    n::respire(s,algaeResp+flux.respiredC);
    const double respired=algaeResp+flux.respiredC+recycled.respiredC;
    c.fixed+=gross;
    c.respired+=respired;
    c.oxygen+=f::oxygenPerC*(gross-respired);
    check(c.oxygen>=-1e-12 && c.algae>=0 && s.dissolvedC>=0 && s.dissolvedN>=0 &&
          s.dissolvedP>=0 && s.reducersC>=0 && s.detritusC>=0 &&
          h.carbon[0]>=0 && h.carbon[1]>=0,"negative reservoir");
    c.oxygen=std::max(0.,c.oxygen);
    c.minimum=std::min(c.minimum,c.oxygen);
    return {-inC,-inO};
}

inline void run(std::ostream& out,const f::Column& source,const geology::Event& e,
                std::string_view name,double capacity,int steps) {
    const auto env=geology::evaluate(e.ageMa);
    const bool bg=name.find("background")==0;
    const bool migrate=name.find("no_migration")==name.npos;
    Weather w(1./steps,name.find("no_scaling")==name.npos?capacity:1.,env);
    f::Air air;
    Ocean cells(size);
    for (int i=0;i<size;++i) {
        auto& c=cells[i];
        static_cast<f::Column&>(c)=source;
        for (int k=0;k<2;++k) c.genes[k]=f::traits::founder(k);
        c.refresh();
        const double latitude=std::abs(2*(i/width+.5)/width-1);
        const double longitude=2*pi*(i%width+.5)/width;
        const double ambient=env.tempC+2-4*latitude;
        c.temp=ambient-15+(bg || name=="no_temperature"?0:e.deltaK);
        const double water=ambient+(bg || name=="no_oxygen"?0:e.deltaK);
        c.saturation=geology::atTemperature(env,water).oxygenMgL*(.75+.25*std::sin(longitude));
        c.light=(1-.65*latitude)*(.65+.35*std::cos(longitude))*
                (bg || name=="no_light"?1:e.lightFraction);
    }
    Movement ledger;
    std::array<bool,size> clipped{};
    for(int day=1;day<=365;++day) {
        for(int step=0;step<steps;++step) {
            double carbon=0, oxygen=0;
            for(int i=0;i<size;++i) {
                const double t=cells[i].temp+air.temperature;
                if(t< -10 || t>15) clipped[i]=true;
                const auto gas=advance(cells[i],w,air,step<steps/2);
                carbon+=gas.carbon;
                oxygen+=gas.oxygen;
            }
            // Atmospheric anomalies relative to each epoch's background.
            air.advance(w.dt,false,carbon/(size*w.ratioC),oxygen/(size*w.ratioO));
        }
        if (migrate && day%30==0) disperse(cells,ledger);
    }
    const auto before=source.totals();
    double dc=air.carbon.value*w.ratioC, dn=0, dp=0, ox=air.oxygen.value*w.ratioO;
    for(const auto& c:cells) {
        const auto after=c.totals();
        dc+=(after.carbon-before.carbon)/size;
        dn+=(after.nitrogen-before.nitrogen)/size;
        dp+=(after.phosphorus-before.phosphorus)/size;
        ox+=(c.oxygen-source.oxygen-f::oxygenPerC*(c.fixed.value-c.respired.value))/size;
    }
    for(double d:{dc,dn,dp,ox}) check(std::abs(d)<1e-6,"regional budget drift");
    for(int i=0;i<size;++i) {
        const auto& c=cells[i];
        out<<e.id<<','<<name<<','<<steps<<','<<i;
        for(double v:{c.temp,c.saturation,c.light,c.algae,c.nutrients.detritusC,c.nutrients.reducersC,
                      c.animals.carbon[0],c.animals.carbon[1],c.minimum,c.oxygen,c.fixed.value,
                      c.respired.value,air.temperature,ledger.total}) out<<','<<v;
        out<<','<<ledger.returns<<','<<clipped[i]<<','<<dc<<','<<dn<<','<<dp<<','<<ox<<'\n';
    }
}

inline void scan(std::istream& in,std::ostream& out,bool refine) {
    auto source=f::read(in,"solar");
    double capacity;
    check((in>>capacity) && capacity>0 && capacity<=1 && (in>>std::ws).eof(),"invalid Pmax scale");
    out<<"event,case,steps,cell,temp_delta_k,oxygen_target,light,algae,detritus,reducers,"
         "small,large,min_o2,oxygen,gross,respired,feedback_k,moved,returns,clipped,"
         "error_c,error_n,error_p,error_o\n";
    for(const auto& event:geology::events)
        for(auto name:cases)
            for(int steps:{4,8,16,32}) if(refine==(steps>8))
                run(out,source,event,name,capacity,steps);
}

inline void history(std::ostream& out) {
    out<<"case,model,age_ma,co2_ppm,o2_pct,temp_c,oxygen_mg_l,ph\n";
    auto write=[&](std::string_view id,double age){
        for(bool alt:{false,true}) {
            const auto v=geology::evaluate(age,alt);
            out<<id<<','<<(alt?"copse":"geocarb")<<','<<age<<','<<v.co2Ppm<<','<<v.o2Pct
               <<','<<v.tempC<<','<<v.oxygenMgL<<','<<v.pH<<'\n';
        }
    };
    for(int age=0;age<=500;age+=5) write("history",age);
    for(const auto& e:geology::events) write(e.id,e.ageMa);
}

inline void verify() {
    geology::verify();
    Ocean cells(size);
    int edges=0;
    for(auto& c:cells) c.animals.carbon={0,0};
    for(int i=0;i<size;++i) neighbors(i,[&](int j){
        bool reverse=false;
        neighbors(j,[&](int k){ reverse|=k==i; });
        check(reverse && j>=0 && j<size && j!=i,"asymmetric edge");
        ++edges;
    });
    check(edges==992,"regional topology");
    cells[0].animals.carbon[0]=1;
    cells[0].animals.damage[0]=.8;
    Movement m;
    disperse(cells,m);
    check(m.returns==3 && cells[15].animals.carbon[0]==.00125 &&
          cells[255].animals.carbon[0]==0 && cells[2].animals.carbon[0]==0 &&
          std::abs(cells[16].animals.damage[0]-.8)<1e-12,"wrap or synchronous update");
}
} // namespace regions

#pragma once
// GPU-TWIN: exempt — optional offline ecological reference.
// S11 open resource competition experiment. See docs/diversity.md.
#include "../regions/Geology.h"
#include "../feedback/Traits.h"
#include "../production/Plants.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <ostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace diversity::biosphere {
namespace detail {
namespace traits=feedback::traits;
namespace geo=regions::geology;
using Map=std::array<double,256>;
constexpr int count=256;
constexpr double seedC=.05,days=365./12;
inline void check(bool valid,const char* why) {
    if (!valid) throw std::runtime_error(why);
}
struct Variant {
    std::string_view name;
    double floor=.001;
    bool evolution=true,diverse=true,thermal=true,oxygen=true,light=true;
};
inline constexpr std::array<Variant,8> variants{{
    {"full"},{"fixed",.001,false},{"common",.001,true,false},
    {"no_thermal",.001,true,true,false},{"no_oxygen",.001,true,true,true,false},
    {"no_darkness",.001,true,true,true,true,false},{"low_floor",.0001},{"high_floor",.01}
}};

struct Species {
    traits::State genes;
    traits::Phenotype phenotype;
    double carbon=seedC,width=0,requirement=0;
    std::array<int,4> range{};
};
struct Field {
    Map fresh{},oxygen{};
    double anomaly=0,metabolism=1;
};
struct Network {
    std::vector<Species> species;
    Map detritus{};
    explicit Network(bool diverse=true):species(count) {
        for (int i=0;i<count;++i) {
            Species& s=species[i];
            // Two permutations spanning the same physiological quantiles
            // in every world. An ID is one species even on four patches.
            auto q=[&](int factor) { return diverse ? ((i*factor)%count+.5)/count : .5; };
            s.width=2+8*q(37);
            s.requirement=1+4*q(101);
            s.genes=diverse ? traits::founder((i/2)%2) : traits::State{};
            s.genes.id=i;
            s.phenotype=traits::mean(s.genes);
            const int east=i%16==15 ? i-15 : i+1;
            const int shift=i<240 ? 16 : -16;
            s.range={i,east,i+shift,east+shift};
        }
    }
};

inline Field forcing(const geo::Event& e,Variant v,bool event,double capacity,
                     const Map& par,double slope) {
    namespace plants=production::plants;
    const auto env=geo::evaluate(e.ageMa);
    const double change=event ? e.deltaK : 0.;
    const double light=event && v.light ? e.lightFraction : 1.;
    Field f;
    f.anomaly=v.thermal ? change : 0.;
    f.metabolism=v.oxygen ? std::exp2(change/10) : 1.;
    for (int i=0;i<count;++i) {
        const double latitude=std::abs(2*(i/16+.5)/16-1);
        const double longitude=2*3.14159265358979323846*(i%16+.5)/16;
        const double temp=env.tempC+2-4*latitude+(v.oxygen ? change : 0.);
        f.oxygen[i]=geo::atTemperature(env,temp).oxygenMgL*(.75+.25*std::sin(longitude));
        // S11 already provides the local mean incident flux. Half reaches
        // the algal layer; the fitted slope scales the low-light efficiency.
        f.fresh[i]=days*plants::evaluate(par[i]*.5*light*slope,capacity,.5).availableGCm2Day;
    }
    return f;
}

struct Totals {
    int alive=0;
    double biomass=0,fresh=0,release=0,assimilated=0,requested=0;
    double heat=0,hypoxia=0,diet=0,selection=0;
};
inline double diet(const Species& s) { return .1+.8*s.phenotype.diet; }

inline Totals advance(Network& world,const Field& f,Variant v) {
    Map algae{},debris{};
    Totals out;
    // Simultaneous requests. At most two grams of new consumer carbon
    // per gram of old stock, irrespective of how many cells are occupied.
    for (const auto& s:world.species) if (s.carbon>0) {
        const double share=2*s.carbon/s.range.size(),det=diet(s);
        for (int i:s.range) {
            algae[i]+=share*(1-det);
            debris[i]+=share*det;
        }
    }
    for (int i=0;i<count;++i) {
        const double release=world.detritus[i]*(-std::expm1(-1./12));
        const double old=world.detritus[i];
        world.detritus[i]+=.3*f.fresh[i]-release;
        check(world.detritus[i]>=0 &&
              std::abs(old+f.fresh[i]-world.detritus[i]-release-.7*f.fresh[i])<1e-10,
              "biosphere: detrital transfer");
        out.fresh+=f.fresh[i];
        out.release+=release;
        out.requested+=algae[i]+debris[i];
        const auto grant=[](double request,double supply) {
            return request>0 ? std::min(1.,.1*supply/request) : 0.;
        };
        algae[i]=grant(algae[i],.7*f.fresh[i]);
        debris[i]=grant(debris[i],release);
    }
    for (auto& s:world.species) if (s.carbon>0) {
        const auto p=s.phenotype;
        const double det=diet(s),width=.8+.4*p.heat,z=f.anomaly/(s.width*width);
        const double thermal=std::exp(-.5*z*z);
        const double cost=std::exp(-.04*(p.heat+p.hypoxia+p.diet));
        double retained=0,oxygenGain=0,dietGain=0;
        for (int i:s.range) {
            const double ratio=f.metabolism*s.requirement/f.oxygen[i];
            const double shortfall=ratio*(1-.4*p.hypoxia)-1;
            const double aerobic=std::exp(-std::max(0.,shortfall));
            const double food=(1-det)*algae[i]+det*debris[i];
            out.assimilated+=food*2*s.carbon/s.range.size();
            retained+=aerobic*food;
            if (shortfall>0) oxygenGain+=.4*ratio*aerobic*food;
            dietGain+=.8*aerobic*(debris[i]-algae[i]);
        }
        s.carbon*=2*cost*thermal*retained/s.range.size();
        if (s.carbon<v.floor*seedC) { s.carbon=0; continue; }
        if (v.evolution) {
            // Derivatives of log recruitment at the resident phenotype,
            // holding shared resource grants fixed for a rare variant.
            traits::Selection gain;
            gain.heat=.4*z*z/width-.04;
            gain.hypoxia=oxygenGain/retained-.04;
            gain.diet=dietGain/retained-.04;
            traits::evolve(s.genes,gain);
            s.phenotype=traits::mean(s.genes);
            out.selection+=std::abs(s.phenotype.heat-p.heat)+std::abs(s.phenotype.hypoxia-p.hypoxia)
                           +std::abs(s.phenotype.diet-p.diet);
        }
        ++out.alive;
        out.biomass+=s.carbon;
        out.heat+=s.phenotype.heat;
        out.hypoxia+=s.phenotype.hypoxia;
        out.diet+=s.phenotype.diet;
    }
    check(out.biomass>=0 && out.biomass<=out.assimilated+1e-9 &&
          out.assimilated<=out.requested+1e-9 &&
          out.assimilated<=.1*(.7*out.fresh+out.release)+1e-9,"biosphere: resource overdraw");
    return out;
}
} // namespace detail

inline void run(std::ostream& out,double capacity,const std::array<double,256>& par,double slope) {
    using namespace detail;
    check(capacity>0 && capacity<=1 && slope>0 && slope<=1,"biosphere: scales");
    out<<"event,variant,forced,generation,alive,biomass_c,fresh_c,release_c,requested_c,"
          "assimilated_c,heat_sum,hypoxia_sum,diet_sum,selection_change\n";
    for (const auto& e:geo::events) for (const auto& v:variants) {
        const auto base=forcing(e,v,false,capacity,par,slope);
        const auto shock=forcing(e,v,true,capacity,par,slope);
        Network initial(v.diverse);
        for (int i=0;i<count;++i)
            initial.detritus[i]=.3*base.fresh[i]/(-std::expm1(-1./12));
        for (int g=0;g<12;++g) advance(initial,base,v);
        for (int event:{0,1}) {
            Network world=initial;
            for (int g=1;g<=12;++g) {
                const auto t=advance(world,event ? shock : base,v);
                out<<e.id<<','<<v.name<<','<<event<<','<<g<<','<<t.alive<<','<<t.biomass<<','
                   <<t.fresh<<','<<t.release<<','<<t.requested<<','<<t.assimilated<<','
                   <<t.heat<<','<<t.hypoxia<<','<<t.diet<<','<<t.selection<<'\n';
            }
        }
    }
}

inline void verify() {
    using namespace detail;
    Field plentiful;
    plentiful.oxygen.fill(8);
    plentiful.fresh.fill(2);
    Network evolving;
    Network fixed=evolving;
    const auto a=advance(evolving,plentiful,variants[0]);
    const auto b=advance(fixed,plentiful,variants[1]);
    check(a.alive==count && a.selection>0 && b.selection==0 && a.biomass==b.biomass,
          "biosphere: selection timing");
    const auto changed=advance(evolving,plentiful,variants[0]);
    const auto unchanged=advance(fixed,plentiful,variants[1]);
    check(changed.biomass!=unchanged.biomass,"biosphere: missing inheritance effect");
    auto scarce=plentiful;
    scarce.fresh.fill(.05);
    Network solo;
    for (int i=1;i<count;++i) solo.species[i].carbon=0;
    Network competitors;
    advance(solo,scarce,variants[0]);
    advance(competitors,scarce,variants[0]);
    check(solo.species[0].carbon>competitors.species[0].carbon,"biosphere: no resource competition");
    plentiful.fresh.fill(0);
    Network dark;
    check(advance(dark,plentiful,variants[0]).alive==0 &&
          advance(dark,scarce,variants[0]).alive==0,"biosphere: extinction reversal");
}
} // namespace diversity::biosphere

// GPU-TWIN: exempt — optional offline reference for deep water columns.
#pragma once
#include "../coupled/Interior.h"
#include <limits>

namespace abyss::ocean {
namespace ice=history::ice;
namespace rock=coupled::interior;
using rock::check;

struct State {
    double joules{},lossW{},iceM{},liquidM{},deepIceM{},waterK{};
    double salinity{},trappedKg{},liquidKg{},thermalError{},saltError{};
};

// One stock of water equivalent, constant density. Uniform salt depression
// shifts both intersections of the ocean adiabat and the liquidus together.
struct Table {
    rock::Column geometry;
    double radius,depth,cap,surface,saltKg,floorMPa;
    bool usePressure;
    // Optional S20 measured brine section. Default is the original S19 law.
    using Offset=double(*)(double,int);
    Offset offset;
    int section;
    double limit() const { return offset ? 180./.82 : 35.; }
    std::vector<State> samples;

    double pressure(double z) const {
        return usePressure ? std::max(0.,geometry.pressure(radius-z)) : 0.;
    }
    void salt(State& s) const {
        s.liquidKg=ice::shellMass(radius-s.iceM,radius-s.iceM-s.liquidM);
        s.salinity=s.liquidKg ? std::min(limit(),1000*saltKg/s.liquidKg) : 0.;
        const double dissolved=s.liquidKg*(s.salinity/1000.);
        s.trappedKg=std::max(0.,saltKg-dissolved);
        s.saltError=std::abs(s.trappedKg+dissolved-saltKg)/std::max(1.,saltKg);
    }

    State sample(double lid,double cold) const {
        const double top=pressure(lid),t0=rock::liquidus(top);
        // Follow a 10 K/GPa adiabat to the first high-pressure freezing
        // intersection. The liquid cannot pass through a basal solid.
        const auto excess=[&](double z) {
            const double p=pressure(z);
            return rock::liquidus(p)-t0-(p-top)*1e-8;
        };
        double bottom=depth;
        if (lid>=cap) bottom=lid;
        else if (excess(depth)>0) {
            double lo=cap,hi=depth;
            for (int j=0;j<46;++j) {
                const double z=.5*(lo+hi);
                if (excess(z)>0) hi=z;
                else lo=z;
            }
            bottom=.5*(lo+hi);
        }
        State s{};
        s.iceM=lid;
        s.liquidM=bottom-lid;
        s.deepIceM=depth-bottom;
        salt(s);
        const double grams=s.liquidM ? s.salinity : (saltKg ? limit() : 0.);
        const double tm=t0-(offset ? offset(grams,section) : 2*1.86*grams/58.44);
        const double warm=tm-cold*(tm-surface);
        s.waterK=warm;
        const double logT=std::log(warm/surface);
        const double nu=rock::iceFlow(lid,surface,warm,geometry.b.gravity,{}).nu;
        s.lossW=nu*4*ice::pi*ice::conductivity*radius*(radius-lid)*logT/lid;
        constexpr double nodes[]={.069431844202974,.330009478207572,.669990521792428,.930568155797026};
        constexpr double weights[]={.173927422568727,.326072577431273,.326072577431273,.173927422568727};
        // Integrate sensible energy over the cold lid, liquid and deep ice
        // separately so that the quadrature never crosses a moving boundary.
        for (auto range:{std::array<double,2>{0.,lid},{lid,bottom},{bottom,depth}}) {
            const double dz=range[1]-range[0];
            if (dz<=0) continue;
            for (int j=0;j<4;++j) {
                const double z=range[0]+nodes[j]*dz,r=radius-z;
                const double k=z<lid ? surface*std::exp(logT*z*(radius-lid)/(r*lid))
                                     : warm+(1-cold)*(pressure(z)-top)*1e-8;
                s.joules+=weights[j]*4*ice::pi*ice::water*r*r*dz*ice::sensible(surface,k);
            }
        }
        s.joules+=ice::latent*s.liquidKg;
        return s;
    }

    Table(double r,double kg,double temp,double saltG,bool pressureOn,int bins,
          Offset law=nullptr,int mixture=0) :
        geometry({"aqueous",r,kg*ice::G,ice::jupiter,1e9,.01,temp},{},8),
        radius(r),depth(geometry.b.waterDepth),
        cap(pressureOn ? r-geometry.capRadius : depth),surface(temp),
        saltKg(ice::shellMass(r,r-depth)*saltG/1000.),floorMPa(geometry.basalPa/1e6),
        usePressure(pressureOn),offset(law),section(mixture) {
        check(saltG>=0 && saltG<=35 && bins>=64,"ocean: invalid inventory");
        samples.reserve(bins+65);
        for (int j=64;j>0;--j) samples.push_back(sample(cap,j/64.));
        for (int j=bins;j>=0;--j)
            samples.push_back(sample(cap*std::max(1e-8,std::pow(double(j)/bins,2)),0));
        // Loss can decrease locally as ice convection switches off. Check
        // that E + dt*loss is increasing at both ends of dt in [0,50 kyr].
        for (std::size_t j=1;j<samples.size();++j)
            check(samples[j].joules>samples[j-1].joules && samples[j].joules-samples[j-1].joules>
                  .05*ice::secondsPerMyr*(samples[j-1].lossW-samples[j].lossW),
                  "ocean: non-monotone energy curve");
    }

    State start() const { return sample(cap*.5,0); }
    State advance(const State& old,double inputW,double years) const {
        check(years>=0 && years<=50000 && inputW>=0,"ocean: invalid step");
        const double seconds=years*(ice::secondsPerMyr/1e6);
        const double target=old.joules+seconds*inputW;
        const auto energy=[&](const State& s){return s.joules+seconds*s.lossW;};
        auto it=std::lower_bound(samples.begin(),samples.end(),target,
            [&](const State& s,double x){return energy(s)<x;});
        check(it!=samples.begin() && it!=samples.end(),"ocean: outside energy table");
        const auto& a=*(it-1);
        const auto& b=*it;
        const double f=(target-energy(a))/(energy(b)-energy(a));
        const auto lerp=[&](double x,double y){return x+(y-x)*f;};
        State s{lerp(a.joules,b.joules),lerp(a.lossW,b.lossW),lerp(a.iceM,b.iceM),
                lerp(a.liquidM,b.liquidM),lerp(a.deepIceM,b.deepIceM),lerp(a.waterK,b.waterK)};
        salt(s);
        s.thermalError=std::abs(target-energy(s))/target;
        check(s.thermalError<1e-8 && s.saltError<1e-8 && s.liquidM>=0 &&
              std::abs(s.iceM+s.liquidM+s.deepIceM-depth)<1e-7,"ocean: inventory");
        return s;
    }
};

inline void verify() {
    const auto& m=ice::moons[0];
    const Table fresh(m.radius,m.gm/ice::G,100,0,true,1024);
    const Table salt(m.radius,m.gm/ice::G,100,3.5,true,1024);
    check(salt.start().waterK<fresh.start().waterK && salt.start().deepIceM==0 &&
          salt.start().salinity>3.5,"ocean: salinity");
    const Table deep(2634100,1.482e23,110,3.5,true,1024);
    const Table flat(2634100,1.482e23,110,3.5,false,1024);
    check(deep.start().deepIceM>0 && deep.start().liquidM>0 && flat.start().deepIceM==0,
          "ocean: basal barrier");
    const auto cold=deep.samples[32];
    check(cold.liquidM==0 && cold.trappedKg==deep.saltKg,"ocean: frozen inventory");
    auto s=deep.start();
    for (int j=0;j<100;++j) s=deep.advance(s,1e12,50000);
}
} // namespace abyss::ocean

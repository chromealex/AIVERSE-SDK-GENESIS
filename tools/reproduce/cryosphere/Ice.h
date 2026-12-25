// GPU-TWIN: exempt — optional offline ecological ice reference.
// Science S15. See docs/cryosphere-ice.md and protocol-ice.json.
#pragma once
#include "../geologic/Climate.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace cryosphere::ice {
using Grid=geologic::climate::Grid;
using Climate=geologic::climate::State;
struct State {
    // Ice volume per unit cell area, area fraction, and mean skin temperature.
    Grid waterC{},iceM{},concentration{},tempC{},salinity{};
    double heatError{},saltError{},volumeMoved{};
    double frozenM{},meltedM{},externalJm2{},latentJm2{},massError{};
};

namespace detail {
namespace source=geologic::climate::detail;
constexpr int n=geologic::climate::side, count=n*n;
constexpr double column=1025.*500, density=917, latent=334000*density, conductivity=2.03;
constexpr double capacity=source::capacity, B=source::B, cover=.5, basal=2, velocity=.02;
constexpr double area=source::radius*source::radius*source::dmu*source::dlon;
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S15: invalid forcing or outside freezing curve");
}
inline double freezing(double s) {
    // UNESCO 1983, surface pressure, plus the freshwater limit.
    return s*(-.0575+.001710523*std::sqrt(s)-.0002154996*s);
}
inline double liquid(double h) { return column-density*h; }
inline double energy(double water,double h) { return capacity*water-latent*h; }
struct Totals {
    double energy{},salt{},ice{},scale{};
};
inline Totals totals(const State& s) {
    Totals t;
    for (int i=0;i<count;++i) {
        const double e=energy(s.waterC[i],s.iceM[i]);
        t.energy+=e/count;
        t.scale+=std::abs(e)/count;
        t.salt+=s.salinity[i]*liquid(s.iceM[i])/(1000*count);
        t.ice+=s.iceM[i]/count;
    }
    return t;
}

struct Phase {
    double salt,driver;
    struct Surface { double salinity,water,skin,fraction,flux; };
    Surface at(double h) const {
        const double sal=salt/liquid(h), tf=freezing(sal);
        const double f=std::min(1.,h/cover);
        // Parallel open-water and ice pathways. The cold ice skin is set
        // by series resistance, while melting uses an isothermal slab.
        const double resistance=B*std::max(h,cover)/conductivity;
        const double skin=tf+f*std::min(0.,driver-tf)*resistance/(1+resistance);
        return {sal,tf,skin,f,B*(driver-skin)+f*basal};
    }
};

inline void thermal(State& s,const Climate& c,double seconds) {
    for (int i=0;i<count;++i) {
        const double prev=s.iceM[i], old=energy(s.waterC[i],prev);
        const Phase p{s.salinity[i]*liquid(prev),c.tempC[i]};
        const double trial=(old+B*seconds*p.driver)/(capacity+B*seconds);
        check(std::isfinite(trial));
        double h=0, flux;
        if (trial>=freezing(p.salt/column)) {
            s.waterC[i]=s.tempC[i]=trial;
            s.salinity[i]=p.salt/column;
            s.concentration[i]=0;
            flux=B*(p.driver-trial);
        } else {
            // Increasing thickness decreases stored enthalpy and never
            // decreases net heat input. The root is unique.
            const auto balance=[&](double z) {
                const auto x=p.at(z);
                return energy(x.water,z)-old-seconds*x.flux;
            };
            double lo=0, hi=std::min(.99*column,column-p.salt/40)/density;
            check(hi>0 && balance(hi)<=0);
            for (int k=0;k<60;++k) {
                const double mid=.5*(lo+hi);
                if (mid==lo || mid==hi) break;
                if (balance(mid)>0) lo=mid;
                else hi=mid;
            }
            h=.5*(lo+hi);
            const auto x=p.at(h);
            s.waterC[i]=x.water;
            s.tempC[i]=x.skin;
            s.salinity[i]=x.salinity;
            s.concentration[i]=x.fraction;
            flux=x.flux;
        }
        check(s.salinity[i]==0 || (s.salinity[i]>=4 && s.salinity[i]<=40));
        s.iceM[i]=h;
        s.frozenM+=std::max(0.,h-prev)/count;
        s.meltedM+=std::max(0.,prev-h)/count;
        s.externalJm2+=flux*seconds/count;
    }
}

// Solve x_i = a_i + b_i x_previous around a periodic ring. Substitute one
// full circuit, close the seam algebraically, then reconstruct each cell.
using Ring=std::array<double,n>;
inline Ring cycle(const Ring& a,const Ring& b) {
    double offset=0,product=1;
    for (int i=0;i<n;++i) {
        offset=a[i]+b[i]*offset;
        product*=b[i];
    }
    check(product<1);
    double x=offset/(1-product);
    Ring out;
    for (int i=0;i<n;++i) out[i]=x=a[i]+b[i]*x;
    return out;
}

inline void drift(State& s,double seconds) {
    for (int row=0;row<n;++row) {
        const double mu=(row+.5)*source::dmu-1;
        const double length=source::radius*source::dlon*std::sqrt(1-mu*mu);
        const double q=velocity*seconds/length;
        Ring a,b;
        const int base=n*row;
        bool active=false;
        for (int j=0;j<n;++j) {
            a[j]=s.iceM[base+j]/(1+q);
            b[j]=q/(1+q);
            active|=a[j]>0;
        }
        if (!active) continue;
        const auto h=cycle(a,b);
        // A compensating westward liquid flow keeps column mass fixed.
        // Its upstream concentration is the east neighbour's new salinity.
        for (int j=0;j<n;++j) {
            const double flow=density*q*h[j], water=liquid(s.iceM[base+j]);
            a[n-1-j]=s.salinity[base+j]*water/(water+flow);
            b[n-1-j]=flow/(water+flow);
            s.volumeMoved+=area*q*h[j];
        }
        const auto sal=cycle(a,b);
        for (int j=0;j<n;++j) {
            s.iceM[base+j]=h[j];
            s.salinity[base+j]=sal[n-1-j];
        }
    }
}
} // namespace detail

inline State setup(const Climate& climate,double salinity=35) {
    detail::check(salinity==0 || (salinity>=4 && salinity<=40));
    State s;
    s.salinity.fill(salinity);
    s.waterC=climate.tempC;
    // Partition initial energy into sensible and latent stores, without
    // extracting initialization heat from the external reservoir.
    detail::thermal(s,climate,0);
    s.frozenM=s.meltedM=0;
    return s;
}

inline void step(State& s,const Climate& climate,double dtYears,bool drift=true) {
    using namespace detail;
    const double seconds=source::year*dtYears;
    check(seconds>0 && std::isfinite(seconds));
    const auto before=totals(s);
    s.volumeMoved=s.frozenM=s.meltedM=s.externalJm2=0;
    thermal(s,climate,.5*seconds);
    if (drift) detail::drift(s,seconds);
    thermal(s,climate,.5*seconds);
    const auto after=totals(s);
    s.latentJm2=latent*(s.frozenM-s.meltedM);
    s.heatError=std::abs(after.energy-before.energy-s.externalJm2)
                /std::max(1.,before.scale+after.scale+std::abs(s.externalJm2));
    s.saltError=std::abs(after.salt-before.salt)/std::max(1.,before.salt);
    s.massError=std::abs(after.ice-before.ice-s.frozenM+s.meltedM)
                /std::max(1.,before.ice+after.ice+s.frozenM+s.meltedM);
}

inline void verify() {
    using namespace detail;
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S15 ice budget, phase or transport invariant");
    };
    const auto budget=[&](const State& s) {
        require(s.heatError<1e-8 && s.saltError<1e-8 && s.massError<1e-8);
        for (int i=0;i<count;++i) {
            require(s.iceM[i]>=0 && s.concentration[i]>=0 && s.concentration[i]<=1);
            require(s.waterC[i]>=freezing(s.salinity[i])-1e-10);
            if (s.iceM[i]>0) require(std::abs(s.waterC[i]-freezing(s.salinity[i]))<1e-10);
        }
    };
    require(std::abs(freezing(35)+1.922)<.002 && freezing(0)==0);
    Climate mild;
    mild.tempC.fill(-1);
    auto saline=setup(mild);
    auto fresh=setup(mild,0);
    require(saline.iceM[0]==0 && saline.waterC[0]==-1 && fresh.iceM[0]>0);
    require(std::abs(totals(fresh).energy+capacity)<1e-5);
    Climate cold=mild, warm=mild;
    cold.tempC.fill(-10);
    warm.tempC.fill(10);
    step(saline,cold,1,false);
    budget(saline);
    require(saline.frozenM>0 && saline.externalJm2<0 && saline.salinity[0]>35);
    require(saline.volumeMoved==0 && saline.latentJm2>0 && saline.tempC[0]<saline.waterC[0]);
    step(saline,warm,100,false);
    budget(saline);
    require(saline.meltedM>0 && saline.iceM[0]==0 && std::abs(saline.salinity[0]-35)<1e-10);
    require(saline.latentJm2<0 && saline.externalJm2>0);
    step(saline,cold,10000);
    const double equilibrium=saline.iceM[0];
    budget(saline);
    step(saline,cold,10000);
    budget(saline);
    require(equilibrium>0 && std::abs(saline.iceM[0]-equilibrium)<.01);

    // Check an eastward pulse before re-equilibration across the cyclic seam.
    auto edge=mild;
    edge.tempC[n-1]=-8;
    auto pulse=setup(edge), stationary=pulse;
    const auto first=totals(pulse);
    detail::drift(pulse,.25*source::year);
    const auto last=totals(pulse);
    require(pulse.iceM[0]>0 && pulse.iceM[0]>pulse.iceM[1] && pulse.iceM[n]==0);
    require(std::abs(last.salt-first.salt)<1e-10 && std::abs(last.ice-first.ice)<1e-12);
    require(std::abs(last.energy-first.energy)<1e-5);
    pulse=stationary;
    step(stationary,edge,.25,false);
    step(pulse,edge,.25);
    budget(pulse);
    require(stationary.iceM[0]==0 && pulse.volumeMoved>0 && pulse.waterC[0]<stationary.waterC[0]);

    const auto run=[&](int intervals) {
        auto z=setup(mild);
        for (int i=0;i<intervals;++i) {
            step(z,cold,1./intervals);
            budget(z);
        }
        return z.iceM[0];
    };
    const double a=run(24), b=run(48), c=run(96), ref=run(192);
    require(a==run(24) && std::abs(a-ref)>std::abs(b-ref) && std::abs(b-ref)>std::abs(c-ref));
}
} // namespace cryosphere::ice

// GPU-TWIN: exempt — optional offline reference calculation.
// S18 global column. Assumptions and limitations in docs/horizons-climate.md.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace horizons::climate {

struct State {
    double surfaceK{}, waterK{}, open{}, liquid{}, iceM{}, leads{}, salinity{};
    double ashKgM2{}, depositedKgM2{}, lostKgM2{};
    double olrWm2{}, albedo{}, error{}, heatError{}, massError{}, saltError{}, ashError{};
    double solarWm2{};
    bool mars{};
};

namespace detail {
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S18 column: invalid input or outside registered domain");
}

constexpr double sigma=5.670374419e-8, year=31557600, mass=4100000, salt=.035*mass;
constexpr double rho=917, latent=334000, capacity=mass*4000, groundCapacity=2e6;
constexpr double waterAlbedo=.30, groundAlbedo=.25, basal=.09, sheet=.5;
constexpr double Tmin=140, Tmax=360, maxIce=3000;
inline double thermal(double t) { return sigma*t*t*t*t; }
inline double sat(double t) { return 611*std::exp(5420*(1/273.15-1/t)); }

// Planck hemispheric exitance per cm^-1, with exact SI h, c, kB.
inline double planck(double nu,double temperature) {
    constexpr double h=6.62607015e-34, c=299792458, k=1.380649e-23;
    const double m=100*nu;
    return (200*3.141592653589793*h*c*c)*m*m*m/std::expm1((h*c/k)*m/temperature);
}

struct Layer {
    double t,co2,water,continuum;
};

// Williams (2026) Table 1, plus the imposed pressure-temperature profile.
// Integrate the difference from a transparent surface to retain both Planck tails.
inline double direct(bool mars,double pa,double t,int width=10,int layers=24,bool transparent=false) {
    check(pa>=1 && pa<=100000 && t>=Tmin && t<=Tmax &&
          (width==10 || width==5 || width==2) && layers>=1 && layers<=96);
    std::array<Layer,96> column;
    const double bg=mars ? 30. : 100000., ps=bg+pa, beta=mars ? .23 : .19;
    const double path=1.5*ps/(layers*(mars ? 3.71 : 9.81));
    const double xTrap=std::pow(.7,1/beta), mol=(29*bg+44*pa)/ps;
    for (int j=0;j<layers;++j) {
        const double x=1-(j+.5)/layers, p=x*ps;
        const double temp=t*std::max(.7,std::pow(x,beta));
        const double vap=mars ? 0. : .7*sat(temp)*std::min(1.,x/xTrap);
        check(vap<p);
        const double q=18*vap/(18*vap+mol*(p-vap));
        const double carbon=(1-q)*44*pa/(29*bg+44*pa);
        column[j]={temp,path*carbon*p/50000,path*q*p/50000,
                   path*q*vap/sat(260)*std::exp(.02*(260-temp))};
    }
    double out=thermal(t);
    for (double v=10+.5*width;v<2500;v+=width) {
        const double k=v>=500 && v<850 ? 110*std::exp(-std::abs(v-667)/12) : 0.;
        if (mars && k==0) continue;
        const double w=v<1000 ? 37*std::exp(-std::max(0.,v-200)/56) :
                     5*std::exp(-std::max({0.,(1450-v)/37,(v-1700)/52}));
        const double cont=v<1700 ? .004 : .0002;
        const double surface=planck(v,t);
        double flux=surface;
        for (int j=0;j<layers;++j) {
            const auto& a=column[j];
            const double tau=transparent ? 0. : k*a.co2+w*a.water+cont*a.continuum;
            flux+=-std::expm1(-tau)*(planck(v,a.t)-flux);
        }
        out+=width*(flux-surface);
    }
    return out;
}

// Bounded, per-thread memoization. No cross-thread initialization dependency.
struct Spectrum {
    using Row=std::array<double,111>;
    bool mars;
    int lower;
    double fraction;
    explicit Spectrum(bool dry,double pa):mars(dry) {
        check(pa>=1 && pa<=1e5);
        const double x=10*std::log10(pa);
        lower=std::min(49,int(x));
        fraction=x-lower;
    }
    double node(int p,int t) const {
        static thread_local std::array<Row,102> cache{};
        double& value=cache[p+(mars ? 51 : 0)][t];
        if (value==0) value=direct(mars,std::pow(10.,p/10.),Tmin+2*t);
        return value;
    }
    double grid(int t) const {
        return std::lerp(node(lower,t),node(lower+1,t),fraction);
    }
    double operator()(double t) const {
        check(t>=Tmin && t<=Tmax);
        const double x=(t-Tmin)*.5;
        const int i=std::min(109,int(x));
        // Linear interpolation of a convex blackbody can exceed the
        // transparent limit for a nearly vacuum column. Bound the
        // interpolant only, never the direct radiative solution.
        return std::min(thermal(t),std::lerp(grid(i),grid(i+1),x-i));
    }

    // On each linear spectral segment OLR(T)+K*(T-Tf) is linear as well.
    double skin(double incoming,double tf,double conductance) const {
        if (incoming>=(*this)(tf)) return tf;
        auto balance=[&](int i) { return grid(i)+conductance*(Tmin+2*i-tf)-incoming; };
        int a=0,b=int(std::ceil((tf-Tmin)/2));
        while (a+1<b) {
            const int m=(a+b)/2;
            if (balance(m)>0) b=m; else a=m;
        }
        const double left=balance(a),right=balance(b);
        check(left<=0 && right>=0);
        return Tmin+2*(a-left/(right-left));
    }
};

inline double remaining(double h) { return mass-rho*h; }
inline double freezing(double h) {
    // Ideal NaCl equivalent, molality per kg solvent. Pressure in decibars.
    const double molality=salt/.05844/(remaining(h)-salt);
    return 273.15-2*1.86*molality-.000753*rho*9.81*h/1e4;
}
inline double strain(double h,double e) { return e/(1+.01*h*h); }
} // namespace detail

// Kinematic proxy per deformation interval. No subsurface connectivity test.
inline double openFraction(double shellM,double tidalStrain) {
    detail::check(std::isfinite(shellM) && shellM>=0 && tidalStrain>=0 && tidalStrain<=1);
    const double r=detail::strain(shellM,tidalStrain);
    return r/(1+r);
}

inline State setup(double solarWm2=1361,bool mars=false,double iceM=0) {
    using namespace detail;
    check(solarWm2>=500 && solarWm2<=1500 && iceM>=0 && iceM<=maxIce && (!mars || iceM==0));
    State s;
    s.solarWm2=solarWm2;
    s.mars=mars;
    if (mars) {
        s.albedo=groundAlbedo;
        s.surfaceK=std::pow(.25*solarWm2*(1-s.albedo)/sigma,.25);
    } else {
        s.iceM=iceM;
        s.open=std::max(0.,1-iceM/sheet);
        s.albedo=std::lerp(.60,waterAlbedo,s.open);
        s.liquid=remaining(iceM)/mass;
        s.salinity=1000*salt/remaining(iceM);
        s.surfaceK=s.waterK=freezing(iceM);
    }
    return s;
}

namespace detail {
struct Budget {
    const State& old;
    double years,deposition,rate,survived,newAsh;
    Spectrum spectrum;

    double energyChange(const State& s) const {
        return s.mars ? groundCapacity*(s.surfaceK-old.surfaceK) :
               capacity*(s.waterK-old.waterK)-rho*latent*(s.iceM-old.iceM);
    }
    double absorbed(const State& s) const { return (1-s.albedo)*s.solarWm2*.25; }
    double residual(const State& s) const {
        return energyChange(s)/(years*year)+s.olrWm2-absorbed(s)-(s.mars ? 0. : basal);
    }

    // The evolving coordinate is either ice thickness or a temperature above
    // the liquidus, never both. Ridge thickness follows volume conservation.
    State at(double h,double t) const {
        State s=old;
        s.iceM=h;
        s.ashKgM2=s.leads=0;
        if (s.mars || h==0) {
            if (!s.mars) {
                s.waterK=t;
                s.open=s.liquid=1;
                s.salinity=35;
                s.albedo=waterAlbedo;
            }
            s.surfaceK=t;
            s.olrWm2=spectrum(t);
            return s;
        }

        const double cover=std::min(1.,h/sheet);
        const double r=strain(h,rate);
        const double target=r/(1+r);
        const double prev=old.iceM>0 ? old.leads/std::min(1.,old.iceM/sheet) : 0.;
        const double lead=rate>0 ? std::lerp(prev,target,-std::expm1(-years*(1+r))) : 0.;
        s.leads=cover*lead;
        const double ice=cover-s.leads;
        s.open=1-ice;
        s.liquid=remaining(h)/mass;
        s.salinity=1000*salt/remaining(h);
        s.waterK=freezing(h);
        s.ashKgM2=survived*std::min(1.,ice/std::max(ice,1-old.open))+ice*newAsh;
        const double alpha=.15+.45*std::exp(-30*s.ashKgM2/ice);
        s.albedo=std::lerp(alpha,waterAlbedo,s.open);
        const double skin=spectrum.skin((1-alpha)*s.solarWm2*.25,s.waterK,2.03*ice/h);
        s.surfaceK=std::lerp(skin,s.waterK,s.open);
        s.olrWm2=std::lerp(spectrum(skin),spectrum(s.waterK),s.open);
        return s;
    }
};
} // namespace detail

inline void step(State& s,double dtYears,double co2Pa,double ashKgM2Year=0,
                 double strainRateYear=0,bool spectral=true,bool ash=true,bool leads=true) {
    using namespace detail;
    check(dtYears>0 && dtYears<=50000 && co2Pa>=1 && co2Pa<=1e5 &&
          ashKgM2Year>=0 && ashKgM2Year<=1 && strainRateYear>=0 && strainRateYear<=1 &&
          s.solarWm2>=500 && s.solarWm2<=1500 && s.iceM>=0 && s.iceM<=maxIce);
    const double source=ash ? ashKgM2Year : 0.;
    const Budget b{s,dtYears,source*dtYears,leads ? strainRateYear : 0.,
                   ash ? s.ashKgM2*std::exp(-dtYears/10) : 0.,
                   -10*source*std::expm1(-dtYears/10),
                   Spectrum(s.mars,spectral ? co2Pa : s.mars ? 570 : 28)};
    // Follow the initial sign of net power, so an existing cold ice skin
    // cannot jump to the warm open-water solution just because dt is large.
    const double tf=freezing(0);
    const auto at=[&](double x) {
        return s.mars ? b.at(0,x) : x<0 ? b.at(-x,0) : b.at(0,tf+x);
    };
    double lo=s.mars ? Tmin : 0.;
    double hi=s.mars ? Tmax : Tmax-tf;
    if (!s.mars) {
        // A slightly negative residual at a stable ice equilibrium must not
        // select a remote ice-free equilibrium. Bracket from the old state
        // towards the first sign change, sampling the cover kink explicitly.
        const double start=-s.iceM;
        const double power=b.residual(at(start));
        if (power==0) {
            lo=hi=start;
        } else if (power>0) {
            hi=start;
            do {
                lo=std::max(-maxIce,hi>-sheet ? -sheet : 1.25*hi);
                if (b.residual(at(lo))<=0 || lo==-maxIce) break;
                hi=lo;
            } while (true);
        } else if (s.iceM>0) {
            lo=start;
            while (lo<0) {
                hi=lo<-sheet ? std::min(-sheet,.8*lo) : 0.;
                if (b.residual(at(hi))>=0) break;
                lo=hi;
            }
            if (lo==0) hi=Tmax-tf;
        }
    }
    if (lo!=hi && (b.residual(at(lo))>0 || b.residual(at(hi))<0))
        throw std::out_of_range("S18 column: thermal bracket exhausted");
    for (int i=0;i<60;++i) {
        const double mid=.5*(lo+hi);
        if (mid==lo || mid==hi) break;
        if (b.residual(at(mid))>0) hi=mid; else lo=mid;
    }
    State out=at(.5*(lo+hi));
    out.heatError=std::abs(b.residual(out))/std::max(1.,b.absorbed(out));
    out.depositedKgM2+=b.deposition;
    out.lostKgM2+=std::max(0.,s.ashKgM2+b.deposition-out.ashKgM2);
    out.ashError=std::abs(out.depositedKgM2-out.lostKgM2-out.ashKgM2)/
                 std::max(1.,out.depositedKgM2);
    if (!out.mars) {
        out.massError=std::abs(out.liquid*mass+rho*out.iceM-mass)/mass;
        out.saltError=std::abs(out.liquid*mass*out.salinity/1000-salt)/salt;
    }
    out.error=std::max({out.saltError,out.massError,out.heatError,out.ashError});
    check(out.error<1e-8);
    s=out;
}

inline void verify() {
    using namespace detail;
    check(openFraction(0,0)==0 && openFraction(1,.01)>openFraction(100,.01));
    check(direct(false,28,270,10,24,true)==thermal(270));
    check(direct(false,28,270)>direct(false,1e5,270));
    // Keep interpolation, combined spectral and vertical refinements separate.
    for (bool mars:{false,true})
        for (double t:{181.1,215.3,247.2,276.8,305.6,340.7})
            for (double p:{1.,39.,570.,1e4,38712.,1e5}) {
                const double a=Spectrum(mars,p)(t), b=direct(mars,p,t);
                const double c=direct(mars,p,t,5,48), d=direct(mars,p,t,2,96);
                check(a>0 && a<=thermal(t) && std::abs(a-b)<.1 &&
                      std::abs(a-c)<.5 && std::abs(c-d)<.15);
            }

    const auto cold=[] { return setup(.94*1361,false,25); };
    auto dry=setup(586,true),fixed=cold(),ref=fixed,clean=fixed,still=fixed;
    step(dry,100,570,.01,1);
    check(dry.iceM==0 && dry.liquid==0 && dry.open==0 && dry.lostKgM2==1);
    step(fixed,100,1e5,.001,.1,false);
    step(ref,100,28,.001,.1);
    step(clean,100,28,.001,.1,true,false);
    step(still,100,28,.001,.1,true,true,false);
    check(fixed.surfaceK==ref.surfaceK && fixed.iceM==ref.iceM &&
          clean.depositedKgM2==0 && clean.ashKgM2==0 && clean.albedo>ref.albedo &&
          still.leads==0 && ref.leads>0 && ref.iceM>25);
    for (double p:{.99,100001.}) {
        bool rejected=false;
        try { step(fixed,100,p); } catch (const std::invalid_argument&) { rejected=true; }
        check(rejected && fixed.surfaceK==ref.surfaceK);
    }

    auto run=[&](double p,double ash,int n) {
        auto s=cold();
        const double yrs=50000./n;
        for (int i=0;i<100*n;++i) {
            const auto prior=s;
            step(s,yrs,p,ash,.1);
            const double watts=(1-s.albedo)*s.solarWm2/4+basal-s.olrWm2;
            const double delta=capacity*(s.waterK-prior.waterK)-rho*latent*(s.iceM-prior.iceM);
            check(std::abs(watts-delta/(yrs*year))<1e-8 && s.error<1e-8 &&
                  s.leads<=s.open+1e-15 && s.open<=1 && s.iceM>=0);
        }
        check(std::abs(s.ashKgM2+s.lostKgM2-ash*5e6)<1e-7);
        return s;
    };
    for (double p:{570.,1e5}) for (double ash:{0.,.001,.01}) {
        const auto a=run(p,ash,1),b=run(p,ash,2);
        check(std::abs(a.iceM-b.iceM)<.001 && std::abs(a.surfaceK-b.surfaceK)<.001);
        if (ash==0) check(a.iceM>25 && a.salinity>35);
        if (ash==.01) check(a.iceM==0 && a.open==1 && a.ashKgM2==0);
    }
    const auto a=run(570,.001,1),b=run(570,.001,1);
    check(a.iceM>25 && a.iceM==b.iceM && a.surfaceK==b.surfaceK);
}

} // namespace horizons::climate

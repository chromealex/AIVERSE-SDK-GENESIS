// GPU-TWIN: exempt — optional offline climate reference.
// Science S17. See docs/thaw-climate.md and protocol-climate.json.
#pragma once
#include "../winter/Physics.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace thaw::climate {
namespace base=winter::physics;
using Grid=base::Grid;
struct State : base::State {
    Grid cloud{},vapourWm2{},sunlightWm2{};
    double greenhouseWm2{},co2Wm2{},ch4Wm2{},phase{},seasonalFraction{};
    double meanCloudSW{},meanCloudLW{};
};

namespace detail {
namespace r=geologic::climate::detail;
namespace ice=cryosphere::ice::detail;
constexpr double pi=r::pi, tilt=23.44, dry=3.2, reference=.65;
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S17 climate outside domain");
}

// Byrne & Goldblatt (2014) Table 2. C and M enter through ppm and
// ppb respectively. Rebase the fits at 280 ppm and 700 ppb.
inline double carbon(double ppm) {
    check(ppm>=180 && ppm<=10000);
    const auto fit=[](double c) {
        const double x=std::log(c/278);
        return (5.32+.39*x)*x;
    };
    if (ppm>=200) return fit(ppm)-fit(280);
    // Etminan et al. (2016), increment from 200 ppm at fixed N2O.
    const double d=ppm-200;
    return fit(200)-fit(280)
          +(-2.4e-7*d*d+7.2e-4*std::abs(d)-2.1e-4*270+5.36)*std::log(ppm/200);
}
inline double methane(double ppb) {
    check(ppb>=340 && ppb<=2500);
    const auto fit=[](double m) {
        const double x=std::sqrt(m*1e-9)-std::sqrt(715e-9);
        return (1173-71636*x)*x;
    };
    return fit(ppb)-fit(700);
}

struct Sun { double light{},day{}; };
// mu = sine of latitude. Phase zero is the northward equinox.
inline Sun daily(double mu,double phase,double degrees) {
    const double sd=std::sin(degrees*pi/180)*std::sin(2*pi*phase);
    const double a=mu*sd,b=std::sqrt(std::max(0.,(1-mu*mu)*(1-sd*sd)));
    if (a==0 && b==0) return {0,.5};
    if (a>=b) return {a,1};
    if (a<=-b) return {};
    const double h=std::acos(-a/b);
    return {(a*h+b*std::sin(h))/pi,h/pi};
}
using Bands=std::array<Sun,16>;
inline Bands average(double start,double years,double degrees,int samples) {
    Bands out{};
    for (int i=0;i<16;++i) {
        const double mu=(i+.5)/8-1;
        for (int j=0;j<samples;++j) {
            const auto v=daily(mu,start+years*(j+.5)/samples,degrees);
            out[i].day+=v.day/samples;
            out[i].light+=v.light/samples;
        }
    }
    return out;
}
inline const Bands& standard(int n) {
    static thread_local int cached=0;
    static thread_local Bands bands;
    if (cached!=n) {
        bands=average(0,1,tilt,n);
        cached=n;
    }
    return bands;
}

struct Moisture { double fraction,forcing; };
inline Moisture moisture(double t,double t0,double day) {
    const double T=273.15+t,T0=273.15+t0;
    check(T>0 && T0>0);
    const double ratio=std::exp(5420*(1/T0-1/T));
    return {reference+.12*(ratio-1)/(ratio+1)+.12*(day-.5),
            2*(dry-r::B)*T0*T0/5420*std::log(.5*(1+ratio))};
}
} // namespace detail

inline State setup(const geologic::climate::Forcing& forcing,double ageMa=0,
                   double transport=.75,double albedo=.30) {
    State s;
    static_cast<base::State&>(s)=base::setup(forcing,ageMa,transport,albedo);
    s.cloud.fill(detail::reference);
    s.sunlightWm2=forcing.fluxWm2;
    return s;
}

inline void snowball(State& s,double metres=25.) {
    namespace h=detail::ice;
    detail::check(metres>0 && h::liquid(metres)>0);
    const double salt=35*h::column/h::liquid(metres);
    detail::check(salt<=40);
    s.ice={};
    s.ice.salinity.fill(salt);
    s.ice.iceM.fill(metres);
    s.ice.concentration.fill(std::min(1.,metres/h::cover));
    s.ice.waterC.fill(h::freezing(salt));
    base::detail::update(s);
    s.airC=s.ice.tempC;
    s.energyJm2=h::totals(s.ice).energy+base::detail::air*base::detail::mean(s.airC);
}

inline void step(State& s,const Grid& attenuation,double years,double deltaK=0,
                 double co2Ppm=280,double ch4Ppb=700,double solarFraction=1,
                 double obliquityDeg=23.44,bool seasons=true,bool clouds=true,
                 bool gases=true,bool vapour=true,int stepsPerYear=12,bool erosion=true,
                 bool feedback=true) {
    using namespace detail;
    check(years>0 && std::isfinite(years) && std::isfinite(deltaK)
          && obliquityDeg>=0 && obliquityDeg<=90 && solarFraction>=0 && std::isfinite(solarFraction)
          && stepsPerYear>=0 && stepsPerYear<=4096);
    const int n=stepsPerYear ? stepsPerYear : 12;
    const auto& ref=standard(n);
    const bool resolve=seasons && years<1 && stepsPerYear>0;
    const auto sun=resolve ? average(s.phase,years,obliquityDeg,std::max(1,int(std::ceil(years*n-1e-10))))
                   : (obliquityDeg==tilt ? ref : average(0,1,obliquityDeg,n));
    const auto original=s.forcing;
    double initial=0,weighted=0;
    for (int i=0;i<256;++i) {
        initial+=original.fluxWm2[i];
        weighted+=original.fluxWm2[i]*sun[i/16].light/ref[i/16].light;
    }
    // Preserve total incident power on the coarse, equal-area grid.
    check(weighted>0 || initial==0);
    const double norm=weighted>0 ? solarFraction*initial/weighted : solarFraction;
    s.co2Wm2=carbon(co2Ppm)*(gases ? 1 : 0);
    s.ch4Wm2=methane(ch4Ppb)*(gases ? 1 : 0);
    s.greenhouseWm2=s.co2Wm2+s.ch4Wm2;
    const double t0=regions::geology::evaluate(s.ageMa).tempC+deltaK;
    base::RadiativeBoundary boundary;
    boundary.slope=dry;
    s.meanCloudSW=s.meanCloudLW=0;
    for (int i=0;i<256;++i) {
        const auto band=sun[i/16];
        const double mult=norm*band.light/ref[i/16].light;
        s.forcing.fluxWm2[i]*=mult;
        s.forcing.par[i]*=mult;
        s.sunlightWm2[i]=s.forcing.fluxWm2[i]*attenuation[i];
        const auto water=moisture(s.airC[i],t0,band.day);
        s.cloud[i]=clouds ? water.fraction : reference;
        s.vapourWm2[i]=vapour ? water.forcing : 0;
        const double f=feedback ? s.ice.concentration[i] : 0;
        const double sw=.20*(s.cloud[i]-reference)*(1-.8*f);
        const double lw=40*(s.cloud[i]-reference);
        boundary.albedo[i]=s.baseAlbedo+f*(base::detail::iceAlbedo-s.baseAlbedo)+sw;
        boundary.longwaveWm2[i]=s.greenhouseWm2+s.vapourWm2[i]+lw;
        s.meanCloudSW-=sw*s.sunlightWm2[i]/256;
        s.meanCloudLW+=lw/256;
    }
    base::step(s,attenuation,years,deltaK,feedback,true,true,true,erosion,&boundary);
    s.forcing=original;
    s.phase=std::fmod(s.phase+years,1.);
    s.seasonalFraction=resolve ? 1 : 0;
}

inline void verify() {
    using namespace detail;
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S17 seasonal climate invariant");
    };
    require(carbon(280)==0 && methane(700)==0 && carbon(180)<carbon(200));
    require(carbon(560)>3.8 && carbon(560)<4.0 && carbon(10000)>23);
    require(methane(340)<0 && methane(2500)>methane(900) && methane(900)>0);
    require(std::abs(carbon(200-1e-8)-carbon(200))<1e-8);
    bool invalid=false;
    try { (void)carbon(10001); } catch (const std::invalid_argument&) { invalid=true; }
    require(invalid);
    invalid=false;
    try { (void)methane(339); } catch (const std::invalid_argument&) { invalid=true; }
    require(invalid);

    const double derivative=(moisture(15.001,15,.5).forcing-moisture(14.999,15,.5).forcing)/.002;
    require(std::abs(dry-derivative-r::B)<1e-7 && moisture(15,15,.5).forcing==0);
    require(moisture(-40,15,.5).forcing<0);
    require(daily(.9375,.25,tilt).day==1 && daily(.9375,.75,tilt).day==0);
    require(daily(-.9375,.75,tilt).day==1 && daily(-.9375,.25,tilt).light==0);
    require(std::abs(daily(0,0,tilt).light-1/pi)<1e-15);
    require(daily(.9375,.25,0).light==daily(.9375,.75,0).light);

    geologic::climate::Forcing f;
    f.fluxWm2.fill(340);
    f.par.fill(4e20);
    const auto start=thaw::climate::setup(f,0);
    Grid clear;
    clear.fill(1);
    auto summer=start;
    summer.phase=.25;
    step(summer,clear,1./48);
    require(summer.sunlightWm2[0]==0 && summer.sunlightWm2[240]>340);
    require(summer.cloud[240]>summer.cloud[0] && summer.meanCloudSW<0);
    require(std::abs(base::detail::mean(summer.sunlightWm2)-340)<1e-9);
    auto annual=start;
    step(annual,clear,100,0,560,900,.94,tilt,false,false,false,false);
    require(annual.greenhouseWm2==0 && annual.meanCloudSW==0 && annual.meanCloudLW==0);
    require(annual.vapourWm2==Grid{} && annual.seasonalFraction==0);
    require(std::abs(base::detail::mean(annual.sunlightWm2)-.94*340)<1e-9);

    auto frozen=start;
    snowball(frozen);
    auto masked=frozen,exposed=frozen;
    step(masked,clear,1,0,560,900);
    step(exposed,clear,1,0,560,900,1,tilt,true,true,true,true,12,true,false);
    require(masked.meanCloudLW<0 && masked.meanCloudSW>0 && masked.greenhouseWm2>0);
    require(std::abs(masked.meanCloudSW-.2*exposed.meanCloudSW)<1e-9);
    require(masked.externalJm2<exposed.externalJm2);
    require(masked.heatError<1e-8 && masked.saltError<1e-8 && masked.massError<1e-8);

    // Check annual hemispheric light symmetry and convergence of one
    // summer water temperature. Avoid a change of phase in this smooth test.
    const auto season=[&](int n) {
        auto z=start;
        double north=0,south=0,net=0,peak=-100;
        for (int j=0;j<n;++j) {
            step(z,clear,1./n,0,280,700,1,tilt,true,true,true,true,n);
            require(z.heatError<1e-8 && z.airError<1e-8 && z.oceanError<1e-8);
            north+=z.sunlightWm2[240]/n;
            south+=z.sunlightWm2[0]/n;
            peak=std::max(peak,z.ice.waterC[240]);
            net+=z.externalJm2;
        }
        require(std::abs(north-south)<1e-8);
        require(std::abs(z.energyJm2-start.energyJm2-net)<1e-8*start.energyJm2);
        return peak;
    };
    const double a=season(12),b=season(24),c=season(48),ref=season(96);
    require(a==season(12) && std::abs(a-ref)>std::abs(b-ref) && std::abs(b-ref)>std::abs(c-ref));
}
} // namespace thaw::climate

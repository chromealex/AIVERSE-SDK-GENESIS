// Independent checks for the atmospheric column. No parameter fitting or Earth data.
#include "atmospheric/Column.h"
#include <iostream>
#include <limits>

namespace {
using namespace aiverse::genesis::atm;
constexpr double R=8314.462618, Mw=18.0153, Lv=2500000, Lf=334000;
constexpr double nanValue=std::numeric_limits<double>::quiet_NaN();

void check(bool valid,const char* message) {
    if (!valid) throw std::runtime_error(message);
}
void near(double actual,double expected,double tolerance,const char* message) {
    if (!(std::abs(actual-expected)<=tolerance)) {
        std::cerr<<message<<" expected "<<expected<<" got "<<actual<<" tolerance "<<tolerance<<'\n';
        throw std::runtime_error(message);
    }
}
template<class F> void reject(F action) {
    try { action(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Invalid input accepted");
}

// Difference of individual stores avoids subtracting two large deep inventories.
double stored(const Column& a,const Column& b) {
    double j=a.cs*(b.ts-a.ts)+a.cd*(b.deep-a.deep)-a.iceMass*Lf*(b.ice-a.ice);
    for (int k=0;k<a.s.count;++k) {
        const auto& x=a.air[k];
        const auto& y=b.air[k];
        j+=a.cp*x.massKgM2*(y.temperatureK-x.temperatureK)+Lv*(y.vaporKgM2-x.vaporKgM2);
    }
    return j;
}

void hydrostatic() {
    Settings s;
    s.gas={100000,0,0,0,100000};
    s.backgroundM=30;
    constexpr double md=.8*30+.1*44.0095+.1*2.016;
    for (double g:{4.,9.80665,20.}) {
        s.gravity=g;
        Column c(s);
        near(c.md,md,1e-12,"Mole weighted dry mass");
        near(c.cp,1000*(.8*29.1+.1*37.1+.1*28.8)/md,1e-10,"Mass specific heat");
        // Isothermal mixture with 0.1% water by dry mass.
        for (double r:{0.,.001}) {
            for (auto& a:c.air) {
                a.temperatureK=290;
                a.vaporKgM2=a.massKgM2*r;
            }
            c.pressure();
            const double dp=(s.dryPa-100)*(1+r), ps=100+dp;
            const double moleWater=(r/Mw)/(1/md+r/Mw);
            const double molar=md*(1-moleWater)+Mw*moleWater;
            const double h=R*290/(g*molar);
            near(c.surfacePa(),ps,1e-8,"Surface pressure");
            double bottom=ps,z=0;
            for (int i=0;i<s.count;++i) {
                const auto p=ps-(i+.5)*dp/s.count;
                const auto a=c.geometry(i,bottom,z);
                near(c.air[i].pPa,p,1e-8,"Hydrostatic centre");
                near(a.height,h*std::log(ps/p),1e-6,"Isothermal altitude");
                near(a.molar,molar,1e-11,"Moist mole mass");
                near(a.rho,p*molar/(R*290),1e-11,"Ideal gas density");
                near(a.absolute,p*moleWater*Mw/(R*290),1e-12,"Water partial density");
                near(a.rh,p*moleWater/1920.08949,1e-7,"Relative humidity");
            }
            near(bottom,100,1e-7,"Pressure lid");
            near(z,h*std::log(ps/100),1e-4,"Isothermal thickness");
        }
    }
    s.gas={1000000,0,0,0,0};
    near(Column(s).md,44.0095,1e-11,"Pure carbon dioxide");
}

void convection() {
    Settings s;
    s.count=4;
    s.initialK=300;
    Column c(s);
    for (auto& a:c.air) a.temperatureK=295;
    c.air.front().temperatureK=260;
    const auto initial=c;
    const auto& layer=initial.air.front();
    const double g=s.gravity, capacity=layer.massKgM2*c.cp;
    const double drop=R*layer.temperatureK/(c.md*c.cp)*std::log(s.dryPa/layer.pPa);
    const double target=(c.cs*c.ts+capacity*(layer.temperatureK+drop))/(c.cs+capacity);
    check(target<300 && target>layer.temperatureK+drop,"Unstable pair");
    c.adjust();
    near(c.ts,target,1e-10,"Weighted surface adjustment");
    near(c.air[0].temperatureK,target-drop,1e-10,"Dry neutral pair at opening height");
    near(c.air[1].temperatureK,295,1e-10,"Stable layer untouched");
    near(stored(initial,c),0,1e-4,"Convective energy");
    near(lapse(g,c.cp,R/c.md,290,0),g/c.cp,1e-14,"Dry adiabatic limit");
    const double wet=lapse(g,c.cp,R/c.md,290,.01);
    check(wet>0 && wet<g/c.cp,"Moist lapse range");
    c.s.convection=false;
    c.air[0].temperatureK=220;
    c.adjust();
    near(c.air[0].temperatureK,220,0,"Convection switch");
}

// Exact saturation in the bottom layer includes the added vapour load:
// A r² + (p_dry - e_sat) r = epsilon e_sat.
void moistGradient() {
    Column c({});
    auto& a=c.air.front();
    a.temperatureK=290;
    const double es=1920.08948837398, g=c.s.gravity, rd=R/c.md, rv=R/Mw;
    const double A=.5*g*a.massKgM2, B=a.pPa-es, C=es*rd/rv;
    const double rs=2*C/(B+std::sqrt(B*B+4*A*C));
    for (double fraction:{0.,1e-10,.5,1.,1.5}) {
        const double r=fraction*rs;
        a.vaporKgM2=r*a.massKgM2;
        c.pressure();
        const double rSat=C/(a.pPa-es);
        near(c.ratio(a),rSat,1e-13,"Saturation mixing ratio");
        double bottom=c.surfacePa(),z=0;
        const auto geo=c.geometry(0,bottom,z);
        const double q=std::min(r,rSat);
        const double gamma=g*(1+Lv*q/(rd*290))/(c.cp+Lv*Lv*q/(rv*290*290));
        near(geo.gamma,gamma,1e-13,"Moist gradient with finite water");
        if (fraction==1) {
            near(geo.rh,1,1e-11,"Saturated parcel");
            near(r,rSat,1e-13,"Saturated limit");
        }
        if (fraction<=1e-10) near(geo.gamma,g/c.cp,1e-11,"Continuous dry limit");
    }
    c.s.moist=false;
    double bottom=c.surfacePa(),z=0;
    near(c.geometry(0,bottom,z).gamma,g/c.cp,1e-14,"Dry switch with vapour");
}

void water() {
    near(saturation(250),76.024,.001,"Ice saturation Pa");
    near(saturation(273.16),611.657,.001,"Triple point Pa");
    near(saturation(300),3536.764,.002,"Liquid saturation Pa");
    Settings s;
    s.cloud=0;
    s.water=.001;
    Column c(s);
    const auto initial=c;
    c.waterStep(3600);
    near(c.vapor(),s.water,1e-14,"Finite evaporation");
    near(c.reserve,0,1e-14,"Exhausted reservoir");
    near(stored(initial,c),0,1e-5,"Evaporative cooling");
    near(c.surfacePa(),s.dryPa+s.gravity*s.water,1e-8,"Vapour load");
    c.s.humidity=0;
    const auto before=c;
    c.waterStep(86400);
    near(c.vapor(),s.water*std::exp(-.2),1e-14,"Five day relaxation");
    near(c.reserve,c.audit.rain,1e-14,"Condensate return");
    near(stored(before,c),0,1e-5,"Condensation heating");
}

void supersaturation() {
    Column c({});
    auto& a=c.air.front();
    a.temperatureK=260;
    a.vaporKgM2=1.5;
    c.reserve-=1.5;
    c.pressure();
    const auto old=c;
    c.rainout();
    double p=c.surfacePa(),z=0;
    const auto geo=c.geometry(0,p,z);
    check(geo.rh<=1+1e-10 && geo.rh>.99 && c.audit.rain>0 && a.temperatureK>260,"Fast rainout");
    near(stored(old,c),0,1e-5,"Rain enthalpy");
    near(c.reserve+c.vapor()+c.s.cloud*c.s.path,c.s.water,1e-10,"Rain mass");
}

void freezing() {
    Settings s;
    s.feedback=true;
    s.land=0;
    Column c(s);
    near(c.freeze,271.22817923,1e-7,"Surface salinity 35 freezing K");
    near(c.iceMass,917,1e-12,"Ice reservoir kg per m2");
    const double scale=c.iceMass*Lf/c.cs;
    for (double f:{-.25,.25,.75,1.25}) {
        c.ice=f>.5 ? 1 : 0;
        c.ts=c.freeze+(c.ice-f)*scale;
        const auto before=c;
        c.phase();
        const double expected=std::clamp(f,0.,1.);
        near(c.ice,expected,1e-12,"Bounded ice fraction");
        near(c.ts,c.freeze+(expected-f)*scale,1e-10,"Latent plateau or sensible residual");
        near(stored(before,c),0,1e-5,"Phase enthalpy");
    }
    s.land=1;
    s.initialK=268;
    Column land(s);
    land.phase();
    near(land.ts,268,0,"No marine phase over land");
}

void budget() {
    double maxFluxError=0;
    for (bool midpoint:{false,true}) {
        Settings s;
        s.exchange=2;
        s.feedback=true;
        s.midpoint=midpoint;
        Column c(s);
        c.deep=274;
        constexpr double dt=1800;
        for (int n=0;n<96;++n) {
            const double incoming=n%2 ? 680 : 0;
            const double horizontal=n<48 ? 12 : -12;
            const auto before=c;
            const auto f=c.step(dt,incoming,2./3,horizontal);
            const double net=incoming-f.sw.up.back()-f.lw.up.back()+horizontal;
            const double residual=stored(before,c)/dt-net;
            near(residual,0,1e-6,"TOA plus horizontal heat closure");
            maxFluxError=std::max(maxFluxError,std::abs(residual));
            near(c.reserve+c.vapor()+s.cloud*s.path,s.water,1e-9,"Water closure kg per m2");
            near(c.audit.evap-c.audit.rain,c.vapor(),1e-9,"Cumulative water flux");
            check(c.audit.pressure<1e-6,"Hydrostatic pressure residual");
        }
        check(c.deep>274,"Positive net deep exchange");
    }
    std::cout<<"Maximum independent enthalpy residual W/m2 "<<maxFluxError<<'\n';
}

void badInputs() {
    auto bad=[](auto modify) {
        Settings s;
        modify(s);
        reject([&]{(void)Column(s);});
    };
    bad([](auto& s){s.count=1;});
    bad([](auto& s){s.gravity=0;});
    bad([](auto& s){s.gravity=.01;});
    bad([](auto& s){s.dryPa=0;});
    bad([](auto& s){s.gas.co2ppm=-1;});
    bad([](auto& s){s.gas={900000,0,0,0,100001};});
    bad([](auto& s){s.gas.ch4ppm=nanValue;});
    bad([](auto& s){s.backgroundM=nanValue;});
    bad([](auto& s){s.humidity=1.1;});
    bad([](auto& s){s.water=0;});
    bad([](auto& s){s.fixedIce=-.01;});
    bad([](auto& s){s.exchange=-1;});
    reject([]{(void)saturation(110);});
    reject([]{(void)saturation(332);});
    Column c({});
    reject([&]{c.waterStep(-1);});
    reject([&]{c.waterStep(86401);});
    reject([&]{(void)c.ratio(c.air[0],-.1);});
    reject([&]{(void)c.ratio(c.air[0],1.1);});
    reject([&]{c.step(0,340,.5);});
    reject([&]{c.step(86401,340,.5);});
    reject([&]{c.step(900,340,.5,nanValue);});
    reject([&]{c.step(900,-1,.5);});
}
}

int main() {
    hydrostatic();
    convection();
    moistGradient();
    water();
    supersaturation();
    freezing();
    budget();
    badInputs();
    std::cout<<"Thermodynamic column checks passed\n";
}

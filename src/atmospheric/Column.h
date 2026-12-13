#pragma once
#include "Longwave.h"
#include "Shortwave.h"
#include "../AtmosphericColumn.h"
#include "../Seawater.h"
#include <numeric>

// GPU-TWIN: exempt — standalone research reference outside the SDK tick.
// All extensive quantities per horizontal square metre. See the accompanying
// physics.md for the retained terms in the enthalpy and mass budgets.
namespace aiverse::genesis::atm {
constexpr double day=86400, latent=2.5e6, fusion=334000, gasR=8314.462618, mw=18.0153;
constexpr double topPa=100;
struct Settings {
    int count=24;
    double initialK=280, gravity=9.80665, dryPa=101325, backgroundM=28.96;
    Gases gas{400,1.8,.325,.38,0};
    Solar solar{};
    double cloud=.6, path=.06, radius=10, cloudSigma=.65, frozenCloud=0;
    double water=100, humidity=.77, land=.3, fixedIce=0, mixedM=20, exchange=0;
    bool waterExchange=true, convection=true, moist=true, feedback=false, lowPrecision=false, midpoint=false;
    Surface iceType=Surface::SeaIce;
};

inline double saturation(double t) {
    forcing::require(t>110 && t<332);
    if (t<=273.16) return std::exp(9.550426-5723.265/t+3.53068*std::log(t)-.00728332*t);
    return std::exp(54.842763-6763.22/t-4.210*std::log(t)+.000367*t+
        std::tanh(.0415*(t-218.8))*(53.878-1331.22/t-9.44523*std::log(t)+.014025*t));
}
inline double lapse(double g,double cp,double rd,double t,double ratio) {
    return g/cp*(1+latent*ratio/(rd*t))/(1+latent*latent*ratio*mw/(cp*gasR*t*t));
}
struct Geometry {
    double height, rho, molar, rh, absolute, gamma;
};
struct Radiation {
    Flux sw,lw;
    double clearR, clearL;
    double net(int i) const { return sw.down[i]-sw.up[i]+lw.down[i]-lw.up[i]; }
};
struct Audit {
    double heat{},mass{},pressure{},convective{},evap{},rain{},transport{};
};
struct Column {
    Settings s;
    std::vector<Layer> air;
    double ts,deep,reserve,ice,md,cp,cs,cd,freeze,iceMass;
    Audit audit{};
    explicit Column(Settings cfg):s(cfg) {
        forcing::require(s.count>=2 && s.count<=128 && s.gravity>=1 && s.gravity<=40 &&
            s.dryPa>=2e4 && s.dryPa<=3e5 && s.backgroundM>20 && s.backgroundM<=44 &&
            s.initialK>=150 && s.initialK<=330 && s.cloudSigma>0 && s.cloudSigma<=1 &&
            s.water>=s.cloud*s.path && s.water<=1000 && s.mixedM>=1 && s.mixedM<=200 &&
            (!s.feedback || (s.fixedIce==0 && s.iceType==Surface::SeaIce)) &&
            s.exchange>=0 && s.exchange<=10);
        for(double f:{s.humidity,s.cloud,s.land,s.fixedIce}) forcing::require(f>=0 && f<=1);
        cloudOptics(s.path,s.radius,s.frozenCloud);
        const auto& g=s.gas;
        longwave({},s.initialK,g); // validates mole fractions
        const double bg=1-1e-6*(g.co2ppm+g.ch4ppm+g.n2oppm+g.o3ppm+g.h2ppm);
        md=bg*s.backgroundM+1e-6*(44.0095*g.co2ppm+16.04*g.ch4ppm+44.013*g.n2oppm+
            48*g.o3ppm+2.016*g.h2ppm);
        cp=(bg*29.1+1e-6*(37.1*g.co2ppm+35.7*g.ch4ppm+38.6*g.n2oppm+
            39.2*g.o3ppm+28.8*g.h2ppm))*1000/md;
        const double dry=(s.dryPa-topPa)/s.gravity;
        const double mmol=1e6*dry/md, x=g.co2ppm*1e-6;
        const auto check=atmosphericColumn({1,s.gravity,x*mmol,(1-x)*mmol,
            x==1 ? 0 : (md-44.0095*x)/(1-x),0,0,0,false});
        forcing::require(std::abs(check.pressurePa+topPa-s.dryPa)<1e-6);
        ts=deep=s.initialK;
        freeze=planetary::ocean::freezingK(35,0);
        ice=s.feedback ? double(ts<freeze) : s.fixedIce;
        iceMass=(1-s.land)*917; // phase-active 1 m reservoir
        cs=s.land*2e6+(1-s.land)*(4.1e6*s.mixedM+iceMassPerOcean()*2100+snowCapacity());
        cd=(1-s.land)*4.1e9;
        reserve=s.water-s.cloud*s.path;
        for(int i=0;i<s.count;++i) {
            const double sigma=1-(i+.5)/s.count;
            air.push_back({0,std::max(180.,ts*std::pow(sigma,.18)),dry/s.count,0,0,0});
        }
        pressure();
    }
    double iceMassPerOcean() const { return 917*(s.feedback ? 1 : s.fixedIce); }
    double snowCapacity() const { return s.iceType==Surface::Snow ? 30*2100*s.fixedIce : 0; }
    double vapor() const {
        double v=0;
        for(const auto& a:air) v+=a.vaporKgM2;
        return v;
    }
    double surfacePa() const { return s.dryPa+s.gravity*vapor(); }
    void pressure() {
        double p=topPa;
        for(auto it=air.rbegin();it!=air.rend();++it) {
            const double dp=(it->massKgM2+it->vaporKgM2)*s.gravity;
            it->pPa=p+dp/2;
            p+=dp;
        }
        audit.pressure=std::max(audit.pressure,std::abs(p-surfacePa()));
    }
    double ratio(const Layer& a,double rh=1) const {
        forcing::require(rh>=0 && rh<=1 && a.pPa>0);
        const double e=std::min(.2*a.pPa,rh*saturation(a.temperatureK));
        return mw/md*e/(a.pPa-e);
    }
    Geometry geometry(int i,double& bottom,double& z) const {
        forcing::require(i>=0 && i<s.count && bottom>0 && z>=0);
        const auto& a=air.at(i);
        const double r=a.vaporKgM2/a.massKgM2, m=(1+r)/(1/md+r/mw);
        const double h=gasR*a.temperatureK/(m*s.gravity), rho=a.pPa/(h*s.gravity);
        const double center=z+h*std::log(bottom/a.pPa);
        const double top=2*a.pPa-bottom;
        forcing::require(top>0 && bottom>a.pPa);
        z+=h*std::log(bottom/top);
        bottom=top;
        const double e=a.pPa*r/(mw/md+r);
        const double wet=s.moist ? std::min(r,ratio(a)) : 0;
        return {center,rho,m,e/saturation(a.temperatureK),rho*r/(1+r),
                lapse(s.gravity,cp,gasR/md,a.temperatureK,wet)};
    }
    double energy() const {
        double h=cs*ts+cd*(deep-s.initialK)+latent*vapor()-fusion*iceMass*ice;
        for(const auto& a:air) h+=a.massKgM2*cp*a.temperatureK;
        return h;
    }
    Radiation radiation(double incoming,double mu) const {
        auto sun=s.solar;
        const auto land=surfaceAlbedo(Surface::Soil,mu), ocean=surfaceAlbedo(Surface::Ocean,mu),
                   frozen=surfaceAlbedo(s.iceType,mu);
        auto mix=[&](double l,double o,double f){return s.land*l+(1-s.land)*std::lerp(o,f,ice);};
        sun.visibleAlbedo=mix(land.visible,ocean.visible,frozen.visible);
        sun.nearIRAlbedo=mix(land.nearIR,ocean.nearIR,frozen.nearIR);
        auto sw=shortwave(air,incoming,mu,sun),lw=longwave(air,ts,s.gas);
        const double clearR=sw.up.back(),clearL=lw.up.back();
        if(s.cloud>0) {
            auto sky=air;
            const auto optical=cloudOptics(s.path,s.radius,s.frozenCloud);
            const double k=std::clamp((1-s.cloudSigma)*s.count-.5,0.,s.count-1.);
            for(int i=0;i<s.count;++i) {
                const double w=std::max(0.,1-std::abs(i-k));
                sky[i].cloudSW=w*optical.sw;
                sky[i].cloudLW=w*optical.lw;
            }
            auto blend=[&](Flux& a,const Flux& b) {
                for(int i=0;i<=s.count;++i) {
                    a.up[i]=std::lerp(a.up[i],b.up[i],s.cloud);
                    a.down[i]=std::lerp(a.down[i],b.down[i],s.cloud);
                }
            };
            blend(sw,shortwave(sky,incoming,mu,sun));
            blend(lw,longwave(sky,ts,s.gas));
        }
        return {std::move(sw),std::move(lw),clearR,clearL};
    }

    // Projection onto nondecreasing T + integral(Gamma dz). Pool adjacent
    // unstable blocks with their actual heat capacities as weights.
    void adjust() {
        if(!s.convection) return;
        const double before=energy(), old=ts;
        struct Block { int first; double c,y; };
        std::vector<Block> blocks{{0,cs,ts}};
        std::vector<double> offset{0};
        double bottom=surfacePa(), z=0, prev=0;
        for(int i=0;i<s.count;++i) {
            const auto a=geometry(i,bottom,z);
            offset.push_back(offset.back()+a.gamma*(a.height-prev));
            prev=a.height;
            blocks.push_back({i+1,cp*air[i].massKgM2,air[i].temperatureK+offset.back()});
            while(blocks.size()>1 && blocks.end()[-2].y>blocks.back().y) {
                const auto top=blocks.back();
                blocks.pop_back();
                auto& b=blocks.back();
                b.y+=(top.y-b.y)*top.c/(top.c+b.c);
                b.c+=top.c;
            }
        }
        int end=s.count+1;
        for(auto it=blocks.rbegin();it!=blocks.rend();++it) {
            for(int j=it->first;j<end;++j) {
                double& t=j ? air[j-1].temperatureK : ts;
                t=it->y-offset[j];
            }
            end=it->first;
        }
        audit.transport+=(old-ts)*cs;
        audit.convective=std::max(audit.convective,std::abs(energy()-before));
    }
    void waterStep(double seconds) {
        forcing::require(seconds>=0 && seconds<=day);
        const double ps=surfacePa(), fraction=-std::expm1(-seconds/(5*day));
        for(auto& a:air) {
            const double rh=s.humidity*std::max(0.,(a.pPa/ps-.02)/.98);
            double change=fraction*(a.massKgM2*ratio(a,rh)-a.vaporKgM2);
            change=std::min(change,reserve);
            reserve-=change;
            a.vaporKgM2+=change;
            a.temperatureK-=latent*change/(cp*a.massKgM2);
            audit.evap+=std::max(0.,change);
            audit.rain+=std::max(0.,-change);
        }
        pressure();
    }
    // Fast saturation adjustment at fixed layer enthalpy. Recompute the
    // overburden after rainout (the resulting pressure drop lowers RH).
    void rainout() {
        for(auto& a:air) {
            if(a.vaporKgM2<=a.massKgM2*ratio(a)) continue;
            const double initial=a.temperatureK;
            double lo=0, hi=a.vaporKgM2;
            for(int j=0;j<44;++j) {
                const double amount=(lo+hi)/2;
                a.temperatureK=initial+latent*amount/(cp*a.massKgM2);
                if(a.temperatureK>=332 || a.vaporKgM2-amount<=a.massKgM2*ratio(a)) hi=amount;
                else lo=amount;
            }
            a.temperatureK=initial+latent*hi/(cp*a.massKgM2);
            forcing::require(a.temperatureK<332);
            a.vaporKgM2-=hi;
            reserve+=hi;
            audit.rain+=hi;
        }
        pressure();
    }
    void phase() {
        if(!s.feedback || !iceMass) return;
        const double h=cs*(ts-freeze)-fusion*iceMass*ice;
        ice=std::clamp(-h/(fusion*iceMass),0.,1.);
        ts=freeze+(h+fusion*iceMass*ice)/cs;
    }
    // Midpoint applies to radiative and deep fluxes. Phase and convection
    // remain split projections, so this is not globally second order.
    Radiation step(double seconds,double incoming,double mu,double horizontal=0) {
        forcing::require(seconds>0 && seconds<=day && std::isfinite(horizontal));
        const double before=energy();
        auto f=radiation(incoming,mu);
        double transfer=(1-s.land)*s.exchange*(ts-deep);
        if(s.midpoint) {
            auto half=*this;
            half.s.midpoint=false;
            half.step(seconds/2,incoming,mu,horizontal);
            f=half.radiation(incoming,mu);
            transfer=(1-s.land)*s.exchange*(half.ts-half.deep);
        }
        if(cd>0) deep+=seconds*transfer/cd;
        ts+=seconds*(f.net(0)+horizontal-transfer)/cs;
        for(int i=0;i<s.count;++i)
            air[i].temperatureK+=seconds*(f.net(i+1)-f.net(i))/(cp*air[i].massKgM2);
        if(s.waterExchange) waterStep(seconds);
        adjust();
        phase();
        if(s.waterExchange) rainout();
        if(s.lowPrecision) {
            ts=static_cast<float>(ts);
            deep=static_cast<float>(deep);
            for(auto& a:air) a.temperatureK=static_cast<float>(a.temperatureK);
        }
        forcing::require(ts>110 && ts<332 && reserve>=0);
        for(const auto& a:air) forcing::require(a.temperatureK>110 && a.temperatureK<332 && a.vaporKgM2>=0);
        audit.heat=std::max(audit.heat,std::abs((energy()-before)/seconds-f.net(s.count)-horizontal));
        audit.mass=std::max(audit.mass,std::abs(reserve+vapor()+s.cloud*s.path-s.water));
        return f;
    }
};
}

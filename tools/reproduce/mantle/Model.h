// GPU-TWIN: exempt — optional offline satellite sensitivity experiment.
#pragma once
#include "../abyss/Ocean.h"
#include "../abyss/Orbits.h"
#include "../abyss/Vents.h"
#include <map>
#include <string_view>
#include <numbers>

namespace mantle {
using namespace abyss;
using ocean::check;
using std::string_view;
constexpr double pi=std::numbers::pi, year=31557600;
constexpr string_view names[]={"io","europa","ganymede","callisto","enceladus"};

// Oakes, Bodnar & Simonson (1990). Selected ice-liquid equilibria.
// First column is total salt wt% of SOLUTION, second is freezing depression K.
// The sodium chloride mass fraction of dry salt is fixed within a section.
struct Node { double pct,kelvin; };
constexpr Node sodium[]={{0,0},{3.13,1.70},{5.32,3.01},{8.50,5.19},{10.88,7.08},
                        {13.10,9.10},{14.96,11.02},{16,12.19},{18.36,15.14}};
constexpr Node calcium[]={{0,0},{3.18,1.55},{6.34,3.37},{8.75,5.05},{11.13,7.02},
                         {13.18,9.02},{15.06,11.13},{17.22,13.96},{18.65,16.09}};
inline double depression(double grams,int section) {
    double x=100*grams/(1000+grams);
    check(x>=0 && x<=18.000001 && (section==1 || section==2),"brine: outside shared liquidus");
    const auto* p=section==1 ? calcium : sodium;
    while(p[1].pct<x) ++p;
    return std::lerp(p[0].kelvin,p[1].kelvin,(x-p[0].pct)/(p[1].pct-p[0].pct));
}

// Homogeneous degree-two Maxwell loss. mu is the unrelaxed shear
// modulus. Cold branches lengthen the relaxation time, suppressing loss.
inline double loss(double mu,double eta,double n,double rhoGR) {
    const double a=19*mu/(2*rhoGR),x=n*eta/mu;
    return 1.5*a*x/(1+std::pow((1+a)*x,2));
}
struct Case {
    int id,section;
    double salt,ioEta,eta;
    bool fixed=false,lock=true,transfer=true,donor=true;
};
struct Path {
    // Moles of a passive redox-equivalent tracer in basal ice.
    double stock{},in{},out{},sink{},error{},watts{},energy{},direct{},through{},active{};
    double sulfate{},methane{},unused{},mixedJ{};
    void advance(double dt,double deep,double wet,double input,double carbon,bool transfer) {
        const double seconds=dt*year;
        direct=wet>0 && deep==0 ? input : 0.;
        // Prescribed incorporation at the silicate boundary. This is a
        // transport sensitivity, not hydrogen permeability measurements.
        const double src=deep>0 && transfer ? input*.01 : 0.;
        const double k=wet>0 && transfer ? .01/std::max(1.,deep) : 0.; // yr^-1
        const double rate=k+1e-7;
        const double x=dt*rate, f=-std::expm1(-x);
        const double supplied=src*seconds;
        const double gone=stock*f+supplied*(1-f/x);
        stock=stock*std::exp(-x)+supplied*f/x;
        const double released=gone*k/rate;
        in+=supplied;
        out+=released;
        sink+=gone-released;
        through=released/seconds;
        error=std::max(error,std::abs(in-stock-out-sink)/std::max(1.,in));
        check(error<1e-8 && stock>=0 && through>=0,"basal transfer");
        // CO2 + 4H2 -> CH4 + 2H2O. Fixed conditional affinity per mol
        // methane. No oxygen and no simultaneous claim on S19 food.
        watts=wet>0 ? 30000*std::min(carbon,(direct+through)/4) : 0.;
        // Separate mixed scenario. Competing sinks share one H2-equivalent pool.
        const double supply=direct+through;
        sulfate=wet>0 ? std::min(.1*carbon,supply/8) : 0.;
        methane=wet>0 ? std::min(carbon,supply/4-sulfate) : 0.;
        unused=supply-4*(methane+sulfate);
        check(unused>=-1e-12*std::max(1.,supply) && methane>=0 && sulfate>=0,"redox");
        mixedJ+=(30000*methane+40000*sulfate)*seconds;
        energy+=watts*seconds;
        if(watts>0) active+=dt;
    }
};
struct Column {
    const ocean::Table* table{};
    ocean::State water{};
    Path path{};
    double k{},radio{},rockW{},heatError{},wetYears{},initial{},maxSeparated{};
};
struct Family {
    std::map<std::array<int,4>,ocean::Table> tables;
    template<class Emit>
    void run(Case c,int n,Emit emit) {
        constexpr double surface[]={0,100,110,134,75};
        auto s=orbit::setup(c.lock);
        const auto initial=s.chains;
        std::array<Column,6> cols{};
        for(int i=1;i<=4;++i) {
            const auto& b=s.bodies[i];
            const std::array key={i,int(c.salt*10),c.section,n};
            auto& w=cols[i];
            w.table=&tables.try_emplace(key,b.radiusM,b.massKg,surface[i],c.salt,true,1024*n,
                                       c.section ? depression : nullptr,c.section).first->second;
            w.water=w.table->start();
        }
        const int steps=2000*n;
        const double dt=50000./n;
        for(int j=0;j<=steps;++j) {
            for(auto& chain:s.chains) if(chain.count) {
                for(int l=0;l<chain.count;++l) {
                    const int i=chain.first+l;
                    const auto& b=s.bodies[i];
                    auto& w=cols[i];
                    const double rho=.75*b.massKg/(pi*std::pow(b.radiusM,3));
                    const double gr=orbit::detail::G*b.massKg/b.radiusM;
                    const double temp=i==5 ? 260. : std::max(180.,w.water.waterK);
                    const double eta=i ? c.eta*std::exp(60000/8.314*(1/temp-1./260)) : c.ioEta;
                    auto& member=chain.m[l];
                    const double freq=member.n0/std::pow(1+chain.orbit.u,3);
                    w.k=c.fixed ? .01 : loss(i ? 3.5e9 : 50e9,eta,freq,rho*gr);
                    member.tidal=initial[chain.first].m[l].tidal*(w.k/.01);
                }
                if(!j) orbit::detail::update(s,chain,0);
            }
            if(j) orbit::step(s,dt);
            for(int i=0;i<5;++i) {
                auto& w=cols[i];
                auto& b=s.bodies[i];
                ocean::ice::Interior interior{};
                interior.rockKg=i ? w.table->geometry.b.rockKg : b.massKg;
                w.radio=ocean::ice::radioactive(interior,4500+(j ? j-1 : 0)*dt/1e6,j ? dt/1e6 : 0.);
                if(!j) w.initial=b.tidalW+w.radio;
                if(!i) { w.rockW=b.tidalW+w.radio; continue; }
                auto& a=w.water;
                orbit::repartition(b,a.liquidM>0);
                w.rockW=b.coreW+b.mantleW+w.radio;
                if(!j) continue;
                a=w.table->advance(a,b.tidalW+w.radio,dt);
                if(a.liquidM>0) w.wetYears+=dt;
                w.heatError=std::max({w.heatError,a.thermalError,a.saltError});
                w.maxSeparated=std::max(w.maxSeparated,a.trappedKg/std::max(1.,w.table->saltKg));
                const auto v=vent::setup({i,b.radiusM,b.coreW,b.mantleW,w.radio,a.liquidM,a.iceM,
                                          a.deepIceM,w.table->floorMPa,a.waterK,a.salinity});
                const double fluid=a.deepIceM>0 ? .1*w.rockW/420000 : v.ventKgS;
                w.path.advance(dt,a.deepIceM,a.liquidM,c.donor ? .001*fluid : 0.,.001*fluid,c.transfer);
            }
            if(j==steps) emit(s,cols);
        }
    }
};
}

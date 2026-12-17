// GPU-TWIN: exempt — optional offline carbon pulse and dust reference.
#pragma once
#include "../geologic/Climate.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace crises {
namespace cl=geologic::climate;
using std::string_view;
using cl::Grid;

struct Event {
    string_view id;
    double ageMa,pgC,years,dust;
};
constexpr std::array<Event,4> events{{
    {"toarcian",183,20500,300000,0},{"petm",56,12000,50000,0},
    {"kpg",66,0,0,12},{"combined",66,8000,100000,12}}};
inline void ensure(bool ok) {
    if (!ok) throw std::invalid_argument("invalid study input or invariant");
}
inline double mean(const Grid& grid) {
    return std::accumulate(grid.begin(),grid.end(),0.)/grid.size();
}

struct Pulse {
    double total=0,air=0,sink=0;
    static constexpr double tau=1e5,share=.30,ppmFactor=2.12;
    // Exact constant-rate solution over a block. Split at shutoff.
    void advance(double rate,double dt) {
        const double input=dt*rate, x=dt/tau, moved=-std::expm1(-x);
        const double returned=x<1e-4 ? x*(.5-x*(1./6-x/24)) : 1-moved/x;
        sink+=(1-share)*input+air*moved+share*input*returned;
        air=air*std::exp(-x)+share*rate*tau*moved;
        total+=input;
        ensure(air>=0 && sink>=0 && std::abs(total-air-sink)<1e-9*std::max(1.,total));
    }
    static double transmission(double initial,double t) {
        return std::exp(-initial*std::exp(-t/1.5));
    }
    static double duration(double initial,double threshold) {
        return initial==0 ? 0 : std::max(0.,1.5*std::log(initial/(-std::log(threshold))));
    }
};

inline std::vector<double> boundaries(int refine) {
    std::vector<double> base{0}, times{0};
    for (int i=1;i<=120;++i) base.push_back(i/24.);
    for (int i=1;i<=60;++i) base.push_back(5+i*.25);
    for (int i=1;i<64;++i) base.push_back(20*std::pow(5000.,i/64.));
    base.push_back(50000);
    for (int i=0;i<=72;++i) base.push_back(100000+i*12500.);
    std::sort(base.begin(),base.end());
    for (size_t j=1;j<base.size();++j) {
        if (refine==2) times.push_back(.5*(base[j]+base[j-1]));
        times.push_back(base[j]);
    }
    return times;
}

struct Background {
    cl::Forcing forcing;
    double transport,albedo;
};
struct Point {
    cl::State climate;
    Pulse carbon;
    double year, ppm, light, radiative;
};
using History=std::vector<Point>;

inline History climate(const Background& b,Event event,int refine,bool gases,bool dust) {
    const auto t=boundaries(refine);
    const double co2=regions::geology::evaluate(event.ageMa).co2Ppm;
    History h;
    h.reserve(t.size());
    Point p{cl::setup(b.forcing,event.ageMa),{},0,co2,1,0};
    cl::step(p.climate,b.forcing,event.ageMa,0,1,10000,b.transport,b.albedo,0);
    h.push_back(p);
    for (size_t j=1;j<t.size();++j) {
        const double dt=t[j]-p.year;
        const double rate=gases && p.year<event.years ? event.pgC/event.years : 0.;
        // Two Gauss nodes integrate radiative forcing and transmission in
        // time. Omit the old prescribed S12 temperature and soot pulses.
        p.radiative=0;
        p.light=0;
        for (double u:{.5-.5/std::sqrt(3.),.5+.5/std::sqrt(3.)}) {
            Pulse node=p.carbon;
            node.advance(rate,dt*u);
            p.radiative+=.5*5.35*std::log1p(node.air/(Pulse::ppmFactor*co2));
            p.light+=.5*Pulse::transmission(dust ? event.dust : 0,p.year+dt*u);
        }
        p.carbon.advance(rate,dt);
        p.ppm=co2+p.carbon.air/Pulse::ppmFactor;
        p.year=t[j];
        cl::step(p.climate,b.forcing,event.ageMa,p.radiative/cl::detail::B,p.light,dt,
                 b.transport,b.albedo,.01);
        ensure(p.climate.heatResidualWm2<1e-8 && p.light>0 && p.light<=1);
        h.push_back(p);
    }
    ensure(std::abs(p.carbon.total-(gases ? event.pgC : 0))<1e-6);
    return h;
}

inline void verifyPhysics() {
    const auto a=boundaries(1),b=boundaries(2);
    ensure(b.size()==2*a.size()-1);
    for (size_t j=0;j<a.size();++j) ensure(a[j]==b[2*j]);
    for (auto e:events) {
        if (e.years>0) {
            Pulse p;
            const double rate=e.pgC/e.years;
            p.advance(rate,e.years);
            const double expected=rate*Pulse::share*Pulse::tau*(1-std::exp(-e.years/Pulse::tau));
            ensure(std::abs(p.air/expected-1)<1e-12);
            p.advance(0,Pulse::tau);
            ensure(std::abs(p.air/expected-std::exp(-1.))<1e-12);
        }
    }
    for (double value:{.01,.1}) {
        const double t=Pulse::duration(12,value);
        ensure(t>0 && std::abs(Pulse::transmission(12,t)-value)<1e-14);
    }
}
} // namespace crises

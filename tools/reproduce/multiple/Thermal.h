// GPU-TWIN: exempt — optional scalar reference study, outside the live simulation.
#pragma once
#include "Light.h"
#include "../production/Plants.h"
#include <istream>
#include <ostream>
#include <string_view>

namespace multiple {
constexpr double sigma=5.670374419e-8, emissivity=.61, absorbed=.7/4;
inline void check(bool valid,const char* why) {
    if (!valid) throw std::invalid_argument(why);
}
inline double equilibrium(double f) {
    return std::sqrt(std::sqrt(f*absorbed/(emissivity*sigma)));
}
struct Sum {
    double value=0, correction=0;
    void operator+=(double x) {
        const double y=x-correction, t=value+y;
        correction=(t-value)-y;
        value=t;
    }
};
struct Thermal {
    double capacity, initial, temp, low, high;
    Sum heat, radiated, mean;
    Thermal(double c,double temperature):capacity(c),initial(temperature),
        temp(initial),low(initial),high(initial) {}
    void advance(double incident,double seconds) {
        // Backward Euler for outgoing thermal radiation. Start above the
        // positive root. Newton steps approach it monotonically.
        const double a=emissivity*sigma*seconds/capacity;
        const double b=temp+absorbed*incident*seconds/capacity;
        double x=std::max(temp,equilibrium(incident));
        for (int i=0;i<24;++i) {
            const double ax3=a*x*x*x;
            const double diff=(x+x*ax3-b)/(1+4*ax3);
            x-=diff;
            if (std::abs(diff)<1e-13*std::max(1.,x)) break;
        }
        check(x>=0 && std::isfinite(x) &&
              std::abs(x+a*x*x*x*x-b)<1e-11*std::max(1.,b),"heat iteration failed");
        heat+=absorbed*incident*seconds;
        radiated+=emissivity*sigma*x*x*x*x*seconds;
        mean+=.5*(temp+x);
        temp=x;
        low=std::min(low,temp);
        high=std::max(high,temp);
    }
    double residual() const {
        return std::abs(capacity*(temp-initial)-heat.value+radiated.value)/std::max(1.,heat.value);
    }
};

inline double radius(const orbits::System& s,bool barycentre) {
    using namespace orbits::detail;
    auto origin=s.bodies[0].position;
    if (barycentre) {
        origin={};
        double mass=0;
        for(int i=0;i<s.stars;++i) {
            const auto& b=s.bodies[i];
            origin=add(origin,scale(b.position,b.massSolar));
            mass+=b.massSolar;
        }
        origin=scale(origin,1/mass);
    }
    return norm(sub(s.bodies[s.stars].position,origin));
}

struct Forcing {
    int index;
    light::Result light;
    orbits::Vec position;
    double radius;
};

inline double potential(double par) {
    return production::plants::evaluate(par/4).grossGCm2Day;
}

inline void seriesHeader(std::ostream& out) {
    out<<"case,day,x_au,y_au,z_au,r_au,star,distance_au,visible,flux_w_m2,uv_w_m2,"
         "par_m2_s,inner,outer,instant_k,mean_flux_k,shallow_k,deep_k,gross_c_day\n";
}
inline void snapshot(std::ostream& out,std::string_view name,double day,const Forcing& r,
                     double fixed, double shallow,double deep) {
    const auto& l=r.light;
    auto start=[&](int i) {
        out<<name<<','<<day<<','<<r.position.x<<','<<r.position.y<<','<<r.position.z
           <<','<<r.radius<<','<<i<<',';
    };
    int idx=0;
    for(const auto& beam:l.beams) {
        start(++idx);
        out<<beam.distanceAU<<','<<beam.visible<<','<<beam.bolometricWm2<<','<<beam.uvWm2
           <<','<<beam.parPhotonsM2S<<','<<beam.inner<<','<<beam.outer<<",,,,,\n";
    }
    start(0);
    out<<",,"<<l.bolometricWm2<<','<<l.uvWm2<<','<<l.parPhotonsM2S<<','<<l.inner<<','
       <<l.outer<<','<<equilibrium(l.bolometricWm2)<<','<<fixed<<','<<shallow<<','<<deep
       <<','<<potential(l.parPhotonsM2S)<<'\n';
}

struct Sampling {
    int count, stride;
    double dt;
};
inline void experiment(std::ostream& out,orbits::System s,Sampling grid,std::string_view name,
                       int preset,bool series) {
    const int count=grid.count;
    const double dt=grid.dt;
    std::vector<Forcing> records;
    std::vector<double> flux;
    flux.reserve(count+1);
    const double e0=orbits::energy(s), j0=orbits::momentum(s);
    double de=0,dj=0,rMin=1e300,rMax=0,rEnd=0,minFlux=1e300,maxFlux=0;
    Sum mean,photons,gross,hz,blocked;
    std::array<Sum,3> stars{};
    int eclipses=0;
    bool last=false;
    for (int i=0;i<=count;++i) {
        if (i) orbits::step(s,dt);
        auto l=light::evaluate(s);
        const double f=l.bolometricWm2;
        check(f>0 && std::isfinite(f+l.uvWm2+l.parPhotonsM2S+l.inner+l.outer),"invalid flux");
        flux.push_back(f);
        const double weight=i==0 || i==count?.5:1.;
        mean+=weight*f;
        photons+=weight*l.parPhotonsM2S;
        gross+=weight*potential(l.parPhotonsM2S);
        bool eclipse=false;
        for(int k=0;k<s.stars;++k) {
            const auto& b=l.beams[k];
            eclipse|=b.visible<1-1e-10;
            stars[k]+=weight*b.bolometricWm2;
        }
        eclipses+=eclipse && !last;
        blocked+=weight*eclipse;
        hz+=weight*(l.inner<=1 && l.outer>=1);
        minFlux=std::min(minFlux,f);
        maxFlux=std::max(maxFlux,f);
        rEnd=radius(s,preset==2);
        rMin=std::min(rMin,rEnd);
        rMax=std::max(rMax,rEnd);
        if (e0!=0) de=std::max(de,std::abs((orbits::energy(s)-e0)/e0));
        if (j0!=0) dj=std::max(dj,std::abs((orbits::momentum(s)-j0)/j0));
        if (series && (i%grid.stride==0 || i==count || (preset>=0 && last!=eclipse))) {
            records.push_back({i,std::move(l),s.bodies[s.stars].position,rEnd});
        }
        last=eclipse;
    }
    const double fixed=equilibrium(mean.value/count);
    Thermal shallow(1e7,fixed),deep(2e8,fixed);
    size_t cursor=0;
    for (int i=0;i<=count;++i) {
        if(i) {
            const double f=.5*(flux[i-1]+flux[i]);
            shallow.advance(f,dt*86400);
            deep.advance(f,dt*86400);
        }
        if(cursor<records.size() && records[cursor].index==i) {
            snapshot(out,name,i*dt,records[cursor],fixed,shallow.temp,deep.temp);
            ++cursor;
        }
    }
    if(series) return;
    out<<name<<','<<std::round(1/dt)<<','<<s.stars<<','<<count*dt<<',';
    if (preset==1 || preset==2) out<<orbits::criticalAU(preset);
    for(double v:{rMin,rMax,rEnd,de,dj,mean.value/count,minFlux,maxFlux,
                  stars[0].value/count,stars[1].value/count,stars[2].value/count,
                  blocked.value/count,double(eclipses),hz.value/count,photons.value/count,
                  gross.value/count,potential(photons.value/count),equilibrium(minFlux),
                  equilibrium(maxFlux),fixed}) out<<','<<v;
    for(const auto& model:{shallow,deep})
        for(double v:{model.low,model.high,model.mean.value/count,model.temp,model.residual()})
            out<<','<<v;
    out<<'\n';
}

inline void custom(std::istream& in,std::ostream& out) {
    Sampling grid{};
    orbits::System s{};
    check((in>>s.stars>>grid.count>>grid.dt>>grid.stride) && s.stars>=1 && s.stars<=3 &&
          grid.count>0 && grid.count<=4000000 && grid.dt>0 && grid.dt<=1 && grid.stride>=1 &&
          grid.stride<=grid.count && grid.count/grid.stride<=100000,"invalid star count or sampling");
    for(int i=0;i<=s.stars;++i) {
        auto& b=s.bodies[i];
        if (i<s.stars)
            check((in>>b.massSolar>>b.radiusSolar>>b.tempK) && b.massSolar>0 &&
                  b.radiusSolar>0 && b.tempK>=2600 && b.tempK<=7200,"invalid star");
        check(bool(in>>b.position.x>>b.position.y>>b.position.z
                     >>b.velocity.x>>b.velocity.y>>b.velocity.z),"missing position or velocity");
    }
    check((in>>std::ws).eof(),"trailing input");
    orbits::detail::validate(s);
    seriesHeader(out);
    experiment(out,s,grid,"custom",-1,true);
}

inline void run(std::ostream& out,bool series) {
    constexpr std::string_view names[]{"solar","S","P_Kepler16","triple"};
    if(series) seriesHeader(out);
    else out<<"case,steps,stars,days,critical_au,min_r,max_r,end_r,energy_error,momentum_error,"
             "mean_flux,min_flux,max_flux,star1,star2,star3,eclipsed,episodes,hz,mean_par,"
             "mean_gross,gross_at_mean,instant_min,instant_max,fixed_k,"
             "low1,high1,mean1,end1,residual1,low2,high2,mean2,end2,residual2\n";
    for(int i=0;i<4;++i)
        for(int n:{96,192}) if (!series || n==192)
            experiment(out,orbits::setup(i),{int(3652.5*n),30*n,1./n},names[i],i,series);
}

inline void verify() {
    light::verify();
    orbits::verify();
    const double fixed=equilibrium(1361);
    Thermal a(1e7,fixed),b(2e8,fixed);
    a.advance(1361,3600);
    check(std::abs(a.temp-fixed)<1e-10,"constant forcing drift");
    a.advance(2722,3600);
    b.advance(2722,3600);
    check(a.temp>b.temp && b.temp>fixed && a.temp<equilibrium(2722) &&
          a.residual()<1e-8 && b.residual()<1e-8,"thermal response");
}
} // namespace multiple

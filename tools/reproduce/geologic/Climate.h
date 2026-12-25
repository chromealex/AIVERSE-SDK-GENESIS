// GPU-TWIN: exempt — optional offline climate and escape reference.
// Science S12. See docs/geologic-climate.md and protocol-climate.json.
#pragma once
#include "../regions/Geology.h"
#include "../systems/Weather.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace geologic::climate {
inline constexpr int side=16, size=side*side;
using Grid=std::array<double,size>;
inline constexpr double initialMassKg=5.148e18;
struct Forcing {
    Grid fluxWm2{},par{}; // S11 annual means, PAR in photons/(m² s)
    double windPa{};
};
struct State {
    Grid tempC{},oxygenMgL{},meanPAR{},waterC{};
    double massKg=initialMassKg,lostKg{},incidentW{},windKgS{},escapeKgS{};
    double heatResidualWm2{},obstacleR=1,actualKgS{},efficiency{};
};

namespace detail {
constexpr double pi=std::numbers::pi_v<double>, year=31557600, radius=6371000;
constexpr double capacity=210e6, A=203.3, B=2.09, D=.649, speed=.02;
constexpr double dmu=2./side, dlon=2*pi/side;
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("invalid climate forcing or state");
}

// Vertex streamfunction. Its differences around each cell sum to zero,
// including the seam. Polar vertices all share the same value.
inline double psi(int row,int column) {
    const double mu=row*dmu-1,lon=(column%side)*dlon-pi;
    return capacity*speed/radius*(1-mu*mu)*std::sin(2*lon);
}

// Implicit radiative relaxation plus conservative face transport. Periodic
// east-west faces fit inside the same band as the north-south coupling.
struct Solver {
    std::array<std::array<double,2*side+1>,size> m{};
    double diag{},transport{};
    double& at(int r,int c) { return m[r][side+c-r]; }
    void face(int i,int j,double diffusion,double current) {
        const double a=transport*(diffusion+std::max(current,0.));
        const double b=transport*(diffusion+std::max(-current,0.));
        at(i,i)+=a;
        at(j,i)-=a;
        at(j,j)+=b;
        at(i,j)-=b;
    }
    void factor(double diagonal,double scale,bool currents=true,bool diffusion=true) {
        const double diffusivity=diffusion ? D : 0.;
        diag=diagonal;
        transport=scale;
        for (auto& row:m) row.fill(0);
        for (int i=0;i<size;++i) {
            const int y=i/side,x=i%side;
            const double mu=(y+.5)*dmu-1,n=(y+1)*dmu-1;
            at(i,i)+=diag;
            face(i,y*side+(x+1)%side,diffusivity/(dlon*dlon*(1-mu*mu)),
                 currents ? (psi(y+1,x+1)-psi(y,x+1))/(dmu*dlon) : 0.);
            if (y+1<side)
                face(i,i+side,diffusivity*(1-n*n)/(dmu*dmu),
                     currents ? (psi(y+1,x)-psi(y+1,x+1))/(dmu*dlon) : 0.);
        }
        // Positive diagonal and strict column dominance guarantee pivots.
        for (int k=0;k<size;++k) {
            const int end=std::min(size,k+side+1);
            for (int i=k+1;i<end;++i) {
                const double f=(at(i,k)/=at(k,k));
                for (int j=k+1;j<end;++j) at(i,j)-=f*at(k,j);
            }
        }
    }
    void solve(Grid& rhs) const {
        for (int i=0;i<size;++i)
            for (int j=std::max(0,i-side);j<i;++j) rhs[i]-=m[i][side+j-i]*rhs[j];
        for (int i=size-1;i>=0;--i) {
            for (int j=i+1;j<std::min(size,i+side+1);++j) rhs[i]-=m[i][side+j-i]*rhs[j];
            rhs[i]/=m[i][side];
        }
    }
};

inline void thermal(State& s,const Grid& input,double seconds,int steps,double transport) {
    const double c=capacity*steps/seconds;
    static thread_local Solver solver;
    if (solver.diag!=c+B || solver.transport!=transport) solver.factor(c+B,transport);
    s.heatResidualWm2=0;
    for (int k=0;k<steps;++k) {
        Grid next;
        for (int i=0;i<size;++i) next[i]=c*s.tempC[i]+input[i];
        solver.solve(next);
        double residual=0;
        for (int i=0;i<size;++i) {
            residual+=c*(next[i]-s.tempC[i])+B*next[i]-input[i];
            s.tempC[i]=next[i];
        }
        check(std::isfinite(residual));
        s.heatResidualWm2=std::max(s.heatResidualWm2,std::abs(residual/size));
    }
}

inline void wind(State& s,double pressure,double seconds,double efficiency,double fieldT) {
    constexpr double v=400000, binding=3.986004e14/radius;
    check(pressure>=0 && std::isfinite(pressure) && fieldT>=0 && std::isfinite(fieldT)
          && efficiency>=0 && efficiency<=1);
    s.obstacleR=pressure>0 && fieldT>0 ? std::max(1.,systems::magnetopause(pressure,fieldT)) : 1;
    const double r=s.obstacleR*radius;
    s.windKgS=pressure*pi*r*r/v;
    s.incidentW=.5*s.windKgS*v*v;
    check(std::isfinite(s.incidentW));
    s.efficiency=efficiency;
    s.escapeKgS=efficiency*s.incidentW/binding;
    const double removed=std::min(s.massKg,s.escapeKgS*seconds);
    s.actualKgS=removed/seconds;
    s.lostKg=std::min(initialMassKg,s.lostKg+removed);
    s.massKg=initialMassKg-s.lostKg;
}

inline void update(State& s,const Forcing& f,const regions::geology::Environment& env,double light) {
    for (int i=0;i<size;++i) {
        s.waterC[i]=std::clamp(s.tempC[i],0.,40.);
        s.oxygenMgL[i]=regions::geology::atTemperature(env,s.waterC[i]).oxygenMgL*(s.massKg/initialMassKg);
        s.meanPAR[i]=light*f.par[i];
    }
}
} // namespace detail

inline State setup(const Forcing& f,double ageMa) {
    const auto env=regions::geology::evaluate(ageMa);
    State s;
    s.tempC.fill(env.tempC);
    detail::update(s,f,env,1);
    return s;
}

inline void step(State& s,const Forcing& f,double ageMa,double deltaK,double lightFraction,
                 double years,double transport=1,double albedo=.30,double efficiency=.01,double fieldT=0) {
    const auto env=regions::geology::evaluate(ageMa);
    const double seconds=years*detail::year;
    detail::check(seconds>0 && std::isfinite(seconds) && transport>=0 && std::isfinite(transport)
                  && albedo>=0 && albedo<=1 && lightFraction>=0 && lightFraction<=1 && std::isfinite(deltaK));
    Grid input;
    for (int i=0;i<size;++i) {
        detail::check(f.fluxWm2[i]>=0 && f.par[i]>=0 && std::isfinite(f.fluxWm2[i]) && std::isfinite(f.par[i]));
        input[i]=(1-albedo)*lightFraction*f.fluxWm2[i]-detail::A+detail::B*(env.tempC-15+deltaK);
    }
    const int steps=years<=1 ? std::max(1,int(std::ceil(48*years))) : 8;
    detail::thermal(s,input,seconds,steps,transport);
    detail::wind(s,f.windPa,seconds,efficiency,fieldT);
    detail::update(s,f,env,lightFraction);
}

inline void verify() {
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S12 climate invariant");
    };
    const auto mean=[](const Grid& g) {
        double a=0;
        for (double v:g) a+=v;
        return a/size;
    };
    // Passive pulse next to the seam. Omitting radiation isolates the
    // advective and diffusive operator from its source and sink.
    detail::Solver passive;
    passive.factor(1,1);
    Grid tracer{};
    tracer[4*side]=1;
    const double mass=mean(tracer);
    passive.solve(tracer);
    require(std::abs(mean(tracer)-mass)<1e-10 && tracer[5*side-1]>0);
    for (double v:tracer) require(v>=0 && v<=1);
    Grid uniform;
    uniform.fill(1);
    passive.solve(uniform);
    for (double v:uniform) require(std::abs(v-1)<1e-10);
    // Opposite signs on a face are essential. Diffusion alone is symmetric.
    detail::Solver oneFace;
    oneFace.transport=1;
    oneFace.face(0,1,1,-2);
    require(oneFace.at(0,0)==1 && oneFace.at(1,0)==-1 &&
            oneFace.at(0,1)==-3 && oneFace.at(1,1)==3);

    const auto solve=[&](const Grid& input,int count) {
        State s;
        s.tempC.fill(15);
        detail::thermal(s,input,detail::year,count,1);
        require(s.heatResidualWm2<1e-8);
        return s.tempC;
    };
    const double analytic=15*std::exp(-detail::year*detail::B/detail::capacity);
    const double coarse=std::abs(mean(solve({},48))-analytic);
    require(std::abs(mean(solve({},96))-analytic)<.55*coarse && coarse<.02);
    Grid input;
    for (int i=0;i<size;++i) input[i]=40*std::cos(i*detail::dlon);
    const auto a=solve(input,48),b=solve(input,96),ref=solve(input,192);
    double e48=0,e96=0;
    for (int i=0;i<size;++i) {
        e48=std::max(e48,std::abs(a[i]-ref[i]));
        e96=std::max(e96,std::abs(b[i]-ref[i]));
    }
    require(e96<e48 && a==solve(input,48));

    Forcing f;
    f.par.fill(4e20);
    f.fluxWm2[0]=300;
    State s=setup(f,0);
    step(s,f,0,0,.25,1,0);
    require(s.tempC[0]>s.tempC[1] && s.tempC[1]==s.tempC[2] && s.meanPAR[1]==1e20);
    require(s.lostKg==0 && s.windKgS==0 && s.incidentW==0 && s.actualKgS==0);
    f.windPa=systems::wind(1,0,0,false);
    State off=setup(f,0),low=off,high=off,field=off;
    step(off,f,0,0,1,1e6,1,.3,0);
    step(low,f,0,0,1,1e6);
    step(high,f,0,0,1,1e6,1,.3,.02);
    step(field,f,0,0,1,1e6,1,.3,.01,31e-6);
    require(off.lostKg==0 && off.incidentW>0 && low.lostKg>0 && high.lostKg==2*low.lostKg);
    require(low.obstacleR==1 && field.obstacleR>1 && field.incidentW>low.incidentW);
    require(low.oxygenMgL[0]<off.oxygenMgL[0] && low.tempC==off.tempC);
    require(std::abs(low.massKg+low.lostKg-initialMassKg)<1e-12*initialMassKg);
    require(std::abs(low.incidentW*.01-low.escapeKgS*3.986004e14/detail::radius)<1e-12*low.incidentW);
    require(low.heatResidualWm2<1e-8);
    f.windPa=1;
    step(high,f,0,0,1,1e6);
    require(high.actualKgS>0 && high.actualKgS<high.escapeKgS && high.massKg==0);
    step(high,f,0,0,1,1e6);
    require(high.lostKg==initialMassKg && high.actualKgS==0 && high.oxygenMgL[0]==0);
}
} // namespace geologic::climate

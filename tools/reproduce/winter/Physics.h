// GPU-TWIN: exempt — optional offline climate reference.
// Science S16. See docs/winter-physics.md and protocol-physics.json.
#pragma once
#include "../cryosphere/Ice.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace winter::physics {
namespace cl=geologic::climate;
using Grid=cl::Grid;
struct State {
    cl::State climate;
    cryosphere::ice::State ice;
    Grid airC{},absorbedWm2{},albedo{};
    double heatError{},saltError{},massError{},transportedWm2{};
    double netWm2{},exchangeWm2{},heatResidualWm2{},energyJm2{};
    double airError{},oceanError{},airInputJm2{};
    double absorbedJm2{},outgoingJm2{},externalJm2{},basalJm2{};
    cl::Forcing forcing;
    double ageMa{},transport{},baseAlbedo{};
};

namespace detail {
namespace r=cl::detail;
namespace phase=cryosphere::ice::detail;
constexpr double air=10.2e6, ocean=r::capacity, fraction=78./239, contact=20, iceAlbedo=.55;
constexpr double share=1./cl::size;
inline double skinOffset(double h) {
    // At the melting point Z = Tf - rho*L*h/C. The conductive skin
    // extrapolation is Tf - F_b*h/k. Freeze this difference for one step.
    return (phase::latent/ocean-phase::basal/phase::conductivity)*h;
}
inline double mean(const Grid& grid) {
    double sum=0;
    for (double v:grid) sum+=v;
    return sum*share;
}
inline void update(State& s) {
    const auto env=regions::geology::evaluate(s.ageMa);
    const double oxygen=env.o2Pct*s.climate.massKg/cl::initialMassKg;
    s.climate.waterC=s.ice.waterC;
    for (int i=0;i<cl::size;++i) {
        const double t=s.ice.waterC[i];
        s.climate.oxygenMgL[i]=regions::geology::detail::saturation(std::clamp(t,-2.,40.),oxygen);
        s.ice.tempC[i]=t-phase::basal*s.ice.iceM[i]/phase::conductivity;
        s.climate.tempC[i]=s.ice.tempC[i];
    }
}
inline void transport(Grid& rhs,double diagonal,double scale,bool currents,bool diffusion) {
    if (!scale || (!currents && !diffusion)) {
        for (auto& x:rhs) x/=diagonal;
        return;
    }
    static thread_local r::Solver solver;
    static thread_local bool adv=false,diff=false;
    if (solver.diag!=diagonal || solver.transport!=scale || adv!=currents || diff!=diffusion) {
        solver.factor(diagonal,scale,currents,diffusion);
        adv=currents;
        diff=diffusion;
    }
    solver.solve(rhs);
}
} // namespace detail

inline State setup(const cl::Forcing& forcing,double ageMa,double transport=.75,double albedo=.30) {
    using namespace detail;
    r::check(transport>=0 && std::isfinite(transport) && albedo>=0 && albedo<=1);
    State s;
    s.forcing=forcing;
    s.ageMa=ageMa;
    s.transport=transport;
    s.baseAlbedo=albedo;
    s.climate=cl::setup(forcing,ageMa);
    s.ice=cryosphere::ice::setup(s.climate);
    s.airC=s.climate.tempC;
    s.albedo.fill(albedo);
    s.energyJm2=air*mean(s.airC)+phase::totals(s.ice).energy;
    update(s);
    return s;
}

// Optional S17 replacement of the *same* planetary albedo and radiative
// restoring law. Preserve the S16 response at the 15 C reference point.
struct RadiativeBoundary {
    Grid albedo{},longwaveWm2{};
    double slope=detail::r::B;
};

inline void step(State& s,const Grid& attenuation,double dtYears,double deltaK=0,
                 bool feedback=true,bool currents=true,bool diffusion=true,bool coupling=true,
                 bool erosion=true,const RadiativeBoundary* boundary=nullptr) {
    using namespace detail;
    const double dt=dtYears*r::year;
    r::check(dt>0 && std::isfinite(dt) && std::isfinite(deltaK));
    const double offset=regions::geology::evaluate(s.ageMa).tempC-15+deltaK;
    const double slope=boundary ? boundary->slope : r::B;
    r::check(slope>0 && std::isfinite(slope));
    const auto intercept=[&](int i) {
        return boundary ? r::A-(slope-r::B)*15-boundary->longwaveWm2[i] : r::A;
    };
    const double ca=air/dt,co=ocean/dt,k=coupling ? contact : 0;
    const double a=ca+fraction*slope+k;
    const double gamma=(1-fraction)*slope+k*(ca+fraction*slope)/a;
    const auto before=phase::totals(s.ice);
    const double oldAir=mean(s.airC);
    Grid z,old,airSource;
    for (int i=0;i<cl::size;++i) {
        const double light=attenuation[i], cover=s.ice.concentration[i];
        r::check(light>=0 && light<=1 && s.forcing.fluxWm2[i]>=0 && s.forcing.par[i]>=0
                 && std::isfinite(s.forcing.fluxWm2[i]) && std::isfinite(s.forcing.par[i]));
        s.albedo[i]=boundary ? boundary->albedo[i] : s.baseAlbedo+(feedback ? cover*(iceAlbedo-s.baseAlbedo) : 0.);
        r::check(s.albedo[i]>=0 && s.albedo[i]<=1 && std::isfinite(intercept(i)));
        s.climate.meanPAR[i]=s.forcing.par[i]*light;
        s.absorbedWm2[i]=(1-s.albedo[i])*light*s.forcing.fluxWm2[i];
        const double drive=s.absorbedWm2[i]-intercept(i)+slope*offset;
        const double h=s.ice.iceM[i];
        old[i]=phase::energy(s.ice.waterC[i],h)/ocean;
        // Eliminate local air temperature. Only ocean enthalpy is transported.
        airSource[i]=ca*s.airC[i]+fraction*drive;
        z[i]=co*old[i]+(1-fraction)*drive+k*airSource[i]/a
             -gamma*skinOffset(h)+phase::basal*cover;
    }
    transport(z,co+gamma,s.transport,currents,diffusion);
    double outgoing=0,airInput=0,basal=0,exchange=0,moved=0;
    for (int i=0;i<cl::size;++i) {
        const double skin=z[i]+skinOffset(s.ice.iceM[i]);
        const double ta=(airSource[i]+k*skin)/a;
        const double flux=k*(ta-skin), bottom=phase::basal*s.ice.concentration[i];
        const double upper=(1-fraction)*(s.absorbedWm2[i]-intercept(i)-slope*(skin-offset));
        moved+=std::abs(co*(z[i]-old[i])-upper-flux-bottom);
        exchange+=flux;
        airInput+=fraction*(s.absorbedWm2[i]-intercept(i)-slope*(ta-offset))-flux;
        basal+=bottom;
        outgoing+=intercept(i)+slope*(fraction*ta+(1-fraction)*skin-offset);
        s.airC[i]=ta;
        // Supply the new energy to the S15 phase partitioner. A zero-time
        // solve avoids applying S15's external climate forcing a second time.
        s.ice.waterC[i]=z[i]+phase::latent*s.ice.iceM[i]/ocean;
    }
    s.ice.frozenM=s.ice.meltedM=s.ice.volumeMoved=s.ice.externalJm2=0;
    phase::thermal(s.ice,s.climate,0);
    const auto after=phase::totals(s.ice);
    s.ice.latentJm2=phase::latent*(s.ice.frozenM-s.ice.meltedM);
    s.transportedWm2=share*moved;
    s.exchangeWm2=share*exchange;
    s.absorbedJm2=mean(s.absorbedWm2)*dt;
    s.outgoingJm2=share*outgoing*dt;
    s.basalJm2=share*basal*dt;
    s.externalJm2=s.absorbedJm2-s.outgoingJm2+s.basalJm2;
    s.netWm2=s.externalJm2/dt;
    s.airInputJm2=airInput*share*dt;
    s.ice.externalJm2=s.externalJm2-s.airInputJm2;
    s.energyJm2=after.energy+air*mean(s.airC);
    const double error=after.energy-before.energy+air*(mean(s.airC)-oldAir)-s.externalJm2;
    s.heatResidualWm2=std::abs(error)/dt;
    const double scale=std::max(1.,before.scale+after.scale+s.absorbedJm2
                                   +std::abs(s.outgoingJm2)+s.basalJm2);
    s.heatError=std::abs(error)/scale;
    s.airError=std::abs(air*(mean(s.airC)-oldAir)-s.airInputJm2)/scale;
    s.oceanError=std::abs(after.energy-before.energy-s.ice.externalJm2)/scale;
    s.saltError=std::abs(after.salt-before.salt)/std::max(1.,before.salt);
    s.massError=std::abs(after.ice-before.ice-s.ice.frozenM+s.ice.meltedM)
                /std::max(1.,before.ice+after.ice+s.ice.frozenM+s.ice.meltedM);
    s.ice.heatError=s.oceanError;
    s.ice.saltError=s.saltError;
    s.ice.massError=s.massError;
    s.climate.heatResidualWm2=s.heatResidualWm2;
    r::wind(s.climate,s.forcing.windPa,dt,erosion ? .01 : 0.,0);
    update(s);
}

inline void verify() {
    using namespace detail;
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S16 atmosphere/ocean invariant");
    };
    const auto check=[&](const State& before,const State& after) {
        const double change=after.energyJm2-before.energyJm2;
        const double net=after.absorbedJm2-after.outgoingJm2+after.basalJm2;
        require(std::max({after.airError,after.oceanError,after.heatError,
                          after.saltError,after.massError})<1e-8);
        require(std::abs(change-net)<1e-8*std::max(1.,std::abs(before.energyJm2)
                                                   +std::abs(after.energyJm2)));
        require(std::abs(after.energyJm2-air*mean(after.airC)-ocean*mean(after.ice.waterC)
                         +phase::latent*mean(after.ice.iceM))<1e-3);
    };
    cl::Forcing f;
    f.fluxWm2.fill((r::A+15*r::B)/.7);
    f.par.fill(4e20);
    const auto base=winter::physics::setup(f,0);
    Grid clear,dim;
    clear.fill(1);
    dim.fill(.2);
    auto steady=base;
    step(steady,clear,1);
    check(base,steady);
    require(std::abs(mean(steady.airC)-15)<1e-10 && std::abs(steady.exchangeWm2)<1e-9);
    auto separate=base,joined=base;
    step(separate,dim,.1,0,true,true,true,false);
    step(joined,dim,.1);
    check(base,separate);
    check(base,joined);
    const double ca=air/(.1*r::year);
    const double exact=(ca*15+fraction*(.2*.7*f.fluxWm2[0]-r::A))/(ca+fraction*r::B);
    require(std::abs(separate.airC[0]-exact)<1e-10 && separate.exchangeWm2==0);
    require(joined.exchangeWm2<0 && joined.airC[0]>separate.airC[0]
            && joined.ice.waterC[0]<separate.ice.waterC[0]);
    require(joined.climate.meanPAR[0]==.2*f.par[0]);

    // A nonuniform source exercises each transport switch on its own.
    auto patch=base;
    patch.forcing.fluxWm2[0]+=100;
    auto isolated=patch,adv=patch,diff=patch;
    step(isolated,clear,.5,0,true,false,false);
    step(adv,clear,.5,0,true,true,false);
    step(diff,clear,.5,0,true,false,true);
    check(patch,isolated);
    check(patch,adv);
    check(patch,diff);
    require(isolated.transportedWm2<1e-9 && adv.transportedWm2>0 && diff.transportedWm2>0);
    require(adv.ice.waterC!=diff.ice.waterC && diff.ice.waterC[15]>isolated.ice.waterC[15]);
    require(std::abs(mean(adv.ice.waterC)-mean(isolated.ice.waterC))<1e-10);
    require(std::abs(mean(diff.ice.waterC)-mean(isolated.ice.waterC))<1e-10);

    auto frozen=base;
    for (int i=0;i<24;++i) step(frozen,dim,.125);
    require(frozen.ice.concentration[0]>0 && frozen.ice.salinity[0]>35);
    auto darker=frozen,fixed=frozen;
    step(darker,clear,1);
    step(fixed,clear,1,0,false);
    check(frozen,darker);
    check(frozen,fixed);
    require(darker.absorbedJm2<fixed.absorbedJm2 && darker.ice.iceM[0]>fixed.ice.iceM[0]);
    auto restored=fixed;
    step(restored,clear,12500,0,false);
    check(fixed,restored);
    require(restored.ice.iceM[0]==0 && std::abs(restored.ice.salinity[0]-35)<1e-10);
    const auto run=[&](int intervals) {
        auto z=base;
        for (int i=0;i<intervals;++i) step(z,dim,1./intervals);
        return z.energyJm2;
    };
    const double a=run(24), b=run(48), c=run(96), ref=run(192);
    require(a==run(24) && std::abs(a-ref)>std::abs(b-ref) && std::abs(b-ref)>std::abs(c-ref));
}
} // namespace winter::physics

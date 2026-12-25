#pragma once
// GPU-TWIN: exempt — offline experiment on 16 prescribed histories.
// See docs/early-water.md for source tracks, assumptions and diagnostics.
#include "../history/Solar.h"
#include "ExoplanetColumn.h"

namespace coupled::early {
namespace solar = history::solar;
namespace ex = solar::ex;
namespace physics = solar::physics;
namespace column = ex::column;
using solar::require;

struct Planet {
    solar::Body body;
    double orbitAU, starMass;
    bool dwarf = false;
};

inline const std::array<Planet,4> planets{{
    {solar::bodies[0],ex::catalog::earth().semiMajorAU,1},
    {solar::bodies[1],ex::catalog::venus().semiMajorAU,1},
    {solar::bodies[2],ex::catalog::mars().semiMajorAU,1},
    // Earth mass and radius at the reference orbit of Ribas et al. (2017).
    [] {
        auto p = ex::catalog::earth();
        p.semiMajorAU = .0485;
        p.eccentricity = 0;
        return Planet{{"m_earth",p},p.semiMajorAU,ex::catalog::proximab().massSun,true};
    }()
}};

struct Case {
    const char* name;
    int start;
    bool coldTrap, photonLimit;
};
inline constexpr std::array<Case,4> cases{{
    {"full",10,true,true}, {"late",100,true,true},
    {"no_trap",10,false,true}, {"no_photo_limit",10,true,false}
}};

// BHAC15 1.000 solar masses. Interpolate log10(L/Lsun) in log age.
inline double solarLuminosity(double age) {
    if (age>=100) return solar::luminosity(age);
    struct Point { double t, logL; };
    static constexpr Point track[] = {
        {10,-.33697},{12,-.35170},{15,-.34646},{18,-.31174},{20,-.27556},
        {23,-.20822},{26,-.12817},{28,-.07461},{30,-.03368},{31.5,-.02312},
        {33,-.03477},{35,-.07218},{38,-.12859},{40,-.15029},{43,-.16558},
        {48,-.16992},{60,-.16860},{80,-.16550},{100,-.16205}
    };
    require(age>=10,"age below stellar track");
    int i = 1;
    while (age>track[i].t) ++i;
    const auto a = track[i-1], b = track[i];
    const double f = physics::log(age/a.t)/physics::log(b.t/a.t);
    const double pre = physics::pow(10.,a.logL+f*(b.logL-a.logL));
    // Join the existing Gough approximation continuously over 50–100 Myr.
    const double join = std::max(0.,(age-50)/50);
    return pre+join*(solar::luminosity(age)-pre);
}

struct Light {
    double luminosity, bolometric, xuv, lymanAlpha; // Lsun, then W/m² at orbit
};

inline Light light(const Planet& p, double age) {
    require(age>=10 && age<=solar::endMyr,"age outside irradiation experiment");
    if (p.dwarf) {
        // Ribas et al. (2017), eqs. 1–2 and table 9. Already at 0.0485 AU.
        const double decline = physics::pow(age,-.71);
        const double ratio = age<300 ? 57.38*decline : 1;
        const double bol = 877*ratio;
        return {bol/(physics::earthFlux*p.body.orbitFactor),bol,
                age<300 ? 16.81*decline : .293,.130*ratio};
    }
    const double L = solarLuminosity(age), f = p.body.orbitFactor;
    // Ribas et al. (2005), eq. 2, erg/cm²/s to W/m². Hold before 100 Myr.
    return {L,L*physics::earthFlux*f,solar::median.flux(age)*f,
            .0192*physics::pow(std::max(.1,age/1000),-.72)*f};
}

inline double saturationPa(double t) {
    require(t>110 && t<647,"outside water vapour pressure model");
    if (t>=273.16) return column::detail::es(t);
    // Murphy & Koop (2005), eq. 7 for ice.
    return physics::exp(9.550426-5723.265/t+3.53068*physics::log(t)-.00728332*t);
}

struct Level {
    double pressure, temperature, waterFraction;
};

struct Profile {
    Level surface, trap;
    std::array<Level,column::detail::layers> layers;
};

inline Profile atmosphere(const solar::Body& b, double bolometric, double water) {
    require(water>=0 && bolometric>0,"invalid atmospheric boundary");
    constexpr double albedo = .30, tau = 1, diffusivity = 1.5;
    const double skin = physics::skin((1-albedo)*bolometric/4);
    column::Air a;
    a.backgroundPa = 1e5;
    a.co2Pa = 0;
    a.g = solar::G*b.mass/(b.radius*b.radius);
    a.surfaceK = skin*physics::pow(2+diffusivity*tau,.25);
    const double inventoryPa = a.g*water/(4*physics::pi*b.radius*b.radius);
    const double vapour = std::min({inventoryPa,.77*saturationPa(a.surfaceK),.77*column::detail::es(a.surfaceK)});
    a.wet = vapour/(.77*column::detail::es(a.surfaceK));
    const auto air = column::profile(a,skin);
    Profile out{};
    out.surface = out.trap = {air.lev[0],a.surfaceK,vapour/air.lev[0]};
    // Rain out to the reservoir. Do not rehumidify an ascending dry parcel.
    for (int i=0;i<column::detail::layers;++i) {
        const auto& layer = air.layer[i];
        const double x = std::min(layer.ev,saturationPa(layer.tm))/layer.pm;
        if (x<out.trap.waterFraction) out.trap = {layer.pm,layer.tm,x};
        out.layers[i] = {layer.pm,layer.tm,out.trap.waterFraction};
    }
    return out;
}

struct Rates {
    Level trap;
    double hydrogenFraction, photons, energy, diffusion, escape; // fraction, then kg H/s
};

inline Rates rates(const Planet& p, const Case& c, const Light& l, double water) {
    const auto& b = p.body;
    const auto air = atmosphere(b,l.bolometric,water);
    const double x = (c.coldTrap ? air.trap : air.surface).waterFraction;
    // One background particle per dry molecule, 2H + O per dissociated H2O.
    const double h = 2*x/(1+2*x);
    const solar::Escape limits(b,{c.name,solar::median,h,0});
    constexpr double yield = .1, photonJ = column::detail::h*column::detail::c/121.6e-9;
    const double photons = water>0 ? yield*physics::pi*b.radius*b.radius*l.lymanAlpha
                                     *solar::hydrogenMass/photonJ : 0;
    const double energy = limits.kgPerJm2*l.xuv;
    const double rate = std::min(energy,limits.diffusionKgS);
    return {air.trap,h,photons,energy,limits.diffusionKgS,c.photonLimit ? std::min(rate,photons) : rate};
}

struct History {
    Planet planet;
    Case scenario;
    double initial;
    solar::State state;

    History(const Planet& p, const Case& c)
        : planet(p), scenario(c), initial(p.body.mass*.001) {
        state.ageMyr = c.start;
        state.water = initial;
    }

    void advance(double dt) {
        require(dt>0 && state.ageMyr+dt>state.ageMyr && state.ageMyr+dt<=solar::endMyr,
                "invalid atmospheric history interval");
        const auto l = light(planet,state.ageMyr+.5*dt);
        const auto r = rates(planet,scenario,l,state.water);
        const double seconds = dt*solar::secondsMyr;
        require(r.hydrogenFraction>=0 && r.hydrogenFraction<=2./3
                && r.escape>=0 && r.escape<=r.energy && r.escape<=r.diffusion
                && (!scenario.photonLimit || r.escape<=r.photons),"invalid atmospheric H supply");
        const double used = std::min(state.water,9*r.escape*seconds);
        if (used>0 && used==state.water)
            state.exhaustedMyr = state.ageMyr+used/(9*r.escape*solar::secondsMyr);
        state.water -= used;
        state.escapedH += used/9;
        state.retainedO += 8*used/9;
        state.dose += l.xuv*seconds;
        state.ageMyr += dt;
    }

    // Resolve the early steam transition and the rapid change in irradiance.
    void advanceMyr(int refinement = 1) {
        require(refinement==1 || refinement==2 || refinement==4,"unsupported time step refinement");
        const int steps = refinement*(state.ageMyr<100 ? 32 : state.ageMyr<300 ? 4 : 1);
        for (int i=0;i<steps;++i) advance(1./steps);
    }
};

inline void run(std::ostream& out) {
    out << "body,scenario,age_myr,star_mass_solar,orbit_au,luminosity_solar,bolometric_w_m2,"
           "xuv_w_m2,xuv_dose_j_m2,initial_water_kg,water_kg,lost_water_kg,escaped_h_kg,"
           "oxygen_left_kg,radius_m,trap_pressure_pa,trap_temperature_k,trap_h2o_fraction,"
           "hydrogen_fraction,photolysis_h_kg_s,escape_h_kg_s\n";
    std::ostringstream rows;
    rows.imbue(std::locale::classic());
    rows << std::setprecision(15);
    for (const auto& p:planets) for (const auto& c:cases) {
        History h(p,c);
        const auto& s = h.state;
        for (int age=c.start;age<=solar::endMyr;age+=10) {
            while (s.ageMyr<age) h.advanceMyr();
            const auto l = light(p,age);
            const auto r = rates(p,c,l,s.water);
            rows << p.body.name << ',' << c.name << ',' << age << ',' << p.starMass << ','
                << p.orbitAU << ',' << l.luminosity << ',' << l.bolometric << ',' << l.xuv << ','
                << s.dose << ',' << h.initial << ',' << s.water << ',' << 9*s.escapedH << ','
                << s.escapedH << ',' << s.retainedO << ',' << p.body.radius << ',' << r.trap.pressure
                << ',' << r.trap.temperature << ',' << r.trap.waterFraction << ',' << r.hydrogenFraction
                << ',' << r.photons << ',' << r.escape << '\n';
        }
    }
    out << rows.str();
    require(bool(out),"early water CSV write failed");
}

// Independent analytic XUV integral at the orbit.
inline double dose(const Planet& p, double start, double age) {
    if (!p.dwarf) return solar::median.fluence(start,age)*p.body.orbitFactor;
    auto integral = [](double t) {
        return 16.81/.29*physics::pow(std::min(300.,t),.29)+.293*std::max(0.,t-300);
    };
    return (integral(age)-integral(start))*solar::secondsMyr;
}

struct Error {
    double dose = 0, inventory = 0, mass = 0;
};

inline Error convergence() {
    Error worst;
    for (const auto& p:planets) for (const auto& c:cases) {
        History h(p,c), half(p,c), quarter(p,c);
        for (int year=c.start+1;year<=solar::endMyr;++year) {
            const auto before = h.state;
            h.advanceMyr();
            half.advanceMyr(2);
            quarter.advanceMyr(4);
            const auto& s = h.state;
            require(s.dose>before.dose && s.water>=0 && s.water<=before.water
                    && s.retainedO>=before.retainedO && s.escapedH>=before.escapedH
                    && (s.water==0)==(s.exhaustedMyr>0),"invalid inventory transition");
            const double mass = std::abs(s.water+s.escapedH+s.retainedO-h.initial)/h.initial;
            require(mass<2e-12 && s.retainedO==8*s.escapedH,"H or O mass imbalance");
            worst.mass = std::max(worst.mass,mass);
            if (year%10) continue;
            const double reference = dose(p,c.start,year);
            require(reference>0 && std::isfinite(reference),"invalid analytic dose");
            const double error = std::abs(s.dose/reference-1);
            worst.dose = std::max(worst.dose,error);
            require(std::abs(quarter.state.dose/reference-1)<=.1*error+1e-10,"XUV integral refinement");
            for (const auto& fine:{half.state,quarter.state})
                worst.inventory = std::max(worst.inventory,std::abs(s.water-fine.water)/h.initial);
        }
    }
    return worst;
}

inline void verify() {
    require(std::abs(saturationPa(200)-.16269)<1e-5,"ice saturation in Pa");
    require(std::abs(solarLuminosity(31.5)-.94816)<1e-4 && solarLuminosity(100)==solar::luminosity(100)
            && solarLuminosity(solar::endMyr)==1,"stellar bolometric track");
    const auto& dwarf = planets.back();
    const auto m = light(dwarf,300);
    require(m.xuv==.293 && m.lymanAlpha==.130 && m.bolometric==877
            && std::abs(light(dwarf,10).xuv-3.2777)<.001,"M dwarf orbital irradiance");
    bool photonLimited = false, trapLimited = false;
    for (const auto& p:planets) {
        History early(p,cases[0]), late(p,cases[1]);
        while (early.state.ageMyr<100) early.advanceMyr();
        require(early.state.dose>0 && early.state.water<early.initial
                && late.state.dose==0 && late.state.water==early.initial,"early exposure control");
        for (double t:{10.,31.5,50.,100.,300.,1000.,4570.}) {
            const auto l = light(p,t);
            const auto air = atmosphere(p.body,l.bolometric,early.initial);
            auto lower = air.surface;
            for (const auto& layer:air.layers) {
                require(layer.temperature>110 && layer.pressure>0 && layer.pressure<lower.pressure
                        && layer.waterFraction>=0 && layer.waterFraction<=lower.waterFraction
                        && layer.waterFraction*layer.pressure<=saturationPa(layer.temperature)*(1+1e-12),
                        "invalid ascending vapour profile");
                lower = layer;
            }
            require(lower.waterFraction==air.trap.waterFraction,"cold trap bypass");
            const auto base = rates(p,cases[0],l,early.initial);
            const auto wet = rates(p,cases[2],l,early.initial);
            const auto unlimited = rates(p,cases[3],l,early.initial);
            require(wet.escape>=base.escape && unlimited.escape>=base.escape,"control ordering");
            photonLimited |= unlimited.escape>base.escape;
            trapLimited |= wet.escape>base.escape;
            const auto dry = rates(p,cases[0],l,0);
            require(dry.escape==0 && dry.hydrogenFraction==0 && dry.photons==0,"dry escape");
        }
    }
    require(photonLimited && trapLimited,"inactive water supply controls");
    // A trace reservoir in the artificial no-trap control is exhausted
    // inside one step. Subsequent irradiation cannot create more hydrogen.
    History trace(planets.front(),cases[2]);
    trace.initial = trace.state.water = 1e8;
    trace.advance(1);
    const auto empty = trace.state;
    trace.advance(1);
    require(empty.exhaustedMyr>10 && empty.exhaustedMyr<=11 && empty.water==0
            && std::abs(9*empty.escapedH/trace.initial-1)<1e-12
            && trace.state.escapedH==empty.escapedH && trace.state.retainedO==empty.retainedO
            && trace.state.dose>empty.dose,"finite reservoir depletion");
    const auto errors = convergence();
    require(errors.dose<1e-5 && errors.inventory<1e-4,"early atmospheric time step too coarse");
    std::ostringstream a,b;
    run(a);
    run(b);
    require(a.str()==b.str(),"early water CSV replay");
}
} // namespace coupled::early

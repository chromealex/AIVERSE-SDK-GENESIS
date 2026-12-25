// Science S4c. Radial finite-volume thermal column with a lumped rocky core.
// SI except Myr. Physical inputs and limits in docs/coupled-ice.md.
#pragma once
#include "../history/Ice.h"
#include <vector>

namespace coupled::interior {
namespace prior = ::history::ice;
using prior::pi;
using prior::water;
using prior::latent;
using prior::conductivity;
using prior::sensible;

inline void check(bool test, const char* message) {
    if (!test) throw std::runtime_error(message);
}

// Inverse IAPWS R14-08(2011), equations 1–4. Branches label coexistence
// with liquid only. No classification of cold solid-solid transitions.
inline double liquidus(double pa) {
    const double p = pa/1e6;
    check(p >= 0 && p <= 2216, "ice: pressure outside Ih, III, V and VI melting curves");
    if (p > 632.4) return 273.31*std::pow(1+(p/632.4-1)/1.07476,1/4.6);
    if (p > 350.1) return 256.164*std::pow(1+(p/350.1-1)/1.18721,1./8);
    if (p > 208.566) return 251.165*std::pow(1+(p/208.566-1)/.299948,1./60);
    double lo = 251.165, hi = 273.16;
    for (int i=0; i<48; ++i) {
        const double t = (lo+hi)/2, u = t/273.16;
        const double meltPa = 611.657*(1+1195393.37*(1-prior::cube(u))+
                                80818.3159*(1-std::pow(u,25.75))+3338.26860*(1-std::pow(u,103.75)));
        if (meltPa > pa) lo = t;
        else hi = t;
    }
    return hi;
}

constexpr double gas = 8.314462618, activation = 59400;
struct Options {
    double nacl = 0, ammonia = 0; // imposed mol/kg solvent
    double eta270 = 1e14;         // ice Ih reference viscosity, Pa s
    bool convection = true;
};

inline double meltK(double pressure, Options o) {
    const double t = liquidus(pressure);
    // Ideal dilute liquidus sensitivity, not a phase diagram for brines.
    return t-(2*o.nacl+o.ammonia)*gas*t*t/latent;
}

inline double viscosity(double t, Options o) {
    return o.eta270*std::exp(activation/gas*(1/t-1./270));
}

struct Rheology { double nu, eta; };
inline Rheology iceFlow(double depth, double surface, double hot, double g, Options o) {
    const double eta = viscosity(hot,o), dt = hot-surface;
    if (!o.convection || dt <= 0 || depth <= 0) return {1,eta};
    const double theta = activation*dt/(gas*hot*hot);
    const double ra = water*g*1.6e-4*dt*prior::cube(depth)/(1.77e-6*eta);
    const double critical = 20.9*std::pow(theta,4);
    if (ra <= critical) return {1,eta};
    const double nu = .53*std::cbrt(ra)*std::pow(theta,-4./3);
    // Continuous onset over a factor of two in Rayleigh number.
    return {1+std::min(1.,ra/critical-1)*(nu-1),eta};
}

// The unresolved cell-scale melt front spans the last 2 K below liquidus.
constexpr double width = 2, mix = 1000, cpRock = 1200, kRock = 4;
inline double melt(double t, double tm) { return std::clamp(1+(t-tm)/width,0.,1.); }
inline double enthalpy(double t, double tm, double surface) {
    return sensible(surface,std::min(t,tm))+latent*melt(t,tm)+4180*std::max(0.,t-tm);
}
inline double capacity(double t, double tm) {
    if (t >= tm) return 4180;
    return 185+7.037*t+(t > tm-width ? latent/width : 0);
}
// Primitive of melt(T). Adding mix*melt(T) to conductivity parameterizes
// vigorous mixing of liquid without introducing an advective water velocity.
inline double mixed(double t, double tm) {
    const double f = melt(t,tm);
    return .5*width*f*f+std::max(0.,t-tm);
}

struct Cell {
    double mass, depth, tm, ihDepth;
    double geometry, faceTm; // conductance geometry and liquidus on outer face
};
struct Column {
    prior::Interior b;
    Options options;
    double rc, capRadius, basalPa;
    std::vector<Cell> cells; // index 0 is the core, increasing outwards

    // Exact hydrostatics for the same two constant densities used in the inventory.
    double pressure(double r) const {
        const double R = b.moon.radius;
        return water*(4*pi/3)*prior::G*(.5*water*(R*R-r*r)+
            (prior::rock-water)*prior::cube(rc)*(1/r-1/R));
    }

    Column(prior::Moon m, Options options_, int count)
        : b(prior::interior(m)), options(options_), rc(m.radius-b.waterDepth), capRadius(rc),
          basalPa(pressure(rc)) {
        const double dr = b.waterDepth/count, R = m.radius;
        if (basalPa > prior::limitPa) {
            double lo=rc, hi=R;
            for (int i=0; i<50; ++i) {
                const double r=(lo+hi)/2;
                if (pressure(r)>prior::limitPa) lo=r;
                else hi=r;
            }
            capRadius=hi;
        }
        // Uniform internal heating in a sphere gives Tmean - Tedge = P/(20 pi k R).
        cells.push_back({b.rockKg,0,0,0,20*pi*rc*kRock,0});
        for (int i=0; i<count; ++i) {
            const double low=rc+i*dr, high=i+1==count ? R : rc+(i+1)*dr;
            const double mid=(low+high)/2, next=i+1==count ? R : high+dr/2;
            cells.push_back({prior::shellMass(high,low), high-low, meltK(pressure(mid),options),
                std::max(0.,high-std::max(low,capRadius)),4*pi*mid*next/(next-mid),
                meltK(pressure(high),options)});
        }
    }
};

using Field = std::vector<double>;
inline Field start(const Column& c) {
    Field t{500}; // prescribed rock start; warm interior, cold outer half
    for (std::size_t i=1; i<c.cells.size(); ++i) {
        const double f = std::min(1.,2*(c.cells.size()-i-.5)/(c.cells.size()-1));
        t.push_back(c.b.moon.surfaceK+f*(c.cells[i].tm-c.b.moon.surfaceK));
    }
    return t;
}

inline Rheology transport(const Column& c, const Field& t) {
    double depth=0, hot=c.b.moon.surfaceK;
    for (std::size_t i=1; i<t.size(); ++i) {
        const auto& cell=c.cells[i];
        if (cell.ihDepth <= 0) continue;
        depth+=cell.ihDepth*(1-melt(t[i],cell.tm));
        hot=std::max(hot,std::min(t[i],cell.tm));
    }
    return iceFlow(depth,c.b.moon.surfaceK,hot,c.b.gravity,c.options);
}

struct Face { double watts, left, right; };
inline Face flux(const Column& c, const Field& t, std::size_t i, double nu) {
    const auto& cell=c.cells[i];
    const double a=t[i], b=i+1<t.size() ? t[i+1] : c.b.moon.surfaceK;
    const double g=cell.geometry;
    if (i==0) return {g*(a-b),g,g};
    const double tm=cell.faceTm;
    const double k=conductivity*(cell.ihDepth>0 ? nu : 1);
    return {g*(k*std::log(a/b)+mix*(mixed(a,tm)-mixed(b,tm))),
            g*(k/a+mix*melt(a,tm)),g*(k/b+mix*melt(b,tm))};
}

inline double energy(const Column& c, const Field& t, std::size_t i) {
    const auto& cell=c.cells[i];
    return cell.mass*(i==0 ? cpRock*t[0] : enthalpy(t[i],cell.tm,c.b.moon.surfaceK));
}

struct Row { double lower, diag, upper, rhs; };
struct Work {
    Field old, guess;
    std::vector<Row> mat;
    explicit Work(const Column& c) : old(c.cells.size()), guess(old.size()), mat(old.size()) {}
};

// Residual in watts for each volume. Its inner and outer faces have opposite
// signs in adjacent rows. Analytical derivatives give a tridiagonal Jacobian.
inline double residual(const Column& c, const Field& t, Work& w, double dt, double nu) {
    Face prev{};
    double norm=0;
    for (std::size_t i=0; i<t.size(); ++i) {
        const auto& cell=c.cells[i];
        const auto next=flux(c,t,i,nu);
        const double cp=i==0 ? cpRock : capacity(t[i],cell.tm);
        const double rhs=(w.old[i]-energy(c,t,i))/dt+prev.watts-next.watts;
        w.mat[i]={-prev.left,cell.mass*cp/dt+prev.right+next.left,-next.right,rhs};
        norm=std::max(norm,std::abs(rhs));
        prev=next;
    }
    return norm;
}

inline bool advance(const Column& c, Field& t, Work& w, double seconds, double rockW, double tideW) {
    const double nu=transport(c,t).nu;  // lag only the global convective enhancement
    for (std::size_t i=0; i<t.size(); ++i) w.old[i]=energy(c,t,i);
    w.old[0]+=seconds*rockW;
    w.old[1]+=seconds*tideW;
    auto& a=w.mat;
    double norm=residual(c,t,w,seconds,nu);
    const double tolerance=1e-8*(rockW+tideW+1e9);
    for (int iter=0; norm>tolerance && iter<128; ++iter) {
        for (std::size_t i=1; i<a.size(); ++i) {
            const double factor=a[i].lower/a[i-1].diag;
            a[i].diag-=factor*a[i-1].upper;
            a[i].rhs-=factor*a[i-1].rhs;
        }
        double change=0;
        for (std::size_t j=t.size(); j-->0;) {
            change=(a[j].rhs-a[j].upper*change)/a[j].diag;
            w.guess[j]=change;
        }
        double lambda=1;
        for (;;) {
            bool positive=true;
            for (std::size_t i=0; i<t.size(); ++i) {
                t[i]+=lambda*w.guess[i];
                positive=positive && t[i]>0;
            }
            const double trial=positive ? residual(c,t,w,seconds,nu) : INFINITY;
            if (trial < norm) { norm=trial; break; }
            for (std::size_t i=0; i<t.size(); ++i) t[i]-=lambda*w.guess[i];
            lambda*=.5;
            if (lambda<=1e-10) return false;
        }
    }
    if (!(norm<=tolerance)) return false;
    double imbalance=flux(c,t,t.size()-1,nu).watts;
    for (std::size_t i=0; i<t.size(); ++i) imbalance+=(energy(c,t,i)-w.old[i])/seconds;
    check(std::abs(imbalance)<tolerance*t.size(),"interior: missed energy");
    return true;
}
} // namespace coupled::interior

#pragma once
// GPU-TWIN: exempt — small offline geodesic reference grid.
// Boyer–Lindquist radii in GM/c², prograde equatorial circular motion.
// See docs/kerr-orbit.md for the two distinct tidal comparisons.
#include <cmath>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace kerr::orbit {
// IAU 2015 B3 nominal mass parameters, SI. GENESIS mean Earth radius.
inline constexpr double gmSolar = 1.3271244e20, gmEarth = 3.986004e14;
inline constexpr double c = 299792458., radiusEarthM = 6371000.;
inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

struct Result {
    double horizon, isco;
    double dilation = missing;          // dt/dτ
    double orbitalPeriodS = missing;    // coordinate seconds at infinity
    double tidalAcceleration = missing; // m/s², linear centre-to-surface stretch
    double surfaceGravity = 0;          // m/s²
    double rocheRadius = 0;             // Bakala et al. (26), in GM/c²
    bool stable = false;
    bool tideSafe = false;
};

// δ = 1 − a*. Never recover a near-extremal deficit by subtracting
// a rounded input spin from one. The ISCO polynomial in x = sqrt(r) − 1
// has one positive root (one sign change) in 0 < r − 1 <= 5.
inline double isco(double deficit) {
    if (!(deficit>0 && deficit<=1)) throw std::invalid_argument("invalid Kerr spin deficit");
    if (deficit==1) return 6;
    double lo = 0, hi = 5;
    for (int i=0;i<80;++i) {
        const double u = .5*(lo+hi);
        if (u==lo || u==hi) break;
        const double x = u/(1+std::sqrt(1+u));
        if (x*x*x*(4+x)<deficit*(2+8*x+3*deficit)) lo = u;
        else hi = u;
    }
    const double r = 1+.5*(lo+hi);
    if (r==1) throw std::range_error("ISCO indistinguishable from unit radius");
    return r;
}

inline Result evaluate(double massSolar, double spinDeficit, double r,
                       double planetMassEarth=1, double planetRadiusEarth=1) {
    for (double v:{massSolar,r,planetMassEarth,planetRadiusEarth})
        if (!(std::isfinite(v) && v>0)) throw std::invalid_argument("invalid Kerr mass or radius");
    const double limit = isco(spinDeficit);
    Result o{1+std::sqrt(spinDeficit*(2-spinDeficit)),limit};
    const double gm = gmSolar*massSolar, rg = gm/(c*c);
    const double planetGM = gmEarth*planetMassEarth, radius = radiusEarthM*planetRadiusEarth;
    o.surfaceGravity = planetGM/(radius*radius);
    o.rocheRadius = std::cbrt(gm/planetGM)*(radius/rg);
    if (!(std::isfinite(o.rocheRadius) && o.rocheRadius>0
          && std::isfinite(o.surfaceGravity) && o.surfaceGravity>0))
        throw std::range_error("unrepresentable Kerr mass or radius");
    if (r<o.isco) return o; // No unstable or plunging trajectories in this experiment.
    o.stable = r>o.isco;

    const double root = std::sqrt(r), x = (r-1)/(root+1);
    // r^(3/2) − 3 sqrt(r) + 2a*, factored before taking a square root.
    const double d = x*x*(3+x)-2*spinDeficit;
    const double invOmega = r*root+1-spinDeficit;
    o.dilation = invOmega/std::sqrt(r*root*d);
    o.orbitalPeriodS = 2*std::numbers::pi*(rg/c)*invOmega;

    // Ishii, Shibata & Mino (2005), eqs. 137, 142–143 and 148.
    // The negative radial curvature eigenvalue stretches a freely falling
    // pair. This local comparison does not solve a fluid Roche problem.
    const double b2OverR2 = (x+spinDeficit)*(x+spinDeficit)/(root*d);
    const double distance = r*rg;
    o.tidalAcceleration = (2+3*b2OverR2)*(gm/distance)*(radius/distance)/distance;
    if (!(std::isfinite(o.dilation) && o.dilation>0 && std::isfinite(o.orbitalPeriodS)
          && o.orbitalPeriodS>0 && std::isfinite(o.tidalAcceleration) && o.tidalAcceleration>0))
        throw std::range_error("unrepresentable Kerr orbit");
    o.tideSafe = o.stable && o.tidalAcceleration<o.surfaceGravity;
    return o;
}

inline void verify() {
    auto check = [](bool ok,const char* message) {
        if (!ok) throw std::runtime_error(message);
    };
    auto near = [](double a,double b,double tol=1e-12) { return std::abs(a/b-1)<=tol; };

    // Independent Bardeen closed form evaluated at 72 decimal digits.
    constexpr double delta = 1.3e-14;
    check(isco(1)==6 && near(isco(.5),4.233002529530826,2e-15)
          && near(isco(.002),1.2369706551751843,2e-15)
          && near(isco(delta)-1,3.732633059881948e-5,1e-11)
          && near(isco(1e-14)-1,3.420054234911740e-5,1e-11),"Kerr ISCO");
    for (double deficit:{1.,.1,.002,1e-6,1.64e-10,4.5e-11,1.75e-11,1e-12,delta}) {
        const double r = isco(deficit);
        const auto below = evaluate(1e9,deficit,std::nextafter(r,0.));
        const auto at = evaluate(1e9,deficit,r);
        const auto above = evaluate(1e9,deficit,std::nextafter(r,10.));
        check(at.horizon<r && !below.stable && !below.tideSafe && std::isnan(below.dilation)
              && std::isnan(below.orbitalPeriodS) && std::isnan(below.tidalAcceleration)
              && !at.stable && !at.tideSafe && at.dilation>1 && above.stable && above.tideSafe,
              "Kerr marginal orbit classification");
        // At any prograde ISCO (L − aE)^2/r² = 1/3.
        check(near(at.tidalAcceleration/at.surfaceGravity,3*std::pow(at.rocheRadius/r,3)),
              "Kerr tidal tensor at ISCO");
    }

    constexpr double miller = 1.0000379;
    const auto m = evaluate(1e8,delta,miller);
    const auto large = evaluate(1e9,delta,miller);
    check(near(m.horizon-1,1.6124515496597047e-7,1e-9)
          && near(m.dilation,60935.18559605134,1e-11)
          && near(m.orbitalPeriodS,6189.730410325922) && m.stable && !m.tideSafe,
          "Miller orbit clock or tide");
    check(large.dilation==m.dilation && near(large.orbitalPeriodS,10*m.orbitalPeriodS)
          && near(large.tidalAcceleration,.01*m.tidalAcceleration) && large.tideSafe,
          "Kerr mass scaling");
    const auto intermediate = evaluate(2e8,delta,miller);
    check(intermediate.rocheRadius<miller && !intermediate.tideSafe,
          "Bakala radius and local tide are distinct");
    const auto denser = evaluate(2e8,delta,miller,4,1);
    check(denser.tideSafe && denser.tidalAcceleration==intermediate.tidalAcceleration
          && denser.surfaceGravity==4*intermediate.surfaceGravity,"planet self-gravity");

    const auto schwarzschild = evaluate(1e8,1,6);
    check(schwarzschild.horizon==2 && near(schwarzschild.dilation,std::sqrt(2.)),
          "Schwarzschild clock");
    constexpr double far = 1e7;
    const auto weak = evaluate(1e8,.1,far);
    const double seconds = gmSolar*1e8/(c*c*c);
    check(near(weak.dilation-1,1.5/far,1e-6)
          && near(weak.orbitalPeriodS,2*std::numbers::pi*seconds*far*std::sqrt(far),1e-10)
          && near(weak.tidalAcceleration,2*radiusEarthM/(seconds*seconds*far*far*far),1e-6),
          "Kerr weak-field limit");
    for (double bad:{0.,-1.,1.1,missing}) {
        bool rejected = false;
        try { (void)evaluate(1e8,bad,10); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected,"unsupported Kerr spin accepted");
    }
}
} // namespace kerr::orbit

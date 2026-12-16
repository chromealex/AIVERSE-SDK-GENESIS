// GPU-TWIN: exempt — optional offline reference calculation.
// Science S5. CMB-only radiative balance on a prograde equatorial circular orbit.
// The Kerr shadow reduces the local-sky integral to one dimension. Derivation,
// conventions and limits in docs/kerr-radiation.md. No dependency on mass.
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace kerr::radiation {
inline constexpr double cmbK=2.726, pi=3.14159265358979323846;
inline constexpr double sigma=5.670374419e-8, h=6.62607015e-34, c=299792458, kB=1.380649e-23;
inline constexpr double planckNorm=pi*pi*pi*pi/15;

struct Result {
    double fluxWm2, temperatureK; // global mean input and blackbody equilibrium
    double uvWm2, hotK;          // 100–400 nm and hottest sky direction
    double visibleFraction;     // geometric fraction of sky outside the shadow
    double parPhotonsM2S;       // 400–700 nm photons per m² per s before atmosphere
    double shortWm2;            // wavelengths below 100 nm, no dose weighting
};

namespace detail {
inline void check(bool valid,const char* why) {
    if (!valid) throw std::runtime_error(why);
}

// Integral from x to infinity of t^N/(exp(t)-1), x = hc/(lambda k T).
// For x<1 integrate the Bernoulli expansion from zero instead. For x>=1
// integrate each decaying exponential exactly, including the first Wien term.
template<int N> inline double tail(double x) {
    static_assert(N==2 || N==3);
    if (x<1) {
        constexpr double coeff[]={1.,-.5,1./12,0,-1./720,0,1./30240,0,-1./1209600,
                                  0,1./47900160,0,-691./1307674368000.,0,1./74724249600.};
        double low=0;
        for (int i=14;i>=0;--i) low=low*x+coeff[i]/(N+i);
        return (N==3 ? planckNorm : 2.40411380631918857)-x*x*(N==3 ? x : 1)*low;
    }
    if (x>745) return 0;
    const double ratio=std::exp(-x);
    double sum=0,power=ratio;
    for (int i=1;i<=40;++i) {
        const double inv=1./i;
        const double square=x*x+2*inv*(x+inv);
        const double term=power*inv*(N==3 ? x*x*x+3*inv*square : square);
        sum+=term;
        if (term<=1e-16*sum) break;
        power*=ratio;
    }
    return sum;
}

struct Integral {
    double sky=0, total=0, uv=0, par=0, shortwave=0;

    // Integrate an unobscured interval analytically in g = 1/(A+B mu).
    // Only cold caps occur for these circular orbits. Check the Wien tail
    // underflows even at 700 nm before skipping the band calculations.
    void cap(double lo,double hi,double B) {
        if (hi<=lo) return;
        check(h*c/(700e-9*kB*cmbK*hi)>745,"radiation: hot cap outside model");
        const double width=(hi-lo)/(2*B);
        sky+=width/(lo*hi);
        total+=width*(lo*lo+lo*hi+hi*hi)/3;
    }

    void beam(double g,double weight) {
        const double g2=g*g, temperature=cmbK*g, input=weight*g2;
        sky+=weight/g2;
        total+=input;
        const double x=h*c/(400e-9*kB*temperature);
        const double below100=tail<3>(4*x);
        shortwave+=input*below100/planckNorm;
        uv+=input*(tail<3>(x)-below100)/planckNorm;
        par+=input*(tail<2>(x*4/7)-tail<2>(x))/(kB*temperature*planckNorm);
    }
};

// r in GM/c², 1-a* supplied directly. The caller screens for orbital stability.
// order is an even number of Simpson subintervals on the critical photon curve.
// Consumers share the same shadow, angle measure and quadrature nodes.
template<class Accumulator> inline double integrateSky(double spinDeficit,double r,int order,
                                                       Accumulator& integral) {
    check(spinDeficit>=0 && spinDeficit<=1 && r>1 && std::isfinite(r) && order>=4 && order%2==0,
          "radiation: invalid orbit or quadrature");
    const double a=1-spinDeficit, gap=spinDeficit*(2-spinDeficit);
    const double sqrtR=std::sqrt(r), x=(r-1)/(sqrtR+1), r32=r*sqrtR;
    const double delta=(r-1)*(r-1)-gap, D=x*x*(3+x)-2*spinDeficit;
    check(delta>0 && D>0,"radiation: no timelike circular frame");
    const double varpi=std::sqrt(r*r+a*a*(1+2/r));
    const double lapse=std::sqrt(delta)/varpi, drag=2*a/(r*varpi);
    const double beta=(x*((sqrtR+1)*(r+1)-2*a)+spinDeficit*spinDeficit)/
                      (std::sqrt(delta)*(r32+a));
    const double gamma=1/std::sqrt((1-beta)*(1+beta));
    const double A=gamma*(lapse+drag*beta), B=gamma*(lapse*beta+drag);

    // Equatorial prograde and retrograde light rings, written as d = r_ph - 1.
    // Avoid subtracting the horizon radius from a nearly coincident root.
    const double w=(2./3)*std::asin(std::sqrt(.5*spinDeficit));
    const double lo=2*std::sin(w)*(std::sqrt(3.)*std::cos(w)+std::sin(w));
    const double hi=1+2*std::cos(2*w);
    const double third=3-hi-lo;
    const double inv=1/std::sqrt(r32*D); // u^t Omega
    const double pro=(r-1-lo)*(r+sqrtR*std::sqrt(1+lo)+1+lo)/(sqrtR+std::sqrt(1+lo));
    const double gLo=inv*pro, gHi=inv*(r32+(1+hi)*std::sqrt(1+hi));
    check(gLo>0 && B>0,"radiation: orbit inside photon region");
    integral.cap(1/(A+B),gLo,B);
    double gMax=gHi;
    if (r-1>hi) {
        gMax=1/(A-B);
        integral.cap(gHi,gMax,B);
    }

    // The azimuthal photon direction cosine mu fixes both the shift g and
    // lambda=Lz/E. At fixed mu integrate the visible arc around the ring
    // exactly. Transform its remaining measure dmu to dg/(B g²).
    const bool logarithmic=a>.5 && lo>0;
    const double span=logarithmic ? std::log(hi/lo) : 0;
    const double linear=2/std::sqrt(1+lo)+2/std::sqrt(1+hi);
    for (int i=1;i<order;++i) {
        // t=sin²(psi/2) regularizes both endpoints, whose weights vanish.
        const double psi=pi*i/order, sine=std::sin(.5*psi), t=sine*sine;
        double d,left,right,derivative;
        if (logarithmic) {
            left=lo*std::expm1(span*t)/a;
            right=-hi*std::expm1(-span*(1-t))/a;
            d=lo+a*left;
            derivative=span*d/a;
        } else {
            // z=(d-2)/a remains regular in the Schwarzschild limit.
            left=linear*t;
            right=linear*(1-t);
            d=lo+a*left;
            derivative=linear;
        }
        // left=(d-lo)/a, right=(hi-d)/a. The shift is linear in lambda.
        const double diff=left*(d+lo+(lo==0 ? 0 : 2*gap/(lo*d)));
        const double g=inv*(pro+diff);
        const double dg=2*inv*(d+gap/(d*d))*derivative;
        const double p=1+d;
        const double q=p*p*p*left*right*(d-third)/(d*d); // critical Carter Q/E²
        // At criticality R(r)=(r-p)² times the positive factor below.
        const double factor=(r-1)*(r+3+2*d)+d*d+4*gap*p/(d*d);
        const double angle=std::atan2(std::sqrt(delta*q),(d-(r-1))*std::sqrt(factor));
        const double simpson=(i%2 ? 4. : 2.)/(3.*order);
        integral.beam(g,simpson*.5*std::sin(psi)*dg*angle/(2*B));
    }
    return gMax;
}
} // namespace detail

inline Result evaluate(double spinDeficit,double r,int order=1024) {
    detail::Integral integral;
    const double gMax=detail::integrateSky(spinDeficit,r,order,integral);
    const double base=sigma*cmbK*cmbK*cmbK*cmbK;
    return {base*integral.total,cmbK*std::sqrt(std::sqrt(integral.total)),
            base*integral.uv,cmbK*gMax,integral.sky,base*integral.par,base*integral.shortwave};
}

inline void verify() {
    using detail::check;
    const auto relative=[](double a,double b) { return std::abs(a/b-1); };
    const double base=sigma*std::pow(cmbK,4);
    // Schwarzschild: integrate the known static capture cone after an
    // azimuthal boost. No spherical photon curve is needed for this check.
    for (double r : {6.,10.,30.}) {
        const double f=1-2/r, speed2=1/(r-2);
        const double z=std::sqrt(1-27*f/(r*r));
        const double visible=.5*(1+z/std::sqrt(1-speed2+speed2*z*z));
        const double flux=base*(.5*(1+z)+.25*speed2*(2./3+z-z*z*z/3))/
                          ((1-speed2)*f*f);
        const auto q=evaluate(1,r);
        check(relative(q.fluxWm2,flux)<1e-9 && std::abs(q.visibleFraction-visible)<1e-9,
              "radiation: moving Schwarzschild frame");
    }
    const auto far=evaluate(1,1e6);
    check(relative(far.temperatureK,cmbK)<2e-6 && far.visibleFraction>.99999,
          "radiation: distant isotropic bath");
    // Leading near-horizon moment for 1-a = O((r-1)^3), derived in the note.
    const double eps=.00004;
    const auto near=evaluate(1e-14,1+eps);
    check(relative(near.fluxWm2*eps*eps/base,208./9+21*std::sqrt(3.)/pi)<1e-4 &&
          relative(near.hotK*eps/cmbK,6*std::sqrt(3.))<1e-4,"radiation: extremal asymptote");

    // Integrate an independent dimensionless Planck spectrum directly,
    // crossing the small-x series boundary for both moments.
    for (double lo : {.03,.7,2.,12.}) {
        constexpr int count=1024;
        const double hi=4*lo, step=(hi-lo)/count;
        double photons=0, energy=0;
        for (int i=0;i<=count;++i) {
            const double x=lo+i*step;
            const double y=step/3*(i==0 || i==count ? 1 : i%2 ? 4 : 2)*x*x/std::expm1(x);
            photons+=y;
            energy+=x*y;
        }
        check(relative(detail::tail<3>(lo)-detail::tail<3>(hi),energy)<1e-7 &&
              relative(detail::tail<2>(lo)-detail::tail<2>(hi),photons)<1e-7,
              "radiation: Planck band integrals");
    }
    for (double r : {1.0000379,1.00042,1.00057,1.0009,1.016,1.3,4.,5.,10.}) {
        const auto q=evaluate(1.3e-14,r), fine=evaluate(1.3e-14,r,2048);
        const double photonFloor=q.parPhotonsM2S*h*c/700e-9;
        check(q.visibleFraction>0 && q.visibleFraction<=1 && q.temperatureK<q.hotK &&
              q.shortWm2>=0 && q.uvWm2>=0 && photonFloor>=0 &&
              q.shortWm2+q.uvWm2+photonFloor<=q.fluxWm2 &&
              relative(q.fluxWm2,sigma*std::pow(q.temperatureK,4))<1e-12,
              "radiation: spectrum or energy balance");
        check(relative(q.fluxWm2,fine.fluxWm2)<1e-7 &&
              std::abs(q.visibleFraction-fine.visibleFraction)<1e-7 &&
              std::abs(q.shortWm2-fine.shortWm2)+std::abs(q.uvWm2-fine.uvWm2)+
              std::abs(q.parPhotonsM2S-fine.parPhotonsM2S)*h*c/400e-9 < 1e-7*q.fluxWm2,
              "radiation: angular quadrature");
    }
}

} // namespace kerr::radiation

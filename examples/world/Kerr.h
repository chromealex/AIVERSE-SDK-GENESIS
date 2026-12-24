#pragma once
// A black hole that turns (Kerr), for somebody who moves straight down and whom the space itself carries around: angular momentum 0.
// Only formulas. Lengths in M=GM/c2, r and the angle from the axis are those of Boyer and Lindquist, a=0..1 is the spin.
//
//   Kerr k(.9, 0);  k.rim                 // the horizon, 1+sqrt(1-a2); y=r-rim everywhere below, so that nothing drowns in rounding beside it
//   k.lapse(y)                            // own seconds of one who hangs there in one far away
//   k.river(y)                            // speed c of free fall from rest far away, past those who hang (Doran 2000): 1 at the horizon
//   k.gain(y)                             // dr of a step of 1 measured by their ruler, over the lapse
//
// With S=r2+a2cos2, D=r2-2r+a2=y(y+d), A=(r2+a2)2-a2 D sin2: lapse2=S D/A, river2=2r(r2+a2)/A, gain=sqrt(A)/S. Along the way
//   dr/dt = gain (sinh n - river cosh n)      dn/dt = push + gain river' sinh n      E = cosh n - river sinh n, kept while push=0
// where n=atanh(v), v outwards against that free fall. Free fall from rest far away keeps its angle from the axis exactly; any other way
// keeps it on the axis and at the equator, and elsewhere a weak push aside holds it there: it changes nothing in the two lines above.
// a=0 is Schwarzschild: rim 2, river sqrt(2/r), gain 1. Below rim-d, the inner horizon, the formulas are not to be believed: that place is unstable.
#include <algorithm>
#include <cmath>

namespace genesis::world {

struct Kerr {
    double a=0, c2=1, s2=0, d=2, rim=2;
    Kerr() = default;
    /// cos: of the angle between the axis and the way.
    explicit Kerr(double spin, double cos=0) : a(std::clamp(spin,0.,1-1e-15)), c2(std::min(cos*cos,1.)), s2(1-c2), d(2*std::sqrt((1-a)*(1+a))), rim(1+d/2) {}

    double S(double y) const { const double r=rim+y; return r*r+a*a*c2; }
    double D(double y) const { return y*(y+d); }
    double A(double y) const { const double r=rim+y, q=r*r+a*a; return q*q-a*a*s2*D(y); }
    double river(double y) const { const double r=rim+y; return std::sqrt(2*r*(r*r+a*a)/A(y)); }
    double slope(double y) const {       // d river/dr
        const double r=rim+y, q=r*r+a*a; return river(y)/2*((3*r*r+a*a)/(r*q)-(4*r*q-a*a*s2*(2*y+d))/A(y));
    }
    double gain(double y) const { return std::sqrt(A(y))/S(y); }
    double lapse(double y) const { return y>0 ? std::sqrt(S(y)*D(y)/A(y)) : 0; }
    /// Where the lapse is that.
    double at(double lapse) const {
        double y=1; for(int i=0;i<60;++i) { const double q=lapse*lapse*A(y)/S(y), was=y; y=2*q/(d+std::sqrt(d*d+4*q)); if(y>1 || std::fabs(y-was)<=1e-15*y) break; }
        for(int i=0;i<60;++i) { const double k=std::log(lapse/this->lapse(y))/(pull(y)*std::sqrt(S(y)/D(y))*y); y*=std::exp(std::clamp(k,-1.,1.)); if(std::fabs(k)<1e-15) break; }
        return y;
    }
    /// n of one who hangs: atanh(river), but exact beside the horizon.
    double still(double y) const { return std::log((1+river(y))/lapse(y)); }
    double energy(double y, double n) const { return std::cosh(n)-river(y)*std::sinh(n); }
    /// Turns of the hole's space, radians in M of the far clock: whoever hangs goes round with it.
    double drag(double y) const { return 2*a*(rim+y)/A(y); }
    /// Share of the pull that is felt when hanging, c2/M: along the way, and with the part aside.
    double pull(double y) const { const double r=rim+y, q=r*r+a*a; return .5*std::sqrt(D(y)/S(y))*((2*y+d)/D(y)+2*r/S(y)-(4*r*q-a*a*s2*(2*y+d))/A(y)); }
    double weight(double y) const { const double aside=a*a*std::sqrt(c2*s2/S(y))*(D(y)/A(y)-1/S(y)); return std::hypot(pull(y),aside); }
    /// Weight times lapse at the horizon: 1/4 without spin, 0 at the greatest one.
    double surface() const { return d/2/(rim*rim+a*a); }
    /// By a ruler from the horizon, along the way.
    double height(double y) const {
        if(y<=0) return 0;
        const double top=std::asinh(std::sqrt(y/d)); constexpr int N=200; double sum=0;
        for(int i=0;i<=N;++i) { const double q=std::sinh(top*i/N); sum+=(i==0 || i==N ? 1 : i%2 ? 4 : 2)*std::sqrt(S(d*q*q)); }
        return 2*sum*top/(3*N);
    }
    /// How much later light from far away comes to y than to x, both over the horizon.
    double late(double x, double y) const {
        const double w=std::log1p((y-x)*d/(x*(y+d))), mid=d/std::expm1((std::log1p(d/x)+std::log1p(d/y))/2);
        return (std::sqrt(A(x))+4*std::sqrt(A(mid))+std::sqrt(A(y)))/6*w/d;
    }
    /// The strongest stretch, 1/M2, for one of that energy who moves along the way: 2/r3 without spin, (2+3a2E2/r2)/r3 at the equator (Marck 1983).
    double tide(double y, double e=1) const {
        const double r=rim+y, p=a*std::sqrt(c2), q=r*r+p*p, q3=q*q*q, re=(r*r*r-3*r*p*p)/q3, im=(3*r*r*p-p*p*p)/q3, u2=a*a*e*e*s2/S(y), k=1+u2;
        return re/2+std::hypot(1.5*(k+u2)*re,3*std::sqrt(k*u2)*im);
    }
    /// The outermost r with that much stretch; 0: nowhere outside the inner horizon.
    double breaks(double stretch) const {
        const double low=std::max(rim-d,1e-4); double r=std::max(2*std::cbrt(5/stretch),low);
        while(r>low && tide(r-rim)<stretch) r*=.995;
        return r>low ? r : 0;
    }
    /// Own time down to r=low, engine off, falling already.
    double left(double y, double e, double low) const {
        const double l=low-rim, w=y-l; if(w<=0) return 0; constexpr int N=600; double sum=0; const double half=std::acos(-1.)/2;
        for(int i=0;i<N;++i) { const double f=(i+.5)/N*half, s=std::sin(f), x=l+w*s*s; sum+=S(x)/std::sqrt(std::max(e*e*A(x)-S(x)*D(x),1e-300))*2*w*s*std::cos(f)*half/N; }
        return sum;
    }

    // ---- orbits in the plane of the equator, the way the hole turns
    /// The last steady one (Bardeen, Press, Teukolsky 1972).
    double steady() const { const double z=1+std::cbrt((1-a)*(1+a))*(std::cbrt(1+a)+std::cbrt(1-a)), w=std::sqrt(3*a*a+z*z); return 3+w-std::sqrt((3-z)*(3+z+2*w)); }
    /// Seconds far away in one of a planet there.
    double orbit(double r) const { const double q=std::pow(r,-1.5); return (1+a*q)/std::sqrt(1-3/r+2*a*q); }
};

} // namespace genesis::world

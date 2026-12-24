#pragma once
// Light around a black hole that turns (Kerr), for an eye that moves in any way along the radius, also inside the horizon. Numbers only;
// Holes.h follows the same rays on the video card with kKerrGlsl below, Hole.h is the hole that does not turn, with its tables.
//
//   kerr::Eye eye(a, r, y, v);                // a: 0..1; r: Boyer and Lindquist, GM/c2; y: cosine between the eye and the axis
//   eye.ray(k)                                // k: where one looks: towards the centre, along the axis (up), the way the hole turns
//   eye.sky(ray)                              // does light of the sky come from there, and from where
//
// v is counted from somebody who falls freely from far away without a turn of their own, starting at rest (Doran's coordinates): 0 is that
// fall, outward is positive; hover(a,r,y) hangs still, carried round by the hole. The longitude is the one that stays the same all along such
// a fall, so that nothing here is special at the horizon.
//
// A ray in Mino's time is smooth everywhere: u=1/r goes by a polynomial; the direction n seen from the centre moves on a sphere as if
// pulled by a2E2(n.y)2/2; and the hole carries the longitude along (Carter 1968, Mino 2003). Rays are followed from the eye backwards.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace genesis::world::kerr {
inline constexpr double kPi=3.14159265358979323846, kMost=.9999;       // as far as single precision draws it; a hole that eats gas stops at .998 (Thorne 1974)

inline double horizon(double a) { return 1+std::sqrt(std::max(1-a*a,0.)); }
/// Nothing here holds within the second horizon, and nobody knows what is there: an eye stays outside of it.
inline double inner(double a) { return std::max(1.02*(1-std::sqrt(std::max(1-a*a,0.))),1e-2); }
/// The last steady circle of gas that goes the way the hole turns (Bardeen, Press and Teukolsky 1972).
inline double steady(double a) {
    const double x=1+std::cbrt(1-a*a)*(std::cbrt(1+a)+std::cbrt(1-a)), y=std::sqrt(3*a*a+x*x); return 3+y-std::sqrt((3-x)*(3+x+2*y));
}
/// Energy and turn of a gram of gas on a circle in the plane of the hole.
struct Orbit { double energy, turn; };
inline Orbit circle(double a, double r) { const double q=std::pow(r,-1.5), k=std::sqrt(std::max(1-3/r+2*a*q,1e-9)); return {(1-2/r+a*q)/k,std::sqrt(r)*(1-2*a*q+a*a/(r*r))/k}; }

struct V3 { double x=0,y=0,z=0; };
inline V3 operator+(V3 a, V3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V3 operator*(V3 a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double dot(V3 a, V3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }

/// One ray at one place: E and L far away, Carter's constant as K; u, n and their pace; turn: how far the hole has carried it round.
struct Ray {
    double E=1, L=0, K=0, u=0, du=0; V3 n, dn; double turn=0;
};

inline double carried(double a, const Ray& s, double u, double du) {
    const double q=1+a*a*u*u, p=s.E*q-a*s.L*u*u, w=std::sqrt(2*std::max(u,0.)/q);
    return a*s.E-(du<0 ? a*(p*p+2*u*u*u*s.K)/(q*(p-w*du)) : a*(p+w*du)/std::max(1-2*u+a*a*u*u,1e-9));
}
/// One step of Runge and Kutta.
inline void step(double a, Ray& s, double h) {
    struct D { double u,du; V3 n,dn; double t; };
    const auto f=[&](double u, double du, V3 n, V3 dn) {
        const double q=1+a*a*u*u, p=s.E*q-a*s.L*u*u, g=a*a*s.E*s.E*n.y; V3 pull=n*(-dot(dn,dn)-g*n.y); pull.y+=g;
        return D{du,2*u*a*(a*s.E-s.L)*p-s.K*u*(1-3*u+2*a*a*u*u),dn,pull,carried(a,s,u,du)};
    };
    const D k1=f(s.u,s.du,s.n,s.dn), k2=f(s.u+h/2*k1.u,s.du+h/2*k1.du,s.n+k1.n*(h/2),s.dn+k1.dn*(h/2)), k3=f(s.u+h/2*k2.u,s.du+h/2*k2.du,s.n+k2.n*(h/2),s.dn+k2.dn*(h/2)), k4=f(s.u+h*k3.u,s.du+h*k3.du,s.n+k3.n*h,s.dn+k3.dn*h);
    s.u+=h/6*(k1.u+2*k2.u+2*k3.u+k4.u); s.du+=h/6*(k1.du+2*k2.du+2*k3.du+k4.du); s.turn+=h/6*(k1.t+2*k2.t+2*k3.t+k4.t);
    s.n=s.n+(k1.n+k2.n*2+k3.n*2+k4.n)*(h/6); s.dn=s.dn+(k1.dn+k2.dn*2+k3.dn*2+k4.dn)*(h/6);
}

struct Seen { bool sky=false; V3 from; double shift=1; };

class Eye {
public:
    /// Not from right over the pole: there the rim of the shadow has one light instead of a row of them. Speeding away it comes nearer to c than Hole.h may.
    Eye(double a, double r, double y, double v) : a_(std::clamp(a,0.,kMost)), r_(std::max(r,inner(std::clamp(a,0.,kMost)))), y_(std::clamp(y,-.99999,.99999)), v_(std::clamp(v,-.999999,1-1e-10)) {
        const double q=r_*r_+a_*a_, flat=1-y_*y_; delta_=q-2*r_; sigma_=r_*r_+a_*a_*y_*y_; area_=q*q-delta_*a_*a_*flat;
        beta_=std::sqrt(2*r_*q/area_); gamma_=1/std::sqrt(1-v_*v_); omega_=2*a_*r_/area_; round_=std::sqrt(area_/sigma_);
    }
    double a() const { return a_; }
    double r() const { return r_; }
    double beta() const { return beta_; }
    /// The same share of c hangs here (above the horizon only).
    static double hover(double a, double r, double y) { return r>horizon(a) ? Eye(a,r,y,0).beta_ : 1; }

    /// Of light that comes from where one looks: along: to the centre, up: towards +Y along the meridian, on: the way the hole turns. Unit vector.
    /// E=base+slope along - drag on: energy far away of light seen here with energy 1.
    double base() const { return gamma_*(1-beta_*v_); }
    double slope() const { return gamma_*(v_-beta_); }
    double drag() const { return omega_*flat()*round_; }           // of `on` over sin
    double pace0() const { return std::sqrt(area_)*gamma_*(v_-beta_)/(r_*r_); }        // of u'
    double pace1() const { return std::sqrt(area_)*gamma_*(1-beta_*v_)/(r_*r_); }
    double polar() const { return std::sqrt(sigma_); }
    double round() const { return round_; }
    double flat() const { return std::sqrt(std::max(1-y_*y_,0.)); }

    /// The eye stands at longitude 0: n=(sin,cos,0), the hole turns from +Z... to +X as the right hand about +Y.
    Ray ray(double along, double up, double on) const {
        Ray s; const double f=flat(); s.L=-round_*f*on; s.E=base()+slope()*along+omega_*s.L; s.u=1/r_; s.du=pace0()+pace1()*along;
        s.n={0,y_,f}; const V3 north{0,f,-y_}, east{1,0,0};          // east = Y x n
        s.dn=north*(polar()*up)+east*(round_*on);
        s.K=dot(s.dn,s.dn)-a_*a_*s.E*s.E*y_*y_-2*a_*s.L*s.E+a_*a_*s.E*s.E;
        return s;
    }
    static double pace(const Ray& s, double fine) { return fine/(std::sqrt(dot(s.dn,s.dn))+3*std::fabs(s.du)); }
    Seen sky(Ray s, double fine=.03) const {
        Seen out; if (!(s.E>1e-9)) return out; out.shift=1/s.E; const double end=1/horizon(a_);
        for (int i=0;i<100000;++i) {
            double h=pace(s,fine); const bool last=s.du<0 && -s.u/s.du<h; if (last) h=-s.u/s.du;
            step(a_,s,h);
            if (last && std::fabs(s.u)<1e-10) { const double c=std::cos(s.turn), k=std::sin(s.turn); out.sky=true; const V3 n=s.n*(1/std::sqrt(dot(s.n,s.n))); out.from={n.x*c+n.z*k,n.y,n.z*c-n.x*k}; return out; }
            if (s.u<0) { step(a_,s,-s.u/s.du); continue; }
            if (s.du>0 && s.u>=end*(1-1e-6)) return out;
        }
        return out;
    }

    /// The rim of the shadow: light that goes round and round at one distance p. Angle from the centre for every direction around it; the
    /// columns go once round, 0 is `on` (the way the hole turns), a quarter `up`.
    static constexpr int kRim=256;
    const std::array<double,kRim>& rim() const { return rim_; }
    /// The mean of it all round; after edge().
    double half() const { double s=0; for (double a:rim_) s+=a; return s/kRim; }
    void edge() {
        // Distances of such light: between the circles with and against the turn.
        const double p0=2*(1+std::cos(2./3*std::acos(-a_))), p1=2*(1+std::cos(2./3*std::acos(a_))); constexpr int N=512; std::vector<std::pair<double,double>> all;
        struct Round { double turn, height; };        // L/E of such light and the square of its pace along the meridian here
        const auto light=[&](double p) {
            const double xi=(p*p*(3-p)-a_*a_*(p+1))/(a_*(p-1)), eta=p*p*p*(4*a_*a_-p*(p-3)*(p-3))/(a_*a_*(p-1)*(p-1)), f=flat(); return Round{xi,eta+a_*a_*y_*y_-(f>1e-9 ? xi*xi*y_*y_/(f*f) : 0)};
        };
        const auto tall=[&](double p) { return light(p).height>=0; };
        const auto put=[&](double p) {
            const auto [xi,T]=light(p); const double f=flat(); if (T<0) return;
            const double kf=f>1e-9 ? xi/(round_*f) : 0, kt=std::sqrt(T/sigma_), X=1-omega_*xi, S=kf*kf+kt*kt;
            const double root=std::sqrt(std::max(X*X*beta_*beta_+(1-beta_*beta_)*(X*X-S),0.)), sign=r_>p ? 1. : -1.;
            // of the light's way, seen by the one who falls: k along the radius, w its energy; X=w-beta k
            const double up=X*beta_+sign*root, k=std::fabs(1-beta_*beta_)>1e-7 && !(sign<0 && X*beta_>0) ? up/(1-beta_*beta_) : (X*X-S)/(-X*beta_+sign*root), w=X+beta_*k; if (!(w>0)) return;
            const double kr=gamma_*(k-v_*w), side=std::sqrt(S), angle=std::atan2(side,kr);
            const double at=std::atan2(kt,-kf); all.emplace_back(at,angle);        // one looks against the light
        };
        if (a_<1e-4) return;
        // An eye off the plane of the hole does not see all of them: the ends of what it sees are found exactly.
        const auto at=[&](int i) { return (p0+p1)/2-(p1-p0)/2*std::cos(kPi*i/N); };
        for (int i=0;i<=N;++i) {
            put(at(i)); if (!i || tall(at(i-1))==tall(at(i))) continue;
            double in=tall(at(i)) ? at(i) : at(i-1), out=tall(at(i)) ? at(i-1) : at(i); for (int k=0;k<50;++k) { const double m=(in+out)/2; (tall(m) ? in : out)=m; }
            for (int k=0;k<12;++k) put(in+(at(i)-at(i-1))*(tall(at(i)) ? 1 : -1)*std::pow(.25,k+1));
            put(in);
        }
        std::sort(all.begin(),all.end()); if (all.empty()) return;
        for (int i=0;i<kRim;++i) {
            double at=2*kPi*i/kRim; if (at>kPi) at=2*kPi-at;          // the same above and below
            auto hi=std::lower_bound(all.begin(),all.end(),std::pair<double,double>{at,-1.}); 
            if (hi==all.begin()) rim_[std::size_t(i)]=all.front().second; else if (hi==all.end()) rim_[std::size_t(i)]=all.back().second;
            else { const auto lo=hi-1; const double t=(at-lo->first)/std::max(hi->first-lo->first,1e-12); rim_[std::size_t(i)]=lo->second+(hi->second-lo->second)*t; }
        }
    }
private:
    double a_, r_, y_, v_, delta_=0, sigma_=1, area_=1, beta_=0, gamma_=1, omega_=0, round_=1;
    std::array<double,kRim> rim_{};
};

/// What the gas does to the light it sends: its frequency far away over its own. Outside of steady(a) circles, inside a fall from the last one.
/// in: the light goes towards the hole.
inline double gas(double a, double r, double E, double L, double K, bool in) {
    const double last=steady(a), q=std::pow(r,-1.5);
    if (r>=last) return std::sqrt(std::max(1-3/r+2*a*q,1e-9))/std::max(E*(1+a*q)-q*L,1e-9)*E;
    const auto o=circle(a,last); const double A=r*r+a*a, D=A-2*r, P=E*A-a*L, G=o.energy*A-a*o.turn, k=(o.turn-a*o.energy), R=std::sqrt(std::max(P*P-D*K,0.)), S=std::sqrt(std::max(G*G-D*(k*k+r*r),0.));
    // Light that falls beside the gas: the difference of two large numbers, written without it.
    const double both=in ? (P*P*(k*k+r*r)+G*G*K-D*K*(k*k+r*r))/std::max(P*G+R*S,1e-12) : (P*G+R*S)/std::max(D,1e-9);
    return E*r*r/std::max(both-(L-a*E)*k,1e-9);
}
} // namespace genesis::world::kerr

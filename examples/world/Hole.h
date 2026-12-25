#pragma once
// Light around a black hole that does not turn (Schwarzschild), for an eye that moves in any way along the radius, also inside
// the horizon. No renderer here, only numbers; Holes.h draws them, Fall.h moves the eye.
//
//   hole::Eye eye(r, v);                 // r in GM/c2: 2 is the horizon, 3 the circle of light, 6 the last steady orbit
//   eye.edge()                           // half the angle of the shadow
//   const auto s=eye.look(a);            // a: radians between the way one looks and the way to the centre
//   s.sky, s.turn, s.shift               // does light of the sky come from there, from where, how much bluer it is
//
// v is counted from somebody who falls freely from far away, starting at rest (Painleve, Gullstrand): 0 is that fall, outward is
// positive, in shares of c. hover(r) hangs still and exists only above 2. Every engine between them is a v between them, on both
// sides of the horizon, which is why nothing in these formulas is special at 2.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace genesis::world::hole {
inline constexpr double kPi=3.14159265358979323846, kCritical=5.196152422706632;      // 3 sqrt 3: light passing closer never leaves

inline double hover(double r) { return r>2 ? std::sqrt(2/r) : 1; }

/// The way of one ray, u=1/r over the angle at the centre: u''=3u2-u. Goes on until it is out at infinity; returns the angle.
inline double out(double u, double du) {
    double angle=0;
    for (int i=0;i<20000;++i) {
        double h=.03/(1+std::sqrt(u)); const bool last=du<0 && -u/du<h; if (last) h=-u/du;
        const auto f=[](double x) { return x*(3*x-1); };
        const double k1=f(u), l1=du, k2=f(u+h/2*l1), l2=du+h/2*k1, k3=f(u+h/2*l2), l3=du+h/2*k2, k4=f(u+h*l3), l4=du+h*k3;
        u+=h/6*(l1+2*l2+2*l3+l4); du+=h/6*(k1+2*k2+2*k3+k4); angle+=h;
        if (last && std::fabs(u)<1e-12) break;
        if (u<=0) { angle-=u/du; break; }
        if (du>0 && u>1./3) break;        // so close to the critical ray that the rounding decides: many turns either way
    }
    return angle;
}

struct Seen {
    bool sky=false;         // light from far away; false: the shadow, only a disc in front of it may shine
    double turn=0;          // sky: angle at the centre between the eye and the place the light comes from. Shadow: how far the ray turned from infinity to the eye
    double shift=1;         // seen frequency over the one far away
    double b=0;             // passes the centre at this distance as seen from far away, GM/c2
};

class Eye {
public:
    Eye(double r, double v) : r_(std::max(r,1e-3)), v_(std::clamp(v,-.999999,.999999)), beta_(std::sqrt(2/r_)), gamma_(1/std::sqrt(1-v_*v_)) {
        // The rim of the shadow is the light that circles at 3: r sin a = critical * energy(a).
        const double p=kCritical*gamma_*(v_-beta_), q=kCritical*gamma_*(1-beta_*v_), d=std::atan2(p,r_), s=std::asin(std::clamp(q/std::hypot(r_,p),-1.,1.));
        edge_=std::clamp(r_>=3 ? d+s : d+kPi-s,0.,kPi);
    }
    double r() const { return r_; }
    double v() const { return v_; }
    double edge() const { return edge_; }
    /// Energy far away of light seen here with energy 1. Below zero for light that cannot have come from there.
    double energy(double a) const { return base()+slope()*std::cos(a); }
    double base() const { return gamma_*(1-beta_*v_); }
    double slope() const { return gamma_*(v_-beta_); }
    /// Its motion along the radius, outward positive.
    double radial(double a) const { return gamma_*(std::cos(a)*(1-beta_*v_)+v_-beta_); }

    Seen look(double a) const {
        Seen s; a=std::clamp(a,0.,kPi); s.sky=a>edge_; const double e=energy(a), side=r_*std::sin(a), p=radial(a);
        if (!(e>1e-9)) return s;
        s.shift=1/e; s.b=side/e;
        if (side<1e-9*r_ || (!s.sky && r_<3 && s.b>=kCritical)) return s;       // the second: light that never gets out past 3
        // Beyond the rim or a hair inside of it the same ray: its ways out of the picture differ.
        if (r_>=1.5) { s.turn=out(1/r_,(s.sky ? p : -std::fabs(p))/side); return s; }
        // Deep inside everything goes one way, and b would drown in u3: there the angle is a plain integral, over the root of the radius.
        const double q=1/(s.b*s.b), w0=std::sqrt(r_), w1=std::sqrt(1.5), h=(w1-w0)/32; double sum=0;
        for (int i=0;i<=32;++i) { const double w=w0+h*i, w2=w*w; sum+=(i%32 ? i%2 ? 4 : 2 : 1)*2/std::sqrt(2-w2+w2*w2*w2*q); }
        s.turn=sum*h/3+out(1/1.5,-std::sqrt(q-1/2.25+2/3.375));
        return s;
    }
private:
    double r_, v_, beta_, gamma_, edge_=0;
};

// ---- tables for the video card. Both keep steps small beside the rim, where the light turns more and more.

/// For one eye: turn over the angle a. Row 0 the shadow from the rim to the centre, row 1 the sky from the rim to the point behind.
/// A texel: turn, its slope over the column 0..1, the angle from the eye back to infinity on its own side (sky, outside 3; else 1e3), 0. The column of an angle is column().
struct Rays {
    static constexpr int kWidth=384;
    double edge=0, narrow=0, reach[2]{};        // |a-edge| = narrow (exp(column reach)-1)
    std::vector<float> texels;

    double column(int row, double a) const { return std::log1p(std::fabs(a-edge)/narrow)/reach[row]; }
    double angle(int row, double column) const { return edge+(row ? 1 : -1)*narrow*std::expm1(column*reach[row]); }
    void make(const Eye& eye) {
        edge=eye.edge(); const double fast=std::fabs(std::cos(edge)/std::sin(edge)+eye.slope()*std::sin(edge)/eye.energy(edge));     // of ln b over the angle: near the centre a hair beside the rim is another world
        narrow=std::max(.02*std::min({edge,kPi-edge,1/std::max(fast,1e-9)}),1e-9); texels.assign(std::size_t(kWidth)*8,0);
        const double wide[2]{edge,kPi-edge};
        for (int row=0;row<2;++row) {
            reach[row]=std::log1p(std::max(wide[row],1e-9)/narrow); std::vector<double> t(kWidth), back(kWidth,1e3);
            for (int i=0;i<kWidth;++i) {
                const double a=angle(row,std::max(double(i),.05)/(kWidth-1));       // the rim itself turns for ever
                t[std::size_t(i)]=eye.look(row ? std::min(a,kPi-1e-9) : std::max(a,1e-7*edge)).turn;
                if (row && eye.r()>3.01) { const double b=std::min(a,kPi-1e-9), e=eye.energy(b); if (e>1e-9) back[std::size_t(i)]=out(1/eye.r(),-eye.radial(b)/(eye.r()*std::sin(b))); }
            }
            for (int i=0;i<kWidth;++i) {
                const int l=std::max(i-1,0), m=std::min(i+1,kWidth-1); auto* x=&texels[(std::size_t(row)*kWidth+std::size_t(i))*4];
                x[0]=float(t[std::size_t(i)]); x[1]=float((t[std::size_t(m)]-t[std::size_t(l)])/(m-l)*(kWidth-1)); x[2]=float(back[std::size_t(i)]);
            }
        }
    }
};

/// The other way round, for stars: the angle a at which light from `turn` is seen. Turns up to one circle: the star itself and its first
/// image on the other side. A texel: ln((a-edge)/narrow+1), its slope over the column.
struct Images {
    static constexpr int kWidth=512;
    std::vector<float> texels;
    void make(const Rays& rays) {
        texels.assign(std::size_t(kWidth)*4,0); const auto* t=&rays.texels[std::size_t(Rays::kWidth)*4]; std::vector<double> y(kWidth); int k=Rays::kWidth-1;
        for (int i=0;i<kWidth;++i) {
            const double want=2*kPi*i/(kWidth-1); while (k>1 && t[(k-1)*4]<want) --k;
            const double a=t[k*4], b=t[(k-1)*4]; y[std::size_t(i)]=(k-(b>a ? std::clamp((want-a)/(b-a),0.,1.) : 0))/(Rays::kWidth-1)*rays.reach[1];
        }
        for (int i=0;i<kWidth;++i) { const int l=std::max(i-1,0), m=std::min(i+1,kWidth-1); texels[std::size_t(i)*4]=float(y[std::size_t(i)]); texels[std::size_t(i)*4+1]=float((y[std::size_t(m)]-y[std::size_t(l)])/(m-l)*(kWidth-1)); }
    }
};

/// Every ray there is, once for all eyes: how close it is over the share of its way. Rows 0..kRows-1: rays that fall in, from infinity to the horizon;
/// the rest: rays that leave again. A texel: 1/r, for the leaving ones b/r; the angle of the whole way; 0, 0.
struct Ways {
    static constexpr int kWidth=192, kRows=96;
    static constexpr double kDense=7;
    std::vector<float> texels;
    /// Share of its rows a ray lies at: 0 the critical one, 1 straight to the centre or infinitely far aside.
    static double row(double b) { const double d=b<kCritical ? 1-b/kCritical : 1-kCritical/b; return std::log1p(d*std::expm1(kDense))/kDense; }
    static double passes(bool leaves, double row) { const double d=std::min(std::expm1(row*kDense)/std::expm1(kDense),1-1e-6); return leaves ? kCritical/(1-d) : kCritical*(1-d); }
    void make() { while (!step()) {} }
    /// One row more, for a scene that has no time for all of them at once; true when the table is whole.
    bool step() {
        if (texels.empty()) texels.assign(std::size_t(kWidth)*kRows*8,0);
        if (made_<kRows*2) {
            const int leaves=made_/kRows, j=made_%kRows; ++made_;
            const double b=passes(leaves,std::max(double(j),.02)/(kRows-1));
            const auto way=[&](double end, int n, double* to) {        // from infinity: u=0, u'=1/b; ends at the angle or at the horizon
                double u=0, du=1/b, angle=0; const double h0=end>0 ? end/n : 0; int k=0; if (to) to[k++]=0;
                for (int i=0;i<200000;++i) {
                    const double h=end>0 ? h0 : .004; const auto f=[](double x) { return x*(3*x-1); };
                    const double was=u, k1=f(u), l1=du, k2=f(u+h/2*l1), l2=du+h/2*k1, k3=f(u+h/2*l2), l3=du+h/2*k2, k4=f(u+h*l3), l4=du+h*k3;
                    u+=h/6*(l1+2*l2+2*l3+l4); du+=h/6*(k1+2*k2+2*k3+k4); angle+=h;
                    if (end>0) { if ((i+1)%(n/(kWidth-1))==0) { to[k++]=u; if (k==kWidth) return angle; } }
                    else if (leaves ? u<=0 : u>=.5) return angle-h+h*(leaves ? was/(was-u) : (.5-was)/(u-was));
                }
                return angle;
            };
            const double whole=leaves ? way(0,0,nullptr) : b<1e-3 ? .5*b : way(0,0,nullptr); std::vector<double> u(kWidth); way(whole,(kWidth-1)*8,u.data());
            for (int i=0;i<kWidth;++i) { auto* x=&texels[((std::size_t(leaves)*kRows+std::size_t(j))*kWidth+std::size_t(i))*4]; x[0]=float(std::max(u[std::size_t(i)],0.)*(leaves ? b : 1)); x[1]=float(whole); }
        }
        return made_>=kRows*2;
    }
private:
    int made_=0;
};

/// What a gas on a circle, or falling in from the last one, does to the light it sends: its frequency far away over its own. side: b times the
/// cosine between the axis of the ray's turn and that of the gas, positive when the light goes the way the gas goes; outward: does the light leave.
inline double gas(double r, double b, double side, bool outward) {
    if (r>=6) return std::sqrt(1-3/r)/(1-side*std::pow(r,-1.5));
    const double f=1-2/r, e=std::sqrt(8./9), l=2*std::sqrt(3.), in=std::sqrt(std::max(e*e-f*(1+l*l/(r*r)),0.)), p=std::sqrt(std::max(1-f*b*b/(r*r),0.));
    return f/std::max(e-side*l/(r*r)*f+(outward ? 1 : -1)*p*in,1e-6);
}
} // namespace genesis::world::hole

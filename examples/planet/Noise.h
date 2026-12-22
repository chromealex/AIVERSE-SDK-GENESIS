#pragma once
// Noise that belongs to a planet and not to a tile. Every size of relief stands on a lattice of its own, 40 960 m / 2^k
// wide and fixed to the planet; which cell a place lies in is counted in whole numbers. So a wave is where it is on every
// tile, and shapes that share these lattices (ground, ice, plants) never swim against each other.
#include "Lanes.h"
#include "Tile.h"
#include <algorithm>
#include <array>

namespace genesis::planet {

using Real=Lanes<float>;                             // inside a tile, counted from its middle
using Exact=Lanes<double>;                           // from the planet's middle

struct Lattice {
    static constexpr int sizes=25;                   // 41 km to 2 mm
    static constexpr double widest=40960;
    template<class F> using Three=Vec3<F>;
    static double lerp(double a,double b,double t) { return a+(b-a)*t; }
    static double ramp(double a,double b,double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static constexpr double wave(int k) {            // sizes+0 and +1: 164 and 82 km
        constexpr auto table=[] { std::array<double,sizes+2> t{}; double w=widest; for (int i=0;i<sizes;++i,w*=.5) t[std::size_t(i)]=w; t[sizes]=4*widest; t[sizes+1]=2*widest; return t; }();
        return table[std::size_t(k)];
    }

    // Where a tile's numbers count from: cells and places in them for its middle, plain and pushed aside.
    template<class F> struct Frame {
        struct Origin { std::array<std::uint32_t,3> c; std::array<double,3> f; };
        std::array<Origin,sizes+2> plain, pushed;    // the last two are the widest craters
        Vec middle;
        double base=0, thick=0;                      // the height and the thickness of beds the samples count from
        int first=0;                                 // the first size left for the samples
        bool nodes=false;                            // the sizes before it, and the maps, come from nodes
    };

    // Cells wrap round 2^32.
    using Cell=std::array<Bits,3>;
    static GENESIS_LANES Bits hash(const Bits& x,const Bits& y,const Bits& z,std::uint32_t s) {
        Bits h=(Bits(s*0x9E3779B1u)^x)*Bits(0x85EBCA77u); h=h^(h>>15);
        h=(h^y)*Bits(0xC2B2AE3Du); h=h^(h>>13);
        h=(h^z)*Bits(0x27D4EB2Fu); h=h^(h>>16);
        return (h*Bits(0x165667B1u))^(h>>11);
    }
    static GENESIS_LANES std::uint32_t hash(std::uint32_t x,std::uint32_t y,std::uint32_t z,std::uint32_t s) {
        std::uint32_t h=((s*0x9E3779B1u)^x)*0x85EBCA77u; h^=h>>15;
        h=(h^y)*0xC2B2AE3Du; h^=h>>13;
        h=(h^z)*0x27D4EB2Fu; h^=h>>16;
        return (h*0x165667B1u)^(h>>11);
    }
    // Eight neighbours of a wide wave mostly share a cell: its corners are then worked out once.
    static GENESIS_LANES bool alike(const Bits& a) { std::uint32_t o=0; for (int i=1;i<kLanes;++i) o|=a.v[i]^a.v[0]; return o==0; }
    template<class F> static GENESIS_LANES Three<F> three(const Bits& h) {
        const Bits m(1023u);
        const F k(1./1023);
        return {number<F>(h&m)*k,number<F>((h>>10)&m)*k,number<F>((h>>20)&m)*k};
    }
    template<class F> static GENESIS_LANES F one(Bits h) { h=(h^(h>>13))*Bits(0x5bd1e995u); return number<F>((h>>8)&Bits(0xffffu))*F(1./65535); }

    template<class F> struct Noise { F v; Three<F> d; };
    // Gradient noise; with its slope if asked.
    template<bool slope,class F> static Noise<F> noise(const std::array<std::uint32_t,3>& from,const Three<F>& at,std::uint32_t s) {
        const Three<F> fl{whole(at.x),whole(at.y),whole(at.z)}, w=at-fl;
        const Bits x=cells(fl.x)+Bits(from[0]), y=cells(fl.y)+Bits(from[1]), z=cells(fl.z)+Bits(from[2]);
        const auto fade=[](const F& t) { return t*t*t*(t*(t*F(6)-F(15))+F(10)); };
        const auto turn=[](const F& t) { return F(30)*t*t*(t*(t-F(2))+F(1)); };
        const F ux=fade(w.x), uy=fade(w.y), uz=fade(w.z), one(1);
        const F tx=slope ? turn(w.x) : F(0), ty=slope ? turn(w.y) : F(0), tz=slope ? turn(w.z) : F(0);
        F v(0);
        Three<F> d{F(0),F(0),F(0)};
        const bool shared=alike(x) && alike(y) && alike(z);
        for (unsigned k=0;k<8;++k) {
            const unsigned i=k&1, j=(k>>1)&1, l=k>>2;
            Three<F> g;
            if (shared) {
                using T=std::remove_cvref_t<decltype(v.v[0])>;
                const std::uint32_t h=hash(x.v[0]+i,y.v[0]+j,z.v[0]+l,s);
                const T q=T(2./1023);
                g={F(T(h&1023u)*q-T(1)),F(T((h>>10)&1023u)*q-T(1)),F(T((h>>20)&1023u)*q-T(1))};
            } else {
                const Bits h=hash(x+Bits(i),y+Bits(j),z+Bits(l),s), m(1023u);
                const F q(2./1023);
                g={number<F>(h&m)*q-one,number<F>((h>>10)&m)*q-one,number<F>((h>>20)&m)*q-one};
            }
            const F a=g.x*(w.x-F(double(i)))+g.y*(w.y-F(double(j)))+g.z*(w.z-F(double(l)));
            const F wx=i ? ux : one-ux, wy=j ? uy : one-uy, wz=l ? uz : one-uz, yz=wy*wz, all=wx*yz;
            v+=a*all;
            if constexpr (slope) {
                const F ax=a*wx;
                d.x+=g.x*all+(i ? a*tx : -(a*tx))*yz;
                d.y+=g.y*all+(j ? ax*ty : -(ax*ty))*wz;
                d.z+=g.z*all+(l ? ax*tz : -(ax*tz))*wy;
            }
        }
        const F k(1.5);
        return {v*k,{d.x*k,d.y*k,d.z*k}};
    }
    template<class F> static F bump(const Three<F>& at,std::uint32_t s) { return noise<false>({0,0,0},at,s).v; }
    // Each size stands turned against the last, or the lattice would show.
    template<class V> static GENESIS_LANES V turned(int k,const V& p) {
        using N=std::remove_cvref_t<decltype(p.x)>;
        const N a(.8), b(.6);
        if (k%3==0) return {a*p.x-b*p.y,b*p.x+a*p.y,p.z};
        if (k%3==1) return {p.x,a*p.y-b*p.z,b*p.y+a*p.z};
        return {b*p.x-a*p.z,p.y,a*p.x+b*p.z};
    }
    template<class V> static GENESIS_LANES V back(int k,const V& p) {
        using N=std::remove_cvref_t<decltype(p.x)>;
        const N a(.8), b(.6);
        if (k%3==0) return {a*p.x+b*p.y,b*N(-1)*p.x+a*p.y,p.z};
        if (k%3==1) return {p.x,a*p.y+b*p.z,b*N(-1)*p.y+a*p.z};
        return {b*p.x+a*p.z,p.y,a*N(-1)*p.x+b*p.z};
    }
    template<class F> static GENESIS_LANES Three<F> lattice(const typename Frame<F>::Origin& o,int k,const Three<F>& P) {
        const Three<F> q=turned(k,P);
        const F s(1/wave(k));
        return {q.x*s+F(o.f[0]),q.y*s+F(o.f[1]),q.z*s+F(o.f[2])};
    }
    template<class F> static GENESIS_LANES F value(const Frame<F>& f,int k,const Three<F>& P,std::uint32_t s) { return noise<false>(f.plain[std::size_t(k)].c,lattice<F>(f.plain[std::size_t(k)],k,P),s).v; }

    template<class F> struct Stripes { F c, s; };
    // Stripes across a direction with a wandering phase: gullies.
    template<class F> static Stripes<F> stripes(const std::array<std::uint32_t,3>& from,const Three<F>& at,const Three<F>& along,double often,std::uint32_t s) {
        const F half(.5);
        const Three<F> f{at.x-half,at.y-half,at.z-half}, fl{whole(f.x),whole(f.y),whole(f.z)}, w=f-fl;
        const Bits x=cells(fl.x)+Bits(from[0]), y=cells(fl.y)+Bits(from[1]), z=cells(fl.z)+Bits(from[2]);
        F a(0), b(0), n(.01);
        const bool shared=alike(x) && alike(y) && alike(z);
        for (unsigned k=0;k<8;++k) {
            const unsigned i=k&1, j=(k>>1)&1, l=k>>2;
            const Three<F> r=three<F>(shared ? Bits(hash(x.v[0]+i,y.v[0]+j,z.v[0]+l,s)) : hash(x+Bits(i),y+Bits(j),z+Bits(l),s));
            const F e(.4);
            const Three<F> q{w.x-F(double(i))-(r.x-half)*e,w.y-F(double(j))-(r.y-half)*e,w.z-F(double(l))-(r.z-half)*e};
            const F m0=most(F(1)-dot(q,q)*F(1.56),F(0)), m=m0*m0*m0;
            F c, si;
            turn(dot(q,along)*F(often),c,si);
            a+=m*c; b+=m*si; n+=m;
        }
        return {a/n,b/n};
    }
};
} // namespace genesis::planet

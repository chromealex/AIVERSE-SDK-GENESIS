#pragma once
// Stones on the ground of any body, from 30 m across down to a centimetre. No renderer: the workers of the page call grow() for
// a tile and send the bytes to the layer that draws them (examples/world/Stones.h).
//
// A tile of level l carries the stones of one size, 1/290 to 1/145 of its side in radius; each finer level brings stones half as large, four
// times as many on the same ground. So a tile near the eye never changes what stands on it, it only gets smaller stones
// beside. Where stones lie follows from the numbers of the ground: many on bare rock, few in sand, none in water or snow.
#include "Tile.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace genesis::planet {

struct Stone {
    float at[3];                // from the middle of the tile, body axes, metres
    float size;                 // half the width, metres
    std::int16_t turn[4];       // of the model, a unit quaternion times 32767; the model stands on y
    std::uint8_t color[3];      // of the ground there: square root of the linear reflectance
    std::uint8_t sand;          // how much loose ground lies round it
    std::uint8_t kind;          // picks the model; from kFlat on it is a flat piece of a slab
    std::uint8_t green;         // how much of that colour is plants
    std::uint8_t chance[2];     // brightness and warmth, flatness
};
static_assert(sizeof(Stone)==32);

struct Scree {
    static constexpr int kFlat=240;
    static constexpr int kSide=32;                                      // places along a side of a tile
    static constexpr double kLargest=75, kSmallest=.03;                  // metres between them
    /// The levels of a body that carry stones: first to last, none if first > last.
    static int first(double radius) { int l=0; while (l<30 && Tile{0,l,0,0}.side(radius)/kSide>kLargest) ++l; return l; }
    static int last(double radius) { int l=first(radius); while (l<30 && Tile{0,l,0,0}.side(radius)/kSide>kSmallest*2) ++l; return l; }

    /// Stones of a tile; `middle` is where their places count from. `many`: 1 as the ground asks.
    static std::vector<Stone> scatter(const Surface& s, const Tile& t, Vec& middle, double many=1) {
        constexpr int n=kSide, row=n+3;
        std::vector<double> h(row*row);
        std::vector<Cover> cover(row*row);
        s.fill(t,n,h.data(),cover.data());
        const double R=s.radius(), cell=t.side(R)/n, sea=s.sea();
        const auto at=[&](int i, int j) { return std::size_t((j+1)*row+i+1); };
        const auto point=[&](int i, int j) { return t.at(double(i)/n,double(j)/n)*(R+h[at(i,j)]); };
        middle=t.at(.5,.5)*(R+h[at(n/2,n/2)]);
        // Level fine ground is grown over with small stones, its boulders lie far apart.
        const bool slabby=s.slabby();       // pebbles lie in the soil between the slabs, few on top; what is larger than a slab's edge is rare
        const double base=.16/std::sqrt(1+cell*.5);
        std::vector<Stone> out;
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            Dice d(t,i,j);
            const Cover& c=cover[at(i,j)];
            const double rock=c.rock/255., sand=c.sand/255., green=std::max(c.grass,c.trees)/255.;
            const double here=slabby ? (cell<2 ? .10+.90*(1-rock) : .06) : (base+.66*rock)*(1-.88*sand);
            const double want=many*here*(1-c.snow/255.)*(1-c.ice/255.)*(1-.8*green)*(1-c.wet/255.);
            if (d.next()>want) continue;
            const double u=(i+.1+.8*d.next())/n, v=(j+.1+.8*d.next())/n, r=cell*.11/std::sqrt(1-.75*d.next());
            const Vec dir=t.at(u,v), up=normalize(cross(point(i+1,j)-point(i,j),point(i,j+1)-point(i,j)));
            const double lean=dot(up,dir);
            // Loose stones roll off what is steeper than their angle of repose, save on the walls of a body that hardly pulls.
            if (lean<.35 || (lean<.80 && d.next()>.25)) continue;
            const double high=s.height(dir,slabby ? .003 : std::max(r*.5,.01));
            if (high<sea+r*.3) continue;
            const Vec stand=normalize(dir*.2+up*.8);
            const double turn=d.next()*2*kPi, sink=mixed(.02,.30,d.next());
            const Vec p=dir*(R+high)-stand*(r*sink)-middle;
            // The shortest turn from y to the stone's upright, after a turn of its own round y.
            const double w=std::sqrt(std::max(0.,(1+stand.y)/2)), k=w>1e-4 ? 1/(2*w) : 0;
            double q[4]{stand.z*k,0,-stand.x*k,w};
            if (w<=1e-4) { q[0]=1; q[3]=0; }
            const double a=std::cos(turn/2), b=std::sin(turn/2);
            const double z[4]{q[0]*a-q[2]*b,q[3]*b+q[1]*a,q[2]*a+q[0]*b,q[3]*a-q[1]*b};
            Stone o{{float(p.x),float(p.y),float(p.z)},float(r),{},{c.color[0],c.color[1],c.color[2]},std::uint8_t(std::lround(sand*255)),std::uint8_t(slabby && d.next()<.6 ? kFlat+d.next()*11.99 : d.next()*(kFlat-.01)),std::uint8_t(std::lround(green*255)),{}};
            for (int e=0;e<4;++e) o.turn[e]=std::int16_t(std::lround(std::clamp(z[e],-1.,1.)*32767));
            for (auto& e : o.chance) e=std::uint8_t(d.next()*255.99);
            out.push_back(o);
        }
        return out;
    }

    /// The same as bytes for a message between workers: three doubles of the middle, then 32 bytes a stone.
    static void grow(const Surface& s, const Tile& t, std::vector<std::uint8_t>& out) {
        Vec middle;
        const auto all=scatter(s,t,middle);
        out.resize(sizeof middle+all.size()*sizeof(Stone));
        std::memcpy(out.data(),&middle,sizeof middle);
        if (!all.empty()) std::memcpy(out.data()+sizeof middle,all.data(),all.size()*sizeof(Stone));
    }

private:
    static double mixed(double a, double b, double t) { return a+(b-a)*t; }
    struct Dice {
        std::uint32_t s;
        Dice(const Tile& t, int i, int j) {
            s=std::uint32_t(t.face*31+t.level)*0x9E3779B1u;
            for (const std::uint32_t v : {std::uint32_t(t.x)*std::uint32_t(kSide)+std::uint32_t(i),std::uint32_t(t.y)*std::uint32_t(kSide)+std::uint32_t(j)}) { s=(s^v)*0x85EBCA77u; s^=s>>13; }
        }
        double next() { s+=0x6D2B79F5u; std::uint32_t t=(s^(s>>15))*(s|1u); t^=t+(t^(t>>7))*(t|61u); return double(t^(t>>14))/4294967296.; }
    };
};
} // namespace genesis::planet

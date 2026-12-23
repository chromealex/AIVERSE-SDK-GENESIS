#pragma once
// The large shape of a small moon that nobody has seen from near: measured are its size and at best how long it is, the rest
// is worked out here. Fragments of a larger body have flat sides with rounded edges and a few hollows of old impacts, so that
// is what it gets; Rock.h then adds craters and ground. The answer is a shape.bin in memory, as Rock.h reads it.
// Nothing is random at run time: one name, one shape.
#include "Tile.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

namespace genesis::planet {

struct MoonletLook {
    double axes[3]{1,.85,.75};      // half lengths against each other: towards longitude 0, along the equator, to the pole
    double smooth=0;                // 1: an egg without sides or hollows, as Methone is
    double lobe=0;                  // of two that lean on each other: size of the second against the first, 0: one body
    double craters=.8;              // how covered with craters, as RockLook has it
    std::uint32_t seed=1;
};

class Moonlet {
public:
    explicit Moonlet(const MoonletLook& look) : look_(look), state_(look.seed*2654435761u^0x9e3779b9u) {
        const double rough=1-look.smooth;
        for (int i=0;i<16;++i) {
            Side s; s.n=direction();
            const Vec q=stretch(s.n);
            s.reach=length(q)*(.80+.24*unit());       // against how far the body goes that way
            sides_.push_back(s);
        }
        const int hollows=rough<=.05 ? 0 : look.lobe>0 ? 1 : 3+int(unit()*3);
        for (int i=0;i<hollows;++i) { Hollow h; h.at=direction(); h.wide=i ? .22+.26*unit() : .46+.22*unit(); h.deep=(.13+.09*unit())*h.wide*rough; hollows_.push_back(h); }
        // Craters the triangles can carry; each half as wide is four times as common. Older ones are shallower.
        for (int i=0;i<int(48*look.craters*rough);++i) { Hollow h; h.at=direction(); h.wide=std::min(.075/std::sqrt(1-unit()*.93),.26); h.deep=(.10+.24*unit())*h.wide*rough; h.round=true; hollows_.push_back(h); }
        for (auto& w:waves_) { w.at=direction()*(1.6+2.6*unit()); w.phase=unit()*2*kPi; w.high=.020*rough; }
    }

    /// Distance from the middle in this direction; the longest half axis is about 1.
    double radius(Vec d) const {
        double r=body(d);
        if (look_.lobe>0) {
            // Two bodies along the long axis. Seen from the middle of the larger one the smaller is a cap at its end.
            const double q=look_.lobe*.62, x0=.62*.86+q*.62, along=d.x*x0, free=q*q-x0*x0+along*along;
            r*=.62;
            if (free>0 && along>0) { const double far=along+std::sqrt(free); r=std::pow(std::pow(r,14)+std::pow(far,14),1/14.); }
        }
        for (const auto& h:hollows_) {
            const double near=dot(d,h.at); if (near<.3) continue;
            const double t=std::acos(std::min(near,1.))/h.wide;
            if (t>=1.6) continue;
            if (h.round) r*=1+h.deep*(t<1 ? 1.22*t*t-1 : .22*std::exp(-(t-1)*7));
            else r*=1-h.deep*(t<1 ? (1-t*t)*(1-t*t*.35) : 0)+h.deep*.16*std::exp(-(t-1.05)*(t-1.05)*22);
        }
        for (const auto& w:waves_) r*=1+w.high*std::sin(dot(d,w.at)*2+w.phase);
        return r;
    }

    std::vector<std::uint8_t> shape(int divide=5) const {
        std::vector<Vec> p; std::vector<std::array<std::uint16_t,3>> f; ball(divide,p,f);
        double most=0;
        for (auto& v:p) { v=v*radius(v); most=std::max(most,length(v)); }
        const std::uint32_t n=std::uint32_t(p.size()), t=std::uint32_t(f.size());
        std::vector<std::uint8_t> out; out.reserve(8+n*7+1+t*6);
        const auto u16=[&](unsigned v) { out.push_back(std::uint8_t(v)); out.push_back(std::uint8_t(v>>8)); };
        for (const auto v:{n,t}) { u16(v&0xffff); u16(v>>16); }
        for (const Vec& v:p) for (const double x:{v.x,v.y,v.z}) u16(unsigned(std::lround((x/most+1)*32767.5)));
        out.insert(out.end(),n,255); if (n&1) out.push_back(0);
        for (const auto& q:f) for (const auto i:q) u16(i);
        return out;
    }

private:
    struct Side { Vec n; double reach=1; };
    struct Hollow { Vec at; double wide=.3, deep=.1; bool round=false; };      // round: a crater, a bowl with a rim
    struct Wave { Vec at; double phase=0, high=0; };
    MoonletLook look_;
    std::uint32_t state_;
    std::vector<Side> sides_;
    std::vector<Hollow> hollows_;
    std::array<Wave,5> waves_;

    double unit() { state_+=0x6d2b79f5u; std::uint32_t t=state_; t=(t^t>>15)*(t|1u); t^=t+(t^t>>7)*(t|61u); return double((t^t>>14)&0xffffffu)/16777216.; }
    Vec direction() { const double y=1-2*unit(), a=unit()*2*kPi, s=std::sqrt(std::max(0.,1-y*y)); return {s*std::cos(a),y,s*std::sin(a)}; }
    Vec stretch(Vec d) const { return {d.x*look_.axes[0],d.y*look_.axes[2],d.z*look_.axes[1]}; }
    /// The ellipsoid cut by the flat sides, every edge rounded.
    double body(Vec d) const {
        const Vec q{d.x/look_.axes[0],d.y/look_.axes[2],d.z/look_.axes[1]};
        const double egg=length(q), power=16;
        if (look_.smooth>=1) return 1/egg;
        double sum=std::pow(egg,power);
        for (const auto& s:sides_) if (const double c=dot(d,s.n);c>0) sum+=std::pow(c/s.reach*(1-look_.smooth*.3),power);
        return 1/std::pow(sum,1/power);
    }
    /// A ball of nearly equal triangles without a seam.
    static void ball(int divide, std::vector<Vec>& p, std::vector<std::array<std::uint16_t,3>>& f) {
        const double g=(1+std::sqrt(5.))/2;
        for (const Vec v:{Vec{-1,g,0},Vec{1,g,0},Vec{-1,-g,0},Vec{1,-g,0},Vec{0,-1,g},Vec{0,1,g},Vec{0,-1,-g},Vec{0,1,-g},Vec{g,0,-1},Vec{g,0,1},Vec{-g,0,-1},Vec{-g,0,1}}) p.push_back(normalize(v));
        f={{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};
        for (int i=0;i<divide;++i) {
            std::map<std::pair<std::uint16_t,std::uint16_t>,std::uint16_t> middle; std::vector<std::array<std::uint16_t,3>> next; next.reserve(f.size()*4);
            const auto between=[&](std::uint16_t a, std::uint16_t b) {
                const auto [at,fresh]=middle.try_emplace(std::minmax(a,b),std::uint16_t(p.size()));
                if (fresh) p.push_back(normalize(p[a]+p[b]));
                return at->second;
            };
            for (const auto& t:f) { const auto a=between(t[0],t[1]), b=between(t[1],t[2]), c=between(t[2],t[0]); next.push_back({t[0],a,c}); next.push_back({t[1],b,a}); next.push_back({t[2],c,b}); next.push_back({a,b,c}); }
            f=std::move(next);
        }
    }
};

} // namespace genesis::planet

#pragma once
// Whirlpools of a sea: where they are, how the water turns in them and how deep its surface sinks. Only numbers, no renderer; examples/world/Whirl.h draws them.
//
// The water goes round fastest at the rim of the core, at `speed`: v = speed*sqrt2*q/sqrt(1+q^4), q metres from the middle over those of the core (Vatistas
// et al. 1991, n=2). Inside it turns nearly as one piece, outside the speed falls as one over the way. A surface that turns stands aslant, dh/dr = v^2/(g r),
// so its shape follows from the speed and the weight: h = -head*(pi/2-atan(q^2)), head = speed^2/g. Nothing here is a height by eye: 5.6 m/s make a pit of
// 5 m on the Earth, which is what is told of Saltstraumen.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace genesis::planet {

/// One place with whirlpools: the great one and small ones that are born beside it, go with the stream and die.
struct VortexPlace {
    std::string id;
    double lat=0, lon=0;
    double core=4, speed=5.6;           // m, m/s
    int sense=1;                        // 1 against the clock seen from above
    double heading=0;                   // where the stream carries the small ones, degrees from north eastwards
};

/// Whirlpools of the Earth that have a name. speed: of the water at the rim of the core, from the depth or the stream that is told of the place;
/// core: a third of the width told. docs/sea.md has the sources and what is not known.
inline const std::vector<VortexPlace>& earthVortices() {
    static const std::vector<VortexPlace> all{
        {"saltstraumen",67.2330,14.6105,3.4,5.6,1,120},
        {"moskstraumen",67.8000,12.8300,14,3.0,-1,250},
        {"corryvreckan",56.1553,-5.7120,9,4.4,-1,275},
        {"naruto",34.2383,134.6517,6.5,5.6,1,160},
    };
    return all;
}

struct Eddy {
    double east=0, north=0;             // of its middle from the place, m
    double core=0, head=0, spin=0;      // m; speed^2/g, m; radians a second in the middle, above zero against the clock
    double white=1;                     // how much foam it has
};

class Vortex2D {
public:
    static constexpr int kMost=4;
    static constexpr double kReach=16;  // cores: beyond them nothing is left of it
    static constexpr double kWind=7;    // radians the middle turns until what is drawn on the water is taken anew

    Vortex2D()=default;
    Vortex2D(const VortexPlace& p, double gravity, double depth=1e9) : place_(p), g_(gravity) {
        // It can not be deeper than the water it is in: over a shallow bed it is a weaker one.
        const double most=std::max(depth*.55,0.); if (pit(p.speed)>most) place_.speed=std::sqrt(most*2*g_/kPi);
    }
    const VortexPlace& place() const { return place_; }
    double pit(double speed) const { return kPi/2*speed*speed/g_; }
    double pit() const { return pit(place_.speed); }
    double spin() const { return place_.speed>0 ? std::sqrt(2.)*place_.speed/place_.core : 0; }
    /// Seconds in which the drawing of the water is taken anew; two of them live side by side, half of it apart.
    double cycle() const { return kWind/std::max(spin(),1e-6); }

    /// All that is there at a moment. The great one breathes; a small one lives some sixty turns of a core.
    std::array<Eddy,kMost> at(double seconds) const {
        std::array<Eddy,kMost> e; const double a=place_.core, V=place_.speed, unit=a/std::max(V,1e-6); if (V<=0) return e;
        const double breath=1+.05*std::sin(seconds/unit*.055)+.03*std::sin(seconds/unit*.021+2);
        e[0]={a*.22*std::sin(seconds/unit*.031),a*.22*std::sin(seconds/unit*.023+1),a,head(V*breath),place_.sense*spin(),1};
        const double way=place_.heading*kPi/180;
        for (int i=1;i<kMost;++i) {
            const double life=unit*(75+30*dice(i,77)), t=seconds/life+i/3.; const auto born=std::int64_t(std::floor(t)); const double u=t-double(born);
            const double show=ease(0,.22,u)*(1-ease(.68,1,u)), core=a*(.22+.20*dice(born,i)), speed=V*(.38+.22*dice(born,i+9))*std::sqrt(show);
            // Born at the edge of the stream that passes the great one, on one side or the other, and carried along.
            const double side=(dice(born,i+17)<.5 ? -1 : 1)*a*(4.2+3.4*dice(born,i+23)), along=a*(-7+13*u+2*dice(born,i+31));
            e[std::size_t(i)]={std::sin(way)*along+std::cos(way)*side,std::cos(way)*along-std::sin(way)*side,core,head(speed),(dice(born,i+41)<.7 ? 1 : -1)*place_.sense*std::sqrt(2.)*speed/core,show};
        }
        return e;
    }
    /// Metres of the surface over the still sea, below zero, at metres east and north of the place.
    static double height(const std::array<Eddy,kMost>& all, double east, double north) {
        double h=0; for (const auto& e:all) if (e.core>0) { const double q=std::hypot(east-e.east,north-e.north)/e.core; if (q<kReach) h-=e.head*(kPi/2-std::atan(q*q))*rim(q); }
        return h;
    }
    struct Flow { double east=0, north=0, up=0; };
    /// Metres a second of the water at a place so many metres under its surface. It goes round, draws in and sinks in the middle, slower the deeper: the pull reaches some eight cores down.
    static Flow flow(const std::array<Eddy,kMost>& all, double east, double north, double under) {
        Flow f; for (const auto& e:all) if (e.core>0) {
            const double x=east-e.east, y=north-e.north, r=std::hypot(x,y), q=r/e.core; if (q>=kReach) continue;
            const double left=std::exp(-std::max(under,0.)/(8*e.core))*rim(q), v=e.spin*r/std::sqrt(1+q*q*q*q)*left, in=std::fabs(v)*.16, k=1/std::max(r,1e-6);
            f.east+=-y*k*v-x*k*in; f.north+=x*k*v-y*k*in; f.up-=std::fabs(e.spin)*e.core*.32*std::exp(-q*q*.7)*left*(1-std::exp(-std::max(under,0.)/(.5*e.core)));
        }
        return f;
    }
    /// How high over the still sea an eye is that has set `h` metres over the water at hand, where the pit is `pit` deep (below zero) and the bed lies at `bed`: near the
    /// surface it goes down with it, over some cores of height and at the bed not at all. set() is the way back.
    static double eye(double pit, double core, double bed, double h) {
        if (pit>=0) return h;
        return h+pit*(h>=0 ? 1-ease(.25*core,3.5*core,h) : bed<0 ? std::clamp(1-h/bed,0.,1.) : 0);
    }
    static double set(double pit, double core, double bed, double at) {
        if (pit>=0) return at;
        double a=at, b=at-pit; for (int i=0;i<60;++i) { const double m=(a+b)/2; (eye(pit,core,bed,m)<at ? a : b)=m; } return (a+b)/2;
    }
    static double rim(double q) { return 1-ease(10,kReach,q); }
private:
    VortexPlace place_; double g_=9.81;
    double head(double v) const { return v*v/g_; }
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double dice(std::int64_t n, int k) { std::uint32_t h=std::uint32_t(n)*0x9E3779B9u^std::uint32_t(k)*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return (h&65535u)/65535.; }
};

} // namespace genesis::planet

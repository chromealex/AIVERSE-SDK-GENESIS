#pragma once
// Floaters: huge animals of our own planets built like a jellyfish under a roof of stone (docs/drifters.md). Who they are on a planet, where they drift and
// what one does at a moment. No renderer here.
//
//   Drifter::Kind k; if (Drifter::of({.gravity=9.1,.middleC=12,.seed=7},k))      // the same for the same planet
//   auto herd=Drifter::herd(k,cell,R);                                            // who drifts in a cell of the planet: none to six
//   auto now=Drifter::pose(k,herd[0],seconds);                                    // a function of the clock alone: nothing is remembered between two pictures
//
// Invented by us: the shape, the way it lives, all numbers. Taken from the planet: who lives there at all, size by cold and gravity, colours by its number, and how
// many there are by the plankton the model gives the water (SeaTint.h).
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::planet {

struct Drifter {
    struct Sea { double gravity=9.81, middleC=15; std::uint32_t seed=1; };
    struct Kind {
        std::uint32_t seed=1;
        double radius=34, rise=10, keel=9, skirt=1.9, arms=1.9;        // metres: of the stone, over the water, under it; reach of the skirt and length of the arms in radii
        int lobes=16; double beat=11;                                   // lappets of the skirt; seconds of one stroke
        double deep=20;                                                 // metres of water over the crown when it is down
        std::array<float,3> stone{}, crust{}, flesh{}, leaf{}, glow{};  // linear; leaf: the small algae in the skirt that live on light
        double height() const { return rise+keel+radius*arms; }
        /// It needs so much water under it.
        double room() const { return rise+deep+radius*(arms+.4)+12; }
    };
    struct One { Vec up; double turn=0, size=1, shift=0; std::uint32_t seed=1; };       // where on the globe; which way it is turned; seconds its clock is ahead
    /// sink: metres its water line is under the sea; open: 1 the skirt lies spread in the light, 0 drawn in; stroke: turns, and how strong; wet: 1 as it comes up, dry again after minutes.
    struct Pose { double sink=0, open=1, stroke=0, strength=.2, wet=0, east=0, north=0, tilt=0, lean=0; };

    static double part(std::uint32_t seed, std::uint32_t salt) { std::uint32_t h=seed*0x9E3779B1u^salt*0x85EBCA77u; h=(h^h>>15)*0x2C1B3C6Du; h=(h^h>>12)*0x297A2D39u; h^=h>>15; return h/4294967296.; }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }

    /// False: too cold or too hot a sea for a body that never leaves its surface.
    static bool of(const Sea& sea, Kind& k) {
        if (sea.middleC<0 || sea.middleC>42) return false;
        const auto luck=[&](std::uint32_t salt) { return part(sea.seed,salt+400); };
        // Water carries the stone, so gravity does not bound its size; but air holds up nothing, and what stands out of the water is lower on a heavy planet.
        const double cold=std::clamp(1.16-.011*sea.middleC,.75,1.2), g=std::clamp(sea.gravity/9.81,.2,3.);
        k.seed=sea.seed; k.radius=mix(29,43,luck(1))*cold; k.rise=k.radius*mix(.27,.36,luck(2))*std::clamp(std::pow(g,-.35),.65,1.4); k.keel=k.radius*mix(.24,.32,luck(3));
        k.skirt=mix(1.75,2.05,luck(4)); k.arms=mix(1.6,2.1,luck(5)); k.lobes=12+2*int(luck(6)*5); k.beat=mix(9,12,luck(7))*std::sqrt(k.radius/34); k.deep=mix(12,24,luck(8));
        static constexpr std::array<std::array<float,3>,5> stones{{{.150f,.138f,.122f},{.092f,.092f,.096f},{.235f,.205f,.160f},{.165f,.112f,.082f},{.120f,.130f,.120f}}}, leaves{{{.30f,.27f,.045f},{.10f,.29f,.085f},{.36f,.17f,.050f},{.075f,.25f,.22f},{.27f,.090f,.16f}}},
            fleshes{{{.52f,.36f,.30f},{.42f,.36f,.52f},{.56f,.44f,.26f},{.30f,.44f,.50f},{.56f,.30f,.38f}}}, glows{{{.10f,.80f,1.f},{.14f,1.f,.62f},{.34f,.46f,1.f},{1.f,.58f,.20f},{.80f,.34f,1.f}}};
        const auto pick=[&](std::uint32_t salt) { return std::size_t(luck(salt)*4.999); };
        k.stone=stones[pick(9)]; k.leaf=leaves[pick(10)]; k.flesh=fleshes[pick(11)]; k.glow=glows[pick(12)]; for (std::size_t c=0;c<3;++c) k.crust[c]=.35f*k.leaf[c]+.10f*k.stone[c]; return true;
    }

    /// Cells of the globe some ten kilometres wide; a herd or nobody in each.
    static constexpr double kCell=9000;
    static int level(double R) { return std::clamp(int(std::lround(std::log2(R*kPi/2/kCell))),0,22); }
    static std::uint32_t mark(const Tile& c, std::uint32_t seed) { std::uint32_t h=seed*0x9E3779B1u+77u; for (const auto v:{std::uint32_t(c.face),std::uint32_t(c.x),std::uint32_t(c.y)}) { h=(h^v)*0x85EBCA77u; h^=h>>13; } h*=0xC2B2AE3Du; return h^h>>16; }
    /// Share of the cells with a herd: they live on light and on plankton, 0..1; under ice there is neither.
    static double share(double plankton, double ice) { return ice>.02 ? 0 : .16+.60*std::clamp(plankton,0.,1.); }
    static double chance(const Tile& c, std::uint32_t seed) { return part(mark(c,seed),1); }
    /// Around a middle: they keep a few widths apart, so that no skirt lies in the shade of another.
    static std::vector<One> around(const Kind& k, Vec middle, std::uint32_t h, double R) {
        std::vector<One> all; const int n=2+int(part(h,2)*4.99); const Vec e=normalize(cross(std::fabs(middle.y)>.999 ? Vec{0,0,1} : Vec{0,1,0},middle)), up=cross(middle,e);
        const double spin=part(h,3)*2*kPi; for (int i=0;i<n;++i) {
            const auto s=h+std::uint32_t(i)*131u; const double a=spin+i*2.39996, r=k.radius*k.skirt*(i ? 1.75*std::sqrt(double(i))+.55*part(s,4) : 0);
            all.push_back({normalize(middle+(e*std::cos(a)+up*std::sin(a))*(r/R)),part(s,5)*2*kPi,i ? mix(.42,.95,std::pow(part(s,6),.8)) : 1.,part(s,7)*3000,s}); }      // the first is the largest
        return all;
    }
    static std::vector<One> herd(const Kind& k, const Tile& c, double R) { const auto h=mark(c,k.seed); return around(k,c.at(.3+.4*part(h,8),.3+.4*part(h,9)),h,R); }

    // One round of its life: most of it afloat with the skirt spread, then the skirt closes, it goes down, stays, comes up with a few strokes.
    static constexpr double kClose=14, kDown=42, kStay=70, kUp=40;
    static double round_(const One& o) { return 430+170*part(o.seed,10); }
    /// Seconds of its own clock at which it begins to close its skirt, in every round.
    static double leaves(const One& o) { return round_(o)-kClose-kDown-kStay-kUp-45; }
    static Pose pose(const Kind& k, const One& o, double seconds) {
        Pose p; const double T=round_(o), t=seconds+o.shift, x=t-std::floor(t/T)*T, a=leaves(o), rise=k.rise*o.size;
        const double down=ease((x-a-kClose)/kDown), up=ease((x-a-kClose-kDown-kStay)/kUp), under=down*(1-up), since=x-(a+kClose+kDown+kStay+kUp*.62), full=rise+k.deep;
        p.sink=full*under; if (since>0) p.sink-=rise*.30*std::exp(-since/9)*std::sin(since*.62)*ease(since/3);        // it comes out higher than it floats and settles
        p.sink+=.012*k.radius*o.size*std::sin(t*.41+o.seed%7);
        const double shut=ease((x-a)/kClose)*(1-ease((x-a-kClose-kDown-kStay-kUp-6)/26)); p.open=1-.80*shut;
        p.stroke=t/(k.beat*std::sqrt(o.size)); p.strength=mix(.16,.45,shut)+.55*ease((x-a-kClose-kDown-kStay+8)/8)*(1-ease((x-a-kClose-kDown-kStay-kUp)/6));
        p.wet=under>.5 ? 1 : since>0 ? std::exp(-since/70) : x<a ? std::exp(-(x+T-(a+kClose+kDown+kStay+kUp*.62))/70) : 0;
        // It drifts in a slow ring some fifty metres wide.
        const double w=t*2*kPi/2600, r=24; p.east=r*std::sin(w+o.seed%5); p.north=r*std::cos(w*.8+o.seed%3); p.tilt=.018*std::sin(t*.23+o.seed%11)+.05*under*std::sin(t*.11); p.lean=.018*std::cos(t*.19+o.seed%13); return p;
    }
};

} // namespace genesis::planet

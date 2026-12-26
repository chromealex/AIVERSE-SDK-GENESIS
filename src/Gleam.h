#pragma once
// GENESIS gleam: how a stuff that was grown, frozen, laid down by small beings or spun looks from close by, out of what it is made of. No engine and no pictures here;
// docs/building-stuffs.md tells it in words, examples/world/Matter.h draws it.
//
//   const auto g=gleam::look(stuff,place,hands);      // stuff: of Fabric.h, with the colour it has there, dry
//
// The way of it. Light goes into such a stuff, is turned about at every border between body and pore, and some of it is swallowed on the way. Two numbers a metre say all:
//   turns     1.5 * share of pores / their size * how strongly one border turns it. That goes with the square of the step in refraction: 2.8 (n/m-1)^2, which gives the .27
//             of air bubbles in ice (asymmetry .86: Mullen and Warren 1988) and next to nothing for a pore full of water, so what is wet is dark and lets more through
//   swallows  of ice as measured (Warren and Brandt 2008); of all else what its own colour asks for, by the same rule read backwards
// From these follow the colour, what comes through a wall and through a thin leaf of it, and how far light creeps under the skin (Kubelka and Munk 1931; Ishimaru 1978).
// The sheen follows from refraction alone (Fresnel). Lines of growth: ice as thick as one night freezes (Stefan 1891), lime and shell as far as a warm year adds, a skin splits into
// plates some seven times as wide as its dead crust is thick (Hutchinson and Suo 1992). Sizes marked GIVEN are those of the Earth's beings, good to a factor of two.
#include "Fabric.h"

namespace aiverse::genesis::gleam {
using fabric::Kind; using fabric::Rgb;
/// The stuffs that have such a look, in the order the shader counts them.
enum class Sort : std::uint8_t { Living, Shell, Ice, Reef, Thread, Film, count };
inline constexpr std::size_t kSorts=std::size_t(Sort::count);
inline Sort sort(Kind k) { switch (k) { case Kind::Living: return Sort::Living; case Kind::Bone: return Sort::Shell; case Kind::Ice: return Sort::Ice; case Kind::Lime: return Sort::Reef; case Kind::Thread: return Sort::Thread; case Kind::Film: return Sort::Film; default: return Sort::count; } }

/// n: refraction of the body; fill: of what lies in its pores, dry; own: how much of its colour is in the body itself, the rest is dust and dead skin upon it; pores: their share; size: metres across one; leaf: metres of its thinnest part, a petal, a lip; wall: metres of a wall of it, 0: as Fabric.h has it; rough: of the skin, dry.
struct Body { double n, fill, own, pores, size, leaf, wall, rough; };
inline constexpr std::array<Body,kSorts> kBodies{{
    {1.47,1,1,.15,4e-5,.0003,0,.55},       // GIVEN(tissue): cells of 40 um with air between them (Vogelmann 1993), wax over it
    {1.63,1.53,.3,.02,5e-7,.006,.03,.38},      // GIVEN(nacre): tablets of half a micrometre, protein between them
    {1.31,1,1,.012,1.2e-3,.15,0,.10},      // GIVEN(bubbles): ice frozen from water, a hundredth of it air
    {1.60,1,.15,.40,8e-4,.02,0,.86},         // GIVEN(skeleton): coral, two fifths of it pores
    {1.55,1,.1,.50,2e-5,.0003,.002,.42},    // GIVEN(silk): fibres of 20 um, half of a cocoon is air
    {1.50,1,1,.03,3e-6,.0001,.0001,.30}}}; // GIVEN(membrane)
/// Swallowed in a metre of pure ice at 610, 550 and 465 nm (Warren and Brandt 2008).
inline constexpr Rgb kIce{.20,.045,.012};
/// Light of living things: green, of 530 nm, as fungi have it (Oliveira 2015), against red and blue.
inline constexpr Rgb kAlight{.10,1,.42};

struct Gleam {
    Rgb deep{};                   // its colour where it is wet, clear or freshly laid: under the wax, in the ice, below the dead skin
    Rgb leaf{}, wall{};           // share of light that comes through its thinnest part, and through a wall
    double sheen=.04, rough=.8;   // light thrown back straight on; roughness of its skin
    double creeps=0;              // metres light goes under the skin
    double pore=.01, layer=.1;    // metres: of what one sees as a pore, a cup, a plate; from one line of growth to the next
    double wet=0;                 // 0..1 of its skin under water, melt or sap
    double glow=0;                // 0..1 of its own light
};

namespace detail {
/// wet: share of the pores that water has found; the small ones deep inside keep their air.
inline double turns(const Body& b, double wet) { const auto one=[&](double m) { const double step=b.n/m-1; return 1.5*b.pores/b.size*2.8*step*step; }; return one(b.fill)*(1-wet)+one(std::max(b.fill,1.333))*wet; }
/// What a thick piece must swallow to have the colour r.
inline double swallows(double r, double s) { r=std::clamp(r,.01,.97); return (1-r)*(1-r)/(2*r)*.75*s/2; }
struct Slab { double back=0, through=0; };
inline Slab slab(double a, double s, double thick) { const double S=.75*s, K=2*a, x=S*thick, q=1+K/S, b=std::sqrt(std::max(q*q-1,1e-9)); if (b*x>40) return {q-b,0}; const double sh=std::sinh(b*x), ch=std::cosh(b*x), d=q*sh+b*ch; return {sh/d,b/d}; }
}

inline Gleam look(const fabric::Stuff& s, const fabric::Place& p, const fabric::Hands& hands={}) {
    using namespace detail; Gleam o; const auto k=sort(s.kind); if (k==Sort::count) return o; auto b=kBodies[std::size_t(k)]; if (b.wall<=0) b.wall=std::max(s.thickM,.05); const double damp=fabric::detail::ramp(250,1600,p.rain), g=std::max(p.gravity,.1);
    // How warm it is for what grows: best near 26 degrees, half of that ten degrees off.
    const double thrives=std::exp(-std::pow((p.warm-26)/12,2)*.69), light=std::clamp(p.light,.05,4.);
    switch (k) {
        case Sort::Ice: { o.wet=fabric::detail::ramp(-6,2,p.warm); const double frost=std::max(2.,-p.cold); o.layer=std::clamp(std::sqrt(2*2.2*frost*43200/(917*3.34e5)),.02,.25); o.pore=b.size*8; break; }      // GIVEN(night): twelve hours
        case Sort::Living: { o.wet=.35*damp; const double crust=.0012*40*(.35+.65*thrives)*(.5+.5*damp); o.pore=std::clamp(7*crust,.10,.45); o.layer=o.pore*.16; break; }      // GIVEN(cork): a millimetre a year, forty years before it is shed
        case Sort::Reef: o.wet=.25*damp; o.pore=std::clamp(.040/std::sqrt(light),.022,.080); o.layer=std::clamp(.012*(.3+.7*thrives)*std::min(1.,std::sqrt(light))*8,.02,.12); break;       // GIVEN(cup): 3 mm to 10 cm on the Earth, wider where light is dim; a line for every eight years is what one sees
        case Sort::Shell: o.wet=.2*damp; o.pore=.004; o.layer=std::clamp(.035*(.35+.65*thrives),.010,.035); break;       // GIVEN(shell)
        case Sort::Thread: o.wet=.15*damp; o.pore=.004; o.layer=.30/std::sqrt(g); break;      // GIVEN(swing): a band as wide as an arm winds it
        default: o.wet=.1*damp; o.pore=.02; o.layer=.12; break;
    }
    const double dry=turns(b,0), soaked=turns(b,k==Sort::Ice ? 0 : .7); double mean=0;
    for (std::size_t c=0;c<3;++c) {
        const double dust=k==Sort::Ice ? .012*(1-std::clamp(s.colour[c],0.,1.)) : 0, a=k==Sort::Ice ? kIce[c]+dust : swallows(s.colour[c],dry), in=a*b.own;
        const auto wall=slab(in,dry,b.wall), leaf=slab(in,dry,b.leaf), deep=slab(a,soaked,k==Sort::Ice ? 4*b.wall : b.wall); o.deep[c]=std::clamp(deep.back,.004,.95); o.wall[c]=wall.through; o.leaf[c]=leaf.through; mean+=1/std::sqrt(3*in*(in+dry))/3; }
    o.creeps=std::min(mean,b.wall); o.sheen=std::pow((b.n-1)/(b.n+1),2); o.rough=b.rough*(1-.45*o.wet); o.glow=k==Sort::Living && hands.alight ? 1 : 0; return o;
}
} // namespace aiverse::genesis::gleam

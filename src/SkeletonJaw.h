// Teeth out of what is eaten, how hard the jaw shuts and how far it opens; the sole of a foot out of what it stands on. Numbers for whoever draws or judges a body; nothing in the body changes.
//
// A tooth that holds prey is a cone pushed from the side when the prey twists. It is as long as the mouth lets it be, for two of them must pass each other, and as thick as the
// bite asks of enamel over dentine. What chews plants is worn away instead: grass carries silica and grit, so its teeth are as tall as a life of wear. Seeds are cracked: low and thick.
// A mouth that shuts on nothing hard has no teeth.
#pragma once
#include "Skeleton.h"
#include "Soma.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::skeleton {

inline constexpr double kTooth=1e8;           // Pa, what a tooth bears when bent; a third of it is asked for
enum class Bites { none, holds, grinds, cracks, crops };       // holds: cones; grinds: flat crowns, for grass; cracks: low knobs, for seeds; crops: blades and low crowns, for leaves
/// each: to one side of one jaw. fang: m, length of the longest, thick: its radius at the root; crown: m, height of the rest; row: m, what they stand on; shows: the fang is longer than the lip that should cover it.
struct Teeth { Bites kind=Bites::none; int each=0; double fang=0, thick=0, crown=0, broad=0, row=0; bool shows=false; };

/// Radius of a cone that stands `far` out of the jaw and is pushed from the side with `side` N at its tip.
inline double cone(double far, double side) { return std::cbrt(4*side*far*3/(kPi*kTooth)); }

/// GIVEN(jaw-lip): the lips of a shut mouth cover a tooth as deep as six tenths of the radius of the head; by lions, whose fangs of 6 cm do not show.
inline double lip(const soma::Body& b) { return .6*std::sqrt(b.rods[std::size_t(b.mouth.rod)].wideA*b.rods[std::size_t(b.mouth.rod)].highA); }

inline Teeth teeth(const soma::Body& b) {
    Teeth o; const auto& m=b.mouth; if (m.jaws<1 || m.bite<=0 || m.wide<=0 || b.rods.empty()) return o; const auto& d=b.life.diet; const double grass=d[3], leaves=d[4], seeds=d[5], meat=d[6], other=d[0]+d[1]+d[2], most=std::max({grass,leaves,seeds,meat}); if (other>most || most<=0) return o;      // Descent.h: Food. Slime, mud and motes are not bitten
    o.row=std::max(.9*m.wide,1e-9); const double years=std::max(b.life.spanY,.1), gape=std::max(m.gape,.2*m.wide);
    if (most==meat) { o.kind=Bites::holds; o.fang=.45*gape; o.thick=cone(o.fang,.3*m.bite/2); if (o.thick>.35*o.fang) { o.fang=std::sqrt(12*.15*m.bite/(kPi*kTooth*.35*.35*.35)); o.fang=std::min(o.fang,.45*gape); o.thick=.35*o.fang; } o.crown=.4*o.fang; o.broad=.6*o.thick; o.each=std::clamp(int(o.row/(2.6*o.broad)),3,30); }      // GIVEN(jaw-twist): three tenths of the bite go sideways, on two fangs
    else { o.kind=most==grass ? Bites::grinds : most==seeds ? Bites::cracks : Bites::crops; const double wears=most==grass ? 3e-3 : most==seeds ? 1e-3 : 7e-4; o.broad=std::max(std::sqrt(m.bite/(8*3e7)),.03*o.row); o.crown=std::min(wears*std::min(years,30.)+.6*o.broad,.5*gape+o.broad); o.each=std::clamp(int(o.row/(2.2*o.broad)),2,14); }      // GIVEN(jaw-wear): grass takes 3 mm of a tooth a year, seeds 1, leaves .7
    o.shows=o.fang>lip(b); return o; }

/// What a leg stands on: load: N at its peak; soil: Pa the ground carries (ground()). radius: of the whole sole, m; hoof: thickness of a plate of horn that spreads the load over it, m; a pad of flesh is as wide and spreads it by itself.
struct Sole { double radius=0, hoof=0; };
inline Sole sole(double load, double soil) { Sole o; o.radius=std::sqrt(std::max(load,0.)/(kPi*std::max(soil,1.))); o.hoof=o.radius*std::sqrt(1.24*std::max(soil,1.)*4/4e7); return o; }      // a round plate held at its rim, horn of 40 MPa, four times safe
}

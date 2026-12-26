#pragma once
// GENESIS, a body as matter: what a creature that grew from an egg consists of. No engine, no pictures, no way to grow it here; that is Embryo.h, and Descent.h
// chooses among those that grew. Movement, senses, skin and mind read this and nothing else.
//
// A body is a tree of rods. A rod is a stretch of flesh with a length, a girth and the tissues in it; any rod may carry others. Nothing says "leg", "arm", "wing"
// or "neck": a rod that touches the ground bears weight, a rod with a wide membrane pushes air or water, a rod that ends free and bends enough can hold. Whoever
// needs such a word works it out of the numbers, as Descent.h does.
//
// SI units: metres, kilograms, newtons, pascals, joules, seconds, radians. x to the left, y up, z forward, the ground at y = 0, the body at rest as it stands, lies or
// hangs. Rods come parents first, rod 0 is the root and has parent -1. At most kMostRods of them: the scene keeps the number of a bone in a byte.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::soma {

inline constexpr double kPi=3.14159265358979323846;
inline constexpr int kFormat=1;          // goes up when a field changes its meaning
inline constexpr int kMostRods=200;

struct V { double x=0, y=0, z=0;
    friend V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
    friend V operator-(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
    friend V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; } };
inline double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double len(V a) { return std::sqrt(dot(a,a)); }
inline V unit(V a) { const double l=len(a); return l>1e-12 ? a*(1/l) : V{0,1,0}; }

/// What flesh is made of. hard: whatever the lineage stiffens itself with, see Stuff; soft: skin and what holds the rest together.
enum Tissue : int { hard, muscle, soft, fat, organ, nerve, tissueCount };

/// The stiff stuff of a lineage. The same for all of its bones, plates and claws, but for how much mineral each holds (Rod::mineral).
struct Stuff { bool chitin=false; std::string mineral="apatite"; };      // the fibre: chitin or collagen; what hardens it

/// One rod. Its section is an ellipse: `side` runs across it, `up` is the other way across, `along` from a to b; all three are unit vectors at right angles.
struct Rod {
    int parent=-1; double at=1;                 // where on the parent it is fixed: 0 at its a, 1 at its b
    V a, b; V side{1,0,0}, up{0,1,0};
    double wideA=0, wideB=0, highA=0, highB=0;     // half axes of the whole flesh, skin included, at a and at b
    // Tissue
    std::array<double,tissueCount> kg{}; double mass=0;       // of this rod alone, membranes included
    V centre; std::array<double,3> inertia{};           // centre of mass; moments about it round side, up and along, kg m2
    double shell=0;                             // 0: the hard part is a core with the muscle round it, 1: it is a tube with the muscle in it; anything between can be
    double hardR=0, hardT=0;                     // outer radius of the hard tube at the middle and its wall; wall = radius: solid; 0: none, the rod holds itself by pressure
    double mineral=0;                           // share of the hard stuff that is mineral: by weight: gristle 0, antler .6, bone .67, tooth .9
    double stiff=0, strong=0, dense=0;            // of the hard stuff: Pa, Pa, kg/m3
    double skin=0, fat=0;                       // m: thickness of the skin and of the fat under it
    // Joint with the parent, at a. axis: the main one, in the coordinates of the body; it bends from `low` to `high` round it (rest = 0), and by `swing` and `twist` to both sides round the other two.
    V axis{1,0,0}; double low=0, high=0, swing=0, twist=0;
    double bendPa=0;                            // of a rod without hard parts: how strongly it can stiffen itself; it bends along its whole length and not at a joint
    // How it grew
    int chain=0, link=0, order=0;                // chain: the outgrowth it belongs to, link: which one of it from the root; order: 0 trunk, 1 grows out of the trunk, 2 out of those, ...
    int twin=-1;                                // its mirror image, -1 on the midline or if there is none
};

/// A muscle pulls between two points. Fixed to rods, points in the coordinates of the body at rest.
struct Muscle { int from=0, to=0; V start, end; double belly=0, area=0, fibre=0, kg=0, force=0, tendon=0, tendonArea=0, lever=0, slow=.5; int joint=0; double sign=1; };      // belly: radius, m; area: across the fibres, m2; fibre, tendon: m; tendonArea: m2; slow: share of slow fibres; force: N, greatest without moving; lever: m about the joint of the rod `joint`; sign: which way it turns it round its axis

/// Skin stretched from a rod: a wing, a fin, a frill. Quads between the points of `edge` (on the rods) and `rim`.
struct Membrane { std::vector<int> rods; std::vector<V> edge, rim; double area=0, thick=0; bool feathered=false; };      // area: one side, m2

/// Where a body touches the ground at rest. How it holds on: 0 flat skin, 1 a claw, 2 a sucker.
struct Touch { int rod=0; V at; double area=0; int grip=0; };

enum class Cover { bare, fur, feathers, scales, plates };
/// What lies on a rod outside. Plates cover `share` of the way round, centred on `facing`.
struct Coat { Cover cover=Cover::bare; double length=0, density=0, share=0, thick=0; V facing{0,1,0}; };      // length: of a hair, m; density: hairs a mm2; thick: of a plate, m

enum class Feels { light, sound, scent, touch, field };      // field: electric, in water
struct Sense { Feels what=Feels::light; int rod=0; V at, look{0,0,1}; double radius=0, cone=0, finest=0; int twin=-1; };      // radius: of the organ; cone: half angle it takes in; finest: of an eye, the smallest angle it tells apart, rad

/// Where food goes in. jaws: outgrowths that close on it, 0: it only sucks or swallows.
struct Mouth { int rod=0; V at, look{0,0,1}; double wide=0, gape=0, bite=0; int jaws=0; std::vector<int> helpers; };      // wide, gape: m; bite: N; helpers: chains that bring food to it

/// What lies inside, by what it does and not by a name (Viscera.h): how much of it is in a rod of the trunk.
enum class Work { breath, pump, clears, gut, wits };
struct Organ { Work what=Work::gut; int rod=0; double kg=0, volume=0; };      // volume: m3, with the air in it

/// How it lives, as reckoned by Descent.h on its planet.
struct Life {
    std::array<double,8> diet{};                // shares: see descent::Food
    double water=0;                             // share of its life under water, 1: always
    double warm=0;                              // 0: as warm as the world around, 1: keeps its own warmth
    double bodyC=0;                             // temperature it works at
    double restW=0, fieldW=0;                    // power at rest and over the whole day
    double walk=0, run=0, swim=0, fly=0;          // m/s, 0: cannot
    double oxygenW=0;                           // the most its lungs, gills or skin can feed, W
    double costJkgm=0;                          // to move a kilogram a metre the way it mostly moves
    double matureY=0, spanY=0, young=0, youngKg=0;    // years to grow up and to live, young a year, mass of a young one when its parents stop feeding it
    double fedY=0, atOnce=1;                    // years its parents raise it, from the egg on, and how many they raise at a time
    double perKm2=0; double brainKg=0;
};

struct Body {
    int format=kFormat; std::uint64_t seed=0; int species=-1, parent=-1; double bornMy=0;      // species: number in descent::Tree; parent: of its forebear there; bornMy: million years after the beginning
    Stuff stuff; std::vector<Rod> rods; std::vector<Muscle> muscles; std::vector<Membrane> membranes; std::vector<Coat> coats; std::vector<Sense> senses; std::vector<Organ> organs; Mouth mouth;       // coats: one a rod
    std::vector<Touch> ground;
    double mass=0, length=0, height=0, width=0; V centre; int mirror=1, fold=1;       // mirror: 1 left and right alike; fold: how many times it repeats round its axis, 1: it does not
    std::array<double,3> colour{.4,.35,.3}, colour2{.2,.17,.15}; double pattern=0;        // linear; back and belly, or ground and marks
    /// What Cloak.h worked out; `cloaked` says that it did, and then colour2 are the marks.
    bool cloaked=false; std::array<double,3> belly{.6,.5,.4}, sign{.8,.4,.1}; double signShare=0, gloss=.6, grain=0; int marks=0;       // signShare: of the skin; gloss: roughness; grain: m from mark to mark; marks: cloak::Marks
    Life life;
};

/// Where a kind lives. Descent.h fills these from the planet.
enum class Realm { open, bed, shore, ground, crowns, air };      // open water, the bottom, where both meet, dry land, up in what grows, on the wing
/// An outgrowth that could do more than carry: for whoever asks about hands.
struct Limb { int chain=0; bool bears=false; double length=0, reach=0, grip=0; int tips=1; bool bends=false; };      // bears: weight at rest; grip: N at its end; tips: ends it splits into; bends: along its whole length
/// A kind in the tree of a planet, living or gone. Every kind but the first has a forebear, so all of a planet are kin.
struct Kind {
    int number=0, parent=-1; double bornMy=0, goneMy=-1; bool alive=true;       // goneMy: -1 while it lives
    Realm realm=Realm::open; double mass=0, perKm2=0, meat=0; Life life; std::vector<Limb> limbs; int eyes=0; double pupil=0; double headKg=0;       // pupil: diameter of the largest eye, m; headKg: what the body can carry as brain and pay for
    int mirror=1, fold=1; double hard=0, shell=0; bool chitin=false; double seenY=0; std::string genome;      // the genome as text: embryo::grow() makes the body out of it; hard: share of the weight, 0: held by its own pressure; shell: 0 bones inside .. 1 outside; seenY: height of its eyes, m
};
struct Tree { std::uint64_t seed=0; double ageMy=0; std::vector<Kind> kinds; };

/// What is wrong with a body, empty if nothing is. For tests and for whoever makes bodies by hand.
inline std::string wrong(const Body& b) {
    if (b.rods.empty()) return "no rods"; if (int(b.rods.size())>kMostRods) return "too many rods"; if (b.coats.size()!=b.rods.size()) return "a coat for every rod"; if (b.rods[0].parent!=-1) return "rod 0 is the root";
    const int n=int(b.rods.size()); double m=0; const auto rod=[&](int i) { return i>=0 && i<n; };
    for (int i=0;i<n;++i) { const auto& r=b.rods[std::size_t(i)]; const std::string at=" at rod "+std::to_string(i); if (i && (r.parent<0 || r.parent>=i)) return "parents come first"+at; if (r.twin>=n || (r.twin>=0 && b.rods[std::size_t(r.twin)].twin!=i)) return "twins do not agree"+at;
        for (double v:{r.a.x,r.a.y,r.a.z,r.b.x,r.b.y,r.b.z,r.wideA,r.wideB,r.highA,r.highB,r.mass,r.inertia[0],r.inertia[1],r.inertia[2],r.stiff,r.strong}) if (!std::isfinite(v)) return "not a number"+at;
        if (len(r.b-r.a)<1e-7) return "no length"+at; if (std::min({r.wideA,r.wideB,r.highA,r.highB})<=0) return "no girth"+at; if (r.mass<=0) return "no mass"+at;
        if (std::fabs(dot(r.side,r.up))>1e-6 || std::fabs(dot(r.side,unit(r.b-r.a)))>1e-6 || std::fabs(dot(r.up,unit(r.b-r.a)))>1e-6) return "axes are not square"+at; if (r.low>0 || r.high<0) return "rest is outside the bend"+at; double k=0; for (double v:r.kg) { if (v<0) return "tissue below nothing"+at; k+=v; } if (std::fabs(k-r.mass)>1e-6*r.mass) return "tissues do not add up"+at; m+=r.mass; }
    if (std::fabs(m-b.mass)>1e-6*b.mass) return "rods do not add up"; for (const auto& u:b.muscles) if (!rod(u.from) || !rod(u.to) || !rod(u.joint)) return "a muscle without a rod"; for (const auto& s:b.senses) if (!rod(s.rod)) return "a sense without a rod"; for (const auto& g:b.ground) if (!rod(g.rod)) return "the ground without a rod"; for (const auto& w:b.membranes) { if (w.edge.size()!=w.rim.size() || w.edge.size()<2) return "a membrane without a rim"; for (int r:w.rods) if (!rod(r)) return "a membrane without a rod"; } return rod(b.mouth.rod) ? "" : "a mouth without a rod";
}

} // namespace aiverse::genesis::soma

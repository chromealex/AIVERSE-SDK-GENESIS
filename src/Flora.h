#pragma once
// GENESIS flora: one plant as a body made on the spot, from a handful of numbers. No files, no renderer. The twin of Creature.h.
//
// A plant is not picked from a list of species. Its genome says how wood branches, what stands on its roots, what a leaf looks like, how
// flesh swells where there is no wood, what the skin is and what hangs from it; every combination grows. Who lives on which planet and why
// is the matter of Herbarium.h. The parts, each in a file of its own and each blind to the others:
//
//   FloraWood.h    Wood  -> Skeleton: trunks, boughs, roots, lianas as strands, and anchors where foliage sits
//   FloraFlesh.h   Flesh -> bodies without wood: caps, columns, pads, bladders, cups, sails, coils, coral
//   FloraLeaf.h    Leaf, Bloom -> the atlas of sprigs, flowers and fruit, and the cards that wear it
//   FloraRind.h    Rind  -> picture of bark or skin, which meets itself on all four sides
//   FloraGrow.h    all of them together at three distances -> Model
//   FloraFile.h    Model -> the bytes examples/world/Forest.h reads
//
// Metres, y up, the ground is y = 0, the foot of the plant at the origin. Colours are linear reflectance; pictures hold sRGB.
// Same numbers, same plant, on every machine.
#include "Creature.h"

namespace aiverse::genesis::flora {
using creature::V; using creature::Dice; using creature::dot; using creature::cross; using creature::len; using creature::unit; using creature::mix; using creature::smooth; using creature::kPi;

// ---- the genome ------------------------------------------------------------------------------------------------------------------

enum class Order { spiral, opposite, whorl, two_rows };                     // how side axes and leaves stand round their stem
enum class Outline { cone, column, dome, umbrella, vase, weeping, tiers };   // of a crown: how long a bough is at each height
enum class Root { plain, flare, buttress, stilts, props, knees, mound };
/// Branches of one order, on those of the order before.
struct Axis {
    int count=8;                            // on one parent
    double from=.3, to=1;                   // the part of the parent that bears them, 0 at its foot
    double length=.4, taper=.7;             // against the length of the parent; how much of its radius it loses on the way
    double angle=60, spread=10;             // degrees off the parent; by how much they differ
    double lift=0, wander=.15;              // turns up (1) or hangs down (-1) along its way; how crooked it is
    Order order=Order::spiral; int whorl=4;
};
struct Wood {
    bool present=true;
    double height=18, radius=.35;           // of a grown plant; of the trunk above its foot
    int trunks=1; double fused=0;           // stems from one foot; 0 apart .. 1 one plaited column
    double lean=0, coil=0;                  // of the trunk: metres out of plumb per metre; turns of a helix
    double swell=0;                         // a bottle or barrel in the trunk, share of its radius
    int fork=0; double forkAngle=35;        // above 1: every axis ends by splitting in so many equal ones (dragon tree, doum palm), instead of side boughs
    int orders=2; Axis axis[3];             // boughs, branches, twigs
    Outline outline=Outline::dome;
    Root root=Root::flare; double rootHigh=.08, rootWide=.12; int roots=7;       // shares of the height
    double lianas=0, props=0, beard=0;      // 0..1: climbers on it and between its boughs, roots that come down from the boughs, moss that hangs
    double guests=0;                        // 0..1: rosettes and ferns that sit on its boughs
    double taper=.75, crook=.12;            // of the trunk: how much of its radius it loses up to its top; how far it strays from its line
    double flute=.15, twist=0; int joints=0;        // ribs down the trunk, 0 round .. 1 deep; their turns from foot to top; knots along it, as on bamboo
};
enum class Blade { lance, oval, heart, round, arrow, lobed, hand, strap, needle, scale, fan, spoon, star, ribbon, thread };
enum class Compound { simple, pinnate, twice_pinnate, palmate, frond, trifoliate };
enum class Veins { pinnate, parallel, radial, forked, net };
enum class Pattern { plain, veined, margined, spotted, striped, halved, flushed };      // variegation
struct Leaf {
    bool present=true;
    Blade blade=Blade::oval; Compound compound=Compound::simple; Veins veins=Veins::pinnate; Pattern pattern=Pattern::plain;
    double length=.12, width=.5;            // of the whole leaf with its leaflets, metres; width of one blade against its length
    int leaflets=9; int lobes=0; double deep=.4, teeth=0;     // teeth: 0..1 of the margin
    double holes=0;                         // 0..1: windows in the blade
    double curl=.2, droop=.3, wave=0;       // of the blade: along, down, along the margin
    double thick=.2, gloss=.45, shine=.5;   // 0 paper .. 1 flesh; roughness; light let through 0..1
    double dense=1;                         // leaves on a sprig against the usual
    Order order=Order::spiral;
    bool tuft=false;                        // all in rosettes at the ends of the axes, as on palms and dragon trees
    V top{.05,.11,.03}, under{.09,.15,.06}, vein{.16,.22,.08}, young{.12,.17,.04}, mark{.3,.05,.12};
    double glow=0;                          // living light, 0..1, along the veins
    double stalk=.12; int rosette=0;        // of a leaf against its length (in a tuft; half of it on a twig); leaves of a tuft, 0: as many as their width asks for
    double tip=.35, torn=0, sere=.006;      // 0 blunt .. 1 a long drip tip; 0 whole .. 1 split along its ribs by the wind, as a banana's; share of the leaves that are dying
};
enum class Corolla { none, star, bell, disc, trumpet, globe, spike, plume, cone };
struct Bloom { Corolla flower=Corolla::none; double size=.05, dense=.2; int petals=5; V petal{.6,.2,.3}, heart{.6,.45,.1}; bool onTrunk=false;       // onTrunk: straight on bark, as cocoa does
    double fruit=0, fruitSize=.05; V fruitColour{.35,.06,.03}; };
enum class Form { none, cap, column, pads, barrel, bladder, cup, tube, sail, coil, coral, bracket, lattice, cushion, puff };
struct Flesh {
    Form form=Form::none;
    double height=1, wide=.5;               // of the grown body; its radius against its height
    int count=1, ribs=0; double depth=.1;   // bodies in a clump; ribs round it and how deep
    int joints=1; double branch=0;          // segments one on another; 0..1 how often they divide
    double lean=.1, curve=.2, ragged=.1, thin=.1, spines=0;
    V skin{.2,.25,.12}, inside{.5,.35,.25}, mark{.4,.1,.08}; double gloss=.4, shine=.3, glow=0; Pattern pattern=Pattern::plain;
};
enum class Bark { fissured, plates, smooth, peeling, rings, scales, thorny, corky, plaited, fleshy, fibrous };
struct Rind { Bark kind=Bark::fissured; double rough=.5, tile=1.2; V base{.16,.11,.075}, deep{.04,.028,.02}, patch{.25,.22,.17}; double moss=0, lichen=0; V mossColour{.05,.08,.02}; double glow=0; };

/// What a plant grows from. Two genomes that differ in one number differ in that alone: every part draws its luck from its own dice.
struct Genome { std::uint64_t seed=1; Wood wood; Leaf leaf; Bloom bloom; Flesh flesh; Rind rind; };
/// Luck of one part of a plant: `part` is a number of your own, `copy` the individual (variants of a species differ in nothing else).
inline Dice dice(const Genome& g, int part, int copy=0) { return Dice(g.seed*0x100000001b3ull^std::uint64_t(part)*0x9e3779b97f4a7c15ull^std::uint64_t(copy+1)*0xc2b2ae3d27d4eb4full); }

// ---- what the parts hand to one another --------------------------------------------------------------------------------------------

struct Node { V at; double r=.01; };
enum class Kind { trunk, bough, twig, root, liana, prop, beard };
/// A round thing along a way. Points close where it bends.
struct Strand { std::vector<Node> nodes; Kind kind=Kind::bough; int order=0; double phase=0; };       // phase: 0..1, for the wind
/// Where foliage, a flower or a guest sits.
struct Anchor { V at, along, up; double size=1, open=1, phase=0; enum What { sprig, rosette, flower, fruit, guest, beard } what=sprig; int order=0; V heart{}; double bulk=0; };      // along: where it grows to; size against the usual; open: light there, 0 deep in the crown .. 1 outside; heart, bulk: middle and radius of the billow of foliage it belongs to, 0: none
struct Skeleton { std::vector<Strand> strands; std::vector<Anchor> anchors; double height=1, crown=1; };        // crown: radius

struct Vertex { V p, n, top; double u=0, v=0, open=1, sway=0, phase=0; };       // top: where the picture's top points along the surface; sway 0..1: freedom in the wind
/// Triangles, against the clock from outside. `rind` wears the picture of the skin (u, v in tiles of it, it repeats), `leaf` the atlas (u, v 0..1, v down, both faces seen).
struct Mesh { std::vector<Vertex> vertices; std::vector<std::uint32_t> index; };
struct Level { Mesh rind, leaf; };

/// RGBA, row 0 on top. As colour: sRGB and cover. As relief: normal x and y (128 = 0; x right, y up in the picture), light let through (rind: height), roughness.
struct Image { int w=0, h=0; std::vector<std::uint8_t> px; Image()=default; Image(int a, int b):w(a),h(b),px(std::size_t(a*b*4)) {} std::uint8_t* at(int x, int y) { return &px[std::size_t((y*w+x)*4)]; } const std::uint8_t* at(int x, int y) const { return &px[std::size_t((y*w+x)*4)]; } };
struct Skin { Image colour, relief; };
/// A place in the atlas: what it shows, its rectangle (0..1), its true size in metres and where it is held (0..1 of the rectangle, v down).
struct Cell { enum What { sprig, leaf, frond, flower, fruit, guest, beard, flesh } what=sprig; int kind=0; double u=0, v=0, w=1, h=1; double wide=.4, tall=.4, holdU=.5, holdV=1; };
struct Atlas { Skin skin; std::vector<Cell> cells; };

/// Three distances as Forest.h draws them: hand to a few crowns, the middle, and the caster of shadows.
inline constexpr int kLevels=3;
/// Upper bounds of triangles, rind and leaf together. A phone draws the second one near.
inline constexpr int kMost[kLevels]={26000,7000,1800};
struct Variant { Level level[kLevels]; std::vector<Strand> shoots; double height=1, crown=1; };      // shoots: wood too thin for the first level
struct Model { Genome genome; std::vector<Variant> variants; Skin leaves, rind; };

// ---- small tools all parts share ---------------------------------------------------------------------------------------------------

namespace detail {
inline std::uint32_t hash(int x, int y, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^s*0xcb1ab31fu; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; return h^h>>15; }
inline float part(std::uint32_t h) { return float(h>>8)*(1.f/16777216.f); }
/// Smooth noise -1..1 that repeats after nx, ny cells (0: never).
inline float noise(float x, float y, std::uint32_t s, int nx=0, int ny=0) {
    const float fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); x-=fx; y-=fy; const float u=x*x*(3-2*x), v=y*y*(3-2*y);
    const auto g=[&](int a, int b) { a+=i; b+=j; if (nx) a=(a%nx+nx)%nx; if (ny) b=(b%ny+ny)%ny; return part(hash(a,b,s)); };
    return 2*((g(0,0)*(1-u)+g(1,0)*u)*(1-v)+(g(0,1)*(1-u)+g(1,1)*u)*v)-1;
}
inline std::uint8_t srgb(double c) { c=std::clamp(c,0.,1.); return std::uint8_t(std::lround(255*(c<=.0031308 ? c*12.92 : 1.055*std::pow(c,1/2.4)-.055))); }
inline double linear(std::uint8_t b) { const double c=b/255.; return c<=.04045 ? c/12.92 : std::pow((c+.055)/1.055,2.4); }
/// The outline of a broad crown (dome, umbrella, vase), as FloraWood.h lays it out: metres above the ground where it begins, its depth and its
/// radius up to the outermost leaves, and roughly the surface it shows. Spires, floors, weeping and forked crowns and herbs are not `broad`.
struct Crown { bool broad=false; double base=0, deep=1, reach=1, area=1; };
inline Crown crownOf(const Genome& g, double H) {
    const Wood& w=g.wood; Crown c; c.broad=w.present && w.fork<2 && w.orders>=2 && H>1.8 && !(g.leaf.present && g.leaf.tuft) && (w.outline==Outline::dome || w.outline==Outline::umbrella || w.outline==Outline::vase);
    const double room=H*(1-std::clamp(w.axis[0].from,.06,.85)); c.reach=std::clamp(w.axis[0].length,.04,1.3)*H; c.deep=w.outline==Outline::umbrella ? std::min(room,std::max(.72*c.reach,.16*H)) : room; c.base=H-c.deep; c.area=kPi*c.reach*(w.outline==Outline::umbrella ? c.reach*1.15 : c.reach*.8+1.45*c.deep); return c;       // an umbrella is shallow however long its bole
}
/// The length of a twig with its leaves, as one card shows it: a whole branched one on a tree whose crown is wide, or it would stay bare.
inline double sprigSize(const Genome& g, double H) { const double L=std::clamp(g.leaf.length,.002,12.); const Crown c=crownOf(g,H); if (L>.5) return c.broad ? std::max(2.3*L,.066*std::sqrt(c.area)) : 4.4*L; const double most=c.broad ? .066*std::sqrt(c.area) : .042*H; return std::max(1.5*L,std::min(std::max(4.4*L,std::min(most,34*L)),H*.55)); }
/// Any direction square to d.
inline V aside(V d) { return unit(std::fabs(d.y)<.92 ? cross(V{0,1,0},d) : cross(V{1,0,0},d)); }
/// v turned about a unit axis by a radians.
inline V turn(V v, V axis, double a) { const double c=std::cos(a), s=std::sin(a); return v*c+cross(axis,v)*s+axis*(dot(axis,v)*(1-c)); }
}
} // namespace aiverse::genesis::flora

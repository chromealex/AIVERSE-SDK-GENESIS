#pragma once
// GENESIS creature: one animal as a body made on the spot, from a handful of numbers: skin, bones, movements. No files, no renderer.
//
// A body is a set of round cones hung on bones: a spine and limbs. They melt into one skin: a distance to all of them at once, limbs
// joined to the trunk by a smooth minimum. The skin is laid out as sheets round the spine and round every limb, and each point is pushed
// to where that distance is zero. Then the limbs are let into the trunk (CreatureWeld.h): what is left is one closed skin with common points
// where they meet, so it bends at a joint and cannot open there; the pictures are painted in space (CreatureSkin.h) and go on over the seam. Thin things (wings, sails, horns, shields, eyes)
// are sheets of their own. Coarser copies are the same sheets with fewer points.
//
// Metres; x to the left, y up, z forward, as glTF has it; the ground is y = 0. Names of bones and clips are those the scene knows
// (examples/world/Herd.h): neck*, head, tail*, ear*, femur*, toe*; Walk, Idle, Fly, Glide. Same numbers, same body.
#include <map>
#include <memory>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
#include "CreatureEye.h"
#include "WildKin.h"
#include "Paces.h"
#include "Manner.h"
#include <functional>
#include "CreatureNoise.h"

namespace aiverse::genesis::creature {

inline constexpr double kPi=3.14159265358979323846;
struct V { double x=0, y=0, z=0;
    friend V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
    friend V operator-(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
    friend V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; } };
inline double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double len(V a) { return std::sqrt(dot(a,a)); }
inline V unit(V a) { const double l=len(a); return l>1e-12 ? a*(1/l) : V{0,1,0}; }
inline V mix(V a, V b, double t) { return a*(1-t)+b*t; }
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
inline double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); }

struct Q { double x=0, y=0, z=0, w=1; };
inline Q operator*(Q a, Q b) { return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z}; }
inline Q back(Q q) { return {-q.x,-q.y,-q.z,q.w}; }
inline Q about(V axis, double a) { axis=unit(axis); const double s=std::sin(a/2); return {axis.x*s,axis.y*s,axis.z*s,std::cos(a/2)}; }
/// The shortest turn from one direction to another.
inline Q between(V a, V b) { a=unit(a); b=unit(b); const V c=cross(a,b); Q q{c.x,c.y,c.z,1+dot(a,b)}; const double l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); return l<1e-9 ? Q{1,0,0,0} : Q{q.x/l,q.y/l,q.z/l,q.w/l}; }

/// Luck that is the same on every machine.
struct Dice { std::uint64_t s; explicit Dice(std::uint64_t seed) : s(seed*0x9e3779b97f4a7c15ull^0x2545f4914f6cdd1dull) { if (!s) s=1; next(); next(); }
    std::uint64_t next() { s^=s>>12; s^=s<<25; s^=s>>27; return s*0x2545f4914f6cdd1dull; }
    double roll() { return double(next()>>11)/9007199254740992.0; }
    double in(double a, double b) { return a+(b-a)*roll(); }
    int pick(int n) { return std::min(n-1,int(roll()*n)); }
    bool luck(double p) { return roll()<p; } };

enum class Plan { walker, radial, serpent, flyer, floater, upright, home, whirl, seed };      // home: a tree with a village in its crown (Arbor.h); whirl: a small one that hangs under a turning disc of skin; seed: a bulb in a ball of fine threads, carried by the air
enum class Head { snout, beak, blunt, hammer, trunk, maw, jaw };      // jaw: long and narrow
enum class Cover { fur, feathers, scales, skin, chitin, plates };
enum class Marks { plain, stripes, spots, rings, net, saddle };
enum class Horn { none, spikes, curved, branched, nose, fan, brow, blade, veil, flags, spiral };      // brow: two over the eyes and one on the nose; blade: one flat crest back from the head; veil: skin between two thin horns; flags: a row of leaves that stand up; spiral: rolled up at the sides of the head

/// What cloth is made of, as a body feels it. Metres, kilograms.
struct Stuff { enum Kind { Linen, Wool, Felt, Leather, Fur, Leaf, Film, Down, Silk, Bark, Straw, kinds }; int kind=Linen; double thick=.0012, weight=.25, stiff=.15, warm=.1, tight=.2; V colour{.62,.55,.44}, plain{.62,.55,.44}, other{.62,.55,.44}; bool dyes=false; double keeps=0, hours=0; };      // stiff: 0 falls like water, 1 stands by itself; warm: clo; tight: how much rain it keeps out; plain, other: its colour before the pot and in the other dye; keeps: clo of the garment over the whole skin, hours: of work a year (Wardrobe.h)
/// One garment by its measures. Heights along the body: 0 the ankle, 1 the knee, 2 where the legs part, 3 the waist, 4 the neck; along an arm 0 the shoulder, 1 the wrist. Widths beyond the body as shares of it.
struct Piece {
    enum Part { Trunk, Skirt, Legs, Cape, Shank, Cuff, Cowl, Blanket }; int part=Trunk, layer=0; Stuff of; V trim{.5,.3,.1};
    double top=4, hem=2, sleeve=0, ease=.12, flare=0, sleeveEase=.2, sleeveFlare=0, open=0, girt=-1, girtWide=.036, neck=.042, scoop=0, length=.12, taper=0;      // open: half the gap in front, radians; girt: where a belt draws it in; neck: how wide the hole for the head is; scoop: how deep it goes in front
    bool cuff=false; int close=0, closes=0, band=0, fringe=0, stitch=0;      // close: 1 ties, 2 toggles, 3 a pin, 4 a lace, 5 buckles; band: rows of woven ornament at the hem; fringe: at the hem
};
/// A strap: from one place of the body to another; and what hangs on it.
struct Strap { int way=0; double wide=.02; bool buckle=false, plait=false; V colour{.25,.13,.06}; };      // way: 0 round the waist, 1 over the left shoulder, 2 over the right one, 3 round the chest, 4 and 5 round the thighs, 6 and 7 round a long body, before and behind
struct Bag { int kind=0; double at=0, size=1; int on=0; V colour{.35,.2,.1}; };       // kind: 0 a pouch, 1 a bag with a flap, 2 a skin for water, 3 a gourd, 4 a sheath with a blade, 5 a roll of bedding, 6 a coil of cord, 7 a row of tubes, 8 a box; at: angle round the body; on: 0 the belt, 1 a strap over the shoulder, 2 and 3 a long back, before and behind
struct Jewel { int kind=0; double at=0, size=1; int count=1; V colour{.8,.7,.4}, other{.3,.5,.5}; };     // kind: 0 a string of beads, 1 a plate on the chest, 2 rings on an arm, 3 tassels, 4 a band round the head, 5 a pin
/// What one of a people wears (Attire.h, Tailor.h).
struct Clothes { std::vector<Piece> pieces; std::vector<Strap> straps; std::vector<Bag> bags; std::vector<Jewel> jewels; bool boots=false; int motif=0; V cloth{.62,.55,.44}, trim{.7,.3,.1}, leather{.30,.17,.09}, metal{0,0,0}; double heat=53, own=.7; };
/// One that stands as we do (UprightBody.h), but need not look like us; reckoned in Upright.h. Shares of the height for the body, of the head for the head; about 1 or 0 where nothing is said.
struct Stand {
    double dome=0, back=0, face=1, jaw=1, chin=.5, brow=.3, muzzle=0;     // how high the skull rises, how far it runs back, how wide face and jaw are, how far the mouth stands out
    double stern=-.22, deep=0, fangs=0;      // the upper lids come down towards the nose, the eyes lie deep under the brow, teeth the lips do not cover
    double lobes=0, ridge=0, skew=0; bool across=false;      // the skull itself: flat lobes out to the sides, a thin high crest (across: from side to side, else from front to back), one side higher than the other
    V eye{.155,-.02,.1}, look{.2,0,1}, more, wide{.6,.3,1}; double lid=.6, ball=.07, few=0; int eyes=2, pupil=0; V iris{.46,.27,.045};      // place and way of the left eye; lid: how far the upper one is open, radians; more, wide, few: place, way and size of the eyes beyond two
    double nose=.5, broad=1, trunk=0, mouth=.12, low=-.30, smile=.3, lips=.4, folds=.3;      // nose: 0 only slits; trunk: its length, of the head; mouth: half its width; low: its height
    double throat=1, neck=0, shoulder=1, hip=1, belly=0, stoop=0, toe=1, tail=0;
    int ear=0; double point=.6, web=0, mane=0, horns=0, curl=0, gills=0, hood=0, knobs=0;            // ear: 1 a leaf, 2 round, 3 a fin; horns, gills: their length, of the head
    double spots=0, spot=.02, core=0, bands=0, coat=0, veins=0, plates=0, gloss=0, saddle=0, strokes=0, stripe=0, eyeband=0, bib=0, pale=.5, shade=.46;      // the skin
    double sip=0, gape=0, sneer=0, tusk=0, tuskUp=1, jowl=0, bristle=0, bend=0, flare=0, hoops=14, span=0, vane=1, ribs=9; int tusks=0;      // one that sips on the wing (HoverBody.h): the mouth, how far it stands open and on which side more; tusks in pairs, the length of the first, whether it stands in the lower jaw; how the trunk bends, widens at its tip and is ringed; a wing: its length in heights, its breadth against the usual, its ribs
    // Tresses.h: flesh that grows from the skull in tresses (pairs of them, one at the nape, length and thickness, how far they rise first), a great bare skull (width, height, length, furrow), pleats of loose skin, the marks of the face
    int locks=0, lockCount=0, ringKind=0, pleats=0; bool nape=false, lockAhead=true; double lock=0, lockFat=.1, rise=0, lockCurl=0, rings=4, ringDark=1, bulb=0, bulbs[4]{1,1,1,1}, veil=0, veils[7]{}, lockFrom=1.02, lockTurn=1.33, lockHigh=.86, lockEven=0; int mids=0, lockForm=0, cap=0, pose=0; V lockAt[6], lockWay[6], crown{.6,.55,.45}, ring{.03,.02,.02}, paint{.6,.55,.45};
    Clothes wear;
    wild::Wild wild;      // WildBody.h
};
/// The body of one that thinks and does not look like us at all (MindBody.h); reckoned in Minds.h. Lengths are shares of the whole height, angles in radians from straight ahead.
struct Form {
    int axis=0;                                                                 // 0 a post, 1 a long body with a raised front
    double clear=.2, wide=.2, deep=.2, waist=.8, dome=.14, high=1, sweep=0;     // height under the body; halves of its width and depth; waist: of wide; dome: radius of the head, high: how tall it is; sweep: how far the crown leans back
    double length=.8, pitch=1.1, snout=0, tail=.3;                              // of a long body: its length, how steeply the front rises, the muzzle in heads, the tail
    int legs=0, legKind=0; double reach=.3, leg=.05, knee=.3; int toes=3;       // all legs; kind: 1 with joints, 2 soft, 3 hard and pointed, 4 roots; reach: how far they stand out; knee: how high it goes
    int arms=2, armKind=1, tips=3, spare=0; double arm=.5, armThick=.03, armAt=.62, fan=.9;     // arms: those that work, 1 to 4; kind: 1 with joints, 2 soft, 3 with a pincer, 4 a branch; spare: more round the body; armAt: how far up the body
    int eyes=2; double eyeOut=.45, eyeUp=.15, stalk=0; bool ring=false;         // eyeUp: of the head; stalk: of the height; ring: evenly all round
    double swims=0; int gills=3;                                                        // one that lives in the water and never stood: fins on the flanks of that length and round the tail, gills behind the head
    double shell=0, crest=0, sac=0, beard=0, vane=0, lift=0;                    // lift: how high it hangs over the ground
    int crests=0, beards=0, vanes=0, leaves=0, swarm=1; bool suckers=false, still=false;      // swarm: of how many bodies one mind is made
    double rock=0; int drums=0, crown=0; bool alike=false;      // rock: a crust of mineral slabs; drums: round skins it hears with; crown: feelers that rise round the top; alike: every limb is a leg and an arm
    double mantle=0, mantleLong=1, bag=0, bagLong=1, ruff=0, fin=0, glass=0, glow=0, pattern=0, iron=0; int bags=0, lobes=0, pits=0; bool roof=false; V leaf{.06,.1,.03};      // mantle: half the width of a flat skin that lives on light, lobes: into how many it is cut; bag: radius of the bags of gas it hangs on; ruff: radius of a collar that stands up, in heads; fin: how high a ribbon along the back is; glass, glow, pattern, iron: 0..1, what the skin shows (Minds.h); pits: rows of organs that feel a current; roof: it stands on the lower side of ice
    int wits=0, zooids[4]{}; double bladder=0, unit=0;      // where the mind lives (Minds.h: 1 a pack, 2 a colony, 3 two kinds); of a colony how many bodies think, carry, eat, make; unit: how tall one body is, of the whole
};
/// The head, hands and feet of one of a people that thinks (Hominid.h).
struct Face { int kin=0, fingers=4, garb=0, strap=0, furs=0; double muzzle=.5, broad=1, neck=0, tail=.5, heel=.13, hand=1, foot=1, marks=0, hem=0, waist=0; V horn{.30,.20,.09}, blood{.45,.20,.16}; Stand own; Form form; };      // kin: hominid::Kin; muzzle, broad: 0..1 and a share of the usual; neck, tail, heel, hem, waist: shares of the height, neck over the usual one; garb: 0 hides, 1 cloth; horn: of beak, claw and shank

/// What a body is made from. Lengths in metres.
struct Genome {
    std::uint64_t seed=1;
    Plan plan=Plan::walker; Head head=Head::snout; Cover cover=Cover::skin; Marks marks=Marks::plain; Horn horn=Horn::none;
    int legs=2;                     // pairs; of a radial body single legs, of a floating one arms
    int wings=0, eyes=2;            // pairs of wings; eyes, all of them
    double trunk=1, wide=.3, deep=.36, hip=.7, thick=.07;       // length of the trunk, its width and depth, height of the hips, thickness of a thigh
    double neck=.4, rise=.6, skull=.25, tail=.5, tailThick=.5;     // rise of the neck in radians; thickness of the tail against the trunk
    double slope=0, sprawl=0;        // shoulders above hips, share of the hip; legs to the side, 0..1
    double hump=0, sail=0, spines=0, shield=0, ears=0, horns=.2, stalk=0;      // of the back: hump, sail, a row of spines; share of an armoured back; ears, horns in metres; eyes on stalks
    double span=0, chord=.3, sweep=.3;      // one wing
    int fingers=4;                  // that hold the skin of a wing
    double foreleg=0, frill=0, club=0, flank=0;     // metres: small arms of one that walks on two legs, a collar of bone behind the head, a knob at the end of the tail, spikes along the sides
    double pillar=0;                // 0..1: how much a leg is a column down to the foot, as under those who weigh tons
    bool level=false;               // the tail is carried straight out, against the weight of the front
    double eye=.03;                 // radius
    double speed=1;                 // of the walk or of the flight, metres a second
    double gravity=9.8;
    int arms=0; double arm=0, shag=0;      // of an upright body: pairs of arms, length of the upper ones; length of the locks of its coat
    int guise=0; double brush=0;    // of the leaf-eared folk (Folk.h): 1 carries a lamp, 2 gathers, 3 the eldest, 4 a child; length of the ringed tail
    V base{.35,.25,.16}, belly{.6,.5,.38}, mark{.12,.08,.06}, accent{.8,.4,.1};     // linear colours
    double whip=0, mane=0, fangs=0, keel=0;      // metres: two long feelers from the back of the head, flat quills round its back, teeth outside the lips, a crest under the jaw
    double nose=0, wrinkle=1;                    // metres: how long a trunk is, 0: down to the grass; depth of the folds of bare skin
    double yoke=0, broad=1, hind=.72;            // 0..1: the front pairs of legs close together and in step; how much wider a hammer is; the rear pair of wings against the front one
    double glow=0; V lit{.20,.62,.80};           // 0..1: marks that give light of their own at night (the third picture's blue), and their colour
    bool hunts=false; double soft=0;             // lives on others; 0..1: how far the ground gives under it, sand, snow or mud: what its feet are like (CreatureLimb.h)
    double gloss=.6, contrast=1;       // roughness; how sharply the marks stand out
    std::vector<Genome> mate;          // the other kind of two that live as one people (MindBand.h)
    Face face;                         // of guise 10 and more: trunk is its whole height, skull that of the head, wide its girth against the usual
    int shell=0; double shellHigh=.4, moss=0; int scutes=4;      // a shell round the trunk: 1 a dome, 2 flat, 3 with keels, 4 with spikes; its height against its width; 0..1: how much grows on it; plates in a row
    V iris{0,0,0}, claw{0,0,0};           // by Cloak.h: the colour of its eyes, and of claws, beaks and horns; black: nobody has said
    V dye{0,0,0}; double bleach=0, winter=0;      // of fur (CloakKin.h): the second pigment, black: nobody has said; how far the sun fades the tips; how white it turns on snow
    double wool=-1;                    // 0..1: how warm a coat of fur the climate asks for (dressed() of Bestiary.h); below 0: nobody has said
    double quills=0, quillThick=1;     // metres: stiff hairs all over the back
    int roll=0; double wheel=0, wheelWide=0, wheelBase=0;      // a body that rolls (CreatureRoll.h): 1 closes to a ring, 2 a ball in the wind, 3 rides on two nuts; of such a nut: radius, width, metres from one to the other
    int pipes=0, feelers=0, fans=0, ocelli=0; double pipe=0, feeler=0, fan=0, sac=0; V leaf{.10,.16,.04}; double tusk=0, coat=0; int tusks=1;      // CreatureStrange.h: chimneys, soft arms round the mouth, pairs of leaves, pairs of small eyes; their lengths in metres, the bladder against the skull; the colour that eats light; CreatureWool.h: length of the tusks and of the hanging hair, metres, and pairs of tusks
    int tailForm=0, nip=0, brood=0, coils=1; double tailSize=0, comb=0, spade=0, probe=0, web=0, gills=0, coil=0;      // CreatureTools.h: what a trade asks for; lengths in metres
    Manner manner;                     // of a people: how it shows what it feels, meets, looks (Signals.h)
    double grain=0, sign=-1;           // of a coat worked out by Cloak.h: metres from one mark to the next, 0: by lot; 0..1: how much of the accent is shown as the sign of the kind, below 0: as ever
};

struct Bone { std::string name; int parent=-1; V at; };
/// A cone between two balls, its section `flat` times as deep as it is wide.
struct Cone { V a, b; double ra=.1, rb=.1, flat=1; int bone=0, chain=0; V up{0,1,0}; };
struct Point { V p, n; float u=0, v=0; std::uint8_t joint[4]{}; float weight[4]{}; float open=1; V tint{1,1,1}; float loose=0; };      // tint: over the colour of the picture, 0..1; loose: how far wind and steps carry it, 1: as the hem of a light cape
/// A sheet of rows x columns points, column 0 and the last one lie on one another; its place in the pictures.
/// faces: its triangles; none means all squares of the grid. A limb has points after its grid: copies of the points `rim` of the trunk. root: share of a limb over which it grows out of the trunk. side: the own x of an eye.
struct Sheet { int rows=0, cols=0, what=0; std::vector<Point> points; double x=0, y=0, w=0, h=0; double long_=1, round=1; int limb=-1;
    std::vector<std::array<int,3>> faces; std::vector<int> rim; float root=0; V side{1,0,0}; int unit=0, same=-1, worn=-1; };      // what: 0 skin, 1 wing or sail, 2 horn, 3 shield, 4 eye, 5 hoof, 6 lock of hair, 7 feeler or thread, 8 disc of a whirl, 9 tooth, 10 and more: Arbor.h; worn: number of the piece it belongs to (Wardrobe.h), -1: none
struct Clip { std::string name; double seconds=1; std::vector<std::vector<Q>> turns; std::vector<V> root; std::vector<double> size; double speed=0, duty=0; };        // speed: m/s at which its feet stand still, duty: share of the cycle a foot is down, both 0 where nothing walks; turns[bone][key]; size: of every bone for the whole clip, empty: 1 (a tool that is not in the hand has none)
struct Body { std::vector<Bone> bones; std::vector<std::vector<Sheet>> copies; std::vector<Clip> clips; std::vector<V> eyes, nostrils; V mouth; V headAt; double eye=.03, speed=1, length=1, tall=1, wide=1, size=1; V sac; double sacWide=0; Genome genome; int canvas=1024; struct Unit { V at; Q turn; }; std::vector<Unit> units; std::vector<Body> parts; double unit=1; std::vector<double> balls; std::vector<std::pair<V,double>> organs; };        // balls: how large each eye is, where they differ; units: where each of the bodies stands that make up one mind (MindBand.h), parts: whose genome, head and eyes each of them has, unit: how tall one is; canvas: side of its pictures, set by paint()

inline constexpr int kKeys=24, kCopies=4;

/// The pupil by the way of life: a slit for hunters and for small ones close to the ground, who judge a jump, a level bar for grazers, who watch the whole horizon, a disc for the tall and for those who fly.
inline eye::Pupil pupilOf(const Genome& g) {
    using P=eye::Pupil; if (g.guise>=10) return g.face.kin==3 ? P::bead : g.face.kin<3 ? P::wide : g.face.own.pupil==1 ? P::bead : g.face.own.pupil==2 ? P::bar : g.face.own.pupil==3 ? (g.face.own.fangs>0 ? P::stare : P::slit) : g.face.own.pupil==4 ? P::man : P::wide; if (g.guise || g.plan==Plan::upright) return P::bead; if (g.cover==Cover::chitin) return P::facets; if (g.plan==Plan::flyer || g.plan==Plan::floater || g.plan==Plan::whirl) return P::disc;
    if (g.head==Head::maw || g.head==Head::jaw || g.plan==Plan::serpent || (g.fangs>0 && g.hip<1.6)) return P::slit; if (g.cover==Cover::scales && g.hip<.7) return P::slit; if (g.plan==Plan::radial || g.pillar>=.7 || g.head==Head::beak) return P::disc; return P::bar;
}
/// Linear colour of the iris: gold to green in those who hunt, brown in those who graze, each with something of the colour its kind is known by.
inline V irisOf(const Genome& g) {
    if (g.iris.x+g.iris.y+g.iris.z>0) return g.iris;
    if (g.guise>=10 && g.face.kin==3) return V{.30,.105,.014};      // amber beads
    const double k=double(g.seed>>7&3)/3; const auto p=pupilOf(g); const V own=g.accent*(.45/std::max({g.accent.x,g.accent.y,g.accent.z,.05})); if (p==eye::Pupil::man && g.guise<10) return mix(mix(V{.17,.070,.022},V{.13,.21,.28},k),own,.25); if (p==eye::Pupil::bead) return V{.10,.052,.022}; if (p==eye::Pupil::facets) return mix(V{.30,.20,.10},own,.6);
    if (g.guise>=10 && g.face.kin>3) return g.face.own.iris; if (g.guise>=10) { static constexpr V light[]{{.34,.13,.026},{.40,.30,.055},{.52,.22,.030}}; return mix(light[g.face.kin%3],own,.12+.10*k); } if (p==eye::Pupil::bar) return mix(mix(V{.26,.125,.036},V{.40,.24,.075},k),own,.16); return mix(mix(V{.70,.31,.030},V{.42,.44,.075},k),own,p==eye::Pupil::slit || p==eye::Pupil::stare ? .18 : .30);
}

} // namespace aiverse::genesis::creature
#include "CreatureWeld.h"
namespace aiverse::genesis::creature {

namespace detail {
struct Node { V at; double wide=.1, deep=.1; int bone=0; };
/// A run of nodes with a skin of its own round it.
struct Chain { std::vector<Node> nodes; bool spine=false; int foot=-1; double join=0; bool bare=false; int of=-1; bool blunt=false; };       // blunt: ends wide, as a palm does before its fingers; join: metres over which it melts into the others; bare: only a swelling of the others' skin; of: of the skin of that limb alone
struct Leg { int a=-1, b=-1, c=-1, foot=-1; double phase=0, thick=0; V ahead{0,0,1}; int limb=0; };
struct Wing { int side=1, bones[3]{}; V root, tip; double chord=.3, phase=0; };
constexpr int kEar=50;      // kind of a thin sheet that is an ear; its limb is -2
struct Thin { int what=1, kind=0, on=-1; std::vector<std::vector<V>> rows; std::vector<std::vector<std::pair<int,double>>> weights; };     // rows closed round; weights by row; on: the digit whose skin it is
}
} // namespace aiverse::genesis::creature
#include "CreatureArmour.h"
#include "CreatureStrange.h"
#include "CreatureTools.h"
#include "CreatureWool.h"
namespace aiverse::genesis::creature {
namespace detail {

inline V catmull(const std::vector<Node>& n, double t, double& w, double& d) {
    const int last=int(n.size())-1; t=std::clamp(t,0.0,double(last)); const int i=std::min(int(t),last-1); const double f=t-i;
    const auto& b=n[std::size_t(i)]; const auto& c=n[std::size_t(i+1)]; const Node a=i ? n[std::size_t(i-1)] : Node{b.at*2-c.at,b.wide,b.deep,0}, e=i+2<=last ? n[std::size_t(i+2)] : Node{c.at*2-b.at,c.wide,c.deep,0};
    const auto s=[&](double p, double q, double r, double z) { return .5*(2*q+(r-p)*f+(2*p-5*q+4*r-z)*f*f+(3*q-p-3*r+z)*f*f*f); };
    w=std::max(.0005,mix(b.wide,c.wide,f*f*(3-2*f))); d=std::max(.0005,mix(b.deep,c.deep,f*f*(3-2*f))); return {s(a.at.x,b.at.x,c.at.x,e.at.x),s(a.at.y,b.at.y,c.at.y,e.at.y),s(a.at.z,b.at.z,c.at.z,e.at.z)};
}
inline double toCone(const Cone& c, V p, double* along=nullptr) {
    const V ab=c.b-c.a, ap=p-c.a; const double l=std::max(dot(ab,ab),1e-12), t=std::clamp(dot(ap,ab)/l,0.0,1.0), r=mix(c.ra,c.rb,t); if (along) *along=t;
    const V off=ap-ab*t; if (std::fabs(c.flat-1)<.02) return len(off)-r;
    const double y=dot(off,c.up), side=std::sqrt(std::max(0.0,dot(off,off)-y*y)), q=std::hypot(side/r,y/(r*c.flat)), d=len(off); if (q<1e-6) return -r*std::min(1.0,c.flat);
    return (q-1)*d/q;
}
/// The whole body as one distance.
struct Flesh {
    std::vector<Cone> cones; std::vector<double> join;       // by chain
    std::function<double(V,double)> more;       // what is carved by hand and melts into the cones: place, distance to them
    double soft=.26;      // over which part of its thickness a joint spreads
    std::vector<char> mute;      // by chain: a muscle rounds the skin but has no say in what bone it hangs on, or it would jerk at every joint it crosses
    struct Ball { V mid; double r=0; }; struct Run { std::size_t from=0, to=0; Ball all; }; std::vector<Ball> balls; std::vector<Run> runs;      // round every cone and every chain: most of them are too far to matter
    void bound() {
        balls.clear(); runs.clear(); for (const auto& c:cones) balls.push_back({(c.a+c.b)*.5,len(c.b-c.a)*.5+std::max(c.ra,c.rb)*std::max(1.,c.flat)});
        for (std::size_t i=0;i<cones.size();) { Run r; r.from=i; while (i<cones.size() && cones[i].chain==cones[r.from].chain) ++i; r.to=i; V m; for (std::size_t k=r.from;k<i;++k) m=m+balls[k].mid*(1./double(i-r.from)); r.all.mid=m; for (std::size_t k=r.from;k<i;++k) r.all.r=std::max(r.all.r,len(balls[k].mid-m)+balls[k].r); runs.push_back(r); }
    }
    std::function<bool(V,double&)> alone;       // true where nothing else is near: the distance to it
    std::vector<const Flesh*> touch; double fillet=0;      // of a limb its digits, of a digit its limb: the skins of both rise towards each other where they meet
    double at(V p) const { if (double e=0;alone && alone(p,e)) return e; double d=core(p); if (fillet<=0 || d>fillet) return d; double other=1e9; for (const Flesh* f:touch) other=std::min(other,f->core(p)); if (other<d+fillet) { const double h=std::min(1.,(fillet-other+d)/fillet); d-=h*h*fillet*.25; } return d; }
    double core(V p) const { const double d=cone(p); return more ? more(p,d) : d; }
    double cone(V p) const {
        if (!runs.empty()) {
            double all=1e9; bool first=true; for (const auto& r:runs) { const double k=join[std::size_t(cones[r.from].chain)]; if (!first && len(p-r.all.mid)-r.all.r>=all+k) continue;
                std::size_t near=r.from; if (r.to-r.from>3) { double best=1e18; for (std::size_t i=r.from;i<r.to;++i) { const V d=p-balls[i].mid; const double e=dot(d,d); if (e<best) { best=e; near=i; } } }      // the closest first: it lets nearly all the others be passed over
                double own=toCone(cones[near],p);
                for (std::size_t i=r.from;i<r.to;++i) { if (i==near) continue; const V d=p-balls[i].mid; const double far=own+balls[i].r; if (own<1e8 && (far<=0 || dot(d,d)>=far*far)) continue; own=std::min(own,toCone(cones[i],p)); }
                if (first) { all=own; first=false; } else { const double h=std::max(k-std::fabs(all-own),0.0)/k; all=std::min(all,own)-h*h*k*.25; } }
            return all; }
        double all=1e9; int chain=-1; double own=1e9; bool first=true;
        const auto melt=[&] { if (first) { all=own; first=false; return; } const double k=join[std::size_t(chain)], h=std::max(k-std::fabs(all-own),0.0)/k; all=std::min(all,own)-h*h*k*.25; };
        for (const auto& c:cones) { if (c.chain!=chain) { if (chain>=0) melt(); chain=c.chain; own=1e9; } own=std::min(own,toCone(c,p)); }
        if (chain>=0) melt(); return all;
    }
    V slope(V p, double e) const { const V a{e,-e,-e}, b{-e,-e,e}, c{-e,e,-e}, d{e,e,e}; return unit(a*at(p+a)+b*at(p+b)+c*at(p+c)+d*at(p+d)); }
    void hang(Point& o) const {
        struct W { double w; int bone; }; std::vector<W> by; double least=1e9; std::vector<double> d(cones.size()); const auto silent=[&](std::size_t i) { return !mute.empty() && mute[std::size_t(cones[i].chain)]; }; const bool balled=balls.size()==cones.size();
        if (balled && !cones.empty()) { std::size_t near=0; double best=1e18; for (std::size_t i=0;i<cones.size();++i) { if (silent(i)) continue; const V e=o.p-balls[i].mid; const double q=dot(e,e); if (q<best) { best=q; near=i; } } if (best<1e17) least=toCone(cones[near],o.p); }
        for (std::size_t i=0;i<cones.size();++i) { if (silent(i)) { d[i]=1e9; continue; } if (balled) { const V e=o.p-balls[i].mid; const double far=least+balls[i].r+5.6*(soft*(cones[i].ra+cones[i].rb)*.5+1e-4); if (far>0 && dot(e,e)>far*far) { d[i]=1e9; continue; } } least=std::min(least,d[i]=toCone(cones[i],o.p)); }
        for (std::size_t i=0;i<cones.size();++i) { const double s=soft*(cones[i].ra+cones[i].rb)*.5+1e-4, w=std::exp(-(d[i]-least)/s); if (w<.004) continue; bool had=false; for (auto& b:by) if (b.bone==cones[i].bone) { b.w=std::max(b.w,w); had=true; } if (!had) by.push_back({w,cones[i].bone}); }
        std::sort(by.begin(),by.end(),[](const W& a, const W& b) { return a.w>b.w || (a.w==b.w && a.bone<b.bone); }); if (by.size()>4) by.resize(4); double sum=0; for (auto& b:by) sum+=b.w;
        for (std::size_t i=0;i<4;++i) { o.joint[i]=i<by.size() ? std::uint8_t(by[i].bone) : 0; o.weight[i]=i<by.size() ? float(by[i].w/sum) : 0; }      // a point is hung more than once
    }
};

/// How far the skin stands out over the smooth body, metres: scutes along the back, folds where it bends, the row of the vertebrae. A function of
/// place alone, so that the mesh, the pictures and both sides of a seam agree. gap: 1 on open skin, 0 at the bottom of a groove; least: the finest thing worth drawing.
struct Relief {
    float S=1, x0=0, scute=0, ring=0, fold=0, ridge=0, wide=1; bool round=false; std::uint32_t seed=0; Cover cover=Cover::skin;
    Relief()=default;
    explicit Relief(const Genome& g, double size) : S(float(size)), round(g.plan==Plan::radial), seed(std::uint32_t(g.seed*2654435761u)^0x5eedu), cover(g.cover) {
        const bool bare=g.guise || g.plan==Plan::upright || g.plan==Plan::seed || g.plan==Plan::whirl; if (bare) { S=0; return; }
        scute=cover==Cover::plates ? .24f : cover==Cover::scales ? .120f : 0; fold=(cover==Cover::skin ? .020f : cover==Cover::scales ? .010f : cover==Cover::plates ? .008f : 0)*float(.4+.6*g.wrinkle); ridge=cover==Cover::chitin || round || g.plan==Plan::floater ? 0 : g.shield>0 || g.sail>0 ? .006f : .020f; wide=float(g.wide); if (cover==Cover::chitin && !round) { ring=std::max(.10f,float(g.trunk/size)/6.5f); x0=float(g.trunk/size)*.5f; } }
    float at(V p, V n, float least, float& gap, float& who) const {
        gap=1; who=.5f; if (S<=0) return 0; const float x=float(p.x)/S, y=float(p.y)/S, z=float(p.z)/S, up=float(n.y); float h=0;
        if (scute>0) { const float zone=float(cover==Cover::plates ? smooth(-.45,.0,up) : smooth(.02,.50,up)); if (zone>0 && scute*S>least*3) { float a, b; const float k=1/scute; cells(x*k,y*k,z*k*.80f,seed+31,a,b,who); const float rim=float(smooth(.02,.26,b-a)), dome=rim*(1-.32f*a); h+=scute*.15f*dome*zone; gap=std::min(gap,1-zone*(1-rim)); } }
        if (ring>0) { const float f0=(z+x0+std::fabs(x)*.25f)/ring, f=f0-std::floor(f0), k=float(smooth(0,.10,f)*smooth(1.,.93,f)); h+=ring*.13f*k*(1.15f-.5f*f)*(.6f+.4f*up); gap=std::min(gap,k); who=f; }
        if (fold>0) { for (int i=0;i<2;++i) { const float l=i ? .115f : .30f; if (l*S<least*3) break; const float q=std::fabs(noise(x/l+7.f*float(i),y/l*.75f,z/l*1.5f,seed+41+std::uint32_t(i))), k=float(smooth(0,.20,q)); h-=fold*(1-k)*(i ? .5f : 1.f); gap=std::min(gap,.45f+.55f*k); } }
        if (ridge>0) { const float k=x/.085f, on=std::exp(-k*k)*float(smooth(.55,.9,up)); h+=ridge*on*(.55f+.45f*std::cos(z*6.2831853f/.19f)); }
        return h*S; }
};

} // namespace detail
} // namespace aiverse::genesis::creature
#include "CreatureRoll.h"
namespace aiverse::genesis::creature {
namespace detail {

} // namespace detail
} // namespace aiverse::genesis::creature
#include "CreatureLimb.h"
namespace aiverse::genesis::creature {
namespace detail {

struct Maker {
    const Genome& g; Relief relief; Dice dice; Body body; std::vector<Chain> chains; std::vector<Leg> legs; std::vector<Wing> wings; std::vector<Thin> thin; Flesh flesh; std::vector<std::vector<int>> arms; std::vector<std::vector<int>> whips; std::vector<int> spine, tails, necks, ears; struct Hand { V at, way, palm; double size; int bone, limb; }; std::vector<Hand> hands; std::deque<Flesh> digits_; std::vector<limb::Digit> fingers; int face=-1; int head=0, trunkBone=0; struct Ball { V at; double r; int bone; V look{0,0,1}; }; std::vector<Ball> eyes;

    explicit Maker(const Genome& genome) : g(genome), relief(genome,genome.plan==Plan::home ? 1 : std::cbrt(genome.trunk*genome.wide*genome.deep)), dice(genome.seed) {}
    int bone(const std::string& n, V at, int parent) { body.bones.push_back({n,parent,at}); return int(body.bones.size())-1; }
    double scale() const { return std::cbrt(g.trunk*g.wide*g.deep); }

    // ---- where things are
    /// The trunk with neck, head and tail, along z; returns the chain that runs from the tip of the tail to the snout.
    Chain backbone(double y0, double y1) {
        Chain c; c.spine=true; const double T=g.trunk, z0=-T/2, z1=T/2, W=g.wide/2, D=g.deep/2; bone("root",{0,0,0},-1);
        const auto high=[&](double f) { return mix(y0,y1,f)+g.hump*g.deep*std::exp(-std::pow((f-.68)/.24,2))*.5; };
        const int pelvis=bone("pelvis",{0,high(.12),z0+T*.12},0), middle=bone("spine1",{0,high(.45),z0+T*.45},pelvis), chest=bone("chest",{0,high(.75),z0+T*.75},middle); trunkBone=middle; spine={pelvis,middle,chest};
        // Tail, from its tip.
        const int nt=g.tail<.02 ? 0 : 4; std::vector<Node> tail; int up=pelvis; const double droop=g.plan==Plan::flyer || g.plan==Plan::floater || g.plan==Plan::whirl ? .02 : dice.in(.12,.55)*(g.level ? .2 : 1), rTail=std::min(W,D)*g.tailThick;
        for (int i=0;i<nt;++i) { const double f=double(i)/nt; V p{0,high(0)-g.tail*f*droop*(1.2-.5*f),z0-g.tail*f*.95}; tailed(g,f,{0,high(0),z0},p); up=bone("tail"+std::to_string(i),p,up); tails.push_back(up); }
        for (int i=nt;i>=1;--i) { const double f=double(i)/nt; const double y=std::max(high(0)-g.tail*f*droop*(1.2-.5*f),rTail*.25+.01), r=rTail*std::pow(1-f*(g.tailForm ? .80 : .94),.8); V p{0,y,z0-g.tail*f*.95}; tailed(g,f,{0,high(0),z0},p); tail.push_back({p,r,r*1.05,tails[std::size_t(i-1)]}); }
        if (g.club>0 && nt) { const V e=tail[0].at; const int own=tails.back(); const double k=g.club, y=std::max(e.y,k*.8); tail[0]={{0,y,e.z+k*1.3},tail[0].wide+k*.12,tail[0].deep+k*.12,own}; tail.insert(tail.begin(),{{{0,y,e.z-k*1.25},k*.25,k*.2,own},{{0,y,e.z-k*.75},k*.9,k*.6,own},{{0,y,e.z},k*1.05,k*.68,own}}); }
        c.nodes=tail;
        if (!nt) c.nodes.push_back({{0,high(0),z0-W*.25},W*.12,D*.12,pelvis});
        const double lean_=(g.head==Head::maw || g.head==Head::jaw ? 1. : g.skull>.24*g.trunk ? .45 : 0.);      // who hunts has a drawn-in waist under a deep chest, who grazes a round belly
        c.nodes.push_back({{0,high(.02),z0+T*.02},W*mix(.58,.8,g.tailThick),D*.68,pelvis});
        c.nodes.push_back({{0,high(.16)+D*.03,z0+T*.16},W*.90,D*.90,pelvis});
        c.nodes.push_back({{0,high(.34)+D*mix(-.03,.15,lean_),z0+T*.34},W*mix(.95,.78,lean_),D*mix(.97,.79,lean_),pelvis});
        c.nodes.push_back({{0,high(.52)-D*mix(.10,.0,lean_),z0+T*.52},W*mix(1.08,.98,lean_),D*mix(1.10,1.0,lean_),middle});
        c.nodes.push_back({{0,high(.74)-D*.06,z0+T*.74},W*.98,D*1.10,chest});
        c.nodes.push_back({{0,high(.94)+D*.08,z0+T*.94},W*.70,D*.86,chest});
        // Neck: a bow from the chest up, then forward.
        const int nn=g.neck>g.trunk*1.1 ? 6 : 3; const V n0{0,high(.94)+D*.12,z0+T*.94}; const double s=g.skull; up=chest; V p=n0;
        for (int i=0;i<nn;++i) { const double f=double(i)/nn, a=g.rise*(1.15-.45*f); up=bone("neck"+std::to_string(i),p,up); necks.push_back(up); p=p+V{0,std::sin(a),std::cos(a)}*(g.neck/nn); if (g.neck>s*.3 && (i<nn-1 || g.neck>s*.5)) { const double r=mix(std::min(W,D)*.74,s*.29,std::pow((i+1.)/nn,.78)); c.nodes.push_back({p,r*.84,r*1.22,up}); } }
        head=bone("head",p,up); body.headAt=p; const double a=std::min(g.rise*.2,.25)-(g.rise>.9 ? .35 : .12); const V f{0,std::sin(a),std::cos(a)}, u{0,std::cos(a),-std::sin(a)};
        const auto at=[&](double z, double y) { return p+f*(z*s)+u*(y*s); };
        switch (g.head) {
        case Head::snout: c.nodes.push_back({at(.28,.06),s*.31,s*.33,head}); c.nodes.push_back({at(.62,-.02),s*.215,s*.225,head}); c.nodes.push_back({at(.86,-.07),s*.170,s*.180,head}); c.nodes.push_back({at(.99,-.09),s*.150,s*.150,head}); break;
        case Head::beak: c.nodes.push_back({at(.26,.05),s*.33,s*.35,head}); c.nodes.push_back({at(.5,.0),s*.20,s*.23,head}); c.nodes.push_back({at(.95,-.10),s*.075,s*.12,head}); c.nodes.push_back({at(1.25,-.26),s*.02,s*.03,head}); break;
        case Head::blunt: c.nodes.push_back({at(.25,.08),s*.38,s*.42,head}); c.nodes.push_back({at(.58,.0),s*.36,s*.36,head}); c.nodes.push_back({at(.78,-.06),s*.29,s*.25,head}); c.nodes.push_back({at(.88,-.09),s*.21,s*.18,head}); break;
        case Head::hammer: if (g.broad>1) { c.nodes.push_back({at(.24,.06),s*.33,s*.34,head}); c.nodes.push_back({at(.60,-.02),s*.27,s*.25,head}); c.nodes.push_back({at(.95,-.12),s*.21,s*.16,head}); c.nodes.push_back({at(1.08,-.15),s*.12,s*.08,head});
                Chain bar; bar.join=s*.30; const double B=s*.62*g.broad; for (double end:{-1.,1.}) { bar.nodes.clear(); for (double x:{0.,.6,.90,1.}) { const double q=x*end; bar.nodes.push_back({at(.80-.16*x*x,.05+.06*x)+V{q*B,0,0},s*(x>.95 ? .10 : x>.8 ? .20 : .17),s*(x>.95 ? .07 : x>.8 ? .13 : .13),head}); } chains.push_back(bar); } break; }
            c.nodes.push_back({at(.22,.04),s*.34,s*.30,head}); c.nodes.push_back({at(.48,.04),s*.62*g.broad,s*.19,head}); c.nodes.push_back({at(.70,.0),s*.50*g.broad,s*.13,head}); c.nodes.push_back({at(.83,-.02),s*.30,s*.07,head}); break;
        case Head::trunk: c.nodes.push_back({at(.25,.1),s*.42,s*.46,head}); c.nodes.push_back({at(.58,-.02),s*.27,s*.30,head}); { const double L=g.nose>0 ? g.nose : std::max(p.y*.86,s*.9); int k=head; V q=at(.72,-.16); for (int i=0;i<5;++i) { k=bone("nose"+std::to_string(i),q,k); const double h=(i+1)/5.; q=q+V{0,-std::cos(.5*(1-h)),std::sin(.62*(1-h))+.10*h}*(L/5.4); const double r=s*mix(.17,.055,std::pow(h,.8)); c.nodes.push_back({q,r,r,k}); } } break;
        case Head::jaw: c.nodes.push_back({at(.22,.06),s*.25,s*.27,head}); c.nodes.push_back({at(.50,.0),s*.18,s*.19,head}); c.nodes.push_back({at(.88,-.07),s*.095,s*.125,head}); c.nodes.push_back({at(1.16,-.115),s*.092,s*.112,head}); c.nodes.push_back({at(1.31,-.135),s*.080,s*.090,head}); break;
        case Head::maw: c.nodes.push_back({at(.24,.05),s*.40,s*.36,head}); c.nodes.push_back({at(.58,.01),s*.345,s*.285,head}); c.nodes.push_back({at(.86,-.02),s*.265,s*.225,head}); c.nodes.push_back({at(1.07,-.055),s*.195,s*.170,head}); break;
        }
        body.mouth=at(.7,-.12);
        if (g.plan!=Plan::floater && g.plan!=Plan::whirl && g.cover!=Cover::chitin) {      // swellings: a brow over each eye, the muscle that shuts the jaw, a crown behind; the nostrils
            const double x=g.head==Head::jaw ? .17 : g.head==Head::hammer ? .27 : g.head==Head::blunt || g.head==Head::trunk ? .27 : g.head==Head::maw ? .27 : .20, z=g.head==Head::maw ? .45 : g.head==Head::jaw ? .34 : .42; const bool eats=g.head==Head::maw || g.head==Head::jaw; const auto lump=[&](V a, V b, double ra, double rb, double join) { Chain q; q.bare=true; q.join=join; q.nodes={{a,ra,ra,head},{b,rb,rb,head}}; chains.push_back(q); };
            for (int side:{1,-1}) { const V o{side*s,0,0}; if (g.eyes>1) lump(at(z-.17,eats ? .27 : .24)+o*(x*.92),at(z+.15,eats ? .245 : .215)+o*(x*.88),s*.085,s*.055,s*.09); lump(at(.06,-.10)+o*(x*.72),at(.34,-.14)+o*(x*.62),s*(eats ? .19 : .16),s*.10,s*.14); }
            const double tip=g.head==Head::jaw ? 1.22 : g.head==Head::maw ? 1.08 : g.head==Head::blunt ? .80 : g.head==Head::snout ? .96 : 0; if (tip>0) for (int side:{1,-1}) body.nostrils.push_back(at(tip,g.head==Head::blunt ? .10 : .04)+V{side*s*(g.head==Head::blunt ? .13 : g.head==Head::maw ? .11 : .075),0,0}); }
        // Eyes on the skull, more of them in a row over the first two.
        const double wide=g.head==Head::hammer ? (g.broad>1 ? .31 : .60) : g.head==Head::jaw ? .21 : g.head==Head::blunt ? .33 : g.head==Head::trunk ? .34 : g.head==Head::maw ? .33 : .25, far=g.head==Head::hammer && g.broad<=1 ? .50 : g.head==Head::maw ? .45 : g.head==Head::jaw ? .34 : .42;
        for (int i=0;i<g.eyes/2;++i) for (int side:{1,-1}) eyes.push_back({at(far-i*.20,.15+i*.07)+V{side*wide*s*(1-i*.16),i ? 0. : g.stalk*s,0},g.eye*(i ? .62 : 1.),head});
        if (g.eyes%2) eyes.push_back({at(.42,.40),g.eye*.8,head});
        if (g.stalk>0) for (int i=0;i<std::min(2,g.eyes);++i) { Chain e; e.join=s*.12; const V a=at(far-.1,.1)+V{(i ? -1 : 1)*wide*s*.5,0,0}, b_=eyes[std::size_t(i)].at; e.nodes={{a,g.eye*.8,g.eye*.8,head},{mix(a,b_,.55),g.eye*.58,g.eye*.58,head},{mix(a,b_,.80),g.eye*.60,g.eye*.60,head},{b_-V{0,g.eye*.55,0},g.eye*.78,g.eye*.78,head},{b_-V{0,g.eye*.42,0},g.eye*.60,g.eye*.60,head}}; chains.push_back(e); }
        return c;
    }
    /// A leg of three pieces and a foot. to: where it stands; knee: which way it bends.
    void leg(V hip, V to, V knee, double thick, int parent, double phase, bool hand=false) {
        const int i=int(legs.size()); const std::string n=std::to_string(i); const double L=len(hip-to); const bool hard=g.cover==Cover::chitin;
        V k=mix(hip,to,mix(.42,.46,g.pillar))+knee*(L*mix(.19,.115,g.pillar)), h=mix(hip,to,.80)-knee*(L*(hard ? -.02 : mix(g.plan==Plan::walker && knee.z>.5 && L>thick*3.9 ? .095 : .055,.03,g.pillar))); (void)hand; const double m=g.pillar;
        const int a=bone("femur"+n,hip,parent), b=bone("tibia"+n,k,a), c=bone("cannon"+n,h,b), f=bone("toe"+n,to+V{0,thick*.5,0},c);
        const double t=thick; Chain q; q.join=t*(hard ? .7 : 1.6); q.foot=f; const V out=unit(V{to.x-hip.x,0,to.z-hip.z}), ahead=g.plan==Plan::radial ? out : hard ? unit(out+V{0,0,.8}) : V{0,0,1};
        if (hard) { q.nodes={{hip,t*1.10,t*1.10,a},{mix(hip,k,.22),t*.62,t*.66,a},{mix(hip,k,.62),t*.88,t*1.02,a},{mix(hip,k,.90),t*.50,t*.54,a},{k,t*.80,t*.84,b},{mix(k,h,.12),t*.44,t*.46,b},{mix(k,h,.42),t*.64,t*.78,b},{mix(k,h,.90),t*.32,t*.35,b},{h,t*.54,t*.56,c},{mix(h,to,.20),t*.25,t*.25,c},{mix(h,to,.62),t*.27,t*.30,c},{to+V{0,t*.30,0},t*.15,t*.15,f},{to+V{0,t*.05,0}+ahead*(t*.10),t*.04,t*.04,f}}; }
        else {      // haunch and shoulder are deep from front to back and flat from side to side, the calf swells behind the shin, the hock is lean
            const bool walks=g.plan==Plan::walker; const double most=walks && g.legs>1 ? g.trunk*.67/(g.legs-1)*(g.yoke>0 ? .60 : .44) : 1e9, swell=walks ? mix(1.72,1.34,m)*(1-.35*g.sprawl) : 1.12; const auto deep=[&](double r) { return std::max(std::min(t*r,most),t*r*.62); };
            if (walks && g.sprawl<.45) q.nodes.push_back({hip+V{-(hip.x>0 ? 1. : -1.)*t*.30,std::min(g.deep*(g.pillar>.5 ? .12 : .24),t*1.6),knee.z<0 ? -t*.30 : t*.18},t*.72,deep(1.15),a});
            q.nodes.push_back({hip,t*1.10,deep(swell),a}); q.nodes.push_back({mix(hip,k,.42)-knee*(t*.10),t*.98,deep(swell*.86),a}); q.nodes.push_back({mix(hip,k,.82),t*mix(.72,.88,m),deep(mix(.92,1.,m)),a}); q.nodes.push_back({k,t*mix(.66,.84,m),t*mix(.76,.90,m),b});
            q.nodes.push_back({mix(k,h,.28)-knee*(t*mix(.16,.05,m)),t*mix(.55,.76,m),t*mix(.66,.86,m),b}); q.nodes.push_back({mix(k,h,.70)-knee*(t*mix(.06,.0,m)),t*mix(.36,.70,m),t*mix(.40,.74,m),b}); q.nodes.push_back({h,t*mix(.40,.68,m),t*mix(.50,.72,m),c}); for (const auto& o:limb::sole(footOf(g),h,to,ahead,t,m,c,f)) q.nodes.push_back(o); }
        chains.push_back(q); const int own=int(chains.size())-1; legs.push_back({a,b,c,f,phase,thick,ahead,own}); if (!hard) limb::muscles(*this,own,hip,k,h,to,knee,t,g.plan==Plan::walker && g.legs>1 ? g.trunk*.67/(g.legs-1)*(g.yoke>0 ? .60 : .44) : 1e9,a,b,c,knee.z<0 && g.plan==Plan::walker);
    }
    void walkers() {
        const int n=g.legs; const double H=g.hip, T=g.trunk; { chains.emplace_back(); Chain c=backbone(H+g.deep*.22,H+g.deep*.22+g.slope*H); chains[0]=c; }
        for (int i=0;i<n;++i) for (int side:{1,-1}) {
            const double q=n==1 ? 0 : double(i)/(n-1), f=n==1 ? .42 : mix(.13,mix(.80,.76,g.yoke),q)+(i && i+1<n ? g.yoke*.10 : 0), z=-T/2+T*f, y=mix(H,H+g.slope*H,f)-g.deep*.04+(g.yoke>0 ? g.hump*g.deep*std::exp(-std::pow((f-.68)/.24,2))*.5 : 0), out=g.wide*.5*(.62+.25*g.sprawl)*(g.foreleg>0 ? 1.35 : 1); const int own=f<.3 ? spine[0] : f<.62 ? spine[1] : spine[2];
            const V hip{side*out,y,z}, to{side*(out*1.02+H*.95*g.sprawl),0,z+(n==1 ? T*.10 : T*(f-.47)*(n==3 && g.yoke<=0 ? .34 : .10)*(1+g.sprawl))}; const bool front=n>1 && (i==n-1 || (g.yoke>0 && i)) && g.sprawl<.4;
            const V knee=unit(V{side*g.sprawl*1.6,g.sprawl*1.5,front ? -.8*(1-g.sprawl) : .8*(1-g.sprawl)});
            const double phase=n==1 ? side*.25+.25 : n==2 ? (side>0 ? 0. : .5)+(i ? .25 : 0.)  : n==3 && g.yoke>0 ? (i ? (side>0 ? .5 : 0.)+(i==1 ? .12 : 0) : (side>0 ? 0. : .5)+.06) : n==3 ? (((i+(side>0))%2) ? .5 : 0.) : (side>0 ? 0. : .5)+i*.17;
            leg(hip,to,knee,g.thick*(1-.08*i/std::max(1,n)),own,phase); }
        if (g.foreleg>0) for (int side:{1,-1}) { const double A=g.foreleg, t=A*.17; const V a{side*g.wide*.34,mix(H,H+g.slope*H,.86)-g.deep*.02,-T/2+T*.88}, b=a+(g.nip ? V{side*A*.34,-A*.20,A*.34} : V{side*A*.16,-A*.46,-A*.14}), e=b+(g.nip ? V{-side*A*.10,A*.14,A*.42} : V{-side*A*.06,-A*.20,A*.42}); const std::string n1=side>0 ? "arm_l" : "arm_r"; const int up=bone(n1+"0",a,spine[2]), low=bone(n1+"1",b,up), hand=bone(n1+"2",e,low);
            Chain q; q.join=t*1.4; q.nodes={{a,t*1.25,t*1.25,up},{mix(a,b,.5),t,t,up},{b,t*.7,t*.7,low},{mix(b,e,.6),t*.58,t*.58,low},{e,t*.55,t*.48,hand},{e+V{0,-A*.07,A*.08},t*.52,t*.34,hand},{e+V{0,-A*.12,A*.12},t*.36,t*.24,hand}}; if (g.nip) q.nodes={{a,t*1.15,t*1.15,up},{mix(a,b,.5),t*.85,t*.85,up},{b,t*.70,t*.70,low},{mix(b,e,.5),t*.66,t*.66,low},{mix(b,e,.92),t*.62,t*.62,hand},{e+V{0,A*.03,A*.10},t*(g.nip==1 ? .95 : .55),t*(g.nip==1 ? .80 : .55),hand},{e+V{0,A*.04,A*.24},t*.20,t*.20,hand}}; chains.push_back(q); arms.push_back({up,low,hand}); const int own=int(chains.size())-1; limb::arm(*this,own,a,b,e,t*.8,up,low);
            for (int k=0;k<3;++k) { limb::Digit d; d.limb=own; d.bone=hand; d.up={0,.65,.75}; d.claw=A*(k==1 ? .15 : .12); d.broad=t*.17; d.path=limb::bent(e+V{(k-1.)*t*.34,-A*.095,A*.10},{(k-1.)*.28,-.72,.72},{0,-.55,-.75},A*(k==1 ? .24 : .19),t*.23,hand,2); fingers.push_back(std::move(d)); } }
    }
    void radials() {        // a bell on legs all round; the spine stands upright
        const double H=g.hip, R=g.wide/2, D=g.deep; bone("root",{0,0,0},-1); const int b0=bone("bell",{0,H,0},0), b1=bone("neck0",{0,H+D*.5,0},b0); spine={b0,b1}; trunkBone=b0; head=b1;
        Chain c; c.spine=true; c.nodes={{{0,H-D*.42,0},R*.12,R*.12,b0},{{0,H-D*.34,0},R*.55,R*.55,b0},{{0,H-D*.05,0},R,R,b0},{{0,H+D*.28,0},R*.86,R*.86,b0},{{0,H+D*.55,0},R*.5,R*.5,b1}};
        V p{0,H+D*.55,0}; int up=b1; for (int i=1;i<4 && g.neck>.02;++i) { p.y+=g.neck/3; up=bone("neck"+std::to_string(i),p,up); necks.push_back(up); c.nodes.push_back({p,R*mix(.36,.22,i/3.),R*mix(.36,.22,i/3.),up}); }
        const double K=g.skull*(g.neck>.02 ? 1. : 1.15); c.nodes.push_back({p+V{0,K*.30,0},K*.44,K*.44,up}); c.nodes.push_back({p+V{0,K*.62,0},K*.60,K*.60,up}); c.nodes.push_back({p+V{0,K*.86,0},K*.50,K*.50,up}); c.nodes.push_back({p+V{0,K*1.02,0},K*.26,K*.26,up}); c.nodes.push_back({p+V{0,K*1.06,0},K*.08,K*.08,up}); head=up; body.headAt=p; body.mouth={0,H-D*.5,0};
        chains.push_back(c); const double turn=kPi/2;
        for (int i=0;i<g.legs;++i) { const double a=turn+2*kPi*i/g.legs; const V d{std::cos(a),0,std::sin(a)}; leg(d*(R*.66)+V{0,H-D*.02,0},d*(R*.8+H*mix(.25,.95,g.sprawl)),unit(d+V{0,1.1,0}),g.thick,b0,std::fmod(i*(g.legs%2 ? 2. : 1.)/g.legs+(g.legs%2==0 && i%2 ? .5 : 0),1.0));
            Chain q; q.bare=true; q.join=g.thick*2.2; const double t=std::min(g.thick*1.5,R*.34); q.nodes={{d*(R*.80)+V{0,H-D*.10,0},t*1.15,t*1.15,b0},{d*(R*.86)+V{0,H+D*.12,0},t*.95,t*.95,b0},{d*(R*.70)+V{0,H+D*.36,0},t*.70,t*.70,b0},{d*(R*.40)+V{0,H+D*.56,0},t*.45,t*.45,b1}}; chains.push_back(q); }      // a buttress of muscle over every leg
        const int n=std::max(3,g.eyes); for (int i=0;i<n;++i) { const double a=turn+2*kPi*(i+.5)/n, y=g.neck>.02 ? p.y+g.skull*.6 : H+D*.3, r=g.neck>.02 ? g.skull*.48 : R*.85; eyes.push_back({{std::cos(a)*r,y,std::sin(a)*r},g.eye,g.neck>.02 ? up : b0}); }
    }
    void serpents() {       // along the ground, the front raised
        const int n=22; const double L=g.trunk, R=g.wide/2; bone("root",{0,0,0},-1); Chain c; c.spine=true; int up=0; std::vector<Node> v;
        for (int i=0;i<=n;++i) { const double f=double(i)/n, r=R*std::pow(std::sin(kPi*std::clamp(.03+f*.80,0.,1.)),.55); const double lift=g.rise*g.neck*smooth(.80,1,f); const V p{0,r*.92+lift,-L*.5+L*f}; const std::string name=f>.78 ? "neck"+std::to_string(int(necks.size())) : "spine"+std::to_string(i); up=bone(name,p,up); if (f>.78) necks.push_back(up); else spine.push_back(up); v.push_back({p,r,r*.92*(g.deep/g.wide),up}); }
        trunkBone=spine[spine.size()/2]; const V p=v.back().at; const double s=g.skull; head=bone("head",p+V{0,0,s*.1},up); body.headAt=p; c.nodes=v; const double w=g.head==Head::hammer ? 1.7 : 1;
        c.nodes.push_back({p+V{0,s*.05,s*.42},s*.40*w,s*.30,head}); c.nodes.push_back({p+V{0,0,s*.85},s*.30*w,s*.2,head}); c.nodes.push_back({p+V{0,-s*.02,s*1.12},s*.12,s*.07,head}); body.mouth=p+V{0,-s*.08,s*.8}; chains.push_back(c);
        for (int i=0;i<g.eyes/2;++i) for (int side:{1,-1}) eyes.push_back({p+V{side*s*.31*w,s*(.17+i*.02),s*(.62-i*.24)},g.eye*(i ? .7 : 1.),head});
    }
    void flyers() {
        chains.emplace_back(); { const Chain body_=backbone(0,0); chains[0]=body_; } const Chain c=chains[0]; const double T=g.trunk;      // the trunk is the first, before what its head has of its own
        for (int i=0;i<g.wings;++i) for (int side:{1,-1}) {
            const double f=g.wings==1 ? .68 : mix(.32,.78,double(i)/(g.wings-1)), z=-T/2+T*f, k=g.wings==1 ? 1 : mix(g.hind,1,double(i)/(g.wings-1)); Wing w; w.side=side; w.root={side*g.wide*.30,g.deep*.18,z}; w.tip=w.root+V{side*g.span*k,g.span*.07,-g.span*k*g.sweep*(i+1<g.wings ? 1.25 : 1)}; w.chord=g.chord*k; w.phase=g.wings>1 ? .22*(g.wings-1-i) : 0;
            const std::string n=std::to_string(i)+(side>0 ? "l" : "r"); int up=f<.45 ? spine[1] : spine[2]; for (int j=0;j<3;++j) up=w.bones[j]=bone("wing"+n+std::to_string(j),mix(w.root,w.tip,j/3.),up); wings.push_back(w); wing(w); }
        // Legs folded back under the body.
        if (g.legs>0) for (int side:{1,-1}) { Chain q; const double t=g.thick; const V a{side*g.wide*.22,-g.deep*.30,-T*.16}; q.join=t*1.5; q.nodes={{a,t,t,spine[0]},{a+V{0,-g.hip*.16,g.hip*.05},t*.7,t*.7,spine[0]},{a+V{0,-g.hip*.20,-g.hip*.35},t*.4,t*.4,spine[0]},{a+V{0,-g.hip*.17,-g.hip*.68},t*.36,t*.3,spine[0]},{a+V{0,-g.hip*.165,-g.hip*.76},t*.32,t*.26,spine[0]}}; chains.push_back(q);
            for (int k=0;k<4;++k) { limb::Digit d; d.limb=int(chains.size())-1; d.bone=spine[0]; d.up=k<3 ? V{0,.3,-1} : V{0,1,0}; d.claw=t*(g.hunts ? 1.1 : .75); d.broad=t*.15; const V e=a+V{0,-g.hip*.165,-g.hip*.72}; d.path=limb::bent(e,k<3 ? V{(k-1.)*.42,-.30,-1} : V{0,-1,.35},k<3 ? V{0,-1.0,.35} : V{0,-.1,-.9},t*(k<3 ? 2.1-.3*std::abs(k-1) : 1.2),t*.21,spine[0],k<3 ? 3 : 2); fingers.push_back(std::move(d)); } }
        if (g.tail>.02) fan(c.nodes[0].at,g.tail);
    }
    void floaters() {       // a long bag of light gas, low fins, arms hanging from it
        chains.emplace_back(); { const Chain body_=backbone(0,0); chains[0]=body_; } const Chain c=chains[0]; const double T=g.trunk;      // the trunk is the first, before what its head has of its own
        for (int i=0;i<g.wings;++i) for (int side:{1,-1}) { const double f=mix(.25,.7,g.wings==1 ? .8 : double(i)/(g.wings-1)), z=-T/2+T*f; Wing w; w.side=side; w.root={side*g.wide*.42,-g.deep*.10,z}; w.tip=w.root+V{side*g.span,-g.span*.25,-g.span*.6}; w.chord=g.chord; w.phase=.2*i; const std::string n=std::to_string(i)+(side>0 ? "l" : "r"); int up=f<.45 ? spine[1] : spine[2]; for (int j=0;j<3;++j) up=w.bones[j]=bone("wing"+n+std::to_string(j),mix(w.root,w.tip,j/3.),up); wings.push_back(w); wing(w); }
        for (int i=0;i<g.legs;++i) { const double f=g.legs==1 ? .5 : double(i)/(g.legs-1), z=mix(-T*.28,T*.30,f), x=(i%2 ? -1 : 1)*g.wide*.16, L=g.hip*dice.in(.75,1.1); Chain q; q.join=g.thick*2; std::vector<int> own; V p{x,-g.deep*.36,z}; int up=f<.4 ? spine[0] : f<.7 ? spine[1] : spine[2];
            for (int j=0;j<4;++j) { up=bone("arm"+std::to_string(i)+"_"+std::to_string(j),p,up); own.push_back(up); const double r=g.thick*std::pow(1-j/4.6,.8); q.nodes.push_back({p,r,r,up}); p=p+V{x*.10,-L/4,-L*.05*j}; } q.nodes.push_back({p,g.thick*.42,g.thick*.42,up}); q.nodes.push_back({p+V{0,-g.thick*.9,0},g.thick*.08,g.thick*.08,up}); chains.push_back(q); arms.push_back(own); }
        if (g.tail>.02) fan(c.nodes[0].at,g.tail);
    }

    /// A small beast that unrolls a disc of skin and turns under it like a winged seed.
    void whirls() {
        chains.emplace_back(); { const Chain body_=backbone(0,0); chains[0]=body_; } const double T=g.trunk, R=g.span; const int disc=bone("disc",{0,g.deep*.62,0},spine[1]); arms.push_back({disc});
        for (int i=0;i<3;++i) for (int side:{1,-1}) { Chain q; const double t=g.thick; const V a{side*g.wide*.34,-g.deep*.12,T*(-.32+.30*i)}, b=a+V{side*g.hip*.62,-g.hip*.10,-g.hip*.30}, e=b+V{side*g.hip*.10,-g.hip*.30,-g.hip*.42}; const int own=spine[std::size_t(i)]; q.join=t*1.4; q.nodes={{a,t*1.1,t*1.1,own},{mix(a,b,.55),t*.8,t*.8,own},{b,t*.55,t*.55,own},{mix(b,e,.6),t*.42,t*.42,own},{e,t*.62,t*.30,own},{e+V{side*t*.4,-t*.2,-t*1.4},t*.12,t*.08,own}}; chains.push_back(q); }
        Thin t; t.what=8; const int n=48; for (int i=0;i<=n;++i) { const double a=2*kPi*i/n, r=R*(1+.05*std::cos(a*8)); const V d{std::cos(a),0,std::sin(a)}, o{0,g.deep*.62,0}; t.rows.push_back(lens(o+d*(R*.05),o+d*r+V{0,R*(.10+.03*std::cos(a*8)),0},{0,1,0},R*.022,-R*.05,10)); t.weights.push_back({{disc,1.}}); } thin.push_back(std::move(t)); }
    /// A bulb with fine threads all round, longer ones hanging under it.
    void seeds() {
        const double R=g.span, r=g.wide/2; bone("root",{0,0,0},-1); const int core=bone("bell",{0,0,0},0); spine={core}; trunkBone=head=core; Chain c; c.spine=true; c.nodes={{{0,-r*2.6,0},r*.10,r*.10,core},{{0,-r*1.5,0},r*.42,r*.42,core},{{0,-r*.2,0},r,r,core},{{0,r*.8,0},r*.80,r*.80,core},{{0,r*1.5,0},r*.22,r*.22,core}}; chains.push_back(c);
        int part[6]; for (int i=0;i<6;++i) { const double a=2*kPi*i/6; part[i]=bone("arm"+std::to_string(i)+"_0",{std::cos(a)*r*.6,0,std::sin(a)*r*.6},core); arms.push_back({part[i]}); }
        const int n=g.legs; for (int i=0;i<n;++i) { const double q=(i+.5)/n, a=i*2.39996323, up=1-1.55*q, side=std::sqrt(std::max(0.,1-up*up)), L=R*dice.in(.82,1.08); const V d=unit(V{std::cos(a)*side,up,std::sin(a)*side}); const int own=part[int(std::floor(std::fmod(a,2*kPi)/(2*kPi)*6+.5))%6]; cord(d*(r*.7),d,V{0,-.55,0},L,g.thick,{own},.5); }
        for (int i=0;i<7;++i) { const double a=i*2.39996323; cord({std::cos(a)*r*.4,-r*1.2,std::sin(a)*r*.4},{std::cos(a)*.22,-1,std::sin(a)*.22},{-std::cos(a)*.3,0,-std::sin(a)*.3},R*dice.in(1.1,1.7),g.thick*.9,{part[i%6]},.5); }
        body.headAt={0,r,0}; body.mouth={0,-r,0}; }
    /// A thin soft cord along a bend, over bones that follow one another; end: how thick its tuft is.
    void cord(V at, V way, V bend, double L, double r, const std::vector<int>& bones, double end) {
        Thin t; t.what=7; way=unit(way); const int n=int(bones.size())>1 ? 22 : 9, m=int(bones.size())>1 ? 6 : 4; V p=at;
        for (int i=0;i<=n;++i) { const double s=double(i)/n, k=r*(mix(1,.42,s)+end*std::exp(-std::pow((s-.93)/.05,2)))*(i==n ? .1 : 1); const V side=unit(cross(way,std::fabs(way.y)<.9 ? V{0,1,0} : V{1,0,0})), u=cross(side,way); std::vector<V> o; for (int j=0;j<=m;++j) { const double a=-2*kPi*j/m; o.push_back(p+side*(std::cos(a)*k)+u*(std::sin(a)*k)); } t.rows.push_back(o);
            const double q=s*double(bones.size()-1); const int b=std::min(int(q),std::max(0,int(bones.size())-2)); if (bones.size()>1) t.weights.push_back({{bones[std::size_t(b)],1-(q-b)},{bones[std::size_t(b+1)],q-b}}); else t.weights.push_back({{bones[0],1.}}); p=p+way*(L/n); way=unit(way+bend*(1./n)); }
        thin.push_back(std::move(t)); }

    void uprights() {       // on two legs, with one or more pairs of arms; the spine stands, the head looks forward
        const double H=g.hip, T=g.trunk, W=g.wide/2, D=g.deep/2, s=g.skull; bone("root",{0,0,0},-1); const auto line=[&](double f) { return V{0,H+T*f,T*(.10*f*f-.02)}; };
        const int pelvis=bone("pelvis",line(.05),0), middle=bone("spine1",line(.38),pelvis), chest=bone("chest",line(.70),middle); spine={pelvis,middle,chest}; trunkBone=middle;
        const int neck=bone("neck0",line(.98),chest); necks.push_back(neck); const V p=line(1)+V{0,g.neck,g.neck*.35}; head=bone("head",p,neck); body.headAt=p; body.mouth=p+V{0,s*.27,s*.52};
        if (g.guise) { leafEared(line,pelvis,middle,chest,neck); return; }
        Chain c; c.spine=true; c.nodes={{line(-.12),W*.30,D*.34,pelvis},{line(-.05),W*.70,D*.80,pelvis},{line(.14),W*.84,D*1.0,pelvis},{line(.42),W*.78,D*.98,middle},{line(.72),W*.98,D*1.04,chest},{line(.92),W*.80,D*.84,chest},{mix(line(1),p,.55),s*.36,s*.36,neck},
            {p+V{0,s*.26,s*.05},s*.40,s*.38,head},{p+V{0,s*.58,s*.05},s*.47,s*.42,head},{p+V{0,s*.88,0},s*.34,s*.32,head},{p+V{0,s*1.02,-s*.02},s*.10,s*.10,head}}; chains.push_back(c);
        { Chain f; f.join=s*.22; f.nodes={{p+V{0,s*.40,s*.20},s*.20,s*.18,head},{p+V{0,s*.34,s*.44},s*.15,s*.12,head},{p+V{0,s*.29,s*.56},s*.07,s*.055,head}}; face=int(chains.size()); chains.push_back(f); }
        for (int side:{1,-1}) leg(line(.0)+V{side*W*.50,0,0},{side*W*.62,0,T*.04},unit(V{side*.12,0,1}),g.thick,pelvis,side*.25+.25);
        for (int i=0;i<g.arms;++i) for (int side:{1,-1}) { const double k=i ? .60 : 1, A=g.arm*k, t=g.thick*(i ? .46 : .74); const std::string n=std::to_string(i)+(side>0 ? "l" : "r"); const V sh=line(i ? .58 : .90)+V{side*W*(i ? .70 : .84),0,i ? D*.35 : 0.};
            const V el=sh+unit(i ? V{side*.42,-.86,.20} : V{side*.24,-.96,-.10})*(A*.48), wr=el+unit(i ? V{-side*.42,.02,.90} : V{side*.03,-.90,.40})*(A*.42), way=unit(wr-el), end=wr+way*(A*.10);
            const int a=bone("arm"+n+"0",sh,i ? middle : chest), b=bone("arm"+n+"1",el,a), h=bone("arm"+n+"2",wr,b); Chain q; q.join=t*1.7; q.nodes={{sh,t*1.12,t*1.12,a},{mix(sh,el,.45),t*.92,t*.92,a},{el,t*.70,t*.70,b},{mix(el,wr,.35),t*.80,t*.80,b},{wr,t*.46,t*.46,h},{mix(wr,end,.6),t*.62,t*.40,h},{end,t*.44,t*.28,h}}; chains.push_back(q); arms.push_back({a,b,h}); hands.push_back({end,way,i ? V{-double(side),0,0} : V{-double(side),0,.3},A*.17,h,int(chains.size())-1}); limb::arm(*this,int(chains.size())-1,sh,el,wr,t,a,b); }
        for (int i=0;i<std::max(1,g.eyes/2);++i) for (int side:{1,-1}) eyes.push_back({p+V{side*s*(.19+.10*i),s*(.56+.15*i),s*.40},g.eye*(i ? .55 : 1.),head});
    }
    /// The leaf-eared folk: light and long in the limb, a narrow head that runs out into a drooping nose, a brush of a tail held up behind.
    template<class Line> void leafEared(const Line& line, int pelvis, int middle, int chest, int neck) {
        const double T=g.trunk, W=g.wide/2, D=g.deep/2, s=g.skull; const V p=body.headAt; body.mouth=p+V{0,s*.10,s*.74};
        Chain c; c.spine=true; c.nodes={{line(-.12),W*.34,D*.40,pelvis},{line(-.03),W*.82,D*.92,pelvis},{line(.16),W*1.0,D*1.12,pelvis},{line(.42),W*.86,D*1.0,middle},{line(.70),W*.74,D*.84,chest},{line(.92),W*.56,D*.64,chest},{mix(line(1),p,.55),s*.27,s*.30,neck},
            {p+V{0,s*.16,s*.02},s*.32,s*.36,head},{p+V{0,s*.40,s*.0},s*.40,s*.42,head},{p+V{0,s*.62,-s*.04},s*.33,s*.36,head},{p+V{0,s*.80,-s*.08},s*.10,s*.12,head}}; chains.push_back(c);
        { Chain f; f.join=s*.24; f.nodes={{p+V{0,s*.36,s*.14},s*.31,s*.30,head},{p+V{0,s*.31,s*.42},s*.205,s*.190,head},{p+V{0,s*.235,s*.70},s*.125,s*.110,head},{p+V{0,s*.150,s*.95},s*.080,s*.072,head},{p+V{0,s*.105,s*1.05},s*.040,s*.036,head}}; face=int(chains.size()); chains.push_back(f); }
        for (int side:{1,-1}) leg(line(.0)+V{side*W*.52,0,0},{side*W*.72,0,T*.05},unit(V{side*.14,0,1}),g.thick,pelvis,side*.25+.25);
        for (int side:{1,-1}) { const double A=g.arm, t=g.thick*.62; const bool holds=side<0 ? g.guise!=4 : g.guise==2; const std::string n=std::to_string(0)+(side>0 ? "l" : "r"); const V sh=line(.86)+V{side*W*.62,0,0};
            const V el=sh+unit(holds ? V{side*.50,-.84,.06} : V{side*.30,-.95,-.10})*(A*.47), wr=el+unit(holds ? V{side*.12,.22,.95} : V{side*.02,-.80,.52})*(A*.42), way=unit(wr-el), end=wr+way*(A*.11);
            const int a=bone("arm"+n+"0",sh,chest), b=bone("arm"+n+"1",el,a), h=bone("arm"+n+"2",wr,b); Chain q; q.join=t*1.7; q.nodes={{sh,t*1.15,t*1.15,a},{mix(sh,el,.45),t*.92,t*.92,a},{el,t*.72,t*.72,b},{mix(el,wr,.35),t*.80,t*.80,b},{wr,t*.50,t*.50,h},{mix(wr,end,.6),t*.62,t*.40,h},{end,t*.44,t*.28,h}}; chains.push_back(q); arms.push_back({a,b,h}); hands.push_back({end,way,holds ? V{-double(side),-.1,0} : V{-double(side),0,.3},A*.19,h,int(chains.size())-1}); limb::arm(*this,int(chains.size())-1,sh,el,wr,t,a,b); }
        // The tail goes back, up, and curls over at the end.
        Chain q; q.join=D*.8; V at=line(.02)+V{0,0,-D*.55}; int up=pelvis; const int n=7; double a=-.35; for (int i=0;i<=n;++i) { const double f=double(i)/n, r=g.brush*mix(.050,.125,std::sin(kPi*std::pow(f,.85)*.93+.07)); if (i<n) { up=bone("tail"+std::to_string(i),at,up); tails.push_back(up); } q.nodes.push_back({at,r,r,up}); at=at+V{0,std::sin(a),-std::cos(a)}*(g.brush/n); a+=i<2 ? .62 : i<5 ? .16 : .55; } q.nodes.push_back({at,g.brush*.012,g.brush*.012,up}); chains.push_back(q);
        for (int side:{1,-1}) eyes.push_back({p+V{side*s*.27,s*.46,s*.30},g.eye,head});
    }
    /// An ear like a leaf of a lime: broad, with a point and a hollow, to the side and up.
    void leafEar(int side) {
        const double s=g.skull; V p=body.headAt+V{side*s*.30,s*.62,-s*.06}; for (int i=0;i<12;++i) p=p-flesh.slope(p,s*.01)*(flesh.at(p)*.9); const int e=bone(side>0 ? "ear_l" : "ear_r",p,head); ears.push_back(e);
        Thin t; t.what=0; V way=unit(V{side*.86,.62,-.12}); const V look=unit(V{side*.30,.10,1}); V m=p-way*(g.ears*.05); const int n=14; for (int i=0;i<=n;++i) { const double q=double(i)/n, w=g.ears*.27*std::pow(std::sin(kPi*std::pow(std::min(.985,.05+q*.95),.72)),.85)+.0015; const V across=unit(cross(look,way)), front=unit(cross(way,across)); const V fr=dot(front,look)>0 ? front : front*-1;
            std::vector<V> o; const int k=8; for (int j=0;j<=2*k;++j) { const double b=2*kPi*j/(2*k), x=std::cos(b), z=std::sin(b), cup=-w*.42*(1-x*x); o.push_back(m+across*(x*w)+fr*(cup+(z>0 ? .10 : -.10)*w*std::fabs(z)+.0015*z)); } t.rows.push_back(o); t.weights.push_back({{e,1.}}); m=m+way*(g.ears/n); way=unit(way+V{side*.035,-.055,-.02}); }
        thin.push_back(std::move(t));
    }
    /// The coat of an upright body as locks that lie one over the next: a silhouette of hair, not of skin.
    void locks() {
        const double s=g.skull, S=g.shag; Dice d(g.seed^0x10c5); const auto lock=[&](V in, V out, V fall, double L, double w, int kind) {
            out=unit(out); V p=in; double way=0; for (int i=0;i<40;++i) { const double f=flesh.at(p); if (f>-1e-4) break; p=p+out*std::max(-f*.9,2e-4); way+=1; } (void)way; Point root; root.p=p; flesh.hang(root); std::vector<std::pair<int,double>> ws; for (int k=0;k<4;++k) if (root.weight[k]>0) ws.push_back({root.joint[k],double(root.weight[k])});
            fall=unit(fall+V{d.in(-.26,.26),0,d.in(-.26,.26)}); L*=d.in(.75,1.2); const V n0=flesh.slope(p,s*.02); p=p-n0*(L*.03); Thin t; t.what=6; t.kind=kind; const int n=4;
            for (int i=0;i<=n;++i) { const double q=double(i)/n; const V nn=flesh.slope(p,s*.02), across=unit(cross(fall,nn)); const double wide=w*(i==n ? .04 : std::pow(1-q,.55)*(.8+.35*q)); t.rows.push_back(lens(p+across*wide,p-across*wide,nn,L*.05*(1-q)+.0015,wide*.22,2)); t.weights.push_back(ws);
                V go=unit(fall-nn*std::min(0.,dot(fall,nn))+nn*(.22*(1-q))); p=p+go*(L/n); const double f=flesh.at(p), least=L*(.035+.05*q); if (f<least) p=p+flesh.slope(p,s*.02)*(least-f); }
            thin.push_back(std::move(t)); };
        const auto ring=[&](const Chain& c, double from, double to, int rows, int round, double L, V fall, int kind, bool face_) { for (int i=0;i<rows;++i) { const double f=rows>1 ? mix(from,to,double(i)/(rows-1)) : from; double w, h; const V at=catmull(c.nodes,f*double(c.nodes.size()-1),w,h), w1=unit(catmull(c.nodes,std::min(1.,f+.02)*double(c.nodes.size()-1),w,h)-catmull(c.nodes,std::max(0.,f-.02)*double(c.nodes.size()-1),w,h)); catmull(c.nodes,f*double(c.nodes.size()-1),w,h); const V a=unit(std::fabs(w1.x)<.8 ? V{1,0,0}-w1*w1.x : V{0,0,1}-w1*w1.z), b=cross(w1,a);
            for (int j=0;j<round;++j) { const double t=2*kPi*(j+.5*(i%2)+d.in(-.2,.2))/round; const V out=a*std::cos(t)+b*std::sin(t); if (face_ && out.z>(f<.9 ? .15 : .8)) continue; lock(at,out,fall,L,kPi*(w+h)/round*.50,kind*2+(j%2)); } } };
        const Chain& c=chains[0]; ring(c,.10,.46,8,24,S*1.15,{0,-1,0},0,false); ring(c,.48,.63,4,24,S*1.6,{0,-1,-.1},1,false); ring(c,.72,.97,6,18,S*.75,{0,-.7,-.9},2,true);
        for (std::size_t c=2, i=2;c<chains.size();++c) { if (chains[c].bare) continue; const std::size_t at_=c; const bool leg_=i<4; const double k=leg_ ? 1 : i<6 ? .95 : .55; ++i; ring(chains[at_],leg_ ? .10 : .06,leg_ ? .58 : .60,leg_ ? 7 : 6,leg_ ? 11 : 9,S*.95*k,{0,-1,leg_ ? -.12 : 0.},leg_ ? 3 : 4,false); }
    }

    // ---- thin things: closed round, a lens in section
    static std::vector<V> lens(V lead, V trail, V up, double thick, double sag, int n=8) {
        std::vector<V> o; for (int i=0;i<=2*n;++i) { const double a=2*kPi*i/(2*n), f=.5-.5*std::cos(a), t=(i<=n ? 1 : -1)*thick*std::sin(kPi*std::pow(f,.6))*.5; o.push_back(mix(lead,trail,f)+up*(t+sag*std::sin(kPi*f))); } return o; }
    /// A sail's section: it grows out of the back with a broad foot and only thins from there to its edge. b: where it starts, `deep` under the skin; part: how much of its full height it has here.
    std::vector<V> crest(V b, double deep, double h, double part) const {
        static constexpr double at[]{0,.03,.075,.16,.29,.45,.62,.79,.92,1}; const int n=int(std::size(at))-1; const double foot=std::min(g.deep*.085,g.sail*.16)*std::min(1.,part), thick=std::max(.02*g.sail,.006)*.5;
        std::vector<V> o; for (int i=0;i<=2*n;++i) { const int k=i<=n ? i : 2*n-i; const double y=k==0 ? -deep : k==1 ? -deep*.45 : h*(at[k]-at[2])/(1-at[2]), out=k==0 || k==n ? 0 : thick*std::pow(1-at[k],.6)+foot*std::exp(-std::max(0.,y)/(foot*.9+1e-6)); o.push_back(b+V{(i<=n ? 1 : -1)*out,deep+y,-.22*std::max(0.,y)}); } return o; }
    void wing(const Wing& w) {
        Thin t; const bool skin=g.cover!=Cover::feathers && g.cover!=Cover::fur; const V along=w.tip-w.root, up=unit(cross(V{0,0,1},along)*(w.side>0 ? 1. : -1.))*1.; const int n=30, fingers=g.fingers; const double L=len(along); const auto own=[&](double s) { const double q=std::clamp(s*3-.5,0.,2.); const int a=std::min(int(q),1); std::vector<std::pair<int,double>> ws; if (s<.10) ws={{body.bones[std::size_t(w.bones[0])].parent,1-s*10},{w.bones[0],s*10}}; else ws={{w.bones[a],1-(q-a)},{w.bones[a+1],q-a}}; return ws; };
        for (int i=0;i<=n;++i) { const double s=double(i)/n, bow=std::sin(kPi*std::min(1.,s*1.15))*.16*w.chord; const V mid=w.root+along*s+V{0,L*.05*std::sin(kPi*s),0};
            // Skin hangs in bows between the fingers, feathers end in steps of their own.
            const double f=s*fingers, notch=skin ? std::sin(kPi*(f-std::floor(f)))*(fingers>1 ? .20 : .34) : (s>.35 ? (std::fabs(std::fmod(s*9,1.)-.5))*.22 : .04), c=w.chord*(1-std::pow(s,2.6)*(skin ? .93 : .80))*(1-notch);
            t.rows.push_back(lens(mid+V{0,0,bow+w.chord*.18},mid+V{0,0,bow+w.chord*.18-c},up.y<0 ? up*-1 : up,mix(.075,.018,std::pow(s,.6))*w.chord+.002,w.chord*.05*(1-s)));
            t.weights.push_back(own(s)); }
        thin.push_back(std::move(t));
        const auto front=[&](double s) { return w.root+along*s+V{0,L*.05*std::sin(kPi*s),std::sin(kPi*std::min(1.,s*1.15))*.16*w.chord+w.chord*.18}; }; limb::wing(thin,!skin,fingers,w.chord,up.y<0 ? up*-1 : up,front,[&](double s) { return front(s)-V{0,0,w.chord*(1-std::pow(s,2.6)*.93)}; },own,g.wings>2);
    }
    void fan(V tip, double L) {      // the end of a flyer's tail
        Thin t; const int own=tails.empty() ? spine[0] : tails.back(); const double w=std::max(g.wide*.9,L*.42); for (int i=0;i<=14;++i) { const double s=i/7.-1, r=1-std::fabs(s)*.35+.12*std::cos(s*kPi*3); t.rows.push_back(lens(tip+V{s*w*.35,0,L*.30},tip+V{s*w,0,-L*.55*r},{0,1,0},.012*L+.002,0)); t.weights.push_back({{own,1.}}); } thin.push_back(std::move(t)); }
    /// Point and way out of the back at a share of the trunk.
    V top(double f, double side=0) const { V p{side,1e3,-g.trunk/2+g.trunk*f}; double y=-1e9; for (const auto& c:flesh.cones) if (!c.chain) y=std::max(y,std::max(c.a.y+c.ra*c.flat,c.b.y+c.rb*c.flat)); for (;;side*=.8) { p.x=side; p.y=y+g.deep; double d=0; for (int i=0;i<60;++i) { d=flesh.at(p); if (d<1e-4) break; p.y-=std::max(d*.8,2e-4); } if (d<g.deep*.05 && p.y>y-g.deep*1.2) return p; if (std::fabs(side)<g.wide*.02) return p; } }      // past the flank, where the body is narrow, there is no back: nearer to the middle, then
    int boneOf(double f) const { return f<.3 || spine.size()<3 ? spine[0] : f<.62 ? spine[1] : spine[2]; }
    /// Gives back its middle line and how thick it is there, for what grows out of it.
    std::vector<std::pair<V,double>> horn(V at, V way, V bend, double L, double r, int own, int what=2) {
        Thin t; std::vector<std::pair<V,double>> stem; way=unit(way); V p=at-way*(r*.8); const int n=11; for (int i=0;i<=n;++i) { const double s=double(i)/n, k=r*std::pow(1-s*.985,.85); stem.push_back({p,k}); const V side=unit(cross(way,std::fabs(way.y)<.9 ? V{0,1,0} : V{1,0,0})), u=cross(side,way); std::vector<V> o; for (int j=0;j<=8;++j) { const double a=-2*kPi*j/8; o.push_back(p+side*(std::cos(a)*k)+u*(std::sin(a)*k)); } t.rows.push_back(o); t.weights.push_back({{own,1.}}); p=p+way*(L/n); way=unit(way+bend*(1./n)); }
        t.what=what; thin.push_back(std::move(t)); return stem; }
    /// How far a foot is off flat ground away from its middle: a broad one on a short leg is domed, or its rim would cut into every bump.
    double arch(const Leg& l, V x) const { const V mid=body.bones[std::size_t(l.foot)].at+l.ahead*(l.thick*.15); const double a=x.x-mid.x, b=x.z-mid.z; return .22*(a*a+b*b)/std::max(g.hip,l.thick); }
    /// Lids: a ring of hide that rises from the skin round the eye, folds and lies down on the ball with a moist edge.
    void lids() {
        if (g.stalk>0 || g.cover==Cover::chitin || (g.guise<10 && (g.guise || g.plan==Plan::upright))) return; const bool eats=g.guise<10 && pupilOf(g)==eye::Pupil::slit, coat=g.cover==Cover::fur || g.cover==Cover::feathers;      // under a coat the edge of the ring goes down among the roots of the hair
        // The corners of a hunter's eye rise outwards.
        for (const auto& e:eyes) { if (g.guise<10 && e.r<g.eye*.52) continue; V side=unit(cross(std::fabs(e.look.y)<.9 ? V{0,1,0} : V{0,0,1},e.look)), up=cross(e.look,side); eye::Opening o; o.front=side.z>0 ? 1 : -1; if (g.guise>=10) { o.wide=1.04; o.up=g.face.kin>3 ? g.face.own.lid : g.face.kin==2 ? .50 : .58; o.down=g.face.kin>3 ? std::min(.70,g.face.own.lid+.08)*(1-.25*std::max(0.,g.face.own.stern)) : .66; o.stern=g.face.kin>3 ? g.face.own.stern : -.34; if (g.face.kin>3 && o.stern>0) { o.front=e.at.x>0 ? -1 : 1; const double a=-.42*o.stern*o.front; const V was=side; side=was*std::cos(a)+up*std::sin(a); up=cross(e.look,side); } } if (eats) { o.stern=.62; o.up=.80; o.down=.60; }
            Thin t; t.what=0; t.kind=210; const double raw=g.guise>=10 && g.face.kin>3 ? std::max(g.face.own.fangs,.75*g.face.own.sip) : 0; const bool hill=g.guise>=10 && g.face.own.wild.frog>0; const int n=(raw>0 || hill) && detail_>1 ? 48 : 24; const auto out=[&](V p, double least) { for (int k=0;k<6;++k) { const double d=flesh.at(p)-least; if (d>=0) break; p=p-flesh.slope(p,e.r*.2)*(d*.9); } return p; }; const auto onto=[&](V p, double at) { for (int k=0;k<8;++k) p=p-flesh.slope(p,e.r*.2)*((flesh.at(p)-at)*.9); return p; };
            for (int i=-2;i<eye::kLidRows;++i) { std::vector<V> r; for (int j=0;j<=n;++j) { const double c=-2*kPi*(j%n)/n; auto q=eye::lid(std::max(i,0),c,o); if (const double r=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]);g.guise>=10 && r>1.06) for (auto& k:q) k*=(1.06+(r-1.065)*(g.face.own.pupil==4 ? .24 : .42))/r; if (raw>0 && i>0 && i<8) { const double a=std::cos(c), k=1+raw*std::sin(kPi*i/8.)*(.030*std::cos(c*14)*a*a+.012*std::cos(c*9+i*1.3)); for (auto& x:q) x*=k; } V p=e.at+(side*q[0]+up*q[1]+e.look*q[2])*e.r; if (i<0) { const V d=side*std::cos(c)+up*std::sin(c); const double over=std::max(0.,flesh.at(p)/e.r); p=onto(p+d*(e.r*((i<-1 ? .70 : .30)*(g.guise>=10 ? (coat ? .7 : hill ? .16 : g.face.kin>3 ? .42 : 1.2) : coat ? .55 : 1.)+over*(i<-1 ? 1.5 : .8))),e.r*(g.guise>=10 ? (i<-1 ? (hill ? -.16 : g.face.kin>3 ? -.07 : -.10) : .004) : i<-1 ? (coat ? -.95 : -.25) : coat ? -.28 : .01)); } else if (i<6) p=out(p,e.r*(g.guise>=10 ? .022 : i<1 ? .07 : .05));if (const double far=len(p-e.at), most=e.r*(i<0 ? 1.95 : 1.34);g.guise>=10 && g.face.kin>3 && far>most) p=e.at+(p-e.at)*(most/far);      // where the skin falls away beside an eye the ring does not follow it
                // Beside an eye that stands out of a narrow head there is nothing to lie on: there the skin goes round the ball to its back, as the lids of a chameleon do.
                if (i<0 && g.guise>=10 && g.face.kin>3) { const double free=std::clamp((flesh.at(p)/e.r-.04)/.16,0.,1.); if (free>0) { const V d=side*std::cos(c)+up*std::sin(c); p=p+(e.at+d*(e.r*(i<-1 ? .86 : 1.10))-e.look*(e.r*(i<-1 ? .80 : .32))-p)*free; } }
                r.push_back(p); } t.rows.push_back(r); t.weights.push_back({{e.bone,1.}}); }
            if (g.guise>=10 && g.face.kin>3) { std::vector<V> r=t.rows[1]; for (std::size_t j=0;j<r.size();++j) { r[j]=(t.rows[1][j]+t.rows[2][j])*.5; const V q=r[j]-e.at; if (const double far=len(q);far<e.r*1.10) r[j]=e.at+q*(e.r*1.10/std::max(far,1e-9)); } t.rows.insert(t.rows.begin()+2,r); t.weights.push_back({{e.bone,1.}}); }      // and on its way to the skin behind it goes over the ball, not through
            thin.push_back(std::move(t));
            // The third lid of a hunter: moist flesh in the corner by the nose.
            if (raw>0) { Thin m; m.what=0; m.kind=252; const double a=o.wide*.74; const V in=side*o.front, out_=unit(e.look*std::cos(a)+in*std::sin(a)), along=unit(in*std::cos(a)-e.look*std::sin(a)), mid_=e.at+out_*(e.r*1.012); for (int i=0;i<=6;++i) { const double q=-1+i/3., w=std::sqrt(std::max(.02,1-q*q)); std::vector<V> r; for (int j=0;j<=10;++j) { const double b=-2*kPi*j/10; const V p=mid_+along*(e.r*.30*q)+up*(e.r*.30*w*std::cos(b)); r.push_back(e.at+unit(p-e.at)*(e.r*(1.035+.050*w*std::sin(b)))); if (std::sin(b)>-.1) r.back()=out(r.back(),e.r*.03*w); } m.rows.push_back(r); m.weights.push_back({{e.bone,1.}}); } thin.push_back(std::move(m)); } }
    }
    void ornaments() {
        limb::feet(*this); if (!rough_) lids();
        const double s=g.skull; const V H=body.headAt; const auto onto=[&](V p) { for (int i=0;i<12;++i) p=p-flesh.slope(p,s*.01)*(flesh.at(p)*.9); return p; };
        const bool radial=g.plan==Plan::radial;
        if (g.horn!=Horn::none && !radial) { const double L=g.horns, r=std::max(L*.075,s*.05);
            if (g.horn==Horn::nose) { horn(onto(H+V{0,s*.4,s*.85}),{0,1,.5},{0,.3,-1.2},L,r*1.4,head); if (dice.luck(.5)) horn(onto(H+V{0,s*.5,s*.5}),{0,1,.2},{0,.2,-.9},L*.5,r*1.2,head); }
            else if (g.horn==Horn::fan) { for (int i=-3;i<=3;++i) horn(onto(H+V{i*s*.10,s*.6,s*.12}),{i*.30,1,-.45},{i*.05,0,-.5},L*(1-std::abs(i)*.12),r*.6,head); }
            else if (g.horn==Horn::brow) { for (int side:{1,-1}) horn(onto(H+V{side*s*.24,s*.5,s*.34}),{side*.22,.85,.75},{0,-.1,.55},L,r*1.35,head); horn(onto(H+V{0,s*.35,s*.88}),{0,1,.35},{0,0,-.3},L*.38,r*1.3,head); }
            else if (g.horn==Horn::blade) { Thin t; const V a=H+V{0,s*.12,s*.55}, b=H+V{0,s*.75,-L}; for (int i=0;i<=12;++i) { const double q=i/12., w=s*mix(.62,.05,std::pow(q,.8)); const V m=mix(a,b,q)+V{0,L*.10*std::sin(kPi*q),0}; t.rows.push_back(lens(m+V{0,w*.5,w*.35},m-V{0,w*mix(-.15,.6,std::min(1.,q*2.2)),w*.35},{1,0,0},s*mix(.16,.03,q),0,5)); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); }
            else if (g.horn==Horn::spiral) { for (int side:{1,-1}) { Thin t; const V o=onto(H+V{side*s*.32,s*.40,s*.05}); const int n=22; for (int i=0;i<=n;++i) { const double q=double(i)/n, a=q*5.0, k=s*.17*std::pow(1-q*.93,.75); const auto at=[&](double w) { return o+V{side*(s*.10+L*.22*w/5.0),std::sin(w)*L*.30*(1-.06*w)-.02*L,-(1-std::cos(w))*L*.30*(1-.06*w)+L*.06}; }; const V p=at(a), d=unit(at(a+.05)-p), u=unit(cross(d,V{1,0,0})), v=cross(d,u); std::vector<V> r; for (int j=0;j<=8;++j) { const double b=-2*kPi*j/8; r.push_back(p+u*(std::cos(b)*k)+v*(std::sin(b)*k)); } t.rows.push_back(r); t.weights.push_back({{head,1.}}); } t.what=2; thin.push_back(std::move(t)); } }
            else if (g.horn==Horn::veil) { Thin t; const V b=onto(H+V{0,s*.5,s*.10})-V{0,s*.06,0}; const int n=22; for (int i=0;i<=n;++i) { const double q=double(i)/n, a=mix(-.95,.95,q); const V d=unit(V{std::sin(a),std::cos(a)*.95,-.55}); const double k=L*(.80+.20*std::cos(a*1.6)+.05*std::cos(q*kPi*8)); t.rows.push_back(lens(b+d*(s*.04),b+d*k,unit(cross(d,V{std::cos(a),-std::sin(a),0})),s*.03+.001,L*.04,7)); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); for (int side:{1,-1}) horn(b+V{side*s*.03,0,0},{side*.81,.56,-.55},{side*-.1,.15,-.2},L*1.05,s*.035,head); }
            else if (g.horn==Horn::flags) { for (int i=0;i<8;++i) { const double q=(i%4)/3.*2-1, back_=i/4; Thin t; const V b=onto(H+V{q*s*.26*g.broad,s*.4,s*(.42-.26*back_)}); const V d=unit(V{q*.45,1,-.35-.35*back_}), w=unit(V{-q*.25,.15,1}); const double k=L*(1-.22*std::fabs(q))*(back_>0 ? 1 : .8); for (int j=0;j<=12;++j) { const double f=j/12., x=k*(.10+.26*std::sin(kPi*std::min(.97,.06+f*.94))); const V m=b+d*(k*f-s*.05)+V{0,0,-k*.22*f*f}; t.rows.push_back(lens(m+w*(x*.6),m-w*(x*.4),{1,0,0},s*.02+.002,0,5)); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); } }
            else for (int side:{1,-1}) { const V p=onto(H+V{side*s*.2,s*.5,s*.18}); const V way=g.horn==Horn::curved ? V{side*.9,.7,-.25} : V{side*.35,1,-.35}, bend=g.horn==Horn::curved ? V{-side*.9,.5,1.9} : V{side*.1,.2,-.5}; const auto stem=horn(p,way,bend,L,r,head);
                if (g.horn==Horn::branched) for (int j=1;j<=3;++j) { const auto& [q,k]=stem[std::size_t(1+2*j)]; horn(q,V{side*(.8-.25*j),.7,j%2 ? .8 : -.5},{0,.6,0},L*(.42-.07*j),k*.72,head); } } }
        if (radial && g.horn!=Horn::none) for (int i=0;i<g.legs;++i) { const double a=kPi/2+2*kPi*(i+.5)/g.legs; const V d{std::cos(a),0,std::sin(a)}; horn(onto(V{0,g.hip+g.deep*.4,0}+d*(g.wide*.45)),d*.8+V{0,1,0},V{0,.9,0}-d*.5,g.horns,g.horns*.08,spine[0]); }
        if (g.keel>0) { Thin t; const double L=g.keel; const V a=H+V{0,-s*.06,s*1.12}, b=H+V{0,-s*.10,s*.42}; for (int i=0;i<=10;++i) { const double q=i/10.; const V m=mix(a,b,q); t.rows.push_back(lens(m+V{0,s*.03,0},m-V{0,L*std::pow(std::sin(kPi*std::clamp(.06+q*.9,0.,1.)),.8),L*.45*q},{1,0,0},s*.05,0,6)); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); }
        if (g.cover==Cover::chitin && g.plan==Plan::walker && g.head!=Head::beak && g.head!=Head::trunk)      // no lips: jaws that close from the sides, and two feelers under them
            for (int side:{1,-1}) { horn(onto(H+V{side*s*.24,-s*.14,s*.78}),{side*.42,-.22,1},{side*-1.5,.05,-.1},s*.62,s*.105,head); horn(onto(H+V{side*s*.12,-s*.24,s*.66}),{side*.25,-.75,.7},{0,.1,.5},s*.42,s*.040,head); }
        if (g.fangs>0) for (int side:{1,-1}) for (int i=0;i<4;++i) { const double z=g.head==Head::jaw ? 1.18-.16*i : 1.02-.15*i, x=g.head==Head::jaw ? .075 : i ? .29 : .20; const bool lower=i%2; horn(onto(H+V{side*s*x,s*(lower ? -.25 : -.10),s*z}),{side*.25,lower ? .55 : -1.,.35},{0,lower ? .4 : -.3,-.5},g.fangs*(i ? .62 : 1),g.fangs*.14,head,9); }
        if (g.head==Head::jaw && g.fangs<=0 && g.cover!=Cover::chitin && g.cover!=Cover::fur && g.plan==Plan::walker) for (int side:{1,-1}) for (int i=0;i<13;++i) {      // teeth of a fisher stand outside the lips, upper and lower in turn
            const double z=1.24-.052*i, L=s*.060*(1+.45*std::cos(i*1.9))*(i<9 ? 1 : .8); const bool lower=i%2; const V at=onto(H+V{side*s*.12,s*(lower ? -.150 : -.115)+s*.03*(1.24-z),s*z}); horn(at,{side*.30,lower ? 1. : -1.,.10},{side*-.30,0,-.25},L,L*.20,head,9); }
        if (g.mane>0) for (int i=0;i<11;++i) { const double a=mix(-1.9,1.9,i/10.), k=g.mane*(i%2 ? .78 : 1); const V out{std::sin(a),std::cos(a),0}, d=unit(out*.75+V{0,0,-1}), w=unit(cross(d,out)); const V b=onto(H+out*(s*.42)+V{0,s*.05,s*.12})-d*(s*.05); Thin t; for (int j=0;j<=10;++j) { const double f=j/10., x=k*(.13+.05*std::sin(kPi*f))*(1-f*f*.96); const V m=b+d*(k*f)+out*(k*.10*f*f); t.rows.push_back(lens(m+w*x,m-w*x,out,k*.035*(1-f*.7),k*.02,5)); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); }
        if (g.whip>0) for (int side:{1,-1}) { const V p=onto(H+V{side*s*.20,s*.42,s*.02}); std::vector<int> own; int up=head; const V way=unit(V{side*.45,.75,-.75}), bend{side*.15,-1.5,-.5}; V q=p, d=way; const int links=std::clamp((64-int(body.bones.size())-(g.ears>0 ? 2 : 0)-2*g.feelers)/(side>0 ? 2 : 1),1,4); /* a body has room for 64 bones in the scene: many legs and soft arms take most of them */ for (int j=0;j<links;++j) { up=bone(std::string(side>0 ? "whip_l" : "whip_r")+std::to_string(j),q,up); own.push_back(up); for (int k=0;k<20/links;++k) { q=q+d*(g.whip/20); d=unit(d+bend*(1./20)); } } whips.push_back(own); cord(p,way,bend,g.whip,s*.045,own,.55); }
        if (g.ears>0 && !radial) for (int side:{1,-1}) { if (g.guise) { leafEar(side); continue; } const V p=onto(H+V{side*s*.32,s*.42,s*.02}); const int e=bone(side>0 ? "ear_l" : "ear_r",p,head); ears.push_back(e); Thin t; t.kind=kEar; const V way=unit(V{side*.75,.8,-.25}); for (int i=0;i<=9;++i) { const double q=i/9., w=g.ears*.30*std::pow(std::sin(kPi*std::min(.97,.14+q*.86)),.75); const V m=p+way*(g.ears*q-s*.06); t.rows.push_back(lens(m+V{side*.25*w,0,w},m-V{side*.25*w,0,w},unit(V{side*-.7,.65,.1}),g.ears*.05+.002,-w*.4,4)); t.weights.push_back({{e,1.}}); } thin.push_back(std::move(t)); }
        if (g.guise) return;
        if (g.plan==Plan::upright) {
            if (g.shag>0) locks(); return; }
        if (radial || g.plan==Plan::serpent) tools(*this); if (radial || g.plan==Plan::serpent || g.plan==Plan::seed) return;
        if (g.frill>0) {      // a collar that leans back over the neck, with a tooth at the end of every ray
            Thin t; const int n=24; const double R=g.frill, A=1.85; const auto ray=[&](double a) { return unit(V{std::sin(a),std::cos(a)*.86+.12,-.30-.32*std::max(0.,std::cos(a))}); }; const V o=H+V{0,s*.02,s*.20};
            for (int i=0;i<=n;++i) { const double q=double(i)/n, a=mix(-A,A,q), L=R*(.72+.28*std::pow(std::max(0.,std::cos(a*.62)),.8))*(1+.035*std::cos(i*kPi)); const V d=ray(a), side=unit(cross(d,V{std::cos(a),-std::sin(a)*.86,0})); t.rows.push_back(lens(o+d*(s*.18),o+d*L,side.z<0 ? side*-1 : side,s*.13,-R*.07,7)); t.weights.push_back({{head,1.}}); }
            thin.push_back(std::move(t)); for (int i=1;i<12;++i) { const double a=mix(-A,A,i/12.), L=R*(.72+.28*std::pow(std::max(0.,std::cos(a*.62)),.8)); horn(o+ray(a)*(L*.97),ray(a),{},R*.15,R*.05,head); } }
        if (g.flank>0) for (int side:{1,-1}) for (int i=0;i<7;++i) { const double f=mix(.06,.94,i/6.), h=g.flank*(.6+.4*std::sin(kPi*f)); V p=top(f,side*g.wide*.40); p.y-=g.deep*.05; horn(onto(p),{side*1.,.12,-.45},{0,.1,-.3},h,h*.20,boneOf(f)); }
        if (g.sail>0) { Thin t; const int n=26; for (int i=0;i<=n;++i) { const double f=mix(-.02,.98,double(i)/n), h=g.sail*std::pow(std::sin(kPi*std::clamp(double(i)/n,.003,.997)),.7)*(1+.07*std::cos(i*kPi)); const V b=top(std::clamp(f,.02,.96))-V{0,g.deep*.10,0}; t.rows.push_back(crest(b,g.deep*.10,h,h/g.sail)); const double q=f; t.weights.push_back({{boneOf(q),1.}}); } blend(t); thin.push_back(std::move(t)); }
        if (g.spines>0) { const int n=9; for (int i=0;i<n;++i) { const double f=mix(.04,.95,double(i)/(n-1)), h=g.spines*(.5+.5*std::sin(kPi*f)); horn(top(f),{0,1,-.45},{0,0,-.5},h,h*.14,boneOf(f)); } }
        if (g.shield>0) shield();
        armour(*this); strange(*this); tools(*this); woolly(*this);
    }
    /// What lies below the joint of a foot hangs on that foot alone, however near the trunk or the next leg is.
    void sole(Point& o, int foot) const {
        const double y=body.bones[std::size_t(foot)].at.y, k=1-smooth(y*.85,y*1.5,o.p.y); if (k<=0) return;
        int own=-1, least=0; for (int i=0;i<4;++i) { if (o.weight[i]>0 && o.joint[i]==foot) own=i; if (o.weight[i]<o.weight[least]) least=i; }
        if (own<0) { own=least; o.joint[own]=std::uint8_t(foot); o.weight[own]=0; }
        double sum=0; for (int i=0;i<4;++i) { double w=o.weight[i]*(1-k); if (i==own) w+=k; o.weight[i]=float(w); sum+=w; } for (float& w:o.weight) w=float(w/sum);
    }
    /// Weights along a sheet change softly from bone to bone.
    void blend(Thin& t) const { const auto w=t.weights; const int n=int(w.size()); for (int i=0;i<n;++i) { std::vector<std::pair<int,double>> o; for (int j=-4;j<=4;++j) for (const auto& [b,k]:w[std::size_t(std::clamp(i+j,0,n-1))]) { auto at=std::find_if(o.begin(),o.end(),[&](const auto& q) { return q.first==b; }); if (at==o.end()) o.push_back({b,k/9}); else at->second+=k/9; } t.weights[std::size_t(i)]=o; } }
    /// How far a place lies under those plates, 0..1: folds and scales of the body do not come through them.
    double under(V x) const {
        if (g.shell>0) return sheltered(g,x); if (g.shield<=0) return 0; const double f=((x.z+g.trunk/2)/g.trunk-.02)/.96; if (f<=0 || f>=1) return 0; const double wide=g.shield*kPi*.56*(1-.25*std::pow(std::fabs(f-.5)*2,3)), a=std::fabs(std::atan2(x.x,x.y-(g.hip+g.deep*.22+g.slope*g.hip*f)));
        return smooth(1.04,.98,a/wide)*smooth(0,.03,f)*smooth(1,.97,f);
    }
    void shield() {     // plates over the back, one band over the next
        Thin t; const int n=48, m=16; const double wide=g.shield*kPi*.56; for (int i=0;i<=n;++i) { const double f=mix(.0,1.0,double(i)/n), band=std::fmod(f*7,1.), lift=g.deep*(.035+.05*(1-band))*smooth(0,.05,f)*smooth(1,.95,f); std::vector<V> outer, inner; const V c{0,mix(g.hip+g.deep*.22,g.hip+g.deep*.22+g.slope*g.hip,f),-g.trunk/2+g.trunk*mix(.02,.98,f)};
            for (int j=0;j<=m;++j) { const double a=mix(-wide,wide,double(j)/m)*(1-.25*std::pow(std::fabs(f-.5)*2,3)); const V d{std::sin(a),std::cos(a),0}; double r=0; for (int q=0;q<30;++q) { const double e=flesh.at(c+d*r); if (e>-1e-4) break; r+=std::max(-e*.9,2e-4); } r=std::min(r,g.deep*.8+g.hump*g.deep); const double edge=std::sin(kPi*double(j)/m); outer.push_back(c+d*(r+lift*(.35+.65*std::pow(edge,.4)))); inner.push_back(c+d*(r-g.deep*.03)); }
            std::vector<V> o=outer; for (int j=m-1;j>=0;--j) o.push_back(inner[std::size_t(j)]); o.push_back(outer[0]);      // closed on both sides: an edge left open shows the back of the plates
            std::reverse(o.begin(),o.end()); t.rows.push_back(o); t.weights.push_back({{boneOf(f),1.}}); }
        t.what=3; blend(t); thin.push_back(std::move(t));
    }

    // ---- from cones to sheets
    static void cones(Flesh& f, const std::vector<Node>& n, int chain, int=0) {
        const int parts=3; double w0, d0; V p0=catmull(n,0,w0,d0);
            for (int i=1;i<=int(n.size()-1)*parts;++i) { double w, d; const double t=double(i)/parts; const V p=catmull(n,t,w,d); Cone k; k.a=p0; k.b=p; k.ra=w0; k.rb=w; k.flat=(d0+d)/(w0+w); k.bone=n[std::size_t(std::min(int(t-.5/parts+.5),int(n.size())-1))].bone; k.chain=chain; const V way=unit(p-p0); k.up=unit(V{0,1,0}-way*way.y); if (std::fabs(way.y)>.95) k.up=unit(V{0,0,1}-way*way.z); f.cones.push_back(k); p0=p; w0=w; d0=d; }
    }
    void cones() {
        for (std::size_t c=0;c<chains.size();++c) { flesh.join.push_back(std::max(chains[c].join,1e-3)); flesh.mute.push_back(chains[c].bare && chains[c].of>=0); cones(flesh,chains[c].nodes,int(c)); }
        flesh.bound();
    }
    /// The skin round one limb and the trunk with its swellings, without the other limbs; 0: the trunk alone.
    std::vector<Flesh> parts_;
    const Flesh& part(int c) {
        if (parts_.empty()) { parts_.resize(chains.size()); for (std::size_t i=0;i<parts_.size();++i) { Flesh& f=parts_[i]; if (i && g.hip>g.thick*3.2) f.soft=g.plan==Plan::radial ? .42 : .34; f.join=flesh.join; f.mute=flesh.mute; for (const auto& k:flesh.cones) if (!k.chain || k.chain==int(i) || (chains[std::size_t(k.chain)].bare && (chains[std::size_t(k.chain)].of<0 || chains[std::size_t(k.chain)].of==int(i)))) f.cones.push_back(k); f.bound(); } }
        return parts_[std::size_t(c)]; }
    Flesh& part_(int c) { part(c); return parts_[std::size_t(c)]; }
    std::vector<std::vector<V>> raw_;      // of the limbs last wrapped: their own round surface, before it melts into anything
    std::vector<V> own_;      // of the trunk last wrapped: its surface as it is without limbs
    /// Moves a place onto the skin.
    static void lay(const Flesh& f, V& x, double e, int times) { for (int m=0;m<times;++m) { const double d=f.at(x); if (std::fabs(d)<e*.02) break; x=x-f.slope(x,e)*(d*.92); } }
    /// Limbs in pairs keep to their own side: thighs too thick for the space between them lie flat against each other there and do not go through.
    double side_(int c) const { const double x=chains[std::size_t(c)].nodes[0].at.x; return c && g.plan!=Plan::radial && std::fabs(x)>1e-6 ? (x>0 ? 1. : -1.) : 0; }
    void apart(V& x, int c) const { if (const double s=side_(c);s!=0) x.x=s*std::max(x.x*s,scale()*.004); }
    /// A leg that ends in a foot with a sole; those with a hard skin end in a point.
    bool stands(int c) const { return c>0 && chains[std::size_t(c)].foot>=0 && g.cover!=Cover::chitin; }
    static constexpr int kFootRows=20;      // a leg of fewer rows has three or four of them for its foot, a finer one seven
    /// Makes a point of the skin at x: its normal, weights, light and relief. far: 0 at the root of a limb, 1 from where it is clear of the trunk.
    /// Past its first joint an arm goes its own way: a forearm that hangs by the hip is not held by it, or the skin there would be drawn out through the arm when the elbow bends.
    void free(Point& o, const Chain& h) const {
        const auto trunk=[&](int b) { for (const auto& q:chains[0].nodes) if (q.bone==b) return true; return false; }; int first=-1; for (const auto& q:h.nodes) if (!trunk(q.bone)) { first=q.bone; break; } if (first<0) return;
        double near=0, past=0, held=0; for (int k=0;k<4;++k) { const int b=o.joint[k]; const double w=double(o.weight[k]); if (w<=0) continue; if (b==first) near+=w; else if (trunk(b)) held+=w; else for (const auto& q:h.nodes) if (q.bone==b) { past+=w; break; } }
        if (held<=0 || past<=0) return; const double keep=smooth(0,.5,near/(near+past)), left=1-held*(1-keep); for (int k=0;k<4;++k) if (o.weight[k]>0) o.weight[k]=float(double(o.weight[k])*(trunk(o.joint[k]) ? keep : 1)/left); }
    float mesh_=0;      // the finest relief the triangles of this copy can follow; what is finer is in the pictures, a corner here and there of it would only make the outline jagged
    void skin(Point& o, V x, double e, int c, double far) {
        const auto& h=chains[std::size_t(c)]; const Flesh& own=c ? part(c) : flesh; o.p=x; o.n=own.slope(x,e); if (const double s=side_(c), in=s!=0 ? -own.at(x)/(scale()*.02) : 0;in>0) o.n=unit(mix(o.n,V{-s,0,0},std::min(in,1.))); own.hang(o); if (c && h.foot<0) free(o,h); if (h.foot>=0) sole(o,h.foot); const double open=scale()*.22; o.open=float(std::clamp(.5+.5*std::min(flesh.at(x+o.n*open)/open,flesh.at(x+o.n*open*.4)/(open*.4)),.25,1.));
        float gap, who; const bool beak=g.head==Head::beak && !c && x.z>body.headAt.z+g.skull*.36; if (!beak && (h.foot<0 || o.p.y>g.thick*.8)) o.p=x+o.n*mix(double(relief.at(x,o.n,mesh_,gap,who))*(c ? mix(1,.6,far) : calm(x)),-g.deep*.012,under(x));
        // The ball of a foot is round, its sole nearly flat: what bulges below the ground is pressed up to it, or the whole foot would stand on that bulge
        // with its toes in the air. The edges stay a little higher than the middle, so that the sole fits into a hollow.
        if (const double t=g.thick, low=-.25*t, top=.10*t, floor=.012*t;stands(c) && o.p.y<top) { const double u=std::max(0.,(o.p.y-low)/(top-low)), flat=std::min(1.,2*u*(top-floor)/(top-low)); o.n=unit(V{o.n.x*flat,o.n.y,o.n.z*flat}); const auto own=std::find_if(legs.begin(),legs.end(),[&](const Leg& l) { return l.foot==h.foot; }); o.p.y=floor+(top-floor)*u*u+(own==legs.end() ? 0 : arch(*own,o.p)*(1-u)); } }
    /// Round an eye the hide lies even, or a scute would stand before it.
    double calm(V x) const { double k=1; for (const auto& e:eyes) k=std::min(k,smooth(1.7,3.4,len(x-e.at)/e.r)); return k; }
    /// Lets the limbs of one copy into its trunk, the first of the sheets.
    void weld(std::vector<Sheet>& all) {
        // A place on the trunk belongs to the limb it is nearest to: two thick thighs side by side do not take it from one another.
        std::vector<std::vector<double>> inside(all.size()); std::vector<double> first(own_.size(),1e9), second=first; for (std::size_t k=1;k<all.size();++k) { const int c=all[k].limb; for (std::size_t i=0;i<own_.size();++i) { double d=1e9; for (const auto& q:flesh.cones) if (q.chain==c) d=std::min(d,toCone(q,own_[i])); inside[k].push_back(d); if (d<first[i]) { second[i]=first[i]; first[i]=d; } else second[i]=std::min(second[i],d); } }
        for (auto& v:inside) for (std::size_t i=0;i<v.size();++i) { const double other=v[i]>first[i] ? first[i] : second[i]; v[i]=std::max(v[i],v[i]-other); }
        // What of the trunk lies between two limbs that press together stays where the trunk is: laid on the skin round all of them it would be dragged down to the bottom of the cleft.
        const auto deep=[&](int i) { return smooth(0,scale()*.06,-first[std::size_t(i)]); }; const auto settle=[&](V x, int i, double e) { V a=x, b=x; lay(flesh,a,e,5); const double k=deep(i); if (k<=0) return a; lay(part(0),b,e,5); return mix(a,b,k); };
        for (std::size_t i=0;i<own_.size();++i) if (deep(int(i))>0) { Point& o=all[0].points[i]; const float u=o.u, v=o.v; skin(o,settle(own_[i],int(i),scale()*2e-3),scale()*2e-3,0,1); o.u=u; o.v=v; }
        Sheet& t=all[0]; Weld w(t); std::vector<int> limbs; std::vector<double> reach; std::vector<int> clear; std::vector<std::vector<V>> leaves; const double fine=scale()*2e-3;
        for (std::size_t k=1;k<all.size();++k) { Sheet& s=all[k]; if (s.what!=0 || s.limb<=0 || s.limb>=int(chains.size())) continue;
            w.cut(s.limb,inside[k]); if (w.rim(s.limb).size()<3) { Weld::whole(s); continue; }
            // The first ring that is clear of the trunk all round, or the one that is most so.
            const auto& raw=raw_[std::size_t(s.limb)]; int row=1; double most=-1e9; for (int i=1;i<std::max(2,s.rows*2/3);++i) { double least=1e9, r=0; V m; for (int j=0;j+1<s.cols;++j) m=m+raw[std::size_t(i*s.cols+j)]*(1./(s.cols-1)); for (int j=0;j+1<s.cols;++j) { const V p=raw[std::size_t(i*s.cols+j)]; least=std::min(least,part(0).at(p)); r+=len(p-m)/(s.cols-1); } if (least/r>most) { most=least/r; row=i; } if (least>r*.25) break; }
            double wide=0; for (const auto& n:chains[std::size_t(s.limb)].nodes) wide=std::max(wide,std::max(n.wide,n.deep)); limbs.push_back(int(k)); row=std::min(std::max(row,s.rows>12 ? 3 : 1),s.rows-2); clear.push_back(row); reach.push_back(wide*1.3);
            // The blunt end of a thick limb may stand out of the trunk: a column there goes on over it, up along the limb and down to the trunk, beside its
            // neighbours. All led to one point they made a fan with the picture smeared over it, a hole to look at.
            V heart, next; for (int q=0;q+1<s.cols;++q) { heart=heart+raw[std::size_t(q)]*(1./(s.cols-1)); next=next+raw[std::size_t(s.cols+q)]*(1./(s.cols-1)); } const V up=unit(heart-next);
            const auto over=[&](std::vector<V>& way, V p, double d) { const std::size_t end=way.size(); V x=p; double was=d; for (int k=0;k<60;++k) { const V y=x+unit(up-part(0).slope(x,fine)*.8)*(wide*.08); const double now=part(0).at(y); if (now<0) { way.push_back(mix(x,y,was/std::max(was-now,1e-9))); return; } way.push_back(x=y); was=now; }
                way.resize(end); const double in=part(0).at(heart); way.push_back(mix(p,heart,std::clamp(d/std::max(d-in,1e-9),0.,1.))); };
            // Each column is followed up the limb to where it goes into the trunk, and the rows are spread over that way.
            leaves.emplace_back(); for (int j=0;j+1<s.cols;++j) { std::vector<V> way{raw[std::size_t(row*s.cols+j)]}; double was=1; for (int i=row-1;i>=0;--i) { const V p=raw[std::size_t(i*s.cols+j)]; const double d=part(0).at(p); if (d<0) { if (was>0 && i+1<row+1) way.push_back(mix(way.back(),p,std::clamp(was/std::max(was-d,1e-9),0.,1.))); break; } way.push_back(p); was=d; if (!i) over(way,p,d); }
                std::vector<double> far{0}; for (std::size_t i=1;i<way.size();++i) far.push_back(far.back()+len(way[i]-way[i-1])); leaves.back().push_back(way.back()); apart(leaves.back().back(),s.limb); for (int i=1;i<row;++i) { const double want=far.back()*(row-i)/row; std::size_t q=0; while (q+2<far.size() && far[q+1]<want) ++q; s.points[std::size_t(i*s.cols+j)].p=way.size()<2 ? way[0] : mix(way[q],way[q+1],std::clamp((want-far[q])/std::max(far[q+1]-far[q],1e-9),0.,1.)); } } }
        w.round(t.rows>40 ? 4 : t.rows>20 ? 1 : 0,[&](Point& o, V x, int i) { const float u=o.u, v=o.v; skin(o,settle(x,i,fine),fine,0,1); o.u=u; o.v=v; });
        for (std::size_t i=0;i<limbs.size();++i) { Sheet& s=all[std::size_t(limbs[i])]; const Flesh& f=part(s.limb); const int c=s.limb; w.join(s,c,clear[i],leaves[i],!smoothOnly(),[&](V x) { lay(f,x,fine,3); apart(x,c); return x; },[&](Point& o, V x, float u) { skin(o,x,fine,c,u*float(s.rows-1)/float(clear[i])); });
            // On a short thick limb the widening at its top is most of it: a larger picture, or the skin there is drawn out. The few that five steps do not help get more.
            for (int k=0;k<12 && drawn(s)>(k<5 ? .2 : .26);++k) { s.long_*=1.14; s.round*=1.14; } }
        // Where the leg turns into the foot the rings stand close together at the heel: evened out, or the sole is folded.
        for (std::size_t i=0;i<limbs.size();++i) { Sheet& s=all[std::size_t(limbs[i])]; const int c=s.limb, foot=chains[std::size_t(c)].foot; if (foot<0 || (stands(c) && s.rows<kFootRows)) continue; const double y=body.bones[std::size_t(foot)].at.y*1.6; int from=s.rows; while (from>clear[i]+1) { V m; for (int j=0;j+1<s.cols;++j) m=m+s.points[std::size_t((from-1)*s.cols+j)].p*(1./(s.cols-1)); if (m.y>y) break; --from; }
            Weld::relax(s,from,s.rows-1,12,[&](V x) { lay(part(c),x,fine,3); return x; }); for (int q=from*s.cols;q<(s.rows-1)*s.cols;++q) { Point& o=s.points[std::size_t(q)]; skin(o,o.p,fine,c,1); } }
        w.finish(); if (!limbs.empty()) Weld::soften(all,limbs,int(body.bones.size()),reach,[&](const Point& o) { for (const auto& l:legs) for (int k=0;k<4;++k) if (o.weight[k]>.02 && o.joint[k]==l.foot) return true; return false; });
        // Two points in one place, in the bottom of a cleft, hang on the same bones: else it opens there when the leg swings.
        const double grain=scale()*1e-4; std::map<std::array<long long,3>,const Point*> met; for (std::size_t k=0;k<=limbs.size();++k) for (Point& o:all[k ? std::size_t(limbs[k-1]) : 0].points) {
            const std::array<long long,3> cell{std::llround(o.p.x/grain),std::llround(o.p.y/grain),std::llround(o.p.z/grain)}; const Point* one=nullptr;
            for (int q=0;q<27 && !one;++q) if (const auto at=met.find({cell[0]+q%3-1,cell[1]+q/3%3-1,cell[2]+q/9-1});at!=met.end() && len(at->second->p-o.p)<grain) one=at->second;
            if (one) { std::copy_n(one->joint,4,o.joint); std::copy_n(one->weight,4,o.weight); } else met.emplace(cell,&o); }
    }
    Sheet wrap(int c, int rows, int cols) {
        const auto& h=chains[std::size_t(c)]; Sheet s; s.rows=rows; s.cols=cols+1; s.limb=c ? c : -1; s.points.resize(std::size_t(rows*(cols+1))); if (!c) own_.assign(s.points.size(),{}); raw_.resize(chains.size()); raw_[std::size_t(c)].assign(s.points.size(),{}); const auto& n=h.nodes; const double last=double(n.size()-1);
        // Rows by the length of the way, closer where the body is thin.
        std::vector<double> way{0}; const int fine=200; double w, d; V p0=catmull(n,0,w,d); for (int i=1;i<=fine;++i) { const V p=catmull(n,last*i/fine,w,d); way.push_back(way.back()+len(p-p0)/std::pow(std::max(w+d,1e-4),.45)); p0=p; }
        double from=0; if (c ) { Flesh rest; for (const auto& k:flesh.cones) if (k.chain==0) rest.cones.push_back(k); rest.join={1e-3}; for (int i=0;i<fine;++i) { const V p=catmull(n,last*i/fine,w,d); if (rest.at(p)>-.75*w) break; from=way[std::size_t(i)]; } }
        V side{1,0,0}; double metres=0, round=0; V was;
        // A leg keeps its last rows for the foot: ankle, heel, ball and tip. Spread evenly they may miss it, and the leg ends in a spike beside its toes.
        const bool shod=stands(c), close=shod && rows>=kFootRows; const auto passed=[&](double t) { return way[std::size_t(std::clamp(int(std::lround(t/last*fine)),0,fine))]; }; const int ends=close ? 6 : rows<7 ? 2 : 3; const double step=close ? .5 : 1; const bool sparse=shod && (way.back()-passed(last-ends*step))*(rows-1)<ends*(way.back()-from);      // a leg that is hardly more than its foot has rows enough there
        const auto spread=[&](int i) { if (h.blunt && rows>=8) { constexpr double back[]{0,.05,.40}; const int left=rows-1-i; return left<3 ? passed(last-back[left]) : mix(from,passed(last-.95),double(i)/(rows-4)); } if (!sparse) return mix(from,way.back(),double(i)/(rows-1)); const int left=rows-1-i; return left<=ends ? passed(last-left*step) : mix(from,passed(last-ends*step),double(i)/(rows-1-ends)); };
        // The nose: the last rows of the trunk go round its end as over a ball. One point in front of the last ring would be a cone with flat sides. A small head on a long neck gets rows from the body.
        const bool plain=g.cover==Cover::chitin || g.head==Head::trunk; const double dense=plain ? 0 : 1.6*std::clamp(g.neck/std::max(g.skull,1e-9)-2,0.,1.); const int cap=c ? 0 : std::clamp(rows/(plain ? 24 : 14),2,7), trunk_=rows-1-cap; double wEnd, dEnd; catmull(n,last,wEnd,dEnd); const double nose=(wEnd+dEnd)*.5*kPi*.5;
        std::vector<V> before(std::size_t(cols)+1);      // of the last ring: in the bend of a throat the next one may not fall behind it, or the skin folds inside out
        for (int i=0;i<rows;++i) { const double turn=cap && i>trunk_ ? kPi*.5*(i-trunk_)/cap : 0, ahead=cap ? std::min(1.,double(i)/trunk_) : 0, want=cap ? mix(from,way.back(),ahead+dense*std::pow(std::max(ahead-.5,0.),2.)*(1-ahead)) : spread(i), q=(want-from)/std::max(way.back()-from,1e-9); const int j=int(std::upper_bound(way.begin(),way.end(),want)-way.begin())-1, k=std::clamp(j,0,fine-1); const double t=last*(k+std::clamp((want-way[std::size_t(k)])/std::max(way[std::size_t(k+1)]-way[std::size_t(k)],1e-9),0.,1.))/fine;
            const V p=catmull(n,t,w,d); double w2, d2; const V t1=unit(catmull(n,std::min(t+.04,last),w2,d2)-catmull(n,std::max(t-.04,0.),w2,d2)); if (!i && std::fabs(t1.x)>.8) side={0,0,1}; side=unit(side-t1*dot(side,t1)); const V up=cross(t1,side); if (i) metres+=turn>0 ? nose/cap : len(p-was); was=p; const float q_=float(double(i)/(rows-1)); round=std::max(round,kPi*(w+d));
            const bool end=(!i && !c) || i==rows-1; V way1=t1; if (!i && !c) way1=t1*-1; 
            for (int a=0;a<=cols;++a) { const double g0=-kPi/2-2*kPi*a/cols; Point& o=s.points[std::size_t(i*(cols+1)+a)]; const V out=side*(std::cos(g0)*w)+up*(std::sin(g0)*d); V x=end ? p+way1*((w+d)*.5)+out*.02 : turn>0 ? p+out*std::cos(turn)+way1*((w+d)*.5*std::sin(turn)) : p+out; if (!c && a<cols) { auto& was_=before[std::size_t(a)]; if (ahead>.6 && !end) if (const double on=dot(x-was_,t1), least=(way.back()-from)/rows*.12;on<least) x=x+t1*(least-on); was_=x; } if (a==cols) { o=s.points[std::size_t(i*(cols+1))]; o.u=q_; o.v=1; if (!c) own_[std::size_t(i*(cols+1)+a)]=own_[std::size_t(i*(cols+1))]; continue; }
                const double e=std::max((w+d)*.02,1e-4); if (c) raw_[std::size_t(c)][std::size_t(i*(cols+1)+a)]=x; if (!c) { lay(part(0),x,e,7); own_[std::size_t(i*(cols+1)+a)]=x; } lay(c ? part(c) : flesh,x,e,7); if (c) apart(x,c); o.u=q_; o.v=float(a)/float(cols); skin(o,x,e,c,1); } }
        s.long_=metres; s.round=round; return s;
    }
    Sheet plain(const Thin& t, int rows, int cols) {
        Sheet s; s.what=t.what; const int R=int(t.rows.size())-1, C=int(t.rows[0].size())-1; s.rows=std::clamp(rows,2,R+1); s.cols=std::clamp(cols,4,C)+1; s.points.resize(std::size_t(s.rows*s.cols));
        const auto at=[&](double r, double c) { const int i=std::min(int(r),R-1), j=std::min(int(c),C-1); const double a=r-i, b=c-j; return mix(mix(t.rows[std::size_t(i)][std::size_t(j)],t.rows[std::size_t(i)][std::size_t(j+1)],b),mix(t.rows[std::size_t(i+1)][std::size_t(j)],t.rows[std::size_t(i+1)][std::size_t(j+1)],b),a); };
        for (int i=0;i<s.rows;++i) for (int j=0;j<s.cols;++j) { const double r=double(R)*i/(s.rows-1), c=double(C)*j/(s.cols-1), e=.35; Point& o=s.points[std::size_t(i*s.cols+j)]; o.p=at(r,c); const double c0=c-e<0 ? c-e+C : c-e, c1=c+e>C ? c+e-C : c+e; o.n=unit(cross(at(r,c1)-at(r,c0),at(std::min(r+e,double(R)),c)-at(std::max(r-e,0.),c))); o.u=float(i)/float(s.rows-1); o.v=float(j)/float(s.cols-1);
            const auto& w=t.weights[std::size_t(std::lround(r))]; for (std::size_t k=0;k<w.size() && k<4;++k) { o.joint[k]=std::uint8_t(w[k].first); o.weight[k]=float(w[k].second); }
            if (t.on>=0) { const Flesh& f=digits_[std::size_t(t.on)]; const double r=f.fillet, e=r*.05; V n=f.slope(o.p,e); if (dot(n,o.n)<0) o.n=o.n*-1; o.n=unit(n+o.n*.25); double near=1e9; for (const Flesh* q:f.touch) { near=std::min(near,q->core(o.p+o.n*r)); for (const Flesh* d:q->touch) if (d!=&f) near=std::min(near,d->core(o.p+o.n*r)); } o.open=float(std::clamp(.62+.38*near/r,.5,1.)); } }
        // Outwards: away from the middle of its own row.
        double sum=0; for (int i=0;i<s.rows;++i) { V m; for (int j=0;j<s.cols-1;++j) m=m+s.points[std::size_t(i*s.cols+j)].p; m=m*(1./(s.cols-1)); for (int j=0;j<s.cols-1;++j) { const auto& o=s.points[std::size_t(i*s.cols+j)]; sum+=dot(o.n,unit(o.p-m)); } }
        if (sum<0) { for (int i=0;i<s.rows;++i) { std::reverse(s.points.begin()+i*s.cols,s.points.begin()+(i+1)*s.cols); for (int j=0;j<s.cols;++j) { auto& o=s.points[std::size_t(i*s.cols+j)]; o.n=o.n*-1; o.v=1-o.v; } } }
        for (int i=1;i<=R;++i) s.long_+=len(t.rows[std::size_t(i)][0]-t.rows[std::size_t(i-1)][0]); s.long_-=1; s.round=0; for (int j=1;j<=C;++j) s.round+=len(t.rows[std::size_t(R/3)][std::size_t(j)]-t.rows[std::size_t(R/3)][std::size_t(j-1)]); return s;
    }
    /// An eye that looks somewhere. Its points carry what the shader (CreatureEye.h) wants to know: v and u the place on the eye, with the kind of the pupil and the colour of the lids packed over them, `side` its own x.
    Sheet ball(const Ball& b, int around, int skip) {
        const V side=unit(cross(std::fabs(b.look.y)<.9 ? V{0,1,0} : V{0,0,1},b.look)), up=cross(b.look,side); const V iris=irisOf(g), hide=mix(g.base,g.mark,.35); const auto eighth=[](double c) { return std::clamp(int(std::lround(std::sqrt(std::clamp(c,0.,1.))*7)),0,7); };
        const double kind=4*(1+int(pupilOf(g))), lid=4*(eighth(hide.x)*64+eighth(hide.y)*8+eighth(hide.z)); const auto m=eye::ball(around,skip); Sheet s; s.what=4; s.cols=around+1; s.rows=int(m.points.size())/s.cols; s.side=side;
        for (const auto& q:m.points) { const auto turn=[&](const float* a) { return side*a[0]+up*a[1]+b.look*a[2]; }; Point o; o.p=b.at+turn(q.p)*b.r; o.n=turn(q.n); o.joint[0]=std::uint8_t(b.bone); o.weight[0]=1; o.v=float(kind+q.x); o.u=float(lid+q.y); o.tint=iris; s.points.push_back(o); }
        for (std::size_t i=0;i+2<m.faces.size();i+=3) s.faces.push_back({int(m.faces[i]),int(m.faces[i+1]),int(m.faces[i+2])}); return s;
    }

    // ---- how it moves
    Clip clip(const char* name, double seconds) const { Clip c; c.name=name; c.seconds=seconds; c.turns.assign(body.bones.size(),std::vector<Q>(kKeys)); c.root.assign(kKeys,{}); return c; }
    static void sway(Clip& c, int bone, V axis, double amp, double lag, double turns=1) { for (int k=0;k<kKeys;++k) c.turns[std::size_t(bone)][std::size_t(k)]=c.turns[std::size_t(bone)][std::size_t(k)]*about(axis,amp*std::sin(2*kPi*(turns*k/kKeys)-lag)); }
    void lash(Clip& c, double amp) const { for (std::size_t i=0;i<whips.size();++i) for (std::size_t j=0;j<whips[i].size();++j) { sway(c,whips[i][j],{1,0,0},amp,double(j)*.9+double(i)*.7); sway(c,whips[i][j],{0,0,1},amp*.8,double(j)*.8+double(i)*2.1,2); } }
    void walk() {
        if (g.plan==Plan::serpent) {      // a wave that stands on the ground while the body goes through it; the largest crawl almost straight. On real ground Crawl.h lays the body on its track, by this wave
            const double L=g.trunk, wave=L*.60, swing=L*.074*std::clamp(std::sqrt(5/L),.40,1.), k=2*kPi/wave; Clip c=clip("Walk",wave/g.speed); std::vector<int> all=spine; all.insert(all.end(),necks.begin(),necks.end()); all.push_back(head);
            for (int key=0;key<kKeys;++key) { const double gone=wave*key/kKeys; V p{0,0,-L*.5*(1-1.05*(k*swing*k*swing)/4)}; const V first=p; double was=0;
                for (std::size_t i=0;i<all.size();++i) { double a=std::atan(swing*k*std::cos(k*(p.z+gone))); if (all[i]==head) a*=.45; c.turns[std::size_t(all[i])][std::size_t(key)]=about({0,1,0},a-was); was=a; if (i+1<all.size()) p.z+=(body.bones[std::size_t(all[i+1])].at.z-body.bones[std::size_t(all[i])].at.z)*std::cos(a); }
                c.root[std::size_t(key)]=V{swing*std::sin(k*(first.z+gone)),0,first.z+L*.5}; }
            body.clips.push_back(c); return; }
        if (legs.empty()) return;
        const paces::Stand who=stands(); const paces::Pace own=paces::walks(who,g.speed); stride("Walk",own); if (g.plan==Plan::walker || g.plan==Plan::upright) if (const auto fast=paces::runs(who,g.speed); fast.can) stride("Run",fast); }
    /// What Paces.h has to know of it: where its legs hang and stand, what it weighs.
    paces::Stand stands() const { paces::Stand s; s.kg=1050*g.trunk*g.wide*g.deep; s.trunk=g.trunk; s.g=g.gravity; s.warm=g.cover!=Cover::chitin && g.cover!=Cover::scales; s.hard=g.cover==Cover::chitin; for (const auto& l:legs) { const V h=body.bones[std::size_t(l.a)].at, f=body.bones[std::size_t(l.foot)].at; const V b=body.bones[std::size_t(l.b)].at, c=body.bones[std::size_t(l.c)].at; s.legs.push_back({{h.x,h.y,h.z},{f.x,0,f.z},h.y*mix(.42,.28,g.pillar),0,len(b-h)+len(c-b)+c.y}); } return s; }
    /// One cycle of the legs. The feet stand still while they are down; when each comes down, how far it goes and how the body rises over it is reckoned. Where nothing would carry such a body it steps as it always did.
    void stride(const char* name, const paces::Pace& p) {
        const bool runs=name[0]=='R'; const auto grid=[](double x) { return std::round(x*kKeys)/kKeys; };
        double duty=g.legs<=1 ? .58 : g.plan==Plan::radial ? .66 : g.legs==2 ? .62 : g.legs==3 ? .58 : .70, reach=g.hip*.62; if (g.plan==Plan::walker && g.legs>2) reach=std::min(reach,g.trunk*(g.yoke>0 && g.legs==3 ? .315+.10*g.yoke : .67/(g.legs-1))*(g.legs==3 && g.yoke<=0 ? .66 : .85)); if (g.plan==Plan::radial) reach=g.hip*.5; reach*=mix(1,.66,g.pillar);
        double seconds=reach/duty/g.speed; if (p.can) { duty=std::clamp(grid(p.duty),4./kKeys,17./kKeys); reach=p.way*duty/p.duty; seconds=p.seconds; } Clip c=clip(name,seconds); c.speed=reach/duty/seconds; c.duty=duty;
        const auto at=[&](int b) { return body.bones[std::size_t(b)].at; }; const auto drawn=[&](const auto& l) { const V d=at(l.a)-at(l.foot); return V{d.x,0,d.z}*p.in; }; const double bob=g.roll==3 ? 0 : g.hip*(g.legs==1 ? .025 : .012);
        // When each foot comes down. Legs in a ring keep the order they are drawn in: it has no front and no rear. But with their feet drawn in they stand close, and only the reckoned order keeps them out of each other.
        std::vector<double> lands; for (std::size_t i=0;i<legs.size();++i) lands.push_back(p.can && (g.plan!=Plan::radial || p.in>0) ? grid(p.phase[i]) : -legs[i].phase); std::vector<double> rise(kKeys);
        if (p.can && g.roll!=3) { double most=-1e9; for (int k=0;k<kKeys;++k) { const double at=double(k)/kKeys*paces::Pace::kKeys-.5+paces::Pace::kKeys; const int a=int(at); rise[std::size_t(k)]=mix(p.up[std::size_t(a%paces::Pace::kKeys)],p.up[std::size_t((a+1)%paces::Pace::kKeys)],at-a); most=std::max(most,rise[std::size_t(k)]); } for (double& y:rise) y+=p.rise-most; }      // legs that spread draw their feet in and lift the trunk
        else for (int k=0;k<kKeys;++k) rise[std::size_t(k)]=bob*std::cos(4*kPi*k/kKeys)-bob;
        // It goes as low as the legs need to reach their places: nobody walks on straight ones.
        double low=0; if (p.can) for (int k=0;k<kKeys;++k) for (std::size_t i=0;i<legs.size();++i) { const auto& l=legs[i]; double q=double(k)/kKeys-lands[i]; q-=std::floor(q); if (q>duty) continue; const V H=at(l.a), C=at(l.c)+drawn(l)+V{0,0,(.5-q/duty)*reach}; const double most=.99*(len(at(l.b)-H)+len(at(l.c)-at(l.b))), aside=(C.x-H.x)*(C.x-H.x)+(C.z-H.z)*(C.z-H.z), tall=std::sqrt(std::max(0.,most*most-aside)); low=std::max(low,H.y+rise[std::size_t(k)]-C.y-tall); }
        low=std::min(low,.12*g.hip+p.rise);
        for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys; c.root[std::size_t(k)]={0,rise[std::size_t(k)]-low,0};
            for (std::size_t i=0;i<legs.size();++i) { const auto& l=legs[i]; const V H=at(l.a), K=at(l.b), C=at(l.c), F=at(l.foot), in=drawn(l); double u=t-lands[i]; u-=std::floor(u+1e-9); const double s=u<duty ? u/duty : (u-duty)/(1-duty); const bool down=u<duty; const double z=(down ? .5-s : -.5+s*s*(3-2*s))*reach, lift=down ? 0 : std::sin(kPi*s)*g.hip*mix(.13,.075,g.pillar)*(runs ? 1.6 : 1);
                const V foot=F+in+V{0,lift-c.root[std::size_t(k)].y,z}; const double toe=runs ? .16 : .28, roll=down ? toe*smooth(.72,1,s) : toe*(1-smooth(.1,.6,s))-.10*std::sin(kPi*s); const V axis{1,0,0}; const auto turn=[&](V v, Q q) { const V u{q.x,q.y,q.z}; return v+cross(u,cross(u,v)+v*q.w)*2.; };
                const Q bend=about(axis,roll); const V ankle=foot-turn(F-C,bend); const double a=len(K-H), b=len(C-K); V d=ankle-H; const double L=std::clamp(len(d),std::fabs(a-b)*1.02,(a+b)*.998); d=unit(d); const V d0=unit(C-H); V pole=(K-H)-d0*dot(K-H,d0); pole=len(pole)>1e-6*a ? turn(unit(pole),between(d0,d)) : unit((K-H)-d*dot(K-H,d)); const double x=(a*a+L*L-b*b)/(2*a*L); const V knee=H+d*(a*x)+pole*(a*std::sqrt(std::max(0.,1-x*x))), end=H+d*L;
                const Q q1=between(K-H,knee-H), q2=between(C-K,end-knee); c.turns[std::size_t(l.a)][std::size_t(k)]=q1; c.turns[std::size_t(l.b)][std::size_t(k)]=back(q1)*q2; c.turns[std::size_t(l.c)][std::size_t(k)]=back(q2)*bend; c.turns[std::size_t(l.foot)][std::size_t(k)]=back(bend); } }
        if (g.plan==Plan::walker) { for (std::size_t i=0;i<tails.size();++i) sway(c,tails[i],{0,1,0},.07+.03*double(i),double(i)*.7); for (std::size_t i=0;i<necks.size();++i) sway(c,necks[i],{1,0,0},.025,double(i)*.4,2); sway(c,head,{1,0,0},-.05,.8,2); }
        else if (g.plan==Plan::upright) { for (std::size_t i=0;i<arms.size();++i) { const double lag=(i%2 ? -.5 : .5)*kPi, k=i<2 ? 1 : .22; sway(c,arms[i][0],{1,0,0},.34*k,lag); sway(c,arms[i][1],{1,0,0},.16*k,lag+.5); } sway(c,spine[1],{0,1,0},.05,.5*kPi); sway(c,spine[2],{0,1,0},.05,.5*kPi); sway(c,necks[0],{0,1,0},-.09,.5*kPi); sway(c,spine[0],{0,0,1},.022,0); for (std::size_t i=0;i<tails.size();++i) sway(c,tails[i],{0,1,0},.05+.02*double(i),double(i)*.6); }
        else for (int n:necks) sway(c,n,{0,0,1},.03,.5);
        lash(c,.07);
        for (const auto& a:arms) { sway(c,a[0],{1,0,0},.10,.4,2); sway(c,a[1],{1,0,0},.08,1.1,2); }
        body.clips.push_back(c);
    }
    void idle() { Clip c=clip("Idle",5.5); lash(c,.09); for (std::size_t i=0;i<tails.size();++i) sway(c,tails[i],{0,1,0},.06,double(i)*.8); for (std::size_t i=0;i<necks.size() && i<4;++i) sway(c,necks[i],{1,0,0},.02,double(i)*.5); if (g.plan==Plan::serpent) for (std::size_t i=0;i<spine.size();++i) sway(c,spine[i],{0,1,0},.05,double(i)*.5); if (g.plan==Plan::radial) sway(c,spine[0],{0,0,1},.012,0); if (g.plan==Plan::upright) { sway(c,head,{0,1,0},.30,.4); sway(c,head,{1,0,0},.06,1.9,2); sway(c,spine[2],{1,0,0},.014,0,2); for (std::size_t i=0;i<arms.size();++i) { sway(c,arms[i][0],{1,0,0},i<2 ? .035 : .05,double(i)*.8); sway(c,arms[i][1],{1,0,0},i<2 ? .05 : .16,double(i)*1.3,i<2 ? 1 : 2); } } body.clips.push_back(c); }
    void fly() {
        if (g.plan==Plan::whirl) { for (const char* name:{"Fly","Glide"}) { Clip c=clip(name,1.5); for (int k=0;k<kKeys;++k) { c.turns[std::size_t(arms[0][0])][std::size_t(k)]=about({0,1,0},2*kPi*k/kKeys); c.root[std::size_t(k)]={0,g.span*.05*std::sin(2*kPi*k/kKeys),0}; } for (std::size_t i=0;i<tails.size();++i) sway(c,tails[i],{0,1,0},.16,double(i)*.8); sway(c,spine[0],{0,1,0},.06,0); body.clips.push_back(c); } return; }
        if (g.plan==Plan::seed) { for (const char* name:{"Fly","Glide"}) { Clip c=clip(name,3.6); for (std::size_t i=0;i<arms.size();++i) { const double a=2*kPi*double(i)/6; sway(c,arms[i][0],{std::sin(a),0,-std::cos(a)},.20,0); } sway(c,spine[0],{1,0,0},.10,1.1); for (int k=0;k<kKeys;++k) c.root[std::size_t(k)]={0,g.span*.10*std::sin(2*kPi*k/kKeys+.9),0}; body.clips.push_back(c); } return; }
        // The tips go up and down by a fifth of the way flown in a beat, so the speed and the span set how often it beats. The three joints below carry them .74 rad to either side.
        // GIVEN(bag-beat): a body that floats on gas pulls its flaps in once in two to eight seconds; by the drag of the bag.
        const bool bag=g.plan==Plan::floater; const double beat=bag ? std::clamp(1.6*std::sqrt(g.trunk),2.,8.) : std::clamp(1/paces::beats(g.speed,g.span*2,.74),.1,4.);
        for (const char* name:{"Fly","Glide"}) { const bool glide=name[0]=='G'; Clip c=clip(name,glide && !bag ? 4 : beat);
            for (const auto& w:wings) for (int j=0;j<3;++j) sway(c,w.bones[j],{0,0,1},w.side*(glide ? .035 : bag ? .22 : j ? .34 : .52)*(bag && glide ? 4 : 1),j*.75+w.phase*2*kPi);
            lash(c,.06); for (std::size_t i=0;i<tails.size();++i) sway(c,tails[i],bag ? V{0,1,0} : V{1,0,0},bag ? .10 : .03,double(i)*.8); for (std::size_t i=0;i<arms.size();++i) for (std::size_t j=0;j<arms[i].size();++j) { sway(c,arms[i][j],{1,0,0},.10,double(j)*.9+double(i)*.8); sway(c,arms[i][j],{0,0,1},.06,double(j)*.7+double(i)*1.7); }
            if (!glide && !bag) for (int k=0;k<kKeys;++k) c.root[std::size_t(k)]={0,-.05*g.span*std::sin(2*kPi*k/kKeys+.6),0}; body.clips.push_back(c); }
    }

    /// Length and height without a skin, within a few parts of a hundred: a list of hundreds of kinds asks for nothing else.
    void measure(double& length, double& tall) {
        rough_=true;
        switch (g.plan) { case Plan::walker: if (g.roll) rolling::body<Chain,Thin>(*this); else walkers(); break; case Plan::radial: radials(); break; case Plan::serpent: serpents(); break; case Plan::flyer: flyers(); break; case Plan::floater: floaters(); break; case Plan::upright: uprights(); break; case Plan::whirl: whirls(); break; case Plan::seed: seeds(); break; case Plan::home: break; }
        bladder(*this); cones(); V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; const auto take=[&](V p, double r) { lo={std::min(lo.x,p.x-r),std::min(lo.y,p.y-r),std::min(lo.z,p.z-r)}; hi={std::max(hi.x,p.x+r),std::max(hi.y,p.y+r),std::max(hi.z,p.z+r)}; };
        ornaments(); for (const auto& k:flesh.cones) { take(k.a,k.ra); take(k.b,k.rb); } for (const auto& t:thin) for (const auto& row:t.rows) for (const auto& p:row) take(p,0);
        length=hi.z-lo.z; tall=hi.y-std::max(std::min(lo.y,0.),-g.hip*.05); }
    /// How much room the body takes, m3, without a skin: its cones and its shell as cells, each cell once however many of them lie over it. Hair, horns, digits and wings are left out: wings are drawn thicker than they are, or from afar nobody would see them.
    double bulk() {
        rough_=true;
        switch (g.plan) { case Plan::walker: if (g.roll) rolling::body<Chain,Thin>(*this); else walkers(); break; case Plan::radial: radials(); break; case Plan::serpent: serpents(); break; case Plan::flyer: flyers(); break; default: return 0; }
        cones(); V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; const auto take=[&](V p, double r) { lo={std::min(lo.x,p.x-r),std::min(lo.y,p.y-r),std::min(lo.z,p.z-r)}; hi={std::max(hi.x,p.x+r),std::max(hi.y,p.y+r),std::max(hi.z,p.z+r)}; };
        const auto reach=[](const Cone& c, double r) { return r*std::max(1.,c.flat); }; const Shell shell(g); const bool housed=g.shell>0;
        for (const auto& c:flesh.cones) { take(c.a,reach(c,c.ra)); take(c.b,reach(c,c.rb)); } if (housed) { take({shell.W,shell.rim+shell.high,shell.mid+shell.L},0); take({-shell.W,shell.rim,shell.mid-shell.L},0); }
        // Cells as fine as the limbs ask for; a long thin body has few of them across, so there are never many.
        const V size=hi-lo; const double h=std::max(std::cbrt(size.x*size.y*size.z/6000),std::max({size.x,size.y,size.z})/120); const int nx=int(size.x/h)+1, ny=int(size.y/h)+1, nz=int(size.z/h)+1; std::vector<char> in(std::size_t(nx)*std::size_t(ny)*std::size_t(nz),0); std::size_t many=0;
        const auto fill=[&](V a, V b, const auto& inside) { const auto from=[&](double x, double l) { return std::max(0,int(std::ceil((x-l)/h-.5))); }; const auto to=[&](double x, double l, int n) { return std::min(n-1,int(std::floor((x-l)/h-.5))); };
            const int x1=to(b.x,lo.x,nx), y1=to(b.y,lo.y,ny), z1=to(b.z,lo.z,nz); for (int z=from(a.z,lo.z);z<=z1;++z) for (int y=from(a.y,lo.y);y<=y1;++y) for (int x=from(a.x,lo.x);x<=x1;++x) { char& c=in[(std::size_t(z)*std::size_t(ny)+std::size_t(y))*std::size_t(nx)+std::size_t(x)]; if (!c && inside(V{lo.x+(x+.5)*h,lo.y+(y+.5)*h,lo.z+(z+.5)*h})) { c=1; ++many; } } };
        for (const auto& c:flesh.cones) { const double r=std::max(reach(c,c.ra),reach(c,c.rb)); fill({std::min(c.a.x,c.b.x)-r,std::min(c.a.y,c.b.y)-r,std::min(c.a.z,c.b.z)-r},{std::max(c.a.x,c.b.x)+r,std::max(c.a.y,c.b.y)+r,std::max(c.a.z,c.b.z)+r},[&](V p) { return toCone(c,p)<0; }); }
        if (housed) fill({-shell.W,shell.rim,shell.mid-shell.L},{shell.W,shell.rim+shell.high,shell.mid+shell.L},[&](V p) { const double r=Shell::round(p.x/shell.W,(p.z-shell.mid)/shell.L); return r<1 && p.y-shell.rim<shell.high*std::pow(1-std::pow(r,2.7),shell.form==2 ? .40 : .56); });
        return double(many)*h*h*h; }
    bool rough_=false;      // rough_: nobody looks at it, measure()
    double detail_=1.5; bool smoothOnly() const { return g.guise || g.plan==Plan::upright || g.plan==Plan::seed || g.plan==Plan::whirl; }
    Body make(bool whole) {
        switch (g.plan) { case Plan::walker: if (g.roll) rolling::body<Chain,Thin>(*this); else walkers(); break; case Plan::radial: radials(); break; case Plan::serpent: serpents(); break; case Plan::flyer: flyers(); break; case Plan::floater: floaters(); break; case Plan::upright: uprights(); break; case Plan::whirl: whirls(); break; case Plan::seed: seeds(); break; case Plan::home: break; }
        bladder(*this); cones(); gaze(*this);
        // The eyes sit in the skin, two fifths of the ball out of it.
        for (auto& e:eyes) { if (g.stalk<=0 || g.plan!=Plan::walker || &e-eyes.data()>1) for (int i=0;i<16;++i) { const double d=flesh.at(e.at)+e.r*(g.cover==Cover::fur ? .42 : .16); e.at=e.at-flesh.slope(e.at,e.r*.2)*(d*.8); } if (e.r>=g.eye*.52) body.eyes.push_back(e.at); const V away=flesh.slope(e.at,e.r*.5); e.look=g.guise>=10 ? unit(V{away.x*.20,away.y*.15,1}) : unit(V{away.x,away.y*.70,away.z+(g.plan==Plan::radial ? 0 : .22)}); if (g.stalk>0) e.look=unit(V{e.at.x>0 ? .75 : -.75,.45,.8}); }
        for (auto& q:body.nostrils) for (int i=0;i<10;++i) q=q-flesh.slope(q,g.skull*.02)*(flesh.at(q)*.9);
        ornaments();
        static constexpr double fine[kCopies]{1,.52,.30,.15}; int limbs=-1; for (const auto& q:chains) limbs+=!q.bare; const double near=smoothOnly() ? 1 : detail_;
        for (int l=whole ? 0 : kCopies-1;l<kCopies;++l) { const double k=fine[l]; mesh_=float(scale()*.04/k); std::vector<Sheet> all; const double thinOut=limbs>8 ? .8 : 1, more=l ? 1 : near;
            for (std::size_t c=0;c<chains.size();++c) if (!chains[c].bare) { const double much=(chains[c].foot>=0 && g.cover==Cover::chitin) || std::any_of(chains.begin(),chains.end(),[&](const Chain& q) { return q.of==int(c); }) ? 1 : 0;      // a limb with muscles is drawn finer than a feeler or a stump
                all.push_back(c ? wrap(int(c),std::max(stands(int(c)) ? (l==3 ? 6 : l==2 ? 9 : 13) : l==3 ? 4 : 6,int(26*k*thinOut*(1+(more-1)*(1.1+.7*much)))),std::max(l==3 ? 3 : 4,int(14*k*thinOut*(1+(more-1)*(1.1+.5*(chains[c].foot>=0 && g.hip>g.thick*3.2 ? 1 : much)))))) : wrap(0,std::max(10,int(96*k*more)),std::max(6,int(36*k*more)))); }
            weld(all); int hair=0, thread=0; for (const auto& t:thin) { if (g.plan==Plan::seed && l && (thread++)%(l==1 ? 2 : 3)) continue; if (l==3 && ((t.what==2 && g.roll!=2) || t.what==9 || (t.what==7 && g.plan!=Plan::seed))) continue; if (l==2 && (t.kind>=210 || (t.kind>=202 && t.kind<=204))) continue; if (l==3 && t.kind>=200) continue; if (l && t.kind==301) continue; const int few=l==0 ? 1 : l==1 ? 2 : l==2 ? 3 : 5; if (t.what==6 && (hair++)%few) continue; const int R=int(t.rows.size()), C=int(t.rows[0].size())-1;
                Thin broad; if (t.what==6 && few>1) { broad=t; for (auto& row:broad.rows) { V mid; for (const auto& p:row) mid=mid+p*(1./double(row.size())); for (auto& p:row) p=mid+(p-mid)*(.85*few); } }      // fewer locks are as much wider, else the skin shows from afar
                const double rows=l && t.kind>=200 && t.kind<=300 && t.kind!=210 ? k*.66 : k;      // toes and claws of the coarser copies are a few pixels each: herds are mostly made of it
                const bool crowd=!l && legs.size()>(g.shield>0 || g.shell>0 ? 4u : 6u) && t.kind>=200 && t.kind<=301 && t.kind!=210;      // eight feet and more, six under a shield: each is drawn with less, or the feet alone would weigh as much as a body
                all.push_back(plain(broad.rows.empty() ? t : broad,crowd ? std::max(4,int(R*.75)) : l==0 ? R : std::max(g.roll && l<3 ? 6 : 3,int(R*rows)),crowd ? std::max(4,int(C*(legs.size()>6 ? .7 : .85))/2*2) : l==0 ? C : std::max(4,int(C*k)/2*2))); if (t.kind==210) { all.back().long_*=2.2; all.back().round*=2.2; } if (t.kind==200 || t.kind==205 || t.kind==300 || t.kind==301) { all.back().long_*=1.8; all.back().round*=1.8; } if (t.what==6) all.back().limb=100+t.kind; else if (t.kind>=200) all.back().limb=t.kind==301 ? 300 : t.kind==204 ? 200 : t.kind; else if (t.kind==kEar) all.back().limb=-2; if (t.what!=6 && t.what!=7 && t.what!=8 && (t.kind<210 || t.kind>=300) && !(g.roll==1 && t.what==3)) Weld::whole(all.back()); }      // closed at both ends: a wing or a claw seen from its tip is no pipe; a plate of the hoop is an arch and has ends of its own
            if (l<3) for (const auto& e:eyes) all.push_back(ball(e,l==0 ? (eyes.size()>8 ? 14 : 20) : l==1 ? 12 : 8,l==0 ? 1 : 2)); body.copies.push_back(std::move(all)); }
        // What stands does so on the ground; what flies has it where it hangs.
        V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (const auto& s:body.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
        walk(); idle(); rolling::curl(*this); if (g.plan==Plan::flyer || g.plan==Plan::floater || g.plan==Plan::whirl || g.plan==Plan::seed) fly();
        body.length=hi.z-lo.z; body.tall=hi.y-std::min(lo.y,0.); body.wide=hi.x-lo.x; body.speed=g.speed; body.size=scale(); body.eye=g.eye; body.genome=g; return std::move(body);
    }
};
} // namespace detail
} // namespace aiverse::genesis::creature
#include "Arbor.h"
#include "Nests.h"
#include "Folk.h"
#include "Hominid.h"
#include "HoverBody.h"
#include "Tresses.h"
#include "Wardrobe.h"
#include "Tailor.h"
#include "UprightBody.h"
#include "WildBody.h"
#include "MindBody.h"
#include "MoodPoses.h"
#include "MindBand.h"
#include "Garb.h"
namespace aiverse::genesis::creature {

/// Length and height of a body in metres, a hundred times faster than the body itself. Not for trees with homes.
inline void measure(const Genome& g, double& length, double& tall) { detail::Maker(g).measure(length,tall); }
/// The room a body takes without its wings, m3; 0 for what floats, spins or has no flesh.
inline double bulk(const Genome& g) { return detail::Maker(g).bulk(); }
/// The same body k times as large; a wing carries a weight and keeps its size. Its pace goes by the length of its legs.
inline void sized(Genome& g, double k) {
    for (double* q:{&g.trunk,&g.wide,&g.deep,&g.hip,&g.thick,&g.neck,&g.skull,&g.tail,&g.sail,&g.spines,&g.ears,&g.horns,&g.foreleg,&g.frill,&g.club,&g.flank,&g.eye,&g.whip,&g.mane,&g.fangs,&g.keel,&g.nose,&g.quills,&g.wheel,&g.wheelWide,&g.wheelBase,&g.pipe,&g.feeler,&g.fan,&g.tusk,&g.coat,&g.shag,&g.brush,&g.arm,&g.tailSize,&g.comb,&g.spade,&g.probe,&g.web,&g.gills,&g.coil}) *q*=k;
    if (g.plan!=Plan::flyer) { g.span*=k; g.chord*=k; g.speed*=std::sqrt(k); } }
/// kg/m3 of what one sees: flesh with bone and lungs weighs about as much as water, a bird in its feathers .60 to .81 of that and plucked .88 to 1.05 (eleven wild kinds, Hamershock, Seamans and Bernhardt 1993).
inline double density(const Genome& g) { return g.plan==Plan::flyer ? g.cover==Cover::feathers ? 710 : 970 : 1000; }
/// whole: false gives the bones, the clips and the size over the coarsest copy alone, many times faster.
/// detail: how much finer the nearest copy is than the smooth body needs, each way; 1 for a phone.
inline Body make(const Genome& g, bool whole=true, double detail=1.5) {
    if (g.plan==Plan::home && g.guise) return nests::Maker(g).make(whole);
    if (g.plan==Plan::home) return arbor::Maker(g).make(whole);
    if (g.guise>=10 && g.face.kin==hominid::Strange) return hominid::strangers(g,whole);
    if (g.guise>=10) { hominid::Maker m(g); m.detail_=detail; Body b=m.make(whole); hominid::dress(m,b); hominid::armed(m,b); return b; }
    detail::Maker m(g); m.detail_=detail; Body b=m.make(whole); if (g.guise) folk::dress(m,b); return b;
}

} // namespace aiverse::genesis::creature

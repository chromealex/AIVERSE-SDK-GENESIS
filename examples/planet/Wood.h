#pragma once
// Where trees stand on a planet. No renderer here.
//
// A tree has a place and a number `a` (0..1) that belong to the planet for ever; it stands where a < keep, the density of the
// wood there: Cover::trees, worked out by Ground.h (groves, hollows, rivers, cliffs, shores, the cold). A change of climate
// or season changes the density, never the places, and every distance shows the same trees.
#include "Flora.h"
#include "GreatTrees.h"
#include "Spot.h"
#include "Tile.h"
#include <algorithm>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace genesis::planet {

/// Keeps a name made at run time for as long as the program lives, so that WoodKind::model may point to it. The same text once.
inline std::string_view kept(const std::string& name) { static std::mutex one; static std::set<std::string> all; const std::lock_guard hold(one); return *all.insert(name).first; }

/// A kind of tree: the model of Terra that stands for it and where it grows. Names that begin with "gen:" are plants grown on the spot (Herbs.h); theirs come from kept().
struct WoodKind {
    std::string_view model;
    double share=1, tall=1, wide=1;     // of the wood; height and crown against the planet's main tree
    double tint=1, hue=0;               // of the leaf: brightness; above 0 yellower, below 0 bluer
    double from=-300, full=-299, fade=998, to=999;      // Climate::warmC: none below `from`, all from `full` to `fade`, none above `to`
    int open=0;                         // 1: only where trees are few, -1: only where they are many
    bool bush=false;
    double metres=0;                    // above 0: a plant with a height of its own and the proportions of its model; `tall` and `wide` are not asked then
    int storey=0;                       // of such a plant: 0 a tree, 1 between and under the trees, 2 on the floor, seen near the eye only (floorLevel())
    bool mild=false;                    // of a temperate wood: where the year is hot it stands in closed woods only, never among the thorns of a savanna
    bool yearly=false;                  // the four are means of the year (Climate::yearC), as the herbarium has them, not of the warm month
    double great=0;                     // above 0: giants (GreatTrees.h) with a height of their own, `metres`; in their groves this share of the trees seen from afar, nowhere else
    giants::Land land=giants::Anywhere; // the only land where such giants grow
    double rocks=-1;                    // the share on rocks that float (Isles.h); below 0: as on the ground
};

/// The trees of a planet, from `plants.canopy` of globe.json.
struct Wood {
    double heightM=20, crownM=10;       // a grown tree; crown is a diameter and the mean distance between trunks
    std::vector<WoodKind> kinds{{}};    // the first is the planet's main tree
    int seed=0;
    struct Lone { Vec at; int kind=0; double high=20, wide=8; };      // metres: height, radius of the crown
    std::vector<Lone> alone;            // grown trees that stand where a scene wants them, whatever the density of the wood (Vale.h)
    bool closed=false;                  // a jungle: it leaves few meadows in the unique places (Vistas.h)
    float leaf[3]{}; bool own=false;    // own: the plants of Herbs.h; the mean colour of what is seen of them from above
    double lush=.10;                    // how full the bare patches of the floor are: 0 to 1; from .3 on it covers glades and open grass too, as a flowering meadow does
    double scrub=0;                     // between the woods: how full open earth is of shrubs, low plants and lone trees, 0 to 1 (sparse() below); 0: bare
    double glade=0;                     // metres: every place where a herd or a grove may stand (Spot.h) is left open that far

    /// agoMa: the Earth so many million years ago, see bygone(). The Earth has trees of its own by climate; elsewhere Flora.h chooses them by the numbers of the planet.
    static Wood of(double heightM, double crownM, std::string_view habit, std::string_view leaf, bool earth=false, double agoMa=0, const Realm& realm={}) {
        Wood w; w.closed=realm.flora=="woven"; w.heightM=heightM; w.crownM=std::clamp(crownM,2.0,20.0);
        if (!earth && agoMa<=0) if (auto own=flora<WoodKind>(heightM,habit,leaf,realm);!own.empty()) { w.kinds=std::move(own); return w; }
        const WoodKind shrub{.model="shrub",.share=.14,.tall=.20,.wide=.5,.tint=1.05,.bush=true};
        if (agoMa>0) w.kinds=bygone(agoMa);
        else if (earth) w.kinds={
            {.model="oak",.from=7,.full=13,.fade=24,.to=28,.mild=true},
            {.model="oak",.wide=1.1,.tint=.9,.from=24,.full=28,.open=-1},          // the broad trees of the hot wet woods
            {.model="spruce",.share=.9,.tall=1.1,.wide=.8,.tint=.84,.from=1,.full=4,.fade=10,.to=17},
            {.model="pine",.share=.5,.tall=.95,.wide=.8,.tint=.9,.hue=-.15,.from=1,.full=6,.fade=20,.to=29,.mild=true},
            {.model="birch",.share=.4,.tall=.85,.wide=.7,.tint=1.15,.hue=.15,.from=0,.full=3,.fade=12,.to=18},
            {.model="cocos",.share=.13,.tall=.75,.wide=.8,.from=23,.full=29,.open=-1},
            {.model="umbrella-acacia",.tall=.47,.wide=.95,.tint=1.05,.hue=.2,.from=19,.full=25,.open=1},
            {.model="fever-tree",.share=.35,.tall=.75,.wide=.85,.tint=1.25,.hue=.35,.from=22,.full=27,.open=1},
            {.model="baobab",.share=.07,.tall=.66,.wide=1.05,.tint=1.05,.from=20,.full=25,.open=1},      // one among many
            {.model="thorn-bush",.share=.45,.tall=.12,.wide=.5,.tint=.95,.hue=.15,.from=18,.full=24,.open=1,.bush=true},shrub,
            // The giants of California. Of two kinds, but one model: broader and with a stouter trunk in the mountains. From .75 of `metres` to a quarter more.
            {.model="redwood",.tint=1.02,.metres=90,.great=.38,.land=giants::Coast},{.model="redwood",.wide=1.55,.tint=1.06,.metres=70,.great=.26,.land=giants::Sierra}};
        else if (heightM<3.5) { w.kinds={shrub}; w.kinds[0].share=w.kinds[0].tall=w.kinds[0].wide=w.kinds[0].tint=1; w.kinds[0].bush=false; }
        else if (leaf=="frond" || habit=="rosette") { w.kinds={{.model="cocos"},shrub}; w.kinds[1].share=.3; }
        else if (needles(habit,leaf)) w.kinds={{.model="spruce"},{.model="pine",.share=.35,.tall=.9,.tint=1.05},{.model="oak",.share=.12,.tall=.8,.wide=.95,.tint=1.12},shrub};
        else w.kinds={{.model="oak"},{.model="spruce",.share=.16,.tall=1.1,.wide=.8,.tint=.84},{.model="birch",.share=.18,.tall=.85,.wide=.7,.tint=1.12,.fade=12,.to=18},shrub};      // no birch in a hot wood, as on the Earth
        // Hot wet woods have storeys: a few giants over the roof, fans of fronds under it.
        if (!earth && heightM>=20 && !needles(habit,leaf)) for (const WoodKind& k:{WoodKind{.model="oak",.share=.10,.tall=1.75,.wide=1.35,.tint=.86,.from=20,.full=25,.open=-1},WoodKind{.model="cocos",.share=.42,.tall=.55,.wide=.8,.tint=1.1,.from=20,.full=25,.open=-1}}) w.kinds.push_back(k);
        if (!earth && !needles(habit,leaf)) for (auto& k:w.kinds) if (k.model=="spruce") k.fade=17, k.to=24;
        // Dry open country has forms of its own on any world: flat crowns that shade their roots, trunks that store water, thorns.
        if (!earth && heightM>=3.5) for (const WoodKind& k:{WoodKind{.model="umbrella-acacia",.share=.8,.tall=.5,.wide=.95,.from=16,.full=23,.open=1},WoodKind{.model="baobab",.share=.12,.tall=.7,.wide=1.05,.tint=1.05,.from=18,.full=25,.open=1},
            WoodKind{.model="thorn-bush",.share=.35,.tall=.13,.wide=.5,.tint=.95,.from=16,.full=22,.open=1,.bush=true}}) w.kinds.push_back(k);
        return w;
    }
    /// The woods of another age, by what fossils tell of the time: conifers everywhere since the Carboniferous, short plants with a crown of fronds
    /// (tree ferns, cycads) in the warmth, broad leaves only since the middle of the Cretaceous, no savanna trees before the grass. The models are
    /// today's trees of the nearest build, so a wood tells the kind of plant and not the species.
    static std::vector<WoodKind> bygone(double agoMa) {
        std::vector<WoodKind> v{{.model="pine",.share=1,.tall=1.15,.wide=.8,.tint=.88,.from=3,.full=8}};
        if (agoMa<320) v.push_back({.model="spruce",.share=.8,.tall=1.1,.wide=.8,.tint=.84,.from=-6,.full=0,.fade=15,.to=24});
        v.push_back({.model="cocos",.share=.45,.tall=.26,.wide=.42,.tint=.92,.from=9,.full=16});
        if (agoMa<110) { const double k=std::clamp((110-agoMa)/40,.1,1.0); v.push_back({.model="oak",.share=.75*k,.tall=.8,.wide=.95,.from=5,.full=11}); }
        v.push_back({.model="shrub",.share=.2,.tall=.16,.wide=.5,.tint=.95,.bush=true});
        return v;
    }
    /// Whether the planet's main tree is a conifer.
    static bool needles(std::string_view habit, std::string_view leaf) { return leaf=="needle" || (habit=="columnar" && leaf!="frond"); }
    double share(const WoodKind& k, const Climate& c) const;
    /// Giants of this wood that may stand near a place of the planet: the height of the highest there; 0: none.
    double giant(Vec d) const { double top=0; for (const auto& k:kinds) if (k.great>0 && giants::near(k.land,latitude(d),longitude(d))) top=std::max(top,k.metres*1.2); return top; }
    /// How many of a hundred grown trees at a place, `high` metres over the sea, are giants of that kind: 0 to 1. Exact for every tree, not blended over a tile.
    double groves(const WoodKind& k, Vec d, double R, double high, const Climate& c) const;
};

namespace wood {
inline std::uint32_t hash(int s, int x, int y, int z) {
    std::uint32_t h=std::uint32_t(s)*0x9E3779B1u;
    h=(h^std::uint32_t(x))*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13;
    h=(h^std::uint32_t(z))*0x27D4EB2Fu; h^=h>>16; h*=0x165667B1u; return h^h>>11;
}
inline double smooth(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.0,1.0); return x*x*(3-2*x); }     // a may lie above b
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
/// Soft noise, 0..1, that knows no cube faces: p counts in its waves.
inline double soft(Vec p, int seed) {
    const double fx=std::floor(p.x), fy=std::floor(p.y), fz=std::floor(p.z);
    const auto ease=[](double t) { return t*t*(3-2*t); };
    const double x=ease(p.x-fx), y=ease(p.y-fy), z=ease(p.z-fz); double sum=0;
    for (int i=0;i<8;++i) {
        const int a=i&1, b=i>>1&1, c=i>>2;
        sum+=(a ? x : 1-x)*(b ? y : 1-y)*(c ? z : 1-z)*double(hash(seed,int(fx)+a,int(fy)+b,int(fz)+c)>>8)/16777215.0;
    }
    return sum;
}
} // namespace wood
inline double Wood::groves(const WoodKind& k, Vec d, double R, double high, const Climate& c) const {
    if (k.great<=0) return 0; const double g=giants::grove(d,R,high,k.land,seed+4100,wood::soft); if (g<=0 || k.land!=giants::Anywhere) return k.great*g;
    const double warm=k.yearly && std::isfinite(c.yearC) ? c.yearC : c.warmC; return k.great*g*wood::smooth(k.from,k.full,warm)*(1-wood::smooth(k.fade,k.to,warm))*wood::smooth(.25,.55,c.trees);
}
inline double Wood::share(const WoodKind& k, const Climate& c) const {
    if (k.great>0) return 0;                                                // chosen by its groves
    const double few=wood::smooth(.50,.25,c.trees);
    const double leaf=c.broad<0 ? 1 : (k.model==std::string_view("spruce") || k.model==std::string_view("pine") ? 1-c.broad : k.bush ? 1 : 6*c.broad);
    const double rule=c.broad>=0 ? wood::smooth(.2,.1,c.broad) : 0, hardy=k.model==std::string_view("spruce") ? 9*rule : 0, rare=k.model==std::string_view("pine") ? 1-.65*rule : 1;       // where conifers rule, firs of this shape stand in the mild valleys too and hold most of the ground
    const double warm=k.yearly && std::isfinite(c.yearC) ? c.yearC : c.warmC, tender=!k.yearly && k.from>=16 && std::isfinite(c.coldC) ? wood::smooth(-1,5,c.coldC) : 1;      // plants of hot countries die in a frost
    return k.share*rare*leaf*tender*wood::smooth(k.from,k.full,warm)*(1-wood::smooth(k.fade,k.to,warm-hardy))*(k.open>0 ? few : k.open<0 ? 1-few : k.mild ? 1-few*wood::smooth(18,22,c.warmC) : 1);
}

/// The one broad exception to the Earth's woods by warmth alone: from the Rocky Mountains to the Pacific, 38 to 61 degrees north, conifers hold
/// mild lowlands that elsewhere belong to broad trees (dry summers, wet mild winters). As Climate::broad: about .02 inside, below 0 elsewhere.
inline double coniferCoast(Vec d) {
    const double lat=latitude(d), lon=longitude(d), in=wood::smooth(37,40,lat)*wood::smooth(62,60,lat)*wood::smooth(-142,-137,lon)*wood::smooth(-104,-109,lon);
    return in>0 ? wood::mix(.14,.02,in) : -1;
}

/// Tree::age of a plant that has a storey (WoodKind): grown 0..1 below the trees, 2 lower on the floor. Forest.h reads it back: storeyOf(), and grown is what is left.
inline double aged(int storey, double grown) { return (storey>1 ? -4 : -2)+std::clamp(grown,0.,.999); }
inline int storeyOf(float age) { return age<-2.5f ? 2 : age<-.999f ? 1 : 0; }

/// One tree, laid out for the video card. Metres from the middle of its tile, body axes.
struct Tree {
    float x=0, y=0, z=0;        // foot
    float a=0;                  // its number; also the source of its turn, tint and variant
    float age=1;                // 0 young .. 1 old; below 0 an undergrowth sapling, -1 and lower see aged()
    float kind=0;               // kindOf(), and how the ground rises there: fallOf()
    float keep=1;               // density of the wood at its foot
    float model=0;              // left to whoever draws
};
static_assert(sizeof(Tree)==32);
/// The slope at a foot goes with the kind: rises along the two axes of flat(), up to 1.5 either way, in steps of 1/170; 0: nobody has measured it, the tree stands as on level ground.
inline int fallCode(double e, double f) { const auto n=[](double v) { return int(std::lround(std::clamp(v,-1.5,1.5)*170))+255; }; return 1+n(e)+511*n(f); }
inline void fallFrom(int code, double& e, double& f) { if (code<1) { e=f=0; return; } e=((code-1)%511-255)/170.; f=((code-1)/511-255)/170.; }
inline float kindWith(int kind, int code) { return float(kind+64*code); }       // kinds are fewer than 64, and all of it fits a float exactly
inline int kindOf(const Tree& t) { return t.kind<0 ? 0 : int(t.kind)&63; }
inline int fallOf(const Tree& t) { return t.kind<0 ? 0 : int(t.kind)>>6; }
struct Grove {
    Vec middle;                 // metres from the centre of the planet
    std::vector<Tree> trees;
};

/// Tiles of woodLevel() hold about 20 x 20 trees.
inline int woodLevel(double radius, const Wood& w) {
    return std::clamp(int(std::lround(std::log2(radius*kPi/2/(w.crownM*20)))),2,24);
}
/// Farther than single trees are drawn, tiles of these two levels hold stands: a stand is one card for a piece of the wood, some 6 or 12 crowns wide.
inline constexpr int kStandNear=3, kStandFar=4;             // levels above woodLevel()
inline constexpr double kStandGap=4;                        // crowns between the stands of the nearer level, twice as many on the farther
inline bool standLevel(int level, int wood) { return level==wood-kStandNear || level==wood-kStandFar; }
inline bool needled(std::string_view model) { return model=="spruce" || model=="pine"; }
/// Half of the trees stay to stand for all of them far away.
inline bool woodStays(float a) { const float k=a*331.7f; return k-std::floor(k)<.5f; }

/// Glades (Wood::glade) with a ragged edge: 0 in the open, 1 among the trees.
namespace wood { inline double gladed(const Wood& w, Vec d, double R) { const double far=faunaFar(d,R)/w.glade; return far<1.3 ? smooth(.75,1.25,far+.5*(soft(d*(R/9),w.seed+640)-.5)) : 1; } }
/// Open land is never empty where something can live: how much of it grows on a place without a wood. Not on ice, dunes, cliffs or under water; fuller in
/// hollows, where rain gathers, and in patches from two hundred metres to a few, so that it has neither an edge nor a pattern. fall: metres down in a metre;
/// low: how far the place lies under the land round it, metres.
inline double sparse(const Wood& w, const Cover& c, Vec d, double R, double fall, double low) {
    const double ground=std::clamp((c.soil+c.grass+.45*c.sand+.35*c.rock)/255.,0.,1.)*wood::smooth(.35,.08,std::max(c.snow,c.ice)/255.)*wood::smooth(120,40,c.wet)*wood::smooth(200,60,c.lava)*wood::smooth(.95,.45,fall);
    if (ground<=0) return 0;
    const double wide=wood::soft(d*(R/210),w.seed+7300), mid=wood::soft(d*(R/47),w.seed+7301), near=wood::soft(d*(R/11),w.seed+7302);
    return w.scrub*ground*(.22+.78*wood::smooth(.30,.72,.45*wide+.35*mid+.20*near+std::clamp(low*.06,-.15,.25)+.15*c.grass/255.));
}
/// The same for every knot of a tile that Surface::fill() made with n steps.
inline std::vector<double> sparse(const Wood& w, const Tile& tile, double R, int n, const std::vector<double>& high, const std::vector<Cover>& cover) {
    const int row=n+3; const double knot=tile.side(R)/n; const int reach=std::max(1,int(std::lround(18/knot))); std::vector<double> thin(high.size());
    for (int j=0;j<row;++j) for (int i=0;i<row;++i) {
        const auto h=[&](int a, int b) { return high[std::size_t(std::clamp(b,0,row-1)*row+std::clamp(a,0,row-1))]; };
        const double fall=std::hypot(h(i+1,j)-h(i-1,j),h(i,j+1)-h(i,j-1))/(2*knot), round=reach>4 ? h(i,j) : (h(i-reach,j)+h(i+reach,j)+h(i,j-reach)+h(i,j+reach))/4;
        thin[std::size_t(j*row+i)]=sparse(w,cover[std::size_t(j*row+i)],tile.at(double(i-1)/n,double(j-1)/n),R,fall,round-h(i,j));
    }
    return thin;
}
/// What covers the floor of a wood has tiles of its own, about fifty metres wide: it is asked for near the eye alone. Always below the tiles of trees.
inline int floorLevel(double radius, const Wood& w) { return std::clamp(std::max(int(std::lround(std::log2(radius*kPi/2/48))),woodLevel(radius,w)+1),3,26); }
inline constexpr double kFloorGap=1.05;            // metres between places there
inline constexpr double kSparseStand=.30;           // density of a stand (stands()) that stands for them
inline constexpr double kLone=.10;                 // of the places for grown trees, on open land where it is fullest

/// Nothing stands in the trunk of a giant: what would, goes, of two giants the one with the larger number.
inline void clear(const Wood& w, Grove& g) {
    struct Trunk { float x, y, z, r, a; }; std::vector<Trunk> all; const auto great=[&](const Tree& t) { return t.age>=0 && w.kinds[std::size_t(kindOf(t))].great>0; };
    for (const auto& t:g.trees) if (great(t)) { const auto& k=w.kinds[std::size_t(kindOf(t))]; all.push_back({t.x,t.y,t.z,float(k.metres*.036*std::max(k.wide,1.)),t.a}); }
    if (!all.empty()) std::erase_if(g.trees,[&](const Tree& t) { const bool giant=great(t); for (const auto& q:all) { const float x=t.x-q.x, y=t.y-q.y, z=t.z-q.z, r=giant ? q.r*2 : q.r; if (x*x+y*y+z*z<r*r && !(giant && t.a<=q.a)) return true; } return false; });
}
/// The trees whose places lie on a tile. `close`: with undergrowth, the thinned half and exact feet; else what is seen from afar. A tile of
/// floorLevel() holds the plants of the floor and nothing else.
inline Vec flat(Vec up);
inline Grove plant(const Surface& ground, const Tile& tile, const Wood& w, bool close) {
    using namespace wood;
    constexpr int n=32, row=n+3;
    const double R=ground.radius(), side=tile.side(R);
    std::vector<double> high(std::size_t(row*row)); std::vector<Cover> cover(high.size());
    ground.fill(tile,n,high.data(),cover.data());
    Grove out; out.middle=tile.at(.5,.5)*(R+high[std::size_t((n/2+1)*row+n/2+1)]);
    for (const auto& t:w.alone) {
        double a, b; if (faceOf(t.at,a,b)!=tile.face) continue; const double s=std::ldexp(1.0,tile.level), u=(a+1)/2*s-tile.x, v=(b+1)/2*s-tile.y; if (u<0 || u>=1 || v<0 || v>=1) continue;
        const Vec foot=t.at*(R+ground.height(t.at,std::max(side/n/8,.05)))-out.middle, x=flat(t.at), z=cross(t.at,x); const double off=std::clamp(t.high*.1,.8,4.); const auto rise=[&](Vec v) { return (ground.height(normalize(t.at+v*(off/R)),std::max(side/n/8,.05))-ground.height(normalize(t.at-v*(off/R)),std::max(side/n/8,.05)))/(2*off); };
        out.trees.push_back({float(foot.x),float(foot.y),float(foot.z),.41157f,float(t.wide/10),kindWith(t.kind,fallCode(rise(x),rise(z))),float(10+t.high),0});      // its size in metres, as a tree of a town has it (Forest.h, kStreet)
    }
    const bool meadow=w.lush>=.3 && close && tile.level>=floorLevel(R,w);       // its floor covers open grass as well
    if (std::none_of(cover.begin(),cover.end(),[&](const Cover& c) { return c.trees>0 || (meadow && c.grass>0) || w.scrub>0; })) return out;
    const auto at=[&](double u, double v, auto&& get) {
        const double x=u*n+1, y=v*n+1; const int i=std::min(int(x),n+1), j=std::min(int(y),n+1); const double fx=x-i, fy=y-j;
        const auto q=[&](int a, int b) { return double(get(std::size_t((j+b)*row+i+a))); };
        return mix(mix(q(0,0),q(1,0),fx),mix(q(0,1),q(1,1),fx),fy);
    };
    // The plants of open land, at every knot.
    const std::vector<double> thin=w.scrub>0 ? sparse(w,tile,R,n,high,cover) : std::vector<double>{};
    const Climate corner[4]={ground.climate(tile.at(0,0)),ground.climate(tile.at(1,0)),ground.climate(tile.at(0,1)),ground.climate(tile.at(1,1))};
    std::vector<double> shares(w.kinds.size()); const bool great=w.giant(tile.at(.5,.5))>0;
    // Places fill their cells evenly, edge to edge: the lattice leaves no rows and no beat behind it.
    struct Place { double u, v; float a; std::uint32_t h; };
    struct Stand { Place p; Vec d; double keep, h; int fall=0; }; std::vector<Stand> stand;
    const bool floor=close && tile.level>=floorLevel(R,w); const bool storeys=std::any_of(w.kinds.begin(),w.kinds.end(),[](const WoodKind& k) { return k.storey>0; });
    if (floor && std::none_of(w.kinds.begin(),w.kinds.end(),[](const WoodKind& k) { return k.storey>1; })) return out;
    // The grown trees; what grows between them; what covers the floor, on tiles of its own; and more trees: conifers and those of the hot wet woods stand closer than others.
    for (const int round:floor ? std::vector<int>{2} : close ? std::vector<int>{0,1,3} : std::vector<int>{0}) {
        const auto scale=[&](double gap) { return std::ldexp(double(std::max<std::int64_t>(1,std::llround(R*kPi/2/gap))),-tile.level); };      // cells of a lattice across the tile
        const double gap=round==2 ? kFloorGap : round==1 && storeys ? std::clamp(w.crownM*.30,3.2,6.5) : w.crownM*(round==1 ? .40 : round==3 ? .55 : .98);
        const double lo=scale(gap), first=scale(w.crownM*.98);
        const auto lattice=[&](int k, double lo, std::int64_t i, std::int64_t j) {
            const std::uint32_t h=hash(w.seed+211+k*40+tile.face,int(i),int(j),0), g=hash(w.seed+7919+k,int(h),int(i),int(j));
            return Place{(double(i)+double(h&65535)/65536)/lo-tile.x,(double(j)+double(h>>16)/65536)/lo-tile.y,float(g>>8)/16777216.f,g};
        };
        const auto place=[&](std::int64_t i, std::int64_t j) { return lattice(round,lo,i,j); };
        stand.clear();
        for (auto j=std::int64_t(std::floor(tile.y*lo));double(j)<(tile.y+1)*lo;++j) for (auto i=std::int64_t(std::floor(tile.x*lo));double(i)<(tile.x+1)*lo;++i) {
            const Place p=place(i,j);
            if (p.u<0 || p.u>=1 || p.v<0 || p.v>=1 || (!close && !woodStays(p.a)) || (round==3 && woodStays(p.a))) continue;      // the third goes with the half that leaves
            double keep=at(p.u,p.v,[&](std::size_t k) { return cover[k].trees; })/255;
            if (meadow) keep=std::max(keep,at(p.u,p.v,[&](std::size_t k) { return cover[k].grass; })/255);
            else if (w.glade>0 && keep>0) keep*=gladed(w,tile.at(p.u,p.v),R);
            if (round==2) {      // carpets of it and bare earth between them; it asks for a wood, not for how dense that is, and thins out where the wood ends
                const Vec q=tile.at(p.u,p.v)*R; const double thick=smooth(.28,.60,.7*soft(q*(1/9.0),w.seed+5400)+.3*soft(q*(1/2.6),w.seed+5401)); keep=smooth(.02,.45,keep)*(w.lush+(1-w.lush)*thick)*(meadow ? .6 : 1);       // with grass between the clumps of a meadow, which are large
            }
            const bool wild=keep<.12 && !thin.empty();                     // no wood here: what grows on open land; its trees stand alone, far from one another
            if (wild) keep=std::max(keep,at(p.u,p.v,[&](std::size_t k) { return thin[k]; })*(round==0 ? kLone*(w.glade>0 ? gladed(w,tile.at(p.u,p.v),R) : 1) : round==1 ? .55 : round==2 ? .60 : 0));
            if (double(p.a)>=keep) continue;
            if (round==1) {                                                 // thickets with ways between them, not a sowing
                const double thick=smooth(.36,.62,soft(tile.at(p.u,p.v)*(R/(w.crownM*2.3)),w.seed+5200));
                if (!wild && p.a>=keep*(storeys ? .30+.70*thick : .12+.88*thick)) continue;
            }
            bool room=true;                                                 // two trunks never share a root; the older number stands
            const double least=(round==3 ? .38 : .22)/lo;
            for (int k=0;k<9 && room;++k) if (k!=4) {
                const Place q=place(i+k%3-1,j+k/3-1);
                room=q.a>p.a || (q.u-p.u)*(q.u-p.u)+(q.v-p.v)*(q.v-p.v)>least*least;
            }
            if (round==3) for (int k=0;k<9 && room;++k) {                   // nor with a grown tree of the first lattice
                const Place q=lattice(0,first,std::int64_t(std::floor((tile.x+p.u)*first))+k%3-1,std::int64_t(std::floor((tile.y+p.v)*first))+k/3-1);
                room=q.a>=keep || (q.u-p.u)*(q.u-p.u)+(q.v-p.v)*(q.v-p.v)>.05/(first*first);
            }
            if (room) stand.push_back({p,tile.at(p.u,p.v),keep,0});
        }
        // Their exact heights are most of the work: eight at once cost as much as one.
        const double step=close ? std::max(side/n/8,.05) : side/n;
        if (close) for (std::size_t i=0;i<stand.size();i+=8) {
            const std::size_t m=std::min<std::size_t>(8,stand.size()-i); std::array<Vec,8> d; std::array<double,8> h;
            for (std::size_t l=0;l<8;++l) d[l]=stand[i+std::min(l,m-1)].d;
            ground.heights(d,step,h); for (std::size_t l=0;l<m;++l) stand[i+l].h=h[l];
        }
        else for (auto& s:stand) s.h=at(s.p.u,s.p.v,[&](std::size_t k) { return high[k]; });
        // How the ground falls away there, for the foot and its roots: round a grown tree from three places as far off as its roots reach, else from the cells.
        if (close && !floor && round!=1) {
            const double off=std::clamp(w.crownM*.2,.8,3.); std::array<Vec,8> d; std::array<double,8> h; std::vector<double> all(stand.size()*3);
            const auto spot=[&](std::size_t i) { const auto& s=stand[i/3]; const Vec x=flat(s.d), z=cross(s.d,x); const double a=double(i%3)*kPi*2/3; return normalize(s.d+(x*std::cos(a)+z*std::sin(a))*(off/R)); };
            for (std::size_t i=0;i<all.size();i+=8) { const std::size_t m=std::min<std::size_t>(8,all.size()-i); for (std::size_t l=0;l<8;++l) d[l]=spot(i+std::min(l,m-1)); ground.heights(d,step,h); std::copy_n(h.begin(),m,all.begin()+std::ptrdiff_t(i)); }
            for (std::size_t i=0;i<stand.size();++i) { const double* q=&all[i*3]; stand[i].fall=fallCode((q[0]-.5*(q[1]+q[2]))*2/(3*off),(q[1]-q[2])*std::sqrt(.75)*2/(3*off)); stand[i].h-=std::clamp(stand[i].h-(q[0]+q[1]+q[2])/3,0.,.6); }      // on a hump it stands a little deeper: its edge has no ground under it
        } else for (auto& s:stand) {
            const double e=.5/n, u=s.p.u, v=s.p.v; const auto height=[&](double u, double v) { return at(std::max(u,-.9/n),std::max(v,-.9/n),[&](std::size_t k) { return high[k]; }); };
            const Vec a=tile.at(u+e,v)-tile.at(u-e,v), b=tile.at(u,v+e)-tile.at(u,v-e), x=flat(s.d), z=cross(s.d,x);
            const double ha=(height(u+e,v)-height(u-e,v))/R, hb=(height(u,v+e)-height(u,v-e))/R, ax=dot(a,x), az=dot(a,z), bx=dot(b,x), bz=dot(b,z), det=ax*bz-az*bx;
            s.fall=fallCode((ha*bz-hb*az)/det,(hb*ax-ha*bx)/det);
        }
        for (const auto& [p,d,keep,h,fall]:stand) {
            if (h<ground.water(d,step)+kAshore) continue;                    // coarse cells reach over a shore
            const Vec foot=d*(R+h)-out.middle, wide=d*(R/w.crownM);
            const double r=double(p.h&255)/255, own=double(hash(w.seed+5,int(p.h),1,2)>>8)/16777216;
            const auto blend=[&](double Climate::* m) { return mix(mix(corner[0].*m,corner[1].*m,p.u),mix(corner[2].*m,corner[3].*m,p.u),p.v); };
            const Climate here{blend(&Climate::warmC),blend(&Climate::trees),blend(&Climate::broad),blend(&Climate::yearC),blend(&Climate::coldC)};
            int kind=0; double sum=0;                                       // kinds keep to patches of their own
            for (std::size_t k=0;k<shares.size();++k) {
                const auto& q=w.kinds[k]; double s=w.share(q,here);
                if (storeys && q.storey!=(round==3 ? 0 : round)) s*=round==1 && !q.storey && !q.bush ? .12 : 0;      // a few young trees among the shrubs
                if (s>0) s*=q.storey ? .1+2*smooth(.40,.70,soft(tile.at(p.u,p.v)*(R/(q.storey>1 ? 5. : 14.)),w.seed+3000+int(k)*11+round*7)) : q.bush ? (round==1 ? 3 : 1) : k ? 3*smooth(.45,.75,soft(wide*(1/17.0),w.seed+3000+int(k)*11+(round==1 ? 7 : 0)))+.12 : 1;
                sum+=shares[k]=s;
            }
            if (sum<=0) continue;
            for (double left=own*sum;kind+1<int(shares.size()) && left>=shares[std::size_t(kind)];++kind) left-=shares[std::size_t(kind)];
            bool giant=false;                                               // a tree that stays however far one is, so its giant is seen from everywhere
            if (great && round==0 && keep>=.12 && woodStays(p.a)) { double left=double(hash(w.seed+9,int(p.h),5,3)>>8)/16777216; for (std::size_t k=0;k<w.kinds.size() && !giant;++k) if (w.kinds[k].great>0) { left-=w.groves(w.kinds[k],d,R,h,here); if ((giant=left<0)) kind=int(k); } }
            const bool bush=w.kinds[std::size_t(kind)].bush;
            if (round==3 && !needled(w.kinds[std::size_t(kind)].model) && w.kinds[std::size_t(kind)].open>=0) continue;
            const double age=giant ? .62+.38*r : w.kinds[std::size_t(kind)].storey ? aged(w.kinds[std::size_t(kind)].storey,.15*r+.85*double(hash(w.seed+6,int(p.h),3,1)>>8)/16777216) : round==1 ? (bush ? -.24 : -.42)+(bush ? .23 : .3)*r : std::clamp(soft(wide*(1/9.0),w.seed+7000)*1.1-.25+(r-.35)*.9+.35*smooth(.45,.1,keep),0.0,1.0);      // a tree alone has had time and light
            out.trees.push_back({float(foot.x),float(foot.y),float(foot.z),p.a,float(age),kindWith(kind,fall),giant ? 1.f : float(keep),0});
        }
    }
    if (great) clear(w,out);
    return out;
}

/// The stands of a tile of standLevel(), as trees: age: how the ground falls away along the two axes of flat(), packed; kind: the commonest
/// one; keep: the density there; model: the second kind and its share, left for whoever draws; a: its number.
/// flat(): the level axes a stand and its shader agree on.
inline Vec flat(Vec up) { return normalize(std::fabs(up.y)<.99 ? Vec{up.z,0,-up.x} : Vec{1,0,0}); }
inline Grove stands(const Surface& ground, const Tile& tile, const Wood& w, int wood) {
    using namespace wood;
    constexpr int n=40, row=n+3;
    const double R=ground.radius(); const bool far=tile.level==wood-kStandFar;
    std::vector<double> high(std::size_t(row*row)); std::vector<Cover> cover(high.size()); ground.fill(tile,n,high.data(),cover.data());
    Grove out; out.middle=tile.at(.5,.5)*(R+high[std::size_t((n/2+1)*row+n/2+1)]);
    const double gap=w.crownM*kStandGap*(far ? 2 : 1); const auto cells=std::max<std::int64_t>(1,std::llround(R*kPi/2/gap)); const double lo=std::ldexp(double(cells),-tile.level);
    const Climate corner[4]={ground.climate(tile.at(0,0)),ground.climate(tile.at(1,0)),ground.climate(tile.at(0,1)),ground.climate(tile.at(1,1))};
    const auto at=[&](double u, double v, auto&& get) {
        const double x=std::clamp(u*n+1,0.,double(n+1)), y=std::clamp(v*n+1,0.,double(n+1)); const int i=int(x), j=int(y); const double fx=x-i, fy=y-j; const auto q=[&](int a, int b) { return double(get(std::size_t((j+b)*row+i+a))); };
        return mix(mix(q(0,0),q(1,0),fx),mix(q(0,1),q(1,1),fx),fy);
    };
    const auto height=[&](double u, double v) { return at(u,v,[&](std::size_t k) { return high[k]; }); };
    const double side=tile.side(R), step=std::min(gap/side,.9/n);
    const std::vector<double> thin=w.scrub>0 ? sparse(w,tile,R,n,high,cover) : std::vector<double>{}; const bool great=w.giant(tile.at(.5,.5))>0;
    for (auto j=std::int64_t(std::floor(tile.y*lo));double(j)<(tile.y+1)*lo;++j) for (auto i=std::int64_t(std::floor(tile.x*lo));double(i)<(tile.x+1)*lo;++i) {
        const std::uint32_t h=hash(w.seed+611+tile.face+(far ? 40 : 0),int(i),int(j),0), g=hash(w.seed+8219,int(h),int(i),int(j));
        const double u=(double(i)+double(h&65535)/65536)/lo-tile.x, v=(double(j)+double(h>>16)/65536)/lo-tile.y; if (u<0 || u>=1 || v<0 || v>=1) continue;
        const Vec d=tile.at(u,v), up=d; double keep=at(u,v,[&](std::size_t k) { return cover[k].trees; })/255; if (w.glade>0 && keep>0) keep*=wood::gladed(w,d,R);
        // The lone trees of open land: a few stands with several trees in place of many with hardly one.
        if (keep<.12) { if (thin.empty()) continue; const double lone=at(u,v,[&](std::size_t k) { return thin[k]; })*kLone*(w.glade>0 ? wood::gladed(w,d,R) : 1); if (double(hash(w.seed+8221,int(g),1,0)>>8)/16777216>=lone/kSparseStand) continue; keep=kSparseStand; }

         const double top=height(u,v); if (top<ground.water(d,side/n)+kAshore) continue;
        // The fall of the ground, from differences along the tile's own axes.
        const Vec a=tile.at(u+step,v)-tile.at(u-step,v), b=tile.at(u,v+step)-tile.at(u,v-step), x=flat(up), z=cross(up,x);
        const double ha=(height(u+step,v)-height(u-step,v))/R, hb=(height(u,v+step)-height(u,v-step))/R, ax=dot(a,x), az=dot(a,z), bx=dot(b,x), bz=dot(b,z), det=ax*bz-az*bx;
        const double gx=std::clamp((ha*bz-hb*az)/det,-1.45,1.45), gz=std::clamp((hb*ax-ha*bx)/det,-1.45,1.45);
        const auto blend=[&](double Climate::* m) { return mix(mix(corner[0].*m,corner[1].*m,u),mix(corner[2].*m,corner[3].*m,u),v); };
        const Climate here{blend(&Climate::warmC),blend(&Climate::trees),blend(&Climate::broad),blend(&Climate::yearC),blend(&Climate::coldC)}; const Vec wide=d*(R/w.crownM);
        double best=0, next=0; int one=-1, two=-1;
        for (std::size_t k=0;k<w.kinds.size();++k) { const auto& q=w.kinds[k]; if (q.bush || q.storey>0) continue; double s=w.share(q,here); if (s>0 && k) s*=3*smooth(.45,.75,soft(wide*(1/17.0),w.seed+3000+int(k)*11))+.12; if (s>best) { next=best; two=one; best=s; one=int(k); } else if (s>next) { next=s; two=int(k); } }
        if (one<0) continue;
        // In a grove the second kind are its giants, as many as stand there: only half of the trees may be some.
        if (great) for (std::size_t k=0;k<w.kinds.size();++k) if (const double s=.5*w.groves(w.kinds[k],d,R,top,here);s>.02) { two=int(k); next=s; best=1-s; }
        const Vec foot=d*(R+top)-out.middle; const float share=float(next/(best+next));
        out.trees.push_back({float(foot.x),float(foot.y),float(foot.z),float(g>>8)/16777216.f,float(std::lround((gx/3+.5)*4095)+4096*std::lround((gz/3+.5)*4095)),float(one),float(keep),two<0 ? 0.f : float(two)+std::min(share,.49f)});
    }
    return out;
}

/// The trees of a tile as bytes, from a worker to whoever draws: three doubles of the middle, then every Tree. Nothing where none stand.
inline void growWood(const Surface& ground, const Tile& tile, std::vector<std::uint8_t>& out) {
    const Wood* w=ground.wood(); if (!w) return;
    const int own=woodLevel(ground.radius(),*w);
    const Grove g=standLevel(tile.level,own) ? stands(ground,tile,*w,own) : plant(ground,tile,*w,tile.level>=own); if (g.trees.empty()) return;
    const double middle[3]={g.middle.x,g.middle.y,g.middle.z};
    out.resize(sizeof middle+g.trees.size()*sizeof(Tree));
    std::memcpy(out.data(),middle,sizeof middle); std::memcpy(out.data()+sizeof middle,g.trees.data(),g.trees.size()*sizeof(Tree));
}

} // namespace genesis::planet

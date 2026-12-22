#pragma once
// Where trees stand on a planet. No renderer here.
//
// A tree has a place and a number `a` (0..1) that belong to the planet for ever; it stands where a < keep, the density of the
// wood there. A change of climate or season changes the density, never the places, and every distance shows the same trees.
//
//   woodShare()   density of the wood at a point: what a Surface writes into Cover::trees
//   plant()       the trees of one tile; whoever draws them decides which model stands for a kind
#include "Tile.h"
#include <algorithm>
#include <vector>

namespace genesis::planet {

/// The trees of a planet, from `plants.canopy` of globe.json.
struct Wood {
    double heightM=20, crownM=10;       // a grown tree; crown is a diameter and the mean distance between trunks
    double shares[4]={1,0,0,0};         // kinds that grow together; the first is the planet's main one, the last its shrub
    int kinds=1;
    int seed=0;
};

namespace wood {
inline std::uint32_t hash(int s, int x, int y, int z) {
    std::uint32_t h=std::uint32_t(s)*0x9E3779B1u;
    h=(h^std::uint32_t(x))*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13;
    h=(h^std::uint32_t(z))*0x27D4EB2Fu; h^=h>>16; h*=0x165667B1u; return h^h>>11;
}
inline double smooth(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.0,1.0); return x*x*(3-2*x); }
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

/// What woodShare() asks about a point.
struct WoodSite {
    double map=0;               // share of trees the map gives for the whole neighbourhood, 0..1
    double aboveSeaM=1e9;       // 1e9 on a dry planet
    double steep=0;             // rise over run
    double moist=0;             // -0.1 on a ridge .. 0.3 in a hollow or by a river
    double warmC=20;            // warmest month at this height
};

/// Density of the wood, 0..1: groves and clearings of four sizes, hollows, bare cliffs, shores and the line of trees.
/// `step`: metres between the points asked for; groves smaller than that melt into their mean.
inline double woodShare(Vec d, double radius, const Wood& w, const WoodSite& s, double step) {
    if (s.map<=.02 || s.aboveSeaM<=3) return 0;
    const double wave[4]={435,109,27,6.8}, size[4]={.35,.50,.50,.38};       // in crowns
    double grove=0, lost=0;
    for (int i=0;i<4;++i) {
        const double lam=wave[i]*w.crownM, seen=wood::smooth(2,4.5,lam/std::max(step,1e-9));
        if (seen>0) grove+=size[i]*seen*(wood::soft(d*(radius/lam)+Vec{.37*i,.71*i,.13*i},w.seed+77+i)*2-1)*1.25;
        lost+=size[i]*(1-seen)*.35;
    }
    const double e=.16+lost;
    double keep=wood::smooth(-e,e,grove+(s.map-.42)*1.25+s.moist)*wood::mix(.5,1,s.map)*(1-wood::smooth(.55,1,s.steep))+.03*s.map;
    keep*=wood::smooth(5,9,s.warmC+grove*2.5);                              // frayed by wind and snow, not a level line
    return std::clamp(keep*wood::smooth(3,8,s.aboveSeaM),0.0,1.0);
}

/// One tree, laid out for the video card. Metres from the middle of its tile, body axes.
struct Tree {
    float x=0, y=0, z=0;        // foot
    float a=0;                  // its number; also the source of its turn, tint and variant
    float age=1;                // 0 young .. 1 old; below 0 an undergrowth sapling
    float kind=0;
    float keep=1;               // density of the wood at its foot
    float model=0;              // left to whoever draws
};
struct Grove {
    Vec middle;                 // metres from the centre of the planet
    std::vector<Tree> trees;
};

/// Tiles of woodLevel() hold about 20 x 20 trees.
inline int woodLevel(double radius, const Wood& w) {
    return std::clamp(int(std::lround(std::log2(radius*kPi/2/(w.crownM*20)))),2,24);
}
/// Half of the trees stay to stand for all of them far away.
inline bool woodStays(float a) { const float k=a*331.7f; return k-std::floor(k)<.5f; }

/// The trees whose places lie on a tile. `close`: with undergrowth, the thinned half and exact feet; else what is seen from afar.
inline Grove plant(const Surface& ground, const Tile& tile, const Wood& w, bool close) {
    using namespace wood;
    constexpr int n=32, row=n+3;
    const double R=ground.radius(), side=tile.side(R);
    std::vector<double> high(std::size_t(row*row)); std::vector<Cover> cover(high.size());
    ground.fill(tile,n,high.data(),cover.data());
    Grove out; out.middle=tile.at(.5,.5)*(R+high[std::size_t((n/2+1)*row+n/2+1)]);
    if (std::none_of(cover.begin(),cover.end(),[](const Cover& c) { return c.trees>0; })) return out;
    const auto at=[&](double u, double v, auto&& get) {
        const double x=u*n+1, y=v*n+1; const int i=std::min(int(x),n+1), j=std::min(int(y),n+1); const double fx=x-i, fy=y-j;
        const auto q=[&](int a, int b) { return double(get(std::size_t((j+b)*row+i+a))); };
        return mix(mix(q(0,0),q(1,0),fx),mix(q(0,1),q(1,1),fx),fy);
    };
    // Places fill their cells evenly, edge to edge: the lattice leaves no rows and no beat behind it.
    struct Place { double u, v; float a; std::uint32_t h; };
    for (int round=0;round<(close ? 2 : 1);++round) {                      // the second: what grows between the grown trees
        const double gap=w.crownM*(round ? .55 : .98);
        const std::int64_t cells=std::max<std::int64_t>(1,std::llround(R*kPi/2/gap));
        const double lo=std::ldexp(double(cells),-tile.level);
        const auto place=[&](std::int64_t i, std::int64_t j) {
            const std::uint32_t h=hash(w.seed+211+round*40+tile.face,int(i),int(j),0), g=hash(w.seed+7919+round,int(h),int(i),int(j));
            return Place{(double(i)+double(h&65535)/65536)/lo-tile.x,(double(j)+double(h>>16)/65536)/lo-tile.y,float(g>>8)/16777216.f,g};
        };
        for (auto j=std::int64_t(std::floor(tile.y*lo));double(j)<(tile.y+1)*lo;++j) for (auto i=std::int64_t(std::floor(tile.x*lo));double(i)<(tile.x+1)*lo;++i) {
            const Place p=place(i,j);
            if (p.u<0 || p.u>=1 || p.v<0 || p.v>=1 || (!close && !woodStays(p.a))) continue;
            const double keep=at(p.u,p.v,[&](std::size_t k) { return cover[k].trees; })/255;
            if (double(p.a)>=keep) continue;
            bool room=true;                                                 // two trunks never share a root; the older number stands
            const double least=.22/lo;
            for (int k=0;k<9 && room;++k) if (k!=4) {
                const Place q=place(i+k%3-1,j+k/3-1);
                room=q.a>p.a || (q.u-p.u)*(q.u-p.u)+(q.v-p.v)*(q.v-p.v)>least*least;
            }
            if (!room) continue;
            const Vec d=tile.at(p.u,p.v);
            const double h=close ? ground.height(d,std::max(side/n/8,.05)) : at(p.u,p.v,[&](std::size_t k) { return high[k]; });
            const Vec foot=d*(R+h)-out.middle, wide=d*(R/w.crownM);
            const double r=double(p.h&255)/255, own=double(hash(w.seed+5,int(p.h),1,2)>>8)/16777216;
            const double patch=soft(wide*(1/17.0),w.seed+3000+round*7);
            int kind=0; double sum=0;                                       // kinds keep to patches of their own
            for (int k=1;k<w.kinds;++k) {
                sum+=k==1 && w.kinds>2 ? w.shares[k]*(3*smooth(.45,.75,patch)+.12) : w.shares[k]*(round ? 3 : 1);
                if (own<sum) { kind=k; break; }
            }
            const bool bush=w.kinds>1 && kind==w.kinds-1;
            const double age=round ? (bush ? -.32 : -.42)+.3*r : std::clamp(soft(wide*(1/9.0),w.seed+7000)*1.1-.25+(r-.35)*.9,0.0,1.0);
            out.trees.push_back({float(foot.x),float(foot.y),float(foot.z),p.a,float(age),float(kind),float(keep),0});
        }
    }
    return out;
}

} // namespace genesis::planet

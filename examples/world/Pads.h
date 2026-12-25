#pragma once
// Where floating plants lie on a tile: the worker's half of PadsLayer.h. No renderer.
//
// They want fresh water that hardly moves and is not deep, warmth, and a planet that has plants at all. Whoever makes such water has nothing to call:
//   Cover::lake   above 127 the point lies at the level of the water (planet/Tile.h)
//   Cover::deep   metres down to the bed; unknown: a metre is taken
//   Cover::flow   128, 128 is still; where the river runs faster than a slow walk nothing holds
//   Cover::wet    255 on a bog: more of what floats free
// The lakes of the Earth are not in its Surface but in its measured heights; Worker.cpp hands them over as `lakes`.
//
// Each of the five ways to live on the water (src/WaterPlants.h) has colonies of its own, by a noise over the metres of the face, so near tiles with single
// plants and wide ones with cells of 9 m (level far()) tell the same story.
#include "../planet/Ground.h"
#include "../planet/VentPlaces.h"
#include "Meadow.h"
#include "../../src/WaterPlants.h"
#include <functional>

namespace genesis::world {
namespace flat=aiverse::genesis::waterplants;

/// One plant, on a far tile a cell of them.
struct Pad {
    float at[3], size;          // from the middle of the tile in the body's axes, metres, at the water; against the usual size of its kind; of a cell: the share of it that is covered
    float turn, deep;           // radians; metres of water under it
    float rank, own;            // 0..1: the last to stay when they thin out with distance; the role and, behind the point, a number of its own
};
struct Pads {
    static constexpr int kSide=32, kPads=kSide*kSide*3, kBlock=4;      // a giant takes a block of kBlock x kBlock places
    static constexpr double kWide=18, kFarWide=kWide*16;             // metres of a tile
    static constexpr double kDeepest=3;                             // no stalk is longer, m
    using Lakes=std::function<bool(planet::Vec, double height, double& level)>;
    static int level(double radius) { return std::clamp(int(std::lround(std::log2(radius*planet::kPi/2/kWide))),4,24); }
    static int far(double radius) { return level(radius)-4; }

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    /// How much each role would like a place, 0..1. x, y: metres along the face.
    static std::array<double,flat::kRoles> claims(double x, double y, int face, double deep, double calm, double warm, double bog) {
        std::array<double,flat::kRoles> v{}; if (deep<=.04 || deep>kDeepest || calm<=0) return v;
        const auto patch=[&](int k, double wide, double from) { const auto s=std::uint32_t(k*7+face*97+401); const double n=.62*Meadow::cloud(x/wide,y/wide,s)+.26*Meadow::cloud(x/wide*3.1,y/wide*3.1,s+1)+.12*Meadow::cloud(x/wide*9,y/wide*9,s+2); return ramp(from,from+.13,n); };
        const auto likes=[&](double a, double b, double c, double d) { return ramp(a,b,deep)*(1-ramp(c,d,deep)); };
        v[0]=likes(.15,.35,1.9,2.6)*ramp(3,7,warm)*calm*patch(0,19,.47);
        v[1]=likes(.4,.7,2.3,3)*ramp(19,23,warm)*calm*patch(1,31,.53);
        v[2]=likes(.06,.18,.9,1.5)*ramp(9,14,warm)*calm*patch(2,23,.54);
        v[3]=likes(.05,.12,1.8,2.6)*ramp(13,18,warm)*calm*calm*patch(3,14,.57-.06*bog);
        v[4]=likes(.03,.08,1.1,1.9)*ramp(3,8,warm)*calm*calm*calm*patch(4,11,.55-.10*bog);
        return v;
    }
    static int best(const std::array<double,flat::kRoles>& v) { return int(std::max_element(v.begin(),v.end())-v.begin()); }

    /// Bytes for Layer::give(): the middle as three doubles, a fourth: 1 on a far tile; then the plants. Nothing at all where none can live.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out, const Lakes& lakes={}) {
        out.clear(); if (s.folded() || !s.wood()) return;
        const double R=s.radius(), side=t.side(R), warm=s.warmth(t.at(.5,.5)); if (warm<3) return;
        if (const auto* g=planet::groundOf(const_cast<planet::Surface*>(&s)); g && g->planet().locked && t.at(.5,.5).x<.02) return;      // the night side
        const bool wide=t.level<level(R);
        // Most tiles have no water at all: a few points tell.
        const auto wet=[&](const planet::Cover& c, planet::Vec d, double h, double& water) { water=h; return c.lake>127 || (lakes && lakes(d,h,water)); };
        if (!wide) { constexpr int n=6, w=n+3; double h[w*w]; planet::Cover c[w*w]; s.fill(t,n,h,c); bool any=false; double l; for (int j=0;j<w && !any;++j) for (int i=0;i<w && !any;++i) any=wet(c[j*w+i],t.at(double(i-1)/n,double(j-1)/n),h[j*w+i],l); if (!any) return; }
        constexpr int N=32, W=N+3; static thread_local std::vector<double> high; static thread_local std::vector<planet::Cover> cover; high.assign(W*W,0); cover.assign(W*W,{}); s.fill(t,N,high.data(),cover.data());
        const planet::Vec middle=t.at(.5,.5)*(R+high[(N/2+1)*W+N/2+1]); std::vector<Pad> all;
        struct Spot { bool on=false; double water=0, deep=0, calm=0, bog=0; };
        const auto look=[&](double u, double v) {
            Spot o; const int i=std::clamp(int(std::lround(u*N)),0,N)+1, k=(std::clamp(int(std::lround(v*N)),0,N)+1)*W+i; const auto& c=cover[std::size_t(k)]; const planet::Vec d=t.at(u,v); double water; if (c.snow>90 || c.ice>90 || !wet(c,d,high[std::size_t(k)],water)) return o;
            o.on=true; o.water=water; o.bog=c.wet>=250 ? 1 : 0; o.calm=1-ramp(.16,.42,std::hypot(c.flow[0]-128.,c.flow[1]-128.)/127); if (c.froth>90) o.calm=0;
            if (c.lake>127) { o.deep=c.deep>-1e8f ? c.deep : 1;
                // Under a steep shore the shallows are narrower than a cell: nobody lives there who would be seen from afar.
                if (wide && c.deep>-1e8f) { float low=c.deep, high=c.deep; for (const int q:{-1,1,-W,W}) if (const float e=cover[std::size_t(k+q)].deep;e>-1e8f) low=std::min(low,e), high=std::max(high,e); if (high-low>5) return Spot{}; } }
            else {      // of a lake of the Earth the outline is known, seldom the bed: near the shore it is taken to be shallow
                o.deep=water-high[std::size_t(k)]; if (o.deep>2.4) { const planet::Vec e=planet::normalize(t.at(u+.01,v)-t.at(u-.01,v)), n=planet::cross(d,e); int dry=0; double l; for (int q=0;q<8;++q) { const double w=q*planet::kPi/4; for (const double r:{9.,20.}) dry+=!lakes(planet::normalize(d+e*(std::cos(w)*r/R)+n*(std::sin(w)*r/R)),-1e4,l); } if (dry) o.deep=std::clamp(2.6-dry*.35,.3,2.4); }
            }
            return o; };
        // Metres along the face, the same for wide and for fine tiles.
        const auto along=[&](double u, double v) { return std::array<double,2>{(t.x+u)*side,(t.y+v)*side}; };
        const auto add=[&](double u, double v, const Spot& p, int role, double size, std::uint32_t g) {
            const planet::Vec d=t.at(u,v)*(R+p.water)-middle; Pad o; o.at[0]=float(d.x); o.at[1]=float(d.y); o.at[2]=float(d.z); o.size=float(size); o.turn=float(Meadow::part(g,0)*2*planet::kPi); o.deep=float(p.deep); o.rank=float((g>>8&65535)/65535.); o.own=float(role+.002+.99*Meadow::part(Meadow::mix(g,19,3),1)); all.push_back(o); };
        for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) {
            const auto h=Meadow::mix(std::uint32_t(std::int64_t(t.x)*kSide+i),std::uint32_t(std::int64_t(t.y)*kSide+j),std::uint32_t(t.face)+(wide ? 211u : 113u)), g=Meadow::mix(h,71,9);
            if (wide) { const double u=(i+.5)/kSide, v=(j+.5)/kSide; const auto p=look(u,v); if (!p.on) continue; const auto [x,y]=along(u,v); const auto c=claims(x,y,t.face,p.deep,p.calm,warm,p.bog); const int k=best(c); if (c[std::size_t(k)]>.12) add(u,v,p,k,c[std::size_t(k)],g); continue; }
            const double bu=(i/kBlock+.5)*kBlock/kSide, bv=(j/kBlock+.5)*kBlock/kSide; const auto b=look(bu,bv);
            if (b.on) { const auto [x,y]=along(bu,bv); const auto c=claims(x,y,t.face,b.deep,b.calm,warm,b.bog); if (best(c)==1 && c[1]>.25) { if (i%kBlock==0 && j%kBlock==0 && Meadow::part(h,2)<.55+.45*c[1]) add(bu+(Meadow::part(h,0)-.5)*.012,bv+(Meadow::part(h,1)-.5)*.012,b,1,.62+.46*Meadow::part(g,3),g); continue; } }
            const double u=(i+.5+(Meadow::part(h,0)-.5)*.9)/kSide, v=(j+.5+(Meadow::part(h,1)-.5)*.9)/kSide; const auto p=look(u,v); if (!p.on) continue;
            const auto [x,y]=along(u,v); auto c=claims(x,y,t.face,p.deep,p.calm,warm,p.bog); c[1]=0; const int k=best(c); const double most=c[std::size_t(k)]; if (most<=.05 || Meadow::part(h,2)>=(k==4 ? 1.4 : k==2 ? .62 : .95)*most) continue;
            add(u,v,p,k,(.62+.62*Meadow::part(g,3))*(.72+.28*most),g);
            // One root sends up many leaves: in the thick of a colony they lie side by side.
            if (k==0) for (int n=0;n<2;++n) { const auto e=Meadow::mix(h,29+std::uint32_t(n),17); if (Meadow::part(e,2)>1.15*most-.25) continue; const double w=(n+Meadow::part(e,0))*planet::kPi, r=(.24+.14*Meadow::part(e,1))/side; add(u+std::cos(w)*r,v+std::sin(w)*r,p,0,(.45+.62*Meadow::part(e,3))*(.72+.28*most),Meadow::mix(e,3,1)); }
        }
        if (all.empty()) return;
        const double head[4]{middle.x,middle.y,middle.z,wide ? 1. : 0.}; out.resize(sizeof head+all.size()*sizeof(Pad)); std::memcpy(out.data(),head,sizeof head); std::memcpy(out.data()+sizeof head,all.data(),all.size()*sizeof(Pad));
    }
};

} // namespace genesis::world

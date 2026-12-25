#pragma once
// The pyramids of Giza with the Sphinx and the tombs beside them, and the Great Wall at Badaling and Mutianyu: docs/stoneworks.md. No renderer.
//
//   The tables      StoneworksGiza.inc, StoneworksWall.inc, by tools/places/stones/tables.py: outlines and lines of the open map, smoothed heights of the land
//   GizaPatch,      the ground is laid to the stones: the open heights hold half a pyramid each and know nothing of a wall. Sand drifts against the
//   WallPatch       pyramids, earth against the foot of the wall, and no tree stands on it
//   grow()          the masonry of one tile of the ground, the finer the smaller the tile: courses and blocks of the pyramids, steps, merlons and towers of the
//                   wall, counted from numbers. Whatever has its middle in a tile belongs to it, so the pieces of a level never lie twice
//
// Metres east and north of the middle of an area as Patch::flat() has them, z over the sea.
#include "Patches.h"
#include <cstring>
#include <functional>

namespace genesis::planet::stones {

namespace table {
#include "StoneworksGiza.inc"
#include "StoneworksWall.inc"
}

// ---- numbers by chance, the same everywhere
inline std::uint32_t mix(std::uint32_t a, std::uint32_t b, std::uint32_t c=0) { std::uint32_t h=a*0x9E3779B1u^(b+77u)*0x85EBCA77u^(c+13u)*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^h>>15; }
inline double dice(std::uint32_t a, std::uint32_t b=0, std::uint32_t c=0) { return double(mix(a,b,c)>>8)/16777216; }
inline double ease(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }

struct Area { double lat, lon, reach; };
inline constexpr Area kAreas[]{{29.9761,31.1308,1250},{40.36,116.013,11500},{40.44,116.565,9900}};      // Giza, Badaling, Mutianyu with Jiankou
inline constexpr double kMetre=6371000*kPi/180;
inline Vec over(const Area& a, double x, double y) { return direction(a.lat+y/kMetre,a.lon+x/(kMetre*std::cos(a.lat*kPi/180))); }
inline void flat(const Area& a, Vec d, double& x, double& y) { double o=longitude(d)-a.lon; o-=360*std::round(o/360); x=o*kMetre*std::cos(a.lat*kPi/180); y=(latitude(d)-a.lat)*kMetre; }

/// Levels of the ground whose tiles carry masonry: 1.2 km down to 38 m on the Earth.
inline constexpr int kCoarse=13, kFine=18;
/// Whether a tile can hold any.
inline bool near(const Tile& t, double radius) { const Vec m=normalize(t.at(.5,.5)); for (const auto& a:kAreas) if (length(m-direction(a.lat,a.lon))*radius<a.reach+t.side(radius)*.75) return true; return false; }

// ---- Giza

/// Heights of the 203 courses of the Great Pyramid that stand, centimetres: Goyon's measures.
inline constexpr float kKhufu[]{148.8f,124.7f,122.4f,111.8f,102.1f,96.5f,99.6f,96,92.5f,91.4f,85.6f,75.4f,75.7f,74.7f,74.4f,73.4f,71.1f,79,96.8f,59.7f,60.5f,87.6f,83.8f,82.3f,82,78.2f,75.4f,74.2f,71.4f,71.6f,70.6f,66.8f,66.8f,66.5f,126.5f,104.4f,97,92.2f,86.1f,81,78.5f,71.1f,84.6f,104.4f,96.3f,69.3f,90.4f,90.2f,79.2f,71.1f,67.6f,66.8f,65,65.3f,64.3f,63,57.2f,72.6f,72.9f,71.4f,66.5f,62,66,65,66.5f,60.2f,88.9f,77.7f,82.3f,70.6f,73.2f,65.5f,64.3f,77.2f,73.7f,59.9f,64.8f,60.2f,58.7f,61.2f,58.9f,59.2f,57.4f,70.6f,58.2f,66.8f,55.6f,58.7f,57.7f,97.8f,87.1f,84.1f,74.7f,66.3f,65,58.4f,66,95.3f,97.3f,90.4f,
    85.1f,69.6f,74.4f,66.8f,67.1f,63.5f,63,74.4f,67.6f,58.9f,58.2f,61.2f,58.9f,58.4f,56.1f,68.8f,56.9f,90.4f,80.8f,75.7f,73.9f,66,67.1f,61.7f,63,58.4f,57.4f,57.9f,56.1f,67.6f,63.2f,58.9f,54.6f,57.9f,53.8f,60.2f,56.6f,65.3f,64.8f,55.1f,53.3f,58.7f,53.1f,79,61.5f,60.7f,56.1f,55.6f,55.1f,67.6f,62,58.4f,56.4f,55.4f,52.1f,54.1f,53.8f,54.9f,52.3f,54.6f,52.6f,60.5f,56.1f,65.5f,54.4f,65.5f,52.3f,50.8f,52.1f,52.8f,50,53.8f,52.8f,50,51.6f,52.1f,51.6f,51.1f,52.3f,67.3f,62.7f,59.2f,57.2f,56.4f,52.6f,53.6f,50,53.1f,52.1f,51.8f,53.8f,51.1f,52.3f,52.6f,50.3f,60.7f,59.7f,56.1f,54.9f,57.9f,56.4f,57.2f,54.4f};

struct Pyramid {
    const char* id; double x, y, a, b;      // middle; halves of the sides as they were built, along the east and along the north
    double run, high, level, turn;          // metres inwards for one up; what stands today; its pavement over the sea; degrees clockwise from the north
    double inset, rough;                    // what the lost casing leaves; how far its blocks stand out of line
    double cap=1e9, skirt=0;                // casing is still there above; granite of the lowest metres
};
/// Sides, slopes and turns: Petrie 1883, Lehner 1997, Dash 2015, Nell and Ruggles 2014 (arXiv 1302.5622). The small ones stand as ruins: their heights today are by eye.
inline constexpr Pyramid kPyramids[]{
    {"khufu",328.7,341.1,115.165,115.165,.7857,138.75,60.0,-.05,.9,.42},
    {"khafre",-6.2,-12.3,107.625,107.625,.75,136.4,70.1,-.07,1.5,.75,97,1.1},
    {"menkaure",-244.5,-399.5,51.1,52.3,.8012,61.5,72.9,.37,1.0,.5,1e9,14},
    {"hetepheres",521.4,307.9,24.75,24.75,.7787,11,58.5,0,2.2,.9},
    {"meritites",521.4,249.4,24.75,24.75,.7787,16,58.5,0,1.8,.8},
    {"henutsen",520.7,197.7,23.1,23.1,.8002,22.5,58.5,0,1.2,.6},
    {"satellite",-4.8,-158,10.4,10.4,.8,2.4,70.0,0,1,.7},
    {"g3a",-240.4,-497.8,22,22,.7,24.5,72.0,.4,1.1,.55},
    {"g3b",-288.2,-497.2,15.75,15.75,.42,18,72.0,.4,1,.7},
    {"g3c",-333.4,-498.4,15.75,15.75,.42,17,72.0,.4,1,.7},
    {"khentkawes",446,-301.5,22.9,21.4,.24,17.5,47.5,0,.6,.8},
};
/// Its floor and where its rump begins; it looks to the east. Lengths: 73.5 m, 20.2 m high.
inline constexpr double kSphinxX=619.5, kSphinxY=-90, kSphinxFloor=20.3;

inline double gizaNet(double x, double y) {      // a cubic B-spline over the table
    const auto* g=table::kGizaNet; const int nx=int(g[3]), ny=int(g[4]); const double u=(x-g[0])/g[2], v=(y-g[1])/g[2]; const int i=int(std::floor(u)), j=int(std::floor(v)); double a[4], b[4], h=0;
    const auto w=[](double t, double* o) { const double s=1-t; o[0]=s*s*s/6; o[1]=(3*t*t*t-6*t*t+4)/6; o[2]=(-3*t*t*t+3*t*t+3*t+1)/6; o[3]=t*t*t/6; }; w(u-i,a); w(v-j,b);
    for (int q=0;q<4;++q) for (int p=0;p<4;++p) h+=a[p]*b[q]*table::kGizaLand[std::clamp(j+q-1,0,ny-1)*nx+std::clamp(i+p-1,0,nx-1)];
    return h/10;
}
/// Metres from the foot of a pyramid, below zero inside; u: along the side that is nearest, -1..1.
inline double apart(const Pyramid& p, double x, double y, double* u=nullptr) {
    const double t=p.turn*kPi/180, dx=x-p.x, dy=y-p.y, e=dx*std::cos(t)-dy*std::sin(t), n=dx*std::sin(t)+dy*std::cos(t), ox=std::fabs(e)-p.a, oy=std::fabs(n)-p.b;
    if (u) *u=ox>oy ? n/p.b : e/p.a; return ox>0 && oy>0 ? std::hypot(ox,oy) : std::max(ox,oy);
}
/// The quarry the Sphinx lies in: how high the ground stands over its floor.
inline double quarry(double x, double y) {
    const double w=605-x, s=-127-y, n=y+60, out=std::max({w,s,n}); if (out<=0) return 0;
    const double top=(w>0 ? 7.5 : 0)*ease(0,14,w)+(s>0 ? 5.5 : 0)*ease(-30,0,s)*(1-ease(690,735,x))+(n>0 ? 4 : 0)*(1-ease(660,700,x)); return std::min(top,7.5)*ease(0,2.2,out)*(1-ease(26,75,out));
}
/// The land without sand drifts and noise: what stands on it is set by this.
inline double gizaLand(double x, double y) {
    double h=gizaNet(x,y); for (const auto& p:kPyramids) if (const double d=apart(p,x,y); d<60) h+=(p.level-h)*(1-ease(9,60,d));
    const double q=std::max({585-x,x-735,-150-y,y+38}); if (q<30) h+=(kSphinxFloor-h)*(1-ease(-5,30,q)); return h+quarry(x,y);
}

class GizaPatch final : public Patch {
public:
    GizaPatch() : Patch(kAreas[0].lat,kAreas[0].lon,1180) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        const auto* g=table::kGizaNet; const double in=std::min({x-g[0],g[0]+(g[3]-1)*g[2]-x,y-g[1],g[1]+(g[4]-1)*g[2]-y}); const double w=ramp(0,1,(in-10+45*cloud(x,y,160,11)+20*cloud(x,y,37,12))/130); if (w<=0 || in<=0) return h;
        double land=gizaLand(x,y), foot=1e9; bool deep=false; const Pyramid* own=nullptr;
        for (const auto& p:kPyramids) if (const double d=apart(p,x,y); d<foot) foot=d, own=&p;
        // Wind has laid sand against the walls, more of it in the lee; under the pyramid itself the ground stays below its stones.
        if (own && foot<40) { deep=foot<-4; if (deep) land-=1.5; else { const double grand=own->a>60 ? 1 : .6, lee=.5+.5*cloud(x,y,46,3), rise=grand*(.35+1.5*lee*lee+.35*cloud(x,y,7,4)); land+=std::max(rise,.1)*(1-ease(-1.5,5+9*lee,foot)); } }
        const double calm=quarry(x,y)>0 || (x>600 && x<740 && y>-150 && y<-40) ? .25 : 1; if (step<60) land+=calm*(1-.6*ease(12,2,foot))*(.55*clouds(x,y,38,step,5)+.10*clouds(x,y,5,step,6));
        if (c) {
            const double rock=std::clamp(.30+.55*clouds(x,y,60,step,7)+.5*ease(.4,3,quarry(x,y))*(1-ease(5,14,quarry(x,y))),0.,1.)*ramp(2,12,foot), tone=.90+.16*clouds(x,y,55,step,8)+.13*clouds(x,y,11,step,10)+.09*clouds(x,y,2.5,step,9);
            lie(*c,{.sand=1-.6*rock,.rock=.5*rock},w); tint(*c,{(.405-.075*rock)*tone,(.300-.055*rock)*tone,(.188-.022*rock)*tone},w*.92); c->wet=std::uint8_t(c->wet*(1-w)); if (w>.4) c->trees=0;
        }
        return h+(land-h)*w;
    }
};

// ---- the wall
inline constexpr double kStep=6, kDeep=4.6;      // metres between points of the table (about); how far the footing goes under the line
struct Chain { int area, kept, first, count; };
inline constexpr int kChains=int(std::size(table::kWallChains)/4), kTowers=int(std::size(table::kWallTowers)/2);
inline Chain chain(int i) { const auto* c=&table::kWallChains[i*4]; return {c[0]+1,c[1],c[2],c[3]}; }
struct Stand { double x, y, ground, deck, ax, ay; };      // a place on the line: the land under it, the pavement over it, the way it runs
/// Bays of the wall drawn as one, by detail; a bay is a third of a step of the table.
inline constexpr int kWide[]{1,1,2,4,8,16}, kPer=3;
/// t: in points of the table.
inline Stand stand(const Chain& c, double t) {
    t=std::clamp(t,0.,double(c.count-1)); const int i=std::min(int(t),c.count-2); const double f=t-i; const auto at=[&](int k, int q) { const int n=std::clamp(k,0,c.count-1); const auto v=[&](int m) { return double(table::kWallLine[(c.first+m)*3+q]); }; return n==k ? v(n) : k<0 ? 2*v(0)-v(std::min(-k,c.count-1)) : 2*v(c.count-1)-v(std::max(2*(c.count-1)-k,0)); };
    const auto curve=[&](int q, double* slope=nullptr) { const double a=at(i-1,q), b=at(i,q), d=at(i+1,q), e=at(i+2,q); if (slope) *slope=.5*((d-a)+2*(2*a-5*b+4*d-e)*f+3*(3*b-a-3*d+e)*f*f); return .5*(2*b+(d-a)*f+(2*a-5*b+4*d-e)*f*f+(3*b-a-3*d+e)*f*f*f); };
    Stand s; double ax, ay; s.x=curve(0,&ax)/3; s.y=curve(1,&ay)/3; s.ground=curve(2)/10; const double l=std::max(std::hypot(ax,ay),1e-6); s.ax=ax/l; s.ay=ay/l;
    double sum=0, all=0; for (int k=-4;k<=5;++k) { const double w=std::exp(-(k-f)*(k-f)/7.); sum+=w*at(i+k,2); all+=w; }      // the pavement is smoother than the ridge
    const double high=c.kept ? 6.7 : 5.6; s.deck=std::clamp(sum/all/10+high,s.ground+high-2.2,s.ground+high+1.7); return s;
}
/// 0 as it was built, 1 a heap: long stretches better or worse.
inline double fallen(const Chain& c, double t) { return c.kept ? 0 : std::clamp(.52+.55*cloud(t*kStep,c.first*3.7,95,21)+.25*cloud(t*kStep,c.first*3.7,21,22),.08,1.); }
inline double topWide(const Chain& c) { return c.area==1 ? 5.6 : 4.8; }

/// Which point of the wall is near a place: squares of 64 metres, made once.
class WallMap {
public:
    explicit WallMap(int area) {
        const double r=kAreas[area].reach; n_=int(2*r/kCell)+1; r_=r; first_.assign(std::size_t(n_*n_)+1,0); std::vector<std::pair<int,std::uint32_t>> all;
        for (int i=0;i<kChains;++i) { const auto c=chain(i); if (c.area!=area) continue; for (int k=0;k+1<c.count;++k) { const auto* p=&table::kWallLine[(c.first+k)*3]; const double x=(p[0]+p[3])/6., y=(p[1]+p[4])/6.; std::array<int,9> met; int m=0;
            for (int q=0;q<9;++q) { const int s=cell(x+(q%3-1)*30,y+(q/3-1)*30); if (s<0 || std::find(met.begin(),met.begin()+m,s)!=met.begin()+m) continue; met[std::size_t(m++)]=s; all.push_back({s,std::uint32_t(i)<<16|std::uint32_t(k)}); } } }
        std::stable_sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); for (const auto& [s,v]:all) { ++first_[std::size_t(s)+1]; list_.push_back(v); } for (std::size_t s=1;s<first_.size();++s) first_[s]+=first_[s-1];
    }
    struct Near { double away=1e9, side=0, t=0; int chain=-1; };
    Near at(double x, double y) const {
        Near o; const int s=cell(x,y); if (s<0) return o;
        for (auto k=first_[std::size_t(s)];k<first_[std::size_t(s)+1];++k) { const int i=int(list_[k]>>16), j=int(list_[k]&65535); const auto c=chain(i); const auto* p=&table::kWallLine[(c.first+j)*3]; const double ax=p[0]/3., ay=p[1]/3., dx=p[3]/3.-ax, dy=p[4]/3.-ay, l=std::max(dx*dx+dy*dy,1e-9), t=std::clamp(((x-ax)*dx+(y-ay)*dy)/l,0.,1.), d=std::hypot(x-ax-dx*t,y-ay-dy*t);
            if (d<o.away) o={d,(dx*(y-ay)-dy*(x-ax))/std::sqrt(l),j+t,i}; }
        return o;
    }
private:
    static constexpr double kCell=64; int n_=0; double r_=0; std::vector<std::uint32_t> first_, list_;
    int cell(double x, double y) const { const int i=int(std::floor((x+r_)/kCell)), j=int(std::floor((y+r_)/kCell)); return i<0 || j<0 || i>=n_ || j>=n_ ? -1 : j*n_+i; }
};

class WallPatch final : public Patch {
public:
    explicit WallPatch(int area) : Patch(kAreas[area].lat,kAreas[area].lon,kAreas[area].reach), map_(area) {}
    double lay(double x, double y, double step, double h, Cover* c) const override {
        if (step>40) return h; const auto n=map_.at(x,y); if (n.away>30) return h;
        const auto ch=chain(n.chain); const auto s=stand(ch,n.t); const double wide=topWide(ch)/2+.6, off=n.away-wide;
        // The saddle under the wall, then the slope as it was; earth has gathered at the foot, unevenly.
        const double bank=off>-1 && step<8 ? (.45+.45*cloud(x,y,9,31)+.18*cloud(x,y,2.3,32))*ramp(3.6,-.2,off) : 0, w=ramp(24,wide+1.2,n.away);
        if (c) { const double bare=ramp(16,3,off+4*cloud(x,y,9,33)); c->trees=std::uint8_t(c->trees*ramp(10,21,off+4*cloud(x,y,13,34))); lie(*c,{.soil=.17+.20*std::max(0.,cloud(x,y,5,35)),.rock=.06,.grass=.77},bare*.7); }
        return h+(s.ground-(off<-1 ? 1.2 : 0)-h)*w+bank;
    }
private:
    WallMap map_;
};

inline std::uint64_t code(const Tile& t) { return std::uint64_t(t.level)<<56|std::uint64_t(t.face)<<52|std::uint64_t(std::uint32_t(t.x))<<26|std::uint32_t(t.y); }
inline Tile tileAt(Vec d, int level) { double a, b; const int f=faceOf(d,a,b); const double k=std::ldexp(.5,level); return {f,level,std::int32_t(std::floor((a+1)*k)),std::int32_t(std::floor((b+1)*k))}; }
/// The tiles of every level that hold a piece of the wall, sorted: nobody has to be asked about the others.
inline std::vector<std::uint64_t> walled(int area) {
    std::vector<std::uint64_t> all; for (int i=0;i<kChains;++i) { const auto c=chain(i); if (c.area!=area) continue; const int bays=(c.count-1)*kPer; for (int d=0;d<=kFine-kCoarse;++d) for (int b=0;b<bays;++b) { const auto s=stand(c,(b+.5)/kPer); const auto q=code(tileAt(over(kAreas[area],s.x,s.y),kFine-d)); if (all.empty() || all.back()!=q) all.push_back(q); } }
    for (int k=0;k<kTowers;++k) { const auto c=chain(table::kWallTowers[k*2]); if (c.area!=area) continue; const auto s=stand(c,table::kWallTowers[k*2+1]/10.); for (int d=0;d<=kFine-kCoarse;++d) all.push_back(code(tileAt(over(kAreas[area],s.x,s.y),kFine-d))); }
    std::sort(all.begin(),all.end()); all.erase(std::unique(all.begin(),all.end()),all.end()); return all;
}

// ---- the masonry
/// What a face is made of; the shader of world/Stoneworks.h draws the joints and the wear of each.
enum Stuff : std::uint8_t { Block, Casing, Granite, Brick, Paving, Bedrock, Rubble, Stepped, Courses, Tiles, Leaves };
/// Block, Rubble: a stone with sides of its own, uv in metres from its corner. Stepped: the courses of a pyramid from afar, on one slope. Courses: walls of cut stone. Leaves: what grows on a ruin.
struct Point { float at[3]; std::uint8_t n[3], stuff; float u, v; std::uint8_t foot, sky, tone, wear; };      // foot: metres over the ground, 25 to one; sky: share of it seen
static_assert(sizeof(Point)==28);
struct Head { double middle[3]; std::uint32_t points, corners; float radius, spare[3]; };
static_assert(sizeof(Head)==48);

struct P3 { double x, y, z; friend P3 operator+(P3 a, P3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; } friend P3 operator-(P3 a, P3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; } friend P3 operator*(P3 a, double k) { return {a.x*k,a.y*k,a.z*k}; } };
inline P3 crossed(P3 a, P3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double dotted(P3 a, P3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }

class Masonry {
public:
    struct Corner3 { P3 at; double u, v; };
    std::vector<P3> places; std::vector<Point> points; std::vector<std::uint32_t> index;
    double sky=1, wear=0, ground=-1e9; Stuff stuff=Block; double tone=.5;      // of the faces made from now on; ground: the land under them, for `foot`
    std::uint32_t point(P3 p, P3 n, double u, double v) {
        Point o{}; const auto b=[](double q) { return std::uint8_t(std::lround(std::clamp(q,0.,1.)*255)); }; o.n[0]=b(n.x*.5+.5); o.n[1]=b(n.y*.5+.5); o.n[2]=b(n.z*.5+.5); o.stuff=stuff; o.u=float(u); o.v=float(v); o.foot=b((p.z-ground)*25/255); o.sky=b(sky); o.tone=b(tone); o.wear=b(wear); places.push_back(p); points.push_back(o); return std::uint32_t(points.size()-1); }
    /// Against the clock seen from outside.
    void quad(Corner3 a, Corner3 b, Corner3 c, Corner3 d) {
        P3 n=crossed(c.at-a.at,d.at-b.at); const double l=std::sqrt(dotted(n,n)); if (l<1e-6) return; n=n*(1/l); const auto i=point(a.at,n,a.u,a.v); point(b.at,n,b.u,b.v); point(c.at,n,c.u,c.v); point(d.at,n,d.u,d.v); for (const auto k:{0u,1u,2u,0u,2u,3u}) index.push_back(i+k); }
    /// uv in metres from the corner a.
    void face(P3 a, P3 b, P3 c, P3 d) { const double u=std::sqrt(dotted(b-a,b-a)), v=std::sqrt(dotted(d-a,d-a)); quad({a,0,0},{b,u,0},{c,u,v},{d,0,v}); }
    /// An upright wall from a to b, seen from its right hand when one goes from a to b; v counts heights over the sea, u goes on from `u`.
    void upright(double ax, double ay, double bx, double by, double za0, double za1, double zb0, double zb1, double u) { const double l=std::hypot(bx-ax,by-ay); quad({{ax,ay,za0},u,za0},{{bx,by,zb0},u+l,zb0},{{bx,by,zb1},u+l,zb1},{{ax,ay,za1},u,za1}); }
    /// Along x and y (unit, level), from low to high.
    void box(P3 o, P3 x, P3 y, P3 z, double hx, double hy, double hz, bool under=false) {
        const auto at=[&](double a, double b, double c) { return o+x*(a*hx)+y*(b*hy)+z*(c*hz); };
        face(at(-1,-1,1),at(1,-1,1),at(1,1,1),at(-1,1,1)); if (under) face(at(-1,1,-1),at(1,1,-1),at(1,-1,-1),at(-1,-1,-1));
        face(at(-1,-1,-1),at(1,-1,-1),at(1,-1,1),at(-1,-1,1)); face(at(1,1,-1),at(-1,1,-1),at(-1,1,1),at(1,1,1)); face(at(1,-1,-1),at(1,1,-1),at(1,1,1),at(1,-1,1)); face(at(-1,1,-1),at(-1,-1,-1),at(-1,-1,1),at(-1,1,1)); }
};

/// Which places belong to a tile.
struct Own {
    const Area& area; Tile t; double x=0, y=0, r=0;
    Own(const Area& a, const Tile& tile) : area(a), t(tile) { flat(a,normalize(t.at(.5,.5)),x,y); r=t.side(6371000)*.80; }
    bool near(double px, double py, double reach=0) const { return std::hypot(px-x,py-y)<r+reach; }
    bool operator()(double px, double py) const { if (!near(px,py)) return false; double a, b; const int f=faceOf(over(area,px,py),a,b); const double k=std::ldexp(.5,t.level); return f==t.face && std::int32_t(std::floor((a+1)*k))==t.x && std::int32_t(std::floor((b+1)*k))==t.y; }
    /// The four sides as lines a x + b y + c, in metres, positive within; moved out by `over`.
    void border(double (&rim)[4][3], double over) const {
        double e[4][2]; for (int i=0;i<4;++i) flat(area,normalize(t.at(i==1 || i==2,i>1)),e[i][0],e[i][1]);
        for (int i=0;i<4;++i) { const auto *p=e[i], *q=e[(i+1)&3]; double a=p[1]-q[1], b=q[0]-p[0]; const double l=std::hypot(a,b), way=(a*(x-p[0])+b*(y-p[1])<0 ? -1 : 1)/l; a*=way; b*=way; rim[i][0]=a; rim[i][1]=b; rim[i][2]=over-a*p[0]-b*p[1]; } }
};

/// A large face, cut at the borders of the tile: beside it may lie a tile of finer pieces that knows only its own ground. The cut goes `over` metres past the border.
inline void cutTo(Masonry& m, const Own& own, const Masonry::Corner3 (&c)[4], double over) {
    P3 n=crossed(c[2].at-c[0].at,c[3].at-c[1].at); const double l=std::sqrt(dotted(n,n)); if (l<1e-6) return; n=n*(1/l); double rim[4][3]; own.border(rim,over);
    bool whole=true; for (const auto& r:rim) { int out=0; for (const auto& q:c) out+=r[0]*q.at.x+r[1]*q.at.y+r[2]<0; if (out==4) return; whole=whole && !out; } if (whole) { m.quad(c[0],c[1],c[2],c[3]); return; }
    for (const int half:{1,2}) { std::vector<Masonry::Corner3> now{c[0],c[half],c[half+1]}, then;
        for (const auto& r:rim) { then.clear(); for (std::size_t i=0;i<now.size();++i) { const auto &p=now[i], &q=now[(i+1)%now.size()]; const double a=r[0]*p.at.x+r[1]*p.at.y+r[2], b=r[0]*q.at.x+r[1]*q.at.y+r[2]; if (a>=0) then.push_back(p); if ((a<0)!=(b<0)) { const double t=a/(a-b); then.push_back({p.at+(q.at-p.at)*t,p.u+(q.u-p.u)*t,p.v+(q.v-p.v)*t}); } } now.swap(then); }
        if (now.size()<3) continue; std::uint32_t first=0; for (std::size_t i=0;i<now.size();++i) { const auto k=m.point(now[i].at,n,now[i].u,now[i].v); if (!i) first=k; if (i>1) { m.index.push_back(first); m.index.push_back(k-1); m.index.push_back(k); } } }
}

/// Heights of the courses over the pavement, from 0 up to the top.
inline std::vector<double> courses(const Pyramid& p) {
    std::vector<double> z{0}; if (&p==&kPyramids[0]) { for (const float c:kKhufu) z.push_back(z.back()+c*.01); return z; }
    const double low=p.a>60 ? 1.12 : p.a>40 ? .98 : .72, high=p.a>60 ? .62 : p.a>40 ? .72 : .6; const auto s=std::uint32_t(p.x+4000);
    while (z.back()<p.high-.3) z.push_back(std::min(z.back()+(low+(high-low)*std::min(z.back()/(p.high*.55),1.))*(.86+.28*dice(s,std::uint32_t(z.size()))),p.high)); return z;
}
/// How deep the face of a pyramid lies behind the line its courses keep, metres. side: 0 east, 1 north, 2 west, 3 south; u along it; z over the pavement.
inline double hollow(const Pyramid& p, int side, double u, double z) {
    const double s=side*977+p.x, half=(side&1 ? p.a : p.b)-z*p.run, edge=std::max(0.,1-(half-std::fabs(u))/9); double d=.35*p.rough*(1+cloud(u+s,z,26,41))+edge*edge*(.9+.7*cloud(u+s,z*1.4,8,42))*p.rough*1.6;
    d+=1.2*p.rough*ease(.42,.8,cloud(u*.6+s,z,13,43));      // places where stones were broken out
    if (&p==&kPyramids[0] && side==1) { const double a=std::fabs(u-7.3); if (a<4.2-.35*(z-17) && z>14.5 && z<24) d+=2.6; if (std::fabs(u)<1.6 && z>6.2 && z<9.2) d+=3.5; }      // the old entrance, 7.3 m east of the middle, and the one broken in under it
    if (&p==&kPyramids[2] && side==1) d+=5.5*ease(5.5,2.2,std::fabs(u+1.5*cloud(z,3,7,44)))*ease(5,9,z)*ease(44,30,z);      // the breach of 1196
    return d;
}
/// The top of the casing has crumbled to a blunt point: metres inwards.
inline double blunt(const Pyramid& p, double z) { return p.cap<p.high ? 3.4*std::pow(ease(p.high-6,p.high+1.5,z),1.3) : 0; }
inline void pyramid(Masonry& m, const Own& own, const Pyramid& p, int detail) {
    if (!own.near(p.x,p.y,p.a*1.5)) return;
    const auto z=courses(p); const int n=int(z.size())-1; const double t=p.turn*kPi/180, co=std::cos(t), si=std::sin(t); const auto seed=std::uint32_t(p.x*3+9000);
    const auto place=[&](int side, double out, double u, double h) { double e, k; switch (side) { case 0: e=out; k=u; break; case 1: e=-u; k=out; break; case 2: e=-out; k=-u; break; default: e=u; k=-out; } return P3{p.x+e*co+k*si,p.y-e*si+k*co,p.level+h}; };
    const auto wide=[&](int side) { return side&1 ? p.a : p.b; }; const auto deep=[&](int side) { return side&1 ? p.b : p.a; };
    m.ground=p.level; m.sky=1; m.wear=.6; const double cap=p.cap;
    const auto capped=[&](int side, double u, double h) { return h>cap+3.2*cloud(u+side*311,h,11,45)+1.6*cloud(u+side*311,h,3,46); };
    const auto skirted=[&](int side, double u, double h) { return p.skirt>0 && h<p.skirt*(.55+.6*cloud(u+side*200,h,15,47)); };
    if (detail>1) {
        // From afar: some courses as one step, each piece of it as deep in the face as the stones there. Farther still slopes, the shader has the courses.
        const bool steps=detail<4; const auto parts=[&](double l, double a, double b) { return detail>4 ? 4 : std::max(6,int(std::lround(l/(detail==2 ? a : detail==3 ? b : 10)))); }; const int rows=parts(p.high,1.5,2.3), cols=parts(2*p.a,5.5,9);
        const auto edge=[&](int side, double u) { return cap+3.2*cloud(u+side*311,cap,11,45)+1.6*cloud(u+side*311,cap,3,46); };
        const auto in=[&](int side, double u, double q, int a) { const double e=std::clamp(u,-wide(side)+q*p.run,wide(side)-q*p.run); return p.inset+.3*p.rough+hollow(p,side,e,q)*(a<=0 || a>=cols ? .55 : 1)+(steps ? .5*p.rough*dice(seed+std::uint32_t(side*977+a),std::uint32_t(std::lround(q*8)),71) : 0); };
        const auto piece=[&](Masonry::Corner3 a, Masonry::Corner3 b, Masonry::Corner3 c, Masonry::Corner3 d) { const Masonry::Corner3 f[4]{a,b,c,d}; cutTo(m,own,f,detail==2 ? 1.6 : .4); };
        const double end=std::min(cap-1.5,p.high); for (int side=0;side<4;++side) for (int j=0;j<rows;++j) {
            const double q0=end*j/rows, q1=end*(j+1)/rows, q2=end*std::min(j+2,rows)/rows; const auto at=[&](int a, double run, double z, int row) { const double full=wide(side)-run*p.run, u=full*(2.*a/cols-1), d=in(side,u,end*row/rows,a); const double w=a<=0 ? -full+d : a>=cols ? full-d : u; return Masonry::Corner3{place(side,deep(side)-run*p.run-d,w,z),w,z}; };
            for (int i=0;i<cols;++i) { m.tone=steps ? dice(seed+std::uint32_t(side*31+i),std::uint32_t(j),72) : .5; m.stuff=Stepped;
                if (!steps) { piece(at(i,q0,q0,j),at(i+1,q0,q0,j),at(i+1,q1,q1,j+1),at(i,q1,q1,j+1)); continue; }
                piece(at(i,q1,q0,j),at(i+1,q1,q0,j),at(i+1,q1,q1,j),at(i,q1,q1,j)); if (j+1<rows || cap<p.high) { m.stuff=Rubble; piece(at(i,q1,q1,j),at(i+1,q1,q1,j),at(i+1,q2+(j+1<rows ? 0 : .8),q1,j+1),at(i,q2+(j+1<rows ? 0 : .8),q1,j+1)); } } }
        if (cap<p.high) for (int side=0;side<4;++side) { const int n=detail>3 ? 6 : 22, up=detail>3 ? 2 : 6;      // the casing that is left, with a broken edge
            const auto at=[&](int a, int j, double in) { const double full0=wide(side)-cap*p.run, low=edge(side,full0*(2.*a/n-1)), q=low+(p.high-low)*j/up, full=wide(side)-q*p.run-blunt(p,q), w=full*(2.*a/n-1); return Masonry::Corner3{place(side,deep(side)-q*p.run-blunt(p,q)-in,a==0 ? -full+in : a==n ? full-in : w,q),w,q}; };
            for (int i=0;i<n;++i) { m.stuff=Casing; m.tone=.5; for (int j=0;j<up;++j) piece(at(i,j,0),at(i+1,j,0),at(i+1,j+1,0),at(i,j+1,0)); m.stuff=Rubble; m.sky=.4; piece(at(i,0,3.2),at(i+1,0,3.2),at(i+1,0,0),at(i,0,0)); auto a=at(i,0,2.6), b=at(i+1,0,2.6), c=b, d=a; a.at.z-=6; b.at.z-=6; piece(a,b,c,d); m.sky=1; } }
        if (own(p.x,p.y)) { const double a=std::max(p.a-p.high*p.run-(cap<p.high ? blunt(p,p.high) : p.inset),.4), b=std::max(p.b-p.high*p.run-(cap<p.high ? blunt(p,p.high) : p.inset),.4); m.stuff=Rubble; m.quad({place(0,a,-b,p.high),0,0},{place(0,a,b,p.high),2*b,0},{place(0,-a,b,p.high),2*b,2*a},{place(0,-a,-b,p.high),0,2*a}); }
        return;
    }
    for (int side=0;side<4;++side) for (int k=0;k<n;++k) {
        const double z0=z[std::size_t(k)], z1=z[std::size_t(k)+1], z2=k+2<=n ? z[std::size_t(k)+2] : z1, tall=z1-z0, W=wide(side)-z1*p.run-p.inset, D=deep(side)-z1*p.run-p.inset, D2=deep(side)-z2*p.run-p.inset; if (W<.4) continue;
        const int many=std::max(1,int(std::lround(2*W/((tall*1.15+.35)*(detail ? 2.2 : 1))))); const double w=2*W/many;
        // Only the part of the course that crosses the tile.
        const P3 o=place(side,D,0,z0), a=place(side,D,1,z0)-o; const double along=(own.x-o.x)*a.x+(own.y-o.y)*a.y, off=std::fabs((own.x-o.x)*a.y-(own.y-o.y)*a.x); if (off>own.r+3) continue; const double span=std::sqrt((own.r+3)*(own.r+3)-off*off);
        const int from=std::max(0,int((along-span+W)/w)-1), to=std::min(many,int((along+span+W)/w)+2); const auto row=std::uint32_t(side*4096+k)+seed;
        const auto cut=[&](int i) { return i<=0 ? -W : i>=many ? W : -W+(i+.36*(dice(row,std::uint32_t(i),1)-.5))*w; };
        struct Stone { double in; Stuff s; bool cap; }; const auto stone=[&](int i) { if (i<0 || i>=many) return Stone{2.4,Block,false}; const double u=-W+(i+.5)*w; if (capped(side,u,z0)) return Stone{-p.inset,Casing,true}; if (skirted(side,u,z0)) return Stone{-p.inset*.9+.12*dice(row,std::uint32_t(i),2),Granite,false};
            const double c=dice(row,std::uint32_t(i),3); return Stone{hollow(p,side,u,z0)+p.rough*(.75*c*c*c+.12*dice(row,std::uint32_t(i),4))+(c>.985 ? .8 : 0),Block,false}; };
        Stone last=stone(from-1);
        for (int i=from;i<to;++i) {
            const Stone s=stone(i); const double u0=cut(i), u1=cut(i+1); const auto here=[&](double u) { const P3 q=place(side,D-s.in,u,z0); return own(q.x,q.y); }; if (!here((u0+u1)/2) && !(detail && (here(u0) || here(u1)))) { last=s; continue; }      // the longer stones of a coarser tile reach over its border
            m.stuff=s.s; m.tone=dice(row,std::uint32_t(i),5); const double f=D-s.in, sag=s.cap ? 0 : .05*dice(row,std::uint32_t(i),6), top=z1-sag, foot=k ? z0-(s.cap ? 0 : .09) : -2.2;
            if (s.cap) {      // smooth casing: the slope itself
                const double g0=deep(side)-z0*p.run, g1=deep(side)-z1*p.run; const auto at=[&](double g, double u, double h, bool rim) { if (rim) u=std::copysign(wide(side)-h*p.run-blunt(p,h),u); g-=blunt(p,h); return Masonry::Corner3{place(side,g,u,h),u,h}; }; const bool low=!i, high=i+1==many; m.quad(at(g0,u0,z0,low),at(g0,u1,z0,high),at(g1,u1,z1,high),at(g1,u0,z1,low));      // the casing goes out to the very edge
                if (!capped(side,(u0+u1)/2,z0-.7)) { m.sky=.45; m.face(place(side,g0-3,u0,z0),place(side,g0-3,u1,z0),place(side,g0,u1,z0),place(side,g0,u0,z0)); m.sky=1; }
                if (!last.cap) m.face(place(side,g0-3,u0,z0),place(side,g0,u0,z0),place(side,g1,u0,z1),place(side,g1-3,u0,z1)); if (i+1>=many || !stone(i+1).cap) m.face(place(side,g0,u1,z0),place(side,g0-3,u1,z0),place(side,g1-3,u1,z1),place(side,g1,u1,z1)); last=s; continue; }
            m.face(place(side,f,u0,foot),place(side,f,u1,foot),place(side,f,u1,top),place(side,f,u0,top));
            const double back=std::min(f-.3,D2-hollow(p,side,(u0+u1)/2,z1)-1.7*p.rough-.9); m.face(place(side,f,u0,top),place(side,f,u1,top),place(side,back,u1,top),place(side,back,u0,top));
            // Ends stand open where the neighbour lies deeper.
            const Stone next=stone(i+1); if (last.in>s.in+.015) m.face(place(side,D-last.in-.05,u0,foot),place(side,f,u0,foot),place(side,f,u0,top),place(side,D-last.in-.05,u0,top)); if (next.in>s.in+.015) m.face(place(side,f,u1,foot),place(side,D-next.in-.05,u1,foot),place(side,D-next.in-.05,u1,top),place(side,f,u1,top));
            last=s; }
    }
    if (own(p.x,p.y)) { double a=std::max(p.a-p.high*p.run,.6), b=std::max(p.b-p.high*p.run,.6); m.stuff=Rubble; m.tone=.5; const double off=blunt(p,p.high); a-=off; b-=off; m.quad({place(0,a,-b,p.high-.1),0,0},{place(0,a,b,p.high-.1),2*b,0},{place(0,-a,b,p.high-.1),2*b,2*a},{place(0,-a,-b,p.high-.1),0,2*a}); }
    // Fallen stones round the foot, half in the sand.
    const double cell=1.7; const int x0=int(std::floor((own.x-own.r)/cell)), x1=int((own.x+own.r)/cell)+1, y0=int(std::floor((own.y-own.r)/cell)), y1=int((own.y+own.r)/cell)+1;
    for (int j=y0;j<=y1;++j) for (int i=x0;i<=x1;++i) { const auto a=std::uint32_t(i+50000), b=std::uint32_t(j+50000); const double x=(i+dice(a,b,1))*cell, y=(j+dice(a,b,2))*cell, d=apart(p,x,y); if (d<-1.2 || d>26 || dice(a,b,3)>.42*std::exp(-std::max(d,0.)/6.5)*(.6+.8*ease(-.3,.5,cloud(x,y,23,48))) || !own(x,y)) continue;
        const double big=dice(a,b,4), size=.10+.62*big*big*big; if (detail && size<.24) continue; const double w=dice(a,b,5)*2*kPi, lean=(dice(a,b,6)-.5)*.7, tilt=(dice(a,b,7)-.5)*.5; const P3 ax{std::cos(w)*std::cos(lean),std::sin(w)*std::cos(lean),std::sin(lean)}; P3 up=crossed(ax,{-std::sin(w)*std::cos(tilt),std::cos(w)*std::cos(tilt),std::sin(tilt)}); up=up*(1/std::sqrt(dotted(up,up))); const P3 ay=crossed(up,ax);
        const double land=gizaLand(x,y)+(d<6 ? .5 : .1); m.ground=land-.2; m.stuff=Rubble; m.tone=dice(a,b,8); m.wear=1; m.box({x,y,land+size*.15},ax,ay,up,size*(.8+.5*dice(a,b,9)),size*(.6+.4*dice(a,b,10)),size*.62); m.wear=.6; }
}

/// A flat-roofed tomb: walls that lean in, in courses, its roof fallen in here and there.
inline void tomb(Masonry& m, const Own& own, double x, double y, double a, double b, double turn, std::uint32_t seed, int detail) {
    if (!own(x,y)) return; const double least=std::min(a,b), high=std::min(1.3+least*.33+1.5*dice(seed,1),5.6)*(dice(seed,2)<.25 ? .5 : 1), co=std::cos(turn), si=std::sin(turn), z=gizaLand(x,y); m.ground=z; m.wear=.75; m.sky=.95; m.tone=dice(seed,3);
    const auto at=[&](double u, double v, double h) { return P3{x+u*co-v*si,y+u*si+v*co,z+h}; }; const int steps=detail==0 ? std::max(2,int(high/.62)) : detail==1 ? 3 : 1; const double lean=.16*high;
    for (int k=0;k<steps;++k) { const double h0=k ? high*k/steps : -2.5, h1=high*(k+1)/steps, in=lean*(k+.5)/steps, next=k+1<steps ? lean*(k+1.5)/steps : 0; const double A=a-in, B=b-in; m.stuff=Courses;
        const auto ruin=[&](double u, double v) { return k+1==steps && detail<3 ? -.55*ease(-.1,.8,cloud(x+u,y+v,4,51)) : 0; };
        const double c[5][2]{{-A,-B},{A,-B},{A,B},{-A,B},{-A,-B}}; double run=0; for (int e=0;e<4;++e) { const double l=std::hypot(c[e+1][0]-c[e][0],c[e+1][1]-c[e][1]); const int parts=detail<2 && k+1==steps ? std::max(1,int(l/2.4)) : 1;
            for (int i=0;i<parts;++i) { const double f=double(i)/parts, g=double(i+1)/parts, ux=c[e][0]+(c[e+1][0]-c[e][0])*f, uy=c[e][1]+(c[e+1][1]-c[e][1])*f, vx=c[e][0]+(c[e+1][0]-c[e][0])*g, vy=c[e][1]+(c[e+1][1]-c[e][1])*g; const double r0=h1+ruin(ux,uy), r1=h1+ruin(vx,vy); m.quad({at(ux,uy,h0),run+l*f,z+h0},{at(vx,vy,h0),run+l*g,z+h0},{at(vx,vy,r1),run+l*g,z+r1},{at(ux,uy,r0),run+l*f,z+r0}); } run+=l; }
        m.stuff=Rubble; if (next>0) { const double N=a-next, M=b-next; const double d[5][2]{{-N,-M},{N,-M},{N,M},{-N,M},{-N,-M}}; for (int e=0;e<4;++e) m.face(at(c[e][0],c[e][1],h1),at(c[e+1][0],c[e+1][1],h1),at(d[e+1][0],d[e+1][1],h1),at(d[e][0],d[e][1],h1)); }
        else { const int nx=detail<2 ? std::max(1,int(2*A/2.4)) : 1, ny=detail<2 ? std::max(1,int(2*B/2.4)) : 1; const auto roof=[&](int i, int j) { const double u=A*(2.*i/nx-1), v=B*(2.*j/ny-1); const bool rim=!i || !j || i==nx || j==ny; return Masonry::Corner3{at(u,v,h1+ruin(u,v)-(rim ? 0 : .35+.3*cloud(x+u,y+v,3,52))),u,v}; }; for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) m.quad(roof(i,j),roof(i+1,j),roof(i+1,j+1),roof(i,j+1)); } }
}
/// A stone of many tons; o: its middle, h: half its sides.
inline void megalith(Masonry& m, P3 o, P3 h, std::uint32_t seed, bool fine) {
    if (!fine) { m.box(o,{1,0,0},{0,1,0},{0,0,1},h.x,h.y,h.z); return; }
    // A box with worn edges, eaten along its beds; it has no bottom.
    const double r=std::min({.30+.22*dice(seed,1),h.x*.45,h.y*.45,h.z*.45}), H[3]{h.x,h.y,h.z}; constexpr int N=4;
    for (int f=0;f<5;++f) {
        const int a=f<2 ? 0 : f<4 ? 1 : 2, b=(a+1)%3, c=(a+2)%3; const double way=f==1 || f==3 ? -1 : 1; const auto along=[&](int axis, int i) { const double k=1-r/H[axis]; const double at[N+1]{-1,-k,0,k,1}; return at[i]*H[axis]; }; std::uint32_t at[N+1][N+1];
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
            double q[3], in[3], d[3], l=0; q[a]=way*H[a]; q[b]=along(b,i); q[c]=along(c,j); for (int k=0;k<3;++k) { in[k]=std::clamp(q[k],-(H[k]-r),H[k]-r); d[k]=q[k]-in[k]; l+=d[k]*d[k]; } l=std::sqrt(l); for (auto& v:d) v/=l;
            const P3 w{o.x+q[0],o.y+q[1],o.z+q[2]}; const double bed=cloud(w.x*.35+w.y*.35,w.z*2.6,1,83+seed%7), pit=cloud(w.x*1.1+w.z,w.y*1.1-w.z,1,84); const double out=r+(std::fabs(d[2])<.7 ? .20*bed : .06*bed)+.16*pit-.05;
            m.sky=.5+.45*std::clamp(1-std::max(std::fabs(q[b])/H[b],std::fabs(q[c])/H[c]),0.,.35)/.35; const P3 n{d[0],d[1],d[2]}; at[j][i]=m.point({o.x+in[0]+d[0]*out,o.y+in[1]+d[1]*out,o.z+in[2]+d[2]*out},n,a==0 ? q[1] : q[0],a==2 ? q[1] : q[2]); }
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) for (const auto [u,v]:way>0 ? std::array<std::pair<int,int>,6>{{{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}}} : std::array<std::pair<int,int>,6>{{{0,0},{1,1},{1,0},{0,0},{0,1},{1,1}}}) m.index.push_back(at[j+v][i+u]); }
}
/// The temple before the Sphinx and the one of the valley beside it: walls of blocks of many tons round a court with pillars, their granite long gone.
inline void temple(Masonry& m, const Own& own, double x, double y, double a, double b, double high, Stuff inner, int detail) {
    if (!own(x,y)) return; const double z=gizaLand(x,y); m.ground=z; m.sky=.9; m.wear=.6; m.tone=.4; const double t=3.6;
    const auto block=[&](double u, double v, double hu, double hv, double h, Stuff s) { m.stuff=s; m.box({x+u,y+v,z+h/2-1},{1,0,0},{0,1,0},{0,0,1},hu,hv,h/2+1); };
    if (detail>3) { block(0,0,a,b,high*.75,Bedrock); return; }
    const auto wall=[&](double u, double v, double hu, double hv, std::uint32_t id) {
        const bool lies=hu>hv; const double l=lies ? hu : hv, thick=lies ? hv : hu; id+=std::uint32_t(std::lround(x*7+y*13));
        if (detail>1) { for (int i=0;i<6;++i) { const double f=l*((2.*i+1)/6-1), h=high*(.66+.34*cloud(x+u+(lies ? f : 0),y+v+(lies ? 0 : f),9,53)); block(u+(lies ? f : 0),v+(lies ? 0 : f),lies ? l/6 : hu,lies ? hv : l/6,h,Bedrock); } return; }
        double low=-1; for (int row=0;low<high;++row) {      // courses of unlike height, blocks of unlike length; the top ones are missing here and there
            const double tall=1.25+.75*dice(id,std::uint32_t(row),1); double from=-l-1.6*dice(id,std::uint32_t(row),2);
            for (int i=0;from<l;++i) { const auto seed=mix(id,std::uint32_t(row*64+i),9); const double to=from+2+2.9*dice(seed,2), f0=std::max(from,-l), f1=l-to<.9 ? l : std::min(to,l); from=f1; const double mid=(f0+f1)/2; if (f1-f0<.3) continue;
                const double top=high*(.86+.42*cloud(x+u+(lies ? mid : 0),y+v+(lies ? 0 : mid),9,53)); if (low>.5 && low+tall*.55>top) continue; m.stuff=Rubble; m.tone=.25+.5*dice(seed,3); const double w=thick-.16*dice(seed,4), side=.16*(dice(seed,5)-.5), len=(f1-f0)/2+.03;
                megalith(m,{x+u+(lies ? mid : side),y+v+(lies ? side : mid),z+low+tall/2},lies ? P3{len,w,tall/2+.03} : P3{w,len,tall/2+.03},seed,!detail); }
            low+=tall; }
        m.sky=.9; m.tone=.4; };
    wall(0,b-t/2,a,t/2,1); wall(0,-b+t/2,a,t/2,2); wall(-a+t/2,0,t/2,b-t,3); std::uint32_t id=4; for (const double v:{-.62,0.,.62}) wall(a-t/2,v*b,t/2,b*.24,id++);
    if (detail<3) for (int j=0;j<2;++j) for (int i=0;i<6;++i) block((i-2.5)*a*.27,(j ? 1 : -1)*b*.42,.6,.6,4.2,inner);
}

// ---- the Sphinx: a body of distances
inline double ball(P3 p, P3 o, P3 r) { const P3 q=p-o; const double a=std::sqrt(q.x*q.x/(r.x*r.x)+q.y*q.y/(r.y*r.y)+q.z*q.z/(r.z*r.z)), b=std::sqrt(q.x*q.x/(r.x*r.x*r.x*r.x)+q.y*q.y/(r.y*r.y*r.y*r.y)+q.z*q.z/(r.z*r.z*r.z*r.z)); return b>1e-9 ? a*(a-1)/b : -std::min({r.x,r.y,r.z}); }
inline double brick(P3 p, P3 o, P3 h, double r) { const double x=std::fabs(p.x-o.x)-h.x+r, y=std::fabs(p.y-o.y)-h.y+r, z=std::fabs(p.z-o.z)-h.z+r; return std::sqrt(std::pow(std::max(x,0.),2)+std::pow(std::max(y,0.),2)+std::pow(std::max(z,0.),2))+std::min(std::max({x,y,z}),0.)-r; }
inline double join(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return std::min(a,b)-h*h*k*.25; }
inline double carve(double a, double b, double k) { return -join(-a,b,k); }
/// x from the rump to the tips of the paws, 0..73.5; y to its left; z over the floor.
inline double sphinx(P3 p, bool fine) {
    const P3 q{p.x,std::fabs(p.y),p.z}; const double z=p.z;
    // Beds of soft and hard rock, worn into ribs; the head is of the hard bed on top.
    const double bed=std::sin(z*2.1+.5*std::sin(z*.9)+.03*p.x)+.6*std::sin(z*4.7+1.3), worn=(.20*bed+.32*cloud(p.x*.9+p.y*1.1,z*3,5,61)+(fine ? .10*cloud(p.x+p.y*.7,z*4,1.3,62) : 0))*ease(13.6,12,z)*ease(1.5,5.5,z);
    double d=brick(q,{24,0,5.6},{21.5,5.1-.16*std::max(z-5,0.),6.1},3); d=join(d,ball(q,{9.5,4.9,5},{9.5,4.4,6}),2.2); d=join(d,ball(q,{3.5,0,6.5},{4,5.2,5.6}),2);      // trunk, thighs, rump
    d=join(d,brick(q,{13,8.6,1.15},{9.5,1.2,1.25},.8),.8); d=join(d,brick(q,{42.5,0,6.0},{5.2,5.2,6.4},2.6),2.2); d=join(d,ball(q,{46.5,4.2,4.2},{5,2.9,4.6}),1.6);      // hind feet, chest, shoulders
    d=join(d,brick(q,{58.6,4.9,1.95},{14.2,1.75,2.05},.9),.9); double toes=1e9; for (int i=0;i<4;++i) toes=std::min(toes,ball(q,{71.6-.25*std::abs(2*i-3),3.55+.9*i,1.25},{2.0,.56,1.3})); d=join(d,toes,.35);      // forelegs and toes
    d+=worn; if (z<11) return d;
    // The neck, thinner than it was; the cloth of a king, which stands off from the neck like two wings; the face.
    double h=brick(q,{45.3,0,13.1},{2.3,2.35,2.2},1.2)+.16*bed*ease(14.6,13.4,z)+.12*cloud(p.x*2,z*4+p.y,2.4,63);
    const double wing=2.42+.33*std::clamp(18.9-z,0.,4.8); double cloth=brick(q,{45.0,0,16.75},{1.75,wing,2.75},.55); if (fine) cloth+=.05*std::sin(z*10.5)*ease(1.9,2.5,q.y); cloth+=.10*cloud(p.x*2+p.y,z*2,2.6,67)*ease(17.5,14.5,z);
    cloth=join(cloth,ball(q,{45.7,0,18.15},{3.05,2.48,2.15}),.7); h=join(h,cloth,.25);
    double face=join(brick(q,{47.35,0,16.75},{1.80,2.10,1.95},1.35),brick(q,{47.55,0,15.15},{1.65,1.68,1.05},.95),.7); face=join(face,ball(q,{48.45,1.22,16.45},{.88,.78,.72}),.45); face=join(face,ball(q,{48.80,0,15.50},{.66,1.25,.85}),.6); face=join(face,ball(q,{48.75,0,14.62},{.80,.88,.58}),.35);
    face=join(face,ball(q,{48.62,1.0,17.98-.10*(q.y-1)*(q.y-1)},{.56,.92,.17}),.30); face=carve(face,ball(q,{49.72,1.02,17.40},{.66,.82,.46}),.35);      // brows and sockets
    face=join(face,ball(q,{48.62,1.02,17.36},{.52,.60,.34}),.10);
    if (p.x>47.5) {      // rims of the lids and the line of the mouth, drawn on the face
        const double e=std::pow((q.y-1.02)/.66,2), on=std::clamp(1.2-e,0.,1.), bow=std::max(1-e,0.); const auto line=[](double a, double w) { return std::exp(-a*a/(w*w)); };
        face-=on*(.075*line(z-17.37-.29*bow,.055)+.050*line(z-17.35+.23*bow,.050)-.05*line(z-17.37-.40*bow,.05)); }
    double nose=join(ball(q,{48.75,0,17.45},{.50,.36,.85}),ball(q,{49.0,0,16.5},{.70,.80,.50}),.4); nose=carve(nose,brick(q,{50.20,0,16.65},{.62,1.2,1.0},.05)+.09*cloud(p.y*3,z*3,1,68),.10); face=join(face,nose,.30);      // it has been struck off: a broad scar is left
    const double lip=15.60+.05*q.y*q.y-.05*std::exp(-q.y*q.y/.04); if (p.x>47.5) { const auto line=[](double a, double w) { return std::exp(-a*a/(w*w)); }; const double full=ease(1.22,.55,q.y);
        face-=.15*full*line(z-lip-.19,.13)+.17*ease(1.12,.45,q.y)*line(z-lip+.22,.15)-.085*ease(1.22,1.05,q.y)*line(z-lip,.045)-.09*ease(.9,.3,q.y)*line(z-lip+.56,.12)-.06*line(q.y-1.24,.12)*line(z-lip,.16)-.04*line(q.y,.10)*line(z-lip-.42,.15); }
    h=join(h,face,.12); h=join(h,ball(q,{46.35,0,18.78},{2.72,2.42,.30}),.12); h=join(h,ball(q,{48.8,0,18.95},{.28,.24,.30}),.12);      // the band over the brow and what is left of the cobra
    double ear=ball(q,{46.95,2.35,17.05},{.36,.42,1.0}); ear=carve(ear,ball(q,{47.2,2.48,17.1},{.24,.24,.68}),.12); h=join(h,ear,.1); h+=.045*cloud(p.x*2+p.y*3,z*3,2.2,64)+(fine ? .010*cloud(p.x*2+p.y*3,z*9,1,65) : 0);
    return join(d,h,.9);
}
/// The surface of a body of distances between two corners, in cubes of `s`: every cube the surface goes through has one point.
template<class F, class Put> void netted(const F& f, P3 lo, P3 hi, double s, const Put& put, std::vector<std::uint32_t>& index) {
    const int nx=int(std::ceil((hi.x-lo.x)/s)), ny=int(std::ceil((hi.y-lo.y)/s)), nz=int(std::ceil((hi.z-lo.z)/s)); constexpr int B=8; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny+1)+std::size_t(j))*std::size_t(nx+1)+std::size_t(i); };
    std::vector<float> v(std::size_t(nx+1)*std::size_t(ny+1)*std::size_t(nz+1),1e9f); const auto at=[&](int i, int j, int k) { return P3{lo.x+i*s,lo.y+j*s,lo.z+k*s}; };
    for (int k=0;k<=nz;k+=B) for (int j=0;j<=ny;j+=B) for (int i=0;i<=nx;i+=B) { const double c=f(at(i,j,k)+P3{1,1,1}*(s*B*.5)); const bool far=std::fabs(c)>s*B*1.35+.9;      // the distance is only about right
        for (int c2=k;c2<std::min(k+B,nz+1);++c2) for (int b=j;b<std::min(j+B,ny+1);++b) for (int a=i;a<std::min(i+B,nx+1);++a) v[id(a,b,c2)]=float(far ? c : f(at(a,b,c2))); }
    std::vector<std::uint32_t> own(v.size(),0xffffffffu);
    for (int k=0;k<nz;++k) for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { int in=0; double w[8]; for (int c=0;c<8;++c) { w[c]=v[id(i+(c&1),j+(c>>1&1),k+(c>>2))]; in+=w[c]<0; } if (!in || in==8) continue; P3 sum{0,0,0}; int n=0;
        for (int a=0;a<8;++a) for (const int b:{a|1,a|2,a|4}) if (b!=a && (w[a]<0)!=(w[b]<0)) { const double t=w[a]/(w[a]-w[b]); const auto c=[&](int q) { return P3{double(q&1),double(q>>1&1),double(q>>2)}; }; sum=sum+c(a)*(1-t)+c(b)*t; ++n; }
        own[id(i,j,k)]=put(at(i,j,k)+sum*(s/n)); }
    for (int k=1;k<nz;++k) for (int j=1;j<ny;++j) for (int i=1;i<nx;++i) { const bool a=v[id(i,j,k)]<0; const auto sheet=[&](std::uint32_t p, std::uint32_t q, std::uint32_t r, std::uint32_t t) { if (p==0xffffffffu || q==0xffffffffu || r==0xffffffffu || t==0xffffffffu) return; if (a) for (const auto e:{p,q,r,p,r,t}) index.push_back(e); else for (const auto e:{p,r,q,p,t,r}) index.push_back(e); };
        if (a!=(v[id(i+1,j,k)]<0)) sheet(own[id(i,j-1,k-1)],own[id(i,j,k-1)],own[id(i,j,k)],own[id(i,j-1,k)]);
        if (a!=(v[id(i,j+1,k)]<0)) sheet(own[id(i-1,j,k-1)],own[id(i-1,j,k)],own[id(i,j,k)],own[id(i,j,k-1)]);
        if (a!=(v[id(i,j,k+1)]<0)) sheet(own[id(i-1,j-1,k)],own[id(i,j-1,k)],own[id(i,j,k)],own[id(i-1,j,k)]); }
}
inline void sphinxBody(Masonry& m, const Own& own, int detail) {
    if (!own(kSphinxX+37,kSphinxY)) return; static constexpr double body[6]{.28,.42,.7,1.1,1.8,3}, head[6]{.092,.14,.3,.7,1.8,3}; const bool fine=detail<2; m.ground=kSphinxFloor; m.wear=.5; m.tone=.5; m.sky=1; constexpr double neck=13.2;
    for (int part=0;part<2;++part) { if (part && detail>3) break; const double s=part ? head[detail] : body[detail]; const bool split=detail<=3; const auto f=[&](P3 p) { return sphinx(p,fine); };
        // The head has finer cubes; both nets go a little past the cut.
        const auto g=[&](P3 p) { return f(p); }; const auto put=[&](P3 p) { const double e=std::max(s*.35,.03); const double h=f(p); P3 n{f(p+P3{e,0,0})-h,f(p+P3{0,e,0})-h,f(p+P3{0,0,e})-h}; n=n*(1/std::max(std::sqrt(dotted(n,n)),1e-9));
            double open=1; if (fine) { double shut=0; for (const double r:{.5,1.4}) shut+=std::clamp((r-f(p+n*r))/r,0.,1.)*.45; open=1-shut; } m.sky=open; m.stuff=p.z<4.6+1.2*cloud(p.x,p.y,9,66) || (p.z<2.6 && p.x>44) ? Courses : p.z>14.2 ? Rubble : Bedrock;
            // One measure runs round the whole body and one up it, both without a leap: at a leap the joints of the stone turn to noise. Over the top of a foreleg the second goes on across.
            const double side=std::fabs(p.y); return m.point({kSphinxX+p.x,kSphinxY+p.y,kSphinxFloor+p.z},n,p.x-side,p.z+kSphinxFloor-std::fabs(side-4.9)*ease(50,54,p.x)); };
        if (part) netted(g,{42,-5,neck-.1},{51.5,5,20.9},s,put,m.index); else netted([&](P3 p) { const double d=g(p); return split && p.z>neck+.35 ? std::max(d,p.z-neck-.35) : d; },{-2,-12,-1.2},{75.5,12,split ? neck+1.2 : 22},s,put,m.index); }
    m.sky=1;
}

// ---- the wall and its towers
struct Hole { double at, wide, high, sill; };      // an opening under a round arch: middle along the wall, metres; high: up to the springing
/// A wall of a storey from (ax,ay) to (bx,by), `thick` deep to the left hand; its face is seen from the right.
inline void storey(Masonry& m, double ax, double ay, double bx, double by, double z0, double z1, double thick, const std::vector<Hole>& holes, bool within, const std::function<double(double)>& top={}) {
    const double l=std::hypot(bx-ax,by-ay), dx=(bx-ax)/l, dy=(by-ay)/l; const auto at=[&](double u, double in, double z) { return P3{ax+dx*u-dy*in,ay+dy*u+dx*in,z}; }; const auto up=[&](double u) { return top ? std::min(top(u),z1) : z1; }; const double open=m.sky;
    const auto strip=[&](double u0, double u1, double a0, double a1, double b0, double b1) { if (b0<=a0+1e-4 && b1<=a1+1e-4) return; m.quad({at(u0,0,a0),u0,a0},{at(u1,0,a1),u1,a1},{at(u1,0,b1),u1,b1},{at(u0,0,b0),u0,b0}); if (within) { m.sky=.22; m.quad({at(u1,thick,a1),u1,a1},{at(u0,thick,a0),u0,a0},{at(u0,thick,b0),u0,b0},{at(u1,thick,b1),u1,b1}); m.sky=open; } };
    const auto plain=[&](double u0, double u1) { if (u1-u0<1e-3) return; const int n=top ? std::max(1,int((u1-u0)/.8)) : 1; for (int i=0;i<n;++i) { const double a=u0+(u1-u0)*i/n, b=u0+(u1-u0)*(i+1)/n; strip(a,b,z0,z0,up(a),up(b)); if (top) { const auto s=m.stuff; m.stuff=Rubble; m.face(at(a,0,up(a)),at(b,0,up(b)),at(b,thick,up(b)),at(a,thick,up(a))); m.stuff=s; } } };
    double from=0; for (const auto& h:holes) { const double r=h.wide/2, u0=h.at-r, u1=h.at+r; plain(from,u0); from=u1; const double s=z0+h.sill; strip(u0,u1,z0,z0,s,s); constexpr int N=6; double pu=u0, pz=s+h.high;
        m.sky=.5; m.face(at(u0,0,s),at(u1,0,s),at(u1,thick,s),at(u0,thick,s)); m.face(at(u0,thick,s),at(u0,0,s),at(u0,0,pz),at(u0,thick,pz)); m.face(at(u1,0,s),at(u1,thick,s),at(u1,thick,pz),at(u1,0,pz)); m.sky=open;
        for (int i=1;i<=N;++i) { const double t=kPi*i/N, u=h.at-r*std::cos(t), z=s+h.high+r*std::sin(t); strip(pu,u,std::min(pz,up(pu)),std::min(z,up(u)),up(pu),up(u)); if (z<up(u)) { m.sky=.4; m.face(at(pu,0,pz),at(u,0,z),at(u,thick,z),at(pu,thick,pz)); m.sky=open; } if (top) { const auto q=m.stuff; m.stuff=Rubble; m.face(at(pu,0,up(pu)),at(u,0,up(u)),at(u,thick,up(u)),at(pu,thick,up(pu))); m.stuff=q; } pu=u; pz=z; } }
    plain(from,l);
}
/// Merlons along a level edge from a to b, seen from the right hand.
inline void merlons(Masonry& m, double ax, double ay, double bx, double by, double z, int detail) {
    const double l=std::hypot(bx-ax,by-ay); const int n=std::max(2,int(std::lround(l/1.9))); const P3 X{(bx-ax)/l,(by-ay)/l,0}, Y{-X.y,X.x,0}, Z{0,0,1}; const auto at=[&](double u, double h) { return P3{ax+X.x*u+Y.x*.22,ay+X.y*u+Y.y*.22,z+h}; };
    if (detail>2) { m.box(at(l/2,.65),X,Y,Z,l/2,.22,.65); return; } m.box(at(l/2,.375),X,Y,Z,l/2,.22,.375); for (int i=0;i<n;++i) m.box(at((i+.5)*l/n,1.15),X,Y,Z,l/n*.5-.26,.22,.42);
}
struct Tower { double x, y, floor, ground, ax, ay, a, b, slope; };      // a: half along the wall, b: across
inline Tower tower(const Chain& c, double t, std::uint32_t seed) { const auto s=stand(c,t), p=stand(c,t-.8), q=stand(c,t+.8); const double l=std::max(std::hypot(q.x-p.x,q.y-p.y),1e-6), grow=.9+.22*dice(seed,1); return {s.x,s.y,s.deck,s.ground,(q.x-p.x)/l,(q.y-p.y)/l,(c.kept ? 5.2 : 5.0)*grow,(topWide(c)/2+2.0)*(.94+.14*dice(seed,2)),(q.deck-p.deck)/l}; }
inline void towerBody(Masonry& m, const Chain& c, double t, std::uint32_t seed, int detail) {
    const auto w=tower(c,t,seed); const double ruin=fallen(c,t), foot=w.ground-4-std::fabs(w.slope)*7, storeyHigh=4.4; const auto at=[&](double u, double v) { return std::array<double,2>{w.x+w.ax*u-w.ay*v,w.y+w.ay*u+w.ax*v}; }; m.ground=w.ground; m.wear=.25+.6*ruin; m.sky=1; m.tone=dice(seed,3);
    const double c4[5][2]{{-w.a,-w.b},{w.a,-w.b},{w.a,w.b},{-w.a,w.b},{-w.a,-w.b}}; const double lean=.35;
    const bool gone=ruin>.86; const double full=w.floor+storeyHigh, stump=gone ? w.floor+.6 : full;
    const auto broken=[&](double u, int e) { return full+.4-ruin*(1.2+4.6*std::max(0.,.25+cloud(u+e*17,double(seed%997),4.2,71)))+(gone ? -2.4 : 0); };
    for (int e=0;e<4;++e) {
        const auto p=at(c4[e][0],c4[e][1]), q=at(c4[e+1][0],c4[e+1][1]); const double k0=1+lean/w.a, k1=1+lean/w.b; const auto P=at(c4[e][0]*k0,c4[e][1]*k1), Q=at(c4[e+1][0]*k0,c4[e+1][1]*k1); const double l=std::hypot(q[0]-p[0],q[1]-p[1]), mid=w.floor-.4;
        m.stuff=Courses; { const double L=l+.7; m.quad({{P[0],P[1],foot},0,foot},{{Q[0],Q[1],foot},L,foot},{{q[0],q[1],mid},L,mid},{{p[0],p[1],mid},0,mid}); } m.stuff=Brick; m.upright(p[0],p[1],q[0],q[1],mid,w.floor,mid,w.floor,0);
        if (detail>3) { m.upright(p[0],p[1],q[0],q[1],w.floor,stump,w.floor,stump,0); if (!c.kept) continue; merlons(m,p[0],p[1],q[0],q[1],full,3); continue; }
        std::vector<Hole> holes; const bool ends=e==1 || e==3; if (ends) { holes={{l/2,1.3,1.75,0}}; if (l>7.4) holes={{l*.2,.72,.75,1.15},{l/2,1.3,1.75,0},{l*.8,.72,.75,1.15}}; } else { const int n=l>9.4 ? 4 : 3; for (int i=0;i<n;++i) holes.push_back({l*(i+.5)/n,.86,.95,1.05}); }
        if (ruin>0) storey(m,p[0],p[1],q[0],q[1],w.floor,full,1.15,holes,detail<3,[&](double u) { return std::max(broken(u,e),w.floor+.25); }); else storey(m,p[0],p[1],q[0],q[1],w.floor,full,1.15,holes,detail<3);
        if (ruin<=0) { if (detail<2) { const auto g=at(c4[e][0]*(1+.12/w.a),c4[e][1]*(1+.12/w.b)), h=at(c4[e+1][0]*(1+.12/w.a),c4[e+1][1]*(1+.12/w.b)); const P3 X{(h[0]-g[0])/(l+.24),(h[1]-g[1])/(l+.24),0}; for (const double z:{w.floor-.1,full+.02}) m.box({(g[0]+h[0])/2-X.y*.08,(g[1]+h[1])/2+X.x*.08,z},X,{-X.y,X.x,0},{0,0,1},l/2+.12,.10,.09,true); } merlons(m,p[0],p[1],q[0],q[1],full,detail); }
    }
    const auto lid=[&](double z, double in, double sky, Stuff s, bool down) { m.stuff=s; m.sky=sky; std::array<double,2> o[4]; for (int e=0;e<4;++e) o[e]=at(c4[e][0]*(1-in/w.a),c4[e][1]*(1-in/w.b)); const auto k=[&](int e, double u, double v) { return Masonry::Corner3{{o[e][0],o[e][1],z},u,v}; }; const double u=2*w.a, v=2*w.b; if (down) m.quad(k(0,0,0),k(3,0,v),k(2,u,v),k(1,u,0)); else m.quad(k(0,0,0),k(1,u,0),k(2,u,v),k(3,0,v)); m.sky=1; };
    if (detail<4) lid(w.floor+.01,.2,ruin>0 ? .55 : .25,ruin>.3 ? Rubble : Paving,false); if (ruin<=0) { lid(full,.1,1,Paving,false); if (detail<3) lid(full-.5,.4,.12,Brick,true); } else if (ruin<.35 && detail<4) lid(full-1.3,.7,1,Rubble,false); else if (detail>3) lid(stump,0,1,Rubble,false);
    // On the roofs of some a house for the guard, under grey tiles.
    if (ruin<=0 && dice(seed,4)<.45) { const double a=w.a*.52, b=w.b*.50, h=full+2.5; const double r[5][2]{{-a,-b},{a,-b},{a,b},{-a,b},{-a,-b}}; m.stuff=Brick; for (int e=0;e<4;++e) { const auto p=at(r[e][0],r[e][1]), q=at(r[e+1][0],r[e+1][1]); const double l=std::hypot(q[0]-p[0],q[1]-p[1]); if (detail<3 && e!=1 && e!=3) storey(m,p[0],p[1],q[0],q[1],full,h,.35,{{l/2,1,1.5,0}},true); else m.upright(p[0],p[1],q[0],q[1],full,h,full,h,0); }
        const double A=a+.45, B=b+.55, ridge=h+1.25; const auto k=[&](double u, double v, double z) { const auto o=at(u,v); return P3{o[0],o[1],z}; }; m.stuff=Tiles; m.face(k(-A,-B,h-.12),k(A,-B,h-.12),k(A,0,ridge),k(-A,0,ridge)); m.face(k(A,B,h-.12),k(-A,B,h-.12),k(-A,0,ridge),k(A,0,ridge)); m.sky=.5; m.face(k(A,-B,h-.14),k(-A,-B,h-.14),k(-A,0,ridge-.05),k(A,0,ridge-.05)); m.face(k(-A,B,h-.14),k(A,B,h-.14),k(A,0,ridge-.05),k(-A,0,ridge-.05)); m.sky=1; m.stuff=Brick; for (const double s:{-1.,1.}) { const auto p=k(s*a,-b*s,h-.02), q=k(s*a,b*s,h-.02), o=k(s*a,0,ridge-.06); m.quad({p,0,0},{q,2*b,0},{o,b,1.2},{o,b,1.2}); } }
}
/// Grass, bushes and loose bricks on the top of a bay nobody keeps; L, R: its corners at the left and the right hand.
inline void overgrown(Masonry& m, P3 L0, P3 R0, P3 L1, P3 R1, double ruin, std::uint32_t seed, int detail) {
    const auto on=[&](double f, double g) { const P3 a=R0+(R1-R0)*f, b=L0+(L1-L0)*f; return a+(b-a)*g; }; const int many=int((detail ? 4 : 10)*ease(.1,.75,ruin)+dice(seed,40));
    for (int i=0;i<many;++i) {
        const auto k=std::uint32_t(i*37+50); const double big=dice(seed,k), size=i%3 ? .16+.22*big : .28+.75*big*big; const P3 o=on(dice(seed,k+1),.06+.88*dice(seed,k+2)); m.stuff=Leaves; m.tone=dice(seed,k+3); m.sky=.9;
        // Leaves look outwards from the middle of the bush; a tuft of grass is a bush of upright blades.
        const bool tuft=i%3; const int leaves=tuft ? (detail ? 4 : 12) : (detail ? 30 : 60+int(110*size)); for (int q=0;q<leaves;++q) {
            const auto h=k*131+std::uint32_t(q)*5; const double a=2*kPi*dice(seed,h), z=tuft ? .25+.3*dice(seed,h+1) : -.1+1.1*dice(seed,h+1), w=std::sqrt(std::max(0.,1-z*z)), far=size*(tuft ? .65+.35*dice(seed,h+2) : std::cbrt(.08+.92*dice(seed,h+2))), t=2*kPi*dice(seed,h+3); const P3 out{std::cos(a)*w,std::sin(a)*w,z};
            if (tuft) { const P3 side{-out.y,out.x,0}, root=o+P3{out.x,out.y,0}*(size*.15), tip=o+P3{out.x*far*.6,out.y*far*.6,far*1.3}; const double b=.018+(detail ? .02 : 0); const P3 n{out.x*.3,out.y*.3,.95}; m.sky=.55; const auto p0=m.point(root-side*b,n,0,0); m.point(root+side*b,n,1,0); m.sky=1; m.point(tip,n,.5,1); for (const auto c:{0u,1u,2u}) m.index.push_back(p0+c); continue; }
            const P3 u{std::cos(t),std::sin(t),dice(seed,h+4)-.35}, v{-std::sin(t)*.9+out.x*.4,std::cos(t)*.9+out.y*.4,.6*z}, c=o+P3{out.x,out.y,out.z*.8+.3}*far; const double l=(.055+.05*dice(seed,h+1))*(detail ? 2 : 1), b=l*.55; const P3 n=out*.55+P3{0,0,.6}; m.sky=.35+.6*std::clamp(z*.6+far/size*.4,0.,1.);
            const auto p0=m.point(c-u*l-v*b*.5,n,0,0); m.point(c+v*b,n,.5,1); m.point(c+u*l-v*b*.5,n,1,0); for (const auto e:{0u,1u,2u}) m.index.push_back(p0+e); } }
    if (!detail) for (int i=0;i<4;++i) if (dice(seed,20+std::uint32_t(i))<ruin) { const double t=2*kPi*dice(seed,24+std::uint32_t(i)); m.stuff=Rubble; m.tone=.35+.4*dice(seed,28+std::uint32_t(i)); m.box(on(dice(seed,32+std::uint32_t(i)),dice(seed,36+std::uint32_t(i)))+P3{0,0,.03},{std::cos(t),std::sin(t),0},{-std::sin(t),std::cos(t),0},{0,0,1},.19,.095,.05); }
    m.sky=1; m.tone=.5;
}

inline void wall(Masonry& m, const Own& own, int area, int detail) {
    for (int i=0;i<kChains;++i) {
        const auto c=chain(i); if (c.area!=area) continue; const double per=kPer, wide=topWide(c)/2, base=.6; const int bays=(c.count-1)*int(per), whole=kWide[detail];      // three bays to a step of the table
        const auto* a=&table::kWallLine[c.first*3]; bool any=false; for (int k=0;k<c.count && !any;k+=4) any=own.near(a[k*3]/3.,a[k*3+1]/3.,40); if (!any) continue;
        std::vector<std::pair<double,double>> holes; for (int k=0;k<kTowers;++k) if (table::kWallTowers[k*2]==i) { const double t=table::kWallTowers[k*2+1]/10.; const auto s=stand(c,t); if (own(s.x,s.y)) towerBody(m,c,t,std::uint32_t(k+1),detail); if (own.near(s.x,s.y,40)) { const auto w=tower(c,t,std::uint32_t(k+1)); holes.push_back({t,w.a}); } }
        // The side of the enemy lies to the north.
        const auto e0=stand(c,0), e1=stand(c,c.count-1); const double left=(e1.x-e0.x)>0 ? 1 : -1;
        // Bays drawn as one are still shared out one by one: where a coarse tile meets a fine one, the wall of both ends at the same place, without a gap.
        const auto mine=[&](int b) {
            const int k=b/int(per); if (!own.near(a[k*3]/3.,a[k*3+1]/3.,12)) return false; const auto mid=stand(c,(b+.5)/per); if (!own(mid.x,mid.y)) return false;
            return detail>3 || std::none_of(holes.begin(),holes.end(),[&](const auto& h) { const auto s=stand(c,h.first); return std::hypot(mid.x-s.x,mid.y-s.y)<h.second-1.3; }); };
        for (int next=0;next<bays;) {
            const int b=next++; if (!mine(b)) continue; while (next<bays && next%whole && mine(next)) ++next; const int many=next-b; const double t0=b/per, t1=next/per;
            const auto p=stand(c,t0), q=stand(c,t1); const double ruin=fallen(c,(t0+t1)/2), r0=fallen(c,t0), r1=fallen(c,t1), l=std::hypot(q.x-p.x,q.y-p.y), u=t0*kStep; m.ground=(p.ground+q.ground)/2; m.wear=.2+.7*ruin; m.tone=.5; m.sky=1; const auto seed=std::uint32_t(c.first*3+b);
            // Left hand +1, right hand -1. The edge of a ruined deck has crumbled.
            const auto edge=[&](const Stand& s, double t, double r, int side, double out, double z) { return P3{s.x-s.ay*side*out,s.y+s.ax*side*out,z-(r>0 ? r*r*2.4*std::max(0.,.3+cloud(t*kStep,side*40.+c.first,5.5,72)) : 0)}; };
            const auto foot=[&](const Stand& s, int side, double z) { const double out=wide+base*std::clamp((s.deck-z)/6.5,0.,1.6); return P3{s.x-s.ay*side*out,s.y+s.ax*side*out,z}; };
            for (const int side:{-1,1}) { const P3 A=edge(p,t0,r0,side,wide,p.deck), B=edge(q,t1,r1,side,wide,q.deck); const Stand &sa=side<0 ? p : q, &sb=side<0 ? q : p; const P3 ta=side<0 ? A : B, tb=side<0 ? B : A; const double ua=side<0 ? u : u+l, ub=side<0 ? u+l : u; const double brickA=std::min(sa.deck-1.15,ta.z), brickB=std::min(sb.deck-1.15,tb.z), ga=sa.ground-kDeep, gb=sb.ground-kDeep;
                // u runs with the wall on both faces, so joints meet from bay to bay.
                m.ground=(sa.ground+sb.ground)/2; const P3 a0=foot(sa,side,ga), b0=foot(sb,side,gb), a1=foot(sa,side,sa.ground+1.6), b1=foot(sb,side,sb.ground+1.6), a2=foot(sa,side,brickA), b2=foot(sb,side,brickB); const auto k=[](P3 v, double w) { return Masonry::Corner3{v,w,v.z}; };
                m.stuff=Courses; m.quad(k(a0,ua),k(b0,ub),k(b1,ub),k(a1,ua)); m.quad(k(a1,ua),k(b1,ub),k(b2,ub),k(a2,ua)); m.stuff=Brick; m.quad(k(a2,ua),k(b2,ub),k(tb,ub),k(ta,ua)); }
            // The pavement: steps where it is steep.
            const P3 L0=edge(p,t0,r0,1,wide,p.deck), R0=edge(p,t0,r0,-1,wide,p.deck), L1=edge(q,t1,r1,1,wide,q.deck), R1=edge(q,t1,r1,-1,wide,q.deck); const double rise=q.deck-p.deck; m.stuff=ruin>.45 ? Rubble : Paving; m.ground=ruin>.2 ? p.deck-.4 : -1e9; m.sky=.92;
            if (detail<2 && ruin<.45 && std::fabs(rise)/l>.21) { const int n=std::clamp(int(std::lround(std::fabs(rise)/(detail ? .5 : .24))),1,14); const auto on=[&](P3 x, P3 y, double f, double z) { return P3{x.x+(y.x-x.x)*f,x.y+(y.y-x.y)*f,x.z+z}; }; const double dl=L1.z-L0.z, dr=R1.z-R0.z; const bool up=rise>0;
                for (int s=0;s<n;++s) { const double f=double(s)/n, g=double(s+1)/n, lev=up ? g : f; m.quad({on(R0,R1,f,dr*lev),u+l*f,0},{on(R0,R1,g,dr*lev),u+l*g,0},{on(L0,L1,g,dl*lev),u+l*g,2*wide},{on(L0,L1,f,dl*lev),u+l*f,2*wide}); const double x=up ? f : g; if (up) m.quad({on(L0,L1,x,dl*f),2*wide,0},{on(R0,R1,x,dr*f),0,0},{on(R0,R1,x,dr*g),0,std::fabs(dr)/n},{on(L0,L1,x,dl*g),2*wide,std::fabs(dl)/n}); else m.quad({on(R0,R1,x,dr*g),0,0},{on(L0,L1,x,dl*g),2*wide,0},{on(L0,L1,x,dl*f),2*wide,std::fabs(dl)/n},{on(R0,R1,x,dr*f),0,std::fabs(dr)/n}); } }
            else m.quad({R0,u,0},{R1,u+l,0},{L1,u+l,2*wide},{L0,u,2*wide});
            if (detail<2 && ruin>.2) overgrown(m,L0,R0,L1,R1,ruin,seed,detail);
            m.sky=1; m.ground=-1e9; m.stuff=Brick;
            if (b==0) m.quad({R0,0,R0.z},{L0,2*wide,L0.z},{foot(p,1,p.ground-kDeep),2*wide,p.ground-kDeep},{foot(p,-1,p.ground-kDeep),0,p.ground-kDeep}); if (b+many>=bays) m.quad({L1,0,L1.z},{R1,2*wide,R1.z},{foot(q,-1,q.ground-kDeep),2*wide,q.ground-kDeep},{foot(q,1,q.ground-kDeep),0,q.ground-kDeep});
            if (detail>4) continue;
            // Parapets: merlons to the enemy, at Mutianyu to both sides; else a low wall. Of a ruined one here and there a piece.
            for (const int side:{-1,1}) { const bool high=area==2 || side==left; const double thick=.42; const auto pt=[&](const Stand& s, double in, double z) { return P3{s.x-s.ay*side*(wide-in),s.y+s.ax*side*(wide-in),z}; };
                double part=1; if (ruin>0) { part=1.25-2.1*ruin+1.5*cloud(t0*kStep,side*31.+c.first,9,73); if (part<.12) continue; part=std::min(part,1.); if (whole>4) continue; }
                const auto slab=[&](const Stand& s, const Stand& e, double za, double zb, double ta, double tb, bool heads) { const P3 a0=pt(s,0,za), b0=pt(e,0,zb), a1=pt(s,0,ta), b1=pt(e,0,tb), c0=pt(s,thick,za), d0=pt(e,thick,zb), c1=pt(s,thick,ta), d1=pt(e,thick,tb); const double x0=u, x1=u+std::hypot(e.x-s.x,e.y-s.y); const auto k=[](P3 v, double w) { return Masonry::Corner3{v,w,v.z}; };
                    const auto f=[&](Masonry::Corner3 A, Masonry::Corner3 B, Masonry::Corner3 C, Masonry::Corner3 D) { if (side<0) m.quad(A,B,C,D); else m.quad(B,A,D,C); }; f(k(a0,x0),k(b0,x1),k(b1,x1),k(a1,x0)); f(k(d0,x1),k(c0,x0),k(c1,x0),k(d1,x1)); f({a1,x0,0},{b1,x1,0},{d1,x1,thick},{c1,x0,thick}); if (heads) { f(k(c0,thick),k(a0,0),k(a1,0),k(c1,thick)); f(k(b0,0),k(d0,thick),k(d1,thick),k(b1,0)); } };
                const double low=std::min(p.deck,q.deck)-.35, top=std::max(p.deck,q.deck);
                if (!high) { slab(p,q,p.deck-.3,q.deck-.3,p.deck+.95*part,q.deck+.95*part,detail<2 || ruin>0); continue; }
                if (detail>2) { slab(p,q,p.deck-.3,q.deck-.3,p.deck+1.45*part,q.deck+1.45*part,false); continue; }
                for (int s=0;s<many;++s) { const double h0=t0+(t1-t0)*s/many, h1=t0+(t1-t0)*(s+1)/many; const auto x=stand(c,h0), y=stand(c,h1); const double foot2=many>1 ? std::min(x.deck,y.deck)-.35 : low, sill=(many>1 ? std::max(x.deck,y.deck) : top)+.72*part; slab(x,y,foot2,foot2,sill,sill,true); if (part<.8) continue; const auto g=stand(c,h0+(h1-h0)*.12), e=stand(c,h0+(h1-h0)*.88); const double crest=sill+1.02;
                    if (detail || (ruin>0 && dice(seed,9)<.5)) { slab(g,e,sill,sill,crest,crest,true); continue; }
                    // A loophole through the foot of every merlon.
                    const double H=sill+.12, K=sill+.48; const auto i0=stand(c,h0+(h1-h0)*.43), i1=stand(c,h0+(h1-h0)*.57); slab(g,i0,sill,sill,crest,crest,true); slab(i1,e,sill,sill,crest,crest,true); slab(i0,i1,sill,sill,H,H,false); m.sky=.6; slab(i0,i1,K,K,crest,crest,false); const auto w0=pt(i0,0,K), w1=pt(i1,0,K), w2=pt(i1,thick,K), w3=pt(i0,thick,K); if (side<0) m.face(w1,w0,w3,w2); else m.face(w0,w1,w2,w3); m.sky=1; }
            }
            if (detail<2 && ruin<.6) for (const int side:{-1,1}) { const auto g=stand(c,(t0+t1)/2); const P3 X{g.ax*std::sqrt(1/(1+rise*rise/(l*l))),g.ay*std::sqrt(1/(1+rise*rise/(l*l))),rise/l*std::sqrt(1/(1+rise*rise/(l*l)))}, Y{-g.ay,g.ax,0}; const double out=wide+.05; m.box({g.x-g.ay*side*out,g.y+g.ax*side*out,g.deck-.16},X,Y,crossed(X,Y),l*.5/std::max(X.x*g.ax+X.y*g.ay,.3)+.01,.10,.08,true);
                if (b%7==3 && side!=left) { m.stuff=Granite; m.box({g.x-g.ay*side*(wide+.42),g.y+g.ax*side*(wide+.42),g.deck-.36},Y,{-Y.y,Y.x,0},{0,0,1},.48,.15,.10,true); m.stuff=Brick; } }      // a string of bricks at the pavement; spouts for the rain
        }
    }
}

/// Bytes for Layer::give(): Head, points, corners. None where nothing stands.
inline void grow(const Surface& s, const Tile& t, std::vector<std::uint8_t>& out) {
    out.clear(); const double R=s.radius(); if (std::fabs(R-6371000)>30000 || t.level<kCoarse || t.level>kFine) return; const int detail=kFine-t.level; const Vec mid=normalize(t.at(.5,.5));
    for (int i=0;i<int(std::size(kAreas));++i) {
        const auto& a=kAreas[i]; if (length(mid-direction(a.lat,a.lon))*R>a.reach+t.side(R)) continue; const Own own(a,t); Masonry m;
        if (i) wall(m,own,i,detail);
        else {
            for (const auto& p:kPyramids) pyramid(m,own,p,detail); if (detail<5) for (std::size_t k=0;k+4<std::size(table::kTombs);k+=5) { const auto* q=&table::kTombs[k]; if (own.near(q[0]/10.,q[1]/10.)) tomb(m,own,q[0]/10.,q[1]/10.,q[2]/10.,q[3]/10.,q[4]/10.*kPi/180,std::uint32_t(k),detail); }
            temple(m,own,723,-96,22,23,7,Granite,detail); temple(m,own,722,-151,22.5,22.5,10,Granite,detail); sphinxBody(m,own,detail);
        }
        if (m.index.empty()) return;
        // From the plane of the map to the axes of the planet, counted from the middle of what is here.
        double x0=1e30, y0=1e30, z0=1e30, x1=-1e30, y1=-1e30, z1=-1e30; for (const auto& p:m.places) { x0=std::min(x0,p.x); x1=std::max(x1,p.x); y0=std::min(y0,p.y); y1=std::max(y1,p.y); z0=std::min(z0,p.z); z1=std::max(z1,p.z); }
        const Vec up=over(a,(x0+x1)/2,(y0+y1)/2), middle=up*(R+(z0+z1)/2), east=normalize(cross({0,1,0},up)), north=cross(up,east); Head h{}; h.middle[0]=middle.x; h.middle[1]=middle.y; h.middle[2]=middle.z; h.points=std::uint32_t(m.points.size()); h.corners=std::uint32_t(m.index.size()); double far=0;
        for (std::size_t k=0;k<m.points.size();++k) { const auto& p=m.places[k]; const Vec v=over(a,p.x,p.y)*(R+p.z)-middle; far=std::max(far,length(v)); auto& o=m.points[k]; o.at[0]=float(v.x); o.at[1]=float(v.y); o.at[2]=float(v.z); const double n[3]{o.n[0]/127.5-1,o.n[1]/127.5-1,o.n[2]/127.5-1}; const Vec w=east*n[0]+north*n[1]+up*n[2]; o.n[0]=std::uint8_t(std::lround(std::clamp(w.x*.5+.5,0.,1.)*255)); o.n[1]=std::uint8_t(std::lround(std::clamp(w.y*.5+.5,0.,1.)*255)); o.n[2]=std::uint8_t(std::lround(std::clamp(w.z*.5+.5,0.,1.)*255)); }
        h.radius=float(far); out.resize(sizeof h+m.points.size()*sizeof(Point)+m.index.size()*4); std::memcpy(out.data(),&h,sizeof h); std::memcpy(out.data()+sizeof h,m.points.data(),m.points.size()*sizeof(Point)); std::memcpy(out.data()+sizeof h+m.points.size()*sizeof(Point),m.index.data(),m.index.size()*4); return;
    }
}

} // namespace genesis::planet::stones

#pragma once
// What stands in the streets of a town and who moves there. Part of Town.h, which includes it where the cell and its helpers are known;
// the same things stand in the same places every time. `Cell::cars` has everything that stands, by the number of its model in
// examples/world/town/street/things.bin (tools/street), `Cell::lanes` the ways of cars and of people on foot; examples/world/Street.h draws both.
//
// Every country has a set of its own (kit()): which cars, lamps, bins, shops, whether wires hang over the street and which side one drives on.
// The map gives lamps, signals, streets, squares and car parks. The rest is likely, not surveyed: no bench or stop here claims to be a real one.
#include "Town.h"
#include <deque>
namespace genesis::town {
/// The order of tools/street/pack: cars first, then what stands.
enum Thing : std::uint8_t { Hatch, Mini, Saloon, Old, Rover, Van, Lorry, Bus, Lamp, Lantern, Signal, Bench, Bin, BenchParis, BinParis, Dumpster, Wheelie, Bollard, BollardParis, Bicycle, Rack, Shelter, StopPole, SignPost, Cabinet,
    Manhole, Grate, Morris, Kiosk, Postbox, Hydrant, Vending, Pole, Wire, CafeTable, CafeChair, Parasol, Planter, Cone, Bags, Blade, Board, SignalArm, Scooter, TreeGrate, Railing, RailingHigh, Hoops, Hedge, Flowers, kThings, Kerb=kThings };      // Kerb: no model, examples/world/Cities.h draws it; paint: twentieths of a metre, whether it sinks at its ends (1, 2)
enum Kit : std::uint8_t { Europe, France, Russia, America, Japan, Britain, Africa, Asia, kKits };
inline constexpr int kStreetPictures=12;            // cars, plates, road signs, shops, posters: tools/street/signs.py
inline constexpr bool kGlazed[kThings]{true,true,true,true,true,true,true,true,false,false,false,false,false,false,false,false,false,false,false,false,false,true};
/// Length and width of the cars.
inline constexpr float kCars[Lamp][2]{{4.12f,1.78f},{3.54f,1.64f},{4.72f,1.83f},{4.12f,1.61f},{4.62f,1.9f},{5.6f,2.02f},{7.2f,2.4f},{12.f,2.55f}};

inline Kit kit(double lat, double lon) {
    const auto in=[&](double a, double b, double c, double d) { return lat>a && lat<b && lon>c && lon<d; };
    if (in(49.9,61,-11,1.8)) return Britain;
    if (in(42.3,51.1,-5,7.6)) return France;
    if (in(24,72,-170,-52)) return America;
    if (in(30,45.6,129.4,146)) return Japan;
    if (in(41,82,27.5,180) && !(lat<43.5 && lon<37) && !(lat<48 && lon>60)) return Russia;
    if (in(-36,34,-18,43)) return Africa;
    if (in(34,72,-25,45)) return Europe;
    return Asia;
}
/// Where one drives on the left.
inline bool leftHand(double lat, double lon) {
    const auto in=[&](double a, double b, double c, double d) { return lat>a && lat<b && lon>c && lon<d; };
    return kit(lat,lon)==Britain || kit(lat,lon)==Japan || in(-48,-9,110,180) || in(-12,7,95,120) || in(5.6,20.5,97.3,105.7) || in(5,28,68,92) || in(24,37,61,75) || in(-36,-8,11,41) || in(-5,4.5,29.5,42) || in(35.5,35.8,14,14.6) || in(34.5,35.8,32,34.7);
}

/// A piece of the way of cars or walkers. Who is on it follows from the clock alone (examples/world/Street.h, class Moving): pieces of one way
/// lie in different meshes and still agree. Metres along the way: `s` where the piece begins, `run` its length, `from` and `next`, `after` the
/// stop line behind it and the lengths of the two stretches from there on; a stretch goes from one stop line to the next.
struct Lane { float at[3]; std::int8_t ahead[4], up[4]; float s, run, turn, from, next, after; std::uint32_t id; std::uint16_t count[2]; std::uint8_t phase, kit, way, most; };      // phase: bits for the three stop lines; 128: people on foot; most: cars in one green, or people times 8 on the whole way, and then count[0] is how far they spread to each side, tenths of a metre

namespace detail {
struct Course { Point at; float dx=1, dy=0; std::int32_t road=-1; float along=0; Lane lane{}; };      // road: of a bridge, whose deck carries it

/// What covers the ground of a cell, half to one metre and a half a point.
class Floor {
public:
    static constexpr int N=2048; enum : std::uint8_t { House=1, Square=2, Drive=4, Wet=8, Green=16 };
    explicit Floor(const Cell& c) : unit_(c.metres/kUnit), what_(std::size_t(N)*N,0) {
        for (const auto& h:c.houses) if (h.low<3) fill(h.rings,House);
        for (const auto& a:c.patches) if (a.kind==Plaza) fill(a.rings,Square); else if (a.kind==Water) fill(a.rings,Wet); else if (a.kind==Lawn || a.kind==Wood_ || a.kind==Pitch || a.kind==Playground) fill(a.rings,Green);
        for (const auto& r:c.roads) if (r.way<=Service && !r.tunnel && !r.bridge) for (std::size_t i=1;i<r.line.size();++i) band(r.line[i-1],r.line[i],r.wide*.5);
    }
    std::uint8_t at(double x, double y) const { const int i=int(std::floor(x*kQ)), j=int(std::floor(y*kQ)); return i<0 || j<0 || i>=N || j>=N ? 0 : what_[std::size_t(j)*N+std::size_t(i)]; }
    /// Whether a circle of so many metres is free of `mask`.
    bool free(double x, double y, double metres, std::uint8_t mask) const { const double e=metres/unit_; if (at(x,y)&mask) return false; for (int k=0;k<8;++k) if (at(x+std::cos(k*.7854)*e,y+std::sin(k*.7854)*e)&mask) return false; return true; }
private:
    static constexpr double kQ=double(N)/kUnit; double unit_; std::vector<std::uint8_t> what_;
    void fill(const std::vector<Ring>& rings, std::uint8_t v) {
        int y0=N, y1=-1; for (const auto& r:rings) for (const auto& p:r) y0=std::min(y0,int(p.y*kQ)), y1=std::max(y1,int(p.y*kQ)); std::vector<double> x;
        for (int j=std::max(y0,0);j<=std::min(y1,N-1);++j) { const double y=(j+.5)/kQ; x.clear(); for (const auto& r:rings) for (std::size_t i=0,k=r.size()-1;i<r.size();k=i++) if ((r[i].y>y)!=(r[k].y>y)) x.push_back(double(r[k].x-r[i].x)*(y-r[i].y)/(r[k].y-r[i].y)+r[i].x); std::sort(x.begin(),x.end());
            for (std::size_t i=0;i+1<x.size();i+=2) for (int k=std::max(int(x[i]*kQ),0);k<=std::min(int(x[i+1]*kQ),N-1);++k) what_[std::size_t(j)*N+std::size_t(k)]|=v; }
    }
    void band(Point a, Point b, double half) {
        const double w=half/unit_*kQ, ax=a.x*kQ, ay=a.y*kQ, dx=(b.x-a.x)*kQ, dy=(b.y-a.y)*kQ, l=std::max(dx*dx+dy*dy,1e-9);
        for (int j=std::max(int(std::min(ay,ay+dy)-w),0);j<=std::min(int(std::max(ay,ay+dy)+w),N-1);++j) for (int i=std::max(int(std::min(ax,ax+dx)-w),0);i<=std::min(int(std::max(ax,ax+dx)+w),N-1);++i) { const double t=std::clamp(((i+.5-ax)*dx+(j+.5-ay)*dy)/l,0.,1.); if (std::hypot(ax+dx*t-i-.5,ay+dy*t-j-.5)<=w) what_[std::size_t(j)*N+std::size_t(i)]|=Drive; }
    }
};
inline bool traffic(const Road& r) { return r.way>=Motorway && r.way<=Living && !r.earth && !r.tunnel && !r.strip && !r.crossing; }
inline bool walks(const Road& r) { return r.way>=Primary && r.way<=Living && !r.link && !r.earth && !r.tunnel && !r.strip; }

/// The map tells the class of a street, not how wide it is. Between houses that stand close the carriageway gives way to the pavements.
inline void fit(Cell& c) {
    const Floor floor(c); const double unit=c.metres/kUnit; std::vector<double> half;
    for (auto& r:c.roads) { if (!walks(r) || r.bridge || r.way<Secondary) continue; half.clear(); int all=0;
        for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<4) continue; const double ux=(b.x-a.x)/l, uy=(b.y-a.y)/l;
            for (double t=2;t<l;t+=5) { const double x=a.x+ux*t, y=a.y+uy*t; if (floor.at(x,y)&Floor::House) continue; ++all; double side[2]{99,99};
                for (int k=0;k<2;++k) for (double e=1;e<9;e+=.5) if (floor.at(x-uy*e*(k ? 1 : -1),y+ux*e*(k ? 1 : -1))&Floor::House) { side[k]=e; break; }
                if (side[0]<99 && side[1]<99) half.push_back(std::min(side[0],side[1])); } }
        if (half.size()<2 || double(half.size())<all*.3) continue; std::nth_element(half.begin(),half.begin()+std::ptrdiff_t(half.size()/3),half.end()); const double h=half[half.size()/3], pave=std::clamp(h*.40,.8,2.1);
        const double wide=std::max(2.8,2*(h-pave)); if (wide<r.wide) r.wide=float(std::lround(wide*5)*.2); }
}

/// Where streets meet, and the way of the widest one there: signals and the cars agree about who has green.
class Joints {
public:
    struct Joint { Point at; float wide=0, dx=1, dy=0; int arms=0; };
    explicit Joints(const Cell& c) : unit_(c.metres/kUnit) {
        std::unordered_map<std::uint64_t,Joint> met;
        for (const auto& r:c.roads) if (traffic(r)) for (std::size_t i=0;i<r.line.size();++i) { auto& m=met[id(r.line[i])]; m.at=r.line[i]; m.arms+=i && i+1<r.line.size() ? 2 : 1; if (r.wide>m.wide) { const Point a=r.line[i ? i-1 : 0], b=r.line[i ? i : 1]; const double l=std::max(std::hypot(b.x-a.x,b.y-a.y),1e-9); m.wide=r.wide; m.dx=float((b.x-a.x)/l); m.dy=float((b.y-a.y)/l); } }
        for (const auto& [k,m]:met) if (m.arms>2) { all_[k]=m; near_[cell(m.at.x>>9,m.at.y>>9)].push_back(m); }
    }
    static std::uint64_t id(Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); }
    const Joint* at(Point p) const { const auto i=all_.find(id(p)); return i==all_.end() ? nullptr : &i->second; }
    const Joint* near(double x, double y, double metres) const {
        const int r=1+int(metres/unit_)/512, i=int(std::floor(x))>>9, j=int(std::floor(y))>>9; const Joint* o=nullptr; double best=metres/unit_;
        for (int b=j-r;b<=j+r;++b) for (int a=i-r;a<=i+r;++a) if (const auto k=near_.find(cell(a,b)); k!=near_.end()) for (const auto& p:k->second) if (const double d=std::hypot(p.at.x-x,p.at.y-y); d<best) best=d, o=&p;
        return o; }
    static int phase(const Joint& j, double dx, double dy) { return std::fabs(j.dx*dx+j.dy*dy)>.7071 ? 0 : 1; }
private:
    static std::uint32_t cell(int i, int j) { return std::uint32_t(j)<<16|std::uint32_t(i&0xffff); }
    double unit_; std::unordered_map<std::uint64_t,Joint> all_; std::unordered_map<std::uint32_t,std::vector<Joint>> near_;
};

/// Everything that stands, and the ways of those who move.
class Streets {
public:
    explicit Streets(Cell& c) : c_(c), unit_(c.metres/kUnit), floor_(c), joints_(c), kit_(kit(c.lat,c.lon)), left_(leftHand(c.lat,c.lon)) {}
    void grow() { near(); parks(); lamps(); signals(); for (const auto& r:c_.roads) { if (traffic(r) || (r.way==Service && r.wide>=4)) kerbs(r); if (walks(r) && !r.bridge) { pavement(r); stones(r); } else if ((r.way==Pedestrian || r.way==Footway) && !r.crossing && !r.bridge && !r.tunnel && !r.earth) path(r); } fronts(); wires(); drives(); walkers(); }
private:
    Cell& c_; double unit_; Floor floor_; Joints joints_; Kit kit_; bool left_;
    struct Side { Point a, b; const Road* road; };
    std::unordered_map<std::uint32_t,std::vector<Side>> sides_; std::unordered_map<std::uint32_t,std::vector<Point>> taken_; struct Parked { Point at; double dx, dy; }; std::unordered_map<std::uint32_t,std::vector<Parked>> parked_;
    static std::uint32_t box(int i, int j) { return std::uint32_t(j)<<16|std::uint32_t(i&0xffff); }
    static bool inside(double x, double y) { return x>=0 && y>=0 && x<kUnit && y<kUnit; }
    static std::uint32_t hash(double x, double y, std::uint32_t s=0) { return mix(std::uint32_t(std::int32_t(x))*31u+std::uint32_t(std::int32_t(y))*7919u+s*104729u); }

    void near() { for (const auto& r:c_.roads) if (r.way<=Pedestrian && !r.tunnel) for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; for (int y=std::min(a.y,b.y)>>9;y<=std::max(a.y,b.y)>>9;++y) for (int x=std::min(a.x,b.x)>>9;x<=std::max(a.x,b.x)>>9;++x) sides_[box(x,y)].push_back({a,b,&r}); } }
    /// The nearest street: metres from its edge, the way towards it.
    struct Nearest { const Road* road=nullptr; double edge=1e9, dx=0, dy=0, ux=1, uy=0; };
    Nearest street(double x, double y, double reach, bool carriage) const {
        Nearest o; const int r=1+int(reach/unit_)/512, i=int(std::floor(x))>>9, j=int(std::floor(y))>>9;
        for (int b=j-r;b<=j+r;++b) for (int a=i-r;a<=i+r;++a) if (const auto k=sides_.find(box(a,b)); k!=sides_.end()) for (const auto& s:k->second) { if (carriage && s.road->way>Service) continue;
            const double dx=s.b.x-s.a.x, dy=s.b.y-s.a.y, l=std::max(dx*dx+dy*dy,1e-9), t=std::clamp(((x-s.a.x)*dx+(y-s.a.y)*dy)/l,0.,1.), ex=s.a.x+dx*t-x, ey=s.a.y+dy*t-y, d=std::hypot(ex,ey), e=d*unit_-s.road->wide*.5; if (e<o.edge && e<reach) o={s.road,e,ex/std::max(d,1e-9),ey/std::max(d,1e-9),dx/std::sqrt(l),dy/std::sqrt(l)}; }
        return o; }
    /// Two things do not stand in one place.
    bool room(double x, double y, double metres) {
        const int i=int(std::floor(x))>>9, j=int(std::floor(y))>>9; for (int b=j-1;b<=j+1;++b) for (int a=i-1;a<=i+1;++a) if (const auto k=taken_.find(box(a,b)); k!=taken_.end()) for (const auto& p:k->second) if (std::hypot(p.x-x,p.y-y)*unit_<metres) return false; return true; }
    void put(double x, double y, double dx, double dy, Thing kind, std::uint32_t seed, Color paint={}) {
        if (!inside(x,y)) return; const double l=std::max(std::hypot(dx,dy),1e-9); Car o; o.at={std::int32_t(x),std::int32_t(y)}; o.dx=float(dx/l); o.dy=float(dy/l); o.kind=kind; o.paint=paint; o.seed=std::uint8_t(seed); o.kit=kit_; c_.cars.push_back(o); taken_[box(o.at.x>>9,o.at.y>>9)].push_back(o.at); }
    /// On a pavement: off the carriageway, out of the houses, not on another thing.
    bool set(double x, double y, double dx, double dy, Thing kind, std::uint32_t seed, double wide=.35, Color paint={}) { if (!floor_.free(x,y,wide,Floor::House|Floor::Drive|Floor::Wet) || !room(x,y,wide*2)) return false; put(x,y,dx,dy,kind,seed,paint); return true; }
    static Color tile(int n) { return {std::uint8_t(n),0,0}; }

    /// The stone along a carriageway, piece by piece, sunk where cars drive over it.
    void stones(const Road& r) {
        struct Mark { double x, y; bool good, bend; };
        for (const double side:{-1.,1.}) { std::vector<Mark> l;
            for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const double n=std::hypot(b.x-a.x,b.y-a.y)*unit_; if (n<.05) continue; const double ux=(b.x-a.x)/n, uy=(b.y-a.y)/n, e=r.wide*.5*side; const int m=std::max(1,int(std::ceil(n)));
                for (int k=0;k<=m;++k) { const double t=n*k/m, x=a.x+ux*t-uy*e, y=a.y+uy*t+ux*e; const auto* j=joints_.near(x,y,14); l.push_back({x,y,inside(x,y) && !(floor_.at(x-uy*.4*side,y+ux*.4*side)&(Floor::Drive|Floor::Wet)) && !(j && std::hypot(j->at.x-x,j->at.y-y)*unit_<j->wide*.5+1.2+r.wide*.2),k==0}); } }
            for (std::size_t i=0;i<l.size();) { if (!l[i].good) { ++i; continue; } std::size_t end=i; while (end+1<l.size() && l[end+1].good) ++end;
                for (std::size_t from=i;from<end;) { std::size_t to=from+1; while (to<end && to-from<4 && !l[to].bend) ++to; const auto &p=l[from], &q=l[to]; const double n=std::hypot(q.x-p.x,q.y-p.y)*unit_;
                    if (n>.3) { Car o; o.at={std::int32_t(std::lround((p.x+q.x)*.5)),std::int32_t(std::lround((p.y+q.y)*.5))}; o.dx=float(-(q.x-p.x)*unit_/n*side); o.dy=float(-(q.y-p.y)*unit_/n*side); o.kind=Kerb; o.kit=kit_; o.seed=std::uint8_t(hash(o.at.x,o.at.y));       // the pavement is on the left of it
                        const int head=side>0 ? 2 : 1; o.paint={std::uint8_t(std::clamp<long>(std::lround(n*20),1,255)),std::uint8_t((from==i ? head : 0)|(to==end ? 3-head : 0)),0}; c_.cars.push_back(o); }
                    from=to; }
                i=end+1; } }
    }

    // ---- cars that stand
    Color coat(std::uint32_t s, bool van) const {
        static constexpr std::uint32_t kPaint[24]={0xe4e5e2,0xdcddda,0xd4d5d3,0xeceae4,0x101113,0x17181a,0x1c1d20,0x232529,0x3a3d40,0x5c6066,0x74787c,0x8c9094,0xa4a8ac,0xb4b7ba,0x1c2c4a,0x22375e,0x3f6a94,0x47101a,0x5e1622,0x2c4034,0x5a4a38,0x82745e,0x33383a,0x6c8c9a};
        const int k=int(chance(s)*24); return detail::paint(hex(van && chance(s^3)<.72f ? 0xe0e1e0 : kPaint[kit_==Japan && chance(s^7)<.3f ? k&3 : k]),.80f); }
    Thing body(std::uint32_t s, bool moving) const {
        static constexpr float kShare[kKits][5]{{.40f,.57f,.72f,.75f,.92f},{.42f,.64f,.72f,.75f,.90f},{.22f,.27f,.61f,.75f,.95f},{.10f,.13f,.51f,.55f,.95f},{.22f,.64f,.80f,.82f,.90f},{.44f,.64f,.76f,.79f,.94f},{.18f,.26f,.68f,.80f,.90f},{.26f,.42f,.72f,.78f,.94f}};
        if (moving) { const float k=chance(s^0x77); if (k<.05f) return Lorry; }
        const float k=chance(s); int i=0; while (i<5 && k>kShare[kit_][i]) ++i; return Thing(i); }
    void stand(double x, double y, double dx, double dy, std::uint32_t s) {
        if (!inside(x,y)) return; for (const double e:{-2.2,0.,2.2}) if (floor_.at(x+dx*e/unit_,y+dy*e/unit_)&(Floor::House|Floor::Square)) return;
        // Never one car in another where two streets meet.
        const int gx=int(std::floor(x))>>9, gy=int(std::floor(y))>>9; for (int b=gy-1;b<=gy+1;++b) for (int a=gx-1;a<=gx+1;++a) if (const auto at=parked_.find(box(a,b)); at!=parked_.end()) for (const auto& [p,ox,oy]:at->second) { const double ex=(x-p.x)*unit_, ey=(y-p.y)*unit_, d=std::hypot(ex,ey), same=std::fabs(dx*ox+dy*oy); if (d<(same>.95 ? 2.3 : 5.8) || (same>.95 && d<5.6 && std::fabs(ex*dy-ey*dx)<1.7)) return; }
        parked_[box(gx,gy)].push_back({{std::int32_t(x),std::int32_t(y)},dx,dy});
        const Thing k=body(s,false); const double turn=(chance(s^5)-.5)*.05; double ax=dx-dy*turn, ay=dy+dx*turn; if (chance(s^9)<(kit_==America || kit_==Japan ? .03f : kit_==Europe ? .07f : kit_==Britain ? .35f : .2f)) ax=-ax, ay=-ay;
        put(x,y,ax,ay,k,s>>8,coat(s^17,k==Van)); }
    /// A street too narrow for two rows of cars has one: on which side of its line; 0 where both kerbs are taken.
    static double row(const Road& r) { return r.wide>=6.4 ? 0 : hash(r.line[0].x,r.line[0].y,77)&1 ? 1 : -1; }
    void kerbs(const Road& r) {
        if (r.bridge || r.crossing || r.link || !(r.way==Secondary || r.way==Tertiary || r.way==Residential || r.way==Unclassified || r.way==Living || r.way==Service)) return;
        const float want=r.way==Service ? .22f : r.way==Secondary ? .25f : r.way==Tertiary ? .42f : kit_==Japan ? .10f : .62f;
        const double only=r.way==Service ? 0 : row(r); if (only!=0 && (r.wide<4 || r.way<Residential)) return;
        along(r,3,6.1,[&](double x, double y, double ux, double uy, double) { for (const double side:{-1.,1.}) { if (side==-only) continue;
            const std::uint32_t k=hash(x*7,y*13,side>0), block=hash(int(x)>>10,int(y)>>10,side>0); if (chance(k)>want*(.45f+1.1f*chance(block)) || joints_.near(x,y,11)) continue;
            const double off=(r.wide*.5-(r.wide>=6.4 || only!=0 ? 1.05 : .35))*side/unit_, way=left_ ? -side : side; stand(x-uy*off,y+ux*off,ux*way,uy*way,mix(k^0x51)); } });
    }
    void parks() {
        for (const auto& a:c_.patches) if (a.kind==Parking && !a.rings.empty() && a.rings[0].size()>2) {
            const auto& o=a.rings[0]; double best=0, ux=1, uy=0, x0=1e18, x1=-1e18, y0=1e18, y1=-1e18; for (std::size_t i=0;i<o.size();++i) { const Point p=o[i], n=o[(i+1)%o.size()]; const double l=std::hypot(n.x-p.x,n.y-p.y); if (l>best) best=l, ux=(n.x-p.x)/l, uy=(n.y-p.y)/l; }
            for (const auto& p:o) { const double u=p.x*ux+p.y*uy, v=-p.x*uy+p.y*ux; x0=std::min(x0,u); x1=std::max(x1,u); y0=std::min(y0,v); y1=std::max(y1,v); }
            const auto in=[&](double x, double y) { bool b=false; for (const auto& r:a.rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) if ((r[i].y>y)!=(r[j].y>y) && x<double(r[j].x-r[i].x)*(y-r[i].y)/(r[j].y-r[i].y)+r[i].x) b=!b; return b; };
            const double bay=2.6/unit_, deep=2.6/unit_; const float share=.35f+.5f*chance(mix(std::uint32_t(o[0].x*3+o[0].y))); int row=0;
            for (double v=y0+deep;v<y1-deep*.6 && row<200;v+=(row&1 ? 11.8 : 5.3)/unit_,++row) for (double u=x0+bay*.6;u<x1-bay*.4;u+=bay) {      // two rows back to back, then a lane
                const double x=u*ux-v*uy, y=u*uy+v*ux; const std::uint32_t k=mix(std::uint32_t(int(x))*31u+std::uint32_t(int(y))); if (chance(k)>share) continue; const double e=2.4/unit_, w=1/unit_;
                if (!in(x-uy*e+ux*w,y+ux*e+uy*w) || !in(x+uy*e-ux*w,y-ux*e-uy*w)) continue; const double way=row&1 ? -1 : 1; stand(x,y,-uy*way,ux*way,mix(k^9)); }
        }
    }
    /// Every `step` metres of a line: the place, the way (in units of the cell), metres from its start.
    template <class F> void along(const Road& r, double first, double step, F&& f) const {
        double s=first, all=0; for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy)*unit_; if (l<.01) continue;
            for (;s<l;s+=step) f(r.line[i-1].x+dx*s/l,r.line[i-1].y+dy*s/l,dx/l*unit_,dy/l*unit_,all+s); s-=l; all+=l; } }

    // ---- what the map knows
    void lamps() {
        const bool old=kit_==France && habit(c_.lat,c_.lon).palette==1;
        for (Point p:c_.lamps) { if (!inside(p.x,p.y)) continue; double x=p.x, y=p.y; const auto s=street(x,y,40,true); if (s.road && s.edge<.35) { x-=s.dx*(.5-s.edge)/unit_; y-=s.dy*(.5-s.edge)/unit_; if (const auto t=street(x,y,3,true); t.road && t.edge<.15) continue; }
            const auto k=hash(int(x)>>11,int(y)>>11); const bool foot=floor_.at(x,y)&(Floor::Square|Floor::Green) || !s.road || s.edge>5; put(x,y,s.road ? s.dx : 1,s.road ? s.dy : 0,(foot && kit_!=Japan) || (old && s.road->way>Secondary) || chance(k)<.10f ? Lantern : Lamp,k); }
    }
    void signals() {
        for (const auto& p:c_.signals) if (inside(p.x,p.y)) {       // the map has them in the middle of the road: they stand at its edge
            const auto s=street(p.x,p.y,1,true); if (!s.road || s.edge>-s.road->wide*.3 || s.road->way>Living) continue; const auto* j=joints_.near(p.x,p.y,34); const int phase=j ? Joints::phase(*j,s.ux,s.uy) : 0;
            const double jx=j ? j->at.x-p.x : 0, jy=j ? j->at.y-p.y : 0, off=(s.road->wide*.5+.6)/unit_;
            for (const double e:{-1.,1.}) {         // e: which way the cars go that look at it
                if (j && std::hypot(jx,jy)*unit_>4 && (jx*s.ux+jy*s.uy)*e<0) continue;                  // behind the crossing nobody needs one
                const double ux=s.ux*e, uy=s.uy*e, side=left_ ? -1 : 1; double x=p.x-uy*off*side, y=p.y+ux*off*side;
                if (kit_==America) { x+=ux*(j ? 14 : 0)/unit_; y+=uy*(j ? 14 : 0)/unit_; if (floor_.at(x,y)&(Floor::House|Floor::Drive)) continue; put(x,y,uy*side,-ux*side,SignalArm,std::uint32_t(phase),{0,0,0}); }
                else put(x,y,-ux,-uy,Signal,std::uint32_t(phase),{0,0,0}); } }
    }

    // ---- what is likely there
    void pavement(const Road& r) {
        const bool main=r.way<=Tertiary; const std::uint32_t name=hash(r.line[0].x,r.line[0].y,5);
        for (const double side:{-1.,1.}) {
            const auto at=[&](double x, double y, double ux, double uy, double off) { return std::pair{x-uy*off*side/unit_,y+ux*off*side/unit_}; }; const double edge=r.wide*.5;
            along(r,2.5+chance(name)*3,5,[&](double x, double y, double ux, double uy, double) {
                const auto k=hash(x,y,side>0 ? 3 : 4); const float c=chance(k), d=chance(k^0x5bd1); if (joints_.near(x,y,edge+5)) return; const auto [px,py]=at(x,y,ux,uy,edge+.55); const bool town=!floor_.free(px-uy*4*side/unit_,py+ux*4*side/unit_,6,Floor::House);
                const double fx=uy*side, fy=-ux*side;           // towards the road
                if (!town) { if (main && c<.05f) set(px,py,fx,fy,Bin,k); return; }
                const float busy=main ? 1.f : .5f; const auto pick=[&](float share) { static thread_local float low=0; if (share<0) return low=0, false; const float a=low; low+=share*busy; return c>=a && c<low; }; pick(-1);
                if (pick(.06f)) { set(px,py,fx,fy,kit_==France ? BinParis : Bin,k); return; }
                if (pick(kit_==Japan ? .01f : .045f)) { set(px,py,fx,fy,kit_==France ? BenchParis : Bench,k,.7); return; }
                if (pick(.025f)) { const auto [qx,qy]=at(x,y,ux,uy,edge+2.1); set(qx,qy,fx,fy,Cabinet,k,.5); return; }
                if (pick(kit_==America ? .04f : 0.f)) { set(px,py,fx,fy,Hydrant,k); return; }
                if (pick(kit_==Africa ? 0.f : .012f)) { set(px,py,fx,fy,Postbox,k,.4,paint(hex(std::array<std::uint32_t,8>{0xd8a818,0xe0b010,0x1c4a94,0x1a3c78,0xb41c18,0xa81814,0x888888,0x1c6a3c}[kit_]))); return; }
                if (pick(main && (kit_==France || kit_==Russia || kit_==Africa || kit_==Asia) ? .012f : 0.f)) { const auto [qx,qy]=at(x,y,ux,uy,edge+1.8); if (floor_.free(qx,qy,1.7,Floor::House|Floor::Drive)) set(qx,qy,-fx,-fy,Kiosk,k,1.2); return; }
                if (pick(main && kit_==France ? .012f : 0.f)) { set(px-fx*.5/unit_,py-fy*.5/unit_,fx,fy,Morris,k,.8); return; }
                if (pick(kit_==Britain ? .06f : kit_==Europe ? .03f : 0.f)) { for (int i=0;i<2+int(k&1);++i) { const auto [qx,qy]=at(x+ux*i*.7/unit_,y+uy*i*.7/unit_,ux,uy,edge+2.2); set(qx,qy,fx,fy,Wheelie,k+std::uint32_t(i),.3); } return; }
                if (pick(kit_==Russia || kit_==Asia ? .012f : 0.f)) { const auto [qx,qy]=at(x,y,ux,uy,edge+1.9); set(qx,qy,fx,fy,Dumpster,k,.7); return; }
                if (pick(kit_==America ? .03f : kit_==Africa || kit_==Asia ? .05f : .006f)) { set(px,py,fx,fy,Bags,k,.4); return; }
                if (pick(kit_==Japan || kit_==Asia || kit_==Europe ? .07f : kit_==France || kit_==Britain ? .045f : kit_==Africa ? 0.f : .015f)) {    // a stand with bicycles, or one at a post
                    const int n=1+int(d*6); for (int i=0;i<n;++i) { const double e=(i-n*.5)*.62/unit_, turn=(chance(k^std::uint32_t(i*77+5))-.5)*.3; if (chance(k^std::uint32_t(i*31))<.75f) { const auto [qx,qy]=at(x+ux*e,y+uy*e,ux,uy,edge+1.15); if (floor_.free(qx,qy,.6,Floor::House|Floor::Drive)) put(qx,qy,fx-fy*turn,fy+fx*turn,Bicycle,k+std::uint32_t(i),paint(hex(std::array<std::uint32_t,8>{0x15171a,0x7a1c1a,0x1f4a76,0xc9c8c2,0x2f5a40,0x55585c,0x18a090,0x30343a}[((k>>3)+std::uint32_t(i))&7]))); } }
                    if (n>2) { const auto [qx,qy]=at(x,y,ux,uy,edge+.95); put(qx,qy,fx,fy,Rack,k,paint(hex(0x8a8d90))); } return; }
                if (pick(kit_==France || kit_==Asia ? .06f : kit_==Africa ? .05f : .008f)) { const int n=2+int(d*4); for (int i=0;i<n;++i) { const double e=(i-n*.5)*.85/unit_, turn=(chance(k^std::uint32_t(i*77+5))-.5)*.35; const auto [qx,qy]=at(x+ux*e,y+uy*e,ux,uy,edge+1.2); if (floor_.free(qx,qy,.7,Floor::House|Floor::Drive)) put(qx,qy,fx-fy*turn,fy+fx*turn,Scooter,k+std::uint32_t(i),coat(k+std::uint32_t(i)*9,false)); } return; }
                if (pick(.008f)) { for (int i=0;i<3;++i) { const auto [qx,qy]=at(x+ux*i*1.4/unit_,y+uy*i*1.4/unit_,ux,uy,edge-.25); put(qx,qy,fx,fy,Cone,k+std::uint32_t(i)); } return; }
                if (pick(.05f)) { const double way=(left_ ? -side : side); set(px,py,-ux*way,-uy*way,SignPost,k,.2,tile(kit_*8+(d<.45f ? 3 : d<.8f ? 2 : 4))); return; } });
            // Posts that keep cars off, along whole blocks.
            if (kit_==France || kit_==Britain || kit_==Europe) along(r,3,1.6,[&](double x, double y, double ux, double uy, double s) { const auto block=hash(name,int(s/26),side>0); if (chance(block)>(kit_==France ? .45f : .12f) || joints_.near(x,y,edge+2.2)) return; const auto [px,py]=at(x,y,ux,uy,edge+.32); if (floor_.free(px,py,.25,Floor::House|Floor::Drive) && room(px,py,.9)) put(px,py,uy*side,-ux*side,kit_==France ? BollardParis : Bollard,block); });
            // The signs at a crossing: who gives way, where one may not go in; the stop of the bus.
            if (r.wide>=4) for (const bool end:{false,true}) { const Point q=end ? r.line.back() : r.line.front(); const auto* j=joints_.at(q); if (!j || j->arms<3) continue; const std::size_t n=r.line.size(); const Point b=end ? r.line[n-2] : r.line[1]; const double l=std::hypot(b.x-q.x,b.y-q.y); if (l*unit_<14) continue; const double ux=(b.x-q.x)/l, uy=(b.y-q.y)/l;       // away from the crossing
                if ((left_ ? -1 : 1)!=side) continue; const auto k=hash(q.x,q.y,std::uint32_t(end)+17); const double go=(j->wide*.5+3.2)/unit_, off=(edge+.5)/unit_; const double x=q.x+ux*go+uy*off*side, y=q.y+uy*go-ux*off*side;        // on the right of who comes to it
                if (r.wide<j->wide-.5) set(x,y,ux,uy,SignPost,k,.2,tile(kit_*8+(chance(k)<.6f ? 0 : chance(k)<.8f ? 5 : 6))); else if (chance(k)<.3f) set(x,y,ux,uy,SignPost,k,.2,tile(kit_*8+6)); }
        }
        if (main && r.way>=Primary) along(r,60+chance(name)*120,340,[&](double x, double y, double ux, double uy, double) { const double side=chance(hash(x,y))<.5f ? -1 : 1, e=r.wide*.5; if (joints_.near(x,y,22)) return; const double fx=uy*side, fy=-ux*side, qx=x-uy*(e+1.6)*side/unit_, qy=y+ux*(e+1.6)*side/unit_; const auto k=hash(x,y,9);
            if (floor_.free(qx,qy,2.1,Floor::House|Floor::Drive) && kit_!=Africa && kit_!=Japan) put(qx,qy,fx,fy,Shelter,k,tile(int(k&15))); const double px=x+(ux*3.1-uy*(e+.5)*side)/unit_, py=y+(uy*3.1+ux*(e+.5)*side)/unit_; set(px,py,fx,fy,StopPole,k,.2,tile(kit_*8+7)); });
        // Iron in the road: covers along one lane, gutters at the kerb.
        along(r,9+chance(name)*20,31,[&](double x, double y, double ux, double uy, double) { const auto k=hash(x,y,11); const double e=(chance(k)<.5f ? 0.15 : r.wide*.22*(k&2 ? 1 : -1))/unit_; put(x-uy*e,y+ux*e,ux,uy,Manhole,k); });
        along(r,5+chance(name^9)*15,27,[&](double x, double y, double ux, double uy, double) { for (const double side:{-1.,1.}) if (!joints_.near(x,y,r.wide*.5+3)) put(x-uy*(r.wide*.5-.22)*side/unit_,y+ux*(r.wide*.5-.22)*side/unit_,uy*side,-ux*side,Grate,0); });
    }
    /// Paths of parks and streets without cars: benches, bins.
    void path(const Road& r) {
        along(r,14,17,[&](double x, double y, double ux, double uy, double) { const auto k=hash(x,y,21); if (chance(k)>.40f) return; const double side=k&64 ? 1 : -1, e=(r.wide*.5+(r.way==Pedestrian ? -.9 : .6))*side/unit_, px=x-uy*e, py=y+ux*e; if (floor_.at(px,py)&Floor::Square && chance(k^3)<.7f) return;
            if (r.way==Pedestrian && chance(k^7)<.3f) { set(px,py,uy*side,-ux*side,Planter,k,.55); return; }
            if (set(px,py,uy*side,-ux*side,kit_==France ? BenchParis : Bench,k,.7) && k&128) set(px+ux*1.6/unit_,py+uy*1.6/unit_,uy*side,-ux*side,kit_==France ? BinParis : Bin,k,.3); });
    }
    /// Along the walls: signs that stick out, tables of cafes, machines.
    void fronts() {
        for (const auto& h:c_.houses) { if (h.low>1 || h.use==Shed || h.use==Canopy || h.use==Temple || h.use==Works || h.area<60 || h.rings.empty() || (h.use==House && kit_!=France && kit_!=Britain) || h.bare) continue;
            const auto& o=h.rings[0]; for (std::size_t i=0;i<o.size();++i) { const Point a=o[i], b=o[(i+1)%o.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit_; if (l<5) continue; const double ux=(b.x-a.x)/l*unit_, uy=(b.y-a.y)/l*unit_; double nx=-uy, ny=ux; const double mx=(a.x+b.x)*.5, my=(a.y+b.y)*.5;
                if (floor_.at(mx+nx*1.8/unit_,my+ny*1.8/unit_)&Floor::House) nx=-nx, ny=-ny; if (floor_.at(mx+nx*1.8/unit_,my+ny*1.8/unit_)&Floor::House) continue;
                const auto s=street(mx+nx*1.5/unit_,my+ny*1.5/unit_,9,false); if (!s.road || (s.dx*nx+s.dy*ny)<.5) continue; const auto way=s.road->way; const bool foot=way==Pedestrian; if (way==Service || way<=Trunk) continue;
                const float shops=h.use==Shop ? .9f : foot ? .8f : way<=Secondary ? .62f : way==Tertiary ? .5f : .16f;
                const double deep=s.edge+1.5;           // from the wall to the kerb
                for (double t=2+chance(hash(a.x,a.y))*4;t<l-1.5;t+=7.5) { const double x=a.x+ux*t/unit_, y=a.y+uy*t/unit_; const auto k=hash(x,y,31); const float c=chance(k); if (c>shops) continue; const int what=int(chance(k^0x33)*8); const auto at=[&](double u, double v) { return std::pair{x+(ux*u+nx*v)/unit_,y+(uy*u+ny*v)/unit_}; };
                    if (chance(k^0x71)<(kit_==Japan || kit_==Asia ? .85f : .5f)) { const auto [px,py]=at(0,.02); put(px,py,nx,ny,Blade,k,tile(kit_*8+what)); if ((kit_==Japan || kit_==Asia) && chance(k^0x91)<.4f) { const auto [qx,qy]=at(1.6,.02); put(qx,qy,nx,ny,Blade,k,tile(kit_*8+((what+3)&7))); } }
                    if (kit_==Japan && chance(k^0x17)<.22f) { const auto [px,py]=at(-1.5,.42); set(px,py,nx,ny,Vending,k,.4,paint(hex(std::array<std::uint32_t,4>{0xe8e8e6,0xb01c18,0x1c50a0,0x1a1c20}[k>>4&3]))); }
                    // What people put out by a door: tubs with plants, a bicycle against the wall, sacks and crates in the evening.
                    if (const float out=chance(k^0x59); out<.20f && deep>1.7) { const auto [px,py]=at(2.6,.36); set(px,py,ux,uy,Planter,k,.32); } else if (out<.34f && kit_!=Africa && deep>1.9) { const auto [px,py]=at(-3.2,.34); if (floor_.free(px,py,.25,Floor::House|Floor::Drive) && room(px,py,.9)) put(px,py,ux,uy,Bicycle,k,paint(hex(std::array<std::uint32_t,4>{0x15171a,0x7a1c1a,0x1f4a76,0xc9c8c2}[k>>5&3]))); } else if (out<.38f) { const auto [px,py]=at(3.2,.4); set(px,py,nx,ny,Bags,k,.35); }
                    const bool food=what==1 || what==2 || what==5; if (food && chance(k^0x29)<.7f) { const auto [px,py]=at(1.4,1.1); set(px,py,nx,ny,Board,k,.4); }
                    if (food && (kit_==France || kit_==Europe || foot) && kit_!=Japan && deep>2.6 && std::fabs(c_.lat)<62 && chance(k^0x47)<(kit_==France || foot ? .85f : .5f)) {
                        const int rows=deep>5.5 ? 2 : 1; const Color cloth=paint(hex(std::array<std::uint32_t,6>{0x7a1d22,0x1f4a38,0xd8cfb8,0x22344e,0xb8762a,0xc8c4ba}[(k>>7)%6]));
                        for (int row=0;row<rows;++row) for (int i=0;i<3;++i) { const double u=-2.4+i*1.75, v=1.0+row*1.7; const auto [px,py]=at(u,v); if (u+t<.5 || u+t>l-.5 || !floor_.free(px,py,.5,Floor::House|Floor::Drive) || !room(px,py,.8)) continue; put(px,py,nx,ny,CafeTable,k); for (const double e:{-1.,1.}) { const double turn=(chance(k^(std::uint32_t(i*7+row*3)+(e>0)))-.5)*.7; const auto [qx,qy]=at(u+e*.56,v+turn*.3); put(qx,qy,-ux*e+nx*turn,-uy*e+ny*turn,CafeChair,k); }
                            if (rows==2 && row==1 && i!=1) { const auto [qx,qy]=at(u,v+.1); put(qx,qy,ux,uy,Parasol,k,cloth); } }
                        if (deep>3.4) for (const double e:{-3.6,1.9}) { const auto [px,py]=at(e+.2,1.1); set(px,py,ux,uy,Planter,k,.45); } } } } }
    }
    /// Poles with wires where a country hangs them over the street.
    void wires() {
        if (kit_!=Japan && kit_!=Africa && kit_!=Asia && kit_!=America) return;
        for (const auto& r:c_.roads) if (walks(r) && !r.bridge && (r.way>=Tertiary) && chance(hash(r.line[0].x,r.line[0].y,41))<(kit_==Japan ? .9f : kit_==America ? .25f : .7f)) {
            double lx=0, ly=0; bool have=false; const double side=chance(hash(r.line[0].x,r.line[0].y,42))<.5f ? -1 : 1, e=(r.wide*.5+.45)*side/unit_;
            along(r,4,30,[&](double x, double y, double ux, double uy, double) { const double px=x-uy*e, py=y+ux*e; if (!inside(px,py) || !floor_.free(px,py,.2,Floor::House|Floor::Drive|Floor::Wet)) { have=false; return; } put(px,py,ux,uy,Pole,1);
                if (const double l=std::hypot(px-lx,py-ly)*unit_; have && l<60) put((px+lx)*.5,(py+ly)*.5,px-lx,py-ly,Wire,1,{std::uint8_t(std::lround(l*4)),0,0}); lx=px; ly=py; have=true; }); }
    }

    // ---- who moves
    static constexpr float kCycle=64;           // seconds of the signals
    /// Along a line of points: a piece for every one of its parts, no longer than 9 m.
    struct Knot { double x, y; std::int32_t road; float along, wide=0, off=0, past=0; };      // off: metres to the right of the line, besides the shift of all; past: the same, round the cars that stand in a narrow street
    template <class F> void pieces(const std::vector<Knot>& l, double shift, F&& lane) {
        double s=0; const auto dir=[&](std::size_t i) { const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, n=std::max(std::hypot(dx,dy),1e-9); return std::pair{dx/n,dy/n}; };
        std::vector<std::pair<double,double>> p(l.size()); for (std::size_t i=0;i<l.size();++i) { const auto a=dir(std::max<std::size_t>(i,1)), b=dir(std::min(i+1,l.size()-1)); double nx=-(a.second+b.second), ny=a.first+b.first; const double n=std::hypot(nx,ny); if (n<.3) nx=-a.second, ny=a.first; else { const double g=std::min(2/n,1.6)/n; nx*=g; ny*=g; } const double o=(shift+l[i].off)/unit_; p[i]={l[i].x+nx*o,l[i].y+ny*o}; }
        for (std::size_t i=1;i<l.size();++i) { const double dx=p[i].first-p[i-1].first, dy=p[i].second-p[i-1].second, n=std::hypot(dx,dy)*unit_; if (n<.05) continue; const int m=std::max(1,int(std::ceil(n/9))); double turn=0; if (i+1<l.size()) { const double ex=p[i+1].first-p[i].first, ey=p[i+1].second-p[i].second; turn=std::atan2(dx*ey-dy*ex,dx*ex+dy*ey); }
            for (int k=0;k<m;++k) { const double t=double(k)/m, x=p[i-1].first+dx*t, y=p[i-1].second+dy*t; if (inside(x,y)) { Course q; q.at={std::int32_t(x),std::int32_t(y)}; q.dx=float(dx*unit_/n); q.dy=float(dy*unit_/n); q.road=l[i].road==l[i-1].road || l[i-1].road<0 ? l[i].road : l[i-1].road; q.along=float(l[i-1].along+(l[i].along-l[i-1].along)*t); q.lane.s=float(s+n*t); q.lane.run=float(n/m); q.lane.turn=k+1==m ? float(turn) : 0; q.lane.kit=kit_; lane(q); } }
            s+=n; }
    }
    void drives() {
        // One street after another, straight on over the crossings.
        std::unordered_map<std::uint64_t,std::vector<int>> ends; const auto& roads=c_.roads; const int n=int(roads.size()); std::vector<std::uint8_t> used(std::size_t(n),0), one(std::size_t(n),0);
        for (int i=0;i<n;++i) if (traffic(roads[std::size_t(i)])) { ends[Joints::id(roads[std::size_t(i)].line.front())].push_back(i); ends[Joints::id(roads[std::size_t(i)].line.back())].push_back(i); one[std::size_t(i)]=c_.roads[std::size_t(i)].single=single(roads[std::size_t(i)]); }
        const auto way=[](const Ring& l, bool back, bool end) { const std::size_t m=l.size(); const bool last=back!=end; const Point a=last ? l[m-2] : l[1], b=last ? l[m-1] : l[0]; const double x=b.x-a.x, y=b.y-a.y, q=std::max(std::hypot(x,y),1e-9); return std::pair{x/q,y/q}; };      // out of the line at its end
        std::vector<int> order; for (int i=0;i<n;++i) if (traffic(roads[std::size_t(i)])) order.push_back(i); std::stable_sort(order.begin(),order.end(),[&](int a, int b) { return roads[std::size_t(a)].way<roads[std::size_t(b)].way; });
        for (const int first:order) { if (used[std::size_t(first)]) continue; used[std::size_t(first)]=1; std::deque<std::pair<int,bool>> chain{{first,false}};
            for (const bool end:{true,false}) for (int guard=0;guard<200;++guard) { const auto [r,back]=end ? chain.back() : chain.front(); const auto& l=roads[std::size_t(r)].line; const Point p=back!=end ? l.back() : l.front(); const auto [dx,dy]=way(l,back,end); int best=-1; bool turned=false; double most=.6;
                for (const int k:ends[Joints::id(p)]) if (!used[std::size_t(k)] && one[std::size_t(k)]==one[std::size_t(first)] && std::abs(int(roads[std::size_t(k)].way)-int(roads[std::size_t(first)].way))<3) { const auto& m=roads[std::size_t(k)].line; const bool atFront=Joints::id(m.front())==Joints::id(p), back2=end ? !atFront : atFront; if (one[std::size_t(k)] && back2) continue; const auto [ex,ey]=way(m,false,!atFront); const double c=-(dx*ex+dy*ey); if (c>most) most=c, best=k, turned=back2; }
                if (best<0) break; used[std::size_t(best)]=1; if (end) chain.push_back({best,turned}); else chain.push_front({best,turned}); }
            std::vector<Knot> line; float wide=99; Way kind=Living; for (const auto& [r,back]:chain) { const auto& road=roads[std::size_t(r)]; wide=std::min(wide,road.wide); kind=std::min(kind,road.way); double at=0; std::vector<Knot> part; for (std::size_t i=0;i<road.line.size();++i) { if (i) at+=std::hypot(road.line[i].x-road.line[i-1].x,road.line[i].y-road.line[i-1].y)*unit_; part.push_back({double(road.line[i].x),double(road.line[i].y),road.bridge ? r : -1,float(at),road.wide,0,road.wide<6.4f && road.wide>=4 && road.way>=Residential ? float(-row(road)*.75*(back ? -1 : 1)) : 0.f}); } if (back) std::reverse(part.begin(),part.end()); if (!line.empty()) part.erase(part.begin()); line.insert(line.end(),part.begin(),part.end()); }
            double length=0; for (std::size_t i=1;i<line.size();++i) length+=std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y)*unit_; if (length<(kind<=Secondary ? 60 : 130) || line.size()<2) continue;
            const bool alone=one[std::size_t(first)]; const auto lanes=[&](double w) { Road as; as.wide=float(w); as.single=alone; return lanesOf(as); };
            // The middle of lane k as it is drawn on a street so wide; cars stand along the kerbs of the small ones.
            const auto middle=[&](int k, double w) { const int all=lanes(w); const double lane=(w-.8)/all; k=std::min(k,(alone ? all : std::max(all/2,1))-1); return alone ? (k+.5)*lane-(w-.8)*.5 : (k+.5)*std::min(lane,3.6)*(left_ ? -1 : 1); };
            const int across=alone ? lanes(wide) : std::max(lanes(wide)/2,1); const double edge=wide*.5-(kind>=Secondary && kind<=Living ? 1.95 : 0)-.9; const auto open=[&](int k) { return std::fabs(middle(k,wide))<=edge; };
            bool narrow=alone; for (int k=0;k<across;++k) narrow=narrow && !open(k);
            for (int way2=0;way2<(alone ? 1 : 2);++way2) { if (way2) std::reverse(line.begin(),line.end());
                for (int k=0;k<(narrow ? 1 : across);++k) if (narrow || (!alone && !k) || open(k)) { for (auto& q:line) q.off=narrow ? q.past*(way2 ? -1.f : 1.f) : float(middle(k,q.wide)); course(line,0,kind,length,std::uint32_t(k*2+way2)); } } }
    }
    /// One of two carriageways, or too narrow for two: the map draws it the way it is driven.
    bool single(const Road& r) const {
        if (r.way==Motorway || (r.link && r.way<=Primary)) return true; if (r.wide<(r.way>=Residential ? 6.4f : 4.6f) && r.way>=Tertiary) return true; if (r.way>Secondary) return false;
        const std::size_t i=r.line.size()/2; const Point a=r.line[i-1], b=r.line[i]; const double l=std::max(std::hypot(b.x-a.x,b.y-a.y),1e-9), ux=(b.x-a.x)/l, uy=(b.y-a.y)/l, x=(a.x+b.x)*.5, y=(a.y+b.y)*.5;
        for (const double side:{-1.,1.}) for (double e=r.wide+1;e<34;e+=3) { const auto s=street(x-uy*e*side/unit_,y+ux*e*side/unit_,.1,true); if (s.road && s.road!=&r && s.road->way==r.way && s.ux*ux+s.uy*uy<-.9) return true; }
        return false; }
    void course(const std::vector<Knot>& line, double shift, Way kind, double, std::uint32_t which) {
        static constexpr float kSpeed[Living+1]{0,28,22,13.5f,12.5f,11.5f,8,9,5}; static constexpr float kMany[Living+1]{0,16,14,7,5,3,1,1,1};
        // Stop lines: before the crossings, not within a few metres of the last one.
        struct Stop { double s; int phase; }; std::vector<Stop> stops{{0,0}}; double s=0;
        for (std::size_t i=0;i<line.size();++i) { if (i) s+=std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y)*unit_; if (!i || i+1==line.size() || kind==Motorway) continue; const auto* j=joints_.at({std::int32_t(line[i].x),std::int32_t(line[i].y)}); if (!j) continue; const double dx=line[i].x-line[i-1].x, dy=line[i].y-line[i-1].y, l=std::max(std::hypot(dx,dy),1e-9); const int phase=Joints::phase(*j,dx/l,dy/l);
            if (!phase && j->wide<line_wide(kind)) continue; const double at=s-j->wide*.5-6.2; if (at-stops.back().s<34) continue; stops.push_back({at,phase}); }       // who is on the wider street does not wait at a side street
        const double all=s; if (all-stops.back().s<20) stops.back().s=std::min(stops.back().s,all-20); stops.push_back({all,0}); stops.push_back({all+200,0});
        const std::uint32_t id=hash(line[0].x,line[0].y,which*13+7); double least=1e9; for (std::size_t i=1;i+1<stops.size();++i) least=std::min(least,stops[i].s-stops[i-1].s);
        const int most=std::clamp(int(least/7.4)-1,1,int(kMany[kind])); const float share=kind>=Residential ? .35f : 1.f; if (chance(id^0x5a)>share) return;
        std::vector<std::uint16_t> count{0}; for (std::size_t i=0;i+1<stops.size();++i) { const float w=wait(float(stops[i+1].s-stops[i].s),kSpeed[kind],stops[i].phase,stops[i+1].phase); count.push_back(std::uint16_t(count.back()+std::lround((w+(stops[i].phase-stops[i+1].phase)*kCycle*.5f)/kCycle))); }
        std::size_t k=0; pieces(line,shift,[&](Course& q) { while (k+3<stops.size() && q.lane.s>=stops[k+1].s) ++k; auto& a=q.lane; a.from=float(stops[k].s); a.next=float(stops[k+1].s-stops[k].s); a.after=float(stops[k+2].s-stops[k+1].s); a.id=id; a.count[0]=count[k]; a.count[1]=count[k+1]; a.phase=std::uint8_t(stops[k].phase|stops[k+1].phase<<1|stops[k+2].phase<<2); a.way=kind; a.most=std::uint8_t(most); c_.lanes.push_back(q); });
    }
    static float line_wide(Way k) { return k<=Primary ? 11.f : k==Secondary ? 9.f : k==Tertiary ? 7.f : 5.6f; }
public:
    /// Seconds for a stretch of so many metres from standing to standing, and with the wait for the green at its end.
    static float drive(float length, float speed) { constexpr float a=1.9f, b=2.4f; const float v=std::min(speed,std::sqrt(2*length*a*b/(a+b))); return length/v+v*.5f*(1/a+1/b); }
    static float wait(float length, float speed, int from, int to) { const float t=drive(length,speed)+1.5f, d=kCycle*.5f*float(to-from); return d+kCycle*std::ceil((t-d)/kCycle); }
private:
    void walkers() {
        const auto way=[&](const Road& r, double off, float many, std::uint32_t which) {
            std::vector<Knot> l; double length=0; const auto send=[&] { if (l.size()>1 && length>24) { const std::uint32_t id=hash(l[0].x,l[0].y,which+101); const float n=float(length)*many*(.4f+1.2f*chance(id^0x3c)); if (const int most=int(std::lround(std::min(n*8,255.f))); most>0) pieces(l,0,[&](Course& q) { q.lane.from=0; q.lane.next=float(length); q.lane.after=0; q.lane.id=id; q.lane.phase=128; q.lane.way=r.way; q.lane.most=std::uint8_t(most); q.lane.count[0]=r.way==Pedestrian ? std::uint16_t(std::clamp(r.wide*.5f-1.2f,.6f,6.f)*10) : 0; q.lane.count[1]=0; c_.lanes.push_back(q); }); } l.clear(); length=0; };
            along(r,1,4,[&](double x, double y, double ux, double uy, double) { const double px=x-uy*off/unit_, py=y+ux*off/unit_; if (!floor_.free(px,py,.5,Floor::House|Floor::Wet) || ((off!=0 || r.way==Footway) && floor_.at(px,py)&Floor::Drive)) return send(); if (!l.empty()) { const double d=std::hypot(px-l.back().x,py-l.back().y)*unit_; if (d>9) send(); else length+=d; } l.push_back({px,py,-1,0}); }); send(); };
        for (const auto& r:c_.roads) { if (r.bridge || r.tunnel) continue; const float busy=r.way<=Secondary ? .055f : r.way==Tertiary ? .040f : r.way==Living ? .040f : .022f;
            if (walks(r)) { for (const double side:{-1.,1.}) { double off=1.55; for (const double e:{1.55,1.15,.85}) { int all=0, good=0; along(r,1,4,[&](double x, double y, double ux, double uy, double) { ++all; const double o=side*(r.wide*.5+e)/unit_; good+=floor_.free(x-uy*o,y+ux*o,.5,Floor::House); }); if (good*10>=all*6) { off=e; break; } } way(r,side*(r.wide*.5+off),busy,side>0); } }
            else if (r.way==Pedestrian) way(r,0,.20f,2); else if (r.way==Footway && !r.crossing && !r.earth) way(r,0,.016f,3); }
        // Over a square people go where they please.
        for (const auto& a:c_.patches) if (a.kind==Plaza && !a.rings.empty() && a.rings[0].size()>2) {
            double x0=1e18, x1=-1e18, y0=1e18, y1=-1e18, area=0; const auto& o=a.rings[0]; for (std::size_t i=0;i<o.size();++i) { const Point p=o[i], q=o[(i+1)%o.size()]; x0=std::min(x0,double(p.x)); x1=std::max(x1,double(p.x)); y0=std::min(y0,double(p.y)); y1=std::max(y1,double(p.y)); area+=double(p.x)*q.y-double(q.x)*p.y; } area=std::fabs(area)*.5*unit_*unit_; if (area<250) continue;
            const int most=std::min(int(area/85)+1,300); for (int i=0;i<most;++i) { const auto k=hash(o[0].x,o[0].y,std::uint32_t(i)+900); const double x=x0+(x1-x0)*chance(k), y=y0+(y1-y0)*chance(k^0x5b), t=chance(k^0x33)*6.2832, ux=std::cos(t)*4/unit_, uy=std::sin(t)*4/unit_; std::vector<Knot> l; const auto good=[&](double u, double v) { return inside(u,v) && floor_.at(u,v)&Floor::Square && floor_.free(u,v,.8,Floor::House|Floor::Drive|Floor::Wet|Floor::Green); }; if (!good(x,y)) continue;
                int from=0, to=0; while (from>-14 && good(x+ux*(from-1),y+uy*(from-1))) --from; while (to<14 && good(x+ux*(to+1),y+uy*(to+1))) ++to; if (to-from<4) continue; for (int j=from;j<=to;++j) l.push_back({x+ux*j,y+uy*j,-1,0});
                pieces(l,0,[&](Course& q) { q.lane.from=0; q.lane.next=float((to-from)*4); q.lane.after=0; q.lane.id=k; q.lane.phase=128; q.lane.way=0; q.lane.most=std::uint8_t(8+int(chance(k^0x9)*10)); c_.lanes.push_back(q); }); } }
    }
};
inline void furnish(Cell& c) { fit(c); Streets(c).grow(); }
} // namespace detail
} // namespace genesis::town

// Places made by hand: a piece of a city where the open map gives way to somebody's own work. Included by Town.h, docs/cities.md tells more.
//
//   1. examples/planet/places/<name>.h: the outline and `inline void name(Dresser& d)`, which lays the ground, lamps, trees, things and houses.
//   2. A line in kPlaces below: name, the point 0,0 of its metres, the outline (metres east and north), what of the map goes, the function.
//
// The function runs in a worker, once for every cell of zoom 14 the outline touches, and must do the same each time. Models with a surface
// of their own go to Landmarks.h; whatever stands on the ground here takes part in the light, the shadows and the levels of the city.
#pragma once
#include "Stoneworks.h"
#include <span>
namespace genesis::town {
/// What of the map is taken away inside an outline.
enum Gone : unsigned { GoneHouses=1, GoneAreas=2, GoneWays=4, GoneLamps=8, GoneTrees=16, GoneThings=32, GoneAll=63, GonePeople=64 };
/// Metres to the east and to the north of the place's own point.
struct Spot { double e, n; };
/// Stuff of the ground; colours are given apart. Cobbles lie in fans, Setts in straight rows.
enum Look : std::uint8_t { Asphalt=0, Marking=20, KerbStone=30, Slabs=40, Cobbles=50, Setts=55, Grass=80, Gravel=120, Water_=236 };
class Dresser;
struct Place { const char* name; double lat, lon; const Spot* outline; std::size_t corners; unsigned gone; void (*dress)(Dresser&); };

namespace detail {
inline bool within(const std::vector<Ring>& rings, double x, double y) { bool in=false; for (const auto& q:rings) for (std::size_t i=0,j=q.size()-1;i<q.size();j=i++) if ((q[i].y>y)!=(q[j].y>y) && x<double(q[j].x-q[i].x)*(y-q[i].y)/double(q[j].y-q[i].y)+q[i].x) in=!in; return in; }
}
class Dresser {
public:
    Dresser(Cell& c, const Place& p) : c_(c), unit_(c.metres/kUnit) {
        const double n=std::ldexp(1.,c.z); x_=((p.lon+180)/360*n-c.x)*kUnit; y_=((.5-std::log(std::tan(planet::kPi/4+p.lat*planet::kPi/360))/(2*planet::kPi))*n-c.y)*kUnit;
        // The scale of the map at the place itself, not in the middle of the cell.
        unit_=kGirth*std::cos(p.lat*planet::kPi/180)/n/kUnit;
    }
    Point at(double e, double n) const { return {std::int32_t(std::lround(x_+e/unit_)),std::int32_t(std::lround(y_-n/unit_))}; }
    Ring ring(const std::vector<Spot>& s) const { Ring r; for (const auto& p:s) r.push_back(at(p.e,p.n)); return r; }

    /// Ground. The later lies over the earlier; colour as sRGB seen in a photograph on an overcast day. The rings after the first are holes.
    void area(const std::vector<Spot>& outline, Color srgb, Look look) { area(std::vector<std::vector<Spot>>{outline},srgb,look); }
    void area(const std::vector<std::vector<Spot>>& rings, Color srgb, Look look) { Patch p; p.made=true; p.look=look; p.paint=detail::paint(srgb); for (const auto& r:rings) if (r.size()>2) p.rings.push_back(ring(r)); if (!p.rings.empty()) c_.patches.push_back(std::move(p)); }
    void disc(Spot m, double radius, Color srgb, Look look, int corners=32) { std::vector<Spot> r; for (int i=0;i<corners;++i) { const double a=i*2*planet::kPi/corners; r.push_back({m.e+std::cos(a)*radius,m.n+std::sin(a)*radius}); } area(r,srgb,look); }
    /// Where people walk as they please; it draws nothing.
    void people(const std::vector<Spot>& outline) { Patch p; p.made=true; p.bare=true; p.kind=Plaza; p.rings.push_back(ring(outline)); c_.patches.push_back(std::move(p)); }
    /// A band along a line: a path, a kerb, a row of other stones.
    void band(const std::vector<Spot>& l, double wide, Color srgb, Look look) {
        for (std::size_t i=1;i<l.size();++i) { const double e=l[i].e-l[i-1].e, n=l[i].n-l[i-1].n, d=std::max(std::hypot(e,n),1e-6), a=-n/d*wide*.5, b=e/d*wide*.5, f=i>1 ? wide*.2/d : 0; const Spot s{l[i-1].e-e*f,l[i-1].n-n*f}; area({{s.e+a,s.n+b},{s.e-a,s.n-b},{l[i].e-a,l[i].n-b},{l[i].e+a,l[i].n+b}},srgb,look); } }
    /// A way that is driven or walked on: it is drawn as those of the map are and gets their traffic.
    Road& way(const std::vector<Spot>& line, Way kind, double wide) { Road r; r.way=kind; r.wide=float(wide); r.line=ring(line); c_.roads.push_back(std::move(r)); return c_.roads.back(); }
    void lamp(double e, double n) { c_.kept.lamps.push_back(at(e,n)); }                          // a post of the country with its pool of light
    /// Light on the ground without a post: a projector on a roof. radius up to 63 m; tone 0 sodium .. 255 white; power as the lamps' 150..210.
    void pool(double e, double n, double radius, int tone, int power) { c_.kept.pools.push_back({at(e,n),float(radius),std::uint8_t(tone),std::uint8_t(power)}); }
    void tree(double e, double n, float age, std::uint32_t kind) { Sapling p; p.at=at(e,n); const auto h=mix(std::uint32_t(p.at.x*31+p.at.y)); p.a=chance(h)*.7f; p.age=age; p.kind=kind; c_.kept.wood.push_back(p); }      // age and kind: of Sapling
    void row(Spot a, Spot b, double gap, float age, std::uint32_t kind) { const double l=std::hypot(b.e-a.e,b.n-a.n); const int n=int(l/gap); for (int i=0;i<=n;++i) { const double f=n ? double(i)/n : 0; tree(a.e+(b.e-a.e)*f,a.n+(b.n-a.n)*f,age*(.92f+.16f*chance(std::uint32_t(i)*7919u+std::uint32_t(int(a.e*10)))),kind); } }
    /// A thing of Street.h; heading in degrees from north, clockwise: where it looks.
    void thing(double e, double n, int kind, double heading, int kit=0, Color paint={128,128,128}, int seed=0) { Car q; q.at=at(e,n); q.dx=float(std::sin(heading*planet::kPi/180)); q.dy=float(-std::cos(heading*planet::kPi/180)); q.kind=std::uint8_t(kind); q.kit=std::uint8_t(kit); q.seed=std::uint8_t(seed); q.paint=paint; c_.kept.things.push_back(q); }
    /// A line of pieces two metres long, or `piece`, that look across it: Railing, RailingHigh, Hoops, Hedge.
    void fence(const std::vector<Spot>& l, int kind, double piece=2) {
        for (std::size_t i=1;i<l.size();++i) { const double e=l[i].e-l[i-1].e, n=l[i].n-l[i-1].n, d=std::hypot(e,n); const int m=std::max(1,int(std::lround(d/piece))); if (d<piece*.4) continue;
            for (int k=0;k<m;++k) { const double f=(k+.5)/m; thing(l[i-1].e+e*f,l[i-1].n+n*f,kind,std::atan2(n,-e)*180/planet::kPi,0,{128,128,128},k&255); } } }
    /// A house like those of the map; set what is known on the result (front, roof, floors with `counted`, use, stuff). Colours: sRGB.
    House_& house(const std::vector<std::vector<Spot>>& rings, double height, Color wall, Color top) { House_ h; for (const auto& r:rings) h.rings.push_back(ring(r)); h.height=float(height); h.measured=h.hasWall=h.hasRoof=h.made=true; h.wall=wall; h.top=top; c_.houses.push_back(std::move(h)); return c_.houses.back(); }
    const Cell& cell() const { return c_; }
private:
    Cell& c_; double unit_, x_=0, y_=0;
};
}
// One include and one line for each place made by hand. Without corners a place is not there yet.
#include "places/Relief.h"
#include "places/RedSquare.h"
#include "places/Eiffel.h"
#include "places/Disasters.h"
#include "places/LosRodeos.h"
#include "places/Osutaka.h"
namespace genesis::town::places { inline constexpr Spot kMesaMota[]={{-50,-50},{50,-50},{50,50},{-50,50}}; }        // nobody strolls before the memorial, tools/landmarks/mesamota.py
#include "places/NotreDame.h"
#include "places/Tver.h"
#include "places/WorldTrade.h"
#include "places/Tokyo.h"
#include "places/Westermarkt.h"
#include "places/Lagos.h"
#include "places/Giza.h"
namespace genesis::town {
inline constexpr Place kPlaces[]={
    {"redsquare",55.7537,37.6199,places::kRedSquare,std::size(places::kRedSquare),GoneAll,places::redSquare},
    {"vajont",46.26723,12.32894,places::kVajont,std::size(places::kVajont),GoneAll,nullptr},
    {"banqiao",32.98,113.62329,places::kBanqiao,std::size(places::kBanqiao),GoneAll&~GoneAreas,nullptr},
    {"beirutsilos",33.90081,35.51811,places::kSilos,std::size(places::kSilos),GoneHouses|GoneTrees|GoneThings,nullptr},
    {"losrodeos",28.4830,-16.3420,places::kLosRodeos,std::size(places::kLosRodeos),GoneLamps|GoneTrees|GoneThings,places::losRodeos},
    {"osutaka",36.00139,138.69389,places::kOsutaka,std::size(places::kOsutaka),GoneTrees|GoneThings|GonePeople,places::osutaka},
    {"mesamota",28.50681,-16.31834,places::kMesaMota,std::size(places::kMesaMota),GoneThings|GonePeople,nullptr},
    {"champ-west",48.8582603,2.2945005,places::kChampWest,std::size(places::kChampWest),GoneAll,places::champWest},
    {"champ-rueff",48.8582603,2.2945005,places::kRueff,std::size(places::kRueff),GoneAll,places::rueff},
    {"champ-east",48.8582603,2.2945005,places::kChampEast,std::size(places::kChampEast),GoneAll,places::champEast},
    {"seine",48.8582603,2.2945005,places::kSeine,std::size(places::kSeine),GoneHouses,places::seine},
    {"iena",48.8582603,2.2945005,places::kIena,std::size(places::kIena),GoneAll,places::iena},
    {"trocadero",48.8582603,2.2945005,places::kTrocadero,std::size(places::kTrocadero),GoneAll,places::trocadero},
    {"losrodeos",28.4830,-16.3420,places::kLosRodeos,std::size(places::kLosRodeos),GoneLamps|GoneTrees|GoneThings,places::losRodeos},
    {"osutaka",36.00139,138.69389,places::kOsutaka,std::size(places::kOsutaka),GoneTrees|GoneThings|GonePeople,places::osutaka},
    {"mesamota",28.50681,-16.31834,places::kMesaMota,std::size(places::kMesaMota),GoneThings|GonePeople,nullptr},
    {"notredame",48.8530165,2.3499099,places::kNotreDame,std::size(places::kNotreDame),GoneAll,places::notreDame},
    {"tver",56.8621970,35.8998448,places::kTver,std::size(places::kTver),GoneAll,places::tver},
    {"memorial",40.7129991,-74.0131895,places::kMemorial,std::size(places::kMemorial),GoneAll&~GoneTrees,places::memorial},
    {"station",40.7129991,-74.0131895,places::kStation,std::size(places::kStation),GoneHouses|GoneAreas|GoneThings,places::station},
    {"pit",40.7129991,-74.0131895,places::kPit,std::size(places::kPit),GoneAll,places::pit},
    {"zojoji",35.6577,139.7487,places::kZojoji,std::size(places::kZojoji),GoneAll,places::zojoji},
    {"tokyotower",35.6585908,139.7454460,places::kTokyoTower,std::size(places::kTokyoTower),GoneAll&~GoneWays,places::tokyoTower},
    {"westermarkt",52.3745172,4.8839843,places::kWestermarkt,std::size(places::kWestermarkt),GoneAll&~GoneTrees,places::westermarkt},
    {"giza",29.9761,31.1308,places::kGiza,std::size(places::kGiza),GoneHouses|GoneTrees|GoneThings,nullptr},
    {"lagos",6.4764630,3.3694866,places::kLagos,std::size(places::kLagos),GoneHouses|GoneThings|GoneLamps,places::lagos},
};
namespace detail {
/// Parks whose own drives are closed to cars, while the map calls them streets. The big through roads (Secondary and up) stay open:
/// in Central Park these are the four sunken transverses of 65th, 79th, 86th and 97th Street; its drives have been without cars since June 2018,
/// those of Prospect Park since January of the same year.
struct Quiet { double corners[5][2]; };
inline constexpr Quiet kQuiet[]{{{{40.7681,-73.9819},{40.7644,-73.9730},{40.7969,-73.9493},{40.8003,-73.9581},{40.8003,-73.9581}}},{{{40.6735,-73.9705},{40.6608,-73.9803},{40.6507,-73.9722},{40.6545,-73.9618},{40.6633,-73.9622}}}};
inline void carFree(Cell& c) {
    if (c.z!=14) return; const double n=16384;
    for (const auto& q:kQuiet) { std::vector<Ring> area(1); bool near=false; for (const auto& p:q.corners) { const double x=((p[1]+180)/360*n-c.x)*kUnit, y=((.5-std::asinh(std::tan(p[0]*planet::kPi/180))/(2*planet::kPi))*n-c.y)*kUnit; near|=std::fabs(x)<4.*kUnit && std::fabs(y)<4.*kUnit; area[0].push_back({std::int32_t(std::lround(x)),std::int32_t(std::lround(y))}); }
        if (near) for (auto& r:c.roads) if (r.way>=Motorway && r.way<=Service && !r.line.empty()) { std::size_t in=0; for (const auto& p:r.line) in+=within(area,p.x,p.y); if (in*3>r.line.size()*2) (r.way>Secondary ? r.closed : r.through)=true; } }
}
/// Nobody strolls where a place keeps its ground to itself.
inline void hush(Cell& c) {
    for (const auto& p:c.kept.places) if (p.gone&GonePeople) std::erase_if(c.lanes,[&](const auto& w) { return w.lane.phase==128 && within(p.outline,w.at.x,w.at.y); });
}
/// The map gives way: houses and areas inside go, ways are cut at the outline. Lamps, trees and things follow when the town has put its own (settle()).
inline void clearPlaces(Cell& c, std::span<const Place> all=kPlaces) {
    if (c.z!=14) return;
    for (const auto& p:all) {
        if (!p.corners) continue;
        Dresser d(c,p); Ring o; for (std::size_t i=0;i<p.corners;++i) o.push_back(d.at(p.outline[i].e,p.outline[i].n));
        int x0=1<<30, y0=1<<30, x1=-(1<<30), y1=-(1<<30); for (const auto& q:o) x0=std::min(x0,q.x), y0=std::min(y0,q.y), x1=std::max(x1,q.x), y1=std::max(y1,q.y);
        if (x1<0 || y1<0 || x0>kUnit || y0>kUnit) continue;
        const std::vector<Ring> area{o}; const auto inside=[&](double x, double y) { return x>=x0 && x<=x1 && y>=y0 && y<=y1 && within(area,x,y); };
        if (p.gone&GoneHouses) std::erase_if(c.houses,[&](const House_& h) { return inside(h.middle.x,h.middle.y); });
        if (p.gone&GoneAreas) std::erase_if(c.patches,[&](const Patch& a) { if (a.made || a.rings.empty()) return false; for (const auto& q:a.rings[0]) if (!inside(q.x,q.y)) return false; return true; });
        if (p.gone&GoneWays) {
            std::vector<Road> left; for (auto& r:c.roads) {
                bool near=false; if (!r.tunnel) for (const auto& q:r.line) near|=q.x>=x0-kUnit/8 && q.x<=x1+kUnit/8 && q.y>=y0-kUnit/8 && q.y<=y1+kUnit/8; if (!near) { left.push_back(std::move(r)); continue; }
                Road part=r; part.line.clear(); const auto end=[&] { if (part.line.size()>1) left.push_back(part); part.line.clear(); };
                for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; std::vector<double> t{0,1}; for (std::size_t k=0,j=o.size()-1;k<o.size();j=k++) { const double ex=o[k].x-o[j].x, ey=o[k].y-o[j].y, dx=b.x-a.x, dy=b.y-a.y, w=dx*ey-dy*ex; if (std::fabs(w)<1e-9) continue; const double u=((o[j].x-a.x)*ey-(o[j].y-a.y)*ex)/w, v=((o[j].x-a.x)*dy-(o[j].y-a.y)*dx)/w; if (u>0 && u<1 && v>=0 && v<=1) t.push_back(u); }
                    std::sort(t.begin(),t.end()); const auto on=[&](double f) { return f<=0 ? a : f>=1 ? b : Point{std::int32_t(std::lround(a.x+(b.x-a.x)*f)),std::int32_t(std::lround(a.y+(b.y-a.y)*f))}; };
                    for (std::size_t k=1;k<t.size();++k) { if (t[k]-t[k-1]<1e-9) continue; const double f=(t[k]+t[k-1])/2; if (inside(a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f)) { end(); continue; } if (part.line.empty()) part.line.push_back(on(t[k-1])); part.line.push_back(on(t[k])); } }
                end(); }
            c.roads=std::move(left);
        }
        if (p.gone&GoneLamps) { std::erase_if(c.lamps,[&](Point q) { return inside(q.x,q.y); }); std::erase_if(c.signals,[&](Point q) { return inside(q.x,q.y); }); }
        if (p.gone&GoneTrees) std::erase_if(c.trees,[&](Point q) { return inside(q.x,q.y); });
        c.kept.places.push_back({area,p.gone}); if (p.dress) p.dress(d);
        for (auto& h:c.houses) if (h.made) measure(h,c.metres/kUnit);
    }
}
/// The Great Wall is built by Stoneworks.h: its towers stand on the map as houses, and the way along its top would be paved, lit and walked under it.
inline void clearWall(Cell& c) {
    namespace st=planet::stones; if (c.z!=14) return;
    for (int area=1;area<int(std::size(st::kAreas));++area) {
        const auto& a=st::kAreas[area]; if (planet::length(c.direction(kUnit/2,kUnit/2)-planet::direction(a.lat,a.lon))*6371000>a.reach+c.metres) continue;
        static const st::WallMap maps[]{st::WallMap(1),st::WallMap(2)}; const auto away=[&](Point p) { double x, y; st::flat(a,c.direction(p.x,p.y),x,y); return maps[area-1].at(x,y).away; };
        std::erase_if(c.houses,[&](const House_& h) { if (away({std::int32_t(h.middle.x),std::int32_t(h.middle.y)})<9) return true; for (const auto& q:h.rings) for (const auto& v:q) if (away(v)<4) return true; return false; });
        std::vector<Road> left; const double metre=c.metres/kUnit;
        for (auto& q:c.roads) {
            const auto n=q.line.size(); std::vector<char> on(n); bool any=false; for (std::size_t i=0;i<n;++i) any|=on[i]=away(q.line[i])<4; if (!any || q.way==Rail) { left.push_back(std::move(q)); continue; }
            // Only what runs along the wall for a while goes: a road through a gate stays whole.
            for (std::size_t i=0;i<n;) { if (!on[i]) { ++i; continue; } std::size_t k=i; double l=0; while (k+1<n && on[k+1]) { l+=std::hypot(q.line[k+1].x-q.line[k].x,q.line[k+1].y-q.line[k].y)*metre; ++k; } if (l<20) for (std::size_t m=i;m<=k;++m) on[m]=0; i=k+1; }
            Road part=q; part.line.clear(); const auto put=[&] { if (part.line.size()>1) left.push_back(part); part.line.clear(); };
            for (std::size_t i=0;i<n;++i) { const bool edge=on[i] && ((i && !on[i-1]) || (i+1<n && !on[i+1])); if (!on[i] || edge) part.line.push_back(q.line[i]); if (on[i]) { const bool begins=i+1<n && !on[i+1]; put(); if (begins) part.line.push_back(q.line[i]); } }
            put(); }
        c.roads=std::move(left); }
}
/// What the town has put by itself inside a place goes too, and what the place wants comes. what: GoneLamps, or GoneTrees|GoneThings.
inline void settle(Cell& c, unsigned what) {
    for (const auto& p:c.kept.places) { const auto in=[&](Point q) { return within(p.outline,q.x,q.y); };
        if (p.gone&what&GoneLamps) std::erase_if(c.lamps,in);
        if (p.gone&what&GoneTrees) std::erase_if(c.wood,[&](const Sapling& s) { return in(s.at); });
        if (p.gone&what&GoneThings) std::erase_if(c.cars,[&](const Car& s) { return in(s.at); }); }
    const auto here=[](Point q) { return q.x>=0 && q.y>=0 && q.x<kUnit && q.y<kUnit; };
    if (what&GoneLamps) for (const auto& q:c.kept.lamps) if (here(q)) c.lamps.push_back(q);
    if (what&GoneTrees) for (const auto& q:c.kept.wood) if (here(q.at)) c.wood.push_back(q);
    if (what&GoneThings) for (const auto& q:c.kept.things) if (here(q.at)) c.cars.push_back(q);
}
}
}

#pragma once
// Cities of the Earth without a renderer: reads one square of a city (a Mercator tile of zoom 14), guesses what the map does not
// know, and builds what is drawn: a flat sheet of streets, water and roofs, and the houses. docs/cities.md tells the sources.
//
//   town::Cell c; if (town::read(bytes, c)) town::finish(c);           // or town::readTiles() for tiles straight from Overture
//   town::Flat f=town::flat(c);  town::Mesh m=town::mesh(c, 0, height);  // height(direction): metres over the radius
#include "Landmarks.h"
#include "Great.h"
#include "Plots.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <deque>
#include <functional>
#include <numeric>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace genesis::town {
using planet::Vec;

inline constexpr int kUnit=32768;           // steps across a cell
inline constexpr double kGirth=40075016.7;  // of the sphere the tiles were cut from, m

struct Point { std::int32_t x=0, y=0; friend bool operator==(Point, Point)=default; };       // y grows southwards
using Ring=std::vector<Point>;
using Color=std::array<std::uint8_t,3>;

enum Use : std::uint8_t { Unknown, Flats, House, Office, Shop, Works, Temple, Hall, Shed, Canopy, Left };       // Left: once lived in, now empty
enum Roof : std::uint8_t { AnyRoof, FlatRoof, Gabled, Hipped, Pyramid, Lean, Mansard, Dome, Onion, Round, HalfHipped, Gambrel, Saltbox };
enum Stuff : std::uint8_t { AnyStuff, Plaster, Brick, Concrete, Glass, Metal, Stone, Wood };
enum Way : std::uint8_t { NoWay, Motorway, Trunk, Primary, Secondary, Tertiary, Residential, Unclassified, Living, Service, Pedestrian, Footway, Cycleway, Path, Steps, Track, Rail, Tram };
enum Area : std::uint8_t { NoArea, Lawn, Wood_, Pitch, Playground, Plaza, Parking, Railway, Sand, Waste, Water, Ruins };

/// What a front is built of: examples/world/Cities.h puts the modules of tools/blender/facades.py together by it.
enum Front : std::uint8_t { NoFront, Haussmann, Classical, Panels, BrickBlock, Terrace, Bureau, Tower, South, East, Church, Plant, Boards };

struct House_ {
    std::vector<Ring> rings;                // the first is the outline, the rest are courts
    Use use=Unknown; Roof roof=AnyRoof; Stuff stuff=AnyStuff; Front front=NoFront;
    float height=0, low=0, roofHeight=-1;   // metres; low: the bottom of a part that hangs
    int floors=0;
    bool measured=false, counted=false, part=false, hasWall=false, hasRoof=false, cut=false, made=false;   // height known; floors known; made: by hand, its colours are taken as they are
    Color wall{}, top{};                    // square root of the linear reflectance once finish() is done
    std::uint8_t seed=0; std::uint32_t name=0;      // name: the same for both halves of a house cut by the border
    float area=0;                           // m2
    std::uint8_t dome=0;                    // the skin of a dome: 0 seams, 1 twisted stripes, 2 diamonds, 3 zigzags, 4 broad ribs; times 32: the second colour
    std::uint8_t bare=0;                    // 1: a wall without windows, 2: a rampart with merlons
    Point middle;
};
struct Road { Way way=NoWay; bool bridge=false, earth=false, paved=false, crossing=false, link=false, tunnel=false, metro=false, siding=false, strip=false, single=false, closed=false, through=false, open=false; float wide=6; Ring line; bool ramp=false, known=false; };      // single: one direction only, found by Drive.h; closed: to cars, people walk and ride there; through: nobody parks along it; open: runs through open country, with a bare verge in place of pavements (country()); ramp: plain road on which a bridge comes down (Bridges.h), `bridge` as well; known: part of a bridge of Spans.h
/// What a carriageway is shared out into, from its left edge to its right one: a row of parked cars, lanes, a row of parked cars. The lines on
/// the asphalt, the cars that stand and the cars that drive all go by it.
struct Share {
    int lanes=1; float left=0, lane=3; bool park[2]{}, one=true;        // left: metres from the middle of the street to the left edge of the first lane
    double middle(int k) const { return left+(k+.5)*lane; }
    bool back(int k, bool leftHand) const { return !one && (leftHand ? k>=lanes/2 : k<lanes/2); }        // driven against the way the street is drawn
};
inline constexpr float kRow=2.1f;       // metres that a row of parked cars takes
inline Share share(const Road& r, bool leftHand) {
    Share o; o.one=r.single; const float W=r.wide; const bool rows=r.way>=Secondary && r.way<=Living && !r.link && !r.bridge && !r.closed && !r.through; int n=0;
    if (rows) n=r.single ? (W>=2*kRow+2.9f && r.way>=Tertiary ? 2 : W>=kRow+2.8f ? 1 : 0) : r.way<=Tertiary ? (W>=2*kRow+6 ? 2 : 0) : W>=2*kRow+5.5f ? 2 : W>=kRow+5.5f ? 1 : 0;
    const bool side=n==1 && (r.single ? !r.line.empty() && (std::uint32_t(r.line[0].x*31+r.line[0].y)>>4&1) : leftHand); o.park[0]=n==2 || (n==1 && side); o.park[1]=n==2 || (n==1 && !side);
    const float a=o.park[0] ? kRow : W>4 ? .4f : .1f, b=o.park[1] ? kRow : W>4 ? .4f : .1f, all=std::max(W-a-b,1.f); o.lanes=r.single ? std::clamp(int(all/2.9f),1,6) : 2*std::clamp(int(all/5.4f),1,4); o.lane=all/float(o.lanes); o.left=-W*.5f+a; if (r.way>Tertiary && o.lane>3.8f) { const float more=(o.lane-3.8f)*float(o.lanes); o.lane=3.8f; o.left+=more*.5f; } return o;        // on a wide yard one keeps to its middle
}
/// A thing of a street: a car at a kerb, a lamp, a bench. dx, dy: where it looks, y southwards; kind: Thing of Street.h; kit: the country's set.
struct Car { Point at; float dx=1, dy=0; std::uint8_t kind=0, seed=0, kit=0; Color paint{}; std::int32_t road=-1; };       // road: of a bridge on whose deck it stands
namespace detail { struct Course; }
/// A tree of a street, a yard or a park; a: its number, age 0..1, kind: any of the country, birch, spruce, pine, palm, shrub, plane, chestnut.
struct Sapling { Point at; float a=0, age=.5f; std::uint32_t kind=0; };
struct Tree { Vec at; float a, age; std::uint32_t kind, part; };
struct Patch { Area kind=NoArea; std::vector<Ring> rings; bool made=false, bare=false; std::uint8_t look=0; Color paint{}; bool flows=false, tidal=false; };       // tidal: water whose bed the heights have where the sea comes up to it (Shore.h); flows: a river, a canal or a dock, not a pond; made: by hand (Places.h), in its own colour and stuff; bare: only people walk there, nothing is drawn
inline constexpr std::uint8_t kPan=40, kPans=8;      // Patch::look of waste where water stands for some weeks a year and is gone the rest: one patch in another, from the trodden silt of the rim to the crust that the water leaves
inline constexpr std::uint8_t kBrine=1;      // Patch::look of a salt pond: `paint` is the colour of its water
/// Sea water goes from pond to pond and grows thicker: grey green at first, then milky, pink with the microbes of brine, and in the end a white crust with little over it.
inline Color brineOf(std::uint32_t h) { static constexpr Color kinds[8]={{104,116,104},{116,122,106},{146,142,124},{158,150,130},{152,140,124},{164,138,126},{176,152,140},{204,194,182}}; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>13; return kinds[h&7]; }
struct Kept { struct Place { std::vector<Ring> outline; unsigned gone; }; std::vector<Place> places; std::vector<Point> lamps; std::vector<Sapling> wood; std::vector<Car> things; struct Pool { Point at; float radius; std::uint8_t tone, power; }; std::vector<Pool> pools; };
/// Where streets meet, worked out by Drive.h: what is painted there, which corners are round, where signals stand. Places in units of the cell, sizes in metres.
struct Plan {
    struct At { double x=0, y=0; };
    enum What : std::uint8_t { Mouth, Apron, Zebra, Stop, Bay };             // the asphalt of a crossing and where a curve leaves it, painted lines
    struct Band { At at; float ux=1, uy=0, along=0, across=0; std::uint8_t what=Mouth; int road=0; };        // half its length along (ux, uy) and across
    struct Corner { static constexpr int N=7; At tip, round[N]; float reach=0; int road=0; bool quiet=false; };        // between two carriageways: the point where their edges meet and the arc that takes its place; quiet: of a drive
    struct Light { At at; float dx=1, dy=0, across=0; int phase=0; };        // for those who drive along (dx, dy); across: metres to the far side of the crossing
    struct Joint { At at; float wide=0; };
    std::vector<Band> bands; std::vector<Corner> corners; std::vector<Light> lights; std::vector<Joint> joints;
};
/// A lane, or a way through a crossing: what follows it and what crosses it, by their numbers. Its pieces are the `Lane`s of the same number.
struct Run {
    enum : std::uint8_t { Turn=1, OpenStart=2, OpenEnd=4, Lit=8, Right=16, Left=32, Narrow=64 };        // Narrow: not for a bus
    std::uint32_t id=0; float length=0, speed=0; std::uint8_t way=0, kit=0, flags=0, phase=0; std::int8_t rank=0; Point at; std::vector<std::uint32_t> next, cross; std::vector<float> keep;      // rank: the smaller one goes first; keep: from where to where nobody may stop, metres
};
struct Cell {
    int z=14; std::uint32_t x=0, y=0;
    std::vector<House_> houses; std::vector<Road> roads; std::vector<Patch> patches; std::vector<Ring> sea;      // sea: outlines of the ocean, for the beaches; it is not drawn from here
    std::vector<Point> lamps, trees, signals; std::vector<Car> cars; std::vector<Sapling> wood; std::vector<detail::Course> lanes; std::vector<Run> tracks; Plan plan; std::vector<std::vector<Ring>> models;       // lanes: of Street.h; models: outlines of houses a famous building stands for (Landmarks.h)
    double lat=0, lon=0, metres=1;          // the middle; metres across the cell
    std::vector<Great> greats;              // large bridges that touch it
    using Tint=std::array<float,3>; static constexpr Tint kPond{.030f,.036f,.024f};
    std::array<Tint,4> water{kPond,kPond,kPond,kPond};      // what its rivers and wide waters look like, linear (Heights::water), at the corners: north-west, north-east, south-west, south-east. Cells side by side share them, so no edge shows
    void waters(const Tint& t) { water.fill(t); }
    Tint waterAt(double px, double py) const { const float u=float(std::clamp(px/kUnit,0.,1.)), v=float(std::clamp(py/kUnit,0.,1.)); Tint o; for (std::size_t i=0;i<3;++i) { const float n=water[0][i]+(water[1][i]-water[0][i])*u, s=water[2][i]+(water[3][i]-water[2][i])*u; o[i]=n+(s-n)*v; } return o; }
    Kept kept;                              // what Places.h took and what it wants
    bool finished=false, peopled=false, live=false;
    void place() {
        const double n=std::ldexp(1.0,z);
        lon=(x+.5)/n*360-180; lat=std::atan(std::sinh(planet::kPi*(1-2*(y+.5)/n)))*180/planet::kPi;
        metres=kGirth*std::cos(lat*planet::kPi/180)/n;
    }
    /// Unit direction of a point.
    Vec direction(double px, double py) const {
        const double n=std::ldexp(1.0,z);
        const double lo=((x+px/kUnit)/n*2-1)*planet::kPi, la=std::atan(std::sinh(planet::kPi*(1-2*(y+py/kUnit)/n)));
        return {std::cos(la)*std::cos(lo),std::sin(la),-std::cos(la)*std::sin(lo)};
    }
};

inline std::uint32_t mix(std::uint32_t h) { h^=h>>16; h*=0x7feb352dU; h^=h>>15; h*=0x846ca68bU; return h^(h>>16); }
inline float chance(std::uint32_t h) { return float(mix(h)&0xffffff)/float(0x1000000); }

// ---- reading

namespace detail {
struct Bytes {
    const std::uint8_t* p; const std::uint8_t* end; bool bad=false;
    std::uint8_t byte() { if (p>=end) { bad=true; return 0; } return *p++; }
    std::uint64_t u() { std::uint64_t v=0; for (int s=0;s<64;s+=7) { const auto b=byte(); v|=std::uint64_t(b&127)<<s; if (!(b&128)) return v; } bad=true; return 0; }
    std::int64_t i() { const auto v=u(); return std::int64_t(v>>1)^-std::int64_t(v&1); }
    /// A count of things that take at least one byte each.
    std::size_t count() { const auto v=u(); if (v>std::uint64_t(end-p)) { bad=true; return 0; } return std::size_t(v); }
};
inline float area2(const Ring& r) { double s=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) s+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y; return float(s); }
inline double around(const Ring& r) { double s=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) s+=std::hypot(double(r[i].x)-r[j].x,double(r[i].y)-r[j].y); return s; }
inline void measure(House_& h, double unit) {
    double a=0; for (std::size_t i=0;i<h.rings.size();++i) { const double s=std::fabs(double(area2(h.rings[i])))*.5*unit*unit; a+=i ? -s : s; }
    h.area=float(std::max(a,0.0));
    std::int64_t x=0, y=0; for (const auto& p:h.rings[0]) { x+=p.x; y+=p.y; }
    const auto n=std::int64_t(h.rings[0].size()); h.middle={std::int32_t(x/n),std::int32_t(y/n)};
}
}

/// One file of ours after inflate, written by tools/site/cities.py.
inline bool read(const std::uint8_t* data, std::size_t size, Cell& c) {
    detail::Bytes b{data,data+size};
    if (size<8 || std::memcmp(data,"TWN1",4)) return false;
    b.p+=4; c.z=b.byte(); c.x=std::uint32_t(b.u()); c.y=std::uint32_t(b.u()); if (c.z>20) return false; c.place();
    Point at{kUnit/2,kUnit/2};
    const auto step=[&] { at.x+=std::int32_t(b.i()); at.y+=std::int32_t(b.i()); return at; };
    const auto line=[&](Ring& r) { r.resize(b.count()); for (auto& p:r) p=step(); };
    c.houses.resize(b.count());
    for (auto& h:c.houses) {
        const int f=b.byte(), k=b.byte(); h.use=Use(std::min(k&15,int(Canopy))); h.roof=Roof(std::min(k>>4,int(Saltbox))); h.stuff=Stuff(std::min(int(b.byte()),int(Wood)));
        h.measured=f&1; h.counted=f&2; h.part=f&4; h.hasWall=f&16; h.hasRoof=f&32;
        if (f&1) h.height=float(b.u())*.1f;
        if (f&2) h.floors=b.byte();
        if (f&8) h.low=float(b.u())*.1f;
        if (f&16) for (auto& v:h.wall) v=b.byte();
        if (f&32) for (auto& v:h.top) v=b.byte();
        if (f&64) h.roofHeight=float(b.byte())*.2f;
        h.rings.resize(b.count()); for (auto& r:h.rings) line(r);
        if (b.bad) return false;
    }
    c.roads.resize(b.count());
    for (auto& r:c.roads) {
        r.way=Way(std::min(int(b.byte()),int(Tram))); const int f=b.byte(); r.bridge=f&1; r.earth=f&2; r.paved=f&4; r.crossing=f&8; r.link=f&16;
        r.wide=float(b.byte())*.2f; line(r.line); if (b.bad) return false;
    }
    c.patches.resize(b.count());
    for (auto& a:c.patches) { a.kind=Area(std::min(int(b.byte()),int(Water))); a.rings.resize(b.count()); for (auto& r:a.rings) line(r); if (b.bad) return false;
        for (const auto& r:a.rings) for (const auto& p:r) a.flows|=a.kind==Water && (p.x<=0 || p.y<=0 || p.x>=kUnit || p.y>=kUnit); }       // these files do not tell a river from a pond: what leaves the cell flows
    for (auto* l:{&c.lamps,&c.trees,&c.signals}) { l->resize(b.count()); for (auto& p:*l) p=step(); }
    std::erase_if(c.houses,[](const House_& h) { return h.rings.empty() || h.rings[0].size()<3; });
    std::erase_if(c.roads,[](const Road& r) { return r.line.size()<2 || r.way==NoWay; });
    return !b.bad;
}

// ---- what the map does not say

/// Habits of a place, for houses about which only the outline is known.
struct Habit { float pitched=.7f, mansard=0; int palette=0; float storey=3.1f; };     // palettes: 0 plaster, 1 Paris stone, 2 brick, 3 sand, 4 panels and plaster, 5 pale concrete
/// The Netherlands and Flanders: narrow houses of dark brick, their gables to the street.
inline bool dutch(double lat, double lon) { return lat>50.75 && lat<53.6 && lon>2.6 && lon<(lat>52.3 ? 7.05 : 6.15); }
inline Habit habit(double lat, double lon) {
    const auto in=[&](double a, double b, double c, double d) { return lat>a && lat<b && lon>c && lon<d; };
    if (in(48.5,49.2,1.8,2.9)) return {.35f,.86f,1,3.2f};
    if (in(40.3,41.2,-74.6,-73.4)) return {.05f,0,2,3.2f};
    if (in(37.2,38.1,-122.7,-121.7)) return {.15f,0,0,3.1f};
    if (in(49.8,59,-8,1.8)) return {.8f,0,2,3};
    if (dutch(lat,lon)) return {.85f,0,2,3.1f};
    if (in(41.5,42.3,12,13)) return {.45f,0,0,3.3f};
    if (in(54.5,57,35,40.5) || in(50,75,40.5,180)) return {.25f,0,4,3};
    if (in(59,60.5,28.5,31.5)) return {.8f,0,0,3.5f};
    if (in(30,46,122,146)) return {.4f,0,5,3};
    if (in(12,34,-18,62)) return {.03f,0,3,3};
    if (in(-12,30,90,125)) return {.12f,0,5,3};
    if (std::fabs(lat)<28) return {.35f,0,5,3};
    if (in(24,50,-125,-66)) return {.75f,0,2,3};
    return {.75f,0,0,3};
}
/// Inside the old middle of a Russian town: no prefabs there unless they are tall.
inline bool oldTown(double lat, double lon) {
    constexpr struct { double lat, lon, km; } kOld[]={{55.7522,37.6156,3.4},{59.9343,30.3351,5},{56.8587,35.9176,1.6},{55.7963,49.1088,2},{56.3287,44.0020,2},{57.6261,39.8845,1.8},{56.8389,60.6057,1.5},{54.9885,73.3686,1.5},{56.4846,84.9482,2},{52.2870,104.2810,2}};
    for (const auto& k:kOld) if (std::hypot(lat-k.lat,(lon-k.lon)*std::cos(lat*planet::kPi/180))*111.2<k.km) return true; return false;
}
inline bool russian(double lat, double lon) { return lat>50 && lon>28 && lon<180; }
inline float storey(Use u) { return u==Office || u==Hall ? 3.7f : u==Works ? 5.f : u==Shop ? 4.f : u==Temple ? 6.f : u==House || u==Shed ? 2.8f : 3.1f; }

namespace detail {
/// sRGB to the square root of the linear reflectance, kept to what paint and stone give in the open.
inline Color paint(Color c, float most=.72f) {
    const auto one=[&](std::uint8_t v) { const float x=v/255.f, l=x<=.04045f ? x/12.92f : std::pow((x+.055f)/1.055f,2.4f); return std::uint8_t(std::lround(std::sqrt(std::clamp(l*.84f,.02f,most))*255)); };
    return {one(c[0]),one(c[1]),one(c[2])};
}
inline Color hex(std::uint32_t v) { return {std::uint8_t(v>>16),std::uint8_t(v>>8),std::uint8_t(v)}; }
inline Color jitter(Color c, std::uint32_t h) { const int m=(c[0]*3+c[1]*4+c[2])/8; for (auto& v:c) v=std::uint8_t(m+(v-m)*.72f); for (auto& v:c) v=std::uint8_t(std::clamp(int(v*(1+(chance(h)-.5f)*.26f)),4,235)); return c; }
/// Colours named in a map are pure ones; a street is not painted with them.
inline Color rich(Color c) { const int m=(c[0]*3+c[1]*4+c[2])/8; for (auto& v:c) v=std::uint8_t(std::clamp(m+(v-m)*.6f+(165-m)*.08f,0.f,255.f)); return c; }
inline Color calm(Color c) { const int m=(c[0]*3+c[1]*4+c[2])/8; for (auto& v:c) v=std::uint8_t(m+(v-m)*.3f+(165-m)*.2f); return c; }
}

namespace detail {
}
}
#include "Street.h"
#include "Places.h"
namespace genesis::town {
namespace detail {
/// Where a level line enters and leaves the rings, from the left.
inline void across(const std::vector<Ring>& rings, double y, std::vector<double>& x) {
    x.clear(); for (const auto& r:rings) for (std::size_t i=0,k=r.size()-1;i<r.size();k=i++) if ((r[i].y>y)!=(r[k].y>y)) x.push_back(double(r[k].x-r[i].x)*(y-r[i].y)/(r[k].y-r[i].y)+r[i].x);
    std::sort(x.begin(),x.end());
}
/// The trees of the map, and where it has none a likely number of them: along streets, in yards, on lawns, in woods.
/// Which zone of Landmarks.h a point of a cell of zoom 14 lies in.
struct Zones {
    struct One { double x, y, r; Zone zone; bool tanks; }; std::vector<One> near;
    explicit Zones(const Cell& c) { if (c.z!=14) return; const double unit=c.metres/kUnit; for (const auto& w:kZones) { const double n=16384, x=((w.lon+180)/360*n-c.x)*kUnit, y=((.5-std::log(std::tan(planet::kPi/4+w.lat*planet::kPi/360))/(2*planet::kPi))*n-c.y)*kUnit, r=w.metres/unit; if (x>-r && y>-r && x<kUnit+r && y<kUnit+r) near.push_back({x,y,r,w.zone,w.tanks}); } }
    Zone at(double x, double y) const { for (const auto& o:near) if (std::hypot(x-o.x,y-o.y)<o.r) return o.zone; return Lived; }
};
inline void plant(Cell& c) {
    const Zones zones(c);
    const Habit way=habit(c.lat,c.lon); const double unit=c.metres/kUnit; constexpr int N=1024; const double q=double(N)/kUnit; std::vector<std::uint8_t> what(std::size_t(N)*N,0);
    const auto fill=[&](const std::vector<Ring>& rings, std::uint8_t v) {
        int y0=N, y1=-1; for (const auto& r:rings) for (const auto& p:r) y0=std::min(y0,int(p.y*q)), y1=std::max(y1,int(p.y*q)); std::vector<double> x;
        for (int j=std::max(y0,0);j<=std::min(y1,N-1);++j) { const double y=(j+.5)/q; across(rings,y,x);
            for (std::size_t i=0;i+1<x.size();i+=2) for (int k=std::max(int(x[i]*q),0);k<=std::min(int(x[i+1]*q),N-1);++k) what[std::size_t(j)*N+std::size_t(k)]=v; } };
    enum : std::uint8_t { Open, Grass, Grove, Hard, Street, Wet, Built };
    for (const auto& a:c.patches) if (a.kind==Lawn) fill(a.rings,Grass);       // a grove in a park lies on its lawn, whatever the order of the map
    for (const auto& a:c.patches) if (a.kind!=Lawn && a.kind!=Water) fill(a.rings,a.kind==Wood_ ? Grove : Hard);
    for (const auto& a:c.patches) if (a.kind==Water) fill(a.rings,Wet);       // over the parks, whose outlines run across their ponds and out into the sea
    fill(c.sea,Wet);
    for (const auto& r:c.roads) if (!r.tunnel && !r.strip) { const double w=(r.wide*.5+(r.way>=Rail ? 2 : .5))*q/unit; for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const int n=1+int(std::hypot(b.x-a.x,b.y-a.y)*q); for (int k=0;k<=n;++k) { const double x=(a.x+double(b.x-a.x)*k/n)*q, y=(a.y+double(b.y-a.y)*k/n)*q; for (int j=std::max(int(y-w),0);j<=std::min(int(y+w),N-1);++j) for (int g=std::max(int(x-w),0);g<=std::min(int(x+w),N-1);++g) if (std::hypot(g+.5-x,j+.5-y)<=w+.5) what[std::size_t(j)*N+std::size_t(g)]=Street; } } }
    for (const auto& h:c.houses) if (h.low<3) fill(h.rings,Built);
    for (const auto& r:c.models) fill(r,Built);
    if (c.z==14) { const auto round=[&](const auto& w, double metres) {      // nothing is planted against a famous building
        const double n=16384, x=((w.lon+180)/360*n-c.x)*N, y=((.5-std::log(std::tan(planet::kPi/4+w.lat*planet::kPi/360))/(2*planet::kPi))*n-c.y)*N, e=metres/unit*q; if (x<-e || y<-e || x>N+e || y>N+e) return;
        for (int j=std::max(int(y-e),0);j<=std::min(int(y+e),N-1);++j) for (int i=std::max(int(x-e),0);i<=std::min(int(x+e),N-1);++i) if (auto& v=what[std::size_t(j)*N+std::size_t(i)]; v!=Grove && std::hypot(i-x,j-y)<e) v=Built; };       // but for the groves of the map
        for (const auto& w:kLandmarks) round(w,w.clear*.9); for (const auto& w:kCleared) round(w,w.metres); }
    const auto at=[&](double x, double y) { const int i=int(std::floor(x*q)), j=int(std::floor(y*q)); return i<0 || j<0 || i>=N || j>=N ? std::uint8_t(Built) : what[std::size_t(j)*N+std::size_t(i)]; };
    const auto wallNear=[&](double x, double y, double metres) { const double e=metres/unit; for (int k=0;k<8;++k) if (at(x+std::cos(k*.7854)*e,y+std::sin(k*.7854)*e)==Built) return true; return false; };
    const auto waterNear=[&](double x, double y) { const double e=1.5/unit; for (int k=0;k<8;++k) if (at(x+std::cos(k*.7854)*e,y+std::sin(k*.7854)*e)==Wet) return true; return false; };       // a bank is not known to the metre
    const bool north=std::fabs(c.lat)>50, hot=std::fabs(c.lat)<26;
    const auto stand=[&](double x, double y, float age, std::uint32_t s) { Sapling p; p.at={std::int32_t(x),std::int32_t(y)}; p.a=chance(s)*.7f; p.age=std::clamp(age+(chance(s^3)-.5f)*.35f,.05f,1.f); const float k=chance(s^7); p.kind=hot ? (k<.45f ? 4 : 0) : north ? (k<.66f ? 0 : k<.95f ? 1 : k<.965f ? 2 : 3) : k<.93f ? 0 : k<.985f ? 1 : 3; c.wood.push_back(p); };
    constexpr std::size_t kMost=14000;
    for (const auto& t:c.trees) if (at(t.x,t.y)<Wet && c.wood.size()<kMost) stand(t.x,t.y,.42f,mix(std::uint32_t(t.x*31+t.y)));
    // The blue spruces along the wall of the Kremlin on both sides of the Mausoleum: they do stand there, the map does not name them.
    if (c.lat>55.70 && c.lat<55.80 && c.lon>37.55 && c.lon<37.68) {
        constexpr double from[2]{55.754340,37.618428}, to[2]{55.752625,37.621297};
        for (int i=0;i<34;++i) { const double f=(i+.5)/34, lat=from[0]+(to[0]-from[0])*f, lon=from[1]+(to[1]-from[1])*f; const double x=((lon/360+.5)*std::ldexp(1.,c.z)-c.x)*kUnit, y=((.5-std::asinh(std::tan(lat*planet::kPi/180))/(2*planet::kPi))*std::ldexp(1.,c.z)-c.y)*kUnit;
            if (x<0 || y<0 || x>=kUnit || y>=kUnit || at(x,y)==Built || std::hypot((lat-55.753770)*111200,(lon-37.619919)*62700)<24) continue; stand(x,y,.5f,mix(std::uint32_t(i)+977u)); c.wood.back().kind=2; }
    }
    std::vector<std::uint8_t> has(64*64,0); for (const auto& t:c.trees) has[std::size_t(std::clamp(t.y>>9,0,63)*64+std::clamp(t.x>>9,0,63))]=1;
    const auto told=[&](double x, double y, int far=0) { const int i=std::clamp(int(x)>>9,0,63), j=std::clamp(int(y)>>9,0,63); for (int b=std::max(j-far,0);b<=std::min(j+far,63);++b) for (int a=std::max(i-far,0);a<=std::min(i+far,63);++a) if (has[std::size_t(b*64+a)]) return true; return false; };
    const float rows=way.palette==1 ? .55f : way.palette==4 ? .5f : way.palette==3 ? .2f : c.lon<-60 ? .5f : .38f;
    for (const auto& r:c.roads) {
        if (r.bridge || r.tunnel || r.link || r.strip || r.earth || r.way<Primary || r.way>Living || r.wide<(way.palette==1 ? 9 : 5)) continue;
        const float street=chance(mix(std::uint32_t(r.line[0].x*7+r.line[0].y))); if (street>rows*1.3f) continue; double s=6;
        for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy)*unit; if (l<.01) continue; const double ux=dx/l, uy=dy/l;
            for (;s<l;s+=8.4) for (const double side:{-1.,1.}) { const double off=(r.wide*.5+1.5)*side, x=r.line[i-1].x+ux*s-uy*off, y=r.line[i-1].y+uy*s+ux*off; const auto k=mix(std::uint32_t(int(x))*31u+std::uint32_t(int(y))); if (chance(k^5)>.8f || told(x,y) || at(x,y)>=Street || wallNear(x,y,2.4) || waterNear(x,y) || c.wood.size()>kMost) continue; stand(x,y,.24f+.2f*street,k); }
            s-=l; } }
    // Who drew the trees of a park drew all of them: none are added near those, but in a grove, which is drawn as one outline.
    // Open ground has trees of yards only where people live, fifty metres and more round a house; beyond that the forest of the planet knows better, and a map may call a tidal flat land.
    std::vector<std::uint8_t> lived(64*64,0); const int yard=std::max(1,int(std::ceil(50/(c.metres/64))));
    for (const auto& h:c.houses) { const int i=h.middle.x>>9, j=h.middle.y>>9; for (int b=std::max(j-yard,0);b<=std::min(j+yard,63);++b) for (int o=std::max(i-yard,0);o<=std::min(i+yard,63);++o) lived[std::size_t(b*64+o)]=1; }
    const int G=std::max(int(c.metres/7),8); const double g=double(kUnit)/G;
    const bool seen=planet::pictured(c.lat,c.lon,-c.metres);
    for (int j=0;j<G;++j) for (int i=0;i<G;++i) { const auto k=mix(std::uint32_t(j*G+i)+c.x*7919u+c.y*104729u); const double x=(i+.1+.8*chance(k))*g, y=(j+.1+.8*chance(k^1))*g; const auto w=at(x,y); if (w>=Hard || c.wood.size()>kMost) continue;
        const bool wild=zones.at(x,y)==Deserted;
        if (seen && !wild) { const Vec d=c.direction(x,y); if (planet::pictured(planet::latitude(d),planet::longitude(d))) continue; }      // its trees are in the picture
        if (w==Open && !wild && !lived[std::size_t(std::clamp(int(y)>>9,0,63)*64+std::clamp(int(x)>>9,0,63))]) continue;
        const float want=wild ? (w==Open || w==Grass ? .62f : .85f) : w==Grove ? (told(x,y) ? .3f : .6f) : w==Grass ? .16f : way.palette==1 ? .10f : way.palette==3 ? .03f : .11f; if (chance(k^2)>want || (w!=Grove && told(x,y,w==Grass ? 5 : 1)) || wallNear(x,y,3) || waterNear(x,y)) continue; stand(x,y,w==Grove ? .55f : w==Grass ? .45f : .32f,k); }
}
}

namespace detail {
/// In the ruins only the trees of the map stand, those that somebody has seen there.
inline void weed(Cell& c) {
    const double wide=6371000*planet::kPi/180; for (const auto& r:kRuins) if (std::hypot(c.lat-r.lat,c.lon-r.lon)<.12) std::erase_if(c.wood,[&](const Sapling& t) {
        const Vec d=c.direction(t.at.x,t.at.y); if (planet::beyond(r.around,(planet::longitude(d)-r.lon)*wide*std::cos(r.lat*planet::kPi/180),(planet::latitude(d)-r.lat)*wide)>=0) return false;
        return std::none_of(c.trees.begin(),c.trees.end(),[&](const Point& p) { return std::abs(p.x-t.at.x)<2 && std::abs(p.y-t.at.y)<2; }); });
}
/// Domes are drawn on the map as piles of thin slices: such a pile becomes one smooth dome.
inline void domes(Cell& c) {
    const double unit=c.metres/kUnit; std::unordered_map<std::uint64_t,std::vector<std::size_t>> pile; const double q=1.5/unit;
    for (std::size_t k=0;k<c.houses.size();++k) if (const auto& h=c.houses[k]; h.part && h.low>3 && h.height-h.low<1.7f && h.height>h.low) pile[std::uint64_t(std::uint32_t(std::lround(h.middle.x/q)))<<32|std::uint32_t(std::lround(h.middle.y/q))].push_back(k);
    std::vector<std::uint8_t> gone(c.houses.size(),0); std::vector<House_> made;
    for (auto& [at,list]:pile) {
        if (list.size()<6) continue; std::sort(list.begin(),list.end(),[&](auto a, auto b) { return c.houses[a].low!=c.houses[b].low ? c.houses[a].low<c.houses[b].low : a<b; });
        for (std::size_t i=0;i<list.size();) {
            std::size_t j=i+1; float top=c.houses[list[i]].height; for (;j<list.size() && c.houses[list[j]].low<=top+1.7f;++j) top=std::max(top,c.houses[list[j]].height);
            if (j-i>=6) {
                std::size_t wide=list[i]; for (std::size_t k=i;k<j;++k) if (c.houses[list[k]].area>c.houses[wide].area) wide=list[k];
                const float low=c.houses[list[i]].low; House_ d=c.houses[wide];
                d.rings.resize(1); { const double r=std::sqrt(d.area*.80/planet::kPi)/unit; const Point o=d.middle; d.rings[0].clear(); for (int k=0;k<28;++k) { const double a=k*planet::kPi/14; d.rings[0].push_back({std::int32_t(std::lround(o.x+std::cos(a)*r)),std::int32_t(std::lround(o.y+std::sin(a)*r))}); } } d.roof=top-low>1.15*std::sqrt(d.area/3.14) ? Onion : Dome; d.low=low; d.height=top; d.roofHeight=top-low; for (std::size_t k=i;k<j && !d.hasRoof;++k) if (const auto& o=c.houses[list[k]]; o.hasRoof || o.hasWall) { d.hasRoof=true; d.top=o.hasRoof ? o.top : o.wall; }
                for (std::size_t k=0;k<c.houses.size();++k) if (const auto& h=c.houses[k]; h.part && std::hypot(h.middle.x-d.middle.x,h.middle.y-d.middle.y)*unit<1.6 && h.low>=low-.1f && h.height<=top+.1f) gone[k]=1;
                made.push_back(std::move(d));
            }
            i=j;
        }
    }
    if (made.empty()) return; std::vector<House_> all; for (std::size_t k=0;k<c.houses.size();++k) if (!gone[k]) all.push_back(std::move(c.houses[k]));
    std::sort(made.begin(),made.end(),[](const auto& a, const auto& b) { return a.middle.x!=b.middle.x ? a.middle.x<b.middle.x : a.middle.y!=b.middle.y ? a.middle.y<b.middle.y : a.low<b.low; }); for (auto& h:made) all.push_back(std::move(h)); c.houses=std::move(all);
}
/// Which house a part belongs to: the largest of those it stands on or in. Parts of one house look alike.
inline std::vector<std::size_t> kin(const Cell& c) {
    const auto n=c.houses.size(); std::vector<std::size_t> of(n); for (std::size_t k=0;k<n;++k) of[k]=k; const auto root=[&](std::size_t k) { while (of[k]!=k) k=of[k]=of[of[k]]; return k; };
    struct Box { std::size_t k; std::int32_t x0, y0, x1, y1; }; std::vector<Box> box; for (std::size_t k=0;k<n;++k) if (const auto& h=c.houses[k]; h.part) { Box b{k,1<<30,1<<30,-(1<<30),-(1<<30)}; for (const auto& p:h.rings[0]) { b.x0=std::min(b.x0,p.x); b.y0=std::min(b.y0,p.y); b.x1=std::max(b.x1,p.x); b.y1=std::max(b.y1,p.y); } box.push_back(b); }
    std::sort(box.begin(),box.end(),[](const Box& a, const Box& b) { return a.x0!=b.x0 ? a.x0<b.x0 : a.k<b.k; });
    for (std::size_t i=0;i<box.size();++i) for (std::size_t j=i+1;j<box.size() && box[j].x0<box[i].x1;++j) {
        const auto& a=box[i]; const auto& b=box[j]; const double w=std::min(a.x1,b.x1)-std::max(a.x0,b.x0), h=std::min(a.y1,b.y1)-std::max(a.y0,b.y0); if (w<=0 || h<=0) continue;
        if (w*h<.3*std::min(double(a.x1-a.x0)*(a.y1-a.y0),double(b.x1-b.x0)*(b.y1-b.y0))) continue; auto p=root(a.k), q=root(b.k); if (p==q) continue; if (c.houses[p].area<c.houses[q].area || (c.houses[p].area==c.houses[q].area && p>q)) std::swap(p,q); of[q]=p; }
    for (std::size_t k=0;k<n;++k) of[k]=root(k); return of;
}
/// Walls without windows: slices, buttresses, spires, ramparts and their towers.
inline void bare(Cell& c) {
    const double unit=c.metres/kUnit; std::vector<std::size_t> walls;
    for (std::size_t k=0;k<c.houses.size();++k) {
        auto& h=c.houses[k]; double round=0; for (const auto& q:h.rings) for (std::size_t i=0;i<q.size();++i) { const auto a=q[i], b=q[(i+1)%q.size()]; round+=std::hypot(a.x-b.x,a.y-b.y)*unit; }
        const double wide=2*h.area/std::max(round,.1), tall=h.height-h.low; const bool public_=h.use==Unknown || h.use==Hall || h.use==Temple;
        if (h.part && (tall<2.2 || wide<1.6 || (public_ && h.area<40 && tall>8))) h.bare=1;
        if (public_ && h.use!=Temple && h.measured && h.low<1 && h.height>4.5f && h.height<32 && wide<7.8 && round>140 && round>24*wide) { h.bare=2; walls.push_back(k); }
    }
    for (auto& h:c.houses) { if (h.bare || h.area>700 || (h.use!=Unknown && h.use!=Hall) || !(h.part || h.stuff==Brick || h.stuff==Stone)) continue;
        for (const auto k:walls) { const auto& w=c.houses[k]; if (!h.hasWall && w.hasWall) continue; if (h.hasWall && w.hasWall && std::abs(int(h.wall[0])-w.wall[0])+std::abs(int(h.wall[1])-w.wall[1])+std::abs(int(h.wall[2])-w.wall[2])>90) continue; bool near=false; const auto& q=w.rings[0];
            for (std::size_t i=0;i<q.size() && !near;++i) { const auto a=q[i], b=q[(i+1)%q.size()]; const double dx=b.x-a.x, dy=b.y-a.y, t=std::clamp(((h.middle.x-a.x)*dx+(h.middle.y-a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); near=std::hypot(a.x+dx*t-h.middle.x,a.y+dy*t-h.middle.y)*unit<15; }
            if (near) { h.bare=1; break; } } }
}
/// A part of a house that hangs in the air with nothing under it or beside it goes down to what is there: the map leaves such holes.
inline void land(Cell& c) {
    const double unit=c.metres/kUnit; struct Box { std::int32_t x0, y0, x1, y1; }; std::vector<Box> box; box.reserve(c.houses.size());
    for (const auto& h:c.houses) { Box b{1<<30,1<<30,-(1<<30),-(1<<30)}; for (const auto& p:h.rings[0]) { b.x0=std::min(b.x0,p.x); b.y0=std::min(b.y0,p.y); b.x1=std::max(b.x1,p.x); b.y1=std::max(b.y1,p.y); } box.push_back(b); }
    const auto in=[](const House_& h, double x, double y) { bool in=false; for (const auto& q:h.rings) for (std::size_t i=0,j=q.size()-1;i<q.size();j=i++) if ((q[i].y>y)!=(q[j].y>y) && x<double(q[j].x-q[i].x)*(y-q[i].y)/(q[j].y-q[i].y)+q[i].x) in=!in; return in; };
    std::vector<std::size_t> hang; for (std::size_t k=0;k<c.houses.size();++k) if (c.houses[k].low>2.5f && c.houses[k].use!=Canopy && !c.houses[k].cut) hang.push_back(k);
    std::sort(hang.begin(),hang.end(),[&](auto a, auto b) { return c.houses[a].low!=c.houses[b].low ? c.houses[a].low<c.houses[b].low : a<b; });
    for (const auto k:hang) {
        auto& h=c.houses[k]; const auto& q=h.rings[0]; const double e=1/unit; float under=0; bool held=false;
        const auto probe=[&](double x, double y) { for (std::size_t n=0;n<c.houses.size() && !held;++n) { const auto& b=box[n]; if (n==k || x<b.x0 || y<b.y0 || x>b.x1 || y>b.y1) continue; const auto& o=c.houses[n]; if (o.low>=h.low || !in(o,x,y)) continue; if (o.height>=h.low-1.5f) held=true; else under=std::max(under,o.height); } };
        probe(h.middle.x,h.middle.y); const std::size_t step=1+q.size()/24;
        for (std::size_t i=0;i<q.size() && !held;i+=step) { const double dx=q[i].x-h.middle.x, dy=q[i].y-h.middle.y, l=std::max(std::hypot(dx,dy),1e-6); probe(q[i].x+dx/l*e,q[i].y+dy/l*e); if (!held) probe(q[i].x-dx/l*e*.5,q[i].y-dy/l*e*.5); }
        if (!held) h.low=std::max(under-.5f,0.f);
    }
}
}

/// The two ways of one street are two lines on the map, each as wide as a street by itself: they get what lies between them.
inline void abreast(Cell& c) {
    struct Piece { std::size_t road; double x, y, dx, dy, half; }; std::vector<Piece> all; std::unordered_map<std::uint32_t,std::vector<std::uint32_t>> at; const double unit=c.metres/kUnit;
    const auto key=[](double x, double y) { return std::uint32_t(int(std::floor(x/1024))+64)<<16|std::uint32_t((int(std::floor(y/1024))+64)&0xffff); };
    const auto fits=[](const Road& r) { return r.way>=Motorway && r.way<=Unclassified && !r.link && !r.tunnel; };
    for (std::size_t k=0;k<c.roads.size();++k) if (const auto& r=c.roads[k]; fits(r)) for (std::size_t i=1;i<r.line.size();++i) {
        const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy); if (l*unit<2) continue; const int n=1+int(l/900);
        for (int q=0;q<n;++q) { const double f=(q+.5)/n; all.push_back({k,r.line[i-1].x+dx*f,r.line[i-1].y+dy*f,dx/l,dy/l,l/n/2}); at[key(all.back().x,all.back().y)].push_back(std::uint32_t(all.size()-1)); } }
    std::vector<std::vector<std::array<double,2>>> seen(c.roads.size()); std::vector<double> length(c.roads.size(),0);
    for (const auto& p:all) {
        length[p.road]+=p.half; double best=1e9;
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) if (const auto k=at.find(key(p.x+i*1024,p.y+j*1024)); k!=at.end()) for (const auto n:k->second) { const auto& o=all[n]; if (o.road==p.road || std::fabs(o.dx*p.dx+o.dy*p.dy)<.97) continue;
            const double x=o.x-p.x, y=o.y-p.y, along=std::fabs(x*p.dx+y*p.dy), off=std::fabs(-x*p.dy+y*p.dx)*unit; if (along>p.half+o.half || off<3 || off>(c.roads[p.road].wide+c.roads[o.road].wide)*.5+1) continue; best=std::min(best,off); }
        if (best<1e8) seen[p.road].push_back({best,p.half});
    }
    for (std::size_t k=0;k<seen.size();++k) { auto& v=seen[k]; double sum=0; for (const auto& a:v) sum+=a[1]; if (v.empty() || sum<length[k]*.4) continue; std::sort(v.begin(),v.end()); c.roads[k].wide=std::min(c.roads[k].wide,float(std::max(v[v.size()/2][0]*.97,3.4))); }
}
namespace detail {
/// Takes from the streets of a zone what has no business there.
inline void quiet(Cell& c, const Zones& zones) {
    if (zones.near.empty()) return; const auto dead=[&](const Point& p) { return zones.at(p.x,p.y)==Deserted; };
    std::erase_if(c.lamps,dead); std::erase_if(c.signals,dead); std::erase_if(c.cars,[&](const Car& o) { const Zone z=zones.at(o.at.x,o.at.y); return z==Deserted || (z==Guarded && chance(mix(std::uint32_t(o.at.x)*31u+std::uint32_t(o.at.y)))<.8f); });
    std::erase_if(c.lanes,[&](const Course& o) { return zones.at(o.at.x,o.at.y)!=Lived; });
}
}
inline void overWater(Cell& c);
inline void approaches(Cell& c);
inline void survey(Cell& c);
inline void span(Cell& c);
inline void clearDecks(Cell& c);
/// Where no houses stand along a road it has no pavements, no kerb, no lamps but those of the map, and nobody parks: two lanes and a bare verge. A road that leaves a town is cut there.
inline void country(Cell& c) {      // a house counts by its corners, four of them, and a palace by its ground
    double built=0; for (const auto& h:c.houses) if (!h.part) built+=h.area; if (built>.1*c.metres*c.metres) return;       // the middle of a city: its quays and squares are no country
    const double unit=c.metres/kUnit, tile=100/unit; struct Spot { Point at; float area; }; std::unordered_map<std::int64_t,std::vector<Spot>> near; const auto key=[](double x, double y) { return std::int64_t(std::floor(y))*100000+std::int64_t(std::floor(x)); };
    for (const auto& h:c.houses) if (!h.part && !h.rings.empty() && !h.rings[0].empty()) for (std::size_t n=h.rings[0].size(), i=0;i<n;i+=std::max<std::size_t>(1,n/4)) { const Point p=h.rings[0][i]; near[key(p.x/tile,p.y/tile)].push_back({p,h.area/float(std::min<std::size_t>(n,4))}); }
    const auto lived=[&](double x, double y) { int close=0, all=0; float area=0; for (int j=-2;j<=2;++j) for (int i=-2;i<=2;++i) if (const auto k=near.find(key(x/tile+i,y/tile+j)); k!=near.end()) for (const auto& p:k->second) { const double d=std::hypot(p.at.x-x,p.at.y-y)*unit; close+=d<90; if (d<200) ++all, area+=p.area; if (close>11 || all>31 || area>4000) return true; } return false; };
    const auto plain=[](Road& r) { r.open=r.through=true; if (r.single) return; const float usual=r.way<=Primary ? 8.5f : r.way<=Tertiary ? 7.f : 6.f; r.wide=std::min(r.wide,usual); };
    std::vector<Road> more; for (auto& r:c.roads) { if (r.way<Primary || r.way>Living || r.link || r.earth || r.tunnel || r.strip || r.bridge || r.closed || r.line.size()<2) continue;
        // Knots of the map may lie far apart, so the way is looked at every 25 m and cut there; a stretch below 60 m goes with the one before it.
        Ring line{r.line[0]}; std::vector<bool> free; for (std::size_t i=1;i<r.line.size();++i) { const Point a=r.line[i-1], b=r.line[i]; const int n=std::max(1,int(std::hypot(b.x-a.x,b.y-a.y)*unit/25)); for (int k=1;k<=n;++k) { const double t=(k-.5)/n; free.push_back(!lived(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t)); line.push_back(k==n ? b : Point{std::int32_t(std::lround(a.x+(b.x-a.x)*double(k)/n)),std::int32_t(std::lround(a.y+(b.y-a.y)*double(k)/n))}); } }
        std::vector<std::size_t> cut{0}; double run=0; for (std::size_t i=1;i<free.size();++i) { run+=std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y)*unit; if (free[i]==free[i-1]) continue; if (run<60) free[i]=free[i-1]; else cut.push_back(i), run=0; }
        if (cut.size()==1) { if (free[0]) plain(r); continue; }
        cut.push_back(free.size()); const Road whole=r; for (std::size_t k=1;k<cut.size();++k) { Road piece=whole; piece.line.assign(line.begin()+std::ptrdiff_t(cut[k-1]),line.begin()+std::ptrdiff_t(cut[k]+1)); if (free[cut[k-1]]) plain(piece); if (k==1) r=std::move(piece); else more.push_back(std::move(piece)); } }
    for (auto& r:more) c.roads.push_back(std::move(r));
}

/// The second half of finish(), five times as long as the first: how cars drive, what stands in the streets and what grows there.
inline void people(Cell& c) {
    using namespace detail;
    if (c.peopled) return;
    c.peopled=true; if (c.z<14) return;       // not for the roads of a whole region
    const Zones zones(c); furnish(c); hush(c); plant(c); weed(c); quiet(c,zones); settle(c,GoneTrees|GoneThings); overWater(c); clearDecks(c);
}
/// all: false leaves out people(). Plain houses, mesh() of detail 2, are the same without it.
inline void finish(Cell& c, bool all=true) {
    using namespace detail;
    if (c.finished) return;
    c.finished=true;
    const Habit way=habit(c.lat,c.lon); const double unit=c.metres/kUnit;
    double covered=0;
    for (auto& h:c.houses) measure(h,unit);
    const auto clear=[&](const auto& w, double metres) {      // a model stands there instead
        const double n=16384, x=((w.lon+180)/360*n-c.x)*kUnit, y=((.5-std::log(std::tan(planet::kPi/4+w.lat*planet::kPi/360))/(2*planet::kPi))*n-c.y)*kUnit; std::erase_if(c.houses,[&](House_& h) { if (std::hypot(h.middle.x-x,h.middle.y-y)*unit>=metres) return false; if (h.low<3) c.models.push_back(std::move(h.rings)); return true; }); };
    // What grows and what lies bare is in the satellite's picture, sharper than the map has it.
    std::erase_if(c.patches,[&](const Patch& p) { if ((p.kind!=Lawn && p.kind!=Wood_ && p.kind!=Sand && p.kind!=Waste) || p.rings.empty()) return false;
        std::size_t in=0; for (const auto& q:p.rings[0]) { const Vec d=c.direction(q.x,q.y); in+=planet::pictured(planet::latitude(d),planet::longitude(d)); } return in*2>p.rings[0].size(); });
    const double wide=6371000*planet::kPi/180; for (const auto& r:kRuins) if (std::hypot(c.lat-r.lat,c.lon-r.lon)<.12) {      // the model of the ruins has its own
        const double north=wide, east=wide*std::cos(r.lat*planet::kPi/180); const auto in=[&](Point p) { const Vec d=c.direction(p.x,p.y); return planet::beyond(r.around,(planet::longitude(d)-r.lon)*east,(planet::latitude(d)-r.lat)*north)<0; };
        const auto most=[&](const Ring& l) { std::size_t k=0; for (const auto& p:l) k+=in(p); return k*2>l.size(); }; const auto one=[&](const auto& t) { return in(t.at); };
        std::erase_if(c.houses,[&](const House_& h) { return in(h.middle); }); std::erase_if(c.patches,[&](const Patch& p) { return !p.rings.empty() && most(p.rings[0]); }); std::erase_if(c.lamps,in); std::erase_if(c.signals,in); std::erase_if(c.cars,one); 
        std::vector<Road> roads; for (auto& q:c.roads) { if (q.way==Rail || q.way<=Tertiary || std::none_of(q.line.begin(),q.line.end(),in)) { roads.push_back(std::move(q)); continue; } Road piece=q; piece.line.clear(); const auto put=[&] { if (piece.line.size()>1) roads.push_back(piece); piece.line.clear(); }; for (const auto& p:q.line) if (in(p)) put(); else piece.line.push_back(p); put(); } c.roads=std::move(roads);
        // Last of the areas, over all the others: here the ground is the model's (kRuins), the city paints nothing.
        const double n=std::ldexp(1.,c.z); Ring ring; for (const auto& p:r.around) { const double la=r.lat+p.y/north, lo=r.lon+p.x/east; ring.push_back({std::int32_t(std::lround(((lo+180)/360*n-c.x)*kUnit)),std::int32_t(std::lround(((.5-std::log(std::tan(planet::kPi/4+la*planet::kPi/360))/(2*planet::kPi))*n-c.y)*kUnit))}); }
        c.patches.push_back({Ruins,{std::move(ring)}}); }
    if (c.z==14) { for (const auto& w:kLandmarks) clear(w,w.clear); for (const auto& w:kCleared) clear(w,w.metres); }
    clearPlaces(c); clearWall(c); survey(c); span(c); carFree(c); country(c);
    const Zones zones(c);
    for (const auto& w:zones.near) if (w.tanks) std::erase_if(c.houses,[&](const House_& h) { if (h.rings.empty() || std::hypot(h.middle.x-w.x,h.middle.y-w.y)>w.r) return false; const auto& r=h.rings[0]; double a=0, l=0;
        for (std::size_t i=0;i<r.size();++i) { const auto& p=r[i]; const auto& q=r[(i+1)%r.size()]; a+=double(p.x)*q.y-double(q.x)*p.y; l+=std::hypot(q.x-p.x,q.y-p.y); } return 2*planet::kPi*std::fabs(a)>.9*l*l; });
    domes(c); const auto of=kin(c);
    if (!zones.near.empty()) for (auto& h:c.houses) { const Zone z=zones.at(h.middle.x,h.middle.y); if (z==Lived) continue; const auto k=mix(std::uint32_t(h.middle.x)*31u+std::uint32_t(h.middle.y)); if (h.roof==AnyRoof) h.roof=FlatRoof;
        if (z==Guarded) { if (h.use==Unknown || h.use==House || h.use==Hall || h.use==Shop) h.use=h.area<70 ? Shed : Works; if (h.floors>2 && h.use==Works) h.use=Office; if (h.stuff==AnyStuff) h.stuff=chance(k)<.45f ? Metal : Concrete; if (h.height<=0 && !h.counted) h.height=h.area<70 ? 3.f : h.area<600 ? 4.5f+4*chance(k^3) : 7+6*chance(k^3); }       // else it would take the height of the reactor next door
        else { if (h.use!=Shed && h.use!=Canopy && h.use!=Works) h.use=h.area<40 ? Shed : Left; if (h.stuff==AnyStuff) h.stuff=h.floors<4 && chance(k)<.4f ? Brick : Concrete;
            if (!h.hasWall && h.stuff!=Brick) { static constexpr std::uint32_t pale[6]={0xb9b5a8,0xa9a79c,0xc2bba9,0xb0ab9b,0xa3a49e,0xbdb39c}; h.wall=paint(jitter(hex(pale[k%6]),k)); h.hasWall=true; } } }
    for (auto& h:c.houses) { measure(h,unit); if (!h.part) covered+=h.area; }
    // How closely the houses stand where there are houses at all.
    std::vector<float> block(33*33,0);
    for (const auto& h:c.houses) if (!h.part) block[std::size_t(std::clamp(h.middle.y/1024,0,32)*33+std::clamp(h.middle.x/1024,0,32))]+=h.area;
    const float cell=float(c.metres*c.metres/1024);
    const auto dense=[&](Point p) { const int i=std::clamp(p.x/1024,0,32), j=std::clamp(p.y/1024,0,32); float s=0, n=0; for (int y=std::max(j-1,0);y<=std::min(j+1,31);++y) for (int x=std::max(i-1,0);x<=std::min(i+1,31);++x) { s+=block[std::size_t(y*33+x)]; ++n; } return n>0 ? std::min(s/n/cell,.8f) : 0.f; };
    // Neighbours of the same kind and size tell the most.
    struct Known { Point at; float height; int size; };
    const auto sizeOf=[](float a) { return a<60 ? 0 : a<180 ? 1 : a<700 ? 2 : 3; };
    std::array<std::vector<Known>,Left+1> known;
    for (std::size_t k=0;k<c.houses.size();++k) {
        auto& h=c.houses[k]; h.seed=h.name ? std::uint8_t(mix(h.name)) : std::uint8_t(mix(std::uint32_t(h.middle.x)*73856093u^std::uint32_t(h.middle.y)*19349663u));
        if (!h.measured && h.counted && h.floors>0) h.height=h.floors*(h.use==Flats || h.use==Unknown || h.use==Left ? way.storey : storey(h.use))+(h.use==House ? .5f : 1.2f);
        if (!h.part && h.height>0) known[h.use].push_back({h.middle,h.height,sizeOf(h.area)});
    }
    // A nameless outline on a lawn is a kiosk or a pavilion, not a house of six storeys.
    struct Green { const std::vector<Ring>* rings; int x0, y0, x1, y1; }; std::vector<Green> greens;
    for (const auto& a:c.patches) if ((a.kind==Lawn || a.kind==Wood_ || a.kind==Pitch || a.kind==Playground) && !a.rings.empty()) { Green g{&a.rings,1<<30,1<<30,-(1<<30),-(1<<30)}; for (const auto& p:a.rings[0]) g.x0=std::min(g.x0,p.x), g.y0=std::min(g.y0,p.y), g.x1=std::max(g.x1,p.x), g.y1=std::max(g.y1,p.y); greens.push_back(g); }
    const auto onLawn=[&](Point p, double wide=0) { for (const auto& g:greens) { if (std::min(g.x1-g.x0,g.y1-g.y0)<wide || p.x<g.x0 || p.y<g.y0 || p.x>g.x1 || p.y>g.y1) continue; bool in=false; for (const auto& q:*g.rings) for (std::size_t i=0,j=q.size()-1;i<q.size();j=i++) if ((q[i].y>p.y)!=(q[j].y>p.y) && p.x<double(q[j].x-q[i].x)*(p.y-q[i].y)/double(q[j].y-q[i].y)+q[i].x) in=!in; if (in) return true; } return false; };
    for (auto& h:c.houses) if (h.height<=0 && h.use==Unknown && !h.part && h.area<1500 && onLawn(h.middle)) { h.height=h.area<250 ? 3.2f : 4.6f; if (h.roof==AnyRoof && h.area>250) h.roof=FlatRoof; }
    // In a large park nobody keeps an office over a shop front: pavilions, museums, lodges, of brick or stone under a pitched roof.
    for (auto& h:c.houses) if (!h.part && (h.use==Unknown || h.use==Office || h.use==Shop || h.use==Hall) && (h.height<14 || h.area>800) && h.height<34 && onLawn(h.middle,260/(c.metres/kUnit))) {
        const float t=chance(std::uint32_t(h.middle.x)*73856093u^std::uint32_t(h.middle.y)*19349663u^77u); h.use=Hall; if (h.stuff==AnyStuff) h.stuff=t<.45f ? Brick : Stone; if (h.roof==AnyRoof) h.roof=h.area<700 ? (t*10-std::floor(t*10)<.5f ? Hipped : Gabled) : FlatRoof; }
    for (auto& h:c.houses) {
        const std::uint32_t s=std::uint32_t(std::uint32_t(h.middle.x)*73856093u)^std::uint32_t(std::uint32_t(h.middle.y)*19349663u);
        const float r=chance(s^11), q=chance(s^12); if (h.cut) h.roof=FlatRoof;
        if (h.use==Canopy && (h.floors>2 || h.area>1200)) h.use=Hall;       // the roof over a court or a hall: its walls are drawn, not four posts
        if (h.height<=0 && h.cut) h.height=way.storey*(h.use==House || h.use==Shed ? 2 : h.use==Works || h.use==Shop ? 2.5f : 3+int(chance(h.name)*3))+.8f;
        if (h.height<=0) {
            const auto& list=known[h.use]; const Known* best=nullptr; double near=1e18;
            for (const auto& n:list) { if (n.size!=sizeOf(h.area)) continue; const double dx=n.at.x-h.middle.x, dy=n.at.y-h.middle.y, d=(dx*dx+dy*dy)*(.6+.8*chance(s^std::uint32_t(n.at.x))); if (d<near) near=d, best=&n; }
            const float full=dense(h.middle);
            if (best && near<double(6000)*6000 && !h.part && h.area>40) h.height=best->height;
            else if (h.use==Shed) h.height=h.area<60 ? 2.6f : 3.6f;
            else if (h.use==Canopy) h.height=4;
            else if (h.use==Temple) h.height=std::clamp(std::sqrt(h.area)*.7f,6.f,24.f);
            else if (h.use==Works) h.height=6+q*4;
            else if (h.use==Shop) h.height=h.area>1500 ? 8.f : 4.5f;
            else if (h.use==Hall) h.height=9+q*5;
            else if (h.use==House) h.height=5.5f+q*2;
            else if (h.area<45) h.height=2.8f;
            else { const float floors=1.6f+full*11*(.65f+.7f*r)*(h.area<120 ? .75f : 1.f); h.height=way.storey*std::round(std::max(floors,1.f))+.8f; if (h.use==Office || h.use==Flats) h.height=std::max(h.height,way.storey*4); }
            // Nobody builds a needle on a guess.
            h.height=std::min(h.height,3+2.6f*std::sqrt(h.area));
        }
        h.height=std::clamp(h.height,1.8f,1000.f); h.low=std::clamp(h.low,0.f,h.height-.4f);
        if (h.use==Canopy && h.low<=0) h.low=std::max(h.height-.5f,0.f);
        const bool small=h.area<420 && h.height<13 && !h.part;
        if (h.roof==AnyRoof) {
            h.roof=FlatRoof;
            if (way.mansard>0 && h.height>10 && h.height<32 && h.area>50 && h.area<7000 && h.use!=Office && h.use!=Works && r<way.mansard) h.roof=Mansard;
            else if (russian(c.lat,c.lon) && h.height<19 && h.area>60 && h.area<6000 && !h.part && h.use!=Works && h.use!=Canopy && r<.88f) h.roof=h.area<140 && q<.4f ? Gabled : Hipped;     // sheet iron over a loft: the old streets have hardly a flat roof
            else if (dutch(c.lat,c.lon) && h.area>28 && h.area<300 && h.height<21 && !h.part && h.use!=Works && h.use!=Canopy && r<.88f) h.roof=Gabled;
            else if (small && h.area>28 && h.use!=Shop && h.use!=Works && h.use!=Canopy && r<way.pitched) h.roof=h.use==Shed ? (q<.5f ? Lean : Gabled) : q<.55f ? Gabled : Hipped;
            else if (way.palette==0 && way.pitched>.4f && h.height<26 && h.area<1500 && h.use!=Works && h.use!=Shop && h.use!=Canopy && !h.part && r<way.pitched*.9f) h.roof=Hipped;
            else if (h.use==Temple && h.area<1800 && way.palette!=3 && !h.part) h.roof=Gabled;
        }
        if (h.roofHeight<0) h.roofHeight=-1;
        {
        // Paint: the parts of a house take after the largest of them.
        const auto& root=c.houses[of[std::size_t(&h-c.houses.data())]]; const std::uint32_t own=s; const auto s=std::uint32_t(std::uint32_t(root.middle.x)*73856093u)^std::uint32_t(std::uint32_t(root.middle.y)*19349663u); const float r=chance(s^11), q=chance(s^12); (void)own; h.seed=root.seed;
        if (h.part && &h!=&root && h.stuff==AnyStuff) h.stuff=root.stuff;
        static constexpr std::uint32_t walls[6][8]={
            {0xe6dcc6,0xd9c49b,0xd8b98a,0xcfc6b8,0xe2d3b0,0xc9a582,0xdedad0,0xc2b59f},
            {0xddd2b8,0xd6caae,0xe2d9c4,0xcfc3a8,0xd9cfba,0xe0d6bd,0xc8bda6,0xd4c6a4},
            {0x8d5a45,0x9c6a50,0x7c4a3a,0xb89878,0xa7785c,0xcabfae,0x94867a,0x6e4a40},
            {0xcfb68f,0xc4a57c,0xb99a72,0xd8c4a0,0xc9b08a,0xb08c66,0xddceb2,0xc0a888},
            {0xd4d0c6,0xc6c3ba,0xdcd0b0,0xb9b5ab,0xd6cbb6,0xc9b48e,0xb58d72,0xe0ddd4},
            {0xd8d6d0,0xc8c8c4,0xbfb9ae,0xe0ddd6,0xb4b2ac,0xd2c8b8,0xa9a49a,0xcdd0d0}};
        static constexpr std::uint32_t tall[8]={0x8fa0aa,0x7c8b96,0xa8aeb0,0x6d7780,0xb7b3a8,0x9aa7a8,0x5f6a74,0xc3c2bc};
        const bool tower=h.height>45 && (h.use==Office || h.use==Unknown || h.height>90);
        if (h.stuff==AnyStuff) h.stuff=tower && r<(h.height>130 ? .8f : c.lon<-60 && c.lat>24 ? .5f : way.palette==5 ? .42f : way.palette==3 ? (c.lon>45 && c.lon<60 ? .6f : .2f) : .4f) ? Glass : way.palette==2 && r<.6f ? Brick : way.palette==1 ? Stone : h.use==Works ? Metal : Plaster;
        // Which hands built it: by country, by use, by height, and among those by chance.
        {
            const float t=chance(s^21); const bool russia=way.palette==4 || russian(c.lat,c.lon), america=c.lon<-60 && c.lat>24, core=russia && oldTown(c.lat,c.lon), low=h.height<9 && h.area<320 && !core;
            if (h.use==Hall && h.stuff==Stone && h.height<34) h.front=Classical;
            else if (h.use==Temple) h.front=way.palette==3 || way.palette==5 ? East : russia ? Classical : Church;
            else if (h.use==Works || h.use==Shed || h.use==Canopy) h.front=Plant;
            else if (h.use==Left) h.front=h.stuff==Brick ? BrickBlock : Panels;
            else if (h.stuff==Glass) h.front=Tower;
            else if (h.stuff==Wood || (low && (america || russia || c.lat>57) && h.use!=Office && h.use!=Shop && h.stuff!=Brick && t<.7f)) h.front=Boards;
            else if (h.height>45) h.front=t<.35f ? Bureau : way.palette==5 ? East : way.palette==2 && t<.8f ? Terrace : Panels;
            else if (h.use==Office && t<.6f && way.palette!=1 && !(core && h.height<32)) h.front=Bureau;
            else if (way.palette==1) h.front=h.height>11 && t<.86f ? Haussmann : h.height>24 ? Panels : Classical;
            else if (core && h.height<32) h.front=Classical;
            else if (russia) h.front=h.height>19 ? (t<.75f ? Panels : BrickBlock) : h.height>13 ? (t<.12f ? BrickBlock : Classical) : t<.04f ? BrickBlock : Classical;
            else if (way.palette==2) h.front=h.height>28 && !america && t<.6f ? Panels : t<.12f ? Classical : Terrace;
            else if (way.palette==3) h.front=h.height>16 && t<.5f ? East : t<.8f ? South : East;
            else if (way.palette==5) { const float core=dense(h.middle); h.front=t<(core>.42f && h.height>14 ? .42f : .16f) ? Bureau : East; if (h.front==East && core>.42f && h.height>17 && t>.80f && !h.hasWall) h.stuff=Glass, h.front=Tower; }
            else h.front=h.height>24 ? Panels : std::fabs(c.lat)<46 ? South : t<.12f ? BrickBlock : Classical;
            if (h.front==BrickBlock || (h.front==Terrace && t>.12f && h.stuff!=Stone)) h.stuff=Brick;
            else if (core && h.front==Classical && (!h.hasWall || h.stuff==Brick)) h.stuff=Plaster;
            else if (h.stuff==Brick && !h.hasWall && h.front!=Terrace) h.front=h.height>13 && way.palette!=2 ? BrickBlock : Terrace;
        }
        if (h.hasWall) h.wall=paint(h.made ? h.wall : calm(h.wall));
        else if (h.stuff==Glass) h.wall=paint(jitter(hex(tall[h.seed&7]),s));
        else if (h.stuff==Brick && dutch(c.lat,c.lon)) { static constexpr std::uint32_t brick[8]={0x5d4236,0x6e4b3b,0x7f4c3b,0x4b3c36,0x8a6450,0x3c3836,0x965f48,0xc6bba8}; h.wall=paint(jitter(hex(brick[(h.seed>>1)&7]),s)); }
        else if (h.stuff==Brick) h.wall=paint(jitter(hex(walls[2][(h.seed>>1)%5]),s));
        else if (h.use==Works) h.wall=paint(jitter(hex(q<.5f ? 0xb9bcbc : 0xa8a096),s));
        else if (h.front==Classical && russian(c.lat,c.lon)) { static constexpr std::uint32_t old[16]={0xe8d29c,0xe6cda0,0xdfc08a,0xe9dcc0,0xdcc0a8,0xc3ccb4,0xe2dccd,0xd9b48c,0x8cc0bb,0xdfa48e,0xc9785c,0xa5bf9c,0xe6c26c,0xb4c4d2,0xefe6d4,0xd6a86e}; h.wall=paint(jitter(hex(old[h.seed&15]),s)); }       // the plaster of the old towns: ochre, cream, rose, pale green
        else h.wall=paint(jitter(hex(walls[way.palette][h.seed&7]),s));
        static constexpr std::uint32_t clay[4]={0x94654e,0x875a47,0xa07460,0x7a5244}, slate[4]={0x5a5f66,0x4c5056,0x6b6a68,0x575049}, zinc[4]={0x8d959c,0x9aa1a6,0x7f878e,0x888d90}, felt[8]={0x8c8a84,0x9b988f,0x77756f,0xa9a69d,0x6a6964,0xb8b5ac,0x878a8a,0x9e958a}, dust[4]={0xb7a585,0xc4b292,0xa79373,0xbbaf99};
        if (h.hasRoof) h.top=paint(h.made ? h.top : calm(h.top),.42f);
        else {
            const int k=(h.seed>>3)&3;
            const std::uint32_t v=h.roof==FlatRoof ? (way.palette==3 ? dust[k] : way.palette==1 && q<.7f ? zinc[k] : felt[h.seed>>5]) : h.roof==Mansard ? (q<.60f ? zinc[k] : q<.93f ? slate[k] : clay[k]) : h.stuff==Glass ? tall[h.seed&7] : h.roof==Dome || h.roof==Onion ? (q<.4f ? 0xb08d3c : 0x6f8f86) :
                way.palette==1 ? (q<.6f ? zinc[k] : slate[k]) : way.palette==2 ? (q<.6f ? slate[k] : clay[k]) : way.palette==4 || c.lat>54 ? (q<.55f ? zinc[k] : q<.8f ? 0x7a4a3a : 0x58705c) : way.palette==5 ? (q<.6f ? slate[k] : 0x6d7f94) : clay[k];
            h.top=paint(jitter(hex(v),s^3));
        }
        }
    }
    {   // what the map painted on one part, the rest of that house wears too
        std::unordered_map<std::size_t,std::size_t> told; for (std::size_t k=0;k<c.houses.size();++k) if (const auto& h=c.houses[k]; h.part && h.hasWall) { const auto [at,fresh]=told.try_emplace(of[k],k); if (!fresh && c.houses[at->second].area<h.area) at->second=k; }
        for (std::size_t k=0;k<c.houses.size();++k) if (auto& h=c.houses[k]; h.part && !h.hasWall) if (const auto at=told.find(of[k]); at!=told.end()) h.wall=c.houses[at->second].wall;
    }
    // Colours that everybody knows and the map does not have. By eye, not measured.
    struct Known_ { double lat, lon, round; std::uint32_t wall, top, domes[5]; };
    static constexpr Known_ kKnown[]={{55.75252,37.62309,34,0xa5533e,0x3f7a5a,{0x2f6f4d,0xb8432f,0x3c6fa6,0xc9a23c,0x5f9a4a}}};
    for (const auto& w:kKnown) { const double n=16384, x=((w.lon+180)/360*n-c.x)*kUnit, y=((.5-std::log(std::tan(planet::kPi/4+w.lat*planet::kPi/360))/(2*planet::kPi))*n-c.y)*kUnit; if (c.z!=14 || x<-4000 || y<-4000 || x>kUnit+4000 || y>kUnit+4000) continue; int dome=0;
        for (auto& h:c.houses) if (std::hypot(h.middle.x-x,h.middle.y-y)*unit<w.round) { if (!h.hasWall) h.wall=paint(rich(hex(chance(mix(std::uint32_t(h.middle.x^h.middle.y)+std::uint32_t(h.low*10)))<.22f && h.height-h.low<2 ? 0xe4ddd0 : w.wall))); const bool top=h.roof==Onion || h.roof==Dome; if (!h.hasWall) h.stuff=Brick; if (!h.hasRoof || top) h.top=paint(rich(hex(top ? w.domes[dome%5] : w.top))); if (top) { static constexpr std::uint8_t skins[5]={1|1<<5,2|2<<5,1|0<<5,2|2<<5,3|0<<5}; h.dome=skins[dome++%5]; } } }
    bare(c);
    abreast(c); approaches(c);
    // Lamps stand where the map has them; streets without any get their own, now on one side and now on the other; a boulevard has them every 32 m on both.
    std::vector<std::uint8_t> lit(65*65,0);
    for (const auto& p:c.lamps) lit[std::size_t(std::clamp(p.y/512,0,64)*65+std::clamp(p.x/512,0,64))]=1;
    for (const auto& r:c.roads) {
        if (r.way>Pedestrian || r.bridge || r.earth || r.strip || r.open || (r.way==Service && r.wide<3.5f)) continue;
        const double gap=(r.way==Service ? 45 : r.way<=Trunk ? 38 : 32)/unit*(r.wide>13 ? .5 : r.wide>9 ? .75 : 1); double left=gap*.5; int side=int(mix(std::uint32_t(r.line[0].x))&1);
        for (std::size_t i=1;i<r.line.size();++i) {
            const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::hypot(dx,dy); double t=left;
            for (;t<l;t+=gap,side^=1) {
                const double off=(r.wide*.5+.9)/unit*(side ? 1 : -1); const Point p{std::int32_t(r.line[i-1].x+dx*t/l-dy/l*off),std::int32_t(r.line[i-1].y+dy*t/l+dx/l*off)};
                if (p.x<0 || p.y<0 || p.x>=kUnit || p.y>=kUnit || lit[std::size_t(p.y/512*65+p.x/512)]==1) continue;
                c.lamps.push_back(p);
            }
            left=t-l;
        }
    }
    // The paths of a park have low lanterns of their own.
    if (c.z>=14) { std::unordered_map<std::uint64_t,char> had; const auto cell=[&](double x, double y) { const double e=13/unit; return std::uint64_t(std::uint32_t(std::floor(x/e)))<<32|std::uint32_t(std::int32_t(std::floor(y/e))); };
        for (const auto& r:c.roads) if ((r.way==Footway || r.way==Pedestrian) && !r.bridge && !r.tunnel && !r.earth && !r.crossing && r.line.size()>1 && onLawn(r.line[r.line.size()/2],200/unit)) { const double gap=27/unit; double left=gap*.5; int side=int(mix(std::uint32_t(r.line[0].x))&1);
            for (std::size_t i=1;i<r.line.size();++i) { const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, l=std::max(std::hypot(dx,dy),1e-9); double t=left; for (;t<l;t+=gap,side^=1) { const double off=(std::max(r.wide,1.2f)*.5+.7)/unit*(side ? 1 : -1), x=r.line[i-1].x+dx*t/l-dy/l*off, y=r.line[i-1].y+dy*t/l+dx/l*off;
                if (x<0 || y<0 || x>=kUnit || y>=kUnit || lit[std::size_t(int(y)/512*65+int(x)/512)] || !had.try_emplace(cell(x,y),1).second) continue; c.lamps.push_back({std::int32_t(x),std::int32_t(y)}); } left=t-l; } } }
    if (c.z>=14) {          // a drive that no street leads to is for those on foot
        std::unordered_map<std::uint64_t,int> node; std::vector<int> root; const auto find=[&](int i) { while (root[std::size_t(i)]!=i) i=root[std::size_t(i)]=root[std::size_t(root[std::size_t(i)])]; return i; };
        const auto at=[&](Point q) { const auto [i,fresh]=node.try_emplace(std::uint64_t(std::uint32_t(q.x/8))<<32|std::uint32_t(q.y/8),int(root.size())); if (fresh) root.push_back(int(root.size())); return i->second; };
        const int street=at({-1<<20,-1<<20}); const auto border=[](Point q) { return q.x<=0 || q.y<=0 || q.x>=kUnit || q.y>=kUnit; };
        for (const auto& r:c.roads) if (r.way<=Service && r.way!=NoWay) for (const auto& q:r.line) { root[std::size_t(find(at(q)))]=find(at(r.line[0])); if (r.way<Service || border(q)) root[std::size_t(find(at(q)))]=find(street); }
        for (auto& r:c.roads) if (r.way==Service && !r.strip && !r.tunnel && find(at(r.line[0]))!=find(street)) r.way=Pedestrian;
    }
    settle(c,GoneLamps); land(c); if (all) people(c);
}

// ---- triangles

namespace detail {
struct P2 { double x=0, y=0; };
inline double turn(P2 a, P2 b, P2 c) { return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x); }
/// Ear clipping with the courts joined to the outline. Indices run over all rings in order.
inline std::vector<std::uint32_t> ears(const std::vector<std::vector<P2>>& rings) {
    std::vector<P2> p; std::vector<std::uint32_t> out, loop;
    std::vector<std::vector<std::uint32_t>> parts;
    for (const auto& r:rings) {
        std::vector<std::uint32_t> q; for (const auto& v:r) { q.push_back(std::uint32_t(p.size())); p.push_back(v); }
        double s=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) s+=r[j].x*r[i].y-r[i].x*r[j].y;
        if ((s>0)!=parts.empty()) std::reverse(q.begin(),q.end());      // the outline turns left, courts right
        if (q.size()>=3) parts.push_back(std::move(q)); else if (parts.empty()) return out;
    }
    if (parts.empty()) return out;
    loop=parts[0];
    std::sort(parts.begin()+1,parts.end(),[&](const auto& a, const auto& b) { const auto m=[&](const auto& q) { double x=-1e300; for (const auto i:q) x=std::max(x,p[i].x); return x; }; return m(a)>m(b); });
    for (std::size_t k=1;k<parts.size();++k) {
        auto& q=parts[k]; const auto far=std::size_t(std::max_element(q.begin(),q.end(),[&](auto a, auto b) { return p[a].x<p[b].x; })-q.begin());
        const P2 m=p[q[far]]; double best=1e300; std::size_t at=loop.size();
        for (std::size_t i=0;i<loop.size();++i) {      // the edge to the right of the court
            const P2 a=p[loop[i]], b=p[loop[(i+1)%loop.size()]]; if (a.y>m.y || b.y<m.y || a.y==b.y) continue;
            const double x=a.x+(m.y-a.y)/(b.y-a.y)*(b.x-a.x); if (x<m.x || x>=best) continue; best=x; at=a.x>b.x ? i : (i+1)%loop.size();
        }
        if (at==loop.size()) continue;
        const P2 hit{best,m.y}, v=p[loop[at]]; double least=1e300; std::size_t pick=at;
        for (std::size_t i=0;i<loop.size();++i) {      // nothing may stand between
            const P2 w=p[loop[i]]; if (i==at || w.x<m.x) continue;
            const double a=turn(m,hit,w), b=turn(hit,v,w), c=turn(v,m,w);
            if ((a>=0 && b>=0 && c>=0) || (a<=0 && b<=0 && c<=0)) { const double t=std::fabs(w.y-m.y)/std::max(w.x-m.x,1e-9); if (t<least && turn(p[loop[(i+loop.size()-1)%loop.size()]],w,p[loop[(i+1)%loop.size()]])<=0) least=t, pick=i; }
        }
        std::vector<std::uint32_t> in; for (std::size_t i=0;i<=q.size();++i) in.push_back(q[(far+i)%q.size()]);
        in.push_back(loop[pick]); loop.insert(loop.begin()+std::ptrdiff_t(pick)+1,in.begin(),in.end());
    }
    const auto n=loop.size(); std::vector<std::uint32_t> next(n), back(n); for (std::size_t i=0;i<n;++i) next[i]=std::uint32_t((i+1)%n), back[i]=std::uint32_t((i+n-1)%n);
    // Only corners that turn right can stand inside an ear.
    std::vector<std::uint32_t> sharp; for (std::uint32_t i=0;i<n;++i) if (turn(p[loop[back[i]]],p[loop[i]],p[loop[next[i]]])<0) sharp.push_back(i);
    std::vector<char> gone(n,0); std::size_t left=n, idle=0; std::uint32_t i=0;
    while (left>2 && idle<=left) {
        const auto a=back[i], b=next[i]; const P2 A=p[loop[a]], B=p[loop[i]], C=p[loop[b]]; const double t=turn(A,B,C);
        bool ear=t>=0;
        if (t>0) for (const auto r:sharp) {
            if (gone[r] || r==a || r==i || r==b) continue;
            const P2 w=p[loop[r]];
            if ((w.x==A.x && w.y==A.y) || (w.x==B.x && w.y==B.y) || (w.x==C.x && w.y==C.y)) continue;
            if (turn(A,B,w)>=0 && turn(B,C,w)>=0 && turn(C,A,w)>=0) { ear=false; break; }
        }
        if (ear || idle==left) { if (t>0) { out.push_back(loop[a]); out.push_back(loop[i]); out.push_back(loop[b]); } gone[i]=1; next[a]=b; back[b]=a; --left; idle=0; i=next[b]; }
        else { i=b; ++idle; }
    }
    return out;
}
}

// ---- embankments

/// How deep a river lies under the streets of a town, metres. Known for a few, elsewhere a guess.
inline double quay(double lat, double lon) {
    constexpr struct { double lat, lon, deep; } kKnown[]={{48.8566,2.3522,7},{55.7522,37.6156,6},{51.5074,-.1100,5},{52.3702,4.8952,1.5},{59.9390,30.3158,3},{45.4371,12.3326,.9},{41.8986,12.4731,10},{43.7687,11.2569,7},{47.4979,19.0402,6},{50.0875,14.4140,4},{52.5200,13.4050,2.5},{31.2400,121.4900,3},{41.8880,-87.6200,5}};
    for (const auto& k:kKnown) { const double d=std::hypot(lat-k.lat,(lon-k.lon)*std::cos(lat*planet::kPi/180))*111; if (d<40) return 3+(k.deep-3)*std::clamp((40-d)/15,0.0,1.0); }
    return 3;
}
/// Where the water of a cell meets built land.
class Banks {
    using P2=detail::P2;
public:
    explicit Banks(const Cell& c) : c_(c), unit_(c.metres/kUnit) {
        if (c.z<14) return; for (const auto& a:c.patches) any_|=a.kind==Water && a.flows; if (!any_) return;
        wet_.assign(std::size_t(N*N),0); near_.assign(std::size_t(Y*Y),0);
        for (const auto& a:c.patches) if (a.kind==Water && a.flows) for (int y=0;y<N;++y) { const double v=(y+.5)*kUnit/N; std::vector<double> x;
            for (const auto& r:a.rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) if ((r[i].y>v)!=(r[j].y>v)) x.push_back(r[i].x+(r[j].x-r[i].x)*(v-r[i].y)/double(r[j].y-r[i].y));
            std::sort(x.begin(),x.end()); for (std::size_t i=1;i<x.size();i+=2) for (int k=std::max(0,int(std::ceil(x[i-1]*N/kUnit-.5))),e=std::min(N-1,int(std::floor(x[i]*N/kUnit-.5)));k<=e;++k) wet_[std::size_t(y*N+k)]=1; }
        for (const auto& h:c.houses) if (!h.part && h.low<3) near_[std::size_t(std::clamp(h.middle.y*Y/kUnit,0,Y-1)*Y+std::clamp(h.middle.x*Y/kUnit,0,Y-1))]+=h.area;
    }
    explicit operator bool() const { return any_; }
    bool wet(double x, double y) const { if (!any_) return false; const int i=int(std::floor(x*N/kUnit)), j=int(std::floor(y*N/kUnit)); return i>=0 && j>=0 && i<N && j<N && wet_[std::size_t(j*N+i)]; }
    /// A town stands here: a tenth of the land for a hundred metres around is under roofs.
    bool town(double x, double y) const {
        const double o=12/unit_; for (const auto& p:c_.kept.places) for (const auto& [a,b]:{std::pair{o,0.},{-o,0.},{0.,o},{0.,-o}}) if (detail::within(p.outline,x+a,y+b)) return true;       // a place made by hand lies in the middle of its city
        double s=0; const int i=int(x*Y/kUnit), j=int(y*Y/kUnit); for (int b=j-3;b<=j+3;++b) for (int a=i-3;a<=i+3;++a) if (a>=0 && b>=0 && a<Y && b<Y) s+=near_[std::size_t(b*Y+a)]; const double q=c_.metres/Y*7; return s>q*q*.10; }
    /// Piers of a bridge over the river: middle, direction of the bridge, half their length, metres along the bridge.
    template <class F> void piers(const Road& r, F&& f) const {
        if (!any_ || !r.bridge || r.tunnel || r.way==NoWay || r.wide<3) return; double whole=0; const auto& l=r.line; for (std::size_t i=1;i<l.size();++i) whole+=std::hypot(l[i].x-l[i-1].x,l[i].y-l[i-1].y)*unit_;
        const int n=int(std::lround(whole/32)); if (n<2) return; double s=0; int k=1;
        for (std::size_t i=1;i<l.size();++i) { const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, d=std::hypot(dx,dy)*unit_; if (d<1e-6) continue;
            for (;k<n && whole*k/n<=s+d;++k) { const double t=(whole*k/n-s)/d; const P2 p{l[i-1].x+dx*t,l[i-1].y+dy*t}; if (wet(p.x,p.y)) f(p,P2{dx*unit_/d,dy*unit_/d},r.wide*.5+(r.way<=Living ? 1.6 : .3)-.3,s+d*t); } s+=d; }
    }
    /// Pieces of the bank with a street above it, a parapet's length each: both ends, water on the right.
    template <class F> void walls(F&& f) const {
        if (!any_) return; const double out=3/unit_;
        for (const auto& a:c_.patches) if (a.kind==Water && a.flows) for (const auto& r:a.rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) {
            const Point p=r[j], q=r[i]; const auto rim=[](std::int32_t u, std::int32_t v) { return (u<=0 && v<=0) || (u>=kUnit && v>=kUnit); }; if (rim(p.x,q.x) || rim(p.y,q.y)) continue;
            const double dx=q.x-p.x, dy=q.y-p.y, l=std::hypot(dx,dy); if (l*unit_<.3) continue; const int n=std::max(1,int(l*unit_/6)); const double nx=-dy/l*out, ny=dx/l*out;
            for (int k=0;k<n;++k) { const double t=(k+.5)/n, x=p.x+dx*t, y=p.y+dy*t; if (wet(x+nx,y+ny)==wet(x-nx,y-ny) || !town(x,y) || crossed(x,y) || made(x,y)) continue; f(P2{p.x+dx*k/n,p.y+dy*k/n},P2{p.x+dx*(k+1)/n,p.y+dy*(k+1)/n}); }
        }
    }
private:
    /// The quays of a place made by hand are its own (places/Relief.h).
    bool made(double x, double y) const { const double n=std::ldexp(1.,c_.z), lat=std::atan(std::sinh(planet::kPi*(1-2*(c_.y+y/kUnit)/n)))*180/planet::kPi, lon=(c_.x+x/kUnit)/n*360-180; double high=0; return places::relief(lat,lon,1,high); }
    bool crossed(double x, double y) const {        // a bridge begins here
        for (const auto& r:c_.roads) if (r.bridge && !r.tunnel) for (std::size_t i=1;i<r.line.size();++i) { const auto a=r.line[i-1], b=r.line[i]; const double dx=b.x-a.x, dy=b.y-a.y, t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.0,1.0); if (std::hypot(a.x+dx*t-x,a.y+dy*t-y)*unit_<r.wide*.5+4.5) return true; }
        return false;
    }
    static constexpr int N=1024, Y=48; const Cell& c_; double unit_; bool any_=false; std::vector<char> wet_; std::vector<float> near_;
};

}
#include "Bridges.h"
namespace genesis::town {
/// Nothing hangs over a river: what the map or a rule put beside a bridge moves onto it, the rest goes.
inline void overWater(Cell& c) {
    const Banks banks(c); if (!banks) return; const double unit=c.metres/kUnit;
    const auto lost=[&](Point& p) {
        if (!banks.wet(p.x,p.y)) return false;
        for (const auto& r:c.roads) if (r.bridge && !r.tunnel && r.way!=NoWay) for (std::size_t i=1;i<r.line.size();++i) {
            const auto a=r.line[i-1], b=r.line[i]; const double dx=b.x-a.x, dy=b.y-a.y, n=std::max(std::hypot(dx,dy),1e-9), t=((p.x-a.x)*dx+(p.y-a.y)*dy)/(n*n), side=((p.x-a.x)*-dy+(p.y-a.y)*dx)/n*unit, half=r.wide*.5+(r.way<=Living ? 1.6 : .3)-.35;
            if (t<0 || t>1 || std::fabs(side)>half+4) continue; if (const double s=std::clamp(side,-half,half); s!=side) p={std::int32_t(std::lround(a.x+dx*t-dy/n*s/unit)),std::int32_t(std::lround(a.y+dy*t+dx/n*s/unit))}; return false; }
        return true; };
    std::erase_if(c.houses,[&](const House_& h) { return h.low<.5 && banks.wet(h.middle.x,h.middle.y) && std::ranges::all_of(h.rings[0],[&](Point p) { return banks.wet(p.x,p.y); }); });      // moored barges: the map calls them houses
    std::erase_if(c.lamps,lost); std::erase_if(c.signals,lost); std::erase_if(c.trees,[&](const Point& p) { return banks.wet(p.x,p.y); }); std::erase_if(c.wood,[&](const auto& t) { return banks.wet(t.at.x,t.at.y); }); std::erase_if(c.cars,[&](auto& t) { return lost(t.at); });
}

// ---- the flat sheet: seen from above, laid over the ground

/// `at` runs 0..1 across the cell, y southwards. `color`: square root of the reflectance; `kind` 0 asphalt, 40 paving, 80 grass, 120 earth and sand, 160 roof, 200 nothing (ruins), 236 a pond, 248 a lagoon, 255 a river.
struct FlatVertex { float x, y; std::uint8_t color[3], kind; };
/// A pool of light: middle, corner -1..1 in bytes 0 and 255, radius in quarters of a metre, colour of the lamp (0 sodium .. 255 white).
struct LightVertex { float x, y; std::uint8_t cx, cy, radius, tone, power, more, pad[2]; };       // radius in quarters of a metre, times 1+more
struct Flat {
    std::vector<FlatVertex> points; std::vector<std::uint32_t> index;
    enum { Areas, Paths, Kerbs, Roads, Marks, Cars, Roofs, Crowns, Layers };
    std::uint32_t first[Layers+1]{};        // of the index, layer after layer
    std::vector<LightVertex> lights;
};

/// The outline of a beach as the wind and the waves leave it: no straight edges, no corners, down into the water where that is near. out: metres it is let out by.
class Beaches {
public:
    explicit Beaches(const Cell& c) : c_(c), unit_(c.metres/kUnit) {
        for (const auto& r:c.sea) for (std::size_t i=0;i<r.size();++i) { const Point a=r[i], b=r[(i+1)%r.size()]; if (rim(a) && rim(b)) continue; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit_; const int n=std::max(1,int(l/6)); for (int k=0;k<n;++k) { const double t=double(k)/n, x=a.x+(b.x-a.x)*t, y=a.y+(b.y-a.y)*t; line_[cell(x,y)].push_back({x,y}); } }
    }
    explicit operator bool() const { return !line_.empty(); }
    /// Metres to the shore line, up to 40.
    double shore(double x, double y) const { double best=40/unit_; const int i=int(std::floor(x/kStep)), j=int(std::floor(y/kStep)), w=int(40/unit_/kStep)+1; for (int b=j-w;b<=j+w;++b) for (int a=i-w;a<=i+w;++a) if (const auto k=line_.find(std::uint64_t(std::uint32_t(a))<<32|std::uint32_t(b)); k!=line_.end()) for (const auto& p:k->second) best=std::min(best,std::hypot(p[0]-x,p[1]-y)); return best*unit_; }
    /// -1..1 over so many metres, the same on both sides of a border between cells.
    double wave(double x, double y, double metres, std::uint32_t seed) const {
        const double w=std::max(1.,std::round(c_.metres/metres)), u=(c_.x+x/kUnit)*w, v=(c_.y+y/kUnit)*w; const double i=std::floor(u), j=std::floor(v); double a=u-i, b=v-j; a=a*a*(3-2*a); b=b*b*(3-2*b);
        const auto h=[&](int p, int q) { return double(chance(std::uint32_t(std::int64_t(i)+p)*73856093u^std::uint32_t(std::int64_t(j)+q)*19349663u^seed)); }; return ((h(0,0)*(1-a)+h(1,0)*a)*(1-b)+(h(0,1)*(1-a)+h(1,1)*a)*b)*2-1; }
    /// A whole outline drawn in by so many metres, more here and less there, its corners rounder; an island grows.
    Ring within(const Ring& r, double in, bool island) const {
        Ring o; const std::size_t n=r.size(); const double turn=(detail::area2(r)>0 ? 1 : -1)*(island ? -1. : 1.);
        for (std::size_t i=0;i<n;++i) { const Point a=r[(i+n-1)%n], p=r[i], b=r[(i+1)%n]; const double dx=b.x-a.x, dy=b.y-a.y, l=std::max(std::hypot(dx,dy),1e-9), off=in*(1+.7*wave(p.x,p.y,19,95)+.45*wave(p.x,p.y,6,96))/unit_, soft=l*unit_<12 ? .25 : 0;
            o.push_back({std::int32_t(std::lround(p.x+(a.x+b.x-2.*p.x)*soft-dy/l*turn*off)),std::int32_t(std::lround(p.y+(a.y+b.y-2.*p.y)*soft+dx/l*turn*off))}); }
        return o;
    }
    /// The outline of a lake or a pond that nobody has dug: the map draws one with a point every ten or twenty metres. The corners are cut and the banks wind, by `much` of three metres. The whole
    /// line, before a cell cuts it, so that its two halves meet; far outside the cell it stays as it was.
    Ring worn(const Ring& r, double much) const {
        std::vector<std::array<double,2>> p; for (const auto& q:r) p.push_back({double(q.x),double(q.y)}); const double all=detail::around(r)*unit_, step=std::max(1.2,all/1500)/unit_, margin=60/unit_, turn=detail::area2(r)>0 ? 1 : -1;
        const auto near=[&](const std::array<double,2>& a) { return a[0]>-margin && a[1]>-margin && a[0]<kUnit+margin && a[1]<kUnit+margin; };
        for (int k=0;k<3;++k) { std::vector<std::array<double,2>> s; const std::size_t n=p.size(); for (std::size_t i=0;i<n;++i) { const auto &a=p[(i+n-1)%n], &b=p[i], &d=p[(i+1)%n]; for (const auto* e:{&a,&d}) { const double l=std::max(std::hypot((*e)[0]-b[0],(*e)[1]-b[1]),1e-9), t=std::min(.25,12/unit_/l); s.push_back({b[0]+((*e)[0]-b[0])*t,b[1]+((*e)[1]-b[1])*t}); } } p=std::move(s); }
        Ring t; const std::size_t n=p.size(); for (std::size_t i=0;i<n;++i) { const auto &a=p[i], &b=p[(i+1)%n]; const double dx=b[0]-a[0], dy=b[1]-a[1], l=std::hypot(dx,dy); if (l<1e-6) continue; const bool here=near(a) || near(b); const int m=here ? std::max(1,int(l/step)) : 1;
            for (int k=0;k<m;++k) { const double u=double(k)/m, x=a[0]+dx*u, y=a[1]+dy*u, off=here ? (wave(x,y,31,91)*1.9+wave(x,y,11,92)*.9+wave(x,y,4.1,93)*.45+wave(x,y,1.7,94)*.18)*much/unit_ : 0; t.push_back({std::int32_t(std::lround(x+dy/l*turn*off)),std::int32_t(std::lround(y-dx/l*turn*off))}); } }
        return t;
    }
    std::vector<Ring> grown(const std::vector<Ring>& rings, double out, std::uint32_t seed) const {
        std::vector<Ring> o; if (rings.empty()) return o; const double turn=detail::area2(rings[0])>0 ? 1 : -1; double all=0; for (const auto& r:rings) for (std::size_t i=0;i<r.size();++i) all+=std::hypot(r[(i+1)%r.size()].x-r[i].x,r[(i+1)%r.size()].y-r[i].y)*unit_; const double step=std::max(3.,all/1600)/unit_;
        for (const auto& r:rings) {
            std::vector<std::array<double,2>> p; for (const auto& q:r) p.push_back({double(q.x),double(q.y)});
            for (int k=0;k<2;++k) { std::vector<std::array<double,2>> s; const std::size_t n=p.size(); for (std::size_t i=0;i<n;++i) { const auto &a=p[(i+n-1)%n], &b=p[i], &d=p[(i+1)%n]; if (rim({std::int32_t(b[0]),std::int32_t(b[1])})) { s.push_back(b); continue; }        // corners are cut, by no more than ten metres
                for (const auto* e:{&a,&d}) { const double l=std::max(std::hypot((*e)[0]-b[0],(*e)[1]-b[1]),1e-9), t=std::min(.28,10/unit_/l); s.push_back({b[0]+((*e)[0]-b[0])*t,b[1]+((*e)[1]-b[1])*t}); } } p=std::move(s); }
            Ring t; const std::size_t n=p.size(); for (std::size_t i=0;i<n;++i) { const auto &a=p[i], &b=p[(i+1)%n]; const double dx=b[0]-a[0], dy=b[1]-a[1], l=std::hypot(dx,dy); if (l<1e-6) continue; const bool edge=rim({std::int32_t(a[0]),std::int32_t(a[1])}) && rim({std::int32_t(b[0]),std::int32_t(b[1])}); const int m=edge ? 1 : std::max(1,int(l/step));
                for (int k=0;k<m;++k) { const double u=double(k)/m, x=a[0]+dx*u, y=a[1]+dy*u; if (edge || rim({std::int32_t(x),std::int32_t(y)})) { t.push_back({std::int32_t(x),std::int32_t(y)}); continue; }
                    const double near=shore(x,y), wet=std::clamp((34-near)/14,0.,1.), off=(out+wave(x,y,46,seed)*4.5+wave(x,y,13,seed+1)*1.8+wave(x,y,4.5,seed+2)*.7)*(1-wet)+wet*24; const double nx=dy/l*turn, ny=-dx/l*turn;
                    t.push_back({std::int32_t(std::clamp(x+nx*off/unit_,0.,double(kUnit))),std::int32_t(std::clamp(y+ny*off/unit_,0.,double(kUnit)))}); } }
            if (t.size()>2) o.push_back(std::move(t)); }
        return o; }
private:
    static bool rim(Point p) { return p.x<=0 || p.y<=0 || p.x>=kUnit || p.y>=kUnit; }
    static constexpr double kStep=512; std::uint64_t cell(double x, double y) const { return std::uint64_t(std::uint32_t(std::int32_t(std::floor(x/kStep))))<<32|std::uint32_t(std::int32_t(std::floor(y/kStep))); }
    const Cell& c_; double unit_; std::unordered_map<std::uint64_t,std::vector<std::array<double,2>>> line_;
};

inline Flat flat(const Cell& c) {
    using namespace detail;
    Flat f; const double unit=c.metres/kUnit;
    const auto vertex=[&](double x, double y, Color k, int kind) { f.points.push_back({float(x/kUnit),float(y/kUnit),{k[0],k[1],k[2]},std::uint8_t(kind)}); return std::uint32_t(f.points.size()-1); };
    const auto fill=[&](const std::vector<Ring>& rings, Color k, int kind) {
        std::vector<std::vector<P2>> r; const auto base=std::uint32_t(f.points.size());
        for (const auto& q:rings) { if (q.size()<3) continue; auto& o=r.emplace_back(); for (const auto& p:q) { o.push_back({double(p.x),double(p.y)}); vertex(p.x,p.y,k,kind); } }
        for (const auto i:ears(r)) f.index.push_back(base+i);
    };
    const auto ribbon=[&](const Ring& l, double wide, Color k, int kind, double shift=0, int ends=3) {     // widths in metres; joints are mitred; ends: 1 the first, 2 the last reaches on
        const double w=wide*.5/unit, s=shift/unit; std::uint32_t a=0, b=0;
        for (std::size_t i=0;i<l.size();++i) {
            const auto dir=[&](std::size_t u, std::size_t v) { const double dx=l[v].x-l[u].x, dy=l[v].y-l[u].y, n=std::max(std::hypot(dx,dy),1e-9); return P2{dx/n,dy/n}; };
            const P2 in=i ? dir(i-1,i) : dir(0,1), out=i+1<l.size() ? dir(i,i+1) : in; P2 m{-(in.y+out.y),in.x+out.x}; const double n=std::hypot(m.x,m.y); if (n<1e-6) m={-in.y,in.x}; else m={m.x/n,m.y/n};
            const double g=1/std::max(m.x*-in.y+m.y*in.x,.45), e=i==0 ? (ends&1 ? -w*.5 : 0) : i+1==l.size() && ends&2 ? w*.5 : 0;     // ends reach into a bend; where three meet the others cover them
            const double cx=l[i].x+(i ? in.x : out.x)*(wide>1 ? e : 0), cy=l[i].y+(i ? in.y : out.y)*(wide>1 ? e : 0);
            const auto p=vertex(cx+m.x*(w+s)*g,cy+m.y*(w+s)*g,k,kind), q=vertex(cx-m.x*(w-s)*g,cy-m.y*(w-s)*g,k,kind);
            if (i) for (const auto v:{a,b,p,p,b,q}) f.index.push_back(v);
            a=p; b=q;
        }
    };
    // A dirt road from side to side, kind 140 to 174 (Cities.h, kLay): up to 164 how deep one stands inside its edge, for the edge is torn there, up to
    // 174 the tracks of the wheels. All roads first with their edges, then all without: else the edge of one would run across the other.
    const auto dirt=[&](const Ring& l, double wide, int ends, bool rims) {
        const double h=wide*.5, in=h-std::min(1.2,h*.45); struct At { double off; int kind; Color k; }; const Color dust{130,115,91}, worn{121,106,83}, side{122,108,82};
        std::vector<At> at; if (rims) at.push_back({-h,140,side}); at.push_back({-in,164,dust});
        if (h>1.4) for (const auto& q:{At{-1.15,164,dust},At{-.92,174,worn},At{-.78,174,worn},At{-.55,164,dust},At{.55,164,dust},At{.78,174,worn},At{.92,174,worn},At{1.15,164,dust}}) if (std::fabs(q.off)<in-.02) at.push_back(q);
        at.push_back({in,164,dust}); if (rims) at.push_back({h,140,side});
        std::vector<std::uint32_t> last, now; const std::size_t n=l.size();
        for (std::size_t i=0;i<n;++i) {
            const auto dir=[&](std::size_t u, std::size_t v) { const double dx=l[v].x-l[u].x, dy=l[v].y-l[u].y, q=std::max(std::hypot(dx,dy),1e-9); return P2{dx/q,dy/q}; };
            const P2 to=i ? dir(i-1,i) : dir(0,std::min<std::size_t>(1,n-1)), out=i+1<n ? dir(i,i+1) : to; P2 m{-(to.y+out.y),to.x+out.x}; const double q=std::hypot(m.x,m.y); if (q<1e-6) m={-to.y,to.x}; else m={m.x/q,m.y/q};
            const double g=1/std::max(m.x*-to.y+m.y*to.x,.45)/unit, e=(i==0 ? (ends&1 ? -h : 0) : i+1==n && ends&2 ? h : 0)/unit; const P2 c0{l[i].x+to.x*e,l[i].y+to.y*e};
            now.clear(); for (const auto& s:at) now.push_back(vertex(c0.x+m.x*s.off*g,c0.y+m.y*s.off*g,s.k,s.kind));
            if (i) for (std::size_t k=1;k<at.size();++k) for (const auto v:{last[k],last[k-1],now[k],now[k],last[k-1],now[k-1]}) f.index.push_back(v);
            last=now;
        }
    };
    const auto close=[&](int layer) { f.first[layer+1]=std::uint32_t(f.index.size()); };
    const auto gray=[](int v, int warm=0) { return Color{std::uint8_t(v+warm),std::uint8_t(v),std::uint8_t(v-warm)}; };
    const Color lawn{84,99,55}, wood{50,62,38}, pave=gray(128,4), earth{120,105,82}, sand{176,156,122};
    const auto coded=[](float v) { return std::uint8_t(std::lround(255*(v<=.0031308f ? 12.92f*v : 1.055f*std::pow(v,1/2.4f)-.055f))); }; const auto tinted=[&](const Cell::Tint& t) { return Color{coded(t[0]),coded(t[1]),coded(t[2])}; }; const Color sea=tinted(Cell::kPond);
    // Yards: between houses that stand close the ground is paved, whatever the map leaves out.
    constexpr int Y=48; std::vector<float> near(std::size_t(Y*Y),0); for (const auto& h:c.houses) if (!h.part && h.low<3) near[std::size_t(std::clamp(h.middle.y*Y/kUnit,0,Y-1)*Y+std::clamp(h.middle.x*Y/kUnit,0,Y-1))]+=h.area;
    const bool stones=habit(c.lat,c.lon).palette!=5 && c.lon>-30 && c.lon<60; const double plot=(c.metres/Y)*(c.metres/Y); const auto built=[&](int x, int y) { double s=0, n=0; for (int j=std::max(y-1,0);j<=std::min(y+1,Y-1);++j) for (int i=std::max(x-1,0);i<=std::min(x+1,Y-1);++i) { s+=near[std::size_t(j*Y+i)]; ++n; } return s/n/plot; };
    for (int y=0;y<Y;++y) for (int x=0;x<Y;++x) if (built(x,y)>.22) { const double u=double(kUnit)/Y; const Color k=gray(100+int(chance(std::uint32_t(y*Y+x))*14),4); const auto a=vertex(x*u,y*u,k,40), b=vertex((x+1)*u,y*u,k,40), p=vertex(x*u,(y+1)*u,k,40), q=vertex((x+1)*u,(y+1)*u,k,40); for (const auto v:{a,p,b,b,p,q}) f.index.push_back(v); }
    const Beaches beaches(c);
    for (const auto& a:c.patches) {
        if (a.kind==Water || a.kind==Ruins || a.made) continue;
        if (a.look>=kPan && a.look<kPan+kPans) { fill(a.rings,a.paint,122+a.look-kPan); continue; }
        if (a.kind==Sand && c.z>=14) { fill(beaches.grown(a.rings,2.6,71),Color{132,128,88},120); fill(beaches.grown(a.rings,.9,72),Color{158,143,108},120); fill(beaches.grown(a.rings,-1,73),sand,120); continue; }     // thin grass, then sand
        const Color k=a.kind==Lawn ? lawn : a.kind==Wood_ ? wood : a.kind==Pitch ? Color{72,90,56} : a.kind==Playground ? Color{128,88,64} : a.kind==Plaza ? pave : a.kind==Parking ? gray(86,1) : a.kind==Railway ? gray(98,7) : a.kind==Sand ? sand : earth;
        fill(a.rings,k,a.kind<=Pitch ? 80 : a.kind==Plaza ? (stones ? 50 : 40) : a.kind==Parking ? 0 : 120);
    }
    // The waves keep the sand along the water wet.
    if (beaches) { std::vector<const Patch*> sands; for (const auto& a:c.patches) if (a.kind==Sand) sands.push_back(&a); const auto sandy=[&](double x, double y) { for (const auto* a:sands) { bool in=false; for (const auto& q:a->rings) for (std::size_t i=0,j=q.size()-1;i<q.size();j=i++) if ((q[i].y>y)!=(q[j].y>y) && x<double(q[j].x-q[i].x)*(y-q[i].y)/double(q[j].y-q[i].y)+q[i].x) in=!in; if (in) return true; } return false; };
        if (!sands.empty()) for (const auto& r:c.sea) {      // inland lies to the right of the outline; the band dies away where the beach ends
            std::vector<std::array<double,5>> line; for (std::size_t i=0;i<r.size();++i) { const Point a=r[i], b=r[(i+1)%r.size()]; const double dx=b.x-a.x, dy=b.y-a.y, l=std::hypot(dx,dy); if (l<1e-6) continue; const int n=std::max(1,int(l*unit/3)); const double nx=dy/l/unit, ny=-dx/l/unit;
                for (int k=0;k<n;++k) { const double x=a.x+dx*k/n, y=a.y+dy*k/n; line.push_back({x,y,nx,ny,sandy(x+nx*14,y+ny*14) || sandy(x+nx*26,y+ny*26) ? 1. : 0.}); } }
            for (const int step:{1,-1}) for (std::size_t q=1;q<line.size();++q) { const std::size_t i=step>0 ? q : line.size()-1-q; line[i][4]=std::min(line[i][4],line[i-std::size_t(step)][4]+.12); }
            for (int pass=0;pass<2;++pass) { std::uint32_t last[2]{}; bool open=false; for (const auto& [x,y,nx,ny,w]:line) { if (w<=0) { open=false; continue; }
                const double in=w*(pass ? 3.2+beaches.wave(x,y,19,81)*1.8+beaches.wave(x,y,6,82)*.5 : 7.5+beaches.wave(x,y,31,83)*3+beaches.wave(x,y,8,84)*.8), out=w*16; const Color k2=pass ? Color{118,103,82} : Color{150,132,104}; const auto p=vertex(x+nx*in,y+ny*in,k2,120), q=vertex(x-nx*out,y-ny*out,k2,120); if (open) for (const auto v:{last[0],last[1],p,p,last[1],q}) f.index.push_back(v); last[0]=p; last[1]=q; open=true; } } } }
    for (const auto& a:c.patches) if (a.kind==Water && a.look!=kBrine) {      // the map calls many a creek a pond: what is wider than a pond of a park has the silt too
        double area=0; for (const auto& r:a.rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) area+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y;
        const auto from=f.points.size(); fill(a.rings,sea,a.flows ? 255 : a.tidal ? 248 : 236); if (a.flows || std::abs(area)*.5*unit*unit>2e4) for (auto k=from;k<f.points.size();++k) { const auto t=tinted(c.waterAt(f.points[k].x*double(kUnit),f.points[k].y*double(kUnit))); std::copy(t.begin(),t.end(),f.points[k].color); }
    }
    for (const auto& a:c.patches) if (a.kind==Water && a.look==kBrine) {
        fill(a.rings,a.paint,241);
        // Where the water has drawn back lies salt, a band of uneven width with a damp one beside it.
        for (const auto& r:a.rings) { const double turn=area2(r)>0 ? 1 : -1; std::uint32_t last[4]{}; bool open=false;
            for (std::size_t i=0;i<r.size();++i) { const Point p=r[i], q=r[(i+1)%r.size()]; const double dx=q.x-p.x, dy=q.y-p.y, l=std::hypot(dx,dy); if (l<1e-6) continue;
                if ((p.x==q.x && (p.x<=0 || p.x>=kUnit)) || (p.y==q.y && (p.y<=0 || p.y>=kUnit))) { open=false; continue; }       // cut by the cell, not a bank
                const int n=std::clamp(int(l*unit/(c.z<14 ? 40 : 9)),1,400); const double nx=-dy/l/unit*turn, ny=dx/l/unit*turn;
                for (int k=0;k<=n;++k) { const double x=p.x+dx*k/n, y=p.y+dy*k/n, at=(x+y*1.7)*unit, wide=5+1.9*std::sin(at/23)+1.5*std::sin(at/9.1+1.3)+1.1*std::sin((x-y)*unit/47); const Color damp{std::uint8_t((a.paint[0]+226)/2),std::uint8_t((a.paint[1]+219)/2),std::uint8_t((a.paint[2]+206)/2)};
                    const std::uint32_t row[4]={vertex(x,y,{226,219,206},120),vertex(x+nx*wide*.6,y+ny*wide*.6,{226,219,206},120),vertex(x+nx*wide*.6,y+ny*wide*.6,damp,241),vertex(x+nx*wide*1.9,y+ny*wide*1.9,a.paint,241)};
                    if (open) for (const int e:{0,2}) for (const auto v:{last[e],last[e+1],row[e],row[e],last[e+1],row[e+1]}) f.index.push_back(v);
                    std::copy(row,row+4,last); open=true; } } }
    }
    for (const auto& a:c.patches) if (a.kind==Ruins) fill(a.rings,earth,200);       // over the water too: ice lies there
    if (const Banks banks(c); banks) { const auto great=laid(c,banks); const auto sole=[&](P2 p, P2 way, double half) {      // the feet of piers: the water of Cities.h lies deeper than the sheet and they reach down to it
        std::uint32_t v[4]; const double n=1.5/unit, w=half/unit; for (int i=0;i<4;++i) { const double a=i&1 ? n : -n, b=i&2 ? w : -w; v[i]=vertex(p.x+way.x*a-way.y*b,p.y+way.y*a+way.x*b,gray(138,6),40); }
        for (const int i:{0,1,2,2,1,3}) f.index.push_back(v[i]); };
        for (const auto& r:c.roads) if (!r.known) banks.piers(r,[&](P2 p, P2 way, double half, double) { if (std::none_of(great.begin(),great.end(),[&](const Laid& g) { return g.holds(p.x,p.y); })) sole(p,way,half); });
        for (const auto& g:great) if (g.g->scheme!=Floating) { const auto at=footings(c,g,banks); for (std::size_t i=1;i+1<at.size();++i) if (const auto p=g.point(at[i],0); banks.wet(p.x,p.y)) sole(p,g.way(),g.g->width*.5); } }
    for (const auto& a:c.patches) if (a.made && !a.bare && a.look!=20) fill(a.rings,a.paint,a.look);
    close(Flat::Areas);
    // A way over a paved square is the square itself.
    const auto onSquare=[&](const Road& r) { if (r.way<Service || r.way>Footway || r.earth || r.line.empty()) return false; const Point p=r.line[r.line.size()/2]; for (const auto& a:c.patches) if (a.kind==Plaza) { bool in=false; for (const auto& o:a.rings) for (std::size_t i=0,j=o.size()-1;i<o.size();j=i++) if ((o[i].y>p.y)!=(o[j].y>p.y) && p.x<double(o[j].x-o[i].x)*(p.y-o[i].y)/double(o[j].y-o[i].y)+o[i].x) in=!in; if (in) return true; } return false; };
    std::vector<char> square; for (const auto& r:c.roads) square.push_back(onSquare(r)); const auto same=[&](const Road& r) { return square[std::size_t(&r-c.roads.data())]!=0; };
    for (const auto& r:c.roads) if (!same(r) && !r.bridge && (r.way>=Footway || r.way==Pedestrian) && !(r.way>=Rail)) {
        const Color k=r.earth || r.way==Path || r.way==Track ? earth : r.way==Cycleway ? Color{112,74,62} : r.way==Steps ? gray(138,4) : gray(118,4);
        if (!r.crossing && r.way==Track && r.wide>=2) continue;
        if (!r.crossing) ribbon(r.line,std::max(r.wide,1.2f),k,r.earth || r.way==Path || r.way==Track ? 120 : 40);
    }
    for (const bool rims:{true,false}) for (const auto& r:c.roads) if (!same(r) && !r.bridge && !r.crossing && r.way==Track && r.wide>=2) dirt(r.line,r.wide,3,rims);
    close(Flat::Paths);
    const auto carriage=[](const Road& r) { return r.way>=Motorway && r.way<=Service; };
    const auto walks=[](const Road& r) { return r.way>=Primary && r.way<=Living && !r.link && !r.open; };
    const auto id=[](Point p) { return std::uint64_t(std::uint32_t(p.x))<<32|std::uint32_t(p.y); };
    std::unordered_map<std::uint64_t,int> met; for (const auto& r:c.roads) if (carriage(r) && !r.tunnel) for (std::size_t i=0;i<r.line.size();++i) met[id(r.line[i])]+=i && i+1<r.line.size() ? 2 : 1;
    const auto ends=[&](const Road& r) { return (met[id(r.line.front())]>2 ? 0 : 1)|(met[id(r.line.back())]>2 ? 0 : 2); };
    const auto tone=[&](const Road& r) { return r.earth ? earth : r.paved ? gray(104,4) : r.way==Service ? gray(92,1) : gray(82+int(chance(mix(std::uint32_t(r.line[0].x)*31u+std::uint32_t(r.line[0].y)))*18),1); }; const auto stuff=[](const Road& r) { return r.earth ? 120 : r.paved ? 50 : 0; };
    // The street under a ramp that comes down to it: where its deck lies in the ground by a hand, or is not built yet far off, the road is still seen.
    for (const auto& r:c.roads) if (r.ramp && carriage(r) && !r.tunnel) ribbon(r.line,r.wide,tone(r),stuff(r),0,ends(r));
    for (const auto& r:c.roads) if (carriage(r) && !r.bridge && !same(r) && (walks(r) || !r.earth)) ribbon(r.line,r.wide+(walks(r) ? 5.2 : r.open ? 2.4 : .6),walks(r) ? gray(124,4) : r.open ? earth : gray(104,3),r.open ? 120 : 40,0,ends(r));      // a dirt road has nothing along it
    const auto quad=[&](Plan::At p, double ux, double uy, double u, double w, double a, double b, Color k, int kind) { std::uint32_t v[4]; for (int i=0;i<4;++i) { const double s=(u+(i&1 ? a : -a))/unit, t=(w+(i&2 ? b : -b))/unit; v[i]=vertex(p.x+ux*s-uy*t,p.y+uy*s+ux*t,k,kind); } for (const int i:{0,1,2,2,1,3}) f.index.push_back(v[i]); };
    // Round corners: what lies between the point where two edges meet and the arc, `more` metres farther into the pavement for the stone.
    const auto round=[&](const Plan::Corner& k, double more, Color tone, int kind) { double mx=0, my=0; for (const auto& p:k.round) mx+=p.x/Plan::Corner::N, my+=p.y/Plan::Corner::N; const double l=std::max(std::hypot(mx-k.tip.x,my-k.tip.y),1e-6), ox=(mx-k.tip.x)/l*more/unit, oy=(my-k.tip.y)/l*more/unit; const auto t=vertex(k.tip.x-ox*3,k.tip.y-oy*3,tone,kind); std::uint32_t was=0; for (int i=0;i<Plan::Corner::N;++i) { const auto v=vertex(k.round[std::size_t(i)].x+ox,k.round[std::size_t(i)].y+oy,tone,kind); if (i) for (const auto q:{t,was,v}) f.index.push_back(q); was=v; } };
    for (const auto& r:c.roads) if (walks(r) && !r.bridge && !r.earth) ribbon(r.line,r.wide+.36,gray(150,3),30,0,ends(r));        // the kerb stone
    for (const auto& k:c.plan.corners) if (!k.quiet) round(k,.18,gray(150,3),30);
    close(Flat::Kerbs);
    for (const auto& r:c.roads) if (r.way>=Rail && !r.bridge && !r.tunnel) {
        if (r.way==Rail) ribbon(r.line,3.4,Color{100,93,85},120);
        for (const double s:{-.76,.76}) ribbon(r.line,.14,gray(128,3),40,s);
    }
    for (const bool rims:{true,false}) for (const auto& r:c.roads) if (r.earth && carriage(r) && !r.bridge && !same(r)) dirt(r.line,r.wide,ends(r),rims);
    for (int k=Service;k>=Motorway;--k) for (const auto& r:c.roads) if (r.way==k && !r.earth && !r.bridge && !same(r)) ribbon(r.line,r.wide,tone(r),stuff(r),0,ends(r));
    // The middle of a crossing is one piece, up to its round corners.
    for (const auto& k:c.plan.corners) round(k,0,tone(c.roads[std::size_t(k.road)]),stuff(c.roads[std::size_t(k.road)]));
    for (const auto& b:c.plan.bands) if (b.what<=Plan::Apron) quad(b.at,b.ux,b.uy,0,0,b.along,b.across,tone(c.roads[std::size_t(b.road)]),stuff(c.roads[std::size_t(b.road)]));
    // No line and no patch of one street runs over a crossing, a zebra or another street.
    struct Shut { double x, y, ux, uy, a, b; int road; }; std::unordered_map<std::uint32_t,std::vector<Shut>> shut; const auto spot=[](double x, double y) { return std::uint32_t(int(std::floor(y/1024))+64)<<16|std::uint32_t((int(std::floor(x/1024))+64)&0xffff); };
    const auto close2=[&](const Shut& q) { const double w=std::hypot(q.a,q.b); for (int j=int(std::floor((q.y-w)/1024));j<=int(std::floor((q.y+w)/1024));++j) for (int i=int(std::floor((q.x-w)/1024));i<=int(std::floor((q.x+w)/1024));++i) shut[spot(i*1024.+1,j*1024.+1)].push_back(q); };
    for (const auto& b:c.plan.bands) if (b.what<=Plan::Zebra) close2({b.at.x,b.at.y,b.ux,b.uy,(b.along+(b.what==Plan::Zebra ? 1.2 : .8))/unit,b.across/unit,-1});
    for (const auto& r:c.roads) if (traffic(r) && !r.bridge) for (std::size_t i=1;i<r.line.size();++i) { const Point p=r.line[i-1], q=r.line[i]; const double l=std::hypot(q.x-p.x,q.y-p.y); if (l*unit>.3) close2({(p.x+q.x)*.5,(p.y+q.y)*.5,(q.x-p.x)/l,(q.y-p.y)/l,l*.5,r.wide*.5/unit,int(&r-c.roads.data())}); }
    const auto joint=[&](double x, double y, const Road& mine) { const auto k=shut.find(spot(x,y)); if (k==shut.end()) return false; const int me=int(&mine-c.roads.data()); for (const auto& q:k->second) if (q.road!=me) { const double ex=x-q.x, ey=y-q.y; if (std::fabs(ex*q.ux+ey*q.uy)<q.a && std::fabs(-ex*q.uy+ey*q.ux)<q.b) return true; } return false; };
    for (const auto& a:c.patches) if (a.made && a.look==20) fill(a.rings,a.paint,a.look);        // paint of a place lies on its asphalt, with the ways for it is seen from afar
    // Where the road was opened and closed again: trenches along and across, mended holes, with the tar of the seam round them.
    for (const auto& r:c.roads) if (r.way>=Primary && r.way<=Service && !r.earth && !r.paved && !r.bridge && !same(r) && r.wide>=2.8) for (std::size_t i=1;i<r.line.size();++i) {
        const double dx=r.line[i].x-r.line[i-1].x, dy=r.line[i].y-r.line[i-1].y, n=std::hypot(dx,dy)*unit; if (n<6) continue; const double ux=dx/n, uy=dy/n;       // of a metre
        for (double t=2;t<n-2;t+=7) { const auto h=mix(std::uint32_t(r.line[i-1].x+ux*t)*7919u+std::uint32_t(r.line[i-1].y+uy*t)*31u); if (chance(h)>.42f) continue;
            const float what=chance(h^0x31), a=chance(h^0x57), b=chance(h^0x93); double x0=t, x1=t+1+a*3, y0=(b-.5)*r.wide*.7, y1=y0+.6+chance(h^0xb1)*1.4;
            if (what<.34f) { x1=x0+.45+a*.5; y0=-r.wide*.5; y1=b<.5f ? r.wide*.5 : 0; } else if (what<.52f) { x1=x0+6+a*16; y1=y0+.55+b*.4; }
            x1=std::min(x1,n-.5); y1=std::min(y1,r.wide*.5-.05); y0=std::max(y0,-r.wide*.5+.02); if (x1-x0<.4 || y1-y0<.3) continue; const Color tone=gray(chance(h^0xd7)<.72f ? 66+int(a*18) : 104+int(a*10),0);
            const auto box=[&](double g, Color k) { const auto v=[&](double u, double w) { return vertex(r.line[i-1].x+ux*u-uy*w,r.line[i-1].y+uy*u+ux*w,k,0); }; const auto A=v(x0-g,y0-g), B=v(x1+g,y0-g), C=v(x0-g,y1+g), D=v(x1+g,y1+g); for (const auto q:{A,B,C,C,B,D}) f.index.push_back(q); };
            { bool on=false; for (const double q:{x0-.3,(x0+x1)*.5,x1+.3}) for (const double w:{y0,y1}) on|=joint(r.line[i-1].x+ux*q-uy*w,r.line[i-1].y+uy*q+ux*w,r); if (on) continue; } box(.035,gray(48,0)); box(0,tone); } }
    close(Flat::Roads);
    // Lines on the asphalt: the middle, lanes, kerbs of fast roads, zebras. None run across a crossing.
    const bool left=leftHand(c.lat,c.lon), yellow=kit(c.lat,c.lon)==America;
    const auto dashes=[&](const Road& r, double shift, double on, double off, double wide, Color white) { const auto& l=r.line;
        double left=off*.5; bool draw=false;
        for (std::size_t i=1;i<l.size();++i) {
            const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, n=std::hypot(dx,dy)*unit; if (n<1e-6) continue; double t=0;
            while (t<n) {
                const double e=std::min(n,t+left);
                if (draw && !joint(l[i-1].x+dx*(t+e)*.5/n,l[i-1].y+dy*(t+e)*.5/n,r)) { const double sx=-dy/std::hypot(dx,dy), sy=dx/std::hypot(dx,dy), w=wide*.5/unit, s=shift/unit; const auto at=[&](double k, double o) { return vertex(l[i-1].x+dx*k/n+sx*(s+o),l[i-1].y+dy*k/n+sy*(s+o),white,20); };
                    const auto a=at(t,w), b=at(t,-w), p=at(e,w), q=at(e,-w); for (const auto v:{a,b,p,p,b,q}) f.index.push_back(v); }
                left-=e-t; t=e; if (left<=1e-6) { draw=!draw; left=draw ? on : off; }
            }
        }
    };
    for (const auto& r:c.roads) {
        if (r.earth || r.paved || r.bridge) continue;
        if (r.way<=Unclassified && r.way>=Motorway && r.wide>=6 && !r.closed) {
            const Share h=share(r,left); for (int k=1;k<h.lanes;++k) { const bool middle=!h.one && k*2==h.lanes; dashes(r,h.left+h.lane*k,middle && h.lanes>2 ? 4 : 3,middle && h.lanes>2 ? .02 : r.way<=Trunk ? 9 : 5,.13,middle && yellow ? Color{196,150,52} : gray(205)); }
            if (r.way<=Trunk) for (const double s:{-1.,1.}) ribbon(r.line,.15,gray(200),20,s*(r.wide*.5-.35));
        }
    }
    // Zebras, stop lines and bays lie where the plan has them: straight, from kerb to kerb, where the cars do stop.
    for (const auto& b:c.plan.bands) if (b.what==Plan::Zebra) { const int n=std::max(2,int(b.across*2/1.1)); const double step=b.across*2/n; for (int i=0;i<n;++i) quad(b.at,b.ux,b.uy,0,-b.across+(i+.5)*step,b.along,step*.25,gray(208),20); } else if (b.what>Plan::Apron) quad(b.at,b.ux,b.uy,0,0,b.along,b.across,gray(b.what==Plan::Bay ? 188 : 208),20);
    close(Flat::Marks);
    for (const auto& q:c.cars) if (q.kind<Lamp) {        // seen from above; the models stand on them
        const auto* k=kCars[q.kind]; const double a=k[0]*.47/unit, b=k[1]*.46/unit; const auto box=[&](double x0, double x1, double w, Color t) { const auto v=[&](double u, double s) { return vertex(q.at.x+q.dx*u-q.dy*s,q.at.y+q.dy*u+q.dx*s,t,20); }; const auto A=v(x0,-w), B=v(x1,-w), C=v(x0,w), D=v(x1,w); for (const auto i:{A,B,C,C,B,D}) f.index.push_back(i); };
        box(-a,a,b,q.paint); if (q.kind<Van) { box(a*.12,a*.42,b*.8,{40,42,46}); box(-a*.86,-a*.66,b*.8,{40,42,46}); }
    }
    close(Flat::Cars);
    for (const auto& h:c.houses) if (h.low<3) fill(h.rings,h.top,160);
    close(Flat::Roofs);
    for (const auto& w:c.wood) {            // crowns, for a view from afar
        const Point t=w.at; const float s=w.age; const double r=(2+s*5)/unit; const int q=int(chance(std::uint32_t(t.x*31+t.y))*12); const Color k{std::uint8_t(40+q+s*8),std::uint8_t(56+q+s*8),std::uint8_t(30+s*6)}; std::uint32_t v[6];
        for (int i=0;i<6;++i) v[i]=vertex(t.x+std::cos(i*1.0472)*r,t.y+std::sin(i*1.0472)*r,k,80);
        for (int i=2;i<6;++i) for (const auto e:{v[0],v[i-1],v[i]}) f.index.push_back(e);
    }
    close(Flat::Crowns);
    const auto light=[&](Point p, double radius, int tone, int power, int more=0) {
        for (int k=0;k<4;++k) f.lights.push_back({float(p.x)/kUnit,float(p.y)/kUnit,std::uint8_t(k&1 ? 255 : 0),std::uint8_t(k>>1 ? 255 : 0),std::uint8_t(std::min(radius*4,255.0)),std::uint8_t(tone),std::uint8_t(power),std::uint8_t(more),{}}); };
    for (const auto& p:c.lamps) { const auto s=mix(std::uint32_t(p.x/3000*7919+p.y/3000)); light(p,17+chance(s)*5,int(60+chance(s^5)*130),150+int(chance(std::uint32_t(p.x))*60)); }
    for (const auto& p:c.kept.pools) light(p.at,p.radius,p.tone,p.power);
    // The air over a town sends some of its light down again: no lawn between lit streets is black.
    { constexpr int N=12; std::array<int,N*N> n{}; for (const auto& p:c.lamps) ++n[std::size_t(std::clamp(p.y*N/kUnit,0,N-1)*N+std::clamp(p.x*N/kUnit,0,N-1))];
      for (int j=0;j<N;++j) for (int i=0;i<N;++i) { float sum=0, all=0; for (int y=std::max(j-3,0);y<=std::min(j+3,N-1);++y) for (int x=std::max(i-3,0);x<=std::min(i+3,N-1);++x) { const float w=1.f/(1+(x-i)*(x-i)+(y-j)*(y-j)); sum+=w*float(n[std::size_t(y*N+x)]); all+=w; }
          if (const int power=std::min(int(sum/all*1.6f),16); power>0) light({std::int32_t((i+.5)*kUnit/N),std::int32_t((j+.5)*kUnit/N)},63,95,power,3); } }
    // Shop windows and doors throw some light on the pavement.
    for (const auto& h:c.houses) if (h.low<1 && h.area>90 && h.use!=Shed && h.use!=Canopy && h.use!=Left) light(h.middle,std::min(6+std::sqrt(h.area)*.8,60.0),h.use==Shop || h.use==Office ? 215 : 150,h.use==Shop ? 70 : 26);
    return f;
}

// ---- houses

/// 36 bytes. normal: a byte for each of the body's axes, and the surface: 0 wall, 1 flat roof, 2 pitched roof, 3 deck, 4 plant on the roof, 5 iron, 6 bed of a railway.
/// way: along the wall in windows, up in storeys (roofs: metres). form: height over the ground in decimetres (two bytes), width of a window in 1/40 m, use*16+stuff.
struct Vertex { float at[3]; std::uint8_t normal[4]; float way[2]; std::uint8_t tint[4], form[4]; float deep; };
/// A thing of a model that stands in the town: from the centre of the mesh, where it looks and the way up (bytes of the body's axes), its model and paint.
struct Stand { float at[3]; std::int8_t ahead[4], up[4]; std::uint8_t paint[3], kind; };
struct Mesh {
    double centre[3]{};                     // body axes, metres
    float reach=0, low=0, high=0;           // of the points from the centre; heights over the radius
    std::deque<Vertex> points; std::deque<std::uint32_t> index;       // in small blocks: a list in one piece takes three times its size while it grows, and the heap of a worker never shrinks
    std::vector<Stand> stands; std::vector<Lane> lanes; std::vector<Run> tracks;       // a track lies in the square where it begins
    std::uint32_t part[19]{};               // of the index: sixteen squares (of the cell, or in detail 0 of its sixteenth), bridges, railways
};

/// A railway line for whoever drives on it: body axes, metres from the centre, the top of the rail. Ends of pieces that belong
/// together coincide, across the border of a cell to a few centimetres.
struct RailLine { Way way=Rail; bool metro=false, siding=false, bridge=false, tunnel=false; float lift=0; std::vector<Vec> line; };     // lift: from the ground to the top of the rail
inline constexpr float kRailLift=.55f, kTramLift=.03f, kDeckLift=.32f;
/// Without a height the lines lie on the sphere: cells of zoom 8 with the main lines of the Earth.
inline std::vector<RailLine> tracks(const Cell& c, double radius, const std::function<double(Vec)>& height) {
    std::vector<RailLine> o; const auto ground=[&](double x, double y) { return height ? height(c.direction(x,y)) : 0.; }; const double step=20*kUnit/c.metres; std::optional<Decks> decks; if (height) decks.emplace(c,ground,false);
    for (const auto& r:c.roads) if (r.way>=Rail && r.line.size()>1) {
        RailLine t; t.way=r.way; t.metro=r.metro; t.siding=r.siding; t.bridge=r.bridge; t.tunnel=r.tunnel; t.lift=!height ? 0 : r.bridge ? kDeckLift : r.way==Tram ? kTramLift : kRailLift;
        if (const auto* d=decks ? decks->of(std::int32_t(&r-c.roads.data())) : nullptr) { for (std::size_t i=0;i<r.line.size() && i<d->top.size();++i) t.line.push_back(c.direction(r.line[i].x,r.line[i].y)*(radius+d->top[i]+t.lift)); }
        else for (std::size_t i=0;i<r.line.size();++i) {
            const Point a=r.line[i ? i-1 : 0], b=r.line[i]; const int n=i && height ? std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/step))) : 1;
            for (int k=1;k<=n;++k) { const double u=double(k)/n, x=a.x+(b.x-a.x)*u, y=a.y+(b.y-a.y)*u; t.line.push_back(c.direction(x,y)*(radius+ground(x,y)+t.lift)); }
        }
        o.push_back(std::move(t));
    }
    return o;
}

/// The traffic as it is seen from high up: pieces of the lanes of the main streets, each as long as the distance between two cars. The k-th car
/// of a lane goes over one piece after the other by the clock, so the lamps flow without a car being thought out (Cities.h, kFlow).
struct Flow { float at[3]; std::int8_t ahead[3]; std::uint8_t length, lane, place, speed, share; };       // from the middle of the cell; length: quarters of a metre; place: number of the piece along its lane; speed: m/s; share: how many of 255 places have a car
inline Vec middle(const Cell& c, double radius) { return c.direction(kUnit/2,kUnit/2)*radius; }
inline std::vector<Flow> flows(const Cell& c, double radius, const std::function<double(Vec)>& height) {
    std::vector<Flow> o; const double unit=c.metres/kUnit; const bool left=leftHand(c.lat,c.lon); const Vec centre=middle(c,radius); const auto ground=[&](double x, double y) { return height ? height(c.direction(x,y)) : 0.; };
    static constexpr struct { std::uint8_t speed, share; double apart; } kKind[]{{0,0,30},{27,200,34},{19,190,30},{12,170,24},{11,140,24},{10,90,26}}; std::optional<Decks> decks; if (height) decks.emplace(c,ground,false);
    for (const auto& r:c.roads) {
        if (r.way<Motorway || r.way>Tertiary || r.earth || r.tunnel || r.strip || r.crossing || r.closed || r.line.size()<2) continue;
        const auto& kind=kKind[int(r.way)]; const auto lanes=share(r,left); std::vector<double> top; if (const auto* d=decks ? decks->of(std::int32_t(&r-c.roads.data())) : nullptr) top=d->top;
        std::vector<double> way(r.line.size(),0.); for (std::size_t i=1;i<r.line.size();++i) way[i]=way[i-1]+std::hypot(r.line[i].x-r.line[i-1].x,r.line[i].y-r.line[i-1].y)*unit;
        const double all=way.back(); if (all<8) continue; const int n=std::max(1,int(std::lround(all/kind.apart))); const double step=all/n; if (step>63) continue;
        for (int k=0;k<lanes.lanes;++k) {
            const bool back=lanes.back(k,left); const double aside=lanes.middle(k)/unit; const auto name=std::uint8_t(std::uint32_t(r.line[0].x*7+r.line[0].y*13+r.line.back().x*5+k*61)*2654435761u>>24);
            const auto place=[&](double m, double& x, double& y, double& h) { std::size_t i=1; while (i+1<way.size() && way[i]<m) ++i; const auto a=r.line[i-1], b=r.line[i]; const double l=std::max(way[i]-way[i-1],1e-6), t=std::clamp((m-way[i-1])/l,0.,1.), dx=(b.x-a.x)*unit/l, dy=(b.y-a.y)*unit/l; x=a.x+(b.x-a.x)*t-dy*aside; y=a.y+(b.y-a.y)*t+dx*aside; h=(top.size()==way.size() ? top[i-1]+(top[i]-top[i-1])*t : ground(x,y))+.7; };
            double x0, y0, h0; place(back ? all : 0,x0,y0,h0); Vec from=c.direction(x0,y0)*(radius+h0)-centre;
            for (int i=1;i<=n;++i) {
                double x, y, h; place(back ? all-step*i : step*i,x,y,h); const Vec to=c.direction(x,y)*(radius+h)-centre, d=to-from; const double mx=(x+x0)*.5, my=(y+y0)*.5, l=std::max(planet::length(d),1e-6);
                if (mx>=0 && my>=0 && mx<kUnit && my<kUnit) o.push_back({{float(from.x),float(from.y),float(from.z)},{std::int8_t(std::lround(d.x/l*127)),std::int8_t(std::lround(d.y/l*127)),std::int8_t(std::lround(d.z/l*127))},std::uint8_t(std::clamp(std::lround(step*4),1l,255l)),name,std::uint8_t(i&255),kind.speed,kind.share});
                from=to; x0=x; y0=y;
            }
        }
    }
    return o;
}

/// Is there a street with shops at this point, in units of the cell?
inline bool shopping(const Cell& c, double x, double y) {
    const double unit=c.metres/kUnit;
    for (const auto& r:c.roads) { if (r.way<Primary || r.way>Pedestrian || r.way==Service || r.bridge || r.tunnel) continue; const double reach=(r.wide*.5+7)/unit;
        for (std::size_t i=1;i<r.line.size();++i) { const auto a=r.line[i-1], b=r.line[i]; if (std::min(a.x,b.x)-reach>x || std::max(a.x,b.x)+reach<x || std::min(a.y,b.y)-reach>y || std::max(a.y,b.y)+reach<y) continue; const double dx=b.x-a.x, dy=b.y-a.y, t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); if (std::hypot(a.x+dx*t-x,a.y+dy*t-y)<reach) return true; } }
    return false;
}

/// Detail 0: roofs of their true shape, cornices, dormers, chimneys, lamps, cars, a sixteenth of the cell at a time (`sub`). 1: walls and plain roofs,
/// sixteenth after sixteenth, then bridges and railways (`part`). 2: only what is tall or wide.
/// A wall that a neighbour as high or higher stands against is left out.
/// height(direction): the ground there, metres over the radius of the body.
inline Mesh mesh(const Cell& c, int detail, double radius, const std::function<double(Vec)>& height, int sub=0) {
    using namespace detail;
    Mesh m; const double unit=c.metres/kUnit;
    // The ground of the cell every 1/256, seven to ten metres, for what is seen close up, else every 1/64; asked for where something stands.
    const int G=detail<2 ? 256 : 64; std::vector<float> g(std::size_t((G+1)*(G+1)),std::numeric_limits<float>::quiet_NaN());
    const auto ground=[&](double x, double y) {
        const double u=std::clamp(x/kUnit*G,0.0,double(G)), v=std::clamp(y/kUnit*G,0.0,double(G)); const int i=std::min(int(u),G-1), j=std::min(int(v),G-1); const double a=u-i, b=v-j;
        const auto h=[&](int p, int q) { auto& k=g[std::size_t(q*(G+1)+p)]; if (std::isnan(k)) k=float(height(c.direction(double(p)*kUnit/G,double(q)*kUnit/G))); return double(k); }; return h(i,j)*(1-a)*(1-b)+h(i+1,j)*a*(1-b)+h(i,j+1)*(1-a)*b+h(i+1,j+1)*a*b; };
    const Habit lands=habit(c.lat,c.lon); const double midX=detail ? kUnit/2 : ((sub&3)+.5)*kUnit/4, midY=detail ? kUnit/2 : ((sub>>2)+.5)*kUnit/4; const Vec up0=c.direction(midX,midY); const double base0=ground(midX,midY); const Vec centre=up0*(radius+base0);
    m.centre[0]=centre.x; m.centre[1]=centre.y; m.centre[2]=centre.z; m.low=1e9f; m.high=-1e9f;
    const Vec north0=planet::normalize(Vec{0,1,0}-up0*up0.y), east0=planet::cross(north0,up0);

    struct Corner { double x, y; Vec up; };
    const auto corner=[&](double x, double y) { return Corner{x,y,c.direction(x,y)}; };
    std::uint8_t tint[4]{}, form[4]{};
    const auto put=[&](const Corner& p, double over, double tall, Vec n, int kind, double u, double v, double deep=0) {      // over: height above the radius; tall: over the ground
        const Vec q=p.up*(radius+over)-centre; Vertex o; o.at[0]=float(q.x); o.at[1]=float(q.y); o.at[2]=float(q.z);
        const auto b=[](double a) { return std::uint8_t(std::lround((std::clamp(a,-1.0,1.0)*.5+.5)*254)); };
        o.normal[0]=b(n.x); o.normal[1]=b(n.y); o.normal[2]=b(n.z); o.normal[3]=std::uint8_t(kind); o.way[0]=float(u); o.way[1]=float(v);
        std::copy(tint,tint+4,o.tint); const int t=std::clamp(int(tall*10),0,65535); o.form[0]=std::uint8_t(t); o.form[1]=std::uint8_t(t>>8); o.form[2]=form[2]; o.form[3]=form[3]; o.deep=float(deep);
        m.reach=std::max(m.reach,float(planet::length(q))); m.low=std::min(m.low,float(over)); m.high=std::max(m.high,float(over)); m.points.push_back(o); return std::uint32_t(m.points.size()-1); };
    const auto tri=[&](std::uint32_t a, std::uint32_t b, std::uint32_t d) { m.index.push_back(a); m.index.push_back(b); m.index.push_back(d); };
    const auto axis=[&](double x, double y) { return planet::normalize(east0*x-north0*y); };        // y southwards
    const auto paintWith=[&](Color k, std::uint8_t seed) { tint[0]=k[0]; tint[1]=k[1]; tint[2]=k[2]; tint[3]=seed; };
    bool stays=false;       // the plain mesh has it too
    // A box on a roof or a mast: middle, half sides along (ax, ay), metres.
    const auto box=[&](double x, double y, double ax, double ay, double w, double d, double over, double tall, double h, int kind, bool lid=true) {
        const P2 e[4]={{-w,-d},{w,-d},{w,d},{-w,d}}; Corner q[4]; for (int i=0;i<4;++i) q[i]=corner(x+(e[i].x*ax-e[i].y*ay)/unit,y+(e[i].x*ay+e[i].y*ax)/unit);
        const double sink=kind>=16 && !stays ? 3.2 : 0;     // small things on a roof go down into it before the plain mesh takes over
        for (int i=0;i<4;++i) {
            const int k=(i+1)%4; const double dx=q[k].x-q[i].x, dy=q[k].y-q[i].y, l=std::max(std::hypot(dx,dy),1e-9); const Vec n=axis(dy/l,-dx/l);
            const auto a=put(q[i],over,tall,n,kind,0,0,sink), b=put(q[k],over,tall,n,kind,l*unit,0,sink), t=put(q[k],over+h,tall+h,n,kind,l*unit,h,sink), s=put(q[i],over+h,tall+h,n,kind,0,h,sink); tri(a,t,b); tri(a,s,t);
        }
        if (lid) { std::uint32_t v[4]; for (int i=0;i<4;++i) v[i]=put(q[i],over+h,tall+h,q[i].up,kind,e[i].x,e[i].y,sink); tri(v[0],v[2],v[1]); tri(v[0],v[3],v[2]); }
    };

    // The same from afar: eight corners.
    const auto lump=[&](double x, double y, double ax, double ay, double w, double d, double over, double tall, double h) {
        const P2 e[4]={{-w,-d},{w,-d},{w,d},{-w,d}}; std::uint32_t v[8]; for (int i=0;i<4;++i) { const double ex=(e[i].x*ax-e[i].y*ay), ey=(e[i].x*ay+e[i].y*ax), l=std::hypot(ex,ey); const auto q=corner(x+ex/unit,y+ey/unit); const Vec n=axis(ex/l,ey/l); v[i]=put(q,over,tall,n,20,0,0); v[i+4]=put(q,over+h,tall+h,planet::normalize(n+q.up*.8),20,0,h); }
        for (int i=0;i<4;++i) { const int k=(i+1)%4; tri(v[i],v[k+4],v[k]); tri(v[i],v[i+4],v[k+4]); } tri(v[4],v[6],v[5]); tri(v[4],v[7],v[6]);
    };

    // Party walls: the height of whoever has the same edge the other way round.
    const auto edge=[](Point a, Point b) { const auto n=[](std::int32_t v) { return std::uint64_t(std::uint32_t(v+8192)&0xffff); }; return n(a.x)<<48|n(a.y)<<32|n(b.x)<<16|n(b.y); };
    const auto whole=[&](const House_& h) { return h.low<.5 && (detail!=2 || h.height>=28 || h.area>=4000); };
    std::unordered_map<std::uint64_t,float> beside;
    for (const auto& h:c.houses) if (whole(h) && !(detail==1 && h.area<30)) { const float top=h.height-std::max(h.roofHeight,h.roof==FlatRoof ? .7f : 3.4f);
        for (std::size_t k=0;k<h.rings.size();++k) { const auto& r=h.rings[k]; double s=0; for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) s+=double(r[j].x)*r[i].y-double(r[i].x)*r[j].y; const bool same=(s>0)==(k==0);
            for (std::size_t i=0;i<r.size();++i) { const auto a=r[i], b=r[(i+1)%r.size()]; if (a==b) continue; auto& t=beside[same ? edge(a,b) : edge(b,a)]; t=std::max(t,top); } } }

    const auto place16=[](Point p) { return std::clamp(p.y*4/kUnit,0,3)*4+std::clamp(p.x*4/kUnit,0,3); };
    // The nearest detail is a sixteenth of a cell and comes in sixteenths again, a hundred metres each: a quarter of a million corners lie in one, and the eye sees few of them.
    const auto place=[&](Point p) { return detail ? place16(p) : std::clamp(p.y*16/kUnit-(sub>>2)*4,0,3)*4+std::clamp(p.x*16/kUnit-(sub&3)*4,0,3); };
    std::vector<const House_*> order; for (int k=0;k<16;++k) for (const auto& h:c.houses) if ((detail || place16(h.middle)==sub) && place(h.middle)==k) order.push_back(&h);
    int square=-1;
    for (const House_* one:order) {
        const House_& h=*one; if (detail<2) while (square<place(h.middle)) m.part[++square]=std::uint32_t(m.index.size());
        if (detail==2 && h.height<28 && h.area<4000) continue;
        if (detail==1 && h.area<30) continue;
        double floor=1e18; for (const auto& p:h.rings[0]) floor=std::min(floor,ground(p.x,p.y));
        std::vector<std::vector<P2>> rings;     // the outline turns so that the street is on the left of every edge
        for (std::size_t k=0;k<h.rings.size();++k) {
            const auto& r=h.rings[k]; if (r.size()<3) continue; if (detail==2 && k && h.area<8000) break; auto& o=rings.emplace_back();
            const double least=(detail==2 ? 3 : detail ? 1.2 : .05)/unit;
            for (const auto& p:r) if (o.empty() || std::hypot(p.x-o.back().x,p.y-o.back().y)>least) o.push_back({double(p.x),double(p.y)});
            if (o.size()<3) { o.clear(); for (const auto& p:r) o.push_back({double(p.x),double(p.y)}); }
            double s=0; for (std::size_t i=0,j=o.size()-1;i<o.size();j=i++) s+=o[j].x*o[i].y-o[i].x*o[j].y;
            if ((s>0)!=(k==0)) std::reverse(o.begin(),o.end());
        }
        if (rings.empty()) continue;
        // The roof: how high it stands over the eaves at a place. The ridge follows the long side of the narrowest box around.
        const int iron=russian(c.lat,c.lon) || (lands.palette==1 && h.roof!=Lean) ? 2 : 0;       // what lies on a slope: 0 tiles, 1 zinc with dormers, 2 sheets with standing seams
        bool skirt=false;       // a hipped roof over a crooked outline or round a court: every edge leans in as far as a wing is deep
        Roof roof=detail==2 || (detail && h.use==Shed) ? FlatRoof : h.roof; const auto& out=rings[0];
        P2 mid{}; for (const auto& p:out) mid.x+=p.x, mid.y+=p.y; mid.x/=double(out.size()); mid.y/=double(out.size());
        double ax=1, ay=0, half=0, wide=0; {
            double best=1e300;
            for (std::size_t i=0;i<out.size();++i) {
                const P2 a=out[i], b=out[(i+1)%out.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y); if (l*unit<1) continue; const double ux=(b.x-a.x)/l, uy=(b.y-a.y)/l; double x0=1e300, x1=-1e300, y0=1e300, y1=-1e300;
                for (const auto& p:out) { const double u=p.x*ux+p.y*uy, v=-p.x*uy+p.y*ux; x0=std::min(x0,u); x1=std::max(x1,u); y0=std::min(y0,v); y1=std::max(y1,v); }
                const double s=(x1-x0)*(y1-y0); if (s>=best) continue; best=s; const double u=(x0+x1)/2, v=(y0+y1)/2;
                if (x1-x0>=y1-y0) { ax=ux; ay=uy; half=(x1-x0)/2; wide=(y1-y0)/2; } else { ax=-uy; ay=ux; half=(y1-y0)/2; wide=(x1-x0)/2; }
                mid={u*ux-v*uy,u*uy+v*ux};
            }
            half*=unit; wide*=unit;
            const bool plain=rings.size()==1 && h.area>best*unit*unit*.72;
            if (!plain && (roof==Gabled || roof==Hipped || roof==Lean || roof==HalfHipped || roof==Gambrel || roof==Saltbox || roof==Round)) skirt=roof!=Lean && roof!=Round && h.area<8000, roof=skirt ? Mansard : FlatRoof;
            if (wide<=.5) roof=FlatRoof;
        }
        if (roof==HalfHipped) roof=Hipped;
        if (roof==Gambrel || roof==Saltbox) roof=Gabled;
        double rise=0, lean=0; if (skirt) { double round=0; for (const auto& q:rings) for (std::size_t i=0;i<q.size();++i) { const P2 a=q[i], b=q[(i+1)%q.size()]; round+=std::hypot(b.x-a.x,b.y-a.y)*unit; } lean=std::min(h.area/std::max(round,1.)*.92,9.); }
        if (roof!=FlatRoof) {
            rise=h.roofHeight>=0 ? h.roofHeight : skirt ? lean*(c.lat>50 && !russian(c.lat,c.lon) ? .75 : .48) : roof==Mansard ? std::min(3.4,h.height*.3) : roof==Dome || roof==Round ? wide : roof==Onion ? wide*2.2 : roof==Pyramid ? wide*(h.use==Temple && h.area<260 ? 1.6 : .7) : wide*((c.lat>50 && !russian(c.lat,c.lon)) || h.use==Temple ? .8 : .5);
            rise=std::min(rise,(h.height-h.low)*(roof==Dome || roof==Onion || roof==Pyramid ? 1. : .55)); if (rise<.3) roof=FlatRoof, rise=0;
        }
        const double eaves=h.height-rise;
        const auto lift=[&](P2 p) {
            const double u=std::fabs((p.x-mid.x)*ax+(p.y-mid.y)*ay)*unit, v=(-(p.x-mid.x)*ay+(p.y-mid.y)*ax)*unit, w=std::fabs(v);
            if (roof==Gabled) return rise*std::clamp(1-w/wide,0.0,1.0);
            if (roof==Hipped) return rise*std::clamp(std::min(1-w/wide,(half-u)/wide),0.0,1.0);
            if (roof==Lean) return rise*std::clamp(.5+v/wide*.5,0.0,1.0);
            if (roof==Round) return rise*std::sqrt(std::max(1-w*w/(wide*wide),0.0));
            return 0.;
        };
        const double storeyH=h.use==Flats || h.use==Unknown || h.use==Left ? std::clamp(h.counted && h.floors>0 && h.measured ? eaves/h.floors : 3.1,2.6,4.6) : h.front==Church && eaves-h.low>9 ? 9. : storey(h.use);
        const double floors=std::max(1.0,std::round((eaves-h.low)/storeyH)), storeys=std::min(floors,250.)+256*int(h.front);
        form[3]=std::uint8_t(int(h.use)<<4|int(h.stuff)|(h.height<28 && h.area<4000 ? 8 : 0));       // 8: not in detail 2, so it rises where 1 takes over
        const auto missing=[](double) { return 0.; };       // detail 1 has the same roofs, so nothing has to sink into a flat one
        paintWith(h.wall,h.seed);
        for (const auto& r:rings) for (std::size_t i=0;i<r.size();++i) {
            P2 a=r[i], b=r[(i+1)%r.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<.02) continue;
            if (h.cut && ((a.x==b.x && (a.x<=0 || a.x>=kUnit)) || (a.y==b.y && (a.y<=0 || a.y>=kUnit)))) continue;
            if (const auto k=beside.find(edge({int(b.x),int(b.y)},{int(a.x),int(a.y)})); k!=beside.end() && k->second>=h.height-rise*.6) continue;
            const Vec n=axis((b.y-a.y)*unit/l,-(b.x-a.x)*unit/l);
            const double window=h.front==Tower ? 3 : h.use==Office ? 2.7 : h.use==Works ? 5 : h.front==Church && eaves-h.low>9 ? 4.6 : 2.6+(h.seed&7)*.12, count=h.bare ? 1 : std::max(0.0,std::floor(l/window+.15)), across=h.bare ? 6.375 : count>0 ? l/count : l;
            form[2]=std::uint8_t(std::clamp(across*40,1.0,255.0));
            // A gable needs a point under the ridge.
            std::vector<P2> way{a}; if (rise>0 && (roof==Gabled || roof==Round)) { const double p=-(a.x-mid.x)*ay+(a.y-mid.y)*ax, q=-(b.x-mid.x)*ay+(b.y-mid.y)*ax; const int cuts=roof==Round ? 6 : 1; for (int k=1;k<=cuts;++k) { const double want=(roof==Round ? (k*2./(cuts+1)-1)*wide*(p<q ? 1 : -1) : 0.)/unit; if ((p<want)!=(q<want)) { const double t=(want-p)/(q-p); way.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t}); } } }
            // A stepped gable: brick stairs up to the ridge under slabs of pale stone.
            if (!detail && way.size()==2 && roof==Gabled && l>3.5 && l<11 && eaves>6 && (h.seed>>3&7)<5 && dutch(c.lat,c.lon)) {
                const double ux=(b.x-a.x)*unit/l, uy=(b.y-a.y)*unit/l, m=std::hypot(way[1].x-a.x,way[1].y-a.y)*unit; constexpr int S=4;
                for (int k=-S;k<=S;++k) { const double reach=k<0 ? m : l-m, step=reach/(S+.5), up=rise*(1-(std::abs(k)-.5)/(S+.5))+(k ? .25 : .55), w=step*.5; if (k==0 ? std::min(m,l-m)<.4 : w<.12) continue;
                    const double at=m+k*step, x=a.x+ux*at/unit, y=a.y+uy*at/unit; paintWith(h.wall,h.seed); box(x,y,ux,uy,k ? w : std::min(m,l-m)/(S+.5)*.5,.16,floor+eaves-.1,eaves-.1,up,20); paintWith({196,186,166},h.seed); box(x,y,ux,uy,(k ? w : std::min(m,l-m)/(S+.5)*.5)+.05,.21,floor+eaves-.1+up,eaves-.1+up,.13,20); }
                paintWith(h.wall,h.seed);
            }
            way.push_back(b); double s=0;
            for (std::size_t k=1;k<way.size();++k) {
                const auto p=corner(way[k-1].x,way[k-1].y), q=corner(way[k].x,way[k].y); const double d=std::hypot(way[k].x-way[k-1].x,way[k].y-way[k-1].y)*unit;
                // The street is on the left of an edge, so for whoever looks at the wall it runs to the left: fronts are counted from its end.
                const double u0=count>0 ? (l-s)/across : .5, u1=count>0 ? (l-s-d)/across : .5, bottom=h.low>.5 ? h.low : -4, tp=eaves+lift(way[k-1]), tq=eaves+lift(way[k]), v0=(bottom-h.low)/(eaves-h.low)*floors;
                const auto A=put(p,floor+bottom,std::max(bottom,0.),n,0,u0,v0,storeys), B=put(q,floor+bottom,std::max(bottom,0.),n,0,u1,v0,storeys), C=put(q,floor+tq,tq,n,0,u1,(tq-h.low)/(eaves-h.low)*floors,storeys+missing(tq)), D=put(p,floor+tp,tp,n,0,u0,(tp-h.low)/(eaves-h.low)*floors,storeys+missing(tp));
                tri(A,C,B); tri(A,D,C); s+=d;
            }
        }
        // Streets of Japan, Korea and China wear their signs one above another at the edge of a house, a line for everyone who rents a floor.
        if (!detail && lands.palette==5 && h.low<.5 && eaves>11 && !h.bare && h.use!=Temple && h.use!=Works && h.use!=House && chance(mix(h.seed*31u+std::uint32_t(h.middle.x)))<.55f)
            for (const auto& r:rings) for (std::size_t i=0;i<r.size();++i) {
                const P2 a=r[i], b=r[(i+1)%r.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<5) continue; const double ux=(b.x-a.x)/l, uy=(b.y-a.y)/l, nx=uy, ny=-ux;        // metres into units
                const std::uint32_t k=mix(std::uint32_t(a.x)*73856093u^std::uint32_t(a.y)*19349663u); if (chance(k)>.7f || !shopping(c,a.x+ux*l*.5+nx*4,a.y+uy*l*.5+ny*4)) continue;
                const double from=3.7+chance(k^3)*.8, rows=std::clamp(std::floor((eaves-from-1)/.62),4.,4.+std::floor(chance(k^5)*14)), wide=.75+chance(k^7)*.45, off=chance(k^9)<.5f ? .5 : l-.5, thick=.13; paintWith({150,150,146},std::uint8_t(k>>9));
                const auto at=[&](double u, double v) { return corner(a.x+ux*(off+u)+nx*v,a.y+uy*(off+u)+ny*v); };
                const auto face=[&](const Corner& p, const Corner& q, double broad) { const double dx=q.x-p.x, dy=q.y-p.y, w=std::max(std::hypot(dx,dy),1e-9); const Vec n=axis(dy/w,-dx/w); const double up=from+rows*.62; const auto A=put(p,floor+from,from,n,9,1,0,broad), B=put(q,floor+from,from,n,9,0,0,broad), C=put(q,floor+up,up,n,9,0,rows,broad), D=put(p,floor+up,up,n,9,1,rows,broad); tri(A,C,B); tri(A,D,C); };
                const auto p0=at(-thick,.12), p1=at(thick,.12), p2=at(thick,.12+wide), p3=at(-thick,.12+wide); const auto turn=(p1.x-p0.x)*(p2.y-p1.y)-(p1.y-p0.y)*(p2.x-p1.x)>0; 
                if (turn) { face(p1,p2,1); face(p3,p0,1); face(p2,p3,0); } else { face(p2,p1,1); face(p0,p3,1); face(p3,p2,0); }
            }
        paintWith(h.top,h.seed);
        const auto cap=[&](const std::vector<std::vector<P2>>& area, double over, int kind, bool down=false) {
            const auto base=std::uint32_t(m.points.size());
            for (const auto& r:area) for (const auto& p:r) { const auto q=corner(p.x,p.y); put(q,floor+over,over,down ? q.up*-1. : q.up,kind,((p.x-mid.x)*ax+(p.y-mid.y)*ay)*unit,(-(p.x-mid.x)*ay+(p.y-mid.y)*ax)*unit,kind==1 && !down ? missing(over) : 0); }
            const auto t=ears(area); for (std::size_t i=0;i+2<t.size();i+=3) if (down) tri(base+t[i],base+t[i+1],base+t[i+2]); else tri(base+t[i],base+t[i+2],base+t[i+1]);
        };
        if (h.low>.5) cap(rings,h.low,3,true);
        const auto place=[&](double p, double q) { return P2{mid.x+(p*ax-q*ay)/unit,mid.y+(p*ay+q*ax)/unit}; };
        const auto inside=[&](double x, double y) { bool in=false; for (const auto& r:rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) if ((r[i].y>y)!=(r[j].y>y) && x<(r[j].x-r[i].x)*(y-r[i].y)/(r[j].y-r[i].y)+r[i].x) in=!in; return in; };
        // The outline drawn in by so much, or let out.
        const auto moved=[&](double back) { std::vector<std::vector<P2>> in; const double most=std::fabs(back);
            for (const auto& r:rings) { auto& o=in.emplace_back(); const auto n=r.size(); for (std::size_t i=0;i<n;++i) { const P2 a=r[(i+n-1)%n], b=r[i], d=r[(i+1)%n]; const double l=std::max(std::hypot(b.x-a.x,b.y-a.y),1e-6), k=std::max(std::hypot(d.x-b.x,d.y-b.y),1e-6); P2 u{-(b.y-a.y)/l-(d.y-b.y)/k,(b.x-a.x)/l+(d.x-b.x)/k}; const double q=std::hypot(u.x,u.y); if (q<1e-6) { o.push_back(b); continue; } const double s=back*std::min(2/(q*q),1.4)*std::min(1.0,std::min(l,k)*.45/most); o.push_back({b.x+u.x*s,b.y+u.y*s}); } } return in; };
        // A chimney: the stack, its cap and a row of pots.
        const auto chimney=[&](P2 e, double ux, double uy, double w, double from, double tall) {
            paintWith(h.front==Terrace || lands.palette==2 || h.stuff==Brick ? Color{140,96,80} : Color{176,160,140},h.seed); if (detail) { lump(e.x,e.y,ux,uy,w,.27,floor+from,from,tall+.2); return; } stays=true; box(e.x,e.y,ux,uy,w,.24,floor+from,from,tall,20); stays=false; paintWith({168,158,146},h.seed); box(e.x,e.y,ux,uy,w+.07,.31,floor+from+tall,from+tall,.12,20);
            paintWith({158,96,70},h.seed); const int pots=std::clamp(int(w*2/.5),1,5); for (int i=0;i<pots;++i) { const double a=(i+.5)/pots*2*w-w; box(e.x+a*ux/unit,e.y+a*uy/unit,ux,uy,.10,.10,floor+from+tall+.12,from+tall+.12,.32+.2*chance(h.seed*3u+std::uint32_t(i)),20); }
        };
        const auto antenna=[&](P2 e, double from) { if (detail) return; paintWith({120,120,122},0); const double t=1.6+2*chance(h.seed*5u); box(e.x,e.y,ax,ay,.02,.02,floor+from,from,t,21); for (int i=0;i<3;++i) box(e.x,e.y,ax,ay,.5-.1*i,.012,floor+from+t-.12-.22*i,from+t,.02,21); };
        if (!detail) {      // A cornice runs round under the roof; a pitched one has eaves.
            const double far=h.front==Haussmann ? .42 : h.front==Classical ? .5 : h.front==South || h.front==Boards ? .55 : h.front==Terrace ? .16 : h.front==BrickBlock || h.front==Church ? .3 : 0;
            if (far>0 && !h.bare && h.height-h.low>2.4 && h.area>18 && roof!=Dome && roof!=Onion && roof!=Round && (h.use!=Shed || rise>0)) {
                static constexpr double kProfile[6][2]={{0,-.62},{.35,-.52},{.42,-.24},{1,-.16},{1,.05},{-.1,.16}}; std::vector<std::vector<P2>> line[6]; for (int k=0;k<6;++k) line[k]=moved(-far*kProfile[k][0]/unit);
                const double y0=roof==FlatRoof ? h.height-.55 : eaves, tallK=std::min(1.,(eaves-h.low)*.12); Color trim=h.wall; for (auto& v:trim) v=std::uint8_t(std::min(int(v*1.07)+6,226)); if (h.front==Classical && russian(c.lat,c.lon)) trim={208,205,197}; 
                for (std::size_t k=0;k<rings.size();++k) for (std::size_t i=0;i<rings[k].size();++i) {
                    const auto j=(i+1)%rings[k].size(); const P2 a=rings[k][i], b=rings[k][j]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<.3) continue;
                    if (const auto q=beside.find(edge({int(b.x),int(b.y)},{int(a.x),int(a.y)})); q!=beside.end() && q->second>=h.height-rise*.6-1) continue;
                    if (h.cut && ((a.x==b.x && (a.x<=0 || a.x>=kUnit)) || (a.y==b.y && (a.y<=0 || a.y>=kUnit)))) continue;
                    if (rise>0 && roof!=Hipped && roof!=Mansard && roof!=Pyramid && std::fabs(lift({(a.x*2+b.x)/3,(a.y*2+b.y)/3})-lift(a))>.12) continue;      // not across a gable
                    const Vec out0=axis((b.y-a.y)*unit/l,-(b.x-a.x)*unit/l);
                    for (int q=0;q<5;++q) {
                        const double dx=(kProfile[q+1][0]-kProfile[q][0])*far, dy=(kProfile[q+1][1]-kProfile[q][1])*tallK, e=std::max(std::hypot(dx,dy),1e-6), y1=y0+kProfile[q][1]*tallK, y2=y0+kProfile[q+1][1]*tallK;
                        if (q==4) paintWith(h.top,h.seed); else paintWith(trim,h.seed);
                        const Vec n=planet::normalize(out0*(dy/e)-up0*(dx/e)); const auto at=[&](const P2& v, double y, double u) { return put(corner(v.x,v.y),floor+y,y,n,4,u,y,missing(y)); };
                        const auto A=at(line[q][k][i],y1,0), B=at(line[q][k][j],y1,l), C=at(line[q+1][k][j],y2,l), D=at(line[q+1][k][i],y2,0); tri(A,C,B); tri(A,D,C);
                    }
                }
            }
        }
        // Lift houses and fans, where they fit; from afar only the large ones.
        const auto roofThings=[&] {
            const int few=std::min(1+int(h.area/600),18), many=detail ? few : std::max(few,std::min(2+int(h.area/260),12)); const double at0=h.height-(h.area>70 && h.height>6 ? .7 : 0);
            for (int k=0;k<many;++k) {
                const std::uint32_t s=mix(std::uint32_t(h.middle.x*31+h.middle.y*17+k*101)); const double u=(chance(s)-.5)*1.5*half, v=(chance(s^1)-.5)*1.3*wide, big=h.area>2500 && k<few ? 1.+chance(s^8)*1.6 : 1., w=big*(k==0 ? 1.8+chance(s^2)*1.4 : .6+chance(s^2)*1.1), d=big*(k==0 ? 1.6+chance(s^3) : .5+chance(s^3)*.9), t=k==0 ? 2.6 : .7+chance(s^4)*.9+(big>1 ? .8 : 0);
                const auto& at=place; bool ok=true;
                for (const double p:{-1.4,1.4}) for (const double q:{-1.4,1.4}) { const auto e=at(u+p*w,v+q*d); ok&=inside(e.x,e.y); }
                if (!ok) continue;
                const int shade=k==0 ? h.wall[0] : 150+int(chance(s^6)*50); paintWith(k==0 ? h.wall : Color{std::uint8_t(shade),std::uint8_t(shade),std::uint8_t(shade)},h.seed); const auto e=at(u,v); if (detail) { lump(e.x,e.y,ax,ay,w,d,floor+at0,at0,t); continue; } stays=k<few; box(e.x,e.y,ax,ay,w,d,floor+h.height-.7,h.height-.7,t,20); stays=false;
                if (k==0) { paintWith({120,120,118},h.seed); box(e.x,e.y,ax,ay,w+.15,d+.15,floor+h.height-.7+t,h.height-.7+t,.12,20); if (h.use!=Office) antenna(e,h.height-.7+t); }
                else if (k%3==1) { const double run=2+chance(s^7)*5; const auto f=at(u+w+run,v); if (inside(f.x,f.y)) { const auto g=at(u+w+run*.5,v); box(g.x,g.y,ax,ay,run*.5,.22,floor+h.height-.45,h.height-.45,.42,20); } }
            }
        };
        if (roof==FlatRoof) {
            const bool rim=!detail && h.area>70 && h.height>6 && h.use!=Canopy; cap(rings,h.height-(rim ? .7 : 0),1);
            if (detail) { if (detail==1 && !h.bare && h.use!=Works && h.use!=Canopy && h.area>=160 && h.height>6) roofThings(); continue; }
            if (!rim) continue;
            // The parapet: its top and its side that looks at the roof.
            const auto within=moved(std::min(.24,wide*.2)/unit);
            for (std::size_t k=0;k<rings.size();++k) for (std::size_t i=0;i<rings[k].size();++i) { const auto j=(i+1)%rings[k].size(); const P2 a=rings[k][i], b=rings[k][j], a1=within[k][i], b1=within[k][j]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<.3) continue; const Vec n=axis(-(b.y-a.y)*unit/l,(b.x-a.x)*unit/l);
                const auto at=[&](const P2& p, double y, const Vec& o, double u, double v) { return put(corner(p.x,p.y),floor+y,y,o,4,u,v,missing(y)); };
                const auto A=at(b1,h.height-.72,n,0,0), B=at(a1,h.height-.72,n,l,0), C=at(a1,h.height,n,l,.7), D=at(b1,h.height,n,0,.7); tri(A,C,B); tri(A,D,C);
                const auto E=at(a,h.height,up0,0,0), F=at(b,h.height,up0,l,0), G=at(b1,h.height,up0,l,.24), H=at(a1,h.height,up0,0,.24); tri(E,G,F); tri(E,H,G); }
            if (h.bare==2) {        // merlons along both sides
                paintWith(h.wall,h.seed); for (const auto& r:rings) for (std::size_t i=0;i<r.size();++i) { const P2 a=r[i], b=r[(i+1)%r.size()]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; const int many=int(l/2.3); if (many<1) continue; const double ux=(b.x-a.x)/l*unit, uy=(b.y-a.y)/l*unit;
                    for (int k=0;k<many;++k) { const double t=(k+.5)*l/many; box(a.x+(ux*t-uy*.32)/unit,a.y+(uy*t+ux*.32)/unit,ux,uy,.68,.3,floor+h.height-.05,h.height-.05,1.7,20); } } }
            if (!h.bare && h.use!=Works && h.area>=160) roofThings();
        } else if (roof==Mansard) {
            // Steep zinc for a storey, then almost flat; the outline shrinks where it may.
            std::vector<std::vector<P2>> in; const double back=(skirt ? lean : std::min(1.25,wide*.35))/unit;
            in=moved(back);
            // A narrow neck or a court: what was drawn in must still lie on the house, or the slopes would hang over the yard.
            if (skirt) for (int k=0;k<4;++k) { bool ok=true; for (std::size_t q=0;q<in.size() && ok;++q) for (std::size_t i=0;i<in[q].size() && ok;++i) { const P2 a=in[q][i], b=in[q][(i+1)%in[q].size()]; ok=inside(a.x,a.y) && inside((a.x+b.x)/2,(a.y+b.y)/2); } if (ok) break; lean*=.5; rise*=.5; in=moved(lean/unit); }
            const double top=eaves+rise*(skirt ? 1. : .86); const int dormers=skirt ? iron : 1; const double nx=skirt ? rise/std::hypot(rise,lean) : .9, nz=skirt ? lean/std::hypot(rise,lean) : .42;
            for (std::size_t k=0;k<rings.size();++k) { const auto n=rings[k].size(); double s=0; for (std::size_t i=0;i<n;++i) { const auto j=(i+1)%n; const P2 a=rings[k][i], b=rings[k][j]; const double l=std::hypot(b.x-a.x,b.y-a.y)*unit; if (l<.02) continue; const auto p=corner(a.x,a.y), q=corner(b.x,b.y), t=corner(in[k][j].x,in[k][j].y), v=corner(in[k][i].x,in[k][i].y);
                const Vec nn=planet::normalize(axis((b.y-a.y)*unit/l,-(b.x-a.x)*unit/l)*nx+p.up*nz); form[2]=std::uint8_t(std::clamp(l/std::max(1.0,std::floor(l/2.9+.15))*40,1.0,255.0));
                const double w=skirt ? 1. : form[2]/40., slope=skirt ? std::hypot(rise,lean) : 1.; const auto A=put(p,floor+eaves,eaves,nn,2,s/w,0,dormers+missing(eaves)), B=put(q,floor+eaves,eaves,nn,2,(s+l)/w,0,dormers+missing(eaves)), C=put(t,floor+top,top,nn,2,(s+l)/w,slope,dormers+missing(top)), D=put(v,floor+top,top,nn,2,s/w,slope,dormers+missing(top)); tri(A,C,B); tri(A,D,C); s+=l;
                // Dormers stand over the windows.
                const int many=l>3 && !detail && !skirt ? int(std::floor(l/2.9+.15)) : 0; const double bay=l/std::max(many,1), dh=std::min(rise*.74,2.05), ux=(b.x-a.x)/l*unit, uy=(b.y-a.y)/l*unit; if (dh<1.1) continue;
                for (int q=0;q<many;++q) {
                    const double along=(q+.5)*bay, x=a.x+ux*along/unit, y=a.y+uy*along/unit, ix=-uy, iy=ux; const Vec fore=axis((b.y-a.y)*unit/l,-(b.x-a.x)*unit/l), left=axis(-ux,-uy);
                    const auto at=[&](double side, double deep) { return corner(x+(side*ux+deep*ix)/unit,y+(side*uy+deep*iy)/unit); }; const double y0=eaves+.12, y1=y0+dh; const auto keep=form[2];
                    paintWith(h.wall,h.seed); form[2]=120; const double code=1+256*13; const auto P=at(-.7,.22), Q=at(.7,.22), P2_=at(-.7,1.7), Q2=at(.7,1.7);
                    const auto e0=put(P,floor+y0,y0,fore,0,.73,.16,code), e1=put(Q,floor+y0,y0,fore,0,.27,.16,code), e2=put(Q,floor+y1,y1,fore,0,.27,.995,code), e3=put(P,floor+y1,y1,fore,0,.73,.995,code); tri(e0,e2,e1); tri(e0,e3,e2);
                    paintWith(h.top,h.seed); const auto wall=[&](const Corner& f, const Corner& g, Vec n, bool turn) { const auto v0=put(f,floor+y0-.3,y0,n,4,0,0), v1=put(g,floor+y0-.3,y0,n,4,1,0), v2=put(g,floor+y1,y1,n,4,1,1), v3=put(f,floor+y1,y1,n,4,0,1); if (turn) { tri(v0,v1,v2); tri(v0,v2,v3); } else { tri(v0,v2,v1); tri(v0,v3,v2); } };
                    wall(P2_,P,left,false); wall(Q,Q2,left*-1.,false);
                    const auto lid=[&](double side) { const Vec n=planet::normalize(left*(side<0 ? .35 : -.35)+up0); const auto v0=put(at(side*.86,.06),floor+y1-.02,y1,n,4,0,0), v1=put(at(0,.06),floor+y1+.34,y1+.3,n,4,1,0), v2=put(at(0,1.9),floor+y1+.34,y1+.3,n,4,1,1), v3=put(at(side*.86,1.9),floor+y1-.02,y1,n,4,0,1); if (side<0) { tri(v0,v2,v1); tri(v0,v3,v2); } else { tri(v0,v1,v2); tri(v0,v2,v3); } };
                    lid(-1); lid(1); paintWith(h.wall,h.seed); { const auto v0=put(at(-.8,.12),floor+y1-.02,y1,fore,4,0,0), v1=put(at(.8,.12),floor+y1-.02,y1,fore,4,1,0), v2=put(at(0,.12),floor+y1+.32,y1+.3,fore,4,.5,1); tri(v0,v2,v1); }
                    form[2]=keep;
                }
                paintWith(h.top,h.seed); } }
            cap(in,top,1);
            // Chimneys on the party walls.
            if (skirt) { if (h.use!=Shed) for (int k=0;k<std::min(1+int(h.area/450),4);++k) { const auto u=mix(h.seed*131u+std::uint32_t(k)); const P2 v=place((chance(u)-.5)*1.5*half,(chance(u^1)-.5)*1.2*wide); if (inside(v.x,v.y)) chimney(v,ax,ay,.42,eaves+rise*.3,rise*.7+1.); } }
            else for (const double e:{-1.,1.}) for (const double q:{-.45,.45}) { const P2 v=place(e*(half-.45),q*wide), t=place(e*(half-1.6),q*wide); if (wide>3 && inside(v.x,v.y) && inside(t.x,t.y)) chimney(v,-ay,ax,std::min(1.7,wide*.3),top-.4,1.9); }
        } else if (roof==Dome || roof==Onion || roof==Pyramid) {
            const int rows=roof==Pyramid ? 1 : detail ? 6 : 14; const int skin=roof==Pyramid ? 4 : 7; if (skin==7) form[2]=h.dome; const auto n=out.size(); std::vector<std::uint32_t> last;
            for (int k=0;k<=rows;++k) {
                const double t=double(k)/rows, s=roof==Pyramid ? 1-t : roof==Dome ? std::cos(t*planet::kPi/2) : t<.7 ? 1+.22*std::sin(t/.7*planet::kPi)-t*.75 : (1-t)/.3*.33, y=roof==Dome ? std::sin(t*planet::kPi/2) : t;
                std::vector<std::uint32_t> now; for (std::size_t i=0;i<=n;++i) { const P2 p=out[i%n], e=out[(i+1)%n], b=out[(i+n-1)%n]; const auto q=corner(mid.x+(p.x-mid.x)*s,mid.y+(p.y-mid.y)*s); const double dx=e.x-b.x, dy=e.y-b.y, l=std::max(std::hypot(dx,dy),1e-9); const double flat=roof==Dome ? y : roof==Pyramid ? wide/std::hypot(wide,rise) : t*.4; now.push_back(put(q,floor+eaves+rise*y,eaves+rise*y,planet::normalize(axis(dy/l,-dx/l)*(1-flat*.9)+q.up*flat),skin,skin==7 ? double(i)/double(n) : double(i),t)); }
                if (k) for (std::size_t i=0;i<n;++i) { tri(last[i],now[i+1],last[i+1]); tri(last[i],now[i],now[i+1]); }
                last=std::move(now);
            }
        } else {
            // The outline is cut where the slope turns, and every piece is lifted onto its own plane.
            const auto cut=[&](const std::vector<P2>& r, double nx, double ny, double d) { std::vector<P2> o; for (std::size_t i=0;i<r.size();++i) { const P2 a=r[i], b=r[(i+1)%r.size()]; const double p=a.x*nx+a.y*ny-d, q=b.x*nx+b.y*ny-d; if (p>=0) o.push_back(a); if ((p>0 && q<0) || (p<0 && q>0)) { const double t=p/(p-q); o.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t}); } } return o; };
            const double vx=-ay, vy=ax, mu=mid.x*ax+mid.y*ay, mv=mid.x*vx+mid.y*vy; std::vector<std::vector<P2>> parts;
            if (roof==Lean) parts.push_back(out);
            else if (roof==Round) { const int K=detail ? 4 : 7; for (int k=0;k<K;++k) { const double a=(k*2./K-1)*wide/unit+mv, b=((k+1)*2./K-1)*wide/unit+mv; parts.push_back(cut(cut(out,vx,vy,k ? a : -1e18),-vx,-vy,k+1<K ? -b : -1e18)); } }
            else for (const double s:{1.,-1.}) {
                auto p=cut(out,vx*s,vy*s,mv*s);
                if (roof==Hipped) for (const double e:{1.,-1.}) {       // beyond the hips the roof falls towards the ends
                    const double nx=ax*e-vx*s, ny=ay*e-vy*s, d=(mu*e-mv*s)+(half-wide)/unit; auto end=cut(p,nx,ny,d); if (end.size()>=3) parts.push_back(std::move(end)); p=cut(p,-nx,-ny,-d); }
                parts.push_back(std::move(p));
            }
            for (const auto& p:parts) {
                if (p.size()<3) continue;
                const double e=.4/unit; const P2 q=[&] { P2 s{}; for (const auto& v:p) s.x+=v.x/double(p.size()), s.y+=v.y/double(p.size()); return s; }();
                const double sx=(lift({q.x+e,q.y})-lift({q.x-e,q.y}))/(2*e*unit), sy=(lift({q.x,q.y+e})-lift({q.x,q.y-e}))/(2*e*unit); const Vec n=planet::normalize(up0-east0*sx+north0*sy);
                const auto base=std::uint32_t(m.points.size()); const double sl=std::max(std::hypot(sx,sy),1e-6), k=std::sqrt(1+sl*sl);
                for (const auto& v:p) { const double y=eaves+lift(v); put(corner(v.x,v.y),floor+y,y,n,2,(-(v.x-mid.x)*sy+(v.y-mid.y)*sx)/sl*unit,((v.x-mid.x)*sx+(v.y-mid.y)*sy)/sl*unit*k,iron); }
                const auto t=ears({p}); for (std::size_t i=0;i+2<t.size();i+=3) tri(base+t[i],base+t[i+2],base+t[i+1]);
            }
            if (h.area>45 && h.use!=Shed && h.use!=Temple && roof!=Lean) { const double u=(chance(h.seed*7u)-.5)*half, x=mid.x+(u*ax-wide*.3*-ay)/unit, y=mid.y+(u*ay+wide*.3*ax)/unit; chimney({x,y},ax,ay,.42,eaves+rise*.5,rise*.5+.8); if (h.seed%3==0) antenna(place(u*.4,0),eaves+rise*.95); }
        }
    }
    if (m.points.empty()) m.low=m.high=float(base0);
    // What carries the large bridges: whole, by the cell of their middle.
    const auto great=[&](const Laid& w, const std::vector<double>& ends, const Decks& all, const Banks& banks) {
        const Great& g=*w.g; const double L=g.length; const int N=std::clamp(int(L/5),12,1200); std::vector<double> top(std::size_t(N+1),0), many(std::size_t(N+1),0); double lo=1e9, hi=-1e9;
        for (const auto& d:all.all()) { const auto& r=c.roads[std::size_t(d.road)]; const auto& l=r.line; for (std::size_t i=1;i<l.size() && i<d.top.size();++i) { const auto a=w.at(l[i-1].x,l[i-1].y), b=w.at(l[i].x,l[i].y); const double x=b.x-a.x, y=b.y-a.y, far=std::hypot(x,y); if (far<.05 || std::fabs(x)<.93*far) continue; const int n=std::max(1,int(far/2.5));
                for (int k=0;k<=n;++k) { const double t=double(k)/n, s=a.x+x*t, o=a.y+y*t; if (std::fabs(s)>L*.5 || std::fabs(o)>g.width*.5+1.5) continue; const auto at=std::size_t(std::lround((s/L+.5)*N)); top[at]+=std::lerp(d.top[i-1],d.top[i],t); ++many[at]; const double e=d.edge.size()>i ? std::max(d.edge[i][0].off,d.edge[i][1].off) : Decks::half(r)+(Decks::walks(r) ? Decks::kWalk : 0); lo=std::min(lo,o-e); hi=std::max(hi,o+e); } } }
        int first=-1, last=-1, seen=0; for (int i=0;i<=N;++i) if (many[std::size_t(i)]>0) { top[std::size_t(i)]/=many[std::size_t(i)]; if (first<0) first=i; else for (int k=last+1;k<i;++k) top[std::size_t(k)]=std::lerp(top[std::size_t(last)],top[std::size_t(i)],double(k-last)/(i-last)); last=i; ++seen; }
        if (seen*3<N) return; for (int i=0;i<first;++i) top[std::size_t(i)]=top[std::size_t(first)]; for (int i=last+1;i<=N;++i) top[std::size_t(i)]=top[std::size_t(last)];
        const auto road=[&](double s) { const double u=std::clamp((s/L+.5)*N,0.,double(N)); const int i=std::min(int(u),N-1); return std::lerp(top[std::size_t(i)],top[std::size_t(i+1)],u-i); };
        double bed=2.5, water=1e9; int wet=0; for (int i=0;i<=40;++i) { const double s=(i/40.-.5)*L; const auto p=w.point(s,0); const double h=height(c.direction(p.x,p.y)), level=h<-8 && h>-300 ? 0 : h; if (i && i<40) bed=std::max(bed,road(s)-std::max(h,level-25)+.6); if (Laid::blue(c,banks,p.x,p.y)) water=std::min(water,road(s)-level), ++wet; } if (!wet) water=std::max(bed-1,1.5); water=std::max(water,1.);
        Great q=g; const double shift=(lo+hi)*.5; q.width=float(std::clamp(hi-lo+.8,3.,g.width+9.)); std::vector<double> at(ends); for (auto& s:at) s+=L*.5; const auto o=greatWorks(q,at,bed,water,detail);
        const Vec ahead=axis(w.way().x,w.way().y), right=axis(-w.way().y,w.way().x), up=c.direction(w.point(0,0).x,w.point(0,0).y); const auto seed=mix(std::uint32_t(std::int64_t(g.lon*1e4))*31U^std::uint32_t(std::int64_t(g.lat*1e4))); static constexpr Color steel[]={{150,154,154},{126,134,132},{112,126,118},{166,168,164},{98,108,116},{138,132,120}};
        const Color paints[]={{146,142,134},{150,140,122},steel[seed%6],{178,180,178},{104,82,60},gray8(80)};
        for (std::size_t s=0;s<o.index.size();++s) { if (o.index[s].empty()) continue; form[2]=std::uint8_t(s==1 ? 81 : 80); paintWith(paints[s],std::uint8_t(s==2 || s==3 ? 40 : seed)); std::unordered_map<std::uint32_t,std::uint32_t> is;
            for (std::size_t i=0;i<o.index[s].size();++i) { const auto k=o.index[s][i]; const auto [v,fresh]=is.try_emplace(k,0); if (fresh) { const auto& p=o.points[k]; const double at2=p.s-L*.5; const auto e=w.point(at2,p.o+shift); const double h=road(at2)+p.up; const bool flat=std::fabs(p.nu)>.7, end=std::fabs(p.ns)>.7; v->second=put(corner(e.x,e.y),h,std::max(double(p.up)+bed,3.),planet::normalize(ahead*p.ns+up*p.nu+right*p.no),3,end ? p.o : p.s,flat ? p.o : p.up+bed,1); } m.index.push_back(v->second); } }
        if (detail==2) { form[2]=80; paintWith({118,117,114},std::uint8_t(seed)); std::uint32_t was[4]{}; for (int i=0;i<=N;i+=std::max(1,N/60)) { const double s=(double(i)/N-.5)*L; std::uint32_t v[4]; int k=0; for (const auto& [side,low]:{std::pair{-.5,1.1},{-.5,0.},{.5,0.},{.5,1.1}}) { const auto e=w.point(s,shift+side*(q.width-.8)); const auto p=corner(e.x,e.y); v[k++]=put(p,road(s)-low,3,low>0 ? right*(side>0 ? 1. : -1.) : p.up,3,s,low,1); } if (i) for (int j=0;j<3;++j) { tri(was[j],v[j+1],v[j]); tri(was[j],was[j+1],v[j+1]); } std::copy(v,v+4,was); } }
        form[2]=100; };
    if (detail==2) { if (greatWorks && std::any_of(c.greats.begin(),c.greats.end(),[&](const Great& g) { return Laid(c,g).ours(); })) { const Banks banks(c); std::optional<Decks> all;
            // From afar a height every eighty metres will do: asked for at every knot of the web they took a second in the browser.
            constexpr int n=30, in=3; constexpr double step=double(kUnit)/(n-2*in); std::vector<double> kept(std::size_t((n+1)*(n+1)),1e9);
            const auto knot=[&](int i, int j) { auto& h=kept[std::size_t(j*(n+1)+i)]; if (h>1e8) h=height(c.direction((i-in)*step,(j-in)*step)); return h; };
            const auto low=[&](double x, double y) { const double u=x/step+in, v=y/step+in; const int i=int(std::floor(u)), j=int(std::floor(v)); if (i<0 || j<0 || i>=n || j>=n) return height(c.direction(x,y)); const double f=u-i, g=v-j; return (knot(i,j)*(1-f)+knot(i+1,j)*f)*(1-g)+(knot(i,j+1)*(1-f)+knot(i+1,j+1)*f)*g; };
            for (const auto& w:laid(c,banks)) if (w.ours()) { if (!all) all.emplace(c,low,false); great(w,footings(c,w,banks),*all,banks); } } m.low=std::min(m.low,float(base0)); return m; }
    if (detail<2) while (square<16) m.part[++square]=std::uint32_t(m.index.size());

    // Bridges: what a road lies on where it leaves the ground (Bridges.h). way: across from the middle, along; deep: half the carriageway.
    form[3]=0; form[2]=100; const Banks banks(c); std::optional<Decks> decks; const auto raise=[&]() -> const Decks& { if (!decks) decks.emplace(c,[&](double x, double y) { return height(c.direction(x,y)); }); return *decks; };
    const auto greats=detail==1 ? laid(c,banks) : std::vector<Laid>{}; const auto borne=[&](double x, double y) { return std::any_of(greats.begin(),greats.end(),[&](const Laid& g) { return g.holds(x,y); }); };
    if (detail==1) { const Decks& all=raise(); Near lie; for (std::size_t k=0;k<c.roads.size();++k) if (const auto& r=c.roads[k]; !raised(r) && !r.tunnel && r.way!=NoWay && (r.way<=Pedestrian || r.way>=Rail)) lie.add(r,std::int32_t(k));
        for (const auto& d:all.all()) { const auto& r=c.roads[std::size_t(d.road)]; const auto& l=r.line; const std::size_t n=l.size(); if (d.top.size()!=n || n<2) continue;
            const double whole=d.s.back(), cw=r.way>=Pedestrian && r.way<Rail ? Decks::half(r) : r.wide*.5; const bool foot=r.way>=Pedestrian && r.way<Rail, rail=r.way>=Rail, fast=r.way<=Trunk, old=Decks::arched(r,whole), stone=!rail && !fast && !r.link && (old || r.ramp) && r.way!=Steps;
            const int lanes=std::min(share(r,leftHand(c.lat,c.lon)).lanes,15), code=rail ? 64 : r.way==Steps ? 48 : foot ? 32 : r.paved || r.earth ? 32 : lanes|(fast ? 16 : 0); const double thick=r.known ? .45 : fast || rail ? 1.5 : foot ? .5 : 1.; const Color skin=stone ? Color{146,139,124} : foot ? gray8(126) : Color{140,137,130}, floor=foot ? gray8(118) : r.paved ? gray8(112) : gray8(82);
            const auto tall=[&](std::size_t i) { return d.top[i]-d.ground[i]; }; const auto& open=d.air;
            std::vector<double> low(n), crown(n); for (std::size_t i=0;i<n;++i) low[i]=d.top[i]-thick;
            if (old) for (std::size_t i=1;i<n;) { if (!open[i]) { ++i; continue; } std::size_t e=i; while (e+1<n && open[e+1]) ++e; const double a=d.s[i-1], b=d.s[e], span=std::max(b-a,.1); double least=1e9; for (std::size_t k=i-1;k<=e;++k) least=std::min(least,tall(k)); const double rise=std::clamp(least-.7-1.4,.0,span*.42); for (std::size_t k=i-1;k<=e;++k) { const double u=2*(d.s[k]-a)/span-1; low[k]=d.top[k]-.7-rise*(1-std::sqrt(std::max(1-u*u,0.))); } i=e+1; }
            const auto spot=[&](std::size_t i, int k, double off) { const double q=k ? -off : off; return corner(l[i].x+d.side[i][0]*q/unit,l[i].y+d.side[i][1]*q/unit); };
            const auto face=[&](const Corner& a, const Corner& b, double a0, double a1, double b0, double b1, Vec nn, int kind, double u0, double u1, double deep, double g0, double g1) {      // upright, from a to b
                const auto A=put(a,a0,std::max(a0-g0,3.),nn,kind,u0,a0-g0,deep), B=put(b,b0,std::max(b0-g1,3.),nn,kind,u1,b0-g1,deep), C=put(a,a1,std::max(a1-g0,3.),nn,kind,u0,a1-g0,deep), D=put(b,b1,std::max(b1-g1,3.),nn,kind,u1,b1-g1,deep); tri(A,B,D); tri(A,D,C); };
            for (std::size_t i=1;i<n;++i) { const auto &e=d.edge[i-1], &f=d.edge[i]; const double w0=e[0].off+e[1].off, w1=f[0].off+f[1].off; if (w0<.08 && w1<.08) continue; const std::size_t j=i-1; const double g0=d.ground[j], g1=d.ground[i];
                form[2]=std::uint8_t(code); paintWith(floor,Decks::lit(r) ? std::uint8_t(1+(d.road&1)) : std::uint8_t(0)); const int top=rail ? 6 : 3;
                // The way across: edge, kerb, middle, kerb, edge.
                struct Rib { double x[2], h[2]; }; std::vector<Rib> rib; const auto side=[&](int k) { const auto &a=e[std::size_t(k)], &b=f[std::size_t(k)]; const double s=k ? 1 : -1; const double in0=std::min(cw,a.off), in1=std::min(cw,b.off); const bool walk=a.walk && b.walk; std::array<Rib,3> o{Rib{{s*in0,s*in1},{a.joined ? a.top : d.top[j],b.joined ? b.top : d.top[i]}},Rib{{s*in0,s*in1},{d.top[j]+.14,d.top[i]+.14}},Rib{{s*a.off,s*b.off},{a.top+(walk ? .14 : 0),b.top+(walk ? .14 : 0)}}}; if (!a.joined) o[0].h[0]=d.top[j]; if (!b.joined) o[0].h[1]=d.top[i]; if (!walk) o[1]=o[0]; return o; };
                const auto L=side(0), Q=side(1); rib={L[2],L[1],L[0],Q[0],Q[1],Q[2]}; const auto place2=[&](const Rib& q, int k) { const std::size_t at=k ? i : j; return spot(at,q.x[k]>0,std::fabs(q.x[k])); };
                for (std::size_t q=1;q<rib.size();++q) { const auto &a=rib[q-1], &b=rib[q]; if (std::fabs(a.x[0]-b.x[0])+std::fabs(a.x[1]-b.x[1])<.01 && std::fabs(a.h[0]-b.h[0])<.01) continue; const bool kerb=q==2 || q==4; if (kerb && std::fabs(a.h[0]-b.h[0])<.01) continue; std::uint32_t v[4]; int m2=0; for (const int k:{0,1}) for (const auto* t:{&a,&b}) { const auto p=place2(*t,k); v[m2++]=put(p,t->h[k],3,kerb ? axis(d.side[i][0],d.side[i][1])*(q==2 ? -1. : 1.) : p.up,top,t->x[k],d.s[k ? i : j],cw); } tri(v[0],v[1],v[3]); tri(v[0],v[3],v[2]); }
                // Its sides: a parapet or a railing, the edge of the slab, a wall down to the ground where nothing passes below.
                const bool air=open[i]; const double b0=air ? low[j] : std::min(g0,d.top[j])-.7, b1=air ? low[i] : std::min(g1,d.top[i])-.7;
                for (int k=0;k<2;++k) { const auto &a=e[std::size_t(k)], &b=f[std::size_t(k)]; const double out=k ? -1 : 1;
                    // Where two decks part, the parapet begins at the very corner between them; it never runs across a deck.
                    const double cut=a.inside!=b.inside ? std::clamp(a.deep/(a.deep-b.deep),0.,1.) : 0, from=a.inside && !b.inside ? cut : 0, to=b.inside && !a.inside ? cut : 1; const bool shut=(a.joined && b.joined) || (a.inside && b.inside) || (a.joined!=b.joined && std::fabs(a.off-b.off)>1.5) || to-from<.02;
                    const auto part=[&](double t, double o0, double o1) { const double z0=out*o0/unit, z1=out*o1/unit; return corner(std::lerp(l[j].x+d.side[j][0]*z0,l[i].x+d.side[i][0]*z1,t),std::lerp(l[j].y+d.side[j][1]*z0,l[i].y+d.side[i][1]*z1,t)); };
                    const auto p=part(from,a.off,b.off), q=part(to,a.off,b.off); const Vec nn=axis(d.side[i][0]*out,d.side[i][1]*out);
                    const auto along=[](double u, double v, double t) { return u+(v-u)*t; }; const double liftA=std::max(d.top[j]-g0,d.open[j] ? 3. : 0.), liftB=std::max(d.top[i]-g1,d.open[i] ? 3. : 0.), lift0=along(liftA,liftB,from), lift1=along(liftA,liftB,to), topA=along(a.top,b.top,from), topB=along(a.top,b.top,to), kerb=a.walk && b.walk ? .14 : 0;
                    form[2]=std::uint8_t(stone ? 81 : 80); paintWith(skin,std::uint8_t(d.road*37)); const double s0=along(d.s[j],d.s[i],from), s1=along(d.s[j],d.s[i],to); if (!shut) face(p,q,along(b0,b1,from),topA+kerb,along(b0,b1,to),topB+kerb,nn,3,s0,s1,1,g0,g1);
                    const bool middle=a.joined && b.joined && !a.inside && !b.inside && fast && !r.link && std::max(w0,w1)>5; if ((shut && !middle) || r.known) continue; const auto grow=[&](double lift) { return std::clamp((lift-.35)/.9,0.,1.); }; const double tall0=(fast || rail ? .9 : 1.05)*(middle ? 1 : grow(lift0)), tall1=(fast || rail ? .9 : 1.05)*(middle ? 1 : grow(lift1)); if (tall0<.02 && tall1<.02) continue;
                    if (!stone && !fast && !rail) { form[2]=96; paintWith(foot ? Color{70,84,78} : Color{92,96,98},0); face(p,q,topA+kerb,topA+kerb+tall0,topB+kerb,topB+kerb+tall1,nn,3,s0,s1,1,topA+kerb,topB+kerb); }
                    else { const double w=stone ? .38 : .26; const double w0b=std::max(a.off-w,-a.off), w1b=std::max(b.off-w,-b.off); const auto p2=part(from,w0b,w1b), q2=part(to,w0b,w1b); const double h0=topA+kerb+tall0, h1=topB+kerb+tall1; face(p,q,topA+kerb,h0,topB+kerb,h1,nn,3,s0,s1,1,g0,g1); face(p2,q2,topA,h0,topB,h1,nn*-1.,3,s0,s1,1,g0,g1);
                        const auto A=put(p,h0,3,p.up,3,s0,0,1), B=put(q,h1,3,q.up,3,s1,0,1), C=put(p2,h0,3,p.up,3,s0,w,1), D=put(q2,h1,3,q.up,3,s1,w,1); tri(A,B,D); tri(A,D,C); } }
                form[2]=std::uint8_t(stone ? 81 : 80); paintWith(skin,std::uint8_t(d.road*37));
                if (air) { const auto A=spot(j,0,e[0].off), B=spot(j,1,e[1].off), C=spot(i,0,f[0].off), D=spot(i,1,f[1].off); const Vec down=A.up*-1.; const auto a=put(A,b0,3,down,3,e[0].off,d.s[j],1), b=put(B,b0,3,down,3,-e[1].off,d.s[j],1), q=put(C,b1,3,down,3,f[0].off,d.s[i],1), t=put(D,b1,3,down,3,-f[1].off,d.s[i],1); tri(a,b,t); tri(a,t,q); }
                for (const bool end:{false,true}) { const std::size_t at=end ? i : j; const bool other=end ? i+1<n ? open[i+1]!=0 : d.on[1] : j ? open[j]!=0 : d.on[0]; if (!air || other || (end && i+1==n && onRim(l[i])) || (!end && !j && onRim(l[0]))) continue;       // the abutment
                    const auto& g=d.edge[at]; const auto A=spot(at,0,g[0].off), B=spot(at,1,g[1].off); const Vec nn=axis(l[i].x-double(l[j].x),l[i].y-double(l[j].y))*(end ? -1. : 1.); const double foot2=d.ground[at]-.7; if (low[at]-foot2>.05) face(A,B,foot2,low[at],foot2,low[at],nn,3,-g[0].off,g[1].off,1,d.ground[at],d.ground[at]); }
                if (rail) { paintWith({120,104,92},20); form[2]=100; const auto rod=[&](double a) { std::uint32_t v[8]; for (const int k:{0,1}) { const std::size_t at=k ? i : j; const Vec s=axis(d.side[at][0],d.side[at][1]), up=c.direction(l[at].x,l[at].y); int m2=k*4; for (const auto& [x,z]:{std::pair{a-.035,.10},{a-.035,.31},{a+.035,.31},{a+.035,.10}}) v[m2++]=put(spot(at,x<0,std::fabs(x)),d.top[at]+z,3,planet::normalize(up*(z>.2 ? 2. : .2)+s*(x>a ? 1. : -1.)),5,a,d.s[at]); } for (int q=0;q<3;++q) { tri(v[q],v[q+4],v[q+5]); tri(v[q],v[q+5],v[q+1]); } }; if (w0>1.7 && w1>1.7) { rod(.7525); rod(-.7525); } }
            }
            // Piers where nobody drives.
            if (old || foot || r.known || whole<24) continue; form[2]=80; paintWith({136,133,126},std::uint8_t(d.road*37));
            for (std::size_t i=1;i<n;) { if (!open[i]) { ++i; continue; } std::size_t e=i; while (e+1<n && open[e+1]) ++e; const double a=d.s[i-1], b=d.s[e]; const int count=int((b-a)/31); for (int k=1;k<=count;++k) { const double want=a+(b-a)*k/(count+1);
                    for (const double shift:{0.,4.,-4.,8.,-8.,12.,-12.}) { const double s=want+shift; if (s<a+3 || s>b-3) continue; std::size_t q=1; while (q+1<n && d.s[q]<s) ++q; const double t=std::clamp((s-d.s[q-1])/std::max(d.s[q]-d.s[q-1],1e-6),0.,1.), x=l[q-1].x+(l[q].x-l[q-1].x)*t, y=l[q-1].y+(l[q].y-l[q-1].y)*t, dx=l[q].x-l[q-1].x, dy=l[q].y-l[q-1].y, len=std::max(std::hypot(dx,dy),1e-9); if (banks.wet(x,y) || borne(x,y)) break; const double top=d.top[q-1]+(d.top[q]-d.top[q-1])*t-thick, foot2=height(c.direction(x,y))-.8, half=std::max(r.wide*.5-1.2,.8);
                        const auto busy=[&](const Near& where, bool decks2) { bool hit=false; const double m2=24/unit; where.each(x-m2,y-m2,x+m2,y+m2,[&](const Near::Piece& p) { if (hit || p.road==d.road) return; const auto& o=c.roads[std::size_t(p.road)]; const Point u=o.line[p.i-1], v=o.line[p.i]; for (const double z:{-half,0.,half}) { const double px=x-dy/len*z/unit, py=y+dx/len*z/unit, ex=v.x-u.x, ey=v.y-u.y, w=std::clamp(((px-u.x)*ex+(py-u.y)*ey)/std::max(ex*ex+ey*ey,1e-9),0.,1.); if (std::hypot(u.x+ex*w-px,u.y+ey*w-py)*unit>o.wide*.5+1.3) continue; if (decks2) { const auto* f=all.of(p.road); if (!f || f->top[p.i]>top-1) continue; } hit=true; } }); return hit; };
                        if (busy(lie,false) || busy(all.web(),true)) continue; if (top-foot2>1.5) { box(x,y,dx/len,dy/len,.75,half*.62,foot2,0,top-foot2,3,false); box(x,y,dx/len,dy/len,.95,half,top-1.1,2,1.1,3,true); } break; } }
                i=e+1; } } }
    for (const auto& w:greats) if (w.ours()) great(w,footings(c,w,banks),raise(),banks);
    form[2]=100;
    if (detail==1 && banks) {
        for (const auto& r:c.roads) if (const auto* d=r.bridge && !r.known ? raise().of(std::int32_t(&r-c.roads.data())) : nullptr) { form[2]=80; paintWith({142,136,124},0);       // of the stuff of a deck: iron is drawn nearer than it is and would come up through the road
            banks.piers(r,[&](P2 p, P2 way, double half, double at) { if (borne(p.x,p.y)) return; const double top=Decks::at(*d,at)-1.2, foot=ground(p.x,p.y)-.4; if (top>foot+.2) box(p.x,p.y,way.x,way.y,1.5,half,foot,0,top-foot,3); }); }
        form[2]=100; paintWith({158,151,136},0);
        banks.walls([&](P2 p, P2 q) { const double dx=q.x-p.x, dy=q.y-p.y, l=std::hypot(dx,dy); box((p.x+q.x)/2,(p.y+q.y)/2,dx/l,dy/l,l*unit/2+.05,.22,std::min(ground(p.x,p.y),ground(q.x,q.y))-.3,0,1.25,5); });
    }
    m.part[17]=std::uint32_t(m.index.size());
    if (detail==1) for (const auto& r:c.roads) if (r.way==Rail && !r.bridge && !r.tunnel) {      // the bed and two rails, bent with the ground every 20 m
        const auto& l=r.line; std::uint32_t v[12]{}; double s=0; bool first=true; const double step=20/unit;
        for (std::size_t i=1;i<l.size();++i) {
            const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, n=std::hypot(dx,dy); if (n<1) continue; const int cuts=std::max(1,int(std::ceil(n/step)));
            for (int k=first ? 0 : 1;k<=cuts;++k) {
                const double t=double(k)/cuts, x=l[i-1].x+dx*t, y=l[i-1].y+dy*t, h=ground(x,y), along=s+n*t*unit; const Vec side=axis(-dy/n,dx/n); std::uint32_t o[12];
                const auto at=[&](double a, double z, Vec nn, int kind) { return put(corner(x-dy/n*a/unit,y+dx/n*a/unit),h+z,std::max(z,0.),nn,kind,a,along); }; const Vec up=c.direction(x,y);
                paintWith({106,98,89},r.metro ? 40 : 90); o[0]=at(-2.3,-.25,planet::normalize(up-side*.7),6); o[1]=at(-1.6,.36,planet::normalize(up-side*.3),6); o[2]=at(1.6,.36,planet::normalize(up+side*.3),6); o[3]=at(2.3,-.25,planet::normalize(up+side*.7),6);
                paintWith({120,104,92},20); for (int q=0;q<2;++q) { const double a=q ? .7175+.035 : -.7175-.035; o[4+4*q]=at(a-.035,.34,side*-1.,5); o[5+4*q]=at(a-.035,.55,planet::normalize(up*2.-side),5); o[6+4*q]=at(a+.035,.55,planet::normalize(up*2.+side),5); o[7+4*q]=at(a+.035,.34,side,5); }
                if (!first) for (const int q:{0,1,2,4,5,6,8,9,10}) { tri(v[q],o[q],o[q+1]); tri(v[q],o[q+1],v[q+1]); }
                std::copy(o,o+12,v); first=false;
            }
            s+=n*unit;
        }
    }
    m.part[18]=std::uint32_t(m.index.size());
    if (detail==0) for (const auto& q:c.cars) if (place16(q.at)==sub) {
        const double e=1.4/unit, h0=ground(q.at.x-q.dx*e,q.at.y-q.dy*e), h1=ground(q.at.x+q.dx*e,q.at.y+q.dy*e), l0=ground(q.at.x+q.dy*e*.5,q.at.y-q.dx*e*.5), l1=ground(q.at.x-q.dy*e*.5,q.at.y+q.dx*e*.5); double high=(h0+h1)*.5; if (q.road>=0) if (const auto* d=raise().of(q.road)) { const auto& l=c.roads[std::size_t(q.road)].line; double least=1e18; for (std::size_t i=1;i<l.size() && i<d->s.size();++i) { const double dx=l[i].x-l[i-1].x, dy=l[i].y-l[i-1].y, t=std::clamp(((q.at.x-l[i-1].x)*dx+(q.at.y-l[i-1].y)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.), far=std::hypot(l[i-1].x+dx*t-q.at.x,l[i-1].y+dy*t-q.at.y); if (far<least) least=far, high=d->top[i-1]+(d->top[i]-d->top[i-1])*t+(q.kind<Lamp ? 0 : .14); } }
        const Vec up=c.direction(q.at.x,q.at.y), v=up*(radius+high)-centre, fore=planet::normalize(axis(q.dx,q.dy)*2.8+up*(h1-h0)), left=planet::normalize(axis(q.dy,-q.dx)*1.4+up*(l0-l1)), top=planet::cross(fore,left);
        const auto b=[](double a) { return std::int8_t(std::lround(std::clamp(a,-1.,1.)*127)); }; m.stands.push_back({{float(v.x),float(v.y),float(v.z)},{b(fore.x),b(fore.y),b(fore.z),std::int8_t(q.kit)},{b(top.x),b(top.y),b(top.z),std::int8_t(q.seed)},{q.paint[0],q.paint[1],q.paint[2]},q.kind}); m.reach=std::max(m.reach,float(planet::length(v))+5);
    }
    if (detail==0) { for (const auto& q:c.lanes) if (place16(q.at)==sub) {
        const double run=q.lane.run/unit; double h0=ground(q.at.x,q.at.y), h1=ground(q.at.x+q.dx*run,q.at.y+q.dy*run);
        if (const auto* d=q.road>=0 ? raise().of(q.road) : nullptr) { const auto& r=c.roads[std::size_t(q.road)]; const auto on=[&](double a) { return Decks::at(*d,a)+.02; };
            std::size_t i=1; while (i+1<r.line.size() && i+1<d->s.size() && d->s[i]<q.along) ++i; const Point a=r.line[i-1], b=r.line[i]; const double way=q.dx*(b.x-a.x)+q.dy*(b.y-a.y)<0 ? -1 : 1; h0=on(q.along); h1=on(q.along+way*q.lane.run); }
        const Vec up=c.direction(q.at.x,q.at.y), v=up*(radius+h0)-centre, fore=planet::normalize(axis(q.dx,q.dy)*double(q.lane.run)+up*(h1-h0)), top=planet::cross(fore,planet::normalize(axis(q.dy,-q.dx))); const auto b=[](double a) { return std::int8_t(std::lround(std::clamp(a,-1.,1.)*127)); };
        Lane o=q.lane; o.at[0]=float(v.x); o.at[1]=float(v.y); o.at[2]=float(v.z); const Vec w=planet::normalize(top); const std::int8_t f[4]{b(fore.x),b(fore.y),b(fore.z),std::int8_t(q.road>=0)}, t[4]{b(w.x),b(w.y),b(w.z),0}; std::copy(f,f+4,o.ahead); std::copy(t,t+4,o.up); m.lanes.push_back(o); } for (const auto& t:c.tracks) if (place16(t.at)==sub) m.tracks.push_back(t); }
    if (m.points.empty()) { m.low=m.high=float(base0); }
    return m;
}

// ---- main roads and railways between the towns

/// A line as pairs of points in its middle; color: the way across it, -1..1 in bytes, for a shader that knows the width.
struct Net { std::vector<FlatVertex> points; std::vector<std::uint32_t> index; enum { Railways, Secondaries, Primaries, Trunks, Motorways, Layers }; std::uint32_t first[Layers+1]{}; };
inline Net net(const Cell& c) {
    Net o;
    for (int layer=0;layer<Net::Layers;++layer) {
        const Way way=layer==Net::Railways ? Rail : Way(int(Secondary)-(layer-1));
        for (const auto& r:c.roads) if (r.way==way) for (std::size_t i=0;i<r.line.size();++i) {
            const auto& l=r.line; const Point a=l[i ? i-1 : 0], p=l[i], b=l[i+1<l.size() ? i+1 : i]; const auto unit=[](Point u, Point v) { const double x=v.x-u.x, y=v.y-u.y, n=std::max(std::hypot(x,y),1e-9); return std::pair{x/n,y/n}; };
            const auto [ax,ay]=unit(a,p); const auto [bx,by]=unit(p,b); double x=-(ay+by), y=ax+bx; const double n=std::max(std::hypot(x,y),1e-9); x/=n; y/=n;
            for (const double s:{1.,-1.}) o.points.push_back({float(p.x)/kUnit,float(p.y)/kUnit,{std::uint8_t(std::lround(127.5+127*x*s)),std::uint8_t(std::lround(127.5+127*y*s)),0},std::uint8_t(way)});
            const auto k=std::uint32_t(o.points.size()); if (i) for (const auto v:{k-4,k-3,k-2,k-2,k-3,k-1}) o.index.push_back(v);
        }
        o.first[layer+1]=std::uint32_t(o.index.size());
    }
    return o;
}

/// What a mesh weighs little enough to send: centre, reach, low, high, counts, points, index. Layer Cities.h takes it as it is.
struct Parcel { std::uint32_t kind=0, z=0, x=0, y=0, detail=0, points=0, index=0, lights=0; double centre[3]{}; float reach=0, low=0, high=0, metres=0; std::uint32_t first[Flat::Layers+1]{}; std::uint32_t rails=0, trees=0, mask=0, stands=0, part[19]{}, lanes=0, tracks=0; float ball[16][4]{}; };       // lanes: in kind 2 pieces of Flow; tracks: bytes of them; rails: bytes of railway lines; trees: single ones of the map, one Vec each; mask: points a side of Mask, one bit each; all at the end; ball: of each square of `part`, its middle from the centre and its radius
inline std::vector<std::uint8_t> packed(const std::vector<Run>& tracks) {
    std::vector<std::uint8_t> o; const auto put=[&](const void* p, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(p); o.insert(o.end(),b,b+n); };
    for (const auto& t:tracks) { const std::uint8_t a[8]{t.way,t.kit,t.flags,t.phase,std::uint8_t(t.rank),std::uint8_t(t.next.size()),std::uint8_t(std::min<std::size_t>(t.cross.size(),255)),std::uint8_t(t.keep.size())}; put(&t.id,4); put(&t.length,4); put(&t.speed,4); put(a,8); put(t.next.data(),t.next.size()*4); put(t.cross.data(),std::size_t(a[6])*4); put(t.keep.data(),t.keep.size()*4); }
    return o;
}
inline std::vector<Run> trackList(const std::uint8_t* p, std::size_t size) {
    std::vector<Run> o; const auto* e=p+size;
    while (e-p>=20) { Run t; std::uint8_t a[8]; std::memcpy(&t.id,p,4); std::memcpy(&t.length,p+4,4); std::memcpy(&t.speed,p+8,4); std::memcpy(a,p+12,8); p+=20; t.way=a[0]; t.kit=a[1]; t.flags=a[2]; t.phase=a[3]; t.rank=std::int8_t(a[4]); if (e-p<(std::ptrdiff_t(a[5])+a[6]+a[7])*4) break; const auto get=[&](auto& v, std::size_t n) { v.resize(n); if (n) std::memcpy(v.data(),p,n*4); p+=n*4; }; get(t.next,a[5]); get(t.cross,a[6]); get(t.keep,a[7]); o.push_back(std::move(t)); }
    return o;
}
inline std::vector<std::uint8_t> parcel(const Cell& c, const Mesh& m, int detail, int sub=0) {
    Parcel h; h.kind=1; h.z=std::uint32_t(c.z); h.x=c.x; h.y=c.y; h.detail=std::uint32_t(detail); h.points=std::uint32_t(m.points.size()); h.index=std::uint32_t(m.index.size()); std::copy(m.centre,m.centre+3,h.centre); h.reach=m.reach; h.low=m.low; h.high=m.high; h.metres=float(c.metres); h.stands=std::uint32_t(m.stands.size()); h.lanes=std::uint32_t(m.lanes.size()); const auto tracks=packed(m.tracks); h.tracks=std::uint32_t(tracks.size()); std::copy(m.part,m.part+19,h.part); if (!detail) h.z+=2, h.x=h.x*4+std::uint32_t(sub&3), h.y=h.y*4+std::uint32_t(sub>>2);
    if (detail<2) for (int q=0;q<16;++q) if (m.part[q+1]>m.part[q]) { float a[3]{1e9f,1e9f,1e9f}, b[3]{-1e9f,-1e9f,-1e9f}; for (auto i=m.part[q];i<m.part[q+1];++i) for (int k=0;k<3;++k) { const float x=m.points[m.index[i]].at[k]; a[k]=std::min(a[k],x); b[k]=std::max(b[k],x); }
        for (int k=0;k<3;++k) h.ball[q][k]=(a[k]+b[k])*.5f; h.ball[q][3]=.5f*std::sqrt((b[0]-a[0])*(b[0]-a[0])+(b[1]-a[1])*(b[1]-a[1])+(b[2]-a[2])*(b[2]-a[2])); }
    std::vector<std::uint8_t> o(sizeof h+m.points.size()*sizeof(Vertex)+m.index.size()*4+m.stands.size()*sizeof(Stand)+m.lanes.size()*sizeof(Lane)+tracks.size()); std::memcpy(o.data(),&h,sizeof h);
    const auto lay=[&](const auto& list, std::size_t at) { for (const auto& v:list) { std::memcpy(o.data()+at,&v,sizeof v); at+=sizeof v; } }; lay(m.points,sizeof h);
    lay(m.index,sizeof h+m.points.size()*sizeof(Vertex));
    auto* end=o.data()+o.size()-tracks.size(); if (!tracks.empty()) std::memcpy(end,tracks.data(),tracks.size()); end-=m.lanes.size()*sizeof(Lane); if (h.lanes) std::memcpy(end,m.lanes.data(),m.lanes.size()*sizeof(Lane));
    if (h.stands) std::memcpy(end-m.stands.size()*sizeof(Stand),m.stands.data(),m.stands.size()*sizeof(Stand));
    return o;
}
inline std::vector<std::uint8_t> packed(const std::vector<RailLine>& lines) {
    std::vector<std::uint8_t> o; const auto put=[&](const void* p, std::size_t n) { const auto* b=static_cast<const std::uint8_t*>(p); o.insert(o.end(),b,b+n); };
    for (const auto& l:lines) { const std::uint32_t head[2]{std::uint32_t(l.way)|std::uint32_t(l.metro)<<8|std::uint32_t(l.siding)<<9|std::uint32_t(l.bridge)<<10|std::uint32_t(l.tunnel)<<11,std::uint32_t(l.line.size())}; put(head,8); put(&l.lift,4); put(l.line.data(),l.line.size()*sizeof(Vec)); }
    return o;
}
inline std::vector<RailLine> railLines(const std::uint8_t* p, std::size_t size) {
    std::vector<RailLine> o; const auto* e=p+size;
    while (e-p>=12) { std::uint32_t head[2]; std::memcpy(head,p,8); RailLine l; l.way=Way(head[0]&255); l.metro=head[0]>>8&1; l.siding=head[0]>>9&1; l.bridge=head[0]>>10&1; l.tunnel=head[0]>>11&1; std::memcpy(&l.lift,p+8,4); p+=12; if (std::size_t(e-p)/sizeof(Vec)<head[1]) break; l.line.resize(head[1]); std::memcpy(l.line.data(),p,head[1]*sizeof(Vec)); p+=head[1]*sizeof(Vec); o.push_back(std::move(l)); }
    return o;
}
/// Kind 3: main roads and railways of a cell of zoom 8.
inline std::vector<std::uint8_t> parcel(const Cell& c, const Net& f, const std::vector<RailLine>& lines) {
    Parcel h; h.kind=3; h.z=std::uint32_t(c.z); h.x=c.x; h.y=c.y; h.points=std::uint32_t(f.points.size()); h.index=std::uint32_t(f.index.size()); h.metres=float(c.metres); std::copy(f.first,f.first+Net::Layers+1,h.first);
    const auto rails=packed(lines); h.rails=std::uint32_t(rails.size()); const std::size_t a=f.points.size()*sizeof(FlatVertex), b=f.index.size()*4; std::vector<std::uint8_t> o(sizeof h+a+b); std::memcpy(o.data(),&h,sizeof h);
    if (a) std::memcpy(o.data()+sizeof h,f.points.data(),a);
    if (b) std::memcpy(o.data()+sizeof h+a,f.index.data(),b);
    o.insert(o.end(),rails.begin(),rails.end()); return o;
}
/// Where nothing may grow or lie: houses, roads and water of a cell, 2 m a point. For the forest and the stones.
class Mask {
public:
    enum What { Taken, Hard, Lawn };        // Hard: paved, built or wet, a metre a point; Lawn: mown grass
    Mask()=default;
    explicit Mask(const Cell& c) : Mask(c,flat(c)) {}
    Mask(const Cell& c, const Flat& f) : x_(c.x), y_(c.y), n_(std::ldexp(1.0,c.z)), side_(std::clamp(int(c.metres/16)*8,64,2048)), bits_(bytes(side_),0) {
        const auto fill=[&](int from, int to, bool wet) { for (auto i=f.first[from];i+2<f.first[to];i+=3) { const auto &a=f.points[f.index[i]], &b=f.points[f.index[i+1]], &d=f.points[f.index[i+2]]; if (!wet || a.kind==255) paint(a.x*side_,a.y*side_,b.x*side_,b.y*side_,d.x*side_,d.y*side_); } };
        fill(Flat::Areas,Flat::Paths,true); fill(Flat::Kerbs,Flat::Marks,false); fill(Flat::Roofs,Flat::Crowns,false);
        const auto shape=[&](const auto& rings) { const double k=double(side_)/kUnit; std::vector<double> x; double low=1e18, high=-1e18; for (const auto& r:rings) for (const auto& p:r) { low=std::min(low,double(p.y)); high=std::max(high,double(p.y)); }
            for (int j=std::max(int(std::max(low,0.)*k),0);j<=std::min(int(std::min(high,double(kUnit))*k),side_-1);++j) { x.clear(); detail::across(rings,(j+.5)/k,x); for (std::size_t q=0;q+1<x.size();q+=2) for (int i=std::max(int(x[q]*k),0);i<=std::min(int(x[q+1]*k),side_-1);++i) bits_[(std::size_t(j)*std::size_t(side_)+std::size_t(i))>>3]|=std::uint8_t(1<<(i&7)); } };
        const auto inner=std::size_t(side_)*std::size_t(side_)/8; for (auto i=f.first[Flat::Areas];i+2<f.first[Flat::Marks];i+=3) { const auto &a=f.points[f.index[i]], &b=f.points[f.index[i+1]], &d=f.points[f.index[i+2]]; const double k=2*side_; const int what=a.kind<72 || a.kind>=118 ? Hard : a.kind==80 && i<f.first[Flat::Paths] ? Lawn : Taken; if (what) paint(a.x*k,a.y*k,b.x*k,b.y*k,d.x*k,d.y*k,2*side_,inner*(what==Hard ? 1 : 5),what==Hard ? .45 : 0); }
        for (auto i=f.first[Flat::Roofs];i+2<f.first[Flat::Crowns];i+=3) { const auto &a=f.points[f.index[i]], &b=f.points[f.index[i+1]], &d=f.points[f.index[i+2]]; const double k=2*side_; paint(a.x*k,a.y*k,b.x*k,b.y*k,d.x*k,d.y*k,2*side_,inner,.45); }
        for (const auto& r:c.roads) if (detail::raised(r) || (r.way==Rail && !r.bridge && !r.tunnel)) for (std::size_t i=1;i<r.line.size();++i) { const double k=2.*side_/kUnit, ax=r.line[i-1].x*k, ay=r.line[i-1].y*k, bx=r.line[i].x*k, by=r.line[i].y*k, l=std::hypot(bx-ax,by-ay); if (l<1e-6) continue; const double w=(r.bridge ? Decks::half(r)+(Decks::walks(r) ? Decks::kWalk : 0) : 2.2)/c.metres*2*side_/l, x=(by-ay)*w, y=(ax-bx)*w; paint(ax-x,ay-y,bx-x,by-y,bx+x,by+y,2*side_,inner,.6); paint(ax-x,ay-y,bx+x,by+y,ax+x,ay+y,2*side_,inner,.6); }
        for (const auto& r:c.models) shape(r);
        for (const auto& a:c.kept.places) shape(a.outline);
        for (const auto& a:c.patches) if (a.kind==Plaza || a.kind==Parking || a.kind==Sand || a.made) shape(a.rings);     // nothing grows on a beach or out of a paved square but what the map plants there
        // Among houses nothing grows by itself: the trees there are the map's and the gardener's (plant()), not those of the climate.
        { constexpr int B=64; std::vector<std::uint8_t> town(B*B,0); for (const auto& h:c.houses) { const int i=std::clamp(h.middle.x*B/kUnit,0,B-1), j=std::clamp(h.middle.y*B/kUnit,0,B-1), r=h.area>400 ? 3 : 2; for (int y=std::max(j-r,0);y<=std::min(j+r,B-1);++y) for (int x=std::max(i-r,0);x<=std::min(i+r,B-1);++x) town[std::size_t(y*B+x)]=1; }
          for (int j=0;j<side_;++j) for (int i=0;i<side_;++i) if (town[std::size_t(j*B/side_*B+i*B/side_)]) bits_[(std::size_t(j)*std::size_t(side_)+std::size_t(i))>>3]|=std::uint8_t(1<<(i&7)); }
        for (const auto& r:c.roads) if ((r.way==Rail && !r.bridge && !r.tunnel) || detail::raised(r)) for (std::size_t i=1;i<r.line.size();++i) {     // nothing leans over the rails or grows through a bridge
            const double k=double(side_)/kUnit, ax=r.line[i-1].x*k, ay=r.line[i-1].y*k, bx=r.line[i].x*k, by=r.line[i].y*k, l=std::hypot(bx-ax,by-ay); if (l<1e-6) continue; const double w=(r.bridge ? r.wide*.5+3.5 : 5)/c.metres*side_/l, x=(by-ay)*w, y=(ax-bx)*w;
            paint(ax-x,ay-y,bx-x,by-y,bx+x,by+y); paint(ax-x,ay-y,bx+x,by+y,ax+x,ay+y);
        }
    }
    /// From the end of a parcel: bytes(side).
    Mask(std::uint32_t x, std::uint32_t y, int z, int side, const std::uint8_t* bits) : x_(x), y_(y), n_(std::ldexp(1.0,z)), side_(side) {
        // Kept by squares of 32 x 32 points: those with nothing in them, or full, take no room.
        if (side_<=0) return; packed_=true; std::vector<std::uint8_t> one(kSquare); for (int layer=0;layer<3;++layer) { const int n=layer ? 2*side_ : side_, across=(n+31)/32; const auto* from=bits+start(What(layer)); start_[layer]=where_.size();
            for (int y=0;y<across;++y) for (int x=0;x<across;++x) { for (int j=0;j<32;++j) for (int k=0;k<4;++k) one[std::size_t(j*4+k)]=y*32+j<n && x*4+k<n/8 ? from[std::size_t(y*32+j)*std::size_t(n/8)+std::size_t(x*4+k)] : 0;
                const bool none=std::all_of(one.begin(),one.end(),[](auto v) { return v==0; }), full=std::all_of(one.begin(),one.end(),[](auto v) { return v==255; }); if (none || full) { where_.push_back(full); continue; }
                where_.push_back(std::uint16_t(bits_.size()/kSquare+2)); bits_.insert(bits_.end(),one.begin(),one.end()); } }
        bits_.shrink_to_fit(); where_.shrink_to_fit(); }
    static std::size_t bytes(int side) { return std::size_t(side)*std::size_t(side)/8*9; }
    int side() const { return side_; }
    /// As one row after the other, for a parcel: not of a mask that came in one.
    const std::vector<std::uint8_t>& bits() const { return bits_; }
    std::size_t held() const { return bits_.capacity()+where_.capacity()*2; }
    bool taken(Vec direction) const { return is(direction,Taken); }
    bool is(Vec direction, What what) const {
        const double la=std::atan2(direction.y,std::hypot(direction.x,direction.z)), lo=std::atan2(-direction.z,direction.x); const int side=what==Taken ? side_ : 2*side_;
        const int i=int(std::floor(((lo/planet::kPi+1)*.5*n_-x_)*side)), j=int(std::floor(((1-std::asinh(std::tan(la))/planet::kPi)*.5*n_-y_)*side));
        if (i<0 || j<0 || i>=side || j>=side) return false;
        if (packed_) { const auto n=where_[start_[what]+std::size_t(j/32)*std::size_t((side+31)/32)+std::size_t(i/32)]; return n<2 ? n==1 : bits_[std::size_t(n-2)*kSquare+std::size_t(j%32*4+i%32/8)]>>(i&7)&1; }
        return (bits_[start(what)+((std::size_t(j)*std::size_t(side)+std::size_t(i))>>3)]>>(i&7)&1);
    }
private:
    static constexpr std::size_t kSquare=128;
    std::size_t start(What what) const { const auto inner=std::size_t(side_)*std::size_t(side_)/8; return what==Taken ? 0 : what==Hard ? inner : inner*5; }
    void paint(double ax, double ay, double bx, double by, double cx, double cy) { paint(ax,ay,bx,by,cx,cy,side_,0,0); }
    /// more: a point counts so many steps outside of the triangle as well.
    void paint(double ax, double ay, double bx, double by, double cx, double cy, int side, std::size_t from, double more) {
        const int x0=std::max(0,int(std::min({ax,bx,cx})-.5-more)), x1=std::min(side-1,int(std::max({ax,bx,cx})+.5+more)), y0=std::max(0,int(std::min({ay,by,cy})-.5-more)), y1=std::min(side-1,int(std::max({ay,by,cy})+.5+more)); const double la=more>0 ? more*std::hypot(bx-ax,by-ay) : 0, lb=more>0 ? more*std::hypot(cx-bx,cy-by) : 0, lc=more>0 ? more*std::hypot(ax-cx,ay-cy) : 0;
        const double area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax), loose=la+lb+lc+1e-6*(1+std::fabs(area));      // the three sides of a point add up to it: turned the other way none can hold
        // Row by row: where each side cuts it, a point to spare, and the points at both ends asked one by one. Point by point it was a third of the streets.
        const struct { double ax, ay, dx, dy, spare; } sides[3]={{ax,ay,bx-ax,by-ay,la},{bx,by,cx-bx,cy-by,lb},{cx,cy,ax-cx,ay-cy,lc}};
        for (int j=y0;j<=y1;++j) for (const double turn:{1.,-1.}) {
            if (area*turn<-loose) continue;
            const double y=j+.5; double lo=x0, hi=x1; bool none=false;
            for (const auto& s:sides) {      // turn*(dx*(y-ay)-dy*(x-ax))>=-spare
                const double k=turn*s.dy, m=turn*s.dx*(y-s.ay)+s.spare; if (std::fabs(k)<1e-9) { if (m<-1e-3) none=true; continue; }
                const double x=s.ax+m/k-.5; if (k>0) hi=std::min(hi,x+1); else lo=std::max(lo,x-1);
            }
            if (none || lo>hi) continue;
            const auto in=[&](int i) { const double x=i+.5; for (const auto& s:sides) { const double v=s.dx*(y-s.ay)-s.dy*(x-s.ax); if (turn>0 ? v<-s.spare : v>s.spare) return false; } return true; };
            int a=int(std::ceil(lo)), b=int(std::floor(hi)); while (a<=b && !in(a)) ++a; while (b>a && !in(b)) --b; if (a>b) continue;
            auto* row=bits_.data()+from; std::size_t p=std::size_t(j)*std::size_t(side)+std::size_t(a), e=std::size_t(j)*std::size_t(side)+std::size_t(b)+1;
            for (;p<e && p&7;++p) row[p>>3]|=std::uint8_t(1<<(p&7)); for (;p+8<=e;p+=8) row[p>>3]=255; for (;p<e;++p) row[p>>3]|=std::uint8_t(1<<(p&7));
        }
    }
    double x_=0, y_=0, n_=1; int side_=0; bool packed_=false; std::vector<std::uint8_t> bits_; std::vector<std::uint16_t> where_; std::size_t start_[3]{};
};

inline std::vector<std::uint8_t> parcel(const Cell& c, const Flat& f, const std::vector<RailLine>& lines={}, const std::vector<Tree>& trees={}, const Mask& mask={}, const std::vector<Flow>& flow={}, Vec centre={}) {
    Parcel h; h.kind=2; h.lanes=std::uint32_t(flow.size()); h.centre[0]=centre.x; h.centre[1]=centre.y; h.centre[2]=centre.z; h.reach=float(c.metres*.75); h.z=std::uint32_t(c.z); h.x=c.x; h.y=c.y; h.points=std::uint32_t(f.points.size()); h.index=std::uint32_t(f.index.size()); h.lights=std::uint32_t(f.lights.size()); const auto rails=packed(lines); h.rails=std::uint32_t(rails.size()); h.metres=float(c.metres); std::copy(f.first,f.first+Flat::Layers+1,h.first);
    const std::size_t a=f.points.size()*sizeof(FlatVertex), b=f.index.size()*4, d=f.lights.size()*sizeof(LightVertex); std::vector<std::uint8_t> o(sizeof h+a+b+d); std::memcpy(o.data(),&h,sizeof h);
    if (a) std::memcpy(o.data()+sizeof h,f.points.data(),a);
    if (b) std::memcpy(o.data()+sizeof h+a,f.index.data(),b);
    if (d) std::memcpy(o.data()+sizeof h+a+b,f.lights.data(),d);
    o.insert(o.end(),rails.begin(),rails.end());
    const auto put=[&](const void* p, std::size_t n) { o.resize(o.size()+n); if (n) std::memcpy(o.data()+o.size()-n,p,n); };
    put(trees.data(),trees.size()*sizeof(Tree)); put(mask.bits().data(),mask.bits().size()); put(flow.data(),flow.size()*sizeof(Flow));
    const auto t=std::uint32_t(trees.size()), m=std::uint32_t(mask.side()); std::memcpy(o.data()+offsetof(Parcel,trees),&t,4); std::memcpy(o.data()+offsetof(Parcel,mask),&m,4); return o;
}
/// Everything of a cell but its houses, as the viewer takes it; height as in mesh(). water: the level of the sea or the lake at a place, -infinity where there is
/// none; no tree stands in it, whatever the map calls the ground there: its coast and the heights are not of one hand.
inline std::vector<std::uint8_t> streets(const Cell& c, double radius, const std::function<double(Vec)>& height, const std::function<double(Vec)>& water={}) {
    const Flat f=flat(c); std::vector<Tree> trees; trees.reserve(c.wood.size()); for (const auto& t:c.wood) { const Vec d=c.direction(t.at.x,t.at.y); const double h=height(d); if (water && h<water(d)+planet::kAshore) continue; trees.push_back({d*(radius+h-.05),t.a,t.age,t.kind,std::uint32_t(std::clamp(t.at.y*4/kUnit,0,3)*4+std::clamp(t.at.x*4/kUnit,0,3))}); }
    return parcel(c,f,tracks(c,radius,height),trees,Mask(c,f),flows(c,radius,height),middle(c,radius));
}

} // namespace genesis::town

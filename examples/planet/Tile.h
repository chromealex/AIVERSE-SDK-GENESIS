#pragma once
// Tiles of a planet's surface, shared by whoever computes the ground (examples/planet) and whoever draws it (examples/world).
// No renderer here. Metres and doubles; body axes: +Y is the north pole, +X longitude 0, longitude grows towards -Z.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <vector>

namespace genesis::planet {

struct Vec {
    double x=0, y=0, z=0;
    friend Vec operator+(Vec a, Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
    friend Vec operator-(Vec a, Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
    friend Vec operator*(Vec a, double k) { return {a.x*k,a.y*k,a.z*k}; }
};
inline double dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline double length(Vec a) { return std::sqrt(dot(a,a)); }
inline Vec normalize(Vec a) { return a*(1/length(a)); }
inline Vec cross(Vec a, Vec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }

inline constexpr double kPi=3.14159265358979323846;

/// Unit direction of a place; degrees, east positive.
inline Vec direction(double lat, double lon) {
    lat*=kPi/180; lon*=kPi/180;
    return {std::cos(lat)*std::cos(lon),std::sin(lat),-std::cos(lat)*std::sin(lon)};
}
inline double latitude(Vec d) { return std::atan2(d.y,std::hypot(d.x,d.z))*180/kPi; }
inline double longitude(Vec d) { return std::atan2(-d.z,d.x)*180/kPi; }

/// Axes of a cube face; across x along = out.
struct Face { Vec out, across, along; };
inline constexpr Face kFaces[6]={
    {{ 1,0,0},{0,0,-1},{0,1,0}}, {{-1,0,0},{0,0,1},{0,1,0}},
    {{0, 1,0},{1,0,0},{0,0,-1}}, {{0,-1,0},{1,0,0},{0,0,1}},
    {{0,0, 1},{1,0,0},{0,1,0}}, {{0,0,-1},{-1,0,0},{0,1,0}}};

/// A place on a face, a and b in -1..1 (equal angles, so tiles keep nearly equal size). Works a little past the edge too.
inline Vec onFace(int face, double a, double b) {
    const Face& f=kFaces[face];
    return normalize(f.out+f.across*std::tan(a*kPi/4)+f.along*std::tan(b*kPi/4));
}
inline int faceOf(Vec d, double& a, double& b) {
    const double x=std::fabs(d.x), y=std::fabs(d.y), z=std::fabs(d.z);
    const int face=x>=y && x>=z ? (d.x>0 ? 0 : 1) : y>=z ? (d.y>0 ? 2 : 3) : (d.z>0 ? 4 : 5);
    const Face& f=kFaces[face];
    const double k=dot(d,f.out);
    a=std::atan(dot(d,f.across)/k)*4/kPi; b=std::atan(dot(d,f.along)/k)*4/kPi;
    return face;
}

/// One of 4^level squares of a face. Its points are i/n, j/n of the side, so every second point is a point of the parent.
struct Tile {
    int face=0, level=0;
    std::int32_t x=0, y=0;
    Vec at(double i, double j) const {      // 0..1 along the sides
        const double s=std::ldexp(2.0,-level);
        return onFace(face,-1+(x+i)*s,-1+(y+j)*s);
    }
    double side(double radius) const { return radius*kPi/2*std::ldexp(1.0,-level); }     // metres, about
    bool operator==(const Tile&) const = default;
};

/// What lies at a point, shares 0..255. What is left of 255 after sand, soil, rock and snow is bare regolith.
/// `ice`: above the sea clean ice without snow, below it floating ice too small for this mesh. `trees`: density of the forest.
/// `color` is the mean colour of it all, snow and plants included: square root of the linear reflectance.
/// `lava`: how much of that rock is the skin of a flow, as it set: ropes, blocks, glass, pillows under water (Macro.h).
/// `lake`: above 127 the height is that of fresh water, a lake or a river over its bed (Vistas.h); the edge of the water runs where it would be 127.5 between two points.
/// `open`: share of the sky seen from there, less in the cracks between slabs. `seen`: how much of the colour is a satellite's, crowns and all.
struct Cover { std::uint8_t sand=0, soil=0, rock=0, snow=0, grass=0, trees=0, wet=0, ice=0; std::uint8_t color[3]{}, open=255, lava=0, seen=0, lake=0; std::uint8_t clear=0, silt=0;       // clear: no loose stone lies there; silt: in the water over it, that of rivers and creeks at the level of the sea
    // Of running water (Rivers.h). `shoal`: under water how clearly the bed is seen, 1..255 (0: not at all, or nobody knows), and `color` is then that of the bed; on land
    // how often the river washes the place, so that nothing roots there. `flow`: the way the water runs, east and north, 128 is still. `froth`: where it breaks.
    std::uint8_t shoal=0, flow[2]{128,128}, froth=0;
    std::uint8_t stone[3]{};      // the colour without the plants, for the stones that lie there; black: `color` is it
    std::uint8_t murk=0;          // of fresh water: how thick with silt it is here (Turbid.h), 0 clear .. 255
    float deep=-1e9f; };      // metres of a river or a lake over its bed; on its banks, below 0, how far the ground stands over the water; -1e9: far from any whose bed is known

/// A coloured map as a JPEG keeps it: the tone of every pixel, the hue of every two by two. Half of the bytes, and nothing is lost that
/// the file had. Even sides.
struct Tones {
    int width=0, height=0;
    std::vector<std::uint8_t> tone, hue;    // hue: Cb and Cr in turns
    bool whole() const { return width>1 && height>1 && !(width&1) && !(height&1) && tone.size()==std::size_t(width)*std::size_t(height) && hue.size()==tone.size()/2; }
    /// 0..255 each.
    Vec at(int x, int y) const {
        const auto w=std::size_t(width), k=(std::size_t(y/2)*(w/2)+std::size_t(x/2))*2;
        const double t=tone[std::size_t(y)*w+std::size_t(x)], b=hue[k]-128., r=hue[k+1]-128.; const auto in=[](double v) { return v<0 ? 0 : v>255 ? 255 : v; };
        return {in(t+1.402*r),in(t-.344136*b-.714136*r),in(t+1.772*b)};
    }
};

/// Files of genesis_globe as the page unpacks them. Pictures are equirectangular, row 0 at the north pole, column 0 at 180 W.
/// `rgb`: the same without alpha, given away: a map of 4096 x 2048 is not copied on the way. `tones`: so too, for color only.
struct Picture { int width=0, height=0; const std::uint8_t* rgba=nullptr; std::vector<std::uint8_t> rgb{}; Tones tones{}; };
struct Maps {
    std::string_view globe;                 // globe.json, whole
    int width=0, height=0;                  // of `relief`
    const std::uint8_t* relief=nullptr;     // height.bin after inflate, 2*width*height bytes, still row differences
    Picture life, ground, clouds, color;    // color may be absent
};

struct Wood;
/// What decides which trees grow at a place.
struct Climate {
    double warmC=15;            // of the warm half of the year, at the ground's own height
    double trees=1;             // share of the land under trees for tens of kilometres round it; small in savannas and steppes
    double broad=-1;            // share of broad leaves where a satellite has told them from needles; below 0: nobody has
    double yearC=std::numeric_limits<double>::quiet_NaN();       // what the plants of a herbarium go by: the mean of the year, lower where a frost comes that hot lands never know; NaN: not known
    double coldC=std::numeric_limits<double>::quiet_NaN();       // of the coldest month
};

/// How much of a place is a bog or a swamp, 0..1, and whether it is a warm one, 0..1 (Marsh.h).
struct Mire { double share=0, warm=0; };

/// Trees keep so many metres above the water: a wave runs up the land.
constexpr double kAshore=.3;

/// The ground of one body. fill() is called from several workers at once, each with its own Surface.
class Surface {
public:
    virtual ~Surface()=default;
    virtual double radius() const=0;
    /// Height above the radius at a direction for a mesh of `step` metres: camera height, places of things.
    virtual double height(Vec direction, double step) const=0;
    /// The same at eight unit directions at once, for the price of one where the ground is worked out in lanes.
    virtual void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const { for (std::size_t i=0;i<8;++i) h[i]=height(d[i],step); }
    /// Mean temperature of the year at a direction, degrees Celsius; rocks do not know theirs.
    virtual double warmth(Vec) const { return 0; }
    /// Level of the sea above the radius; -infinity where there is none.
    virtual double sea() const=0;
    /// How far the bare rock around a direction lies in beds that are seen in a wall, 0..1. The same over whole countries: where it passes a half the drawing changes.
    virtual double ledged(Vec direction) const { return under() ? under()->ledged(direction) : 0; }
    /// Level of the sea or the lake at a direction, above the radius; -infinity on land where none can stand, as behind a dam.
    virtual double water(Vec direction, double step) const { return under() ? under()->water(direction,step) : sea(); }
    /// (n+3)^2 points, i and j from -1 to n+1, row by row. The same point of two tiles of one level gives the same bits.
    virtual void fill(const Tile&, int n, double* height, Cover* cover) const=0;
    /// A body that hangs over itself, met by one line from its middle more than once (the neck of comet 67P). The places on the unit ball that
    /// tiles cover are then not directions from its middle but the skin of the body laid out on a ball, and tile.at()*(radius+height) is not a
    /// point of it: lay() and spots() tell the points. height() still answers along a line from the middle, the outermost ground there;
    /// fill() gives how far a point lies from the middle.
    virtual bool folded() const { return false; }
    /// As fill(): the points themselves, from the middle of the body, and the uprights of its large shape there, without relief.
    virtual void lay(const Tile&, int /*n*/, Vec* /*points*/, Vec* /*ups*/, Cover*) const {}
    /// The same at eight places of the ball.
    virtual void spots(const std::array<Vec,8>& /*places*/, double /*step*/, std::array<Vec,8>& /*points*/, std::array<Vec,8>& /*ups*/) const {}
    /// The ground this one is laid over (Volcanoes, Seabed, Drifts, Tracks); null for a ground of its own. What it does not change it takes from there.
    virtual const Surface* under() const { return nullptr; }
    /// Broken into slabs: its loose stones are flat pieces of them, and the ground has the small ones itself (Slabs.h).
    virtual bool slabby() const { return under() && under()->slabby(); }
    /// Share of the ground, 0..1, that lies under a sea of sand too deep for any stone to show; false: there is no such sea.
    virtual bool drowned(const Vec* d, int n, double* share) const { return under() && under()->drowned(d,n,share); }
    /// Share of the ground under loose stones at n directions, 0..1; false where nothing tells swarms of them from bare ground (Drifts.h).
    virtual bool litter(const Vec* d, int n, double* share) const { return under() && under()->litter(d,n,share); }
    /// The air is thick enough to carry sand and dust: stones differ from the dust round them.
    /// Loose stones here are rounded, ground by a stream, and none has a larger radius than this, metres; 0: broken rock of any size.
    virtual double cobbles() const { return under() ? under()->cobbles() : 0; }
    /// Boulders with a radius from `least` up to `most` that the ground itself has put on a tile, as those in the bed of a river (Vistas.h).
    struct Boulder { Vec dir; double radius=0, foot=0; std::uint32_t seed=0; bool clod=false; };       // foot: height of the ground under it; clod: a lump of the soil itself
    virtual void boulders(const Tile& t, double least, double most, std::vector<Boulder>& out) const { if (under()) under()->boulders(t,least,most,out); }
    /// People keep this place clear: no loose stone of radius r lies here (Verdure.h).
    virtual bool swept(Vec d, double r) const { return under() && under()->swept(d,r); }
    /// Whether a place lies in a bog or a swamp.
    virtual Mire mire(Vec d) const { return under() ? under()->mire(d) : Mire{}; }
    /// Metres of water that the trees of a place stand in; 0: they keep to the dry (Marsh.h).
    virtual double wade(Vec d) const { return under() ? under()->wade(d) : 0; }
    virtual bool windy() const { return under() && under()->windy(); }
    /// Something heavy stood here: 1 on the floor of its print, 0 beside it. What lies there is pressed into the ground (Tracks.h).
    /// around: metres; then more than 0 if any print is as near as that.
    virtual double trodden(Vec d, double around=0) const { return under() ? under()->trodden(d,around) : 0; }
    /// The land before the first grasses: ferns and horsetails stand on it.
    virtual bool ferns() const { return under() && under()->ferns(); }
    /// How far grass may dry out, 1 as on the Earth, little on a world where the rain does not end.
    virtual double parched() const { return under() ? under()->parched() : 1; }
    virtual Climate climate(Vec direction) const { return under() ? under()->climate(direction) : Climate{}; }
    /// The trees of the planet, Wood.h; null where none grow.
    virtual const Wood* wood() const { return under() ? under()->wood() : nullptr; }
};
/// The maps may go away after the call.
std::unique_ptr<Surface> open(Maps);

/// Files of a small body, examples/solar/<body>. The mesh may go away after the call.
struct Shape {
    std::string_view body;                  // its entry of bodies.json, whole
    const std::uint8_t* mesh=nullptr;       // shape.bin; null: worked out from `view.axes` (Moonlet.h)
    std::size_t size=0;
    Picture color;                          // color.jpg, may be absent
};
/// The ground of a body that is not round: Rock.h. Null when the mesh is broken.
std::unique_ptr<Surface> openRock(Shape);

} // namespace genesis::planet

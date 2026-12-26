#pragma once
// How a people builds: from the land it lives on, its own bodies and its own taste to walls, roofs, doors and colours (docs/folk-houses.md). No renderer.
//
//   style(land, folk, material, era)    everything AbodeForm.h asks: the same land and folk always give the same answer
//   Plot, Way, Fence, District, Town    a settlement as src/Nation.h tells it: metres on the plane of the town, x east, y north; the year of building and of leaving
//   fill(town, district, year)          the common houses of a large town, which nobody lists: they come with the density and never move (AbodeCity.h)
//
// What the land decides: rain and snow make a roof steep and its eaves wide, drought makes it flat; cold makes walls thick and windows small, wet heat lifts the floor
// on posts; wind presses a house low; a heavy planet makes walls thick at the foot, spans short and storeys few. The size of doors, steps and storeys is that of the
// bodies. What the seed of the people decides: the shape of its plans and openings, the bend of its roofs, its paints and what stands on a ridge. These stay from the
// first hut to the last tower, so a town is known by them in every age.
#include "../../src/Raised.h"
#include "../../src/Fabric.h"
#include "../../src/LampWays.h"
#include "../../src/BorneWays.h"
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace genesis::world::abode {

namespace lamps=aiverse::genesis::lamps; namespace borne=aiverse::genesis::borne;
enum class Era : std::uint8_t { Camp, Farm, Metal, Machine, Electric, Rocket, Orbit, Moon, Ships };
enum class Material : std::uint8_t { Hide, Wood, Clay, Stone, Ice, Metal };
enum class Kind : std::uint8_t { Hearth, Home, Store, Field, Pen, Well, Workshop, Smithy, Hall, Market, Mill, Factory, Power, Mast, Pad, Yard, Dock, Shrine, Tower, Count };

using Rgb=std::array<double,3>;       // share of light given back, linear
struct Land {
    double gravity=1, warm=17, cold=1;              // of the Earth's; degrees C of the warm and the cold half of the year
    double rain=800, wind=5;                        // mm a year; m/s
    double wood=.6, stone=.5, clay=.5;              // how much of it lies at hand, 0..1
    Rgb soil{.20,.14,.09}, rock{.24,.23,.21}, leaf{.05,.09,.03}, bark{.13,.09,.06};
    aiverse::genesis::fabric::Place place; aiverse::genesis::fabric::Hands can[10]; bool known=false;      // can: what they can make in every age. known: `place` tells what lies there, and houses are built of that (AbodeFabric.h)
};
/// What src/Facade.h has come to for a people at its place, laid out as the shaders read it (AbodeFacade.h fills it, AbodesLook.inc names every number). coat: colours a wall may have, and their shares; work: hours for a m2 of each.
struct Front { bool known=false; std::uint32_t seed=1; int coats=0; float f[21][4]{{.4f,.36f,.4f,2.f},{.2f,.2f,.2f,2.4f},{.6f,.9f,0,2.f},{0,0,0,.1f},{1,.96f,.9f,.7f},{1,.96f,.9f,1},{1,.96f,.9f,1},{0,0,1,.3f},{0,1,.4f,3},{1,.1f,0,1},{.4f,.45f,.04f,1.3f},{0,-1,0,3.24f},{1,130,1,0},{1.67f,1.62f,1.52f,1.32f},{1.64f,1.58f,1.46f,1.28f},{1.57f,1.48f,1.31f,1.02f},{1.24f,1,1,1},{1,.83f,.7f,.4f},{12,14,19,.5f},{80,6,13,.9f},{14,2.5f,2,211}}; float coat[8][4]{}; float work[8]{}; };
struct Folk { double tall=1.7, wide=.5; unsigned seed=1; bool fire=true; int way=-1; Front face; };       // way: a Manner told by the history of the people; -1: from the land
/// The kind of growth that goes on from the first hut to a city (AbodeKinds.h).
enum class Manner : std::uint8_t { Mound, Grown, Needle, Frozen, Carved, Reef, Canopy, Built, Hive };      // Built: piece on piece, as on Earth (AbodeStreets.h); Hive: AbodeHive.h
inline constexpr double kCellM3=2.6e6;      // m3 of comb in the low town of one cell of a hive, the least of it that is drawn (AbodeHive.h, kind 4)
inline Manner manner(const Land& l, const Folk& f) { return f.way>=0 ? Manner(f.way) : l.gravity<.45 ? Manner::Needle : l.warm+l.cold<-4 ? Manner::Frozen : l.gravity>1.5 ? Manner::Carved : l.rain>1600 ? l.wood>.7 ? Manner::Canopy : Manner::Reef : !f.fire || (l.rain>1000 && l.warm>20) ? Manner::Grown : Manner::Mound; }

enum class Plan : std::uint8_t { Box, Round, Six, Eight };
enum class Arch : std::uint8_t { Square, Round, Pointed, Narrow, Wide, Hexagon };      // Narrow: closer at the top; Wide: round, wider than its foot
enum class Wall : std::uint8_t { Skin, Brush, Log, Plank, Frame, Mud, Cob, Rubble, Ashlar, Snow, Brick, Concrete, Glass };
enum class Roof : std::uint8_t { None, Gable, Hip, Cone, Dome, Flat };
enum class Cover : std::uint8_t { Skin, Thatch, Turf, Shake, Tile, Slab, Mud, Snow, Sheet, Glass };

struct Style {
    Plan plan=Plan::Box; Arch arch=Arch::Square; Wall wall=Wall::Log; Roof roof=Roof::Gable; Cover cover=Cover::Thatch;
    double unit=1;                                   // the body against 1.7 m: everything a hand or a foot meets goes by it
    double storey=2.6, door=2, doorWide=.9, window=.7;      // metres
    double pitch=1, bend=0, eave=.4;                 // rise of a roof over its run; -1 hollow .. 1 bulging; metres it stands out
    double lift=.25, lean=.02, thick=.3;             // of the floor over the ground; of the wall, metres in a metre; of the wall
    int storeys=1; double span=7;                    // the most a house has; metres a beam can reach
    Rgb walls{}, roofs{}, timber{}, foot{}, paint{}, second{};      // main paint and the other
    int finial=0, band=0;                            // what stands on the ridge, the pattern under the eaves
    double snow=0;                                   // how much lies on roofs in the cold half
    bool stilts=false, row=false; Era era=Era::Farm; unsigned seed=1;      // row: neighbours stand against both its sides
    aiverse::genesis::fabric::Fabric fabric; bool known=false;      // what it is all made of, once AbodeFabric.h has looked
};

/// 0..1 from two numbers, the same everywhere.
inline double chance(std::uint64_t a, std::uint64_t b=0) { std::uint64_t h=(a+0x9E3779B97F4A7C15ull)^(b*0xC2B2AE3D27D4EB4Full); h^=h>>30; h*=0xBF58476D1CE4E5B9ull; h^=h>>27; h*=0x94D049BB133111EBull; h^=h>>31; return double(h>>11)/9007199254740992.; }
inline Rgb mix(Rgb a, Rgb b, double t) { return {a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t}; }
inline Rgb times(Rgb a, double k) { return {std::min(a[0]*k,.95),std::min(a[1]*k,.95),std::min(a[2]*k,.95)}; }
/// The colour of one wall out of those the people came to; an old house keeps what was cheap in its day.
inline Rgb coated(const Front& q, double young, int use, double dice, Rgb other) { if (!q.known || !q.coats) return other; const auto part=[&](int i) { return q.coat[i][3]/(1+(1-young)*q.work[i]*.5)*(.75+.5*chance(q.seed*131ull+unsigned(use)+11,unsigned(i))); }; double sum=0; for (int i=0;i<q.coats;++i) sum+=part(i); dice*=sum; int k=0; while (k+1<q.coats && (dice-=part(k))>0) ++k; const double worn=.78+.22*young; return {q.coat[k][0]*worn,q.coat[k][1]*worn,q.coat[k][2]*worn}; }

inline Style style(const Land& l, const Folk& f, Material m, Era era) {
    Style s; const auto q=[&](unsigned i) { return chance(f.seed,i); }; const auto ramp=[](double a, double b, double x) { return std::clamp((x-a)/(b-a),0.,1.); };
    s.seed=f.seed; s.era=era; s.unit=f.tall/1.7; const double wet=ramp(350,1100,l.rain), cold=ramp(6,-12,l.cold), hot=ramp(20,30,l.warm), heavy=std::max(l.gravity,.2);
    // Taste: kept through all ages.
    s.arch=Arch(int(q(1)*6)); s.bend=q(2)<.4 ? 0 : (q(2)-.7)*2.6; s.finial=int(q(3)*5); s.band=int(q(4)*4); s.plan=q(5)<.52 ? Plan::Box : q(5)<.72 ? Plan::Round : q(5)<.87 ? Plan::Eight : Plan::Six;
    static constexpr Rgb paints[]={{.42,.085,.045},{.60,.36,.08},{.055,.16,.36},{.05,.26,.22},{.72,.70,.62},{.045,.042,.04},{.36,.07,.16},{.16,.27,.07}}; const int a=int(q(6)*8), b=(a+1+int(q(7)*7))%8; s.paint=paints[a]; s.second=paints[b];
    // Bodies and weight.
    s.storey=1.52*f.tall+.1; s.door=1.16*f.tall; s.doorWide=std::max(.52*f.tall,f.wide*1.7); s.span=std::clamp(7.5*std::pow(heavy,-.6),3.5,14.); s.lean=.012+.05*std::max(heavy-.8,0.); s.thick=.28*s.unit*(1+.6*cold)*std::sqrt(heavy);
    s.window=s.unit*(.78-.38*cold-.18*hot*(1-wet)); s.snow=cold*ramp(100,500,l.rain);
    // Weather.
    s.pitch=std::clamp(.32+.75*wet+.45*s.snow+.25*(q(8)-.5)-.25*ramp(8,16,l.wind),.18,1.5); s.eave=s.unit*(.22+.65*wet*(.5+.5*hot)); s.lift=s.unit*(.12+.2*wet+.35*s.snow);
    const Rgb straw=mix({.33,.25,.13},times(l.leaf,2),.18), grey=mix(l.bark,{.22,.21,.20},.45), earth=mix(l.soil,{.42,.31,.20},.45); s.timber=l.bark; s.foot=times(l.rock,1.05);
    const bool flat=wet<.22 && s.snow<.2; const int size=int(m);
    if (era==Era::Camp || m==Material::Hide) {
        if (m==Material::Ice) { s.wall=Wall::Snow; s.cover=Cover::Snow; s.roof=Roof::Dome; s.plan=Plan::Round; s.walls=s.roofs={.74,.79,.85}; }
        else if (m==Material::Hide || (l.wood<.3 && size!=int(Material::Clay))) { s.wall=Wall::Skin; s.cover=Cover::Skin; s.roof=Roof::Cone; if (s.plan==Plan::Box) s.plan=q(9)<.5 ? Plan::Eight : Plan::Round; s.walls=s.roofs={.40,.31,.21}; s.pitch=std::clamp(1.2+.6*q(10)-.4*ramp(6,14,l.wind),.6,1.9); }
        else { s.wall=Wall::Brush; s.cover=wet>.5 ? Cover::Thatch : Cover::Skin; s.roof=q(9)<.5 ? Roof::Dome : Roof::Cone; s.plan=Plan::Round; s.walls=grey; s.roofs=s.cover==Cover::Skin ? Rgb{.36,.27,.18} : straw; s.pitch=1.1; }
        s.lift=0; s.storeys=1; s.eave*=.4; return s;
    }
    s.stilts=hot>.35 && wet>.75 && (m==Material::Wood || m==Material::Clay); if (s.stilts) s.lift=s.unit*(1.1+.9*q(11));
    switch (m) {
        case Material::Ice: s.wall=Wall::Snow; s.cover=Cover::Snow; s.roof=Roof::Dome; s.plan=Plan::Round; s.walls=s.roofs={.74,.79,.85}; s.storeys=1; break;
        case Material::Clay: if (flat) { s.wall=Wall::Mud; s.cover=Cover::Mud; s.roof=q(12)<.7 ? Roof::Flat : Roof::Dome; if (s.roof==Roof::Dome) s.pitch=.95; s.storeys=era>=Era::Metal ? 3 : 2; } else { s.wall=Wall::Cob; s.cover=era>=Era::Metal ? Cover::Tile : Cover::Thatch; s.roof=s.plan==Plan::Box ? (q(12)<.5 ? Roof::Hip : Roof::Gable) : Roof::Cone; s.storeys=era>=Era::Metal ? 2 : 1; } s.walls=q(13)<.45 ? mix(earth,{.70,.66,.57},.75) : earth; break;
        case Material::Stone: s.wall=era>=Era::Metal ? Wall::Ashlar : Wall::Rubble; s.walls=times(l.rock,1.25); if (l.wood<.25) { s.roof=flat ? Roof::Flat : Roof::Dome; s.cover=flat ? Cover::Mud : Cover::Slab; s.pitch=1.1; } else { s.roof=s.plan==Plan::Box ? Roof::Gable : Roof::Cone; s.cover=s.snow>.5 ? Cover::Turf : era>=Era::Metal ? Cover::Slab : Cover::Thatch; } s.storeys=era>=Era::Metal ? 3 : 1; break;
        case Material::Metal: s.wall=Wall::Brick; s.cover=Cover::Sheet; s.roof=Roof::Gable; s.plan=Plan::Box; s.walls=mix(l.soil,{.36,.13,.075},.7); s.storeys=4; break;
        default: s.wall=cold>.3 ? Wall::Log : l.clay>.45 && wet>.3 && !s.stilts ? Wall::Frame : Wall::Plank; if (s.wall==Wall::Log && s.plan==Plan::Round) s.plan=Plan::Eight; if (s.wall==Wall::Frame && s.plan!=Plan::Box) s.plan=Plan::Box;
            s.walls=s.wall==Wall::Frame ? mix(earth,{.70,.66,.57},.8) : s.wall==Wall::Log ? times(l.bark,1.15) : times(grey,1.25); s.cover=s.snow>.6 ? Cover::Turf : era>=Era::Metal ? Cover::Shake : wet>.5 && s.snow<.4 ? Cover::Thatch : Cover::Shake; s.roof=s.plan==Plan::Box ? (q(12)<.62 ? Roof::Gable : Roof::Hip) : Roof::Cone; s.storeys=era>=Era::Metal ? 2 : 1; break;
    }
    if (era>=Era::Machine && m!=Material::Ice) { if (s.wall==Wall::Cob || s.wall==Wall::Mud || s.wall==Wall::Log || s.wall==Wall::Plank) { s.wall=Wall::Brick; s.walls=mix(l.soil,{.36,.13,.075},.65); } if (s.cover==Cover::Thatch || s.cover==Cover::Turf || s.cover==Cover::Shake) s.cover=l.clay>.4 ? Cover::Tile : Cover::Sheet; if (s.roof!=Roof::Flat) s.pitch=std::min(s.pitch,.85); s.stilts=false; s.lift=.3*s.unit; s.storeys=4; }
    if (era>=Era::Electric) { s.wall=Wall::Concrete; s.walls=mix(times(l.rock,1.5),{.55,.53,.49},.5); s.window*=1.35; s.storeys=9; }
    if (era>=Era::Rocket) s.storeys=26;
    switch (s.cover) { case Cover::Thatch: s.roofs=straw; if (s.pitch<.75) s.pitch=.75; break; case Cover::Turf: s.roofs=mix(l.leaf,l.soil,.3); s.pitch=std::min(s.pitch,.62); break; case Cover::Shake: s.roofs=times(grey,.95); break; case Cover::Tile: s.roofs=q(14)<.6 ? mix(l.soil,{.40,.14,.07},.7) : times(s.paint,.8); break; case Cover::Slab: s.roofs=times(l.rock,.75); break; case Cover::Sheet: s.roofs=q(14)<.5 ? Rgb{.30,.31,.31} : mix(s.paint,{.30,.30,.30},.4); break; case Cover::Mud: s.roofs=times(earth,.95); break; default: break; }
    s.storeys=std::max(1,int(std::lround(s.storeys/std::max(std::pow(heavy,.9),.4)))); if (l.gravity<.7) s.storey*=1.12; if (s.wall==Wall::Snow) s.storeys=1;
    return s;
}

// ----- a settlement ----------------------------------------------------------------------------------------------------------------------------------------------
struct Plot { std::uint64_t id=0; Kind kind=Kind::Home; double x=0, y=0, heading=0, width=6, depth=5; int storeys=1; double built=-1e9, gone=1e9, progress=1, wealth=.4; unsigned seed=0; int material=-1, era=-1, beds=0, jobs=0, node=0; double sunk=0; };      // wealth: of a field what it bears of a full harvest; sunk: a court cut so many metres into the ground, `width` across (AbodeSunken.h); below 0: the way down of a family whose rooms open to the court of its kin. material, era: of the building, -1 those of the town; heading: radians against the clock from the east, where the door looks; width: along the front
struct Way { std::vector<std::array<double,2>> line; double width=2; int grade=0; bool bridge=false; double built=-1e9, gone=1e9; };       // 0 a path, 1 earth, 2 paved, 3 a highway
struct Fence { std::vector<std::array<double,2>> line; double height=4; std::vector<std::array<double,2>> gates; double built=-1e9, gone=1e9; };
struct District { std::uint64_t id=0; std::uint32_t number=0; enum class Use : std::uint8_t { Homes, Craft, Works, Port, Middle } use=Use::Homes; double x=0, y=0, radius=65, density=.5, population=0, jobs=0, built=-1e9, gone=1e9; };      // number: its place in the net of AbodeCity.h
/// What a people came to by itself: one of Town::masses, metres to the east and north of the middle, its x turned against the clock from the east; from, to: years; wide: across its x against along it; wear: 0 new .. 1 as old as a house gets before it is built anew.
struct Work { double x=0, y=0, turn=0, from=-1e9, to=1e9; int mass=0; float scale=1, wide=1, wear=0, wealth=-1; std::uint64_t plot=0; };      // wealth: 0..1 of who lives there, below 0: nobody said; plot: of the plan whose place it took, 0: none
/// A tree of a settlement in a wood, where its people counted on it (src/Grove.h): metres across its foot, its height, the year it is felled. Its trunk grows thinner upwards as a cone.
struct Bole { double x=0, y=0, girth=.5, high=20, gone=1e18; double across(double z) const { return girth*std::max(.03,1-z/std::max(high,.1)); } };
/// How a house hangs that has nothing on the ground but posts: metres up of its floor and of the lowest thing that holds it, both 0 for one that stands.
struct Hung { double floor=0, grip=0; };
inline Hung hung(const mass::Mass& m, const mass::Raised* r) {
    if (!r || r->leaves.empty() || std::any_of(m.cells.begin(),m.cells.end(),[](const auto& c) { return c.stuff!=mass::kNothing; })) return {}; double low=1e9, grip=1e9; for (const auto& l:r->leaves) for (const auto& p:l.rim) low=std::min(low,double(p[2])); for (const auto& p:r->poles) grip=std::min({grip,double(p.a[2]),double(p.b[2])}); if (low<1.5) return {}; for (const auto& p:r->skin.p) if (p[2]<1.5) return {}; /* it stands on its own walls, and the sheets are ledges on them */ return {low,std::clamp(grip,0.,low)};
}
/// What a town lays on its walls (AbodeTaste.h, src/Taste.h): numbers of the motif and of that of the strip, metres of one repeat, how much of the wall it takes, metres it stands out, paints. cover 0: bare walls.
/// The edge of the roof of a house and its ways in, once its form is known: all that the ground and the rain round it ask for. out, up: by direction in the axes of the house, how far out and how high the edge is, 0 where water runs down the wall; run: metres from its middle to the edge, on the whole; doors: where, the way out, how high, the first `known` of them.
inline constexpr int kEaves=48;
struct Rim { std::array<float,kEaves> out{}, up{}; float run=0; struct Door { float x=0, y=0, outX=1, outY=0, high=0; }; std::array<Door,6> doors{}; std::int32_t known=0; };
struct Ornament { int motif=0, border=0, layers=1, colours=0, whole=0; float unit=.6f, cover=0, relief=0, gloss=0; std::array<std::array<float,3>,3> dye{}; };
inline constexpr std::uint64_t kSquare=1ull<<62;      // in Plot::id: the hearth on a square of a city that stands as Town::works (CityStreets.h); it is drawn beside them
struct Town { std::uint64_t id=0; planet::Vec up{0,1,0}; double radius=200, population=100, power=0; Material material=Material::Wood; Era era=Era::Farm; unsigned seed=1; std::uint64_t version=0; std::array<double,9> since{}; std::vector<Plot> plots; std::vector<Way> ways; std::vector<Fence> walls; std::vector<District> districts; double whole=0, hall=0; std::vector<mass::Mass> masses; std::vector<mass::Raised> raised; std::vector<Work> works; std::vector<Bole> trunks; std::vector<Hung> hangs; std::vector<Rim> rims; std::vector<std::uint8_t> away; std::vector<lamps::Light> lights; std::vector<borne::Burden> burdens; Ornament dress; };      // hangs: of each mass, where its cells went to a worker; away: for each mass, 0 its cells are here, 1 only its size is and the form comes from a worker (AbodeGrown.h), 2 the same and it goes into the ground      // works: with any of them nothing is built on the plots;      // whole: metres to which the one city over all the land is built round it, AbodeWhole.h; lights: on its ways, by year and crowd (AbodeLights.h); none: nobody reckoned any; burdens: what they carry by hand (BorneForm.h)      // hangs, rims: of each mass, where its cells and its skin went to a worker; away: for each mass, 0 its cells are here, 1 only its size is and the form comes from a worker (AbodeGrown.h), 2 the same and it goes into the ground      // works: with any of them nothing is built on the plots;      // whole: metres to which the one city over all the land is built round it, AbodeWhole.h
/// A whole city with squares of its own, and people who live by its doors.
inline bool lived(const Town& t) { return !t.works.empty() && std::any_of(t.plots.begin(),t.plots.end(),[](const Plot& p) { return p.id>>62==1; }); }
         // since: the years in which the ages of AbodePlan.h came; those to come lie far ahead
inline Hung hung(const Town& t, std::size_t mass) { return mass<t.hangs.size() ? t.hangs[mass] : mass<t.masses.size() ? hung(t.masses[mass],mass<t.raised.size() ? &t.raised[mass] : nullptr) : Hung{}; }
/// A house that is gone leaves nothing to see where another was put on its place since.
inline bool buried(const Town& t, std::size_t which, double year) {
    const auto& w=t.works[which]; if (year<w.to) return false; const auto wide=[&](const Work& q) { if (q.mass<0 || std::size_t(q.mass)>=t.masses.size()) return 0.; const auto& m=t.masses[std::size_t(q.mass)]; return .5*std::max(m.nx,m.ny)*m.cell; }; for (std::size_t i=0;i<t.works.size();++i) { const auto& q=t.works[i]; if (i!=which && year>=q.from && (q.from>w.from || (q.from==w.from && i>which)) && std::hypot(q.x-w.x,q.y-w.y)<wide(q)+wide(w)) return true; } return false;
}
inline std::array<double,9> ages(Era now) { std::array<double,9> a; for (int i=0;i<9;++i) a[std::size_t(i)]=i<=int(now) ? -1e9 : 1e9; return a; }

} // namespace genesis::world::abode

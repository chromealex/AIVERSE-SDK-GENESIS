#pragma once
// GENESIS fabric: what a people can build of, from what its planet has at that place. No engine and no pictures here; docs/building-stuffs.md tells it in words.
//
//   Place p;  ...the numbers of the ground, the plants, the air and the climate there...
//   const Fabric f=fabric::weave(p,people);          // wall, frame, roof, woven, cord, trim, clear: each a Stuff; two paints; how the weather treats them
//
// The way of it: first what lies there, then what the hands know (the age), then what the climate leaves standing.
//   earth       the soil of the planet without its humus, wet and dried: anywhere with clay, from the first gardens on
//   fired clay  the same with its humus burnt off and its iron turned to hematite (red); in air too poor in oxygen to burn, none
//   rock        basalt where the crust is basalt; granite, sandstone, limestone only where water has worked on the crust (Mineral.h). WHICH of them crops out at one
//               place the model does not know: it is drawn, and Stuff::drawn says so
//   melt        basalt melts at 1200 C and can be poured, a granite one is too stiff: it is fired or sintered instead
//   plants      wood, bark, fibre and straw in the colours of the planet's own plants; mats give felt; where nothing grows there is none
//   lime        burnt limestone: plaster and concrete; or laid down by small beings in warm water
//   metal       where there is ore, fire and enough knowledge; what a place lacks comes by trade from the age of machines on, dearer
//
// A height follows from strength: a wall may stand until its foot carries a share of what the stuff bears, so the same stuff goes higher on a light planet. A life in
// years follows from rain on earth, rot in warm wet air (after the climate index of Scheffer, 1971), frost in wet pores and rust where there is oxygen.
// Strengths are round numbers of masonry and frames as builders of the Earth use them (kKinds), not measured on any other world.
#include "Metals.h"
#include "Mineral.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace aiverse::genesis::fabric {

using Rgb=std::array<double,3>;       // share of light given back, linear: red, green, blue
enum class Kind : std::uint8_t { Hide, Felt, Turf, Cob, Fired, Rubble, Ashlar, Hewn, Cast, Ice, Timber, Woven, Thatch, Living, Lime, Plaster, Concrete, Metal, Glass, Thread, Glaze, Grown, Film, Carbon, Adobe, Rammed, Reed, Bone, Gypsum, Bitumen, Reinforced, Sulfur, Ceramic, Plastic, Foam, count };      // Lime: laid down by small beings; Grown: made atom by atom, of whatever is there
enum class Rock : std::uint8_t { None, Basalt, Granite, Sandstone, Limestone, Slate, Marble, Tuff, Salt, count };
enum class From : std::uint8_t { Here, Trade, Made };           // from the place itself; brought along the ways; made, wherever its atoms came from
enum class Way : std::uint8_t { Cast, Grown, Spun, Frozen, Carved, Reef, Canopy };       // the order of nation::Craft, then those who live up in trees
enum class Paint : std::uint8_t { Hematite, Ochre, Chalk, Soot, Greenearth, Malachite, Azurite, Cobalt, Manganese, Leafdye, Flowerdye, count };
inline constexpr std::array<const char*,std::size_t(Kind::count)> kNames{"hide","felt","turf","cob","fired","rubble","ashlar","hewn","cast","ice","timber","woven","thatch","living","lime","plaster","concrete","metal","glass","thread","glaze","grown","film","carbon","adobe","rammed","reed","bone","gypsum","bitumen","reinforced","sulfur","ceramic","plastic","foam"};
inline constexpr std::array<const char*,9> kRocks{"none","basalt","granite","sandstone","limestone","slate","marble","tuff","salt"};
inline constexpr std::array<const char*,3> kFrom{"here","trade","made"};
inline constexpr std::array<const char*,std::size_t(Paint::count)> kPaints{"hematite","ochre","chalk","soot","greenearth","malachite","azurite","cobalt","manganese","leafdye","flowerdye"};

/// What a stuff bears and how long, before the climate has its say. bears: MPa a whole wall or frame is trusted with at its foot, without a margin; heavy: kg in a
/// cubic metre of what stands on that foot (of a frame: all it carries, spread over its posts); spans: metres a beam or vault of it reaches at 1 g; from: the first age.
struct Known { double bears, heavy, spans, years, rough; int from; bool fire, frame; };
inline constexpr std::array<Known,std::size_t(Kind::count)> kKinds{{
    /*Hide*/     {.3,400,4,12,.80,0,false,true},     /*Felt*/     {.2,350,4,15,.95,0,false,true},     /*Turf*/   {.25,1400,2.5,30,.98,0,false,false}, /*Cob*/      {1.2,1800,3,120,.95,1,false,false},
    /*Fired*/    {5,1900,6,900,.88,2,true,false},    /*Rubble*/   {2,2300,3.5,600,.92,1,false,false}, /*Ashlar*/ {9,2500,8,2500,.85,2,false,false},   /*Hewn*/     {14,2600,9,6000,.90,0,false,false},
    /*Cast*/     {30,2850,12,5000,.45,3,true,false}, /*Ice*/      {1,917,6,200,.25,0,false,false},    /*Timber*/ {1.5,1600,9,150,.86,1,false,true},     /*Woven*/    {1.2,700,5,25,.93,0,false,true},
    /*Thatch*/   {.1,250,3,25,.96,0,false,true},     /*Living*/   {5,1300,9,400,.62,2,false,true},    /*Lime*/   {6,1900,7,1200,.80,2,false,false},   /*Plaster*/  {2,1700,2,60,.90,1,true,false},
    /*Concrete*/ {25,2400,20,400,.90,4,true,false},  /*Metal*/    {250,16000,45,120,.45,4,true,true}, /*Glass*/  {30,2500,4,2000,.08,3,true,false},   /*Thread*/   {300,9000,80,90,.55,2,false,true},
    /*Glaze*/    {5,1900,2,1500,.18,2,true,false},   /*Grown*/    {2500,15000,300,3000,.30,7,false,true},
    /*Film*/     {20,900,12,8,.12,2,false,true},     /*Carbon*/   {1200,9000,160,400,.42,4,false,true},
    /*Adobe*/    {1.5,1700,3,150,.94,1,false,false}, /*Rammed*/   {2,2000,3.5,300,.90,1,false,false}, /*Reed*/   {1.5,450,6,20,.90,0,false,true},    /*Bone*/     {4,1300,4,80,.70,0,false,true},
    /*Gypsum*/   {3,1200,2,80,.85,1,true,false},     /*Bitumen*/  {.4,1100,3,200,.55,1,false,false},   /*Reinforced*/ {32,2500,35,90,.88,4,true,false}, /*Sulfur*/ {30,2400,18,150,.80,5,true,false},
    /*Ceramic*/  {120,3200,8,3000,.25,5,true,false}, /*Plastic*/  {12,1500,20,50,.35,5,false,true},   /*Foam*/   {1,250,3,100,.90,4,true,false}}};

/// The same stuffs as a builder's engineer needs them: of the stuff itself, dry, not of a whole wall of it. Round values, good to a factor of about one and a half.
/// dense: kg/m3; press, pull: MPa it is trusted with; stiff: GPa; leads: heat, W/(m K); hours: work of hands for a kilogram in place, without machines, from a raw hide or a standing tree on; that of a hide leans on one account (a moose: 3 to 4 hours to flesh it, 12 hours of two people to soften it, some 4 kg), the others are estimates, good to a factor of two or three; making: MJ/kg to
/// win and make it; least: metres, the thinnest sheet or wall of it that holds together; joined: how one piece goes to the next.
enum class Joint : std::uint8_t { Sewn, Laid, Moulded, Mortar, Cut, Poured, Frozen, Pegged, Tied, Grown, Welded, Framed, Woven };
struct Physics { double dense, press, pull, stiff, leads, hours, making, least; bool flames, clear; Joint joined; };
inline constexpr std::array<Physics,std::size_t(Kind::count)> kPhysics{{
    /*Hide*/     {950,.3,8,.05,.15,5,1,.002,true,false,Joint::Sewn},      /*Felt*/     {200,.05,.3,.001,.045,.7,2,.01,true,false,Joint::Sewn},    /*Turf*/   {1400,.25,.02,.01,.7,.004,.05,.4,false,false,Joint::Laid},
    /*Cob*/      {1800,1.2,.1,.3,.7,.004,.1,.2,false,false,Joint::Moulded},  /*Fired*/    {1900,5,.3,6,.8,.01,3,.1,false,false,Joint::Mortar},         /*Rubble*/ {2300,2,.1,5,1.8,.006,.2,.35,false,false,Joint::Mortar},
    /*Ashlar*/   {2500,9,.5,20,2.2,.03,1,.15,false,false,Joint::Laid},       /*Hewn*/     {2600,14,1,30,2.4,.004,.1,.3,false,false,Joint::Cut},        /*Cast*/   {2850,30,8,80,1.3,.004,4,.04,false,false,Joint::Poured},
    /*Ice*/      {917,1,.3,9,2.2,.002,.05,.15,false,false,Joint::Frozen},    /*Timber*/   {550,15,20,10,.13,.13,2,.03,true,false,Joint::Pegged},      /*Woven*/  {500,3,6,1,.10,.3,.5,.015,true,false,Joint::Tied},
    /*Thatch*/   {130,.05,.1,.005,.06,.06,.3,.2,true,false,Joint::Tied},     /*Living*/   {700,5,8,6,.18,.01,.1,.05,false,false,Joint::Grown},         /*Lime*/   {1900,6,.8,25,1.1,.002,.1,.06,false,false,Joint::Grown},
    /*Plaster*/  {1700,2,.3,3,.6,.01,5,.01,false,false,Joint::Moulded},      /*Concrete*/ {2400,25,2,30,1.7,.003,1,.08,false,false,Joint::Poured},     /*Metal*/  {7850,250,250,200,50,.005,22,.002,false,false,Joint::Welded},
    /*Glass*/    {2500,30,15,70,1,.01,15,.004,false,true,Joint::Framed},     /*Thread*/   {1350,20,600,8,.15,20,1,.0002,true,false,Joint::Woven},      /*Glaze*/  {2400,5,5,60,1,.02,8,.001,false,false,Joint::Moulded},
    /*Grown*/    {1800,2500,5000,400,5,.0005,60,.001,false,false,Joint::Grown}, /*Film*/  {1000,10,40,.5,.2,.02,60,.00002,true,true,Joint::Welded},   /*Carbon*/ {1560,800,3200,230,10,.1,150,.0002,false,false,Joint::Woven},
    /*Adobe*/    {1700,1.5,.15,.4,.6,.006,.1,.2,false,false,Joint::Mortar},  /*Rammed*/   {2000,2,.2,.6,.9,.005,.1,.3,false,false,Joint::Moulded},       /*Reed*/   {600,30,80,15,.12,.08,.5,.004,true,false,Joint::Tied},
    /*Bone*/     {1900,100,80,15,.4,.3,.5,.01,false,false,Joint::Tied},     /*Gypsum*/   {1200,3,.8,3,.4,.006,1.5,.01,false,false,Joint::Moulded},      /*Bitumen*/ {1050,.2,.5,.01,.17,.01,3,.003,true,false,Joint::Moulded},
    /*Reinforced*/ {2500,28,20,32,1.9,.006,2,.06,false,false,Joint::Poured}, /*Sulfur*/   {2400,30,3,30,1.0,.004,.6,.05,false,false,Joint::Poured},      /*Ceramic*/ {3500,1500,250,300,20,.02,40,.004,false,false,Joint::Framed},
    /*Plastic*/  {1400,60,200,8,.3,.01,90,.001,true,true,Joint::Welded},     /*Foam*/     {150,1,.3,1,.05,.01,12,.03,false,false,Joint::Laid}}};
/// Metres it is carried on the way to the site.
inline constexpr double carried(From f) { return f==From::Here ? 3e3 : f==From::Trade ? 3e5 : 0; }

/// What there is within reach of one settlement. Shares are 0..1.
struct Stock { double wood=0, stone=0, clay=0, ore=0, fuel=0, ice=0; };
struct Place {
    mineral::Mix soilMix{}, rockMix{};              // Mineral.h: what the planet's fines and its bedrock are made of
    Rgb soil{.20,.14,.09}, rock{.24,.23,.21}, sand{.30,.24,.16};        // as the ground is drawn there, so that a wall of earth is the earth it stands on
    Rgb leaf{.05,.09,.03}, bark{.33,.25,.18};       // of its plants; bark: the stems
    Stock here, far;                                // far: the best a trader brings, nothing where no way leads out
    bool trees=true, mats=false;                    // trees: some plant has wood; mats: a skin of life on the ground and nothing taller
    bool grass=false;                                // upright stalks: reed, canes
    bool sea=true, lifeless=false;                  // sea: water with small beings in it that build of lime
    double gravity=1, warm=17, cold=1, rain=800;    // of the Earth's; degrees C of the warm and the cold half of the year; mm a year
    double oxygenPa=21000, light=1;                 // of the air; of the star, the Earth 1
    std::uint64_t planet=1, site=1;                 // for what is drawn: which rock crops out, which ores there are
    double airKgM3=1.225;                           // of the air at the ground: how fast rain falls and how hard the wind leans
};
/// What a people can make, where somebody has worked it out from its planet (Craftwork.h); otherwise the ages of kKinds and the oxygen of the air decide.
struct Hands { bool told=false, heat=false, melt=false, glass=false, metal=false, film=false, carbon=false, copper=false, tin=false, cobalt=false, manganese=false, alight=false;
    metals::Metal frame=metals::Metal::Iron; double price=.005; };      // heat: enough to burn a brick; melt: rock runs; alight: they have what shines alive; frame: what they build of, of all metals of the planet, and years by hand for a kilogram of it
struct People { Way way=Way::Cast; int age=1; bool fire=true; std::uint64_t taste=1; double tallM=1.7; Hands can; };      // age: nation::Era; taste: what they like, the same in every age

struct Stuff {
    Kind kind=Kind::Cob; Rock rock=Rock::None; Rgb colour{.3,.2,.12}; double rough=.9;
    double mostM=10, spanM=3, thickM=.4, years=100;  // how high it may stand and reach here; how thick a wall of one storey is; how long it lasts in this climate
    From from=From::Here; bool drawn=false; metals::Metal metal=metals::Metal::count; const char* alloy="";          // drawn: the model does not know it, the seed chose among what is possible
};
struct Fabric {
    Stuff wall, frame, roof, woven, cord, trim, clear, fill; Paint paint=Paint::Hematite, second=Paint::Chalk, glaze=Paint::Ochre; Rgb paintColour{}, secondColour{};
    double moss=0, splash=.9, soot=1, worn=.6;      // what the climate and the fire do to a wall, 0..1: moss and running water, earth thrown up at the foot, smoke, age
};

namespace detail {
inline double chance(std::uint64_t a, std::uint64_t b) { std::uint64_t h=(a+0x9E3779B97F4A7C15ull)^(b*0xC2B2AE3D27D4EB4Full); h^=h>>30; h*=0xBF58476D1CE4E5B9ull; h^=h>>27; h*=0x94D049BB133111EBull; h^=h>>31; return double(h>>11)/9007199254740992.; }
inline double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline Rgb mix(Rgb a, Rgb b, double t) { return {a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t}; }
inline Rgb times(Rgb a, double k) { for (double& c:a) c=std::clamp(c*k,.004,.92); return a; }
inline double light(Rgb c) { return .25*c[0]+.65*c[1]+.10*c[2]; }
inline Rgb of(mineral::M m) { const auto& r=mineral::endmembers()[std::size_t(m)].reflect; return {r[0]/1000.,r[1]/1000.,r[2]/1000.}; }
// Grains that lie in one another: remissions add by mass (Kubelka and Munk), as in Mineral.h but in doubles, for shares may be taken out as well as put in.
inline double remission(double r) { r=std::clamp(r,.004,.995); return (1-r)*(1-r)/(2*r); }
inline double reflectance(double f) { f=std::max(f,0.); return std::clamp(1+f-std::sqrt(f*f+2*f),.004,.95); }
struct Part { Rgb colour; double share; };
inline Rgb blend(std::initializer_list<Part> parts) { Rgb o{}; for (std::size_t b=0;b<3;++b) { double f=0, all=0; for (const auto& p:parts) { f+=remission(p.colour[b])*p.share; all+=p.share; } o[b]=reflectance(f/std::max(all,1e-9)); } return o; }
inline double share(const mineral::Mix& m, std::initializer_list<mineral::M> k) { double s=0; for (auto i:k) s+=double(m[std::size_t(i)])/1000; return s; }
} // namespace detail

// ----- what lies there ---------------------------------------------------------------------------------------------------------------------------------------------
/// The earth under the topsoil: its humus taken out again.
inline Rgb subsoil(const Place& p) { using namespace detail; const double h=share(p.soilMix,{mineral::M::humus}); return h>0 ? blend({{p.soil,1},{of(mineral::M::humus),-h*.8}}) : p.soil; }
/// How much iron a kilogram of it can show when it is burnt, as hematite.
inline double iron(const Place& p) { using M=mineral::M; return std::clamp(detail::share(p.soilMix,{M::hematite,M::goethite})+.15*detail::share(p.soilMix,{M::ferrousClay})+.25*detail::share(p.soilMix,{M::ferricDust})+.05*detail::share(p.soilMix,{M::basalt}),.01,.25); }
/// Which rock is quarried there. The crust says what is possible, the seed of the place which of them it is.
inline Rock rockAt(const Place& p, bool& drawn) {
    using M=mineral::M; const double felsic=detail::share(p.rockMix,{M::felsic}), dark=detail::share(p.rockMix,{M::basalt,M::weathered,M::glass}); const bool water=p.rain>0;
    const double dust_=detail::share(p.soilMix,{M::sulfate}); const double want[8]{dark+.05,felsic*.9,water && felsic>.05 ? .30 : p.rain<=0 ? .10 : .05,water && p.sea && !p.lifeless && felsic>.05 ? .28 : 0,water ? .5*felsic*.25 : 0,water && p.sea && felsic>.05 ? .07 : 0,.25*dark,p.sea && p.rain<250 ? .12+dust_ : dust_*.5}; double all=0; for (double w:want) all+=w; drawn=want[0]/all<.9; double q=detail::chance(p.planet,p.site*2+101)*all; for (int i=0;i<8;++i) if ((q-=want[i])<0) return Rock(i+1); return Rock::Basalt;
}
/// Its colour: fresh rock with the dust of the place in its pores.
inline Rgb coloured(const Place& p, Rock r) {
    using namespace detail; using M=mineral::M; const Rgb dust=subsoil(p); switch (r) {
        case Rock::Granite: { const double pink=chance(p.planet,p.site*2+103); return blend({{of(M::felsic),.90},{of(M::basalt),.09},{of(M::hematite),.008+.02*pink},{dust,.05}}); }
        case Rock::Sandstone: return blend({{p.sand,1},{of(M::hematite),.25*iron(p)},{dust,.10}});
        case Rock::Slate: return blend({{{.085,.095,.105},1},{dust,.10}}); case Rock::Marble: return blend({{{.80,.78,.74},1},{dust,.015}}); case Rock::Tuff: return blend({{{.40,.34,.27},.7},{of(M::weathered),.3},{dust,.15}}); case Rock::Salt: return blend({{{.80,.74,.70},1},{of(M::hematite),.004+.02*chance(p.planet,p.site*2+107)},{dust,.02}});
        case Rock::Limestone: return blend({{{.68,.64,.56},1},{dust,.06}});
        default: return blend({{of(M::basalt),1},{dust,.35}}); }
}
inline bool burns(const Place& p, const People& who) { return who.can.told ? who.can.heat : who.fire && p.oxygenPa>=2500 && p.here.wood+p.here.fuel+.3*p.far.fuel>.02; }

// ----- what it becomes ---------------------------------------------------------------------------------------------------------------------------------------------
inline Rgb straw(const Place& p) { return detail::mix({.40,.31,.16},detail::times(p.leaf,2.2),.22); }              // the leaf gives up its green first and keeps a little of its own hue
// GIVEN(heartwood): a third of its colour is the dye of the leaves, as strong as wood is light: on the Earth padauk is red, amaranth purple, green ebony olive; by the plants of the planet.
inline Rgb heartwood(const Place& p) { const float light=(p.leaf[0]+p.leaf[1]+p.leaf[2])/3; const auto dye=light>.005f ? detail::times(p.leaf,.24/double(light)) : p.bark; return detail::mix(detail::mix(detail::times(p.bark,1.15),{.42,.28,.16},.35),dye,.33); }
inline Rgb burnt(const Place& p) { return detail::blend({{subsoil(p),1},{detail::of(mineral::M::hematite),.35*iron(p)+.02}}); }
inline Rgb of(const Place& p, Kind k, Rock r) {
    using namespace detail; using M=mineral::M; const Rgb earth=subsoil(p); switch (k) {
        case Kind::Hide: return {.34,.25,.16}; case Kind::Felt: return mix(times(p.leaf,1.5),{.24,.20,.15},.45); case Kind::Turf: return mix(p.leaf,p.soil,.5); case Kind::Cob: return blend({{earth,1},{straw(p),.05}});
        case Kind::Fired: return burnt(p); case Kind::Rubble: case Kind::Ashlar: case Kind::Hewn: return coloured(p,r); case Kind::Cast: return r==Rock::Basalt || r==Rock::None ? blend({{of(M::glass),.35},{coloured(p,Rock::Basalt),.65}}) : times(burnt(p),.8);
        case Kind::Ice: return blend({{of(M::waterIce),1},{earth,.004+.02*std::max(0.,.3-p.here.ice)}}); case Kind::Timber: return heartwood(p); case Kind::Woven: return p.trees ? mix(heartwood(p),straw(p),.5) : mix(times(p.leaf,1.7),{.26,.21,.14},.5); case Kind::Thatch: return straw(p);
        case Kind::Living: return p.trees ? mix(times(p.leaf,1.6),p.bark,.40) : mix(times(p.leaf,1.7),earth,.25); case Kind::Lime: return blend({{{.70,.64,.55},1},{earth,.03}}); case Kind::Plaster: return blend({{{.78,.75,.68},1},{earth,.03}});
        case Kind::Concrete: return blend({{{.42,.41,.38},.6},{p.sand,.4}}); case Kind::Metal: return {.38,.37,.36}; case Kind::Adobe: case Kind::Rammed: return blend({{earth,1},{straw(p),k==Kind::Adobe ? .08 : 0}}); case Kind::Reed: return mix({.46,.37,.19},times(p.leaf,2.),.15); case Kind::Bone: return {.62,.56,.45}; case Kind::Gypsum: return blend({{{.80,.78,.74},1},{earth,.02}}); case Kind::Bitumen: return {.022,.020,.018};
        case Kind::Reinforced: return blend({{{.40,.39,.37},.65},{p.sand,.35}}); case Kind::Sulfur: return blend({{{.50,.42,.17},.35},{p.sand,.65}}); case Kind::Ceramic: return {.62,.61,.58}; case Kind::Plastic: return {.44,.44,.42}; case Kind::Foam: return {.20,.21,.21}; case Kind::Glass: return {.05,.06,.06}; case Kind::Film: return {.30,.31,.30}; case Kind::Carbon: return mix({.028,.029,.031},p.leaf,.06); case Kind::Thread: return p.trees || p.mats ? mix({.60,.57,.50},straw(p),.22) : mix({.45,.44,.42},coloured(p,r),.3); case Kind::Grown: return mix({.30,.31,.33},earth,.22); default: return {.5,.5,.5}; }
}

// ----- how high, how long ------------------------------------------------------------------------------------------------------------------------------------------
/// A metal under the sky: iron painted or brown, copper brown going green, light ones dull and pale.
inline Rgb shine(metals::Metal m) { using metals::Metal; switch (m) { case Metal::Copper: return {.20,.24,.19}; case Metal::Aluminium: case Metal::Magnesium: return {.52,.53,.54}; case Metal::Titanium: return {.36,.35,.34}; case Metal::Nickel: return {.42,.40,.36}; default: return {.30,.27,.25}; } }
/// A stuff at that place: colour, height, reach, life. thin walls of one storey: thicker where weight or cold is greater.
inline Stuff stuff(const Place& p, const People& who, Kind k, Rock r=Rock::None, From from=From::Here, bool drawn=false) {
    using namespace detail; const auto& q=kKinds[std::size_t(k)]; Stuff o; o.kind=k; o.rock=r; o.from=from; o.drawn=drawn; o.colour=of(p,k,r); o.rough=q.rough; const double g=std::max(p.gravity,.05); double bears=q.bears;
    if (k==Kind::Rubble || k==Kind::Ashlar || k==Kind::Hewn) bears*=r==Rock::Granite ? 1.15 : r==Rock::Basalt ? 1.2 : r==Rock::Limestone ? .7 : r==Rock::Slate ? 1 : r==Rock::Marble ? .9 : r==Rock::Tuff ? .35 : r==Rock::Salt ? .4 : .6; if (k==Kind::Ice) bears*=ramp(0,-15,p.warm)*.9+.1;
    // A quarter of its strength at the foot, and a wall that narrows upwards weighs half of a straight one.
    o.mostM=std::clamp(bears*1e6/4/(q.heavy*g*9.80665)*2,1.,40000.); o.spanM=q.spans*std::pow(g,-.6); o.thickM=q.frame ? .12*std::sqrt(g) : std::clamp(.55*std::pow(bears,-.22)*std::sqrt(g)*(1+.4*ramp(5,-15,p.cold)),.12,1.6);
    // Rain washes earth away; warm and wet rots; frost bursts wet pores; oxygen eats iron.
    const double wet=p.rain/800, rot=std::max(p.warm*.5+p.cold*.5-2,0.)/8*std::clamp(wet,0.,3.)*std::clamp(p.oxygenPa/21000,.05,1.5), frost=ramp(3,-6,p.cold)*ramp(-3,6,p.warm)*std::min(wet,2.); double life=q.years; switch (k) {
        case Kind::Turf: case Kind::Cob: case Kind::Adobe: case Kind::Rammed: life/=.25+wet*1.2+frost; break; case Kind::Fired: case Kind::Rubble: case Kind::Ashlar: case Kind::Lime: case Kind::Plaster: case Kind::Concrete: life/=.6+frost*(r==Rock::Basalt || r==Rock::Granite ? .5 : 1.4)+.2*wet; break;
        case Kind::Gypsum: life/=.3+wet*4; break; case Kind::Reinforced: life/=.5+.6*std::min(wet,2.)*std::min(p.oxygenPa/21000,1.5)+frost*.4; break;
        case Kind::Reed: case Kind::Hide: case Kind::Felt: case Kind::Timber: case Kind::Woven: case Kind::Thatch: life/=.15+rot; break; case Kind::Metal: life/=.1+wet*std::min(p.oxygenPa/21000,1.5)*.9; break; case Kind::Ice: life*=ramp(1,-12,p.warm)+.005; break; default: break; }
    if (r==Rock::Salt) life/=1+wet*30; if (r==Rock::Tuff) life*=.4; o.years=life; if (k==Kind::Metal) { o.metal=who.can.frame; o.alloy=o.metal==metals::Metal::Iron && who.age>=4 ? "steel" : o.metal==metals::Metal::Copper && who.can.tin ? "bronze" : metals::kNames[std::size_t(std::min(int(o.metal),metals::kMetals-1))].id; o.colour=shine(o.metal); if (o.metal!=metals::Metal::Iron) o.years*=8; } return o;
}

// ----- the choice --------------------------------------------------------------------------------------------------------------------------------------------------
namespace detail {
inline bool makes(const Place& p, const People& who, Kind k) { const auto& q=kKinds[std::size_t(k)]; const auto& c=who.can; if (who.age<q.from) return false; if (!c.told) return !q.fire || burns(p,who); return k==Kind::Cast ? c.melt : k==Kind::Metal ? c.metal : k==Kind::Glass ? c.glass : k==Kind::Film ? c.film : k==Kind::Carbon ? c.carbon : !q.fire || c.heat; }
struct Bid { Kind kind; double lies; Rock rock=Rock::None; bool drawn=false; };       // lies: 0..1, how much of it there is
/// The best of what is offered: strength counts more with every age, what does not last a lifetime of theirs is shunned, what they like a little.
inline Stuff best(const Place& p, const People& who, std::initializer_list<Bid> here, std::initializer_list<Bid> far, Kind otherwise, unsigned salt, Kind craft=Kind::count, double like=.10) {
    double top=-1; Stuff o=stuff(p,who,otherwise); const auto look=[&](const Bid& b, From from) { if (b.lies<.08 || !makes(p,who,b.kind)) return; const Stuff s=stuff(p,who,b.kind,b.rock,from,b.drawn);
        const double strong=std::min(std::log10(1+s.mostM)/3.2,1.2), lasts=ramp(4,150,s.years), w=(.35+.65*std::sqrt(std::min(b.lies,1.)))*(.35+.10*std::min(who.age,6)*strong+.35*lasts+(who.age>=4 ? .15*std::min(s.spanM/40,1.) : 0))*(from==From::Trade ? .72 : 1)*(b.kind==craft ? 1.45 : 1)+like*chance(who.taste,salt*31u+unsigned(b.kind)); if (w>top) { top=w; o=s; } };
    for (const auto& b:here) look(b,From::Here); if (who.age>=3) for (const auto& b:far) look(b,From::Trade); return o;
}
struct Colour { Paint name; Rgb colour; double there; };
} // namespace detail

/// Colours of the place: earths, burnt bones and lime for everybody; ores for those who know fire; dyes where something grows. `there`: how easy it is to come by.
inline std::array<detail::Colour,std::size_t(Paint::count)> paints(const Place& p, const People& who) {
    using namespace detail; using M=mineral::M; const bool fire=burns(p,who); const double ore=std::max(p.here.ore,who.age>=3 ? p.far.ore*.7 : 0)*(who.age>=2 && fire && (!who.can.told || who.can.copper)), iron_=iron(p), life=p.trees || p.mats; const auto q=[&](unsigned i) { return chance(p.planet,9000+i); };
    // The dye of a leaf is what its pigment lets through, thick; a flower is made to be seen against the leaf, so its dye lies across from it.
    const double top=std::max({p.leaf[0],p.leaf[1],p.leaf[2],1e-3}); Rgb dye{}, flower{}; for (std::size_t i=0;i<3;++i) { dye[i]=.30*std::pow(p.leaf[i]/top,1.6)+.01; flower[i]=.42*std::pow(std::clamp(1.15-p.leaf[i]/top,.0,1.),1.4)+.02; }
    return {{{Paint::Hematite,times(of(M::hematite),1.15),ramp(.01,.06,iron_)*(fire || share(p.soilMix,{M::hematite,M::ferricDust})>.01)},{Paint::Ochre,{.48,.27,.055},ramp(.004,.03,share(p.soilMix,{M::goethite}))},{Paint::Chalk,{.74,.71,.63},p.sea && !p.lifeless ? .8 : share(p.soilMix,{M::sulfate})>.03 ? .7 : .25},{Paint::Soot,{.030,.027,.025},fire ? .55 : 0},
        {Paint::Greenearth,{.17,.23,.13},.9*ramp(.02,.3,share(p.soilMix,{M::ferrousClay})+.15*share(p.rockMix,{M::basalt}))*(p.rain>0)},{Paint::Malachite,{.045,.27,.17},ore*ramp(2000,12000,p.oxygenPa)*(.4+q(1))},{Paint::Azurite,{.045,.13,.36},ore*ramp(2000,12000,p.oxygenPa)*(.2+q(2))},{Paint::Cobalt,{.020,.055,.33},who.age>=3 && (!who.can.told || who.can.cobalt) ? ore*(.1+q(3)) : 0},{Paint::Manganese,{.075,.045,.060},(who.can.told && !who.can.manganese ? 0 : .5)*(.3+q(4))},
        {Paint::Leafdye,dye,who.age>=1 ? .7*life : 0},{Paint::Flowerdye,flower,who.age>=1 && p.trees ? .75 : 0}}};
}

/// A glaze is glass, and only metals keep their colour in it: iron goes from honey to brown, or to the grey green of celadon where the kiln or the air has little oxygen; copper turquoise, cobalt blue, manganese the brown of aubergines; no metal: milk of ashes and bone.
inline detail::Colour glazed(const Place& p, const People& who) {
    using namespace detail; const auto q=[&](unsigned i) { return .3+.7*chance(who.taste,700+i); }; const double ore=who.can.told && !who.can.copper ? 0 : std::max(p.here.ore,who.age>=3 ? p.far.ore*.7 : 0), little=1-ramp(3000,14000,p.oxygenPa), red=iron(p); const Colour all[]{{Paint::Ochre,mix({.27,.115,.022},{.10,.040,.014},ramp(.03,.12,red)),(.35+3*red)*(1-little)*q(1)},{Paint::Greenearth,{.17,.22,.155},(.25+.6*little)*q(2)},{Paint::Malachite,{.030,.185,.155},ore*(.4+chance(p.planet,9001))*q(3)},{Paint::Cobalt,{.016,.045,.20},who.age>=3 && (!who.can.told || who.can.cobalt) ? ore*(.1+.8*chance(p.planet,9003))*q(4) : 0},{Paint::Manganese,{.060,.030,.034},(who.can.told && !who.can.manganese ? 0 : .45)*(.3+chance(p.planet,9004))*q(5)},{Paint::Chalk,{.50,.47,.39},p.sea && !p.lifeless ? .5*q(6) : .15*q(6)}};
    const auto* o=&all[0]; for (const auto& c:all) if (c.there>o->there) o=&c; return *o;
}
inline Fabric weave(const Place& p, const People& who) {
    using namespace detail; Fabric f; bool drawn=false; const Rock rock=rockAt(p,drawn); const bool fire=burns(p,who); const Stock &h=p.here, &t=p.far; const double wood=p.trees ? h.wood : 0, farWood=p.trees ? t.wood : 0, skin=p.mats ? std::max(h.wood,.35) : 0, lime=p.sea && !p.lifeless ? .5 : 0, earth=std::max(h.clay,.12), melt=rock==Rock::Basalt || share(p.rockMix,{mineral::M::basalt})>.3 ? .9 : 0;
    const double dear=std::min(1.,std::pow(.006/std::max(who.can.price,1e-4),.8));      // a metal that costs four times the work of iron goes into a third as many things
    // What the hands of their craft know best, once they are masters of it; before that, and where the place has none of it, what lies at hand.
    const double heat=std::clamp(std::max({who.can.told && who.can.heat ? .5 : 0,wood,h.fuel,who.age>=3 ? .7*std::max(farWood,t.fuel) : 0,skin*.4})*1.6,0.,1.);      // to burn a house of bricks takes a wood of its own
    const bool master=who.age>=2; const Kind craft=who.way==Way::Cast ? who.age>=3 && melt*heat>.5 ? Kind::Cast : master && heat>.4 ? Kind::Fired : Kind::count : Kind::count; Kind own=Kind::count; switch (who.way) { case Way::Cast: break; case Way::Grown: if (master && (p.trees || p.mats)) own=Kind::Living; break; case Way::Spun: if (master) own=who.can.carbon ? Kind::Carbon : Kind::Thread; break; case Way::Frozen: if (h.ice>.25 || p.warm<0) own=Kind::Ice; break; case Way::Carved: own=Kind::Hewn; break; case Way::Reef: if (master && !p.lifeless) own=Kind::Lime; break; case Way::Canopy: if (p.trees) own=Kind::Woven; break; }
    const auto found=[&](unsigned salt) { return best(p,who,{{Kind::Cob,earth},{Kind::Adobe,p.rain<900 ? earth*.95 : 0},{Kind::Rammed,p.rain<700 ? earth*(.6+.5*h.stone) : 0},{Kind::Reed,p.grass ? .35 : 0},{Kind::Reinforced,h.stone*.9*dear*(!who.can.told || who.can.metal)},{Kind::Sulfur,p.rain<60 ? .5 : 0},{Kind::Rubble,h.stone,rock,drawn},{Kind::Ashlar,h.stone*.9,rock,drawn},{Kind::Fired,earth*heat},{Kind::Cast,who.way==Way::Cast ? melt*heat : 0,Rock::Basalt},{Kind::Timber,wood},{Kind::Woven,wood*.7},{Kind::Felt,skin*.6},{Kind::Turf,p.trees || p.mats ? .35 : 0},{Kind::Ice,p.warm<0 ? h.ice : 0},{Kind::Lime,who.way==Way::Reef ? lime : 0},{Kind::Concrete,h.stone*.8},{Kind::Metal,h.ore*.7*dear},{Kind::Grown,who.age>=8 ? .9 : 0}},{{Kind::Timber,farWood},{Kind::Ashlar,t.stone*.8,rock,true},{Kind::Metal,t.ore*.8*dear}},p.trees || p.mats ? Kind::Felt : Kind::Cob,salt,craft); };
    const auto made=[&](Kind k) { return stuff(p,who,k,k==Kind::Hewn || k==Kind::Cast || (k==Kind::Thread && !p.trees && !p.mats) ? (k==Kind::Cast ? Rock::Basalt : rock) : Rock::None,k==Kind::Grown ? From::Made : From::Here,drawn && k==Kind::Hewn); };
    f.wall=own!=Kind::count ? made(own) : who.age==0 ? stuff(p,who,p.trees ? Kind::Woven : p.mats ? Kind::Felt : Kind::Hide) : found(1); if (f.wall.kind==Kind::Grown) f.wall.from=From::Made;
    f.frame=who.age>=8 ? made(Kind::Grown) : best(p,who,{{Kind::Timber,wood},{Kind::Reed,p.grass ? .5 : 0},{Kind::Bone,p.lifeless || who.age>1 ? 0 : .3},{Kind::Metal,h.ore*dear},{Kind::Cast,who.way==Way::Cast ? melt : 0,Rock::Basalt},{Kind::Living,who.way==Way::Grown && (p.trees || p.mats) ? .8 : 0},{Kind::Thread,who.way==Way::Spun ? .8 : 0},{Kind::Carbon,who.way==Way::Spun ? .9 : .35},{Kind::Hewn,who.way==Way::Carved ? .8 : 0,rock,drawn}},{{Kind::Timber,farWood},{Kind::Metal,t.ore*dear}},f.wall.kind,2); if (f.frame.kind==f.wall.kind) f.frame=f.wall;
    f.roof=own!=Kind::count || who.way==Way::Cast ? f.wall : best(p,who,{{Kind::Thatch,p.trees || p.grass ? .7 : 0},{Kind::Bitumen,(p.trees || p.mats || p.grass) && h.fuel>.35 ? .5 : 0},{Kind::Ashlar,rock==Rock::Slate ? h.stone : 0,rock,drawn},{Kind::Ceramic,earth*heat*.6},{Kind::Plastic,p.trees || p.mats || p.grass || h.fuel>.2 ? .45 : 0},{Kind::Felt,skin},{Kind::Turf,p.trees || p.mats ? .4 : 0},{Kind::Fired,earth},{Kind::Timber,wood*.8},{Kind::Cob,p.rain<400 ? earth : 0},{Kind::Metal,h.ore*dear}},{{Kind::Metal,t.ore*dear}},f.wall.kind,3); if (f.roof.kind==f.wall.kind) f.roof=f.wall;
    // What keeps the warmth in: light things full of air.
    f.fill=best(p,who,{{Kind::Thatch,p.trees || p.grass ? .6 : 0},{Kind::Felt,skin},{Kind::Turf,p.trees || p.mats || p.grass ? .4 : 0},{Kind::Foam,heat*.6}},{},f.wall.kind,7,Kind::count,.35); if (f.fill.kind==f.wall.kind) f.fill=f.wall;
    f.woven=stuff(p,who,p.trees || p.mats ? Kind::Woven : Kind::Hide); f.cord=f.woven; f.cord.colour=times(f.woven.colour,.85);
    f.trim=fire && who.age>=2 && (!who.can.told || who.can.glass || who.can.melt) ? made(Kind::Glaze) : lime>0 && who.age>=1 ? stuff(p,who,Kind::Plaster) : f.wall; if (fire && who.age>=1 && f.trim.kind!=Kind::Glaze && p.rain<400 && share(p.soilMix,{mineral::M::sulfate})>.02) f.trim=stuff(p,who,Kind::Gypsum); if (f.trim.kind==Kind::Plaster && !fire) f.trim=stuff(p,who,Kind::Cob); f.clear=makes(p,who,Kind::Glass) ? made(Kind::Glass) : who.can.told && makes(p,who,Kind::Film) ? made(Kind::Film) : f.woven;
    // Two paints: what is easy to come by there, what they like, and what can be told from the wall. Their taste does not change with the ages, only what they can get.
    const auto all=paints(p,who); const auto off=[](Rgb a, Rgb b) { double d=0; for (std::size_t i=0;i<3;++i) d+=std::fabs(std::sqrt(a[i])-std::sqrt(b[i])); return d; }; const auto pick=[&](Rgb other, unsigned salt, double least) { double top=-1; Colour o=all[std::size_t(Paint::Soot)]; for (const auto& c:all) { if (c.there<.12) continue; const double d=std::min(off(c.colour,f.wall.colour),off(c.colour,other)), w=(.30+.70*std::min(c.there,1.))*(.35+.65*chance(who.taste,salt+unsigned(c.name)))*ramp(least*.3,least,d); if (w>top) { top=w; o=c; } } return o; };
    const auto a=pick({9,9,9},500,.45), b=pick(a.colour,600,.50); f.paint=a.name; f.paintColour=a.colour; f.second=b.name; f.secondColour=b.colour; if (f.trim.kind!=Kind::Glaze) f.trim.colour=a.colour; else { const auto c=glazed(p,who); f.glaze=c.name; f.trim.colour=c.colour; }
    f.moss=p.trees || p.mats ? std::clamp((p.rain-450)/1300,0.,.9)*ramp(-6,6,p.warm) : 0; f.splash=std::clamp(.55+.45*p.rain/900,.55,.95); f.soot=fire ? (who.age>=8 ? .15 : who.age>=5 ? .5 : 1) : 0; f.worn=std::clamp(.35+.35*std::log10(1+300/std::max(f.wall.years,1.)),.3,1.); return f;
}

/// For a page: {"wall":{"of":"cob","rock":"none","from":"here","drawn":false,"mostM":21,"years":88},...,"paint":"ochre","second":"chalk"}. The words are the page's.
inline std::string told(const Fabric& f) {
    std::string o="{"; const auto one=[&](const char* n, const Stuff& s) { o+=std::string("\"")+n+"\":{\"of\":\""+kNames[std::size_t(s.kind)]+"\",\"rock\":\""+kRocks[std::size_t(s.rock)]+(s.kind==Kind::Metal && s.metal!=metals::Metal::count ? std::string("\",\"metal\":\"")+s.alloy : std::string())+"\",\"from\":\""+kFrom[std::size_t(s.from)]+"\",\"drawn\":"+(s.drawn ? "true" : "false")+",\"mostM\":"+std::to_string(std::lround(s.mostM))+",\"years\":"+std::to_string(std::lround(s.years))+"},"; };
    one("wall",f.wall); one("frame",f.frame); one("roof",f.roof); one("trim",f.trim); one("fill",f.fill); return o+"\"paint\":\""+kPaints[std::size_t(f.paint)]+"\",\"glaze\":\""+kPaints[std::size_t(f.glaze)]+"\",\"second\":\""+kPaints[std::size_t(f.second)]+"\"}";
}
} // namespace aiverse::genesis::fabric

#pragma once
// What a people hangs about its star, found and not chosen from a list: neither a ring, nor a shell, nor a mirror is named here.
//
// A work at a star is sheets of some stuff, so thick, so far out, that do something with the light, and something bears their weight. Those are the numbers that
// are gone through, all of them, for what the people can make at the time:
//   stuff      any of Weigh.h they know how to make; what of it there is in the bodies that may be dug
//   way        the sheet makes the current itself, or it throws light back at the works, or bends it towards them; there it warms, shines and turns an engine,
//              which sheds its waste heat at a warmth that is gone through too
//   thickness  from the thinnest that still works, or that they can make, upwards: the wind of the star wears every sheet, a thicker one serves longer
//   distance   as near as the stuff bears the heat, or farther
//   weight     the push of light bears a part. The rest: the sheet falls round the star; or it stands and a stream of metal inside, faster than a fall, bears it;
//              or the stiffness of the stuff should. With no rest left it neither falls nor needs a bearer: it hangs
// The shape follows from the last. What falls goes round on great circles, all of which cross, so each has to have a height of its own: rounds in depth. What is
// borne by a stream stands, and the streams pass one over another at one height: a cage that is joined. What hangs may stay anywhere: a ball of sheets side by side.
//
//   const auto can=starwork::canOf<Turn>(year.skill,tale,year.year);         // a year of Choice.h and a tale of Phenomena.h; or fill a Can by hand
//   const auto all=starwork::think(sun,can,{.patience=folk.patience});       // best first, one for every stuff, way and bearer; .no: why the others cannot be
//   const auto plan=starwork::laid(all[0],sun,cover);                       // rounds or sheets, how wide, how deep: for a picture
//
// Physics: light, heat, weight, push of light, tides, strength. Estimates: the least working thickness, what a stuff turns light into, how fast machines double,
// how fast the wind wears, how often a stream fails (docs/star-work.md). No engine, no files, no chance.
#include "StarSwarm.h"
#include "Weigh.h"

namespace aiverse::genesis::starwork {
using starswarm::Sun; using starswarm::kAu; using starswarm::kPi; using starswarm::kSigma; using weigh::Stuff; using weigh::kStuffs; using weigh::kMatter; using weigh::Skill; using nation::Said;

enum class Bears : std::uint8_t { Falls, Stream, Light, Stiff }; inline constexpr int kBears=4;
inline constexpr std::array<Said,kBears> kBearSaid{{{"само падает вокруг звезды","falls round the star"},{"стоит на потоке металла внутри","stands on a stream of metal inside"},{"висит на давлении света","hangs on the push of light"},{"держится прочностью","holds by its strength"}}};
enum class Way : std::uint8_t { Makes, Throws, Bends }; inline constexpr int kWays=3;
inline constexpr std::array<Said,kWays> kWaySaid{{{"само превращает свет в ток","turns light into current by itself"},{"отбрасывает свет к мастерским","throws the light back at the works"},{"преломляет свет к мастерским","bends the light towards the works"}}};
enum class No : std::uint8_t { None, Unknown, Idle, Hot, Breaks, NoMetal, Heavy, Wears }; inline constexpr int kNos=8;
inline constexpr std::array<Said,kNos> kNoSaid{{{"можно","can be"},{"не умеют делать","they cannot make it"},{"ничего не даёт из света","makes nothing of light"},{"не терпит жара","does not bear the heat"},{"рвётся под своим весом","breaks under its own weight"},{"нет металла для потока","no metal for a stream"},{"тяжело, свет не удержит","too heavy for light to hold"},{"стирается быстрее, чем окупится","worn away too soon"}}};

/// What a stuff is good for as a sheet at a star. turns: share of the light that a sheet of it makes into current at 300 K, by itself; workM: metres it must be thick for that; throwsBack: share of the light it reflects when polished or silvered;
/// bends: share that goes through where it wants to be, thrown aside by drops or ridges in the sheet; filmM: metres it must be thick for that; ice, rock: share of an icy or a rocky body that can become it; doubles: years in which machines that live off it make their own weight; bleach: years in which the hard light of the Sun at 1 au clouds and cracks it, 0: it does not; skin: kg/m2 of glass without which its water is gone in minutes, for a living film, which it also keeps from the hard light; it grows faster than machines do, but its skin does not. All are estimates.
struct Trait { double turns, workM, throwsBack, bends, filmM, ice, rock, doubles, bleach, skin; };
inline constexpr std::array<Trait,kStuffs> kTraits{{{0,0,0,0,0,.3,.5,4,0,0},{.12,1.5e-6,0,.75,2e-6,.07,.001,4,0,.005},{.15,.5e-6,0,.8,1.5e-6,.035,.0006,4,10,0},{0,0,.6,0,40e-9,.09,.25,4,0,0},{.25,1e-6,.92,.9,300e-9,.35,.6,4,0,0},{0,0,.9,0,40e-9,.05,.10,4,0,0},{.20,.2e-6,0,0,0,.03,.0005,6,0,0}}};

struct Can { std::array<double,weigh::kSkills> skill{}; bool icy=true; double thinnest=0; bool mirrors=true, drops=true, seams=true, frees=true, leaves=true, magnets=true; std::array<Trait,kStuffs> trait=kTraits; };        // mirrors, drops: they know how these gather light; seams: that light drives a current across a seam of two stuffs; frees: that it knocks charge out of a stuff, which gives a fifth of that; leaves: what living leaves do; magnets: that a moving magnet and a current drive each other. icy: the bodies they dig are of ice and rock, not of rock alone; thinnest: g/m2, 0: from what they know of the sky, as in Choice.h
struct Need { double patience=25, wantW=1e30, keep=.7, startKg=1e12, step=1.12; };          // step: from one thickness to the next that is tried, distances go by half of it; keep: share of the light that must stay for their planet; startKg: the first machines
struct Design {
    No no=No::None; Bears bears=Bears::Falls; Stuff stuff=Stuff::Iron; Way way=Way::Makes;
    double gramsM2=0, au=0, kelvin=0, coldK=0;      // coldK: the engine sheds its waste heat at it; 0: no engine
    double push=0, stream=0;                        // push of light against the pull of the star; metal in the stream against the weight of the sheets
    double turns=0, wattsM2=0, lasts=0;             // share of the light that becomes power; W of a square metre of light; years
    double pieceM=0, depth=0, areas=0;              // how large one sheet can be before the tide tears it; how far out the last round lies against the first, less one; m2 of sheet for one m2 of light it stops
    double coldM2=0;                                // m2 of cold plates for one m2 of light
    double cover=0, powerW=0, sheetKg=0, oreKg=0, years=0, worth=0;     // worth: the power in the end, less for every year it takes to get there
};

/// What a people can in a year: what it knows by Choice.h (Year::skill) and which phenomena it has met by Phenomena.h (Tale). A template, for neither is needed to think.
template<class Turn, class Skills, class Tale> Can canOf(const Skills& skill, const Tale& tale, double year) {
    Can c; for (std::size_t i=0;i<c.skill.size();++i) c.skill[i]=double(skill[i]); c.mirrors=tale.knew(Turn::Mirror,year); c.drops=tale.knew(Turn::Drop,year); c.seams=tale.knew(Turn::Seam,year); c.frees=tale.knew(Turn::Free,year); c.leaves=tale.knew(Turn::Leaf,year); c.magnets=tale.knew(Turn::Induce,year) && tale.knew(Turn::Drive,year); return c;
}

/// Grams of the thinnest sheet they can make on a square metre: 0.3 of it with every level over the seventh.
inline double thinnest(const Can& c) { return c.thinnest>0 ? c.thinnest : 1000*dmath::exp(-1.2039728043*std::max(c.skill[std::size_t(Skill::Sky)]-7,0.)); }
/// What the wind of the star takes off a sheet, metres a year at 1 au: some hundredths of a nanometre, as reckoned for dust and moons.
/// Hard light is what a star has under 0.28 micrometres: a cool star has far less of it.
inline constexpr double kWear=2e-11, kLoose=.9, kSafe=4;      // kLoose: share of a round or a ball that is sheet and not gap; kSafe: a sheet bears so many times its pull

inline Design weighed(const Sun& sun, const Can& can, const Need& need, Stuff stuff, Way way, Bears bears, double grams, double au, double coldK) {
    Design d; d.stuff=stuff; d.way=way; const bool throws=way!=Way::Makes, back=way==Way::Throws; d.bears=bears; d.au=au; d.coldK=throws ? coldK : 0; const auto& m=kMatter[int(stuff)]; const auto& t=can.trait[std::size_t(stuff)]; const auto deny=[&](No n) { d.no=n; return d; };
    if (can.skill[std::size_t(m.skill)]<m.level) return deny(No::Unknown); const double sends=back ? t.throwsBack : t.bends, makes=t.turns*(stuff==Stuff::Living ? 1 : can.seams ? 1 : .2); if ((throws ? sends : makes)<=0) return deny(No::Idle);
    if (back ? !can.mirrors : throws ? !can.drops : stuff==Stuff::Living ? !can.leaves : !can.seams && !can.frees) return deny(No::Unknown);
    const double flux=sun.flux(au), r=au*kAu, v2=sun.gm/r, holds=sun.watts/(4*kPi*starswarm::kLight*sun.gm), takes=throws ? .5*(1-sends) : .9;      // holds: kg/m2 that black light bears
    // Light that is thrown aside and half back gives half of the kick of light that is thrown straight back; half of the facets throw it to one side, half to the other. Light that is bent goes on nearly as it came.
    const double kick=back ? 1+.5*t.throwsBack : throws ? 1-.9*sends : 2-takes; double kg=grams/1000; const double least=(throws ? t.filmM*(back ? 1. : kMatter[int(stuff)].dense>2000 ? 5. : 1.) : t.workM)*m.dense+t.skin;
    if (bears==Bears::Light) { if (std::max(kg,least)>holds*kick) return deny(No::Heavy); kg=holds*kick; }      // what is too light for it is made thicker until it hangs
    if (kg<least) return deny(No::Idle); d.push=holds*kick/kg; if (bears!=Bears::Light && d.push>=1) return deny(No::Heavy); d.gramsM2=kg*1000;
    // A thing that stands and is no stream bears itself like an arch: its stress is its weight times its radius, whatever its thickness.
    if (bears==Bears::Stiff && m.dense*v2*(1-d.push)>m.strong/kSafe) return deny(No::Breaks);
    if (bears==Bears::Stream) { bool metal=false; if (!can.magnets) return deny(No::NoMetal); for (int i=0;i<kStuffs;++i) metal=metal || (kMatter[i].leads && kMatter[i].shines && can.skill[std::size_t(kMatter[i].skill)]>=kMatter[i].level); if (!metal) return deny(No::NoMetal); d.stream=(1-d.push)/8; }      // three times as fast as a fall: eight parts of its own weight are over
    const double thick=(kg-t.skin)/m.dense+t.skin/2500, wear=kWear/(au*au); const double hard=t.bleach>0 ? sun.watts/starswarm::kSunW*dmath::exp(-14387.77/.28*(1/sun.kelvin-1/5772.))/(au*au*t.bleach) : 0; d.lasts=1/(1/m.lasts+hard+wear/std::max(thick-(least-t.skin)/m.dense-t.skin/2500,1e-15)); if (bears==Bears::Stream) d.lasts=1/(1/d.lasts+1/300.); if (d.lasts<1) return deny(No::Wears);
    // All that hangs or stands lies at one height. Rounds that fall need one each, a sheet wide: n rounds, each half a sheet over the radius of the light, so the depth is twice the light they stop.
    double cover=.29; for (int i=0;i<12;++i) {
        const double tau=-dmath::log(1-cover); d.depth=bears==Bears::Falls ? 2*tau/kLoose : 0; d.areas=bears==Bears::Light ? 1 : tau/cover*(1+d.depth+d.depth*d.depth/3);
        double leaves=0, turns=throws ? 0 : makes; for (int k=0;k<12;++k) { d.kelvin=std::sqrt(std::sqrt(flux*takes*(1-turns)/(kSigma*.9*(2-cover)))); if (!throws) turns=.5*(turns+std::clamp(makes*(1-.0003*(d.kelvin-300)),0.,.6)); } 
        // Works want motion, warmth and light, 6 : 3 : 1. Light serves the last two as it is; for motion it goes through an engine.
        if (throws) { const double engine=.6*(1-coldK/1200); turns=sends/(.6/engine+.4); leaves=.6*turns; d.coldM2=flux*(leaves/engine-leaves)/(2*.9*kSigma*coldK*coldK*coldK*coldK); } else { turns*=takes; leaves=turns; }
        d.turns=turns; const double most=std::min((1-need.keep)*.7/(1-leaves),.95); cover=std::min(most,need.wantW/(sun.watts*turns)); }
    if (d.kelvin>m.hotK) return deny(No::Hot); if (d.turns<=0) return deny(No::Idle); d.cover=cover; d.wattsM2=flux*d.turns;
    d.pieceM=std::sqrt(8*m.strong/kSafe/(3*m.dense)/v2)*r; const double light=4*kPi*r*r*cover, cold=std::max(10*grams,5.)/1000; d.sheetKg=light*(d.areas*kg*(1+d.stream)+d.coldM2*cold);
    const auto part=[&](Stuff s) { const auto& q=can.trait[std::size_t(s)]; return can.icy ? q.ice : q.rock; }; d.oreKg=light*(d.areas*(kg-t.skin)/part(stuff)+d.areas*t.skin/part(Stuff::Glass)+(d.areas*kg*d.stream+d.coldM2*cold)/part(Stuff::Iron))*(1+t.doubles/d.lasts);
    // Machines make machines until there are enough of them; a year of waiting counts by their patience. What wears out has to be made again, out of the same power.
    d.years=t.doubles*std::max(dmath::log(d.oreKg/need.startKg)/dmath::log(2.),0.); d.powerW=sun.watts*cover*d.turns-d.oreKg/d.lasts*(m.joule*part(stuff)+2e7)/starswarm::kYear; if (d.powerW<=0) return deny(No::Wears);
    d.worth=d.powerW*dmath::exp(-d.years/need.patience); return d;
}

/// Everything they could hang there: for every stuff, way and bearer the best of all thicknesses, distances and warmths of the cold side, the best of all first. Those that cannot be come last, each with what most often stood in its way.
inline std::vector<Design> think(const Sun& sun, const Can& can, const Need& need) {
    std::vector<Design> all; const double from=thinnest(can), near=3*sun.radiusM/kAu;
    for (int s=0;s<kStuffs;++s) for (int w=0;w<kWays;++w) for (int b=0;b<kBears;++b) {
        Design best; bool any=false; std::array<int,kNos> why{}; const double thin=std::max(from,.02); const Design first=weighed(sun,can,need,Stuff(s),Way(w),Bears(b),thin,1,500); if (first.no==No::Unknown || first.no==No::NoMetal) { best=first; all.push_back(best); continue; }
        for (double g=thin;g<=(Bears(b)==Bears::Light ? thin : std::max(thin*3,60.));g*=need.step) for (double au=near;au<4;au*=.5*(1+need.step)) for (double cold=350;cold<=(w ? 1000 : 350);cold+=50) {
            const Design d=weighed(sun,can,need,Stuff(s),Way(w),Bears(b),g,au,cold); if (d.no!=No::None) { ++why[std::size_t(d.no)]; continue; } if (!any || d.worth>best.worth) { best=d; any=true; } }
        if (!any) { best.stuff=Stuff(s); best.way=Way(w); best.bears=Bears(b); best.no=No(std::max_element(why.begin(),why.end())-why.begin()); } all.push_back(best);
    }
    std::stable_sort(all.begin(),all.end(),[](const Design& a, const Design& b) { return a.worth>b.worth; }); return all;
}

/// For a picture: where the sheets are once they stop so much of the light.
///
/// What falls or stands on a stream: rounds, one sheet wide, evenly over all leans. What hangs may choose its place, and the light of the planets goes out in one plane:
/// so it begins over both poles of the star, far from that plane, and spreads down from there. The cold plates of the engines turn their edges to the star and to
/// the planets: that is a flat ring in the plane, beyond the last sheet.
struct Laid {
    bool rounds=false, stands=false; double au=0, depth=0;       // the last round lies at au*(1+depth)
    int count=0; double built=1, half=0;                         // rounds, how much of the last is there, half of the width of a sheet seen from the star, radians
    double sine=1;                                               // sheets hang where the sine of the height over the plane is above it
    double coldFrom=0, coldTo=0, coldK=0, turnDays=0;            // au; days of a round at au
};
inline Laid laid(const Design& d, const Sun& sun, double cover) {
    Laid o; if (d.no!=No::None || cover<=0) return o; cover=std::min(cover,.95); o.au=d.au; o.rounds=d.bears!=Bears::Light; o.stands=d.bears==Bears::Stream; const double r=d.au*kAu, tau=-dmath::log(1-cover); o.half=std::min(.5*d.pieceM/r,.2);
    if (o.rounds) { const double n=tau/(o.half*kLoose); o.count=std::max(int(std::ceil(n)),1); o.built=std::clamp(n-(o.count-1),0.,1.); o.depth=o.stands ? 0 : 2*tau/kLoose; } else o.sine=std::max(1-cover/kLoose,0.);
    if (d.coldM2>0) { const double from=1.1*(1+(d.bears==Bears::Falls ? 2*.34/kLoose : 0)); o.coldFrom=d.au*from; o.coldTo=d.au*std::sqrt(from*from+4*d.coldM2*cover/kLoose); o.coldK=d.coldK; }        // .34: the most light that is ever stopped here, as a depth: the ring is not moved when rounds are added
    if (!o.stands && o.rounds) o.turnDays=2*kPi*std::sqrt(r*r*r/(sun.gm*std::max(1-d.push,1e-6)))/86400; return o;
}
}

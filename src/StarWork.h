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
enum class No : std::uint8_t { None, Unknown, Idle, Hot, Breaks, NoMetal, Heavy, Wears, NoMatter }; inline constexpr int kNos=9;
inline constexpr std::array<Said,kNos> kNoSaid{{{"можно","can be"},{"не умеют делать","they cannot make it"},{"ничего не даёт из света","makes nothing of light"},{"не терпит жара","does not bear the heat"},{"рвётся под своим весом","breaks under its own weight"},{"нет металла для потока","no metal for a stream"},{"тяжело, свет не удержит","too heavy for light to hold"},{"стирается быстрее, чем окупится","worn away too soon"},{"не из чего","nothing to make it of"}}};

/// What a stuff is good for as a sheet at a star. turns: share of the light that a sheet of it makes into current at 300 K, by itself; workM: metres it must be thick for that; throwsBack: share of the light it reflects when polished or silvered;
/// bends: share that goes through where it wants to be, thrown aside by drops or ridges in the sheet; filmM: metres it must be thick for that; ice, rock: share of an icy or a rocky body that can become it; doubles: years in which machines that live off it make their own weight; bleach: years in which the hard light of the Sun at 1 au clouds and cracks it, 0: it does not; skin: kg/m2 of glass without which its water is gone in minutes, for a living film, which it also keeps from the hard light; it grows faster than machines do, but its skin does not. All are estimates.
struct Trait { double turns, workM, throwsBack, bends, filmM, ice, rock, doubles, bleach, skin; };
inline constexpr std::array<Trait,kStuffs> kTraits{{{0,0,0,0,0,.3,.5,4,0,0},{.12,1.5e-6,0,.75,2e-6,.07,.001,4,0,.005},{.15,.5e-6,0,.8,1.5e-6,.035,.0006,4,10,0},{0,0,.6,0,40e-9,.09,.25,4,0,0},{.25,1e-6,.92,.9,300e-9,.35,.6,4,0,0},{0,0,.9,0,40e-9,.05,.10,4,0,0},{.20,.2e-6,0,0,0,.03,.0005,6,0,0}}};

struct Can { std::array<double,weigh::kSkills> skill{}; std::vector<starswarm::Body> bodies; double thinnest=0; bool mirrors=true, drops=true, seams=true, frees=true, leaves=true, magnets=true; double bursts=0, feeds=0; std::array<Trait,kStuffs> trait=kTraits; };        // feeds: joules for a kilogram of nitrogen out of the air, 0: they cannot; bursts: joules a year of work gives at one blow, out of nuclei, 0: they do not know how; mirrors, drops: they know how these gather light; seams: that light drives a current across a seam of two stuffs; frees: that it knocks charge out of a stuff, which gives a fifth of that; leaves: what living leaves do; magnets: that a moving magnet and a current drive each other. bodies: what may be dug, without the worlds that are lived on; thinnest: g/m2, 0: from what they know of the sky, as in Choice.h
struct Need { double patience=25, wantW=1e30, keep=.7, startKg=1e12, step=1.12, homeM2=1.28e14; };          // step: from one thickness to the next that is tried, distances go by half of it; keep: share of the light that must stay for their planet while the works are small; homeM2: what their planet catches light with: works that give fifty times that light send it back with mirrors, for that is cheaper than to stop; startKg: the first machines
struct Design {
    No no=No::None; Bears bears=Bears::Falls; Stuff stuff=Stuff::Iron; Way way=Way::Makes;
    double gramsM2=0, au=0, kelvin=0, coldK=0;      // coldK: the engine sheds its waste heat at it; 0: no engine
    double push=0, stream=0;                        // push of light against the pull of the star; metal in the stream against the weight of the sheets
    double turns=0, wattsM2=0, lasts=0;             // share of the light that becomes power; W of a square metre of light; years
    double doubles=4, pieceM=0, depth=0, areas=0;              // doubles: years in which its machines make their own weight; how large one sheet can be before the tide tears it; how far out the last round lies against the first, less one; m2 of sheet for one m2 of light it stops
    double coldM2=0;                                // m2 of cold plates for one m2 of light
    double cover=0, powerW=0, sheetKg=0, oreKg=0, digKgS=0, stock=0, runsOut=0, fades=0, years=0, worth=0;     // sheetKg: all that is hung there, with the machines that keep it whole; oreKg: what is dug for it; digKgS: the most that can leave the bodies in a second; stock: share of what they hold of the scarcest stuff that it takes; runsOut: years until the wind has carried off all there is to mend it with; fades: years in which, after that, the wind takes the rest down to a third; worth: the power over the years, a year of waiting counted by their patience
};

/// What a people can in a year: what it knows by Choice.h (Year::skill) and which phenomena it has met by Phenomena.h (Tale). A template, for neither is needed to think.
template<class Turn, class Skills, class Tale> Can canOf(const Skills& skill, const Tale& tale, double year) {
    Can c; for (std::size_t i=0;i<c.skill.size();++i) c.skill[i]=double(skill[i]); c.mirrors=tale.knew(Turn::Mirror,year); c.drops=tale.knew(Turn::Drop,year); c.seams=tale.knew(Turn::Seam,year); c.frees=tale.knew(Turn::Free,year); c.leaves=tale.knew(Turn::Leaf,year); c.magnets=tale.knew(Turn::Induce,year) && tale.knew(Turn::Drive,year); return c;
}

/// Grams of the thinnest sheet they can make on a square metre: 0.3 of it with every level over the seventh.
inline double thinnest(const Can& c) { return c.thinnest>0 ? c.thinnest : 1000*dmath::exp(-1.2039728043*std::max(c.skill[std::size_t(Skill::Sky)]-7,0.)); }
inline double stockAll(const Can& c) { double o=0; for (const auto& b:c.bodies) o+=.9*b.mass(); return o; }
/// What can be had of a stuff, kg, and how fast, kg/s. The bodies are hot from the work: a kilogram lifted leaves as much heat behind as it takes to lift it, and crushing the ore some more; their ground must not get hotter than machines bear, 600 K.
struct Stock { double kg=0, kgS=0; };
inline Stock stockOf(const Can& c, Stuff s) {
    Stock o; const auto& t=c.trait[std::size_t(s)]; for (const auto& b:c.bodies) if (const double part=b.icy ? t.ice : t.rock;part>0) { o.kg+=.9*b.mass()*part; o.kgS+=4*kPi*b.radiusM*b.radiusM*.9*kSigma*600.*600*600*600/(b.liftJkg()+2e5/part); } return o;
}
/// Years until machines that make machines have made so much: at first twice as much in every `doubles` years, then as fast as the bodies can be dug.
inline double yearsFor(double kg, double startKg, double doubles, double kgS) {
    if (kg<=startKg) return 0; const double rate=kgS*starswarm::kYear, turn=std::max(rate*doubles/dmath::log(2.),startKg); return kg<=turn ? doubles*dmath::log(kg/startKg)/dmath::log(2.) : doubles*dmath::log(turn/startKg)/dmath::log(2.)+(kg-turn)/rate;
}
inline double madeIn(double years, double startKg, double doubles, double kgS) {
    const double rate=kgS*starswarm::kYear, turn=std::max(rate*doubles/dmath::log(2.),startKg), first=doubles*dmath::log(turn/startKg)/dmath::log(2.); return years<=first ? startKg*dmath::exp(years/doubles*dmath::log(2.)) : turn+(years-first)*rate;
}

/// What the wind of the star takes off a sheet, metres a year at 1 au: some hundredths of a nanometre, as reckoned for dust and moons.
/// Hard light is what a star has under 0.28 micrometres: a cool star has far less of it.
inline constexpr double kWear=2e-11, kLoose=.9, kSafe=4, kMost=.88;      // kLoose: share of a round or a ball that is sheet and not gap; kSafe: a sheet bears so many times its pull; kMost: more of the light is never stopped, for a ball of sheets has gaps and rounds stand in one another's shade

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
    const double lightAll=4*kPi*r*r, cold=std::max(10*grams,5.)/1000; const Stock own=stockOf(can,stuff), skin=stockOf(can,Stuff::Glass), iron=stockOf(can,Stuff::Iron); if (own.kg<=0 || (throws && iron.kg<=0)) return deny(No::NoMatter);
    double cover=.29, lost=0; for (int i=0;i<12;++i) {
        d.depth=bears==Bears::Falls ? -2*dmath::log(1-cover)/kLoose : 0; d.areas=bears==Bears::Light ? 1 : -dmath::log(1-cover)/cover*(1+d.depth+d.depth*d.depth/3);
        double leaves=0, turns=throws ? 0 : makes; for (int k=0;k<12;++k) { d.kelvin=std::sqrt(std::sqrt(flux*takes*(1-turns)/(kSigma*.9*(2-cover)))); if (!throws) turns=.5*(turns+std::clamp(makes*(1-.0003*(d.kelvin-300)),0.,.6)); }
        // Works want motion, warmth and light, 6 : 3 : 1. Light serves the last two as it is; for motion it goes through an engine.
        if (throws) { const double engine=.6*(1-coldK/1200); turns=sends/(.6/engine+.4); leaves=.6*turns; d.coldM2=flux*(leaves/engine-leaves)/(2*.9*kSigma*coldK*coldK*coldK*coldK); } else { turns*=takes; leaves=turns; }
        // How much of the light: what their planet can do without, what they want, and what there is to make it of.
        const double sheets=lightAll*d.areas*(kg-t.skin), skins=lightAll*d.areas*t.skin, metal=lightAll*(d.areas*kg*d.stream+d.coldM2*cold); double full=sheets/own.kg; if (skins>0) full+=skins/skin.kg; if (metal>0) full+=metal/iron.kg; d.stock=full;
        // Of a worn sheet nearly all is made into a new one; what the wind took is gone, and that has to be dug. No more is hung than half of the digging keeps up.
        lost=(lightAll*d.areas*wear*(t.skin>0 ? 2500 : m.dense)+.02*(sheets+skins)/d.lasts+.02*metal/40)/starswarm::kYear; const double dug=lost/std::min(own.kgS,metal>0 ? iron.kgS : own.kgS);
        d.turns=turns; const double small=need.keep>0 ? std::min((1-need.keep)*.7/(1-leaves),kMost) : kMost, most=sun.watts*turns*std::min(small,need.wantW/(sun.watts*turns))>50*flux*need.homeM2*au*au ? kMost : small; const double next=std::min({most,need.wantW/(sun.watts*turns),.9/std::max(full,1e-30),.5/std::max(dug,1e-30)}); cover=i<4 ? next : .5*(cover+next); }
    if (d.kelvin>m.hotK) return deny(No::Hot); if (d.turns<=0) return deny(No::Idle); d.cover=cover; d.stock*=cover; d.wattsM2=flux*d.turns; const double light=lightAll*cover;
    d.pieceM=std::sqrt(8*m.strong/kSafe/(3*m.dense)/v2)*r; d.sheetKg=light*(d.areas*kg*(1+d.stream)+d.coldM2*cold);
    // The mean part of what is dug that is of use, and the mean of how fast each can be had: all bodies work for one stuff at a time.
    const double all=own.kg>0 ? stockAll(can) : 0, ofOwn=light*d.areas*(kg-t.skin), ofSkin=light*d.areas*t.skin, ofIron=d.sheetKg-ofOwn-ofSkin; d.oreKg=all*(ofOwn/own.kg+(ofSkin>0 ? ofSkin/skin.kg : 0)+(ofIron>0 ? ofIron/iron.kg : 0)); d.digKgS=d.sheetKg/(ofOwn/own.kgS+(ofSkin>0 ? ofSkin/skin.kgS : 0)+(ofIron>0 ? ofIron/iron.kgS : 0));
    // What wears out has to be made again out of the same power, and by machines that stay for good: they make their own weight in `doubles` years.
    const double worn=(ofOwn+ofSkin)/d.lasts+ofIron/40, gone=lost*cover, builders=worn*t.doubles; d.sheetKg+=builders; if (need.keep>0 && cover>(1-need.keep)) d.sheetKg+=2*need.homeM2*kg; d.doubles=t.doubles; d.digKgS-=gone; if (d.digKgS<=0) return deny(No::Wears); d.runsOut=(1/std::max(d.stock,1e-30)-1)*d.sheetKg/std::max(gone*starswarm::kYear,1e-30); d.fades=d.sheetKg/std::max(gone*starswarm::kYear,1e-30); d.years=yearsFor(d.sheetKg,need.startKg,t.doubles,d.digKgS); d.powerW=sun.watts*cover*d.turns-worn*(m.joule+2e7)/starswarm::kYear; if (d.powerW<=0) return deny(No::Wears);
    // It gives as it grows: nothing while machines make machines, then more by as much every year until it is whole.
    const double first=yearsFor(std::min(d.sheetKg,d.digKgS*starswarm::kYear*t.doubles/dmath::log(2.)),need.startKg,t.doubles,d.digKgS), ramp=std::max(d.years-first,1e-6)/need.patience; d.worth=d.powerW*dmath::exp(-first/need.patience)*(1-dmath::exp(-ramp))/ramp; return d;
}

/// Everything they could hang there: for every stuff, way and bearer the best of all thicknesses, distances and warmths of the cold side, the best of all first. Those that cannot be come last, each with what most often stood in its way.
inline std::vector<Design> think(const Sun& sun, const Can& can, const Need& need) {
    std::vector<Design> all; const double from=thinnest(can), near=std::max(3*sun.radiusM/kAu,1e-5);
    for (int s=0;s<kStuffs;++s) for (int w=0;w<kWays;++w) for (int b=0;b<kBears;++b) {
        Design best; bool any=false; std::array<int,kNos> why{}; const double thin=std::max(from,.02); const Design first=weighed(sun,can,need,Stuff(s),Way(w),Bears(b),thin,1,500); if (first.no==No::Unknown || first.no==No::NoMetal || first.no==No::NoMatter) { best=first; all.push_back(best); continue; }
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
    if (d.coldM2>0) { const double from=1.1*(1+(d.bears==Bears::Falls ? -2*dmath::log(1-std::min(std::max(d.cover,cover),kMost))/kLoose : 0)); o.coldFrom=d.au*from; o.coldTo=d.au*std::sqrt(from*from+4*d.coldM2*cover/kLoose); o.coldK=d.coldK; }        // beyond the last round that will ever be added: the ring is not moved
    if (!o.stands && o.rounds) o.turnDays=2*kPi*std::sqrt(r*r*r/(sun.gm*std::max(1-d.push,1e-6)))/86400; return o;
}

/// The share of the light that is stopped so many years after the first machines came, the warmth at which it leaves as heat, and what it is made of, kg.
struct Cover { double share=0, heatK=0, kg=0; };
inline Cover coverIn(const Design& d, const Need& need, double years) {
    Cover o; if (d.no!=No::None || years<0) return o; const double kg=std::min(madeIn(years,need.startKg,d.doubles,d.digKgS),d.sheetKg); o.kg=kg;
    // Later rounds lie farther out and take more: the share is found from the matter.
    const auto takes=[&](double c) { if (d.bears!=Bears::Falls) return c/d.cover; const auto m2=[&](double q) { const double tau=-dmath::log(1-q), deep=2*tau/kLoose; return tau*(1+deep+deep*deep/3); }; const double sheets=d.areas/(d.areas+d.coldM2*std::max(10*d.gramsM2,5.)/d.gramsM2); return sheets*m2(c)/m2(d.cover)+(1-sheets)*c/d.cover; };
    double a=0, b=d.cover; for (int i=0;i<40;++i) { const double c=.5*(a+b); (takes(c)*d.sheetKg<kg ? a : b)=c; } o.share=.5*(a+b); if (kg>=d.sheetKg) o.share=d.cover;
    // When nothing is left to mend it with the wind takes it sheet by sheet, the slower the less there is: the star comes back.
    if (const double over=years-d.years-d.runsOut;over>0) { const double left=over<20*d.fades ? dmath::exp(-over/d.fades) : 0; o.share*=left; o.kg*=left; }
    // Half of the waste of works goes from their cold plates, all else from the sheets and from whoever uses the light, at about the warmth of a room.
    const double hot=d.coldM2>0 ? .5 : 0; o.heatK=hot*d.coldK+(1-hot)*(d.way==Way::Makes ? d.kelvin : 300); return o;
}
/// A star of the main sequence by its light, in suns.
inline Sun sunBy(double suns) { const double m=suns<.033 ? dmath::exp(dmath::log(suns/.23)/2.3) : suns<16 ? dmath::exp(dmath::log(suns)/4) : dmath::exp(dmath::log(suns/1.5)/3.5); const double radius=m<1 ? dmath::exp(.8*dmath::log(m)) : dmath::exp(.57*dmath::log(m)), kelvin=5772*std::sqrt(std::sqrt(suns/(radius*radius))); return starswarm::sunOf(kelvin,radius,m); }
/// What may be dug in a system nobody has looked at: moons of ice and small rocks as about the Sun, in the measure of the mass of the star; where no world lives, its rocky planets as well, one of them of the kind larger than the Earth that every second star has. An estimate.
inline std::vector<starswarm::Body> bodiesBy(double starMass, bool living) {
    std::vector<starswarm::Body> o; const auto put=[&](int many, double km, double g, bool icy, double well) { for (int i=0;i<many;++i) o.push_back({km*1000*dmath::exp(dmath::log(starMass)/3),g,icy,well}); }; put(6,900,.8,true,1.5e7); put(8,500,.5,true,1e7); put(3,350,.25,false,0); if (!living) { put(1,2440,3.7,false,0); put(1,3390,3.7,false,0); put(1,9500,14,false,0); } return o;
}
/// For a map of many stars: a people that can so much came to a star of so much light, in suns, so many years ago. living: there is a world with life of its own, which keeps its light. Slow, some tenths of a second: ask once for a kind of star and use coverIn() of the design for every year.
inline Design designFor(Can can, Need need, double suns, bool living) { const Sun sun=sunBy(suns); can.bodies=bodiesBy(sun.gm/starswarm::kSunGM,living); if (!living) need.keep=0; need.step=std::max(need.step,1.25); return think(sun,can,need)[0]; }
inline Cover cover(const Can& can, const Need& need, double suns, bool living, double years) { return coverIn(designFor(can,need,suns,living),need,years); }
}

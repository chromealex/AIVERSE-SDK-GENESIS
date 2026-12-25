#pragma once
// GENESIS, engines that a people comes to by itself. There is no list of engines: an engine is force from somewhere (Store) that a phenomenon (Push) turns into the pace of
// something thrown back (Thrown), or a push against what is there already: light, the wind of a star, the field or the air of a planet. All that fit together are gone through;
// pace, pull and heat follow from energy and momentum, and a people has only those whose phenomena it has met and whose stuffs it can make.
//
//   const auto all=thrust::engines(home,story,year,seed);      // or engines(tale,home,story,year) when the Tale of Phenomena.h is there already
//   all[i].exhaust, .wattsPerKg, .thrustPerKg, .efficiency, .fuelJkg, .fuelWork, .no, .proof
//
// Never more jet than force: exhaust^2/2 is at most fuelJkg*efficiency, and nothing pushes itself without throwing or leaning on something, so there is no engine without recoil and none
// that bends space: that would take negative energy, which nobody has. `proof` says whether we have flown the phenomenon, only tried it, or know it from physics alone.
// Paces are physics; what an engine weighs is an estimate, for what was never built good to a factor of ten (docs/engines.md). No engine code, no files, no chance.
#include "Phenomena.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::thrust {
using nation::Said; using weigh::Skill;
constexpr double kC=299792458, kGas=8.314462, kU=1.66054e-27, kE=1.602177e-19;

enum class From : std::uint8_t { Own, Star, Beam, Around };       // force out of its own fuel; the light of its star; a beam from home; what is about it
enum class Proof : std::uint8_t { Flown, Tried, Physics };        // on the Earth of today
inline constexpr std::array<Said,3> kProofSaid{{{"летало","has flown"},{"испытано на земле","tried on the ground"},{"известно только физике","known to physics alone"}}};

/// How a push comes about.
enum class Push : std::uint8_t { Nozzle, Field, Cross, Coil, Bounce, Glow, Flash, Shards, Wind, Wire, Scoop }; inline constexpr int kPushes=11;
struct Way { Said name; Proof proof; int fine, heat, reckon, sky; };
// GIVEN(pushes): eleven ways of pushing; to come out of what a field, a gas and a mass can do.
inline constexpr std::array<Way,kPushes> kPush{{
    {{"горячий газ рвётся в узкое горло","hot gas rushes out of a narrow throat"},Proof::Flown,6,5,4,5},
    {{"поле разгоняет заряженное","a field speeds up what is charged"},Proof::Flown,8,4,7,7},
    {{"ток поперёк магнита гонит плазму","a current across a magnet drives plasma"},Proof::Flown,9,7,8,8},
    {{"катушки бросают крупинки","coils throw grains"},Proof::Tried,8,6,7,7},
    {{"свет отскакивает от полотна","light bounces off a sheet"},Proof::Flown,7,0,8,8},
    {{"само свечение толкает назад","the glow itself pushes back"},Proof::Physics,10,9,9,10},
    {{"вспышки толкают плазму в магнитное горло","flashes drive plasma into a magnetic throat"},Proof::Physics,11,10,11,11},
    {{"осколки ядер вылетают сами","shards of nuclei fly out by themselves"},Proof::Physics,10,9,9,10},
    {{"ветер звезды упирается в поле","the wind of the star leans on a field"},Proof::Physics,9,5,8,10},
    {{"ток в длинной нити отталкивается от поля планеты","current in a long thread pushes off the field of the planet"},Proof::Tried,8,4,8,8},
    {{"встречный воздух греют и бросают назад","air met on the way is heated and thrown back"},Proof::Flown,8,7,7,6}}};

/// Where the force comes from. joule: in a kilogram that takes part; heat: it comes as heat.
enum class Store : std::uint8_t { Bond, Star, Beam, Split, Fuse, Pair }; inline constexpr int kStores=6;
struct Hoard { Said name; double joule; Proof proof; int heat, fine, reckon; };
// GIVEN(stores): six stores of force, and below six fuels and eight things to throw; to come out of the stuffs of the planet.
inline constexpr std::array<Hoard,kStores> kStore{{
    {{"соединение веществ","a union of stuffs"},0,Proof::Flown,3,3,0},{{"свет звезды","light of the star"},0,Proof::Flown,3,5,3},{{"луч из дома","a beam from home"},0,Proof::Tried,6,9,9},
    {{"распад ядер","splitting of nuclei"},8.2e13,Proof::Tried,8,8,8},{{"слияние ядер","fusion of nuclei"},3.4e14,Proof::Physics,11,11,11},{{"встреча вещества с антивеществом","matter meeting antimatter"},8.98755e16,Proof::Physics,12,12,12}}};
/// Unions of stuffs: joule in a kilogram of both; share that becomes pace in a good throat; tank: kg for a kg.
struct Bond { Said name; double joule, share, work, tank; int fine; bool living, metal; };
inline constexpr std::array<Bond,6> kBond{{{{"порошок, что горит без воздуха","a powder that burns without air"},3e6,.35,.0004,.12,3,false,false},{{"спирт из сока и жидкий кислород","spirit of sap and liquid oxygen"},8.6e6,.55,.0005,.06,6,true,false},{{"масло и жидкий кислород","oil and liquid oxygen"},9.9e6,.58,.0005,.05,7,false,false},
    {{"газ гниения и жидкий кислород","gas of rot and liquid oxygen"},1e7,.67,.0005,.06,7,true,false},{{"водород и кислород из воды","hydrogen and oxygen out of water"},1.33e7,.75,.0012,.13,8,false,false},{{"лёгкий металл и кислород","light metal and oxygen"},1.6e7,.25,.003,.05,8,false,true}}};
/// What can be thrown. u: mass of one piece; eV: to charge it; cp: J/kg/K when hot, 0: does not make a gas to speak of; work: for a kilogram by hand; hot: it bears no more than that without eating the wall.
struct Thrown { Said name; double u, eV, cp, work, tank; Proof proof; };
inline constexpr std::array<Thrown,8> kThrown{{{{"вода","water"},18,220,3600,.00002,.03,Proof::Flown},{{"водород","hydrogen"},2,160,16500,.002,.16,Proof::Flown},{{"тяжёлый газ из воздуха","heavy gas out of the air"},131,170,0,.4,.1,Proof::Flown},{{"лёгкий газ из воздуха","light gas out of the air"},40,190,520,.003,.12,Proof::Flown},
    {{"летучий металл","a metal that boils"},65,140,0,.01,.02,Proof::Flown},{{"сажа","soot"},720,120,0,.05,.02,Proof::Tried},{{"заряженные капли","charged drops"},6000,40,0,.002,.03,Proof::Flown},{{"каменная пыль","dust of rock"},1e9,0,0,.0004,.02,Proof::Physics}}};

/// exhaust: m/s, 0: nothing is thrown; wattsPerKg: jet a kilogram of engine gives; thrustPerKg: most pull, N/kg; efficiency: share of the force that is in the jet; fuelJkg: in a kilogram of what is thrown, 0: the force comes from elsewhere; fuelWork: work a year for that
/// kilogram, as in Weigh.h; tank: kg for a kg; sheetKgM2, hotK: of a sheet in the light; powerHeat: it wants heat, not current; no: why not, nullptr: they have it.
struct Engine {
    int id=0; std::string ru, en; Push push=Push::Nozzle; Store store=Store::Bond; double exhaust=0, wattsPerKg=0, thrustPerKg=0, efficiency=0, fuelJkg=0, fuelWork=0, tank=0, sheetKgM2=0, hotK=0; bool powerHeat=false; From from=From::Own;
    std::array<std::int8_t,weigh::kSkills> asks{}; const Said* no=nullptr; Proof proof=Proof::Flown;
};
namespace why { inline constexpr Said learn{"пока не умеют","not known yet"}, met{"этого явления они ещё не встречали","they have not met this yet"}, stuff{"нет нужного вещества","no stuff for it"}, field{"у планеты нет магнитного поля","the planet has no magnetic field"}, air{"воздух слишком редкий","the air is too thin"}, coil{"не из чего сделать магнит","nothing to make a magnet of"}, thin{"полотно ещё слишком тяжёлое","the sheet is still too heavy"}; }

/// What a hot gas reaches when it widens into nothing. Water and hydrogen fall apart at great heat and carry more; that is left out.
inline double throat(double cp, double hotK) { return std::sqrt(2*cp*hotK*.82); }
/// Share of the force that ends as pace when every piece has to be charged first.
inline double charged(const Thrown& t, double v) { const double eV=.5*t.u*kU*v*v/kE; return .9*eV/(eV+t.eV); }

inline std::vector<Engine> engines(const phenomena::Tale& tale, const choice::Home& home, const choice::Story& story, double year) {
    using phenomena::Turn; using phenomena::Body; using choice::detail::pow; std::vector<Engine> out; const auto& g=home.ground; const auto purse=choice::purse(story,year,home.folk); const auto knew=[&](Turn t) { return tale.knew(t,year); };
    const choice::Year* now=nullptr; for (const auto& y:story.years) if (y.year<=year) now=&y; if (!now) return out; const bool away=now->away>1 || now->awayW>1; double craft=0; for (double v:purse.skill) craft=std::max(craft,v);
    phenomena::State s=tale.last; for (int i=0;i<phenomena::kTurns;++i) s.known[std::size_t(i)]=knew(Turn(i)); s.craft=craft; s.watts=purse.watts; const phenomena::detail::Shop shop(s); const auto has=[&](Body b) { return shop.of(b)>0; };
    const bool wire=has(Body::Copper) || has(Body::Light) || has(Body::Carbon) || (away && craft>=9), magnet=(has(Body::Iron) && (has(Body::Copper) || has(Body::Light))) || (away && craft>=9), current=knew(Turn::Rub) || knew(Turn::Induce) || knew(Turn::Eel) || knew(Turn::Free), fire=knew(Turn::SwellHot) || knew(Turn::Swell), bowl=knew(Turn::Mirror) || knew(Turn::Drop), metal=has(Body::Iron) || has(Body::Copper) || has(Body::Light) || away;
    // The hottest wall: without oxygen about it carbon stands what melts all else.
    double wall=metal ? 1300 : 1200; if (has(Body::Carbon) || (g.lights && g.fuel>.1 && craft>=7)) wall=craft>=9 ? 2700 : 2200;
    // Work for a joule: at home, or with those who live in the light of the star, whichever is cheaper.
    double joule=purse.jouleWork; if (now->away>1) joule=std::min(joule,choice::detail::handMore(now->awayW/now->away,home.folk.enough)/choice::detail::kYearS); const double cheap=std::max(pow(.7,std::max(craft-7,0.)),.05), better=std::min(pow(1.35,std::max(craft-8,0.)),8.);
    const double ore=metals::kYear/3000; metals::World w; w.gravityG=g.gravityG; w.radiusM=g.radius; w.ageGyr=g.ageGyr; w.iron=g.iron; w.rust=g.rust; w.heat=g.heat; w.rainMm=g.rainMm; w.warmC=g.warmC; w.seaShare=g.sea; w.oxygenPa=g.airPa*g.oxygenPermille/1000; w.flux=g.flux; w.seed=tale.seed; const auto uranium=metals::lode(w)[std::size_t(metals::Metal::Uranium)];

    const auto add=[&](Push p, Store e, int what, int step, const std::string& ru, const std::string& en, Proof proof) -> Engine& {
        Engine q; q.id=((int(p)*8+int(e))*10+what)*10+step; q.push=p; q.store=e; const auto& a=kPush[std::size_t(p)]; const auto& b=kStore[std::size_t(e)]; q.ru=std::string(b.name.ru)+": "+a.name.ru+(ru.empty() ? "" : " ("+ru+")"); q.en=std::string(b.name.en)+": "+a.name.en+(en.empty() ? "" : " ("+en+")"); q.proof=std::max({a.proof,b.proof,proof}); q.from=e==Store::Star ? From::Star : e==Store::Beam ? From::Beam : From::Own;
        q.asks[std::size_t(Skill::Heat)]=std::int8_t(std::max(a.heat,b.heat)); q.asks[std::size_t(Skill::Fine)]=std::int8_t(std::max(a.fine,b.fine)); q.asks[std::size_t(Skill::Reckon)]=std::int8_t(std::max(a.reckon,b.reckon)); q.asks[std::size_t(Skill::Sky)]=std::int8_t(a.sky);
        // Asked of their finest craft, as in Phenomena.h: whoever is that far learns the rest for it. But the sky has to be known itself.
        for (int i=0;i<weigh::kSkills;++i) if (q.asks[std::size_t(i)]>(i==int(Skill::Sky) ? purse.skill[std::size_t(i)] : craft)+1e-9) q.no=&why::learn; if (e==Store::Split && !uranium.lies && !away) q.no=&why::stuff; if ((e==Store::Star || e==Store::Beam) && p!=Push::Bounce && !bowl && !knew(Turn::Free) && !knew(Turn::Leaf)) q.no=&why::met; out.push_back(std::move(q)); return out.back();
    };
    const auto deny=[](Engine& q, bool bad, const Said& no) { if (bad && (!q.no || q.no==&why::learn)) q.no=&no; }; const auto last=[](Engine& q) { q.thrustPerKg=std::min(q.thrustPerKg>0 ? q.thrustPerKg : 1e30,q.exhaust>0 ? 2*q.wattsPerKg/q.exhaust : 1e30); };

    // 1. Two stuffs that unite: the heat is in what is thrown, and the wall is cooled by it.
    for (int i=0;i<int(kBond.size());++i) { const auto& b=kBond[std::size_t(i)]; auto& q=add(Push::Nozzle,Store::Bond,i,0,b.name.ru,b.name.en,b.metal ? Proof::Tried : Proof::Flown); q.fuelJkg=b.joule; q.efficiency=b.share; q.exhaust=std::sqrt(2*b.joule*b.share); q.fuelWork=b.work*cheap*4+b.joule*2.5*joule; q.tank=b.tank; q.powerHeat=true; q.thrustPerKg=i==0 ? 300 : 100+110*std::clamp(craft-4,0.,8.); q.wattsPerKg=q.thrustPerKg*q.exhaust/2;
        const auto f=std::int8_t(b.fine); auto& a=q.asks[std::size_t(Skill::Fine)]; a=i==0 ? f : std::max(a,f); if (i==0) { q.asks[std::size_t(Skill::Heat)]=3; q.asks[std::size_t(Skill::Reckon)]=1; q.asks[std::size_t(Skill::Sky)]=0; q.no=craft<3 ? &why::learn : nullptr; } deny(q,!fire && !(i==0 && knew(Turn::Burn)),why::met); deny(q,b.living && g.grow<.05,why::stuff); deny(q,b.metal && !has(Body::Light),why::stuff); deny(q,i==4 && !(current && knew(Turn::Split)),why::met); deny(q,i==2 && !g.coal && g.grow<.3,why::stuff); }
    // 2. A gas heated through a wall: by light of the star, by a beam, by splitting nuclei. No hotter than the wall.
    for (Store e:{Store::Star,Store::Beam,Store::Split}) for (int k=0;k<4;++k) { const auto& t=kThrown[std::size_t(k)]; if (t.cp<=0 || k==3) continue; const double T=k==0 ? std::min(wall,1700.) : wall;      // steam eats carbon
        auto& q=add(Push::Nozzle,e,k,1,t.name.ru,t.name.en,e==Store::Star ? Proof::Tried : t.proof); q.exhaust=throat(t.cp,T); q.hotK=T; q.efficiency=e==Store::Split ? .8 : .7; q.powerHeat=true; q.tank=t.tank; q.fuelWork=t.work*cheap; q.wattsPerKg=(e==Store::Split ? 1.2e5 : 5e4)*better; q.thrustPerKg=e==Store::Split ? 60 : 30; if (e==Store::Split) { q.fuelWork+=q.exhaust*q.exhaust/2/q.efficiency/8.2e13/.3*uranium.work*ore; q.fuelJkg=q.exhaust*q.exhaust/2/q.efficiency; } deny(q,!fire,why::met); last(q); }
    // 3. Charged things in a field, plasma across a magnet, grains out of coils: they take current, wherever it is from. With nuclei aboard the engine carries its own works.
    constexpr double paces[]{1.5e4,3e4,6e4,1.2e5,3e5,1e6};
    for (Store e:{Store::Star,Store::Beam,Store::Split,Store::Fuse}) { const double works=e==Store::Split ? 60*better : e==Store::Fuse ? 400*better : 1e30;
        for (int k=0;k<8;++k) for (int v=0;v<6;++v) { const auto& t=kThrown[std::size_t(k)]; const double pace=paces[v]; if (k==7) continue; const double volts=.5*t.u*kU*pace*pace/kE; if (volts<250 || volts>3e4*(1+std::max(craft-9,0.))) continue;      // slower and the pieces crowd each other out of the field; faster and no gap holds the tension
            auto& q=add(Push::Field,e,k,v,t.name.ru,t.name.en,t.proof); q.exhaust=pace; q.efficiency=charged(t,pace); q.tank=t.tank; q.fuelWork=(k==2 ? t.work*std::max(cheap,.3) : t.work*cheap); const double own=700*better*(magnet ? 1 : .5)*std::sqrt(pace/3e4); q.wattsPerKg=1/(1/own+1/(works*q.efficiency)); deny(q,!current || !(knew(Turn::Pull) || knew(Turn::Induce)),why::met); deny(q,!wire,why::stuff); deny(q,k==4 && !metal,why::stuff); if (pace>6e4 || k==1) q.proof=std::max(q.proof,Proof::Tried); last(q); }
        for (int k=0;k<4;++k) for (int v=1;v<5;++v) { const auto& t=kThrown[std::size_t(k)]; if (k==2) continue; auto& q=add(Push::Cross,e,k,v,t.name.ru,t.name.en,Proof::Tried); q.exhaust=paces[v]; q.efficiency=.62*charged(t,paces[v])/.9; q.tank=t.tank; q.fuelWork=t.work*cheap; q.wattsPerKg=1/(1/(2000*better)+1/(works*q.efficiency)); deny(q,!magnet,why::coil); deny(q,!(knew(Turn::Drive) || knew(Turn::Induce)),why::met); last(q); }
        for (int v=0;v<2;++v) { auto& q=add(Push::Coil,e,7,v,kThrown[7].name.ru,kThrown[7].name.en,Proof::Tried); q.exhaust=v ? 1.2e4 : 5e3; q.efficiency=.85; q.tank=.02; q.fuelWork=kThrown[7].work*cheap; q.wattsPerKg=1/(1/(1000*better)+1/(works*.85)); deny(q,!magnet,why::coil); last(q); } }
    // 4. A sheet in the light: of the star, or of a beam that keeps it lit far out. Twice the light over its pace, nothing is thrown.
    { const double sky=purse.skill[std::size_t(Skill::Sky)]; const Body stuff=has(Body::Carbon) ? Body::Carbon : has(Body::Film) ? Body::Film : has(Body::Light) ? Body::Light : Body::Thread; const double least=stuff==Body::Carbon ? 1 : stuff==Body::Light ? 3.75 : 1.5, grams=std::max(least,1000*pow(.3,std::max(sky-7,0.)));
        for (Store e:{Store::Star,Store::Beam}) { auto& q=add(Push::Bounce,e,0,0,phenomena::kBody[std::size_t(stuff)].name.ru,phenomena::kBody[std::size_t(stuff)].name.en,Proof::Flown); q.exhaust=0; q.efficiency=.85; q.sheetKgM2=grams*1e-3; q.hotK=stuff==Body::Carbon ? 2000 : phenomena::kBody[std::size_t(stuff)].hotK; const double flux=e==Store::Star ? 1361*g.flux : 2*.1*5.67e-8*pow(q.hotK,4)/.05; q.thrustPerKg=2*.85*flux/kC/q.sheetKgM2; q.wattsPerKg=flux/q.sheetKgM2; deny(q,grams>300,why::thin); deny(q,!has(stuff),why::stuff); } }
    // 5. Light thrown back: the greatest pace there is, and the least pull for the force.
    for (Store e:{Store::Split,Store::Fuse,Store::Pair}) { auto& q=add(Push::Glow,e,0,0,"","",Proof::Physics); const double burn=e==Store::Pair ? 1 : .5; q.fuelJkg=kStore[std::size_t(e)].joule*burn; q.efficiency=.35; q.powerHeat=true; q.wattsPerKg=(e==Store::Split ? 1e3 : e==Store::Fuse ? 3e3 : 1e4)*better; q.thrustPerKg=q.wattsPerKg*q.efficiency/kC; q.exhaust=q.fuelJkg*q.efficiency/kC; q.efficiency=q.exhaust*q.exhaust/2/q.fuelJkg; q.fuelWork=e==Store::Pair ? 0 : .02; if (e==Store::Pair) q.fuelWork=.5*2*kStore[5].joule/std::min(1e-2,1e-5*pow(4,std::max(craft-11,0.)))*joule; }      // spent fuel is dropped with no pace of its own, and only the light pushes
    // 6. Nuclei that give their force straight to a plasma. How thin it is mixed sets the pace: fuel alone is the fastest.
    for (Store e:{Store::Fuse,Store::Pair}) for (int v=3;v<9;++v) { constexpr double fast[]{1.2e5,1e6,3e6,1e7,3e7,9.9e7}; const double pace=fast[v-3], caught=e==Store::Fuse ? .5 : .4, burnt=e==Store::Fuse ? .2 : 1, whole=kStore[std::size_t(e)].joule*burnt*caught; double part=.5*pace*pace/whole; if (part>1.0001) continue;
        auto& q=add(Push::Flash,e,0,v,"","",Proof::Physics); q.exhaust=pace; q.efficiency=caught; q.fuelJkg=.5*pace*pace/caught; q.tank=e==Store::Fuse ? .05 : .1+part*50; q.wattsPerKg=(e==Store::Fuse ? 1e4 : 3e4)*better; q.fuelWork=(1-part)*kThrown[1].work*cheap+part*(e==Store::Fuse ? .5 : .5*2*kStore[5].joule/std::min(1e-2,1e-5*pow(4,std::max(craft-11,0.)))*joule); deny(q,!magnet,why::coil); last(q); }      // antimatter is a store, not a source: it takes a hundred to a hundred thousand times what it gives
    { auto& q=add(Push::Shards,Store::Split,0,0,"","",Proof::Physics); q.exhaust=9e6; q.efficiency=.5; q.fuelJkg=q.exhaust*q.exhaust/2/.5; q.fuelWork=uranium.work*ore*200; q.tank=.5; q.wattsPerKg=100*better; deny(q,!magnet,why::coil); last(q); }
    // 7. Leaning on what is there.
    { auto& q=add(Push::Wind,Store::Star,0,0,"","",Proof::Physics); q.from=From::Around; q.efficiency=1; q.thrustPerKg=2e-4*better; deny(q,!wire,why::stuff); deny(q,!(knew(Turn::Induce) || knew(Turn::Pull)),why::met); }
    { auto& q=add(Push::Wire,Store::Star,0,0,"","",Proof::Tried); q.from=From::Around; q.efficiency=.7; q.thrustPerKg=1.5e-3; q.wattsPerKg=q.thrustPerKg*std::sqrt(g.gravityG*choice::detail::kG*g.radius)/.7; deny(q,!g.magnet,why::field); deny(q,!wire,why::stuff); }
    for (Store e:{Store::Bond,Store::Beam,Store::Split}) { auto& q=add(Push::Scoop,e,0,0,"","",e==Store::Bond ? Proof::Flown : Proof::Tried); q.from=e==Store::Beam ? From::Beam : From::Around; q.exhaust=throat(1100,std::min(wall,2200.)); q.efficiency=.5; q.hotK=wall; q.powerHeat=true; q.thrustPerKg=e==Store::Bond ? 80 : 30; q.wattsPerKg=q.thrustPerKg*q.exhaust/2; deny(q,g.air<.05,why::air); deny(q,e==Store::Bond && !g.lights,why::air); deny(q,!fire,why::met); }
    return out;
}
inline std::vector<Engine> engines(const choice::Home& home, const choice::Story& story, double year, std::uint64_t seed=1) { return engines(phenomena::unfold(home,story,seed),home,story,year); }
} // namespace aiverse::genesis::thrust

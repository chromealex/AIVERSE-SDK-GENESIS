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
#include "Fuels.h"
#include "Phenomena.h"
#include "Reach.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::thrust {
using nation::Said; using weigh::Skill;

enum class From : std::uint8_t { Own, Star, Beam, Around };       // force out of its own fuel; the light of its star; a beam from home; what is about it
/// What can press on what at all: a gas on a wall, a field on what is charged, a magnet on what a current runs through, light on what stands in its way. And on what: gas; the same torn from its charges;
/// a solid piece; a long thread; light itself. And whose that is: carried along, or met on the way.
enum class Force : std::uint8_t { Press, Charge, Magnet, Light }; enum class On : std::uint8_t { Gas, Plasma, Grain, Thread, Shine }; enum class Whose : std::uint8_t { Own, Met }; enum class Fed : std::uint8_t { Hot, Current, Nuclei, None };      // Fed: heat through a wall or a flame, a current, straight from nuclei, nothing
/// What comes of it. The first eleven keep the numbers they had.
enum class Push : std::uint8_t { Nozzle, Field, Cross, Coil, Bounce, Glow, Flash, Shards, Wind, Wire, Scoop, Arc, Threads, Sip }; inline constexpr int kPushes=14;
struct Way { bool there=false; Push push=Push::Nozzle; Said name{"",""}; Proof proof=Proof::Physics; int fine=0, heat=0, reckon=0, sky=0; };
namespace detail {
/// What a push asks to know, from what it is: gapM: the smallest gap that has to be true to a fiftieth; hotK: a wall; watch: numbers looked at in a second; sky: how long it has to run with nobody near, five for minutes from the ground, ten for years.
// GIVEN(pushes): the gap, the wall, the numbers and the years of each push; the pushes themselves come out of who can press on what.
inline Way asks(Push p, Said name, Proof proof, double gapM, double hotK, double watch, int sky) { return {true,p,name,proof,reach::fine(gapM/50),hotK>0 ? reach::heat(hotK) : 0,reach::reckon(watch),sky}; }
/// Whether the four go together, and how. Whoever leans on nothing and throws nothing gets nowhere: that is not in it.
inline Way way(Force f, On o, Whose w, Fed by) {
    const bool own=w==Whose::Own;
    switch (f) {
        case Force::Press: if (o!=On::Gas || by==Fed::Nuclei || by==Fed::None) return {};      // plasma eats every wall, a solid does not press
            if (by==Fed::Hot) return own ? asks(Push::Nozzle,{"горячий газ рвётся в узкое горло","hot gas rushes out of a narrow throat"},Proof::Flown,5e-4,1700,25,5) : asks(Push::Scoop,{"встречный воздух греют и бросают назад","air met on the way is heated and thrown back"},Proof::Flown,2e-4,1900,1600,6);
            if (own) return asks(Push::Arc,{"ток сам проходит через газ и греет его дальше, чем вынесет стенка","a current runs through the gas itself and heats it beyond what a wall bears"},Proof::Flown,1e-4,1900,400,7); return {};
        case Force::Charge: if (o==On::Plasma && by==Fed::Current) return own ? asks(Push::Field,{"поле разгоняет заряженное","a field speeds up what is charged"},Proof::Flown,5e-5,1400,1600,7) : Way{};
            if (o==On::Thread && !own && by==Fed::Current) return asks(Push::Threads,{"заряженные нити отталкивают ветер звезды","charged threads push the wind of the star away"},Proof::Tried,2e-5,1700,6000,10); return {};
        case Force::Magnet:
            if (o==On::Plasma && by==Fed::Current) return own ? asks(Push::Cross,{"ток поперёк магнита гонит плазму","a current across a magnet drives plasma"},Proof::Flown,2e-5,1900,6000,8) : asks(Push::Sip,{"редкий встречный воздух разгоняют током поперёк магнита","the thin air met on the way is driven by a current across a magnet"},Proof::Tried,1e-5,1900,6000,8);
            if (o==On::Plasma && by==Fed::Nuclei) return own ? asks(Push::Flash,{"вспышки толкают плазму в магнитное горло","flashes drive plasma into a magnetic throat"},Proof::Physics,2e-6,2300,4e5,11) : Way{};
            if (o==On::Plasma && by==Fed::None && !own) return asks(Push::Wind,{"ветер звезды упирается в поле","the wind of the star leans on a field"},Proof::Physics,2e-5,1700,6000,10);
            if (o==On::Grain && own && by==Fed::Nuclei) return asks(Push::Shards,{"осколки ядер вылетают сами","shards of nuclei fly out by themselves"},Proof::Physics,5e-6,2200,2.5e4,10);
            if (o==On::Grain && own && by==Fed::Current) return asks(Push::Coil,{"катушки бросают крупинки","coils throw grains"},Proof::Tried,5e-5,1800,5000,7);
            if (o==On::Thread && !own && by==Fed::Current) return asks(Push::Wire,{"ток в длинной нити отталкивается от поля планеты","current in a long thread pushes off the field of the planet"},Proof::Tried,5e-5,1500,6000,8); return {};
        case Force::Light: if (o==On::Shine) return {}; if (o==On::Thread) return {};      // light passes through light, and through what is thinner than its wave
            if (o==On::Grain && !own && by==Fed::None) return asks(Push::Bounce,{"свет отскакивает от полотна","light bounces off a sheet"},Proof::Flown,1.6e-4,0,6000,8); if (o==On::Grain && own && by==Fed::Nuclei) return asks(Push::Glow,{"само свечение толкает назад","the glow itself pushes back"},Proof::Physics,5e-6,2200,2.5e4,10); return {};
    } return {};
}
inline std::array<Way,kPushes> ways() { std::array<Way,kPushes> o; for (int f=0;f<4;++f) for (int a=0;a<5;++a) for (int w=0;w<2;++w) for (int b=0;b<4;++b) { const auto k=way(Force(f),On(a),Whose(w),Fed(b)); if (k.there) o[std::size_t(k.push)]=k; } return o; }
/// MeV by which a nucleus of `A` pieces, `Z` of them charged, holds: a drop that has a skin, that its charge tears apart, and that wants as many of the one as of the other.
inline double holds(double A, double Z) { const double r=dmath::exp(dmath::log(A)/3); return 15.75*A-17.8*r*r-.711*Z*(Z-1)/r-23.7*(A-2*Z)*(A-2*Z)/A; }
constexpr double kMeVkg=1.602177e-13/1.66054e-27;      // J/kg for an MeV a piece
/// Uranium that falls into two, a little unlike, and lets three go; what is left has too few charges and turns seven of its pieces into them. The lightest are too small to be drops: what they hold is measured, 2.22 and 8.48 against 28.30.
inline double splits() { return (holds(140,58)+holds(93,41)+7*.782-holds(236,92))/236*kMeVkg; } inline double fuses() { return (28.30-2.22-8.48)/5*kMeVkg; }
} // namespace detail
inline const Way& push(Push p) { static const auto all=detail::ways(); return all[std::size_t(p)]; }

/// Where the force comes from. joule: in a kilogram that takes part.
enum class Store : std::uint8_t { Bond, Star, Beam, Split, Fuse, Pair }; inline constexpr int kStores=6;
struct Hoard { Said name; double joule; Proof proof; int heat, fine, reckon; };
/// Three things hold what can be let go: the shells of atoms, their nuclei, and mass itself; the rest comes from outside as light.
// GIVEN(stores): which level each store asks: no wall bears what nuclei need, and Reach.h has no scale for it.
inline const Hoard& store(Store s) { static const std::array<Hoard,kStores> all{{
    {{"соединение веществ","a union of stuffs"},0,Proof::Flown,3,3,0},{{"свет звезды","light of the star"},0,Proof::Flown,3,5,3},{{"луч из дома","a beam from home"},0,Proof::Tried,6,9,9},
    {{"распад ядер","splitting of nuclei"},detail::splits(),Proof::Tried,8,8,8},{{"слияние ядер","fusion of nuclei"},detail::fuses(),Proof::Physics,11,11,11},{{"встреча вещества с антивеществом","matter meeting antimatter"},kC*kC,Proof::Physics,12,12,12}}}; return all[std::size_t(s)]; }
/// exhaust: m/s, 0: nothing is thrown; wattsPerKg: jet a kilogram of engine gives; thrustPerKg: most pull, N/kg; efficiency: share of the force that is in the jet; fuelJkg: in a kilogram of what is thrown, 0: the force comes from elsewhere; fuelWork: work a year for that
/// kilogram, as in Weigh.h; tank: kg for a kg; sheetKgM2, hotK: of a sheet in the light; powerHeat: it wants heat, not current; no: why not, nullptr: they have it.
struct Engine {
    int id=0; std::string ru, en; Push push=Push::Nozzle; Store store=Store::Bond; double exhaust=0, wattsPerKg=0, thrustPerKg=0, efficiency=0, fuelJkg=0, fuelWork=0, tank=0, sheetKgM2=0, hotK=0; bool powerHeat=false; From from=From::Own;
    std::array<std::int8_t,weigh::kSkills> asks{}; const Said* no=nullptr; Proof proof=Proof::Flown;
};
namespace why { inline constexpr Said learn{"пока не умеют","not known yet"}, met{"этого явления они ещё не встречали","they have not met this yet"}, stuff{"нет нужного вещества","no stuff for it"}, field{"у планеты нет магнитного поля","the planet has no magnetic field"}, air{"воздух слишком редкий","the air is too thin"}, coil{"не из чего сделать магнит","nothing to make a magnet of"}, thin{"полотно ещё слишком тяжёлое","the sheet is still too heavy"}; }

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
    double joule=purse.jouleWork; if (now->away>1) joule=std::min(joule,choice::detail::handMore(home.folk,now->awayW/now->away,home.folk.enough)/choice::detail::kYearS); const double cheap=std::max(pow(.7,std::max(craft-7,0.)),.05), better=std::min(pow(1.35,std::max(craft-8,0.)),8.);
    const double ore=metals::kYear/3000; metals::World w; w.gravityG=g.gravityG; w.radiusM=g.radius; w.ageGyr=g.ageGyr; w.iron=g.iron; w.rust=g.rust; w.heat=g.heat; w.rainMm=g.rainMm; w.warmC=g.warmC; w.seaShare=g.sea; w.oxygenPa=g.airPa*g.oxygenPermille/1000; w.flux=g.flux; w.seed=tale.seed; const auto uranium=metals::lode(w)[std::size_t(metals::Metal::Uranium)];

    const auto add=[&](Push p, Store e, int what, int step, const std::string& ru, const std::string& en, Proof proof) -> Engine& {
        Engine q; q.id=((int(p)*8+int(e))*10+what)*10+step; q.push=p; q.store=e; const auto& a=push(p); const auto& b=store(e); q.ru=std::string(b.name.ru)+": "+a.name.ru+(ru.empty() ? "" : " ("+ru+")"); q.en=std::string(b.name.en)+": "+a.name.en+(en.empty() ? "" : " ("+en+")"); q.proof=std::max({a.proof,b.proof,proof}); q.from=e==Store::Star ? From::Star : e==Store::Beam ? From::Beam : From::Own;
        q.asks[std::size_t(Skill::Heat)]=std::int8_t(std::max(a.heat,b.heat)); q.asks[std::size_t(Skill::Fine)]=std::int8_t(std::max(a.fine,b.fine)); q.asks[std::size_t(Skill::Reckon)]=std::int8_t(std::max(a.reckon,b.reckon)); q.asks[std::size_t(Skill::Sky)]=std::int8_t(a.sky);
        // Asked of their finest craft, as in Phenomena.h: whoever is that far learns the rest for it. But the sky has to be known itself.
        for (int i=0;i<weigh::kSkills;++i) if (q.asks[std::size_t(i)]>(i==int(Skill::Sky) ? purse.skill[std::size_t(i)] : craft)+1e-9) q.no=&why::learn; if (e==Store::Split && !uranium.lies && !away) q.no=&why::stuff; if ((e==Store::Star || e==Store::Beam) && p!=Push::Bounce && !bowl && !knew(Turn::Free) && !knew(Turn::Leaf)) q.no=&why::met; out.push_back(std::move(q)); return out.back();
    };
    const auto deny=[](Engine& q, bool bad, const Said& no) { if (bad && (!q.no || q.no==&why::learn)) q.no=&no; }; const auto last=[](Engine& q) { q.thrustPerKg=std::min(q.thrustPerKg>0 ? q.thrustPerKg : 1e30,q.exhaust>0 ? 2*q.wattsPerKg/q.exhaust : 1e30); };

    // 1. Two stuffs that unite: the heat is in what is thrown, and the wall is cooled by it.
    for (int i=0;i<kBonds;++i) { const auto& b=bond(i); auto& q=add(Push::Nozzle,Store::Bond,i,0,b.name.ru,b.name.en,b.metal ? Proof::Tried : Proof::Flown); q.fuelJkg=b.joule; q.efficiency=b.share; q.exhaust=std::sqrt(2*b.joule*b.share); q.fuelWork=b.work*cheap*4+b.joule*2.5*joule; q.tank=b.tank; q.powerHeat=true; q.thrustPerKg=i==0 ? 300 : 100+110*std::clamp(craft-4,0.,8.); q.wattsPerKg=q.thrustPerKg*q.exhaust/2;
        if (i) q.asks[std::size_t(Skill::Heat)]=std::int8_t(reach::heat(2/3.*std::min(b.joule/2950,3500.))); const auto f=std::int8_t(b.fine); auto& a=q.asks[std::size_t(Skill::Fine)]; a=i==0 ? f : std::max(a,f); if (i==0) { q.asks[std::size_t(Skill::Heat)]=3; q.asks[std::size_t(Skill::Reckon)]=1; q.asks[std::size_t(Skill::Sky)]=0; q.no=craft<3 ? &why::learn : nullptr; } deny(q,!fire && !(i==0 && knew(Turn::Burn)),why::met); deny(q,b.living && g.grow<.05,why::stuff); deny(q,b.metal && !has(Body::Light),why::stuff); deny(q,i==4 && !(current && knew(Turn::Split)),why::met); deny(q,i==2 && !g.coal && g.grow<.3,why::stuff); }
    // 2. A gas heated through a wall: by light of the star, by a beam, by splitting nuclei. No hotter than the wall.
    for (Store e:{Store::Star,Store::Beam,Store::Split}) for (int k=0;k<4;++k) { const auto& t=thrown(k); if (t.cp<=0 || k==3) continue; const double T=k==0 ? std::min(wall,1700.) : wall;      // steam eats carbon
        auto& q=add(Push::Nozzle,e,k,1,t.name.ru,t.name.en,e==Store::Star ? Proof::Tried : t.proof); q.exhaust=throat(t.cp,T); q.hotK=T; q.efficiency=e==Store::Split ? .8 : .7; q.powerHeat=true; q.tank=t.tank; q.fuelWork=t.work*cheap; q.wattsPerKg=(e==Store::Split ? 1.2e5 : 5e4)*better; q.thrustPerKg=e==Store::Split ? 60 : 30; if (e==Store::Split) { q.fuelWork+=q.exhaust*q.exhaust/2/q.efficiency/store(Store::Split).joule/.3*uranium.work*ore; q.fuelJkg=q.exhaust*q.exhaust/2/q.efficiency; } deny(q,!fire,why::met); last(q); }
    // A current through the gas itself: the wall sees only its cold skin. What it takes to part the molecules is lost, and so is a good part of the heat.
    for (Store e:{Store::Star,Store::Beam,Store::Split}) for (int k=0;k<2;++k) { const auto& t=thrown(k); auto& q=add(Push::Arc,e,k,1,t.name.ru,t.name.en,Proof::Flown); q.exhaust=throat(t.cp,2.2*wall); q.hotK=wall; q.efficiency=k ? .35 : .3; q.tank=t.tank; q.fuelWork=t.work*cheap; const double own=1000*better, works=e==Store::Split ? 60*better : 1e30; q.wattsPerKg=1/(1/own+1/(works*q.efficiency)); deny(q,!current || !fire,why::met); deny(q,!wire,why::stuff); last(q); }
    // 3. Charged things in a field, plasma across a magnet, grains out of coils: they take current, wherever it is from. With nuclei aboard the engine carries its own works.
    constexpr double paces[]{1.5e4,3e4,6e4,1.2e5,3e5,1e6};
    for (Store e:{Store::Star,Store::Beam,Store::Split,Store::Fuse}) { const double works=e==Store::Split ? 60*better : e==Store::Fuse ? 400*better : 1e30;
        for (int k=0;k<8;++k) for (int v=0;v<6;++v) { const auto& t=thrown(k); const double pace=paces[v]; if (k==7) continue; const double volts=.5*t.u*kU*pace*pace/kE; if (volts<250 || volts>3e4*(1+std::max(craft-9,0.))) continue;      // slower and the pieces crowd each other out of the field; faster and no gap holds the tension
            auto& q=add(Push::Field,e,k,v,t.name.ru,t.name.en,t.proof); q.exhaust=pace; q.efficiency=charged(t,pace); q.tank=t.tank; q.fuelWork=(k==2 ? t.work*std::max(cheap,.3) : t.work*cheap); const double own=700*better*(magnet ? 1 : .5)*std::sqrt(pace/3e4); q.wattsPerKg=1/(1/own+1/(works*q.efficiency)); deny(q,!current || !(knew(Turn::Pull) || knew(Turn::Induce)),why::met); deny(q,!wire,why::stuff); deny(q,k==4 && !metal,why::stuff); if (pace>6e4 || k==1) q.proof=std::max(q.proof,Proof::Tried); last(q); }
        for (int k=0;k<4;++k) for (int v=1;v<5;++v) { const auto& t=thrown(k); if (k==2) continue; auto& q=add(Push::Cross,e,k,v,t.name.ru,t.name.en,Proof::Tried); q.exhaust=paces[v]; q.efficiency=.62*charged(t,paces[v])/.9; q.tank=t.tank; q.fuelWork=t.work*cheap; q.wattsPerKg=1/(1/(2000*better)+1/(works*q.efficiency)); deny(q,!magnet,why::coil); deny(q,!(knew(Turn::Drive) || knew(Turn::Induce)),why::met); last(q); }
        for (int v=0;v<2;++v) { auto& q=add(Push::Coil,e,7,v,thrown(7).name.ru,thrown(7).name.en,Proof::Tried); q.exhaust=v ? 1.2e4 : 5e3; q.efficiency=.85; q.tank=.02; q.fuelWork=thrown(7).work*cheap; q.wattsPerKg=1/(1/(1000*better)+1/(works*.85)); deny(q,!magnet,why::coil); last(q); } }
    // 4. A sheet in the light: of the star, or of a beam that keeps it lit far out. Twice the light over its pace, nothing is thrown.
    { const double sky=purse.skill[std::size_t(Skill::Sky)]; const Body stuff=has(Body::Carbon) ? Body::Carbon : has(Body::Film) ? Body::Film : has(Body::Light) ? Body::Light : Body::Thread; const double least=stuff==Body::Carbon ? 1 : stuff==Body::Light ? 3.75 : 1.5, grams=std::max(least,1000*pow(.3,std::max(sky-7,0.)));
        for (Store e:{Store::Star,Store::Beam}) { auto& q=add(Push::Bounce,e,0,0,phenomena::kBody[std::size_t(stuff)].name.ru,phenomena::kBody[std::size_t(stuff)].name.en,Proof::Flown); q.exhaust=0; q.efficiency=.85; q.sheetKgM2=grams*1e-3; q.hotK=stuff==Body::Carbon ? 2000 : phenomena::kBody[std::size_t(stuff)].hotK; const double flux=e==Store::Star ? 1361*g.flux : 2*.1*5.67e-8*pow(q.hotK,4)/.05; q.thrustPerKg=2*.85*flux/kC/q.sheetKgM2; q.wattsPerKg=flux/q.sheetKgM2; deny(q,grams>300,why::thin); deny(q,!has(stuff),why::stuff); } }
    // 5. Light thrown back: the greatest pace there is, and the least pull for the force.
    for (Store e:{Store::Split,Store::Fuse,Store::Pair}) { auto& q=add(Push::Glow,e,0,0,"","",Proof::Physics); const double burn=e==Store::Pair ? 1 : .5; q.fuelJkg=store(e).joule*burn; q.efficiency=.35; q.powerHeat=true; q.wattsPerKg=(e==Store::Split ? 1e3 : e==Store::Fuse ? 3e3 : 1e4)*better; q.thrustPerKg=q.wattsPerKg*q.efficiency/kC; q.exhaust=q.fuelJkg*q.efficiency/kC; q.efficiency=q.exhaust*q.exhaust/2/q.fuelJkg; q.fuelWork=e==Store::Pair ? 0 : .02; if (e==Store::Pair) q.fuelWork=.5*2*store(Store::Pair).joule/std::min(1e-2,1e-5*pow(4,std::max(craft-11,0.)))*joule; }      // spent fuel is dropped with no pace of its own, and only the light pushes
    // 6. Nuclei that give their force straight to a plasma. How thin it is mixed sets the pace: fuel alone is the fastest.
    for (Store e:{Store::Fuse,Store::Pair}) for (int v=3;v<9;++v) { constexpr double fast[]{1.2e5,1e6,3e6,1e7,3e7,9.9e7}; const double pace=fast[v-3], caught=e==Store::Fuse ? .5 : .4, burnt=e==Store::Fuse ? .2 : 1, whole=store(e).joule*burnt*caught; double part=.5*pace*pace/whole; if (part>1.0001) continue;
        auto& q=add(Push::Flash,e,0,v,"","",Proof::Physics); q.exhaust=pace; q.efficiency=caught; q.fuelJkg=.5*pace*pace/caught; q.tank=e==Store::Fuse ? .05 : .1+part*50; q.wattsPerKg=(e==Store::Fuse ? 1e4 : 3e4)*better; q.fuelWork=(1-part)*thrown(1).work*cheap+part*(e==Store::Fuse ? .5 : .5*2*store(Store::Pair).joule/std::min(1e-2,1e-5*pow(4,std::max(craft-11,0.)))*joule); deny(q,!magnet,why::coil); last(q); }      // antimatter is a store, not a source: it takes a hundred to a hundred thousand times what it gives
    { auto& q=add(Push::Shards,Store::Split,0,0,"","",Proof::Physics); q.exhaust=9e6; q.efficiency=.5; q.fuelJkg=q.exhaust*q.exhaust/2/.5; q.fuelWork=uranium.work*ore*200; q.tank=.5; q.wattsPerKg=100*better; deny(q,!magnet,why::coil); last(q); }
    // 7. Leaning on what is there.
    { auto& q=add(Push::Wind,Store::Star,0,0,"","",Proof::Physics); q.from=From::Around; q.efficiency=1; q.thrustPerKg=2e-4*better; deny(q,!wire,why::stuff); deny(q,!(knew(Turn::Induce) || knew(Turn::Pull)),why::met); }
    { auto& q=add(Push::Wire,Store::Star,0,0,"","",Proof::Tried); q.from=From::Around; q.efficiency=.7; q.thrustPerKg=1.5e-3; q.wattsPerKg=q.thrustPerKg*std::sqrt(g.gravityG*choice::detail::kG*g.radius)/.7; deny(q,!g.magnet,why::field); deny(q,!wire,why::stuff); }
    // The wind of the star: 5e6 protons in a cubic metre at 400 km/s where the Earth is. Threads at 20 kV hold it off a hundred metres about them: 5e-7 N on a metre that weighs a hundredth of a gram, and nine tenths of the ship are not thread.
    { auto& q=add(Push::Threads,Store::Star,0,0,"","",Proof::Tried); q.from=From::Around; q.efficiency=1; q.thrustPerKg=5e-7*g.flux/1e-5*.1*std::min(better,3.); deny(q,!wire,why::stuff); deny(q,!current,why::met); deny(q,!(knew(Turn::Alight) || knew(Turn::Pull) || knew(Turn::Induce)),why::met); }
    // The last air, at the height where a ship just stays up: thrown on faster than it is met, or it only brakes.
    { const double round=std::sqrt(g.gravityG*choice::detail::kG*g.radius); auto& q=add(Push::Sip,Store::Star,0,0,"","",Proof::Tried); q.from=From::Around; q.exhaust=3*round; q.efficiency=.35; q.wattsPerKg=60*better; deny(q,g.air<1e-4,why::air); deny(q,!magnet,why::coil); deny(q,!(knew(Turn::Drive) || knew(Turn::Induce)),why::met); last(q); }
    for (Store e:{Store::Bond,Store::Beam,Store::Split}) { auto& q=add(Push::Scoop,e,0,0,"","",e==Store::Bond ? Proof::Flown : Proof::Tried); q.from=e==Store::Beam ? From::Beam : From::Around; q.exhaust=throat(1100,std::min(wall,2200.)); q.efficiency=.5; q.hotK=wall; q.powerHeat=true; q.thrustPerKg=e==Store::Bond ? 80 : 30; q.wattsPerKg=q.thrustPerKg*q.exhaust/2; deny(q,g.air<.05,why::air); deny(q,e==Store::Bond && !g.lights,why::air); deny(q,!fire,why::met); }
    return out;
}
inline std::vector<Engine> engines(const choice::Home& home, const choice::Story& story, double year, std::uint64_t seed=1) { return engines(phenomena::unfold(home,story,seed),home,story,year); }
} // namespace aiverse::genesis::thrust

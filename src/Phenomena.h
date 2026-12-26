#pragma once
// GENESIS, what a people makes of nature: no machines are listed here, only what nature does. Heat swells a gas, a stretched thread sings, a leaf turns light into
// sap, a wire that passes a magnet carries a current. Each of these turns one form of force into another (Turn); each form can be led some way by some stuff and kept
// for a night, with losses that follow from the stuff. A device is a chain found by search: from what the planet offers (Source) over turns to one form that is led to
// the town, and over turns again to what is wanted (Need). Electricity is one of the forms and wins only where its chain is the cheapest.
//
//   phenomena::State now; now.ground=...; now.known=...; now.craft=6; ...;
//   const auto nets=phenomena::nets(now);           // every source with every carrier, cheapest first; what cannot be says why
//   const auto o=phenomena::option(nets[0]);         // the same as a weigh::Option, for one useful watt
//   const auto tale=phenomena::unfold(home,story);  // which phenomena they met and when, and what carried their force, by the years of Choice.h
//
// A people knows a phenomenon only after it has met it: the more of them live where it happens, the sooner. What is built holds back what comes after it: a new net has
// to pay for itself, the old one only for its mending. Efficiencies and strengths are physics to a factor of two or so; how soon a phenomenon is noticed is an
// estimate set by the Earth (docs/phenomena.md). No engine, no files, no chance; the same on every machine.
#include "Felt.h"
#include "Upways.h"
#include "Choice.h"
#include "DetMath.h"
#include "Metals.h"
#include "Nourish.h"
#include "Nuclei.h"
#include "Weigh.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::phenomena {
using nation::Said; using weigh::No; using weigh::Skill;

enum class Form : std::uint8_t { Light, Hot, Warm, Motion, Pressure, Current, Sound, Sap, Gas }; inline constexpr int kForms=9;      // Hot melts and bakes, Warm only boils
inline constexpr std::array<Said,kForms> kFormSaid{{{"свет","light"},{"жар","great heat"},{"тепло","warmth"},{"движение","motion"},{"давление","pressure"},{"ток","current"},{"звук","sound"},{"живой сок","living sap"},{"горючий газ","burning gas"}}};
enum class Source : std::uint8_t { Sun, Wind, River, Deep, Wood, Brine, Field, Heavy, Faint }; inline constexpr int kSources=9;      // Field: the same sun, but on wet land where leaves grow; bowls and crystals want clear sky. Heavy: stone whose hearts are too big to last; Faint: the lightest hearts, in any water
inline constexpr std::array<Said,kSources> kSourceSaid{{{"солнце","the sun"},{"ветер","the wind"},{"реки","rivers"},{"жар недр","heat of the depths"},{"топливо","fuel"},{"пресная вода у солёной","fresh water beside salt"},{"живые поля","living fields"},{"тяжёлый камень","heavy stone"},{"лёгкие ядра воды","light nuclei of water"}}};
enum class Need : std::uint8_t { Move, Melt, Shine }; inline constexpr int kNeeds=3;      // to turn and lift; to melt and bake; to see at night
inline constexpr std::array<double,kNeeds> kShare{.6,.3,.1};                                // of the useful watts of a town, an estimate
inline constexpr std::array<double,kNeeds> kValue{1,.35,6};                                // what a watt of it is worth against one that turns; a watt of pure light is two hundred candles
inline constexpr std::array<Form,kNeeds> kWanted{Form::Motion,Form::Hot,Form::Light};

enum class Art : std::uint8_t { Hand, Fire, Life, Spin };

/// Stuffs by what they are, not by what they are for. pa: in pull; ohm: siemens a metre; rings: how many swings a sound lives; hotK: it bears; fatigue is a tenth of pa.
enum class Body : std::uint8_t { Earth, Living, Thread, Film, Iron, Copper, Light, Glass, Carbon, Crystal }; inline constexpr int kBodies=10;
struct Known { Said name; double dense, pa, leads, sound, rings, hotK, heatK, work; int level; double lasts; bool tight, clear, shines, magnet, alive; Art art; };
inline constexpr std::array<Known,kBodies> kBody{{
    {{"камень и черепица","stone and tile"},2300,5e6,0,3500,100,1200,0,.0004,0,60,true,false,false,false,false,Art::Fire},
    {{"живая ткань","living tissue"},1000,2e7,1,1500,5,330,0,.002,2,20,true,false,false,false,true,Art::Life},
    {{"нить","thread"},1350,6e8,0,4500,40,420,0,.006,2,15,false,false,false,false,false,Art::Spin},
    {{"плёнка","film"},1350,2e8,0,2000,20,400,0,.012,5,8,true,true,false,false,false,Art::Spin},
    {{"железо","iron"},7800,5e8,1e7,5100,1000,850,1450,.006,3,40,true,false,true,true,false,Art::Fire},
    {{"медь","copper"},8960,2.2e8,5.9e7,3800,1000,600,1360,.012,3,50,true,false,true,false,false,Art::Fire},
    {{"лёгкий металл","light metal"},2700,3e8,3.6e7,5000,3000,500,1230,.02,7,40,true,false,true,false,false,Art::Fire},
    {{"стекло","glass"},2500,5e7,0,5300,1500,850,1450,.005,4,40,true,true,false,false,false,Art::Fire},
    {{"угольная нить","carbon thread"},1700,3e9,3e5,11000,500,750,1200,.03,8,40,false,false,false,false,false,Art::Spin},
    {{"чистый кристалл","pure crystal"},2400,1e8,0,8000,1e5,900,1700,1.5,9,30,false,true,false,false,false,Art::Fire}}};

/// What nature does. from: a Form, or a Source as kForms+source. level: how fine a craft makes use of it, not when it is noticed; met: how many must have lived beside it, for how many years, until it is noticed.
enum class Turn : std::uint8_t { Mirror, Drop, Absorb, Leaf, Blow, Fall, Depth, Burn, BurnGas, Rot, Osmosis, Swell, SwellHot, Push, Squeeze, Muscle, Glow, Alight, Pluck, Rock, Sing, Rub, Pull, Induce, Drive, Resist, Spark, Free, Eel, Seam, Split, Curl, Cool, Decay, Chain, Merge, count };
inline constexpr int kTurns=int(Turn::count);
struct Law { Said name; int from, to; double eff, kgW; int level; double met; };
constexpr int at(Form f) { return int(f); } constexpr int at(Source s) { return kForms+int(s); }
// GIVEN(law-level): the level of craft from which a turn is of use; to come out of how truly its parts must fit. When it is noticed says kMark.
inline constexpr std::array<Law,kTurns> kLaw{{
    {{"блестящая чаша собирает свет","a bright bowl gathers light"},at(Source::Sun),at(Form::Light),.75,0,3,5e10},
    {{"прозрачная капля собирает свет","a clear drop gathers light"},at(Source::Sun),at(Form::Light),.5,0,3,8e10},
    {{"тёмное греется на свету","dark things warm in light"},at(Form::Light),at(Form::Hot),.75,.01,1,0},
    {{"лист делает из света сок","a leaf makes sap of light"},at(Source::Field),at(Form::Sap),.01,0,1,0},
    {{"ветер давит на полотно","wind pushes a cloth"},at(Source::Wind),at(Form::Motion),.35,0,2,8e9},
    {{"падающая вода вертит","falling water turns"},at(Source::River),at(Form::Motion),.7,.4,2,8e9},
    {{"глубина греет","the depths warm"},at(Source::Deep),at(Form::Warm),1,.6,5,3e10},
    {{"топливо горит","fuel burns"},at(Source::Wood),at(Form::Hot),.6,.02,1,3e10},
    {{"газ горит","gas burns"},at(Form::Gas),at(Form::Hot),.75,.01,3,2e11},
    {{"сок бродит и даёт газ","sap ferments to gas"},at(Form::Sap),at(Form::Gas),.55,.03,3,1e11},
    {{"пресная вода рвётся в солёную","fresh water presses into salt"},at(Source::Brine),at(Form::Pressure),.4,.3,6,6e11},
    {{"тепло распирает пар","warmth swells steam"},at(Form::Warm),at(Form::Pressure),.12,.2,5,3e11},
    {{"жар распирает газ","heat swells a gas"},at(Form::Hot),at(Form::Pressure),.3,.08,5,3e11},
    {{"давление толкает","pressure pushes"},at(Form::Pressure),at(Form::Motion),.8,.02,3,1e10},
    {{"движение сжимает","motion squeezes"},at(Form::Motion),at(Form::Pressure),.8,.02,3,1e10},
    {{"мышца тянет","muscle pulls"},at(Form::Sap),at(Form::Motion),.22,.02,2,4e9},
    {{"раскалённое светит","what is hot glows"},at(Form::Hot),at(Form::Light),.02,.01,1,0},
    {{"живое светится","living things shine"},at(Form::Sap),at(Form::Light),.03,.2,5,2e10},
    {{"натянутое звучит от рывка","what is taut sounds when plucked"},at(Form::Motion),at(Form::Sound),.8,.01,4,3e10},
    {{"звук раскачивает","sound rocks things"},at(Form::Sound),at(Form::Motion),.65,.02,5,2e11},
    {{"нагретая труба поёт","a heated pipe sings"},at(Form::Hot),at(Form::Sound),.2,.05,6,6e11},
    {{"трение разделяет заряд","rubbing parts charges"},at(Form::Motion),at(Form::Current),.15,2,4,1e11},
    {{"заряды тянутся друг к другу","charges pull each other"},at(Form::Current),at(Form::Motion),.7,.8,7,4e11},
    {{"магнит гонит ток","a magnet drives a current"},at(Form::Motion),at(Form::Current),.88,.015,5,6e11},
    {{"ток толкает магнит","a current pushes a magnet"},at(Form::Current),at(Form::Motion),.88,.015,5,3e11},
    {{"ток греет","a current heats"},at(Form::Current),at(Form::Hot),.95,.005,4,2e11},
    {{"от тока светится нить или газ","a current lights a thread or a gas"},at(Form::Current),at(Form::Light),.12,.02,6,3e11},
    {{"свет выбивает заряд","light frees charge"},at(Source::Sun),at(Form::Current),.18,0,9,1.2e12},
    {{"живая ткань копит заряд","living tissue gathers charge"},at(Form::Sap),at(Form::Current),.15,.5,9,8e11},
    {{"тёплый стык двух металлов даёт ток","a warm seam of two metals gives current"},at(Form::Hot),at(Form::Current),.05,.1,6,8e11},
    {{"ток разлагает воду","a current splits water"},at(Form::Current),at(Form::Gas),.65,.02,6,2e11},
    {{"нить скручивается от тепла","thread curls when warmed"},at(Form::Warm),at(Form::Motion),.01,.02,4,3e11},
    {{"жар остывает до тепла","great heat cools to warmth"},at(Form::Hot),at(Form::Warm),1,0,0,0},
    {{"тяжёлый камень сам испускает лучи","heavy stone gives off rays by itself"},at(Source::Heavy),at(Form::Warm),1,0,8,3e11},
    {{"осколки ядра раскалывают соседние","shards of a nucleus split its neighbours"},at(Source::Heavy),at(Form::Hot),1,.3,10,2e12},
    {{"лёгкие ядра сливаются в жаре","light nuclei merge in great heat"},at(Source::Faint),at(Form::Hot),1,.5,13,3e12}}};

/// Under water it is water that pushes a cloth.
inline constexpr Said kCurrent{"течения","currents"};
inline constexpr Said lawSaid(Turn t, bool under) { return under && t==Turn::Blow ? Said{"течение давит на полотно","a current pushes a cloth"} : kLaw[std::size_t(t)].name; }

/// The mark each leaves on a body beside it, before anybody has built anything for it: brightness, a share; kelvin; newtons; pascals of sound; volts; tesla (Felt.h).
// GIVEN(marks-of): counted for the weakest common case, right to a factor of ten: a bright pan in the sun, a stone rubbed on fur, a lodestone moved past a loop of metal a hand wide, a seam of two metals in a fire.
inline constexpr std::array<felt::Mark,kTurns> kMark{{
    {.light=5,.warmK=5},{.light=5,.warmK=20},{.light=0,.warmK=10},{.light=.1},{.newton=1},{.newton=10},{.warmK=1},{.light=100,.warmK=100},{.light=10,.warmK=50},{.light=.1,.newton=.01},{.light=.1,.newton=.1},{.newton=1,.pascal=.01},{.newton=.1,.pascal=.01},
    {.newton=10},{.warmK=1,.newton=10},{.newton=100},{.light=10,.warmK=10},{.light=1},{.pascal=.1},{.light=.1,.newton=.01,.pascal=.01},{.pascal=.1},
    {.light=.1,.newton=1e-3,.pascal=.01,.volt=1000},{.newton=1e-4,.volt=100},      // sparks from fur in the dark; two charged things that lean apart
    {.volt=1e-3},{.newton=1e-6,.tesla=1e-7},{.warmK=1e-3},{.light=.05},             // a loop and a lodestone; a needle beside the current of a rubbed stone; a wire it runs through; a rod that glows in a storm
    {.volt=1e-2},{.volt=100},{.volt=5e-3},{.light=1e-4},{.light=.1,.newton=.01},{.warmK=10},
    {.light=1e-7,.warmK=1e-6},{.volt=1e-4},{.light=1e-7}}};             // the glimmer of a screen beside a kilogram of ore, or a plate that darkens in a drawer; a few splittings told by the jolt of each in a gas; lines in the light of the Sun that say what it is made of

using Lore=std::array<bool,kTurns>;
struct State {
    nation::Ground ground; double landM2=1e14, ironWork=-1, lightWork=-1, copperWork=-1, heavyWork=0, heavyTons=0;      // years by hand for a kilogram, 0: none there, -1: not told; heavy: uranium and what lies with it
    Lore known{}; double craft=0;          // the finest craft they have (Choice.h: skills); what a chain asks is learnt up to that
    double people=1e6, watts=0, heads=2e4;  // of all; that serve one; of a town
    felt::Senses senses{};
    double wattWork=.017, patience=23;      // what a useful watt gives, work a year
    /// How far they are in an art of their own. A level takes four times the work of the one before, so whoever gives most of his days to one art is ahead in it and behind in the rest.
    /// The days go where the planet sends them: to fire where it can be kept, to what grows, to thread where little weighs on it.
    double art(Art a) const {
        if (a==Art::Hand) return craft; const auto& g=ground; const double fire=known[std::size_t(Turn::Burn)] && g.tame ? g.fuel : 0, light=.5*g.clear*(1-g.grow), life=g.grow, spin=std::sqrt(g.grow)*nation::Ground::ramp(.75,.3,g.gravityG), all=fire+light+life+spin+.15;
        const double share=((a==Art::Fire ? fire+light : a==Art::Life ? life : spin)+.05)/all; return std::max(craft+dmath::log(3*share)/dmath::log(4.),0.);
    }
};

struct Step { std::int8_t turn=-1; std::int8_t body=-1; };             // turn -1: kept for a night
/// One way of having force: where it is taken, what leads it, and the chains before and after. cost: work once for one useful watt, all served needs in their shares; use: what that watt gives, work a year.
struct Net {
    Source source=Source::Sun; Form carrier=Form::Motion; No no=No::Absent; double cost=0, use=0, eff=0, km=0, lineKgKm=0, lineLoss=0, reachKm=0, mostW=0, lasts=30; Body line=Body::Earth; int level=0; bool under=false;      // under: water is what moves, not wind
    std::vector<Step> before; std::array<std::vector<Step>,kNeeds> after; std::array<bool,kNeeds> served{}; std::array<double,kNeeds> needCost{};
    int id() const { return 100+int(source)*10+int(carrier); }      // the same from year to year
};

/// What a net leaves in a year for a watt. One that stands has only to be mended, a new one must give back its first cost within their patience.
inline double gain(const Net& n, double patience, bool stands) { return n.use-n.cost*(1/n.lasts+(stands ? 0 : 1/patience)); }

namespace detail {
inline double pow(double x, double y) { return x>0 ? dmath::exp(std::clamp(y*dmath::log(x),-600.,600.)) : 0; }
inline double ramp(double a, double b, double v) { return nation::Ground::ramp(a,b,v); }
constexpr double kNightJ=43200;
inline double airy(const nation::Ground& g) { return ramp(.75,.3,g.gravityG)*std::sqrt(g.grow); }      // how much of life hangs on threads

struct Shop {
    const State& s; std::array<double,kBodies> price{}; double hotK=0;      // price: work for a kilogram; 0: they cannot have it
    explicit Shop(const State& q) : s(q) {
        const auto& g=s.ground; const auto knows=[&](Turn t) { return s.known[std::size_t(t)]; }; const double c=s.craft;
        if (knows(Turn::Burn) && g.lights) hotK=g.tame && g.fuel>.1 ? 1050+130*c : c>=5 ? 1300 : 0; if (g.heat>.9 && g.abode==nation::Abode::Land) hotK=std::max(hotK,1100.); if (g.abode==nation::Abode::Springs) hotK=std::max(hotK,670.);      // water carries the heat of the depths off at four hundred degrees

        if ((knows(Turn::Drop) || knows(Turn::Mirror)) && g.clear>.3 && c>=3) hotK=std::max(hotK,c>=6 ? 2800. : 1500.);
        if (knows(Turn::Resist) && c>=6 && s.watts>200) hotK=std::max(hotK,3000.);
        for (int i=0;i<kBodies;++i) { const auto& b=kBody[std::size_t(i)]; double w=b.work, there=1; const Body k=Body(i);
            const double told=k==Body::Iron ? s.ironWork : k==Body::Light ? s.lightWork : k==Body::Copper ? s.copperWork : -1; if (told==0) continue; if (told>0) w=told;
            if ((k==Body::Earth || k==Body::Glass || k==Body::Crystal) && (g.abode==nation::Abode::Roof || g.abode==nation::Abode::Clouds)) continue;      // no stone and no sand
            if (k==Body::Living) there=g.grow; if (k==Body::Thread || k==Body::Film || k==Body::Carbon) there=std::sqrt(g.grow);
            const double skill=s.art(b.art); if (there<.05 || skill<b.level || hotK<b.heatK) continue; if (k==Body::Light && !(s.watts>300 && (knows(Turn::Induce) || knows(Turn::Free) || knows(Turn::Eel)))) continue;      // only a strong current wins it from clay
            price[std::size_t(i)]=w*std::max(pow(.6,skill-b.level),.05)/there; }
    }
    double of(Body b) const { return price[std::size_t(b)]; }
    template<class F> std::pair<int,double> least(F cost) const { int k=-1; double best=1e30; for (int i=0;i<kBodies;++i) if (price[std::size_t(i)]>0) if (const double c=cost(kBody[std::size_t(i)])*price[std::size_t(i)]*30/kBody[std::size_t(i)].lasts;c<best && c>=0) { best=c; k=i; } return {k,best}; }
};
constexpr double kNone=1e24;

// GIVEN(sorting): the level from which they count single pieces of a nucleus and tell stuffs apart by their weight alone, one part in eighty: ours of about 1940; to come out of how truly a drum spins (Reach.h).
constexpr double kSort=10.3;
// GIVEN(care): thrice the iron of a common boiler for a watt (kLaw): all is tended through a wall, and what may not fail is there three times; after the works of the Earth.
/// The heap of heavy stone that costs least for a watt of heat, with what it burns in thirty years, for a town with its neighbours: as it is dug, or sorted by weight first; slowed by water, heavy water or coal.
struct Pile { double cost=1e30, share=0; nuclei::Slow slow=nuclei::Slow::Water; nuclei::Heap heap; };
inline Pile pile(const Shop& w) {
    const State& s=w.s; const auto& g=s.ground; Pile best; const double each=std::clamp(s.watts*.15,60.,900.), watts=std::max(each*s.heads/.3,1.), joule=s.wattWork/3.15e7, dug=nuclei::born(g.ageGyr), stone=w.of(Body::Earth);
    if (stone<=0) return best;
    for (double share:{dug,.01,.02,.035,.06}) { if (share<dug || (share>dug && s.craft<kSort)) continue; const auto q=nuclei::sorted(dug,share); const double heavy=q.feed*s.heavyWork+q.parts*(3.6e8*joule*2+.002);
        for (int k=0;k<nuclei::kSlows;++k) { const auto slow=nuclei::Slow(k); const auto h=nuclei::heap(share,slow,watts); if (!h.goes) continue; double price=0;      // heavy water is one part in six thousand and takes a gigajoule or two for a kilogram, coal has to be cleaner than any other
            if (slow==nuclei::Slow::Heavy) { if (!s.known[std::size_t(Turn::Split)]) continue; price=2e10*joule+.02; } else if (slow==nuclei::Slow::Carbon) { price=w.of(Body::Carbon); if (price<=0) continue; } else if (g.rainMm<=0 && g.sea<=0) continue;
            const double burnt=9.5e8/(share*.7*nuclei::splits()), cost=(h.wallKg*stone+h.slowKg*price+h.heavyKg*heavy)/watts+burnt*heavy; if (cost<best.cost) best={cost,share,slow,h}; } }
    return best;
}
/// Kilograms of the best stuff for a watt that comes out of a turn; {-1,..}: no stuff they have will do.
struct Gear { double eff=0, cost=1e30; int body=-1; No no=No::Weak; };
inline Gear gear(const Shop& w, Turn t) {
    const State& s=w.s; const auto& g=s.ground; const Law& l=kLaw[std::size_t(t)]; Gear r; r.eff=l.eff; const double sun=1361*g.flux/4; const bool lives=t==Turn::Leaf || t==Turn::Rot || t==Turn::Muscle || t==Turn::Alight || t==Turn::Eel; const double skill=s.art(lives ? Art::Life : Art::Hand); if (!s.known[std::size_t(t)] || skill<l.level) { r.no=No::Learn; return r; }
    const auto take=[&](auto kgW) { const auto q=w.least(kgW); r.body=q.first; if (q.first>=0) { r.no=No::None; r.cost=q.second+.02*pow(.72,s.craft)*(l.kgW>0 ? 1 : .3); } }; const double kg=l.kgW;
    const auto dry=std::max(g.dry,s.craft>=8 ? .8 : 0.);
    if (t==Turn::Pluck || t==Turn::Rock || t==Turn::Push || t==Turn::Squeeze) r.eff=std::min(.92,r.eff+.03*std::max(s.craft-5,0.));      // fitted closer, tuned finer
    switch (t) {
        case Turn::Mirror: { const double W=sun*g.clear*(1-g.cloud*.5)*l.eff; if (g.clear<.15) { r.no=No::Source; return r; } take([&](const Known& b) { return b.shines ? b.dense*.0008*(1+4*std::sqrt(g.gravityG))/W : kNone; }); break; }
        case Turn::Drop: { const double W=sun*g.clear*(1-g.cloud*.5)*l.eff; if (g.clear<.15) { r.no=No::Source; return r; } take([&](const Known& b) { return b.clear ? b.dense*(b.hotK<500 ? .0004 : .004)*(1+4*std::sqrt(g.gravityG))/W : kNone; }); break; }      // a skin of film with water in it, or a pane
        case Turn::Leaf: { if (g.grow<.05) { r.no=No::Absent; return r; } r.eff=l.eff*std::min(3.,1+.2*std::max(skill-4,0.)); const double W=g.sunW()*r.eff*g.grow; if (W<=0) { r.no=No::Source; return r; } take([&](const Known& b) { return b.alive ? .15/W : kNone; }); break; }
        case Turn::Free: { const double W=g.sunW()*l.eff; if (W<=0) { r.no=No::Source; return r; } take([&](const Known& b) { return b.clear && b.heatK>1600 ? .4/W : kNone; }); break; }
        case Turn::Blow: { if (!g.under && g.air<.15) { r.no=No::Air; return r; } const double wind=g.blows()*l.eff; take([&](const Known& b) { return b.pa<1e7 || b.clear ? kNone : 8*(30*g.gravityG+20)*(b.dense/7800)*std::sqrt(5e8/b.pa)/wind; }); break; }
        case Turn::Fall: if (g.rivers()<200) { r.no=No::Source; return r; } take([&](const Known& b) { return b.pa<1e7 || b.clear ? kNone : kg/g.gravityG*b.dense/7800*3; }); break;
        case Turn::Depth: if (g.depths()<.1) { r.no=No::Source; return r; } take([&](const Known& b) { return (b.pa>=4e8 && b.heatK>0) || (g.abode==nation::Abode::Springs && b.hotK>=670) ? kg/g.depths() : kNone; }); break;
        case Turn::Burn: if (!g.lights) { r.no=No::Air; return r; } if (g.fuel<.1) { r.no=No::Source; return r; } if (!g.coal) r.eff*=.6; take([&](const Known& b) { return b.hotK>=1000 ? kg*5/(g.tame ? 1 : .05) : kNone; }); break;
        case Turn::BurnGas: if (!g.lights) { r.no=No::Air; return r; } take([&](const Known& b) { return b.hotK>=1000 ? kg*5 : kNone; }); break;
        case Turn::Osmosis: if (g.rivers()<300 || g.shore<.05) { r.no=No::Source; return r; } take([&](const Known& b) { return b.clear && b.hotK<500 ? kg : kNone; }); break;
        case Turn::Swell: case Turn::SwellHot: r.eff*=std::min(1.5,.5+.1*s.craft); take([&](const Known& b) { return b.tight && b.hotK>(t==Turn::Swell ? 390 : 700) && b.pa>1e8 ? kg*(b.dense/7800)*(5e8/b.pa) : b.tight && b.hotK>1000 ? kg*12 : kNone; }); break;
        // First whole beasts, three kilograms for a watt all day long; later flesh that is grown to pull and nothing else.
        case Turn::Muscle: { const double beast=std::max(3*pow(.45,skill-2),.05); r.eff=std::min(.3,.06+.03*(skill-2)); take([&](const Known& b) { return b.alive ? beast*3 : kNone; }); break; }
        case Turn::Eel: case Turn::Alight: r.eff*=std::min(1.6,1+.1*std::max(skill-6,0.)); take([&](const Known& b) { return b.alive ? kg*(t==Turn::Eel ? 1+4*pow(.5,skill-9) : 1) : kNone; }); break;
        case Turn::Rot: take([&](const Known& b) { return b.tight ? kg*(b.alive ? 1 : 2) : kNone; }); break;
        case Turn::Pluck: case Turn::Rock: take([&](const Known& b) { return b.rings>=40 && b.pa>=1e8 ? kg*b.dense/1350 : kNone; }); break;
        case Turn::Sing: take([&](const Known& b) { return b.tight && b.hotK>=800 ? kg*b.dense/2500*(b.pa<1e7 ? 5 : 1) : kNone; }); break;
        case Turn::Rub: if (dry<.3 || g.under) { r.no=No::Air; return r; } r.eff*=dry; take([&](const Known& b) { return b.leads<=0 && b.pa>1e8 ? kg : kNone; }); break;
        case Turn::Pull: if (dry<.3 || g.under) { r.no=No::Air; return r; } take([&](const Known& b) { return b.leads>1e4 ? kg*b.dense/7800 : kNone; }); break;
        case Turn::Induce: case Turn::Drive: { double iron=w.of(Body::Iron); take([&](const Known& b) { return b.leads>1e6 ? kg*(iron>0 ? 1 : 12)*(3.6e7/b.leads) : kNone; }); if (iron>0) r.cost+=kg*iron; break; }      // without iron the field is made by the current itself, twelve times the coil
        case Turn::Resist: take([&](const Known& b) { return b.leads>1e4 && b.hotK>700 ? kg : kNone; }); break;
        case Turn::Spark: take([&](const Known& b) { return b.leads>1e4 ? kg*.2 : kNone; }); if (w.of(Body::Glass)<=0 && w.of(Body::Film)<=0) r={}; break;
        case Turn::Seam: take([&](const Known& b) { return b.leads>1e6 ? kg*5 : kNone; }); break;
        case Turn::Split: take([&](const Known& b) { return b.leads>1e4 ? kg : kNone; }); break;
        case Turn::Curl: take([&](const Known& b) { return b.pa>4e8 && b.hotK<500 ? kg : kNone; }); break;
        case Turn::Decay: { if (s.heavyWork<=0) { r.no=No::Absent; return r; } take([&](const Known& b) { return b.tight ? .1 : kNone; }); if (r.body>=0) r.cost+=s.heavyWork/nuclei::warms(nuclei::born(g.ageGyr)); break; }
        case Turn::Chain: { if (s.heavyWork<=0) { r.no=No::Absent; return r; } if (s.craft<kSort) { r.no=No::Learn; return r; } const auto h=pile(w); if (h.cost>1e20) { r.no=nuclei::chain(nuclei::born(g.ageGyr),nuclei::Slow::Heavy).k<1.03 && s.craft<kSort ? No::Learn : No::Weak; return r; } take([&](const Known& b) { return b.tight && b.hotK>=700 && b.pa>1e8 ? kg*(b.dense/7800)*(5e8/b.pa) : kNone; }); r.cost+=h.cost; break; }
        // Held by magnets, for no wall bears it: coils round a room of plasma, and a skin that takes the heat.
        case Turn::Merge: { if (g.rivers()<=0 && g.sea<=0) { r.no=No::Absent; return r; } if (!s.known[std::size_t(Turn::Drive)]) { r.no=No::Learn; return r; } take([&](const Known& b) { return b.leads>1e6 ? kg*3.6e7/b.leads : kNone; }); break; }
        default: take([&](const Known& b) { return b.hotK>=(t==Turn::Absorb || t==Turn::Glow ? 700 : 300) && b.pa>=(t==Turn::Push || t==Turn::Squeeze ? 1.5e7 : 0.) && (b.tight || (t!=Turn::Push && t!=Turn::Squeeze)) && !b.clear ? kg*b.dense/2500 : kNone; }); break;
    }
    return r;
}
/// To keep a watt for a night: kilograms by what holds the force. cost 1e30: that form does not keep.
inline Gear keep(const Shop& w, Form f) {
    Gear r; r.eff=.9; const double J=kNightJ; const auto take=[&](auto kg) { const auto q=w.least(kg); r.body=q.first; if (q.first>=0) { r.cost=q.second; r.no=No::None; } };
    switch (f) {
        case Form::Hot: case Form::Warm: r.eff=.8; take([&](const Known& b) { return b.hotK>1000 || (f==Form::Warm && b.tight) ? J/(800*(f==Form::Hot ? 500 : 60))*3 : kNone; }); break;
        case Form::Motion: take([&](const Known& b) { return b.hotK>1000 ? J/(w.s.ground.gravityG*choice::detail::kG*60) : b.pa>5e8 ? J/(b.pa/b.dense*.1) : kNone; }); break;      // a weight raised by sixty metres, or a wheel of thread
        case Form::Pressure: r.eff=.6; take([&](const Known& b) { return b.pa>1.5e7 && b.hotK>300 ? J/(b.pa/b.dense*.12) : kNone; }); break;
        case Form::Sap: take([&](const Known& b) { return b.tight ? J/3.4e6*.2 : kNone; }); break;
        case Form::Gas: take([&](const Known& b) { return b.tight ? J/5e7*30 : kNone; }); break;
        case Form::Current: r.eff=.75; if (w.s.craft<6) break; take([&](const Known& b) { return b.leads>1e6 ? J/1e5*2 : b.leads>1e4 ? J/1e5*2 : kNone; }); break;
        default: break;
    }
    return r;
}
/// The way of a form over `metres`: what it is led by, how much is lost, kilograms for a watt.
struct Line { double eff=0, cost=1e30, kgW=0; int body=-1; };
inline Line line(const Shop& w, Form f, double metres, double townW) {
    const State& s=w.s; const auto& g=s.ground; const double G=g.gravityG*choice::detail::kG, km=metres/1000; Line best; double worst=1e30;
    for (int i=0;i<kBodies;++i) { const double price=w.price[std::size_t(i)]; if (price<=0) continue; const auto& b=kBody[std::size_t(i)]; double kgW=-1, loss=0; const double safe=b.pa/5, span=std::sqrt(48*safe/(b.dense*G)); double posts=0;      // six metres of sag
        switch (f) {
            // A rope that runs, twenty metres a second: the force is its pull times its pace; it bends over a wheel at every post.
            case Form::Motion: if (b.pa<1e8 || b.tight!=(i==int(Body::Iron)) ) break; kgW=2*metres*b.dense/(safe*20); loss=metres/span*.012+metres*b.dense*G*.01/safe; posts=metres/span; break;
            // A taut thread that sings: swings of a tenth of its strength; they die out as the stuff itself dampens them, and at the posts.
            case Form::Sound: { if (b.rings<40 || b.pa<1e8 || b.clear || s.craft<5) break; const double d=b.pa/10, flow=d*d/(2*b.dense*b.sound), hz=10; kgW=metres*b.dense/flow; loss=2*3.14159*hz*metres/(b.rings*b.sound)+metres/span*.004; posts=metres/span; break; }
            // Water under pressure in a pipe: the wall weighs the same at any pressure, narrow pipes rub more.
            case Form::Pressure: { if (!b.tight || b.hotK<300) break; const double v=2, p=std::min(b.pa/10,1e7), d=std::sqrt(4*townW/(3.14159*p*v)); kgW=metres*8*b.dense/(b.pa*v); loss=.02*500*v*v*metres/(d*p); break; }
            case Form::Current: { if (b.leads<=0) break; const double V=b.alive ? 600 : s.craft>=8 ? 1e5 : s.craft>=6 ? 1e4 : 200, part=.08; kgW=4*metres*metres*b.dense/(b.leads*part*V*V); loss=part; posts=metres/std::max(span,30.); break; }
            case Form::Sap: { if (!b.alive || s.art(Art::Life)<10) break; kgW=metres*1e3/(3.4e9*.1)*(b.alive ? 1 : .5); loss=b.alive ? kgW*.5+.01*km : .02*km; break; }      // a living vein eats of what it carries
            case Form::Gas: { if (!b.tight || !g.lights) break; kgW=metres*3e-5*b.dense/1000; loss=.005*km+(g.tame ? 0 : .3); break; }
            case Form::Warm: case Form::Hot: { if (!b.tight || b.hotK<(f==Form::Hot ? 1100 : 390)) break; kgW=metres*2e-4*b.dense/1000; loss=(f==Form::Hot ? .25 : .05)*km; break; }
            case Form::Light: { if (!b.shines && !b.clear) break; if (g.clear<.3) break; const double wide=std::max(metres*.01,1.); kgW=b.dense*(b.shines ? .0008 : .004)*wide*wide/std::max(wide*wide*600,1.)*2; loss=metres*g.haze+.15; break; }      // the sun is no point: a beam a kilometre long is ten metres wide
        }
        if (kgW<0 || loss>1.6) continue; const double cost=kgW*price*30/b.lasts+posts*.6/std::max(townW,1e3)*60, eff=dmath::exp(-loss), score=(cost+.05)/eff; if (score<worst) { worst=score; best={eff,cost,kgW,i}; }
    }
    return best;
}
/// To share a flow out among so many houses it is split again and again; every joint takes its part: a wheel, a clamp, an elbow, a mirror.
inline double shared(Form f, double heads) { constexpr double joint[kForms]{.03,.03,.02,.03,.004,.001,.012,.003,.002}; return dmath::exp(-joint[std::size_t(f)]*dmath::log(std::max(heads,2.))/dmath::log(2.)); }
struct Node { double cost=1e30, eff=0; int from=-1; Step by; int level=0; };
using Nodes=std::array<Node,kForms*2>;       // form, then the same kept through the night
struct Shelf { std::array<Gear,kTurns> gear{}; std::array<Gear,kForms> keep{}; };
inline void spread(Nodes& n, const Shelf& q, int source, double calm=1) {     // calm: how many nights in a row a source may fail
    if (source>=0) for (int t=0;t<kTurns;++t) if (kLaw[std::size_t(t)].from==kForms+source && q.gear[std::size_t(t)].body>=0) { const bool steady=source>int(Source::Wind) && source!=int(Source::Field); const int to=kLaw[std::size_t(t)].to+(steady ? kForms : 0); const auto& r=q.gear[std::size_t(t)]; if (r.cost<n[std::size_t(to)].cost) n[std::size_t(to)]={r.cost,r.eff,-1,{std::int8_t(t),std::int8_t(r.body)},kLaw[std::size_t(t)].level}; }
    for (int round=0;round<4;++round) { const Nodes old=n;
        for (int t=0;t<kTurns;++t) { const auto& l=kLaw[std::size_t(t)]; const auto& r=q.gear[std::size_t(t)]; if (l.from>=kForms || r.body<0) continue; for (int k=0;k<2;++k) { const auto& a=old[std::size_t(l.from+k*kForms)]; auto& b=n[std::size_t(l.to+k*kForms)]; const double c=a.cost/r.eff+r.cost; if (a.cost<1e20 && c<b.cost*(1-1e-9)) b={c,a.eff*r.eff,l.from+k*kForms,{std::int8_t(t),std::int8_t(r.body)},std::max(a.level,l.level)}; } }
        for (int f=0;f<kForms;++f) { const auto& r=q.keep[std::size_t(f)]; const auto& a=old[std::size_t(f)]; auto& b=n[std::size_t(f+kForms)]; if (r.body<0 || a.cost>1e20) continue; const double c=a.cost/r.eff+r.cost*calm; if (c<b.cost*(1-1e-9)) b={c,a.eff*r.eff,f,{-1,std::int8_t(r.body)},a.level}; } }
}
inline std::vector<Step> trail(const Nodes& n, int at, int root) { std::vector<Step> o; for (int guard=0;at>=0 && at!=root && guard<12;++guard) { const auto& q=n[std::size_t(at)]; o.push_back(q.by); at=q.from; } std::reverse(o.begin(),o.end()); return o; }
} // namespace detail

/// What follows from the form that leads their force, for whoever draws or counts: how word goes, how machines choose, how loads go.
struct Follow { double wordMs=0, wordKm=0, gateS=0, gateJ=0; Said word{"",""}, gate{"",""}, go{"",""}, town{"",""}; };
inline Follow follow(const Net& n, const State& s) {
    Follow f; const auto& b=kBody[std::size_t(n.line)];
    switch (n.carrier) {
        case Form::Light: f={3e8,s.ground.sight/1000,1e-3,1e-12,{"вспышки по тем же зеркалам","flashes along the same mirrors"},{"заслонки, позже свет правит светом","shutters, later light rules light"},{"жар возят с собой в камне","heat is taken along in stone"},{"дома на виду друг у друга, без преград свету","houses in sight of each other"}}; break;
        case Form::Hot: case Form::Warm: f={1,n.reachKm,1,1,{"гонцы и дым","runners and smoke"},{"клапаны от тепла","valves moved by warmth"},{"котёл на колёсах","a boiler on wheels"},{"город тесно вокруг жара","a town close round its heat"}}; break;
        case Form::Motion: f={b.sound,n.reachKm,.02,1e-3,{"рывки бегущей нити","tugs of the running rope"},{"рычаги, защёлки и барабаны","levers, latches and drums"},{"цепляются за бегущую нить","they hook on to the running rope"},{"улицы лучами вдоль нитей","streets along the ropes"}}; break;
        case Form::Pressure: f={1400,n.reachKm,1e-3,1e-4,{"толчки в воде труб","beats in the water of the pipes"},{"струя отклоняет струю","a jet turns a jet"},{"капсулы гонит по трубам","capsules are driven through pipes"},{"город вдоль труб, у воды","a town along its pipes, by water"}}; break;
        case Form::Current: f={2e8,1e4,1e-9,1e-15,{"ток по проводу, потом волны без провода","current in a wire, later waves without one"},{"заряд запирает ток","a charge shuts a current"},{"поезда и повозки на токе","trains and carts driven by current"},{"город растёт куда угодно","a town may spread anywhere"}}; break;
        case Form::Sound: f={b.sound,n.reachKm,1e-6,1e-9,{"тот же звук, другой высоты","the same sound at another pitch"},{"звук запирает звук в кристалле и нити","sound shuts sound in thread and crystal"},{"вагон ловит дрожь нити под собой","a car catches the tremor of its thread"},{"всё натянуто и висит, дома настроены","all is taut and hung, houses are tuned"}}; break;
        case Form::Sap: f={100,n.reachKm,2e-3,1e-14,{"нерв вдоль жилы","a nerve along the vein"},{"нервная ткань решает сама","nerve tissue decides"},{"живые носильщики едят из жил","living porters feed at the veins"},{"город срастается в одно тело","the town grows into one body"}}; break;
        case Form::Gas: f={340,n.reachKm,1e-3,1e-4,{"свист в трубах","whistles in the pipes"},{"струя отклоняет струю","a jet turns a jet"},{"пузыри и моторы на газе","bladders and engines on gas"},{"город вдоль труб","a town along its pipes"}}; break;
    }
    return f;
}

/// What leads force leads word too, and can be made to choose. How much that adds to a watt is an estimate: two hundredths for every tenfold in how fast and far word goes, one for every tenfold in choices for a joule.
inline double wits(const Net& n, const State& s) { const auto f=follow(n,s); const auto tens=[](double x) { return std::max(dmath::log(std::max(x,1e-300))/2.302585,0.); }; return .02*tens(1+f.wordMs*f.wordKm/1000)+.01*tens(1/f.gateJ)*nation::Ground::ramp(6,10,s.craft); }

/// Every source with every form that could lead its force to a town. What pays best first.
inline std::vector<Net> nets(const State& s) {
    using namespace detail; const Shop w(s); Shelf shelf; for (int t=0;t<kTurns;++t) shelf.gear[std::size_t(t)]=gear(w,Turn(t)); for (int f=0;f<kForms;++f) shelf.keep[std::size_t(f)]=keep(w,Form(f));
    const auto& g=s.ground; const double each=std::clamp(s.watts*.15,60.,900.), townW=each*s.heads, sun=g.sunW(), balls=g.radius*g.radius/(6.371e6*6.371e6); const bool land=g.abode==nation::Abode::Land; std::vector<Net> out;
    for (int so=0;so<kSources;++so) {
        Nodes n{}; const bool sunny=so==int(Source::Sun) || so==int(Source::Field); const double calm=so==int(Source::Wind) && land ? 5 : 1; spread(n,shelf,so,calm); double most=0, far=1;
        switch (Source(so)) { case Source::Sun: case Source::Field: most=sun*s.landM2*.1; break; case Source::Wind: most=.06*4*3.14159*g.radius*g.radius*.5*g.air/1.2; far=3; if (g.under) most=(g.abode==nation::Abode::Floor ? 1e11 : 1e10)*balls; else if (!land) most*=.08; break; case Source::River: most=1.2e12*(s.landM2/1.5e14)*std::max(g.rivers()-150,0.)/750*g.gravityG; far=12; break;
            case Source::Deep: most=g.abode==nation::Abode::Land ? 3e12*g.heat : g.depths()>0 ? 3e10*g.heat*balls : 0; far=g.abode==nation::Abode::Springs ? .2 : 4+16/std::max(g.heat,.1)*.5; break; case Source::Wood: most=(g.coal ? 6e12 : 0)+s.landM2*g.fuel*.004; far=g.coal ? 5 : 8; break; case Source::Brine: most=2e12*g.shore*std::max(g.rivers()-150,0.)/750; far=15; break; case Source::Heavy: most=s.heavyTons*1e3*nuclei::splits()*(s.craft>=11 ? .5 : nuclei::born(g.ageGyr)*.7)/3.15e10; far=30; break; case Source::Faint: most=g.sea>0 || g.rivers()>0 ? 1e17*balls : 0; far=10; break; }      // GIVEN(aloof): thirty kilometres off, for what gets out falls round it. For a thousand years; later what does not split at a touch is made into what does
        for (int c=0;c<kForms;++c) {
            Net o; o.under=g.under; o.source=Source(so); o.carrier=Form(c); o.mostW=most; int start=-1; double low=1e30;
            for (int k=0;k<2;++k) if (n[std::size_t(c+k*kForms)].cost*(k ? 1 : 1.15)<low) { low=n[std::size_t(c+k*kForms)].cost*(k ? 1 : 1.15); start=c+k*kForms; }
            if (low>1e20) { o.no=No::Learn; out.push_back(o); continue; }
            const double tried=n[std::size_t(start)].eff, area=sunny ? townW/std::max(sun*tried,1e-6) : 0; o.km=far+.8+std::sqrt(area/3.14159)/1000*.7;      // fields of leaves lie farther off than a few bowls of light
            o.before=trail(n,start,-1); Line l=line(w,o.carrier,o.km*1000,townW); l.eff*=shared(o.carrier,s.heads); if (o.carrier==Form::Pressure) { int last=-1; for (const auto& q:o.before) if (q.turn>=0) last=q.turn; if (last==int(Turn::Swell) || last==int(Turn::SwellHot)) l.eff*=dmath::exp(-.05*o.km); }      // a hot gas presses only while it is hot, and in a pipe it cools
             if (l.body<0) { o.no=No::Weak; out.push_back(o); continue; } o.line=Body(l.body); o.lineKgKm=l.kgW/o.km; o.lineLoss=1-l.eff; o.no=No::None;
            for (double d=1;d<4000;d*=1.25) { const Line q=line(w,o.carrier,d*1000,townW); if (q.body<0 || q.eff<.5 || q.cost>.12) break; o.reachKm=d; }
            Nodes m{}; auto& root=m[std::size_t(start)]; root=n[std::size_t(start)]; root.cost=root.cost/l.eff+l.cost; root.eff*=l.eff; root.from=-1; spread(m,shelf,-1,calm); o.cost=0; o.eff=0;
            for (int k=0;k<kNeeds;++k) { const int want=int(kWanted[std::size_t(k)])+kForms; const auto& e=m[std::size_t(want)]; const double cost=e.cost, use=kValue[std::size_t(k)]*s.wattWork; o.served[std::size_t(k)]=cost*(1/o.lasts+1/s.patience)<use; o.needCost[std::size_t(k)]=cost;      // what does not pay stays with hands and hearths
                if (o.served[std::size_t(k)]) { o.cost+=kShare[std::size_t(k)]*cost; o.use+=kShare[std::size_t(k)]*use; o.after[std::size_t(k)]=trail(m,want,start); o.eff+=kShare[std::size_t(k)]*e.eff; o.level=std::max(o.level,e.level); } }
            if (o.use<=0) o.no=No::Senseless; else o.use+=wits(o,s)*s.wattWork;
            if (sunny) o.mostW=sun*s.landM2*.05*(so==int(Source::Field) ? g.grow : 1); o.mostW*=sunny ? o.eff : 1; if (o.no==No::None && s.people*each*.5*(sunny ? 1 : 1/std::max(o.eff,1e-6)*(so==int(Source::Wood) ? 1 : .35))>o.mostW) o.no=No::Full;
            out.push_back(std::move(o));
        }
    }
    std::stable_sort(out.begin(),out.end(),[&](const Net& a, const Net& b) { return (a.no==No::None ? gain(a,s.patience,false) : -1)>(b.no==No::None ? gain(b,s.patience,false) : -1); }); return out;
}

inline std::string told(const Net& n, bool ru) {
    const auto say=[&](const Said& q) { return std::string(ru ? q.ru : q.en); }; const auto steps=[&](const std::vector<Step>& v) { std::string o; for (const auto& s:v) { if (s.turn==int(Turn::Cool)) continue; if (!o.empty()) o+=" → "; o+=s.turn<0 ? (ru ? "запас на ночь" : "kept for the night") : say(lawSaid(Turn(s.turn),n.under)); if (s.body>=0) o+=" ("+say(kBody[std::size_t(s.body)].name)+")"; } return o; };
    std::string o=say(n.under && n.source==Source::Wind ? kCurrent : kSourceSaid[std::size_t(n.source)])+": "+steps(n.before)+(ru ? " → ведут " : " → led as ")+say(kFormSaid[std::size_t(n.carrier)])+" ("+say(kBody[std::size_t(n.line)].name)+")"; return o;
}
/// For Weigh.h, one useful watt. Its price is already at the prices of the year, so kg stays empty.
inline weigh::Option option(const Net& n) {
    weigh::Option o; o.id=std::uint32_t(n.id()); o.ru=told(n,true); o.en=told(n,false); o.no=n.no; o.heads=1; o.cost=n.cost; o.lasts=n.lasts; o.use=n.use; o.asks[std::size_t(Skill::Fine)]=std::int8_t(std::min(n.level,14));
    o.why={{{"доходит до дела","comes to use"},n.eff*100,"%"},{{"теряется в пути","is lost on the way"},n.lineLoss*100,"%"},{{"тянется на","reaches"},n.reachKm,"km"}}; return o;
}

struct Met { double year=0; Turn turn=Turn::Burn; };
struct Turned { double year=0; Net net; Follow after; double people=0, watts=0, craft=0; Net second; bool hasSecond=false; };      // second: the best that is led by another form
struct Tale {
    std::vector<Met> met; std::vector<Turned> turns; State last; std::uint64_t seed=1;
    /// Did they know this phenomenon in that year, and what led their force then; nullptr: nothing yet.
    bool knew(Turn t, double year) const { if (last.known[std::size_t(t)]) { for (const auto& m:met) if (m.turn==t) return m.year<=year; return true; } return false; }
    const Turned* at(double year) const { const Turned* o=nullptr; for (const auto& q:turns) if (q.year<=year) o=&q; return o; }
};

/// Everything that could be built in a year, for Choice.h. mostW: useful watts of it on the whole planet.
struct Offer { weigh::Option option; choice::Place place=choice::Place::Ground; double mostW=0; Form carrier=Form::Motion; int stock=0, serves=7; };      // stock: those with the same number live off the same wind, river or land under the sun; serves: bits of Need
constexpr double kTools=.03;       // work for what a watt is put to, millstones and looms, later whole works; less by .72 with every level of craft, as in Choice.h
inline std::vector<Offer> offers(const State& s) { std::vector<Offer> o; for (const auto& n:nets(s)) if (n.cost>0) { Offer q{option(n),choice::Place::Ground,n.mostW*(n.source==Source::Sun || n.source==Source::Field ? 1 : n.eff),n.carrier,int(n.source)+1,int(n.served[0])|int(n.served[1])<<1|int(n.served[2])<<2}; q.option.cost+=kTools*detail::pow(.72,s.craft); o.push_back(std::move(q)); } return o; }

/// How strongly a phenomenon shows itself where they live, against the Earth; 0: they cannot meet it yet.
inline double shows(const State& s, const detail::Shop& w, Turn t) {
    const auto& g=s.ground; const auto k=[&](Turn q) { return s.known[std::size_t(q)]; }; const bool metal=w.of(Body::Iron)>0 || w.of(Body::Copper)>0, current=k(Turn::Rub) || k(Turn::Eel) || k(Turn::Seam), hot=k(Turn::Burn) || k(Turn::Drop) || k(Turn::Mirror); const double hung=detail::airy(g);
    switch (t) {
        case Turn::Mirror: return metal ? g.clear*2 : 0; case Turn::Drop: return (w.of(Body::Glass)>0 ? 1 : .4)*g.clear*2; case Turn::Blow: return g.under ? g.blows()/64 : std::min(2.,g.air)*(g.abode==nation::Abode::Clouds ? .1 : 1); case Turn::Fall: return g.rivers()/900;
        case Turn::Depth: return g.depths(); case Turn::Burn: return g.lights && g.fuel>.1 ? (g.tame ? 1 : .05) : 0; case Turn::BurnGas: return k(Turn::Burn) && k(Turn::Rot) ? 1 : 0; case Turn::Rot: return g.grow*(g.under ? 1 : std::min(1.5,g.rainMm/900));
        case Turn::Osmosis: return w.of(Body::Film)>0 ? g.shore : 0; case Turn::Swell: return k(Turn::Push) && (hot || k(Turn::Depth)) ? 1 : 0; case Turn::SwellHot: return k(Turn::Push) && hot ? 1 : 0; case Turn::Muscle: return g.grow;
        case Turn::Alight: return g.grow*(k(Turn::Burn) ? .3 : 2); case Turn::Pluck: return .4+4*hung; case Turn::Rock: return k(Turn::Pluck) ? .3+4*hung : 0; case Turn::Sing: return hot && k(Turn::Pluck) ? .5+2*hung : 0;
        case Turn::Rub: return g.under ? 0 : .4+2*g.dry; case Turn::Pull: return current && !g.under ? .5+g.dry : 0; /* salt water leads every charge away */ case Turn::Induce: return current && metal ? (w.of(Body::Iron)>0 ? 1 : .15) : 0; case Turn::Drive: return k(Turn::Induce) ? 2 : 0;
        case Turn::Resist: case Turn::Spark: return current && (metal || w.of(Body::Carbon)>0) ? 1 : 0; case Turn::Free: return current && w.of(Body::Crystal)>0 ? 1 : 0; case Turn::Eel: return g.grow*(.3+g.shore); case Turn::Seam: return current && metal && w.of(Body::Copper)>0 ? 1 : 0;
        case Turn::Split: return current && k(Turn::Resist) ? 1 : 0; case Turn::Curl: return .3+3*hung;
        case Turn::Decay: return s.heavyWork>0 ? std::min(1/nuclei::warms(.0071)*nuclei::warms(nuclei::born(g.ageGyr)),5.) : 0; case Turn::Chain: return s.heavyWork<=0 ? 0 : nuclei::wild(g.ageGyr,g.rainMm>200,g.airPa*g.oxygenPermille/1000.) ? 1 : s.craft>=detail::kSort && k(Turn::Decay) && k(Turn::Spark) ? std::min(nuclei::born(g.ageGyr)/.0071,5.) : 0; case Turn::Merge: return s.craft>=detail::kSort && k(Turn::Decay) ? 1 : 0;
        default: return 1;
    }
}

inline State stateOf(const choice::Home& home, std::uint64_t seed) {
    State s; s.ground=home.ground; const auto& g=home.ground; s.landM2=4*3.14159*g.radius*g.radius*home.land; s.ironWork=home.ironWork; s.lightWork=home.lightWork; s.patience=home.folk.patience; s.senses=home.folk.senses;
    metals::World m; m.seed=seed; m.gravityG=g.gravityG; m.radiusM=g.radius; m.ageGyr=g.ageGyr; m.iron=g.iron; m.rust=g.rust; m.heat=g.heat; m.rainMm=g.rainMm; m.warmC=g.warmC; m.seaShare=g.sea; m.oxygenPa=g.airPa*g.oxygenPermille/1000; m.flux=g.flux; m.fuel=std::max(g.tame ? g.fuel : 0.,g.clear*std::min(1.,g.flux));
    const auto q=metals::lode(m)[std::size_t(metals::Metal::Copper)]; s.copperWork=q.lies && g.iron>.05 && g.abode!=nation::Abode::Roof && g.abode!=nation::Abode::Clouds ? q.work*metals::kYear/3000 : 0;      // a planet that got no iron got hardly any of what goes with it
    { const auto u=metals::lode(m)[std::size_t(metals::Metal::Uranium)]; if (u.lies && g.abode==nation::Abode::Land) { s.heavyWork=u.work*metals::kYear/3000; s.heavyTons=u.tonnes; } }
    for (Turn t:{Turn::Absorb,Turn::Leaf,Turn::Glow,Turn::Cool}) s.known[std::size_t(t)]=true; s.known[std::size_t(Turn::Burn)]=g.ember && g.tame; return s;
}
/// A people that lives on and meets one phenomenon after another. Who begins with force has come with it to a new world, and has met all of them at home. step(): so many of them, with so much force and craft, up to this year; what is new goes to met.
struct Life {
    State s; std::array<double,kTurns> beside{}, asks{}; double last=0; bool begun=false, asked=false; std::vector<Met> met;
    void step(double year, double people, double watts, double craft, double wattWork, double asks_=1) {
        const double dt=begun ? year-last : 0; if (!begun && watts>100) s.known.fill(true); begun=true; last=year; s.people=people; s.watts=watts; s.craft=craft; s.wattWork=wattWork; const detail::Shop w(s); if (!asked) for (std::size_t t=0;t<std::size_t(kTurns);++t) asks[t]=felt::asks(s.senses,kMark[t]); if (shows(s,w,Turn::Chain)>0 && !s.known[std::size_t(Turn::Decay)]) asks[std::size_t(Turn::Chain)]=felt::asks(s.senses,{.warmK=30}); asked=true;      // where the ore itself is alight, springs run hot over it
        for (int i=0;i<kTurns;++i) { const auto t=std::size_t(i); if (s.known[t] || craft<asks[t]) continue; beside[t]+=shows(s,w,Turn(i))*people*dt*(1+craft*.3)*asks_; if (beside[t]>=kLaw[t].met) { s.known[t]=true; met.push_back({year,Turn(i)}); } }
    }
};
/// Sources for choice::Home: with them Choice.h decides over chains of phenomena instead of over its own list. What would come with one or two levels more of craft is offered too, so that
/// it can become a goal. The answer remembers whom it serves; live() asks a copy of it, so every life begins anew.
inline choice::Sources sources(const choice::Home& home, std::uint64_t seed) {
    struct Memory { Life life; std::vector<choice::Source> had; int n=0; }; Memory first; first.life.s=stateOf(home,seed);
    return [m=std::move(first)](const weigh::Purse& p) mutable { auto& s=m.life.s; double c=0; for (double v:p.skill) c=std::max(c,v); m.life.step(p.year,p.people,p.watts,c,p.jouleWork*choice::detail::kYearS,p.asks); if (m.n++%4) return m.had; m.had.clear(); std::array<bool,1024> seen{};
        for (int ahead=0;ahead<3;++ahead) { State q=s; if (ahead) q.craft=std::floor(s.craft)+ahead; for (auto& o:offers(q)) { if (o.option.no!=No::None || seen[o.option.id]) continue; seen[o.option.id]=true; const double tools=kTools*detail::pow(.72,q.craft); o.option.cost=(o.option.cost-tools)*q.wattWork/std::max(o.option.use,1e-30)+tools;      // Choice.h asks for the price of one useful watt and does not read `use`: a net that only turns wheels must not look cheaper than one that lights and heats too
            if (ahead) o.option.asks[std::size_t(Skill::Fine)]=std::int8_t(std::min(q.craft,14.)); else o.option.asks={}; m.had.push_back({o.option,o.place,o.mostW,o.stock,o.serves}); } }
        return m.had; };
}
/// Joules a year of their work lays up in nuclei to be let go at once. A heap that goes on for years is slowed down on purpose; whoever knows it knows as well that nine parts in ten of what splits at a touch, and no slowing, are over before they fly apart.
// GIVEN(blow): a fifth of it splits in time. That is what was got after the first few years; the first gave a hundredth and a sixth.
inline double bursts(const State& s, bool chain) { if (!chain || s.heavyWork<=0 || s.craft<detail::kSort) return 0; const auto q=nuclei::sorted(nuclei::born(s.ground.ageGyr),.9); return .2*nuclei::splits()/(q.feed*s.heavyWork+q.parts*(7.2e8*s.wattWork/3.15e7+.002)); }
// GIVEN(starves): the level of what is alive at which they weigh what a plant takes up and see what it lacks: as we did about 1840; to come out of how finely they weigh.
constexpr double kStarves=7;
/// What of light they know to use in the void, for StarWork.h: the same life of phenomena, lived beside the one of sources().
inline choice::Skies skies(const choice::Home& home, std::uint64_t seed) {
    Life first; first.s=stateOf(home,seed); return [m=std::move(first)](const weigh::Purse& p) mutable { double c=0; for (double v:p.skill) c=std::max(c,v); m.step(p.year,p.people,p.watts,c,p.jouleWork*choice::detail::kYearS,p.asks); const auto k=[&](Turn t) { return m.s.known[std::size_t(t)]; };
        starwork::Can o; o.mirrors=k(Turn::Mirror); o.drops=k(Turn::Drop); o.seams=k(Turn::Seam); o.frees=k(Turn::Free); o.leaves=k(Turn::Leaf); o.magnets=k(Turn::Induce) && k(Turn::Drive); o.bursts=bursts(m.s,k(Turn::Chain)); if (p.skill[std::size_t(Skill::Living)]>=kStarves) o.feeds=nourish::cheapest(k(Turn::Spark),k(Turn::Split),p.skill[std::size_t(Skill::Heat)]).joule; return o; };
}
/// The home with chains of phenomena in place of the list of machines, roads off the planet out of Upways.h.
inline choice::Home with(choice::Home home, std::uint64_t seed) { home.sources=sources(home,seed); home.skies=skies(home,seed); home.ways=upways::ways(home,seed); return home; }
/// Goes through the years of a story of Choice.h: people, craft and force are taken from there, and what leads it too if the story was lived with with(); else that is found here. Give the same home
/// and seed: a story lived without with() has its people and years out of the list of machines in Choice.h.
inline Tale unfold(const choice::Home& home, const choice::Story& story, std::uint64_t seed, double to=1e9) {
    Tale o; Life life; life.s=stateOf(home,seed); State& s=life.s; int n=0; bool has=false; Net now; int wins=0, wished=-1;
    // In a story lived with sources() what leads is what they built, and gives the most for a hundred years on; else what pays best is taken.
    const auto built=[&](std::size_t i) { const auto own=[&](std::size_t k) { const int f=story.years[k].force; return f>0 && (f>>12&1) ? f&1023 : 0; }; const int id=own(i); int all=0, same=0; for (std::size_t k=i;k<story.years.size() && story.years[k].year<story.years[i].year+100;++k) if (const int q=own(k)) { ++all; same+=q==id; } return id && same*5>=all*3 ? id : 0; };
    for (std::size_t i=0;i<story.years.size();++i) { const auto& y=story.years[i]; if (y.year>to) break;
        const double at=std::max(y.people-y.away,1.); double c=0; for (float v:y.skill) c=std::max(c,double(v)); choice::detail::Now use{home}; for (std::size_t k=0;k<std::size_t(weigh::kSkills);++k) use.skill[k]=y.skill[k];
        life.step(y.year,at,y.homeW/at,c,choice::detail::handMore(home.folk,y.homeW/at,choice::detail::uses(use)),y.asks);
        if (n++%4) continue;
        auto all=nets(s); const Net* best=nullptr; const Net* second=nullptr; for (const auto& q:all) if (q.no==No::None) { if (!best) best=&q; else if (!second && q.carrier!=best->carrier) second=&q; } if (!best) { wished=-1; continue; }
        if (home.sources) {
            const int id=built(i); if (!id || (has && id==now.id())) continue; for (const auto& q:all) if (q.id()==id && q.cost>0 && !q.before.empty()) { now=q; now.no=No::None; has=true; Turned t; t.year=y.year; t.net=now; t.after=follow(now,s); t.people=at; t.watts=s.watts; t.craft=s.craft; for (const auto& z:all) if (z.no==No::None && z.carrier!=now.carrier) { t.second=z; t.hasSecond=true; break; } o.turns.push_back(std::move(t)); break; }
            continue; }
        // What stands is counted as it would be made today, but only its mending: a new one has to be better by all its first cost.
        if (has) for (const auto& q:all) if (q.source==now.source && q.carrier==now.carrier && q.no!=No::Learn) { const No was=q.no; now=q; now.no=was; }
        const double fresh=gain(*best,s.patience,false); if (has && now.no==No::None && ((best->source==now.source && best->carrier==now.carrier) || fresh<gain(now,s.patience,true))) { wished=-1; continue; }
        if (best->id()!=wished) { wished=best->id(); wins=0; } if (++wins*20<s.patience && has) continue; wished=-1;      // nobody tears down what stands before the better one has been better for a while
        now=*best; has=true; Turned t; t.year=y.year; t.net=now; t.after=follow(now,s); t.people=at; t.watts=s.watts; t.craft=s.craft; if (second) { t.second=*second; t.hasSecond=true; } o.turns.push_back(std::move(t));
    }
    o.met=life.met; o.last=s; o.seed=seed; return o;
}
} // namespace aiverse::genesis::phenomena

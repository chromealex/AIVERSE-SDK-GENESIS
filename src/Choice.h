#pragma once
// GENESIS, a people that decides for itself: what pays is built, what does not is left, and nobody tells it what comes next.
//
// There is no list of steps here and no discovery with a date. A thing is put together of parts: what force it catches and how (Form), of what (Stuff), where
// it stands (Place). Every some years all such things are gone through. Physics says which cannot be, and why; for the others the work they take and what they
// give are counted, and the people puts its spare work into what pays back soonest, if within its patience. What it cannot make yet is counted too: when the
// gain is worth the learning, it learns that. Everything built changes what force, matter and room there is, and so the next choice.
//
//   choice::Home home; home.ground=...; home.folk=...; home.sun=...; home.bodies=...;     // the planet, its people, its star and what may be dug
//   const auto s=choice::live(home,-10000,6000);     // s.choices: every new thing with what else was weighed; s.years: people, watts, share of the star
//
// A sphere round the star is in no list. There is "a sheet that turns light into force, of such stuff, on an orbit of its own round the star"; how near, StarSwarm.h
// says. It becomes a sphere when they keep adding to it because it pays, and it stays small, or never comes, when it does not. `ends` says what holds them.
//
// The unit of cost is the work of one for a year. Physics is simple and right to a factor of some; what work things take, and how hard they are to learn, are
// estimates (docs/choice.md). No engine, no renderer, no files, no chance; the same on every machine.
#include "Craftwork.h"
#include "DetMath.h"
#include "Kindred.h"
#include "Metals.h"
#include "StarSwarm.h"
#include "Weigh.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace aiverse::genesis::choice {
using nation::Said; using weigh::Skill; using weigh::kSkills; using weigh::Stuff; using weigh::kStuffs; using weigh::No; using weigh::kNos; using weigh::kNoSaid; using weigh::kMatter;

enum class Form : std::uint8_t { Beasts, Wheel, Tide, Sails, Bore, Engine, Mirror, Leaf, Sheet, Ring }; inline constexpr int kForms=10;
enum class Place : std::uint8_t { Ground, Sea, Orbit, Star }; inline constexpr int kPlaces=4;
enum class Care : std::uint8_t { Wild, Tended, Bred, Watered, Lamps }; inline constexpr int kCares=5;                   // food
enum class Rise : std::uint8_t { Rocket, Thread, River, Beam, Bladder, Slope }; inline constexpr int kRises=6;                          // ways off the planet
enum class Room : std::uint8_t { Wheels, OtherStars }; inline constexpr int kRooms=2;                                   // where to live when the planet is full
enum class Kind : std::uint8_t { Power, Food, Rise, Room, Tools };                                                      // Tools: finer work for what force there is; form: the level
struct Folk { double kg=65, lives=70, grown=16, foodW=110, patience=23, saves=.35, births=.02, calms=.7, enough=1e5, curious=.001; };          // patience: years in which a thing must give back its work; saves: share of spare work put into new things; births: growth a year in plenty; calms: how much of it ease takes away; enough: W a head past which nothing more is wanted; curious: share of all their force they would give to see what lies beyond
/// What may be dug beyond the home. Leave out worlds that are lived on or are to be.
struct Rock { std::string name; double kg=0, radiusM=0, liftJkg=0; bool icy=false, giant=false; };
/// A way to have force that somebody else thought up (Home::sources). option: for one useful watt; its use is not read, live() knows what a watt is worth to them. id: 1..1023, the same
/// for the same thing in every year. mostW: how much of it the whole planet has. stock: those with the same number, 1..15, live off one river or one wind: what one takes, the others lack; 0: its own. serves: what it is good for, bits of kNeeds.
struct Source { weigh::Option option; Place place=Place::Ground; double mostW=0; int stock=0, serves=7; };
/// What force goes to in a town: motion, warmth, light; shares of it. Who only warms cannot stand in for who turns: warmth and light are wanted in proportion to what turns, and 500 W a head at least.
inline constexpr std::array<double,3> kNeeds{.6,.3,.1}; inline double needs(int bits) { double v=0; for (int i=0;i<3;++i) if (bits>>i&1) v+=kNeeds[std::size_t(i)]; return v; }
using Sources=std::function<std::vector<Source>(const weigh::Purse&)>;
/// Metal from small bodies, once they are off the planet (Skymetal.h): so many kilograms a year beyond the planet, at so much work each. Beyond: who asks, and how much they build there in a year, kg.
struct Haul { double kgYear=0, work=0; };
struct Beyond { double up=0, away=0, buildKg=0, waste=25; };      // up: the year they left the planet; waste: force of their way up over that of the orbit
using Quarry=std::function<Haul(const weigh::Purse&, const Beyond&)>;
/// What the years do to a people and its land (Decline.h). Strain: how it stands at the end of a step; feeds: how many the fields would feed on fresh land in even years; grows, room: growth a year as it is and at the most;
/// tilled, watered: shares of `feeds` that are planted, and that are led water; level: how far each skill has come; met: how many reach one another in their work; drawn: force by Source::stock, 0: fire engines of our own list, W; kg: work for a kilogram, 0: they cannot have it. Fate: who is left, what is still known, share of `feeds` the land gives, share of what is known that is set down (without marks what is found is mostly forgotten, however well they count).
struct Strain { double year=0, dt=5, people=0, feeds=0, grows=0, room=0, hand=1, watts=0, met=800, tilled=0, watered=0; bool up=false; std::array<double,kSkills> level{}; std::array<double,16> drawn{}; std::array<double,kStuffs> kg{}; };
struct Fate { double people=0, bounty=1, inMarks=1; std::array<double,kSkills> level{}; };
using Years=std::function<Fate(const Strain&)>;
// GIVEN(pace): how fast practice teaches: set on the Earth by the year of the first way up; the one number that has to stay until learning itself is worked out.
struct Home { nation::Ground ground; Folk folk; starswarm::Sun sun; double au=1, land=.5; std::vector<Rock> bodies; double starsLy=5; double ironWork=-1, lightWork=-1; Sources sources{}; double pace=.013; Quarry quarry{}; Years fate{}; };       // land: share of the planet that is dry; starsLy: to the next star; ironWork, lightWork: years of bare hands for a kilogram out of its own ground, 0: no ore of it, -1: not told, then as Weigh.h has it (ores() fills them); sources: asked every five years with what they have and know; when given, its answers stand on land and at sea instead of all of Form x Stuff; pace: how fast practice teaches, set once on Earth so that it is off its planet about when it really was: .013 with our own list, .0119 with phenomena::sources, whose first machines are cheaper; quarry: asked every five years once they are off the planet; without it all they build out there comes from home and from bodies; fate: asked every five years; without it land never tires, no year is bad and nothing is forgotten

/// What metals lie in the ground of the planet and what they cost there (Metals.h). Light metal is the cheapest of aluminium, magnesium and titanium that lies.
inline void ores(Home& h, std::uint64_t seed) {
    const auto& g=h.ground; metals::World w; w.seed=seed; w.gravityG=g.gravityG; w.radiusM=g.radius; w.ageGyr=g.ageGyr; w.iron=g.iron; w.rust=g.rust; w.heat=g.heat; w.rainMm=g.rainMm; w.warmC=g.warmC; w.seaShare=g.sea; w.oxygenPa=g.airPa*g.oxygenPermille/1000; w.flux=g.flux; w.fuel=std::max(g.tame ? g.fuel : 0.,g.clear*std::min(1.,g.flux)); const auto all=metals::lode(w);
    constexpr double year=metals::kYear/3000;      // a year of work has 2000 hours there and 3000 here
    const auto of=[&](metals::Metal m) { const auto& q=all[std::size_t(m)]; return q.lies ? q.work*year : 0; }; h.ironWork=of(metals::Metal::Iron);  h.lightWork=0; for (auto m:{metals::Metal::Aluminium,metals::Metal::Magnesium,metals::Metal::Titanium}) if (const double c=of(m);c>0 && (h.lightWork<=0 || c<h.lightWork)) h.lightWork=c;
}
struct Thing {
    Kind kind=Kind::Power; std::uint8_t form=0; Stuff stuff=Stuff::Earth; Place place=Place::Ground; No no=No::None;
    double cost=0, gives=0, most=0, lasts=30, pays=0;      // cost: work for a unit (a watt, one fed, one housed; the whole of a way up); gives: work a year for a unit; most: units there can be; pays: share of its cost it gives back in a year
    double toll=0, prize=0; std::array<std::int8_t,kSkills> asks{};       // toll: work to learn what it asks; prize: what it is then worth to them within their patience
    std::uint16_t own=0; std::uint8_t stock=0, serves=7; double keep=0;      // own: id of a Source, 0: one of ours; stock, serves: see Source; keep: work a year to keep a unit
    int key() const { return own ? 1<<12|own : ((int(kind)*16+form)*8+int(stuff))*4+int(place); }
};
struct Weighed { int key=0; No no=No::None; double pays=0; };
struct Choice { double year=0; Thing what; bool learnt=false; int looked=0, could=0; std::vector<Weighed> others; double people=0, watts=0, more=0; };     // learnt: a goal is set, not a thing built; others: the best that lost; more: how much of the force it gives in the end, W
struct Year { double year=0, people=0, away=0, homeW=0, awayW=0, cover=0, spare=0, fed=0, hand=1; std::array<float,kSkills> skill{}; std::array<float,kStuffs> kg{}; int force=-1; std::array<float,3> dread{}; float urge=0; };     // away: those who live off the planet; spare: years of work left when all have eaten; hand: what one at home does against bare hands; kg: work for a kilogram, 0: they cannot have it; force: key of what gives the most; dread: what they reckon to lose in a year, as a share of all they make, while they live on one world, round one star, in one galaxy; urge: share of all their force that goes to ships to other stars for that and out of curiosity
enum class Held : std::uint8_t { Growing, Few, Dark, Bound, Content, Light, Machines, Matter };
inline constexpr std::array<Said,8> kHeldSaid{{{"ещё растут","still growing"},{"их слишком мало, чтобы учиться дальше","too few of them to learn more"},{"ни одна сила не окупается: бедная планета или мало терпения","no force pays its way: a poor planet or little patience"},{"с планеты не уйти","no way off the planet"},{"им хватает того, что есть","they have enough"},{"весь свет звезды уже собран","all the light of the star is gathered"},{"рой растёт так быстро, как машины делают машины","the swarm grows as fast as machines make machines"},{"собирать не из чего","nothing to make them of"}}};
struct Story { std::vector<Choice> choices; std::vector<Year> years; Held ends=Held::Growing; std::array<long,kNos> refused{}; long weighed=0; double sheetAu=0; Stuff sheetOf=Stuff::Iron; starswarm::Make make=starswarm::Make::Mirror; std::map<int,std::array<std::string,2>> names; double knew=1e9; };      // names: of what came from Home::sources, ru and en; knew: the year they understood that one world can be lost; 1e9: never

namespace detail {
inline double exp(double x) { return dmath::exp(std::clamp(x,-600.,600.)); }
inline double pow(double x, double y) { return x>0 ? exp(y*dmath::log(x)) : 0; }
constexpr double kYearS=31557600, kG=9.80665;

struct Shape { Said name; int heat, fine, living, reckon; double kgW, lasts; };         // what it asks to know; kgW: kilograms a watt of the bulk around, at home
// GIVEN(collectors): ready forms to gather force in the void, and a list of machines for homes without Home::sources; to come out of phenomena (docs/given.md).
inline constexpr Shape kShape[kForms]{
    {{"живая тяга","living draught"},0,0,2,0,0,12},{{"колёса на реках","wheels on rivers"},0,2,0,0,2,40},{{"колёса на приливе","wheels on the tide"},0,3,0,0,8,30},{{"ветряки","wind sails"},0,2,0,0,1,20},
    {{"скважины к жару недр","bores to the heat below"},6,7,0,4,1.5,30},{{"огненные машины","fire engines"},5,5,0,2,.3,25},{{"зеркала с двигателем","mirrors with an engine"},4,5,0,3,.4,30},{{"листья, дающие ток","leaves that give current"},0,7,9,6,.05,15},{{"полотна, где свет становится током","sheets that turn light into current"},7,9,0,7,.05,30},{{"звезда в магнитном кольце","a star in a ring of magnets"},10,10,0,9,.02,40}};
inline constexpr Said kPlace[kPlaces]{{"на суше","on land"},{"в море","at sea"},{"на орбите планеты","in orbit of the planet"},{"на своих орбитах у звезды","on orbits of their own round the star"}};
struct Tend { Said name; int living, fine; double yield, cost; };            // yield: W of food on a square metre of good ground; cost: work for one fed
// GIVEN(food): five ways to have food; to come out of what plants and animals need.
inline constexpr Tend kTend[kCares]{{{"собирать дикое","gather what grows wild"},0,0,.00001,0},{{"сажать и ухаживать","plant and tend"},1,0,.0008,.5},{{"выводить сорта","breed the best kinds"},4,1,.03,1.2},{{"вести воду на поля","lead water to the fields"},2,3,.003,1.5},{{"растить под лампами ярусами","grow in tiers under lamps"},6,6,0,3}};
struct Lift { Said name; int heat, fine, spin, reckon, sky; double work, waste; };      // work: the whole way; waste: energy spent over that of the orbit
// GIVEN(ways-up): six ways off the planet and the work of each; to come out of engines and loads.
inline constexpr Lift kLift[kRises]{{{"ракеты","rockets"},7,9,0,8,8,3e6,25},{{"нить до орбиты","a thread to orbit"},0,9,8,8,8,2e7,4},{{"река железа","a river of iron"},8,9,0,8,8,3e7,4},{{"пузырь и луч","a bladder and a beam"},6,10,6,9,8,8e6,30},{{"ракеты с пузыря","rockets from a bladder"},7,9,5,8,8,3.6e6,21},{{"разгон по склону и ракеты","a run up a slope and rockets"},8,9,0,8,8,3e6,18}};      // the beam: a third of its force is light, two fifths of that heat the gas, a fifth is lost on the way
// GIVEN(rooms): two kinds of homes beyond the planet; to come out of what a body needs in the void.
inline constexpr Said kRoom[kRooms]{{"дома, что вращаются в пустоте","turning homes in the void"},{"корабли к другим звёздам","ships to other stars"}};

/// Work of one for a year, against bare hands, when so many watts serve everyone.
inline double hand(double w, double enough) { const double x=w*enough/(w+enough); return 1+pow((x+30)/40,.62)-pow(.75,.62); }
inline double handMore(double w, double enough) { const double d=std::max(w*.01,.01); return (hand(w+d,enough)-hand(w,enough))/d; }

struct Now {
    const Home& home; std::array<double,kSkills> skill{}, learnt{}; double people=3000, away=0, area=0, landM2=0, sunW=0; std::vector<std::pair<Thing,double>> power{}, food{}; double fedMost=0; int rise=-1; Stuff riseOf=Stuff::Iron;
    starswarm::Swarm swarm{}; Haul haul{}; double upSince=0, built=0; double homeW=0, orbitW=0, awayRoom=0, movedW=0; std::vector<double> dug{}; double digKg=0; bool matter=true;
    int level(Skill s) const { return int(skill[std::size_t(s)]+1e-9); }
    double heatK() const {
        const auto& g=home.ground; const int h=level(Skill::Heat); double t=0; if (g.lights && g.tame && g.fuel>.1) t=1050+130*h; else if (g.lights && h>=5) t=1300;      // where all things burn, only in a shut pit
        if (g.heat>.9) t=std::max(t,1100.); if (g.clear>.2 && h>=3 && (t>=1450 || level(Skill::Heat)>=6)) t=std::max(t,2800.); if (perHead()>300 && h>=6) t=3000; return t;
    }
    double perHead() const { return homeW/std::max(people-away,1.); }
    /// What its ground asks for a kilogram of a metal; -1: not told.
    double lode(Stuff s) const { return s==Stuff::Iron ? home.ironWork : s==Stuff::Light ? home.lightWork : -1; }
    double there(Stuff s) const { const auto& g=home.ground; if (const double w=lode(s);w>=0) return w>0 ? 1 : 0; switch (s) { case Stuff::Earth: return 1; case Stuff::Living: return g.grow; case Stuff::Thread: return std::sqrt(g.grow); case Stuff::Iron: return g.iron>.05 ? std::min(1.,.2+g.rust*.5+g.iron) : 0; case Stuff::Glass: return 1; case Stuff::Light: return .5; default: return std::sqrt(g.grow); } }
    /// Work for a kilogram, less the better they know it.
    double kgWork(Stuff s) const { const auto& m=kMatter[int(s)]; const double over=skill[std::size_t(m.skill)]-m.level; return (lode(s)>0 ? lode(s) : m.work)*std::max(pow(.6,std::max(over,0.)),.05)/std::max(there(s),.05); }
    /// Share of the work in space that hands still do.
    double hands() const { return std::max(1/(1+exp(2.5*(skill[std::size_t(Skill::Reckon)]-9))),1e-7); }
};
/// Grams of a sheet in space on a square metre: thinner with every level, down to what the stuff allows.
inline double thin(const Now& n, Stuff s) { const double least=s==Stuff::Living ? 1.5 : s==Stuff::Carbon ? 1 : s==Stuff::Thread ? 1.5 : 3.75; return std::max(least,1000*pow(.3,std::max(n.skill[std::size_t(Skill::Sky)]-7,0.))); }
inline starswarm::Sheet sheet(const Now& n, Form f, Stuff s) {
    using starswarm::Make; auto q=starswarm::sheetOf(f==Form::Leaf ? Make::Leaf : s==Stuff::Carbon || s==Stuff::Thread ? Make::Sail : Make::Mirror,thin(n,s),kMatter[int(s)].hotK); return q;
}
inline void ask(const Now& n, Thing& t, Skill s, int level) { auto& a=t.asks[std::size_t(s)]; a=std::int8_t(std::max<int>(a,level)); if (n.level(s)<level && t.no==No::None) t.no=No::Learn; }
inline void deny(Thing& t, No no) { if (t.no==No::None || t.no==No::Learn || t.no==No::Way) t.no=no; }
/// Can they have the stuff at all? What learning can mend is only asked for.
inline void made(const Now& n, Thing& t, bool out=false) {
    const auto& m=kMatter[int(t.stuff)]; const auto& g=n.home.ground; if (n.there(t.stuff)<=.05 && !out) return deny(t,No::Absent); ask(n,t,m.skill,m.level); if (m.heatK<=n.heatK()) return;
    // The heat that is to be had once they know enough: a fire that can be kept, a mirror that needs a first metal, a current.
    if (g.lights && g.tame && g.fuel>.1) ask(n,t,Skill::Heat,std::min(10,int((m.heatK-1050)/130)+1)); else if (m.heatK<=1300 && g.lights) ask(n,t,Skill::Heat,5); else if (n.perHead()>300) ask(n,t,Skill::Heat,6); else deny(t,No::Heat);
}
/// The heat a planet can shed: two degrees more, and a fifth of its light held off once they can hang a shade before the star.
inline double sheds(const Now& n) { return n.area*(2.4+(n.rise>=0 ? .2*.7*n.sunW : 0)); }

inline Thing power(const Now& n, Form f, Stuff s, Place p) {
    Thing t; t.kind=Kind::Power; t.form=std::uint8_t(f); t.stuff=s; t.place=p; const auto& g=n.home.ground; const auto& m=kMatter[int(s)]; const auto& q=kShape[int(f)]; const bool out=p>=Place::Orbit; const double G=g.gravityG;
    const bool light=f==Form::Mirror || f==Form::Leaf || f==Form::Sheet;
    if (out ? !light : p==Place::Sea && (f==Form::Beasts || f==Form::Wheel || f==Form::Bore || f==Form::Engine || f==Form::Ring)) { deny(t,No::Senseless); return t; }
    if (f==Form::Leaf ? s!=Stuff::Living : s==Stuff::Living && (f==Form::Sheet || f==Form::Mirror || f==Form::Engine || f==Form::Ring)) { deny(t,No::Senseless); return t; } if (f==Form::Beasts && s!=Stuff::Living) { deny(t,No::Senseless); return t; }
    if (f==Form::Beasts) { if (g.grow<.1) deny(t,No::Absent); } else made(n,t,out);
    ask(n,t,Skill::Heat,q.heat); ask(n,t,Skill::Fine,q.fine); ask(n,t,Skill::Living,q.living); ask(n,t,Skill::Reckon,q.reckon);
    double kgW=q.kgW, most=0; const double wind=.5*g.air*340*.3;        // 7 m/s, cubed; a third of it is caught
    switch (f) {
        case Form::Beasts: most=n.landM2*g.grow*.00015; t.cost=.03; break;
        case Form::Wheel: most=1.2e12*(n.landM2/1.5e14)*std::max(g.rainMm-150,0.)/750*G; if (most<1e9) deny(t,No::Source); if (s==Stuff::Thread || s==Stuff::Earth || s==Stuff::Glass) deny(t,No::Weak); break;
        case Form::Tide: most=g.moons>0 ? 3e10*g.shore*(n.area/5.1e14) : 0; if (g.moons<1) deny(t,No::Source); if (s==Stuff::Earth || s==Stuff::Thread) deny(t,No::Weak); break;
        case Form::Sails: { most=(p==Place::Sea ? .08*g.sea : .06)*n.area*.5*g.air/1.2; if (s==Stuff::Earth || s==Stuff::Glass) deny(t,No::Weak); if (g.air<.15) deny(t,No::Air); kgW=3*(30*G+20)*(m.dense/7800)*std::sqrt(5e8/m.strong)/std::max(wind*.35,1.); if (p==Place::Sea) kgW*=1.6; break; }
        case Form::Bore: most=3e12*g.heat*(n.area/5.1e14); if (m.strong<4e8 || s==Stuff::Thread) deny(t,No::Weak); kgW=q.kgW/std::max(g.heat,.05); break;
        case Form::Engine: most=(g.coal ? 6e12 : 0)+n.landM2*g.fuel*.004; if (!g.lights || !g.tame) deny(t,No::Air); else if (g.fuel<.1) deny(t,No::Source); if (m.hotK<800) deny(t,No::Melts); if (s==Stuff::Earth || s==Stuff::Glass || s==Stuff::Carbon) deny(t,No::Weak); if (!g.coal) kgW*=3; break;
        case Form::Mirror: if (!m.shines) deny(t,No::Dull); if (!out) { const double w=1361*g.flux/4*g.clear*(1-g.cloud*.5)*.22; most=w*n.landM2*.06; kgW=q.kgW+12*std::sqrt(G)/std::max(w,.1); if (g.clear<.15) deny(t,No::Source); } break;
        case Form::Leaf: if (!out) { const double e=std::min(.12,.02+.012*std::max(n.skill[std::size_t(Skill::Living)]-6,0.)), w=1361*g.flux/4*(1-.6*g.cloud)*e; most=w*n.landM2*.3*g.grow; kgW=q.kgW+12/std::max(w,.1); } break;
        case Form::Sheet: if (s==Stuff::Earth || s==Stuff::Iron) deny(t,No::Dull); if (!out) { const double w=1361*g.flux/4*(1-.6*g.cloud)*.2; most=w*n.landM2*.15; kgW=q.kgW+6/w; } break;
        case Form::Ring: if (!m.leads || !m.shines) deny(t,No::Dull); most=sheds(n); break;
    }
    if (out) {
        ask(n,t,Skill::Sky,p==Place::Star ? 10 : 9); ask(n,t,Skill::Reckon,9); if (p==Place::Star) ask(n,t,Skill::Reckon,10); if (n.rise<0 && t.no<=No::Learn) { if (t.no==No::None) t.no=No::Way; }
        const auto q2=sheet(n,f,s); const auto o=p==Place::Star ? starswarm::Orbit{} : starswarm::orbitAt(n.home.sun,q2,n.home.au);
        if (p==Place::Orbit) { if (!o.holds) deny(t,No::Melts); const double hill=n.home.au*starswarm::kAu*pow(g.gravityG*kG*g.radius*g.radius/(3*n.home.sun.gm),1/3.); most=o.wattsM2*starswarm::kPi*hill*hill*.01; kgW=q2.kgM2/std::max(o.wattsM2,1.)*1.5; }        // a tenth of the way to where the star pulls more
        else { double au=n.home.au*.12; starswarm::Orbit b; for (;au<n.home.au;au*=1.1) { b=starswarm::orbitAt(n.home.sun,q2,au,.3); if (b.holds) break; } if (!b.holds) deny(t,No::Melts); most=starswarm::powerOf(n.home.sun,q2,au,starswarm::coverFor(q2,.7)); kgW=q2.kgM2/std::max(b.wattsM2,1.)*2; }
        // What is not lifted from home is dug by machines that run themselves the more, the better they reckon.
        const double hands=n.hands(); double kg=n.kgWork(s)*(n.there(s)>.05 ? 1 : .15)*8*std::max(hands,1e-6); if (s==Stuff::Iron && n.haul.kgYear>0) kg=std::min(kg,n.haul.work); t.cost=kgW*kg+kgW*q2.makeJkg/kYearS*1e-4;
    } else if (f!=Form::Beasts) t.cost=(kgW*n.kgWork(s)*(1+q.fine*.5))*(p==Place::Sea ? 1.5 : 1)+kgW*m.joule/kYearS*.02;
    // And what uses the force has to be made as well: millstones, looms, later whole works.
    if (!out) t.cost+=.03*pow(.72,n.skill[std::size_t(Skill::Fine)]);
    t.lasts=std::min(q.lasts,m.lasts); if (f==Form::Beasts) t.lasts=q.lasts; t.most=most; return t;
}
inline Thing feed(const Now& n, Care c, Place p) {
    Thing t; t.kind=Kind::Food; t.form=std::uint8_t(c); t.stuff=Stuff::Living; t.place=p; const auto& g=n.home.ground; const auto& q=kTend[int(c)]; ask(n,t,Skill::Living,q.living+(p==Place::Sea ? 2 : 0)); ask(n,t,Skill::Fine,q.fine);
    if (p>=Place::Orbit || (p==Place::Sea && (c==Care::Watered || c==Care::Lamps))) { deny(t,No::Senseless); return t; }
    const double wet=c==Care::Watered ? std::max(g.grow,.6) : g.grow, shore=c==Care::Wild ? g.sea*n.area*.05*.02 : 0, ground=p==Place::Sea ? g.sea*n.area*.05*.4 : n.landM2*.35*wet+shore; if (g.grow<.02 && p!=Place::Sea && shore<=0) deny(t,No::Absent);      // what the sea leaves in reach of those who stand on its shore feeds them where nothing grows on land
    if (p==Place::Sea && g.sea<.02) deny(t,No::Absent); if (c==Care::Watered && (g.rainMm>650 || g.sea<.05)) deny(t,No::Senseless);
    t.most=ground*q.yield/n.home.folk.foodW; t.cost=q.cost*(p==Place::Sea ? 1.6 : 1); t.lasts=40;
    if (c==Care::Lamps) { const double each=n.home.folk.foodW/.03; t.most=sheds(n)/(each*1.5); if (n.perHead()<1500) deny(t,No::Source); }
    return t;
}
inline double uses(const Now& n);
inline Thing rise(const Now& n, Rise r, Stuff s) {
    Thing t; t.kind=Kind::Rise; t.form=std::uint8_t(r); t.stuff=s; t.place=Place::Orbit; const auto& g=n.home.ground; const auto& m=kMatter[int(s)]; const auto& q=kLift[int(r)]; const double vo=std::sqrt(g.gravityG*kG*g.radius);
    made(n,t); ask(n,t,Skill::Heat,q.heat); ask(n,t,Skill::Fine,q.fine); ask(n,t,Skill::Spin,q.spin); ask(n,t,Skill::Reckon,q.reckon); ask(n,t,Skill::Sky,q.sky); double work=q.work;
    if (s==Stuff::Earth || s==Stuff::Glass) deny(t,No::Weak);
    // Hot gas: 3900 m/s on the way. What air and weight take of it: more under a heavy column of air, little from a bladder that hangs above it; a slope with magnets gives the first 1600.
    if (r==Rise::Rocket || r==Rise::Bladder || r==Rise::Slope) {
        if (m.strong<1e8) deny(t,No::Weak); if (m.hotK<600) deny(t,No::Melts); const double column=g.airPa/(g.gravityG*kG)/1.033e4, lost=r==Rise::Bladder ? 450 : r==Rise::Slope ? 700+200*column-1600 : 700+200*column, ratio=exp((vo*1.18+lost)/3900); if (ratio>25) deny(t,No::Weak);
        if (r==Rise::Bladder) { if (g.air<.3) deny(t,No::Air); work*=std::sqrt(1.2/std::max(g.air,.1)); } if (r==Rise::Slope && ((s!=Stuff::Iron && s!=Stuff::Light) || column>2)) deny(t,s==Stuff::Iron || s==Stuff::Light ? No::Air : No::Dull);
        work*=ratio/8*std::sqrt(m.dense/2700); if (r==Rise::Slope) work+=2.5e6; if (!g.lights) work*=1.2; if (g.oxygenPermille>300 && s!=Stuff::Carbon) work*=2.5; }
    if (r==Rise::Thread) { const double turn=2*starswarm::kPi/(g.dayHours*3600), mu=g.gravityG*kG*g.radius*g.radius, far=dmath::exp(dmath::log(mu/(turn*turn))/3), hang=mu*(1/g.radius-1/far)-.5*turn*turn*(far*far-g.radius*g.radius); const double best=m.strong*pow(1.35,std::max(n.skill[std::size_t(Skill::Spin)]-6,0.)), taper=hang/(best/1.5/m.dense); if (taper>12) deny(t,No::Weak); work*=1+exp(taper)/400; }
    if (r==Rise::River) { if (s!=Stuff::Iron) deny(t,No::Dull); if (vo*2>2.2e4) deny(t,No::Weak); work*=vo/6000; }
    if (r==Rise::Beam) { if (s!=Stuff::Living && s!=Stuff::Thread) deny(t,No::Dull); const double lifts=g.air; if (lifts<.3) deny(t,No::Air); const double ratio=exp(vo/4500); if (ratio>12) deny(t,No::Weak); work*=ratio/3*std::sqrt(1.2/std::max(lifts,.1)); }
    // Ten thousand tonnes a year have to go up it as well.
    t.cost=work+1e7*n.home.folk.patience*.5*vo*vo*q.waste/kYearS*handMore(n.perHead(),uses(n)); t.lasts=1e9; t.most=1; return t;
}
inline constexpr Said kTools{"тоньше делать машины, чтобы силе нашлось больше дела","finer machines, so that force finds more to do"};
/// Watts a head that their machines can put to use: a millstone takes one, a loom ten, a works thousands.
inline double uses(const Now& n) { return std::min(n.home.folk.enough,4*pow(2.6,n.skill[std::size_t(Skill::Fine)])); }
inline Said nameOf(Kind k, int form) { return k==Kind::Power ? kShape[form].name : k==Kind::Food ? kTend[form].name : k==Kind::Rise ? kLift[form].name : k==Kind::Room ? kRoom[form] : kTools; }
} // namespace detail

/// "mirrors with an engine, of iron, on land"
inline std::string told(int key, bool ru) {
    const auto kind=Kind(key>>9); const int form=(key>>5)&15; const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; std::string o=say(detail::nameOf(kind,form)); if (kind==Kind::Tools) o+=(ru ? ", ступень " : ", step ")+std::to_string(form);
    if ((kind==Kind::Power && form!=int(Form::Beasts)) || kind==Kind::Rise) o+=std::string(ru ? " из " : ", of ")+say(kMatter[(key>>2)&7].name);
    if ((kind==Kind::Power && form!=int(Form::Beasts)) || (kind==Kind::Food && Place(key&3)==Place::Sea)) o+=std::string(ru ? " " : ", ")+say(detail::kPlace[key&3]); return o;
}

/// The same for a story, where some things may have come from Home::sources.
inline std::string told(const Story& s, int key, bool ru) { const auto at=s.names.find(key); return at!=s.names.end() ? at->second[ru ? 0 : 1] : key>>12 ? std::string{} : told(key,ru); }

/// The temper of a people, out of its body, its planet and the way it lives; nothing in it is set by hand for one people or another.
///   births, patience  from how long they grow and live.
///   calms             how much of its growth a people loses in ease. A child then costs its parents time, and more of it where fewer help (band) and where it weighs more
///                     against what an arm carries (load, which has the weight of the planet in it). For us (a band of 25, 65 kg, 1 g) growth ends in ease, as it did in rich lands.
///   curious           a bigger head for its body, and more company to tell of what was found.
///   saves             more where a dry or cold season has to be lived through; enough: a bigger body wants more force about it.
/// How strongly each of them works is an estimate (docs/choice.md).
// GIVEN(temper): the powers in folkOf(), patience as a third of a life and the share that is saved are estimates; to come out of how bodies raise children and store food.
inline constexpr double kBand=40;      // those who help each other, on the scale of Sapience.h: what comes to think on the Earth itself has 36 to 44
inline Folk folkOf(const kindred::Traits& t, double rainMm) {
    using detail::pow; Folk f; f.kg=t.massKg; f.lives=t.lifeYears; f.grown=t.grownYears; f.foodW=110*t.foodKgDay/1.7; f.patience=t.lifeYears/3; f.births=.32/t.grownYears;
    const double burden=.3*t.massKg/std::max(t.loadKg,1.), care=pow(kBand/std::max(t.band,4),.5)*pow(burden/.9,.3); f.calms=std::clamp(care,.3,1.1);
    f.saves=.35+.1*std::max(nation::Ground::ramp(700,150,rainMm),nation::Ground::ramp(14,-4,t.warmC)); f.enough=1e5*pow(t.massKg/65,.75);
    f.curious=std::clamp(.001*pow(t.headM/(.23*pow(t.heightM/1.7,.45)),3)*pow(std::max(t.band,4)/kBand,.5),.0001,.03); return f;
}
/// The year they first leave their planet; 1e9: never.
inline double upYear(const Story& s) { for (const auto& c:s.choices) if (!c.learnt && c.what.kind==Kind::Rise) return c.year; return 1e9; }
/// The same story by another calendar: every year moved by so much. Nation.h counts from today, live() from the year 10000 before our own era.
inline void move(Story& s, double years) { for (auto& c:s.choices) c.year+=years; for (auto& y:s.years) y.year+=years; if (s.knew<1e8) s.knew+=years; }

/// What those bring along who come to a new world: how many they are, what they know, how many years back they remember, and the force for each that came with the ship, as sheets for the light of their new sun. of(): what a story had come to in a year.
struct Seed { double people=0, remembers=0, watts=5000; std::array<double,kSkills> skill{}; };
inline Seed of(const Story& s, double year, double people) { Seed o; o.people=people; double wrote=1e9; for (const auto& y:s.years) if (y.year<=year) { if (wrote>1e8 && y.skill[std::size_t(Skill::Reckon)]>=1) wrote=y.year; for (std::size_t i=0;i<std::size_t(kSkills);++i) o.skill[i]=y.skill[i]; } if (wrote<1e8) o.remembers=year-wrote; return o; }

/// The whole life of a people from a few bands on. A second at the most. With a seed: of a colony. What they know is not lost, but so few cannot ply all trades; it comes back as they grow.
inline Story live(const Home& home, double from=-10000, double to=9000, const Seed& seed={}) {
    using namespace detail; Story o; auto ask=home.sources; auto dig=home.quarry; auto fate=home.fate; double bounty=1, inMarks=1; /* what they remember is of this life alone */ Now n{home}; const auto& g=home.ground; const auto& folk=home.folk; n.area=4*starswarm::kPi*g.radius*g.radius; n.landM2=n.area*home.land; n.sunW=1361*g.flux/4; n.dug.resize(home.bodies.size(),0.);
    constexpr double dt=5; const double first=2500; const auto lore=[&](double l) { return first*(pow(4,l)-1)/3; }; const auto levelOf=[&](double work) { return dmath::log(1+3*work/first)/dmath::log(4.); };
    std::vector<int> seen; const auto fresh=[&](int k) { if (std::find(seen.begin(),seen.end(),k)!=seen.end()) return false; seen.push_back(k); return true; }; Thing goal; bool aims=false; bool starred=false; Thing star; std::vector<Thing> all; int stuck=0;
    // One world can be lost to a rock from the sky or to its own fires below, a star to its age or to another that bursts near by, a galaxy to hardly anything. Shares of a year.
    // GIVEN(dread): how often a world, a star, a galaxy is lost: rough counts, not worked out for the system they live in.
    const double risk[3]{1e-6*(.3+g.heat),2e-9+1/std::max(1e10*pow(home.sun.gm/1.32712440018e20,-2.5)-g.ageGyr*1e9,1e6),1e-11}; double wrote=1e9, saved=0; if (seed.people>0) { for (std::size_t i=0;i<std::size_t(kSkills);++i) n.learnt[i]=lore(seed.skill[i]); if (seed.remembers>0) wrote=from-seed.remembers; Thing w=power(n,Form::Sheet,Stuff::Thread,Place::Ground); w.no=No::None; n.power.push_back({w,seed.people*seed.watts}); }
    { Thing w=feed(n,Care::Wild,Place::Ground); n.food.push_back({w,w.most}); n.people=seed.people>0 ? seed.people : w.most*.5; if (seed.people>0) n.food.back().second=std::max(w.most,seed.people*1.5); }
    for (double year=from;year<to;year+=dt) {
        // What there is. The finer a craft, the more heads it takes to keep all its trades.
        const double met=std::max(std::min(n.people,800.),n.people*std::clamp(std::max(.0005+n.perHead()/1500,seed.people/std::max(n.people,1.)),0.,1.)), trades=dmath::log(std::max(met/100,1.))/dmath::log(4.);      // met: those whose work reaches one another: at least the bands that marry each other, some eight hundred, however few live on the planet; a colony begins as one town
        for (int i=0;i<kSkills;++i) n.skill[std::size_t(i)]=std::min({levelOf(n.learnt[std::size_t(i)]),trades,14.});
        double fed=0; for (auto& f:n.food) { if (f.first.form) f.second*=1-dt/200; fed+=f.second; } const double feeds=fed; fed*=bounty; const double can_=uses(n); double homeW=0, orbitW=0; for (auto& p:n.power) { p.second*=1-dt/std::max(p.first.lasts*3,dt); (p.first.place==Place::Orbit ? orbitW : homeW)+=p.second; } n.homeW=homeW; n.orbitW=orbitW;       // a third of what wears out is not mended out of the daily work
        const double atHome=std::max(n.people-n.away,1.), awayW=orbitW+n.swarm.powerW, x=homeW/atHome, y=awayW/std::max(n.away,1.), h=hand(x,can_), spare=atHome*std::max(h-.9,0.)+(n.away>1 ? n.away*std::max(hand(y,folk.enough)-.9,0.) : 0); double purse=folk.saves*spare*dt; const double full=purse, idle=atHome*std::max(1-.9/std::max(h,.9),0.)+(n.away>1 ? n.away*std::max(1-.9/std::max(hand(y,folk.enough),.9),0.) : 0), minds=folk.saves*idle*dt;      // engines dig and carry, but only people think: learning is counted in years of free people
       
        const double most=sheds(n), full_=atHome/std::max(fed,1.), tight=std::clamp((full_-.6)/.35,0.,1.); const double watt=handMore(x,can_), wattAway=n.away>1 ? handMore(y,folk.enough) : watt, one=std::max(h-.9,.05);      // one: what one more gives over what he eats
        // Everything that can be thought of. A thing of space serves those who live there, or sends its force home while the planet can still shed the heat.
        weigh::Purse have; if (home.sources || (home.quarry && n.rise>=0)) {
            have.year=year; have.people=atHome; have.watts=x; have.spare=std::max(h-.9,0.); have.hand=h; have.patience=folk.patience; have.jouleWork=watt/kYearS; have.skill=n.skill; for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) have.kg[std::size_t(i)]=n.kgWork(t.stuff); } }
        if (home.quarry && n.rise>=0) n.haul=dig(have,{n.upSince,n.away,n.built,kLift[n.rise].waste});
        all.clear(); if (home.sources) {
            for (const auto& q:ask(have)) { const auto& a=q.option; if (a.id<1 || a.id>1023 || q.place>=Place::Orbit) continue; Thing t; t.own=std::uint16_t(a.id); t.stock=std::uint8_t(q.stock>0 && q.stock<16 ? q.stock : 0); t.serves=std::uint8_t(q.serves&7 ? q.serves&7 : 7); t.place=q.place; t.no=a.no; t.asks=a.asks; t.lasts=a.lasts; t.keep=a.keep; t.most=q.mostW; t.cost=a.cost+a.joule*have.jouleWork; for (std::size_t i=0;i<std::size_t(kStuffs);++i) t.cost+=a.kg[i]*have.kg[i];
                for (int i=0;i<kSkills;++i) if (a.asks[std::size_t(i)]>n.level(Skill(i)) && t.no==No::None) t.no=No::Learn; if (t.cost<=0 && t.no<=No::Way) t.cost=1e-9; o.names.emplace(t.key(),std::array<std::string,2>{a.ru,a.en}); all.push_back(t); } }
        for (int f=0;f<kForms;++f) for (int s=0;s<kStuffs;++s) for (int p=home.sources ? int(Place::Orbit) : 0;p<kPlaces;++p) all.push_back(power(n,Form(f),Stuff(s),Place(p)));
        for (int c=0;c<kCares;++c) for (int p=0;p<2;++p) all.push_back(feed(n,Care(c),Place(p))); if (n.rise<0) for (int r=0;r<kRises;++r) for (int s=0;s<kStuffs;++s) all.push_back(rise(n,Rise(r),Stuff(s)));
        int could=0; double had[1<<13]; for (double& v:had) v=0; for (const auto& p:n.power) had[p.first.key()]+=p.second; for (const auto& f:n.food) had[f.first.key()]+=f.second;
        double byForm[kForms]{}; for (const auto& p:n.power) if (p.first.place<Place::Orbit) (p.first.own ? had[0] : byForm[p.first.form])+=p.first.own ? 0 : p.second; const auto used=[&](const Thing& t) -> double& { return t.own ? had[t.key()] : byForm[t.form]; };
        double taken[16]{}; for (const auto& p:n.power) if (p.first.stock) { double all_=p.first.most; for (const auto& t:all) if (t.own==p.first.own && t.no<=No::Learn) all_=t.most; taken[p.first.stock]+=p.second/std::max(all_,1e-9); }      // share of each river, wind and sun that is taken
        double had_[8]{}; for (const auto& p:n.power) if (p.first.place<Place::Orbit) had_[p.first.serves]+=p.second;
        const auto given=[&](int bits) { double w=0; for (int m=1;m<8;++m) w+=had_[m]*needs(m&bits)/needs(m); return w; }; const auto wanted=[&](const Thing& t) { return t.serves&1 ? 1e300 : needs(t.serves)*std::max(given(1)/kNeeds[0],atHome*500)-given(t.serves); };
        const auto left=[&](const Thing& t) { return t.stock ? (1-taken[t.stock])*t.most : t.most-used(t); }; double outPays=0, outWorth=0;
        for (auto& t:all) {
            if (t.kind==Kind::Power) { const bool out=t.place>=Place::Orbit; t.gives=out ? std::max(wattAway,homeW<most*.8 ? watt*.4 : 0.) : watt; if (!out && t.no<=No::Learn && (homeW>=most || left(t)<=t.most*.02 || wanted(t)<=atHome*5)) t.no=No::Full; if (t.place==Place::Orbit && t.no==No::None && (orbitW>=t.most || (starred && t.pays<star.pays*.5))) t.no=No::Full; }
            else if (t.kind==Kind::Food) { t.gives=one*tight; if (t.form==0 || (t.no<=No::Learn && had[t.key()]>=t.most*.98)) t.no=No::Full; }
            if (t.kind!=Kind::Rise) t.pays=t.no<=No::Way && t.cost>0 ? (t.gives-t.keep)/t.cost-1/(3*t.lasts) : 0; ++o.weighed; ++o.refused[std::size_t(t.no)]; could+=t.no==No::None;
            for (int i=0;i<kSkills;++i) if (t.asks[std::size_t(i)]>n.skill[std::size_t(i)]) t.toll+=std::max(lore(t.asks[std::size_t(i)])-n.learnt[std::size_t(i)],0.);
            if (n.rise<0 && t.kind==Kind::Power && t.place>=Place::Orbit && t.no<=No::Way) { const double w=(t.pays*folk.patience-1)*t.cost*homeW*.3-t.toll; if (w>outWorth) { outWorth=w; outPays=t.pays; } }
        }
        // What they have dug up of old deaths, craters and the ages of stars tells them that all can be lost at once. They look as far ahead as they remember back, to their first
        // reckoning, and would give a year what they stand to lose in it. Patience is in it twice over: it is what makes a far loss count.
        // GIVEN(insight): the levels of reckoning and of the living at which they understand that one world can be lost.
        if (wrote>1e8 && n.level(Skill::Reckon)>=1) wrote=year; double dread[3]{}; if (n.level(Skill::Reckon)>=9 && n.level(Skill::Living)>=4) { if (o.knew>1e8) o.knew=year; for (int i=0;i<3;++i) dread[i]=std::min(risk[i]*(year-wrote)*folk.patience/23,.1); }
        const double urge=o.knew<1e8 ? std::min(folk.curious+dread[1]+dread[2],.1) : 0;
        // What room and force beyond the planet are worth: a third more than all they have, and homes for those who will not fit.
        const double crowd=std::clamp((homeW/most-.02)/.3,0.,1.), hopes=folk.patience; const double beyond=outPays>0 ? outWorth+crowd*one*atHome*.2*hopes : 0, safe=n.away<1e6 ? dread[0]*atHome*h*hopes : 0;      // safe: what a second home is worth to them, until they have one
        double paysNow[2][2]{}; for (const auto& t:all) if (t.no==No::None && t.kind<=Kind::Food) { double& q=paysNow[int(t.kind)][t.place>=Place::Orbit]; q=std::max(q,t.pays); }
        Thing wish; for (auto& t:all) {
            if (t.kind==Kind::Rise) { t.prize=t.no<=No::Learn ? beyond+safe-t.cost : 0; if (t.no==No::None) t.pays=(beyond+safe)/(t.cost*hopes); }
            else { const double units=t.kind==Kind::Power ? std::min(t.most,std::max(.5*(t.place>=Place::Orbit ? homeW+awayW : homeW),atHome*30)) : std::min(t.most-had[t.key()],atHome*.6); t.prize=std::min(((t.gives-t.keep)*std::min(hopes,t.lasts)-t.cost)*units,full/dt*hopes*.5*hopes*std::max(t.pays-std::max(paysNow[int(t.kind)][t.place>=Place::Orbit],1/hopes),0.)); if (n.rise<0 && t.kind==Kind::Power && t.place>=Place::Orbit) t.prize=0; }
            if (t.no==No::Learn && t.toll>0 && *std::max_element(t.asks.begin(),t.asks.end())<=trades && t.prize>t.toll*1.5 && t.prize/t.toll>wish.prize/std::max(wish.toll,1e-9)) wish=t;
        }
        const auto note=[&](const Thing& t, bool learnt) { Choice c; c.year=year; c.what=t; c.learnt=learnt; c.looked=int(all.size()); c.could=could; c.people=n.people; c.watts=homeW+awayW; std::vector<const Thing*> r; for (const auto& a:all) if (a.kind==t.kind && a.key()!=t.key() && (a.no==No::None || (learnt && a.no==No::Learn && a.prize>0))) r.push_back(&a);
            const auto worth=[&](const Thing* a) { return learnt ? a->prize/std::max(a->toll,1.) : a->pays; }; std::stable_sort(r.begin(),r.end(),[&](const Thing* a, const Thing* b) { return worth(a)>worth(b); }); for (std::size_t i=0;i<r.size() && i<3;++i) c.others.push_back({r[i]->key(),r[i]->no,r[i]->pays});
            // And what the world itself forbids: the same of another stuff first, then other forms.
            int shut=0; for (int near=1;near>=0;--near) for (const auto& a:all) if (shut<3 && a.kind==t.kind && a.kind!=Kind::Tools && (a.form==t.form)==(near==1) && a.place==t.place && a.no>No::Way && a.no!=No::Senseless && a.no!=No::Full) { bool said=false; for (const auto& w:c.others) said=said || w.no==a.no; if (!said) { c.others.push_back({a.key(),a.no,0}); ++shut; } }
            o.choices.push_back(std::move(c)); };
        const auto before=n.learnt;
        { Thing t; t.kind=Kind::Tools; const int up=n.level(Skill::Fine)+1; if (up<=14) { t.form=std::uint8_t(up); t.asks[std::size_t(Skill::Fine)]=std::int8_t(up); t.no=No::Learn; t.toll=std::max(lore(up)-n.learnt[std::size_t(Skill::Fine)],1.); const double more=std::min(folk.enough,4*pow(2.6,up)); t.prize=(hand(x*1.5,more)-hand(x,can_)-(hand(x*1.5,can_)-hand(x,can_)))*atHome*hopes; all.push_back(t); if (up<=trades && t.prize>t.toll*1.5 && t.prize/t.toll>wish.prize/std::max(wish.toll,1e-9)) wish=t; } }
        // Learning: a goal is kept until it is reached. What is not counted and written down is mostly forgotten, so a part always goes into reckoning. Work itself teaches a little too.
        if (aims) { bool done=true; for (int i=0;i<kSkills;++i) done=done && n.learnt[std::size_t(i)]>=lore(goal.asks[std::size_t(i)])*(1-1e-9); if (done) aims=false; }
        if (!aims && wish.toll>0) { goal=wish; aims=true; if (fresh(goal.key()|1<<14)) note(goal,true); }
        // GIVEN(marks-keep): that two fifths of what reckoning keeps hangs on marks; to come out of how much of what is found a head can carry.
        if (aims) { double give=minds*.4; purse*=.6; { const double count=n.skill[std::size_t(Skill::Reckon)], keeps=.03*pow(.0005,1-std::min(count/9,1.)*(.6+.4*inMarks)); n.learnt[std::size_t(Skill::Reckon)]+=give*.15*keeps; give*=.85*keeps; } for (int i=0;i<kSkills && give>0;++i) if (const double lacks=lore(goal.asks[std::size_t(i)])-n.learnt[std::size_t(i)];lacks>0) { const double q=std::min(lacks,give); n.learnt[std::size_t(i)]+=q; give-=q; } stuck=0; } else ++stuck;
        // GIVEN(planting): six billion years of life until seed is planted without aim: set on the Earth.
        if (n.level(Skill::Living)<1) n.learnt[std::size_t(Skill::Living)]+=lore(1)*atHome*dt/6e9;      // seed dropped by the fire comes up: whoever gathers for long enough learns to plant, with no aim at it. Six billion years of life: two thousand years for the three million of the Earth
        { const auto practise=[&](Skill s, double part, double upTo) { if (n.skill[std::size_t(s)]<upTo) n.learnt[std::size_t(s)]+=minds*part*home.pace; }; practise(Skill::Fine,.0004,4); practise(Skill::Living,.0004,4); for (const auto& p:n.power) if (p.second>.05*homeW) { const auto& m=kMatter[int(p.first.stuff)]; practise(m.skill,.002,m.level+(p.first.place>=Place::Orbit ? 6 : 3)); practise(Skill::Fine,.001,6); } if (n.rise>=0) { practise(Skill::Sky,.03,14); practise(Skill::Reckon,.03,14); } }
        // A new craft is learnt by those who grow up with it: a level in some twenty years at the quickest.
        for (int i=0;i<kSkills;++i) { auto& l=n.learnt[std::size_t(i)]; l=std::min(l,lore(std::max(n.skill[std::size_t(i)],levelOf(before[std::size_t(i)]))+dt/(folk.grown*(1.2+5*(1-nation::Ground::ramp(0,7,n.skill[std::size_t(Skill::Reckon)])))))); }
        // A way up is one great work: it is begun when the purse of their patience can carry it.
        if (n.rise<0) { const Thing* up=nullptr; for (const auto& t:all) if (t.kind==Kind::Rise && t.no==No::None && t.prize>0 && t.cost<full/dt*hopes*.5 && (!up || t.cost<up->cost)) up=&t; if (up) { n.rise=up->form; n.riseOf=up->stuff; n.upSince=year; purse=std::max(0.,purse-up->cost*.3); note(*up,false); } }
        // Building: the best first, each by no more than so much a year, until the purse is empty or nothing pays.
        std::vector<Thing*> row; for (auto& t:all) if (t.no==No::None && t.kind!=Kind::Rise && t.place!=Place::Star && t.pays>1/hopes) row.push_back(&t); std::stable_sort(row.begin(),row.end(),[](const Thing* a, const Thing* b) { return a->pays>b->pays; }); double grewHome=0, grewFood=0, grewOut=0;
        for (Thing* t:row) { if (purse<=0) break; double lim; if (t->kind==Kind::Power) { const bool out=t->place==Place::Orbit; double& grew=out ? grewOut : grewHome; const double want=out ? std::max((homeW+awayW)*.2,1e9) : std::max(homeW*.18,atHome*3); lim=std::min(want-grew,out ? t->most-orbitW : std::min(left(*t),wanted(*t))); if (!out) lim=std::min(lim,most-homeW-grewHome); if (lim<=0) continue; lim=std::min(lim,purse/t->cost); grew+=lim; if (!out) { used(*t)+=lim; had_[t->serves]+=lim; if (t->stock) taken[t->stock]+=lim/std::max(t->most,1e-9); } }
            else { lim=std::min({fed*.12-grewFood,t->most-had[t->key()],purse/t->cost}); if (lim<=0) continue; grewFood+=lim; }
            purse-=lim*t->cost; auto& to_=t->kind==Kind::Power ? n.power : n.food; bool found=false; for (auto& p:to_) if (p.first.key()==t->key()) { p.second+=lim; p.first.cost=t->cost; found=true; } if (!found) to_.push_back({*t,lim});
            }
        for (const auto& t:all) if (t.kind<=Kind::Food && t.place!=Place::Star) { double has=0; for (const auto& p:t.kind==Kind::Power ? n.power : n.food) if (p.first.key()==t.key()) has=p.second; if (has>(t.kind==Kind::Power ? .05*(homeW+awayW) : .05*fed) && has>0 && fresh(t.key())) note(t,false); }
        // At the star. Of all sheets that could fly there the one that pays best is taken once and for all, and grows as machines, matter and need allow.
        if (!starred && n.rise>=0) { const Thing* s=nullptr; for (const auto& t:all) if (t.kind==Kind::Power && t.place==Place::Star && t.no==No::None && t.pays>1/hopes && (!s || t.pays>s->pays)) s=&t; if (s) { starred=true; star=*s; note(*s,false); const auto q=sheet(n,Form(s->form),s->stuff); const auto b=starswarm::bestOrbit(home.sun,q,.3); n.swarm.au=b.au; o.sheetAu=b.au; o.sheetOf=s->stuff; o.make=q.make; } }
        // Those who live away: homes of what the bodies are made of, as fast as these can be dug and force allows; and when that is not enough, ships.
        const double ease=std::clamp((h-6)/14,0.,1.), grows=folk.births*(.03+.97*std::clamp((h-1)/4,0.,1.))*(1-folk.calms*ease);      // where all is scarce most children die; growth ends with us between one kilowatt a head and five
        double want=n.away*folk.enough*.6, placed=0; const double outNeed=homeW>=most*.8 ? homeW*.05 : 0;      // what home still asks for when the planet is full: a little, it could not shed more
        if (n.rise>=0 && awayW>0) {
            const double kgHome=2e4, hands=n.hands(), born=n.away*(exp(grows*dt)-1), leave=atHome*std::max(grows,0.)*dt*std::max(crowd,.02), wants=born+leave; double can=wants, kg=0, joule=0;
            can=std::min(can,(purse+full*.3)/(kgHome*(1e-3*hands+1e-9)*2)); can=std::min(can,std::max(awayW/8000-n.away,0.)); double need=can*kgHome; const double free=5e6*wattAway/kYearS+n.haul.work; const auto fetch=[&] { const double q=std::min({need-kg,n.haul.kgYear*dt,std::max(purse,0.)/std::max(n.haul.work,1e-12)}); if (q>0) { kg+=q; joule+=q*5e6; purse-=q*n.haul.work; } };      // metal of small bodies has no weight to be lifted against
            double moons=1e30; for (const auto& b:home.bodies) moons=std::min(moons,(5e6+2*b.liftJkg/(b.giant ? .015 : .6))*wattAway/kYearS); const bool first=n.haul.kgYear>0 && free<moons; if (first) fetch(); for (std::size_t i=0;i<home.bodies.size() && need>kg;++i) { const auto& b=home.bodies[i]; const double good=b.giant ? .015 : .6, rest=(b.kg*.98-n.dug[i])*good, quick=4*starswarm::kPi*b.radiusM*b.radiusM*.9*starswarm::kSigma*1.296e11/std::max(b.liftJkg/good,1.)*kYearS*dt, q=std::min({need-kg,rest,quick}); if (q<=0) continue; n.dug[i]+=q/good; kg+=q; joule+=q*(5e6+2*b.liftJkg/good); } if (!first && n.haul.kgYear>0 && need>kg) fetch();
            n.built=wants*kgHome/dt;
            if (joule>awayW*.4*kYearS*dt) { const double k=awayW*.4*kYearS*dt/joule; kg*=k; joule*=k; } placed=kg/kgHome; n.away+=placed; n.people+=std::max(placed-leave,0.); if (placed>0 && fresh(int(Kind::Room)<<9)) { Thing t; t.kind=Kind::Room; t.stuff=star.stuff; t.place=Place::Orbit; note(t,false); }
            want+=n.away*8000+(wants*kgHome*2e7)/(kYearS*dt);
            // Ships for the sake of not being on one world, and to see: out of the force they have, and no more than that share of it.
            if (n.level(Skill::Sky)>=11 && urge>0) { const double each=kgHome*pow(std::min(home.starsLy*299792458/(4*folk.lives),.1*299792458.),2); saved+=urge*(homeW+awayW)*kYearS*dt; if (saved>each*1e4 && fresh((int(Kind::Room)<<9)|32)) { Thing t; t.kind=Kind::Room; t.form=1; t.stuff=star.stuff; t.place=Place::Star; t.cost=starred ? each*star.cost/(star.lasts*kYearS) : 0; note(t,false); } }
            // Homes for the rest are at other stars. A ship takes the same home along; the slower, the cheaper, but none shall fly longer than four lives.
            const double left=std::max(wants-placed,0.), v=std::min(home.starsLy*299792458/(4*folk.lives),.1*299792458.), each=kgHome*v*v; if (n.level(Skill::Sky)>=11 && left>wants*.2) {
                // Weighed as all else: a place aboard costs its home and the force to speed it up, at what force costs them. Whoever leaves pays out of what he can save within his patience; dearer than that and nobody flies, and nobody needs the force.
                const double price=starred ? each*star.cost/(star.lasts*kYearS)+kgHome*(1e-3*hands+1e-9)*2 : 1e30, own=folk.saves*std::max(hand(y,folk.enough)-.9,0.), seats=price<own*hopes ? std::min(left,std::max(purse,0.)/price) : 0, W=seats*each/(kYearS*dt); want+=W; purse-=seats*price;
                if (seats>0 && awayW*.3*kYearS*dt>each*1e4 && fresh((int(Kind::Room)<<9)|32)) { Thing t; t.kind=Kind::Room; t.form=1; t.stuff=star.stuff; t.place=Place::Star; t.cost=price; t.gives=own; t.pays=own/price; note(t,false); } }
        }
        // Their own planet is kept in seven tenths of its light, until the swarm has fifty times all the light that falls on it: from then on mirrors that send it back cost less than stopping.
        const bool lamps=n.swarm.powerW>50*n.sunW*n.area;
        if (starred) { const auto q=sheet(n,Form(star.form),star.stuff); std::vector<starswarm::Body> b; for (const auto& r:home.bodies) if (!r.giant) b.push_back({r.radiusM,6.6743e-11*r.kg/(r.radiusM*r.radiusM),r.icy,std::max(r.liftJkg-6.6743e-11*r.kg/r.radiusM,0.)}); starswarm::Give give; give.years=dt; give.gaveW=.02*homeW+.2*orbitW; give.gaveKg=full*.1/dt/std::max(.02*n.hands(),1e-6); give.gaveKg=std::min(give.gaveKg,1e8+n.haul.kgYear); n.built+=std::max(give.gaveKg,1e8); give.wantW=want*1.3+outNeed; give.mostCover=lamps ? 1 : starswarm::coverFor(q,.7); starswarm::grow(n.swarm,home.sun,q,b,give); }
        // People: as many as are fed; ease calms them.
        if (fate) {
            Strain w; w.year=year; w.dt=dt; w.people=std::max(n.people-n.away,1.); w.feeds=feeds+grewFood; w.grows=grows; w.room=folk.births*(1-folk.calms*ease); w.hand=h; w.watts=x; w.met=met; w.up=n.rise>=0; for (int i=0;i<kSkills;++i) w.level[std::size_t(i)]=levelOf(n.learnt[std::size_t(i)]);
            for (const auto& f:n.food) { const double part=f.second/std::max(w.feeds,1.); if (f.first.form) w.tilled+=part; if (f.first.form==int(Care::Watered)) w.watered+=part; } for (const auto& p:n.power) if (p.first.place<Place::Orbit && (p.first.own || p.first.form==int(Form::Engine))) w.drawn[p.first.own ? p.first.stock : 0]+=p.second; for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) w.kg[std::size_t(i)]=n.kgWork(t.stuff); }
            const Fate f=fate(w); if (const double tend=1.2*f.people/w.people;tend<1) for (auto& p:n.power) if (p.first.place<Place::Orbit) p.second*=tend;      // who is left cannot tend the works of all who are gone
            n.people=n.away+f.people; bounty=f.bounty; inMarks=f.inMarks; for (int i=0;i<kSkills;++i) if (f.level[std::size_t(i)]!=w.level[std::size_t(i)]) n.learnt[std::size_t(i)]=lore(f.level[std::size_t(i)]);
        } else { const double r=grows*(1-atHome/std::max(fed+grewFood,1.)); n.people+=atHome*(exp(std::clamp(r,-.05,.05)*dt)-1); }
        Year q; for (int i=0;i<3;++i) q.dread[std::size_t(i)]=float(dread[i]); q.urge=float(urge); q.fed=fed; q.year=year; q.people=n.people; q.away=n.away; q.homeW=homeW; q.awayW=awayW; q.cover=n.swarm.cover; q.spare=spare; q.hand=h; for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) q.kg[std::size_t(i)]=float(n.kgWork(t.stuff)); } for (int i=0;i<kSkills;++i) q.skill[std::size_t(i)]=float(n.skill[std::size_t(i)]); double top=n.swarm.powerW; if (starred) q.force=star.key(); for (const auto& p:n.power) if (p.second>top) { top=p.second; q.force=p.first.key(); } o.years.push_back(q);
    }
    for (auto& c:o.choices) { for (const auto& p:n.power) if (p.first.key()==c.what.key()) c.more=p.second; if (starred && c.what.key()==star.key()) c.more=n.swarm.powerW; }
    const auto& e=o.years.back(); using S=starswarm::Held; o.ends=!starred ? n.rise<0 ? stuck>20 ? e.homeW<1e10 ? Held::Dark : Held::Bound : e.spare<1e5 ? Held::Few : Held::Growing : Held::Growing : n.swarm.cover>=.95 ? Held::Light : n.swarm.held==S::Done ? Held::Content : home.bodies.empty() || n.swarm.held==S::Matter ? Held::Matter : Held::Machines; return o;
}

/// What one of them had to spend in a year of the story, for the things they weigh with Weigh.h: houses, streets, tools.
inline weigh::Purse purse(const Story& s, double year, const Folk& folk) {
    weigh::Purse o; o.year=year; o.patience=folk.patience; if (s.years.empty()) return o; const Year* y=&s.years.front(); for (const auto& q:s.years) if (q.year<=year) y=&q;
    const double home=std::max(y->people-y->away,1.); o.people=y->people; o.watts=y->homeW/home; o.hand=y->hand; o.spare=std::max(y->hand-.9,0.); o.jouleWork=o.watts>1 ? detail::handMore(o.watts,folk.enough)/detail::kYearS : 0;
    for (std::size_t i=0;i<std::size_t(kStuffs);++i) o.kg[i]=y->kg[i]; for (std::size_t i=0;i<std::size_t(kSkills);++i) o.skill[i]=y->skill[i]; return o;
}
} // namespace aiverse::genesis::choice

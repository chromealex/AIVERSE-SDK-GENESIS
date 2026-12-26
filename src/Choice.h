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
#include "Fare.h"
#include "Kindred.h"
#include "Metals.h"
#include "Mind.h"
#include "Reach.h"
#include "Society.h"
#include "StarSwarm.h"
#include "StarWork.h"
#include "Toil.h"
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

enum class Place : std::uint8_t { Ground, Sea, Orbit, Star }; inline constexpr int kPlaces=4;
enum class Room : std::uint8_t { Wheels, OtherStars }; inline constexpr int kRooms=2;                                   // where to live when the planet is full
enum class Kind : std::uint8_t { Power, Food, Rise, Room, Tools };                                                      // Tools: finer work for what force there is; form: the level
struct Folk { double kg=65, lives=70, grown=16, foodW=110, patience=23, saves=.35, births=.02, calms=.7, enough=1e5, curious=.001, headM=0; int bodies=1, keeps=1; bool rooted=false; felt::Senses senses{}; double strong() const { return foodW/110; } };          // headM: how large their heads are, 0: not told; patience: years in which a thing must give back its work; saves: share of spare work put into new things; births: growth a year in plenty; calms: how much of it ease takes away; enough: W a head past which nothing more is wanted; curious: share of all their force they would give to see what lies beyond; bodies, keeps, rooted: Kindred.h; strong(): what a year of their bare hands moves against ours, as the power of the body that it eats for (Fare.h)
/// What may be dug beyond the home. Leave out worlds that are lived on or are to be.
struct Rock { std::string name; double kg=0, radiusM=0, liftJkg=0; bool icy=false, giant=false; };
/// A way to have force that somebody else thought up (Home::sources). option: for one useful watt; its use is not read, live() knows what a watt is worth to them. id: 1..1023, the same
/// for the same thing in every year. mostW: how much of it the whole planet has. stock: those with the same number, 1..15, live off one river or one wind: what one takes, the others lack; 0: its own. serves: what it is good for, bits of kNeeds.
struct Source { weigh::Option option; Place place=Place::Ground; double mostW=0; int stock=0, serves=7; };
/// What force goes to in a town: motion, warmth, light; shares of it. Who only warms cannot stand in for who turns: warmth and light are wanted in proportion to what turns, and 500 W a head at least.
inline constexpr std::array<double,3> kNeeds{.6,.3,.1}; inline double needs(int bits) { double v=0; for (int i=0;i<3;++i) if (bits>>i&1) v+=kNeeds[std::size_t(i)]; return v; }
using Sources=std::function<std::vector<Source>(const weigh::Purse&)>;
/// What a land with so much rain and warmth gives to eat to those who know so much of living things, by the plants and beasts of the planet (Larder.h). With it Among.h finds who lives by robbing; without it nobody does.
/// river: share of the land that water from elsewhere can be led to.
using Lands=std::function<society::Ground(double rainMm, double warmC, double living, double hand, double river)>;
/// Metal from small bodies, once they are off the planet (Skymetal.h): so many kilograms a year beyond the planet, at so much work each. Beyond: who asks, and how much they build there in a year, kg.
struct Haul { double kgYear=0, work=0; };
struct Beyond { double up=0, away=0, buildKg=0, waste=25; };      // up: the year they left the planet; waste: force of their way up over that of the orbit
/// A way off the planet that somebody else thought up (Home::ways). option: the whole of it, once; id 1..1023, the same for the same thing in every year; waste: force spent over that of the orbit.
struct Way { weigh::Option option; double waste=25; };
using Ways=std::function<std::vector<Way>(const weigh::Purse&)>;
using Skies=std::function<starwork::Can(const weigh::Purse&)>;      // which phenomena they have met that make something of light in the void; only the marks are read
using Quarry=std::function<Haul(const weigh::Purse&, const Beyond&)>;
/// What the years do to a people and its land (Decline.h). Strain: how it stands at the end of a step; feeds: how many the fields would feed on fresh land in even years; grows, room: growth a year as it is and at the most;
/// tilled, watered, herded: shares of `feeds` that are planted, that are led water, that come from beasts; level: how far each skill has come; met: how many reach one another in their work; drawn: force by Source::stock, 0: fire engines of our own list, W; kg: work for a kilogram, 0: they cannot have it. Fate: who is left, what is still known, share of `feeds` the land gives, spent: share of free work that went to arms and war, less what dealing saves; share of what is known that is set down (without marks what is found is mostly forgotten, however well they count).
// GIVEN(room): children for one born where nobody lacks land. Near the edge three in ten of what could be; on empty land with fields, seed and tools at hand half as many again as folk.births has it, three in a hundred a year, as the settlers of North America in the 18th century and those of Quebec.
/// Share of the most children that live beside those hand and ease bring (Strain::room), by how much of the food is still free, 0 to 1.
inline double room(double freely) { const double u=std::max(freely,0.), q=u*u; return .3*q+1.2*q*q*q; }
struct Strain { double asks=1, year=0, dt=5, people=0, feeds=0, grows=0, room=0, hand=1, watts=0, met=800, tilled=0, watered=0, herded=0, bursts=0; bool up=false, fed=false; std::array<double,kSkills> level{}; std::array<double,16> drawn{}; std::array<double,kStuffs> kg{}; };
struct Fate { double people=0, bounty=1, inMarks=1, spent=0; std::array<double,kSkills> level{}; };
using Years=std::function<Fate(const Strain&)>;
// GIVEN(pace): how fast practice teaches: set on the Earth by the year of the first way up; the one number that has to stay until learning itself is worked out.
struct Home { nation::Ground ground; Folk folk; starswarm::Sun sun; double au=1, land=.5; std::vector<Rock> bodies; double starsLy=5; double ironWork=-1, lightWork=-1; Sources sources{}; double pace=2.37e-5; Quarry quarry{}; Ways ways{}; Skies skies{}; Years fate{}; Lands lands{}; society::Who who{}; double leanDeg=-1; };       // leanDeg: tilt of its axis, below nought if nobody has told; land: share of the planet that is dry; starsLy: to the next star; ironWork, lightWork: years of bare hands for a kilogram out of its own ground, 0: no ore of it, -1: not told, then as Weigh.h has it (ores() fills them); sources: asked every five years with what they have and know; when given, its answers stand on land and at sea; without it they have the strength of their arms and nothing else; pace: how fast practice teaches, set once on Earth so that it is off its planet about when it really was: 4.68e-5 with our own list, 3.31e-5 with phenomena::with, whose first machines are cheaper; quarry: asked every five years once they are off the planet; without it all they build out there comes from home and from bodies

/// What metals lie in the ground of the planet and what they cost there (Metals.h). Light metal is the cheapest of aluminium, magnesium and titanium that lies.
inline void ores(Home& h, std::uint64_t seed) {
    const auto& g=h.ground; if (g.abode==nation::Abode::Roof || g.abode==nation::Abode::Clouds) { h.ironWork=h.lightWork=0; return; }      // no ground, or none that can be reached
    metals::World w; w.seed=seed; w.gravityG=g.gravityG; w.radiusM=g.radius; w.ageGyr=g.ageGyr; w.iron=g.iron; w.rust=g.rust; w.heat=g.heat; w.rainMm=g.rainMm; w.warmC=g.warmC; w.seaShare=g.sea; w.oxygenPa=g.airPa*g.oxygenPermille/1000; w.flux=g.flux; w.fuel=std::max(g.tame ? g.fuel : 0.,g.clear*std::min(1.,g.flux)); const auto all=metals::lode(w);
    constexpr double year=metals::kYear/3000;      // a year of work has 2000 hours there and 3000 here
    const auto of=[&](metals::Metal m) { const auto& q=all[std::size_t(m)]; return q.lies ? q.work*year : 0; }; h.ironWork=of(metals::Metal::Iron);  h.lightWork=0; for (auto m:{metals::Metal::Aluminium,metals::Metal::Magnesium,metals::Metal::Titanium}) if (const double c=of(m);c>0 && (h.lightWork<=0 || c<h.lightWork)) h.lightWork=c;
}
struct Thing {
    Kind kind=Kind::Power; std::uint8_t form=0; Stuff stuff=Stuff::Earth; Place place=Place::Ground; No no=No::None;
    double cost=0, gives=0, most=0, lasts=30, pays=0;      // cost: work for a unit (a watt, one fed, one housed; the whole of a way up); gives: work a year for a unit; most: units there can be; pays: share of its cost it gives back in a year
    double toll=0, prize=0; std::array<std::int8_t,kSkills> asks{}; double worth=0;       // worth: of a work at a star, its power over the years they look ahead; toll: work to learn what it asks; prize: what it is then worth to them within their patience
    std::uint16_t own=0; std::uint8_t stock=0, serves=7; double keep=0;      // own: id of a Source, 0: one of ours; stock, serves: see Source; keep: work a year to keep a unit
    int key() const { return own ? (kind==Kind::Rise ? 1<<13 : 1<<12)|own : ((int(kind)*16+form)*8+int(stuff))*4+int(place); }
};
struct Weighed { int key=0; No no=No::None; double pays=0; };
struct Choice { double year=0; Thing what; bool learnt=false; int looked=0, could=0; std::vector<Weighed> others; double people=0, watts=0, more=0; };     // learnt: a goal is set, not a thing built; others: the best that lost; more: how much of the force it gives in the end, W
struct Year { double year=0, people=0, away=0, homeW=0, awayW=0, cover=0, spare=0, fed=0, hand=1, asks=1; std::array<float,kSkills> skill{}; std::array<float,kStuffs> kg{}; int force=-1, eats=-1; std::array<float,3> dread{}; float urge=0; };     // away: those who live off the planet; spare: years of work left when all have eaten; hand: what one at home does against bare hands; kg: work for a kilogram, 0: they cannot have it; force: key of what gives the most; eats: of what feeds the most; dread: what they reckon to lose in a year, as a share of all they make, while they live on one world, round one star, in one galaxy; urge: share of all their force that goes to ships to other stars for that and out of curiosity
enum class Held : std::uint8_t { Growing, Few, Dark, Bound, Content, Light, Machines, Matter, Hands };
inline constexpr std::array<Said,9> kHeldSaid{{{"ещё растут","still growing"},{"их слишком мало, чтобы учиться дальше","too few of them to learn more"},{"ни одна сила не окупается: бедная планета или мало терпения","no force pays its way: a poor planet or little patience"},{"с планеты не уйти","no way off the planet"},{"им хватает того, что есть","they have enough"},{"весь свет звезды уже собран","all the light of the star is gathered"},{"рой растёт так быстро, как машины делают машины","the swarm grows as fast as machines make machines"},{"собирать не из чего","nothing to make them of"},{"некому присматривать за машинами","nobody left to mind more machines"}}};
struct Story { std::vector<Choice> choices; std::vector<Year> years; Held ends=Held::Growing; std::array<long,kNos> refused{}; long weighed=0; double sheetAu=0; Stuff sheetOf=Stuff::Iron; starwork::Design star; std::map<int,std::array<std::string,2>> names; double knew=1e9, waste=25; };      // waste: force of their way up over that of the orbit; names: of what came from Home::sources, ru and en; knew: the year they understood that one world can be lost; 1e9: never

namespace detail {
inline double exp(double x) { return dmath::exp(std::clamp(x,-600.,600.)); }
inline double pow(double x, double y) { return x>0 ? exp(y*dmath::log(x)) : 0; }
constexpr double kYearS=31557600, kG=9.80665;

inline constexpr Said kPlace[kPlaces]{{"на суше","on land"},{"в море","at sea"},{"на орбите планеты","in orbit of the planet"},{"на своих орбитах у звезды","on orbits of their own round the star"}};
// GIVEN(rooms): two kinds of homes beyond the planet; to come out of what a body needs in the void.
inline constexpr Said kRoom[kRooms]{{"дома, что вращаются в пустоте","turning homes in the void"},{"корабли к другим звёздам","ships to other stars"}};

/// Work of one for a year, against bare hands, when so many watts serve everyone.
inline double hand(double w, double enough) { const double x=w*enough/(w+enough); return 1+pow((x+30)/40,.62)-pow(.75,.62); }
inline double handMore(double w, double enough) { const double d=std::max(w*.01,.01); return (hand(w+d,enough)-hand(w,enough))/d; }
/// The same for a people of another strength: hand() against their own bare hands, for a weak one is helped by the first watts and a strong one hardly feels them; handMore() in years of our hands, as all costs are.
inline double hand(const Folk& f, double w, double enough) { const double s=f.strong(); return hand(w/s,enough/s); }
inline double handMore(const Folk& f, double w, double enough) { const double s=f.strong(); return handMore(w/s,enough/s); }

// GIVEN(alike): many who do the same find the same. Twice as many keep a fifth more kinds of tools, not twice as many: the slope over ten islands of Oceania is 0.27 with an error of 0.07 (Kline and Boyd 2010, table 1). A million at a craft all year long are where `pace` is told.
inline constexpr double kAlike=.27, kAtOnce=1e6;
// GIVEN(library): the level of reckoning at which whatever was found is written so that a stranger can do it again, and the only number beside `pace` that was looked for: machines and orbit of the Earth pull it apart, 5 for the one and 7 for the other.
inline constexpr double kLibrary=6;
// GIVEN(worn): what years take where nobody reckons them one by one: fields that are cropped each year keep half of what new land gives, the hungry years take a hundredth of the births' food, and two thirds of what is known can be read once marks are an old art, nearly all where there are books. Means over fifteen lives of
// five peoples of Decline.h, who tells it land by land.
inline constexpr double kHungry=.99;
inline double worn(double living) { return 1-.5*nation::Ground::ramp(.5,4,living); }
inline double read(double reckons) { return .65*nation::Ground::ramp(1,1.1,reckons)+.28*nation::Ground::ramp(3,9,reckons); }
// GIVEN(school): science is a craft that lives by being handed on: one looks for a law on purpose, tries one thing at a time, measures, and tells. Who does it brings up so many who could do it too, but only as far as they can begin
// where the teacher stopped (told); below one each the school dies with its founder, above one it doubles every ten to twenty years, as the count of scholars and of their papers did for three centuries (de Solla Price 1963). Never fewer than one free mind in ten thousand asks by itself.
// The schools end at three in a hundred free minds, a few in a thousand of all people: with us they are one in a thousand of all, four in a thousand where they are most.
inline constexpr double kPupils=2.5, kAsk=1e-4, kSchools=.03;
// GIVEN(for-its-own-sake): of what the schools find, a seventh is about reckoning itself and as much about everything alike, whether anybody asked for it or not: the part of basic research in all research today.
inline constexpr double kSake=.15;
/// Share of the free minds set on learning that search in this way, a while later.
inline double schools(double now, double told, double grown, double dt) { return std::clamp(now*exp(dt*(kPupils*told-1)/(grown*1.5)),kAsk,kSchools); }
/// How many times more they find than when nobody was taught to look: many who look find the same, so it goes with the root of their number, as trials do in Devise.h.
inline double asking(double schooled) { return std::sqrt(std::max(schooled/kAsk,1.)); }
/// Years of practice as if nobody found what another had found already. told: share of what others found that one can look up, 0 on those islands: who can, begins where they stopped.
inline double taught(double years, double told) { return years>0 ? kAtOnce*pow(years/kAtOnce,years>kAtOnce ? kAlike+(1-kAlike)*told : kAlike) : 0; }

struct Now {
    const Home& home; std::array<double,kSkills> skill{}, learnt{}; double people=3000, away=0, area=0, landM2=0, sunW=0; std::vector<std::pair<Thing,double>> power{}, food{}; double fedMost=0; int rise=-1; Stuff riseOf=Stuff::Iron;
    starswarm::Swarm swarm{}; Haul haul{}; double upSince=0, feedJ=0, wattWork=0, built=0, waste=25, soil=1; std::vector<starwork::Design> hung{}, near{}; int skyOf=-1; double homeW=0, orbitW=0, awayRoom=0, movedW=0; std::vector<double> dug{}; double digKg=0; bool matter=true;
    int level(Skill s) const { return int(skill[std::size_t(s)]+1e-9); }
    double heatK() const {
        const auto& g=home.ground; const int h=level(Skill::Heat); double t=0; if (g.lights && g.tame && g.fuel>.1) t=1050+130*h; else if (g.lights && h>=5) t=1300;      // where all things burn, only in a shut pit
        if (g.heat>.9 && g.abode==nation::Abode::Land) t=std::max(t,1100.); if (g.clear>.2 && h>=3 && (t>=1450 || level(Skill::Heat)>=6)) t=std::max(t,2800.); if (perHead()>300 && h>=6) t=3000; return t;
    }
    double perHead() const { return homeW/std::max(people-away,1.); }
    /// What its ground asks for a kilogram of a metal; -1: not told.
    double lode(Stuff s) const { return s==Stuff::Iron ? home.ironWork : s==Stuff::Light ? home.lightWork : -1; }
    double there(Stuff s) const { const auto& g=home.ground; if (const double w=lode(s);w>=0) return w>0 ? 1 : 0; switch (s) { case Stuff::Earth: return g.abode==nation::Abode::Roof || g.abode==nation::Abode::Clouds ? 0 : 1; case Stuff::Living: return g.grow; case Stuff::Thread: return std::sqrt(g.grow); case Stuff::Iron: return g.iron>.05 ? std::min(1.,.2+g.rust*.5+g.iron) : 0; case Stuff::Glass: return 1; case Stuff::Light: return .5; default: return std::sqrt(g.grow); } }
    /// Work for a kilogram, less the better they know it.
    double kgWork(Stuff s) const { const auto& m=kMatter[int(s)]; const double over=skill[std::size_t(m.skill)]-m.level; return (lode(s)>0 ? lode(s) : m.work)*std::max(pow(.6,std::max(over,0.)),.05)/std::max(there(s),.05); }
    /// Share of the work in space that hands still do: machines mind themselves as far as their reckoning sees what there is to see. A thing in the pocket reckons on ten watts; out there each machine has as much force as one of its makers.
    double hands() const { return mind::hands(reach::reckonOf(skill[std::size_t(Skill::Reckon)])*std::max(perHead(),10.)/10,mind::kStar); }
};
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

/// What may be dug beyond the home, for StarWork.h and StarSwarm.h.
inline std::vector<starswarm::Body> digging(const Home& home) { std::vector<starswarm::Body> b; for (const auto& r:home.bodies) if (!r.giant) b.push_back({r.radiusM,6.6743e-11*r.kg/(r.radiusM*r.radiusM),r.icy,std::max(r.liftJkg-6.6743e-11*r.kg/r.radiusM,0.)}); return b; }
/// All that could hang in the light: every stuff, way of using light, bearer, thickness and distance is gone through by StarWork.h, for one who knows how to make the stuffs and can leave
/// things alone in the void; what of that is still to be learnt is asked by gathers(). Only a thinner sheet or a newly met phenomenon changes the answer, so it is asked a few times in a life.
inline void works(Now& n, starwork::Can can) {
    const int sky=std::max(n.level(Skill::Sky),10), of=sky<<6|int(can.mirrors)|int(can.drops)<<1|int(can.seams)<<2|int(can.frees)<<3|int(can.leaves)<<4|int(can.magnets)<<5; if (of==n.skyOf) return; n.skyOf=of; const auto& g=n.home.ground;
    can.skill.fill(14); can.skill[std::size_t(Skill::Sky)]=sky; can.thinnest=0; can.bodies=digging(n.home); starwork::Need need; need.patience=n.home.folk.patience; need.startKg=1e9; need.step=1.5; need.homeM2=starswarm::kPi*g.radius*g.radius; n.hung=starwork::think(n.home.sun,can,need); n.near.clear();
    need.wantW=1e13; for (int s=0;s<kStuffs;++s) for (int w=0;w<starwork::kWays;++w) { starwork::Design best; bool any=false; best.no=starwork::No::Unknown; for (double g_=starwork::thinnest(can);g_<100;g_*=1.7) for (double cold=350;cold<=(w ? 900 : 350);cold+=110) { const auto d=starwork::weighed(n.home.sun,can,need,Stuff(s),starwork::Way(w),starwork::Bears::Falls,g_,n.home.au,cold); if (d.no!=starwork::No::None) { if (!any) best=d; } else if (!any || d.sheetKg/d.powerW<best.sheetKg/best.powerW) { best=d; any=true; } } n.near.push_back(best); }
}
/// One of them as a thing to be weighed. form: way*4+bearer.
inline Thing gathers(const Now& n, const starwork::Design& d, Place p) {
    using SN=starwork::No; Thing t; t.kind=Kind::Power; t.form=std::uint8_t(int(d.way)*4+int(d.bears)); t.stuff=d.stuff; t.place=p; const auto& m=kMatter[int(d.stuff)]; const auto& trait=starwork::kTraits[std::size_t(d.stuff)];
    if (d.no!=SN::None) { deny(t,d.no==SN::Hot ? No::Melts : d.no==SN::Idle ? No::Dull : d.no==SN::NoMetal || d.no==SN::NoMatter ? No::Absent : d.no==SN::Unknown ? No::Source : No::Weak); return t; }
    made(n,t,true); const bool star=p==Place::Star;
    // A film that makes current has to be even to a third of its depth; what throws light a metre far has to point to a tenth of a millimetre, drops that bend it to a fifth of that. What is alive grows as even as it needs, but nothing alive on a planet lives in the void: that has to be bred.
    if (d.way==starwork::Way::Makes) { if (d.stuff==Stuff::Living) ask(n,t,Skill::Living,9); else ask(n,t,Skill::Fine,reach::fine(trait.workM/3)); } else ask(n,t,Skill::Fine,reach::fine(d.way==starwork::Way::Throws ? 1e-4 : 2e-5));
    // Near home somebody looks after them once in some weeks, at the star once in some years; and they must see one another in time, the more so the more there are.
    ask(n,t,Skill::Sky,reach::sky(star ? 1e8 : 1e6)); ask(n,t,Skill::Reckon,reach::reckon(star ? 1e5 : 2.6e4)); if (n.rise<0 && t.no==No::None) t.no=No::Way;
    if (star) { t.most=d.powerW; t.worth=d.worth; } else { const double hill=n.home.au*starswarm::kAu*pow(n.home.ground.gravityG*kG*n.home.ground.radius*n.home.ground.radius/(3*n.home.sun.gm),1/3.); t.most=d.wattsM2*starswarm::kPi*hill*hill*.01; }      // a tenth of the way to where the star pulls more
    // What is not lifted from home is dug by machines that run themselves the more, the better they reckon.
    const double kgW=d.sheetKg/d.powerW, hands=n.hands(); double kg=n.kgWork(d.stuff)*(n.there(d.stuff)>.05 ? 1 : .15)*8*std::max(hands,1e-6); if (d.stuff==Stuff::Iron && n.haul.kgYear>0) kg=std::min(kg,n.haul.work); t.cost=kgW*kg+kgW*(m.joule+2e7)/kYearS*1e-4; t.lasts=d.lasts; return t;
}
/// The same work for StarSwarm.h, which lets it grow year by year: as heavy for the light it stops as the whole is, with the cold plates and all.
inline starswarm::Sheet sheet(const starwork::Design& d) {
    starswarm::Sheet q; const double r=d.au*starswarm::kAu; q.kgM2=d.sheetKg/(-dmath::log(1-std::min(d.cover,.99))*4*starswarm::kPi*r*r); q.hotK=1e9; q.dark=1; q.turns=d.turns; q.fades=0; q.makeJkg=kMatter[int(d.stuff)].joule+2e7; q.doubles=d.doubles; q.lasts=d.lasts; q.again=.98; q.metal=q.glass=q.carbon=0;
    (d.stuff==Stuff::Iron ? q.metal : d.stuff==Stuff::Light ? q.metal : d.stuff==Stuff::Glass || d.stuff==Stuff::Earth ? q.glass : q.carbon)=d.stuff==Stuff::Light ? 3 : d.stuff==Stuff::Living ? .45 : 1; return q;
}
/// A way of having food (Fare.h). ahead: the same with seed one level better, for a goal.
inline Thing feed(const Now& n, int way, Place p, bool ahead=false) {
    Thing t; t.kind=Kind::Food; t.form=std::uint8_t(way); t.stuff=Stuff::Living; t.place=p; if (p>=Place::Orbit) { deny(t,No::Senseless); return t; } const bool sea=p==Place::Sea; const double has=n.skill[std::size_t(Skill::Living)], living=ahead ? n.level(Skill::Living)+1 : way ? std::max(has,sea ? 3. : 1.) : has;
    auto f=fare::field(n.home.ground,n.landM2,n.area,way,sea,living,n.home.folk.foodW,n.soil); if (n.feedJ>0 && n.people-n.away>.5*f.most) f=fare::field(n.home.ground,n.landM2,n.area,way,sea,living,n.home.folk.foodW,n.soil,true); /* nobody makes what still lies free */ t.no=f.no; const double feedW=f.feedKg*n.feedJ/3.156e7; ask(n,t,Skill::Living,ahead ? std::max(f.living,int(living)) : f.living); ask(n,t,Skill::Fine,f.fine); t.most=f.most; t.cost=f.work*n.home.folk.strong()+feedW*n.wattWork; t.lasts=40;
    if (way&fare::Lamp && f.watts>0) { t.most=sheds(n)/(f.watts*1.5); if (n.perHead()<f.watts*.4) deny(t,No::Source); } return t;
}
inline double uses(const Now& n);
/// A hundred tonnes a year have to go up a way as well, as from the Earth in its first years, for as long as they look ahead.
inline constexpr double kFreightKg=1e5;
inline double freight(const Now& n, double waste) { const double vo2=n.home.ground.gravityG*kG*n.home.ground.radius; return kFreightKg*n.home.folk.patience*.5*vo2*waste/kYearS*handMore(n.home.folk,n.perHead(),uses(n)); }
/// A way up that came from Home::ways. What it is made of has to be there and they have to know how to make it.
inline Thing rise(const Now& n, const Way& w, const weigh::Purse& p) {
    Thing t; t.kind=Kind::Rise; t.own=std::uint16_t(w.option.id); t.place=Place::Orbit; t.no=w.option.no; t.asks=w.option.asks; for (int i=0;i<kSkills;++i) if (t.asks[std::size_t(i)]>n.level(Skill(i)) && t.no==No::None) t.no=No::Learn; t.cost=w.option.cost+w.option.joule*p.jouleWork; double most=0;
    for (int i=0;i<kStuffs;++i) if (const double kg=w.option.kg[std::size_t(i)];kg>0) { const auto heavy=t.stuff; t.stuff=Stuff(i); made(n,t); t.cost+=kg*n.kgWork(t.stuff); if (kg>most) most=kg; else t.stuff=heavy; } t.cost+=freight(n,w.waste); t.lasts=1e9; t.most=1; t.worth=w.waste; return t;
}
inline constexpr Said kTools{"тоньше делать машины, чтобы силе нашлось больше дела","finer machines, so that force finds more to do"};
/// Watts a head that their machines can put to use: a millstone takes one, a loom ten, a works thousands.
// GIVEN(wheels): watts one of them can put to use with the first wheels, at the third level: what is crushed, sawn, raised and blown in one place asks some twenty megajoules a year (kWant of Devise.h), and a wheel with its gears gives a sixth of what the water does. To come out of the devices of the year.
inline double uses(const Now& n) { return std::min(n.home.folk.enough,4*pow(2.6,n.skill[std::size_t(Skill::Fine)]-3)); }
inline Said nameOf(Kind k, int form) { return k==Kind::Room ? kRoom[form] : kTools; }
} // namespace detail

/// "sheets of glass; throws the light back at the works; hangs on the push of light; on orbits of their own round the star"
inline std::string told(int key, bool ru) {
    const auto kind=Kind(key>>9); const int form=(key>>5)&15; const auto place=Place(key&3); const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; const auto stuff=say(kMatter[(key>>2)&7].name), at=say(detail::kPlace[key&3]);
    if (kind==Kind::Food) return fare::told(form,ru)+(place==Place::Sea ? (ru ? " " : ", ")+at : std::string{});
    if (kind==Kind::Power) return place<Place::Orbit ? std::string(ru ? "то, что привезли с собой" : "what they brought along") : std::string(ru ? "полотна из " : "sheets of ")+stuff+"; "+say(starwork::kWaySaid[std::size_t(std::min(form/4,2))])+(place==Place::Star ? "; "+say(starwork::kBearSaid[std::size_t(form%4)]) : std::string{})+"; "+at;
    std::string o=say(detail::nameOf(kind,form)); if (kind==Kind::Tools) o+=(ru ? ", ступень " : ", step ")+std::to_string(form); if (kind==Kind::Rise) o+=std::string(ru ? " из " : ", of ")+stuff; return o;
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
    using detail::pow; Folk f; f.kg=t.massKg; f.lives=t.lifeYears; f.grown=t.grownYears; f.foodW=110*t.foodKgDay/1.7; f.patience=t.lifeYears/3; f.births=.32/t.grownYears; f.bodies=t.bodies; f.keeps=t.keeps; f.rooted=t.rooted; f.senses=t.senses;
    const double burden=.3*t.massKg/std::max(t.loadKg,1.), care=pow(kBand/std::max(t.band,4),.5)*pow(burden/.9,.3); f.calms=std::clamp(care,.3,1.1);
    f.saves=.35+.1*std::max(nation::Ground::ramp(700,150,rainMm),nation::Ground::ramp(14,-4,t.warmC)); f.enough=1e5*pow(t.massKg/65,.75);
    f.curious=std::clamp(.001*pow(t.headM/(.23*pow(t.heightM/1.7,.45)),3)*pow(std::max(t.band,4)/kBand,.5),.0001,.03); f.headM=t.headM; return f;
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
    using namespace detail; Story o; auto ask=home.sources; auto dig=home.quarry; auto ways=home.ways; auto skies=home.skies; auto fate=home.fate; double bounty=1, inMarks=1, spent=0, schooled=0; /* what they remember is of this life alone */ Now n{home}; const auto& g=home.ground; const auto& folk=home.folk; n.area=4*starswarm::kPi*g.radius*g.radius; n.landM2=n.area*home.land; n.sunW=1361*g.flux/4; n.dug.resize(home.bodies.size(),0.);
    // GIVEN(learning): thirty-two thousand years of people for the first level and 2.6 times more for each that follows, after the numbers of people on the Earth from 5000 BC on; to come out of trials (Devise.h).
    constexpr double dt=5, first=32000, more_=2.6; const auto lore=[&](double l) { return first*(pow(more_,l)-1)/(more_-1); }; const auto levelOf=[&](double work) { return dmath::log(1+(more_-1)*work/first)/dmath::log(more_); };
    std::vector<int> seen; const auto fresh=[&](int k) { if (std::find(seen.begin(),seen.end(),k)!=seen.end()) return false; seen.push_back(k); return true; }; Thing goal; bool aims=false; bool starred=false; int starOf=-1; Thing star; double asks=0; std::vector<Thing> all; int stuck=0;
    // One world can be lost to a rock from the sky or to its own fires below, a star to its age or to another that bursts near by, a galaxy to hardly anything. Shares of a year.
    // GIVEN(dread): how often a world, a star, a galaxy is lost: rough counts, not worked out for the system they live in.
    const double risk[3]{1e-6*(.3+g.heat),2e-9+1/std::max(1e10*pow(home.sun.gm/1.32712440018e20,-2.5)-g.ageGyr*1e9,1e6),1e-11}; double wrote=1e9, saved=0; if (seed.people>0) { for (std::size_t i=0;i<std::size_t(kSkills);++i) n.learnt[i]=lore(seed.skill[i]); if (seed.remembers>0) wrote=from-seed.remembers; Thing w; w.stuff=Stuff::Thread; w.cost=1; w.most=1e30; n.power.push_back({w,seed.people*seed.watts}); }
    { Thing w=feed(n,0,Place::Ground); n.food.push_back({w,w.most}); n.people=seed.people>0 ? seed.people : w.most*.5; if (seed.people>0) n.food.back().second=std::max(w.most,seed.people*1.5); }
    // Who gathers has had fire, thread and split stone for longer than any history: each craft that fills their days stands where eight hundred, who know one another, can keep it.
    if (seed.people<=0) { const auto days=toil::year({g,folk.foodW,1,0,0}); for (int i=0;i<kSkills;++i) if (days[std::size_t(i)]>0) n.learnt[std::size_t(i)]=lore(dmath::log(8.)/dmath::log(4.)); }
    for (double year=from;year<to;year+=dt) {
        // What there is. The finer a craft, the more heads it takes to keep all its trades.
        const double met=std::max(std::min(n.people,800.),n.people*std::clamp(std::max(.0005+n.perHead()/1500,seed.people/std::max(n.people,1.)),0.,1.)), trades=dmath::log(std::max(met/100,1.))/dmath::log(4.);      // met: those whose work reaches one another: at least the bands that marry each other, some eight hundred, however few live on the planet; a colony begins as one town
        for (int i=0;i<kSkills;++i) n.skill[std::size_t(i)]=std::min({levelOf(n.learnt[std::size_t(i)]),trades,14.});
        double fed=0; for (auto& f:n.food) { if (f.first.form) f.second*=1-dt/200; fed+=f.second; } const double feeds=fed; fed*=bounty; const double can_=uses(n); double homeW=0, orbitW=0; for (auto& p:n.power) { p.second*=1-dt/std::max(p.first.lasts*3,dt); (p.first.place==Place::Orbit ? orbitW : homeW)+=p.second; } n.homeW=homeW; n.orbitW=orbitW;       // a third of what wears out is not mended out of the daily work
        const double atHome=std::max(n.people-n.away,1.), awayW=orbitW+n.swarm.powerW, x=homeW/atHome, y=awayW/std::max(n.away,1.), strong=folk.strong(), h=hand(folk,x,can_), spare=strong*(atHome*std::max(h-.9,0.)+(n.away>1 ? n.away*std::max(hand(folk,y,folk.enough)-.9,0.) : 0)); double purse=folk.saves*spare*dt*(1-spent); const double full=purse, idle=atHome*std::max(1-.9/std::max(h,.9),0.)+(n.away>1 ? n.away*std::max(1-.9/std::max(hand(folk,y,folk.enough),.9),0.) : 0), minds=folk.saves*idle*dt;      // engines dig and carry, but only people think: learning is counted in years of free people
       
        const double most=sheds(n), full_=atHome/std::max(fed,1.), tight=std::clamp((full_-.6)/.35,0.,1.); const double watt=handMore(folk,x,can_), wattAway=n.away>1 ? handMore(folk,y,folk.enough) : watt, one=strong*std::max(h-.9,.05);      // one: what one more gives over what he eats
        // Everything that can be thought of. A thing of space serves those who live there, or sends its force home while the planet can still shed the heat.
        weigh::Purse have; have.asks=asking(schooled); {
            have.year=year; have.people=atHome; have.watts=x; have.spare=strong*std::max(h-.9,0.); have.hand=h; have.patience=folk.patience; have.jouleWork=watt/kYearS; have.skill=n.skill; for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) have.kg[std::size_t(i)]=n.kgWork(t.stuff); } }
        if (home.quarry && n.rise>=0) n.haul=dig(have,{n.upSince,n.away,n.built,n.waste});
        all.clear(); if (home.sources) {
            for (const auto& q:ask(have)) { const auto& a=q.option; if (a.id<1 || a.id>1023 || q.place>=Place::Orbit) continue; Thing t; t.own=std::uint16_t(a.id); t.stock=std::uint8_t(q.stock>0 && q.stock<16 ? q.stock : 0); t.serves=std::uint8_t(q.serves&7 ? q.serves&7 : 7); t.place=q.place; t.no=a.no; t.asks=a.asks; t.lasts=a.lasts; t.keep=a.keep; t.most=q.mostW; t.cost=a.cost+a.joule*have.jouleWork; for (std::size_t i=0;i<std::size_t(kStuffs);++i) t.cost+=a.kg[i]*have.kg[i];
                for (int i=0;i<kSkills;++i) if (a.asks[std::size_t(i)]>n.level(Skill(i)) && t.no==No::None) t.no=No::Learn; if (t.cost<=0 && t.no<=No::Way) t.cost=1e-9; o.names.emplace(t.key(),std::array<std::string,2>{a.ru,a.en}); all.push_back(t); } }
        const auto can=skies ? skies(have) : starwork::Can{}; works(n,can); n.feedJ=can.feeds; n.wattWork=watt*folk.patience; for (const auto& d:n.near) all.push_back(gathers(n,d,Place::Orbit)); for (const auto& d:n.hung) all.push_back(gathers(n,d,Place::Star));
        for (int w=0;w<fare::kWays;++w) for (int p=0;p<2;++p) { all.push_back(feed(n,w,Place(p))); if (w&fare::Sown && all.back().no<=No::Learn && n.level(Skill::Living)<14) all.push_back(feed(n,w,Place(p),true)); } if (n.rise<0 && ways) { for (const auto& w:ways(have)) if (w.option.id>0 && w.option.id<1024) { all.push_back(rise(n,w,have)); o.names.emplace(all.back().key(),std::array<std::string,2>{w.option.ru,w.option.en}); } }
        int could=0; double had[1<<13]; for (double& v:had) v=0; for (const auto& p:n.power) had[p.first.key()]+=p.second; for (const auto& f:n.food) had[f.first.key()]+=f.second;
        const auto used=[&](const Thing& t) -> double& { return had[t.key()]; };
        double taken[16]{}; for (const auto& p:n.power) if (p.first.stock) { double all_=p.first.most; for (const auto& t:all) if (t.own==p.first.own && t.no<=No::Learn) all_=t.most; taken[p.first.stock]+=p.second/std::max(all_,1e-9); }      // share of each river, wind and sun that is taken
        double had_[8]{}; for (const auto& p:n.power) if (p.first.place<Place::Orbit) had_[p.first.serves]+=p.second;
        const auto given=[&](int bits) { double w=0; for (int m=1;m<8;++m) w+=had_[m]*needs(m&bits)/needs(m); return w; }; const auto wanted=[&](const Thing& t) { return t.serves&1 ? 1e300 : needs(t.serves)*std::max(given(1)/kNeeds[0],atHome*500)-given(t.serves); };
        const auto left=[&](const Thing& t) { return t.stock ? (1-taken[t.stock])*t.most : t.most-used(t); }; double outPays=0, outWorth=0;
        for (auto& t:all) {
            if (t.kind==Kind::Power) { const bool out=t.place>=Place::Orbit; t.gives=out ? std::max(wattAway,homeW<most*.8 ? watt*.4 : 0.) : watt; if (!out && t.no<=No::Learn && (homeW>=most || left(t)<=t.most*.02 || wanted(t)<=atHome*5)) t.no=No::Full; if (t.place==Place::Orbit && t.no==No::None && (orbitW>=t.most || (starred && t.pays<star.pays*.5))) t.no=No::Full; }
            else if (t.kind==Kind::Food) { t.gives=(one+.9*strong)*tight; /* whoever it feeds would not be there without it, so it is worth his meal too */ if (t.form==0 || (t.no<=No::Learn && had[t.key()]>=t.most*.98)) t.no=No::Full; }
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
        const double crowd=std::clamp((homeW/most-.02)/.3,0.,1.), hopes=folk.patience; const double beyond=outPays>0 ? outWorth+crowd*one*atHome*.2*hopes : 0, safe=n.away<1e6 ? dread[0]*atHome*strong*h*hopes : 0;      // safe: what a second home is worth to them, until they have one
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
        { Thing t; t.kind=Kind::Tools; const int up=n.level(Skill::Fine)+1; if (up<=14) { t.form=std::uint8_t(up); t.asks[std::size_t(Skill::Fine)]=std::int8_t(up); t.no=No::Learn; t.toll=std::max(lore(up)-n.learnt[std::size_t(Skill::Fine)],1.); const double more=std::min(folk.enough,4*pow(2.6,up)); t.prize=(hand(folk,x*1.5,more)-hand(folk,x,can_)-(hand(folk,x*1.5,can_)-hand(folk,x,can_)))*strong*atHome*hopes; all.push_back(t); if (up<=trades && t.prize>t.toll*1.5 && t.prize/t.toll>wish.prize/std::max(wish.toll,1e-9)) wish=t; } }
        // Learning: a goal is kept until it is reached. Work itself teaches, whoever does it; who looks for something on purpose needs a school.
        if (aims) { bool done=true; for (int i=0;i<kSkills;++i) done=done && n.learnt[std::size_t(i)]>=lore(goal.asks[std::size_t(i)])*(1-1e-9); if (done) aims=false; }
        if (!aims && wish.toll>0) { goal=wish; aims=true; if (fresh(goal.key()|1<<14)) note(goal,true); }
        // GIVEN(marks-keep): that two fifths of what reckoning keeps hangs on marks; to come out of how much of what is found a head can carry.
        if (!fate) { bounty=worn(n.skill[std::size_t(Skill::Living)]); inMarks=read(n.skill[std::size_t(Skill::Reckon)]); }
        const double told=std::min(n.skill[std::size_t(Skill::Reckon)]/kLibrary,1.)*(.6+.4*inMarks);
        schooled=schools(schooled,told,folk.grown,dt);
        if (aims) { double give=minds*.4; purse*=.6; { give*=schooled; n.learnt[std::size_t(Skill::Reckon)]+=give*kSake; for (auto& l:n.learnt) l+=give*kSake/kSkills; give*=1-2*kSake; } for (int i=0;i<kSkills && give>0;++i) if (const double lacks=lore(goal.asks[std::size_t(i)])-n.learnt[std::size_t(i)];lacks>0) { const double q=std::min(lacks,give); n.learnt[std::size_t(i)]+=q; give-=q; } stuck=0; } else ++stuck;
        // GIVEN(planting): six billion years of life until seed is planted without aim: set on the Earth.
        if (n.level(Skill::Living)<1) n.learnt[std::size_t(Skill::Living)]+=lore(1)*atHome*strong*dt/6e9;      // seed dropped by the fire comes up: whoever gathers for long enough learns to plant, with no aim at it, and who eats twice as much drops twice as much. Six billion years of our life: two thousand years for the three million of the Earth
        // Work itself teaches, each craft as much as their days are full of it (Toil.h); a force that works for them is minded by those who then know its stuff, as far as it does the work.
        { double tended=0; for (const auto& f:n.food) if (f.first.form) tended+=f.second; const double free=1-.9/std::max(h,.9); auto days=toil::year({g,folk.foodW,h,tended/std::max(feeds,1.),free}); const auto mind=[&](Skill s, double part) { days[std::size_t(s)]+=part; };
          for (const auto& p:n.power) { const double part=free*p.second/std::max(homeW+orbitW,1.); if (p.first.serves==2) mind(Skill::Heat,part); mind(kMatter[int(p.first.stuff)].skill,part); mind(Skill::Fine,part*.5); }
          if (n.rise>=0) { mind(Skill::Sky,free); mind(Skill::Reckon,free); } for (int i=0;i<kSkills;++i) n.learnt[std::size_t(i)]+=taught(atHome*days[std::size_t(i)],told)*dt*home.pace; }
        // A new craft is learnt by those who grow up with it: a level in some twenty years at the quickest.
        for (int i=0;i<kSkills;++i) { auto& l=n.learnt[std::size_t(i)]; l=std::min(l,lore(std::max(n.skill[std::size_t(i)],levelOf(before[std::size_t(i)]))+dt/(folk.grown*(1.2+5*(1-nation::Ground::ramp(0,7,n.skill[std::size_t(Skill::Reckon)])))))); }
        // A way up is one great work: it is begun when the purse of their patience can carry it.
        if (n.rise<0) { const Thing* up=nullptr; for (const auto& t:all) if (t.kind==Kind::Rise && t.no==No::None && t.prize>0 && t.cost<full/dt*hopes*.5 && (!up || t.cost<up->cost)) up=&t; if (up) { n.rise=up->form; n.riseOf=up->stuff; n.waste=o.waste=up->worth; n.upSince=year; purse=std::max(0.,purse-up->cost*.3); note(*up,false); } }
        // Building: the best first, each by no more than so much a year, until the purse is empty or nothing pays.
        std::vector<Thing*> row; for (auto& t:all) if (t.no==No::None && t.kind!=Kind::Rise && t.place!=Place::Star && t.pays>1/hopes) row.push_back(&t); std::stable_sort(row.begin(),row.end(),[](const Thing* a, const Thing* b) { return a->pays>b->pays; }); double grewHome=0, grewFood=0, grewOut=0;
        // Ground is not alike everywhere: ways of food that pay half as well as the best of them are begun side by side, each on what suits it, and as far as that goes.
        double bestFood=0, rooms=0; for (const Thing* t:row) if (t->kind==Kind::Food) bestFood=std::max(bestFood,t->pays); const auto suits=[&](const Thing& t) { return t.pays>=.5*bestFood ? std::clamp(t.most-had[t.key()],0.,fed) : 0; }; for (const Thing* t:row) if (t->kind==Kind::Food) rooms+=suits(*t);
        for (Thing* t:row) { if (purse<=0) break; double lim; if (t->kind==Kind::Power) { const bool out=t->place==Place::Orbit; double& grew=out ? grewOut : grewHome; const double want=out ? std::max((homeW+awayW)*.2,1e9) : std::max(homeW*.18,atHome*3); lim=std::min(want-grew,out ? t->most-orbitW : std::min(left(*t),wanted(*t))); if (!out) lim=std::min(lim,most-homeW-grewHome); if (lim<=0) continue; lim=std::min(lim,purse/t->cost); grew+=lim; if (!out) { used(*t)+=lim; had_[t->serves]+=lim; if (t->stock) taken[t->stock]+=lim/std::max(t->most,1e-9); } }
            else { lim=std::min({fed*.12*suits(*t)/std::max(rooms,1.),t->most-had[t->key()],purse/t->cost}); if (lim<=0) continue; grewFood+=lim; }
            purse-=lim*t->cost; auto& to_=t->kind==Kind::Power ? n.power : n.food; bool found=false; for (auto& p:to_) if (p.first.key()==t->key()) { p.second+=lim; p.first.cost=t->cost; found=true; } if (!found) to_.push_back({*t,lim});
            }
        for (const auto& t:all) if (t.kind<=Kind::Food && t.place!=Place::Star) { double has=0; for (const auto& p:t.kind==Kind::Power ? n.power : n.food) if (p.first.key()==t.key()) has=p.second; if (has>(t.kind==Kind::Power ? .05*(homeW+awayW) : .05*fed) && has>0 && fresh(t.key())) note(t,false); }
        // At the star. Of all works that could be there the one that gives most over the years they look ahead is taken, and grows as machines, matter and need allow. When they have learnt to
        // make something half as good again, the old is melted into the new.
        if (n.rise>=0 && (!starred || n.skyOf!=starOf)) {
            starOf=n.skyOf; const Thing* s=nullptr; const starwork::Design* w=nullptr; for (const auto& t:all) if (t.kind==Kind::Power && t.place==Place::Star && t.no==No::None && t.pays>1/hopes && (!s || t.worth>s->worth)) s=&t;
            if (s) for (const auto& d:n.hung) if (d.no==starwork::No::None && d.stuff==s->stuff && int(d.way)*4+int(d.bears)==s->form) w=&d;
            const bool keeps=!starred || !w || std::min(minds/dt/std::max(s->cost,1e-300),n.swarm.machinesKg/std::max(w->doubles*w->sheetKg,1e-300)*w->powerW)*w->lasts>=n.swarm.powerW; /* what hangs is not melted into sheets that wear out faster than their hands and machines can replace them */ if (w && (!starred || (keeps && w->worth>1.5*o.star.worth))) { if (!starred || s->key()!=star.key()) note(*s,false); starred=true; star=*s; o.star=*w; o.sheetAu=w->au; o.sheetOf=w->stuff; const double cover=std::min(n.swarm.cover,w->cover*.99); n.swarm.au=w->au; if (n.swarm.m2>0) n.swarm.m2=starswarm::m2Of(cover,w->au); } }
        // Those who live away: homes of what the bodies are made of, as fast as these can be dug and force allows; and when that is not enough, ships.
        const auto eased=[&](double q) { return std::clamp((q-6)/14,0.,1.); }; /* children live where there is plenty, or where it is known what they die of */ const double learnt=(asking(schooled)-1)/(asking(kSchools)-1); const auto growth=[&](double q) { return folk.births*(.055+.945*std::clamp(std::max((q-1)/13,learnt),0.,1.))*(1-folk.calms*eased(q)); }; const double ease=eased(h), grows=growth(h), growsAway=growth(hand(folk,y,folk.enough));      // where all is scarce most children die; growth ends with us between one kilowatt a head and five
        double want=n.away*folk.enough*.6, placed=0; const double outNeed=homeW>=most*.8 ? homeW*.05 : 0;      // what home still asks for when the planet is full: a little, it could not shed more
        if (n.rise>=0 && awayW>0) {
            const double kgHome=2e4, hands=n.hands(), born=n.away*(exp(growsAway*dt)-1), leave=atHome*std::max(grows,0.)*dt*std::max(crowd,.02), wants=born+leave; double can=wants, kg=0, joule=0;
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
                const double price=starred ? each*star.cost/(star.lasts*kYearS)+kgHome*(1e-3*hands+1e-9)*2 : 1e30, own=folk.saves*strong*std::max(hand(folk,y,folk.enough)-.9,0.), seats=price<own*hopes ? std::min(left,std::max(purse,0.)/price) : 0, W=seats*each/(kYearS*dt); want+=W; purse-=seats*price;
                if (seats>0 && awayW*.3*kYearS*dt>each*1e4 && fresh((int(Kind::Room)<<9)|32)) { Thing t; t.kind=Kind::Room; t.form=1; t.stuff=star.stuff; t.place=Place::Star; t.cost=price; t.gives=own; t.pays=own/price; note(t,false); } }
        }
        // Their own planet is kept in seven tenths of its light, until the swarm has fifty times all the light that falls on it: from then on mirrors that send it back cost less than stopping.
        const bool lamps=n.swarm.powerW>50*n.sunW*n.area;
        if (starred) { const auto q=sheet(o.star); const auto b=digging(home); starswarm::Give give; give.years=dt; give.gaveW=.02*homeW+.2*orbitW; give.gaveKg=full*.1/dt/std::max(.02*n.hands(),1e-6); give.gaveKg=std::min(give.gaveKg,1e8+n.haul.kgYear); n.built+=std::max(give.gaveKg,1e8); /* engines do the work, but somebody minds them: heads that have their hands free, at home and out there */ give.mindKg=minds/dt*(o.star.sheetKg/o.star.powerW)/std::max(star.cost,1e-300); give.wantW=asks=want*1.3+outNeed; give.mostCover=lamps ? o.star.cover : std::min(o.star.cover,starswarm::coverFor(q,.7)); starswarm::grow(n.swarm,home.sun,q,b,give); }
        // People: as many as are fed; ease calms them.
        if (fate) {
            Strain w; w.bursts=can.bursts; w.fed=n.feedJ>0; w.asks=asking(schooled); w.year=year; w.dt=dt; w.people=std::max(n.people-n.away,1.); w.feeds=feeds+grewFood; w.grows=grows; w.room=folk.births*(1-folk.calms*ease); w.hand=h; w.watts=x; w.met=met; w.up=n.rise>=0; for (int i=0;i<kSkills;++i) w.level[std::size_t(i)]=levelOf(n.learnt[std::size_t(i)]);
            for (const auto& f:n.food) { const double part=f.second/std::max(w.feeds,1.); if (f.first.form&fare::Sown) w.tilled+=part; if (f.first.form&fare::Led) w.watered+=part; if (f.first.form&fare::Beast) w.herded+=part; } for (const auto& p:n.power) if (p.first.place<Place::Orbit && p.first.own) w.drawn[p.first.stock]+=p.second; for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) w.kg[std::size_t(i)]=n.kgWork(t.stuff); }
            const Fate f=fate(w); if (const double tend=1.2*f.people/w.people;tend<1) for (auto& p:n.power) if (p.first.place<Place::Orbit) p.second*=tend;      // who is left cannot tend the works of all who are gone
            n.people=n.away+f.people; bounty=f.bounty; inMarks=f.inMarks; spent=f.spent; for (int i=0;i<kSkills;++i) if (f.level[std::size_t(i)]!=w.level[std::size_t(i)]) n.learnt[std::size_t(i)]=lore(f.level[std::size_t(i)]);
        } else { const double part=atHome/std::max((fed+grewFood)*kHungry,1.), r=grows*(1-part)+folk.births*(1-folk.calms*ease)*room(1-1.5*part); /* where there is food for many more, more children live */ n.people+=atHome*(exp(std::clamp(r,-.05,.05)*dt)-1); }
        Year q; for (int i=0;i<3;++i) q.dread[std::size_t(i)]=float(dread[i]); q.urge=float(urge); q.fed=fed; { double most=0; for (const auto& f:n.food) if (f.second>most) { most=f.second; q.eats=f.first.key(); } } q.year=year; q.people=n.people; q.away=n.away; q.homeW=homeW; q.awayW=awayW; q.cover=n.swarm.cover; q.spare=spare; q.hand=h; q.asks=asking(schooled); for (int i=0;i<kStuffs;++i) { Thing t; t.stuff=Stuff(i); made(n,t); if (t.no==No::None) q.kg[std::size_t(i)]=float(n.kgWork(t.stuff)); } for (int i=0;i<kSkills;++i) q.skill[std::size_t(i)]=float(n.skill[std::size_t(i)]); double top=n.swarm.powerW; if (starred) q.force=star.key(); for (const auto& p:n.power) if (p.second>top) { top=p.second; q.force=p.first.key(); } o.years.push_back(q);
    }
    for (auto& c:o.choices) { for (const auto& p:n.power) if (p.first.key()==c.what.key()) c.more=p.second; if (starred && c.what.key()==star.key()) c.more=n.swarm.powerW; }
    const auto& e=o.years.back(); using S=starswarm::Held; o.ends=!starred ? n.rise>=0 && digging(home).empty() ? Held::Matter : n.rise<0 ? stuck>20 ? e.homeW<1e10 ? Held::Dark : Held::Bound : e.spare<1e5 ? Held::Few : Held::Growing : Held::Growing : n.swarm.cover>=.95*o.star.cover ? Held::Light : n.swarm.held==S::Done || n.swarm.powerW>=.9*asks ? n.swarm.cover>.01 ? Held::Growing : Held::Content : home.bodies.empty() || n.swarm.held==S::Matter ? Held::Matter : n.swarm.held==S::Hands ? Held::Hands : Held::Machines; return o;
}

/// What one of them had to spend in a year of the story, for the things they weigh with Weigh.h: houses, streets, tools.
inline weigh::Purse purse(const Story& s, double year, const Folk& folk) {
    weigh::Purse o; o.year=year; o.patience=folk.patience; if (s.years.empty()) return o; const Year* y=&s.years.front(); for (const auto& q:s.years) if (q.year<=year) y=&q; o.asks=y->asks;
    const double home=std::max(y->people-y->away,1.); o.people=y->people; o.watts=y->homeW/home; o.hand=y->hand; o.spare=folk.strong()*std::max(y->hand-.9,0.); o.jouleWork=o.watts>1 ? detail::handMore(folk,o.watts,folk.enough)/detail::kYearS : 0;
    for (std::size_t i=0;i<std::size_t(kStuffs);++i) o.kg[i]=y->kg[i]; for (std::size_t i=0;i<std::size_t(kSkills);++i) o.skill[i]=y->skill[i]; return o;
}
} // namespace aiverse::genesis::choice

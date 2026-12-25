#pragma once
// GENESIS, metal from small bodies: whether a people goes for it at all, and what it does it with.
//
// Nobody lists nets, tugs or mines here. There are stuffs (Weigh.h), five things a stuff can be made into (a line that bears pull, a skin that closes, a loop that
// carries current, a gatherer of light, an edge that bites) and phenomena: light presses, heat drives vapour out, a field brakes what conducts, a gas carries nickel
// and iron off, living films dissolve rock. A rock asks for things to be done: its spin taken, held together, taken apart, the metal told from the rest, and brought.
// Every set of made things is tried on every kind and size of rock; for each need the phenomenon that this set allows and that costs least is taken; a skin that is
// there to hold may press light as well. The set that leaves its people most is what they have, and "nothing" is one of the sets.
//
//   const auto c=skymetal::caseOf(home,seed);         // its story (Choice.h), its ores (Metals.h), and which phenomena it has met by then (Phenomena.h)
//   const auto o=skymetal::decide(c);                 // o.goes, o.year, o.works (made things, phenomena, rock, bill), o.metals, o.why
//   skymetal::told(o.works,true)                      // in words
//
// Work is counted as in Weigh.h: years of bare hands. ASSUMED, each good to a factor of a few: how many small bodies there are (as about the Sun, `rubble` scales it),
// how they spin, what a head wants of each metal, how fast films and gases eat, what skill each phenomenon asks. No engine, no files, no chance.
#include "Choice.h"
#include "Metals.h"
#include "Phenomena.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace aiverse::genesis::skymetal {
using metals::Metal; using metals::kMetals; using metals::Rubble; using nation::Said; using weigh::Stuff; using weigh::kStuffs; using weigh::kMatter; using weigh::Skill; using weigh::kSkills;

enum class Made : std::uint8_t { Line, Skin, Loop, Light, Edge }; inline constexpr int kMades=5;
inline constexpr std::array<Said,kMades> kMadeSaid{{{"трос","a line"},{"оболочка","a skin"},{"виток с током","a loop of current"},{"собиратель света","a gatherer of light"},{"резец","an edge"}}};
enum class Need : std::uint8_t { Spin, Hold, Part, Sort, Bring }; inline constexpr int kNeeds=5;
inline constexpr std::array<Said,kNeeds> kNeedSaid{{{"остановить вращение","take its spin"},{"удержать","hold it together"},{"разобрать","take it apart"},{"отделить металл","tell the metal from the rest"},{"привезти","bring it"}}};
enum class Act : std::uint8_t { None, Pure, Unwind, Brake, Press, Vapour, Steam, Throw, Close, Draw, Knit, Bite, Melt, Stir, Carry, Eat, Pick, Settle, count }; inline constexpr int kActs=int(Act::count);
/// asks: level of the skill it wants before they can do it.
struct Phenomenon { Said name; Skill skill; int level; };
inline constexpr std::array<Phenomenon,kActs> kPhenomena{{
    {{"-","-"},Skill::Heat,0},{{"это уже металл","it is metal as it is"},Skill::Heat,0},
    {{"груз на тросе уносит вращение","a weight on a line carries the spin off"},Skill::Sky,8},{{"поле тормозит проводящую глыбу","a field brakes a rock that conducts"},Skill::Reckon,8},
    {{"давит свет","light presses"},Skill::Sky,9},{{"жар гонит пар камня","heat drives vapour out of the rock"},Skill::Heat,8},{{"жар гонит водяной пар","heat drives steam out of the rock"},Skill::Heat,6},
    {{"поле бросает крошку","a field throws grains"},Skill::Reckon,9},{{"оболочка смыкается вокруг","a skin closes around it"},Skill::Spin,6},
    {{"поле держит железо","a field holds iron"},Skill::Reckon,7},{{"живая ткань прорастает и скрепляет","living tissue grows through and knits it"},Skill::Living,8},
    {{"резец снимает стружку","an edge takes chips"},Skill::Fine,8},{{"собранный свет плавит","gathered light melts"},Skill::Heat,7},{{"поле греет и плавит металл","a field heats and melts metal"},Skill::Reckon,8},
    {{"газ уносит никель и железо","a gas carries nickel and iron off"},Skill::Heat,9},{{"живая плёнка растворяет","a living film dissolves it"},Skill::Living,9},
    {{"поле выбирает железные зёрна","a field picks the grains of iron"},Skill::Reckon,7},{{"в расплаве тяжёлое оседает","in the melt what is heavy settles"},Skill::Heat,7}}};
inline constexpr std::array<Said,3> kRubbleSaid{{{"глыба, что никогда не плавилась","a rock that never melted"},{"камень без железа","stone that lost its iron"},{"осколок железного ядра","a shard of an iron heart"}}};

/// The rocks there are. strong: Pa it bears by itself; water: share that heat drives out; share: of all small bodies.
struct Kind { double dense, strong, water, share; bool conducts; };
inline constexpr std::array<Kind,3> kKinds{{{1900,1e3,.08,.4,false},{2700,1e4,0,.58,false},{7000,2e7,0,.02,true}}};
struct Rock { Rubble kind=Rubble::Raw; double wide=10, mass=0, spinS=0, dv=0; };      // wide: m; spinS: seconds a turn; dv: m/s from its way to the planet's side
/// As about the Sun: a thousand of a kilometre come near, a hundred times as many of a tenth of that; the small spin the faster. Their ways differ from the planet's by some 15 km/s, any way at
/// all, so the closest of N differs by 15 km/s over the cube root of N: the bigger or the rarer, the farther.
inline constexpr std::array<double,8> kWides{4,7,12,20,35,60,100,170};
inline double count(Rubble k, double wide, double rubble=1) { return std::max(1000*choice::detail::pow(1000/wide,2)*kKinds[std::size_t(k)].share*rubble,1e-9); }
inline Rock rock(Rubble k, double wide, double rubble=1, double taken=0) {      // taken: so many of the nearest are gone
    Rock r; r.kind=k; r.wide=wide; const auto& q=kKinds[std::size_t(k)]; r.mass=q.dense*choice::detail::pow(wide,3)*3.14159265358979/6; r.spinS=7900*std::min(wide/200,1.);
    r.dv=std::max(15000*choice::detail::pow((taken+1)/count(k,wide,rubble),1/3.),100.); return r;
}

/// What a head wants of a metal in a year among the rich, kg. ASSUMED: about what the Earth digs now for each of its people, rounded; a tenth as much force, a tenth as much.
inline constexpr std::array<double,kMetals> kWants{200,9,.15,1,2.5,3,.4,.025,3,1.6,.04,1.5,.02,.005,.01,.007,.003,.0004,.00005};
inline constexpr double kWantsAtW=2300;

/// made: stuff of each made thing, -1 without it; kg: of each, worked out; by: phenomenon for each need; there: the metal is won where the rock is and only metal comes.
struct Works {
    std::array<std::int8_t,kMades> made{-1,-1,-1,-1,-1}; std::array<double,kMades> kg{}; std::array<Act,kNeeds> by{}; Rock rock; bool there=false, home=false;      // home: the metal is meant for the planet, else for what they build beyond it
    double plant=0, toll=0, lightM2=0, watts=0, years=0, kgYear=0, lost=0, once=0, keep=0, use=0; std::array<double,kMetals> gives{};      // plant: kg of machines that move and cast what is won; toll: work to learn what it asks; lightM2: how much the gatherer spreads, as a sail it may be the wider; watts: at the rock; years: for one rock; kgYear: metal a year; lost: share of the rock spent to move it; once, keep, use: work; gives: kg a year
    std::array<std::int8_t,kSkills> asks{};
    std::uint32_t id() const { std::uint32_t o=0; for (int m:made) o=o*8+std::uint32_t(m+1); for (Act a:by) o=o*31+std::uint32_t(a); return (o*3+std::uint32_t(rock.kind))*2+there; }
};
struct Case { choice::Home home; choice::Story story; std::array<metals::Lode,kMetals> lodes{}; double rubble=1; std::array<double,kActs> met{}; std::array<std::array<double,kWides.size()>,3> taken{}; };      // rubble: small bodies against those about the Sun, 0: none; met: the year from which they know each phenomenon; taken: rocks of each kind and size that are used up
/// What a kilogram is worth to them, and what they still want of it in a year.
struct Market { std::array<double,kMetals> priceHome{}, wantHome{}; std::array<bool,kActs> met{}; double liftWork=0, liftKg=3e7, buildWork=1e30, buildKg=0, hands=1; weigh::Purse purse; double flux=1; };      // liftWork: a kilogram to orbit; liftKg: what they can bring up for one works; buildWork, buildKg: metal for what they build beyond the planet, from where they have it now
enum class Why : std::uint8_t { Goes, Bound, NoRubble, Skill, Dear }; inline constexpr std::array<Said,5> kWhySaid{{{"выгодно","it pays"},{"с планеты не уйти","no way off the planet"},{"нет малых тел","no small bodies"},{"не умеют","they do not know how"},{"дома дешевле","it is cheaper at home"}}};
/// later: what they have instead as prices and skill change, the first works among them.
/// aimed: the year they saw it would pay and set about learning what it asks; year: it is begun.
struct Change { double year=0; Works works; };
struct Outcome { bool goes=false; std::vector<Change> later; Why why=Why::Dear; double year=0, aimed=0; Works works; weigh::Worth worth; Works nearest; double nearestTimes=0; long tried=0; };      // nearest: the best they left; nearestTimes: how many times what it gives it would have cost

namespace detail {
using choice::detail::pow; using choice::detail::exp; constexpr double kYearS=31557600, kPi=3.14159265358979323846;
/// Can this stuff be made into that at all?
inline bool can(Made m, Stuff s) {
    const auto& q=kMatter[int(s)]; switch (m) { case Made::Line: return q.strong/q.dense>3e4 && s!=Stuff::Earth; case Made::Skin: return s==Stuff::Living || s==Stuff::Thread || s==Stuff::Light || s==Stuff::Iron || s==Stuff::Carbon; case Made::Loop: return q.leads && s!=Stuff::Living; case Made::Light: return q.shines || s==Stuff::Living; default: return s==Stuff::Iron || s==Stuff::Carbon || s==Stuff::Glass; }
}
struct Set { std::array<std::int8_t,kMades> made; };
/// Work for a kilogram of a finished thing at the rock: the stuff, the making of it, the way up and twice as much again to get there. The making: three thousandths of a year of
/// one of theirs (as Shipwright.h has it for machines), less as machines do it.
inline double making(const Market& k) { return 3e-3*k.purse.hand*std::sqrt(k.hands); }
inline double price(const Market& k, Stuff s) { return k.purse.kg[std::size_t(s)]*2+making(k)+3*k.liftWork; }
inline double lore(double l) { return 2500*(pow(4,l)-1)/3; }      // as in Choice.h
struct Try { bool ok=false; Works w; double net=-1e30; };

/// One set of made things on one rock, taken apart in so many years. best: the phenomena that cost least.
inline Try attempt(const Market& k, const Set& set, const Rock& r, double years, bool there, bool home, const choice::Home& body, bool learn) {
    Try t; Works& w=t.w; w.made=set.made; w.rock=r; w.there=there; w.home=home; const auto& q=kKinds[std::size_t(r.kind)]; const double R=r.wide/2, sun=1361*k.flux, sec=years*kYearS, area=4*kPi*R*R; w.years=years+2;      // two years of ways there and back
    const auto has=[&](Made m) { return set.made[std::size_t(m)]>=0; }; const auto stuff=[&](Made m) { return Stuff(set.made[std::size_t(m)]); }; const auto of=[&](Made m) -> const weigh::Matter& { return kMatter[int(set.made[std::size_t(m)])]; };
    const auto knows=[&](Act a) { const auto& p=kPhenomena[std::size_t(a)]; if (!k.met[std::size_t(a)]) return false; return learn || k.purse.skill[std::size_t(p.skill)]+1e-9>=p.level; };
    // Force: gathered light is heat as it is; a loop wants current, a leaf gives an eighth of the light as that, an engine behind a mirror a quarter.
    const bool leaf=has(Made::Light) && stuff(Made::Light)==Stuff::Living; const double sheet=has(Made::Light) ? 2*std::max(.004,pow(.3,std::max(k.purse.skill[int(Skill::Sky)]-7,0.)))*of(Made::Light).dense/2700*(leaf ? 2 : 1) : 0;      // kg/m2, as Choice.h thins them, and as much again to hold it
    const double heatM2=sun*(leaf ? .3 : .8), currentM2=sun*(leaf ? .12 : .2); double lightM2=0, watts=0; std::array<double,kMades> kg{};
    struct Way { Act act=Act::None; double heat=0, current=0, lost=0; std::array<double,kMades> kg{}; double eaten=0; }; double lost=0;      // eaten: kg of edge worn away
    double worth=0; for (int i=0;i<kMetals;++i) worth+=metals::fragment(r.kind,Metal(i))*r.mass*(home ? k.priceHome[std::size_t(i)] : i==0 && k.buildKg>0 ? k.buildWork : 0)*.5;      // what is in the rock: a way that throws half of it away has to be so much cheaper
    // Cost of a way in work, to choose between ways: things it adds, the light it needs, the rock it throws away.
    const auto cost=[&](const Way& a) { double c=a.eaten*(has(Made::Edge) ? price(k,stuff(Made::Edge)) : 0); for (int m=0;m<kMades;++m) if (a.kg[std::size_t(m)]>kg[std::size_t(m)]) c+=(a.kg[std::size_t(m)]-kg[std::size_t(m)])*price(k,Stuff(set.made[std::size_t(m)])); if (a.heat+a.current>0) c+=has(Made::Light) ? (a.heat/heatM2+a.current/currentM2)*sheet*price(k,stuff(Made::Light)) : 1e30; return c+a.lost*worth; };
    double eaten=0; const auto take=[&](Need n, std::initializer_list<Way> ways) { const Way* b=nullptr; double low=1e29; for (const auto& a:ways) if (a.act!=Act::None && knows(a.act)) { const double c=cost(a); if (c<low) { low=c; b=&a; } } if (!b) return false; w.by[std::size_t(n)]=b->act; for (int m=0;m<kMades;++m) kg[std::size_t(m)]=std::max(kg[std::size_t(m)],b->kg[std::size_t(m)]); lightM2+=b->heat>0 ? b->heat/heatM2 : 0; lightM2+=b->current>0 ? b->current/currentM2 : 0; watts+=b->heat+b->current; lost+=b->lost; eaten+=b->eaten; const auto& p=kPhenomena[std::size_t(b->act)]; auto& s=w.asks[std::size_t(p.skill)]; s=std::max(s,std::int8_t(p.level)); return true; };
    const auto way=[](Act a) { Way o; o.act=a; return o; }; Way no;

    // What it is made of and what is wanted of that.
    double metal=0; for (int i=0;i<kMetals;++i) metal+=metals::fragment(r.kind,Metal(i))*(i==1 || i==2 || i==3 ? 0 : 1); const double moved=there ? r.mass*std::min(metal,1.) : r.mass; const bool dusty=q.strong<1e6;
    const double gauge=has(Made::Skin) ? std::max(.15,3e-4*of(Made::Skin).dense) : 0;      // kg/m2 of a skin
    // Spin. A turn: L=.4 M R2 w; by a line ten radii long a small weight takes it all.
    const double om=2*kPi/r.spinS, L=.4*r.mass*R*R*om, force=L/(R*.5*kYearS);      // braked within half a year
    Way unwind=no, brake=no, press=no, jet=no, steam=no;
    if (has(Made::Line)) { unwind=way(Act::Unwind); const double lot=.4*r.mass/121, pull=lot*om*om*11*R*1.5; unwind.lost=1/300.; unwind.kg[0]=std::max(pull*10*R*of(Made::Line).dense/of(Made::Line).strong*2,.02*r.wide*20); if (dusty && !has(Made::Skin)) unwind.kg[0]*=3; }
    if (has(Made::Loop) && q.conducts) { brake=way(Act::Brake); brake.kg[2]=20*r.wide+force*.05; brake.current=50*r.wide; }
    const double panel=has(Made::Skin) ? area/4 : has(Made::Light) ? lightM2 : 0; if (has(Made::Skin) && panel*sun/3e8*R*sec*.5>L) { press=way(Act::Press); press.kg[1]=area*.05; }
    if (has(Made::Light) && !leaf) { jet=way(Act::Vapour); jet.lost=force*.5*kYearS/1000/r.mass; jet.heat=force/1000*1e7; if (q.water>0) { steam=way(Act::Steam); steam.lost=force*.5*kYearS/1500/r.mass/q.water*.1; steam.heat=force/1500*4e6; } }
    if (!take(Need::Spin,{unwind,brake,press,jet,steam})) return t;
    // Hold. Nothing falls down there: chips, melt and dust fly off, so whatever is taken apart has to be shut in, grown through or, if it is iron, held by a field.
    Way close=no, draw=no, knit=no;
    if (has(Made::Skin)) { close=way(Act::Close); close.kg[1]=area*1.3*gauge*(stuff(Made::Skin)==Stuff::Living && r.kind==Rubble::Raw ? .05 : 1); if (stuff(Made::Skin)==Stuff::Living && r.kind==Rubble::Raw) { knit=way(Act::Knit); knit.kg[1]=area*.01; } }      // it eats the coal and water of the rock and grows
    if (has(Made::Loop) && q.conducts) { draw=way(Act::Draw); draw.kg[2]=40*r.wide; draw.current=area*300; }
    if (!take(Need::Hold,{close,draw,knit})) return t; 
    // A skin that does not bear the glow of a melt rules melting out.
    // Apart, and the metal told from the rest. kg a second for each.
    const double flow=r.mass/sec; const bool tender=(w.by[1]==Act::Close || w.by[1]==Act::Knit) && of(Made::Skin).hotK<700; Way bite=no, melt=no, stir=no, carry=no, eat=no;
    if (has(Made::Edge)) { bite=way(Act::Bite); bite.current=flow*(q.conducts ? 8e5 : 4e4); bite.eaten=r.mass*(q.conducts ? 3e-4 : 5e-5)*(stuff(Made::Edge)==Stuff::Carbon ? .3 : stuff(Made::Edge)==Stuff::Glass ? 6 : 1); bite.kg[4]=std::max(50.,flow*2e3); }
    if (has(Made::Light) && !leaf && !tender) { melt=way(Act::Melt); melt.heat=flow*(q.conducts ? 1.3e6 : 1.8e6); } if (has(Made::Loop) && q.conducts && !tender) { stir=way(Act::Stir); stir.current=flow*1.5e6; stir.kg[2]=flow*3e3+50; }
    if (has(Made::Skin) && stuff(Made::Skin)!=Stuff::Living) { carry=way(Act::Carry); const double p=1e6, V=kPi/6*pow(r.wide*1.2,3); carry.kg[1]=1.5*p*V*of(Made::Skin).dense/of(Made::Skin).strong*2+area*1.4*gauge; carry.heat=flow*metal*3e6*.3+area*50; if (flow*metal>area*3*2e-5*(q.conducts ? 1 : 10) || kMatter[int(stuff(Made::Skin))].hotK<430) carry=no; }      // the gas takes some grams off a square metre in an hour, and wants pressure
    if (has(Made::Skin) && stuff(Made::Skin)==Stuff::Living) { eat=way(Act::Eat); eat.kg[1]=area*(r.kind==Rubble::Raw ? .03 : .3); eat.heat=area*80; if (r.mass>area*(q.conducts ? 1 : 30)*2e-6*sec) eat=no; }      // it lives in the pores; iron has none
    if (!take(Need::Part,{bite,melt,stir,carry,eat})) return t; const Act part=w.by[2];
    if (part==Act::Carry || part==Act::Eat) { w.by[3]=part; } else {
        Way pure=no, pick=no, settle=no; if (r.kind==Rubble::Core) pure=way(Act::Pure); if (has(Made::Loop) && part==Act::Bite) { pick=way(Act::Pick); pick.current=flow*2e3; pick.kg[2]=flow*500+30; } if (part==Act::Melt || part==Act::Stir) { settle=way(Act::Settle); settle.heat=flow*3e5; }
        if (!take(Need::Sort,{pure,pick,settle})) return t;
    }
    // Bring: the whole rock, or the metal alone; what is left of it is there to be thrown.
    // Thrown at so many m/s, 1/ratio of the rock arrives at the most. Metal that is won there has the slag to throw first, and itself after that.
    press=jet=steam=no; Way toss=no; const double push=moved*r.dv; const auto flung=[&](Way& o, double ve, double share) {      // the W it takes; share: how much of the rock may be thrown
        const double ratio=exp(r.dv/ve), bulk=moved/r.mass, kept=std::min({1.,1/(ratio*bulk),share/(std::max(ratio-1,1e-9)*bulk)}); o.lost=1-kept; return kept*moved*(ratio-1)/(2*kYearS); };      // kg a second for two years
    if (has(Made::Light)) {
        if (!leaf) { jet=way(Act::Vapour); jet.heat=flung(jet,1000,1)*1e7; if (q.water>0) { steam=way(Act::Steam); steam.heat=flung(steam,2000,q.water*.7)*5e6; } }
        if (has(Made::Loop)) { toss=way(Act::Throw); const double m=flung(toss,3000,1); toss.current=m*4.5e6/.6; toss.kg[2]=300+m*5e4; }
    }
    if (has(Made::Skin) || has(Made::Light)) { const Made m=has(Made::Light) ? Made::Light : Made::Skin; const double A=push/(4*kYearS)/(sun*1.6/3e8); press=way(Act::Press); press.kg[std::size_t(m)]=A*(m==Made::Light ? sheet*.6 : gauge);      // no thinner than they can
        }
    if (!take(Need::Bring,{press,jet,steam,toss})) return t; if (w.by[4]==Act::Press) w.years+=2;      // four years under sail, two under a jet
    if (lost>.8) return t;
    // The bill. Things wear out in some rocks; hands watch over it all as far as machines do not.
    if (has(Made::Light)) kg[3]=std::max(kg[3],lightM2*sheet); for (int m=0;m<kMades;++m) { if (!has(Made(m))) continue; if (kg[std::size_t(m)]<=0) return t; const auto& s=kMatter[int(set.made[std::size_t(m)])]; auto& a=w.asks[std::size_t(s.skill)]; a=std::max(a,std::int8_t(s.level)); w.once+=kg[std::size_t(m)]*price(k,Stuff(set.made[std::size_t(m)])); }      // what does nothing is no part of it
    w.kg=kg; w.watts=watts; if (has(Made::Light)) w.lightM2=std::max(lightM2,w.by[4]==Act::Press ? moved*r.dv/(4*kYearS)/(sun*1.6/3e8) : 0.); w.lost=lost; { auto& a=w.asks[int(Skill::Sky)]; a=std::max<std::int8_t>(a,8); auto& b=w.asks[int(Skill::Reckon)]; b=std::max<std::int8_t>(b,7); }
    // What moves, casts and sorts so much a year: a works weighs some hundredths of what it turns out in a year; gas and films do most of that by themselves. The better their machines, the more of it is made on the spot, of the rock.
    w.plant=std::min(flow*kYearS,r.mass)*(part==Act::Carry || part==Act::Eat ? .003 : .03)*(there ? 1 : .8); w.once+=w.plant*(making(k)+3*k.liftWork*std::sqrt(k.hands)); double bulk=w.plant*std::sqrt(k.hands); for (double v:kg) bulk+=v; if (bulk>k.liftKg) return t;
    w.once+=2000*k.hands*k.purse.hand; w.keep=eaten/w.years*(has(Made::Edge) ? price(k,stuff(Made::Edge)) : 0)+40*k.hands*k.purse.hand+w.once*.03;
    const double kept=1-lost, won=part==Act::Eat ? .7 : .85; double kgYear=0; for (int i=0;i<kMetals;++i) { const double c=metals::fragment(r.kind,Metal(i)); if (i>=1 && i<=3) continue; w.gives[std::size_t(i)]=c*r.mass*kept*won/w.years; }
    // Noble metals come only where the bulk is taken off them (gas, film) or where they settle; out of solid iron no edge gets them.
    const bool noble=part==Act::Carry || part==Act::Eat; if (!noble) for (Metal m:{Metal::Platinum,Metal::Gold,Metal::Silver,Metal::Cobalt,Metal::Nickel}) w.gives[std::size_t(m)]=0;
    if (home) { const auto& g=body.ground; const double air=g.air>.05 ? .9 : 0; for (int i=0;i<kMetals;++i) { w.gives[std::size_t(i)]*=air; const double v=w.gives[std::size_t(i)]; kgYear+=v; w.use+=std::min(v,k.wantHome[std::size_t(i)])*k.priceHome[std::size_t(i)]; } w.use-=kgYear*1e-5*k.purse.hand; }      // cast into blunt bodies and let fall through the air
    else { kgYear=w.gives[0]+(noble ? w.gives[std::size_t(Metal::Nickel)] : 0); w.use=std::min(kgYear,k.buildKg)*k.buildWork; } w.kgYear=kgYear;
    w.watts=watts; // What they do not know yet has to be learnt first, by people; it is weighed as one more cost.
    for (int i=0;i<kSkills;++i) if (w.asks[std::size_t(i)]>k.purse.skill[std::size_t(i)]+1e-9) w.toll+=std::max(lore(w.asks[std::size_t(i)])-lore(k.purse.skill[std::size_t(i)]),0.);
    // Of one kind as many as are wanted: the more alike they need, the thinner the learning is spread.
    const double sets=home ? std::max(1.,std::min(k.wantHome[0]/std::max(w.gives[0],1.),50.)) : std::max(1.,std::min(k.buildKg/std::max(kgYear,1.),50.)), calm=std::max(body.folk.patience,.1);
    t.net=w.use-w.once*(1/15.+1/calm)-w.keep-w.toll/sets/calm; t.ok=true; return t;
}
} // namespace detail

inline weigh::Option option(const Works& w, double people=1) { weigh::Option o; o.id=w.id(); o.asks=w.asks; o.heads=std::max(people,1.); o.cost=w.once; o.keep=w.keep; o.lasts=15; o.use=w.use; return o; }

/// Who asks: what a year of the story, or Choice.h itself, tells of them. buildKg: what they build beyond the planet in a year.
struct Asker { weigh::Purse purse; double sinceUp=0, atHome=0, buildKg=0, waste=25; };
/// Prices of a year. used: kg taken out of the ground so far.
inline Market market(const Case& c, const Asker& w, const std::array<double,kMetals>& used) {
    using namespace detail; Market k; k.purse=w.purse; const auto& p=k.purse; for (int i=0;i<kActs;++i) k.met[std::size_t(i)]=c.met[std::size_t(i)]<=p.year; k.flux=c.home.ground.flux; k.buildKg=w.buildKg;
    k.hands=std::max(1/(1+exp(2.5*(p.skill[int(Skill::Reckon)]-9))),1e-7); const auto& g=c.home.ground; const double vo2=g.gravityG*choice::detail::kG*g.radius; k.liftWork=.5*vo2*w.waste*p.jouleWork; k.liftKg=1e7*std::clamp(w.sinceUp,.2,3.);      // ten thousand tonnes a year can go up (Choice.h); the first way up is new, and they will not gather for more than three years
    const double heat=std::max(pow(.6,std::max(p.skill[int(Skill::Heat)]-3,0.)),.05), rich=std::min(p.watts/kWantsAtW,3.);
    static const auto ours=metals::lode({}); for (int i=0;i<kMetals;++i) { const auto& q=c.lodes[std::size_t(i)]; const double want=kWants[std::size_t(i)]*rich, plain=std::max(metals::work(Metal(i),q.crust,0,g.gravityG,1),q.work), gone=q.lies ? std::min(used[std::size_t(i)]/std::max(q.tonnes*1000,1.),1.) : 1;
        // The best ore goes first; when it is gone they grind plain rock, or do with another stuff: ASSUMED, past ten times what it costs on the Earth.
        k.priceHome[std::size_t(i)]=std::min(q.work*pow(plain/q.work,gone),10*ours[std::size_t(i)].work)*metals::kYear/3000*heat; k.wantHome[std::size_t(i)]=want*w.atHome; }
    // What they build beyond the planet is of metal brought up or dug from moons, whichever is cheaper to them.
    const double metal=p.has(Stuff::Iron) ? p.kg[int(Stuff::Iron)] : p.has(Stuff::Light) ? p.kg[int(Stuff::Light)] : 0; k.buildWork=metal>0 ? metal*8*.3+k.liftWork : 1e30;
    double least=1e30; for (const auto& b:c.home.bodies) if (!b.giant) least=std::min(least,b.liftJkg); if (least<1e29) k.buildWork=std::min(k.buildWork,kMatter[int(Stuff::Iron)].work*8*k.hands+(5e6+2*least/.6)*p.jouleWork); if (k.buildWork>1e29) k.buildKg=0; return k;
}
inline Market market(const Case& c, double year, const std::array<double,kMetals>& used) {
    Asker w; w.purse=choice::purse(c.story,year,c.home.folk); const choice::Year *y=&c.story.years.front(), *next=y; for (const auto& q:c.story.years) { if (q.year<=year) y=&q; if (q.year<=year+25) next=&q; } w.sinceUp=year-choice::upYear(c.story); w.atHome=std::max(y->people-y->away,0.);
    for (const auto& q:c.story.choices) if (!q.learnt && q.what.kind==choice::Kind::Rise && q.year<=year) w.waste=choice::detail::kLift[q.what.form].waste;
    const double dt=std::max(next->year-y->year,5.); w.buildKg=std::max(next->away-y->away,0.)/dt*2e4*.5+std::max(next->awayW-y->awayW,0.)/dt*1e-3; return market(c,w,used);      // homes and sheets
}
/// Fields want a people that knows what a current does to a magnet; gathered heat one that has seen a bright bowl or a drop of water burn. Whoever never met that at home does not think of it.
inline Case caseOf(const choice::Home& home, std::uint64_t seed, double rubble=1, double to=9000) {
    Case c; c.home=home; if (c.home.sources) c.home.sources=phenomena::sources(home,seed); c.rubble=rubble;      // what remembers a life is not lent to another
    const auto& g=home.ground; metals::World w; w.seed=seed; w.gravityG=g.gravityG; w.radiusM=g.radius; w.ageGyr=g.ageGyr; w.iron=g.iron; w.rust=g.rust; w.heat=g.heat; w.rainMm=g.rainMm; w.warmC=g.warmC; w.seaShare=g.sea; w.oxygenPa=g.airPa*g.oxygenPermille/1000; w.flux=g.flux; w.fuel=std::max(g.tame ? g.fuel : 0.,g.clear*std::min(1.,g.flux)); c.lodes=metals::lode(w); choice::ores(c.home,seed);
    c.story=choice::live(c.home,-10000,to); c.met.fill(-1e30); const double up=choice::upYear(c.story); if (up>1e8) return c; using phenomena::Turn; const auto tale=phenomena::unfold(c.home,c.story,seed,up+2100);
    const auto since=[&](Turn t) { for (const auto& m:tale.met) if (m.turn==t) return m.year; return tale.last.known[std::size_t(t)] ? -1e30 : 1e30; }; const double field=since(Turn::Drive), bowl=std::min(since(Turn::Mirror),since(Turn::Drop));
    for (Act a:{Act::Brake,Act::Throw,Act::Draw,Act::Stir,Act::Pick}) c.met[std::size_t(a)]=field; for (Act a:{Act::Vapour,Act::Steam,Act::Melt}) c.met[std::size_t(a)]=bowl; return c;
}
/// All sets on all rocks in one year, and the best. learn: also what they would have to learn for it.
inline detail::Try best(const Case& c, const Market& k, bool learn, long* tried=nullptr, bool beyond=false) {      // beyond: only for what they build beyond the planet
    using namespace detail; Try top; std::vector<int> of[kMades]; for (int m=0;m<kMades;++m) { of[m].push_back(-1); for (int s=0;s<kStuffs;++s) if (can(Made(m),Stuff(s)) && k.purse.kg[std::size_t(s)]>0) of[m].push_back(s); }
    for (int kind=0;kind<3;++kind) for (std::size_t size=0;size<kWides.size();++size) { const Rock r=rock(Rubble(kind),kWides[size],c.rubble,c.taken[std::size_t(kind)][size]); if (r.dv>8000) continue; for (int a:of[0]) for (int b:of[1]) for (int l:of[2]) for (int g:of[3]) for (int e:of[4]) { if (g<0 || (b<0 && l<0)) continue; for (double years:{1.,4.,12.}) for (int there=0;there<2;++there) for (int home=0;home<(beyond ? 1 : 2);++home) {
        if (years+2>c.home.folk.patience) continue; const Set s{{std::int8_t(a),std::int8_t(b),std::int8_t(l),std::int8_t(g),std::int8_t(e)}}; const auto t=attempt(k,s,r,years,there,home,c.home,learn); if (tried) ++*tried; if (t.ok && t.net>top.net) top=t; } } } return top;
}
/// The whole story of a people: the first year in which it pays them to go, or why it never does. A few seconds.
inline Outcome decide(const Case& c, double step=10, double follow=2000) {      // follow: years after the first works to look on, 0: none
    using namespace detail; Outcome o; const double up=choice::upYear(c.story); const auto& folk=c.home.folk; if (up>1e8) { o.why=Why::Bound; return o; } if (c.rubble<=0) { o.why=Why::NoRubble; return o; }
    std::array<double,kMetals> used{}; std::array<double,kSkills> knows{}; double last=c.story.years.front().year, next=up; bool any=false; for (const auto& y:c.story.years) {
        const double dt=y.year-last; last=y.year; const double home=std::max(y.people-y.away,0.), rich=std::min(y.homeW/std::max(home,1.)/kWantsAtW,3.); for (int i=0;i<kMetals;++i) used[std::size_t(i)]+=.5*kWants[std::size_t(i)]*rich*home*dt;      // half comes back out of old things
        if (y.year<next || (o.goes && y.year>o.year+follow)) continue; next=y.year+(o.goes ? 200 : step); auto k=market(c,y.year,used); for (int i=0;i<kSkills;++i) k.purse.skill[std::size_t(i)]=std::max(k.purse.skill[std::size_t(i)],knows[std::size_t(i)]);
        const auto t=best(c,k,!o.goes,&o.tried); if (!t.ok) continue; if (o.goes) { if (t.net>0 && (t.w.made!=o.later.back().works.made || t.w.rock.kind!=o.later.back().works.rock.kind || t.w.by[2]!=o.later.back().works.by[2] || t.w.by[4]!=o.later.back().works.by[4])) o.later.push_back({y.year,t.w}); continue; } any=true; const double times=(t.w.use-t.net)/std::max(t.w.use,1e-30); if (!o.nearestTimes || times<o.nearestTimes) { o.nearest=t.w; o.nearestTimes=times; }
        if (t.net<=0) continue; if (t.w.toll<=0) { const std::vector<weigh::Option> two{weigh::Option{},option(t.w,k.purse.people)}; const auto p=weigh::pick(two,k.purse); if (p.best==1) { o.goes=true; o.why=Why::Goes; o.year=y.year; if (!o.aimed) o.aimed=y.year; o.works=t.w; o.worth=p.worth[1]; o.later.push_back({y.year,t.w}); if (follow<=0) return o; } continue; }
        // It pays, but they cannot yet: they learn it. A level takes the young of one brood (Choice.h), and the work of those whom machines leave free.
        { if (!o.aimed) o.aimed=y.year; double levels=0; for (int i=0;i<kSkills;++i) { levels=std::max(levels,t.w.asks[std::size_t(i)]-k.purse.skill[std::size_t(i)]); } const double minds=folk.saves*home*std::max(1-.9/std::max(y.hand,.9),1e-6); const double ready=y.year+std::max(levels*folk.grown*1.2,t.w.toll/std::max(minds,1.)); next=std::max(next,ready); for (int i=0;i<kSkills;++i) knows[std::size_t(i)]=std::max(knows[std::size_t(i)],double(t.w.asks[std::size_t(i)])); }
    }
    if (!o.goes) o.why=any ? Why::Dear : Why::Skill; return o;
}
/// For Choice.h: home.quarry=skymetal::quarry(home,seed). They look at it again every fifty years, later every two hundred, and whenever they have learnt what they lacked. Works are added
/// threefold at the most from one look to the next. The nearest rocks go first, so the metal gets dearer until it no longer pays. Which phenomena they know comes from their story without it.
inline choice::Quarry quarry(const choice::Home& home, std::uint64_t seed, double rubble=1) {
    struct State { Case c; std::array<double,kMetals> used{}; std::array<double,kSkills> knows{}; double last=1e30, next=0, sets=0; Works works; choice::Haul haul; }; auto plain=home; plain.quarry=nullptr; const auto s=std::make_shared<State>(); s->c=caseOf(plain,seed,rubble);
    return [s](const weigh::Purse& p, const choice::Beyond& b) {
        auto& q=*s; if (p.year<q.last) { q.used.fill(0); q.knows.fill(0); for (auto& t:q.c.taken) t.fill(0); q.next=p.year; q.sets=0; q.haul={}; q.last=p.year; } const double dt=p.year-q.last, rich=std::min(p.watts/kWantsAtW,3.); q.last=p.year;
        for (int i=0;i<kMetals;++i) q.used[std::size_t(i)]+=.5*kWants[std::size_t(i)]*rich*p.people*dt; const auto at=[](const Works& w) { std::size_t i=0; while (kWides[i]<w.rock.wide) ++i; return i; }; if (q.sets>0) q.c.taken[std::size_t(q.works.rock.kind)][at(q.works)]+=q.sets*dt/q.works.years;
        if (q.c.rubble<=0 || p.year<q.next) return q.haul; const double look=p.year-b.up<500 ? 50 : 200; q.next=p.year+look; Asker a; a.purse=p; a.sinceUp=p.year-b.up; a.atHome=p.people; a.buildKg=b.buildKg; a.waste=b.waste; for (int i=0;i<kSkills;++i) a.purse.skill[std::size_t(i)]=std::max(p.skill[std::size_t(i)],q.knows[std::size_t(i)]);
        const auto k=market(q.c,a,q.used); const auto t=best(q.c,k,true,nullptr,true); if (!t.ok || t.net<=0) { q.haul={}; q.sets=0; return q.haul; }
        if (t.w.toll>0) { double levels=0; for (int i=0;i<kSkills;++i) { levels=std::max(levels,t.w.asks[std::size_t(i)]-a.purse.skill[std::size_t(i)]); q.knows[std::size_t(i)]=std::max(q.knows[std::size_t(i)],double(t.w.asks[std::size_t(i)])); } q.next=p.year+std::max(5.,levels*q.c.home.folk.grown*1.2); return q.haul; }
        const double most=std::ceil(b.buildKg/std::max(t.w.kgYear,1.)), afford=q.c.home.folk.saves*p.spare*p.people*.2*15/std::max(t.w.once,1.), there=.2*count(t.w.rock.kind,t.w.rock.wide,q.c.rubble)*t.w.years/look; q.sets=std::max(1.,std::min({q.sets*3+1,most,afford,there}));
        q.works=t.w; q.haul.kgYear=t.w.kgYear*q.sets; q.haul.work=(t.w.once*(1/15.+1/std::max(p.patience,.1))+t.w.keep)/std::max(t.w.kgYear,1.); return q.haul; };
}
/// "a skin of living tissue, a gatherer of light of glass; take its spin: ..."
inline std::string told(const Works& w, bool ru) {
    const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; std::string o=say(kRubbleSaid[std::size_t(w.rock.kind)])+", "+std::to_string(int(w.rock.wide))+(ru ? " м; " : " m; "); bool first=true;
    for (int m=0;m<kMades;++m) if (w.made[std::size_t(m)]>=0) { o+=(first ? "" : ", ")+say(kMadeSaid[std::size_t(m)])+(ru ? " из " : " of ")+say(kMatter[w.made[std::size_t(m)]].name); first=false; }
    for (int n=0;n<kNeeds;++n) o+="; "+say(kNeedSaid[std::size_t(n)])+": "+say(kPhenomena[std::size_t(w.by[std::size_t(n)])].name); return o;
}
} // namespace aiverse::genesis::skymetal

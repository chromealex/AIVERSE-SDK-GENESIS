#pragma once
// GENESIS, what a people holds in its hands and wears, out of phenomena, the stuffs of its planet and its own body. There is no list of tools or clothes here.
//
// A tool is an edge of some stuff and a way of working with it (Act): pressed, swung, turned, driven by the force of the town, burnt with gathered light, a jet, a
// tremor, a juice that eats. What an edge does follows from how hard it is against what is worked, from the force behind it and from the hand that holds it. A dress
// is a stuff and a way of laying it (Lay): how thick it must be follows from what the body burns, from its fur and from the air. Everything is weighed by the work of
// one for a year, as in Weigh.h, and "nothing" is always among the ways.
//
//   const auto h=phenomena::with(home,seed); const auto s=choice::live(h,-10000,3000); goods::Years years(h,s,seed);
//   const auto then=years.at(-4000);                             // what they know, have and can in that year
//   const auto t=goods::tools(then,body,goods::Work::Dig);       // best first; t[0].no says why the others cannot be
//   const auto w=goods::wear(then,body);                         // best first
//
// Body of any build: goods::Frame. Physics is simple; the shares of a year, the work a thing takes and how a hand of another build holds it are estimates
// (docs/goods.md). No engine, no pictures, no files, no chance.
#include "Phenomena.h"

namespace aiverse::genesis::goods {
using nation::Said; using weigh::No; namespace ph=phenomena;

namespace detail { inline double pow(double a, double b) { return a>0 ? dmath::exp(b*dmath::log(a)) : 0; } }

/// How it holds. Fingers close round a shaft; a coil winds round anything, but gives way under a blow; a pincer holds what is flat and cuts by itself; twigs are weak and many, good at weaving.
enum class Hold : std::uint8_t { Fingers, Coil, Pincer, Twigs };
/// Whose hands and skin. grip: pull of the hand against ours for its size; edge: Pa, how hard its own nails, claws or beak are; crew: how many small ones hold one tool; arm: m; shell: share of the trunk under a shell; rooted: does not walk, things come to it.
struct Frame {
    double massKg=65, heightM=1.7, foodW=110, fur=0, walkMps=1.35, loadKg=22, gravityG=1; int hands=2, tips=5; Hold hold=Hold::Fingers; double grip=1, edge=2e8, arm=.7, shell=0; int crew=1; bool wet=false, flies=false, rooted=false;       // wet: lives under water
};
inline Frame frameOf(const kindred::Traits& t) { Frame f; f.massKg=t.massKg; f.heightM=t.heightM; f.foodW=110*t.foodKgDay/1.7; f.fur=t.fur; f.walkMps=t.walkMps; f.loadKg=t.loadKg; f.gravityG=t.gravity; f.tips=t.fingers; f.arm=.42*t.heightM*t.limbs; return f; }
/// Of a minds::Shape (src/Minds.h), or of anything that names its parts the same way. W a kilogram as for a beast of its weight.
template<class S> Frame frameOf(const S& s, double gravityG, bool underWater, bool inAir) {
    Frame f; f.massKg=s.massKg; f.heightM=s.heightM; f.gravityG=gravityG; f.foodW=110*detail::pow(s.massKg/66,.75); f.loadKg=22*detail::pow(s.massKg/66,.67)/gravityG; f.walkMps=s.speed; f.hands=s.arms+s.spare; f.tips=s.tips; f.arm=s.arm*s.heightM; f.shell=std::clamp(double(s.shell),0.,1.); f.crew=std::max(1,s.swarm>1 ? 6 : 1); f.wet=underWater; f.flies=inAir; f.rooted=s.still;
    f.hold=s.armKind==2 ? Hold::Coil : s.armKind==3 ? Hold::Pincer : s.armKind==4 ? Hold::Twigs : Hold::Fingers; f.grip=f.hold==Hold::Coil ? .8 : f.hold==Hold::Twigs ? .4 : 1; f.edge=f.hold==Hold::Pincer ? 1.5e9 : f.hold==Hold::Fingers ? 2e8 : 5e7; return f;
}

/// Stuffs: what lies about and what is made. The second lot is that of Phenomena.h, in its order.
enum class Make : std::uint8_t { Timber, Reed, Bone, Hide, Flint, Earth, Living, Thread, Film, Iron, Copper, Light, Glass, Carbon, Crystal }; inline constexpr int kMakes=15, kRaw=5;
/// hard: Pa, what an edge of it bears; work: a year by hand for a kilogram in the thing; warm: W/m/K of a layer that holds still air.
struct Known { Said name; double dense, pa, hard, hotK, work, warm; int level; double lasts; bool tight; };
// GIVEN(raw-stuffs): five stuffs that lie about, with numbers of their own, and below what an edge of each made stuff bears; to come out of what the ground and the living hold.
inline constexpr std::array<Known,kRaw> kLies{{
    {{"дерево","timber"},600,4e7,3e7,500,.0006,.12,0,8,true},{{"стебли и кора","stalks and bark"},250,2e7,1e7,450,.0008,.05,0,2,false},{{"кость и панцирь","bone and shell"},1900,1e8,5e8,500,.003,.3,0,5,true},
    {{"шкура","hide"},900,2e7,5e6,380,.004,.045,0,6,true},{{"колотый камень","split stone"},2600,3e7,6e9,900,.001,1,0,1.5,false}}};
inline constexpr std::array<double,kMakes-kRaw> kHard{6e8,5e6,1e7,1e8,1.6e9,8e8,1e9,5.5e9,2e8,2e10}, kWarm{.5,.045,.040,.035,40,300,100,.036,.3,3};
struct Stuff { Said name{"",""}; double dense=0, pa=0, hard=0, hotK=0, warm=1, price=0, lasts=1; bool tight=false, clear=false, alive=false; };       // price: work for a kilogram this year; 0: they have none

/// A year of theirs: what they know, have and can.
struct Then {
    double year=0, hand=1, spare=.1, patience=23, watt=0, living=14, asks=1; bool net=false; ph::Net led; ph::State state; std::array<Stuff,kMakes> stuff{};      // hand: what one does against bare hands; watt: work a year for a useful watt of their net, 0: no net; living: their skill of the living; asks: Choice.h, asking()
    const Stuff& of(Make m) const { return stuff[std::size_t(m)]; } bool knows(ph::Turn t) const { return state.known[std::size_t(t)]; } double craft() const { return state.craft; }
};
namespace detail {
inline void stock(Then& t) {
    const auto& g=t.state.ground; const ph::detail::Shop shop(t.state); const double c=t.craft(), ease=pow(.8,std::min(c,8.));
    const double there[kRaw]{g.trees>.05 ? std::sqrt(std::min(1.,g.trees*2)) : 0,std::max({g.trees,g.mats,g.grass})>.05 ? 1. : 0.,g.grow>.03 || g.shore>.05 ? std::sqrt(std::clamp(g.grow+g.shore,.1,1.)) : 0,g.grow>.03 ? std::sqrt(std::clamp(g.grow,.05,1.)) : 0,g.rock>.02 ? 1. : 0.};
    const double few=std::sqrt(1+t.state.people/(t.state.landM2/1e6)/.1);      // a hide and a bone need a beast, and there are only so many to a square kilometre
    for (int i=0;i<kRaw;++i) { const auto& k=kLies[std::size_t(i)]; t.stuff[std::size_t(i)]={k.name,k.dense,k.pa,k.hard,k.hotK,k.warm,there[i]>0 ? k.work*ease/there[i]*(i==int(Make::Bone) || i==int(Make::Hide) ? few : 1) : 0,k.lasts,k.tight,false,false}; }
    for (int i=kRaw;i<kMakes;++i) { const auto j=std::size_t(i-kRaw); const auto& b=ph::kBody[j]; auto& o=t.stuff[std::size_t(i)]; o={b.name,b.dense,b.pa,kHard[j],b.hotK,kWarm[j],shop.price[j],b.lasts,b.tight,b.clear,b.alive};
        if (Make(i)==Make::Iron && c>=4) o.hard=6e9; if (Make(i)==Make::Living && t.state.art(ph::Art::Life)>=6) o.hard=3e9; }      // iron that is quenched; teeth and shell that are grown to order
}
} // namespace detail

/// Goes along a story that was lived with phenomena::with(home,seed). Ask for years in any order.
struct Years {
    const choice::Home& home; const choice::Story& story; std::uint64_t seed; ph::Tale tale;
    Years(const choice::Home& h, const choice::Story& s, std::uint64_t code) : home(h), story(s), seed(code), tale(ph::unfold(h,s,code)) {}
    Years(choice::Home&&, const choice::Story&, std::uint64_t)=delete; Years(const choice::Home&, choice::Story&&, std::uint64_t)=delete;      // both are looked at for as long as this lives
    Then at(double year) const {
        Then t; t.year=year; t.state=ph::stateOf(home,seed); const choice::Year* y=nullptr; for (const auto& q:story.years) if (q.year<=year) y=&q; t.patience=home.folk.patience; if (!y) { detail::stock(t); return t; }
        const double at_=std::max(y->people-y->away,1.); double c=0; for (float v:y->skill) c=std::max(c,double(v)); t.state.craft=c; t.living=y->skill[std::size_t(weigh::Skill::Living)]; t.asks=y->asks; t.state.people=at_; t.state.watts=y->homeW/at_; t.hand=std::max(1.,y->hand); t.spare=std::max(.1,t.hand-.9); for (int i=0;i<ph::kTurns;++i) t.state.known[std::size_t(i)]=tale.knew(ph::Turn(i),year);
        if (const auto* q=tale.at(year)) { t.net=true; t.led=q->net; t.watt=q->net.cost*detail::pow(.8,std::max(0.,c-q->craft))*(1/q->net.lasts+1/t.patience); } detail::stock(t); return t;
    }
};

enum class Work : std::uint8_t { Dig, Cut, Shape, Hold }; inline constexpr int kWorks=4;
inline constexpr std::array<Said,kWorks> kWorkSaid{{{"рыть землю","to dig"},{"резать мягкое","to cut what is soft"},{"тесать твёрдое","to shape what is hard"},{"держать и варить","to hold and to cook"}}};
/// What is worked: how hard, Pa; joules for a cubic metre; share of a year that bare hands spend on it.
struct Task { double hard, joule, share; }; inline constexpr std::array<Task,kWorks> kTask{{{1e6,3e6,.16},{4e7,4e7,.14},{2.5e9,3e8,.10},{0,0,.08}}};
// GIVEN(acts): twelve ways to work a stuff and the levels they ask for; those that press, strike, draw, turn and are driven to come out of Devise.h, the rest out of phenomena.
enum class Act : std::uint8_t { Bare, Press, Swing, Draw, Turn, Drive, Burn, Jet, Tremor, Eat, Spark, Grow, Bowl }; inline constexpr int kActs=13;
inline constexpr std::array<Said,kActs> kActSaid{{{"голыми руками","with bare hands"},{"край, который жмут рукой","an edge pressed by hand"},{"тяжёлая голова на рукояти","a heavy head on a shaft"},{"край, который тянет зверь","an edge drawn by a beast"},{"вертят рукой или ногой","turned by hand or foot"},{"движет сила города","driven by the force of the town"},{"жжёт собранный свет","gathered light burns"},{"бьёт струя","a jet strikes"},{"дрожащий край","an edge that trembles"},
    {"живой сок разъедает","a living juice eats it away"},{"искра плавит","a spark melts it"},{"сразу выращивают нужной формы","grown in its shape from the first"},{"сосуд","a vessel"}}};
struct Tool { int id=0; Work work=Work::Dig; Act act=Act::Bare; Make edge=Make::Flint, shaft=Make::Timber; bool shafted=false; No no=No::None; double watts=0, faster=1, kg=0, cost=0, net=0, shaftM=0, thickM=0, holdAt=0; int holds=0; };      // faster: against bare hands; kg: of the edge; shaftM, thickM: length and thickness of the shaft; holdAt: 0..1 along it from the edge, the middle of the grip; holds: grips on it; cost: work once; net: work a year it saves, all told
inline std::string told(const Tool& t, bool ru) { const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; std::string o=say(kActSaid[std::size_t(t.act)]); if (t.act==Act::Bare) return o; const auto name=[&](Make m) { return say(int(m)<kRaw ? kLies[std::size_t(m)].name : ph::kBody[std::size_t(int(m)-kRaw)].name); }; o+=" ("+name(t.edge); if (t.shafted) o+=(ru ? ", рукоять: " : ", shaft: ")+name(t.shaft); return o+")"; }

/// Every way of doing a work, best first. Those that cannot be come last, each with its reason.
inline std::vector<Tool> tools(const Then& t, const Frame& f, Work work) {
    using namespace detail; std::vector<Tool> out; const auto& task=kTask[std::size_t(work)]; const auto& g=t.state.ground; const double c=t.craft(), body=75*pow(f.massKg/66,.75), two=f.hands>=2 ? 1 : .6, blow=f.hold==Hold::Coil ? .6 : f.hold==Hold::Twigs ? .5 : 1, life=t.state.art(ph::Art::Life);
    // The shaft: light, strong in pull and to be had.
    int shaft=-1; double least=1e30; for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.pa<3e7 || i==int(Make::Flint) || i==int(Make::Hide) || i==int(Make::Glass) || i==int(Make::Film) || (i==int(Make::Living) && life<4)) continue; const double need=m.price*m.dense*pow(4e7/m.pa,.67); if (need<least) { least=need; shaft=i; } }
    const auto flow=[&](double watts, double hard, double soak) { return std::min(1.,hard/(3*std::max(task.hard,1.)))*watts*soak; };      // an edge thrice as hard as what it works loses nothing
    const double bare=std::max(flow(body*.25,f.edge,1)*std::max(f.grip,.4),body*.004);
    const auto brittle=[](Make e) { return e==Make::Flint || e==Make::Glass || e==Make::Earth || e==Make::Crystal; };      // such an edge breaks in half a year
    const auto put=[&](Act a, Make e, bool shafted, No no, double watts, double kg, double upkeep, double once=0) {
        Tool q; q.id=1+int(work)*400+int(a)*20+int(e); q.work=work; q.act=a; q.edge=e; q.shafted=shafted; if (shaft>=0) q.shaft=Make(shaft); q.no=no; q.kg=kg; q.watts=watts; if (shafted) { q.shaftM=f.arm*(work==Work::Dig ? 1.9 : work==Work::Shape ? .55 : .5)*(a==Act::Draw ? 1.4 : 1); q.thickM=std::clamp(f.arm*(f.hold==Hold::Coil ? .035 : f.hold==Hold::Pincer ? .03 : .045),.006,.08); q.holdAt=a==Act::Swing || a==Act::Draw ? .8 : .5; q.holds=f.crew>1 ? f.crew : std::min(2,std::max(1,f.hands)); } else q.holds=std::min(2,std::max(1,f.hands)); const auto& m=t.of(e); if (q.no==No::None && a!=Act::Bare && m.price<=0) q.no=No::Absent; q.faster=std::max(watts/bare,.01);
        q.cost=a==Act::Bare ? 0 : kg*m.price+.004*pow(.8,c)+(shafted && shaft>=0 ? 1.2*t.of(Make(shaft)).price : 0)+once; const double save=task.share*t.hand*(1-1/q.faster+.06*std::max(0.,dmath::log(q.faster)));      // what goes faster is also done more
        q.net=a==Act::Bare ? 0 : save-q.cost*((a==Act::Bowl ? 1/m.lasts : brittle(e) ? 2 : 1/std::clamp(m.hard/1.6e9*5,.3,25.))+1/t.patience)-upkeep; if (q.no==No::None && a!=Act::Bare && q.net<=0) q.no=No::Senseless; out.push_back(q); };
    if (work==Work::Hold) {
        put(Act::Bare,Make::Flint,false,No::None,bare,0,0);
        for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); if (k==Make::Flint || (k==Make::Living && life<5) || k==Make::Crystal || k==Make::Carbon) continue; const double wall=k==Make::Timber ? .02 : k==Make::Earth ? .006 : k==Make::Reed ? .006 : k==Make::Bone ? .003 : std::max(.0015,2e5/m.pa), kg=.12*wall*m.dense, seen=k==Make::Earth ? (t.knows(ph::Turn::Burn) ? 1 : c>=2 ? .8 : .1) : 1;
            // It must hold water; to cook it must bear the hearth, where they have one.
            const double cook=m.hotK>700 ? 1 : .35, holds=m.tight || k==Make::Reed ? (m.tight ? 1 : .4) : 0; put(Act::Bowl,k,false,holds<=0 ? No::Weak : m.price<=0 ? No::Absent : No::None,bare*(1+2.5*holds*(.4+.6*cook)*seen/(1+kg*f.gravityG/std::max(f.loadKg,1.)*2)),kg,0,wall>.015 ? .004 : 0); }
    } else {
        put(Act::Bare,Make::Flint,false,No::None,bare,0,0); const bool dull=task.hard<=0; (void)dull;
        for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make e=Make(i); if (m.hard<std::max(task.hard*.5,3e7) || e==Make::Hide) continue; const double kg=work==Work::Cut ? .1 : .35; const double chips=brittle(e) ? .55 : 1;
            put(Act::Press,e,false,No::None,flow(body*.55*f.grip,m.hard,work==Work::Shape ? .35 : .8),kg,0);
            // Swung: the work of the whole body is gathered in the head; it wants a shaft, a grip and some weight. What is heavy does it, not how heavy it is to lift.
            put(Act::Swing,e,true,shaft<0 ? No::Weak : c<.5 ? No::Learn : f.wet ? No::Dull : No::None,flow(body*f.grip*two*blow,m.hard,chips*(work==Work::Cut ? .8 : 1)*std::min(1.,.5+m.dense/8000)),work==Work::Cut ? .6 : 1.2,0);
            // A beast before a plough: half a kilowatt for hours, and it has to be fed.
            if (work==Work::Dig) put(Act::Draw,e,true,g.grow<=.1 || f.wet || f.flies ? No::Absent : life<2 ? No::Learn : shaft<0 ? No::Weak : No::None,flow(450,m.hard,.6*std::min(1.,.5+m.dense/8000)),kg*4,.03+.02*(t.hand-1)*.3);
            put(Act::Turn,e,true,c<3 ? No::Learn : shaft<0 ? No::Weak : No::None,flow(body*1.1*(f.hands>2 ? 1.2 : two),m.hard,work==Work::Dig ? .3 : .95),kg*2,0,.01*pow(.8,c));
            // Driven: a kilowatt and a half from what leads the force of their town; what it costs to have it is told by the net.
            const auto by=t.led.carrier; const bool moves=t.net && t.led.served[0]; const int from=work==Work::Shape ? 4 : work==Work::Cut ? 5 : by==ph::Form::Motion || by==ph::Form::Light || by==ph::Form::Hot || by==ph::Form::Warm ? 8 : 6;      // a mill stands where it stands; into the field goes what can be led or taken along
            const double W=300*pow(1.35,std::max(c-4,0.)); put(Act::Drive,e,true,!moves ? No::Source : c<from ? No::Learn : No::None,flow(W,m.hard,.9),kg*4,t.watt*W*.1+task.share*.15,.03*pow(.72,c-4)); }
        const bool carried=t.net; const auto form=t.led.carrier; const auto special=[&](Act a, Make e, bool ways, No why, int level, double skill, double W, double soak, double soft) { put(a,e,false,!ways ? why : skill<level ? No::Learn : No::None,W*soak*(work==Work::Cut ? 1 : soft),1,t.watt*W*.15+task.share*.1,.05*pow(.72,std::max(c-level,0.))); };
        if (work!=Work::Dig) {
            const bool sun=(t.knows(ph::Turn::Mirror) || t.knows(ph::Turn::Drop)) && g.clear>.3 && !f.wet; special(Act::Burn,t.of(Make::Iron).price>0 ? Make::Iron : Make::Film,sun,No::Source,6,c,900*g.clear*(carried && form==ph::Form::Light ? 2.5 : 1),.55,.5);
            special(Act::Tremor,Make::Glass,t.knows(ph::Turn::Rock) && carried,No::Learn,7,c,700*(form==ph::Form::Sound ? 2 : 1),.75,.8); special(Act::Spark,Make::Carbon,t.knows(ph::Turn::Spark) && carried && !f.wet,No::Learn,7,c,1500*(form==ph::Form::Current ? 1.5 : .8),.6,.7);
            special(Act::Eat,Make::Living,g.grow>.1,No::Absent,7,life,120*pow(1.4,std::max(life-7,0.)),.9,g.grow); }
        special(Act::Jet,Make::Crystal,t.knows(ph::Turn::Squeeze) && carried,No::Learn,7,c,1200*(form==ph::Form::Pressure ? 2.2 : .8),.6,work==Work::Dig ? 1.4 : .55);
        if (work==Work::Shape) special(Act::Grow,Make::Living,g.grow>.1,No::Absent,10,life,2500*g.grow,1,1);
    }
    std::stable_sort(out.begin(),out.end(),[](const Tool& a, const Tool& b) { if ((a.no==No::None)!=(b.no==No::None)) return a.no==No::None; return a.net>b.net; }); return out;
}

// GIVEN(lays): seven ways to lay a stuff on a body; to come out of its shape and the air held in it.
enum class Lay : std::uint8_t { Bare, Loose, Close, Padded, Sealed, Shade, Warmed }; inline constexpr int kLays=7;
inline constexpr std::array<Said,kLays> kLaySaid{{{"ничего","nothing"},{"свободно накинуто","thrown over, loose"},{"плотно по телу","close to the body"},{"в слоях с воздухом между ними","in layers with air between"},{"глухой слой от ветра и воды","a tight skin against wind and water"},{"навес над телом от света","a shade held over the body"},{"греет или холодит сила из запаса","warmed or cooled out of a store"}}};
/// cover: trunk, legs, arms, head, 0..1; mm: thickness; clo: 1 is a suit of ours; winter, summer: C, the air it is made for.
struct Wear { int id=0; Lay lay=Lay::Bare; Make stuff=Make::Hide; No no=No::None; std::array<double,4> cover{}; double mm=0, clo=0, kg=0, need=0, winterC=0, summerC=0, cost=0, net=0; };
inline std::string told(const Wear& w, bool ru) { std::string o=ru ? kLaySaid[std::size_t(w.lay)].ru : kLaySaid[std::size_t(w.lay)].en; if (w.lay==Lay::Bare) return o; const auto n=int(w.stuff)<kRaw ? kLies[std::size_t(w.stuff)].name : ph::kBody[std::size_t(int(w.stuff)-kRaw)].name; return o+": "+(ru ? n.ru : n.en); }

/// Half of what the warmest hour has over the coldest at their homes, half way to the pole, where nobody has said where they are.
inline double night(const nation::Ground& g) { daily::Place p; p.meanC=g.homeC; p.rainMm=g.rainMm; p.cloud=g.cloud; p.flux=g.flux; p.gravityG=g.gravityG; p.airPa=g.airPa; p.molar=g.molar; p.dayHours=g.dayHours; p.radiusM=g.radius; return daily::swing(p).air/2; }
/// Every way of dressing, best first. Hides are Full where too many live for each to have a beast's skin every few years: four kilograms a year where nearly nobody lives.
///  What a dress is worth is the share of a year that cold, heat, sun and wet would take from the work of a bare one.
inline std::vector<Wear> wear(const Then& t, const Frame& f) {
    using namespace detail; std::vector<Wear> out; const auto& g=t.state.ground; const double c=t.craft(), life=t.state.art(ph::Art::Life), Q=f.foodW*1.5, area=1.85*pow(f.massKg/66,.67), air=std::max(g.air/1.225,.02);
    // The year swings about its mean, and the day about that (Daily.h).
    const double day=std::min(25.,night(g)), winter=g.homeC-7-day, summer=g.homeC+7+day*.6, still=.155*.7/pow(air,.5)*(f.wet ? .05 : 1), own=.155*2.2*f.fur; const double flux=1361*g.flux*(1-.6*g.cloud)*.25;
    const auto lost=[&](double clo, double cover, double tight, double shade, bool helped, double kg, double damp) {
        const double cloth=clo*.155*std::min(1.,.15+cover), out_=.76*Q/area, bears=33-out_*(still+own+cloth/(1+(1-tight)*.35*pow(air,.5))); const double chill=std::max(0.,bears-winter), wet=(1-tight)*std::min(1.,g.rainMm/2500)*(chill>0 ? .10 : .02);
        // Warm: what cannot be shed; dry air takes sweat away, a tight skin keeps it in, the sun adds to it.
        const double sun=flux*.6*(1-shade)*area*.3, sheds=std::max(0.,(33-summer))/(still+own+cloth)*area+area*90*(1-.8*tight*cover)*(.4+.6*g.dry)*(1-.5*std::min(1.,clo*cover/2.)*.6), hot=std::max(0.,(Q*1.5+sun-sheds)/(Q*1.5)), burn=flux/340*(1-shade)*(f.fur>.5 ? .2 : 1)*.05;
        const double drag=.4*kg*f.gravityG/std::max(f.loadKg,1.); return std::min(.9,(helped ? .15 : 1)*(1-dmath::exp(-chill/22)+.35*std::min(1.,hot))*.8+wet+burn+drag*.25+damp); };
    const double bare=lost(0,0,0,0,false,0,0); double need=0; { const double full=.76*Q/area; need=std::max(0.,((33-winter)/std::max(full,1e-3)-still-own)/.155); }
    const auto put=[&](Lay l, Make k, double clo, double mm, double kg, double tight, double shade, bool helped, No no, double upkeep, double once) {
        Wear w; w.id=1+int(l)*20+int(k); w.lay=l; w.stuff=k; w.need=need; w.winterC=winter; w.summerC=summer; w.clo=clo; w.mm=mm; w.no=no; const double part=l==Lay::Bare ? 0 : l==Lay::Shade ? .3 : l==Lay::Sealed || l==Lay::Warmed ? 1 : std::clamp(.35+need*.28,.35,1.); const double share[4]{.36,.32,.18,.14}; double cover=0, left=part; for (int i=0;i<4;++i) { const double q=std::clamp(left/share[i],0.,1.); w.cover[std::size_t(i)]=i ? q : q*(1-f.shell); cover+=w.cover[std::size_t(i)]*share[i]; left-=q*share[i]; }
        if (l==Lay::Shade) w.cover={.2,0,.2,1}; w.kg=kg*cover*area; const auto& m=t.of(k); if (w.no==No::None && l!=Lay::Bare && m.price<=0) w.no=No::Absent; if (w.no==No::None && k==Make::Hide && l!=Lay::Bare && w.kg/(m.lasts*.5)>4*std::sqrt(std::clamp(g.grow,.05,1.))/(1+t.state.people/(t.state.landM2/1e6)/.1)) w.no=No::Full; w.cost=l==Lay::Bare ? 0 : w.kg*m.price*1.5+once; w.net=l==Lay::Bare ? 0 : (bare-lost(clo,cover,tight,std::max(shade,cover*.8),helped,w.kg,k==Make::Living ? 0 : .16*std::max(0.,tight-.55)*cover))*t.hand*.9-w.cost*(1/std::max(m.lasts*(k==Make::Hide ? .5 : .3),.3)+1/t.patience)-upkeep; if (w.no==No::None && l!=Lay::Bare && w.net<=0) w.no=No::Senseless; out.push_back(w); };
    put(Lay::Bare,Make::Hide,0,0,0,0,0,false,No::None,0,0);
    for (const Make k:{Make::Reed,Make::Hide,Make::Thread,Make::Film,Make::Living,Make::Glass}) { const auto& m=t.of(k); const No can=k==Make::Living ? (life>=7 ? No::None : No::Learn) : f.wet && k==Make::Reed ? No::Dull : No::None; const double skin=k==Make::Film ? .15 : k==Make::Living ? 3 : k==Make::Hide ? 2 : k==Make::Glass ? .3 : k==Make::Reed ? 4 : .8, puff=k==Make::Hide ? .2 : k==Make::Reed ? .25 : .1;       // mm of one layer; puff: weight of what is laid thick against the solid stuff
        const double sew=.004*pow(.8,c)*(k==Make::Thread ? 2 : 1), tight=k==Make::Film ? 1 : k==Make::Hide ? .6 : k==Make::Living ? .9 : k==Make::Glass ? .1 : k==Make::Reed ? .15 : .55; const auto clo=[&](double mm) { return mm/1000/m.warm/.155; };
        if (k!=Make::Glass) { put(Lay::Loose,k,clo(skin)*.7+.15,skin,skin/1000*m.dense*.7,tight*.4,.9,false,can,0,sew*.4); put(Lay::Close,k,clo(skin)+.25,skin,skin/1000*m.dense*.7,tight*.8,.8,false,c<1 && k!=Make::Hide && can==No::None ? No::Learn : can,0,sew*1.5); }
        if (need>.4) { const double mm=std::clamp(need*.155*m.warm*1000,skin,k==Make::Living ? 12. : 60.); put(Lay::Padded,k,clo(mm)+.3,mm,mm/1000*m.dense*puff,tight*.9,.8,false,c<1 && k!=Make::Hide && can==No::None ? No::Learn : k==Make::Glass && c<6 ? No::Learn : can,0,sew*3); }
        if (k==Make::Film || k==Make::Living || k==Make::Hide) put(Lay::Sealed,k,clo(skin)+.5,skin,skin/1000*m.dense,k==Make::Hide ? .85 : 1,.8,false,c<3 && can==No::None ? No::Learn : can,0,sew*3);
        if (k!=Make::Glass && k!=Make::Living) put(Lay::Shade,k,0,skin,skin/1000*m.dense*1.5,0,.75,false,f.hands<3 && c<1 ? No::Learn : can,.004*t.hand*(f.hands>2 ? .2 : 1),sew);
        // A store of force in the cloth: thirty watts for a cold hour, taken from the net at night.
        if (k==Make::Film || k==Make::Living || k==Make::Thread) put(Lay::Warmed,k,clo(skin)+.6,skin+2,(skin/1000*m.dense+.5),tight,.8,true,!t.net ? No::Source : c<10 ? No::Learn : can,t.watt*60,.05*pow(.72,std::max(c-10,0.))); }
    std::stable_sort(out.begin(),out.end(),[](const Wear& a, const Wear& b) { if ((a.no==No::None)!=(b.no==No::None)) return a.no==No::None; return a.net>b.net; }); return out;
}
} // namespace aiverse::genesis::goods

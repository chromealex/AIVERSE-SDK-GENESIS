#pragma once
// GENESIS, the machines a people works with where matter is changed or raised: on the field, in the pit, in the workshop, on the building ground. None is named here.
//
// A machine is how its edge meets the matter (Stroke), what it stands on (Foot), where its force comes from (carriage::Fuel), of what its edge and its body are, and sizes. All that
// fit one another are tried and the sizes of each are sought by descent; what takes the least work of a year stays, and bare hands are always among the ways. What a cut
// asks follows from the strength of the matter and the thickness of the chip; what holds the body against it, from its weight, the soil under it and the area it stands on.
// So where little weighs, nothing can be drawn through the ground without ballast, and what spins or is pressed between two faces wins by itself.
//
//   const auto t=years.at(1900);                                         // goods::Years, Goods.h
//   const auto a=labour::asked(t,body,labour::sharing(t));               // what those who share their machines have to do in a year: how much, of what, how deep
//   const auto m=labour::machines(t,body,a[int(labour::Job::Till)]);     // best first; what cannot be comes last with its reason
//
// Carts, cabins and craft are those of Carriage.h; the form of what is found here: LabourForm.h. No engine, no pictures, no files, no chance. docs/labour.md
#include "Actuate.h"
#include "Carriage.h"
#include "Dig.h"
#include "Fare.h"

namespace aiverse::genesis::labour {
using carriage::Fuel; using carriage::kFuels; using goods::Frame; using goods::Make; using goods::Then; using goods::kMakes; using nation::Said; using weigh::No; namespace ph=phenomena;
using goods::detail::pow; inline constexpr double kPi=3.14159265358979323846, kG=9.80665, kHours=3000;

enum class Job : std::uint8_t { Till, Reap, Husk, Dig, Mine, Crush, Shape, Press, Lift, Hole }; inline constexpr int kJobs=10;
inline constexpr std::array<Said,kJobs> kJobSaid{{{"рыхлить поле","to loosen a field"},{"срезать урожай","to cut the harvest"},{"молоть зерно","to grind grain"},{"копать землю","to dig ground"},{"ломать породу","to break rock"},{"дробить руду","to crush ore"},{"обтачивать твёрдое","to shape what is hard"},{"формовать давлением","to form by pressing"},{"поднимать на стройке","to raise on a building ground"},{"рыть яму","to sink a hole"}}};
/// Where the matter lies: spread over ground that has to be gone over, in a wall that is eaten into, brought to what stands, hanging, or below whoever stands at the edge.
enum class Lies : std::uint8_t { Field, Face, Fed, Hangs, Below };

/// How the edge meets the matter: drawn along, rolled over it under weight, on the rim of what turns, in blows, between two faces that close, hung on a line, on an arm that goes out, fills itself and empties beside.
enum class Stroke : std::uint8_t { Drag, Roll, Spin, Blow, Squeeze, Hoist, Scoop }; inline constexpr int kStrokes=7;
inline constexpr std::array<Said,kStrokes> kStrokeSaid{{{"край тянут","an edge is drawn"},{"край катится под весом","an edge rolls under weight"},{"край на ободе вертится","edges turn on a rim"},{"бьёт","it strikes"},{"сжимает между двух граней","it closes between two faces"},{"поднимает нитью","it raises by a line"},{"загребает на руке","it scoops on an arm"}}};
enum class Foot : std::uint8_t { Stand, Skid, Wheel, Belt, Leg, Thread }; inline constexpr int kFeet=6;
inline constexpr std::array<Said,kFeet> kFootSaid{{{"стоит на месте","stands"},{"на полозьях","on runners"},{"на колёсах","on wheels"},{"на бегущей ленте","on a running belt"},{"на ногах","on legs"},{"её тянет нить","drawn by a thread"}}};

/// tough: J for a cubic metre taken off in thick chips; hard: Pa, what the edge has to outdo; deep: m, of the field or of one lift; chip: m, no thicker may the pieces be; amount: m3 in a year (Field: m2; Hangs: kg);
/// days: of the year in which it can be done; lump: m, size of what is brought; load: kg of one piece; high: m it is raised.
struct Task { Job job=Job::Till; Lies lies=Lies::Field; double tough=1e5, hard=1e6, dense=1700, deep=.15, chip=.1, amount=0, days=300, lump=.1, load=0, high=0; dig::Soil under{}; };

// GIVEN(labour-asks): how deep a field is turned, how much earth, ore and pressed goods one of them asks for, how strong stalks, grain and ore are; to come out of Fare.h, Barter.h, the houses and the rock of each planet.
inline std::array<Task,kJobs> asked(const Then& t, const Frame& f, double people) {
    std::array<Task,kJobs> o{}; const auto& g=t.state.ground; const double life=t.state.art(ph::Art::Life), rich=pow(std::max(t.hand,1.),.7);
    const auto kind=g.homeC<-4 ? dig::Kind::Frozen : g.rock>.6 && g.rainMm<300 ? dig::Kind::Soft : g.rainMm>1100 ? dig::Kind::Clay : dig::Kind::Loam; const auto soil=dig::soil(kind), top=dig::soil(dig::Kind::Loam), rock=dig::soil(dig::Kind::Rock);
    const double foodKg=f.foodW*3.156e7/1.5e7, area=std::min(4e4,fare::field(g,t.state.landM2,t.state.landM2,fare::Sown,false,std::max(life,1.),f.foodW).tilledM2);      // dry seed holds 15 MJ a kilogram
    const auto put=[&](Job j, Lies l, double tough, double hard, double dense, double deep, double chip, double amount, double days) { auto& q=o[std::size_t(j)]; q.job=j; q.lies=l; q.tough=tough; q.hard=hard; q.dense=dense; q.deep=deep; q.chip=chip; q.amount=amount*people; q.days=days; q.under=l==Lies::Field ? top : soil; return &q; };
    put(Job::Till,Lies::Field,.35*dig::toughness(top),1e6,top.density,.15,.05,area,40);      // turned every year it holds together a third as well as ground nobody has opened
    put(Job::Reap,Lies::Field,1.2e3,2e7,foodKg*3/std::max(area,1.),.5,.3,area,20);      // tough: J for a square metre, dense: kg standing on it; hard: of a stalk
    put(Job::Husk,Lies::Fed,3e7,1e8,1300,.05,2e-4,foodKg/1300,300)->lump=.004;
    put(Job::Dig,Lies::Face,dig::toughness(soil),1e6*std::sqrt(soil.hard),soil.density,std::min(dig::stands(soil,g.gravityG),2*f.heightM),.3,.25*rich,250);
    const double metal=t.of(Make::Iron).price>0 || t.of(Make::Copper).price>0 || t.of(Make::Light).price>0 ? .4*pow(rich,1.4) : .1*rich;      // kg a year; without metal stone and glass sand are broken
    { auto* q=put(Job::Mine,Lies::Face,dig::toughness(rock),1.5e8,rock.density,1.6*f.heightM,.2,metal*8/rock.density,300); q->under=rock; }
    put(Job::Crush,Lies::Fed,2.5e7,1.5e8,rock.density,.2,2e-3,metal*8/rock.density,300)->lump=.15;
    Make stuff=Make::Timber; double least=1e30; for (const Make m:{Make::Iron,Make::Copper,Make::Light,Make::Glass,Make::Living,Make::Bone,Make::Timber}) { const auto& s=t.of(m); if (s.price>0 && s.pa>5e7 && s.price*s.dense/s.pa<least) { least=s.price*s.dense/s.pa; stuff=m; } }
    const auto& s=t.of(stuff); put(Job::Shape,Lies::Fed,std::max(s.pa,5e7)*5,std::max(s.hard,1e8),s.dense,.05,2e-3,metal*.12/std::max(s.dense,300.),300)->lump=.2;
    put(Job::Press,Lies::Fed,std::max(s.pa*.35,5e6),std::max(s.pa*.35,5e6),s.dense,.05,.05,metal*.8/std::max(s.dense,300.),300)->lump=.15;      // soft from heat it gives way at a third of its strength
    { auto* q=put(Job::Lift,Lies::Hangs,0,1,1,0,1,600*rich,250); q->load=std::clamp(f.loadKg*8*std::sqrt(rich),60.,8000.); q->high=std::clamp(3*f.heightM*std::sqrt(rich)/std::sqrt(std::max(g.gravityG,.1)),6.,90.); }
    put(Job::Hole,Lies::Below,dig::toughness(soil),1e6*std::sqrt(soil.hard),soil.density,std::min(1.6*f.heightM,2*dig::stands(soil,g.gravityG)),.3,.12*rich,250);      // under houses, for wells and ditches: nobody can drive into it before it is there
    return o;
}

struct Machine {
    int id=0; Job job=Job::Till; Stroke stroke=Stroke::Drag; Foot foot=Foot::Stand; Fuel fuel=Fuel::Food; bool beast=false; Make edge=Make::Timber, body=Make::Timber; No no=No::None;
    // Its edge: width that is worked at once, radius of what carries the edges, their number on a rim or side by side, pace of the edge, thickness of a chip; pace: m/s the whole goes.
    double wide=1, r=0, u=0, chip=0, pace=0; int edges=1;
    double watts=0, flow=0, pull=0, down=0;                  // flow: m3/s, m2/s or kg/s while it works; pull: N that hold it back, down: N that the edge is pressed with
    double toolKg=0, engineKg=0, storeKg=0, holdKg=0, frameKg=0, footKg=0, ballastKg=0; int crew=1, beasts=0; bool rides=false;      // holdKg: of what it gathers or lifts; crew: who go with one; rides: they sit on it
    std::array<actuate::Drive,3> limb{}; double reach=0, cycle=0, pipePa=0; bool curls=false, teeth=true, thread=true;      // of an arm: what raises it, what draws it in, what turns its bowl; reach: m; cycle: s for one bowl; curls: the bowl turns over, or else its bottom opens; pipePa: to what they can press a liquid in a pipe, teeth, thread: whether they have such wheels and screws (Actuate.h)
    int feet=0; double footR=0, footW=0, footL=0, press=0, drag=0;      // of one foot: radius, width, length that touches; press: Pa on the ground; drag: share of its weight
    double hours=0, many=0, buildWork=0, year=1e30, bareYear=0;         // hours: of all of them in a year; many: how many there are; year: work of a year for the whole task; bareYear: the same by hand
    double kg() const { return toolKg+engineKg+storeKg+frameKg+footKg+ballastKg; }
};
inline std::string told(const Machine& m, bool ru) {
    const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; const auto name=[&](Make k) { return say(int(k)<goods::kRaw ? goods::kLies[std::size_t(k)].name : ph::kBody[std::size_t(int(k)-goods::kRaw)].name); }; if (!m.id) return ru ? "голыми руками" : "with bare hands";
    return say(kStrokeSaid[std::size_t(m.stroke)])+" ("+name(m.edge)+"), "+say(kFootSaid[std::size_t(m.foot)])+" ("+name(m.body)+"), "+(m.beast ? std::string(ru ? "тянет зверь" : "a beast pulls") : say(carriage::kFuelSaid[std::size_t(m.fuel)]));
}

/// How many share one set of machines: a village while they are drawn by hands and beasts, a town when a machine can go from field to field.
// GIVEN(labour-share): three hundred, and more with what one of them does; to come out of what the way between them costs (Carriage.h).
inline double sharing(const Then& t) { return std::clamp(300*pow(std::max(t.hand,1.),1.2),300.,std::max(t.state.heads,300.)); }

namespace detail {
// GIVEN(labour-heat): what rubs bears 100 kW on a square metre of the way round it before edge or matter burns: heads that cut rock, mills; a chip of what is worked wet carries off twenty times as much.
inline constexpr double kHeat=1e5;
/// Pieces an edge of width w is cut into: a curved blade is no wider than six tenths of its way out, and the harder the matter the narrower, or it breaks.
inline double blade(double r, double hard) { return .6*r*std::min(1.,pow(2e6/std::max(hard,1.),.25)); }
/// What a year of theirs gives to every machine alike, so that it is reckoned once.
struct Scene { const Then& t; const Frame& f; const Task& q; double G=9.8, hour=0, limb=75, beastW=500, beastKg=500, c=0; actuate::Can can{}; std::array<carriage::detail::Aboard,kFuels> force{}; std::vector<Make> bodies{}; };
inline Scene scene(const Then& t, const Frame& f, const Task& q, const devise::Can* found=nullptr) {
    Scene s{t,f,q}; s.G=t.state.ground.gravityG*kG*(f.wet ? carriage::detail::kSunk : 1); s.c=t.craft(); s.can=actuate::can(t,f,found); s.hour=t.hand/kHours; s.limb=75*pow(f.massKg/66,.75)*f.crew; s.beastW=500*std::min(1.3,1/std::sqrt(std::max(t.state.ground.gravityG,.05))); for (int i=0;i<kFuels;++i) s.force[std::size_t(i)]=carriage::detail::aboard(t,f,Fuel(i));
    std::vector<std::pair<double,Make>> all; for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); if (m.price<=0 || m.pa<3e7 || m.hard<2.5e7 || k==Make::Flint || k==Make::Hide || k==Make::Glass || k==Make::Film || k==Make::Crystal || k==Make::Thread || k==Make::Reed || (k==Make::Living && t.state.art(ph::Art::Life)<4)) continue; all.push_back({m.dense*pow(m.pa,-.8)*m.price*(1/m.lasts+1/t.patience),k}); }
    std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); for (std::size_t i=0;i<all.size() && i<4;++i) s.bodies.push_back(all[i].second); return s;
}
inline double raw(const Scene& s) {      // work of a year for all of it without any machine: with a hand-held edge, Goods.h has better ones, and machines have to outdo the best of them
    const auto& q=s.q; if (q.lies==Lies::Hangs) return q.amount*s.G*q.high/(s.limb*.35)/3600*s.hour; const goods::Work w=q.job==Job::Reap ? goods::Work::Cut : q.job==Job::Till || q.job==Job::Dig || q.job==Job::Hole ? goods::Work::Dig : goods::Work::Shape; double eff=.05; if (const auto all=goods::tools(s.t,s.f,w); !all.empty()) for (const auto& k:all) if (k.no==No::None && k.act<=goods::Act::Swing) { eff=std::clamp(k.watts/s.limb,.01,.5); break; }
    return q.amount*(q.lies==Lies::Field && q.job==Job::Till ? q.deep : 1)*q.tough*(q.job==Job::Reap ? 4 : 1+std::sqrt(.005/std::max(q.chip,1e-4))*.3)/(s.limb*eff)/3600*s.hour;
}

/// What a descent moves, all as logarithms: watts, width, radius, pace of the edge, edges, how deep a wheel presses in against its size.
inline constexpr int kDials=6; using Dials=std::array<double,kDials>;
/// Ways to turn them: each alone, and those that only pay together: more watts on more width, on a larger rim, at a higher pace.
inline constexpr std::array<Dials,11> kWays{{{1,0,0,0,0,0},{0,1,0,0,0,0},{0,0,1,0,0,0},{0,0,0,1,0,0},{0,0,0,0,1,0},{0,0,0,0,0,1},{1,1,0,0,1,0},{1,0,1,0,0,0},{1,0,0,1,0,0},{0,1,0,0,1,0},{0,1,-1,0,1,0}}};
/// One machine of given kind and sizes: false where it cannot be.
inline bool weigh(const Scene& s, const Dials& x, Machine& m) {
    using goods::Stuff; const auto& q=s.q; const auto& a=s.force[std::size_t(m.fuel)]; const Stuff &edge=s.t.of(m.edge), &body=s.t.of(m.body); const bool moves=q.lies==Lies::Field || q.lies==Lies::Face || q.lies==Lies::Below, limb=m.fuel==Fuel::Food;
    double W=std::exp(x[0]); m.wide=std::exp(x[1]); m.r=std::exp(x[2]); m.u=std::exp(x[3]); m.edges=std::clamp(int(std::exp(x[4])+.5),1,400); const double sink=std::exp(x[5]);
    if (m.wide>24 || m.wide<.02 || m.r>4 || m.r<.02 || m.u>120 || m.u<.05 || W<10 || W>3e6 || sink>.2 || sink<.002) return false;
    if (limb) { const double one=m.beast ? s.beastW : s.limb; const int n=std::max(1,int(W/one+.5)); if (n>(m.beast ? 8 : 6)) return false; W=n*one; m.beasts=m.beast ? n : 0; m.crew=m.beast ? 1 : n; } else { m.crew=1; m.beasts=0; if (m.fuel!=Fuel::Town && W<150) return false; }
    // GIVEN(labour-wear): how much of an edge a joule takes, three or sixty times as much of a brittle one, three minutes to change it, an engine of no less than 1/600 kg a watt; to come out of friction and fatigue of the stuffs.
    // An edge that does not give breaks at the first stone.
    m.watts=W; const double keep=limb ? .75 : .85, bite=std::min(1.,edge.hard/(2.5*q.hard)); if (bite<.15) return false; const bool brittle=m.edge==Make::Flint || m.edge==Make::Crystal || m.edge==Make::Bone; const double chips=!brittle ? 1 : q.lies==Lies::Fed && (m.stroke==Stroke::Squeeze || q.job==Job::Shape) ? 3 : 60; double P=W*keep, scoopKg=0, scoopWork=0, unit=1, toolM3=0, wear=1, shake=1; m.pull=m.down=0; const double g=s.G;
    // ----- what the edge does ---------------------------------------------------------------------------------------------------------------------------------
    const auto energy=[&](double chip) { return q.tough*(1+std::sqrt(.005/std::max(chip,1e-5)))/bite; };      // J/m3: thin chips have more new faces to a cubic metre
    const double wall=q.lies==Lies::Fed ? std::min(q.lump,m.wide) : q.deep;
    if (q.lies==Lies::Hangs) { m.wide=.6; m.r=std::max(m.r,.05); m.flow=P*.9/(g*q.high); m.u=P*.9/((q.load*1.15)*g); if (m.u>2.5 || m.u<.01) return false; m.down=q.load*1.15*g; m.edges=1; m.chip=0; toolM3=q.load*g*q.high*6/3e8+.02; unit=q.load; m.holdKg=q.load; }
    else if (q.job==Job::Reap) {      // a stalk gives way before a slow edge unless another edge holds it
        const double cut=m.stroke==Stroke::Squeeze ? 1-std::exp(-m.u*m.u/.3) : m.stroke==Stroke::Spin ? 1-std::exp(-m.u*m.u/700) : 0; if (cut<.85 || m.wide<.2) return false; const double J=(q.tough*(m.stroke==Stroke::Squeeze ? .6 : 1)+(m.stroke==Stroke::Spin ? .5*q.dense*.3*m.u*m.u : 0)+q.dense*g*1.2)/bite/cut; m.flow=P/J; m.pace=m.flow/m.wide; m.pull=q.tough*m.wide/cut*(m.stroke==Stroke::Spin ? .1 : .3);
        if (m.stroke!=Stroke::Spin) m.r=.05; else if (m.r<.1) return false; m.chip=m.wide/m.edges; if (m.stroke==Stroke::Squeeze && (m.chip<.03 || m.chip>.12)) return false; if (m.stroke==Stroke::Spin && (m.wide<2*m.r*.9 || m.edges*m.r<m.wide)) return false; toolM3=m.stroke==Stroke::Spin ? m.wide*m.r*.006 : m.wide*.005; m.holdKg=m.crew && !limb ? std::min(q.dense/3*m.wide*600,4000.) : 0; wear=m.u/10+.3; }
    else switch (m.stroke) {
        case Stroke::Drag: {      // side by side; each lifts what lies before it
            m.chip=m.wide/m.edges; const double thick=std::min(m.chip,wall); if (q.lies==Lies::Field && m.chip>.45) return false; if (q.lies==Lies::Fed && (q.job!=Job::Shape || limb)) return false; const double d=q.lies==Lies::Field ? q.deep : std::min(wall,q.chip); const double e=energy(std::min(d,thick)); m.pull=e*m.wide*d; m.down=.25*m.pull; m.u=std::min(P/m.pull,q.lies==Lies::Fed ? 3. : 3.5); if (m.u<.05) return false; m.pace=m.u; m.flow=m.wide*d*m.u*(q.lies==Lies::Fed ? .45 : 1); m.r=d*1.6; toolM3=m.edges*d*d*.03+m.wide*d*.01; if (q.lies==Lies::Face) m.flow*=.6; break; }
        case Stroke::Roll: {      // under weight it needs nothing to push against, only weight
            if (q.lies==Lies::Fed) return false; const double d=q.lies==Lies::Field ? q.deep : std::min(.03,wall); m.chip=m.wide/m.edges; if (m.chip>.4 || m.chip<.03 || m.r<d*1.8) return false; const double e=energy(std::min(d,m.chip))*1.5; m.pull=e*m.wide*d*.7; m.down=e*m.wide*d*1.6; m.u=std::min(P/m.pull,4.); if (m.u<.05) return false; m.pace=m.u; m.flow=m.wide*d*m.u; if (q.lies==Lies::Face) m.flow*=.4; toolM3=m.edges*kPi*m.r*m.r*.012+m.wide*.003; break; }
        case Stroke::Spin: {      // the pull is what the watts leave at the rim, whatever the matter bears
            if (q.job==Job::Press || (q.job!=Job::Shape && m.wide<.12*m.r)) return false; const double d=q.lies==Lies::Field ? q.deep : std::min(wall,m.r); if (q.lies==Lies::Field ? m.r<d*1.15 : q.lies==Lies::Face && m.r<.15) return false; if (P>kHeat*2*kPi*m.r*m.wide*(q.job==Job::Shape ? 20 : 1)) return false; if (q.job==Job::Shape && P/m.u>.001*q.hard*q.lump*q.lump) return false;      // more would bend what is being shaped
            if (q.lies!=Lies::Fed && m.edges*blade(m.r,q.hard)<2*m.wide) return false; if (q.lies==Lies::Fed && m.r>1.2) return false; const double thrown=.5*q.dense*m.u*m.u*(q.lies==Lies::Fed ? .1 : .6); if (q.job==Job::Husk || q.job==Job::Crush) { if (m.r<2*q.lump) return false; const double need=q.tough/q.dense*.02; if (.5*m.u*m.u<need) return false; const double e=q.tough*(1+std::sqrt(.005/q.chip))/bite*1.5; m.flow=P/(e+thrown); m.chip=q.chip; }
            else { double chip=.01; for (int i=0;i<6;++i) { const double Q=P/(energy(chip)+thrown); chip=std::clamp(Q/(m.wide*m.u*m.edges/(2*kPi)*std::acos(std::clamp(1-d/m.r,-1.,1.))),1e-6,q.chip); } m.chip=chip; m.flow=P/(energy(chip)+thrown); }
            m.pace=moves ? m.flow/(m.wide*d) : 0; if (moves && (m.pace>3 || (q.lies==Lies::Field && m.pace<.03))) return false; if (m.wide/m.edges*8<.05 && q.lies!=Lies::Fed) return false; m.pull=P/m.u*.4; m.down=P/m.u*.6; toolM3=2*kPi*m.r*m.wide*std::max(.004,m.r*.02)+m.edges*2e-5*(1+m.r)+30*P/m.u*(m.r+m.wide)/body.pa; wear=.5+m.u/4; shake=1.15; break; }
        case Stroke::Blow: {      // a mass that falls or is thrown; the ground under it takes what the matter does not
            if (q.lies==Lies::Field) return false; if (q.job==Job::Shape || q.job==Job::Husk) return false; const double chip=std::min(q.chip*(q.lies==Lies::Fed ? 4 : 1),.06); m.u=std::min(m.u,edge.hard>1e9 ? 12. : 6.); const double head=std::max(.5,7800*m.r*m.r*m.r*.8*std::min(1.,edge.dense/7800)); const double J=.5*head*m.u*m.u, beats=std::min(P*.8/J,15.); if (limb && beats>1.5) return false; if (J<q.tough*1e-5) return false; m.flow=J*beats/(energy(chip)*1.2); m.chip=chip; m.edges=1; m.wide=2*m.r; m.down=q.lies==Lies::Fed ? head*g*4 : 1.2*head*m.u*beats; m.pull=.3*m.down; toolM3=0; m.toolKg=head*(q.lies==Lies::Fed ? 8 : 3); wear=.5; shake=1.5; m.pace=0; if (m.job==Job::Press && J<q.tough*q.lump*q.lump*q.lump*.02) return false; break; }
        case Stroke::Squeeze: {      // two that turn against each other take in no lump they cannot grip; what holds them together feels the force, the ground does not
            if (moves || q.job==Job::Shape || m.wide<1.5*q.lump || (q.job!=Job::Press && P>kHeat*4*kPi*m.r*m.wide)) return false; const double gap=std::max(q.chip,.0003), grip=q.job==Job::Press ? .08 : .035; if (m.r<(q.lump-gap)/(2*grip)*.5) return false; const double arc=std::sqrt(m.r*std::max(q.lump-gap,gap)); const double e=q.job==Job::Press ? q.tough*1.3/bite : energy(q.chip)*.8; const double N=q.hard*.15*m.wide*std::min(arc,m.wide*2)*(q.job==Job::Press ? 3 : .25); m.flow=P/e; const double most=m.wide*(q.job==Job::Press ? q.lump*.5 : gap*4)*m.u; m.flow=std::min(m.flow,most); m.edges=2; m.chip=gap; m.down=N; toolM3=2*kPi*m.r*m.r*m.wide*.45+N*m.r*8/3e8; wear=.4; if (m.u>8) return false;
            if (5*N*m.wide*m.wide*m.wide/(384*body.pa*500*kPi/4*m.r*m.r*m.r*m.r)>.25*std::max(gap,.01*q.lump)) return false; break; }      // long rolls bend apart in the middle
        case Stroke::Scoop: {      // a bowl on an arm of two parts: it is drawn through the wall, raised, turned aside and emptied
            if ((q.lies!=Lies::Face && q.lies!=Lies::Below) || limb || m.foot==Foot::Thread || m.r<.12 || m.wide<.8*m.r || m.wide>3.5*m.r) return false; const double way=std::max(std::min(q.deep*1.1,5*m.r),2.2*m.r), L=m.reach=.8*q.deep+2.5*m.r+.35*s.f.heightM; double V=.62*m.wide*m.r*m.r, d=V/(m.wide*way); m.chip=d; m.pull=energy(d)*m.wide*d; if (m.pull>.6*q.hard*m.wide*.02*m.edges+2e7*m.wide) return false;
            const double bowl=body.dense*(2*m.wide*m.r+3*m.r*m.r)*std::max(.006,.02*m.r)*std::clamp(3e8/body.pa,.5,5.), held=V*q.dense*.8, bears=body.pa/4; double arm=bowl; for (int i=0;i<3;++i) arm=bowl+12*(m.pull*L*.45+(held+arm)*g*L*.55)/bears*body.dense*.5; if (arm>4e4) return false;
            const auto from=m.fuel==Fuel::Flesh ? actuate::Source::Flesh : m.fuel==Fuel::HotStone || m.fuel==Fuel::Pressed ? actuate::Source::Gas : m.fuel==Fuel::Burn || !s.can.current ? actuate::Source::Turn : actuate::Source::Current; const double pay=a.price; actuate::Ask k; k.from=from; k.years=8; k.dirty=1; k.shock=1; k.hours=1500; k.watt=pay; k.carry=body.price*.5;
            // GIVEN(labour-arm): where on the arm each of the three takes hold: a fifth to a third of its length from the hinge; stones no more than half of its own weight, or the edge of the hole gives way under it; to come out of a search of the linkage.
            const double turnS=4.8*std::sqrt(L/g); k.newton=2.6*(held+arm)*g; k.way=.34*L; k.pace=std::min(k.way/2.5,P*.8/k.newton); k.push=false; k.far=1.5; k.hinges=0; const auto raises=k; k.newton=2.9*m.pull; k.way=.15*L; k.pace=P*.8/k.newton; k.push=true; k.far=.6*L; k.hinges=1; const auto draws=k; k.newton=1.7*m.pull; k.way=.95*m.r; k.pace=P*.6/k.newton; k.far=L; k.hinges=2; const auto turns=k; actuate::Drive up, in, over;
            const auto give=[&](bool curl, double& flow, double& pace) { const double e=in.keeps, p=P*e; pace=std::min({p/m.pull,m.u,1.6}); const double raise=(held+arm)*g*.6*q.deep/(P*up.keeps); flow=V*(curl ? .95 : .72)/(way/pace+raise+turnS+(curl ? 1.2 : 2)); return V/std::max(flow,1e-9); };
            // One pump and one tank serve all three limbs, for they take turns: a liquid in one makes it cheaper in the next, so the three are chosen together.
            std::array<std::array<actuate::Drive,3>,3> can3; const std::array<actuate::Ask,3> asks{raises,draws,turns}; for (int i=0;i<3;++i) { auto one=asks[std::size_t(i)]; can3[std::size_t(i)][0]=actuate::best(s.can,one,false); can3[std::size_t(i)][1]=actuate::best(s.can,one,true); if (i) { one.shared=true; can3[std::size_t(i)][2]=actuate::best(s.can,one,true); } }
            double least=1e30; std::array<actuate::Drive,3> took; bool tookCurl=false; double f0=0, u0=0, f1=0, u1=0; for (int i=0;i<2;++i) for (int j=0;j<2;++j) { up=can3[0][std::size_t(i)]; in=can3[1][std::size_t(j && i ? 2 : j)]; if (!up.can() || !in.can()) continue; give(false,f0,u0); give(true,f1,u1); const double worth=q.amount/3600*s.hour*(1/f0-1/f1)/std::max(1.,q.amount/f0/3600/(10*q.days));
                over=can3[2][0]; if (const auto& wet=can3[2][i || j ? 2 : 1]; wet.can() && (!over.can() || wet.cost<over.cost)) over=wet; const bool curl=over.can() && over.cost<worth; const double cost=up.cost+in.cost+(curl ? over.cost-worth : 0); if (cost<least) { least=cost; took={up,in,over}; tookCurl=curl; } }
            if (least>1e29) return false; up=took[0]; in=took[1]; over=took[2]; m.curls=tookCurl; const double c0=give(false,f0,u0), c1=give(true,f1,u1);
            // The pump has to be as strong as the strongest of them asks.
            { double most=0, tank=0; for (int i=0;i<3;++i) if (const auto& l=took[std::size_t(i)]; (i<2 || m.curls) && l.can() && l.kind==actuate::Kind::Liquid) { const auto& e=asks[std::size_t(i)]; most=std::max(most,e.newton*e.pace/l.keeps/s.can.pumpWkg); tank=std::max(tank,30*e.newton*e.pace/l.pa+1.3*kPi*l.r*l.r*l.way); }
              for (auto* l:{&up,&in,&over}) if (l->can() && l->kind==actuate::Kind::Liquid && l->pumpKg>0) { l->kgFrom+=most-l->pumpKg+(tank-l->tankM3)*s.can.dense*1.25; l->pumpKg=most; l->tankM3=tank; } }
            if (!m.curls) over=actuate::Drive{}; m.flow=m.curls ? f1 : f0; m.u=m.curls ? u1 : u0; m.cycle=m.curls ? c1 : c0; if (m.u<.05) return false; m.limb={up,in,over}; const double at=up.kgAt*.4+in.kgAt+(m.curls ? over.kgAt : 0);
            // What only pulls cannot press the bowl into the ground: its own weight has to, and so the arm is made as heavy as the cut asks.
            const double press=.3*m.pull; const bool pushes=up.kind!=actuate::Kind::Rope; double heavy=pushes ? 0 : std::max(0.,press/g*1.6-arm-at); m.down=pushes ? press : 0; if (heavy>3*arm) return false; m.holdKg=held; toolM3=0; m.toolKg=arm+at+heavy; scoopKg=up.kgFrom+in.kgFrom+(m.curls ? over.kgFrom : 0); scoopWork=0; for (const auto& l:m.limb) if (l.can()) scoopWork+=l.cost*k.years; wear=.5; shake=1.1; m.pace=.05; break; }
        default: return false; }
    if (!(m.flow>0) || !std::isfinite(m.flow)) return false;
    if (toolM3>0) m.toolKg=toolM3*(m.stroke==Stroke::Squeeze ? (q.job==Job::Husk ? 2600 : std::max(body.dense,2600.)) : body.dense*std::clamp(3e8/body.pa,.4,6.)+edge.dense*.15);
    // ----- what it takes along ----------------------------------------------------------------------------------------------------------------------------------
    m.engineKg=(limb ? (moves ? 0 : W*.05) : m.fuel==Fuel::Town ? W/200 : W*(1/std::max(a.watt,1.)+1/600.))+scoopKg; m.storeKg=limb || a.joule>1e29 ? 0 : W*4*3600/a.joule; m.rides=!limb && moves && s.c<11 && m.foot!=Foot::Thread; const double aboard=m.toolKg+m.engineKg+m.storeKg+(moves ? m.holdKg : 0)+(m.rides ? s.f.massKg*1.4 : 0);
    // The body: a beam as long as what it carries asks for, bent by the weight on it and by the cut, and never thinner than a hand could dent.
    const double span=std::max({.6*m.wide,2.2*std::cbrt(aboard/400),q.lies==Lies::Face || q.lies==Lies::Below ? .7*q.deep : 0.,q.lies==Lies::Hangs ? q.high : 0.}), bend=(aboard*g*(moves ? 1 : .4)+m.pull+m.down)*span; const double bears=body.pa/3; m.frameKg=12*bend/bears*body.dense*(q.lies==Lies::Hangs ? 1.6 : 1)+1.5*body.dense*.004*span*span*std::clamp(1e8/body.pa,.4,3.)*(moves ? 1 : .6);
    { const double face=((aboard*g*.3+m.pull+m.down)*1.5+(limb ? 0 : P*.05))/std::max(body.hard/3,1e6); m.frameKg+=14*face*std::sqrt(face)*4*body.dense; }      // where two parts meet all of the force goes through a small face, and what is soft has to be thick there
    if (q.lies==Lies::Hangs) m.ballastKg=q.load*.5;      // what hangs out to one side is held by as much on the other
    // GIVEN(labour-field): fields two hundred metres long, ground that goes up and down by a hundredth of the way along it, lanes nearly twice as wide as they are tall, grain at an hour and a half of work a kilogram, less when one of them does more; to come out of the relief, Fare.h and the roads of the settlement.
    double lost=0; if (q.lies==Lies::Field) {      // a wide edge hangs from the middle: it bends, it misses where the ground rises and falls, it needs room to turn, and it has to be folded on the way to the field
        const double half=std::max(m.wide/2-1,0.), off=.01*half/(q.job==Job::Reap ? .5*q.deep : .4*q.deep); lost=std::min(.9,.5*off*off*(q.job==Job::Reap ? off*off : 1));      // ears hang high: only where the edge rises to them they are lost
        const double M=(m.toolKg*2.5*g+m.pull*.5)/m.wide*half*half/2, high=std::clamp(.04*m.wide,.05,.8); m.frameKg+=6*M/(high*bears)*half*body.dense*std::clamp(1e8/body.pa,.6,4.);
        const double turn=(1.6*m.wide+6)/std::clamp(m.pace,.1,1.5)+8; m.flow*=200/(200+turn*m.pace)*(1-.012*std::floor(m.wide/(1.8*s.f.heightM))); if (q.job!=Job::Reap) m.flow*=1-lost; }
    // ----- what it stands on ------------------------------------------------------------------------------------------------------------------------------------
    const auto& u=q.under; const double tan=u.friction, firm=u.cohesion*5.1+(q.lies==Lies::Field ? 0 : 3e4), limit=q.lies==Lies::Field ? std::min(firm,1.1e5) : std::min(firm,2e6); double tare=aboard+m.frameKg; m.feet=0; m.drag=0; m.footKg=0; double roll=0;
    if (moves) {
        double holds=0, own=0; switch (m.foot) { case Foot::Stand: return false; case Foot::Skid: roll=tan*.7; holds=0; own=.06; m.feet=2; break; case Foot::Wheel: case Foot::Thread: roll=.5*std::sqrt(sink)+(q.lies==Lies::Face ? .05 : 0); holds=.6; own=.10; m.feet=tare<250 ? 2 : 4; break; case Foot::Belt: roll=.07; holds=.8; own=.22; m.feet=2; break; case Foot::Leg: roll=.13; holds=.9; own=.20; m.feet=6; break; }
        if (limb || m.foot==Foot::Thread) holds=0;      // who draws it stands on feet of his own
        const double lift=limb && m.stroke==Stroke::Drag ? 0 : m.down; double kg=std::max(tare*(1+own),lift/g); const double grips=holds*(u.cohesion/std::max(limit,1e3)+tan); if (!limb && m.foot!=Foot::Thread) { const double rolls=m.stroke==Stroke::Scoop ? 0 : roll; if (grips<=roll+.02) return false; kg=std::max(kg,m.pull/((grips-rolls)*g)); }      // what scoops stands braked
        m.ballastKg=std::max(0.,kg-tare*(1+own)); if (m.ballastKg>tare*(m.stroke==Stroke::Scoop ? .5 : 12)) return false; m.footKg=(tare+m.ballastKg)*own; if (m.ballastKg>0) m.frameKg*=1+.25*m.ballastKg/(tare+m.ballastKg); const double all=m.kg()+(m.rides ? s.f.massKg*1.4 : 0)+m.holdKg; m.press=limit; const double each=all*g/limit/m.feet;
        if (m.foot==Foot::Wheel || m.foot==Foot::Thread) { const double D=std::max(std::sqrt(each/(.35*2*std::sqrt(sink))),.25); m.footR=D/2; m.footW=.35*D; m.footL=2*std::sqrt(sink)*D; m.footKg=std::max(m.footKg,m.feet*body.dense*std::clamp(2e8/body.pa,.3,3.)*D*D*m.footW*.05); if (D>5) return false; } else if (m.foot==Foot::Leg) { m.footR=std::sqrt(each*2/kPi); m.footL=m.footW=2*m.footR; } else { m.footW=std::max(std::sqrt(each/5),.04); m.footL=5*m.footW; m.footR=m.footW*.9; }
        if (m.pace>(limb ? 2.2 : 1.6*std::sqrt(g*std::max(m.footR,.1)))) return false;      // over ruts it leaps
        m.drag=roll; const double go=(roll*all*g+(m.stroke==Stroke::Spin || m.stroke==Stroke::Squeeze || m.stroke==Stroke::Blow ? .5*m.pull : 0))*std::max(m.pace,.02); if (limb && m.beast && m.pull+roll*all*g>.18*s.beastKg*kG*m.beasts*1.4) return false; if (limb && !m.beast && m.pull+roll*all*g>.35*s.f.massKg*g*m.crew) return false;
        const double left=std::max(.05,1-go/(P+go)); m.flow*=left; m.pace*=left; if (go>1.5*P) return false; m.flow*=q.lies==Lies::Field ? .75 : .6;      // turning at the end, waiting for what carries it off
    } else { if (m.foot!=Foot::Stand) return false; m.feet=4; m.press=1e5; m.flow*=.7; if (q.lies==Lies::Hangs) { const double lift=q.high/m.u; m.flow*=lift/(2*lift+90); } }      // down again, and a minute and a half to tie and to loose
    // ----- a year of it -----------------------------------------------------------------------------------------------------------------------------------------
    const double amount=q.job==Job::Till ? q.amount*q.deep : q.amount; m.hours=amount/m.flow/3600; const double shift=(m.fuel==Fuel::Town ? 16. : m.beast ? 7. : 10.)*q.days; m.many=std::max(1.,std::ceil(m.hours/shift)); if (m.many>std::max(60.,q.amount/100)) return false; (void)unit;
    double crew=m.crew; if (!limb) crew*=(moves || q.lies==Lies::Hangs ? 1. : .5)*(s.c>=10 ? pow(.5,s.c-10) : 1);
    m.buildWork=(m.frameKg+m.footKg*1.5)*body.price*2+m.toolKg*(m.stroke==Stroke::Squeeze || m.stroke==Stroke::Blow ? .6 : 1.)*body.price*2+(m.edges*2e-5+m.toolKg/std::max(body.dense,1.)*.05)*edge.dense*edge.price*2+(limb ? 0 : (m.engineKg-scoopKg)*std::max(a.kgWork,s.t.of(m.body).price*2))+scoopWork+.012*pow(.8,s.c)*(1+std::log2(1+double(m.edges))+(m.stroke==Stroke::Spin || m.stroke==Stroke::Squeeze ? 2 : 0)+(m.foot==Foot::Belt ? 4 : m.foot==Foot::Leg ? 9 : m.foot==Foot::Wheel ? 1 : 0));
    if (q.lies==Lies::Field) m.buildWork+=.02*pow(.8,s.c)*std::floor(m.wide/(1.8*s.f.heightM));      // hinges
    if (q.lies==Lies::Field) m.buildWork+=.02*pow(.8,s.c)*std::floor(m.wide/(1.8*s.f.heightM));      // hinges
    const double each=m.hours/m.many, lasts=std::clamp(1/(1/20.+each/(12000*std::clamp(body.hard/1.6e9,.01,1.))),.5,20.)*std::min(1.,.4+body.lasts/20); double year=m.many*m.buildWork*(shake/lasts+1/s.t.patience)+m.hours*crew*s.hour*1.1;
    year+=m.many*m.beasts*(.03+.006*(s.t.hand-1))*.35;      // a beast eats all year and draws other loads the rest of it
    if (!limb) year+=W*a.price*m.hours/8766*(m.fuel==Fuel::Town ? 1 : 1.3); year+=m.hours*3600*W*1e-13*wear*chips*1.5e9/std::max(edge.hard,1e7)*edge.price*200;      // an edge wears by the work it does and the softer it is
    // A blunt edge is changed or ground again by hand, three minutes each: what it loses goes with the work it does and with how hard the matter is against it.
    year+=m.hours*3600*W*1e-13*wear*chips*1.5e9/std::max(edge.hard,1e7)*std::clamp(q.hard/1.5e8,.02,1.)/(m.stroke==Stroke::Squeeze ? 2e-4 : 2e-5)*.05*s.hour;
    if (q.job==Job::Reap) year+=lost*q.amount*q.dense/3*1.5*s.hour*pow(std::max(s.t.hand,1.),-1.3);
    if (m.foot==Foot::Thread) { const auto& w=s.t.of(Make::Thread).price>0 ? s.t.of(Make::Thread) : s.t.of(Make::Iron); if (w.price<=0) return false; const double rope=(m.pull+roll*m.kg()*g)*6/std::max(w.pa,1e8)*w.dense*600; year+=m.many*(rope*w.price*1.5*(1/5.+1/s.t.patience))+m.hours*s.hour*crew*.6; }      // someone moves its two ends along the field
    m.year=year; return std::isfinite(year) && year>0;
}
} // namespace detail

// GIVEN(labour-steps): the levels of craft at which a thing that turns, a belt, legs that step by themselves, a thread from the town can be made well enough; to come out of Devise.h.
inline No reached(const Then& t, const Frame& f, Stroke k, Foot o, Fuel u, bool beast) {
    const double c=t.craft(); const auto& g=t.state.ground; if (k==Stroke::Scoop && (u==Fuel::Food || c<6)) return No::Learn; if ((k==Stroke::Spin || k==Stroke::Roll || k==Stroke::Squeeze) && c<2.5) return No::Learn; if (o==Foot::Wheel && c<2) return No::Learn; if (k==Stroke::Spin && o!=Foot::Stand && u==Fuel::Food && c<6) return No::Learn; if (o==Foot::Belt && c<7.5) return No::Learn; if (o==Foot::Leg && c<9.5) return No::Learn; if (o==Foot::Thread && (u!=Fuel::Town || c<5)) return c<5 ? No::Learn : No::Senseless;
    if (u==Fuel::Town && c<4) return No::Learn; if (beast) { if (g.grow<.08 || f.flies || f.wet) return No::Absent; if (t.state.art(ph::Art::Life)<2) return No::Learn; } else if (u==Fuel::Food && f.rooted) return No::Weak; return No::None;
}
/// All machines for a task, the best first; of each kind its best sizes and stuffs. Bare hands (id 0) stand among them at their own cost; behind them comes what does not pay, then what cannot be, with its reason.
inline std::vector<Machine> machines(const Then& t, const Frame& f, const Task& q, const devise::Can* found=nullptr) {
    using namespace detail; std::vector<Machine> out; if (q.amount<=0) return out; const Scene s=scene(t,f,q,found); const double bare=raw(s); { Machine m; m.job=q.job; m.year=m.bareYear=bare; m.hours=bare/s.hour; m.crew=1; m.many=std::ceil(m.hours/(10*q.days)); out.push_back(m); } if (s.bodies.empty()) return out;
    // Edges worth a trial: of every stuff that is not outdone by one both harder and cheaper.
    std::vector<Make> edges; const auto serves=[&](int i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); return m.price>0 && m.hard>=.4*q.hard && m.pa>=3e7 && k!=Make::Hide && k!=Make::Film && k!=Make::Thread && k!=Make::Glass && k!=Make::Earth; }; for (int i=0;i<kMakes;++i) { if (!serves(i)) continue; const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); bool worse=false; for (int j=0;j<kMakes;++j) { const auto& w=t.stuff[std::size_t(j)]; if (j!=i && serves(j) && w.hard>=m.hard && w.price*w.dense<m.price*m.dense && Make(j)!=Make::Flint) worse=true; } if (k==Make::Flint && q.lies==Lies::Field && q.job==Job::Till) worse=true; if (!worse) edges.push_back(k); }
    if (q.lies==Lies::Hangs) edges.assign(1,s.bodies[0]);
    for (int k=0;k<kStrokes;++k) for (int o=0;o<kFeet;++o) for (int u=0;u<kFuels+1;++u) {
        const bool beast=u==kFuels; const Stroke stroke=Stroke(k); const Foot foot=Foot(o); const Fuel fuel=beast ? Fuel::Food : Fuel(u); const bool moves=q.lies==Lies::Field || q.lies==Lies::Face || q.lies==Lies::Below; if ((q.lies==Lies::Below && stroke!=Stroke::Scoop) || (stroke==Stroke::Hoist)!=(q.lies==Lies::Hangs) || (foot==Foot::Stand)==moves || fuel==Fuel::None || (fuel==Fuel::Town && moves && foot!=Foot::Thread) || (foot==Foot::Thread && fuel!=Fuel::Town) || (fuel==Fuel::Food && (foot==Foot::Belt || foot==Foot::Leg)) || (fuel!=Fuel::Food && fuel!=Fuel::Town && foot==Foot::Skid)) continue;
        Machine best; best.id=1+int(q.job)*1000+k*100+o*12+u; best.job=q.job; best.stroke=stroke; best.foot=foot; best.fuel=fuel; best.beast=beast; best.pipePa=s.can.liquid && s.can.pumpWkg>0 ? std::min(s.can.sealPa,s.can.wallPa*.12) : 0; best.teeth=s.can.teeth; best.thread=s.can.thread; best.no=reached(t,f,stroke,foot,fuel,beast); if (best.no==No::None && s.force[std::size_t(fuel)].no!=No::None) best.no=s.force[std::size_t(fuel)].no; if (best.no!=No::None) { out.push_back(best); continue; }
        for (const Make body:s.bodies) for (const Make e:edges) { Machine m=best; m.body=body; m.edge=q.lies==Lies::Hangs ? body : e; m.year=1e30;
            // From a few places downhill: a dial is turned both ways, by ever smaller steps, until nothing gets cheaper.
            for (const double w0:{150.,3000.,60000.}) for (const double u0:{.8,6.,30.}) { Dials x{std::log(w0),std::log(w0<1000 ? .3 : 1.5),std::log(q.lies==Lies::Fed ? std::max(8*q.lump,.12) : .35),std::log(u0),std::log(w0<1000 ? 4. : 16.),std::log(.03)}; Machine now=m; double have=weigh(s,x,now) ? now.year : 1e30; double step=1; for (int turn=0;turn<60 && step>.03;++turn) { bool won=false; for (const auto& d:kWays) for (const double way:{step,-step}) { Dials y=x; for (int i=0;i<kDials;++i) y[std::size_t(i)]+=way*d[std::size_t(i)]; Machine n=m; if (weigh(s,y,n) && n.year<have*(1-1e-6)) { have=n.year; x=y; now=n; won=true; } } if (!won) step*=.5; }
                if (have<1e29 && now.year<best.year) best=now; } }
        best.bareYear=bare; best.no=best.year<1e29 ? No::None : No::Weak; out.push_back(best); }
    std::stable_sort(out.begin(),out.end(),[](const Machine& a, const Machine& b) { if ((a.no==No::None)!=(b.no==No::None)) return a.no==No::None; return a.year<b.year; }); return out;
}
} // namespace aiverse::genesis::labour

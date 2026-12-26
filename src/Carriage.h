#pragma once
// GENESIS, how a people moves loads and itself over its planet, out of phenomena and stuffs. There is no list of wagons, boats or trains here.
//
// A carrier is what holds the load up (Bear), what pushes it (Push), where the force comes from (Fuel), what it is made of and what it goes along (Way). All that fit
// one another are tried, with loads from one back to a hundred tons and paces from a walk to three hundred metres a second. How hard it goes follows from friction,
// drag, lift and weight; how strong and heavy it is from its stuff; what it costs from the work in it, in its way, in its force and in those who go with it. Who has
// little to carry builds no road: the way is paid by all that goes along it in a year.
//
//   goods::Years years(h,s,seed); const auto then=years.at(500);              // h, s: lived with phenomena::with()
//   const auto c=carriage::ways(then,body,carriage::routes(then)[1]);         // best first; what cannot be comes last with its reason
//   const auto all=carriage::history(years,body);                             // what carried on each route, by years
//
// Ships that leave the planet: Rocketry.h, Thrust.h. No engine, no pictures, no files, no chance. Estimates: docs/goods.md.
#include "Goods.h"

namespace aiverse::genesis::carriage {
using goods::Frame; using goods::Make; using goods::Then; using goods::kMakes; using nation::Said; using weigh::No; namespace ph=phenomena;

// GIVEN(bears): nine ways to hold a load, nine to push it, ten stores of force, nine kinds of way, and in ways() the levels they ask for; what turns, winds and rolls to come out of Devise.h.
enum class Bear : std::uint8_t { Back, Slide, Roll, Swim, Lift, Wing, Hang, Cushion, Field }; inline constexpr int kBears=9;
inline constexpr std::array<Said,kBears> kBearSaid{{{"на спине","on the back"},{"скользит","slides"},{"катится","rolls"},{"плывёт","swims"},{"висит в воздухе на лёгком газе","hangs in the air by light gas"},{"держится крыльями","is held by wings"},{"висит на нити","hangs from a thread"},{"лежит на сжатом воздухе","lies on pressed air"},{"держит магнит","a magnet holds it"}}};
enum class Push : std::uint8_t { Walk, Beasts, Pull, Turn, Sail, Drift, Stream, Tube, Coil }; inline constexpr int kPushes=9;
inline constexpr std::array<Said,kPushes> kPushSaid{{{"тянут сами","they pull it themselves"},{"тянет зверь","a beast pulls"},{"тянет бегущая нить","a running thread pulls"},{"крутит то, на чём катится","what it rolls on is turned"},{"ветер в полотне","wind in a cloth"},{"несёт течение","the stream takes it"},{"отбрасывает воду или воздух","throws water or air back"},{"давление в трубе","pressure in a tube"},{"бегущее поле дороги","a field that runs along the way"}}};
enum class Fuel : std::uint8_t { Food, None, Town, Wire, Burn, Flesh, HotStone, Pressed, Charge, Beam }; inline constexpr int kFuels=10;
inline constexpr std::array<Said,kFuels> kFuelSaid{{{"еда","food"},{"даром","for nothing"},{"сила города","the force of the town"},{"ток с дороги","a current from the way"},{"топливо с собой","fuel aboard"},{"выращенные мышцы на соке","grown muscle fed on sap"},{"раскалённый камень","hot stone"},{"сжатый газ","pressed gas"},{"запас заряда","a store of charge"},{"свет с дороги","light sent along the way"}}};
enum class Way : std::uint8_t { Open, Road, Rail, Water, Sea, Air, Thread, Tube, Coils }; inline constexpr int kWays=9;
inline constexpr std::array<Said,kWays> kWaySaid{{{"без дороги","no road"},{"дорога","a road"},{"гладкая колея","a smooth track"},{"река","a river"},{"море","the sea"},{"воздух","the air"},{"нить над землёй","a thread above the ground"},{"труба","a tube"},{"дорога с магнитами","a way of magnets"}}};

/// tons: that go along it in a year; folk: it is they who travel, and their hours count; river: a river runs the same way; sea: there is no way by land; mostKg: no larger load has room there; fast: m/s, no faster on the ground among those who walk there; net: km of way that have to lie for a km of a trip, where they go to many places; road: there is one already; bore: work once for a km of tube where houses and streets lie over it, 0: it goes into a trench in open land.
struct Route { Said name{"",""}; double km=1, tons=1; bool folk=false, sea=false, river=false; double mostKg=1e30, fast=1e30, net=1, bore=0; bool road=false; }; inline constexpr int kRoutes=6;
struct Carrier {
    int id=0; Bear bear=Bear::Back; Push push=Push::Walk; Fuel fuel=Fuel::Food; Way way=Way::Open; Make hull=Make::Timber, road=Make::Earth; No no=No::None;
    double loadKg=0, tareKg=0, mps=0, watts=0, drag=0, crew=0;       // drag: force against it as a share of its weight; crew: who go with it
    double tonKm=1e30, wayKm=0;                                      // work of one for a year for a ton over a kilometre; work once for a kilometre of its way
};
inline std::string told(const Carrier& c, bool ru) {
    const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; const auto name=[&](Make m) { return say(int(m)<goods::kRaw ? goods::kLies[std::size_t(m)].name : ph::kBody[std::size_t(int(m)-goods::kRaw)].name); };
    std::string o=say(kBearSaid[std::size_t(c.bear)]); if (c.bear!=Bear::Back) o+=" ("+name(c.hull)+")"; o+=", "+say(kPushSaid[std::size_t(c.push)]); if (c.fuel!=Fuel::Food && c.fuel!=Fuel::None) o+=" ("+say(kFuelSaid[std::size_t(c.fuel)])+")"; o+=", "+say(kWaySaid[std::size_t(c.way)]); if (c.way==Way::Road || c.way==Way::Rail || c.way==Way::Thread || c.way==Way::Tube || c.way==Way::Coils) o+=" ("+name(c.road)+")"; return o;
}

/// What a people has to carry: to the field and the well, from town to town, itself, over the sea. The richer, the more.
inline std::array<Route,kRoutes> routes(const Then& t) {
    const double town=std::clamp(std::sqrt(t.state.people)*2,150.,2e5), more=pow(t.hand,.7);       // people of a middling town
    return {{{{"с поля домой","home from the field"},2,town*.8*more,false,false},{{"из города в город","from town to town"},100,town*.04*more*std::min(1.,t.craft()/2+.1),false,false},{{"из города в город вдоль реки","from town to town along a river"},100,town*.04*more*std::min(1.,t.craft()/2+.1),false,false,true},{{"сами из города в город","themselves from town to town"},100,town*.008*more,true,false},{{"через море","over the sea"},1500,town*.004*more*std::min(1.,t.craft()/3),false,true},{{"сами через море","themselves over the sea"},3000,town*.0006*more*std::min(1.,t.craft()/3),true,true}}};
}

namespace detail {
using goods::detail::pow; inline constexpr double kG=9.80665, kHours=3000, kYearS=3.15e7;
// GIVEN(beating): against the wind a ship gets on a third as fast as before it, so out and back it makes less than half its pace.
inline constexpr double kBeats=.3;
// GIVEN(haul-day): hours a day that one can pull or carry for weeks: a beast has to graze for eight and chew for eight more, a walker who does more eats more than he brings. He who drives gives his whole day of ten hours for them.
inline constexpr double kHaul=6, kDay=10;
// A beast is kept by who sows: before that there is nothing to keep it on through the winter, and what is caught is eaten.
// GIVEN(draught): a beast of half a ton pulls a tenth of its weight at a metre a second for those hours. Hay for the nights and the winter, who minds it, and a calf that eats for four years before it pulls make a tenth of a year's work.
inline constexpr double kDraught=1, kBeastYear=.1;
/// A hub that turns true and planks that meet are cut across the grain: that takes an edge which neither chips nor bends, a metal, or a hand so fine that it grinds the same out of shell and stone.
inline bool chisel(const Then& t) { if (t.craft()>=4) return true; for (const Make m:{Make::Copper,Make::Iron,Make::Light}) { const auto& s=t.of(m); if (s.price>0 && s.hard>5e8) return true; } return false; }
// GIVEN(sunk): for those who live under water: water weighs 1025 kg a m3, and goods and carriers weigh there four tenths of what they do in air, as stone and shell do; to come out of what is carried.
inline constexpr double kWater=1025, kSunk=.4;
/// Force aboard: joules that come to the wheel from a kilogram, watts from a kilogram of what turns them into motion, work a year for a watt; and why not.
struct Aboard { No no=No::None; double joule=0, watt=0, price=0, kgWork=0; };
inline Aboard aboard(const Then& t, const Frame& f, Fuel k) {
    const auto& g=t.state.ground; const double c=t.craft(), life=t.state.art(ph::Art::Life), up=pow(1.45,std::max(c-5,0.)); const auto by=t.led.carrier; const double net=t.net ? t.watt : 0; Aboard a; const auto deny=[&](No n) { a.no=n; return a; }; const double iron=t.of(Make::Iron).price>0 ? t.of(Make::Iron).price : std::max({t.of(Make::Living).price,t.of(Make::Thread).price,t.of(Make::Glass).price})*2;
    switch (k) {
        case Fuel::Food: case Fuel::None: a.joule=1e30; a.watt=1e30; return a;
        case Fuel::Town: if (!t.net || !t.led.served[0]) return deny(No::Source); a.joule=1e30; a.watt=1e30; a.price=net; return a;
        case Fuel::Wire: if (!t.net || !t.knows(ph::Turn::Drive) || f.wet) return deny(t.net ? No::Learn : No::Source); if (c<8) return deny(No::Learn); a.joule=1e30; a.watt=60*up; a.price=net*(by==ph::Form::Current ? 1 : 1.6); a.kgWork=iron*3; return a;
        case Fuel::Burn: if (!g.lights || f.wet) return deny(No::Air); if (g.fuel<.1) return deny(No::Source); if (!t.knows(ph::Turn::SwellHot) || c<7.7) return deny(No::Learn); { const double eff=std::min(.4,.06*pow(1.9,c-7)); a.joule=(g.coal ? 3.5e7 : 1.5e7)*eff*(g.tame ? 1 : .5); a.watt=15*pow(5.,std::min(c-7,4.)); a.price=.0006/eff*(g.coal ? 1 : 3)*pow(.8,c-5); a.kgWork=iron*3; } return a;
        case Fuel::Flesh: if (g.grow<.05) return deny(No::Absent); if (!t.knows(ph::Turn::Muscle) || life<9.5) return deny(No::Learn); a.joule=1.7e7*std::min(.3,.15+.04*(life-9)); a.watt=std::min(200.,60*pow(1.3,life-8)); a.price=(net>0 ? net : .002)*1.2; a.kgWork=std::max(t.of(Make::Living).price,1e-6)*4; return a;
        case Fuel::HotStone: if (!t.net || !(by==ph::Form::Light || by==ph::Form::Hot || by==ph::Form::Pressure) || !t.knows(ph::Turn::SwellHot)) return deny(No::Source); if (c<8) return deny(No::Learn); a.joule=4.5e5*std::min(.35,.1*pow(1.4,c-7)); a.watt=20*up/2; a.price=net*1.3; a.kgWork=iron*2; return a;
        case Fuel::Pressed: { if (!t.net || !(by==ph::Form::Pressure || by==ph::Form::Current || by==ph::Form::Motion) || !t.knows(ph::Turn::Squeeze) || !t.knows(ph::Turn::Push)) return deny(No::Source); if (c<7.7) return deny(No::Learn); double best=0; for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price>0 && (m.tight || Make(i)==Make::Carbon || Make(i)==Make::Thread) && m.pa>1e8) best=std::max(best,m.pa/m.dense); } if (best<=0) return deny(No::Weak); a.joule=best*.12; a.watt=100*up; a.price=net*(by==ph::Form::Pressure ? 1.3 : 2.2); a.kgWork=iron; return a; }
        case Fuel::Charge: if (!t.net || !t.knows(ph::Turn::Drive) || f.wet) return deny(t.net ? No::Learn : No::Source); if (c<8) return deny(No::Learn); a.joule=std::min(1.5e6,6e4*pow(2.,c-8)); a.watt=60*up; a.price=net*(by==ph::Form::Current ? 1.4 : 2); a.kgWork=iron*5; return a;
        case Fuel::Beam: if (!t.net || by!=ph::Form::Light) return deny(No::Source); if (c<8 || g.clear<.4) return deny(c<8 ? No::Learn : No::Dull); a.joule=1e30; a.watt=25*up; a.price=net*1.8; a.kgWork=iron*2; return a;
    }
    return a;
}
} // namespace detail

/// All ways of moving along a route, the cheapest first; of each kind the best stuff, load and pace. What cannot be comes last with its reason.
inline std::vector<Carrier> ways(const Then& t, const Frame& f, const Route& r) {
    using namespace detail; const auto& g=t.state.ground; const double weigh=f.wet ? kSunk : 1, G=g.gravityG*kG*weigh, c=t.craft(), life=t.state.art(ph::Art::Life), rho=f.wet ? kWater : g.air, hour=t.hand/kHours, body=75*pow(f.massKg/66,.75); const bool cuts=chisel(t); std::vector<Carrier> out;
    // The ground: how much it gives way. Rain and living mats make it soft, dry land is firm, ice is smooth.
    const double wet=nation::Ground::ramp(200,1400,g.rainMm), soft=std::clamp(.25+.5*wet+.3*g.mats-.3*g.rock,.1,1.), ice=std::clamp(g.ice+nation::Ground::ramp(4,-8,g.homeC)*.7,0.,1.); const bool river=g.rainMm>250, sea=g.sea>.05 && g.warmC>-15;
    const double cheap=pow(t.hand,.5);       // whoever has engines digs with them: a way takes less of his work
    std::array<Aboard,kFuels> force; for (int i=0;i<kFuels;++i) force[std::size_t(i)]=aboard(t,f,Fuel(i));
    const auto least=[&](auto kg) { int b=-1; double w=1e30; for (int i=0;i<kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0) continue; const double k=kg(m,Make(i)); if (k>0 && k*m.price*(1/m.lasts+1/t.patience)<w) { w=k*m.price*(1/m.lasts+1/t.patience); b=i; } } return std::pair{b,w}; };
    for (int bi=0;bi<kBears;++bi) for (int wi=0;wi<kWays;++wi) { const Bear bear=Bear(bi); const Way way=Way(wi);
        const bool dry=way==Way::Open || way==Way::Road, over=way==Way::Open || way==Way::Sea; bool fits=false; switch (bear) { case Bear::Back: fits=dry; break; case Bear::Slide: fits=way==Way::Open || way==Way::Rail; break; case Bear::Roll: fits=dry || way==Way::Rail || way==Way::Tube; break; case Bear::Swim: fits=way==Way::Water || way==Way::Sea; break; case Bear::Lift: case Bear::Wing: fits=way==Way::Air; break; case Bear::Hang: fits=way==Way::Thread; break; case Bear::Cushion: fits=over || way==Way::Road || way==Way::Tube; break; case Bear::Field: fits=way==Way::Coils; break; }
        if (!fits || (f.wet ? way==Way::Water : r.sea ? way!=Way::Sea && way!=Way::Air : way==Way::Sea || (way==Way::Water && !r.river))) continue;      // under water the water is a way to anywhere, and what is hung to float in it needs no other
        No why=No::None; const auto deny=[&](No n) { if (why==No::None || n!=No::Learn) why=n; };
        if (way==Way::Water && !river) deny(No::Source); if (way==Way::Sea && !sea && !f.wet) deny(No::Source); if (f.wet && (bear==Bear::Lift || bear==Bear::Wing || way==Way::Air)) deny(No::Way);
        // What they have to have noticed or be able to make.
        const double level[kBears]{0,0,2,0,8.5,9,4,8,10}; const bool sunHeat=t.knows(ph::Turn::Mirror) || t.knows(ph::Turn::Drop); if (c<level[bi] || (bear==Bear::Roll && !cuts)) deny(No::Learn); if (bear==Bear::Roll && way==Way::Tube && c<7) deny(No::Learn); if (way==Way::Rail && c<6) deny(No::Learn); if (way==Way::Road && c<1.5) deny(No::Learn); if (way==Way::Sea && c<1 && !f.wet) deny(No::Learn);
        const bool gas=t.knows(ph::Turn::Split) || t.knows(ph::Turn::Rot), hotAir=(t.knows(ph::Turn::Burn) && g.lights) || (sunHeat && c>=6); if (bear==Bear::Lift && !gas && !hotAir) deny(No::Learn); if (bear==Bear::Lift && rho<.15) deny(No::Air); if (bear==Bear::Wing && rho<.02) deny(No::Air); if (bear==Bear::Field && (!t.knows(ph::Turn::Drive) || !t.net)) deny(No::Learn); if (bear==Bear::Cushion && !t.knows(ph::Turn::Squeeze)) deny(No::Learn);
        // The way itself, work for a kilometre once; laid out of the cheapest stuff that serves.
        int laid=int(Make::Earth); double wayKm=0, wayYear=0; { const double rubble=.00003/cheap, dig=.8/cheap; std::pair<int,double> q{int(Make::Earth),0}; const auto tight=[](const goods::Stuff& m) { return (m.tight && m.pa>1.5e7 && m.hard>1e8); };
            if (way==Way::Road) { wayKm=(c>=3 ? 9e5 : 2.5e5)*(.6+soft)*rubble; wayYear=r.road ? 0 : wayKm*(1/15.+1/t.patience); }
            if (way==Way::Rail) { q=least([&](const goods::Stuff& m, Make k) { return k==Make::Timber ? 6e4*std::sqrt(g.gravityG)*3 : m.pa>4e7 && m.hard>1e9 && (m.tight || k==Make::Living) && !(k==Make::Glass && c<7) ? 1e5*std::sqrt(g.gravityG)*std::max(m.dense/7800,.25)*std::clamp(3e8/m.pa,.5,4.) : -1.; }); wayKm=6e5*rubble+dig; wayYear=q.second+wayKm*(1/25.+1/t.patience)+.1; }
            if (way==Way::Water && c>=4 && !(g.rainMm>700)) { wayKm=30/cheap; wayYear=wayKm/t.patience; }      // where rivers are thin, banks and locks
            if (way==Way::Thread) { q=least([&](const goods::Stuff& m, Make k) { return m.pa>=3e8 && k!=Make::Living ? 1000*2000*G*8/(m.pa/5)*m.dense*.02 : -1.; }); wayKm=4*std::sqrt(g.gravityG)/cheap; wayYear=q.second+wayKm*(1/20.+1/t.patience); }
            if (way==Way::Tube) { q=least([&](const goods::Stuff& m, Make) { return tight(m) ? 1000*3.14*1.2*std::max(.004,1e5*.6/m.pa)*m.dense : -1.; }); wayKm=r.bore>0 ? r.bore : 6e5*rubble+dig*2; wayYear=q.second+wayKm*(1/25.+1/t.patience); }
            if (way==Way::Coils) { q=least([&](const goods::Stuff&, Make k) { return k==Make::Copper || k==Make::Light || k==Make::Carbon ? (k==Make::Copper ? 6e4 : k==Make::Light ? 3e4 : 9e4)*g.gravityG : -1.; }); wayKm=3e6*rubble+dig*4; wayYear=q.second+wayKm*(1/30.+1/t.patience); }
            if (q.first<0) { deny(No::Absent); q={int(Make::Earth),0}; } laid=q.first; }
        for (int pi=0;pi<kPushes;++pi) for (int fi=0;fi<kFuels;++fi) { const Push push=Push(pi); const Fuel fuel=Fuel(fi); bool ok=false; const bool motor=fuel!=Fuel::Food && fuel!=Fuel::None && fuel!=Fuel::Town;
            switch (push) { case Push::Walk: ok=fuel==Fuel::Food && way!=Way::Tube && way!=Way::Air && way!=Way::Coils && bear!=Bear::Cushion; break; case Push::Beasts: ok=fuel==Fuel::Food && (dry || way==Way::Rail || way==Way::Water || (f.wet && way==Way::Sea)) && bear!=Bear::Cushion; break; case Push::Pull: ok=fuel==Fuel::Town && (way==Way::Rail || way==Way::Thread) && bear!=Bear::Back; break;
                case Push::Turn: ok=motor && (bear==Bear::Roll || bear==Bear::Hang) && way!=Way::Tube; break; case Push::Sail: ok=fuel==Fuel::None && !f.wet && (way==Way::Water || way==Way::Sea || (bear==Bear::Roll && way==Way::Open)); break; case Push::Drift: ok=fuel==Fuel::None && way==Way::Water; break; case Push::Stream: ok=motor && (bear==Bear::Swim || bear==Bear::Lift || bear==Bear::Wing || bear==Bear::Cushion) && way!=Way::Tube; break; case Push::Tube: ok=fuel==Fuel::Town && way==Way::Tube; break; case Push::Coil: ok=fuel==Fuel::Town && way==Way::Coils; break; }
            if (!ok || (fuel==Fuel::Wire && way!=Way::Rail && way!=Way::Road && way!=Way::Thread) || (fuel==Fuel::Beam && way!=Way::Road && way!=Way::Rail && way!=Way::Open && way!=Way::Thread)) continue;
            Carrier best; best.id=1+bi*1000+wi*100+pi*10+fi; best.bear=bear; best.push=push; best.fuel=fuel; best.way=way; best.road=Make(laid); best.wayKm=wayKm; No no=why; const auto& a=force[std::size_t(fi)]; const auto bar=[&](No n) { if (no==No::None || (no==No::Learn && n!=No::Learn)) no=n; };
            if (a.no!=No::None) bar(a.no); if (push==Push::Beasts) { if (g.grow<.08 || f.flies) bar(No::Absent); else if (life<2 || t.living<1) bar(No::Learn); } if (push==Push::Sail && (rho<.1 || (way==Way::Open && soft>.35) || !cuts || c<(way==Way::Open ? 5 : 1.5))) bar(rho<.1 ? No::Air : !cuts || c<1.5 || (way==Way::Open && c<5) ? No::Learn : No::Way); if (push==Push::Walk && f.rooted) bar(No::Weak); if (push==Push::Coil && c<10) bar(No::Learn); if (push==Push::Tube && c<8) bar(No::Learn); if (push==Push::Pull && (c<5 || (c<8 && r.km>20))) bar(No::Learn);
            if (no!=No::None) { best.no=no; out.push_back(best); continue; }
            const double beast=500*std::min(1.3,1/std::sqrt(g.gravityG)), wind=7/std::sqrt(std::max(rho/1.225,.1))*std::min(1.,std::sqrt(rho/1.225)+.2);
            for (double load:{30.,100.,300.,1000.,3000.,1e4,3e4,1e5,1e6}) {
                double most=1e9; switch (bear) { case Bear::Back: most=(push==Push::Beasts ? 110/std::max(g.gravityG,.15) : f.loadKg*f.crew)/weigh; break; case Bear::Slide: most=way==Way::Open ? 4000/g.gravityG/weigh : 3e4; break; case Bear::Roll: most=way==Way::Open ? 2500/g.gravityG/weigh/(.5+soft) : way==Way::Road ? 3e4/g.gravityG : way==Way::Tube ? 2000 : 1e6; break; case Bear::Hang: most=2500/g.gravityG/weigh; break; case Bear::Wing: most=c<10 ? 3000 : 1e5; break; case Bear::Lift: most=1e5; break; case Bear::Swim: most=(!cuts || c<1.5 ? 300 : c<3 ? 1e4 : c<5 ? 1e5 : 1e6)*(way==Way::Water ? .3 : 1); break; case Bear::Cushion: most=way==Way::Open ? 2e4 : 1e5; break; case Bear::Field: most=1e6; break; }
                double M=load; if (load>r.mostKg) continue; if (bear==Bear::Back) M=std::min(load,most); else if (load>most) continue; if (load>300 && r.tons*1000/load<(r.sea ? 4 : r.km<20 || r.folk ? 300 : 40)) continue;
                // The body of it: what bears so much over the ground, out of the stuff that costs least.
                int hull=0; double tare=0, hullYear=0; const double G1=g.gravityG; if (bear!=Bear::Back) {
                    const double pack=bear==Bear::Slide ? .25 : bear==Bear::Roll ? (way==Way::Rail ? .5 : .45) : bear==Bear::Swim ? .5 : bear==Bear::Hang ? .25 : bear==Bear::Wing ? 1.2 : bear==Bear::Lift ? .25 : .5; const double need=M*pack*pow(std::max(G1,.1),.6);
                    const double shape=bear==Bear::Wing || bear==Bear::Lift ? 1 : .55; const auto q=least([&](const goods::Stuff& m, Make k) { if (m.pa<1.9e7 || k==Make::Earth || k==Make::Glass || k==Make::Flint || k==Make::Crystal || k==Make::Copper || (k==Make::Hide && bear!=Bear::Swim) || (k==Make::Film && bear!=Bear::Lift) || (k==Make::Reed && bear!=Bear::Swim)) return -1.; if (bear==Bear::Roll && (m.hard<2.5e7 || k==Make::Reed)) return -1.; if (bear==Bear::Swim && !m.tight && k!=Make::Reed) return -1.; if (k==Make::Living && life<4) return -1.; if ((bear==Bear::Wing || bear==Bear::Lift) && m.pa/m.dense<6e4) return -1.; return need*pow(std::clamp(6.7e4/(m.pa/m.dense),.1,3.),shape)*(k==Make::Reed ? 2 : 1); });
                    if (q.first<0) { bar(No::Weak); continue; } hull=q.first; const auto& m=t.stuff[std::size_t(hull)]; tare=need*pow(std::clamp(6.7e4/(m.pa/m.dense),.1,3.),shape); hullYear=q.second*2.5+(bear==Bear::Roll ? .02 : .008)*pow(.8,c)*std::sqrt(M/300)*(1/8.+1/t.patience); }
                for (double v:{.1,.3,.6,1.,1.4,2.,3.,5.,8.,13.,20.,33.,55.,90.,150.,250.}) {
                    const double top=bear==Bear::Back ? (push==Push::Beasts ? 1.4 : f.walkMps) : push==Push::Walk ? f.walkMps : push==Push::Beasts ? kDraught : way==Way::Open ? (bear==Bear::Cushion ? 30 : c<7 ? 3 : 9) : way==Way::Road ? (c<7 ? 5 : 33) : way==Way::Rail ? (c<7 ? 5 : 25*pow(1.4,c-7)) : way==Way::Thread ? 6 : way==Way::Water ? 6 : way==Way::Sea ? 20 : way==Way::Tube ? (c<9 ? 15 : 200) : way==Way::Coils ? 200 : bear==Bear::Lift ? 40 : 260; if (v>top*1.05 || (v>r.fast && (dry || way==Way::Rail || way==Way::Coils)) || v*v>r.km*1000) break;      // it gathers pace and loses it, a metre a second each second
                    const double all=M+tare; double drag=0; const double front=.5*rho*v*v*.5*pow(all/150,.667)/(all*G);
                    switch (bear) { case Bear::Back: drag=.10+.05*soft; break; case Bear::Slide: drag=(way==Way::Rail ? .15 : .05*ice+(1-ice)*(.3+.15*soft))+front; break; case Bear::Roll: drag=(way==Way::Open ? .035+.16*soft : way==Way::Road ? (c>=7 ? .012 : .03) : way==Way::Tube ? .006 : .0035+(laid==int(Make::Timber) ? .008 : 0))+front*(way==Way::Rail ? .3 : 1); break; case Bear::Swim: drag=f.wet ? .5*rho*v*v*.05*pow(all/rho,.667)/(all*G)+.0002 : .0045*v*v*pow(all/1000,-.33)/g.gravityG+.0002; break;      // on the water it makes waves, in the water it does not
                        case Bear::Lift: { const double kgM3=rho*(gas ? .9 : .22); if (kgM3<.05) { drag=1e9; break; } drag=.5*rho*v*v*.05*pow(all/kgM3,.667)/(all*G); break; } case Bear::Wing: { drag=.42*rho*v*v<100 ? 1e9 : 1/std::min(20.,9+2.5*(c-9)); break; } case Bear::Hang: drag=.015+front; break; case Bear::Cushion: drag=.05+.15*soft/std::max(v,1.)+12/(G*v)+front; break; case Bear::Field: drag=.004+front*.25; break; }
                    if (drag>10 || (bear==Bear::Lift && v<wind*1.6)) continue;      // slower than the wind it goes where the wind goes
                     double W=drag*all*G*v, engine=0, store=0, crew=1, keep=0, price=a.price;
                    if (bear==Bear::Back) { crew=push==Push::Beasts ? .4*1 : f.crew; W=0; }
                    else if (push==Push::Walk) crew=std::max(1.,std::ceil(W/body)); else if (push==Push::Beasts) crew=std::max(.5,W/beast*.25);
                    if (push==Push::Beasts) keep=(bear==Bear::Back ? 1 : std::max(1.,std::ceil(W/beast)))*(kBeastYear+.006*(t.hand-1)); if (push==Push::Walk && crew>400) continue;
                    if (push==Push::Sail) { if (v>wind*(way==Way::Open ? .5 : .55) || (way==Way::Water && v>1.5)) continue; const double cloth=W/(.5*rho*pow(wind-v*.5,2)*v*.6); keep=cloth*.9*std::max(t.of(Make::Thread).price>0 ? t.of(Make::Thread).price : t.of(Make::Reed).price*3,1e-6)*(.5+1/t.patience); if (cloth>pow(all/3,.667)*6) continue; crew=2+std::sqrt(M)/40; }
                    if (push==Push::Drift) { if (bear==Bear::Swim ? v>1.05 : v>wind) continue; crew=bear==Bear::Swim ? 1+M/3e4 : 2; W=0; }
                    if (motor) { const double eff=push==Push::Stream ? (bear==Bear::Wing || bear==Bear::Lift ? .7 : .6) : .9; W/=eff; engine=W*1.6/a.watt; const double range=std::min(r.km,bear==Bear::Wing ? 1500. : r.sea ? 3000. : way==Way::Air ? 300. : 50.)*1000; store=a.joule<1e29 ? W*range/v/a.joule*1.2 : 0; if (engine+store>all*.55) continue; const double grow=1/(1-(engine+store)/all); W*=grow; engine*=grow; store*=grow; crew=std::max(1.,std::sqrt(M/3e4))*(bear==Bear::Lift || bear==Bear::Wing ? 3 : 1); keep+=engine*a.kgWork*(1/12.+1/t.patience)+(fuel==Fuel::Charge ? store*t.of(Make::Iron).price*3*.15 : 0); }
                    if (fuel==Fuel::Town) { crew=c>=8 ? .1 : .5; if (push==Push::Pull) W+=laid>=0 ? all*G*v*.01 : 0; if (push==Push::Tube) W=W*1.5+.5*rho*v*v*v*.02*1.1; }
                    if (c>=10 && bear!=Bear::Back && push!=Push::Walk && push!=Push::Beasts) crew*=pow(.5,c-10);       // it steers itself
                    if (motor || fuel==Fuel::Town) W+=.5*all*v*v*v/(r.km*1000);      // what it gathers is lost where it stops
                    // A year on the way: ten hours a day, half as many again for what needs no rest; to load and unload takes hours of its own.
                    const bool legs=push==Push::Walk || push==Push::Beasts; const double hours=legs ? 2600*kHaul/kDay : push==Push::Sail ? 4500 : 5500, share=way==Way::Water ? 1/1.5 : 1, trip=r.km/(v*3.6*share)+v/3600, idle=bear==Bear::Back ? .1 : .4+pow(M/1000,.55)*1.6/std::sqrt(t.hand), turn=trip*(r.folk && !r.sea ? 1 : push==Push::Drift ? 2.4 : push==Push::Sail && way==Way::Sea ? 1+1/kBeats : 1.6)+idle, trips=std::max(1.,std::min(hours/turn,std::max(r.tons*1000/M,1.)));
                    double cost=(hullYear+keep)/trips+crew*hour*(legs && trip>kHaul ? turn*kDay/kHaul : turn)+(motor || fuel==Fuel::Town ? W*price*trip/8766*(r.folk ? 1 : 1.4) : 0); const double ton=M/1000; cost/=ton; if (r.folk) cost+=1000/f.massKg*hour*.5*(trip+idle*.5+std::max(0.,24*8/std::max(r.tons*1000/M,1.)*.2)); else cost+=trip/8766*.05*t.hand*.02;
                    double lose=way==Way::Sea && !f.wet ? .06*pow(.75,c)*(r.km/1500) : bear==Bear::Wing ? .01*pow(.5,c-9) : bear==Bear::Lift ? .03*pow(.75,c-5) : 0; cost+=lose*(r.folk ? 40*t.hand : .3*t.hand);
                    cost=cost/r.km+wayYear*r.net/std::max(r.tons,1.); if (cost<best.tonKm) { best.tonKm=cost; best.hull=Make(hull); best.loadKg=M; best.tareKg=tare+engine+store; best.mps=v; best.watts=W; best.drag=drag; best.crew=crew; } } }
            best.no=best.tonKm<1e29 ? No::None : no==No::None ? No::Weak : no; out.push_back(best); } }
    std::stable_sort(out.begin(),out.end(),[](const Carrier& a, const Carrier& b) { if ((a.no==No::None)!=(b.no==No::None)) return a.no==No::None; return a.tonKm<b.tonKm; }); return out;
}

struct Moved { double year=0; int route=0; Carrier by; Carrier old; double tons=0; };
/// Year by year what carries on each route. The new has to be a tenth better for a while: nobody throws away what still goes, and least of all a way that is laid.
inline std::vector<Moved> history(const goods::Years& y, const Frame& f, double from=-10000, double to=3000, double step=50) {
    std::vector<Moved> o; std::array<int,kRoutes> now{}, wished{}, wins{}; std::array<Carrier,kRoutes> last{};
    for (double q=from;q<=to;q+=step) { const Then t=y.at(q); const auto all=routes(t); for (int r=0;r<kRoutes;++r) { const auto k=std::size_t(r); const auto w=ways(t,f,all[k]); if (w.empty() || w[0].no!=No::None) continue; double held=1e30; for (const auto& c:w) if (c.id==now[k] && c.no==No::None) held=c.tonKm; if (w[0].id==now[k] || w[0].tonKm>held*(last[k].wayKm>0 ? .8 : .9)) { wins[k]=0; continue; }
            if (w[0].id!=wished[k]) { wished[k]=w[0].id; wins[k]=0; } if (++wins[k]<2 && now[k]) continue; o.push_back({q,r,w[0],last[k],all[k].tons}); now[k]=w[0].id; last[k]=w[0]; wins[k]=0; } }
    return o;
}
} // namespace aiverse::genesis::carriage

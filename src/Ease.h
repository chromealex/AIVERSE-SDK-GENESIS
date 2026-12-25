#pragma once
// GENESIS, what fits a people: its own body and senses against a house, a street, a cabin or a tool. No engine, no files, no chance.
//
//   const auto body=ease::body(traits,rainMm);              // Kindred.h; measures of a grown one, a child, an elder
//   const auto wants=ease::wants(body,light,dayHours);      // once for a people: how high a door, how steep a way, how much light, and up to what they bear it
//   ease::Thing door; door.doorHigh=1.7; door.doorWide=.9;  // whatever is not told stays kUntold and is not judged
//   const auto v=ease::judge(wants,door);                   // v.ease 0 (torment) .. 1 (made for them); v.marks: what of it, has, wants. No memory is asked for
//   ease::why(v.worst())                                    // "проём ниже роста", in ru and en; ease::tell(v,option.why) puts the marks into weigh::Option
//
// Ease only. Warmth, shelter from beasts and food are use, and whoever thinks up the house counts them (Weigh.h); looks are Taste.h.
//
// Where the numbers come from. Shares of the body are measured on the bodies that Hominid.h makes (tests/Ease.cpp holds them to that). What is comfortable is known for
// people of the Earth only: head room, 2 risers and a tread to a step, 1.6 W/kg uphill, 120 lux, a pane of an eighth of the floor, 40 dB. It is carried over by what
// it depends on: lengths by the leg, the arm or the height, climbing by weight and by the power of a body of that mass, seeing by the size of the eye, hearing by that of
// the ear, smell by the muzzle. Marks between "borne" and "wanted", and how much each weighs, are set by hand. Plausible for a game, not science.
#include "DetMath.h"
#include "Kindred.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::ease {

struct Said { const char *ru="", *en=""; };
enum class Kin : std::uint8_t { Furred, Crested, Plumed };       // as creature::hominid::Kin

/// Metres, kilograms. For a grown one unless told otherwise.
struct Body {
    Kin kin=Kin::Furred; double g=1, tall=1.7, crown=1.7, wide=.5, hip=.9, elbow=1, reach=2.1, knee=.5, hand=.18, tail=0, eye=.012, ear=.065, muzzle=0, mass=66, load=20, walk=1.3; int fingers=5, band=12; bool fire=true;
    // crown: with the ears; wide: with both arms; reach: what the raised hand holds; tail: how far it stands out behind; eye: radius; ear: length of what gathers sound; muzzle 0..1; load: kg one carries
    double childTall=1.05, childHip=.5, childWalk=1, elderWalk=1; };

inline double tidy(double v) { return std::floor(v*1000+.5)/1000; }      // to the millimetre: the last digits of pow() differ between machines
/// kin -1: told by weight, rain and warmth, as Bestiary.h does.
inline Body body(const kindred::Traits& t, double rainMm, int kin=-1) {
    Body b; b.kin=kin>=0 ? Kin(kin) : t.gravity<.45 ? Kin::Plumed : rainMm<600 || t.warmC<8 ? Kin::Furred : Kin::Crested; const bool fur=b.kin==Kin::Furred, bird=b.kin==Kin::Plumed; const double H=b.tall=tidy(t.heightM), arm=(fur ? .390 : bird ? .400 : .425)*H, skull=H*(fur ? .178 : bird ? .150 : .142);
    b.g=std::max(t.gravity,.05); b.crown=tidy(H*(fur ? 1.02+.09*(.95+.40*t.longEars) : 1.015)); b.wide=tidy(2*H*(.070+.10*t.girth)); b.hip=tidy(H*(fur ? .440 : bird ? .530 : .490)); b.elbow=tidy(H*(fur ? .571 : bird ? .578 : .560)); b.reach=tidy(b.elbow+1.33*arm); b.knee=tidy(b.hip*.587); b.hand=tidy(arm*(bird ? .28 : .25));
    b.tail=tidy(H*(fur ? .466 : bird ? .143 : .615)); b.eye=skull*(fur ? .106 : bird ? .128 : .112)*t.bigEyes; b.eye=std::floor(b.eye*1e4+.5)/1e4; b.ear=tidy(fur ? skull*(.95+.40*t.longEars) : bird ? skull*.70 : .045); b.muzzle=tidy(t.snout); b.mass=tidy(t.massKg); b.load=tidy(t.loadKg); b.walk=tidy(t.walkMps); b.fingers=std::clamp(t.fingers,3,fur ? 5 : 4); b.band=t.band; b.fire=t.fire;      // the round face of the plumed gathers sound as an owl's does
    b.childTall=tidy(H*.62); b.childHip=tidy(b.hip*.57); b.childWalk=tidy(b.walk*std::sqrt(.57)); b.elderWalk=tidy(b.walk*.75); return b;
}

/// What a mark is about. The words and the units: kWhat.
enum class What : std::uint8_t { DoorHigh, DoorWide, Sill, Ceiling, Corridor, Slope, Riser, Tread, Ladder, Climb, Drop, Floor, Light, Glare, Dark, Quiet, Foul, Smoke, Water, Work, Kin, Street, Seat, Bench, Grip, Reach, Pull, Tool, Wet, Wind, Count };
inline constexpr int kWhats=int(What::Count);
struct About { Said name; const char* unit; Said less, more; double weight; };      // less, more: what is wrong when it has less or more than they want
inline constexpr std::array<About,kWhats> kWhat{{
    {{"высота проёма","height of the door"},"m",{"проём ниже роста, надо нагибаться","the door is lower than they stand, they have to stoop"},{"",""},1.5},
    {{"ширина проёма","width of the door"},"m",{"в проём проходят боком","they go through the door sideways"},{"",""},1.2},
    {{"порог","sill"},"m",{"",""},{"порог выше удобного шага","the sill is higher than an easy step"},.8},
    {{"потолок","ceiling"},"m",{"потолок давит, задевают головой","the ceiling is low, heads touch it"},{"",""},1.2},
    {{"ширина прохода","width of the passage"},"m",{"в проходе не разойтись вдвоём","two cannot pass each other"},{"",""},.8},
    {{"уклон","slope"},"",{"",""},{"подъём слишком крутой","the way up is too steep"},1.2},
    {{"высота ступени","height of a step"},"m",{"ступени слишком мелкие","the steps are too low"},{"ступени слишком высокие, особенно для детей","the steps are too high, above all for children"},1.2},
    {{"глубина ступени","depth of a step"},"m",{"на ступень не встаёт нога","a foot finds no room on the step"},{"",""},.6},
    {{"лазанье","climbing"},"",{"руки слишком слабы для такого веса, чтобы лазать каждый день","their arms are too weak for their weight to climb every day"},{"",""},1.2},
    {{"подъём за раз","height to climb"},"m",{"",""},{"слишком высоко подниматься","too high to climb"},.8},
    {{"край без перил","edge without a rail"},"m",{"",""},{"с края можно упасть и разбиться","one can fall from the edge and be hurt"},1},
    {{"место на жителя","floor for each"},"m2",{"тесно","crowded"},{"",""},1.2},
    {{"проёмы для света к полу","openings to floor"},"",{"темно для их глаз","too dark for their eyes"},{"",""},1},
    {{"слепящий свет","glare"},"",{"",""},{"слишком светло для их глаз","too bright for their eyes"},.4},
    {{"темнота для сна","dark to sleep"},"",{"день длиннее бодрствования, а закрыть свет нечем","the day is longer than they wake, and nothing shuts the light out"},{"",""},.5},
    {{"шум внутри","noise inside"},"dB",{"",""},{"шумно для их слуха","too loud for their ears"},.8},
    {{"до загонов и отбросов","way to pens and waste"},"m",{"слишком близко, пахнет","too near, it smells"},{"",""},.6},
    {{"выход дыма","way out for smoke"},"",{"дыму некуда выйти","smoke has no way out"},{"",""},.8},
    {{"до воды","way to water"},"m",{"",""},{"далеко носить воду","far to carry water"},1},
    {{"до работы","way to work"},"m",{"",""},{"далеко до работы","far to work"},.8},
    {{"до очага и родни","way to hearth and kin"},"m",{"",""},{"детям и старикам далеко до остальных","far from the others for children and elders"},.6},
    {{"ширина улицы","width of the street"},"m",{"на улице не разойтись с ношей","no room to pass with a load"},{"",""},.8},
    {{"высота сиденья","height of the seat"},"m",{"сиденье низкое","the seat is low"},{"сиденье высокое","the seat is high"},.6},
    {{"высота стола","height of the bench"},"m",{"стол низкий, спина согнута","the bench is low, the back bends"},{"стол высокий, плечи подняты","the bench is high, the shoulders rise"},.7},
    {{"толщина рукояти","thickness of the handle"},"m",{"рукоять тонкая для их руки","the handle is thin for their hand"},{"рукоять толстая для их руки","the handle is thick for their hand"},.8},
    {{"высота полки или рычага","height of what they reach for"},"m",{"",""},{"не достать рукой","out of reach"},.5},
    {{"сила на ручке","pull on a handle"},"N",{"",""},{"тяжело открыть","hard to pull"},.6},
    {{"вес инструмента","mass of the tool"},"kg",{"",""},{"инструмент тяжёл для руки","the tool is heavy for the hand"},1},
    {{"доля времени под дождём","time in the rain"},"",{"",""},{"дождь идёт на голову","rain falls on their heads"},2},
    {{"ветер","wind"},"m/s",{"",""},{"дует","it is windy"},1.2}}};

/// want: from here on (or down to here) it is as good as it can be; bear: the least (the most) one puts up with, mark kBorne.
struct Need { double want=0, bear=0; bool near=false; };       // near: neither less nor more is good; bear is then how many times off is borne
inline constexpr double kBorne=.4;
struct Wants { Body body; std::array<Need,kWhats> all{}; double climbs=1, pane=.125; const Need& operator[](What w) const { return all[std::size_t(w)]; } };       // climbs: how easily arms lift the body, against ours; pane: openings to floor that give light enough

/// light: of the star at noon against the Earth's; dayHours: of the planet.
inline Wants wants(const Body& b, double light=1, double dayHours=24) {
    Wants w; w.body=b; const auto set=[&](What k, double want, double bear, bool near=false) { w.all[std::size_t(k)]={tidy(want),tidy(bear),near}; }; const double L=b.tall/1.7, weak=std::pow(66/b.mass,.25), hop=.04/b.g, bob=.045*b.hip;      // hop: a push too strong when they rise; bob: rise of the walk, the same share of the leg at any weight
    set(What::DoorHigh,b.crown+bob+.06*b.tall,.93*b.tall); set(What::DoorWide,1.45*b.wide,1.05*b.wide); set(What::Ceiling,b.crown+bob+.12*b.tall+hop,b.crown); set(What::Corridor,2.2*b.wide,1.15*b.wide); set(What::Street,3.2*b.wide+.5*b.tail,2.2*b.wide);
    // Steps and slopes: by weight, but no higher than a child can lift its foot. A foot slips at the same slope everywhere.
    const double riser=std::min(.19*b.hip*std::min(1/std::sqrt(b.g),1.6),.40*b.childHip), slope=std::min(1.6*weak/(9.80665*b.g*b.walk),.32); set(What::Sill,riser,2.6*riser); set(What::Slope,slope,std::min(2.4*slope,.62)); set(What::Riser,riser,1.7,true); set(What::Tread,std::max(.70*b.hip-2*riser,.09*b.tall),.07*b.tall);
    w.climbs=tidy(std::pow(66/b.mass,1./3)/b.g); set(What::Ladder,1,.45); set(What::Climb,8*weak/b.g,45*weak/b.g); set(What::Drop,.6/b.g,1.6/b.g);
    const double herd=std::clamp((b.band-12)/28.,0.,1.); set(What::Floor,9*L*L*(1-.25*herd)+.6*b.tail*b.tail,1.25*(b.crown+.3*b.tail)*b.wide*1.6);      // they lie, turn round with the tail, keep to themselves; who lives in large bands stands closer
    w.pane=std::clamp(.125*(.012/b.eye)/std::max(light,.05),.02,.6); set(What::Light,w.pane,w.pane*.35); set(What::Glare,8*w.pane,24*w.pane); set(What::Dark,dayHours>28 ? 1 : 0,dayHours>28 ? .2 : 0);
    const double quiet=40-10*std::log10(b.ear/.065); set(What::Quiet,quiet,quiet+15); set(What::Foul,50*(1+1.5*b.muzzle),12*(1+1.5*b.muzzle)); set(What::Smoke,1,.5);
    // Water by the day: what one needs grows with the body, what one carries too, and with how little it weighs.
    const double trips=20*std::pow(b.mass/66,.75)/std::max(b.load,1.); set(What::Water,b.walk*300*std::min(1/std::max(trips,.1),2.5),b.walk*1500*std::min(1/std::max(trips,.1),2.5)); set(What::Work,b.walk*720,b.walk*2700); set(What::Kin,std::min(b.childWalk,b.elderWalk)*180,std::min(b.childWalk,b.elderWalk)*900);
    set(What::Seat,b.knee,1.35,true); set(What::Bench,b.elbow-.04*b.tall,1.25,true); set(What::Grip,.20*b.hand,1.6,true); set(What::Reach,.93*b.reach,b.reach*1.05); const double arm=std::pow(b.mass/66,.67)*b.fingers/5.; set(What::Pull,25*arm,75*arm); set(What::Tool,.8*arm/std::sqrt(b.g),2.4*arm/std::sqrt(b.g)); set(What::Wet,0,.08); set(What::Wind,2.5,8); return w;
}

inline constexpr double kUntold=-1;
enum class Way : std::uint8_t { Level, Ramp, Steps, Ladder, Pole };
/// A house, a street, a cabin or a tool: tell what you know of it.
struct Thing {
    double doorHigh=kUntold, doorWide=kUntold; bool doorRound=false;        // doorRound: a round hole, doorHigh across; doorWide is then what the circle leaves
    double sill=kUntold, ceiling=kUntold, corridor=kUntold;                 // sill: a step at the door that no way leads up to
    Way way=Way::Level; double slope=kUntold, riser=kUntold, tread=kUntold, climb=kUntold; bool lift=false;       // slope: metres up in a metre; climb: metres up to where they live or work
    double drop=kUntold, rail=0;                                            // the deepest edge they pass, and the rail on it
    double floorEach=kUntold, panes=kUntold; int shutters=-1;               // m2 for each; openings to floor; 1: they can be closed, -1: not told
    double noiseDb=kUntold, wallKg=kUntold;                                 // before the wall; kg in a m2 of it. Below the ground: thousands
    double foul=kUntold, water=kUntold, work=kUntold, kin=kUntold; int smoke=-1;      // metres to pens and waste, to water, to work, to the hearth; smoke 1: it has a way out
    double street=kUntold;                                                  // width
    double seat=kUntold, bench=kUntold, grip=kUntold, reach=kUntold, pull=kUntold, tool=kUntold;      // heights; thickness of a handle; N; kg
    double wet=kUntold, wind=kUntold;                                       // share of the time rain falls on them; m/s where they sit
};
/// Nothing built: they live under the sky.
inline Thing sky(double rainMm, double windMps) { Thing t; t.wet=std::max(rainMm,0.)/1.2/8766; t.wind=std::max(windMps,0.); t.panes=1; t.shutters=0; t.noiseDb=35+windMps; t.wallKg=0; return t; }

struct Mark { What what=What::Count; double mark=1, has=0, wants=0; bool more=false; };       // more: it has too much of it, not too little
struct Verdict { double ease=0; int count=0; std::array<Mark,kWhats> marks{};
    const Mark* begin() const { return marks.data(); } const Mark* end() const { return marks.data()+count; }
    /// What spoils it most: a low mark on something that weighs little is not the worst.
    const Mark& worst() const { int w=0; double most=-1; for (int i=0;i<count;++i) if (const double q=(1/std::max(marks[std::size_t(i)].mark,.04)-1)*kWhat[std::size_t(marks[std::size_t(i)].what)].weight;q>most) { most=q; w=i; } return marks[std::size_t(w)]; }
};

namespace detail {
/// 1 at want and past it, kBorne at bear, 0 as far beyond bear again.
inline double enough(double has, const Need& n) { if (has>=n.want) return 1; const double wide=std::max(n.want-n.bear,1e-9), k=(has-n.bear)/wide; return k>=0 ? kBorne+(1-kBorne)*k : std::max(0.,kBorne*(1+k)); }
inline double little(double has, const Need& n) { return enough(-has,{-n.want,-n.bear}); }
inline double close(double has, const Need& n) { const double k=dmath::log(std::max(has,1e-6)/std::max(n.want,1e-6))/dmath::log(n.bear); return std::max(0.,1-(1-kBorne)*std::max(0.,(k<0 ? -k : k)-.15)/.85); }
/// How wide a round hole is at the shoulders of one who walks through it, bent as far as the hole asks.
inline double chord(double across, double tall) { const double r=across/2, z=.80*std::min(tall,.93*across)-r; return 2*std::sqrt(std::max(r*r-z*z,0.)); }
}
/// The parts are put together so that a good ceiling does not make up for a door one cannot pass: the mean of 1/mark, by weight.
inline Verdict judge(const Wants& w, const Thing& t) {
    Verdict v; double sum=0, all=0; const auto put=[&](What k, double mark, double has, bool more) { const double weight=kWhat[std::size_t(k)].weight; v.marks[std::size_t(v.count++)]={k,mark,has,w[k].want,more}; sum+=weight; all+=weight/std::max(mark,.04); };
    const auto least=[&](What k, double has) { if (has>=0) put(k,detail::enough(has,w[k]),has,false); }; const auto most=[&](What k, double has) { if (has>=0) put(k,detail::little(has,w[k]),has,true); }; const auto near=[&](What k, double has) { if (has>=0) put(k,detail::close(has,w[k]),has,has>w[k].want); };
    least(What::DoorHigh,t.doorHigh); { double wide=t.doorWide; if (t.doorRound && t.doorHigh>0) { const double c=detail::chord(t.doorHigh,w.body.tall); wide=wide>=0 ? std::min(wide,c) : c; } least(What::DoorWide,wide); }
    most(What::Sill,t.sill); least(What::Ceiling,t.ceiling); least(What::Corridor,t.corridor);
    if (t.way==Way::Ramp) { most(What::Slope,t.slope); } if (t.way==Way::Steps) { near(What::Riser,t.riser); least(What::Tread,t.tread); }
    if (t.way==Way::Ladder || t.way==Way::Pole) { const double from=t.way==Way::Ladder ? .5 : 1.2, k=std::clamp((w.climbs-from)/1.6,0.,1.); put(What::Ladder,k,w.climbs,false); v.marks[std::size_t(v.count-1)].wants=from+1.6; }
    if (!t.lift) { most(What::Climb,t.climb); } if (t.drop>=0) { const double open=detail::little(t.drop,w[What::Drop]), held=std::clamp(t.rail/(.60*w.body.tall),0.,1.); put(What::Drop,open+(1-open)*held,t.drop,true); }
    least(What::Floor,t.floorEach); if (t.panes>=0) { least(What::Light,t.panes); if (t.shutters<1) { most(What::Glare,t.panes); } } if (t.shutters>=0 && w[What::Dark].want>0) least(What::Dark,double(t.shutters));
    if (t.noiseDb>=0) { double in=t.noiseDb; if (t.wallKg>=0) { const double loss=t.wallKg>0 ? std::max(20*dmath::log(t.wallKg*500)/dmath::log(10.)-47,0.) : 0, open=t.panes>=0 ? std::min(t.panes*.3,1.) : 0, through=std::min(open+dmath::exp(-loss/10*dmath::log(10.)),1.); in+=10*dmath::log(std::max(through,1e-9))/dmath::log(10.); } most(What::Quiet,std::max(in,0.)); }      // panes*.3: of the wall round a room, open to the street
    least(What::Foul,t.foul); if (t.smoke>=0 && w.body.fire) least(What::Smoke,double(t.smoke)); most(What::Water,t.water); most(What::Work,t.work); most(What::Kin,t.kin); least(What::Street,t.street);
    near(What::Seat,t.seat); near(What::Bench,t.bench); near(What::Grip,t.grip); most(What::Reach,t.reach); most(What::Pull,t.pull); most(What::Tool,t.tool); most(What::Wet,t.wet); most(What::Wind,t.wind);
    v.ease=v.count ? sum/all : 0; return v;
}

/// What is wrong, in words; the name of it when nothing is.
inline Said why(const Mark& m) { const auto& a=kWhat[std::size_t(m.what)]; return m.mark>.97 ? a.name : m.more ? a.more : a.less; }
/// Into weigh::Option::why (name, value, unit), all marks or the worst ones below `under`.
template<class List> void tell(const Verdict& v, List& to, double under=2) { for (const auto& m:v) if (m.mark<under) { const Said s=why(m); to.push_back({{s.ru,s.en},m.has,kWhat[std::size_t(m.what)].unit}); } }
} // namespace aiverse::genesis::ease

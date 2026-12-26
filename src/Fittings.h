#pragma once
// GENESIS, the small parts of whatever a people makes and why each is as large as it is: how sheets are joined, how far apart ribs stand, how a wheel is sprung, how large a drive is and how much of it has to
// lie in the air to stay cool, how a body sits, holds on and climbs in, how far a lamp has to reach. It does not know whether the thing goes, flies or stands. docs/fittings.md
//
//   const auto j=trim::joint(then, goods::Make::Iron, .001, 4000);      // j.how, j.acrossM, j.pitchM, j.lapM: sheets a millimetre thick, 4 kN for every metre of the seam
//   const auto s=trim::seat(trim::bodyOf(frame), gravity);               // s.high, s.wide, s.deep, s.back, s.lean
//
// Rough: static loads with a safety of three, one stuff for all fasteners of a thing.
#include "Under.h"
#include <vector>

namespace aiverse::genesis::trim {
using goods::Make; using goods::Then; inline constexpr double kPi=3.14159265358979323846, kSafe=3;
/// Of whoever rides or works: how tall, how heavy, how far they reach, how thick what they close their hand round.
struct Body { double tallM=1.75, kg=70, reachM=.7, gripM=.017; };
inline Body bodyOf(const goods::Frame& f) { Body b; b.tallM=f.heightM; b.kg=f.massKg; b.reachM=f.arm; b.gripM=std::clamp(f.arm*(f.hold==goods::Hold::Coil ? .018 : f.hold==goods::Hold::Pincer ? .012 : .024),.004,.05); return b; }

enum class Join : std::uint8_t { Rivet, Peg, Stitch, Weld, Bond, Grown }; inline constexpr std::array<nation::Said,6> kJoinSaid{{{"заклёпки","rivets"},{"нагели","pegs"},{"шов ниткой","stitches"},{"сварено внахлёст","welded"},{"склеено внахлёст","glued"},{"выращено одним куском","grown in one piece"}}};
/// acrossM: of a rivet, a peg, a stitch; lapM: how far one sheet lies over the other; rows: of them.
struct Joint { Join how=Join::Rivet; double acrossM=.004, pitchM=.03, lapM=.02; int rows=1; };
// GIVEN(trim-glue): glue and a weld of film bear six and thirty hundredths of what the sheet bears.
inline constexpr double kGlue=.06, kWeld=.3;
/// Two sheets that pull at each other with so many N for a metre: a rivet is as thick that the hole does not tear before it is shorn, and as near to the next that the sheet does not gape.
inline Joint joint(const Then& t, Make sheet, double thickM, double pullN) {
    const auto& m=t.of(sheet); Joint j; const double pa=std::max(m.pa,1e6)/kSafe; switch (sheet) {
        case Make::Living: j.how=Join::Grown; j.lapM=0; return j;
        case Make::Film: j.how=Join::Weld; j.lapM=std::max(pullN/(pa*kWeld*.5),12*thickM); return j;
        case Make::Carbon: case Make::Glass: case Make::Crystal: j.how=Join::Bond; j.lapM=std::max(pullN/(pa*kGlue*.1),14*thickM); return j;
        case Make::Hide: case Make::Thread: case Make::Reed: { j.how=Join::Stitch; const auto& c=t.of(t.of(Make::Thread).price>0 ? Make::Thread : Make::Hide); j.acrossM=std::max(.0012,thickM*.7); j.pitchM=std::clamp(kPi/4*j.acrossM*j.acrossM*2*c.pa/kSafe/std::max(pullN,1.),3*j.acrossM,12*j.acrossM); j.lapM=6*j.acrossM; return j; }
        default: j.how=sheet==Make::Timber ? Join::Peg : Join::Rivet; }
    j.acrossM=std::clamp(sheet==Make::Timber ? thickM*.45 : 3.2*thickM,.0024,.03); const double each=std::min(kPi/4*j.acrossM*j.acrossM*.6,j.acrossM*thickM*1.6)*pa; const double most=std::min(24*thickM+4*j.acrossM,.16); j.pitchM=each/std::max(pullN,1.); if (j.pitchM<3*j.acrossM) { j.rows=std::min(3,int(std::ceil(3*j.acrossM/j.pitchM))); j.pitchM=3*j.acrossM; } j.pitchM=std::min(j.pitchM,most); j.lapM=(1+2*j.rows)*j.acrossM; return j;
}

/// How far apart hoops may stand under a skin that the wind presses with so many Pa: it may hollow by a twenty-fifth of the way between them.
inline double hoops(const Then& t, Make skin, double thickM, double pressPa) { return std::clamp(t.of(skin).pa/kSafe*thickM/(3.1*std::max(pressPa,1.)),.12,3.); }
/// The largest sheet they lay by hand: two of them carry it, and no farther across than twice their reach.
struct Sheet { double longM=1, wideM=1; }; inline Sheet sheet(const Then& t, Make m, double thickM, const Body& b) { const double wide=2*b.reachM, area=std::max(.02,b.kg*.4/(t.of(m).dense*thickM)); return {std::clamp(area/wide,wide*.5,wide*3),std::min(wide,std::sqrt(area))}; }

/// A spring between a wheel or a sole and what it bears: a coil of what is hard, a bow of what bends. travel: m; wireM: how thick; turns or leaves.
struct Spring { bool coil=true; int make=0, turns=5; double travelM=.05, wireM=.01, acrossM=.08, longM=.2, N=0; };
// GIVEN(trim-shake): whoever rides bears a tenth of their weight more or less, goods the half; iron that is quenched and drawn for it bears three times what it bears else.
inline Spring spring(const Then& t, double newton, double mps, double roughM, double gravity, bool rides, double roomM, int coils=-1) {      // coils: 1, 0: that kind is asked for (Rig.h)
    Spring s; s.N=newton; const auto& iron=t.of(Make::Iron); const bool hard=iron.price>0; s.make=hard ? int(Make::Iron) : cabin::stiffest(t,0); s.coil=coils<0 ? hard : coils>0; const double bears=(rides ? .1 : .5)*gravity, w=std::sqrt(bears/std::max(roughM*2,1e-4)); s.travelM=std::clamp(gravity/(w*w)*.5+3*roughM,.004,roomM); (void)mps; const double pa=t.stuff[std::size_t(std::max(s.make,0))].pa/kSafe;
    if (s.coil) { s.wireM=std::sqrt(8*newton*2*6/(kPi*pa*3*.6)); s.acrossM=6*s.wireM; const double k=newton*2/s.travelM; s.turns=std::clamp(int(8e10*s.wireM/(8*216*k)+.5),3,12); s.longM=s.turns*s.wireM*1.15+s.travelM*1.2; } else { s.longM=std::min(roomM*8,1.2); s.wireM=std::sqrt(6*newton*2*s.longM/4/(pa*.06)); s.wireM=std::min(s.wireM,s.longM*.12); s.acrossM=.06; s.turns=std::clamp(int(s.wireM/.012)+1,1,7); s.wireM/=s.turns; }
    return s;
}

/// What turns: a drum with fins round it. The turning force asks for its size, the heat it loses for its fins.
struct Drive { double acrossM=.1, longM=.1, finM=0, finThickM=.002, coolM2=0, lossW=0; int fins=0, make=0; };
// GIVEN(trim-pull): a magnet field pulls 25 kN at a m2 of the drum it turns; seven hundredths of the power stay in it as heat; it may be 60 K warmer than the air.
inline constexpr double kPull=25e3, kLoses=.07, kWarmer=60;
inline Drive drive(const Then& t, double watts, double turnsS, double airKgM3, double airMps) {
    Drive d; const double torque=watts/(2*kPi*std::max(turnsS,.1)), flat=.6; d.acrossM=std::cbrt(torque*2/(kPi*kPull*flat)); d.longM=flat*d.acrossM; d.lossW=watts*kLoses; const double h=5+7.5*std::pow(std::max(airMps*airKgM3/1.2,.5),.7); d.coolM2=d.lossW/(h*kWarmer); const double own=kPi*d.acrossM*d.longM+kPi/4*d.acrossM*d.acrossM; d.make=int(t.of(Make::Light).price>0 ? Make::Light : t.of(Make::Copper).price>0 ? Make::Copper : Make::Iron);
    if (d.coolM2>own) { d.finThickM=std::max(.0015,.012*d.acrossM); d.fins=std::clamp(int(kPi*d.acrossM/(d.finThickM*3.2)),8,64); d.finM=std::min((d.coolM2-own)/(2*d.fins*d.longM),.35*d.acrossM); } return d;
}

/// A round lamp that lets one see as far as it takes to stop. lumens it sends, how wide it has to be so as not to blind itself with heat.
struct Lamp { double reachM=0, candela=0, acrossM=0, watts=0; };
// GIVEN(trim-lamp): a lux on the ground is enough to see what lies there; a cold light gives 100 lumens a watt, one that glows 15; a m2 of lamp gives off 20 kW.
inline Lamp lamp(const Then& t, double mps, double brakes, double react, double need=1) { Lamp l; l.reachM=mps*mps/(2*std::max(brakes,.3))+mps*react+4; l.candela=l.reachM*l.reachM*need; const double wide=std::min(.35,8/l.reachM), flux=l.candela*kPi*wide*wide; l.watts=flux/(t.craft()>=8 ? 100. : 15.)*2; l.acrossM=std::clamp(2*std::sqrt(l.watts/2e4/kPi)+.012,.02,.3); return l; }

/// A seat: as broad and deep that nothing presses harder than flesh bears for hours, the feet on the floor.
struct Seat { double high=.42, wide=.4, deep=.4, back=.55, lean=.25, tubeM=.012, stepM=.2; }; 
// GIVEN(trim-flesh): flesh bears 4 kPa for hours.
inline Seat seat(const Then& t, const Body& b, double gravity, int frame, double roomM=1e9) { Seat s; const double area=b.kg*gravity*.75/4000; s.wide=std::min(std::max(.23*b.tallM,std::sqrt(area)),roomM); s.deep=std::max(.25*b.tallM,area/s.wide); s.high=.24*b.tallM; s.back=.36*b.tallM; s.stepM=.12*b.tallM; const double M=b.kg*gravity*3*s.wide/8; s.tubeM=std::max(.006,std::cbrt(4*M*10/(kPi*4*t.stuff[std::size_t(std::max(frame,0))].pa/kSafe))); return s; }

/// Hinges of a leaf that the wind catches: as many as keep it from twisting, a pin that is not shorn.
struct Hinge { int many=2; double pinM=.006, longM=.05; };
inline Hinge hinge(const Then& t, int make, double kg, double wideM, double highM, double gravity, double gustPa) { Hinge h; h.many=highM>1.6 ? 3 : 2; const double pull=kg*gravity*wideM/(2*highM*.7)+gustPa*wideM*highM/h.many; h.pinM=std::max(.004,std::sqrt(4*pull*2/(kPi*.6*t.stuff[std::size_t(std::max(make,0))].pa/kSafe))); h.longM=8*h.pinM; return h; }
/// The pin or the bearing of an axle: a film of grease bears 5 MPa.
inline double bearing(double newton, double axleM) { return std::max(newton/(5e6*2*std::max(axleM,.004)),axleM*1.2); }
/// How far a wheel throws up what lies on the ground, and whether that reaches whoever is behind it.
inline double splash(double mps, double radiusM, double gravity) { return mps*mps/(2*gravity)*.25+radiusM; }
/// A wire for so much power: half its thickness with the skin round it. GIVEN(trim-volts): 600 V, six ampere for a mm2.
inline double cable(double watts) { return std::sqrt(watts/600/6e6/kPi)+.0015; }
/// Open slits for the air of whoever rides, m2: ten litres a second for each at 2 m/s, and what the star brings in through a clear skin, let warm the air by 8 K. GIVEN(trim-air).
inline double vent(int riders, double clearM2, double starWm2, double airKgM3, double mps) { return riders*.01/2+clearM2*starWm2*.35/(airKgM3*1000*8*std::max(mps*.3,1.)); }

/// A thing told as bare bodies, and what has to sit on them for it to be made, to run and to be mended. at: middle; along: which way its length points; size: length, breadth, height, or length and thickness of what is round.
struct Piece { enum class Kind : std::uint8_t { Box, Rod, Shaft, Wheel, Sheet } kind=Kind::Box; std::array<double,3> at{}, along{1,0,0}, size{1,1,1}; int make=0; double newton=0, watts=0, turnsS=0, thickM=.002; };      // newton: what pulls at its seams or bears on it; watts: heat it has to lose; thickM: of its wall or of the sheet
/// What sits there. on: number of the piece; at: along its length, breadth and height from its middle, metres; size: what is said with each.
struct Fitted { enum class What : std::uint8_t { Seam, Rib, Bolt, Bearing, Fin, Hatch, Guard, count } what=What::Seam; int on=0; std::array<double,3> at{}, size{}; Joint joint; int many=1; };
//   Seam: across the length, size[0]: how long it runs, joint: how it is held.   Rib: size[0] long, size[1] thick.   Bolt: many of them in a ring or a row, size[0]: a bolt across, size[1]: the ring across.
//   Bearing: size[0]: hole, size[1]: long, size[2]: across.   Fin: many, size[0]: long, size[1]: deep, size[2]: thick.   Hatch: size[0], size[1]: wide, high.   Guard: size[0]: long, size[1]: across, size[2]: how far apart its bars may stand
// GIVEN(trim-guard): what turns faster than one can draw back a hand has a guard within reach, its bars closer than two fingers; a hatch lets both arms in.
inline std::vector<Fitted> fitted(const Then& t, const Body& b, const std::vector<Piece>& pieces, double airKgM3, double airMps=.5) {
    using K=Piece::Kind; using W=Fitted::What; std::vector<Fitted> o; for (int n=0;n<int(pieces.size());++n) { const auto& p=pieces[std::size_t(n)]; const auto make=Make(std::clamp(p.make,0,goods::kMakes-1)); const double L=p.size[0], B=p.size[1], H=p.size[2], pa=std::max(t.of(make).pa,1e6)/kSafe;
        const auto bolts=[&](double newton, double ring) { Fitted f; f.what=W::Bolt; f.on=n; f.many=std::clamp(int(std::ceil(ring*kPi/.12/2))*2,4,24); f.size={std::clamp(std::sqrt(4*newton/f.many/(kPi*.75*.6*pa)),.004,.06),ring,0}; return f; };
        if (p.kind==K::Sheet || p.kind==K::Box) { const auto s=sheet(t,make,p.thickM,b); const double round=p.kind==K::Sheet ? B : 2*(B+H); const int cuts=int(std::ceil(L/s.longM)); for (int i=1;i<cuts;++i) { Fitted f; f.on=n; f.at={L*(double(i)/cuts-.5),0,0}; f.size={round,0,0}; f.joint=joint(t,make,p.thickM,p.newton/std::max(round,.01)); o.push_back(f); }
            const double press=p.newton/std::max(L*B,.01), far=hoops(t,make,p.thickM,press); const int ribs=std::min(64,int(L/far)); for (int i=1;i<=ribs;++i) { Fitted f; f.what=W::Rib; f.on=n; f.at={L*(double(i)/(ribs+1)-.5),0,0}; f.size={B,std::max(p.thickM*2,std::cbrt(6*press*L/(ribs+1)*B*B/8/pa*.25)),0}; o.push_back(f); } }
        if (p.kind==K::Box) { if (p.watts>0) { const double cool=p.watts/((5+7.5*std::pow(std::max(airMps*airKgM3/1.2,.5),.7))*kWarmer), own=2*(L*B+L*H+B*H)-L*B; if (cool>own) { Fitted f; f.what=W::Fin; f.on=n; f.at={0,0,H/2}; f.size[2]=std::max(.0015,.004*B); f.many=std::clamp(int(B/(f.size[2]*4)),4,80); f.size[0]=L; f.size[1]=std::min((cool-own)/(2*f.many*L),.5*H); o.push_back(f); } }
            // One comes at what is inside, unless the whole box can be lifted off.
            if (L*B*H>std::pow(.35*b.reachM,3)) { Fitted f; f.what=W::Hatch; f.on=n; f.at={0,B/2,0}; f.size={std::min(.8*L,.75*b.reachM),std::min(.8*H,.55*b.reachM),0}; o.push_back(f); } }
        if (p.kind==K::Shaft) { const double d=B; for (int e:{-1,1}) { Fitted f; f.what=W::Bearing; f.on=n; f.size={d,bearing(p.newton/2,d/2),1.9*d+.01}; f.at={e*(L-f.size[1])/2,0,0}; o.push_back(f); } if (p.turnsS*kPi*d>.5) { Fitted f; f.what=W::Guard; f.on=n; f.size={L,d+4*b.gripM,b.gripM}; o.push_back(f); } }
        if (p.kind==K::Wheel) { auto f=bolts(p.newton,std::max(.25*B,.03)); f.at={L/2,0,0}; o.push_back(f); if (p.turnsS*kPi*B>.5) { Fitted g; g.what=W::Guard; g.on=n; g.size={L+4*b.gripM,B+4*b.gripM,b.gripM}; o.push_back(g); } }
        if (p.kind==K::Rod) for (int e:{-1,1}) { auto f=bolts(p.newton,2.2*B); f.at={e*L/2,0,0}; o.push_back(f); } }
    return o;
}
} // namespace aiverse::genesis::trim

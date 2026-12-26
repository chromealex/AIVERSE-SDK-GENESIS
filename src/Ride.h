#pragma once
// GENESIS, what a people rides in its towns. There is no list of cars, trains or flying machines. A ride is something that keeps a load up (Hold), a hull round so many seats, a pace, and
// a use of it: from door to door for whoever calls it, for all who want the same way at the same time, or along a line with stops. Everything else is a number that is sought:
// seats, pace, blades and how wide they are, wings, wheels, gas. What it weighs, burns, takes of the ground and costs follows from weight, drag, strength and hours.
//
//   ride::Place p;  p.airDense=...;  p.perM2=...;                 or  ride::placeOf(then,frame,town) of RideOf.h
//   const auto t=ride::town(p,seed);      // t.bands: for every distance the best of each kind and how many choose it;  t.low, t.high: what of it is in the air in the thickest hour, between the towers and over them
//   ride::told(t.bands[3].best[0],true)
//
// How far they go is not told either: the nearer places are fewer, the farther ones cost more time, so a quicker ride makes longer ways. Nobody is made to fly: where legs, wheels or a
// line below the ground save more hours, the sky stays empty. A body that flies or swims by itself does so for nothing.
//
// Rough: weights of machines are good to a third; no weather but wind, no fear, no law. Estimates are marked GIVEN and stand in docs/given.md. No engine, no pictures, no files, no chance but the seed.
#include "DetMath.h"
#include "Nation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::ride {
using nation::Said;
inline constexpr double kPi=3.14159265358979323846;
/// What keeps the load up: their own body; the ground under wheels; air thrown down; the same to rise, then wings; a bladder lighter than the air, or, in water, the water itself.
enum class Hold : std::uint8_t { Body, Wheel, Blow, Wing, Float }; inline constexpr int kHolds=5;
/// Where it goes: on the ground among others who cross, in a tube below it, or through the open air or water.
enum class Way : std::uint8_t { Ground, Tube, Open }; inline constexpr int kWays=3;
/// Who shares it: whoever calls it, all who go the same way at the same time, whoever stands along a line.
enum class Use : std::uint8_t { Own, Same, Line }; inline constexpr int kUses=3;

struct Place {
    double gravity=9.81, airDense=1.225, sound=340, wind=8;       // of what they move in; wind: m/s of an ordinary windy day
    bool wet=false;                                               // they live in water: airDense is that of water
    double kg=70, tallM=1.75, walkMps=1.3, flyMps=0, swimMps=0;   // a body; flyMps, swimMps: 0 if it cannot
    double perM2=.12, trips=4, highM=45, liftMps=6, deckM=15;     // people over a m2 of ground, ways a day, how high they live, their lifts, metres to the next deck
    double gapM=50;                                               // metres of open air between two walls, where they come down
    double towersM=0, openShare=1;                                // the highest that stands in the way of whoever flies, 0: nothing but the houses; share of the ground over which one can pass between
    double farKm=60;                                              // the town ends there
    double mjHours=.002, rate=.07;                                // hours of work a megajoule costs; share of what a thing cost that counts every year
    double landHours=6, deckHours=1.2, tubeHours=40;              // a year: a m2 of ground, a m2 of deck, a metre of tube three metres wide
    double floorHours=5, roomM2=40;                               // what a m2 of floor is worth a year, and how much one has
    double pa=4e8, dense=2700, least=.0012, kgHours=2.5;          // what hulls are made of: Pa, kg/m3, the thinnest sheet, hours for a kilogram of a thing that moves
    double storeJ=1.2e6, engineW=1500, yields=.85;                // joules in a kilogram of store, watts from a kilogram of what turns; 0: they have none
    double hears=1, loudest=65;                                   // what they hear against a man, 0: nothing; dB that may be about their streets: bearable()
    double react=.5, bears=2;                                     // seconds until one answers what the one before does; m/s2 that riders like
    bool wheels=true, tubes=true, blades=true, wings=true, gas=true, steers=true;      // what they can make at all; steers: nobody has to drive
};

/// One worked out. Metres, kilograms, watts. A hull is `abreast` seats wide and as long as its rows and its nose and tail.
struct Ride {
    Hold hold=Hold::Body; Way way=Way::Open; Use use=Use::Own; bool can=false; int seats=1, abreast=1; double full=1;      // full: riders in it, on the whole
    double mps=1, longM=0, wideM=0, highM=0, nose=1.5;            // the hull; nose: length of its nose and tail in its own widths
    int blades=0, across=2; double bladeM=0, armM=0; bool ring=false;       // how many rounds of blades, so many of them in a line across it, how wide one is, how far aside the middle of the outermost stands; ring: a hoop round each
    double spanM=0, chordM=0, wheelM=0, gasM3=0;
    double kg=0, storeKg=0, watts=0, hoverW=0, tipMps=0, noiseW=0, berthM=0, headM=0, standS=0, turnS=0;      // standS: how long it keeps its place taken where it stops; kg: with its riders; watts: on its way; berthM: the place it needs to stand; headM: from nose to nose; turnS: from one load to the next
    double hours=1e9, ridesS=0, waits=0, walks=0, energy=0, keeps=0, takes=0;                   // hours one way costs one of them: all, and out of what
    double lineM=0;                                               // of a line: metres between two of them, and between two stops
    double gatherM=0;                                             // of one shared by who goes the same way: from how far round they come to it
    bool over=false;                                              // flies over the towers, not between them
};
/// For ways of about so many metres: the best of each kind, best first, and what share of them takes each.
struct Band { double metres=0, share=0, hours=0; std::vector<Ride> best; std::vector<double> takes; };
/// What is in the air over a km2 in the thickest hour, in how many heights, how far apart, from how many metres up.
struct Sky { double aloft=0, layers=0, layerM=0, fromM=0; };
struct Town { std::vector<Band> bands; double meanM=0, hours=0; Sky low, high; double ground=0, noiseDb=0; };      // meanM: of a way; hours: a day under way; low, high: between the towers and over them; ground: share of the ground under lanes

// GIVEN(ride-share): what one place more among many is worth to them, hours. It is set so that a town of the Earth is about an hour a day under way, as towns there are, whatever they ride.
inline constexpr double kUnlike=.12;
// GIVEN(ride-few): what fewer than one in twenty-five would take is not built at all, and only what three times as many take is there wherever it is wanted.
inline constexpr double kFew=.04;
// GIVEN(ride-peak): a tenth of the day's ways falls in one hour.
inline constexpr double kPeak=.1;
// GIVEN(ride-cross): on the ground lanes cross every hundred and fifty metres, and at every other crossing one waits as long as it takes three to go by.
inline constexpr double kCrossM=150;
// GIVEN(ride-voice): a man's quiet talk is 60 dB a metre from his mouth, and it is still understood when what is round it is 5 dB louder; to come out of the voice and the ear, src/Voice.h.
inline constexpr double kTalk=60, kDrowns=5;
/// How loud their streets may be, dB over a millionth of a millionth of a watt a m2: until two who stand as near as they are tall for each other no longer hear one another. A voice has the force of the
/// body and of the air it stirs. Who hears half of what a man hears minds a sound half as much; who hears nothing minds none, only what hurts a body is left.
inline double bearable(double kg, double tallM, double airDense, double sound, double hears) {
    const auto dB=[](double x) { return 10*dmath::log(std::max(x,1e-9))/2.302585093; }; return std::clamp(kTalk+kDrowns+.75*dB(kg/70)-2*dB(tallM/1.75)+dB(airDense*sound/416.5)-dB(std::max(hears,1e-6)),20.,120.);
}
// GIVEN(ride-lanes): of a height in the air a quarter is filled at the most, for they come in and leave; all in one height go nearly the same way. A lane on wheels is half full, or nobody could join it.
inline constexpr double kFilled=.25, kMerged=.5;
// GIVEN(ride-between): who goes between the towers goes a quarter farther than the straight way, as on the ground.
inline constexpr double kBetween=1.27;

namespace detail {
inline double pow(double a, double b) { return a>0 ? dmath::exp(b*dmath::log(a)) : 0; }
struct Genes { double seats=2, mps=20, blade=1.2, span=6, chord=1, wheel=.3, nose=1.5, lineM=600; int blades=4, across=2, abreast=2; bool ring=false, over=false; };
/// ways: a second over a m2 of ground in the thickest hour, of this length; all: person-metres a second over a m2, of all lengths; noise: hours for a watt of sound that goes on for a second; height: metres up to the middle of the lanes between the towers and over them.
struct Load { double metres=1000, ways=1e-5, flows=.05, noise=0; double height[2]{60,60}; };

inline Ride weigh(const Place& p, const Load& l, Hold h, Way w, Use u, const Genes& g) {
    Ride r; r.hold=h; r.way=w; r.use=u; const double d=l.metres, up=2*(p.highM/std::max(p.liftMps,.2)+(p.liftMps>0 ? 15 : 0)), deck=2*(p.deckM/std::max(p.liftMps,.2)+(p.liftMps>0 ? 15 : 0));
    if (h==Hold::Body) { const bool own=w==Way::Open; if (own && p.flyMps<=0 && p.swimMps<=0) return r; r.mps=own ? std::max(p.flyMps,p.swimMps) : p.walkMps; r.seats=1; r.longM=own ? p.tallM*1.2 : .4; r.wideM=own ? p.tallM*1.6 : .6; r.highM=p.tallM; r.kg=p.kg; r.headM=2*r.mps+r.longM; const double air=own ? 0 : up;
        // Whoever walks is tired by it: an hour on foot is worth more than an hour sitting, the more the farther it goes.
        r.ridesS=d/r.mps; r.walks=air/3600; const double tired=1+.5*std::min(r.ridesS/3600,3.); r.takes=r.headM*(r.wideM+.2)*r.ridesS*(own ? 0 : p.landHours)/(365*3600/kPeak); r.hours=r.ridesS/3600*tired+r.walks+r.takes; r.can=true; return r; }
    const bool wheel=h==Hold::Wheel, blow=h==Hold::Blow || h==Hold::Wing; if (p.storeJ<=0 || p.engineW<=0) return r;
    const int seats=std::max(1,int(g.seats+.5)), k=std::clamp(g.abreast,1,std::min(seats,6)), rows=(seats+k-1)/k; r.seats=seats; r.abreast=k; r.mps=g.mps; const double t=p.tallM;
    // A seat for a body: half as deep as it is tall, a third as broad; who sits is three quarters as high. In a large one they stand up and walk.
    const double inner=(rows*k>12 ? 1.15 : .78)*t; r.wideM=k*.33*t+.16; r.highM=inner+.14; r.nose=g.nose; if (wheel && w==Way::Ground) r.wideM=std::max(r.wideM,.62*r.highM); /* or it falls over where it turns */ const double e=std::sqrt(r.wideM*r.highM); r.longM=rows*.5*t+g.nose*e; double skin=kPi*e*(rows*.5*t+g.nose*e*.68)+0; const double front=kPi/4*r.wideM*r.highM*1.12;
    // Who is in it. Alone, or for so many one waits and walks: the more, the farther round they are gathered and the more they have to want the same.
    double wait=45, walk=30, stops=0; r.full=1.35; if (u==Use::Own) { r.full=std::min(double(seats),1.35); if (seats>6) return r; }
    if (u==Use::Same) { r.full=seats*.7; double best=1e30; for (double a=30;a<900;a*=1.3) { const double same=l.ways*.5*kPi*a*a*std::min(1.,a*a/(2*d*d)*2), s=r.full/std::max(same,1e-12)*.5, q=s+2*(2./3)*a/p.walkMps*1.2; if (q<best) { best=q; wait=s; r.gatherM=a; walk=30+2*(2./3)*a/p.walkMps*1.2; } } if (wait>3600) return r; }
    if (u==Use::Line) { r.full=seats*.55; r.lineM=g.lineM; const double on=l.flows*.5*g.lineM/4; wait=2*(r.full/std::max(on,1e-12))*.5+20; walk=2*.38*g.lineM/p.walkMps+50; /* and once from one line to another */ stops=std::max(0.,d*1.27/g.lineM-1); if (wait>3600 || d<g.lineM*1.5) return r; }
    const bool towers=w==Way::Open && p.towersM>0 && !p.wet; r.over=towers && g.over; const double far=d*(w==Way::Open ? towers && !g.over ? kBetween : 1.03 : 1.27)*(u==Use::Same ? 1.05 : 1), v=g.mps, top=seats*p.kg*1.12;
    // Weights go round in a circle: what bears needs to be borne.
    const double strong=p.pa/p.dense, sheet=p.dense*p.least*1.9+(seats>12 ? 5 : 0); const double hull=skin*sheet*(1+.3*(p.gravity/9.81-1))+seats*p.kg*.10; r.blades=blow ? g.blades : 0; r.ring=blow && g.ring; r.bladeM=blow ? g.blade : 0; const double disc=kPi/4*g.blade*g.blade*g.blades, rho=p.airDense;
    if (blow && (rho<.02 || p.wet || !p.blades)) return r; if (h==Hold::Wing && !p.wings) return r; if (wheel && (p.wet || !p.wheels)) return r; if (w==Way::Tube && !p.tubes) return r;
    r.across=blow ? g.across : 2; const int behind=g.blades/std::max(g.across,1); if (blow && (behind*g.across!=g.blades || behind<2)) return r;      // at least two lines, or it tips over its nose
    r.armM=blow ? r.wideM/2+g.blade*(.56+1.1*(g.across/2-1)) : 0; const double rowM=blow ? behind*g.blade*1.1 : 0, armM=r.wideM/2+g.blade*(.56+.55*(g.across/2-1));      // armM: of the middling one
    const double spare=blow ? double(g.blades)/std::max(g.blades-2,1) : 1; if (blow && g.blades<4) return r;      // one round may stop, and the one across from it is then stopped too
    r.wheelM=wheel ? g.wheel : 0; r.spanM=h==Hold::Wing ? g.span : 0; r.chordM=h==Hold::Wing ? g.chord : 0; const double wing=r.spanM*r.chordM; if (h==Hold::Wing && g.span/g.chord>18) return r;
    double M=top*2+hull, P=0, H=0, store=0, S=0; const double Cf=.0035*(1+1.5/pow(std::max(r.longM/e,1.),1.5)+7/pow(std::max(r.longM/e,1.),3)), q=.5*rho*v*v; const bool bladder=h==Hold::Float && !p.wet; const double hang=blow || bladder ? 25 : 0;
    for (int turn=0;turn<40;++turn) { const double W=M*p.gravity; double D=q*(Cf*skin+.04*front), need=0, extra=0;
        if (wheel) { D+=q*.10*front*(w==Way::Tube ? 1.5 : 1); D+=W*(.0035+.0012/std::max(g.wheel,.05)+(w==Way::Tube ? -.0035 : 0)); extra+=M*.05+4*30*g.wheel*g.wheel*std::sqrt(M/1000)*2; const double lies=v*v*.0006/std::max(g.wheel,.05); if (lies>4*p.gravity) return r; need=D*v; }      // a wheel too small for its pace shakes them
        if (h==Hold::Float) { const double lift=p.wet ? rho : rho*.86; const double V=std::max(M/lift,skin*e*.25); r.gasM3=V; const double R=pow(V*3/(4*kPi*3),1/3.); S=4*kPi*R*R*2.5; D=q*(p.wet ? Cf*S*1.15 : .0045*S*1.3); if (!p.wet) { if (!p.gas) return r; extra+=S*std::max(.12,rho*R*p.gravity*.15*R/2e5)*2; if (v<p.wind*2) return r;
            // Where it comes down it stands across the wind, which has all of its side to push against; fans hold it there.
            const double side=12*R*R*.8, push=.25*rho*p.wind*p.wind*side, fans=side*.06; H=pow(push,1.5)/std::sqrt(2*rho*fans)/.72; r.tipMps=std::sqrt(6*push/(rho*fans*.055)); extra+=fans*3.2; } need=D*v; }
        if (blow) { const double A=disc*(g.ring ? 1.9 : 1), hover=pow(W,1.5)/std::sqrt(2*rho*A)/.72; H=hover*spare; const double solid=.10, tip=std::sqrt(6*W/(rho*disc*solid*.55)); r.tipMps=tip; if (tip>.75*p.sound || tip<20) return r;
            // On its way: air is thrown down more gently the more of it is met, and what pushes along pushes against the drag.
            const double rounds=.125*rho*disc*solid*.011*tip*tip*tip*(1+4.65*v*v/(tip*tip)); if (h==Hold::Blow) { if (v>.42*tip) return r; const double vi=W/(2*rho*disc*std::max(v,4.)); D+=q*(.012*disc+.1*behind*.12*r.armM*(g.ring ? 1 : .5)+(g.ring ? .035*g.blades*g.blade*.25*g.blade : 0)); need=(std::min(W*vi*1.15,hover*.85)+D*v)/.80+rounds; }
            else { const double cl=W/(q*wing); if (cl>.95) return r; D+=W*W/(q*kPi*g.span*g.span*.8)+q*.011*wing*2+q*(.1*behind*.10*r.armM*.5+(g.ring ? .03*g.blades*g.blade*.2*g.blade : 0)); need=D*v/.75; extra+=wing*sheet*.8+48*3*W*g.span/4/strong*.5; }
            extra+=disc*3.2*(1+.4*(g.ring ? 1 : 0))+(g.ring ? g.blades*kPi*g.blade*.3*g.blade*sheet*.6 : 0)+g.blades*96*3*(W*spare/g.blades)*(armM+rowM*.3)/strong; }
        P=need; const double most=std::max(P*1.25+M*p.bears*.25*v,H), E=P*far/v+H/spare*hang; store=E*1.5/p.yields/p.storeJ*(u==Use::Line ? .4 : 1)*2; const double rides=1.03, next=(top+(hull+extra)*rides+most/p.engineW*1.3+store+40*pow(p.kg/70,.5)); if (!(next<4e5) || next>top*40) return r; if (std::fabs(next-M)<M*.002) { M=next; break; } M=M*.4+next*.6; }
    r.kg=M; r.storeKg=store; r.watts=P; r.hoverW=H/spare; if (h==Hold::Float && !p.wet) { r.longM=std::max(r.longM,3*2*pow(r.gasM3*3/(4*kPi*3),1/3.)); }
    // The way of it: it gathers pace and loses it, and on the ground others cross.
    const double bears=p.bears, gather=v/bears; if (v*gather>far) return r; double under=far/v+gather+stops*(gather+14+.6*r.full*.3), slow=0; if (w==Way::Ground) { slow=(far/kCrossM)*.5*(gather*.7+3*(p.react+(r.longM+1)/std::max(v*.4,2.))); under+=slow; }
    const double fat=r.gasM3>0 ? 2*pow(r.gasM3*3/(4*kPi*3),1/3.) : 0, wide=std::max({blow ? 2*r.armM+g.blade : r.wideM,r.spanM,fat}); if (w==Way::Open && std::max({wide,r.longM,rowM})>p.gapM*.4) return r;      double height=0; r.berthM=h==Hold::Wheel ? std::sqrt((r.longM+1)*(r.wideM+.9)) : h==Hold::Float && !p.wet ? r.longM*1.1 : std::sqrt(std::max(r.longM,rowM)*wide)+(blow && !g.ring ? 2.5 : 1.2);
    const double board=6+4*r.full/std::max(1.,r.longM/4)+r.longM/p.walkMps*(u==Use::Line ? 0 : 1), stand=board+(hang>0 ? hang : 8); r.standS=stand; r.turnS=under*(u==Use::Own ? 1.35 : 1.2)+stand*2; r.headM=r.longM+v*p.react+(w==Way::Open ? 2*v*p.react+wide : v*v/(2*6)*.35);
    if (w==Way::Open) { height=l.height[r.over]; under+=2*height/std::max(4.,p.bears*3); } const double to=w==Way::Open ? deck : w==Way::Tube ? up+2*(18/std::max(p.liftMps*.5,.5)) : up;
    r.ridesS=under+board; r.waits=wait*1.5/3600; r.walks=(to+walk)/3600*1.2;
    // A tube is round, and its lining and what is dug grow with its breadth, the machine that digs hardly; on a m2 of lane.
    const double bore=std::hypot(r.wideM,r.highM)+.5, tube=p.tubeHours*(.35+.65*bore*bore/9)/(r.wideM+.8);
    // What it keeps busy in the thickest hour has to be there for all of the year.
    const double thick=365*3600/kPeak, joule=(P*(far/v+gather)+H/spare*hang+M*p.gravity*height*.7+.5*M*v*v*.6*(1+stops)*(w==Way::Ground ? 1+far/kCrossM*.3 : 1))/p.yields, cost=((M-top-store)+(store)*.8)*p.kgHours;
    r.energy=joule*1e-6*p.mjHours/r.full; r.keeps=cost*(p.rate+.06)*r.turnS/thick/r.full+(p.steers ? 0 : r.turnS/3600/r.full);
    const double lane=(r.wideM+(p.steers ? .6 : 1.1))*r.headM*far/v+(slow>0 ? (r.wideM+1)*(r.longM+1)*slow : 0), berth=r.berthM*r.berthM*1.7*stand*2; r.takes=((w==Way::Ground ? lane*p.landHours/kMerged : w==Way::Tube ? lane*tube/kMerged : 0)+berth*(w==Way::Open ? p.deckHours : w==Way::Tube ? tube : p.landHours))/thick/r.full;
    // Lanes are there for the least of them: a line has to lie, however few come; and whoever wants to go from door to door needs a lane past every door.
    if (w!=Way::Open && u!=Use::Line) r.takes+=(w==Way::Tube ? tube : p.landHours)*(r.wideM+.8)*2/kCrossM*2/std::max(p.perM2*p.trips*365*.4,1e-9);
    if (u==Use::Line) r.takes+=(w==Way::Tube ? tube : p.landHours)*(r.wideM+.8)*2/g.lineM*2*far/std::max(l.flows*.5*thick,1e-9);
    if (blow || bladder) r.noiseW=1e-4*pow(r.tipMps/(.63*p.sound),5)*(H/spare*hang+P*far/v)/(far/v+hang)*(g.ring ? .5 : 1); else if (h!=Hold::Float) r.noiseW=3e-8*P*pow(v/20,2)*(w==Way::Tube ? 0 : 1); const double shade=w==Way::Open && !p.wet ? r.longM*wide*.35*.5*p.perM2*p.roomM2*p.floorHours/thick*under/r.full : 0, noise=l.noise*r.noiseW*under/r.full+shade;      // half of what floor is worth is the day in it
    const double shaky=blow ? 1.05 : 1; r.takes+=noise; r.hours=r.ridesS/3600*shaky+r.waits+r.walks+r.energy+r.keeps+r.takes; r.can=std::isfinite(r.hours); return r;
}

/// The best of its kind: a few starts, then smaller and smaller steps. known: they have ridden such a thing before and only make it better.
inline Ride seek(const Place& p, const Load& l, Hold h, Way w, Use u, std::uint64_t seed, int tries, Genes& g, bool known) {
    std::uint64_t dice=(seed*31+std::uint64_t(int(h)*100+int(w)*10+int(u)))*0x9e3779b97f4a7c15ull+7; const auto luck=[&] { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; }; Ride best=weigh(p,l,h,w,u,g); if (h==Hold::Body) return best;
    const auto any=[&] { Genes q; q.seats=dmath::exp(luck()*(u==Use::Own ? 1.7 : 5.5)); q.abreast=1+int(luck()*std::min(q.seats,5.)); q.mps=3*dmath::exp(4*luck()); q.blade=.4*dmath::exp(3*luck()); q.blades=4+2*int(luck()*5); q.across=luck()<.5 ? 2 : 4; q.span=3*dmath::exp(2.3*luck()); q.chord=q.span/(4+10*luck()); q.wheel=.1*dmath::exp(2.2*luck()); q.nose=.3+4*luck(); q.lineM=200*dmath::exp(2.5*luck()); q.ring=luck()<.5; q.over=luck()<.5; return q; };
    for (int n=0;n<tries;++n) { Genes q; if (n<(known ? tries/8 : tries/3)) q=any(); else { q=g; const double s=(known ? .3 : .6)*(1-double(n)/tries)+.03; const auto near=[&](double x) { return x*dmath::exp(s*(luck()+luck()-1)); }; for (int m=1+int(luck()*3);m-->0;) switch (int(luck()*13)) { case 0: q.seats=std::max(1.,luck()<.4 ? q.seats+(luck()<.5 ? 1 : -1) : near(q.seats)); break; case 1: q.mps=near(q.mps); break; case 2: q.blade=near(q.blade); break; case 3: q.span=near(q.span); break; case 4: q.chord=near(q.chord); break; case 5: q.wheel=near(q.wheel); break; case 6: q.nose=std::clamp(near(q.nose),.3,8.); break; case 7: q.lineM=near(q.lineM); break; case 8: q.blades=std::clamp(q.blades+(luck()<.5 ? 1 : -1)*q.across,4,24); break; case 9: q.abreast=std::max(1,q.abreast+(luck()<.5 ? 1 : -1)); break; case 11: q.across=std::clamp(q.across+(luck()<.5 ? 2 : -2),2,8); break; case 10: q.over=!q.over; break; default: q.ring=!q.ring; } }
        q.seats=std::clamp(q.seats,1.,u==Use::Own ? 6. : 400.); const auto r=weigh(p,l,h,w,u,q); if (r.can && (!best.can || r.hours<best.hours)) { best=r; g=q; } }
    return best;
}
} // namespace detail

/// All of a town. Goes round a few times, for how far they go hangs on what they ride, and what they ride on how many go the same way.
inline Town town(const Place& p, std::uint64_t seed=1, int tries=2600) {
    Town t; constexpr int n=10; const double thickest=p.perM2*p.trips*kPeak/3600; double first=120, step=detail::pow(std::max(p.farKm*1000/first,2.),1./n); for (int i=0;i<n;++i) { Band b; b.metres=first*detail::pow(step,i+.5); b.share=1./n; t.bands.push_back(b); } double height[2]{p.highM+30,std::max(p.highM,p.towersM)+30}, low=-6, high=3, noise=0; constexpr int rounds=16; std::vector<std::array<detail::Genes,kHolds*kWays*kUses>> had(n);
    for (int round=0;round<rounds+12;++round) { double flows=0; for (const auto& b:t.bands) flows+=b.share*b.metres*thickest;
        for (std::size_t i=0;i<t.bands.size();++i) { auto& b=t.bands[i]; b.best.clear(); b.takes.clear(); detail::Load l{b.metres,b.share*thickest,flows,noise,{height[0],height[1]}};
            for (int h=0;h<kHolds;++h) for (int w=0;w<kWays;++w) { const Hold H=Hold(h); const Way W=Way(w); if (H==Hold::Body ? W==Way::Tube : H==Hold::Wheel ? W==Way::Open : W!=Way::Open) continue; for (int u=0;u<(H==Hold::Body ? 1 : kUses);++u) { const auto r=detail::seek(p,l,H,W,Use(u),seed*977+i*31+round,round && round+1<rounds ? tries/12 : tries/2,had[i][std::size_t((h*kWays+w)*kUses+u)],round>0); if (r.can) b.best.push_back(r); } }
            std::stable_sort(b.best.begin(),b.best.end(),[](const Ride& x, const Ride& y) { return x.hours<y.hours; }); double sum=0; for (const auto& r:b.best) { const double q=dmath::exp(-(r.hours-b.best[0].hours)/(kUnlike*.25)); b.takes.push_back(q); sum+=q; } double kept=0; for (auto& q:b.takes) { q*=std::clamp((q/sum-kFew)/(kFew*2),0.,1.); kept+=q; } for (auto& q:b.takes) q/=kept; b.hours=b.best.empty() ? 1e9 : b.best[0].hours; }
        // The ring of places at a distance grows with it; what it costs to get there thins them out.
        double sum=0; std::vector<double> w; for (const auto& b:t.bands) { const double q=b.metres*b.metres*dmath::exp(-b.hours/kUnlike); w.push_back(q); sum+=q; } for (std::size_t i=0;i<w.size();++i) t.bands[i].share=round ? t.bands[i].share*.4+.6*w[i]/sum : w[i]/sum;
        t.meanM=t.hours=t.ground=0; t.low=t.high={}; double sound=0, room[2]{}, wide[2]{}, much[2]{}; for (const auto& b:t.bands) { t.meanM+=b.share*b.metres; for (std::size_t k=0;k<b.best.size();++k) { const auto& r=b.best[k]; const double go=b.share*thickest*b.takes[k]/r.full, under=r.ridesS; t.hours+=b.share*b.takes[k]*p.trips*(r.ridesS/3600+r.waits/1.5+r.walks/1.2); sound+=go*under*r.noiseW; if (r.way==Way::Open) { (r.over ? t.high : t.low).aloft+=go*under*1e6; const double side=std::max({r.wideM,2*r.armM+r.bladeM,r.spanM,2*detail::pow(r.gasM3*3/(4*kPi*3),1/3.)})+2; room[r.over]+=go*under*r.headM*side*2.5; wide[r.over]+=go*side; much[r.over]+=go; } else if (r.way==Way::Ground) t.ground+=go*under*r.headM*(r.wideM+.7); } }
        for (int k=0;k<2;++k) if (much[k]>0) { auto& y=k ? t.high : t.low; y.layers=std::max(1.,std::ceil(room[k]/kFilled/(k ? 1 : std::max(p.openShare,.01)))); y.layerM=std::max(6.,wide[k]/much[k]*1.5); y.fromM=(k ? std::max(p.highM,p.towersM) : p.highM)+30; height[k]=height[k]*.5+.5*(y.fromM+y.layers*y.layerM*.5); }
        const double db=10*dmath::log(std::max(sound,1e-14)/1e-12)/2.302585093; t.noiseDb=std::max(db,0.); if (round>=rounds-1) { if (db<=p.loudest+1) break; noise=std::max(noise*1.5,1e-5); }      // what was missed on the way, for shares follow late
        else if (round>1) { const double at=(low+high)/2; if (round==2) { if (db<=p.loudest) high=low; } else if (high>low) (db>p.loudest ? low : high)=at; noise=high>low ? detail::pow(10,(low+high)/2) : 0; } }      // what a watt of sound costs is halved in on, until it is no louder than it may be
    return t;
}

/// All of it in few numbers, for whoever builds a town: from door to door so many metres, as the crow flies, take lostS + metres/mps seconds. Who only walks loses half a minute.
/// apart: share of the ways that go through the air or below and take nothing of the streets; laneM2: of street for one who is under way, on the whole, whatever he rides.
struct Going { double mps=1.3, lostS=0, apart=0, laneM2=0; };
inline Going going(const Town& t) {
    double n=0, x=0, y=0, xx=0, xy=0, street=0; Going g; for (const auto& b:t.bands) for (std::size_t i=0;i<b.best.size();++i) { const auto& r=b.best[i]; const double q=b.share*b.takes[i], s=r.ridesS+(r.waits/1.5+r.walks/1.2)*3600; if (q<=0) continue; n+=q; x+=q*b.metres; y+=q*s; xx+=q*b.metres*b.metres; xy+=q*b.metres*s; if (r.way!=Way::Ground) g.apart+=q; else if (r.hold!=Hold::Body) street+=q*r.headM*(r.wideM+.7)/r.full; }
    if (n<=0) return g; const double wide=xx-x*x/n, slope=wide>1e-9 ? (xy-x*y/n)/wide : y/std::max(x,1e-9), lost=(y-slope*x)/n; g.lostS=std::max(lost,0.); g.mps=slope>1e-9 && lost>=0 ? 1/slope : x/std::max(y,1e-9); g.apart/=n; g.laneM2=street/n; return g;
}

/// Said out of its parts.
inline std::string told(const Ride& r, bool ru) {
    const auto say=[&](const char* a, const char* b) { return std::string(ru ? a : b); }; std::string o; const auto num=[](double v) { const double k=v<10 ? 10 : 1; std::string s=std::to_string(std::floor(v*k+.5)/k); s.resize(s.find('.')+(v<10 ? 2 : 0)); return s; };
    if (r.hold==Hold::Body) return r.way==Way::Ground ? say("пешком","on foot") : say("сами, без машины","by themselves, without a machine");
    o=r.hold==Hold::Wheel ? (r.way==Way::Tube ? say("на колёсах под землёй","on wheels below the ground") : say("на колёсах по земле","on wheels over the ground")) : r.hold==Hold::Blow ? say("держится на отброшенном вниз воздухе","is held by air thrown down") : r.hold==Hold::Wing ? say("поднимается на отброшенном воздухе, дальше на крыльях","rises on air thrown down, then goes on wings") : say("висит, потому что не тяжелее того, что вокруг","hangs, being no heavier than what is around it");
    o+=r.use==Use::Own ? say(", от двери до двери",", from door to door") : r.use==Use::Same ? say(", общая для тех, кому в одну сторону",", shared by those who go the same way") : say(", по линии с остановками",", along a line with stops"); o+=", "+num(r.seats)+say(" мест, "," seats, ")+num(r.mps*3.6)+say(" км/ч"," km/h"); return o;
}
} // namespace aiverse::genesis::ride

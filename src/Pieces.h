#pragma once
// GENESIS, matter cut up before it is laid. Nothing here knows a brick, a block or a mould of one: there is a stuff, there are hands, and there is a wall that has to
// stand. Tried is every size of a piece, how truly it is made, how many lift it and how thick the wall of it is; what costs the least labour stays. Where a lump laid wet
// does as well, the search of Cells.h takes the lump.
//
//   auto site=...;  site.have=cells::stuffs(hands,c,...);      // src/Cells.h: what can be put down as it is
//   pieces::lay(site,hands,c);                                  // the same and what can be put together of pieces: a stuff like the others, with Stuff::piece
//   const auto all=pieces::ways(pieces::Task::of(site,hands,c)); // the same for one who wants to know why
//
// What decides the size:
//   hands     to take one up, bring it and set it takes a while however small it is; a heavy one tires. Small enough for one hand, the other spreads the mud meanwhile
//   drying    water leaves through the faces and has to come from the middle. A thick piece dries outside first, and tears; small ones dry sooner, but rain comes too
//   shrinking a wall laid wet shrinks where it is held, and cracks. A piece shrinks before it is laid, and only its joints do it afterwards
//   fire      goes in from the faces as well: thick ones burst or stay raw within, and take longer, which is fuel
//   carrying  a piece held at its ends must not break of its own weight
//   form      a frame makes every piece alike, and its work is shared by all of them; stone is worked face by face, the truer the dearer
//   joints    as thick as the pieces are untrue. The softer and thicker the joint, the sooner it tears the piece on it; mud holds a piece less than it holds itself
//   bond      pieces that lie over the joints of the row below hold along the wall, long and flat ones better. Where a wall is more than one of them thick, some must lie
//             across, or it falls into skins; those fit the same rows only if a piece is as long as two or three are wide
//   the wall  a wall of dry pieces may be thinner than one of lumps that sag; it must stand up to the storm and the shaking of the place
//
// Labour of the hands is set by what was measured on the Earth (docs/pieces.md); all else follows from the stuff, the body and the weather. No engine, no files.
#include "Cells.h"

namespace aiverse::genesis::pieces {
using cells::Hands; using cells::Site; using cells::Stuff; using fabric::Kind;

/// What is asked: a stuff, those who work it, the place.
struct Task {
    double c=.38, tall=1.7, load=20, g=9.81, storm=600, quake=.06, warmC=15, seasonC=9, dryness=.5, rainMm=700;      // storm: Pa; load: kg one of them carries all day
    double fuel=.1, hotK=0, fineM=3e-3, rock=1, liftKg=0, needM3=15; bool straw=false, frames=true;      // fuel: hours a megajoule; rock: how many times faster than bare hands they cut it; liftKg: by machine; needM3: matter in one house; frames: something stiff to make a frame of
    static Task of(const Site& s, const Hands& h, double c) {
        Task t; const auto& p=s.place; t.c=c; t.tall=s.body.heightM; t.load=std::max(s.body.loadKg,.5); t.g=p.gravity; t.storm=.5*p.airDense*p.stormMps*p.stormMps*1.2; t.quake=p.quake; t.warmC=p.warmC; t.seasonC=p.seasonC; t.rainMm=p.rainMm; t.dryness=1-.8*cells::ramp(150,2300,p.rainMm);
        t.fuel=h.hotHours>=0 ? h.hotHours : s.time.fuelHours; t.hotK=h.hotK>=0 ? h.hotK : !h.fire ? 0 : h.heat>=5 ? 1750 : h.heat>=1 ? 1100 : 0; t.fineM=std::max(h.fineM,1e-4); t.rock=std::max(1.,h.rock*s.time.byHand(.6)); t.liftKg=h.liftKg;      // Cells.h counts the hours of bare hands dearer already; not twice
        t.needM3=3*t.tall*t.tall*t.tall; t.straw=h.plants; t.frames=h.trees || h.plants || h.stone; return t; }
};
/// A piece and the wall of it. a along the wall, b across, h high, metres. off: how untrue it is; joint: metres; crew: how many lift one; thick: metres of wall.
struct Piece {
    Kind kind=Kind::Adobe; double a=0, b=0, h=0, off=0, joint=0, thick=0, kg=0; int crew=1; bool framed=false, machine=false; double pace=1;
    double hours=0, make=0, fire=0, set=0, lost=0, dryDays=0;      // hours: a m3 of wall, all together; make, fire, set: its parts; lost: share that breaks; pace: of drying, under mats slower than in the wind
    double press=0, pull=0, stiff=0, dense=0, worth=0;             // Pa, GPa, kg/m3 of the wall; worth: labour it is chosen by, the less the better
    bool any() const { return hours>0; }
};

namespace detail {
using cells::ramp;
inline double sq(double v) { return v*v; }
// GIVEN(piece-hands): seconds to take up, bring and set one piece and for each kilogram of it, to press one into a frame, to work a square metre of stone, how much joint a crooked piece
// wants, how well mud holds and how thick a bed of it may be, how flat a piece survives being handled: set by measured labour of the Earth (docs/pieces.md); to come out of the limbs and the tools themselves.
inline constexpr double kTake=30, kEach=10, kFrame=30, kPress=12, kFace=5.5, kFill=3, kHold=.35, kSmooth=300, kBed=.015, kSlim=7;
// GIVEN(piece-clay): how much wet clay shrinks, alone and with straw or sand in it, how far it stretches before it tears, how quickly water goes through it, how deep a fire goes and roots hold; to come out of the soil.
inline constexpr double kShrink=.05, kStraw=.03, kGive=.01, kSoak=1e-8, kWater=.20, kBurn=.05, kRoots=.2;
/// Water that leaves a square metre in a second, kg, in the season one makes them in.
inline double airs(const Task& t) { const double T=t.warmC+.7*t.seasonC; return 9e-5*t.dryness*ramp(-2,30,T); }
/// Chance that a piece tears while it dries; r: its matter over its open faces, metres.
inline double tears(const Task& t, double r, double pace=1) { const double dry=.5*pace*airs(t)*r/(1700*kSoak), q=std::min(1.,dry/kWater)*(t.straw ? kStraw : kShrink)/kGive; return 1-dmath::exp(-dmath::pow(std::max(q,1e-6),6.)); }
/// Hours for a piece: to lift and set it, so many of them together, each carrying his share.
inline double handled(const Task& t, double kg, int crew, bool oneHand) { const double own=kg/crew, tired=1+sq(own/t.load); return crew*(1+.1*(crew-1))*((oneHand ? .6 : 1)*kTake+kEach*own*(t.g/9.81)*tired)/3600; }
/// Pressure a wall bears: the soft joint swells sideways and pulls the piece on it apart (Haller's sum, as in Materials and Structures 55:73, 2022).
inline double bears(double press, double pull, double stiff, double mudPress, double mudStiff, double joint, double high) {
    const double rho=std::max(mudStiff/stiff,1e-3), eta=joint/high, k=2, nuM=.3, nuB=.18, phi=std::max(0.,(nuM-nuB*rho)/(1-nuM+(1-nuB)*k/rho*eta)); const double row=1/(1/press+phi*k*eta/pull); return eta<1e-3 ? row : std::min(row,mudPress*(1+.5/eta)); }      // a thin bed cannot get out from between the pieces, a thick one can
/// All about one way to do it. false: it cannot be.
inline bool weigh(const Task& t, Piece& p) {
    const bool mud=p.kind==Kind::Adobe || p.kind==Kind::Fired, stone=p.kind==Kind::Ashlar, cut=p.kind==Kind::Turf || p.kind==Kind::Ice; const auto& m=fabric::kPhysics[std::size_t(stone ? Kind::Hewn : p.kind)]; const auto& clay=fabric::kPhysics[std::size_t(Kind::Cob)];
    double dense=m.dense, press=m.press*1e6, pull=m.pull*1e6, stiff=m.stiff; if (p.kind==Kind::Ice) { dense=330; press=5e4; pull=2e4; stiff=.05; }
    const double v=p.a*p.b*p.h; p.kg=v*dense; const double wet=mud ? 1+kWater : 1; if (p.machine ? p.kg>t.liftKg : p.kg*wet/p.crew>1.6*t.load) return false;
    if (p.kind==Kind::Turf && std::min(p.b,p.h)>kRoots) return false;
    // Held at its ends and set down hard, three times its weight; what is cut or raw is weakest when it is moved.
    if (.75*dense*t.g*3*sq(p.a)/p.h>pull) return false;
    const double faces=p.a*p.b+2*(p.a+p.b)*p.h, r=v/faces; const bool oneHand=!p.machine && p.crew==1 && std::min(p.b,p.h)<=.075*t.tall && p.kg<=.2*t.load;
    // ---- making it
    double one=0, sound=1, each=0; p.dryDays=0; p.fire=0; if (mud) {
        const double shrink=t.straw ? kStraw : kShrink; if (airs(t)<=1e-6) return false; p.dryDays=2*r*1700*kWater/(airs(t)*p.pace)/86400; const double rain=t.rainMm/365*p.dryDays*.25; sound=(1-tears(t,r,p.pace))*dmath::exp(-rain/60);       // a mat over them keeps most of it off
        p.off=p.framed ? std::max(t.fineM*.5,.02*shrink*p.a+.001) : .05*std::max(p.a,p.b)+.004; one=(kFrame+kPress*p.kg)/3600+(p.framed ? 0 : kSmooth*faces/3600)+(1-p.pace)*p.a*p.b*.15; if (p.framed) each=(3+20*p.a*p.b)/std::max(t.needM3/v,1.)/2;      // a frame serves for two houses
        if (p.kind==Kind::Fired) { const double deep=r/kBurn; sound*=.95*dmath::exp(-dmath::pow(deep,4.)); p.fire=m.making*(1+deep*deep)*dense*t.fuel; p.off+=.002*p.a/.25; }
    } else if (stone) { const double faces_=2*p.a*p.b+2*p.b*p.h+p.a*p.h, fine=dmath::pow(p.off/.015,-.9); one=(faces_*kFace*fine+14*8*v/1.)/t.rock; sound=.92; }      // the hours of stone hammers; loosened along its cracks first
    else if (cut) { p.off=.012+.02*p.a; one=(faces*90+20)/3600; sound=.95; }
    else { p.off=std::max(t.fineM*.5,.001); one=(kFrame+kPress*p.kg*.5)/3600; each=(4+25*p.a*p.b)/std::max(t.needM3/v,1.)/2; sound=.98; }
    sound*=dmath::exp(-dmath::pow(p.a/(p.h*kSlim),4.)); if (sound<.2) return false; p.lost=1-sound;
    // ---- the wall
    p.joint=cut ? 0 : p.off<.0012 ? .001 : .003+kFill*p.off; const double cell=(p.a+p.joint)*(p.b+(p.thick>p.b*1.2 ? p.joint : 0))*(p.h+p.joint), full=v/cell; if (full<.45) return false; const double many=1/cell, bed=p.a*p.b+p.b*p.h;
    p.make=many*(one/sound+each); p.fire/=sound; p.fire*=full; p.set=many*((p.machine ? .15+.1*p.kg/std::max(t.liftKg,1.) : handled(t,p.kg,p.crew,oneHand))+bed*120/3600); p.hours=p.make+p.fire+p.set+(mud || p.kind==Kind::Concrete ? dense*m.hours*.25+(mud ? 0 : dense*m.making*t.fuel) : 0);
    const bool lime=p.kind==Kind::Concrete; const double mudPress=(lime ? 8 : clay.press)*1e6, mudPull=(lime ? 1 : clay.pull)*1e6, mudStiff=lime ? 10 : clay.stiff; p.dense=dense*full+(cut ? 0 : 1700*(1-full));
    // Without mud nothing but the weight of a metre above rubs one piece on the other.
    if (cut) { p.press=press; p.pull=pull; p.stiff=stiff; } else { p.press=bears(press,pull,stiff,mudPress,mudStiff,p.joint,p.h); const double holds=p.joint<=.001 && !lime ? .7*dense*t.g : kHold*std::min(mudPull,pull)/(1+sq(p.joint/kBed)), along=std::min(.5*pull,holds*(p.thick>p.b*1.2 ? p.b : p.a)/p.h); p.pull=std::sqrt(holds*std::max(along,holds)); p.stiff=1/((1-p.joint/(p.h+p.joint))/stiff+p.joint/(p.h+p.joint)/mudStiff); }
    if (cut) return true;
    // Does a wall so thick stand, as high as they are and a third more, held at its sides by others? Storm and shaking bend it, its weight holds it down.
    const double H=1.35*t.tall, push=t.storm+t.quake*p.dense*t.g*p.thick, bend=push*H*H/8, holds=sq(p.thick)/6*(p.pull+.5*p.dense*t.g*H); if (bend*1.5>holds || H/p.thick>22 || 3*p.dense*t.g*H>p.press) return false; return true;
}
/// The best size of a stuff. whole: for a wall as thick as a cell, and by labour for what it holds rather than for a wall that just stands.
inline Piece best(const Task& t, Kind kind, bool whole) {
    Piece top; top.worth=1e300; const double lo=.04, up=std::min(1.6,4*t.c); constexpr int n=17; static thread_local std::array<double,n> size; for (int i=0;i<n;++i) size[std::size_t(i)]=lo*dmath::pow(up/lo,double(i)/(n-1));
    const bool stone=kind==Kind::Ashlar; const double offs[3]{.012,.005,.0011}; const int crews[4]{1,2,4,8};
    for (double b:size) { if (b>t.c*1.0001) break; for (int rows=1;rows<=(whole ? 6 : 1);++rows) { double B=b, W=rows*b; if (whole) { if (W>t.c || W<t.c*.72) continue; B=t.c/rows*.97; W=t.c; } for (int s=0;s<(rows>1 ? 2 : n);++s) { double a=size[std::size_t(s)]; if (rows>1) a=(s+2)*B+(s+1)*.01; if (a<B*.999 || a>B*6 || a>up) continue; for (double h:size) { if (h>B*1.3 && h>a) break; if (h>a*1.2) break;
        for (int o=0;o<(stone ? 3 : 1);++o) for (int f=0;f<(stone || kind==Kind::Turf || kind==Kind::Ice ? 1 : t.frames ? 2 : 1);++f) for (int q=0;q<5;++q) for (int w=0;w<(kind==Kind::Adobe || kind==Kind::Fired ? 3 : 1);++w) { Piece p; p.pace=w==0 ? 1 : w==1 ? .4 : .15; p.kind=kind; p.a=a; p.b=B; p.h=h; p.thick=W; p.off=offs[o]; if (stone && p.off<t.fineM*.5) continue; p.framed=f==1; if (q==4) { if (t.liftKg<4*t.load) continue; p.machine=true; } else p.crew=crews[q]; if (!weigh(t,p)) continue; p.worth=whole ? p.hours/std::sqrt(p.pull) : p.hours*p.thick; if (p.worth<top.worth) top=p; } } } } }
    return top.any() ? top : Piece{};
}
} // namespace detail

/// What they could put together, two walls of each stuff: the cheapest that stands, and one as thick as a cell that holds the most for its labour.
inline std::vector<Piece> ways(const Task& t, bool soil, bool stone, bool turf, bool ice) {
    std::vector<Piece> o; const auto add=[&](Kind k) { const auto thin=detail::best(t,k,false), full=detail::best(t,k,true); if (thin.any() && thin.thick<.9*t.c && (!full.any() || thin.hours*thin.thick<full.hours*t.c)) o.push_back(thin); if (full.any()) o.push_back(full); };
    if (soil) { add(Kind::Adobe); if (t.hotK>=1000 && t.fuel<1e3) add(Kind::Fired); } if (stone) add(Kind::Ashlar); if (t.hotK>=1700 && t.fuel<1e3) add(Kind::Concrete);
    if (turf) if (auto p=detail::best(t,Kind::Turf,true);p.any()) o.push_back(p); if (ice) if (auto p=detail::best(t,Kind::Ice,true);p.any()) o.push_back(p); return o;
}
/// Adds them to what the people of the site can put down. Turf and snow are there already and learn how large their pieces are. Burnt clay is there only in pieces: a wall of it does not go into a fire.
inline void lay(Site& s, const Hands& h, double c) {
    const Task t=Task::of(s,h,c); const bool soil=s.place.soilM>.2 && s.soil!=dig::Kind::Sand && s.soil!=dig::Kind::Rock && s.soil!=dig::Kind::Ice; auto& have=s.have; have.resize(std::size_t(cells::plain(have))); /* the gaps come anew, for these stuffs too */ std::erase_if(have,[](const Stuff& q) { return q.kind==Kind::Fired; });
    // Earth laid wet: it is held by what lies under it, shrinks and cracks, less with straw in it; and each layer must dry a little before it bears the next.
    // It is brought in lumps by the same hands that bring the pieces, and with its water.
    const double air=detail::airs(t); for (auto& q:have) if (!q.own && q.kind==Kind::Cob) { const double lump=std::min(t.load*.4,q.dense*c*c*c); q.hours=.25*fabric::kPhysics[std::size_t(Kind::Cob)].hours+(1+detail::kWater)*detail::handled(t,lump,1,false)/lump; q.pull*=t.straw ? .3 : .1; q.sets=air>1e-6 ? .3*.5*c*1700*detail::kWater/air/3.156e7 : 1; }
    const auto all=ways(t,soil,h.stone,h.plants,h.ice); for (const auto& p:all) { const std::array<float,5> size{float(p.a),float(p.b),float(p.h),float(p.joint),float(p.off)};
        if (p.kind==Kind::Turf || p.kind==Kind::Ice) { for (auto& q:have) if (q.kind==p.kind && !q.own && (p.kind!=Kind::Ice || q.dense<600)) q.piece=size; continue; }
        const auto& m=fabric::kPhysics[std::size_t(p.kind)]; Stuff q; q.kind=p.kind; q.piece=size; q.thick=std::min(p.thick,c); q.fill=q.thick/c; const double thin=q.fill<.6 ? .5 : 1; q.dense=p.dense*q.fill; q.press=p.press*q.fill*thin; q.pull=p.pull*q.fill*thin; q.stiff=std::clamp(p.stiff,.05,10.)*q.fill; q.leads=m.leads; q.hours=p.hours/p.dense; q.lasts=p.kind==Kind::Adobe ? 60 : p.kind==Kind::Ashlar ? 400 : 200; q.ahead=p.dryDays/365.25; have.push_back(q); }
    cells::pierced(have,c);
}
} // namespace aiverse::genesis::pieces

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
//   the form  a row need not be straight. Where the beds go up and down (slant) a row grips the next one: honeycombs, at the steepest lozenges. It costs a longer rim, more corners and
//             halves of pieces at the foot and the top. A lump need not have flat sides (bulge): that saves the smoothing and wants more mud. A stone need not be squared (fitted): less is
//             hewn away, but it is lifted and tried until it lies against its neighbours
//   the lean  over a room every row lies steeper than the last. Rubbing holds a piece up to some thirty degrees, wet mud holds a thin one to the very top, and where things weigh little a thick
//             one too; else it is propped till the ring is closed. A step in the bed holds what mud does not, and costs its making
//   the wedge a straight piece leaves an open joint on the outside of a dome. Mud fills it while the pieces are small against the radius; large ones, and those laid dry, are cut or moulded narrower
//             within
//   the hold  fingers take anything; an arm that winds round a thing slips on its corners and leaves no flat side; a pincer wants two flat sides and cuts by itself; weak twigs take little
//             things. Whoever has more hands holds the piece and spreads the mud at once
//   the eye   what is nearly as cheap is chosen by looks, and a people gives as much of its labour for that as it gives for any beauty (Taste.h)
//   the wall  a wall of dry pieces may be thinner than one of lumps that sag; it must stand up to the storm and the shaking of the place
//
// Labour of the hands is set by what was measured on the Earth (docs/pieces.md); all else follows from the stuff, the body and the weather. No engine, no files.
#include "Cells.h"

namespace aiverse::genesis::pieces {
using cells::Hands; using cells::Site; using cells::Stuff; using fabric::Kind;

/// What is asked: a stuff, those who work it, the place.
struct Task {
    double c=.38, tall=1.7, load=20, g=9.81, storm=600, quake=.06, warmC=15, seasonC=9, dryness=.5, rainMm=700;      // storm: Pa; load: kg one of them carries all day
    double fuel=.1, hotK=0, fineM=3e-3, rock=1, liftKg=0, needM3=15; bool straw=false, frames=true; int limbs=2; std::uint8_t hold=0; double arm=.7, charm=0, curvy=.5, curve=0; lithos::Walls walls{};      // fuel: hours a megajoule; rock: how many times faster than bare hands they cut it; liftKg: by machine; needM3: matter in one house; frames: something stiff to make a frame of; limbs, hold, arm, charm, curvy: as cells::Hands has them; curve: metres of the radius if it is for a dome or a vault, 0 for a wall
    static Task of(const Site& s, const Hands& h, double c) {
        Task t; const auto& p=s.place; t.walls=p.walls; t.c=c; t.tall=s.body.heightM; t.load=std::max(s.body.loadKg,.5); t.g=p.gravity; t.storm=.5*p.airDense*p.stormMps*p.stormMps*1.2; t.quake=p.quake; t.warmC=p.warmC; t.seasonC=p.seasonC; t.rainMm=p.rainMm; t.dryness=1-.8*cells::ramp(150,2300,p.rainMm);
        t.fuel=h.hotHours>=0 ? h.hotHours : s.time.fuelHours; t.hotK=h.hotK>=0 ? h.hotK : !h.fire ? 0 : h.heat>=5 ? 1750 : h.heat>=1 ? 1100 : 0; t.fineM=std::max(h.fineM,1e-4); t.rock=std::max(1.,h.rock*s.time.byHand(.6)); t.liftKg=h.liftKg; t.limbs=std::max(1,h.limbs); t.hold=h.hold; t.arm=h.armM>0 ? h.armM : .412*t.tall;      // Cells.h counts the hours of bare hands dearer already; not twice
        t.needM3=3*t.tall*t.tall*t.tall; t.straw=h.plants; t.frames=h.frames && (h.trees || h.plants || h.stone); t.charm=h.charm; t.curvy=h.curvy; return t; }
};
/// A piece and the wall of it. a along the wall, b across, h high, metres. off: how untrue it is; joint: metres; crew: how many lift one; thick: metres of wall. slant: how steep the beds go up and down, 0 straight rows; h is from row to row; bulge: 0 flat sides, 1 round ones; fitted: not squared but tried against its neighbours; taper: share by which it is narrower within a dome than without; locks: a step in its bed that the next one cannot slide over; leans: how steep a bed may be, radians, before one just laid slides off and has to be propped.
struct Piece {
    Kind kind=Kind::Adobe; double a=0, b=0, h=0, off=0, joint=0, thick=0, kg=0; int crew=1; bool framed=false, machine=false, fitted=false; double pace=1, slant=0, bulge=0, taper=0, leans=0; bool locks=false;
    double hours=0, make=0, fire=0, set=0, lost=0, dryDays=0;      // hours: a m3 of wall, all together; make, fire, set: its parts; lost: share that breaks; pace: of drying, under mats slower than in the wind
    double press=0, pull=0, stiff=0, dense=0, worth=0;             // Pa, GPa, kg/m3 of the wall; worth: labour it is chosen by, the less the better
    bool any() const { return hours>0; }
    /// How far a row goes into the next one, metres.
    double tooth() const { return std::min(h,.5*a*slant); }
    /// What a scene lays (mass::Pieces::shape): 0 straight rows, 1 honeycombs, 3 stones as they came, 4 lozenges, 6 cushions.
    int shape() const { return fitted ? 3 : bulge>.4 ? 6 : tooth()<=.12*h ? 0 : tooth()<.85*h ? 1 : 4; }
};

namespace detail {
using cells::ramp;
inline double sq(double v) { return v*v; }
// GIVEN(piece-hold): how much longer an arm that winds round, a pincer or twigs take over a thing by its form, over a flat side and over a cut, how wide each of them opens, how easily a corner
// chips and how often a stone is tried before it lies; guessed from what each of them can do, to come out of the limbs themselves (Goods.h, Devise.h).
struct Hold { double round, flat, bulge, smooth, cut, span, bears; };      // round: slower on what has corners; flat: metres it opens for one arm length, for a piece it can take at all; bulge: slower on what has no flat sides; smooth, cut: slower or quicker; span: what one of them takes, in arm lengths; bears: share of the load they manage
inline constexpr std::array<Hold,4> kHolds{{{0,9,0,1,1,.18,1},{2.2,9,-.2,2.5,1.3,.25,.9},{0,.45,1,3,.4,.3,1},{.5,9,-.1,1.4,1.5,.12,.45}}};
/// How round a wall of them looks: 0 straight lines, 1 cushions.
inline double looks(const Piece& p) { return p.fitted ? .7 : std::max(p.bulge,.75*std::min(1.,p.slant/.5)*(p.shape()==4 ? .5 : 1)); }
inline constexpr double kChip=.01, kTries=4, kRub=.6, kYield=1500, kSplit=.4;      // kYield: Pa, wet clay flows under more; kSplit: work on a side along which the stone splits by itself
/// Slower than fingers with a piece: 0: it cannot be held. The best of two ways to take it, round its face or round its end.
inline double grasps(const Task& t, const Piece& p) { const auto& q=kHolds[std::size_t(t.hold&3)]; if (std::min(p.b,p.a)>q.flat*t.arm) return 0; const double e=p.h-p.tooth(), rim=2*e+2*p.a*std::sqrt(1+sq(p.tooth()/(.5*p.a))), side=2*(p.b+p.h); const double round=std::max(12.566*p.a*p.h/sq(rim),12.566*p.b*p.h/sq(side)); return 1+q.round*(1-round)*(1-p.bulge)+q.bulge*p.bulge; }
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
// GIVEN(piece-lean): what fresh mud holds, Pa: bricks of 24 x 12 x 4 to 4.5 cm stick to it up to the crown of a vault without centring (La Voute Nubienne, technical rules v3; Auroville Earth Institute), so it
// bears the weight of 4.5 cm of dried mud; snow freezes to snow, blocks of 40 cm are laid round a snow house without props. The widest joint, and what a square metre of props costs against laying it.
inline constexpr double kStick=800, kFreeze=1400, kWide=.04, kProp=1.6;
/// How thick a dome of that radius has to be, so that it does not buckle.
inline double least(Kind k, double radius) { return 2*radius/(k==Kind::Fired ? 28 : k==Kind::Concrete ? 70 : k==Kind::Ashlar ? 9 : k==Kind::Adobe ? 14 : 16); }
/// How steep the bed under it may be before it slides: rubbing, then what the mud holds, then a step that lets it only tip over.
inline double leans(const Task& t, const Piece& p, double dense) { const double rub=dmath::atan2(kRub,1.), w=dense*t.g*p.h, holds=p.kind==Kind::Turf ? 0 : p.kind==Kind::Ice ? kFreeze : kStick, q=std::min(1.,holds/w*dmath::cos(rub)), up=rub+dmath::atan2(q,std::sqrt(std::max(0.,1-q*q))); return std::min(1.5708,p.locks ? std::max(up,dmath::atan2(p.b,p.h)) : up); }
/// All about one way to do it. false: it cannot be.
inline bool weigh(const Task& t, Piece& p) {
    const bool mud=p.kind==Kind::Adobe || p.kind==Kind::Fired, stone=p.kind==Kind::Ashlar, cut=p.kind==Kind::Turf || p.kind==Kind::Ice; const auto m=lithos::of(t.walls,stone ? Kind::Hewn : p.kind), clay=lithos::of(t.walls,Kind::Cob); if (!t.walls[std::size_t(p.kind)].there) return false;
    double dense=m.dense, press=m.press*1e6, pull=m.pull*1e6, stiff=m.stiff; if (p.kind==Kind::Ice) { dense=330; press=5e4; pull=2e4; stiff=.05; }
    const double tooth=p.tooth(), tilt=tooth/(.5*p.a), rim=2*(p.h-tooth)+2*p.a*std::sqrt(1+tilt*tilt), solid=1-.35*p.bulge, v=p.a*p.b*p.h*solid; p.kg=v*dense; const double wet=mud ? 1+kWater : 1; const auto& by=kHolds[std::size_t(t.hold&3)]; const double slow=grasps(t,p); if (slow<=0 || (p.machine ? p.kg>t.liftKg : p.kg*wet/p.crew>1.6*t.load*by.bears)) return false;
    if (p.kind==Kind::Turf && (tooth>0 ? p.b : std::min(p.b,p.h))>kRoots) return false;
    // Held at its ends and set down hard, three times its weight; what is cut or raw is weakest when it is moved.
    if (.75*dense*t.g*3*sq(p.a)/p.h>pull) return false;
    const double face=p.a*p.h, faces=2*face+rim*p.b-(tooth>0 ? face : p.a*p.b), r=v/faces; const bool oneHand=!p.machine && p.crew==1 && ((std::min(p.b,p.h)<=by.span*t.arm && p.kg<=.2*t.load*by.bears) || t.limbs>2*p.crew);
    // ---- making it
    double one=0, sound=1, each=0; p.dryDays=0; p.fire=0; if (mud) {
        const double shrink=t.straw ? kStraw : kShrink; if (airs(t)<=1e-6) return false;
        // Fresh from the hand it must not flow apart. A straight one is made lying, as deep as it is high; one with teeth can only be pressed through its face, as deep as the wall is thick.
        if ((tooth>0 ? p.b : std::min(p.h,p.b))>2*kYield/(1900*t.g)) return false; p.dryDays=2*r*1700*kWater/(airs(t)*p.pace)/86400; const double rain=t.rainMm/365*p.dryDays*.25; sound=(1-tears(t,r,p.pace))*dmath::exp(-rain/60);       // a mat over them keeps most of it off
        p.off=p.framed ? std::max(t.fineM*.5,.02*shrink*p.a+.001) : .05*std::max(p.a,p.b)+.004; one=(kFrame+kPress*p.kg)*std::sqrt(2./std::min(t.limbs,6))/3600+(p.framed ? 0 : kSmooth*by.smooth*sq(1-p.bulge)*faces/3600)+(1-p.pace)*p.a*p.b*.15; if (p.framed) each=(3+20*p.a*p.b)*rim/(2*(p.a+p.h))*(tooth>0 ? 1.5 : 1)*(p.taper>0 ? 1.4 : 1)*(p.locks ? 1.4 : 1)/std::max(t.needM3/v,1.)/2;      // a frame serves for two houses
        if (p.kind==Kind::Fired) { const double deep=r/kBurn; sound*=.95*dmath::exp(-dmath::pow(deep,4.)); p.fire=m.making*(1+deep*deep)*dense*t.fuel; p.off+=.002*p.a/.25; }
    } else if (stone) { // Stone splits in flat sheets: the beds of straight rows come so, of what has teeth only its face. The ends of straight rows carry nothing and are left half rough.
        const double faces_=tooth>0 || p.fitted || p.taper>0 || p.locks ? rim*p.b*(p.locks ? 1.15 : 1)+kSplit*face : p.h*p.b+kSplit*2*p.a*p.b+face, fine=dmath::pow(p.off/.015,-.9); one=(faces_*kFace*fine+14*8*v*(p.fitted ? .75 : 1))*t.walls[std::size_t(Kind::Hewn)].hours/t.rock+(p.fitted ? kTries*(p.machine ? .15+.1*p.kg/std::max(t.liftKg,1.) : handled(t,p.kg,p.crew,false)*slow) : 0); sound=.92; }      // the hours of stone hammers; loosened along its cracks first
    else if (cut) { p.off=.012+.02*p.a; one=(faces*90*by.cut*(tooth>0 ? 1.3 : 1)+20)/3600; sound=.95; }
    else { p.off=std::max(t.fineM*.5,.001); one=(kFrame+kPress*p.kg*.5)/3600; each=(4+25*p.a*p.b)/std::max(t.needM3/v,1.)/2; sound=.98; }
    { const double up=dmath::atan2(tilt,1.)/1.5708, chips=tooth<=0 ? 4 : 2*dmath::pow(1-up,-3.)*.125+(p.h-tooth>.05*p.h ? 4*dmath::pow(1+up,-3.) : 2*dmath::pow(2*up,-3.)); if (p.locks) sound*=p.kind==Kind::Adobe ? .8 : .92; sound*=dmath::exp(-kChip*(chips-4)*(1-p.bulge)-dmath::pow(p.a/(p.h*kSlim),4.)); } if (sound<.2) return false; p.lost=1-sound;
    // ---- the wall
    p.joint=cut ? 0 : p.off<.0012 ? .001 : .003+kFill*(1-.8*p.bulge)*p.off;       // a cushion is set where it is highest, and nests in the row below
    const double opens=t.curve>0 && p.taper<=0 ? .5*p.thick/t.curve : 0; if (p.joint+2*opens*std::max(p.a,p.h)>kWide) return false; if (opens>0 && p.joint<=.001) return false;      // dry ones have nothing to fill the gap with
    const double cell=(p.a+p.joint+opens*p.a)*(p.b+(p.thick>p.b*1.2 ? p.joint : 0))*(p.h+p.joint+opens*p.h), full=v/cell; if (full<.45) return false; const double many=1/cell, bed=.5*rim*p.b, loose=p.joint+opens*p.h+.15*p.bulge*std::min(p.h,p.b); p.leans=leans(t,p,dense);
    p.make=many*(one/sound+each); p.fire/=sound; p.fire*=full; p.set=many*((p.machine ? .15+.1*p.kg/std::max(t.liftKg,1.) : handled(t,p.kg/by.bears,p.crew,oneHand)*by.bears*slow)+bed*120/3600); if (p.bulge>0) { const double lump=.4*t.load; p.set+=(1-solid)*1700*(1+kWater)*handled(t,lump,1,false)/lump; } if (tooth>0) { const double half=.75*tooth/(1.35*t.tall); p.make*=1+half; p.set*=1+half; } /* halves at the foot and the top */ p.hours=p.make+p.fire+p.set+(mud || p.kind==Kind::Concrete ? dense*m.hours*.25+(mud ? 0 : dense*m.making*t.fuel) : 0);
    const bool lime=p.kind==Kind::Concrete; const double mudPress=(lime ? 8 : clay.press)*1e6, mudPull=(lime ? 1 : clay.pull)*1e6, mudStiff=lime ? 10 : clay.stiff; p.dense=dense*full+(cut ? 0 : 1700*(1-full));
    // Without mud nothing but the weight of a metre above rubs one piece on the other.
    if (cut) { p.press=press; p.pull=pull; p.stiff=stiff; } else { p.press=bears(press,pull,stiff,mudPress,mudStiff,loose,p.h)/(1+sq(std::max(0.,tilt-kRub))); const double holds=p.joint<=.001 && !lime ? .7*dense*t.g : kHold*std::min(mudPull,pull)*(1-.5*p.bulge)/(1+sq(p.joint/kBed)), leans=p.fitted ? .45 : tilt+.3*p.bulge, grip=dense*t.g*((kRub+leans)/std::max(.15,1-kRub*leans)-kRub), along=std::min(.5*pull,(holds+grip)*(p.thick>p.b*1.2 ? p.b : p.a)/p.h);      // to part, the rows would have to climb over one another with a metre of wall on them
         p.pull=std::sqrt(holds*std::max(along,holds)); p.stiff=1/((1-loose/(p.h+loose))/stiff+loose/(p.h+loose)/mudStiff); }
    // A dome bears its own weight by being bent; it must not be too thin for its span (the same shares as in Hollows.h).
    if (t.curve>0) return p.thick>=least(p.kind,t.curve)*.999 && 3*p.dense*t.g*t.curve<=p.press;
    if (cut) return true;
    // Does a wall so thick stand, as high as they are and a third more, held at its sides by others? Storm and shaking bend it, its weight holds it down.
    const double H=1.35*t.tall, push=t.storm+t.quake*p.dense*t.g*p.thick, bend=push*H*H/8, holds=sq(p.thick)/6*(p.pull+.5*p.dense*t.g*H); if (bend*1.5>holds || H/p.thick>22 || 3*p.dense*t.g*H>p.press) return false;
    // Beds steeper than what lies on them rubs push the wall apart along its length.
    return tilt<=kRub || 3*p.dense*t.g*H*(tilt-kRub)/(1+kRub*tilt)<=p.pull;
}
/// The best size of a stuff. whole: for a wall as thick as a cell, and by labour for what it holds rather than for a wall that just stands.
inline Piece best(const Task& t, Kind kind, bool whole) {
    Piece top; top.worth=1e300; const double lo=.04, up=std::min(1.6,4*t.c); constexpr int n=17; static thread_local std::array<double,n> size; for (int i=0;i<n;++i) size[std::size_t(i)]=lo*dmath::pow(up/lo,double(i)/(n-1));
    const bool stone=kind==Kind::Ashlar, mud=kind==Kind::Adobe || kind==Kind::Fired, cut=kind==Kind::Turf || kind==Kind::Ice; /* rows of cut sod and snow grow together, so they need none across */ const double slants[3]{.2887,.5774,1}; const double offs[3]{.012,.005,.0011}; const int crews[4]{1,2,4,8};
    for (double b:size) { if (b>std::max(t.c,t.curve>0 ? least(kind,t.curve) : 0)*1.0001) break; for (int rows=1;rows<=(t.curve>0 ? 3 : whole ? 6 : 1);++rows) { double B=b, W=rows*b; if (t.curve>0) { const double wants=least(kind,t.curve); if (rows>1 && W<wants*.75) continue; if (W<wants) B=(W=wants)/rows; if (rows>1 && W>wants*1.4) continue; }      /* rings one over the other */ if (whole && !(t.curve>0)) { if (W>t.c || W<t.c*.72) continue; B=t.c/rows*.97; W=t.c; } for (int s=0;s<(rows>1 && !(t.curve>0) ? 2 : n);++s) { double a=size[std::size_t(s)]; if (rows>1 && !(t.curve>0)) a=(s+2)*B+(s+1)*.01; if (a<B*(t.curve>0 ? .4 : .999) || a>B*6 || a>up) continue; for (double h:size) { if (h>B*1.3 && h>a) break; if (h>a*1.2) break;
        for (int o=0;o<(stone ? 3 : 1);++o) for (int f=0;f<(stone || kind==Kind::Turf || kind==Kind::Ice ? 1 : t.frames ? 2 : 1);++f) for (int q=0;q<5;++q) for (int w=0;w<(kind==Kind::Adobe || kind==Kind::Fired ? 3 : 1);++w) { for (int y=0;y<(t.curve>0 ? 4 : 1);++y) for (int z=0;z<(stone ? 5 : 4)+(mud && f==0 ? 2 : 0);++z) { Piece p; const int soft=z-(stone ? 5 : 4); if (z==4 && stone) p.fitted=true; else if (soft>=0) p.bulge=.5*(soft+1); else if (z) { p.slant=slants[z-1]; if ((rows>1 && !cut && !(t.curve>0)) || .5*a*p.slant>h) p.slant=z==3 && (rows==1 || cut || t.curve>0) ? 2*h/a : -1; if (p.slant<0) continue; } p.pace=w==0 ? 1 : w==1 ? .4 : .15; p.kind=kind; p.a=a; p.b=B; p.h=h; p.thick=W; p.off=offs[o]; if (stone && p.off<t.fineM*.5) continue; p.framed=f==1; p.taper=y&1 ? W/t.curve : 0; p.locks=y>1; if (y && ((mud && !p.framed) || cut)) continue; if (q==4) { if (t.liftKg<4*t.load) continue; p.machine=true; } else p.crew=crews[q]; if (!weigh(t,p)) continue; p.worth=(t.curve>0 ? p.hours*p.thick+(1-p.leans/1.5708)*(kProp+p.hours*p.thick) : whole ? p.hours/std::sqrt(p.pull) : p.hours*p.thick)*(1-t.charm/(1+sq((looks(p)-t.curvy)/.35))); if (p.worth<top.worth) top=p; }} } } } }
    return top.any() ? top : Piece{};
}
} // namespace detail

/// The best piece for a dome or a vault of that radius, metres. Its worth is hours for a square metre with its props: whoever looks for a form (Shells.h, Hollows.h) asks for the radius it tries.
inline Piece vault(Task t, Kind kind, double radius) { t.curve=radius; return detail::best(t,kind,false); }
/// What they could put together, two walls of each stuff: the cheapest that stands, and one as thick as a cell that holds the most for its labour.
inline std::vector<Piece> ways(const Task& t, bool soil, bool stone, bool turf, bool ice) {
    std::vector<Piece> o; const auto add=[&](Kind k) { const auto thin=detail::best(t,k,false), full=detail::best(t,k,true); if (thin.any() && thin.thick<.9*t.c && (!full.any() || thin.hours*thin.thick<full.hours*t.c)) o.push_back(thin); if (full.any()) o.push_back(full); };
    if (soil) { add(Kind::Adobe); if (t.hotK>=1000 && t.fuel<1e3) add(Kind::Fired); } if (stone) add(Kind::Ashlar); if (t.hotK>=1700 && t.fuel<1e3) add(Kind::Concrete);
    // One more for what is over their heads, if those of the walls would have to be propped there: for a dome they can just stand in.
    for (auto k:{Kind::Adobe,Kind::Fired}) { double most=-1; for (const auto& p:o) if (p.kind==k) most=std::max(most,p.leans); if (most<0 || most>1.4) continue; const auto p=vault(t,k,1.2*t.tall); if (p.any() && p.leans>most+.1 && p.thick<=1.05*t.c) o.push_back(p); }
    if (turf) if (auto p=detail::best(t,Kind::Turf,true);p.any()) o.push_back(p); if (ice) if (auto p=detail::best(t,Kind::Ice,true);p.any()) o.push_back(p); return o;
}
/// Adds them to what the people of the site can put down. Turf and snow are there already and learn how large their pieces are. Burnt clay is there only in pieces: a wall of it does not go into a fire.
inline void lay(Site& s, const Hands& h, double c) {
    const Task t=Task::of(s,h,c); const bool soil=s.place.soilM>.2 && s.soil!=dig::Kind::Sand && s.soil!=dig::Kind::Rock && s.soil!=dig::Kind::Ice; auto& have=s.have; have.resize(std::size_t(cells::plain(have))); /* the gaps come anew, for these stuffs too */ std::erase_if(have,[](const Stuff& q) { return q.kind==Kind::Fired; });
    // Earth laid wet: it is held by what lies under it, shrinks and cracks, less with straw in it; and each layer must dry a little before it bears the next.
    // It is brought in lumps by the same hands that bring the pieces, and with its water.
    const double air=detail::airs(t); for (auto& q:have) if (!q.own && q.kind==Kind::Cob) { const double lump=std::min(t.load*.4,q.dense*c*c*c); q.hours=.25*fabric::kPhysics[std::size_t(Kind::Cob)].hours+(1+detail::kWater)*detail::handled(t,lump,1,false)/lump; q.pull*=t.straw ? .3 : .1; q.sets=air>1e-6 ? .3*.5*c*1700*detail::kWater/air/3.156e7 : 1; }
    const auto all=ways(t,soil,h.stone,h.plants,h.ice); for (const auto& p:all) { const std::array<float,5> size{float(p.a),float(p.b),float(p.h),float(p.joint),float(p.off)}; const std::array<float,4> form{float(p.shape()),float(dmath::atan2(p.tooth(),.5*p.a)*57.2958),float(p.bulge),float(p.taper)};
        if (p.kind==Kind::Turf || p.kind==Kind::Ice) { for (auto& q:have) if (q.kind==p.kind && !q.own && (p.kind!=Kind::Ice || q.dense<600)) { q.piece=size; q.shaped=form; q.leans=p.leans; } continue; }
        const auto& m=fabric::kPhysics[std::size_t(p.kind)]; Stuff q; q.kind=p.kind; q.piece=size; q.shaped=form; q.leans=p.leans; q.thick=std::min(p.thick,c); q.fill=q.thick/c; const double thin=q.fill<.6 ? .5 : 1; q.dense=p.dense*q.fill; q.press=p.press*q.fill*thin; q.pull=p.pull*q.fill*thin; q.stiff=std::clamp(p.stiff,.05,10.)*q.fill; q.leads=m.leads; q.hours=p.hours/p.dense; q.lasts=p.kind==Kind::Adobe ? 60 : p.kind==Kind::Ashlar ? 400 : 200; q.ahead=p.dryDays/365.25; have.push_back(q); }
    cells::pierced(have,c);
}
} // namespace aiverse::genesis::pieces

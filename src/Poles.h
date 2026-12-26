#pragma once
// GENESIS, what is long and thin: how long and how thick it grows or is rolled on that planet, what cuts it, what one pole costs, what it bears when it is bent,
// pulled and pressed, and when a long one bends away. And what lies on poles as a sheet: how far it reaches between them, how much rain it lets by at a slope, what
// snow and wind do to it. No house in here, no roof and no truss: those come out of src/Frames.h, which only asks these numbers.
//
//   const auto tools=poles::tools(hands,time,body);                // hours to cut across the grain and along it; what breaks over a knee
//   const auto rods=poles::rods(hands,place,time,tools);           // what there is to reach across the air with
//   const auto skins=poles::skins(hands,place,time,tools,c);       // what there is to lie on it
//   const auto d=poles::deck(1500,3.2,rods,skins,place,time,body);  // a loaded floor over 3.2 metres: weight, labour, depth, and how its beams lie (src/Rooms.h)
//
// Strength is that of src/Fabric.h with the margin of src/Cells.h, a half more. Rough: a pole is round and even, a joint carries what the pole carries, nothing creeps.
#include "Cells.h"
#include "Woods.h"

namespace aiverse::genesis::poles {
using cells::Hands; using cells::Kind; using fabric::kPhysics; using shelter::Body; using shelter::Place; using shelter::Time; using shelter::kPi;
inline constexpr double kMargin=1.5;
inline double ramp(double a, double b, double v) { return cells::ramp(a,b,v); }

/// cut: hours for a square metre of wood across the grain in a trunk a metre thick, thinner ones less (an axe takes a notch half as wide as the trunk); saw: for a square metre, however thick, 0: they have none; snap: Nm they break over a knee.
struct Tools { double cut=0, saw=0, snap=0; bool edge=false, metal=false; };
// GIVEN(edge): a cubic metre of chips takes 35 MJ with an edge of stone, 10 MJ with one of metal, by trees felled with both on the Earth; the metal is there where an oven holds 1350 K. To come out of the edges of Devise.h.
inline Tools tools(const Hands& h, const Time& t, const Body& b) {
    Tools o; o.edge=h.stone; o.metal=h.hotK>=0 ? h.hotK>=1350 : h.heat>=3; o.edge=o.edge || o.metal; const double watt=60*b.kg/65; o.snap=.5*b.kg*9.81*1.; if (!o.edge) return o;
    o.cut=(o.metal ? 10e6 : 35e6)*.5/watt/3600*t.byHand(t.lifts ? .95 : .5); if (o.metal) o.saw=10e6*.003/watt/3600*t.byHand(t.lifts ? .95 : .6)*2; return o;        // a saw takes three millimetres and half of the work goes into the teeth
}
/// Hours to cut a pole of that thickness through once.
inline double through(const Tools& t, double d) { const double a=kPi*d*d/4, axe=t.cut*a*d; return t.saw>0 ? std::min(axe,t.saw*a) : axe; }

/// The tallest plant of a place as it stands: m high, m thick at the foot, and its wood: kg/m3, Pa pulled, pressed and stiff.
struct Trunk { double tall=0, foot=0, dense=550, pull=0, press=0, stiff=0; };
/// A tree stands by itself: one as tall as that on a foot as thick as that must be so stiff, or it would bend away under its own weight (Greenhill, 1881), and trees keep about a tenth
/// of the weight that would do it. So how stiff and strong the wood is follows from the shape of what grows there; ours comes out at 10 GPa.
// GIVEN(wood): 550 kg/m3 where nobody says what the wood is (Place::timber, Lumber.h). How tall and thick is woods::tallest().
inline Trunk trunk(const Place& p, double light=1) {
    Trunk o; const auto grows=woods::tallest(p,light); o.tall=grows.tall; o.foot=grows.foot; if (o.tall<=0) return o; if (p.timber) { const auto q=p.of(Kind::Timber); o.dense=q.dense; o.pull=q.pull*1e6; o.press=q.press*1e6; o.stiff=q.stiff*1e9; return o; }
    const double q=o.tall/.79; o.stiff=std::clamp(11*o.dense*p.gravity*q*q*q/(o.foot*o.foot),2e9,2.5e10); const auto E=kPhysics[std::size_t(Kind::Timber)]; o.pull=E.pull*1e6*o.stiff/1e10; o.press=E.press*1e6*o.stiff/1e10; return o;
}
/// Something long. most: the longest piece, m; slim: how many times longer than thick it may be as it comes; wide: the thickest; wall: of a tube against its width, 0 for a full one; tied: many thin ones held together by cords; hours: for a kilogram, besides the cutting.
struct Rod { Kind kind=Kind::Timber; double most=0, slim=60, wide=.3, thin=.03, wall=0, dense=0, pull=0, press=0, stiff=0, lasts=30, hours=0; bool tied=false;
    double area(double d) const { return wall>0 ? kPi*d*d*wall*(1-wall) : kPi*d*d/4; } double bends(double d) const { return wall>0 ? kPi*d*d*d*d*wall*(1-wall)*(1-2*wall+2*wall*wall)/8 : kPi*d*d*d*d/64; }      // second moment
    double thick(double L) const { return std::max(thin,L/slim); } };
inline std::vector<Rod> rods(const Hands& h, const Place& p, const Time& t, const Tools& w, double light=1) {
    std::vector<Rod> o; const double G=std::max(.05,p.gravity/9.81); const auto add=[&](Kind k, double most, double slim, double wide, double thin, double wall, double lasts) { const auto q=p.of(k); Rod r; r.kind=k; r.most=most; r.slim=slim; r.wide=wide; r.thin=thin; r.wall=wall; r.dense=q.dense; r.pull=q.pull*1e6; r.press=q.press*1e6; r.stiff=q.stiff*1e9; r.lasts=lasts; o.push_back(r); };
    if (h.trees) { const auto w_=trunk(p,light); add(Kind::Timber,woods::stem(p,light),90,w_.foot*.85,.025,0,40); auto& r=o.back(); r.dense=w_.dense; r.pull=w_.pull; r.press=w_.press; r.stiff=w_.stiff; if (p.hollow>.1) { r.wall=(1-std::min(p.hollow,.95))/2; r.press=std::min(r.press,.067*r.stiff*2*r.wall); /* a thin pipe folds before it breaks (Brazier 1927) */ } if (p.ribs) { r.wide=std::min(.045,w_.foot*.2); r.slim=70; }
        if (!w.edge) { r.wide=std::min(r.wide,dmath::pow(32*w.snap/(kPi*4e7),1/3.)); r.most=std::min(r.most,r.wide*r.slim); } if (r.wide<r.thin*1.2) o.pop_back(); }      // half of a trunk is straight, young ones are ninety times longer than thick; who has no edge has only what he can break
    // Stalks tied into a bundle: any thickness, as long as the stalks overlap. Half of it is air, and cords give before stalks do.
    if (h.plants && p.grow>.03) { add(Kind::Reed,5/std::sqrt(G)*(.4+.6*ramp(100,900,p.rainMm)),45,.35,.05,0,12); auto& r=o.back(); r.dense*=.55; r.pull*=.12; r.press*=.12; r.stiff*=.15; r.tied=true; r.hours=p.of(Kind::Reed).hours; }
    // Metal is drawn into tubes and shapes: a twentieth of its width is matter.
    if (h.hotK>=0 ? h.hotK>=1800 : h.heat>=5) { add(Kind::Metal,12,120,.5,.03,.05,60); auto& q=o.back(); const double MJ=h.hotHours>=0 ? h.hotHours : t.fuelHours<shelter::kNone ? t.fuelHours : 1e3; if (MJ<1e2) q.hours=p.of(Kind::Metal).hours*t.byHand(.9)+p.of(Kind::Metal).making*MJ; else o.pop_back(); }
    return o;
}
/// Hours for what one carries home from where it grows or is made, a kilogram. Wood and stalks stand as far off as those who live there have left them (Woods.h).
inline double fetch(const Time& t, const Body& B, Kind k=Kind::Cob) { const double km=std::max(t.haulKm,k==Kind::Timber ? t.woodKm : k==Kind::Reed || k==Kind::Thatch || k==Kind::Woven ? t.stalkKm : 0); return woods::carry(t,B,km); }
/// Who moves on takes along what is lighter to carry for a day than to make again, by the rule of src/Cells.h: hours for one camp of what costs `anew` and lasts so long.
inline double brought(double anew, double kg, double life, const Time& t, const Body& B) { if (t.stay>=2) return anew; const double load=t.carryHours>0 ? 20*t.carryHours/1000*t.hand : 2e4/(B.walkMps*3600*B.loadKg); return std::min(anew,kg*load+anew*std::max(t.stay,.003)/std::max(life,.1)+.1*anew); }
/// What burns is wanted for the fire, but only where little grows does taking a trunk leave somebody without: hours a kilogram.
inline double missed(Kind k, const Place& p, const Time& t) { const bool burns=k==Kind::Timber || k==Kind::Reed || k==Kind::Thatch || k==Kind::Woven; return burns && t.fuelHours<1e3 ? 2.25*t.fuelHours*(1-std::min(1.,p.grow*1.2)) : 0; }
/// Hours for one piece in its place: felled, cut to length, stripped, carried, raised. Joints are counted where they are.
inline double piece(const Rod& r, double d, double L, double up, const Place& p, const Time& t, const Tools& w, const Body& B) {
    const double kg=r.dense*r.area(d)*L; double h=kg*(r.hours*(r.kind==Kind::Metal ? 1 : t.byHand(.5))+fetch(t,B,r.kind)+missed(r.kind,p,t))+kg*p.gravity*std::max(0.,up)/(75*.25*3600)*t.byHand(.7)+(.05+.02*L)*t.byHand(.6);
    if (r.kind==Kind::Timber) h+=(w.edge ? 2*through(w,d) : .1)+.08*kPi*d*L*t.byHand(.6); return h;
}
/// Hours for two poles that hold on to each other: a lashing, or a notch and a peg; thick ones take longer.
// GIVEN(joint): a tenth of an hour and one and a half for every metre of thickness; by the cords and pins of the people.
inline double joint(double d, const Time& t) { return (.1+1.5*d)*t.byHand(.5); }

/// How water leaves a sheet: Runs: between stalks, along them; Laps: over pieces that lie over one another; Soaks: into it, and dries out later.
enum class Sheds : std::uint8_t { Runs, Laps, Soaks };
/// A sheet. alone: it stands by itself and wants no poles; its thickness then is what holds it. up: m of a piece along the fall. air: share of wind it lets by. pull: Pa for its bending between poles.
struct Skin { Kind kind=Kind::Thatch; double thick=.2, up=1, dense=130, leads=.06, hours=1, lasts=12, pull=0, press=0, stiff=0, air=0, shows=0; Sheds sheds=Sheds::Runs; bool alone=false, soft=false; double holds=90; };      // holds: degrees it lies on without sliding down; hours: a square metre in place, carried there, not raised
inline std::vector<Skin> skins(const Hands& h, const Place& p, const Time& t, const Tools& w, const Body& B, const std::vector<Rod>& rods) {
    std::vector<Skin> o; const double haul=fetch(t,B); const auto add=[&](Kind k, double thick, Sheds s, double up, double air, double lasts, double own=0) -> Skin& { const auto q=p.of(k); Skin m; m.kind=k; m.thick=thick; m.sheds=s; m.up=up; m.air=air; m.lasts=lasts; m.dense=q.dense; m.leads=q.leads; m.pull=q.pull*1e6; m.press=q.press*1e6; m.stiff=q.stiff*1e9; const double kg=q.dense*thick; const bool earth=k==Kind::Cob || k==Kind::Turf; m.hours=own>0 ? own : kg*q.hours*t.byHand(.6); if (k==Kind::Turf) { const double open=std::max(.15,1-p.trees); m.hours=m.hours/open+kg*haul*(1/open-1); } m.hours+=kg*((earth ? 0 : fetch(t,B,k))+missed(k,p,t))+.15*t.byHand(.7); /* sods are cut from meadows, and under trees there are few */ if (earth) { m.pull*=.05; m.holds=k==Kind::Turf ? 45 : 35; } o.push_back(m); return o.back(); };
    const Rod* tree=nullptr; for (const auto& r:rods) if (r.kind==Kind::Timber) tree=&r;
    if (h.plants) { for (double q:{.12,.2,.32}) add(Kind::Thatch,q,Sheds::Runs,1.2,.04,12).pull*=.6; add(Kind::Woven,.02,Sheds::Laps,1.5,.3,10); auto& m=add(Kind::Woven,.06,Sheds::Soaks,9,.01,20,.02*500*.3*t.byHand(.6)+.04*1600*.006*t.byHand(.6)); m.dense=1230; m.leads=.4; add(Kind::Turf,.25,Sheds::Soaks,9,0,25); }      // mats; mats smeared with clay on both sides
    // Trunks are split along the grain, a twelfth of the work of cutting through them, and what is split is smoothed; with a saw boards come thin and even.
    if (tree && w.edge) { const double split=(w.saw>0 ? std::min(w.cut*.02,w.saw) : w.cut*.02)+.25*t.byHand(.6); if (tree->wide*(tree->wall>0 ? 2*tree->wall : 1)>.12) { add(Kind::Timber,.015,Sheds::Laps,.5,.03,25,split); add(Kind::Timber,w.saw>0 ? .025 : .04,Sheds::Laps,.25,.05,40,split); } }
    if (h.wool) add(Kind::Felt,.02,Sheds::Laps,2,.02,8).soft=true; add(Kind::Hide,.004,Sheds::Laps,1.2,.02,6).soft=true;
    add(Kind::Cob,.12,Sheds::Soaks,9,0,60); add(Kind::Cob,.25,Sheds::Soaks,9,0,60);
    const auto hot=[&](double K, double level) { return h.hotK>=0 ? h.hotK>=K : h.heat>=level; }; const double MJ=h.hotHours>=0 ? h.hotHours : t.fuelHours<shelter::kNone ? t.fuelHours : 1e12; const auto fired=[&](Kind k, double kg) { return kg*(p.of(k).hours*t.byHand(.8)+p.of(k).making*MJ); };
    if (MJ<1e3) { if ((h.fire || h.hotK>0) && hot(1000,1)) add(Kind::Fired,.018,Sheds::Laps,.35,.03,200,2*fired(Kind::Fired,34)); if (hot(1800,5)) { auto& m=add(Kind::Metal,.0012,Sheds::Laps,2,.01,50,fired(Kind::Metal,9.4)*2); m.pull=1e8; m.stiff*=4; /* folded, so that it bends as a wave and not as a sheet */ } }
    // Wet earth has no pull to speak of and slides off a slope steeper than its own heap; on poles it lies on brush.
    for (auto& m:o) if (m.kind==Kind::Cob || m.kind==Kind::Turf) m.hours+=4*(p.of(Kind::Thatch).hours*t.byHand(.6)+haul);
    // What stands by itself: laid, not hung. How thick it has to be is asked of the wall, not said here.
    const auto alone=[&](Kind k, double least, double lasts, double own=0) { auto& m=add(k,least,Sheds::Soaks,9,0,lasts,own); m.alone=true; m.holds=90; m.pull=p.of(k).pull*1e6; }; alone(Kind::Cob,.25,60); if (h.stone) alone(Kind::Rubble,.35,300); if (h.plants) alone(Kind::Turf,.4,25);
    if (MJ<1e3 && (h.fire || h.hotK>0) && hot(1000,1)) alone(Kind::Fired,.12,300,fired(Kind::Fired,1900*.12));
    // Trunks laid on one another: every one is felled, cut twice and notched twice.
    if (tree && tree->wide>.12) { const double d=std::clamp(tree->wide*.6,.12,.25), L=std::min(tree->most,5.), each=(2*through(w,d)+4*joint(d,t)+.08*kPi*d*L*t.byHand(.6))/(L*d*.9); if (w.edge) { alone(Kind::Timber,d*.9,50,each); o.back().air=.02; } }
    return o;
}

// ---- weather on a slope -------------------------------------------------------------------------------------------------------------------------------
/// What a sheet has to bear. storm: Pa of wind on what stands across it; snow: Pa on level ground in the worst week of winter; drives: how high wind presses water up a slope, m; pours: m/s of rain in a shower; day: m of it in the wettest day.
struct Sky { double storm=0, snow=0, drives=0, pours=0, day=0, quake=0, g=9.81, rain=800, warm=10, season=0; };
inline Sky sky(const Place& p) {
    Sky s; s.g=p.gravity; s.rain=p.rainMm; s.warm=p.warmC; s.season=p.seasonC; s.storm=.5*p.airDense*p.stormMps*p.stormMps; s.quake=p.quake; s.drives=.5*p.airDense*p.stormMps*p.stormMps*.5/(1000*p.gravity)+.015*9.81/p.gravity; s.pours=1.4e-5*std::sqrt(std::max(p.rainMm,1.)/900); s.day=std::clamp(.05*p.rainMm,2.,160.)/1000;
    double cold=0, lies=0; for (int m=0;m<12;++m) { const double T=p.warmC-p.seasonC*dmath::cos(kPi*m/6), part=ramp(2,-2,T), melts=std::max(0.,T)*30*3; cold=std::max(0.,cold+p.rainMm/12*part-melts); lies=std::max(lies,cold); if (part>0 && lies<1) lies=std::max(lies,p.rainMm/12*part*.3); } s.snow=1.5*lies*p.gravity; return s;      // three millimetres of melt a day for a degree; the worst winter half as much again
}
/// Share of the snow that stays on a slope: it begins to slip where rubbing no longer holds it, some 30 degrees, and at 60 none stays.
inline double lies(double tilt) { return std::clamp((60-tilt)/30,0.,1.); }
/// Pressure of the wind on a sheet of that tilt, in shares of the storm; toward: cosine between the way it leans and where the wind comes from. More than 0 presses it in.
inline double blown(double tilt, double toward) { const double s=dmath::sin(tilt*kPi/180); return toward>0 ? -.7+toward*(tilt<30 ? .7*tilt/30 : .7+.8*ramp(30,60,tilt))+(1-toward)*.1*s : -.5-.2*(1-s); }
struct Shed { double leaks=0, more=1, wet=0; };      // leaks: share of the rain that comes through; more: matter for a square metre, with what lies double; wet: how long it stays wet, 0..1, what rots goes sooner
/// Rain on a sheet with that slope whose water has already run `run` metres down it.
// GIVEN(thatch): 5.6e-4 m/s along the stalks, so that water of a shower goes half through 30 cm after six metres at 45 degrees, the rule of thatchers; by the thickness of the stalks.
inline Shed shed(const Skin& m, double thick, double tilt, double run, const Sky& s) {
    const double sn=dmath::sin(tilt*kPi/180), cs=std::max(0.,dmath::cos(tilt*kPi/180)), fall=std::max(sn,1e-3); Shed o; o.wet=cs*(1-ramp(15,60,tilt))+.1;
    if (m.sheds==Sheds::Runs) { const double deep=s.pours*std::max(run,.3)*(cs+.1)/(5.6e-4*fall)/(s.g/9.81); o.leaks=ramp(.45,1.2,deep/std::max(thick,.01)); }
    else if (m.sheds==Sheds::Laps) { double lap=s.drives*(m.soft ? .3 : 1)/fall; if (m.soft && tilt<8) lap+=m.up*(1-tilt/8); const double most=.6*m.up; o.leaks=std::clamp((lap-most)/std::max(lap,1e-6),0.,1.)*.8+m.air*.3*cs; lap=std::min(lap,most); o.more=m.up/(m.up-lap); }
    else { const double takes=s.day*(cs+.12*sn)/.35; o.leaks=ramp(.5,1.3,takes/std::max(thick,.01));
        // What soaked in dries out again or drips: month by month the rain that went in against what the air takes, some 5.5 mm for every degree.
        double drips=0; for (int k=0;k<12;++k) drips+=std::max(0.,s.rain/12*(m.kind==Kind::Cob ? .6 : .95)*cs-5.5*std::max(0.,s.warm-s.season*dmath::cos(kPi*k/6)))/std::max(s.rain,1.); o.leaks=std::max(o.leaks,m.alone ? 0 : std::min(1.,drips)); } return o;
}
/// How long it lasts there against a dry place. bare: share of the rain about it that strikes it; earth is washed away, what grew rots where it stays wet.
inline double lasting(const Skin& m, double tilt, double wet, double bare, const Place& p) {
    const double rain=p.rainMm/800, warm=std::clamp((p.warmC+3)/15,.2,2.), sn=dmath::sin(tilt*kPi/180), washed=rain*bare*(1.2-.5*sn); const bool earth=m.kind==Kind::Cob || m.kind==Kind::Turf || (m.kind==Kind::Woven && m.sheds==Sheds::Soaks), grew=m.kind==Kind::Timber || m.kind==Kind::Woven || m.kind==Kind::Thatch || m.kind==Kind::Hide || m.kind==Kind::Felt || m.kind==Kind::Reed;
    double life=m.lasts; if (earth) life/=.4+1.6*washed; if (grew) life/=.5+.5*rain*warm*(bare*(.3+1.4*wet)); return std::max(life,.3);
}
/// How far a sheet reaches from pole to pole under so many Pa across it.
inline double reach(const Skin& m, double thick, double Pa) { if (m.soft) return std::clamp(8*m.pull/kMargin*thick*.08/std::max(Pa,1.),.2,1.5); const double by=std::sqrt(8*m.pull/kMargin*thick*thick/6/std::max(Pa,1.)), sag=dmath::pow(m.stiff*thick*thick*thick/12*76.8/(120*std::max(Pa,1.)),1/3.); return std::clamp(std::min(by,sag),.12,3.); }      // a skin hangs through by an eighth of a twelfth and pulls; a board bends

// ---- water that is kept -------------------------------------------------------------------------------------------------------------------------------
/// Hours for a litre at home: carried from the stream, or drawn from a well a band has dug, whichever is less.
// GIVEN(stream): where nobody says (Place::waterKm), a stream some 150 m off in a rainy land and three kilometres and more in a desert, as the rain tells; by the rivers of the map.
inline double water(const Place& p, const Time& t, const Body& B) {
    const double km=p.waterKm>=0 ? p.waterKm : .15+4*dmath::exp(-p.rainMm/220), walk=t.carryHours>0 ? km/1000*t.carryHours*t.hand : 2*km*1000/(B.walkMps*3600*B.loadKg), deep=p.waterM>=0 ? p.waterM : 1.5+25*dmath::exp(-p.rainMm/600), rocky=std::clamp((deep-p.soilM)/std::max(deep,.1),0.,1.);
    const double dig=t.digs>0 ? t.digs : 1, folk=std::max(5,t.people), own=B.kg/65*15*365*folk, well=1.3*deep*((1-rocky)*t.digSoil+rocky*t.digRock)*(1+deep/10)/dig*t.byHand(.5)/std::max(t.patience,.1)/own+(deep+1)*p.gravity/(75*.25*3600)*t.byHand(.7)+100/(B.walkMps*3600*B.loadKg); return t.stay<2 ? walk : std::min(walk,well);
}
/// Share of the rain that comes off a sheet and can be drunk.
// GIVEN(catch): nine tenths off metal, eight off tiles and boards, half off mats and thatch, which stains it, a fifth off earth, by roofs measured on the Earth; by how much a stuff soaks up.
inline double yields(const Skin& m) { switch (m.kind) { case Kind::Metal: return .9; case Kind::Fired: case Kind::Timber: return .8; case Kind::Felt: case Kind::Hide: return .7; case Kind::Cob: case Kind::Turf: return .2; case Kind::Woven: return m.sheds==Sheds::Soaks ? .2 : .5; default: return .5; } }
struct Caught { double litres=0, tank=0, work=0, worn=0, saves=0; };      // a year; tank: m3; saves: hours a year they need not go for it
/// Rain off `m2` of level ground, times what comes off the sheet, into a tank of the size that pays best, for `heads`; led there costs `work` once and `worn` a year.
// GIVEN(thirst): 15 litres a day for one of 65 kg, washing and cooking with it, as where water is carried home; by body and warmth.
// How uneven the months are the planet says (Biome.h, placeYear); where nobody has asked it, nearly twice the mean in the wettest month of dry lands and a fifth more in wet ones.
inline Caught caught(double m2, double heads, double work, double worn, const Place& p, const Time& t, const Body& B) {
    Caught best; const double drink=B.kg/65*15*365/12*heads, each=water(p,t,B), swing=p.wettest>=1 ? std::min(p.wettest-1,1.) : .2+.7*ramp(2000,400,p.rainMm), life=std::max(.1,std::min(t.patience,std::max(t.stay,.003))); if (m2<=0 || drink<=0 || t.stay<2) return best; double least=0;
    for (double V:{.2,.5,1.,2.,4.,8.,16.,32.}) { double in=V/2, used=0; for (int k=0;k<24;++k) { const double T=p.warmC-p.seasonC*dmath::cos(kPi*k/6); in=std::min(V,in+(T>0 ? m2*p.rainMm/12000*(1+swing*dmath::cos(kPi*k/6)) : 0)+0.); /* fills and is drunk from in the same month */ const double q=std::min(in,drink/1000); in-=q; if (k>=12) used+=q; }
        const double dig=V*t.digSoil/(t.digs>0 ? t.digs : 1)*t.byHand(.5)+4.8*dmath::pow(V,2/3.)*1.2*t.byHand(.6), saves=used*1000*each, net=saves-(work+dig)/life-worn-dig/25; if (net>least) { least=net; best={used*1000,V,work+dig,worn+dig/25,saves}; } }       // dug, and smeared with clay all round
    return best;
}

// ---- poles side by side --------------------------------------------------------------------------------------------------------------------------------
/// The thinnest that holds a bending moment (Nm) with a pull or press along it (N, less than 0 pressed) over L metres that nothing holds sideways, 0: none does.
inline double thick(const Rod& r, double moment, double along, double L) {
    double d=r.thick(L); const double most=std::min(r.wide,r.most>0 ? 1e9 : 0); for (int go=0;go<60;++go,d*=1.07) { if (d>most*1.0001) return 0; const double A=r.area(d), I=r.bends(d), W=2*I/d, bent=std::fabs(moment)/W, N=std::fabs(along)/A; const double bear=along<0 ? std::min(r.press,kPi*kPi*r.stiff*I/(A*L*L)/1.5) : r.pull; if (bent/std::min(r.pull,r.press)+N/bear<=1/kMargin) return d; } return 0;
}
struct Deck { bool can=false; double kgM2=0, hoursM2=0, deep=0, apart=0, beam=0; int rod=-1, skin=-1; };      // deep: m from the underside of the beams to the top; apart, beam: from beam to beam, and how thick one is
/// A level floor: beams from wall to wall over `span` metres, a sheet on them, `load` Pa of people and things. The cheapest of all rods, sheets and distances.
inline Deck deck(double load, double span, const std::vector<Rod>& rods, const std::vector<Skin>& skins, const Place& p, const Time& t, const Tools& w, const Body& B, double up=2.5) {
    Deck best; double least=1e300; for (int i=0;i<int(rods.size());++i) { const auto& r=rods[std::size_t(i)]; if (r.most<span+.2) continue;
        for (int k=0;k<int(skins.size());++k) { const auto& m=skins[std::size_t(k)]; if (m.alone || m.soft || m.sheds==Sheds::Runs || (m.kind==Kind::Woven && m.thick<.03) || m.kind==Kind::Fired) continue; const double own=m.dense*m.thick*p.gravity, far=std::min(reach(m,m.thick,load+own),1.2);
            for (double a=far;a>.1;a*=.75) { double q=(load+own)*a, d=0; for (int go=0;go<3;++go) { d=thick(r,q*span*span/8,0,span); if (d<=0) break; const double sag=5*q*(span*span*span*span)/(384*r.stiff*r.bends(d))/(span/150); if (sag>1) d*=dmath::pow(sag,.25); if (d>r.wide) { d=0; break; } q=(load+own)*a+r.dense*r.area(d)*p.gravity; } if (d<=0) continue;
                const double hours=m.hours+(piece(r,d,span+.2,up,p,t,w,B)+2*joint(d,t))/a, year=hours*(1/std::max(t.patience,.1)+1/std::max(1.,std::min(m.lasts,r.lasts)))+t.byHand(.7)*0; if (year<least) { least=year; best={true,m.dense*m.thick+r.dense*r.area(d)/a,hours,d+m.thick,a,d,i,k}; } } } }
    return best;
}
} // namespace aiverse::genesis::poles

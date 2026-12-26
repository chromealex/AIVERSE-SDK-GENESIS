// What holds a body up, how its hard cover is cut, and how many fingers it has: reckoned from pull, size, load, medium and minerals.
// A bone within the flesh, a shell round it and flesh held by its own pressure are weighed against one another in the same coin, watts.
// Sources and what is still assumed: docs/skeleton.md. Every number that was set and not measured is marked GIVEN.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::skeleton {

inline constexpr double kPi=3.14159265358979323846, kG=9.80665, kFlesh=1060;      // kFlesh: kg/m3
inline constexpr double kMuscle=2.5e5;      // Pa, what a muscle pulls with, as in Locomotion.h
inline constexpr double kHold=.064;         // W per N m of pull times length: a slow muscle of 15 W/kg that pulls with kMuscle
inline constexpr double kMatrix=29e6, kSalt=1.5e6;      // J/kg of protein or chitin; of lime laid down [Palmer 1992: 1 to 2 J/mg, a twentieth of the matrix]

/// Where it lives. Minerals: how easily the body gets them, 1 as on Earth.
struct Place { double g=kG, fluid=1.2, lime=1, phosphate=1, hunter=150; };      // hunter: kg, the largest beast that eats others here; 0: nobody does. lime, phosphate: Salts.h
inline double weighs(const Place& p, double dense=kFlesh) { return p.g*std::max(.03,1-p.fluid/dense); }      // m/s2 that is felt; GIVEN(skeleton-swim): in water a body still feels a thirtieth of its weight, from currents and its own strokes

struct Stuff { double stiff, strong, dense, joules; };      // Pa, Pa, kg/m3, J/kg
/// Bone: collagen with two thirds of apatite [Currey: femur 13.5 GPa; Taylor & Dirks 2012: 135 to 150 MPa]. Where phosphate is scarce each kilogram costs more.
inline Stuff bone(const Place& p) { return {1.35e10,1.5e8,2000,.35*kMatrix+.65*kSalt/std::max(.05,p.phosphate)}; }
/// Tanned chitin, as of a locust [Taylor & Dirks 2012: 3.05 GPa, 95 MPa].
inline Stuff tanned() { return {3.05e9,9.5e7,1250,kMatrix}; }
/// Chitin with lime, as of a crab [the same: .318 GPa, 9.9 MPa, wet]. Weak for its weight, but a third of the price.
inline Stuff limed(const Place& p) { return {3.18e8,9.9e6,1800,.30*kMatrix+.70*kSalt/std::max(.05,p.lime)}; }

struct Body { double kg=60, tall=1.6; int legs=2; double leg=.8, thick=.07; bool warm=false; };      // tall: how far it falls; leg: length of one; thick: its radius with flesh and all, m

/// What a body of that weight has for legs if nobody says otherwise: as large as beasts of our own [length .16 M^.35, a trunk about as thick as a third of it].
inline Body likely(double kg, int legs=4) { Body b; b.kg=kg; b.legs=legs; b.leg=.16*std::pow(kg,.35); b.tall=1.5*b.leg; b.thick=.10*b.leg; return b; }

/// The share of its living that a body without a hard cover loses to those who eat it. What a kind grows in a year is eaten in the end or dies otherwise; what it grows is a tenth of its living for a cold body, a thirtieth for a warm one
/// [Humphreys 1979: 9.8 % of fish and social insects, 3.1 % of large mammals; insects up to 41 %]. How much of that falls to hunters goes by weight against the largest of them: near all of an oribi and an impala, 23 % of buffaloes, 5 % of giraffes where lions of 150 kg hunt [Sinclair et al. 2003]; the curve goes through those two.
inline double bitten(const Body& b, const Place& p) { return p.hunter>0 ? (b.warm ? .031 : .098)/(1+std::pow(b.kg/(2.4*p.hunter),3.7)) : 0; }

enum class Hold { bone, shell, fluid };
struct Support { Hold hold=Hold::bone; bool can=false; double wall=0, core=0, kg=0, watts=0, press=0, softDays=0; bool twofold=false, lime=false, lies=false; };      // wall, core: m, thickness of what is hard and its outer radius; kg: all that is hard; watts: price of it; press: Pa of the fluid; twofold: two walls with struts between; lies: cannot stand after a moult

inline constexpr double kSafe=2;            // as in Locomotion.h
inline double lifeS(double kg) { return 3.15e7*4*std::pow(std::max(1e-6,kg),.2); }      // GIVEN(skeleton-life): a third of the greatest age, which goes as 11.6 M^.2 years
inline double rest(double kg) { return 3.4*std::pow(kg,.75); }
inline double carry(const Place& p, double kg) { return .13*std::pow(kg,-.066)*weighs(p)/kG; }      // W for each kg more: 10.7 M^-.316 J/(kg m) over a day's way of 1.04 M^.25 km
/// Peak pull along one leg, N, and what bends it, N m.
inline double pushes(const Body& b, const Place& p) { return 2.5*b.kg*weighs(p)/std::max(1.,b.legs*.5); }
inline double bends(const Body& b, const Place& p) { return .10*b.leg*pushes(b,p); }      // GIVEN(skeleton-lean): the pull runs a tenth of the leg's length beside its middle

/// Greatest stress a tube of radius r and wall t takes: what the stuff does, or the dent.
inline double dents(const Stuff& s, double r, double t) { return t>=r ? s.strong : std::min(s.strong,.5*.605*s.stiff*t/r); }
/// Greatest stress a tube takes before it dents [Taylor & Dirks 2012: a dent comes at half of the pure value], and the thinnest wall for a bending moment.
inline double tubeWall(const Stuff& s, double r, double M) { const double need=kSafe*M; double t=std::min(r,need/(kPi*r*r*s.strong)); for (int i=0;i<40;++i) { const double most=dents(s,r,t); if (kPi*r*r*t*most>=need || t>=r) break; t=std::min(r,t*1.12); } return t; }
/// Wall that is not broken by a blow: a round shell gives way as a spring, 2.4 E t^2/R [Reissner], and under a point the stress is about F/t^2.
inline double blowWall(const Stuff& s, double R, double joules) { constexpr double wide=.3; return wide*std::sqrt(4.8*joules*s.stiff/R)/s.strong; }      // GIVEN(skeleton-blow): the ground touches a patch and not a point, which leaves three tenths

inline Support bony(const Body& b, const Place& p) {
    Support o; o.hold=Hold::bone; o.can=true; const Stuff s=bone(p); const double M=kSafe*bends(b,p), hollow=.6, z=kPi/4*(1-std::pow(hollow,4)); o.core=std::cbrt(M/(s.strong*z)); o.core=std::max(o.core,1e-5); o.wall=o.core*(1-hollow);
    if (o.core>.9*b.thick) o.can=false; const double limbs=std::max(2,b.legs)*s.dense*kPi*o.core*o.core*(1-hollow*hollow)*b.leg; o.kg=3*limbs+.03*b.kg;      // GIVEN(skeleton-rest): legs are a third of all bone, and three hundredths of the body go into skull and ribs whatever the pull
    const double hide=.10*b.kg*std::pow(b.kg,-.06), life=lifeS(b.kg);      // skin that keeps water in and teeth out: nobody without a shell is without it
    o.watts=bitten(b,p)*rest(b.kg)+(o.kg+hide)*carry(p,b.kg)+(2*o.kg*s.joules+hide*.35*kMatrix*2)/life; return o; }

/// What it costs that a shell does not grow with the body: it is cast and made anew, two thirds of all that was made in a life is thrown away, and till the new one is hard the body is held by the pressure in it.
struct Cast { double days=0, danger=0, sinks=0; bool lies=false; };      // days: soft after one cast; danger: how many days of living one of them costs; sinks: the chance that its own weight crushes it before the new shell is hard, 0..1
inline constexpr double kCasts=8;      // GIVEN(skeleton-moults): in a life
inline Cast cast(double tall, double wall, const Place& p) { Cast c; c.days=.3+wall/1.5e-4; c.lies=6e3/(kFlesh*weighs(p))<tall; { const double q=kFlesh*weighs(p)*tall/6e3, q3=q*q*q; c.sinks=q3/(1+q3); } c.danger=c.lies ? 6 : 2; return c; }      // .15 mm a day, as a blue crab; 6 kPa: the most a worm presses with [Quillin 1998]; GIVEN(skeleton-soft): a day in a soft skin costs two days' food in danger, six if it cannot stand

inline Support shelly(const Body& b, const Place& p, bool withLime) {
    Support o; o.hold=Hold::shell; o.can=true; o.lime=withLime; const Stuff s=withLime ? limed(p) : tanned(); const double R=.62*std::cbrt(b.kg/kFlesh), g=weighs(p), area=.10*std::pow(b.kg,.667);
    const double own=2*g*b.tall, struck=.5, blow=.5*b.kg*(own+struck*struck); const double limb=tubeWall(s,b.thick,bends(b,p)); double dent=blowWall(s,R,blow);      // GIVEN(skeleton-struck): half a metre a second from waves and rivals, besides a fall from its own height
    { const double t=std::clamp((dent-3e-4)/1.7e-3,0.,1.); o.twofold=t>.5; dent*=1-.6*t*t*(3-2*t); }      // GIVEN(skeleton-struts): from about a millimetre up there is room for two walls with struts between, as in a beetle's wing case, and four tenths of the stuff do
    o.wall=std::max(limb,dent); o.core=b.thick; if (limb>.45*b.thick || o.wall>.5*R) o.can=false; o.kg=s.dense*(area*dent+std::max(2,b.legs)*2*kPi*b.thick*std::max(0.,limb-dent)*b.leg);
    const Cast c=cast(b.tall,o.wall,p); o.softDays=c.days; o.lies=c.lies;
    o.watts=o.kg*carry(p,b.kg)+3*o.kg*s.joules/lifeS(b.kg)+rest(b.kg)*c.danger*kCasts*o.softDays*86400/lifeS(b.kg); return o; }      // GIVEN(skeleton-moults): eight moults in a life
inline Support shelly(const Body& b, const Place& p) { const Support a=shelly(b,p,false), c=shelly(b,p,true); return c.can && (!a.can || c.watts<a.watts) ? c : a; }

/// Flesh held by its own pressure. A tube of radius r folds at pi p r^3/2; its wall has to pull with p r round and half of that along.
/// latched: a muscle that locks and then holds for next to nothing, as a mussel's does; it is slow, so only those who stand and creep have it.
inline Support wet(const Body& b, const Place& p, bool latched=false) {
    Support o; o.hold=Hold::fluid; const double push=pushes(b,p)/2.5, r=1.5*b.thick, M=bends(b,p)/2.5; o.core=r; o.press=std::max(push/(kPi*r*r),2*M/(kPi*r*r*r)); o.can=o.press<.35*kMuscle;      // a muscle leg is thicker by half: no bone and no gap in it
    const double hide=.10*b.kg*std::pow(b.kg,-.06), stood=latched ? .12 : .5, legs=std::max(1.,b.legs*.5); o.watts=bitten(b,p)*rest(b.kg)+hide*carry(p,b.kg)+hide*.35*kMatrix*2/lifeS(b.kg)+stood*legs*3*kPi*o.press*r*r*b.leg*kHold; return o; }      // GIVEN(skeleton-stood): it stands half the day, and one with a lock pays for the tenth part of it in which it walks and a little for the rest

struct Choice { std::array<Support,3> of; Hold best=Hold::bone; double times(Hold h) const { const auto &a=of[std::size_t(h)], &c=of[std::size_t(best)]; return a.can ? a.watts/std::max(1e-12,c.watts) : 1e9; } };
inline Choice weigh(const Body& b, const Place& p) { Choice c; c.of={bony(b,p),shelly(b,p),wet(b,p)}; double least=1e300; for (const auto& s:c.of) if (s.can && s.watts<least) { least=s.watts; c.best=s.hold; } return c; }

// ---- how a hard cover is cut
/// A plate that cannot bend lies on a skin that does. Over a length a the skin leaves the plate by a^2 k/8, where k is the bend of the skin, 1/m; the flesh below gives way by a small part of its depth, and past that the plate tears off or pinches.
inline double slab(double r, double bend) { return std::sqrt(8*.04*r/std::max(bend,1e-9)); }      // m; r: radius of what lies below; GIVEN(skeleton-slack): four hundredths of it
inline double calmBend(double r) { return .10/r; }                                  // GIVEN(skeleton-swell): muscles that swell and breath change the roundness by a tenth
inline double jointBend(double r, double turn) { return turn/(2*r)+calmBend(r); }   // the turn is spread over about the thickness of the limb
inline double slabAt(double r, double far, double turn) { const double q=std::clamp(1-far/r,0.,1.); return slab(r,calmBend(r)+q*(jointBend(r,turn)-calmBend(r))); }      // far: from the joint, m
inline int slabsAlong(double length, double r, double turn) { int n=0; double at=0; while (at<length*.5 && n<64) { at+=slabAt(r,at,turn); ++n; } return std::max(1,2*n-(at-length*.5>.5*slabAt(r,at,turn) ? 1 : 0)); }      // of a segment with a joint at each end
/// Work of a soft arm that holds a load for a third of the day, W, and the pressure in it, Pa.
inline double armWatts(double kg, double g, double reach, double r) { return 6*kg*g*reach*.5*reach/r*kHold*.3; }
inline double armPress(double kg, double g, double reach, double r) { return 2*kg*g*reach*.5/(kPi*r*r*r); }
/// How much a trunk's skin bends: breath, the turn of the whole back over its length, and the limbs that swing out of it all round.
inline double trunkBend(double r, double length, double turn, int limbs) { return calmBend(r)+turn/length+.6*limbs/(2*kPi*r); }      // GIVEN(skeleton-hips): six tenths of a radian at every limb
/// Rings round a trunk of that length and half width which bends by so much in all.
inline int rings(double length, double r, double turn) { return std::clamp(int(std::lround(length/slab(r,turn/length+calmBend(r)))),3,24); }
/// How thick a crust of stone has to be: flesh under it gives way by a third of its depth, so a blow of U joules presses with U/way, and a brittle slab breaks at F=t^2 s/1.5.
inline double crust(double joules, double depth, double strong=3e7) { return std::sqrt(1.5*joules/(.3*depth)/strong); }      // strong: Pa, of lime or silica in layers [Currey: 33 MPa for the hardest bone]; GIVEN(skeleton-give): the third
inline double fall(double kg, double tall, double g) { return kg*g*tall*.5; }          // J: a body falls from the height of its middle

// ---- fingers and toes
/// How well a hand does with so many. Two press from two sides; three hold any solid thing with friction; the fourth lets go and takes hold anew while three hold; more only spread the load.
inline double grasps(int k) { constexpr double g[]{0,.05,.55,.85,1,1.05,1.07}; return g[std::clamp(k,0,6)]; }      // GIVEN(skeleton-grasp): the steps at 2, 3 and 4 are geometry, their heights are not
struct Hand { double load=400, reach=.07, thin=.008, wide=.035, cover=0, strong=1.5e8, bone=.5; };      // load: N on the whole hand; reach: m, lever of a finger; thin, wide: the finest and the thickest thing it works with; cover: m of crust or shell on it; strong: Pa of what is hard in it; bone: its radius in shares of the finger's
inline double finger(const Hand& h, int k) { return std::cbrt(kSafe*h.load*h.reach/k*4/(kPi*h.strong))/h.bone+h.cover; }      // m, its radius
/// How many fingers of that thickness find room round a thing: discs round a disc.
inline int room(double r, double thing) { return int(std::floor(kPi/std::asin(std::min(1.,r/(r+thing*.5)))+1e-9)); }
inline double handWorth(const Hand& h, int k, double kg) { const double r=finger(h,k), own=k*kFlesh*kPi*r*r*h.reach; return .5*grasps(std::min(k,room(r,h.thin)))+.5*grasps(std::min(k,room(r,h.wide)))-.03*k-6*own/kg; }      // GIVEN(skeleton-steer): a finger more takes three hundredths of the worth to steer, and a hand of a hundredth of the body six
/// lot: 0..1. Of the counts that serve nearly alike, chance and descent choose.
inline int fingers(const Hand& h, double kg, double lot) { double top=-1e9, sum=0, w[7]{}; for (int k=2;k<=6;++k) top=std::max(top,handWorth(h,k,kg)); for (int k=2;k<=6;++k) sum+=w[k]=std::exp((handWorth(h,k,kg)-top)/.04); double at=lot*sum; for (int k=2;k<=6;++k) if ((at-=w[k])<0) return k; return 3; }
/// Toes: every one more is dead weight at the end of a swinging leg, and every one less presses deeper. The fewest that the ground carries.
inline int toes(double push, double leg, double ground, double strong=1.5e8) { Hand h; h.load=push; h.reach=.12*leg; h.strong=strong; const double one=push/(2*finger(h,1)*h.reach); return std::clamp(int(std::ceil(std::pow(one/ground,1.5)-1e-9)),1,6); }      // ground: Pa it carries
inline double ground(double wet) { return 4e5*std::pow(.30,std::clamp(wet,0.,1.)); }      // GIVEN(skeleton-soil): 400 kPa for dry turf, 120 for a wet meadow once the foot has sunk in a little
}

#pragma once
// GENESIS, ways to swim beside the fish's tail, the whale's fluke and the jellyfish's bell: which of them pays for a body of a given size at a given
// depth, in water of a given weight, thickness and drift, for one who lives of a given food. No model and no renderer here.
//
//   wings    four long flippers fly under water, the hind pair in the wake of the front pair, as plesiosaurs did
//   ribbon   the body keeps still, a wave runs along long fins at its sides: cuttlefish, knifefish; it swims backwards as well
//   screw    the whole body is a corkscrew. Nothing turns on an axle: a bend runs round the body, so no vessel is ever twisted; salp chains and spirochetes
//   chain    a colony in a row, each a pump: while one fills another pushes, so the train goes evenly: salps
//   strider  long legs push off the bed, the body sails on to the next push
//   glider   heavier than water it glides down on its wings, a bladder swells and it glides up: the gliders of oceanographers cross oceans so
//   comb     rows of plates of cilia row like many small oars: comb jellies
//
// A swimmer goes as fast as its push equals its drag. The push is what its muscles give, less what is lost in the wake; a glider's is its own weight in
// water, a strider's the ground, a cilium's speed ends with that of its tip. Every beat carries the body a share of the way the wave or the wing goes
// (slip, Strouhal), so what one sees moves the body as far as it goes. Coefficients are round values of animals of the Earth, not fits to data.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::swimming {
enum class Way { wings, ribbon, screw, chain, strider, glider, comb };
inline constexpr std::array<Way,7> kWays{Way::wings,Way::ribbon,Way::screw,Way::chain,Way::strider,Way::glider,Way::comb};
enum class Food { hunt, graze, sift, scavenge, mire };              // chases; picks among stones; strains the water; gathers what fell; eats its way through the thick silt over the bed

struct Water { double gravity=9.81, warmC=15, wind=1; };            // of the planet: m/s2, at the surface, share of the Earth's wind
struct Life { double length=1, depth=20, room=100; Food food=Food::hunt; };        // metres; room: of water between the bed and where it may rise to

/// Sea water: 3.5 % salt, warm above and near 2 C below the first kilometre.
inline double warmth(const Water& w, double depth) { return 2+(w.warmC-2)*std::exp(-depth/350); }
inline double density(const Water& w, double depth) { const double t=warmth(w,depth); return 1028.1-.0045*t*t-.06*t+4.5e-4*(depth*w.gravity)*1.028; }
inline double viscosity(const Water& w, double depth) { return 1.88e-3*std::exp(-.0285*std::max(warmth(w,depth),-2.)); }     // Pa s
/// Metres a second: about 2 % of the wind, gone with depth, and the slow drift of the deep.
inline double current(const Water& w, double depth) { return .16*w.wind*std::exp(-depth/90)+.03; }

/// What the picture is made by. Lengths are of the body: `waves` runs along it at once, `reach` is how far the tip of a wing or a leg goes to either side.
struct Build { double mass, area, drag, push, waves, reach; };       // mass: share of rho L^3; area: wetted, of L^2; drag: at a million; push: share of the power that is not lost
inline constexpr Build build(Way w) {
    switch (w) {
        case Way::wings:   return {.022,.52,.007,.62,0,.17};
        case Way::ribbon:  return {.016,.50,.010,.42,2.5,.05};
        case Way::screw:   return {.0035,.26,.022,.30,2,.05};
        case Way::chain:   return {.012,.42,.018,.40,1,0};
        case Way::strider: return {.012,.40,.300,1,0,.30};
        case Way::glider:  return {.020,.60,.012,1,0,0};
        case Way::comb:    return {.060,1.1,.020,.25,3,0}; }
    return {}; }
/// GIVEN(sinks): what lives on the bed weighs so much of its weight in air, and its hop carries it so many of its lengths (hop() finds this, the same for every length and pull); a crab with a hard shell weighs a tenth [Martinez et al. 1998: J Exp Biol 201, 2609].
inline constexpr double kSinks=.035, kHop=.55;
struct Pace { bool can=false; double speed=0, beat=0, stride=0, cost=0, reynolds=0; };      // m/s; beats a second; lengths of the body in a beat; joules to carry a kilogram a metre

/// Beats a second of a tail or of fins that go `sweep` of the body's length from side to side, at speed v. So swim the sardine and the whale: tails sweep a fifth of the length
/// [Bainbridge 1958: J Exp Biol 35, 109; Rohr & Fish 2004: J Exp Biol 207, 1633] at a Strouhal number of .2 to .4 [Taylor et al. 2003: Nature 425, 707]; fins as those of Way::wings.
inline constexpr double kTail=.2, kFins=2*.17;
inline double beats(double v, double length, double sweep) { const double L=std::max(length,.01); return std::min(.30*v/(sweep*L),6*std::pow(L,-.6)); }      // no faster than a muscle of that length moves

/// Skin friction and wake: a body in thick or slow water feels it more.
inline double drag(const Build& b, double re) { return b.drag*std::pow(1e6/std::max(re,1.),re>5e5 ? .16 : .5)+14/std::max(re,1.); }
/// Watts a kilogram of the body gives all day: small and warm ones more.
inline double power(double kg, double warm) { return .30*std::pow(kg,-.25)*std::pow(2.,(warm-15)/10); }

inline Pace pace(Way way, const Life& l, const Water& w) {
    const Build b=build(way); const double L=l.length, rho=density(w,l.depth), mu=viscosity(w,l.depth), kg=b.mass*rho*L*L*L, S=b.area*L*L, P=kg*power(kg,warmth(w,l.depth)); Pace p; double u=.1;
    const auto even=[&](const auto& next) { for (int i=0;i<40;++i) u=std::sqrt(u*std::max(next(drag(b,rho*u*L/mu)),1e-6)); };      // drag hangs on speed, so it is found step by step
    switch (way) {
        case Way::strider: {      // it weighs a thirtieth in water; a hop is a step of a pendulum that heavy, half the leg long
            u=.75*std::sqrt(w.gravity*kSinks*b.reach*L); p.stride=kHop; break; }
        case Way::glider: even([&](double cd) { return std::sqrt(2*.004*(b.mass*L*L*L)*w.gravity*std::sin(.42)/(cd*S)); }); break;      // four thousandths heavier or lighter than water, 24 degrees down or up
        default: even([&](double cd) { return std::cbrt(2*b.push*P/(rho*cd*S)); }); }
    if (way==Way::comb) u=std::min(u,.045);                    // the tip of a plate goes no faster
    if (way==Way::chain) u=std::min(u,.45*std::sqrt(L));       // nor the jet of a pump of jelly
    p.speed=u; p.reynolds=rho*u*L/mu;
    switch (way) {
        case Way::wings: p.stride=2*b.reach/.30; break;            // Strouhal .30: where wings and tails of all sizes lose least
        case Way::ribbon: p.stride=.70/b.waves; break;             // slip: the wave runs back faster than the body goes
        case Way::screw: p.stride=.42/b.waves; break;
        case Way::chain: p.stride=.55; break;
        case Way::comb: p.stride=.25/b.waves; break;
        default: break; }
    if (way==Way::glider) { const double dive=std::min(l.room,300.); p.stride=2*dive/std::sin(.42)/L; const double swell=.008*b.mass*L*L*L*rho*w.gravity*(l.depth+dive); p.cost=swell/(2*dive/std::tan(.42))/kg; }       // the bladder is blown up once a dive, against the weight of the water over it
    else p.cost=P/(u*kg)*(way==Way::strider ? .35 : 1);
    p.beat=u/(p.stride*L);
    const double push=way==Way::wings ? .9*std::pow(L,-.5) : way==Way::comb ? 12 : 6*std::pow(L,-.6);      // as often as a muscle of that length moves; a hummingbird of a whale there is not
    p.can=p.beat<=push*2.2;
    switch (way) {      // where a body of this kind works at all
        case Way::wings: p.can=p.can && L>1.2 && p.reynolds>2e5; break;                          // small wings stall in thick water
        case Way::ribbon: p.can=p.can && L>.12 && L<3.5; break;                                  // the ribs of the fin bend under a larger one
        case Way::screw: p.can=p.can && L>.25 && L<8; break;
        case Way::chain: p.can=p.can && L>.4 && L<14 && l.food==Food::sift; break;              // each is a pump that strains the water it throws
        case Way::strider: p.can=p.can && L>.25 && L<4 && l.room<3; break;
        case Way::glider: p.can=p.can && L>.8 && l.room>90; break;                              // needs a way down
        case Way::comb: p.can=p.can && L<.35 && l.food!=Food::graze; break; }
    return p; }

/// A hop over the bed on long legs that push all at once. The body falls by its small weight in water, against the water it drags along and that it has to push aside, and the legs swing forward
/// in the meantime against the water as well. Of all hops that go as fast as pace() says the one is taken that costs least work: too short a flight whips the legs, too high a one is paid for in height.
/// duty: share of the time on the bed; carried: share of the way gone while the feet stand; rise: how high it sails, sunk: how deep the legs give way, stride: metres; brake: how much faster it leaves the bed than it comes down.
struct Hop { double speed=0, stride=0, seconds=0, duty=1, carried=1, rise=0, sunk=0, brake=0; };
struct Hopper { double kg, weight, area, legs, reach, give; };      // weight: N in water; area, legs: m2 of drag, of the whole and of the legs alone; reach: metres the feet stay behind while they stand; give: how far they may bend
// GIVEN(hopper): half as much water again goes along with the body, as with a ball; the swinging legs are two thirds of the drag. By the outline of the body.
inline Hopper hopper(const Life& l, const Water& w) { const Build b=build(Way::strider); const double L=l.length, kg=b.mass*density(w,l.depth)*L*L*L; return {kg,kSinks*kg*w.gravity,b.drag*b.area*L*L,.67*b.drag*b.area*L*L,b.reach*L,.15*L}; }
inline Hop hop(const Hopper& q, double speed, double rho) {
    Hop o; if (!(speed>0) || !(q.kg>0) || !(q.weight>0)) return o; const double M=1.5*q.kg, k=.5*rho*q.area, g=q.weight/M; double least=1e300;
    for (int j=0;j<46;++j) { const double up=speed*.03*std::pow(1.13,j), dt=2*up/g/300; double lo=.2*speed, hi=8*speed, off=0, on=0, t=0, x=0, high=0, down=0, stand=0;
        for (int i=0;i<30;++i) { off=std::sqrt(lo*hi); on=off; double v=up, y=0; x=t=high=0; for (int n=0;n<900 && y>=0;++n) { const double s=std::hypot(on,v); on-=k*s*on/M*dt; v-=(g+k*s*v/M)*dt; x+=on*dt; y+=v*dt; t+=dt; high=std::max(high,y); } down=-v; stand=q.reach/(.5*(off+on)); ((x+q.reach)/(t+stand)>speed ? hi : lo)=off; }
        const double give=.5*(up+down)*stand/3.14159265; if (give>q.give) continue;
        const double push=.5*M*(off*off-on*on+up*up)+k*speed*speed*q.reach, swing=.5*rho*q.legs/4*(std::pow(off+q.reach/t,3)-std::pow(off,3))*t, cost=(push+swing)/(x+q.reach);      // a leg turns about its root: a quarter of what its tip would meet
        if (cost<least) { least=cost; o={speed,x+q.reach,t+stand,stand/(t+stand),q.reach/(x+q.reach),high,give,off/std::max(on,1e-9)-1}; } }
    return o; }
inline Hop hop(const Life& l, const Water& w) { return hop(hopper(l,w),pace(Way::strider,l,w).speed,density(w,l.depth)); }

/// How well a way serves that life, 0: not at all. Food says what counts: speed for a hunter, stillness among stones, little spent for the rest.
inline double worth(Way way, const Life& l, const Water& w) {
    const Pace p=pace(way,l,w); if (!p.can) return 0; const double thrift=1/(1+p.cost/.12), fast=p.speed/(p.speed+.8*std::sqrt(l.length)), flow=current(w,l.depth);
    const double hold=way==Way::strider ? 1 : p.speed/(p.speed+flow);                          // who is slower than the water goes where it goes; feet hold on
    const double steer=way==Way::ribbon ? 1 : way==Way::strider ? .7 : way==Way::wings ? .6 : way==Way::screw ? .45 : .2;
    switch (l.food) {
        case Food::hunt: return hold*(.65*fast+.25*steer+.10*thrift);
        case Food::graze: return hold*hold*(.60*steer+.20*thrift+.20*fast);
        case Food::sift: return .60*thrift+.25*(1-fast)+.15*(way==Way::chain || way==Way::comb);     // to drift with the food is no loss
        case Food::scavenge: return hold*(.80*thrift+.10*steer+.10*fast);
        case Food::mire: return way==Way::screw ? 1 : way==Way::strider ? .5*thrift : 0; }      // fins only stir mud up, a corkscrew bores through it; long legs stand over it
    return 0; }
/// The ways that work there, the best first.
inline std::vector<Way> ways(const Life& l, const Water& w) {
    std::vector<Way> all; for (Way q:kWays) if (worth(q,l,w)>0) all.push_back(q);
    std::stable_sort(all.begin(),all.end(),[&](Way a, Way b) { return worth(a,l,w)>worth(b,l,w); }); return all; }
} // namespace aiverse::genesis::swimming

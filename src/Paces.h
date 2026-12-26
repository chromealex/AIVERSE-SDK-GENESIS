#pragma once
// How a drawn body walks, runs, flies and swims. A body of Creature.h or MindBody.h has a skin and joints but no muscles to reckon with, so it borrows those of living
// animals of its weight: levers of the leg, fibres and share of muscle as they were measured from the cockroach to the elephant. What follows from them, how long a foot
// stays down, how far it goes, which leg follows which, how high the body rises and how fast it pays to go under this gravity, is reckoned by Locomotion.h.
// A body that grew (Soma.h) has muscles of its own and does not come here: it goes through IntegumentSoma.h.
#include "Locomotion.h"

namespace aiverse::genesis::paces {

/// Metres, kg, m/s2; x to the left, y up, z forward, the middle of the trunk over 0, 0.
struct Stand {
    struct Leg { soma::V hip, foot; double far=1e9, kg=0, whole=0, thigh=0, shank=0; };      // whole: m from the hip to the foot when straight, 0: not known; thigh, shank: m, set by raised(); kg: what the drawn leg weighs, 0: as those of living animals; far: how far fore and aft the drawn leg can set its foot, m to either side
    double kg=1, trunk=1, g=9.81; bool warm=true, hard=false; double back=.25; std::vector<Leg> legs;      // hard: under a shell; back: rad a joint of the back bends
};
struct Pace {
    bool can=false; double speed=0, seconds=0, stride=0, duty=.6, way=0; std::vector<double> phase, up; double rise=0, in=0;      // rise: m the trunk is lifted over where it is drawn, in: share of the way from the foot to under its hip that the foot is drawn in, both for legs that spread; stride: m in one cycle; way: m a foot goes while it is down; phase: when it comes down, share of the cycle; up: m of the trunk over its mean, kKeys of them
    static constexpr int kKeys=64;
};

namespace detail {
using soma::V;
inline soma::Rod rod(int parent, V a, V b, double r, double kg, double muscle, int order, bool hard) {
    soma::Rod q; q.parent=parent; q.a=a; q.b=b; q.order=order; const V d=soma::unit(b-a); q.side=std::fabs(d.x)<.9 ? soma::unit(soma::cross({0,1,0},std::fabs(d.y)<.99 ? d : V{0,0,1})) : V{0,0,1}; q.side=soma::unit(q.side-d*soma::dot(q.side,d)); q.up=soma::unit(soma::cross(d,q.side));
    q.wideA=q.wideB=q.highA=q.highB=r; q.mass=kg; q.kg[soma::muscle]=kg*muscle; q.kg[soma::soft]=kg*(1-muscle); q.centre=(a+b)*.5; const double l=soma::len(b-a); q.inertia={kg*(l*l/12+r*r/4),kg*(l*l/12+r*r/4),kg*r*r/2};
    q.hardR=.45*r; q.hardT=.2*r; q.stiff=18e9; q.strong=hard ? 72e6 : 200e6; q.dense=2000; q.low=-1; q.high=1; return q; }
}

/// Feet far out beside the hips, as those of lizards, crocodiles, crabs and spiders: more than .6 of the height of the hip.
inline bool splayed(const Stand& s) { double out=0, high=0; for (const auto& l:s.legs) { if (l.thigh>0) return true; out+=std::hypot(l.foot.x-l.hip.x,l.foot.z-l.hip.z); high+=l.hip.y-l.foot.y; } return !s.legs.empty() && out>.6*high; }
/// The body such a one stands for: the thigh goes out to the side, the shank comes down from the knee, and muscles that press the thigh down carry the weight at the whole length of it.
// GIVEN(sprawler): a leg is .064 of the body where the drawn one is not weighed, .55 of it muscle, which makes .14 of the body in four, as in crocodiles of .1 to 278 kg [Allen et al. 2014: J Anat 225, 556]; .3 of that presses down, .3 swings it fore and aft, .2 is at the knee, .1 at the foot; levers .15 of the thigh,
// fibres three times their lever, which lets a joint go through 1.5 rad for half of the length of a fibre; by muscles of the drawn body itself. Checked on alligators [Iijima et al. 2021: J Exp Biol 224, jeb242990], tests/Locomotion.cpp.
inline soma::Body sprawler(const Stand& s) {
    using soma::V; constexpr double pi=soma::kPi; soma::Body b; const int n=int(s.legs.size()); b.life.warm=s.warm; b.life.bodyC=s.warm ? 38 : 30; b.life.restW=(s.warm ? 3.4 : .35)*std::pow(s.kg,.75); b.life.oxygenW=(s.warm ? 40 : 4)*std::pow(s.kg,.85);
    double hip=0, legs=0; const auto weighs=[&](const Stand::Leg& l) { return l.kg>0 ? std::min(l.kg,.6*s.kg/n) : std::min(.064,.3/n)*s.kg; }; for (const auto& l:s.legs) { hip+=(l.hip.y-l.foot.y)/n; legs+=weighs(l); } const double trunk=s.kg-legs, r=std::sqrt(trunk/(1050*pi*s.trunk)), T=s.trunk;
    for (int i=0;i<3;++i) { auto q=detail::rod(i-1,{0,hip,T/2-T/3*i},{0,hip,T/2-T/3*(i+1)},r,trunk/3,.25,0,s.hard); q.low=-s.back; q.high=s.back; b.rods.push_back(q); }
    for (int i=0;i<n;++i) { const auto& l=s.legs[std::size_t(i)]; const double legKg=weighs(l), Mm=.55*legKg; const V h{l.hip.x,l.foot.y+hip,l.hip.z}, e=l.foot, out{e.x-h.x,0,e.z-h.z}, away=soma::len(out)>1e-6 ? soma::unit(out) : V{1,0,0}, across=soma::cross({0,1,0},away); const double thigh=l.thigh>0 ? l.thigh : soma::len(out)*.85, lever=.15*thigh; V along=away; if (l.thigh>0) { const V u=soma::unit(e-h), out_=soma::unit(away-u*soma::dot(away,u)); const double D=std::min(soma::len(e-h),.999*(l.thigh+l.shank)), a=std::clamp((l.thigh*l.thigh-l.shank*l.shank+D*D)/(2*D),-.999*l.thigh,l.thigh); along=soma::unit(u*a+out_*std::sqrt(l.thigh*l.thigh-a*a)); }
        const V knee=h+along*thigh, p[5]={h,h+along*(.1*thigh),knee,knee+(e-knee)*.7,e}; const double part[4]={.1,.5,.3,.1}, moves[4]={.3,.35,.2,.1}; int parent=std::clamp(int((T/2-h.z)/(T/3)),0,2);
        for (int k=0;k<4;++k) { const double kg=legKg*part[k], len=soma::len(p[k+1]-p[k]); auto q=detail::rod(parent,p[k],p[k+1],std::sqrt(kg/(1050*pi*len)),kg,.55,1,s.hard); q.chain=i+1; q.link=k; q.axis=k ? across : soma::unit(soma::cross(along,across)); q.low=-.8; q.high=.8; b.rods.push_back(q); parent=int(b.rods.size())-1;
            const double press=soma::dot(q.axis,soma::cross(e-p[k],{0,1,0}))>0 ? -1 : 1; for (double sign:{1.,-1.}) { soma::Muscle u; u.joint=parent; u.from=q.parent; u.to=parent; u.kg=Mm*moves[k]*(k==0 ? .5 : sign==press ? .85 : .15); u.lever=lever; u.fibre=3*lever; u.force=u.kg/(1060*u.fibre)*250e3; u.sign=sign; u.slow=.5; b.muscles.push_back(u); } }
        b.ground.push_back({parent,p[4],1e-2*hip*hip,1}); }
    b.coats.resize(b.rods.size()); for (const auto& q:b.rods) b.mass+=q.mass; b.length=T; b.height=hip+r; return b; }

/// It draws its feet in and rises on them, the high walk of crocodiles: the foot comes to where a thigh that points `down` rad below the level would set it, so the weight pulls at a shorter arm.
// GIVEN(bent): it rises until its legs are nine tenths of their length, so that they can still step fore and aft; by the cheapest height.
inline Stand raised(const Stand& s, double down) {
    if (down<=0) return s; Stand o=s; double lift=1e9; for (auto& l:o.legs) { const double out=std::hypot(l.foot.x-l.hip.x,l.foot.z-l.hip.z), high=l.hip.y-l.foot.y, now=out*(.85*std::cos(down)+.15); l.thigh=.85*out; l.shank=std::hypot(high,.15*out); const double most=std::min(.9*(l.thigh+l.shank),l.whole>0 ? .97*l.whole : 1e9); lift=std::min(lift,std::max(0.,std::sqrt(std::max(0.,most*most-now*now))-high)); if (out>1e-9) { const double k=now/out; l.foot.x=l.hip.x+(l.foot.x-l.hip.x)*k; l.foot.z=l.hip.z+(l.foot.z-l.hip.z)*k; } }
    for (auto& l:o.legs) l.hip.y+=lift; return o; }

/// The body it stands for.
// GIVEN(stand-in): lever of a leg a tenth of its height; the ground turns it with .27 M^.26 less [Biewener 1989, 1990]; fibres of .14 m times that; two legs weigh a fifth of the body each, four .08, more .04; by muscles of the drawn body itself.
inline soma::Body body(const Stand& s) {
    if (splayed(s)) return sprawler(s);
    using soma::V; constexpr double pi=soma::kPi; soma::Body b; const int n=int(s.legs.size()); b.life.warm=s.warm; b.life.bodyC=s.warm ? 38 : 30; b.life.restW=(s.warm ? 3.4 : .35)*std::pow(s.kg,.75); b.life.oxygenW=(s.warm ? 40 : 4)*std::pow(s.kg,.85);
    double hip=0; for (const auto& l:s.legs) hip+=(l.hip.y-l.foot.y)/n; const double legKg=s.kg*(n<=2 ? .2 : n<=4 ? .08 : std::min(.04,.3/n)), trunk=s.kg-legKg*n, r=std::sqrt(trunk/(1050*pi*s.trunk)), T=s.trunk;
    for (int i=0;i<3;++i) { auto q=detail::rod(i-1,{0,hip,T/2-T/3*i},{0,hip,T/2-T/3*(i+1)},r,trunk/3,.25,0,s.hard); q.low=-s.back; q.high=s.back; b.rods.push_back(q); }
    const double lever=.1*hip, gain=s.kg>1000 ? .6 : std::min(1.2,.27*std::pow(s.kg,.26)), R=std::min(lever/gain,.75*hip), fibre=.14*lever/R;      // the elephant stands less upright than its weight would have it [Ren et al. 2010]
    for (int i=0;i<n;++i) { const auto& l=s.legs[std::size_t(i)]; const V h{l.hip.x,l.foot.y+hip,l.hip.z}, e=l.foot, d=e-h; const V p[4]={h,h+d*.45+V{0,0,R},h+d*.8+V{0,0,-R},e}; int parent=std::clamp(int((T/2-h.z)/(T/3)),0,2); const double part[3]={.65,.25,.1};
        for (int k=0;k<3;++k) { const double kg=legKg*part[k], m=legKg*(k==0 ? .25 : k==1 ? .35 : .3), F=m/(1060*fibre)*250e3; auto q=detail::rod(parent,p[k],p[k+1],std::sqrt(kg/(1050*pi*soma::len(p[k+1]-p[k]))),kg,k==2 ? .1 : .6,1,s.hard); q.chain=i+1; q.link=k; q.axis={1,0,0}; if (k==0) q.swing=.3; b.rods.push_back(q); parent=int(b.rods.size())-1;
            for (double sign:{1.,-1.}) { soma::Muscle u; u.joint=parent; u.from=q.parent; u.to=parent; u.kg=m/2; u.fibre=fibre; u.force=F; u.lever=k==0 ? 1.5*lever : lever; u.sign=sign; u.slow=.5; if (k) { u.tendon=hip*.5; u.tendonArea=2.5*s.kg*9.81/std::max(1.,n*.5)*R/lever/45e6; } b.muscles.push_back(u); } }
        b.ground.push_back({parent,p[3],1e-2*hip*hip,1}); }
    b.coats.resize(b.rods.size()); for (const auto& q:b.rods) b.mass+=q.mass; b.length=T; b.height=hip+r; return b; }

inline Pace pace(const locomotion::Frame& f, const locomotion::World& w, locomotion::Gait g, int rods=3) {
    Pace p; if (!g.can || g.speed<=0) return p; locomotion::Trace t; locomotion::price<Pace::kKeys>(f,w,g,&t); p.can=true; p.speed=g.speed; p.seconds=1/g.beat; p.stride=g.speed/g.beat; p.duty=g.duty; p.way=locomotion::reached(f,g).way; p.up=t.up; p.phase.assign(std::size_t(f.legs),0); for (int k=0;k<f.legs;++k) p.phase[std::size_t((f.leg[std::size_t(k)].root-3)/rods)]=g.phase[std::size_t(k)]; return p; }      // rods: how many a leg has, leg after leg they stand after the three of the trunk

inline locomotion::Frame frame(const Stand& s) { const auto b=body(s); auto f=locomotion::frame(b); double far=1e9; for (const auto& l:s.legs) far=std::min(far,l.far);
    // GIVEN(room): feet drawn in close to each other leave a fifth of the room between them free for toes; by the feet of the drawn body.
    if (s.legs.size() && s.legs[0].thigh>0) for (const auto& a:s.legs) for (const auto& c:s.legs) if (const double room=a.foot.z-c.foot.z; room>1e-6 && std::fabs(a.foot.x-c.foot.x)<.4*room) far=std::min(far,.4*room);
    if (splayed(s)) f.spine=f.back=0;      // their back bends sideways, not up and down
    if (splayed(s) && !s.hard && f.legs==4) for (int k=0;k<f.legs;++k) { const auto& l=s.legs[std::size_t((f.leg[std::size_t(k)].root-3)/4)]; if (std::fabs(l.hip.z)>.2*s.trunk) f.leg[std::size_t(k)].reach+=std::fabs(l.foot.x)*s.back; }      // the trunk snakes, and each girdle turns with it and carries its feet to and fro, the wider they stand the farther: half of the step of a lizard
    for (int k=0;k<f.legs;++k) f.leg[std::size_t(k)].reach=std::min(f.leg[std::size_t(k)].reach,far);
    if (splayed(s)) for (int k=0;k<f.legs;++k) { auto& g=f.leg[std::size_t(k)]; g.turn=0; g.gear=1/3.; for (const auto& m:b.muscles) if (m.joint==g.root && m.sign>0) g.turn+=m.force*m.lever; }      // their hips swing the thigh round an upright axis
    return f; }

namespace detail { inline double held(const Stand& s) { if (s.legs.empty() || s.legs.size()>std::size_t(locomotion::kMostLegs)) return 0; const auto f=frame(s); double most=f.even ? 1e9 : 0; for (int k=0;k<f.legs;++k) { const auto& g=f.leg[std::size_t(k)]; if (g.share>1e-6) most=std::min(most,std::min(g.most,g.bone/locomotion::kSafe)/(g.share*s.kg*s.g)); } return most; } }
namespace detail { inline void rose(Pace& p, const Stand& was, const Stand& now) { if (!splayed(was)) return; const auto& a=was.legs[0]; const auto& b=now.legs[0]; const double out=std::hypot(a.foot.x-a.hip.x,a.foot.z-a.hip.z); p.rise=b.hip.y-a.hip.y; p.in=out>1e-9 ? 1-std::hypot(b.foot.x-b.hip.x,b.foot.z-b.hip.z)/out : 0; } }
/// How far the thigh of legs that spread may point down, rad: from the level, as at rest, to a high walk.
// GIVEN(high-walk): up to 70 degrees; alligators of 1.4 to 5.6 kg walk with it 55 down on the average, those of .25 kg 42 [Iijima et al. 2021]; by the sockets of the hip and the flanks between the legs.
inline constexpr double kDown[]{0,.35,.70,.96,1.22};
/// The posture it walks in: no higher than it takes for the slow half of its muscle to do the walking, for the fast half tires within minutes; else the one that holds most. Lizards and crocodiles rise as they grow for the same reason.
// GIVEN(slow-half): half of the muscle of such a leg is slow; by the fibres themselves, as LocomotionPose.h has them for grown bodies. All feet but one are down in a slow walk.
inline double eases(const Stand& s) { const double n=std::max<double>(3,double(s.legs.size())); return locomotion::ease((n-1)/n,.5); }
inline double posture(const Stand& s) { if (!splayed(s)) return 0; double best=0, most=-1; for (double down:kDown) { const double h=detail::held(raised(s,down)); if (h>most) { most=h; best=down; } if (h>=eases(s)) break; } return best; }
/// The order it tries them in: that one, the higher ones, then the lower ones.
inline std::vector<double> postures(const Stand& s) { const double own=posture(s); std::vector<double> o{own}; if (!splayed(s)) return o; for (double down:kDown) if (down>own) o.push_back(down); for (int i=int(std::size(kDown));i-->0;) if (kDown[i]<own) o.push_back(kDown[i]); return o; }
/// How many times its weight the weakest of its legs would hold as all of them stand, drawn in as far as they go: under 1 it cannot get up, and nobody walks long on less than 2.
inline double holds(const Stand& s) { if (!splayed(s)) return detail::held(s); double most=0; for (double down:kDown) most=std::max(most,detail::held(raised(s,down))); return most; }

/// One with its legs spread, before anything of it is drawn: m, kg. in: from the middle of the body to the hips; out: from there to the feet; thick: half the width of a leg; along: how long the row of hips is, 0 where they stand in a ring.
inline Stand spread(double kg, double g, int legs, double hip, double in, double out, double thick, double along, bool hard=false) {
    Stand s; s.kg=kg; s.g=g; s.hard=hard; s.trunk=std::max(along,2*in); const double leg=1050*soma::kPi*thick*thick*std::hypot(hip,out)*.55;
    for (int i=0;i<legs;++i) { const int pairs=std::max(1,legs/2), o=i%2 ? -1 : 1; const double q=pairs==1 ? .5 : double(i/2)/(pairs-1), a=along>0 ? o*(2.15-1.2*q) : 2*soma::kPi*(i+.5)/legs, z=along>0 ? (q-.5)*along : std::cos(a)*in, x=along>0 ? o*in : std::sin(a)*in; s.legs.push_back({{x,hip,z},{x+std::sin(a)*out,0,z+std::cos(a)*out},1e9,leg}); }
    return s; }

/// The cheapest gait at speed v whose footfalls are given: pairs from the front come down `lag` of a cycle after one another, left and right `side` apart. A twentieth of the time of locomotion::search().
inline locomotion::Gait kept(const locomotion::Frame& f, const locomotion::World& w, double v, double lag, double side, double least, double most, double quick=0) {      // quick: steps a second it would not go over, 0: any
    namespace lo=locomotion; const auto o=lo::order(f); lo::Gait best; double cost=1e300; const auto hurry=[&](const lo::Gait& g) { return quick>0 && g.beat>quick ? 1+4*(g.beat/quick-1) : 1.; };
    for (double from:{.25,.75}) { lo::detail::Tries a{least+(most-least)*from,.7,.1,lag,side,.5}; lo::Gait g; double c=lo::detail::tried<32>(f,w,o,v,a,g)*hurry(g), wide=.14;
        for (int r=0;r<5;++r,wide*=.55) for (int j=0;j<4;++j) { double& x=j==0 ? a.duty : j==1 ? a.step : j==2 ? a.hump : a.lean; const double was=x; for (double d:{wide,-wide}) { x=std::clamp(was+d,j==0 ? least : j==1 ? .1 : 0.,j==0 ? most : j==2 ? .33 : 1.); lo::Gait t; const double z=lo::detail::tried<32>(f,w,o,v,a,t)*hurry(t); if (z<c) { c=z; g=t; break; } x=was; } }
        if (c<cost) { cost=c; best=g; } }
    return best; }

/// Which leg follows which as they walk: on four legs the hind foot, then the fore foot of the same side, a quarter of the cycle between any two; on more in two sets by turns.
// GIVEN(footfall): so walk nearly all beasts [Hildebrand 1976: Science 150, 701; Cartmill et al. 2002: Zool J Linn Soc 136, 401]. Left to itself the reckoning puts feet across from each other down together, for a sixth less, as it knows nothing of standing safe; by the cost of nearly falling.
inline double lagging(int legs) { return legs==4 ? .75 : .5; }

/// At speed v, or at the one at which a metre is cheapest when v is 0. A foot stays down for seven tenths of the cycle at most, as those of living beasts do at an even walk, those of sprawlers up to .84 [Iijima et al. 2021]; these rise on their legs as far as it takes. can: false where even borrowed legs do not carry it, or it has none. The phases stand in the order of `legs`.
inline Pace walks(const Stand& drawn, double v=0, double quick=0) {
    namespace lo=locomotion; Pace none; if (drawn.legs.empty() || drawn.legs.size()>std::size_t(lo::kMostLegs)) return none; const bool wide=splayed(drawn); lo::World w; w.g=drawn.g;
    for (double down:postures(drawn)) { const Stand s=wide ? raised(drawn,down) : drawn; const auto f=frame(s); if (f.legs!=int(s.legs.size())) return none; double h=0; for (int k=0;k<f.legs;++k) h+=f.leg[std::size_t(k)].h/f.legs;
        lo::Gait best; double cost=1e300; for (double fr:{.2,.27,.35,.45,.57,.7}) { const double at=v>0 ? v : fr*std::sqrt(s.g*h); const auto g=kept(f,w,at,lagging(f.legs),.5,.52,wide ? .84 : .7,quick); const double c=g.cost+f.restW/(f.mass*at); if (g.can && c<cost) { cost=c; best=g; } if (v>0) break; }
        // GIVEN(least-step): living feet go .4 to 1.1 of the height of the hip while they are down; when only a patter of tiny steps is left, the borrowed legs do not really carry it.
        auto p=pace(f,w,best,wide ? 4 : 3); if (p.can && p.way>=.35*h) { detail::rose(p,drawn,s); return p; } if (!wide) break; }
    return none; }
/// Steps a second of one that is in no hurry: 1.62 M^-.15 of mammals and 1.21 M^-.15 of birds that walk where nobody drives them, .6 to 5400 kg, counted on films
/// [Lees et al. 2016: Sci Rep 6, 28825]; cats of 4 kg make 1.25 [Verdugo et al. 2013: BMC Vet Res 9, 129]; legs are pendulums, so under another gravity it goes by its root.
// GIVEN(leisure): counted, not reckoned, for the reckoning of the cost alone lets small bodies patter; by the cost of swinging a leg back and forth.
inline double leisure(double kg, double g, int legs) { return (legs<=2 ? 1.21 : 1.62)*std::pow(std::max(kg,1e-4),-.15)*std::sqrt(g/9.81); }
/// In a hurry: with moments off the ground (on more than four legs there need be none: so run cockroaches [Full & Tu 1991]), two fifths faster than `walk` at least. can: false if it has no such gait.
inline Pace runs(const Stand& drawn, double walk) {
    namespace lo=locomotion; Pace none; if (drawn.legs.empty() || drawn.legs.size()>std::size_t(lo::kMostLegs) || walk<=0) return none; const bool wide=splayed(drawn); lo::World w; w.g=drawn.g;
    for (double down:postures(drawn)) { const Stand s=wide ? raised(drawn,down) : drawn; const auto f=frame(s); if (f.legs!=int(s.legs.size())) return none;
        lo::Gait best; double cost=1e300; for (double fast:{1.45,1.8,2.3,3.,4.}) for (double side:{.5,.2}) { if (side<.5 && f.legs!=4) continue; const double at=fast*walk; const auto g=kept(f,w,at,.5,side,.15,f.legs>4 ? .6 : .49); const double c=g.cost+f.restW/(f.mass*at); if (g.can && c<cost) { cost=c; best=g; } }
        auto p=pace(f,w,best,wide ? 4 : 3); if (p.can) { detail::rose(p,drawn,s); return p; } if (!wide) break; }
    return none; }

/// Beats of a wing a second at speed v; both: m from tip to tip; sweep: rad to either side.
inline double beats(double v, double both, double sweep) { return locomotion::kStrouhal*v/(both*std::sin(std::min(sweep,1.5))); }

} // namespace aiverse::genesis::paces

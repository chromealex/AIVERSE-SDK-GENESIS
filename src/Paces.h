#pragma once
// How a drawn body walks, runs, flies and swims. A body of Creature.h or MindBody.h has a skin and joints but no muscles to reckon with, so it borrows those of living
// animals of its weight: levers of the leg, fibres and share of muscle as they were measured from the cockroach to the elephant. What follows from them, how long a foot
// stays down, how far it goes, which leg follows which, how high the body rises and how fast it pays to go under this gravity, is reckoned by Locomotion.h.
// A body that grew (Soma.h) has muscles of its own and does not come here: it goes through IntegumentSoma.h.
#include "Locomotion.h"

namespace aiverse::genesis::paces {

/// Metres, kg, m/s2; x to the left, y up, z forward, the middle of the trunk over 0, 0.
struct Stand {
    struct Leg { soma::V hip, foot; double far=1e9, kg=0; };      // kg: what the drawn leg weighs, 0: as those of living animals; far: how far fore and aft the drawn leg can set its foot, m to either side
    double kg=1, trunk=1, g=9.81; bool warm=true, hard=false; double back=.25; std::vector<Leg> legs;      // hard: under a shell; back: rad a joint of the back bends
};
struct Pace {
    bool can=false; double speed=0, seconds=0, stride=0, duty=.6, way=0; std::vector<double> phase, up;      // stride: m in one cycle; way: m a foot goes while it is down; phase: when it comes down, share of the cycle; up: m of the trunk over its mean, kKeys of them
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
inline bool splayed(const Stand& s) { double out=0, high=0; for (const auto& l:s.legs) { out+=std::hypot(l.foot.x-l.hip.x,l.foot.z-l.hip.z); high+=l.hip.y-l.foot.y; } return !s.legs.empty() && out>.6*high; }
/// The body such a one stands for: the thigh goes out to the side, the shank comes down from the knee, and muscles that press the thigh down carry the weight at the whole length of it.
// GIVEN(sprawler): a leg is .05 of the body where the drawn one is not weighed, .55 of it muscle, .3 of that presses down, .3 swings it fore and aft, .2 is at the knee, .1 at the foot; levers .15 of the thigh,
// fibres three times their lever, which lets a joint go through 1.5 rad for half of the length of a fibre; by muscles of the drawn body itself. Checked on alligators [Iijima et al. 2021: J Exp Biol 224, jeb242990], tests/Locomotion.cpp.
inline soma::Body sprawler(const Stand& s) {
    using soma::V; constexpr double pi=soma::kPi; soma::Body b; const int n=int(s.legs.size()); b.life.warm=s.warm; b.life.bodyC=s.warm ? 38 : 30; b.life.restW=(s.warm ? 3.4 : .35)*std::pow(s.kg,.75); b.life.oxygenW=(s.warm ? 40 : 4)*std::pow(s.kg,.85);
    double hip=0, legs=0; const auto weighs=[&](const Stand::Leg& l) { return l.kg>0 ? std::min(l.kg,.6*s.kg/n) : std::min(.05,.3/n)*s.kg; }; for (const auto& l:s.legs) { hip+=(l.hip.y-l.foot.y)/n; legs+=weighs(l); } const double trunk=s.kg-legs, r=std::sqrt(trunk/(1050*pi*s.trunk)), T=s.trunk;
    for (int i=0;i<3;++i) { auto q=detail::rod(i-1,{0,hip,T/2-T/3*i},{0,hip,T/2-T/3*(i+1)},r,trunk/3,.25,0,s.hard); q.low=-s.back; q.high=s.back; b.rods.push_back(q); }
    for (int i=0;i<n;++i) { const auto& l=s.legs[std::size_t(i)]; const double legKg=weighs(l), Mm=.55*legKg; const V h{l.hip.x,l.foot.y+hip,l.hip.z}, e=l.foot, out{e.x-h.x,0,e.z-h.z}, away=soma::len(out)>1e-6 ? soma::unit(out) : V{1,0,0}, across=soma::cross({0,1,0},away); const double thigh=soma::len(out)*.85, lever=.15*thigh;
        const V knee=h+away*thigh, p[5]={h,h+away*(.1*thigh),knee,knee+(e-knee)*.7,e}; const double part[4]={.1,.5,.3,.1}, moves[4]={.3,.35,.2,.1}; int parent=std::clamp(int((T/2-h.z)/(T/3)),0,2);
        for (int k=0;k<4;++k) { const double kg=legKg*part[k], len=soma::len(p[k+1]-p[k]); auto q=detail::rod(parent,p[k],p[k+1],std::sqrt(kg/(1050*pi*len)),kg,.55,1,s.hard); q.chain=i+1; q.link=k; q.axis=k ? across : V{0,1,0}; q.low=-.8; q.high=.8; b.rods.push_back(q); parent=int(b.rods.size())-1;
            const double down=soma::dot(q.axis,soma::cross(e-p[k],{0,1,0}))>0 ? -1 : 1; for (double sign:{1.,-1.}) { soma::Muscle u; u.joint=parent; u.from=q.parent; u.to=parent; u.kg=Mm*moves[k]*(k==0 ? .5 : sign==down ? .85 : .15); u.lever=lever; u.fibre=3*lever; u.force=u.kg/(1060*u.fibre)*250e3; u.sign=sign; u.slow=.5; b.muscles.push_back(u); } }
        b.ground.push_back({parent,p[4],1e-2*hip*hip,1}); }
    b.coats.resize(b.rods.size()); for (const auto& q:b.rods) b.mass+=q.mass; b.length=T; b.height=hip+r; return b; }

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

inline locomotion::Frame frame(const Stand& s) { const auto b=body(s); auto f=locomotion::frame(b); double far=1e9; for (const auto& l:s.legs) far=std::min(far,l.far); for (int k=0;k<f.legs;++k) f.leg[std::size_t(k)].reach=std::min(f.leg[std::size_t(k)].reach,far);
    if (splayed(s)) for (int k=0;k<f.legs;++k) { auto& g=f.leg[std::size_t(k)]; g.turn=0; g.gear=1/3.; for (const auto& m:b.muscles) if (m.joint==g.root && m.sign>0) g.turn+=m.force*m.lever; }      // their hips swing the thigh round an upright axis
    return f; }

/// How many times its weight the weakest of its legs would hold as all of them stand: under 1 it cannot get up, and nobody walks long on less than 2. Of an alligator of 6 kg 3.4, of one of 200 kg 1: it lies on its belly.
inline double holds(const Stand& s) { if (s.legs.empty() || s.legs.size()>std::size_t(locomotion::kMostLegs)) return 0; const auto f=frame(s); double most=f.even ? 1e9 : 0; for (int k=0;k<f.legs;++k) { const auto& g=f.leg[std::size_t(k)]; if (g.share>1e-6) most=std::min(most,std::min(g.most,g.bone/locomotion::kSafe)/(g.share*s.kg*s.g)); } return most; }

/// One with its legs spread, before anything of it is drawn: m, kg. in: from the middle of the body to the hips; out: from there to the feet; thick: half the width of a leg; along: how long the row of hips is, 0 where they stand in a ring.
inline Stand spread(double kg, double g, int legs, double hip, double in, double out, double thick, double along, bool hard=false) {
    Stand s; s.kg=kg; s.g=g; s.hard=hard; s.trunk=std::max(along,2*in); const double leg=1050*soma::kPi*thick*thick*std::hypot(hip,out)*.55;
    for (int i=0;i<legs;++i) { const int pairs=std::max(1,legs/2), o=i%2 ? -1 : 1; const double q=pairs==1 ? .5 : double(i/2)/(pairs-1), a=along>0 ? o*(2.15-1.2*q) : 2*soma::kPi*(i+.5)/legs, z=along>0 ? (q-.5)*along : std::cos(a)*in, x=along>0 ? o*in : std::sin(a)*in; s.legs.push_back({{x,hip,z},{x+std::sin(a)*out,0,z+std::cos(a)*out},1e9,leg}); }
    return s; }

/// The cheapest gait at speed v whose footfalls are given: pairs from the front come down `lag` of a cycle after one another, left and right `side` apart. A twentieth of the time of locomotion::search().
inline locomotion::Gait kept(const locomotion::Frame& f, const locomotion::World& w, double v, double lag, double side, double least, double most) {
    namespace lo=locomotion; const auto o=lo::order(f); lo::Gait best; double cost=1e300;
    for (double from:{.25,.75}) { lo::detail::Tries a{least+(most-least)*from,.7,.1,lag,side,.5}; lo::Gait g; double c=lo::detail::tried<32>(f,w,o,v,a,g), wide=.14;
        for (int r=0;r<5;++r,wide*=.55) for (int j=0;j<4;++j) { double& x=j==0 ? a.duty : j==1 ? a.step : j==2 ? a.hump : a.lean; const double was=x; for (double d:{wide,-wide}) { x=std::clamp(was+d,j==0 ? least : j==1 ? .1 : 0.,j==0 ? most : j==2 ? .33 : 1.); lo::Gait t; const double z=lo::detail::tried<32>(f,w,o,v,a,t); if (z<c) { c=z; g=t; break; } x=was; } }
        if (c<cost) { cost=c; best=g; } }
    return best; }

/// Which leg follows which as they walk: on four legs the hind foot, then the fore foot of the same side, a quarter of the cycle between any two; on more in two sets by turns.
// GIVEN(footfall): so walk nearly all beasts [Hildebrand 1976: Science 150, 701; Cartmill et al. 2002: Zool J Linn Soc 136, 401]. Left to itself the reckoning puts feet across from each other down together, for a sixth less, as it knows nothing of standing safe; by the cost of nearly falling.
inline double lagging(int legs) { return legs==4 ? .75 : .5; }

/// At speed v, or at the one at which a metre is cheapest when v is 0. A foot stays down for seven tenths of the cycle at most, as those of living beasts do at an even walk, those of sprawlers up to .84 [Iijima et al. 2021]. can: false where even borrowed legs do not carry it, or it has none. The phases stand in the order of `legs`.
inline Pace walks(const Stand& s, double v=0) {
    namespace lo=locomotion; Pace none; if (s.legs.empty() || s.legs.size()>std::size_t(lo::kMostLegs)) return none; const auto f=frame(s); if (f.legs!=int(s.legs.size())) return none; lo::World w; w.g=s.g; double h=0; for (int k=0;k<f.legs;++k) h+=f.leg[std::size_t(k)].h/f.legs;
    lo::Gait best; double cost=1e300; for (double fr:{.2,.27,.35,.45,.57,.7}) { const double at=v>0 ? v : fr*std::sqrt(s.g*h); const auto g=kept(f,w,at,lagging(f.legs),.5,.52,splayed(s) ? .84 : .7); const double c=g.cost+f.restW/(f.mass*at); if (g.can && c<cost) { cost=c; best=g; } if (v>0) break; }
    // GIVEN(least-step): living feet go .4 to 1.1 of the height of the hip while they are down; when only a patter of tiny steps is left, the borrowed legs do not really carry it.
    const auto p=pace(f,w,best,splayed(s) ? 4 : 3); return p.can && p.way<.35*h ? none : p; }
/// In a hurry: with moments off the ground (on more than four legs there need be none: so run cockroaches [Full & Tu 1991]), two fifths faster than `walk` at least. can: false if it has no such gait.
inline Pace runs(const Stand& s, double walk) {
    namespace lo=locomotion; Pace none; if (s.legs.empty() || s.legs.size()>std::size_t(lo::kMostLegs) || walk<=0) return none; const auto f=frame(s); if (f.legs!=int(s.legs.size())) return none; lo::World w; w.g=s.g;
    lo::Gait best; double cost=1e300; for (double fast:{1.45,1.8,2.3,3.,4.}) for (double side:{.5,.2}) { if (side<.5 && f.legs!=4) continue; const double at=fast*walk; const auto g=kept(f,w,at,.5,side,.15,f.legs>4 ? .6 : .49); const double c=g.cost+f.restW/(f.mass*at); if (g.can && c<cost) { cost=c; best=g; } }
    return pace(f,w,best,splayed(s) ? 4 : 3); }

/// Beats of a wing a second at speed v; both: m from tip to tip; sweep: rad to either side.
inline double beats(double v, double both, double sweep) { return locomotion::kStrouhal*v/(both*std::sin(std::min(sweep,1.5))); }

} // namespace aiverse::genesis::paces

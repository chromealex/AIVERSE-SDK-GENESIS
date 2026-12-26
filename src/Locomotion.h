#pragma once
// GENESIS, how a body moves: whether what grew can stand, walk, run, swim, fly, climb or crawl on its planet, how fast, at what price, and which gait pays it best.
// Reads a body as matter (Soma.h) and the ground, air and water round it. There is no list of gaits here and no word for a leg, a wing or a fin: a chain of rods
// that touches the ground pushes the ground, a skin that muscles can swing pushes water or air. A gait is a set of numbers (how long a foot stays down, how long the step
// is, who follows whom) and the numbers are searched for the lowest price; what we would call it is said afterwards, by its footfalls (name()).
//
// Two depths over the same physics:
//   quick()   for selection: some tens of microseconds, no memory taken once a Frame is made
//   stroll()  the gait of a body at ease, a foot always down; run() the one in a hurry, if it has any
//   search()  for the scene: milliseconds, every leg free to choose its own moment, with the path of the body and the force under every foot
//
// The price of a step (all from the body, none by kind):
//   work      a leg presses with a smooth pulse along the line from foot to hip; the body moves as these forces push it (up, forward, pitch); force times speed along
//             the leg is work, less what the tendons keep and give back. Muscle takes four joules for one of push and gives 1.2 of braking for one [Margaria 1968]
//   holding   a muscle that carries load burns even if it does not move: a price for every contraction of every kilogram of muscle that has to be switched on
//             [Kram & Taylor 1990: Nature 346, 265]; how much has to be switched on follows from the levers of the joints
//   swing     a leg is a pendulum; to swing it faster than it falls costs work
// Limits: force and speed of the fibres (Hill), strength of the hard parts in compression and bending, reach of the joints, grip of the foot, air for the muscles.
//
// Not here: turning, uneven ground, balance as a skill of nerves, flapping stroke by stroke, waves on the water. Sources and errors: docs/locomotion.md.
#include "Soma.h"

namespace aiverse::genesis::locomotion {

using soma::Body; using soma::V; inline constexpr double kPi=soma::kPi;

struct World { double g=9.81, airDense=1.225, airThick=1.8e-5, waterDense=1000, waterThick=1.1e-3, warmC=15; double grip=.8; bool water=true, air=true; };      // kg/m3, Pa s; grip: friction of flat skin on this ground

// ---- numbers of living matter
inline constexpr double kPull=250e3;            // Pa: vertebrate muscle 200 to 300, the same for all sizes [Rospars & Meyer-Vernet 2016]
inline constexpr double kPush=4, kBrake=1/1.2;   // joules burnt for a joule of push, and for one of braking [Margaria 1968]
inline constexpr double kFlesh=1060;            // kg/m3
inline constexpr double kSinew=1.5e9;           // Pa: tendon of mammals of all sizes [Pollock & Shadwick 1994; Bennett et al. 1986: 1.2 to 1.5]
inline constexpr double kSafe=2;                // times the peak load that hard parts are to outlast [Biewener 1993: animals keep 2 to 10]
// GIVEN(contraction): joules burnt to switch on a kilogram of muscle once, over the work it does. One number, set on the price of running of 19 animals from cockroach to elephant; by the chemistry of calcium and cross bridges.
inline constexpr double kSwitch=55;
// GIVEN(fold): a leg swings forward bent, with half of its inertia; by the joints it has.
inline constexpr double kFold=.5;
// GIVEN(lean): moving feet can be set ten degrees inwards at most, as far as it pays; by the joints of the hip.
inline constexpr double kLean=.17;
// GIVEN(foot-pulse): the push of a foot is a half sine with one free hump; by search() with free pulses where it matters.
// GIVEN(wing): drag of a wing .014 + 2.6/sqrt(Re), of a body .2 of its section, greatest lift 1.6; by the shape of the wing.
// GIVEN(springs): a chest of chitin gives back two fifths of the work of tossing the wings, of 25 to 60 % measured on a hawkmoth [Gau et al. 2019: J R Soc Interface 16, 20190543]; one of bone gives back nothing, but such a wing is folded on its way up, which spares a quarter [van den Berg & Rayner 1995: J Exp Biol 198, 1655]; by the stiffness of the chest and the joints of the wing.
inline constexpr double kSprings=.4, kFolds=.25;
// GIVEN(downstroke): birds pull their wings down for .63 to .70 of a beat [pigeon and quail, in Askew et al. 2001: J Exp Biol 204, 3587] and up for the rest, and a muscle gives power in proportion to the part of the cycle in which it shortens [Askew & Marsh 1997: J Exp Biol 200, 3119]; with a sixth of the muscle for the way up that makes .6 of a beat, against half of it where the chest springs to and fro; by the push of the air on the wing.
inline constexpr double kPulls=.6;
// GIVEN(slow-beat): the tips go up and down by no less than a fifth of the way flown in a beat, the least that flying and swimming animals keep to, .2 to .4 [Taylor et al. 2003: Nature 425, 707]; by the push of the wing as it goes down.
inline constexpr double kStrouhal=.2;
// GIVEN(sucker): a sucker or a sticky pad holds 20 kPa; by its make.
// GIVEN(swimmer-drag): wetted skin 1.2 times that of the rods, form 1.2; a body that waves has three times the drag of a stiff one [Webb 1992, in Alexander 2005]; by the shape of the body.

inline double hill(double u) { return u>=1 ? 0 : u<=0 ? 1 : (1-u)/(1+4*u); }                // share of the force left to a fibre that shortens at u of its greatest speed
/// Greatest speed of fibres, lengths a second. Slow and fast fibres of mouse and man at 12 C [Pellegrino et al. 2003: J Physiol 546, 677], carried to 37 C with Q10 1.85.
// GIVEN(cold-muscle): a kind that lives cold has fibres made for it, so that between kinds ten degrees change only a third; by the chemistry of its muscle.
inline double fibreRate(double kg, double slow, double bodyC) { const double q=4.65*std::pow(1.35,(bodyC-37)/10), m=std::log(std::max(kg,1e-9)/75); return q*(slow*.28*std::exp(-.205*m)+(1-slow)*1.17*std::exp(-.117*m)); }

/// A chain that touches the ground, as the step sees it. z forward, from the centre of mass.
struct Leg { double x=0, z=0, h=0, len=0, reach=0, share=0, most=0, bone=0, volume=0, kg=0, inertia=0, spring=0, grip=0, pad=0, lean=0, side=0, thick=0, sole=0, set=0, turn=0, gear=0; int root=-1, pair=0, row=0; };
//   h: foot to hip, up; reach: how far the foot goes to either side of its place; share: of the weight at rest; most: N its muscles hold; bone: N its hard parts outlast; volume: m, muscle to switch on for a newton, times its pull (m3 Pa / N);
//   inertia: about the hip; spring: m/N given by its tendons; pad: m2; lean: m it can be set inwards without meeting the other side; side: like volume, for each metre it is set inwards, m; thick: m; sole: m it bears before and behind its middle;
//   turn: Nm the muscles of the hip hold as the leg goes fore and aft, the weaker way; gear: lengths of its fibres that go by for a radian of it;
//   set: m ahead of its place at rest where it has to stand to keep the balance, z has it in; pair: counted from the front; row: the same on its own side of the body
inline constexpr int kMostLegs=24;
/// A skin that muscles swing, or the whole body as it bends
struct Paddle { double area=0, span=0, sweep=0, kg=0, rate=0, inertia=0, spares=0, pulls=.5, chest=0, thick=0, coat=0; };       // sweep: rad to either side; kg: muscle that swings it; rate: its fibres' lengths a second; inertia: of all of them about the axis they are swung round; spares: share of the work of tossing them that a springy chest gives back; pulls: part of a beat in which its muscle shortens; chest: m2 of the trunk over that muscle; thick: m; coat: m2 K/W of fur, fat and skin on it
struct Frame {
    std::array<Leg,kMostLegs> leg; int legs=0, spare=0; bool even=false;      // spare: legs after these that are held up; even: the weight lies over the feet
    double mass=0, height=0, length=0, pitch=0, skin=0, front=0, volume=0, rate=5, trunkKg=0, bend=0, spine=0, back=0, roll=0, thickness=0, restW=0, oxygenW=0, bodyC=20;      // height: of the centre of mass; pitch: moment about it across the body; skin, front: m2; trunkKg: muscle along the trunk; bend: rad it can bend in all; spine: rad each end of it turns up and down between the legs, back: the same whether it helps the legs or not; roll: moment along the body, kg m2
    Paddle wing, fin; double claw=0, stick=0;       // claw: legs that end in claws; stick: m2 of suckers
};

namespace detail {
inline int trunkOf(const Body& b, int r) { while (r>0 && b.rods[std::size_t(r)].order>0 && b.rods[std::size_t(b.rods[std::size_t(r)].parent)].order>0) r=b.rods[std::size_t(r)].parent; return r; }
/// Bending and pressing of one rod: how many newtons at the foot its hard part outlasts.
inline double outlasts(const soma::Rod& r, V foot, double pull) {
    if (r.hardR<=0 || r.hardT<=0 || r.strong<=0) return 1e30;
    const double in=std::max(0.,r.hardR-r.hardT), A=kPi*(r.hardR*r.hardR-in*in), Z=kPi*(std::pow(r.hardR,4)-std::pow(in,4))/(4*r.hardR); const V d=r.b-r.a; const double l=soma::len(d), across=std::sqrt(d.x*d.x+d.z*d.z), out=std::hypot(foot.x-r.a.x,foot.z-r.a.z);
    // The wall of a thin tube dents before it breaks, at half of what theory gives a flawless one [Taylor & Dirks 2012: J R Soc Interface 9, 677], as Skeleton.h has it.
    const double strong=r.stiff>0 && in>0 ? std::min(r.strong,.5*.605*r.stiff*r.hardT/r.hardR) : r.strong;
    return strong/((1+pull)/A+(r.order>1 ? std::min(across,out) : across)*.5/Z);      // the muscles that run beside a bone take half of its bending; a toe that lies on the ground is bent only as far out as the ground presses on it
}
}

/// Which legs carry, how much of the weight each and in what order they stand; frame() ends with it.
inline void stand(Frame& f) {
    const auto carry=[&] {
        // How the weight falls on them at rest: on the strong more than on the weak, as the balance allows. Where it lies before or behind all of them they are set under it, as birds do, and lose as much of their step.
    { double most=0, room=1e30, sole=1e30, tall=0, mid=0; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; most=std::max(most,std::min(g.most,g.bone/kSafe)); room=std::min(room,.5*g.reach); sole=std::min(sole,g.sole); tall+=g.h/f.legs; mid+=g.z/f.legs; }
      std::array<bool,kMostLegs> idle{}; const auto once=[&](double by) { double a=0,x=0,z=0,xx=0,xz=0,zz=0; const double e=1e-4*tall*tall; const auto part=[&](int k) { const Leg& g=f.leg[std::size_t(k)]; const double q=most>0 ? std::min(g.most,g.bone/kSafe)/most : 1; return idle[std::size_t(k)] ? 0. : q*q+1e-6; }; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; const double q=part(k), u=g.z+by; a+=q; x+=q*g.x; z+=q*u; xx+=q*g.x*g.x; xz+=q*g.x*u; zz+=q*u*u; }
          x/=a; z/=a; const double A=xx/a-x*x+e, B=xz/a-x*z, C=zz/a-z*z+e, D=A*C-B*B, want=z>0 ? -std::max(0.,z-sole) : std::max(0.,-z-sole), p=(-x*C-want*B)/D, r=(want*A+x*B)/D; double off=0; bool fair=true; for (int k=0;k<f.legs;++k) { Leg& g=f.leg[std::size_t(k)]; g.share=part(k)/a*(1+p*(g.x-x)+r*(g.z+by-z)); if (g.share<0) idle[std::size_t(k)]=true, fair=false; off+=g.share*(g.z+by); } return !fair ? 0 : std::fabs(off)<=sole+.02*tall ? 1 : -1; };
      const auto bear=[&](double by) { idle.fill(false); int is=0; for (int i=0;i<f.legs && !is;++i) is=once(by); return is>0; };      // a foot that would have to pull hangs instead
      double by=0; f.even=f.legs>0 && bear(0); for (int i=1;i<=8 && !f.even && f.legs>0;++i) { by=std::copysign(std::min(i/8.*std::fabs(mid),room),-mid); f.even=bear(by); } if (f.even) for (int k=0;k<f.legs;++k) { Leg& g=f.leg[std::size_t(k)]; g.z+=by; g.set=by; g.reach-=std::fabs(by); } }
    };
    // Legs that hardly reach would hold the others to their own short step. Where the rest can do without them they are lifted.
    for (int k=0;k<f.legs;++k) f.leg[std::size_t(k)].set=0; carry(); if (f.legs>2) { const auto worth=[](const Frame& a) { double reach=1e30, hold=1e30; for (int k=0;k<a.legs;++k) { const Leg& g=a.leg[std::size_t(k)]; reach=std::min(reach,g.reach/g.h); if (g.share>1e-3) hold=std::min(hold,std::min(g.most,g.bone/kSafe)/(g.share*a.mass*9.81)); } return !a.even ? 0 : reach*std::min(hold,5.); }; Frame all=f, best=f; double most=1.5*worth(f); std::stable_sort(all.leg.begin(),all.leg.begin()+all.legs,[](const Leg& a,const Leg& b) { return a.reach+std::fabs(a.set)>b.reach+std::fabs(b.set); });
        for (int n=all.legs;n-->2;) { f=all; for (int k=0;k<f.legs;++k) { Leg& g=f.leg[std::size_t(k)]; g.z-=g.set; g.reach+=std::fabs(g.set); g.set=0; } f.spare=all.legs-n; f.legs=n; carry(); const double now=worth(f); if (now>most) { most=now; best=f; } } f=best; }
    f.spine=f.back; for (int k=0;k<f.legs;++k) f.leg[std::size_t(k)].row=0;
    { std::array<int,kMostLegs> by{}; for (int k=0;k<f.legs;++k) by[std::size_t(k)]=k; std::sort(by.begin(),by.begin()+f.legs,[&](int p,int q) { return f.leg[std::size_t(p)].z>f.leg[std::size_t(q)].z; }); int p=-1; double at=1e30; for (int i=0;i<f.legs;++i) { Leg& g=f.leg[std::size_t(by[std::size_t(i)])]; if (at-g.z>.02*f.length) { ++p; at=g.z; } g.pair=std::max(p,0); for (int j=0;j<i;++j) g.row+=(f.leg[std::size_t(by[std::size_t(j)])].x<0)==(g.x<0); } if (p<1) f.spine=0; }
}

/// The muscles of the limbs with fibres as long as their joints ask for. Descent.h lays them along the whole limb, and so thin a knee would not hold its own body; an animal packs the same flesh into short fibres and a long tendon. What a muscle then turns a joint with is its bulk over the angle it has to go through, whatever its lever. Slanting fibres hand their pull over to the sheet of sinew beside them bit by bit, so of that length only a third stretches as a tendon would.
// GIVEN(fibre): over the whole range of its joint a muscle shortens by .8 of its fibres. Of 100 degrees the muscles of our elbow take .28 to .56 [Murray et al. 2000: J Biomech 33, 943], so .4 to .8 of its whole turn; the vasti, with fibres of 9.9 cm [Ward et al. 2009: Clin Orthop 467, 1074] and a lever of 4, about 1; by what force and speed its work asks for.
inline constexpr double kShortens=.8;
inline Body fibred(Body b) { for (auto& m:b.muscles) { const auto& r=b.rods[std::size_t(m.joint)]; const double far=m.fibre+m.tendon, turns=r.high-r.low; if (r.order<1 || m.area<=0 || m.lever<=0 || turns<=0 || far<=0) continue; const double pull=m.force/m.area; const double was=m.fibre; m.fibre=std::min(m.lever*turns/kShortens,.9*far); m.area=m.kg/(kFlesh*m.fibre); m.force=pull*m.area; m.tendon=std::max(.1*far,m.tendon+(was-m.fibre)/3); m.tendonArea=m.force/3e7; } return b; }

/// The body as the step sees it.
inline Frame frame(const Body& b) {
    Frame f; f.mass=b.mass; f.length=b.length; f.restW=b.life.restW; f.oxygenW=b.life.oxygenW; f.bodyC=b.life.bodyC; const int n=int(b.rods.size()); V c; double low=1e30, slow=0, all=0;
    for (const auto& r:b.rods) { c=c+r.centre*(r.mass/b.mass); for (V p:{r.a,r.b}) low=std::min(low,p.y); }
    if (!b.ground.empty()) { low=1e30; for (const auto& t:b.ground) low=std::min(low,t.at.y); }
    f.height=std::max(c.y-low,1e-6); std::vector<char> limb(std::size_t(n),0); std::vector<double> sum(static_cast<std::size_t>(n),0.);
    for (const auto& m:b.muscles) { slow+=m.slow*m.kg; all+=m.kg; } slow=all>0 ? slow/all : .5; f.rate=fibreRate(b.mass,slow,f.bodyC);
    for (const auto& t:b.ground) { const int root=detail::trunkOf(b,t.rod); if (b.rods[std::size_t(root)].order<1) { f.stick+=t.grip==2 ? t.area : 0; continue; } int k=0; while (k<f.legs && f.leg[std::size_t(k)].root!=root) ++k; if (k==f.legs) { if (k==kMostLegs) continue; f.leg[std::size_t(f.legs++)].root=root; } f.leg[std::size_t(k)].pad+=t.area; }
    const auto inLimb=[&](int r,int root) { while (r>root) r=b.rods[std::size_t(r)].parent; return r==root; };
    for (int k=0;k<f.legs;++k) { Leg& g=f.leg[std::size_t(k)]; V foot; double w=0; int tip=g.root, claws=0;
        for (const auto& t:b.ground) if (detail::trunkOf(b,t.rod)==g.root) { const double a=std::max(t.area,1e-12); foot=foot+t.at*a; w+=a; if (t.rod>tip) tip=t.rod; claws|=t.grip==1; if (t.grip==2) f.stick+=t.area; } foot=foot*(1/w); for (const auto& t:b.ground) if (detail::trunkOf(b,t.rod)==g.root) g.sole=std::max(g.sole,std::fabs(t.at.z-foot.z)+.5*std::sqrt(std::max(t.area,0.))); if (claws) f.claw+=1;
        const V hip=b.rods[std::size_t(g.root)].a; g.x=foot.x-c.x; g.z=foot.z-c.z; g.h=std::max(hip.y-foot.y,1e-6); double excursion=0, straight=0; g.most=1e30; g.bone=1e30;
        // Every rod between the ground and the hip carries what stands beyond it: a leg on several toes gives each a part.
        for (int r=g.root;r<n;++r) if (inLimb(r,g.root)) { const auto& rod=b.rods[std::size_t(r)]; V at; double on=0; for (const auto& t:b.ground) { int q=t.rod; while (q>r) q=b.rods[std::size_t(q)].parent; if (q==r) { const double a=std::max(t.area,1e-12); at=at+t.at*a; on+=a; } } if (on<=0) continue; at=at*(1/on); const double part=on/w; double need=0, volume=0, give=0, pulls=0;
            const V moment=soma::cross((at-rod.a)*part,{0,1,0}); const auto hinge=[&](V axis,bool main) { const double M=soma::dot(axis,moment); double hold=0, muscle=0, soft=0;      // the turn a newton under the foot makes, and what muscles hold against it
                for (const auto& m:b.muscles) if (m.joint==r && m.lever>0 && (!main || m.sign*M<0)) { hold+=m.force*m.lever; muscle+=m.force*m.fibre; if (m.tendonArea>0) soft+=m.force*m.force*m.tendon/(kSinew*m.tendonArea); }
                if (hold<=0 && rod.bendPa>0) { const double r1=.5*(rod.wideA+rod.highA); hold=rod.bendPa*kPi*r1*r1*r1/4; muscle=hold/std::max(r1,1e-9)*soma::len(rod.b-rod.a); }      // flesh that stiffens itself
                const double a=std::fabs(M); if (a<1e-4*g.h) return; const bool toe=rod.order>1; if (hold<=0) { if (!toe) g.most=0; return; } need=a/hold; if (toe) need=std::min(need,f.legs/std::max(b.mass*9.81,1e-30)); else g.most=std::min(g.most,1/need);      // under more weight than a toe can hold the ground presses nearer to its root, so a toe does not set the limit
                 volume+=need*muscle; give+=need*need*soft; pulls=std::max(pulls,need*hold/std::max(.5*(rod.wideA+rod.highA),1e-9)); };
            hinge(rod.axis,true); g.volume+=volume; g.spring+=give; g.bone=std::min(g.bone,detail::outlasts(rod,at,pulls/part)/part); }
        for (int r=tip;;r=b.rods[std::size_t(r)].parent) { const auto& rod=b.rods[std::size_t(r)]; straight+=soma::len(rod.b-rod.a); const V arm=foot-rod.a;
            const double turn=std::fabs(soma::dot(soma::cross(rod.axis,arm),{0,0,1})), side=std::fabs(soma::dot(soma::cross(rod.up,arm),{0,0,1})), roll=std::fabs(soma::dot(soma::cross(soma::unit(rod.b-rod.a),arm),{0,0,1})); excursion+=.5*(rod.high-rod.low)*turn+rod.swing*side+rod.twist*roll; g.lean+=.5*(rod.high-rod.low)*std::fabs(soma::cross(rod.axis,arm).x)+rod.swing*std::fabs(soma::cross(rod.up,arm).x); if (r==g.root) break; }
        for (int r=g.root;r<n;++r) if (inLimb(r,g.root)) { limb[std::size_t(r)]=1; const auto& rod=b.rods[std::size_t(r)]; const V d=rod.centre-hip; g.kg+=rod.kg[soma::muscle]; g.inertia+=rod.mass*(d.y*d.y+d.z*d.z)+rod.inertia[0]; }
        g.len=std::max(straight,g.h); const double aside=foot.x-hip.x, ahead=std::fabs(foot.z-hip.z); g.reach=std::min({excursion,std::sqrt(std::max({0.,g.len*g.len*.98-(g.h*g.h+aside*aside)*.94,ahead*ahead+.06*g.h*g.h}))-ahead,.7*g.h+.3*std::fabs(aside)}); g.reach=std::max(g.reach,0.);      // over flat ground; three hundredths of the leg up or down are left to the flesh of the foot
        g.grip=claws ? 1.2 : -1; g.thick=.5*(b.rods[std::size_t(tip)].wideA+b.rods[std::size_t(tip)].wideB); g.lean=std::min({g.lean,kLean*g.h,std::max(0.,std::fabs(g.x)-1.2*g.thick)}); double turn=0, bulk=0; for (const auto& m:b.muscles) if (m.joint==g.root && m.lever>0) { turn+=m.force*m.lever; bulk+=m.force*m.fibre; } g.side=turn>0 ? bulk/turn : 0;
        { double way[2]{}, gear=0; const double fore=std::fabs(b.rods[std::size_t(g.root)].axis.x); for (const auto& m:b.muscles) if (m.joint==g.root && m.lever>0 && m.fibre>0) { const double q=m.force*m.lever*fore; way[m.sign>0]+=q; gear+=q*m.lever/m.fibre; } g.turn=std::min(way[0],way[1]); g.gear=way[0]+way[1]>0 ? gear/(way[0]+way[1]) : 0; } }      // set inwards, a foot no longer stands under its hip, and muscles of the hip hold what that turns
   
    for (int i=0;i<n;++i) { const auto& r=b.rods[std::size_t(i)]; const double l=soma::len(r.b-r.a), p=.5*(r.wideA+r.wideB), q=.5*(r.highA+r.highB); const V d=r.centre-c; f.skin+=kPi*(p+q)*l; f.volume+=kPi*p*q*l; const V a=soma::unit(r.b-r.a); if (!limb[std::size_t(i)] && r.order==0) { f.front=std::max(f.front,kPi*p*q); f.thickness=std::max(f.thickness,2*q); f.trunkKg+=r.kg[soma::muscle]; f.bend+=i ? std::max(r.swing,.5*(r.high-r.low)) : 0; if (r.bendPa>0) f.bend+=.6; if (i && std::fabs(r.axis.x)>.5) f.spine+=.25*(r.high-r.low); }
        f.roll+=r.mass*(d.x*d.x+d.y*d.y)+r.inertia[2]*std::fabs(a.z)+r.inertia[0]*(1-std::fabs(a.z)); f.pitch+=r.mass*(d.y*d.y+d.z*d.z)+r.inertia[0]*std::fabs(a.z)+r.inertia[2]*(1-std::fabs(a.z)); }
    f.front=std::max(f.front,1e-12); f.spine=std::min(f.spine,.6);
    f.back=f.spine; stand(f);
    for (const auto& m:b.membranes) { if (m.rods.empty() || m.edge.empty()) continue; const int root=detail::trunkOf(b,m.rods[0]); double reach=0, sweep=0, kg=0, fibre=0; for (const auto* row:{&m.edge,&m.rim}) for (V p:*row) reach=std::max(reach,std::fabs(p.x-c.x)); const auto& rod=b.rods[std::size_t(root)];
        sweep=std::max({.5*(rod.high-rod.low),rod.swing}); for (const auto& u:b.muscles) if (u.joint==root) { kg+=u.kg; fibre+=u.kg*fibreRate(b.mass,u.slow,f.bodyC); }
        double turning=0; for (int q=root;q<n;++q) if (inLimb(q,root)) { const auto& s=b.rods[std::size_t(q)]; const V d=s.centre-rod.a, e=s.b-s.a; const double out=soma::dot(e,e), z=out>0 ? e.z*e.z/out : 0; turning+=s.mass*(d.x*d.x+d.y*d.y)+s.inertia[0]*(1-z)+s.inertia[2]*z; }      // wings and side fins go up and down, round an axis that runs along the body
        for (Paddle* p:{&f.wing,&f.fin}) { if (p==&f.wing && (reach<=0 || rod.order<1)) continue; p->area+=m.area; p->span=std::max(p->span,2*reach); p->sweep=std::max(p->sweep,sweep); p->rate=(p->rate*p->kg+fibre)/std::max(p->kg+kg,1e-30); p->kg+=kg; p->inertia+=turning; } }
    if (f.wing.kg>0) { auto& g=f.wing; g.spares=b.stuff.chitin ? kSprings : kFolds; g.pulls=b.stuff.chitin ? .5 : kPulls; double skin=0, kg=0, wide=0, coat=0; for (int i=0;i<n;++i) { const auto& r=b.rods[std::size_t(i)]; if (r.order>0) continue; const double p=.25*(r.wideA+r.wideB+r.highA+r.highB), a=2*kPi*p*soma::len(r.b-r.a), hair=std::size_t(i)<b.coats.size() && (b.coats[std::size_t(i)].cover==soma::Cover::fur || b.coats[std::size_t(i)].cover==soma::Cover::feathers) ? b.coats[std::size_t(i)].length : 0; skin+=a; kg+=r.mass; wide+=2*p*a; coat+=a*(hair/.04+r.fat/.2+r.skin/.4); } if (skin>0) { g.thick=wide/skin; g.coat=coat/skin; g.chest=skin*std::min(1.,2*g.kg/kg); } }      // W/(m K): of still air in fur .04, of fat .2, of skin .4
    return f;
}

// ---- the step

struct Gait { double speed=0, duty=.6, step=.7, hump=0, back=0, lean=0, cost=0, beat=0; std::array<double,kMostLegs> phase{}; bool can=false; double strain=0; double work=0, hold=0, swing=0; };      // duty: share of the time a foot is down; step: of its reach; back: share of the bend of the back that lengthens the step; lean: share of Leg::lean the feet are set inwards; cost: J/(kg m) over rest; beat: strides a second; strain: load over limit of the worst part; work, hold, swing: what the cost is made of
/// Where a foot is on its way forward, u from 0 to 1, in lengths of its step.
inline double swingAt(double u) { return u*u*(3-2*u)-.5; }
/// What happened within a stride, for whoever draws it.
struct Trace { std::vector<double> up, along, pitch; std::vector<std::array<double,kMostLegs>> push; double least=0; };      // m, m, rad from the mean; N; least: fewest feet down

/// How far a foot goes while it is down: by the leg itself, and by the back that carries it along.
struct Reach { double own=0, back=0, way=0; };
inline Reach reached(const Frame& f, const Gait& t) { Reach r; double reach=1e30, low=1e30; for (int k=0;k<f.legs;++k) { reach=std::min(reach,f.leg[std::size_t(k)].reach); low=std::min(low,f.leg[std::size_t(k)].h); }
    // legs of a pair that go together can be carried along by the back; legs that go in turns cannot, one would lose what the other wins
    if (f.spine>0 && t.back>0) { std::array<double,kMostLegs> c{}, q{}; std::array<int,kMostLegs> m{}; double least=1; for (int k=0;k<f.legs;++k) { const auto p=std::size_t(f.leg[std::size_t(k)].pair); c[p]+=std::cos(2*kPi*t.phase[std::size_t(k)]); q[p]+=std::sin(2*kPi*t.phase[std::size_t(k)]); ++m[p]; } for (std::size_t p=0;p<kMostLegs;++p) if (m[p]) least=std::min(least,std::sqrt(c[p]*c[p]+q[p]*q[p])/m[p]); r.back=f.spine*t.back*least; }
    r.own=2*reach*t.step; r.way=r.own+2*r.back*low; return r; }

/// The price of one gait. N moments in a stride. Over 1 in `strain` the body cannot do it.
template <int N> inline double price(const Frame& f, const World& w, Gait& t, Trace* trace=nullptr) {
    const double W=f.mass*w.g, v=std::max(t.speed,1e-9); const Reach far=reached(f,t); const double own=far.own, back=far.back, way=far.way, T=way/(v*t.duty), dt=T/N; t.beat=1/T;
    static const auto pulse=[] { std::array<std::array<double,2>,257> p{}; for (int i=0;i<=256;++i) p[std::size_t(i)]={std::sin(kPi*i/256),std::sin(3*kPi*i/256)}; return p; }();
    std::array<double,N> up{}, on{}, turn{}, tilt{}; std::array<std::array<double,N>,kMostLegs> F, X;
    std::array<double,kMostLegs> side{}; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; side[std::size_t(k)]=std::copysign(std::fabs(g.x)-g.lean*t.lean,g.x); double sum=0; const double part=1/t.duty; auto &fk=F[std::size_t(k)], &xk=X[std::size_t(k)];
        for (int i=0;i<N;++i) { double s=(i+.5)/N-t.phase[std::size_t(k)]; if (s<0) s+=1; s*=part; if (s<1) { const auto& p=pulse[std::size_t(s*256)]; fk[std::size_t(i)]=std::max(0.,p[0]+t.hump*p[1]); xk[std::size_t(i)]=way*(.5-s); sum+=fk[std::size_t(i)]; } else fk[std::size_t(i)]=xk[std::size_t(i)]=0; }
        const double scale=sum>0 ? g.share*W*N/sum : 0; for (int i=0;i<N;++i) { const double p=fk[std::size_t(i)]*=scale, h=-p*xk[std::size_t(i)]/g.h; up[std::size_t(i)]+=p; on[std::size_t(i)]+=h; turn[std::size_t(i)]+=(g.z+xk[std::size_t(i)])*p+f.height*h; tilt[std::size_t(i)]+=side[std::size_t(k)]*p; } }
    const auto speedOf=[&](std::array<double,N>& a,double k) { double m=0, s=0; for (double x:a) m+=x; m/=N; for (double& x:a) { s+=(x-m)*k*dt; x=s; } m=0; for (double x:a) m+=x; m/=N; for (double& x:a) x-=m; }; std::array<double,N> aslant; { const double a=f.mass*f.height/(f.pitch+f.mass*f.height*f.height), b=f.mass*f.height/(f.roll+f.mass*f.height*f.height); double m=0, l=0; for (int i=0;i<N;++i) { m+=turn[std::size_t(i)]/N; l+=tilt[std::size_t(i)]/N; } for (int i=0;i<N;++i) aslant[std::size_t(i)]=(std::fabs(turn[std::size_t(i)]-m)*a+std::fabs(tilt[std::size_t(i)]-l)*b)/std::max(up[std::size_t(i)],.05*W); }      // how far aside of the hip the push points, for each metre of leg
    speedOf(up,1/f.mass); speedOf(on,1/f.mass); speedOf(turn,1/(f.pitch+f.mass*f.height*f.height)); for (int i=0;i<N;++i) on[std::size_t(i)]-=f.height*turn[std::size_t(i)]; speedOf(tilt,1/(f.roll+f.mass*f.height*f.height));      // a push that would turn the body leans towards its middle, so it falls over its feet more than it turns, and the hips hold that lean; going slowly it sways over each foot in turn instead of falling from one to the next
    { double wide=0, most=0; for (int k=0;k<f.legs;++k) wide+=std::fabs(side[std::size_t(k)])/f.legs; for (double x:tilt) most=std::max(most,std::fabs(x)); const double sway=2*kPi/T*wide/f.height; if (most>sway) for (double& x:tilt) x*=sway/most; }
    double burnt=0; t.strain=t.hold=t.swing=0;
    for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; double peak=0, twist=0, askew=0, before=0, load=0, give=0; const auto &fk=F[std::size_t(k)], &xk=X[std::size_t(k)];
        for (int i=0;i<N;++i) { const double p=fk[std::size_t(i)]; if (p<=0 && before<=0) continue; const double x=xk[std::size_t(i)], l=std::sqrt(x*x+g.h*g.h), along=p*l/g.h, kept=.5*g.spring*along*along, rise=(g.h*(up[std::size_t(i)]+turn[std::size_t(i)]*g.z+tilt[std::size_t(i)]*side[std::size_t(k)])-x*(v+on[std::size_t(i)]))/l, work=along*rise*dt+kept-before; before=kept;
            burnt+=work>0 ? work*kPush : -work*kBrake; peak=std::max(peak,along); twist=std::max(twist,p*std::fabs(x)); askew=std::max(askew,p*aslant[std::size_t(i)]); load+=along*dt; if (work>0) give+=work; }
        const double quick_=give/std::max(load*g.volume*f.rate,1e-30); double worst=peak/std::max(g.most*hill(quick_),1e-9*W), bent=1; if (worst>1 && quick_>.3) { const double c=quick_/.3, z=peak*c/(g.most*hill(.3)); if (z<worst) { worst=z; bent=c; } }      // a straight leg holds much and lifts little; bent deeper it puts more muscle to work, slower
        // Or the hip carries it over: the foot presses straight down beside the hip, and the muscles that turn the leg do the same work with their own lever. So walks a leg that has no knee to stretch.
        if (worst>1 && g.turn>0) { const double quick=g.gear*v/g.h/f.rate, z=std::max(peak/std::max(g.most,1e-9*W),twist/std::max(g.turn*hill(quick),1e-9*W*g.h)); if (z<worst) { worst=z; bent=1; } }
        const double hold=kSwitch*(peak*(g.volume*bent+g.side*g.lean*t.lean)+askew*g.h*g.side)*kFlesh/kPull; t.hold+=hold; const double air=(1-t.duty)*T, a=own/2, free=1.5*w.g/g.h, fast=kPi*kPi/(air*air), swing=.5*kFold*g.inertia*(a/g.h)*(a/g.h)*std::fabs(fast-free)*2, swung=swing*(kPush+kBrake)*.5; t.swing+=swung;
        const double grip=g.grip>0 ? g.grip : w.grip; t.strain=std::max({t.strain,worst,kSafe*peak/g.bone,way/2/g.h/grip,swing/air/std::max(g.kg*150.,1e-30)}); }
    if (trace) { trace->up.assign(N,0); trace->along.assign(N,0); trace->pitch.assign(N,0); trace->push.assign(N,{}); trace->least=f.legs; double y=0,z=0,q=0; for (int i=0;i<N;++i) { y+=up[std::size_t(i)]*dt; z+=on[std::size_t(i)]*dt; q+=turn[std::size_t(i)]*dt; trace->up[std::size_t(i)]=y; trace->along[std::size_t(i)]=z; trace->pitch[std::size_t(i)]=q; int d=0; for (int k=0;k<f.legs;++k) { trace->push[std::size_t(i)][std::size_t(k)]=F[std::size_t(k)][std::size_t(i)]; d+=F[std::size_t(k)][std::size_t(i)]>0; } trace->least=std::min<double>(trace->least,d); } for (auto* a:{&trace->up,&trace->along,&trace->pitch}) { double m=0; for (double x:*a) m+=x/N; for (double& x:*a) x-=m; } }
    // Two feet of one side do not pass through each other: the one behind stays behind.
    for (int k=0;k<f.legs;++k) for (int j=0;j<f.legs;++j) { const Leg &g=f.leg[std::size_t(k)], &n=f.leg[std::size_t(j)]; if (n.row!=g.row+1 || (n.x<0)!=(g.x<0)) continue; const double room=g.z-n.z, need=std::min(g.thick+n.thick,.8*room); if (std::fabs(side[std::size_t(k)]-side[std::size_t(j)])>g.thick+n.thick) continue; if (room>way+need) continue; const auto at=[&](int q,double s) { s-=t.phase[std::size_t(q)]; if (s<0) s+=1; return way*(s<t.duty ? .5-s/t.duty : swingAt((s-t.duty)/(1-t.duty))); }; double close=1e30; const double a=t.phase[std::size_t(k)], b=t.phase[std::size_t(j)]; for (int i=0;i<12;++i) { double s=i<8 ? (i+.5)/8 : i==8 ? a : i==9 ? a+t.duty : i==10 ? b : b+t.duty; s-=std::floor(s); close=std::min(close,room+at(k,s)-at(j,s)); } if (close<need) t.strain=std::max(t.strain,1+(need-close)/way); }
    if (back>0) { const double w1=2*kPi/T*back; t.swing+=.25*f.pitch*w1*w1*2*(kPush+kBrake)*.5; }      // the two halves of the trunk swing against each other
    const double per=1/(f.mass*way/t.duty); t.work=burnt*per; t.hold*=per; t.swing*=per; t.cost=t.work+t.hold+t.swing; t.can=t.strain<=1; return t.cost*(1+std::max(0.,t.strain-1)*20);
}

/// Who follows whom: the legs in pairs from the front, `lag` between a pair and the next, `side` between left and right. Any footfall of Hildebrand's diagram and more, none of them named.
struct Order { std::array<int,kMostLegs> pair{}; std::array<bool,kMostLegs> right{}; };
inline Order order(const Frame& f) { Order o; for (int k=0;k<f.legs;++k) { o.pair[std::size_t(k)]=f.leg[std::size_t(k)].row; o.right[std::size_t(k)]=f.leg[std::size_t(k)].x<0; } if (f.legs==2 && o.right[0]==o.right[1]) o.right[1]=!o.right[0];      // two in one line go in turns too
    return o; }
inline void follow(const Frame& f, const Order& o, Gait& t, double lag, double side) { for (int k=0;k<f.legs;++k) { const double p=o.pair[std::size_t(k)]*lag+(o.right[std::size_t(k)] ? side : 0); t.phase[std::size_t(k)]=p-std::floor(p); } }

struct Way { bool can=false; double speed=0, cost=0, top=0; const char* why=""; };      // speed: at which a metre costs least with life itself paid; cost: J/(kg m) over rest at that speed; top: greatest; why: what forbids or limits it
/// A leap from standing: up, m the middle of the body rises after the feet have left the ground; off: m/s at which it leaves; far: m over level ground at half a right angle; running: m, with the greatest speed of its steps.
struct Leap { bool can=false; double up=0, off=0, far=0, running=0; };
struct Moves { Leap leap; Way step, swim, fly, glide, climb, crawl; bool stands=false; double reserve=0; Gait gait; };      // reserve: how many times its weight the legs hold standing

namespace detail {
struct Tries { double duty, step, hump, lag, side, back=0, lean=.5; };
template <int N> inline double tried(const Frame& f, const World& w, const Order& o, double v, const Tries& a, Gait& t) { t.speed=v; t.duty=a.duty; t.step=a.step; t.hump=a.hump; t.back=a.back; t.lean=a.lean; follow(f,o,t,a.lag,a.side); return price<N>(f,w,t); }
/// Downhill from what is known, one number at a time, with steps that shrink.
template <int N> inline double descend(const Frame& f, const World& w, const Order& o, double v, Tries& a, Gait& best, double cost, int rounds, double wide, double least=.08) {
    for (int r=0;r<rounds;++r,wide*=.5) { double* x[7]={&a.duty,&a.step,&a.lag,&a.side,&a.hump,&a.lean,&a.back}; const double span[7]={.16,.25,.25,.5,.2,.5,.7}, lo[7]={least,.1,0,0,0,0,0}, hi[7]={.92,1,1,.5,.33,1,1};
        for (int j=0;j<7;++j) { if ((j==2 && f.legs<3) || (j==6 && (f.spine<=0 || a.side>.4))) continue; const double was=*x[j]; for (double d:{1.,-1.}) { *x[j]=std::clamp(was+d*wide*span[j],lo[j],hi[j]); if (*x[j]==was) continue; Gait t; const double c=tried<N>(f,w,o,v,a,t); if (c<cost) { cost=c; best=t; break; } *x[j]=was; } } }
    return cost; }
inline double skinDrag(double re) { return re>1e6 ? .072*std::pow(re,-.2) : 1.33/std::sqrt(std::max(re,1e-3))+8/std::max(re,1e-3); }
/// W a kilogram of muscle gives as it swings something to and fro: the top of Hill's curve, half of the time.
inline double strength(double rate) { return kPull/kFlesh*.095*rate*.5; }
/// How much dearer a joule is when fibres shorten slower than suits them, at x of their greatest speed: they burn to hold as well as to pull. burns: [Minetti & Alexander 1997, as given by arXiv 2310.12083]; gives: Hill's curve.
inline double idle(double x) { x=std::clamp(x,.004,0.094); const double gives=x*(1-x)/(1+4*x), burns=(.054+x*(.506+2.46*x))/(1+x*(-1.13+x*(12.8-1.64*x))); return 0.5047*burns/gives; }
}

/// How often muscle can swing a tail. GIVEN(beat): fibres shorten by a tenth, at .3 of their greatest speed; by the levers of the swimmer itself.
inline double beats(double rate) { return 1.5*rate; }

inline Way swims(const Frame& f, const World& w) { Way y; if (!w.water) { y.why="no water"; return y; }
    const double S=1.2*f.skin, amp=std::min(.1*f.length,f.bend*f.length/6), tail=2*amp*std::max(f.thickness,f.fin.area>0 ? std::sqrt(f.fin.area) : 0.), fins=f.fin.area>0 ? f.fin.span*f.fin.span*std::sin(std::min(f.fin.sweep,1.5))*.5 : 0; double legs=0, legKg=0; for (int k=0;k<f.legs;++k) { legs+=f.leg[std::size_t(k)].reach*std::sqrt(std::max(f.leg[std::size_t(k)].pad,1e-12)); legKg+=f.leg[std::size_t(k)].kg; }
    const double swept=std::max({tail,fins,legs}), stroke=swept==legs ? 0 : 2*(swept==tail ? amp : .4*f.fin.span*std::sin(std::min(f.fin.sweep,1.5))), kg=swept==legs ? legKg : swept==tail ? f.trunkKg : std::max(f.fin.kg,1e-12); if (kg<=0 || swept<=0) { y.why="nothing to push the water with"; return y; }
    const double form=stroke>0 ? 3 : 1.2, heavy=std::max(0.,f.mass/std::max(f.volume,1e-30)-w.waterDense)*f.volume*w.g, full=kg*detail::strength(f.rate), rest=std::max(f.restW,1e-12); double best=1e30; y.why="nothing";
    const double slowest=.02*std::sqrt(f.length)+1e-4; const auto at=[&](double v, double& P, double& beat) { const double drag=.5*w.waterDense*v*v*S*form*detail::skinDrag(w.waterDense*v*f.length/w.waterThick)+.1*heavy, load=2*drag/(w.waterDense*swept*v*v), good=(stroke>0 ? .8 : .5)*2/(1+std::sqrt(1+load)); P=drag*v/good; beat=stroke>0 ? .3*v/stroke : v/(2*f.leg[0].reach); return P*kPush*detail::idle(.3*beat/beats(f.rate)); };
    double P=0, beat=0; const auto tries=[&](double v) { const double burnt=at(v,P,beat), c=(burnt+rest)/v; if (P<=full && beat<=beats(f.rate) && c<best && (f.oxygenW<=0 || burnt+rest<=f.oxygenW)) { best=c; y.speed=v; y.cost=burnt/(v*f.mass); } };
    for (double v=slowest;v<40;v*=1.25) { tries(v); if (P>full || beat>beats(f.rate)) { y.why=P>full ? "strength of the muscle" : "speed of the muscle"; break; } y.can=true; y.top=v; }
    if (y.speed>0) for (double k:{1.12,1.06,1.03}) { const double v=y.speed; tries(v*k); tries(v/k); }
    if (y.can && y.speed<=0) { y.speed=.02; y.cost=0; } return y; }

/// How often a wing can beat: a nerve switches its muscle on and off up to a hundred times a second in warm insects [Gau et al. 2023: Nature 622, 767], with Q10 1.85 as the fibres. What the beat costs in strength and in tossing the wing is reckoned apart.
// GIVEN(flutter): no muscle here twitches by itself when stretched, as those of flies and bees do at hundreds of beats a second; by a lineage that has come by it.
inline double flutters(double bodyC) { return 100*std::pow(1.85,(std::min(bodyC,42.)-37)/10); }

/// How warm the muscle of the wings gets, C, as it gives P watts in a wind of v. Three of four joules burnt are heat, and insects shiver before they start [Heinrich 1974: Science 185, 747]. Wind takes it away through the coat: 2+.6 sqrt(Re) times what still air would. No muscle beats above 41 C.
inline double warmed(const Frame& f, const World& w, double v, double P) { if (f.wing.chest<=0) return f.bodyC; const double d=std::max(f.wing.thick,1e-9), takes=(2+.6*std::sqrt(w.airDense*v*d/w.airThick))*w.airThick*1005/.71/d; return std::min(std::max(f.bodyC,41.),f.bodyC+(kPush-1)*P*(1/takes+f.wing.coat)/f.wing.chest); }

inline Way flies(const Frame& f, const World& w, double start, Way& glide) { Way y; if (!w.air) { y.why="no air"; return y; } if (f.wing.area<=0 || f.wing.span<=0) { y.why="no wings"; return y; }
    const double W=f.mass*w.g, b=f.wing.span, S=f.wing.area, disc=kPi*b*b/4, sweep=std::min(f.wing.sweep,1.2), rest=std::max(f.restW,1e-12); double best=1e30, flat=1e30; y.why="strength of the muscle";
    for (double v=.25;v<90;v*=1.07) { double vi=0; for (int i=0;i<4;++i) vi=W/(2*w.airDense*disc*std::sqrt(v*v+vi*vi+1e-9)); const double re=w.airDense*v*S/b/w.airThick, cd=.014+2.6/std::sqrt(std::max(re,1.)), need=2*W/(w.airDense*S*1.6), u=std::sqrt(std::max(0.,need-v*v)), beat=std::max(u/(2*2*sweep*.6*b*.5+1e-12),kStrouhal*v/(b*std::sin(sweep)+1e-12)), tip=2.4*sweep*beat*b*.5, quick=2*kPi*sweep*beat, toss=2*beat*.5*f.wing.inertia*quick*quick*(1-f.wing.spares), body=.5*w.airDense*v*v*v*f.front*.2;
// The muscle throws the wing twice a beat. On its way down, where it carries, the wing does the work of the air as it slows, up to half of it [Ellington 1984, after Weis-Fogh 1973]; what it was given for the way up is lost.
        const double drags=1.2*W*vi+body+.5*w.airDense*S*cd*std::pow(v*v+tip*tip,1.5), P=std::max(drags+.5*toss,.5*drags+toss);
        const double warm=warmed(f,w,std::sqrt(v*v+vi*vi),P), full=f.wing.kg*2*f.wing.pulls*detail::strength(f.wing.rate*std::pow(1.35,(warm-f.bodyC)/10)), often=flutters(warm);
        if (v*v>=need) { const double sink=(1.1*W*vi+body+.5*w.airDense*S*cd*v*v*v)/W; if (sink/v<flat) { flat=sink/v; glide.can=true; glide.speed=v; glide.cost=0; glide.top=v; } }
        if (sweep<=0 || P>full || beat>often) { if (sweep<=0) y.why="the wing does not beat"; else if (beat>often && P<=full && y.speed<=0) y.why="speed of the muscle"; continue; } y.can=true; y.top=v; const double burnt=P*kPush, c=(burnt+rest)/v; if (y.speed<=0) { if (v>=1 && start<v) y.why="only from a height"; else y.why=""; } if (c<best) { best=c; y.speed=v; y.cost=burnt/(v*f.mass); } }
    return y; }

inline Way crawls(const Frame& f, const World& w) { Way y; const double W=f.mass*w.g, full=f.trunkKg*detail::strength(f.rate); if (f.bend<1.5 || f.trunkKg<=0) { y.why="a trunk that does not bend"; return y; }
    // GIVEN(crawl): friction .3 on ground where flat skin has .8 [Marvi et al. 2013], four tenths of the work go into pushing sideways, and a bend goes round the body at a third of what the fibres could; by the skin and the ground.
    const double mu=.375*w.grip, P=mu*W/.6; y.top=std::min(full/P,.33*beats(f.rate)*.3*f.length); if (y.top<=0) return y; y.can=true; y.speed=.4*y.top; y.cost=P*kPush/f.mass; y.why="friction"; return y; }

inline Way climbs(const Frame& f, const World& w, double run) { Way y; const double W=f.mass*w.g; if (f.legs<2) { y.why="nothing to hold with"; return y; } const double sticky=f.stick*20e3; double hold=0, kg=0, volume=0, reach=1e30, front=-1e30, rear=1e30; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; hold+=std::min(g.most,g.bone/kSafe); kg+=g.kg; volume+=g.volume*g.share; reach=std::min(reach,g.reach); front=std::max(front,g.z); rear=std::min(rear,g.z); }
    // The weight hangs off the wall by the height of the body: the upper feet pull in and the lower push. Without claws or suckers feet hold only as friction does, so the legs clasp the trunk from both sides.
    const double off=f.height/std::max(front-rear,1e-9), clasp=f.claw>=2 || sticky>=W ? 0 : 1/w.grip, load=W*std::sqrt(1+off*off+clasp*clasp); if (front-rear<.1*f.height) { y.why="nothing to hold with"; return y; } if (hold*.5<load) { y.why="strength of the legs"; return y; }      // half of them hold while the others go
    y.can=true; y.top=std::min(kg*detail::strength(f.rate)/W,run); y.speed=.5*y.top; y.cost=w.g*kPush+kSwitch*kPi/2*load/f.mass*volume*kFlesh/kPull/std::max(2*reach,1e-9); y.why="strength of the muscle"; return y; }      // a pulse of every leg for each length of its step

/// All legs stretch at once from a crouch. What a muscle gives falls as it shortens faster, by Hill's curve; and once in a leap it can shorten by three tenths of its length and no more: that bounds the work a kilogram of it can do. Bent deeper a leg puts more of its fibres to the same way and has a smaller force for it; the best bend is taken at every moment.
/// Tendons that were drawn tight give back their work at the end, when the muscle is too slow.
// GIVEN(crouch): the hip goes down by four tenths of its height before a leap, as in people who jump; by the joints of the legs.
inline constexpr double kShorten=.3;
inline Leap leaps(const Frame& f, const World& w, double run=0) {
    Leap o; if (!f.legs || !f.even) return o; const double W=f.mass*w.g; double v=0, y=0, kept=0; const double deep=.4*f.height; constexpr int n=80;
    for (int i=0;i<n;++i,y+=deep/n) { double push=0; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; const double way=std::min(1.,.4*g.h/deep), fibre=std::max(g.volume,1e-12), least=std::max(1.,deep*way/(kShorten*fibre)); double most=0; for (double c=least;c<least*12;c*=1.25) most=std::max(most,g.most/c*hill(v/(c*fibre*f.rate))); most=std::min(most,g.bone/kSafe)*way; push+=most; if (i==0) kept+=.5*g.spring*most*most; } const double e=.5*f.mass*v*v+(push-W)*deep/n; if (e<=0) return o; v=std::sqrt(2*e/f.mass); }
    v=std::sqrt(v*v+2*kept/f.mass); o.can=true; o.off=v; o.up=v*v/(2*w.g); o.far=v*v/w.g; o.running=std::max(o.far,2*v*run/w.g); return o; }

/// All ways to move at once, cheaply: the gait that costs least at the speed that costs least, and the greatest speed. For selection.
inline Moves quick(const Frame& f, const World& w) {
    Moves m; const double W=f.mass*w.g; Way& s=m.step; double hold=1e30; bool moves=true; const bool even=f.even; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; if (g.share>1e-3) hold=std::min(hold,std::min(g.most,g.bone/kSafe)/(g.share*W)); if (g.reach<=1e-3*g.h) moves=false; }
    m.reserve=f.legs ? hold : 0; m.stands=even && hold>=1;
    if (!f.legs) s.why="nothing reaches the ground to push"; else if (!even) s.why="the weight lies outside the feet"; else if (hold<1) s.why="too heavy for its legs"; else if (!moves) s.why="stiff legs";
    else { const Order o=order(f); double h=0; for (int k=0;k<f.legs;++k) h+=f.leg[std::size_t(k)].h/f.legs; const double unit=std::sqrt(w.g*h), rest=std::max(f.restW,1e-12)/f.mass; detail::Tries a{.65,.7,.1,f.legs>2 ? .25 : 0.,.5}; Gait g; double best=1e30; detail::Tries at=a; s.why="strength of the legs";
        int rounds=2; for (double fr:{.12,.4,1.,1.8,3.}) { const double v=fr*unit; Gait t; if (fr>1 && a.duty>.45) { detail::Tries c=a; c.duty=.38; Gait u; const double p=detail::tried<12>(f,w,o,v,a,t), q=detail::tried<12>(f,w,o,v,c,u); if (q<p) { a=c; t=u; } } double c=detail::tried<12>(f,w,o,v,a,t); if (rounds>1) for (const detail::Tries& e:{detail::Tries{.65,.4,.1,.5,.5},detail::Tries{.65,.4,.1,0,.5}}) { Gait u; const double p=detail::tried<12>(f,w,o,v,e,u); if (p<c) { c=p; a=e; t=u; } } c=detail::descend<12>(f,w,o,v,a,t,c,rounds,rounds>1 ? .8 : .5); if (t.can) rounds=1; if (t.can) { s.can=true; s.top=v; const double whole=t.cost+rest/v; if ((f.oxygenW<=0 || (t.cost*v+rest)*f.mass<=f.oxygenW) && whole<best) { best=whole; g=t; at=a; } } else if (s.can) break; }
        // Nothing yet: weak or short legs go slowly, most of them on the ground, and are worth a longer look
        if (!s.can) for (double fr:{.25,.12}) { const double v=fr*unit; for (const detail::Tries& e:{detail::Tries{.8,.8,.1,.25,.5},detail::Tries{.7,.8,.2,.5,.5},detail::Tries{.8,.8,.1,0,.5}}) { if (f.legs<3 && e.lag!=0) continue; detail::Tries c=e; Gait t; double z=detail::tried<16>(f,w,o,v,c,t); z=detail::descend<16>(f,w,o,v,c,t,z,3,.8); if (!t.can) continue; s.can=true; s.top=std::max(s.top,v); const double whole=t.cost+rest/v; if ((f.oxygenW<=0 || (t.cost*v+rest)*f.mass<=f.oxygenW) && whole<best) { best=whole; g=t; } break; } }
        if (s.can) { const auto least=[&](double v) { double z=1e30; for (double duty:{.3,.42}) for (double step:{.55,.75}) for (double lag:{.5,0.}) { if (lag==0 && f.legs<3) break; Gait t; detail::tried<48>(f,w,o,v,{duty,step,0,lag,.5},t); z=std::min(z,t.strain); if (z<.8) return z; } return z; };      // as fast as it can, whatever it costs: short on the ground, long or short of step
            double v=std::max(3*unit,s.top), z=least(v); if (z<=1) { while (v<20*unit) { const double y=least(v*1.35); if (y>1) { v*=std::pow(1.35,(1-z)/(y-z)); break; } v*=1.35; z=y; } s.top=v; } else { const double y=least(.7*v); if (y<1) s.top=std::max(s.top,v*(.7+.3*(1-y)/(z-y))); }
            if (best<1e29) { s.speed=g.speed; s.cost=g.cost; m.gait=g; } else s.why="not enough air for its muscles"; } }
    m.swim=swims(f,w); m.leap=leaps(f,w,s.can ? s.top : 0); m.fly=flies(f,w,std::sqrt(s.top*s.top+m.leap.off*m.leap.off),m.glide);      // it takes off with a run and a leap
    m.crawl=crawls(f,w); m.climb=climbs(f,w,s.can ? s.top : 0); return m; }
inline Moves quick(const Body& b, const World& w) { return quick(frame(b),w); }

/// Where a foot is at a moment of the stride (0 to 1): forward of its place at rest and above the ground, m, and whether it carries. For the scene; the rise of a foot in the air is only as high as it needs to clear.
struct Foot { double along=0, up=0; bool down=false; };
inline Foot foot(const Frame& f, const Gait& t, int k, double at) { const double way=reached(f,t).way; double s=at-t.phase[std::size_t(k)]; s-=std::floor(s); if (s<t.duty) return {way*(.5-s/t.duty),0,true}; const double u=(s-t.duty)/(1-t.duty); return {way*swingAt(u),.12*f.leg[std::size_t(k)].h*std::sin(kPi*u),false}; }

/// The best gait at one speed, found with care: from several beginnings, then every leg by itself. least: the shortest share of the time a foot may stay down.
inline Gait search(const Frame& f, const World& w, double v, double least=.08) { Gait best; if (f.legs<1 || v<=0) return best; const Order o=order(f); double cost=1e300;
    for (double duty:{.3,.5,.7}) for (double lag:{0.,.25,.5,.75}) for (double side:{0.,.2,.5}) { if ((f.legs<3 && (lag>0 || side==.2)) || duty<least) continue; detail::Tries a{duty,.7,.1,lag,side,side<.4 ? .5 : 0.}; Gait t; double c=detail::tried<32>(f,w,o,v,a,t); c=detail::descend<32>(f,w,o,v,a,t,c,5,.7,least); if (c<cost) { cost=c; best=t; } }
    double wide=.06; for (int r=0;r<5;++r,wide*=.6) for (int k=1;k<f.legs;++k) for (double d:{wide,-wide}) { Gait t=best; double& p=t.phase[std::size_t(k)]; p+=d; p-=std::floor(p); const double c=price<32>(f,w,t); if (c<cost*(1-1e-4)) { cost=c; best=t; } }
    price<64>(f,w,best); return best; }

/// How many times its weight legs have to hold standing for a walk to last. A foot that is down for `duty` of the time presses in half a sine, so at its most pi/2/duty times what it bears at rest, and only the slow fibres, `slow` of the muscle, go on for hours; the fast ones tire within minutes.
inline double ease(double duty, double slow) { return .5*kPi/(std::clamp(duty,.3,1.)*std::clamp(slow,.1,1.)); }

/// How many times its weight the weakest leg holds, standing.
inline double holds(const Frame& f, const World& w) { double hold=1e30; for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; if (g.share>1e-3) hold=std::min(hold,std::min(g.most,g.bone/kSafe)/(g.share*f.mass*w.g)); } return f.legs ? hold : 0; }

/// Whether there is a moment with no foot on the ground: feet that go together leave it together, however long they stay.
inline bool leaves(const Frame& f, const Gait& t) { for (int i=0;i<f.legs;++i) { const double end=t.phase[std::size_t(i)]+t.duty; bool held=false; for (int k=0;k<f.legs && !held;++k) { double s=end+1e-6-t.phase[std::size_t(k)]; s-=std::floor(s); held=k!=i && s<t.duty; } if (!held) return true; } return f.legs<1; }

/// Going at ease: of the gaits with a foot always down, the one and the speed at which a metre costs least with life itself paid.
inline Gait stroll(const Frame& f, const World& w) { Gait best; double cost=1e300; bool stays=false; if (f.legs<1) return best; double h=0; for (int k=0;k<f.legs;++k) h+=f.leg[std::size_t(k)].h/f.legs; for (double fr:{.2,.27,.35,.45,.57,.7}) { const double v=fr*std::sqrt(w.g*h); const Gait g=search(f,w,v,.51); const double c=g.cost+std::max(f.restW,0.)/(f.mass*v); const bool on=!leaves(f,g); if (g.can && (on>stays || (on==stays && c<cost))) { cost=c; best=g; stays=on; } }
    // At ease a leg swings no quicker than it would by its own weight, a rod hung from the hip: so walk a cat, 1.22 strides a second by this and 1.25 measured, and a man, .65 and .9. Who has short steps then goes slowly; it does not patter. [Mochon & McMahon 1980: J Biomech 13, 49; cats: BMC Vet Res 2013, 9:129]
    // GIVEN(at-ease): up to a third quicker; by the price of pushing a leg that would swing by itself, and of switching muscle on and off faster than it lets go.
    const double most=1.33*std::sqrt(1.5*w.g/std::max(h,1e-6))/(2*kPi); if (best.can && best.beat>most) { Gait g=best; g.speed*=most/best.beat; price<64>(f,w,g); if (!g.can) g=search(f,w,g.speed,.51); if (g.can) best=g; }      // the same steps, slower
    return best; }

/// In a hurry: the cheapest gait with moments off the ground, two fifths faster than `walk` at least. can: false if it has no such gait, then it only walks.
inline Gait run(const Frame& f, const World& w, const Gait& walk) { Gait best; double cost=1e300; if (f.legs<1 || !walk.can) return best; double h=0; for (int k=0;k<f.legs;++k) h+=f.leg[std::size_t(k)].h/f.legs; const double most=3.7*std::sqrt(1.5*w.g/std::max(h,1e-6))/(2*kPi), slow=std::max(1.,.2*std::sqrt(w.g*h)/walk.speed);
    // GIVEN(at-gallop): no more than 3.7 times as often as its legs would swing by themselves: 4.5 M^-.14 strides a second from the mouse to the horse [Heglund, Taylor & McMahon 1974: Science 186, 1112]; by how fast muscle lets go.
    for (double fast:{1.45,1.8,2.3,3.,4.}) { Gait g=search(f,w,fast*slow*walk.speed); if (g.beat>most) { g.speed*=most/g.beat; if (g.speed<1.4*walk.speed) continue; price<64>(f,w,g); } const double c=g.cost+std::max(f.restW,0.)/(f.mass*g.speed); if (g.can && g.duty<.5 && c<cost) { cost=c; best=g; } } return best; }

/// What we would call it. Only for people to read: nothing is chosen by it.
inline const char* name(const Frame& f, const Gait& t) { if (f.legs<1) return ""; const Order o=order(f); const auto gap=[&](int a,int b) { double d=std::fabs(t.phase[std::size_t(a)]-t.phase[std::size_t(b)]); return std::min(d,1-d); }; const bool air=t.duty<.5; double side=0; int n=0; for (int i=0;i<f.legs;++i) for (int j=i+1;j<f.legs;++j) if (o.pair[std::size_t(i)]==o.pair[std::size_t(j)] && o.right[std::size_t(i)]!=o.right[std::size_t(j)]) { side+=gap(i,j); ++n; } if (n) side/=n;
    if (f.legs==1) return "hop"; if (f.legs==2) return side<.2 ? "hop" : air ? "run" : "walk"; if (f.legs!=4) return side<.2 ? "bound" : air ? "run" : "walk"; if (!air) return "walk"; double same=0, cross=0; int a=0, b=0; for (int i=0;i<4;++i) for (int j=i+1;j<4;++j) if (o.pair[std::size_t(i)]!=o.pair[std::size_t(j)]) { if (o.right[std::size_t(i)]==o.right[std::size_t(j)]) { same+=gap(i,j); ++a; } else { cross+=gap(i,j); ++b; } } same/=std::max(a,1); cross/=std::max(b,1);
    return side<.3 ? (side<.1 ? "bound" : "gallop") : cross<.12 ? "trot" : same<.12 ? "pace" : "amble"; }
} // namespace aiverse::genesis::locomotion

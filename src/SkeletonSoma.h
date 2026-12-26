// Skeleton.h asked about a body that grew (Soma.h): whether bone, shell or its own pressure suits it, and what end a limb should have that holds or stands.
// It changes nothing in the body. Whoever makes one (Embryo.h, Descent.h, Becoming.h) asks here and does it himself.
#pragma once
#include "Skeleton.h"
#include "Soma.h"
#include <algorithm>
#include <vector>

namespace aiverse::genesis::skeleton {

/// The body in the few numbers that Skeleton.h weighs: how many limbs stand on the ground, how long and how thick they are, how high it is.
inline Body frame(const soma::Body& b) {
    Body o; o.kg=b.mass; o.tall=std::max(b.height,1e-4); std::vector<int> chains; for (const auto& t:b.ground) { const auto& r=b.rods[std::size_t(t.rod)]; if (r.order>0 && std::find(chains.begin(),chains.end(),r.chain)==chains.end()) chains.push_back(r.chain); }
    o.legs=int(chains.size()); if (chains.empty()) { o.leg=std::max(b.length,1e-4); o.thick=0; for (const auto& r:b.rods) o.thick=std::max(o.thick,std::sqrt(r.wideA*r.highA)); return o; }
    double length=0, volume=0; for (const auto& r:b.rods) if (r.order>0 && std::find(chains.begin(),chains.end(),r.chain)!=chains.end()) { const double l=soma::len(r.b-r.a); length+=l; volume+=kPi*l*(r.wideA*r.highA+r.wideB*r.highB)*.5; }
    o.leg=length/double(chains.size()); o.thick=std::sqrt(volume/(kPi*std::max(length,1e-9))); return o; }

/// What it holds itself with now.
inline Hold holds(const soma::Body& b) { double kg=0, inside=0, outside=0; for (const auto& r:b.rods) { kg+=r.mass; const double h=r.kg[soma::hard]; (r.shell>.5 ? outside : inside)+=h; } return inside+outside<.01*kg ? Hold::fluid : outside>inside ? Hold::shell : Hold::bone; }

/// The end of a limb. digits: 0 for a limb that winds round things, 2 parts of a claw for one in a shell; thick, reach: m, radius and length of a digit; enough: what is hard in the limb bears the load; worth: of a hand, 0..1.
struct End { Hold hold=Hold::bone; int digits=0; double thick=0, reach=0, worth=0, press=0; bool enough=true; };

namespace detail { struct Chain { double length=0, r=0, end=0, core=0, wall=0, strong=0; bool shell=false, found=false; }; inline Chain chain(const soma::Body& b, int which) { Chain c; for (const auto& r:b.rods) if (r.chain==which) { const double l=soma::len(r.b-r.a), q=std::sqrt((r.wideA*r.highA+r.wideB*r.highB)*.5); c.length+=l; c.r=c.found ? std::max(c.r,q) : q; c.end=std::sqrt(r.wideB*r.highB); c.found=true; if (r.hardR>0 && (c.core<=0 || r.hardR<c.core)) { c.core=r.hardR; c.wall=r.hardT; c.strong=r.strong; c.shell=r.shell>.5; } } return c; } }

/// The hand of a limb that took to work: chain, the outgrowth; load: N that the whole hand has to hold; thin, wide: m, the finest and the thickest thing it handles; stands: N it bears besides, when it walks on its hands; lot: 0..1, which of the counts that serve alike.
inline End hand(const soma::Body& b, int chain, double load, double thin, double wide, double stands=0, double lot=.5) {
    End e; const auto c=detail::chain(b,chain); if (!c.found) return e; Hand h; h.load=std::max(load,stands); h.thin=thin; h.wide=wide; h.reach=std::max(.16*c.length,1.2*wide*.5);      // GIVEN(skeleton-palm): a finger is a sixth of the limb long, or long enough to go round the thickest thing
    if (c.core<=0) { e.hold=Hold::fluid; e.thick=c.end; e.reach=.3*c.length; e.press=2*h.load*e.reach*.5/(kPi*std::pow(1.5*std::max(c.r,1e-9),3)); e.enough=e.press<.35*kMuscle; e.worth=.75; return e; }      // GIVEN(skeleton-winding): a winding end does three quarters of what a hand of five does
    if (c.shell) { e.hold=Hold::shell; e.digits=2; e.reach=h.reach; e.thick=std::max(c.end,std::cbrt(kSafe*h.load*h.reach/2/(kPi*.12*std::max(c.strong,1e6)))); e.enough=e.thick<2.5*c.r; e.worth=grasps(2); return e; }      // in a tube the muscle needs room beside the finger it moves, so the palm of a claw holds the muscle of one of two parts
    h.strong=std::max(c.strong,1e6); e.digits=fingers(h,b.mass,lot); e.thick=finger(h,e.digits); e.reach=h.reach; e.worth=std::max(0.,handWorth(h,e.digits,b.mass)); const double z=kPi/4*(std::pow(c.core,3)-(c.wall<c.core ? std::pow(c.core-c.wall,4)/c.core : 0)); e.enough=z*c.strong>=kSafe*.5*h.load*wide; return e; }

/// The foot of a limb that bears `load` N at its peak on ground that carries `soil` Pa: how many toes.
inline End foot(const soma::Body& b, int chain, double load, double soil) { End e; const auto c=detail::chain(b,chain); if (!c.found) return e; e.reach=.12*c.length; if (c.core<=0) { e.hold=Hold::fluid; e.thick=c.end; return e; } e.hold=c.shell ? Hold::shell : Hold::bone; e.digits=c.shell ? 1 : toes(load,c.length,soil,std::max(c.strong,1e6)); Hand h; h.load=load; h.reach=e.reach; h.strong=std::max(c.strong,1e6); e.thick=finger(h,e.digits); return e; }

/// How many times what holds it up costs more than the best would: 1 is the best, 1e9 cannot be.
inline double wrongly(const soma::Body& b, const Place& p) { return weigh(frame(b),p).times(holds(b)); }
}

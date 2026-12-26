#pragma once
// GENESIS: what a people out of the tree of life (Becoming.h) looks like and what it notices its world with. Nothing is chosen here: the hide and its colours are those its forebears wore,
// changed by where and how it lives now (CloakSoma.h); ears stand out as far as they pay (Senses.h), and the voice is as deep as the throat of such a body in such air.
//
//   cloak::Wardrobe w(descent, cloak::sky(environment)); auto look=becoming::dress(w,people,planet,airKg);
#include "Becoming.h"
#include "CloakSoma.h"
#include "Senses.h"

namespace aiverse::genesis::becoming {
struct Look { cloak::Hide hide; cloak::Colours colours; senses::Senses feels; int ears=0; };

/// Its home, as an ear and an eye know it.
inline senses::Site site(const cloak::Place& p, const biome::Planet& planet, double airKg) {
    const auto& e=planet.env; senses::Site s; s.water=p.depth>=0; s.light=std::max(double(e.light_permille)/1000,1e-6); s.dark=e.locked ? 0 : .5; s.C=p.C; s.air=s.water ? 1025 : airKg; s.bar=double(e.pressure_Pa)/1e5; s.sound=s.water ? 1500 : std::sqrt(1.4*std::max(double(e.pressure_Pa),1.)/std::max(airKg,1e-6)); s.wind=p.wind; s.trees=std::clamp(p.trees,.02,.8); s.g=planet.env.gravity_mg/1000.; s.depth=std::max(0.,p.depth); return s; }
/// Its days.
// GIVEN(finds): what it looks for weighs a tenth of itself where it lives by flesh, a three hundredth where it lives by what grows; by apes and their fruit, wolves and hares. Looking for food is worth six tenths, as in Upright.h.
inline senses::Life life(const People& p, const cloak::Beast& b) {
    senses::Life w; w.kg=p.kind.mass; w.head=headM(p); w.speed=std::max(b.run,.01); if (b.hunted>0) { w.foeKg=b.hunterKg>0 ? b.hunterKg : 10*w.kg; w.foeSpeed=std::max(w.speed*1.2,.1); } const double flesh=p.kin.diet[descent::flesh]; w.foodKg=w.kg*(flesh*.1+(1-flesh)*.0033); w.search=.6; w.apart=std::clamp(500/std::sqrt(std::max(p.kin.many*1e6,1e-4)),10.,5000.); w.eyes=p.kind.eyes;
    w.warm=p.kind.life.warm>.5; w.facets=p.kind.chitin; w.flies=p.trait.fly>0; w.clear=w.flies || p.kind.realm==soma::Realm::open; w.round=p.kind.fold>1; w.night=b.night; return w; }

namespace detail {
/// Leaves of thin flesh on the rod the brain lies in: two, or as many as the body has sides.
inline int ears(soma::Body& b, double far) {
    const auto at=std::find_if(b.rods.begin(),b.rods.end(),[](const soma::Rod& r) { return r.kg[soma::nerve]>0; }); if (at==b.rods.end()) return 0; const int head=int(at-b.rods.begin()), n=b.fold>1 ? b.fold : 2; if (int(b.rods.size())+n>soma::kMostRods) return 0;
    const soma::Rod r=*at; int chain=0; for (const auto& q:b.rods) chain=std::max(chain,q.chain+1); const V way=soma::unit(r.b-r.a); const int first=int(b.rods.size());
    for (int k=0;k<n;++k) {
        const double a=b.fold>1 ? 2*soma::kPi*(k+.5)/n : (k ? -1 : 1)*.75; const V out=soma::unit(r.up*dmath::cos(a)+r.side*dmath::sin(a)); const double c=dmath::cos(a), s=dmath::sin(a), wide=.5*(r.wideA+r.wideB), high=.5*(r.highA+r.highB), edge=1/std::sqrt(c*c/(high*high)+s*s/(wide*wide));
        soma::Rod d; d.parent=head; d.at=.5; d.a=r.centre+out*(.9*edge); d.b=d.a+out*far; d.up=way; d.side=soma::unit(soma::cross(way,out)); d.wideA=.30*far; d.wideB=.16*far; d.highA=std::max(.0012,.05*far); d.highB=std::max(.0008,.025*far); d.chain=chain+k; d.link=0; d.order=2; if (n==2) d.twin=first+1-k;
        const double all=skeleton::kFlesh*soma::kPi*.23*far*.5*(d.highA+d.highB)*far; d.kg[soma::hard]=.2*all; d.kg[soma::muscle]=.1*all; d.kg[soma::soft]=.7*all; for (double v:d.kg) d.mass+=v; d.centre=(d.a+d.b)*.5; d.inertia={d.mass*far*far/12,d.mass*far*far/12,d.mass*.05*far*far/4};
        d.hardR=.4*d.highA; d.hardT=d.hardR; d.stiff=5e6; d.strong=3e6; d.dense=1100; d.skin=.3*d.highB; d.axis=d.side; d.low=-.6; d.high=.6; d.swing=.5; d.twist=.8; const int i=int(b.rods.size()); b.mass+=d.mass; b.rods.push_back(d); auto coat=b.coats[std::size_t(head)]; coat.length*=.25; b.coats.push_back(coat);
        soma::Sense q; q.what=soma::Feels::sound; q.rod=i; q.at=d.a; q.look=out; q.radius=.3*far; q.cone=1.2; q.twin=-1; b.senses.push_back(q); }
    return n; }
}

// GIVEN(folk-hunted): a tenth of the deaths of a people that lives by its hands are the doing of hunters, as in Bestiary.h: its colours go by the sun, by germs and by what its own know each other by more than by hiding; by the lives Thought.h follows.
inline constexpr double kFolkHunted=.10;
/// Dresses it. The wardrobe is that of its tree and can dress its beasts as well.
inline Look dress(cloak::Wardrobe& w, People& p, const biome::Planet& planet, double airKg, const cloak::Guise& who={}) {
    Look o; if (!p.present) return o; auto guise=who; if (guise.help<0) guise.help=p.wit.help; if (guise.grown<0 && p.wit.spanY>0) guise.grown=p.wit.grownY/p.wit.spanY; w.dress(p.body,p.kin,p.wit.group,kFolkHunted,guise); o.hide=w.worn[p.kin.number]; o.colours=w.colours[p.kin.number]; const auto b=w.beast(p.kin); o.feels=senses::wakes(site(w.places[std::size_t(p.place)],planet,airKg),life(p,b)); if (o.feels.ear>.15*headM(p)) o.ears=detail::ears(p.body,o.feels.ear);
    if (p.skull>0) face::eyes(p.body,p.hands,o.feels.aside,o.feels.eye);
    // As large as such days ask for (Senses.h), if there is room: no more than half of the head round them. The genes of the tree stay behind what pays, for it is young.
    for (auto& q:p.body.senses) if (q.what==soma::Feels::light && q.radius>0) { const auto& r=p.body.rods[std::size_t(q.rod)]; const double big=std::min(o.feels.eye,face::room(r)); if (big>q.radius) { q.radius=big; q.finest=senses::detail::fine(big,p.kind.chitin); } }
    // An eye lies in bone, and bone does not bend: joints of the trunk that lie beside an eye are grown together.
    for (const auto& q:p.body.senses) if (q.what==soma::Feels::light && q.radius>0) for (auto& r:p.body.rods) if (r.order==0 && r.parent>=0 && std::fabs(soma::dot(r.a-q.at,soma::unit(r.b-r.a)))<1.2*q.radius) r.low=r.high=r.swing=r.twist=0;
    for (std::size_t i=0;i<p.body.rods.size();++i) if (const auto& r=p.body.rods[i];r.order==2 && std::find(p.hands.begin(),p.hands.end(),r.chain)!=p.hands.end()) p.body.coats[i].length*=.2;      // bare fingers feel more
    return o; }
} // namespace aiverse::genesis::becoming

#pragma once
// GENESIS, what carries the loads of one settlement in one year: all that Carriage.h knows is tried on its streets with its loads, and what takes the least work of a year stays. docs/cart.md
//
//   const auto c=cart::cartOf(years.at(500),goods::frameOf(folk),{people, metres to its edge, metres of its wider streets, km of all of them, whether they are made});
#include "Cart.h"
#include "Errand.h"

namespace aiverse::genesis::cart {
using Streets=errand::Town;
// GIVEN(cart-load): a m3 of goods as it is stacked weighs 400 kg; a bed is 2.2 times as long as wide and stacked nine tenths as high; to come out of what is carried.
inline constexpr double kStacked=400, kLong=2.2, kHigh=.9;
// GIVEN(cart-day): loads are moved in 3600 hours of a year, and a carrier comes back empty half of the time.
inline constexpr double kWorked=3600, kFull=.5;
// GIVEN(cart-stop): what goes among those who walk stops within twice the width of the street, braking with three tenths of its weight.
inline constexpr double kBrakes=.3;

// GIVEN(cart-form): what bears only a pull (thread, film, hide) bellies out, what grows is round, what is sawn lies flat, what is bent of a sheet lies between; a skin as strong as bone spans .45 m from rib to rib, a stronger one by the fourth root of its strength; to come out of the search of forms (src/Fabric.h).
inline double flatOf(goods::Make m) { using goods::Make; switch (m) { case Make::Thread: case Make::Film: return 0; case Make::Hide: return .1; case Make::Living: return .15; case Make::Reed: case Make::Glass: return .3; case Make::Bone: case Make::Carbon: return .4; case Make::Timber: return .9; case Make::Earth: return .8; default: return .6; } }

// GIVEN(far-stop): between towns whatever comes is told of ahead, so it may stop with a seventh of its weight.
/// What Cart.h knows of one of them. stopM: how far it may roll on; handKg: what one of them carries, arm: how far a hand goes.
inline rig::Ask rigged(const Cart& c, const goods::Then& t, const goods::Frame& f, double stopM, bool rides, bool current) {
    rig::Ask a; const auto& u=c.under; a.kg=c.loadKg+c.tareKg; a.mps=c.mps; a.stopM=stopM; a.gravity=std::max(f.gravityG,.03)*9.80665; a.laid=c.on==On::Rail || c.on==On::Below; a.roughM=a.laid ? .0005 : c.way>=0 ? .004 : .012; a.handN=std::max(f.loadKg*a.gravity*1.6,20.); a.handM=std::max(.45*f.arm,.1); a.watts=c.driven ? c.watts : 0; a.rides=rides; a.current=current; a.led=!c.driven; a.belts=u.known && u.gear==under::Gear::Belt; a.wheels=u.known && u.gear==under::Gear::Wheel ? c.wheels : 0;
    if (u.known) { a.radiusM=u.radiusM; a.wideM=u.wideM; a.axleM=std::max(u.axleM,.006); a.wheelKg=u.kg/std::max(u.count,1); } a.gaugeM=c.wideM; a.lengthM=c.longM; a.watt=t.watt>0 ? t.watt : 5e-4; return a;
}
/// by: what Carriage.h says of it, for carriage::told(). what: for which errand. load: a load::Kind, -1: what that errand carries most of; to a building place that is broken ground.
inline Cart cartOf(const goods::Then& t, const goods::Frame& f, const Streets& s, carriage::Carrier* by=nullptr, errand::Errand what=errand::Errand::Goods, int load=-1) {
    using namespace carriage; Cart o; o.known=true; const double g=std::max(t.state.ground.gravityG,.05)*9.80665;
    // Two of them pass each other in a street; a beast with its baskets goes wherever one of them does.
    const double wide=.42*s.wideM; const Route r=errand::of(t,f,s)[std::size_t(what)];
    o.tonsYear=r.tons; o.kmEach=r.km; const auto all=ways(t,f,r); if (all.empty() || all[0].no!=No::None) return o;
    // What throws air down has to be found whole (Craft.h): no louder than they bear, no wider than the street. If nothing is, the next best way it is.
    std::size_t at=0; for (;at<all.size() && all[at].no==No::None && all[at].bear==Bear::Blow;++at) { const auto& c=all[at]; ride::Place town; town.deckM=std::max(15.,s.wideM); craft::Ask a{.loadKg=c.loadKg,.mps=c.mps,.kgM3=r.kgM3,.airHours=kWorked*.5,.roomM=what==errand::Errand::Far ? 30 : s.wideM}; if (r.folk) { a.abreast=1; a.rows=std::clamp(int(c.loadKg/std::max(f.massKg,1.)),1,6); a.abreast=a.rows>3 ? 2 : 1; a.rows=(a.rows+a.abreast-1)/a.abreast; } o.craft=craft::seek(t,f,ride::placeOf(t,f,town),a); if (o.craft.known) break; } if (at==all.size() || all[at].no!=No::None) return o;
    const auto& c=all[at]; if (by) *by=c; o.id=c.id; o.loadKg=c.loadKg; o.tareKg=c.tareKg; o.mps=c.mps; o.watts=c.watts;
    if (c.bear==Bear::Back && c.push==Push::Walk) return o;
    using nation::Carry; o.on=On::Ground; switch (c.bear) { case Bear::Back: o.carry=Carry::Striders; break; case Bear::Slide: o.carry=Carry::Skids; break; case Bear::Swim: o.carry=Carry::Floats; o.on=On::Water; break; case Bear::Hang: o.carry=Carry::Threadway; o.on=On::Thread; break; case Bear::Lift: case Bear::Wing: o.carry=Carry::Gliders; o.on=On::Air; break; default: o.carry=Carry::Wheels; }
    if (c.way==Way::Tube) { o.carry=Carry::Burrows; o.on=On::Below; } else if (c.way==Way::Rail || c.way==Way::Coils) o.on=On::Rail;
    o.wideM=std::max(c.bear==Bear::Back ? .5 : .3,std::cbrt(c.loadKg/(kStacked*kLong*kHigh))); o.longM=o.wideM*kLong; o.highM=o.wideM*kHigh; o.driven=c.push!=Push::Walk && c.push!=Push::Beasts; if (c.bear!=Bear::Back) { o.hull=int(c.hull); o.flat=flatOf(c.hull); o.span=std::clamp(.45*std::sqrt(std::sqrt(std::max(t.of(c.hull).pa,1e6)/1e8)),.15,.9); } if (c.way!=Way::Open && c.way!=Way::Air && c.way!=Way::Water && c.way!=Way::Sea) o.way=int(c.road);
    // Its body is sought as a whole: its size, its form, its stuff; then the thread that bears it, or what it stands on.
    // GIVEN(far-wide): between towns there is room for 2.4 m.
    const bool far=what==errand::Errand::Far; const double year=c.mps*3.6*kWorked*.6; const auto body=[&](bool stands) { cabin::Ask a{c.loadKg,c.mps,far ? 2.4 : stands ? .85*wide : wide,far ? 30 : s.wideM,year,c.tonKm,r.kgM3,c.road}; a.stands=stands; a.riders=r.folk ? std::clamp(int(std::ceil(c.loadKg/std::max(1.15*f.massKg,1.))),1,8) : 0; a.shafts=(c.push==Push::Beasts || c.push==Push::Walk) && c.loadKg<=1500; const auto q=cabin::seek(t,f,a); if (!q.known) return false; o.cabin=q; o.longM=q.longM; o.wideM=q.wideM; o.highM=q.highM; o.hull=q.hull; return true; };
    if (o.on==On::Thread) { if (body(false)) { o.tareKg=o.cabin.kg; if (by) { by->hull=goods::Make(o.hull); by->tareKg=o.cabin.kg; } } }
    else if (o.craft.known) { const auto& h=o.craft.hull; o.blades=int(o.craft.hubs.size()); o.bladeM=o.craft.blade.longM; o.longM=h.longM; o.wideM=h.wideM; o.highM=h.highM; o.hull=h.make; o.tareKg=o.craft.kg-o.loadKg; o.mps=o.craft.mps; if (by) { by->hull=goods::Make(o.hull); by->tareKg=o.tareKg; } }
    else if (c.bear!=Bear::Back && c.bear!=Bear::Swim && c.bear!=Bear::Slide && body(true)) { if (!r.folk && load<0 && what==errand::Errand::Build) load=int(load::Kind::Loose); // What is light for its room or has to keep its form goes in smaller loads through a narrow street.
        if (load>=0 && c.bear!=Bear::Lift && c.bear!=Bear::Wing) { load::Ask q{.kg=c.loadKg,.tonsYear=r.tons,.wideM=far ? 2.4 : .85*wide,.longM=std::max(3.,2*s.wideM),.carry=c.tonKm*year/1000*.5,.driven=o.driven,.current=c.fuel==Fuel::Wire || c.fuel==Fuel::Charge}; for (;q.kg>.1*c.loadKg;q.kg*=.75) if (o.load=load::seek(t,f,load::Kind(load),q); o.load.known) break; if (o.load.known) { const auto& b=o.load; auto& k=o.cabin; o.loadKg=q.kg; k.longM=o.longM=b.longM; k.wideM=o.wideM=b.wideM; k.highM=o.highM=b.highM; k.hull=o.hull=b.make; k.frame=b.frame; k.ribs=b.ribs; k.ribM=b.ribM; k.skinM=b.skinM; k.nose=0; k.bend=8; k.kg=b.kg; k.doorM=std::min(k.doorM,.4*b.longM); } }
        using under::Gear; const auto gear=c.bear==Bear::Tread ? Gear::Belt : c.bear==Bear::Legs ? Gear::Leg : c.bear==Bear::Creep ? Gear::Skin : c.bear==Bear::Logs ? Gear::Log : Gear::Wheel;
        if (c.bear==Bear::Cushion || (c.bear==Bear::Field && c.hang>=0)) { o.tareKg=std::max(o.cabin.kg*1.6,.35*c.loadKg); const hover::Ask q{o.loadKg+o.tareKg,c.mps,o.longM,o.wideM,far ? 4. : .85*s.wideM,std::max(t.state.ground.air,.01),g,c.drag,t.watt>0 ? t.watt : 5e-4,f.heightM}; o.hover=c.bear==Bear::Cushion ? hover::cushion(t,q) : hover::magnets(t,c.hang,r.hang[std::size_t(c.hang)],q); if (by) by->tareKg=o.tareKg; }
        if (c.bear!=Bear::Lift && c.bear!=Bear::Wing && c.bear!=Bear::Cushion && c.bear!=Bear::Field) { under::Ask q{o.loadKg+c.tareKg,c.mps,year,o.wideM,o.longM,o.highM,c.fuel==Fuel::Food ? 0 : t.watt,0,gear!=Gear::Wheel ? 0 : o.cabin.hang==1 ? 2 : 4}; const auto on=o.on==On::Rail || o.on==On::Below ? under::kRailed : c.way==Way::Road ? under::kPaved : under::soil(t); o.under=under::seek(t,on,gear,q,g/9.80665); if (!o.under.known && q.count==4) { q.count=6; o.under=under::seek(t,on,gear,q,g/9.80665); } if (!o.under.known && q.count==6) { q.count=8; o.under=under::seek(t,on,gear,q,g/9.80665); } } }
    if (c.push==Push::Beasts) { o.beasts=c.bear==Bear::Back ? 1 : int(std::clamp(std::ceil(c.watts/(500*std::min(1.3,1/std::sqrt(g/9.80665)))),1.,4.)); o.crew=1; } else if (c.push==Push::Walk) o.crew=int(std::max(1.,std::ceil(c.crew)));
    // A wheel is the larger the softer the ground: it has to climb out of its own rut. On a laid way a small one does.
    if (c.bear==Bear::Roll) { const double soft=std::clamp(.25+.5*nation::Ground::ramp(200,1400,t.state.ground.rainMm)+.3*t.state.ground.mats-.3*t.state.ground.rock,.1,1.); o.wheelM=o.wideM*(c.way==Way::Open ? .3+.35*soft : c.way==Way::Road ? .34 : .2); o.wheels=!o.driven && c.loadKg<=1000 ? 2 : 4; if (o.under.known) { o.wheelM=o.under.radiusM; o.wheels=o.under.count; } }
    if (o.under.known && (o.wheels>0 || o.under.gear==under::Gear::Belt)) o.rig=rig::seek(t,mechanism::can(t,f),rigged(o,t,f,far ? std::max(60.,c.mps*c.mps/(2*.15*g)) : 2*s.wideM,r.folk,c.fuel==Fuel::Wire || c.fuel==Fuel::Charge));
    const double trip=2*r.km*1000/std::max(o.mps,.1)+3600*(.05+goods::detail::pow(o.loadKg/1000,.55)*1.6/std::sqrt(std::max(t.hand,1.))); o.many=r.tons*1000/std::max(o.loadKg*2*kFull,1.)*trip/(kWorked*3600); if (s.allKm>0) o.many*=std::min(1.,s.allKm/(r.net*r.km)); return o;
}
} // namespace aiverse::genesis::cart

#pragma once
// GENESIS, what stands on the ground beside a house. Nobody puts a pen, a shed or a fence there: a household has water to bring, food that has to last until things grow again, wood to dry, work that is
// done under the sky and beasts that come in the night. For each of these it is reckoned in hours a year what it costs and what it saves, and what does not pay is not there (docs/yard.md).
//
//   const auto who=things::people(site);                       // src/Things.h
//   auto y=yard::yard(who,home,seed);                          // home: how wide the house is, where its door looks, what it holds already; y.all: every thing, its size, stuff, place and reason
//   const auto up=yard::raised(y,who,seed);                    // src/YardCast.h: poles, sheets and a skin, as a house is written; the middle of the house is 0,0, the ground is 0
//   yard::told(y.all[i],true), yard::because(y.all[i],true)
//
//   water      whoever has a vessel goes with a full load and catches the rain of the roof; whoever has none goes for every use
//   food       what is eaten while nothing grows, less what the rooms hold; it stands on posts where the wet and the beasts take more than the posts cost
//   to dry     what is to last has to lose its water first: so many square metres in the wind, by how much the air takes up
//   fuel, ash  a pile that dries before it burns; what is left of the fire lies until the beds want it
//   a roof     over those who work outside, where rain or sun would stop them for longer than it takes to build
//   beds       every square metre by the door gives food without a way to go, while food is dear
//   a pen      for beasts of their own, as high as those can jump under this weight
//   a fence    round it all, where beds and stores lose more to beasts, or eyes cost more, than the fence does
// Rough: one mean year. What is guessed is marked GIVEN and stands in docs/given.md. No engine, no files. The same numbers give the same yard.
#include "Things.h"

namespace aiverse::genesis::yard {
using fabric::Kind; using hollows::Moves; using things::People; using shelter::kPi;

enum class What : std::uint8_t { Water, Grain, Rack, Fuel, Ash, Roof, Beds, Pen, Fence, count };
/// The house the yard belongs to. roundM: of the circle its walls stay within; freeM: of the circle the yard may fill; doorYaw: which way its door looks; doorM: how wide the way to it is.
struct Home {
    double roundM=4, freeM=10, doorYaw=0, doorM=1.2, roofM2=40, storeM3=0; bool net=false, fuel=true; double means=1;      // storeM3: food the rooms hold; net: water and heat come by pipe; fuel: its pile is not drawn with the house already; means: what they own against the mean house
    double herdKg=0, beastKg=60;      // beasts of their own, all together and each; 0: they keep none
};
struct Item {
    What what=What::Water; Kind frame=Kind::Timber, skin=Kind::Timber; double l=1, w=1, h=1, thick=.02, up=0; int many=1; bool round=false, lid=false; double hours=0, saves=0; std::array<double,4> tell{};      // up: on posts so high; hours: a year; saves: what is left of the gain after them; tell: numbers for because()
    double x=0, y=0, yaw=0; bool placed=false;
};
struct Yard { Home home; std::vector<Item> all; int lost=0; const Item* of(What k) const { for (const auto& q:all) if (q.what==k && q.placed) return &q; return nullptr; } };

namespace detail {
using things::detail::Shop; using things::detail::pull; using things::detail::dense; using things::detail::leg; using cells::ramp;
inline double arc(double c) { return dmath::atan2(std::sqrt(std::max(0.,1-c*c)),c); }
inline double cube(double x) { return x>0 ? dmath::pow(x,1/3.) : 0; }
// GIVEN(yard-weather): what stands out in the rain lasts half as long as a wall under its roof, and a third where it is wet all year.
inline double wears(const People& p) { return 2+p.wet; }
/// Cheapest stuff for posts; Kind::count: they have none.
inline Kind post(const Shop& s) { Kind best=Kind::count; double least=1e300; for (Kind k:{Kind::Timber,Kind::Bone,Kind::Living,Kind::Reed,Kind::Metal}) if (s.has(k)) { const double v=s.kg(k)*dense(k)/std::cbrt(std::max(1.,fabric::kPhysics[std::size_t(k)].stiff)); if (v<least) { least=v; best=k; } } return best; }
/// A vessel that lets no water through. l, w, h, thick; hours a year. V: cubic metres.
inline Item vessel(const People& p, const Shop& s, double V) { Item o; o.what=What::Water; o.round=true; o.hours=1e300; for (Kind k:{Kind::Fired,Kind::Timber,Kind::Living,Kind::Lime,Kind::Concrete,Kind::Metal,Kind::Plastic,Kind::Ceramic,Kind::Glaze,Kind::Hide}) if (s.has(k)) for (double tall:{.6,1.,1.5}) {
        const double r=cube(V/(2*kPi*tall*.86)), h=2*r*tall; if (h>.75*p.who.highM+.2) continue; const double least=k==Kind::Timber ? .02 : k==Kind::Concrete ? .06 : k==Kind::Metal ? .001 : k==Kind::Plastic || k==Kind::Hide ? .003 : .009, wall=std::max(least,3*1000*p.g*p.weight*h*r/pull(k)), kg=(2*kPi*r*h+kPi*r*r)*wall*dense(k); if (wall>.4*r) continue;
        const double year=s.year(k,kg,wears(p)*(k==Kind::Hide ? 3 : 1),p.at.time.patience)+(1+4*kPi*r*h)*p.at.time.byHand(.6)/std::max(3.,p.at.time.patience*.5); if (year<o.hours) { o.hours=year; o.frame=o.skin=k; o.l=o.w=2*r; o.h=h; o.thick=wall; } } return o; }
/// A roof on posts of that floor and height: hours a year; frame Kind::count: they have nothing for it.
inline Item roof(const People& p, const Shop& s, double l, double w, double h) { Item o; o.what=What::Roof; o.l=l; o.w=w; o.h=h; o.hours=1e300; o.frame=post(s); if (o.frame==Kind::count) return o; const double A=l*w*1.25, push=.5*p.at.place.airDense*p.at.place.stormMps*p.at.place.stormMps*.4*l*w; const int n=std::max(4,2*(1+int(l/3))); const double r=leg(o.frame,std::max(push,30*A*p.g)/n,h);
    for (Kind k:{Kind::Thatch,Kind::Timber,Kind::Hide,Kind::Woven,Kind::Reed,Kind::Metal,Kind::Plastic,Kind::Living}) if (s.has(k)) { const double thick=k==Kind::Thatch ? .15 : k==Kind::Reed || k==Kind::Living ? .08 : k==Kind::Timber ? .025 : k==Kind::Woven ? .012 : .002, kg=A*thick*dense(k)*(k==Kind::Thatch ? .4 : 1), bars=(n*h+2*l+4*w)*kPi*r*r*dense(o.frame);
        const double year=s.year(k,kg,wears(p)*(k==Kind::Hide || k==Kind::Woven ? 3 : 1),p.at.time.patience)+s.year(o.frame,bars,wears(p),p.at.time.patience)+(.5*A+n)*p.at.time.byHand(.6)/std::max(2.,std::min(p.at.time.patience,s.lasts[std::size_t(k)])); if (year<o.hours) { o.hours=year; o.skin=k; o.thick=thick; o.many=n; o.up=r; } } return o; }
/// A fence so high and so long, of what costs least: posts with rails, wattle, a hedge, a wall of stones or wire. blind: nobody looks through.
// GIVEN(yard-fences): hours of bare hands for a metre of it and years it lasts: wattle 1.5 a square metre and 8 years, reeds .8 and 4, rails .8 and 15, boards 1.6 and 15, stones 4 and 60, a hedge 25 years, wire .4 and 20.
inline Item fence(const People& p, const Shop& s, double high, double metres, bool blind) { Item o; o.what=What::Fence; o.h=high; o.l=metres; o.hours=1e300; const Kind stick=post(s); const auto offer=[&](Kind k, double kgM, double workM, double thick, double lasts) { if (!s.has(k) || (k!=Kind::Rubble && k!=Kind::Living && k!=Kind::Cob && stick==Kind::count)) return; const double year=metres*(s.year(k,kgM,wears(p),p.at.time.patience)+workM*p.at.time.byHand(.6)/std::max(1.5,std::min(lasts,2*p.at.time.patience))); if (year<o.hours) { o.hours=year; o.skin=k; o.frame=stick==Kind::count ? k : stick; o.thick=thick; } };
    offer(Kind::Woven,high*.02*dense(Kind::Woven)*.5,1.5*high,.03,8); offer(Kind::Reed,high*.03*dense(Kind::Reed)*.5,.8*high,.04,4); if (!blind) offer(Kind::Timber,high*3*.05*.035*dense(Kind::Timber),.8*high,.035,15); else offer(Kind::Timber,high*.02*dense(Kind::Timber),1.6*high,.02,15); offer(Kind::Rubble,high*(.25+.25*high)*dense(Kind::Rubble)*.75,4*high,.3+.2*high,60); offer(Kind::Living,0,.6*high+.6*high*high,.35,25); if (!blind) offer(Kind::Metal,high*.4,.4*high,.004,20); return o; }
}

/// What pays for this household, before anything has a place.
// GIVEN(yard-water): a head of our weight uses 15 litres a day, as in src/Borne.h; without a vessel one goes three times a day; seven tenths of the rain on a roof can be caught, and it falls 8 mm at a time.
// GIVEN(yard-food): a kilogram of dry food holds 14.5 MJ, a cubic metre 650 kg of it; as it comes in it holds one and a half times its weight in water; a third of what is not dried is lost, all this within a month after the harvest.
// GIVEN(yard-beds): a square metre of bed gives 6 MJ a year on good ground and asks for 2.2 hours of bare hands; no more than 15 % of what they eat comes from beds.
// GIVEN(yard-beasts): of what stands open beasts take up to 30 % from beds, 12 % from stores and 15 % from a herd, where they are many.
// GIVEN(yard-eyes): to be looked at in the yard costs a head like us 15 hours a year.
inline std::vector<Item> own(const People& p, const Home& home) {
    using namespace detail; std::vector<Item> o; const Shop s(p); const auto& t=p.at.time; const auto& P=p.at.place; const auto& b=p.at.body; const double heads=std::max(1,p.life.heads), H=p.who.highM, E=b.watts*shelter::kYear/1e6, small=dmath::pow(p.kg/65,.75), rains=std::max(.02,P.rainMm/8/365); if (p.who.moves==Moves::Floats || t.stay<.3) return o;      // who hangs in the air or goes on in a season has no yard
    const double eats=heads*E, field=std::min(1.,t.farm/.7), wild=P.beasts; const bool upright=p.limbs.legs==2; double kept=0, grown=0; const auto add=[&](Item q, double gain) { q.saves=gain-q.hours; if (q.saves>0 && q.hours<1e299) o.push_back(q); return q.saves>0 && q.hours<1e299; };
    // Water.
    if (!home.net && !p.sea) { const double need=15*small*heads, km=P.waterKm>=0 ? std::clamp(P.waterKm,.03,5.) : .25, load=std::max(1.,b.loadKg*1.2), trip=(2*km*1000/std::max(.1,b.walkMps)/3600+.05)*t.hand, bare=365*trip*std::max(3.,need/load); Item best; double most=0, bestGain=0; for (double days:{.5,1.,2.,4.,8.,16.}) { const double V=need*days/1000; auto q=vessel(p,s,V); if (q.hours>1e299) continue; const double dry=1/rains, caught=std::min(need*365,home.roofM2*P.rainMm*.7)*days/(days+dry), gain=bare-(need*365-caught)/load*trip; if (gain-q.hours>most) { most=gain-q.hours; bestGain=gain; q.tell={need,km,caught/(need*365),days}; best=q; } } if (most>0) add(best,bestGain); }
    // Food for the time in which nothing grows.
    const double cold=P.seasonC>.5 ? arc(std::clamp((P.warmC-5)/P.seasonC,-1.,1.))/kPi : P.warmC<5 ? 1 : 0, lean=std::clamp(std::max(cold,.35*ramp(1.5,3,P.wettest)),.04,.8), dryKg=eats*lean*(.4+.6*field)/14.5*std::clamp(home.means,.4,3.)*std::min(1.,t.foodHours/.35), m3=std::max(0.,dryKg/650-home.storeM3);
    if (m3>.05 && t.foodHours>0) { const double worth=m3*650*14.5*t.foodHours; const auto in=things::store(p,m3,true,worth); if (in.hours<1e299) { Item q; q.what=What::Grain; q.frame=q.skin=in.frame; q.l=q.w=in.l; q.h=in.h; q.thick=in.thick; q.many=std::max(1,in.legs); q.round=in.round; q.lid=true; q.hours=in.hours; const double bad=.05+.35*p.wet+.12*wild; Item best=q; double least=q.hours+worth*bad; best.hours=q.hours; double gain=worth*(.6-bad);
            // On posts, under a roof of its own.
            const Kind stick=post(s); if (stick!=Kind::count) { const double up=std::max(.5,.35*H), V=m3*1.4, high=std::min(.6*H+.3,cube(V)*1.1), wide=std::sqrt(V/high/1.3), len=1.3*wide; const auto over=roof(p,s,len,wide,up+high+.3); const double r=leg(stick,m3*650*p.g/4,up), kg=(4*up*kPi*r*r+(len*wide+2*(len+wide)*high)*.025)*dense(stick), cost=over.hours+s.year(stick,kg,wears(p),t.patience)+(2+3*(len+wide)*high)*t.byHand(.6)/std::max(2.,t.patience), left=.05+.05*p.wet+.02*wild; if (cost+worth*left<least) { best.up=up; best.many=1; best.round=false; best.l=len; best.w=wide; best.h=high; best.hours=cost; best.frame=stick; best.skin=over.skin; best.thick=std::max(over.thick,.01); gain=worth*(.6-left); best.tell[3]=r; } }
            best.tell={m3*650,lean,wild,best.tell[3]}; if (add(best,gain)) kept=worth; } }
    // Drying it.
    if (!p.sea && dryKg>5 && t.foodHours>.1) { const double takes=std::clamp((1.2+.09*std::max(0.,P.warmC+.6*P.seasonC))*(1-.75*p.wet)*(.5+.5*std::min(2.,P.windMps/3.5))*std::sqrt(1.22/std::max(.05,P.airDense)),.15,8.), A=1.5*dryKg/30/takes; const Kind stick=post(s); if (stick!=Kind::count) { Item q; q.what=What::Rack; q.frame=stick; q.skin=s.has(Kind::Reed) ? Kind::Reed : s.has(Kind::Woven) ? Kind::Woven : stick; const double reach=std::min(1.05*H,p.limbs.armM+.7*H); q.many=std::clamp(int(reach/(.28*H+.1)),1,4); q.h=reach; const double floor=std::min(A/q.many,16.); q.w=std::min(1.6*p.limbs.armM+.2,std::sqrt(floor)); q.l=std::clamp(floor/q.w,.8,7.); q.thick=.018; const double kg=(4*q.h*kPi*.03*.03+q.many*2*(q.l+q.w)*kPi*.02*.02)*dense(stick)+q.many*q.l*q.w*.006*300; q.hours=kg*s.kg(stick)*(1/std::max(t.patience,1.)+.25)+(1+q.l*q.many*.4)*t.byHand(.6)*.3; const double share=std::min(1.,q.l*q.w*q.many/A); q.tell={A,takes,dryKg,share}; add(q,dryKg*14.5*t.foodHours*.33*share*(1-.6*p.wet)); } }
    // Fuel and what is left of it.
    double ash=0; if (p.fire && !home.net && !p.sea) { const auto f=things::fire(p); const double MJ=f.tell[3]*(1+1.5*cold), heat=16, kg=MJ/heat, months=std::clamp(12*lean,1.,6.), m=kg*months/12; Item q; q.what=What::Fuel; q.frame=q.skin=s.has(Kind::Timber) && P.trees>.05 ? Kind::Timber : s.has(Kind::Turf) ? Kind::Turf : Kind::Thatch; const double V=m/(q.frame==Kind::Timber ? 330 : 200); q.h=std::min({.6*H,1.6,cube(V*1.5)}); q.w=std::min(.5*p.limbs.armM+.15,cube(V)*1.2); q.l=V/(q.h*q.w); while (q.l>5) { q.l*=.5; q.w*=2; } q.hours=(.5+V)*t.byHand(.6); q.tell={kg,months,V,0}; ash=kg*(q.frame==Kind::Timber ? .012 : .05); if (home.fuel) add(q,MJ*t.fuelHours*.3*(.4+.6*p.wet)); else q.saves=0; }
    // A roof over whoever works outside.
    if (!p.sea) { const double out=heads*8*365*(1-t.indoor)*std::clamp(1.15-t.farm,.1,.6), hot=ramp(27,38,P.warmC+.6*P.seasonC+.5*P.dayC)*P.clear, lost=std::min(.5,.9*std::min(.4,rains*.35)+.5*hot), each=1.3*H*std::max(p.who.wideM,.3*H)*4; const double together=std::clamp(heads*std::clamp(1.15-t.farm,.1,.6),1.,6.), A=each*together*.6; auto q=roof(p,s,std::sqrt(A*1.5),std::sqrt(A/1.5),1.12*H+.1); q.tell={out,lost,P.rainMm,hot}; add(q,out*lost*.25); }
    // Beds.
    const double ring=kPi*(home.freeM*home.freeM-home.roundM*home.roundM)*.45; if (P.grow>.05 && ring>3 && t.foodHours>0) { const double gives=6*P.grow*(ash>20 ? 1.15 : 1), net=gives*t.foodHours-2.2*t.byHand(.5)/std::max(1.,p.kg/65*.5+.5); if (net>0) { Item q; q.what=What::Beds; q.frame=q.skin=Kind::Living; const double A=std::min(ring,.15*eats/gives); q.w=std::min(1.7*p.limbs.armM,2.4); q.l=std::clamp(home.freeM*.55,1.2,6.); q.many=std::clamp(int(A/(q.l*q.w)+.5),1,10); const double have=q.many*q.l*q.w; q.h=.12+.03*P.rainMm/1000; q.thick=std::clamp(.35*P.grow*std::sqrt(9.81/std::max(1.,p.g)),.1,.9); q.hours=have*2.2*t.byHand(.5); q.tell={have,gives,have*gives/eats,0}; if (add(q,have*gives*t.foodHours)) grown=have*gives*t.foodHours; } }
    if (ash>4) { Item q; q.what=What::Ash; q.frame=q.skin=Kind::Cob; q.round=true; const double V=ash*(grown>0 ? .5 : 1)/500; const double r=cube(V*3/(kPi*.6)); q.l=q.w=2*r; q.h=.6*r; q.hours=.1; q.tell={ash,V,grown>0 ? 1. : 0.,0}; q.saves=1; o.push_back(q); }
    // Beasts of their own.
    double herd=0; const double jump=std::clamp(9.81/std::max(.5,p.g*std::max(.1,p.weight)),.4,3.); if (home.herdKg>0 && home.beastKg>0) { const double each=home.beastKg, n=std::max(1.,home.herdKg/each), tall=.21*dmath::pow(each,.33), floor=n*1.6*dmath::pow(each/60,.67)+1; herd=home.herdKg*7*.33*t.foodHours; const double side=std::sqrt(floor); auto q=fence(p,s,std::clamp(tall*(.75+.4*jump),.3,3.),4*side,false); q.what=What::Pen; q.round=q.skin!=Kind::Timber; q.many=int(n+.5); q.l=q.w=q.round ? 2*std::sqrt(floor/kPi) : side; q.tell={n,tall,jump,4*side}; if (!add(q,herd*(.12+.15*wild)+365*.3*t.hand)) herd=0; }
    // Round it all.
    if (upright || p.limbs.legs>0) { if (p.who.moves==Moves::Walks || p.who.moves==Moves::Crawls || p.who.moves==Moves::Flies) { const double length=2*kPi*home.freeM-home.doorM*1.3, gain=wild*(.30*grown+.12*kept*.5), eyes=15*p.life.shy*heads*(p.who.eyes ? 1 : 0)*(1-dmath::exp(-(p.at.people)/60.)); const double low=std::clamp(.55*(.5+.5*jump),.4,2.); auto a=fence(p,s,low,length,false), c=fence(p,s,1.05*H,length,true); const double na=gain-a.hours, nc=gain*1.1+eyes-c.hours; auto q=nc>na ? c : a; q.round=true; q.tell={gain,nc>na ? eyes : 0,jump,length}; add(q,nc>na ? gain*1.1+eyes : gain); } }
    return o;
}

/// Puts everything somewhere: the fence on the rim, the way to the door free, what is used most nearest to the door, beds in rows, the pen as far off as it goes. What finds no room is dropped, and `lost` counts it.
inline Yard yard(const People& p, Home home, std::uint64_t seed) {
    Yard y; auto dice=seek::dice(seed^0x9a4d51ull); home.freeM=std::max(home.freeM,home.roundM+.5); y.home=home; auto all=own(p,home); const double c0=dmath::cos(home.doorYaw), s0=dmath::sin(home.doorYaw), rim=home.freeM-.45; struct Spot { double x, y, yaw, l, w; }; std::vector<Spot> taken;
    const auto meet=[](const Spot& a, const Spot& b, double gap) { const auto one=[&](const Spot& u, const Spot& v) { const double c=dmath::cos(u.yaw), s=dmath::sin(u.yaw), dx=v.x-u.x, dy=v.y-u.y, C=std::fabs(dmath::cos(u.yaw-v.yaw)), S=std::fabs(dmath::sin(u.yaw-v.yaw)); return std::fabs(dx*c+dy*s)>u.l*.5+gap+(v.l*C+v.w*S)*.5 || std::fabs(-dx*s+dy*c)>u.w*.5+gap+(v.l*S+v.w*C)*.5; }; return !one(a,b) && !one(b,a); };
    const auto set=[&](Item q, double l, double w, double off, double side, double gap, bool rows) { double best=1e9; Spot at{}; for (int k=0;k<500;++k) { const double a=home.doorYaw+(dice.roll()*2-1)*kPi, r=home.roundM+(home.freeM-home.roundM)*dice.roll(); Spot t{r*dmath::cos(a),r*dmath::sin(a),rows ? home.doorYaw+(k&1 ? kPi*.5 : 0) : a+kPi*.5,l,w}; bool ok=true; const double C=dmath::cos(t.yaw), S=dmath::sin(t.yaw); double nearest=1e9; for (int i=0;i<8;++i) { static constexpr int u[]{-1,0,1,1,1,0,-1,-1}, v[]{-1,-1,-1,0,1,1,1,0}; const double X=t.x+u[i]*l*.5*C-v[i]*w*.5*S, Y=t.y+u[i]*l*.5*S+v[i]*w*.5*C, R=std::hypot(X,Y); if (R>rim) ok=false; nearest=std::min(nearest,R); const double ahead=X*c0+Y*s0, aside=std::fabs(-X*s0+Y*c0); if (ahead>0 && aside<home.doorM*.6) ok=false; } if (nearest<home.roundM+.1 || !ok) continue;
            { const double ahead=t.x*c0+t.y*s0, aside=std::fabs(-t.x*s0+t.y*c0); if (ahead>0 && aside<home.doorM*.6+std::min(l,w)*.5) continue; } for (const auto& z:taken) if (meet(z,t,gap)) { ok=false; break; } if (!ok) continue; const double turn=std::fabs(dmath::atan2(-t.x*s0+t.y*c0,t.x*c0+t.y*s0))/kPi, out=(r-home.roundM)/std::max(.1,home.freeM-home.roundM), v=std::fabs(turn-side)+std::fabs(out-off)+.25*dice.roll(); if (v<best) { best=v; at=t; } }
        if (best>1e8) return false; q.x=at.x; q.y=at.y; q.yaw=at.yaw; q.placed=true; taken.push_back(at); y.all.push_back(q); return true; };
    std::stable_sort(all.begin(),all.end(),[](const Item& a, const Item& b) { const auto rank=[](What k) { switch (k) { case What::Fence: return 0; case What::Pen: return 1; case What::Roof: return 2; case What::Grain: return 3; case What::Water: return 4; case What::Rack: return 5; case What::Fuel: return 6; case What::Ash: return 7; default: return 8; } }; return rank(a.what)<rank(b.what); });
    for (auto q:all) switch (q.what) {
        case What::Fence: q.placed=true; y.all.push_back(q); break;
        case What::Pen: if (!set(q,q.l,q.w,1,.9,.4,false)) ++y.lost; break;
        case What::Roof: { bool ok=false; for (double k:{1.,.75,.55}) { auto r=q; r.l*=k; r.w*=k; if ((ok=set(r,r.l,r.w,.3,.3,.3,false))) break; } y.lost+=!ok; break; }
        case What::Grain: if (q.up>0) { if (!set(q,q.l,q.w,.5,.55,.4,false)) ++y.lost; } else { const int n=std::min(q.many,6); q.many=1; for (int i=0;i<n;++i) y.lost+=!set(q,q.l,q.w,.05,.4,.06,false); } break;
        case What::Water: if (!set(q,q.l,q.w,0,.2,.1,false)) ++y.lost; break;
        case What::Rack: { bool ok=false; for (double k:{1.,.7,.45}) { auto r=q; r.l*=k; if ((ok=set(r,r.l,r.w,.7,.35,.4,false))) break; } y.lost+=!ok; break; }
        case What::Fuel: { bool ok=false; for (int k=0;k<3 && !ok;++k) { ok=set(q,q.l,q.w,0,.35,.1,false); if (!ok) q.l*=.6; } y.lost+=!ok; break; }
        case What::Ash: if (!set(q,q.l,q.w,.9,.6,.2,false)) ++y.lost; break;
        default: { const int n=q.many; q.many=1; for (int i=0;i<n;++i) if (!set(q,q.l,q.w,.75,.7,.35,true)) { auto r=q; r.l*=.55; if (!set(r,r.l,r.w,.75,.7,.35,true)) { ++y.lost; break; } } break; } }
    return y;
}

/// What it is, in words made of what it does: nothing here has a name before it is reckoned.
inline std::string told(const Item& q, bool ru=false) {
    char b[240]; const auto cm=[](double m) { return int(m*100+.5); }; static constexpr const char* en[]{"water that waits by the house","food until things grow again","where food dries in the wind","fuel that dries before it burns","ash of the hearth","a roof over the work outside","beds by the door","where their beasts stay at night","round the yard"}; static constexpr const char* rs[]{"запас воды у дома","еда до нового урожая","где еда сохнет на ветру","топливо сохнет до огня","зола очага","крыша над работой во дворе","грядки у двери","где ночуют их звери","вокруг двора"};
    std::snprintf(b,sizeof b,ru ? "%s: %d × %d см, высота %d см" : "%s: %d x %d cm, %d cm high",(ru ? rs : en)[std::size_t(q.what)],cm(q.l),cm(q.w),cm(q.h)); std::string o=b; if (q.what==What::Fence) { std::snprintf(b,sizeof b,ru ? "%s: %d м, высота %d см" : "%s: %d m, %d cm high",(ru ? rs : en)[std::size_t(q.what)],int(q.l+.5),cm(q.h)); o=b; } if (q.up>0 && q.what==What::Grain) { std::snprintf(b,sizeof b,ru ? ", на столбах %d см" : ", on posts of %d cm",cm(q.up)); o+=b; } return o;
}
inline std::string because(const Item& q, bool ru=false) {
    char b[300]; const auto& t=q.tell; b[0]=0; switch (q.what) {
        case What::Water: std::snprintf(b,sizeof b,ru ? "нужно %.0f л в день, до воды %.2f км; с крыши %.0f %%, хватает на %.1f дня" : "%.0f litres a day, %.2f km to the water; %.0f %% off the roof, lasts %.1f days",t[0],t[1],100*t[2],t[3]); break;
        case What::Grain: std::snprintf(b,sizeof b,ru ? "%.0f кг не входит в комнаты" : "%.0f kg the rooms do not hold",t[0]); break;
        case What::Rack: std::snprintf(b,sizeof b,ru ? "высушить %.0f кг на %.0f м², воздух берёт %.1f кг с м² в день" : "%.0f kg to dry on %.0f m2, the air takes %.1f kg a m2 a day",t[2],t[0],t[1]); break;
        case What::Fuel: std::snprintf(b,sizeof b,ru ? "жгут %.0f кг в год, лежит %.0f мес." : "%.0f kg burnt a year, lies %.0f months",t[0],t[1]); break;
        case What::Ash: std::snprintf(b,sizeof b,ru ? "%.0f кг в год%s" : "%.0f kg a year%s",t[0],t[2]>0 ? (ru ? ", половина уходит на грядки" : ", half goes to the beds") : ""); break;
        case What::Roof: std::snprintf(b,sizeof b,ru ? "под небом работают %.0f ч в год, погода мешает %.0f %% из них" : "%.0f hours a year under the sky, weather stops %.0f %% of them",t[0],100*t[1]); break;
        case What::Beds: std::snprintf(b,sizeof b,ru ? "%.0f м² дают %.0f %% еды" : "%.0f m2 give %.0f %% of the food",t[0],100*t[2]); break;
        case What::Pen: std::snprintf(b,sizeof b,ru ? "зверей %.0f, ростом %.0f см" : "%.0f beasts, %.0f cm tall",t[0],100*t[1]); break;
        case What::Fence: std::snprintf(b,sizeof b,ru ? "звери унесли бы %.0f ч труда, чужие глаза стоят %.0f ч" : "beasts would take %.0f hours of work, eyes cost %.0f",t[0],t[1]); break;
        default: break; }
    std::string o=b; std::snprintf(b,sizeof b,ru ? "; стоит %.0f ч в год, выигрыш %.0f" : "; costs %.0f hours a year, gains %.0f",q.hours,q.saves); return o+b;
}
} // namespace aiverse::genesis::yard

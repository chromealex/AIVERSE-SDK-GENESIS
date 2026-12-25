#pragma once
// The years of a people for src/Dwell.h: what their hands can make, what a field bears and what house they come to, out of their own story (src/Choice.h, src/Means.h). No ages. No renderer.
#include "Dwell.h"
#include "Means.h"
#include "ShelterSite.h"
#include "../planet/Sites.h"
#include <memory>

namespace genesis::world {
/// Prices of stuffs by what they have learnt, not by a table of ages. Limits as in cells::stuffs.
inline void dwellPrices(aiverse::genesis::shelter::Time& t, const aiverse::genesis::cells::Hands& h, const aiverse::genesis::nation::Ground& g, const aiverse::genesis::weigh::Purse& p) {
    using namespace aiverse::genesis; using shelter::Fabric; using shelter::kNone; for (int i=0;i<shelter::kFabrics;++i) { const auto& m=shelter::kFabric[i]; bool can=true; double hours=m.hours+(m.joule>0 ? m.joule/1e6*std::min(1.,t.fuelHours) : 0), late=0;
        switch (Fabric(i)) { case Fabric::Brush: can=h.plants; hours/=std::clamp(g.grow+.2,.25,1.); break; case Fabric::Pole: can=h.plants; hours=g.trees>.05 ? .12/std::min(1.,g.trees*3) : hours/std::clamp(g.grow+.2,.25,1.); break; case Fabric::Stone: can=h.stone; break; case Fabric::Ice: can=h.ice; break;
            case Fabric::Cast: can=h.heat>=5; late=h.heat-5; break; case Fabric::Grown: can=h.living>=3; late=h.living-3; break; case Fabric::Woven: can=h.spin>=2; late=h.spin-2; break; case Fabric::Film: can=h.spin>=5; late=h.spin-5; break; case Fabric::Iron: can=p.has(weigh::Stuff::Iron) && p.skill[std::size_t(weigh::Skill::Heat)]>=3; late=1; break; case Fabric::Glass: can=h.heat>=4; late=h.heat-4; break; case Fabric::Carbon: can=p.has(weigh::Stuff::Carbon) && p.skill[std::size_t(weigh::Skill::Spin)]>=6; late=1; break; default: break; }
        t.price[std::size_t(i)]=can ? hours*(*m.tech ? 1+3*dmath::exp(-1.2*late) : 1)*t.byHand(m.machine) : kNone; }
}
struct DwellFolk { aiverse::genesis::dwell::People people; aiverse::genesis::choice::Story story; double planted=1e9; };      // planted: the first year in which they stay in one place for as long as a house stands, five years
/// charm: 0..1 of weigh::Purse for this people (src/Taste.h).
inline DwellFolk dwellFolk(const ShelterSite& s, bool hive=false) {
    using namespace aiverse::genesis; DwellFolk o; o.people.place=s.place; o.people.body=s.body; o.people.mores=taste::mores(s.folk,taste::kinOf(s.folk,s.place.rainMm,hive)); const auto home=shelterHome(s); o.story=choice::live(home,-10000,3000); o.people.births=.2/home.folk.grown;
    for (const auto& y:o.story.years) if (means::of(home,o.story,s.body,y.year).time.stay>=5) { o.planted=y.year; break; } return o;
}
/// The house of every year grows out of the one before, so years are to be asked in order. `s` and `f` have to outlive it.
inline aiverse::genesis::dwell::Lives dwellLives(const ShelterSite& s, const DwellFolk& f) {
    using namespace aiverse::genesis; const auto home=std::make_shared<choice::Home>(shelterHome(s)); const auto parts=std::make_shared<shelter::Parts>();
    return [&s,&f,home,parts](double year, double landHours) {
        auto m=means::of(*home,f.story,s.body,year); auto& t=m.time; const auto p=choice::purse(f.story,year,home->folk); dwellPrices(t,m.hands,home->ground,p); t.charm=taste::weight(f.people.mores); shelter::Asked ask; ask.landHours=landHours; const auto found=shelter::seek(s.place,s.body,t,*parts,ask,12,.02); *parts=found.parts;
        dwell::Life q; q.time=t; q.house=dwell::house(found.view,t.hand); q.heat=s.body.fire ? p.skill[std::size_t(weigh::Skill::Heat)] : p.skill[std::size_t(weigh::Skill::Living)]*.5; const double fine=p.skill[std::size_t(weigh::Skill::Fine)], living=p.skill[std::size_t(weigh::Skill::Living)]; q.carry=1+1.5*std::max(0.,fine-1);
        // What a square metre of tended ground gives, W: between the steps of Choice.h (planted, bred), with the ground of a whole planet taken as a half of what is good.
        const double y=.002*dmath::exp(std::clamp(living-1,0.,3.)/3*dmath::log(15.))*std::max(.1,home->ground.grow); q.fieldM2=home->folk.foodW/y*(1-.7*m.gathered); return q; };
}
/// A valley to try things in: a river with bends, a terrace, hills, a brook. seed: another one. Metres.
struct Valley { unsigned seed=1; double rough=1;
    double wave(int k) const { return 6.2831853*aiverse::genesis::taste::detail::chance(seed,std::uint64_t(k)); }
    double off(double x, double y) const { return y+95-55*std::sin(x/170+wave(1))-18*std::sin(x/61+wave(2)); }
    double brook(double x, double y) const { return x-60*std::cos(wave(3))-40*std::sin(y/95+wave(4)); }
    double high(double x, double y) const { const double d=std::fabs(off(x,y)), up=std::max(0.,d-14); double h=std::min(d,14.)*.1-1.4+3.2*(1-std::exp(-up/45))+rough*26*(1-std::exp(-up*up/9e4)); h+=rough*(2.4*std::sin(x/83+wave(5))*std::sin(y/71+wave(6))+1.1*std::sin(x/37+y/43+wave(7)))*std::min(1.,up/60); if (y>-95) { const double b=brook(x,y); h-=1.5*std::exp(-b*b/90)*std::min(1.,up/20); } return h; }
    double water(double x, double y) const { const double d=std::fabs(off(x,y)); double w=d<11 ? 2.2*(1-d*d/121)*(.55+.45*std::sin(x/130+wave(8)))+.05 : 0; if (off(x,y)>0 && std::fabs(brook(x,y))<2.6) w=std::max(w,.12); return w; }
    double good(double x, double y) const { const double d=std::fabs(off(x,y)); return d<12 ? 0 : std::clamp(.95*std::exp(-d/900)+.25*std::sin(x/310+wave(9))*std::sin(y/270+wave(10)),.08,1.); } };
/// The real ground of a planet about a direction: metres east and north of it, as nation::over() and the scene lay them. The surface has to outlive it.
struct Ground { const planet::Surface* s=nullptr; planet::Vec up, east, north;
    Ground(const planet::Surface& a, double latDeg, double lonDeg) : s(&a) { up=planet::Sites::frame(latDeg,lonDeg).up; east=planet::normalize(planet::cross({0,1,0},up)); north=planet::cross(up,east); }
    planet::Vec at(double x, double y) const { return planet::normalize(up*s->radius()+east*x+north*y); }
    double high(double x, double y) const { return s->height(at(x,y),2)-s->height(up,2); }
    double water(double x, double y) const { const auto d=at(x,y); return std::max(0.,s->water(d,2)-s->height(d,2)); }
    /// How good a field is there, 0..1: soil and what grows on it, warm enough, not steep, not under water.
    double good(double x, double y) const {
        const auto d=at(x,y); if (s->water(d,20)>s->height(d,20)) return 0; double a, b; const int face=planet::faceOf(d,a,b), level=std::clamp(int(std::floor(std::log2(s->radius()*planet::kPi/2/(20.*8)))),1,24); const double m=std::ldexp(1.,level); const auto cell=[&](double q) { return std::int32_t(std::clamp((q+1)/2*m,0.,m-1)); };
        const planet::Tile tile{face,level,cell(a),cell(b)}; if (!(tile==was)) { was=tile; constexpr int n=8, W=n+3; std::array<double,std::size_t(W*W)> h{}; std::array<planet::Cover,std::size_t(W*W)> c{}; s->fill(tile,n,h.data(),c.data()); double soil=0; for (const auto& p:c) soil+=std::max({int(p.soil),int(p.grass),int(p.trees)}); grows=soil/(255.*W*W); }
        const double rise=std::hypot(s->height(at(x+20,y),20)-s->height(at(x-20,y),20),s->height(at(x,y+20),20)-s->height(at(x,y-20),20))/40; return grows*std::clamp(1.25-rise*4,.05,1.)*std::clamp((s->warmth(d)+4)/10,.05,1.); }
private: mutable planet::Tile was{-1,0,0,0}; mutable double grows=0; };
} // namespace genesis::world

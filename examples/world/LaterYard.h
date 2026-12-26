#pragma once
// What the people of one visitor (src/Own.h) builds once it has kilns, and once engines drive its towns (src/Later.h), reckoned where they look at it. In steps, so that a page stays free and may stop:
// first the years of that people and what a town is worth in them, then building by building, each by itself, on as many cores as there are.
//
//   later_yard::Yard y(numbers,who);  if (y.may()) while (!y.step()) {}      // y.ages: the first kilns, then engines; none where these never come so far
//   later_yard::Rise r(y.ages[0],number,trials);  while (!r.step()) {}  r.file()      // a mass and, where it is a skin, what is raised over it: a piece of a file of Found.h
#include "AbodeMass.h"
#include "DwellBody.h"
#include "LaterShape.h"
#include "../../src/LaterProof.h"
#include "../../src/LaterTale.h"
#include <type_traits>

namespace genesis::world::later_yard {
using namespace aiverse::genesis;
/// A town of one age, as plain numbers: whoever reckons a building needs nothing else, neither the planet nor the years. from: when it begins; each, edge: what amid() came to.
struct Age { double from=0, engines=0, each=0, edge=0; std::uint64_t luck=0; later::Folk folk; hollows::Habit habit; }; static_assert(std::is_trivially_copyable_v<Age>);
inline later::Site town(const Age& a) { auto s=later::site(a.folk,a.habit); s.eachM2=a.each; s.edge=a.edge; later::spread(s); s.rent=1.2*s.edge+s.wayHours; s.landHours=.03*s.edge+s.landMid; return s; }      // the last words of later::amid()

class Yard {
public:
    std::vector<Age> ages;
    Yard(const std::string& numbers, std::string_view who) : at_(shelterSite(planet::Json(numbers))) {
        if (!at_.present) return; const auto b=met(at_,who); if (!b.present || b.sea || (!b.like && (b.mind.home==minds::Home::ice || b.mind.home==minds::Home::clouds))) return;      // those of the sea floor, under ice and in the clouds have no towns in the scene yet
        if (at_.life.who.empty() || b.mind.swarm>1) dwellBody(at_,b.kg,b.heightM);      /* of a mind in many bodies each has a bed of its own */ luck_=own::seed(at_.seed,who,own::Of::houses); fate_=who.empty() ? at_.seed : own::seed(at_.seed,who,own::Of::history); t_.who=shape(b); const int minds_=t_.who.minds; auto body=at_.body; body.wideM=t_.who.wideM; body.climbs=t_.who.climbs;
        t_.at.place=at_.place; t_.at.body=body; t_.at.light=at_.work.ground.flux; t_.at.eyes=at_.folk.bigEyes*(at_.folk.day ? 1 : 3); t_.kg=b.kg; t_.light=(at_.starK<3600 ? .35 : at_.starK<5000 ? .7 : 1)*(at_.work.ground.airPa>1.013e6 ? .1 : 1); t_.band=double(at_.folk.band)/minds_; t_.fire=at_.folk.fire; t_.luck=luck_;
        using hollows::Moves; if (t_.who.moves==Moves::Flies) { t_.wingM=1.9*dmath::pow(b.kg/12,.36); t_.flyMps=b.mover.flyMps; } else if (t_.who.moves==Moves::Floats) { t_.wingM=t_.who.wideM; t_.flyMps=3; }
        t_.home=shelterHome(at_); t_.frame=goods::frameOf(at_.folk); t_.frame.flies=t_.who.moves==Moves::Flies || t_.who.moves==Moves::Floats; able_=true;
    }
    bool may() const { return able_; }
    /// A step more, up to some seconds: the years; the house of their parents, which their hands know and their eyes like; each of the ages. true: there is no more to tell.
    bool step() {
        if (!able_) return true; const int n=turn_++;
        if (n==0) { later::lives(t_); return false; } if (n==1) { later::works(t_,fate_); return false; } if (n==2) { later::tools(t_); return false; }
        if (n==3) { for (int k=0;k<2;++k) from_[std::size_t(k)]=later::when(t_,k ? 18 : 3,k); return from_[0]>1e8 && from_[1]>1e8; }
        if (n==4) { parents(); return false; }
        if (looks_) { if (!looks_->step(100)) return false; auto k=looks_->kept(); if (k.sum.net>old_.sum.net) { old_=std::move(k); lived_=looking_; } looks_.reset(); if (heads_<3) { look(heads_++); return false; } if (!old_.plan.all.empty() && old_.sum.net>0) { old_=hollows::tidy(lived_,std::move(old_)); hollows::Desk d; hollows::detail::lay(lived_,old_.plan,d); habit_=hollows::manner(lived_,old_.plan,d); } return false; }
        while (age_<2 && from_[std::size_t(age_)]>1e8) ++age_; if (age_>1) return true;
        Age a; a.from=from_[std::size_t(age_)]; a.engines=age_; a.folk=later::folk(t_,a.from); a.habit=habit_; a.luck=own::seed(luck_,age_ ? "engines" : "kilns",own::Of::houses); const auto s=later::amid(later::site(a.folk,habit_),a.luck,4000); a.each=s.eachM2; a.edge=s.edge; ages.push_back(a); return ++age_>1;
    }
    const later::Tale& tale() const { return t_; }
    /// How a body is built, as Hollows.h asks for it.
    static hollows::Who shape(const DwellBody& b) {
        using hollows::Moves; hollows::Who w; w.highM=b.heightM; if (b.like) { const auto& u=b.form; w.longM=.18*b.heightM*u.girth; w.wideM=.27*b.heightM*u.girth; w.climbs=u.life.climb>.55 || u.wings>0; if (u.wings>0) w.moves=Moves::Flies; return w; }
        const auto& m=b.mind; const auto& k=m.ways; w.longM=std::max(m.length,.2)*b.heightM; w.wideM=std::max(m.wide*b.heightM,b.kg/(400*w.longM*b.heightM)); w.minds=std::max(1,m.swarm); w.eyes=m.eyes>0; w.basks=m.still; w.moves=m.still ? Moves::Stays : m.home==minds::Home::air || k.bag>.99 ? Moves::Floats : k.wing>.99 ? Moves::Flies : k.crawl>.99 ? Moves::Crawls : Moves::Walks; w.climbs=b.mover.grip>=.5 || w.moves==Moves::Flies || w.moves==Moves::Floats; w.turns=(w.longM<w.wideM*1.3 && m.legs!=1) || w.moves==Moves::Crawls; return w;
    }
    /// Whose town it is. A visitor named in the numbers meets the people the scene shows them, body and beasts and all (NationLand.h, whoLives); else dwellWho() tells who would stand there.
    static DwellBody met(const ShelterSite& s, std::string_view who) {
        if (s.life.who.empty()) return dwellWho(s,who); DwellBody o; const auto& in=s.life; const auto seed=own::seed(in.seed,in.who); auto body=s.body; o.kg=s.folk.massKg; o.heightM=s.folk.heightM;
        if (kinfolk::wantsBeasts(in)) { auto wild=in; wild.upright=wild.strange=false; o.mind=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,bestiary::forebears(made::kinds(wild)),in.world); if (!o.mind.present) return o; if (o.mind.wits==minds::Wits::pack) o.kg=o.mind.unitKg; else o.mind.swarm=1; o.sea=o.mind.home==minds::Home::seabed; body.kg=o.kg; o.mover=grove::ofMinds(o.mind,body,s.place); o.present=true; return o; }
        o.like=o.present=true; o.form=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); if (o.form.present) o.mover=grove::ofUpright(o.form,body,s.place); else o.form.girth=s.folk.girth; return o;
    }
private:
    ShelterSite at_; later::Tale t_; std::uint64_t luck_=0, fate_=0; bool able_=false; int turn_=0, age_=0, heads_=0; std::array<double,2> from_{1e9,1e9};
    std::unique_ptr<hollows::Life_> looks_; hollows::Site looking_, lived_; hollows::Kept old_; hollows::Habit habit_;
    /// The last village before the kilns: what they had to build with then.
    void parents() { const double y=std::min(from_[0],from_[1])-50; const auto m=means::of(t_.home,t_.story,t_.at.body,y); auto& s=t_.at; s.time=m.time; s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); look(heads_++); }
    void look(int k) { constexpr int heads[]{4,8,14}; auto life=hollows::lives(t_.who,t_.at,t_.luck); life.heads=heads[k]*(t_.who.minds>1 ? std::max(1,t_.who.minds/2) : 1); looking_=hollows::site(t_.at,t_.who,life); looks_=std::make_unique<hollows::Life_>(looking_,luck_+std::uint64_t(k),700); }
};

/// One building of an age: its own luck, its own search, and only what the elastic body does not refute.
class Rise {
public:
    Rise(const Age& a, int number, int trials) : site_(town(a)), luck_(a.luck+std::uint64_t(number)*7349), sought_(site_,luck_,trials) {}
    bool step(int turns=100) { if (!sought_.step(turns)) return false; if (!sought_.stands || !bytes_.empty()) return true; cast(); return true; }
    bool stands() const { return sought_.stands; }
    const later::Kept& kept() const { return sought_.kept; }
    const later::Site& site() const { return site_; }
    double wide() const { return wide_; }
    const std::vector<std::uint8_t>& file() const { return bytes_; }
private:
    static constexpr double kNet=1.5e6;      // points of the net a skin is caught in
    static constexpr std::size_t kFaces=60000;      // of a skin, floors and all: as many as a crowd of houses shares
    later::Site site_; std::uint64_t luck_; later::Sought sought_; std::vector<std::uint8_t> bytes_; double wide_=0;
    void cast() { const auto& k=sought_.kept; auto b=std::make_shared<later::Body>(site_,k.plan,k.sum); wide_=2*b->wide; const auto h=late::of(b,site_,k); if (h.storey>0) { h.mass(std::uint32_t(luck_)).write(bytes_); return; } h.ground(std::uint32_t(luck_)).write(bytes_); auto r=h.cast(kNet); r.skin=abode::slim(r.skin,kFaces,.02); r.write(bytes_); }
};
} // namespace genesis::world::later_yard

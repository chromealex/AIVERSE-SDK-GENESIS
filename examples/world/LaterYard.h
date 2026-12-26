#pragma once
// What the people of one visitor (src/Own.h) builds once it has kilns, and once engines drive its towns (src/Later.h), reckoned where they look at it. In steps, so that a page stays free and may stop:
// first the years of that people and what a town is worth in them, then building by building, each by itself, on as many cores as there are.
//
//   later_yard::Yard y(numbers,who);  if (y.may()) while (!y.step()) {}      // y.ages, as they came: the first kilns, the first engines, and the first years in which walls are planted; without those that never come
//   later_yard::Rise r(y.ages[0],number,trials);  while (!r.step()) {}  r.file()      // a mass and, where it is a skin, what is raised over it: a piece of a file of Found.h
//   later_yard::Works w(y.ages[0],late::Use::Hall);  while (!w.step()) {}  w.file()      // what the town shares: the hall, the vats, the water; one of each kind, w.told().count of them in a town
#include "../../src/YardCast.h"
#include "AbodeMass.h"
#include "DwellBody.h"
#include "LaterWorks.h"
#include "../../src/Hive.h"
#include "../../src/LaterKin.h"
#include "../../src/LaterProof.h"
#include "../../src/LaterRide.h"
#include "../../src/LaterTale.h"
#include "../../src/Lamps.h"
#include <algorithm>
#include <type_traits>

namespace genesis::world::later_yard {
using namespace aiverse::genesis;
/// A town of one age, as plain numbers: whoever reckons a building needs nothing else, neither the planet nor the years. from: when it begins; each, edge: what amid() came to.
/// year, then: the same people halfway through that age and at the end of it, before the next begins or the reckoning ends.
/// grown: it began because they plant walls. body, time, light, craft: what Burden.h asks for besides.
/// crowd: those who share one mother and have to agree all together, people 0: nobody has to (src/Hive.h).
struct Age { double from=0, engines=0, grown=0, each=0, edge=0; shelter::Body body; shelter::Time time; double light=1; burden::Craft craft; std::uint64_t luck=0; later::Folk folk; hollows::Habit habit; std::array<double,2> year{}; std::array<later::Folk,2> then; hive::Crowd crowd{0}; ride::Place rides; }; static_assert(std::is_trivially_copyable_v<Age>);
inline later::Site town(const Age& a) { auto s=later::site(a.folk,a.habit); s.eachM2=a.each; s.edge=a.edge; later::spread(s); s.rent=1.2*s.edge+s.wayHours; s.landHours=.03*s.edge+s.landMid; return s; }      // the last words of later::amid()

class Yard {
public:
    std::vector<Age> ages; std::vector<lamps::Light> lights;      // lights: on their ways, all years of theirs
    /// people: how many live in the town, where that is known: a house of one mother meets under one roof, and that is as large as pays for so many.
    Yard(const std::string& numbers, std::string_view who, int moons=0, double people=0) : moons_(moons), at_(shelterSite(planet::Json(numbers))) {
        if (!at_.present) return; const auto b=met(at_,who); if (!b.present || b.sea || (!b.like && (b.mind.home==minds::Home::ice || b.mind.home==minds::Home::clouds))) return;      // those of the sea floor, under ice and in the clouds have no towns in the scene yet
        if (at_.life.who.empty() || b.mind.swarm>1) dwellBody(at_,b.kg,b.heightM);      /* of a mind in many bodies each has a bed of its own */ luck_=own::seed(at_.seed,who,own::Of::houses); fate_=who.empty() ? at_.seed : own::seed(at_.seed,who,own::Of::history); t_.who=shape(b); const int minds_=t_.who.minds; auto body=at_.body; body.wideM=t_.who.wideM; body.climbs=t_.who.climbs;
        t_.at.place=at_.place; t_.at.body=body; t_.at.light=at_.work.ground.flux; t_.at.eyes=at_.folk.bigEyes*(at_.folk.day ? 1 : 3); t_.kg=b.kg; t_.light=(at_.starK<3600 ? .35 : at_.starK<5000 ? .7 : 1)*(at_.work.ground.airPa>1.013e6 ? .1 : 1); t_.band=double(at_.folk.band)/minds_; t_.fire=at_.folk.fire; t_.luck=luck_;
        using hollows::Moves; if (t_.who.moves==Moves::Flies) { t_.wingM=1.9*dmath::pow(b.kg/12,.36); t_.flyMps=b.mover.flyMps; } else if (t_.who.moves==Moves::Floats) { t_.wingM=t_.who.wideM; t_.flyMps=3; }
        if (people>0 && !at_.life.who.empty() && whoLives(at_.life).traits.oneMother) { const auto& w=t_.who; auto& c=crowd_; c.people=people; c.lieM2=1.35*std::max(w.highM,w.longM)*w.wideM; c.mps=std::max(.2,body.walkMps); c.gravityG=at_.folk.gravity; c.airKg=1.2*at_.work.ground.airPa/101325; c.kg=b.kg; } t_.home=shelterHome(at_); t_.frame=goods::frameOf(at_.folk); t_.frame.flies=t_.who.moves==Moves::Flies || t_.who.moves==Moves::Floats; able_=true;
    }
    bool may() const { return able_; }
    /// A step more, up to some seconds: the years; the house of their parents, which their hands know and their eyes like; each of the ages. true: there is no more to tell.
    bool step() {
        if (!able_) return true; const int n=turn_++;
        if (n==0) { later::lives(t_); return false; } if (n==1) { later::works(t_,fate_); return false; } if (n==2) { later::tools(t_); return false; }
        if (n==3) { lights=lamps::lights(lamps::years(t_,moons_,at_.starK)); for (int k=0;k<2;++k) from_[std::size_t(k)]=later::when(t_,k ? 18 : 3,k); for (double y=-9900;y<t_.until;y+=50) if (const auto f=later::folk(t_,y);f.living>=3.5 && f.place.grow>.1) { from_[2]=y; break; } if (from_[2]<1e8) for (int k=0;k<2;++k) if (from_[std::size_t(k)]==from_[2]) from_[2]=1e9;      // planted from the first year of an age on: that age says it all
            if (crowd_.people>0) for (double y=-9900;y<t_.until;y+=50) if (means::of(t_.home,t_.story,t_.at.body,y).gathered<.5) { from_[3]=y; break; }      // a house of one mother builds for many from its first fields on, with no kiln
            for (int k=0;k<4;++k) if (from_[std::size_t(k)]<1e8) order_.push_back(k); std::stable_sort(order_.begin(),order_.end(),[&](int a, int b) { return from_[std::size_t(a)]<from_[std::size_t(b)]; }); return order_.empty(); }
        if (n==4) { parents(); return false; }
        if (looks_) { if (!looks_->step(100)) return false; auto k=looks_->kept(); if (k.sum.net>old_.sum.net) { old_=std::move(k); lived_=looking_; } looks_.reset(); if (heads_<3) { look(heads_++); return false; } if (!old_.plan.all.empty() && old_.sum.net>0) { old_=hollows::tidy(lived_,std::move(old_)); hollows::Desk d; hollows::detail::lay(lived_,old_.plan,d); habit_=hollows::manner(lived_,old_.plan,d); } return false; }
        if (age_>=int(order_.size())) return true; const int kind=order_[std::size_t(age_)];
        Age a; a.from=from_[std::size_t(kind)]; a.engines=kind==1; a.grown=kind==2; a.body=t_.at.body; a.light=t_.at.light; a.time=means::of(t_.home,t_.story,t_.at.body,a.from).time; a.craft=late::craft(t_,a.from,t_.who.minds>1); a.folk=later::folk(t_,a.from); a.habit=habit_; a.crowd=crowd_; a.rides=later::rides(t_,a.from); a.luck=own::seed(luck_,kind==3 ? "mothers" : kind==2 ? "walls" : kind ? "engines" : "kilns",own::Of::houses); const auto s=later::amid(later::site(a.folk,habit_),a.luck,4000); a.each=s.eachM2; a.edge=s.edge; { double end=t_.until; for (double y:from_) if (y>a.from+1 && y<end) end=y; for (int k=0;k<2;++k) { a.year[std::size_t(k)]=a.from+(end-a.from)*(k ? .95 : .5); a.then[std::size_t(k)]=later::folk(t_,a.year[std::size_t(k)]); } } ages.push_back(a); return ++age_>=int(order_.size());
    }
    /// What stands under the sky in the town of an age (src/Yard.h), some kinds of each: number 0-3 at a place where they deal, 4-7 the yard of a household. Bytes as those of a house; empty: nothing pays.
    struct Kit { bool deals=false; double wideM=0, highM=0; std::vector<std::uint8_t> file; };
    static constexpr int kKits=8;
    // GIVEN(yard-kits): who deals has three to four and a half metres round them, a household seven to ten, and till they have engines two hundredweights of beasts; by what a head deals in a day (Purpose.h) and the price of the ground.
    Kit kit(const Age& a, int number) const {
        namespace yard=aiverse::genesis::yard; Kit o; o.deals=number<4; auto from=t_.at; from.place=a.folk.place; from.body=a.body; from.time=a.time; from.have=cells::stuffs(means::of(t_.home,t_.story,t_.at.body,a.from).hands,from.body.heightM/4.5,from.time.fuelHours,from.soil,from.place.rainMm); const auto who=aiverse::genesis::things::people(hollows::site(from,t_.who,hollows::lives(t_.who,from,t_.luck))); const std::uint64_t seed=a.luck^0x9e3779b97f4a7c15ull*std::uint64_t(number+1);
        yard::Home h; const double big=std::clamp(a.folk.who.highM/1.75,.6,2.); h.roundM=o.deals ? .2 : 1; h.freeM=(o.deals ? 3+.5*number : 7+(number-4))*big; h.net=a.folk.hand>12; h.fuel=false; h.herdKg=!o.deals && a.folk.hand<12 ? 180 : 0; h.means=.6+.4*(number%4); auto y=yard::yard(who,h,seed);
        if (o.deals) std::erase_if(y.all,[](const yard::Item& q) { return q.what==yard::What::Fence || q.what==yard::What::Beds || q.what==yard::What::Ash; }); if (y.all.empty()) return o; const auto up=yard::raised(y,who,seed); if (up.empty()) return o; mass::Mass m; m.seed=std::uint32_t(seed); double high=1; for (const auto& q:y.all) if (q.placed) high=std::max(high,q.h+q.up); const int n=int(std::ceil(2*h.freeM)); m.make(1,-n*.5,-n*.5,-.5,n,n,int(high)+2); m.write(o.file); up.write(o.file); o.wideM=n; o.highM=high; return o; }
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
    int moons_; ShelterSite at_; later::Tale t_; std::uint64_t luck_=0, fate_=0; bool able_=false; int turn_=0, age_=0, heads_=0; std::array<double,4> from_{1e9,1e9,1e9,1e9}; hive::Crowd crowd_{0}; std::vector<int> order_;
    std::unique_ptr<hollows::Life_> looks_; hollows::Site looking_, lived_; hollows::Kept old_; hollows::Habit habit_;
    /// The last village before the kilns: what they had to build with then.
    void parents() { const double y=from_[std::size_t(order_[0])]-50; const auto m=means::of(t_.home,t_.story,t_.at.body,y); auto& s=t_.at; s.time=m.time; s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); look(heads_++); }
    void look(int k) { constexpr int heads[]{4,8,14}; auto life=hollows::lives(t_.who,t_.at,t_.luck); life.heads=heads[k]*(t_.who.minds>1 ? std::max(1,t_.who.minds/2) : 1); looking_=hollows::site(t_.at,t_.who,life); looks_=std::make_unique<hollows::Life_>(looking_,luck_+std::uint64_t(k),700); }
};

/// A house that stands, as plain numbers: its plan, how much of its stuffs may be counted on after the elastic body was asked, and what they are.
struct Root { later::Plan plan; double press=1, stiff=1; std::array<int,3> kind{}; }; static_assert(std::is_trivially_copyable_v<Root>);

/// One building of an age: its own luck, its own search, and only what the elastic body does not refute.
class Rise {
public:
    Rise(const Age& a, int number, int trials) : site_(town(a)), rides_(a.rides), luck_(a.luck+std::uint64_t(number)*7349), sought_(site_,luck_,trials) {}
    bool step(int turns=100) { if (!sought_.step(turns)) return false; if (!sought_.stands || !bytes_.empty()) return true; cast(); return true; }
    bool stands() const { return sought_.stands; }
    const later::Kept& kept() const { return sought_.kept; }
    const later::Site& site() const { return site_; }
    double wide() const { return wide_; }
    /// What others who build the like of it have to know.
    Root root() const { const auto &a=sought_.known().have[0], &b=site_.have[0]; Root r; r.plan=sought_.kept.plan; r.press=a.press/b.press; r.stiff=a.stiff/b.stiff; for (int k=0;k<3;++k) r.kind[std::size_t(k)]=int(site_.have[std::size_t(k ? k>1 ? r.plan.skin : r.plan.tie : r.plan.bear)].kind); return r; }
    /// What sits on it, and where a craft may stay at it (src/LaterFit.h).
    const fit::Fits& fits() const { return fits_; }
    const std::vector<std::uint8_t>& file() const { return bytes_; }
private:
    static constexpr double kNet=1.5e6;      // points of the net a skin is caught in
    static constexpr std::size_t kFaces=30000;      // of a skin, floors and all: as many as a crowd of houses shares
    later::Site site_; ride::Place rides_; std::uint64_t luck_; later::Sought sought_; fit::Fits fits_; std::vector<std::uint8_t> bytes_; double wide_=0;
    void cast() { const auto& k=sought_.kept; auto b=std::make_shared<later::Body>(site_,k.plan,k.sum); wide_=2*b->wide; fits_=fit::fits(site_,k.plan,k.sum,*b,later::craft(rides_,site_,k.plan,k.sum,luck_)); const auto h=late::of(b,site_,k); mass::Raised r;
        if (h.storey>0) h.mass(std::uint32_t(luck_)).write(bytes_); else { h.ground(std::uint32_t(luck_)).write(bytes_); r=h.cast(kNet); r.skin=abode::slim(r.skin,kFaces,.02); } late::fitted(*b,fits_,r); if (!r.empty()) r.write(bytes_); }
};

/// The same way to build for others (LaterKin.h): who is fewer or more, poorer or richer, builds later, or in the shade of neighbours. It is asked of the elastic body like the first, and counts on less until it stands.
class Kin {
public:
    Kin(const Age& a, const Root& r, int number) : rides_(a.rides), luck_(a.luck^(0x9e3779b97f4a7c15ull*std::uint64_t(number+1))) {
        need_=later::need(fortune::of(std::clamp((a.folk.band-3)/42,0.,1.)),std::max(2.,a.folk.kin),town(a).unitHeads,number); auto b=a; built_=a.from; if (const int k=int(need_.when*2+.5)-1;k>=0) { b.folk=a.then[std::size_t(k)]; built_=a.year[std::size_t(k)]; }
        plan_=r.plan; site_=need_.on(town(b)); if (!known(r)) { b.folk=a.folk; built_=a.from; site_=need_.on(town(b)); if (!known(r)) return; } for (auto& m:site_.have) { m.press*=r.press; m.pull*=r.press; m.stiff*=r.stiff; } more_=true;
    }
    bool step(int turns=100) {
        if (!more_) return true; if (!asked_) { kept_=later::fitted(site_,plan_,luck_+std::uint64_t(round_),kTrials); if (!kept_.any) kept_=later::live(site_,luck_+std::uint64_t(round_),kTrials,4,true,false); /* nothing like it suits them: they begin anew */ if (!kept_.any) return !(more_=false); asked_=std::make_unique<later::Question>(site_,kept_.plan,kept_.sum,later::Body(site_,kept_.plan,kept_.sum)); return false; }
        if (!asked_->go(turns)) return false; const auto v=later::verdict(asked_->said()); asked_.reset(); if (v.stands || !v.asked) { stands_=true; cast(); return !(more_=false); } if (++round_>=4) return !(more_=false); later::doubt(site_,v); return false;      // so small that the body has no cells for it: judge() has said that it bears itself
    }
    bool stands() const { return stands_; }
    const later::Need& need() const { return need_; }
    const later::Kept& kept() const { return kept_; }
    const later::Site& site() const { return site_; }
    double wide() const { return wide_; }
    double built() const { return built_; }
    const std::vector<std::uint8_t>& file() const { return bytes_; }
private:
    static constexpr int kTrials=3000; static constexpr double kNet=4e5; static constexpr std::size_t kFaces=14000;      // a town has dozens of them where it had four: together they weigh what those did
    ride::Place rides_; later::Need need_; later::Plan plan_; later::Site site_; later::Kept kept_; std::unique_ptr<later::Question> asked_; std::vector<std::uint8_t> bytes_; std::uint64_t luck_=0; double wide_=0, built_=0; int round_=0; bool more_=false, stands_=false;
    /// The numbers of its stuffs in that year; false: one of them is no longer made.
    bool known(const Root& r) { int* at[]{&plan_.bear,&plan_.tie,&plan_.skin}; for (std::size_t k=0;k<3;++k) { int i=0; while (i<int(site_.have.size()) && int(site_.have[std::size_t(i)].kind)!=r.kind[k]) ++i; if (i==int(site_.have.size())) return false; *at[k]=i; } return true; }
    void cast() { auto b=std::make_shared<later::Body>(site_,kept_.plan,kept_.sum); wide_=2*b->wide; const auto h=late::of(b,site_,kept_); mass::Raised r; const auto sits=fit::fits(site_,kept_.plan,kept_.sum,*b,later::craft(rides_,site_,kept_.plan,kept_.sum,luck_));
        if (h.storey>0) h.mass(std::uint32_t(luck_)).write(bytes_); else { h.ground(std::uint32_t(luck_)).write(bytes_); r=h.cast(kNet); r.skin=abode::slim(r.skin,kFaces,.05); } late::fitted(*b,sits,r); if (!r.empty()) r.write(bytes_); }
};

/// What the houses of a quarter share, one kind at a time (LaterWorks.h). As much of a town as knows one another comes to one hall and eats from the same vats.
// GIVEN(later-quarter): a quarter as big as the most that one building brings together (later-hull); by who trusts whom.
class Works {
public:
    Works(const Age& a, late::Use use, int trials=1200, int tries=20000) : site_(town(a)), luck_(a.luck^0x5bd1e995u*std::uint64_t(int(use)+1)), tries_(tries) {
        heads_=site_.unitHeads; farM_=.67*std::sqrt(heads_*site_.eachM2/later::kPi); if (use==late::Use::Hall) { cloth_=hall::cloth(site_); cloth_.townHeads=std::min(cloth_.townHeads,heads_); need_=hall::need(cloth_); trials_=trials; crowd_=a.crowd; if (crowd_.people>0) for (double h=std::min(crowd_.people,kFull);h>=40 && sizes_.size()<6;h*=.6) sizes_.push_back(h); begin(); }
        else { cells::Site at; at.place=a.folk.place; at.body=a.body; at.time=a.time; at.light=a.light; at.landHours=site_.landHours; works_=burden::site(at,a.craft); } told_.use=use; }
    Works(const Works&)=delete; Works& operator=(const Works&)=delete;
    /// Of a hall so many trials; of a yard one number of them in the town. true: there is no more to look for.
    bool step(int turns=25) {
        if (over_) return true; if (race_) { if (!race_->step(turns)) return false; hall::Kept k; for (auto& q:race_->all) if (q.any() && -q.best()<k.sum.hours) { k.plan=q.shape().plan; k.sum=q.shape().sum; k.any=true; } if (sizes_.empty()) { if (k.any) told_=late::hall(cloth_,need_,k); } else { const double h=need_.heads, hours=k.any ? k.sum.hours/h+hive::word(crowd_,h,k.plan.halfM*std::sqrt(k.plan.oval)) : 1e300; if (hours<hours_) { hours_=hours; heads_=h; told_=late::hall(cloth_,need_,k); } sizes_.erase(sizes_.begin()); if (!sizes_.empty()) { begin(); return false; } } }
        else if (part_<late::kParts) { late::look(works_,told_.use,heads_,farM_,luck_,tries_,late::kSplit[part_++],best_); return false; } else told_=late::yard(works_,told_.use,heads_,best_);
        over_=true; if (told_.any) told_.mass(std::uint32_t(luck_)).write(bytes_); return true; }
    const late::Stands& told() const { return told_; }
    double heads() const { return heads_; }
    const std::vector<std::uint8_t>& file() const { return bytes_; }
private:
    later::Site site_, cloth_; std::uint64_t luck_; int tries_, part_=0; double heads_=0, farM_=0; bool over_=false; hall::Need need_; std::vector<hall::Trials> tasks_; std::unique_ptr<seek::Race<hall::Trials>> race_; burden::Site works_; late::Best best_; late::Stands told_; std::vector<std::uint8_t> bytes_; int trials_=1200; hive::Crowd crowd_{0}; std::vector<double> sizes_; double hours_=1e299;
    static constexpr double kFull=12000;      // GIVEN(hall-full): no more are tried under one roof; the voice (hall-voice) ends sooner
    /// The roof over the next number of heads; where one mother has them all, each number is roofed and the hours of that roof and of coming to one mind decide.
    void begin() { if (!sizes_.empty()) { need_.m2*=sizes_.front()/need_.heads; need_.heads=sizes_.front(); } tasks_.clear(); for (int i=0;i<4;++i) tasks_.emplace_back(cloth_,need_,i,luck_); race_=std::make_unique<seek::Race<hall::Trials>>(tasks_,luck_,trials_,.2,-1e17); }
};
} // namespace genesis::world::later_yard

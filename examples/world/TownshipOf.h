#pragma once
// A settlement whole, from the numbers of a planet on its ground: for the worker, which hands Township::packed() to the scene. No renderer.
//   Townships all(surface, numbers, moons);  Township t; if (all.of(index, year, t)) ...      the first of them takes seconds: the whole history of the people
#include "AbodeFabric.h"
#include "AbodeFacade.h"
#include "AbodeGrown.h"
#include "AbodeNation.h"
#include "AbodeTaste.h"
#include "AbodeYard.h"
#include "AtHome.h"
#include "CityStreets.h"
#include "NationLand.h"
#include "Diggings.h"
#include "Dwellers.h"
#include "Trails.h"
#include "MatBed.h"
#include "Openings.h"
#include "Waterings.h"
#include "Township.h"

namespace genesis::world {

class Townships {
public:
    Townships(const planet::Surface& s, const std::string& numbers, int moons=0, bool limbs_=false) : text(numbers), limbs(limbs_), numbers_(text), land_(planet::Delve::untouched(s)), people(peopled(land_,text,moons,limbs_)) {}      // limbs: a city of theirs is shown, whatever body they have
    const std::string text; const bool limbs=false;
    bool any() const { return people.history.any; }
    /// Where such a town lies and how many live there, and lived a hundred years before; false: there is none.
    bool lies(int index, double year, planet::Vec& up, double& now, double& before) const {
        if (!any()) return false; const auto& h=people.history; const auto towns=[&](double y) { std::vector<nation::Town> by; for (const auto& t:nation::at(h,y).towns) if (t.body==0 && t.population>0) by.push_back(t); std::stable_sort(by.begin(),by.end(),[](const auto& a, const auto& b) { return a.population>b.population; }); return by; };
        const auto all=towns(year); if (index<0 || std::size_t(index)>=all.size()) return false; const auto& t=all[std::size_t(index)]; up=planet::normalize({t.dir.x,t.dir.y,t.dir.z}); now=t.population; before=0; for (const auto& q:towns(year-100)) if (q.id==t.id) before=q.population; return true;
    }
    const planet::Surface& ground() const { return land_; }
    /// index: which of the towns that live in that year, the most peopled first.
    bool of(int index, double year, Township& o, int way=-1, const abode::Found* found=nullptr) const {      // way: abode::Manner of another people, to see what theirs would be built of here; found: houses they came to by themselves, in the years these stand; a whole city of them also where a hive lives (AbodeHive.h)
        if (!any()) return false; const auto& h=people.history; const auto now=nation::at(h,year); std::vector<const nation::Town*> by; for (const auto& t:now.towns) if (t.body==0 && t.population>0) by.push_back(&t);
        std::stable_sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->population>b->population; }); if (index<0 || std::size_t(index)>=by.size()) return false;
        std::size_t life=h.lives.size(); for (std::size_t i=0;i<h.lives.size();++i) if (h.lives[i].id==by[std::size_t(index)]->id) life=i;
        if (life>=h.lives.size() || !nation::plan(h,people.land,life,year,o.plan) || !abode::town(h,people.land,life,year,o.homes,!(found && !found->late.empty() && !h.folk.hive && found->at(year)))) return false;
        const auto& j=numbers_; o.era=h.era(year); o.ways=h.ways; o.folk=h.folk; o.folk.forebear.clear(); o.year=year; o.locked=j.yes("locked"); o.build=abode::folk(h,o.plan.stock); if (found && o.folk.hive && found->at(year) && found->place.people>0) { o.folk.hive=false; o.build.way=int(abode::Manner::Grown); }
        aiverse::genesis::hive::Crowd crowd; if (o.folk.hive) { crowd=gathers(o,h,people.land,numbers_); if (aiverse::genesis::hive::cells(crowd,abode::kCellM3,o.folk.heightM)<1) { o.folk.hive=false; o.build.way=int(abode::Manner::Grown); } }      // too few to fill one body of comb live in houses like any other, only grown
        // One city over all the land: AbodeWhole.h, AbodeCarpet.h build it as far as the eye goes. The plan of the old town is of no use in it, nobody walks by those streets any more.
        if (year>=h.since[std::size_t(nation::Era::Whole)]) { o.homes.whole=abode::kWhole; o.plan.plots.clear(); o.plan.roads.clear(); o.plan.walls.clear(); o.plan.districts.clear(); o.plan.nodes.resize(std::min<std::size_t>(o.plan.nodes.size(),1)); }
        made::B::Input in; made::read(j,in); o.dayHours=double(in.planet.dayHours); o.cart=o.plan.plots.empty() ? aiverse::genesis::cart::Cart{} : cartOf(h,year,o.plan); if (o.cart.known && o.cart.on!=aiverse::genesis::cart::On::Backs) o.ways.carry=o.cart.carry;
        auto& l=o.land; const double mean=j.number("surfaceC",15), season=placeOf(j,std::asin(std::clamp(o.plan.dir.y,-1.,1.)),mean,people.land.rainMm).seasonK; l.gravity=people.land.gravityG; l.warm=mean+season; l.cold=mean-season; l.rain=people.land.rainMm; l.wood=o.plan.stock.wood; l.clay=o.plan.stock.clay; l.stone=o.plan.stock.stone;
        for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); const auto at=std::size_t(i); l.soil[at]=j.number("ground.soil"+n,l.soil[at]); l.rock[at]=j.number("ground.rock"+n,l.rock[at]); l.leaf[at]=j.number("plants.ground.leafColor"+n,l.leaf[at]); }
        if (way>=0) o.build.way=way; l.place=abode::place(j,h,life,year); abode::hands(l,h); l.known=true; if (o.folk.hive) { hived(o); o.homes.hall=aiverse::genesis::hive::hall(crowd).halfM; } else o.homes.dress=tastes_.of(j,h,people.land.radius,life,year,l,o.build); const bool model=found && !o.folk.hive && found->at(year); bool strolled=false; if (model) { const planet::Vec up=planet::normalize(o.homes.up), x=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? planet::Vec{0,1,0} : planet::Vec{1,0,0},up)), y=planet::cross(up,x); const double R=land_.radius();
            const auto high=[&](double a, double b) { return land_.height(planet::normalize(up*R+x*a+y*b),2); }; std::shared_ptr<const abode::Lots> laid; found->into(o.homes,year,std::clamp(h.folk.band,1,30),[&](double a, double b, double r) { double lo=1e9, hi=-1e9; for (int k=0;k<4;++k) { const double g=high(a+(k&1 ? r : -r)*.7,b+(k&2 ? r : -r)*.7); lo=std::min(lo,g); hi=std::max(hi,g); } return (hi-lo)/(2*r); },std::clamp((h.folk.band-3)/42.,0.,1.),[&](double cell, int n, float* to) {      // eight places at once; water is asked every fourth place and only where the ground is no higher than it might stand
                const double step=std::clamp(cell,4.,20.); std::array<planet::Vec,8> d; std::array<double,8> g; const auto way=[&](int i) { return planet::normalize(up*R+x*((i%n+.5-n/2)*cell)+y*((i/n+.5-n/2)*cell)); }; for (int i=0;i<n*n;i+=8) { for (int k=0;k<8;++k) d[std::size_t(k)]=way(std::min(i+k,n*n-1)); land_.heights(d,step,g); for (int k=0;k<8 && i+k<n*n;++k) to[i+k]=float(g[std::size_t(k)]); }
                std::vector<float> wet(std::size_t((n+3)/4*((n+3)/4))); for (int j=0;j<(n+3)/4;++j) for (int i=0;i<(n+3)/4;++i) wet[std::size_t(j*((n+3)/4)+i)]=float(land_.water(way(std::min(j*4+2,n-1)*n+std::min(i*4+2,n-1)),step)); for (int i=0;i<n*n;++i) { const float w=wet[std::size_t(i/n/4*((n+3)/4)+i%n/4)]; if (people.under ? to[i]>w-1 : !(to[i]>w+.5f)) to[i]=NAN; } },&laid,up.y<0); if (laid) { abode::trails(o.homes,*laid,std::clamp(h.folk.heightM/1.75,.6,2.)); abode::strolls(o.homes,*laid,o.plan,year); strolled=!o.plan.plots.empty() && !o.plan.roads.empty(); } }
        const bool came=model && found->loose && abode::settle(o.plan,o.homes,year);      // they live in what stands
        const bool city=model && found->place.people>0; if (city) settled(*found,o); else if (model && found->place.known()) { o.homes.up=planet::direction(found->place.lat,found->place.lon); o.plan.dir={o.homes.up.x,o.homes.up.y,o.homes.up.z}; }      // where in the land about the town its houses came to stand
        o.build.face=abode::facing(j,h.folk,int(h.ways.craft),l,o.build,int(o.era),planet::normalize(o.homes.up),o.homes.whole>0);      // where it stands now: a city that was found lies elsewhere than where it was thrown
        if (o.folk.hive) { o.works.clear(); o.digs.clear(); } else if (!o.homes.works.empty()) { o.works=openings(land_,o.homes,year); if (city) std::erase_if(o.works,[](const planet::Work& w) { return w.deep<=0; }); } else if (!o.homes.whole) {      // the ground asks every work at every point: of a city only what is dug      // pits and courts of the plan belong to its houses
          auto s=sunken(land_,h,people.land,year,o.plan,o.homes,numbers_,o.dayHours); auto d=diggings(land_,h,people.land,life,year,o.plan,numbers_,s.share); trail(d,o.plan,o.homes,year,h.folk.heightM); o.works=std::move(d.works); o.works.insert(o.works.end(),s.works.begin(),s.works.end()); o.house=s.cost; o.digs=std::move(d.all);
          const auto w=openings(land_,o.homes,year); o.works.insert(o.works.end(),w.begin(),w.end());
          planet::Work look; for (int i=0;i<3;++i) { const auto at=std::size_t(i); look.soil[i]=float(l.soil[at]); look.under[i]=float(std::min(1.35*l.soil[at]+.25*l.rock[at],.6)); look.rock[i]=float(std::clamp(l.leaf[at],0.,1.)); } const auto led=waterings(land_,h,people.land,life,year,o.plan,numbers_,o.digs); for (auto& q:o.homes.plots) if (q.kind==abode::Kind::Field) { q.wealth=.7; for (std::size_t i=0;i<led.plots.size() && i<led.plan.share.size();++i) if (o.plan.plots[std::size_t(led.plots[i])].id==q.id) q.wealth=std::max(led.plan.share[i],0.); } const auto runs=leads(led,o.plan,land_,look); o.works.insert(o.works.end(),runs.begin(),runs.end()); }
        bodies(in,o); o.worn.clear(); if (o.homes.radius<1200 && (came || strolled || o.homes.works.empty()) && !o.homes.whole) {      // where their day goes by a plan of other houses there is no trace of it
            Dwellers d; d.dig(o.pit()); d.set(o.plan,o.era,o.folk,Customs::of(o.folk,o.ways,o.dayHours,o.locked),year); o.worn=d.worn(o.homes.radius*Township::kRound,Township::kWorn,6,Dwellers::heals(mean,people.land.rainMm)); }
        { const auto kinds=made::kinds(in); const int one=o.kinds[std::size_t(Township::Man)]; o.sod=sod(o,h,people.land,numbers_,in.starK,one>=0 && std::size_t(one)<kinds.size() ? &kinds[std::size_t(one)].genome : nullptr); } return true;
    }
    /// What grows the forms of its masses, for any worker: one a mass, empty where the scene finds it at once. Its cells go with it, the town keeps their size.
    static std::vector<std::vector<std::uint8_t>> sow(Township& o, bool lean) {
        // A telephone holds fewer and fewer of the houses of the districts, the farther from the middle: whole round it, and never a line where they get few.
        static constexpr double kWhole=900;      // GIVEN(town.phone): metres round the middle within which a telephone keeps every house of the districts
        if (lean) std::erase_if(o.homes.plots,[](const abode::Plot& p) { return p.id>>63 && abode::chance(p.id,77)*std::hypot(p.x,p.y)>kWhole; });
        auto& t=o.homes; std::vector<std::vector<std::uint8_t>> all(t.masses.size()); t.away.assign(t.masses.size(),0); t.rims.clear(); for (std::size_t i=0;i<t.masses.size();++i) t.rims.push_back(abode::rim(t,i)); t.hangs.clear(); for (std::size_t i=0;i<t.masses.size();++i) t.hangs.push_back(abode::hung(t.masses[i],i<t.raised.size() ? &t.raised[i] : nullptr)); for (std::size_t i=0;i<t.masses.size();++i) { auto& m=t.masses[i]; const bool raised=i<t.raised.size() && !t.raised[i].none(); if (!m.good() || (!raised && std::none_of(m.cells.begin(),m.cells.end(),[](const auto& c) { return c.stuff!=mass::kNothing; }))) continue;
            t.away[i]=opening(m).deep>0 ? 2 : 1; abode::Seedling s; s.mass=std::move(m); if (raised) s.raised=std::move(t.raised[i]); s.land=o.land; s.folk=o.build; s.material=t.material; s.era=t.era; s.own=int(i); s.lean=lean; all[i]=s.packed(); m=std::move(s.mass); m.cells=std::vector<mass::Cell>(); m.pieces.clear(); if (raised) t.raised[i]={}; } return all;
    }
private:
    /// A city where the model has put it, with nothing of the town the history has there. Its people live by its own doors and paths (CityStreets.h).
    void settled(const abode::Found& f, Township& o) const {
        auto& t=o.homes; t.up=planet::direction(f.place.lat,f.place.lon); t.population=f.place.people; t.id^=0x43495459ull; t.version^=std::uint64_t(f.works.size())*0x9e3779b97f4a7c15ull; t.plots.clear(); t.districts.clear(); t.whole=0; double far=0; for (const auto& w:t.works) far=std::max(far,std::hypot(w.x,w.y)+12); for (const auto& w:t.ways) for (const auto& p:w.line) far=std::max(far,std::hypot(p[0],p[1])+8); t.radius=far;
        auto& p=o.plan; p.dir={t.up.x,t.up.y,t.up.z}; p.id^=0x43495459u; p.population=f.place.people; p.radius=far; ++p.version; p.nodes.clear(); p.plots.clear(); p.roads.clear(); p.walls.clear(); p.districts.clear();
        const double R=land_.radius(); const planet::Vec up=t.up, x=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? planet::Vec{0,1,0} : planet::Vec{1,0,0},up)), y=planet::cross(up,x); urban::streets(t,p,o.year,[&](double e, double n) { const double h=land_.height(planet::normalize(up*R+x*e+y*n),2); return !(h<.2); },std::clamp(o.folk.heightM/1.72,.6,1.7));
    }
    /// The city of a hive is one body (AbodeHive.h): instead of houses on plots it has a reach, by the age of the people and by how many live there. The plan keeps its number, place and people.
    static void hived(Township& o) {
        static constexpr double by[nation::kEras]{420,520,760,1150,1650,2200,2700,3000,3400,4200}; auto& t=o.homes; t.whole=by[int(o.era)]*std::clamp(std::pow(std::max(t.population,1.)/1e6,.18),.45,1.); t.radius=t.whole+260; t.power=0; for (auto* v:{&o.plan.plots}) v->clear(); o.plan.nodes.clear(); o.plan.roads.clear(); o.plan.walls.clear(); o.plan.districts.clear(); t.plots.clear(); t.ways.clear(); t.walls.clear(); t.districts.clear(); t.masses.clear(); t.raised={}; t.trunks.clear(); t.hangs.clear(); t.away={}; t.works.clear();
    }
    planet::Json numbers_; const planet::Surface& land_; Peopled people; mutable abode::Tastes tastes_;
    /// Which of the bestiary are its people, and which beast they keep: one that grazes, on four legs, about half again as heavy as one of them.
    static void bodies(const made::B::Input& in, Township& o) {
        const auto all=made::kinds(in); double best=1e9; const double want=std::log(std::clamp(o.folk.massKg*1.6,40.,220.)); namespace P=aiverse::genesis::creature; int castes=0;
        for (int i=0;i<int(all.size());++i) { const auto& s=all[std::size_t(i)]; const auto& g=s.genome; if (g.guise>=10 && g.guise<14) { static constexpr int as[]{Township::Man,Township::Woman,Township::Elder,Township::Child}; const auto k=std::size_t(o.folk.oneMother && g.guise==10 ? std::min(castes++,2) : as[g.guise-10]); /* a house with one mother: those who dig, those who guard, those who nurse, as Bestiary.h tells them */ o.kinds[k]=i; o.speeds[k]=g.speed; if (k==std::size_t(Township::Man)) o.manner=g.manner; if (g.wings>0 && k==std::size_t(Township::Man)) o.wings=aloft::speed(s.massKg,g.trunk,g.wings,g.gravity,in.airKg); continue; }
            if (s.hunts || s.top>0 || g.guise || (s.way!=made::B::Way::herd && s.way!=made::B::Way::small) || g.legs!=2 || g.plan==P::Plan::radial) continue; const double off=std::fabs(std::log(std::max(s.massKg,1.))-want); if (off<best) { best=off; o.kinds[Township::Tame]=i; o.speeds[Township::Tame]=g.speed; } }
        o.castes=castes>2;
    }
};

} // namespace genesis::world

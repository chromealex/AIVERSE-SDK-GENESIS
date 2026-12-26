#pragma once
// A settlement whole, from the numbers of a planet on its ground: for the worker, which hands Township::packed() to the scene. No renderer.
//   Townships all(surface, numbers, moons);  Township t; if (all.of(index, year, t)) ...      the first of them takes seconds: the whole history of the people
#include "AbodeFabric.h"
#include "AbodeNation.h"
#include "AbodeTaste.h"
#include "NationLand.h"
#include "Diggings.h"
#include "Dwellers.h"
#include "Found.h"
#include "Openings.h"
#include "Waterings.h"
#include "Township.h"

namespace genesis::world {

class Townships {
public:
    Townships(const planet::Surface& s, const std::string& numbers, int moons=0) : text(numbers), numbers_(text), land_(planet::Delve::untouched(s)), people(peopled(land_,text,moons)) {}
    const std::string text;
    bool any() const { return people.history.any; }
    /// index: which of the towns that live in that year, the most peopled first.
    bool of(int index, double year, Township& o, int way=-1, const abode::Found* found=nullptr) const {      // way: abode::Manner of another people, to see what theirs would be built of here; found: houses they came to by themselves, in the years these stand
        if (!any()) return false; const auto& h=people.history; const auto now=nation::at(h,year); std::vector<const nation::Town*> by; for (const auto& t:now.towns) if (t.body==0 && t.population>0) by.push_back(&t);
        std::stable_sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->population>b->population; }); if (index<0 || std::size_t(index)>=by.size()) return false;
        std::size_t life=h.lives.size(); for (std::size_t i=0;i<h.lives.size();++i) if (h.lives[i].id==by[std::size_t(index)]->id) life=i;
        if (life>=h.lives.size() || !nation::plan(h,people.land,life,year,o.plan) || !abode::town(h,people.land,life,year,o.homes)) return false;
        const auto& j=numbers_; o.era=h.era(year); o.ways=h.ways; o.folk=h.folk; o.folk.forebear.clear(); o.year=year; o.locked=j.yes("locked"); o.build=abode::folk(h,o.plan.stock); 
        // One city over all the land: AbodeWhole.h, AbodeCarpet.h build it as far as the eye goes. The plan of the old town is of no use in it, nobody walks by those streets any more.
        if (year>=h.since[std::size_t(nation::Era::Whole)]) { o.homes.whole=abode::kWhole; o.plan.plots.clear(); o.plan.roads.clear(); o.plan.walls.clear(); o.plan.districts.clear(); o.plan.nodes.resize(std::min<std::size_t>(o.plan.nodes.size(),1)); }
        made::B::Input in; made::read(j,in); o.dayHours=double(in.planet.dayHours);
        auto& l=o.land; const double mean=j.number("surfaceC",15); l.gravity=people.land.gravityG; l.warm=mean+8; l.cold=mean-10; l.rain=people.land.rainMm; l.wood=o.plan.stock.wood; l.clay=o.plan.stock.clay; l.stone=o.plan.stock.stone;
        for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); const auto at=std::size_t(i); l.soil[at]=j.number("ground.soil"+n,l.soil[at]); l.rock[at]=j.number("ground.rock"+n,l.rock[at]); l.leaf[at]=j.number("plants.ground.leafColor"+n,l.leaf[at]); }
        if (way>=0) o.build.way=way; l.place=abode::place(j,h,life,year); abode::hands(l,h); l.known=true; if (o.folk.hive) hived(o); else o.homes.dress=tastes_.of(j,h,people.land.radius,life,year,l,o.build); if (found && !o.folk.hive && found->at(year)) found->into(o.homes,year,std::clamp(h.folk.band,1,30));
        if (o.folk.hive) { o.works.clear(); o.digs.clear(); } else if (!o.homes.works.empty()) o.works=openings(land_,o.homes,year); else if (!o.homes.whole) {      // pits and courts of the plan belong to its houses
          auto s=sunken(land_,h,people.land,year,o.plan,o.homes,numbers_,o.dayHours); auto d=diggings(land_,h,people.land,life,year,o.plan,numbers_,s.share); trail(d,o.plan,o.homes,year,h.folk.heightM); o.works=std::move(d.works); o.works.insert(o.works.end(),s.works.begin(),s.works.end()); o.house=s.cost; o.digs=std::move(d.all);
          const auto w=openings(land_,o.homes,year); o.works.insert(o.works.end(),w.begin(),w.end());
          { planet::Work look; for (int i=0;i<3;++i) { const auto at=std::size_t(i); look.soil[i]=float(l.soil[at]); look.under[i]=float(std::min(1.35*l.soil[at]+.25*l.rock[at],.6)); look.rock[i]=float(std::clamp(l.leaf[at],0.,1.)); } const auto led=waterings(land_,h,people.land,life,year,o.plan,numbers_,o.digs); for (auto& q:o.homes.plots) if (q.kind==abode::Kind::Field) { q.wealth=.7; for (std::size_t i=0;i<led.plots.size() && i<led.plan.share.size();++i) if (o.plan.plots[std::size_t(led.plots[i])].id==q.id) q.wealth=std::max(led.plan.share[i],0.); } const auto w=leads(led,o.plan,land_,look); o.works.insert(o.works.end(),w.begin(),w.end()); } }
        bodies(in,o); o.worn.clear(); if (o.homes.radius<1200 && o.homes.works.empty() && !o.homes.whole) {      // their day still goes by the plan, not by the houses they came to: no trace of it where nothing stands
            Dwellers d; d.dig(o.pit()); d.set(o.plan,o.era,o.folk,Customs::of(o.folk,o.ways,o.dayHours,o.locked),year); o.worn=d.worn(o.homes.radius*Township::kRound,Township::kWorn); } return true;
    }
private:
    /// The city of a hive is one body (AbodeHive.h): instead of houses on plots it has a reach, by the age of the people and by how many live there. The plan keeps its number, place and people.
    static void hived(Township& o) {
        static constexpr double by[nation::kEras]{420,520,760,1150,1650,2200,2700,3000,3400,4200}; auto& t=o.homes; t.whole=by[int(o.era)]*std::clamp(std::pow(std::max(t.population,1.)/1e6,.18),.45,1.); t.radius=t.whole+260; t.power=0; for (auto* v:{&o.plan.plots}) v->clear(); o.plan.nodes.clear(); o.plan.roads.clear(); o.plan.walls.clear(); o.plan.districts.clear(); t.plots.clear(); t.ways.clear(); t.walls.clear(); t.districts.clear(); t.masses.clear(); t.raised={}; t.trunks.clear(); t.baked={}; t.works.clear();
    }
    planet::Json numbers_; const planet::Surface& land_; Peopled people; mutable abode::Tastes tastes_;
    /// Which of the bestiary are its people, and which beast they keep: one that grazes, on four legs, about half again as heavy as one of them.
    static void bodies(const made::B::Input& in, Township& o) {
        const auto all=made::kinds(in); double best=1e9; const double want=std::log(std::clamp(o.folk.massKg*1.6,40.,220.)); namespace P=aiverse::genesis::creature;
        for (int i=0;i<int(all.size());++i) { const auto& s=all[std::size_t(i)]; const auto& g=s.genome; if (g.guise>=10 && g.guise<14) { static constexpr int as[]{Township::Man,Township::Woman,Township::Elder,Township::Child}; const auto k=std::size_t(as[g.guise-10]); o.kinds[k]=i; o.speeds[k]=g.speed; if (g.wings>0 && k==std::size_t(Township::Man)) o.wings=aloft::speed(s.massKg,g.trunk,g.wings,g.gravity,in.airKg); continue; }
            if (s.hunts || s.top>0 || g.guise || (s.way!=made::B::Way::herd && s.way!=made::B::Way::small) || g.legs!=2 || g.plan==P::Plan::radial) continue; const double off=std::fabs(std::log(std::max(s.massKg,1.))-want); if (off<best) { best=off; o.kinds[Township::Tame]=i; o.speeds[Township::Tame]=g.speed; } }
    }
};

} // namespace genesis::world

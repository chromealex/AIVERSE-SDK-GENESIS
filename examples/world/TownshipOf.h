#pragma once
// A settlement whole, from the numbers of a planet on its ground: for the worker, which hands Township::packed() to the scene. No renderer.
//   Townships all(surface, numbers, moons);  Township t; if (all.of(index, year, t)) ...      the first of them takes seconds: the whole history of the people
#include "AbodeNation.h"
#include "NationLand.h"
#include "Township.h"

namespace genesis::world {

class Townships {
public:
    Townships(const planet::Surface& s, const std::string& numbers, int moons=0) : text(numbers), numbers_(text), people(peopled(s,text,moons)) {}
    const std::string text;
    bool any() const { return people.history.any; }
    /// index: which of the towns that live in that year, the most peopled first.
    bool of(int index, double year, Township& o) const {
        if (!any()) return false; const auto& h=people.history; const auto now=nation::at(h,year); std::vector<const nation::Town*> by; for (const auto& t:now.towns) if (t.body==0 && t.population>0) by.push_back(&t);
        std::stable_sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->population>b->population; }); if (index<0 || std::size_t(index)>=by.size()) return false;
        std::size_t life=h.lives.size(); for (std::size_t i=0;i<h.lives.size();++i) if (h.lives[i].id==by[std::size_t(index)]->id) life=i;
        if (life>=h.lives.size() || !nation::plan(h,people.land,life,year,o.plan) || !abode::town(h,people.land,life,year,o.homes)) return false;
        const auto& j=numbers_; o.era=h.era(year); o.ways=h.ways; o.folk=h.folk; o.folk.forebear.clear(); o.year=year; o.locked=j.yes("locked"); o.build=abode::folk(h,o.plan.stock);
        made::B::Input in; made::read(j,in); o.dayHours=double(in.planet.dayHours);
        auto& l=o.land; const double mean=j.number("surfaceC",15); l.gravity=people.land.gravityG; l.warm=mean+8; l.cold=mean-10; l.rain=people.land.rainMm; l.wood=o.plan.stock.wood; l.clay=o.plan.stock.clay; l.stone=o.plan.stock.stone;
        for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); const auto at=std::size_t(i); l.soil[at]=j.number("ground.soil"+n,l.soil[at]); l.rock[at]=j.number("ground.rock"+n,l.rock[at]); l.leaf[at]=j.number("plants.ground.leafColor"+n,l.leaf[at]); }
        if (o.folk.hive) hived(o); bodies(in,o); return true;
    }
private:
    /// The city of a hive is one body (AbodeHive.h): instead of houses on plots it has a reach, by the age of the people and by how many live there. The plan keeps its number, place and people.
    static void hived(Township& o) {
        static constexpr double by[nation::kEras]{420,520,760,1150,1650,2200,2700,3000,3400,4200}; auto& t=o.homes; t.whole=by[int(o.era)]*std::clamp(std::pow(std::max(t.population,1.)/1e6,.18),.45,1.); t.radius=t.whole+260; t.power=0; for (auto* v:{&o.plan.plots}) v->clear(); o.plan.nodes.clear(); o.plan.roads.clear(); o.plan.walls.clear(); o.plan.districts.clear(); t.plots.clear(); t.ways.clear(); t.walls.clear(); t.districts.clear();
    }
    planet::Json numbers_; Peopled people;
    /// Which of the bestiary are its people, and which beast they keep: one that grazes, on four legs, about half again as heavy as one of them.
    static void bodies(const made::B::Input& in, Township& o) {
        const auto all=made::kinds(in); double best=1e9; const double want=std::log(std::clamp(o.folk.massKg*1.6,40.,220.)); namespace P=aiverse::genesis::creature;
        for (int i=0;i<int(all.size());++i) { const auto& s=all[std::size_t(i)]; const auto& g=s.genome; if (g.guise>=10 && g.guise<14) { static constexpr int as[]{Township::Man,Township::Woman,Township::Elder,Township::Child}; const auto k=std::size_t(as[g.guise-10]); o.kinds[k]=i; o.speeds[k]=g.speed; continue; }
            if (s.hunts || s.top>0 || g.guise || (s.way!=made::B::Way::herd && s.way!=made::B::Way::small) || g.legs!=2 || g.plan==P::Plan::radial) continue; const double off=std::fabs(std::log(std::max(s.massKg,1.))-want); if (off<best) { best=off; o.kinds[Township::Tame]=i; o.speeds[Township::Tame]=g.speed; } }
    }
};

} // namespace genesis::world

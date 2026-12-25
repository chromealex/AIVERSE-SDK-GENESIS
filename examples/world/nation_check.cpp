// The history of a people (src/Nation.h) on a made-up planet, without a picture: the same planet tells the same story, towns stand on dry level ground,
// nobody lives in the way of anybody else, everyone has a bed, numbers of houses are never given twice, and the planet decides how far they get.
//   c++ -std=c++20 -O2 -Isrc examples/world/nation_check.cpp -o nation_check && ./nation_check
#include "Nation.h"
#include <cstdio>
#include <map>
#include <set>

using namespace aiverse::genesis; using nation::V; using nation::Era; using nation::Kind;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
nation::Land toy(std::uint64_t seed=7) {
    nation::Land l; l.seed=seed; l.sea=0; l.moons=1; l.high=[](V d, double) { return 260*std::sin(d.x*7+1)*std::cos(d.z*9)+30*std::sin(d.y*900)*std::cos(d.x*700); };
    l.water=[](V, double) { return 0.; }; l.cover=[](V d, double) { nation::Cover c; c.warm=30-45*d.y*d.y; c.grass=.5+.4*std::sin(d.x*50); c.trees=.4-.3*std::sin(d.x*50); c.rock=.15; return c; }; return l;
}
kindred::Traits folk() { kindred::Traits f; f.present=f.fire=f.settled=true; return f; }
}

int main() {
    const auto land=toy(); const auto h=nation::history(land,folk()), again=nation::history(land,folk()); check(h.any && h.sites.size()>20,"there are places to live");
    check(h.since==again.since && h.lives.size()==again.lives.size(),"the same planet tells the same story");
    for (int e=1;e<nation::kEras;++e) check(h.since[std::size_t(e)]>=h.since[std::size_t(e-1)],"eras come one after another");
    check(h.since[int(Era::Ships)]<nation::kNever,"a good planet gets as far as ships");
    { double before=0; for (double y:{h.from+1,h.since[1]+300,h.since[2]+300,h.since[3]+150}) { const auto n=nation::at(h,y); check(n.population>before,"more people in a later era"); before=n.population; } }
    std::set<std::uint32_t> met; std::map<std::uint32_t,std::pair<int,double>> known; int plans=0;
    for (std::size_t i=0;i<3 && i<h.lives.size();++i) for (double y=h.lives[i].founded+3;y<std::min(h.lives[i].founded+9000,h.to);y+=y<h.since[1] ? 397 : 211) {
        nation::Town t, u; if (!nation::plan(h,land,i,y,t)) continue; ++plans; nation::plan(again,land,i,y,u); check(t.version==u.version && t.plots.size()==u.plots.size(),"the same plan twice");
        const std::string at="town "+std::to_string(i)+", year "+std::to_string(int(y)); int sleep=0; for (const auto& d:t.districts) sleep+=d.population; std::set<std::uint32_t> ids;
        for (const auto& p:t.plots) { check(ids.insert(p.id).second && !(p.id>>31),at+": two plots with one number"); check(p.built<=y,at+": built before its time"); sleep+=p.sleepers; const auto it=known.find(p.id); if (it==known.end()) known[p.id]={int(p.kind),p.built}; else check(it->second.first==int(p.kind) && it->second.second==p.built,at+": a number came back for another house");
            const V d=nation::over(t.dir,land.radius,p.x,p.z); if (p.kind!=Kind::Dock) check(land.high(d,4)>land.water(d,4),at+": a "+nation::kKindNames[std::size_t(p.kind)]+" in the water"); check(p.node>=0 && p.node<int(t.nodes.size()),at+": no way to the door"); }
        if (y<h.lives[i].ended) check(sleep==t.population,at+": "+std::to_string(sleep)+" beds taken by "+std::to_string(t.population));
        for (std::size_t a=0;a<t.plots.size();++a) for (std::size_t b=a+1;b<t.plots.size();++b) { const auto &p=t.plots[a], &q=t.plots[b]; if (p.kind==Kind::Field || q.kind==Kind::Field || p.kind==Kind::Dock || q.kind==Kind::Dock) continue; const double far=std::hypot(p.x-q.x,p.z-q.z), room=(std::min(p.width,p.depth)+std::min(q.width,q.depth))/2; check(far>room*.95,at+": "+nation::kKindNames[std::size_t(p.kind)]+" stands in "+nation::kKindNames[std::size_t(q.kind)]); }
        std::set<int> open{0}; for (const auto& r:t.roads) { check(open.count(r.from)==1,at+": a road that hangs on nothing"); open.insert(r.to); }
    }
    check(plans>40,"plans to look at");
    // The road between two towns keeps out of the water where it can, and the pad is dry.
    { auto n=nation::at(h,h.since[3]+200); check(!n.links.empty(),"towns are linked"); int wet=0, straight=0, points=0; for (std::size_t i=0;i<n.links.size();++i) { auto& k=n.links[i]; const V a=k.path.front(), b=k.path.back(); nation::route(land,k,2000); check(nation::length(k.path.front()-a)<1e-9 && nation::length(k.path.back()-b)<1e-9,"a road ends at its towns"); for (std::size_t j=0;j<k.path.size();++j) { ++points; wet+=k.wet[j]; const double t=double(j)/double(k.path.size()-1); const V m=nation::unit(a*(1-t)+b*t); straight+=land.high(m,40)<0; } } check(wet<=straight,"a road through more water than the straight line"); std::printf("roads: %d of %d points over water, %d on the straight line\n",wet,points,straight);
      const auto s=nation::at(h,h.since[int(Era::Leap)]+20).space; check(s.newWay>s.firstLaunch,"who builds as on Earth burns fuel first, the river of iron comes with the ships"); { auto l=toy(); l.gravityG=.6; const auto g=nation::history(l,folk()); const auto o=nation::at(g,g.since[int(Era::Leap)]+20).space; check(o.newWay==o.firstLaunch && std::fabs(o.pad.y)<std::sin(5.2*3.14159265/180),"a river of iron stands by the equator from the first"); } check(s.padTown>0 && nation::length(s.pad)>.99 && land.high(s.pad,8)>0,"the pad stands on dry land"); }
    // What stops them.
    { auto f=folk(); f.fire=false; const auto q=nation::history(land,f,14000); check(q.ways.craft!=nation::Craft::Cast && q.since[int(Era::Driven)]<nation::kNever,"a people without fire reaches a city by its own way"); }
    { auto l=toy(); l.rocket=3; const auto q=nation::history(l,folk()); check(q.stalled==nation::Stall::Heavy && q.since[int(Era::Woven)]<nation::kNever,"no rocket from a planet that is too heavy"); }
    { auto l=toy(); l.moons=0; const auto q=nation::history(l,folk()); check(q.since[int(Era::Landed)]==nation::kNever && q.since[int(Era::Ships)]<nation::kNever,"without a moon they go to the neighbours"); }
    { auto l=toy(); l.cover=[](V, double) { nation::Cover c; c.rock=1; return c; }; const auto q=nation::history(l,folk()); check(q.stalled==nation::Stall::Barren,"nothing to eat on bare rock"); }
    // Every way lays out its own town, on the same rules: in the dry, out of each other's way, with a bed for everybody.
    { using nation::Craft; struct Case { const char* name; Craft craft; nation::Land land; kindred::Traits folk; }; std::vector<Case> all; const auto add=[&](const char* n, Craft c, auto change) { Case q{n,c,toy(),folk()}; change(q.land,q.folk); all.push_back(std::move(q)); };
      const auto weather=[](nation::Land& l, double warm, double ice, double rock) { l.cover=[=](V d, double) { nation::Cover c; c.warm=warm-8*d.y*d.y; c.grass=.45; c.trees=.2; c.ice=ice; c.rock=rock; return c; }; };
      add("built",Craft::Built,[&](auto&, auto&) {});
      add("cast",Craft::Cast,[&](auto& l, auto&) { l.gravityG=.6; }); add("grown",Craft::Grown,[&](auto&, auto& f) { f.fire=false; }); add("spun",Craft::Spun,[&](auto& l, auto&) { l.gravityG=.3; }); add("frozen",Craft::Frozen,[&](auto& l, auto&) { weather(l,4,.58,0); }); add("carved",Craft::Carved,[&](auto& l, auto&) { weather(l,43,0,.5); }); add("reef",Craft::Reef,[&](auto& l, auto&) { l.high=[](V d, double) { return 90*std::sin(d.x*2600+1)*std::cos(d.z*2300)+5*std::sin(d.y*3100); }; });
      std::set<std::string> steps; for (const auto& c:all) { const auto q=nation::history(c.land,c.folk,13000); const std::string n=c.name; std::printf("%s: %s, driven %.0f, ships %.0f\n",c.name,nation::kCraftNames[std::size_t(q.ways.craft)],q.since[int(Era::Driven)],q.since[int(Era::Ships)]); check(q.ways.craft==c.craft,n+": another way than the planet asks for"); if (!q.any || q.since[int(Era::Driven)]>=nation::kNever) { check(false,n+": no city"); continue; } steps.insert(nation::kSteps[std::size_t(q.ways.craft)][2].en);
          nation::Town t; const double y=q.since[int(Era::Driven)]+400; int homes=0, sleep=0, deep=0; check(nation::plan(q,c.land,0,y,t),n+": no plan"); for (const auto& d:t.districts) { sleep+=d.population; deep+=d.below; } for (const auto& p:t.plots) { homes+=p.kind==Kind::Home; sleep+=p.sleepers; deep+=p.below; const V d=nation::over(t.dir,c.land.radius,p.x,p.z); if (p.kind!=Kind::Dock) check(c.land.high(d,4)>c.land.water(d,4),n+": a plot in the water"); check(!p.round || p.width==p.depth,n+": round, but not as wide as deep"); }
          check(homes>25,n+": only "+std::to_string(homes)+" homes"); check(sleep==t.population,n+": beds"); check((deep>0)==(c.craft==Craft::Carved),n+": only the carvers live below"); check(t.material==nation::detail::kStuff[int(c.craft)],n+": built of another stuff"); } check(steps.size()==all.size(),"every way has steps of its own"); }
    // The last digits of the heights, which differ between machines, change nothing; some centimetres hardly anything; and on another ground the towns stay dry.
    { const auto shaken=[&](double by) { auto l=toy(); l.high=[f=l.high,by](V d, double s) { return f(d,s)+by*std::sin(d.x*3.1e6+d.y*7.7e6+d.z*5.3e6); }; return l; }; const auto same=[&](const nation::History& q, double within) { int n=0; for (const auto& a:h.lives) for (const auto& b:q.lives) if (std::fabs(a.founded-b.founded)<=(within>0 ? 100 : 0) && nation::length(h.sites[std::size_t(a.site)].dir-q.sites[std::size_t(b.site)].dir)*land.radius<=within) { ++n; break; } return double(n)/double(h.lives.size()); };
      const auto a=nation::history(shaken(1e-9),folk()), b=nation::history(shaken(.02),folk()); check(a.since==h.since && a.lives.size()==h.lives.size() && same(a,0)==1,"the last digits choose other towns"); std::printf("two centimetres: %.0f %% of the towns the same\n",100*same(b,3000)); check(same(b,3000)>.8,"centimetres choose other towns");
      auto other=toy(); other.high=[f=other.high](V d, double s) { return f(d,s)-35+25*std::sin(d.x*4000)*std::cos(d.z*3700); }; auto q=h; nation::seat(q,other); int moved=0, wet=0; for (const auto& l:q.lives) { const V d=q.sites[std::size_t(l.site)].dir; moved+=nation::length(d-h.sites[std::size_t(l.site)].dir)>0; wet+=other.high(d,8)<1; check(nation::length(d-h.sites[std::size_t(l.site)].dir)*land.radius<30000,"a town moved far"); } std::printf("on other ground %d towns moved, %d wet\n",moved,wet); check(wet==0 && q.since==h.since,"a town in the water of another map"); auto r=h; nation::seat(r,land); int left=0; for (std::size_t i=0;i<h.sites.size();++i) left+=nation::length(r.sites[i].dir-h.sites[i].dir)>0; check(left<=2,"on their own ground they stay: "+std::to_string(left)+" moved"); }
    // One city over all the land: it spreads from the towns, its parts make up the whole, and heat ends it.
    { const auto q=nation::history(land,folk(),9500); const double from=q.since[int(Era::Whole)]; check(from<nation::kNever && nation::whole(q,from-1).population==0,"a good planet becomes one city"); double before=0; for (double y:{from+100,from+500,from+1200}) { if (y>=q.to) continue; const auto w=nation::whole(q,y); check(w.population>before && w.population<=w.most && w.built<=.92 && nation::at(q,y).mark.warmK<6,"it grows and stays within its heat"); before=w.population;
          double people=0, built=0; int dry=0; const int n=y-from<200 ? 600000 : 40000; const double each=4*3.14159265358979*land.radius*land.radius*1e-6/n; for (int i=0;i<n;++i) { const double v=1-(2*i+1.)/n, r=std::sqrt(1-v*v), a=i*2.399963229728653; const V d{r*std::cos(a),v,r*std::sin(a)}; const auto o=nation::dense(q,land,w,d); people+=o.built*o.perKm2*each; if (land.high(d,6500)>0) { ++dry; built+=o.built; } }
          std::printf("one city, year %+.0f: %.3g people, sum of places %.3g, built %.2f, sum of places %.2f\n",y-from,w.population,people,w.built,built/dry); check(std::fabs(built/dry-w.built)<.06,"places add up to what is built"); check(std::fabs(people/w.population-1)<.25,"places add up to all people"); } }
    { const double y=h.remakes; check(y>=h.since[int(Era::Ships)] && y<nation::kNever,"ships first, other worlds later"); const auto a=nation::at(h,y-1).remaking, b=nation::at(h,y+300).remaking; check(a.spareW==0 && b.spareW>1e10 && b.spareW<b.allW,"work to spare for another world"); check(b.leastO2Pa<b.bestO2Pa && b.bestO2Pa<b.mostO2Pa && b.coldC<b.bestC && b.bestC<b.hotC,"what the body asks for"); const auto& m=h.marks; check(m.front().woods>.95 && m.back().kinds<m.front().kinds && m.back().cleared>.5,"a planet shows the marks of its people"); double was=0; for (double t=h.from;t<h.to;t+=50) { const double w=nation::watts(h,t); check(w>=was*.999,"energy a head falls"); was=w; } }
    { auto f=folk(); f.warmC=31; const auto q=nation::history(land,f,9500); check(q.stalled==nation::Stall::Hot && q.since[int(Era::Ships)]<nation::kNever,"a hot planet cannot shed the heat of such a city"); }
    { kindred::Traits f; const auto q=nation::history(land,f); check(!q.any && nation::at(q,0).towns.empty(),"nobody, no towns"); }
    std::printf("%zu places, %zu towns, %d plans, eras",h.sites.size(),h.lives.size(),plans); for (double y:h.since) std::printf(" %.0f",y); std::printf("\n%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}

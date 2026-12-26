// The settlement a worker hands to the scene (TownshipOf.h, Township.h): whole, of the most peopled town of a planet, and the same after its way as bytes.
//   genesis_township_check systems.json PLANET YEAR [WHO [hive]]      WHO: the people that visitor meets there (src/Own.h); hive: it has to be one house with one mother, that came out of the reckoning
#include "TownshipOf.h"
#include "../planet/Imagine.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <fstream>
#include <iterator>
#include <string>
namespace gw=genesis::world; namespace gp=genesis::planet;
static int bad=0; static void sure(bool is, const char* what) { if (!is) { std::printf("NOT: %s\n",what); ++bad; } }
int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"genesis_township_check systems.json PLANET YEAR\n"); return 2; }
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; std::string body; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const auto one=object(told.find('{',at)); if (gp::Json(one).word("name")==argv[2]) { body=one; break; } } if (body.empty()) { std::fprintf(stderr,"no such planet\n"); return 2; }
    if (argc>4) body.insert(1,std::string("\"who\":\"")+argv[4]+"\",\"upright\":true,\"strange\":true,\"lives\":true,");
    const auto o=gp::imagine(body,1024); const auto surface=gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); if (!surface) return 2;
    const auto clock=[t=std::chrono::steady_clock::now()] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count(); };
    const gw::Townships all(*surface,body); sure(all.any(),"somebody lives there"); const double lived=clock(); gw::Township t; const double year=std::atof(argv[3]); sure(all.of(0,year,t),"there is a town in that year"); const double laid=clock();
    sure(t.plan.population>0 && (t.folk.hive ? t.homes.whole>300 && t.homes.plots.empty() : !t.plan.plots.empty() && !t.homes.plots.empty()),"the town has houses, or is one body"); sure(std::fabs(t.homes.up.x-t.plan.dir.x)+std::fabs(t.homes.up.y-t.plan.dir.y)<1e-12,"houses and plan lie at one place");
    if (t.folk.hive) { std::printf("its hall: %.0f m half across, the city %.0f\n",t.homes.hall,t.homes.whole); sure(t.homes.hall>5 && t.homes.hall<t.homes.whole/2,"the hall is a part of the city"); } sure(t.folk.hive==(argc>5),"it is a hive where one is looked for, and nowhere else");
    for (int k=0;k<gw::Township::kWho;++k) sure(t.kinds[std::size_t(k)]>=0 || (argc>4 && k!=gw::Township::Man && k!=gw::Township::Tame),"every body is in the bestiary");      // the old of a visitor's people look like the grown, and the young may live elsewhere (Lives.h)
    if (t.homes.dense<=0) t.homes.dense=1234;      /* told to the scene as well: which city stands there */ const auto bytes=t.packed(); gw::Township u; sure(u.unpack(bytes.data(),bytes.size()),"it unpacks"); sure(u.packed()==bytes,"and is the same"); sure(u.plan.plots.size()==t.plan.plots.size() && u.homes.ways.size()==t.homes.ways.size() && u.homes.whole==t.homes.whole && u.homes.dense==t.homes.dense && u.folk.hive==t.folk.hive && u.folk.heightM==t.folk.heightM,"houses, ways and people came over");
    for (std::size_t cut=0;cut<bytes.size();cut+=bytes.size()/97+1) { gw::Township w; sure(!w.unpack(bytes.data(),cut),"a piece of it is refused"); }
    // What was dug: the soil goes into walls or on the heap, and those who dig go down the ramp and up it again, never over the benches.
    { double heaped=0, dug=0; for (const auto& d:t.digs) { sure(d.set<=d.dug && d.heaped>=d.dug-d.set && d.heaped<=1.7*(d.dug-d.set),"what was dug is in walls or on the heap"); auto pit=t.works[std::size_t(d.pit)], heap=t.works[std::size_t(d.heap)]; pit.old=heap.old=0; dug+=std::fabs(gp::Delve::volume(pit)-d.dug)/d.dug; heaped+=std::fabs(gp::Delve::volume(heap)-d.heaped)/d.heaped; for (const auto& q:t.plan.plots) sure(std::hypot(q.x-d.x,q.z-d.z)>d.rim && std::hypot(q.x-d.heapX,q.z-d.heapZ)>heap.across,"no plot in a pit or under a heap"); }
      sure(dug<.02 && heaped<.03,"the holes and the heaps are as large as told"); const auto pit=t.pit(); sure(t.digs.empty() || pit.crew>0,"somebody works in the pit");
      if (pit.crew>0) { const auto& d=t.digs.back(); const auto& w=t.works[std::size_t(d.pit)]; const double q=std::sin(w.heading), c=std::cos(w.heading); const auto low=[&](double x, double z) { x-=d.x; z-=d.z; return gp::Delve::shape(w,q*x+c*z,q*z-c*x,0); }; gw::Dwellers life; life.dig(pit); life.set(t.plan,t.era,t.folk,gw::Customs::of(t.folk,t.ways,t.dayHours,t.locked),t.year); gw::Dwellers::Sky sky; sky.warm=(t.folk.coldC+t.folk.hotC)/2; int crew=0, below=0, dig=0, rounds=0; double worst=0; std::vector<std::array<double,3>> was(life.all().size(),{1e9,0,0});
        for (const double from:{9.,17.,1.,21.}) { if (dig>0) break; was.assign(life.all().size(),{1e9,0,0}); rounds=crew=0;      // some live in the dark, and where the star never sets they work by turns
        for (int i=0;i<36000;++i) { sky.hour=from+i*.1/3600; life.step({d.x,d.z},.1,sky); if (i%10) continue; ++rounds; for (std::size_t k=0;k<life.all().size();++k) { const auto& o=life.all()[k]; if (o.trade!=gw::Trade::Digger) continue; if (!i) ++crew; const double y=low(o.x,o.z), far=std::hypot(o.x-was[k][0],o.z-was[k][2]); if (far>.4 && far<6) worst=std::max(worst,std::fabs(y-was[k][1])/far); if (y<-.8*w.deep) { ++below; dig+=o.act==gw::Deed::Dig; } was[k]={o.x,y,o.z}; } } }
        std::printf("pit %.1f m deep, crew %d of %d; %.1f of them below, %.1f at the wall with a spade; steepest step %.2f\n",w.deep,crew,pit.crew,double(below)/rounds,double(dig)/rounds,worst); sure(crew>0 && below>0 && dig>0,"they dig in the pit"); sure(worst<1.1,"nobody climbs over the benches"); } }
    // Whoever is counted there: each with a number of their own, and no more of them and of their errands than a page can hold, however many live in the town.
    gw::Dwellers d; d.set(u.plan,u.era,u.folk,gw::Customs::of(u.folk,u.ways,u.dayHours,u.locked),year); std::set<std::uint32_t> ids; for (const auto& q:d.all()) ids.insert(q.id); sure((u.folk.hive || !d.all().empty()) && ids.size()==d.all().size(),"everybody has a number of their own");
    const gw::Dwellers::Free anywhere=[](double, double) { return true; }; const double before=clock(); for (int hour=0;hour<24;hour+=4) for (int i=0;i<20;++i) { gw::Dwellers::Sky sky; sky.hour=hour; d.step({},.05,sky,{},anywhere); } const double each=(clock()-before)*1000/120;
    std::size_t steps=0; for (const auto& q:d.all()) steps+=q.todo.capacity(); const double mb=(double(steps)*sizeof(gw::Dwellers::Step)+double(d.all().size())*sizeof(gw::Dwellers::One))/1e6; std::printf("%zu counted, their errands %.1f MB, a step %.2f ms\n",d.all().size(),mb,each); sure(mb<64,"their errands fit into the memory of a page");
    std::printf("%s in %.0f: %d people, %zu plots, %zu roads, %.4f %.4f, %zu bytes; bodies %d %d %d %d, beast %d; %.1f s of history, %.2f s for the town\n%s\n",argv[2],year,t.plan.population,t.plan.plots.size(),t.plan.roads.size(),gp::latitude(t.homes.up),gp::longitude(t.homes.up),bytes.size(),t.kinds[0],t.kinds[1],t.kinds[2],t.kinds[3],t.kinds[4],lived,laid-lived,bad ? "FAILED" : "ok"); return bad!=0;
}

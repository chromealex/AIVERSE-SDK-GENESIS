// The settlement a worker hands to the scene (TownshipOf.h, Township.h): whole, of the most peopled town of a planet, and the same after its way as bytes.
//   genesis_township_check systems.json PLANET YEAR
#include "TownshipOf.h"
#include "../planet/Imagine.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
namespace gw=genesis::world; namespace gp=genesis::planet;
static int bad=0; static void sure(bool is, const char* what) { if (!is) { std::printf("NOT: %s\n",what); ++bad; } }
int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"genesis_township_check systems.json PLANET YEAR\n"); return 2; }
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; std::string body; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const auto one=object(told.find('{',at)); if (gp::Json(one).word("name")==argv[2]) { body=one; break; } } if (body.empty()) { std::fprintf(stderr,"no such planet\n"); return 2; }
    const auto o=gp::imagine(body,1024); const auto surface=gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); if (!surface) return 2;
    const auto clock=[t=std::chrono::steady_clock::now()] { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count(); };
    const gw::Townships all(*surface,body); sure(all.any(),"somebody lives there"); const double lived=clock(); gw::Township t; const double year=std::atof(argv[3]); sure(all.of(0,year,t),"there is a town in that year"); const double laid=clock();
    sure(t.plan.population>0 && (t.folk.hive ? t.homes.whole>300 && t.homes.plots.empty() : !t.plan.plots.empty() && !t.homes.plots.empty()),"the town has houses, or is one body"); sure(std::fabs(t.homes.up.x-t.plan.dir.x)+std::fabs(t.homes.up.y-t.plan.dir.y)<1e-12,"houses and plan lie at one place");
    for (int k=0;k<gw::Township::kWho;++k) sure(t.kinds[std::size_t(k)]>=0,"every body is in the bestiary");
    const auto bytes=t.packed(); gw::Township u; sure(u.unpack(bytes.data(),bytes.size()),"it unpacks"); sure(u.packed()==bytes,"and is the same"); sure(u.plan.plots.size()==t.plan.plots.size() && u.homes.ways.size()==t.homes.ways.size() && u.homes.whole==t.homes.whole && u.folk.hive==t.folk.hive && u.folk.heightM==t.folk.heightM,"houses, ways and people came over");
    for (std::size_t cut=0;cut<bytes.size();cut+=bytes.size()/97+1) { gw::Township w; sure(!w.unpack(bytes.data(),cut),"a piece of it is refused"); }
    std::printf("%s in %.0f: %d people, %zu plots, %zu roads, %.4f %.4f, %zu bytes; bodies %d %d %d %d, beast %d; %.1f s of history, %.2f s for the town\n%s\n",argv[2],year,t.plan.population,t.plan.plots.size(),t.plan.roads.size(),gp::latitude(t.homes.up),gp::longitude(t.homes.up),bytes.size(),t.kinds[0],t.kinds[1],t.kinds[2],t.kinds[3],t.kinds[4],lived,laid-lived,bad ? "FAILED" : "ok"); return bad!=0;
}

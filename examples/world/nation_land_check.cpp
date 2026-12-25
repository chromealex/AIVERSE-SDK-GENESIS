// The history of a people is the same on every device: a telephone draws a map half as wide as a computer, but its towns are the same towns, on dry ground
// of the map that is drawn. On a planet of the site with much shore, with its seed as the browser hands it over.
//   nation_land_check examples/site/alien/systems.json
#include "NationLand.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <thread>

using namespace genesis; namespace nation=aiverse::genesis::nation;

int main(int argc, char** argv) {
    if (argc<2) return 2; std::ifstream f(argv[1]); const std::string all{std::istreambuf_iterator<char>(f),{}}; int bad=0; const auto check=[&](bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } };
    // The numbers of Aera: the object round its name, the seed rounded as JavaScript does.
    const auto at=all.find("\"name\":\"Aera\",\"seed\""); const auto from=at==std::string::npos ? at : all.rfind('{',at); if (from==std::string::npos) { std::printf("no Aera\n"); return 1; }
    std::string numbers; { int deep=0; bool text=false; for (std::size_t i=from;i<all.size();++i) { if (all[i]=='"') text=!text; if (!text) { deep+=all[i]=='{'; if (all[i]=='}' && !--deep) { numbers=all.substr(from,i-from+1); break; } } } }
    { const std::string exact="1753362629165261973", page="1753362629165262000"; if (const auto s=numbers.find(exact); s!=std::string::npos) numbers.replace(s,exact.size(),page); }
    const auto map=[&](int width) { const auto o=planet::imagine(numbers,width); return planet::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); };
    const auto phone=map(512); if (!phone) { std::printf("no ground\n"); return 1; } world::Peopled one, own; std::thread other([&] { own=world::peopled(numbers,1); }); one=world::peopled(*phone,numbers,1); other.join();
    const auto &a=own.history, &b=one.history; check(a.any && b.any,"nobody lives there"); check(a.since==b.since && a.lives.size()==b.lives.size(),"another history on a telephone"); if (bad) return 1;
    int moved=0, wet=0, same=0; double far=0; for (std::size_t i=0;i<a.lives.size();++i) { const auto x=a.sites[std::size_t(a.lives[i].site)].dir, y=b.sites[std::size_t(b.lives[i].site)].dir; const double m=nation::length(x-y)*one.land.radius; moved+=m>0; far=std::max(far,m); wet+=one.land.water(y,8)>one.land.high(y,8); same+=a.lives[i].people==b.lives[i].people && a.lives[i].founded==b.lives[i].founded; }
    check(same==int(a.lives.size()),"a town with other people"); check(wet==0,std::to_string(wet)+" towns in the water"); for (const auto& t:a.sites) { const auto c=own.land.cover(t.dir,2000); check(c.soil+c.grass+c.trees+c.rock+c.sand+c.ice>.5,"ground without a cover"); } check(moved*2<int(a.lives.size()) && far<90000,"towns moved far");
    { std::uint32_t big=0; for (const auto& t:nation::at(b,-10).towns) if (t.capital) big=t.id; nation::Town t; int plans=0; for (std::size_t i=0;i<b.lives.size();++i) if (b.lives[i].id==big) { ++plans; check(nation::plan(b,one.land,i,-10,t) && t.plots.size()>20,"no plan on the drawn ground"); } check(plans==1,"no capital"); }
    std::printf("%zu towns, %d moved, at most %.1f km\n%s\n",a.lives.size(),moved,far/1000,bad ? "FAILED" : "ok"); return bad!=0;
}

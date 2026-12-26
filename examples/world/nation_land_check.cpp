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
    // The numbers of Aera: the object round its name; its seed is text, which JavaScript reads without a change.
    const auto at=all.find("\"name\":\"Aera\",\"seed\""); const auto from=at==std::string::npos ? at : all.rfind('{',at); if (from==std::string::npos) { std::printf("no Aera\n"); return 1; }
    std::string numbers; { int deep=0; bool text=false; for (std::size_t i=from;i<all.size();++i) { if (all[i]=='"') text=!text; if (!text) { deep+=all[i]=='{'; if (all[i]=='}' && !--deep) { numbers=all.substr(from,i-from+1); break; } } } }
    check(numbers.find("\"seed\":\"1753362629165262000\"")!=std::string::npos,"the seed of Aera is not as JavaScript keeps it");
    const auto map=[&](int width) { const auto o=planet::imagine(numbers,width); return planet::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); };
    const auto phone=map(512); if (!phone) { std::printf("no ground\n"); return 1; } world::Peopled one, own; std::thread other([&] { own=world::peopled(numbers,1); }); one=world::peopled(*phone,numbers,1); other.join();
    const auto &a=own.history, &b=one.history; check(a.any && b.any,"nobody lives there"); check(a.since==b.since && a.lives.size()==b.lives.size(),"another history on a telephone"); if (bad) return 1;
    int moved=0, wet=0, same=0; double far=0; for (std::size_t i=0;i<a.lives.size();++i) { const auto x=a.sites[std::size_t(a.lives[i].site)].dir, y=b.sites[std::size_t(b.lives[i].site)].dir; const double m=nation::length(x-y)*one.land.radius; moved+=m>0; far=std::max(far,m); wet+=one.land.water(y,8)>one.land.high(y,8); same+=a.lives[i].people==b.lives[i].people && a.lives[i].founded==b.lives[i].founded; }
    check(same==int(a.lives.size()),"a town with other people"); check(wet==0,std::to_string(wet)+" towns in the water"); for (const auto& t:a.sites) { const auto c=own.land.cover(t.dir,2000); check(c.soil+c.grass+c.trees+c.rock+c.sand+c.ice>.5,"ground without a cover"); } check(moved*2<int(a.lives.size()) && far<90000,"towns moved far");
    { std::uint32_t big=0; for (const auto& t:nation::at(b,-10).towns) if (t.capital) big=t.id; nation::Town t; int plans=0; for (std::size_t i=0;i<b.lives.size();++i) if (b.lives[i].id==big) { ++plans; check(nation::plan(b,one.land,i,-10,t) && t.plots.size()>20,"no plan on the drawn ground"); } check(plans==1,"no capital"); }
    // A visitor of Verna meets a people of the sea floor: their history is told whole, without a fire, on ground under water, and the scene draws no town of theirs.
    { const auto v=all.find("\"name\":\"Verna\",\"seed\""); const auto open=v==std::string::npos ? v : all.rfind('{',v); if (open==std::string::npos) { std::printf("no Verna\n"); return 1; } std::string text; int deep=0; bool said=false;
        for (std::size_t i=open;i<all.size();++i) { if (all[i]=='"') said=!said; if (!said) { deep+=all[i]=='{'; if (all[i]=='}' && !--deep) { text=all.substr(open,i-open+1); break; } } }
        text.pop_back(); std::string theirs; for (int k=1;k<200 && theirs.empty();++k) { const auto one=text+",\"who\":\"v"+std::to_string(k)+"\",\"upright\":true,\"strange\":true}"; world::made::B::Input in; if (world::made::read(planet::Json(one),in) && world::whoLives(in).home==aiverse::genesis::minds::Home::seabed) theirs=one; }
        check(!theirs.empty(),"nobody of two hundred lives on the sea floor"); if (!theirs.empty()) { const auto p=world::peopled(theirs,1); const auto& h=p.history; check(p.under && h.any && h.abode==nation::Abode::Floor && h.lives.size()>10,"no history on the sea floor");
            int dry=0; for (const auto& t:h.lives) { const auto d=h.sites[std::size_t(t.site)].dir; dry+=p.land.water(d,8)>p.land.high(d,8); } check(dry==0,std::to_string(dry)+" towns of the sea floor on land"); const auto told=world::allTold(p); check(told.find("\"abode\":\"floor\"")!=std::string::npos && told.find("\"shell\"")==std::string::npos,"told as a people of the land"); std::printf("the sea floor: %zu towns, from %.0f\n",h.lives.size(),h.since[0]); }
        // The same planet with its sea shut in by ice, deep enough to crush whoever goes down or not, and as a giant without ground: each has a history of its own way, and only its own words.
        const auto far=[&](const std::string& world, nation::Abode abode, nation::Craft craft, nation::Force force, const char* first) { auto one=text+",\"who\":\"v1\",\"upright\":true,\"strange\":true}"; const std::string make="\"make\":{"; const auto to=one.find(make); if (to==std::string::npos) { check(false,"no make"); return; } one.insert(to+make.size(),"\"world\":{"+world+"},");
            const auto p=world::peopled(one,1); const auto& h=p.history; const std::string name=nation::kAbodeNames[std::size_t(abode)]; check(h.any && h.abode==abode && h.lives.size()>10,"no history: "+name); if (!h.any) return; check(h.ways.craft==craft && h.ways.force==force,"another way of life: "+name);
            for (const char* id:{"flame","cast","rocket"}) { const auto* t=h.work.find(id); check(!t || t->state<nation::State::Also,std::string(id)+" where nothing burns: "+name); } const auto told=world::allTold(p); check(told.find("\"abode\":\""+name)!=std::string::npos && told.find(first)!=std::string::npos && told.find("\"shell\"")==std::string::npos,"told as another people: "+name);
            std::printf("%s: %zu towns, from %.0f, in the sky %.0f\n",name.c_str(),h.lives.size(),h.since[0],h.since[std::size_t(nation::Era::Leap)]); if (abode==nation::Abode::Clouds) { check(h.work.metal[0].lies==false && h.landShare==1,"ground in the clouds"); check(h.since[std::size_t(nation::Era::Leap)]>=nation::kNever && h.stalled==nation::Stall::Bare,"a ship of nothing leaves a giant"); double most=0; for (const auto& t:nation::at(h,h.to).towns) most=std::max(most,double(t.population)); check(most>300 && most<=20000 && nation::watts(h,h.to-1)<=p.land.mostWatts*1.001,"towns larger than the light pays for: "+std::to_string(most)); } };
        far("\"kind\":\"shell\",\"waterKm\":5",nation::Abode::Springs,nation::Craft::Reef,nation::Force::Heat,"Кочевье в темноте"); far("\"kind\":\"shell\",\"waterKm\":60",nation::Abode::Roof,nation::Craft::Frozen,nation::Force::Tide,"Кочевье под сводом льда"); far("\"kind\":\"giant\",\"barK\":150,\"mu\":2.3",nation::Abode::Clouds,nation::Craft::Grown,nation::Force::Wind,"Стая среди облаков"); }
    std::printf("%zu towns, %d moved, at most %.1f km\n%s\n",a.lives.size(),moved,far/1000,bad ? "FAILED" : "ok"); return bad!=0;
}

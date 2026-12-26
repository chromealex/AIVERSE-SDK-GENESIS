// How many live together comes out of food, carrying and walking (src/Throng.h): the Earth has to come out near what it was, and each bound has to bind.
#include "../examples/world/ChoicePeople.h"
#include "../src/Throng.h"
#include <cstdio>
#include <set>
#include <string>

using namespace aiverse::genesis;
static int bad=0; static void need(bool ok, const std::string& who, const std::string& what) { if (!ok) { std::printf("FAILED %s: %s\n",who.c_str(),what.c_str()); ++bad; } }

int main() {
    std::set<long> ports;
    for (const auto& p:genesis::world::people::peoples()) {
        const auto h=phenomena::with(p.home,p.seed); const auto s=choice::live(h,-10000,6000); const goods::Years years(h,s,p.seed); goods::Frame f; f.massKg=p.home.ground.bodyKg; f.gravityG=p.home.ground.gravityG; f.foodW=110*goods::detail::pow(f.massKg/66,.75);
        const double R=p.home.ground.radius>0 ? p.home.ground.radius : 6.371e6, land=4*3.14159265*R*R*1e-6*p.home.land; const auto all=throng::history(years,f,land,R); need(all.size()>100,p.name,"no history"); if (all.empty()) continue;
        for (const auto& t:all) { const std::string y=" in "+std::to_string(int(t.year)); need(t.village>=8 && t.inland>=t.village && t.port>=t.inland,p.name,"a town smaller than a village"+y); need(t.port<=std::max(t.people,8.),p.name,"more in a town than on the planet"+y); need(t.free>=0 && t.free<1,p.name,"nobody left to till"+y); }
        need(all.front().port<150 && all.front().walkKm==0,p.name,"a town before fields"); need(all.back().port>1e5,p.name,"no city ever"); const auto mid=throng::at(all,(all[3].year+all[4].year)/2); need(mid.people>=std::min(all[3].people,all[4].people) && mid.people<=std::max(all[3].people,all[4].people),p.name,"between two years it leaps");
        ports.insert(long(all.back().port));
        if (std::string(p.name)=="Earth") {
            const auto near=[&](double year, double low, double high) { const auto t=throng::at(all,year); std::printf("Earth %6.0f: village %.0f, inland %.0f, port %.0f\n",year,t.village,t.inland,t.port); need(t.port>=low && t.port<=high,"Earth","greatest town of "+std::to_string(int(year))+": "+std::to_string(t.port)); };
            near(-10000,15,60); near(-4000,2e3,2e4); near(0,4e5,2e6); near(1000,3e5,2e6); near(2000,8e6,4e7);      // camps; Chatal-Huyuk; Rome; Kaifeng; Tokyo
            // The sea feeds first, and what binds is asked by loosening it.
            const auto then=years.at(-500); const auto t=throng::size(then,f,1e8,land,R,1,false); need(t.seaKm>t.fedKm && t.port>t.inland,"Earth","the sea brings no more than the land"); need(throng::size(then,f,2e8,land,R,1,false).port>t.port,"Earth","twice as many make no larger port");
            const auto wild=throng::size(then,f,1e8,land,R,0,false); need(wild.port==wild.village,"Earth","a city of gatherers");
        }
    }
    need(ports.size()>=4,"all","their cities are all of one size"); std::printf(bad ? "%d failed\n" : "ok\n",bad); return bad!=0;
}

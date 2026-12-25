// Whole days of a settlement without a window (Dwellers.h): they sleep at home, work by day, sit at the fire in the evening, keep out of the rain, flee from beasts of prey;
// nobody jumps, walks through walls or stands in the water.
//   c++ -std=c++20 -O2 -Isrc -I. examples/world/dwellers_check.cpp -o dwellers_check && ./dwellers_check
#include "Dwellers.h"
#include <chrono>
#include <cstdio>
#include <string>

using namespace genesis::world; using nation::Era; using nation::Kind;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
nation::Land toy() { nation::Land l; l.seed=7; l.sea=0; l.moons=1; l.high=[](nation::V d, double) { return 260*std::sin(d.x*7+1)*std::cos(d.z*9)+30*std::sin(d.y*900)*std::cos(d.x*700); }; l.water=[](nation::V, double) { return 0.; }; l.cover=[](nation::V d) { nation::Cover c; c.warm=30-45*d.y*d.y; c.grass=.5+.4*std::sin(d.x*50); c.trees=.4-.3*std::sin(d.x*50); c.rock=.15; return c; }; return l; }
struct Count { int in=0, out=0, deeds[kDeeds]{}; };
Count count(const Dwellers& d) { Count c; for (const auto& q:d.all()) { if (q.inside) ++c.in; else { ++c.out; ++c.deeds[int(q.act)]; } } return c; }
}
int main(int argc, char**) {
    const auto land=toy(); kindred::Traits folk; folk.present=folk.fire=folk.settled=true; const auto h=nation::history(land,folk);
    for (double year:{h.from+40,h.since[1]+400,h.since[2]+500}) {
        nation::Town t; if (!nation::plan(h,land,0,year,t)) { check(false,"no plan"); continue; } const auto era=h.era(year); const std::string at=std::string(nation::kEraNames[std::size_t(era)])+" ";
        const Dwellers::Free free=[&](double x, double z) { const auto p=nation::over(t.dir,land.radius,x,z); return land.high(p,4)>land.water(p,4)+.3; }; Dwellers d; d.set(t,era,folk,year); check(int(d.all().size())==t.population || !t.districts.empty(),at+"everybody has a home: "+std::to_string(d.all().size())+" of "+std::to_string(t.population));
        std::printf("%speople %zu, tame %zu, plots %zu\n",at.c_str(),d.all().size(),d.tame().size(),t.plots.size()); const bool roofs=std::any_of(t.plots.begin(),t.plots.end(),[](const auto& p) { return p.kind==Kind::Home && p.sleepers>0; }); double worst=0;
        for (double hour:{2.,8.,10.,12.5,15.,19.,22.8}) {
            Dwellers::Sky sky; sky.hour=hour; sky.dark=hour<6 || hour>19; d.step({},.05,sky,{},free); std::vector<Dwellers::One> was=d.all(); double inWall=0, wet=0, all=0, close=0; const auto t0=std::chrono::steady_clock::now(); constexpr int n=1600; double ms=0;
            for (int i=0;i<n;++i) { const auto a=std::chrono::steady_clock::now(); sky.hour=hour+i*.05/3600; d.step({},.05,sky,{},free); ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();
                for (std::size_t k=0;k<was.size();++k) { const auto& q=d.all()[k]; const double m=std::hypot(q.x-was[k].x,q.z-was[k].z); if (std::hypot(q.x,q.z)<Dwellers::kReach-15) worst=std::max(worst,m/(.05*q.pace)); was[k].x=q.x; was[k].z=q.z; if (q.inside) continue; if (i%20) continue; ++all; if (!free(q.x,q.z)) ++wet; for (const auto& p:t.plots) if (Dwellers::solid(p.kind) && p.gone>year && p.progress>.05) { const double dx=q.x-p.x, dz=q.z-p.z, s=std::sin(p.heading), c=std::cos(p.heading); if (std::fabs(c*dx-s*dz)<p.width/2-.6 && std::fabs(s*dx+c*dz)<p.depth/2-.6) { ++inWall; if (argc>1 && i%400==0) std::printf("  > %s %s aim %d ghost %.1f in %s %d work %d home %d, step %zu of %zu, inside %d, local %.1f %.1f of %.1f %.1f\n",Dwellers::name(q.trade),strides(q.act) ? "goes" : "stays",int(q.aim),q.ghost,nation::kKindNames[int(p.kind)],int(&p-t.plots.data()),q.work,q.home,q.at,q.todo.size(),q.at<q.todo.size() ? int(q.todo[q.at].inside) : -1,c*dx-s*dz,s*dx+c*dz,p.width/2,p.depth/2); break; } } for (std::size_t j=0;j<k;++j) if (const auto& o=d.all()[j];!o.inside && std::hypot(o.x-q.x,o.z-q.z)<.22) { ++close; break; } } }
            const auto c=count(d); std::printf("  %4.1f h: inside %3d, outside %3d |",hour,c.in,c.out); static constexpr const char* names[]{"stand","walk","graze","look","fly","glide","run","forage","alert","shake","groom","spar","lie","work","carry","dig","build","sit","talk"}; for (int i=0;i<kDeeds;++i) if (c.deeds[i]) std::printf(" %s %d",names[i],c.deeds[i]); std::printf(" | in walls %.2f%%, wet %.2f%%, too close %.2f%%, %.3f ms\n",100*inWall/std::max(all,1.),100*wet/std::max(all,1.),100*close/std::max(all,1.),ms/n);
            if (argc>1) for (std::size_t k=0;k<d.all().size();++k) { const auto& q=d.all()[k]; if (q.inside) continue; for (std::size_t j=0;j<k;++j) if (const auto& o=d.all()[j];!o.inside && std::hypot(o.x-q.x,o.z-q.z)<.22) std::printf("    %s %s %d ghost %.1f slot %u / %s %s %d ghost %.1f slot %u at %.0f %.0f\n",Dwellers::name(q.trade),names[int(q.act)],q.work,q.ghost,q.slot,Dwellers::name(o.trade),names[int(o.act)],o.work,o.ghost,o.slot,q.x,q.z); }
            check(inWall<=all*.01,at+"in walls"); check(wet<=all*.01,at+"in the water"); check(close<=all*.03,at+"one in another"); if (hour==2 && roofs) check(c.in>=(c.in+c.out)*.9,at+"asleep at night"); if (hour==10) check(c.deeds[int(Deed::Dig)]+c.deeds[int(Deed::Work)]+c.deeds[int(Deed::Build)]+c.deeds[int(Deed::Carry)]+c.deeds[int(Deed::Walk)]>(c.in+c.out)*.2,at+"at work by day"); if (hour==19) check(c.deeds[int(Deed::Sit)]>=std::min(8,(c.in+c.out)/6),at+"at the fire in the evening"); (void)t0; }
        check(worst<8,at+"nobody jumps: "+std::to_string(worst));
        if (roofs) { Dwellers::Sky sky; sky.hour=10; d.step({},.05,sky,{},free); const int before=count(d).out; sky.rain=1; for (int i=0;i<2000;++i) d.step({},.15,sky,{},free); const int wet=count(d).out; check(wet<before*.35,at+"indoors when it pours: "+std::to_string(before)+" -> "+std::to_string(wet));
            sky.rain=0; sky.hour=11; d.step({},.05,sky,{},free); for (int i=0;i<600;++i) d.step({},.05,sky,{{12,12}},free); int kids=0, near=0; for (const auto& q:d.all()) if (!q.inside && std::hypot(q.x-12,q.z-12)<60) { ++near; kids+=q.child(); } std::printf("  beast of prey on the square: %d children and %d others left within 60 m\n",kids,near-kids); check(kids<=2,at+"children flee"); }
        check(d.awake(12)>.95 && d.awake(2)<.05 && d.awake(21.5)>.2 && d.awake(21.5)<.95,at+"windows go dark one by one");
    }
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}

// Whole days of a people on wings whose houses hang (Aloft.h, Dwellers.h): they go from door to door through the air and alight on the boards before it; nobody flies through
// a trunk, a wall or a hill, stands on nothing or jumps.
//   c++ -std=c++20 -O2 -Isrc -I. examples/world/aloft_check.cpp -o aloft_check && ./aloft_check [TOWNSHIP]        TOWNSHIP: a file of Township::packed(), instead of a village made up here
#include "Dwellers.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::world; using nation::Kind;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
nation::Land toy() { nation::Land l; l.seed=7; l.sea=0; l.moons=1; l.high=[](nation::V d, double) { return 260*std::sin(d.x*7+1)*std::cos(d.z*9)+30*std::sin(d.y*900)*std::cos(d.x*700); }; l.water=[](nation::V, double) { return 0.; }; l.cover=[](nation::V d, double) { nation::Cover c; c.warm=30-45*d.y*d.y; c.grass=.5+.4*std::sin(d.x*50); c.trees=.4-.3*std::sin(d.x*50); c.rock=.15; return c; }; return l; }
/// A tent on a floor round a trunk, 5 m up; its door looks to a corner.
mass::Raised house() {
    mass::Raised r; const auto leaf=[&](std::vector<mass::Point> rim, mass::Point out, bool moves=false) { mass::Leaf l; l.rim=std::move(rim); l.out=out; l.up={0,1,0}; l.stuff=1; l.moves=moves; r.leaves.push_back(l); }; constexpr float z=5, h=2.4f, k=.7071f;
    leaf({{-h,-h,z},{h,-h,z},{h,h,z},{-h,h,z}},{0,0,1}); leaf({{2.3f,-.3f,z+.04f},{.3f,-2.3f,z+.04f},{-.7f,-.7f,z+1.9f}},{k*.9f,-k*.9f,.3f}); leaf({{-.3f,2.3f,z+.04f},{-2.3f,.3f,z+.04f},{-.7f,-.7f,z+1.9f}},{-k*.9f,k*.9f,.3f}); leaf({{2.3f,-.3f,z+.04f},{-.3f,2.3f,z+.04f},{-.7f,-.7f,z+1.9f}},{.6f,.6f,.5f}); leaf({{1.2f,.8f,z+.06f},{.8f,1.2f,z+.06f},{.6f,.9f,z+.8f},{.9f,.6f,z+.8f}},{.6f,.6f,.5f},true); return r;
}
}
int main(int argc, char** argv) {
    nation::Town plan; nation::Era era=nation::Era::Wander; kindred::Traits folk; Customs customs; double year=0, wings=5.2, high=1; std::vector<aloft::Perch> perches; std::vector<aloft::Post> posts; const auto ground=[](double x, double z) { return 1450+6*std::sin(x*.031+.4)*std::cos(z*.027)+.18*x; };
    if (argc>1) { std::ifstream f(argv[1],std::ios::binary); const std::string b{std::istreambuf_iterator<char>(f),{}}; Township t; if (!t.unpack(reinterpret_cast<const std::uint8_t*>(b.data()),b.size())) { std::printf("not a township\n"); return 2; }
        plan=t.plan; era=t.era; folk=t.folk; year=t.year; customs=Customs::of(t.folk,t.ways,t.dayHours,t.locked); if (t.wings>0) wings=t.wings; else folk.heightM=1.02; for (const auto& q:t.homes.trunks) if (q.gone>year) posts.push_back({q.x,q.y,q.girth/2}); for (const auto& w:t.homes.works) if (year>=w.from && year<w.to) { aloft::Perch p; p.hold=aloft::hold(t.homes,std::size_t(w.mass)); if (p.hold.half<=0) continue; p.x=w.x; p.z=w.y; p.turn=w.turn; p.y=ground(p.x,p.z)+p.hold.floor; perches.push_back(p); } }
    else { const auto land=toy(); folk.present=folk.fire=folk.settled=true; folk.heightM=1.02; folk.massKg=12; const auto h=nation::history(land,folk); year=h.from+40; if (!nation::plan(h,land,0,year,plan)) { std::printf("no plan\n"); return 1; } era=h.era(year);
        const auto r=house(); const auto hold=aloft::hold({},&r); check(std::fabs(hold.half-2.4)<.01 && std::fabs(hold.top-1.9)<.01 && std::fabs(hold.in[0]-1)<.02 && std::fabs(hold.in[1]-1)<.02 && std::fabs(hold.out[0]-.7071)<.01 && hold.free>1.9 && hold.free<2,"the floor, the door and the boards before it are read off the house");
        for (int i=-9;i<=9;++i) for (int j=-9;j<=9;++j) { const double x=i*7.7+1.4*Dwellers::dice(std::uint32_t(i+40),std::uint32_t(j+40)), z=j*7.7+1.4*Dwellers::dice(std::uint32_t(j+70),std::uint32_t(i+40)); if (std::hypot(x,z)<11) continue; posts.push_back({x,z,.3}); if ((i+2*j)%5==0 && std::hypot(x,z)<60) perches.push_back({x,ground(x,z)+hold.floor,z,1.3*i,hold}); } }
    high=folk.heightM; check(!perches.empty(),"houses hang"); aloft::Air air; air.set(perches,posts,ground,high); Dwellers d; d.wings(wings,air); d.set(plan,era,folk,customs,year); std::printf("%zu people, %zu houses, %zu trunks, %.1f m/s\n",d.all().size(),perches.size(),posts.size(),wings); check(d.flies() && !d.all().empty(),"they have wings");
    check(std::fabs(aloft::speed(12,1.02,2,.579*9.80665,2.53)-5.7)<.6 && aloft::speed(12,1,0,5,1)==0,"as fast as their weight and the air say");
    const auto walls=[&](double x, double y, double z, double in) { for (const auto& p:perches) { const auto q=p.in(x,z); if (std::max(std::fabs(q[0]),std::fabs(q[1]))>p.hold.half-in) continue; const double a=(q[0]-p.hold.in[0])*p.hold.out[0]+(q[1]-p.hold.in[1])*p.hold.out[1]; if (a<-in && y>p.y-.6 && y<p.y+p.hold.top*.8) return true; if (a>=0 && y<p.y-.05 && y>p.y-.6) return true; } return false; };
    double least=1e9, worst=0, ms=0; long all=0, out=0, flown=0, wall=0, under=0, bark=0, boards=0, rounds=0; double highest=0; const Dwellers::Free free=[](double, double) { return true; };
    for (double hour:{2.,8.,10.,12.5,15.,18.2,19.8,22.8}) {
        Dwellers::Sky sky; sky.hour=hour; sky.warm=(folk.coldC+folk.hotC)/2; sky.dark=hour<6 || hour>19; for (int i=0;i<600;++i) d.step({},.05,sky,{},free); auto was=d.all(); std::vector<double> y; for (const auto& q:was) y.push_back(d.lift(q)+ground(q.x,q.z)); long now=0, up=0, sat=0, in=0, seen=0, landed=0;
        for (int i=0;i<4000;++i) { const auto t0=std::chrono::steady_clock::now(); sky.hour=hour+i*.05/3600; d.step({},.05,sky,{},free); ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); ++rounds;
            for (std::size_t k=0;k<was.size();++k) { const auto& q=d.all()[k]; const double at=d.lift(q)+ground(q.x,q.z), step=std::sqrt(std::pow(q.x-was[k].x,2)+std::pow(q.z-was[k].z,2)+std::pow(at-y[k],2)); if (step/(.05*wings)>worst) worst=step/(.05*wings); landed+=!was[k].sky.empty() && q.sky.empty() && air.perch(q.x,q.z)>=0; was[k].x=q.x; was[k].z=q.z; was[k].sky=q.sky; y[k]=at; ++all; ++seen; if (q.inside) { ++in; continue; } ++out; ++now;
                if (q.sky.empty()) { const bool deck=air.perch(q.x,q.z)>=0; boards+=deck; sat+=deck; continue; } ++flown; ++up; wall+=walls(q.x,at,q.z,.3); under+=at<ground(q.x,q.z)-.05; const double c=air.clear(q.x,q.z)+air.room(); if (c<.35) ++bark; least=std::min(least,c); highest=std::max(highest,at-ground(q.x,q.z)); } }
        std::printf("  %4.1f h: inside %4.1f, on the ground %4.1f, on the boards %4.1f, in the air %4.1f; %ld landed at a door\n",hour,in/4000.,(now-up-sat)/4000.,sat/4000.,up/4000.,landed); if (hour==2) check(in>seen*.75,"asleep at night"); if (hour==10 || hour==18.2) check(up>0 && landed>0,"by day they fly from door to door");
    }
    std::printf("nearest to bark %.2f m, highest %.1f m over the ground, longest step %.2f of the pace, in walls %.3f%%, %.3f ms a step\n",least,highest,worst,100.*wall/std::max(flown,1l),ms/rounds);
    check(flown>0 && boards>0,"some fly, some sit before their doors"); check(wall<=flown*.003,"through a wall: "+std::to_string(wall)+" of "+std::to_string(flown)); check(!under,"below the ground: "+std::to_string(under)); check(bark<=flown*.002,"too near a trunk: "+std::to_string(bark)); check(worst<2,"nobody jumps: "+std::to_string(worst)); check(out>0 && highest<40,"no higher than it takes");
    // A beast of prey under the houses: up and home.
    Dwellers::Sky sky; sky.hour=11; sky.warm=(folk.coldC+folk.hotC)/2; d.step({},.05,sky,{},free); for (int i=0;i<900;++i) d.step({},.05,sky,{{12,12}},free); int kids=0; for (const auto& q:d.all()) kids+=q.child() && !q.inside && q.sky.empty() && air.perch(q.x,q.z)<0 && std::hypot(q.x-12,q.z-12)<50; check(kids==0,"children fly home from a beast: "+std::to_string(kids));
    d.wings(0,{}); d.set(plan,era,folk,customs,year); d.step({},.05,sky,{},free); check(!d.flies() && std::none_of(d.all().begin(),d.all().end(),[](const auto& q) { return !q.sky.empty(); }),"without wings they walk");
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}

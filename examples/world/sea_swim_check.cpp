// The new ways to swim (src/Swimming.h) against the pictures of them (Undersea.h) and the way they are carried (SeaLife.h):
//   the speed is one at which push and drag are even, a beat carries a body no farther than its wave or wing goes, each way is taken by somebody,
//   the light of an angler hangs alone on its rod, before the mouth, where Undersea.h finds it by its bend,
//   a glider goes down and up and never through the bed, the feet of a strider stand still on it.
#include "SeaLife.h"
#include "SeaMade.h"
#include <cstdio>
#include <cstring>
#include <set>

namespace { int failed=0; void check(bool ok, const std::string& what) { std::printf("%s %s\n",ok ? "ok  " : "FAIL",what.c_str()); failed+=!ok; } }

int main() {
    using namespace genesis; using namespace genesis::world; namespace W=aiverse::genesis::swimming; using Way=W::Way; using Food=W::Food;
    const W::Water earth{9.81,15,1}, light{3.7,15,1}, heavy{20,15,1};
    // Push and drag, once more from the numbers that come out.
    for (Way w:{Way::wings,Way::ribbon,Way::screw}) for (double L:{.5,1.5,3.}) {
        const auto b=W::build(w); const auto p=W::pace(w,{L,50,100,Food::hunt},earth); const double rho=W::density(earth,50), kg=b.mass*rho*L*L*L, push=b.push*kg*W::power(kg,W::warmth(earth,50)), lost=.5*rho*W::drag(b,p.reynolds)*b.area*L*L*std::pow(p.speed,3);
        if (std::fabs(push/lost-1)>.02) check(false,"push "+std::to_string(push)+" W, drag takes "+std::to_string(lost)+" W");
    }
    bool slip=true, whole=true; for (Way w:W::kWays) for (double L:{.1,.3,1.,3.,8.}) for (double z:{5.,300.,3000.}) for (Food f:{Food::hunt,Food::graze,Food::sift,Food::scavenge,Food::mire}) for (double room:{2.,60.,300.}) {
        const auto p=W::pace(w,{L,z,room,f},earth); if (!p.can) continue; const auto b=W::build(w); whole&=p.speed>.005 && p.speed<4 && std::fabs(p.beat*p.stride*L/p.speed-1)<1e-9; if (b.waves>0) slip&=p.stride*b.waves<1; }
    check(whole,"beats times strides are the speed"); check(slip,"no body goes farther in a beat than its wave runs back");
    check(W::pace(Way::strider,{1,30,2,Food::graze},heavy).speed>1.8*W::pace(Way::strider,{1,30,2,Food::graze},light).speed,"a strider is quicker where it is heavier"); check(W::pace(Way::glider,{2,300,300,Food::scavenge},heavy).speed>1.5*W::pace(Way::glider,{2,300,300,Food::scavenge},light).speed,"and so is a glider");
    check(W::ways({1.2,300,300,Food::scavenge},earth).front()==Way::glider,"a metre long and with deep water below, one glides: only the large swim cheaper on wings"); check(W::ways({1,200,1,Food::mire},earth).front()==Way::screw,"in thick silt one bores"); check(W::ways({.12,40,60,Food::sift},earth).front()==Way::comb,"the smallest row with cilia"); check(W::ways({.5,10,20,Food::graze},earth).front()==Way::ribbon,"among stones a ribbon turns best"); check(W::ways({4,60,60,Food::hunt},earth).front()==Way::wings,"the large hunt on wings"); check(W::ways({3,60,60,Food::sift},earth).front()==Way::chain,"those that strain the water go in a chain");
    // The foot of the shader, move 13: through its time on the bed it goes back as fast as the body goes on.
    { double worst=0; for (double u=0;u<.35;u+=.01) worst=std::max(worst,std::fabs(W::pace(Way::strider,{1,30,2,Food::graze},earth).stride*u+1.1*(.175-u)-1.1*.175)); check(worst<1e-9,"the feet of a strider stand still while they push"); }
    // One of each in water 200 m deep over an even bed: carried for ten minutes.
    const double R=6.371e6, bed=-200; std::string text;
    const auto line=[&](const char* file, int move, int way, double speed, double beat) { char t[256]; std::snprintf(t,sizeof t,"kind %s %d %.4g 1 %d %.4g 1 5 190 2 9000 2 0|%s|-|0\n",file,move,beat*2*planet::kPi,way,speed,file); text+=t; };
    const auto g=W::pace(Way::glider,{2,60,200,Food::scavenge},earth), r=W::pace(Way::ribbon,{1,60,100,Food::hunt},earth); line("glider",15,6,g.speed,g.beat); line("ribbon",11,0,r.speed,r.beat);
    LifeShape shape{1,2,-.2,.2,3}; SeaLife life([&](const std::string&) { return &shape; }); life.computed(text); life.seed(5);
    SeaLife::View v; v.eye={R-60,0,0}; v.radius=R; v.look={0,0,1}; v.bed=bed; v.sight=60; v.dt=1/30.; for (auto& s:v.sides) s={0,0,0};
    double low=1e9, high=-1e9, was=0, steep=0; int turns=0, way=0; float phase=0; double beats=0, gone=0; planet::Vec last{}; bool first=true;
    for (int i=0;i<30*600;++i) { v.seconds+=v.dt; std::set<std::string> had; for (const auto& lot:life.draw(v)) for (const auto& q:lot.rows) { if (!had.insert(lot.kind->file).second) continue;      // two levels of detail of one body change places
        const planet::Vec at{q.at[0],q.at[1],q.at[2]}; const double h=planet::length(at+v.eye)-R;
        if (lot.kind->file=="glider") { low=std::min(low,h); high=std::max(high,h); if (i) { const int now=h>was ? 1 : -1; turns+=way && now!=way; way=now; steep=std::max(steep,std::fabs(h-was)/v.dt); } was=h; }
        else { if (!first) { const double d=planet::length(at-last); double turn=q.phase-phase; if (d<.5 && turn>=0) { gone+=d; beats+=turn/(2*planet::kPi)*q.size; } } first=false; last=at; phase=q.phase; } } }
    std::printf("     the glider between %.1f and %.1f m, %d turns; the ribbon %.1f m in %.1f beats of its length\n",low,high,turns,gone,beats);
    check(high-low>15 && turns>=2,"a glider goes down and up"); check(low>bed && high<0,"and stays in the water"); check(beats>0 && std::fabs(gone/beats/(r.speed/r.beat)-1)<.1,"a ribbon goes as far as its beats carry it");
    { namespace S=aiverse::genesis::waters; const auto baits=[](double lure) { S::Shape s; s.form=S::Form::fish; s.seed=77; s.length=.8; s.deep=.6; s.wide=.42; s.lure=lure; s.organs=lure>0 ? 0 : 9; const auto m=S::model(s); std::uint32_t n=0, nv=0; std::memcpy(&n,m.bin.data(),4); std::memcpy(&nv,m.bin.data()+4,4);
            int bait=0, lights=0; for (std::uint32_t q=0;q<nv;++q) { const auto* o=m.bin.data()+4+12*std::size_t(n)+std::size_t(q)*16; std::int16_t v[4]; std::memcpy(v,o,8); if (o[11]==4) { ++lights; bait+=v[3]>32700; } } return std::pair{bait,lights}; };
        const auto rod=baits(1), row=baits(0); check(rod.first>100 && rod.first==rod.second,"an angler has one round light"); check(row.second>0 && row.first==0,"lights along the side are no bait"); }
    return failed!=0;
}

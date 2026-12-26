// Which machines stand in every house and which are shared (src/Workplace.h).
//   c++ -std=c++20 -O2 tests/Workplace.cpp -o workplace && ./workplace
#include "../src/Workplace.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
static devise::Device machine(devise::Need n, double kg, double hours, double cost) { devise::Device d; d.need=n; d.row={0,-1,-1}; d.kg=kg; d.hours=hours; d.cost=cost; return d; }
int main() {
    using devise::Need; devise::Can can; can.bare.fill(1); const goods::Then then{}; shelter::Body body; body.heightM=1.7; shelter::Time time; time.hand=1; workplace::Village v; v.people=400; v.household=4;
    check(!workplace::place(can,then,body,time,v).any(),"who has no machines shares none");
    can.by[std::size_t(Need::Crush)]=machine(Need::Crush,2,.02,.2); v.floorHours=0; check(!workplace::place(can,then,body,time,v).any(),"what is cheap stands in every house");
    can.by[std::size_t(Need::Crush)]=machine(Need::Crush,900,.02,3000); v.floorHours=2; const auto one=workplace::place(can,then,body,time,v); check(one.any() && one.people>40,"what is dear is shared",one.people); check(one.floorM2>1.5 && one.workers>=1 && one.saves>0,"it asks for floor and hands",one.floorM2,one.workers);
    auto far=v; far.landM2=8000; const auto wide=workplace::place(can,then,body,time,far); check(wide.any() && wide.people<=one.people && wide.wayHours>one.wayHours*.5,"the farther they live apart the fewer share",wide.people,one.people);
    can.by[std::size_t(Need::Ground)]=machine(Need::Ground,5000,.01,9000); check(workplace::place(can,then,body,time,v).all.size()==1,"what digs goes to the ground and stands in no house");
    can.by[std::size_t(Need::Press)]=machine(Need::Press,1200,.05,2500); const auto two=workplace::place(can,then,body,time,v); check(two.all.size()==2 && two.floorM2>one.floorM2 && two.people>=one.people && two.firedW==0,"two shared ones stand together",two.floorM2,one.floorM2);
    can.by[std::size_t(Need::Shape)]=machine(Need::Shape,900,.3,2500); can.hotK=1500; check(workplace::place(can,then,body,time,v).firedW>0,"who shapes hard things and melts metal has a fire there");
    if (!bad) std::puts("workplace: ok"); return bad!=0;
}

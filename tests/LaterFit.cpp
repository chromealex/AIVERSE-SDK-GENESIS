// What sits on a later building (src/LaterFit.h): nothing without a reason, light, on its own lot, and other bodies, climates and ages get other things.
//   c++ -std=c++20 -O2 tests/LaterFit.cpp -o later_fit && ./later_fit
#include "../tools/world/later_check.h"
#include "../tools/world/later_table.h"
#include "../src/LaterFit.h"
#include "../src/LaterTale.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using fit::What;
static int bad=0; static void check(bool ok, const char* what, const char* who) { if (!ok) { ++bad; std::printf("FAIL %s: %s\n",who,what); } }
struct Told { bool any=false, sea=false; std::size_t berths=0; fit::Fits f; double rent=0; int n(What w) const { return f.why[std::size_t(w)].n; } };
/// One building, quickly found and not proved: what sits on it asks only where its walls are. comes: what comes down there, else what the town flies; ropes: no engine lifts anybody yet.
static Told look(const char* id, int engines, const later::Comes* comes=nullptr, bool ropes=false, bool plain=false) {
    const peoples::Row* r=nullptr; for (const auto& q:peoples::rows()) if (std::string(q.id)==id) r=&q; if (!r) { std::printf("no such people: %s\n",id); std::exit(2); }
    Told o; const auto st=peoples::story(*r,7); const double y=peoples::when(*r,*st,engines ? 18 : 3,engines); if (y>1e8) return o; auto s=later::amid(later::site(peoples::folk(*r,*st,y),{}),7,1500); s.f.comes=comes ? *comes : later::comes(*st,s,y,7); if (ropes) s.liftMps=0; o.sea=s.sea; o.rent=s.rent;
    later::Sought seek(s,7,250); while (!seek.step(200)) {} auto k=seek.kept; if (!k.any) return o; o.any=true;
    if (plain) { later::Plan p; p.bear=k.plan.bear; p.tie=k.plan.tie; p.skin=k.plan.skin; p.tiers=20; p.a=2.5*s.storeyM; p.tall=1.02*s.storeyM/(2*p.a); p.gapM=8*s.storeyM; k.plan=p; k.sum=later::judge(s,p); }      // one tower on the ground with room about it: what is asked of it does not hang on what the search came to
    later::Body b(s,k.plan,k.sum), c(s,k.plan,k.sum); o.f=fit::fits(s,k.plan,k.sum,b); const auto twice=fit::fits(s,k.plan,k.sum,c);
    check(twice.parts.size()==o.f.parts.size() && twice.kg==o.f.kg && b.holes.size()==c.holes.size(),"the same question has the same answer",id); check(o.f.kg<=k.sum.kg/30+1e-6,"all of it is a thirtieth of the building at most",id);
    o.berths=k.sum.berths.size(); for (const auto& e:k.sum.berths) { bool free=true; fabric::Kind made; for (const auto& p:o.f.parts) if (p.what!=What::Hoist) for (int i=0;i<24;++i) for (double u:{.3,.7,.98}) for (double up:{.3,1.,2.}) free=free && fit::of(b,p,e.x+u*e.r*std::cos(i*.2618),e.y+u*e.r*std::sin(i*.2618),e.z+up,made)>0; check(free,"nothing stands where something comes down",id); }
    double most=0; for (int i=0;i<fit::kWhats;++i) { const auto& w=o.f.why[std::size_t(i)]; if (!w.n || What(i)==What::Gutter) continue; check(w.gives>w.costs && w.size>0,"whatever stands there gives more than it costs",id); most+=w.gives; } check(most<o.rent*k.sum.landM2*40,"and not more than the house itself",id);
    const auto& lot=o.f.lot; check((lot[2]-lot[0]+.4)*(lot[3]-lot[1]+.4)<=k.sum.landM2/.95*1.001,"the lot is the ground it was reckoned with",id); for (const auto& p:o.f.parts) { check(o.f.why[std::size_t(p.what)].n>0,"each has its reason",id); const auto a=fit::about(b,p); fabric::Kind kind; bool in=true, there=false; for (int i=0;i<=16;++i) for (int j=0;j<=16;++j) for (int z=0;z<=8;++z) { const double x=a[0]+(a[3]-a[0])*i/16, Y=a[1]+(a[4]-a[1])*j/16, Z=a[2]+(a[5]-a[2])*z/8; const double d=fit::of(b,p,x,Y,Z,kind); if (d<.3) there=true; if (d<-.02 && std::max({lot[0]-x,lot[1]-Y,x-lot[2],Y-lot[3]})>.45) in=false; } check(there,"it is where it says",id); check(in,"it stays on its lot",id); }
    std::printf("%-9s %s %5.0f m:",id,engines ? "engines" : "kilns  ",k.sum.high); for (int i=0;i<fit::kWhats;++i) if (const auto& w=o.f.why[std::size_t(i)];w.n) std::printf(" %s %d",fit::kNames[std::size_t(i)],w.n); std::printf("\n"); return o;
}
int main() {
    const auto winged=look("winged",0), lizards=look("lizards",0), moros=look("moros",0), birds=look("birds",0,nullptr,false,true), clawed=look("clawed",0), seafloor=look("seafloor",0);
    check(moros.n(What::Porch)==0,"no second door where it is warm","moros"); check(birds.n(What::Porch)>0,"but one where the air is cold to them","birds");  check(seafloor.any && seafloor.f.parts.empty(),"no roof against rain in the sea","seafloor");
    // What comes often to their doors has places of its own on the house, and what sits on the house leaves them free; before there are engines a rope lifts their wares.
    later::Comes often; often.aDay=1; often.full=1.3; often.kg=400; often.longM=4; often.wideM=4; often.berthM=5; often.standS=38; often.holds=14; often.breeze=5; const later::Comes never; const auto a=look("moros",1,&often), b=look("moros",1,&never);
    check(a.berths>0 && b.berths==0,"what comes often gets a place, what never comes gets none","moros"); check(b.n(What::Hoist)==0 && look("lizards",0,nullptr,true,true).n(What::Hoist)>0,"a rope lifts wares only until engines do","moros");
    if (!bad) std::puts("ok"); return bad!=0;
}

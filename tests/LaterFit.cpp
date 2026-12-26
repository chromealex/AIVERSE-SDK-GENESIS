// What sits on a later building (src/LaterFit.h): nothing without a reason, light, on its own lot, and other bodies, climates and ages get other things.
//   c++ -std=c++20 -O2 tests/LaterFit.cpp -o later_fit && ./later_fit
#include "../tools/world/later_check.h"
#include "../tools/world/later_table.h"
#include "../src/LaterRide.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using fit::What;
static int bad=0; static void check(bool ok, const char* what, const char* who) { if (!ok) { ++bad; std::printf("FAIL %s: %s\n",who,what); } }
struct Told { bool any=false, sea=false; fit::Fits f; double rent=0; int n(What w) const { return f.why[std::size_t(w)].n; } };
/// One building, quickly found and not proved: what sits on it asks only where its walls are. ride: what comes down there, else what the town flies.
static Told look(const char* id, int engines, const fit::Craft* ride=nullptr, std::uint64_t luck=7, double cold=-1) {
    const peoples::Row* r=nullptr; for (const auto& q:peoples::rows()) if (std::string(q.id)==id) r=&q; if (!r) { std::printf("no such people: %s\n",id); std::exit(2); }
    Told o; const auto st=peoples::story(*r,7); const double y=peoples::when(*r,*st,engines ? 18 : 3,engines); if (y>1e8) return o; auto s=later::amid(later::site(peoples::folk(*r,*st,y),{}),7,1500); o.sea=s.sea; o.rent=s.rent;
    later::Sought seek(s,luck,250); while (!seek.step(200)) {} const auto k=seek.kept; if (!k.any) return o; o.any=true; if (cold>=0) s.coldK=cold;
    const auto craft=ride ? *ride : later::craft(later::rides(*st,y),s,k.plan,k.sum,7); later::Body b(s,k.plan,k.sum), c(s,k.plan,k.sum); o.f=fit::fits(s,k.plan,k.sum,b,craft); const auto twice=fit::fits(s,k.plan,k.sum,c,craft);
    check(twice.parts.size()==o.f.parts.size() && twice.kg==o.f.kg && b.holes.size()==c.holes.size(),"the same question has the same answer",id); check(o.f.kg<=k.sum.kg/30+1e-6,"all of it is a thirtieth of the building at most",id);
    double most=0; for (int i=0;i<fit::kWhats;++i) { const auto& w=o.f.why[std::size_t(i)]; if (!w.n || What(i)==What::Gutter) continue; check(w.gives>w.costs && w.size>0,"whatever stands there gives more than it costs",id); most+=w.gives; } check(most<o.rent*k.sum.landM2*40,"and not more than the house itself",id);
    const auto& lot=o.f.lot; check((lot[2]-lot[0]+.4)*(lot[3]-lot[1]+.4)<=k.sum.landM2/.95*1.001,"the lot is the ground it was reckoned with",id); for (const auto& p:o.f.parts) { check(o.f.why[std::size_t(p.what)].n>0,"each has its reason",id); const auto a=fit::about(b,p); fabric::Kind kind; bool in=true, there=false; for (int i=0;i<=16;++i) for (int j=0;j<=16;++j) for (int z=0;z<=8;++z) { const double x=a[0]+(a[3]-a[0])*i/16, Y=a[1]+(a[4]-a[1])*j/16, Z=a[2]+(a[5]-a[2])*z/8; const double d=fit::of(b,p,x,Y,Z,kind); if (d<.3) there=true; if (d<-.02 && std::max({lot[0]-x,lot[1]-Y,x-lot[2],Y-lot[3]})>.45) in=false; } check(there,"it is where it says",id); check(in,"it stays on its lot",id); }
    std::printf("%-9s %s %5.0f m:",id,engines ? "engines" : "kilns  ",k.sum.high); for (int i=0;i<fit::kWhats;++i) if (const auto& w=o.f.why[std::size_t(i)];w.n) std::printf(" %s %d",fit::kNames[std::size_t(i)],w.n); std::printf("\n"); return o;
}
int main() {
    const auto winged=look("winged",0), lizards=look("lizards",0), moros=look("moros",0), clawed=look("clawed",0), seafloor=look("seafloor",0);
    check(winged.n(What::Perch)>0,"who flies has something to sit down on before the door","winged"); for (const auto* q:{&lizards,&moros,&clawed}) check(q->n(What::Perch)==0,"who walks has not","walkers");
    check(moros.n(What::Porch)==0,"no second door where it is warm","moros"); int hoists=0; for (std::uint64_t luck=1;luck<6;++luck) hoists+=look("birds",0,nullptr,luck).n(What::Hoist)>0;
    // The same house in the same town, only the air outside is colder: now a second door pays. Who climbs has a door in every room, few go through each, and none pays there.
    const auto chilled=look("moros",0,nullptr,7,40); check(chilled.n(What::Porch)>0,"but one where the air is cold","moros");  check(seafloor.any && seafloor.f.parts.empty(),"no roof against rain in the sea","seafloor");
    // A small craft that comes often is let down on the house; one that never comes is not; where one hangs in the air it is held by a mast.
    const fit::Craft often{5,400,400,1.3,38,false}, never{5,400,0,1.3,38,false}, hangs{5,400,400,1.3,38,true}; const auto a=look("moros",1,&often), b=look("moros",1,&never), c=look("moros",1,&hangs); check(b.n(What::Hoist)==0 && hoists>0,"a rope lifts wares only until engines do","moros");
    check(a.n(What::Deck)>0 && a.f.berths.size()==std::size_t(a.n(What::Deck)) && a.f.berths[0].z>5 && a.f.berths[0].r>=2.5,"what comes often gets a deck","moros"); check(b.n(What::Deck)+b.n(What::Arm)==0 && b.f.berths.empty(),"what never comes gets none","moros"); check(c.n(What::Deck)==0 && c.n(What::Arm)==1 && c.f.berths.size()==1 && c.f.berths[0].hangs,"what hangs in the air gets a mast","moros");
    if (!bad) std::puts("ok"); return bad!=0;
}

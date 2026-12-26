// What a building is for comes out of what has to be done and kept (src/Purpose.h).
//   c++ -std=c++20 -O2 tests/Purpose.cpp -o purpose && ./purpose
#include "../src/Purpose.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
static purpose::Duty* find(std::vector<purpose::Duty>& n, const char* en) { for (auto& d:n) if (d.en==en) return &d; return nullptr; }
static std::uint32_t bit(const std::vector<purpose::Duty>& n, const char* en) { for (std::size_t i=0;i<n.size();++i) if (n[i].en==en) return 1u<<i; return 0; }
static const purpose::Building* where(const purpose::Plan& p, const char* en) { for (const auto& b:p.parted.all) if (b.what&bit(p.needs,en)) return &b; return nullptr; }
int main() {
    using devise::Need; purpose::Town t; t.rival=.35; t.people=400; t.household=4; t.homeM2=24; t.floorHours=6; t.time.hand=2; t.time.foodHours=.5; t.time.fuelHours=.05;
    const auto machine=[&](Need n, double kg, double hours, double cost, double watts) { auto& d=t.can.by[std::size_t(n)]; d.need=n; d.row={0,-1,-1}; d.kg=kg; d.hours=hours; d.cost=cost; d.watts=watts; };
    // The needs themselves.
    { auto warm=t; warm.gathered=1; warm.place.warmC=25; warm.place.seasonC=2; auto n=purpose::needs(warm); check(!find(n,"to keep food"),"where something grows all year nobody who gathers keeps food"); check(!find(n,"to keep beasts"),"who only gathers has no beasts"); auto cold=warm; cold.place.warmC=5; cold.place.seasonC=15; n=purpose::needs(cold); auto* d=find(n,"to keep food"); check(d && d->keepM3>0,"half a year of frost has to be lived through"); check(std::fabs(purpose::lean(cold.place)-.5)<1e-9,"half the year lies under the mean",purpose::lean(cold.place));
      auto bare=t; bare.body.fire=false; n=purpose::needs(bare); check(!find(n,"to heat food"),"no fire, nothing to heat"); check(!find(n,"to crush and rub"),"no machine, no work for it"); }
    machine(Need::Crush,900,.02,3000,400); const auto p=purpose::plan(t); const auto& q=p.parted;
    // Every need stands in one place and in one only.
    { std::uint32_t all=q.home|q.undone; bool twice=(q.home&q.undone)!=0; for (const auto& b:q.all) { twice|=(all&b.what)!=0; all|=b.what; } check(!twice && all==(1u<<p.needs.size())-1,"each need has its place, once",all); check(q.each<=q.atHome,"nobody builds what costs more than doing it at home",q.each,q.atHome); }
    const auto* mill=where(p,"to crush and rub"); check(mill && mill->share>40,"what is dear and seldom used is shared",mill ? mill->share : 0);
    // The best of all ways, not a good one: no other house does better.
    { const std::uint32_t full=(1u<<p.needs.size())-1; double least=1e300; for (std::uint32_t h=0;h<=full;++h) { const auto c=purpose::detail::cost(t,p.needs,h,t.household,true,true); double v=h ? c.each : 0; for (std::size_t i=0;i<p.needs.size();++i) if (!(h>>i&1)) { double one=p.needs[i].need ? 1e300 : p.needs[i].worth; for (double g:{100.,400.}) for (bool r:{true,false}) one=std::min(one,purpose::detail::cost(t,p.needs,1u<<i,g,false,r).each+purpose::detail::goes(t,p.needs,1u<<i,g)); v+=one; } least=std::min(least,v); } check(q.each<=least+1e-6,"not dearer than any house with the rest each by itself",q.each,least); }
    // Who lives scattered shares with fewer; what is small and often wanted stays in the house.
    { auto far=t; far.landM2=40000; const auto f=purpose::plan(far); const auto* a=where(p,"to heat food"); const auto* b=where(f,"to heat food"); check(a && (!b || b->share<a->share*.7),"who lives far apart shares a fire with fewer",a ? a->share : 0,b ? b->share : 0); }
    { auto light=t; machine(Need::Crush,3,.1,.5,0); light.can=t.can; light.landM2=4000; light.time.hand=1; light.rival=0; light.gathered=1; light.place.warmC=25; light.place.seasonC=2; light.body.fire=false; const auto f=purpose::plan(light); check((f.parted.home&bit(f.needs,"to crush and rub"))!=0,"a hand stone stands in every house where nothing else calls them together"); machine(Need::Crush,900,.02,3000,400); }
    // A few have nothing to share with.
    { auto few=t; few.people=4; const auto f=purpose::plan(few); bool shared=false; for (const auto& b:f.parted.all) shared|=b.share>4.5; check(!shared,"one household shares nothing"); }
    // To deal: nothing comes, nothing is dealt in; what comes is met in one place rather than at every door.
    { auto n=purpose::needs(t); check(!find(n,"to deal with strangers"),"nobody comes, nobody deals"); auto rich=t; rich.deals={20,400,2000}; const auto f=purpose::plan(rich); const auto* d=where(f,"to deal with strangers"); check(d && d->share>40,"many kinds are met in one place",d ? d->share : 0); rich.deals={1,4,10}; const auto h=purpose::plan(rich); const auto w=[&](const purpose::Plan& v, bool in, double g) { const auto k=bit(v.needs,"to deal with strangers"); return purpose::detail::cost(rich,v.needs,k,g,in,true).each+(in ? 0 : purpose::detail::goes(rich,v.needs,k,g)); }; check(w(h,true,4)<w(h,false,400),"one stranger with a little is met at the door",w(h,true,4),w(h,false,400)); goods::Then then{}; check(purpose::dealing(0,then).kg==0,"nothing bought, nothing carried"); }
    // What thinks and what makes a noise stand side by side and not under one roof.
    { auto town=t; town.people=6000; town.time.hand=20; town.time.farm=.05; town.can.by[std::size_t(Need::Crush)].watts=3000; town.can.by[std::size_t(Need::Crush)].hours=.05; const auto f=purpose::plan(town); const auto* a=where(f,"to think things up together"); const auto* b=where(f,"to crush and rub"); check(a && b && a!=b,"no mill where they think"); check(a && a->share>1000,"who thinks seeks many others",a ? a->share : 0); const auto* m=where(f,"to meet and agree"); check(m && m->share<=town.guess.ear*town.household+1,"no more meet than hear one voice",m ? m->share : 0); }
    // Buildings of one place are shared by the same.
    for (const auto& b:q.all) check(std::fabs(q.places[std::size_t(b.place)].share-b.share)<1e-9 && (q.places[std::size_t(b.place)].what&b.what)==b.what,"a building stands in its place");
    // To meet: the more there are, the less from door to door.
    { auto n=purpose::needs(t,2); const auto* d=find(n,"to meet and agree"); auto small=t; small.people=12; auto m=purpose::needs(small,2); const auto* e=find(m,"to meet and agree"); check(d && e && d->worth>10*e->worth,"from door to door among many is a long way",d ? d->worth : 0,e ? e->worth : 0); check(!find(n=purpose::needs(t,0),"to meet and agree"),"who shares nothing has nothing to agree on"); }
    // Fire and stores: the dearer a blaze, the sooner they part.
    { auto n=purpose::needs(t); const std::uint32_t both=bit(n,"to heat food")|bit(n,"to keep food"); auto hot=t; hot.guess.blaze=.1; const auto c=[&](const purpose::Town& u, std::uint32_t w) { return purpose::detail::cost(u,n,w,400,false,true).each; }; check(c(hot,both)-c(t,both)>c(hot,bit(n,"to heat food"))-c(t,bit(n,"to heat food")),"a fire beside the food is worse than a fire alone"); }
    // What is asked of the building.
    { for (const auto& b:q.all) { const auto a=purpose::ask(t,p.needs,b); check(a.worth+a.keeps>0,"a building is worth something"); check((a.cubic>0)==((b.what&bit(p.needs,"to keep food"))!=0),"room for food where food is kept"); if (b.what&bit(p.needs,"to hide from a raid")) check(a.shut && a.heads>=b.share*.99,"all who hide have to fit in",a.heads,b.share); } }
    { const auto again=purpose::plan(t); check(again.parted.each==q.each && again.parted.home==q.home && again.parted.all.size()==q.all.size(),"the same numbers give the same thing"); }
    if (!bad) std::puts("purpose: ok");
    return bad!=0;
}

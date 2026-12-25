// The ship that src/Shipwright.h works out: every part weighs what the whole says, what a planet lacks is not used, and more to do never costs less.
#include "../src/Shipwright.h"
#include <cstdio>
namespace w=aiverse::genesis::shipwright; namespace a=aiverse::genesis::ascent;
static int bad=0; static void ok(bool yes, const char* what) { if (!yes) { ++bad; std::printf("FAILED %s\n",what); } }

static w::Yard yard(int craft) {      // 0 poured of metal, 1 grown, 2 spun
    w::Yard y; const double g[]{.744,.579,.333}, km[]{5224,4587,3823}, pa[]{8e4,2.2e5,9e4}, day[]{24,24,40}, load[]{6e4,3e4,2e5}; y.home={g[craft]*9.81,km[craft]*1000,pa[craft],290,.029,day[craft]*3600};
    y.up=craft==0 ? a::river(y.home,load[0]) : craft==1 ? a::beam(y.home,load[1]) : a::thread(y.home,{5.8e9,1560,1.5},load[2]); y.folk={craft==0 ? 33. : craft==1 ? 107. : 141.,craft==0 ? 1.4 : 2.5,y.home.gravity,pa[craft],4000};
    y.stuffs={{2e10,1560,1.5},craft==0,craft==1,craft==2,craft==0 ? .00375 : .0015,2800,craft==1 ? 420. : 800.,3e10}; y.engines=w::today(2800,y.stuffs.film,craft==0); return y;
}
int main() {
    for (int c=0;c<3;++c) {
        const auto y=yard(c); const w::Errand e; const auto d=w::design(y,e); ok(d.can,"a ship for every people"); if (!d.can) continue; double least=1e300; for (const auto& r:d.drives) if (r.can) least=std::min(least,r.times); ok(std::fabs(least-1)<1e-9,"the chosen one is the cheapest");
        double parts=0; for (const auto& p:d.parts) if (p.kind!=w::Part::Hold) parts+=p.mass; std::printf("%d: %s, %s, %.0f days, %.0f t leave, parts %.0f of %.0f t\n",c,w::kDrives[std::size_t(d.is.drive)],w::kHulls[std::size_t(d.is.hull)],d.is.days,d.wet/1000,parts/1000,d.dry/1000); ok(parts>.9*d.dry && parts<1.1*d.dry+5e4,"the parts add up to the ship");
        ok(d.wet>d.dry+e.cargo,"it leaves with its load"); ok(d.dose<=.4501,"no more rays than they bear"); ok(d.hulls[0].can==(c==0),"steel only where there is metal"); ok(d.hulls[2].can==(c==1),"living hulls only where they grow"); ok(d.homes[1].can==(c==2),"a thread throws only where one stands"); ok(!d.drives[4].can || d.drives[4].times>=1,"a sail does not beat the best");
        auto more=e; more.cargo*=3; ok(w::design(y,more).bill.trip>d.bill.trip,"more cargo costs more"); auto far=e; far.way*=2; ok(w::design(y,far).bill.trip>d.bill.trip,"a longer way costs more"); auto heavy=y; heavy.folk.kg*=2; ok(w::design(heavy,e).bill.trip>d.bill.trip,"larger folk cost more");
        const auto s=w::unpack(w::pack(d)); ok(s.can && s.parts.size()==d.parts.size() && s.wet==d.wet && s.is.days==d.is.days,"kept as numbers and read back"); const auto o=w::service(y,e,d); ok(o.voyagesYear>0 && o.joulesYear>0 && o.tonneKmYear>0,"its service");
    }
    if (!bad) std::puts("shipwright: all is well"); return bad ? 1 : 0;
}

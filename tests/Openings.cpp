// Holes in a shell (src/Openings.h, docs/openings.md): each body gets through its own, each cause pulls the way it should, and what is cut into a dome is open.
//   c++ -std=c++20 -O2 -ffp-contract=off -Isrc tests/Openings.cpp -o openings && ./openings
#include "Openings.h"
#include "../tools/world/peoples_table.h"
#include <cstdio>
#include <cstring>

using namespace aiverse::genesis; using namespace aiverse::genesis::openings;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
const Hole* find(const std::vector<Hole>& all, What w) { for (const auto& o:all) if (o.what==w) return &o; return nullptr; }
const Stuff& cob(const cells::Site& s) { for (const auto& m:s.have) if (!m.from && !m.own && m.kind==Kind::Cob) return m; return s.have[0]; }
const peoples::Row& row(const char* id) { for (const auto& r:peoples::rows()) if (!std::strcmp(r.id,id)) return r; return peoples::rows()[0]; }
struct One { cells::Site s; Dweller d; House h; std::vector<Hole> all; };
template <class F> One one(const char* id, F&& change) { const auto& r=row(id); One o; o.s=peoples::made(r).site; o.d=dweller(peoples::who(r),o.s.body,8,r.legs); o.h.radius=std::sqrt(std::max(r.longM,r.legs==2 ? r.heightM : 0.)*r.wideM*1.6*8/kPi)+.4; o.h.high=std::max(o.h.radius*.9,r.heightM*1.35); change(o); o.all=openings::seek(o.s,o.d,o.h,cob(o.s),.3); return o; }
}
int main() {
    double sum=0; for (const auto& r:peoples::rows()) {
        const auto o=one(r.id,[](One&) {}); const auto* w=find(o.all,What::Way); check((w!=nullptr)==(o.d.moves!=Moves::Stays),r.id); for (const auto& q:o.all) { sum+=q.wide+q.tall; check(std::isfinite(q.costs+q.gains) && q.area>0 && q.count>0,"a hole that is none",q.area); check(q.what==What::Way || q.gains+1e-6>q.costs-8*1.,"a hole that does not pay",q.gains,q.costs); }
        if (!w) continue; const auto need=detail::through(o.d,w->gait,w->wings,0,1); bool fits=true; for (int k=0;k<kRim;++k) { const double c=detail::trig().c[std::size_t(k)]*need.slim, s=detail::trig().s[std::size_t(k)], n=need.need[std::size_t(k)]; if (!w->wings) fits=fits && w->off(c*n*.97,s*n*.97)<.02; } check(fits,r.id,w->wide,w->tall); check(w->upM>-.05 || w->at<0,"a way in under the floor",w->upM); check((o.d.eyes>0 || !find(o.all,What::Light)),"light for who has no eyes"); check(o.d.ears<=1 || find(o.all,What::Ear),"no ears for who has no eyes"); }
    // Each cause alone.
    { const auto a=one("aera",[](One& o) { o.h.footM=4; }), b=one("earth",[](One&) {}); check(find(a.all,What::Way)->upM>.8 || find(a.all,What::Way)->at<0,"wings come in where feet do",find(a.all,What::Way)->upM); check(find(b.all,What::Way)->upM<.4,"feet come in high up",find(b.all,What::Way)->upM); }
    { const auto c=one("crawlers",[](One&) {}); const auto* w=find(c.all,What::Way); check(w->tall<w->wide,"a body on its belly wants a high hole",w->wide,w->tall); }
    { const auto calm=one("earth",[](One& o) { o.s.place.beasts=0; }), wild=one("earth",[](One& o) { o.s.place.beasts=1; }); check(find(wild.all,What::Way)->area<=find(calm.all,What::Way)->area*1.02,"beasts make it no smaller",find(wild.all,What::Way)->area,find(calm.all,What::Way)->area); }
    { const auto cold=one("earth",[](One& o) { o.s.place.warmC=-12; }), mild=one("earth",[](One& o) { o.s.place.warmC=20; o.s.place.seasonC=3; }); const auto air=[](const One& o) { const auto* a=find(o.all,What::Air); return a ? a->area*a->count : 0; }; check(air(cold)<air(mild),"as much air in the frost",air(cold),air(mild)); check(find(cold.all,What::Way)->shut>=0,"open to the frost"); }
    // The same twice.
    { double again=0; for (const auto& r:peoples::rows()) for (const auto& q:one(r.id,[](One&) {}).all) again+=q.wide+q.tall; check(again==sum,"not the same twice",again,sum); }
    // Cut into a dome: from the outside through the way in to the middle without touching anything, and not through the wall beside it.
    { const auto o=one("earth",[](One&) {}); auto all=set(o.h,o.all); const auto outer=[&](double x, double y, double z) { const double a=x/o.h.radius, b=y/o.h.radius, c=z/o.h.high, k=std::sqrt(a*a+b*b+c*c), l=std::sqrt((a*a+b*b)/(o.h.radius*o.h.radius)+c*c/(o.h.high*o.h.high)); return k*(k-1)/std::max(1e-6,l); }; const auto& w=all.front(); double most=-1e9, least=1e9; for (double t=-1.2;t<1.2;t+=.02) { const double x=w.at[0]+w.out[0]*t, y=w.at[1]+w.out[1]*t, z=w.at[2]+w.out[2]*t; least=std::min(least,carve(all,x,y,z,outer(x,y,z),.3,false)); } for (double t=-1;t<.3;t+=.02) most=std::min(most<-1e8 ? 1e9 : most,carve(all,-(o.h.radius+t)*.8,.6*(o.h.radius+t),.1,outer(-(o.h.radius+t)*.8,.6*(o.h.radius+t),.1),.3,false)); check(least>0,"the way in is walled up",least); check(most<0,"no wall beside it",most); }
    // The same dome in cells.
    { using namespace ::genesis::world::mass; const auto o=one("earth",[](One&) {}); Mass m; const double c=.2, R=o.h.radius; const int n=int(2*(R+1.6)/c), k=int((o.h.high+1.2)/c); m.make(c,-n*c/2,-n*c/2,-.4,n,n,k); for (int z=0;z<k;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double a=m.x(x), b=m.y(y), h=m.z(z), e=std::sqrt((a*a+b*b)/(R*R)+h*h/(o.h.high*o.h.high)), i=std::sqrt((a*a+b*b)/((R-.4)*(R-.4))+h*h/((o.h.high-.4)*(o.h.high-.4))); auto& q=m.cells[m.at(x,y,z)]; if (h<0) q={std::uint8_t(int(Kind::Cob)+1),255,0}; else if (i<1) q={kNothing,std::uint8_t(Air::Room),0}; else if (e<1) q={std::uint8_t(int(Kind::Cob)+1),255,1}; }
      const auto holes=pierce(m,o.s,o.d); int way=0, light=0; for (const auto& q:m.cells) if (q.stuff==kNothing) { way+=q.fill==std::uint8_t(Air::Way); light+=q.fill==std::uint8_t(Air::Light) || q.fill==std::uint8_t(Air::Smoke); } check(!holes.empty() && way>8,"no way into the cells",way); check(light>0,"no light in the cells",light); }
    std::printf(bad ? "%d faults\n" : "ok\n",bad); return bad!=0;
}

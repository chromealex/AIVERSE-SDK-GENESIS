// Roofs over many (src/Hall.h, docs/hall.md): the net rests, its supports carry what lies on it, and how it stands follows from stuffs, bodies and storm.
//   c++ -std=c++20 -O2 tests/Hall.cpp -o hall && ./hall
#include "../tools/world/hall_check.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
static const peoples::Row& row(const char* id) { for (const auto& r:peoples::rows()) if (std::string(r.id)==id) return r; std::printf("no such people: %s\n",id); std::exit(2); }
static later::Site town(const char* id, double hands, bool engines) { const auto& r=row(id); const auto st=peoples::story(r,7); return hall::cloth(later::amid(later::site(peoples::folk(r,*st,peoples::when(r,*st,hands,engines))),7,1000)); }
int main() {
    // A pressed net on five feet under one newton on a m2: no free node is pushed anywhere, and the feet carry all of it.
    { hall::Plan p; p.feet=5; p.grip=.3; p.rise=8; p.halfM=12; const auto n=hall::rest(p); double all=0, feet=0, side=0, off=0, high=0; for (int k=0;k<hall::kNodes;++k) { const auto K=std::size_t(k); high=std::max(high,n.p[K][2]); if (n.held[K]) { feet+=n.at[K][2]; side+=n.at[K][0]; } else { all+=n.area[K]; off=std::max({off,std::fabs(n.at[K][0]),std::fabs(n.at[K][1]),std::fabs(std::fabs(n.at[K][2])-n.area[K])}); } } check(off<1e-2,"the net rests"); check(std::fabs(std::fabs(feet)/all-1)<.01,"the feet carry the load"); check(std::fabs(side)<.02*all,"no push to one side in all"); check(std::fabs(high-8)<.01,"as high as asked"); }
    // A drawn net between two heights has no top and no hollow of its own: it stays between them.
    { hall::Plan p; p.press=false; p.feet=6; p.grip=.1; p.swing=7; p.halfM=12; const auto n=hall::rest(p); bool between=true; for (const auto& q:n.p) between=between && q[2]>-1e-3 && q[2]<7+1e-3; check(between,"a drawn net stays between its anchors"); }
    const auto nox=town("nox",18,true); const auto need=hall::need(nox); const auto a=hall::live(nox,need,7,1500), b=hall::live(nox,need,7,1500); check(a.any && a.sum.hours==b.sum.hours && a.plan.halfM==b.plan.halfM,"twice the same"); check(a.sum.over<1e-6 && a.sum.gives>=1-1e-6,"all find room");
    // One search may end in a roof that folds: towns take the best of eight that the elastic skin does not refute (peoples::roofed), and at least one of them has to hold.
    { const auto r=peoples::roofed(nox,need,7,1500); const auto& q=r.asked; std::printf("of %d roofs found %d hold\n",r.tried,r.held); check(r.held>0 && q.stands && q.moves>0 && q.moves<.06,"the elastic skin holds it"); auto thin=r.kept.sum; for (auto& t:thin.t) t*=.02f; const auto w=peoples::ask(nox,r.kept.plan,thin); check(!w.stands,"a fiftieth of its thickness does not stand"); }
    // Stone cannot be drawn: with nothing but what cracks, the roof is pressed.
    { auto s=nox; std::vector<later::Stuff> weak; for (const auto& q:s.have) if (q.weak && q.kind!=fabric::Kind::Glass) weak.push_back(q); s.have=weak; s.glass=-1; s.skin=0; const auto k=hall::live(s,need,7,1500); check(!k.any || k.plan.press,"stone is pressed"); }
    // More storm, more hours. Who flies uses the height.
    { auto s=nox; s.stormMps*=1.8; const auto calm=hall::judge(nox,need,a.plan), wild=hall::judge(s,need,a.plan); check(wild.hours>calm.hours || wild.over>calm.over,"a storm costs"); }
    { const auto fly=town("aera",18,true); const auto m=hall::need(fly); const auto k=hall::live(fly,m,7,1500); check(k.any,"flyers meet too"); std::printf("flyers %.0f m high for %.0f m2, walkers %.0f for %.0f\n",k.sum.high,m.m2,a.sum.high,need.m2); double up=k.sum.high, low=a.sum.high; for (std::uint64_t e=8;e<11;++e) { up+=hall::live(fly,m,e,1500).sum.high; low+=hall::live(nox,need,e,1500).sum.high; } check(up/std::sqrt(m.m2)>1.5*low/std::sqrt(need.m2),"flyers meet under a higher roof, by the mean of four searches"); }
    // What grows is lived with only when it is closed: so many years of its ground and of idle work.
    { const auto& r=row("serpents"); const auto st=peoples::story(r,7); double y=-9900; while (y<st->until-25 && peoples::folk(r,*st,y).living<3.5) y+=50;      /* the first years in which they plant walls */ auto s=hall::cloth(later::amid(later::site(peoples::folk(r,*st,y)),7,1000)); const auto m=hall::need(s); const auto k=hall::live(s,m,7,1500); check(k.any && s.have[std::size_t(k.plan.stuff)].growsM>0 && k.sum.growsY>1 && k.sum.growsY<30,"a living hall closes in some years"); auto now=s; for (auto& q:now.have) q.growsM=0; const auto b2=hall::judge(now,m,k.plan); check(b2.growsY==0 && b2.hours<k.sum.hours,"waiting costs"); auto slow=s; for (auto& q:slow.have) q.growsM*=.5; const auto c=hall::judge(slow,m,k.plan); check(std::fabs(c.growsY-2*k.sum.growsY)<1e-9 && c.hours>k.sum.hours,"half as fast, twice as long"); std::printf("a living hall closes in %.1f years\n",k.sum.growsY); }
    std::printf(bad ? "%d failed\n" : "hall: ok\n",bad); return bad!=0;
}

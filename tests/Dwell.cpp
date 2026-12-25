// A place grows house by house (src/Dwell.h, docs/dwell.md). Nobody tells it what a village looks like, so here is asked only what must hold in any: nothing stands in
// water or in another house, water and fields draw, feet make the ways, a wall is built against somebody, the ground sets the end of growth.
//   c++ -std=c++20 -O2 -Isrc tests/Dwell.cpp -o dwell && ./dwell
#include "Dwell.h"
#include <chrono>
#include <cstdio>
#include <thread>

using namespace aiverse::genesis; using namespace aiverse::genesis::dwell;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
People folk() { People p; p.place.warmC=11; p.place.seasonC=9; p.place.rainMm=700; p.place.grow=.8; p.place.trees=.3; p.place.beasts=.2; p.mores.rival=.4; p.mores.bond=.7; p.births=.012; p.seed=5; return p; }
Life year(double, double) { Life q; q.time.stay=25; q.time.foodHours=.3; q.time.fuelHours=.1; q.time.spare=.5; q.time.patience=8; q.house.wide=9; q.house.deep=6; q.house.high=3; q.house.heads=6; q.house.hours=900; q.house.lasts=25; q.fieldM2=5000; return q; }
/// A river from west to east 120 m south of the middle; fields good for so many metres on both sides of it.
Land valley(double good) { const auto wet=[](double, double y) { return std::fabs(y+120)<9 ? 1.6 : 0.; }; return land(100,5,[](double, double y) { return .012*std::fabs(y+120); },wet,[=](double, double y) { return std::fabs(y+120)<9 ? 0 : std::fabs(y+120)<good ? .9 : 0; }); }
bool over(const Site& a, const Site& b) {      // two oblong boxes: apart if a side of one tells them apart
    const auto apart=[](const Site& s, const Site& t) { for (int e=0;e<2;++e) { const double w=s.turn+e*kPi/2, x=dmath::cos(w), y=dmath::sin(w), half=(e ? s.deep : s.wide)/2, c=dmath::cos(t.turn), z=dmath::sin(t.turn); if (std::fabs((t.x-s.x)*x+(t.y-s.y)*y)>half+std::fabs(c*x+z*y)*t.wide/2+std::fabs(-z*x+c*y)*t.deep/2-.3) return true; } return false; }; return !apart(a,b) && !apart(b,a); }
}
int main() {
    const auto start=std::chrono::steady_clock::now(); const auto rich=valley(3000), poor=valley(60); auto meek=folk(); meek.mores.rival=0; meek.place.beasts=0;
    Told a, again, small, calm; { std::thread t1([&] { a=live(rich,folk(),year,0,120); }), t2([&] { again=live(rich,folk(),year,0,120); }), t3([&] { small=live(poor,meek,year,0,120); }), t4([&] { calm=live(rich,meek,year,0,120); }); t1.join(); t2.join(); t3.join(); t4.join(); }
    check(a.years.size()==13 && a.years.back().people>a.years.front().people,"they do not grow",a.years.empty() ? 0 : a.years.back().people); check(a.sites.size()>5,"nothing is built",double(a.sites.size()));
    // The same people on the same ground come to the same place.
    { bool same=a.sites.size()==again.sites.size() && a.ways.size()==again.ways.size(); for (std::size_t i=0;same && i<a.sites.size();++i) same=a.sites[i].x==again.sites[i].x && a.sites[i].turn==again.sites[i].turn && a.sites[i].to==again.sites[i].to; check(same,"another village the second time"); }
    // In portions it is the same story.
    { const auto p=folk(); Living b(rich,p,year,0,120); int n=1; while (b.step()) ++n; check(n==13 && b.told.sites.size()==a.sites.size() && b.told.ways.size()==a.ways.size(),"another story in portions",n); }
    // A house is mended where it stands: hardly any move by a few metres.
    { int near=0, all=0; for (const auto& s:a.sites) if (s.home()) { ++all; for (const auto& t:a.sites) if (t.home() && t.from==s.to && std::hypot(t.x-s.x,t.y-s.y)<12) { ++near; break; } } check(near*5<=all,"houses that shift about",near,all); }
    // What stands, stands on dry ground, and no two at one spot in one year.
    double far=0, homes=0; for (const auto& s:a.sites) { check(std::isfinite(s.x+s.y+s.turn) && s.to>s.from-1e-9,"a house without place or years",s.x,s.from); check(std::fabs(s.y+120)>8,"a house in the river",s.x,s.y); if (s.home()) { double near=std::fabs(s.y+120); for (const auto& w:a.sites) if (w.does(Need::Water) && w.from<=s.from && w.to>s.from) near=std::min(near,std::hypot(w.x-s.x,w.y-s.y)); far+=near; ++homes; } }
    for (std::size_t i=0;i<a.sites.size();++i) for (std::size_t j=i+1;j<a.sites.size();++j) { const auto& s=a.sites[i]; const auto& t=a.sites[j]; if (std::min(s.to,t.to)-std::max(s.from,t.from)>1e-6) check(!over(s,t),"two at one spot",double(i),double(j)); }
    check(far/homes<100,"far from the river and from every well",far/homes);
    // A common place takes less than it gives, and serves more than one household.
    int shared=0; for (const auto& s:a.sites) if (!s.home()) { ++shared; check(s.saves>s.cost,"a common place that does not pay",s.saves,s.cost); check(s.users>6,"a common place for one house",s.users); } check(shared>0,"nothing in common");
    // Ways are where feet go: none is longer than the ground, and some lead out to the fields.
    { double most=0; for (const auto& w:a.ways) { check(w.passes>0 && w.width>0,"a way nobody walks",w.passes); for (const auto& p:w.line) most=std::max(most,std::max(std::fabs(double(p[0])),std::fabs(double(p[1])))); } check(most>120,"no way to the fields",most); }
    // Fields only as far as there is ground for them, and that is what ends growth.
    { double m2=0, have=0; for (const auto& f:small.fields) if (f.to>=1e9) m2+=f.m2; for (const auto& s:poor.far) for (int k=0;k<kFar;++k) have+=s[std::size_t(k)]*kPi*kFarStep*kFarStep*(2*k+1)/kSectors; check(m2<=have,"more fields than ground",m2,have); check(small.years.back().people<calm.years.back().people,"poor ground feeds as many",small.years.back().people,calm.years.back().people); }
    // Nobody to fear: no wall.
    check(calm.rings.empty(),"a wall against nobody",double(calm.rings.size())); for (const auto& r:a.rings) { check(r.saves>r.cost && !r.dry.empty(),"a wall that does not pay",r.saves,r.cost); check(!r.gates.empty(),"a wall without a gate"); }
    // They learn of others only when these come: no wall before the first raid.
    { auto p=folk(); p.seed=1; const auto b=live(rich,p,year,0,120); check(b.events.size()!=a.events.size() || b.years.back().people!=a.years.back().people,"every teller tells the same"); double raid=1e9; for (const auto& e:a.events) if (e.en.starts_with("a raid")) raid=std::min(raid,e.year); check(raid<1e9 && !a.rings.empty(),"nobody came, or nothing was learnt",raid); for (const auto& q:a.rings) check(q.from>=raid,"a wall before anybody came",q.from,raid); }
    // Those who do not stay build no village.
    { const auto o=live(rich,folk(),[](double y, double l) { auto q=year(y,l); q.time.stay=.05; q.house=House{3,3,1.6,5,8,.3}; return q; },0,50); check(o.rings.empty() && o.years.size()<=1,"wanderers who stay",double(o.years.size())); for (const auto& s:o.sites) check(s.to<=1,"a camp for years",s.to); }
    std::printf("120 years: %d people, %d houses, %d common places, %zu ways, %zu rings; poor ground %d, no fear %d; %.1f s\n",a.years.back().people,a.years.back().houses,a.years.back().shared,a.ways.size(),a.rings.size(),small.years.back().people,calm.years.back().people,std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    if (bad) return 1; std::puts("ok"); return 0;
}

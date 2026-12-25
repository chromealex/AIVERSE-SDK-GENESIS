// Trunks that are built (src/Spire.h, docs/spire.md): the frame against the handbook, a chimney that stands, and that breadth, ways and ropes answer to wind, weight, ground and what a year costs. Nobody tells it a tower.
//   c++ -std=c++20 -O2 -ffp-contract=off -Isrc tests/Spire.cpp -o spire && ./spire
#include "Spire.h"
#include "SpireShape.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::spire;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
bool near(double a, double b, double by) { return std::fabs(a-b)<=by*std::fabs(b); }
struct World { shelter::Place place; shelter::Body body; shelter::Time time; World() { place.soilM=20; place.trees=.6; time.stay=60; time.patience=25; time.haulKm=1; time.digs=1; for (auto& x:time.price) x=1e30; } World& has(Fabric f, double hours) { time.price[std::size_t(f)]=hours; return *this; } Site site() const { return {place,body,time}; } };
World bare() { World w; w.has(Fabric::Pole,.5).has(Fabric::Earth,.006).has(Fabric::Stone,.025); return w; }
World engines() { World w=bare(); w.time.hand=60; w.time.lifts=true; w.time.fuelHours=.003; w.has(Fabric::Cast,.01).has(Fabric::Iron,.2); return w; }
std::vector<Load> loads(double high) { std::vector<Load> o; for (double z=high*.5;z<=high;z+=high*.25) o.push_back({z,15000,40}); return o; }
std::vector<Spot> four(double high, double d, double heads=24) { const auto h=loads(high); return {{0,0,high,h,heads},{d,0,high,h,heads},{0,d,high,h,heads},{d,d,high,h,heads}}; }
using Force=std::vector<std::array<std::array<double,6>,detail::Frame::kCases>>;
constexpr double kRigid=1e16;
/// Matter in the closed skin of all that is of that stuff, m3.
double volume(const ::genesis::world::mass::Raised& r, Fabric f) { const auto m=r.mesh(); double v=0; for (std::size_t i=0;i+2<m.size();i+=3) if (m[i].stuff==detail::made(f)) { const auto &a=m[i].at, &b=m[i+1].at, &c=m[i+2].at; v+=(a[0]*(double(b[1])*c[2]-double(b[2])*c[1])-a[1]*(double(b[0])*c[2]-double(b[2])*c[0])+a[2]*(double(b[0])*c[1]-double(b[1])*c[0]))/6; } return v; }
}
int main() {
    // Standing in rock and pushed at its head: P L^3 / 3 E I, turned by P L^2 / 2 E I, and P L at its foot. Pulled along itself: P L / E A. The same lying aslant.
    for (const detail::Vec e:{detail::Vec{0,0,1},detail::Vec{.6,0,.8}}) { detail::Frame f; const double E=2e10, A=.03, I=2e-4, L=8, P=1000; for (int i=0;i<=4;++i) f.node({e.x*L*i/4,0,e.z*L*i/4}); f.held[0].fill(kRigid); int first=0; for (int i=0;i<4;++i) { const int b=f.beam(i,i+1,E,A,I,I,2*I); if (!i) first=b; } Force F(5); F[4][0][1]=P; F[4][1][0]=P*e.x; F[4][1][2]=P*e.z;
        check(f.solve(F),"solved"); check(near(f.u[4][0][1],P*L*L*L/3/E/I,1e-3),"bent beam",f.u[4][0][1],P*L*L*L/3/E/I); check(near(f.bears(first,0).turnA,P*L,1e-3),"moment at the foot",f.bears(first,0).turnA,P*L); check(near(f.bears(first,1).pull,P,1e-3),"pulled along",f.bears(first,1).pull,P); check(near(f.u[4][1][0]*e.x+f.u[4][1][2]*e.z,P*L/E/A,1e-2),"longer by",f.u[4][1][0]*e.x+f.u[4][1][2]*e.z,P*L/E/A); }
    // Two posts in rock under a beam that does not bend: each gives as P/2 h^3 / 12 E I, a quarter of what it would alone.
    { detail::Frame f; const double E=1e10, I=1e-4, h=5, P=2000; f.node({0,0,0}); f.node({4,0,0}); f.node({0,0,h}); f.node({4,0,h}); f.held[0].fill(kRigid); f.held[1].fill(kRigid); const int a=f.beam(0,2,E,1,I,I,I); f.beam(1,3,E,1,I,I,I); f.beam(2,3,E,1e2,1,1,1); Force F(4); F[2][0][0]=P; check(f.solve(F),"solved"); const double w=P/2*h*h*h/12/E/I; check(near(f.u[2][0][0],w,.01),"portal",f.u[2][0][0],w); check(near(f.bears(a,0).turnA,P*h/4,.01),"portal's foot",f.bears(a,0).turnA,P*h/4); }
    // Of two circles that touch nothing is shared, of one within the other all of it, of two alike a radius apart .391.
    check(detail::shares(1,1,2.1)==0 && detail::shares(1,3,1)==1 && near(detail::shares(1,1,1),.391,.01),"circles",detail::shares(1,1,1),.391);
    // A chimney that stands in Eregli (METU, 11511/28051): 151 m, 11.3 m wide below and 5.0 above, walls .22 to .96. Ours has no steel in it, so it may be up to two thirds wider.
    { World w; w.has(Fabric::Cast,.01); w.place.stormMps=30; const auto o=raise(w.site(),{},151,{},4.57); check(o.stands() && 2*o.at[0].r>9 && 2*o.at[0].r<19,"chimney below",2*o.at[0].r,11.3); check(2*o.r(151)>4.5 && 2*o.r(151)<6,"chimney above",2*o.r(151),5.03); check(o.at[0].wall>.08 && o.at[0].wall<.7,"chimney wall",o.at[0].wall,.55); }
    // The higher the wider at the ground, by nothing that was said; more of storm, of weight and of dear hours tell too.
    const auto w=bare(); const auto s=w.site(); double was=0; for (double high:{10.,20.,40.}) { const auto o=raise(s,{{high,20000,40}},high); check(o.stands() && o.at[0].r>was,"wider the higher",o.at[0].r,was); check(o.at[0].r>=o.at[kLevels].r*1.2,"narrower above",o.at[0].r,o.at[kLevels].r); was=o.at[0].r; }
    { auto v=w; v.place.stormMps=45; const auto a=raise(s,loads(20),20), b=raise(v.site(),loads(20),20); check(b.hours>a.hours*1.05,"storm costs",b.hours,a.hours); }
    { World nothing; check(raise(nothing.site(),loads(20),20).no==No::Stuff,"nothing to build with"); nothing.time.price.fill(0); check(raise(nothing.site(),loads(20),20).no==No::Stuff,"prices nobody told are not free"); }
    // Two that see each other: a way high up spares the climb and is there; who flies needs none.
    { const auto a=stand(s,four(20,8)); check(a.stands() && a.year<a.alone,"together pays",a.year,a.alone); int ways=0; for (const auto& b:a.bonds) ways+=b.how==Tie::Way; check(ways>0 && a.saves>0,"ways",ways,a.saves); Wish fly; fly.climbHoursM=0; const auto b=stand(s,four(20,8),fly); check(b.stands() && b.saves==0 && b.year<=b.alone,"who flies",b.saves,b.year); int over=0; for (const auto& t:b.bonds) over+=t.how==Tie::Way; check(over<ways || over==0,"fewer ways for who flies",over,ways); }
    // Far apart they are as alone; the same again is the same.
    { const auto a=stand(s,four(10,300)); check(a.bonds.empty() && near(a.year,a.alone,.005),"far apart",a.year,a.alone); const auto b=stand(s,four(20,12)), c=stand(s,four(20,12)); check(b.year==c.year && b.bonds.size()==c.bonds.size(),"again the same",b.year,c.year); }
    // Unlike ones hold each other too, and what hangs on them keeps its room.
    { const auto v=engines(); std::vector<Spot> unlike; double x=0; for (double high:{30.,18.,24.}) { auto h=loads(high); for (auto& l:h) l.reachM=4; unlike.push_back({x,x*.3,high,h,24}); x+=14; } const auto a=stand(v.site(),unlike); check(a.stands() && a.year<a.alone && !a.bonds.empty(),"unlike heights",a.year,a.alone); for (const auto& l:unlike[1].hangs) check(a.all[0].r(l.z)+a.all[1].r(l.z)+4<=std::hypot(14,4.2)+1e-6,"room for what hangs",l.z); auto tight=unlike; for (auto& q:tight) { q.x*=.4; q.y*=.4; } check(!stand(v.site(),tight).stands(),"no room at all"); }
    // What is slim between ropes must not bow out: Euler, by its walls.
    { const auto v=engines(); const auto a=stand(v.site(),four(60,16)); for (const auto& o:a.all) check(o.holds<=1.0001,"holds",o.holds); }
    // Dear ground makes them go higher and closer.
    { const auto v=engines(); Ask cheap, dear; cheap.landHours=.05; dear.landHours=12; const auto a=heights(v.site(),{},cheap), b=heights(v.site(),{},dear); check(a.stands() && b.stands() && b.over>a.over && b.m2<a.m2,"dear ground",b.high,a.high); std::printf("cheap ground: %d over each other, %.0f m high, %.1f m2 a head; dear: %d, %.0f m, %.1f m2\n",a.over,a.high,a.m2,b.over,b.high,b.m2);
      const auto r=shape(b.group,b.hangs); check(r.good() && !r.empty(),"shape"); }
    // The shape is as high as told and has as much matter in it as was reckoned.
    { const std::vector<Spot> one{{0,0,20,loads(20)}}; const auto a=stand(s,one); const auto r=shape(a,one); check(r.good() && r.leaves.size()<::genesis::world::mass::Raised::kMost,"good shape"); float top=0; for (const auto& l:r.leaves) for (const auto& p:l.cap) top=std::max(top,p[2]); check(near(top,20,1e-3),"as high as told",top,20); const double kg=volume(r,a.all[0].stuff)*shelter::matter(int(a.all[0].stuff)).dense; check(near(kg,a.all[0].kg,.05),"as heavy as told",kg,a.all[0].kg); }
    std::puts(bad ? "spire: FAILED" : "spire: ok"); return bad ? 1 : 0;
}

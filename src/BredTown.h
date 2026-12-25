#pragma once
// GENESIS, what becomes of walls that came about by themselves (Bred.h) when a people goes on living there.
//
//   const auto h=bred::hill(site,house,{},seed);                  // stone that settles outlives who made it: the young build where a year costs least, beside the old or upon it
//   const auto l=bred::line(site,thread,60,.1,400);               // a thread from edge to edge: how thick, how heavy, how much work, how far it could go at all
//   const auto w=bred::web(site,thread,edges,house,heads);        // houses hung between edges, and the threads they walk along
//
// Nobody is told to build on top or to hang anything. Ground that others live off, the way and the climb decide the first; danger and damp below, ground that is not taken up (Site::landHours), the climb and the thread the second.
// Rough: a hill of one kind of house; threads in still air and in a steady storm, no swinging; edges are held to bear what the thread bears. No engine, no files.
#include "Bred.h"
#include "Grove.h"

namespace aiverse::genesis::bred {

/// How a town goes on. people: they stop growing in number there; growth: share a year; landHours: a year for a m2 of ground; workM: how far they go to work beside the way through the town.
struct Going { double founders=60, people=3000, growth=.004, years=3000, landHours=.6; int step=20; };
struct Home { int x=0, y=0; double z=0, born=0; bool lived=true; };
struct Hill { double cell=0, high=0; int n=0; std::vector<float> top; std::vector<Home> homes; double highM=0, wideM=0, heads=0, layers=0, load=0; };      // top: m over the ground, of what stands there now; load: at the foot against strength; layers: of houses, the most

/// The young of a town need houses. One goes where a year of it costs least: on bare ground, or on an old house that nobody lives in any more and that is filled up.
// GIVEN(outlives): a house is left when it is as old as its wall lasts, at most eight lives of its people; half an hour to fill a cubic metre; two thirds of a filled house is matter. By the houses themselves.
inline Hill hill(const Site& s, const Found& f, const Going& go, std::uint64_t seed) {
    Hill o; detail::Luck luck{seed}; const auto& p=s.place; const auto& B=s.body; const auto& t=s.time; const double R=f.house.bow(), each=std::max(1.,f.verdict.sleepers), lasts=std::min(f.way.lasts,8*B.lifeYears); o.cell=2*R+1; double high=.5; for (const auto& l:f.house.s.lobes) high=std::max(high,l.high); if (f.house.s.coil.mouth>0) high=std::max(high,1.75*f.house.s.coil.mouth); o.high=high;
    const int n=o.n=2*int(std::ceil(1.6*std::sqrt(go.people/each)))+15; o.top.assign(std::size_t(n*n),0); std::vector<int> on(std::size_t(n*n),-1), layer(std::size_t(n*n),0); const double area=o.cell*o.cell, g=p.gravity, stone=f.kg*g/(75*.25*3600);
    const auto cost=[&](int x, int y) { const int i=y*n+x; if (on[std::size_t(i)]>=0 && o.homes[std::size_t(on[std::size_t(i)])].lived) return 1e18; const double z=o.top[std::size_t(i)], far=std::hypot(x-n/2,y-n/2)*o.cell; double most=0; for (int d=0;d<4;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3); if (X>=0 && Y>=0 && X<n && Y<n) most=std::max(most,double(o.top[std::size_t(Y*n+X)])); } if (z>most+1.2*high) return 1e18;      // no way up
        if (1.5*(z+high)*.67*f.way.dense*g>f.way.press) return 1e18;      // the oldest at the bottom carry all
        const double trips=8*365*each, walk=trips*2*far/(B.walkMps*3600)*t.hand*.25, climb=trips*1.3*B.kg*g*z/(75*3600)*t.hand, up=(stone*(z+.3*far))*t.byHand(.7)/lasts, ready=(z>0 ? .5*area*high*.3 : 0)*t.byHand(.7)/lasts; return walk+climb+up+ready+(z>0 ? 0 : go.landHours*area*t.hand); };      // GIVEN(errands): a quarter of the ways out and in lead through the whole town
    for (double year=0;year<=go.years;year+=go.step) {
        double lived=0; for (auto& h:o.homes) { if (h.lived && year-h.born>lasts*(.8+.4*luck())) h.lived=false; lived+=h.lived; }
        const double heads=go.people/(1+(go.people/go.founders-1)*dmath::exp(-go.growth*year)); o.heads=heads; for (int k=int(std::ceil(heads/each)-lived);k>0;--k) { double best=1e17; int at=-1; for (int y=1;y<n-1;++y) for (int x=1;x<n-1;++x) { const double c=cost(x,y)*(1+.05*luck()); if (c<best) { best=c; at=y*n+x; } } if (at<0) break; const auto A=std::size_t(at); on[A]=int(o.homes.size()); o.homes.push_back({at%n,at/n,o.top[A],year,true}); o.top[A]=float(o.top[A]+high); ++layer[A]; } }
    int x0=n, x1=0; for (int i=0;i<n*n;++i) if (o.top[std::size_t(i)]>0) { x0=std::min(x0,i%n); x1=std::max(x1,i%n); o.highM=std::max(o.highM,double(o.top[std::size_t(i)])); o.layers=std::max(o.layers,double(layer[std::size_t(i)])); } o.wideM=std::max(0,x1-x0+1)*o.cell; o.load=1.5*o.highM*.67*f.way.dense*g/f.way.press; return o;
}

// ---- Threads ---------------------------------------------------------------------------------------------------------------------------------------------------

/// A thread to hang things on. pull: Pa it is trusted with.
struct Thread { double dense=1300, pull=2.9e8, hoursKg=20, lasts=8; bool there=false; };
/// Silk of the spinners or of their own bodies, if they have either: orb weavers' breaks at 0.88 GPa, the best known at 1.65 (Agnarsson and others, 2010); a third of the first is trusted.
// GIVEN(threads): twelve hours to reel and lay a kilogram of rope, beside what the silk costs; eight years in sun and rain. By their spinning (Goods.h).
inline Thread thread(const Site& s, const Nature& n) { Thread o; for (const auto& w:kinds(s,n)) if (w.can() && (w.come==Come::Cocoon || w.come==Come::Silk)) { const double h=w.hoursKg+12; if (!o.there || h<o.hoursKg) o.hoursKg=h; o.there=true; } return o; }
struct Line { double longM=0, sagM=0, m2=0, kg=0, hours=0, pullN=0, mostM=0; bool can() const { return m2>0; } };      // m2: across; hours: to make and string; mostM: at that sag it could go no farther, for its own weight
/// A thread over `far` metres that sags by a share of that, with N on every metre, or N in its middle.
inline Line line(const Site& s, const Thread& t, double far, double sag, double each, double middle=0) {
    Line o; const double g=s.place.gravity, steep=std::sqrt(1+16*sag*sag), own=t.dense*g*far*steep/(8*sag)/t.pull; o.longM=far; o.sagM=sag*far; o.mostM=far/own; if (!t.there || own>=.9) return o; const double storm=.5*s.place.airDense*s.place.stormMps*s.place.stormMps*1.2; double A=1e-6;
    // The storm leans on it by its width, and that grows with its strength: round and round till it holds.
    for (int k=0;k<30;++k) { const double wind=storm*std::sqrt(4*A/kPi), load=std::hypot(each+t.dense*g*A,wind); o.pullN=(load*far/(8*sag)+middle/(4*sag))*steep; A=o.pullN/t.pull; } o.m2=A; o.kg=t.dense*A*far*(1+8./3*sag*sag); o.hours=(o.kg*t.hoursKg)*s.time.byHand(.6)+(4+.1*far)*s.time.byHand(.7); return o; }      // GIVEN(strings): four hours and one for ten metres to bring it over

struct Edge { double x=0, y=0, z=0; };                          // where a thread can be made fast
struct Hung { Edge at; int a=0, b=0; Line line; };              // a house in the middle of the thread from edge a to edge b
struct Path { int a=0, b=0; Line line; };                       // a, b: houses, and after them the edges
struct Web { std::vector<Hung> houses; std::vector<Path> paths; double kg=0, hours=0, net=0; };      // net: hours a year against the same house on the ground
/// Hours a year a head gains by living `h` over the ground and `down` under the edge one comes from: danger and damp left below, the climb and the falls. mover: how their body gets about (Grove.h).
inline double aloft(const Site& s, const grove::Mover& m, double h, double down) {
    const grove::Stand none; const std::vector<grove::Beast> beasts; const grove::Where w{s.place,s.body,s.time,none,m,beasts}; const auto& p=s.place; const auto& b=s.body; const auto& t=s.time;
    const double danger=p.beasts*(b.fire ? .6 : 1)*.004*b.lifeYears*.5*kHours*.35*.3*t.hand*(t.people>400 ? .35 : 1), damp=26*ramp(300,1800,p.rainMm)*std::min(t.hand,4.); return danger*(1-grove::reached(beasts,p,none,h))+damp*grove::soft(h/2.5)-grove::climbs(w,down)-grove::fallen(w,h); }      // as grove::perch()
/// Houses hung between edges, as many as pay, up to what `heads` need; then threads to walk on, the fewest that join all and lead to an edge. under: the ground below a place.
template<class Under> Web web(const Site& s, const Thread& t, const std::vector<Edge>& edges, const Found& f, double heads, const grove::Mover& m, Under&& under) {
    Web o; if (!t.there) return o; const double each=std::max(1.,f.verdict.sleepers), R=f.house.bow(), G=s.place.gravity, weigh=(f.kg+each*(s.body.kg+100))*G*1.5; double high=0; for (const auto& l:f.house.s.lobes) high=std::max(high,l.high);      // GIVEN(goods): a hundredweight of goods a head, half as much again for swinging
    struct Try { double net; Hung h; }; std::vector<Try> all; for (int a=0;a<int(edges.size());++a) for (int b=a+1;b<int(edges.size());++b) { const auto &A=edges[std::size_t(a)], &B=edges[std::size_t(b)]; const double far=std::sqrt((A.x-B.x)*(A.x-B.x)+(A.y-B.y)*(A.y-B.y)); if (far<2.5*R || std::fabs(A.z-B.z)>.4*far) continue;
        for (double sag:{.08,.15,.25}) { Hung h; h.a=a; h.b=b; h.line=line(s,t,far,sag,0,weigh); if (!h.line.can()) continue; h.at={(A.x+B.x)/2,(A.y+B.y)/2,(A.z+B.z)/2-h.line.sagM-high}; const double clear=h.at.z-under(h.at.x,h.at.y); if (clear<1) continue; all.push_back({aloft(s,m,clear,std::max(A.z,B.z)-h.at.z)*each+s.landHours*4*R*R*s.time.hand-h.line.hours*(1/t.lasts+.5/std::max(s.time.patience,1.)),h}); } }
    std::stable_sort(all.begin(),all.end(),[](const Try& a, const Try& b) { return a.net>b.net; }); for (const auto& q:all) { if (q.net<=0 || double(o.houses.size())*each>=heads) break; bool free=true; for (const auto& h:o.houses) free=free && std::hypot(std::hypot(h.at.x-q.h.at.x,h.at.y-q.h.at.y),h.at.z-q.h.at.z)>2*R+1; if (!free) continue; o.houses.push_back(q.h); o.net+=q.net; o.kg+=q.h.line.kg; o.hours+=q.h.line.hours; }
    // One of them in every two metres of the way, on three threads and a net between them.
    const int H=int(o.houses.size()), N=H+int(edges.size()); const auto where=[&](int i) { return i<H ? o.houses[std::size_t(i)].at : edges[std::size_t(i-H)]; }; std::vector<int> root(static_cast<std::size_t>(N)); for (int i=0;i<N;++i) root[std::size_t(i)]=i<H ? i : H; const auto top=[&](int i) { while (root[std::size_t(i)]!=i) i=root[std::size_t(i)]; return i; };      // all edges are one: from there they walk on rock
    std::vector<std::pair<double,Path>> row; for (int i=0;i<H;++i) for (int j=i+1;j<N;++j) { const auto A=where(i), B=where(j); const double far=std::hypot(A.x-B.x,A.y-B.y); if (far<.5 || (m.flies() ? true : std::fabs(A.z-B.z)>1.2*far)) continue; Path q; q.a=i; q.b=j; q.line=line(s,t,far,.08,s.body.kg*G/2*1.5+6*G); if (q.line.can()) row.push_back({q.line.hours*(1+std::fabs(A.z-B.z)/far),q}); }
    std::stable_sort(row.begin(),row.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); for (const auto& [h,q]:row) { const int a=top(q.a), b=top(q.b); if (a==b) continue; root[std::size_t(std::max(a,b))]=std::min(a,b); o.paths.push_back(q); o.kg+=q.line.kg; o.hours+=q.line.hours; o.net-=q.line.hours*(1/t.lasts+.5/std::max(s.time.patience,1.)); }
    if (o.net<=0) return Web{}; return o;
}
} // namespace aiverse::genesis::bred

#pragma once
// The common streets of a large town (docs/folk-houses.md): src/Nation.h tells only where a district lies, how full it is and what it lives on; here it gets its streets and
// its houses. Every district is a cell of one net that never changes, so the same street is there in every year; a house comes when the district is full enough for it,
// stays where it is and is built anew, each in its own year, when a new age has come. So old houses stand between new ones for a century. No renderer.
//
//   cell(number)                     the corners of a district, metres of the town, against the clock
//   streets(town, year)              ways between the cells
//   fill(town, district, year, free) plots of the houses that stand in a year
#include "AbodePlan.h"

namespace genesis::world::abode {

using Spot2=std::array<double,2>;
/// Middle of the district with this number, 1 and up: a spiral of even density round the old town. The same net as in src/Nation.h.
inline Spot2 net(std::uint32_t number) { const double r=150+130*.52*std::sqrt(double(number)), a=number*2.399963229728653; return {r*std::sin(a),r*std::cos(a)}; }
struct Cell { std::vector<Spot2> line; std::vector<std::uint32_t> beyond; };       // beyond: the district over the side that starts at the corner; 0: none
inline Cell cell(std::uint32_t number) {
    const auto c=net(number); constexpr double R=84; Cell o; for (int i=0;i<4;++i) { o.line.push_back({c[0]+R*(i==0 || i==3 ? 1 : -1),c[1]+R*(i<2 ? 1 : -1)}); o.beyond.push_back(0); }
    const auto cut=[&](Spot2 at, Spot2 n, std::uint32_t who) { std::vector<Spot2> p; std::vector<std::uint32_t> b; const std::size_t m=o.line.size(); for (std::size_t i=0;i<m;++i) { const auto a=o.line[i], q=o.line[(i+1)%m]; const double da=(a[0]-at[0])*n[0]+(a[1]-at[1])*n[1], dq=(q[0]-at[0])*n[0]+(q[1]-at[1])*n[1]; const double t=da/(da-dq); const Spot2 x{a[0]+(q[0]-a[0])*t,a[1]+(q[1]-a[1])*t}; if (da<=0) { p.push_back(a); b.push_back(o.beyond[i]); if (dq>0) { p.push_back(x); b.push_back(who); } } else if (dq<=0) { p.push_back(x); b.push_back(o.beyond[i]); } } o.line=std::move(p); o.beyond=std::move(b); };
    const double q=std::sqrt(double(number)); const auto lo=std::uint32_t(std::max(1.,(q-2.7)*(q-2.7)*(q>2.7))), hi=std::uint32_t((q+2.7)*(q+2.7))+1; for (std::uint32_t j=lo;j<=hi;++j) { if (j==number) continue; const auto k=net(j); const double dx=k[0]-c[0], dy=k[1]-c[1], l=std::hypot(dx,dy); if (l<2*R*1.42) cut({c[0]+dx/2,c[1]+dy/2},{dx/l,dy/l},j); }
    const double r=std::hypot(c[0],c[1]); if (number<14) cut({c[0]*(r-58)/r,c[1]*(r-58)/r},{-c[0]/r,-c[1]/r},0); return o;
}
/// The blocks of a district whose people lay straight streets: its cell cut in four by two lanes that cross; whole: one block. beyond of a block: 1 where a side looks on a lane.
inline std::array<Spot2,4> lanes(const Cell& c) {      // from, to; from, to: along the longest side and across it
    std::size_t far=0; double best=-1; const std::size_t n=c.line.size(); Spot2 mid{0,0}; for (std::size_t i=0;i<n;++i) { const auto &a=c.line[i], &b=c.line[(i+1)%n]; mid[0]+=a[0]/n; mid[1]+=a[1]/n; if (const double l=std::hypot(b[0]-a[0],b[1]-a[1]); l>best) { best=l; far=i; } } const auto &a=c.line[far], &b=c.line[(far+1)%n]; const Spot2 x{(b[0]-a[0])/best,(b[1]-a[1])/best}; std::array<Spot2,4> o{};
    for (int k=0;k<2;++k) { const Spot2 w=k ? Spot2{-x[1],x[0]} : x; double lo=-1e9, hi=1e9; for (std::size_t i=0;i<n;++i) { const auto &p=c.line[i], &q=c.line[(i+1)%n]; const double nx=q[1]-p[1], ny=p[0]-q[0], d=nx*w[0]+ny*w[1], s=nx*(p[0]-mid[0])+ny*(p[1]-mid[1]); if (std::fabs(d)<1e-9) continue; if (d>0) hi=std::min(hi,s/d); else lo=std::max(lo,s/d); } o[std::size_t(k*2)]={mid[0]+w[0]*lo,mid[1]+w[1]*lo}; o[std::size_t(k*2+1)]={mid[0]+w[0]*hi,mid[1]+w[1]*hi}; } return o;
}
inline std::vector<Cell> quarters(std::uint32_t number, bool whole=false) {
    auto c=cell(number); if (c.line.size()<3) return {}; for (auto& b:c.beyond) b=0; if (whole) return {c}; const auto l=lanes(c); std::vector<Cell> now{c}; for (int k=0;k<2;++k) { const auto a=l[std::size_t(k*2)], b=l[std::size_t(k*2+1)]; const double nx=-(b[1]-a[1]), ny=b[0]-a[0]; std::vector<Cell> next; for (const auto& e:now) for (int g:{-1,1}) { Cell o; const std::size_t m=e.line.size(); for (std::size_t i=0;i<m;++i) { const auto p=e.line[i], q=e.line[(i+1)%m]; const double dp=g*((p[0]-a[0])*nx+(p[1]-a[1])*ny), dq=g*((q[0]-a[0])*nx+(q[1]-a[1])*ny), t=dp/(dp-dq); const Spot2 x{p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t}; if (dp<=0) { o.line.push_back(p); o.beyond.push_back(e.beyond[i]); if (dq>0) { o.line.push_back(x); o.beyond.push_back(1); } } else if (dq<=0) { o.line.push_back(x); o.beyond.push_back(e.beyond[i]); } } if (o.line.size()>2) next.push_back(std::move(o)); } now=std::move(next); } return now;
}
/// The age a lot has reached: a new one comes to it some time in the hundred years after it has come to the people.
inline Era reached(const Town& t, std::uint64_t lot, double year, double& built) { int e=1; built=-1e9; for (int i=1;i<9;++i) { const double from=t.since[std::size_t(i)]+(t.since[std::size_t(i)]<-1e8 ? 0 : (i>=int(Era::Machine) ? 110 : 60)*chance(lot,unsigned(70+i))); if (from<=year) { e=i; built=from; } } return Era(e); }

/// Do two houses stand in each other? Half a metre is forgiven.
inline bool clash(const Plot& a, const Plot& b) {
    const double dx=b.x-a.x, dy=b.y-a.y; const std::array<double,2> h[2]{{a.depth/2-.25,a.width/2-.25},{b.depth/2-.25,b.width/2-.25}}; const double turn[2]{a.heading,b.heading}; for (int i=0;i<2;++i) for (int k=0;k<2;++k) { const double t=turn[i]+k*planet::kPi/2, cx=std::cos(t), cy=std::sin(t); double reach=0; for (int j=0;j<2;++j) reach+=std::fabs(std::cos(turn[j]-t))*h[j][0]+std::fabs(std::sin(turn[j]-t))*h[j][1]; if (std::fabs(dx*cx+dy*cy)>=reach) return false; } return true;
}
/// Ways between the cells of all districts, each drawn once. As wide and as well made as the age.
inline void streets(const Town& t, double year, std::vector<Way>& out, bool straight=false) {      // straight: with corners and made of stone, by who lays them as on Earth
    std::vector<std::uint32_t> here; for (const auto& d:t.districts) if (d.built<=year) here.push_back(d.number); std::sort(here.begin(),here.end());
    for (const auto& d:t.districts) { if (d.built>year || !d.number) continue; const auto c=cell(d.number); const double r=std::hypot(d.x,d.y); for (std::size_t i=0;i<c.line.size();++i) { const auto b=c.beyond[i]; if (b && b<d.number && std::binary_search(here.begin(),here.end(),b)) continue; Way w; w.built=d.built; w.gone=d.gone; const auto &p=c.line[i], &q=c.line[(i+1)%c.line.size()]; if (std::hypot(p[0]-q[0],p[1]-q[1])<3) continue; const bool main=chance(std::min(b ? b : d.number,d.number)*7ull,3)<.28 || r<320; w.grade=!straight ? 1 : t.era>=Era::Electric ? 3 : t.era>=Era::Metal ? 2 : 1; w.width=t.era>=Era::Electric ? (main ? 9.5 : 6.5) : t.era>=Era::Machine ? (main ? 8 : 5.5) : main ? 5 : 3.4; if (straight) { w.line={p,q}; out.push_back(std::move(w)); continue; } const double L=std::hypot(q[0]-p[0],q[1]-p[1]); const auto k=std::uint64_t(b ? std::min(b,d.number) : d.number)*4096+(b ? std::max(b,d.number) : i); const double g=(chance(k,8)-.5)*.34*L; for (int j=0;j<=6;++j) { const double c=j/6., s=std::sin(planet::kPi*c)*g+std::sin(2*planet::kPi*c)*g*.5; w.line.push_back({p[0]+(q[0]-p[0])*c-(q[1]-p[1])/L*s,p[1]+(q[1]-p[1])*c+(q[0]-p[0])/L*s}); } out.push_back(std::move(w)); }
        if (straight && !(t.era>=Era::Machine && (d.use==District::Use::Works || d.use==District::Use::Port))) { const auto l=lanes(c); for (int k=0;k<2;++k) { Way w; w.built=d.built; w.gone=d.gone; w.grade=t.era>=Era::Electric ? 3 : t.era>=Era::Metal ? 2 : 1; w.width=t.era>=Era::Machine ? 3.8 : 2.8; w.line={l[std::size_t(k*2)],l[std::size_t(k*2+1)]}; out.push_back(std::move(w)); } } }
}
/// The houses of a district: one great growth that holds most of its people, as high as the age and the nearness of the middle make it, and small houses round it where
/// there is room. free(x, y, half): nothing older stands there and the ground is dry; size: bodies of the people against 1.7 m; reach: how high they build against us.
inline void fill(const Town& t, const District& d, double year, double size, double reach, const std::function<bool(double,double,double)>& free, std::vector<Plot>& out) {
    if (year<d.built || !d.number) return; using Use=District::Use; const double u=std::clamp(size,.6,1.6); const std::size_t first=out.size(); const std::uint64_t base=1ull<<63|(t.id&0xffffull)<<32|std::uint64_t(d.number&0xffffu)<<16; double built; const Era e=reached(t,base,year,built); const double luck=chance(base,1), core=std::exp(-std::pow(std::hypot(d.x,d.y)/std::max(t.radius*.55,500.),2.)); double rooms=0;
    const auto put=[&](std::uint64_t lot, Kind kind, double x, double y, double turn, double w, double deep, double when, double room) { if (!free(x,y,kind==Kind::Home ? w*.5 : 26)) return; Plot p; p.id=base|lot<<4|std::uint64_t(e); p.kind=kind; p.x=x; p.y=y; p.heading=turn; p.width=w; p.depth=deep; p.era=int(e); p.seed=unsigned(base>>16); p.wealth=.3+.5*core; p.built=std::max(when,d.built); p.gone=d.gone; p.progress=std::clamp((year-p.built)/4,.05,1.); p.beds=int(room); rooms+=room; out.push_back(p); };
    static constexpr double tall[]{16,20,34,52,74,96,112,126,140}; const double high=std::round(tall[int(e)]*reach*(.55+1.25*core)*(.75+.5*luck)/8)*8, R=52;
    if (d.density>.2) put(1,d.use==Use::Craft && luck<.8 ? Kind::Market : d.use==Use::Middle ? Kind::Hall : Kind::Workshop,d.x,d.y,2*planet::kPi*chance(base,2),2*R,std::max(high,16.),built,high*high*.4+100);
    const int n=e<Era::Machine ? 26 : 13; for (int i=0;i<n;++i) { const auto lot=std::uint64_t(i+2); if (chance(base+lot,3)>d.density*1.05) continue; const double a=2*planet::kPi*(i+.6*chance(base+lot,4))/n, r=(e<Era::Machine && i%2 ? 47 : 56)+5*chance(base+lot,5), w=(6.5+3*chance(base+lot,6))*u; put(lot,Kind::Home,d.x+r*std::cos(a),d.y+r*std::sin(a),a+(chance(base+lot,7)-.5),w,w,d.built,12); }
    if (rooms>0) { const double k=d.population*1.02/rooms; for (std::size_t i=first;i<out.size();++i) out[i].beds=int(std::ceil(out[i].beds*k)); }
}
} // namespace genesis::world::abode

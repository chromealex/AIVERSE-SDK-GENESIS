#pragma once
// From the history of a people (src/Nation.h) to what Abodes.h draws: towns with every house, the streets of their districts and the houses in them. No renderer.
//   const auto t=abode::town(h,land,i,year,size)      one town of a history h as it stands in a year; false in `ok` when nobody has lived there
#include "AbodeStreets.h"
#include "../../src/Nation.h"
#include <unordered_map>

namespace genesis::world::abode {
namespace nation=aiverse::genesis::nation;

inline Folk folk(const nation::History& h) { const auto& t=h.folk; Folk f; f.tall=std::clamp(t.heightM,.5,3.); f.wide=.30*t.heightM*t.girth; f.seed=unsigned(t.seed^t.seed>>32); f.fire=t.fire; constexpr Manner of[]{Manner::Mound,Manner::Grown,Manner::Needle,Manner::Frozen,Manner::Carved,Manner::Reef,Manner::Built}; f.way=int(t.hive ? Manner::Hive : of[int(h.ways.craft)]); return f; }
/// The same people at one of its places: who grows houses and has a wood there lives up in its trees, who builds of earth only where it is thick.
inline Folk folk(const nation::History& h, const nation::Stock& s) { Folk f=folk(h); if (!h.folk.hive && s.wood>(h.ways.craft==nation::Craft::Grown ? .2 : .45) && (h.ways.craft==nation::Craft::Grown || h.ways.craft==nation::Craft::Cast)) f.way=int(Manner::Canopy); return f; }
/// Stuffs of src/Nation.h that have come after AbodePlan.h was written lend their colours from the nearest it knows.
inline Material stuff(nation::Material m) { constexpr Material of[]{Material::Hide,Material::Wood,Material::Clay,Material::Stone,Material::Ice,Material::Metal,Material::Clay,Material::Wood,Material::Hide,Material::Stone,Material::Metal}; return of[int(m)]; }
inline constexpr double kWhole=14000;       // metres to which the city over all the land is drawn round a place in it
/// Heads on a km2 whose floor stands in the middle of a town of so many people, on a piece as wide as the pattern of AbodeTall.h; cityFor() there takes the city that comes nearest. Out of ten towns
/// of src/Metro.h between 1.4 and 33 millions with ground enough round them, good to a third (tools/world/metro_middle.py, docs/tall.md): a town grows outward as well, so its middle fills slowly.
inline double middleOf(double people) { return .2479*std::pow(std::max(people,1.),.968)/38.94; }
// GIVEN(verna-people): how many live in her greatest city. The history of her people that feeds itself has 23 millions from the year 200 to 2400, so one number does; crowd() of that history is to say it here.
inline constexpr double kGreatest=23e6;
/// Radians from north towards east, as src/Nation.h counts, to those from the east against the clock.
inline double turned(double heading) { return planet::kPi/2-heading; }
inline bool town(const nation::History& h, const nation::Land& land, std::size_t index, double year, Town& out, bool lots=true) {      // lots: false: the districts get their streets only, whoever builds there finds a place (Lots.h)
    nation::Town n; if (!nation::plan(h,land,index,year,n)) return false; Town t; t.id=n.id; t.up={n.dir.x,n.dir.y,n.dir.z}; t.radius=n.radius; t.population=n.population; t.power=n.power; t.material=stuff(n.material); t.era=Era(std::min(int(h.era(std::min(year,n.ended))),int(Era::Ships))); t.seed=unsigned(n.id*2654435761u); t.version=n.version; for (int i=0;i<9;++i) t.since[std::size_t(i)]=h.since[std::size_t(i)];
    // A people whose city lies over all its land has no towns of its own any more: the middle of the old one is a place in it, and the city is counted by AbodeCarpet.h, AbodeWhole.h.
    if (h.era(year)==nation::Era::Whole && year<n.ended) { t.whole=kWhole; t.dense=middleOf(kGreatest); t.radius=600; out=std::move(t); return true; }
    const double u=std::clamp(h.folk.heightM/1.7,.5,1.6); double far=0;
    for (const auto& d:n.districts) { District q; const int slot=int(d.id>>11&1023u)-512, times=int(d.id&2047u); q.id=d.id; q.number=std::uint32_t(times*512+slot); q.x=d.x; q.y=d.z; q.radius=d.radius; q.density=d.density; q.population=d.population; q.jobs=d.jobs; q.built=d.built; q.gone=d.gone; using K=nation::Kind; q.use=d.kind==K::Workshop ? District::Use::Craft : d.kind==K::Factory ? District::Use::Works : d.kind==K::Dock ? District::Use::Port : d.kind==K::Hall ? District::Use::Middle : District::Use::Homes;
        if (const auto c=net(q.number); std::hypot(c[0]-q.x,c[1]-q.y)>1) continue; far=std::max(far,std::hypot(q.x,q.y)+90); t.districts.push_back(q); }
    std::vector<Cell> cells; for (const auto& d:t.districts) if (std::hypot(d.x,d.y)<460) cells.push_back(cell(d.number)); const auto inside=[&](double x, double y) { for (const auto& c:cells) { bool in=!c.line.empty(); for (std::size_t i=0;i<c.line.size() && in;++i) { const auto &a=c.line[i], &b=c.line[(i+1)%c.line.size()]; in=(b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0])>=0; } if (in) return true; } return false; };
    for (const auto& p:n.plots) { if (int(p.kind)>=int(Kind::Count)) continue; if (p.kind==nation::Kind::Field && inside(p.x,p.z)) continue; Plot q; q.id=p.id; q.kind=Kind(int(p.kind)); q.x=p.x; q.y=p.z; q.heading=turned(p.heading); q.width=p.width; q.depth=p.depth; q.storeys=p.storeys; q.built=p.built; q.gone=p.gone>=nation::kNever ? 1e9 : p.gone; q.progress=p.progress; q.wealth=p.wealth; q.seed=p.seed; q.material=int(stuff(p.material)); q.era=int(h.era(p.built)); q.beds=p.beds; q.jobs=p.jobs; q.node=p.node; t.plots.push_back(q); }
    for (const auto& r:n.roads) { Way w; for (const auto& p:r.way) w.line.push_back({p.x,p.z}); w.width=r.width*u; w.grade=r.grade; w.bridge=r.bridge; w.built=r.built; w.gone=r.gone>=nation::kNever ? 1e9 : r.gone; t.ways.push_back(std::move(w)); }
    for (const auto& w:n.walls) { Fence f; f.height=w.high; f.built=w.built; f.gone=w.gone; for (const auto& p:w.way) f.line.push_back({p.x,p.z}); if (!f.line.empty()) f.line.push_back(f.line[0]);
        for (int g:w.gates) { const auto& r=n.roads[std::size_t(g)].way; for (std::size_t i=0;i+1<r.size();++i) for (std::size_t j=0;j+1<f.line.size();++j) { const double ax=r[i].x, ay=r[i].z, bx=r[i+1].x-ax, by=r[i+1].z-ay, cx=f.line[j][0], cy=f.line[j][1], dx=f.line[j+1][0]-cx, dy=f.line[j+1][1]-cy, det=bx*dy-by*dx; if (std::fabs(det)<1e-9) continue; const double s=((cx-ax)*dy-(cy-ay)*dx)/det, k=((cx-ax)*by-(cy-ay)*bx)/det; if (s>=0 && s<=1 && k>=0 && k<=1) f.gates.push_back({ax+bx*s,ay+by*s}); } } t.walls.push_back(std::move(f)); }
    // The common houses, and none of them where the old town has something or water stands.
    if (!t.districts.empty()) { auto old=t.plots; const auto ways=t.ways; const nation::V up=n.dir;
        // The ground is slow to ask, and a great city asks a hundred thousand times: where the corners of a square of 60 m all lie well over the water, or well under it, so does what is between.
        std::unordered_map<std::int64_t,double> corners; const auto over_=[&](double x, double y) { const auto d=nation::over(up,land.radius,x,y); return land.high(d,20)-land.water(d,20); }; const auto corner=[&](int i, int j) { const auto [it,fresh]=corners.try_emplace((std::int64_t(i)<<32)^std::uint32_t(j),0); if (fresh) it->second=over_(i*60.,j*60.); return it->second; };
        const auto dry=[&](double x, double y) { const int i=int(std::floor(x/60)), j=int(std::floor(y/60)); const double a=corner(i,j), b=corner(i+1,j), c=corner(i,j+1), e=corner(i+1,j+1); return std::min({a,b,c,e})>6 ? true : std::max({a,b,c,e})<-6 ? false : over_(x,y)>.8; }; const auto free=[&](double x, double y, double half) { if (x*x+y*y<520*520) { for (const auto& p:old) if (p.kind!=Kind::Field && std::hypot(p.x-x,p.y-y)<std::hypot(p.width,p.depth)*.5+half+1) return false; for (const auto& w:ways) for (std::size_t i=0;i+1<w.line.size();++i) { const auto a=w.line[i], b=w.line[i+1]; const double dx=b[0]-a[0], dy=b[1]-a[1], k=std::clamp(((x-a[0])*dx+(y-a[1])*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); if (std::hypot(a[0]+dx*k-x,a[1]+dy*k-y)<w.width/2+half) return false; } } return dry(x,y); };
        const bool laid=h.ways.craft==nation::Craft::Built; const auto round=[&](double x, double y, double half) { if (half<0) return dry(x,y); return free(x,y,half); }; if (lots && laid && city(t)) { middle(t,year,u,round); old=t.plots; }
        if (lots) for (const auto& d:t.districts) if (laid) blocks(t,d,year,u,round,t.plots); else fill(t,d,year,u,std::clamp(std::pow(h.gravityG,-.8),.5,3.2),free,t.plots); streets(t,year,t.ways,laid); t.radius=std::max(t.radius,far); }
    else for (const auto& p:t.plots) if (p.kind==Kind::Field || p.kind==Kind::Dock) t.radius=std::max(t.radius,std::hypot(p.x,p.y)+30);
    for (const auto& w:t.ways) for (const auto& p:w.line) t.radius=std::max(t.radius,std::hypot(p[0],p[1])*.88+6); out=std::move(t); return true;
}
} // namespace genesis::world::abode

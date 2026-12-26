#pragma once
// Out of the houses, the ways and the history of a settlement: what its people have to do in a year of theirs (src/Trips.h), the net of its streets, how many pass where, and what that leaves of the ground. For a worker, no renderer.
//   const walks::Needed who(numbers);      const auto day=who.day(year, town, customs, locked);      who: once a planet; day.all empty: nobody whom the model knows
//   walks::Paths p=walks::paths(town, plan, year, day, loadKg, bodyM, bedM2);      known, the last of all: Dwellers.h tells those of the plan one by one
//   walks::doors(p, town, year, day, ...); walks::tread(p, body, ...);              paths to the doors; what their feet have worn, into the map of Dwellers::worn()
#include "Customs.h"
#include "Means.h"
#include "ShelterSite.h"
#include "Walks.h"
#include "../../src/Trips.h"
#include <map>
#include <unordered_map>

namespace genesis::world::walks {
namespace detail {
/// A line with as few points as keep it within `off` metres of where it was: a city of a thousand kilometres of bends is walked in the memory of a phone.
template<class Line> Line plain(const Line& l, double off) {
    if (l.size()<3) return l; std::vector<char> keep(l.size(),0); keep.front()=keep.back()=1; std::vector<std::pair<std::size_t,std::size_t>> todo{{0,l.size()-1}};
    while (!todo.empty()) { const auto [a,b]=todo.back(); todo.pop_back(); const double dx=l[b][0]-l[a][0], dz=l[b][1]-l[a][1], l2=dx*dx+dz*dz; double most=off; std::size_t at=0; for (std::size_t i=a+1;i<b;++i) { const double t=l2>0 ? std::clamp(((l[i][0]-l[a][0])*dx+(l[i][1]-l[a][1])*dz)/l2,0.,1.) : 0, d=std::hypot(l[i][0]-l[a][0]-dx*t,l[i][1]-l[a][1]-dz*t); if (d>most) { most=d; at=i; } } if (at) { keep[at]=1; todo.push_back({a,at}); todo.push_back({at,b}); } }
    Line o; for (std::size_t i=0;i<l.size();++i) if (keep[i]) o.push_back(l[i]); return o;
}
struct Grid { double cell; std::unordered_map<std::int64_t,std::vector<int>> at; explicit Grid(double c) : cell(c) {} static std::int64_t key(int i, int j) { return (std::int64_t(i)<<32)^std::int64_t(std::uint32_t(j)); } int of(double v) const { return int(std::floor(v/cell)); }
    void put(double x, double z, int id) { at[key(of(x),of(z))].push_back(id); }
    template<class F> void near(double x, double z, double r, const F& f) const { for (int j=of(z-r);j<=of(z+r);++j) for (int i=of(x-r);i<=of(x+r);++i) if (const auto q=at.find(key(i,j));q!=at.end()) for (int id:q->second) f(id); } };
}

/// The net of all ways that stand in `year`: cut where they cross or end on each other, no piece longer than `step`; what hangs in the air is tied to the rest by the shortest path.
inline void weave(const std::vector<abode::Way>& ways, double year, double step, std::vector<Spot>& nodes, std::vector<Link>& links) {
    struct Seg { double ax, az, bx, bz, wide; std::vector<double> cut; }; std::vector<Seg> all; for (const auto& w:ways) if (year>=w.built && year<w.gone) { const auto line=detail::plain(w.line,std::clamp(.12*w.width,.2,.9)); for (std::size_t i=0;i+1<line.size();++i) if (std::hypot(line[i+1][0]-line[i][0],line[i+1][1]-line[i][1])>.5) all.push_back({line[i][0],line[i][1],line[i+1][0],line[i+1][1],w.width,{0,1}}); }
    detail::Grid by(40); for (std::size_t k=0;k<all.size();++k) { const auto& s=all[k]; const double l=std::hypot(s.bx-s.ax,s.bz-s.az); const int n=int(l/25)+1; std::int64_t last=-1; for (int i=0;i<=n;++i) { const double x=s.ax+(s.bx-s.ax)*i/n, z=s.az+(s.bz-s.az)*i/n; const auto key=detail::Grid::key(by.of(x),by.of(z)); if (key!=last || !i) by.put(x,z,int(k)); last=key; } }
    std::vector<int> had; for (std::size_t k=0;k<all.size();++k) { auto& s=all[k]; const double dx=s.bx-s.ax, dz=s.bz-s.az, l2=dx*dx+dz*dz, l=std::sqrt(l2); had.clear(); by.near((s.ax+s.bx)/2,(s.az+s.bz)/2,l/2+30,[&](int j) { if (std::size_t(j)!=k) had.push_back(j); }); std::sort(had.begin(),had.end()); had.erase(std::unique(had.begin(),had.end()),had.end());
        for (int j:had) { const auto& o=all[std::size_t(j)]; const double ox=o.bx-o.ax, oz=o.bz-o.az, d=dx*oz-dz*ox; if (std::fabs(d)>1e-6*l) { const double t=((o.ax-s.ax)*oz-(o.az-s.az)*ox)/d, u=((o.ax-s.ax)*dz-(o.az-s.az)*dx)/d; if (t>0 && t<1 && u>=0 && u<=1) s.cut.push_back(t); }
            for (const auto& e:{std::array<double,2>{o.ax,o.az},{o.bx,o.bz}}) { const double t=((e[0]-s.ax)*dx+(e[1]-s.az)*dz)/l2; if (t>0 && t<1 && std::hypot(s.ax+dx*t-e[0],s.az+dz*t-e[1])<s.wide*.5+1.2) s.cut.push_back(t); } } }
    detail::Grid spots(3); const auto node=[&](double x, double z) { int best=-1; double least=1.6; spots.near(x,z,1.7,[&](int i) { const double d=std::hypot(nodes[std::size_t(i)].x-x,nodes[std::size_t(i)].z-z); if (d<least) { least=d; best=i; } }); if (best<0) { best=int(nodes.size()); nodes.push_back({float(x),float(z)}); spots.put(x,z,best); } return best; };
    std::map<std::pair<int,int>,bool> laid; const auto link=[&](int a, int b, double wide, bool path) { if (a==b) return; if (a>b) std::swap(a,b); if (!laid.emplace(std::pair{a,b},true).second) return; links.push_back({a,b,float(std::hypot(nodes[std::size_t(a)].x-nodes[std::size_t(b)].x,nodes[std::size_t(a)].z-nodes[std::size_t(b)].z)),float(wide),0,0,path}); };
    for (auto& s:all) { std::sort(s.cut.begin(),s.cut.end()); const double l=std::hypot(s.bx-s.ax,s.bz-s.az); int from=node(s.ax,s.az); for (std::size_t i=1;i<s.cut.size();++i) { const double a=s.cut[i-1], b=s.cut[i]; const int n=std::max(1,int(std::ceil((b-a)*l/step-1e-6))); for (int q=1;q<=n;++q) { const double t=a+(b-a)*q/n; const int to=node(s.ax+(s.bx-s.ax)*t,s.az+(s.bz-s.az)*t); link(from,to,s.wide,false); from=to; } } }
    // An end of a way that lies on the side of another one belongs to it: the nearest node within the width of both. Then piece by piece until all hang together.
    for (int round=0;round<12;++round) { std::vector<int> root(nodes.size()); for (std::size_t i=0;i<root.size();++i) root[i]=int(i); const auto find=[&](int i) { while (root[std::size_t(i)]!=i) i=root[std::size_t(i)]=root[std::size_t(root[std::size_t(i)])]; return i; }; for (const auto& e:links) root[std::size_t(find(e.a))]=find(e.b);
        std::unordered_map<int,std::array<double,3>> best; std::unordered_map<int,int> many; for (std::size_t i=0;i<nodes.size();++i) ++many[find(int(i))]; if (many.size()<2) break; int great=-1, most=0; for (const auto& [r,n]:many) if (n>most || (n==most && r<great)) { most=n; great=r; } detail::Grid g(60); for (std::size_t i=0;i<nodes.size();++i) g.put(nodes[i].x,nodes[i].z,int(i));
        for (std::size_t i=0;i<nodes.size();++i) { const int r=find(int(i)); if (r==great) continue; auto& b=best.try_emplace(r,std::array<double,3>{1e30,-1,-1}).first->second; const double far=std::min(b[0],60.*(1<<std::min(round,4))); g.near(nodes[i].x,nodes[i].z,far,[&](int j) { if (find(j)==r) return; const double d=std::hypot(nodes[std::size_t(j)].x-nodes[i].x,nodes[std::size_t(j)].z-nodes[i].z); if (d<b[0]) b={d,double(i),double(j)}; }); }
        std::vector<std::array<double,3>> tie; for (const auto& [r,b]:best) if (b[1]>=0) tie.push_back(b); std::sort(tie.begin(),tie.end()); for (const auto& b:tie) link(int(b[1]),int(b[2]),1,true); }
}

/// The ways of everybody. known: people whom somebody else tells one by one: they live at the plots of the plan, and only what they wear off is counted here.
inline Paths paths(const abode::Town& t, const nation::Town& plan, double year, const trips::Day& day, double loadKg, double bodyM, double bedM2, bool known=true) {
    using abode::Kind; Paths o; o.loadKg=loadKg; o.bodyM=bodyM; o.people=t.population; { double km=0; for (const auto& w:t.ways) if (year>=w.built && year<w.gone) for (std::size_t i=0;i+1<w.line.size();++i) km+=std::hypot(w.line[i+1][0]-w.line[i][0],w.line[i+1][1]-w.line[i][1])/1000; weave(t.ways,year,km>150 ? 60 : 25,o.nodes,o.links); } if (o.nodes.size()<3) return {}; trips::Net net; for (const auto& p:o.nodes) net.nodes.push_back({p.x,p.z,0}); for (const auto& e:o.links) net.edges.push_back({e.a,e.b,e.m*(e.path ? 1.5 : 1),e.wide,e.wide>1.8});
    detail::Grid g(30); for (std::size_t i=0;i<o.nodes.size();++i) g.put(o.nodes[i].x,o.nodes[i].z,int(i)); const auto near=[&](double x, double z) { int best=-1; double least=1e30; for (double r=30;r<=240 && best<0;r*=2) g.near(x,z,r,[&](int i) { const double d=std::hypot(o.nodes[std::size_t(i)].x-x,o.nodes[std::size_t(i)].z-z); if (d<least) { least=d; best=i; } }); return best; };
    // Who lives where: by the beds of a house, or by its floor; the one by one known of the plan with their beds.
    struct Place { int node; Kind kind; double floor; }; std::vector<Place> places; std::vector<double> live(o.nodes.size(),0), told(o.nodes.size(),0); double beds=0, own=0, room=0; const auto stands=[&](double from, double to) { return year>=from && year<to; };
    for (const auto& p:plan.plots) if (p.progress>=1 && stands(p.built,p.gone)) { const int i=near(p.x,p.z); if (i<0) continue; told[std::size_t(i)]+=p.sleepers; own+=p.sleepers; if (p.kind!=nation::Kind::Field && p.kind!=nation::Kind::Home) places.push_back({i,Kind(int(p.kind)),std::max(p.width*p.depth*p.storeys,1.)}); }
    for (const auto& p:t.plots) if (p.id>>62&2 && stands(p.built,p.gone) && p.kind!=Kind::Field && p.kind!=Kind::Yard) { const int i=near(p.x,p.y); if (i<0) continue; const double floor=std::max(p.width*p.depth*std::max(p.storeys,1),1.); if (p.kind!=Kind::Home) places.push_back({i,p.kind,floor}); if (p.kind==Kind::Home || p.beds>0) { live[std::size_t(i)]+=floor; beds+=floor; room+=floor/bedM2; } }
    for (const auto& w:t.works) if (stands(w.from,w.to) && w.mass>=0 && std::size_t(w.mass)<t.masses.size()) { const int i=near(w.x,w.y); if (i<0) continue; const auto& m=t.masses[std::size_t(w.mass)]; const double floor=.6*m.nx*m.cell*m.ny*m.cell*w.scale*w.scale*std::max(1.,.5*m.nz*m.cell/(1.35*bodyM)); live[std::size_t(i)]+=floor; beds+=floor; room+=floor/bedM2; }
    // GIVEN(walks-bed): a head has three times the ground it lies on as floor of its house. Whom the houses that stand here cannot hold lives elsewhere, or is a mistake of the history.
    const double rest=std::clamp(t.population-own,0.,room); for (std::size_t i=0;i<live.size();++i) { if (beds>0) live[i]*=rest/beds; net.nodes[i].heads=live[i]+told[i]; } double all=0; for (const auto& n:net.nodes) all+=n.heads; if (all<=0) return {}; o.people=all;
    // The way out of town: the farthest node in each of sixteen directions, where only few live.
    { std::array<int,16> far; far.fill(-1); std::array<double,16> r{}; for (std::size_t i=0;i<o.nodes.size();++i) { const auto k=std::size_t(int((std::atan2(o.nodes[i].z,o.nodes[i].x)/planet::kPi+1)*8)&15); if (const double d=std::hypot(o.nodes[i].x,o.nodes[i].z);d>r[k]) { r[k]=d; far[k]=int(i); } } double most=0; for (double v:r) most=std::max(most,v); for (std::size_t k=0;k<16;++k) if (far[k]>=0 && r[k]>.45*most) net.rim.push_back(far[k]); }
    // Where each need is met: in the houses that were built for it; where there are none, in as many of the others as Purpose.h asks for, each as far from the rest as it can lie.
    const auto fits=[](trips::What w, Kind k) { using W=trips::What; switch (w) { case W::Water: return k==Kind::Well; case W::Work: return k==Kind::Workshop || k==Kind::Smithy || k==Kind::Mill || k==Kind::Factory || k==Kind::Power || k==Kind::Dock || k==Kind::Tower || k==Kind::Market || k==Kind::Hall; case W::Fetch: return k==Kind::Store || k==Kind::Market; case W::Meet: return k==Kind::Hall || k==Kind::Shrine || k==Kind::Hearth; default: return false; } };
    const std::size_t few=o.nodes.size()>15000 ? 5 : 12; for (std::size_t k=0;k<day.all.size();++k) { const auto& q=day.all[k]; if (q.edge() || q.what==trips::What::Kin) continue; std::map<int,double> at; for (const auto& p:places) if (fits(q.what,p.kind)) at[p.node]+=p.floor; const auto want=std::size_t(std::clamp(std::ceil(all/std::max(q.share,1.)),1.,400.)); const std::size_t least=q.what==trips::What::Water ? want : std::min<std::size_t>(want,12);
        if (at.size()<least) { std::vector<double> off(o.nodes.size(),1e9); const auto put=[&](int i) { for (std::size_t j=0;j<off.size();++j) off[j]=std::min(off[j],double(std::hypot(o.nodes[j].x-o.nodes[std::size_t(i)].x,o.nodes[j].z-o.nodes[std::size_t(i)].z))); }; double mean=0; for (const auto& [i,v]:at) { put(i); mean+=v/double(at.size()); } if (at.empty()) mean=1; while (at.size()<least) { int best=-1; double most=0; for (std::size_t i=0;i<off.size();++i) if (const double v=std::min(off[i],1e4)*std::sqrt(net.nodes[i].heads+.01)/(1+(at.empty() ? std::hypot(o.nodes[i].x,o.nodes[i].z)/30 : 0));v>most) { most=v; best=int(i); } if (best<0 || at.count(best)) break; at[best]=mean; put(best); } }
        // The largest dozen are chosen among; of many small ones everybody takes the nearest.
        std::vector<std::pair<double,int>> big; for (const auto& [i,v]:at) big.push_back({v,i}); std::sort(big.rbegin(),big.rend()); if (q.what!=trips::What::Water && big.size()>few && big.size()<40) big.resize(few); for (const auto& [v,i]:big) net.goals.push_back({i,int(k),v}); }
    const auto w=trips::walked(net,day,all); for (std::size_t e=0;e<o.links.size();++e) { o.links[e].feet=w.feet[e]; o.links[e].wheels=w.wheels[e]; }
    for (const auto& q:day.all) { Errand e; e.what=q.what; e.go=q.go; e.thereKg=float(q.thereKg); e.backKg=float(q.backKg); e.young=float(q.young); e.old=float(q.old); e.mps=float(q.paceMps); for (std::size_t h=0;h<std::size_t(trips::kHours);++h) { e.leave[h]=float(q.leave[h]); e.home[h]=float(q.home[h]); } o.errands.push_back(e); }
    const auto star=o.star(); for (const auto& s:w.streams) { if (s.all<=0) continue; Stream q; q.errand=s.trip; const auto N=s.next.size(); std::vector<double> out(s.out.begin(),s.out.end()); const auto what=day.all[std::size_t(s.trip)].what; if (known && what!=trips::What::Haul && what!=trips::What::Leave) for (std::size_t i=0;i<N;++i) if (net.nodes[i].heads>0) out[i]*=live[i]/net.nodes[i].heads;
        std::vector<int> order(N); for (std::size_t i=0;i<N;++i) order[i]=int(i); std::sort(order.begin(),order.end(),[&](int a, int b) { return s.seconds[std::size_t(a)]!=s.seconds[std::size_t(b)] ? s.seconds[std::size_t(a)]>s.seconds[std::size_t(b)] : a<b; }); auto by=out; q.next.assign(N,255); for (int i:order) { const int e=s.next[std::size_t(i)]; if (e<0) continue; for (int k=star.from[std::size_t(i)];k<star.from[std::size_t(i)+1];++k) if (star.link[std::size_t(k)]==e) q.next[std::size_t(i)]=std::uint8_t(std::min(k-star.from[std::size_t(i)],254)); const auto& l=o.links[std::size_t(e)]; by[std::size_t(l.a==i ? l.b : l.a)]+=by[std::size_t(i)]; }
        for (std::size_t i=0;i<N;++i) { q.out.push_back(squeezed(out[i])); q.by.push_back(squeezed(by[i])); } o.streams.push_back(std::move(q)); }
    return o; }

/// What all those feet and wheels have done to the ground beside and between what is paved. map: side*side, rows from south to north; 255: bare.
inline void tread(const Paths& p, const aiverse::genesis::shelter::Body& body, double gravity, double grow, std::vector<std::uint8_t>& map, int side, double half) {
    if (map.size()!=std::size_t(side)*std::size_t(side)) map.assign(std::size_t(side)*std::size_t(side),0); const double cell=2*half/side;
    for (const auto& e:p.links) { const double feet=e.feet+4*e.wheels; const auto t=trips::trod(feet,body,gravity,grow); if (t.bare<.05) continue; const auto &a=p.nodes[std::size_t(e.a)], &b=p.nodes[std::size_t(e.b)]; const double dx=b.x-a.x, dz=b.z-a.z, l=std::hypot(dx,dz), odds=t.bare/std::max(1-t.bare,1e-6), reach=std::min(std::max(t.wide*.5+t.strays,cell)+cell,14.); if (l<.1) continue;
        // Nobody walks by a ruler: the line sways by a metre or two, the same way for all.
        const auto k=std::uint64_t(e.a)*7919+std::uint64_t(e.b); const double bow=e.path ? (detail::dice(k,1)-.5)*std::min(l*.16,5.) : 0; const int n=int(l/(cell*.5))+1;
        for (int i=0;i<=n;++i) { const double f=double(i)/n, s=bow*std::sin(planet::kPi*f), x=a.x+dx*f+dz/l*s, z=a.z+dz*f-dx/l*s; const int u0=int((x-reach+half)/cell), u1=int((x+reach+half)/cell), v0=int((z-reach+half)/cell), v1=int((z+reach+half)/cell); for (int v=std::max(v0,0);v<=std::min(v1,side-1);++v) for (int u=std::max(u0,0);u<=std::min(u1,side-1);++u) { const double cx=(u+.5)*cell-half-x, cz=(v+.5)*cell-half-z, off=std::hypot(cx,cz), w=std::max(t.strays,cell*.35), o=odds*std::min(1.,t.strays/w)*std::exp(-off*off/(2*w*w)), bare=o/(1+o); auto& m=map[std::size_t(v)*std::size_t(side)+std::size_t(u)]; m=std::max(m,std::uint8_t(255*bare)); } } }
}

/// How many are under way at each hour of a day, of the thickest one: for a city whose ways are in the air (AbodeCarpet.h).
inline std::vector<float> goes(const trips::Day& day) {
    std::array<double,trips::kHours> o{}; for (const auto& t:day.all) for (std::size_t h=0;h<o.size();++h) o[h]+=t.aDay*(t.leave[h]+t.home[h]); const double most=*std::max_element(o.begin(),o.end()); std::vector<float> r; if (most>0) for (double v:o) r.push_back(float(v/most)); return r;
}
/// The path from the door of each house that stands off the street, as wide as its people keep it bare: `out` gets them as ways of the town.
inline void doors(const Paths& p, const abode::Town& t, double year, const trips::Day& day, double bedM2, const aiverse::genesis::shelter::Body& body, double gravity, double grow, std::vector<abode::Way>& out) {
    detail::Grid g(30); for (std::size_t e=0;e<p.links.size();++e) if (!p.links[e].path) { const auto &a=p.nodes[std::size_t(p.links[e].a)], &b=p.nodes[std::size_t(p.links[e].b)]; g.put((a.x+b.x)/2,(a.z+b.z)/2,int(e)); } double goes=0; for (const auto& q:day.all) if (q.what!=trips::What::Haul && q.what!=trips::What::Leave) goes+=2*q.aDay;
    for (const auto& h:t.plots) { if (!(h.id>>63) || h.kind!=abode::Kind::Home || year<h.built || year>=h.gone) continue; double least=1e30, x=0, y=0, wide=0; g.near(h.x,h.y,75,[&](int e) { const auto& l=p.links[std::size_t(e)]; const auto &a=p.nodes[std::size_t(l.a)], &b=p.nodes[std::size_t(l.b)]; const double dx=b.x-a.x, dz=b.z-a.z, u=std::clamp(((h.x-a.x)*dx+(h.y-a.z)*dz)/std::max<double>(dx*dx+dz*dz,1e-9),0.,1.), d=std::hypot(h.x-a.x-dx*u,h.y-a.z-dz*u)-l.wide*.5; if (d<least) { least=d; x=a.x+dx*u; y=a.z+dz*u; wide=l.wide; } });
        if (least>1e29 || least<.5*std::max(h.width,h.depth)+1.5) continue; (void)wide; const auto w=trips::trod(std::max(1.,h.width*h.depth*std::max(h.storeys,1)/bedM2)*goes,body,gravity,grow); if (w.wide<.3) continue; const double bow=(detail::dice(h.id,5)-.5)*std::min(least*.3,6.), mx=(h.x+x)/2, my=(h.y+y)/2, l=std::max(std::hypot(x-h.x,y-h.y),1e-6); abode::Way q; q.line={{h.x,h.y},{mx-(y-h.y)/l*bow,my+(x-h.x)/l*bow},{x,y}}; q.width=std::min(w.wide,3.); q.grade=0; q.built=h.built; q.gone=h.gone; out.push_back(std::move(q)); }
}


class Needed {
public:
    explicit Needed(const planet::Json& j) : at_(shelterSite(j)) {}
    const ShelterSite& site() const { return at_; }
    trips::Day day(double year, const abode::Town& t, const Customs& c, bool locked, double streetM=3) const {
        using namespace aiverse::genesis; if (!at_.present || t.population<1) return {}; const means::People people(shelterHome(at_),at_.seed,at_.folk,year); const auto m=people.at(year); purpose::Town q; q.place=at_.place; q.body=at_.body; q.time=m.time; q.can=people.life.at(year); q.then=people.years.at(year); q.gathered=m.gathered; q.people=t.population;
        double floor=0, homes=0; for (const auto& p:t.plots) if (p.kind==abode::Kind::Home && year>=p.built && year<p.gone) { floor+=p.width*p.depth*std::max(p.storeys,1); ++homes; } homes+=double(t.works.size()); q.household=std::clamp(homes>0 ? t.population/homes : q.body.kin,std::min(2.,q.people),std::max(6.,q.body.kin*1.5)); q.homeM2=std::clamp(floor/std::max(t.population,1.),1.2*q.body.lie(),12*q.body.lie())*q.household; q.landM2=std::clamp(planet::kPi*t.radius*t.radius/std::max(t.population,1.),2*q.body.lie(),4e4);
        q.floorHours=200/std::max(1.,q.time.patience)+3*q.time.hand;      // GIVEN(walks-floor): two hundred hours for a square metre of house, and three a year to keep it; the house of the town itself knows better (Shelter.h)
        trips::Sky s=trips::sky(q.place.warmC,q.place.dayC,locked,at_.folk.day,at_.folk.coldC,at_.folk.hotC); for (int h=0;h<trips::kHours;++h) { int up=0; for (std::uint32_t i=0;i<72;++i) up+=c.aim(h+.5,i/9,i,1.6*Customs::dice(i,4)-.8)!=Aim::Sleep; s.awake[std::size_t(h)]=up/72.; } return trips::day(q,purpose::plan(q),s,people.frame,q.place.waterM>0 ? q.place.waterM : 6,-1,streetM); }
    double bedM2() const { return 3*at_.body.lie(); }
private:
    ShelterSite at_;
};
} // namespace genesis::world::walks

// What AbodeHomes.h, AbodeKinds.h and the plans promise, without a renderer (docs/folk-houses.md): nothing hangs in the air, every way in reaches the ground, nothing
// stands in front of an opening, a town built twice is the same town.
#include "AbodeCity.h"
#include "AbodeHomes.h"
#include "AbodeSample.h"
#include "AbodeSunken.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <thread>
#include <unordered_map>

namespace ab=genesis::world::abode;
using ab::V;

/// Pieces of a mesh: triangles that share points in space. A piece is held when it goes into the ground or touches a held one within `near` metres.
struct Told { int pieces=0, loose=0; V where{}; double low=1e9; int blocked=0; V eye{}; int doors=0; };
static Told look(const ab::Mesh& m, double near) {
    const auto n=m.points.size(); std::vector<std::uint32_t> up(n); for (std::uint32_t i=0;i<n;++i) up[i]=i; const auto top=[&](std::uint32_t i) { while (up[i]!=i) i=up[i]=up[up[i]]; return i; }; const auto join=[&](std::uint32_t a, std::uint32_t b) { up[top(a)]=top(b); };
    const auto at=[&](std::uint32_t i) { const auto& p=m.points[i]; return V{p.x,p.y,p.z}; }; for (std::size_t i=0;i<m.index.size();i+=3) { join(m.index[i],m.index[i+1]); join(m.index[i],m.index[i+2]); }
    // Points strewn over every triangle, closer than `near`, into boxes of that size; pieces that meet in a box or in neighbours are one.
    const auto box=[&](V p) { const auto q=[&](double x) { return std::uint64_t(std::int64_t(std::floor(x/near))+(1<<20)); }; return q(p.x)|q(p.y)<<21|q(p.z)<<42; }; std::unordered_map<std::uint64_t,std::uint32_t> in; in.reserve(1<<18);
    const auto each=[&](const auto& f) { for (std::size_t i=0;i<m.index.size();i+=3) { const V a=at(m.index[i]), b=at(m.index[i+1])-a, c=at(m.index[i+2])-a; const double l=std::sqrt(std::max({ab::dot(b,b),ab::dot(c,c),ab::dot(b-c,b-c)})); const int k=std::clamp(int(std::ceil(l/(near*.7))),1,400); for (int x=0;x<=k;++x) for (int y=0;y<=k-x;++y) f(m.index[i],a+b*(double(x)/k)+c*(double(y)/k)); } };
    each([&](std::uint32_t i, V p) { const auto [e,fresh]=in.try_emplace(box(p),i); if (!fresh) join(i,e->second); }); for (const auto& [k,i]:in) for (int d=1;d<27;++d) { const auto e=in.find(k+std::uint64_t(d%3)+(std::uint64_t(d/3%3)<<21)+(std::uint64_t(d/9)<<42)); if (e!=in.end()) join(i,e->second); }
    std::map<std::uint32_t,double> low; std::map<std::uint32_t,V> where; for (std::size_t i=0;i<m.index.size();++i) { const auto r=top(m.index[i]); const V p=at(m.index[i]); auto [e,fresh]=low.try_emplace(r,p.z); if (fresh || p.z<=e->second) { e->second=p.z; where[r]=p; } } Told t; t.pieces=int(low.size()); for (const auto& [r,z]:low) { t.low=std::min(t.low,z); if (z>-.05) { ++t.loose; t.where=where[r]; } }
    // From the middle of every opening one looks out for a metre and a half and sees nothing that is built.
    for (std::size_t i=0;i<m.index.size();i+=3) { const auto& p=m.points[m.index[i]]; if (p.n[3]!=ab::kPane || p.u!=.5f || p.v!=.5f) continue; if (i && m.index[i]==m.index[i-3]) continue; ++t.doors; V o{0,0,0}; o={p.n[0]/127.5-1,p.n[1]/127.5-1,p.n[2]/127.5-1}; o=ab::unit(o); const V from=at(m.index[i])+o*.06; bool shut=false; for (std::size_t j=0;j<m.index.size() && !shut;j+=3) { if (m.points[m.index[j]].n[3]==ab::kPane) continue; const V a=at(m.index[j]), e1=at(m.index[j+1])-a, e2=at(m.index[j+2])-a, h=ab::cross(o,e2); const double det=ab::dot(e1,h); if (std::fabs(det)<1e-12) continue; const V s=from-a; const double u=ab::dot(s,h)/det; if (u<0 || u>1) continue; const V q=ab::cross(s,e1); const double v=ab::dot(o,q)/det; if (v<0 || u+v>1) continue; const double d=ab::dot(e2,q)/det; shut=d>0 && d<1.5; } if (shut) { ++t.blocked; t.eye=at(m.index[i]); } }
    return t;
}

int main() {
    int bad=0, seen=0; std::vector<std::string> said; const char* const names[]{"mound","grown","needle","frozen","carved","reef","canopy"}; struct Job { int way, plan, size; unsigned seed; }; std::vector<Job> jobs; for (int w=0;w<7;++w) for (int p=0;p<ab::bodies(ab::Manner(w));++p) for (int s=0;s<3;++s) for (unsigned e=1;e<4;++e) jobs.push_back({w,p,s,e*7+unsigned(s)});
    std::vector<std::string> out(jobs.size()); std::vector<std::thread> crew; for (unsigned t=0;t<4;++t) crew.emplace_back([&,t] { for (std::size_t i=t;i<jobs.size();i+=4) { const auto j=jobs[i]; ab::Land l; ab::Folk f; f.seed=j.seed; f.tall=1.2+.4*(j.seed%4); f.way=j.way; const auto s=ab::style(l,f,ab::Material::Clay,ab::Era::Farm); const auto form=ab::home(ab::Manner(j.way),l,s,(6+2.5*j.size)*s.unit,j.size,j.plan,j.seed); const auto say=[&](const char* what, V p) { char b[200]; std::snprintf(b,sizeof b,"%s, body %d, size %d, seed %u: %s at %.2f %.2f %.2f\n",names[j.way],j.plan,j.size,j.seed,what,p.x,p.y,p.z); out[i]+=b; };
        const auto t=look(form.near,.07*s.unit); if (t.loose) say("something hangs in the air",t.where); if (t.blocked) say("something stands in front of an opening",t.eye); if (t.low>-.5) say("it does not go into the ground",{}); if (!t.doors) say("no way in",{}); if (form.near.index.size()/3>66000) say("too many triangles",{double(form.near.index.size()/3),0,0}); if (form.far.index.size()/3>4000) say("too many triangles far away",{double(form.far.index.size()/3),0,0}); for (const auto& p:form.near.points) if (!std::isfinite(p.x+p.y+p.z)) { say("a point that is no number",{}); break; } } }); for (auto& c:crew) c.join(); for (const auto& o:out) { ++seen; if (!o.empty()) { ++bad; std::fputs(o.c_str(),stdout); } }
    for (int w=0;w<7;++w) { ab::Land l; ab::Folk f; f.way=w; const auto dry=[](double,double) { return true; }; const auto a=ab::sample(l,f,ab::Material::Clay,ab::Era::Farm,200,3,dry), b=ab::sample(l,f,ab::Material::Clay,ab::Era::Farm,200,3,dry); int homes=0; std::map<int,int> bodies; const auto s=ab::style(l,f,ab::Material::Clay,ab::Era::Farm); bool same=a.plots.size()==b.plots.size(); for (std::size_t i=0;same && i<a.plots.size();++i) { same=a.plots[i].x==b.plots[i].x && a.plots[i].y==b.plots[i].y; if (a.plots[i].kind==ab::Kind::Home) { ++homes; ++bodies[ab::body(ab::Manner(w),f,s,ab::chance(a.plots[i].id,5))]; } } if (!same) { ++bad; std::printf("%s: two plans of one village differ\n",names[w]); } if (homes<20 || bodies.size()<3) { ++bad; std::printf("%s: %d homes of %zu bodies\n",names[w],homes,bodies.size()); } }
    // Courts in the ground: the ways into the rooms are free, everything goes down to below the floor, the ring closes over the edge that planet/Delve.h cuts, and the stair begins at the rim.
    for (int w=0;w<7;++w) for (int look=0;look<3;++look) { ab::Land l; ab::Folk f; f.way=w; f.tall=1.4+.6*look; const auto s=ab::style(l,f,ab::Material::Clay,ab::Era::Farm); const double a=(2.4+.6*look)*s.unit, D=3.7*s.unit; const auto form=ab::sunken(ab::Manner(w),l,s,a,D,look); const auto say=[&](const char* what, V p) { ++bad; std::printf("court of %s, look %d: %s at %.2f %.2f %.2f\n",names[w],look,what,p.x,p.y,p.z); }; ++seen;
        const auto t=::look(form.near,.07*s.unit); if (t.blocked) say("something stands in front of an opening",t.eye); if (t.doors<2) say("no rooms",{}); if (t.low>-D-.5) say("it does not go into the ground",{0,0,t.low}); if (form.near.index.size()/3>66000) say("too many triangles",{double(form.near.index.size()/3),0,0}); if (form.far.index.size()/3>4000) say("too many triangles far away",{double(form.far.index.size()/3),0,0}); if (form.doors.size()!=1 || std::fabs(form.doors[0].first.z)>.4*s.unit) say("the stair does not begin at the rim",{});
        genesis::planet::Work cut; cut.kind=genesis::planet::Work::Court; cut.seed=unsigned(look); cut.along=cut.across=a; cut.deep=D+.35; cut.way=0; for (int i=0;i<72;++i) { const double q=i*ab::kPi/36, r=genesis::planet::Delve::rim(a,unsigned(look),q); const auto high=[&](double k) { return genesis::planet::Delve::shape(cut,k*std::cos(q),k*std::sin(q),.05); }; if (high(r-.25)>-D-.2) say("the ground stands in the court",{q,high(r-.25),0}); if (high(r+1.3)<-.01) say("the ground gapes outside of the ring",{q,high(r+1.3),0}); } }
    std::printf("%d houses looked at, %d wrong\n",seen,bad); return bad ? 1 : 0;
}

// What CityStreets.h promises: every door of a whole city hangs on one net of paths, no path goes through a wall or over water, there are squares, and the people of Dwellers.h get along on them.
//   world_city_streets [CITY.bin ...]        also: numbers and time of each file of Found.h
#include "TownshipOf.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>

namespace gw=genesis::world; namespace ab=gw::abode; namespace ms=gw::mass; namespace nation=aiverse::genesis::nation;
static int wrong=0; static void sure(bool ok, const char* what) { if (!ok) { ++wrong; std::printf("wrong: %s\n",what); } }

/// Metres of the paths that lie in what stands, by the cells of the forms.
static double through(const ab::Town& t, const nation::Town& p) {
    double bad=0; for (const auto& r:p.roads) for (std::size_t i=0;i+1<r.way.size();++i) { const auto a=r.way[i], b=r.way[i+1]; const double l=std::hypot(b.x-a.x,b.z-a.z); for (double d=.25;d<l;d+=.5) { const double x=a.x+(b.x-a.x)*d/l, y=a.z+(b.z-a.z)*d/l; bool in=false;
        for (const auto& w:t.works) { const double dx=(x-w.x)/w.scale, dy=(y-w.y)/w.scale; if (in || std::hypot(dx,dy)>30) continue; const auto& m=t.masses[std::size_t(w.mass)]; const double c=std::cos(w.turn), s=std::sin(w.turn), u=dx*c+dy*s, v=dy*c-dx*s; const int gi=int(std::floor((u-m.x(0))/m.cell+.5)), gj=int(std::floor((v-m.y(0))/m.cell+.5)); for (int k=0;k<m.nz && !in;++k) in=m.z(k)>.4 && m.z(k)<2 && m.in(gi,gj,k) && m.get(gi,gj,k).stuff; } bad+=in ? .5 : 0; } } return bad;
}
static double lengthOf(const nation::Town& p) { double l=0; for (const auto& r:p.roads) for (std::size_t i=0;i+1<r.way.size();++i) l+=std::hypot(r.way[i+1].x-r.way[i].x,r.way[i+1].z-r.way[i].z); return l; }

int main(int c, char** v) {
    ms::Mass m; m.seed=5; m.make(.4,-4,-3,-.4,20,15,10); for (int k=0;k<10;++k) for (int j=0;j<15;++j) for (int i=0;i<20;++i) { const bool rim=i==0 || j==0 || i==19 || j==14 || k==9, gate=i==19 && j>5 && j<9 && k>0 && k<6; auto& e=m.cells[m.at(i,j,k)]; if (gate) e.fill=std::uint8_t(ms::Air::Way); else if (rim) e.stuff=1; else e.fill=std::uint8_t(ms::Air::Room); }
    const auto in=gw::urban::door(m); sure(in.known && in.x>3 && std::fabs(in.y)<.6 && in.outX>.9,"the door is where the way through the wall is");
    ab::Town t; t.id=3; t.radius=170; t.masses={m}; for (int j=-10;j<=10;++j) for (int i=-10;i<=10;++i) { const double x=i*13+2.*std::sin(j*2.1), y=j*12+1.5*std::sin(i*1.7); if (std::hypot(x,y)<26 || std::hypot(x-70,y-60)<20) continue; ab::Work w; w.x=x; w.y=y; w.turn=float(.3*i+.2*j); w.from=-10; w.to=10; w.mass=0; w.scale=1; t.works.push_back(w); }
    const auto dry=[](double x, double) { return x<110; }; nation::Town p; p.id=3; p.population=9000; const auto before=t; gw::urban::streets(t,p,0,dry); std::size_t homes=0, fires=0, off=0; int people=0; gw::Streets net; net.set(p); for (const auto& q:p.plots) { const bool open=q.kind==nation::Kind::Hearth || q.kind==nation::Kind::Market; homes+=!open; fires+=q.kind==nation::Kind::Hearth; off+=!net.joined(q.node); people+=q.sleepers; sure(open || dry(q.door.x-4,0),"nobody lives behind the water");      // a house may stand with one foot in it
        }
    sure(p.roads.size()+1==p.nodes.size() && !off,"every place hangs on one tree of paths"); sure(homes>t.works.size()*3/4 && homes<=t.works.size(),"houses on dry ground have a path"); sure(fires>=2 && ab::lived(t),"two open places are two squares"); sure(people>800 && people<=4200,"as many live there as can be told apart");
    sure(through(t,p)<.01*lengthOf(p),"no path goes through a wall"); bool wet=false; for (const auto& r:p.roads) for (const auto& q:r.way) wet|=!dry(q.x,0); sure(!wet,"no path goes over water");
    { auto again=before; nation::Town o; o.id=3; o.population=9000; gw::urban::streets(again,o,0,dry); bool same=o.plots.size()==p.plots.size() && o.roads.size()==p.roads.size(); for (std::size_t i=0;same && i<o.plots.size();++i) same=o.plots[i].door.x==p.plots[i].door.x && o.plots[i].node==p.plots[i].node; sure(same,"the same city has the same streets"); }
    { gw::Dwellers d; aiverse::genesis::kindred::Traits folk; const nation::Ways ways; gw::Dwellers::Sky sky; sky.hour=10; d.set(p,nation::Era::Shaped,folk,gw::Customs::of(folk,ways,24,false),0); int out=0, walks=0, stuck=0; for (int i=0;i<1200;++i) { d.step({0,0},.05,sky,{},dry); if (i%100) continue; for (const auto n:d.near()) { const auto& q=d.all()[n]; if (q.inside) continue; ++out; walks+=gw::strides(q.act); stuck+=q.ghost>0; } } sure(out>1200 && walks>out/5,"by day people are out and on their way"); sure(stuck<out/50,"nobody is caught at a wall"); std::set<int> at; for (const auto& q:d.all()) at.insert(q.hearth); sure(at.size()==fires,"each square has its own people"); }
    for (int i=1;i<c;++i) { std::ifstream f(v[i],std::ios::binary); const std::vector<char> b{std::istreambuf_iterator<char>(f),{}}; ab::Found a; if (!a.read(reinterpret_cast<const std::uint8_t*>(b.data()),b.size())) { sure(false,"a file of a city"); continue; } ab::Town w; a.into(w); w.radius=0; for (const auto& q:w.works) w.radius=std::max(w.radius,std::hypot(q.x,q.y)+12); nation::Town o; o.population=a.place.people; const auto t0=std::chrono::steady_clock::now(); gw::urban::streets(w,o,0,[](double, double) { return true; }); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); int fire=0; for (const auto& q:o.plots) fire+=q.kind==nation::Kind::Hearth; const double all=lengthOf(o), bad=through(w,o); std::printf("%s: %zu houses, %zu places, %d squares, %.1f km of paths, %.0f m of them in walls, %.0f ms\n",v[i],w.works.size(),o.plots.size(),fire,all/1000,bad,ms); sure(bad<.01*all,"no path of a file goes through a wall"); }
    std::printf("%d wrong\n",wrong); return wrong ? 1 : 0;
}

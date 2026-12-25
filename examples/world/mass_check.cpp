// What AbodeMass.h promises of any heap of matter, without a renderer: a closed skin that keeps its size, thin things that stay, every stuff in its place, no more triangles than allowed.
#include "AbodeMass.h"
#include "Township.h"
#include <chrono>
#include <cstdio>
#include <map>

namespace ab=genesis::world::abode; namespace ms=genesis::world::mass; using K=aiverse::genesis::fabric::Kind; using ab::V;
static int wrong=0; static void sure(bool ok, const char* what) { if (!ok) { ++wrong; std::printf("wrong: %s\n",what); } }
static std::uint8_t of(K k) { return std::uint8_t(int(k)+1); }

int main() {
    ab::Land l; ab::Folk who; const auto s=ab::style(l,who,ab::Material::Clay,ab::Era::Farm); const auto area=[](const ab::detail::Skin& q) { double a=0, v=0; for (const auto& f:q.face) { const V n=ab::detail::away(q,f); a+=std::sqrt(ab::dot(n,n))/2; v+=ab::dot(q.p[f.v[0]],n)/6; } return std::pair{a,v}; };
    const auto closed=[](const ab::detail::Skin& q) { std::map<std::pair<std::uint32_t,std::uint32_t>,int> e; for (const auto& f:q.face) for (std::size_t k=0;k<3;++k) { const auto a=f.v[k], b=f.v[(k+1)%3]; ++e[{std::min(a,b),std::max(a,b)}]; } for (const auto& [k,n]:e) if (n%2) return false; return !e.empty(); };
    { ms::Mass m; m.make(.2,-3,-3,-1,30,30,30); for (int k=0;k<30;++k) for (int j=0;j<30;++j) for (int i=0;i<30;++i) { const double r=std::sqrt(m.x(i)*m.x(i)+m.y(j)*m.y(j)+std::pow(m.z(k)-2,2)); const double f=std::clamp(.5-(r-2)/.2,0.,1.); if (f>0) m.cells[m.at(i,j,k)]={of(K::Cob),std::uint8_t(std::max(f*255,1.)),1}; }
      auto q=ab::surface(m); const double v=area(q).second; sure(closed(q),"a ball has no hole"); sure(std::fabs(v/33.51-1)<.06,"a ball keeps its size"); ab::detail::thin(q,1000,9); sure(closed(q) && q.face.size()<=1002,"thinned it is still closed"); sure(std::fabs(area(q).second/33.51-1)<.09,"and as large"); }
    { ms::Mass m; m.make(.2,-3,-3,-1,30,30,30); for (int k=2;k<27;++k) m.cells[m.at(8,8,k)]={of(K::Timber),40,1}; for (int j=5;j<25;++j) for (int i=12;i<28;++i) m.cells[m.at(i,j,12)]={of(K::Woven),20,2}; const auto q=ab::surface(m); double pole=0, sail=0; for (const auto& f:q.face) { const V n=ab::detail::away(q,f); (f.of==of(K::Timber) ? pole : sail)+=std::sqrt(ab::dot(n,n))/2; }
      sure(closed(q),"thin things are closed too"); std::printf("pole %.2f m2, sail %.1f m2\n",pole,sail); sure(pole>1 && pole<1.6,"a pole of nine centimetres stays one"); sure(sail>17 && sail<26,"a sail has two sides"); double low=1e9, high=-1e9; for (const auto& f:q.face) if (f.of==of(K::Woven)) for (auto v:f.v) { low=std::min(low,q.p[v].z); high=std::max(high,q.p[v].z); } sure(high-low<.09,"and is thin"); }
    { ms::Mass m; m.seed=5; m.make(.25,-6,-6,-1,48,48,40); for (int k=0;k<40;++k) for (int j=0;j<48;++j) for (int i=0;i<48;++i) { auto& c=m.cells[m.at(i,j,k)]; const double x=m.x(i), y=m.y(j), z=m.z(k), r=std::hypot(x,y)*(1+.2*std::sin(3*std::atan2(y,x))), f=std::max(r-4.5+z*.35,z-8); if (f<0 && f>-.55) c={of(z<1 ? K::Rubble : K::Cob),255,std::uint16_t((z+1)*2)}; else if (f<0 && z<.2) c={ms::kWater,200,0}; else if (f<0) c={0,std::uint8_t(ms::Air::Room),0}; if (x>0 && f<.3 && f>-1 && std::fabs(y)<.8 && z>.2 && z<2.2) c={0,std::uint8_t(ms::Air::Way),0}; }
      const auto t=std::chrono::steady_clock::now(); const auto f=ab::settle(m,l,s,who); std::printf("%.0f ms, %zu and %zu triangles\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(),f.near.index.size()/3,f.far.index.size()/3); sure(f.near.index.size()/3<32000,"near no more than allowed"); sure(f.far.index.size()/3<2600,"far no more than allowed"); for (const auto& d:f.doors) std::printf("door %.1f %.1f %.1f looks %.2f %.2f\n",d.first.x,d.first.y,d.first.z,d.second.x,d.second.y); sure(f.doors.size()==1 && f.doors[0].second.x>.7,"one way in, and it looks out"); bool water=false; std::map<int,int> kinds; for (const auto& p:f.near.points) { sure(std::isfinite(p.x+p.y+p.z),"numbers"); water|=p.n[3]==ab::kPool; ++kinds[p.n[3]]; } sure(water,"water stands in it"); sure(kinds.size()>=3,"two stuffs and water");
      auto n=m; n.cells.clear(); sure(n.unpack(m.packed()) && n.packed()==m.packed(),"packed and back"); auto p=m.packed(); p.pop_back(); sure(!n.unpack(p),"a damaged one is refused");
      std::vector<std::uint8_t> file; m.write(file); m.write(file); std::size_t at=0; ms::Mass r; sure(r.read(file.data(),file.size(),at) && r.packed()==m.packed() && r.read(file.data(),file.size(),at) && at==file.size() && r.cell==m.cell,"two in a file"); at=0; sure(!r.read(file.data(),file.size()/3,at),"a torn file is refused");
      genesis::world::Township a, b; a.homes.masses={m}; a.homes.works={{3,4,.5,-3000,1e9,0}}; const auto bytes=a.packed(); sure(b.unpack(bytes.data(),bytes.size()) && b.homes.masses.size()==1 && b.homes.masses[0].packed()==m.packed() && b.homes.works.size()==1 && b.homes.works[0].y==4,"it travels in a township"); }
    { ms::Mass m; sure(ab::settle(m,l,s,who).near.index.empty(),"nothing gives nothing"); m.make(.2,0,0,0,4,4,4); sure(ab::settle(m,l,s,who).near.index.empty(),"nor does air"); }
    std::printf("%d wrong\n",wrong); return wrong ? 1 : 0;
}

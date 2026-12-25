// What AbodeGrown.h promises: a form grown in a worker is, bit for bit, the one the scene would have found by itself; a city packs without its cells; damaged bytes are refused.
//   world_grown [FILE.mass ...]        also: time, triangles and bytes of each
#include "TownshipOf.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace gw=genesis::world; namespace ab=gw::abode; namespace ms=gw::mass; using K=aiverse::genesis::fabric::Kind;
static int wrong=0; static void sure(bool ok, const char* what) { if (!ok) { ++wrong; std::printf("wrong: %s\n",what); } }

int main(int c, char** v) {
    const auto of=[](K k) { return std::uint8_t(int(k)+1); }; ms::Mass m; m.seed=5; m.make(.2,-4,-3,-1,40,30,30); for (int k=0;k<30;++k) for (int j=0;j<30;++j) for (int i=0;i<40;++i) { const double x=m.x(i), y=m.y(j), z=m.z(k), f=std::max({std::fabs(x)-3.4,std::fabs(y)-2.4,z-3.6}); if (f<0 && (f>-.45 || z<.2) && !(x>2 && std::fabs(y)<.5 && z<2)) m.cells[m.at(i,j,k)]={of(z<.6 ? K::Rubble : K::Cob),255,1}; }
    ab::Seedling s; s.mass=m; s.own=3; const auto here=s.grow(); auto bytes=s.packed(); ab::Seedling t; sure(t.unpack(bytes.data(),bytes.size()),"a seedling travels"); auto far=t.grow(), copy=here; const auto a=copy.packed(), b=far.packed(); sure(a==b,"grown elsewhere it is the same to the bit"); ab::Grown g; sure(g.unpack(b.data(),b.size()) && g.packed()==b && g.weight[0].index.size()==here.weight[0].index.size(),"and comes back as it went");
    for (int l=1;l<ab::kWeights;++l) if (!g.weight[l].index.empty()) sure(g.weight[l].index.size()<g.weight[0].index.size(),"every other weight is lighter"); sure(!g.weight[2].index.empty() && g.weight[2].index.size()/3<700,"very far off a house is some hundred triangles");
    for (std::size_t cut:{std::size_t(3),b.size()/2,b.size()-1}) sure(!g.unpack(b.data(),cut),"a torn form is refused"); sure(!t.unpack(bytes.data(),bytes.size()-1),"a torn seedling is refused"); { auto bad=b; ab::Grown q; q.unpack(b.data(),b.size()); q.weight[0].index[5]=99999999; bad=q.packed(); sure(!g.unpack(bad.data(),bad.size()),"a corner that is not there is refused"); }
    { ab::Seedling low=s; low.lean=true; sure(low.grow().weight[0].index.size()<=here.weight[0].index.size(),"a phone gets no more"); }
    { gw::Township w; w.homes.masses={m,m}; w.homes.raised.resize(2); w.homes.works={{1,2,0,-10,10,0},{30,2,0,-10,10,1}}; w.homes.works[1].scale=.9f; const auto whole=w.packed().size(); auto seeds=gw::Townships::sow(w,false); const auto p=w.packed(); gw::Township u; sure(seeds.size()==2 && !seeds[1].empty() && p.size()<whole,"a town goes without its cells"); sure(u.unpack(p.data(),p.size()) && u.homes.away==std::vector<std::uint8_t>{1,1} && u.homes.masses[0].nx==40 && u.homes.masses[0].cells.empty() && u.homes.works[1].scale==.9f,"and keeps their size"); }
    { ab::Found f; f.masses={m}; f.raised.resize(1); f.works={{1,2,.5,-10,10,0},{30,2,0,-10,10,0}}; f.works[1].scale=1.1f; f.place={-2.99,148.4,27288}; std::vector<std::uint8_t> o; f.write(o); ab::Found r; sure(r.read(o.data(),o.size()) && r.place.people==27288 && r.place.lon==148.4 && r.works[1].scale==1.1f && r.works[0].scale==1,"a city keeps its place and sizes"); sure(!r.read(o.data(),o.size()-1),"a torn city is refused"); f.place={}; f.works[1].scale=1; o.clear(); f.write(o); sure(r.read(o.data(),o.size()) && !r.place.people,"a village is written as before"); }
    for (int i=1;i<c;++i) { std::ifstream f(v[i],std::ios::binary); const std::string all{std::istreambuf_iterator<char>(f),{}}; std::size_t at=0; for (bool lean:{false,true}) { ab::Seedling q; at=0; if (!q.mass.read(reinterpret_cast<const std::uint8_t*>(all.data()),all.size(),at)) { sure(false,"a file is read"); break; } q.lean=lean; const auto t0=std::chrono::steady_clock::now(); const auto n=q.grow(); std::printf("%s%s %.0f ms, triangles",v[i],lean ? " lean" : "",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()); for (int l:{0,3,1,2}) std::printf(" %zu",n.weight[l].index.size()/3); std::printf(", %.0f KB\n",n.bytes()/1024.); } }
    std::printf("%d wrong\n",wrong); return wrong ? 1 : 0;
}

// A village of different houses (src/Medley.h).
//   c++ -std=c++20 -O2 tests/Medley.cpp -o medley && ./medley
#include "../src/Medley.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
/// Four walls and a cover, metres.
static medley::Mass box(double wide, double deep, double high, double off=0) { medley::Mass m; const double c=.25; m.make(c,-12,-12,0,96,96,48); for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const double x=std::fabs(m.x(i)-off), y=std::fabs(m.y(j)), z=m.z(k); if (x<wide/2 && y<deep/2 && z<high && (x>wide/2-c || y>deep/2-c || z>high-c)) m.cells[m.at(i,j,k)]={1,255,0}; } return m; }
static int heads(const std::vector<medley::Home>& all, const std::vector<medley::Form>& v) { int n=0; for (const auto& f:v) n+=f.houses*all[std::size_t(f.home)].heads; return n; }
int main() {
    using medley::detail::alike; using medley::detail::bulk; const auto a=bulk(box(4,8,3),.3);
    check(alike(a,bulk(box(4,8,3),.3))>.99,"a house is like itself"); check(alike(a,bulk(box(8,4,3,3),.3))>.85,"turned and put elsewhere it is the same house",alike(a,bulk(box(8,4,3,3),.3))); check(alike(a,bulk(box(3,3,9),.3))<.4,"a tower is not like it",alike(a,bulk(box(3,3,9),.3)));
    const std::vector<medley::Home> all{{box(4,8,3),1000,5},{box(8,4,3,2),995,5},{box(3,3,9),960,5},{box(10,10,2),500,5},{box(6,6,6),-20,5}}; const auto v=medley::village(all,100);
    check(v.size()==2,"nearly as good and unlike: two forms",double(v.size())); check(heads(all,v)==100,"everybody has a house",heads(all,v)); if (v.size()==2) { check(v[0].home==0 && v[1].home==2 && v[0].houses>v[1].houses && v[1].houses>5,"the better one is taken more often",v[0].houses,v[1].houses); }
    // Worth goes by the head: a house for all wins when each of them has more of it, not because it is large.
    const std::vector<medley::Home> sizes{{box(4,4,3),300,3},{box(12,12,4),3000,40}}; const auto small=medley::village(sizes,120); check(!small.empty() && small[0].home==0,"a large house that gives each of them less is not taken",small.empty() ? -1 : small[0].home); auto more=sizes; more[1].worth=6000; const auto large=medley::village(more,120); check(!large.empty() && large[0].home==1 && heads(more,large)>=120,"one that gives them more is",large.empty() ? -1 : large[0].home);
    check(medley::village({},50).empty() && medley::village({{box(4,4,3),-1,3}},50).empty(),"where no house is worth it there is none"); const auto sharp=medley::village(all,100,.001); check(sharp.size()==1,"who measures closely builds all alike",double(sharp.size()));
    if (!bad) std::puts("medley: ok"); return bad!=0;
}

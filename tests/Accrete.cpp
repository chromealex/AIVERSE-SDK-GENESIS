// Homes that grow (src/Accrete.h, docs/accrete.md). Nobody tells it what comes of it, so here is asked what must hold for any of them, and which way it changes with
// weight, frost, crowd and the worth of land.
//   c++ -std=c++20 -O2 -Isrc tests/Accrete.cpp -o accrete && ./accrete
#include "Accrete.h"
#include <chrono>
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::accrete;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
Place place(double g, double warm) { Place p; p.gravity=g; p.warmC=warm; p.soilM=2; return p; }
Colony people(double n, double land) { Colony c; c.body.heightM=2.2; c.body.kg=80; c.body.wideM=.55; c.body.watts=110; c.people=n; c.landHours=land; c.turns=30; return c; }
Nest grown(const Place& p, const Colony& c) { return grow(p,c,3,1500); }
/// Every piece hangs together with the ground, and every way comes out under the sky or into open air.
bool whole(const Nest& n) {
    const auto& b=n.block; const int sheet=b.nx*b.ny, side[6]{1,-1,b.nx,-b.nx,sheet,-sheet}; std::vector<std::uint8_t> seen(b.s.size(),0); std::vector<int> line; for (int i=0;i<sheet;++i) { line.push_back(i); seen[std::size_t(i)]=1; }
    for (std::size_t q=0;q<line.size();++q) { const int i=line[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; for (int k=0;k<6;++k) { if ((k==0 && x==b.nx-1) || (k==1 && !x) || (k==2 && y==b.ny-1) || (k==3 && !y) || (k==4 && z==b.nz-1) || (k==5 && !z)) continue; const int j=i+side[k]; if (b.s[std::size_t(j)] && !seen[std::size_t(j)]) { seen[std::size_t(j)]=1; line.push_back(j); } } }
    for (std::size_t i=0;i<b.s.size();++i) if (b.s[i]>=kComb && !seen[i]) return false; return true;
}
}
int main() {
    const auto from=std::chrono::steady_clock::now(); const auto usual=people(20000,4), poor=people(20000,.02); const auto a=grown(place(9.81,22),usual), again=grown(place(9.81,22),usual); const auto& v=a.verdict;
    check(a.block.s==again.block.s,"the same seed, another home"); check(whole(a),"a piece hangs in the air"); check(v.people>.93*usual.people && v.people<1.05*usual.people,"not all have a place",v.people,usual.people);
    check(v.worst<=1,"it breaks",v.worst); check(v.foulest<1.3,"bad air",v.foulest); check(v.hotC<usual.highC+14,"too hot",v.hotC); check(v.ways>.01,"no free ways",v.ways); check(mass(a,1).good(),"cells for a scene");
    const auto flat=grown(place(9.81,22),poor).verdict; check(flat.highM<v.highM && flat.footM2>v.footM2,"dear ground makes no difference",flat.highM,v.highM);
    const auto heavy=grown(place(30,22),usual).verdict; check(heavy.solid>v.solid && heavy.worst<=1,"weight makes nothing thicker",heavy.solid,v.solid);
    const auto frost=grown(place(9.81,-25),poor).verdict, mild=flat; check(frost.deepM>mild.deepM || frost.skinM2/frost.people<mild.skinM2/mild.people,"frost makes no difference",frost.deepM,mild.deepM); check(frost.warmC>5,"they freeze",frost.warmC);
    auto many=usual; many.people=300000; const auto big=grown(place(9.81,22),many).verdict; check(big.ways>v.ways,"a greater home needs no more air",big.ways,v.ways); check(big.highM>v.highM,"more people, no higher",big.highM,v.highM);
    std::printf("%.0f people: %.0f m wide, %.0f high, %.0f deep; %.0f people: %.0f wide, %.0f high; %.1f s\n",v.people,v.wideM,v.highM,v.deepM,big.people,big.wideM,big.highM,std::chrono::duration<double>(std::chrono::steady_clock::now()-from).count()); std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

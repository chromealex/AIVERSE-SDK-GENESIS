// The hall, the vats and the water of a late town as matter for the scene (examples/world/LaterWorks.h).
//   c++ -std=c++20 -O2 -Isrc tests/LaterWorks.cpp -o later_works && ./later_works
#include "../examples/world/LaterWorks.h"
#include "../tools/world/later_table.h"
#include <chrono>
#include <cstdio>
#include <string>
using namespace aiverse::genesis; namespace late=genesis::world::late;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
int main(int argc, char** argv) {
    const std::string id=argc>1 ? argv[1] : "serpents"; const peoples::Row* r=nullptr; for (const auto& q:peoples::rows()) if (id==q.id) r=&q; if (!r) return 2;
    const auto t=peoples::story(*r,7); double y=-9900; while (y<t->until-25 && later::folk(*t,y).living<3.5) y+=50;      // the first years in which they plant walls
    auto s=later::site(later::folk(*t,y)); s.townHeads=650; s=later::amid(s,7,1500); auto clock=[t0=std::chrono::steady_clock::now()]() mutable { const auto n=std::chrono::steady_clock::now(); const double d=std::chrono::duration<double>(n-t0).count(); t0=n; return d; };
    const auto w=late::ground(*t,s,y); for (auto use:{late::Use::Hall,late::Use::Vats,late::Use::Water}) { clock(); const auto o=use==late::Use::Hall ? late::hall(s,7,1500,2) : late::yard(w,use,650,40,7,20000); const double looked=clock(); if (!o.any) { std::printf("%s does not pay, %.1f s\n",late::kUses[int(use)],looked); continue; }
        const auto m=o.mass(5); std::size_t full=0; double top=-1e9, low=1e9; for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.cells[m.at(i,j,k)].stuff) { ++full; top=std::max(top,m.z(k)); low=std::min(low,m.z(k)); }
        std::printf("%s: %d, %s, %.0f m wide, %.0f high, for %.0f, of use after %.1f years; %zu cells, %.1f s and %.1f s\n",late::kUses[int(use)],o.count,fabric::kNames[std::size_t(o.skin)],o.wideM,o.highM,o.heads,o.growsY,full,looked,clock());
        check(full>500 && std::fabs(top-o.highM)<.25*o.highM+1.5 && low<.5,"as high as told, down to the ground"); check(o.net>0 || use==late::Use::Hall,"a yard pays"); check(o.count>=1 && o.count<=6,"so many of them"); const auto n=o.mass(5); bool same=n.cells.size()==m.cells.size(); for (std::size_t i=0;same && i<n.cells.size();++i) same=n.cells[i].stuff==m.cells[i].stuff; check(same,"twice the same"); }
    std::printf(bad ? "%d failed\n" : "later works: ok\n",bad); return bad!=0;
}

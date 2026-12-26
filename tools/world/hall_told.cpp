// The roofs under which the peoples meet (src/Hall.h):  hall_told ROW [TRIALS] [SEED]
#include "../../src/Hall.h"
#include "later_table.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis;
int main(int c, char** v) {
    const int i=std::atoi(v[1]), trials=c>2 ? std::atoi(v[2]) : 6000, seed=c>3 ? std::atoi(v[3]) : 7; const auto& r=peoples::rows()[std::size_t(i)]; const auto st=peoples::story(r,7);
    for (int e=0;e<2;++e) { const double y=peoples::when(r,*st,e ? 18 : 3,e); if (y>1e8) { std::printf("%s %d: never\n",r.id,e); continue; } const auto s=hall::cloth(later::amid(later::site(peoples::folk(r,*st,y)),std::uint64_t(seed),2000)); const auto n=hall::need(s); const auto t0=std::chrono::steady_clock::now(); const auto k=hall::live(s,n,std::uint64_t(seed),trials); const auto& p=k.plan; const auto& o=k.sum; const double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        std::printf("%s %d heads=%.0f m2=%.0f clear=%.1f any=%d hours=%.0f (%.2f/head) sec=%.1f\n   %s of %s, posts %s: half=%.1f oval=%.2f corner=%.2f feet=%d grip=%.2f swing=%.1f rise=%.1f masts=%d mast=%.1f at=%.2f rim=%.1f pane=%.2f thick=%.3f solid=%.2f | high=%.1f span=%.1f mean thick=%.3f gives=%.2f t=%.0f open=%.0f\n  ",r.id,e,n.heads,n.m2,n.clearM,k.any,o.hours,o.hours/n.heads,sec,p.press ? "PRESSED" : "DRAWN",fabric::kNames[std::size_t(s.have[std::size_t(p.stuff)].kind)],fabric::kNames[std::size_t(s.have[std::size_t(p.bear)].kind)],p.halfM,p.oval,p.corner,p.feet,p.grip,p.swing,p.rise,p.masts,p.mastM,p.at,p.rim,p.pane,p.thickM,p.solid,o.high,o.spanM,o.thick,o.gives,o.kg/1000,o.open);
        const char* w[]{"skin","making","supports","ground","panes","dark","warm","land","sight"}; for (int q=0;q<hall::kWhys;++q) std::printf(" %s=%.0f",w[q],-o.why[std::size_t(q)]); std::puts(""); std::fflush(stdout); }
}

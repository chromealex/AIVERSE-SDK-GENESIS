// What unites and what is thrown, out of bonds between atoms (src/Fuels.h), and which pushes there are, out of what can press on what (src/Thrust.h). Run with a word to see all molecules.
#include "../src/Thrust.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace aiverse::genesis::thrust;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& m:atoms::molecules()) { const auto f=atoms::best(m); const std::string who="C"+std::to_string(m.c)+"H"+std::to_string(m.h)+"N"+std::to_string(m.n)+"O"+std::to_string(m.o); if (argc>1) std::printf("%s %.0f m/s, %.0f K, oxygen %.2f, alone %.2g J/kg\n",who.c_str(),f.exhaust,f.flameK,f.mix,atoms::alone(m));
        need(m.h<=4*m.c+3*m.n+2*m.o || m.heavy()==0,who,"more hydrogen than hands"); need(f.exhaust>=0 && f.exhaust*f.exhaust/2<=f.joule*(1+1e-9),who,"more pace than force"); need(f.flameK<5000,who,"hotter than what falls apart"); if (m.heavy()) need(f.exhaust<atoms::best(atoms::molecules().front()).exhaust,who,"faster than hydrogen"); }
    // What burns to water and nothing else gives nothing.
    { atoms::Molecule w; w.h=2; w.o=1; w.holds=926; need(atoms::best(w).exhaust<1,"water","burns"); }
    // Ours, in a void: powder, spirit, oil, the gas of rot, hydrogen; m/s. And the force of a kilogram of nuclei, J: 8.2e13 split, 3.4e14 fused.
    constexpr struct { int i; double pace, off; } marks[]{{0,1400,.12},{1,3300,.08},{2,3450,.08},{3,3600,.08},{4,4440,.08}}; for (const auto& k:marks) { const auto& b=bond(k.i); need(std::abs(std::sqrt(2*b.joule*b.share)/k.pace-1)<k.off,b.name.en,"not the pace of ours"); }
    need(std::abs(store(Store::Split).joule/8.2e13-1)<.12,"nuclei","split for another force than ours"); need(std::abs(store(Store::Fuse).joule/3.4e14-1)<.03,"nuclei","fused for another force than ours");
    need(bond(1).carbon==2 && bond(1).oxygens==1 && bond(3).hydrogen==4,"fuels","not what ferments and rots"); need(thrown(2).atom==54 && thrown(3).atom==18,"thrown","another gas than ours flies with");
    // Every push comes of one meeting of what presses, on what, whose and fed by what; no two are the same; light does not press on light.
    int count=0; bool seen[kPushes]{}; for (int f=0;f<4;++f) for (int o=0;o<5;++o) for (int w=0;w<2;++w) for (int b=0;b<4;++b) { const auto k=detail::way(Force(f),On(o),Whose(w),Fed(b)); if (!k.there) continue; ++count; need(!seen[int(k.push)],k.name.en,"comes about in two ways"); seen[int(k.push)]=true; need(On(o)!=On::Shine,k.name.en,"presses on light"); need(k.fine>=5 && k.fine<=12,k.name.en,"a fineness of no scale"); }
    need(count==kPushes,"pushes","one is not reached");
    if (argc<2) std::puts(bad ? "fuels: FAILED" : "fuels: ok"); return bad ? 1 : 0;
}

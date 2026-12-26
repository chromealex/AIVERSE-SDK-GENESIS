// What a nucleus gives and when a heap of heavy stone goes on by itself, against what was measured, and what follows from it for a people: src/Nuclei.h, docs/nuclei.md.
#include "../src/Nuclei.h"
#include "../src/Phenomena.h"
#include "../src/Strife.h"
#include "Peoples.h"
#include <cmath>
#include <cstdio>
#include <tuple>
using namespace aiverse::genesis;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* what, double v) { if (!ok) { ++bad; std::printf("FAILED nuclei: %s (%g)\n",what,v); } };
    const auto near=[&](const char* what, double v, double real, double off) { std::printf("%-46s %10.4g, measured %.4g\n",what,v,real); need(std::fabs(v/real-1)<=off,what,v); };
    using nuclei::Slow; using nuclei::chain;
    near("share that splits at a touch, now",nuclei::born(4.57),.0072,.03); near("the same two billion years ago",nuclei::born(2.57),.037,.06);
    near("a kilogram that splits, J",nuclei::splits(),8.1e13,.1); near("a kilogram that merges, J",nuclei::merges(),3.38e14,.02); near("work to sort 3.5 of a hundred out, a kilogram",nuclei::sorted(.0072,.035).parts,4.8,.12);
    for (const auto& [A,Z,really]:{std::tuple{235,92,true},{233,92,true},{239,94,true},{238,92,false},{232,90,false},{234,92,false}}) need(nuclei::splitsAtTouch(A,Z)==really,"which of them split at a touch",A);
    // Ours: not in water, however much of it; in very clean coal and in heavy water it goes, as it did in 1942 and 1944.
    const double ours=nuclei::born(4.57); need(chain(ours,Slow::Water).k<1,"no heap of ours in plain water",chain(ours,Slow::Water).k); near("the next round in coal",chain(ours,Slow::Carbon).k,1.08,.05); need(chain(ours,Slow::Heavy).k>1.1,"in heavy water",chain(ours,Slow::Heavy).k);
    { const auto h=nuclei::heap(ours,Slow::Carbon,200); std::printf("the first heap: %.1f m across, %.1f t; that of 1942 with its square lumps %.1f m, 40 t\n",2*h.radiusM,h.heavyKg/1e3,6.7); need(h.goes && h.radiusM>1.5 && h.radiusM<5 && h.heavyKg>5e3 && h.heavyKg<8e4,"the first heap",h.radiusM); }
    // Oklo: 1.8 to 2 billion years ago the ore lit by itself, and nowhere since. Without oxygen in the air water does not gather it.
    need(nuclei::wild(2.6,true,3e3),"ore lights in a young world",2.6); need(!nuclei::wild(4.57,true,2.1e4),"not in ours",4.57); need(!nuclei::wild(2.6,true,0),"not without oxygen",0); need(!nuclei::wild(2.6,false,3e3),"not in a dry one",0);

    // A people: who has no such stone has none of it, and none has the blow before it knows the heap and can sort.
    const auto all=peoples::all(); auto s=phenomena::stateOf(all[3].home,all[3].seed); s.wattWork=1e-3; s.craft=9; need(phenomena::bursts(s,true)==0,"nobody sorts so early",9); s.craft=11; need(phenomena::bursts(s,false)==0,"nor without the heap",0); const double blow=phenomena::bursts(s,true); std::printf("a year of work lays up %.3g J\n",blow); need(blow>1e11,"a year of work",blow);
    // Where a year of work lays up so much, a war costs both more than anything that could be taken, whoever is the stronger. That was not put in.
    strife::Host a; a.people=1e8; a.idle=.95; a.hand=20; a.watts=4000; auto b=a; b.people=2e7; const double free_=b.people*b.idle*b.hand, prize=.25*free_*23, burnt=strife::flash(b,blow,a.people); const double fight=strife::fighters(b)*2*a.hand*(1+strife::kDies*23), cost=fight+(burnt*3+burnt*strife::kUnder*23)*a.people*a.hand;
    strife::Quarrel q{prize,fight,fight,.95,.5}; need(strife::judge(q).ends!=strife::Ends::Peace,"the strong would take without it",prize/fight); q.costA=cost; std::printf("prize %.3g, cost %.3g without and %.3g with it, %.0f %% of their houses\n",prize,fight,cost,100*burnt); need(strife::judge(q).ends==strife::Ends::Peace,"and leaves it with it",cost/prize);
    std::printf(bad ? "nuclei: FAILED\n" : "nuclei: ok\n"); return bad ? 1 : 0;
}

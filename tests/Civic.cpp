// What a town needs beyond houses (src/Civic.h) against what was counted. The numbers were looked up before the comparison; what each was used for is said beside it.
#include "../src/Phenomena.h"
#include "../src/Civic.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis;
namespace { int bad=0; void need(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s\n",what); } }
bool within(double a, double b, double k) { return a<b*k && a>b/k; }
const civic::Place* find(const std::vector<civic::Place>& all, civic::What w) { for (const auto& p:all) if (p.what==w) return &p; return nullptr; }
}
int main() {
    // A town of England about 1300 to 1600.
    civic::Town t; t.heads=8000; t.landHeads=4e6; t.landKm2=1.3e5; t.hand=2.2; t.idle=.59; const auto all=civic::places(t);
    for (const auto& p:all) std::printf("%-34s heads to one %7.0f, %5.1f times a year for %.1f h, %7.0f m2, %s %s\n",p.name.en,p.per,p.times,p.hours,p.areaM2(),p.own ? "a house of its own;" : "no house of its own;",p.why.en);
    const auto *rite=find(all,civic::What::Rite), *court=find(all,civic::What::Court), *meet=find(all,civic::What::Meet); need(rite && court && meet && find(all,civic::What::Store) && find(all,civic::What::Seat),"a town of a kingdom has them all"); if (bad) return 1;
    // Norwich about 1300: some 60 parish churches for 5 to 10 thousand; about 200 to a congregation in York. Seen before the last change: it had been the known times a house, 745, and wrong.
    std::printf("a congregation %.0f, counted 80 to 250\n",rite->per); need(within(rite->per,170,2),"a congregation");
    // Athens: forty assemblies a year, 6000 of some 30000 citizens at once. A town council sat weekly. No more than that was known when the law was written.
    std::printf("meetings a year %.0f, Athens 40\n",meet->times); need(within(meet->times,40,3.5),"meetings");
    // Inequality: twenty-eight peoples before industry, 24 to 64, 46 on average (Milanovic, Lindert and Williamson 2011). The three quarters are theirs, the income is not.
    std::printf("Gini %.2f, counted .46 on average\n",civic::apart(t).rich); need(civic::apart(t).rich>.24 && civic::apart(t).rich<.64,"rich and poor");
    // What must follow, whatever the numbers.
    civic::Town v=t; v.heads=100; v.landHeads=400; v.landKm2=50; v.words=false; v.stored=0; const auto few=civic::places(v); need(!find(few,civic::What::Court) && !find(few,civic::What::Rite) && !find(few,civic::What::Seat),"a hamlet without a ruler needs neither judge nor rites for strangers"); need(find(few,civic::What::Meet) && !find(few,civic::What::Meet)->own,"a hamlet meets where it is");
    civic::Town w=t; w.stored=0; w.words=false; need(!find(civic::places(w),civic::What::Store),"nothing to tax, no treasury"); need(civic::apart(w).kin>civic::apart(t).kin+.3,"without a judge kin live together");
    civic::Town r=t; r.knows=60; need(find(civic::places(r),civic::What::Rite)->per<rite->per,"who knows fewer has smaller congregations"); civic::Town big=t; big.heads=8e5; need(find(civic::places(big),civic::What::Court)->own && find(civic::places(big),civic::What::Court)->per<big.heads,"a great city has several courts");
    among::Got g; g.raids=.2; g.band=30; g.what=1; need(civic::raids(t,g).year<civic::raids(v,g).year,"a town is raided less often than a village"); need(civic::raids(t,among::Got{}).year==0,"nobody robs");
    std::puts(bad ? "civic: FAILED" : "civic: ok"); return bad!=0;
}

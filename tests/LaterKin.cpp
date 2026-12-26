// The same late house for others (src/LaterKin.h) and who gets which house of a town (examples/world/Whose.h): what differs, differs for a reason.
//   c++ -std=c++20 -O2 tests/LaterKin.cpp -o later_kin && ./later_kin
#include "../tools/world/later_check.h"
#include "../tools/world/later_table.h"
#include "../examples/world/Whose.h"
#include "LaterKin.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; namespace ab=genesis::world::abode;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
int main() {
    const peoples::Row* fly=nullptr; for (const auto& r:peoples::rows()) if (std::string(r.id)=="aera") fly=&r; if (!fly) return 2;
    const auto tale=peoples::story(*fly,7); const auto s=later::amid(later::site(peoples::folk(*fly,*tale,peoples::when(*fly,*tale,18,true))),7,3000); const auto root=later::live(s,7,4000); check(root.any,"there is a house to begin with"); std::printf("the first: %.0f heads, %.0f m high, %d bays\n",root.sum.heads,root.sum.high,int(root.plan.bays.size()));
    // Fewer who share it build a smaller house, and it is theirs: no hollow of the great one stays empty.
    const auto ask=[&](double heads, double means, double sky) { later::Need n; n.heads=heads; n.means=means; n.sky=sky; return later::fitted(n.on(s),root.plan,7,2500); }; const double all=root.sum.heads;
    const auto few=ask(all*.1,1,1), half=ask(all*.5,1,1), rich=ask(all*.1,2.4,1), again=ask(all*.1,1,1); check(few.any && half.any && rich.any,"each of them finds a house"); check(few.sum.heads<half.sum.heads && few.sum.m2<half.sum.m2,"fewer heads, less floor"); check(rich.sum.m2/rich.sum.heads>1.5*few.sum.m2/few.sum.heads,"who has more has more room"); check(again.sum.net==few.sum.net,"the same numbers, the same house"); check(few.plan.bear==root.plan.bear && few.plan.skin==root.plan.skin,"their way to build stays");
    std::printf("others: %.0f heads %.0f m2 %.0f m, %.0f heads %.0f m2 %.0f m, rich %.0f heads %.0f m2 %.0f m\n",few.sum.heads,few.sum.m2,few.sum.high,half.sum.heads,half.sum.m2,half.sum.high,rich.sum.heads,rich.sum.m2,rich.sum.high);
    // Eight others are eight houses, spread over all sizes and means.
    { const auto f=fortune::of(.4); double lo=1e9, hi=0, poor=9, wealthy=0; for (int k=0;k<8;++k) { const auto n=later::need(f,4,800,k); lo=std::min(lo,n.heads); hi=std::max(hi,n.heads); poor=std::min(poor,n.means); wealthy=std::max(wealthy,n.means); } check(hi>6*lo && wealthy>1.5*poor,"others are unlike each other"); }
    // Who lives on a lot: means average to one, neighbours have about the same, the fit prefers one's own size and never a house of a later year.
    { const ab::Whose w(.4,300); double sum=0, near=0, far=0; int n=0; for (int i=0;i<3000;++i) { const double x=(i%60)*31., y=(i/60)*31.; const double m=w.means(x,y,std::uint64_t(i)+9); sum+=m; ++n; near+=std::fabs(m-w.means(x+15,y,std::uint64_t(i)+90001)); far+=std::fabs(m-w.means(x+900,y+700,std::uint64_t(i)+70001)); } std::printf("means %.2f, apart near %.2f far %.2f\n",sum/n,near/n,far/n); check(std::fabs(sum/n-1)<.25,"means average to one"); check(near<far,"rich live near rich"); check(ab::Whose(1,300).means(5,5,1)>0,"all share all");
      ab::Comer c; c.heads=40; c.means=1; c.built=200; ab::House own{40,1,100,20,12,1}, big=own, late=own; big.heads=400; late.built=250; check(ab::misfit(c,own)<ab::misfit(c,big) && ab::misfit(c,late)>1e8,"one's own size, one's own time"); double old=0, fresh=0; for (int i=0;i<200;++i) { old+=w.wear(-900,1,std::uint64_t(i)); fresh+=w.wear(298,1,std::uint64_t(i)); } check(fresh<.1*old,"a new house is clean"); }
    std::printf(bad ? "%d failed\n" : "later kin: ok\n",bad); return bad!=0;
}

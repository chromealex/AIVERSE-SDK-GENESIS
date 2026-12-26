// The smooth way, src/Track.h: the ground bears it, nothing in it breaks, and it lies on the ground from end to end.
#include "../src/Track.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

using namespace aiverse::genesis;
int main() {
    int bad=0, laid=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& q:peoples::all()) { const auto home=phenomena::with(q.home,q.seed); const auto story=choice::live(home,-10000,9000); const goods::Years years(home,story,q.seed); for (const double year:{1000.,4000.,7000.}) { const auto t=years.at(year); const auto who=std::string(q.name)+" "+std::to_string(int(year)); if (t.of(goods::Make::Iron).price<=0) continue;
        const auto soil=under::soil(t); const track::Ask a{9000,1.4,.07,int(goods::Make::Iron)}; auto heavy=a; heavy.wheelN*=6; const auto w=track::seek(t,soil,a), h=track::seek(t,soil,heavy); if (!w.known) continue; ++laid; const auto& tie=t.stuff[std::size_t(w.tie)]; const double P=2*a.wheelN;
        need(P/((w.tieWideM+w.bedM)*(2*w.overM+w.bedM))<=soil.most/cabin::kSafe*1.001 || w.tieWideM+w.bedM>w.stepM,who,"the ground gives way under it"); need(P*w.overM/4*6/(w.tieWideM*w.tieHighM*w.tieHighM)<=tie.pa/cabin::kSafe*1.001,who,"a tie breaks"); need(w.tieLongM>w.gaugeM && w.stepM>w.tieWideM && w.sinkM<w.tieHighM,who,"ties that do not hold two rails"); if (h.known) need(h.work>w.work,who,"six times the load costs no more"); 
        // Over hills: under the bed it is even, beside it no steeper than earth lies, far away as it was, and as much is dug as is heaped up.
        std::vector<double> hills; for (int i=-40;i<=40;++i) hills.push_back(1.4*std::sin(i*.13)+.02*i); const auto g=track::grade(hills,1,.03,w); double moved=0; for (int i=-40;i<=40;++i) { const double was=hills[std::size_t(i+40)]; moved+=g.at(i)-was; need(std::fabs(g.shaped(i,0,was)-g.at(i))<1e-9,who,"a rail hangs in the air"); need(std::fabs(g.shaped(i,g.halfM+60,was)-was)<1e-9,who,"earth is moved far away"); need(std::fabs(g.shaped(i,g.halfM+1,was)-g.at(i))<=1/track::kFall+1e-9,who,"a bank that slides"); } need(std::fabs(moved)<1e-6,who,"earth from nowhere"); need(std::fabs(g.rise)<=.03,who,"too steep"); } }
    need(laid>0,"all","nobody lays a rail"); std::puts(bad ? "track: FAILED" : "track: ok"); return bad ? 1 : 0;
}

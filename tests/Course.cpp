// Stages of a history out of what a people did (src/Course.h): nobody hands them a list of ages.
#include "../examples/world/ChoicePeople.h"
#include "../src/Course.h"
#include <cstdio>
#include <cstring>
#include <set>
using namespace aiverse::genesis; namespace ph=phenomena; using course::Side;
static int bad=0; static void need(bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } }

/// A life made by hand: hundred years for a row.
static choice::Story made(int n) { choice::Story s; for (int i=0;i<n;++i) { choice::Year y; y.year=i*5; y.people=1e6; y.eats=(int(choice::Kind::Food)<<9); s.years.push_back(y); } return s; }

int main() {
    const auto all=genesis::world::people::peoples(); const auto& home=all[3].home; const ph::Tale none;
    // Who never changes anything has one stage, and no list of what is still to come.
    { const auto c=course::of(home,made(400),none); need(c.stages.size()==1 && c.stages[0].turns.empty(),"no change","has stages"); need(course::told(c.stages[0],true)=="кормит то, что растёт само, работают сами","no change","told wrong"); }
    { need(course::of(home,choice::Story{},none).stages.empty(),"no years","has stages"); }
    // A lead that is lost within a life was none; one that is kept begins a stage; two within a life are one change.
    { const int sown=(int(choice::Kind::Food)<<9)|(fare::Sown<<5); auto s=made(400); for (int i=100;i<108;++i) s.years[std::size_t(i)].eats=sown; need(course::of(home,s,none).stages.size()==1,"forty years","begin a stage");
      for (int i=200;i<400;++i) s.years[std::size_t(i)].eats=sown; auto c=course::of(home,s,none); need(c.stages.size()==2 && c.stages[1].from==1000 && c.stages[1].turns[0].side==Side::Food,"fields","begin no stage");
      course::Kept k{{0,0},{1040,.8}}; c=course::of(home,s,none,nullptr,nullptr,&k); need(c.stages.size()==2 && c.stages[1].turns.size()==2,"fields and marks in one life","are two stages"); k[1].first=1500; c=course::of(home,s,none,nullptr,nullptr,&k); need(c.stages.size()==3,"marks later","are no stage"); }
    // Five peoples: each has an order of its own, and none is told that it must follow the others.
    std::set<std::string> orders; for (std::size_t i=0;i<all.size();++i) {
        const auto& p=all[i]; const auto h=ph::with(p.home,p.seed); const auto s=choice::live(h,-10000,6000); /* until all have left their planet: Lethe does so about 4800 */ const auto t=ph::unfold(h,s,p.seed); const auto c=course::of(h,s,t); std::string order; double last=-1e9;
        std::printf("%s\n",p.name); for (const auto& q:c.stages) { std::printf("  %6.0f %s\n",q.from,course::told(q,false).c_str()); need(q.from>last && q.to>q.from,p.name,"stages out of order"); if (last>-1e8) need(q.from-last>=h.folk.lives,p.name,"a stage shorter than a life"); last=q.from; for (const auto& e:q.turns) { need(e.was!=e.is,p.name,"a change that is none"); order+=std::to_string(int(e.side))+":"+std::to_string(e.is)+" "; } }
        need(c.stages.size()>=4,p.name,"hardly any history"); orders.insert(order); const auto again=course::of(h,s,t); need(again.stages.size()==c.stages.size() && course::told(again.stages.back(),true)==course::told(c.stages.back(),true),p.name,"not the same twice");
        for (const auto& q:c.stages) if (q.leads[1]>=16) { const auto* n=t.at(q.to); need(n!=nullptr,p.name,"led by a force nobody has"); } }
    need(orders.size()==all.size(),"five peoples","share a history");
    std::puts(bad ? "course: FAILED" : "course: ok"); return bad ? 1 : 0;
}

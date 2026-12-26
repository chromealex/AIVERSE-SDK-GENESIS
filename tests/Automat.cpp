// Clocks, reckoning and things that mind themselves, src/Automat.h: what physics allows of each, that nothing is better than it can be, and when the Earth and the others come to it. Run with a word to see all finds.
#include "../src/Automat.h"
#include "Peoples.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace go=aiverse::genesis::goods; namespace dv=aiverse::genesis::devise; namespace am=aiverse::genesis::automat; using am::Pull; using am::Gate;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    // What is left to hands falls as they reckon more, and never to nothing; hard to see is harder than easy to see.
    { namespace mi=aiverse::genesis::mind; double was=1; for (double s=1;s<1e18;s*=10) { const double h=mi::hands(s,mi::kStar); need(h>0 && h<=was,"mind","more hands with more reckoning"); was=h; } need(mi::hands(0,mi::kStar)==1 && mi::hands(1e14,mi::kStar)<.01 && mi::hands(1e5,mi::kStar)>.4,"mind","how much is left to hands"); need(mi::enough(1e6,mi::kMind[2].asks())<mi::enough(1e6,mi::kMind[8].asks()),"mind","raising is seen easier than drilling"); }
    for (const auto& p:peoples::all()) {
        const std::string who=p.name; const auto home=aiverse::genesis::phenomena::with(p.home,p.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const double up=aiverse::genesis::choice::upYear(story), end=up+400; go::Years years(home,story,p.seed);
        go::Frame body; body.massKg=p.home.ground.bodyKg; body.gravityG=p.home.ground.gravityG; const auto life=dv::unfold(years,body,-10000,end,50); const auto minds=am::unfold(years,life,body); const auto again=am::unfold(years,life,body);
        if (argc>1) for (const auto& f:minds.finds) std::printf("%s %6.0f %s\n",p.name,f.year,am::told(f,false).c_str());
        need(minds.finds.size()==again.finds.size() && minds.years.size()==life.years.size(),who,"another life from the same seed"); for (std::size_t i=0;i<std::min(minds.finds.size(),again.finds.size());++i) need(minds.finds[i].year==again.finds[i].year && minds.finds[i].what==again.finds[i].what,who,"another order from the same seed");
        const auto found=[&](int kind, int what) { for (const auto& f:minds.finds) if (f.kind==kind && f.what==what) return f.year; return 1e9; };
        double truth=1, had=1; for (std::size_t i=0;i<minds.years.size();++i) { const auto& m=minds.years[i]; const auto& c=life.years[i];
            need(std::isfinite(m.strayDay+m.placeKm+m.stepsAboard+m.stepsTown+m.stepJ+m.all+m.makers) && m.stepsTown>=0,who,"numbers"); need(m.trueM<=truth*(1+1e-9) && m.trueM<=c.fineM*(1+1e-9) && m.trueM>1e-10,who,"they work less truly than before"); truth=m.trueM;
            need(m.all>0 && m.all<=1 && m.makers>0 && m.makers<=1,who,"more hands than there were"); for (double l:m.left) need(l>.02 && l<=1,who,"a work that needs nobody"); if (m.year<std::min(-3000.,up-1000)) need(m.all>.999 && m.stepsTown==0,who,"machines that mind themselves among the first");
            // No step for less than a charge can be told from warmth: a thousand gates, each some hundreds of kT.
            if (m.stepsTown>0) need(m.stepJ>3e3*4e-21*10,who,"reckons for less than warmth allows"); if (m.clock.there && !m.clock.carried) need(m.clock.pull==Pull::Shade || m.clock.pull==Pull::Flow || m.clock.pull==Pull::Fire || m.clock.pull==Pull::Weight,who,"a clock of no kind"); if (m.clock.there && m.carried.there) need(m.clock.stray<=m.carried.stray*(1+1e-9),who,"the best is not the best"); had=std::min(had,m.all); }
        need(had<.6,who,"no work ever minds itself"); need(minds.at(end).left[std::size_t(dv::Need::True)]<.9,who,"nothing ever guides itself true"); need(found(0,int(Pull::Shade))<found(0,int(Pull::Weight)),who,"a swing before a shade");
        // What needs something else comes after it.
        for (int g=int(Gate::Void);g<=int(Gate::Grain);++g) if (found(1,g)<1e8) need(years.tale.knew(aiverse::genesis::phenomena::Turn::Rub,found(1,g)) || years.tale.knew(aiverse::genesis::phenomena::Turn::Induce,found(1,g)) || years.tale.knew(aiverse::genesis::phenomena::Turn::Eel,found(1,g)),who,"charges shut before charges are known");
        const auto old=minds.at(-9000), late=minds.at(end); need(am::level(old)==0 && am::level(late)>2 && late.clock.there && (!old.clock.there || late.strayDay<old.strayDay),who,"does not learn to reckon or to tell time");
        if (who=="Lethe") need(found(1,int(Gate::Void))>1e8 || found(1,int(Gate::Void))>up,who,"glass and current it has not");
        // The Earth is the measure, and one draw is no measure: the middle of forty lives. In brackets what was: swing by weight 1656, by a strip 1675, teeth that reckon 1623, charge in a void 1906, in a crystal 1947, body that rings 1927.
        if (who=="Earth") { constexpr int kLives=41; struct Mark { int kind, what; double from, to; const char* name; }; constexpr Mark marks[]{{0,int(Pull::Weight),1350,1850,"a mass that swings by its weight is not of its time"},{0,int(Pull::Bend),1400,1900,"a mass on a strip is not of its time"},{1,int(Gate::Lever),1250,1800,"teeth that reckon are not of their time"},{1,int(Gate::Void),1700,2050,"a charge in a void is not of its time"},{1,int(Gate::Grain),1800,2100,"a charge in a crystal is not of its time"},{0,int(Pull::Ring),1800,2100,"a body that rings is not of its time"},{2,int(am::Sense::Turning),1300,1950,"what minds its turning is not of its time"}};
            std::array<std::vector<double>,std::size(marks)> when; for (int i=0;i<kLives;++i) { years.seed=1000+std::uint64_t(i)*77; const auto l=dv::unfold(years,body,-10000,2300,50); const auto m=am::unfold(years,l,body); for (std::size_t k=0;k<std::size(marks);++k) { double at=1e9; for (const auto& f:m.finds) if (f.kind==marks[k].kind && f.what==marks[k].what) at=f.year; when[k].push_back(at); } }
            for (std::size_t k=0;k<std::size(marks);++k) { std::sort(when[k].begin(),when[k].end()); const double mid=when[k][kLives/2]; if (argc>1) std::printf("Earth, middle of %d: %.0f %s\n",kLives,mid,am::told({mid,marks[k].kind,marks[k].what},false).c_str()); need(mid>=marks[k].from && mid<=marks[k].to,who,marks[k].name); } }
    }
    if (argc<2) std::puts(bad ? "automat: FAILED" : "automat: ok"); return bad ? 1 : 0;
}

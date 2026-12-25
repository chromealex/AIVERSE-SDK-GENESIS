// What a people holds and wears, src/Goods.h: the Earth comes to its own tools in their order, other bodies and planets to others. Run with a word to see all by years.
#include "../src/Goods.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace go=aiverse::genesis::goods; using go::Work; using go::Hold; using go::Make; using go::Act; using aiverse::genesis::weigh::No;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& p:peoples::all()) {
        const std::string who=p.name; const auto home=aiverse::genesis::phenomena::with(p.home,p.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const double up=aiverse::genesis::choice::upYear(story); const go::Years years(home,story,p.seed);
        go::Frame body; body.massKg=p.home.ground.bodyKg; body.gravityG=p.home.ground.gravityG; body.foodW=110*std::pow(body.massKg/66,.75);
        std::vector<go::Frame> bodies(1,body); { auto f=body; f.hold=Hold::Coil; f.grip=.8; f.edge=5e7; f.hands=4; bodies.push_back(f); f=body; f.hold=Hold::Pincer; f.edge=1.5e9; f.shell=1; bodies.push_back(f); f=body; f.hold=Hold::Twigs; f.grip=.4; f.massKg=3; f.heightM=.4; f.arm=.15; f.crew=6; bodies.push_back(f); f=body; f.wet=true; f.hold=Hold::Coil; bodies.push_back(f); f=body; f.fur=1; bodies.push_back(f); }
        for (const double year:{-12000.,-9000.,-3000.,0.,up-400,up+100}) { const auto then=years.at(year); if (argc>1) std::printf("== %s %.0f\n",p.name,year);
            for (std::size_t b=0;b<bodies.size();++b) { const auto& f=bodies[b];
                for (int w=0;w<go::kWorks;++w) { const auto all=go::tools(then,f,Work(w)); need(!all.empty(),who,"no way at all"); if (all.empty()) continue; double last=1e30; bool ended=false; for (const auto& t:all) { if (t.no!=No::None) { ended=true; continue; } need(!ended,who,"what cannot be stands before what can"); need(std::isfinite(t.net+t.cost+t.kg+t.faster) && t.kg>=0 && t.cost>=0,who,"numbers of a tool"); need(t.net<=last+1e-9,who,"tools out of order"); last=t.net; }
                    if (argc>1 && all[0].no==No::None) std::printf("  body %zu %s: %s\n",b,go::kWorkSaid[std::size_t(w)].en,go::told(all[0],false).c_str());
                    if (f.wet) need(all[0].act!=Act::Burn && all[0].act!=Act::Spark,who,"fire or sparks under water"); }
                const auto dress=go::wear(then,f); need(!dress.empty(),who,"nothing to wear, not even nothing"); if (dress.empty()) continue; const auto& w=dress[0]; need(w.no==No::None && std::isfinite(w.net+w.kg+w.clo) && w.kg>=0 && w.kg<f.massKg*.5,who,"numbers of a dress"); if (argc>1) std::printf("  body %zu wears: %s\n",b,go::told(w,false).c_str());
                if (b==5) need(w.clo<=go::wear(then,bodies[0])[0].clo+1e-9,who,"a furred one wears more than a bare one"); } }
        // Asked twice, and in any order, it answers the same.
        { const auto a=go::tools(years.at(-3000),body,Work::Cut), b=go::tools(years.at(-3000),body,Work::Cut); need(a.size()==b.size() && a[0].id==b[0].id && a[0].net==b[0].net,who,"not the same twice"); }
        if (who=="Earth") { const auto best=[&](double y, Work w) { return go::tools(years.at(y),body,w)[0]; };
            need(best(-9000,Work::Shape).edge==Make::Flint,who,"stone is not worked with split stone at first"); need(best(1000,Work::Shape).edge==Make::Iron || best(1200,Work::Shape).edge==Make::Iron,who,"no iron tools"); need(best(200,Work::Dig).edge==Make::Iron && best(200,Work::Dig).act==Act::Draw,who,"no plough of iron behind a beast"); need(best(-9000,Work::Dig).act!=Act::Draw && best(-9000,Work::Dig).edge!=Make::Iron,who,"plough or iron far too soon"); need(best(-500,Work::Dig).act!=Act::Drive,who,"driven shovels far too soon"); need(go::wear(years.at(1000),body)[0].stuff==Make::Thread,who,"no woven clothes"); need(go::wear(years.at(-9000),body)[0].stuff!=Make::Thread,who,"woven far too soon"); }
        if (who=="Lethe") for (int w=0;w<go::kWorks;++w) for (const double y:{0.,up-400}) need(go::tools(years.at(y),body,Work(w))[0].edge!=Make::Iron,who,"iron where there is hardly any");
    }
    if (argc<2) std::puts(bad ? "goods: FAILED" : "goods: ok"); return bad ? 1 : 0;
}

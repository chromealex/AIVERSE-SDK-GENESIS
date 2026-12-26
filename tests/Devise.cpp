// Devices out of mechanics alone, src/Devise.h: the joints that geometry leaves, work that is never won, and the order in which the Earth and the others find them. Run with a word to see all finds.
#include "../src/Devise.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace go=aiverse::genesis::goods; namespace dv=aiverse::genesis::devise; using dv::Pair; using dv::Tie; using dv::Need; using dv::From; using dv::Move;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    // No joint makes work out of nothing, and every row hangs together.
    for (const auto& j:dv::joints()) need(j.keep>0 && j.keep<1 && j.most>0 && j.fine>0,"joints","a joint that loses nothing"); need(dv::joints().size()<64,"joints","more than a row can number");
    for (int m=0;m<dv::kMoves;++m) for (const auto& r:dv::detail::rows(Move(m))) { int at=m; bool end=false; for (const int k:r) { if (k<0) { end=true; continue; } need(!end,"rows","a gap"); need(int(dv::joints()[std::size_t(k)].in)==at,"rows","motions that do not fit"); at=int(dv::joints()[std::size_t(k)].out); } }
    for (const auto& p:peoples::all()) {
        const std::string who=p.name; const auto home=aiverse::genesis::phenomena::with(p.home,p.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const double up=aiverse::genesis::choice::upYear(story); const go::Years years(home,story,p.seed);
        go::Frame body; body.massKg=p.home.ground.bodyKg; body.gravityG=p.home.ground.gravityG; const auto life=dv::unfold(years,body,-10000,up+100,50);
        if (argc>1) for (const auto& f:life.finds) std::printf("%s %6.0f %s: %s\n",p.name,f.year,dv::kWant[std::size_t(f.by.need)].name.en,dv::told(f.by,false).c_str());
        const auto when=[&](auto is) { for (const auto& c:life.years) if (is(c)) return c.year; return 1e9; };
        double sown=1e9; for (const auto& c:story.choices) if (!c.learnt && c.what.kind==aiverse::genesis::choice::Kind::Food && c.what.form) sown=std::min(sown,c.year);      // the peoples begin to plant thousands of years apart, so their engines are counted from there
        double fine=1; for (const auto& c:life.years) { need(c.fineM<=fine*(1+1e-9) && c.fineM>1e-10,who,"they work less truly than before"); fine=c.fineM; for (std::size_t n=0;n+1<std::size_t(dv::kNeeds);++n) { need(std::isfinite(c.hours[n]) && c.hours[n]>0 && (c.bare[n]<=0 || c.hours[n]<=c.bare[n]*1.001),who,"a device worse than none"); const auto& d=c.by[n]; if (d.row[0]>=0) need(d.keep>0 && d.keep<1 && d.kg>=0,who,"more work out than in"); if (d.from==From::Town || d.from==From::Aboard) need(c.year>sown+3500,who,"engines among the first"); /* 4000 was set by eye under the slower pace; a hundred and more lives after the first field */ } }
        need(when([](const dv::Can& c) { return c.uses[0] || c.uses[1] || c.uses[2] || c.uses[3] || c.uses[4] || c.uses[5] || c.uses[7]; })<up-3000,who,"nothing found for thousands of years"); need(life.at(up).of(Need::Ground)<life.at(-10000).of(Need::Ground)*.1,who,"digs no faster than with a stick");
        // What one find opens: before anything screws, something has turned or shifted.
        const double screw=when([](const dv::Can& c) { return c.has(Pair::Screw,Tie::Shape) || c.has(Pair::Screw,Tie::Roll) || c.has(Pair::Screw,Tie::Fluid); }); double first=1e9; for (int t=0;t<dv::kTies;++t) first=std::min(first,when([&](const dv::Can& c) { return c.has(Pair::Turn,Tie(t)) || c.has(Pair::Shift,Tie(t)); })); need(first<screw,who,"the screw before the turn");
        for (const double y:{-9000.,-1000.,up-100}) { const auto n=dv::numbers(life.at(y),years.at(y),body); need(n.soil>=1 && n.rock>=1 && n.liftKg>0 && n.carryKg>0 && n.cutPa>0 && std::isfinite(n.heatHoursMJ+n.liftHoursJ+n.coolHoursMJ),who,"numbers for the builders"); if (y<-8000) need(n.sheetM==0 && n.coolHoursMJ==0 && n.liftM==0,who,"glass, cold or a hoist among the first"); }
        if (who=="Earth") { const double spin=when([](const dv::Can& c) { return c.of(Need::Twist)<c.bare[std::size_t(Need::Twist)]*.5; }), cart=when([](const dv::Can& c) { const auto& d=c.by[std::size_t(Need::Carry)]; for (const int k:d.row) if (k>=0 && dv::joints()[std::size_t(k)].pair==Pair::Turn && dv::joints()[std::size_t(k)].tie==Tie::Roll) return true; return false; }), digger=when([](const dv::Can& c) { return c.by[0].from==From::Aboard; });
            need(spin>-9500 && spin<-2500,who,"spinning is not of its time"); need(cart>-8000 && cart<0,who,"rolling loads are not of their time"); need(screw>-1500 && screw<800,who,"the screw is not of its time"); need(digger>1300 && digger<2000,who,"digging by an engine is not of its time"); }
    }
    if (argc<2) std::puts(bad ? "devise: FAILED" : "devise: ok"); return bad ? 1 : 0;
}

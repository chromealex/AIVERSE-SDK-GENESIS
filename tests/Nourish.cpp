// What a harvest carries off and what it costs to have it back out of the air, against measured numbers: src/Nourish.h, docs/nourish.md.
#include "../src/Fare.h"
#include "../src/Phenomena.h"
#include "Peoples.h"
#include <cmath>
#include <cstdio>
using namespace aiverse::genesis;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* what, double v) { if (!ok) { ++bad; std::printf("FAILED nourish: %s (%g)\n",what,v); } };
    const auto near=[&](const char* what, double v, double real, double off) { std::printf("%-46s %10.4g, measured %.4g\n",what,v,real); need(std::fabs(v/real-1)<=off,what,v); };
    // The tables of Larson and Dodge (1923) at 500 C; oxide of nitrogen in air by Nernst; the arc of Birkeland and Eyde.
    near("joined at 773 K, 100 atmospheres",nourish::crushed(773,100),.106,.2); near("at 200",nourish::crushed(773,200),.183,.15); near("at 300",nourish::crushed(773,300),.264,.1); near("oxide in air at 3000 K",nourish::joins(3000),.044,.15);
    near("a kilogram by the arc, J",nourish::spark().joule,2.4e8,.25); near("a kilogram with hydrogen, J",nourish::press(200).joule,4.2e7,.2); need(nourish::crushed(900,200)<nourish::crushed(700,200),"heat drives it apart",0);
    need(nourish::cheapest(true,true,5).joule==0,"nobody has it early",5); need(nourish::cheapest(true,false,9).spark,"the arc without hydrogen",9); need(!nourish::cheapest(true,true,9).spark,"the cheaper of the two",9);

    // A field: with poor seed the ground gives all it takes, with good seed it does not, and only what is made fills the gap.
    const auto all=peoples::all(); for (const auto& p:all) { const auto field=[&](double living, bool made) { return fare::field(p.home.ground,1e13,2e13,fare::Sown,false,living,p.home.folk.foodW,1,made); }; const auto poor=field(2,false), poor2=field(2,true), good=field(8,false), good2=field(8,true); if (poor.no!=weigh::No::None) continue;
        std::printf("%-6s poor seed %.3g fed, good %.3g, with made %.3g at %.1f kg a head\n",p.name,poor.most,good.most,good2.most,good2.feedKg); need(poor.most==poor2.most && poor2.feedKg==0,"poor seed asks for nothing",poor2.feedKg); need(good.most>poor.most,"good seed still feeds more",good.most); need(good2.most>2*good.most && good2.feedKg>0,"made fills the gap",good2.feedKg); }
    std::printf(bad ? "nourish: FAILED\n" : "nourish: ok\n"); return bad ? 1 : 0;
}

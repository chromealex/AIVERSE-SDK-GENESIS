// How a people moves loads and itself, src/Carriage.h: the Earth goes from the back to the wheel, the rail and the wing in their order. Run with a word to see all by years.
#include "../src/Carriage.h"
#include "Peoples.h"

#include <cstdio>
#include <string>

namespace go=aiverse::genesis::goods; namespace ca=aiverse::genesis::carriage; using ca::Bear; using ca::Push; using ca::Fuel; using ca::Way; using aiverse::genesis::weigh::No;

int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& p:peoples::all()) {
        const std::string who=p.name; const auto home=aiverse::genesis::phenomena::with(p.home,p.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const double up=aiverse::genesis::choice::upYear(story); const go::Years years(home,story,p.seed);
        go::Frame body; body.massKg=p.home.ground.bodyKg; body.gravityG=p.home.ground.gravityG; body.loadKg=22*std::pow(body.massKg/66,.67)/body.gravityG;
        auto wet=body; wet.wet=true; auto still=body; still.rooted=true;
        for (const double year:{-9000.,-1000.,1000.,up-300,up+100}) { const auto then=years.at(year); const auto routes=ca::routes(then);
            for (const auto& f:{body,wet,still}) for (const auto& r:routes) { const auto all=ca::ways(then,f,r); need(!all.empty(),who,"no way at all"); double last=0; bool ended=false; std::vector<int> ids; for (const auto& c:all) { ids.push_back(c.id); if (c.no!=No::None) { ended=true; continue; } need(!ended,who,"what cannot be stands before what can"); need(c.tonKm>=last,who,"out of order"); last=c.tonKm;
                    need(std::isfinite(c.tonKm+c.tareKg+c.watts) && c.tonKm>0 && c.loadKg>0 && c.mps>0 && c.crew>0,who,"numbers"); need(f.wet || r.sea==(c.way==Way::Sea || (r.sea && c.way==Way::Air)),who,"over the sea by land"); need(c.way!=Way::Water || (r.river && !f.wet),who,"a boat where no river is"); need(!f.wet || (c.way!=Way::Air && c.push!=Push::Sail && c.fuel!=Fuel::Burn),who,"those of the water fly, sail or burn"); need(!f.rooted || c.push!=Push::Walk,who,"the rooted walk");
                    // Nothing is moved for less force than drag times pace asks.
                    if (c.fuel!=Fuel::Food && c.fuel!=Fuel::None) need(c.watts>=c.drag*(c.loadKg+c.tareKg*.3)*f.gravityG*9.8*(f.wet ? ca::detail::kSunk : 1)*c.mps*.6,who,"goes on less force than its drag asks"); if (c.bear==Bear::Wing) need(c.drag>=1/20.-1e-9 && c.mps>=13,who,"a wing too good to be true"); }
                std::sort(ids.begin(),ids.end()); need(std::adjacent_find(ids.begin(),ids.end())==ids.end(),who,"one number for two ways"); if (year<-8000 && !f.rooted && !f.wet && !r.sea && !r.river) need(all[0].bear==Bear::Back && all[0].push==Push::Walk,who,"does not begin on foot"); } }
        const auto past=ca::history(years,body,-10000,up+400); if (argc>1) for (const auto& m:past) std::printf("%s %6.0f route %d: %s\n",p.name,m.year,m.route,ca::told(m.by,false).c_str());
        const auto first=[&](auto is) { for (const auto& m:past) if (is(m.by)) return m.year; return 1e9; };
        if (who=="Earth") { const double cart=first([](const ca::Carrier& c) { return c.bear==Bear::Roll; }), sail=first([](const ca::Carrier& c) { return c.push==Push::Sail; }), rail=first([](const ca::Carrier& c) { return c.way==Way::Rail; }), motor=first([](const ca::Carrier& c) { return c.fuel==Fuel::Burn; }), wing=first([](const ca::Carrier& c) { return c.bear==Bear::Wing; });
            need(cart>-4500 && cart<-500,who,"the cart is not of its time"); need(sail>-4500 && sail<0,who,"the sail is not of its time"); need(rail>1000 && rail<1900,who,"the rail is not of its time"); need(motor>=1500 && motor<1950,who,"the engine aboard is not of its time"); need(wing>1850 && wing<=2100 && wing>motor,who,"the wing is not of its time"); }
        if (who=="Lethe") for (const auto& m:past) need(m.by.hull!=ca::Make::Iron && m.by.road!=ca::Make::Iron,who,"iron where there is hardly any");
    }
    if (argc<2) std::puts(bad ? "carriage: FAILED" : "carriage: ok"); return bad ? 1 : 0;
}

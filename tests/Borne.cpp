// What is brought home by hand (src/Borne.h): by whom, how much, in what and on which part of the body; a file gives it back.
#include "../src/Borne.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using borne::By; using borne::In; using borne::Load;
int main() {
    int bad=0; const auto check=[&](bool ok, const std::string& who, const char* what, double v=0) { if (!ok) { std::printf("%s: %s, %g\n",who.c_str(),what,v); ++bad; } };
    for (const char* id:{"earth","aera","crawlers","reefers","winged"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto t=peoples::story(r,7); const auto all=borne::years(*t); check(!all.empty(),id,"they carry nothing"); std::vector<std::uint8_t> o; borne::write(all,o); std::vector<borne::Burden> back; std::size_t at=0; check(borne::read(back,o.data(),o.size(),at) && at==o.size() && back.size()==all.size() && (all.empty() || !std::memcmp(back.data(),all.data(),all.size()*sizeof all[0])),id,"what was written cannot be read"); at=0; check(!borne::read(back,o.data(),o.size()-1,at),id,"a cut file is taken for a whole one");
        for (double year:{-5000.,1000.}) { const auto p=borne::porter(*t,year); for (int l=0;l<borne::kLoads;++l) { const auto k=borne::seek(p,Load(l)); if (!k.any) continue; const auto by=By(k.b.by); const auto in=In(k.b.in); check(k.b.kg>0 && k.b.kg<20*p.mostKg && k.b.radius>0 && k.b.high>0 && std::isfinite(k.hours),id,"no size",k.b.kg); check(k.hours<=k.next,id,"another way is cheaper"); check((p.moves==hollows::Moves::Swims)==(by==By::Tow),id,"who swims draws it, and nobody else"); check((p.moves==hollows::Moves::Flies || p.moves==hollows::Moves::Floats)==(by==By::Under),id,"who flies hangs it below, and nobody else"); check(by!=By::Back || p.stands(),id,"a level back is no upright one"); check(Load(l)!=Load::Water || in==In::Pot || in==In::Bag,id,"water in what has holes"); check(p.hands>0 || (by!=By::Hands && by!=By::Yoke && by!=By::Shoulder),id,"held without hands"); }
            if (p.moves==hollows::Moves::Walks) { auto weak=p; weak.mostKg*=.5; const auto a=borne::seek(p,Load::Earth), b=borne::seek(weak,Load::Earth); check(!a.any || !b.any || b.b.kg<a.b.kg,id,"who bears half takes as much",b.b.kg); auto net=p; net.net=true; check(!borne::seek(net,Load::Water).any && borne::seek(net,Load::Food).any==borne::seek(p,Load::Food).any,id,"water is carried though it comes by pipe"); } }
        std::printf("%s: %zu entries, %zu bytes\n",id,all.size(),o.size());
    }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

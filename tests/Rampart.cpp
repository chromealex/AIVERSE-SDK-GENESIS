// The wall round a town (src/Rampart.h): there because it pays, as high as they come, out of what they have; a file gives it back.
#include "../src/Rampart.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using rampart::How;
int main() {
    int bad=0; const auto check=[&](bool ok, const std::string& who, const char* what, double v=0) { if (!ok) { std::printf("%s: %s, %g\n",who.c_str(),what,v); ++bad; } };
    for (const char* id:{"earth","aera","crawlers"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto t=peoples::story(r,7); const auto all=rampart::years(*t); std::vector<std::uint8_t> o; rampart::write(all,o); std::vector<rampart::Rampart> back; std::size_t at=0; check(rampart::read(back,o.data(),o.size(),at) && at==o.size() && back.size()==all.size() && (all.empty() || !std::memcmp(back.data(),all.data(),all.size()*sizeof all[0])),id,"what was written cannot be read"); at=0; check(o.empty() || !rampart::read(back,o.data(),o.size()-1,at),id,"a cut file is taken for a whole one");
        const auto p=rampart::besieged(*t,-5000); const auto k=rampart::seek(p); check(!rampart::told(k,true).empty(),id,"no reason told"); std::printf("%s: %zu entries; %s\n",id,all.size(),rampart::told(k).c_str());
        if (p.moves==hollows::Moves::Flies || p.moves==hollows::Moves::Floats || p.moves==hollows::Moves::Swims) { check(all.size()==1 && !all[0].how && k.w.how==0,id,"a wall against those who come over it"); continue; }
        check(k.w.how!=0 && k.net>0 && rampart::on(all,-5000),id,"no wall where one pays"); const auto& w=k.w; check(w.high>.45*k.needM && w.high<1.4*k.needM,id,"not as high as they come",w.high/k.needM); check(w.top<=w.base && w.gate>2*p.wideM && w.gateHigh<w.high && w.walk<w.high,id,"no shape"); check(p.hours[w.of]>0,id,"of a stuff they have not");
        // Whoever leaps higher asks for a higher one; who brings no raids or breaks it from afar, for none.
        auto light=p; light.g*=.4; const auto up=rampart::seek(light); check(up.needM>k.needM && (!up.w.how || up.w.high>w.high),id,"where they leap higher the wall is no higher",up.w.high); auto few=p; few.people=.02; check(!rampart::seek(few).w.how,id,"a wall for nobody"); auto guns=p; guns.hand=30; check(!rampart::seek(guns).w.how,id,"a wall against what breaks it from afar"); auto dear=p; for (auto& h:dear.hours) h*=200; const auto less=rampart::seek(dear); check(!less.w.how || less.hours*less.w.high<=200*k.hours*w.high,id,"the dearer the stuff the larger the wall"); }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

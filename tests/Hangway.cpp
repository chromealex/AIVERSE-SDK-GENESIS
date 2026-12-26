// The ways between houses aloft (src/Hangway.h): there where they save more than they cost, thicker where more hangs on them; a file gives them back.
#include "../src/Hangway.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using hangway::How;
int main() {
    int bad=0; const auto check=[&](bool ok, const std::string& who, const char* what, double v=0) { if (!ok) { std::printf("%s: %s, %g\n",who.c_str(),what,v); ++bad; } };
    for (const char* id:{"earth","aera","lizards"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto t=peoples::story(r,7); const auto all=hangway::years(*t); std::vector<std::uint8_t> o; hangway::write(all,o); std::vector<hangway::Hang> back; std::size_t at=0; check(!all.empty(),id,"nobody reckoned any"); check(hangway::read(back,o.data(),o.size(),at) && at==o.size() && back.size()==all.size() && !std::memcmp(back.data(),all.data(),all.size()*sizeof all[0]),id,"what was written cannot be read"); at=0; check(!hangway::read(back,o.data(),o.size()-1,at),id,"a cut file is taken for a whole one");
        const auto p=hangway::walker(*t,-3000); const auto k=hangway::seek(p,11,8); check(!hangway::told(k,true).empty(),id,"no reason told"); std::printf("%s: %zu entries; %s\n",id,all.size(),hangway::told(k).c_str());
        if (p.moves==hollows::Moves::Flies) { check(!k.w.how && !hangway::on(all,-3000,11),id,"a way for those who fly"); continue; }
        check(k.w.how!=0 && k.net>0 && hangway::on(all,-3000,11),id,"no way where one pays"); check(k.seconds<k.climbs,id,"it takes longer than climbing",k.seconds);
        // The pull of a rope that sags so much, by hand: what stands on it in the middle and what lies on it.
        const auto& w=k.w; const double cut=shelter::kPi*w.rope*w.rope, weight=cut*2*900*p.g*11, pulls=(weight/8+2*1.2*p.kg*p.g/4)/w.sag/2; if (w.of==std::uint8_t(fabric::Kind::Thatch)) check(pulls/cut<12e6/6*1.05,id,"the rope would not bear two who meet",pulls/cut);
        auto heavy=p; heavy.kg*=3; const auto h=hangway::seek(heavy,11,8); check(!h.w.how || h.w.rope*h.w.rope*h.w.sag>w.rope*w.rope*w.sag,id,"what bears more is no stronger",h.w.rope); check(!hangway::seek(p,400,3).w.how,id,"a way over four hundred metres to houses one steps down from"); auto dear=p; for (auto& q:dear.hours) q*=3000; check(!hangway::seek(dear,11,8).w.how,id,"a way of what nobody can pay"); auto alone=p; alone.heads=.002; check(!hangway::seek(alone,11,8).w.how,id,"a way for nobody"); check(hangway::seek(p,11,3).net<k.net,id,"the lower they live the more it saves"); }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

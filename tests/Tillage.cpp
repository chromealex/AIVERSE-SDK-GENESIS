// How a field is laid out (src/Tillage.h): beds where bare hands weed, rows where something is drawn between them, heaped up where it is wet; a file gives it back.
#include "../src/Tillage.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using tillage::How;
int main() {
    int bad=0; const auto check=[&](bool ok, const std::string& who, const char* what, double v=0) { if (!ok) { std::printf("%s: %s, %g\n",who.c_str(),what,v); ++bad; } };
    // By hand, on made up ground.
    tillage::Sower p; const auto k=tillage::seek(p); std::printf("%s\n",tillage::told(k).c_str()); check(k.w.how==std::uint8_t(How::Beds) && k.w.bed<=2*.42f*p.highM && k.w.path>=.12f,"bare hands","no beds one can reach across",k.w.bed);
    auto drawn=p; drawn.hand=30; const auto d=tillage::seek(drawn); check(d.w.how==std::uint8_t(How::Rows) && d.w.row>k.w.row && d.hours<k.hours,"engines","no rows as wide as what goes between them",d.w.row);
    auto wet=p; wet.rainMm=3600; const auto w=tillage::seek(wet); check(w.w.ridge>.2f && w.w.ridge>k.w.ridge,"much rain","roots stand in water",w.w.ridge); auto dry=p; dry.rainMm=300; const auto s=tillage::seek(dry); check(s.w.how && s.w.ridge<=0 && s.w.apart*s.w.row>1.5f*k.w.apart*k.w.row && s.w.cover<k.w.cover,"little rain","plants stand as close as where it rains",s.w.apart); auto desert=p; desert.rainMm=20; check(!tillage::seek(desert).w.how,"desert","a field where nothing falls"); auto ice=p; ice.warmC=-30; check(!tillage::seek(ice).w.how,"ice","a field on ice"); auto big=p; big.kg*=8; big.highM*=2; big.wideM*=2; const auto b=tillage::seek(big); check(b.w.high>1.8f*k.w.high && (b.w.how!=k.w.how || b.w.bed>1.8f*k.w.bed),"twice as tall","a field as for the small",b.w.bed); auto wild=p; wild.sows=false; check(!tillage::seek(wild).w.how,"wild","who gathers sows"); auto sea=p; sea.moves=hollows::Moves::Swims; check(!tillage::seek(sea).w.how,"sea","a field under water");
    for (const char* id:{"earth","moros","aera"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto t=peoples::story(r,7); const auto all=tillage::years(*t); std::vector<std::uint8_t> o; tillage::write(all,o); std::vector<tillage::Till> back; std::size_t at=0; check(!all.empty() && tillage::read(back,o.data(),o.size(),at) && at==o.size() && back.size()==all.size() && !std::memcmp(back.data(),all.data(),all.size()*sizeof all[0]),id,"what was written cannot be read"); at=0; check(!tillage::read(back,o.data(),o.size()-1,at),id,"a cut file is taken for a whole one"); const auto n=tillage::seek(tillage::sower(*t,0)); check(!tillage::told(n,true).empty() && n.w.how && tillage::on(all,0),id,"no field in the year 0"); std::printf("%s: %zu entries; %s\n",id,all.size(),tillage::told(n).c_str()); }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

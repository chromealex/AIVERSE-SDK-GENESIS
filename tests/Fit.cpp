// The engines a people has come to, in its ships (src/Fit.h): between planets and between stars, none that it does not have, and not only those that burn.
#include "../src/Fit.h"
#include "../examples/world/ChoicePeople.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis;
static int bad=0; static void ok(bool yes, const std::string& who, const char* what) { if (!yes) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } }
int main() {
    for (const auto& p:genesis::world::people::peoples()) {
        const std::string who=p.name; const auto life=phenomena::with(p.home,p.seed); const auto story=choice::live(life,-10000,20000); const double wheels=fit::leaves(story,choice::Room::Wheels), stars=fit::leaves(story,choice::Room::OtherStars); ok(wheels<1e9,who,"goes to live off its planet"); if (wheels>1e9) continue; ok(stars>=wheels,who,"other stars come after the own one");
        const auto all=thrust::engines(life,story,wheels,p.seed); const auto own=fit::planets(all); ok(!own.empty(),who,"has engines for its ships"); ok(own.size()<all.size(),who,"those that others beat in everything are left out");
        shipwright::Yard y; y.home={p.home.ground.gravityG*9.80665,p.home.ground.radius,p.home.ground.airPa,290,.029,86400}; y.up=ascent::river(y.home,6e4); y.folk={p.home.folk.kg,1.7,y.home.gravity,p.home.ground.airPa,p.home.folk.enough}; y.stuffs.fuel=true; y.engines=own; const auto d=shipwright::design(y,{});
        ok(d.can,who,"a ship can be built round them"); if (d.can) { const auto& e=own[std::size_t(d.is.engine)]; bool known=false; for (const auto& q:all) known=known || (q.id==e.id && !q.no); ok(known,who,"its engine is one it has"); ok(e.drive!=shipwright::Drive::Fire,who,"between planets fire is not the cheapest"); std::printf("%s: %d, %.0f km/s, %.0f days\n",p.name,e.id,e.exhaust/1000,d.is.days); }
        for (auto none=y;none.engines.size();) { none.engines.clear(); ok(!shipwright::design(none,{}).can,who,"no engine, no ship"); }
        if (stars<1e9) { starflight::Might m; fit::stars(m,thrust::engines(life,story,stars,p.seed),p.home.folk.enough*starflight::kYear); ok(!m.engines.empty(),who,"engines between stars"); for (const auto& e:m.engines) ok(e.exhaust>=1e5 && e.watts>0 && e.pull>0,who,"each of them is fast and has a pull"); }
    }
    if (!bad) std::puts("fit: all is well"); return bad ? 1 : 0;
}

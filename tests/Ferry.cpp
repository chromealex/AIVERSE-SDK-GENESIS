// The craft for the folk of a station and the first thing a people puts up (src/Ferry.h): everything asked of them holds, and what is asked moves them the right way.
#include "../src/Ferry.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void want(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::printf("not so: %s (%g)\n",what,got); } }

int main() {
    shipwright::Yard y; ferry::Task t; t.lot=7e3; t.folk=14; t.hood=4; const auto f=ferry::design(y,t); want(f.can,f.why); if (!f.can) return 1;
    want(f.mass<=t.lot && 2*f.wide<=t.hood,"it fits its rocket",f.mass); want(f.seats*f.count>=t.folk && f.seats*(f.count-1)<t.folk,"all of them can leave at once, and none waits for nobody",f.count); want(f.seats<=(t.folk+2)/3,"two of three stay when one is changed",f.seats); want(f.press<=5*y.folk.weight,"the fall is one that they stand",f.press); want(f.skin==ferry::Skin::Burns || f.glow<1500,"what glows lasts",f.glow);
    want(f.round>f.wide,"its end is blunt",f.round/f.wide); want(f.tall*.42<=f.round-f.cap()+f.wide*.35,"it falls that end first",f.tall);
    // The heat of a fall through air like ours from low orbit is known to within a factor of two.
    want(f.heat>2e5 && f.heat<3e6,"the heat is that of such falls",f.heat);
    auto heavy=y; heavy.home.gravity*=1.6; heavy.home.radius*=1.6; const auto hot=ferry::design(heavy,t); want(!hot.can || hot.heat>f.heat,"a larger world burns more",hot.heat); auto bare=y; bare.home.pressure=0; want(!ferry::design(bare,t).can,"without air nothing brakes it");
    auto narrow=t; narrow.hood=2.4; const auto thin=ferry::design(y,narrow); want(!thin.can || (thin.wide<f.wide && thin.seats<=f.seats),"a narrow hood makes it smaller",thin.wide); auto poor=t; poor.lot=300; want(!ferry::design(y,poor).can,"what cannot be lifted is not built");
    want(ferry::pack(ferry::unpack(ferry::pack(f)))==ferry::pack(f),"its row holds all of it"); want(!ferry::unpack({}).can,"no row, no craft");

    // Where they wait: every one has its place, none touches another nor anything of the home, and what turns is passed by.
    outpost::Duty duty; duty.lot=7e3; duty.yearly=7e3*73; const auto h=outpost::design(y,duty); want(h.can,"there is a home"); t.folk=h.folk; const auto g=ferry::design(y,t); shipform::Need need; need.ship=h; need.of=shipform::kSteel; need.prop=shipwright::held(y.stuffs); need.tall=1.7; const auto home=shipform::grow(need,3); want(home.can && g.can,"it has a form"); const auto q=ferry::quay(home,g); want(int(q.berths.size())==g.count,"each has its place",double(q.berths.size()));
    const auto a=[&](const ferry::Berth& b) { return b.at+b.out*(g.wide+.3); }; const auto e=[&](const ferry::Berth& b) { return b.at+b.out*std::max(g.length()-g.wide,g.wide+.31); };
    for (std::size_t i=0;i<q.berths.size();++i) { const auto& b=q.berths[i]; want(std::fabs(shipform::length(b.out)-1)<1e-6,"it stands straight on the wall"); for (std::size_t j=0;j<i;++j) want(shipform::detail::between(a(b),e(b),a(q.berths[j]),e(q.berths[j]))>=2*g.wide,"they do not touch each other"); for (const auto& c:home.bars) if (c.group!=2) want(shipform::detail::between(a(b),e(b),c.a,c.b)>=c.r+g.wide*.95,"no bar goes through one",double(i));
        for (const auto& c:home.bodies) { const auto p=shipform::detail::foot(c), o=shipform::detail::head(c); if (!c.turns) { want(shipform::detail::between(a(b),e(b),p,o)>=c.r+c.skin+g.wide*.95,"nothing stands in one",double(i)); continue; } for (int k=0;k<72;++k) { const double w=k*shipwright::kPi/36; const auto round=[&](shipform::V v) { return shipform::V{v.x*std::cos(w)-v.y*std::sin(w),v.x*std::sin(w)+v.y*std::cos(w),v.z}; }; want(shipform::detail::between(a(b),e(b),round(p),round(o))>=c.r+c.skin+g.wide*.95,"what turns passes by",double(i)); } } }

    const auto o=ferry::first(y); want(std::fabs(o.rod*4-o.wave)<1e-9,"a rod is a quarter of its wave",o.rod); want(o.mass>5 && o.mass<200 && o.ball>.1 && o.ball<1,"small enough for a first rocket",o.mass); want(o.cells<=4*shipwright::kPi*o.ball*o.ball*.5,"its cells find room on it",o.cells); want(o.lives || o.cells==0,"what lives on its store has no cells");
    const auto far=ferry::first(y,1361,3e6); want(far.watts>=o.watts*(o.wave==far.wave ? 1 : .2) && far.mass>=o.mass*.999,"from higher up it has to call louder",far.watts); const auto dim=ferry::first(y,300); want(dim.mass>=o.mass*.999,"under a faint star it is no lighter",dim.mass); want(ferry::pack(ferry::firstOf(ferry::pack(o)))==ferry::pack(o),"its row holds all of it");
    std::printf("%d seats, %d of them, %.0f kg, %.2f m wide, %.2f m long; neck %.0f kg; first %.1f kg on %.2f m\n",g.seats,g.count,g.mass,g.wide*2,g.length(),q.mass,o.mass,o.wave); return bad!=0;
}

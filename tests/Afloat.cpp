// What hangs over a road: only what physics allows, only with a road, and the colder the air the cheaper.
#include "Peoples.h"
#include "../src/Afloat.h"

#include <cstdio>

using namespace aiverse::genesis; namespace af=afloat; using af::Way;

int main() {
    int bad=0; const auto need=[&](bool ok, const char* what, double v) { if (!ok) { ++bad; std::printf("FAILED afloat: %s (%g)\n",what,v); } };
    // A tesla pulls with 398 kPa on a square metre; the field of the Earth with a thousandth of a pascal, so nobody hangs over bare ground.
    need(std::fabs(af::detail::pull(1)/3.979e5-1)<.01,"a tesla",af::detail::pull(1)); need(af::detail::pull(5e-5)<2e-3,"a planet's own field",af::detail::pull(5e-5));
    // Big machines of helium take some 250 to 500 W for a watt at 4.2 K, of nitrogen about 10 to 20.
    need(af::detail::chill(300,4.2)>250 && af::detail::chill(300,4.2)<500,"cold of helium",af::detail::chill(300,4.2)); need(af::detail::chill(300,77)>10 && af::detail::chill(300,77)<20,"cold of nitrogen",af::detail::chill(300,77));
    const auto all=peoples::all(); const auto& p=all[3]; const auto home=phenomena::with(p.home,p.seed); const auto story=choice::live(home,-10000,3000); const goods::Years years(home,story,p.seed); goods::Frame body; const auto life=devise::unfold(years,body,-10000,3000); const double off=1957-choice::upYear(story);
    const auto finds=af::unfold(years,body,&life); double when[af::kWays]{1e9,1e9,1e9}; for (const auto& x:finds) { when[int(x.way)]=x.year+off; std::printf("%6.0f %s, %.3g Pa, %.3g W/kg, from %.3g m/s\n",x.year+off,af::kWaySaid[std::size_t(x.way)].en,x.first.pa,x.first.wattKg,x.first.fromMps); }
    need(when[0]>1920 && when[0]<2000,"pulled to iron: first carried people in 1971",when[0]); need(when[2]>1950 && when[2]<2000,"frozen: 1972",when[2]); need(af::can(years.at(1700),body).of(Way::Frozen).no!=weigh::No::None,"nobody in 1700",1700);
    // The same people under colder and colder air.
    double was=1e9; for (const double air:{288.,200.,120.,80.}) { auto t=years.at(2050); t.state.ground.homeC=air-273.15; const auto a=af::can(t,body); const double w=a.of(Way::Frozen).wattKg; std::printf("air %3.0f K: %.0f T at %.1f K, %.3g W for each kilogram held up\n",air,a.freeT,a.freeK,w); need(w<was,"colder is cheaper",air); was=w; } need(was==0,"at 80 K nothing has to be cooled",was);
    { auto t=years.at(1850); need(af::can(t,body).freeT==0,"warm air shows it to nobody early",1850); t.state.ground.homeC=80-273.15; need(af::can(t,body).freeT>0,"in cold air it is met early",1850); }
    std::printf(bad ? "afloat: FAILED\n" : "afloat: ok\n"); return bad ? 1 : 0;
}

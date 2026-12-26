// A town on the floor of the sea (src/ReefTown.h): the numbers of the water against what is measured, and that every shape has its cause.
#include "ReefTown.h"
#include <cstdio>
using namespace aiverse::genesis::city;
namespace { int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g %g\n",what,a,b); } } }
int main() {
    Body b; b.home=Body::seabed; b.heightM=1.7; b.kg=300; b.warmC=26; Folk f; check(folk(b,f) && f.go==Go::swim,"not of the sea"); const Sea s=sea(b);
    // The water. A wall in warm shallows grows some millimetres on each face, in the cold and in the dark less; oxygen as in our seas; a gale raises waves as tables of the sea have them.
    { const double warm=thickens(s,5), dark=thickens(s,120); auto cold=s; cold.warmC=5; check(warm>.006 && warm<.016,"walls grow as no reef does",warm); check(dark<.5*warm && dark>0,"light does nothing",dark,warm); check(thickens(cold,5)<.25*warm,"cold does nothing",thickens(cold,5),warm); check(breath(s)>5.5 && breath(s)<7.5,"oxygen",breath(s)); const auto w=storm(f,s); check(w.high>5 && w.high<11 && w.period>8 && w.period<16,"waves",w.high,w.period); }
    // Current, storm and tide out of the planet: ours come out as ours; without a moon the tide falls to that of the sun, a day that never ends leaves none, a nearer moon raises more; a thick air blows slower, a deep shoal lies stiller.
    { using aiverse::genesis::SeaPlace; using aiverse::genesis::seaWeather; SeaPlace e; e.warmC=15; e.pulls={{7.35e22,384400,27.3,.055},aiverse::genesis::star(1,1,365.25,.017)}; const auto w=seaWeather(e); check(w.tideM>.8 && w.tideM<2,"tide",w.tideM); check(w.current>.08 && w.current<.35,"current",w.current); check(w.windM>20 && w.windM<32 && std::fabs(w.fetchKm-300)<30,"storm",w.windM,w.fetchKm);
      auto q=e; q.pulls.erase(q.pulls.begin()); check(seaWeather(q).tideM<.6*w.tideM && seaWeather(q).tideM>.2*w.tideM,"tide of a star",seaWeather(q).tideM,w.tideM); q=e; q.locked=true; q.pulls={aiverse::genesis::star(.1,.05,11)}; check(seaWeather(q).tideM<.01,"a star that stands still",seaWeather(q).tideM); q=e; q.pulls[0].km/=2; check(seaWeather(q).tideM>5*w.tideM,"a near moon",seaWeather(q).tideM); q=e; q.airPa*=10; check(seaWeather(q).windM<.6*w.windM,"a thick air",seaWeather(q).windM); q=e; q.deepM=60; check(seaWeather(q).current<.7*w.current,"deep water",seaWeather(q).current);
      q=e; q.warmC=29; q.dayHours=24; const double U=seaWeather(q).windM; check(U>=w.windM*.95 && U<60,"warm water",U); const Sea told=sea(b,e); check(told.current>0 && told.tideM>.5 && told.airPa==b.airPa,"the sea of a body",told.current,told.tideM); }
    // Under a wave the water goes slower the deeper: at the floor of forty metres less than at that of ten.
    { const auto w=storm(f,s); const auto at=[&](double d) { return sway(std::min(w.high,.78*d),w.period,waves(f,w.period,d),d,0); }; check(at(10)>at(40) && at(40)>at(120),"no calm below",at(10),at(120)); }
    // No mass is thicker than its current can bring breath to: with twice the current it may be thicker, with twice the people thinner.
    { const double a=airs(f,s,.05,8,60), fast=airs(f,s,.1,8,60), full=airs(f,s,.05,8,30); check(a>8 && a<400 && fast>a*1.3 && full<a*.8,"air",a,fast); }
    // A shore that slopes into the deep.
    const auto ground_=[](double slope) { return ground(300,3,[=](double, double y) { return (y-150)*slope-8; },[=](double, double y) { return 8-(y-150)*slope; }); }; const auto g=ground_(.05); const auto many=[](double y) { return 120+3300/(1+std::exp(-(y-200)/40)); };
    const auto a=reefs(g,f,s,400,20,{0,200,400},many), again=reefs(g,f,s,400,20,{400},many); const auto &first=a.plans[0], &last=a.plans[2]; check(a.plans.size()==3 && again.plans[0].storeys==last.storeys,"the same people build another town");
    check(first.tallest<=2*first.storey+.1 && last.tallest>2.5*first.storey,"does not rise",first.tallest,last.tallest); check(double(last.people)/last.wholes>3.*first.people/first.wholes,"does not grow together",double(first.people)/first.wholes,double(last.people)/last.wholes); check(last.lull<.7,"the reef does not break the waves",last.lull);
    { double heads=0; for (int j=0;j<last.n;++j) for (int i=0;i<last.n;++i) { const auto k=std::size_t(j*last.n+i); heads+=last.heads[k]; if (last.storeys[k]) check(last.storeys[k]*last.storey<last.deep[k]-.3*f.heightM,"out of the water",last.storeys[k]*last.storey,last.deep[k]); } check(heads>.95*last.people,"people without a room",heads,last.people); }
    check(last.across>1.1*last.along,"thick against the current as along the waves",last.along,last.across);      // the current brings the air, the waves push from the other side
    // Still water: thin walls of a town, not a mass. Warm-blooded bodies burn more, and theirs is thinner too.
    { auto still=s; still.current=.03; const auto o=reefs(g,f,still,400,20,{400},many); check(o.plans[0].along<.85*last.along,"still water makes no difference",o.plans[0].along,last.along); }
    // Once gardens grow short, every house wants a wall of its own in the current, for sieves: the town opens.
    { auto poor=f; poor.good=.01; const auto o=reefs(g,poor,s,400,20,{400},many); check(o.plans[0].sieved>1.3*last.sieved && o.plans[0].wholes>last.wholes,"hunger changes nothing",o.plans[0].sieved,last.sieved); }
    // Without people given: as many as are born and fed.
    { const auto o=reefs(g,f,s,60,20,{60}); check(o.plans[0].people>f.founders && o.most>500,"nobody is born",o.plans[0].people,o.most); }
    std::printf("%d heads, %.0f m high, %d buildings, %.0f%% in one, %.0f m with the current and %.0f across\n",last.people,last.tallest,last.wholes,last.share*100,last.along,last.across); if (bad) return 1; std::puts("ok"); return 0;
}

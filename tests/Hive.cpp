// The limits of a people that decides as one (src/Hive.h) against numbers known from elsewhere, and its bodies on their planet (src/Kindred.h).
#include "../src/Hive.h"
#include "../src/Kindred.h"
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void want(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"hive: %s\n",what); ++bad; } }
int main() {
    want(std::fabs(hive::band(5772,4e-7,7e-7)-.37)<.02,"of sunlight a good third is light that leaves use"); want(hive::band(5772,1e-8,1e-4)>.99,"all of the light is all of it");
    const auto earth=hive::limits({1,1,5772,6371,.29}), nox=hive::limits({1.115,.9,3100,6880.68,.5}), heavy=hive::limits({2.6,.9,3100,6880,.5});
    want(earth.people>1e11 && earth.people<1e13,"a tended Earth feeds some hundreds of billions"); want(nox.usable<earth.usable,"a red star gives leaves less"); want(nox.people>1e10 && nox.fullYears>100 && nox.fullYears<500,"a planet fills in some hundreds of years");
    want(nox.towerMPa>10 && nox.towerMPa<50,"a grown tower of 1500 m stands"); want(heavy.towerMost<nox.towerMost,"weight keeps towers low"); want(!nox.oneMind,"light from crest to crest is not enough for one mind"); want(nox.cityS<120 && nox.planetH>1,"a city hears in a minute, the planet in hours"); want(nox.oreJ/nox.homeJ>1e5,"nobody flies to the stars for ore");
    biome::Planet p; p.env.gravity_mg=1115; p.env.temperature_C=25; p.env.rain_mm=950; const auto t=kindred::look(p,7,3100,9,false,true), again=kindred::look(p,7,3100,9,false,true); want(t.present && t.hive && t.settled && t.band>100,"they are there when the planet says so"); want(t.heightM==again.heightM && t.massKg==again.massKg,"the same again"); want(t.heightM>1.2 && t.heightM<2.7 && t.massKg>20,"bodies one can stand beside");
    want(!kindred::look(p,7,3100,2,false,true).present,"a young planet has nobody");
    { hive::Crowd c; want(hive::heard(c,10)>.8 && hive::heard(c,30)>hive::heard(c,120) && hive::heard(c,1000)==0,"who stands near hears all, who stands far nothing"); auto big=c; big.kg=800; want(hive::heard(big,60)>=hive::heard(c,60),"a large body is heard farther"); auto thin=c; thin.airKg=.02; want(hive::heard(thin,60)<=hive::heard(c,60),"thin air carries less");
      c.people=1e6; want(hive::word(c,3000,40)<hive::word(c,100,8),"a large roof saves rounds") ; want(hive::word(c,3000,40)<hive::word(c,3000,400),"but not where nobody hears"); }
    { hive::Crowd c; const auto at=[&](double people) { c.people=people; return hive::hall(c); }; const auto few=at(300), town=at(3e4), city=at(3e6); want(few.heads>299 && few.rounds==1,"a village has room for all of it"); want(city.heads>town.heads && city.heads<3e4 && city.rounds>1.5,"a city sends speakers, no roof holds it"); want(city.halfM>15 && city.halfM<120,"a hall of tens of metres, not of a kilometre");
      auto dear=c, light=c; dear.hoursW*=4; light.gravityG=.3; want(hive::hall(dear).heads<city.heads,"where food is dear the hall is smaller"); want(hive::hall(light).heads>=city.heads,"light bodies and roofs, a larger one"); auto wild=c; wild.stormMps*=2; want(hive::hall(wild).heads<=city.heads,"storm costs"); want(hive::cells(c,2.6e6,1.7)>1 && (c.people=5000,hive::cells(c,2.6e6,1.7)<1),"five thousand do not fill a tower of comb"); }
    if (!bad) std::printf("hive: all is well; Nox: %.2g people in %.0f years, %.0f MPa, city %.0f s, planet %.1f h, ore %.2g times dearer\n",nox.people,nox.fullYears,nox.towerMPa,nox.cityS,nox.planetH,nox.oreJ/nox.homeJ);
    return bad!=0;
}

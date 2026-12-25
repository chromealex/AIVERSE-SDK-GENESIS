// The time of the year on planets (examples/planet/Season.h). planet_season [the Earth's year, unpacked]
#include "../examples/planet/Season.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
using namespace genesis::planet;
static void check(bool good, const char* what, double x=0) { if (!good) { std::fprintf(stderr,"%s: %g\n",what,x); std::exit(1); } }
static std::size_t cell(double lat, double lon) { return std::size_t(int((90-lat)/180*Season::H)*Season::W+int((lon+180)/360*Season::W)); }

int main(int argc, char** argv) {
    // The star over the tropics at the solstices, over the equator at the equinoxes.
    check(std::fabs(Season::declination(23.44,90)-23.44)<1e-9,"summer"); check(std::fabs(Season::declination(23.44,180))<1e-9,"autumn"); check(std::fabs(Season::declination(23.44,270)+23.44)<1e-9,"winter");
    // 23 December 2026 is day 9853 after J2000.
    check(std::fabs(Season::lsOfDay(9853)-271)<1.5,"December",Season::lsOfDay(9853));
    // No seasons: a planet that shows one face to its star, one that stands upright, one without rain or air.
    check(YearOf::of(20,-20,30,900,1e5,1,30,true,false,false).kind==YearOf::None,"locked"); check(YearOf::of(1,-20,30,900,1e5,1,300,false,false,false).kind==YearOf::None,"upright");
    check(YearOf::of(20,-20,30,900,100,1,300,false,false,false).kind==YearOf::None,"airless"); check(YearOf::of(20,-20,30,5,1e5,1,300,false,false,false).kind==YearOf::None,"dry");
    Season s;
    // A planet of numbers: snow in the winter of each half, never at the equator; more tilt, more of it.
    const auto model=YearOf::of(23,-30,28,900,1e5,1,365,false,false,false); check(s.at(model,290),"model");
    const auto up=[&](double lat, double high=0) { return s.here(direction(lat,20),high); };
    const double winter=up(58).snow, south=up(-58).snow; check(winter>.6,"snow in winter",winter); check(south<.1,"summer in the south",south); check(up(0).snow<.01,"equator"); check(up(0,7000).snow>.9,"a mountain at the equator",up(0,7000).snow);
    check(s.at(model,110),"model"); check(up(58).snow<.1,"summer",up(58).snow); check(up(-58).snow>.6,"winter in the south",up(-58).snow);
    // Mars: frost down to the middle latitudes at the end of winter, back at the pole in summer.
    const auto mars=YearOf::of(25.19,-120,0,0,600,.38,687,false,false,true); check(mars.kind==YearOf::Mars && s.at(mars,350),"Mars");
    const auto frost=[&](double lat) { return 1-s.map[cell(lat,20)*4]/255.; }; check(frost(80)>.95,"the northern cap",frost(80)); check(frost(20)<.05,"no frost in the tropics",frost(20));
    check(s.at(mars,120),"Mars"); check(frost(65)<.05,"the cap is gone in summer",frost(65)); check(frost(-75)>.95,"the southern cap",frost(-75));
    if (argc<2) return 0;
    // The Earth as it was measured.
    std::ifstream f(argv[1],std::ios::binary); const std::vector<std::uint8_t> raw((std::istreambuf_iterator<char>(f)),{}); Season e; const auto earth=YearOf::of(23.44,-40,28,900,101325,1,365.26,false,true,false);
    check(!e.at(earth,0),"the Earth waits for its file"); check(!e.open({raw.data(),raw.size()-1}),"a short file"); check(e.open({raw.data(),raw.size()}),"the file");
    const auto at=[&](double lat, double lon, double high) { return e.here(direction(lat,lon),high); }; const auto ice=[&](double lat, double lon) { return e.ice[cell(lat,lon)]/255.; };
    check(e.at(earth,320),"February"); check(at(55.8,37.6,150).snow>.6,"Moscow in winter",at(55.8,37.6,150).snow); check(at(55.8,37.6,150).bare>.9,"no leaves in Moscow"); check(at(41.9,12.5,20).snow<.1,"Rome"); check(at(46,8,2800).snow>.9,"the Alps",at(46,8,2800).snow);
    check(at(-15,-55,300).snow<.01,"Brazil"); check(ice(65,23.5)>.5,"the Bothnian Bay",ice(65,23.5)); check(ice(66,2)<.05,"the Norwegian Sea",ice(66,2)); check(ice(59.4,21.7)<.3,"the open Baltic",ice(59.4,21.7));
    check(e.at(earth,110),"July"); check(at(55.8,37.6,150).snow<.02,"Moscow in summer"); check(at(55.8,37.6,150).bare<.05,"leaves in Moscow",at(55.8,37.6,150).bare); check(at(-3.07,37.35,5800).snow>.5,"Kilimanjaro",at(-3.07,37.35,5800).snow); check(ice(65,23.5)<.05,"summer in the Baltic",ice(65,23.5));
    std::puts("the year turns"); return 0;
}

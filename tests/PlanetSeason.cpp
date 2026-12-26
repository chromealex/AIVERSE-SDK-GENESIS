// The time of the year on planets (examples/planet/Season.h). planet_season [the Earth's year, unpacked]
#include "../examples/planet/Season.h"
#include "../examples/planet/Herbs.h"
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
    // A planet whose climate the model has by latitude. Its coldest place is a mountain top, and once that stood for the pole: snow lay in spring on 45 degrees
    // of a mild planet, in a wood of hot lands. One warmth for all now: what the thermometer says, where snow lies, who grows there.
    { double env[14]{1057,113294,104,14,914,539,716,834,661,0,210,24,640,20}; const auto velora=[&](double meanC) { env[3]=meanC; auto y=YearOf::of(21,meanC-67,meanC+19,834,113294,1.057,190,false,false,false); y.bands=Bands::of(env); return y; };
      for (const double mean:{2.,14.,23.}) { const auto y=velora(mean); check(y.bands.known,"the climate by latitude"); double all=0, part=0;
        for (int i=0;i<Bands::kBands;++i) { const double lat=-85+10*i, area=std::cos(lat*kPi/180); all+=y.bands.year(lat).mean*area; part+=area; } check(std::fabs(all/part-mean)<2,"the bands give the planet's own mean",all/part-mean);
        std::array<std::array<double,3>,33> year{};      // how far the sea is changes the swing of a year, not its mean: one warmth for plants, snow and thermometer
        for (int ls=0;ls<360;ls+=15) { check(s.at(y,ls),"the year goes"); for (int lat=-80;lat<=80;lat+=5) for (const double high:{0.,900.,3000.}) {
            const Vec d=direction(lat,127); const double t=s.warmth(d,high), snow=s.here(d,high).snow; year[(lat+80)/5][high>1000 ? 2 : high>0]+=t/24; check(std::fabs(t-y.bands.at(d,high,ls))<12,"the sea and the land sway about the same parallel",t-y.bands.at(d,high,ls)); check(t<10 || snow<.05,"no snow where it is warm",t); check(t>-9 || snow>.8,"snow where it is cold",t); } }
        for (int lat=-80;lat<=80;lat+=5) for (const double high:{0.,900.,3000.}) { const double t=year[std::size_t((lat+80)/5)][high>1000 ? 2 : high>0], mean=y.bands.year(lat).mean-y.bands.lapse*1e-3*high; check(std::fabs(t-mean)<.3,"one warmth of the year",t-mean); } }
      const auto y=velora(23); check(s.at(y,200),"spring in the south"); const Vec d=direction(-44.8,126.9); check(s.here(d,300).snow<.01 && s.warmth(d,300)>8 && s.warmth(d,300)<20,"a mild spring on 45 degrees",s.warmth(d,300));
      const Vec noon=direction(8,126.9), night=direction(8,-53.1); const double by=y.bands.hour(d,noon,0,false), dark=y.bands.hour(d,night,0,false); check(by>1.5 && dark<-1.5,"day and night",by); check(y.bands.hour(d,noon,1,false)<by*.5 && y.bands.hour(d,noon,0,true)<by*.2,"clouds and the sea even them out");
      check(!Bands::of(std::span<const double>(env,13)).known,"too few numbers"); env[1]=600; check(!Bands::of(env).known,"no air, no bands"); }
    { double env[14]{1000,101325,210,15,1000,500,700,900,400,1,0,2400,100,0}; const auto b=Bands::of(env); check(b.known && b.locked,"a locked planet"); check(b.at({1,0,0},0,0)>b.at({0,1,0},0,0)+10 && b.at({0,1,0},0,0)>b.at({-1,0,0},0,0),"warm under its star, cold behind"); check(b.hour({1,0,0},{1,0,0},0,false)==0,"its day has no hours"); }
    // Plants: the herbarium counts by the year's mean; nothing of the hot lands where a month freezes.
    { Wood w; const WoodKind palm{.model="gen:x:plant:0",.from=13,.full=16,.yearly=true}, birch{.model="gen:x:plant:1",.from=1,.full=4,.fade=18,.to=21,.yearly=true}, cocos{.model="cocos",.from=20,.full=25}; const auto at=[](double warm, double year, double cold) { return Climate{warm,1,-1,year,cold}; };
      check(w.share(palm,at(27,9,-6))==0 && w.share(birch,at(27,9,-6))>.9,"a hot summer makes no hot land"); check(w.share(palm,at(30,24,19))>.9 && w.share(birch,at(30,24,19))==0,"the hot land has its own"); check(w.share(cocos,at(30,15,-4))==0 && w.share(cocos,at(30,24,18))>.9,"no palms in a frost");
      check(w.share(cocos,Climate{30,1})>.9 && w.share(palm,Climate{27,1})>.9,"where the year is not known the warm month decides"); }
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

// The weather of a place by its hour, its season and its lie: src/Hours.h, src/Coast.h, the snow of biome::placeMonths. hours [v]: prints everything.
// Bounds come from what is known of the places, not from the answers of the model.
#include "../src/Biome.h"
#include "../src/Coast.h"
#include "../src/Hours.h"
#include <cstdio>

using namespace aiverse::genesis;
static int bad=0; static bool loud=false;
static void within(const char* what, double v, double a, double b) { const bool ok=v>=a && v<=b; bad+=!ok; if (!ok || loud) std::printf("%s%s: %.4g (%g to %g)\n",ok ? "" : "FAIL ",what,v,a,b); }

static daily::Place place(double lat, double lean, double C, double rain, double cloud, double slope) { daily::Place p; p.latDeg=lat; p.leanDeg=lean; p.meanC=C; p.rainMm=rain; p.cloud=cloud; p.slopeK=slope; return p; }
static double fogs(const daily::Place& p, double hour) { const auto d=hours::day(p); int n=0; for (int i=0;i<2000;++i) n+=hours::fogPerKm(hours::fog(d,hour,(i+.5)/2000,((i*617)%2000+.5)/2000))>3.9; return n/2000.; }      // one sees less than a kilometre

int main(int argc, char**) {
    loud=argc>1;
    // Fog: some mornings in a hundred in London, more in the calm damp plain of the Po, never in a desert.
    within("fog in London, January mornings",fogs(place(51.5,-21,5.5,600,.8,.5),6),.01,.12); within("fog near Milan, January mornings",fogs(place(45.5,-21,3,950,.75,.6),6),.08,.35);
    within("fog in Phoenix, July mornings",fogs(place(33.4,20,33,183,.2,.3),6),0,.003); within("fog near Milan at noon",fogs(place(45.5,-21,3,950,.75,.6),13),0,.03);
    // The ground lifts clouds by day, not by night, and none over a desert.
    { const auto d=hours::day(place(-3,0,27.4,2362,.6,0)); within("heaps over the Amazon at three",d.at(15).heaps,.7,1); within("and at three in the night",d.at(3).heaps,0,.1); within("warmer by day, K",d.at(14).airC-d.at(5).airC,4,12);
      const auto dry=hours::day(place(33.4,20,33,183,.2,.3)); within("over Phoenix",dry.meanHeaps,0,.3); within("damp of a tropical night",d.at(5).damp,.75,1);
      within("day meets day at midnight, K",std::fabs(d.at(23.99).airC-d.at(.01).airC),0,.05); }
    // Lightning: towers over warm ground, not low clouds nor winter.
    within("tower in summer",hours::thunders(26,12000),.95,1); within("low cloud",hours::thunders(26,3000),0,0); within("winter",hours::thunders(-5,8000),0,0);
    within("twice as often",hours::shift(.07,.14),.35,.45); within("as often",std::fabs(hours::shift(.2,.2)),0,1e-9); within("wind of a mean day",[] { double s=0; for (int i=0;i<1000;++i) s+=hours::gust((i+.5)/1000)/1000; return s; }(),.99,1.01);
    // The sea by the heights: a square land of sixty degrees by eighty; a pond in it is no sea.
    { const auto c=Coast::of(128,6371,[](double la, double lo) { return !(std::fabs(la)<30 && std::fabs(lo)<40) || (std::fabs(la-1)<1 && std::fabs(lo-1)<1); },400);
      within("middle of the land, km",c.from(0,0),3000,3500); within("near its shore",c.from(28,0),0,350); within("out at sea",c.from(60,120),-9000,-2000); within("across the date line",std::fabs(c.from(50,179.9)-c.from(50,-179.9)),0,60);
      within("no sea at all",Coast::of(64,6371,[](double, double) { return false; }).from(10,10),9e4,2e5); }
    // The year of stations of the Earth, by nothing but their latitude, their mean warmth and rain and how far the open sea is: half of the way from the coldest month to the warmest, normals rounded.
    { struct Seen { const char* name; double lat, seaKm, meanC, rainMm, half; }; const Seen seen[]{
        {"De Bilt",52.1,60,10.1,850,7.3},{"Paris",48.8,170,11.7,640,7.8},{"Berlin",52.5,170,9.8,570,9.5},{"Warsaw",52.2,270,8.8,530,10.4},{"Moscow",55.8,650,5.8,700,13},{"Samara",53.2,1000,5.7,560,15.8},{"Omsk",55,1500,2.1,415,18.2},{"Novosibirsk",55,1500,1.8,440,18},
        {"Topeka",39,1000,13,930,13.4},{"Winnipeg",49.9,950,3,520,18},{"Chicago",41.9,1100,10,940,14},{"Denver",39.8,1300,10.3,365,12},{"Vancouver",49.2,5,10.4,1190,7.2},{"Bismarck",46.8,1500,6,450,16.4},{"Boston",42.4,3,10.9,1110,12},{"Beijing",39.9,150,12.9,530,15},{"Harbin",45.7,500,4.9,530,20.5},{"Irkutsk",52.3,1700,1,470,18},{"Ulaanbaatar",47.9,1200,0,270,20},
        {"Almaty",43.2,2500,10,680,14.5},{"Tashkent",41.3,2000,14.8,440,13},{"Madrid",40.4,300,15,420,9.6},{"Fairbanks",64.8,550,-2.4,275,20},{"Dublin",53.4,8,9.8,760,5},{"London",51.5,60,11,600,6.7},
        {"Edmonton",53.3,900,2.6,450,15},{"Dallas",32.9,400,19.3,950,11},{"Phoenix",33.4,250,24,200,11.3},{"Delhi",28.6,1000,25,790,9.8},{"Riyadh",24.7,400,26.6,100,11},{"Cairo",30.1,180,22,25,7.3},{"Alice Springs",-23.8,900,21,285,8.5},{"Perth",-31.9,12,18.7,730,5.7},{"Buenos Aires",-34.6,150,17.9,1240,6.9},
        {"Pretoria",-25.7,480,18.7,700,5.7},{"Kyiv",50.4,440,8.4,620,12.3},{"Volgograd",48.7,450,8.8,390,15.5},{"Tokyo",35.7,10,15.8,1530,10.8},{"Shanghai",31.2,20,17,1180,11.7},{"Atlanta",33.7,350,17,1260,10},{"Timbuktu",16.8,1000,28.5,180,6.5},{"Khartoum",15.6,650,30,120,5.6},{"Manaus",-3.1,1200,27,2300,.8},{"Yakutsk",62,700,-8.8,240,29},{"Reykjavik",64.1,2,5,800,5.6},{"Bergen",60.4,5,7.9,2250,6.6}};
      const biome::Planet home; const auto all=biome::yearly(home); double miss=0; int n=0; for (const auto& s:seen) { const double k=biome::placeMonths(home,all,s.lat,s.meanC,s.rainMm,-1,s.seaKm).seasonK/s.half-1; miss+=std::fabs(k); ++n; if (s.half>3) within(s.name,k,-.7,.7); }
      within("seasons of stations, mean miss",miss/n,0,.27); }
    // Months begin at the spring equinox. A shore has a milder winter than the inland.
    const biome::Planet home; const auto shore=biome::placeMonths(home,biome::yearly(home),55,6,650,-1,20), inland=biome::placeMonths(home,biome::yearly(home),55,6,650,-1,2500);
    const auto least=[](const auto& a) { return *std::min_element(a.begin(),a.end()); }; within("winter is milder at the sea, K",least(shore.tempC)-least(inland.tempC),4,20);
    // Snow lies whole in winter, in patches when it goes, and is gone in summer.
    within("deep winter inland, white",inland.white[10],.95,1); within("July",inland.white[4],0,0); int patchy=0; for (const double x:inland.white) patchy+=x>.05 && x<.95; within("months of patches",patchy,1,4); within("snow on a square metre, kg",inland.snowKg[11],40,250);
    { const auto pole=biome::placeMonths(home,biome::yearly(home),82,-22,200,-1,500); within("near the pole it never goes",least(pole.white),.5,1); const auto hot=biome::placeMonths(home,biome::yearly(home),5,27,2000,-1,500); within("none near the equator",*std::max_element(hot.white.begin(),hot.white.end()),0,0); }
    { auto p=home; p.env.locked=1; p.tiltTenths=0; const auto o=biome::placeMonths(p,biome::yearly(p),70,25,900,-1,500); const auto d=hours::day(o.days[0]); within("a star that stands still: noon for ever, K",std::fabs(d.at(3).airC-d.at(15).airC),0,1e-9); within("and its heaps",d.at(3).heaps,.3,1); }
    std::puts(bad ? "hours: FAILED" : "hours: all held"); return bad!=0;
}

// What digging costs and what the ground bears (src/Dig.h): against measured work, and the ways it has to go with gravity, soil, tools and climate.
#include "../src/Dig.h"
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis::dig;
#define REQUIRE(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
int main() {
    const Folk man; const Soil loam=soil(Kind::Loam), sand=soil(Kind::Sand), soft=soil(Kind::Soft), rock=soil(Kind::Rock);
    { const auto stick=hours(loam,man,Tool::Stick,{0,100,0},1), iron=hours(loam,man,Tool::Metal,{0,100,0},1); REQUIRE(std::fabs(stick.loosen-5/2.6)<1e-9 && std::fabs(iron.loosen-5/7.2)<1e-9); REQUIRE(stick.carry>2.2 && stick.carry<4.5); }      // Erasmus: 2.8 h for a hundred metres
    REQUIRE(stands(sand,1)<.4 && stands(loam,1)>1.5 && stands(loam,1)<5 && stands(soft,1)>8 && stands(rock,1)>100);
    REQUIRE(std::fabs(stands(loam,.5)-2*stands(loam,1))<1e-9);                // half the weight, twice the wall
    for (const double g:{.17,.6,1.,1.8}) for (int k=0;k<kKinds;++k) { const Soil s=soil(Kind(k)); double was=1e9; for (double h=1;h<60;h*=1.6) { const double t=slope(s,g,h); REQUIRE(t>=s.friction-1e-9 && t<=was); was=t; } }      // the higher the flatter, never flatter than it lies by itself
    REQUIRE(slope(loam,1,8)>.8 && slope(loam,1,8)<3 && slope(loam,.4,8)>slope(loam,1.6,8));
    REQUIRE(hours(loam,man,Tool::Stick,{8,60,0},1).all()>hours(loam,man,Tool::Stick,{2,60,0},1).all()); REQUIRE(hours(loam,man,Tool::Stick,{2,60,0},.4).all()<hours(loam,man,Tool::Stick,{2,60,0},1.5).all()); REQUIRE(hours(loam,man,Tool::Machine,{2,60,0},1).all()<.05*hours(loam,man,Tool::Metal,{2,60,0},1).all());
    { const Climate c{15,12,9,365,24}; const auto a=warmth(c,soft,0), b=warmth(c,soft,1), d=warmth(c,soft,4); REQUIRE(a.season==12 && b.day<.05 && d.season<4 && d.season>.5); }      // a day does not reach a metre, a year reaches some
    { const Room r; const Climate harsh{18,14,11,365,24}, mild{20,2,3,365,24}; const auto pays=house({30,2.3,.45,100,17,27,.05},soft,man,Tool::Metal,harsh,1), mildly=house(r,rock,man,Tool::Stick,mild,1), forest=house({30,2.3,.45,60,17,27,.9},sand,man,Tool::Stick,mild,1);
      std::printf("harsh dry land, soft rock: above %.0f h, in the ground %.0f h, %.0f m3; mild, hard rock: %.0f, %.0f; mild, sand, wood: %.0f, %.0f\n",pays.above,pays.below,pays.dugM3,mildly.above,mildly.below,forest.above,forest.below); REQUIRE(pays.pays() && !mildly.pays() && !forest.pays()); }
    { const auto b=balance(7000,loam,.7); REQUIRE(std::fabs(b.dug-b.built-b.heap/loam.swell)<1e-9 && b.dug==10000); }
    // Hollows: people live in loess and tuff under rounded roofs of some metres, never in sand; a flat roof spans less, a light world more.
    REQUIRE(vault(sand,1)<.12 && vault(loam,1)>.7 && vault(loam,1)<2 && vault(soft,1)>4 && vault(soft,1)<12 && vault(rock,1)>50); REQUIRE(std::fabs(vault(soft,.5)-2*vault(soft,1))<1e-9);
    for (int k=0;k<kKinds;++k) { const Soil s=soil(Kind(k)); REQUIRE(lintel(s,1,1)<=vault(s,1) && lintel(s,1,.2)<=lintel(s,1,2) && lintel(s,1,0)==0 && deepest(s,1)<stands(s,1)); REQUIRE(vault(soaked(s),1)<=vault(s,1) && stands(soaked(s),1)<=stands(s,1)); }
    { const double open=seep(sand,3,1), slow=seep(loam,3,1), tight=seep(soil(Kind::Clay),3,1); REQUIRE(open>20*slow && slow>30*tight && seep(sand,3,0)==0 && seep(soil(Kind::Ice),3,1)==0 && seep(sand,3,2)>seep(sand,3,1)); const double day=24*bail(man,Tool::Stick,open,3,1); std::printf("a metre into the water of sand: %.2f m3 an hour, %.1f h of lifting a day; loam %.3f m3\n",open,day,slow); REQUIRE(day>1 && 24*bail(man,Tool::Stick,slow,3,1)<.5); }
    for (int k=0;k<kKinds;++k) { const Soil s=soil(Kind(k)); std::printf("%d: upright %.1f m, rounded roof %.1f m, flat under a metre %.1f m, deepest %.1f m, %.1f h a m3 by hand\n",k,stands(s,1),vault(s,1),lintel(s,1,1),deepest(s,1),hours(s,man,Tool::Stick,{2,40,0},1).all()); }
    std::puts("dig: ok"); return 0;
}

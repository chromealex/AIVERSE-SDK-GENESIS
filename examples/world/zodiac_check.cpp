// Dust.h against the sky that was measured: Leinert et al. 1998, A&AS 127, 1, the table of the zodiacal light at 500 nm, S10.
#include "Dust.h"
#include <cstdio>
#include <iterator>
using genesis::planet::Vec;
int main() {
    const double rad=genesis::planet::kPi/180, away[]={0,5,10,15,20,25,30,35,40,45,60,75,90,105,120,135,150,165,180}, up[]={0,5,10,15,20,25,30,45,60,75};   // degrees from the Sun along the ecliptic; over it
    const double table[][10]={{0,0,0,3140,1610,985,640,275,150,100},{0,0,0,2940,1540,945,625,271,150,100},{0,0,4740,2470,1370,865,590,264,148,100},{11500,6780,3440,1860,1110,755,525,251,146,100},
        {6400,4480,2410,1410,910,635,454,237,141,99},{3840,2830,1730,1100,749,545,410,223,136,97},{2480,1870,1220,845,615,467,365,207,131,95},{1650,1270,910,680,510,397,320,193,125,93},{1180,940,700,530,416,338,282,179,120,92},
        {910,730,555,442,356,292,250,166,116,90},{505,442,352,292,243,209,183,134,104,86},{338,317,269,227,196,172,151,116,93,82},{259,251,225,193,166,147,132,104,86,79},{212,210,197,170,150,133,119,96,82,77},{188,186,177,154,138,125,113,90,77,74},
        {179,178,166,147,134,122,110,90,77,73},{179,178,165,148,137,127,116,96,79,72},{196,192,179,165,151,141,131,104,82,72},{230,212,195,178,163,148,134,105,83,72}};
    int bad=0, n=0; double sum=0, worst=0; const Vec earth{1,0,0};
    const auto look=[&](double l, double b, Vec eye) { return genesis::world::dust::light(eye,{-std::cos(l*rad)*std::cos(b*rad),std::sin(l*rad)*std::cos(b*rad),std::sin(b*rad)}); };
    for (std::size_t i=0;i<std::size(away);++i) for (std::size_t j=0;j<std::size(up);++j) if (table[i][j]>0) { const double e=std::log(look(away[i],up[j],earth)/table[i][j]); sum+=e*e; ++n; worst=std::max(worst,std::fabs(e)); }
    const double mean=std::sqrt(sum/n); std::printf("%d places: mean difference %.1f %%, the worst %.1f %%\n",n,mean*100,worst*100);
    const auto need=[&](const char* what, bool ok) { if (!ok) { std::printf("wrong: %s\n",what); ++bad; } };
    need("as measured",mean<.09 && worst<.25); std::printf("pole of the ecliptic %.0f, measured 60\n",look(0,90,earth)); need("pole of the ecliptic",look(0,90,earth)>55 && look(0,90,earth)<90);
    need("a glow opposite the Sun",look(180,0,earth)>look(140,0,earth)*1.15);
    // Helios: the same look is r^-2.3 as bright; Pioneer 10: nothing is left beyond the belt.
    const double nearer=look(90,0,{.5,0,0})/look(90,0,earth); need("nearer to the Sun",std::fabs(std::log(nearer)/std::log(2.)-2.3)<.15);
    need("beyond the belt",look(90,0,{5,0,0})==0 && look(180,0,{5,0,0})==0 && look(3,0,{5,0,0})>0);
    return bad;
}

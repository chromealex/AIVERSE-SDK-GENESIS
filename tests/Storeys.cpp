// Which storey of a tower is what (src/Storeys.h, docs/facade.md): asked is whether each thing on the wall goes where its reason goes.
//   c++ -std=c++20 -O2 -Isrc tests/Storeys.cpp -o storeys && ./storeys
#include "Storeys.h"
#include <cstdio>
#include <cstring>

using namespace aiverse::genesis::facade;
namespace { int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } } }
int main() {
    Place p; p.coats={{{.45,.43,.40},1,60,.4},{{.75,.73,.68},1.5,12,.5}}; const auto ask=[](const char* n, const Place& q) { const auto s=storeys(q,look(q)); std::printf("%-12s open %.2f .. %.2f, back %.2f; hours outside %.2f .. %.2f; glass low %.2f, no day needed %.2f; hall %.0f m2, %.1f m, %d storeys, glass %.2f; lasts %.0f %.0f %.0f years, rain %.2f, %d storeys at once\n",n,s.open[0][0],s.open[0][3],s.open[2][3],s.bears[0],s.bears[3],s.sky[0],s.shut[3],s.hallM2,s.hallM,s.hallUp,s.hallGlass,s.life[0],s.life[1],s.life[2],s.rain,s.rows); return s; };
    const auto ours=ask("ours",p); auto q=p; q.sky.stormMps=70; const auto windy=ask("windy",q); q=p; q.sky.warmC=-5; q.sky.coldC=-30; const auto cold=ask("cold",q); q=p; q.folk.sees=false; const auto blind=ask("no eyes",q); q=p; q.sky.rainMm=100; const auto dry=ask("dry",q); q=p; q.sky.light=2; const auto bright=ask("bright star",q); q=p; q.folk.heightM=3.4; q.storeyM*=2; q.roomM2*=4; const auto large=ask("twice as tall",q);
    // A place in the open: wind takes it away from above, frost everywhere.
    for (std::size_t k=0;k<3;++k) for (std::size_t z=1;z<4;++z) check(ours.open[k][z]<ours.open[k][z-1],"the higher the less is it worth to sit outside",ours.open[k][z-1],ours.open[k][z]); check(windy.bears[3]<ours.bears[3]*.6 && windy.open[0][3]<1,"nobody sits outside high up where storms are twice as strong",windy.open[0][3]); check(cold.open[0][0]<.2,"nor in the frost",cold.open[0][0]); check(ours.open[0][2]>ours.open[2][2],"the side to the star is better than its back",ours.open[0][2],ours.open[2][2]);
    // Glass goes with those who need day.
    for (std::size_t i=1;i<4;++i) check(ours.shut[i]<=ours.shut[i-1],"the more need no day the less glass",ours.shut[i-1],ours.shut[i]); check(ours.shut[3]<.7,"a store has small windows",ours.shut[3]);
    // A hall is as high as the heads before the last row ask for; without eyes nobody looks over them.
    check(ours.hallUp==2 && blind.hallUp==1,"who sees has to see the one who speaks",ours.hallUp,blind.hallUp); check(large.hallM2>ours.hallM2*3.9 && large.hallM2<ours.hallM2*4.1,"large bodies, large halls",large.hallM2,ours.hallM2);
    // Wear: the side to the star first, the wet and the bright place sooner.
    check(ours.life[0]<ours.life[2],"the star wears its own side",ours.life[0],ours.life[2]); check(dry.life[2]>ours.life[2] && bright.life[0]<ours.life[0] && windy.life[2]<ours.life[2],"rain, wind and light wear a wall",dry.life[2],bright.life[0]); check(ours.rows>=1 && ours.rows<=30,"a gang does some storeys at once",ours.rows);
    // One tower: who needs no day fills the dark of a thick one first and shows on the wall of a thin one.
    const auto tower=[&](double r, double people, double dark, double air, std::vector<double> decks={}) { Body b; b.high=300; b.footM2=kPi*r*r; b.roundM=2*kPi*r; b.people=people; b.dark=dark; b.air=air; b.decks=std::move(decks); return foot(p,ours,b); };
    const auto thin=tower(14,1500,.4,.05), thick=tower(60,9000,.17,.05), few=tower(14,300,.4,.05); check(thin.hall>.1 && thin.up==2,"in a thin tower the hall comes to the wall",thin.hall,thin.up); check(thick.hall<.02 && thick.core>.6,"in a thick one it lies in the dark within",thick.hall,thick.core); check(few.hall==0 && few.up==0,"three hundred have no hall of their own",few.hall); check(thin.at==0,"who comes on foot meets at the foot",thin.at);
    const auto flown=tower(20,9000,.04,1,{100,200}); check(flown.at==100,"who all come by air meet at the deck in the middle, where floor is as dear as anywhere",flown.at);
    const auto again=storeys(p,look(p)); check(std::memcmp(&again,&ours,sizeof ours)==0,"the same question, another answer"); std::printf("%d faults\n",bad); return bad!=0;
}

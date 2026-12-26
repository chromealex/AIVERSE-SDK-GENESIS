// The tempo of the viewer on made up video cards and screens.
//   c++ -std=c++20 -O2 examples/world/tempo_check.cpp -o tempo_check && ./tempo_check
#include "Tempo.h"
#include <cmath>
#include <cstdio>
#include <deque>
#include <functional>

using genesis::world::Tempo;

namespace {
int bad=0;
void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
struct Seen { int frames=0, changes=0, rough=0; double worst=0; };     // rough: neighbours that differ by a tick or more
/// safari: no tick while two frames wait for the card. screen: Hz; full: ms the card needs for a frame with all pixels, fixed: ms that do not depend on them; page: ms of work of the page before a frame.
Seen run(Tempo& t, double& now, double seconds, double screen, const std::function<double(double)>& full, double fixed=1, const std::function<double(int)>& page=[](int) { return 0.; }, bool safari=false) {
    Seen s; std::deque<double> ends; double before=0, busy=now, last=now, worked=0; const double until=now+seconds*1000, tick=1000/screen;
    while (now<until) {
        now+=tick;
        if (t.early(now)) continue;
        while (!ends.empty() && ends.front()<=now) ends.pop_front();
        if (ends.size()>=2) { if (!safari) t.wait(now); continue; }
        s.changes+=t.draw(now,worked); ++s.frames; s.worst=std::max(s.worst,now-last); s.rough+=std::fabs(now-last-before)>tick*.5; before=now-last; last=now;
        const double work=page(s.frames); worked=work; now+=std::floor(work/tick)*tick;
        busy=std::max(busy,now)+fixed+full(now)*t.scale()*t.scale(); ends.push_back(busy);
    }
    return s;
}
}

int main() {
    for (double hz:{60.,100.,120.,144.,165.,240.}) {
        Tempo t; double now=1000; const auto s=run(t,now,20,hz,[](double) { return 3.; });
        check(t.scale()==1 && s.changes==0,"a quick card draws every pixel"); check(s.frames/20.>=59 && s.frames/20.<=101,"and between 60 and 100 pictures a second");
    }
    // A computer: every pixel while it makes thirty pictures a second, fewer under that (owner, Dec 25 2026).
    for (const bool safari:{false,true}) for (const double cost:{16.,22.,28.}) {
        Tempo t; double now=1000; const auto s=run(t,now,60,60,[&](double) { return cost; },1,[](int) { return 2.; },safari); check(t.scale()==1 && t.effort()==1 && !t.thrift() && !s.changes,"thirty a second and more: every pixel"); }
    for (const bool safari:{false,true}) for (const double cost:{45.,70.,100.}) {
        Tempo t; double now=1000; const auto a=run(t,now,12,60,[&](double) { return cost; },1,[](int) { return 2.; },safari); const auto s=run(t,now,120,60,[&](double) { return cost; },1,[](int) { return 2.; },safari);
        std::printf("computer%s, %.0f ms: scale %.3f, %.1f a second, changes %d and then %d\n",safari ? " (Safari)" : "",cost,t.scale(),s.frames/120.,a.changes,s.changes);
        check(a.changes>=1 && a.changes<=2 && t.scale()<1,"a slow card draws fewer pixels, found in a step or two"); check(s.frames/120.>=29,"and makes its thirty a second"); check(s.changes<=2,"and does not go to and fro"); }
    {   Tempo t; double now=1000; run(t,now,30,60,[](double) { return 400.; }); check(t.scale()==Tempo::kSteps.back() && t.effort()<.6 && t.thrift()==2,"a hopeless card: least pixels, least marches, ground without single grains but with its snow"); t.rest(true); check(t.thrift()==0,"a still picture has all of its ground"); }
    {   Tempo t; double now=1000; run(t,now,60,60,[](double) { return 1700.; }); check(t.scale()==Tempo::kSteps.back(),"nor does one of a second and more go unseen"); }
    {   Tempo t; double now=1000; const auto s=run(t,now,60,60,[](double) { return 5.; },1,[](int i) { return i%40==0 ? 400. : 2.; }); check(t.scale()==1 && !s.changes,"hitches while something loads cost no pixels"); }
    {   Tempo t; double now=1000; run(t,now,10,60,[](double) { return 5.; }); double from=now; const auto s=run(t,now,20,60,[&](double n) { return n-from<1300 ? 300. : 5.; }); check(t.scale()==1 && !s.changes,"nor does a bad second"); }
    {   Tempo t; double now=1000; const auto s=run(t,now,40,60,[](double) { return 3.; },1,[](int) { return 60.; }); check(t.scale()==1 && !s.changes,"nor a page that works"); }
    {   Tempo t; double now=1000; const auto s=run(t,now,40,30,[](double) { return 12.; }); check(t.scale()==1 && !s.changes,"nor a screen of 30 Hz"); }
    {   Tempo t; double now=1000; run(t,now,15,60,[](double) { return 90.; }); check(t.scale()<1,"slow"); const auto s=run(t,now,90,60,[](double) { return 5.; }); check(t.scale()==1 && t.effort()==1 && s.changes<=4,"all pixels are back when its card is free again"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,10,60,[](double) { return 90.; }); check(t.scale()<1 && !t.thrift(),"busy phone; its ground has a way of its own"); run(t,now,90,60,[](double) { return 5.; }); check(t.scale()==1 && t.effort()==1,"all pixels are back when its card is free again"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,20,60,[](double) { return 3.; },1,[](int) { return 60.; }); check(t.scale()==1,"a page that works does not cost pixels"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,20,60,[](double) { return 400.; }); check(t.scale()==Tempo::kSteps[3] && t.effort()<.6,"a hopeless card: least pixels, least marches"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,10,60,[](double) { return 90.; }); const double was=t.scale(); t.rest(true); check(was<1 && t.scale()==1,"a still picture is drawn in full"); check(t.share()==was,"but what depends on the card does not change with every rest"); run(t,now,1,60,[](double) { return 90.; }); t.rest(false); check(t.scale()==was,"and its slow frames change nothing"); }
    // What loads is not a slow card: a quick one loses nothing for six seconds of it, and what a longer load takes comes back at once. A slow one gets its thirty a second all the same, and does not go to and fro with every load.
    for (const bool safari:{false,true}) {
        const auto work=[](int) { return 2.; };
        {   Tempo t; double now=1000; run(t,now,5,60,[](double) { return 5.; },1,work,safari); t.loading(true); const auto s=run(t,now,6,60,[](double) { return 60.; },1,work,safari); check(!s.changes && !t.thrift(),"six seconds of loading cost a quick card nothing");
            run(t,now,24,60,[](double) { return 120.; },1,work,safari); check(t.scale()<1,"a long one may take pixels"); t.loading(false); run(t,now,4,60,[](double) { return 5.; },1,work,safari); check(t.scale()==1 && !t.thrift(),"and gives them back in four seconds"); }
        {   Tempo t; double now=1000; t.loading(true); run(t,now,20,60,[](double) { return 70.; },1,work,safari); check(t.scale()<1,"a slow card is helped while it loads"); int n=0; for (int i=0;i<10;++i) { t.loading(i%2); n+=run(t,now,10,60,[](double) { return 70.; },1,work,safari).changes; } check(t.scale()<1 && n<=4,"and is tried once, not after every load"); }
    }
    {   Tempo t; double now=1000; run(t,now,15,30,[](double) { return 120.; }); check(t.scale()<1,"slow on a screen of 30 Hz"); run(t,now,2400,30,[](double) { return 5.; }); check(t.scale()==1,"gets its pixels back there as well"); }
    {   Tempo t; double now=1000; run(t,now,15,60,[](double) { return 90.; }); const int was=t.thrift(); for (int i=0;i<40;++i) { t.rest(true); run(t,now,2,60,[](double) { return 5.; }); t.rest(false); run(t,now,3,60,[](double) { return 5.; }); } check(was>0 && t.scale()==1,"short turns of the eye bring them back too"); }
    for (double hz:{60.,90.,120.}) for (double cost:{3.,20.,26.,36.,60.,90.}) {
        Tempo t; t.aim(38,3); double now=1000; run(t,now,30,hz,[&](double) { return cost; }); const auto s=run(t,now,60,hz,[&](double) { return cost; });
        std::printf("phone %.0f Hz, %.0f ms: scale %.3f, %.1f a second, %d of %d uneven\n",hz,cost,t.scale(),s.frames/60.,s.rough,s.frames);
        check(s.frames/60.>=(cost<10 ? 55 : 25),"a phone keeps its pace"); check(cost>=26 || s.rough<s.frames*.25,"and its pictures come evenly");
    }
    // The film of the Universe on a phone: every second tick though the card could do more, and every tick again behind it.
    for (double hz:{60.,120.}) { Tempo t; t.aim(38,3); double now=1000; t.even(true); auto s=run(t,now,20,hz,[](double) { return 3.; }); check(s.frames/20.>28 && s.frames/20.<32 && t.scale()==1,"thirty a second when told so");
        t.even(false); s=run(t,now,20,hz,[](double) { return 3.; }); check(s.frames/20.>=55,"and all of them again"); }
    // The film on a phone whose card is too slow for it, on a screen of 60 Hz and one held at 30 to spare the battery: fewer pixels, but its thirty a second, also where the browser says nothing of the card (Safari).
    for (const bool safari:{false,true}) for (const double hz:{30.,60.,120.}) for (const double cost:{45.,55.,70.}) {
        Tempo t; t.aim(38,3); t.even(true); double now=1000; run(t,now,10,hz,[&](double) { return cost; },1,[](int) { return 3.; },safari); const auto s=run(t,now,30,hz,[&](double) { return cost; },1,[](int) { return 3.; },safari);
        std::printf("film on a phone%s %.0f Hz, %.0f ms: scale %.3f, %.1f a second\n",safari ? " (Safari)" : "",hz,cost,t.scale(),s.frames/30.); check(t.scale()<1 && s.frames/30.>=(cost<60 ? 28 : 24) && s.frames/30.<31,"the film keeps its pace on a slow phone"); }
    // Every third picture the next place is drawn behind the film, and the one after it comes late for that: the film keeps all its pixels.
    {   Tempo t; t.aim(38,3); t.even(true); double now=1000; for (int i=0;i<900;++i) { now+=i%3==1 ? 75 : 33.4; t.draw(now,3); if (i%3==0) t.excuse(); } check(t.scale()==1,"what is made ready behind the film takes no pixels from it"); }
    // How much a phone gets done: found while all is in time, given back at once when it is not.
    {   Tempo t; t.aim(38,3); t.even(true); double now=1000; run(t,now,15,60,[](double) { return 5.; }); check(t.ample()==4,"an easy picture says that much and no more"); t.ample(8); run(t,now,8,60,[](double) { return 5.; }); check(t.ample()==8,"further while the work is being done");
        t.ample(4); run(t,now,4,60,[](double) { return 250.; }); check(t.ample()<3,"less as soon as it is late"); }
    if (!bad) std::printf("tempo: ok\n");
    return bad!=0;
}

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
/// safari: no tick while two frames wait for the card, only the idle time tells. screen: Hz; full: ms the card needs for a frame with all pixels, fixed: ms that do not depend on them; page: ms of work of the page before a frame.
Seen run(Tempo& t, double& now, double seconds, double screen, const std::function<double(double)>& full, double fixed=1, const std::function<double(int)>& page=[](int) { return 0.; }, bool safari=false) {
    Seen s; std::deque<double> ends; double before=0, worked=0, busy=now, last=now; const double until=now+seconds*1000, tick=1000/screen;
    while (now<until) {
        now+=tick;
        if (!safari && t.early(now)) continue;
        while (!ends.empty() && ends.front()<=now) ends.pop_front();
        if (ends.size()>=2) { if (!safari) t.wait(now); continue; }
        s.changes+=t.draw(now,safari ? std::max(0.,now-last-worked-2) : 0); ++s.frames; s.worst=std::max(s.worst,now-last); s.rough+=std::fabs(now-last-before)>tick*.5; before=now-last; last=now;
        const double work=worked=page(s.frames); now+=std::floor(work/tick)*tick;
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
    {   Tempo t; double now=1000; run(t,now,2,60,[](double) { return 38.; }); const auto s=run(t,now,3,60,[](double) { return 38.; });
        std::printf("40 ms: scale %.3f, %.1f a second\n",t.scale(),s.frames/3.); check(t.scale()<=.625 && s.frames/3.>50,"40 ms a frame: within two seconds the picture is smaller and quick"); }
    {   Tempo t; double now=1000; const auto s=run(t,now,120,60,[](double) { return 22.; });
        std::printf("22 ms: %d changes, %.1f a second\n",s.changes,s.frames/120.); check(s.changes<14,"no swinging between two sizes"); check(s.frames/120.>54,"and it stays quick"); }
    {   Tempo t; double now=1000; run(t,now,10,60,[](double) { return 40.; }); check(t.scale()<1,"busy card"); run(t,now,90,60,[](double) { return 5.; }); check(t.scale()==1 && t.effort()==1,"all pixels are back when the card is free again"); }
    {   Tempo t; double now=1000; run(t,now,20,60,[](double) { return 3.; },1,[](int) { return 40.; }); check(t.scale()==1,"a page that works does not cost pixels"); }
    {   Tempo t; double now=1000; run(t,now,20,60,[](double) { return 200.; }); check(t.scale()==Tempo::kSteps.back() && t.effort()<.6,"a hopeless card: least pixels, least marches"); }
    {   Tempo t; double now=1000; run(t,now,10,60,[](double) { return 40.; }); const double was=t.scale(); t.rest(true); check(was<1 && t.scale()==1,"a still picture is drawn in full"); run(t,now,1,60,[](double) { return 40.; }); t.rest(false); check(t.scale()==was,"and its slow frames change nothing"); }
    {   Tempo t; double now=1000; run(t,now,3,60,[](double) { return 38.; },1,[](int) { return 2.; },true); const auto s=run(t,now,3,60,[](double) { return 38.; },1,[](int) { return 2.; },true);
        std::printf("40 ms in Safari: scale %.3f, %.1f a second\n",t.scale(),s.frames/3.); check(t.scale()<=.625 && s.frames/3.>50,"Safari holds the ticks back: the picture gets smaller all the same"); }
    {   Tempo t; double now=1000; run(t,now,2,60,[](double) { return 270.; },1,[](int) { return 5.; },true); check(t.scale()==Tempo::kSteps.back(),"four pictures a second in Safari: helped within two seconds"); }
    {   Tempo t; double now=1000; run(t,now,20,60,[](double) { return 3.; },1,[](int) { return 40.; },true); check(t.scale()==1,"a page that works does not cost pixels in Safari either"); }
    {   Tempo t; double now=1000; run(t,now,4,60,[](double) { return 32.; },1,[](int) { return 12.; },true); const auto s=run(t,now,4,60,[](double) { return 32.; },1,[](int) { return 12.; },true);
        std::printf("33 ms in Safari, the page works 12 of them: scale %.3f, %.1f a second\n",t.scale(),s.frames/4.); check(t.scale()<=.75 && s.frames/4.>50,"a forest in Safari: the page is busy half the time, the card still holds the picture"); }
    {   Tempo t; double now=1000; run(t,now,20,60,[](double) { return 3.; },1,[](int) { return 19.; },true); check(t.scale()==1,"a page a little too slow for the screen keeps its pixels"); }
    for (double hz:{60.,90.,120.}) for (double cost:{3.,20.,26.,36.,60.,90.}) {
        Tempo t; t.aim(38,3); double now=1000; run(t,now,30,hz,[&](double) { return cost; }); const auto s=run(t,now,60,hz,[&](double) { return cost; });
        std::printf("phone %.0f Hz, %.0f ms: scale %.3f, %.1f a second, %d of %d uneven\n",hz,cost,t.scale(),s.frames/60.,s.rough,s.frames);
        check(s.frames/60.>=(cost<10 ? 55 : 25),"a phone keeps its pace"); check(cost>=26 || s.rough<s.frames*.25,"and its pictures come evenly");
    }
    if (!bad) std::printf("tempo: ok\n");
    return bad!=0;
}

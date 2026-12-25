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
    Seen s; std::deque<double> ends; double before=0, busy=now, last=now; const double until=now+seconds*1000, tick=1000/screen;
    while (now<until) {
        now+=tick;
        if (!safari && t.early(now)) continue;
        while (!ends.empty() && ends.front()<=now) ends.pop_front();
        if (ends.size()>=2) { if (!safari) t.wait(now); continue; }
        s.changes+=t.draw(now); ++s.frames; s.worst=std::max(s.worst,now-last); s.rough+=std::fabs(now-last-before)>tick*.5; before=now-last; last=now;
        const double work=page(s.frames); now+=std::floor(work/tick)*tick;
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
    for (const double cost:{22.,40.,200.}) for (const bool safari:{false,true}) {
        Tempo t; double now=1000; const auto s=run(t,now,20,60,[&](double) { return cost; },1,[](int) { return 2.; },safari); check(t.scale()==1 && t.effort()==1 && !s.changes,"a computer draws every pixel, however slow its card"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,10,60,[](double) { return 90.; }); check(t.scale()<1,"busy phone"); run(t,now,90,60,[](double) { return 5.; }); check(t.scale()==1 && t.effort()==1,"all pixels are back when its card is free again"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,20,60,[](double) { return 3.; },1,[](int) { return 60.; }); check(t.scale()==1,"a page that works does not cost pixels"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,20,60,[](double) { return 400.; }); check(t.scale()==Tempo::kSteps[3] && t.effort()<.6,"a hopeless card: least pixels, least marches"); }
    {   Tempo t; t.aim(38,3); double now=1000; run(t,now,10,60,[](double) { return 90.; }); const double was=t.scale(); t.rest(true); check(was<1 && t.scale()==1,"a still picture is drawn in full"); run(t,now,1,60,[](double) { return 90.; }); t.rest(false); check(t.scale()==was,"and its slow frames change nothing"); }
    for (double hz:{60.,90.,120.}) for (double cost:{3.,20.,26.,36.,60.,90.}) {
        Tempo t; t.aim(38,3); double now=1000; run(t,now,30,hz,[&](double) { return cost; }); const auto s=run(t,now,60,hz,[&](double) { return cost; });
        std::printf("phone %.0f Hz, %.0f ms: scale %.3f, %.1f a second, %d of %d uneven\n",hz,cost,t.scale(),s.frames/60.,s.rough,s.frames);
        check(s.frames/60.>=(cost<10 ? 55 : 25),"a phone keeps its pace"); check(cost>=26 || s.rough<s.frames*.25,"and its pictures come evenly");
    }
    // The film of the Universe on a phone: every second tick though the card could do more, and every tick again behind it.
    for (double hz:{60.,120.}) { Tempo t; t.aim(38,3); double now=1000; t.even(true); auto s=run(t,now,20,hz,[](double) { return 3.; }); check(s.frames/20.>28 && s.frames/20.<32 && t.scale()==1,"thirty a second when told so");
        t.even(false); s=run(t,now,20,hz,[](double) { return 3.; }); check(s.frames/20.>=55,"and all of them again"); }
    if (!bad) std::printf("tempo: ok\n");
    return bad!=0;
}

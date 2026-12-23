// The giant waves of Surge.h without a picture: where they are, how high, how fast; the camera and the page ask the same numbers the shader draws.
#include "Surge.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"surge: %s\n",what); std::exit(1); } }

int main() {
    const double R=7008100, jd=2461398.25; Surge s([](int) -> const Air* { return nullptr; }); s.set(0,R,{});
    // One wave an hour, to the west.
    const double lon=.7, a=s.crest(lon,jd), b=s.crest(a,jd+60/86400.); must(std::fabs((a-b)*R-s.speed()*60)<1,"the crest goes west with its speed"); must(std::fabs(s.speed()-123.6)<1,"speed");
    must(std::fabs(s.crest(lon,jd+1/24.)-a)<1e-6,"an hour later the next one is there");
    double top=0, low=1e9, day=0; int passed=0; const auto at=[&](double lat, double t) { return s.heightAt(genesis::planet::direction(lat,40),jd+t/86400); };
    bool up=at(7,0)>600;
    for (int t=0;t<6*3600;t+=5) { const double h=at(7,t); top=std::max(top,h); low=std::min(low,h); day+=h>0; if (h>600 && !up) ++passed; up=h>600; }
    must(passed==6,"six waves in six hours"); must(top>950 && top<1210 && low==0,"height"); must(day*5/(6*3600.)<.1,"most of the time the sea is flat");
    must(at(80,0)==0 && at(-80,900)==0,"no waves at the poles");
    // The front is steeper than the back, and neither is a wall.
    double front=0, back=0, was=at(7,0); for (int t=1;t<3600;++t) { const double h=at(7,t), k=(h-was)/s.speed(); front=std::max(front,k); back=std::min(back,k); was=h; }
    must(front>.7 && front<1.3 && -back<front*.5,"slopes");
    // before(): the way to the crest is what is left until it stands there.
    const auto p=genesis::planet::direction(7,40); const double left=s.before(p,jd+.013), then=jd+.013+left/(s.speed()*std::cos(7*genesis::planet::kPi/180))/86400; must(s.heightAt(p,then)>=top*.97,"the crest comes when before() says so");
    // The sea draws back before a crest and never behind one: a minute before it the shoals are dry, half an hour before it nothing has moved yet.
    const auto off=[&](double metres) { return s.ebb(p,jd+.013+(left-metres)/(s.speed()*std::cos(7*genesis::planet::kPi/180))/86400); };
    must(off(7000)<-3 && off(12900)>-.1 && off(20000)==0 && off(-500)==0,"the sea draws back before the crest"); must(s.ebb(genesis::planet::direction(80,40),jd)==0,"and not at the poles");
    std::printf("speed %.1f m/s, height %.0f m, slopes %.2f and %.2f\n",s.speed(),top,front,-back);
}

// The giant waves of Surge.h without a picture: where they are, how high, how fast; the camera and the page ask the same numbers the shader draws.
#include "Surge.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"surge: %s\n",what); std::exit(1); } }

int main() {
    const double R=7008100, jd=2461398.25; Surge s([](int) -> const Air* { return nullptr; }); s.set(0,R,{});
    // One wave an hour, to the west.
    const auto [lat,lon]=s.great(.7,jd); const double L=lat*180/genesis::planet::kPi, a=s.crest(lon,lat,jd), b=s.crest(a,lat,jd+60/86400.); must(std::fabs((a-b)*R-s.speed()*60)<1,"the crest goes west with its speed"); must(std::fabs(s.speed()-123.6)<1,"speed");
    // Each wave has its number, its own hour and bends, and one stretch as high as in the film; no two ever meet.
    int id=-1, next=-1; s.crest(a,lat,jd,&id); must(Surge::big(id,lat)>.98,"the great stretch"); double wait=0; for (int i=1;i<200;++i) { s.crest(a,lat,jd+i/1440.,&next); if (next!=id) { wait=i; break; } } must(wait>10 && wait<60,"half the way to the next one");
    double closest=1e9, widest=0; int great=0, all=0; for (double y=-1.2;y<=1.2;y+=.1) { double last=-100; for (double x=-3.1;x<3.1;x+=.004) { int k=0; const double c=s.crest(x,y,jd,&k); if (c<=last+1e-9) continue; if (last>-50) { closest=std::min(closest,c-last); widest=std::max(widest,c-last); } last=c; ++all; great+=Surge::big(k,y)>.8; } }
    must(closest*R*s.ridges()/(2*genesis::planet::kPi*R)>.2 && widest*s.ridges()/(2*genesis::planet::kPi)<1.8,"no two meet, no gap of hours"); must(great>all*.12 && great<all*.5,"most of a crest is lower than in the film");
    double top=0, low=1e9, day=0; int passed=0; const auto at=[&](double lat, double t) { return s.heightAt(genesis::planet::direction(lat,a*180/genesis::planet::kPi-1.2),jd+t/86400); };
    bool up=at(L,0)>200;
    for (int t=0;t<6*3600;t+=5) { const double h=at(L,t); top=std::max(top,h); low=std::min(low,h); day+=h>0; if (h>200 && !up) ++passed; up=h>200; }
    must(passed>=5 && passed<=7,"about six waves in six hours"); must(top>600 && top<1210 && low==0,"height");
    // The crest is a chain of summits and saddles, not a wall with a level top; none is higher than the film says.
    double peak=0, pass=1e9; int turns=0; double last=0, way=0; for (double lat=L-4;lat<L+4;lat+=.002) { if (Surge::big(id,lat*genesis::planet::kPi/180)<.98) continue; const double c=s.crest(a,lat*genesis::planet::kPi/180,jd); double h=0; for (double off=-3000;off<=3000;off+=60) h=std::max(h,s.heightAt(genesis::planet::direction(lat,c*180/genesis::planet::kPi+off/(R*std::cos(lat*genesis::planet::kPi/180))*180/genesis::planet::kPi),jd));
        peak=std::max(peak,h); pass=std::min(pass,h); if ((h-last)*way<0) ++turns; way=h-last; last=h; }
    must(peak>1120 && peak<1210 && pass>500 && pass<800,"summits and saddles"); must(turns>100,"many of them"); must(day*5/(6*3600.)<.1,"most of the time the sea is flat");
    must(at(80,0)==0 && at(-80,900)==0,"no waves at the poles");
    // The front is steeper than the back, and neither is a wall.
    double front=0, back=0, was=at(L,0); for (int t=1;t<2400;++t) { const double h=at(L,t), k=(h-was)/s.speed(); front=std::max(front,k); back=std::min(back,k); was=h; }
    must(front>.7 && front<1.3 && -back<front*.5,"slopes");
    // before(): the way to the crest is what is left until it stands there.
    const auto p=genesis::planet::direction(L,a*180/genesis::planet::kPi-1.2); const double left=s.before(p,jd), then=jd+left/(s.speed()*std::cos(lat))/86400; must(s.heightAt(p,then)==std::max(s.heightAt(p,then),500.),"the crest comes when before() says so");
    // The sea draws back before a crest and never behind one: a minute before it the shoals are dry, half an hour before it nothing has moved yet.
    const auto off=[&](double metres) { return s.ebb(p,jd+(left-metres)/(s.speed()*std::cos(lat))/86400); };
    must(off(7000)<-3 && off(12900)>-.1 && off(20000)==0 && off(-500)==0,"the sea draws back before the crest"); must(s.ebb(genesis::planet::direction(80,40),jd)==0,"and not at the poles");
    // The date stands still, the waves do not. Down here a second is a second; from space they go faster, and nobody who flies to meet one loses it for that.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); const double from=w.crest(lon,lat,jd); for (int i=0;i<600;++i) w.run(.1,2000); must(std::fabs((from-w.crest(lon,lat,jd))*R-w.speed()*60)<1 && w.pace()==1,"a minute of the page is a minute of the wave");
        must(Surge::paceAt(1e7)>599 && Surge::paceAt(1e9)<601,"six hundred times faster from space"); double was=1; for (double h=1e3;h<1e8;h*=1.1) { const double k=Surge::paceAt(h); must(k>=was && k<was*1.6,"and no jump on the way"); was=k; }
        const double before=w.crest(lon,lat,jd); w.meet(10); for (int i=0;i<99;++i) w.run(.1,1e7); must(std::fabs((before-w.crest(lon,lat,jd))*R-w.speed()*9.9)<1,"it waits for one who comes to meet it"); w.run(.2,1e7); w.run(.1,1e7); must(w.pace()>500,"and then goes on"); }
    std::printf("speed %.1f m/s, crest %.0f..%.0f m, %d turns in 8 degrees, slopes %.2f and %.2f\n",s.speed(),pass,peak,turns,front,-back);
}

// The giant waves of Surge.h without a picture: where they are, how high, how fast; the camera and the page ask the same numbers the shader draws.
#include "Waterline.h"
#include "Surge.h"
#include <array>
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
    std::printf("crest %.0f..%.0f m\n",pass,peak); must(peak>1120 && peak<1210 && pass>850 && pass<1000,"summits and saddles"); must(turns>100,"many of them"); must(day*5/(6*3600.)<.1,"most of the time the sea is flat");
    must(at(80,0)==0 && at(-80,900)==0,"no waves at the poles");
    // The front is steeper than the back, and neither is a wall.
    double front=0, back=0, was=at(L,0); for (int t=1;t<2400;++t) { const double h=at(L,t), k=(h-was)/s.speed(); front=std::max(front,k); back=std::min(back,k); was=h; }
    std::printf("slopes %.2f and %.2f\n",front,-back); must(front>1.2 && front<2.2 && -back<front*.5,"slopes");
    // No wave anywhere between the belts of calm is a hill: each stands seven hundred metres high at least.
    for (double y=-.8;y<.81;y+=.2) for (double x=-3;x<3;x+=.06) { const double c=s.crest(x,y,jd); double h=0; for (double o=-2700;o<=2700;o+=30) h=std::max(h,s.heightAt(genesis::planet::direction(y*180/genesis::planet::kPi,(c+o/(R*std::cos(y)))*180/genesis::planet::kPi),jd)); must(h>700,"a low wave"); }
    // The crest lives: in half a minute it has risen or sagged by tens of metres along its length, and never by a jump.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); const auto tops=[&] { std::array<double,40> to{}; for (int i=0;i<40;++i) { const double y=lat+i*250/R, c=w.crest(lon,y,jd); for (double o=-2700;o<=2700;o+=20) to[std::size_t(i)]=std::max(to[std::size_t(i)],w.heightAt(genesis::planet::direction(y*180/genesis::planet::kPi,(c+o/(R*std::cos(y)))*180/genesis::planet::kPi),jd)); } return to; };
        const auto off=[](const auto& a, const auto& b) { double d=0; for (std::size_t i=0;i<a.size();++i) d+=std::fabs(a[i]-b[i])/a.size(); return d; }; const auto then=tops(); w.run(1/60.,2); const double soon=off(then,tops()); w.run(30,2); const double later=off(then,tops()); std::printf("the crest moves %.2f m in a picture, %.0f m in half a minute\n",soon,later); must(soon<1 && later>15,"the crest lives"); }
    // before(): the way to the crest is what is left until it stands there.
    const auto p=genesis::planet::direction(L,a*180/genesis::planet::kPi-1.2); const double left=s.before(p,jd), then=jd+left/(s.speed()*std::cos(lat))/86400; must(s.heightAt(p,then)==std::max(s.heightAt(p,then),500.),"the crest comes when before() says so");
    // Wherever and whenever one comes down between the belts of calm, a wave as high as in the film is on its way and comes within minutes; one already near is left as it is.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); int skips=0, great=0, places=0; for (double y=-48;y<=48;y+=8) for (double x=-175;x<180;x+=23) { const Vec up=genesis::planet::direction(y,x); w.run(977,2000); const double had=w.before(up,jd); const bool skipped=w.skip(up,1.35,jd); const double comes=w.before(up,jd); ++places; skips+=skipped;
            must(skipped ? std::fabs(comes-Surge::kFrom)<300 : comes==had && had<Surge::kComes && had>-Surge::kPassed,"a wave is on its way"); int id=0; w.crest(genesis::planet::longitude(up)*genesis::planet::kPi/180,y*genesis::planet::kPi/180,jd,&id); if (skipped) great+=Surge::big(id,y*genesis::planet::kPi/180)>.9;
            must(!w.skip(up,1.35,jd),"and then it comes by itself"); if (!skipped || y!=-8 && y!=16) continue; double high=0, wait=0; for (int i=0;i<600;++i) { w.run(1,2); must(!w.skip(up,2,jd),"no wave is taken away in sight"); const double h=w.heightAt(up,jd); if (h>high) { high=h; wait=i; } } must(high>500 && wait>150 && wait<230,"it comes in three or four minutes"); }
        std::printf("%d places, the wait left out at %d, a great wave at %d\n",places,skips,great); must(great==skips && skips>places*.6,"a great one everywhere"); const Vec up=genesis::planet::direction(10,40); w.run(2000,2e3); const double from=w.before(up,jd); must(!w.skip(up,2e5,jd) && w.before(up,jd)==from,"from above nothing is moved"); w.meet(5); must(!w.skip(up,2,jd),"nor while one flies to a wave"); }
    // One who stands on the bed is taken in, carried up under the surface and set down again without a jump; one who comes from the air stops at the water, and a step more leads in.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); const auto [gy,gx]=w.great(.7,jd); double x=gx; const auto at=[&] { return genesis::planet::direction(gy*180/genesis::planet::kPi,x*180/genesis::planet::kPi); }; x-=(w.before(at(),jd)>0 ? 6000-w.before(at(),jd) : 6000)/(R*std::cos(gy));
        const auto ride=[&](double start) { double eye=start, most=0, top=0, in=0, step=0; for (int i=0;i<60*200;++i) { w.run(1/60.,2); w.stand(eye,at(),jd,1/60.); const double floor=std::max(w.heightAt(at(),jd)-w.deep(),0.), want=std::max(floor+start,floor+.01), was=eye; eye=start<20 ? std::max(want,floor) : std::max(eye,floor+1); most=std::max(most,w.under()); top=std::max(top,eye); in+=w.under()>0; step=std::max(step,std::fabs(eye-was)); } return std::array<double,4>{most,top,in/60,step}; };
        const auto low=ride(2); std::printf("one who stands: at most %.1f m under water for %.0f s, carried up to %.0f m, %.1f m in a picture at most\n",low[0],low[2],low[1],low[3]); must(low[0]>4 && low[0]<20 && low[2]>20 && low[1]>500 && low[3]<6.5,"taken in and carried");
        const Vec up=at(); w.stand(400,up,jd,.1); w.stand(30,up,jd,9); for (int i=0;i<99;++i) w.stand(30,up,jd,.1); must(w.deep()<.1,"from the air the water is ground"); }
    // The free camera at the skin of the water (Waterline.h) floats over the wave; one who dives stays in it, as deep as he was.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); const auto [gy,gx]=w.great(.7,jd); double x=gx; const auto at=[&] { return genesis::planet::direction(gy*180/genesis::planet::kPi,x*180/genesis::planet::kPi); }; x-=(3600-w.before(at(),jd))/(R*std::cos(gy));
        for (const double hand:{.46,-6.}) for (const double fps:{60.,20.}) { Surge v=[&] { Surge q([](int) -> const Air* { return nullptr; }); q.set(0,R,{}); return q; }(); genesis::world::Waterline line; double top=0, near=1e9, far=-1e9, step=0, was=0; const Vec up=at();
            for (int i=0;i<200*fps;++i) { v.run(1/fps,2); const double wave=v.heightAt(up,jd), bed=-8-wave; line.step(hand,wave,bed,{},1/fps,wave>1); if (i>fps*2) { const double over=line.eye()-wave; near=std::min(near,over); far=std::max(far,over); step=std::max(step,std::fabs(line.eye()-was)); } was=line.eye(); top=std::max(top,wave); }
            std::printf("hand at %.2f m, %.0f pictures a second: %.2f..%.2f m from the water of a wave of %.0f m, %.1f m a picture\n",hand,fps,near,far,top,step); must(top>500,"the wave went over the place"); must(hand>0 ? near>.04 && far<.8 : far<-5 && near>-8,"the eye goes with the giant wave"); } }
    // The date stands still, the waves do not. Down here a second is a second; from space they go faster, and nobody who flies to meet one loses it for that.
    {   Surge w([](int) -> const Air* { return nullptr; }); w.set(0,R,{}); const double from=w.crest(lon,lat,jd); for (int i=0;i<600;++i) w.run(.1,2000); must(std::fabs((from-w.crest(lon,lat,jd))*R-w.speed()*60)<1 && w.pace()==1,"a minute of the page is a minute of the wave");
        must(Surge::paceAt(1e7)>599 && Surge::paceAt(1e9)<601,"six hundred times faster from space"); double was=1; for (double h=1e3;h<1e8;h*=1.1) { const double k=Surge::paceAt(h); must(k>=was && k<was*1.6,"and no jump on the way"); was=k; }
        const double before=w.crest(lon,lat,jd); w.meet(10); for (int i=0;i<99;++i) w.run(.1,1e7); must(std::fabs((before-w.crest(lon,lat,jd))*R-w.speed()*9.9)<1,"it waits for one who comes to meet it"); w.run(.2,1e7); w.run(.1,1e7); must(w.pace()>500,"and then goes on"); }
    std::printf("speed %.1f m/s, crest %.0f..%.0f m, %d turns in 8 degrees, slopes %.2f and %.2f\n",s.speed(),pass,peak,turns,front,-back);
}

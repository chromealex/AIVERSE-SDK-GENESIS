// The way of the sandworm (examples/planet/SandWorm.h): a closed ring, one speed, two leaps a lap, a body that never slides, and open sand under each of its places.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/SandWorm.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::cerr<<"sandworm: "<<what<<" ("<<got<<")\n"; } }

int main(int argc, char** argv) {
    const SandWorm r; const double lap=r.lap();
    check(lap>2300 && lap<2800,"length of a lap",lap);
    double worst=0, turn=0; auto was=r.at(-1), at=r.at(0); for (double s=1;s<=lap+1;++s) { const auto p=r.at(s); worst=std::max(worst,std::fabs(std::hypot(p.x-at.x,p.y-at.y)-1)); turn=std::max(turn,std::hypot(p.x-2*at.x+was.x,p.y-2*at.y+was.y)); was=at; at=p; }
    check(worst<.02,"a metre of the way is a metre on the ground, also where the ring closes",worst); check(turn<1/140.,"no bend tighter than the body can take",1/turn);
    // Up and down: under the sand most of the way, out twice, never steeper than sand can be climbed out of, no corner.
    int outs=0; bool up=false; double top=-99, low=99, steep=0, kink=0; for (double s=0;s<lap;s+=.5) { const double h=r.lift(s), k=(r.lift(s+.5)-h)*2; top=std::max(top,h); low=std::min(low,h); steep=std::max(steep,std::fabs(k)); kink=std::max(kink,std::fabs((r.lift(s+.5)-2*h+r.lift(s-.5))*4)); if (h>0 && !up) ++outs; up=h>0; }
    check(outs==SandWorm::kLeaps,"leaps in a lap",outs); check(std::fabs(top-SandWorm::kHigh)<.1 && low==-SandWorm::kDeep,"height",top); check(steep<.62,"slope",steep); check(kink<1/80.,"bend",kink);
    check(std::fabs(r.lift(r.leap(0)-SandWorm::gate()))<.01 && std::fabs(r.lift(r.leap(1)+SandWorm::gate()))<.01,"where it goes through the sand");
    // wait() and out() agree with lift().
    for (double s=0;s<lap;s+=7) { bool any=false; for (double b=0;b<=SandWorm::kLong;b+=.25) any|=r.lift(s-b)>0; check(any==r.out(s) || std::fabs(std::fabs(r.from(s))-SandWorm::gate())<1 || std::fabs(r.from(s)-SandWorm::gate()-SandWorm::kLong)<1,"out",s); const double w=r.wait(s); check(w>=0 && std::fabs(r.lift(s+w*SandWorm::kSpeed))<.05,"wait",w); }
    // The swell runs with it, is gone far from it and never tears.
    const double deep=r.leap(0)+lap/4; double most=0, far=0, jump=0;
    for (double b=-100;b<800;b+=2) for (double w=-80;w<=80;w+=2) { const double h=r.swell(deep,b,w); check(h>=0 && h<13,"swell",h); most=std::max(most,h); if (std::fabs(w)>62 || b<-45) far=std::max(far,h); jump=std::max(jump,std::fabs(r.swell(deep,b+.5,w)-h)); }
    check(most>6 && most<10,"height of the swell",most); check(far<.12,"flat beside it",far); check(jump<.4,"no step in it",jump);
    double before=0; for (double t=0;t<lap;t+=.5) { const double h=r.swell(t,30,12); if (t>0) check(std::fabs(h-before)<.5,"nor in time",h-before); before=h; }
    // The places in the numbers of the planet: all of each ring is sand, and gentle enough to see it.
    std::ifstream films(argc>1 ? argv[1] : "examples/site/films/systems.json"); const std::string told{std::istreambuf_iterator<char>(films),{}}; std::string body, planet;
    const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    for (auto at2=told.find("\"numbers\"",told.find("film-canopus"));at2!=std::string::npos;at2=told.find("\"numbers\"",at2+9)) if (const auto one=object(told.find('{',at2)); one.find("sandSea")!=std::string::npos) body=one;
    if (const auto k=told.find("\"sandworm\""); k!=std::string::npos) planet=object(told.find('{',k));
    check(!body.empty() && !planet.empty(),"the planet and the places are in the list"); if (body.empty() || planet.empty()) return 1;
    const auto o=imagine(body,1024); const auto s=open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); const double R=s->radius();
    const Json j(planet); int places=0; for (;j.has("places."+std::to_string(places)+".0");++places) {
        const std::string key="places."+std::to_string(places); const Vec mid=direction(j.number(key+".0"),j.number(key+".1"));
        check(SandWorm::open(mid,R,[&](Vec d) { double share=0; return s->drowned(&d,1,&share) ? share : 0.; }),"rock in the way of place",places);
        double hi=-1e9, lo=1e9; for (int i=0;i<48;++i) { const double h=s->height(SandWorm::over(mid,R,r.at(lap*i/48)),4); hi=std::max(hi,h); lo=std::min(lo,h); } check(hi-lo<90,"hills on the ring",hi-lo);
    }
    check(places>=6,"places",places);
    if (!bad) std::cout<<"sandworm: ok, a lap of "<<lap<<" m, "<<places<<" places\n"; return bad!=0;
}

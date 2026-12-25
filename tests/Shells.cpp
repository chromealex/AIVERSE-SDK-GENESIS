// Houses of one skin (src/Shells.h, docs/shells.md) and the air that goes through a hollow (src/Breath.h). Nobody tells it what shapes there are, so here is asked only
// whether the skin is whole, whether what is found stands, can be entered and pays, and whether air behaves as it does.
//   c++ -std=c++20 -O2 -ffp-contract=off -Isrc tests/Shells.cpp -o shells && ./shells
#include "Shells.h"
#include "Ways.h"
#include <cstdio>
#include <set>
using namespace aiverse::genesis; using namespace aiverse::genesis::shells;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
int main() {
    { shelter::Place p; p.windMps=0; const std::vector<breath::Hole> flat{{1,.5,0},{1,.5,1}}, low{{1,.5,0},{2,.5,4}}, high{{1,.5,0},{5,.5,4}}; const double a=breath::through(p,flat,8), b=breath::through(p,low,8), c=breath::through(p,high,8);
      check(a<.01*b,"in a calm nothing goes through holes of one height",a,b); check(std::fabs(c/b-2)<.02,"it goes with the root of the height between them",c/b); const double want=.6*.5*std::sqrt(2*9.81*4*8/(273+p.warmC+8)/2); check(std::fabs(c/want-1)<.02,"as a handbook has it",c,want);
      p.windMps=4; check(breath::through(p,flat,0)>.2,"wind goes through",breath::through(p,flat,0)); check(breath::through(p,high,0)>breath::through(p,low,0),"a higher end sucks more",breath::through(p,high,0),breath::through(p,low,0)); }
    Site s; s.place.gravity=9.81; s.place.rainMm=500; s.people=6; s.time.stay=20; s.time.foodHours=.05; s.time.fuelHours=.1; cells::Hands h; h.fire=h.plants=true; s.have=cells::stuffs(h,s.body.heightM/4.5,.1,s.soil,s.place.rainMm); s=site(s); const auto bare=block(s);
    // A vessel that swells, bends over and has a mouth: the skin has no gap anywhere but the one that was cut.
    { Plan p; Shoot q; q.stuff=3; q.upper=3; q.wide={1.2,2,2.2,1,.4,.6}; q.longM=5; q.bend=1.1; q.lean=.1; q.thick=q.thin=.4; p.shoots={q}; const Form whole(s,p); int holes=0; const double e=.1; for (double x=whole.box[0]-.3;x<whole.box[3]+.3;x+=e) for (double y=whole.box[1]-.3;y<whole.box[4]+.3;y+=e) for (double z=.1;z<whole.box[5]+.3;z+=e) { const auto n=whole.near(0,x,y,z); if (n.in>-.02 || n.u>.93) continue; for (int d=0;d<3;++d) for (double g:{-e,e}) { const auto m=whole.near(0,x+(d==0)*g,y+(d==1)*g,z+(d==2)*g); if (m.out>0 && m.u<.93 && z+(d==2)*g>0) ++holes; } } check(holes==0,"inside touches outside",holes);
      const auto k=whole.skin(0,0,1.5); check(k.found && std::fabs(k.thick-.4)<.12,"how thick it is",k.thick); check(k.nx>.5,"which way it looks",k.nx); }
    // The same seed gives the same; what is given back stands in fine cells, pays, is entered, looks different, and is weighed alike by whoever compares.
    const auto a=offers(s,3,600,3), b=offers(s,3,600,3); check(!a.empty() && a.size()==b.size() && a[0].worth==b[0].worth,"twice the same"); std::set<int> looks; for (const auto& o:a) { const auto& v=o.fine.kept.verdict; check(v.over<=0 && v.loose<=0 && v.net>0,"it stands and pays",v.over,v.net); check(v.sleepers>3,"they get in",v.sleepers); check(o.mass.good(),"good matter"); check(looks.insert(o.fine.kept.look.number()).second,"two that look alike"); }
    if (!a.empty()) { const auto w=ways::weigh(s,ways::Built{"shell",a[0].mass,{}}); check(w.stands && w.worth>.6*a[0].worth,"weighed by the common reckoning",w.worth,a[0].worth); }
    // Who flies gets in where nobody walks up.
    { Plan p; Shoot q; q.stuff=3; q.upper=3; q.wide={-.1,.4,1.6,1.8,1.2,-.1}; q.longM=6; q.thick=.5; q.thin=.4; p.shoots={q}; p.decks={{0,2.8,3,false,1}}; p.gaps={{0,-1,0,.5,.9,0}}; auto wings=s; wings.body.flies=true; const auto stem=laid(s,bare,p); const auto high=[&](const Site& who) { cells::Fields f; cells::judge(who,stem,f,60,false); int n=0; for (int i=(stem.ground+6)*stem.nx*stem.ny;i<stem.size();++i) n+=f.floor[std::size_t(i)] && f.open[std::size_t(i)]<.6; return n; }; check(high(s)==0,"somebody walks up without a way",high(s)); check(high(wings)>20,"a room on a stem for who has wings",high(wings)); }
    std::printf(bad ? "%d failed\n" : "shells: ok\n",bad); return bad!=0;
}

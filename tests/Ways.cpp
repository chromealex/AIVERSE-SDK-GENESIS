// Where all ways of building meet (src/Ways.h, docs/ways.md): matter is read as it lies, everybody is weighed alike.
//   c++ -std=c++20 -O2 tests/Ways.cpp -o ways && ./ways
#include "../src/Ways.h"
#include <cmath>
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
/// A house of revolution: how far the middle of its skin is from the axis at a height; a way in on one side.
template<class F> static ways::Built turned(const char* way, fabric::Kind kind, double high, double wide, double thick, F&& r, double top=1e9) {
    ways::Built o; o.way=way; const double c=.12; const int n=int(2*wide/c)+4, k=int(high/c)+4; auto& m=o.mass; m.make(c,-n*c/2,-n*c/2,-2*c,n,n,k);
    for (int z=0;z<k;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=m.x(x), Y=m.y(y), Z=m.z(z); if (Z<0) continue; double d=1e9; for (double q=0;q<=high;q+=.04) d=std::min(d,std::hypot(std::hypot(X,Y)-r(q),Z-q)); const double full=std::clamp(.5+(thick/2-d)/c,0.,1.); const bool door=X>0 && std::fabs(Y)<.45 && Z<1.9, in=std::hypot(X,Y)<r(std::min(Z,high)) && Z<high; auto& e=m.cells[m.at(x,y,z)];
        if (full>.04 && Z<top && door) e.fill=std::uint8_t(ways::Air::Way); else if (full>.04 && Z<top) e={std::uint8_t(int(kind)+1),std::uint8_t(full*255),1}; else if (in) e.fill=std::uint8_t(ways::Air::Room); } return o;
}
int main() {
    cells::Site s; s.place.gravity=9.81; s.body.heightM=1.7; s.people=4; cells::Hands h; h.fire=h.trees=h.plants=true; s.have=cells::stuffs(h,s.body.heightM/4.5); const std::size_t had=s.have.size();
    const auto dome=turned("dome",fabric::Kind::Cob,3.2,2.9,.35,[](double z) { return 2.6*std::sqrt(std::max(0.,1-z*z/(3.2*3.2))); });
    const auto a=ways::weigh(s,dome), b=ways::weigh(s,dome); check(a.verdict.net==b.verdict.net,"twice the same"); check(a.stands,"a dome of clay stands",a.verdict.over,a.verdict.worst); check(a.verdict.sleepers>3.9,"all of them lie in it",a.verdict.sleepers); check(s.have.size()==had,"the site is as it was");
    { double kg=0, laid=0; for (const auto& e:dome.mass.cells) kg+=e.stuff ? e.fill/255.*.12*.12*.12*fabric::kPhysics[std::size_t(fabric::Kind::Cob)].dense : 0; for (const auto& e:a.block.s) if (e>2) laid+=a.site.have[std::size_t(e-1)].dense*std::pow(a.block.c,3); check(laid>.75*kg && laid<1.6*kg,"it weighs what it weighed",kg,laid); }
    // A trumpet that opens upwards lets the rain in; a lid on it does not. No name of a way is asked for.
    const auto open=turned("dome",fabric::Kind::Cob,2.6,3.4,.35,[](double z) { return 2+.45*z; }); const auto w=ways::weigh(s,open); check(w.verdict.need[std::size_t(cells::Need::Rain)]<a.verdict.need[std::size_t(cells::Need::Rain)],"open to the rain",w.verdict.need[std::size_t(cells::Need::Rain)],a.verdict.need[std::size_t(cells::Need::Rain)]);
    // Crumbs in the air are none of it.
    { auto c=dome; c.mass.cells[c.mass.at(1,1,c.mass.nz-2)]={std::uint8_t(int(fabric::Kind::Cob)+1),255,1}; check(ways::weigh(s,c).verdict.loose==0,"a crumb hangs on nothing"); }
    // The best first; a taste decides between what is nearly as good and never lifts what falls.
    { const std::vector<ways::Built> all{dome,open}; const auto plain=ways::weigh(s,all); const auto liked=ways::weigh(s,all,[&](const ways::Mass& m) { return m.nx==open.mass.nx ? 1. : -1.; },.2); check(plain.size()==2 && plain[0].worth>=plain[1].worth,"the best comes first"); check(liked[0].liked*liked[1].liked<0 && std::fabs(liked[0].worth-liked[0].verdict.net-liked[0].lived)<=.2001*std::fabs(liked[0].verdict.net+liked[0].lived),"a taste is worth so much and no more"); }
    { auto nothing=dome; nothing.mass.cells.clear(); check(ways::weigh(s,std::vector<ways::Built>{nothing}).empty(),"what is damaged is not weighed"); }
    // More floor is worth more to who lives there, but only as far as they have use for it.
    { const auto wide=ways::weigh(s,turned("dome",fabric::Kind::Cob,3.6,4.1,.45,[](double z) { return 3.8*std::sqrt(std::max(0.,1-z*z/(3.6*3.6))); })); check(wide.floorM2>1.6*a.floorM2 && wide.lived>a.lived,"room to live in",wide.lived,a.lived); check(a.chambers==1,"one hollow",a.chambers); }
    // A stuff of one's own.
    { auto grown=dome; cells::Stuff q=s.have[2]; q.hours*=.2; grown.more={q}; const auto g=ways::weigh(s,grown); check(g.verdict.build<a.verdict.build,"what costs less is cheaper",g.verdict.build,a.verdict.build); }
    std::printf(bad ? "%d failed\n" : "ways: ok\n",bad); return bad!=0;
}

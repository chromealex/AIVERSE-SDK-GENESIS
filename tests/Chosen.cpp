// A people takes a house (src/Chosen.h, docs/liking.md): what does not stand is never offered, however much it is liked; a wall gets a footing where the ground under it gives way; among houses
// nearly as good the liked one is taken, among very unlike ones the useful one; one mind takes the most useful.
//   c++ -std=c++20 -O2 -Isrc tests/Chosen.cpp -o chosen -pthread && ./chosen
#include "Chosen.h"
#include <cmath>
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
/// A skin about an axis, half as wide at a height as r says; a way in on one side; a lid: a slab of that half breadth on top; pit: how deep its floor is dug, up to the wall.
template<class F> static ways::Built turned(const char* way, double high, double wide, double thick, F&& r, double lid=0, double pit=0) {
    ways::Built o; o.way=way; const double c=.12; const int n=int(2*wide/c)+4, k=int((high+(lid>0 ? 2*thick : 0))/c)+4; auto& m=o.mass; const int down=int(pit/c+.5); m.make(c,-n*c/2,-n*c/2,-(down+1)*c,n,n,k+down);
    for (int z=0;z<m.nz;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=m.x(x), Y=m.y(y), Z=m.z(z), R=std::hypot(X,Y); if (Z<0) { if (down && z>0 && R<r(0)-.1) m.cells[m.at(x,y,z)].fill=std::uint8_t(ways::Air::Room); continue; } double d=1e9; for (double q=0;q<=high;q+=.04) d=std::min(d,std::hypot(R-r(q),Z-q)); double full=std::clamp(.5+(thick/2-d)/c,0.,1.); if (lid>0 && Z>high && Z<high+thick && R<lid) full=1; const bool door=X>0 && std::fabs(Y)<.45 && Z<1.9; auto& e=m.cells[m.at(x,y,z)];
        if (full>.04 && door) e.fill=std::uint8_t(ways::Air::Way); else if (full>.04) e={std::uint8_t(int(fabric::Kind::Cob)+1),std::uint8_t(full*255),1}; else if (R<r(std::min(Z,high)) && Z<high) e.fill=std::uint8_t(ways::Air::Room); } return o;
}
int main() {
    using namespace liking; cells::Site s; s.place.gravity=9.81; s.body.heightM=1.7; s.people=4; cells::Hands h; h.fire=h.trees=h.plants=true; s.have=cells::stuffs(h,s.body.heightM/4.5);
    const auto dome=turned("dome",3.2,2.9,.35,[](double z) { return 2.6*std::sqrt(std::max(0.,1-z*z/(3.2*3.2))); }), cone=turned("cone",4.4,2.9,.35,[](double z) { return 2.6*(1-z/4.4); }), table=turned("table",3.2,9,.35,[](double) { return 1.; },8.6);
    // A slab of clay seventeen metres wide on a stem falls, so it is not there to be liked.
    const std::vector<ways::Built> all{table,cone,dome}; const auto homes=standing(s,all), again=standing(s,all,3); check(!ways::weigh(s,table,1).stands,"the table falls"); check(homes.size()==2,"only what stands is offered",double(homes.size())); for (const auto& q:homes) check(q.built.way!="table" && q.use>0,"no house that falls"); check(homes.size()==again.size() && homes[0].use==again[0].use,"as many hands, the same houses"); if (homes.size()!=2) return 1; check(homes[0].use>=homes[1].use,"the best use first");
    kindred::Traits body; body.present=body.settled=true; body.seed=5; body.band=40; const auto folk=taste::folk(body,taste::Kin::Crested,{}); auto t=liking::taste(folk,folk.innate); t.stuff=stuffs({});
    { auto loves=t; loves.own={face(table.mass)}; const auto p=pick(loves,s,homes,.8,1.7,{},0); check(p.home>=0 && homes[std::size_t(p.home)].built.way!="table","who grew up in such a one does not get it either"); }
    // Nearly as good: the one that is liked. Much worse: not even then.
    { auto two=homes; two[0].use=10000; two[1].use=9500; for (int k=0;k<2;++k) { auto ours=t; ours.own={two[std::size_t(k)].face}; const auto p=pick(ours,s,two,.4,1.7,{},0); check(p.home==k,"it is one of ours that they take",p.home,k); check(!p.crowned && p.mass.cells.size()==two[std::size_t(p.home)].built.mass.cells.size(),"bare"); } two[1].use=3000; auto ours=t; ours.own={two[1].face}; check(pick(ours,s,two,.4,1.7,{},0).home==0,"what is of little use is not taken for its looks"); check(pick(ours,s,two,0,1.7).home==0,"who does not care takes the best"); }
    // What they take holds in fine cells too, with whatever is on it.
    { auto two=homes; const auto p=taken(t,s,two,.4,1.7,{fabric::Kind::Woven},1); check(p.home>=0 && ways::weigh(s,ways::Built{"",p.mass,{}}).stands,"what they move into stands"); std::vector<Home> none; check(taken(t,s,none,.4,1.7).home<0,"out of nothing, nothing"); }
    // Where the floor is dug out up to the wall the edge of the pit bears it, and gives way: it is dug out there too, and the wall goes on down. Before that such a house was given up, however much was laid into its walls.
    { auto dry=s; dry.place.rainMm=300; dry.place.quake=.1; dry.place.stormMps=30; dry.have=cells::stuffs(h,s.body.heightM/4.5,.1,dig::Kind::Loam,300); const auto w=ways::weigh(dry,turned("dug",4,2.9,.5,[](double z) { return 2.4*std::min(1.,std::sqrt(std::max(0.,(4-z)/1.5))); },0,.7),1); check(w.stands && w.footed>0,"a footing where the ground gives way",w.verdict.over,w.footed); }
    std::printf(bad ? "%d failed\n" : "chosen: ok\n",bad); return bad!=0;
}

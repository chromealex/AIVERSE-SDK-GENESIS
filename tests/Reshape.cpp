// A house tried in other shapes (src/Reshape.h), and what height and a cover are worth (src/Cells.h, src/Ways.h).
//   c++ -std=c++20 -O2 tests/Reshape.cpp -o reshape && ./reshape
#include "../src/Reshape.h"
#include <cmath>
#include <cstdio>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s (%g, %g)\n",what,a,b); } }
/// A hut with a way in, its floor `up` metres over the ground on a stem, and a flat cover `brim` metres past its wall.
static ways::Built hut(double up, double brim) {
    ways::Built o; o.way="hut"; const double c=.15, r=1.9, high=2.4, wide=r+brim+.3; const int n=int(2*wide/c)+2; auto& m=o.mass; m.make(c,-n*c/2,-n*c/2,0,n,n,int((up+high)/c)+4); const auto wood=std::uint8_t(int(fabric::Kind::Timber)+1);
    for (int z=0;z<m.nz;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=m.x(x), Y=m.y(y), Z=m.z(z)-up, d=std::hypot(X,Y); auto& e=m.cells[m.at(x,y,z)]; const auto lay=[&] { e={wood,255,1}; }; if (Z<0) { if (d<.45 || (Z>-c && d<r+.1)) lay(); continue; } if (Z>high && Z<high+c*1.01) { if (d<r+.1+brim) lay(); continue; } if (Z>high) continue; if (std::fabs(d-r)<c*.7) { if (X>0 && std::fabs(Y)<.45 && Z<1.9) e.fill=std::uint8_t(ways::Air::Way); else lay(); } else if (d<r) e.fill=std::uint8_t(ways::Air::Room); } return o;
}
static double matter(const ways::Mass& m) { double v=0; for (const auto& e:m.cells) if (e.stuff) v+=e.fill/255.; return v*std::pow(m.cell,3); }
int main() {
    using ways::detail::Turn; cells::Site s; s.body.heightM=1.7; s.people=3; s.place.warmC=24; s.place.seasonC=3; cells::Hands h; h.fire=h.trees=h.plants=true; s.have=cells::stuffs(h,s.body.heightM/4.5);
    // ----- height
    check(cells::strides(1)==2 && cells::strides(1.6)==2 && cells::strides(.5)>3 && cells::strides(.1)==3.5,"where it is light they step higher"); check(cells::swings(1)==1 && cells::swings(20)<.8 && cells::gusts(9)==1 && cells::gusts(40)>1.4,"aloft the day swings less and a storm pushes harder");
    const auto low=ways::weigh(s,hut(0,0),1), high=ways::weigh(s,hut(3,0),1); check(low.verdict.ladderM==0 && low.verdict.sleepers>2.8,"nobody needs a ladder to the ground",low.verdict.ladderM,low.verdict.sleepers); check(high.verdict.ladderM>2 && high.floorM2>.8*low.floorM2,"by a ladder they come to a floor on a stem",high.verdict.ladderM,high.floorM2);
    auto heavy=s; heavy.place.gravity=9.81*2.3; heavy.body.kg=110; check(ways::weigh(heavy,hut(3,0),1).verdict.ladderM==0,"who is too heavy for his arms has none");
    // ----- a cover
    const auto wide=ways::weigh(s,hut(0,2.5),1); check(wide.shadeM2>low.shadeM2+6,"under a wide cover there is floor",wide.shadeM2,low.shadeM2); check(wide.lived>low.lived,"and it is of use where it is warm",wide.lived,low.lived); auto cold=s; cold.place.warmC=-15; cold.place.seasonC=10; check(ways::weigh(cold,hut(0,2.5),1).shadeM2<wide.shadeM2*.2,"but of little in the frost");
    // ----- turns
    const auto had=hut(0,0); const auto same=ways::detail::turned(had.mass,{}); check(std::fabs(matter(same)/matter(had.mass)-1)<.02,"no turn, no change",matter(same),matter(had.mass)); { Turn t; t.what=Turn::Draw; t.at=.5; t.wide=1; t.k=3; const auto m=ways::detail::turned(had.mass,{t}); check(std::fabs((m.nz*m.cell)-(had.mass.nz*had.mass.cell+2))<.4,"drawn out it is higher",m.nz*m.cell,had.mass.nz*had.mass.cell); }
    { Turn a, b; a.what=b.what=Turn::Swell; a.at=b.at=1; a.wide=b.wide=1; a.k=1.8; b.k=1/1.8; const auto m=ways::detail::turned(had.mass,{a,b}); check(std::fabs(matter(m)/matter(had.mass)-1)<.05,"there and back again nothing is lost",matter(m),matter(had.mass)); }
    { Turn t; t.what=Turn::Beside; t.x=0; t.y=9; t.up=5; const auto m=ways::detail::turned(had.mass,{t}); check(std::fabs(matter(m)/matter(had.mass)-1)<.05,"what hangs on nothing is gone",matter(m),matter(had.mass)); }
    // ----- the search
    const std::vector<ways::Built> all{hut(0,0),hut(0,.6)}; const auto one=ways::reshape(s,all,5,25,{},0,1), two=ways::reshape(s,all,5,25,{},0,2); check(one.size()==two.size() && !one.empty(),"something better is found",double(one.size()),double(two.size())); for (std::size_t i=0;i<std::min(one.size(),two.size());++i) check(one[i].mass.packed()==two[i].mass.packed(),"the same by one hand and by two");
    for (const auto& b:one) { const auto w=ways::weigh(s,b,1); check(w.stands && w.worth>std::min(low.worth,ways::weigh(s,all[1],1).worth),"it stands and is worth more",w.worth,low.worth); }
    // ----- side by side
    { const auto& one=had.mass; const auto far=ways::joined(one,6,3,1,1,false), near=ways::joined(one,6,3,.8,.8,true); check(std::fabs(matter(far)/(6*matter(one))-1)<.02,"six side by side are six",matter(far),6*matter(one)); check(near.good() && matter(near)<.95*matter(far) && near.nx<far.nx,"closer they need less",matter(near),matter(far)); check(!ways::joined(one,5000,70,1,1,false).good(),"too many are none");
      const auto big=ways::coarser(one,.27); check(big.cell==.27 && std::fabs(matter(big)/matter(one)-1)<.08,"in larger cells there is as much of it",matter(big),matter(one)); auto six=s; six.people=6; six.time.stay=8; const auto o=ways::gathered(six,{had},3,3,6), again=ways::gathered(six,{had},3,3,6,{},0,2); check(o.size()==1 && again.size()==1 && o[0].mass.packed()==again[0].mass.packed(),"two huts make one house, every time the same",double(o.size())); if (o.size()==1) { const auto w=ways::weigh(six,o[0],1); check(w.stands && w.verdict.sleepers>5.5,"and six live in it",w.verdict.sleepers); } }
    check(low.door>=0 && (low.door<20 || low.door>340),"the door of the hut is where it is",low.door);
    // ----- what is of no use
    { auto chill=s; chill.place.warmC=14; chill.time.stay=8; auto fin=hut(0,0); auto& m=fin.mass; { const auto old=m; m.make(old.cell,old.x0-3,old.y0,old.z0,old.nx+20,old.ny,old.nz); for (int k=0;k<old.nz;++k) for (int j=0;j<old.ny;++j) for (int i=0;i<old.nx;++i) m.cells[m.at(i+20,j,k)]=old.cells[old.at(i,j,k)]; } for (int k=0;k<m.nz;++k) for (int j=2;j<m.ny-2;++j) if (m.z(k)<1.6) m.cells[m.at(1,j,k)]={std::uint8_t(int(fabric::Kind::Timber)+1),255,1}; const double with=matter(m); const auto w=ways::weigh(chill,fin,1); const auto o=ways::pared(chill,fin); const auto v=ways::weigh(chill,o,1); check(w.worth>0,"where it is chilly a hut is worth something",w.worth); check(matter(o.mass)<with-.3 && matter(o.mass)>.95*matter(hut(0,0).mass),"of a fence only what keeps the wind off stays, and all of the hut",matter(o.mass),with); check(v.stands && v.worth>w.worth && v.verdict.sleepers>2.8,"and the house stays a house",v.worth,w.worth); }
    if (!bad) std::puts("reshape: ok"); return bad!=0;
}

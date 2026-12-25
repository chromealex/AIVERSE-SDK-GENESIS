// Matter cut up before it is laid (src/Pieces.h, docs/pieces.md): against labour measured on the Earth, and that the size answers to hands, weather, fire and weight. Nobody tells it a size.
//   c++ -std=c++20 -O2 -ffp-contract=off -Isrc tests/Pieces.cpp -o pieces && ./pieces
#include "Pieces.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::pieces;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
Piece of(const Task& t, Kind k, bool whole=true) { return detail::best(t,k,whole); }
}
int main() {
    Task t; t.straw=true; auto dry=t; dry.dryness=1; dry.rainMm=2; dry.warmC=25; auto wet=t; wet.dryness=.2; wet.rainMm=2300; wet.warmC=27;
    // Dried mud: making and laying a cubic metre took 7.2 and 10 hours (Murakami 2010, Smailes 2000). A piece is what one or two can lift.
    const auto mud=of(dry,Kind::Adobe,false); check(mud.any() && mud.hours>17.2/1.7 && mud.hours<17.2*1.7,"labour of dried mud",mud.hours,17.2); check(mud.kg>4 && mud.kg/mud.crew<1.6*dry.load,"weight of a piece",mud.kg); check(mud.framed,"every piece shaped by hand"); check(mud.h<mud.a && mud.thick<dry.c,"a thin wall of flat pieces",mud.h,mud.thick);
    // Thick pieces tear, small ones take too many hands' turns: the best lies between, and both sides of it are dearer.
    { auto big=mud, small=mud; big.a=big.b=.62; big.h=.31; big.crew=8; big.thick=.62; small.a=small.b=small.thick=.10; small.h=.05; auto roomy=dry; roomy.storm=0; roomy.quake=0; roomy.tall=.8; const bool b=detail::weigh(dry,big), s=detail::weigh(roomy,small); check(!b || big.lost>mud.lost+.1 || big.hours>mud.hours,"a huge piece is as good",big.lost,big.hours); check(s && small.hours>mud.hours*1.5,"crumbs are as good",small.hours,mud.hours); }
    check(detail::tears(t,.08)>detail::tears(t,.03)+.2,"thick clay does not tear",detail::tears(t,.08),detail::tears(t,.03)); { auto bare=t; bare.straw=false; check(detail::tears(bare,.04)>detail::tears(t,.04),"straw holds nothing"); }
    { const auto rain=of(wet,Kind::Adobe); check(rain.lost>mud.lost && rain.hours>of(dry,Kind::Adobe).hours,"rain spoils nothing",rain.lost,mud.lost); auto frost=t; frost.warmC=-27; check(!of(frost,Kind::Adobe).any(),"mud dries in the frost"); }
    // A joint tears the piece on it, a thick one sooner; it never bears more than the piece.
    { const double thin=detail::bears(5e6,.3e6,6,1.2e6,.3,.005,.065), thick=detail::bears(5e6,.3e6,6,1.2e6,.3,.03,.065); check(thin<5e6 && thick<thin*.8,"joints do no harm",thin,thick); }
    // Strong folk and a light world: larger pieces where they dry well. In the rain it is not the hands but the cracks that set the size. Small folk: smaller ones.
    { const auto may=[](Task q) { q.load=80; q.g=3; return q; }; auto small=dry; small.tall=.8; small.load=4; small.c=.8/4.5; small.needM3=1.5; const auto a=of(may(dry),Kind::Adobe,false), c=of(small,Kind::Adobe,false), d=of(may(wet),Kind::Adobe,false); check(a.kg>mud.kg && c.kg<mud.kg,"the hands do not matter",a.kg,c.kg); check(d.kg<a.kg,"nor the weather",d.kg,a.kg); }
    // Fire: none, no burnt clay; dear fuel makes the pieces small, for a thick one takes more of it.
    { auto hot=t; hot.hotK=1300; hot.fuel=.05; auto cheap=hot; cheap.fuel=.0005; const auto a=of(hot,Kind::Fired), b=of(cheap,Kind::Fired); check(a.any() && b.any() && a.fire>b.fire && a.a*a.b*a.h<=b.a*b.b*b.h,"fuel does not matter",a.kg,b.kg); bool fired=false; for (const auto& p:ways(t,true,true,true,false)) fired|=p.kind==Kind::Fired; check(!fired,"burnt without a fire"); }
    // Stone: with hammers of stone it is out of the question for a house, with hard edges and a crane it is not, and the blocks grow.
    { auto iron=t, crane=t; iron.rock=8; crane.rock=100; crane.liftKg=3000; const auto a=of(t,Kind::Ashlar), b=of(iron,Kind::Ashlar), c=of(crane,Kind::Ashlar); check(a.hours>3*b.hours && c.hours<b.hours && c.machine && c.kg>b.kg,"tools do not matter",a.hours,b.hours); check(b.hours>30 && b.hours<300,"labour of cut stone",b.hours); }
    { const auto snow=of(t,Kind::Ice), sod=of(t,Kind::Turf); check(snow.any() && snow.kg<1.6*t.load*snow.crew,"snow",snow.kg); check(sod.any() && std::min(sod.b,sod.h)<=.2,"turf thicker than its roots",sod.h); }
    // In the site: a stuff like the others. Wet earth waits for every layer, dry pieces once; burnt clay comes only in pieces; the size goes to the scene, and through a file.
    { Site s; s.place.quake=0; Hands h; h.fire=h.plants=true; h.hotK=1300; h.hotHours=.01; const double c=s.body.heightM/4.5; s.have=cells::stuffs(h,c); s.time.stay=30; lay(s,h,c); int adobe=0, cob=0, whole=0; for (std::size_t i=0;i<s.have.size();++i) { const auto& q=s.have[i]; if (q.kind==Kind::Adobe) adobe=int(i)+1; if (q.kind==Kind::Cob && !q.own) cob=int(i)+1; whole+=q.kind==Kind::Fired && !(q.piece[0]>0); } check(adobe && cob && !whole,"what they can lay",adobe,whole);
      auto b=cells::ground(s,16,10,5); const auto wall=[&](int k) { auto o=b; for (int z=5;z<9;++z) for (int y=4;y<12;++y) for (int x=4;x<12;++x) if (x==4 || x==11 || y==4 || y==11) o.s[std::size_t(o.at(x,y,z))]=std::uint8_t(k); for (int z=5;z<8;++z) o.s[std::size_t(o.at(4,7,z))]=o.s[std::size_t(o.at(4,8,z))]=0; for (int y=4;y<12;++y) for (int x=4;x<12;++x) o.s[std::size_t(o.at(x,y,9))]=std::uint8_t(k); return o; };
      const auto dry_=cells::judge(s,wall(adobe)), wet_=cells::judge(s,wall(cob)); check(dry_.sleepers>1 && wet_.sleepers>1 && s.have[std::size_t(cob-1)].sets>0,"nobody lives between the walls",dry_.sleepers,wet_.sleepers); auto quick=s; quick.have[std::size_t(cob-1)].sets=0; check(wet_.waits>cells::judge(quick,wall(cob)).waits+4*s.have[std::size_t(cob-1)].sets,"wet earth does not wait",wet_.waits);
      const auto m=cells::mass(s,wall(adobe),1); const auto p=m.of(std::uint8_t(int(Kind::Adobe)+1)); check(p.along>0 && p.joint>0 && m.pieces.size()==1,"pieces for a scene",p.along); std::vector<std::uint8_t> file; auto plain=m; plain.pieces.clear(); m.write(file); plain.write(file); ::genesis::world::mass::Mass r; std::size_t at=0; check(r.read(file.data(),file.size(),at) && r.pieces.size()==1 && r.pieces[0].high==p.high && r.packed()==m.packed(),"pieces in a file"); check(r.read(file.data(),file.size(),at) && r.pieces.empty() && at==file.size(),"a file without pieces"); at=0; check(!r.read(file.data(),file.size()/3,at),"a torn file"); }
    std::printf("dried mud %.0f x %.0f x %.0f cm, %.0f kg, %.0f h a m3\n",mud.a*100,mud.b*100,mud.h*100,mud.kg,mud.hours); std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}

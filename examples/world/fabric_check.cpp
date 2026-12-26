// What people build of (src/Fabric.h) on made-up planets, without a picture: the ground, the plants and the air decide, not a list by hand; what they can do decides
// how; nothing is built of what does not lie there; the same place tells the same; numbers stay in the range of known masonry (docs/building-stuffs.md).
//   c++ -std=c++20 -O2 -Isrc examples/world/fabric_check.cpp -o fabric_check && ./fabric_check
#include "Fabric.h"
#include "Gleam.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace fabric;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
Place earth(std::uint64_t site=1) {
    Place p; p.soilMix[std::size_t(mineral::M::felsic)]=600; p.soilMix[std::size_t(mineral::M::goethite)]=30; p.soilMix[std::size_t(mineral::M::humus)]=20; p.rockMix[std::size_t(mineral::M::felsic)]=700; p.rockMix[std::size_t(mineral::M::basalt)]=200;
    p.here={.6,.5,.6,.4,.4,0}; p.far={1,1,1,.9,.9,0}; p.trees=true; p.planet=7; p.site=site; return p;
}
People people(Way w, int age) { People o; o.way=w; o.age=age; return o; }
bool same(const Fabric& a, const Fabric& b) { return told(a)==told(b) && a.wall.colour==b.wall.colour; }
}

int main() {
    int all=0; std::array<int,std::size_t(Kind::count)> met{}; std::array<int,std::size_t(Rock::count)> rocks{}; for (int way=0;way<7;++way) for (int age=0;age<10;++age) for (std::uint64_t site=1;site<40;++site) {
        Place p=earth(site); p.trees=site%3!=0; p.mats=site%3==1; p.lifeless=site%7==0; if (p.lifeless) p.trees=p.mats=false; p.oxygenPa=site%5==0 ? 200 : 21000; p.here.clay=double(site%7)/7; p.here.fuel=site%3==2 ? 0 : .5; p.here.stone=double(site%5)/5; p.here.ice=site%6==0; p.warm=site%6==0 ? -12 : 22; p.cold=p.warm-18; p.rain=site%4 ? double(site*211%1500) : 0; p.grass=(p.trees || p.mats) && site%5!=2 && p.rain>0; if (site%9==4) p.soilMix[std::size_t(mineral::M::sulfate)]=120; p.gravity=.3+.05*double(site);
        const People who=people(Way(way),age); const Fabric f=weave(p,who); ++all; const std::string at=std::to_string(way)+"/"+std::to_string(age)+"/"+std::to_string(site)+" "+told(f); check(same(f,weave(p,who)),"twice the same "+at);
        for (const auto* s:{&f.wall,&f.frame,&f.roof,&f.woven,&f.cord,&f.trim,&f.clear,&f.fill}) {
            ++met[std::size_t(s->kind)]; ++rocks[std::size_t(s->rock)]; check(s->kind!=Kind::Reed || p.grass,"reed without stalks: "+at); check(s->kind!=Kind::Bone || !p.lifeless,"bones of nobody: "+at); check(s->kind!=Kind::Sulfur || p.rain<60,"sulfur in the rain: "+at);
            const auto& k=kKinds[std::size_t(s->kind)]; check(!k.fire || burns(p,who),"burnt without a fire: "+at); check(k.from<=age || s->kind==Kind::Living || s->kind==Kind::Thread,"before its time: "+at); check(!(s->kind==Kind::Timber || s->kind==Kind::Thatch) || p.trees || (p.grass && s->kind==Kind::Thatch),"wood without trees: "+at); check(s->kind!=Kind::Living || p.trees || p.mats,"living walls where nothing lives: "+at);
            check(s->kind!=Kind::Lime || !p.lifeless,"lime without small beings: "+at); check(s->kind!=Kind::Ice || p.warm<8,"ice in the heat: "+at); check(s->from!=From::Trade || age>=3,"trade before the roads: "+at); check(s->years>0 && s->mostM>=1 && s->thickM>0,"numbers: "+at); for (double c:s->colour) check(c>=0 && c<=1,"colour: "+at);
        }
        check(f.trim.kind!=Kind::Glaze || (f.glaze!=Paint::Leafdye && f.glaze!=Paint::Flowerdye && f.glaze!=Paint::Azurite),"a dye in a kiln: "+at);
    }
    // The ground shows in the wall: red earth makes a redder brick than pale earth, and the seed has no part in it.
    { Place a=earth(), b=earth(); b.soil={.42,.36,.28}; b.soilMix[std::size_t(mineral::M::goethite)]=2; const auto red=[](Rgb c) { return c[0]/c[2]; }; const auto x=weave(a,people(Way::Cast,2)), y=weave(b,people(Way::Cast,2)); check(x.wall.kind==Kind::Fired && y.wall.kind==Kind::Fired,"potters with clay and wood burn bricks"); check(red(x.wall.colour)>red(y.wall.colour)*1.3,"iron in the earth reddens the brick"); }
    { Place p=earth(); p.here.clay=0; p.here.stone=1; check(weave(p,people(Way::Cast,1)).wall.kind==Kind::Rubble,"stones where there are stones and no clay"); p.here.wood=p.here.fuel=p.far.wood=p.far.fuel=0; p.here.clay=1; p.here.stone=0; check(weave(p,people(Way::Cast,2)).wall.kind!=Kind::Fired,"no fuel, no burnt bricks"); }
    { Place p=earth(); const double one=stuff(p,people(Way::Cast,2),Kind::Fired).mostM; p.gravity=2; check(std::fabs(stuff(p,people(Way::Cast,2),Kind::Fired).mostM*2-one)<1,"twice the weight, half the height"); }
    { Place p=earth(); const double dry=stuff(p,people(Way::Cast,2),Kind::Cob).years; p.rain=2400; check(stuff(p,people(Way::Cast,2),Kind::Cob).years<dry*.6,"rain washes earth away"); }
    { Place p=earth(); p.oxygenPa=50; const auto f=weave(p,people(Way::Cast,2)); check(f.wall.kind!=Kind::Fired && f.trim.kind!=Kind::Glaze,"no oxygen, no kiln"); }
    // What somebody has worked out for the planet goes before the ages: mirrors burn bricks without air, and without metal there is none.
    { Place p=earth(); p.oxygenPa=50; People w=people(Way::Cast,5); w.can.told=w.can.heat=true; for (std::uint64_t site=1;site<60;++site) { p.site=site; p.here.ore=p.far.ore=1; const auto f=weave(p,w); check(f.wall.kind!=Kind::Metal && f.frame.kind!=Kind::Metal && f.roof.kind!=Kind::Metal && f.clear.kind!=Kind::Glass,"what they cannot make"); check(f.glaze!=Paint::Cobalt && f.glaze!=Paint::Malachite,"no copper, no blue"); } w.age=2; p.here.stone=0; check(weave(p,w).wall.kind==Kind::Fired,"mirrors burn bricks"); w.way=Way::Spun; w.can.carbon=true; w.age=4; check(weave(p,w).wall.kind==Kind::Carbon,"carbon thread"); }
    // How what was grown, frozen and spun looks (src/Gleam.h): it all follows from pores, water, thickness and climate.
    { const auto g=[&](Kind k, const Place& p, Hands can={}) { return gleam::look(stuff(p,people(Way::Cast,2),k),p,can); }; const auto share=[](const Rgb& c) { return c[0]>=0 && c[1]>=0 && c[2]>=0 && c[0]<=1 && c[1]<=1 && c[2]<=1; };
      for (double warm=-60;warm<=60;warm+=15) for (double rain:{0.,300.,3000.}) for (double light:{0.,.2,1.,6.}) for (Kind k:{Kind::Living,Kind::Bone,Kind::Ice,Kind::Lime,Kind::Thread,Kind::Film}) { Place p=earth(); p.warm=warm; p.cold=warm-15; p.rain=rain; p.light=light; const auto o=g(k,p); const std::string at=std::string(kNames[std::size_t(k)])+" at "+std::to_string(warm);
          check(share(o.deep) && share(o.leaf) && share(o.wall) && o.sheen>.01 && o.sheen<.08 && o.rough>.02 && o.rough<1 && o.creeps>=0 && o.pore>=.004 && o.layer>=.01 && o.wet>=0 && o.wet<=1,"a look out of range: "+at); for (std::size_t c=0;c<3;++c) check(o.wall[c]<=o.leaf[c]+1e-9,"more comes through a wall than through a leaf: "+at); check(o.glow==0,"it shines and nobody taught it to: "+at); }
      Place cold=earth(), wet=earth(); cold.warm=-10; cold.cold=-40; wet.rain=3000; const auto ice=g(Kind::Ice,cold); check(ice.deep[2]>ice.deep[0]*1.1 && ice.wall[2]>ice.wall[0],"deep ice is not blue"); check(ice.wall[1]>.05 && g(Kind::Living,earth()).wall[1]<.001 && g(Kind::Lime,earth()).wall[1]<.001,"light goes through the wrong walls");
      Place mild=cold; mild.cold=-8; check(ice.layer>g(Kind::Ice,mild).layer*1.5,"a colder night freezes no thicker coat"); check(g(Kind::Ice,earth()).wet>.9 && ice.wet==0,"ice melts in the cold or not in the warmth"); check(g(Kind::Living,wet).rough<g(Kind::Living,earth()).rough,"rain leaves a skin dull");
      const auto lime=g(Kind::Lime,earth()); check(lime.deep[1]<stuff(earth(),people(Way::Cast,2),Kind::Lime).colour[1],"wet lime is no darker than dry"); Place dim=earth(); dim.light=.2; check(g(Kind::Lime,dim).pore>lime.pore,"cups are no wider in dim light"); Hands can; can.alight=true; check(g(Kind::Living,earth(),can).glow==1 && g(Kind::Ice,earth(),can).glow==0,"living light is in the wrong stuff"); check(gleam::sort(Kind::Fired)==gleam::Sort::count,"brick has such a look"); }
    // Metals: the Earth has them all at about its own price; a dry dead rock has no ore; a big core leaves less gold above; what is thin costs more; dear metal goes into fewer houses.
    { using metals::Metal; metals::World e; const auto on=[](const metals::World& w, Metal m) { return metals::lode(w)[std::size_t(m)]; }; for (int i=0;i<metals::kMetals;++i) check(on(e,Metal(i)).lies,std::string("the Earth has ")+metals::kNames[std::size_t(i)].id); check(on(e,Metal::Iron).work>.002 && on(e,Metal::Iron).work<.015,"iron by hand"); check(on(e,Metal::Gold).work>300*on(e,Metal::Iron).work,"gold is dear");
      auto dry=e; dry.rainMm=dry.seaShare=dry.oxygenPa=0; dry.heat=.02; for (int i=0;i<metals::kMetals;++i) check(!on(dry,Metal(i)).lies,"nothing gathered ore there"); check(metals::frame(metals::lode(dry),3000,true)==Metal::count,"no metal to build of"); auto core=e; core.iron=.6; check(on(core,Metal::Gold).crust<on(e,Metal::Gold).crust,"a big core takes its gold"); auto bare=e; bare.iron=0; check(!on(bare,Metal::Iron).lies,"no iron, no iron ore"); bare=e; bare.fuel=.1; check(on(bare,Metal::Iron).work>5*on(e,Metal::Iron).work,"without fuel iron is dear"); auto thin=e; thin.rainMm=60; check(on(thin,Metal::Aluminium).tonnes<on(e,Metal::Aluminium).tonnes,"no rain, no bauxite");
      check(metals::fragment(metals::Rubble::Core,Metal::Platinum)>1000*on(e,Metal::Platinum).crust,"the heart of a broken body keeps its platinum"); check(metals::frame(metals::lode(e),1000,false)==Metal::count,"no heat, no metal");
      int cheap=0, dear=0; for (std::uint64_t site=1;site<200;++site) { Place p=earth(site); p.here.wood=p.far.wood=.2; People w=people(Way::Cast,5); w.can.told=w.can.heat=w.can.metal=true; w.can.price=.005; const auto a=weave(p,w); w.can.price=.05; const auto b=weave(p,w); cheap+=(a.wall.kind==Kind::Metal)+(a.frame.kind==Kind::Metal)+(a.roof.kind==Kind::Metal); dear+=(b.wall.kind==Kind::Metal)+(b.frame.kind==Kind::Metal)+(b.roof.kind==Kind::Metal); } check(cheap>dear,"dear metal goes into fewer houses "+std::to_string(cheap)+" "+std::to_string(dear)); }
    for (std::size_t i=0;i<met.size();++i) if (!met[i]) std::printf("nobody built of %s\n",kNames[i]); for (std::size_t i=1;i<rocks.size();++i) check(rocks[i]>0,std::string("a rock nobody met: ")+kRocks[i]);
    std::printf("%d fabrics, %d wrong\n",all,bad); return bad ? 1 : 0;
}

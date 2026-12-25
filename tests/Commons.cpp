// What a town builds together (src/Commons.h, docs/commons.md): the geometry against what is known, that it stands, and that the cause makes the difference, not luck.
//   c++ -std=c++20 -O2 tests/Commons.cpp -o commons && ./commons
#include "../src/Commons.h"
#include "../tools/world/peoples_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis; using namespace commons;
static int bad=0; static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g %g\n",what,a,b); } }
static peoples::Row row(const char* id) { for (const auto& r:peoples::rows()) if (std::string(r.id)==id) return r; std::printf("no such people: %s\n",id); std::exit(2); }
static Site at(const peoples::Row& r, double memory=.5, double rival=.35) { auto m=peoples::made(r); if (r.home==peoples::Home::Seabed) { std::erase_if(m.site.have,[](const auto& k) { return k.kind==Kind::Timber || k.from; }); m.site.place.trees=0; } const auto w=peoples::who(r); Town t; t.heads=1500; t.memory=memory; t.rival=rival; t.farM=200*std::cbrt(r.kg/65); t.roofM=2*r.heightM; return site(hollows::site(m.site,w,hollows::lives(w,m.site,7)),t); }
int main() {
    constexpr int kTry=24000; const auto vihor=at(row("vihor")), sea=at(row("seafloor")), wing=at(row("flyers4")), blind=at(row("stone5"));
    // The rim runs through its knots; a drum of clay has the skin and the weight of a drum.
    { Form q; q.a=q.b=4; q.tall=6; q.wide={1,1,1,1,1,1}; q.thick=.3; q.thin=1; q.closed=1; q.stuff=0; const auto l=line(q); check(std::fabs(l.at(3)-1)<1e-6 && std::fabs(l.z[kSlices]-6)<.01,"a drum is not a drum",l.at(3),l.z[kSlices]); const auto o=judge(vihor,ask(vihor,Deed::Trade),q); check(std::fabs(o.skinM2/(2*kPi*4*6)-1)<.02,"skin of a drum",o.skinM2,2*kPi*24); check(std::fabs(o.tons/(2*kPi*24*.3*vihor.stuffs[0].dense/1000)-1)<.02,"weight of a drum",o.tons);
      const Solid s(vihor,q); Kind k; check(s.at(4,0,3,k)<0 && k==vihor.stuffs[0].kind,"no wall where it stands"); check(s.at(0,0,3,k)>0 && s.room(0,0,3)<0,"no room in it"); check(s.at(4.6,0,3,k)>0 && s.room(4.6,0,3)>0,"the wall is too thick"); check(s.at(0,-4,1,k)>0,"no way in"); }
    // It stands, it pays, and the same numbers give the same.
    const auto a=live(vihor,Deed::Revere,7,kTry), b=live(vihor,Deed::Revere,7,kTry); check(a.any && a.sum.net==b.sum.net && a.form.tall==b.form.tall,"twice the same"); std::array<Kept,kDeeds> o[4]; const Site* all[]{&vihor,&sea,&wing,&blind}; for (int p=0;p<4;++p) for (int d=0;d<kDeeds;++d) { o[p][std::size_t(d)]=live(*all[p],Deed(d),7,kTry); const auto& k=o[p][std::size_t(d)]; check(k.any && k.sum.over<=1e-9,"does not stand or does not pay",p,d); check(k.sum.pressed<=1 && k.sum.pulled<=1 && k.sum.slack<=1,"trusted too far",p,d); if (d<4) check(k.sum.seats>.85*k.ask.heads,"no place for them",k.sum.seats,k.ask.heads); }
    // Four peoples, one deed: not one silhouette.
    for (int d=0;d<kDeeds;++d) for (int p=0;p<4;++p) for (int q=p+1;q<4;++q) { const auto& x=o[p][std::size_t(d)].form; const auto& y=o[q][std::size_t(d)].form; const auto lx=line(x), ly=line(y); double mx=0, my=0, off=0; for (int i=0;i<=20;++i) mx=std::max(mx,lx.at(x.tall*i/20*.999)), my=std::max(my,ly.at(y.tall*i/20*.999)); for (int i=0;i<=20;++i) off+=std::fabs(lx.at(x.tall*i/20*.999)/mx-ly.at(y.tall*i/20*.999)/my)/21; off+=.3*std::fabs(dmath::log(x.tall/mx/std::sqrt(x.a*x.b)/(y.tall/my/std::sqrt(y.a*y.b))))+.2*(x.stuff!=y.stuff || p!=q ? std::fabs(dmath::log(double(x.n)/y.n))*.3 : 0); check(off>.06,"two peoples, one building",d,off); }
    // A holy place is known by sight where there are eyes, else by its echo; who remembers nothing builds it low.
    check(o[0][1].sum.seen>.5,"not seen from afar",o[0][1].sum.seen); check(o[3][1].sum.seen==0 && o[3][1].sum.echoS>2,"the blind are given a landmark",o[3][1].sum.seen,o[3][1].sum.echoS); { const auto s=at(row("vihor"),0); const auto k=live(s,Deed::Revere,7,kTry); check(!k.any || k.sum.highM<o[0][1].sum.highM,"as high for nothing to remember",k.sum.highM,o[0][1].sum.highM); }
    // No fire in water nor in air with too little pull; where it burns the cover keeps clear of it and the smoke gets out.
    check(o[1][2].ask.firedW==0,"a kiln under water"); check(o[0][2].ask.firedW>0 && o[0][2].sum.smoke<.6 && o[0][2].form.wide[kKnots-1]+o[0][2].form.closed>0,"smoke stays",o[0][2].sum.smoke);
    // Stores are parted and closed; without beasts nobody needs a floor off the ground more than with them.
    for (int p=0;p<4;++p) { const auto& k=o[p][4]; check(k.form.n>1 && k.form.closed>.9,"stores in one heap, or open",k.form.n,k.form.closed); check(k.sum.vermin<.15,"eaten by others",k.sum.vermin); }
    // Whoever flies or swims needs no wall, whoever is robbed by nobody neither; a stronger pull asks for a lower one.
    check(!guard(wing).any && !guard(sea).any,"a wall for those who come from over it"); { auto calm=at(row("vihor"),.5,0); check(!guard(calm).any,"a wall against nobody"); auto heavy=row("vihor"); heavy.g=2.2; const auto h=guard(at(heavy)), v=guard(vihor); check(v.any && h.needM<v.needM,"the pull changes nothing",h.needM,v.needM); }
    // Thick air turns a small wheel; still air none.
    { auto thick=vihor; thick.density*=8; const auto g=grind(vihor), h=grind(thick); check(g.any && h.any && h.n*h.wheelM*h.wheelM*h.vanes<g.n*g.wheelM*g.wheelM*g.vanes*1.01 && h.wattsM2>g.wattsM2,"air makes no difference",h.wheelM,g.wheelM); auto still=vihor; still.base.base.from.place.windMps=.31; check(grind(still).net<g.net,"no wind and as good a mill"); }
    check(moor(vihor).any && !moor(sea).any,"a quay under water, or none by it"); check(moor(vihor,.02).outM>moor(vihor,.1).outM,"as long on a flat shore");
    // What it is told that a part is for is what the judge loses without it.
    { const auto w=why(vihor,o[0][1]); check(!w.empty(),"no reason"); for (const auto& q:w) check(q.fails || q.sum.net<o[0][1].sum.net,"a part for nothing",double(q.part),q.loss); }
    { const Solid s(vihor,o[0][4].form); const auto m=mass(s,1,.25); std::size_t full=0; for (const auto& c:m.cells) full+=c.stuff!=::genesis::world::mass::kNothing; check(full>200,"no matter in it",double(full)); }
    if (!bad) std::puts("ok");
    return bad ? 1 : 0;
}

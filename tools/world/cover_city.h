#pragma once
// The living cover of the ground (src/Mat.h) in a town of city_homes.h: whether this people keeps one by its body, its numbers and its land, and where it lies among its houses.
//
//   const Cover c=cover(t,stays(t.row,9150)); if (c.any()) c.thick(x,y);      // years since they began
#include "city_homes.h"
#include "../../src/Mat.h"
namespace cityhomes {
namespace mat=aiverse::genesis::mat;
struct Cover {
    mat::Verdict v; mat::Bed bed; double X=0, Y=0; bool any() const { return !bed.empty(); }
    /// body, wet: 0..1; vein: metres that the nearest tube stands out of it; fed: 0..1, how much of what the tube brings is about.
    struct At { double body=0, wet=0, vein=0, fed=0; };
    At at(double x, double y) const {
        const double u=((x-X)/bed.half*.5+.5)*mat::kSide-.5, w=((y-Y)/bed.half*.5+.5)*mat::kSide-.5; const int i=int(std::floor(u)), j=int(std::floor(w)); if (i<0 || j<0 || i+1>=mat::kSide || j+1>=mat::kSide) return {};
        double m[4]; for (int k=0;k<4;++k) { const auto g=[&](int a, int b) { return double(bed.map[(std::size_t(b)*mat::kSide+std::size_t(a))*4+std::size_t(k)]); }; const double a=u-i, b=w-j; m[k]=(g(i,j)*(1-a)+g(i+1,j)*a)*(1-b)+(g(i,j+1)*(1-a)+g(i+1,j+1)*a)*b; }
        At o; o.body=m[0]/255; o.wet=m[3]/255; const double r=m[2]/255*bed.veinM, in=(m[1]-128)/32*2*bed.half/mat::kSide, off=std::max(0.,r-in); const double wide=std::max(r,.9*bed.half/mat::kSide); o.vein=off<wide ? r*.8*std::sqrt(1-off*off/(wide*wide))*std::min(1.,r/wide*1.5) : 0;      // a tube finer than the map is as faint as it is fine
        o.fed=std::min(1.,m[2]/255*1.6)*std::exp(-off/(1.5+r*7)); return o; }
    double thick(double x, double y) const { const auto a=at(x,y); return a.body*bed.deepM+a.vein; } };
/// How they get about, as Mat.h asks it.
inline mat::Folk eaters(const peoples::Row& r, const peoples::Story& s, double people) {
    using peoples::Gait; mat::Folk f; f.kg=r.kg; f.foodW=s.at.body.watts; f.wideM=r.wideM; f.loadKg=s.at.body.loadKg; f.walkMps=s.at.body.walkMps; f.band=r.band; f.minds=r.minds; f.whole=r.minds>1; f.fire=s.fire; f.crust=r.crust; f.legs=r.legs; f.people=people;
    f.moves=r.gait==Gait::Crawl ? mat::Moves::Crawls : r.gait==Gait::Wing ? mat::Moves::Flies : r.gait==Gait::Float ? mat::Moves::Floats : r.gait==Gait::Rooted ? mat::Moves::Stays : mat::Moves::Walks; return f; }
/// How long they have lived in one place in that year of their history: till the soil of their gardens is tired (src/Means.h). They bring a sod of it along, so the cover of a place is as old as their stay there.
inline double stays(const peoples::Row& r, double year) { const auto st=peoples::story(r,7); return means::of(st->home,st->story,st->at.body,year).time.stay; }
/// years: since they began to keep it. Who glides over it lets it lie in the streets too, for that is what they keep it for; feet and wheels wear it off there.
inline Cover cover(const Town& t, double years, std::uint32_t seed=7) {
    const auto st=peoples::story(t.row,seed); double heads=0; Cover o; std::vector<mat::Mouth> mouths; for (const auto& b:t.B) if (b.use<2 && b.heads>0) { mouths.push_back({b.x,b.y,double(b.heads)}); heads+=b.heads; o.X+=b.x*b.heads; o.Y+=b.y*b.heads; } if (heads<1) return o; o.X/=heads; o.Y/=heads;
    // GIVEN(cover-dregs): half of all it is fed with are dregs, and those lie where the vats stand; by what brewing leaves.
    { double vats=0; for (const auto& b:t.B) vats+=b.use==2 && b.heads<=0; if (vats>0) { for (auto& m:mouths) m.heads*=.5; for (const auto& b:t.B) if (b.use==2 && b.heads<=0) mouths.push_back({b.x,b.y,.5*heads/vats}); } }
    for (auto& m:mouths) m.x-=o.X, m.y-=o.Y;
    const auto f=eaters(t.row,*st,heads); mat::Place p; p.ground=st->home.ground; p.starK=t.row.starK; p.windMps=st->at.place.windMps; p.under=t.row.home==peoples::Home::Seabed; o.v=mat::judge(f,p); std::fprintf(stderr,"  cover: %s, %.0f h a head a year, %s; %.0f m2 a head, its edge goes %.1f m a year\n",o.v.any ? "yes" : "no",o.v.net,std::string(mat::kWhySaid[std::size_t(o.v.why)].en).c_str(),o.v.m2,o.v.frontM); if (!o.v.any) return o;
    mat::Ground g; const auto& map=t.map; const double X=o.X, Y=o.Y; g.high=[&map,X,Y](double x, double y) { return map.high(x+X,y+Y); }; g.dry=[&map,X,Y](double x, double y) { return map.wet(x+X,y+Y)<=0; };
    if (f.moves!=mat::Moves::Crawls) g.way=[&t,X,Y](double x, double y) { double in=1e9; for (const auto& s:t.streets) { const double dx=s.bx-s.ax, dy=s.by-s.ay, u=std::clamp(((x+X-s.ax)*dx+(y+Y-s.ay)*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); in=std::min(in,std::hypot(x+X-s.ax-dx*u,y+Y-s.ay-dy*u)-s.w/2); } return in; };
    o.bed=mat::grow(o.v,f.foodW,mouths,g,years,900,seed); std::fprintf(stderr,"  they have stayed %.0f years: %.0f m2, up to %.0f m out, %.0f cm thick, %d veins up to %.0f cm thick\n",years,o.bed.coverM2,o.bed.reachM,o.bed.deepM*100,o.bed.veins,o.bed.veinM*200); return o;
}
} // namespace cityhomes

#pragma once
// What a machine on a field finds and what it leaves (docs/labour.md): the ripe crop as far as it has not been cut, stubble behind it, ground that has been turned. A tile is a metre of a
// lane; pose() says which of them are done. No renderer: the scene gets them as models among the others (LabourPost.h).
//   Model m=crop(wide, high, leaf);   stubble(...);   furrows(wide, chip, deep, soil);
#include "LabourPost.h"
#include "Wares.h"
#include <algorithm>

namespace genesis::world::works {
namespace field {
using camp::V; using camp::unit; using camp::cross; using camp::operator+; using camp::operator-; using camp::operator*; using hamlet::operator*; using ware::Mesh; using ware::Colour; using Rgb=std::array<double,3>;
inline double roll(unsigned a, unsigned b) { return hamlet::dice(a,b); }
/// Three levels of one tile, each a mesh of its own.
inline Model tile(std::array<Mesh,3> levels, double reach) { Model o; o.reach=reach; o.fine=9; Piece p; for (int l=0;l<3;++l) { auto& m=levels[std::size_t(l)]; const auto base=std::uint32_t(o.points.size()); const auto all=m.packed(); o.points.insert(o.points.end(),all.begin(),all.end()); p.from[l]=std::uint32_t(o.index.size()); p.count[l]=std::uint32_t(m.index.size()); for (const auto i:m.index) o.index.push_back(i+base); } o.pieces.push_back(p); return o; }
/// A blade or a stalk of three sides from a to b, bent by `bow`.
inline void blade(Mesh& m, V a, V b, V bow, double r0, double r1, Colour c, Colour tip, int parts, double open) {
    const V d=unit(b-a), x=unit(cross(std::fabs(d.x)<.9 ? V{1,0,0} : V{0,1,0},d)), y=cross(d,x); std::uint32_t last=0; for (int j=0;j<=parts;++j) { const double u=double(j)/parts; const V p=a*(1-u)+b*u+bow*(4*u*(1-u)); const double r=r0+(r1-r0)*u; m.lit(open+(1-open)*u,0,.3*(1-u),0); std::uint32_t first=0; for (int k=0;k<3;++k) { const double t=kPi*2*k/3; const V n=x*std::cos(t)+y*std::sin(t); const Colour q{float(c.r+(tip.r-c.r)*u),float(c.g+(tip.g-c.g)*u),float(c.b+(tip.b-c.b)*u),.1f}; const auto i=m.point(p+n*r,unit(n+V{0,0,.35}),q,camp::Stuff(ware::made(ware::Make::Reed)),.0072,u*.1); if (!k) first=i; } if (j) for (std::uint32_t k=0;k<3;++k) { const auto n=(k+1)%3; m.index.insert(m.index.end(),{last+k,last+n,first+n,last+k,first+n,first+k}); } last=first; }
}
}
// GIVEN(labour-crop): how many stalks stand on a square metre, that a ripe one has lost half of its colour, how rough turned ground lies; to come out of Fare.h and the plants of the planet.
/// leaf: linear colour of what grows there; high: of the ears over the ground.
inline Model crop(double wide, double high, field::Rgb leaf, unsigned seed) {
    using namespace field; std::array<Mesh,3> o; const Colour straw{.50,.36,.13,.1}, ripe{(leaf[0]*2+straw.r)*.5,(leaf[1]*2+straw.g)*.5,(leaf[2]*2+straw.b)*.5,.1}; static constexpr double dense[3]{150,40,14}, thick[3]{1,2.2,4.2}; for (int l=0;l<3;++l) { auto& m=o[std::size_t(l)]; const int n=int(dense[l]*wide); for (int i=0;i<n;++i) { const unsigned s=seed*7919u+unsigned(l*100000+i); const double x=roll(s,1)-.5, y=(std::floor(roll(s,2)*wide/.12)+.5+.35*(roll(s,3)-.5))*.12-wide/2, h=high*(.82+.3*roll(s,4)), a=2*kPi*roll(s,5), t=.75+.5*roll(s,6), k=thick[l]; const V foot{x,y,-.02}, lean{std::cos(a)*h*.10,std::sin(a)*h*.10,0}, top=foot+V{0,0,h}+lean; const Colour c=ripe*t, low=ripe*(t*.55);
            blade(m,foot,top,lean*-.4,.0016*k,.0011*k,low,c,l ? 1 : 3,.25); const V nod=unit(V{std::cos(a)*.7,std::sin(a)*.7,.75}), ear=top+nod*(high*.17); blade(m,top,top+nod*(high*.07),{},.0014*k,.0062*k,c,straw*(1.25*t),1,.9); blade(m,top+nod*(high*.07),ear,{},.0062*k,.0012*k,straw*(1.25*t),straw*(1.35*t),1,.95); if (l) continue;
            for (int b=0;b<4;++b) { const double w=a+b*1.57+.6; blade(m,top+nod*(high*.05*(b*.5+1)),ear+V{std::cos(w)*high*.05,std::sin(w)*high*.05,high*.06},{},.0006,.0002,straw*(1.3*t),straw*(1.4*t),1,1); } for (int b=0;b<2;++b) { const double w=a+2.4*b+1, z=h*(.25+.28*b); const V at=foot+V{0,0,z}+lean*(z/h); blade(m,at,at+V{std::cos(w)*high*.30,std::sin(w)*high*.30,-high*.02},{0,0,high*.07},.0030,.0006,low,c*.95,2,.5); } } }
    return tile(std::move(o),std::hypot(wide/2,.7)+high*.3);
}
inline Model stubble(double wide, double high, field::Rgb leaf, unsigned seed) {
    using namespace field; std::array<Mesh,3> o; const Colour straw{.52,.40,.17,.1}; (void)leaf; static constexpr double dense[3]{120,40,14}, thick[3]{1,2,3.6}; for (int l=0;l<3;++l) { auto& m=o[std::size_t(l)]; const int n=int(dense[l]*wide); for (int i=0;i<n;++i) { const unsigned s=seed*6007u+unsigned(l*100000+i); const double x=roll(s,1)-.5, y=(std::floor(roll(s,2)*wide/.12)+.5+.35*(roll(s,3)-.5))*.12-wide/2, a=2*kPi*roll(s,5), t=.7+.5*roll(s,6), k=thick[l]; if (roll(s,7)<.72) blade(m,{x,y,-.02},V{x+.015*std::cos(a),y+.015*std::sin(a),high*(.7+.5*roll(s,4))},{},.0017*k,.0015*k,straw*(.6*t),straw*(1.2*t),1,.5); else { const double q=.10+.22*roll(s,8); blade(m,{x,y,.012+.02*roll(s,9)},V{x+q*std::cos(a),y+q*std::sin(a),.010+.03*roll(s,10)},{0,0,.01},.0014*k,.0012*k,straw*t,straw*(1.1*t),1,.8); } } } return tile(std::move(o),std::hypot(wide/2,.6));
}
/// chip: from furrow to furrow; soil: linear colour. Lifted ground is a little darker, for it is still wet; a slice breaks into lumps of a hand, and those into crumbs.
inline Model furrows(double wide, double chip, double deep, field::Rgb soil, unsigned seed) {
    using namespace field; std::array<Mesh,3> o; const int rows=std::max(1,int(std::lround(wide/std::max(chip,.12)))); const double step=wide/rows, high=std::min(.35*deep,.4*step); const Colour wet{soil[0]*.72,soil[1]*.69,soil[2]*.66,.1};
    // Lumps: cells of which each has a height of its own, the nearest one counts. They come again after a metre and after a lane, so that tiles meet.
    const auto lumps=[&](double x, double y, int along, unsigned own) { const int across=std::max(1,int(std::lround(along*wide))); const double u=(x+.5)*along, v=(y/wide+.5)*across; const int i0=int(std::floor(u)), j0=int(std::floor(v)); double near=9, next=9, tall=0; for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const int a=((i0+i)%along+along)%along, b=((j0+j)%across+across)%across; const unsigned s=seed*811u+own*65537u+unsigned(b*along+a); const double dx=i0+i+.15+.7*roll(s,1)-u, dy=j0+j+.15+.7*roll(s,2)-v, d=std::sqrt(dx*dx+dy*dy); if (d<near) { next=near; near=d; tall=roll(s,3); } else next=std::min(next,d); } const double in=std::clamp((next-near)*1.8,0.,1.); return (tall*.75+.25)*(1-(1-in)*(1-in)); };
    const auto top=[&](double x, double y) { const double r=y/step-std::floor(y/step), back=r<.62 ? std::sin(kPi*r/.62*.5) : std::cos(kPi*(r-.62)/.38*.5); return .010+high*(back*.72+(.25+.75*back)*(.42*lumps(x,y,7,1)+.20*lumps(x,y,17,2)))+.10*high*lumps(x,y,37,3); };
    for (int l=0;l<3;++l) { auto& m=o[std::size_t(l)]; m.lit(.85,0,.2,0); const int along=l==0 ? 64 : l==1 ? 22 : 4, across=std::max(rows*4,int(std::lround(along*wide))); m.sheet(along,across,[&](double u, double v) { const double x=u-.5, y=(v-.5)*wide; return V{x,y,top(x,y)}; },wet,ware::made(ware::Make::Earth));
        if (l==2) continue; const int clods=int((l ? 12 : 60)*wide); for (int i=0;i<clods;++i) { const unsigned s=seed*4001u+unsigned(l*50000+i); const double r=(.004+.014*std::pow(roll(s,1),3.))*(l ? 1.5 : 1), y=(roll(s,2)-.5)*(wide-.06), x=(roll(s,3)-.5)*.97, a=kPi*roll(s,4), t=.8+.6*roll(s,5); m.lit(.9,0,.2,0); const V side{std::cos(a),std::sin(a),.5*roll(s,9)-.25}; m.block({x,y,top(x,y)+r*.2},{r*(.8+.5*roll(s,6)),r*(.7+.5*roll(s,7)),r*(.5+.4*roll(s,8))},wet*t,ware::made(ware::Make::Earth),unit(side),unit(cross(V{0,0,1},side)),r*.45); } }
    return tile(std::move(o),std::hypot(wide/2,.6));
}
} // namespace genesis::world::works

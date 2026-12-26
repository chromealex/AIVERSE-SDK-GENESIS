#pragma once
// What a town of src/ReefTown.h looks like: one skin over all its columns, and its matter for a scene. For reef_view.cpp.
#include "Mass.h"
#include "Fabric.h"
#include "ReefTown.h"
#include "home_view.h"
#include <vector>
namespace reefshape {
using namespace aiverse::genesis; using view::V;
/// Everything is reckoned in the town's own axes: x with the current, y towards the shore, z over the level of the sea.
struct Shape {
    const city::Shoal& q; const city::Folk& f; double C, half, all=-1e9; std::vector<float> lid;
    Shape(const city::Shoal& town, const city::Folk& who) : q(town), f(who), C(town.c), half(town.n*town.c/2), lid(std::size_t(town.n)*std::size_t(town.n),-1e9f) { for (int j=0;j<q.n;++j) for (int i=0;i<q.n;++i) for (int b=-1;b<=1;++b) for (int a=-1;a<=1;++a) if (up(i+a,j+b)) lid[std::size_t(j*q.n+i)]=std::max(lid[std::size_t(j*q.n+i)],float(up(i+a,j+b)*q.storey-deep(i+a,j+b)+1.2)); for (float l:lid) all=std::max(all,double(l)); }
    int up(int i, int j) const { return i<0 || j<0 || i>=q.n || j>=q.n ? 0 : int(q.storeys[std::size_t(j*q.n+i)]); } double deep(int i, int j) const { return double(q.deep[std::size_t(j*q.n+i)]); }
    city::Spot world(double x, double y) const { return {q.mid.x+x*q.ex-y*q.ey,q.mid.y+x*q.ey+y*q.ex}; }
    static double rough(double x, double y, double z) { return std::sin(x*.9+std::sin(y*.7)*1.3)*std::sin(y*.8+z*.5)*std::sin(z*1.1+x*.3); }
    /// Metres to the skin, less than nothing within; nowhere more than it is. what: 1 wall, 2 opening, 3 garden on a roof. storey: height over the floor below, in storeys; parts: how near one is to where two columns meet, 0 there.
    struct Near { int what=1; double storey=0, parts=1; };
    double at(V p, Near& o) const { o={}; const double X=(p.x+half)/C, Y=(p.y+half)/C; const int i=int(std::floor(X)), j=int(std::floor(Y)); if (i<0 || j<0 || i>=q.n || j>=q.n) return 1e9; const double l=lid[std::size_t(j*q.n+i)]; if (l<-1e8) return 2.+std::min({X-i,Y-j,i+1-X,j+1-Y})*C; if (p.z>l+3) return p.z-l;
        // The columns are how the town was reckoned, not how it looks: lime grows fastest where most water comes by, so corners round off and what is close closes up.
        double F=0, all_=0, gz=0, above=0, gx=0, gy=0, base=0, most=0, next=0; for (int b=-1;b<=1;++b) for (int a=-1;a<=1;++a) if (const int h=up(i+a,j+b)) { const auto id=std::uint64_t((j+b)*q.n+i+a); const double x=p.x-((i+a+.5+.34*(city::detail::hash(7,id)-.5))*C-half), y=p.y-((j+b+.5+.34*(city::detail::hash(8,id)-.5))*C-half), t=h*q.storey-deep(i+a,j+b)-.5*city::detail::hash(9,id), r2=(x*x+y*y)/(C*C), w=dmath::exp(-2.1*r2)*std::clamp((t-p.z)/1.6+.5,0.,1.); F+=w; gx+=x*w; gy+=y*w; const double near_=dmath::exp(-2.1*r2); all_+=near_; if (std::fabs(t-p.z)<.8) gz+=near_/1.6; if (t>p.z+1.1) above+=near_; if (near_>most) next=most, most=near_, base=-deep(i+a,j+b); else next=std::max(next,near_); }
        double m=std::min((.60-F)/std::max(std::sqrt(gx*gx+gy*gy)*4.2/(C*C)+gz,.16/C),1.5); if (F<.02) m=std::max(m,.8*std::min(p.z-l+1,2.)); const double lvl=(p.z-base)/q.storey; o.storey=lvl; o.parts=most>1e-9 ? 1-next/most : 1;
        if (m<1.2) { m+=.22*rough(p.x,p.y,p.z); o.what=above<.8*all_ ? 3 : 1; if (o.what==1 && m<.6) { const double u=lvl-std::floor(lvl); const auto lane=[&](double s_) { const double w=s_/3.3+.41*std::floor(lvl), a=(w-std::floor(w)-.5)*3.3, h=(u-.5)*q.storey; return std::hypot(a/(.36*f.wide()+.3),h/(.3*f.heightM+.3))-1; }; const double ax=std::fabs(gx), ay=std::fabs(gy), hole=(ax>ay ? lane(p.y+half) : lane(p.x+half))+3*std::max(0.,1.35-std::max(ax,ay)/std::max(1e-9,std::min(ax,ay)))/.35; if (hole<0) { m+=std::min(.6,-hole*.9); o.what=2; } else if (hole<.35) m-=.12*(1-hole/.35); } } return m*.75; }
};
/// A square of the town as matter, round its own middle (x,y), z over the level of the sea: walls and floors of lime, gardens on the roofs, rooms left free. side: metres; size: of a cell.
inline ::genesis::world::mass::Mass tile(const Shape& s, double x, double y, double side, double size, std::uint32_t seed) {
    using namespace ::genesis::world::mass; Mass m; m.seed=seed; double lo=1e9, hi=-1e9; for (int j=0;j<s.q.n;++j) for (int i=0;i<s.q.n;++i) if (s.up(i,j) && std::fabs((i+.5)*s.C-s.half-x)<(side+s.C)/2 && std::fabs((j+.5)*s.C-s.half-y)<(side+s.C)/2) lo=std::min(lo,-s.deep(i,j)-1.5), hi=std::max(hi,s.up(i,j)*s.q.storey-s.deep(i,j)+1); if (hi<lo) return m; int n=int(std::ceil(side/size-1e-9)); while (n>4 && double(n)*n*((hi-lo)/(side/n)+1)>=Mass::kMost) --n; const double c=side/n;      /* a whole number of cells: squares meet without a gap or a lap */ const int k_=int((hi-lo)/c)+1; m.make(c,-n*c/2,-n*c/2,lo,n,n,k_); int solid=0; const double wall=std::max(.35,c), slab=std::max(.25,c)/s.q.storey;
    for (int k=0;k<k_;++k) for (int j=0;j<n;++j) for (int i=0;i<n;++i) { Shape::Near w; const double z=m.z(k), d=s.at({x+m.x(i),y+m.y(j),z},w); auto& e=m.cells[m.at(i,j,k)]; if (d>c/2) continue; const double u=w.storey-std::floor(w.storey); const bool roof=w.what==3 && d>-.3-c, hole=w.what==2, skin=d>-wall && !hole, floor_=u<slab && !(hole && d>-wall), parted=w.parts<.10 && (u>.62 || w.parts<0); if (roof || skin || floor_ || parted) { e={std::uint8_t(int(roof ? fabric::Kind::Living : fabric::Kind::Lime)+1),std::uint8_t(std::clamp(int((.5-d/c)*255),40,255)),std::uint16_t(1+std::max(0.,(z-lo)/.5))}; ++solid; } else e={kNothing,std::uint8_t(hole && d>-wall ? Air::Way : Air::Room),0}; } if (!solid) m.cells.clear(); return m;
}
} // namespace reefshape

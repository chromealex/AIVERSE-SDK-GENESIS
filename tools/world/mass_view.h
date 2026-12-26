#pragma once
// Pictures of any house that is matter in cells (src/Mass.h), by rays, in the colours a caller gives. For sheets, not for the scene.
#include "../../src/Mass.h"
#include "home_view.h"
#include <functional>
namespace view {
using ::genesis::world::mass::Mass;
/// colour, gloss 0..1 of a stuff (Kind) on the lower or the upper part of the house.
struct Skin { V colour; double gloss=0; };
/// grain: how light or dark a stuff is at a place, about 1; none: even.
struct MassScene {
    const Mass& m; std::function<Skin(int kind, bool upper)> skin; Mesh body; V soil{.36,.32,.2}, sky{.62,.71,.78}; bool sea=false; std::function<double(V,int)> grain; std::vector<float> f, b; V lo, hi; double top=0;
    /// Ground of the block that nothing stands on is not the house's.
    bool stands(int i, int j, int k) const { for (;k<m.nz && m.z(k)<0;++k) {} const auto& c=m.get(i,j,k); return c.stuff && c.fill; }
    MassScene(const Mass& q, std::function<Skin(int,bool)> s) : m(q), skin(std::move(s)) {
        f.assign(m.cells.size(),0); lo={1e9,1e9,0}; hi={-1e9,-1e9,0}; for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const auto& c=m.cells[m.at(i,j,k)]; if (!c.stuff || c.stuff==::genesis::world::mass::kWater || !c.fill || (m.z(k)<0 && !stands(i,j,k))) continue; f[m.at(i,j,k)]=std::max(.75f,c.fill/255.f); if (m.z(k)>0) { lo.x=std::min(lo.x,m.x(i)); lo.y=std::min(lo.y,m.y(j)); hi.x=std::max(hi.x,m.x(i)); hi.y=std::max(hi.y,m.y(j)); top=std::max(top,m.z(k)+.5*m.cell); } } hi.z=top;
        b=f; std::vector<float> t(f.size()); for (int axis=0;axis<3;++axis) for (int pass=0;pass<2;++pass) { for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const auto g=[&](int d) { return b[m.at(std::clamp(i+(axis==0)*d,0,m.nx-1),std::clamp(j+(axis==1)*d,0,m.ny-1),std::clamp(k+(axis==2)*d,0,m.nz-1))]; }; t[m.at(i,j,k)]=(g(-1)+2*g(0)+g(1))*.25f; } b.swap(t); } }
    double at(const std::vector<float>& g, V p) const { const double x=(p.x-m.x0)/m.cell-.5, y=(p.y-m.y0)/m.cell-.5, z=(p.z-m.z0)/m.cell-.5; const int i=int(std::floor(x)), j=int(std::floor(y)), k=int(std::floor(z)); if (i<-1 || j<-1 || k<-1 || i>=m.nx || j>=m.ny || k>=m.nz) return 0; const double u=x-i, v=y-j, w=z-k; double r=0; for (int q=0;q<8;++q) { const int a=i+(q&1), c=j+(q>>1&1), e=k+(q>>2&1); if (m.in(a,c,e)) r+=double(g[m.at(a,c,e)])*((q&1) ? u : 1-u)*((q>>1&1) ? v : 1-v)*((q>>2&1) ? w : 1-w); } return r; }
    // What is thin must not vanish: the field as it is, helped by the blurred one.
    bool in(V p) const { return .55*at(f,p)+.45*at(b,p)>.36; }
    bool cast(V o, V d, double& t, double far=1e9) const { double a=0, z=far; const double e=m.cell; const double L[3]{lo.x-e,lo.y-e,0}, H[3]{hi.x+e,hi.y+e,hi.z+e}, O[3]{o.x,o.y,o.z}, D[3]{d.x,d.y,d.z}; for (int k=0;k<3;++k) { const double q=std::fabs(D[k])<1e-12 ? 1e-12 : D[k]; double u=(L[k]-O[k])/q, v=(H[k]-O[k])/q; if (u>v) std::swap(u,v); a=std::max(a,u); z=std::min(z,v); } if (a>z) return false; double s=a+1e-3; for (;s<z;s+=.45*e) if (in(o+d*s)) { double x=s-.45*e, y=s; for (int k=0;k<6;++k) { const double c=(x+y)/2; (in(o+d*c) ? y : x)=c; } t=y; return true; } return false; }
    V shade(V o, V d, unsigned& sd) const {
        const V sun=nrm({-.55,-.75,.95}); double t=1e18, tb=1e18; V n{0,0,1}, nb, cb; bool house=cast(o,d,t); if (!body.t.empty()) tb=body.hit(o,d,nb,cb); const double tg=d.z<-1e-6 ? -o.z/d.z : 1e18; V p, col; double gloss=0; const double e=m.cell;
        if (tb<t && tb<tg) { p=o+d*tb; n=nb; col=cb; } else if (house && t<tg+.02) { p=o+d*t; n=nrm({at(b,{p.x-e,p.y,p.z})-at(b,{p.x+e,p.y,p.z}),at(b,{p.x,p.y-e,p.z})-at(b,{p.x,p.y+e,p.z}),at(b,{p.x,p.y,p.z-e})-at(b,{p.x,p.y,p.z+e})+1e-9}); if (dot(n,d)>0) n=nrm(n+d*(-1.05*dot(n,d))); int kind=-1; double best=1e9; const int i=int((p.x-m.x0)/e), j=int((p.y-m.y0)/e), k=int((p.z-m.z0)/e); for (int q=0;q<27;++q) { const int a=i+q%3-1, c=j+q/3%3-1, g=k+q/9-1; const auto w=m.get(a,c,g); if (!w.stuff || w.stuff==::genesis::world::mass::kWater) continue; const V z{m.x(a)-p.x,m.y(c)-p.y,m.z(g)-p.z}; if (const double r=dot(z,z);r<best) { best=r; kind=int(w.stuff)-1; } } const double w=3*e; const V wide=nrm({at(b,{p.x-w,p.y,p.z})-at(b,{p.x+w,p.y,p.z}),at(b,{p.x,p.y-w,p.z})-at(b,{p.x,p.y+w,p.z}),at(b,{p.x,p.y,p.z-w})-at(b,{p.x,p.y,p.z+w})+1e-9}); const auto s=skin(std::max(kind,0),wide.z>.4 || p.z>.8*top); col=s.colour; gloss=s.gloss; if (grain) col=col*grain(p,std::max(kind,0)); }
        else if (tg<1e17) { p=o+d*tg; if (std::hypot(p.x-(lo.x+hi.x)/2,p.y-(lo.y+hi.y)/2)>180) return sky; col=soil; } else return sky;
        p=p+n*(.6*e); double L=std::max(0.,dot(n,sun)); double q; V x, y; if (L>0) { const V s=nrm(sun+V{(rnd(sd)-.5)*.04,(rnd(sd)-.5)*.04,(rnd(sd)-.5)*.04}); if (cast(p,s,q,60) || (!body.t.empty() && body.hit(p,s,x,y)<1e17)) L=0; } const V a=nrm(std::fabs(n.z)<.9 ? cross(n,{0,0,1}) : cross(n,{1,0,0})), c=cross(n,a); const double u=rnd(sd), w=rnd(sd)*6.2831853; const V g=a*(std::sqrt(u)*std::cos(w))+c*(std::sqrt(u)*std::sin(w))+n*std::sqrt(1-u); V E=cast(p,g,q,8) ? V{.2,.17,.13} : g.z<0 ? soil*.6 : sky*.95; E=E+V{1.75,1.6,1.35}*(sea ? L*.55 : L); V r{col.x*E.x,col.y*E.y,col.z*E.z};
        if (gloss>.1) { const V m_=d+n*(-2*dot(d,n)); const double fres=.05+.95*std::pow(1-std::max(0.,-dot(n,d)),5.), hot=std::pow(std::max(0.,dot(m_,sun)),60.)*(L>0 ? 2.5 : 0); r=r+((m_.z>0 ? sky : soil*.5)*(fres*gloss*1.2))+V{1,.95,.85}*(hot*gloss*gloss); } if (sea) r=r*.8+V{.02,.07,.09}; return r; }
};
/// One thread; whoever wants more draws several houses at once. wide: metres across the picture.
inline std::vector<unsigned char> draw(const MassScene& s, int W, int H, double az, double el, double wide, int N) {
    az*=M_PI/180; el*=M_PI/180; const V mid{(s.lo.x+s.hi.x)/2,(s.lo.y+s.hi.y)/2,s.top*.45}, d=nrm({-std::cos(az)*std::cos(el),-std::sin(az)*std::cos(el),-std::sin(el)}); const double fov=.32, D=wide/2/std::tan(fov/2); const V eye=mid+d*-D, r=nrm(cross(d,{0,0,1})), u=cross(r,d); std::vector<unsigned char> o(std::size_t(W*H*3));
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) { unsigned sd=unsigned(y*W+x)*2654435761u|1; for (int k=0;k<4;++k) rnd(sd); V c{0,0,0}; for (int k=0;k<N;++k) { const double a=(x+rnd(sd)-W/2.)/W*2*std::tan(fov/2), e=-(y+rnd(sd)-H/2.)/W*2*std::tan(fov/2); c=c+s.shade(eye,nrm(d+r*a+u*e),sd); } const double g[3]{c.x/N,c.y/N,c.z/N}; for (int k=0;k<3;++k) { double t=g[k]*1.15; t=t*(1+t*.12)/(1+t*.55); o[std::size_t((y*W+x)*3+k)]=(unsigned char)std::min(255.,255*std::pow(std::max(t,0.),1/2.2)); } } return o;
}
} // namespace view

#pragma once
// A thing that flies as src/Craft.h found it, for a sky full of them: every part stands where it was found and is as large, but tubes have few sides and small parts are left out (all of them: CraftForm.h). docs/flyer.md
//
//   flown(m, p, X, form, livery, fine, going)      p: the ground below its middle, X: its way; going: in the air; borne by a wing, the rounds that do not pull stand still along the way
#include "HamletKit.h"
#include "../../src/Craft.h"
#include <algorithm>
#include <cmath>

namespace genesis::world::hamlet {
struct Livery { Colour hull, glass, bones; int stuff=int(kPaint); };
inline void flown(Mesh& m, V p, V X, const aiverse::genesis::craft::Form& f, const Livery& c, bool fine, bool going, bool clear=false) {
    if (!f.known) return; X=unit(X); const V Z{0,0,1}, Y=cross(Z,X); const Stuff s=Stuff(c.stuff); const auto& h=f.hull; const double L=h.longM, W=h.wideM/2, H=h.highM/2, mid=h.floorM+H; const auto to=[&](double x, double y, double z) { return p+X*x+Y*y+Z*z; };
    // The hull: round its nose, closing slowly behind, as bent as it was found.
    const auto size=[&](double q) { if (q<h.noseM) return std::sqrt(std::max(1-std::pow(1-q/h.noseM,2),1e-5)); const double b=q-(L-h.tailM); return b>0 ? 1-.95*std::pow(b/h.tailM,1.9) : 1.; }; const int along=fine ? 10 : 3, round=fine ? 12 : 5;
    const auto at=[&](double q, double a) { const double k=size(q), co=std::cos(a), si=std::sin(a), e=2/h.bend; return to(L/2-q,W*k*std::copysign(std::pow(std::fabs(co),e),co),mid+H*k*std::copysign(std::pow(std::fabs(si),e),si)); }; const auto line=[&](int i) { const double u=double(i)/along; return u<.4 ? h.noseM*std::pow(u/.4,1.7)+.004 : h.noseM+(L-h.noseM)*(u-.4)/.6; };
    const auto n=[&](double q, double a) { const double k=size(q), co=std::cos(a), si=std::sin(a); return unit(X*(q<h.noseM ? 1-q/h.noseM : q>L-h.tailM ? -W*2/h.tailM : 0.)+Y*(co*H/std::max(W,H)*std::max(k,.1))+Z*(si*W/std::max(W,H)*std::max(k,.1))); };
    const auto base=std::uint32_t(m.points.size()); for (int i=0;i<=along;++i) for (int j=0;j<=round;++j) { const double q=line(i), a=2*planet::kPi*j/round; m.point(at(q,a),n(q,a),clear && std::sin(a)>-.75 ? c.glass : c.hull,as(s),0,0); } for (int i=0;i<along;++i) for (int j=0;j<round;++j) { const auto a=base+std::uint32_t(i*(round+1)+j), w=std::uint32_t(round+1); m.face(a,a+w,a+w+1,a+1); }
    // A beam from a to b, half as high as thick, broad times as broad.
    const auto beam=[&](V a, V b, double ta, double tb, double broad, Colour k) { const V d=b-a; if (dot(d,d)<1e-6) return; const V u=unit(d), side=unit(std::fabs(dot(u,Z))<.98 ? cross(Z,u) : Y), up=cross(u,side); if (!fine) { const V wa=side*std::max(ta*broad,.06), wb=side*std::max(tb*broad,.06);      // from afar a thinner one would flicker
            m.quad(a+wa,a-wa,b-wb,b+wb,k,s); m.quad(b+wb,b-wb,a-wa,a+wa,k,s); return; }
        const int n_=5; const auto g=std::uint32_t(m.points.size()); for (int e=0;e<2;++e) for (int i=0;i<=n_;++i) { const double w=2*planet::kPi*i/n_, t=e ? tb : ta; m.point((e ? b : a)+side*(t*broad*std::cos(w))+up*(t*std::sin(w)),unit(side*std::cos(w)+up*(broad*std::sin(w))),k,as(s),0,0); } for (int i=0;i<n_;++i) { const auto q=g+std::uint32_t(i); m.face(q,q+1,q+std::uint32_t(n_)+2,q+std::uint32_t(n_)+1); } };
    // Seen from both sides: a wing, a blade, a fin. a, b: a quarter behind its nose; wide: its chord there.
    const auto foil=[&](V a, V b, V fore, double ca, double cb, double thick, Colour k) { const V up=unit(cross(fore,b-a))*(thick/2); const V q[4]{a+fore*(.27*ca),a-fore*(.73*ca),b-fore*(.73*cb),b+fore*(.27*cb)}; const V o=dot(up,cross(q[1]-q[0],q[2]-q[0]))<0 ? up*-1. : up; m.quad(q[0]+o,q[1]+o,q[2]+o,q[3]+o,k,s); m.quad(q[3]-o,q[2]-o,q[1]-o,q[0]-o,k,s); };
    for (const auto& b:f.arms) beam(to(b.a[0],b.a[1],b.a[2]),to(b.b[0],b.b[1],b.b[2]),b.thickA,std::max(b.thickB,b.thickA*.3),b.broad,c.bones);
    const bool wing=f.spanM>0; int pulls=f.turned; std::size_t i=0; for (const auto& o:f.hubs) { const V hub=to(o[0],o[1],o[2]); const double R=f.blade.longM, body=.045*R+.03; if (fine) m.turned(hub-Z*(body*.7),Z,{{body,0},{body,body*.9},{body*.35,body*1.5}},6,c.bones,s); const bool still=going && wing && int(i)>=pulls;      // the foremost lean and pull
        const bool bar=!fine && f.blade.count==2; for (int k=0;k<(bar ? 1 : f.blade.count);++k) { const double a=still ? 2*planet::kPi*k/f.blade.count : 2*planet::kPi*k/f.blade.count+1.1*double(i)+.4; const V d=X*std::cos(a)+Y*std::sin(a), fore=X*-std::sin(a)+Y*std::cos(a); if (bar) { const V w=fore*std::max((f.blade.rootM+f.blade.tipM)/4,.05); m.quad(hub+d*R+w,hub-d*R+w,hub-d*R-w,hub+d*R-w,c.bones,s); m.quad(hub+d*R-w,hub-d*R-w,hub-d*R+w,hub+d*R+w,c.bones,s); continue; } foil(hub+Z*(body*.7)+d*(R*.05),hub+Z*(body*.7)+d*R,fore,f.blade.rootM,f.blade.tipM,f.blade.thick*f.blade.rootM*.7,c.bones); } ++i; }
    if (wing) for (int g:{-1,1}) foil(to(f.wingX,0,h.floorM+.12*H),to(f.wingX-.1*f.rootM,g*f.spanM/2,h.floorM+.12*H+.03*f.spanM),X,f.rootM,f.tipM,f.wingThick*f.rootM*.7,c.hull);
    if (f.fin.longM>0) { const auto& b=f.boom; beam(to(b.a[0],0,b.a[2]),to(b.b[0],0,b.b[2]),b.thickA,b.thickB,1,c.bones); for (int g:{-1,1}) foil(to(f.fin.atX,0,b.b[2]),to(f.fin.atX-.15*f.fin.rootM,g*f.fin.longM*std::cos(f.fin.lean),b.b[2]+f.fin.longM*std::sin(f.fin.lean)),X,f.fin.rootM,f.fin.tipM,f.fin.rootM*.07,c.hull); }
    if (fine || !going) for (const auto& b:f.legs) beam(to(b.a[0],b.a[1],b.a[2]),to(b.b[0],b.b[1],b.b[2]),b.thickA,b.thickB,1,c.bones);
}
} // namespace genesis::world::hamlet

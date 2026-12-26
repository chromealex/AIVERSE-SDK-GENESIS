#pragma once
// What stands in the street (src/Street.h) as poles, sheets and a skin, written like a house (src/Raised.h). The middle of a group is 0,0, the ground is 0.
#include "Street.h"
#include "YardCast.h"

namespace aiverse::genesis::street {
namespace gm=::genesis::world::mass;
// GIVEN(street-look): how a rim, a beam and a table are put together; sizes come from the reckoning. What lies in piles, and roofs, look as in YardCast.h.
inline gm::Raised raised(const Group& g, const People& p, std::uint64_t seed) {
    yard::Yard y; for (const auto& q:g.all) { yard::Item i; i.frame=q.frame; i.skin=q.skin; i.l=q.l; i.w=q.w; i.h=q.h; i.thick=q.thick; i.x=q.x; i.y=q.y; i.yaw=q.yaw; i.placed=true; switch (q.look) { case Look::Roof: i.what=yard::What::Roof; i.up=q.up; i.many=q.many; break; case Look::Logs: i.what=yard::What::Fuel; i.frame=Kind::Timber; break; case Look::Mound: if (q.up>0) continue; i.what=yard::What::Ash; break; default: continue; } y.all.push_back(i); }
    auto o=yard::raised(y,p,seed); const auto stuff=[](Kind k) { return std::uint8_t(int(k)+1); };
    const auto sheet=[&](std::vector<gm::Point> rim, gm::Point out, gm::Point up, double thick, Kind k) { gm::Leaf l; l.rim=std::move(rim); l.out=out; l.up=up; l.thick=float(thick); l.stuff=stuff(k); o.leaves.push_back(std::move(l)); };
    const auto turned=[&](double x, double y_, double z, double r, double high, const std::vector<std::array<double,2>>& line, Kind k, int n) { auto& c=o.skin; const auto at=[&](double q, double h, double a) { c.p.push_back({float(x+q*r*dmath::cos(a)),float(y_+q*r*dmath::sin(a)),float(z+h*high)}); c.in.push_back(0); return std::uint32_t(c.p.size()-1); };
        std::vector<std::uint32_t> was; for (std::size_t i=0;i<line.size();++i) { std::vector<std::uint32_t> now; if (line[i][0]<=1e-6) now.push_back(at(0,line[i][1],0)); else for (int j=0;j<n;++j) now.push_back(at(line[i][0],line[i][1],2*kPi*j/n)); if (i) for (int j=0;j<n;++j) { const auto A=was[was.size()>1 ? std::size_t(j) : 0], B=was[was.size()>1 ? std::size_t((j+1)%n) : 0], C=now[now.size()>1 ? std::size_t((j+1)%n) : 0], D=now[now.size()>1 ? std::size_t(j) : 0]; if (A!=B) c.face.push_back({{A,B,C},stuff(k)}); if (C!=D) c.face.push_back({{A,C,D},stuff(k)}); } was=std::move(now); } };
    for (const auto& q:g.all) { const double c=dmath::cos(q.yaw), s=dmath::sin(q.yaw), L=q.l*.5, W=q.w*.5; const auto P=[&](double u, double v, double z) { return gm::Point{float(q.x+u*c-v*s),float(q.y+u*s+v*c),float(z)}; }; const gm::Point along{float(c),float(s),0}, over{0,0,1}; const auto pole=[&](gm::Point a, gm::Point b, double r) { o.poles.push_back({a,b,float(r),0,stuff(q.frame),0}); }; const auto slab=[&](double z, double thick) { sheet({P(-L,-W,z),P(L,-W,z),P(L,W,z),P(-L,W,z)},over,along,thick,q.skin); };
        switch (q.look) {
            case Look::Ring: { const double in=1-2*q.thick/q.l; turned(q.x,q.y,-.1,L,q.h+.1,{{0,0},{1,0},{1,.97},{.97,1},{in+.03,1},{in,.97},{in,.14},{0,.14}},q.skin,14); break; }
            case Look::Bar: { for (int i:{-1,1}) pole(P(i*L,0,-.4),P(i*L,0,q.h),q.up); pole(P(-L-.12,0,q.h*.96),P(L+.12,0,q.h*.96),q.thick*.6); if (q.many==2) { const double r=std::min(.3,.35*p.limbs.armM+.05); pole(P(L+.12,0,q.h*.96),P(L+.12,r,q.h*.96),.02); pole(P(L+.12,r,q.h*.96),P(L+.34,r,q.h*.96),.02); } pole(P(0,0,.15),P(0,0,q.h*.96),.012); break; }
            case Look::Table: if (q.many>0) { slab(q.h-q.thick,q.thick); const double r=std::max(.018,.05*q.h); for (int i:{-1,1}) for (int j:{-1,1}) pole(P(i*(L-r-.02),j*(W-r-.02),-.03),P(i*(L-r-.02),j*(W-r-.02),q.h-q.thick),r); } else slab(0,q.h); break;
            case Look::Blaze: for (int i=0;i<q.many;++i) { const double a=2*kPi*i/q.many+.3, r=L; pole(P(r*dmath::cos(a),r*dmath::sin(a),.02),P(-.15*r*dmath::cos(a),-.15*r*dmath::sin(a),q.h),q.thick*.5); } break;
            case Look::Pot: turned(q.x,q.y,q.up,L,q.h,q.skin==Kind::Woven ? std::vector<std::array<double,2>>{{0,0},{.7,0},{1,1},{.88,1},{0,.8}} : std::vector<std::array<double,2>>{{0,0},{.6,0},{1,.45},{.75,1},{.6,1},{0,.8}},q.skin,7); break;
            case Look::Grave: { auto& k=o.skin; const auto from=std::uint32_t(k.p.size()); for (const auto& v:{gm::Point{0,0,0},P(-.7*L,-W,-.1),P(.7*L,-W,-.1),P(L,-.4*W,-.1),P(L,.6*W,-.1),P(.5*L,W,-.1),P(-.5*L,W,-.1),P(-L,.6*W,-.1),P(-L,-.4*W,-.1),P(0,-.5*W,q.h),P(0,.55*W,q.h*.9)}) { k.p.push_back(v); k.in.push_back(0); } k.p[from]=P(0,0,-.1); const auto f=[&](std::uint32_t a, std::uint32_t b, std::uint32_t d) { k.face.push_back({{from+a,from+b,from+d},stuff(q.skin)}); }; for (std::uint32_t j=1;j<9;++j) f(0,j%8+1,j); f(1,2,9); f(2,3,9); f(3,4,9); f(9,4,10); f(4,5,10); f(5,6,10); f(6,7,10); f(7,9,10); f(7,8,9); f(8,1,9); break; }
            case Look::Wall: { slab(-.5,q.h+.5); if (q.many>0) { const double one=(q.h-.12)/q.many; for (int k=1;k<=q.many;++k) sheet({P(-L,-W-.06,k*one),P(L,-W-.06,k*one),P(L,W+.06,k*one),P(-L,W+.06,k*one)},over,along,.07,q.skin); for (double u=-L;u<=L+.01;u+=std::max(2*L/4,.8)) for (int j:{-1,1}) sheet({P(u-.05,j*W-.05,-.2),P(u+.05,j*W-.05,-.2),P(u+.05,j*W+.05,-.2),P(u-.05,j*W+.05,-.2)},over,along,q.h+.2,q.skin); } break; }
            case Look::Mound: if (q.up>0) turned(q.x,q.y,q.up,L,q.h,{{0,0},{1,0},{.75,.55},{.35,.9},{0,1}},q.skin,7); break;
            default: break; } }
    return o;
}
} // namespace aiverse::genesis::street

#pragma once
// What the city from horizon to horizon is put together with (docs/earthlike.md): its colours, walls and roofs, the bottom of its streets, and the craft that fly over them in lanes.
// The buildings themselves are grown, not drawn: AbodeTall.h. So are the craft: what they ride, how it is built and how many fly how high comes from src/Ride.h (AbodeRideGrown.h, docs/ride.md). Metres, z over the ground; no renderer.
//
//   lane(c, own, plain)                craft on their way, height over height
//   rested(m, p, turn, own, c, fine)   one of them at rest
//   lanes(far, seed, put)              where they fly, `put` gets every Stand
#include "AbodeRideGrown.h"
#include "AbodeWorks.h"
#include "RideForm.h"
#include <functional>

namespace genesis::world::abode {

inline constexpr double kPiece=520;                        // metres of a piece of the city
inline constexpr int kCoarse=4;                            // so many of them, across, one coarse piece stands for
inline constexpr double kPlainFrom=850, kCoarseFrom=3300; // metres
/// Stuffs of AbodesLook.inc that are only here: a wall of storeys, a roof, a sign, the bottom of a street, a craft that flies along x.
inline constexpr Stuff kStack=Stuff(101), kTop=Stuff(102), kSign=Stuff(103), kDeep=Stuff(104), kFlyer=Stuff(105), kPad=Stuff(106), kLawn=Stuff(107), kBand=Stuff(108);      // clear of the stuffs of the planet, which go up to kStuffs
static_assert(int(kStack)>=int(kStuffs) && int(kLawn)<128,"a number means one stuff to the shaders");

/// The edge of a piece goes down as a wall, so where the land falls away the city stands in terraces.
inline void terrace(hamlet::Mesh& m, double e, double down, hamlet::Colour k);
struct Tint { Rgb stone, dark, warm, paint, second; Front face; };
/// What a wall of a house of that age and use wears (src/Facade.h); without a face, `other`.
inline Rgb coat(const Tint& t, double young, int use, double dice, Rgb other) { return coated(t.face,young,use,dice,other); }
inline Tint tint(const Land& l, const Style& s, const Front& face={}) { const Rgb rock=mix(l.rock,{.36,.33,.29},.55), sand=mix(l.soil,{.42,.34,.25},.6); return {mix(mix(rock,sand,.5),{.80,.775,.72},.80),mix(rock,{.12,.13,.15},.55),mix(sand,{.74,.58,.42},.7),s.paint,s.second,face}; }

/// Walls straight up with uv in metres, and a lid.
inline void slab(Mesh& m, V c, double hx, double hy, double z0, double z1, Colour wall, Colour top, double shade0=.35, double shade1=1, double turn=0) {
    const V X{std::cos(turn),std::sin(turn),0}, Y{-std::sin(turn),std::cos(turn),0}; const auto P=[&](double x, double y, double z) { return c+X*x+Y*y+V{0,0,z}; }; const double s[4][2]{{hx,-hy},{hx,hy},{-hx,hy},{-hx,-hy}}; double u=c.x*.37+c.y*.61;
    for (int i=0;i<4;++i) { const auto &a=s[i], &b=s[(i+1)%4]; const V n=i==0 ? X : i==1 ? Y : i==2 ? X*-1. : Y*-1.; const double w=std::hypot(b[0]-a[0],b[1]-a[1]); m.lit(shade0,0,0,.3); const auto p=m.point(P(a[0],a[1],z0),n,wall,as(kStack),u,z0); m.point(P(b[0],b[1],z0),n,wall,as(kStack),u+w,z0); m.lit(shade1,0,0,.3); m.point(P(b[0],b[1],z1),n,wall,as(kStack),u+w,z1); m.point(P(a[0],a[1],z1),n,wall,as(kStack),u,z1); m.face(p,p+1,p+2,p+3); u+=w; }
    m.lit(shade1,0,0,.3); const auto p=m.point(P(-hx,-hy,z1),{0,0,1},top,as(kTop),c.x-hx,c.y-hy); m.point(P(hx,-hy,z1),{0,0,1},top,as(kTop),c.x+hx,c.y-hy); m.point(P(hx,hy,z1),{0,0,1},top,as(kTop),c.x+hx,c.y+hy); m.point(P(-hx,hy,z1),{0,0,1},top,as(kTop),c.x-hx,c.y+hy); m.face(p,p+1,p+2,p+3);
}
// Depth is not even over the screen (Frame.h, place()), so what is wide has to be laid in small parts, or it covers what stands on it.
inline void terrace(Mesh& m, double e, double down, Colour k) { const double s[4][2]{{e,-e},{e,e},{-e,e},{-e,-e}}; const int n=e>600 ? 10 : 4; for (int i=0;i<4;++i) { const auto &a=s[i], &b=s[(i+1)%4]; const V out=i==0 ? V{1,0,0} : i==1 ? V{0,1,0} : i==2 ? V{-1,0,0} : V{0,-1,0}; m.lit(.5,0,0,.3); for (int j=0;j<=n;++j) { const double t=double(j)/n, x=a[0]+(b[0]-a[0])*t, y=a[1]+(b[1]-a[1])*t; const auto p=m.point({x,y,-down},out,k,as(kStack),2*e*t,-down); m.point({x,y,0},out,k,as(kStack),2*e*t,0); if (j) m.face(p-2,p,p+1,p-1); } } }
inline void deep(Mesh& m, double e, double z, int n) { for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) { const double x=e*(2.*i/n-1), y=e*(2.*j/n-1); const auto p=m.point({x,y,z},{0,0,1},{.05,.05,.052,.3},as(kDeep),x,y); if (i && j) { const auto w=std::uint32_t(n+1); m.face(p-w-1,p-w,p,p-1); } } }
/// How much sky a wall sees at a height: streets are deep.
inline double sky(double z) { return .10+.90*std::clamp((z-6)/62,0.,1.); }
/// Any closed line drawn up through levels: size x, size y against the base, height; uv in metres.
struct Rung { double k, z, turn=0; };
template<class R> inline void rise(Mesh& m, V at, const R& line, int sides, const std::vector<Rung>& levels, Colour k, Stuff s=kStack, bool lid=true, bool flat=false) {
    std::vector<Rung> l; for (std::size_t j=0;j<levels.size();++j) { if (j && sides>14) { const auto a=levels[j-1], b=levels[j]; const int n=int(std::ceil((b.z-a.z)/90)); for (int i=1;i<n;++i) { const double t=double(i)/n; l.push_back({a.k+(b.k-a.k)*t,a.z+(b.z-a.z)*t,a.turn+(b.turn-a.turn)*t}); } } l.push_back(levels[j]); }
    double round=0; std::array<double,2> last=line(0); for (int i=1;i<=sides;++i) { const auto e=line(double(i)/sides); round+=std::hypot(e[0]-last[0],e[1]-last[1]); last=e; }
    const auto P=[&](int i, const Rung& r) { const auto e=line(double(i%sides)/sides); const double c=std::cos(r.turn), q=std::sin(r.turn); return at+V{(e[0]*c-e[1]*q)*r.k,(e[0]*q+e[1]*c)*r.k,r.z}; };
    for (std::size_t j=0;j+1<l.size();++j) for (int i=0;i<sides;++i) { const V a=P(i,l[j]), b=P(i+1,l[j]), c=P(i+1,l[j+1]), d=P(i,l[j+1]); V n=cross(b-a,d-a); if (dot(n,n)<1e-9) n=cross(c-b,d-b); if (dot(n,n)<1e-9) continue; n=unit(n); const auto soft=[&](V p, double z) { if (flat) return n; V o=p-V{at.x,at.y,p.z}; if (dot(o,o)<1e-6) return n; o=unit(o); return unit(V{o.x,o.y,0}*std::sqrt(std::max(1-n.z*n.z,0.))+V{0,0,n.z}+n*.25*(z>=0 ? 1 : 1)); };
        const double u0=round*i/sides, u1=round*(i+1)/sides; m.lit(std::min(1.,sky(at.z+l[j].z)+.05),0,0,.3); const auto p=m.point(a,soft(a,0),k,as(s),u0,l[j].z); m.point(b,soft(b,0),k,as(s),u1,l[j].z); m.lit(std::min(1.,sky(at.z+l[j+1].z)+.05),0,0,.3); m.point(c,soft(c,1),k,as(s),u1,l[j+1].z); m.point(d,soft(d,1),k,as(s),u0,l[j+1].z); m.face(p,p+1,p+2,p+3); }
    if (lid) { const auto& r=l.back(); m.lit(1,0,0,.3); const auto c=m.point(at+V{0,0,r.z},{0,0,1},k,as(kTop),at.x,at.y); for (int i=0;i<=sides;++i) { const V p=P(i,r); m.point(p,{0,0,1},k,as(kTop),p.x,p.y); if (i) m.index.insert(m.index.end(),{c,c+std::uint32_t(i),c+std::uint32_t(i)+1}); } }
}
inline auto ellipse(double a, double b) { return [=](double t) { return std::array<double,2>{a*std::cos(2*kPi*t),b*std::sin(2*kPi*t)}; }; }

/// GIVEN(ride-hour): as many craft are made as fly in a good hour of the day, six tenths of what flies in the thickest one. How many of them are in the air at an hour: Township::goes, by what the people have to do (docs/trips.md).
inline constexpr double kNow=.6;
inline constexpr int kBusy=3;      // how full a lane is: a third, as much as the middling one, twice as much
/// Steps of pace the shader knows, so that every craft comes round to where it was after an hour, when its clock does.
inline double steps(double mps) { return std::max(1.,std::round(mps*3600/(kPiece*2))); }
inline constexpr double kSway=14;      // metres a lane is wide: the towers of plots3() in AbodeTall.h come as near as 12.4 m to its middle, and a craft is up to nine metres across
/// The colours of a craft: whoever owns it chose them.
inline hamlet::Livery livery(const Tint& c, double a, double b, Stuff s) { return {tone(a<.5 ? mix(c.stone,{.9,.9,.88},.4) : a<.78 ? times(c.dark,.9) : mix(c.stone,a<.9 ? c.paint : c.second,.45),.55+.3*b),tone(times(c.dark,.22),.95),tone(times(c.dark,.7),.4),int(s)}; }
/// The craft one that lives here has, at rest on p; own: which of them all.
inline void rested(Mesh& m, V p, double turn, unsigned own, const Tint& c, bool fine) { const auto& all=grown::craft(); if (all.empty()) return; double q=chance(own,71); std::size_t i=0; while (i+1<all.size() && (q-=all[i].share)>0) ++i; hamlet::ridden(m,p,{std::cos(turn),std::sin(turn),0},all[i].r,livery(c,chance(own,72),chance(own,73),kPaint),fine,false); }
/// A stretch of a way between the towers, two pieces long, with all its heights: how many fly there, how far apart, how high and how fast is what src/Ride.h found. One height goes one way, the next one
/// the other; those of the ways that cross lie between. The shader moves them along x: uv.x is where along the lane one belongs, uv.y four times its pace in steps, below zero
/// for the way back, and on the hull how far ahead of its middle a point is, for the lamp on its nose and the one on its tail. plain: for a phone, no closer look.
inline Form lane(const Tint& c, unsigned own, bool plain=false) {
    Form f; const double L=kPiece*2, km=L/1000, ways=2*1000/kPiece; const int full=int(own)%kBusy, heights=std::max(1,int(std::ceil(grown::kLow[1]/2))); const double each=grown::kLow[0]*kNow/ways*km*(full==0 ? .33 : full==1 ? 1 : 2)/heights; const auto& all=grown::craft();
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; m.lit(1,0,0,.3); for (int h=0;h<heights && !all.empty();++h) { const auto q=[&](unsigned k) { return chance(own*733ull+unsigned(h)*19+5,k); }; const int n=int(each+q(1)); for (int i=0;i<n;++i) { const auto w=[&](unsigned k) { return chance(own*4099ull+unsigned(h*64+i)*31,k); };
                // A height has one pace, or the quicker would run into the slower.
                double luck=q(2); std::size_t kind=0; while (kind+1<all.size() && (luck-=all[kind].share)>0) ++kind; const auto& r=all[kind].r; const double way=h&1 ? -1 : 1, x=L*((i+.15+.7*w(1))/n-.5), y=kSway*(w(2)-.5), z=grown::kLow[2]*2*h+4*(w(3)-.5); const auto from=m.points.size(); hamlet::ridden(m,{x,y,z},{way,0,0},r,livery(c,w(4),w(5),kFlyer),!far && !plain,true); for (std::size_t j=from;j<m.points.size();++j) { auto& k=m.points[j]; const double ahead=(k.x-x)*way/(r.longM/2), hull=std::fabs(ahead)<1.01 && std::fabs(k.y-y)<r.wideM*.45 && k.z-z<hamlet::clearance(r)+r.highM*.8 ? ahead*.99 : 0; k.u=float(x); k.v=float(way*steps(r.mps)*4+hull); } } }
        m.settle(); } f.high=20; f.until=260; f.roots=false; f.least=2; return f;
}

/// kind: 0 a piece, 1 a coarse one, 5 a lane. ax, ay: the middle of the coarse piece it belongs to.
struct Stand { int kind; unsigned own; double x, y, turn, scale, high, ax, ay, wide=1; };
/// Craft fly over the edges of the pieces, where no tower stands; every form is two pieces long. Where nobody would fly (src/Ride.h) there are none.
inline void lanes(double far, unsigned seed, const std::function<void(const Stand&)>& put) {
    if (grown::kLow[0]*kNow<1) return; const double wide=kPiece*kCoarse; const int n=int(far/wide)+1; for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) { const double ax=i*wide, ay=j*wide; if (std::hypot(ax,ay)>far+wide*.5) continue;
        for (int b=0;b<kCoarse;++b) for (int a=0;a<kCoarse;++a) { const int I=i*kCoarse+a, J=j*kCoarse+b; const double x=ax+(a-(kCoarse-1)*.5)*kPiece, y=ay+(b-(kCoarse-1)*.5)*kPiece;
            for (int e=0;e<2;++e) { const int line=e ? I : J, at=e ? J : I; const auto w=[&](unsigned k) { return chance(std::uint64_t(unsigned(line+9000))*4099+unsigned(e),seed*17u+k); }; if (at&1 || std::hypot(x,y)>far) continue; const int full=w(1)<.4 ? 0 : w(1)<.75 ? 1 : 2; put({5,unsigned(full),e ? x-kPiece/2 : x+kPiece/2,e ? y+kPiece/2 : y-kPiece/2,kPi/2*e+(w(3)<.5 ? kPi : 0),1,grown::kLow[3]+grown::kLow[2]*(e+.5),ax,ay}); } } }
}
} // namespace genesis::world::abode

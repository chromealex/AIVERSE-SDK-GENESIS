#pragma once
// The forms of our town in the bowl of Arrakis (docs/film-planets.md), counted from numbers and drawn by Settlement.h: houses shaped by the wind like barchans, thick walls bent
// round a yard in their lee, sand lying up their backs, one terrace over another; a stronghold of three such shells one behind the other. The shapes, the plan and the names are our own.
#include "HamletKit.h"
#include "../planet/Basin.h"

namespace genesis::world::shelltown {
using namespace hamlet;
inline constexpr Colour kWall{.56,.415,.27,.1}, kLight{.64,.50,.345,.1}, kRed{.47,.295,.18,.1}, kDeep{.05,.038,.028,.1}, kTimber{.17,.105,.06,.15}, kGrate{.13,.105,.085,.35}, kSand{.41,.268,.147,.1};
inline constexpr Colour kCloths[]{{.42,.17,.07,.1},{.075,.12,.19,.1},{.50,.36,.20,.1},{.23,.09,.075,.1},{.20,.22,.13,.1}};

/// The plan of a wall round a crescent, and how it rises. Metres. Its yard looks along +y, its back to the wind along -y, its horns lie forward.
struct Hull { double half=8, horn=5, deep=8, tip=3, high=4.6, sag=0, batter=.07, skew=0, curve=.7; int lobes=0; double swell=0; };      // lobes, swell: flutes that run out like a fan from the middle of its foot, and how far they stand out
inline V facing(const Hull& h, double u) { return unit(V{-2*h.horn*u,h.half,0}); }
inline V yard(const Hull& h, double u) { return {u*h.half,h.horn*u*u,0}; }
inline double depth(const Hull& h, double u) { return h.tip+(h.deep-h.tip)*std::pow(std::max(1-u*u,0.),h.curve); }
inline V back(const Hull& h, double u) { return yard(h,u)-facing(h,u)*depth(h,u); }
/// The upper edge: level for a house, sagging from its crest to the horns for a shell.
inline double top(const Hull& h, double u) { const double w=std::clamp(u-h.skew*(1-u*u),-1.,1.); return h.high-h.sag*(1-std::pow(std::max(1-w*w,0.),.62)); }

/// How far the wall of a fluted shell stands out `s` metres from the middle of its line and z up: rounded lobes with sharp grooves between them, and rings of growth across them.
inline double fluted(const Hull& h, double s, double z) {
    if (!h.lobes) return 0; const double up=std::max(z,0.)+h.high*.10, r=std::hypot(s*.80,up), a=std::atan2(up,s*.80)/planet::kPi*h.lobes, ring=r/15.1, f=ring-std::floor(ring);
    return ease(h.high*.14,h.high*.62,r)*(h.swell*(std::pow(std::fabs(std::sin(a*planet::kPi)),.62)-.35)-h.swell*.16*(f<.68 ? f/.68 : ease(1,.68,f)))*ease(-3,6,z);
}
/// A line on the ground with the wall over it: `at` metres along it, which way is out there, and the share u of the crescent it stands at.
struct Line {
    struct Knot { V p, n; double u, s; }; std::vector<Knot> k;
    double length() const { return k.back().s; }
    Knot at(double s) const { s=std::clamp(s,0.,length()); std::size_t i=1; while (i+1<k.size() && k[i].s<s) ++i; const auto &a=k[i-1], &b=k[i]; const double t=(s-a.s)/std::max(b.s-a.s,1e-9); return {a.p+(b.p-a.p)*t,unit(a.n+(b.n-a.n)*t),a.u+(b.u-a.u)*t,s}; }
    double where(double u) const { double best=9, s=0; for (const auto& q:k) if (std::fabs(q.u-u)<best) { best=std::fabs(q.u-u); s=q.s; } return s; }
};
enum Side { kYard, kBack, kHorn, kOther };      // horn: the round end at +x; other: the one at -x
inline Line line(const Hull& h, Side side) {
    Line o; const auto add=[&](V p, V n, double u) { double s=0; if (!o.k.empty()) { const V d=p-o.k.back().p; s=o.k.back().s+std::sqrt(dot(d,d)); } o.k.push_back({p,n,u,s}); };
    if (side<=kBack) { const int n=std::max(24,int(h.half*5)); for (int i=0;i<=n;++i) { const double u=(-1+2.*i/n); if (side==kYard) add(yard(h,u),facing(h,u),u); else { const double e=1e-3; const V t=back(h,std::min(u+e,1.))-back(h,std::max(u-e,-1.)); V m=unit(V{t.y,-t.x,0}); const double w=std::clamp((std::fabs(u)-.93)/.07,0.,1.); add(back(h,u),unit(m*(1-w)+facing(h,u)*-w),u); } } return o; }
    const double u=side==kHorn ? 1 : -1; const V a=yard(h,u), f=facing(h,u), mid=a-f*(h.tip/2), out{f.y*u,-f.x*u,0}; for (int i=0;i<=8;++i) { const double t=planet::kPi*(i/8.-.5); add(mid+f*(std::sin(t)*h.tip/2)+out*(std::cos(t)*h.tip/2),unit(f*std::sin(t)+out*std::cos(t)),u); } return o;
}

enum Fill : std::uint8_t { kHole, kBars, kDoor, kPane, kLeaf };      // what is in an opening: nothing but dark, bars, a door of planks, a lit room, half a shutter
struct Cut { double s, foot, wide, high, deep=.7; Fill fill=kBars; bool arch=true; };
struct Made { bool fine=true; Colour k=kWall; double z0=-2.2, base=0, sky=1; unsigned seed=1; Stuff stuff=kPlaster; };      // base: height of its foot over the street; sky: how much of it is seen at the foot

/// Plaster by hands and weather: paler where sand scours it, darker in broad stains. Colours by point, for what is seen from afar.
inline Colour worn(Colour k, V p, unsigned seed) { const double a=noise({p.x/11,p.y/11,p.z/6},seed), b=noise({p.x/3.1,p.y/3.1,p.z/9},seed+5); return k*(1+.13*a+.08*b); }
inline double open(double z, const Made& w) { return w.sky*(.42+.58*ease(-.5,6.5,z+w.base)); }

/// A wall over a line, with its openings cut out to their arches, their reveals, what stands in them, and a brow of plaster over each that throws a shade.
inline void wall(Mesh& m, const Hull& h, const Line& l, std::vector<Cut> cuts, const Made& w, double grain=1.5) {
    const double half=l.length()/2; const bool wide=l.length()>40; const auto P=[&](double s, double z) { const auto q=l.at(s); return q.p-q.n*(h.batter*std::max(z,0.)-(wide ? fluted(h,s-half,z) : 0))+V{0,0,z}; }; const auto lid=[&](double s) { return top(h,l.at(s).u)-.16; };
    const auto stain=[&](double s, double z) { double k=0; if (w.stuff==kStone) for (const auto& c:cuts) if (std::fabs(s-c.s)<c.wide*.8 && z<c.foot+.01 && z>c.foot-11) k=std::max(k,(1-(c.foot-z)/11)*(1-std::fabs(s-c.s)/(c.wide*.8))); return 1-.42*k; };
    const auto put=[&](double s, double z) { const auto q=l.at(s); const V p=P(s,z); m.lit(open(z,w),0,.30+.35*ease(3,0,z),.65); V n=unit(q.n+V{0,0,h.batter}); if (h.lobes && wide) { const double e=.7; n=unit(cross(P(s+e,z)-P(s-e,z),P(s,z+e)-P(s,z-e))); if (dot(n,q.n)<0) n=n*-1.; } const double fold=h.lobes && wide ? .80+.20*ease(-.35,.25,fluted(h,s-half,z)/h.swell) : 1; return m.point(p,n,worn(w.k,p,w.seed)*(stain(s,z)*fold),as(w.stuff),s,z); };
    const auto arch=[](const Cut& c, double x) { const double r=c.wide/2, t=std::clamp(x/r,-1.,1.), rise=std::min(r*.95,c.high*.5); return c.foot+(c.arch ? c.high-rise+rise*std::sqrt(std::max(1-t*t,0.)) : c.high); };
    std::erase_if(cuts,[&](const Cut& c) { return c.s-c.wide/2<.35 || c.s+c.wide/2>l.length()-.35 || c.foot+c.high+.5>std::min(lid(c.s-c.wide/2),lid(c.s+c.wide/2)); }); const auto turns=[&](const Cut& c) { return w.stuff==kStone && c.wide<2.5 ? 2 : 10; };      // slits of the stronghold have a pointed head: every column of its wall runs over its whole height
    std::vector<double> edge; const int n=std::max(2,int(std::ceil(l.length()/grain))); for (int i=0;i<=n;++i) edge.push_back(l.length()*i/n);
    if (w.fine) { for (const auto& c:cuts) for (int i=0, A=turns(c);i<=A;++i) edge.push_back(c.s-std::cos(planet::kPi*i/A)*c.wide/2); std::sort(edge.begin(),edge.end()); edge.erase(std::unique(edge.begin(),edge.end(),[](double a, double b) { return b-a<1e-4; }),edge.end()); }
    // Points up one edge: the same for the strips on both its sides, so that no chink opens between them.
    const auto ladder=[&](double q, double from, double to) { std::vector<double> z{from,to}; const double step=grain*1.25; for (double v=w.z0+step;v<to;v+=step) z.push_back(v); if (w.fine) for (const auto& c:cuts) if (std::fabs(q-c.s)<c.wide/2+1e-6) { z.push_back(c.foot); z.push_back(arch(c,q-c.s)); }
        std::erase_if(z,[&](double v) { return v<from-1e-9 || v>to+1e-9; }); std::sort(z.begin(),z.end()); z.erase(std::unique(z.begin(),z.end(),[](double x, double y) { return y-x<1e-6; }),z.end()); return z; };
    const auto strip=[&](double a, double b, double a0, double b0, double a1, double b1) { const auto x=ladder(a,a0,a1), y=ladder(b,b0,b1); std::vector<std::uint32_t> p, q; for (double z:x) p.push_back(put(a,z)); for (double z:y) q.push_back(put(b,z)); std::size_t i=0, j=0; while (i+1<x.size() || j+1<y.size()) { if (j+1==y.size() || (i+1<x.size() && x[i+1]<=y[j+1])) { m.index.insert(m.index.end(),{p[i],q[j],p[i+1]}); ++i; } else { m.index.insert(m.index.end(),{p[i],q[j],q[j+1]}); ++j; } } };
    for (std::size_t i=0;i+1<edge.size();++i) { const double a=edge[i], b=edge[i+1], mid=(a+b)/2; double a0=w.z0, b0=w.z0; if (w.fine) { std::vector<const Cut*> in; for (const auto& c:cuts) if (std::fabs(mid-c.s)<c.wide/2) in.push_back(&c); std::sort(in.begin(),in.end(),[](const Cut* x, const Cut* y) { return x->foot<y->foot; });
            for (const auto* c:in) { if (c->foot>std::max(a0,b0)+1e-6) strip(a,b,a0,b0,c->foot,c->foot); a0=arch(*c,a-c->s); b0=arch(*c,b-c->s); } } strip(a,b,a0,b0,lid(a),lid(b)); }
    for (std::size_t i=0;i<cuts.size();++i) { const Cut& c=cuts[i]; const int A=turns(c); const auto q=l.at(c.s); const V in=q.n*-1., side=unit(cross({0,0,1},q.n)), o=P(c.s,c.foot); const double r=c.wide/2, dark=open(c.foot,w);
        if (!w.fine) { m.lit(.12*dark); const V f=q.n*.04; const auto X=[&](double x, double z) { return P(c.s+x,z)+f; }; m.quad(X(-r,c.foot),X(r,c.foot),X(r,c.foot+c.high*.92),X(-r,c.foot+c.high*.92),c.fill==kPane ? kWarm*.35 : kDeep,c.fill==kPane ? kGlass : kDark); continue; }
        // Reveal: round the opening from its left foot over the head to the right, then the sill.
        std::vector<V> rim; rim.push_back(P(c.s-r,c.foot)); for (int j=0;j<=A;++j) { const double x=-std::cos(planet::kPi*j/A)*r; rim.push_back(P(c.s+x,arch(c,x))); } rim.push_back(P(c.s+r,c.foot)); const V back=in*c.deep; const V heart=o+V{0,0,c.high*.5};
        for (std::size_t j=0;j<rim.size();++j) { const V a=rim[j], b=rim[(j+1)%rim.size()]; const V d=b-a; if (dot(d,d)<1e-8) continue; V nn=unit(cross(d,back)); if (dot(nn,heart-(a+b)*.5)<0) nn=nn*-1.; const Colour k=worn(w.k,a,w.seed); m.lit(.62*dark,0,.45,.4); const auto i0=m.point(a,nn,k,as(kPlaster),0,0), i1=m.point(b,nn,k,as(kPlaster),0,0); m.lit(.16*dark,c.fill==kPane ? .35 : 0,.6,.4); const auto i2=m.point(b+back,nn,k,as(kPlaster),0,1), i3=m.point(a+back,nn,k,as(kPlaster),0,1); m.face(i0,i1,i2,i3); }
        { const bool door=c.fill==kDoor, lit=c.fill==kPane; m.lit(door ? .30*dark : .05,lit ? .5 : 0,.5,.3); const Colour k=door ? kTimber : lit ? kWarm*.22 : kDeep; const auto g=m.point(heart+back,q.n,k,as(door ? kWood : lit ? kPlaster : kDark),0,0); std::uint32_t was=0, one=0; for (std::size_t j=0;j<rim.size();++j) { const auto e=m.point(rim[j]+back,q.n,k,as(door ? kWood : lit ? kPlaster : kDark),0,0); if (j) m.index.insert(m.index.end(),{g,was,e}); else one=e; was=e; } m.index.insert(m.index.end(),{g,was,one}); }
        if (c.fill==kBars || c.fill==kPane) { m.lit(.7*dark,0,.6,.2); const V p=o+in*std::min(.16,c.deep*.4); const int bars=std::max(2,int(c.wide/.17)); for (int j=1;j<bars;++j) { const double x=-r+c.wide*j/bars; m.block(p+side*x+V{0,0,(arch(c,x)-c.foot)/2},{.018,.018,(arch(c,x)-c.foot)/2},kGrate,kMetal,side,q.n,.004); } for (double z=.35;z<c.high-.2;z+=.55) m.block(p+V{0,0,z},{r,.014,.022},kGrate,kMetal,side,q.n,.004); }
        if (c.fill==kDoor) { m.lit(.4*dark,0,.7,.3); for (double z:{.45,1.25,2.0}) if (z<c.high-.4) m.block(o+back+q.n*.03+V{0,0,z},{r*.94,.03,.07},kTimber*.7,kWood,side,q.n,.01); m.block(o+q.n*.35+V{0,0,-.33},{r+.25,.5,.47},w.k*.9,kStone,side,q.n,.03); }
        if (c.fill==kLeaf) { m.lit(.9*dark,0,.6,.4); const double a=.5+1.6*dice(w.seed,unsigned(i)); const V hinge=o+side*(r+.02)+q.n*.03, arm=unit(side*std::cos(a)*-1.+q.n*std::sin(a)); m.block(hinge+arm*(r*.5)+V{0,0,c.high*.44},{r*.5,.022,c.high*.44},kTimber*1.25,kWood,arm,cross({0,0,1},arm),.006); }
        // The brow: a lip drawn out of the wall over the opening, its ends falling.
        if (c.wide>.5) { m.lit(dark,0,.3,.6); constexpr int N=8; const double R=r+.16, z=c.foot+c.high+.10; const auto B=[&](int j, int e) { const double t=double(j)/N*2-1, f=1-.8*t*t; const V p=P(c.s+t*R,z-.22*t*t+(e==0 ? .16 : e==2 ? -.05 : e==3 ? -.02 : .05)); const auto g=l.at(c.s+t*R); return p+g.n*(e==0||e==3 ? -.02 : (.12+.16*c.wide*.5)*f+.03); };
            for (int j=0;j<N;++j) for (int e=0;e<3;++e) m.quad(B(j,e),B(j+1,e),B(j+1,e+1),B(j,e+1),worn(w.k,B(j,e),w.seed),kPlaster); }
    }
}

/// Everything of one storey: its four walls, the rounded rim of its terrace, the terrace itself. cuts by side.
inline void hull(Mesh& m, const Hull& h, const std::array<std::vector<Cut>,4>& cuts, const Made& w, double rail=.95, double grain=1.5) {
    const auto from=m.points.size(); struct Edge { V p, n; double z; }; std::vector<Edge> ring[4];
    for (int i=0;i<4;++i) { const Line l=line(h,Side(i)); wall(m,h,l,cuts[std::size_t(i)],w,grain); const int n=i<2 ? std::max(6,int(h.half*2/(w.fine ? 1.2 : 2.6))) : w.fine ? 6 : 3; const double e=i<2 ? 0 : 0; (void)e;
        for (int j=0;j<=n;++j) { const auto q=i<2 ? l.at(l.where(-1+2.*j/n)) : l.at(l.length()*j/n); const double z=top(h,q.u); ring[i].push_back({q.p-q.n*(h.batter*(z-.16)-(l.length()>40 ? fluted(h,q.s-l.length()/2,z-.16) : 0)),q.n,z}); } }
    const double thick=.42; const auto rim=[&](const Edge& e, int j) { constexpr double in[]{0,.03,.13,.29,.39,.42,.42}, up[]{-.18,-.07,0,0,-.07,-.18,0}; return e.p-e.n*in[j]+V{0,0,e.z+(j==6 ? -rail : up[j])}; };
    for (int i=0;i<4;++i) for (std::size_t j=0;j+1<ring[i].size();++j) for (int k=w.fine ? 0 : 2;k<(w.fine ? 6 : 3);++k) { const auto &a=ring[i][j], &b=ring[i][j+1]; m.lit(k<5 ? 1 : .75,0,k<5 ? .15 : .5,.7);
        const auto N=[&](const Edge& e, int q) { constexpr double s[]{1,.8,.25,-.25,-.8,-1,-1}; return unit(e.n*s[q]+V{0,0,std::sqrt(1-s[q]*s[q])}); }; const auto pt=[&](const Edge& e, int q) { const V p=rim(e,q); return m.point(p,N(e,k==5 ? 6 : q),worn(w.k*1.06,p,w.seed),as(w.stuff),p.x+p.y,p.z); }; const auto a0=pt(a,k), b0=pt(b,k), b1=pt(b,k+1), a1=pt(a,k+1); m.face(a0,b0,b1,a1); }
    // The terrace: from the wall of the yard to the wall of the back, and the two round ends. Dust lies on it.
    m.lit(.82,0,.7,.7); const double drop=w.fine ? rail : 0, inner=w.fine ? thick : 0; const auto in=[&](const Edge& e) { return e.p-e.n*inner+V{0,0,e.z-drop}; }; const auto& f=ring[kYard]; const auto& b=ring[kBack]; const int rows=w.fine ? std::max(2,int(h.deep/2.2)) : 1;
    for (std::size_t j=0;j+1<f.size();++j) for (int r=0;r<rows;++r) { const auto Q=[&](std::size_t i, int q) { const double t=double(q)/rows; return in(b[i])+(in(f[i])-in(b[i]))*t; }; m.quad(Q(j,r),Q(j+1,r),Q(j+1,r+1),Q(j,r+1),worn(w.k*.95,Q(j,r),w.seed+3),kPlaster); }
    for (int i=2;i<4;++i) { const auto& c=ring[i]; V mid{}; for (const auto& e:c) mid=mid+in(e)*(1./double(c.size())); for (std::size_t j=0;j+1<c.size();++j) m.quad(mid,in(c[j]),in(c[j+1]),mid,w.k*.95,kPlaster); }
    if (w.fine) m.uneven(from,w.stuff==kStone ? .03 : .055,w.stuff==kStone ? 7 : 1.9,w.seed);
}

/// Sand blown up against a back: highest in its middle, torn along its foot.
inline void drift(Mesh& m, const Hull& h, double high, double reach, unsigned seed, int nu=40, int nv=7) {
    const Line l=line(h,kBack); const auto H=[&](double u) { const double s=u*l.length()/6; return .12+high*std::pow(std::max(1-std::pow(2*u-1,2),0.),1.1)*(1+.35*noise({s,3.7,1.1},seed)); };
    m.lit(.95,0,0,.3); m.sheet(nu,nv,[&](double u, double t) { const auto q=l.at(u*l.length()); const double a=H(u), r=reach*(.30+.70*std::min(a/high,1.))*(1+.25*noise({u*9,1.3,7.7},seed)); return q.p-q.n*(h.batter*a+.15)+q.n*(r*t)+V{0,0,a*std::pow(1-t,2.1)-1.1*t*t*t+.05*noise({q.p.x/2+t*3,q.p.y/2,t*4},seed)}; },kSand,kEarth);
}
/// Steps along a wall from s0, up to `high`, with a low rail outside. dir: +1 or -1 along the line.
inline void flight(Mesh& m, const Hull& h, const Line& l, double s0, int dir, double high, const Made& w, double wide=1.15) {
    const int n=int(high/.2); const double run=.29; for (int i=0;i<n;++i) { const double a=s0+dir*run*i, b=s0+dir*run*(i+1), z=.2*(i+1); const auto P=[&](double s, double out, double q) { const auto k=l.at(s); return k.p+k.n*(out-h.batter*std::max(q,0.))+V{0,0,q}; };
        const Colour k=worn(w.k*1.03,P(a,0,z),w.seed); m.lit(.8,0,.6,.5); m.quad(P(a,-.1,z),P(a,wide,z),P(b,wide,z),P(b,-.1,z),k,kPlaster); m.lit(.55,0,.6,.5); m.quad(P(a,-.1,z-.22),P(a,wide,z-.22),P(a,wide,z),P(a,-.1,z),k*.95,kPlaster);
        m.lit(open(z*.5,w),0,.5,.6); m.quad(P(a,wide+.16,-1.2),P(b,wide+.16,-1.2),P(b,wide+.16,z+.62),P(a,wide+.16,z+.42),k,kPlaster); m.lit(.9,0,.2,.5); m.quad(P(a,wide+.16,z+.42),P(b,wide+.16,z+.62),P(b,wide-.02,z+.62),P(a,wide-.02,z+.42),k*1.04,kPlaster); m.lit(.6,0,.5,.5); m.quad(P(a,wide-.02,z-.2),P(b,wide-.02,z-.2),P(b,wide-.02,z+.62),P(a,wide-.02,z+.42),k,kPlaster);
        if (i==n-1) { m.lit(.8); m.quad(P(b,-.1,-1.2),P(b,wide+.16,-1.2),P(b,wide+.16,z+.6),P(b,-.1,z),k,kPlaster); } }
}
/// Ends of the beams that carry a terrace, in a row under its rim.
inline void beams(Mesh& m, const Hull& h, const Line& l, double z, unsigned seed) { m.lit(.8,0,.4,.3); for (double s=.9;s<l.length()-.8;s+=1.05) { const auto q=l.at(s); if (top(h,q.u)<z+.5) continue; const V p=q.p-q.n*(h.batter*z)+V{0,0,z+.05*(dice(seed,unsigned(s*10))-.5)}; m.pipe(p-q.n*.15,p+q.n*(.32+.3*dice(seed,unsigned(s*31))),.075,kTimber,kWood,7); } }
/// What gives a bare wall its measure: a foot of rough stone, a band of small three-cornered hollows under the rim, buttresses that lean on it.
inline void trim(Mesh& m, const Hull& h, const Line& l, const Made& w, int props, bool band) {
    const auto P=[&](double s, double z, double out) { const auto q=l.at(s); return q.p+q.n*(out-h.batter*std::max(z,0.))+V{0,0,z}; }; const double L=l.length(); const int n=std::max(3,int(L/.9)); const Colour k{.36,.27,.185,.1};
    for (int i=0;i<n;++i) { const double a=L*i/n, b=L*(i+1)/n; const auto T=[&](int j) { return .55+.16*noise({j*.7,w.seed*1.,2},w.seed); }; m.lit(open(.2,w),0,.6,1); m.quad(P(a,-2.2,.22),P(b,-2.2,.22),P(b,T(i+1),.15),P(a,T(i),.15),k,kStone); m.lit(open(.9,w),0,.3,1); m.quad(P(a,T(i),.15),P(b,T(i+1),.15),P(b,T(i+1)+.09,-.08),P(a,T(i)+.09,-.08),k*1.1,kStone); }
    if (band && h.sag==0) { const double z=h.high-.62; for (double s=.7;s<L-.7;s+=.46) { m.lit(.22,0,.6,.3); const double q=.13; m.quad(P(s-q,z,.075),P(s+q,z,.075),P(s,z+.24,.075),P(s,z+.24,.075),w.k*.30,kPlaster); } m.lit(1,0,.3,.6); for (double e:{-.12,.32}) for (int i=0;i<n;++i) { const double a=L*i/n, b=L*(i+1)/n; m.quad(P(a,z+e,.12),P(b,z+e,.12),P(b,z+e+.06,.05),P(a,z+e+.06,.05),w.k*1.05,kPlaster); m.lit(.5,0,.4,.6); m.quad(P(a,z+e,.12),P(b,z+e,.12),P(b,z+e-.05,-.05),P(a,z+e-.05,-.05),w.k*.8,kPlaster); m.lit(1,0,.3,.6); } }
    for (int i=0;i<props;++i) { const double s=L*(i+.5+.3*(dice(w.seed,unsigned(i+70))-.5))/props, H=h.high*(.62+.2*dice(w.seed,unsigned(i+80))), W=.42; constexpr int N=6; for (int j=0;j<N;++j) { const double a=j==0 ? -2.2 : H*j/N, b=H*(j+1)/N, da=.12+1.0*std::pow(1-std::max(a,0.)/H,.8), db=.12+1.0*std::pow(std::max(1-b/H,0.),.8); m.lit(open(a,w),0,.4,.8); const Colour c=worn(w.k,P(s,a,0),w.seed); m.quad(P(s-W,a,da),P(s+W,a,da),P(s+W*.9,b,db),P(s-W*.9,b,db),c,kPlaster); for (double e:{-1.,1.}) m.quad(P(s+e*W*1.25,a,-.2),P(s+e*W,a,da),P(s+e*W*.9,b,db),P(s+e*W*1.1,b,-.2),c,kPlaster); if (j==N-1) m.quad(P(s-W,b,db),P(s+W,b,db),P(s+W,b+.12,-.1),P(s-W,b+.12,-.1),c,kPlaster); } }
}
/// Cloth held off a wall by two poles, sagging, with ropes to the ground.
inline void awning(Mesh& m, const Hull& h, const Line& l, double s, double wide, double reach, double high, Colour k) {
    const auto q=l.at(s); const V side=unit(cross({0,0,1},q.n)), o=q.p-q.n*(h.batter*high); const auto P=[&](double a, double b) { const double t=2*a-1; return o+side*(t*wide/2)+q.n*(reach*b)+V{0,0,high-.85*b-.34*std::sin(b*3.1416)*(1-.35*t*t)-.16*b*(1-t*t)+.03*std::sin(t*17)*b}; };
    m.lit(.95,0,.5,.4); m.sheet(14,8,[&](double a, double b) { return P(a,b); },k,kCloth); for (int j=0;j<14;++j) { const V a=P(j/14.,1), b=P((j+1)/14.,1); const double d=.16+.05*std::sin(j*2.1), e=.16+.05*std::sin((j+1)*2.1); m.quad(a,b,b-V{0,0,e},a-V{0,0,d},k*.85,kCloth); }
    for (double e:{0.,1.}) { const V p=P(e,1); m.pipe({p.x,p.y,-.4},p+V{0,0,.25},.045,kTimber,kWood,7); const V g=p+q.n*1.1+side*((e*2-1)*.5); m.pipe(p,{g.x,g.y,-.05},.012,kTimber*1.4,kCloth,4); }
}
inline Mesh jar(double r, double z, Colour k) { Mesh m; m.lit(.9,0,.6,.4); m.turned({0,0,0},{0,0,1},{{0,0},{r*.55,0},{r*.95,z*.32},{r,z*.52},{r*.72,z*.80},{r*.42,z*.90},{r*.52,z},{r*.44,z},{r*.34,z*.88},{0,z*.7}},16,k,kPlaster); return m; }
/// A catcher of wind: a leaning fin like a sail of clay, open to the wind through three deep mouths; it cools the rooms under it.
inline void catcher(Mesh& m, V at, double high, double turn, const Made& w) {
    Mesh o; const Hull h{1.35,.35,1.9,1.0,high,high*.16,.035,.3,.6}; Made q=w; q.z0=-.3; q.base=8; std::array<std::vector<Cut>,4> c; const double L=line(h,kBack).length(); for (int i=0;i<3;++i) c[kBack].push_back({L*(.30+.2*i),high*.52,.34,high*.26,.7,kHole}); c[kYard].push_back({line(h,kYard).length()*.5,high*.5,.4,high*.22,.6,kHole}); hull(o,h,c,q,.25,.9); m.add(o,at,turn);
}
/// Things of a household on a terrace or in a yard.
inline void clutter(Mesh& m, V at, unsigned seed, int n, double spread) {
    for (int i=0;i<n;++i) { const double a=6.283*dice(seed,unsigned(i*3)), r=spread*std::sqrt(dice(seed,unsigned(i*3+1))), pick=dice(seed,unsigned(i*3+2)); const V p=at+V{r*std::cos(a),r*std::sin(a),0}; const double t=6.283*dice(seed,unsigned(i+90));
        if (pick<.55) m.add(jar(.20+.22*dice(seed,unsigned(i+50)),.5+.6*dice(seed,unsigned(i+60)),pick<.3 ? Colour{.36,.17,.09,.2} : kLight*.9),p,t); else if (pick<.75) m.add(crate(.7,.5,.5,kTimber*1.3,kWood),p,t); else if (pick<.88) m.add(barrel(.3,.85,kGrate,kPaint),p,t); else { Mesh b; b.lit(.9,0,.6,.6); b.dome({0,0,0},.42,.36,kCloths[2],kCloth,12,4); m.add(b,p,t); } }
}
inline std::vector<Cut> row(const Line& l, double from, double to, int n, double foot, double wide, double high, unsigned seed, double full=1, double deep=.55) {
    std::vector<Cut> o; for (int i=0;i<n;++i) { if (dice(seed,unsigned(i+300))>full) continue; const double s=l.length()*(from+(to-from)*(i+.5)/n)+.25*(dice(seed,unsigned(i))-.5), q=dice(seed,unsigned(i+20)); o.push_back({s,foot+.12*(q-.5),wide*(.85+.3*dice(seed,unsigned(i+40))),high*(.88+.24*q),deep,q<.62 ? kBars : q<.74 ? kPane : q<.9 ? kLeaf : kHole}); } return o;
}
inline void join(std::vector<Cut>& a, const std::vector<Cut>& b) { a.insert(a.end(),b.begin(),b.end()); }

/// A house: tiers of crescents, each on the terrace of the one below and a little back from its edge.
struct Tier { Hull h; V at; double turn=0; Colour k=kWall; int doors=1, windows=3, slits=3; };
struct Plan { std::vector<Tier> tiers; double sand=2.2, stair=.1; int stairs=1, cloth=0, fin=1; double fins=3.6; int people=1; };
inline Form house(const Plan& p, unsigned seed) {
    Form f; for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; for (std::size_t t=0;t<p.tiers.size();++t) { const auto& q=p.tiers[t]; const unsigned s=seed*17+unsigned(t)*5; Made w{!far,q.k,t ? -.6 : -2.4,q.at.z,1,s}; const Line y=line(q.h,kYard), b=line(q.h,kBack), e=line(q.h,kHorn), g=line(q.h,kOther); std::array<std::vector<Cut>,4> c;
            for (int d=0;d<q.doors;++d) c[kYard].push_back({y.length()*(q.doors==1 ? .5+.16*(dice(s,2)-.5) : .24+.52*d/(q.doors-1)),t ? .05 : .1,1.15+.35*dice(s,unsigned(d+3)),2.35+.35*dice(s,unsigned(d+7)),.95,dice(s,unsigned(d+11))<.6 ? kDoor : kHole});
            for (double foot=q.h.high>5.6 || q.doors==0 ? (q.doors ? 3.7 : 1.5) : 1.25;foot+1.7<q.h.high;foot+=2.9) for (auto& k:row(y,.08,.92,q.windows,foot,.62,1.15,s+unsigned(foot*7))) if (std::none_of(c[kYard].begin(),c[kYard].end(),[&](const Cut& o) { return std::fabs(o.s-k.s)<(o.wide+k.wide)/2+.3 && o.foot<k.foot+k.high+.3 && k.foot<o.foot+o.high+.3; })) c[kYard].push_back(k);
            join(c[kBack],row(b,.12,.88,q.slits,std::max(q.h.high-1.9,1.4),.26,.95,s+40,.85,.6)); join(c[kHorn],row(e,.2,.8,1,std::max(q.h.high-2.2,1.5),.5,1.05,s+50)); if (q.h.high>6.5) for (int i=2;i<4;++i) join(c[std::size_t(i)],row(i==2 ? e : g,.2,.8,1,2.6,.45,1.0,s+70+unsigned(i))); join(c[kOther],row(g,.25,.75,1,std::max(q.h.high-2.4,1.5),.4,1.0,s+60)); Mesh o; hull(o,q.h,c,w,.9,far ? 4.5 : 1.5);
            if (!far) { beams(o,q.h,y,q.h.high-1.25,s); for (const auto* l:{&y,&b,&e,&g}) trim(o,q.h,*l,w,l==&b ? int(b.length()/6) : l==&e && !t && s%3 ? 1 : 0,(s+t)%3!=1); if (!t && p.stairs) flight(o,q.h,y,y.length()*p.stair,1,std::min(q.h.high-.2,5.2),w); if (p.cloth>=0 && (!t || p.cloth>2)) { const int d=(p.cloth+int(t))%5; awning(o,q.h,y,y.length()*(.60+.12*dice(s,9)),std::min(q.h.half*.75,5.5),2.6,std::min(3.3,q.h.high-.7),kCloths[d]); } const double roof=q.h.high-.9; clutter(o,{q.h.half*.5,q.h.horn*.25-q.h.tip*.55,roof},s+3,4,std::min(1.3,q.h.tip*.3)); if (!t) clutter(o,{q.h.half*.78,q.h.horn*.61+1.3,0},s+4,4,1.0); }
            m.add(o,q.at,q.turn); if (!t) drift(m,q.h,p.sand,p.sand*3.2,seed,far ? 12 : 40,far ? 3 : 7); }
        const auto& t=p.tiers.back(); Made w{!far,t.k*1.05,-.3,8,1,seed}; for (int i=0;i<p.fin;++i) { const double u=i ? -.55 : .5; const V b=yard(t.h,u)-facing(t.h,u)*(depth(t.h,u)*.55); const double c=std::cos(t.turn), q=std::sin(t.turn); catcher(m,t.at+V{b.x*c-b.y*q,b.x*q+b.y*c,t.h.high-.9},p.fins*(i ? .8 : 1),t.turn+.3*(i-.5),w); }
        if (!far) for (int i=0;i<p.people;++i) { const auto& k=p.tiers[std::size_t(i)%p.tiers.size()]; const double u=-.45+.3*i; const V b=yard(k.h,u)-facing(k.h,u)*1.4; m.add(cloaked(1.72,kCloths[(seed+unsigned(i))%5]*.8,false,seed*3+unsigned(i)),k.at+b+V{0,0,k.h.high-.9},1.57+dice(seed,unsigned(i))); } }
    for (const auto& t:p.tiers) { const double c=std::cos(t.turn), s=std::sin(t.turn); for (int i=0;i<5;++i) { const double u=-.8+.4*i, d=depth(t.h,u); const V b=yard(t.h,u)-facing(t.h,u)*(d/2); f.walls.push_back({t.at+V{b.x*c-b.y*s,b.x*s+b.y*c,t.h.high/2-.5},{t.h.half*.23,d/2,t.h.high/2+.6},t.turn+std::atan2(-facing(t.h,u).x,facing(t.h,u).y)}); } }
    f.until=170; return f;
}

/// The stronghold: three fluted shells of masonry one behind the other, rings of growth across their lobes, deep slits up the middle of each lobe, a gate under a tall arch.
inline Form fort() {
    Form f; const Hull s[3]{{80,50,42,17,104,62,.13,.24,.6,13,3.4},{61,40,34,13,69,40,.12,-.30,.6,11,2.5},{41,25,24,9,35,16,.10,.20,.6,9,1.5}}; const V at[3]{{0,0,0},{11,46,0},{-5,86,0}}; const Colour tone[3]{{.47,.355,.24,.1},{.43,.315,.205,.1},{.50,.375,.25,.1}};
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; for (int k=0;k<3;++k) { Mesh o; const auto& h=s[k]; Made w{!far,tone[k],-6,12,1,unsigned(k+71),kStone}; std::array<std::vector<Cut>,4> c;
            for (int i=0;i<2;++i) { const double L=line(h,Side(i)).length(); for (int a=0;a<h.lobes;++a) for (int j=0;j<14;++j) { const double t=planet::kPi*(a+.5)/h.lobes, r=h.high*(.36+.0)+j*7.4+5*dice(unsigned(a+k*20),unsigned(i)), x=r*std::cos(t)/.80, z=r*std::sin(t)-h.high*.10, q=dice(unsigned(a*31+j),unsigned(k*7+i)); if (z<8 || q<.16 || (k<2 && i==kYard && z<s[k+1].high*.8 && std::fabs(x)<s[k+1].half*.9)) continue;
                    const bool tall=q>.80; const double cell=L/std::ceil(L/1.7), at=std::round((L/2+x)/cell)*cell; c[std::size_t(i)].push_back({at,z,tall ? cell : cell*.62,tall ? 6.2 : 3.1,2.2,q>.93 ? kPane : kHole}); if (!tall && q>.55) for (double e:{-1.,1.}) c[std::size_t(i)].push_back({at+e*cell,z+.5,cell*.62,2.3,1.8,kHole}); } }
            { auto& y=c[kYard]; const double L=line(h,kYard).length(); if (k==2) { std::erase_if(y,[&](const Cut& q) { return std::fabs(q.s-L/2)<8 && q.foot<25; }); y.push_back({L/2,2.4,8.6,19,8,kHole}); for (double e:{-13.,13.}) { std::erase_if(y,[&](const Cut& q) { return std::fabs(q.s-L/2-e)<3.6 && q.foot<13; }); y.push_back({L/2+e,2.4,2.8,8.5,4,kHole}); } } }
            hull(o,h,c,w,1.6,far ? 3.6 : 1.7); drift(o,h,k ? 9 : 19,k ? 30 : 72,unsigned(k+5),far ? 24 : 90,far ? 4 : 12);
            if (k==2) { const Line l=line(h,kYard); const auto q=l.at(l.length()/2); const V side=unit(cross({0,0,1},q.n));
                if (!far) for (int i=0;i<15;++i) { o.lit(.9,0,.6,.4); const double z=2.4-.19*i, out=1.2+.62*i; o.block(q.p+q.n*(out/2-1)+V{0,0,z-.55},{11+.25*i,out/2+1,.55},kLight*.93,kStone,side,q.n,.05); }
                // Two horns of stone before the gate, and fire bowls on them.
                for (double e:{-1.,1.}) { const V p=q.p+q.n*15+side*(e*13); Mesh t; t.lit(.9,0,.35,.6); t.turned({0,0,-2},{0,0,1},{{2.1,0},{2.0,2},{1.5,7},{.95,13},{.7,16},{1.5,17.4},{1.6,17.8},{1.2,17.8},{.9,17.2},{0,17.1}},far ? 8 : 22,kLight,kStone); t.lit(1,1); t.turned({0,0,15.2},{0,0,1},{{.8,0},{.5,.5},{0,.9}},8,kWarm,kLamp); if (!far) t.uneven(0,.08,2.2,5); o.add(t,p); } }
            m.add(o,at[k]); }
        for (int i=0;i<2;++i) { Made w{!far,kLight,-1,60,1,unsigned(i+3)}; const double u=.15-.3*i; const V b=yard(s[1],u)-facing(s[1],u)*(depth(s[1],u)*.5); catcher(m,at[1]+b+V{0,0,top(s[1],u)-1.9},13-2*i,0,w); } }
    for (int k=0;k<3;++k) for (int i=0;i<7;++i) { const double u=-.86+i*.287, d=depth(s[k],u), h=top(s[k],u); const V b=yard(s[k],u)-facing(s[k],u)*(d/2); f.walls.push_back({at[k]+b+V{0,0,h/2-2},{s[k].half*.17,d/2+2,h/2+3},std::atan2(-facing(s[k],u).x,facing(s[k],u).y)}); }
    f.until=1100; return f;
}

/// A wall of a yard with a gap in it, things of the house and an awning inside. Its open side looks at the house behind it.
inline Form court(unsigned seed) {
    Form f; for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const Hull h{6.5,-2.2,.62,.62,2.1,0,.04,0,1}; Made w{!far,kWall,-1.6,0,1,seed}; std::array<std::vector<Cut>,4> c; Mesh o; hull(o,h,c,w,.05,far ? 4 : 1.3); m.add(o); if (far) continue; clutter(m,{-3,-2.6,0},seed,7,1.8); clutter(m,{3.4,-3,0},seed+8,5,1.3); m.lit(.9,0,.5,.4); awning(m,h,line(h,kBack),line(h,kBack).length()*.35,4.4,2.8,2.7,kCloths[seed%5]); m.add(cloaked(1.7,kCloths[(seed+2)%5]*.75,false,seed),{1.2,-2.9,0},2.2); }
    f.walls.push_back({{0,-1,1},{6,.6,1.2},0}); f.until=140; return f;
}
/// A stall on the street: a table under cloth.
inline Form stall(unsigned seed) {
    Form f; Mesh& m=f.near; m.lit(.7,0,.6,.4); m.block({0,0,.78},{1.5,.55,.05},kTimber,kWood); for (double x:{-1.35,1.35}) for (double y:{-.45,.45}) m.pipe({x,y,-.2},{x,y,.76},.045,kTimber,kWood,6); m.quad({-1.52,.57,.82},{1.52,.57,.82},{1.52,.60,.12},{-1.52,.60,.12},kCloths[seed%5],kCloth); for (int i=0;i<8;++i) m.add(jar(.10+.06*dice(seed,unsigned(i)),.2+.25*dice(seed,unsigned(i+9)),i%2 ? Colour{.36,.17,.09,.2} : kLight),{-1.2+.34*i,.25*(dice(seed,unsigned(i+4))-.5),.83});
    const auto P=[&](double a, double b) { return V{-2+4*a,-1.3+2.9*b,2.75-.5*b-.24*std::sin(a*3.1416)*std::sin(b*3.1416)}; }; m.lit(.95,0,.5,.4); m.sheet(12,8,P,kCloths[(seed+1)%5],kCloth); for (double a:{0.,1.}) for (double b:{0.,1.}) { const V p=P(a,b); m.pipe({p.x,p.y,-.3},p,.04,kTimber,kWood,6); } clutter(m,{0,-1.5,0},seed,5,1.1); m.add(cloaked(1.75,kCloths[(seed+3)%5]*.8,false,seed+7),{.4,-.95,0},1.57); f.until=120; return f;
}
inline Form lamp() { Form f; Mesh& m=f.near; m.lit(.9,0,.6,.5); m.turned({0,0,-.4},{0,0,1},{{.34,0},{.30,.9},{.17,1.6},{.13,3.4},{.20,3.6}},12,kWall,kPlaster); m.lit(1); for (int i=0;i<4;++i) { const double a=i*1.5708; m.pipe({.15*std::cos(a),.15*std::sin(a),3.15},{.13*std::cos(a),.13*std::sin(a),3.75},.014,kGrate,kMetal,4); } m.turned({0,0,3.2},{0,0,1},{{.05,0},{.10,.1},{.10,.38},{.04,.48}},8,kWarm*.8,kLamp); m.turned({0,0,3.72},{0,0,1},{{.24,0},{.10,.12},{0,.2}},10,kGrate,kMetal); return f; }
/// Cloth over a street, on four poles, with a rope of small pennants.
inline Form sail(unsigned seed) {
    Form f; Mesh& m=f.near; const auto P=[&](double a, double b) { return V{-5+10*a,-3.6+7.2*b,5.0+.7*(a-.5)*(b-.5)*4-1.0*std::sin(a*3.1416)*std::sin(b*3.1416)+.05*std::sin(a*31+b*9)}; }; m.lit(.95,0,.5,.4); m.sheet(22,16,P,kCloths[seed%5],kCloth); for (double a:{0.,1.}) for (double b:{0.,1.}) { const V p=P(a,b), o=unit(V{a*2-1,b*2-1,0}); m.pipe(V{p.x,p.y,-.5}+o*.5,p+o*.12+V{0,0,.3},.07,kTimber,kWood,8); } return f;
}
inline Form walker(unsigned seed) { Form f; f.near=cloaked(1.62+.2*dice(seed,1),kCloths[seed%5]*(.55+.4*dice(seed,2)),false,seed*7+1); f.until=400; return f; }
/// Beds of green in a trench between low walls, under strips of cloth.
inline Form garden() {
    Form f; Mesh& m=f.near; m.lit(.9,0,.4,.6); for (int g=-1;g<=1;g+=2) m.block({0,g*3.3,.2},{30,.34,.6},kWall,kPlaster,{1,0,0},{0,1,0},.1); m.lit(.8); m.block({0,0,-.05},{29.6,3,.12},{.10,.065,.04,.1},kPlaster);
    for (int i=0;i<44;++i) for (int r=-1;r<=1;++r) { const double x=-28.7+i*1.33+.3*std::sin(i*7.1+r); for (int j=0;j<7;++j) { const double a=j*.9+i, q=.35+.25*dice(unsigned(i*9+r+1),unsigned(j)); const V o{x,r*1.6,.05}, d{std::cos(a)*q,std::sin(a)*q,q*1.7}, s{-std::sin(a)*.07,std::cos(a)*.07,0}; m.quad(o-s*.5,o+s*.5,o+d*.7+s,o+d+V{0,0,-.1},Colour{.06,.12,.035,.2}*(.8+.6*dice(unsigned(i),unsigned(j))),kCloth); } }
    for (int i=0;i<5;++i) if (i!=2) { const double x=-25+i*10; m.lit(.9,0,.5,.4); m.sheet(10,8,[&](double a, double b) { return V{x+a*9.4,-3.2+b*6.4,3.1-.6*std::sin(a*3.1416)*std::sin(b*3.1416)}; },kCloths[i%2 ? 2 : 0],kCloth); for (double a:{0.,9.4}) for (double y:{-3.2,3.2}) m.pipe({x+a,y,-.2},{x+a,y,3.15},.05,kTimber,kWood,6); } return f;
}

/// The way in to «Капель», the settlement under the rocks (Cistern.h): a tall front of whitewashed clay in the cliff at the end of the yard that planet/Basin.h cuts for it, with a dark
/// arch, two leaning piers and a band of blue-green round it. x goes into the rock, zero on the face.
inline Form portal() {
    Form f; for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const Colour lime{.56,.50,.41,.12}, teal{.055,.205,.215,.25}; const double h=2.3, up=3.4, W=14, H=13.5, lean=.10; const int n=far ? 8 : 22; m.lit(.95,0,.45,.8); const auto from=m.points.size(); const auto P=[&](double y, double z) { return V{lean*z,y,z}; }; const auto arch=[&](int i) { const double a=planet::kPi*i/n; return std::array<double,2>{-h*std::cos(a),up+h*std::sin(a)}; };
        const auto pane=[&](double y0, double y1, double a0, double a1, double b0, double b1) { const int k=far ? 1 : 13;      // the same everywhere, so that neighbours meet
            for (int j=0;j<k;++j) { const double u=double(j)/k, v=double(j+1)/k; m.quad(P(y1,a1+(b1-a1)*u),P(y0,a0+(b0-a0)*u),P(y0,a0+(b0-a0)*v),P(y1,a1+(b1-a1)*v),lime,kPlaster); } };
        const auto brow=[&](double y) { return H-2.6*std::pow(std::fabs(y)/W,2)+.35*std::sin(y*.9); }; const int side=far ? 3 : 11; for (int g:{-1,1}) for (int i=0;i<side;++i) { const double a=g*(h+(W-h)*i/side), b=g*(h+(W-h)*(i+1)/side); pane(std::min(a,b),std::max(a,b),-1,-1,brow(std::min(a,b)),brow(std::max(a,b))); }
        for (int i=0;i<n;++i) { const auto a=arch(i), b=arch(i+1); pane(a[0],b[0],a[1],b[1],brow(a[0]),brow(b[0])); } for (int i=0;i<2*side;++i) { const double a=-W+W*i/side, b=-W+W*(i+1)/side; m.quad(P(b,brow(b)),P(a,brow(a)),P(a,brow(a))+V{9,0,.6},P(b,brow(b))+V{9,0,.6},lime*.85,kPlaster); } if (!far) m.uneven(from,.10,2.1,77);
        for (int g:{-1,1}) { m.lit(.95,0,.4,.8); const auto b=m.points.size(); m.turned({-.6,g*6.2,-1},unit(V{.16,-g*.06,1}),{{2.0,0},{1.75,3},{1.35,7},{.95,11},{.8,13.2},{1.05,13.8},{1.0,14.4},{0,14.7}},far ? 8 : 20,lime*.95,kPlaster); if (!far) m.uneven(b,.12,1.7,78); }
        m.lit(.12,.45,.4,.5); m.vault({-.02,0,-.02},{1,0,0},far ? 6 : 14,2*h,up+h,lime*.6,kUmber,kPlaster); if (far) continue;
        m.lit(1,0,.3,.7); const auto edge=[&](double u, double e) { const double A=planet::kPi*h, q=u*(2*up+A); double y, z, ny, nz; if (q<up) { y=-h; z=q; ny=-1; nz=0; } else if (q<up+A) { const double a=(q-up)/h; ny=-std::cos(a); nz=std::sin(a); y=h*ny; z=up+h*nz; } else { y=h; z=2*up+A-q; ny=1; nz=0; } return V{0,y+ny*e,z+nz*e}; };
        for (int k=0;k<2;++k) m.sheet(36,3,[&](double u, double v) { const V e=edge(u,(k ? .72 : -.02)+(k ? .16 : .46)*v); return V{lean*e.z-(v<.05 || v>.95 ? -.10 : .13),e.y,e.z}; },teal*(k ? 1.3 : .9),kPlaster);
        for (int i=0;i<4;++i) m.block({-.5-.42*i,0,.38-.15*i-.5},{.55,3.3+.35*i,.5},kLight,kStone,{1,0,0},{0,1,0},.04);
        for (int g:{-1,1}) { m.lit(1,0,.4,.4); m.pipe({.3,g*3.7,4.1},{-1.0,g*3.7,4.1},.05,kGrate,kMetal,6); m.lit(1,1); m.turned({-.95,g*3.7,3.35},{0,0,1},{{.05,0},{.16,.12},{.16,.42},{.05,.55}},10,kWarm*.9,kLamp); m.lit(1,0,.3,.3); m.turned({-.95,g*3.7,3.88},{0,0,1},{{.27,0},{.06,.17},{.02,.30}},10,kGrate,kMetal); for (int i=0;i<3;++i) m.add(jar(.22+.08*i,.55+.22*i,i%2 ? Colour{.36,.17,.09,.2} : kLight),{-1.2-.3*i,g*(3.4+.75*i),0}); }
        m.lit(.9,0,.5,.4); m.sheet(14,10,[&](double u, double v) { return V{-.05-.04*std::sin(u*19)-.25*v*(1-v),-h+.1+1.5*u,.35+4.9*v}; },kCloths[1],kCloth); m.add(cloaked(1.74,kCloths[2]*.7,false,91),{-4.2,2.4,0},3.0); m.add(cloaked(1.66,kCloths[0]*.7,false,92),{-5.1,1.6,0},.6); }
    for (int g:{-1,1}) f.walls.push_back({{4,g*8.4,6},{4.6,5.9,8},0}); f.walls.push_back({{6,0,10},{5,3,4.2},0}); f.walls.push_back({{12,0,3},{1,3,4},0}); f.until=260; return f;
}

enum Kind { kHouse=0, kHouses=9, kCourt=9, kCourts=3, kStall=12, kStalls=3, kWalker=15, kWalkers=6, kSail=21, kSails=3, kLampPost=24, kGarden, kFort, kPortal, kKinds };
inline Form form(int k) {
    const auto H=[](double half, double horn, double deep, double tip, double high, double skew=0) { return Hull{half,horn,deep,tip,high,0,.065,skew,.7}; };
    switch (k) {
        case 0: return house({{{H(7.5,4.5,8,3.2,4.7),{},0,kWall,1,3,3},{H(4.2,1.8,4.6,2.6,3.3),{-1.4,-2.0,3.75},.10,kLight,1,2,2}},2.0,.06,1,0,1,3.4,1},11);
        case 1: return house({{{H(12.5,6.5,9,3.6,4.9),{},0,kLight,3,5,5},{H(5.2,2,5,2.8,3.5),{-4.2,-1.3,3.95},.22,kWall,1,3,2},{H(3.4,1.2,4,2.4,3.0),{5.4,-1.0,3.95},-.30,kLight,1,2,2}},2.6,.04,1,1,1,4.2,2},12);
        case 2: return house({{{H(9.5,6,10,4,7.9),{},0,kWall,2,4,4},{H(6.8,3.6,6.8,3.2,3.7),{.8,-2.3,6.95},-.08,kLight,1,3,3},{H(3.8,1.5,4,2.4,3.1),{-1.6,-4.0,9.75},.16,kWall,1,2,1}},3.0,.05,1,3,2,4.4,2},13);
        case 3: return house({{{H(6.2,3.6,7.6,3,8.4),{},0,kRed,1,3,2},{H(4.4,1.9,5,2.5,3.4),{.5,-1.7,7.45},.12,kWall,1,2,2}},2.4,.05,0,2,1,3.8,1},14);
        case 4: return house({{{H(10.5,7.5,7.5,3.1,4.4),{},0,kWall,2,5,4},{H(3.6,1.4,4.4,2.6,6.4),{6.0,.4,3.45},-.45,kLight,1,2,2}},2.2,.05,1,4,1,3.2,1},15);
        case 5: return house({{{H(8.4,3.4,9.4,4.2,5.2),{},0,kLight,1,4,3},{H(6.0,2.2,6,3.2,3.3),{.6,-2.4,4.25},.05,kWall,2,3,2},{H(3.2,1.1,3.6,2.2,2.9),{1.4,-4.2,6.65},-.2,kLight,1,1,1}},2.6,.04,1,0,2,3.6,2},16);
        case 6: return house({{{H(5.4,3.0,6.4,2.8,4.1),{},0,kWall,1,2,2}},1.8,.05,0,2,1,3.0,1},17);
        case 7: return house({{{H(14,9.5,8.4,3.4,4.6),{},0,kWall,3,7,6},{H(6.2,2.6,5.4,3,3.6),{0,-1.6,3.65},0,kRed,2,3,2}},2.8,.03,1,1,2,4.6,2},18);
        case 8: return house({{{H(7.8,4.4,9,3.6,10.6),{},0,kLight,2,3,3},{H(5.6,2.6,6,2.9,3.6),{-.6,-2.0,9.65},.1,kWall,1,3,2},{H(3.2,1.2,3.6,2.3,3.4),{.8,-3.6,12.35},-.15,kLight,1,1,1}},3.4,.05,0,3,2,5.2,1},19);
        case kGarden: return garden(); case kFort: return fort(); case kPortal: return portal(); case kLampPost: return lamp(); default: break;
    }
    if (k<kStall) return court(unsigned(k)*3+1); if (k<kWalker) return stall(unsigned(k)); if (k<kSail) return walker(unsigned(k)); return sail(unsigned(k));
}
/// Half the width of a house, metres.
inline double breadth(int k) { constexpr double w[]{7.5,12.5,9.5,6.2,10.5,8.4,5.4,14,7.8}; return w[k]; }

inline constexpr double kFortX=planet::Basin::kHillX, kFortY=planet::Basin::kHillY, kWay=-.55;
/// The town: metres from the middle of the bowl in the axes of planet/Basin.h. Houses in bent rows round the stronghold with their backs to it and to the wind, one street from its
/// gate to the way out, gardens to the north. Everything stands on Basin::lie(), which rises to the stronghold.
inline hamlet::Site town(bool shapes=true) {
    hamlet::Site o; if (shapes) for (int k=0;k<kKinds;++k) o.forms.push_back(form(k)); const auto put=[&](int k, double x, double y, double turn, double scale=1) { o.stands.push_back({k,x,y,planet::Basin::lie(x,y),turn*180/planet::kPi,scale}); }; const double c=std::cos(kWay), s=std::sin(kWay); const auto at=[&](double along, double off) { return V{kFortX+along*c-off*s,kFortY+along*s+off*c,0}; };
    put(kFort,kFortX,kFortY,kWay-planet::kPi/2); { const double r=planet::Basin::kYardEnd-6; put(kPortal,r*std::cos(planet::Basin::kYard),r*std::sin(planet::Basin::kYard),planet::Basin::kYard); } int line=0; unsigned id=1;
    for (double r=178;r<930;r+=24+3*dice(unsigned(line),9),++line) { double a=kWay-1.05+.08*dice(unsigned(line),1); while (a<kWay+.98) { ++id; const double pick=dice(id,1), size=.92+.18*dice(id,2); const int k=pick<.16 ? 0 : pick<.28 ? 1 : pick<.42 ? 2 : pick<.55 ? 3 : pick<.66 ? 4 : pick<.78 ? 5 : pick<.90 ? 6 : pick<.95 ? 7 : 8; const double half=breadth(k)*size, t=a+half/r, R=r+6*(dice(id,3)-.5), off=(t-kWay)*R, x=kFortX+R*std::cos(t), y=kFortY+R*std::sin(t);
        const bool street=std::fabs(off)<6.8+half, bare=dice(unsigned(line/3),unsigned(t*7+50))<.02 || r>640+300*dice(7,unsigned(t*5+50)); if (!street && !bare) { put(k,x,y,t-planet::kPi/2+.20*(dice(id,4)-.5),size); if (dice(id,5)<.42) { const double q=t+.4*(half/r)*(dice(id,6)-.5); put(kCourt+int(id%kCourts),kFortX+(R+13.5)*std::cos(q),kFortY+(R+13.5)*std::sin(q),q-planet::kPi/2); } }
        a+=(2*half+.6+(dice(id,7)<.16 ? 5 : 1.2*dice(id,8)))/r; } }
    for (double r=150;r<1500;r+=34) for (int g=-1;g<=1;g+=2) { const V p=at(r,g*6.2); put(kLampPost,p.x,p.y,0); }
    for (int i=0;i<46;++i) { const V p=at(172+i*13.5+4*dice(unsigned(i),31),(i%2 ? 1 : -1)*(4.3+.7*dice(unsigned(i),32))); if (dice(unsigned(i),33)<.62) put(kStall+i%kStalls,p.x,p.y,kWay+(i%2 ? planet::kPi : 0)); }
    for (int i=0;i<9;++i) { const V p=at(205+i*61,(i%3-1)*2.4); put(kSail+i%kSails,p.x,p.y,kWay+.2*(dice(unsigned(i),41)-.5)+planet::kPi/2*(i%2)); }
    for (int i=0;i<150;++i) { const double r=150+620*std::pow(dice(unsigned(i),51),1.3); const V p=at(r,9.6*(dice(unsigned(i),52)-.5)); put(kWalker+i%kWalkers,p.x,p.y,kWay+(dice(unsigned(i),53)<.5 ? 0 : planet::kPi)+.9*(dice(unsigned(i),54)-.5)); }
    for (int j=0;j<5;++j) for (int i=0;i<3;++i) put(kGarden,-40+i*66+j*17,640+j*22+6*std::sin(i*1.3),(-7+4*i)*planet::kPi/180); return o;
}
} // namespace genesis::world::shelltown

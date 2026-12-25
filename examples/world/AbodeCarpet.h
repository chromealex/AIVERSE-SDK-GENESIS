#pragma once
// A city from horizon to horizon for a people that lays piece on piece (docs/earthlike.md): a carpet of low houses cut by straight streets as deep as canyons, and over it, in
// groups, towers many times higher, great domes, decks on brackets, streams of craft. What a pointed gable, a painted frieze and a stepped tower were in its old towns
// (AbodeStreets.h) comes back a hundred times larger. Metres, z over the ground; no renderer.
//
// The carpet is cheap: a few square pieces, each drawn many times and turned by quarters, in three steps of detail. Near, a piece has all its roofs with what stands on them; past
// some hundred metres plain blocks; far away one coarse piece lies for sixteen. Whoever wants the same for another people gives other lots (Lot -> Mesh) and other rises.
//
//   carpet(piece, step, lot)           one piece: step 0 near, 1 plain; lot(mesh, a house plot, step) draws a house
//   city(far, seed, put)               what stands where, `put` gets every Stand
#include "AbodeWorks.h"
#include <functional>

namespace genesis::world::abode {

inline constexpr double kPiece=520, kStreet=34;            // a piece with half a street round it; the street
inline constexpr int kPieces=5, kCoarse=4;                 // different pieces; how many of them, across, one coarse piece stands for
inline constexpr double kPlainFrom=850, kCoarseFrom=3300; // metres
/// Stuffs of AbodesLook.inc that are only here: a wall of storeys, a roof, a sign, the bottom of a street, a craft that flies along x.
inline constexpr Stuff kStack=Stuff(61), kTop=Stuff(62), kSign=Stuff(63), kDeep=Stuff(64), kFlyer=Stuff(65);

/// The edge of a piece goes down as a wall, so where the land falls away the city stands in terraces.
inline void terrace(hamlet::Mesh& m, double e, double down, hamlet::Colour k);
struct Lot { double x, y, hx, hy, high; unsigned seed; };        // the middle, half sizes, how high its roof lies
struct Tint { Rgb stone, dark, warm, paint, second; };
inline Tint tint(const Land& l, const Style& s) { const Rgb rock=mix(l.rock,{.36,.33,.29},.55), sand=mix(l.soil,{.42,.34,.25},.6); return {mix(mix(rock,sand,.5),{.70,.64,.55},.62),mix(rock,{.12,.13,.15},.55),mix(sand,{.60,.40,.25},.6),s.paint,s.second}; }

/// The plots of a piece: streets split it, then lanes, then gaps, until what is left is a house.
inline std::vector<Lot> lots(unsigned piece) {
    std::vector<Lot> o; unsigned n=0; const auto q=[&](unsigned k) { return chance(piece*7919ull+k,std::uint64_t(n)*31+k); };
    const std::function<void(double,double,double,double,int,double)> split=[&](double x0, double y0, double x1, double y1, int deep, double level) {
        ++n; const double w=x1-x0, h=y1-y0, most=std::max(w,h); const double end=deep<3 ? 70 : 24+26*q(1);
        if (most<end || (deep>3 && q(2)<.10 && most<80)) { const double high=std::max(16.,level*(.86+.24*q(3))+(q(4)<.09 ? 10+24*q(5) : 0)); o.push_back({(x0+x1)/2,(y0+y1)/2,w/2,h/2,high,piece*1009u+n}); return; }
        const double gap=deep==0 ? 20 : deep==1 ? 15 : deep==2 ? 10 : deep<5 ? 3.5 : 1.2, k=.5+(q(6)-.5)*(deep<2 ? .30 : .42), next=deep<4 ? level*(.88+.24*q(7)) : level, other=deep<4 ? level*(.88+.24*q(8)) : level;
        if (w>h) { const double c=x0+w*k; split(x0,y0,c-gap/2,y1,deep+1,next); split(c+gap/2,y0,x1,y1,deep+1,other); } else { const double c=y0+h*k; split(x0,y0,x1,c-gap/2,deep+1,next); split(x0,c+gap/2,x1,y1,deep+1,other); } };
    const double e=kPiece/2-kStreet/2; split(-e,-e,e,e,0,58+14*chance(piece,3)); return o;
}
/// Walls straight up with uv in metres, and a lid.
inline void slab(Mesh& m, V c, double hx, double hy, double z0, double z1, Colour wall, Colour top, double shade0=.35, double shade1=1, double turn=0) {
    const V X{std::cos(turn),std::sin(turn),0}, Y{-std::sin(turn),std::cos(turn),0}; const auto P=[&](double x, double y, double z) { return c+X*x+Y*y+V{0,0,z}; }; const double s[4][2]{{hx,-hy},{hx,hy},{-hx,hy},{-hx,-hy}}; double u=c.x*.37+c.y*.61;
    for (int i=0;i<4;++i) { const auto &a=s[i], &b=s[(i+1)%4]; const V n=i==0 ? X : i==1 ? Y : i==2 ? X*-1. : Y*-1.; const double w=std::hypot(b[0]-a[0],b[1]-a[1]); m.lit(shade0,0,0,.3); const auto p=m.point(P(a[0],a[1],z0),n,wall,as(kStack),u,z0); m.point(P(b[0],b[1],z0),n,wall,as(kStack),u+w,z0); m.lit(shade1,0,0,.3); m.point(P(b[0],b[1],z1),n,wall,as(kStack),u+w,z1); m.point(P(a[0],a[1],z1),n,wall,as(kStack),u,z1); m.face(p,p+1,p+2,p+3); u+=w; }
    m.lit(shade1,0,0,.3); const auto p=m.point(P(-hx,-hy,z1),{0,0,1},top,as(kTop),c.x-hx,c.y-hy); m.point(P(hx,-hy,z1),{0,0,1},top,as(kTop),c.x+hx,c.y-hy); m.point(P(hx,hy,z1),{0,0,1},top,as(kTop),c.x+hx,c.y+hy); m.point(P(-hx,hy,z1),{0,0,1},top,as(kTop),c.x-hx,c.y+hy); m.face(p,p+1,p+2,p+3);
}
inline void terrace(Mesh& m, double e, double down, Colour k) { const double s[4][2]{{e,-e},{e,e},{-e,e},{-e,-e}}; for (int i=0;i<4;++i) { const auto &a=s[i], &b=s[(i+1)%4]; const V n=i==0 ? V{1,0,0} : i==1 ? V{0,1,0} : i==2 ? V{-1,0,0} : V{0,-1,0}; m.lit(.5,0,0,.3); const auto p=m.point({a[0],a[1],-down},n,k,as(kStack),0,-down); m.point({b[0],b[1],-down},n,k,as(kStack),2*e,-down); m.point({b[0],b[1],0},n,k,as(kStack),2*e,0); m.point({a[0],a[1],0},n,k,as(kStack),0,0); m.face(p,p+1,p+2,p+3); } }
/// How much sky a wall sees at a height: streets are deep.
inline double sky(double z) { return .10+.90*std::clamp((z-6)/62,0.,1.); }
/// A house of the carpet: a body in steps, and what a roof gathers in some hundred years.
inline void lotHouse(Mesh& m, const Lot& t, const Tint& c, int step) {
    const auto q=[&](unsigned k) { return chance(t.seed*977ull+11,k); }; const double tone_=.72+.55*q(1); const Rgb own=times(q(2)<.60 ? c.stone : q(2)<.80 ? c.warm : c.dark,tone_); const Colour wall=tone(own,.12+.5*q(3)*(q(2)>.84)), top=tone(times(mix(own,c.stone,.65),.95+.35*q(4)),.1); const double H=t.high, hx=t.hx, hy=t.hy, less=std::min(hx,hy);
    const bool stepped=q(5)<.6 && less>9; const double cut=stepped ? less*(.14+.20*q(6)) : 0, H1=stepped ? H*(.80+.14*q(7)) : H; slab(m,{t.x,t.y,0},hx,hy,-1,H1,wall,top,.06,sky(H1)); if (stepped) slab(m,{t.x+(q(8)-.5)*cut,t.y+(q(9)-.5)*cut,0},hx-cut,hy-cut,H1,H,wall,top,sky(H1)*.8,sky(H));
    const double rx=hx-cut, ry=hy-cut; const int n=step ? 1 : 3+int(5*q(10)*std::min(less/14,1.5)); for (int i=0;i<n;++i) { const auto r=[&](unsigned k) { return q(40+unsigned(i)*9+k); }; const double a=rx*(.10+.34*r(1)), b=ry*(.10+.34*r(2)), h=(2+9*r(3)*r(3))*(step ? 1.2 : 1); slab(m,{t.x+(rx-a)*(1.8*r(4)-.9),t.y+(ry-b)*(1.8*r(5)-.9),0},a,b,H-.2,H+h,tone(times(own,.7+.5*r(6)),.2),top,sky(H)*.7,sky(H)); }
    if (step) return; m.lit(sky(H),0,0,.3);
    // Long low rows on the roof, all one way: halls, cooling, stores.
    { const bool along=hx>hy; const int k=2+int(5*q(500)); const double l=along ? rx : ry, w=along ? ry : rx; for (int i=0;i<k;++i) { const auto r=[&](unsigned j) { return q(510+unsigned(i)*7+j); }; const double o=((i+.5)/k*2-1)*w*.88, a=l*(.25+.6*r(1)), b=w*.88/k*(.35+.45*r(2)), h=1+2.6*r(3), s=(l-a)*(1.7*r(4)-.85); slab(m,{t.x+(along ? s : o),t.y+(along ? o : s),0},along ? a : b,along ? b : a,H-.1,H+h,wall,top,.6*sky(H),sky(H)); } }
    // A rim, ducts along the roof, drums, a small dome with a gable's point, a pole.
    const double e=.55; for (int g:{-1,1}) { slab(m,{t.x+g*(hx-e),t.y,0},e,hy,H1-.1,H1+1.1,wall,top,.9*sky(H1),sky(H1)); slab(m,{t.x,t.y+g*(hy-e),0},hx-2*e,e,H1-.1,H1+1.1,wall,top,.9*sky(H1),sky(H1)); }
    if (q(20)<.7) { const bool along=hx>hy; const int k=1+int(3*q(21)); for (int i=0;i<k;++i) { const double o=(q(22+unsigned(i))-.5)*1.5, l=(along ? rx : ry)*.86; const V d=along ? V{1,0,0} : V{0,1,0}, s=along ? V{0,1,0} : V{1,0,0}; const V p=V{t.x,t.y,H+1.1}+s*(o*(along ? ry : rx)*.7); m.pipe(p-d*l,p+d*l,.55+.5*q(26+unsigned(i)),tone(times(own,.62),.35),as(kIron),5); } }
    if (q(30)<.35) { const double R=less*(.16+.16*q(31)); const V p{t.x+(q(32)-.5)*rx,t.y+(q(33)-.5)*ry,H}; m.turned(p,{0,0,1},{{R,0},{R,R*.7},{R*.86,R*1.15},{R*.45,R*1.5},{0,R*1.72}},10,top,as(kTop)); }
    if (q(34)<.20) { const double R=less*.30; m.turned({t.x,t.y,H},{0,0,1},{{R*1.5,0},{R*1.5,2.4},{R*1.15,2.4},{R*1.1,.5}},16,wall,as(kTop)); }
    if (q(35)<.22) { const double h=8+22*q(36); const V p{t.x+(q(37)-.5)*rx,t.y+(q(38)-.5)*ry,H}; m.pipe(p,p+V{0,0,h},.28,tone(c.dark,.4),as(kIron),4); m.lit(1,1,0,.3); m.block(p+V{0,0,h},{.5,.5,.5},{1.,.10,.05,1},as(kLamp),{1,0,0},{0,1,0},0); m.lit(1,0,0,.3); }
    // Signs hang on the walls over the wider streets.
    if (q(39)<.45 && H1>26) { const int g=int(q(400)*4); const double w=2.4+4*q(401), h=q(402)<.5 ? w*(2.2+2*q(403)) : w*.55, z=8+(H1-h-10)*q(404); const V N=g==0 ? V{1,0,0} : g==1 ? V{-1,0,0} : g==2 ? V{0,1,0} : V{0,-1,0}, X{-N.y,N.x,0}; const V p=V{t.x,t.y,z}+N*((g<2 ? hx : hy)+.5)+X*((g<2 ? hy : hx)*(q(405)-.5)*1.2); const Rgb hue=q(406)<.35 ? Rgb{.95,.12,.10} : q(406)<.55 ? Rgb{.10,.55,.95} : q(406)<.72 ? Rgb{.15,.85,.45} : q(406)<.88 ? Rgb{.95,.55,.12} : Rgb{.80,.20,.90}; m.lit(1,.1+.8*q(407),0,.3); m.quad(p-X*(w/2),p+X*(w/2),p+X*(w/2)+V{0,0,h},p-X*(w/2)+V{0,0,h},tone(hue,1),as(kSign)); m.lit(1,0,0,.3); }
}
template<class L> Form carpet(unsigned piece, const L& lot) {
    Form f; const auto all=lots(piece); for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; m.lit(.05,0,0,.3); const double e=kPiece/2; const auto p=m.point({-e,-e,0},{0,0,1},{.05,.05,.052,.3},as(kDeep),-e,-e); m.point({e,-e,0},{0,0,1},{.05,.05,.052,.3},as(kDeep),e,-e); m.point({e,e,0},{0,0,1},{.05,.05,.052,.3},as(kDeep),e,e); m.point({-e,e,0},{0,0,1},{.05,.05,.052,.3},as(kDeep),-e,e); m.face(p,p+1,p+2,p+3); terrace(m,e,90,{.17,.15,.13,.2}); for (const auto& t:all) lot(m,t,far); m.settle(); }
    f.high=90; f.until=kPlainFrom; f.roots=false; return f;
}
/// Sixteen pieces from afar: every quarter of a piece a block with one more on it.
inline Form coarse(const Tint& c, unsigned seed) {
    Form f; Mesh& m=f.near; const double e=kPiece*kCoarse/2; m.lit(.05,0,0,.3); const auto p=m.point({-e,-e,2},{0,0,1},{.05,.05,.052,.3},as(kDeep),-e,-e); m.point({e,-e,2},{0,0,1},{.05,.05,.052,.3},as(kDeep),e,-e); m.point({e,e,2},{0,0,1},{.05,.05,.052,.3},as(kDeep),e,e); m.point({-e,e,2},{0,0,1},{.05,.05,.052,.3},as(kDeep),-e,e); m.face(p,p+1,p+2,p+3); terrace(m,e,300,{.17,.15,.13,.2});
    for (int j=0;j<kCoarse;++j) for (int i=0;i<kCoarse;++i) { const double X=(i+.5)*kPiece-e, Y=(j+.5)*kPiece-e; for (int b=0;b<25;++b) { const auto q=[&](unsigned k) { return chance(seed*131ull+unsigned(j*4+i)*29+unsigned(b),k); }; const double w=97; const Rgb own=times(q(1)<.65 ? c.stone : q(1)<.86 ? c.warm : c.dark,.78+.45*q(2)); const double x=X+(b%5-2)*w, y=Y+(b/5-2)*w, H=47+17*q(3)+(q(11)<.09 ? 22 : 0); slab(m,{x,y,0},w/2-3-5*q(8),w/2-3-5*q(9),-1,H,tone(own,.15),tone(own,.1),.06,.8); if (q(10)<.7) slab(m,{x+34*(q(4)-.5),y+34*(q(5)-.5),0},10+17*q(6),10+17*q(7),H,H+4+11*q(8),tone(times(own,.9),.15),tone(own,.1),.6,1); } }
    m.settle(); f.high=90; f.until=1e9; f.roots=false; return f;
}

// ----- what stands over the carpet ------------------------------------------------------------------------------------------------------------------------------
/// Any closed line drawn up through levels: size x, size y against the base, height; uv in metres.
struct Rung { double k, z, turn=0; };
template<class R> inline void rise(Mesh& m, V at, const R& line, int sides, const std::vector<Rung>& l, Colour k, Stuff s=kStack, bool lid=true, bool flat=false) {
    double round=0; std::array<double,2> last=line(0); for (int i=1;i<=sides;++i) { const auto e=line(double(i)/sides); round+=std::hypot(e[0]-last[0],e[1]-last[1]); last=e; }
    const auto P=[&](int i, const Rung& r) { const auto e=line(double(i%sides)/sides); const double c=std::cos(r.turn), q=std::sin(r.turn); return at+V{(e[0]*c-e[1]*q)*r.k,(e[0]*q+e[1]*c)*r.k,r.z}; };
    for (std::size_t j=0;j+1<l.size();++j) for (int i=0;i<sides;++i) { const V a=P(i,l[j]), b=P(i+1,l[j]), c=P(i+1,l[j+1]), d=P(i,l[j+1]); V n=cross(b-a,d-a); if (dot(n,n)<1e-9) n=cross(c-b,d-b); if (dot(n,n)<1e-9) continue; n=unit(n); const auto soft=[&](V p, double z) { if (flat) return n; V o=p-V{at.x,at.y,p.z}; if (dot(o,o)<1e-6) return n; o=unit(o); return unit(V{o.x,o.y,0}*std::sqrt(std::max(1-n.z*n.z,0.))+V{0,0,n.z}+n*.25*(z>=0 ? 1 : 1)); };
        const double u0=round*i/sides, u1=round*(i+1)/sides; m.lit(std::min(1.,sky(at.z+l[j].z)+.05),0,0,.3); const auto p=m.point(a,soft(a,0),k,as(s),u0,l[j].z); m.point(b,soft(b,0),k,as(s),u1,l[j].z); m.lit(std::min(1.,sky(at.z+l[j+1].z)+.05),0,0,.3); m.point(c,soft(c,1),k,as(s),u1,l[j+1].z); m.point(d,soft(d,1),k,as(s),u0,l[j+1].z); m.face(p,p+1,p+2,p+3); }
    if (lid) { const auto& r=l.back(); m.lit(1,0,0,.3); const auto c=m.point(at+V{0,0,r.z},{0,0,1},k,as(kTop),at.x,at.y); for (int i=0;i<=sides;++i) { const V p=P(i,r); m.point(p,{0,0,1},k,as(kTop),p.x,p.y); if (i) m.index.insert(m.index.end(),{c,c+std::uint32_t(i),c+std::uint32_t(i)+1}); } }
}
inline auto ellipse(double a, double b) { return [=](double t) { return std::array<double,2>{a*std::cos(2*kPi*t),b*std::sin(2*kPi*t)}; }; }
/// A square with cut corners and a groove down each side; for sides=16.
inline auto carved(double a, double b, double cut, double groove) { return [=](double t) { const int i=int(t*16+.5)%16; const double x=a, y=b, c=cut, g=groove; const double p[16][2]{{x,-y+c},{x,-y*.22},{x-g,-y*.22},{x-g,y*.22},{x,y*.22},{x,y-c},{x-c,y},{x*.3,y},{-x+c,y},{-x,y-c},{-x,y*.22},{-x+g,y*.22},{-x+g,-y*.22},{-x,-y*.22},{-x,-y+c},{x-c,-y}}; return std::array<double,2>{p[i][0],p[i][1]}; }; }
/// The painted frieze of the old houses, a band of lozenges, now of light.
inline void frieze(Mesh& m, V at, double r, double z, double h, int n, const Tint& c) { for (int i=0;i<n;++i) { const double a=2*kPi*(i+.5)/n, w=kPi*r/n*.5; const V N{std::cos(a),std::sin(a),0}, X{-N.y,N.x,0}, o=at+N*(r+.4)+V{0,0,z}; m.lit(1,1,0,.3); m.quad(o-V{0,0,h},o+X*w,o+V{0,0,h},o-X*w,tone(i%2 ? c.paint : Rgb{.85,.80,.70},.8),i%2 ? as(kPaint) : as(kGlow)); m.lit(1,0,0,.3); } }
inline void spike(Mesh& m, V at, double h, double r, const Tint& c, bool fine) { m.pipe(at,at+V{0,0,h*.62},r,tone(c.dark,.5),as(kIron),fine ? 7 : 3); m.pipe(at+V{0,0,h*.62},at+V{0,0,h},r*.42,tone(c.dark,.5),as(kIron),fine ? 5 : 3); m.lit(1,1,0,.3); m.block(at+V{0,0,h},{r*.9,r*.9,r*.9},{1.,.10,.05,1},as(kLamp),{1,0,0},{0,1,0},0); m.lit(1,0,0,.3); }
inline constexpr int kRises=7;      // 0 stepped, with fins; 1 a needle on a wide skirt; 2 a bundle; 3 a gable a thousand metres high; 4 two joined by bridges; 5 a stem with bowls; 6 a massif of terraces
inline Form riseOver(const Tint& c, int kind, unsigned seed) {
    Form f; const auto q=[&](unsigned k) { return chance(seed*811ull+unsigned(kind)*31+7,k); }; const Rgb own=times(q(1)<.5 ? c.stone : q(1)<.75 ? c.warm : mix(c.dark,c.stone,.45),1.02+.30*q(2)); const Colour a=tone(own,.25), b=tone(times(own,.72),.4), g=tone(mix(c.dark,own,.25),.6);
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const bool fine=!far; const auto n=[&](int x, int y) { return fine ? x : y; }; m.lit(1,0,0,.3);
        if (kind==0) { const double H=560+300*q(3), R=46; f.high=H; std::vector<Rung> l{{1.45,-1},{1.45,H*.16},{1.18,H*.165},{1.18,H*.42},{1.0,H*.425},{1.0,H*.70},{.78,H*.705},{.78,H*.88},{.52,H*.885},{.46,H}}; rise(m,{},carved(R,R*.8,9,6),16,l,a,kStack,true,true);
            for (int i=0;i<4;++i) { const double x=(i&1 ? 1 : -1)*R*1.12, y=(i&2 ? 1 : -1)*R*.92, h=H*(.52+.36*q(unsigned(10+i))); rise(m,{x,y,0},carved(9,13,3,2),16,{{1.2,-1},{1.2,h*.5},{1,h*.51},{1,h*.94},{.4,h}},b,kStack,true,true); } if (fine) for (double z:{.425,.705}) frieze(m,{},R*1.02,H*z+7,2.4,40,c); spike(m,{0,0,H},H*.24,2.4,c,fine); }
        else if (kind==1) { const double H=780+420*q(3), R=34; f.high=H; std::vector<Rung> l{{4.6,-1},{4.6,46}}; for (int i=0;i<=n(9,3);++i) { const double t=double(i)/n(9,3); l.push_back({1.15+3.2*std::pow(1-t,2.6),52+H*.26*t}); } for (int i=1;i<=n(8,3);++i) { const double t=double(i)/n(8,3); l.push_back({1.15*(1-.86*std::pow(t,1.35)),52+H*(.26+.72*t)}); } rise(m,{},ellipse(R,R*.72),n(28,10),l,a); rise(m,{0,R*.55,0},ellipse(7,16),n(12,6),{{1.6,60},{1.3,H*.45},{1,H*.80},{.1,H*.93}},g); if (fine) for (int i=0;i<3;++i) rise(m,{},ellipse(R,R*.72),28,{{3.9-.9*i,60.+20*i*(1+i*.4)},{4.1-.9*i,64.+20*i*(1+i*.4)},{3.9-.9*i,67.+20*i*(1+i*.4)}},b,kTop,false); spike(m,{0,0,H*1.02+30},H*.2,1.6,c,fine); }
        else if (kind==2) { const double H=520+260*q(3); f.high=H; const int k=7; for (int i=0;i<k;++i) { const double t=i ? 2*kPi*i/(k-1) : 0, d=i ? 34 : 0, h=H*(i ? .55+.38*q(unsigned(20+i)) : 1), r=i ? 17+4*q(unsigned(30+i)) : 25; std::vector<Rung> l{{1.12,-1},{1.12,h*.30},{1,h*.31},{1,h*.90}}; for (int j=1;j<=n(5,2);++j) { const double w=double(j)/n(5,2); l.push_back({std::sqrt(std::max(1-w*w,.0004)),h*.90+r*2.1*w}); } rise(m,{d*std::cos(t),d*std::sin(t),0},ellipse(r,r),n(20,8),l,i%3==1 ? g : i%2 ? b : a,kStack,false); if (fine) frieze(m,{d*std::cos(t),d*std::sin(t),0},r*1.01,h*.86,1.8,26,c); } spike(m,{0,0,H*.90+50},H*.22,1.8,c,fine); }
        else if (kind==3) { const double H=620+260*q(3), W=74, D=27; f.high=H; const double p=.66; std::vector<Rung> none; const auto side=[&](double z) { return z<H*p ? 1. : std::pow(std::max(1-(z-H*p)/(H*(1-p)),0.),.62); }; const int nz=n(18,7); const auto at=[&](double s, double z, double y) { return V{y,s*W*side(z),z}; }; for (int j=0;j<nz;++j) { const auto Z=[&](int i) { return i<=nz/3 ? H*p*i/(nz/3) : H*p+H*(1-p)*(i-nz/3)/(nz-nz/3); }; const double z0=j ? Z(j) : -1, z1=Z(j+1), w0=W*side(z0), w1=std::max(W*side(z1),.05); for (int s:{-1,1}) { const double e=.62; for (int h=0;h<2;++h) { const double i0=h ? w0*e : 0, i1=h ? w1*e : 0, o0=h ? w0 : w0*e, o1=h ? w1 : w1*e, x=s*(h ? D : D*.55); V P[4]{{x,-o0*s,z0},{x,-i0*s,z0},{x,-i1*s,z1},{x,-o1*s,z1}}, Q[4]{{x,i0*s,z0},{x,o0*s,z0},{x,o1*s,z1},{x,i1*s,z1}}; for (auto* v:{P,Q}) { const auto r=m.point(v[0],{double(s),0,0},h ? a : g,as(kStack),v[0].y*s,z0); m.point(v[1],{double(s),0,0},h ? a : g,as(kStack),v[1].y*s,z0); m.point(v[2],{double(s),0,0},h ? a : g,as(kStack),v[2].y*s,z1); m.point(v[3],{double(s),0,0},h ? a : g,as(kStack),v[3].y*s,z1); m.face(r,r+1,r+2,r+3); } }
                    const auto wall=[&](V A, V B, V E, V F, double u) { V n=unit(cross(B-A,F-A)); if (n.y*s<0 && std::fabs(n.y)>.5 && A.y*s>w0*.9) n=n*-1.; const auto r=m.point(A,n,b,as(kStack),0,z0); m.point(B,n,b,as(kStack),u,z0); m.point(E,n,b,as(kStack),u,z1); m.point(F,n,b,as(kStack),0,z1); m.face(r,r+1,r+2,r+3); }; wall({D,s*w0,z0},{-D,s*w0,z0},{-D,s*w1,z1},{D,s*w1,z1},2*D); wall({s*D*.55,-w0*e,z0},{s*D,-w0*e,z0},{s*D,-w1*e,z1},{s*D*.55,-w1*e,z1},D*.45); wall({s*D,w0*e,z0},{s*D*.55,w0*e,z0},{s*D*.55,w1*e,z1},{s*D,w1*e,z1},D*.45); } }
            (void)at; if (fine) for (int j=0;j<9;++j) slab(m,{0,0,0},D*.86,W*.55*side(H*(.10+.09*j)),H*(.10+.09*j),H*(.10+.09*j)+5,b,b); for (int s:{-1,1}) rise(m,{0,s*(W+16.),0},ellipse(14,11),n(16,6),{{1.2,-1},{1.2,H*.3},{1,H*.31},{1,H*.46},{.72,H*.50},{.1,H*.56}},b); }
        else if (kind==4) { const double H=640+260*q(3); f.high=H; for (int s:{-1,1}) { const double h=s>0 ? H : H*.80; rise(m,{0,s*46.,0},carved(27,21,6,4),16,{{1.35,-1},{1.35,h*.12},{1.1,h*.125},{1,h*.55},{.86,h*.555},{.80,h*.92},{.45,h}},s>0 ? a : g,kStack,true,true); spike(m,{0,s*46.,h},h*.15,1.8,c,fine); } for (int j=0;j<4;++j) { const double z=H*(.20+.16*j); slab(m,{0,0,0},11,30,z,z+9,b,b,.9,1); if (fine) for (int s:{-1,1}) m.pipe({0,s*26.,z-34},{0,s*4.,z},1.3,b,as(kIron),6); } }
        else if (kind==5) { const double H=430+300*q(3), R=19; f.high=H; rise(m,{},ellipse(R,R),n(22,8),{{2.2,-1},{2.0,30},{1.15,90},{1,H*.5},{.86,H}},g,kStack,false); const int k=3; for (int j=0;j<k;++j) { const double z=H*(.46+.24*j), r=78-19*j+22*q(unsigned(40+j)); rise(m,{},ellipse(r,r),n(40,12),{{.24,z-24},{.62,z-13},{.93,z-3},{1,z+2},{1,z+7},{.94,z+12},{.60,z+22},{.22,z+29}},j%2 ? b : a,kStack,true); m.lit(1,1,0,.3); if (fine) rise(m,{},ellipse(r,r),40,{{1.004,z+2.6},{1.006,z+4.6}},{1,.74,.42,1},kGlow,false); m.lit(1,0,0,.3); } spike(m,{0,0,H},H*.30,2,c,fine); }
        else { f.high=520; const int k=n(26,14); for (int i=0;i<k;++i) { const double t=i*2.39996, d=150*std::sqrt((i+.4)/26.), h=(470*std::pow(1-d/175,1.5)+70)*(.75+.5*q(unsigned(50+i))), r=20+13*q(unsigned(80+i)); const V p{d*std::cos(t),d*std::sin(t),0}; rise(m,p,carved(r,r*(.7+.5*q(unsigned(110+i))),r*.22,r*.12),16,{{1.15,-1},{1.15,h*.42},{1,h*.43},{1,h*.80},{.7,h*.805},{.66,h}},i%4==1 ? g : i%3 ? a : b,kStack,true,true); if (i%5==0) spike(m,{p.x,p.y,h},60,1.4,c,fine); } }
        // A few great signs down the walls, over the streets.
        for (int i=0;i<3;++i) { const double a=kPi/2*int(4*q(unsigned(700+i))), z=f.high*(.10+.30*q(unsigned(710+i))), h=40+60*q(unsigned(720+i)), w=8+7*q(unsigned(730+i)), out=(kind==0 ? 66 : kind==1 ? 48 : kind==2 ? 58 : kind==3 ? 92 : kind==4 ? 70 : kind==5 ? 34 : 120); if (kind==1 && z<f.high*.24) continue; const V N{std::cos(a),std::sin(a),0}, X{-N.y,N.x,0}, p=N*out+V{0,0,z}; const Rgb hue=i==0 ? Rgb{.95,.14,.10} : q(unsigned(740+i))<.5 ? Rgb{.12,.60,.95} : Rgb{.95,.62,.20}; m.lit(1,.1+.8*q(unsigned(750+i)),0,.3); m.quad(p,p+N*w,p+N*w+V{0,0,h},p+V{0,0,h},tone(hue,1),as(kSign)); m.quad(p+N*w-X*.8,p-X*.8,p-X*.8+V{0,0,h},p+N*w-X*.8+V{0,0,h},tone(hue,1),as(kSign)); m.lit(1,0,0,.3); for (double g:{.1,.9}) m.block(p+N*(w/2-4)+V{0,0,h*g},{w/2+5,.5,.5},g>.5 ? b : b,as(kIron),N,X,0); }
        m.settle(); }
    f.walls={{{0,0,f.high*.4},{40,0,f.high*.4}}}; f.until=1700; f.roots=false; f.least=2; return f;
}
inline auto leaves(double r, int n, double deep) { return [=](double t) { const double a=2*kPi*t, k=r*(1-deep*std::pow(std::fabs(std::cos(a*n/2)),6)); return std::array<double,2>{k*std::cos(a),k*std::sin(a)}; }; }
inline constexpr int kLows=3;       // 0 a dome of twelve leaves; 1 a round court; 2 a bowl open to the sky, with a garden in it
inline Form lowOver(const Tint& c, int kind, unsigned seed) {
    Form f; const auto q=[&](unsigned k) { return chance(seed*811ull+unsigned(kind)*37+5,k); }; const Colour a=tone(times(c.stone,1.12),.35), b=tone(times(c.stone,.78),.3), g=tone(c.dark,.6);
    for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const bool fine=!far; const auto n=[&](int x, int y) { return fine ? x : y; }; m.lit(1,0,0,.3);
        const auto light=[&](double r, double z) { if (!fine) return; m.lit(1,1,0,.3); rise(m,{},ellipse(r,r),72,{{1.002,z},{1.003,z+2}},{1,.74,.42,1},kGlow,false); m.lit(1,0,0,.3); };
        if (kind==0) { const double R=205; f.high=210; rise(m,{},ellipse(R,R),n(72,24),{{1,-1},{1,70},{1.04,75},{1.04,82},{.95,85},{.95,92}},b,kStack,false); std::vector<Rung> l; for (int i=0;i<=n(12,4);++i) { const double u=double(i)/n(12,4); l.push_back({.90*std::pow(std::max(1-std::pow(u,1.9),0.),.62)+.10*(1-u)*0+.08,92+112*u}); } rise(m,{},leaves(R,12,.075),n(96,24),l,a,kTop); rise(m,{},ellipse(R*.10,R*.10),n(20,8),{{1,196},{1,222},{.7,232},{.05,252}},g); if (fine) for (int i=0;i<12;++i) { const double t=2*kPi*i/12; const V o{std::cos(t),std::sin(t),0}; rise(m,o*(R*1.05),ellipse(9,9),12,{{1.2,-1},{1,60},{1,104},{.6,116},{.04,132}},b); } light(R*1.04,77); frieze(m,{},R*.95,88,2.4,fine ? 96 : 0,c); }
        else if (kind==1) { const double R=105; f.high=110; rise(m,{},ellipse(R,R),n(56,20),{{1,-1},{1,86},{.97,90},{.97,97},{.70,97},{.68,92},{.68,70}},a,kStack,false); rise(m,{},ellipse(R,R),n(56,20),{{.68,71},{.0,70}},tone(mix(c.warm,{.10,.16,.06},.6)),kTop,false); if (fine) for (int i=0;i<14;++i) { const double t=2*kPi*i/14; rise(m,{R*.83*std::cos(t),R*.83*std::sin(t),0},ellipse(6,6),10,{{1,96},{1,104},{.7,109},{.05,113}},b); } light(R*.975,93); }
        else { const double R=215; f.high=250; std::vector<Rung> l{{.62,-1},{.58,40},{.56,90}}; for (int i=1;i<=n(9,4);++i) { const double u=double(i)/n(9,4); l.push_back({.56+.44*std::pow(u,1.7),90+120*u}); } l.push_back({1.03,214}); l.push_back({1.03,222}); l.push_back({.98,224}); rise(m,{},leaves(R,16,.05),n(96,24),l,a,kStack,false); std::vector<Rung> in; for (int i=0;i<=n(8,3);++i) { const double u=double(i)/n(8,3); in.push_back({.98-.52*u,224-64*std::pow(u,.7)}); } rise(m,{},leaves(R,16,.05),n(96,24),in,b,kTop,false); rise(m,{},ellipse(R,R),n(40,16),{{.47,160},{0,161}},tone(mix(c.warm,{.06,.13,.05},.75)),kTurf,false); rise(m,{},ellipse(14,14),n(16,7),{{1.3,158},{1,200},{.8,262},{.05,300}},g); if (fine) for (int i=0;i<16;++i) { const double t=2*kPi*(i+.5)/16; const V o{std::cos(t),std::sin(t),0}; m.pipe(o*(R*.80)+V{0,0,-1},o*(R*.96)+V{0,0,188},4.2,g,as(kIron),7); } light(R*1.03,217); }
        m.settle(); }
    f.until=1900; f.roots=false; f.least=2; f.walls={{{0,0,f.high*.4},{kind==1 ? 100. : kind==2 ? 125. : 200.,0,f.high*.4}}}; return f;
}
/// A deck held out from a tower on a bracket: craft land there. x: outwards.
inline Form perch(const Tint& c) {
    Form f; for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const bool fine=!far; m.lit(1,0,0,.3); const Colour a=tone(times(c.stone,.8),.35), g=tone(c.dark,.5); const double R=46; rise(m,{70,0,0},ellipse(R,R*.82),fine ? 44 : 14,{{.5,-15},{.94,-6},{1,-4},{1,0},{.98,1.2},{.97,1.2},{.965,.1}},g,kStack,false); rise(m,{70,0,0},ellipse(R,R*.82),fine ? 44 : 14,{{.966,0},{.0,.1}},a,kDeck,false); slab(m,{12,0,0},24,9,-8,0,g,a,.8,1); m.pipe({-6,0,-64},{58,0,-10},3.2,g,as(kIron),fine ? 9 : 4);
        if (fine) { for (int i=0;i<18;++i) { const double t=2*kPi*i/18; m.lit(1,1,0,.3); m.block({70+R*.985*std::cos(t),R*.82*.985*std::sin(t),1.5},{.35,2.6,.22},{1.,.06,.04,1},as(kLamp),{std::cos(t),std::sin(t)*.9,0},{-std::sin(t),std::cos(t),0},0); } m.lit(1,0,0,.3); rise(m,{34,17,0},ellipse(9,9),20,{{1,-2},{1,5},{.8,9},{.4,12},{.05,13}},a,kStack,false); } m.settle(); }
    f.high=14; f.until=900; f.roots=false; f.least=3; return f;
}
/// Craft one behind another, moved along x by the shader: uv.x: where along the lane one belongs, uv.y: how long the lane is.
inline Form lane(const Tint& c, unsigned seed) {
    Form f; const double L=kPiece*2; for (int far=0;far<2;++far) { Mesh& m=far ? f.far : f.near; const bool fine=!far; const int n=26; m.lit(1,0,0,.3); for (int i=0;i<n;++i) { const auto q=[&](unsigned k) { return chance(seed*733ull+unsigned(i)*19,k); }; if (q(1)<.22) continue; const double x=L*((i+.6*q(2))/n-.5), y=5*(q(3)-.5), z=5*(q(4)-.5), l=(q(5)<.15 ? 9 : 3.6)*(1+.5*q(6)), w=l*.36, h=l*.22; const auto from=m.points.size(); const Colour k=tone(q(7)<.5 ? times(c.dark,.8) : q(7)<.8 ? c.stone : c.paint,.6);
            // A hull with a pointed nose, a cabin, two pods.
            const V nose{x+l,y,z-h*.2}, tail{x-l,y,z}; const V A{x+l*.1,y-w,z}, B{x+l*.1,y+w,z}, T{x-l*.1,y,z+h}, D{x,y,z-h*.7}; const auto tri=[&](V p, V r, V s) { const V N=unit(cross(r-p,s-p)); const auto g=m.point(p,N,k,as(kFlyer),0,0); m.point(r,N,k,as(kFlyer),0,0); m.point(s,N,k,as(kFlyer),0,0); m.index.insert(m.index.end(),{g,g+1,g+2}); }; tri(nose,B,T); tri(nose,T,A); tri(tail,T,B); tri(tail,A,T); tri(nose,D,B); tri(nose,A,D); tri(tail,B,D); tri(tail,D,A);
            if (fine) for (int g:{-1,1}) { m.block({x-l*.55,y+g*w*.95,z-h*.1},{l*.34,w*.16,h*.24},k,as(kFlyer),{1,0,0},{0,1,0},0); }
            for (std::size_t j=from;j<m.points.size();++j) { m.points[j].u=float(x); m.points[j].v=float((m.points[j].x-x)/l); } }
        m.settle(); } f.high=20; f.until=500; f.roots=false; f.least=2; return f;
}

/// kind: 0 a piece, 1 a coarse one, 2 a rise, 3 something low and wide, 4 a perch, 5 a lane. ax, ay: the middle of the coarse piece it belongs to.
struct Stand { int kind; unsigned own; double x, y, turn, scale, high, ax, ay; };
inline void city(double far, unsigned seed, const std::function<void(const Stand&)>& put) {
    const double wide=kPiece*kCoarse; const int n=int(far/wide)+1; const auto q=[&](int i, int j, unsigned k) { return chance((std::uint64_t(unsigned(i+4096))<<20^std::uint64_t(unsigned(j+4096)))*2654435761ull+seed,k); };
    for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) { const double ax=i*wide, ay=j*wide; if (std::hypot(ax,ay)>far+wide*.5) continue; put({1,unsigned(q(i,j,900)*2),ax,ay,kPi/2*int(q(i,j,901)*4),1,0,ax,ay});
        for (int b=0;b<kCoarse;++b) for (int a=0;a<kCoarse;++a) { const int I=i*kCoarse+a, J=j*kCoarse+b; const double x=ax+(a-(kCoarse-1)*.5)*kPiece, y=ay+(b-(kCoarse-1)*.5)*kPiece; const auto r=[&](unsigned k) { return q(I+20000,J+20000,k); }; put({0,unsigned(r(1)*kPieces),x,y,kPi/2*int(r(2)*4),1,0,ax,ay});
            // Towers come in groups, and where there are groups they are high; between them there is open sky.
            const double crowd=std::clamp(.5+.62*std::sin(x*.00135+seed)*std::cos(y*.00117+seed*.7)+.30*std::sin(x*.00052-y*.00061+seed*1.3),0.,1.); if (r(3)<.03+.60*std::pow(crowd,2.8)) { const int m=1+int(3.2*crowd*r(4)); for (int t=0;t<m;++t) { const double X=x+330*(r(unsigned(10+t))-.5), Y=y+330*(r(unsigned(20+t))-.5), k=(.50+.55*crowd)*(.75+.65*r(unsigned(30+t))); const int kind=int(r(unsigned(40+t))*kRises); const double turn=kPi/2*int(r(unsigned(50+t))*4); put({2,unsigned(kind*2)+(r(unsigned(60+t))<.5),X,Y,turn,k,0,ax,ay}); if (r(unsigned(70+t))<.45 && kind!=1 && kind!=5) put({4,0,X+std::cos(turn)*38*k,Y+std::sin(turn)*38*k,turn,.8+.5*r(unsigned(80+t)),(170+230*r(unsigned(90+t)))*k,ax,ay}); } }
            else if (r(5)<.075) put({3,unsigned(r(6)*r(6)*kLows+(r(7)<.4))%kLows,x,y,kPi/2*int(r(8)*4),.75+.4*r(9),0,ax,ay});
            if (std::hypot(x,y)<9000) for (int e=0;e<2;++e) if (r(unsigned(100+e))<.30) put({5,unsigned(r(unsigned(110+e))*3),x+(e ? kPiece/2 : 0),y+(e ? 0 : kPiece/2),kPi/2*e+(r(unsigned(130+e))<.5 ? kPi : 0),1,130+70*std::floor(6*r(unsigned(120+e))),ax,ay}); } }
}
} // namespace genesis::world::abode

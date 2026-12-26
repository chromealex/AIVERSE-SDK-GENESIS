#pragma once
// GENESIS, bodies of those who live in the water of an invented planet: from a few numbers to a mesh and its two pictures, in the form the
// under-water layer takes (the head of tools/blender/sea.py tells it). No file and no renderer here.
//
// Water carries the weight, so gravity shapes these bodies little; what does is how they move, how much light there is and how cold it is.
// Metres, nose at +x, y up, z to the side. Parts, as the shader of the layer moves them: 0 body, 1 side fin, 2 arm or leg, 3 eye, 4 light, 8 an eye the shader draws (CreatureEye.h), 9 the inside of a mouth
// organ, 5 clear bell, 6 thin fin, 10 rowing plates of a comb jelly.
#include "Creature.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace aiverse::genesis::waters {
using creature::V;
constexpr double kPi=creature::kPi;

enum class Form { fish, eel, whale, ray, jelly, walker, squid, swimmer, flower, tubes, turtle, urchin, puffer, wings, ribbon, screw, chain, strider, glider, comb };       // swimmer: a long neck and paddles; turtle, urchin, puffer: SeaArmour.h; from wings on: the ways of Swimming.h
enum class Coat { plain, stripes, bands, spots, net };
struct Shape {
    Form form=Form::fish; std::uint64_t seed=1; double length=.3, deep=.3, wide=.15;            // metres; shares of the length
    double fork=.5, dorsal=.5, jaw=0, eye=.05, lure=0; int fins=1, arms=8;                      // fork 0: a round tail; jaw: how far a mouth full of teeth opens; fins: pairs of paddles; eye: share of the depth
    Coat coat=Coat::plain; V back, belly, mark, accent; double gloss=.5; int organs=0;          // organs: lights along each side
};
/// bin: what the layer reads; colour and relief: width x height, four bytes a pixel.
struct Model { std::vector<std::uint8_t> bin, colour, relief; int width=0, height=0; double half=0; };

namespace detail {
inline double step(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
struct Dice { std::uint64_t s; double operator()() { s+=0x9e3779b97f4a7c15ull; std::uint64_t z=s; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; } double in(double a, double b) { return a+(b-a)*(*this)(); } };
inline double grain(int x, int y, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^s*0xcb1ab31fu; h^=h>>13; h*=0x5bd1e995u; h^=h>>15; return h/4294967295.; }
inline double noise(double x, double y, std::uint32_t s) { const int i=int(std::floor(x)), j=int(std::floor(y)); double u=x-i, v=y-j; u=u*u*(3-2*u); v=v*v*(3-2*v); return mix(mix(grain(i,j,s),grain(i+1,j,s),u),mix(grain(i,j+1,s),grain(i+1,j+1,s),u),v); }
inline double cloud(double x, double y, std::uint32_t s) { return (noise(x,y,s)+.5*noise(x*2.1,y*2.1,s+1)+.25*noise(x*4.3,y*4.3,s+2))/1.75; }

struct Point { V p, n; double flex=0; int part=0; double u=0, v=0; };
struct Mesh {
    std::vector<Point> points; std::vector<std::uint16_t> faces; double fine=1;
    int many(int n, int least=3) const { return std::max(least,int(std::lround(n*fine))); }
    /// at(a, b): a, b 0..1; ring: b goes round and ends where it began.
    template<class At> void sheet(int rows, int cols, bool ring, const At& at) {
        const int first=int(points.size()), n=ring ? cols : cols+1; if (first+(rows+1)*n>65000) return;
        for (int i=0;i<=rows;++i) for (int j=0;j<n;++j) points.push_back(at(double(i)/rows,double(j)/cols));
        for (int i=0;i<rows;++i) for (int j=0;j<cols;++j) { const int a=first+i*n+j, b=first+i*n+(j+1)%n, c=a+n, d=b+n;
            for (int k:{a,c,b,b,c,d}) faces.push_back(std::uint16_t(k)); }
        for (std::size_t k=faces.size()-std::size_t(rows*cols*6);k<faces.size();k+=3) { auto &a=points[faces[k]], &b=points[faces[k+1]], &c=points[faces[k+2]]; const V m=cross(b.p-a.p,c.p-a.p); a.n=a.n+m; b.n=b.n+m; c.n=c.n+m; }
    }
    /// bend: of a light, where it sits: 1 the bait on a rod, below that the share of the row it is one of; Undersea.h lets it shine by that.
    void ball(V o, double r, int part, double u, double v, double spread, int n=8, double bend=0) { sheet(many(n,4),many(n*2,6),true,[&](double a, double b) { const double t=a*kPi, q=b*2*kPi; const V d{std::sin(t)*std::cos(q),std::sin(t)*std::sin(q),std::cos(t)}; const double c=1-std::fabs(d.z); return Point{o+d*r,{},bend,part,u+d.x*spread*(c>.0 ? 1 : 1),v-d.y*spread*2}; }); }
    /// A round limb along a curve. from, to: its bend shares; it is painted from the strip of the fins.
    template<class Way, class Thick> void limb(const Way& way, const Thick& thick, int part, double bend, int rows, int round, double shade=.2) {
        sheet(many(rows,3),many(round,3),true,[&](double a, double b) { const V p=way(a), d=creature::unit(way(std::min(a+.02,1.))-way(std::max(a-.02,0.))), u=creature::unit(cross(d,std::fabs(d.y)<.9 ? V{0,1,0} : V{1,0,0})), w=cross(d,u); const double q=b*2*kPi, r=thick(a);
            return Point{p+u*(std::cos(q)*r)+w*(std::sin(q)*r),{},a*bend,part,.02+.56*a,.72+.24*(shade+.6*std::fabs(b*2-1))}; }); }
};
/// Where on the picture: body above (nose to tail, back to belly), fins below left (root to edge up and down), eye and light below right.
constexpr double kFleshU=.87, kFleshV=.70;       // the inside of a mouth: from the lips to the throat, .12 across
constexpr double kBody=.66, kEyeU=.72, kEyeV=.84, kGlowU=.93, kGlowV=.84;
struct Body { Shape s; Dice dice{1}; double peak=.35, tail=.1, face=.5, wave=0;
    explicit Body(const Shape& q) : s(q), dice{q.seed} { peak=dice.in(.26,.42); tail=dice.in(.07,.13); face=dice.in(.42,.62); wave=dice.in(0,1);
        if (s.form==Form::eel) { peak=.12; tail=.25; } if (s.form==Form::whale) { peak=dice.in(.28,.40); tail=.11; face=.5; } if (s.form==Form::squid) { peak=.55; tail=.62; face=.75; } if (s.form==Form::screw) { peak=.14; tail=.12; } if (s.form==Form::wings) { peak=.44; tail=.10; } if (s.form==Form::ribbon) { peak=.40; tail=.22; face=.45; } if (s.form==Form::glider) { peak=.30; tail=.14; } if (s.jaw>0) { peak*=.8; face=.40; } }
    /// Share of the greatest half height at a share of the way from the nose.
    double line(double t) const {
        if (s.form==Form::swimmer) { const double neck=mix(.20,1,step(.30,.55,t)), head=.17+.16*std::exp(-std::pow((t-.055)/.05,2)); return t<.02 ? std::sqrt(t/.02)*.24 : t<.30 ? head*mix(1,1.15,t/.3) : mix(neck,.06,step(.62,1,t)); }
        if (t<peak) return std::pow(std::max(0.,1-std::pow(1-t/peak,2.1)),face); return mix(tail,1,.5+.5*std::cos(kPi*std::pow((t-peak)/(1-peak),s.form==Form::eel || s.form==Form::screw ? 1.6 : .92))); }
    double span() const { return s.form==Form::fish || s.form==Form::whale || s.form==Form::puffer ? .84 : 1; }         // of the length without the tail fin
    double x(double t) const { return s.length*(.5-t*span()); }
    double high(double t) const { return s.length*s.deep*.5*line(t); }
    double broad(double t) const { return s.length*s.wide*.5*line(t)*mix(1,s.form==Form::fish ? .45 : .8,step(.45,1,t)); }
    double lift(double t) const { return s.form==Form::swimmer ? s.length*.10*step(.42,.05,t) : 0; }
    /// The mouth: how far back it goes, where its line runs at a place (share of the way from back to belly), how far the lower jaw hangs, radians.
    double corner() const { return s.form==Form::screw ? .04 : s.form==Form::swimmer || s.form>=Form::wings ? .062 : s.jaw>0 ? .15 : s.form==Form::whale ? .16 : .06; }
    double lip(double t) const { return .60+.35*std::max(0.,t-.01); }
    double gape() const { return s.jaw>0 ? std::min(.70,.16+.30*s.jaw) : s.form==Form::swimmer ? .30 : s.form==Form::whale ? .045 : .16; }
    V skin(double t, double around) const { const double c=std::cos(around), q=std::sin(around); return {x(t),lift(t)+high(t)*c,broad(t)*(q<0 ? -1 : 1)*std::pow(std::fabs(q),.9)}; }
};
inline void fin(Mesh& m, int rows, int cols, int part, double bend, const std::function<V(double,double)>& at) { m.sheet(m.many(rows),m.many(cols),false,[&](double a, double b) { return Point{at(a,b),{},b*bend,part,.02+.56*a,.70+.27*b}; }); }
/// A paddle or a wing to one side: from a place on the body, so long, so broad, swept back.
inline void paddle(Mesh& m, V from, double long_, double broad, double sweep, double droop, int side, int part) {
    // Two faces with a little room between them: a paddle is not a leaf.
    for (int f:{1,-1}) m.sheet(m.many(10),m.many(8),false,[&](double a, double b) { const double w=broad*(std::pow(1-b,.42)*(.55+.45*std::sin(std::min(1.,b*2.2)*kPi/2))+.02), x=(.5-a)*w-sweep*long_*b*b; return Point{from+V{x,-droop*long_*b+f*broad*.07*std::sin(a*kPi)*(1-b),side*long_*b},{},b,part,.02+.56*a,.70+.27*b}; }); }
/// The flipper of what breathes air: an arm inside a glove. Thick where the arm is, broadest at the wrist, from there the bones of the fingers under the skin and
/// the web drawn in between them at the rear edge; a round front edge with knuckles, a thin rear one.
inline void flipper(Mesh& m, V from, double long_, double broad, double sweep, double droop, int side, int part) {
    const auto hill=[](double x, double at, double wide) { return std::exp(-std::pow((x-at)/wide,2)); };
    m.sheet(m.many(12,6),m.many(14,6),true,[&](double a, double b) { const double turn=(side>0 ? -2 : 2)*kPi*b, c=std::cos(turn), s=std::sin(turn), q=.5-.5*c;      // q: 0 at the front edge, 1 at the rear one
        const double hand=step(.26,.46,a), w=broad*(mix(.62,1.,step(.0,.36,a))*std::pow(std::max(0.,1-std::pow(a,3.2)),.5)+.02), ray=std::pow(std::fabs(std::cos((q*4.2+.35)*kPi)),6)*hand*step(1,.8,a);
        double x=(.5-q)*w+broad*(.055*hill(a,.30,.07)+.03*hill(a,.52,.05)+.02*hill(a,.70,.05))*(1-q); if (q>.5) x+=broad*.075*hand*step(.5,1.,q)*std::pow(std::fabs(std::sin(a*kPi*4.5)),2.);
        const double thick=broad*(mix(.20,.075,step(0,.55,a))*(1-.6*a)*std::pow(std::max(0.,1-q),.7)*1.5+.012+.016*ray+.03*hill(a,.30,.09)*hill(q,.25,.3))*std::min(1.,w/broad*2);
        return Point{from+V{x-sweep*long_*a*a,-droop*long_*a*(1-.25*a)+s*thick,side*long_*a},{},a*a,part,.02+.56*q,.70+.27*a}; }); }

}
} // namespace aiverse::genesis::waters
#include "SeaArmour.h"
namespace aiverse::genesis::waters {
namespace detail {
/// A long wing with a round tip: the rows stand closer together towards it.
inline void wing(Mesh& m, V from, double long_, double broad, double sweep, double droop, int side, int part) {
    for (int f:{1,-1}) m.sheet(m.many(8),m.many(14,5),false,[&](double a, double b) { const double t=std::sin(b*kPi/2), w=broad*(std::sqrt(std::max(0.,1-t*t*t))*(.62+.38*std::sin(std::min(1.,t*2.4)*kPi/2))+.004), x=(.5-a)*w-sweep*long_*t*t; return Point{from+V{x,-droop*long_*t+f*broad*.08*std::sin(a*kPi)*(1-t),side*long_*t},{},t,part,.02+.56*a,.70+.27*t}; }); }

inline void build(Mesh& m, const Body& B) {
    if (armoured(m,B)) return;
    const Shape& s=B.s; const double L=s.length; Dice d{s.seed^0x51u};
    // The trunk is one skin, cut along the lips: before the corner of the mouth its lower part turns down with the jaw.
    const auto trunk=[&](int rows, int round) {
        const int R=m.many(rows,10), C=m.many(round,8)/2*2, front=std::max(3,R/5), upper=std::clamp(int(std::lround(C*.31)),2,C/2-1), first=int(m.points.size()); const double tm=B.corner(), G=B.gape(), hx=B.x(tm), hy=B.skin(tm,B.lip(tm)*kPi).y;
        const auto hang=[&](V p, double t) { const double q=G*step(tm*1.0,tm*.25,t), x=p.x-hx, y=p.y-hy; return V{hx+x*std::cos(q)+y*std::sin(q),hy-x*std::sin(q)+y*std::cos(q),p.z}; };
        const auto way=[&](int i) { return i<=front ? tm*std::pow(double(i)/front,1.35) : tm+(1-tm)*std::pow(double(i-front)/(R-front),1.12); };
        const auto across=[&](int j, double t) { const double l=B.lip(std::min(t,tm)); return j<=upper ? l*j/upper : l+(1-l)*(j-upper)/(C/2-upper); };      // 0 back .. 1 belly
        const auto add=[&](int i, int j, bool low) { const double t=way(i), v=across(j<=C/2 ? j : C-j,t); V p=B.skin(t,(j<=C/2 ? v : 2-v)*kPi); m.points.push_back({low ? hang(p,t) : p,{},0,0,t,v*kBody}); };
        for (int i=0;i<=R;++i) for (int j=0;j<C;++j) { const int k=j<=C/2 ? j : C-j; add(i,j,i<front && k>upper); } const int extra=int(m.points.size()); for (int i=0;i<front;++i) for (int j:{upper,C-upper}) add(i,j,true);
        const std::size_t from=m.faces.size(); for (int i=0;i<R;++i) for (int j=0;j<C;++j) { const bool low=j>=upper && j<C-upper; const auto at=[&](int r, int c) { return low && r<front && (c==upper || c==C-upper) ? extra+r*2+(c==upper ? 0 : 1) : first+r*C+c%C; }; const int a=at(i,j), b=at(i,j+1), c=at(i+1,j), d=at(i+1,j+1); for (int k:{a,c,b,b,c,d}) m.faces.push_back(std::uint16_t(k)); }
        for (std::size_t k=from;k<m.faces.size();k+=3) { auto &a=m.points[m.faces[k]], &b=m.points[m.faces[k+1]], &c=m.points[m.faces[k+2]]; const V n=cross(b.p-a.p,c.p-a.p); a.n=a.n+n; b.n=b.n+n; c.n=c.n+n; }
        // Palate and floor between the lips: gums at the edge, a vault behind them, dark towards the throat; the tongue swells from the floor.
        const auto edge=[&](double t) { return B.skin(t,B.lip(t)*kPi); }; const double deep=tm*1.25;
        for (const bool low:{false,true}) { const std::size_t face=m.faces.size(), point=m.points.size(); m.sheet(m.many(12,4),m.many(12,6),false,[&](double a, double b) { const double t=mix(.0005,deep,std::pow(a,1.2)), u=b*2-1, w=std::fabs(u), in=t>tm ? mix(1,.55,(t-tm)/(deep-tm)) : 1; const V l=edge(std::min(t,tm)), far=B.skin(t,low ? kPi : 0); const double tongue=low ? .75*step(.62,.25,w)*step(0,tm*.45,t) : 0, h=(far.y-edge(t).y)*(.62*step(1,.55,w)-.10*std::exp(-std::pow((w-.86)/.07,2)))*(1-tongue)*step(0,tm*.40,t); V p{B.x(t),edge(t).y+h,(u<0 ? -1 : 1)*std::fabs(l.z)*w*in*mix(.90,.985,step(0,tm*.3,t))}; return Point{low ? hang(p,std::min(t,tm)) : p,{},0,9,kFleshU+.12*std::min(1.,t/deep),kFleshV+.05*(tongue>.2 ? 1 : 1-w)}; });
            double up=0; for (std::size_t k=point;k<m.points.size();++k) up+=m.points[k].n.y; if ((up>0)!=low) { for (std::size_t k=point;k<m.points.size();++k) m.points[k].n=m.points[k].n*-1.; for (std::size_t k=face;k<m.faces.size();k+=3) std::swap(m.faces[k+1],m.faces[k+2]); } }      // the palate looks down, the floor up
        // Teeth lean back and stand in the gum, the lower ones between the upper.
        const double jaw=s.jaw>0 ? s.jaw : s.form==Form::swimmer ? .8 : 0; if (jaw<=0 || m.fine<.4) return; const auto one=creature::eye::tooth(m.fine<1 ? 4 : 6,m.fine<1 ? 2 : 4,.15,.34,.8); const int n=m.fine<1 ? 6 : s.form==Form::swimmer ? 10 : 8; const double open=(B.x(0)-hx)*std::sin(G);
        for (const bool low:{false,true}) for (int side:{1,-1}) for (int i=0;i<n;++i) { const double q=(i+(low ? .55 : .05))/n, t=tm*(.05+.70*q); V o=edge(t); o.z=side*std::fabs(o.z)*.93; V fore=creature::unit(edge(std::max(t-.004,.0005))-edge(t+.004)); fore.z*=side; const double tall=std::min({open*.75,(B.x(t)-hx)*std::sin(G)*1.3,L*s.deep*.13*jaw})*(1-.45*q)*(i%3==1 ? 1.25 : i%3 ? .8 : 1)*(low ? .85 : 1); const V up{0,low ? 1. : -1.,0}, z=creature::unit(V{fore.x,0,fore.z}), x=cross(up,z); const int base=int(m.points.size());
            for (const auto& k:one.points) { const V p=o+x*(k.p[0]*tall)+up*(k.p[1]*tall)+z*(k.p[2]*tall); m.points.push_back({low ? hang(p,t) : p,x*double(k.n[0])+up*double(k.n[1])+z*double(k.n[2]),0,9,.985,kBody*.97}); } for (std::size_t k=0;k<one.faces.size();k+=3) { const auto at=[&](int j) { return base+int(one.faces[k+std::size_t(j)]); }; const int a=at(0), b=at(1), c=at(2); const auto &A=m.points[std::size_t(a)], &B=m.points[std::size_t(b)], &C=m.points[std::size_t(c)]; const bool turned=dot(cross(B.p-A.p,C.p-A.p),A.n+B.n+C.n)<0; for (int j:{a,turned ? c : b,turned ? b : c}) m.faces.push_back(std::uint16_t(j)); } }
    };
    // An eye sits in the skin with a rim round it; those who breathe air have lids.
    const auto eyes=[&](double t, double up) { const double r=std::max(s.eye*L*s.deep,.0015); const bool lids=s.form==Form::whale || s.form==Form::swimmer; creature::eye::Opening o; o.wide=lids ? 1. : 1.02; o.up=lids ? .66 : .98; o.down=lids ? .60 : .96; const auto ring=creature::eye::lids(m.many(20,8),o,1.5);
        for (int side:{1,-1}) { const V p=B.skin(t,up*kPi); V look=creature::unit(cross(B.skin(t,(up+.03)*kPi)-B.skin(t,(up-.03)*kPi),B.skin(t+.01,up*kPi)-B.skin(t-.01,up*kPi))); if (look.z<0) look=look*-1.; look=creature::unit(V{look.x*.8,look.y*.6,look.z*side}); const V fore=creature::unit(V{1,0,0}-look*look.x), high=creature::unit(V{0,1,0}-look*look.y-fore*fore.y), at=V{p.x,p.y,side*std::fabs(p.z)}-look*(r*.42); const auto turn=[&](V q) { return fore*q.x+high*q.y+look*q.z; };      // the shader finds these axes again from the normal
            const std::size_t first=m.points.size(); m.ball({},r,8,kEyeU,kEyeV,.085); for (std::size_t k=first;k<m.points.size();++k) { auto& q=m.points[k]; q.p=at+turn({q.p.x,q.p.y,q.p.z}); q.n=turn(q.n); } const int base=int(m.points.size());
            for (const auto& q:ring.points) { const double u=q.u, far=.30+.45*u; m.points.push_back({at+turn({q.p[0]*r,q.p[1]*r,q.p[2]*r}),turn({q.n[0],q.n[1],q.n[2]}),0,0,std::clamp(t-q.p[0]*r*far/(L*B.span()),0.,1.),std::clamp(up-q.p[1]*r*far/(kPi*std::max(B.high(t),1e-6)),.02,.98)*kBody}); }
            for (std::size_t k=0;k<ring.faces.size();k+=3) for (int j:{0,side>0 ? 1 : 2,side>0 ? 2 : 1}) m.faces.push_back(std::uint16_t(base+int(ring.faces[k+std::size_t(j)]))); } };
    const auto lights=[&](double low) { for (int i=0;i<s.organs;++i) for (int side:{1,-1}) { const double t=mix(.16,.86,(i+.5)/s.organs); const V p=B.skin(t,low*kPi); m.ball({p.x,p.y,side*std::fabs(p.z)},L*s.deep*.028*(1+.4*std::sin(i*2.1)),4,kGlowU,kGlowV,.004,4,.9*(i+.5)/s.organs); } };
    switch (s.form) {
    case Form::fish: case Form::eel: {
        trunk(40,24); eyes(s.jaw>0 ? .085 : .105,.40); lights(.70);
        if (s.form==Form::fish) {
            const double h=L*mix(.10,.16,s.fork)*(1+s.deep), x0=B.x(1)+L*.02, y0=B.high(1);
            fin(m,14,8,6,0,[&](double a, double b) { const double q=a*2-1, notch=mix(1,.28+.72*std::pow(std::fabs(q),1.4),s.fork); return V{x0-L*.17*b*notch,q*mix(y0,h*mix(1,std::pow(std::fabs(q),.1),.3),std::pow(b,.8)),0}; });
            fin(m,14,6,6,0,[&](double a, double b) { const double t=mix(.28,.78,a), up=L*s.deep*.42*s.dorsal*std::pow(std::sin(std::pow(a,.6)*kPi),.6)*(1+.10*std::sin(a*40)); return V{B.x(t+.05*b),B.high(t)*.96+up*b,0}; });
            fin(m,10,5,6,0,[&](double a, double b) { const double t=mix(.60,.84,a), up=L*s.deep*.26*std::pow(std::sin(std::pow(a,.6)*kPi),.7); return V{B.x(t+.05*b),-B.high(t)*.96-up*b,0}; });
        } else fin(m,48,5,6,0,[&](double a, double b) { const double t=mix(.16,1.,a), up=L*s.deep*(.35+.35*s.dorsal)*std::pow(std::sin(std::pow(a,.35)*kPi*.97),.5); return V{B.x(t)-L*.02*b,(B.high(t)*.95+up*b),L*s.deep*.06*std::sin(a*46)*b}; });
        for (int side:{1,-1}) { const V p=B.skin(.25,.62*kPi); paddle(m,{p.x,p.y,side*std::fabs(p.z)*.9},L*(s.form==Form::eel ? .045 : .13),L*(s.form==Form::eel ? .035 : .09),.6,.35,side,1); if (s.form==Form::fish) { const V q=B.skin(.42,.86*kPi); paddle(m,{q.x,q.y,side*std::fabs(q.z)*.8},L*.07,L*.06,.8,.9,side,1); } }
        // A rod with a light hangs before the mouth of those who wait in the dark.
        if (s.lure>0) { const V o=B.skin(.14,0); const auto way=[&](double a) { return o+V{L*.42*a*s.lure,L*.30*s.lure*std::sin(a*kPi*.8),0}; }; m.limb(way,[&](double a) { return L*.008*(1-.5*a); },0,0,30,8); m.ball(way(1),L*.030,4,kGlowU,kGlowV,.004,14,1); }
        break; }
    case Form::whale: {
        trunk(46,28); eyes(.13,.60); lights(.62); const double x0=B.x(1);
        for (int f:{1,-1}) m.sheet(m.many(20),m.many(8),false,[&](double a, double b) { const double q=a*2-1, w=L*.13*(1-.72*std::fabs(q))*(1-.35*std::exp(-q*q*40)*b); return Point{{x0+L*.03-w*b-L*.09*q*q,f*L*.012*std::sin(b*kPi)*(1-std::fabs(q)),q*L*.15},{},std::fabs(q)*.6,0,.86+.12*b,(f>0 ? .10+.2*std::fabs(q) : .5)*kBody}; });
        for (int k=0;k<s.fins;++k) for (int side:{1,-1}) { const V p=B.skin(.30+.20*k,.66*kPi); flipper(m,{p.x,p.y,side*std::fabs(p.z)*.80},L*(.18-.05*k),L*.078,.6,.45,side,1); }
        fin(m,8,5,6,0,[&](double a, double b) { const double t=mix(.62,.74,a); return V{B.x(t+.05*b),B.high(t)*.95+L*.045*s.dorsal*std::sin(std::pow(a,.7)*kPi)*b,0}; }); break; }
    case Form::swimmer: {
        trunk(52,24); eyes(.055,.38); lights(.60);
        for (int k=0;k<s.fins;++k) for (int side:{1,-1}) { const V p=B.skin(.50+.22*k,.62*kPi); flipper(m,{p.x,p.y,side*std::fabs(p.z)*.80},L*(.25-.06*k),L*.09,.55,.25,side,1); }
        fin(m,12,5,6,0,[&](double a, double b) { const double q=a*2-1; return V{B.x(.90)-L*.12*b*(1-.3*std::fabs(q)),q*L*.05*b+B.lift(.95),0}; }); break; }
    case Form::ray: {
        const double W=L*s.wide*.5, H=L*s.deep*.5; const auto lead=[&](double q) { return L*(.34-.46*std::pow(q,1.55)); }; const auto trail=[&](double q) { return L*(-.24+.10*std::sin(q*kPi)-.02*q); };
        for (int side:{1,-1}) for (int f:{1,-1}) m.sheet(m.many(22),m.many(20),false,[&](double a, double b) { const double q=a, xl=lead(q), xt=std::min(trail(q),xl-.004*L), x=mix(xl,xt,b), t=std::sin(std::pow(b,.7)*kPi), body=std::exp(-q*q*16); const double y=f*H*t*(body+.16*(1-q)); return Point{{x,y,side*W*q},{},std::max(0.,(q-.2)/.8),1,mix(.06,.9,b),(f>0 ? .46*q : 1-.46*q)*kBody}; });
        m.limb([&](double a) { return V{L*(-.22-.28*a),L*.02*std::sin(a*3),0}; },[&](double a) { return L*.016*(1-.9*a); },0,0,14,6);
        const double r=std::max(s.eye*H,.002); for (int side:{1,-1}) { m.ball({L*.19,H*.42,side*W*.17},r,8,kEyeU,kEyeV,.085); if (s.fins>1) m.limb([&](double a) { return V{L*(.30+.14*a),-H*.2*a,side*W*(.12+.05*a)}; },[&](double a) { return L*.022*(1-.5*a); },0,0,6,6); for (int i=0;i<s.organs;++i) { const double q=(i+.7)/(s.organs+.7); m.ball({mix(lead(q),trail(q),.45),H*(std::exp(-q*q*16)+.16*(1-q))*.9,side*W*q},L*.008,4,kGlowU,kGlowV,.004,4,.9*q); } } break; }
    case Form::jelly: {
        const double R=L*s.wide*.5, H=L*s.deep; const int lobes=6+int(d()*10); const auto bell=[&](double t, double q, double in) { const double a=t*kPi*.56, w=1+.045*std::cos(q*lobes)*step(.6,1,t); return V{R*in*std::sin(a)*w*std::cos(q),H*(std::cos(a)*in+.05),R*in*std::sin(a)*w*std::sin(q)}; };
        for (double in:{1.,.86}) m.sheet(m.many(20),m.many(48,12),true,[&](double a, double b) { return Point{bell(a,b*2*kPi,in),{},a,5,.05+.9*a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        for (int i=0;i<s.arms*3;++i) { const double q=(i+.4*d())/(s.arms*3)*2*kPi, l=(L-H)*d.in(.55,1.), turn=d()*6; const V o=bell(.98,q,.97); m.limb([&](double a) { return o+V{R*.10*std::sin(a*5+turn),-l*a,R*.10*std::cos(a*4+turn)}; },[&](double a) { return R*.013*(1-.6*a); },2,1,16,3); }
        for (int i=0;i<4;++i) { const double q=(i+.5)*kPi/2, l=(L-H)*.75; m.sheet(m.many(18),m.many(4,3),false,[&](double a, double b) { const double w=R*.24*(1-.7*a)*(b-.5), z=R*.08*std::sin(a*22+b*9); return Point{{std::cos(q)*(R*.16+z)-std::sin(q)*w,H*.30-l*a,std::sin(q)*(R*.16+z)+std::cos(q)*w},{},a,2,.02+.56*a,.70+.27*b}; }); }
        for (int i=0;i<s.organs;++i) { const double q=2*kPi*i/s.organs; m.ball(bell(.93,q,1.01),R*.035,4,kGlowU,kGlowV,.004,4,.9*(i+.5)/s.organs); } break; }
    case Form::walker: {
        const double W=L*s.wide*.5, H=L*s.deep; const auto shell=[&](double t, double q) { const double k=std::pow(std::max(0.,std::sin(std::pow(t,.75)*kPi)),.55), ridge=1+.05*std::cos(t*46); return V{L*(.34-.68*t),H*(.42+.55*k*std::max(0.,std::cos(q))*ridge-.18*k*std::max(0.,-std::cos(q))),W*k*std::sin(q)*ridge*.8}; };
        m.sheet(m.many(34,8),m.many(24,8),true,[&](double a, double b) { return Point{shell(a,b*2*kPi),{},0,0,a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        for (int i=0;i<s.arms;++i) for (int side:{1,-1}) { const double t=mix(.24,.78,s.arms>1 ? double(i)/(s.arms-1) : .5); const V o{L*(.34-.68*t),H*.42,side*W*.62}, foot{o.x+L*.16*(.5-t)*2,0,side*W*(1.75-.25*std::fabs(t-.5))}, knee=mix(o,foot,.45)+V{0,H*.75,0};
            m.limb([&](double a) { return mix(mix(o,knee,a),mix(knee,foot,a),a)*1.; },[&](double a) { return L*.020*(1-.72*a); },2,1,10,6); }
        if (s.jaw>0) for (int side:{1,-1}) { const V o{L*.26,H*.40,side*W*.5}, e{L*.50,H*.30,side*W*.62}; m.limb([&](double a) { return mix(o,e,a)+V{0,H*.25*std::sin(a*kPi),side*W*.30*std::sin(a*kPi)}; },[&](double a) { return L*(.014+.034*s.jaw*std::exp(-std::pow((a-.76)/.17,2)))*(a>.97 ? .3 : 1); },0,0,14,7); }
        for (int side:{1,-1}) { m.limb([&](double a) { return V{L*(.31+.20*a),H*(.52+.55*a-.25*a*a),side*W*(.16+.45*a)}; },[&](double a) { return L*.005*(1-.7*a); },2,.5,12,3); const V e{L*.31,H*.72,side*W*.22}; m.limb([&](double a) { return mix(V{L*.27,H*.5,side*W*.16},e,a); },[&](double) { return L*.010; },0,0,3,5); m.ball(e,std::max(L*.020,.001),8,kEyeU,kEyeV,.085,6); }
        for (int i=0;i<s.organs;++i) { const V p=shell(mix(.2,.8,(i+.5)/s.organs),0); m.ball(p,L*.012,4,kGlowU,kGlowV,.004,4,.9*(i+.5)/s.organs); } break; }
    case Form::squid: {
        // The cone goes first, the arms trail.
        const double head=.52; const auto prof=[&](double t) { return t<.08 ? std::sqrt(t/.08)*.35 : mix(.35,1,step(.05,.55,t))*mix(1,.62,step(.84,1,t)); }; const double R=L*s.wide*.5, x0=L*.5;
        m.sheet(m.many(34,8),m.many(22,8),true,[&](double a, double b) { const double q=b*2*kPi, r=R*prof(a); return Point{{x0-L*head*a,r*std::cos(q),r*std::sin(q)},{},0,0,a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        for (int side:{1,-1}) fin(m,12,7,1,1,[&](double a, double b) { const double t=mix(.05,.52,a); return V{x0-L*head*t,0,side*(R*prof(t)*.9+L*.11*s.dorsal*std::pow(std::sin(a*kPi),.8)*b)}; });
        const double r=std::max(R*.30*s.eye/.05,.002); for (int side:{1,-1}) m.ball({x0-L*head*.93,R*.05,side*R*.62},r,8,kEyeU,kEyeV,.085);
        for (int i=0;i<s.arms;++i) { const double q=2*kPi*(i+.5)/s.arms, l=L*(1-head)*(i%4==1 ? 1. : .62), turn=d()*6; m.limb([&](double a) { const double w=R*(.40+.5*std::sin(a*kPi*.5)*(1-.5*a)); return V{x0-L*head-l*a*.98+L*.02,w*std::cos(q)+R*.12*std::sin(a*5+turn)*a,w*std::sin(q)+R*.12*std::cos(a*4+turn)*a}; },[&](double a) { return R*(.17*(1-.86*a)+.05*std::exp(-std::pow((a-.94)/.05,2))*(i%4==1)); },2,1,18,6); }
        for (int i=0;i<s.organs;++i) for (int side:{1,-1}) { const double t=mix(.25,.9,(i+.5)/s.organs), q=side*2.2; m.ball({x0-L*head*t,R*prof(t)*std::cos(q),R*prof(t)*std::sin(q)},R*.05,4,kGlowU,kGlowV,.004,4,.9*(i+.5)/s.organs); } break; }
    case Form::flower: {
        const double H=L, R=L*s.wide*.5; const auto stem=[&](double a) { return V{R*.25*std::sin(a*2.4),H*.72*a,R*.18*std::sin(a*1.7+1)}; };
        m.limb(stem,[&](double a) { return R*(.20-.07*a+.16*std::exp(-a*14)+.10*step(.86,1,a)); },0,.7,18,12); const V o=stem(1);
        for (int ring=0;ring<2;++ring) for (int i=0;i<s.arms*2;++i) { const double q=2*kPi*(i+.5*ring)/(s.arms*2)+d()*.1, l=R*(1-.3*ring)*d.in(.85,1.1); m.limb([&](double a) { const double r=R*.16+l*std::sin(a*1.35); return o+V{std::cos(q)*r,H*.26*std::sin(a*kPi*.62)*(1+.4*ring),std::sin(q)*r}; },[&](double a) { return R*.045*(1-.6*a); },2,1,9,5); }
        for (auto& p:m.points) if (p.part==2) { p.flex=.7+.3*p.flex; p.part=0; } for (int i=0;i<s.organs;++i) { const double q=2*kPi*i/s.organs; m.ball(o+V{std::cos(q)*R*.17,H*.02,std::sin(q)*R*.17},R*.05,4,kGlowU,kGlowV,.004,4); } break; }
    case Form::tubes: {
        const int n=5+int(d()*5); for (int i=0;i<n;++i) { const double q=i*2.4, r=L*s.wide*.30*std::sqrt((i+.2)/n), h=L*d.in(.45,1.)*(i ? 1 : 1/.98), w=L*.055*d.in(.8,1.3), lean=d.in(.1,.35); const V o{std::cos(q)*r,-L*.03,std::sin(q)*r}, out{std::cos(q)*lean,1,std::sin(q)*lean};
            for (double in:{1.,.80}) m.limb([&](double a) { return o+out*(h*a); },[&](double a) { return w*in*(.72+.35*a+.10*std::sin(a*9+i)+.20*step(.9,1,a)); },0,.25,12,12,in<1 ? .75 : .15); }
        break; }
    case Form::wings: {      // four alike, long and narrow, on a stiff body
        trunk(40,24); eyes(.075,.36); lights(.62);
        for (int k=0;k<2;++k) for (int side:{1,-1}) { const V p=B.skin(k ? .66 : .27,.56*kPi); wing(m,{p.x,p.y,side*std::fabs(p.z)*.82},L*(k ? .31 : .36),L*.115,.34,.10,side,1); }
        fin(m,8,5,6,0,[&](double a, double b) { const double t=mix(.84,.97,a); return V{B.x(t+.05*b),B.high(t)*.9+L*.05*std::sin(std::pow(a,.7)*kPi)*b,0}; }); break; }
    case Form::ribbon: {     // a skirt along either side, from the gills to the tail
        trunk(40,24); eyes(.13,.40); lights(.66);
        for (int side:{1,-1}) m.sheet(m.many(72),m.many(5),false,[&](double a, double b) { const double t=mix(.17,1.,a), w=L*(.075+.05*s.dorsal)*std::pow(std::sin(std::pow(a,.7)*kPi*.94),.45)*(1+.05*std::sin(a*120)*b); const V p=B.skin(t,.5*kPi); return Point{{p.x-L*.02*b,p.y-L*.006*b,side*(std::fabs(p.z)*.94+w*b)},{},b,1,.02+.56*a,.70+.27*b}; });
        for (int i=0;i<s.arms;++i) { const double q=2*kPi*(i+.5)/s.arms, r=L*s.wide*.13; m.limb([&](double a) { return V{L*(.485+.13*a),-r*.4+r*std::cos(q)*(1-.55*a)-L*.03*a*a,r*std::sin(q)*(1-.55*a)}; },[&](double a) { return L*.013*(1-.8*a); },0,0,7,5); } break; }
    case Form::screw: {      // straight at rest; the layer winds it
        trunk(76,14); eyes(.045,.42); lights(.5);
        for (int f:{1,-1}) fin(m,60,3,6,0,[&](double a, double b) { const double t=mix(.10,.99,a); return V{B.x(t),f*(B.high(t)*.93+L*s.deep*.40*s.dorsal*std::pow(std::sin(std::pow(a,.6)*kPi),.5)*b),0}; }); break; }
    case Form::chain: {      // clear barrels in a row, each with a dark gut
        const int n=std::max(s.arms,3); const double R=L*s.wide*.5, one=L/n;
        for (int i=0;i<n;++i) { const double x0=L*.5-one*i, small=1-.35*std::pow(std::fabs(2*(i+.5)/n-1),3), low=R*.07*((i%2)*2-1);
            m.sheet(m.many(5,4),m.many(6,5),true,[&](double a, double b) { const double q=b*2*kPi, r=R*.20*std::sin(a*kPi); return Point{{x0-one*(.52+.26*a),low-R*small*.42+r*std::cos(q),r*std::sin(q)},{},0,0,.30+.1*a,.02+.1*b}; });
            for (double in:{1.,.84}) m.sheet(m.many(9,5),m.many(14,8),true,[&](double a, double b) { const double k=std::pow(std::sin(mix(.06,.94,a)*kPi),.55), q=b*2*kPi, r=R*small*in*k*(1+.03*std::cos(q*6)); return Point{{x0-one*(.01+.98*a),low+r*std::cos(q),r*std::sin(q)},{},k,5,.05+.9*a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
            if (s.organs) m.ball({x0-one*.22,low+R*small*.55,0},R*.055,4,kGlowU,kGlowV,.004,4); } break; }
    case Form::strider: {    // a small body on long legs: feet at y=0, flex 1
        const double H=L*.46, a0=L*.21, h0=L*s.deep*.5, w0=L*s.wide*.5; const auto shell=[&](double t, double q) { const double k=std::pow(std::max(0.,std::sin(std::pow(t,.8)*kPi)),.6), ridge=1+.04*std::cos(t*38); return V{a0*(1-2*t),H+h0*k*std::cos(q)*ridge*(std::cos(q)>0 ? 1 : .6),w0*k*std::sin(q)*ridge}; };
        m.sheet(m.many(28,8),m.many(22,8),true,[&](double a, double b) { return Point{shell(a,b*2*kPi),{},0,0,a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        for (int i=0;i<s.arms;++i) for (int side:{1,-1}) { const double t=mix(.25,.75,s.arms>1 ? double(i)/(s.arms-1) : .5), out=.5-t; const V o{a0*(1-2*t),H-h0*.15,side*w0*.8}, foot{o.x+L*.34*out,0,side*(w0+L*.17)}, knee=mix(o,foot,.42)+V{L*.10*out,L*.20,side*L*.10};
            m.limb([&](double a) { return mix(mix(o,knee,a),mix(knee,foot,a),a); },[&](double a) { return L*(.017*(1-.70*a)+.010*std::exp(-std::pow((a-1)/.05,2))); },2,1,14,6); }
        for (int side:{1,-1}) { const V e{a0*.86,H+h0*1.05,side*w0*.42}; m.limb([&](double a) { return mix(V{a0*.70,H+h0*.35,side*w0*.30},e,a); },[&](double) { return L*.009; },0,0,3,5); m.ball(e,std::max(L*.019,.001),8,kEyeU,kEyeV,.085,6);
            m.limb([&](double a) { return V{a0*(.82+.30*a),H-h0*.2-L*.16*a*a,side*w0*(.35-.15*a)}; },[&](double a) { return L*.011*(1-.6*a); },0,0,7,5); }
        for (int i=0;i<s.organs;++i) { const V p=shell(mix(.2,.8,(i+.5)/s.organs),0); m.ball(p,L*.010,4,kGlowU,kGlowV,.004,4,.9*(i+.5)/s.organs); } break; }
    case Form::glider: {     // long stiff wings, a bladder under them that swells
        trunk(40,22); eyes(.085,.40); lights(.60);
        for (int side:{1,-1}) { const V p=B.skin(.40,.50*kPi); wing(m,{p.x,p.y,side*std::fabs(p.z)*.80},L*(.36+.10*s.dorsal),L*.12,.42,-.06,side,1); const V q=B.skin(.92,.5*kPi); paddle(m,{q.x,q.y,side*std::fabs(q.z)*.6},L*.11,L*.06,.6,0,side,6); }
        m.sheet(m.many(14,6),m.many(14,6),true,[&](double a, double b) { const double q=b*2*kPi, k=std::sin(a*kPi); return Point{{L*(.13-.30*a),-L*s.deep*.40+L*.062*k*std::cos(q),L*.066*k*std::sin(q)},{},std::pow(k,.5),2,.30+.3*a,.72+.2*std::fabs(b*2-1)}; });
        fin(m,10,5,6,0,[&](double a, double b) { const double t=mix(.80,.98,a); return V{B.x(t+.07*b),B.high(t)*.9+L*.11*std::pow(std::sin(std::pow(a,.6)*kPi),.7)*b,0}; }); break; }
    case Form::comb: {       // a clear egg, mouth first, eight rows of plates, two long threads
        const double R=L*s.wide*.5; const auto egg=[&](double t, double q, double in) { const double k=std::pow(std::sin(mix(.03,.985,t)*kPi),.62)*(1+.05*std::cos(q*8)); return V{L*(.5-t)*in,R*k*in*std::cos(q),R*k*in*std::sin(q)*(s.deep/std::max(s.wide,.01))}; };
        m.limb([&](double a) { return V{L*(.40-.55*a),0,0}; },[&](double a) { return R*.13*(.5+.8*std::sin(a*kPi)); },0,0,8,8);
        for (double in:{1.,.80}) m.sheet(m.many(26,8),m.many(48,16),true,[&](double a, double b) { return Point{egg(a,b*2*kPi,in),{},a,5,.05+.9*a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        for (int i=0;i<8;++i) { const double q=2*kPi*i/8; m.sheet(m.many(44,14),2,false,[&](double a, double b) { return Point{egg(mix(.12,.90,a),q+(b-.5)*.17,1.018),{},a,10,.02+.56*a,.70+.27*b}; }); }
        for (int side:{1,-1}) { const double turn=d()*6; m.limb([&](double a) { return V{-L*(.12+.62*a),side*R*(.35+.5*a)+R*.12*std::sin(a*9+turn)*a,R*.12*std::cos(a*7+turn)*a}; },[&](double a) { return L*.006*(1-.6*a); },2,1,22,4); }
        break; }
    default: break;
    }
}

struct Paint { V c; double gloss=.4, high=.5, thin=0; };
/// The skin of the body at a share of the way from the nose and from back to belly.
inline Paint hide(const Body& B, double t, double v) {
    const Shape& s=B.s; const std::uint32_t k=std::uint32_t(s.seed^s.seed>>32); const double w=cloud(t*7,v*3,k), fine=cloud(t*60,v*26,k+7); const bool clear=s.form==Form::jelly || s.form==Form::chain || s.form==Form::comb, soft=clear || s.form==Form::squid;
    const double edge=s.form==Form::ray ? .5 : .58, low=step(edge-.12,edge+.16,v+(w-.5)*.22); V c=mix(s.back,s.belly,low); double m=0;
    switch (s.coat) {
        case Coat::plain: m=.35*step(.55,.8,w)*(1-low); break;
        case Coat::stripes: m=step(.1,.55,std::sin(t*46+(cloud(t*5,v*5,k+3)-.5)*6))*(1-.85*low); break;
        case Coat::bands: { const double y=v+(cloud(t*4,1,k+4)-.5)*.10; m=std::max(std::exp(-std::pow((y-.42)/.05,2)),.8*std::exp(-std::pow((y-.22)/.035,2))); break; }
        case Coat::spots: { const double x=t*30, y=v*13; const int i=int(std::floor(x)), j=int(std::floor(y)); double near=9; for (int a=-1;a<2;++a) for (int b=-1;b<2;++b) { const double dx=i+a+grain(i+a,j+b,k+5)-x, dy=j+b+grain(i+a,j+b,k+6)-y; near=std::min(near,std::hypot(dx,dy)/(.25+.45*grain(i+a,j+b,k+8))); } m=step(1,.75,near)*(1-.8*low); break; }
        case Coat::net: m=step(.10,.03,std::fabs(cloud(t*16,v*8,k+9)-.5))*(1-.7*low); break; }
    c=mix(c,s.mark,m*.9)*(.82+.36*fine); Paint p{c,s.gloss,.5+.25*(fine-.5),0}; const double scale=std::fmod(v*30+(int(t*90)%2)*.5,1.)-.5, along=std::fmod(t*90,1.)-.5;
    if (s.form==Form::fish || s.form==Form::eel || s.form==Form::swimmer || s.form==Form::wings || s.form==Form::glider) { const double r=std::hypot(scale,along*.9-.1); p.high+=.30*(1-r*1.6); p.c=p.c*(1.08-.28*step(.35,.62,r)); }
    if (s.form==Form::walker || s.form==Form::strider) { const double seam=step(.10,.02,std::fabs(std::fmod(t*9,1.)-.5)); p.high+=.35*fine-.45*seam; p.c=p.c*(1-.5*seam); p.c=mix(p.c,s.accent,.55*step(.62,.8,cloud(t*22,v*12,k+11))); }
    if (s.form==Form::turtle) shelled(s,t,v,fine,p.c,p.high);
    if (soft) { p.c=mix(p.c,s.accent,.5*step(.52,.70,cloud(t*34,v*18,k+12))); p.thin=clear ? .8 : .25; }
    if (clear) { const double rib=std::fabs(std::fmod(v*8,1.)-.5); p.c=mix(p.c,s.accent,.6*step(.10,.02,rib)*step(.15,.5,t)); p.c=mix(p.c,s.accent,.8*step(.90,.97,t)); }
    if (s.form==Form::fish || s.form==Form::eel || s.form==Form::whale || s.form==Form::swimmer || s.form==Form::wings || s.form==Form::glider || s.form==Form::screw) {
        const double mouthAt=B.corner(), mouth=step(.016,.004,std::fabs(v-(.60+.35*std::max(0.,t-.01))))*step(mouthAt,mouthAt*.92,t); p.c=p.c*(1-.55*mouth); p.high-=.4*mouth;
        if (s.form==Form::fish) { const double gill=std::exp(-std::pow((t-(.215+.035*std::sin(v*kPi)))/.006,2))*step(.2,.32,v)*step(.85,.75,v); p.c=p.c*(1-.55*gill); p.high-=.4*gill; }
        if (s.form==Form::whale) { const double fold=step(.72,.8,v)*step(.10,.14,t)*step(.55,.45,t); p.high+=fold*.4*std::sin(v*260); p.c=p.c*(1-.25*fold*(.5+.5*std::sin(v*260+1.6))); }
        const double line=std::exp(-std::pow((v-.46-.05*std::cos(t*3))/.007,2))*step(.24,.3,t); p.c=p.c*(1-.25*line); }
    if (t>.975 && v>.94 && s.form<Form::turtle) p={{.72,.70,.62},.6,.5,0};        // teeth
    return p; }
inline Model model(const Shape& s, int width=1024) {
    Model o; const Body B(s); Mesh all[3]; double half=0; for (int l=0;l<3;++l) { all[l].fine=l==0 ? 1 : l==1 ? .5 : .28; build(all[l],B); for (const auto& p:all[l].points) half=std::max({half,std::fabs(p.p.x),std::fabs(p.p.y),std::fabs(p.p.z)}); }
    half*=1.0001; o.half=half; auto& b=o.bin; const auto put=[&](const auto& x) { const auto* q=reinterpret_cast<const std::uint8_t*>(&x); b.insert(b.end(),q,q+sizeof x); };
    put(std::uint32_t(3)); for (const auto& m:all) { put(std::uint32_t(m.points.size())); put(std::uint32_t(m.faces.size())); put(float(half)); }
    for (const auto& m:all) {
        for (const auto& p:m.points) { const V n=creature::unit(p.n); const auto s16=[&](double x) { put(std::int16_t(std::lround(std::clamp(x,-1.,1.)*32767))); }; const auto s8=[&](double x) { put(std::int8_t(std::lround(std::clamp(x,-1.,1.)*127))); }; const auto u16=[&](double x) { put(std::uint16_t(std::lround(std::clamp(x,0.,1.)*65535))); };
            s16(p.p.x/half); s16(p.p.y/half); s16(p.p.z/half); s16(p.flex); s8(n.x); s8(n.y); s8(n.z); put(std::uint8_t(p.part)); u16(p.u); u16(p.v); }
        for (auto f:m.faces) put(f); while (b.size()%4) b.push_back(0); }
    put(float(s.length*s.deep*(s.form==Form::walker || s.form==Form::strider ? .035 : .012)));
    const int W=o.width=width, H=o.height=width/2; o.colour.resize(std::size_t(W)*H*4); o.relief.resize(o.colour.size()); const std::uint32_t k=std::uint32_t(s.seed>>7);
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) { const double u=(x+.5)/W, v=(y+.5)/H; Paint p;
        if (v<kBody+.012) p=hide(B,u,std::min(v/kBody,1.));
        else if (u<.60) { const double a=(u-.02)/.56, f=std::clamp((v-.70)/.27,0.,1.), ray=std::sin(a*150+2*std::sin(f*3)), w=cloud(a*9,f*5,k); const bool soft=s.form==Form::jelly || s.form==Form::flower || s.form==Form::chain || s.form==Form::comb; const V root=soft ? s.accent : mix(s.back,s.accent,.25), tip=soft ? mix(s.belly,s.accent,.4) : s.accent;
            p={mix(root,tip,step(.05,.75,f+(w-.5)*.3))*(.85+.2*ray*(s.form==Form::walker || s.form==Form::strider || s.form==Form::tubes ? 0 : 1))*(.8+.4*w),.35,.5+.22*ray,s.form==Form::whale || s.form==Form::walker || s.form==Form::swimmer || s.form==Form::tubes || s.form==Form::wings || s.form==Form::strider || s.form==Form::glider ? 0 : soft ? .6 : .25+.5*f}; if (s.coat==Coat::stripes || s.coat==Coat::bands) p.c=mix(p.c,s.mark,.6*step(.80,.9,f)); }
        else if (u<.84) { const double r=std::hypot((u-kEyeU)/.085,(v-kEyeV)/.17), slit=std::hypot((u-kEyeU)/.085*(s.jaw>0 || s.form==Form::swimmer ? 2.6 : 1.),(v-kEyeV)/.17); const V iris=mix(s.accent,V{.35,.26,.08},.4); p={slit<.52 ? V{.004,.004,.005} : r<.86 ? iris*(.6+.6*noise(std::atan2(v-kEyeV,u-kEyeU)*9,r*4,k)) : s.back*.6,1,.5,0}; }
        else if (u>kFleshU-.01 && v<kFleshV+.07) { const double back=step(.10,.75,(u-kFleshU)/.12), in=step(0,.018,v-kFleshV); p={mix(mix(V{.34,.15,.13},V{.46,.17,.15},in)*(.8+.4*cloud(u*160,v*160,k)),V{.045,.010,.010},back),.8,.5,0}; }      // gum, flesh, throat
        else p={mix(s.accent,V{.30,.65,.75},.6),.2,.5,0};
        const std::size_t at=(std::size_t(y)*W+x)*4; const auto byte=[](double q) { return std::uint8_t(std::lround(std::clamp(q,0.,1.)*255)); };
        o.colour[at]=byte(std::sqrt(std::max(p.c.x,0.))); o.colour[at+1]=byte(std::sqrt(std::max(p.c.y,0.))); o.colour[at+2]=byte(std::sqrt(std::max(p.c.z,0.))); o.colour[at+3]=byte(std::max(p.gloss,.02)); o.relief[at]=o.relief[at+1]=o.relief[at+2]=byte(p.high); o.relief[at+3]=byte(1-.7*p.thin); }
    return o; }
}
using detail::model;
} // namespace aiverse::genesis::waters

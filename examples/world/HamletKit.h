#pragma once
// What the houses, pits and machines of a desert settlement are made of (Settlement.h draws them, docs/film-planets.md): the mesh of CampForm.h with the light of
// a place in every point, domes, walls round a pit with doors in them, vaults. Every form is counted from numbers; no model is loaded. Metres, x east, y north, z up.
#include "CampForm.h"
#include "../planet/Sites.h"
#include <functional>

namespace genesis::world::hamlet {

using camp::V; using camp::Colour; using camp::cross; using camp::dot; using camp::unit; using camp::operator+; using camp::operator-; using camp::operator*;
/// The shader of Settlement.h draws the grain of each. Plaster: uv unused, it lies in space. Rust, Paint: uv in metres, sheets with seams and rivets. Lamp: colour is its light.
enum Stuff : std::uint8_t { kPlaster, kStone, kRust, kMetal, kRubber, kPaint, kCloth, kGlass, kLamp, kEarth, kWood, kDark, kStuffs };
constexpr camp::Stuff as(Stuff s) { return camp::Stuff(std::uint8_t(s)); }
struct Point { camp::Point p; std::uint8_t light[4]; };      // light: share of the sky seen from there; light of lamps; dirt; how rough a hand made it
static_assert(sizeof(Point)==32);

inline double noise(V p, unsigned s=0) {      // -1..1, smooth, waves of a metre
    const auto h=[&](int x, int y, int z) { std::uint32_t a=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^std::uint32_t(z)*0xcb1ab31fu^s*0x9E3779B1u; a^=a>>13; a*=0xC2B2AE35u; a^=a>>16; return a/2147483647.5-1; };
    const double X=std::floor(p.x), Y=std::floor(p.y), Z=std::floor(p.z); const auto f=[](double t) { return t*t*(3-2*t); }; const double u=f(p.x-X), v=f(p.y-Y), w=f(p.z-Z); const int x=int(X), y=int(Y), z=int(Z); const auto m=[](double a, double b, double t) { return a+(b-a)*t; };
    return m(m(m(h(x,y,z),h(x+1,y,z),u),m(h(x,y+1,z),h(x+1,y+1,z),u),v),m(m(h(x,y,z+1),h(x+1,y,z+1),u),m(h(x,y+1,z+1),h(x+1,y+1,z+1),u),v),w);
}
inline double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
/// 0..1 by a number, the same everywhere.
inline double dice(unsigned a, unsigned b=0) { std::uint32_t h=a*0x9E3779B1u^(b+77u)*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return h/4294967296.; }

inline Colour operator*(Colour c, double q) { return {std::min(c.r*q,1.),std::min(c.g*q,1.),std::min(c.b*q,1.),c.gloss}; }
struct Opening { double at, wide, high, foot=0; bool arch=true; };      // in a wall: radians round a pit or metres along a wall; metres

struct Mesh : camp::Mesh {
    std::vector<std::array<std::uint8_t,4>> light;
    /// Everything made from now on: how much sky it sees (1 outside, .1 deep in a room), lamp light on it, dirt, unevenness.
    void lit(double sky, double lamp=0, double dirt=.35, double rough=.5) { settle(); const auto b=[](double q) { return std::uint8_t(std::lround(std::clamp(q,0.,1.)*255)); }; now_={b(sky),b(lamp),b(dirt),b(rough)}; }
    void settle() { light.resize(points.size(),now_); }
    /// The same light, but worked out for each point made since `from` points: light(place) = {sky, lamp}.
    void shaded(std::size_t from, const std::function<std::array<double,2>(V)>& how) { settle(); for (std::size_t i=from;i<points.size();++i) { const auto q=how({points[i].x,points[i].y,points[i].z}); light[i][0]=std::uint8_t(std::clamp(q[0],0.,1.)*255); light[i][1]=std::uint8_t(std::clamp(q[1],0.,1.)*255); } }
    std::vector<Point> packed() { settle(); std::vector<Point> o(points.size()); for (std::size_t i=0;i<o.size();++i) { o[i].p=points[i]; std::copy(light[i].begin(),light[i].end(),o[i].light); } return o; }
    std::size_t triangles() const { return index.size()/3; }

    void quad(V a, V b, V c, V d, Colour k, Stuff s) {      // corners may meet
        V n=cross(c-a,d-b); if (dot(n,n)<1e-12) return; n=unit(n); V x=b-a; if (dot(x,x)<1e-9) x=c-d; x=unit(x); const V y=cross(n,x); std::uint32_t i[4]; int j=0; for (const V p:{a,b,c,d}) i[j++]=point(p,n,k,as(s),dot(p-a,x),dot(p-a,y)); face(i[0],i[1],i[2],i[3]);
    }
    void block(V at, V half, Colour k, Stuff s, V X={1,0,0}, V Y={0,1,0}, double cut=.02) { camp::Mesh::block(at,half,k,as(s),X,Y,cut); }
    void turned(V at, V axis, std::vector<std::array<double,2>> line, int sides, Colour k, Stuff s) { camp::Mesh::turned(at,axis,std::move(line),sides,k,as(s)); }
    void pipe(V a, V b, double r, Colour k, Stuff s, int sides=8) { camp::Mesh::pipe(a,b,r,k,as(s),sides); }
    /// A dome with its foot at `at`; `high` over it, r wide.
    void dome(V at, double r, double high, Colour k, Stuff s, int sides=24, int rings=8) { std::vector<std::array<double,2>> l; for (int i=0;i<=rings;++i) { const double t=planet::kPi/2*i/rings; l.push_back({i==rings ? 0 : r*std::cos(t),high*std::sin(t)}); } turned(at,{0,0,1},l,sides,k,s); }
    /// A sheet of points at(u, v), u and v from 0 to 1, seen from the side where du x dv points. `gone(i, j)`: this square is left out.
    void sheet(int nu, int nv, const std::function<V(double,double)>& at, Colour k, Stuff s, const std::function<bool(int,int)>& gone={}) {
        const auto base=std::uint32_t(points.size()); const double e=1e-3;
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) { const double u=double(i)/nu, v=double(j)/nv; const V p=at(u,v), du=at(std::min(u+e,1.),v)-at(std::max(u-e,0.),v), dv=at(u,std::min(v+e,1.))-at(u,std::max(v-e,0.)); V n=cross(du,dv); if (dot(n,n)<1e-20) { const double q=std::clamp(v,.02,.98); n=cross(at(std::min(u+.02,1.),q)-at(std::max(u-.02,0.),q),dv); }
            const V o0=at(0,v), v0=at(u,0); point(p,unit(n),k,as(s),std::sqrt(dot(p-o0,p-o0)),std::sqrt(dot(p-v0,p-v0))); }
        for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) if (!gone || !gone(i,j)) { const auto a=base+std::uint32_t(j*(nu+1)+i); face(a,a+1,a+std::uint32_t(nu)+2,a+std::uint32_t(nu)+1); }
    }
    /// The wall of a round pit seen from inside, from z0 up to z1, with openings cut out to their true arches. Angles against the clock from the east.
    void ring(V mid, double r, double z0, double z1, const std::vector<Opening>& doors, Colour k, Stuff s, double lean=0, int least=48) {
        std::vector<double> a; for (int i=0;i<least;++i) a.push_back(2*planet::kPi*i/least); const double full=2*planet::kPi; const auto turn=[&](double t) { return t-full*std::floor(t/full); };
        for (const auto& d:doors) for (int i=0;i<=12;++i) { const double t=planet::kPi*i/12; a.push_back(turn(d.at-std::cos(t)*d.wide/2/r)); }
        for (const auto& d:doors) std::erase_if(a,[&](double q) { double e=std::fabs(turn(q-d.at+planet::kPi)-planet::kPi); return e<d.wide/2/r-1e-9 && ![&] { for (int i=0;i<=12;++i) if (std::fabs(turn(d.at-std::cos(planet::kPi*i/12)*d.wide/2/r)-q)<1e-9) return true; return false; }(); });
        std::sort(a.begin(),a.end()); a.erase(std::unique(a.begin(),a.end(),[](double x, double y) { return y-x<1e-7; }),a.end());
        const auto P=[&](double t, double z) { const double q=r+lean*(z-z0); return V{mid.x+q*std::cos(t),mid.y+q*std::sin(t),z}; };
        const auto strip=[&](double t0, double t1, double b0, double b1, double c0, double c1) {      // between b and c, bent alike at both sides
            const int n=std::max(1,int(std::ceil(std::max(c0-b0,c1-b1)/1.6))); std::uint32_t last=0; for (int i=0;i<=n;++i) { const double u=double(i)/n, y0=b0+(c0-b0)*u, y1=b1+(c1-b1)*u; const auto j=point(P(t0,y0),{-std::cos(t0),-std::sin(t0),lean},k,as(s),t0*r,y0-z0); point(P(t1,y1),{-std::cos(t1),-std::sin(t1),lean},k,as(s),t1*r,y1-z0); if (i) face(last+1,last,j,j+1); last=j; } };
        for (std::size_t i=0;i<a.size();++i) { const double lap=.003/r, t0=a[i]-lap, t1=(i+1<a.size() ? a[i+1] : a[0]+full)+lap, m=(t0+t1)/2;      // strips lap over each other: their points do not meet
            struct Gap { double lo0, lo1, hi0, hi1; }; std::vector<Gap> gaps;
            for (const auto& d:doors) if (std::fabs(turn(m-d.at+planet::kPi)-planet::kPi)<d.wide/2/r) { const auto top=[&](double t) { const double x=std::clamp((turn(t-d.at+planet::kPi)-planet::kPi)*r/(d.wide/2),-1.,1.), h=d.wide/2; return z0+d.foot+(d.arch ? std::max(d.high-h,0.)+std::min(h,d.high)*std::sqrt(std::max(1-x*x,0.)) : d.high); }; gaps.push_back({z0+d.foot,z0+d.foot,top(t0),top(t1)}); }
            std::sort(gaps.begin(),gaps.end(),[](const Gap& x, const Gap& y) { return x.lo0<y.lo0; }); double b0=z0, b1=z0; for (const auto& g:gaps) { if (g.lo0>b0+1e-6) strip(t0,t1,b0,b1,g.lo0,g.lo1); b0=g.hi0; b1=g.hi1; } if (z1>std::min(b0,b1)) strip(t0,t1,b0,b1,z1,z1); }
    }
    /// A room with a round vault seen from inside: from `at` on the floor along `to` (level or falling), the way in open, the far end shut. Its floor too.
    void vault(V at, V to, double length, double wide, double high, Colour wall, Colour floor, Stuff s, bool shut=true, double drop=0) {
        const V X=unit({to.x,to.y,0}), Y{-X.y,X.x,0}; const double w=wide/2, low=std::max(high-w,.4); constexpr int A=16; const int n=std::max(2,int(length/.9));
        const auto edge=[&](double t) { if (t<=.15) return V{w,0,low*t/.15}; if (t>=.85) return V{-w,0,low*(1-t)/.15}; const double a=planet::kPi*(t-.15)/.7; return V{w*std::cos(a),0,low+(high-low)*std::sin(a)}; };
        const auto P=[&](double u, double t) { const V e=edge(t); return at+X*(length*u)+Y*e.x+V{0,0,e.z-drop*u}; };
        sheet(A,n,[&](double t, double u) { return P(u,t); },wall,s); sheet(2,n,[&](double t, double u) { return at+X*(length*u)+Y*(-w+wide*t)+V{0,0,-drop*u}; },floor,s==kPlaster ? kPlaster : s);
        if (shut) { const V n0=X*-1.; const auto m=point(at+X*length+V{0,0,high*.4-drop},n0,wall,as(s),0,0); std::uint32_t last=0; for (int i=0;i<=A;++i) { const V p=P(1,double(i)/A); const auto j=point(p,n0,wall,as(s),dot(p-at,Y),p.z-at.z); if (i) index.insert(index.end(),{m,j,last}); last=j; } index.insert(index.end(),{m,m+1,last}); }
    }
    /// Pushes every point made since `from` a little out of its place, as walls made by hand are: points at one place stay together.
    void uneven(std::size_t from, double much, double wave=1.3, unsigned seed=1) {
        for (std::size_t i=from;i<points.size();++i) { auto& p=points[i]; const V q{p.x/wave,p.y/wave,p.z/wave}; p.x+=float(much*noise(q,seed)); p.y+=float(much*noise(q+V{31,7,5},seed)); p.z+=float(.6*much*noise(q+V{3,57,15},seed)); }
    }
    void add(const Mesh& other, V at={}, double turn=0, double scale=1) {
        settle(); Mesh o=other; o.settle(); const auto base=std::uint32_t(points.size()); const double c=std::cos(turn), q=std::sin(turn); const auto b=[](double v) { return std::uint8_t(std::lround(std::clamp(v,0.,1.)*255)); };
        for (std::size_t i=0;i<o.points.size();++i) { auto p=o.points[i]; const double x=p.x*scale, y=p.y*scale, nx=p.n[0]/127.5-1, ny=p.n[1]/127.5-1; p.x=float(at.x+x*c-y*q); p.y=float(at.y+x*q+y*c); p.z=float(at.z+p.z*scale); p.n[0]=b((nx*c-ny*q)*.5+.5); p.n[1]=b((nx*q+ny*c)*.5+.5);
            points.push_back(p); light.push_back(o.light[i]); low={std::min(low.x,double(p.x)),std::min(low.y,double(p.y)),std::min(low.z,double(p.z))}; high={std::max(high.x,double(p.x)),std::max(high.y,double(p.y)),std::max(high.z,double(p.z))}; }
        for (const auto i:o.index) index.push_back(base+i);
    }
private:
    std::array<std::uint8_t,4> now_{255,0,90,128};
};

/// What the camera goes round: a box with its own turn about the upright, or a drum (half.x: its radius, half.y 0).
struct Wall { V mid, half; double turn=0; };
/// near: with everything; far: under a fifth of its triangles, may be empty. Drawn as `far` from `until` metres on, not at all when smaller than a dot.
/// step: of a part that moves, shown only while the gate of the site stands at this step; -1 always.
/// part, pose: something that moves (CrawlerCrane.h). glass: panes, drawn last; their colour is no colour but (width, height in metres, dirt), see `pane`.
struct Form { Mesh near, far; double until=250; std::vector<Wall> walls; int step=-1; int part=0, pose=-1; bool glass=false; };
/// One of them: place, turn in degrees, size. follows: it stands on the ground under it (outside the levelled place); else z counts from the level of the site.
struct Stand { int form=0; double x=0, y=0, z=0, turn=0, scale=1; bool follows=false; };
/// A gate opens for an eye nearer than `open` metres to its place and shuts beyond `shut`.
struct Gate { double x=0, y=0, z=0, open=0, shut=0; };
struct Site { std::vector<Form> forms; std::vector<Stand> stands; Gate gate; };

// Roots of nothing here: shares of light given back. Plaster of the film's houses: warm, pale, dirty.
inline constexpr Colour kChalk{.66,.56,.43,.12}, kClay{.55,.425,.29,.1}, kUmber{.36,.25,.155,.1}, kSoot{.05,.04,.032,.1}, kRusty{.205,.085,.038,.25}, kRustDark{.095,.045,.026,.25}, kIron{.24,.225,.205,.45}, kWarm{1.,.74,.42,1};

// ----- things that stand about everywhere ------------------------------------------------------------------------------------------------------------------------
/// A plate a to d (against the clock from outside) lifted `out` along its normal, with its edges.
inline void plate(Mesh& m, V a, V b, V c, V d, double out, Colour k, Stuff s) {
    V n=cross(c-a,d-b); if (dot(n,n)<1e-9) return; n=unit(n); const V q[4]{a+n*out,b+n*out,c+n*out,d+n*out}, f[4]{a,b,c,d}; m.quad(q[0],q[1],q[2],q[3],k,s);
    for (int i=0;i<4;++i) { const int j=(i+1)%4; if (dot(f[j]-f[i],f[j]-f[i])>1e-5) m.quad(f[i],f[j],q[j],q[i],k,s); }
}
/// A post that draws water out of the air: `kind` 0 slim, 1 with drums, 2 low and thick.
inline Mesh vaporator(int kind) {
    Mesh m; m.lit(1,0,.6,.3); const Colour k{.42,.38,.32,.3}, g{.30,.28,.25,.4}; const double H=kind==0 ? 4.6 : kind==1 ? 3.9 : 2.3; m.turned({0,0,-.2},{0,0,1},{{.42,0},{.42,.35},{.2,.42},{.2,.9}},12,k,kPaint);
    const double r=kind==2 ? .24 : .10; m.pipe({0,0,.6},{0,0,H},r,g,kMetal,10); for (int i=0;i<(kind==1 ? 3 : 2);++i) { const double z=H*(.42+.2*i); m.turned({0,0,z},{0,0,1},{{r,0},{.27,.03},{.27,.32},{r,.36}},14,k,kPaint); }
    for (int i=0;i<4;++i) { const double a=planet::kPi/2*i+.4; const V d{std::cos(a),std::sin(a),0}; m.block(d*(r+.17)+V{0,0,H*.86},{.17,.015,H*.09},g,kMetal,d,cross({0,0,1},d)); if (kind<2) m.pipe(d*.32+V{0,0,.2},d*r+V{0,0,H*.4},.022,g,kMetal,5); }
    m.pipe({0,0,H},{0,0,H+.9},.02,g,kMetal,5); m.pipe({.06,0,H},{.06,0,H+.5},.012,g,kMetal,4); return m;
}
/// Somebody in a long cloak, feet at 0, looking along +x. `small`: the clinkers of the machine (Clinkers.h has those who move), the head wound in pale strips deep in the hood, one narrow shining slit; the others go bareheaded, with a cloth or a hat by the seed.
inline Mesh cloaked(double tall, Colour k, bool small, unsigned seed) {
    Mesh m; m.lit(1,0,.3,.8); const double h=tall, w=small ? .205*h : .150*h, flat=small ? .9 : .66; const auto oval=[&](std::size_t from, double sx, double cx) { for (std::size_t i=from;i<m.points.size();++i) m.points[i].x=float(cx+(m.points[i].x-cx)*sx); };
    // Cloth down to the ground, wider at the shoulders than at the waist; a belt.
    const auto line=small ? std::vector<std::array<double,2>>{{w*1.02,0},{w*.98,h*.12},{w*.86,h*.45},{w*.84,h*.60},{w*.72,h*.70},{w*.40,h*.76}} : std::vector<std::array<double,2>>{{w*1.05,.02*h},{w*.98,h*.15},{w*.84,h*.42},{w*.76,h*.56},{w*.92,h*.68},{w*1.05,h*.76},{w*.92,h*.805},{w*.42,h*.835},{w*.34,h*.87}};
    // The cloth falls in folds: deep at the hem, gathered by the belt, gone at the shoulders. A cape over them, torn at its edge.
    const auto wide=[&](double z) { for (std::size_t i=1;i<line.size();++i) if (z<=line[i][1]) { const double t=(z-line[i-1][1])/(line[i][1]-line[i-1][1]); return line[i-1][0]+(line[i][0]-line[i-1][0])*t; } return line.back()[0]; }; const double p1=6.28*dice(seed,31), p2=6.28*dice(seed,32), swing=.06*(dice(seed,33)-.5);
    const auto fold=[&](double a, double z) { const double low=1-std::clamp(z/(.74*h),0.,1.), much=.035+.085*low; return 1+much*(.55*std::sin(9*a+p1+2.2*low)+.30*std::sin(14*a+p2-1.7*low)+.35*std::sin(5*a+p2)*low); };
    m.sheet(56,16,[&](double u, double v) { const double a=2*planet::kPi*u, z=line[0][1]+(line.back()[1]-line[0][1])*v, r=wide(z)*fold(a,z); return V{r*std::cos(a)*flat+swing*h*(1-v)*(1-v),r*std::sin(a),z+.012*h*(1-v)*std::sin(5*a+p1)}; },k,kCloth);
    { const double zb=h*(small ? .47 : .55); m.sheet(28,2,[&](double u, double v) { const double a=2*planet::kPi*u, r=wide(zb)*1.07+.004; return V{r*std::cos(a)*flat+swing*h*.15,r*std::sin(a),zb+.034*h*v}; },k*.45,kCloth); if (!small) m.block({wide(zb)*flat*1.1,.35*w,zb-.01*h},{.02,.045,.05},k*.35,kCloth); }
    const double z0=h*(small ? .56 : .66), z1=h*(small ? .775 : .845); m.sheet(44,6,[&](double u, double v) { const double a=2*planet::kPi*u, z=z0+(z1-z0)*v+(1-v)*.022*h*(std::sin(3*a+p2)+.6*noise({4*std::cos(a),4*std::sin(a),double(seed)},seed)), r=((small ? 1.10 : 1.30)*(1-v*v)+.42*v*v)*w*(1+.05*(1-v)*std::sin(11*a+p1)); return V{r*std::cos(a)*flat*1.04,r*std::sin(a),z}; },k*(.78+.4*dice(seed,34)),kCloth);
    if (small) { const V c{.015*h,0,h*.80}; const double r=.132*h; const auto from=m.points.size(); m.turned({c.x,0,c.z-r*.95},{0,0,1},{{r*.9,0},{r*1.05,r*.5},{r*1.0,r*1.0},{r*.80,r*1.45},{r*.45,r*1.72},{0,r*1.80}},16,k,kCloth); oval(from,1.12,c.x); for (std::size_t i=from;i<m.points.size();++i) if (m.points[i].x>c.x) m.points[i].x=float(c.x+(m.points[i].x-c.x)*.62); const V d=unit({1,0,-.14}); m.turned(c+d*(r*.72),d,{{r*.88,0},{r*.84,r*.52},{r*.72,r*.62},{r*.66,r*.50},{r*.64,0}},20,k*.8,kCloth);
        // The strips lie one over the other, each a little askew; the slit goes round the front of them.
        const Colour pale{.40,.35,.27,.05}; const V o=c+V{r*.54,0,-r*.08}; const auto ball=[&](double z) { return r*.63*std::sqrt(std::max(0.,1-z*z*.72)); }; for (int i=0;i<9;++i) { const double za=-1.+.222*i, zb=za+.27, lean=.26*(dice(seed,unsigned(50+i))-.5); m.sheet(24,2,[&](double u, double v) { const double a=2*planet::kPi*u, z=std::clamp(za+(zb-za)*v,-1.,1.), q=ball(z)*(1.075-.09*v); return V{o.x+q*std::cos(a),o.y+q*std::sin(a),o.z+r*.72*z+r*lean*std::sin(a)}; },pale*(.5+.6*dice(seed,unsigned(60+i))),kCloth); }
        const auto band=[&](double half, double tall_, double out, Colour q, Stuff t) { m.sheet(12,1,[&](double u, double v) { const double a=(2*u-1)*half, z=.12+tall_*(v-.5), e=ball(z)*out; return V{o.x+e*std::cos(a),o.y+e*std::sin(a),o.z+r*.72*z}; },q,t); }; band(1.0,.20,1.09,kSoot*.6,kDark); band(.86,.065,1.105,{.45,.80,1,1},kLamp); }
    else { const double r=.062*h; const V c{.02*h,0,h*.925}; const double q=dice(seed,3); const Colour skin=q<.4 ? Colour{.30,.17,.10,.35} : q<.7 ? Colour{.46,.29,.19,.35} : Colour{.14,.08,.05,.35}, hair{.05,.035,.025,.3}; m.pipe({.005*h,0,h*.83},{.015*h,0,h*.89},.034*h,skin,kPaint,9); const auto from=m.points.size(); m.turned({c.x,0,c.z-r*1.2},{0,0,1},{{0,0},{r*.55,r*.12},{r*.82,r*.6},{r*.92,r*1.2},{r*.86,r*1.75},{r*.52,r*2.2},{0,r*2.34}},14,skin,kCloth); oval(from,1.12,c.x);
        const double cap=dice(seed,4); const auto top=m.points.size(); if (cap<.45) { m.turned({c.x-r*.22,0,c.z-r*.55},{0,0,1},{{r*.9,0},{r*1.05,r*.6},{r*1.0,r*1.2},{r*.6,r*1.68},{0,r*1.82}},14,cap<.2 ? hair : k*.8,kCloth); } else if (cap<.75) { m.turned({c.x-r*.1,0,c.z-r*1.5},{0,0,1},{{r*1.5,0},{r*1.2,r*.5},{r*1.05,r*1.4},{r*1.06,r*2.2},{r*.7,r*2.72},{0,r*2.86}},14,k,kCloth); m.turned({c.x+r*.72,0,c.z+r*.05},{1,0,-.1},{{r*.78,0},{r*.62,r*.30},{0,r*.34}},12,skin*.8,kCloth); } else m.turned({c.x-r*.05,0,c.z+r*.55},{0,0,1},{{r*1.9,-.1*r},{r*1.85,0},{r*.95,r*.12},{r*.9,r*.75},{0,r*.85}},16,kUmber,kCloth); (void)top; }
    // Sleeves, elbows bent, hands.
    for (int i:{-1,1}) { const double q=dice(seed,unsigned(i+13)); const V a{0,i*w*.92,h*(small ? .66 : .775)}, e{w*(.05+.35*q),i*w*(small ? 1.12 : 1.28),h*(small ? .50 : .60)}, o=small ? V{w*(1.12+.1*q),i*w*.10,h*(.47+.02*i*q)} : V{w*(.75+.7*q),i*w*(.95-.4*q),h*(.52+.10*q)}; const double r=small ? .044*h : .034*h; m.pipe(a,e,r*1.12,k,kCloth,8); m.turned(e,unit(o-e),{{0,-r},{r*.98,-r*.4},{r*1.1,0},{r*1.45,std::sqrt(dot(o-e,o-e))},{r*.7,std::sqrt(dot(o-e,o-e))-.01}},9,k,kCloth); m.turned(o,unit(o-e),{{r*.6,-.02},{r*.62,r*.8},{0,small ? r*.9 : r*1.7}},7,small ? k*.35 : Colour{.33,.2,.13,.3},kCloth); }
    return m;
}
inline Mesh crate(double x, double y, double z, Colour k, Stuff s) { Mesh m; m.lit(1,0,.7,.2); m.block({0,0,z/2},{x/2,y/2,z/2},k,s); for (int i:{-1,1}) m.block({i*x*.32,0,z/2},{.03,y/2+.015,z/2+.012},k*.8,s); return m; }
inline Mesh barrel(double r, double h, Colour k, Stuff s) { Mesh m; m.lit(1,0,.7,.2); m.turned({0,0,0},{0,0,1},{{r*.94,0},{r,.03},{r,h*.32},{r*1.04,h*.34},{r,h*.36},{r,h*.65},{r*1.04,h*.67},{r,h*.69},{r,h-.03},{r*.9,h},{0,h-.02}},14,k,s); return m; }

inline Site farm();     // FarmForm.h: origin at the farm of planet/Sites.h
inline Site crawler();// CrawlerForm.h: origin in the middle of the machine on the ground, its nose along +x
inline Site town();// TownForm.h: origin in the middle of the town
} // namespace genesis::world::hamlet

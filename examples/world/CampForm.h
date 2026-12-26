#pragma once
// The forms of a small camp of settlers, counted from numbers: shelters of cloth over hoops, a greenhouse, tables of solar cells, a mast, a drill for water,
// rovers and the lander they came in. No model is loaded, and nothing repeats the look of a film: every size is chosen here. Camp.h draws it.
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace genesis::world::camp {

struct V { double x=0, y=0, z=0; };
inline V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V operator-(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline V unit(V a) { const double l=std::sqrt(dot(a,a)); return l>0 ? a*(1/l) : V{0,0,1}; }

/// What a surface is made of; the shader of Camp.h draws the grain of each.
enum Stuff : std::uint8_t { kPaint, kCloth, kCells, kGlass, kLamp, kMetal, kRubber, kFilm, kFire, kStuffs };
/// Metres; x to the right, y forward, z up, zero on the ground. n: the normal and the stuff; c: the root of the reflectance and the gloss.
struct Point { float x, y, z; std::uint8_t n[4], c[4]; float u, v; };
static_assert(sizeof(Point)==28);
struct Colour { double r, g, b, gloss=.4; };

struct Mesh {
    std::vector<Point> points; std::vector<std::uint32_t> index; V low{1e9,1e9,1e9}, high{-1e9,-1e9,-1e9}, lead{0,0,0};      // lead: where the seam of a round body lies, square to this and to its axis; nought: as the axis has it. What swings wants the same seam all the way
    std::uint32_t point(V p, V n, Colour c, Stuff s, double u, double v) {
        const auto b=[](double q) { return std::uint8_t(std::lround(std::clamp(q,0.,1.)*255)); };
        points.push_back({float(p.x),float(p.y),float(p.z),{b(n.x*.5+.5),b(n.y*.5+.5),b(n.z*.5+.5),std::uint8_t(s)},{b(std::sqrt(c.r)),b(std::sqrt(c.g)),b(std::sqrt(c.b)),b(c.gloss)},float(u),float(v)});
        low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)}; high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)}; return std::uint32_t(points.size()-1);
    }
    void face(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) { index.insert(index.end(),{a,b,c,a,c,d}); }
    /// Corners against the clock as seen from outside.
    void quad(V a, V b, V c, V d, Colour k, Stuff s) {
        const V n=unit(cross(b-a,d-a)); const double w=std::sqrt(dot(b-a,b-a)), h=std::sqrt(dot(d-a,d-a));
        const auto i=point(a,n,k,s,0,0); point(b,n,k,s,w,0); point(c,n,k,s,w,h); point(d,n,k,s,0,h); face(i,i+1,i+2,i+3);
    }
    /// A block with its own axes; the edges are cut, so they catch the light.
    void block(V at, V half, Colour k, Stuff s, V X={1,0,0}, V Y={0,1,0}, double cut=.02) {
        const V Z=unit(cross(X,Y)); cut=std::min(cut,.4*std::min({half.x,half.y,half.z}));
        const auto P=[&](double x, double y, double z) { return at+X*x+Y*y+Z*z; };
        const V ax[3]{X,Y,Z}; const double h[3]{half.x,half.y,half.z};
        for (int a=0;a<3;++a) for (int g=-1;g<=1;g+=2) {
            const int b=(a+1)%3, c=(a+2)%3; const auto Q=[&](double u, double v) { return at+ax[a]*(g*h[a])+ax[b]*(u*(h[b]-cut))+ax[c]*(v*(h[c]-cut)); };
            if (g>0) quad(Q(-1,-1),Q(1,-1),Q(1,1),Q(-1,1),k,s); else quad(Q(-1,-1),Q(-1,1),Q(1,1),Q(1,-1),k,s);
        }
        if (cut<=0) return;
        for (int a=0;a<3;++a) { const int b=(a+1)%3, c=(a+2)%3; for (int g=-1;g<=1;g+=2) for (int q=-1;q<=1;q+=2) {      // twelve edges along a
            const auto Q=[&](double along, bool first) { return at+ax[a]*(along*(h[a]-cut))+ax[b]*(g*(h[b]-(first ? 0 : cut)))+ax[c]*(q*(h[c]-(first ? cut : 0))); };
            if (g*q>0) quad(Q(-1,true),Q(1,true),Q(1,false),Q(-1,false),k,s); else quad(Q(-1,false),Q(1,false),Q(1,true),Q(-1,true),k,s); } }
        for (int i=0;i<8;++i) { const double x=i&1 ? 1 : -1, y=i&2 ? 1 : -1, z=i&4 ? 1 : -1; const V a=P(x*h[0],y*(h[1]-cut),z*(h[2]-cut)), b=P(x*(h[0]-cut),y*h[1],z*(h[2]-cut)), c=P(x*(h[0]-cut),y*(h[1]-cut),z*h[2]), n=unit(X*x+Y*y+Z*z);
            const auto j=point(a,n,k,s,0,0); point(b,n,k,s,cut,0); point(c,n,k,s,0,cut); if (x*y*z>0) index.insert(index.end(),{j,j+1,j+2}); else index.insert(index.end(),{j,j+2,j+1}); }
    }
    /// A round body: pairs of radius and way along the axis. Corners sharper than 35 degrees stay sharp.
    void turned(V at, V axis, std::vector<std::array<double,2>> line, int sides, Colour k, Stuff s) {
        const V Z=unit(axis), X=unit(cross(dot(lead,lead)>0 && std::fabs(dot(lead,Z))<.9 ? lead : std::fabs(Z.z)>.9 ? V{1,0,0} : V{0,0,1},Z)), Y=cross(Z,X); double v=0;
        const auto slope=[&](std::size_t i) { const double dr=line[i+1][0]-line[i][0], dz=line[i+1][1]-line[i][1], l=std::max(std::hypot(dr,dz),1e-9); return std::array<double,2>{dz/l,-dr/l}; };
        for (std::size_t i=0;i+1<line.size();++i) {
            const auto m=slope(i); auto a=m, b=m; const auto soft=[&](std::array<double,2>& n, std::size_t j) { const auto o=slope(j); if (o[0]*m[0]+o[1]*m[1]>.82) { n={n[0]+o[0],n[1]+o[1]}; const double l=std::hypot(n[0],n[1]); n={n[0]/l,n[1]/l}; } };
            if (i) soft(a,i-1); if (i+2<line.size()) soft(b,i+1);
            const double l=std::hypot(line[i+1][0]-line[i][0],line[i+1][1]-line[i][1]), wide=2*planet::kPi*std::max(line[i][0],line[i+1][0]); std::uint32_t last=0;
            for (int q=0;q<=sides;++q) { const double t=2*planet::kPi*q/sides; const V r=X*std::cos(t)+Y*std::sin(t);
                const auto j=point(at+r*line[i][0]+Z*line[i][1],r*a[0]+Z*a[1],k,s,wide*q/sides,v); point(at+r*line[i+1][0]+Z*line[i+1][1],r*b[0]+Z*b[1],k,s,wide*q/sides,v+l); if (q) face(last,j,j+1,last+1); last=j; }
            v+=l;
        }
    }
    void pipe(V a, V b, double r, Colour k, Stuff s, int sides=8) { const V d=b-a; turned(a,d,{{0,0},{r,0},{r,std::sqrt(dot(d,d))},{0,std::sqrt(dot(d,d))}},sides,k,s); }
};

inline constexpr Colour kWhite{.62,.60,.55,.35}, kSand{.50,.43,.33,.2}, kOchre{.52,.22,.05,.35}, kGraphite{.060,.062,.066,.45}, kSteel{.55,.55,.54,.6}, kTyre{.030,.029,.028,.1}, kPane{.02,.025,.03,.95}, kCell{.012,.018,.045,.9}, kGlow{1,.80,.52,1}, kBlue{.06,.15,.24,.4};

/// Half an ellipse over the ground, `t` from 0 at the right foot to 1 at the left one; the feet stand straight.
inline V hoop(double t, double half, double high) { const double a=planet::kPi*t, c=std::cos(a), s=std::sin(a); const double p=.82; return {half*std::copysign(std::pow(std::fabs(c),p),c),0,high*std::pow(s,p)}; }

/// A shelter: cloth over hoops, hard ends with a door, a porch, sand bags along its sides. Origin in its middle, the door looks along +y.
inline Mesh hall(double half, double length, double high, Colour cloth, Stuff stuff, int hoops, bool bags, bool door=true) {
    Mesh m; const double deck=.32, L=length/2; constexpr int kRound=28; const int spans=(hoops-1)*4;
    // Cloth sinks a little between its hoops.
    const auto at=[&](int i, int j) { const double y=-L+length*i/spans, sag=std::sin(planet::kPi*(i%4)/4.)*.07; V p=hoop(double(j)/kRound,half-sag,high-sag); return V{p.x,y,p.z+deck}; };
    const auto base=std::uint32_t(m.points.size()); double u=0;
    for (int j=0;j<=kRound;++j) { if (j) u+=std::sqrt(dot(at(0,j)-at(0,j-1),at(0,j)-at(0,j-1))); for (int i=0;i<=spans;++i) {
        const V dy=at(std::min(i+1,spans),j)-at(std::max(i-1,0),j), dt=at(i,std::min(j+1,kRound))-at(i,std::max(j-1,0)); m.point(at(i,j),unit(cross(dy,dt))*-1.,cloth,stuff,double(i)/4,u); } }
    for (int j=0;j<kRound;++j) for (int i=0;i<spans;++i) { const auto a=base+std::uint32_t(j*(spans+1)+i); m.face(a,a+std::uint32_t(spans)+1,a+std::uint32_t(spans)+2,a+1); }
    for (int h=0;h<hoops;++h) { const double y=-L+length*h/(hoops-1); for (int j=0;j<kRound;++j) { V a=hoop(double(j)/kRound,half+.02,high+.02), b=hoop(double(j+1)/kRound,half+.02,high+.02); a.y=b.y=y; a.z+=deck; b.z+=deck; m.pipe(a,b,.045,kSteel,kMetal,6); } }
    for (int g=-1;g<=1;g+=2) {      // the ends
        const double y=g*(L+.01); const Colour wall=stuff==kFilm ? Colour{.58,.60,.56,.5} : kWhite; const auto mid=m.point({0,y,deck+high*.4},{0,double(g),0},wall,kPaint,0,high*.4);
        for (int j=0;j<=kRound;++j) { const V p=hoop(double(j)/kRound,half,high); m.point({p.x,y,p.z+deck},{0,double(g),0},wall,kPaint,p.x,p.z); }
        for (int j=0;j<kRound;++j) { const auto a=mid+1+std::uint32_t(j); if (g>0) m.index.insert(m.index.end(),{mid,a+1,a}); else m.index.insert(m.index.end(),{mid,a,a+1}); }
        for (int k=-1;k<=1;k+=2) { const double x=k*half*.56, z=deck+high*.50; m.turned({x,y,z},{0,double(g),0},{{0,.03},{.27,.03}},20,kPane,kGlass); m.turned({x,y,z},{0,double(g),0},{{.27,.0},{.27,.06},{.34,.06},{.36,0}},20,kGraphite,kMetal); }
    }
    m.block({0,0,deck/2-.35},{half+.12,L+.12,deck/2+.35},kGraphite,kMetal,{1,0,0},{0,1,0},.03);          // the floor; its foot goes into a slope
    if (door) {
        const double y=L; m.block({0,y+.03,deck+1.03},{.52,.05,1.03},kOchre,kPaint); m.block({0,y+.09,deck+1.40},{.17,.02,.26},kPane,kGlass); m.block({.38,y+.10,deck+1.0},{.03,.03,.10},kSteel,kMetal);
        for (int k=-1;k<=1;k+=2) { m.block({k*.60,y+.05,deck+1.06},{.06,.09,1.12},kGraphite,kMetal); m.pipe({k*.95,y+1.55,-.5},{k*.95,y+1.55,deck+2.25},.03,kSteel,kMetal); m.pipe({k*.95,y,deck+2.45},{k*.95,y+1.6,deck+2.25},.025,kSteel,kMetal); }
        m.quad({-1.05,y+1.7,deck+2.27},{1.05,y+1.7,deck+2.27},{1.05,y,deck+2.50},{-1.05,y,deck+2.50},kSand,kCloth); m.quad({-1.05,y,deck+2.48},{1.05,y,deck+2.48},{1.05,y+1.7,deck+2.25},{-1.05,y+1.7,deck+2.25},kSand,kCloth);
        m.block({0,y+.85,deck-.05},{.98,.80,.05},kSteel,kMetal); for (int i=0;i<2;++i) m.block({0,y+1.85+.30*i,deck-.14-.12*i},{.70,.16,.03},kSteel,kMetal); m.block({0,y+.45,deck+2.32},{.26,.05,.03},kGlow,kLamp);
    }
    if (bags) for (int g=-1;g<=1;g+=2) for (int row=0;row<2;++row) for (int i=0;i<int(length/.62)-row;++i) {
        const double y=-L+.36+.62*(i+row*.5), x=g*(half+.36-row*.09); m.turned({x,y-.31,.10+row*.17},{.04*((i*7+row)%3-1),1,.02*((i*5)%3-1)},{{0,0},{.10,.02},{.145,.10},{.15,.31},{.145,.52},{.10,.60},{0,.62}},8,kSand,kCloth); }
    if (stuff==kCloth) {      // the machine that keeps the air inside warm, and its pipes
        m.block({half+1.15,-L*.45,.42},{.42,.62,.72},kWhite,kPaint,{1,0,0},{0,1,0},.04); m.turned({half+1.58,-L*.45,.55},{1,0,0},{{0,0},{.30,0},{.33,.03},{.33,.05}},18,kGraphite,kMetal);
        for (int k=-1;k<=1;k+=2) m.pipe({half-.15,-L*.45+k*.3,.85},{half+.9,-L*.45+k*.3,.85},.09,kGraphite,kRubber,10);
        m.pipe({-half*.35,-L*.7,deck+high*.9},{-half*.35,-L*.7,deck+high+.75},.012,kGraphite,kMetal,5); m.turned({half*.3,L*.35,deck+high*.94},{0,0,1},{{.12,0},{.12,.22},{.20,.24},{.20,.32},{0,.36}},12,kSteel,kMetal);
    }
    return m;
}

/// A table of cells, 6.2 by 3 m, that looks along -y and is tilted by so many degrees.
inline Mesh cells(double tilt) {
    Mesh m; const double a=tilt*planet::kPi/180, c=std::cos(a), s=std::sin(a), W=3.1, H=1.5, mid=.75+H*s; const V Y{0,c,s}, Z{0,-s,c}; const V at{0,0,mid};
    m.block(at-Z*.05,{W,H,.03},kSteel,kMetal,{1,0,0},Y,.008);
    for (int i=0;i<3;++i) for (int j=0;j<2;++j) { const V p=at+V{(i-1)*2.06,0,0}+Y*((j-.5)*1.49)+Z*.05;      // on rails: from afar two sheets closer than this would show through each other
        const V x{.99,0,0}, y=Y*.71; m.quad(p-x-y,p+x-y,p+x+y,p-x+y,kCell,kCells); }
    for (int i=-1;i<=1;i+=2) { const double x=i*2.1; const V low=at-Y*1.15, up=at+Y*1.15; m.pipe({x,low.y,-.6},{x,low.y,low.z-.02},.035,kSteel,kMetal); m.pipe({x,up.y,-.6},{x,up.y,up.z-.02},.035,kSteel,kMetal); m.pipe({x,low.y,.12},{x,up.y,up.z-.1},.022,kSteel,kMetal,6); }
    m.block({2.5,H*c*.6,.38},{.16,.10,.22},kWhite,kPaint); return m;
}

/// A lattice mast with a dish, whips and ropes.
inline Mesh mast(double high) {
    Mesh m; const auto leg=[&](int k, double z) { const double t=2*planet::kPi*k/3, r=.30-.16*z/high; return V{r*std::cos(t),r*std::sin(t),z}; };
    for (int k=0;k<3;++k) { m.pipe(leg(k,-.6),leg(k,high),.024,kSteel,kMetal,6); for (int i=0;i<int(high/.6);++i) { m.pipe(leg(k,i*.6),leg((k+1)%3,(i+1)*.6),.010,kSteel,kMetal,4); m.pipe(leg(k,i*.6),leg((k+1)%3,i*.6),.010,kSteel,kMetal,4); }
        const double t=2*planet::kPi*(k+.5)/3; for (double z:{high*.55,high*.95}) m.pipe({.15*std::cos(t),.15*std::sin(t),z},{high*.5*std::cos(t),high*.5*std::sin(t),-.2},.010,kSteel,kMetal,4); m.pipe({high*.5*std::cos(t),high*.5*std::sin(t),-.4},{high*.49*std::cos(t),high*.49*std::sin(t),.22},.03,kOchre,kPaint,6); }
    std::vector<std::array<double,2>> bowl; for (int i=0;i<=8;++i) { const double r=.85*i/8; bowl.push_back({r,.42*r*r/.85}); } const V at{0,-.35,high*.78}, to=unit({.25,-1,.55});
    for (int i=8;i>=0;--i) bowl.push_back({.85*i/8.,.42*.85*(i/8.)*(i/8.)-.03}); m.turned(at,to,bowl,28,kWhite,kPaint); for (int k=0;k<3;++k) { const double t=2*planet::kPi*k/3; const V X=unit(cross({0,0,1},to)), Y=cross(to,X); m.pipe(at+(X*std::cos(t)+Y*std::sin(t))*.8+to*.34,at+to*.72,.010,kSteel,kMetal,4); }
    m.turned(at+to*.68,to,{{0,0},{.05,0},{.05,.10},{0,.10}},10,kGraphite,kMetal); m.pipe({0,0,high*.78},at,.04,kSteel,kMetal);
    m.pipe({.12,0,high-.2},{.12,0,high+1.6},.012,kGraphite,kMetal,5); m.pipe({-.12,.05,high-.2},{-.12,.05,high+1.1},.010,kGraphite,kMetal,5); m.turned({0,0,high},{0,0,1},{{0,0},{.06,0},{.06,.10},{0,.13}},10,{1,.12,.05,1},kLamp); return m;
}

/// Wind, heat, light and rain are measured here.
inline Mesh weather() {
    Mesh m; m.pipe({0,0,-.5},{0,0,3.1},.035,kSteel,kMetal); for (int k=0;k<3;++k) { const double t=2*planet::kPi*k/3+.4; m.pipe({0,0,1.3},{1.0*std::cos(t),1.0*std::sin(t),-.3},.018,kSteel,kMetal,6); }
    m.pipe({-.8,0,2.9},{.8,0,2.9},.018,kSteel,kMetal,6); m.pipe({-.8,0,2.9},{-.8,0,3.2},.012,kGraphite,kMetal,6); for (int k=0;k<3;++k) { const double t=2*planet::kPi*k/3; const V c{-.8+.16*std::cos(t),.16*std::sin(t),3.2}; m.pipe({-.8,0,3.2},c,.006,kGraphite,kMetal,4); m.turned(c,{-std::sin(t),std::cos(t),0},{{0,-.045},{.035,-.03},{.045,0},{.035,-.028},{0,-.040}},8,kGraphite,kMetal); }
    m.pipe({.8,0,2.9},{.8,0,3.15},.012,kGraphite,kMetal,6); m.block({.86,0,3.18},{.20,.006,.05},kOchre,kPaint); for (int i=0;i<6;++i) m.turned({0,-.32,1.75+.06*i},{0,0,1},{{.035,0},{.11,-.02},{.11,-.01},{.035,.02}},14,kWhite,kPaint); m.pipe({0,0,1.9},{0,-.32,1.9},.015,kSteel,kMetal,6);
    m.block({0,.12,1.35},{.17,.09,.22},kWhite,kPaint); m.block({.0,-.30,2.35},{.26,.20,.012},kCell,kCells,{1,0,0},unit({0,.7,.7}),.004); return m;
}

/// Water: a tank on a cradle and a tripod that drills for it.
inline Mesh tank() {
    Mesh m; m.turned({0,-2.0,1.25},{0,1,0},{{0,0},{.45,.05},{.80,.22},{.95,.50},{.95,3.50},{.80,3.78},{.45,3.95},{0,4.0}},30,kWhite,kPaint); for (double y:{-1.2,1.2}) { m.block({0,y,.15},{.85,.12,.55},kGraphite,kMetal); m.turned({0,y-.05,1.25},{0,1,0},{{.95,0},{.97,0},{.97,.10},{.95,.10}},30,kSteel,kMetal); }
    m.block({0,0,2.24},{.28,.28,.06},kSteel,kMetal); m.pipe({0,2.0,.9},{0,2.5,.9},.05,kBlue,kPaint); m.pipe({0,2.5,.94},{0,2.5,-.3},.05,kBlue,kPaint); m.block({0,-2.02,1.25},{.36,.02,.36},kBlue,kPaint); return m;
}
inline Mesh drill() {
    Mesh m; const V top{0,0,6.2}; for (int k=0;k<3;++k) { const double t=2*planet::kPi*k/3+.5; const V foot{1.7*std::cos(t),1.7*std::sin(t),-.2}, dir=top-foot; m.pipe(foot-dir*.05,top,.055,kOchre,kPaint); m.turned({foot.x,foot.y,.0},{0,0,1},{{.22,-.3},{.22,.05},{.06,.10}},12,kSteel,kMetal); const double q=2*planet::kPi*(k+1)/3+.5; m.pipe(foot+dir*.3,V{1.7*std::cos(q),1.7*std::sin(q),-.2}*(.7)+top*.3,.022,kSteel,kMetal,6); }
    m.pipe({0,0,-.5},{0,0,5.6},.06,kSteel,kMetal,10); m.block({0,0,3.0},{.24,.24,.38},kGraphite,kMetal); m.turned({0,0,5.7},{1,0,0},{{0,-.06},{.18,-.06},{.18,.06},{0,.06}},14,kGraphite,kMetal); m.turned({0,0,0},{0,0,1},{{.35,-.4},{.35,.14},{.18,.16},{.18,.02}},18,kSteel,kMetal);
    m.block({1.9,-1.1,.35},{.55,.38,.62},kOchre,kPaint,{1,0,0},{0,1,0},.05); m.pipe({1.4,-1.0,.4},{.3,-.1,.12},.045,kGraphite,kRubber); m.turned({0,0,0},{0,0,1},{{2.4,-.3},{1.5,.10},{.9,.16},{.5,.12}},22,kSand,kCloth); return m;
}
/// Boxes of what they brought. The number says which heap.
inline Mesh crates(int which) {
    Mesh m; std::uint32_t h=std::uint32_t(which)*2654435761u+77u; const auto r=[&] { h^=h<<13; h^=h>>17; h^=h<<5; return double(h>>8)/16777216.; };
    double x=0; for (int i=0;i<3;++i) { const double w=.42+.35*r(), d=.40+.2*r(), z=.26+.2*r(); double low=0; const Colour c=r()<.45 ? kWhite : r()<.5 ? kOchre : kGraphite; const int high=r()<.4 ? 2 : 1;
        for (int k=0;k<high;++k) { const double t=(r()-.5)*.25; const V X{std::cos(t),std::sin(t),0}, Y{-std::sin(t),std::cos(t),0}, at{x+w,(r()-.5)*.3,low+z}; m.block(at,{w,d,z},c,kPaint,X,Y,.035); for (int g=-1;g<=1;g+=2) { m.block(at+X*(g*w*.55),{.03,d+.012,z+.012},kSteel,kMetal,X,Y,.004); m.block(at+X*(g*(w+.01))+V{0,0,z*.3},{.02,.12,.02},kGraphite,kMetal,X,Y,.004); } low+=2*z+.02; } x+=2*w+.12+.3*r(); }
    for (auto& p:m.points) { p.x-=float(x/2); } m.low.x-=x/2; m.high.x-=x/2; return m;
}
/// Six wheels, a cabin with panes, a bed behind; it looks along +y.
inline Mesh rover() {
    Mesh m; for (int g=-1;g<=1;g+=2) for (int i=0;i<3;++i) { const V at{g*1.02,-1.45+1.45*i,.46}; m.turned(at-V{g*.17,0,0},{double(g),0,0},{{0,0},{.30,0},{.40,.0},{.455,.05},{.46,.17},{.455,.29},{.40,.34},{.30,.32},{.28,.24},{0,.22}},26,kTyre,kRubber); m.turned(at+V{g*.10,0,0},{double(g),0,0},{{.0,.06},{.12,.05},{.26,-.02},{.28,.06}},14,kSteel,kMetal);
        for (int t=0;t<22;++t) { const double a=2*planet::kPi*t/22; const V r{0,std::cos(a),std::sin(a)}; m.block(at+r*.462,{.16,.018,.018},kTyre,kRubber,{1,0,0},unit(cross(r,V{1,0,0})),.004); } m.pipe({g*.5,at.y,.62},at,.05,kGraphite,kMetal); }
    m.block({0,0,.78},{.74,2.05,.13},kGraphite,kMetal,{1,0,0},{0,1,0},.04); m.block({0,1.02,1.30},{.80,.92,.40},kWhite,kPaint,{1,0,0},{0,1,0},.10); m.block({0,.92,1.93},{.72,.72,.25},kWhite,kPaint,{1,0,0},{0,1,0},.10);
    m.block({0,1.655,1.90},{.62,.02,.18},kPane,kGlass); for (int g=-1;g<=1;g+=2) { m.block({g*.735,.95,1.90},{.02,.48,.17},kPane,kGlass); m.block({g*.55,1.955,1.18},{.11,.02,.07},kGlow,kLamp); m.pipe({g*.60,.25,2.22},{g*.60,1.5,2.22},.02,kSteel,kMetal,6); m.block({g*.76,-1.05,1.12},{.03,.95,.20},kOchre,kPaint); }
    m.block({0,-1.98,1.12},{.76,.03,.20},kOchre,kPaint); m.block({-.15,-1.2,1.17},{.42,.36,.26},kGraphite,kPaint); m.block({.32,-.55,1.08},{.30,.30,.17},kWhite,kPaint); m.pipe({.62,.2,2.1},{.62,.2,3.2},.010,kGraphite,kMetal,5); m.block({0,.92,2.25},{.45,.45,.02},kCell,kCells,{1,0,0},{0,1,0},.006); return m;
}
/// What they came down in: eight sides, four legs, tanks, a ramp along +y.
inline Mesh lander() {
    Mesh m; m.turned({0,0,2.1},{0,0,1},{{0,0},{1.9,0},{2.35,.35},{2.35,1.75},{1.75,2.9},{1.05,3.35},{0,3.45}},8,kWhite,kPaint); m.turned({0,0,2.0},{0,0,1},{{0,0},{1.75,0},{1.9,.1}},8,kGraphite,kMetal); m.turned({0,0,3.8},{0,0,1},{{2.42,0},{2.42,.10},{2.30,.12}},8,kOchre,kPaint);
    for (int k=0;k<4;++k) { const double t=planet::kPi*(.25+.5*k); const V r{std::cos(t),std::sin(t),0}, foot=r*4.1; m.pipe(r*2.1+V{0,0,3.0},foot+V{0,0,.25},.09,kSteel,kMetal,10); for (int g=-1;g<=1;g+=2) { const V s{-r.y*g,r.x*g,0}; m.pipe(r*1.9+s*.9+V{0,0,2.2},foot*.86+V{0,0,.85},.045,kSteel,kMetal); } m.turned(foot,{0,0,1},{{0,-.35},{.48,-.35},{.52,.04},{.30,.12},{.10,.26},{0,.26}},18,kGraphite,kMetal);
        const double q=planet::kPi*.5*k; if (k!=1) m.turned(V{std::cos(q),std::sin(q),0}*2.45+V{0,0,2.35},{0,0,1},{{0,0},{.30,.08},{.46,.30},{.46,1.10},{.30,1.32},{0,1.40}},18,kSteel,kMetal);
        const V e=r*.95+V{0,0,2.0}; m.turned(e,{0,0,-1},{{.14,0},{.18,.15},{.30,.45},{.42,.85},{.40,.85},{.28,.45},{.12,.12},{0,.12}},18,kGraphite,kMetal); }
    m.block({0,2.24,3.05},{.55,.05,.78},kGraphite,kPaint); const V foot{0,5.7,-.05}, top{0,2.25,2.22}, d=unit(foot-top); m.block((foot+top)*.5,{.55,std::sqrt(dot(foot-top,foot-top))/2,.04},kSteel,kMetal,{1,0,0},d*-1.,.01); for (int g=-1;g<=1;g+=2) { m.pipe(foot+V{g*.55,0,.9},top+V{g*.55,0,.9},.02,kSteel,kMetal,6); for (double q:{.05,.5,.95}) m.pipe(foot*(1-q)+top*q+V{g*.55,0,0},foot*(1-q)+top*q+V{g*.55,0,.9},.018,kSteel,kMetal,6); }
    for (int k=0;k<4;++k) { const double t=planet::kPi*(.125+.25*(k*2+1)); const V r{std::cos(t),std::sin(t),0}; m.turned(r*2.02+V{0,0,4.35},unit(r*.88+V{0,0,.46}),{{0,.0},{.24,.0}},18,kPane,kGlass); m.turned(r*1.98+V{0,0,4.33},unit(r*.88+V{0,0,.46}),{{.24,-.06},{.24,.06},{.32,.05},{.34,-.06}},18,kGraphite,kMetal); }
    m.pipe({.4,0,5.4},{.4,0,7.0},.02,kSteel,kMetal,6); m.turned({-.4,.2,5.4},unit({-.5,-.3,1}),{{0,0},{.45,.15},{.44,.17},{0,.03}},18,kWhite,kPaint); m.turned({0,0,5.5},{0,0,1},{{0,0},{.07,0},{.07,.12},{0,.15}},10,{1,.12,.05,1},kLamp); return m;
}
inline Mesh lamp() {
    Mesh m; m.pipe({0,0,-.4},{0,0,3.4},.035,kGraphite,kMetal); m.turned({0,0,0},{0,0,1},{{.22,-.3},{.22,.04},{.05,.08}},12,kGraphite,kMetal); m.pipe({0,0,3.35},{0,.55,3.45},.025,kGraphite,kMetal,6); m.block({0,.60,3.45},{.13,.22,.035},kGraphite,kMetal); m.block({0,.60,3.405},{.10,.18,.012},kGlow,kLamp); return m;
}

} // namespace genesis::world::camp
#include "PolarForm.h"
namespace genesis::world::camp {

enum Kind { kHall, kStore, kGreen, kCellTable, kMast, kWeather, kTank, kDrill, kCrateA, kCrateB, kCrateC, kRover, kLander, kLampPost, kPod, kLab, kGate, kRound, kWay, kSledge, kFlag, kKinds };
inline Mesh form(Kind k, double tilt) {
    switch (k) {
        case kHall: return hall(2.7,9.6,2.75,kWhite,kCloth,7,true); case kStore: return hall(3.4,13.5,3.5,kSand,kCloth,9,true); case kGreen: return hall(3.0,14.4,2.9,{.60,.64,.56,.6},kFilm,10,false);
        case kCellTable: return cells(tilt); case kMast: return mast(12); case kWeather: return weather(); case kTank: return tank(); case kDrill: return drill();
        case kCrateA: return crates(1); case kCrateB: return crates(2); case kCrateC: return crates(3); case kRover: return rover(); case kLander: return lander(); case kPod: return pod(9,false,false); case kLab: return pod(5,false,true); case kGate: return pod(7,true,false); case kRound: return round(); case kWay: return way(); case kSledge: return sledge(); case kFlag: return flag(); default: return lamp();
    }
}
/// Where a thing stands: metres to the east and north of the middle of the camp, degrees against the clock. lies: it leans with the ground, all others stand upright.
struct Stand { Kind kind; double x, y, turn; bool lies=false; };
/// The doors look at the yard in the middle. south: which way the star stands at noon, -1 or 1: the tables look there whatever the camp's own turn.
inline std::vector<Stand> plan(double turn, double south) {
    std::vector<Stand> s; const double t=turn*planet::kPi/180, c=std::cos(t), q=std::sin(t);
    const auto put=[&](Kind k, double x, double y, double a, bool lies=false) { s.push_back({k,x*c-y*q,x*q+y*c,a+turn,lies}); };
    put(kHall,-17,11,218); put(kHall,-6,17,190); put(kHall,6.5,16.5,168); put(kStore,-21,-5,270); put(kGreen,20,3,95);
    put(kMast,21,21,30); put(kWeather,-31,20,0); put(kTank,-13,-14.5,65); put(kDrill,-25,-19,0); put(kLander,46,-34,60);
    put(kCrateA,-7.5,-2.5,12,true); put(kCrateB,-9.5,2.5,80,true); put(kCrateC,8.5,-6,-25,true); put(kCrateB,12.5,9.0,160,true); put(kCrateA,36.5,-26,40,true); put(kCrateC,33.5,-29,-60,true);
    put(kRover,3.5,-7.5,-58,true); put(kRover,30,-21,52,true);
    for (const auto& p:{std::array<double,2>{-9,7.5},{1,9},{11,-1.5},{-7,-9},{3,-14}}) put(kLampPost,p[0],p[1],std::atan2(p[0],-p[1])*180/planet::kPi);      // the head looks at the middle
    const double face=south<0 ? 0 : 180;      // the tables stand in rows across the way to the star
    for (int j=0;j<3;++j) for (int i=0;i<5;++i) { const double x=(i-2)*7.0, y=south*(36+j*7.4); s.push_back({kCellTable,x,y,face}); }
    return s;
}

/// A station on snow (PolarForm.h): one row across the wind, `turn` is the way along it. What may drift over stands behind, down the wind.
inline std::vector<Stand> polar(double turn) {
    std::vector<Stand> s; const double t=turn*planet::kPi/180, c=std::cos(t), q=std::sin(t);
    const auto put=[&](Kind k, double x, double y, double a, bool lies=false) { s.push_back({k,x*c-y*q,x*q+y*c,a+turn,lies}); };
    put(kRound,0,0,0); for (int g=-1;g<=1;g+=2) put(kWay,g*8.2,0,0);
    put(kPod,-19.4,0,0); put(kGate,19.4,0,0); put(kWay,-30.6,0,0); put(kWay,30.6,0,0); put(kLab,-41.8,0,180); put(kPod,41.8,0,0);
    put(kMast,-14,27,20); put(kWeather,-40,24,0); put(kRover,9,-17,70,true); put(kSledge,2.5,-19.5,-108,true); put(kSledge,36,18,8,true); put(kCrateA,27,-12,15,true); put(kCrateC,31,-14,-30,true);
    for (int i=0;i<7;++i) put(kFlag,17+1.2*i,-22-7.2*i,30.*i); for (double x:{-28.,10.,52.}) put(kLampPost,x,-10.5,0);
    return s;
}

} // namespace genesis::world::camp

#pragma once
// «Капель»: a settlement in a cavern of Arrakis round a lake that is gathered from dew (docs/film-planets.md). The idea of people who live in rock and keep water is of the book,
// everything one sees is ours: the round lake under a slit in the vault, three rings of whitewashed fronts cut into the wall, harps of threads down which the dew runs.
// From numbers alone, without a video card: Worker.cpp works it out once (grow()), CisternLayer.h draws it, Cistern.h leads the camera.
// Metres; x east, y north, z up, zero on the water in the middle of the lake.
#include "CaveForm.h"
#include "HamletKit.h"

namespace genesis::world::cistern {
using cave::P3; using cave::dot; using cave::ease; using cave::length; using cave::unit; using cave::operator+; using cave::operator-; using cave::operator*;
using hamlet::Colour; using hamlet::Mesh; using hamlet::V; using hamlet::operator*;

inline constexpr float kPi=3.14159265f, kLow[3]={-80,-46,-6}, kHigh[3]={48,48,46};
/// To the sun that stands over the slit; the slit goes through the rock along it. The same numbers are in CisternLayer.h (kPlaceNumbers).
inline constexpr P3 kSun{.150f,-.575f,.8043f};
inline constexpr float kNorth=6, kWide=1.7f, kRoof=28, kLake=25.2f;                       // the slit is planned at this height; radius of the lake
struct Level { float floor, ceil, edge, front; };                     // height of a ring, of its roof; where it begins; where its fronts stand
inline constexpr Level kLevels[]{{1.3f,5.1f,25.2f,29.6f},{6.2f,10.1f,30.2f,34.1f},{11.2f,14.9f,34.7f,38.3f}};
inline constexpr float kSide=98;                                      // degrees to both sides of the north the rings reach
inline constexpr P3 kPillars[]{{-12,-10,2.1f},{14,-12,1.7f}};
/// Where the harps gather: the hub each hangs by, over the water.
inline constexpr P3 kHubs[]{{-6,4,6.2f},{8.5f,8,7.4f},{4,-9,5.4f}};
inline constexpr P3 kTunnel[]{{-76,-21,8.6f},{-62,-24.5f,7},{-48,-18.5f,5.2f},{-37,-17.5f,3.6f},{-25.5f,-11.5f,3.1f}};

/// Between some of the houses the rock itself comes down to the rings: middle and half width, degrees round the hall.
inline constexpr float kRibs[][2]{{60,3.5f},{130,4},{8,3},{167,3.2f}};
inline float ribbed(float degrees) { float k=99; for (const auto& r:kRibs) k=std::min(k,std::fabs(std::remainder(degrees-r[0],360.f))-r[1]); return k; }      // degrees to the nearest, below zero in it

inline float ground(float r) { return -4.2f*(1-ease((r-9)/16)); }      // the bed of the lake
/// The slit at the height kRoof: metres inside it, below zero beside it.
inline float slit(float x, float y) { y-=kNorth; const float u=.982f*x-.186f*y, v=.186f*x+.982f*y+1.1f*std::sin(u*.41f+.6f)+.45f*std::sin(u*1.13f); return kWide*std::sqrt(std::max(1-u*u/289,0.f))-(std::fabs(u)>17 ? std::fabs(u)-17 : 0)-std::fabs(v); }
inline float slitAt(P3 p) { const float k=(p.z-kRoof)/kSun.z; return slit(p.x-kSun.x*k,p.y-kSun.y*k); }

class Field {
public:
    explicit Field(std::uint32_t seed=11) : seed_(seed) {}
    /// Metres to the nearest wall, below zero in the rock.
    float air(P3 p) const { const float d=raw(p); return std::fabs(d)>3 ? d : d+rough(p); }
    /// How much a direction belongs to the rings, 0..1.
    static float homes(P3 p) { const float a=std::fabs(std::remainder(std::atan2(p.y,p.x)-kPi/2,2*kPi))*180/kPi; return 1-ease((a-kSide)/13); }
    float raw(P3 p) const {
        const float r=std::hypot(p.x,p.y), s=homes(p), c=39/(39*s+(28.4f+2.2f*cave::noise(p.x*.06f,p.y*.06f,p.z*.05f))*(1-s)), q=r*c, up=std::max(p.z-12,0.f)/21;
        const float k0=std::max(std::sqrt(q*q/1521+up*up),1e-3f), k1=std::sqrt(q*q/1521/1521+up*up/441); float d=std::min(k0*(1-k0)/std::max(k1,1e-5f)/c,14.f); if (k0<.5f) d=std::max(d,9.f);
        float f=std::min(kLake-r,p.z-ground(r)); f=std::max(f,std::min(kLevels[1].edge-r,p.z-kLevels[0].floor)); f=std::max(f,std::min(kLevels[2].edge-r,p.z-kLevels[1].floor)); f=std::max(f,p.z-kLevels[2].floor);
        d=least(d,f,.5f);
        for (const auto& o:kPillars) { const float u=(p.z-10)/15; d=least(d,std::hypot(p.x-o.x-.8f*std::sin(p.z*.21f+o.x),p.y-o.y-.6f*std::sin(p.z*.17f))-o.z*(.8f+.9f*u*u),2.f); }
        // What the damp has left on the vault.
        if (p.z>13 && r<30) { const float cell=4.1f, i=std::floor(p.x/cell), j=std::floor(p.y/cell); for (int v=-1;v<=1;++v) for (int u=-1;u<=1;++u) { const std::uint32_t n=std::uint32_t(int(i)+u+500)*911u+std::uint32_t(int(j)+v+500)*37u; if (cave::dice(seed_+77,n*4)>.6f) continue; const float cx=(i+u+.2f+.6f*cave::dice(seed_+77,n*4+1))*cell, cy=(j+v+.2f+.6f*cave::dice(seed_+77,n*4+2))*cell, R=std::hypot(cx,cy); if (R>27 || slit(cx,cy)>-2.2f) continue; const float a=cave::dice(seed_+77,n*4+3), tall=.8f+5.2f*a*a, top=12+21*std::sqrt(std::max(1-R*R/1521,0.f)), o=p.z-(top-tall), w=o>0 ? .09f+.21f*tall*std::pow(std::min(o/tall,1.3f),1.6f) : .09f, e=std::hypot(p.x-cx,p.y-cy); d=least(d,o>0 ? (e-w)*.9f : std::hypot(e-std::min(e,.09f),o),.5f); } }
        // Behind the fronts there is room for their rooms.
        if (s>0) { const float a=(kSide-std::fabs(std::remainder(std::atan2(p.y,p.x)-kPi/2,2*kPi))*180/kPi)*r*kPi/180; for (const auto& l:kLevels) d=std::max(d,std::min({l.front+6-r,r-l.front+1.4f,p.z-l.floor,l.ceil-p.z,a,ribbed(std::atan2(p.y,p.x)*180/kPi)*r*kPi/180})); const float in=-ribbed(std::atan2(p.y,p.x)*180/kPi+1.6f*cave::noise(p.x*.2f,p.y*.2f,p.z*.35f))*r*kPi/180; if (in>-3 && p.z<17) for (const auto& l:kLevels) if (p.z>l.floor-.8f && p.z<l.ceil+.8f) d=least(d,std::max(l.front-.35f-1.1f*std::min(std::max(in,0.f)/1.6f,1.f)-r,-in*.8f),.8f); }
        if (p.z>18) d=join(d,std::min(slitAt(p),46-p.z),1.2f);
        for (std::size_t i=0;i+1<std::size(kTunnel);++i) { const P3 e=kTunnel[i+1]-kTunnel[i], b=p-kTunnel[i]; const float t=std::clamp(dot(b,e)/dot(e,e),0.f,1.f), way=kTunnel[i].z+e.z*t, w=2.5f*(1+.13f*std::sin(p.x*.4f+p.y*.3f)); d=join(d,least(w-length(b-e*t),p.z-(way-1.75f),.7f),.5f); }
        return d;
    }
    /// Beds and lumps; calm where people walk and where they have cut the rock.
    float rough(P3 p) const {
        const float r=std::hypot(p.x,p.y), s=homes(p); float calm=1; if (r<41 && p.z<16) calm=1-.88f*s*ease((r-23)/2.5f)*(1-ease((p.z-14.9f)/2))*(1-.75f*ease((1.5f-ribbed(std::atan2(p.y,p.x)*180/kPi))/3)); if (r>23 && p.z<3) calm=std::min(calm,.22f+.78f*ease((p.z-1.9f)/1.1f)); if (p.z<.6f) calm=std::min(calm,.35f); if (r>27.5f && p.x<-20 && p.y<0) { float low=99; for (std::size_t i=0;i+1<std::size(kTunnel);++i) { const P3 e=kTunnel[i+1]-kTunnel[i], b=p-kTunnel[i]; const float t=std::clamp(dot(b,e)/dot(e,e),0.f,1.f); if (length(b-e*t)<4) low=std::min(low,p.z-(kTunnel[i].z+e.z*t-1.75f)); } if (low<99) calm*=.16f+.5f*ease(low/1.6f); }
        const float w=(p.z*2.1f+3.1f*cave::noise(p.x*.11f,p.y*.11f,p.z*.2f))/6.2832f, t=w-std::floor(w), bed=1.6f*(t<.78f ? t/.78f : (1-t)/.22f)-.8f; if (p.z>15) calm*=1+.7f*ease((p.z-15)/5); return calm*(1.15f*cave::noise(p.x*.15f,p.y*.15f,p.z*.12f)+.6f*cave::noise(p.x*.41f+9,p.y*.41f,p.z*.3f)+.22f*cave::noise(p.x*1.05f,p.y*1.05f+5,p.z*.9f)+.27f*bed);
    }
    /// The same for the camera: it does not go through the fronts, nor under the water.
    float room(P3 p) const { float d=std::min(air(p),p.z); if (homes(p)>.5f) { const float r=std::hypot(p.x,p.y); for (const auto& l:kLevels) if (p.z>l.floor-.6f && p.z<l.ceil+.9f) d=std::min(d,l.front-.15f-r); } return d; }
private:
    static float join(float a, float b, float k) { const float h=std::max(k-std::fabs(a-b),0.f)/k; return std::max(a,b)+h*h*k*.25f; }
    static float least(float a, float b, float k) { return -join(-a,-b,k); }
    std::uint32_t seed_;
};

struct Lamp { P3 at; float power; };
/// A thread of a harp from the vault down to its hub.
struct Thread { P3 a, b; float wide, seed; };
/// Corner of the picture: hamlet::Point, but light = {day thrown back and of the sky, light of lamps, how freely the sun gets there, how open the place is}, the first two square roots.
struct Cave { std::vector<hamlet::Point> points; std::vector<std::uint32_t> index; std::vector<Lamp> lamps; std::vector<Thread> threads; };
inline constexpr float kDayMost=1.5f, kLampMost=3;
enum Stuff : std::uint8_t { kRock=hamlet::kStuffs, kLeaf, kSky };           // past those of HamletKit.h

// ----- what people have built there ---------------------------------------------------------------------------------------------------------------------------------
inline constexpr Colour kLime{.60,.565,.49,.12}, kTeal{.055,.205,.215,.25}, kTimber{.21,.125,.07,.2}, kRope{.34,.255,.155,.1}, kEarthen{.36,.19,.105,.3};
struct Village { Mesh mesh; std::vector<Lamp> lamps; };

/// A front: the part of a round wall between two whole degrees, seen from the lake.
inline void front(Mesh& m, double r, double z0, double z1, int from, int to, const std::vector<hamlet::Opening>& doors, Colour k) {
    Mesh w; w.ring({0,0,0},r,z0,z1,doors,k,hamlet::kPlaster,-.012,360); const auto base=std::uint32_t(m.points.size()); std::vector<std::int64_t> kept(w.points.size(),-1); (void)base; const double mid=(from+to)*.5*planet::kPi/180, half=(to-from)*.5*planet::kPi/180;
    for (std::size_t i=0;i<w.index.size();i+=3) { double x=0, y=0; for (int c=0;c<3;++c) { x+=w.points[w.index[i+c]].x; y+=w.points[w.index[i+c]].y; } if (std::fabs(std::remainder(std::atan2(y,x)-mid,2*planet::kPi))>half) continue;
        for (int c=0;c<3;++c) { auto& to_=kept[w.index[i+c]]; if (to_<0) { to_=std::int64_t(m.points.size()); m.points.push_back(w.points[w.index[i+c]]); } m.index.push_back(std::uint32_t(to_)); } }
}
/// A line (radius, height) carried round between two angles, degrees: kerbs, parapets, cornices. The line runs so that its left side is outside.
inline void sweep(Mesh& m, double from, double to, const std::vector<std::array<double,2>>& line, Colour k, hamlet::Stuff s) {
    const int n=std::max(2,int((to-from)*line[0][0]*planet::kPi/180/.55)); for (std::size_t i=0;i+1<line.size();++i) { const auto a=line[i], b=line[i+1]; m.sheet(n,1,[&](double u, double v) { const double t=(from+(to-from)*u)*planet::kPi/180, r=a[0]+(b[0]-a[0])*v; return V{r*std::cos(t),r*std::sin(t),a[1]+(b[1]-a[1])*v}; },k,s); }
    for (const double t0:{from,to}) { const double t=t0*planet::kPi/180; V c{}; for (const auto& p:line) c=c+V{p[0]*std::cos(t),p[0]*std::sin(t),p[1]}*(1./line.size()); for (std::size_t i=0;i+1<line.size();++i) { const V a{line[i][0]*std::cos(t),line[i][0]*std::sin(t),line[i][1]}, b{line[i+1][0]*std::cos(t),line[i+1][0]*std::sin(t),line[i+1][1]}; m.quad(c,a,b,b,k,s); } }
}
inline V around(double deg, double r, double z) { const double t=deg*planet::kPi/180; return {r*std::cos(t),r*std::sin(t),z}; }
inline void lantern(Village& v, V at, double size, double power) {      // a cage of iron round a bowl of light
    auto& m=v.mesh; m.turned(at+V{0,0,-.17*size},{0,0,1},{{0,0},{.07*size,.01},{.105*size,.09*size},{.09*size,.22*size},{.045*size,.28*size},{0,.29*size}},10,{1,.60,.26,1},hamlet::kLamp); m.turned(at+V{0,0,.11*size},{0,0,1},{{.13*size,0},{.05*size,.07*size},{.015,.12*size},{.012,.42*size}},8,hamlet::kIron,hamlet::kMetal);
    for (int i=0;i<4;++i) { const double a=i*planet::kPi/2; const V d{std::cos(a)*.115*size,std::sin(a)*.115*size,0}; m.pipe(at+d+V{0,0,-.18*size},at+d+V{0,0,.12*size},.008,hamlet::kIron,hamlet::kMetal,4); } v.lamps.push_back({{float(at.x),float(at.y),float(at.z)},float(power)});
}
inline void jar(Mesh& m, V at, double h, Colour k) { m.turned(at,{0,0,1},{{0,0},{.16*h,.0},{.31*h,.30*h},{.33*h,.52*h},{.19*h,.80*h},{.12*h,.88*h},{.165*h,h},{.12*h,h*.985},{.08*h,.86*h}},16,k,hamlet::kPlaster); }

inline Village village(int people, std::uint32_t seed=11) {
    using namespace hamlet; Village v; Mesh& m=v.mesh; std::uint32_t n=0; const auto d=[&] { return hamlet::dice(seed*131u+n++,3); }; const double rad=planet::kPi/180;
    for (int k=0;k<3;++k) { const auto& l=kLevels[k]; const int lo=int(90-kSide)-1, hi=int(90+kSide)+1; const int s0=k==0 ? 34 : k==1 ? 104 : 999, s1=s0+15; int a=lo; double was=0;      // s0..s1: the stairs to the next ring, a wall without doors
        while (a<hi) { const double per=l.front*rad; int b=a+int(std::lround((5.2+3.4*d())/per)); const bool blank=a>=s0 && a<s1; if (blank) b=s1; else if (a<s0 && b>s0-3) b=s0; if (b>hi-3) b=hi; { bool rock=false; for (const auto& g:kRibs) { const int g0=int(g[0]-g[1]), g1=int(g[0]+g[1]); if (a>=g0 && a<g1) { a=g1; rock=true; } else if (a<g0 && b>g0-3) b=g0; } if (rock) { was=0; continue; } } const double r=l.front+(blank ? 0 : .35+.85*d()), z0=l.floor-.25, z1=l.ceil+(k<2 ? .95 : 1.6), w=(b-a)*r*rad, mid=(a+b)*.5*rad, belly=blank ? 0 : .25+.75*d(); const auto R=[&](double t) { const double x=(t-mid)/((b-a)*.5*rad); return r-belly*std::max(1-x*x,0.); }; const double tone=.86+.24*d(); const Colour wall=d()<.22 ? Colour{.52*tone,.40*tone,.27*tone,.1} : kLime*tone;
            std::vector<Opening> open; const bool lit=d()<.72; double door=0;
            if (!blank) { door=(d()-.5)*(w-2.8); const double wide=.98+.25*d(); open.push_back({mid+door/r,wide,2.05+.2*d(),.27,true}); for (double x=-w/2+.75;x<w/2-.6;x+=1.15+.5*d()) if (std::fabs(x-door)>1.15 && d()<.72) { const double q=d(); open.push_back({mid+x/r,q<.3 ? .42 : .56,q<.3 ? .42 : .92,q<.3 ? 2.15 : 1.35,true}); } }
            else for (int i=0;i<3;++i) open.push_back({mid+(i-1)*2.5/r,.40,.40,2.7,true});
            const auto from=m.points.size(); m.lit(1,0,.30+.4*d(),.8); front(m,r,z0,z1,a,b,open,wall); m.settle(); for (std::size_t i=from;i<m.points.size();++i) { auto& q=m.points[i]; const double t=std::atan2(q.y,q.x), tt=mid+std::remainder(t-mid,2*planet::kPi), k=(R(tt)-r)/r+1; q.x*=float(k); q.y*=float(k); const double x=(tt-mid)/((b-a)*.5*rad); const V N=unit(V{-std::cos(t),-std::sin(t),-.012}+V{-std::sin(t),std::cos(t),0}*(2*belly*x/((b-a)*.5*rad)/r)); for (int c=0;c<3;++c) q.n[c]=std::uint8_t(std::lround(((c==0 ? N.x : c==1 ? N.y : N.z)*.5+.5)*255)); }
            // On both sides of a rib of rock the wall runs on into it, so that no gap shows the room behind.
            for (int g:{-1,1}) { const int end=g<0 ? a : b; if (!std::any_of(std::begin(kRibs),std::end(kRibs),[&](const auto& o) { return end==int(o[0]+g*-1*o[1]); }) && end!=lo && end!=hi) continue; const double t=end*rad; const V p{r*std::cos(t),r*std::sin(t),z0}, along=V{-std::sin(t),std::cos(t),0}*double(g), out{std::cos(t),std::sin(t),0}; m.sheet(6,16,[&](double u, double q) { return p+along*(1.9*(g<0 ? u : 1-u))+out*(.12*(g<0 ? u : 1-u))+V{0,0,(z1-z0)*q}; },wall,kPlaster); }
            if (a>lo && was>0) { const double r0=std::min(r,was)-.10, r1=std::max(r,was)+.05; const V p=around(a,r0,z0), q=around(a,r1,z0), up{0,0,z1-z0}, side=around(a+90,.16,0); if (std::fabs(r-was)>.02) { m.quad(p,q,q+up,p+up,wall,kPlaster); } m.block((p+q)*.5+up*.5+around(a+180,.06,0),{(r1-r0)/2+.05,.17,(z1-z0)/2},kLime*.94,kPlaster,unit(q-p),unit(side),.05); } was=r;
            m.uneven(from,.05,1.7,seed+unsigned(k));
            for (std::size_t i=0;i<open.size();++i) { const auto& o=open[i]; const double t=o.at, foot=z0+o.foot; const V out{std::cos(t),std::sin(t),0}, side{-std::sin(t),std::cos(t),0}, at=out*(R(t)-.03)+V{0,0,foot}; const bool isDoor=i==0 && !blank;
                m.lit(isDoor ? .3 : .35,lit ? .8 : .03,.4,.6); const auto deep=m.points.size(); if (isDoor) { m.vault(at,out,3.4,o.wide,o.high,kLime*.8,kUmber,kPlaster); if (lit) { v.lamps.push_back({{float(at.x+out.x*1.6),float(at.y+out.y*1.6),float(foot+1.7)},1.1f}); } } else { m.vault(at,out,.55,o.wide,o.high,wall,wall,kPlaster,!lit); if (lit) { const V p=at+out*.5; m.quad(p+side*(o.wide/2),p-side*(o.wide/2),p-side*(o.wide/2)+V{0,0,o.high},p+side*(o.wide/2)+V{0,0,o.high},{1,.52+.1*d(),.20,1},kLamp); } } (void)deep;
                // A painted band round it; a lintel and a step at a door.
                m.lit(1,0,.25,.6); const double h=o.wide/2, up=std::max(o.high-h,0.); const Colour band=k==2 || d()<.7 ? kTeal*(.8+.5*d()) : kEarthen; const auto edge=[&](double u, double e) { const double L=up, A=planet::kPi*h, all=2*L+A, q=u*all; double x, z, nx, nz; if (q<L) { x=h; z=q; nx=1; nz=0; } else if (q<L+A) { const double g=(q-L)/h; x=h*std::cos(g); z=up+std::min(h,o.high)*std::sin(g); nx=std::cos(g); nz=std::sin(g); } else { x=-h; z=up-(q-L-A); nx=-1; nz=0; } return V{x+nx*e,0,z+nz*e}; };
                const double thick=isDoor ? .17 : .10; m.sheet(22,3,[&](double u, double q) { const V e=edge(u,-.01+thick*q); const double lift=q<.05 || q>.95 ? -.04 : .055; return out*(R(t)-lift-.012*(z0+e.z-foot))+side*e.x+V{0,0,foot+e.z}; },band,kPlaster);
                if (isDoor) { m.block(out*(R(t)-.30)+V{0,0,foot-.02},{.32,o.wide*.75,.08},kStone==1 ? Colour{.33,.27,.20,.15} : kLime,kStone,out,side,.03); if (d()<.55) { const Colour c=d()<.5 ? Colour{.33,.085,.045,.1} : Colour{.30,.21,.075,.1}; const double part=.35+.4*d(); m.sheet(10,8,[&](double u, double q) { const double x=-h+2*h*part*u; return out*(R(t)+.10+.035*std::sin(u*17))+side*x+V{0,0,foot+.12+(o.high-.18)*q}; },c,kCloth); }
                    if (k<2 || d()<.6) { const double s=d()<.5 ? 1 : -1; const V p=around(t/rad,R(t)-.42,foot+2.3)+side*(s*(h+.42)); m.pipe(p+out*.42+V{0,0,.42},p+V{0,0,.42},.018,kIron,kMetal,5); lantern(v,p,1.15,3.0); }
                    if (d()<.6) { const int many=1+int(3*d()); for (int j=0;j<many;++j) { const double s=(d()<.5 ? 1 : -1)*(h+.7+.8*d()); jar(m,out*(R(t)-.35-.3*d())+side*s+V{0,0,l.floor},.45+.5*d(),d()<.5 ? kEarthen*(.8+.4*d()) : kTeal*1.4); } } } }
            // Ends of beams that hold the roof, and sometimes an awning on two poles.
            if (!blank) { m.lit(1,0,.3,.2); for (double x=-w/2+.5;x<w/2-.3;x+=.95) { const double t=mid+x/r; const V o{std::cos(t),std::sin(t),0}; m.pipe(o*(R(t)+.1)+V{0,0,l.ceil-.42},o*(R(t)-.30-.12*d())+V{0,0,l.ceil-.42},.065,kTimber*(.7+.5*d()),kWood,7); }
                if (d()<.34) { const double t=mid+door/r; const V o{std::cos(t),std::sin(t),0}, s{-std::sin(t),std::cos(t),0}; const double reach=1.9, half=1.5+.5*d(), top=l.floor+2.75; const Colour c=d()<.4 ? Colour{.36,.10,.05,.1} : d()<.6 ? Colour{.40,.29,.12,.1} : kTeal*1.5; m.sheet(12,8,[&](double u, double q) { const double sag=.16*std::sin(planet::kPi*u)*(.4+.6*q); return o*(R(t)-.05-reach*q)+s*(half*(1-2*u))+V{0,0,top-.35*q-sag}; },c,kCloth); for (int i:{-1,1}) m.pipe(o*(R(t)-reach)+s*(half*i)+V{0,0,l.floor},o*(R(t)-reach)+s*(half*i)+V{0,0,top-.33},.035,kTimber,kWood,6); } }
            a=b; }
               // The edge: a kerb with posts and a rope by the water, parapets with ways through above.
        if (!k) { sweep(m,90-kSide,90+kSide,{{l.edge+.42,l.floor-.05},{l.edge+.40,l.floor+.10},{l.edge-.05,l.floor+.09},{l.edge-.10,l.floor-.6}},{.40,.33,.245,.2},kStone); for (int a2=-2;a2<184;a2+=6) { const V p=around(a2,l.edge+.2,l.floor); m.turned(p,{0,0,1},{{.07,0},{.06,.72},{.085,.76},{.06,.86},{0,.88}},8,kTimber,kWood); const V q=around(a2+6,l.edge+.2,l.floor); if (a2+6<184 && a2%30) for (int i=0;i<5;++i) { const auto at=[&](double u) { return p+(q-p)*u+V{0,0,.74-.95*u*(1-u)}; }; m.pipe(at(i/5.),at((i+1)/5.),.02,kRope,kCloth,5); } if (a2%18==4) { const V o=p+V{0,0,1.75}; m.pipe(p,o,.045,kTimber,kWood,6); lantern(v,o+around(a2,-.35,-.42),1.1,2.6); m.pipe(o,o+around(a2,-.36,.02),.03,kTimber,kWood,5); } } }
        else for (double a2=90-kSide+1;a2<90+kSide-4;) { const double b=a2+9+9*d(); const auto& below=kLevels[k-1]; (void)below; const int way=k==1 ? 47 : 117; double e=std::min(b,90+kSide-1.); if (a2<way+3 && e>way-1) { if (a2<way-3) e=way-1; else { a2=way+3; continue; } } m.lit(1,0,.35,.8); const auto from=m.points.size(); sweep(m,a2,e,{{l.edge+.42,l.floor-.05},{l.edge+.40,l.floor+.78},{l.edge+.30,l.floor+.86},{l.edge+.14,l.floor+.86},{l.edge+.04,l.floor+.78},{l.edge-.02,l.floor-.5}},kLime*(.85+.2*d()),kPlaster); m.uneven(from,.13,1.5,seed+9); if (d()<.75) { const double t=a2+(e-a2)*d(); jar(m,around(t,l.edge+.22,l.floor+.86),.36+.2*d(),kEarthen); } if (d()<.5) { const double t=a2+(e-a2)*.5; const Colour c=d()<.4 ? Colour{.36,.10,.05,.1} : d()<.5 ? kTeal*1.4 : Colour{.42,.31,.14,.1}; const double hang=1.1+.8*d(), half=1.1/l.edge/rad; m.sheet(12,8,[&](double u, double q) { return around(t+half*(1-2*u),l.edge-.06-.03*std::sin(u*19)*(1-q),l.floor+.84-hang*(1-q)); },c,kCloth); } a2=e+.6; }
    }
    // Stairs along the fronts from one ring to the next.
    for (int k=0;k<2;++k) { const auto& l=kLevels[k]; const auto& up=kLevels[k+1]; const double rise=up.floor-l.floor; const int steps=24; const double a0=k ? 104.5 : 34.5, run=k ? 12.6 : 12.4, r=up.edge-.75; m.lit(1,0,.45,.6); for (int i=0;i<steps;++i) { const double t=(a0+run*(i+.5)/steps), h=rise*(i+1)/steps, half=run/steps*rad*r/2; const V o=around(t,1,0), s=around(t+90,1,0); m.block(o*r+V{0,0,l.floor+h-.55},{.74,half+.012,.55},Colour{.42,.35,.265,.15}*(.9+.2*d()),kStone,o,s,.02); if (h>1.1) m.quad(o*(r-.735)+s*half+V{0,0,l.floor+h-1.1},o*(r-.735)-s*half+V{0,0,l.floor+h-1.1},o*(r-.735)-s*half+V{0,0,l.floor},o*(r-.735)+s*half+V{0,0,l.floor},kLime*.9,kPlaster); } }
    // A bridge of ropes over the lake, from the second ring to itself.
    { const V a=around(12,30.6,6.25), b=around(163,30.6,6.25), e=b-a; const double L=std::sqrt(dot(e,e)); const V x=e*(1/L), y=unit(cross({0,0,1},x)); const auto at=[&](double u) { return a+e*u+V{0,0,-3.1*4*u*(1-u)+.03*std::sin(u*37)}; }; const int planks=int(L/.36); m.lit(1,0,.3,.3);
      for (int i=0;i<planks;++i) { const double u=(i+.5)/planks; const V p=at(u), t=unit(at(u+.004)-at(u-.004)); const double w=.58+.05*d(); m.block(p+y*(.04*(d()-.5)),{.135,w,.022},kTimber*(.65+.7*d()),kWood,t,y,.006); }
      for (int s:{-1,1}) { const int bits=48; for (int i=0;i<bits;++i) { const double u=double(i)/bits, q=double(i+1)/bits; const auto hand=[&](double w) { return at(w)+y*(s*(.62+.10*std::sin(planet::kPi*w)))+V{0,0,1.02}; }; m.pipe(at(u)+y*(s*.55),at(q)+y*(s*.55),.028,kRope,kCloth,5); m.pipe(hand(u),hand(q),.024,kRope,kCloth,5); if (i) m.pipe(at(u)+y*(s*.55),hand(u),.012,kRope,kCloth,4); } for (const V& p:{a,b}) m.turned(p+y*(s*.66)+V{0,0,-.1},{0,0,1},{{.11,0},{.10,1.25},{.13,1.3},{.10,1.42},{0,1.45}},9,kTimber,kWood); }
      for (const double u:{.25,.5,.75}) lantern(v,at(u)+y*.74+V{0,0,.80},.9,2.2); }
    // Hubs of the harps: a ring of dark wood and a spout of copper.
    for (const P3& h:kHubs) { const V c{h.x,h.y,h.z}; m.lit(1,0,.2,.3); m.turned(c+V{0,0,-.09},{0,0,1},{{1.05,0},{1.18,.02},{1.20,.16},{1.05,.18},{1.03,.02}},36,kTimber,kWood); for (int i=0;i<6;++i) { const double a=i*planet::kPi/3; m.pipe(c+V{1.08*std::cos(a),1.08*std::sin(a),0},c+V{.08*std::cos(a),.08*std::sin(a),-.75},.022,{.45,.21,.10,.7},kMetal,6); } m.turned(c+V{0,0,-1.15},{0,0,1},{{.028,0},{.04,.08},{.05,.28},{.19,.44},{.17,.44},{.04,.30}},14,{.45,.21,.10,.7},kMetal); }
    // Boats of hide on hoops, one with jars.
    for (const auto& b:{std::array<double,3>{20.6,9,-50},{-18,14.5,40},{1,-19.5,8}}) { const double c=std::cos(b[2]*rad), s=std::sin(b[2]*rad); const V X{c,s,0}, Y{-s,c,0}; m.lit(1,0,.5,.6); const auto hull=[&](double u, double q, double in) { const double x=2.1*(2*u-1), end=std::sqrt(std::max(1-std::pow(std::fabs(2*u-1),2.6),0.)), g=planet::kPi*q; return V{b[0],b[1],0}+X*x+Y*((.62-in)*end*std::cos(g))+V{0,0,-.16+in+(.52+.16*std::pow(2*u-1,2))*(1-end*std::sin(g))*1.0}; }; m.sheet(18,10,[&](double u, double q) { return hull(u,q,0); },{.23,.13,.07,.35},kCloth); m.sheet(18,10,[&](double u, double q) { return hull(u,1-q,.03); },{.17,.10,.055,.2},kCloth); for (int i=0;i<4;++i) m.pipe(hull(.2+.2*i,.02,0),hull(.2+.2*i,.98,0),.02,kTimber,kWood,5); if (b[1]>0) for (int i=0;i<3;++i) jar(m,V{b[0],b[1],.02}+X*(-.75+.5*i),.55,kEarthen); }
    // Beds of herbs where the sun comes to: troughs along the quay.
    for (int i=0;i<9;++i) { const double t=62+7.2*i; const auto& l=kLevels[0]; const V o=around(t,1,0), s=around(t+90,1,0), c=o*(l.edge+1.15)+V{0,0,l.floor}; m.lit(1,0,.4,.6); m.block(c+V{0,0,.2},{.34,1.15,.2},kLime*.85,kPlaster,o,s,.04); m.block(c+V{0,0,.385},{.27,1.08,.02},{.05,.032,.02,.1},kEarth,o,s,.01);
        for (int j=0;j<150;++j) { const double x=(d()-.5)*.5, y=(d()-.5)*2.1, h=(.22+.42*d())*(i%3==1 ? 1.5 : 1), a=6.283*d(), lean=.10+.25*d(), w=.018+.03*d(); const V p=c+o*x+s*y+V{0,0,.4}, dir{std::cos(a),std::sin(a),0}, side{-dir.y*w,dir.x*w,0}, tip=p+dir*(lean*h*1.6)+V{0,0,h*.85}, half=p+dir*(lean*h*.6)+V{0,0,h*.62}; const Colour g{.05+.06*d(),.13+.10*d(),.028+.02*d(),.35}; m.quad(p-side*.4,p+side*.4,half+side,half-side,g,hamlet::Stuff(kLeaf)); m.quad(half-side,half+side,tip,tip,g,hamlet::Stuff(kLeaf)); } }
    // Those who live there.
    static constexpr Colour wear[]{{.30,.20,.115,.1},{.36,.29,.20,.1},{.16,.085,.05,.1},{.055,.13,.14,.1},{.40,.33,.24,.1},{.28,.10,.05,.1}};
    for (int i=0;i<people;++i) { const int k=i%5<3 ? 0 : i%5==3 ? 1 : 2; const auto& l=kLevels[k]; double t=0; for (int tries=0;tries<9;++tries) { t=-2+184*d(); if (k==2 || t<(k ? 102 : 32) || t>(k ? 121 : 51)) break; } const double r=l.edge+.8+(l.front-l.edge-1.6)*d(); const auto one=hamlet::cloaked(1.62+.2*d(),wear[std::size_t(6*d())%6]*(.8+.5*d()),false,unsigned(i+40)); m.add(one,around(t,r,l.floor+.02),6.283*d()); }
    for (std::size_t i=0;i+1<std::size(kTunnel);++i) { const P3 p=(kTunnel[i]+kTunnel[i+1])*.5f; const V c{p.x,p.y,p.z+1.35}; m.lit(1,0,.3,.3); m.pipe(c+V{0,0,.4},c+V{0,0,1.6},.012,kIron,kMetal,4); lantern(v,c,1.2,2.6); }
    m.settle(); return v;
}

// ----- the net of the rock and the light ----------------------------------------------------------------------------------------------------------------------------
/// step: metres between the corners of the net; people: how many stand about.
inline Cave grow(const Field& f, float step, int people=26, std::uint32_t seed=11) {
    Cave c; const int nx=int((kHigh[0]-kLow[0])/step)+2, ny=int((kHigh[1]-kLow[1])/step)+2, nz=int((kHigh[2]-kLow[2])/step)+2; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); };
    std::vector<std::int8_t> grid(std::size_t(nx)*std::size_t(ny)*std::size_t(nz)); constexpr float kUnit=16; const auto at=[&](int i, int j, int k) { return P3{kLow[0]+i*step,kLow[1]+j*step,kLow[2]+k*step}; };
    // Blocks far from every wall are filled in one go; the rest corner by corner.
    constexpr int B=8; for (int k=0;k<nz;k+=B) for (int j=0;j<ny;j+=B) for (int i=0;i<nx;i+=B) {
        const float half=(B-1)*step*.5f; const P3 q=at(i,j,k)+P3{half,half,half}; const float mid=f.raw(q); const bool far=mid<-half*1.7321f*1.6f-2.6f && std::hypot(q.x,q.y)>half*2+8; const auto flat=std::int8_t(std::clamp(mid*kUnit,-127.f,127.f));
        for (int w=k;w<std::min(k+B,nz);++w) for (int v=j;v<std::min(j+B,ny);++v) for (int u=i;u<std::min(i+B,nx);++u) grid[id(u,v,w)]=far ? flat : std::int8_t(std::clamp(std::round((u==0 || v==0 || w==0 || u==nx-1 || v==ny-1 || w==nz-1 ? -1 : f.air(at(u,v,w)))*kUnit),-127.f,127.f)); }
    const auto free=[&](P3 p) { const int i=int((p.x-kLow[0])/step+.5f), j=int((p.y-kLow[1])/step+.5f), k=int((p.z-kLow[2])/step+.5f); return i<0 || j<0 || k<0 || i>=nx || j>=ny || k>=nz ? -8.f : grid[id(i,j,k)]/kUnit; };
    const auto sees=[&](P3 a, P3 b, float from=.7f, float to=.5f) { const P3 d=b-a; const float l=length(d); for (float t=from;t<l-to;) { const float r=free(a+d*(t/l)); if (r<-.04f) return false; t+=std::max(r*.9f,step*.8f); } return true; };
    std::vector<P3> place, normal; {      // one corner in every cell the wall goes through, in the middle of where it cuts the edges
        std::vector<std::int32_t> last(std::size_t(nx*ny),-1), now(last.size(),-1);
        for (int k=0;k+1<nz;++k) { std::fill(now.begin(),now.end(),-1);
            for (int j=0;j+1<ny;++j) for (int i=0;i+1<nx;++i) { float v[8]; int in=0; for (int q=0;q<8;++q) { v[q]=float(grid[id(i+(q&1),j+(q>>1&1),k+(q>>2))])+.5f; in+=v[q]>0; } if (!in || in==8) continue; P3 sum{}; int cuts=0; for (int q=0;q<8;++q) for (int b=1;b<8;b<<=1) if (!(q&b) && (v[q]>0)!=(v[q|b]>0)) { const float t=v[q]/(v[q]-v[q|b]); P3 e{float(q&1),float(q>>1&1),float(q>>2)}; (b==1 ? e.x : b==2 ? e.y : e.z)=t; sum=sum+e; ++cuts; } now[std::size_t(j*nx+i)]=std::int32_t(place.size()); place.push_back(at(i,j,k)+sum*(step/cuts)); }
            for (int j=1;j+1<ny;++j) for (int i=1;i+1<nx;++i) { const bool here=grid[id(i,j,k)]>=0; const auto quad=[&](std::int32_t a, std::int32_t b, std::int32_t e, std::int32_t g, bool turn) { if (a<0 || b<0 || e<0 || g<0) return; const auto A=std::uint32_t(a), Q=std::uint32_t(b), D=std::uint32_t(e), E=std::uint32_t(g); if (turn) c.index.insert(c.index.end(),{A,Q,D,A,D,E}); else c.index.insert(c.index.end(),{A,D,Q,A,E,D}); }; const auto N=[&](int u, int v) { return now[std::size_t(v*nx+u)]; }; const auto L=[&](int u, int v) { return last[std::size_t(v*nx+u)]; };
                if (here!=(grid[id(i,j,k+1)]>=0)) quad(N(i-1,j-1),N(i,j-1),N(i,j),N(i-1,j),!here);
                if (k>0 && here!=(grid[id(i+1,j,k)]>=0)) quad(L(i,j-1),L(i,j),N(i,j),N(i,j-1),!here);
                if (k>0 && here!=(grid[id(i,j+1,k)]>=0)) quad(L(i-1,j),N(i-1,j),N(i,j),L(i,j),!here); }
            last.swap(now); } }
    normal.resize(place.size()); for (std::size_t q=0;q<place.size();++q) { const P3 p=place[q]; const float e=.12f; normal[q]=unit({f.air(p+P3{e,0,0})-f.air(p-P3{e,0,0}),f.air(p+P3{0,e,0})-f.air(p-P3{0,e,0}),f.air(p+P3{0,0,e})-f.air(p-P3{0,0,e})}); }
    // Nobody sees the bed of the lake as a wall, nor the rock behind the fronts: the water is drawn over the first, rooms stand before the second.
    { std::vector<std::uint32_t> kept; const auto gone=[&](std::uint32_t i) { const P3 p=place[i]; const float r=std::hypot(p.x,p.y); if (p.z<-.7f) return true; for (const auto& l:kLevels) if (p.z>l.floor-.5f && p.z<l.ceil+.5f && r>l.front+1.6f && f.homes(p)>.6f) return true; return false; }; for (std::size_t i=0;i<c.index.size();i+=3) if (!(gone(c.index[i]) && gone(c.index[i+1]) && gone(c.index[i+2]))) for (int k=0;k<3;++k) kept.push_back(c.index[i+k]); c.index.swap(kept);
      std::vector<std::int64_t> to(place.size(),-1); std::vector<P3> a, b; for (auto& i:c.index) { if (to[i]<0) { to[i]=std::int64_t(a.size()); a.push_back(place[i]); b.push_back(normal[i]); } i=std::uint32_t(to[i]); } place.swap(a); normal.swap(b); }

    Village town=village(people,seed); c.lamps=town.lamps;
    // Where the sun lands: from there the day goes round the hall. On the water nearly nothing is thrown back.
    struct Patch { P3 at, n; float power; }; std::vector<Patch> patches; for (int i=0;i<34;++i) for (int j=-1;j<=1;++j) { const float u=-16.5f+i; P3 p{.982f*u+.186f*(j*1.f),-.186f*u+.982f*(j*1.f),kRoof}; p.y+=kNorth-1.1f*std::sin(u*.41f+.6f)-.45f*std::sin(u*1.13f); if (slit(p.x,p.y)<.1f) continue; p=p-kSun*2; float t=0; while (t<60 && p.z>.05f && free(p)>-.02f) { const float s=std::max(free(p)*.8f,step*.4f); p=p-kSun*s; t+=s; }
        const bool wet=p.z<.2f; const float e=.3f; P3 n=wet ? P3{0,0,1} : unit({free(p+P3{e*2,0,0})-free(p-P3{e*2,0,0}),free(p+P3{0,e*2,0})-free(p-P3{0,e*2,0}),free(p+P3{0,0,e*2})-free(p-P3{0,0,e*2})+.01f}); patches.push_back({p+n*.5f,n,(wet ? .16f : 1.f)*std::max(dot(n,kSun),.15f)}); }
    std::vector<P3> gaps; for (int i=0;i<9;++i) { const float u=-14+3.5f*i; gaps.push_back({.982f*u,kNorth-.186f*u-1.1f*std::sin(u*.41f+.6f)-.45f*std::sin(u*1.13f),kRoof-.5f}); }
    const auto light=[&](P3 p, P3 n) { std::array<float,4> o{}; const P3 q=p+n*.45f; float s=0; for (const float r:{.7f,1.6f,3.4f}) s+=std::clamp(free(p+n*r)/r,0.f,1.f); o[3]=s/3;
        for (const auto& g:gaps) { const P3 e=g-q; const float l=length(e), k=std::max(dot(n,e)/l,0.f)*std::max(e.z/l,0.f); if (k>.01f && sees(q,g,.5f,1.2f)) o[0]+=1.5f*k/(l*l*.05f+6)*2.1f; }
        for (const auto& g:patches) { const P3 e=g.at-q; const float l=length(e); if (l>48) continue; const float k=g.power*std::max(dot(n,e)/l+.1f,0.f)*std::max(-dot(g.n,e)/l+.06f,.02f)*.95f/(l*l+7); if (k>.0004f && sees(q,g.at,.5f,.8f)) o[0]+=k; }
        for (const auto& g:c.lamps) { const P3 e=g.at-p; const float l=length(e); if (l>17) continue; const float k=g.power*std::max((dot(n,e)/std::max(l,.05f)+.18f)/1.18f,0.f)/(l*l+.5f)*std::pow(1-l/17,.7f)*.85f; if (k>.002f && (l<2 || sees(q,g.at,.4f,.6f))) o[1]+=k; }
        o[2]=1; const P3 a=p+n*.35f; for (float t=.5f;t<46;) { const P3 h=a+kSun*t; if (h.z>kRoof+8) break; const float r=free(h); if (r<-.05f) { o[2]=0; break; } t+=std::max(r*.9f,step*.8f); } return o; };
    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255)); }; const auto store=[&](hamlet::Point& o, const std::array<float,4>& l) { o.light[0]=byte(std::sqrt(l[0]/kDayMost)); o.light[1]=byte(std::sqrt(l[1]/kLampMost)); o.light[2]=byte(l[2]); o.light[3]=byte(l[3]); };
    c.points.reserve(place.size()+town.mesh.points.size());
    for (std::size_t q=0;q<place.size();++q) { const P3 p=place[q], n=normal[q]; hamlet::Point o{}; const bool sky=p.z>44.5f; o.p.x=p.x; o.p.y=p.y; o.p.z=p.z; o.p.n[0]=byte(n.x*.5f+.5f); o.p.n[1]=byte(n.y*.5f+.5f); o.p.n[2]=byte(n.z*.5f+.5f); o.p.n[3]=sky ? kSky : kRock; o.p.c[3]=20; store(o,sky ? std::array<float,4>{1,0,1,1} : light(p,n)); c.points.push_back(o); }
    const auto base=std::uint32_t(c.points.size()); auto built=town.mesh.packed(); for (auto& o:built) { const P3 p{o.p.x,o.p.y,o.p.z}, n=unit({o.p.n[0]/127.5f-1,o.p.n[1]/127.5f-1,o.p.n[2]/127.5f-1}); const float inside=o.light[1]/255.f, r=std::hypot(p.x,p.y); auto l=light(p,n); if (inside>0) { const float s=o.light[0]/255.f; l[0]*=s; l[1]=std::max(l[1],inside*.9f); l[2]=0; l[3]=.8f; } store(o,l); c.points.push_back(o); }
    for (const auto i:town.mesh.index) c.index.push_back(base+i);
    // The harps: threads from the vault to the ring of each hub, wide above, a hand apart below.
    for (std::size_t h=0;h<std::size(kHubs);++h) for (int i=0;i<(h==2 ? 70 : 96);++i) { const auto d=[&](std::uint32_t k) { return cave::dice(seed+31u*std::uint32_t(h),std::uint32_t(i)*7u+k); }; const float a=(i+.6f*d(0))*2*kPi/(h==2 ? 70 : 96), R=5.5f+4.5f*d(1); const P3 b{kHubs[h].x+1.12f*std::cos(a),kHubs[h].y+1.12f*std::sin(a),kHubs[h].z+.08f}; const P3 to{kHubs[h].x+R*std::cos(a),kHubs[h].y+R*std::sin(a),36}, w=unit(to-b); float t=3; while (t<40 && free(b+w*t)>.02f) t+=std::max(free(b+w*t)*.8f,step*.4f); if (t>=40 || slit(b.x+w.x*t,b.y+w.y*t)>-.2f) continue; c.threads.push_back({b+w*(t+.4f),b,.0035f+.003f*d(2),d(3)}); }
    return c;
}

inline void pack(const Cave& c, std::vector<std::uint8_t>& out) {
    const std::uint32_t n[4]{std::uint32_t(c.points.size()),std::uint32_t(c.index.size()),std::uint32_t(c.lamps.size()),std::uint32_t(c.threads.size())}; const auto put=[&](const void* p, std::size_t size) { if (!size) return; const std::size_t at=out.size(); out.resize(at+size); std::memcpy(out.data()+at,p,size); };
    put(n,sizeof n); put(c.points.data(),c.points.size()*sizeof(hamlet::Point)); put(c.index.data(),c.index.size()*4); put(c.lamps.data(),c.lamps.size()*sizeof(Lamp)); put(c.threads.data(),c.threads.size()*sizeof(Thread));
}
inline bool unpack(const std::uint8_t* p, std::size_t size, Cave& c) {
    std::uint32_t n[4]; if (size<sizeof n) return false; std::memcpy(n,p,sizeof n); const std::size_t all=sizeof n+n[0]*sizeof(hamlet::Point)+std::size_t(n[1])*4+n[2]*sizeof(Lamp)+n[3]*sizeof(Thread); if (all!=size) return false; p+=sizeof n;
    const auto get=[&](auto& list, std::size_t count) { list.resize(count); const std::size_t s=count*sizeof(list[0]); if (s) std::memcpy(static_cast<void*>(list.data()),p,s); p+=s; }; get(c.points,n[0]); get(c.index,n[1]); get(c.lamps,n[2]); get(c.threads,n[3]); return true;
}
} // namespace genesis::world::cistern

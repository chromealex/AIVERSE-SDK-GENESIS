#pragma once
// Islands that float over a valley: fiction, no rock does that (docs/film-planets.md, Pandora). Bodies of rock grown from a number: a back one can
// stand on, cliffs round it, below them a keel of hanging spurs. Where water runs off a back, where trees stand on it, what hangs from its edge. No renderer.
// Metres; y=0 is about the edge of the back, y is up. The same number always gives the same island, and a finer mesh of it only adds.
//
//   for (const Isle& i:islesOver(place))               // where each stands
//   IsleShape s(i.seed,i.radius);  s.solid<F>(places,step)      // below zero inside, about metres
//   growIsle(isleTile(i,level),bytes); IsleMesh m; m.read(bytes,size)      // from a worker
#include "Iceberg.h"
#include "Wood.h"
#include <cmath>
#include <cstring>

namespace genesis::planet {

/// Where they hang: the middle of the valley, the way it runs, degrees from north to the east, its floor over the radius, m; wide: how far from there others stand (IsleLand.h), km.
struct IslePlace { double lat=0, lon=0, along=0, floor=0; std::uint32_t seed=1; double wide=0; };
/// Back: a wide one to stand on, spurs below. Mount: a floating mountain with sheer walls, far taller than wide. Stack: a pillar that stands on the ground. Arch: half a ring of rock with its feet in the ground.
enum class Rock : std::uint8_t { Back, Mount, Stack, Arch };
struct Isle { std::uint32_t seed=1; double radius=100; double along=0, across=0, up=0; Rock rock=Rock::Back; };     // from the middle of the place; up: of the edge over the floor

class IsleShape : Lattice {
    static constexpr std::array<std::uint32_t,3> kNoCell{};
public:
    static constexpr int kRoof=64;                      // the back as a square of heights, for trees and water
    /// radius: of a back, half the width of a mount or a stack, of the ring of an arch. y=0: the edge of the back; of an arch the middle of its ring.
    IsleShape(std::uint32_t seed, double radius, Rock rock=Rock::Back) : seed_(seed), a_(radius), rock_(rock) {
        if (rock!=Rock::Back) {
            wide_=.82+.36*part(2); high_=a_*(.10+.16*part(3)); turn_=part(4)*2*kPi; lump_=rock==Rock::Arch ? a_*.24 : a_*.75; slot_=rock==Rock::Mount && part(9)<.45 ? .10+.07*part(10) : 0;
            deep_=rock==Rock::Mount ? a_*(2.1+1.5*part(1)) : rock==Rock::Stack ? a_*(6+4*part(1)) : a_*.42;
            falls_=rock==Rock::Mount && a_>70 ? 1+(part(11)<.35) : 0; for (int i=0;i<falls_;++i) fall_[std::size_t(i)]=turn_+(i ? 1.9+1.6*part(6) : 0); return;
        }
        lump_=a_; deep_=a_*(.80+.80*part(1)); wide_=.86+.28*part(2); high_=a_*(.10+.14*part(3)*part(3)); turn_=part(4)*2*kPi;
        falls_=a_>150 ? 2 : a_>70 ? 1 : 0; for (int i=0;i<falls_;++i) fall_[std::size_t(i)]=turn_+(i ? 1.9+1.6*part(6) : 0);
    }
    std::uint32_t seed() const { return seed_; }
    double radius() const { return a_; }
    double length() const { return 2*reach(); }
    Rock rock() const { return rock_; }
    double deep() const { return deep_; }                       // from the edge down to the end, about; of a stack all of it, the foot in the ground too
    double top() const { return rock_==Rock::Arch ? a_*1.30+1 : high_*1.7+a_*.12+1; }           // nothing of it is higher,
    double bottom() const { return rock_==Rock::Back ? -deep_*2.1-a_*.25-1 : rock_==Rock::Mount ? -deep_*1.25-a_*.1-1 : -deep_-a_*.1-1; }      // deeper
    double reach() const { return rock_==Rock::Arch ? a_*1.34+1 : a_*1.62+1; }                  // or farther out,
    double across() const { return rock_==Rock::Arch ? a_*.42+1 : reach(); }                    // along z
    /// What the sizes of its relief and the mesh count from: the thickness where it is thinner than wide.
    double thick() const { return lump_; }
    /// Streams that leave it: the way of each from the middle, radians from x to z.
    int falls() const { return falls_; }
    double fall(int i) const { return fall_[std::size_t(i)]; }
    double part(std::uint32_t salt) const { return bergPart(seed_*2654435761u+31u,salt*0x9E3779B1u); }

    /// Below zero inside. Waves of its surface shorter than two steps are left out.
    template<class F> F solid(const Vec3<F>& P, double step) const {
        const F one(1), k(1/a_); const auto wave=[&](const Vec3<F>& p, double l, std::uint32_t s) { return noise<false>(kNoCell,turned(int(s%3u),p)*F(1/l),seed_+s).v; };
        F f, hill;
        if (rock_==Rock::Arch) {
            // A ring that sways aside, thicker to its feet, squarish across; its back is broad.
            const F sway=wave(Vec3<F>{P.x,P.y,F(a_*.3)},a_*1.1,1)*F(a_*.16), high=most(P.y,F(0)), foot=smooth(.80,.05,P.y*k), far=root(P.x*P.x+P.y*P.y*F(.92)+F(1)), hr=F(a_*.075)*(one+foot*F(1.0))*(one+wave(P,a_*.45,2)*F(.40)), hw=F(a_*.115)*(one+foot*F(.75))*(one+wave(P,a_*.5,3)*F(.45));
            const F dx=(far-F(a_)+wave(P,a_*.30,4)*F(a_*.035))/hr, dz=(P.z+sway)/hw, round=root(dx*dx+dz*dz+F(1e-6)), square=most(planet::size(dx),planet::size(dz)); f=((round*F(.6)+square*F(.4))-one)*hr*F(.80); hill=high*F(0)+root(most(F(a_*a_*1.085)-P.x*P.x,F(0)))+F(a_*.06);
            f=most(f,F(-deep_)-P.y);
        } else if (rock_!=Rock::Back) {
            // Walls that stand: bays and buttresses run from the top to the bottom and wander on the way; beds of harder rock step out.
            const F y=most(F(0)-P.y,F(0))*F(1/deep_), x=P.x*F(1/wide_), z=P.z*F(wide_); const Vec3<F> tall{P.x,P.y*F(.20),P.z}, flat{P.x,F(a_*.37),P.z};
            const F edge=one+wave(tall,a_*.95,1)*F(.30)+wave(tall,a_*.42,2)*F(.24)-smooth(.24,0,planet::size(wave(tall,a_*.62,7)))*F(.20), beds=wave(Vec3<F>{F(.4),P.y+wave(P,a_*.9,9)*F(a_*.10),F(.7)},a_*.34,10);
            F prof=F(.80)+smooth(0,.16,y)*F(.16)+beds*F(.085)+wave(P,a_*.55,6)*F(.10); prof=rock_==Rock::Stack ? prof*F(.80)+y*F(.42) : prof-smooth(.38,1.,y)*F(.34);
            const F u=root(x*x+z*z+F(1e-6))*k/edge, in=most(one-u*u,F(0)); hill=(F(.40)+wave(flat,a_*.62,3))*in*F(high_*1.7)+wave(flat,a_*.21,4)*F(a_*.05)*smooth(0,.25,in);
            f=most((P.y-hill)*F(.90),(u-prof)*F(a_*.70)); if (rock_==Rock::Stack) f=most(f,F(-deep_)-P.y);
            else { const F spur=most(F(.52)+wave(flat,a_*.52,5)*F(.90)+wave(flat,a_*.23,8)*F(.50),F(0)); f=most(f,(-P.y-(F(.42)+(in*F(.45)+F(.10))*spur*F(1.15))*F(deep_))*F(.36));
                if (slot_>0) { const double c=std::cos(turn_+.9), t=std::sin(turn_+.9); const F off=P.x*F(c)+P.z*F(t)+F(a_*(part(12)-.5)*.5)+wave(tall,a_*.7,13)*F(a_*.22); f=most(f,most((F(a_*slot_)*(one-y*F(.5))-planet::size(off))*F(.8),F(-1e3))-most(y-F(.40+.4*part(13)),F(0))*F(deep_*.8)); } }
        } else {
            const F x=P.x*F(1/wide_), z=P.z*F(wide_); const Vec3<F> flat{P.x,F(a_*.37),P.z};
            // Round it bays and headlands, over it hills, under it spurs: the largest hang from the middle.
            const F edge=one+wave(flat,a_*.95,1)*F(.34)+wave(flat,a_*.38,2)*F(.20), u=root(x*x+z*z+F(1e-6))*k/edge, in=most(one-u*u,F(0));
            hill=(F(.35)+wave(flat,a_*.62,3))*in*F(high_*1.6)+wave(flat,a_*.21,4)*F(a_*.05)*smooth(0,.25,in);
            const F spur=most(F(.58)+wave(flat,a_*.50,5)*F(.85)+wave(flat,a_*.21,6)*F(.42),F(0)), keel=F(a_*.10)+(in*F(.30)+in*in*F(.70))*(F(.30)+spur*F(1.05))*F(deep_);
            f=most(most((P.y-hill)*F(.92),(-P.y-keel)*F(.52)),(u-one)*F(a_*.74));
        }
        const Vec3<F> flat{P.x,F(a_*.37),P.z}; for (int i=0;i<falls_;++i) {      // the bed of a stream, cut deeper towards the edge
            const double c=std::cos(fall_[std::size_t(i)]), s=std::sin(fall_[std::size_t(i)]); const F far=(P.x*F(c)+P.z*F(s))*k, off=planet::size(P.z*F(c)-P.x*F(s)+wave(flat,a_*.4,8)*F(a_*.10)*smooth(.95,.5,far));
            f=most(f,(F(a_*.030)*smooth(.25,.9,far)-off*F(.45)-most(P.y-hill,F(0))*F(.5)-smooth(-.02,-.12,(P.y-hill)*k)*F(a_)));
        }
        if (!any(planet::size(f)<F(lump_*.22+1))) return f;
        // Cliffs: tall cracks, ledges of harder beds, lumps of every size down to the mesh. The back is worn smooth.
        const F wild=F(.22)+smooth(.02,-.10,(P.y-hill)*k)*F(.78); F rough(0); const double a=lump_;
        for (const double l:{a*.17,a*.065}) if (const double w=ramp(2,4,l/step); w>0) { const Vec3<F> tall{P.x,P.y*F(.22),P.z}; const F q=wave(tall,l,l>a*.1 ? 11 : 12); rough=rough+(smooth(.30,0,planet::size(q))-F(.35))*F(l*.30*w); }
        const F bed=P.y+wave(P,a*.55,14)*F(a*.10); for (const double l:{a*.15,a*.055}) if (const double w=ramp(2,4,l/step); w>0) rough=rough+wave(Vec3<F>{F(.4),bed,F(.7)},l,l>a*.1 ? 15 : 16)*F(l*.34*w);
        std::uint32_t id=21; for (double l=a*.30;l>.5;l*=.5,++id) { const double w=ramp(2,4,l/step); if (w<=0) break; rough=rough+wave(P,l,id)*F(l*.20*w); }
        return f+rough*wild;
    }
    /// Over the back at (x,z), looked for from above; NaN where there is none.
    double ground(double x, double z) const { const double t=drop({x,top(),z},{0,-1,0},top()-bottom()); return t<0 ? NAN : top()-t; }
    /// Metres along a line to the rock, below zero: none within `far`.
    double drop(Vec from, Vec to, double far) const {
        const double step=lump_/40; double t=0;
        for (int i=0;i<160 && t<far;++i) {
            // Eight places ahead at once; the first that is inside ends the way.
            const double here=solid(Vec3<Real>{Real(float(from.x+to.x*t)),Real(float(from.y+to.y*t)),Real(float(from.z+to.z*t))},step)[0]; if (here<lump_*.0015) return t; t+=std::max(here*.62,lump_*.001);
        }
        return -1;
    }
    /// Heights of the back over 2 reach() by 2 across(), row by row along x; -1e9 where there is none.
    std::vector<float> roof() const {
        std::vector<float> out(kRoof*kRoof); const double sx=2*reach()/kRoof, sz=2*across()/kRoof, step=lump_/40, from=top(), to=rock_==Rock::Arch ? a_*.35 : -a_*.30; constexpr int kDown=48; static_assert(kDown%kLanes==0);
        for (int j=0;j<kRoof;++j) for (int i=0;i<kRoof;++i) {
            Vec3<Real> P; P.x=Real(float((i+.5)*sx-reach())); P.z=Real(float((j+.5)*sz-across())); float high=-1e9f;
            // The first stretch with rock at its end, then the same stretch in eight.
            const auto look=[&](double a, double b, int many) { float above=1; double was=a; for (int k=0;k<many;k+=kLanes) { for (int l=0;l<kLanes;++l) P.y[l]=float(a+(b-a)*(k+l)/(many-1)); const Real f=solid(P,step); for (int l=0;l<kLanes;++l) { if (f[l]<0) return std::array<double,3>{was,P.y[l],P.y[l]+(was-P.y[l])*(-f[l])/std::max(above-f[l],1e-4f)}; above=f[l]; was=P.y[l]; } } return std::array<double,3>{1e9,0,0}; };
            if (std::hypot(double(P.x[0]),double(P.z[0]))<reach()) if (const auto q=look(from,to,kDown); q[0]<1e8 && q[0]>q[1]) { const auto w=look(q[0],q[1],kLanes); high=float(w[0]<1e8 ? w[2] : q[2]); }
            out[std::size_t(j*kRoof+i)]=high;
        }
        return out;
    }
    /// For the mesh: the open part of the sky and what stands in hollows; whether water runs there.
    void look(const Vec3<Real>& P, const Real&, double step, IcebergShape::Look* out) const {
        const double r=std::max(lump_*.10,step*2); const Real open=solid(Vec3<Real>{P.x,P.y+Real(r),P.z},r*.5)*Real(1/r), deep=solid(Vec3<Real>{P.x*Real(1+.10),P.y,P.z*Real(1+.10)},r*.5)*Real(1/r); Real wet(0);
        for (int i=0;i<falls_;++i) { const float c=float(std::cos(fall_[std::size_t(i)])), s=float(std::sin(fall_[std::size_t(i)])); wet=most(wet,smooth(.085,.03,planet::size(P.z*Real(c)-P.x*Real(s))*Real(1/a_))*smooth(.3,.6,(P.x*Real(c)+P.z*Real(s))*Real(1/a_))); }
        for (int l=0;l<kLanes;++l) out[l]={std::clamp(.5f+.5f*open[l],0.f,1.f),wet[l],std::clamp(.55f+.45f*deep[l],0.f,1.f)};
    }

private:
    std::uint32_t seed_; double a_; Rock rock_=Rock::Back; double lump_=1, slot_=0, deep_=1, wide_=1, high_=1, turn_=0; int falls_=0; std::array<double,2> fall_{};
};

/// The islands of a place: eight large ones along the valley, half of them mountains, small ones about each of them. None touches another.
inline std::vector<Isle> islesOver(const IslePlace& p) {
    static constexpr double large[][5]={{-3500,-160,620,165,0},{-2050,330,1120,170,1},{-1150,-330,700,130,0},{-150,60,1120,285,0},{1050,430,900,130,1},{1650,-330,1330,190,1},{2950,90,840,200,0},{4300,-120,1420,215,1}};      // along, across, up, radius, which rock
    std::vector<Isle> out; std::uint32_t n=0; const auto r=[&](double a, double b) { return a+(b-a)*bergPart(p.seed*2654435761u+5u,(++n)*0x9E3779B1u); };
    std::vector<IsleShape> made; const auto fits=[&](const Isle& q, const IsleShape& s) {
        for (std::size_t i=0;i<out.size();++i) { const double off=std::hypot(q.along-out[i].along,q.across-out[i].across), gap=15+.1*q.radius; if (off>s.reach()+made[i].reach()+gap) continue; if (q.up+s.bottom()>out[i].up+made[i].top()+gap || q.up+s.top()<out[i].up+made[i].bottom()-gap) continue; return false; }
        return true; };
    const auto put=[&](Isle q) { const IsleShape s(q.seed,q.radius,q.rock); if (!fits(q,s)) return; out.push_back(q); made.push_back(s); };
    for (const auto& l:large) put({p.seed+std::uint32_t(out.size())*101u+1u,l[3],l[0],l[1],l[2],Rock(int(l[4]))});
    const std::size_t many=out.size();
    for (std::size_t i=0;i<many;++i) for (int k=0;k<9;++k) { const Isle& of=out[i]; const double a=r(0,2*kPi), size=of.radius*r(.07,.36), far=of.radius*r(1.5,2.7); put({p.seed+7000u+n,std::max(size,9.),of.along+std::cos(a)*far,of.across+std::sin(a)*far*.8,of.up+of.radius*r(-1.5,.75),n%5<3 ? Rock::Mount : Rock::Back}); }
    return out;
}
/// Axes of an island in those of the planet: its middle, x along the valley, y up, z to the right of x.
struct IsleFrame { Vec at, x, y, z; Vec out(const Vec& p) const { return at+x*p.x+y*p.y+z*p.z; } Vec in(const Vec& p) const { const Vec d=p-at; return {dot(d,x),dot(d,y),dot(d,z)}; } Vec way(const Vec& d) const { return {dot(d,x),dot(d,y),dot(d,z)}; } };
/// up: from the middle of the planet; along: the way of its x axis; from: metres of its y=0 over the middle of the planet.
inline IsleFrame isleFrame(Vec up, Vec along, double from) { IsleFrame f; f.y=up; f.at=up*from; f.x=normalize(along-up*dot(along,up)); f.z=cross(f.x,f.y); return f; }
inline Vec isleWay(Vec up, double turn) { const Vec east=normalize(cross({0,1,0},up)), north=cross(up,east); return east*std::sin(turn)+north*std::cos(turn); }
inline IsleFrame isleFrame(const IslePlace& p, const Isle& i, double radius) {
    const Vec up=direction(p.lat,p.lon), along=isleWay(up,p.along*kPi/180), right=cross(along,up);
    return isleFrame(normalize(up*radius+along*i.along+right*i.across),along,radius+p.floor+i.up);
}

/// Meshes of an island, the finest last. thick: IsleShape::thick(). The coarsest brings its back too.
inline constexpr int kIsleLevels=4;
inline double isleStep(double thick, int level) { constexpr double parts[]={6,14,34,84}, least[]={2.4,1.2,.5,.22}; return std::max(thick/parts[level],least[level]); }
/// An island as the four numbers of a tile, the only thing a worker is asked by.
inline Tile isleTile(const Isle& i, int level) { return {level,int(i.rock),std::int32_t(i.seed),std::int32_t(std::lround(i.radius*16))}; }

/// place: metres; normal, for the green the fourth is the way across it, -1..1; look: open sky, water, hollow, stuff: 0 rock, 1..253 hanging green and the way down it, 255 a root or a creeper as thick as an arm.
struct IslePoint { float place[3]; std::int8_t normal[4]; std::uint8_t look[4]; };
struct IsleMesh {
    std::vector<IslePoint> points; std::vector<std::uint32_t> index; std::vector<float> roof, ledge;      // ledge: x, y, z of places on the walls where a bush can stand
    bool read(const std::uint8_t* b, std::size_t size) {
        std::uint32_t n[4]; if (size<sizeof n) return false; std::memcpy(n,b,sizeof n); if (size!=sizeof n+n[0]*sizeof(IslePoint)+n[1]*4ull+n[2]*4ull+n[3]*4ull) return false; b+=sizeof n;
        const auto take=[&](auto& v, std::size_t many) { v.resize(many); if (many) std::memcpy(v.data(),b,many*sizeof v[0]); b+=many*sizeof v[0]; }; take(points,n[0]); take(index,n[1]); take(roof,n[2]); take(ledge,n[3]); return true;
    }
};
/// A root or a creeper: a tube through places, thinner to its end.
inline void isleRope(IsleMesh& m, const std::vector<Vec>& way, double from, double to, double light) {
    if (way.size()<2) return; const auto part=[](double x) { return std::int8_t(std::lround(std::clamp(x,-1.,1.)*127)); }; constexpr std::uint32_t kSides=4; const auto first=std::uint32_t(m.points.size()); Vec side{.6,.1,.8};
    for (std::size_t i=0;i<way.size();++i) { const Vec to_=normalize(way[std::min(i+1,way.size()-1)]-way[i ? i-1 : 0]); side=normalize(side-to_*dot(side,to_)); const Vec other=cross(to_,side); const double w=from+(to-from)*double(i)/double(way.size()-1);
        for (std::uint32_t k=0;k<kSides;++k) { const double t=k*2*kPi/kSides; const Vec n=side*std::cos(t)+other*std::sin(t), p=way[i]+n*w; m.points.push_back({{float(p.x),float(p.y),float(p.z)},{part(n.x),part(n.y),part(n.z),0},{std::uint8_t(std::lround(std::clamp(light,0.,1.)*255)),0,200,255}}); } }
    for (std::uint32_t i=0;i+1<way.size();++i) for (std::uint32_t k=0;k<kSides;++k) { const std::uint32_t a=first+i*kSides+k, b=first+i*kSides+(k+1)%kSides; for (const std::uint32_t c:{a,b,b+kSides,a,b+kSides,a+kSides}) m.index.push_back(c); }
}
/// Hanging green: two strips across each other.
inline void isleStrip(IsleMesh& m, Vec at, Vec n, double tall, double wide, double light, double hollow, std::uint32_t h) {
    const auto luck=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); }; const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x,0.,1.)*255)); }; const auto part=[](double x) { return std::int8_t(std::lround(std::clamp(x,-1.,1.)*127)); };
    for (int q=0;q<2;++q) { const double t=luck(4)*kPi+q*kPi/2, dx=std::cos(t)*wide, dz=std::sin(t)*wide; const auto from=std::uint32_t(m.points.size());
        for (int k=0;k<4;++k) for (int e:{-1,1}) { const double d=k/3., sway=(luck(5+std::uint32_t(k))-.5)*tall*.10*d; m.points.push_back({{float(at.x+dx*e*(1-.55*d)+sway),float(at.y-tall*d),float(at.z+dz*e*(1-.55*d)+sway)},{part(n.x),part(std::max(n.y,.1)),part(n.z),std::int8_t(e*127)},{byte(light),byte(luck(9)),byte(hollow),std::uint8_t(1+k*84)}}); }
        for (std::uint32_t k=0;k<3;++k) for (const std::uint32_t c:{0u,1u,3u,0u,3u,2u}) m.index.push_back(from+k*2+c); }
}
inline IsleMesh isleMesh(const IsleShape& s, int level) {
    const double step=isleStep(s.thick(),level), a=s.radius(), deep=s.rock()==Rock::Back ? a*.55 : s.deep()*.85; const int r=int(std::ceil(s.reach()/step))+1, z=int(std::ceil(s.across()/step))+1; const auto m=meshIceberg(s,step,{-r,int(std::floor(s.bottom()/step))-1,-z},{r,int(std::ceil(s.top()/step))+1,z}); IsleMesh out;
    const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x,0.,1.)*255)); }; const auto part=[](double x) { return std::int8_t(std::lround(std::clamp(x,-1.,1.)*127)); };
    out.points.reserve(m.points.size()*5/4); out.index=m.index; for (const auto& v:m.points) out.points.push_back({{v.place[0],v.place[1],v.place[2]},{part(v.normal[0]),part(v.normal[1]),part(v.normal[2]),0},{byte(v.look.snow),byte(v.look.blue),byte(v.look.light),0}});
    const auto name=[](const IcebergVertex& v) { return std::uint32_t(std::lround(v.place[0]*8))*73856093u^std::uint32_t(std::lround(v.place[1]*8))*19349663u^std::uint32_t(std::lround(v.place[2]*8))*83492791u; };
    if (level==0) {
        out.roof=s.roof();
        // Bushes find a hold wherever the wall steps out: looked for on the next mesh and set down on the rock.
        if (s.rock()!=Rock::Back) { const double fine=isleStep(s.thick(),1); const int R=int(std::ceil(s.reach()/fine))+1, Z=int(std::ceil(s.across()/fine))+1; const auto w=meshIceberg(s,fine,{-R,int(std::floor(s.bottom()/fine))-1,-Z},{R,int(std::ceil(s.top()/fine))+1,Z}); const double most=std::min(1.,2600./std::max<double>(double(w.points.size())*.2,1.));
            for (const auto& v:w.points) { const std::uint32_t h=name(v); if (v.normal[1]<.42 || bergPart(h,3)>most || out.ledge.size()>=2400*3) continue; const Vec p{v.place[0],v.place[1],v.place[2]}; if (const double t=s.drop(p+Vec{0,fine,0},{0,-1,0},fine*2.5); t>0) out.ledge.insert(out.ledge.end(),{float(p.x),float(p.y+fine-t),float(p.z)}); } }
    }
    // Creepers and roots hang where the back ends and from ledges. They grow in curtains with bare rock between. The share of a square metre falls with the size: the longer ones of a mountain cover it.
    if (level>1) { const double share=.030*std::min(1.,160/a); std::size_t ropes=0; for (const auto& v:m.points) {
        const std::uint32_t h=name(v); const auto luck=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); }; const Vec p{v.place[0],v.place[1],v.place[2]}, n{v.normal[0],v.normal[1],v.normal[2]};
        // Roots as thick as an arm come out of the underside, wander and end in the air.
        if (s.rock()==Rock::Mount && n.y<.15 && p.y<-s.deep()*.30 && ropes<220 && luck(21)<step*step*26/(a*a)) { ++ropes; const double tall=a*(.10+.42*luck(22)*luck(23))+4, w=std::clamp(a*.0045,.12,.9)*(.5+luck(24)); std::vector<Vec> way{p-n*(w*2)}; Vec d=normalize(n+Vec{0,-.5,0}); const int parts=8; for (int k=0;k<parts;++k) { d=normalize(d+Vec{(luck(30+std::uint32_t(k))-.5)*.9,-.42,(luck(40+std::uint32_t(k))-.5)*.9}); way.push_back(way.back()+d*(tall/parts)); } isleRope(out,way,w,w*.25,v.look.snow); }
        const double under=std::clamp((p.y+deep)/(deep*.92),0.,1.); if (n.y>.45 || n.y<-.75 || under<=0) continue;
        const double t0=std::atan2(p.z,p.x), thick=std::clamp(.30+.55*std::sin(t0*5+s.part(7)*6)+.45*std::sin(t0*13+s.part(8)*6)+.25*std::sin(t0*31+p.y*.05),0.,1.); if (luck(1)>step*step*share*under*under*thick) continue;
        const double tall=(4+std::min(a*.20,38.)*luck(2)*luck(2)*(.4+.6*thick))*(.4+.6*under); isleStrip(out,p+Vec{n.x*.35,.4,n.z*.35},n,tall,.5+tall*.045+.6*luck(3),v.look.snow,v.look.light,h);
    } }
    return out;
}
inline void growIsle(const Tile& t, std::vector<std::uint8_t>& out) {
    const IsleMesh m=isleMesh(IsleShape(std::uint32_t(t.x),t.y/16.,Rock(std::clamp(t.level,0,3))),std::clamp(t.face,0,kIsleLevels-1)); const std::uint32_t n[4]={std::uint32_t(m.points.size()),std::uint32_t(m.index.size()),std::uint32_t(m.roof.size()),std::uint32_t(m.ledge.size())};
    out.resize(sizeof n+n[0]*sizeof(IslePoint)+n[1]*4ull+n[2]*4ull+n[3]*4ull); auto* b=out.data(); const auto put=[&](const void* p, std::size_t many) { if (many) std::memcpy(b,p,many); b+=many; };
    put(n,sizeof n); put(m.points.data(),n[0]*sizeof(IslePoint)); put(m.index.data(),n[1]*4ull); put(m.roof.data(),n[2]*4ull); put(m.ledge.data(),n[3]*4ull);
}

/// Height of a back between the places of its square; NaN over the edge.
inline double isleRoof(const std::vector<float>& roof, double reach, double across, double x, double z) {
    constexpr int n=IsleShape::kRoof; const double u=(x+reach)/(2*reach)*n-.5, v=(z+across)/(2*across)*n-.5; const int i=int(std::floor(u)), j=int(std::floor(v)); if (i<0 || j<0 || i>=n-1 || j>=n-1 || roof.size()<std::size_t(n*n)) return NAN;
    double s=0; for (int k=0;k<4;++k) { const float h=roof[std::size_t((j+(k>>1))*n+i+(k&1))]; if (h<-1e8f) return NAN; s+=h*(k&1 ? u-i : 1-u+i)*(k>>1 ? v-j : 1-v+j); } return s;
}
/// The wood on a back, as plant() of Wood.h lays it out: none on the edge, on steep ground or in the bed of a stream.
inline Grove isleGrove(const IsleShape& s, const std::vector<float>& roof, const std::vector<float>& ledge, const IsleFrame& f, const Wood& w, const Climate& c) {
    Grove g; g.middle=f.at; const double gap=w.crownM*.70, reach=s.reach(), across=s.across(), a=s.radius(); const int n=int(reach/gap)+1, m=int(across/gap)+1; std::vector<double> share; double all=0; for (const auto& k:w.kinds) { share.push_back(w.share(k,c)*(k.bush ? .5 : 1)); all+=share.back(); } if (all<=0) return g;
    for (int j=-m;j<=m;++j) for (int i=-n;i<=n;++i) {
        const std::uint32_t h=s.seed()*2654435761u^std::uint32_t(i+512)*73856093u^std::uint32_t(j+512)*19349663u; const auto r=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); };
        const double x=(i+r(1)*.9)*gap, z=(j+r(2)*.9)*gap, y=isleRoof(roof,reach,across,x,z), e=std::max(s.thick()*.045,2.), px=isleRoof(roof,reach,across,x+e,z), mx=isleRoof(roof,reach,across,x-e,z), pz=isleRoof(roof,reach,across,x,z+e), mz=isleRoof(roof,reach,across,x,z-e); if (std::isnan(y+px+mx+pz+mz)) continue;
        const double steep=std::hypot(px-mx,pz-mz)/(2*e); if (steep>1.1 || r(3)<steep*.6) continue; bool wet=false; for (int k=0;k<s.falls();++k) { const double q=std::cos(s.fall(k)), t=std::sin(s.fall(k)); wet|=x*q+z*t>a*.3 && std::fabs(z*q-x*t)<a*.045+2; } if (wet) continue;
        double left=r(4)*all; std::size_t kind=0; while (kind+1<share.size() && left>=share[kind]) left-=share[kind++];
        const double age=w.kinds[kind].bush ? -.2+.2*r(5) : std::clamp(.15+.85*r(5)-(a<40 ? .35 : 0),0.,1.); const Vec foot=f.x*x+f.y*(y-.45)+f.z*z; g.trees.push_back({float(foot.x),float(foot.y),float(foot.z),float(r(6)),float(age),float(kind),.8f,0});
    }
    // On the ledges bushes and young trees.
    for (std::size_t i=0;i+2<ledge.size();i+=3) { const std::uint32_t h=s.seed()*2654435761u^std::uint32_t(i)*83492791u; const auto r=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); }; double left=r(4)*all; std::size_t kind=0; while (kind+1<share.size() && left>=share[kind]) left-=share[kind++];
        const Vec foot=f.x*ledge[i]+f.y*(ledge[i+1]-.6)+f.z*ledge[i+2]; g.trees.push_back({float(foot.x),float(foot.y),float(foot.z),float(r(6)),float(w.kinds[kind].bush ? -.2+.2*r(5) : .05+.35*r(5)),float(kind),.8f,0}); }
    return g;
}

} // namespace genesis::planet

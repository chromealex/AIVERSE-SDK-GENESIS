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

/// Where they hang: the middle of the valley, the way it runs, degrees from north to the east, and its floor over the radius, m.
struct IslePlace { double lat=0, lon=0, along=0, floor=0; std::uint32_t seed=1; };
struct Isle { std::uint32_t seed=1; double radius=100; double along=0, across=0, up=0; };     // from the middle of the place; up: of the edge over the floor

class IsleShape : Lattice {
    static constexpr std::array<std::uint32_t,3> kNoCell{};
public:
    static constexpr int kRoof=64;                      // the back as a square of heights, for trees and water
    IsleShape(std::uint32_t seed, double radius) : seed_(seed), a_(radius) {
        deep_=a_*(.80+.80*part(1)); wide_=.86+.28*part(2); high_=a_*(.10+.14*part(3)*part(3)); turn_=part(4)*2*kPi;
        falls_=a_>150 ? 2 : a_>70 ? 1 : 0; for (int i=0;i<falls_;++i) fall_[std::size_t(i)]=turn_+(i ? 1.9+1.6*part(6) : 0);
    }
    std::uint32_t seed() const { return seed_; }
    double radius() const { return a_; }
    double length() const { return 2*reach(); }
    double top() const { return high_*1.7+a_*.12+1; }           // nothing of it is higher,
    double bottom() const { return -deep_*2.1-a_*.25-1; }      // deeper
    double reach() const { return a_*1.62+1; }                  // or farther out
    /// Streams that leave it: the way of each from the middle, radians from x to z.
    int falls() const { return falls_; }
    double fall(int i) const { return fall_[std::size_t(i)]; }
    double part(std::uint32_t salt) const { return bergPart(seed_*2654435761u+31u,salt*0x9E3779B1u); }

    /// Below zero inside. Waves of its surface shorter than two steps are left out.
    template<class F> F solid(const Vec3<F>& P, double step) const {
        const F one(1), k(1/a_); const auto wave=[&](const Vec3<F>& p, double l, std::uint32_t s) { return noise<false>(kNoCell,turned(int(s%3u),p)*F(1/l),seed_+s).v; };
        const F x=P.x*F(1/wide_), z=P.z*F(wide_); const Vec3<F> flat{P.x,F(a_*.37),P.z};
        // Round it bays and headlands, over it hills, under it spurs: the largest hang from the middle.
        const F edge=one+wave(flat,a_*.95,1)*F(.34)+wave(flat,a_*.38,2)*F(.20), u=root(x*x+z*z+F(1e-6))*k/edge, in=most(one-u*u,F(0));
        const F hill=(F(.35)+wave(flat,a_*.62,3))*in*F(high_*1.6)+wave(flat,a_*.21,4)*F(a_*.05)*smooth(0,.25,in);
        const F spur=most(F(.58)+wave(flat,a_*.50,5)*F(.85)+wave(flat,a_*.21,6)*F(.42),F(0)), keel=F(a_*.10)+(in*F(.30)+in*in*F(.70))*(F(.30)+spur*F(1.05))*F(deep_);
        F f=most(most((P.y-hill)*F(.92),(-P.y-keel)*F(.52)),(u-one)*F(a_*.74));
        for (int i=0;i<falls_;++i) {      // the bed of a stream, cut deeper towards the edge
            const double c=std::cos(fall_[std::size_t(i)]), s=std::sin(fall_[std::size_t(i)]); const F far=(P.x*F(c)+P.z*F(s))*k, off=planet::size(P.z*F(c)-P.x*F(s)+wave(flat,a_*.4,8)*F(a_*.10)*smooth(.95,.5,far));
            f=most(f,(F(a_*.030)*smooth(.25,.9,far)-off*F(.45)-most(P.y-hill,F(0))*F(.5)-smooth(-.02,-.12,(P.y-hill)*k)*F(a_)));
        }
        if (!any(planet::size(f)<F(a_*.22+1))) return f;
        // Cliffs: tall cracks, ledges of harder beds, lumps of every size down to the mesh. The back is worn smooth.
        const F wild=F(.22)+smooth(.02,-.10,(P.y-hill)*k)*F(.78); F rough(0);
        for (const double l:{a_*.17,a_*.065}) if (const double w=ramp(2,4,l/step); w>0) { const Vec3<F> tall{P.x,P.y*F(.22),P.z}; const F q=wave(tall,l,l>a_*.1 ? 11 : 12); rough=rough+(smooth(.30,0,planet::size(q))-F(.35))*F(l*.30*w); }
        const F bed=P.y+wave(P,a_*.55,14)*F(a_*.10); for (const double l:{a_*.15,a_*.055}) if (const double w=ramp(2,4,l/step); w>0) rough=rough+wave(Vec3<F>{F(.4),bed,F(.7)},l,l>a_*.1 ? 15 : 16)*F(l*.34*w);
        std::uint32_t id=21; for (double l=a_*.30;l>.5;l*=.5,++id) { const double w=ramp(2,4,l/step); if (w<=0) break; rough=rough+wave(P,l,id)*F(l*.20*w); }
        return f+rough*wild;
    }
    /// Over the back at (x,z), looked for from above; NaN where there is none.
    double ground(double x, double z) const { const double t=drop({x,top(),z},{0,-1,0},top()-bottom()); return t<0 ? NAN : top()-t; }
    /// Metres along a line to the rock, below zero: none within `far`.
    double drop(Vec from, Vec to, double far) const {
        const double step=a_/40; double t=0;
        for (int i=0;i<96 && t<far;++i) {
            // Eight places ahead at once; the first that is inside ends the way.
            const double here=solid(Vec3<Real>{Real(float(from.x+to.x*t)),Real(float(from.y+to.y*t)),Real(float(from.z+to.z*t))},step)[0]; if (here<a_*.0015) return t; t+=std::max(here*.62,a_*.001);
        }
        return -1;
    }
    /// Heights of the back over the square 2 reach() wide, row by row along x; -1e9 where there is none.
    std::vector<float> roof() const {
        std::vector<float> out(kRoof*kRoof); const double s=2*reach()/kRoof, step=a_/40, from=top(), to=-a_*.30; constexpr int kDown=48; static_assert(kDown%kLanes==0);
        for (int j=0;j<kRoof;++j) for (int i=0;i<kRoof;++i) {
            Vec3<Real> P; P.x=Real(float((i+.5)*s-reach())); P.z=Real(float((j+.5)*s-reach())); float above=1, high=-1e9f; double was=from;
            if (std::hypot(double(P.x[0]),double(P.z[0]))<reach()) for (int k=0;k<kDown && high<-1e8f;k+=kLanes) { for (int l=0;l<kLanes;++l) P.y[l]=float(from+(to-from)*(k+l)/(kDown-1)); const Real f=solid(P,step);
                for (int l=0;l<kLanes;++l) { if (f[l]<0) { high=float(P.y[l]+(was-P.y[l])*(-f[l])/std::max(above-f[l],1e-4f)); break; } above=f[l]; was=P.y[l]; } }
            out[std::size_t(j*kRoof+i)]=high;
        }
        return out;
    }
    /// For the mesh: the open part of the sky and what stands in hollows; whether water runs there.
    void look(const Vec3<Real>& P, const Real&, double step, IcebergShape::Look* out) const {
        const double r=std::max(a_*.10,step*2); const Real open=solid(Vec3<Real>{P.x,P.y+Real(r),P.z},r*.5)*Real(1/r), deep=solid(Vec3<Real>{P.x*Real(1+.10),P.y,P.z*Real(1+.10)},r*.5)*Real(1/r); Real wet(0);
        for (int i=0;i<falls_;++i) { const float c=float(std::cos(fall_[std::size_t(i)])), s=float(std::sin(fall_[std::size_t(i)])); wet=most(wet,smooth(.085,.03,planet::size(P.z*Real(c)-P.x*Real(s))*Real(1/a_))*smooth(.3,.6,(P.x*Real(c)+P.z*Real(s))*Real(1/a_))); }
        for (int l=0;l<kLanes;++l) out[l]={std::clamp(.5f+.5f*open[l],0.f,1.f),wet[l],std::clamp(.55f+.45f*deep[l],0.f,1.f)};
    }

private:
    std::uint32_t seed_; double a_, deep_=1, wide_=1, high_=1, turn_=0; int falls_=0; std::array<double,2> fall_{};
};

/// The islands of a place: eight large ones along the valley, small ones about each of them. None touches another.
inline std::vector<Isle> islesOver(const IslePlace& p) {
    static constexpr double large[][4]={{-3500,-160,620,165},{-2050,330,980,215},{-1150,-330,700,130},{-150,60,1120,285},{1050,430,800,150},{1650,-330,1240,235},{2950,90,840,200},{4300,-120,1180,255}};      // along, across, up, radius
    std::vector<Isle> out; std::uint32_t n=0; const auto r=[&](double a, double b) { return a+(b-a)*bergPart(p.seed*2654435761u+5u,(++n)*0x9E3779B1u); };
    std::vector<IsleShape> made; const auto fits=[&](const Isle& q, const IsleShape& s) {
        for (std::size_t i=0;i<out.size();++i) { const double off=std::hypot(q.along-out[i].along,q.across-out[i].across), gap=15+.1*q.radius; if (off>s.reach()+made[i].reach()+gap) continue; if (q.up+s.bottom()>out[i].up+made[i].top()+gap || q.up+s.top()<out[i].up+made[i].bottom()-gap) continue; return false; }
        return true; };
    const auto put=[&](Isle q) { const IsleShape s(q.seed,q.radius); if (!fits(q,s)) return; out.push_back(q); made.push_back(s); };
    for (const auto& l:large) put({p.seed+std::uint32_t(out.size())*101u+1u,l[3],l[0],l[1],l[2]});
    const std::size_t many=out.size();
    for (std::size_t i=0;i<many;++i) for (int k=0;k<9;++k) { const Isle& of=out[i]; const double a=r(0,2*kPi), size=of.radius*r(.07,.36), far=of.radius*r(1.5,2.7); put({p.seed+7000u+n,std::max(size,9.),of.along+std::cos(a)*far,of.across+std::sin(a)*far*.8,of.up+of.radius*r(-1.5,.75)}); }
    return out;
}
/// Axes of an island in those of the planet: its middle, x along the valley, y up, z to the right of x.
struct IsleFrame { Vec at, x, y, z; Vec out(const Vec& p) const { return at+x*p.x+y*p.y+z*p.z; } Vec in(const Vec& p) const { const Vec d=p-at; return {dot(d,x),dot(d,y),dot(d,z)}; } Vec way(const Vec& d) const { return {dot(d,x),dot(d,y),dot(d,z)}; } };
inline IsleFrame isleFrame(const IslePlace& p, const Isle& i, double radius) {
    const Vec up=direction(p.lat,p.lon), east=normalize(cross({0,1,0},up)), north=cross(up,east); const double a=p.along*kPi/180; const Vec along=east*std::sin(a)+north*std::cos(a), right=east*std::cos(a)-north*std::sin(a);
    IsleFrame f; f.y=normalize(up*radius+along*i.along+right*i.across); f.at=f.y*(radius+p.floor+i.up); f.x=normalize(along-f.y*dot(along,f.y)); f.z=normalize(right-f.y*dot(right,f.y)-f.x*dot(right,f.x)); return f;
}

/// Three meshes of an island, the finest last.
inline constexpr int kIsleLevels=3;
inline double isleStep(double radius, int level) { return std::max(radius/(level==0 ? 14. : level==1 ? 34. : 84.),level==0 ? 1.2 : level==1 ? .5 : .22); }
/// An island as the four numbers of a tile, the only thing a worker is asked by.
inline Tile isleTile(const Isle& i, int level) { return {level,0,std::int32_t(i.seed),std::int32_t(std::lround(i.radius*16))}; }

/// place: metres; normal; stuff: 0 rock, 1 hanging green, and for that across -1..1; look: open sky, water, hollow, for the green the way down it.
struct IslePoint { float place[3]; std::int8_t normal[4]; std::uint8_t look[4]; };
struct IsleMesh {
    std::vector<IslePoint> points; std::vector<std::uint32_t> index; std::vector<float> roof;
    bool read(const std::uint8_t* b, std::size_t size) {
        std::uint32_t n[3]; if (size<sizeof n) return false; std::memcpy(n,b,sizeof n); if (size!=sizeof n+n[0]*sizeof(IslePoint)+n[1]*4ull+n[2]*4ull) return false; b+=sizeof n;
        points.resize(n[0]); std::memcpy(points.data(),b,n[0]*sizeof(IslePoint)); b+=n[0]*sizeof(IslePoint); index.resize(n[1]); std::memcpy(index.data(),b,n[1]*4ull); b+=n[1]*4ull; roof.resize(n[2]); if (n[2]) std::memcpy(roof.data(),b,n[2]*4ull); return true;
    }
};
inline IsleMesh isleMesh(const IsleShape& s, int level) {
    const double step=isleStep(s.radius(),level), a=s.radius(); const int r=int(std::ceil(s.reach()/step))+1; const auto m=meshIceberg(s,step,{-r,int(std::floor(s.bottom()/step))-1,-r},{r,int(std::ceil(s.top()/step))+1,r}); IsleMesh out;
    const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x,0.,1.)*255)); }; const auto part=[](double x) { return std::int8_t(std::lround(std::clamp(x,-1.,1.)*127)); };
    out.points.reserve(m.points.size()*5/4); out.index=m.index; for (const auto& v:m.points) out.points.push_back({{v.place[0],v.place[1],v.place[2]},{part(v.normal[0]),part(v.normal[1]),part(v.normal[2]),0},{byte(v.look.snow),byte(v.look.blue),byte(v.look.light),0}});
    if (level==0) out.roof=s.roof();
    // Creepers and roots hang where the back ends and from ledges: two strips across each other.
    // They grow in curtains with bare rock between.
    if (level>0) for (std::size_t i=0, n=m.points.size();i<n;++i) {
        const auto& v=m.points[i]; const std::uint32_t h=std::uint32_t(std::lround(v.place[0]*8))*73856093u^std::uint32_t(std::lround(v.place[1]*8))*19349663u^std::uint32_t(std::lround(v.place[2]*8))*83492791u; const auto luck=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); };
        const double under=std::clamp((v.place[1]+a*.55)/(a*.5),0.,1.); if (v.normal[1]>.45 || v.normal[1]<-.75 || under<=0) continue;
        const double t0=std::atan2(double(v.place[2]),double(v.place[0])), thick=std::clamp(.30+.55*std::sin(t0*5+s.part(7)*6)+.45*std::sin(t0*13+s.part(8)*6)+.25*std::sin(t0*31),0.,1.); if (luck(1)>step*step*.030*under*under*thick) continue;
        const double tall=(4+std::min(a*.20,38.)*luck(2)*luck(2)*(.4+.6*thick))*(.4+.6*under), wide=.5+tall*.045+.6*luck(3), out_=.35, x=v.place[0]+v.normal[0]*out_, z=v.place[2]+v.normal[2]*out_, y=v.place[1]+.4;
        for (int q=0;q<2;++q) { const double t=luck(4)*kPi+q*kPi/2, dx=std::cos(t)*wide, dz=std::sin(t)*wide; const auto from=std::uint32_t(out.points.size());
            for (int k=0;k<4;++k) for (int e:{-1,1}) { const double d=k/3., sway=(luck(5+std::uint32_t(k))-.5)*tall*.10*d; out.points.push_back({{float(x+dx*e*(1-.55*d)+sway),float(y-tall*d),float(z+dz*e*(1-.55*d)+sway)},{part(v.normal[0]),part(std::max(v.normal[1],.1f)),part(v.normal[2]),std::int8_t(e*127)},{byte(v.look.snow),byte(luck(9)),byte(v.look.light),std::uint8_t(1+k*84)}}); }
            for (std::uint32_t k=0;k<3;++k) for (const std::uint32_t c:{0u,1u,3u,0u,3u,2u}) out.index.push_back(from+k*2+c); }
    }
    return out;
}
inline void growIsle(const Tile& t, std::vector<std::uint8_t>& out) {
    const IsleMesh m=isleMesh(IsleShape(std::uint32_t(t.x),t.y/16.),std::clamp(t.face,0,kIsleLevels-1)); const std::uint32_t n[3]={std::uint32_t(m.points.size()),std::uint32_t(m.index.size()),std::uint32_t(m.roof.size())};
    out.resize(sizeof n+n[0]*sizeof(IslePoint)+n[1]*4ull+n[2]*4ull); auto* b=out.data(); std::memcpy(b,n,sizeof n); b+=sizeof n; std::memcpy(b,m.points.data(),n[0]*sizeof(IslePoint)); b+=n[0]*sizeof(IslePoint); std::memcpy(b,m.index.data(),n[1]*4ull); b+=n[1]*4ull; if (n[2]) std::memcpy(b,m.roof.data(),n[2]*4ull);
}

/// Height of a back between the places of its square; NaN over the edge.
inline double isleRoof(const std::vector<float>& roof, double reach, double x, double z) {
    constexpr int n=IsleShape::kRoof; const double u=(x+reach)/(2*reach)*n-.5, v=(z+reach)/(2*reach)*n-.5; const int i=int(std::floor(u)), j=int(std::floor(v)); if (i<0 || j<0 || i>=n-1 || j>=n-1 || roof.size()<std::size_t(n*n)) return NAN;
    double s=0; for (int k=0;k<4;++k) { const float h=roof[std::size_t((j+(k>>1))*n+i+(k&1))]; if (h<-1e8f) return NAN; s+=h*(k&1 ? u-i : 1-u+i)*(k>>1 ? v-j : 1-v+j); } return s;
}
/// The wood on a back, as plant() of Wood.h lays it out: none on the edge, on steep ground or in the bed of a stream.
inline Grove isleGrove(const IsleShape& s, const std::vector<float>& roof, const IsleFrame& f, const Wood& w, const Climate& c) {
    Grove g; g.middle=f.at; const double gap=w.crownM*.70, reach=s.reach(), a=s.radius(); const int n=int(reach/gap)+1; std::vector<double> share; double all=0; for (const auto& k:w.kinds) { share.push_back(w.share(k,c)*(k.storey>1 ? .3 : k.bush ? .5 : 1)); all+=share.back(); } if (all<=0) return g;
    for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) {
        const std::uint32_t h=s.seed()*2654435761u^std::uint32_t(i+512)*73856093u^std::uint32_t(j+512)*19349663u; const auto r=[&](std::uint32_t k) { return bergPart(h,k*0x9E3779B1u); };
        const double x=(i+r(1)*.9)*gap, z=(j+r(2)*.9)*gap, y=isleRoof(roof,reach,x,z), e=std::max(a*.045,2.), px=isleRoof(roof,reach,x+e,z), mx=isleRoof(roof,reach,x-e,z), pz=isleRoof(roof,reach,x,z+e), mz=isleRoof(roof,reach,x,z-e); if (std::isnan(y+px+mx+pz+mz)) continue;
        const double steep=std::hypot(px-mx,pz-mz)/(2*e); if (steep>1.1 || r(3)<steep*.6) continue; bool wet=false; for (int k=0;k<s.falls();++k) { const double q=std::cos(s.fall(k)), t=std::sin(s.fall(k)); wet|=x*q+z*t>a*.3 && std::fabs(z*q-x*t)<a*.045+2; } if (wet) continue;
        double left=r(4)*all; std::size_t kind=0; while (kind+1<share.size() && left>=share[kind]) left-=share[kind++];
        const double age=w.kinds[kind].storey ? aged(w.kinds[kind].storey,r(5)) : w.kinds[kind].bush ? -.2+.2*r(5) : std::clamp(.15+.85*r(5)-(a<40 ? .35 : 0),0.,1.); const Vec foot=f.x*x+f.y*(y-.45)+f.z*z; g.trees.push_back({float(foot.x),float(foot.y),float(foot.z),float(r(6)),float(age),float(kind),.8f,0});
    }
    return g;
}

} // namespace genesis::planet

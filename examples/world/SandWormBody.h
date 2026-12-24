#pragma once
// The body of the sand worm (planet/SandWorm.h) as a mesh, made from numbers when somebody comes near it: a trunk of heavy rings, each over the next, folds between them,
// a round mouth whose throat goes far in, and teeth like needles of crystal in rows round it. After the words of the novel; the model is ours. No renderer here.
//
// Everything is in the straight body: x to its right, y up, z metres behind the nose. The shader bends it along the way.
#include "../planet/SandWorm.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {

struct SandWormPoint { float at[3], normal[3], own[4]; };       // own: part (Part below), then what the shader wants to know of that part
struct SandWormBody {
    enum Part { Trunk, Tooth, Maw };
    std::vector<SandWormPoint> points; std::vector<std::uint32_t> index;
    /// fine: 1 for a computer, 2 for a phone: every second point.
    static SandWormBody make(int fine=1) { SandWormBody b; b.trunk(720/fine,112/fine); b.maw(40/fine,112/fine); b.teeth(fine); return b; }

    static double ease(double a, double b, double x) { return planet::SandWorm::ease((x-a)/(b-a)); }
    static constexpr double kRing=6.4, kLip=.3, kThroat=30;      // metres: from one ring to the next, where the lip turns in, how deep the mouth goes
    /// Radius of the trunk without its rings.
    static double girth(double z) {
        const double head=8.3+2.7*std::pow(std::clamp(z/26,0.,1.),.62), tail=ease(planet::SandWorm::kLong,planet::SandWorm::kLong-105,z);      // the tail is long and blunt at its end
        return head*(.10+.90*std::pow(tail,.72))*(1+.022*std::sin(z*.083+1)+.012*std::sin(z*.21));
    }
    struct Cut { double wide, top, low; };       // half the width, over and under the middle
    static Cut cut(double z) { const double r=girth(z); return {r*1.03,r,r*.94}; }
    /// How far a ring stands out, 0..1, and how far along it one is. The edge wavers round the body. The same in the shader.
    static double along(double z, double a) { const double q=(z+.55*std::sin(a*3+std::floor(z/kRing)*2.1)*ease(4,14,z))/kRing; return q-std::floor(q); }
    static double ring(double t) { return (.30+.70*std::pow(t,.75))*(1-ease(.88,1,t)); }

private:
    using V=planet::Vec;
    void put(V p, V n, double part, double a, double b, double c) { points.push_back({{float(p.x),float(p.y),float(p.z)},{float(n.x),float(n.y),float(n.z)},{float(part),float(a),float(b),float(c)}}); }
    /// A sheet of (nu+1) x (nv+1) points of f(u,v), 0..1 each, with normals out of its own slopes. flip: the other side is the outer one; its last row lies on the first.
    template<class F, class G> void sheet(int nu, int nv, F f, G own, bool flip) {
        const auto first=std::uint32_t(points.size()); std::vector<V> p_(std::size_t((nu+1)*(nv+1))); const auto knot=[&](int i, int j) -> V& { return p_[std::size_t(j*(nu+1)+i)]; };
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) knot(i,j)=f(double(i)/nu,double(j)/nv);
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) {
            const double u=double(i)/nu, v=double(j)/nv; const V p=knot(i,j), a=knot(std::min(i+1,nu),j)-knot(std::max(i-1,0),j), b=j==0 || j==nv ? knot(i,1)-knot(i,nv-1) : knot(i,j+1)-knot(i,j-1); V n=planet::cross(a,b); const double l=planet::length(n); n=l>1e-12 ? n*((flip ? -1 : 1)/l) : V{0,1,0};
            const auto o=own(u,v,p); put(p,n,o[0],o[1],o[2],o[3]); }
        const auto w=std::uint32_t(nu+1); for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) { const std::uint32_t a=first+std::uint32_t(j)*w+std::uint32_t(i); for (std::uint32_t q:{a,a+1,a+w+1,a,a+w+1,a+w}) index.push_back(q); }
    }
    static V skin(double z, double a) {       // a: 0 on the back, pi/2 the right flank
        const Cut c=cut(z); const double s=std::sin(a), k=std::cos(a), size=c.top/11, t=along(z,a);
        const double lumps=.16*std::sin(a*9+std::floor(z/kRing)*1.7)*std::sin(z*.37)+.10*std::sin(a*17+z*.9), out=(1.05*ring(t)+lumps)*size*ease(0,5,z);
        const double lip=.55*std::exp(-(z-1.6)*(z-1.6)/2.2)*(1+.35*std::sin(a*24));      // folds of the lip
        const double r=out+lip-1.1*(1-ease(0,1.7,z)); return {s*(c.wide+r),k*((k>0 ? c.top : c.low)+r),z};
    }
    void trunk(int nu, int nv) {
        const auto far=[](double u) { return planet::SandWorm::kLong*(u*u*.12+u*.88); };
        sheet(nu,nv,[&](double u, double v) { return skin(far(u),(v*2-1)*planet::kPi); },[&](double u, double v, V) { const double z=far(u), a=(v*2-1)*planet::kPi, t=along(z,a); return std::array<double,4>{double(Trunk),a,.38+.62*ease(0,.22,t),t}; },false);
        const auto w=std::uint32_t(nu+1), mid=std::uint32_t(points.size()); const double end=planet::SandWorm::kLong; put({0,0,end+.8},{0,0,1},Trunk,0,.6,.5); for (int j=0;j<nv;++j) for (std::uint32_t q:{std::uint32_t(j)*w+std::uint32_t(nu),mid,std::uint32_t(j+1)*w+std::uint32_t(nu)}) index.push_back(q);      // shut behind
    }
    /// The way in: from the lip a funnel, then a throat in folds.
    static double gape(double z) { return std::max((7.15-3.5*ease(0,13,z)-1.9*ease(12,kThroat,z)),.9); }
    static V gum(double z, double a) { const double r=gape(z)+.30*std::sin(z*2.4)*ease(1,5,z)+.16*std::sin(a*15+z*.5)*ease(.5,4,z); return {std::sin(a)*r*1.03,std::cos(a)*r*.98,z}; }
    void maw(int nu, int nv) {
        sheet(nu,nv,[&](double u, double v) { return gum(kThroat*u*(.35+.65*u),(v*2-1)*planet::kPi); },[&](double u, double v, V) { const double z=kThroat*u*(.35+.65*u); return std::array<double,4>{double(Maw),(v*2-1)*planet::kPi,z,0}; },true);
    }
    static double chance(int i, int k) { std::uint32_t h=std::uint32_t(i)*2654435761u^std::uint32_t(k)*2246822519u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>13; return double(h>>8)/16777216.; }
    /// Seven rows of needles round the mouth, the outer ones the longest; all lean inwards and back, so that what goes in does not come out.
    void teeth(int fine) {
        int id=0; for (int row=0;row<7;++row) { const int n=(66-6*row)/(fine>1 ? 2 : 1); const double z0=.7+row*1.55; for (int i=0;i<n;++i,++id) {
            const double a=2*planet::kPi*(i+.5*(row&1)+(chance(id,1)-.5)*.5)/n-planet::kPi, z=z0+(chance(id,2)-.5)*.8, tall=(3.5-.30*row)*(.72+.5*chance(id,3)), thick=(.17+.05*chance(id,4))*(fine>1 ? 1.5 : 1)*(1-.05*row);
            const V foot=gum(z,a), in=V{-std::sin(a),-std::cos(a),0}, side=V{std::cos(a),-std::sin(a),0}; const double lean=.30+.12*row+.25*(chance(id,5)-.5); const V way=planet::normalize(in+V{0,0,lean-.55*(row==0)}+side*(.24*(chance(id,6)-.5)));
            const V e=planet::normalize(planet::cross(way,V{0,0,1})), g=planet::cross(way,e); constexpr int K=5; const auto first=std::uint32_t(points.size());
            for (int s=0;s<3;++s) { const double v=s/2.5, r=thick*(1-.55*v); const V mid=foot+way*(tall*v-.25)+V{0,0,tall*.16*v*v}; for (int k=0;k<K;++k) { const double b=2*planet::kPi*k/K; const V o=e*std::cos(b)+g*std::sin(b); put(mid+o*r,o,Tooth,v,a,chance(id,7)); } }
            put(foot+way*(tall-.25)+V{0,0,tall*.16},way,Tooth,1,a,chance(id,7)); const auto tip=first+3*K;
            for (std::uint32_t k=0;k<K;++k) { const std::uint32_t q=(k+1)%K; for (std::uint32_t s=0;s<2;++s) for (std::uint32_t v:{s*K+k,s*K+q,(s+1)*K+q,s*K+k,(s+1)*K+q,(s+1)*K+k}) index.push_back(first+v); for (std::uint32_t v:{first+2*K+k,first+2*K+q,tip}) index.push_back(v); } } }
    }
};

} // namespace genesis::world

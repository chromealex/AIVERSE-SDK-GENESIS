#pragma once
// The body of the ridger (planet/Ridger.h) as a mesh, made from numbers when somebody comes near it: a flat trunk in staggered plates, a head like a spade, grooves along
// a pale belly, a row of sails on the back, two pairs of paddles that dig, a fluke. An animal of our own. No renderer here.
//
// Everything is in the straight body: x to its right, y up, z metres behind the nose. The shader bends it along the way.
#include "../planet/Ridger.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {

struct RidgerPoint { float at[3], normal[3], own[4]; };       // own: part (Part below), then what the shader wants to know of that part
struct RidgerBody {
    enum Part { Trunk, Sail, Paddle, Eye };
    std::vector<RidgerPoint> points; std::vector<std::uint32_t> index;
    /// fine: 1 for a computer, 2 for a phone: every second point.
    static RidgerBody make(int fine=1) { RidgerBody b; b.trunk(440/fine,128/fine); b.sails(12/fine); b.paddles(28/fine); b.eyes(); return b; }

    static double ease(double a, double b, double x) { return planet::Ridger::ease((x-a)/(b-a)); }
    struct Cut { double wide, top, low; };       // half the width, over and under the middle
    static Cut cut(double z) {
        static constexpr double t[][4]={{0,.5,.18,.16},{1.2,3.6,.55,.45},{4,6.9,1.35,.95},{8.5,8.7,2.5,1.7},{13,8.6,3.5,2.5},{18,7.0,4.1,3.3},{24,6.4,4.5,3.9},{34,7.4,5.1,4.3},{46,7.5,5.2,4.3},{60,6.6,4.6,3.7},{74,5.0,3.6,2.8},{88,3.1,2.4,1.8},{98,1.7,1.5,1.05},{105,.9,.8,.55},{110,.25,.12,.1}};
        constexpr int n=int(std::size(t)); int i=0; while (i<n-2 && t[i+1][0]<z) ++i; const auto& a=t[std::max(i-1,0)]; const auto& b=t[i]; const auto& c=t[i+1]; const auto& d=t[std::min(i+2,n-1)];
        const double h=c[0]-b[0], u=std::clamp((z-b[0])/h,0.,1.), u2=u*u, u3=u2*u; double o[3];
        for (int k=1;k<4;++k) { const double m=(c[k]-a[k])/std::max(c[0]-a[0],1e-9)*h, q=(d[k]-b[k])/std::max(d[0]-b[0],1e-9)*h; o[k-1]=std::max((2*u3-3*u2+1)*b[k]+(u3-2*u2+u)*m+(3*u2-2*u3)*c[k]+(u3-u2)*q,.06); }
        return {o[0],o[1],o[2]};
    }
    /// How far a plate stands out, 0..1; rows 3.1 m apart, each shifted by half a plate, the hind edge of one over the next. The same in the shader.
    static double plate(double z, double a) {
        double best=0; for (int k=0;k<2;++k) { const double row=std::floor(z/3.1)-k, along=(z/3.1-row)/1.55, c=a*7/planet::kPi+(std::fmod(row+64,2.)<.5 ? 0 : .5), across=std::fabs(c-std::floor(c)-.5)*2; if (along>1) continue;
            const double edge=1-.42*std::pow(across,2.4)-along; if (edge<=0) continue; best=std::max(best,(.30+.70*along)*ease(0,.07,edge)*(1-ease(.90,1.,across)*.6)); }
        return best;
    }

private:
    using V=planet::Vec;
    void put(V p, V n, double part, double a, double b, double c) { points.push_back({{float(p.x),float(p.y),float(p.z)},{float(n.x),float(n.y),float(n.z)},{float(part),float(a),float(b),float(c)}}); }
    /// A sheet of (nu+1) x (nv+1) points of f(u,v), 0..1 each, with normals out of its own slopes. flip: the other side is the outer one; round: its last row lies on the first.
    template<class F, class G> void sheet(int nu, int nv, F f, G own, bool flip, bool round=false) {
        const auto first=std::uint32_t(points.size()); std::vector<V> p_(std::size_t((nu+1)*(nv+1))); const auto knot=[&](int i, int j) -> V& { return p_[std::size_t(j*(nu+1)+i)]; };
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) knot(i,j)=f(double(i)/nu,double(j)/nv);
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) {
            const double u=double(i)/nu, v=double(j)/nv; const V p=knot(i,j), a=knot(std::min(i+1,nu),j)-knot(std::max(i-1,0),j), b=round && (j==0 || j==nv) ? knot(i,1)-knot(i,nv-1) : knot(i,std::min(j+1,nv))-knot(i,std::max(j-1,0)); V n=planet::cross(a,b); const double l=planet::length(n); n=l>1e-12 ? n*((flip ? -1 : 1)/l) : V{0,1,0};
            const auto o=own(u,v,p); put(p,n,o[0],o[1],o[2],o[3]); }
        const auto w=std::uint32_t(nu+1); for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) { const std::uint32_t a=first+std::uint32_t(j)*w+std::uint32_t(i); for (std::uint32_t q:{a,a+1,a+w+1,a,a+w+1,a+w}) index.push_back(q); }
    }
    static V skin(double z, double a) {
        const Cut c=cut(z); const double s=std::sin(a), k=std::cos(a), head=1-ease(12,24,z), up=k>0 ? c.top : c.low;     // a: 0 on the back, pi/2 the right flank
        // Rather square than round, and the head has an edge like a spade.
        const double p=.80+.45*head; double x=c.wide*(s<0 ? -1 : 1)*std::pow(std::fabs(s),.80), y=up*(k<0 ? -1 : 1)*std::pow(std::fabs(k),p);
        const double armour=ease(-.38,-.12,k)*ease(9,19,z)*(1-ease(98,106,z)), belly=ease(-.30,-.60,k)*ease(7,16,z)*(1-ease(66,84,z));
        const double out=armour*.62*plate(z,a)-belly*.30*std::pow(std::fabs(std::sin(a*26)),.7)+.35*(1-armour)*(1-belly)*std::sin(z*.9+3*std::sin(a*2))*ease(2,12,z)*.25;
        // The line of the mouth runs round the edge of the spade, a lip over it; brows over the eyes; a keel along the back that carries the sails.
        const double mouth=(1-ease(13,16.5,z))*std::exp(-(k+.10)*(k+.10)/.0035), lip=(1-ease(12,16,z))*std::exp(-(k-.16)*(k-.16)/.014), brow=std::exp(-(z-14.5)*(z-14.5)/7-(k-.52)*(k-.52)/.018), keel=std::exp(-a*a/.012)*ease(16,24,z)*(1-ease(94,104,z));
        const double grow=out-.75*mouth*ease(1,5,z)+.35*lip*ease(1,5,z)+.95*brow+.75*keel; const V n=planet::normalize(V{s/std::max(c.wide,.3),k/std::max(up,.3),0}); return {x+n.x*grow,y+n.y*grow,z};
    }
    void trunk(int nu, int nv) {
        sheet(nu,nv,[&](double u, double v) { return skin(planet::Ridger::kLong*(u*u*.25+u*.75),(v*2-1)*planet::kPi); },[&](double u, double v, V) { const double z=planet::Ridger::kLong*(u*u*.25+u*.75), a=(v*2-1)*planet::kPi; return std::array<double,4>{double(Trunk),a,.55+.45*std::min(1.,plate(z,a)*1.6),0}; },false,true);
    }
    void sails(int n) {
        for (int k=0;k<15;++k) {
            const double z=23+k*4.9, tall=5.6*std::pow(std::sin(planet::kPi*std::clamp((k+1.6)/17.2,0.,1.)),.8), root=4.6-.12*k, foot=cut(z+2).top+.2;
            for (int side=0;side<2;++side) sheet(n,n,[&](double u, double v) { const double lean=1.05*v*v*tall*.75, chord=root*(1-.80*v)*(1-.25*v*v), thick=.30*(1-.85*v)*std::sqrt(std::max(u*(1-u),0.)*4)+.012, wave=.10*std::sin(u*22)*v*(1-v); const double y=foot+tall*v*(1-.22*u*u); return V{(side ? -1 : 1)*thick+wave,y,z+lean+chord*u}; },
                [&](double u, double v, V) { return std::array<double,4>{double(Sail),u,v,double(k)/15}; },side==0);
        }
        // The fluke, flat as that of a whale.
        for (int s:{-1,1}) for (int side=0;side<2;++side) blade(n*2,s,side,{.3,0,100},9.2,7.5,8.5,.40,0,2);
    }
    void blade(int n, int s, int side, V root, double span, double chord, double sweep, double thick, double droop, double swing) {
        sheet(n,n,[&](double u, double v) { const double w=chord*(1-.72*v)*std::sqrt(std::max(1-v*v*v*v,0.0004)), t=thick*(1-.8*v)*std::sqrt(std::max(u*(1-u),0.)*4)*(1+.10*std::sin(v*26))+.01; return V{s*(root.x+span*v),root.y-droop*v*v+(side ? -t : t),root.z+sweep*v*v+w*(u-.15)+.5*std::pow(u,4)*std::sin(v*20)*(1-v)}; },
            [&](double u, double v, V) { return std::array<double,4>{double(Paddle),u,v,swing}; },(side==0)==(s<0));
    }
    void paddles(int n) { for (int s:{-1,1}) for (int side=0;side<2;++side) { blade(n,s,side,{5.4,-1.6,24},12.5,8.6,9.5,.85,1.5,s<0 ? 0 : .35); blade(n,s,side,{5.0,-1.4,58},8.2,6.0,7.5,.60,1.2,s<0 ? .5 : .85); } }
    void eyes() { for (int s:{-1,1}) for (int k=0;k<2;++k) { const double z=14.6+k*2.6, r=.62-.16*k; const V c=skin(z,s*1.12)*1.+V{s*.02,.05,0}; sheet(12,12,[&](double u, double v) { const double a=u*planet::kPi, b=v*2*planet::kPi; return V{c.x+r*std::sin(a)*std::cos(b),c.y+r*std::cos(a),z+r*1.15*std::sin(a)*std::sin(b)}; },[&](double, double, V p) { return std::array<double,4>{double(Eye),(p.z-z)/r,(p.y-c.y)/r,0}; },true); } }
};

} // namespace genesis::world

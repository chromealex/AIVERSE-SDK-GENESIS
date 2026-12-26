#pragma once
// The form of a thing that is ridden, out of what the model worked out (src/Ride.h, docs/ride.md): nothing here says what such a thing looks like. The hull is as long, wide and high as its
// seats ask, its nose and tail as slim as its pace; every round of blades, the arms that hold them, the wing, the wheels and the bladder have the size and the place they were reckoned with.
//
//   ridden(m, p, X, ride, livery, fine, going)      p: the ground below its middle, X: its way; going: in the air blades that are not needed stand along the way
#include "HamletKit.h"
#include "../../src/Ride.h"
#include <algorithm>
#include <cmath>

namespace genesis::world::hamlet {

struct Livery { Colour hull, glass, bones; int stuff=int(kPaint); };

/// How far a hull stands clear of the ground: on its wheels, or on short legs.
inline double clearance(const aiverse::genesis::ride::Ride& r) { return r.hold==aiverse::genesis::ride::Hold::Wheel ? r.wheelM*.55 : r.way==aiverse::genesis::ride::Way::Open ? .28 : .05; }

inline void ridden(Mesh& m, V p, V X, const aiverse::genesis::ride::Ride& r, const Livery& c, bool fine, bool going) {
    using aiverse::genesis::ride::Hold; if (r.hold==Hold::Body || r.longM<=0) return; X=unit(X); const V Z{0,0,1}, Y=cross(Z,X); const Stuff s=Stuff(c.stuff); const double L=std::min(r.longM,r.hold==Hold::Float && r.gasM3>0 ? r.longM*.35 : r.longM), W=r.wideM, H=r.highM, e=std::sqrt(W*H), lift=clearance(r);
    const double head=std::clamp(.42*r.nose*e/L,.12,.45), tail=std::clamp(.58*r.nose*e/L,.15,.52); const V mid=p+Z*(lift+H/2);
    if (!fine) {      // from afar: eight faces for the hull, and one face up and one down for whatever is flat
        const V n=mid+X*(L/2), t=mid-X*(L/2)+Z*(H*.16), l=mid+X*(L*.08)+Y*(W/2), q=mid+X*(L*.08)-Y*(W/2), u=mid+X*(L*.08)+Z*(H/2), d=mid+X*(L*.08)-Z*(H/2); const auto tri=[&](V a, V b, V e2, Colour k) { V o=cross(b-a,e2-a); if (dot(o,o)<1e-14) return; o=unit(o); if (dot(o,(a+b+e2)*(1/3.)-mid)<0) std::swap(b,e2), o=o*-1.; const auto g=m.point(a,o,k,as(s),0,0); m.point(b,o,k,as(s),0,0); m.point(e2,o,k,as(s),0,0); m.index.insert(m.index.end(),{g,g+1,g+2}); };
        tri(n,l,u,c.glass); tri(n,u,q,c.glass); for (const V o:{l,q}) { tri(n,d,o,c.hull); tri(t,o,u,c.hull); tri(t,d,o,c.hull); }
        const auto flat=[&](V a, V b, V wide, Colour k) { m.quad(a-wide,a+wide,b+wide,b-wide,k,s); m.quad(b-wide,b+wide,a+wide,a-wide,k,s); }; const V up=p+Z*(lift+H*.95);
        if (r.blades>0) { const int across=std::max(r.across,2), rows=std::max(r.blades/across,1); const double far=r.bladeM*1.1, run=(rows-1)*far/2; for (int i=0;i<rows;++i) flat(up+X*(run-i*far)+Y*r.armM,up+X*(run-i*far)-Y*r.armM,X*(.05*r.bladeM+.05),c.bones); for (int g:{-1,1}) for (int k=0;k<across/2;++k) flat(up+X*(run+far*.5)+Y*(g*(r.armM-far*k)),up-X*(run+far*.5)+Y*(g*(r.armM-far*k)),Y*(.045*r.bladeM),c.bones); }
        if (r.spanM>0) flat(up+Y*(r.spanM/2),up-Y*(r.spanM/2),X*(r.chordM/2),c.hull);
        if (r.hold==Hold::Float && r.gasM3>0) { const double R=std::cbrt(r.gasM3*3/(4*planet::kPi*3)); m.turned(p+Z*(lift+H+R*.98)-X*(3*R),X,{{.01,0},{R*.8,R*1.2},{R,R*3},{R*.8,R*4.8},{.01,R*6}},8,c.hull,s); } return; }
    // The hull: a nose as round as a drop, a tail that closes slowly, a body between them.
    const int along=10, round=10; const auto size=[&](double t) { return t<head ? std::sqrt(std::max(1-std::pow(1-t/head,2),0.)) : t>1-tail ? 1-.94*std::pow((t-1+tail)/tail,1.8) : 1.; };
    const auto at=[&](double t, double a) { const double k=size(t), co=std::cos(a), si=std::sin(a), n=2/2.7; return mid+X*(L*(.5-t))+Y*(W/2*k*std::copysign(std::pow(std::fabs(co),n),co))+Z*(H/2*k*std::copysign(std::pow(std::fabs(si),n),si)+(t>1-tail ? H*.16*(1-k) : -H*.06*(1-k))); };
    const auto line=[&](int i) { const double u=double(i)/along; return i==0 ? .004 : i==along ? 1. : u<.4 ? head*std::pow(u/.4,1.6)*1.02 : head+(1-head)*(u-.4)/.6; }; const bool large=r.seats>6;
    for (int i=0;i<along;++i) for (int j=0;j<round;++j) { const double t0=line(i), t1=line(i+1), a0=2*planet::kPi*j/round, a1=2*planet::kPi*(j+1)/round, tm=(t0+t1)/2, up=std::sin((a0+a1)/2); const bool glass=large ? up>.12 && up<.72 && tm>head*.3 && tm<1-tail*.6 : up>.05 && tm>head*.12 && tm<std::max(head+.10,.62);
        const auto n=[&](double t, double a) { const V q=at(t,a); V o=cross(at(t,a+.02)-at(t,a-.02),at(std::max(t-.012,.001),a)-at(std::min(t+.012,1.),a)); if (dot(o,o)<1e-14) return X*(t<.5 ? 1. : -1.); o=unit(o); return dot(o,q-mid-X*(dot(q-mid,X)))<0 ? o*-1. : o; }; const Colour k=glass ? c.glass : c.hull; const V A=at(t0,a0), B=at(t0,a1), C=at(t1,a1), D=at(t1,a0); const auto g=m.point(A,n(t0,a0),k,as(s),0,0); m.point(D,n(t1,a0),k,as(s),0,0); m.point(C,n(t1,a1),k,as(s),0,0); m.point(B,n(t0,a1),k,as(s),0,0); m.face(g,g+1,g+2,g+3); }
    // A flat thing seen from above and below: arms, wings, blades.
    const auto plate=[&](V a, V b, V wideA, V wideB, double thick, Colour k) { const V up=Z*(thick/2); V q[4]{a+wideA,a-wideA,b-wideB,b+wideB}; if (dot(cross(q[1]-q[0],q[2]-q[0]),Z)<0) { std::swap(q[0],q[1]); std::swap(q[2],q[3]); } m.quad(q[0]+up,q[1]+up,q[2]+up,q[3]+up,k,s); m.quad(q[3]-up,q[2]-up,q[1]-up,q[0]-up,k,s); for (int i=0;i<4;++i) { const V u=q[i], v=q[(i+1)%4]; m.quad(u-up,v-up,v+up,u+up,k,s); } };
    const double top=lift+H*.80, deck=top+H*.16; const V back=X*(r.hold==Hold::Wing ? -L*.04 : 0.);
    if (r.blades>0 && r.bladeM>0) { const int across=std::max(r.across,2), rows=std::max(r.blades/across,1); const double b=r.bladeM, far=b*1.1; for (int i=0;i<rows;++i) { const double x=(rows*.5-.5-i)*far;
            // An arm a line of blades, from the hull if it is there, or from the beams that run along.
            plate(p+back+X*x+Y*r.armM+Z*top,p+back+X*x-Y*r.armM+Z*top,X*(.035*b+.03),X*(.035*b+.03),.05+.012*r.armM,c.bones);
            for (int g=0;g<across;++g) { const double y=g<across/2 ? -(r.armM-far*g) : r.armM-far*(across-1-g); const V hub=p+back+X*x+Y*y+Z*deck;
                m.turned(hub-Z*(deck-top+.02),Z,{{.045*b,0},{.045*b,(deck-top)*.9},{.02*b,deck-top+.05}},4,c.bones,s);
                const double turn=going && r.hold==Hold::Wing ? 0 : 1.1*(i*2+g)+.4; const int n=going && r.hold==Hold::Wing ? 1 : 2; for (int q=0;q<n;++q) { const double a=turn+q*planet::kPi/2; const V d=X*std::cos(a)+Y*std::sin(a), w=X*-std::sin(a)+Y*std::cos(a); plate(hub+d*(b/2),hub-d*(b/2),w*(b*.030),w*(b*.030),.02,c.bones); }
                if (r.ring) { const int k=20; for (int q=0;q<k;++q) { const double a=2*planet::kPi*q/k, z=2*planet::kPi*(q+1)/k, R=b*.53; const V u=X*std::cos(a)+Y*std::sin(a), v=X*std::cos(z)+Y*std::sin(z), dz=Z*(b*.09); m.quad(hub+u*R-dz,hub+v*R-dz,hub+v*R+dz,hub+u*R+dz,c.hull,s); m.quad(hub+v*(R*.95)-dz,hub+u*(R*.95)-dz,hub+u*(R*.95)+dz,hub+v*(R*.95)+dz,c.hull,s); } } } }
        const double run=(rows-1)*far/2; if (run>0) for (int g:{-1,1}) plate(p+back+X*run+Y*(g*(r.armM-far*(across/2-1)))+Z*(top-.03),p+back-X*run+Y*(g*(r.armM-far*(across/2-1)))+Z*(top-.03),Y*(.03*b),Y*(.03*b),.09,c.bones);
        plate(p+back+X*(L*.2)+Y*(W*.5)+Z*(top-.02),p+back+X*(L*.2)-Y*(W*.5)+Z*(top-.02),X*.12,X*.12,.08,c.bones); }
    if (r.spanM>0) { const double z=lift+H*.93, half=r.spanM/2; for (int g:{-1,1}) plate(p+X*(-L*.05)+Z*z,p+X*(-L*.05-r.chordM*.18)+Y*(g*half)+Z*(z+half*.05),X*(r.chordM*.62),X*(r.chordM*.38),r.chordM*.12,c.hull);
        const double run=std::max(L*.5,1.2)+r.chordM*2, fin=std::sqrt(r.spanM*r.chordM*.09); for (int g:{-1,1}) { const V o=p-X*run+Y*(g*W*.5)+Z*(lift+H*.75); plate(p-X*(L*.2)+Y*(g*W*.35)+Z*(lift+H*.75),o,Y*.04,Y*.03,.06,c.bones); const V u=unit(Z*.8+Y*(g*.6)); const V a=o-X*(fin*.4), b=o+X*(fin*.5), d=b+u*(fin*1.7)-X*(fin*.5), q=a+u*(fin*1.7); m.quad(a,b,d,q,c.hull,s); m.quad(b,a,q,d,c.hull,s); } }
    if (r.hold==Hold::Wheel) { const double R=r.wheelM/2; for (int i:{-1,1}) for (int g:{-1,1}) m.turned(p+X*(i*L*.32)+Y*(g*(W/2-.06)-(g>0 ? .10 : 0))+Z*R,Y,{{0,0},{R*.8,0},{R,.02},{R,.08},{R*.8,.10},{0,.10}},14,c.bones,s); }
    else if (lift>.2) for (int g:{-1,1}) plate(p+X*(L*.42)+Y*(g*W*.55)+Z*.04,p-X*(L*.42)+Y*(g*W*.55)+Z*.04,Y*.035,Y*.035,.05,c.bones);
    if (r.hold==Hold::Float && r.gasM3>0) { const double R=std::cbrt(r.gasM3*3/(4*planet::kPi*3)); std::vector<std::array<double,2>> body; const int n=12; for (int i=0;i<=n;++i) { const double t=double(i)/n; body.push_back({std::max(R*std::sqrt(std::max(1-std::pow(2*t-1,2),0.))*(1.08-.16*t),.01),6*R*(1-t)}); } std::reverse(body.begin(),body.end()); m.turned(p+Z*(lift+H+R*.98)-X*(3*R),X,body,18,c.hull,s); }
}
} // namespace genesis::world::hamlet

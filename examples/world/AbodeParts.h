#pragma once
// A house out of its parts (src/Building.h), whoever thought of them: walls of any outline and profile with openings cut in them, posts, floors, roofs with their eaves, ways
// and ramps. How a part is joined gives its grain and the shape of its edges. Rooting, light and the openings are those of AbodeHomes.h.
#include "AbodeHomes.h"
#include "../../src/Building.h"

namespace genesis::world::abode {

namespace detail {
/// Metres from the middle to the outline that way.
inline double outline(const building::Part& p, double a) {
    const double e=2+10*std::pow(std::clamp(p.square,0.,1.),2), c=std::fabs(std::cos(a))/std::max(p.long_,.05), s=std::fabs(std::sin(a))/std::max(p.wide,.05); double r=1/std::pow(std::pow(c,e)+std::pow(s,e),1/e);
    if (const auto n=p.lobes.size(); n>1) { const double q=(a/(2*kPi)-std::floor(a/(2*kPi)))*double(n), k=q-std::floor(q), w=k*k*(3-2*k); const auto i=std::size_t(q)%n; r*=1+p.lobes[i]*(1-w)+p.lobes[(i+1)%n]*w; } return r;
}
/// Height and share at t along the profile: through its points, without waves between them. Sharp where the parts are laid or fixed, soft where they are moulded or grown.
inline std::array<double,2> profile(const building::Part& p, double t) {
    static const std::vector<std::array<double,2>> plain{{0,1},{2.4,1}}; const auto& q=p.profile.size()>1 ? p.profile : plain; const double f=std::clamp(t,0.,1.)*double(q.size()-1); const auto i=std::min(std::size_t(f),q.size()-2); const double k=f-double(i); if (p.how==building::How::Laid || p.how==building::How::Fixed) return {q[i][0]+(q[i+1][0]-q[i][0])*k,q[i][1]+(q[i+1][1]-q[i][1])*k};
    std::array<double,2> o{}; for (std::size_t c=0;c<2;++c) { const auto slope=[&](std::size_t j) { if (j==0) return q[1][c]-q[0][c]; if (j+1==q.size()) return q[j][c]-q[j-1][c]; const double a=q[j][c]-q[j-1][c], b=q[j+1][c]-q[j][c]; return a*b<=0 ? 0. : 2*a*b/(a+b); }; const double m0=slope(i), m1=slope(i+1), k2=k*k, k3=k2*k; o[c]=q[i][c]*(2*k3-3*k2+1)+m0*(k3-2*k2+k)+q[i+1][c]*(3*k2-2*k3)+m1*(k3-k2); } return o;
}
inline Stuff grain(building::How h) { switch (h) { case building::How::Moulded: return kClay; case building::How::Laid: return kHewn; case building::How::Woven: return kWeave; case building::How::Grown: return kRind; case building::How::Tied: return kTimber; default: return kShell; } }
}
/// dress(part): colour and grain of a part whose fabric is known; false: the people's own.
inline Form assemble(const building::Building& of, const Land& l, const Style& s, const std::function<bool(const building::Part&,Colour&,Stuff&)>& dress={}) {
    using building::Kind; Form f; const Hues h=hues(l,s); const double u=s.unit;
    for (int far=0;far<2;++far) {
        const Build b{far ? f.far : f.near,!far,u,of.size*.5,s,h,of.seed,l.leaf}; Mesh& m=b.m; m.lit(1,0,.3,.6); std::vector<std::function<V(double,double)>> skins(of.parts.size());
        for (std::size_t i=0;i<of.parts.size();++i) { const auto& p=of.parts[i]; const Rgb own=p.how==building::How::Grown ? h.rind : p.how==building::How::Moulded ? h.wall : p.how==building::How::Laid ? mix(h.wall,l.rock,.5) : p.how==building::How::Woven ? mix(h.rind,h.wall,.5) : p.how==building::How::Tied ? h.rind : h.shell; Colour k=tone(times(own,(.92+.16*b.q(unsigned(i)))*(1-.25*p.wear)),.15); Stuff g=detail::grain(p.how); if (dress) dress(p,k,g);
            const V o{p.x,p.y,p.z}, e{p.x1,p.y1,p.z1}; const double c=std::cos(p.turn), n=std::sin(p.turn); const bool low=p.of<0 && p.z<.3*u; const double high=p.profile.size()>1 ? std::max(p.profile.back()[0],.01) : 2.4; const auto at=[=](double x, double y, double z) { const double w=std::clamp(z/high,0.,1.); return o+V{x*c-y*n+p.leanX*w*w,x*n+y*c+p.leanY*w*w,z}; };
            // What an outline looks like with corners in it: more points where it turns.
            const auto P=[=](double a, double t) { const auto q=detail::profile(p,t); const double r=detail::outline(p,a)*std::max(q[1],0.)+.004; return at(r*std::cos(a),r*std::sin(a),low && t<=0 ? -1. : q[0]); };
            const double round=kPi*(p.long_+p.wide), run=std::max(high,.5*u); const int na=b.n(std::clamp(int(round/(.38*u)),24,p.square>.4 ? 72 : 48),p.square>.4 ? 16 : 10), nt=b.n(std::clamp(int(p.profile.size())*3,8,22),std::clamp(int(p.profile.size()),3,7)); m.lit(1,0,.3+.4*p.wear,.6);
            switch (p.kind) {
                case Kind::Shell: { skins[i]=P; skin(m,na,nt,P,round/1.4,run/1.4,k,g); if (p.profile.size()>1 && p.profile.back()[1]<.06) break;      // open: its rim is as thick as the wall, and one looks into it
                    const double w=std::clamp(p.thick/std::max(std::min(p.long_,p.wide)*std::max(p.profile.empty() ? 1. : p.profile.back()[1],.1),.01),.02,.8); skin(m,na,b.n(8,3),[=](double a, double t) { const V x=P(a,1), y=P(a,.72), mid=at(0,0,high), foot=at(0,0,high*.72); if (t<.35) { const double q=t/.35; return x+(mid-x)*(w*q)+V{0,0,p.thick*.35*std::sin(kPi*q)}; } const double q=(t-.35)/.65; const V in=x+(mid-x)*w, lo=y+(foot-y)*w; return in+(lo-in)*q; },round/1.4,.6,k*.9,g); break; }
                case Kind::Cover: { skins[i]=P; skin(m,na,nt,P,round/1.4,std::hypot(run,std::min(p.long_,p.wide))/1.4,k,g); skin(m,na,b.n(6,2),[=](double a, double t) { const V x=P(a,0); if (t<.3) return x-V{0,0,p.thick*(t/.3)}; return P(a,(t-.3)*.8)*1.-V{0,0,p.thick}; },round/1.4,1,k*.8,g); break; }
                case Kind::Slab: { const double th=std::max(p.thick,.04); skin(m,na,b.n(10,4),[=](double a, double t) { const double r=detail::outline(p,a), q=t*3; if (q<1) return at(r*q+.003,0,0)*0.+at(r*q*std::cos(a),r*q*std::sin(a),low ? -.6 : -th); if (q<2) { const double g2=kPi*(q-1.5); const double w=r+th*.35*std::cos(g2); return at(w*std::cos(a),w*std::sin(a),-th*.5+th*.5*std::sin(g2)); } const double w=r*(3-q)+.003; return at(w*std::cos(a),w*std::sin(a),0.); },round/1.4,2*std::min(p.long_,p.wide)/1.4,k,g); break; }
                case Kind::Post: { const double r0=p.profile.empty() ? .12*u : p.profile.front()[1], r1=p.profile.empty() ? .10*u : p.profile.back()[1]; V a=o; if (low) { const V d=unit(e-o); a=o-d*(1.0/std::max(d.z,.35)); } strand(m,a,e,-p.sag,r0,r1,k,g,b.n(std::fabs(p.sag)>.02 ? 8 : 4,2),b.n(9,4)); break; }
                case Kind::Span: { const V d=e-o; const double L=std::max(std::sqrt(dot(d,d)),.1); const V X=d*(1/L), Y=unit(cross(V{0,0,1},X)); const auto C=[=](double t) { return o+d*t-V{0,0,p.sag*4*t*(1-t)+(p.z1<.2*u ? 1.0*std::pow(t,6) : 0)}; }; const double hw=std::max(p.wide,.3*u), th=std::max(p.thick,.05)*.5; skin(m,b.n(12,6),b.n(std::clamp(int(L/(.5*u)),4,40),4),[=](double a, double t) { const double c1=std::cos(a), s1=std::sin(a); return C(t)+Y*(hw*std::copysign(std::pow(std::fabs(c1),.35),c1))+V{0,0,th*(std::copysign(std::pow(std::fabs(s1),.6),s1)-1)}; },2*hw,L,k,g);
                    if (p.how==building::How::Tied || p.how==building::How::Woven) for (int side:{-1,1}) { const V up=Y*(side*hw*.95)+V{0,0,1.0*u}; strand(m,o+up,e+up,-p.sag*.9,.04*u,.04*u,k*.8,kRope,b.n(12,4),b.n(6,3)); if (b.fine) for (int j=1;j<int(L/u);++j) { const double t=j*u/L; const V q=C(t)+Y*(side*hw*.95); strand(m,q,q+V{0,0,1.0*u},0,.025*u,.025*u,k*.8,kRope,1,4); } } break; }
                case Kind::Hole: break; }
        }
        for (std::size_t i=0;i<of.parts.size();++i) { const auto& p=of.parts[i]; if (p.kind!=Kind::Hole || p.of<0 || std::size_t(p.of)>=skins.size() || !skins[std::size_t(p.of)]) continue; const auto& in=of.parts[std::size_t(p.of)]; const auto& P=skins[std::size_t(p.of)]; const double t=level(P,p.angle-in.turn,in.z+p.up); const Rgb lip=p.use==building::Use::Way ? h.glaze : h.second; const Stuff g=in.how==building::How::Moulded ? kGlaze : detail::grain(in.how);
            const auto [q,n]=gate(b,P,p.angle-in.turn,t,p.radius,lip,g,p.use==building::Use::Smoke ? 0 : .1+.8*b.q(unsigned(300+i))); if (p.use==building::Use::Way && in.of<0 && in.z+p.up-p.radius<1.2*u) tongue(b,q-V{0,0,p.radius*.98}-n*(.1*u),n,p.radius*1.5,h.wall,detail::grain(in.how)); if (p.use==building::Use::Smoke && !far) f.smoke.push_back(q+n*(.2*u)); }
        openings(f,b,far);
    }
    f.near.settle(); f.high=std::max(f.near.high.z,1.); if (f.smoke.empty()) f.smoke={{0,0,f.high}}; f.walls={{{0,0,f.high*.3},{of.size*.40,0,f.high*.3}}}; f.until=150; double soft_=0; for (const auto& p:of.parts) soft_+=p.how==building::How::Moulded || p.how==building::How::Grown || p.how==building::How::Woven; settleDown(f,u,.25+.75*soft_/std::max<double>(double(of.parts.size()),1),of.seed); sky(f,u); return f;
}

} // namespace genesis::world::abode

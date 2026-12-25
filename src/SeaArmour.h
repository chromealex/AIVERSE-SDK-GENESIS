#pragma once
// Bodies of the sea that nobody likes to bite: a shell with flippers, a ball of spines on the rocks, a round fish in spines. SeaCreature.h calls
// armoured() for its forms turtle, urchin and puffer; Waters.h asks armed() which of them live in a planet's seas.
// Axes as there: x forward, y up. fork: of a turtle, how strongly its shell is keeled; dorsal: how long the spines are; arms: how many plates or spines.
namespace aiverse::genesis::waters::detail {
/// Half height and half width of the shell at a share of its length, 0 before, 1 behind: broad shoulders, a pointed end.
inline double oval(double t) { return std::pow(std::max(0.,std::sin(std::pow(t,.82)*kPi)),.52)*mix(1,.80,step(.45,1,t)); }
/// The plates of a shell, by place on the picture: v 0 is the middle of the back, .5 the rim. 0 in a seam, 1 in the middle of a plate.
inline double scute(double t, double v, int n, int& id) {
    const int row=v<.15 ? 0 : v<.40 ? 1 : 2, m=row==2 ? n*4 : row ? n-1 : n; const double a=std::clamp(row==1 ? (t-.05)/.9 : t,0.,.9999)*m, f=a-std::floor(a), lo=row==0 ? -.15 : row==1 ? .15 : .40, hi=row==0 ? .15 : row==1 ? .40 : .50, g=(v-lo)/(hi-lo);
    id=int(a)+row*40; return std::min({1.,2*f*(row==2 ? 1 : 1.6),2*(1-f)*(row==2 ? 1 : 1.6),4*g,4*(1-g)}); }
inline void spine(Mesh& m, V from, V way, double long_, double thick, int part, double bend, double shade) { way=creature::unit(way); m.limb([&](double a) { return from+way*(long_*a); },[&](double a) { return thick*(1-.93*a); },part,bend,3,4,shade); }

inline bool armoured(Mesh& m, const Body& B) {
    const Shape& s=B.s; const double L=s.length; Dice d{s.seed^0xa53u};
    if (s.form==Form::turtle) {
        const double W=L*s.wide*.5, H=L*s.deep, x0=L*.27, S=L*.74; const int n=std::max(4,s.arms);
        m.sheet(m.many(44,10),m.many(36,12),true,[&](double a, double b) { const double q=b*2*kPi, k=oval(a), c=std::cos(q), z=std::sin(q), v=b<.5 ? b*2 : 2-b*2; int id=0; const double plate=v<.5 ? scute(a,v,n,id) : 0, rim=std::exp(-std::pow((v-.5)/.055,2)), keel=v<.5 ? s.fork*(std::exp(-std::pow(v/.035,2))+.7*std::exp(-std::pow((v-.24)/.03,2)))*(.7+.3*std::sin(a*n*2*kPi)) : 0;
            return Point{{x0-S*a,(c>0 ? H*.62*std::pow(c,.80) : -H*.30*std::pow(-c,.55))*std::pow(k,.9)+H*(.045*plate+.12*keel)*k-H*.10*step(.5,1,a),W*k*(z<0 ? -1 : 1)*std::pow(std::fabs(z),.72)*(1+.07*rim)},{},0,0,a,v*kBody}; });
        const double r=std::min(L*.062,H*.42); const V neck{x0-S*.10,H*.02,0}, nose{L*.5,H*.10,0}; m.limb([&](double a) { return mix(neck,nose,a)+V{0,H*.10*std::sin(a*kPi),0}; },[&](double a) { return r*(a<.50 ? .80 : .80+.34*std::sin(std::min(1.,(a-.50)/.36)*kPi*.5))*(a>.86 ? std::sqrt(std::max(0.,1-std::pow((a-.86)/.142,2))) : 1); },0,0,18,12);
        for (int side:{1,-1}) { const double e=std::max(r*.20,.0015); m.ball({L*.452,H*.10+r*.40,side*r*.80},e,3,kEyeU,kEyeV,.085);
            paddle(m,{x0-S*.13,-H*.04,side*W*.62},L*.44,L*.15,.55,.22,side,1); paddle(m,{x0-S*.86,-H*.06,side*W*.36},L*.19,L*.12,.70,.30,side,1); }
        m.limb([&](double a) { return V{x0-S*(.97+.09*a),-H*.10,0}; },[&](double a) { return r*.35*(1-.85*a); },0,0,4,6); return true; }
    if (s.form==Form::urchin) {      // a ball of plates among its spines, long ones and short ones
        const double R=L*.5/(1+s.dorsal), y=R*.72; m.sheet(m.many(16,6),m.many(24,8),true,[&](double a, double b) { const double t=a*kPi, q=b*2*kPi, w=R*(1+.05*std::cos(q*5)*std::sin(t)); return Point{{w*std::sin(t)*std::cos(q),y+R*.78*std::cos(t),w*std::sin(t)*std::sin(q)},{},0,0,a,(b<.5 ? b*2 : 2-b*2)*kBody}; });
        const int many=m.many(std::clamp(s.arms*8,60,150),26); for (int i=0;i<many;++i) { const double c=1-1.72*(i+.5)/many, r=std::sqrt(std::max(0.,1-c*c)), q=i*2.39996323+d.in(-.12,.12); const V out{r*std::cos(q),c,r*std::sin(q)}; const double l=R*s.dorsal*(i%3 ? d.in(.35,.6) : d.in(.8,1.05)); if (y+R*.78*c+out.y*l<R*.02) continue; spine(m,V{out.x*R*.94,y+R*.74*c,out.z*R*.94},out+V{0,.12,0},l,R*s.wide*.10*(m.fine<1 ? 1.5 : 1),2,.10,i%2 ? .15 : .7); }
        return true; }
    if (s.form==Form::puffer) {
        const double y0=B.high(1), x0=B.x(1)+L*.02, h=L*.10; m.sheet(m.many(34,8),m.many(24,8),true,[&](double a, double b) { return Point{B.skin(std::pow(a,1.1),b*2*kPi),{},0,0,std::pow(a,1.1),(b<.5 ? b*2 : 2-b*2)*kBody}; });
        fin(m,10,6,6,0,[&](double a, double b) { const double q=a*2-1; return V{x0-L*.13*b*(1-.25*q*q),q*mix(y0,h,b),0}; }); fin(m,8,5,6,0,[&](double a, double b) { const double t=mix(.70,.82,a); return V{B.x(t+.06*b),B.high(t)*.95+L*.09*b*std::sin(std::pow(a,.7)*kPi),0}; });
        for (int side:{1,-1}) { const V p=B.skin(.36,.52*kPi); paddle(m,{p.x,p.y,side*std::fabs(p.z)*.93},L*.13,L*.13,.35,.05,side,1); const V e=B.skin(.15,.36*kPi); const double r=std::max(s.eye*L*s.deep,.0015); m.ball({e.x,e.y,side*(std::fabs(e.z)-r*.35)},r,3,kEyeU,kEyeV,.085); }
        const int many=m.many(std::clamp(s.arms*8,60,150),28); for (int i=0;i<many;++i) { const double t=mix(.17,.80,(i+.5)/many), q=i*2.39996323; const V p=B.skin(t,q), out{(.42-t)*.9,std::cos(q)/std::max(.2,s.deep),std::sin(q)/std::max(.2,s.wide)}; spine(m,{p.x,p.y*.98,p.z*.98},creature::unit(out)+V{-.35,0,0},L*.10*s.dorsal*d.in(.75,1.15),L*.0065*(m.fine<1 ? 1.5 : 1),0,0,i%2 ? .15 : .6); }
        return true; }
    return false; }
/// What the picture of a shell has beside its coat: seams, a ring for every season, a pale rim.
inline void shelled(const Shape& s, double t, double v, double fine, V& c, double& high) {
    if (v>=.5) return; int id=0; const double p=scute(t,v,std::max(4,s.arms),id), seam=step(.16,.04,p), ring=.5+.5*std::sin((1-p)*16+fine*2), own=grain(id,7,std::uint32_t(s.seed)); c=mix(c,s.accent*.55,.12+.38*own*step(.3,1,p)); c=c*(1-.22*ring*(1-p))*(1-.72*seam); high+=.22*step(0,.4,p)-.35*seam+.10*ring*(1-p); }
} // namespace aiverse::genesis::waters::detail

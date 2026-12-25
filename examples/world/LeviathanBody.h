#pragma once
// The bodies of the giants of the deep (planet/Leviathan.h), straightened out: metres to the right, up and back from the nose. LeviathanLayer.h bends them
// along their way. Drawn by formulas alone, no model is loaded.
#include "../planet/Leviathan.h"

namespace genesis::world {

/// own: which part, then its own numbers: Skin angle from the back, openness, -; Fin along, out from the root, number; Thread along, number, how freely it swings;
/// Eye place on its disc; Fish number, along its body, out; Dome angle, from the top to the rim, -; Heart angle, along, number.
struct LeviathanPoint { float at[3], normal[3], own[4]; };

struct LeviathanBody {
    using Kind=planet::Leviathan::Kind;
    enum Part { Skin, Fin, Thread, Eye, Fish, Dome, Heart };
    std::vector<LeviathanPoint> points; std::vector<std::uint32_t> solid, clear;       // clear: what one sees through, drawn after the solid

    static LeviathanBody make(const Kind& k, bool lean) {
        LeviathanBody b; b.k=k; b.lean=lean; b.L=k.length;
        if (k.plan==planet::Leviathan::Grazer) b.grazer(); else if (k.plan==planet::Leviathan::Ribbon) b.ribbon(); else b.bell();
        b.escort(); return b;
    }
    /// Half width, up and down of the trunk at a share of the length.
    struct Cut { double wide, up, down; };
    static Cut cut(const Kind& k, double t) {
        const double L=k.length*k.stout;
        if (k.plan==planet::Leviathan::Ribbon) {
            static constexpr double z[]{0,.012,.035,.075,.11,.16,.35,.65,.9,1}, w[]{.004,.013,.021,.0225,.0165,.0175,.0190,.0145,.006,.0012}, u[]{.003,.011,.020,.0245,.0200,.0235,.0275,.0205,.0085,.0015}, d[]{.004,.012,.017,.0190,.0165,.0230,.0275,.0205,.0085,.0015};
            return {L*curve(z,w,10,t),L*curve(z,u,10,t),L*curve(z,d,10,t)};
        }
        static constexpr double z[]{0,.012,.04,.10,.19,.30,.45,.62,.78,.90,1}, w[]{.030,.056,.075,.090,.099,.096,.082,.054,.028,.013,.007}, u[]{.007,.017,.030,.048,.062,.066,.058,.041,.024,.013,.006}, d[]{.012,.028,.048,.072,.082,.074,.056,.035,.020,.011,.006};
        return {L*curve(z,w,11,t),L*curve(z,u,11,t),L*curve(z,d,11,t)};
    }

private:
    Kind k; bool lean=false; double L=100; static constexpr double kPi=3.14159265358979323846;
    using V=std::array<double,3>;
    static V cross(const V& a, const V& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }
    static V minus(const V& a, const V& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    static double luck(std::uint32_t a, std::uint32_t b) { return planet::Leviathan::part(a+17,b+3); }
    /// Monotone cubic through the table: no waves between its points.
    static double curve(const double* x, const double* y, int n, double t) {
        t=std::clamp(t,0.,1.); int i=0; while (i<n-2 && t>x[i+1]) ++i;
        const auto slope=[&](int j) { return (y[j+1]-y[j])/(x[j+1]-x[j]); }; const auto tangent=[&](int j) { if (j<=0) return slope(0); if (j>=n-1) return slope(n-2); const double a=slope(j-1), b=slope(j); return a*b<=0 ? 0. : 2*a*b/(a+b); };
        const double h=x[i+1]-x[i], u=(t-x[i])/h, a=tangent(i)*h, b=tangent(i+1)*h; return y[i]*(1+2*u)*(1-u)*(1-u)+a*u*(1-u)*(1-u)+y[i+1]*u*u*(3-2*u)-b*u*u*(1-u);
    }
    /// A sheet of points, n by m, with normals from its neighbours. round: the last column meets the first.
    template<class At, class Own> void sheet(int n, int m, bool round, std::vector<std::uint32_t>& to, const At& at, const Own& own, double flip=1) {
        const auto base=std::uint32_t(points.size()); std::vector<V> p(std::size_t((n+1)*(m+1))); const auto q=[&](int i, int j) -> const V& { return p[std::size_t(i*(m+1)+j)]; };
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) p[std::size_t(i*(m+1)+j)]=at(double(i)/n,double(j)/m);
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) {
            const int a=std::max(i-1,0), b=std::min(i+1,n), c=round ? (j+m-1)%m : std::max(j-1,0), d=round ? (j+1)%m : std::min(j+1,m);
            V g=cross(minus(q(b,j),q(a,j)),minus(q(i,d),q(i,c))); double l=std::hypot(g[0],g[1],g[2]); if (l<1e-12) { g={0,0,-1}; l=1; }
            LeviathanPoint o{}; const auto w=own(double(i)/n,double(j)/m); for (std::size_t e=0;e<3;++e) { o.at[e]=float(q(i,j)[e]); o.normal[e]=float(g[e]/l*flip); } for (std::size_t e=0;e<4;++e) o.own[e]=float(w[e]); points.push_back(o);
        }
        for (int i=0;i<n;++i) for (int j=0;j<m;++j) { const std::uint32_t a=base+std::uint32_t(i*(m+1)+j), s=std::uint32_t(m)+1; for (std::uint32_t e:{a,a+1,a+s+1,a,a+s+1,a+s}) to.push_back(e); }
    }
    using W=std::array<double,4>;
    /// A place on the skin and the way out of it there. a: angle from the back to the right.
    V hull(double t, double a) const {
        const Cut c=cut(k,t); const double s=std::sin(a), o=std::cos(a), e=.86; const double x=std::copysign(std::pow(std::fabs(s),e),s), y=std::copysign(std::pow(std::fabs(o),e),o);
        double wide=c.wide, down=c.down;
        if (k.plan==planet::Leviathan::Grazer) {      // the corner of the mouth runs back along the head, the lower jaw hangs under it
            const double mouth=std::exp(-std::pow((o+.18)/.10,2))*(1-planet::Leviathan::ease((t-.07)/.09)); wide*=1-.13*mouth; down*=1+.10*std::exp(-std::pow((t-.13)/.07,2));
            // Three keels run over the head and die out on the back; knobs of old bone stand on them and along the lip.
            const double head=1-planet::Leviathan::ease((t-.10)/.26), keel=std::pow(std::max(std::cos(a*3),0.),4)*(o>.2 ? 1 : 0), knob=.5+.5*std::sin(t*330+std::cos(a*3)*2); const double rise=1+head*keel*(.10+.05*knob)+.030*head*std::exp(-std::pow((o+.05)/.09,2))*knob;
            return {wide*x*rise,(y>0 ? c.up : down)*y*rise,t*L};
        }
        // The hunter: a brow over the eye, cheeks behind the jaw, and low ridges along the body.
        const double brow=std::exp(-std::pow((t-.040)/.016,2))*std::exp(-std::pow((std::fabs(std::remainder(a,2*kPi))-.85)/.28,2)), jaw=std::exp(-std::pow((t-.062)/.018,2))*std::exp(-std::pow((o+.35)/.25,2)), rib=.018*std::pow(std::fabs(std::sin(a*4)),3); wide*=1+.26*brow+.16*jaw+rib; if (y>0) return {wide*x,c.up*y*(1+.30*brow+rib),t*L};
        return {wide*x,(y>0 ? c.up : down)*y,t*L};
    }
    void trunk(int n, int m) {
        // Rows are closer at the nose, where the form turns fast; the nose itself is closed by a row in one point.
        sheet(n,m,true,solid,[&](double u, double v) { if (u<=0) { V p=hull(0,0); return V{0,(p[1])*.1,-.004*L}; } const double t=std::pow((u-1./n)/(1-1./n),1.7); return hull(t,v*2*kPi); },
            [&](double u, double v) { const double o=std::cos(v*2*kPi); return W{Skin,v*2*kPi,.72+.28*o,u}; });
    }
    /// A flipper: root on the hull at t and angle a, `span` long, `chord` wide at the root, swept back, hanging down by `droop`; side -1 left, 1 right.
    void flipper(double t, double a, double side, double span, double chord, double sweep, double droop, double number, double tilt=0) {
        const V r=hull(t,a*side); const int n=lean ? 8 : 18, m=lean ? 6 : 12;
        for (double face:{1.,-1.}) sheet(n,m,false,solid,[&](double u, double v) {
            const double w=chord*(1-u)*(.62+.5*u)+chord*.10*std::sqrt(std::max(1-u,0.))*1.2, thick=chord*.075*(1-u*.8)*std::sqrt(std::max(4*v*(1-v),0.))*(1.25-v*.6), wave=chord*.02*std::sin(u*22+number*3)*v*v;
            return V{side*(std::fabs(r[0])*.80+span*(u-.06*u*u)),r[1]-span*droop*(.35*u+.65*u*u)+face*thick+wave-(v-.35)*w*tilt,r[2]+sweep*span*std::pow(u,1.5)+(v-.35)*w}; },
            [&](double u, double v) { return W{Fin,u,v,number}; },-face*side);
    }
    /// A sheet along the back or the belly between two shares of the length.
    void crest(double from, double to, bool above, double high, double lean_, int waves, double number) {
        const int n=(lean ? 60 : 200), m=lean ? 3 : 6; sheet(n,m,false,solid,[&](double u, double v) {
            const double t=from+(to-from)*u, s=std::pow(std::sin(kPi*std::clamp(u,0.,1.)),.55), edge=waves ? 1-.22*std::pow(std::fabs(std::sin(u*waves*kPi)),6.) : 1; const Cut c=cut(k,t); const double h=high*s*edge*v;
            return V{0,above ? c.up*.93+h : -c.down*.93-h,t*L+h*lean_}; },[&](double u, double v) { return W{Fin,u,v,number}; });
    }
    /// A tapering thread that hangs from a place: `long_` metres back along the body.
    void thread(V from, V out, double long_, double thick, double number, double loose, std::vector<std::uint32_t>& to, int n=0) {
        if (!n) n=lean ? 14 : 34; const int m=lean ? 3 : 5; sheet(n,m,true,to,[&](double u, double v) {
            const double a=v*2*kPi, w=thick*(1-.82*u)*(1+(u>.955 ? 1.6 : 0.)), e=1-std::exp(-u*5); return V{from[0]+out[0]*e+w*std::cos(a),from[1]+out[1]*e+w*std::sin(a),from[2]+long_*u+out[2]*e}; },
            [&](double u, double) { return W{Thread,u,number,loose}; });
    }
    void eye(double t, double a, double r) {
        for (double side:{-1.,1.}) { const V p=hull(t,a*side), q=hull(t,a*side*.98); const double off=std::hypot(p[0],p[1])>0 ? 1 : 1; (void)q; const int n=lean ? 5 : 9, m=lean ? 10 : 20;
            sheet(n,m,true,solid,[&](double u, double v) { const double b=v*2*kPi, e=u*kPi*.5; return V{p[0]*off-side*r*.45+side*r*std::cos(e),p[1]+r*std::sin(e)*std::sin(b),p[2]+r*std::sin(e)*std::cos(b)}; },
                [&](double u, double v) { const double e=std::sin(u*kPi*.5), b=v*2*kPi; return W{Eye,e*std::cos(b),e*std::sin(b),0}; },-side); }
    }
    void grazer() {
        trunk(lean ? 70 : 190,lean ? 28 : 64); const double f=k.fins;
        for (double s:{-1.,1.}) {
            flipper(.225,1.95,s,L*.235*f,L*.135,.55,.42,1,.30); flipper(.40,2.00,s,L*.135*f,L*.090,.65,.40,2,.28); flipper(.55,2.02,s,L*.090*f,L*.065,.70,.36,3,.25);
            flipper(.940,1.57,s,L*.155*f,L*.105,.75,-.10,4);                        // the flukes
        }
        crest(.33,.93,true,L*.020,.9,7,5);
        const int n=lean ? 5 : 9;                                                   // feelers under the chin
        for (int i=0;i<n;++i) { const double a=kPi+(i-(n-1)*.5)*1.9/n; const V p=hull(.035+.012*std::fabs(i-(n-1)*.5)/n,a); thread(p,{p[0]*.35,-L*.012,0},L*(.10+.055*luck(1,std::uint32_t(i))),L*.0014,luck(2,std::uint32_t(i)),.6,solid); }
        eye(.115,1.28,L*.0062);
    }
    void ribbon() {
        trunk(lean ? 110 : 320,lean ? 18 : 40);
        crest(.085,.995,true,L*.030*k.fins,.55,0,6); crest(.30,.995,false,L*.017*k.fins,.55,0,7);
        const int n=lean ? 5 : 11;                                                  // the crown of its head
        for (int i=0;i<n;++i) { const double t=.062+.030*i/n; const V p=hull(t,0); thread(p,{(luck(3,std::uint32_t(i))-.5)*L*.03,L*(.050-.030*i/n),0},L*(.20-.10*i/n),L*.0011,luck(4,std::uint32_t(i)),1,solid); }
        for (double s:{-1.,1.}) { flipper(.128,1.75,s,L*.070*k.fins,L*.040,.9,.45,8,.4);
            const int teeth=lean ? 7 : 15; for (int i=0;i<teeth;++i) for (double jaw:{-1.,1.}) { const double t=.004+.036*i/teeth+(jaw>0 ? .0012 : 0), l=L*(.0045+.0055*luck(11,std::uint32_t(i)*2+(jaw>0))), a=1.80+.03*jaw; const V q=hull(t,a*s); thread({q[0]*.97,q[1],q[2]},{s*L*.0004,-jaw*l*.6,l*.15},l*.25,L*.00055,0,0,solid,5); } const V p=hull(.17,2.6*s); thread(p,{s*L*.022,-L*.030,0},L*.34,L*.0013,.5+.4*s,1.1,solid,lean ? 24 : 70); }
        eye(.046,1.15,L*.0056);
    }
    void bell() {
        const double R=L*.17*k.stout, H=L*.155; const int m=lean ? 48 : 128, n=lean ? 16 : 36;
        const auto rim=[&](double v) { return 1+.030*std::cos(v*2*kPi*24); };
        const auto dome=[&](double u, double v, double in) { const double a=v*2*kPi, e=std::pow(u,.92)*kPi*.56, r=R*in*std::sin(e)*(1+(rim(v)-1)*u*u*u), z=H*(1-std::cos(e))*.94*in+(1-in)*H*.55*(1-u*u)+R*.05*(1-in)*u; return V{r*std::sin(a),r*std::cos(a),z}; };
        // The heart of it first: a lit bud on four lobes and the frilled arms that hang from it.
        sheet(lean ? 14 : 30,lean ? 20 : 44,true,solid,[&](double u, double v) { const double a=v*2*kPi, r=R*.20*std::pow(std::sin(kPi*std::min(u*.93+.03,1.)),.7)*(1+.24*std::cos(4*a)); return V{r*std::sin(a),r*std::cos(a),H*(.42+.95*u)}; },[&](double u, double v) { return W{Heart,v*2*kPi,u,0}; });
        const int arms=lean ? 5 : 8; for (int i=0;i<arms;++i) { const double a=i*2*kPi/arms, wide=R*.11, long_=L*(.34+.22*luck(5,std::uint32_t(i)));
            sheet(lean ? 30 : 90,lean ? 4 : 8,false,clear,[&](double u, double v) { const double w=wide*(1-.8*u)*(v-.5)*2, c=std::sin(u*44+v*5+i)*wide*.30*std::fabs(v-.5)*2*(1-u*.6), r=R*(.13+.05*u), t=a+u*1.4; return V{r*std::sin(a)+w*std::cos(t)+c*std::sin(t),r*std::cos(a)-w*std::sin(t)+c*std::cos(t),H*1.25+long_*u}; },
                [&](double u, double v) { return W{Heart,v*6,1.05+u,double(i+1)}; }); }
        sheet(n,m,true,clear,[&](double u, double v) { return dome(u,v,.80); },[&](double u, double v) { return W{Dome,v*2*kPi,u,1}; });
        sheet(n,m,true,clear,[&](double u, double v) { return dome(u,v,1); },[&](double u, double v) { return W{Dome,v*2*kPi,u,0}; });
        const int all=lean ? 22 : 48; for (int i=0;i<all;++i) { const double v=(i+.5)/all, l=luck(6,std::uint32_t(i)); const V p=dome(1,v,1); thread(p,{p[0]*-.10,p[1]*-.10,0},(L-p[2])*(.42+.56*l),L*.0010,l,1.2,solid,lean ? 18 : 46); }
    }
    /// Small fish that keep to its side as they do with whales: each is two metres long at most, and by them one sees how large the giant is.
    void escort() {
        const int all=lean ? 40 : 150; for (int i=0;i<all;++i) {
            const double a=luck(7,std::uint32_t(i)), b=luck(8,std::uint32_t(i)), c=luck(9,std::uint32_t(i)), l=.55+1.1*luck(10,std::uint32_t(i)); double x, y, z;
            if (k.plan==planet::Leviathan::Bell) { const double r=L*(.03+.15*std::sqrt(a)), w=b*2*kPi; x=r*std::sin(w); y=r*std::cos(w); z=L*(.20+.35*c); }
            else { const int crowd=i%3; const double t=(crowd==0 ? .10 : crowd==1 ? .34 : .60)+.16*(a-.5)*(1+c); const V p=hull(t,(crowd==1 ? -1.9 : 1.4)+(b-.5)*1.5); const double off=2+L*.045*c; const double r=std::max(std::hypot(p[0],p[1]),.1); x=p[0]*(1+off/r); y=p[1]*(1+off/r); z=p[2]; }
            const auto base=std::uint32_t(points.size()); const double h=l*.15, w=l*.07; const double at[8][3]={{0,0,-l*.5},{0,h,-l*.12},{w,0,-l*.12},{0,-h,-l*.12},{-w,0,-l*.12},{0,0,l*.32},{0,h*1.1,l*.5},{0,-h*1.1,l*.5}};
            for (const auto& q:at) { LeviathanPoint o{}; o.at[0]=float(x+q[0]); o.at[1]=float(y+q[1]); o.at[2]=float(z+q[2]); const double r=std::max(std::hypot(q[0],q[1]),1e-6); o.normal[0]=float(q[0]/r); o.normal[1]=float(q[1]/r); o.normal[2]=q[0]==0 && q[1]==0 ? -1.f : 0.f; o.own[0]=Fish; o.own[1]=float(a); o.own[2]=float(q[2]/l+.5); o.own[3]=float(q[1]/h); points.push_back(o); }
            for (std::uint32_t e:{0,1,2,0,2,3,0,3,4,0,4,1,5,2,1,5,3,2,5,4,3,5,1,4,5,6,7}) solid.push_back(base+e);
        }
    }
};

}  // namespace genesis::world

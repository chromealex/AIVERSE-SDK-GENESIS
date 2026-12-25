#pragma once
// The bodies of the giants of the deep (planet/Leviathan.h), straightened out: metres to the right, up and back from the nose. LeviathanLayer.h bends them
// along their way. Drawn by formulas alone, no model is loaded.
#include "../planet/Leviathan.h"

namespace genesis::world {

/// own: which part, then its own numbers: Skin angle from the back, openness, along (from 2 on: the lower jaw); Fin along, out from the root, number; Thread along, number, how freely it swings (0 a tooth, -1 a tooth of the lower jaw);
/// Eye place on its disc, 1 the clear lens over it; Plate out from the root, across, number; Fish number, along its body, out; Dome angle, from the top to the rim, -; Heart angle, along, number.
struct LeviathanPoint { float at[3], normal[3], own[4]; };

struct LeviathanBody {
    using Kind=planet::Leviathan::Kind;
    enum Part { Skin, Fin, Thread, Eye, Fish, Dome, Heart, Plate };
    std::vector<LeviathanPoint> points; std::vector<std::uint32_t> solid, clear;       // clear: what one sees through, drawn after the solid

    static LeviathanBody make(const Kind& k, bool lean) {
        LeviathanBody b; b.k=k; b.lean=lean; b.L=k.length;
        if (k.plan==planet::Leviathan::Grazer) b.grazer(); else if (k.plan==planet::Leviathan::Ribbon) b.ribbon(); else b.bell();
        b.escort(); return b;
    }
    /// Half width, up and down of the trunk at a share of the length.
    struct Cut { double wide, up, down; };
    /// The lizard carries its head over the line of its back; its jaw turns about kHinge.
    static constexpr double kHinge=.183; static double lift(double t) { return .026*(1-planet::Leviathan::ease((t-.17)/.20)); }
    static Cut cut(const Kind& k, double t) {
        const double L=k.length*k.stout;
        if (k.plan==planet::Leviathan::Ribbon) {
            static constexpr double z[]{0,.012,.035,.075,.11,.16,.35,.65,.9,1}, w[]{.004,.013,.021,.0225,.0165,.0175,.0190,.0145,.006,.0012}, u[]{.003,.011,.020,.0245,.0200,.0235,.0275,.0205,.0085,.0015}, d[]{.0025,.0035,.0045,.0160,.0165,.0230,.0275,.0205,.0085,.0015};
            return {L*curve(z,w,10,t),L*curve(z,u,10,t),L*curve(z,d,10,t)};
        }
        // The old lizard: a long heavy skull, whose under side is the roof of the mouth, a neck, a barrel of a trunk, a tail.
        static constexpr double z[]{0,.015,.05,.10,.14,.175,.205,.25,.30,.38,.48,.58,.68,.80,.92,1}, w[]{.014,.024,.028,.036,.049,.054,.043,.035,.043,.074,.084,.069,.040,.019,.008,.002},
            u[]{.011,.021,.025,.032,.046,.049,.042,.036,.043,.063,.069,.057,.035,.019,.008,.002}, d[]{.003,.004,.005,.006,.007,.015,.046,.043,.049,.067,.072,.059,.035,.018,.008,.002};
        return {L*curve(z,w,16,t),L*curve(z,u,16,t),L*curve(z,d,16,t)};
    }

private:
    Kind k; bool lean=false; double L=100; static constexpr double kPi=3.14159265358979323846;
    using V=std::array<double,3>;
    static V cross(const V& a, const V& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }
    static V minus(const V& a, const V& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    static double luck(std::uint32_t a, std::uint32_t b) { return planet::Leviathan::part(a+17,b+3); }
    /// Monotone cubic through the table: no waves between its points.
    static double curve(const double* x, const double* y, int n, double t) {
        t=std::clamp(t,x[0],x[n-1]); int i=0; while (i<n-2 && t>x[i+1]) ++i;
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
        if (k.plan==planet::Leviathan::Grazer) {      // a ridge from the nostril over the eye to the back of the skull, cheeks where the jaw is hung, a keel of the back
            const double side=std::fabs(std::remainder(a,2*kPi)), ridge=std::exp(-std::pow((side-.72)/.20,2))*std::exp(-std::pow((t-.135)/.045,2)), cheek=std::exp(-std::pow((side-1.45)/.35,2))*std::exp(-std::pow((t-.172)/.018,2)), socket=std::exp(-std::pow((side-1.12)/.17,2))*std::exp(-std::pow((t-.128)/.013,2));
            const double grow=1+.20*ridge+.16*cheek-.16*socket; return {wide*x*grow,(y>0 ? c.up : down)*y*(1+.24*ridge-.10*socket)+lift(t)*k.length*k.stout,t*L}; }
        // The hunter: a brow over the eye, cheeks behind the jaw, and low ridges along the body.
        const double brow=std::exp(-std::pow((t-.040)/.016,2))*std::exp(-std::pow((std::fabs(std::remainder(a,2*kPi))-.85)/.28,2)), jaw=std::exp(-std::pow((t-.062)/.018,2))*std::exp(-std::pow((o+.35)/.25,2)), rib=.018*std::pow(std::fabs(std::sin(a*4)),3); wide*=1+.26*brow+.16*jaw+rib; if (y>0) return {wide*x,c.up*y*(1+.30*brow+rib),t*L};
        return {wide*x,(y>0 ? c.up : down)*y,t*L};
    }
    void trunk(int n, int m) {
        // Rows are closer at the nose, where the form turns fast; the nose itself is closed by a row in one point.
        sheet(n,m,true,solid,[&](double u, double v) { if (u<=0) { const double y=(hull(0,0)[1]+hull(0,kPi)[1])*.5; return V{0,y,-.004*L}; } const double t=std::pow((u-1./n)/(1-1./n),1.7); return hull(t,v*2*kPi); },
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
    /// An eye that is deep in truth: a rolled lid, a bowl with the iris going down into the pupil, a clear lens over it.
    void eye(double t, double a, double r) {
        const V p=hull(t,a), q=hull(t,a+.02), e=hull(t+.004,a); V x=minus(q,p), z=minus(e,p); const auto unit=[](V v) { const double l=std::max(std::hypot(v[0],v[1],v[2]),1e-9); return V{v[0]/l,v[1]/l,v[2]/l}; }; x=unit(x); V out=unit(cross(z,x)); if (out[0]*p[0]+out[1]*p[1]<0) out={-out[0],-out[1],-out[2]}; z=unit(cross(out,x));
        const auto at=[&](double w, double b, double h) { V v; for (std::size_t i=0;i<3;++i) v[i]=p[i]+(x[i]*std::cos(b)+z[i]*std::sin(b))*w*r+out[i]*h*r; return v; }; const int n=lean ? 5 : 10, m=lean ? 12 : 28;
        sheet(n,m,true,solid,[&](double u, double v) { const double b=v*2*kPi, w=(u*1.25-.25)*kPi; return at(1.30-.42*std::cos(w),b,.10+.44*std::sin(w)*(1+.18*std::cos(b*2))); },[&](double u, double v) { return W{Skin,a,.55+.45*std::sin(u*kPi),t+v*0}; });
        sheet(n,m,true,solid,[&](double u, double v) { const double w=.02+.98*u; return at(w,v*2*kPi,.18-.95*std::pow(1-w,.8)); },[&](double u, double v) { const double w=.02+.98*u, b=v*2*kPi; return W{Eye,w*std::cos(b),w*std::sin(b),0}; });
        sheet(n,m,true,clear,[&](double u, double v) { const double w=u*kPi*.5; return at(std::sin(w)*.98,v*2*kPi,.16+.46*std::cos(w)); },[&](double u, double v) { const double w=std::sin(u*kPi*.5), b=v*2*kPi; return W{Eye,w*std::cos(b),w*std::sin(b),1}; });
    }
    /// The place on the lower jaw while it is shut; LeviathanLayer.h opens it.
    V jaw(double u, double a) const {
        if (k.plan==planet::Leviathan::Ribbon) {
            static constexpr double z[]{0,.10,.35,.6,.85,1}, w[]{.0035,.0095,.0155,.0195,.0208,.0190}, d[]{.0030,.0085,.0095,.0118,.0155,.0130}; const double S=L*k.stout, s=std::sin(a), o=std::cos(a), x=std::copysign(std::pow(std::fabs(s),.85),s), y=std::copysign(std::pow(std::fabs(o),.85),o);
            return {S*curve(z,w,6,u)*x,S*(-.0045+(y>0 ? .0012 : curve(z,d,6,u))*y),(.003+.064*u)*L};
        }
        static constexpr double z[]{0,.06,.3,.6,.85,1}, w[]{.007,.0205,.0245,.033,.047,.047}, d[]{.006,.017,.0205,.028,.039,.034}; const double S=L*k.stout, t=.010+.185*u, s=std::sin(a), o=std::cos(a), x=std::copysign(std::pow(std::fabs(s),.8),s), y=std::copysign(std::pow(std::fabs(o),.8),o);
        return {S*curve(z,w,6,u)*x,S*(lift(.1)-.0105)+S*(y>0 ? .003 : curve(z,d,6,u))*y,t*L};
    }
    void lower() { sheet(lean ? 22 : 60,lean ? 16 : 40,true,solid,[&](double u, double v) { V p=jaw(u,v*2*kPi); if (u<=0) p[0]*=.2; return p; },[&](double u, double v) { return W{Skin,v*2*kPi,.72+.28*std::cos(v*2*kPi),2+u}; }); }
    /// A tooth: out of the gum, bent back, its point turned in. down: 1 hangs, -1 stands.
    void tooth(V at, double side, double down, double high, double thick, double number, double which) {
        sheet(lean ? 4 : 8,lean ? 4 : 7,true,solid,[&](double u, double v) { const double a=v*2*kPi, w=thick*std::pow(1-u,.75)*(1+.25*std::exp(-u*14)); return V{at[0]+side*high*(.30*std::sin(u*2.4)-.05*u)+w*std::cos(a)*.8,at[1]-down*high*(u-.06),at[2]+high*.34*u*u+w*std::sin(a)}; },[&](double u, double) { return W{Thread,u,number,which}; },-down);
    }
    /// Plates of bone along the back in two rows, each leaning back and out.
    void plate(double t, double a, double high, double chord, double number) {
        const V r=hull(t,a); const double out=std::copysign(.30,a); for (double face:{1.,-1.}) sheet(lean ? 4 : 9,lean ? 3 : 7,false,solid,[&](double u, double v) {
            const double w=chord*(1-std::pow(u,1.6))*(1+.18*std::sin(u*9+v*3+number)), thick=chord*.13*(1-u*.8)*std::sqrt(std::max(4*v*(1-v),0.)); return V{r[0]*.96+out*high*u+face*thick,r[1]*.96+high*(u-.05),r[2]+high*.62*u*u+(v-.4)*w}; },[&](double u, double v) { return W{Plate,u,v,number}; },-face);
    }
    /// Of the line of the old sea lizards, and none of them: jaws of long teeth that close like a sieve, a neck with open gills, four oars of flippers, two rows of plates, a tail with a sail under it.
    void grazer() {
        trunk(lean ? 80 : 230,lean ? 28 : 72); const double f=k.fins, S=L*k.stout;
        lower();
        const int teeth=lean ? 12 : 21; for (double s:{-1.,1.}) for (int i=0;i<teeth;++i) {
            const double u=(i+.3)/teeth, size=S*(.0085+.0125*std::pow(std::sin(kPi*std::min(u*1.15+.10,1.)),1.3))*(.72+.5*luck(11,std::uint32_t(i)*2+(s>0))); const double t=.013+.130*u;
            const V up=hull(t,1.72*s); tooth({up[0]*.93,up[1]+S*.001,up[2]},s,1,size,S*(.0020+.0008*luck(13,std::uint32_t(i))),luck(12,std::uint32_t(i)),0);
            const V low=jaw((t+.0032-.010+.004)/.185,1.35*s); tooth({low[0]*.90,low[1]-S*.001,low[2]},s,-1,size*.88,S*(.0019+.0008*luck(14,std::uint32_t(i))),luck(15,std::uint32_t(i)),-1); }
        for (double s:{-1.,1.}) { flipper(.375,1.95,s,L*.235*f,L*.088,.50,.34,1,.32); flipper(.615,1.98,s,L*.200*f,L*.074,.58,.30,2,.30); eye(.128,1.12*s,L*.0088); }
        const int plates=lean ? 13 : 26; for (double s:{-1.,1.}) for (int i=0;i<plates;++i) { const double u=(i+(s>0 ? .5 : 0.))/plates, t=.150+.76*u; plate(t,s*(.26+.10*std::exp(-u*9)),S*(.010+.040*std::pow(std::sin(kPi*std::pow(u,.72)),1.4))*(.86+.28*luck(16,std::uint32_t(i))),S*.030*(1-.45*u),i+(s>0 ? 40 : 0)); }
        crest(.77,.995,false,L*.052*f,.75,5,5); crest(.80,.995,true,L*.024*f,.8,4,5);
    }
    void ribbon() {
        trunk(lean ? 110 : 320,lean ? 18 : 40); lower();
        crest(.085,.995,true,L*.030*k.fins,.55,0,6); crest(.30,.995,false,L*.017*k.fins,.55,0,7);
        const int n=lean ? 5 : 11;                                                  // the crown of its head
        for (int i=0;i<n;++i) { const double t=.062+.030*i/n; const V p=hull(t,0); thread(p,{(luck(3,std::uint32_t(i))-.5)*L*.03,L*(.050-.030*i/n),0},L*(.20-.10*i/n),L*.0011,luck(4,std::uint32_t(i)),1,solid); }
        for (double s:{-1.,1.}) { flipper(.128,1.75,s,L*.070*k.fins,L*.040,.9,.45,8,.4);
            // Few and far apart, the longest near the tip: they hold what it has caught.
            const int teeth=lean ? 6 : 11; const double S=L*k.stout; for (int i=0;i<teeth;++i) {
                const double u=(i+.35)/teeth, t=.0045+.046*u, size=S*(.0042+.0085*std::pow(std::sin(kPi*std::min(u*.9+.22,1.)),2))*(.7+.55*luck(11,std::uint32_t(i)*2+(s>0)));
                const V up=hull(t,1.74*s); tooth({up[0]*.93,up[1]+S*.0006,up[2]},s,1,size,S*.0012,luck(12,std::uint32_t(i)),0); const V low=jaw((t+.002-.003)/.064,1.35*s); tooth({low[0]*.90,low[1]-S*.0006,low[2]},s,-1,size*.92,S*.0012,luck(15,std::uint32_t(i)),-1); }
            const V p=hull(.17,2.6*s); thread(p,{s*L*.022,-L*.030,0},L*.34,L*.0013,.5+.4*s,1.1,solid,lean ? 24 : 70); }
        for (double s:{-1.,1.}) eye(.045,1.10*s,L*.0036);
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

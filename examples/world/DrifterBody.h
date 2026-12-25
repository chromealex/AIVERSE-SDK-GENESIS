#pragma once
// The body of a floater (planet/Drifter.h): metres, y up, 0 the water line while it floats. DrifterLayer.h moves the soft parts in the shader. Drawn by formulas alone,
// no model is loaded.
#include "../planet/Drifter.h"

namespace genesis::world {

/// own: which part, then its own numbers. Stone: openness, height over the middle of its plate, distance to the nearest groove. Mantle: angle, from the stone out, metres
/// as of the skirt; past 1 (its edge too, or the shader takes that row for the lip) it is the bell under the stone: angle, 1 at its edge to 2 in the middle, how far out of the axis, 0..1.
/// Skirt: metres from the axis to where it begins, 0 at the stone to 1 at the edge, which side (1 above). Arm: number, along, angle about it. Thread: number, along, metres as of the skirt.
struct DrifterPoint { float at[3], normal[3], own[4]; };

struct DrifterBody {
    using Kind=planet::Drifter::Kind;
    enum Part { Stone, Mantle, Skirt, Arm, Thread };
    std::vector<DrifterPoint> points; std::vector<std::uint32_t> index;

    /// level: 0 close by, 1 from some hundred metres on, 2 a dot of a few pixels: only what stands out of the water and the skirt.
    static DrifterBody make(const Kind& k, int level) { DrifterBody b; b.k=k; b.level=level; b.all(); return b; }

    /// How far the stone reaches at an angle.
    static double rim(const Kind& k, double a) {
        const double s=planet::Drifter::part(k.seed,31)*6.28; return k.radius*(1+.070*std::sin(2*a+s)+.055*std::sin(3*a+s*2.3)+.028*std::sin(5*a-s)+.016*std::sin(9*a+s*3)+.010*std::sin(17*a-s*2)); }
    /// Height of the stone at a place, metres over the water line; -1e9 past its rim. groove: 0 in the seam between two plates; mid: 1 in the middle of one.
    static double top(const Kind& k, double x, double z, double* groove=nullptr, double* mid=nullptr) {
        const double r=std::hypot(x,z), a=std::atan2(x,z), R=k.radius, q=r/rim(k,a); if (q>1) return -1e9;
        // It grows as shells do, by plates: each stands a little over the next one out, its own way tilted.
        const double wx=x+R*.05*noise(k.seed,x/R*4,z/R*4,3), wz=z+R*.05*noise(k.seed+9,x/R*4,z/R*4,5), size=R*.31; double first=1e9, second=1e9, px=0, pz=0; std::uint32_t id=0;
        const int cx=int(std::floor(wx/size)), cz=int(std::floor(wz/size)); for (int j=-2;j<=2;++j) for (int i=-2;i<=2;++i) {
            const std::uint32_t h=cell(k.seed,cx+i,cz+j); const double ex=(cx+i+.12+.76*planet::Drifter::part(h,1))*size, ez=(cz+j+.12+.76*planet::Drifter::part(h,2))*size, d=std::hypot(wx-ex,wz-ez); if (d<first) { second=first; first=d; px=ex; pz=ez; id=h; } else if (d<second) second=d; }
        const double seam=(second-first)/size, edge=planet::Drifter::ease(seam/.16), out=std::max(std::hypot(px,pz),1e-3), lift=planet::Drifter::part(id,3);
        const double body=std::pow(std::max(1-std::pow(q,3.2),0.),.62), tilt=((wx-px)*px+(wz-pz)*pz)/out/size;      // each plate rises to its outer edge like a tile that is pushed up from under
        double h=k.rise*(-.16+1.02*body)+k.rise*body*((lift-.5)*.24+.17*tilt)*edge-k.rise*.10*(1-edge)*body; h+=k.rise*.075*body*noise(k.seed+3,x/R*9,z/R*9,1)+k.rise*.035*noise(k.seed+5,x/R*23,z/R*23,2);
        // Chimneys near the crown: it breathes through them while it floats.
        const int n=4+int(planet::Drifter::part(k.seed,33)*3.99); for (int i=0;i<n;++i) {
            const double b=i*2.39996+planet::Drifter::part(k.seed,34)*6, w=R*(.10+.075*i), c=R*(.055+.035*planet::Drifter::part(k.seed,40+std::uint32_t(i))), d=std::hypot(x-w*std::sin(b),z-w*std::cos(b))/c; if (d>2.4) continue;
            const double high=k.rise*(.20+.22*planet::Drifter::part(k.seed,50+std::uint32_t(i))); h+=high*std::exp(-d*d*.85)-high*1.25*std::exp(-d*d*8.5); }
        if (groove) *groove=edge; if (mid) *mid=1-std::min(first/size/.6,1.); return h;
    }

    /// Height of the bell under the stone at an angle, q: 0 in the middle to 1 at the rim of the stone.
    static double bell(const Kind& k, double a, double q) {
        const double e=a/(kPi/4), n=std::floor(e), x=(e-n-.5)*(kPi/4)*q, y=q-.56, d=(std::hypot(x,y*1.12)-ringWide(int(n)&7))/.038;      // the same rings as organ() in DrifterLayer.h
        q=std::min(q,1.); return -.16*k.rise-k.radius*(.104+.10*(1-std::pow(q,8.))+.026*std::exp(-d*d))-k.keel*.75*(1-std::pow(q,1.7)); }
    static double ringWide(int n) { return .135*(1+.13*std::sin(n*2.4+1)); }

private:
    Kind k; int level=0; static constexpr double kPi=3.14159265358979323846; using V=std::array<double,3>; using W=std::array<double,4>;
    static std::uint32_t cell(std::uint32_t seed, int x, int z) { std::uint32_t h=(seed^std::uint32_t(x)*0x8DA6B343u^std::uint32_t(z)*0xD8163841u)*0x9E3779B1u; h^=h>>15; h*=0x85EBCA77u; return h^h>>13; }
    /// -1..1
    static double noise(std::uint32_t seed, double x, double z, std::uint32_t salt) {
        const double a=std::floor(x), b=std::floor(z), u=planet::Drifter::ease(x-a), v=planet::Drifter::ease(z-b); const auto at=[&](int i, int j) { return double(cell(seed+salt*77u,int(a)+i,int(b)+j)>>8)/8388608.-1; };
        return (at(0,0)*(1-u)+at(1,0)*u)*(1-v)+(at(0,1)*(1-u)+at(1,1)*u)*v; }
    static double luck(std::uint32_t a, std::uint32_t b) { return planet::Drifter::part(a+17,b+3); }
    static V minus(const V& a, const V& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    static V cross(const V& a, const V& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }

    /// A sheet of points, n by m, with normals from its neighbours; the last column meets the first where it is round.
    template<class At, class Own> void sheet(int n, int m, bool round, const At& at, const Own& own, double flip=1) {
        const auto base=std::uint32_t(points.size()); std::vector<V> p(std::size_t((n+1)*(m+1))); const auto q=[&](int i, int j) -> const V& { return p[std::size_t(i*(m+1)+j)]; };
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) p[std::size_t(i*(m+1)+j)]=at(double(i)/n,double(round && j==m ? 0 : j)/m);
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) {
            const int a=std::max(i-1,0), b=std::min(i+1,n), c=round ? (j+m-1)%m : std::max(j-1,0), d=round ? (j+1)%m : std::min(j+1,m);
            V g=cross(minus(q(b,j),q(a,j)),minus(q(i,d),q(i,c))); double l=std::hypot(g[0],g[1],g[2]); if (l<1e-12) { g={0,flip,0}; l=1; }
            DrifterPoint o{}; const auto w=own(double(i)/n,double(j)/m); for (std::size_t e=0;e<3;++e) { o.at[e]=float(q(i,j)[e]); o.normal[e]=float(g[e]/l*flip); } for (std::size_t e=0;e<4;++e) o.own[e]=float(w[e]); points.push_back(o);
        }
        for (int i=0;i<n;++i) for (int j=0;j<m;++j) { const std::uint32_t a=base+std::uint32_t(i*(m+1)+j), s=std::uint32_t(m)+1; for (std::uint32_t e:{a,a+1,a+s+1,a,a+s+1,a+s}) index.push_back(e); }
    }
    int pick(int a, int b, int c) const { return level==0 ? a : level==1 ? b : c; }

    void all() {
        const double R=k.radius; const int round=pick(208,112,40), steps=pick(80,40,14);
        // The stone from above. Rows crowd toward the rim, where it falls into the water.
        sheet(steps,round,true,[&](double u, double v) { const double a=v*2*kPi, q=(1-std::pow(1-u,1.55))*.9995, r=q*rim(k,a), x=r*std::sin(a), z=r*std::cos(a); return V{x,top(k,x,z),z}; },
            [&](double u, double v) { const double a=v*2*kPi, q=(1-std::pow(1-u,1.55))*.9995, r=q*rim(k,a); double g=1, m=0; top(k,r*std::sin(a),r*std::cos(a),&g,&m); return W{Stone,.35+.65*g,m,g}; });
        // And from below. The bell covers it all, so it is only what keeps the light out of the body.
        sheet(pick(10,6,4),round,true,[&](double u, double v) { const double a=v*2*kPi, q=1-.55*u, r=q*rim(k,a)*.9995; return V{r*std::sin(a),k.rise*-.16-k.keel*.45*std::pow(std::max(1-std::pow(q,3.),0.),.6)*(1+.10*std::sin(a*7+u*9)*u),r*std::cos(a)}; },[&](double, double) { return W{Stone,.45,0,1}; });
        // The mantle: a thick lip that grips the stone all round and goes over into the skirt. It ends between the two faces of the skirt and rolls with it, or its edge would show below as a stray strip.
        const double low=-.16*k.rise;
        sheet(pick(18,8,4),round,true,[&](double u, double v) { const double a=v*2*kPi, w=kPi*(.10+.90*u), fold=1+.10*std::sin(a*k.lobes*2)*std::sin(u*kPi), thick=R*.075*fold; const double r=rim(k,a)*.985+thick*(.55-std::cos(w))*.9; return V{r*std::sin(a),low-R*.035+thick*std::sin(w)*1.15-R*.025*u,r*std::cos(a)}; },
            [&](double u, double v) { return W{Mantle,v*2*kPi,u,rim(k,v*2*kPi)}; });
        // The skirt, two faces. Its lappets are parted by clefts, the edge is ruffled; the shader spreads and closes it.
        const int across=pick(26,20,7), about=pick(320,144,48); const auto skirt=[&](double u, double v, double side) {
            const double a=v*2*kPi, c=.5+.5*std::cos(a*k.lobes), cleft=std::pow(1-c,5.)*.30*planet::Drifter::ease((u-.42)/.58), far=(k.skirt-1)*(1-cleft)*(1+.07*std::sin(a*3+1)+.04*std::sin(a*7));
            const double r=rim(k,a)*(1-.03*u)+R*(far*u), edge=u*u*u, ruffle=R*(.030*std::sin(a*k.lobes*3+u*5)+.012*std::sin(a*k.lobes*5+2))*edge, belly=R*.040*c*std::sin(u*kPi);
            const double thick=R*(.050*std::pow(1-u,1.4)+.004); return V{r*std::sin(a),low-R*(.050+.050*u+.130*u*u*u)+ruffle+belly+side*thick,r*std::cos(a)}; };
        for (double side:{1.,-1.}) sheet(across,about,true,[&](double u, double v) { return skirt(u,v,side); },[&](double u, double v) { return W{Skirt,rim(k,v*2*kPi),u,side}; },side);
        // The bell under the stone, from which the arms hang. It begins at the very edge of the skirt's lower face, which stands still there, and covers the stone from below, so nothing gapes between them; the eight rings on it stand out.
        sheet(pick(40,14,5),pick(160,56,16),true,[&](double u, double v) { const double a=v*2*kPi, q=1-u, r=q*rim(k,a); return V{r*std::sin(a),bell(k,a,q),r*std::cos(a)}; },[&](double u, double v) { return W{Mantle,v*2*kPi,1.001+.999*u,1-u}; });
        if (level==2) return;
        // Eight arms, each a stalk with frills folded about it: with them it strains plankton out of the water.
        for (int i=0;i<8;++i) {
            const double a=(i+.25*luck(1,std::uint32_t(i)))*2*kPi/8, out=R*(.40+.10*(i&1)), long_=R*k.arms*(.72+.28*luck(2,std::uint32_t(i))); const double y0=bell(k,a,out/rim(k,a))+R*.08;
            const auto way=[&](double u) { const double r=out*(1+.42*std::sin(u*2.0)-.30*u); return V{r*std::sin(a),y0-long_*u,r*std::cos(a)}; };
            sheet(pick(72,30,8),pick(20,14,6),true,[&](double u, double v) { const double b=v*2*kPi, thick=R*(.052*(1-u)+.014+.050*std::exp(-u*u*900)+.034*std::exp(-std::pow((u-.42)/.24,2))), frill=std::pow(.5+.5*std::cos(b*3+u*11+i),2.)*(.80+.20*std::sin(u*84+b*2+i))*planet::Drifter::ease(u/.12), w=thick*(1+1.35*frill)*std::min(1.,(1.001-u)*12); const V p=way(u); return V{p[0]+w*std::sin(b),p[1]-frill*thick*.6,p[2]+w*std::cos(b)}; },
                [&](double u, double v) { return W{Arm,double(i),u,v*2*kPi}; });
        }
        // Long threads at the edge of the skirt.
        const int threads=k.lobes*pick(4,2,0); for (int i=0;i<threads;++i) {
            const double v=(i+.5)/threads, l=luck(3,std::uint32_t(i)), long_=R*(.7+1.3*l*l); const V p=skirt(.93,v,0);
            sheet(pick(14,10,1),pick(3,3,3),true,[&](double u, double w) { const double b=w*2*kPi, t=R*.0030*(1-.75*u); return V{p[0]+t*std::sin(b),p[1]-long_*u,p[2]+t*std::cos(b)}; },[&](double u, double) { return W{Thread,l,u,rim(k,v*2*kPi)}; });
        }
    }
};

} // namespace genesis::world

#pragma once
// GENESIS plants that float: what covers quiet fresh water, and the bodies of it. No renderer, no files; same numbers, same plants.
//
//   pad       a round leaf that lies on the water at the end of a long stalk, a flower beside it: water lilies
//   giant     a leaf as wide as a man is tall, its rim turned up: Victoria
//   stand     leaves and flowers held over the water: lotus
//   rosette   a whole plant that floats free, its roots hang in the water: water hyacinth, water lettuce
//   carpet    plants of a few millimetres, millions of them: duckweed
//
// The Earth has its own (earth()). A planet nobody has seen gets one or two of each from its seed (invented()): the outline of the leaf, by which
// number its flowers count, the colours of its own leaves. What floats carries no weight of its own, so gravity does not ask how wide a leaf is;
// what stands over the water is lower where things are heavy (height ~ g^-2/3, as in PlantPlan.h).
//
// A body is made of strips of a surface, body(): metres, y up, 0 at the water. The colours are not in it: a corner says what it belongs to.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::waterplants {

struct V3 { double x=0, y=0, z=0; };
inline V3 operator+(V3 a, V3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline V3 operator*(V3 a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline V3 cross(V3 a, V3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double length(V3 a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }

enum class Role : std::uint8_t { pad, giant, stand, rosette, carpet };
inline constexpr int kRoles=5;
inline constexpr const char* kRoleNames[kRoles]={"pad","giant","stand","rosette","carpet"};

struct Species {
    Role role=Role::pad; std::string name;
    double share=1;                             // of the plants of its role
    double wideM=.31;                           // of a leaf, of a whole rosette, of a piece of a carpet
    double notch=.16;                           // half the angle of the cut that runs to the stalk, radians; 0: none
    double rimM=0, cupM=0, wave=.02;            // how high the rim stands; how deep the leaf is hollowed; ripples of the edge, of its radius
    int lobes=0; double lobed=0;                // waves of the outline and how deep they are, 0..1
    double hole=0;                              // a leaf that is a ring: share of the radius that is open
    int ribs=18;
    double standM=0;                            // leaves over the water
    int leaves=1;                               // of a rosette
    double plump=0;                             // a rosette: stalks swollen with air
    double flowerM=.12, flowerUpM=.05, blooms=.1;   // width of a flower, height of its foot, flowers to a leaf
    int petals=8, whorls=3; bool spike=false;       // spike: many small flowers on one stem
    V3 top{.075,.150,.030}, under{.16,.06,.05}, vein{.16,.24,.07}, petal{.80,.78,.72}, foot{.75,.70,.45}, heart{.75,.42,.04};      // linear reflectance; foot: of a petal
};

struct Input { std::uint64_t seed=1; double gravityG=1, starK=5772; V3 leaf{.05,.09,.025}; };

inline std::vector<Species> earth() {
    std::vector<Species> v;
    { Species s; s.name="white water lily"; s.share=.62; v.push_back(s); }
    { Species s; s.name="pink water lily"; s.share=.23; s.wideM=.25; s.top={.080,.120,.034}; s.petal={.72,.20,.34}; s.foot={.80,.55,.55}; s.petals=9; s.whorls=4; v.push_back(s); }
    { Species s; s.name="yellow water lily"; s.share=.15; s.wideM=.30; s.top={.070,.160,.030}; s.petal={.80,.56,.02}; s.foot={.62,.50,.02}; s.petals=5; s.whorls=1; s.flowerM=.06; s.flowerUpM=.07; v.push_back(s); }
    { Species s; s.role=Role::giant; s.name="victoria"; s.wideM=1.9; s.notch=.035; s.rimM=.11; s.wave=.004; s.ribs=22; s.top={.085,.175,.035}; s.under={.22,.05,.06}; s.vein={.19,.26,.08}; s.petals=14; s.whorls=4; s.flowerM=.30; s.blooms=.22; s.petal={.82,.70,.70}; s.foot={.70,.22,.30}; v.push_back(s); }
    { Species s; s.role=Role::stand; s.name="lotus"; s.wideM=.52; s.notch=0; s.cupM=.075; s.wave=.05; s.ribs=21; s.standM=.75; s.top={.070,.155,.060}; s.under={.13,.20,.10}; s.vein={.15,.25,.11}; s.petals=8; s.whorls=3; s.flowerM=.24; s.flowerUpM=1.0; s.blooms=.13; s.petal={.80,.30,.42}; s.foot={.85,.72,.62}; s.heart={.62,.55,.08}; v.push_back(s); }
    { Species s; s.role=Role::rosette; s.name="water hyacinth"; s.share=.6; s.wideM=.50; s.notch=0; s.leaves=9; s.plump=1; s.ribs=14; s.top={.060,.170,.025}; s.under={.10,.20,.05}; s.vein={.12,.25,.05}; s.spike=true; s.flowerM=.10; s.flowerUpM=.16; s.blooms=.24; s.petals=6; s.whorls=1; s.petal={.38,.26,.68}; s.foot={.22,.12,.55}; s.heart={.80,.62,.05}; v.push_back(s); }
    { Species s; s.role=Role::rosette; s.name="water lettuce"; s.share=.4; s.wideM=.24; s.notch=0; s.leaves=12; s.wave=.03; s.ribs=9; s.top={.150,.265,.080}; s.under={.20,.30,.14}; s.vein={.23,.34,.15}; s.blooms=0; v.push_back(s); }
    { Species s; s.role=Role::carpet; s.name="duckweed"; s.wideM=1.0; s.notch=0; s.top={.100,.185,.026}; s.under={.14,.18,.05}; s.vein={.17,.27,.05}; s.blooms=0; v.push_back(s); }
    return v;
}

namespace detail {
struct Dice { std::uint64_t s; double operator()() { s+=0x9E3779B97F4A7C15ull; auto z=s; z=(z^(z>>30))*0xBF58476D1CE4E5B9ull; z=(z^(z>>27))*0x94D049BB133111EBull; return double((z^(z>>31))>>11)*0x1p-53; } double in(double a, double b) { return a+(b-a)*(*this)(); } int of(int n) { return std::min(int((*this)()*n),n-1); } };
inline double lum(V3 c) { return .25*c.x+.65*c.y+.10*c.z; }
inline V3 bound(V3 c) { const auto k=[](double x) { return std::clamp(x,.008,.86); }; return {k(c.x),k(c.y),k(c.z)}; }
inline V3 to(V3 c, double light) { return bound(c*(light/std::max(lum(c),.01))); }
inline V3 between(V3 a, V3 b, double t) { return a*(1-t)+b*t; }
inline V3 hue(double h, double rich, double light) { const double k=2*3.14159265358979/3; return to({1+rich*std::cos(h),1+rich*std::cos(h-k),1+rich*std::cos(h+k)},light); }
} // namespace detail

/// The plants of a planet nobody has seen: akin to each other, strangers to those of the next one.
inline std::vector<Species> invented(const Input& in) {
    using namespace detail; Dice d{in.seed*0x2545F4914F6CDD1Dull+77}; std::vector<Species> v; const double g=std::clamp(in.gravityG,.1,6.), up=std::clamp(std::pow(g,-2./3),.4,2.2);
    // One family: the outline, the number the flowers count by and the pair of their colours come back in all.
    const int count=3+d.of(6), lobes=d()<.45 ? 0 : count+d.of(3); const double lobed=lobes ? d.in(.06,.30) : 0, cut=d()<.5 ? d.in(.05,.35) : 0, first=d()*6.2832, second=first+d.in(1.2,3.2); const bool ring=d()<.22, wall=d()<.4;
    const V3 leaf=to(in.leaf,std::clamp(lum(in.leaf)*1.7,.05,.20)), blush=hue(first,.75,.09);
    const auto dress=[&](Species& s) {
        const double own=d(); s.top=between(leaf,blush,own*own*.45); s.top=to(s.top,lum(leaf)*d.in(.8,1.25)); s.vein=to(between(s.top,V3{.3,.32,.2},.35),lum(s.top)*1.7); s.under=to(between(s.top,blush,.7),lum(s.top)*.9);
        s.petal=hue(own<.5 ? first : second,d.in(.35,.9),d.in(.25,.6)); s.foot=hue(second,d.in(.3,.8),d.in(.3,.6)); s.heart=hue(second+2,.7,.4); s.petals=count; s.whorls=1+d.of(4); s.lobes=lobes; s.lobed=lobed*d.in(.7,1.1); s.notch=cut*d.in(.7,1.2); s.ribs=count*(2+d.of(4)); };
    const int pads=2+d.of(2); for (int k=0;k<pads;++k) { Species s; dress(s); s.name="pad "+std::to_string(k+1); s.share=1./(k+1); s.wideM=d.in(.18,.55); s.wave=d.in(0,.05); s.cupM=d()<.3 ? s.wideM*.12 : 0; s.hole=ring && k==1 ? d.in(.25,.5) : 0; s.flowerM=s.wideM*d.in(.3,.6); s.blooms=d.in(.05,.22); v.push_back(s); }
    { Species s; dress(s); s.role=Role::giant; s.name="giant"; s.wideM=d.in(1.3,2.7); s.lobed*=.5; s.rimM=wall ? d.in(.06,.22) : 0; s.wave=wall ? .004 : d.in(.01,.03); s.hole=ring ? d.in(.12,.3) : 0; s.flowerM=d.in(.22,.42); s.blooms=.25; v.push_back(s); }
    { Species s; dress(s); s.role=Role::stand; s.name="stand"; s.wideM=d.in(.3,.7); s.notch=0; s.standM=d.in(.4,.95)*up; s.cupM=s.wideM*d.in(-.12,.26); s.wave=d.in(.02,.07); s.flowerM=s.wideM*d.in(.3,.55); s.flowerUpM=s.standM*d.in(1.05,1.4); s.blooms=d.in(.08,.2); v.push_back(s); }
    { Species s; dress(s); s.role=Role::rosette; s.name="rosette"; s.wideM=d.in(.2,.5); s.notch=0; s.leaves=count+3+d.of(4); s.plump=d()<.5 ? d.in(.5,1.1) : 0; s.spike=d()<.6; s.flowerM=.09; s.flowerUpM=.15*up; s.blooms=d.in(.1,.3); v.push_back(s); }
    { Species s; dress(s); s.role=Role::carpet; s.name="carpet"; s.wideM=1; s.top=to(between(leaf,blush,d()<.35 ? .8 : .1),lum(leaf)*1.35); s.blooms=0; v.push_back(s); }
    return v;
}

// ---- bodies
enum class Part : std::uint8_t { leaf=0, petal=1, stem=2, heart=3, root=4, carpet=5 };
/// u, v: of a leaf where it lies in it, -1..1; of a petal and a stem across -1..1 and along 0..1. tone: how much of the sky it sees.
struct Corner { float at[3]; std::int8_t normal[3]; std::uint8_t part; std::int8_t u, v; std::uint8_t tone, spare; };
static_assert(sizeof(Corner)==20);
struct Mesh { std::vector<Corner> corners; std::vector<std::uint32_t> index; std::size_t triangles() const { return index.size()/3; } };
inline constexpr int kLevels=4;      // 0 at the eye, 3 a hundred metres off

namespace detail {
/// A strip of a surface: at(a,b) of 0..1 each, rows along a. Normals look along d/da x d/db, or against it.
template<class At, class Uv> void strip(Mesh& m, int rows, int cols, Part part, double tone, bool turn, const At& at, const Uv& uv) {
    const auto base=std::uint32_t(m.corners.size()); const double e=1e-3;
    for (int i=0;i<=rows;++i) for (int k=0;k<=cols;++k) {
        const double a=double(i)/rows, b=double(k)/cols; const V3 p=at(a,b); const double x=std::clamp(a,e,1-e), y=std::clamp(b,e,1-e); V3 n=cross(at(x+e,y)-at(x-e,y),at(x,y+e)-at(x,y-e)); const double l=length(n); n=l>1e-15 ? n*((turn ? -1 : 1)/l) : V3{0,1,0};
        const auto [u,v]=uv(a,b,p); const auto s8=[](double q) { return std::int8_t(std::lround(std::clamp(q,-1.,1.)*127)); };
        m.corners.push_back({{float(p.x),float(p.y),float(p.z)},{s8(n.x),s8(n.y),s8(n.z)},std::uint8_t(part),s8(u),s8(v),std::uint8_t(std::lround(std::clamp(tone,0.,1.)*255)),0});
    }
    const auto w=std::uint32_t(cols+1); const auto put=[&](std::uint32_t a, std::uint32_t b, std::uint32_t c) { const auto P=[&](std::uint32_t i) { const auto& q=m.corners[i].at; return V3{q[0],q[1],q[2]}; }; if (length(cross(P(b)-P(a),P(c)-P(a)))>1e-12) m.index.insert(m.index.end(),{a,b,c}); };
    for (std::uint32_t i=0;i<std::uint32_t(rows);++i) for (std::uint32_t k=0;k<std::uint32_t(cols);++k) { const auto o=base+i*w+k; put(o,o+1,o+w); put(o+1,o+w+1,o+w); }
}
inline constexpr double kTau=6.283185307179586;
/// A leaf round its stalk; its middle at `c`, `lean` radians towards `way`.
inline void blade(Mesh& m, const Species& s, double R, V3 c, double lean, double way, int level, double tone) {
    const int round=level==0 ? std::max(44,s.lobes*8) : level==1 ? std::max(22,s.lobes*4) : level==2 ? std::max(11,s.lobes*2) : s.lobes>2 && s.lobed>.12 ? s.lobes*2 : 7, rings=level==0 ? 7 : level==1 ? 4 : level==2 ? (s.cupM!=0 ? 2 : 1) : 1; const double wall=s.rimM>0 ? s.rimM : 0;
    const double cw=std::cos(way), sw=std::sin(way), cl=std::cos(lean), sl=std::sin(lean);
    const auto out=[&](double r, double a) {
        const double edge=1-s.lobed*.5*(1-std::cos(s.lobes*a))*r*r, soft=s.notch>0 ? 1-.10*std::exp(-std::min(a,kTau-a)/.12) : 1, q=r*edge*soft; V3 p{std::cos(a)*q*R,0,std::sin(a)*q*R};
        p.y=s.cupM*r*r+(level<3 ? s.wave*R*r*r*r*(1.6+std::sin(a*5+1)+.6*std::sin(a*8+s.ribs)) : 0); const double tilt=p.x*cw+p.z*sw; p.x+=cw*tilt*(cl-1); p.z+=sw*tilt*(cl-1); p.y+=tilt*sl; return c+p; };
    const auto turn=[&](double b) { return s.notch+(kTau-2*s.notch)*b; };
    const auto spot=[&](double, double, V3 p) { return std::array<double,2>{(p.x-c.x)/R,(p.z-c.z)/R}; };
    strip(m,rings,round,Part::leaf,tone,true,[&](double a, double b) { return out(s.hole+(1-s.hole)*std::sqrt(a),turn(b)); },spot);
    if (wall>0 && level<3) strip(m,level==0 ? 4 : level==1 ? 2 : 1,round,Part::leaf,tone,true,[&](double a, double b) { V3 p=out(1,turn(b)); const V3 o=p-c; return p+V3{o.x*.03*a,wall*a*a*(3-2*a)*(1+.12*std::sin(b*kTau*9)),o.z*.03*a}; },[&](double, double, V3 p) { return std::array<double,2>{std::clamp((p.x-c.x)/R,-1.,1.),std::clamp((p.z-c.z)/R,-1.,1.)}; });
}
inline void tube(Mesh& m, V3 a, V3 b, double bow, double r0, double r1, int round, int rows, Part part, double tone) {
    const V3 d=b-a; const double l=std::max(length(d),1e-6); V3 x=cross(d,std::fabs(d.y)>.9*l ? V3{1,0,0} : V3{0,1,0}); x=x*(1/length(x)); const V3 y=cross(d,x)*(1/l);
    strip(m,rows,round,part,tone,true,[&](double t, double w) { const double r=(r0+(r1-r0)*t)*.5, q=w*kTau; return a+d*t+x*(bow*l*4*t*(1-t))+x*(std::cos(q)*r)+y*(std::sin(q)*r); },[](double t, double w, V3) { return std::array<double,2>{w*2-1,t}; });
}
/// A petal from `c`, `rise` radians over the water, towards `way`.
inline void petal(Mesh& m, V3 c, double way, double rise, double long_, double wide, int rows, int cols, double tone, Part part=Part::petal, double hollow=.35, double bend=.45) {
    const V3 X{std::cos(way),0,std::sin(way)}, Y{-std::sin(way),0,std::cos(way)};
    strip(m,rows,cols,part,tone,true,[&](double t, double b) { const double w=2*b-1, full=std::pow(std::sin(3.14159265*std::min(std::pow(t*.93+.05,.85),1.)),.75)*wide*.5, e=rise+bend*(t-.35), r=long_*t; return c+X*(r*std::cos(e))+V3{0,r*std::sin(e)+hollow*full*w*w,0}+Y*(w*full); },[](double t, double b, V3) { return std::array<double,2>{b*2-1,t}; });
}
} // namespace detail

/// The leaf or the whole plant. The part of a stalk that stands over the water belongs to it.
inline Mesh body(const Species& s, int level) {
    using namespace detail; Mesh m; const double R=s.wideM*.5;
    if (s.role==Role::carpet) { strip(m,1,1,Part::carpet,1,true,[&](double a, double b) { return V3{(a-.5)*s.wideM,0,(b-.5)*s.wideM}; },[](double a, double b, V3) { return std::array<double,2>{a*2-1,b*2-1}; }); return m; }
    if (s.role==Role::rosette) {
        const int rows=level==0 ? 7 : level==1 ? 4 : 2, cols=level==0 ? 4 : 2, n=level==3 ? std::max(4,s.leaves/2) : s.leaves; Dice d{std::uint64_t(s.leaves*131+s.ribs)};
        for (int k=0;k<n;++k) {
            const double t=(k+.5)/n, way=k*2.399963*(level==3 ? 2 : 1), rise=.15+1.0*t*t+.15*d(), own=.8+.3*d(), stalk=s.plump>0 ? R*(.42+.3*t) : R*.05; const V3 X{std::cos(way),0,std::sin(way)}, foot=X*(R*.05), knee=foot+X*(stalk*std::cos(rise+.25))+V3{0,stalk*std::sin(rise+.25),0};
            if (s.plump>0 && level<3) strip(m,level==0 ? 6 : 3,level==0 ? 8 : 4,Part::stem,.7,true,[&](double a, double w) { const double r=R*(.035+.085*s.plump*std::sin(3.1416*std::min(a*1.15,1.))), q=w*kTau; const V3 Y{-X.z,0,X.x}; return foot+(knee-foot)*a+Y*(std::cos(q)*r)+V3{0,std::sin(q)*r,0}; },[](double a, double w, V3) { return std::array<double,2>{w*2-1,a}; });
            petal(m,knee,way,rise*.75,(R-stalk*.8)*own*(s.plump>0 ? 1.25 : 1.05),R*(s.plump>0 ? .62 : .58)*own,rows,cols,.75+.25*(1-t),Part::leaf,.4,s.plump>0 ? .25 : .55);
        }
        if (level<2) for (int k=0;k<(level ? 5 : 14);++k) { const double w=k*2.4, r=R*.10*d(); const V3 a{std::cos(w)*r,.0,std::sin(w)*r}; tube(m,a,a+V3{std::cos(w)*R*.35*d(),-R*(.9+1.1*d()),std::sin(w)*R*.35*d()},.05,R*.03,R*.008,3,level ? 2 : 5,Part::root,.5); }
        return m;
    }
    if (s.role==Role::stand) { if (level<3) tube(m,{0,-.15,0},{0,s.standM,0},.02,.011,.008,level==0 ? 7 : level==1 ? 4 : 3,level==0 ? 8 : level==1 ? 4 : 2,Part::stem,.6); blade(m,s,R,{0,s.standM,0},.22,1.1,level,1); return m; }
    blade(m,s,R,{0,.004,0},0,0,level,1); return m;
}
/// A flower on its stem; empty where the plant has none.
inline Mesh flower(const Species& s, int level) {
    using namespace detail; Mesh m; if (s.blooms<=0) return m; const double L=s.flowerM*.5; const V3 c{0,s.flowerUpM,0};
    if (level<3) tube(m,{0,-.15,0},c,.02,s.role==Role::giant ? .02 : .009,.007,level==0 ? 7 : 3,level==0 ? 6 : 1,Part::stem,.6);
    if (s.spike) {
        const int n=level==0 ? 11 : level==1 ? 8 : level==2 ? 5 : 2; for (int k=0;k<n;++k) { const double t=(k+.5)/n, w=k*2.399963, l=L*(1.0-.45*t); const V3 at=c+V3{std::cos(w)*L*.22,t*L*2.2-L*.7,std::sin(w)*L*.22}; const int p=level==0 ? s.petals : level==1 ? 4 : 3;
            for (int i=0;i<p;++i) { const double q=i*kTau/p; const V3 side{-std::sin(w),0,std::cos(w)}, face{std::cos(w),.35,std::sin(w)}; const double wide=l*2.6/p;
                strip(m,level==0 ? 4 : 1,level==0 ? 2 : 1,Part::petal,.9,false,[&](double a, double b) { const V3 e=side*std::cos(q)+V3{0,std::sin(q),0}, f=side*-std::sin(q)+V3{0,std::cos(q),0}; return at+e*(l*a)+face*(l*(.15+.4*a*(1-a)))+f*((2*b-1)*wide*std::sin(3.1416*std::min(.12+a*.86,1.))*.5); },[](double a, double b, V3) { return std::array<double,2>{b*2-1,a}; }); } }
        return m;
    }
    const int whorls=level==0 ? s.whorls : level==1 ? std::min(s.whorls,3) : level==2 ? std::min(s.whorls,2) : 1, rows=level==0 ? 7 : level==1 ? 4 : level==2 ? 2 : 1, cols=level==0 ? 4 : level==3 ? 1 : 2;
    for (int w=0;w<whorls;++w) { const double t=whorls>1 ? double(w)/(whorls-1) : .35, rise=(s.role==Role::stand ? .45 : .18)+t*(s.role==Role::stand ? .75 : .95), l=L*(1.04-.28*t); const int n=level==3 ? std::min(s.petals,5) : s.petals;
        for (int k=0;k<n;++k) petal(m,c+V3{0,L*.06*w,0},(k+.5*(w&1)+.07*std::sin(k*7.+w))*kTau/n,rise+.05*std::sin(k*5.+w*3),l*(1+.05*std::sin(k*3.+w)),std::min(l*3.4/n,l*.62)*1.15,rows,cols,1-.25*t); }
    // The middle: a seed head like the rose of a watering can on what stands, else a crown of stamens.
    if (level<3) {
        if (s.role==Role::stand) { const double r=L*.24, h=L*.34; strip(m,level==0 ? 4 : 1,level==0 ? 18 : 6,Part::heart,.9,true,[&](double a, double b) { const double q=b*kTau, k=a<.6 ? .45+.55*a/.6 : 1-(a-.6)/.4; return c+V3{std::cos(q)*r*k,h*std::min(a/.6,1.),std::sin(q)*r*k}; },[](double a, double b, V3) { return std::array<double,2>{b*2-1,a}; }); }
        const int n=level==0 ? 34 : level==1 ? 12 : 0; for (int k=0;k<n;++k) { const double w=k*2.399963, t=double(k%5)/4; petal(m,c+V3{0,L*.07,0},w,.65+.75*t,L*(s.role==Role::stand ? .42 : .36)*(1.05-.25*t),L*.045,2,1,.9,Part::heart,0,.5); }
        if (!n) petal(m,c+V3{0,L*.15,0},0,1.4,L*.3,L*.3,1,1,1,Part::heart,0,0);
    }
    return m;
}
/// A stalk under the water, one metre long: from 0 down to -1, seen only by who is under it. The shader draws it out to the bed.
inline Mesh stalk(int level) { using namespace detail; Mesh m; tube(m,{0,-1,0},{0,0,0},0,1,1,level==0 ? 6 : 3,level==0 ? 14 : 6,Part::stem,.6); return m; }

} // namespace aiverse::genesis::waterplants

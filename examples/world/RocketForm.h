#pragma once
// The rockets, pads, satellites, stations and ships of invented peoples, counted from numbers (Spaceport.h draws them, docs/spaceflight.md). How large a rocket
// is and how many stages it has follows from the weight and the air of its planet (src/Rocketry.h). How it looks follows from the way its people makes things
// (Craft, the same as in src/Nation.h): poured of molten ground, grown alive, spun of threads, blown of ice, carved of rock, settled out of water. None of them
// repeats a craft of the Earth or of a film. No model is loaded, no weapon is made. Metres, z up; a rocket stands on z=0 of its own axes.
#include "../../src/Rocketry.h"
#include "HamletKit.h"
#include <functional>

namespace genesis::world::rocket {
using hamlet::V; using hamlet::Colour; using hamlet::Mesh; using hamlet::Point; using hamlet::dice; using camp::dot; using camp::cross; using camp::unit; using camp::operator+; using camp::operator-; using camp::operator*; using hamlet::operator*;
namespace flight=aiverse::genesis::rocketry;
inline constexpr double kPi=planet::kPi;
/// The shader of Spaceport.h draws the grain of each. The first six are the ways of making; Burnt: what a flame has licked; Sail: a skin that drinks light; Dark: inside of a throat; Veil: a thin skin with light behind it; Track: soil worn by feet; Earth: soil heaped against a wall (Footing.h); Rock: of a small body; Melt: metal that glows; Ingot: metal that was cast (MineForm.h).
enum Stuff : std::uint8_t { kGlaze, kShell, kWeave, kIce, kCut, kCoral, kBurnt, kGround, kLamp, kGlass, kSail, kDark, kVeil, kTrack, kEarth, kRock, kMelt, kIngot };
constexpr hamlet::Stuff as(Stuff s) { return hamlet::Stuff(std::uint8_t(s)); }
enum class Craft : std::uint8_t { Cast, Grown, Spun, Frozen, Carved, Reef, Built }; inline constexpr int kCrafts=7;      // Built: laid piece on piece out of plates, as on Earth
inline constexpr std::array<const char*,kCrafts> kCraftNames{"cast","grown","spun","frozen","carved","reef","built"};
inline Colour mix(const Colour& a, const Colour& b, double k) { return {a.r+(b.r-a.r)*k,a.g+(b.g-a.g)*k,a.b+(b.b-a.b)*k,a.gloss+(b.gloss-a.gloss)*k}; }
inline double ramp(double a, double b, double x) { const double k=std::clamp((x-a)/(b-a),0.,1.); return k*k*(3-2*k); }

/// What a people likes. The same seed is the same people.
struct Taste {
    unsigned seed=1; Craft craft=Craft::Grown; Colour hull, second, accent, glow; int lobes=9, bells=5, bundle=1, feet=5, claws=6; double turn=0, belly=0, phase=0;
    flight::Fuel low=flight::Fuel::Oil, high=flight::Fuel::Hydrogen;
    int skin=-1;      // Stuff of what is made, below zero: of its craft
    Stuff stuff() const { return Stuff(std::uint8_t(skin>=0 ? skin : craft==Craft::Built ? int(kIngot) : int(craft))); }
    static Taste of(unsigned seed, int craft=-1) {
        static constexpr Colour k[kCrafts][3][4]{
            {{{.045,.038,.042,.9},{.16,.055,.035,.8},{.70,.17,.03,.7},{1,.42,.10,1}}, {{.18,.065,.035,.85},{.05,.03,.03,.9},{.55,.36,.10,.8},{1,.55,.18,1}}, {{.035,.085,.075,.92},{.10,.16,.10,.85},{.50,.42,.16,.7},{1,.62,.22,1}}},
            {{{.27,.33,.10,.5},{.10,.13,.05,.45},{.62,.30,.08,.5},{.45,1,.42,1}}, {{.46,.19,.085,.5},{.17,.06,.05,.5},{.66,.52,.20,.45},{.60,.95,.35,1}}, {{.34,.25,.36,.5},{.12,.08,.17,.5},{.50,.60,.30,.5},{.35,.90,.95,1}}},
            {{{.62,.53,.38,.25},{.30,.19,.10,.25},{.50,.09,.05,.3},{1,.72,.34,1}}, {{.35,.10,.12,.3},{.60,.50,.34,.25},{.10,.20,.30,.3},{1,.66,.36,1}}, {{.13,.18,.33,.3},{.55,.55,.50,.25},{.62,.40,.10,.3},{.95,.80,.50,1}}},
            {{{.50,.69,.78,.95},{.30,.48,.62,.95},{.10,.20,.34,.9},{.62,.86,1,1}}, {{.60,.62,.76,.95},{.38,.36,.58,.95},{.55,.24,.34,.8},{.85,.80,1,1}}, {{.42,.68,.62,.95},{.22,.42,.44,.95},{.60,.55,.30,.8},{.60,1,.88,1}}},
            {{{.40,.27,.17,.2},{.24,.15,.10,.2},{.05,.33,.31,.6},{1,.78,.36,1}}, {{.24,.25,.27,.25},{.12,.125,.14,.3},{.62,.42,.10,.7},{1,.85,.55,1}}, {{.52,.44,.33,.2},{.36,.25,.17,.2},{.40,.06,.05,.5},{1,.70,.30,1}}},
            {{{.60,.36,.28,.2},{.68,.60,.50,.2},{.46,.11,.13,.3},{.35,.95,1,1}}, {{.64,.59,.46,.2},{.42,.30,.24,.2},{.12,.36,.40,.3},{.45,.90,1,1}}, {{.26,.32,.44,.2},{.60,.60,.58,.2},{.60,.36,.12,.3},{.70,.80,1,1}}},
            {{{.56,.54,.47,.55},{.17,.27,.25,.5},{.60,.27,.08,.6},{1,.80,.46,1}}, {{.30,.36,.30,.5},{.58,.53,.42,.5},{.62,.19,.08,.6},{1,.76,.42,1}}, {{.50,.33,.19,.5},{.50,.51,.46,.5},{.09,.25,.30,.6},{1,.84,.56,1}}}};
        const auto d=[&](unsigned i, int n) { return std::min(int(dice(seed,900+i)*n),n-1); }; Taste t; t.seed=seed; t.craft=Craft(craft>=0 && craft<kCrafts ? craft : d(12,6)); const auto& c=k[int(t.craft)][d(0,3)]; t.hull=c[0]; t.second=c[1]; t.accent=c[2]; t.glow=c[3];
        using F=flight::Fuel; static constexpr int lobes[kCrafts][2]{{4,4},{8,7},{10,6},{6,3},{4,5},{7,6},{9,5}}; t.lobes=lobes[int(t.craft)][0]+d(1,lobes[int(t.craft)][1]); constexpr int bells[]{1,3,5,7}; constexpr int bundle[]{1,1,4,7};
        const bool pods=t.craft==Craft::Grown || t.craft==Craft::Frozen || t.craft==Craft::Reef; t.bundle=pods ? bundle[d(4,4)] : 1; t.bells=t.bundle>1 ? t.bundle : bells[d(8,4)]; t.feet=3+d(2,4); t.claws=5+d(3,5); t.turn=(dice(seed,905)-.5)*2; t.belly=dice(seed,906); t.phase=dice(seed,907);
        static constexpr F low[]{F::Powder,F::Methane,F::Oil,F::Hydrogen,F::Oil,F::Methane,F::Oil}; t.low=low[int(t.craft)]; t.high=t.low==F::Methane || t.low==F::Hydrogen ? t.low : dice(seed,911)<.5 ? F::Hydrogen : F::Oil; return t; }
};

/// A skin of points at(a, k), a: 0..1 round it against the clock, k: 0..1 along it. Its light follows its shape. spread: how the rows are set, 0 evenly, 1 closer to the far end, 2 to both.
template<class At, class Paint> void hide(Mesh& m, int cols, int rows, int spread, const At& at, const Paint& paint, Stuff s, double wide, double high) {
    const auto row=[&](int j) { const double q=double(j)/rows; return spread==1 ? 1-std::pow(1-q,1.8) : spread==2 ? .5-.5*std::cos(kPi*q) : q; }; const auto base=std::uint32_t(m.points.size());
    for (int j=0;j<=rows;++j) { const double k=row(j), kn=std::clamp(k,.004,.996); for (int i=0;i<=cols;++i) { const double a=double(i)/cols, e=.2/cols, f=std::min(.25/rows,.003); const V n=cross(at(a+e,kn)-at(a-e,kn),at(a,kn+f)-at(a,kn-f)); m.point(at(a,k),dot(n,n)>1e-24 ? unit(n) : V{0,0,1},paint(a,k),camp::Stuff(s),a*wide,k*high); } }
    for (int j=0;j<rows;++j) for (int i=0;i<cols;++i) { const auto q=base+std::uint32_t(j*(cols+1)+i); m.face(q,q+1,q+std::uint32_t(cols)+2,q+std::uint32_t(cols)+1); }
}
inline double fold(double x) { return x-std::floor(x); }
/// Rows of plates along a body of what is laid piece on piece.
inline double courses(const Taste& t) { return 6+std::floor(t.phase*4); }
/// How far the skin of a craft stands out round a body, about 1: ribs of what grew, seams of a mould, facets of a stone. part: another number for another piece.
inline double section(const Taste& t, double a, double k, double fine=1) {
    const double n=t.lobes, w=2*kPi*a; switch (t.craft) {
        case Craft::Cast: { const double q=std::fabs(fold(a*n+t.turn*k*.8)-.5)*2; return 1+fine*(.035-.13*std::pow(q,7.)+.02*std::sin(w*2+k*9+t.phase*6)); }
        case Craft::Grown: { const double q=std::fabs(std::sin(kPi*(a*n+t.turn*.5*k))); return 1+fine*(-.12+.15*std::sqrt(q)); }
        case Craft::Spun: { const double hoops=3+std::floor(t.phase*3), q=std::fabs(std::sin(kPi*k*hoops)); return 1-fine*.11*q*(.55+.45*std::cos(w*n))*1.1+fine*.015*std::sin(w*n+k*30)*std::sin(w*n-k*30); }
        case Craft::Frozen: return 1+fine*.012*std::sin(w*n+k*7);
        case Craft::Carved: { const double q=fold(a*n+.5)-.5, face=std::cos(kPi/n)/std::cos(2*kPi*q/n); const double step=fold(k*(4+std::floor(t.phase*4))); return face*(1+fine*(.05-.09*ramp(.0,.06,step)*0-.085*(step<.12 ? 1 : 0))); }
        case Craft::Built: { const double c=std::min(k,.9999)*courses(t), q=fold(c), seam=std::fabs(fold(a*n+.5*fold(std::floor(c)*.5)*2)-.5)*2; return 1+fine*(.034*(1-q)-.014-.022*ramp(.84,1,seam)); }      // each course laps over the next
        default: { const double q=fold(k*(9+std::floor(t.phase*7))+a*(t.turn>0 ? 1 : -1)); return 1+fine*(.075*q*q-.03+.035*std::sin(w*n+k*5*t.turn)+.02*std::sin(w*3+k*17)*std::sin(k*23+w)); } }
}
enum Body { kTrunk, kTip, kPod };       // open at both ends; closed at the far one; closed at both
/// The outline, about 1, 0 where it closes.
inline double outline(const Taste& t, int body, double k) {
    if (body==kPod) { const double s=std::sin(kPi*std::clamp(k,0.,1.)); switch (t.craft) { case Craft::Carved: return std::clamp(std::min(k*3.2,(1-k)*4.6),0.,1.)*(.94+.06*ramp(.3,.7,k)); case Craft::Spun: return std::pow(s,.85); case Craft::Cast: return std::sqrt(s)*(1.06-.22*k); case Craft::Grown: return std::pow(s,.55)*(1.12-.30*k); case Craft::Built: return std::pow(s,.36); default: return std::sqrt(s); } }
    if (body==kTip) { const double c=1-k; switch (t.craft) {
        case Craft::Cast: return std::pow(c,.62)*(1-.25*k)+.03*(c>0);
        case Craft::Grown: return k>=1 ? 0 : std::pow(1-std::pow(k,2.1),.8)*(1+.18*std::sin(kPi*std::min(k*1.6,1.)));
        case Craft::Spun: return std::pow(c,1.25)*(1+.5*std::sin(kPi*k))*.94+.06*c;
        case Craft::Frozen: { if (k<.62) { const double q=k/.62; return std::max(std::sqrt(std::max(1-std::pow(q,3.),0.)),.42); } const double q=(k-.62)/.38*2-1; return k>=1 ? 0 : std::max(.52*std::sqrt(std::max(1-q*q,0.)),k<.7 ? .42*(1-(k-.62)/.08) : 0.); }
        case Craft::Carved: return k>=1 ? 0 : std::ceil(c*5)/5*(.92)+.08*c;
        case Craft::Built: return k>=1 ? 0 : std::sqrt(std::max(1-std::pow(k,1.7),0.))*(1-.10*k);
        default: return std::pow(c,.8)*(1+.12*std::sin(kPi*k)); } }
    switch (t.craft) {
        case Craft::Cast: return 1.02-.16*std::sin(kPi*std::pow(k,1.2))+.06*(1-k);                                     // a waist, as a thick stream has
        case Craft::Grown: return .80+(.24+.10*t.belly)*std::pow(std::sin(kPi*std::pow(std::clamp(k,0.,1.),.75)),.8);        // a gourd
        case Craft::Spun: return .86+.16*std::sin(kPi*k);
        case Craft::Frozen: { const double n=2+std::floor(t.belly*2.99), q=fold(std::min(k,.9999)*n)*2-1; return .70+.36*std::sqrt(std::max(1-q*q,0.)); }      // bubbles on bubbles
        case Craft::Carved: return 1.03-.05*std::floor(k*4);
        case Craft::Built: return .94+.07*std::sin(kPi*k);                                                                // a barrel
        default: return .90+.10*std::cos(k*2*kPi*(1+std::floor(t.belly*2)))+.05*(1-k); }
}
/// The colour at a place of a body: k along all of it, 0 at its foot.
inline Colour paint(const Taste& t, double a, double k, int part) {
    const double n=t.lobes; switch (t.craft) {
        case Craft::Cast: { const double q=std::fabs(fold(a*n+t.turn*k*.8)-.5)*2; return mix(mix(t.hull,t.second,ramp(.55,1,k)*.8),t.accent,.85*ramp(.90,1,q)*(1-.6*k)); }
        case Craft::Grown: { const double q=std::fabs(std::sin(kPi*(a*n+t.turn*.5*k))); const Colour c=mix(t.second,t.hull,ramp(.10,.75,q)); return mix(c,t.accent,.8*ramp(.72,1,k)*ramp(.2,.9,q)+.35*ramp(.16,0,k)); }
        case Craft::Spun: { const double band=fold(k*(3+std::floor(t.phase*3))+.5*0), q=fold(a*n*.5+k*3*t.turn); return band<.10 || band>.93 ? t.accent : q<.22 ? t.second : t.hull; }
        case Craft::Frozen: return mix(t.hull,t.second,.5+.5*std::sin(k*11+part*2.3+std::sin(2*kPi*a)*.8));
        case Craft::Carved: { const double step=fold(k*(4+std::floor(t.phase*4))); return step<.12 ? t.second : step>.42 && step<.60 && int(std::floor(a*n*4))%2==0 ? t.accent : t.hull; }
        case Craft::Built: { const double c=std::min(k,.9999)*courses(t), row=std::floor(c), q=fold(c), at=a*n+.5*fold(row*.5)*2; const double tone=dice(t.seed*31u+unsigned(part*97+int(row)*13+int(fold(at/n)*n)),977); return mix(mix(tone<.24 ? mix(t.hull,t.second,.55) : t.hull*(.86+.22*tone),t.accent,int(row)==int(courses(t)*.62) ? .85 : 0.),{.03,.03,.03,.4},.55*ramp(.10,.0,q)+.45*ramp(.86,1,std::fabs(fold(at)-.5)*2)); }
        default: { const double q=fold(k*(9+std::floor(t.phase*7))+a*(t.turn>0 ? 1 : -1)); return mix(mix(t.hull,t.second,ramp(.55,1,q)),t.accent,.55*ramp(.18,0,q)*ramp(.1,.6,k)); } }
}
struct Shape { V at{}, axis{0,0,1}; double length=1, r=1, fine=1; int body=kTrunk, part=0, cols=64, rows=24; double k0=0, k1=1; };
inline void frame(V z, V& x, V& y) { z=unit(z); x=unit(cross(std::fabs(z.z)>.9 ? V{0,1,0} : V{0,0,1},z)); y=cross(z,x); }
inline V place(const Taste& t, const Shape& s, V x, V y, V z, double a, double k) { const double r=s.r*outline(t,s.body,k)*section(t,a,k,s.fine), w=2*kPi*a; return s.at+z*(s.length*k)+x*(r*std::cos(w))+y*(r*std::sin(w)); }
inline void body(Mesh& m, const Taste& t, const Shape& s) { V x, y; const V z=unit(s.axis); frame(z,x,y); hide(m,s.cols,s.rows,s.body==kTip ? 1 : s.body==kPod ? 2 : 0,[&](double a, double k) { return place(t,s,x,y,z,a,k); },[&](double a, double k) { return paint(t,a,k,s.part); },t.stuff(),2*kPi*s.r,s.length); }
/// Lights in the skin of a body, where its people look out: `rows` rings of them.
inline void eyes(Mesh& m, const Taste& t, const Shape& s, int round, int rows, double k0, double k1, double size) { V x, y; const V z=unit(s.axis); frame(z,x,y); m.lit(1,0,0,0); for (int j=0;j<rows;++j) for (int i=0;i<round;++i) { const double a=(i+(j%2)*.5+.25)/round, k=k0+(k1-k0)*(j+.5)/rows; const V p=place(t,s,x,y,z,a,k), n=unit(cross(place(t,s,x,y,z,a+.01,k)-place(t,s,x,y,z,a-.01,k),place(t,s,x,y,z,a,k+.01)-place(t,s,x,y,z,a,k-.01))); m.turned(p-n*(size*.3),n,{{size,0},{size*.92,size*.35},{size*.6,size*.62},{0,size*.72}},t.craft==Craft::Carved ? 4 : 9,t.glow,as(kLamp)); } }
/// A limb along way(k), thick(k) wide: a root, a rib, a cord, a beam. aside: a direction that is never along it.
template<class Way, class Thick> void limb(Mesh& m, const Taste& t, const Way& way, const Thick& thick, V aside, int rows=20, int cols=12, double fine=.8, int part=3) {
    const auto at=[&](double a, double k) { const V d=unit(way(k+.004)-way(k-.004)), y=unit(cross(d,aside)), x=cross(y,d); const double r=thick(std::clamp(k,0.,1.))*(1+fine*(section(t,a,k,1)-1)), w=2*kPi*a; return way(k)+x*(r*std::cos(w))+y*(r*std::sin(w)); };
    double l=0; for (int i=0;i<8;++i) { const V d=way((i+1)/8.)-way(i/8.); l+=std::sqrt(dot(d,d)); } hide(m,cols,rows,0,at,[&](double a, double k) { return paint(t,a,k,part); },t.stuff(),2*kPi*thick(.5),l);
}
/// A cord or a rod.
inline void cord(Mesh& m, V a, V b, double r, const Colour& c, Stuff s) { m.pipe(a,b,r,c,as(s),6); }
/// A skin that drinks the light of a star, from `at` along `along`, across it `half` to each side at the widest, bent by `bow` along the third way.
inline void sail(Mesh& m, const Taste& t, V at, V along, V across, double length, double half, double bow, bool drinks=true, const Colour* tone=nullptr) {
    along=unit(along); across=unit(across); const V up=cross(along,across); const Colour dark=tone ? *tone : mix({.016,.022,.050,.85},t.accent,.10), rib=mix(t.second,t.accent,.5); const int nu=14, nv=8; const bool flat=t.craft==Craft::Carved || t.craft==Craft::Cast;
    const auto P=[&](double k, double v) { const double w=flat ? (k<.04 ? .4 : 1-.25*k) : std::pow(std::max(std::sin(kPi*std::pow(std::clamp(k,0.,1.),t.craft==Craft::Reef ? 1.5 : .8)),0.),.7); const double ruffle=t.craft==Craft::Reef || t.craft==Craft::Grown ? .05*half*std::sin(k*40+v*2)*v*v : 0; return at+along*(length*k)+across*(half*w*v)+up*(bow*length*(k*k-.18*v*v*w)+ruffle); };
    for (int g:{1,-1}) { const auto base=std::uint32_t(m.points.size()); for (int i=0;i<=nu;++i) for (int j=0;j<=nv;++j) { const double k=double(i)/nu, v=(double(j)/nv*2-1); const V n=unit(cross(P(std::min(k+.02,.98),0)-P(std::max(k-.02,.02),0),across))*double(g); m.point(P(k,v)-n*(length*.0015*(g<0)),n,g>0 && drinks ? dark : drinks ? mix(t.hull,t.second,.5) : mix(mix(t.hull,t.accent,ramp(.35,1,k)*.8),t.second,.6*ramp(.55,1,std::fabs(std::sin(v*9+k*5)))),camp::Stuff(g>0 && drinks ? kSail : t.stuff()),k*length,v*half); }
        for (int i=0;i<nu;++i) for (int j=0;j<nv;++j) { const auto q=base+std::uint32_t(i*(nv+1)+j); if (g>0) m.face(q,q+std::uint32_t(nv)+1,q+std::uint32_t(nv)+2,q+1); else m.face(q,q+1,q+std::uint32_t(nv)+2,q+std::uint32_t(nv)+1); } }
    const double r=std::max(half*.035,length*.004); for (int i=0;i<8;++i) cord(m,P(i/8.,0),P((i+1)/8.,0),r*(1.2-i*.1),rib,t.stuff()); if (!flat) for (int i=1;i<6;++i) for (double v:{-.92,.92}) cord(m,P(i/8.,0),P(std::min(i/8.+.16,1.),v),r*.45,rib,t.stuff());
}
/// The throat of an engine, its mouth at z=0, opening down: outside it is of the craft of its people, inside it is burnt.
inline void throat(Mesh& m, const Taste& t, V at, double r, bool vacuum) {
    const double h=r*(vacuum ? 2.7 : 2.1); const auto line=[&](double k) { return r*(1-.76*std::pow(k,1.6)); }; const int cols=t.craft==Craft::Carved ? 40 : 36;
    const Colour ash{.10,.085,.08,.35}; hide(m,cols,10,0,[&](double a, double k) { const double q=line(k)*(1+.6*(section(t,a,.3*k,1)-1))*1.05, w=2*kPi*a; return at+V{q*std::cos(w),q*std::sin(w),h*k*1.25}; },[&](double a, double k) { return mix(ash,paint(t,a,k,5),ramp(.05,.7,k)); },t.stuff(),2*kPi*r,h);
    hide(m,cols,10,0,[&](double a, double k) { const double q=line(1-k)*(1+.6*(section(t,-a,.3*(1-k),1)-1))*.97, w=-2*kPi*a; return at+V{q*std::cos(w),q*std::sin(w),h*(1-k)*1.25}; },[&](double, double k) { return mix({.03,.025,.022,.3},{.20,.15,.12,.5},k); },kBurnt,2*kPi*r,h);
    m.turned(at+V{0,0,h*.9},{0,0,1},{{line(.72)*1.02,0},{0,.001}},20,{.02,.018,.016,.2},as(kDark));
}
/// Square metres of all its mouths.
inline double mouths(const flight::Stage& s) { const auto b=flight::burn(s.fuel); const double g=b.gamma, x=std::clamp(s.exit/s.chamber,1e-6,.55), choke=std::sqrt(g)*std::pow(2/(g+1),(g+1)/(2*(g-1))), wide=choke/std::sqrt(2*g/(g-1)*(std::pow(x,2/g)-std::pow(x,(g+1)/g))); return s.flow*std::sqrt(flight::kGas/b.molar*b.hot)/choke/s.chamber*wide; }


struct Part { Mesh mesh; double foot=0, length=0, bell=0, ring=0; int bells=1; };      // foot: where it begins on the rocket; bell: radius of one mouth; ring: how far out they stand
struct Rocket { std::vector<Part> stages; Part top; double length=0, width=0; };      // top: the load under its hood
/// feet: it stands on them; one that is thrown off a road or hangs under a wing has none.
inline Rocket build(const Taste& t, const flight::Launch& l, bool feet=true) {
    static constexpr double stout[kCrafts]{1.22,1.40,1.05,1.45,1.35,1.32,1.12}; const double fat=stout[int(t.craft)]*(.94+.12*t.belly);      // the same fill in a stouter body
    Rocket o; o.width=l.width*fat; double z=0; const double R=o.width/2; const int count=int(l.stages.size());
    for (int i=0;i<count;++i) { const auto& s=l.stages[std::size_t(i)]; Part p; p.foot=z; const double L=std::max(s.length/(fat*fat),R*3.4); p.length=L; Mesh& m=p.mesh; const bool first=i==0; const double gap=first ? R*.6 : R*.9;      // the engines hang in `gap`
        p.bells=first ? t.bells : dice(t.seed,unsigned(930+i))<.6 ? 1 : 3; const double fit=p.bells==1 ? .80 : p.bells<=4 ? .42 : p.bells==5 ? .35 : .30; p.bell=std::min(std::sqrt(mouths(s)/p.bells/kPi),R*fit); p.ring=p.bells==1 ? 0 : R*.92-p.bell;
        const bool cold=s.fuel!=flight::Fuel::Powder; m.lit(1,0,first ? .30 : .12,cold ? .85 : 0); const int rows=std::clamp(int(L/std::max(R*.16,.2)),24,90), cols=t.craft==Craft::Carved ? t.lobes*8 : 84;
        if (first && t.bundle>1) { const int n=t.bundle; const double q=n==4 ? R*.56 : R*.42, out=n==4 ? R*.62 : R*.74; for (int j=0;j<n;++j) { const double a=n==4 ? kPi/4+j*kPi/2 : j*kPi/3, d=n==7 && j==6 ? 0 : out; m.lit(d>0 ? .92 : .4,0,.3,cold ? .85 : 0); Taste u=t; u.phase=fold(t.phase+j*.37); body(m,u,{{d*std::cos(a),d*std::sin(a),gap*.7},{0,0,1},L-gap*.7,q,1,kPod,j,44,rows}); }
            m.lit(.6,0,.3,0); body(m,t,{{0,0,L-R*2.2},{0,0,1},R*2.2,R*.9,1,kTrunk,8,cols,16}); }
        else body(m,t,{{0,0,gap},{0,0,1},L-gap,R,1,kTrunk,i,cols,rows});
        m.lit(.5,0,.6,0); m.turned({0,0,gap*1.02},{0,0,1},{{0,0},{R*.86,0},{R*.80,R*.12}},36,{.05,.045,.04,.2},as(kDark)); m.lit(.55,0,.6,0);
        for (int j=0;j<p.bells;++j) { const bool mid=(p.bells==7 && j==6) || (p.bells==5 && j==4) || p.bells==1; const int round=p.bells==7 ? 6 : p.bells==5 ? 4 : p.bells; const double a=2*kPi*j/round+(round==4 ? kPi/4 : 0); throat(m,t,mid ? V{} : V{p.ring*std::cos(a),p.ring*std::sin(a),0},p.bell,!first); }
        // Feet: the first stage stands on them and keeps its way by them.
        if (first && feet) { m.lit(1,0,.35,0); const int n=t.feet; for (int j=0;j<n;++j) { const double a=2*kPi*(j+.5)/n; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0};
                if (t.craft==Craft::Carved) for (int h=0;h<4;++h) m.block(x*(R*(1.02+.10*(3-h)))+V{0,0,gap*.55+R*(.45+h*.8)},{R*(.34-.05*h),R*.13,R*.42},h%2 ? t.second : t.hull,as(kCut),x,y,.04);
                else if (t.craft==Craft::Frozen) { for (int h=0;h<3;++h) body(m,t,{x*(R*(1.16-.06*h))+V{0,0,gap*.3+R*h*.75},{0,0,1},R*(.8-.14*h),R*(.34-.07*h),1,kPod,h,20,12}); }
                else if (t.craft==Craft::Reef) sail(m,t,x*(R*.85)+V{0,0,gap+R*3.2},unit(x*.42-V{0,0,1}),y,R*3.4,R*.75,-.10,false);
                else { const double wide=t.craft==Craft::Cast ? .24 : t.craft==Craft::Grown ? .17 : .07, out=t.craft==Craft::Spun ? .75 : t.craft==Craft::Grown ? 1.05 : .55, high=R*(t.craft==Craft::Spun ? 5.5 : 4.2); limb(m,t,[&](double k) { const double q=k; return x*(R*(.86+out*std::pow(q,2.3)))+V{0,0,gap*.15+high*(1-q)*(1-.25*q)}+y*(t.craft==Craft::Grown ? R*.25*std::sin(q*4+j) : 0); },[&](double k) { return R*wide*(t.craft==Craft::Grown ? .55+.9*std::sin(kPi*std::pow(k,.7)) *.7: .7+.5*k); },y,22,12); } } }
        // What joins it to the stage above: pillars of the same make with the sky between them.
        if (i+1<count) { const double up=R*.9; const int n=t.craft==Craft::Spun ? 18 : t.craft==Craft::Cast ? 7 : 9; m.lit(.9,0,.2,0); for (int j=0;j<n;++j) { const double a=2*kPi*j/n, b=a+(t.craft==Craft::Spun ? (j%2 ? .5 : -.5) : .25*t.turn); limb(m,t,[&](double k) { const double w=a+(b-a)*k, q=R*(.80+.10*std::sin(kPi*k)*(t.craft==Craft::Carved ? 0 : 1)); return V{q*std::cos(w),q*std::sin(w),L-R*.1+(up+R*.2)*k}; },[&](double k) { return R*(t.craft==Craft::Spun ? .035 : .10)*(1.25-std::sin(kPi*k)*.5); },{-std::sin(a),std::cos(a),0},8,8,.4); } }
        z+=L; o.stages.push_back(std::move(p)); }
    // The load under a hood that opens in two.
    { Part p; p.foot=z; Mesh& m=p.mesh; double all=0; for (const auto& q:l.stages) all+=q.length; const double H=std::clamp((l.length-all)/(fat*fat),R*3.8,R*7.), wide=R*(1+.16*(dice(t.seed,940)<.5)); m.lit(1,0,.08,0); const Shape tip{{0,0,0},{0,0,1},H,wide,1,kTip,count,t.craft==Craft::Carved ? t.lobes*8 : 84,64}; body(m,t,tip); if (dice(t.seed,941)<.75) eyes(m,t,tip,t.lobes,1,.16,.28,R*.10);
        if (t.craft==Craft::Grown || t.craft==Craft::Reef) for (int j=0;j<5;++j) { const double a=2*kPi*(j+.3)/5; const V x{std::cos(a),std::sin(a),0}; m.lit(1,0,.1,0); limb(m,t,[&](double k) { return x*(wide*(1.02+.10*std::sin(kPi*k)-.30*k*k))+V{0,0,H*(.62*k-.03)}; },[&](double k) { return R*.12*(1-k*.85); },{-x.y,x.x,0},14,8); }      // sepals
        p.length=H; o.length=z+H; o.top=std::move(p); }
    return o;
}

/// The pad and what stands round it. The rocket stands `deck` over the ground at the middle on a collar; the flame leaves between its legs to all sides.
struct Pad { Mesh mesh, arm; double deck=0, reach=0, tower=0; std::vector<double> arms; };      // arm: one of the arms, its hinge at the origin, along -y; arms: how high
inline Pad pad(const Taste& t, const Rocket& r, bool air) {
    Pad o; Mesh& m=o.mesh; const double R=r.width/2, L=r.length, D=std::max(L*.14,R*3.), W=R*5+5; o.deck=D; o.reach=L*1.9+38; const double A=o.reach*.52; const auto from=[&](double sky, double dirt) { m.lit(sky,0,dirt,0); }; const auto roll=[&](unsigned i) { return dice(t.seed,1000+i); };
    // It stands on a bank thirty metres deep: dunes fall away under it, and far off the ground is drawn rougher than it is.
    // The ground made hard, in the shape of what made it: a pool that ran out, a mat of roots, a woven floor, a frozen pond, terraces, a shoal.
    from(1,.5); { const Colour g=mix({.30,.27,.24,.2},t.hull,.45); const int n=t.lobes; const double steps=t.craft==Craft::Carved ? 3 : t.craft==Craft::Reef ? 4 : 1; hide(m,144,33,0,[&](double a, double k) { const double w=2*kPi*a; double edge=1; switch (t.craft) { case Craft::Cast: edge=1+.10*std::sin(w*3+t.phase*9)+.06*std::sin(w*7+2); break; case Craft::Grown: edge=.84+.24*std::pow(std::fabs(std::sin(w*n/2+t.phase*3)),1.4); break; case Craft::Spun: edge=1-.10*std::fabs(std::sin(w*n/2)); break; case Craft::Frozen: edge=1+.03*std::sin(w*5); break; case Craft::Carved: edge=std::cos(kPi/n)/std::cos(2*kPi*(fold(a*n+.5)-.5)/n)*1.05; break; default: edge=1+.05*std::sin(w*9)+.07*std::sin(w*4+t.phase*5); }
            const double q=1-k, out=std::max(q,.0)*A*(k<.06 ? 1+(.06-k)/.06*42/A : 1)*edge; double z=.35; if (steps>1) z=.35+std::floor(std::min((1-q)*1.8,.999)*steps)*.55; if (k<.06) z=.35-(.06-k)/.06*30; if (t.craft==Craft::Grown) z+=.25*std::sin(w*n/2+t.phase*3)*std::sin(w*n/2+t.phase*3)*ramp(.05,.3,k)*q; return V{out*std::cos(w),-out*std::sin(w),z}; },[&](double a, double k) { return t.craft==Craft::Grown ? mix(g,t.second,.6*std::pow(std::fabs(std::sin(kPi*a*n)),6.)) : t.craft==Craft::Spun && fold(k*7)<.12 ? t.second : steps>1 && fold(k*1.8*steps)<.08 ? t.second : g; },t.craft==Craft::Carved || t.craft==Craft::Cast ? kGround : t.stuff(),2*kPi*A,A); }
    // The collar on its legs, and the cone that parts the flame.
    from(.8,.7); hide(m,72,16,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, q=R*1.75+R*.42*std::cos(b)*section(t,a,k,1); return V{q*std::cos(w),q*std::sin(w),D-R*.30+R*.34*std::sin(b)}; },[&](double a, double k) { return mix({.09,.08,.075,.3},paint(t,a,.5,1),.35+.3*std::sin(kPi*k)); },t.stuff(),2*kPi*R*1.8,R*2.6);
    { const int n=t.feet+3; for (int i=0;i<n;++i) { const double a=2*kPi*(i+.5)/n; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}; from(.85,.8); limb(m,t,[&](double k) { return x*(R*1.8+(W*1.15-R*1.8)*std::pow(k,t.craft==Craft::Carved ? 1. : 1.9))+V{0,0,(D-R*.3)*(1-std::pow(k,t.craft==Craft::Grown ? .8 : 1.15))+.2}; },[&](double k) { return R*(t.craft==Craft::Spun ? .22 : .34)*(.8+1.1*k*k)+.25; },y,18,16); } }
    from(.35,.95); hide(m,48,10,0,[&](double a, double k) { const double q=R*2.4*std::pow(1-k,1.8)*section(t,a,k,.7), w=2*kPi*a; return V{q*std::cos(w),q*std::sin(w),.3+D*.60*k}; },[&](double, double k) { return mix({.16,.14,.13,.2},{.07,.06,.055,.3},k); },kGround,2*kPi*R,D);
    // What holds it until the end: one stem beside it, from which arms reach over.
    const double H=D+L*1.02, base=R*1.1+1.6, ty=W*.80+base+R; o.tower=ty; from(1,.3); { const double lean=t.craft==Craft::Carved ? .02 : .12+.10*roll(1), sway=t.craft==Craft::Grown || t.craft==Craft::Reef ? .05*L*t.turn : 0; limb(m,t,[&](double k) { return V{sway*std::sin(k*kPi*1.4),ty+base*.6*(1-k)-lean*base*2.*std::sin(kPi*k*.5)+(t.craft!=Craft::Carved ? -base*1.5*std::pow(k,7.) : 0),H*k-.5}; },[&](double k) { return base*(t.craft==Craft::Spun ? .30 : t.craft==Craft::Carved ? .80 : .55)*(1.35-.95*k)*(t.craft==Craft::Carved ? 1 : std::sqrt(std::max(1-std::pow(k,14.),0.)))+.02; },{1,0,0},72,36,1);
        if (t.craft==Craft::Spun) for (int g:{-1,1}) { limb(m,t,[&](double k) { return V{g*base*1.5*(1-k*.8),ty+base*1.1*(1-k*.8),H*k-.5}; },[&](double k) { return base*.16*(1.2-.8*k)+.1; },{1,0,0},30,10,.4); for (int j=1;j<14;++j) { const double k=j/14.; cord(m,{g*base*1.5*(1-k*.8),ty+base*1.1*(1-k*.8),H*k},{0,ty+base*.6*(1-k),H*std::min(k+.06,.98)},.07+R*.03,t.accent,kWeave); } }
        if (t.craft==Craft::Frozen || t.craft==Craft::Grown) for (int j=0;j<7;++j) { const double k=.15+.11*j, a=j*2.4; const V x{std::cos(a),std::sin(a),0}; body(m,t,{V{0,ty+base*.6*(1-k)-lean*base*2.*std::sin(kPi*k*.5),H*k}+x*(base*.35*(1.35-.95*k)),unit(x+V{0,0,.8}),base*1.5,base*(.46-.03*j),1,kPod,j,22,14}); } }
    { const Shape crown{{0,ty+base*.0,H*.62},{0,0,1},base*3.2,base*.95,1,kPod,4,40,24}; from(1,.2); body(m,t,crown); eyes(m,t,crown,t.lobes,2,.35,.7,.26+R*.05); }      // where those who tend it live
    { const std::size_t n=r.stages.size(); for (std::size_t i=0;i<n;++i) o.arms.push_back(D+r.stages[i].foot+r.stages[i].length*(i ? .55 : .82)); o.arms.push_back(D+r.top.foot+r.top.length*.22); }
    { Mesh& a=o.arm; const double len=ty*.92-R*1.0; a.lit(1,0,.3,0); limb(a,t,[&](double k) { return V{0,-len*k,len*.10*std::sin(kPi*k)}; },[&](double k) { return (.35+R*.16)*(1.3-.75*k); },{1,0,0},24,14); for (int g:{-1,1}) limb(a,t,[&](double k) { return V{g*R*.55*std::sin(kPi*k*.8),-len*(.80+.22*k),-R*.1*k}; },[&](double k) { return (.16+R*.08)*(1.1-.7*k); },{0,0,1},10,8); for (int j=0;j<5;++j) { const double k=(j+.5)/5.5; cord(a,{0,-len*k,len*.10*std::sin(kPi*k)},{.3,-len*(k+.05),len*.10*std::sin(kPi*k)-.9-R*.4*std::sin(kPi*k)},.05+R*.015,t.accent,t.stuff()); } }
    // A ring of great ribs round the place, that take the thunder on themselves; with an air there are more of them.
    { const int n=t.claws+(air ? 2 : 0); const bool tall=t.craft==Craft::Spun; for (int i=0;i<n;++i) { const double a=kPi/2+2*kPi*(i+.5)/n, s=.75+.5*roll(unsigned(20+i)); const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}; const double q=A*(tall ? .74 : .66), h=L*(tall ? .95 : t.craft==Craft::Carved ? .30 : t.craft==Craft::Frozen ? .34 : .46)*s, w=(1.0+L*.026)*(tall || t.craft==Craft::Built ? .5 : t.craft==Craft::Carved ? 1.5 : 1); from(1,.3);
            if (t.craft==Craft::Reef) { for (int g=0;g<2;++g) sail(m,t,x*q+V{0,0,-.5},unit(V{0,0,1}+x*(.25+.2*g)+y*(.5*g-.25)),y,h*(1-.3*g),h*.30,.10,false); limb(m,t,[&](double k) { return x*(q+h*.12*k)+V{0,0,h*.6*k-.4}; },[&](double k) { return w*(1.1-.8*k); },y,14,12); }
            else limb(m,t,[&](double k) { const double bend=t.craft==Craft::Carved ? 0 : t.craft==Craft::Grown ? .55 : t.craft==Craft::Cast ? -.30 : tall ? -.28 : .06; return x*(q+h*bend*(std::sin(kPi*k*.5)-.35*k*k*(t.craft==Craft::Grown ? 2 : 0)))+V{0,0,h*k-.6}; },[&](double k) { return w*(t.craft==Craft::Carved ? 1.1-.35*k : 1.25*(1-k)+.06); },y,28,18,1);
            if (tall) { const V tip=x*(q-h*.28*.65)+V{0,0,h-.6}; cord(m,tip,x*(A*1.05)+V{0,0,.2},.06+R*.02,t.second,kWeave); cord(m,tip,x*(R*2.2)+V{0,0,D-R*.3},.05+R*.02,t.accent,kWeave); const double b=a+2*kPi/n; const V x2{std::cos(b),std::sin(b),0}; for (int c=0;c<8;++c) { const auto P=[&](double k) { const V u=x*(q*.86)*(1-k)+x2*(q*.86)*k; return u+V{0,0,h*.62-h*.16*std::sin(kPi*k)}; }; cord(m,P(c/8.),P((c+1)/8.),.05+R*.015,t.second,kWeave); } }
            // a light at its top or foot
            const double z=1.2+L*.02; const V l=x*(q*.84)+y*(L*.05); cord(m,l,l+V{0,0,z*2.2},.09+R*.02,t.second,t.stuff()); m.lit(1,0,0,0); m.turned(l+V{0,0,z*2.2},{0,0,1},{{0,0},{z*.22,z*.12},{z*.28,z*.32},{z*.18,z*.55},{0,z*.66}},12,t.glow,as(kLamp)); } }
    // Bags, jars or cells of what it burns, and the veins that lead it to the stand.
    { const double ball=std::cbrt(r.width*r.width*L*.10); const int n=4+int(roll(3)*3); for (int i=0;i<n;++i) { const int g=i%2 ? 1 : -1; const double a=-kPi/2+g*(.55+.42*(i/2)); const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}, c=x*(A*.52); from(1,.2); body(m,t,{c+V{0,0,-ball*.25},{0,0,1},ball*(2.3+roll(unsigned(40+i))),ball*(.85+.2*roll(unsigned(50+i))),1,kPod,i,44,28}); limb(m,t,[&](double k) { return c*(1-k*.80)+y*(ball*.8*std::sin(kPi*k)*(i%3-1))+V{0,0,.55+.4*std::sin(k*9)*(t.craft==Craft::Grown)}; },[&](double k) { return (.30+R*.10)*(1.2-.4*k); },{0,0,1},24,10,.5); } }
    // The house it is watched from, low and with its back to the pad.
    { const V c{-A*.62,A*.55,-1}; const double b=3+L*.07; from(1,.4); const Shape h{c,{0,0,1},b*1.5,b*1.35,1,kPod,2,48,24}; body(m,t,h); eyes(m,t,h,t.lobes*2,1,.55,.72,.3+b*.03); }
    return o;
}

/// One of a people's satellites, about `size` metres in the body, its bowl towards the planet (-z).
inline Mesh satellite(const Taste& t, int kind, double size) {
    Mesh m; m.lit(1,0,.02,0); const double s=size/2; const Shape b{{0,0,-s*1.2},{0,0,1},s*(kind ? 2.5 : 2.1),s*(kind ? .8 : 1.),1,kPod,0,48,26}; body(m,t,b); eyes(m,t,b,5,1,.6,.8,s*.10);
    if (kind==0) { const int n=3+int(dice(t.seed,960)*4); for (int i=0;i<n;++i) { const double a=2*kPi*i/n; const V x{std::cos(a),std::sin(a),0}; limb(m,t,[&](double k) { return x*(s*(.5+1.5*k-.5*k*k))+V{0,0,s*(.5+3.6*k)}; },[&](double k) { return s*.06*(1.1-k); },{-x.y,x.x,0},16,8,.3); } }      // the first one: a bud that sings
    else { const int n=t.craft==Craft::Carved || t.craft==Craft::Cast ? 2 : kind==1 ? 3 : 4; for (int g=0;g<n;++g) { const double a=2*kPi*g/n; const V x{std::cos(a),std::sin(a),0}; cord(m,x*(s*.5),x*(s*1.2),s*.07,t.second,t.stuff()); sail(m,t,x*(s*1.1),x,{-x.y,x.x,0},s*(kind==1 ? 4.4 : 3.),s*(kind==1 ? .75 : 1.2),kind==1 ? .10 : -.12); }
        const double q=s*(kind==1 ? .9 : 1.5); for (int g:{0,1}) hide(m,48,8,0,[&](double a, double k) { if (g) a=-a; const double e=q*k*(1+.10*(section(t,a,1,1)-1)*8), w=2*kPi*a; return V{e*std::cos(w),e*std::sin(w),-s*1.35-e*e/q*.34-(g ? 0 : s*.02)}; },[&](double a, double k) { return g ? paint(t,a,k,2) : mix(t.second,t.accent,k*.6); },t.stuff(),q*6,q); cord(m,{0,0,-s*1.1},{0,0,-s*1.45-q*.55},s*.05,t.second,t.stuff()); m.turned({0,0,-s*1.5-q*.62},{0,0,1},{{0,0},{s*.1,s*.05},{s*.1,s*.14},{0,s*.2}},10,t.glow,as(kLamp)); }
    return m;
}
/// A ship for the way between worlds: those on board live at its nose (+z), its engines are at -z. It never lands. length: metres.
inline Mesh ship(const Taste& t, double length, bool far) {
    Mesh m; m.lit(1,0,.05,0); const double R=length*.085, Lc=length*(far ? .30 : .26), z0=length-Lc; const Shape cabin{{0,0,z0},{0,0,1},Lc,R*1.45,1,t.craft==Craft::Frozen || t.craft==Craft::Cast ? kPod : kTip,0,80,54}; body(m,t,cabin); if (cabin.body==kTip) body(m,t,{{0,0,z0+.01*Lc},{0,0,-1},Lc*.30,R*1.45,1,kTip,0,64,18}); eyes(m,t,cabin,t.lobes+3,3,.16,.55,R*.10);
    m.lit(.9,0,.05,0); limb(m,t,[&](double k) { return V{R*.18*std::sin(k*kPi*2)*(t.craft==Craft::Grown),0,length*.08+(z0-length*.05)*k}; },[&](double k) { return R*(.42-.12*std::sin(kPi*k)); },{0,1,0},40,20);
    // What it burns, in rows of cells about the spine.
    if (const bool one=t.craft!=Craft::Grown && t.craft!=Craft::Spun; one) { const int j1=t.craft==Craft::Frozen ? (far ? 5 : 4) : t.craft==Craft::Reef ? 1 : far ? 3 : 2; const double z1=length*.10, h=(z0+Lc*.06-z1)/j1; m.lit(1,0,.05,0); for (int j=0;j<j1;++j) { Taste u=t; u.phase=fold(t.phase+j*.27); const double q=R*(t.craft==Craft::Frozen ? 1.15+.55*std::sin(kPi*(j+.6)/j1) : t.craft==Craft::Reef ? 2.1 : 1.55); if (t.craft==Craft::Reef) body(m,u,{{0,0,z0+Lc*.10},{0,0,-1},z0-length*.06,q,1,kTip,j,96,90}); else body(m,u,{{0,0,z1+h*j},{0,0,1},h*(t.craft==Craft::Frozen ? 1.1 : 1.02),q,1.2,kPod,j,t.craft==Craft::Carved ? t.lobes*10 : 80,48}); } }
    const int rows=t.craft!=Craft::Grown && t.craft!=Craft::Spun ? 0 : far ? 3 : 2, n=t.craft==Craft::Carved ? 4 : 3+int(dice(t.seed,963)*4); const double h=(z0-length*.12)/std::max(rows,1), q=std::min(R*1.05,R*3.3/n+R*.12); for (int j=0;j<rows;++j) for (int i=0;i<n;++i) { const double a=2*kPi*(i+(j%2)*.5)/n; const V x{std::cos(a),std::sin(a),0}; m.lit(1,0,.05,0); Taste u=t; u.phase=fold(t.phase+i*.31+j*.17); body(m,u,{x*(R*.42+q*.78)+V{0,0,length*.11+h*j},unit(V{0,0,1}+x*(t.craft==Craft::Grown ? .10 : 0)),h*(t.craft==Craft::Frozen ? .82 : 1.0),q,1,kPod,i+j,32,20}); }
    // Skins that drink light: a collar of them.
    const int s=t.craft==Craft::Carved || t.craft==Craft::Cast ? 4 : 3+int(dice(t.seed,964)*4); for (int i=0;i<s;++i) { const double a=2*kPi*(i+.25)/s; const V x{std::cos(a),std::sin(a),0}; m.lit(1,0,.03,0); limb(m,t,[&](double k) { return x*(R*(.3+1.9*k))+V{0,0,z0-R*.4-R*.3*k}; },[&](double k) { return R*.13*(1.2-.6*k); },{-x.y,x.x,0},8,8); sail(m,t,x*(R*2.1)+V{0,0,z0-R*.7},unit(x-V{0,0,.35}),{-x.y,x.x,0},length*(far ? .42 : .34),length*.075,-.14); }
    m.lit(.8,0,.2,0); const Shape tail{{0,0,length*.045},{0,0,1},length*.10,R*1.15,1,kPod,6,60,20}; body(m,t,tail); for (int i=0;i<3;++i) { const double a=2*kPi*i/3; throat(m,t,{R*.62*std::cos(a),R*.62*std::sin(a),0},R*.45,true); } return m;
}
/// A home in orbit that turns to give its people weight, about z. radius: metres.
inline Mesh station(const Taste& t, double radius) {
    Mesh m; m.lit(1,0,.03,0); const double r=radius*.10; const auto hub=[&](double q) { const Shape s{{0,0,-radius*.30},{0,0,1},radius*.60,r*q,1,kPod,1,60,36}; body(m,t,s); eyes(m,t,s,t.lobes,2,.3,.7,r*.14); };
    const auto spoke=[&](double a, double sweep, double thick, double to) { limb(m,t,[&](double k) { const double w=a+sweep*k*k, q=r*1.1+(to-r*1.1)*k; return V{q*std::cos(w),q*std::sin(w),0}; },[&](double k) { return thick*(1.25-std::sin(kPi*k)*.45); },{0,0,1},28,14); };
    const int n=5+int(dice(t.seed,970)*4); switch (t.craft) {
        case Craft::Grown: { hub(1.8); for (int i=0;i<n;++i) { const double a=2*kPi*i/n, sw=.9*(t.turn>0 ? 1 : -1); m.lit(1,0,.03,0); spoke(a,sw,r*.34,radius*.80); const V x{std::cos(a+sw),std::sin(a+sw),0}; const Shape p{x*(radius*.74),x,radius*.52,r*2.1,1,kPod,i,52,32}; body(m,t,p); eyes(m,t,p,9,3,.35,.85,r*.15); } break; }
        case Craft::Frozen: { hub(2.0); const int k=n*2+3; for (int i=0;i<k;++i) { const double a=2*kPi*i/k, q=std::min(r*(1.7+.7*dice(t.seed,unsigned(980+i))),radius*kPi/k*1.12); const V x{std::cos(a),std::sin(a),0}; m.lit(1,0,.03,0); const Shape p{x*radius-V{0,0,q},{0,0,1},q*2,q,1,kPod,i,40,26}; body(m,t,p); eyes(m,t,p,7,2,.35,.65,r*.13); if (i%3==0) spoke(a,0,r*.22,radius); } break; }
        case Craft::Spun: { hub(1.6); const int k=n+4; for (int i=0;i<k;++i) { const double a=2*kPi*i/k, b=2*kPi*(i+1)/k; const V x{std::cos(a),std::sin(a),0}, y{std::cos(b),std::sin(b),0}; m.lit(1,0,.03,0); cord(m,x*r,x*(radius*.82),r*.09,t.second,kWeave); for (double q:{.22,.34,.46,.58,.70,.82}) cord(m,x*(radius*q),y*(radius*q)*1.,r*.05,t.accent,kWeave); for (int g:{-1,1}) cord(m,V{0,0,g*radius*.28},x*(radius*.82),r*.05,t.second,kWeave); const Shape p{x*(radius*.80),x,radius*.36,r*1.5,1,kPod,i,40,28}; body(m,t,p); eyes(m,t,p,8,3,.3,.8,r*.13); } break; }
        case Craft::Carved: {       // a small world made hollow: a rock with streets of lights cut round it
            const auto at=[&](double a, double k) { const double w=2*kPi*a, f=kPi*(k-.5), lump=1+.08*std::sin(w*3+t.phase*7+k*4)+.05*std::sin(w*5-k*11)+.03*std::sin(w*9+k*19), belt=std::fabs(k-.5)<.16 ? (std::fabs(fold(k*18)-.5)<.32 ? -.05 : .0)-.02 : 0; const double q=radius*std::cos(f)*(lump*(1-ramp(.20,.14,std::fabs(k-.5)))+(1.02+belt)*ramp(.20,.14,std::fabs(k-.5))); return V{q*std::cos(w),q*std::sin(w),radius*.95*std::sin(f)*(k<.07 || k>.93 ? .90 : 1)}; };
            hide(m,160,110,0,at,[&](double a, double k) { const double e=std::fabs(k-.5); return e<.16 ? (std::fabs(fold(k*18)-.5)<.32 ? t.second : fold(a*48)<.12 ? t.accent : t.hull) : mix(t.hull,t.second,.5+.5*std::sin(a*30+k*17)); },kCut,2*kPi*radius,radius*3); m.lit(1,0,0,0); for (int j=0;j<5;++j) for (int i=0;i<96;++i) if (dice(t.seed*7u+unsigned(j*96+i),3)<.72) { const double a=(i+.5)/96, k=(std::floor(6.2+j*1.35)+.5)/18.; const V p=at(a,k), x=unit(V{p.x,p.y,0}); m.block(p+x*(r*.02),{r*.05,r*.11,r*.14},t.glow,as(kLamp),x,{-x.y,x.x,0}); } for (int g:{-1,1}) { m.lit(.7,0,.1,0); m.turned({0,0,g*radius*.80},{0,0,double(g)},{{radius*.34,0},{radius*.30,radius*.10},{radius*.17,radius*.10},{radius*.15,0}},t.lobes,t.accent,as(kCut)); m.turned({0,0,g*radius*.86},{0,0,double(g)},{{radius*.17,0},{0,.01}},24,t.glow*.35,as(kLamp)); } return m; }
        case Craft::Reef: {        // chamber after chamber, each larger than the last
            const double turns=2.35, grow=std::log(1/.10)/turns; limb(m,t,[&](double k) { const double w=2*kPi*turns*k, q=radius*.92*std::exp(-grow*turns*(1-k)); return V{q*std::cos(w),q*std::sin(w),0}; },[&](double k) { return radius*.30*std::exp(-grow*turns*(1-k))*(k>.985 ? .9 : 1); },{0,0,1},220,36,1); const double w=2*kPi*turns; const V x{std::cos(w),std::sin(w),0}, y{-x.y,x.x,0}; const V c=x*(radius*.92); m.turned(c-y*(radius*.01),y,{{radius*.27,0},{radius*.18,-radius*.05},{0,-radius*.07}},36,t.glow*.5,as(kLamp)); m.lit(1,0,0,0); for (int i=0;i<150;++i) { const double k=.45+.54*i/150., v=2*kPi*turns*k, e=std::exp(-grow*turns*(1-k)), u=(i%5-2)*.42; const V o{std::cos(v),std::sin(v),0}; m.turned(o*(radius*e*(.92+.30*std::cos(u)))+V{0,0,radius*.30*e*std::sin(u)},unit(o*std::cos(u)+V{0,0,std::sin(u)}),{{r*.20*e+.05,0},{r*.18*e,r*.10*e},{0,r*.14*e+.03}},9,t.glow,as(kLamp)); } break; }
        case Craft::Built: {       // drum by drum, each brought up whole and joined to the last by a collar; between them and the hub gardens under glass
            hub(1.7); const int k=n*2+2; const double long_=2*radius*std::sin(kPi/k); for (int i=0;i<k;++i) { const double a=2*kPi*(i+.5)/k, b=2*kPi*i/k; const V x{std::cos(a),std::sin(a),0}, y{-x.y,x.x,0}, e{std::cos(b),std::sin(b),0}; m.lit(1,0,.03,0); Taste u=t; u.phase=fold(t.phase+i*.37); const Shape p{x*(radius*std::cos(kPi/k))-y*(long_*.43),y,long_*.86,r*1.35,1,kPod,i,56,36}; body(m,u,p); eyes(m,u,p,8,3,.25,.75,r*.13); m.turned(e*radius-V{-e.y,e.x,0}*(r*.45),{-e.y,e.x,0},{{r*.70,0},{r*.86,r*.12},{r*.86,r*.78},{r*.70,r*.9}},24,t.accent,as(kIngot));
                if (i%2==0) { spoke(b,0,r*.26,radius*.97); const double q=radius*.62; m.turned(e*q-V{0,0,r*.5},{0,0,1},{{r*1.2,0},{r*1.25,r*.3},{r*1.25,r*.5}},28,t.second,as(kIngot)); m.turned(e*q,{0,0,1},{{r*1.2,0},{r*1.05,r*.5},{r*.6,r*.85},{0,r*.98}},28,{.10,.22,.08,.9},as(kGlass)); } } break; }
        default: {      // poured in one piece: a ring on a few thick arms
            hub(1.9); hide(m,220,28,0,[&](double a, double k) { const double w=2*kPi*a, b=-2*kPi*k, bulge=1+.22*std::pow(std::fabs(std::sin(w*n/2)),3.), q=radius+r*1.25*bulge*std::cos(b); return V{q*std::cos(w),q*std::sin(w),r*1.25*bulge*std::sin(b)*1.15}; },[&](double a, double k) { return mix(paint(t,a,.3,0),t.accent,.6*ramp(.93,1,std::fabs(std::sin(kPi*a*n)))*std::sin(kPi*k)); },kGlaze,2*kPi*radius,8*r); for (int i=0;i<n;++i) spoke(2*kPi*(i+.5)/n,.25*t.turn,r*.55,radius*.95); m.lit(1,0,0,0); for (int i=0;i<90;++i) { const double a=2*kPi*(i+.5)/90; for (int g:{-1,1}) { const V x{std::cos(a),std::sin(a),0}; const double b=g*.75, bulge=1+.22*std::pow(std::fabs(std::sin(a*n/2)),3.); m.turned(x*(radius+r*1.25*bulge*std::cos(b))+V{0,0,r*1.44*bulge*std::sin(b)},unit(x*std::cos(b)+V{0,0,std::sin(b)}),{{r*.13,0},{r*.12,r*.06},{0,r*.09}},9,t.glow,as(kLamp)); } } } }
    const int s=t.craft==Craft::Spun ? 6 : 4; for (int g:{-1,1}) { m.lit(1,0,.03,0); limb(m,t,[&](double k) { return V{0,0,g*radius*(.26+.32*k)}; },[&](double k) { return r*.32*(1.2-.5*k); },{1,0,0},10,10); for (int h=0;h<s;++h) { const double a=2*kPi*(h+(g>0)*.5)/s; const V x{std::cos(a),std::sin(a),0}; sail(m,t,x*(r*.2)+V{0,0,g*radius*.54},unit(x+V{0,0,g*.25}),{-x.y,x.x,0},radius*.72,radius*.13,.08*g); } }
    return m;
}
} // namespace genesis::world::rocket

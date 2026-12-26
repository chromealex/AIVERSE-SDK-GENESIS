#pragma once
// GENESIS, how a body grows out of an egg. Genes in, flesh out (Soma.h). Nothing here names a plan of a body, a leg, a wing or a head, and no number of limbs is asked for.
//
// The egg stretches along an axis; the mouth opens at one end of it. A clock cuts the axis into segments (clock and wavefront: Cooke & Zeeman 1976). Chemicals run down
// from the ends, from the back to the belly and, weakly, from one side to the other. One small net of genes reads them at every place, on the trunk and in every
// outgrowth alike, and answers with what the cells do there: how thick, how much is hard and how deep it lies, muscle, fat, which way to bend, whether to bud.
// Buds keep others off for some distance round them (Turing 1952; for fingers Sheth et al. 2012, Raspopovic et al. 2014), so round a girth stand as many as there is room for.
//
// What follows from that and is not written anywhere:
//   symmetry      without a slope from back to belly every place round the axis is alike, and buds stand in a ring: a body with rays. With it, only some heights are
//                 fit for buds, and they come in pairs. With a slope from side to side the pairs differ.
//   limbs         how many rows, how many in a row, where, how long, how many joints, how many ends
//   skeleton      hard matter may lie anywhere between the middle of a rod and its skin; none at all leaves a rod held by its own pressure
//
// The same genes give the same body on every machine: only + - * / and square roots, and DetMath.h.
#include "DetMath.h"
#include "Viscera.h"
#include "Soma.h"

namespace aiverse::genesis::embryo {
using soma::V;
using soma::kPi;

// ---- Genes --------------------------------------------------------------------------------------------------------------------------------------------
/// Genes of the whole body; what they mean is in Whole.
enum Gene : int { gMass, gAspect, gClock, gBelly, gSide, gStance, gReach, gTips, gChitin, gGut, gBreath, gLung, gWarm, gCoat, gSeal, gBrain, gEye, gStalk, gStem, gMouth, gYoung, gRoam, gHue, gPale, gMarks, gTune, gZone1, gZone2, gZone3, wholeGenes };
/// What cells can read, and what they do about it.
// GIVEN(reads): eight things a cell can read and sixteen it can do; by a net whose own parts multiply and are lost.
enum Reads : int { rAlong, rBack, rFlank, rRight, rFront, rOut, rTrunk, rOne, rZone1, rZone2, rZone3, reads };
enum Does : int { dGirth, dFlat, dHard, dShell, dMineral, dMuscle, dFat, dSink, dAhead, dLength, dJoints, dSplit, dSheet, dBud, dSee, dRaise, does };
inline constexpr int kMid=6, kIn=wholeGenes, kOut=kIn+int(reads)*kMid, kStraight=kOut+kMid*does, kGenes=kStraight+int(reads)*int(does);

/// One byte a gene. 0 does nothing.
struct Genome {
    std::array<std::int8_t,kGenes> g{};
    double whole(int k) const { return g[std::size_t(k)]/127.; }
    friend bool operator==(const Genome& a, const Genome& b) { return a.g==b.g; }
};
/// The gene by which a chemical acts on its own.
inline int direct(int read, int act) { return kStraight+read*does+act; }
inline std::string text(const Genome& g) {
    static const char* k="0123456789abcdef"; std::string s; s.reserve(kGenes*2);
    for (auto v:g.g) { const auto u=std::uint8_t(v); s+=k[u>>4]; s+=k[u&15]; }
    return s;
}
inline bool read(const std::string& s, Genome& g) {
    if (s.size()!=std::size_t(kGenes)*2) return false;
    const auto digit=[](char c) { return c>='0' && c<='9' ? c-'0' : c>='a' && c<='f' ? c-'a'+10 : -1; };
    for (std::size_t i=0;i<g.g.size();++i) { const int a=digit(s[2*i]), b=digit(s[2*i+1]); if (a<0 || b<0) return false; g.g[i]=std::int8_t(std::uint8_t(a*16+b)); }
    return true;
}

/// Luck that is the same on every machine.
struct Dice {
    std::uint64_t s; explicit Dice(std::uint64_t seed) : s(seed) {}
    std::uint64_t next() { s+=0x9e3779b97f4a7c15ull; std::uint64_t z=s; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return z^z>>31; }
    double roll() { return double(next()>>11)*0x1p-53; }
    int pick(int n) { return std::min(n-1,int(roll()*n)); }
    double bell() { double b=-3; for (int i=0;i<6;++i) b+=roll(); return b; }      // spread .71
};

/// A child differs from its parent in a few genes: mostly a little, seldom a lot.
inline Genome child(const Genome& of, Dice& d) {
    Genome o=of; const double few=d.roll()*d.roll(); const int n=1+int(few*8);
    for (int i=0;i<n;++i) {
        const double which=d.roll(); int k; if (which<.35) k=d.pick(wholeGenes); else if (which<.7) k=kStraight+d.pick(int(reads)*int(does)); else k=kIn+d.pick(kStraight-kIn);
        const double step=d.roll()<.12 ? 70 : 14, to=o.g[std::size_t(k)]+d.bell()*step; o.g[std::size_t(k)]=std::int8_t(std::clamp(int(std::floor(to+.5)),-127,127)); }
    return o;
}

// ---- Flesh in short -----------------------------------------------------------------------------------------------------------------------------------
inline double soft(double x) { return x/(1+std::fabs(x)); }           // -1..1
inline double upTo(double x) { return .5+.5*soft(x); }                 // 0..1
inline double power(double x, double p) { return x>0 ? dmath::exp(p*dmath::log(x)) : 0; }
inline double tens(double x) { return dmath::exp(2.302585092994046*x); }

// GIVEN(parts): a trunk is laid in seven parts at least: head, neck, shoulders, chest, loins, hips, tail end; by what backboned animals tell apart. A body of one part had no room for a head, and no way out: a second part copied all its legs.
inline constexpr int kParts=7;
/// The genes of the whole, as sizes and shares.
struct Whole {
    double kg, aspect, belly, side, stance, reach, tips, gut, breath, lung, warm, coat, seal, brain, eye, stalk, stem, mouth, young, roam, tune; bool chitin; int segments; double zone[3]; viscera::Asks inside;
    explicit Whole(const Genome& g) {
        const auto w=[&](int k) { return g.whole(k); }; const auto share=[&](int k) { return std::max(0.,w(k)); };       // share: a gene of nought leaves the thing out
        kg=tens(-1+6*w(gMass)); aspect=dmath::exp(2.2*w(gAspect));             // 0.1 mg to 100 t; length of the trunk against its girth
        for (int k=0;k<3;++k) zone[k]=std::clamp(.5*(k-1)+w(gZone1+k),-1.,1.); segments=kParts+int((19-kParts)*share(gClock)*(.3+.7*share(gClock))); belly=std::min(1.,share(gBelly)*2); side=w(gSide)*std::fabs(w(gSide)); stance=w(gStance)*kPi/2;
        reach=.12*dmath::exp(1.6*w(gReach)); tips=.35*dmath::exp(1.2*w(gTips)); chitin=w(gChitin)>0; gut=.04+.30*upTo(2*w(gGut)); breath=.05*share(gBreath)*share(gBreath); lung=share(gLung); warm=share(gWarm);
        coat=share(gCoat); seal=share(gSeal); brain=share(gBrain); eye=share(gEye); stalk=.6*share(gStalk)*share(gStalk); stem=.09*dmath::exp(1.3*w(gStem)); mouth=.15+.8*upTo(3*w(gMouth)); young=tens(-3+2.9*w(gYoung)); roam=share(gRoam); tune=w(gTune); inside=viscera::asks(kg,warm,breath,lung,gut,brain); }
};

/// A rod while it is judged: numbers only, of a fixed size, so that tens of thousands of bodies need no memory. The full one is soma::Rod.
struct Bit {
    int parent=-1, chain=0, link=0, order=0, twin=-1; V a, b, side, up, way;
    double L=0, w=0, h=0;                         // length, half axes of the section, m
    double q=0, ro=0, ri=0, shell=0, mineral=0;    // q: share of the section that is hard; ro, ri: radii of the hard tube as shares of the whole
    double muscle=0, fat=0, sheet=0, air=0;        // shares of the section; width of the membrane, m; air: in lungs, room without weight
    double kg=0, hardKg=0, muscleKg=0, fatKg=0;
};
struct Limb { int first=0, links=0, ends=0, row=0, twin=-1; double angle=0, length=0; };       // ends: rods it splits into after its links; angle: round the trunk from the back
struct Eye { int row=0; double angle=0, radius=0; int twin=-1, stalk=-1; };       // stalk: the rod at whose end it sits, -1: in the skin of the trunk
struct Small {
    static constexpr int kBits=160, kLimbs=40, kEyes=8;
    std::array<Bit,kBits> bits; int n=0, trunk=0; std::array<double,20> breathes{}, digests{}; std::array<Limb,kLimbs> limbs; int limbCount=0; std::array<Eye,kEyes> eyes; int eyeCount=0;
    double kg=0, L=0, area=0, sheets=0, low=0, high=0, wide=0; V centre; int fold=1; bool mirror=true;       // L: of the trunk; area: of the skin with membranes on both sides; low, high: y
};

namespace detail {
inline double mean(double a, double b) { return std::sqrt(.5*(a*a+b*b)); }
/// The net of genes.
struct Net {
    std::array<double,kGenes-wholeGenes> k; explicit Net(const Genome& g) { for (std::size_t i=0;i<k.size();++i) k[i]=g.g[i+wholeGenes]*(3/127.); }
    void mid(const double* x, double* m) const {
        for (int j=0;j<kMid;++j) m[j]=0;
        for (int i=0;i<reads;++i) for (int j=0;j<kMid;++j) m[j]+=x[i]*k[std::size_t(i*kMid+j)];
        for (int j=0;j<kMid;++j) m[j]=soft(m[j]); }
    void all(const double* x, double* y) const {
        double m[kMid]; mid(x,m); const double* out=k.data()+(kOut-kIn); const double* straight=k.data()+(kStraight-kIn);
        double sum[does]{};      // of its own, so that the compiler sees that nothing overlaps and adds several at a time
        for (int j=0;j<kMid;++j) { const double v=m[j]; for (int a=0;a<does;++a) sum[a]+=v*out[j*does+a]; }
        for (int i=0;i<reads;++i) { const double v=x[i]; for (int a=0;a<does;++a) sum[a]+=v*straight[i*does+a]; }
        for (int a=0;a<does;++a) y[a]=sum[a]; }
};
/// Bounds of regions along the trunk, as Hox genes lay them: behind its bound a gene is on, over a sixteenth of the trunk. Neck, chest and loins can so have a girth of their own.
inline double zoned(const Whole& w, double along, int k) { return std::clamp((along-w.zone[k])*8+.5,0.,1.); }
/// One answer of the net round one segment, where only the angle changes: the rest is summed once.
struct Round {
    const Net& net; int act; double belly, side, m0[kMid], y0=0;
    Round(const Net& n, const Whole& w, double along, int a) : net(n), act(a), belly(w.belly), side(w.side) {
        const double front=std::max(0.,1-(along+1)*2), x[reads]={along,0,0,0,front*front,0,1,1,zoned(w,along,0),zoned(w,along,1),zoned(w,along,2)}; for (double& v:m0) v=0;
        for (int i:{int(rAlong),int(rFront),int(rTrunk),int(rOne),int(rZone1),int(rZone2),int(rZone3)}) { for (int j=0;j<kMid;++j) m0[j]+=x[i]*net.k[std::size_t(i*kMid+j)]; y0+=x[i]*net.k[std::size_t(kStraight-kIn+i*does+act)]; } }
    double at(double c, double s) const {
        const double x[3]={c*belly,(2*s*s-1)*belly,s*side}, *k=net.k.data()+rBack*kMid, *out=net.k.data()+(kOut-kIn)+act, *straight=net.k.data()+(kStraight-kIn)+int(rBack)*int(does)+act; double y=y0;
        double m[kMid]; for (int j=0;j<kMid;++j) m[j]=soft(m0[j]+x[0]*k[j]+x[1]*k[kMid+j]+x[2]*k[2*kMid+j]);
        for (int j=0;j<kMid;++j) y+=m[j]*out[j*does];
        return y+x[0]*straight[0]+x[1]*straight[does]+x[2]*straight[2*does]; }
};
/// What cells read. along: -1 front .. 1 rear; c, s: cosine and sine of the angle from the back; out: 0 at the trunk .. 1 at the end of an outgrowth.
inline void place(const Whole& w, double along, double c, double s, double out, bool trunk, double* x) {
    const double front=std::max(0.,1-(along+1)*2); x[rAlong]=along; x[rBack]=c*w.belly; x[rFlank]=(2*s*s-1)*w.belly; x[rRight]=s*w.side; x[rFront]=front*front; x[rOut]=out; x[rTrunk]=trunk; x[rOne]=1; for (int k=0;k<3;++k) x[rZone1+k]=zoned(w,along,k); }
/// Tissues of a rod out of what the net says there.
inline void flesh(const double* y, Bit& b, bool trunk) {
    b.q=std::clamp(.22*y[dHard],0.,.6); b.shell=upTo(2*y[dShell]); b.mineral=b.q>0 ? .72*upTo(1.5*y[dMineral]) : 0;
    b.muscle=trunk ? .05+.55*upTo(y[dMuscle]-.8) : .1+.75*upTo(y[dMuscle]); b.fat=std::clamp(.2*y[dFat],0.,.5);
    const double most=trunk ? .85 : .95; if (b.q+b.muscle+b.fat>most) { const double k=std::max(0.,most-b.q)/(b.muscle+b.fat); b.muscle*=k; b.fat*=k; }
    const double core=std::sqrt(b.q); b.ro=core+(1-core)*b.shell; b.ri=std::sqrt(std::max(0.,b.ro*b.ro-b.q)); }
/// Room for air inside: the tissues keep their amounts and take smaller shares of a wider section.
inline void thins(Bit& b) { const double k=1-b.air; b.q*=k; b.muscle*=k; b.fat*=k; const double core=std::sqrt(b.q); b.ro=core+(1-core)*b.shell; b.ri=std::sqrt(std::max(0.,b.ro*b.ro-b.q)); }
struct Row { double best=-1; int count=0; double angle[8], much[8]; };      // much: how far the signal is above what a bud needs
/// Cosines and sines of the steps round a ring of 1 to 8, whole, half and finer: reckoned once.
struct Turns { double c[9][16]{}, s[9][16]{}, fc[9][4]{}, fs[9][4]{}; Turns() { for (int m=1;m<9;++m) { for (int k=0;k<2*m;++k) { c[m][k]=dmath::cos(kPi*k/m); s[m][k]=dmath::sin(kPi*k/m); } double step=kPi/m*.5; for (int t=0;t<4;++t,step*=.5) { fc[m][t]=dmath::cos(step); fs[m][t]=dmath::sin(step); } } } };
inline const Turns& turns() { static const Turns t; return t; }
/// Buds round one segment: as many as there is room for, each moved to the best place near it.
inline void ring(const Net& net, const Whole& w, const Bit& b, double along, int act, double room, int most, Row& r) {
    r.count=0; r.best=-1; const int m=std::clamp(int(2*kPi*mean(b.w,b.h)/room),1,most); const bool alike=w.belly<.02 && w.side==0;
    const auto& T=turns(); const Round round(net,w,along,act); const auto fit=[&](double c, double s) { return round.at(c,s)-.6; };
    if (alike) { const double v=fit(1,0); if (v>0) { r.best=v; r.count=m; for (int k=0;k<m;++k) { r.angle[k]=2*kPi*k/m; r.much[k]=v; } } return; }
    // The ring begins at the back or half a step from it: both are alike on the left and on the right.
    double top=0; int which=-1;
    for (int p=0;p<2;++p) { double sum=0; for (int k=0;k<m;++k) sum+=std::max(0.,fit(T.c[m][2*k+p],T.s[m][2*k+p])); if (sum>top+1e-9) { top=sum; which=p; } }
    if (which<0) return;
    for (int k=0;k<m;++k) {
        double a=2*kPi*(k+.5*which)/m, c=T.c[m][2*k+which], s=T.s[m][2*k+which], v=fit(c,s), step=kPi/m*.5;
        for (int t=0;t<4;++t) { const double fc=T.fc[m][t], fs=T.fs[m][t], lc=c*fc+s*fs, ls=s*fc-c*fs, hc=c*fc-s*fs, hs=s*fc+c*fs, l=fit(lc,ls), h=fit(hc,hs); if (l>v+1e-9 && l>h+1e-9) { v=l; a-=step; c=lc; s=ls; } else if (h>v+1e-9 && h>l+1e-9) { v=h; a+=step; c=hc; s=hs; } step*=.5; }
        if (v>0) { r.much[r.count]=v; r.angle[r.count++]=a; r.best=std::max(r.best,v); } } }
/// Two tissues do not take one place: an outgrowth that would end inside the trunk slides out over its surface, and one that comes from the side stays on its side.
inline V outside(const Small& o, V p, V n, double thick, double side) {
    for (int i=0;i<o.trunk;++i) { const Bit& t=o.bits[std::size_t(i)]; const V d=p-t.a; const double z=soma::dot(d,t.way); if (z<(i ? 0 : -t.h) || z>(i+1<o.trunk ? t.L : t.L+t.h)) continue;
        const V q=d-t.way*z; const double a=soma::dot(q,t.side)/(t.w+.5*thick), c=soma::dot(q,t.up)/(t.h+.5*thick), e=std::sqrt(a*a+c*c); if (e>=1) continue; p=e>1e-3 ? p+q*(1/e-1) : p+n*mean(t.w,t.h); }
    if (side!=0 && p.x*side<thick) p.x=side*thick; return p; }
/// How near two rods come, m.
inline double apart(const Bit& p, const Bit& q) {
    const V u=p.b-p.a, v=q.b-q.a, w=p.a-q.a; const double a=soma::dot(u,u), b=soma::dot(u,v), c=soma::dot(v,v), d=soma::dot(u,w), e=soma::dot(v,w), D=a*c-b*b; double s=D>1e-12*a*c ? std::clamp((b*e-c*d)/D,0.,1.) : 0, t=(b*s+e)/std::max(c,1e-30);
    if (t<0 || t>1) { t=std::clamp(t,0.,1.); s=std::clamp((b*t-d)/std::max(a,1e-30),0.,1.); } return soma::len(w+u*s-v*t); }
struct Angle { double c=1, s=0; Angle()=default; explicit Angle(double a) { dmath::sincos(a,s,c); } };
inline bool mirrored(const Angle& a, const Angle& b) { return std::fabs(a.s)>1e-6 && std::fabs(a.s+b.s)<1e-6 && std::fabs(a.c-b.c)<1e-6; }
/// Surely further from each other than `d`: the balls round them do not touch. Asked before apart(), which is dearer.
inline bool far(const Bit& p, const Bit& q, double d) { const V m=(p.a+p.b-q.a-q.b)*.5; const double r=(.5*(p.L+q.L)+d)*1.000001+1e-12; return soma::dot(m,m)>r*r; }
/// A ball that holds a limb without its toes, with half of its thickness.
struct Ball { V at; double r=0; };
inline Ball ball(const Small& o, const Limb& l) { Ball b; const V p=o.bits[std::size_t(l.first)].a, q=o.bits[std::size_t(l.first+l.links-1)].b; b.at=(p+q)*.5; for (int i=l.first;i<l.first+l.links;++i) { const Bit& t=o.bits[std::size_t(i)]; b.r=std::max(b.r,std::max(soma::len(t.a-b.at),soma::len(t.b-b.at))+.5*mean(t.w,t.h)); } return b; }
}

inline double denseHard(double mineral) { return 1200+1250*mineral; }       // kg/m3: cuticle and gristle 1200, bone of .67 about 2040
inline constexpr double kMuscleKg=1060, kFatKg=920, kFleshKg=1050;
/// Thickness of a membrane that size, m: living skin has two layers of cells and blood between them, a bat's wing .05 to .1 mm at some cm. A wing of chitin is dead and dry when it is spread: 2.4 ug on 2.9 mm2 in a fruit fly
/// with wings of 3 mm (Sun & Tang 2002), up to 36 mg on wings of 77 mm, which is a three- to four-thousandth part of its length in both.
inline double sheetThick(double size, bool chitin) { return chitin ? 4e-4*size : 2e-5+1e-3*size; }

/// Grows a body straight in memory: no strings, no allocation.
inline void grow(const Genome& genome, const Whole& w, Small& o) {
    using namespace detail;
    const Net net(genome); double x[reads], y[does]; const int S=std::min(w.segments,20); const V X{1,0,0}; const double d=1./S, girth=.5/w.aspect;
    o.n=S; o.trunk=S; o.limbCount=0; o.eyeCount=0; const auto along=[&](int i) { return S>1 ? -1+2.*i/(S-1) : 0.; };
    // What lies inside, segment by segment (Viscera.h). The same answer that makes an outgrowth thick says here how much of the gut lies in a segment, the one that lowers an outgrowth how much of the breath.
    // The pump sits by the breath, what clears the blood by the gut, whose blood goes there first, and the wits where the mouth and the eyes meet things first.
    double ys[20][does], guts=0, breaths=0, room[20], from[20], mean_=0; for (int i=0;i<S;++i) { place(w,along(i),0,0,0,true,x); x[rFlank]=0; net.all(x,ys[i]); guts+=o.digests[std::size_t(i)]=dmath::exp(2.6*soft(ys[i][dGirth])); breaths+=o.breathes[std::size_t(i)]=dmath::exp(5*soft(ys[i][dSink])); }
    for (int i=0;i<S;++i) { auto& b=o.bits[std::size_t(i)]; b=Bit{}; flesh(ys[i],b,true); const double g=o.digests[std::size_t(i)]/=guts, c=o.breathes[std::size_t(i)]/=breaths; const auto& in=w.inside;
        const double solid=((in.gut+in.clears)*g+(in.breath+in.pump)*c+(i ? 0 : in.wits)+viscera::kLining/S)/(kFleshKg*(1-b.q-b.muscle-b.fat)), air=in.air*c; b.air=air/(solid+air); room[i]=solid+air; mean_+=(room[i]=dmath::exp(dmath::log(room[i])/3))/S; if (b.air>0) thins(b); }
    // The trunk, one long, from the mouth back: as wide and as long everywhere as what lies there with its wall round it, for flesh that fills up swells all ways.
    V at;
    for (int i=0;i<S;++i) {
        auto& b=o.bits[std::size_t(i)]; const double* y=ys[i];
        const double flat=dmath::exp(.45*soft(y[dFlat])*w.belly), r=girth*room[i]/mean_, long_=d*room[i]/mean_, pitch=w.stance+w.belly*1.5*soft(y[dRaise]); double sp, cp; dmath::sincos(pitch,sp,cp);
        b.w=r*flat; b.h=r/flat; b.L=long_; b.link=i; b.parent=i-1; b.way=V{0,-sp,-cp}; b.a=at; at=at+b.way*long_; b.b=at; from[i]=(i ? from[i-1]+.5*o.bits[std::size_t(i-1)].L : 0)+.5*long_; b.side=X; b.up=V{0,cp,-sp}; }
    // Buds. Rows keep one another off along the trunk, the strongest first.
    std::array<Row,20> rows; bool taken[20]{};
    for (int i=0;i<S;++i) ring(net,w,o.bits[std::size_t(i)],along(i),dBud,w.reach,8,rows[std::size_t(i)]);
    for (;;) {
        int best=-1; for (int i=0;i<S;++i) if (!taken[i] && rows[std::size_t(i)].best>0 && (best<0 || rows[std::size_t(i)].best>rows[std::size_t(best)].best+1e-9)) best=i;
        if (best<0) break;
        taken[best]=true; for (int i=0;i<S;++i) if (!taken[i] && std::fabs(from[i]-from[best])<w.reach) rows[std::size_t(i)].best=-1; }
    int fold=0; std::array<Ball,Small::kLimbs> balls;
    for (int i=0;i<S;++i) if (taken[i]) {
        const Bit trunk=o.bits[std::size_t(i)]; const auto& row=rows[std::size_t(i)]; const V ahead=trunk.way*-1; const double thick0=.35*mean(trunk.w,trunk.h);
        // Neighbours share the skin there is.
        double gap=2*kPi; for (int k=1;k<row.count;++k) { double g=std::fabs(row.angle[k]-row.angle[k-1]); g=std::min(g,2*kPi-g); gap=std::min(gap,g); } if (row.count>2) { double g=std::fabs(row.angle[0]-row.angle[row.count-1]); gap=std::min(gap,std::min(g,2*kPi-g)); } const double widest=.45*std::min(gap*mean(trunk.w,trunk.h),std::max(w.reach,trunk.L));
        const int before=o.limbCount, had=o.n; bool room=o.limbCount+row.count<=Small::kLimbs;
        for (int k=0;k<row.count && room;++k) {
            double c, s; dmath::sincos(row.angle[k],s,c); if (std::fabs(s)<1e-9) s=0;
            place(w,along(i),c,s,0,false,x); net.all(x,y); const int links=1+int(4.99*upTo(1.2*y[dJoints]-.4)); const double grown=std::max(.02,std::min(1.,2*row.much[k])), length=grown*.55*dmath::exp(2.2*soft(y[dLength]));      // a bud that hardly came grows into a stump: how long it grows depends on how strong its signal is
            if (o.n+links+6>Small::kBits) { room=false; break; }
            const V n=trunk.up*c+X*s, down=s==0 ? V{} : (X*c-trunk.up*s)*(s>0 ? 1 : -1);         // outwards; round the trunk to the belly
            Limb l; l.first=o.n; l.links=links; l.row=i; l.angle=row.angle[k]; l.length=length; double A=0, B=0, sum=0; const int chain=o.limbCount+1;
            for (int j=0;j<links;++j) {
                auto& b=o.bits[std::size_t(o.n)]; b=Bit{}; place(w,along(i),c,s,(j+.5)/links,false,x); net.all(x,y); flesh(y,b,false); b.parent=j ? o.n-1 : i; b.chain=chain; b.link=j; b.order=1; b.L=dmath::exp(.8*soft(y[dLength])); sum+=b.L;
                const double flat=dmath::exp(.45*soft(y[dFlat])), wide=std::min(thick0*std::sqrt(grown)*dmath::exp(1.6*soft(y[dGirth])-.35*j),widest/flat); b.w=wide*flat; b.h=wide/flat;
                A=std::clamp(A+1.7*soft(y[dSink])*w.belly,-2.8,2.8); B=std::clamp(B+1.7*soft(y[dAhead]),-1.5,1.5); double ca, sa, cb, sb; dmath::sincos(A,sa,ca); dmath::sincos(B,sb,cb); b.way=soma::unit((n*ca+down*sa)*cb+ahead*sb);
                b.sheet=std::min(.35,std::max(0.,y[dSheet]-.3)*.18)*length;       // wider, and its free edge hangs loose
                if (j==links-1) l.ends=int(std::min(6.,std::max(0.,y[dSplit])*flat/w.tips)); ++o.n; }
            const double under=1-std::min(.25,.5*length/mean(trunk.w,trunk.h)); V p=(trunk.a+trunk.b)*.5+trunk.up*(c*trunk.h*under)+X*(s*trunk.w*under);       // a leg roots deep, a stump in the skin
            for (int j=0;j<links;++j) {
                auto& b=o.bits[std::size_t(l.first+j)]; b.L*=length/sum; b.a=p; for (int t=0;t<2;++t) { const V to=outside(o,p+b.way*b.L,n,mean(b.w,b.h),s==0 || w.belly<.02 ? 0 : s>0 ? 1 : -1)-p; if (soma::len(to)>1e-9) b.way=soma::unit(to); } p=p+b.way*b.L; b.b=p; V u=ahead-b.way*soma::dot(ahead,b.way); if (soma::len(u)<1e-3) u=n-b.way*soma::dot(n,b.way); b.up=soma::unit(u); b.side=soma::cross(b.up,b.way); }
            // The end of a wide outgrowth has room for several.
            if (l.ends<2) l.ends=0;
            const Bit last=o.bits[std::size_t(o.n-1)]; const int root=o.n-1;
            for (int e=0;e<l.ends;++e) {
                auto& b=o.bits[std::size_t(o.n)]; b=last; b.parent=root; b.link=links+e; b.order=2; b.sheet=0; b.L=last.L*.45; b.w=last.w*.8/std::sqrt(double(l.ends)); b.h=std::min(last.h*.8,b.w*1.2);
                const double f=(e/(l.ends-1.)-.5)*1.3; double cf, sf; dmath::sincos(f,sf,cf); b.way=soma::unit(last.way*cf+last.side*sf); b.a=last.b; b.b=last.b+b.way*b.L; b.side=soma::unit(last.side-b.way*soma::dot(last.side,b.way)); b.up=soma::cross(b.way,b.side); ++o.n; }
            o.limbs[std::size_t(o.limbCount++)]=l; }
        // Nor through the limbs before it. Balls round whole limbs are asked first, then balls round rods, and only what may touch is measured.
        for (int p=before;p<o.limbCount && room;++p) { const Ball mine=ball(o,o.limbs[std::size_t(p)]); for (int q=0;q<before && room;++q) { const V m=mine.at-balls[std::size_t(q)].at; const double r=(mine.r+balls[std::size_t(q)].r)*1.000001+1e-12; if (soma::dot(m,m)>r*r) continue; const auto &l=o.limbs[std::size_t(p)], &k=o.limbs[std::size_t(q)];
            for (int i1=l.first;i1<l.first+l.links && room;++i1) for (int i2=k.first;i2<k.first+k.links && room;++i2) { const Bit &a=o.bits[std::size_t(i1)], &b=o.bits[std::size_t(i2)]; const double d=.5*(mean(a.w,a.h)+mean(b.w,b.h)); if (!far(a,b,d) && apart(a,b)<d) room=false; } } }
        if (!room) { o.limbCount=before; o.n=had; continue; }       // a ring grows whole or not at all
        for (int p=before;p<o.limbCount;++p) balls[std::size_t(p)]=ball(o,o.limbs[std::size_t(p)]);
        fold=std::max(fold,row.count);
        // Who mirrors whom.
        std::array<Angle,8> at8{}; for (int k=0;k<row.count;++k) at8[std::size_t(k)]=Angle{row.angle[k]};
        for (int p=before;p<o.limbCount;++p) for (int q=p+1;q<o.limbCount;++q) {
            auto &l=o.limbs[std::size_t(p)], &r=o.limbs[std::size_t(q)]; if (l.twin>=0 || r.twin>=0 || l.links!=r.links || l.ends!=r.ends || !mirrored(at8[std::size_t(p-before)],at8[std::size_t(q-before)])) continue;
            l.twin=q; r.twin=p; for (int j=0;j<l.links;++j) { o.bits[std::size_t(l.first+j)].twin=r.first+j; o.bits[std::size_t(r.first+j)].twin=l.first+j; }
            for (int e=0;e<l.ends;++e) { const int f=l.ends-1-e, u=l.first+l.links+e, v=r.first+r.links+(soma::len(o.bits[std::size_t(u)].way-V{-o.bits[std::size_t(r.first+r.links+e)].way.x,o.bits[std::size_t(r.first+r.links+e)].way.y,o.bits[std::size_t(r.first+r.links+e)].way.z})<1e-6 ? e : f); o.bits[std::size_t(u)].twin=v; o.bits[std::size_t(v)].twin=u; } } }
    const bool alike=w.belly<.02 && w.side==0; o.fold=alike ? std::max(1,fold) : 1; o.mirror=w.side==0 || w.belly<.02;
    // Eyes are buds of another kind.
    if (w.eye>0) {
        Row best, r; int seg=-1; for (int i=0;i<S;++i) { ring(net,w,o.bits[std::size_t(i)],along(i),dSee,w.reach*1.5,Small::kEyes,r); if (r.best>0 && (seg<0 || r.best>best.best+1e-9)) { best=r; seg=i; } }
        if (seg>=0) for (int k=0;k<best.count;++k) o.eyes[std::size_t(o.eyeCount++)]={seg,best.angle[k],0,-1,-1};
        for (int p=0;p<o.eyeCount;++p) for (int q=p+1;q<o.eyeCount;++q) if (mirrored(Angle{o.eyes[std::size_t(p)].angle},Angle{o.eyes[std::size_t(q)].angle})) { o.eyes[std::size_t(p)].twin=q; o.eyes[std::size_t(q)].twin=p; } }
    // An eye may stand on a stalk, as in crabs, snails and stalk-eyed flies: an outgrowth like any other, of what the net says grows there, but as long and as thick as two genes of its own ask for.
    if (w.stalk>.002 && o.eyeCount && o.n+o.eyeCount<=Small::kBits) for (int k=0;k<o.eyeCount;++k) {
        auto& e=o.eyes[std::size_t(k)]; const Bit& t=o.bits[std::size_t(e.row)]; double c, s; dmath::sincos(e.angle,s,c); if (std::fabs(s)<1e-9) s=0; const V n=t.up*c+X*s, from=(t.a+t.b)*.5+t.up*(c*t.h*.9)+X*(s*t.w*.9);
        auto& b=o.bits[std::size_t(o.n)]; b=Bit{}; place(w,along(e.row),c,s,1,false,x); net.all(x,y); flesh(y,b,false); b.parent=e.row; b.chain=o.limbCount+1+k; b.order=1; b.L=w.stalk; b.w=b.h=std::min(w.stem*w.stalk,.5*mean(t.w,t.h)); b.way=n; b.a=from; b.b=from+n*b.L; b.up=t.way*-1; b.side=soma::unit(soma::cross(b.up,b.way)); e.stalk=o.n++; if (e.twin>=0 && e.twin<k) { b.twin=o.eyes[std::size_t(e.twin)].stalk; o.bits[std::size_t(b.twin)].twin=e.stalk; } }
    // To the weight the genes ask for.
    // The trunk is as large beside the limbs as the genes of both say. What is neither organ, bone nor fat in it is muscle: no place in a body lies idle, so more gut is less muscle.
    const auto weighs=[&](int from, int to, bool rest) { double sum=0; for (int i=from;i<to;++i) { const auto& b=o.bits[std::size_t(i)]; const double free=(1-b.q-b.muscle-b.fat-b.air)*kFleshKg; sum+=kPi*b.w*b.h*b.L*(rest ? free : b.q*denseHard(b.mineral)+b.muscle*kMuscleKg+b.fat*kFatKg+free); } return sum; };
    { const double has=weighs(0,S,true), idle=1-(w.inside.all()+viscera::kLining)*weighs(0,o.n,false)/std::max(has,1e-30); if (idle>0) for (int i=0;i<S;++i) { auto& b=o.bits[std::size_t(i)]; b.muscle+=(1-b.q-b.muscle-b.fat-b.air)*idle; } }
    double unit=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; unit+=kPi*b.w*b.h*b.L*(b.q*denseHard(b.mineral)+b.muscle*kMuscleKg+b.fat*kFatKg+(1-b.q-b.muscle-b.fat-b.air)*kFleshKg); }
    const double k=power(w.kg/unit,1./3); o.kg=0; o.L=k; o.low=1e18; o.high=-1e18; o.wide=0; o.area=0; o.sheets=0; o.centre={}; double ends=0;
    for (int i=0;i<o.n;++i) {
        auto& b=o.bits[std::size_t(i)]; b.a=b.a*k; b.b=b.b*k; b.L*=k; b.w*=k; b.h*=k; b.sheet*=k; const double v=kPi*b.w*b.h*b.L; b.hardKg=v*b.q*denseHard(b.mineral); b.muscleKg=v*b.muscle*kMuscleKg; b.fatKg=v*b.fat*kFatKg;
        b.kg=b.hardKg+b.muscleKg+b.fatKg+v*(1-b.q-b.muscle-b.fat-b.air)*kFleshKg+b.sheet*b.L*sheetThick(b.L+b.sheet,w.chitin)*kFleshKg; o.kg+=b.kg; o.centre=o.centre+(b.a+b.b)*(.5*b.kg); o.area+=2*kPi*mean(b.w,b.h)*b.L+2*b.sheet*b.L; o.sheets+=b.sheet*b.L; if (i<S) { const double end=kPi*b.w*b.h; o.area+=i ? std::fabs(end-ends) : end; ends=end; if (i==S-1) o.area+=end; }
        const double r=std::sqrt(b.side.y*b.side.y*b.w*b.w+b.up.y*b.up.y*b.h*b.h), rx=std::sqrt(b.side.x*b.side.x*b.w*b.w+b.up.x*b.up.x*b.h*b.h); o.low=std::min(o.low,std::min(b.a.y,b.b.y)-r); o.high=std::max(o.high,std::max(b.a.y,b.b.y)+r); o.wide=std::max(o.wide,2*(std::max(std::fabs(b.a.x),std::fabs(b.b.x))+rx)); }
    o.centre=o.centre*(1/o.kg); for (int i=0;i<o.limbCount;++i) o.limbs[std::size_t(i)].length*=k;
    for (int i=0;i<o.eyeCount;++i) { auto& e=o.eyes[std::size_t(i)]; const auto& b=o.bits[std::size_t(e.row)]; e.radius=w.eye*.45*std::min(b.w,b.h); }
}

} // namespace aiverse::genesis::embryo

#pragma once
// GENESIS, how a plant grows out of a spore. Genes in, axes out. The twin of Embryo.h, whose dice, bytes and net of genes it shares. No tree, leaf, trunk or cactus is
// named here, and none is asked for.
//
// A plant is an axis that grows at its tip and buds sideways; the buds are axes that do the same. One small net of genes reads, at every axis, how many forks lie
// below it, whether it is a last one, how high on its parent it sits and whether it is in the ground, and answers how long, how dense, how green and how flat it is.
//
// What follows from that and is not written anywhere:
//   leaf          a last axis that is flat and green. The first plants had none: leaves came of webbed side branches (telomes: Zimmermann 1952; Beerling et al. 2001)
//   tree, bush    a long bare first axis with buds near its top, or a short one with buds from the ground
//   grass, rosette  an axis of no length with long flat buds
//   column, ball  an axis that is green itself, thick and full of water, with no buds or few
//
// Only + - * / and square roots, and DetMath.h: the same genes give the same plant on every machine. SI units.
#include "Embryo.h"

namespace aiverse::genesis::sprout {
using embryo::Dice; using embryo::power; using embryo::soft; using embryo::tens; using embryo::upTo; using soma::kPi;

/// Genes of the whole plant; what they mean is in Whole.
enum Gene : int { gTall, gForks, gStout, gHollow, gRoots, gDeep, gSeed, gWing, gFruit, gShow, gHardy, gDrop, gPump, gNight, gPoison, gLean, gOnce, gFix, gReserve, gWax, gThrift, wholeGenes };
// GIVEN(reads): five things a cell can read and nine it can do; by a net whose own parts multiply and are lost.
enum Reads : int { rForks, rLast, rHigh, rBelow, rOne, reads };
enum Does : int { dLong, dMany, dAngle, dRows, dWeb, dThick, dDense, dStore, dGreen, does };
inline constexpr int kMid=4, kIn=wholeGenes, kOut=kIn+int(reads)*kMid, kStraight=kOut+kMid*int(does), kGenes=kStraight+int(reads)*int(does);
inline int direct(int read, int act) { return kStraight+read*int(does)+act; }

/// One byte a gene. 0 does nothing.
struct Genome {
    std::array<std::int8_t,kGenes> g{};
    double whole(int k) const { return g[std::size_t(k)]/127.; }
    friend bool operator==(const Genome& a, const Genome& b) { return a.g==b.g; }
};
inline std::string text(const Genome& g) { static const char* k="0123456789abcdef"; std::string s; for (auto v:g.g) { const auto u=std::uint8_t(v); s+=k[u>>4]; s+=k[u&15]; } return s; }
inline bool read(const std::string& s, Genome& g) {
    if (s.size()!=std::size_t(kGenes)*2) return false;
    const auto digit=[](char c) { return c>='0' && c<='9' ? c-'0' : c>='a' && c<='f' ? c-'a'+10 : -1; };
    for (std::size_t i=0;i<g.g.size();++i) { const int a=digit(s[2*i]), b=digit(s[2*i+1]); if (a<0 || b<0) return false; g.g[i]=std::int8_t(std::uint8_t(a*16+b)); }
    return true;
}
/// A child differs from its parent in a few genes: mostly a little, seldom a lot. The same odds as embryo::child.
inline Genome child(const Genome& of, Dice& d) {
    Genome o=of; const double few=d.roll()*d.roll(); const int n=1+int(few*8);
    for (int i=0;i<n;++i) {
        const double which=d.roll(); int k; if (which<.45) k=d.pick(wholeGenes); else if (which<.8) k=kStraight+d.pick(int(reads)*int(does)); else k=kIn+d.pick(kStraight-kIn);
        const double step=d.roll()<.12 ? 70 : 14, to=o.g[std::size_t(k)]+d.bell()*step; o.g[std::size_t(k)]=std::int8_t(std::clamp(int(std::floor(to+.5)),-127,127)); }
    // Now and then the whole order of buds is laid down once more, or once less, as whole parts of a body are doubled and lost.
    if (d.roll()<.03) { auto& v=o.g[std::size_t(gForks)]; v=std::int8_t(std::clamp(int(v)+(d.roll()<.5 ? 22 : -22),0,127)); }
    // What a body does not use, nothing keeps in order: the genes of buds wear away while there are no buds, and those of blades while there is no blade.
    const auto fades=[&](int k) { auto& v=o.g[std::size_t(k)]; v=std::int8_t(v/2); };
    if (o.whole(gForks)*5.999<1) { for (int d=0;d<does;++d) { fades(direct(rForks,d)); fades(direct(rHigh,d)); } double web=0; for (int r:{int(rLast),int(rOne)}) web+=o.g[std::size_t(direct(r,dWeb))]; if (web<=0) for (int r:{int(rLast),int(rOne)}) for (int d:{int(dMany),int(dAngle),int(dRows),int(dWeb),int(dThick)}) fades(direct(r,d)); }
    return o;
}

/// The genes of the whole, as sizes and shares.
struct Whole {
    double tall, stout, hollow, roots, deep, seed, wing, fruit, show, hardy, pump, night, poison, lean, fix, reserve, wax, thrift; int forks; bool drops, once;
    explicit Whole(const Genome& g) {
        const auto w=[&](int k) { return g.whole(k); }; const auto share=[&](int k) { return std::max(0.,w(k)); };      // share: a gene of nought leaves the thing out
        tall=tens(-.35+2.65*w(gTall));                 // m, of the first axis when it is grown
        forks=std::clamp(int(std::floor(share(gForks)*5.999)),0,5);      // how many times axes bud: 0 a bare thread
        stout=tens(.12+1.2*w(gStout));                  // how many times the stiffness it needs not to bend away under its own weight, by the radius
        hollow=.95*share(gHollow);                      // radius of the pith over that of the axis
        roots=tens(-1.15+1.1*w(gRoots));                // kg of fine roots for a m2 of green
        deep=tens(-.4+1.4*w(gDeep));                    // m
        seed=std::max(1e-9,tens(-5.5+4.5*w(gSeed)));                   // kg
        wing=share(gWing); fruit=2*share(gFruit); show=.5*share(gShow);     // over the mass of the seed; show: share of all that goes into seeds
        hardy=share(gHardy); drops=w(gDrop)>0; pump=std::min(1.,2*share(gPump)); night=std::min(1.,2*share(gNight)); poison=.3*share(gPoison);
        lean=share(gLean); once=w(gOnce)>.15; fix=share(gFix); reserve=share(gReserve); wax=share(gWax); thrift=tens(w(gThrift)); }
};

/// One sort of axis, as it is on a grown plant.
struct Axis {
    double length=0, many=0, all=0;                // m; on one parent; on the whole plant
    double angle=0;                                // from the way its parent grows, radians
    double rows=0;                                 // 0 all round its parent .. 1 in two rows, one plane
    double wide=0, thick=0;                        // m, of the flat green part; 0: a round one
    double dense=0, store=0, green=0;              // dry kg/m3; share of the inside that holds water to spare; grams of nitrogen a m2 of green
};
inline constexpr int kForks=5, kHeights=3;
/// A grown plant in short: enough to reckon its life from. Geometry for the eye is made out of the same numbers.
struct Plan {
    int forks=0; Axis stem, root; std::array<Axis,kForks> axis{};       // axis[k]: what buds from an axis with k forks below it; the last is what ends everything
    std::array<Axis,kHeights> bough{};              // the first buds at the foot, the middle and the top of the stem
    double flat=0, round=0;                          // m2 of green: flat ends, one side; stems, half of their skin (for a radius of 1 m, times the radius)
    const Axis& last() const { return forks ? axis[std::size_t(forks-1)] : stem; }
};

namespace detail {
struct Net {
    std::array<std::array<double,reads>,kMid> in{}; std::array<std::array<double,does>,kMid> out{}; std::array<std::array<double,does>,reads> straight{};
    explicit Net(const Genome& g) {
        for (int m=0;m<kMid;++m) for (int r=0;r<reads;++r) in[std::size_t(m)][std::size_t(r)]=3*g.g[std::size_t(kIn+m*int(reads)+r)]/127.;
        for (int m=0;m<kMid;++m) for (int d=0;d<does;++d) out[std::size_t(m)][std::size_t(d)]=1.5*g.g[std::size_t(kOut+m*int(does)+d)]/127.;
        for (int r=0;r<reads;++r) for (int d=0;d<does;++d) straight[std::size_t(r)][std::size_t(d)]=g.g[std::size_t(direct(r,d))]/127.; }
    std::array<double,does> operator()(const std::array<double,reads>& x) const {
        std::array<double,does> o{}; for (int m=0;m<kMid;++m) { double s=0; for (int r=0;r<reads;++r) s+=in[std::size_t(m)][std::size_t(r)]*x[std::size_t(r)]; s=soft(s); for (int d=0;d<does;++d) o[std::size_t(d)]+=s*out[std::size_t(m)][std::size_t(d)]; }
        for (int r=0;r<reads;++r) for (int d=0;d<does;++d) o[std::size_t(d)]+=x[std::size_t(r)]*straight[std::size_t(r)][std::size_t(d)];
        return o; }
};
/// parent: length of what it grows from.
inline Axis axis(const std::array<double,does>& o, double parent) {
    Axis a; a.length=parent*std::clamp(tens(-.45+1.3*o[dLong]),.0005,60.); a.many=std::clamp(tens(.55+1.1*o[dMany]),1.,80.); a.angle=std::clamp(.9+1.1*o[dAngle],.05,2.4); a.rows=std::clamp(2*o[dRows],0.,1.);
    a.wide=std::min(1.6,1.5*std::max(0.,o[dWeb]))*a.length; a.thick=std::max(6e-5,std::min(std::clamp(tens(-3.6+1.2*o[dThick]),6e-5,.08),.5*a.length)); a.dense=std::clamp(tens(2.45+.65*o[dDense]),40.,1250.); a.store=std::clamp(o[dStore],0.,.9); a.green=6*std::clamp(o[dGreen],0.,1.); return a; }
}

inline Plan plan(const Genome& g, const Whole& w) {
    const detail::Net net(g); Plan p; p.forks=w.forks; const double n=std::max(1,w.forks);
    p.stem=detail::axis(net({0,w.forks ? 0. : 1.,0,0,1}),w.tall); p.stem.length=w.tall; p.stem.many=p.stem.all=1; p.root=detail::axis(net({0,0,0,1,1}),w.deep);
    if (!w.forks && p.stem.wide>p.stem.thick) {      // a body of one axis can be flat itself: a blade that sits on the ground or stands on it, as the first ones of wet edges and of the sea did
        Axis blade=p.stem; blade.many=blade.all=1; p.forks=1; p.axis[0]=blade; for (auto& b:p.bough) { b=blade; b.many=1./kHeights; } p.stem.length*=.02; p.stem.wide=p.stem.green=0; p.flat=.75*blade.length*blade.wide; return p; }
    double all=1, parent=w.tall;
    for (int k=0;k<w.forks;++k) {
        const bool last=k==w.forks-1; auto& a=p.axis[std::size_t(k)];
        if (k==0) { Axis mean; for (int h=0;h<kHeights;++h) { auto& b=p.bough[std::size_t(h)]; b=detail::axis(net({1/n,last ? 1. : 0.,double(h-1),0,1}),parent); b.many/=kHeights; }
            double sum=0; for (const auto& b:p.bough) sum+=b.many; for (const auto& b:p.bough) { const double q=b.many/sum; mean.length+=q*b.length; mean.angle+=q*b.angle; mean.rows+=q*b.rows; mean.wide+=q*b.wide; mean.thick+=q*b.thick; mean.dense+=q*b.dense; mean.store+=q*b.store; mean.green+=q*b.green; } mean.many=sum; a=mean; }
        else a=detail::axis(net({(k+1)/n,last ? 1. : 0.,0,0,1}),parent);
        all*=a.many; a.all=all; parent=a.length; }
    for (int k=0;k<w.forks;++k) { const auto adds=[&](const Axis& a, double all) { if (a.green>.05) p.flat+=all*a.length*std::max(.75*a.wide,a.thick); }; if (w.forks==1) for (const auto& b:p.bough) adds(b,b.many); else adds(p.axis[std::size_t(k)],p.axis[std::size_t(k)].all); }      // a blade fills three quarters of its box
    if (p.stem.green>.05) p.round=.5*2*kPi*p.stem.length;
    return p;
}

} // namespace aiverse::genesis::sprout

#pragma once
// Icebergs as solid bodies: a shape grown from a number, afloat as deep as its weight takes it, and a mesh of any fineness.
// No renderer. Metres; y=0 is the still sea, x the long way of the berg. The same number always gives the same berg, and a
// finer mesh of it only adds.
//
// Kinds are those of the International Ice Patrol: tabular and blocky bergs, wedges, domes, pinnacles, dry docks (here with an
// arch left standing), and bits, the pieces that broke off: growlers under 5 m, bergy bits under 15 m.
//
//   IcebergShape berg(kind, seed, length);      // finds the water line: the weight of the ice against that of the sea, and that it stands upright
//   berg.solid<F>(places, step)                 // below zero inside, about metres
//   IcebergMesh m=meshIceberg(berg, step);      // closed, above and below the water; or a part of it inside a box
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace genesis::planet {

enum class Berg : std::uint8_t { Tabular, Blocky, Wedge, Dome, Pinnacle, Arch, Bit };
inline constexpr int kBergs=7;

/// What a berg grows from: kind and length are drawn from the hash of its place. Tables come off ice shelves, the rest off glaciers.
struct BergSeed { Berg kind=Berg::Blocky; std::uint32_t seed=1; double length=80; };
inline double bergPart(std::uint32_t hash, std::uint32_t salt) { std::uint32_t h=(hash^salt)*0x9E3779B1u; h^=h>>15; h*=0x85EBCA77u; h^=h>>13; h*=0xC2B2AE3Du; h^=h>>16; return double(h>>8)/16777216.0; }
inline BergSeed bergOf(std::uint32_t hash, double length, bool shelves) {
    BergSeed b{Berg::Bit,hash,length}; if (length<15) return b;
    if (shelves && bergPart(hash,23)<(length>120 ? .75 : .35)) { b.kind=Berg::Tabular; return b; }
    constexpr Berg rest[]={Berg::Blocky,Berg::Wedge,Berg::Dome,Berg::Pinnacle,Berg::Pinnacle,Berg::Wedge,Berg::Arch,Berg::Dome};
    b.kind=rest[std::min(7,int(bergPart(hash,37)*8))]; if (b.kind==Berg::Arch && length<40) b.kind=Berg::Pinnacle;
    return b;
}

/// Bergs stand in cells of the planet's cube, one or none in each: three sizes of cells, the small ones for the many small pieces
/// (lengths fall off as a power law, Tournadre et al. 2016).
struct BergCells { double side, share, least, most; };       // metres of a cell, how many of them hold a berg, lengths
/// The fourth are the great ones: tables that break off the ice shelves, kilometres long and as thick as the shelf was, and in the
/// north, where glaciers calve into fjords, far smaller ones.
inline constexpr int kBergSizes=4;
inline constexpr BergCells kBergCells[kBergSizes]={{3600,.34,90,600},{900,.30,15,110},{110,.16,2,14},{24000,.42,1000,7000}};
inline constexpr double kBergTable=260, kBergTall=460;        // metres from keel to top: no shelf is thicker where it breaks, no other berg taller
struct BergPlace { BergSeed seed; Vec up; double turn=0, chance=0; };     // direction from the planet's centre; way of its x axis from the east; chance: the berg is there while the sea allows more than this; they drift in fields, so whole groups of cells are full or empty
inline int bergLevel(const BergCells& c, double radius) { return std::clamp(int(std::lround(std::log2(radius*kPi/2/c.side))),0,24); }
/// The berg a number stands for in cells of one size.
inline BergSeed bergBy(std::uint32_t h, int size, bool shelves) {
    const auto& c=kBergCells[size]; const double u=bergPart(h,3);
    BergSeed b=bergOf(h,c.least*std::pow(c.most/c.least,std::pow(u,1.7))*(size==3 && !shelves ? .18 : 1),shelves);
    if (size==3) b.kind=shelves ? Berg::Tabular : b.kind==Berg::Arch || b.kind==Berg::Pinnacle ? Berg::Blocky : b.kind;
    return b;
}
/// A closed-form answer: the same cell always holds the same berg. shelves: what breaks off here comes from ice shelves.
inline BergPlace bergAt(int size, const Tile& cell, std::uint32_t planet, bool shelves) {
    std::uint32_t h=(planet+std::uint32_t(size)*7919u)*0x9E3779B1u; for (const std::uint32_t v:{std::uint32_t(cell.face),std::uint32_t(cell.x),std::uint32_t(cell.y)}) { h=(h^v)*0x85EBCA77u; h^=h>>13; }
    h*=0xC2B2AE3Du; h^=h>>16;
    std::uint32_t g=(planet+977u)*0x9E3779B1u; const int up=std::max(0,cell.level-3); for (const std::uint32_t v:{std::uint32_t(cell.face*8+size),std::uint32_t(cell.x>>(cell.level-up)),std::uint32_t(cell.y>>(cell.level-up))}) { g=(g^v)*0x85EBCA77u; g^=g>>13; }
    const bool alone=size==0 || size==3; const double field=alone ? 1 : bergPart(g,13), thin=alone ? 1 : field<.35 ? 6 : field<.7 ? 1.2 : .45;
    return {bergBy(h,size,shelves),cell.at(.15+.7*bergPart(h,5),.15+.7*bergPart(h,7)),bergPart(h,9)*2*kPi,bergPart(h,11)*thin};
}

class IcebergShape : Lattice {
    static constexpr std::array<std::uint32_t,3> kNoCell{};
public:
    IcebergShape(Berg kind, std::uint32_t seed, double length) : kind_(kind), seed_(seed), half_(length/2) {
        std::uint32_t at=0; const auto r=[&] { std::uint32_t h=(seed_+(++at)*0x9E3779B1u)*0x85EBCA77u; h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return double(h>>8)/16777216.0; };
        const auto span=[&](double a, double b) { return a+(b-a)*r(); };
        wide_=span(.55,.85); const bool flat=kind==Berg::Tabular; sharp_=std::min(1.,300/half_);
        tall_=flat ? std::min(span(.42,.60),kBergTable/half_) : kind==Berg::Blocky ? span(.75,1.0) : kind==Berg::Wedge ? span(.95,1.2) : kind==Berg::Dome ? span(.85,1.05) : kind==Berg::Bit ? span(.7,1.1) : span(1.15,1.5);
        tall_=std::min(tall_,kBergTall/half_); round_=kind==Berg::Dome ? .30*sharp_ : kind==Berg::Bit ? .16 : .035*sharp_;
        sides_=7+int(r()*4); for (int i=0;i<sides_;++i) { const double a=(i+span(-.32,.32))*2*kPi/sides_, c=std::cos(a), s=std::sin(a); side_[std::size_t(i)]={c,s,std::hypot(c,s*wide_)*span(.86,1.04),span(-.05,.16)*(flat ? .3 : 1)}; }
        spires_=kind==Berg::Pinnacle ? 3+int(r()*3) : kind==Berg::Arch ? 2 : 0;
        for (int i=0;i<spires_;++i) { const double u=spires_>1 ? i/double(spires_-1)*2-1 : 0; spire_[std::size_t(i)]={u*span(.40,.62),span(-.25,.25)*wide_,kind==Berg::Arch ? span(.86,1) : i==spires_/2 ? 1 : span(.55,.92),span(.9,1.5),span(.75,1.5)}; }
        lean_={span(.25,.55),span(-.2,.2)}; if (r()<.5) lean_[0]=-lean_[0];
        scars_=flat ? 3 : 2+int(r()*3); for (int i=0;i<scars_;++i) { const double a=span(0,2*kPi), R=span(.35,1.1), bite=span(.05,.16), y=span(.55,1.15); scar_[std::size_t(i)]={std::cos(a)*(1+R-bite),y,std::sin(a)*(wide_+R-bite),R}; }
        gate_={span(-.10,.10),span(.17,.23),span(.16,.26),span(-.35,.35)};
        shift_={span(100,900),span(100,900),span(100,900)};
        // Afloat: from the volume under each level. The notch of the waves moves with the water line, so a few rounds; a berg that would roll over is made lower.
        water_=tall_*.86; for (int round=0;round<14;++round) { const double was=water_; const bool stands=float_(); if (!stands && round<11) { tall_*=.90; water_*=.90; continue; } if (std::fabs(was-water_)*half_<.02+.002*half_) break; }
    }

    Berg kind() const { return kind_; }
    std::uint32_t seed() const { return seed_; }
    double length() const { return 2*half_; }
    double top() const { return (tall_*1.12-water_)*half_+1; }          // nothing of it is higher,
    double bottom() const { return -water_*half_*1.06-1; }              // deeper
    double reach() const { return half_*1.32+1; }                       // or farther out
    double volume() const { return volume_; }                           // m3
    double sunk() const { return sunk_; }                               // share of the volume under water
    double steady() const { return steady_; }                           // metacentric height over the length: above zero it stands upright
    static constexpr double weight(Berg k) { return k==Berg::Tabular ? .855 : .885; }      // of the ice against the sea water: tables carry light firn

    /// Below zero inside. Waves of its surface shorter than two steps are left out.
    template<class F> F solid(const Vec3<F>& P, double step) const {
        const F k(1/half_); F f=body(Vec3<F>{P.x*k,P.y*k+F(water_),P.z*k})*F(half_);
        const F reach(half_*.16+.5); if (!any(planet::size(f)<reach)) return f;
        return f+relief(P,f,step);
    }

    struct Look { float snow, blue, light; };       // shares of snow and of clear old ice, -1..1 hollows and crests
    /// What lies on the surface at eight places. up: the y of its normal.
    void look(const Vec3<Real>& P, const Real& up, double step, Look* out) const {
        const Real none(0), unit(1), y=P.y; const Vec3<Real> q=moved(P);
        const Real slow=wave(q,std::max(half_*.35,2.),step,5)*Real(.6)+wave(q,std::max(half_*.09,.8),step,6)*Real(.4), fine=wave(q,.7,step,7);
        const Real dry=smooth(.2,1.6,y+slow);
        Real snow=smooth(.30,.72,up+slow*Real(.25)+fine*Real(.10))*dry;
        // Bands of clear blue ice: meltwater that froze in old cracks. They run through the whole body.
        Real blue(0); for (int i=0;i<3;++i) { const auto& b=vein(i); const Real d=(P.x*Real(b[0])+P.y*Real(b[1])+P.z*Real(b[2]))*Real(1/half_)-Real(b[3])+slow*Real(.10); const Real w(std::max(b[4],step*.6/half_)); blue=most(blue,exp2(least(d*d/(w*w),Real(30))*Real(-1.44))*Real(std::min(1.,b[4]*half_/step*1.6))); }
        blue=clamp01(blue+smooth(3.5,-.5,y)*Real(.45)+smooth(0.,-6,y)*Real(.35)+slow*Real(.25));        // washed ice near the water has lost its bubbles
        const Real hollow=hollows(P,step);
        for (int i=0;i<kLanes;++i) out[i]={snow[i],blue[i]*(1-snow[i]),std::clamp(hollow[i],-1.f,1.f)};
        (void)unit; (void)none;
    }

private:
    Berg kind_; std::uint32_t seed_; double half_, sharp_=1, wide_=.7, tall_=1, round_=.03, water_=.8, volume_=0, sunk_=0, steady_=0;
    int sides_=0, spires_=0, scars_=0;
    std::array<std::array<double,4>,10> side_{};    // direction, distance, how far it leans in with height
    std::array<std::array<double,5>,6> spire_{};    // place, height, steepness along and across
    std::array<double,2> lean_{};
    std::array<std::array<double,4>,6> scar_{};     // where pieces broke off: balls cut out of the body
    std::array<double,4> gate_{};                   // of the arch: place, half width, height over the water, turn
    std::array<double,3> shift_{};

    std::array<double,5> vein(int i) const {
        const auto r=[&](std::uint32_t s) { std::uint32_t h=(seed_^(s*0x27D4EB2Fu))*0x85EBCA77u; h^=h>>14; h*=0xC2B2AE3Du; h^=h>>15; return double(h>>8)/16777216.0; };
        const std::uint32_t s=std::uint32_t(i)*7u+101u; const double a=r(s)*2*kPi, t=(r(s+1)-.5)*1.6; return {std::cos(a)*std::cos(t),std::sin(t),std::sin(a)*std::cos(t),(r(s+2)-.5)*1.1,(.15+1.1*r(s+3)*r(s+3))/half_};
    }
    template<class F> static F soften(const F& a, const F& b, double k) { const F h=most(F(k)-planet::size(a-b),F(0)); return most(a,b)+h*h*F(.25/k); }     // the greater of two, with a round edge

    /// The body without its relief, in halves of the length; y counts from the keel, about.
    template<class F> F body(Vec3<F> p) const {
        // The long edge of a great table broke along rifts: bays and capes, not seven straight walls. Edges and slopes are metres, not shares of its length.
        if (sharp_<1) { const Vec3<F> q=p; std::uint32_t id=seed_*13u+5u; for (double l=.62;l>.08;l*=.45,id+=2) { const Vec3<F> at{q.x*F(1/l),F(.37),q.z*F(1/l)}; const F k((1-sharp_)*l*.30); p.x+=noise<false>(kNoCell,at,id).v*k; p.z+=noise<false>(kNoCell,at,id+1).v*k; } }
        const F unit(1), none(0), w(water_), depth=clamp((w-p.y)*F(1/std::max(water_,.05)),none,F(1.4));
        // Under the water it is wider, then it narrows to the keel.
        const F girth=unit+F((kind_==Berg::Tabular ? .03 : .13)*sharp_)*smooth(0,.22,depth)-F((kind_==Berg::Tabular ? .10 : .52)*sharp_)*depth*depth*depth, high=most(p.y-w,none);
        F f(-9); for (int i=0;i<sides_;++i) { const auto& s=side_[std::size_t(i)]; f=soften(f,p.x*F(s[0])+p.z*F(s[1])+high*F(s[3])-F(s[2])*girth,round_); }
        F top(tall_);
        switch (kind_) {
            case Berg::Wedge: top=F(tall_*.86)+p.x*F(lean_[0]*sharp_)+p.z*F(lean_[1]*.6*sharp_); top=least(top,F(tall_*1.05)); break;
            case Berg::Dome: { const F d=(p.x*p.x+p.z*p.z*F(1/(wide_*wide_)))*F(.42); top=F(tall_)*(unit-d); break; }
            case Berg::Blocky: top=F(tall_)+(p.x*F(lean_[0])+p.z*F(lean_[1]))*F(.22*sharp_); break;
            case Berg::Bit: top=F(tall_)+(p.x*F(lean_[0])+p.z*F(lean_[1]))*F(.6); break;
            case Berg::Pinnacle: case Berg::Arch: {
                top=F(water_-.06); for (int i=0;i<spires_;++i) { const auto& s=spire_[std::size_t(i)]; const F a=(p.x-F(s[0]))*F(s[3]), b=(p.z-F(s[1]))*F(s[4]), d=root(a*a+b*b+F(.0009)); top=soften(top,F(water_)+(F(tall_-water_)*F(s[2]))*(unit-d*F(kind_==Berg::Arch ? 1.35 : 1.75))*F(kind_==Berg::Arch ? 1.25 : 1.35),.05); }
                if (kind_==Berg::Arch) { const F span=smooth(.75,.45,planet::size(p.x))*smooth(.50,.20,planet::size(p.z-F(.5)*(F(spire_[0][1])+F(spire_[1][1])))); top=most(top,F(water_+(tall_-water_)*.74)*span+(unit-span)*F(water_-.06)); }
                break; }
            default: break;
        }
        const double slope=kind_==Berg::Pinnacle ? .55 : kind_==Berg::Arch ? .62 : 1; f=soften(f,(p.y-top)*F(slope),std::max(round_,.02*sharp_));
        f=soften(f,-p.y+F(.10*sharp_*sharp_)*(p.x*F(lean_[1])+p.z*F(lean_[0])),.08*sharp_);
        for (int i=0;i<scars_;++i) { const auto& s=scar_[std::size_t(i)]; const F x=p.x-F(s[0]), y=p.y-F(water_+(tall_-water_)*s[1]), z=p.z-F(s[2]); f=soften(f,F(s[3])-root(x*x+y*y+z*z),.015*sharp_); }
        if (kind_==Berg::Arch) { const double c=std::cos(gate_[3]), s=std::sin(gate_[3]), high=(tall_-water_)*.36; const F a=((p.x-F(gate_[0]))*F(c)+p.z*F(s))*F(1/gate_[1]), b=(p.y-F(water_-.02))*F(1/std::max(high,.05)); f=soften(f,(unit-root(a*a+b*b*smooth(-9,-8.99,b)+F(1e-6)))*F(std::min(gate_[1],high)*.8),.03); }
        // The waves cut a notch at the water line; below it stands the ram.
        const double n=std::min(2.2/half_,.05); const F t=(p.y-w)*F(1/n); return f+exp2(least(t*t,F(40))*F(-1.2))*F(n*.55);
    }

    template<class F> Vec3<F> moved(const Vec3<F>& P) const { return {P.x+F(shift_[0]),P.y+F(shift_[1]),P.z+F(shift_[2])}; }
    template<class F> static F wave(const Vec3<F>& q, double l, double step, std::uint32_t s) { const double w=ramp(2,4,l/step); return w<=0 ? F(0) : noise<false>(kNoCell,turned(int(s%3u),q)*F(1/l),s).v*F(w); }

    /// Hollows and ridges of the surface, metres; more is less ice.
    template<class F> F relief(const Vec3<F>& P, const F& f, double step) const {
        const F none(0), unit(1), y=P.y, wet=smooth(.8,-1.2,y), dry=unit-wet; const Vec3<F> q=moved(P); const double soft=kind_==Berg::Dome ? .55 : 1; F o(0);
        const F shells=kind_==Berg::Tabular ? unit-F(.72)*smooth(tall_-.075*sharp_,tall_-.02*sharp_,y*F(1/half_)+F(water_)) : unit;      // the snow on a table is nearly even
        // Broken ice is a set of shells: smooth hollows with sharp edges between them, large to small.
        const double first=half_*.50; std::uint32_t id=seed_*31u+7u;
        for (double l=first;l>.04;l*=.5,++id) { const double w=ramp(2,4,l/step); if (w<=0) break; const F n=noise<false>(kNoCell,turned(int(id%3u),q)*F(1/l),id).v; const double a=std::min(l,kBergTable)*(l>first*.3 ? .055 : l>1 ? .075 : .045)*w; const F shell=root(n*n+F(.0016))-F(.24); o+=F(a*soft)*shells*mix(shell*F(1.5),n*F(.55),wet*F(l>2 ? .8 : .35)); }
        // The numbers of the noises are the same at every step: were they counted on from the hollows, a part twice as fine would get other runnels, and holes would open between the parts.
        id=seed_*31u+40u;
        // Meltwater runs down the walls, waves of the sea lick them; both only where it is not flat.
        if (any(dry>none)) for (double l=std::min(6.,half_*.2);l>.12;l*=.40) { const double w=ramp(2,4,l/step); if (w<=0) break; const F n=noise<false>(kNoCell,Vec3<F>{q.x*F(1/l),q.y*F(.10/l),q.z*F(1/l)},id++).v; o+=F(l*.10*w*soft)*planet::size(n)*dry; }
        id=seed_*31u+60u;
        if (kind_==Berg::Tabular || kind_==Berg::Blocky) for (double l=3.2;l>.3;l*=.45) { const double w=ramp(2,4,l/step); if (w<=0) break; const F n=noise<false>(kNoCell,Vec3<F>{q.x*F(.035/l),(q.y+q.x*F(.02))*F(1/l),q.z*F(.035/l)},id++).v; o+=F(l*.07*w)*n*dry; }     // years of snow
        // Cracks from the top down: here a hair, there wide enough to fall into, here and there closed.
        if (half_>12) for (int i=0;i<3;++i) {
            const double l=half_*(i==0 ? .9 : i==1 ? .42 : .2), wide=i==0 ? .55 : i==1 ? .30 : .16; const F at(1/l), bend=noise<false>(kNoCell,q*F(9/half_),seed_+61u).v*F(.10);
            const F n=noise<false>(kNoCell,Vec3<F>{q.x*at,q.y*F(.18/l),q.z*at},seed_*5u+91u+unsigned(i)).v+bend, open=smooth(-.10,.45,noise<false>(kNoCell,q*F(2.3/l),seed_*5u+97u+unsigned(i)).v);
            if (!any(open>none)) continue;
            const F d=n*F(l*.55), w=most(F(wide)*(F(.4)+F(1.3)*open),F(step*.9)); o+=exp2(least(d*d/(w*w),F(30))*F(-1.44))*open*F(std::min(half_*.06,4.*wide+.8))*(F(wide)/most(F(wide),F(step*.9)))*smooth(-2,4,y);
        }
        return o*smooth(half_*.16+.5,half_*.10+.2,planet::size(f));
    }
    Real hollows(const Vec3<Real>& P, double step) const {
        Real o(0); const auto q=moved(P); std::uint32_t id=seed_*31u+7u; for (double l=half_*.50;l>.04;l*=.5,++id) { const double w=ramp(2,4,l/step); if (w<=0) break; if (l>6) continue; const Real n=noise<false>(kNoCell,turned(int(id%3u),q)*Real(1/l),id).v; o+=(Real(.22)-planet::size(n))*Real(w*.6); } return o;
    }

    /// Finds the water line for the present height. False: it would roll over.
    bool float_() {
        constexpr int n=40; const double h=2.6/n, v=std::min(h,sharp_<1 ? (tall_*1.15+.1)/48 : h);     // a great table is a thin sheet: its layers are finer than its cells
         std::array<double,64> layer{}, ax{}, az{}, xx{}, zz{}; const int rows=std::min(63,int(std::ceil((tall_*1.15+.1)/v))+1); const double step=h*half_, layerM=v*half_;
        for (int j=0;j<rows;++j) for (int k=0;k<n;++k) for (int i=0;i<n;i+=kLanes) {
            Vec3<Real> P; for (int l=0;l<kLanes;++l) { P.x[l]=float((-1.3+(i+l+.5)*h)*half_); P.y[l]=float(((j+.5)*v-.05-water_)*half_); P.z[l]=float((-1.3+(k+.5)*h)*half_); }
            const Real f=solid(P,step); for (int l=0;l<kLanes;++l) { const double in=std::clamp(.5-double(f[l])/layerM,0.,1.), x=-1.3+(i+l+.5)*h, z=-1.3+(k+.5)*h; const auto r=std::size_t(j); layer[r]+=in; ax[r]+=in*x; az[r]+=in*z; xx[r]+=in*x*x; zz[r]+=in*z*z; }
        }
        double all=0, high=0; for (int j=0;j<rows;++j) { const auto r=std::size_t(j); all+=layer[r]; high+=layer[r]*((j+.5)*v-.05); }
        volume_=all*step*step*layerM; if (all<=0) return true;
        const double want=all*weight(kind_); double sum=0, moment=0; int j=0; for (;j<rows && sum+layer[std::size_t(j)]<want;++j) { sum+=layer[std::size_t(j)]; moment+=layer[std::size_t(j)]*((j+.5)*v-.05); }
        const auto r=std::size_t(std::min(j,rows-1)); const double part=layer[r]>0 ? (want-sum)/layer[r] : 0; moment+=layer[r]*part*((j+.5*part)*v-.05); water_=(j+part)*v-.05; sunk_=weight(kind_);
        const double A=std::max(layer[r],1e-9), I=std::min(xx[r]-ax[r]*ax[r]/A,zz[r]-az[r]*az[r]/A); steady_=(I/want/v-(high/all-moment/want))/2;      // I of the water plane over the volume it carries, less the way from the centre of the sunk part up to the centre of all
        return steady_>.004;
    }
};

struct IcebergVertex { float place[3], normal[3]; IcebergShape::Look look; };
struct IcebergMesh { std::vector<IcebergVertex> points; std::vector<std::uint32_t> index; };

/// The surface inside a box of whole cells of `step` metres, from `from` to `to`; places are metres. Cells stand on multiples of
/// the step, so boxes side by side fit together. (Surface nets: a point in every cell the surface goes through.)
template<class Shape> IcebergMesh meshIceberg(const Shape& berg, double step, std::array<int,3> from, std::array<int,3> to) {
    IcebergMesh m; constexpr int B=8; const std::array<int,3> n{to[0]-from[0]+2,to[1]-from[1]+2,to[2]-from[2]+2}, b{(n[0]+B-1)/B,(n[1]+B-1)/B,(n[2]+B-1)/B};
    if (n[0]<3 || n[1]<3 || n[2]<3) return m;
    const std::size_t sx=std::size_t(b[0]*B), sy=std::size_t(b[1]*B), sz=std::size_t(b[2]*B); std::vector<float> f(sx*sy*sz,1e9f); const auto at=[&](int i, int j, int k) -> float& { return f[(std::size_t(k)*sy+std::size_t(j))*sx+std::size_t(i)]; };
    // Blocks far from the surface keep one number: the sign is all that counts there.
    const double half=B*step*.5, far=half*1.7321*1.35+berg.length()*.012+.6+step;
    for (int k=0;k<b[2];++k) for (int j=0;j<b[1];++j) for (int i=0;i<b[0];i+=1) {
        const Vec3<Real> c{Real((from[0]+i*B)*step+half),Real((from[1]+j*B)*step+half),Real((from[2]+k*B)*step+half)}; const float d=berg.solid(c,std::max(step,B*step*.5))[0];
        for (int z=0;z<B;++z) for (int y=0;y<B;++y) { float* row=&at(i*B,j*B+y,k*B+z); if (std::fabs(d)>far) { for (int x=0;x<B;++x) row[x]=d; continue; }
            Vec3<Real> P; for (int x=0;x<B;++x) P.x[x]=float((from[0]+i*B+x)*step); P.y=Real((from[1]+j*B+y)*step); P.z=Real((from[2]+k*B+z)*step); const Real v=berg.solid(P,step); for (int x=0;x<B;++x) row[x]=v[x]; }
    }
    std::vector<std::uint32_t> name(sx*sy*2,~0u); const auto number=[&](int i, int j, int k) -> std::uint32_t& { return name[(std::size_t(k&1)*sy+std::size_t(j))*sx+std::size_t(i)]; };
    for (int k=0;k<n[2]-1;++k) for (int j=0;j<n[1]-1;++j) for (int i=0;i<n[0]-1;++i) {
        float v[8]; int in=0; for (int c=0;c<8;++c) { v[c]=at(i+(c&1),j+((c>>1)&1),k+(c>>2)); in|=(v[c]<0)<<c; }
        number(i,j,k)=~0u; if (in==0 || in==255) continue;
        double s[3]{}; int many=0; for (int a=0;a<3;++a) for (int c=0;c<8;++c) if (!(c>>a&1) && ((in>>c&1)!=(in>>(c|1<<a)&1))) { const double t=double(v[c])/(double(v[c])-double(v[c|1<<a])); for (int q=0;q<3;++q) s[q]+=q==a ? t : double(c>>q&1); ++many; }
        IcebergVertex p{}; const int id[3]={i,j,k}; double g[3]; for (int q=0;q<3;++q) p.place[q]=float((from[std::size_t(q)]+id[q]+s[q]/many)*step);
        for (int a=0;a<3;++a) { g[a]=0; for (int c=0;c<8;++c) if (!(c>>a&1)) { double w=1; for (int q=0;q<3;++q) if (q!=a) w*=c>>q&1 ? s[q]/many : 1-s[q]/many; g[a]+=(double(v[c|1<<a])-double(v[c]))*w; } }
        const double l=1/std::max(std::sqrt(g[0]*g[0]+g[1]*g[1]+g[2]*g[2]),1e-12); for (int a=0;a<3;++a) p.normal[a]=float(g[a]*l);
        number(i,j,k)=std::uint32_t(m.points.size()); m.points.push_back(p);
        // A face around every edge of the grid that the surface crosses.
        for (int a=0;a<3;++a) { const int u=(a+1)%3, w=(a+2)%3; if (id[u]==0 || id[w]==0 || ((in&1)!=0)==((in>>(1<<a)&1)!=0)) continue;
            const auto near=[&](int du, int dw) { int q[3]={i,j,k}; q[u]-=du; q[w]-=dw; return number(q[0],q[1],q[2]); };
            const std::uint32_t A=near(0,0), C=near(1,0), D=near(1,1), E=near(0,1); if (A==~0u || C==~0u || D==~0u || E==~0u) continue;
            if (in&1) m.index.insert(m.index.end(),{A,C,D,A,D,E}); else m.index.insert(m.index.end(),{A,D,C,A,E,D}); }
    }
    for (std::size_t i=0;i<m.points.size();i+=kLanes) { Vec3<Real> P; Real up; IcebergShape::Look look[kLanes]; for (int l=0;l<kLanes;++l) { const auto& p=m.points[std::min(i+std::size_t(l),m.points.size()-1)]; P.x[l]=p.place[0]; P.y[l]=p.place[1]; P.z[l]=p.place[2]; up[l]=p.normal[1]; } berg.look(P,up,step,look); for (std::size_t l=0;l<kLanes && i+l<m.points.size();++l) m.points[i+l].look=look[l]; }
    return m;
}
inline IcebergMesh meshIceberg(const IcebergShape& berg, double step) {
    const int r=int(std::ceil(berg.reach()/step))+2; return meshIceberg(berg,step,{-r,int(std::floor(berg.bottom()/step))-2,-r},{r,int(std::ceil(berg.top()/step))+2,r});
}

/// A berg by parts, for a viewer: a cube around all of it, halved again and again towards the eye. A part has kBergPart cells to a side.
inline constexpr int kBergPart=24;
struct BergPart { BergSeed berg; int level=0, x=0, y=0, z=0; };        // x, y, z of 0..2^level
inline constexpr int kBergLevels=15;                                   // no finer than this
/// A part as the four numbers of a tile, the only thing a worker is asked by; size and shelves: as bergAt() was asked.
inline Tile bergTile(const BergPart& p, int size, bool shelves) { return {size|int(shelves)<<2,p.level|p.x<<5,std::int32_t(p.berg.seed),p.y|p.z<<15}; }
inline BergPart bergPartOf(const Tile& t) { return {bergBy(std::uint32_t(t.x),t.face&3,t.face>>2&1),t.level&31,t.level>>5,t.y&32767,t.y>>15}; }
inline double bergHalf(double length) { return length*.8+1; }           // of the cube around the middle of its water line
inline double bergStep(double length, int level) { return 2*bergHalf(length)/kBergPart*std::ldexp(1.0,-level); }
struct BergPoint { float place[3]; std::int8_t normal[4]; std::uint8_t look[4]; };      // metres from the middle of the part; snow, blue, light
struct BergMesh { std::vector<BergPoint> points; std::vector<std::uint16_t> index; };
/// It reaches a cell over its borders: a neighbour twice as coarse leaves no crack.
inline BergMesh meshPart(const IcebergShape& shape, const BergPart& p) {
    const double step=bergStep(shape.length(),p.level); const int first=-(kBergPart/2)*(1<<p.level); const std::array<int,3> from{first+p.x*kBergPart-1,first+p.y*kBergPart-1,first+p.z*kBergPart-1};
    const auto m=meshIceberg(shape,step,from,{from[0]+kBergPart+2,from[1]+kBergPart+2,from[2]+kBergPart+2}); BergMesh out; if (m.points.size()>65535) return out;
    out.points.reserve(m.points.size()); out.index.assign(m.index.begin(),m.index.end());
    for (const auto& v:m.points) {
        BergPoint q{}; for (int a=0;a<3;++a) { q.place[a]=float(double(v.place[a])-(from[std::size_t(a)]+1+kBergPart/2)*step); q.normal[a]=std::int8_t(std::lround(double(v.normal[a])*127)); }
        const auto byte=[](float x) { return std::uint8_t(std::lround(std::clamp(x,0.f,1.f)*255)); }; q.look[0]=byte(v.look.snow); q.look[1]=byte(v.look.blue); q.look[2]=byte(v.look.light*.5f+.5f); out.points.push_back(q);
    }
    return out;
}

/// Bytes for a layer: the number of points, the points, then the indices. Empty: no ice in that part.
inline void growBerg(const Tile& t, std::vector<std::uint8_t>& out) {
    static thread_local std::vector<IcebergShape> made; const auto p=bergPartOf(t);       // to work out how one floats takes as long as a part of it
    auto i=std::find_if(made.begin(),made.end(),[&](const auto& s) { return s.seed()==p.berg.seed && s.length()==p.berg.length; });
    if (i==made.end()) { if (made.size()>=24) made.erase(made.begin()); made.emplace_back(p.berg.kind,p.berg.seed,p.berg.length); i=made.end()-1; }
    const auto m=meshPart(*i,p); if (m.index.empty()) return;
    const std::uint32_t n=std::uint32_t(m.points.size()); out.resize(4+n*sizeof(BergPoint)+m.index.size()*2);
    std::memcpy(out.data(),&n,4); std::memcpy(out.data()+4,m.points.data(),n*sizeof(BergPoint)); std::memcpy(out.data()+4+n*sizeof(BergPoint),m.index.data(),m.index.size()*2);
}

} // namespace genesis::planet

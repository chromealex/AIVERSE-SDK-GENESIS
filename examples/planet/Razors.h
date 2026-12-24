#pragma once
// A planet of set lava broken into ridges with edges like knives (Orthros, docs/alien-systems.md): black crests one behind another, sheer on one side, flat
// tongues of old lava and ash between them, passes through which one can walk. No renderer.
//
// "razors": height of the greatest ridges, metres, among the numbers of a planet; the ground below gives its wide relief, this all of the colour.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <memory>

namespace genesis::planet {

class Razors final : public Surface {
public:
    /// A place kept level for what is built there: metres of its plate, then as many again until the ridges stand whole.
    struct Yard { Vec at{}; double flat=0, wide=0, up=0; };
    Razors(std::unique_ptr<Surface> land, double tall, std::uint32_t seed) : land_(std::move(land)), R_(land_->radius()), tall_(tall), seed_(seed) {}
    /// To be called before the first tile.
    void level(Vec at, double flat, double wide) { at=normalize(at); std::array<Vec,8> all; all.fill(at); yard_={at,flat,wide,0}; yard_.up=kKept*land_->height(at,60)+at_(all,60,false).up.v[0]; }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec d, double step) const override { std::array<Vec,8> all; all.fill(d); std::array<double,8> h; heights(all,step,h); return h[0]; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h); const Field f=at_(d,step); for (std::size_t i=0;i<8;++i) h[i]=laid(kKept*h[i]+f.up.v[i],f.yard.v[i]);
    }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        land_->fill(t,n,height,cover);
        const int w=n+3, count=w*w; const double step=t.side(R_)/n;
        for (int i=0;i<count;i+=kLanes) {
            const int m=std::min(kLanes,count-i); std::array<Vec,8> d;
            for (int k=0;k<kLanes;++k) { const int a=i+std::min(k,m-1); d[std::size_t(k)]=t.at(double(a%w-1)/n,double(a/w-1)/n); }
            const Field f=at_(d,step);
            for (int k=0;k<m;++k) {
                height[i+k]=laid(kKept*height[i+k]+f.up.v[k],f.yard.v[k]); Cover& c=cover[i+k]; const double high=f.crest.v[k], ash=f.ash.v[k]*(1-high), rust=f.rust.v[k];
                // Reflectance: fresh basalt, its old skin gone brown, ash in the hollows.
                static constexpr double black[3]={.030,.027,.026}, brown[3]={.088,.056,.038}, grey[3]={.170,.138,.108};
                for (int e=0;e<3;++e) { double v=black[e]+(brown[e]-black[e])*rust; v+=(grey[e]-v)*ash; c.color[e]=c.stone[e]=byte(std::sqrt(v)); }
                c.grass=c.trees=c.wet=c.snow=c.ice=0; c.sand=byte(ash*.75); c.soil=byte(ash*.15); c.rock=byte(1-ash*.9); c.lava=byte((1-ash)*(1-high*.7));
            }
        }
    }

private:
    static constexpr double kKept=.55;
    struct Field { Exact up{0.}, crest{0.}, ash{0.}, rust{0.}, yard{0.}; };
    std::unique_ptr<Surface> land_;
    double R_, tall_; std::uint32_t seed_; Yard yard_;

    static std::uint8_t byte(double v) { return std::uint8_t(std::lround(std::clamp(v,0.,1.)*255)); }
    static Exact wave(int k, const Vec3<Exact>& p, double size, std::uint32_t seed) { return Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed); }
    static double seen(double L, double step) { return Lattice::ramp(2.2,5.2,L/step); }
    double laid(double h, double yard) const { return h+(yard_.up-h)*yard; }

    static Exact abs_(Exact a) { for (auto& v:a.v) v=std::abs(v); return a; }
    /// Noise of flat faces, -1 to 1: straight between the corners of a lattice cut into tetrahedra, whole everywhere, with an edge wherever two faces meet.
    static Exact facets(int k, const Vec3<Exact>& at, double size, std::uint32_t seed) {
        const auto q=Lattice::turned(k,at)*Exact(1/size); Exact out;
        for (std::size_t i=0;i<8;++i) {
            const double x[3]={q.x.v[i],q.y.v[i],q.z.v[i]}; double w[3]; std::uint32_t c[3]; for (int a=0;a<3;++a) { const double f=std::floor(x[a]); w[a]=x[a]-f; c[a]=std::uint32_t(std::int64_t(f)); }
            int o[3]={0,1,2}; if (w[o[0]]<w[o[1]]) std::swap(o[0],o[1]); if (w[o[1]]<w[o[2]]) std::swap(o[1],o[2]); if (w[o[0]]<w[o[1]]) std::swap(o[0],o[1]);
            const auto corner=[&] { return double(Lattice::hash(c[0],c[1],c[2],seed)&0xffffu)*(2./65535)-1; };
            double v=corner()*(1-w[o[0]]); for (int a=0;a<3;++a) { ++c[o[a]]; v+=corner()*(w[o[a]]-(a<2 ? w[o[a+1]] : 0.)); } out.v[i]=v;
        }
        return out;
    }

    Field at_(const std::array<Vec,8>& d, double step, bool yards=true) const {
        Field f; Vec3<Exact> p; for (std::size_t k=0;k<8;++k) { p.x.v[k]=d[k].x*R_; p.y.v[k]=d[k].y*R_; p.z.v[k]=d[k].z*R_; }
        // Lands one sees from orbit, black where the lava is young and pale where ash has gathered; in them, where ridges stand close and where the lava lies open.
        const Exact land=wave(1,p,2700000,seed_+3)*Exact(.95)+wave(2,p,880000,seed_+4)*Exact(.55)+wave(0,p,310000,seed_+5)*Exact(.35);
        const Exact range=wave(0,p,260000,seed_+1)*Exact(.55)+wave(1,p,61000,seed_+2)*Exact(.5)-land*Exact(.12), wild=smooth(-.38,.22,range);
        // The ridges: four sizes, each rising mostly from what the wider ones have lifted.
        constexpr int kRidges=4; static constexpr double part[kRidges]={1,.52,.27,.13}; Exact up(0.), crest(0.), over=wild; double L=6800;
        for (int s=0;s<kRidges;++s, L*=.43) {
            const double see=seen(L*.5,step); if (see<=0) break;
            // Bent by a wider wave and broken by facets, so that no crest runs smoothly for long.
            const Exact slip=wave((s+1)%3,p,L*2.3,seed_+11+unsigned(s))*Exact(L*.5)+facets(s%3,p,L*.31,seed_+15+unsigned(s))*Exact(L*.075*seen(L*.31,step));
            const Vec3<Exact> q{p.x+slip,p.y-slip*Exact(.6),p.z+slip*Exact(.45)}; const Exact n=wave(s%3,q,L,seed_+21+unsigned(s)); Exact r;
            // A mesh cannot carry an edge between two of its points, it would turn it into a row of teeth: there the crest is blunter and the sheer side leans.
            const double blunt=1.6*step/L, sheer=2.3+2.4*seen(L*.11,step);
            // The crest is an edge: straight up to it from one side, a slab that leans on the other. Both sides meet at the same height.
            for (std::size_t k=0;k<8;++k) { const double v=n.v[k], a=(std::sqrt(v*v+blunt*blunt)-blunt)*(v>0 ? 2.1 : sheer), e=std::max(1-a,0.); r.v[k]=e*(.45+.55*e); }
            up+=r*over*Exact(tall_*part[s]*see); crest=crest+r*over*Exact(see*.8)-crest*r*over*Exact(see*.8); over=clamp01(over*(Exact(.45)+r*Exact(.75)));
        }
        // The rock itself: plates and splinters, flat faces with edges between them, as steep near by as from afar; the open lava has them low, as broken slabs.
        { const Exact rough=clamp01(Exact(.16)*(Exact(1.)+wild)+crest*Exact(1.1)); double l=430; for (int s=0;s<9;++s, l*=.47) { const double see=seen(l*.6,step); if (see<=0) break; const Exact n=facets(s%3,p,l,seed_+61+unsigned(s)); up+=(n+abs_(n)*Exact(.5))*rough*Exact(l*.36*see); } }
        // Wrinkles and shallow steps of the old flows on the open ground.
        if (const double see=seen(260,step); see>0) up+=smooth(-.1,.12,wave(1,p,520,seed_+41)+wave(2,p,140,seed_+42)*Exact(.35))*(Exact(1.)-crest)*Exact(4.5*see);
        f.up=up; f.crest=smooth(.10,.42,crest);
        const Exact spots=wave(2,p,9000,seed_+51)*Exact(.5)+wave(0,p,2100,seed_+52)*Exact(.45*seen(2100,step))+wave(1,p,330,seed_+53)*Exact(.35*seen(330,step))+wave(2,p,41,seed_+54)*Exact(.22*seen(41,step));
        f.ash=smooth(-.02,.42,spots+land*Exact(1.05)-crest*Exact(1.1)-Exact(.13)); f.rust=smooth(-.25,.60,land*Exact(.55)+wave(0,p,33000,seed_+55)*Exact(.6)+wave(1,p,760,seed_+56)*Exact(.4*seen(760,step))+crest*Exact(.12));
        if (yards && yard_.flat>0) for (std::size_t k=0;k<8;++k) { const double off=length(d[k]-yard_.at)*R_; f.yard.v[k]=1-Lattice::ramp(yard_.flat,yard_.flat+yard_.wide,off); }
        return f;
    }
};
} // namespace genesis::planet

#pragma once
// Blades of ice (penitentes): a Surface over the ground of a cold planet. Where air is thin and dry and the sun of noon stands high, ice goes
// to vapour without melting: hollows gather light and deepen, the walls between them stay as rows of blades that run from east to west and
// lean to the noon sun. On the Earth they are metres tall (Andes; Claudin et al. 2015, doi 10.1103/PhysRevE.92.033015), on Pluto some 500 m
// (Moores et al. 2017, doi 10.1038/nature20779). Here they stand in three sizes, each in the hollows of the larger. The sizes are drawn, not
// computed. No renderer here.
//
// "blades": [metres from row to row, height in metres] of the largest, among the numbers of a planet; nothing is there without it.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace genesis::planet {

class Blades final : public Surface {
public:
    Blades(std::unique_ptr<Surface> land, double apart, double tall, std::uint32_t seed) : land_(std::move(land)), R_(land_->radius()), seed_(seed) {
        size_[0]={apart,tall}; size_[1]={apart/11.3,tall/8.2}; size_[2]={apart/121,tall/76};
    }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec d, double step) const override { std::array<Vec,8> all; all.fill(d); return land_->height(d,step)+at(all,step).up.v[0]; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h); const Exact up=at(d,step).up; for (std::size_t i=0;i<8;++i) h[i]+=up.v[i];
    }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        land_->fill(t,n,height,cover);
        const int w=n+3, count=w*w; const double step=t.side(R_)/n;
        for (int i=0;i<count;i+=kLanes) {
            const int m=std::min(kLanes,count-i); std::array<Vec,8> d;
            for (int k=0;k<kLanes;++k) { const int a=i+std::min(k,m-1); d[std::size_t(k)]=t.at(double(a%w-1)/n,double(a/w-1)/n); }
            const Field f=at(d,step);
            for (int k=0;k<m;++k) {
                const double own=f.own.v[k]; const double was=height[i+k]; height[i+k]+=f.up.v[k]; if (own<=.004) continue;
                // Old snow on the crests, clear blue ice where the hollows cut deep, and the dust of dry ages in level beds between.
                const double top=f.crest.v[k], bed=height[i+k]*.031+.6*std::sin(was*.0021), band=ease((std::sin(bed*6.283)*.6+std::sin(bed*2.31+1)*.5-.55)/.3)*.42*ease((60-step)/50);
                static constexpr double firn[3]={.84,.82,.78}, clear[3]={.20,.45,.58}, dust[3]={.44,.27,.17};
                Cover& c=cover[i+k];
                for (int e=0;e<3;++e) {
                    const double ice=clear[e]+(firn[e]-clear[e])*top, all=ice+(dust[e]-ice)*band, old=c.color[e]/255.;
                    c.color[e]=byte(std::sqrt(old*old+(all-old*old)*own));
                }
                const auto to=[&](std::uint8_t& a, double b) { a=byte(a/255.+(b-a/255.)*own); };
                to(c.snow,top*(1-band)); to(c.ice,(1-top)*(1-band)); to(c.rock,0); to(c.sand,0); to(c.soil,band*.6);
            }
        }
    }

private:
    struct Size { double apart, tall; };
    struct Field { Exact up{0.}, own{0.}, crest{0.}; };      // metres over the land; share of the place under blades; 1 on a crest, 0 in a hollow
    std::unique_ptr<Surface> land_;
    double R_; std::uint32_t seed_; std::array<Size,3> size_;

    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static std::uint8_t byte(double v) { return std::uint8_t(std::lround(std::clamp(v,0.,1.)*255)); }
    static Exact wave(int k, const Vec3<Exact>& p, double size, std::uint32_t seed) { return Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed); }

    Field at(const std::array<Vec,8>& d, double step) const {
        Field f; Vec3<Exact> p; Exact north, noon;
        for (std::size_t k=0;k<8;++k) {
            p.x.v[k]=d[k].x*R_; p.y.v[k]=d[k].y*R_; p.z.v[k]=d[k].z*R_;
            north.v[k]=std::asin(std::clamp(d[k].y,-1.,1.))*R_; noon.v[k]=ease((.86-std::fabs(d[k].y))/.30);      // too low a sun carves nothing
        }
        // Fields hundreds of kilometres wide with open ice between them.
        f.own=smooth(-.10,.16,wave(0,p,520000,seed_+1)+wave(1,p,130000,seed_+2)*Exact(.6)+wave(2,p,31000,seed_+3)*Exact(.35)+noon*Exact(.5)-Exact(.42))*noon;
        Exact rest(1.), crest(0.), weight(0.);
        for (std::size_t s=0;s<3;++s) {
            const double L=size_[s].apart, seen=ease((L/step-2.2)/3); const auto seed=seed_+unsigned(s)*19u;
            if (seen<=0) break;
            const Exact y=north+wave(0,p,L*5.3,seed+5)*Exact(L*1.5)+wave(1,p,L*1.7,seed+6)*Exact(L*.42)+wave(2,p,L*.55,seed+7)*Exact(L*.09);
            const Exact cut=wave(2,p,L*.95,seed+8)*Exact(.9)+wave(0,p,L*.40,seed+9)*Exact(.5);      // rows are broken into single blades
            Exact wall;
            for (std::size_t k=0;k<8;++k) {
                const double u=y.v[k]/L, i=std::floor(u), t=u-i, lean=.5-.34*d[k].y;          // the crest leans to the noon sun
                wall.v[k]=std::pow(t<lean ? t/lean : (1-t)/(1-lean),2.5);
            }
            const Exact high=wall*(Exact(.22)+smooth(-.40,.42,cut)*Exact(.78));
            f.up+=high*rest*f.own*Exact(size_[s].tall*seen);
            crest+=smooth(.04,.55,high)*Exact(seen*(1.2-s*.25)); weight+=Exact(seen*(1.2-s*.25));
            rest*=Exact(1.)-smooth(.35,.85,wall)*Exact(.8);          // small ones do not stand on the edges of the great
        }
        if (weight.v[0]>0) f.crest=crest*Exact(1/weight.v[0]); else f.crest=Exact(.55);
        return f;
    }
};
} // namespace genesis::planet

#pragma once
// A planet under one glacier (Mann, docs/film-planets.md): folded grey ice from pole to pole with bands of ash, holes fallen into it and heaps of cloud that froze
// and stand on it. It is what one sees from orbit and on the way down; close by the field of world/RimeField.h takes over. No renderer.
//
// "glacier": true among the numbers of a planet; the ground below gives its large relief, the glacier all of the colour.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <memory>

namespace genesis::planet {

class Glacier final : public Surface {
public:
    Glacier(std::unique_ptr<Surface> land, std::uint32_t seed) : land_(std::move(land)), R_(land_->radius()), seed_(seed) {}
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec d, double step) const override { std::array<Vec,8> all; all.fill(d); return kKept*land_->height(d,step)+at(all,step).up.v[0]; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h); const Exact up=at(d,step).up; for (std::size_t i=0;i<8;++i) h[i]=kKept*h[i]+up.v[i];
    }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        land_->fill(t,n,height,cover);
        const int w=n+3, count=w*w; const double step=t.side(R_)/n;
        for (int i=0;i<count;i+=kLanes) {
            const int m=std::min(kLanes,count-i); std::array<Vec,8> d;
            for (int k=0;k<kLanes;++k) { const int a=i+std::min(k,m-1); d[std::size_t(k)]=t.at(double(a%w-1)/n,double(a/w-1)/n); }
            const Field f=at(d,step);
            for (int k=0;k<m;++k) {
                height[i+k]=kKept*height[i+k]+f.up.v[k]; Cover& c=cover[i+k]; const double ash=f.ash.v[k], pit=f.pit.v[k], heap=f.heap.v[k], light=f.light.v[k], crease=f.crease.v[k];
                // Reflectance: ice with dust in it, bare blue ice, ash, the mouth of a hole, rime.
                static constexpr double dull[3]={.135,.150,.156}, pale[3]={.40,.415,.41}, dark[3]={.036,.039,.042}, hole[3]={.016,.036,.046}, rime[3]={.60,.58,.54};
                for (int e=0;e<3;++e) { double v=dull[e]+(pale[e]-dull[e])*light; v+=(dark[e]-v)*ash; v+=(hole[e]-v)*pit; v+=(rime[e]*(.72+.28*light)*(1-.6*crease)-v)*heap; c.color[e]=byte(std::sqrt(v)); }
                c.sand=c.soil=c.grass=c.trees=c.wet=c.lava=0; c.rock=byte(ash*.35); c.snow=byte(heap*.8); c.ice=byte((1-heap)*(1-ash)*.55);
            }
        }
    }

private:
    static constexpr double kKept=.45;      // the ice has filled the valleys of the land
    struct Field { Exact up{0.}, ash{0.}, pit{0.}, heap{0.}, light{.5}, crease{0.}; };
    std::unique_ptr<Surface> land_;
    double R_; std::uint32_t seed_;

    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static std::uint8_t byte(double v) { return std::uint8_t(std::lround(std::clamp(v,0.,1.)*255)); }
    static Exact wave(int k, const Vec3<Exact>& p, double size, std::uint32_t seed) { return Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed); }
    // How much of a shape L metres long a mesh of `step` can show.
    static double seen(double L, double step) { return ease((L/step-2.2)/3); }

    Field at(const std::array<Vec,8>& d, double step) const {
        Field f; Vec3<Exact> p; for (std::size_t k=0;k<8;++k) { p.x.v[k]=d[k].x*R_; p.y.v[k]=d[k].y*R_; p.z.v[k]=d[k].z*R_; }
        // Ice flows in tongues: folds and the ash between them follow one another across the flow, drawn out along it, and are bent by the land.
        const Exact far=wave(0,p,1900000,seed_+1), bend=wave(1,p,460000,seed_+2)*Exact(230000)+wave(2,p,120000,seed_+3)*Exact(52000)+wave(0,p,31000,seed_+4)*Exact(11000);
        Exact fold(0.), ash(0.), weight(0.); static constexpr double size[4]={148000,23000,3700,560}, tall[4]={0,190,55,14};
        for (std::size_t s=0;s<4;++s) {
            const double L=size[s], see=seen(L*.5,step); if (see<=0) break;
            Exact bent=bend; if (s>0) bent+=wave(1,p,L*3.1,seed_+11+unsigned(s))*Exact(L*2.1); if (s>1) bent+=wave(2,p,L*.9,seed_+17+unsigned(s))*Exact(L*.35);
            const Exact strong=smooth(-.45,.40,wave(int(s)%3,p,L*7,seed_+23+unsigned(s))+far*Exact(.4)); Exact hump, band;
            for (std::size_t k=0;k<8;++k) { const double u=(p.y.v[k]*.80+p.x.v[k]*.45*(s%2 ? 1 : -1)+p.z.v[k]*.38+bent.v[k])/L, a=std::fabs(u-std::floor(u)-.5)*2; hump.v[k]=std::sqrt(std::max(1-a*a,0.)); band.v[k]=std::pow(a,s==0 ? 2.2 : 4.5); }
            const Exact part(see); fold+=hump*strong*Exact(tall[s]*see); const Exact one=band*strong*part*Exact(s==0 ? .55 : .85); ash=ash+one-ash*one; weight+=part*strong*hump*Exact(.25);
        }
        // Creases between the humps, running into one another as in a crumpled cloth: deep, narrow and full of dirt.
        static constexpr double wide[3]={5200,1150,260}, deep[3]={75,34,11}; Exact crease(0.);
        for (std::size_t s=0;s<3;++s) {
            const double L=wide[s], see=seen(L*.45,step); if (see<=0) break;
            Vec3<Exact> q=p; const Exact slip=wave(2,p,L*2.4,seed_+61+unsigned(s))*Exact(L*1.1); q.x+=slip; q.z=q.z-slip; const Exact n1=wave(int(s)%3,q,L,seed_+65+unsigned(s)), n2=wave((int(s)+1)%3,q,L*.62,seed_+71+unsigned(s));
            Exact cut; for (std::size_t k=0;k<8;++k) { const double a=1-std::min(std::fabs(n1.v[k])*3.2,1.), b=1-std::min(std::fabs(n2.v[k])*3.6,1.); cut.v[k]=std::max(a*a*a,.7*b*b*b); }
            fold+=cut*Exact(-deep[s]*see); const Exact one=cut*Exact(.88*see); crease=crease+one-crease*one;
        }
        const Exact patch=smooth(-.35,.55,wave(2,p,88000,seed_+31)+wave(0,p,19000,seed_+32)*Exact(.6)+wave(1,p,4300,seed_+33)*Exact(.35*seen(4300,step)));
        ash=ash*(Exact(.30)+patch*Exact(.70)); ash=ash+(patch*Exact(.30)); ash=ash+crease-ash*crease; ash=clamp01(ash); f.crease=crease; f.light=clamp01(Exact(.10)+weight*Exact(1.2)+(Exact(1.)-patch)*Exact(.55)-crease*Exact(.3)); f.up=fold;
        // Holes: from afar only that the ice is darker there.
        if (const double see=seen(330,step); see>0) { f.pit=smooth(.36,.46,wave(0,p,300,seed_+41)+wave(1,p,130,seed_+42)*Exact(.25*seen(130,step)))*Exact(see); f.up+=f.pit*Exact(-95.); }
        // Heaps of frozen cloud: steep sides, flat backs, in droves with open ice between them.
        const Exact drove=wave(1,p,610000,seed_+51)*Exact(.55)+wave(2,p,170000,seed_+52)*Exact(.5), lump=wave(0,p,41000,seed_+53)*Exact(.85)+wave(1,p,12500,seed_+54)*Exact(.38*seen(12500,step))+wave(2,p,3300,seed_+55)*Exact(.16*seen(3300,step));
        const Exact over=drove+lump; f.heap=smooth(.30,.40,over); f.up+=smooth(.29,.48,over)*Exact(780.)+smooth(.5,1.1,over)*Exact(900.)+f.heap*wave(0,p,1500,seed_+56)*Exact(90*seen(1500,step));
        f.ash=ash; f.pit=f.pit*(Exact(1.)-f.heap); return f;
    }
};
} // namespace genesis::planet

#pragma once
// A planet under a sea one can wade through for hours: wide shoals knee-deep, worn flat by waves that never stop, of grey silt with low swells, banks and
// the ripples a current leaves, and between them hollows and channels tens of metres deep. globe.json says how deep both are: "shallowM", "deepM". Miller's planet of "Interstellar" (docs/film-planets.md);
// no known body is like it. No renderer here.
#include "Noise.h"
#include "Tile.h"
#include <memory>

namespace genesis::planet {

class Shoals final : public Surface {
public:
    /// land: tells the warmth of the place, nothing else of it is left. depth: of the shoals, deep: of the hollows, metres. silt: linear reflectance of the bed, dry.
    Shoals(std::unique_ptr<Surface> land, double depth, double deep, std::array<double,3> silt) : land_(std::move(land)), depth_(depth), deep_(std::max(deep-depth,0.)), silt_(silt), R_(land_->radius()) {}
    double radius() const override { return R_; }
    double sea() const override { return 0; }
    double water(Vec, double) const override { return 0; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double depth() const { return depth_; }
    double height(Vec d, double step) const override { std::array<Vec,kLanes> all; all.fill(normalize(d)); return form(all,step).height.v[0]; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        static_assert(kLanes==8); const Exact q=form(d,step).height; for (std::size_t i=0;i<8;++i) h[i]=q.v[i]; }
    void fill(const Tile& t, int n, double* height, Cover* cover) const override {
        const double step=t.side(R_)/n; const int w=n+3, count=w*w; std::array<Vec,kLanes> d;
        for (int k=0;k<count;k+=kLanes) {
            const int m=std::min(kLanes,count-k);
            for (int i=0;i<kLanes;++i) { const int e=k+std::min(i,m-1); d[std::size_t(i)]=t.at(double(e%w-1)/n,double(e/w-1)/n); }
            const Form f=form(d,step);
            for (int i=0;i<m;++i) {
                height[k+i]=f.height.v[i]; Cover& c=cover[k+i]; c={}; const double s=std::clamp(.5+.5*f.tone.v[i],0.,1.); c.sand=std::uint8_t(std::lround(150+90*s)); c.soil=std::uint8_t(255-c.sand); c.wet=255;
                for (std::size_t e=0;e<3;++e) c.color[e]=std::uint8_t(std::lround(std::sqrt(std::clamp(silt_[e]*(.80+.40*s)*(1-.6*f.low[std::size_t(i)]),0.,1.))*255));
            }
        }
    }

private:
    static constexpr double kShore=.08;
    struct Form { Exact height, tone; std::array<double,kLanes> low{}; };      // low: 1 at the bottom of a hollow, where the finest and darkest silt lies
    std::unique_ptr<Surface> land_; double depth_, deep_; std::array<double,3> silt_; double R_;
    static double keep(double size, double step) { return Lattice::ramp(1.6,4,size/step); }        // what this mesh can not show is left out
    Form form(const std::array<Vec,kLanes>& d, double step) const {
        Vec3<Exact> p; for (int k=0;k<kLanes;++k) { const Vec& e=d[std::size_t(k)]; p.x.v[k]=e.x*R_; p.y.v[k]=e.y*R_; p.z.v[k]=e.z*R_; }
        const auto part=[&](int k, double size, std::uint32_t seed, double much) { const double m=much*keep(size,step); return m>0 ? Lattice::bump(Lattice::turned(k,p)*Exact(1/size),seed)*Exact(m) : Exact(0.); };
        const Exact wide=part(0,41000,901u,.55)+part(1,6100,902u,.45), mid=part(2,830,903u,.5)+part(0,170,904u,.35), small=part(1,31,905u,.18)+part(2,7.3,906u,.10);
        // Ripples some decimetres apart, across the way of the waves: long along the meridians.
        Vec3<Exact> q=p; q.y=q.y*Exact(.22); const double fine=keep(.45,step); const Exact ripple=fine>0 ? Lattice::bump(q*Exact(1/.45),907u)*Exact(.035*fine) : Exact(0.);
        // Hollows: a third of the sea. What cuts them is as wide as the swells, so their shores wind.
        const Exact cut=part(1,310000,911u,.55)+part(0,38000,912u,.55)+part(2,5200,913u,.40)+part(1,700,914u,.16)+part(0,95,915u,.05);
        Form f; const Exact all=wide*Exact(.5)+mid*Exact(.6)+small; f.tone=wide+mid+small*Exact(1.5);
        for (int k=0;k<kLanes;++k) {
            const double low=std::clamp((cut.v[k]-kShore)/.42,0.,1.), hollow=low*low*(3-2*low);
            f.height.v[k]=std::min(-depth_*(1-.55*std::clamp(all.v[k],-1.,1.))+ripple.v[k],-.3*depth_)-deep_*hollow; f.tone.v[k]-=1.2*hollow; f.low[std::size_t(k)]=hollow;
        }
        return f;
    }
};
} // namespace genesis::planet

#pragma once
// The ground under a base on a moon (src/Lunar.h; examples/world/MoonBase.h draws what stands there): level places under what is built, ways pressed by many feet and
// hoops, the coiled furrow in which ore is combed out of the soil, banks thrown up round the landing places. Laid over the ground of the moon; the plan comes from the same
// numbers as the forms do. Metres: x to the east, z to the north of the middle of the base. No renderer.
#include "../../src/Lunar.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace genesis::planet {

class MoonGround final : public Surface {
public:
    using Base=aiverse::genesis::lunar::Base; using Kind=aiverse::genesis::nation::Kind;
    static constexpr double kEdge=14, kCoarse=60, kPit=30, kDeep=5, kTurn=5.2;     // the slope round a level place; no finer than this a step shows anything; the comb: how far out, how deep, metres from coil to coil
    struct Way { double ax, az, bx, bz; };
    static double bend(const Way& w, double t) { const double l=std::hypot(w.bx-w.ax,w.bz-w.az); return std::sin(t*kPi)*std::sin(t*l/41+w.ax)*std::min(l*.05,9.); }      // nobody walks along a ruler
    /// A place of a way: t from 0 to 1.
    static std::array<double,2> along(const Way& w, double t) { const double dx=w.bx-w.ax, dz=w.bz-w.az, l=std::max(std::hypot(dx,dz),1e-6), s=bend(w,t); return {w.ax+dx*t-dz/l*s,w.az+dz*t+dx/l*s}; }
    MoonGround(std::unique_ptr<Surface> land, const Base& b, double year) : land_(std::move(land)), R_(land_->radius()) {
        up_={b.site.dir.x,b.site.dir.y,b.site.dir.z}; up_=normalize(up_); east_=normalize(cross({0,1,0},up_)); north_=cross(up_,east_);
        for (const auto& p:b.plots) if (p.built<=year) { const double q=half(p.kind); beds_.push_back({p.x,p.z,q,0,p.kind}); reach_=std::max(reach_,std::hypot(p.x,p.z)+q+kEdge); }
        for (auto& q:beds_) { double sum=0; for (int a=0;a<8;++a) sum+=land_->height(at(q.x+q.r*.6*std::cos(a*kPi/4),q.z+q.r*.6*std::sin(a*kPi/4)),6); q.level=sum/8; }
        // What stands close round a great dome stands on its terrace, at most a step higher or lower: else one bed cuts into the next on a slope.
        for (auto& q:beds_) if (q.kind!=Kind::Dome && q.kind!=Kind::LandingPad && q.kind!=Kind::OreMine) for (const auto& d:beds_) if (d.kind==Kind::Dome && std::hypot(d.x-q.x,d.z-q.z)<d.r+q.r+6) q.level=std::clamp(q.level,d.level-.5,d.level+.5);
        for (const auto& w:b.ways) if (w.built<=year && !w.tunnel) { ways_.push_back({w.a.x,w.a.z,w.b.x,w.b.z}); reach_=std::max({reach_,std::hypot(w.a.x,w.a.z)+30,std::hypot(w.b.x,w.b.z)+30}); }
    }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec v, double step) const override { const Vec d=normalize(v); double x, z; const double h=land_->height(d,step); return plan(d,x,z) ? made(x,z,step,h,beds_,ways_).h : h; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { land_->heights(d,step,h); double x, z; for (std::size_t i=0;i<8;++i) if (plan(d[i],x,z)) h[i]=made(x,z,step,h[i],beds_,ways_).h; }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const double side=tile.side(R_), step=side/n; if (step>kCoarse) return; double x, z; const Vec mid=tile.at(.5,.5); const double far=length(mid-up_)*R_; if (far>reach_+side) return; if (!flat(mid,x,z)) return;
        std::vector<Bed> beds; std::vector<Way> ways; for (const auto& b:beds_) if (std::hypot(b.x-x,b.z-z)<side+b.r+kEdge) beds.push_back(b); for (const auto& w:ways_) if (off(w,x,z)<side+8) ways.push_back(w); if (beds.empty() && ways.empty()) return;
        const int w=n+3; for (int j=0;j<w;++j) for (int i=0;i<w;++i) { const auto k=std::size_t(j*w+i); if (!flat(normalize(tile.at(double(i-1)/n,double(j-1)/n)),x,z)) continue; const Made m=made(x,z,step,height[k],beds,ways); height[k]=m.h;
            if (cover) { auto& c=cover[k]; const double dim=(1-.52*m.trod)*(1-.40*m.baked)*(1+.22*m.fresh); for (auto& q:c.color) q=std::uint8_t(std::clamp(q*std::sqrt(dim),0.,255.)); if (m.trod>.4 || m.baked>.4) c.clear=255; } }
    }
    bool swept(Vec d, double r) const override { double x, z; if (r>.06 && plan(normalize(d),x,z)) { for (const auto& b:beds_) if (std::hypot(b.x-x,b.z-z)<b.r+3) return true; for (const auto& w:ways_) if (off(w,x,z)<3.6) return true; } return land_->swept(d,r); }
    Vec at(double x, double z) const { return normalize(up_*R_+east_*x+north_*z); }
private:
    struct Bed { double x, z, r, level; Kind kind; };
    struct Made { double h=0, trod=0, baked=0, fresh=0; };
    static double half(Kind k) { switch (k) { case Kind::Dome: return 17; case Kind::LandingPad: return 24; case Kind::SolarField: return 8; case Kind::OreMine: return kPit; case Kind::Refinery: return 15; case Kind::Reactor: return 11; case Kind::Mast: return 3; case Kind::Lander: return 7; case Kind::RoverPark: return 12; case Kind::IceMine: return 11; default: return 7.5; } }
    bool flat(Vec d, double& x, double& z) const { const double k=dot(d,up_); if (k<.9) return false; x=dot(d,east_)*R_/k; z=dot(d,north_)*R_/k; return true; }
    bool plan(Vec d, double& x, double& z) const { return flat(d,x,z) && x*x+z*z<reach_*reach_; }
    static double off(const Way& w, double x, double z) { const double dx=w.bx-w.ax, dz=w.bz-w.az, l=std::max(std::hypot(dx,dz),1e-6), t=std::clamp(((x-w.ax)*dx+(z-w.az)*dz)/(l*l),0.,1.), side=((x-w.ax)*-dz+(z-w.az)*dx)/l; const double px=w.ax+dx*t, pz=w.az+dz*t; return t>0 && t<1 ? std::fabs(side-bend(w,t)) : std::hypot(x-px,z-pz); }
    static double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    Made made(double x, double z, double step, double h, const std::vector<Bed>& beds, const std::vector<Way>& ways) const {
        Made o; double sum=0, all=0, open=1; for (const auto& b:beds) { const double d=std::hypot(b.x-x,b.z-z); if (d>=b.r+kEdge) continue; const double w=1-ease(b.r,b.r+kEdge,d); const double near=std::pow(w,8); sum+=near*b.level; all+=near; open*=1-w; if (b.kind!=Kind::SolarField && b.kind!=Kind::OreMine) o.trod=std::max(o.trod,.8*(1-ease(b.r*.7,b.r+6,d))); }
        o.h=all>0 ? h+(sum/all+(h-sum/all)*.04-h)*(1-open) : h;
        for (const auto& b:beds) { const double d=std::hypot(b.x-x,b.z-z); if (b.kind==Kind::LandingPad && d<b.r+kEdge) { o.h+=2.4*std::exp(-std::pow((d-b.r-3)/2.6,2)); o.baked=std::max(o.baked,1-ease(b.r-6,b.r+1,d)); o.fresh=std::max(o.fresh,std::exp(-std::pow((d-b.r-3)/3.5,2))*.8); }
            if (b.kind==Kind::OreMine && d<b.r+8 && step<4) { const double a=std::atan2(z-b.z,x-b.x), q=d/kTurn-a/(2*kPi), f=q-std::floor(q), in=1-ease(b.r-3,b.r+2,d); o.h+=in*(-kDeep*(1-d/b.r)*.55+(std::fabs(f-.5)*2-.55)*1.5*ease(4,1,step)); o.fresh=std::max(o.fresh,in*(.35+.65*f)); } }
        if (step<6) for (const auto& w:ways) { const double d=off(w,x,z); if (d>8) continue; const double on=1-ease(2.2,4.2,d), rut=std::exp(-std::pow((d-1.25)/.38,2))*ease(1.2,.3,step); o.h-=.12*on+.09*rut; o.h+=.12*std::exp(-std::pow((d-3.9)/.8,2)); o.trod=std::max(o.trod,on*(.72+.28*rut)); o.fresh=std::max(o.fresh,.5*std::exp(-std::pow((d-4.2)/1.1,2))); }
        return o;
    }
    std::unique_ptr<Surface> land_; double R_, reach_=0; Vec up_, east_, north_; std::vector<Bed> beds_; std::vector<Way> ways_;
};

/// The ground of a moon whose numbers tell of a base.
inline std::unique_ptr<Surface> settled(std::unique_ptr<Surface> land, const std::function<double(const char*)>& number) { const auto s=aiverse::genesis::lunar::stored(number,land->radius()); return std::make_unique<MoonGround>(std::move(land),aiverse::genesis::lunar::base(s.moon,s.told),s.told.year); }

} // namespace genesis::planet

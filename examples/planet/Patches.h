#pragma once
// Places where the ground of the Earth is known better than the open heights tell, or is not what the climate would make of it: docs/land-places.md.
// A patch changes heights and cover round one place and leaves the rest of the planet as it was, bit by bit. No renderer.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace genesis::planet {

/// A corner of an outline, metres east and north of the patch's own point.
struct Corner { double x, y; };

/// Signed distance to an outline, metres; below zero inside.
inline double beyond(std::span<const Corner> ring, double x, double y) {
    double best=1e300; bool in=false;
    for (std::size_t i=0, j=ring.size()-1;i<ring.size();j=i++) {
        const auto a=ring[j], b=ring[i]; const double ex=b.x-a.x, ey=b.y-a.y, t=std::clamp(((x-a.x)*ex+(y-a.y)*ey)/std::max(ex*ex+ey*ey,1e-9),0.,1.);
        best=std::min(best,std::hypot(x-a.x-ex*t,y-a.y-ey*t));
        if ((a.y>y)!=(b.y>y) && x<ex*(y-a.y)/ey+a.x) in=!in;
    }
    return in ? -best : best;
}

/// Smooth noise in metres, -1..1.
inline double cloud(double x, double y, double size, std::uint32_t seed) {
    x/=size; y/=size; const double i=std::floor(x), j=std::floor(y), a=x-i, b=y-j, u=a*a*(3-2*a), v=b*b*(3-2*b);
    const auto dot=[&](int p, int q) { std::uint32_t h=(std::uint32_t(std::int64_t(i)+p)*0x9E3779B1u)^(std::uint32_t(std::int64_t(j)+q)*0x85EBCA77u)^(seed*0xC2B2AE3Du); h=(h^(h>>15))*0x2C1B3C6Du; h=(h^(h>>12))*0x297A2D39u; return ((h^(h>>15))&0xffff)/32767.5-1; };
    return (dot(0,0)*(1-u)+dot(1,0)*u)*(1-v)+(dot(0,1)*(1-u)+dot(1,1)*u)*v;
}
/// Six sizes of it from `size` down, none finer than what a step of the net can show.
inline double clouds(double x, double y, double size, double step, std::uint32_t seed) {
    double s=0, k=1, all=0; for (int i=0;i<6;++i) { all+=k; if (size>step*1.5) s+=k*cloud(x+i*131.7,y-i*77.3,size,seed+std::uint32_t(i)); size*=.41; k*=.62; } return s/all*1.6;
}
/// Linear colour into the bytes of a cover, `w` of it.
inline void tint(Cover& c, const double (&rgb)[3], double w) { for (int k=0;k<3;++k) { const double was=c.color[k]/255.; c.color[k]=std::uint8_t(std::clamp(std::sqrt(was*was*(1-w)+rgb[k]*w),0.,1.)*255+.5); } }
/// Shares of what lies there, 0..1, `w` of them.
struct Shares { double sand=0, soil=0, rock=0, snow=0, grass=0, trees=0; };
inline void lie(Cover& c, const Shares& s, double w) {
    const auto to=[&](std::uint8_t& v, double now) { v=std::uint8_t(std::clamp(v*(1-w)+now*255*w,0.,255.)+.5); };
    to(c.sand,s.sand); to(c.soil,s.soil); to(c.rock,s.rock); to(c.snow,s.snow); to(c.grass,s.grass); to(c.trees,s.trees);
}

class Patch {
public:
    Patch(double lat, double lon, double reach) : reach(reach), lat_(lat), lon_(lon), at_(planet::direction(lat,lon)) {}
    virtual ~Patch()=default;
    /// `h` is the ground as it was, metres; `cover` null when only the height is asked for.
    virtual double lay(double x, double y, double step, double h, Cover* cover) const=0;
    const double reach;                 // metres, nothing changes farther away
    Vec at() const { return at_; }
    void flat(Vec d, double R, double& x, double& y) const { const double k=R*kPi/180; double o=longitude(d)-lon_; o-=360*std::round(o/360); x=o*k*std::cos(lat_*kPi/180); y=(latitude(d)-lat_)*k; }
protected:
    static double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
private:
    double lat_, lon_; Vec at_;
};

/// A net of heights smoothed by a cubic B-spline: what a model was built on, tools/places/land/lay.py has the same sum.
class NetPatch : public Patch {
public:
    struct Net { std::span<const std::int32_t> cm; int nx, ny; double x0, y0, step; };
    NetPatch(double lat, double lon, Net net, double blend) : Patch(lat,lon,reachOf(net)), net_(net), blend_(blend) {}
    double net(double x, double y) const {
        const double u=(x-net_.x0)/net_.step, v=(y-net_.y0)/net_.step; const int i=int(std::floor(u)), j=int(std::floor(v)); double a[4], b[4], h=0; weights(u-i,a); weights(v-j,b);
        for (int q=0;q<4;++q) for (int p=0;p<4;++p) h+=a[p]*b[q]*net_.cm[std::size_t(std::clamp(j+q-1,0,net_.ny-1)*net_.nx+std::clamp(i+p-1,0,net_.nx-1))];
        return h/100;
    }
    double lay(double x, double y, double, double h, Cover*) const override {
        const double in=std::min({x-net_.x0,net_.x0+(net_.nx-1)*net_.step-x,y-net_.y0,net_.y0+(net_.ny-1)*net_.step-y}); if (in<=0) return h;
        const double w=ramp(0,blend_,in); return h+(net(x,y)-h)*w;
    }
private:
    static double reachOf(const Net& n) { return std::hypot(std::max(std::fabs(n.x0),std::fabs(n.x0+n.nx*n.step)),std::max(std::fabs(n.y0),std::fabs(n.y0+n.ny*n.step))); }
    static void weights(double t, double* w) { const double s=1-t; w[0]=s*s*s/6; w[1]=(3*t*t*t-6*t*t+4)/6; w[2]=(-3*t*t*t+3*t*t+3*t+1)/6; w[3]=t*t*t/6; }
    Net net_; double blend_;
};

/// The ground with the patches on it.
class Patches final : public Surface {
public:
    Patches(std::unique_ptr<Surface> land, std::vector<std::unique_ptr<Patch>> all) : land_(std::move(land)), all_(std::move(all)), R_(land_->radius()) {}
    double radius() const override { return R_; }
    double sea() const override { return land_->sea(); }
    double warmth(Vec d) const override { return land_->warmth(d); }
    const Surface* under() const override { return land_.get(); }
    double height(Vec direction, double step) const override {
        const Vec d=normalize(direction); double h=land_->height(d,step);
        for (const auto& p:all_) if (length(d-p->at())*R_<p->reach) { double x, y; p->flat(d,R_,x,y); h=p->lay(x,y,step,h,nullptr); }
        return h;
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.15, step=tile.side(R_)/n;
        for (const auto& p:all_) {
            if (length(p->at()-mid)>half+p->reach/R_) continue;
            for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) {
                const Vec d=normalize(tile.at(double(i-1)/n,double(j-1)/n)); if (length(d-p->at())*R_>=p->reach) continue;
                double x, y; p->flat(d,R_,x,y); auto& h=height[j*(n+3)+i]; h=p->lay(x,y,step,h,cover ? &cover[j*(n+3)+i] : nullptr);
            }
        }
    }
private:
    std::unique_ptr<Surface> land_; std::vector<std::unique_ptr<Patch>> all_; double R_;
};

} // namespace genesis::planet

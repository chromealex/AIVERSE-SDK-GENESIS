#pragma once
// The time of the year on the body the camera is at: planet/Season.h for the video card, for the workers (ice of the sea) and for the things near the eye.
#include "CloudAir.h"
#include "Space.h"
#include "../planet/Season.h"

namespace genesis::world {

class Years {
public:
    /// What the orbit says: the tilt of the axis, degrees, the length of the year, days, and the longitude of the star, 0 at the northern spring.
    struct Orbit { double tilt=0, days=0, ls=0; };
    /// Only of a body that goes round its star itself: the year of a moon is that of its planet, and none of them has one worth drawing.
    static bool orbit(const Space& s, int body, double jd, Orbit& o) {
        const Body& b=s.bodies[std::size_t(body)]; if (b.a<=0 || b.n==0 || b.parent<0 || !Space::shines(s.bodies[std::size_t(b.parent)])) return false;
        const Vec pole=Space::still(b).y, n=normalize(Space::still(s.bodies[std::size_t(b.parent)]).out(cross(b.p,b.q))*(b.n<0 ? -1. : 1.)), sun=normalize(s.fromHost(body,jd)*-1);
        o.tilt=std::acos(std::clamp(dot(pole,n),-1.,1.))*180/kPi; o.days=2*kPi/std::fabs(b.n);
        const Vec spring=cross(pole,n); if (length(spring)<1e-6) { o.ls=0; return true; }
        const Vec x=normalize(spring), y=cross(n,x); o.ls=std::atan2(dot(sun,y),dot(sun,x))*180/kPi; if (o.ls<0) o.ls+=360; return true;
    }

    bool open(const std::uint8_t* zipless, std::size_t size) { if (!season_.open({zipless,size})) return false; body_=-1; return true; }
    /// The Earth's year is still to be fetched.
    bool lacks(const planet::YearOf& y) const { return y.kind==planet::YearOf::Earth && !season_.known(); }
    /// Every frame for the body at hand. True: the picture has changed. A body without seasons leaves the last one as it was, for it may still be in sight.
    bool follow(gfx::Device& dev, int body, const planet::YearOf& y, double ls, double seconds) {
        if (y.kind==planet::YearOf::None || lacks(y)) return false;
        const double off=std::fabs(std::remainder(ls-season_.ls,360.)); if (body==body_ && y.coast==season_.coast() && (off<.35 || seconds-made_<.07)) return false;
        if (!season_.at(y,ls)) return false;
        body_=body; made_=seconds; kind_=y.kind;
        if (!map_.valid()) { gfx::TextureDesc d; d.width=planet::Season::W; d.height=planet::Season::H; d.repeat=true; d.data=season_.map.data(); d.label="season"; map_=dev.createTexture(d); }
        else dev.updateTexture(map_,0,0,planet::Season::W,planet::Season::H,season_.map.data(),planet::Season::W*4);
        return true;
    }
    int body() const { return body_; }
    gfx::TextureHandle map(int body) const { return body==body_ ? map_ : gfx::TextureHandle{}; }
    /// Ground::Uniforms::season.
    void numbers(int body, float (&to)[4]) const {
        const float on=body!=body_ || body_<0 ? 0.f : kind_==planet::YearOf::Mars ? 2.f : 1.f; to[0]=on; to[1]=float(planet::Season::kLow); to[2]=float(planet::Season::kStep); to[3]=float(planet::Season::kDeep);
    }
    /// For the air block: snow, withered grass, fallen and yellow leaves where the eye is.
    float4 here(int body, Vec dir, double high) const {
        if (body!=body_ || body_<0 || kind_==planet::YearOf::Mars) return {0,0,0,0};
        const auto s=season_.here(dir,high); return {float(s.snow),float(s.wither),float(s.bare),float(s.amber)};
    }
    /// Mean temperature of the air there at this time of the year, C; NaN: not known.
    double warmth(int body, Vec dir, double high) const { return body==body_ && body_>=0 ? season_.warmth(dir,high) : std::nan(""); }
    /// How damp its soil is these weeks, 0..1; NaN: not known.
    double damp(int body, Vec dir) const { return body==body_ && body_>=0 ? season_.damp(dir) : std::nan(""); }
    double ls() const { return season_.ls; }
    /// The ice of the sea for the workers, once the season has stood still for half a second; nullptr: they have it.
    const std::vector<std::uint8_t>* ice(double seconds) {
        if (body_<0 || season_.ice.empty() || seconds-made_<.5 || (iceOf_==body_ && std::fabs(std::remainder(season_.ls-iceLs_,360.))<3)) return nullptr;
        iceOf_=body_; iceLs_=season_.ls; return &season_.ice;
    }
    void shutdown(gfx::Device& dev) { drop(dev,map_); }
private:
    planet::Season season_; gfx::TextureHandle map_; int body_=-1, iceOf_=-1; double made_=-1e9, iceLs_=-1; planet::YearOf::Kind kind_=planet::YearOf::None;
};

} // namespace genesis::world

#pragma once
// The camera at the skin of the water: half of the picture in the air, half in the water, with the line of the water on the glass.
//
// Near the surface the eye floats: it goes up and down with the waves, so its height over the water is the one the hand has set, and no wave
// throws it in and out. The glass stands kGlass before the eye. What decides is where the water stands on that glass:
//   all of it in the air   the picture of the air, eye at least kOver over the surface
//   the line on it         the same picture; WaterlinePass lays the water over what is below the line
//   all of it under        the picture of the depth (Undersea.h), eye at least kUnder under the surface
// The engine's sea asks by itself on which side the eye is, so the eye is kept clear of the surface: the two never say different things.
//
// WaterlinePass.h draws it. Only numbers here, no renderer.
//
//   line.step(height, wave, bed, sides, dt);  line.eye(), line.under(), line.split(), line.plane()
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

class Waterline {
    using Vec=planet::Vec;
public:
    struct Plane { float x=1, y=0, z=0, w=1; };
    static constexpr double kGlass=.12, kOver=.06, kUnder=.05;      // m
    /// How the glass lies: what a step from its middle to its right edge and to its upper edge is worth in height, and its middle itself, for a glass at one metre.
    struct Sides { double right=0, upper=.32, middle=0; };
    static Sides sides(Vec up, Vec x, Vec y, Vec z, const float (&wide)[4]) {
        const double r=planet::dot(up,x)*wide[0], u=planet::dot(up,y)*wide[1]; return {r,u,-planet::dot(up,z)-r*wide[2]-u*wide[3]};
    }
    void reset() { *this={}; }
    /// height: of the eye, as the hand has set it, over the still sea; wave: how high the water stands there now; bed: of the ground. All in metres. exact: the water is told as this picture draws it (Surge.h), not as the last one did.
    /// apart: how much lower or higher the engine's sea takes the water to stand there, for it knows nothing of the surf (Surf.h): the eye is kept clear of both.
    void step(double height, double wave, double bed, const Sides& g, double dt, bool exact=false, double apart=0) {
        if (!on_) { on_=true; wave_=wave; rate_=0; ease_=0; }
        // The water is told as it stood in the last picture: a slow machine would be a hand's breadth behind.
        const double before=rate_; if (dt>1e-4) rate_+=((wave-wave_)/std::max(dt,.004)-rate_)*.8; wave_=wave; const double now=exact ? wave : wave+std::clamp(rate_*std::min(dt,.15),-.1-tall_*.3,.1+tall_*.3);
        bed_=bed; water_=now; tall_=std::max(std::fabs(now),tall_*std::exp(-dt/20)); ease_=std::min(1.,ease_+dt/.8);
        const double a=std::max(.6,tall_*1.5), t=std::clamp((std::fabs(height)-a)/(2*a),0.,1.), rides=(1-t*t*(3-2*t))*ease_*ease_*(3-2*ease_);
        // The waves take the eye over little by little, but who comes from the air is not put under a crest meanwhile.
        riding_=rides>0; const double at=std::max({height+now*rides,std::min(bed+.2,now-.3),height>=0 ? now+std::min(height,kOver) : -1e9}); over_=at-now;
        const double reach=kGlass*(std::fabs(g.right)+std::fabs(g.upper)), mid=over_+kGlass*g.middle; top_=mid+reach; low_=mid-reach;
        under_=under_ ? top_<.004 : top_<-.004; split_=!under_ && low_<.006; const double spare=exact ? 0 : (std::fabs(rate_)*.2+std::fabs(rate_-before)*1.3)*std::min(dt,.15);      // and by how much that may be wrong
        at_=now+(under_ ? std::min(over_,std::min(apart,0.)-kUnder-spare) : std::max(over_,std::max(apart,0.)+kOver+spare));
        // g(u,v), u and v from 0 to 1 across the picture and up it.
        plane_={float(mid-kGlass*(g.right+g.upper)),float(2*kGlass*g.right),float(2*kGlass*g.upper),float(over_)};
    }
    /// Height the eye is drawn from, over the still sea.
    double eye() const { return at_; }
    /// Where the water stands under the eye now, over the still sea.
    double water() const { return water_; }
    /// Height of the eye over the water, as the hand has set it.
    double over() const { return over_; }
    bool under() const { return under_; }
    bool split() const { return split_; }
    /// How much of the pass below is wanted while the eye is under: all of it a hand deep, none from some metres down.
    double skin() const { const double t=std::clamp((-over_-.9)/1.9,0.,1.); return under_ ? 1-t*t*(3-2*t) : 0; }
    /// The water moves the eye: go on drawing.
    bool riding() const { return on_ && riding_; }
    bool on() const { return on_; }
    double bed() const { return bed_; }
    /// Height of a point of the glass over the water, m: x+y*u+z*v.
    Plane plane() const { return on_ ? plane_ : Plane{}; }
private:
    bool on_=false, under_=false, split_=false, riding_=false;
    double wave_=0, rate_=0, tall_=0, ease_=0, over_=1, top_=1, low_=1, at_=1, bed_=0, water_=0; Plane plane_;
};

} // namespace genesis::world

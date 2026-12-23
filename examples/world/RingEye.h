#pragma once
// The camera over and among the blocks of planetary rings: from as far as the planet's overview down to a hand's breadth from one block, and back,
// by the wheel or the keys, with no button and no jump. Only numbers, no renderer.
//
//   RingEye eye;  if (RingEye::ahead(band, R, place, ray)<1e30) eye.start(body, place, look);      // the ray meets the rings before the planet
//   eye.wheel(-.16, ray);          // logarithm of the distance, positive outwards; what lies on the ray stays on it
//   eye.stroke(ahead,aside,up,fast);  eye.look(dx,dy);
//   eye.drift(angle);              // the ring has carried it on about the axis: eye and look together, so nothing stirs in the picture but what moves by itself
//   each frame:  if (eye.on()) eye.step(dt, band, R, field);   if (eye.gone()) ...                  // back to the camera of the planet
//
// Metres, the axes of the planet: the rings lie in y=0. `field` knows the blocks (Rings.h): gap(place) to the nearest one, out(place) away from it,
// keep(block) the same block where it is now, meet(place, ray, most) the one on a ray, near(place) one to fly to, aim(place, reach, there) the nearest place in the plane that has blocks at all.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace genesis::world {

class RingEye {
    using Vec=planet::Vec;
public:
    struct Turn { Vec right, up, back; };
    struct Band { double inner=0, outer=0; };
    struct Block { Vec at; double radius=0; };
    static constexpr double kSlab=8, kClear=.05, kLeave=.25;    // half the height of the crowd; how near a block; share of the planet's radius over the rings where the planet takes over

    /// Way along a unit ray to the plane of the rings, 1e30 where it misses them or the planet is before them.
    static double ahead(Band b, double R, Vec p, Vec d) {
        if (std::fabs(d.y)<1e-12) return 1e30;
        const double t=-p.y/d.y; if (t<=0) return 1e30;
        const Vec q=p+d*t; const double r=std::hypot(q.x,q.z); if (r<b.inner || r>b.outer) return 1e30;
        const double m=planet::dot(p,d), k=m*m-planet::dot(p,p)+R*R; return m<0 && k>0 && -m-std::sqrt(k)<t ? 1e30 : t;
    }

    bool on() const { return on_; }
    int body() const { return body_; }
    void leave() { on_=false; }
    /// It asks to be let go: far over the rings, or nearer to the planet than to them.
    bool gone() const { return gone_; }
    void start(int body, Vec eye, const Turn& t) {
        *this={}; on_=true; body_=body; eye_=eye; const Vec f=t.back*-1; pitch_=std::asin(std::clamp(f.y,-1.,1.));
        pole_=t.up.y<-1e-9 ? -1 : 1;
        // Straight up or down the top of the picture tells the heading.
        const Vec flat=std::fabs(f.y)<.9999 ? f : t.up*(f.y>0 ? -1. : 1.); heading_=std::atan2(flat.x,flat.z);
        const Turn own=axes(); roll_=std::atan2(planet::dot(own.up,t.right),planet::dot(own.right,t.right));
    }
    void wheel(double f, Vec ray) {
        // Another place under the pointer: another block.
        if (f>0 || planet::length(ray-ray_)>.004) { goal_.reset(); aim_.reset(); }
        ray_=ray; left_=std::clamp(left_+f,-2.4,2.4); pushed_=false;
    }
    void look(double dx, double dy) { heading_-=pole_*dx*.0032; pitch_=std::clamp(pitch_+pole_*dy*.0032,-1.5706,1.5706); goal_.reset(); aim_.reset(); left_=std::max(left_,0.); }
    void stroke(double ahead, double aside, double up, bool fast) {
        const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); keys_={ahead/l,aside/l,up/l}; fast_=fast; pushed_=ahead!=0 || aside!=0 || up!=0; if (pushed_) { left_=0; goal_.reset(); aim_.reset(); }
    }
    /// Rides with the ring: turned about the axis by an angle as atan2(z,x) grows.
    void drift(double a) {
        const double c=std::cos(a), s=std::sin(a); const auto t=[&](Vec v) { return Vec{v.x*c-v.z*s,v.y,v.x*s+v.z*c}; };
        eye_=t(eye_); way_=t(way_); ray_=t(ray_); heading_=std::remainder(heading_-a,2*planet::kPi); if (goal_) goal_->at=t(goal_->at); if (aim_) aim_=t(*aim_);
    }
    /// How much of the ring's motion the camera takes on: all of it down among the blocks, none high over them, where the whole ring is seen to turn.
    double rides() const { const double t=std::clamp(std::log(std::max(std::fabs(eye_.y),1.)/3e5)/std::log(100.),0.,1.); return 1-t*t*(3-2*t); }
    bool moving() const { return left_!=0 || pushed_ || planet::length(way_)>1e-3; }

    template<class Field> void step(double dt, Band b, double R, const Field& field) {
        const Turn t=axes(); const Vec f=t.back*-1; room_=std::max(field.gap(eye_),.02); const double over=std::max(std::fabs(eye_.y)-kSlab,0.);
        // The keys: as fast as the emptiness around allows, a walker's pace among the blocks.
        const double r=std::hypot(eye_.x,eye_.z), beside=std::max({b.inner-r,r-b.outer,0.}), free=std::max(std::hypot(over,beside),std::min(room_,3e3)), full=std::clamp(free*.8,.8,4e7)*(fast_ ? 3 : 1);
        Vec want=(f*keys_.x+t.right*keys_.y+t.up*keys_.z)*full;
        // Straight ahead to a gap between narrow rings: the hand meant the ring beside it.
        if (keys_.x>.9) if (const double to=ahead(b,R,eye_,f);to<1e29 && to>200) if (Vec q;field.aim(eye_+f*to,to*.15,q)) want=want+aside(q-eye_,f)*(full/to*2.5);
        way_=way_+(want-way_)*(1-std::exp(-dt*5)); if (!pushed_ && planet::length(way_)<1e-3) way_={};
        Vec go=way_*dt; if (goal_ && left_!=0) field.keep(*goal_);
        // The wheel.
        if (std::fabs(left_)>1e-3) {
            const double s=std::clamp(left_*std::min(1.,dt*9),-6*dt,6*dt); left_-=s; go=go+(s<0 ? nearer(-s,b,R,field) : farther(s,R)); roll_*=std::exp(-std::fabs(s)*.6);
        } else left_=0;
        // Short steps, so that none goes through a block.
        const double long_=planet::length(go);
        if (long_>0) {
            const int n=over>200 || room_>200 ? 1 : std::clamp(int(std::ceil(long_/std::max(.4*room_,.04))),1,32);
            for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); clear(field); }
        } else clear(field);          // the blocks move too: one that drifts into the eye shoves it along
        const double low=planet::length(eye_)-R; if (low<R*.02) eye_=eye_*((R*1.02)/planet::length(eye_));
        const double q=std::hypot(eye_.x,eye_.z), band=std::hypot(eye_.y,std::max({b.inner-q,q-b.outer,0.}));
        // The planet's own camera goes on: far from the rings with none in view, high over them on the way out, or when the planet is what the wheel is after.
        gone_=(band>R*kLeave*1.2 && left_>=0 && ahead(b,R,eye_,f)>1e29) || (left_>0 && std::fabs(eye_.y)>R*kLeave) || (left_<0 && blocked_);
    }

    Vec eye() const { return eye_; }
    /// What is left of the wheel, for the camera that takes over.
    double rest() const { return left_; }
    /// To the nearest block, or to the crowd of them from outside, m.
    double room(Band b) const { const double r=std::hypot(eye_.x,eye_.z); return std::max(std::hypot(std::max(std::fabs(eye_.y)-kSlab,0.),std::max({b.inner-r,r-b.outer,0.})),std::min(room_,3e3)); }
    double heading() const { return heading_; }
    double pitch() const { return pitch_*pole_; }
    Turn axes() const {
        const double c=std::cos(pitch_), s=std::sin(pitch_); const Vec f{std::sin(heading_)*c,s,std::cos(heading_)*c}, x=Vec{-std::cos(heading_),0,std::sin(heading_)}*pole_, y=planet::cross(x,f);
        const double a=std::cos(roll_), b=std::sin(roll_); return {x*a+y*b,y*a-x*b,f*-1};
    }

private:
    bool on_=false, fast_=false, pushed_=false, gone_=false, blocked_=false;
    int body_=-1; double pole_=1;
    Vec eye_, way_, keys_, ray_{0,0,1};
    double heading_=0, pitch_=0, roll_=0, left_=0, room_=1;
    std::optional<Block> goal_;
    std::optional<Vec> aim_;

    template<class Field> void clear(const Field& field) { if (std::fabs(eye_.y)<40) for (int k=0;k<3;++k) { const auto [away,gap]=field.out(eye_); if (gap>=kClear) break; eye_=eye_+away*(kClear-gap); } }
    static Vec aside(Vec to, Vec ray) { return to-ray*planet::dot(to,ray); }

    /// Part of the way to what the pointer is on: a block, the rings, or on through them.
    template<class Field> Vec nearer(double s, Band b, double R, const Field& field) {
        const double part=1-std::exp(-s), quick=1-std::exp(-s*2.5), t=ahead(b,R,eye_,ray_); blocked_=false;
        // Rings are mostly gaps from close by: from afar the nearest that has blocks is meant, near by only what is beside the pointer.
        if (!aim_ && t<1e29) { Vec q=eye_+ray_*t; if (t>200) field.aim(eye_+ray_*t,t>3e5 ? 1e30 : t*.6,q); aim_=q; }
        if (!goal_) {
            Block hit; field.meet(eye_,ray_,std::min(t+60/std::max(std::fabs(ray_.y),.02),3e3),hit);
            if (hit.radius>0) goal_=hit;
            else if (aim_ && planet::length(*aim_-eye_)<2.5e4) if (const auto q=field.near(*aim_);q.radius>0 && planet::length(q.at-*aim_)<std::max(planet::length(*aim_-eye_)*.10,40.)) goal_=q;    // the pointer hits a block or nothing: the next one is meant
        }
        if (goal_) {
            const Vec to=goal_->at-eye_; const double l=planet::length(to), left=l-goal_->radius*.8;
            if (planet::dot(to,ray_)>0) { const Vec side=aside(to,ray_); return l<goal_->radius*4 ? to*(std::max(left,.0)*part/std::max(l,1e-6)) : ray_*(planet::dot(to,ray_)*part)+side*quick; }
            goal_.reset();
        }
        // To the side sooner than ahead, so that it comes under the pointer.
        if (aim_ && t<1e29) { const Vec to=*aim_-eye_; const double l=planet::dot(to,ray_); if (l>0) return ray_*((l+(std::fabs(eye_.y)<60 ? 4 : 0))*part)+aside(to,ray_)*quick; aim_.reset(); return {}; }
        const double m=planet::dot(eye_,ray_), k=m*m-planet::dot(eye_,eye_)+R*R; if (m<0 && k>0) { blocked_=true; return {}; }      // the planet is meant
        return ray_*(std::max(std::fabs(eye_.y),4.)*part*2);
    }
    /// Away from the plane and back from what is in the picture; high up the eyes turn to the planet, whose camera takes over there.
    Vec farther(double s, double R) {
        const double side=std::fabs(eye_.y)>1 ? std::copysign(1.,eye_.y) : axes().back.y<0 ? -1 : 1, high=std::max({std::fabs(eye_.y),std::min(room_,1e3),2.}); const Vec back=axes().back, up{0,side,0};
        const Vec way=planet::normalize(up+back*(back.y*side>0 ? .9 : .25)); const double ln=std::log(R*kLeave/high);
        if (high>2e4) {
            const Vec to=planet::normalize(eye_)*-1; const double part=1-std::pow(std::clamp(1-s/std::max(ln+.6,s),0.,1.),1.6), h=std::atan2(to.x,to.z), p=std::asin(std::clamp(to.y,-1.,1.));
            heading_+=std::remainder(h-heading_,2*planet::kPi)*part; pitch_+=(p-pitch_)*part;
        }
        return way*(high*(std::exp(s)-1)*1.25);
    }
};

} // namespace genesis::world

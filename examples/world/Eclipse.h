#pragma once
// How much of a star is left when something of the same system stands before it: a planet, a moon, a neighbour, rings.
// No renderer here, only numbers. World.cpp takes the light of every star of a body by it, so the ground, the air and the clouds
// grow dark together and the stars come out; the thing itself is drawn by its own layer.
//
//   eclipse::Cover c; c.star(to, radius);        // from the eye, m
//   c.ball({at, radius, flat, pole, air});       // whatever may stand before it, in any order
//   c.rings(at, pole, inner, outer, [](double r) { return share of light let through straight up; });
//   c.open(), c.red()                            // 1: nothing is hidden; light that goes round the ball through its air
//
// The disc of the star is darker at its edge (linear law, u=.6: a star like the Sun or cooler, Claret 2000), so the last crescent is
// weaker than its area. The eye is one point: where the shadow is smaller than what is seen of the ground, reach() says how far it holds.
#include "Space.h"
#include <array>

namespace genesis::world::eclipse {

struct Ball { Vec at; double radius=0, flat=0; Vec pole{0,1,0}; bool air=false; };

class Cover {
public:
    static constexpr int kRound=48, kDeep=14;            // samples of the disc: on rings of equal light
    static constexpr double kDark=.6;                     // darkening towards the edge

    void star(Vec to, double radius) {
        far_=length(to); way_=to*(1/far_); wide_=std::asin(std::clamp(radius/far_,0.,1.)); touched_=false; red_=reach_=0;
        side_=normalize(cross(std::fabs(way_.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},way_)); up_=cross(way_,side_);
    }
    /// Does anything so wide come near the star at all?
    bool meets(Vec at, double radius) const { const double d=length(at); return d<far_ && apart(at,d)<wide_+std::asin(std::clamp(radius/std::max(d,1e-9),0.,1.)); }
    /// False: it does not come near the star.
    bool ball(const Ball& b) {
        const double d=length(b.at), angle=std::asin(std::clamp(b.radius/std::max(d,1e-9),0.,1.));
        if (d>=far_ || d<=b.radius || apart(b.at,d)>=wide_+angle) return false;
        // Seen from the eye the ball is a cone; a flattened one is a ball again once space is stretched along its axis.
        const double k=1/std::max(1-b.flat,.5); const auto round=[&](Vec v) { return v+b.pole*(dot(v,b.pole)*(k-1)); };
        const Vec c=round(b.at); const double cc=dot(c,c)-b.radius*b.radius, soft=blur();
        sweep([&](Vec v) { const Vec q=round(v); const double l=length(q), a=std::acos(std::clamp(dot(q,c)/(l*length(c)),-1.,1.)), e=std::acos(std::sqrt(std::max(cc,0.))/length(c)); return smooth((a-e)/soft); });
        // The long light through the edge of its air: over the whole Earth's shadow the Moon gets a hundred thousandth to a ten-thousandth, red.
        if (b.air) red_=std::max(red_,3e-5*(1-open()));
        reach_=std::max(reach_,b.radius+wide_*d); return true;
    }
    template<class Through> bool rings(Vec at, Vec pole, double inner, double outer, Through&& through) {
        const double d=length(at); if (d>=far_ || outer<=0 || apart(at,d)>=wide_+std::asin(std::clamp(outer/std::max(d,1e-9),0.,1.))) return false;
        const double high=dot(at,pole); bool any=false;
        sweep([&](Vec v) {
            const double s=dot(v,pole); if (std::fabs(s)<1e-7) return 1.; const double t=high/s; if (t<=0 || t>=far_) return 1.;
            const double r=length(v*t-at); if (r<inner || r>outer) return 1.;
            any=true; return std::pow(std::clamp(through(r),0.,1.),1/std::max(std::fabs(s),.05));      // slantwise there is more of it on the way
        });
        if (any) reach_=std::max(reach_,outer+wide_*d); return any;
    }
    double open() const {
        if (!touched_) return 1; double l=0, all=0;
        for (int i=0;i<kDeep;++i) { const double w=weight(i); for (int k=0;k<kRound;++k) l+=left_[std::size_t(i*kRound+k)]*w; all+=w*kRound; }
        return l/all;
    }
    double red() const { return red_; }
    /// m: beside the eye the light is much the same within this distance; 0: nothing is hidden.
    double reach() const { return touched_ ? reach_ : 0; }
    double wide() const { return wide_; }
private:
    static double middle(int i) { return std::sqrt((i+.5)/kDeep); }       // rings of equal area
    static double weight(int i) { const double r=middle(i); return 1-kDark*(1-std::sqrt(1-r*r)); }
    static double smooth(double x) { x=std::clamp(x*.5+.5,0.,1.); return x*x*(3-2*x); }
    double blur() const { return std::max(wide_/kDeep*.7,1e-12); }
    double apart(Vec at, double d) const { return 2*std::asin(std::min(length(at*(1/d)-way_)*.5,1.)); }
    template<class F> void sweep(F&& f) {
        if (!touched_) { left_.fill(1); touched_=true; }
        for (int i=0;i<kDeep;++i) { const double a=std::sin(wide_)*middle(i); for (int k=0;k<kRound;++k) {
            const double t=2*kPi*(k+.5*(i&1))/kRound; auto& l=left_[std::size_t(i*kRound+k)]; if (l>0) l*=f(normalize(way_+side_*(a*std::cos(t))+up_*(a*std::sin(t)))); } }
    }
    Vec way_, side_, up_; double far_=1, wide_=0, red_=0, reach_=0; bool touched_=false;
    std::array<double,kRound*kDeep> left_{};
};

/// The star seen from a point near a body: `eye` from its middle, axes of space. through(body, metres from the axis): what its rings let pass.
/// Moons over the planets of our own system are left out: their orbits here are plain ellipses, and an eclipse must not come on a wrong day.
/// aside: another way to the star than the true one, where an hour was chosen: the planet and the moons keep their places in the sky.
template<class Through> Cover cover(const Space& s, int body, int star, Vec eye, double jd, Through&& through, const Vec* aside=nullptr) {
    Cover c; const auto& all=s.bodies; const Vec real=s.from(body,star,jd); c.star((aside ? *aside*length(real) : real)-eye,all[std::size_t(star)].radius);
    const int host=all[std::size_t(body)].parent; const bool ours=all[std::size_t(s.root(body))].id=="sun";
    for (std::size_t k=0;k<all.size();++k) {
        const Body& b=all[k]; if (int(k)==body || int(k)==star || b.gone || b.stands || s.airy(int(k)) || b.look==Body::Hole || b.radius<1e3) continue;
        if (!(int(k)==host || (b.parent==host && host>=0) || (b.parent==body && !ours))) continue;
        const Vec at=s.from(body,int(k),jd)-eye; if (!c.meets(at,std::max(b.radius,b.rings[1]))) continue;
        const Vec pole=s.axes(int(k),jd).y;
        c.ball({at,b.radius,b.flat,pole,b.look==Body::Giant});
        if (b.rings[1]>0) c.rings(at,pole,b.rings[0],b.rings[1],[&](double r) { return through(int(k),r); });
    }
    return c;
}

/// Share of the light for a picture that shows the ground so far round the eye: from high above, where only a part of what is seen lies in
/// the shadow, the whole is not made dark.
inline double share(const Cover& c, double seen) {
    if (c.reach()<=0) return 1; const double all=std::clamp(1.6-seen/c.reach(),0.,1.); return std::lerp(1.,c.open(),all);
}

} // namespace genesis::world::eclipse

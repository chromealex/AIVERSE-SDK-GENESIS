#pragma once
// A settlement in the scene (docs/town-life.md): the houses of Abodes.h, who lives between them (Dwellers.h), what goes about (Haul.h, Bustle.h) and the smoke over it, on one clock
// and from one Township, which the worker of the page has made. The layers belong to the viewer; this one keeps them in step and answers what a place in the town is.
#include "Abodes.h"
#include "Bustle.h"
#include "Dwellers.h"
#include "Paving.h"
#include "Township.h"

namespace genesis::world {

class Settlers {
public:
    using Point=nation::Point;
    static constexpr double kFar=9000, kNear=700;                      // metres to the edge: beyond, nobody and nothing moves; from here on their bodies are asked for
    /// What the scene knows at this moment. sun: the way to the star in the axes of the body; day: of the calendar, any whole number that goes on; wind: m/s.
    struct Now { Vec eye, sun; double day=0, hour=12, warm=15, rain=0, storm=0, wind=2; };
    struct Ground { std::function<double(Vec)> height, water; };       // metres over the radius, NaN while nobody knows; water: of its surface there, -1e9 without any
    Abodes* abodes=nullptr; Bustle* bustle=nullptr;
    unsigned changes=0;                                                // grows with another town

    void set(int body, double radius, Township t) {
        const bool other=body!=body_ || t.plan.id!=town_.plan.id; body_=body; radius_=radius; town_=std::move(t); up_=planet::normalize(town_.homes.up); x_=planet::normalize(planet::cross(std::fabs(up_.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up_)); y_=planet::cross(up_,x_);
        customs_=Customs::of(town_.folk,town_.ways,town_.dayHours,town_.locked); life_.set(town_.plan,town_.era,town_.folk,customs_,town_.year); laid_=false; smoked_=-1e9; if (other) shown_.clear(); ++changes;
        if (abodes) abodes->set(body_,radius_,town_.land,town_.build,{town_.homes},town_.year);
    }
    void clear() { body_=-1; shown_.clear(); if (bustle) { bustle->haul=nullptr; bustle->reeks.clear(); } if (abodes) abodes->set(-1,1,{},{},{}); ++changes; }
    int body() const { return body_; }
    const Township& town() const { return town_; }
    const Dwellers& life() const { return life_; }
    const Haul& haul() const { return haul_; }
    /// Metres from the edge of the town, 1e300 on another body.
    double away(int body, Vec eye) const { return body!=body_ ? 1e300 : std::max(0.,planet::length(eye-up_*radius_)-town_.homes.radius); }
    Point place(Vec at) const { const Vec d=planet::normalize(at); const double u=std::max(planet::dot(d,up_),.1); return {planet::dot(d,x_)*radius_/u,planet::dot(d,y_)*radius_/u}; }
    Vec over(double x, double z) const { return planet::normalize(up_*radius_+x_*x+y_*z); }

    /// One frame. look: the bodies as the herd knows them, -1 while they are not here; stride(kind): metres of one cycle of its walk. The list holds until the next call.
    template<class Stride> const std::vector<Beast>& step(double dt, const Now& now, const Ground& ground, const Dwellers::Look& look, const Stride& stride, const std::vector<Vec>& hunters={}) {
        shown_.clear(); if (body_<0 || away(body_,now.eye)>kFar) return shown_;
        // The hour by the star over the town, so the day of the people is the day one sees.
        const double high=std::asin(std::clamp(planet::dot(now.sun,up_),-1.,1.))*180/planet::kPi; sky_.hour=now.hour; sky_.day=std::int64_t(now.day); sky_.warm=now.warm; sky_.rain=now.rain; sky_.storm=now.storm; sky_.dark=std::clamp(.5-high/12,0.,1.); sky_.star=std::atan2(planet::dot(now.sun,x_),planet::dot(now.sun,y_));
        if (!laid_ && std::isfinite(ground.height(up_))) { laid_=true; const auto h=[g=ground.height,this](double x, double z) { const double v=g(over(x,z)); return std::isfinite(v) ? v : 0; }; haul_.set(town_.plan,town_.era,town_.ways,town_.folk,{h,[w=ground.water,this](double x, double z) { return w(over(x,z)); }},town_.year);
            if (bustle) { bustle->set(body_,radius_,up_,x_,y_,town_.ways.craft,haul_.strong(),haul_.body()); bustle->haul=&haul_; bustle->glow={float(customs_.light[0]),float(customs_.light[1]),float(customs_.light[2])}; } }
        const auto dry=[&](double x, double z) { const Vec d=over(x,z); const double h=ground.height(d); return !std::isfinite(h) || h>ground.water(d)+.05; }; std::vector<Point> prey; for (const auto& h:hunters) if (away(body_,h)<120) prey.push_back(place(h));
        seconds_+=dt; for (double left=std::min(dt,.2);left>1e-6;left-=.05) { const double t=std::min(left,.05); if (laid_) { haul_.step(t,life_.awake(sky_.hour,sky_.day),life_.open()); std::vector<Point> carts; for (const auto& w:haul_.all()) if (w.out>.3 && !w.level && w.lift<1) carts.push_back({w.x,w.z}); life_.yield(std::move(carts)); } life_.step(place(now.eye),t,sky_,prey,dry); }
        if (seconds_-smoked_>1.5) { smoked_=seconds_; if (abodes) abodes->awake=lamps(); if (bustle) { bustle->reeks=reeks(town_.plan,town_.era,town_.ways,town_.folk,customs_,sky_,town_.year); bustle->wind={now.wind*.9,now.wind*.4}; } }
        if (away(body_,now.eye)<kNear) shown_=life_.beasts(up_,x_,y_,radius_,look,stride,laid_ ? &haul_ : nullptr); return shown_;
    }
    /// What it does to grass, stones and the trees of the wild.
    Paving::What paved(int body, Vec d) const { if (body!=body_ || !abodes) return Paving::Wild; const int g=abodes->ground(body,d); return g==1 ? Paving::Hard : g==3 ? Paving::Hard : Paving::Wild; }

private:
    double lamps() const { return sky_.dark<=0 ? 0 : .85*life_.awake(sky_.hour,sky_.day); }
    int body_=-1; double radius_=1, seconds_=0, smoked_=-1e9; bool laid_=false; Vec up_{0,1,0}, x_{1,0,0}, y_{0,0,1}; Township town_; Customs customs_; Dwellers life_; Haul haul_; Dwellers::Sky sky_; std::vector<Beast> shown_;
};

} // namespace genesis::world

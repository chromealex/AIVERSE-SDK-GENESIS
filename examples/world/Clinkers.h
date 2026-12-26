#pragma once
// The clinkers: small hooded folk who gather and mend scrap (tools/blender/scrappers.py, docs/film-planets.md). An own people, not one of a film.
// Who of them stands where and what he does. No renderer: World.cpp hands the list to Herd.h, clinkers_check.cpp runs the rules without a window.
//   A crew is told in metres of a place: x and y as the place has them, turn in degrees from x towards y, the way he faces.
#include "Beast.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace genesis::world {

class Clinkers {
public:
    static constexpr int kCoats=2; static constexpr double kPace=.48, kTall=1.04;       // models of different cloth; metres a second at which their clip Walk keeps the feet still; metres of the model
    static constexpr double kFar=1500;                                                   // from here on somebody of this size is a pixel
    static constexpr std::uint32_t kFirst=0xc1000000u;                                   // their numbers among all animals
    /// The light of a room: metres of the place from its middle (x, y, over the ground there), colour as in Beast::glow, share of sun and sky that comes in.
    struct Lamp { double x=0, y=0, z=0; std::array<double,3> glow{0,0,0}; double open=1; };
    /// Has a place and something to do there. floor: metres over the level of the place, for a deck; without one he stands on the ground.
    struct Post { double x=0, y=0, turn=0; bool busy=true; double floor=NAN; Lamp lamp{}; int room=-1; };      // room: he is shown only while that room is
    /// Goes to and fro along the points and stays a while at both ends. The way must be free: he goes round nobody and turns back before who stands on it.
    struct Round { std::vector<std::array<double,2>> way; double floor=NAN; Lamp lamp{}; };
    struct Crew { std::vector<Post> posts; std::vector<Round> rounds; };
    /// The place: unit up, x and y along the ground, metres of the planet.
    struct Site { int body=-1; Vec up{0,1,0}, x{1,0,0}, y{0,0,1}; double radius=1; };

    /// One more place with its crew. The same body and way up again: the crew is changed.
    void add(const Site& s, const Crew& c) {
        std::erase_if(camps_,[&](const Camp& o) { return o.site.body==s.body && planet::length(o.site.up-s.up)*s.radius<1; });
        Camp o; o.site=s; std::uint32_t id=kFirst+next_*256; ++next_;
        const auto one=[&](std::uint32_t i) { One q; q.id=id++; q.size=std::array<double,5>{1,.90,1.07,.83,.96}[i%5]; q.coat=int((i*2+i/3)%kCoats); if (i%3==0) q.coat=1-q.coat; const double t=.86+.28*dice(q.id,1); q.tint={t*(.96+.08*dice(q.id,2)),t,t*(.95+.12*dice(q.id,3))}; q.left=1+7*dice(q.id,4); return q; };
        std::uint32_t i=0;
        for (const auto& p:c.posts) { One q=one(i++); q.x=p.x; q.y=p.y; q.turn=q.home=p.turn*planet::kPi/180; q.busy=p.busy; q.floor=p.floor; q.lamp=p.lamp; q.room=p.room; q.act=q.was=p.busy ? Deed::Work : Deed::Stand; o.all.push_back(q); }
        for (const auto& r:c.rounds) if (r.way.size()>1) { One q=one(i++); q.way=r.way; q.x=r.way[0][0]; q.y=r.way[0][1]; q.turn=q.home=std::atan2(r.way[1][1]-q.y,r.way[1][0]-q.x); q.floor=r.floor; q.lamp=r.lamp; o.all.push_back(q); }
        camps_.push_back(std::move(o));
    }
    void clear() { camps_.clear(); }
    bool any(int body) const { for (const auto& c:camps_) if (c.site.body==body) return true; return false; }

    /// One step of those within sight of a place on the body. level: metres of the ground over the radius at a direction, NaN while nobody knows. beasts: Herd::kind() of the models, -1: not here yet. rooms: a bit for each room that is in the picture.
    template<class Level> const std::vector<Beast>& step(int body, Vec eye, double dt, const std::array<int,kCoats>& beasts, const Level& level, unsigned rooms=~0u) {
        out_.clear(); near_=false; dt=std::clamp(dt,0.,.25);
        for (auto& c:camps_) { const Site& s=c.site; if (s.body!=body || planet::length(eye-s.up*planet::length(eye))>kFar*2) continue; double floor=NAN;
            for (auto& q:c.all) { const auto at=[&] { return planet::normalize(s.up*s.radius+s.x*q.x+s.y*q.y); }; if (planet::length(eye-at()*planet::length(eye))>kFar) continue; near_=true; if (q.room>=0 && !(rooms>>q.room&1)) continue;
                live(q,c.all,dt); const Vec d=at(); int beast=beasts[std::size_t(q.coat)]; for (int b:beasts) if (beast<0) beast=b; if (beast<0) continue;
                Beast b; b.id=q.id; b.kind=beast; b.dir=d; b.size=float(q.size); for (int i=0;i<3;++i) b.tint[i]=float(q.tint[std::size_t(i)]); b.phase=q.phase; b.act=q.act; b.was=q.was; b.blend=float(q.blend);
                if (std::isfinite(q.floor)) { if (!std::isfinite(floor)) floor=level(s.up); if (!std::isfinite(floor)) continue; b.flies=true; b.lift=1e-3; b.high=floor+q.floor; }
                Vec e=planet::cross({0,1,0},d); e=planet::length(e)>1e-9 ? planet::normalize(e) : Vec{1,0,0}; const Vec n=planet::cross(d,e), w=s.x*std::cos(q.turn)+s.y*std::sin(q.turn); b.heading=std::atan2(planet::dot(w,e),planet::dot(w,n)); b.open=float(q.lamp.open); for (int i=0;i<3;++i) b.glow[i]=float(q.lamp.glow[std::size_t(i)]);
                { const double lx=q.lamp.x-q.x, ly=q.lamp.y-q.y, c1=std::cos(q.turn), s1=std::sin(q.turn); b.lamp={ly*c1-lx*s1,q.lamp.z-(std::isfinite(q.floor) ? q.floor : 0),lx*c1+ly*s1}; } out_.push_back(b); } }
        return out_;
    }
    /// Somebody would be in sight, whether his model is here or not.
    bool near() const { return near_; }

private:
    struct One { std::uint32_t id=0, turnNo=0; int coat=0; double size=1; std::array<double,3> tint{1,1,1}; double x=0, y=0, turn=0, home=0, floor=NAN, phase=0, blend=1, left=0, waits=0; bool busy=true; int room=-1; Deed was=Deed::Stand, act=Deed::Stand; Lamp lamp; std::vector<std::array<double,2>> way; std::size_t at=0; int step=1; };
    struct Camp { Site site; std::vector<One> all; };
    static double dice(std::uint32_t a, std::uint32_t b) { std::uint32_t h=a*2654435761u^(b+1)*0x9e3779b1u; h^=h>>15; h*=0x85ebca6bu; h^=h>>13; h*=0xc2b2ae35u; h^=h>>16; return double(h)/4294967296.; }
    static double turned(double a) { return std::remainder(a,2*planet::kPi); }
    static void go(One& q, Deed d, double seconds) { q.left=seconds; if (d==q.act) return; if (q.blend<.5) std::swap(q.was,q.act); if (d==q.act) { q.blend=1-q.blend; return; } q.was=q.act; q.act=d; q.blend=0; }
    static void live(One& q, const std::vector<One>& all, double dt) {
        q.blend=std::min(1.,q.blend+dt/.55); q.left-=dt; const double luck=dice(q.id,16+q.turnNo);
        if (q.way.empty()) { if (q.left>0) return; ++q.turnNo;      // at his place: mostly at work, now and then a look round or a rest
            if (q.act!=Deed::Work && q.busy) go(q,Deed::Work,9+14*luck); else go(q,q.act==Deed::Look ? Deed::Stand : Deed::Look,q.busy ? 3+4*luck : 5+9*luck); return; }
        if (q.act!=Deed::Walk) { if (q.left>0) return; ++q.turnNo; go(q,Deed::Walk,0); }
        const auto next=[&] { return std::size_t(std::ptrdiff_t(q.at)+q.step); }; const auto& to=q.way[next()]; const double dx=to[0]-q.x, dy=to[1]-q.y, far=std::hypot(dx,dy), off=turned(std::atan2(dy,dx)-q.turn);
        q.turn=turned(q.turn+std::clamp(off,-2.2*dt,2.2*dt)); const double pace=kPace*q.size*(q.blend*q.blend*(3-2*q.blend))*std::clamp(1.25-std::fabs(off)*1.1,.12,1.), go_=std::min(far,pace*dt);      // turns on the spot before he sets out
        // Before somebody on his way he waits a little, then goes back: nobody walks through anybody.
        if (far>1e-6 && std::any_of(all.begin(),all.end(),[&](const One& p) { const double now=std::hypot(p.x-q.x,p.y-q.y), then=std::hypot(p.x-q.x-dx/far*go_,p.y-q.y-dy/far*go_), level=std::isfinite(p.floor)==std::isfinite(q.floor) ? std::isfinite(p.floor) ? std::fabs(p.floor-q.floor) : 0 : 9; return &p!=&q && level<1 && then<.27*(p.size+q.size) && then<now; })) { if ((q.waits+=dt)>1.5) { q.waits=0; const auto back=next(); q.step=-q.step; q.at=back; } return; }
        q.waits=0; if (far>1e-6) { q.x+=dx/far*go_; q.y+=dy/far*go_; } q.phase+=std::max(go_,pace*dt*.6)/(kPace*q.size*kCycle);
        if (far-go_<.02) { q.at=next(); if (q.at==0 || q.at+1==q.way.size()) { q.step=q.at ? -1 : 1; ++q.turnNo; go(q,luck<.55 ? Deed::Work : Deed::Look,5+9*luck); } }
    }
    static constexpr double kCycle=.5;      // seconds of the clip Walk, both feet
    std::vector<Camp> camps_; std::vector<Beast> out_; std::uint32_t next_=0; bool near_=false;
};

} // namespace genesis::world

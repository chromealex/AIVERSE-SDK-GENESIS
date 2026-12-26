#pragma once
// What stands round the eye, for whatever mirrors: how high the land rises in sixteen ways, what lies there and how the star lights it. CloudAir::around() draws it
// with the sky, the air and the clouds into some rows of the sheet of the sky, and airRound() of the shaders reads it (docs/world-viewer.md, "Отражения").
// No renderer here; around_check.cpp.
//
//   around::Ring r; r.look(body, up, sun, eye, [&](Vec dir, double& h) { ... }, [&](Vec dir, under::Tone& t) { ... }, 2);     // two ways a frame; r.full(): all are known
#include "Under.h"
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace genesis::world::around {

using planet::Vec;
inline constexpr int kWays=16;

/// The upright and two level ways, the first to where the star stands. The shaders make the same three from the eye and the star, in their own axes.
struct Basis {
    Vec up, x, y;
    static Basis of(Vec up, Vec sun) {
        Vec x=sun-up*planet::dot(sun,up); if (planet::dot(x,x)<1e-6) { x=std::fabs(up.x)<.9 ? Vec{1,0,0} : Vec{0,1,0}; x=x-up*planet::dot(x,up); }
        x=planet::normalize(x); return {up,x,planet::cross(up,x)}; }
    Vec way(double turn) const { return x*std::cos(turn)+y*std::sin(turn); }
};

struct Side { under::Tone tone=under::kUsual; float rise=0, lit=0, far=2000; };      // rise: sine of the height of its edge over the level; lit: cosine to the star, 0 in its own shade; far: metres

struct Ring {
    std::array<Side,kWays> side{};
    int body=-1, next=0, known=0;
    bool full() const { return known>=kWays; }
    /// height(dir,h): over the radius, false where nothing is loaded. tone(dir,t): what lies there. radius: of the body, eye: height of the eye over it, m.
    /// True when one of them changed so that it could be seen.
    template<class Height, class Tone> bool look(int on, const Basis& b, Vec sun, double radius, double eye, const Height& height, const Tone& tone, int some) {
        if (on!=body) { body=on; next=known=0; }
        bool changed=false;
        for (int n=0;n<some;++n) {
            Side s=one(b,b.way(2*3.14159265358979*next/kWays),sun,radius,eye,height,tone); auto& old=side[std::size_t(next)];
            changed|=known<kWays || std::fabs(s.rise-old.rise)>.01f || std::fabs(s.lit-old.lit)>.03f || std::fabs(s.tone[0]-old.tone[0])+std::fabs(s.tone[1]-old.tone[1])+std::fabs(s.tone[2]-old.tone[2])>.02f;
            old=s; next=(next+1)%kWays; known=std::min(known+1,kWays);
        }
        return changed;
    }
private:
    template<class Height, class Tone> static Side one(const Basis& b, Vec way, Vec sun, double radius, double eye, const Height& height, const Tone& tone) {
        Side s; double best=-1, was=0, wasAt=0; Vec at=b.up; const double from=radius+eye; bool had=false;
        // From some steps away to where the round of the body hides a high mountain.
        for (double d=12;d<6e4;d*=1.9) {
            const Vec dir=planet::normalize(b.up*radius+way*d); double h=0; if (!height(dir,h)) break;
            const Vec to=dir*(radius+h)-b.up*from; const double l=planet::length(to), rise=l>0 ? planet::dot(to,b.up)/l : -1;
            if (rise>best) {      // the slope that is seen leans back as the land rises on the way to it
                const double slope=had ? (h-was)/(d-wasAt) : 0; const Vec n=planet::normalize(b.up-way*slope);
                best=rise; at=dir; s.lit=float(std::max(planet::dot(n,sun),0.)); s.far=float(l); }
            was=h; wasAt=d; had=true;
        }
        if (planet::dot(b.up,sun)<0) s.lit=0;
        s.rise=float(std::clamp(best,-.5,.95)); tone(at,s.tone); return s;
    }
};

} // namespace genesis::world::around

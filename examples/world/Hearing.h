#pragma once
// Where the ear is and what stands round it, for a page that gives every sound a place (site/space.js, docs/sound.md). Nothing here makes a sound: these are lengths and shares, asked for now and then,
// and one question more for every sound that begins.
//
//   const auto e=hearing::round(land,eye,R);          // the ground, walls, wood, snow and water about the ear
//   const auto w=hearing::between(land,eye,at,R);     // what is in the way to a place
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace genesis::world::hearing {
using planet::Vec;

/// The land as an ear asks for it. height: metres over the radius, false: nothing is loaded there; sea: how high water stands over that ground, below zero none; solid: metres along a ray to a house, a wall or a rock, -1 none.
struct Land {
    std::function<bool(Vec dir, double& height, double& sea)> height;
    std::function<double(Vec from, Vec way, double far)> solid;
};
inline constexpr int kWays=8;
/// What lies one way, all in metres: wall: to a house or a rock; hill: to the foot of a slope that throws sound back, and how high it is over the ear; water: to the sea. -1: none.
struct Way { double wall=-1, hill=-1, high=0, water=-1; };
/// brink: how far the face of the nearest water lies below the ear, m: from a cliff the surf is heard from down there; 0: no water about.
struct Round { double over=0, roof=-1, brink=0; std::array<Way,kWays> ways{}; };

/// The ways go round from north to east, an eighth of a turn each.
inline Vec compass(Vec up, int k) { const Vec east=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)), north=planet::cross(up,east); const double a=k*2*planet::kPi/kWays; return north*std::cos(a)+east*std::sin(a); }

// GIVEN(echo slope): what rises by more than one in two over sixty metres and more is a wall for sound, anything flatter sends it up into the sky; by the slope of the ground itself.
inline Round round(const Land& land, Vec eye, double R) {
    Round o; const double r=planet::length(eye); const Vec up=eye*(1/r); double h=0, sea=-1; if (!land.height(up,h,sea)) return o; o.over=r-R-h;
    if (land.solid) o.roof=land.solid(eye,up,60);
    double shore=1e9; for (int k=0;k<kWays;++k) { auto& w=o.ways[std::size_t(k)]; const Vec way=compass(up,k); if (land.solid) w.wall=land.solid(eye,way,120);
        double before=h, at=0, best=0; for (int i=0;i<16;++i) { const double d=25*std::pow(1.42,i); double g=0, s=-1; if (!land.height(planet::normalize(up+way*(d/r)),g,s)) break; if (s>0 && w.water<0) { w.water=d; if (d<shore) { shore=d; o.brink=r-R-g-s; } }
            const double rise=(g-before)/(d-at), high=g+R-r-d*d/(2*R); if (rise>.5 && high>15 && high/d>best) { best=high/d; w.hill=at+(d-at)*.5; w.high=high; } before=g; at=d; } }
    return o;
}
/// A car at seven and a half metres, dB: its tyres, which grow with the third power of its speed, and its engine, which is there when it stands. By CNOSSOS-EU (2015), rounded; heavy: a lorry or a bus.
inline double car(double speed, bool heavy) { const double tyres=(heavy ? 77 : 68)+32*std::log10(std::max(speed,.1)/13.9), engine=heavy ? 68 : 54; return 10*std::log10(std::pow(10,tyres/10)+std::pow(10,engine/10)); }
/// All cars but the few that are heard one by one, as one sound: dB at the ear and the middle by loudness. The air takes half a decibel in a hundred metres, and rows of houses up to ten.
struct Streets { double power=0; Vec sum{}; void add(Vec from, double dB) { const double d=std::max(planet::length(from),2.), p=std::pow(10,(dB-.005*d-10*std::min(d/300,1.))/10)*56/(d*d); power+=p; sum=sum+from*p; } double loud() const { return power>0 ? 10*std::log10(power) : -99; } Vec at() const { return power>0 ? sum*(1/power) : Vec{}; } };
/// over: how much longer the way over the hills is than the straight one, m; 0: nothing of the land is in between. wall: metres from the ear to a house in the way, -1: none.
struct Between { double over=0, wall=-1; };
inline Between between(const Land& land, Vec eye, Vec at, double R) {
    Between o; const Vec d=at-eye; const double far=planet::length(d); if (far<3) return o;
    for (int i=1;i<14;++i) { const double t=i/14.; const Vec p=eye+d*t; const double r=planet::length(p); double h=0, s=-1; if (!land.height(p*(1/r),h,s)) continue; const double hid=R+std::max(h,h+std::min(s,0.))-r; if (hid<.5) continue;      // half a metre is grass and the roughness of a mesh
        const double a=far*t, b=far-a; o.over=std::max(o.over,std::hypot(a,hid)+std::hypot(b,hid)-far); }
    if (land.solid && far>4) if (const double q=land.solid(eye,d*(1/far),std::min(far-3,400.));q>0) o.wall=q;      // three metres: the body itself, or the house in whose door it stands
    return o;
}
}

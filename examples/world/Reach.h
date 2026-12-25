#pragma once
// The wheel in the rooms of the scene (Deck.h, Inside.h, Rime.h): straight to what the pointer is on, and back from it on the same line.
// The eyes do not turn, so it stays under the pointer all the way, and steps get shorter the nearer the wall is.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

struct Reach {
    planet::Vec by;             // unit, along the look through the pointer
    double left=0;              // metres still to go along it

    static constexpr double kFar=140, kLeast=2;
    /// Metres along `d` until the eye touches the first wall, kFar at most. room(p): no wall is nearer to p than this; body: how near one lets it come.
    template<class Room> static double sight(planet::Vec eye, planet::Vec d, double body, const Room& room) {
        double t=0, before=room(eye); for (int i=0;i<160 && t<kFar;++i) {
            t+=std::max((before-body)*.95,.03); const double r=room(eye+d*t); if (r<.03 || (r<body && r<before-1e-6)) return t; before=r; }
        return std::min(t,kFar);
    }
    /// f: logarithm of a distance, positive outwards. Another place under the pointer: what was left of the way to the old one is dropped.
    template<class Room> void wheel(double f, planet::Vec eye, planet::Vec d, double body, const Room& room) {
        if (left!=0 && planet::length(d-by)>.004) left=0;
        by=d; const double to=std::max(sight(eye,d,body,room)-std::max(left,0.),0.); if (f*left>0) left=0;
        left+=f<0 ? to*(1-std::exp(f)) : -std::max(to,kLeast)*(std::exp(std::min(f,1.))-1);
    }
    /// The part of the way that belongs to dt.
    planet::Vec step(double dt) { const double part=left*std::min(1.,dt*7); left-=part; if (std::fabs(left)<1e-3) left=0; return by*part; }
};

}

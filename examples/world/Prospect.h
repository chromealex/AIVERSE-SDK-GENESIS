// From which side somebody on the ground is seen whole: no slope between him and the eye, and none that fills a side of the picture before him.
#pragma once
#include <algorithm>
#include <cmath>
#include "../planet/Tile.h"

namespace genesis::world {
/// What is looked at and how: a body `tall` and `wide` metres that stands, or hangs low, over the place `up`. Angles as in Spot, radians.
struct Prospect {
    planet::Vec up; double distance=0, tilt=0, heading=0, tall=0, wide=0;

    struct Side { double heading=0, tilt=0, cost=0; };
    /// Nothing, a third of the picture behind a slope, the body itself hidden: what is worth how much. A cost of a turn away from the side asked for (the light) stands against it.
    static constexpr double kTurn=.45, kRise=.15, kHidden=3, kFront=2.4, kBack=.5, kLean=.21;
    static constexpr int kSides=16;

    /// How bad a side is, from 0. ground(dir,h): metres above `radius` with whatever stands there; false: not known yet, then below zero comes back.
    template<class Ground> double cost(double radius, double side, double lean, const Ground& ground) const {
        using planet::Vec; const Vec e=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up)), n=planet::cross(up,e), ahead=n*std::cos(side)+e*std::sin(side), right=e*std::cos(side)-n*std::sin(side);
        bool known=true; const auto high=[&](double x, double y) { double h=0; if (!ground(planet::normalize(up*radius+right*x+ahead*y),h)) known=false; return h; };      // x to the right of the place, y beyond it
        const double off=std::max(distance*std::sin(lean),distance*.02), foot=high(0,0), under=high(0,-off); if (!known) return -1;
        // The camera is held over the ground it comes to stand on (Course::compose), and still looks along the same line: raised, it sees the place lower in the picture.
        const double eye=std::max(foot+distance*std::cos(lean),under+std::clamp(distance*.12,.012,60.)), down=std::atan2(foot+tall*.5-eye,off)+std::atan2(std::cos(lean),std::sin(lean));
        double sum=std::min(4.,down*down/(.3*.3))*.5;
        // The body: its middle and both sides, low and at the top.
        int hidden=0; for (const double x:{-wide*.5,0.,wide*.5}) for (const double z:{tall*.3,tall}) {
            bool shut=false; for (int i=1;i<=12 && !shut;++i) { const double k=i/13.; shut=high(x*k,-off*(1-k))>eye+(foot+z-eye)*k; } hidden+=shut; }
        sum+=kHidden*hidden/6;
        // The picture round it, column by column: what rises over the middle line and over a plain before the body or beside it hides the place, farther off it is only a high horizon.
        const double line=std::atan2(-std::cos(lean),std::sin(lean)); double front=0, back=0; constexpr int kColumns=4;
        for (int c=-kColumns;c<=kColumns;++c) { const double a=c*(.72/kColumns), s=std::sin(a), t=std::cos(a); double near=-2, far=-2;
            for (const double r:{.06,.12,.2,.3,.45,.65,.9,1.2,1.7,2.5,4.,7.,12.}) { const double l=off*r, up_=std::atan2(high(s*l,t*l-off)-eye,l)-std::max(line,std::atan2(foot-eye,l)); if (r<1.5) near=std::max(near,up_); else far=std::max(far,up_); }
            front+=std::clamp(near/.25,0.,1.); back+=std::clamp((far-.06)/.3,0.,1.); }
        sum+=kFront*front/(2*kColumns+1)+kBack*back/(2*kColumns+1);
        return known ? sum : -1;
    }
    /// What a side costs for being another than the asked one.
    double toll(double side, double lean) const { return kTurn*(1-std::cos(side-heading))*.5+kRise*std::max(0.,tilt-lean)/kLean; }
    /// The best side, the asked one where it is as good; cost below zero: the ground is not known yet.
    template<class Ground> Side best(double radius, const Ground& ground) const {
        Side s{heading,tilt,-1};
        for (int k=0;k<3;++k) { const double lean=std::max(tilt-k*kLean,std::min(tilt,.6)); if (k && s.cost<.6) break;      // from higher up only where no side is free
            for (int i=0;i<kSides;++i) { const double turn=(i+1)/2*(i&1 ? 1 : -1)*(2*planet::kPi/kSides); const double raw=cost(radius,heading+turn,lean,ground), c=raw+toll(heading+turn,lean); if (raw<0) return {heading,tilt,-1};
                if (s.cost<0 || c<s.cost-1e-6) s={heading+turn,lean,c}; } }
        return s;
    }
};
}

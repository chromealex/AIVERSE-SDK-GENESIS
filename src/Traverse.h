#pragma once
// How an animal gets over the ground: what it walks up, what it leaps, what it climbs, where it
// digs. Used by the living world (src/Living.h); renderer-free.
//
//   Body       what a plan's legs can do on its planet (integers, both numeric modes):
//              jump height as in the Jump clip (docs/gait.md), climbing speed as in Climb,
//              the steepest ground it walks and climbs, whether it digs.
//   leap()     looks ahead for a landing place across a gully, a ledge or a strip of water:
//              flat enough to land on, within reach, and with the arc clear of the ground. A
//              smooth slope, however steep, is climbed, not leapt.
//   soil()     how deep the soil lies, 0..1000: thin on slopes and crests, deep on level ground
//              and in hollows.
//
// Limits, explicit on purpose: slopes are read from the height function along the heading;
// there are no trunks or rocks in it, and digging leaves no hole.
#include "BodyPlan.h"
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::traverse {
using I=std::int64_t;

enum class Motion : std::uint8_t { gait, jump, climb, dig };
inline const char* name(Motion m) {
    static const char* n[]={"gait","jump","climb","dig"};
    return n[int(m)];
}

struct Body {
    bool active=false;      // reacts to the ground at all (walkers of a visible size)
    I hipMm=0;              // hip height; half the body depth without legs
    I jumpMm=0;             // apex of a leap above the line from take-off to landing, 0: cannot jump
    I walkPermille=600;     // steepest grade (rise over run) taken in the ordinary gait
    I climbPermille=0;      // steepest grade it climbs; no more than walkPermille: cannot climb
    I climbMmS=0;           // speed along the surface while climbing
    I digMs=0;              // mean time between bouts of digging on deep soil, 0: does not dig
    I turnMilliRadS=3000;   // fastest change of heading on foot: the legs have to step round under the body
    I gravityMg=1000;
};

// Fastest turn on foot in mrad/s, 0.6 sqrt(g/L): steps come at a pace of sqrt(g/L), and each one
// lets the body turn by about as much at any size.
inline I turnLimit(I gravityMg,I hipMm) {
    return std::clamp<I>(bodyplan::isqrt(I(360000)*9810/1000*gravityMg/std::max<I>(hipMm,1)),600,6000);
}

inline Body body(const bodyplan::Plan& p,I gravityMg) {
    using bodyplan::Form; using bodyplan::Niche;
    Body b;
    b.gravityMg=std::max<I>(gravityMg,20);
    b.active=p.viable && (p.niche==Niche::grazer || p.niche==Niche::predator);
    if (!b.active) return b;
    const bool legs=p.legPairs>0 && p.legMm>0 &&
        (p.form==Form::legged || p.form==Form::burrowing || p.form==Form::gliding);
    b.hipMm=std::max<I>(legs ? p.legMm : p.depthMm/2,20);
    // Bone load g M^(1/3) against 500 kg on Earth, as in the gait ladder. Cubed, so it stays
    // integer: 1.6^3 = 4.096 still gallops, 2.6^3 = 17.6 only ambles.
    const I load3=b.gravityMg*b.gravityMg/1000*b.gravityMg/1000*std::max<I>(p.massMg/1000,1)/500000;
    const bool light=load3<=4096, heavy=load3>17576;
    if (legs && light && p.form!=Form::burrowing) b.jumpMm=std::min<I>(500000/b.gravityMg,b.hipMm*3/2);
    // Clawed hunters and low, sprawling bodies keep their grip on steeper ground than hooves do.
    const bool grip=p.niche==Niche::predator || p.sprawl || p.legPairs>2;
    b.walkPermille=heavy ? 450 : grip ? 700 : 600;
    b.climbPermille=heavy ? 0 : !light ? 900 : grip ? 2400 : 1700;
    // Froude 0.05/g^2 (docs/gait.md, Climb): v^2 = Fr g L.
    const I froude=std::clamp<I>(I(50000)*1000000/(b.gravityMg*b.gravityMg),5000,250000);   // 1e6 = 1
    b.climbMmS=std::max<I>(bodyplan::isqrt(froude*9810/1000*b.gravityMg/1000*b.hipMm/1000),30);
    b.turnMilliRadS=turnLimit(b.gravityMg,b.hipMm);
    if (legs && !heavy) b.digMs=p.form==Form::burrowing ? 25000 : 150000;
    return b;
}

// Radians per second an animal of size `scale` can turn at most.
inline float turnRate(const Body& b,float scale) { return float(b.turnMilliRadS)*.001f/std::sqrt(std::max(scale,.01f)); }

inline std::string describe(const Body& b) {
    char s[200];
    std::snprintf(s,sizeof s,"active=%d hip=%lld jump=%lld walk=%lld climb=%lld climbSpeed=%lld turn=%lld dig=%lld",int(b.active),
        (long long)b.hipMm,(long long)b.jumpMm,(long long)b.walkPermille,(long long)b.climbPermille,(long long)b.climbMmS,(long long)b.turnMilliRadS,(long long)b.digMs);
    return s;
}

// The leap of one animal of size `scale`: apex, time in the air, and the crouch before and the
// recovery after it when it starts from a stand (the phases of the Jump clip).
struct Spring { float apex=0, air=0, crouch=0, recover=0; };
inline Spring spring(const Body& b,float scale) {
    Spring s;
    if (b.jumpMm<=0) return s;
    const float g=9.81f*float(b.gravityMg)*.001f, hip=float(b.hipMm)*.001f*scale;
    s.apex=float(b.jumpMm)*.001f*scale;
    const float v=std::sqrt(2*g*s.apex), push=.52f*hip/v;
    s.air=2*v/g;
    s.crouch=std::max(3*push,.15f)+push;
    s.recover=std::max(2*push,.1f)+std::max(3*push,.15f);
    return s;
}
// Height above the straight line from take-off to landing at a share u of the flight.
inline float arc(float apex,float u) { return 4*apex*u*(1-u); }

struct Leap { bool found=false; bool running=false; float distance=0, rise=0; };

// `top(d)`: height of what must be cleared d metres ahead (ground, or the water over it);
// `land(d)`: the animal can stand there. `speed` decides between a running and a standing leap.
template<class Top,class Land>
Leap leap(const Body& b,const Spring& s,float hip,float speed,Top&& top,Land&& land) {
    Leap best;
    if (s.air<=0) return best;
    const float standing=2*s.apex;                      // docs/gait.md: twice the height
    const float natural=std::max(speed*s.air,standing);
    best.running=speed*s.air>1.5f*standing;
    const float lo=std::max(.6f*natural,hip), hi=(best.running ? 1.15f : 1.5f)*natural;
    const float from=top(0.f), foot=.35f*hip, walk=float(b.walkPermille)*.001f;
    float miss=1e9f;
    for (int i=0;i<=8;++i) {
        const float d=lo+(hi-lo)*float(i)*.125f;
        if (std::fabs(d-natural)>=miss || !land(d)) continue;
        const float y=top(d), rise=y-from;
        if (rise>.8f*s.apex || rise<-(2*s.apex+.5f*hip)) continue;
        // Level enough underfoot where it comes down and where it runs out.
        if (std::fabs(top(d+foot)-y)>walk*foot || std::fabs(top(d+3*foot)-y)>walk*3*foot) continue;
        // The arc clears the ground, and there is something to clear: a smooth slope is no reason to leap.
        bool clear=true;
        float broken=0;
        for (int k=1;k<8 && clear;++k) {
            const float u=float(k)*.125f, line=from+rise*u, ground=top(d*u);
            clear=line+arc(s.apex,u)>=ground;
            broken=std::max(broken,std::fabs(ground-line));
        }
        if (!clear || broken<.15f*hip) continue;
        miss=std::fabs(d-natural);
        best.found=true; best.distance=d; best.rise=rise;
    }
    return best;
}

template<class H>
I soil(const H& height,float x,float z) {
    constexpr float r=3;
    const float h=height(x,z), e=height(x+r,z), w=height(x-r,z), n=height(x,z+r), s=height(x,z-r);
    const float grade=dmath::hypot(e-w,n-s)/(2*r);
    const float hollow=(e+w+n+s)*.25f-h;                // positive in a hollow, metres over 3 m
    return I(std::clamp(1000.f-1800.f*grade+1500.f*hollow,0.f,1000.f));
}

} // namespace aiverse::genesis::traverse

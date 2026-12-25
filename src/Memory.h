#pragma once
// GENESIS memory: what an animal of a niche remembers about the player and about places.
//
// Living.h keeps the memories; this header says, from the body plan and behaviour, how long
// they last and how they spread. Nothing is keyed by a preset name. Integer arithmetic only,
// so the numbers are identical in both numeric modes.
//
//   span      a fear or a dangerous place fades over a span that grows with body (and brain)
//             size as M^1/4: about half a year for a deer, four to five months for a wolf, seven
//             weeks for a crow; cold-blooded animals forget in days, insects in a day
//   fear      a kill in front of the herd frightens most, a blow or a charge less, being chased
//             a little; a warm-blooded animal takes a fright harder than a cold-blooded one
//   learning  what one member lives through, the group learns: a herd sees it all, a flock
//             much of it, a school a little, a solitary animal learns alone; trust earned by
//             feeding one animal spreads to its herd mates by the same share
//   places    kills mark the ground: herds and flocks keep away from such places and watch
//             harder there while they remember them; packs avoid where the player killed
//             one of theirs
#include "Behavior.h"
#include "BodyPlan.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::memory {
using I=std::int64_t;
using bodyplan::Niche;

struct Params {
    bool present=false;
    I spanDays=0;          // memories fade to 1/e over this many planet days
    I learnPermille=0;     // share of one member's experience the rest of its group takes on
    I fearKill=0;          // fear from seeing a group member killed by the player (1000: full)
    I fearStrike=0;        // fear from a blow, a scare or a charge
    I fearChase=0;         // fear from fleeing the player once
    I avoidPermille=0;     // how hard it keeps off a remembered dangerous place (0: does not)
    I vigilancePermille=0; // extra alert range in a dangerous place, at full danger
};

inline Params derive(const bodyplan::Plan& p,const behavior::Params& b) {
    Params m;
    if (!p.viable || !b.present) return m;
    m.present=true;
    const I r2=bodyplan::isqrt(std::clamp<I>(p.massMg,1,I(1)<<40));
    const I m4=std::max<I>(bodyplan::isqrt(r2*1000000)*1000/31623,1);   // kg^(1/4), permille
    const bool warm=p.thermo==bodyplan::Thermo::endotherm;
    const bool exo=p.skeleton==bodyplan::Skeleton::exo;
    if (exo) m.spanDays=1;
    else if (warm) m.spanDays=60*m4/1000;
    else if (p.niche==Niche::swimmer) m.spanDays=5*m4/1000;
    else m.spanDays=10*m4/1000;
    m.spanDays=std::max<I>(m.spanDays,1);
    switch (p.niche) {
        case Niche::grazer: m.learnPermille=b.groupMm>0 ? 800 : 0; break;
        case Niche::predator: m.learnPermille=b.groupMm>0 ? 900 : 0; break;   // a pack hunts and learns together
        case Niche::flyer: m.learnPermille=600; break;
        case Niche::swimmer: m.learnPermille=300; break;
        case Niche::crawler: m.learnPermille=0; break;
    }
    const I scale=exo ? 300 : warm ? 1000 : 600;
    m.fearKill=scale;
    m.fearStrike=scale/2;
    m.fearChase=scale*15/100;
    m.avoidPermille=exo ? 200 : warm ? 1000 : 500;
    m.vigilancePermille=warm ? 800 : 400;
    return m;
}

inline std::string describe(const Params& m) {
    char line[200];
    std::snprintf(line,sizeof line,"present=%d span=%lldd learn=%lld fear=%lld/%lld/%lld avoid=%lld vigilance=%lld",int(m.present),
        (long long)m.spanDays,(long long)m.learnPermille,(long long)m.fearKill,(long long)m.fearStrike,(long long)m.fearChase,
        (long long)m.avoidPermille,(long long)m.vigilancePermille);
    return line;
}

} // namespace aiverse::genesis::memory

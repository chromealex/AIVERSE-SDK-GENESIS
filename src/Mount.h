#pragma once
// GENESIS mounts and working animals: what a kept animal can carry, pull and how fast it goes
// with a load, on the planet where it is used.
//
// A body plan (BodyPlan.h) is built for its home planet: bones and muscles hold the animal's
// own weight there with some reserve. A rider, a pack or a cart spends that reserve. Integer,
// so the numbers are the same in both numeric modes.
//
//   Carry      the legs hold (1 + reserve) x the animal's home weight. On a planet with gravity
//              gH the animal and its load weigh (M + L) gH, so L = M ((1 + r) gN / gH - 1).
//              Comfortable reserve 25 % for four legs (a horse with rider and saddle), 18 % for
//              two, 30 % for six or more; the short-term limit is 40 %. A breed bred heavier than
//              its plan keeps a smaller reserve: bone strength grows as M^3/4 (elastic
//              similarity, McMahon), weight as M, so r x (plan mass / breed mass)^1/4.
//              On a heavier world than its home a plan may not carry anything: past its
//              comfortable reserve it does not gallop, past the short-term one it only walks.
//   Ride       a rider fits when the comfortable load holds the rider's weight and the back is
//              high enough to sit on (a leg at least 40 % of the rider's leg).
//   Speed      walk, trot and gallop at Froude numbers 0.25, 1 and 6: v = sqrt(Fr g legLength)
//              on the planet where it runs. Load slows the gallop by a quarter at the comfortable
//              limit; above it the animal only trots, above the short-term limit it only walks.
//   Endurance  the cost of carrying grows with the mass moved (Taylor's loaded running): range
//              and stamina scale by M / (M + L).
//   Pull       a draught animal pulls 12 % of its home weight all day. On wheels (rolling 0.03),
//              a sled on snow (0.06) or a drag on ground (0.4) that moves (pull / (c gH)) of mass
//              on the flat; a slope adds its grade to c.
//   Jump       muscles are rated for the home planet: height 0.6 m x gN / gH x M / (M + L).
//   Flight     a flyer lifts a load only from its spare power: (flight index - 600) / 2000 of its
//              mass (an Earth crow about 80 g); nobody rides it unless that holds a rider.
//
// Model limitations, explicit on purpose:
// - One reserve per leg count; posture, saddles and gait-specific bone stress are not modelled.
// - Pull is the sustained force; a start from rest, a bog or ice are outside it.
// - Limbless, radial and tentacled bodies, and swimmers, carry nothing on land here.
#include "BodyPlan.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::mount {
using I=std::int64_t;
using bodyplan::Niche;

// The plan's numbers a mount needs, and the gravity of the planet it was built for.
struct Body {
    Niche niche=Niche::grazer;
    bodyplan::Form form=bodyplan::Form::legged;
    I massMg=0, legMm=0;
    int legs=4;
    I flightPermille=0;
    I homeGravityMg=1000;
};

inline Body body(const bodyplan::Plan& p,I homeGravityMg) {
    Body b;
    b.niche=p.niche; b.form=p.form;
    b.massMg=p.massMg; b.legMm=p.legMm;
    b.legs=p.form==bodyplan::Form::legged || p.form==bodyplan::Form::burrowing ? p.legPairs*2 : 0;
    b.flightPermille=p.flightPermille;
    b.homeGravityMg=std::clamp<I>(homeGravityMg,100,5000);
    return b;
}

enum class Cart : std::uint8_t { wheels, sled, drag };
inline I rolling(Cart c) { return c==Cart::wheels ? 30 : c==Cart::sled ? 60 : 400; }   // permille

struct Use {
    I gravityMg=1000;          // planet where it works
    I massPermille=1000;       // breed mass relative to the plan (husbandry::massPermille)
    I lengthPermille=1000;     // breed length relative to the plan (husbandry::lengthPermille)
    I loadMg=0;                // rider and pack
    I riderMg=75000000;        // the would-be rider (for `rideable`)
    I riderLegMm=900;
    Cart cart=Cart::wheels;
    I gradePermille=0;         // slope for the pull, rise per run
};

struct Capacity {
    I massMg=0;                // the animal
    I comfortMg=0;             // all-day load
    I limitMg=0;               // short-term load
    bool rideable=false;
    bool canWork=false;        // carries or pulls anything at all here
    I walkMmS=0, trotMmS=0, gallopMmS=0;   // with the load, 0: gait not possible
    I topMmS=0;                // fastest gait possible with the load
    I endurancePermille=1000;  // stamina and range with the load
    I pullMn=0;                // sustained pull, millinewtons
    I towMg=0;                 // mass it moves on the flat or the slope with that pull
    I jumpMm=0;
    I flightLoadMg=0;          // flyers: what it can lift
    std::string json() const;
};

inline I reserve(int legs,bool limit) {
    if (legs<=0) return 0;
    if (limit) return 400;
    return legs<=2 ? 180 : legs>=6 ? 300 : 250;
}

inline Capacity capacity(const Body& b,const Use& u) {
    Capacity c;
    const I gN=b.homeGravityMg, gH=std::clamp<I>(u.gravityMg,100,5000);
    const I M=b.massMg*std::max<I>(u.massPermille,1)/1000;
    c.massMg=M;
    const bool walker=b.legs>0 && b.niche!=Niche::swimmer;
    const I len=std::max<I>(u.lengthPermille,1);
    const I bulk=std::max<I>(bodyplan::isqrt(bodyplan::isqrt(std::max<I>(u.massPermille,1)*1000000000)),1);  // (M/plan)^1/4 x1000
    // Permille of M the legs hold here: comfortable and short-term.
    auto held=[&](bool limit) -> I { return walker ? (1000+reserve(b.legs,limit)*1000/bulk)*gN/gH : 0; };
    const I hc=held(false), hl=held(true);
    c.comfortMg=std::max<I>(0,M*(hc-1000)/1000);
    c.limitMg=std::max<I>(0,M*(hl-1000)/1000);
    const I L=std::max<I>(u.loadMg,0);
    // Legs and gaits: v = sqrt(Fr g l), g in mm/s² (1 g = 9807 mm/s²).
    const I leg=std::max<I>(b.legMm*len/1000,1);
    const I g=9807*gH/1000;
    auto froude=[&](I frPermille) { return bodyplan::isqrt(frPermille*g/1000*leg); };
    if (walker && M>0) {
        const I d=1000+L*1000/M;   // weight the legs carry, permille of the animal's own
        if (d<=hc) {
            // Every gait; a full comfortable load costs a quarter of the gallop.
            const I slow=hc>1000 ? 250*(d-1000)/(hc-1000) : 0;
            c.walkMmS=froude(250);
            c.trotMmS=froude(1000);
            c.gallopMmS=froude(6000)*(1000-slow)/1000;
        } else if (d<=hl) {
            // Over the comfortable load: no gallop, the trot slows to half at the limit.
            c.walkMmS=froude(250);
            c.trotMmS=froude(1000)*(1000-500*(d-hc)/std::max<I>(hl-hc,1))/1000;
        } else if (d*2<=hl*3) {
            // Past the short-term limit (or its own weight on a heavy world): a slow walk.
            c.walkMmS=froude(250)*hl/d;
        }
        c.topMmS=std::max({c.walkMmS,c.trotMmS,c.gallopMmS});
        c.endurancePermille=M>0 ? M*1000/(M+L) : 0;
        // Pull: 12 % of the home weight, mN (mg * mm/s² / 1e6 = mN).
        // A body that cannot hold its own weight comfortably here pulls nothing.
        c.pullMn=hc>=1000 ? M*120/1000*(9807*gN/1000)/1000000 : 0;
        const I resist=rolling(u.cart)+std::max<I>(u.gradePermille,0);
        c.towMg=c.pullMn*1000/std::max<I>(resist*9807/1000*gH/1000,1)*1000;   // N/(c g) in mg
        c.jumpMm=600*gN/gH*M/std::max<I>(M+L,1);
        c.canWork=c.comfortMg>0;
    }
    if (b.niche==Niche::flyer) c.flightLoadMg=std::max<I>(0,b.flightPermille-600)*M/2000;
    const bool sits=b.legMm*len/1000*1000>=u.riderLegMm*400;
    c.rideable=walker && sits && c.comfortMg>=u.riderMg;
    if (b.niche==Niche::flyer && c.flightLoadMg>=u.riderMg) c.rideable=true;
    return c;
}

inline std::string Capacity::json() const {
    char s[512];
    std::snprintf(s,sizeof s,"{\"massG\":%lld,\"comfortG\":%lld,\"limitG\":%lld,\"rideable\":%s,\"canWork\":%s,"
        "\"walkMmS\":%lld,\"trotMmS\":%lld,\"gallopMmS\":%lld,\"topMmS\":%lld,\"endurancePermille\":%lld,"
        "\"pullMn\":%lld,\"towG\":%lld,\"jumpMm\":%lld,\"flightLoadG\":%lld}",
        (long long)(massMg/1000),(long long)(comfortMg/1000),(long long)(limitMg/1000),rideable ? "true" : "false",
        canWork ? "true" : "false",(long long)walkMmS,(long long)trotMmS,(long long)gallopMmS,(long long)topMmS,
        (long long)endurancePermille,(long long)pullMn,(long long)(towMg/1000),(long long)jumpMm,(long long)(flightLoadMg/1000));
    return s;
}

} // namespace aiverse::genesis::mount

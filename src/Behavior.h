#pragma once
// GENESIS behaviour: how an animal of a niche moves on this planet.
//
// The body plan (BodyPlan.h) says what an animal is; this header says how it
// behaves, from the same numbers. Nothing is keyed by a preset name.
//
//   walkers   (grazer, predator, endoskeletal crawler)
//             cruise and sprint at fixed Froude numbers, v = sqrt(Fr g L_leg):
//             heavier worlds walk faster on the same legs, lighter ones lope
//   exo legs  (insect-like crawlers) a few body lengths per second, more legs faster
//   flyers    the minimum-power airspeed of the wing, v ~ sqrt(2 m g / (rho S)):
//             thin air and strong gravity mean fast, flapping flight; dense air and
//             a light world mean slow soaring; tidal-lock winds keep them low
//   swimmers  carried by water, so gravity does not matter: speed in body lengths
//             per second, tail-beat at a Strouhal-like 0.6 L per beat; soft
//             arms jet in bursts, bells drift at a fifth of a length per second
//   limbless  body waves push like a leg a sixth of the body long
//   gliders   climb, then glide down from the canopy, never flapping
//   cold      ectotherms slow down below 30 C and barely move near freezing;
//             endotherms keep their pace
//   oxygen    aerobic endurance of a chase grows with the O2 partial pressure
//   light     detection range: eyes grow for a dim star (BodyPlan.h), so range
//             falls only with what bigger eyes cannot make up; eyeless plans hear
//             and smell at a fraction of it
//
// The tactics follow the plan too: warm-blooded predators run their prey down
// (pursuit), cold-blooded ones wait and lunge (ambush); grazers keep a herd and
// flee together, swimmers school, flyers flock loosely around a roost.
//
// Integer arithmetic only (mm, mm/s, ms, permille), so the parameters are
// identical in both numeric modes. A scene turns them into floats for motion.
#include "BodyPlan.h"
#include <algorithm>
#include <cstdint>

namespace aiverse::genesis::behavior {
using I=std::int64_t;
using bodyplan::Niche;

enum class Tactic { graze, pursue, ambush, soar, flap, school, forage };

inline const char* name(Tactic t) {
    switch (t) {
        case Tactic::graze: return "graze";
        case Tactic::pursue: return "pursue";
        case Tactic::ambush: return "ambush";
        case Tactic::soar: return "soar";
        case Tactic::flap: return "flap";
        case Tactic::school: return "school";
        case Tactic::forage: return "forage";
    }
    return "graze";
}

struct Params {
    Niche niche=Niche::grazer;
    bool present=true;      // false: the niche has no animals on this planet
    Tactic tactic=Tactic::graze;
    I cruiseMmS=0;          // everyday speed
    I sprintMmS=0;          // flight from danger, the rush of a hunt, a dive
    I enduranceMs=0;        // how long a sprint lasts
    I restMs=0;             // recovery after a sprint
    I senseMm=0;            // detection range of a threat or of prey
    I groupMm=0;            // keeps within this of its group (0: solitary)
    I spacingMm=0;          // personal distance inside the group
    I turnMilliRadS=0;      // heading change per second at cruise
    I heightMm=0;           // flyers: cruise height above ground; swimmers: depth below the surface
    I beatMilliHz=0;        // stride, wingbeat or tail-beat frequency at cruise
    I glidePermille=0;      // flyers: share of time gliding between flaps
    I activityPermille=1000;// ectotherms in the cold move less (and slower)
};

namespace detail {
inline I froude(I fr_permille,I gravity_mg,I legMm) {
    // v = sqrt(Fr g L) in mm/s, g = 9810 mm/s^2 per 1000 milli-g.
    const I g=9810*std::clamp<I>(gravity_mg,100,5000)/1000;
    return bodyplan::isqrt(fr_permille*g/1000*std::max<I>(legMm,5));
}
// Ectotherm activity: 1000 at 30 C and above, 0.15 at or below 0 C, linear between.
inline I activity(bodyplan::Thermo t,I temperatureC) {
    if (t==bodyplan::Thermo::endotherm) return 1000;
    return std::clamp<I>(150+(std::clamp<I>(temperatureC,0,30))*850/30,150,1000);
}
} // namespace detail

// Behaviour of a plan on its planet. `legMm` overrides the plan's leg (a scene that
// draws another body for the niche keeps the gait of the body it draws).
inline Params derive(const bodyplan::Plan& p,const bodyplan::Environment& e,I legMm=-1) {
    using namespace bodyplan;
    const auto f=factors(e);
    Params b;
    b.niche=p.niche;
    b.present=p.viable;
    const I L=std::max<I>(p.lengthMm,1);
    const bool limbless=p.form==bodyplan::Form::limbless;
    const I leg=legMm>0 ? legMm : limbless ? std::max<I>(L*16/100,1) : std::max<I>(p.legMm,1);
    b.activityPermille=detail::activity(p.thermo,f.temperature);
    const I act=b.activityPermille;
    // What the eyes see: sight is the dimming of the light; bigger eyes make up for it
    // (eye ~ sight^-0.5, BodyPlan.h), range ~ eye * sight^0.5, clamped by the eye range.
    const I seen=p.eyes>0 ? std::clamp<I>(mul(sqrtP(f.sight),std::clamp<I>(p.eyePermille,300,4000)),150,1500) : 300;
    // Aerobic endurance: the O2 partial pressure feeds the muscles.
    const I aerobic=sqrtP(std::clamp<I>(f.oxygen,50,3000));
    switch (p.niche) {
        case Niche::grazer: {
            // Froude 0.32 at a walk, 5.15 at a sprint: the legs of a body whose size
            // fits its mass are a fifth shorter than they were, the pace is the same.
            b.tactic=Tactic::graze;
            b.cruiseMmS=mul(detail::froude(322,e.gravity_mg,leg),act);
            b.sprintMmS=mul(detail::froude(5150,e.gravity_mg,leg),act);
            b.enduranceMs=mul(mul(14000,aerobic),act);
            b.restMs=6000;
            b.senseMm=mul(16*L,seen);
            b.groupMm=6*L;
            b.spacingMm=L*12/10;
            b.turnMilliRadS=1200;
            b.beatMilliHz=b.cruiseMmS*1000/std::max<I>(leg*15/10,1);
            break;
        }
        case Niche::predator: {
            // Warm blood runs prey down; cold blood saves energy and lunges from cover.
            const bool warm=p.thermo==Thermo::endotherm;
            b.tactic=warm ? Tactic::pursue : Tactic::ambush;
            b.cruiseMmS=mul(detail::froude(warm ? 322 : 155,e.gravity_mg,leg),act);
            b.sprintMmS=mul(detail::froude(warm ? 6440 : 8370,e.gravity_mg,leg),act);
            b.enduranceMs=warm ? mul(mul(9000,aerobic),act) : mul(2500,act);
            b.restMs=warm ? 7000 : 12000;
            b.senseMm=mul(warm ? 30*L : 8*L,seen);
            b.groupMm=warm ? 10*L : 0;     // pack or lone hunter
            b.spacingMm=L*2;
            b.turnMilliRadS=1500;
            b.beatMilliHz=b.cruiseMmS*1000/std::max<I>(leg*15/10,1);
            break;
        }
        case Niche::flyer: {
            // Minimum-power airspeed, v^2 = 2 m g / (rho S); S = 0.7 * wing^2 (two wings of
            // length wingMm, chord 0.35 wingMm). Earth crow: about 11 m/s.
            const I w=std::max<I>(p.wingMm,5);
            const I rho=std::max<I>(f.density,20);               // permille of Earth air
            const I q=std::min<I>(p.massMg,4000000000)*f.gravity/rho;   // mg, gravity and air folded
            const I v2=q*22880/std::max<I>(w*w,1);              // (m/s)^2 * 1000
            b.cruiseMmS=std::clamp<I>(isqrt(v2*1000),500,60000);
            b.sprintMmS=b.cruiseMmS*22/10;                      // a stoop or an escape dive
            b.enduranceMs=mul(mul(20000,aerobic),act);
            b.restMs=4000;
            b.senseMm=mul(40*L,seen);
            b.groupMm=25*L;
            b.spacingMm=3*L;
            // Hard flight (power index > 1) flaps all the time; easy flight soars.
            const I index=std::max<I>(p.flightPermille,1);
            b.glidePermille=std::clamp<I>(1300-index*8/10,0,850);
            b.tactic=b.glidePermille>=400 ? Tactic::soar : Tactic::flap;
            // Lower over a windy terminator or under hard flight.
            b.heightMm=std::clamp<I>(divp(14000,sqrtP(index))*1000/std::max<I>(f.wind,1),3000,40000);
            b.turnMilliRadS=std::clamp<I>(b.cruiseMmS*1000/std::max<I>(12*L,1),300,3000);   // radius ~ 12 L
            // Wing-beat ~ 4 Hz for a crow, faster for small bodies and hard flight.
            b.beatMilliHz=std::clamp<I>(mul(mul(4000,sqrtP(index)),sqrtP(214*1000/L)),500,60000);
            if (p.form==bodyplan::Form::gliding) {
                // Glides from tree to tree: no wingbeat, low over the canopy.
                b.glidePermille=1000;
                b.tactic=Tactic::soar;
                b.heightMm=std::clamp<I>(L*60,2000,12000);
                b.beatMilliHz=0;
                b.sprintMmS=b.cruiseMmS*14/10;
                b.groupMm=6*L;
            }
            else if (p.wingPairs==0) b.present=false;
            break;
        }
        case Niche::crawler: {
            b.tactic=Tactic::forage;
            if (p.skeleton==Skeleton::exo) {
                // Insects: about 3 body lengths per second, one more for each pair beyond three.
                b.cruiseMmS=mul(L*(3+std::max(p.legPairs-3,0)),act);
                b.sprintMmS=b.cruiseMmS*3;
            } else {
                // Sprawling endoskeletal crawlers walk like small walkers.
                b.cruiseMmS=mul(detail::froude(250,e.gravity_mg,leg),act);
                b.sprintMmS=mul(detail::froude(2500,e.gravity_mg,leg),act);
            }
            b.cruiseMmS=std::max<I>(b.cruiseMmS,1);
            b.sprintMmS=std::max<I>(b.sprintMmS,2);
            b.enduranceMs=1500;
            b.restMs=2500;
            b.senseMm=std::max<I>(mul(60*L,seen),300);   // a hoof is felt through the ground too
            b.groupMm=0;
            b.spacingMm=L*2;
            b.turnMilliRadS=2500;
            b.beatMilliHz=b.cruiseMmS*1000/std::max<I>(leg,1);
            break;
        }
        case Niche::swimmer: {
            b.tactic=Tactic::school;
            // Water carries the body: body lengths per second, warm blood swims twice as fast.
            const I perL=p.thermo==Thermo::endotherm ? 2000 : 1000;
            b.cruiseMmS=std::max<I>(mul(mul(L,perL),act),20);
            b.sprintMmS=b.cruiseMmS*4;
            b.enduranceMs=mul(mul(6000,aerobic),act);
            b.restMs=3000;
            b.senseMm=mul(12*L,seen);
            b.groupMm=5*L;
            b.spacingMm=L;
            b.heightMm=std::max<I>(L*2,300);   // keeps this far below the surface
            b.turnMilliRadS=1500;
            b.beatMilliHz=b.cruiseMmS*1000/std::max<I>(L*6/10,1);
            if (p.form==bodyplan::Form::tentacled) {
                // A jet: slow cruise, a long burst, then rest; hunts alone.
                b.cruiseMmS=std::max<I>(b.cruiseMmS*6/10,20);
                b.sprintMmS=b.cruiseMmS*6;
                b.groupMm=0;
                b.beatMilliHz=b.cruiseMmS*1000/std::max<I>(L*12/10,1);
            }
            if (p.form==bodyplan::Form::radial) {
                // A bell pulses and drifts with the water in a loose swarm.
                b.cruiseMmS=std::max<I>(mul(L,200),5);
                b.sprintMmS=b.cruiseMmS*2;
                b.groupMm=12*L;
                b.spacingMm=2*L;
                b.heightMm=std::max<I>(L,200);
                b.beatMilliHz=std::clamp<I>(mul(400,sqrtP(divp(1000,L))),300,3000);   // 1.2 Hz at 11 cm
            }
            break;
        }
    }
    return b;
}

inline std::string json(const Params& b) {
    const auto n=[](I x){ return std::to_string(x); };
    return std::string("{\"niche\":\"")+bodyplan::name(b.niche)+"\",\"present\":"+(b.present ? "true" : "false")+
        ",\"tactic\":\""+name(b.tactic)+"\",\"cruiseMmS\":"+n(b.cruiseMmS)+",\"sprintMmS\":"+n(b.sprintMmS)+
        ",\"enduranceMs\":"+n(b.enduranceMs)+",\"restMs\":"+n(b.restMs)+",\"senseMm\":"+n(b.senseMm)+
        ",\"groupMm\":"+n(b.groupMm)+",\"spacingMm\":"+n(b.spacingMm)+",\"turnMilliRadS\":"+n(b.turnMilliRadS)+
        ",\"heightMm\":"+n(b.heightMm)+",\"beatMilliHz\":"+n(b.beatMilliHz)+",\"glidePermille\":"+n(b.glidePermille)+
        ",\"activityPermille\":"+n(b.activityPermille)+"}";
}
} // namespace aiverse::genesis::behavior

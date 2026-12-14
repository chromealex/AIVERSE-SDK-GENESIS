#pragma once
// GENESIS social life: how the animals of a niche live together on this planet.
//
// Behavior.h says how an animal moves; this header says who it lives with, who leads, when it
// breeds and how it raises its young, from the body plan, the behaviour and the planet's seasons.
// Nothing is keyed by a preset name. Integer arithmetic only, so the numbers are identical in
// both numeric modes; Living.h turns them into herds that the player meets.
//
//   reproduction  gestation or incubation grows with body mass as M^1/4 (deer about 190 days,
//                 wolf 55, crow 18), shorter for altricial hunters; litter or clutch from niche
//                 and size (one calf, a litter of pups, a clutch of eggs, a spawn)
//   seasons       on a world with seasons births land in spring, so mating starts one gestation
//                 earlier; stronger seasons give a shorter window; a tidally locked or
//                 seasonless world breeds all year round
//   care          herd mothers keep their calf at heel, packs and birds feed the young
//                 together, cold-blooded and exoskeletal animals and spawning swimmers do not
//                 care at all; weaning and maturity grow with gestation
//   hierarchy     packs are strictly ranked (an alpha pair breeds), warm-blooded herds follow a
//                 matriarch and their males rank by size, flocks rank loosely, schools not at all
//   territory     a pack or a solitary animal holds the land it needs: the area per group at
//                 the game density, so territories tile the map instead of overlapping
//   display       horned or big warm-blooded grazers spar in the rut, birds sing, packs posture;
//                 a male in the rut or a mother with young stands up to a big intruder
//   dimorphism    polygynous herd males grow larger (more so in big species), monogamous packs
//                 barely differ, cold-blooded ambushers have the bigger females
#include "Behavior.h"
#include "BodyPlan.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::social {
using I=std::int64_t;
using bodyplan::Niche;

enum class Mating : std::uint8_t { polygyny, monogamy, promiscuity };
enum class Care : std::uint8_t { none, mother, both, group };
enum class Leader : std::uint8_t { none, matriarch, alpha };
enum class Display : std::uint8_t { none, spar, song, posture };

inline const char* name(Mating m) { static const char* n[]={"polygyny","monogamy","promiscuity"}; return n[int(m)]; }
inline const char* name(Care c) { static const char* n[]={"none","mother","both","group"}; return n[int(c)]; }
inline const char* name(Leader l) { static const char* n[]={"none","matriarch","alpha"}; return n[int(l)]; }
inline const char* name(Display d) { static const char* n[]={"none","spar","song","posture"}; return n[int(d)]; }

struct Params {
    bool present=false;
    Mating mating=Mating::promiscuity;
    Care care=Care::none;
    Leader leader=Leader::none;
    Display display=Display::none;
    I gestationDays=0;       // gestation or incubation, planet days
    I litter=1;              // young per birth (a clutch, a spawn)
    I careDays=0;            // weaning or fledging: young stay at their mother's side
    I maturityDays=0;        // young are full grown (and leave the young class)
    // Breeding window in permille of the year, from midwinter (0). Births follow one gestation later.
    I matingStart=0, matingLength=1000;
    I birthStart=0, birthLength=1000;
    I youngPermille=0;       // share of a herd's slots that can be young
    I femalePermille=500;    // share of adult females
    I malePermille=1000;     // adult male size relative to females (dimorphism)
    I rankPermille=0;        // steepness of the dominance order (0: none, 1000: strictly linear)
    I territoryMm=0;         // radius held by a pack or a solitary animal (0: not territorial)
    I defendMassMg=0;        // stands up to an intruder lighter than this (mother, rut male); 0: never
};

inline I mod1000(I x) { return ((x%1000)+1000)%1000; }

// Social life of a plan on its planet.
//   seasonPermille  strength of the seasons where it lives (Earth mid-latitudes 1000, none 0)
//   yearDays        local days per year
//   groupsPerKm2Milli  game density of its groups in thousandths per km² (Living.h), tiles territories
inline Params derive(const bodyplan::Plan& p,const behavior::Params& b,I seasonPermille=1000,I yearDays=365,I groupsPerKm2Milli=0) {
    Params s;
    if (!p.viable || !b.present) return s;
    s.present=true;
    // Fourth root of the mass in kilograms, permille (1 kg: 1000, 70 kg: 2893, 0.4 kg: 795).
    const I r2=bodyplan::isqrt(std::clamp<I>(p.massMg,1,I(1)<<40));
    const I m4=std::max<I>(bodyplan::isqrt(r2*1000000)*1000/31623,1);
    const bool warm=p.thermo==bodyplan::Thermo::endotherm;
    const bool exo=p.skeleton==bodyplan::Skeleton::exo;
    const bool social=b.groupMm>0;
    const I kg=p.massMg/1000000;
    switch (p.niche) {
        case Niche::grazer:
            s.gestationDays=warm ? 67*m4/1000 : 60*m4/1000;
            s.litter=warm ? (p.massMg<10000000 ? 2 : 1) : 12;
            if (warm) {
                s.care=Care::mother;
                s.careDays=s.gestationDays*6/10;
                s.maturityDays=s.gestationDays*2;
                s.mating=social ? Mating::polygyny : Mating::monogamy;
                s.leader=social ? Leader::matriarch : Leader::none;
                s.rankPermille=social ? 600 : 0;
                s.display=(p.hornMm>0 || p.massMg>=20000000) ? Display::spar : Display::posture;
                s.femalePermille=social ? 700 : 500;
                // Harem males: up to +40 % in big species (red deer, bison), little in small ones.
                s.malePermille=social ? 1000+std::clamp<I>(kg*4,40,400) : 1050;
                s.youngPermille=social ? 250 : 300;
                s.defendMassMg=p.massMg;     // a mother takes on what is not much heavier than her
            } else {
                s.care=Care::none;
                s.mating=Mating::promiscuity;
                s.maturityDays=s.gestationDays*4;
            }
            break;
        case Niche::predator: {
            const bool pursuit=b.tactic==behavior::Tactic::pursue;
            if (warm) {
                // Altricial pups: short gestation, long dependence.
                s.gestationDays=23*m4/1000;
                s.litter=pursuit ? 5 : 2;
                s.care=pursuit ? Care::group : Care::mother;
                s.careDays=s.gestationDays*3;
                s.maturityDays=s.gestationDays*7;
                s.mating=Mating::monogamy;
                s.leader=pursuit ? Leader::alpha : Leader::none;
                s.rankPermille=pursuit ? 900 : 0;
                s.display=Display::posture;
                s.malePermille=pursuit ? 1080 : 1150;
                s.youngPermille=pursuit ? 300 : 0;
                s.defendMassMg=p.massMg*3;
            } else {
                s.gestationDays=60*m4/1000;
                s.litter=20;
                s.care=Care::none;
                s.maturityDays=s.gestationDays*5;
                s.mating=Mating::promiscuity;
                s.malePermille=900;          // bigger females (crocodilians aside, most reptiles)
            }
            break;
        }
        case Niche::flyer:
            s.gestationDays=warm ? 23*m4/1000 : 30*m4/1000;
            s.litter=warm ? 4 : 8;
            s.care=warm ? Care::both : Care::none;
            s.careDays=warm ? s.gestationDays*2 : 0;
            s.maturityDays=s.gestationDays*8;
            s.mating=warm ? Mating::monogamy : Mating::promiscuity;
            s.rankPermille=social ? 300 : 0;
            s.display=warm ? Display::song : Display::none;
            s.youngPermille=0;               // fledglings stay at the nest, not in the flock
            break;
        case Niche::crawler:
            s.gestationDays=exo ? 10 : 30*m4/1000;
            s.litter=exo ? 50 : 6;
            s.care=Care::none;
            s.maturityDays=s.gestationDays*6;
            s.mating=Mating::promiscuity;
            break;
        case Niche::swimmer:
            s.gestationDays=warm ? 67*m4/1000 : 5;
            s.litter=warm ? 1 : 1000;
            s.care=warm ? Care::mother : Care::none;
            s.careDays=warm ? s.gestationDays : 0;
            s.maturityDays=warm ? s.gestationDays*3 : 300*m4/1000;
            s.mating=warm ? Mating::polygyny : Mating::promiscuity;
            s.leader=warm ? Leader::matriarch : Leader::none;
            s.youngPermille=warm ? 200 : 0;
            break;
    }
    s.gestationDays=std::max<I>(s.gestationDays,3);
    s.maturityDays=std::max<I>(s.maturityDays,s.careDays+1);
    // Seasons: births centred on spring (300 permille after midwinter), the window narrows
    // as the seasons sharpen (Earth: about a fifth of the year). No seasons: all year round.
    const I season=std::clamp<I>(seasonPermille,0,2000);
    const I year=std::max<I>(yearDays,1);
    if (season>0) {
        s.birthLength=std::clamp<I>(1000-season*8/10,120,1000);
        s.birthStart=mod1000(300-s.birthLength/2);
        s.matingLength=s.birthLength;
        s.matingStart=mod1000(s.birthStart-s.gestationDays*1000/year);
    }
    // Territories tile the land at the group density: the circle of a group's share of area.
    const bool territorial=(p.niche==Niche::predator && warm) || (p.niche==Niche::grazer && !social && warm);
    if (territorial && groupsPerKm2Milli>0)   // r = sqrt(A / pi), A = 1e6 m^2 per group density
        s.territoryMm=std::clamp<I>(bodyplan::isqrt(I(1000000000000000000)/(groupsPerKm2Milli*3142)),5000,5000000);
    return s;
}

// Integer summary (CTest compares it across numeric modes).
inline std::string describe(const Params& s) {
    char line[400];
    std::snprintf(line,sizeof line,"present=%d mating=%s care=%s leader=%s display=%s gestation=%lldd litter=%lld care=%lldd maturity=%lldd "
        "mate=%lld+%lld birth=%lld+%lld young=%lld female=%lld male=%lld rank=%lld territory=%lldm defend=%lldg",
        int(s.present),name(s.mating),name(s.care),name(s.leader),name(s.display),(long long)s.gestationDays,(long long)s.litter,
        (long long)s.careDays,(long long)s.maturityDays,(long long)s.matingStart,(long long)s.matingLength,(long long)s.birthStart,
        (long long)s.birthLength,(long long)s.youngPermille,(long long)s.femalePermille,(long long)s.malePermille,(long long)s.rankPermille,
        (long long)(s.territoryMm/1000),(long long)(s.defendMassMg/1000));
    return line;
}

inline std::string json(const Params& s) {
    const auto n=[](I x){ return std::to_string(x); };
    return std::string("{\"present\":")+(s.present ? "true" : "false")+",\"mating\":\""+name(s.mating)+"\",\"care\":\""+name(s.care)+
        "\",\"leader\":\""+name(s.leader)+"\",\"display\":\""+name(s.display)+"\",\"gestationDays\":"+n(s.gestationDays)+
        ",\"litter\":"+n(s.litter)+",\"careDays\":"+n(s.careDays)+",\"maturityDays\":"+n(s.maturityDays)+
        ",\"matingStart\":"+n(s.matingStart)+",\"matingLength\":"+n(s.matingLength)+",\"birthStart\":"+n(s.birthStart)+
        ",\"birthLength\":"+n(s.birthLength)+",\"youngPermille\":"+n(s.youngPermille)+",\"femalePermille\":"+n(s.femalePermille)+
        ",\"malePermille\":"+n(s.malePermille)+",\"rankPermille\":"+n(s.rankPermille)+",\"territoryMm\":"+n(s.territoryMm)+
        ",\"defendMassMg\":"+n(s.defendMassMg)+"}";
}

} // namespace aiverse::genesis::social

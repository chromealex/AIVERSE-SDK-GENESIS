#pragma once
// What each trait of an atlas species rests on (docs/evidence.md).
//
//   physics     follows from the planet's measured or derived conditions
//   pattern     a regularity checked on Earth data the model was not set from
//               (BodyValidation.h), inside the range those data cover
//   hypothesis  a conclusion of the GENESIS model that nothing has checked
//   drawn       chosen so that there is something to look at
//
// `pattern` is never written by hand: a trait names the rows of
// BodyValidation.h it leans on, and it holds only while every one of them agrees
// without being a known miss, a calibration or a miss repaired later, while the body has Earth's trait,
// and while the climate stays inside Earth's range. No data exist for life at
// other gravities, so there every trait is a hypothesis and an extrapolation (`outside`).
#include "BodyPlan.h"
#include "BodyValidation.h"
#include <string>
#include <vector>

namespace aiverse::genesis::evidence {
using bodyplan::I;
using bodyplan::Niche;

enum class Level { physics, pattern, hypothesis, drawn };
inline const char* name(Level l) {
    return l==Level::physics ? "physics" : l==Level::pattern ? "pattern" : l==Level::hypothesis ? "hypothesis" : "drawn";
}
inline const char* meaning(Level l) {
    switch (l) {
        case Level::physics: return "Follows from the planet's measured or derived conditions.";
        case Level::pattern: return "A regularity that agrees with Earth data the model was not set from, inside the range of those data.";
        case Level::hypothesis: return "A conclusion of the GENESIS model; no data have checked it.";
        case Level::drawn: return "Chosen for the picture; neither the planet nor the model decides it.";
    }
    return "";
}

struct Label {
    Level level=Level::hypothesis;
    std::vector<std::string> rows;   // BodyValidation.h rows it leans on
    bool outside=false;              // this planet lies outside the range of Earth's data: an extrapolation
};

// Rows the frozen model of the first run missed: they agree now because the rules were changed
// with the misses in view (docs/body-validation.md, "First run"), so they are no evidence.
inline constexpr const char* repaired[]{"predator mass, cold-blooded / warm-blooded","leg width against mass, exponent",
    "grazer: climates of five with Earth's plan","predator: climates of five with Earth's plan","flyer: climates of five with Earth's plan"};
inline bool isRepaired(const std::string& item) {
    for (const char* r:repaired) if (item==r) return true;
    return false;
}

// 1: agrees and is evidence; 0: a known miss, a failure or a calibration; -1: no such row.
inline int row(const std::string& item) {
    static const auto all=bodyplan::validation::rows();
    for (const auto& r:all) if (r.item==item) return !r.known && !r.calibration && r.pass();
    return -1;
}

// The range of the Earth data behind the rows: tundra to rainforest, 12 to 35 % O2, 1 g.
inline bool insideEarth(const bodyplan::Environment& e) {
    const auto f=bodyplan::factors(e);
    return f.gravity>=900 && f.gravity<=1100 && f.temperature>=-10 && f.temperature<=30 && f.oxygen>=570 && f.oxygen<=1670;
}

// The rows behind a trait of an animal; empty: nothing on Earth was compared with it.
inline std::vector<std::string> rowsOf(const std::string& trait,const bodyplan::Plan& p) {
    const std::string n=bodyplan::name(p.niche);
    const bool walker=p.niche==Niche::grazer || p.niche==Niche::predator;
    if (trait=="size") {
        if (p.niche==Niche::grazer) return {"grazer mass, cold-blooded / warm-blooded","grazer mass, tundra / temperate forest","warm-blooded grazer / predator mass"};
        if (p.niche==Niche::predator) return {"predator mass, cold-blooded / warm-blooded","warm-blooded grazer / predator mass"};
        if (p.niche==Niche::crawler) return {"insect length, 35 % / 21 % O2","insect length, 12 % / 21 % O2"};
        return {};
    }
    if (trait=="proportions") {
        if (walker && p.form==bodyplan::Form::legged) return {"leg length against mass, exponent"};   // the trait states the length only
        if (p.niche==Niche::flyer && p.wingPairs==1) return {"wing length against mass, exponent"};
        return {};
    }
    if (trait=="form" || trait=="skeleton" || trait=="blood" || trait=="legs" || trait=="wings")
        return {n+": climates of five with Earth's plan"};
    return {};
}

inline Label animal(const std::string& trait,const bodyplan::Plan& p,const bodyplan::Environment& e) {
    Label l;
    if (trait=="place") { l.level=Level::physics; return l; }
    if (trait=="colour") { l.level=Level::drawn; return l; }   // a base colour per cover, picked by eye
    l.rows=rowsOf(trait,p);
    l.outside=!insideEarth(e);
    bool agree=!l.rows.empty();
    for (const auto& r:l.rows) agree=agree && row(r)==1 && !isRepaired(r);
    // The climate rows compare whole bodies: they speak only for Earth's.
    if (trait!="size" && trait!="proportions") agree=agree && bodyplan::validation::likeEarth(p);
    if (agree && !l.outside) l.level=Level::pattern;
    return l;
}
inline Label plant(const std::string& trait,const bodyplan::Environment& e) {
    Label l;
    if (trait=="place") l.level=Level::physics; else l.outside=!insideEarth(e);
    return l;
}

// What the mesh shows and nothing decides.
inline std::vector<const char*> drawn(const bodyplan::Plan& p) {
    std::vector<const char*> out{"coat pattern","exact shade","face"};
    if (p.headMm || p.tailMm) out.push_back("head, neck and tail");
    if (p.hornMm) out.push_back("antlers");
    if (p.beak) out.push_back("beak");
    if (p.earPermille) out.push_back("ears");
    if (p.antennae) out.push_back("antennae");
    if (p.legPairs) out.push_back("toes and claws");
    return out;
}
inline std::vector<const char*> drawnPlant() { return {"bark","flower colour","branch layout","exact shade"}; }

// Which trait speaks for each part of the mesh, by the names of its joints ("" : drawn).
struct Part { const char* part; const char* trait; };
inline constexpr Part parts[]{{"body","size"},{"limb","legs"},{"wing","wings"},{"membrane","form"},{"tentacle","form"},{"fin","form"},
    {"plate","cover"},{"sensor","eyes"},{"head",""},{"neck",""},{"tail",""},{"antenna",""},{"beak",""}};
} // namespace aiverse::genesis::evidence

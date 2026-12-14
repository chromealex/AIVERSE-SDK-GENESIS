// Which creatures the demo scene bakes, and how individuals vary a baked body without remeshing.
//
// Meshing a plan takes seconds to a minute (examples/scene/Bake.h), far too slow for one mesh per
// individual. The scene bakes one GLB per breed instead:
//   grazer    one per ecosystem founder line (the line's founder genome -> ecosystem::vector),
//   predator, flyer, crawler, swimmer   one per planet plan (bodyplan::vector, genes 128).
// Each individual then differs from its line's GLB by its own genes, exactly as the morphospace/1
// vector would change them (BodyPlan.h `vector`): size scales the whole body, limbs scale the legs,
// hue and pattern tint the coat. Topology (number of legs, horns) does not mutate inside a population
// (docs/bodyplan.md), so these three are everything a line's individuals can differ in.
//
// Renderer-free, so the headless check (tests/Scene.cpp) covers it in both numeric modes.
#pragma once
#include "Herd.h"
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::scene {

// Lofted bodies (flyers) carry their own version: bump it when MorphLoft.h or the flight clips change.
inline constexpr const char* kLoftVersion="loft/2";
inline constexpr const char* kBakeVersion="genesis-bake/3";

struct Breed {
    bodyplan::Niche niche=bodyplan::Niche::grazer;
    int line=0;                 // founder line of a grazer, 0 for the other niches
    eco::Genome genes{};        // genes of the baked body (128 everywhere: the plan itself)
    std::string vector;         // morphospace/1 trait vector
    std::uint32_t seed=7;       // plan seed (part jitter, texture tiles)
    I gravityMilliG=1000;       // gait solved under this gravity
    bool walk=true;             // bake gait clips (swimmers have no walking legs)
    bool loft=false;            // lofted body (MorphLoft.h) with flight clips: flyers, whose feathers the SDF mesher cannot finish
    std::string key;            // cache file stem: version, seed, gravity, walk and vector hashed
};

inline std::string bakeKey(const std::string& vector,std::uint32_t seed,I gravityMilliG,bool walk,bool loft=false) {
    std::uint64_t h=0xcbf29ce484222325ULL;
    const auto feed=[&](const std::string& s) { for (unsigned char c:s) { h^=c; h*=0x100000001b3ULL; } h^=0xff; h*=0x100000001b3ULL; };
    feed(kBakeVersion); feed(std::to_string(seed)); feed(std::to_string(gravityMilliG)); feed(walk ? "walk" : "still"); if (loft) feed(kLoftVersion); feed(vector);
    char out[17];
    std::snprintf(out,sizeof out,"%016llx",(unsigned long long)h);
    return out;
}

inline eco::Genome planGenes() { eco::Genome g; g.fill(128); return g; }

inline Breed makeBreed(bodyplan::Niche n,int line,const eco::Genome& genes,std::string vector,I gravityMilliG) {
    Breed b;
    b.niche=n; b.line=line; b.genes=genes; b.vector=std::move(vector);
    b.gravityMilliG=std::clamp<I>(gravityMilliG,100,5000);
    b.walk=n!=bodyplan::Niche::swimmer;
    b.loft=n==bodyplan::Niche::flyer;
    b.seed=std::uint32_t(7+line);
    b.key=bakeKey(b.vector,b.seed,b.gravityMilliG,b.walk,b.loft);
    return b;
}

// Grazer lines from the opening state of the herd's ecosystem (founders are ids 0 and 1).
inline std::vector<Breed> grazerBreeds(const Spec& s,const eco::State& opening) {
    std::vector<Breed> out;
    for (const auto& n:opening.nodes) {
        if (n.parent>=0 || n.founder<0) continue;
        out.push_back(makeBreed(bodyplan::Niche::grazer,int(n.founder),n.genes,eco::vector(n.genes,opening.config.planet),s.gravityMilliG));
    }
    return out;
}

// Every breed of the scene: grazer lines first, then one per other viable plan.
inline std::vector<Breed> breeds(const Spec& s,const std::string& herdSeed) {
    auto out=grazerBreeds(s,eco::opening(ecosystemConfig(s,herdSeed)));
    for (auto n:{bodyplan::Niche::predator,bodyplan::Niche::flyer,bodyplan::Niche::crawler,bodyplan::Niche::swimmer}) {
        if (n==bodyplan::Niche::predator && !s.predator) continue;
        const auto plan=bodyplan::design(n,s.environment);
        if (!plan.viable) continue;
        out.push_back(makeBreed(n,0,planGenes(),bodyplan::vector(plan),s.gravityMilliG));
    }
    return out;
}

// How one individual differs from the body baked for its line (all factors 1 when the genes match).
struct Look {
    float scale=1;                   // whole body (size gene)
    float legs=1;                    // leg bones (limbs gene)
    std::array<float,3> tint{1,1,1}; // linear multiply of the baked coat (hue, pattern genes)
};

// The morphospace/1 coat colour of BodyPlan.h `vector`, for genes on a plan colour (thousandths).
inline std::array<I,3> coat(const std::array<I,3>& planColor,const eco::Genome& g) {
    std::array<I,3> col=planColor;
    const I bright=bodyplan::around(g[eco::pattern],800,1200), drift=(g[eco::hue]-128)/4;
    col[0]=std::clamp<I>(bodyplan::mul(col[0],bright)+drift,5,1000);
    col[2]=std::clamp<I>(bodyplan::mul(col[2],bright)-drift,5,1000);
    col[1]=std::clamp<I>(bodyplan::mul(col[1],bright),5,1000);
    return col;
}

inline Look look(const eco::Genome& individual,const eco::Genome& line,const std::array<I,3>& planColor) {
    Look l;
    const auto ratio=[](int g,int base,I lo,I hi) { return float(bodyplan::around(g,lo,hi))/float(bodyplan::around(base,lo,hi)); };
    l.scale=ratio(individual[eco::size],line[eco::size],750,1300);
    l.legs=ratio(individual[eco::limbs],line[eco::limbs],800,1200);
    const auto a=coat(planColor,individual), b=coat(planColor,line);
    for (int k=0;k<3;++k) l.tint[std::size_t(k)]=float(a[std::size_t(k)])/float(std::max<I>(b[std::size_t(k)],1));
    return l;
}
} // namespace aiverse::genesis::scene

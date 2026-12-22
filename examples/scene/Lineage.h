// Which creatures the demo scene bakes, and how individuals vary a baked body without remeshing.
//
// Meshing a plan takes seconds to a minute (src/Bake.h), far too slow for one mesh per
// individual. The scene bakes one GLB per breed instead:
//   grazer    one per ecosystem founder line (the line's founder genome -> ecosystem::vector),
//   predator, flyer, crawler, swimmer   one per planet plan (bodyplan::vector, genes 128).
// A world with the planet's atlas (Spec::fromAtlas) bakes the atlas species' own vectors instead,
// so the scene's bodies are the meshes of the atlas tree.
// Each individual then differs from its line's GLB by its own genes, exactly as the morphospace/1
// vector would change them (BodyPlan.h `vector`): size scales the whole body, limbs scale the legs,
// hue and pattern tint the coat. Topology (number of legs, horns) does not mutate inside a population
// (docs/bodyplan.md), so these three are everything a line's individuals can differ in.
//
// Renderer-free, so the headless check (tests/Scene.cpp) covers it in both numeric modes.
#pragma once
#include "Herd.h"
#include "Coat.h"
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace aiverse::genesis::scene {

// Lofted bodies (flyers) carry their own version: bump it when MorphLoft.h or the flight clips change.
inline constexpr const char* kLoftVersion="loft/3";
inline constexpr const char* kBakeVersion="genesis-bake/10";   // 10: lizards and two-legged bodies posed; 9: posed and sculpted bodies (MorphSculpt.h); 8: combed coats, eyes and body marks of MorphCoat.h, named coat materials

struct Breed {
    bodyplan::Niche niche=bodyplan::Niche::grazer;
    int line=0;                 // founder line of a grazer, 0 for the other niches
    eco::Genome genes{};        // genes of the baked body (128 everywhere: the plan itself)
    std::string vector;         // morphospace/1 trait vector
    std::uint32_t seed=7;       // plan seed (part jitter, texture tiles)
    I gravityMilliG=1000;       // gait solved under this gravity
    bool walk=true;             // bake gait clips (swimmers have no walking legs)
    bool loft=false;            // lofted body (MorphLoft.h) with flight clips: flyers, whose feathers the SDF mesher cannot finish
    std::string coat;           // `coat` JSON (src/Coat.h) painted on the body, empty = plan colour
    std::string key;            // cache file stem: version, seed, gravity, walk and vector hashed
    I regionalLengthMm=0;       // nominal length of a regional representative for comparison
    std::string worldGlb;       // optional read-only world.py visual, never a cache destination
};

// Called on the renderer's copy, after extracting the simulation's founder lines.
// Share one residency slot across the role without creating species on barren worlds.
inline void useWorldBody(std::vector<Breed>& visual,bodyplan::Niche role,const std::string& glb) {
    auto same=[role](const Breed& b) { return b.niche==role; };
    const auto first=std::find_if(visual.begin(),visual.end(),same);
    if (first==visual.end()) return;
    first->worldGlb=glb;
    visual.erase(std::remove_if(first+1,visual.end(),same),visual.end());
}

// GENESIS_SCENE_FUR=1: scene creatures grow fur shells and feather cards (MorphFur.h). Off by
// default: the shells multiply a body's faces about tenfold and their own LODs replace the crowd's
// simplified skinned LODs (Crowd.h addSkinnedLods), so big herds draw more triangles far away.
inline bool sceneFur() { const char* e=std::getenv("GENESIS_SCENE_FUR"); return e && *e && *e!='0'; }

inline std::string bakeKey(const std::string& vector,std::uint32_t seed,I gravityMilliG,bool walk,bool loft=false,const std::string& coat="") {
    std::uint64_t h=0xcbf29ce484222325ULL;
    const auto feed=[&](const std::string& s) { for (unsigned char c:s) { h^=c; h*=0x100000001b3ULL; } h^=0xff; h*=0x100000001b3ULL; };
    feed(kBakeVersion); feed(std::to_string(seed)); feed(std::to_string(gravityMilliG)); feed(walk ? "walk" : "still"); if (loft) feed(kLoftVersion); if (!coat.empty()) feed(coat); if (sceneFur()) feed("fur"); feed(vector);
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

// What a hunter sees behind an animal of this planet (coat::backdrop without a biome atlas): soil from
// the rain, the plants of the world reply as foliage, snow below freezing.
inline coat::Backdrop backdrop(const Spec& s) {
    coat::Backdrop d;
    const I dry=std::clamp<I>(1000-s.rainMm*1000/1200,0,1000);
    d.ground=coat::mix(coat::RGB{170,120,80},coat::RGB{600,480,320},dry);
    d.snow=s.temperatureC<-1;
    if (d.snow) d.ground={880,900,920};
    I weight=0;
    coat::RGB sum{};
    for (const auto& p:s.plants) {
        if (p.layer=="aquatic") continue;
        const I w=std::max<I>(p.coverPermille,1);
        for (int k=0;k<3;++k) sum[std::size_t(k)]+=I(p.leafColor[std::size_t(k)]*1000.f+.5f)*w;
        weight+=w;
        if (p.layer=="canopy") d.canopyPermille=p.coverPermille;
        if (p.layer=="shrub") d.shrubPermille=p.coverPermille;
        if (p.layer=="ground") d.groundPermille=p.coverPermille;
    }
    d.foliage=weight ? coat::RGB{sum[0]/weight,sum[1]/weight,sum[2]/weight} : d.ground;
    if (d.snow) d.foliage=coat::mix(d.foliage,d.ground,700);
    d.water={20,80,150};
    d.lightPermille=std::clamp<I>(s.lightPermille,50,5000);
    d.predators=s.predator;
    return d;
}

// The coat of a breed: the `coat` of an adult of its plan in this backdrop, in the breed's genes. Fur,
// plumage, scales, skin or cuticle with its own colours, marks and maps (MorphCoat.h); before it only
// flyers had one, and every other animal was one flat plan colour.
inline std::string coatFor(const Spec& s,const bodyplan::Plan& plan,const eco::Genome& genes) {
    coat::Individual who;
    who.genes=genes;
    auto place=backdrop(s);
    place.marine=plan.niche==bodyplan::Niche::swimmer;
    return coat::json(coat::derive(plan,place,who,s.temperatureC*1000));
}
inline void dress(Breed& b,const Spec& s,const bodyplan::Plan& plan) {
    b.coat=coatFor(s,plan,b.genes);
    b.key=bakeKey(b.vector,b.seed,b.gravityMilliG,b.walk,b.loft,b.coat);
}

// Grazer lines from the opening state of the herd's ecosystem (founders are ids 0 and 1).
inline std::vector<Breed> grazerBreeds(const Spec& s,const eco::State& opening) {
    std::vector<Breed> out;
    for (const auto& n:opening.nodes) {
        if (n.parent>=0 || n.founder<0) continue;
        // The atlas's grazer (Herd.h Spec::fromAtlas): every line wears the atlas body; individuals
        // still differ from it by their genes (look()).
        const auto& atlasBody=s.atlasVector[std::size_t(bodyplan::Niche::grazer)];
        out.push_back(makeBreed(bodyplan::Niche::grazer,int(n.founder),n.genes,
                                atlasBody.empty() ? eco::vector(n.genes,opening.config.planet) : atlasBody,s.gravityMilliG));
        const auto plan=atlasBody.empty() ? bodyplan::design(bodyplan::Niche::grazer,s.environment) : s.plan(bodyplan::Niche::grazer);
        if (plan.viable) dress(out.back(),s,plan);
    }
    return out;
}

// Every breed of the scene: grazer lines first, then one per other viable plan.
inline std::vector<Breed> breeds(const Spec& s,const std::string& herdSeed) {
    auto out=grazerBreeds(s,eco::opening(ecosystemConfig(s,herdSeed)));
    for (auto n:{bodyplan::Niche::predator,bodyplan::Niche::flyer,bodyplan::Niche::crawler,bodyplan::Niche::swimmer}) {
        if (n==bodyplan::Niche::predator && !s.predator) continue;
        // The atlas species of the place when the world carries an atlas, else the planet's design.
        const bool atlas=!s.atlasVector[std::size_t(n)].empty();
        const auto plan=atlas ? s.plan(n) : bodyplan::design(n,s.environment);
        if (!plan.viable) continue;
        out.push_back(makeBreed(n,0,planGenes(),atlas ? s.atlasVector[std::size_t(n)] : bodyplan::vector(plan),s.gravityMilliG));
        dress(out.back(),s,plan);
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

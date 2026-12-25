// The demo scene's planet as a game-scale living world (src/Living.h): the five niche plans
// of the world reply become species, the scene's TerraWeave terrain is the ground, and the
// ecosystem's living genomes are the gene lines the herds sample from. Renderer-free.
#pragma once
#include "Herd.h"
#include "Living.h"
#include <array>
#include <cmath>
#include <memory>
#include <unordered_map>

namespace aiverse::genesis::scene {

// The sea level of a planet with frozen or no seas: far below any ground.
inline constexpr float kNoSea=-100000.f;
inline living::Ground wildGround(const Spec& s) {
    const auto t=terrainSettings(s);
    living::Ground g;
    g.height=[t](float x,float z) { return float(tw::heightAtCm(t,std::lround(x*100.f),std::lround(z*100.f)))*.01f; };
    g.sea=float(seaLevelCm(s,t))*.01f;
    // A frozen sea is ground to walk on, flat at the old sea level; a planet with no liquid has no sea.
    if (s.look.sea==surface::Sea::ice) {
        const float ice=g.sea;
        g.height=[t,ice](float x,float z) { return std::max(float(tw::heightAtCm(t,std::lround(x*100.f),std::lround(z*100.f)))*.01f,ice); };
    }
    if (s.look.sea!=surface::Sea::water) g.sea=kNoSea;
    return g;
}
// Build the atlas once. Capture its owner with the non-owning Landscape map.
// layout: the map the ground lies on, for drawing (it points into *visual, so ask for both).
inline living::Ground forageGround(const Spec& s,std::shared_ptr<const biome::Atlas>* visual=nullptr,landscape::Map* layout=nullptr) {
    if (visual) visual->reset();
    if (layout) *layout={};
    auto g=wildGround(s);
    if (!s.planned || !s.grazerLiving) return g;
    biome::Planet p;
    p.env=s.environment;
    auto at=std::make_shared<biome::Atlas>(biome::atlas(p));
    const int home=landscape::home(*at);
    if (home<0) return g;
    const landscape::Map map(*at,landscape::around(*at,home,I(std::lround(g.height(0,0)*1000)),I(std::lround(g.sea*1000))));
    if (visual && layout) *layout=map;
    const auto site=[map,height=g.height](float x,float z) {
        return map.biome(std::lround(x*1000),std::lround(z*1000),std::lround(height(x,z)*1000));
    };
    if (visual) {
        *visual=at;
        g.biome=[at,site](float x,float z) { return site(x,z); };
    }
    // Use annual carrying density relative to the home biome. For niches
    // absent there (notably swimmers), use their richest biome. These are
    // ratios only: game density and territory spacing stay upper bounds.
    std::array<I,bodyplan::niches.size()> reference{};
    for (auto n:bodyplan::niches) {
        const auto i=std::size_t(n);
        const auto& local=at->biomes[std::size_t(home)].animals[i];
        if (local.present && local.densityMilli>0) reference[i]=local.densityMilli;
        else for (const auto& b:at->biomes)
            if (b.animals[i].present) reference[i]=std::max(reference[i],b.animals[i].densityMilli);
    }
    g.settlement=[at,site,reference](bodyplan::Niche n,float x,float z)->I {
        const int id=site(x,z);
        if (id<0) return 1000;   // no biome data: keep the original habitat test
        const auto i=std::size_t(n);
        const auto& a=at->biomes[std::size_t(id)].animals[i];
        if (!a.present || a.densityMilli<=0) return 0;
        if (a.densityMilli>=reference[i]) return 1000;
        return std::max<I>(1,a.densityMilli*1000/reference[i]);
    };
    g.forage=[at,site](float x,float z,I phase)->I {
        const int id=site(x,z);
        if (id<0) return 0;
        const auto& b=at->biomes[std::size_t(id)];
        const auto& herd=b.animals[std::size_t(bodyplan::Niche::grazer)];
        if (!herd.present || biome::marine(b.kind)) return 0;
        return herd.intakeMgM2*b.growth[std::size_t(landscape::month(phase))]/1000;
    };
    return g;
}
// The level of a frozen sea's ice (NaN when the sea is liquid or absent).
inline float iceLevel(const Spec& s) {
    return s.look.sea==surface::Sea::ice ? float(seaLevelCm(s,terrainSettings(s)))*.01f : std::nanf("");
}

// World settings from the planet: gravity (mounts) and plant productivity (ecology, Ecology.h).
inline living::Config wildConfig(const Spec& s,living::Config c={}) {
    c.gravityMg=s.gravityMilliG;
    c.productivityPermille=bodyplan::factors(s.environment).productivity;
    return c;
}

namespace detail {
struct HeightCache {
    static constexpr int kN=32;
    using Block=std::array<float,(kN+1)*(kN+1)>;
    std::function<float(float,float)> h;
    std::size_t cap;
    std::unordered_map<std::uint64_t,std::unique_ptr<Block>> blocks;
    std::uint64_t lastKey=~0ull;   // herd members come in runs on one block
    const Block* last=nullptr;
    const Block& block(int bx,int bz) {
        const std::uint64_t k=living::detail::key(bx,bz);
        if (k==lastKey && last) return *last;
        auto& b=blocks[k];
        if (!b) {
            if (blocks.size()>cap) {   // far more than a loaded world needs: start over
                blocks.clear();
                last=nullptr;
                return block(bx,bz);
            }
            b=std::make_unique<Block>();
            for (int j=0;j<=kN;++j) for (int i=0;i<=kN;++i)
                (*b)[std::size_t(j*(kN+1)+i)]=h(float(bx*kN+i),float(bz*kN+j));
        }
        lastKey=k; last=b.get();
        return *b;
    }
    float at(float x,float z) {
        if (!std::isfinite(x) || !std::isfinite(z) || std::fabs(x)>1e6f || std::fabs(z)>1e6f) return h(x,z);
        const float fx=std::floor(x), fz=std::floor(z);
        const int ix=int(fx), iz=int(fz);
        const int bx=ix>=0 ? ix/kN : -((-ix-1)/kN)-1, bz=iz>=0 ? iz/kN : -((-iz-1)/kN)-1;
        const auto& b=block(bx,bz);
        const int i=ix-bx*kN, j=iz-bz*kN;
        const float u=x-fx, v=z-fz;
        const float* r0=&b[std::size_t(j*(kN+1)+i)];
        const float* r1=r0+(kN+1);
        return (r0[0]*(1-u)+r0[1]*u)*(1-v)+(r1[0]*(1-u)+r1[1]*u)*v;
    }
};
} // namespace detail

// Dry gullies cut into a ground by run-off: winding channels 1.5 to 3 m wide and up to 1.2 m deep
// that come and go across the land, none within 1.5 m above the sea. The base terrain is smooth hills;
// these are what its animals leap at a run and scramble through at a walk (src/Traverse.h).
// Plain arithmetic on hashed lattice values: the same bits on every OS.
inline living::Ground gullied(living::Ground g,std::uint64_t seed) {
    auto noise=[](std::uint64_t s,float x,float z,float period) {
        x/=period; z/=period;
        const float fx=std::floor(x), fz=std::floor(z), u=x-fx, v=z-fz;
        const int i=int(fx), j=int(fz);
        auto at=[&](int a,int b) { return 2*living::detail::unit(living::detail::mix(living::detail::key(a,b)^s))-1; };
        const float a=u*u*u*(u*(u*6-15)+10), b=v*v*v*(v*(v*6-15)+10);
        return (at(i,j)*(1-a)+at(i+1,j)*a)*(1-b)+(at(i,j+1)*(1-a)+at(i+1,j+1)*a)*b;
    };
    const std::uint64_t line=living::detail::mix(seed^0x67756c6c79ULL), where=living::detail::mix(line);
    g.height=[noise,line,where,base=std::move(g.height),sea=g.sea](float x,float z) {
        const float h=base(x,z);
        const float dry=std::clamp((h-sea-1.5f)/2.f,0.f,1.f);
        float size=std::clamp(noise(where,x,z,130)*2.5f+.6f,0.f,1.f)*dry;
        if (size<=.05f) return h;
        // Distance to the zero line of a slow noise, from its value and slope; bent by a faster one.
        auto bent=[&](float u,float v) { return noise(line,u,v,75)+.35f*noise(line^1,u,v,31)+.1f*noise(line^2,u,v,13); };
        const float n=bent(x,z), e=.5f;
        const float gx=(bent(x+e,z)-n)/e, gz=(bent(x,z+e)-n)/e, slope=std::sqrt(gx*gx+gz*gz);
        // Where the noise is flat its zero line widens into a basin: the channel runs out there.
        size*=std::clamp((slope-.006f)/.008f,0.f,1.f);
        if (size<=.05f) return h;
        const float d=std::fabs(n)/slope;
        const float half=.75f+.75f*size;
        return h-1.2f*size*std::clamp((half+.3f-d)/.8f,0.f,1.f);
    };
    return g;
}

// The ground of a game frame: the exact terrain sampled once on a 1 m grid in lazily filled 32 m
// blocks and read bilinearly. Equal to `exact` at whole metres (where the near terrain tiles have their
// vertices), within the 1 m mesh's own error between them, and far cheaper than TerraWeave noise for the
// thousands of animals placed every frame. Copies share one cache; single-threaded, like living::World.
inline living::Ground cachedGround(living::Ground exact,std::size_t maxBlocks=2048) {
    auto c=std::make_shared<detail::HeightCache>();
    c->h=std::move(exact.height);
    c->cap=maxBlocks;
    exact.height=[c](float x,float z) { return c->at(x,z); };
    return exact;
}

// densityPermille: 1000 = the default game density (src/Living.h `density`).
inline std::vector<living::Species> wildSpecies(const Spec& s,const std::vector<eco::Genome>& grazerLines,I densityPermille=1000) {
    const auto b=behaviors(s);
    std::vector<living::Species> out;
    for (auto n:bodyplan::niches) {
        // A tidally locked world has no seasons: its animals breed all year round (Social.h).
        auto sp=living::species(s.plan(n),b[std::size_t(n)],densityPermille,s.gravityMilliG,s.environment.locked ? 0 : 1000);
        if (n==bodyplan::Niche::grazer) {
            sp.lines=grazerLines;
            // The scene draws the deer template for the herd: keep its size for LOD and spacing
            // (an atlas species is drawn with its own plan's body).
            if (!s.fromAtlas) sp.lengthMm=std::max<I>(s.anatomy.trunkMm,100);
            if (!s.fromAtlas) sp.heightMm=std::max<I>(s.anatomy.legMm+s.anatomy.depthMm+s.anatomy.neckMm/2,100);
            if (!s.grazerLiving) sp.present=false;
        }
        if (n==bodyplan::Niche::predator) {
            if (!s.fromAtlas) {
                sp.lengthMm=std::max<I>(s.predatorAnatomy.trunkMm,100);
                sp.heightMm=std::max<I>(s.predatorAnatomy.legMm+s.predatorAnatomy.depthMm,100);
            }
            if (!s.grazerLiving) sp.present=false;   // no hunters without prey
        }
        out.push_back(std::move(sp));
    }
    return out;
}

} // namespace aiverse::genesis::scene

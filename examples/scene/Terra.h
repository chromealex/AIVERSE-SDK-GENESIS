// The planet's plants and ground drawn by the engine's TerraWeave ("Terra"), from GENESIS plans.
//
// GENESIS decides WHAT grows (Herd.h Plant: the plantplan reply of the planet) and how it lives
// (src/PlantLife.h: wind, growth, seasons); TerraWeave draws it. Every plan has a forest of its own, so
// each layer keeps its own bend, sizes and colours:
//   - trees and bushes: TerraWeaveForestScene with Arbor prototypes (LOD down to impostors, merged
//     instanced draws, hierarchical wind). Each plan picks the nearest botanical preset (oak, spruce,
//     poplar, apple) for its branching recipe and textures, then takes the plan's height, trunk and
//     crown. Leaves are neutral grey and take the plan's colour of the month, so red-star or alien
//     foliage and any autumn keep their colour while keeping the texture's detail;
//   - palms, cacti, rosettes, traps, pitchers, cushions: the same forest with geometry from the plan
//     (Forms.h);
//   - grass: TerraWeave GrassPatchRenderer with a meadow of grass species built from the ground
//     plan (height, blade width, colours, dry share), rebuilt a few patches a frame as the year turns;
//   - ground: terrain tiles drawn as models with the terrain-pbr materials (grass, forest floor,
//     sand, rock), chosen per triangle by height above the sea, slope and a world noise, tinted by
//     the planet's soil and plant colour. One GPU copy of each texture is shared by every tile.
//
// Biomass: living::World::vegetation (Ecology.h) decides how many plants stand and how large they are
// (plantlife::stand), on top of each plant's own age.
//
// Textures come from the engine's catalog packages `vegetation-pbr` and `terrain-pbr`
// (`aiverse_pkg.py fetch`): GENESIS_VEGETATION_DIR and GENESIS_TERRAIN_DIR name their
// `textures/` folders. Without them everything still draws, untextured.
//
// Limitations: four presets stand in for every woody plan's branching (a plan's own branch angle,
// stems and leaf size only scale them); Terra draws no plant below a quarter of its full size; gusts
// reach the whole view at once (only the phase differs from plant to plant); the ground has hard
// material borders between triangles (no splat blending); one biome's plants cover the whole map.
#pragma once

#include "Forms.h"
#include "Herd.h"
#include "PlantLifeTerra.h"
#include "GroundBlend.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/TerraWeaveBotanicalForest.h"
#include "engine/render/TerraWeaveGrassRender.h"
#include "engine/world/TerraWeaveForestScene.h"
#include "engine/world/TerraWeaveTreePresets.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <unordered_map>
#include <span>
#include <string>
#include <thread>
#include <vector>

namespace aiverse::genesis::scene::terra {

namespace tw=aiverse::terraweave;
using render::float3;

inline std::string envDir(const char* name) {
    const char* v=std::getenv(name);
    return v && *v ? std::string(v) : std::string();
}

// Integer environment knob (GPU A/B measurements of the plants).
inline int envNumber(const char* name,int fallback) {
    const char* v=std::getenv(name);
    return v && *v ? std::atoi(v) : fallback;
}
inline bool envFlag(const char* name) {
    const char* v=std::getenv(name);
    return v && *v && *v!='0';
}

inline bool readFile(const std::string& path,std::string& bytes) {
    std::ifstream in(path,std::ios::binary);
    if (!in) return false;
    bytes.assign(std::istreambuf_iterator<char>(in),{});
    return true;
}

// ------------------------------------------------------------------ plants -> TerraWeave

inline const tw::TreePreset& presetFor(const Plant& p,bool canopy) {
    const char* name=canopy ? "oak" : "apple";
    if (p.leaf=="needle" || p.leaf=="scale") name=canopy ? "spruce" : "pine";
    else if (p.habit=="columnar") name="poplar";
    if (const auto* found=tw::findBotanicalPreset(name)) return *found;
    return tw::botanicalTreePresets()[4];
}

// Engines with grown trees (TreeProfile::grownForm): crowns that grow towards light, leaves with veins.
// GENESIS_WILD_GROWN=0 keeps the preset's recipe.
template <class Profile> bool grow(Profile& out,const Plant& p,const tw::TreePreset& preset) {
    if constexpr (requires { out.grownForm; }) {
        if (envNumber("GENESIS_WILD_GROWN",1)==0) return false;
        const std::string_view name=preset.name;
        const int h=(out.minHeightCm+out.maxHeightCm)/2;
        setGrownForm(out,std::string_view(name=="spruce" || (name=="pine" && h<450) ? "spruce" : name=="pine" ? "pine" : h<450 ? "shrub" : name=="birch" || name=="poplar" ? "birch" : "oak"));
        out.crownRadiusCm=std::clamp(int(p.crownMm/20),h/6,h*7/10);
        return true;
    }
    return false;
}

// The plan's sizes on the preset's recipe. Heights in cm, trunk radius from the plan's stem.
inline tw::TreeProfile treeProfile(const Plant& p,const tw::TreePreset& preset,uint32_t id) {
    tw::TreeProfile out=preset.profile;
    out.speciesId=id;
    // Leaves fall tree by tree (PlantLifeTerra.h bare), so Terra never fades a whole canopy.
    out.canopyHabit=tw::CanopyHabit::Evergreen;
    const int h=std::clamp(int(p.heightMm/10),130,8000);
    out.minHeightCm=std::max(100,h*85/100);
    out.maxHeightCm=std::max(out.minHeightCm,h*115/100);
    const int presetMid=(preset.profile.minHeightCm+preset.profile.maxHeightCm)/2;
    const int stem=int(std::clamp<I>(p.stemMm/20,2,400));
    out.trunkRadiusCm=std::clamp(stem,2,out.minHeightCm/2);
    // Leaves and crown scale with the plant against the preset's own size.
    out.leafRadiusCm=uint32_t(std::clamp<int64_t>(int64_t(preset.profile.leafRadiusCm)*h/std::max(presetMid,1),10,400));
    // A wider plan crown reaches further; a steeper branch angle rises less.
    if (p.crownMm>0 && p.heightMm>0) {
        const int64_t ratio=int64_t(p.crownMm)*1000/std::max<I>(p.heightMm,1);   // crown width / height
        const int64_t presetRatio=1000*int64_t(preset.profile.branchLengthPermille)/700;
        out.branchLengthPermille=uint32_t(std::clamp<int64_t>(int64_t(preset.profile.branchLengthPermille)*ratio/std::max<int64_t>(presetRatio,1),150,1400));
    }
    if (p.branchAngleMrad>0 && preset.profile.shape==tw::CrownShape::Broadleaf)
        out.branchRisePermille=uint32_t(std::clamp<int64_t>(int64_t(1000*std::cos(double(p.branchAngleMrad)*.001)*.8),60,900));
    grow(out,p,preset);
    return out;
}

// The scene's plant record as the plan PlantLife.h reads.
inline plantplan::Plan planOf(const Plant& p) {
    using namespace plantplan;
    Plan out;
    out.layer=layer(p.layer);
    for (auto h:{Habit::branched,Habit::columnar,Habit::rosette,Habit::tuft,Habit::cushion,Habit::frond}) if (p.habit==name(h)) out.habit=h;
    for (auto s:{Stem::woody,Stem::succulent,Stem::herbaceous,Stem::flexible}) if (p.stem==name(s)) out.stem=s;
    for (auto l:{Leaf::broad,Leaf::needle,Leaf::frond,Leaf::spine,Leaf::fleshy,Leaf::blade,Leaf::scale,Leaf::trap,Leaf::pitcher}) if (p.leaf==name(l)) out.leaf=l;
    out.heightMm=p.heightMm; out.crownMm=p.crownMm; out.stemMm=p.stemMm; out.stems=p.stems; out.branchAngleMrad=p.branchAngleMrad;
    out.leafMm=p.leafMm; out.leafWidthMm=p.leafWidthMm; out.leafAngleMrad=p.leafAngleMrad; out.leaves=p.leaves;
    out.coverPermille=p.coverPermille; out.ribs=p.ribs; out.floats=p.floats;
    const auto c=[](const std::array<float,3>& v) { return std::array<I,3>{I(std::lround(v[0]*1000)),I(std::lround(v[1]*1000)),I(std::lround(v[2]*1000))}; };
    out.leafColor=c(p.leafColor); out.stemColor=c(p.stemColor); out.accent=c(p.accent);
    out.autumnColor=c(p.autumnColor); out.chillColor=c(p.chillColor);
    return out;
}

inline std::array<float,3> linear3(const std::array<float,3>& c) {
    return {std::clamp(c[0],0.f,1.f),std::clamp(c[1],0.f,1.f),std::clamp(c[2],0.f,1.f)};
}
inline float toLinear(uint8_t v) { const float c=float(v)/255.f; return c<=.04045f ? c/12.92f : std::pow((c+.055f)/1.055f,2.4f); }
inline uint8_t toDisplay(float c) {
    c=std::clamp(c,0.f,1.f);
    return uint8_t(std::lround(255.f*(c<=.0031308f ? c*12.92f : 1.055f*std::pow(c,1/2.4f)-.055f)));
}

// Mean linear colour of the opaque texels of an RGBA8 image (sRGB-encoded).
inline std::array<float,3> meanColour(const render::Image& img) {
    double s[3]={0,0,0}; double n=0;
    for (std::size_t i=0;i+3<img.rgba.size();i+=4*7) {
        if (img.rgba[i+3]<128) continue;
        for (int k=0;k<3;++k) s[k]+=toLinear(img.rgba[i+std::size_t(k)]);
        n+=1;
    }
    if (n<1) return {1,1,1};
    return {float(s[0]/n),float(s[1]/n),float(s[2]/n)};
}

// Leaves authored neutral: the texture keeps its veins and a little of its hue variation around a grey
// of this linear level, and the colour comes whole from the season (PlantLifeTerra.h foliageTint).
inline constexpr float kNeutralLeaf=.6f;
inline void neutralise(render::Image& img) {
    const auto mean=meanColour(img);
    const float meanL=std::max(.2126f*mean[0]+.7152f*mean[1]+.0722f*mean[2],1e-3f);
    std::array<float,256> lin;
    for (int v=0;v<256;++v) lin[std::size_t(v)]=toLinear(uint8_t(v));
    std::array<uint8_t,2049> out;   // linear 0..1 -> display
    for (int v=0;v<=2048;++v) out[std::size_t(v)]=toDisplay(float(v)/2048.f);
    for (std::size_t i=0;i+3<img.rgba.size();i+=4) {
        const float c[3]={lin[img.rgba[i]],lin[img.rgba[i+1]],lin[img.rgba[i+2]]};
        const float l=(.2126f*c[0]+.7152f*c[1]+.0722f*c[2])/meanL;
        for (std::size_t k=0;k<3;++k) {
            const float own=std::min(c[k]/std::max(mean[k],1e-3f),2.f);
            img.rgba[i+k]=out[std::size_t(std::clamp(kNeutralLeaf*(.7f*l+.3f*own),0.f,1.f)*2048.f)];
        }
    }
}

// Far trees are cards baked from the near tree, and a crown of neutral leaves bakes to one flat tone.
// This gives the foliage page (the right half of the atlas) the light of a real crown: bright boughs
// over dark hollows, a lit top and a shaded foot, and gaps of sky toward the edges.
inline void sculptFarCrown(render::Model& card,int views) {
    if (card.images.empty() || views<1) return;
    auto& img=card.images[0];
    const int W=img.width/(2*views), H=img.height;
    if (W<8 || H<8 || img.rgba.size()<std::size_t(img.width)*std::size_t(H)*4) return;
    const auto hash=[](int x,int y,int s) { std::uint32_t h=std::uint32_t(x)*374761393u+std::uint32_t(y)*668265263u+std::uint32_t(s)*2246822519u; h=(h^(h>>13))*1274126177u; return float((h^(h>>16))&0xffffu)/65535.f; };
    const auto noise=[&](float x,float y,int s) {
        const float fx=std::floor(x), fy=std::floor(y); float u=x-fx, v=y-fy; u=u*u*(3-2*u); v=v*v*(3-2*v);
        const int i=int(fx), j=int(fy);
        return (hash(i,j,s)*(1-u)+hash(i+1,j,s)*u)*(1-v)+(hash(i,j+1,s)*(1-u)+hash(i+1,j+1,s)*u)*v;
    };
    // Metres of a texel, from the card's own corners: a crown is wide and its tile is tall.
    float x0=1e9f, x1=-1e9f, y0=1e9f, y1=-1e9f, u0=1e9f, u1=-1e9f, v0=1e9f, v1=-1e9f;
    for (const auto& v:card.vertices) {
        x0=std::min(x0,v.pos.x); x1=std::max(x1,v.pos.x); y0=std::min(y0,v.pos.y); y1=std::max(y1,v.pos.y);
        v0=std::min(v0,v.uv.y); v1=std::max(v1,v.uv.y);
    }
    for (std::size_t i=0;i<card.vertices.size()/2;++i) { u0=std::min(u0,card.vertices[i].uv.x); u1=std::max(u1,card.vertices[i].uv.x); }
    // The corners' coordinates span one view; which one is the material's window into the atlas.
    const float mx=std::clamp((x1-x0)/std::max(std::min(u1-u0,1.f)*float(W),1.f),.005f,.5f), my=std::clamp((y1-y0)/std::max(std::min(v1-v0,1.f)*float(H),1.f),.005f,.5f);
    std::vector<int> reach(std::size_t(W)*std::size_t(H));    // texels to the crown's edge, city-block
    for (int f=0;f<views;++f) {
        const int left=(views+f)*W;
        const auto px=[&](int x,int y) { return &img.rgba[(std::size_t(y)*std::size_t(img.width)+std::size_t(left+x))*4]; };
        const auto at=[&](int x,int y) -> int& { return reach[std::size_t(y)*std::size_t(W)+std::size_t(x)]; };
        int top=H, foot=0;
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
            const bool in=px(x,y)[3]>127;
            at(x,y)=in ? std::min(x ? at(x-1,y)+1 : 1,y ? at(x,y-1)+1 : 1) : 0;
            if (in) { top=std::min(top,y); foot=std::max(foot,y); }
        }
        if (foot<=top) continue;
        for (int y=H-1;y>=0;--y) for (int x=W-1;x>=0;--x) if (at(x,y)) at(x,y)=std::min(at(x,y),std::min(x+1<W ? at(x+1,y)+1 : 1,y+1<H ? at(x,y+1)+1 : 1));
        // Boughs as bumps of the crown's surface; light falls from above and a little from the left.
        const auto bump=[&](float x,float y) { return noise(x/2.6f,y/1.9f,f)*.5f+noise(x/1.1f,y/.85f,f+40)*.32f+noise(x/.45f,y/.38f,f+80)*.18f; };
        for (int y=top;y<=foot;++y) for (int x=0;x<W;++x) {
            auto* p=px(x,y);
            if (p[3]<=127 && !(p[0]|p[1]|p[2])) continue;
            const float fx=float(x)*mx+50, fy=float(y)*my+50, b=bump(fx,fy);
            const float slope=bump(fx+.16f,fy+.3f)-bump(fx-.16f,fy-.3f);
            const float down=float(y-top)/float(foot-top), rim=std::min(float(at(x,y))*mx/1.4f,1.f);
            const float light=std::clamp((1.2f-.42f*down)*(.86f+1.5f*slope+.5f*(b-.45f))*(1.1f-.16f*rim)+.22f*(noise(fx/.16f,fy/.16f,f+120)-.5f),.3f,1.7f);
            for (int k=0;k<3;++k) p[k]=toDisplay(std::min(toLinear(p[k])*light*(k==2 ? .88f : 1.f)*1.75f,1.f));
            // Sky between the leaves: many gaps at the rim, few in the depth of the crown.
            const float gap=noise(fx/.42f,fy/.36f,f+160)*.65f+noise(fx/1.1f,fy/.9f,f+200)*.35f;
            if (p[3]>127 && gap>.56f+.34f*rim+.3f*(b-.45f)) p[3]=0;
        }
        // The trunk is a texel or two wide in the small mips and would vanish: thicken what is below the crown.
        const int barkLeft=f*W, grow=std::max(int(.09f/mx),1);
        std::vector<int> row(static_cast<std::size_t>(W));
        for (int y=top+(foot-top)/2;y<H;++y) {
            const auto bark=[&](int x) { return &img.rgba[(std::size_t(y)*std::size_t(img.width)+std::size_t(barkLeft+x))*4]; };
            for (int x=0;x<W;++x) row[std::size_t(x)]=bark(x)[3]>127 ? x : -1;
            for (int x=0;x<W;++x) if (row[std::size_t(x)]<0) for (int d=1;d<=grow;++d) {
                const int from=x>=d && row[std::size_t(x-d)]>=0 ? x-d : x+d<W && row[std::size_t(x+d)]>=0 ? x+d : -1;
                if (from<0) continue;
                for (int k=0;k<4;++k) bark(x)[k]=bark(from)[k];
                break;
            }
        }
    }
    img.preserveAlphaCoverage=true;
}

// ------------------------------------------------------------------ the plants' year, weather and biomass

inline uint64_t vegetationKey(int64_t cx,int64_t cz) { return (uint64_t(uint32_t(int32_t(cx)))<<32)|uint32_t(int32_t(cz)); }

// Plant biomass around the camera: living::World::vegetation (1: the ecosystem's balance, up to 1.67)
// per 128 m cell, blended between cell centres so a grazed cell has no straight edges. Never edited
// once shared, because the forests read it while their chunks build.
struct Biomass {
    static constexpr float kCell=128.f;
    std::unordered_map<uint64_t,float> cells;   // missing: 1
    float cell(int cx,int cz) const { const auto it=cells.find(vegetationKey(cx,cz)); return it==cells.end() ? 1.f : it->second; }
    float at(double xM,double zM) const {
        const double x=xM/kCell-.5, z=zM/kCell-.5;
        const int cx=int(std::floor(x)), cz=int(std::floor(z));
        const float u=float(x-cx), v=float(z-cz);
        return (cell(cx,cz)*(1-u)+cell(cx+1,cz)*u)*(1-v)+(cell(cx,cz+1)*(1-u)+cell(cx+1,cz+1)*u)*v;
    }
    I permille(int64_t xCm,int64_t zCm) const { return I(std::lround(at(double(xCm)*.01,double(zCm)*.01)*1000.f)); }
};

// One layer's plants: a TerraWeave forest that holds a single plan, so each layer has its own seasons,
// bend and sizes.
struct Layer {
    std::unique_ptr<tw::TerraWeaveForestScene> forest;
    plantplan::Plan plan;
    plantlife::Growth growth;
    plantlife::Phase phase;
    bool tree=true;                    // Arbor tree with the engine's hierarchical wind; else a form (Forms.h)
    I neutral=1000;                    // linear grey of the leaves as authored
    int species=0;
    float rangeM=0;
    int32_t chunkCm=12800;
    int64_t chunkX=INT64_MIN, chunkZ=INT64_MIN;
    int leafStep=-1; I growthStep=-1;
    bool sized=false;                  // sizes were set once
    bool dirty=true;                   // plant sizes and bare crowns need another look
    std::array<I,4> accent{-1,-1,-1,-1};
};

struct Plants {
    std::vector<Layer> layers;
    std::unique_ptr<tw::GrassPatchRenderer> grass;
    std::vector<tw::GrassPatch> patches;
    int grassX=1<<30, grassZ=1<<30;
    bool uploaded=false;
    int species=0;
    bool meadow=false;   // plan-coloured meadow species (false: classic TerraWeave grass)
    // Meadow look (quality::Look::grassRing / grassPermille); a change rebuilds the patch ring.
    int grassRing=std::clamp(envNumber("GENESIS_WILD_GRASS_RING",5),1,8);
    int grassPermille=1000;
    int builtRing=0, builtPermille=0;
    Plant ground; plantplan::Plan groundPlan;   // the ground layer's plan (meadow and forest floor colour)
    plantlife::Phase groundPhase;
    bool hasGround=false;
    // The year and the air
    plantlife::Calendar calendar;      // of the biome the weather follows; default: no seasons
    plantlife::Air calm, air;          // the planet's mean wind; the wind of the moment
    bool wind=envNumber("GENESIS_WILD_PLANT_WIND",1)!=0;
    float windX=0, windZ=0;            // smoothed wind vector, m/s (toward, +x east, +z south)
    bool windKnown=false;
    double clock=0;                    // seconds of presentation
    int yearStep=-1, meadowStep=-1;
    I worldDays=0;
    // Biomass
    std::shared_ptr<const Biomass> biomass;
    int vegetationFrame=0;
    bool patchesDirty=false;
    double refreshMs=0;                // the last pass over the plants' sizes (statistics)
    mutable double submitMs=0;         // and the last submission of all layers

    I instances() const { I n=0; for (const auto& l:layers) n+=I(l.forest->stats().instances); return n; }
};

// The forest's own thinning by biomass: a plant stays while a stable hash of its position is below the
// share of places its stand still fills, so the same ones go first and come back first.
inline bool stands(const Biomass& b,const tw::FoliageInstance& plant) {
    const I share=plantlife::stand(b.permille(plant.xCm,plant.zCm)).countPermille;
    if (share>=1000) return true;
    uint64_t h=uint64_t(plant.xCm)*0x9e3779b97f4a7c15ull^uint64_t(plant.zCm)*0xc2b2ae3d27d4eb4full;
    h^=h>>31; h*=0xbf58476d1ce4e5b9ull; h^=h>>29;
    return I(h>>40)*1000<share*(I(1)<<24);
}

// Read the ecosystem's plants (living::World::vegetation) every `every` calls over the cells in view. The
// forests re-stream only when some cell moved by 5 %; sizes and the meadow follow the same change.
inline void updateVegetation(Plants& pl,float3 eye,float viewM,const std::function<float(float,float)>& vegetation,int every=120) {
    if ((pl.layers.empty() && !pl.grass) || !vegetation) return;
    if (pl.biomass && ++pl.vegetationFrame<every) return;
    pl.vegetationFrame=0;
    auto next=std::make_shared<Biomass>();
    bool changed=!pl.biomass, thinner=false;
    const int span=int(std::ceil(viewM/Biomass::kCell))+1;
    const int cx0=int(std::floor(eye.x/Biomass::kCell)), cz0=int(std::floor(eye.z/Biomass::kCell));
    for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
        const int cx=cx0+dx, cz=cz0+dz;
        float v=std::clamp(vegetation((float(cx)+.5f)*Biomass::kCell,(float(cz)+.5f)*Biomass::kCell),0.f,float(plantlife::standMaxBiomass)*.001f);
        const float old=pl.biomass ? pl.biomass->cell(cx,cz) : 1.f;
        if (std::fabs(v-old)<.05f) v=old;
        else { changed=true; thinner=thinner || std::min(v,old)<1.f; }
        if (v!=1.f) next->cells[vegetationKey(cx,cz)]=v;
    }
    if (!changed) return;
    pl.biomass=next;
    pl.patchesDirty=true;
    std::shared_ptr<const Biomass> snapshot=next;
    for (auto& l:pl.layers) {
        // Above the balance no place opens or closes: only sizes change.
        if (thinner) l.forest->setPlacementFilter([snapshot](const tw::FoliageInstance& plant) { return stands(*snapshot,plant); });
        l.dirty=true;
    }
}

// The meadow as it stands today: the ground plan's colour of the month, straw and seed heads.
inline tw::GrassMeadow meadowOf(const Plant& g,const plantplan::Plan& plan,const plantlife::Phase& ph,const plantlife::Air& air) {
    tw::GrassSpecies s;
    s.name="genesis-ground";
    s.heightCm=uint32_t(std::clamp<I>(g.heightMm/10,3,150));
    s.halfWidthMm=uint32_t(std::clamp<I>(g.leafWidthMm/2,7,40));
    const float white=float(ph.crownSnowPermille)*.0005f;   // rime and snow caught on the blades
    std::array<float,3> c;
    for (std::size_t k=0;k<3;++k) c[k]=std::clamp(float(ph.color[k])*.001f*(1-white)+.85f*white,0.f,1.f);
    const auto srgb=[](float v) { return uint8_t(std::lround(255.f*std::pow(std::clamp(v,0.f,1.f),1/2.2f))); };
    const auto shade=[&](float k) { return tw::GrassRgb{srgb(c[0]*k),srgb(c[1]*k),srgb(c[2]*k)}; };
    // Blades let light through and stand in their own shade: darker at the root, well over the leaf's own
    // reflectance toward the tip, so a sward seen from above matches the ground colour further away.
    s.rootColor=shade(.85f); s.midColor=shade(1.7f); s.tipColor=shade(2.5f);
    s.basalLeaves=2; s.heightVariationPermille=480; s.colorJitterPermille=260; s.curvaturePermille=450;
    const uint32_t bareShare=uint32_t(std::clamp<I>(1000-g.coverPermille,30,600));
    tw::GrassSpecies tall=s;
    tall.name="genesis-ground-tall";
    tall.weightPermille=350; tall.heightCm=std::min<uint32_t>(s.heightCm*3/2,150);
    tall.head=tw::GrassHead::None;   // the engine's heads are two flat diamonds: beside the camera they read as yellow kites
    for (auto* x:{&s,&tall}) {
        plantlife::terra::seasonGrass(*x,plan,ph,air);
        x->dryPermille=std::max(x->dryPermille,bareShare);
        x->flexPermille=1000;   // blowMeadow gives the plan's own bend
    }
    tw::GrassMeadow meadow;
    meadow.species={s,tall};
    return meadow;
}

// ------------------------------------------------------------------ building

// Where the plants of one layer stand: how far they are drawn and on what lattice.
struct Lattice { float rangeM; int32_t spacingCm; uint32_t densityPermille; int32_t chunkCm; int clump=1; float clumpM=0; };

// Forms fill their real cover: plants per square metre = cover / crown area, thinned only as far as the
// instance budget of their range asks.
inline Lattice formLattice(const Plant& p,float viewM,float treeK) {
    const float crown=std::max(float(p.crownMm)*.001f,.03f), cover=std::clamp(float(p.coverPermille)*.001f,.001f,.95f);
    float perM2=cover/(.7854f*crown*crown);
    Lattice out;
    if (p.layer=="ground") {
        // Clumps of a few plants on a 1.1 m lattice, close to the eye.
        out.rangeM=std::clamp(26.f*treeK,12.f,32.f);
        out.spacingCm=std::clamp(int32_t(crown*140.f),110,400);
        const float cell=float(out.spacingCm)*.01f, wanted=perM2*cell*cell;
        out.clump=std::clamp(int(std::ceil(wanted/.8f)),1,9);
        out.clumpM=out.clump>1 ? cell*.42f : 0.f;
        out.densityPermille=uint32_t(std::clamp(wanted/float(out.clump),.02f,.9f)*1000.f);
        out.chunkCm=1600;
        return out;
    }
    const bool tall=p.layer=="canopy";
    // Seen until they are about three pixels tall, at least 60 m.
    out.rangeM=std::min(viewM,std::clamp(float(p.heightMm)*.001f*160.f,60.f,900.f)*std::max(treeK,.4f));
    const float budget=(tall ? 6000.f : 3500.f)/(3.1416f*out.rangeM*out.rangeM);
    perM2=std::min(perM2,budget);
    const float spacing=std::clamp(std::sqrt(.6f/perM2),std::max(crown*.8f,.9f),40.f);
    out.spacingCm=int32_t(spacing*100.f);
    out.densityPermille=uint32_t(std::clamp(perM2*spacing*spacing,.02f,.9f)*1000.f);
    out.chunkCm=out.rangeM<=200.f ? 3200 : 12800;
    return out;
}

// Forest and meadow of the planet's plans. `height` is the drawn ground (cm in, cm out).
// `treeM` scales the forest's detail ranges (quality::Look::treeM, 320 m = the ranges below);
// `calendar`: the year of the biome the scene stands in.
inline Plants buildPlants(const Spec& spec,const tw::TerrainSettings& terrain,int32_t seaCm,
                          std::function<int32_t(int64_t,int64_t)> height,float viewM,float treeM=320.f,
                          const plantlife::Calendar& calendar={},int grassBlades=3072,int grassSegments=3) {
    Plants out;
    out.calendar=calendar;
    out.calm=out.air=plantlife::air(spec.environment);
    const std::string vegetation=envDir("GENESIS_VEGETATION_DIR");
    // Detail ranges: trees were ~2.25 ms of a 3 ms Metal frame from above (0.76M triangles).
    // Weaker profiles shorten them with their tree distance (mobile 110 m: 9/21/41 m).
    const float treeK=std::clamp(treeM/320.f,.2f,2.f);
    // Lattice of possible trees: the denser of the woody layers' covers fills a share of its cells,
    // split between the layers by cover (bushes three to a tree).
    I woody=0, share=0;
    for (const auto& p:spec.plants) if (p.layer=="canopy" || p.layer=="shrub") {
        woody=std::max(woody,p.coverPermille);
        share+=std::clamp<I>(p.coverPermille,1,1000)*(p.layer=="canopy" ? 1 : 3);
    }
    uint32_t id=1;
    for (const auto& p:spec.plants) {
        const bool canopy=p.layer=="canopy", ground=p.layer=="ground";
        if (ground) { out.ground=p; out.groundPlan=planOf(p); out.hasGround=true; }
        const bool form=forms::handles(p);
        if (p.layer=="aquatic" || p.coverPermille<=0 || (ground && !form)) continue;
        Layer l;
        l.plan=planOf(p);
        l.growth=plantlife::growth(l.plan,spec.environment);
        l.tree=!form;
        Lattice lattice;
        if (form) lattice=formLattice(p,viewM,treeK);
        else {
            const I own=std::clamp<I>(p.coverPermille,1,1000)*(canopy ? 1 : 3);
            lattice.rangeM=canopy ? viewM : std::min(viewM,450.f);   // a bush 450 m away is a couple of pixels
            lattice.spacingCm=1100;
            lattice.densityPermille=uint32_t(std::clamp<I>(woody*55/100,0,900)*own/std::max<I>(share,1));
            lattice.chunkCm=12800;
        }
        if (lattice.densityPermille==0) continue;
        l.rangeM=lattice.rangeM; l.chunkCm=lattice.chunkCm;
        tw::ForestSceneSettings settings;
        settings.terrain=terrain;
        settings.biomes.seaLevelCm=seaCm;
        settings.chunkSizeCm=lattice.chunkCm;
        settings.radiusChunks=std::clamp<uint32_t>(uint32_t(lattice.rangeM*100.f/float(lattice.chunkCm))+1,2,8);
        settings.maxResidentChunks=std::min<uint32_t>((2*settings.radiusChunks+1)*(2*settings.radiusChunks+1),289);
        settings.scatter.seed=3+(canopy ? 0 : ground ? 2 : 1);
        settings.scatter.spacingCm=lattice.spacingCm;
        settings.scatter.densityPermille=lattice.densityPermille;
        const int32_t cull=int32_t(lattice.rangeM*100.f);
        if (l.tree) {
            settings.view.highRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_HIGH_M",25))*treeK*100.f);
            settings.view.mediumRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_MEDIUM_M",60))*treeK*100.f);
            settings.view.lowRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_LOW_M",120))*treeK*100.f);
            settings.view.impostorBlendWidthCm=3000;
        } else {
            // Smaller plants lose their detail sooner; ground clumps have no far cards.
            const float h=float(p.heightMm)*.001f;
            const float high=std::clamp(h*4.f,ground ? 5.f : 8.f,25.f)*treeK;
            settings.view.highRangeCm=int32_t(high*100.f);
            settings.view.mediumRangeCm=int32_t(high*2.4f*100.f);
            settings.view.lowRangeCm=ground ? cull : int32_t(high*(canopy ? 5.f : 8.f)*100.f);
            settings.view.impostorBlendWidthCm=ground ? 0 : int32_t(high*100.f);
        }
        settings.view.lowRangeCm=std::min(settings.view.lowRangeCm,cull);
        settings.view.mediumRangeCm=std::min(settings.view.mediumRangeCm,settings.view.lowRangeCm-1);
        settings.view.highRangeCm=std::min(settings.view.highRangeCm,settings.view.mediumRangeCm-1);
        settings.view.impostorBlendWidthCm=std::min({settings.view.impostorBlendWidthCm,2*(cull-settings.view.lowRangeCm),2*(settings.view.lowRangeCm-settings.view.mediumRangeCm)});
        settings.view.cullRangeCm=cull;
        settings.treeGeometry=tw::ArborTreeGeometry::Merged;
        settings.hierarchicalWind=l.tree;
        l.forest=std::make_unique<tw::TerraWeaveForestScene>(settings);

        const auto& preset=presetFor(p,canopy);
        // Botanical textures made neutral: the season tints them (red stars, alien pigments, autumn).
        auto textured=std::make_shared<bool>(false);
        const std::string bark(preset.barkMaterial), leaves(preset.leafMaterial);
        l.forest->setPrototypeDecorator([=](uint32_t prototype,render::Model& model) {
            if (form) { forms::replace(model,p,prototype,lattice.clump,lattice.clumpM); return; }
            if (!vegetation.empty()) tw::applyBotanicalTexture(model,0,vegetation,bark,readFile);
            if (model.materials.size()<2) return;
            auto& leaf=model.materials[1];
            if (leaf.baseTex>=0) {   // a grown tree brings pictures of its own leaves
                neutralise(model.images[std::size_t(leaf.baseTex)]);
                *textured=true;
            } else if (!vegetation.empty() && tw::applyBotanicalTexture(model,1,vegetation,leaves,readFile) && leaf.baseTex>=0 &&
                std::size_t(leaf.baseTex)<model.images.size()) {
                neutralise(model.images[std::size_t(leaf.baseTex)]);
                *textured=true;
            }
            leaf.baseColor={1,1,1,leaf.baseColor.w};
            leaf.thinTransmission=.35f;   // sunlight through the crown: leaves against the light glow
        });
        // Recipe trees come in one prototype with 85..115 % of its size; grown trees and forms in three.
        tw::TreeProfile trial; const int variants=form || grow(trial,p,preset) ? 3 : 1;
        for (int k=0;k<variants;++k,++id) {
            const auto profile=treeProfile(p,preset,id);
            tw::FoliageSpecies placement;
            placement.id=id;
            placement.habit=canopy ? tw::PlantHabit::Tree : tw::PlantHabit::Shrub;
            placement.minHeightCm=seaCm+80;
            // Room above the plan for stands richer than the balance (plantlife::standMaxSize).
            placement.scaleMinPermille=uint32_t(850*plantlife::standMaxSize/1000);
            placement.scaleMaxPermille=uint32_t(1150*plantlife::standMaxSize/1000);
            l.forest->addSpecies(profile,placement,0x47454e45ull+id,tw::botanicalArborMeshSettings(preset));
            if (!k && !form) std::printf("terra plant %s (%s, %s) as %s: %d-%d cm, trunk %d cm\n",p.layer.c_str(),p.habit.c_str(),p.leaf.c_str(),
                std::string(preset.name).c_str(),profile.minHeightCm,profile.maxHeightCm,profile.trunkRadiusCm);
            ++l.species; ++out.species;
        }
        if (form) std::printf("terra plant %s (%s, %s) as its own form: %lld mm tall, %lld mm wide, clumps of %d every %d cm to %.0f m\n",p.layer.c_str(),p.habit.c_str(),
            p.leaf.c_str(),(long long)p.heightMm,(long long)p.crownMm,lattice.clump,lattice.spacingCm,lattice.rangeM);
        l.neutral=*textured ? I(kNeutralLeaf*1000) : 1000;
        l.forest->setHeightSource(height);
        out.layers.push_back(std::move(l));
    }

    // Meadow from the ground plan.
    const Plant* g=spec.plant("ground");
    if (g && g->coverPermille>0 && !forms::handles(*g) && envNumber("GENESIS_WILD_GRASS",1)!=0) {
        out.groundPhase=plantlife::phase(out.groundPlan,out.calendar,250);
        auto meadow=meadowOf(*g,out.groundPlan,out.groundPhase,out.calm);
        // Meadow blades coloured by the plan (black before AIVERSE e7d70775, PR 592);
        // GENESIS_WILD_MEADOW=0 falls back to the classic TerraWeave grass.
        if (const char* v=std::getenv("GENESIS_WILD_MEADOW"); v && *v=='0') meadow.species.clear();
        out.meadow=!meadow.species.empty();
        auto q=tw::meadowGrassQuality(tw::GrassTier::Medium,meadow);
        // Blades and bends of the quality profile (quality::Look::grassBlades / grassSegments): 3072 per
        // 5 m patch is ~120 blades per square metre; phones draw a third of that with two bends.
        q.maxBladesPerPatch=uint32_t(std::clamp(envNumber("GENESIS_WILD_GRASS_BLADES",grassBlades),64,8192));
        q.bladeSegments=uint32_t(std::clamp(envNumber("GENESIS_WILD_GRASS_SEGMENTS",grassSegments),1,4));
        q.maxGpuPatches=213;   // every patch of the widest ring (8: 213 patches; ultra draws ring 6 = 121)
        q.maxUploadsPerFrame=6;
        q.naturalBlades=true;
        out.grass=std::make_unique<tw::GrassPatchRenderer>(q);
        if (out.wind) { tw::GrassPresentationOptions o; o.windSway=true; out.grass->setPresentation(o); }
    }
    return out;
}

// ------------------------------------------------------------------ the year

// The plants' day of the year and age. year: planet years since the world's year 0 counted from
// midwinter (living::World::yearPhase plus whole years).
inline void seasonPlants(Plants& pl,double year) {
    // PlantLife's year starts at the northern spring equinox, a quarter after midwinter.
    const I permille=((I(std::floor((year-std::floor(year))*1000.))+750)%1000);
    pl.worldDays=I(std::floor(year*365.));   // growth counts in the planet's own years
    const int step=int(permille/5);
    if (step!=pl.yearStep) {
        pl.yearStep=step;
        for (auto& l:pl.layers) {
            l.phase=plantlife::phase(l.plan,pl.calendar,I(step)*5);
            // Flowers of the forms: green buds that open into the accent colour; traps and pitchers
            // carry theirs all year.
            const bool organ=l.plan.leaf==plantlife::Leaf::trap || l.plan.leaf==plantlife::Leaf::pitcher;
            const I bloom=organ ? 1000 : l.phase.bloomPermille/50*50;
            auto tint=plantlife::terra::foliageTint(l.plan,l.phase,l.neutral);
            if (l.tree) {   // a crown passes light that single leaves do not show, yellower than what they return; the skin of a leaf returns 2 % of any colour
                const uint32_t through=tint.tintGPermille/6, skin=uint32_t(18000/std::max<I>(l.neutral,1));
                for (auto* t:{&tint.tintRPermille,&tint.tintGPermille,&tint.tintBPermille})
                    *t=std::min<uint32_t>(*t*3/2+skin+(t==&tint.tintRPermille ? through : 0),2000);
            }
            if (!l.tree) {
                // Terra copies materials when the tint changes; its unused deciduous cover carries the
                // flowers' step so that they are copied too (every prototype here is evergreen).
                tint.broadleafCoverPermille=uint32_t(1000-bloom/50);
                const std::array<I,4> now{bloom,l.phase.color[0],l.phase.color[1],l.phase.color[2]};
                if (now!=l.accent) {
                    l.accent=now;
                    for (uint32_t s=1;s<=64;++s) if (auto* m=l.forest->adapter().prototype(s); m && m->materials.size()>2) {
                        const float t=float(bloom)*.001f;
                        auto& c=m->materials[2].baseColor;
                        const auto mix=[&](std::size_t k) { return (float(l.phase.color[k])*(1-t)+float(l.plan.accent[k])*t)*.001f; };
                        c={mix(0),mix(1),mix(2),1};
                    }
                }
            }
            l.forest->setPhenology(tint);
            const int leaf=l.phase.deciduous ? int(l.phase.leafPermille/50) : 20;
            if (leaf!=l.leafStep) { l.leafStep=leaf; l.dirty=true; }
        }
        // The meadow is geometry: 24 looks a year, rebuilt a few patches a frame.
        if (pl.hasGround) {
            const int month=int(permille*24/1000);
            if (month!=pl.meadowStep) {
                pl.meadowStep=month;
                pl.groundPhase=plantlife::phase(pl.groundPlan,pl.calendar,I(month)*1000/24+21);
                if (pl.grass && pl.meadow) {
                    auto q=pl.grass->quality();
                    q.meadow=meadowOf(pl.ground,pl.groundPlan,pl.groundPhase,pl.calm);
                    pl.grass->setQuality(q);
                }
                pl.patchesDirty=true;
            }
        }
    }
    for (auto& l:pl.layers) {
        const I grown=pl.worldDays/std::max<I>(l.growth.matureDays/60,1);
        if (grown!=l.growthStep) { l.growthStep=grown; l.dirty=true; }
    }
}

// Each plant's size (its age, its stand's biomass) and whether it has shed its leaves.
inline void refreshLayer(const Plants& pl,Layer& l,float3 eye) {
    l.dirty=false; l.sized=true;
    const int64_t x=int64_t(eye.x*100.f), z=int64_t(eye.z*100.f), reach=int64_t(l.rangeM*100.f)+2*l.chunkCm;
    const auto plants=l.forest->treesInRect({x-reach,z-reach,x+reach,z+reach},100000);
    std::vector<tw::ForestPlantCondition> out;
    out.reserve(plants.size());
    for (const auto& t:plants) {
        const I grown=plantlife::sizePermille(l.growth,plantlife::ageDays(l.growth,t.key,pl.worldDays));
        const I stand=pl.biomass ? plantlife::stand(pl.biomass->permille(t.xCm,t.zCm)).sizePermille : 1000;
        out.push_back({{t.key,t.speciesId},plantlife::terra::plantState(grown*stand/plantlife::standMaxSize,plantlife::terra::bare(l.phase,t.key))});
    }
    l.forest->setPlantConditions(out);
}

// ------------------------------------------------------------------ the wind

// Blow the weather's wind (or the planet's mean wind) through every layer and the meadow.
// speedMms / fromTenths: Weather.h Now; negative speed: no weather, the planet's own air.
inline void blowPlants(Plants& pl,float dt,I speedMms,I fromTenths) {
    if (!pl.wind) return;
    pl.clock+=dt;
    const auto target=speedMms>=0 ? plantlife::blowing(pl.calm,speedMms,fromTenths) : pl.calm;
    const auto v=plantlife::terra::windMps(target);
    const float k=pl.windKnown ? 1-std::exp(-dt/4.f) : 1.f;   // weather changes its mind at once, air does not
    pl.windKnown=true;
    pl.windX+=(float(v.xMilli)*.001f-pl.windX)*k; pl.windZ+=(float(v.zMilli)*.001f-pl.windZ)*k;
    const float speed=std::max(std::hypot(pl.windX,pl.windZ),.05f);
    // Azimuth it blows toward (north -z, east +x), then a gust front every gust period.
    float toward=std::atan2(pl.windX,-pl.windZ)*1800.f/3.14159265f;
    if (toward<0) toward+=3600.f;
    auto air=plantlife::blowing(pl.calm,I(speed*1000.f),I(toward)+1800);
    air.gustPermille=target.gustPermille;
    const double turn=std::fmod(pl.clock*1000./double(std::max<I>(air.gustPeriodMs,1)),1.);
    const float front=turn<1./3 ? std::pow(std::sin(float(turn)*3.f*3.14159265f),2.f) : 0.f;
    air.loadPermille=I(float(air.loadPermille)*(1+front*float(air.gustPermille)*.001f));
    pl.air=air;
    constexpr I ticks=120;
    for (auto& l:pl.layers) {
        l.forest->setWind(plantlife::terra::plantWind(air,l.plan,ticks,l.tree));
        l.forest->setPresentationTick(uint64_t(pl.clock*double(ticks)));
    }
    if (pl.grass && pl.hasGround) {
        // The meadow's shader leans a blade tip by 0.14 m at 16 m/s: give it the plan's own bend.
        const auto s=plantlife::sway(pl.groundPlan,air);
        const float tip=float(pl.groundPlan.heightMm)*float(s.leanMrad+s.swingMrad)*1e-6f, as=std::min(tip/.14f*16.f,16.f)/speed;
        pl.grass->setWind(pl.windX*as,pl.windZ*as,float(std::fmod(pl.clock*double(s.frequencyMilliHz)*.001,1024.))*6.2831853f,float(air.gustPermille)*.001f);
    }
}

// Stream the forest around the camera and keep the grass patches of the ring around it.
inline void updatePlants(Plants& pl,gfx::Device& dev,float3 eye,int32_t seaCm,float coverPermille,
                         const std::function<int32_t(int64_t,int64_t)>& height) {
    if (!pl.layers.empty()) {
        if (!pl.uploaded) {
            // The far cards are painted while their pixels are still here.
            for (auto& l:pl.layers) if (l.tree) for (uint32_t s=1;s<=64;++s) {
                auto& a=l.forest->adapter();
                if (auto* card=a.billboardPrototype(s)) sculptFarCrown(*card,int(a.billboardAzimuthCount(s)));
            }
            pl.uploaded=true; for (auto& l:pl.layers) pl.uploaded=l.forest->uploadModels(dev) && pl.uploaded;
        }
        const int64_t x=int64_t(eye.x*100.f), z=int64_t(eye.z*100.f);
        bool refreshed=false;
        for (auto& l:pl.layers) {
            const int64_t cx=tw::detail::floorDiv(x,l.chunkCm), cz=tw::detail::floorDiv(z,l.chunkCm);
            l.forest->streamAt({x,z});
            if (cx!=l.chunkX || cz!=l.chunkZ) { l.chunkX=cx; l.chunkZ=cz; l.dirty=true; }
            // One layer a frame, except when it must not be seen at the wrong size.
            if (l.dirty && (!refreshed || !l.sized)) {
                const auto t0=std::chrono::steady_clock::now();
                refreshLayer(pl,l,eye);
                refreshed=true;
                pl.refreshMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
            }
        }
    }
    if (!pl.grass) return;
    constexpr int kPatchCm=500;
    const int kRing=std::clamp(pl.grassRing,1,8);   // 5 m patches within ~25 m of the camera
    static const int kInner=std::clamp(envNumber("GENESIS_WILD_GRASS_INNER",1),0,8), kMiddle=std::max(kInner,std::clamp(envNumber("GENESIS_WILD_GRASS_MIDDLE",3),0,8));
    const int cx=int(std::floor(eye.x*100.f/kPatchCm)), cz=int(std::floor(eye.z*100.f/kPatchCm));
    if (cx!=pl.grassX || cz!=pl.grassZ || kRing!=pl.builtRing || pl.grassPermille!=pl.builtPermille || pl.patchesDirty) {
        pl.grassX=cx; pl.grassZ=cz; pl.builtRing=kRing; pl.builtPermille=pl.grassPermille; pl.patchesDirty=false;
        pl.patches.clear();
        // Low plants disappear under the snow.
        const float unburied=1.f-.85f*float(pl.groundPhase.snowPermille)*.001f;
        for (int j=-kRing;j<=kRing;++j) for (int i=-kRing;i<=kRing;++i) {
            if (i*i+j*j>kRing*kRing+1) continue;
            tw::GrassPatch p;
            const int64_t x0=int64_t(cx+i)*kPatchCm, z0=int64_t(cz+j)*kPatchCm;
            if (height(x0+kPatchCm/2,z0+kPatchCm/2)<seaCm+60) continue;
            p.bounds={x0,z0,x0+kPatchCm,z0+kPatchCm};
            p.key=(uint64_t(uint32_t(cx+i))<<32)^uint64_t(uint32_t(cz+j))^0x9e37ull;
            // Full density in the ring at the feet, half to three rings, a quarter beyond: the
            // meadow was ~1.75 ms of a 4 ms Metal frame on foot, and far blades are a few pixels.
            const int r2=i*i+j*j, full=std::max(int(std::int64_t(pl.grass->quality().maxBladesPerPatch)*std::clamp(pl.grassPermille,50,1000)/1000),64);
            p.maximumBlades=uint32_t(r2<=kInner*kInner+1 ? full : r2<=kMiddle*kMiddle+1 ? full/2 : full/4);
            float cover=std::clamp(coverPermille,0.f,1000.f)*unburied;
            if (pl.biomass) {
                // Grazed sward: fewer and shorter blades (steps of 5 %, so patches rebuild rarely).
                const I b=pl.biomass->permille(x0+kPatchCm/2,z0+kPatchCm/2)/50*50;
                const auto stand=plantlife::stand(b);
                p.environment=plantlife::terra::plantState(std::min<I>(stand.sizePermille,1000),false);
                // Terra thins young grass by its age as well; take that back out of the cover.
                cover=std::min(cover*float(stand.countPermille)/float(std::max<uint64_t>(p.environment.ageTicks,1)),1000.f);
            }
            p.coveragePermille=uint32_t(cover);
            p.seed=p.key*0x2545f4914f6cdd1dull;
            pl.patches.push_back(p);
        }
    }
    pl.grass->update(dev,std::span<const tw::GrassPatch>(pl.patches),[height,seaCm](int64_t x,int64_t z) {
        return std::max(height(x,z),seaCm-200);
    });
}

inline void drawPlants(const Plants& pl,render::Renderer3D& r) {
    static const bool trees=envNumber("GENESIS_WILD_TREES",1)!=0;
    const auto t0=std::chrono::steady_clock::now();
    if (trees && pl.uploaded) for (const auto& l:pl.layers) l.forest->submit(r);
    pl.submitMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    if (pl.grass) pl.grass->draw(r);
}

inline void releasePlants(Plants& pl,gfx::Device& dev) {
    for (auto& l:pl.layers) { l.forest->shutdownAsync(); if (pl.uploaded) l.forest->releaseModels(dev); }
    if (pl.grass) pl.grass->shutdown(dev);
    pl=Plants{};
}

// ------------------------------------------------------------------ ground materials

enum class Surface : int { grass=0, floor=1, sand=2, rock=3, count=4 };

// One GPU copy of each terrain-pbr map, borrowed by every tile model.
struct GroundMaterials {
    std::array<render::Material,4> materials{};
    std::unique_ptr<render::Model> palette;   // owns the images; tiles borrow their GPU textures
    std::array<float,4> repeatM{3.f,3.f,2.5f,4.f};
    std::array<std::array<float,3>,4> mean{};   // linear mean colour of each base-colour map
    bool textured=false;
    bool bare=false;   // no plants on the land (Mars, Venus): sand and rock maps, no grass or leaf litter
    bool blended=false;   // one material that blends the surfaces per pixel (GroundBlend.h); off on weak machines

    void load(gfx::Device& dev) {
        const std::string dir=envDir("GENESIS_TERRAIN_DIR");
        if (blended && loadBlended(dev,dir)) return;
        blended=false;
        const char* stems[4]={"grass","forest_floor","river_sand","granite_rock"};
        // A green grass map tinted red turns yellow-green: bare land uses the mineral maps only.
        if (bare) { stems[0]="river_sand"; stems[1]="granite_rock"; }
        render::MeshBuilder dot;
        dot.addTriangle(dot.addVertex({0,0,0},{0,1,0},0xffffffffu),dot.addVertex({.01f,0,0},{0,1,0},0xffffffffu),dot.addVertex({0,0,.01f},{0,1,0},0xffffffffu));
        palette=render::modelFromParts("genesis-ground-palette",{{"dot",&dot,render::Material{},{}}});
        for (int s=0;s<4;++s) {
            auto& m=materials[std::size_t(s)];
            m.roughness=.9f; m.metallic=0;
            if (dir.empty()) continue;
            const auto add=[&](const std::string& suffix) {
                std::string bytes;
                render::Image img;
                if (!readFile(dir+"/"+stems[s]+"_"+suffix+"_repeat.png",bytes) || !render::decodeImage(bytes,img)) return -1;
                img.name=std::string(stems[s])+"_"+suffix;
                img.repeat=true;
                if (suffix=="basecolor") {
                    // Grass and leaf litter take the plants' colour of the month: a green map cannot turn to straw.
                    if (!bare && s<2) neutralise(img);
                    mean[std::size_t(s)]=meanColour(img);
                }
                palette->images.push_back(std::move(img));
                return int(palette->images.size()-1);
            };
            m.baseTex=add("basecolor");
            m.normalTex=add("normal");
            m.mrTex=add("orm");
            m.occlusionTex=m.mrTex;
            m.roughness=1;
            textured=textured || m.baseTex>=0;
        }
        // The palette's own material samples every image so the upload keeps them all.
        palette->materials.insert(palette->materials.end(),materials.begin(),materials.end());
        render::uploadModel(dev,*palette);
    }
    void release(gfx::Device& dev) {
        if (palette) render::releaseModel(dev,*palette);
        palette.reset(); textured=false;
    }
    // The packed maps of GroundBlend.h and the material that blends them; false when a map is missing.
    bool loadBlended(gfx::Device& dev,const std::string& dir) {
        if (dir.empty()) return false;
        const char* stems[4]={bare ? "gravel_soil" : "grass",bare ? "pebble_sand" : "forest_floor","river_sand","schist_rock"};
        const float relief[4]={.03f,.045f,.018f,.09f};   // the maps' height range over their width
        std::array<render::Image,4> packed;
        std::array<std::thread,4> work;
        for (int s=0;s<4;++s) work[std::size_t(s)]=std::thread([&,s] {
            std::string a, b;
            render::Image colour, height;
            const std::string stem=dir+"/"+stems[s];
            if (readFile(stem+"_basecolor_repeat.png",a) && render::decodeImage(a,colour) &&
                readFile(stem+"_height_repeat.png",b) && render::decodeImage(b,height))
                packed[std::size_t(s)]=groundblend::pack(colour,height,relief[s],groundblend::kSlots[s]);
        });
        for (auto& w:work) w.join();
        for (const auto& i:packed) if (i.rgba.empty()) return false;
        groundblend::whitenOrigin(packed[3]);
        render::MeshBuilder dot;
        dot.addTriangle(dot.addVertex({0,0,0},{0,1,0},0xffffffffu),dot.addVertex({.01f,0,0},{0,1,0},0xffffffffu),dot.addVertex({0,0,.01f},{0,1,0},0xffffffffu));
        palette=render::modelFromParts("genesis-ground-palette",{{"dot",&dot,render::Material{},{}}});
        for (auto& i:packed) palette->images.push_back(std::move(i));
        render::uploadModel(dev,*palette);
        textured=true;
        return true;
    }
    void setProgram(std::shared_ptr<const render::graph::Program> p) {
        render::Material m;
        m.name="ground"; m.metallic=0; m.roughness=.95f;
        for (std::size_t i=0;i<p->textures.size() && i<4;++i)
            for (int s=0;s<4;++s) if (p->textures[i]==groundblend::kSlots[s]) m.graphTextures[i]=s;
        m.baseTex=3;   // rock (GroundBlend.h)
        m.shaderGraph=std::move(p);
        materials.fill(m);
    }
    // A tile model's own copy of the materials and borrowed images.
    void attach(render::Model& m) const {
        m.images.clear();
        if (palette) for (const auto& owner:palette->images) {
            render::Image img;
            img.name=owner.name; img.width=owner.width; img.height=owner.height;
            img.repeat=true; img.tex=owner.tex; img.borrowedTexture=true;
            img.gpuCompressed=owner.gpuCompressed; img.gpuNormalXY=owner.gpuNormalXY;
            m.images.push_back(std::move(img));
        }
        m.materials.assign(materials.begin(),materials.end());
    }
};

} // namespace aiverse::genesis::scene::terra

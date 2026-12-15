// The planet's plants and ground drawn by the engine's TerraWeave ("Terra"), from GENESIS plans.
//
// GENESIS decides WHAT grows (Herd.h Plant: the plantplan reply of the planet); TerraWeave draws it:
//   - trees and shrubs: TerraWeaveForestScene with Arbor prototypes (LOD down to impostors, merged
//     instanced draws). Each plan picks the nearest botanical preset (oak, spruce, poplar, apple)
//     for its branching recipe and textures, then takes the plan's height, trunk and crown; leaf
//     textures are tinted by the plan's leaf colour over the preset's own, so red-star or alien
//     foliage keeps its colour while keeping the texture's detail;
//   - grass: TerraWeave GrassPatchRenderer with a meadow of grass species built from the ground
//     plan (height, blade width, colours, dry share);
//   - ground: terrain tiles drawn as models with the terrain-pbr materials (grass, forest floor,
//     sand, rock), chosen per triangle by height above the sea, slope and a world noise, tinted by
//     the planet's soil and plant colour. One GPU copy of each texture is shared by every tile.
//
// Textures come from the engine's catalog packages `vegetation-pbr` and `terrain-pbr`
// (`aiverse_pkg.py fetch`): GENESIS_VEGETATION_DIR and GENESIS_TERRAIN_DIR name their
// `textures/` folders. Without them everything still draws, untextured.
//
// Limitations: four presets stand in for every plan's branching (a plan's own branch angle,
// stems and leaf size only scale them); the ground has hard material borders between triangles
// (no splat blending); grass and tree placement do not yet follow biomes (Landscape.h).
#pragma once

#include "Herd.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/TerraWeaveBotanicalForest.h"
#include "engine/render/TerraWeaveGrassRender.h"
#include "engine/world/TerraWeaveForestScene.h"
#include "engine/world/TerraWeaveTreePresets.h"
#include <algorithm>
#include <array>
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

// The plan's sizes on the preset's recipe. Heights in cm, trunk radius from the plan's stem.
inline tw::TreeProfile treeProfile(const Plant& p,const tw::TreePreset& preset,uint32_t id) {
    tw::TreeProfile out=preset.profile;
    out.speciesId=id;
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
    return out;
}

inline std::array<float,3> linear3(const std::array<float,3>& c) {
    return {std::clamp(c[0],0.f,1.f),std::clamp(c[1],0.f,1.f),std::clamp(c[2],0.f,1.f)};
}

// Mean linear colour of the opaque texels of an RGBA8 image (sRGB-encoded).
inline std::array<float,3> meanColour(const render::Image& img) {
    double s[3]={0,0,0}; double n=0;
    const auto lin=[](uint8_t v) { const float c=float(v)/255.f; return c<=.04045f ? c/12.92f : std::pow((c+.055f)/1.055f,2.4f); };
    for (std::size_t i=0;i+3<img.rgba.size();i+=4*7) {
        if (img.rgba[i+3]<128) continue;
        for (int k=0;k<3;++k) s[k]+=lin(img.rgba[i+std::size_t(k)]);
        n+=1;
    }
    if (n<1) return {1,1,1};
    return {float(s[0]/n),float(s[1]/n),float(s[2]/n)};
}

struct Plants {
    std::unique_ptr<tw::TerraWeaveForestScene> forest;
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
    // Vegetation per 128 m cell (key -> 0..1) the forest's placement filter reads; replaced, never edited,
    // because the forest's workers read it while chunks build.
    std::shared_ptr<const std::unordered_map<uint64_t,float>> vegetation;
    int vegetationFrame=0;
};

inline uint64_t vegetationKey(int64_t cx,int64_t cz) { return (uint64_t(uint32_t(int32_t(cx)))<<32)|uint32_t(int32_t(cz)); }

// Thin the forest where grazers ate it down (living::World::vegetation): a tree stays while a
// stable hash of its position is below the vegetation of its cell, so the same trees go first
// and come back first. Sampled every `every` calls over the cells in view; the forest
// re-streams only when some cell moved by 5 % or more.
inline void updateVegetation(Plants& pl,float3 eye,float viewM,const std::function<float(float,float)>& vegetation,int every=120) {
    if (!pl.forest || !vegetation) return;
    if (pl.vegetation && ++pl.vegetationFrame<every) return;
    pl.vegetationFrame=0;
    constexpr float kCell=128.f;
    auto next=std::make_shared<std::unordered_map<uint64_t,float>>();
    bool changed=!pl.vegetation;
    const int span=int(std::ceil(viewM/kCell));
    const int cx0=int(std::floor(eye.x/kCell)), cz0=int(std::floor(eye.z/kCell));
    for (int dz=-span;dz<=span;++dz) for (int dx=-span;dx<=span;++dx) {
        const int cx=cx0+dx, cz=cz0+dz;
        float v=std::clamp(vegetation((float(cx)+.5f)*kCell,(float(cz)+.5f)*kCell),0.f,1.f);
        const auto key=vegetationKey(cx,cz);
        float old=1.f;
        if (pl.vegetation) if (auto it=pl.vegetation->find(key); it!=pl.vegetation->end()) old=it->second;
        if (std::fabs(v-old)<.05f) v=old; else changed=true;
        if (v<1.f) (*next)[key]=v;
    }
    if (!changed) return;
    pl.vegetation=next;
    std::shared_ptr<const std::unordered_map<uint64_t,float>> snapshot=next;
    pl.forest->setPlacementFilter([snapshot](const tw::FoliageInstance& tree) {
        const int64_t cx=tree.xCm>=0 ? tree.xCm/12800 : (tree.xCm-12799)/12800;
        const int64_t cz=tree.zCm>=0 ? tree.zCm/12800 : (tree.zCm-12799)/12800;
        const auto it=snapshot->find(vegetationKey(cx,cz));
        if (it==snapshot->end()) return true;
        uint64_t h=uint64_t(tree.xCm)*0x9e3779b97f4a7c15ull^uint64_t(tree.zCm)*0xc2b2ae3d27d4eb4full;
        h^=h>>31; h*=0xbf58476d1ce4e5b9ull; h^=h>>29;
        return float(h>>40)/float(1ull<<24)<it->second;
    });
}

// Forest and meadow of the planet's plans. `height` is the drawn ground (cm in, cm out).
// `treeM` scales the forest's detail ranges (quality::Look::treeM, 320 m = the ranges below).
inline Plants buildPlants(const Spec& spec,const tw::TerrainSettings& terrain,int32_t seaCm,
                          std::function<int32_t(int64_t,int64_t)> height,float viewM,float treeM=320.f) {
    Plants out;
    tw::ForestSceneSettings settings;
    settings.terrain=terrain;
    settings.biomes.seaLevelCm=seaCm;
    settings.chunkSizeCm=12800;
    settings.radiusChunks=std::clamp<uint32_t>(uint32_t(viewM*100.f/12800.f)+1,2,8);
    settings.maxResidentChunks=std::min<uint32_t>((2*settings.radiusChunks+1)*(2*settings.radiusChunks+1),289);
    // Lattice of possible plants: the denser of the woody layers' covers fills a share of its cells.
    I woody=0;
    for (const auto& p:spec.plants) if (p.layer=="canopy" || p.layer=="shrub") woody=std::max(woody,p.coverPermille);
    settings.scatter.spacingCm=1100;
    settings.scatter.densityPermille=uint32_t(std::clamp<I>(woody*55/100,0,900));
    // Detail ranges: trees were ~2.25 ms of a 3 ms Metal frame from above (0.76M triangles).
    // Weaker profiles shorten them with their tree distance (mobile 110 m: 9/21/41 m).
    const float treeK=std::clamp(treeM/320.f,.2f,2.f);
    settings.view.highRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_HIGH_M",25))*treeK*100.f);
    settings.view.mediumRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_MEDIUM_M",60))*treeK*100.f);
    settings.view.lowRangeCm=int32_t(float(envNumber("GENESIS_WILD_TREE_LOW_M",120))*treeK*100.f);
    settings.view.cullRangeCm=int32_t(viewM*100.f);
    settings.view.impostorBlendWidthCm=3000;
    settings.treeGeometry=tw::ArborTreeGeometry::Merged;
    out.forest=std::make_unique<tw::TerraWeaveForestScene>(settings);

    // Botanical textures, with the leaf colour of the plan over the preset's (red stars, alien pigments).
    const std::string vegetation=envDir("GENESIS_VEGETATION_DIR");
    struct Look { std::string bark, leaf; std::array<float,3> colour; };
    auto looks=std::make_shared<std::map<uint32_t,Look>>();
    {
        out.forest->setPrototypeDecorator([vegetation,looks](uint32_t id,render::Model& model) {
            const auto it=looks->find(id);
            if (it==looks->end()) return;
            if (vegetation.empty()) {
                // No botanical textures: the leaf material takes the plan's pigment colour as is
                // (Pigment.h: green under the Sun, near black under a red dwarf, orange under an F star).
                if (model.materials.size()>=2) {
                    const auto& c=it->second.colour;
                    model.materials[1].baseColor={c[0],c[1],c[2],model.materials[1].baseColor.w};
                }
                return;
            }
            tw::applyBotanicalTexture(model,0,vegetation,it->second.bark,readFile);
            if (!tw::applyBotanicalTexture(model,1,vegetation,it->second.leaf,readFile) || model.materials.size()<2) return;
            auto& leaf=model.materials[1];
            if (leaf.baseTex<0 || std::size_t(leaf.baseTex)>=model.images.size()) return;
            const auto mean=meanColour(model.images[std::size_t(leaf.baseTex)]);
            const auto& c=it->second.colour;
            // Keep the texture's brightness pattern, move its average to the plan's colour.
            leaf.baseColor={std::clamp(c[0]/std::max(mean[0],.01f),0.f,4.f),std::clamp(c[1]/std::max(mean[1],.01f),0.f,4.f),
                            std::clamp(c[2]/std::max(mean[2],.01f),0.f,4.f),1};
        });
    }
    uint32_t id=1;
    for (const auto& p:spec.plants) {
        if (p.layer!="canopy" && p.layer!="shrub") continue;
        const bool canopy=p.layer=="canopy";
        const auto& preset=presetFor(p,canopy);
        const auto profile=treeProfile(p,preset,id);
        tw::FoliageSpecies placement;
        placement.id=id;
        placement.habit=canopy ? tw::PlantHabit::Tree : tw::PlantHabit::Shrub;
        // Cover decides the share of the lattice each layer takes.
        placement.weight=uint32_t(std::clamp<I>(p.coverPermille,1,1000)*(canopy ? 1 : 3));
        placement.minHeightCm=seaCm+80;
        (*looks)[id]={std::string(preset.barkMaterial),std::string(preset.leafMaterial),linear3(p.leafColor)};
        out.forest->addSpecies(profile,placement,0x47454e45ull+id,tw::botanicalArborMeshSettings(preset));
        std::printf("terra plant %s (%s, %s) as %s: %d-%d cm, trunk %d cm\n",p.layer.c_str(),p.habit.c_str(),p.leaf.c_str(),
            std::string(preset.name).c_str(),profile.minHeightCm,profile.maxHeightCm,profile.trunkRadiusCm);
        ++id; ++out.species;
    }
    out.forest->setHeightSource(height);

    // Meadow from the ground plan.
    if (const auto* g=spec.plant("ground"); g && g->coverPermille>0 && envNumber("GENESIS_WILD_GRASS",1)!=0) {
        tw::GrassSpecies s;
        s.name="genesis-ground";
        s.heightCm=uint32_t(std::clamp<I>(g->heightMm/10,3,150));
        s.halfWidthMm=uint32_t(std::clamp<I>(g->leafWidthMm/2,7,40));
        const auto c=linear3(g->leafColor);
        const auto srgb=[](float v) { return uint8_t(std::lround(255.f*std::pow(std::clamp(v,0.f,1.f),1/2.2f))); };
        const auto shade=[&](float k) { return tw::GrassRgb{srgb(c[0]*k),srgb(c[1]*k),srgb(c[2]*k)}; };
        s.rootColor=shade(.7f); s.midColor=shade(1.1f); s.tipColor=shade(1.5f);
        s.dryPermille=uint32_t(std::clamp<I>(1000-g->coverPermille,30,600));
        tw::GrassSpecies tall=s;
        tall.name="genesis-ground-tall";
        tall.weightPermille=350; tall.heightCm=std::min<uint32_t>(s.heightCm*3/2,150);
        tall.head=tw::GrassHead::Panicle; tall.headPermille=180;
        tw::GrassMeadow meadow;
        meadow.species={s,tall};
        // Meadow blades coloured by the plan (black before AIVERSE e7d70775, PR 592);
        // GENESIS_WILD_MEADOW=0 falls back to the classic TerraWeave grass.
        if (const char* v=std::getenv("GENESIS_WILD_MEADOW"); v && *v=='0') meadow.species.clear();
        out.meadow=!meadow.species.empty();
        auto q=tw::meadowGrassQuality(tw::GrassTier::Medium,meadow);
        q.maxBladesPerPatch=uint32_t(std::clamp(envNumber("GENESIS_WILD_GRASS_BLADES",3072),64,8192));   // 5 m patches: ~120 blades per square metre
        q.maxGpuPatches=213;   // every patch of the widest ring (8: 213 patches; ultra draws ring 6 = 121)
        q.maxUploadsPerFrame=6;
        q.naturalBlades=true;
        out.grass=std::make_unique<tw::GrassPatchRenderer>(q);
    }
    return out;
}

// Stream the forest around the camera and keep the grass patches of the ring around it.
inline void updatePlants(Plants& pl,gfx::Device& dev,float3 eye,int32_t seaCm,float coverPermille,
                         const std::function<int32_t(int64_t,int64_t)>& height) {
    if (pl.forest && pl.species>0) {
        if (!pl.uploaded) pl.uploaded=pl.forest->uploadModels(dev);
        pl.forest->streamAt({int64_t(eye.x*100.f),int64_t(eye.z*100.f)});
    }
    if (!pl.grass) return;
    constexpr int kPatchCm=500;
    const int kRing=std::clamp(pl.grassRing,1,8);   // 5 m patches within ~25 m of the camera
    static const int kInner=std::clamp(envNumber("GENESIS_WILD_GRASS_INNER",1),0,8), kMiddle=std::max(kInner,std::clamp(envNumber("GENESIS_WILD_GRASS_MIDDLE",3),0,8));
    const int cx=int(std::floor(eye.x*100.f/kPatchCm)), cz=int(std::floor(eye.z*100.f/kPatchCm));
    if (cx!=pl.grassX || cz!=pl.grassZ || kRing!=pl.builtRing || pl.grassPermille!=pl.builtPermille) {
        pl.grassX=cx; pl.grassZ=cz; pl.builtRing=kRing; pl.builtPermille=pl.grassPermille;
        pl.patches.clear();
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
            p.coveragePermille=uint32_t(std::clamp(coverPermille,0.f,1000.f));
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
    if (trees && pl.forest && pl.uploaded) pl.forest->submit(r);
    if (pl.grass) pl.grass->draw(r);
}

inline void releasePlants(Plants& pl,gfx::Device& dev) {
    if (pl.forest) { pl.forest->shutdownAsync(); if (pl.uploaded) pl.forest->releaseModels(dev); }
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

    void load(gfx::Device& dev) {
        const std::string dir=envDir("GENESIS_TERRAIN_DIR");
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
                if (suffix=="basecolor") mean[std::size_t(s)]=meanColour(img);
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

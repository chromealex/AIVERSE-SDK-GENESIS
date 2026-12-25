// GENESIS live scene: the `world` reply of the plugin drawn as terrain, sea, grove and a walking herd.
//
//   genesis_scene [request-json]        default: earth with a producer, a grazer and a predator species
//
// Controls: drag / arrows orbit, wheel / +- zoom, 1..6 preset (earth, superEarth, ocean, redStar, locked,
// alteredAir), P next real planet of the exoplanet catalogue (src/ExoplanetCatalog.h), N new herd seed,
// G / H gravity -/+ 200 milliG, F camera on the next niche (herd, hunters, flyers, swimmers, crawlers).
// Idle for 3 s: the camera orbits slowly. A request {"planet":"trappist-1f"} (or GENESIS_SCENE_PLANET=id)
// starts on a real planet: the world reply then carries its derived conditions and its plans.
// Env: GENESIS_SCENE_WARMUP=N ticks before the first frame (default 900 = 30 s), GENESIS_SCENE_DISTANCE=metres camera,
//      GENESIS_SCENE_GLB=<file.glb> draws that static model (its own legs, no gait) instead of the primitive deer.
//      GENESIS_SCENE_RECORD=<dir> writes frames <dir>/f00000.ppm... at fixed 1/30 s steps, then quits after
//      GENESIS_SCENE_RECORD_FRAMES (default 300 = 10 s); run.sh --video turns them into an MP4 with ffmpeg.
//      GENESIS_SCENE_FOCUS=herd|hunters|flyers|swimmers|crawlers: the niche the camera follows first.
//      GENESIS_SCENE_PITCH=radians: camera pitch on the herd (1.45 looks down on the whole biome map),
//      GENESIS_SCENE_FOG=permille of the default haze.
//      Biomes (src/Landscape.h, docs/landscape.md): the atlas is laid on the terrain around a home biome (the
//      one the grazers migrate from, else the largest land biome with grazers; GENESIS_SCENE_LATITUDE in
//      tenths of a degree or GENESIS_SCENE_BIOME=atlas id pick another; GENESIS_SCENE_BIOMES=0: one climate).
//      Ground colour follows the month, plants their biome, animals their active hours and migrations.
//      Day and season (src/Biome.h): the sun follows the latitude of the biome the herd lives in now,
//      through GENESIS_SCENE_DAY_SECONDS per planet day (default 180) and a year of
//      GENESIS_SCENE_YEAR_SECONDS (default 1440). GENESIS_SCENE_TIME=0..1000 start of day (500 noon,
//      default 380), GENESIS_SCENE_SEASON=0..1000 of the year from the northern spring equinox
//      (default: local midsummer). A tidally locked sun stands still.
//      Plants (src/PlantLife.h) sway in the planet's wind, are sized by their age and change with the
//      biome's months: leaf-out, blossom, autumn colour, leaf fall, dry grass, snow on crowns and ground.
//      GENESIS_SCENE_GROWTH_DAYS=N shifts the stands N days forward in their lives.
//      GENESIS_SCENE_CACHE=<dir> baked creature GLBs (default ~/.cache/genesis-build/creatures),
//      GENESIS_SCENE_BAKE=0 primitives only, GENESIS_SCENE_BAKE_WAIT=1 wait for every bake before the first
//      frame (run.sh --capture / --video set it), GENESIS_SCENE_BAKE_TIMEOUT=seconds per bake (300),
//      GENESIS_SCENE_BAKER=<genesis_bake> the baker (default: next to this executable).
//
// Bodies: every niche's planet plan is meshed by the C++ mesher into a skinned GLB with its own gait
// clips (Creatures.h), one per grazer founder line and one per other plan, cached on disk. Until a bake
// is ready, or when it fails, the primitive bodies of Body.h and Critters.h stand in.
// Limitations: everything model-side is listed in Herd.h. Here: baked flyers keep their wings still
// (no flap clip yet), baked swimmers bend as a whole, the sea is a flat translucent plane, the terrain
// is a static 1 m grid.
#include "Body.h"
#include "SmallLife.h"
#include "Creatures.h"
#include "Critters.h"
#include "Herd.h"
#include "Atmosphere.h"
#include "PlanetRequest.h"
#include "ExoplanetCatalog.h"
#include "Biome.h"
#include "PlantLife.h"
#include "SceneSound.h"
#include "engine/audio/Audio.h"
#include "engine/data/Json.h"
#include "engine/platform/InputFlow.h"
#include "engine/platform/Platform.h"
#include "engine/platform/Plugins.h"
#include "engine/render/Model.h"
#include "engine/render/Prisma.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <thread>

using namespace aiverse;
using namespace aiverse::genesis::scene;
namespace ei = aiverse::lib::gameplay::inputflow;
namespace pj = aiverse::plugins::json;

namespace {
const char* const kPresets[6]={"earth","superEarth","ocean","redStar","locked","alteredAir"};
const char* const kFocus[5]={"herd","hunters","flyers","swimmers","crawlers"};
namespace bp=aiverse::genesis::bodyplan;
namespace behavior=aiverse::genesis::behavior;
namespace animate=aiverse::genesis::animate;

float3 mix(float3 a,float3 b,float t) { return a+(b-a)*std::clamp(t,0.f,1.f); }
uint32_t rgb(float3 c) { return render::rgbaf({c.x,c.y,c.z,1}); }

// Cold planets bleach the palette, hot ones yellow it.
float3 climate(const Spec& s,float3 c) {
    const float t=std::clamp(float(s.temperatureC-15)/30.f,-1.f,1.f);
    return t<0 ? mix(c,{.78f,.8f,.8f},-t*.6f) : mix(c,{.78f,.68f,.36f},t*.5f);
}

// Plan colours are linear; vertex colours are display values.
float3 display(const std::array<float,3>& c,float k=1) {
    return {std::pow(std::clamp(c[0]*k,0.f,1.f),1/2.2f),std::pow(std::clamp(c[1]*k,0.f,1.f),1/2.2f),
            std::pow(std::clamp(c[2]*k,0.f,1.f),1/2.2f)};
}

// Linear thousandths (Landscape.h colours) to a display colour.
float3 display(const std::array<I,3>& c) {
    return display(std::array<float,3>{float(c[0])*.001f,float(c[1])*.001f,float(c[2])*.001f});
}

// The season's ground of the biomes at a point: four ecotone picks averaged, so borders blend
// over a few metres instead of a line. Cover over soil, snow over both.
float3 biomeGround(Herd& h,float x,float z,int month,std::uint64_t salt) {
    const auto* map=h.map();
    float3 sum{0,0,0};
    for (std::uint64_t k=0;k<4;++k) {
        const int b=h.biomePick(x,z,salt*4+k);
        const auto g=map->ground(b,month);
        float3 c=mix(display(g.soil),display(g.cover)*.92f,float(g.coverPermille)/1000.f);
        c=mix(c,{.92f,.94f,.97f},float(g.snowPermille)/1000.f);
        sum=sum+c;
    }
    return sum*.25f;
}

// bed: the water's light on the sea bed (SmallLife.h), 1 without it.
render::Mesh terrainMesh(gfx::Device& dev,Herd& h,int month,const std::function<float3(float,float,float)>& bed) {
    const float ext=Herd::kArena+10.f, step=1.f, sea=h.seaLevel();
    const int n=int(2*ext/step);
    const auto& s=h.spec();
    std::vector<float> ys(std::size_t((n+1)*(n+1)));
    auto at=[&](int i,int j) -> float& { return ys[std::size_t(j*(n+1)+i)]; };
    for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) at(i,j)=h.heightAt(-ext+float(i)*step,-ext+float(j)*step);
    render::MeshBuilder b;
    const float3 sand=climate(s,{.76f,.7f,.52f}), rock=climate(s,{.45f,.42f,.4f}), wet={.42f,.38f,.3f};
    float3 grass=climate(s,{.28f,.47f,.2f}), dry=climate(s,{.5f,.52f,.3f});
    if (s.planned) {
        // The ground layer's own foliage over bare soil, as much as it covers; none: bare soil.
        const float3 soil=climate(s,{.52f,.45f,.36f});
        const auto* g=s.plant("ground");
        const float cover=g ? std::clamp(float(g->coverPermille)/1000.f,0.f,1.f) : 0.f;
        const float3 leaf=g ? display(g->leafColor,.9f) : soil;
        grass=mix(soil,leaf,cover);
        if (!g) grass=soil;
        dry=mix(grass,soil,.6f);
    }
    for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) {
        const int i0=std::max(i-1,0), i1=std::min(i+1,n), j0=std::max(j-1,0), j1=std::min(j+1,n);
        const float dx=(at(i1,j)-at(i0,j))/(float(i1-i0)*step), dz=(at(i,j1)-at(i,j0))/(float(j1-j0)*step);
        const float3 nrm=render::normalize({-dx,1,-dz});
        const float y=at(i,j), above=y-sea;
        float3 c=above<0 ? wet : above<.7f ? sand : mix(grass,dry,(above-.7f)/40.f);
        if (h.map() && above>=.7f) {
            const float x=-ext+float(i)*step, z=-ext+float(j)*step;
            c=biomeGround(h,x,z,month,std::uint64_t(j*(n+1)+i));
        }
        if (above>=0) c=mix(c,rock,(.86f-nrm.y)/.12f);
        if (above<0 && bed) {
            const float3 lit=bed(-ext+float(i)*step,-ext+float(j)*step,y);
            c={c.x*lit.x,c.y*lit.y,c.z*lit.z};
        }
        // Cheap per-vertex variation so the grid does not read as a flat colour.
        const float v=.92f+.16f*unit(hash(std::uint64_t(i),std::uint64_t(j)));
        b.addVertex({-ext+float(i)*step,y,-ext+float(j)*step},nrm,rgb(c*v));
    }
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        const uint32_t a=uint32_t(j*(n+1)+i), bb=a+1, c=a+uint32_t(n+1), d=c+1;
        b.addTriangle(a,c,bb); b.addTriangle(bb,c,d);
    }
    return b.upload(dev);
}

render::Mesh seaMesh(gfx::Device& dev,float y) {
    render::MeshBuilder b;
    const float e=400.f;
    const uint32_t c=render::rgba(255,255,255);
    const uint32_t v0=b.addVertex({-e,y,-e},{0,1,0},c), v1=b.addVertex({e,y,-e},{0,1,0},c),
        v2=b.addVertex({e,y,e},{0,1,0},c), v3=b.addVertex({-e,y,e},{0,1,0},c);
    b.addTriangle(v0,v3,v1); b.addTriangle(v1,v3,v2);
    return b.upload(dev);
}

// One tree at unit Tree.scale, from the biosphere growth (schema 26 to 28 replies).
render::Mesh treeMesh(gfx::Device& dev,const Spec& s) {
    const float h=std::max(float(s.growth.leaderMm)*.001f,.8f), r=std::max(float(s.growth.radiusMm)*.001f,.03f);
    render::MeshBuilder b;
    b.color(rgb({.4f,.29f,.2f})).cylinder({0,-.3f,0},r,h*.62f+.3f,10,true,r*.6f);
    const float3 leaf=climate(s,{.2f,.42f,.17f});
    const float cr=std::max(h*.22f,.4f);
    b.color(rgb(leaf)).sphere({0,h*.6f,0},cr*1.15f,8,12);
    b.color(rgb(leaf*.85f)).sphere({cr*.35f,h*.78f,-cr*.2f},cr*.9f,8,12);
    b.color(rgb(leaf*1.1f)).sphere({-cr*.25f,h*.92f,cr*.15f},cr*.65f,7,10);
    return b.upload(dev);
}

// +Y of the local frame tilted by `tilt` from vertical toward the heading `yaw`, at `at`.
render::mat4 orient(float3 at,float yaw,float tilt) {
    using render::mat4;
    return mat4::translate(at)*mat4::rotateY(yaw)*mat4::rotateZ(-tilt);
}
float3 along(float yaw,float tilt,float len) {
    return {std::sin(tilt)*std::cos(yaw)*len,std::cos(tilt)*len,-std::sin(tilt)*std::sin(yaw)*len};
}

// A flat leaf or blade along local +Y, both faces, under the current transform.
void blade(render::MeshBuilder& b,float len,float width,float droop) {
    const float w=width*.5f;
    const float3 p0{0,0,0}, p1{-w,len*.45f,droop*.3f}, p2{0,len,droop}, p3{w,len*.45f,droop*.3f};
    b.quad(p0,p3,p2,p1);
    b.quad(p0,p1,p2,p3);
}

// One plant of a layer at its plan's real size (metres), drawn at Tree.scale. Built only
// from the plan's numbers: habit, stem and leaf choose the parts, sizes and angles shape them.
// Wood, foliage and flowers apart (PlantLife.h): foliage takes the season's tint and the crown's
// flutter, flowers fade in with the bloom, wood keeps its bark colour.
struct PlantMeshes { render::Mesh wood, leaves, bloom; float crownY=1; };

PlantMeshes splitPlant(gfx::Device& dev,const render::MeshBuilder& b,uint32_t bark,uint32_t flower) {
    render::MeshBuilder part[3];
    std::vector<uint32_t> remap[3];
    float lo=1e9f, hi=-1e9f;
    const auto& v=b.vertices();
    const auto& ix=b.indices();
    for (auto& r:remap) r.assign(v.size(),UINT32_MAX);
    for (std::size_t t=0;t+2<ix.size();t+=3) {
        const uint32_t c=v[ix[t]].rgba;
        const int k=c==bark ? 0 : c==flower ? 2 : 1;
        uint32_t out[3];
        for (int j=0;j<3;++j) {
            const uint32_t i=ix[t+std::size_t(j)];
            if (remap[k][i]==UINT32_MAX) remap[k][i]=part[k].addVertex(v[i].pos,v[i].nrm,v[i].rgba);
            out[j]=remap[k][i];
            if (k==1) { lo=std::min(lo,v[i].pos.y); hi=std::max(hi,v[i].pos.y); }
        }
        part[k].addTriangle(out[0],out[1],out[2]);
    }
    PlantMeshes m;
    if (!part[0].indices().empty()) m.wood=part[0].upload(dev);
    if (!part[1].indices().empty()) m.leaves=part[1].upload(dev);
    if (!part[2].indices().empty()) m.bloom=part[2].upload(dev);
    m.crownY=hi>lo ? (lo+hi)*.5f : 1.f;
    return m;
}

PlantMeshes plantMesh(gfx::Device& dev,const Plant& p) {
    using render::mat4;
    render::MeshBuilder b;
    const float H=std::max(float(p.heightMm)*.001f,.01f), crown=std::max(float(p.crownMm)*.001f,.01f);
    const float stem=std::max(float(p.stemMm)*.001f,.002f), leaf=std::max(float(p.leafMm)*.001f,.002f);
    const float leafW=std::max(float(p.leafWidthMm)*.001f,.001f), angle=float(p.branchAngleMrad)*.001f;
    const float leafAngle=float(p.leafAngleMrad)*.001f;
    const float3 green=display(p.leafColor), bark=display(p.stemColor), flower=display(p.accent);
    const auto tone=[&](float3 c,int i) { return c*(.82f+.36f*unit(hash(std::uint64_t(i),0x6c656166ULL))); };
    const float golden=2.39996f;
    if (p.habit=="branched") {
        const bool needle=p.leaf=="needle";
        const int stems=int(std::clamp<I>(p.stems,1,8));
        for (int s=0;s<stems;++s) {
            const float sy=float(s)*golden, st=stems>1 ? .35f : 0.f;
            const float trunkH=needle ? H*.95f : stems>1 ? H*.55f : H*.4f;
            const float r=stems>1 ? stem*.5f : stem*.5f;
            b.transform(orient({0,-.05f,0},sy,st)).color(rgb(bark)).cylinder({0,0,0},r,trunkH+.05f,8,true,r*(needle ? .15f : .55f));
            const float3 top=float3{0,-.05f,0}+along(sy,st,trunkH);
            if (needle) {
                // Tiers of drooping needle whorls, widest at the bottom: a narrow cone.
                const int tiers=6;
                for (int t=0;t<tiers;++t) {
                    const float f=float(t)/float(tiers), y=H*(.18f+.8f*f), rr=crown*.5f*(1-f*.85f);
                    b.transform(mat4::translate({0,y,0})).color(rgb(tone(green,t))).cone({0,-H*.06f,0},rr,H*.2f,10);
                }
                continue;
            }
            // Branches fan out at the plan's angle from the vertical; leaf clusters at their tips.
            const int branches=stems>1 ? 3 : 6;
            for (int k=0;k<branches;++k) {
                const float yaw=sy+float(k)*golden, len=stems>1 ? H*.42f : crown*.42f;
                const float3 base=top+float3{0,-trunkH*.18f*float(k%3)/2.f,0};
                b.transform(orient(base,yaw,angle)).color(rgb(bark)).cylinder({0,0,0},r*.45f,len,6,true,r*.2f);
                const float3 tip=base+along(yaw,angle,len);
                const float blob=stems>1 ? crown*.22f : crown*.3f;
                b.transform(mat4::translate(tip)*mat4::scale({1,stems>1 ? .8f : .72f,1})).color(rgb(tone(green,k+s*7)))
                    .sphere({0,blob*.3f,0},blob,7,10);
            }
            const float cap=stems>1 ? crown*.25f : crown*.36f;
            b.transform(mat4::translate(top)*mat4::scale({1,.75f,1})).color(rgb(tone(green,s+40))).sphere({0,cap*.9f,0},cap,7,12);
        }
    } else if (p.habit=="columnar" && p.leaf=="frond") {
        // A slender, slightly leaning trunk with a crown of large drooping divided leaves.
        b.transform(orient({0,-.05f,0},0,.06f)).color(rgb(bark)).cylinder({0,0,0},stem*.5f,H,8,true,stem*.38f);
        const float3 top=float3{0,-.05f,0}+along(0,.06f,H);
        const int n=int(std::clamp<I>(p.leaves,4,16));
        for (int k=0;k<n;++k) {
            const float yaw=float(k)*golden;
            b.transform(orient(top,yaw,leafAngle+.25f*unit(hash(std::uint64_t(k),3)))).color(rgb(tone(green,k)));
            blade(b,leaf,leafW,leaf*.35f);
        }
    } else if (p.habit=="columnar") {
        // Succulent column (or barrel) with ribs; tall columns grow a few upturned arms.
        const float r=stem*.5f, body=p.layer=="canopy" ? H : std::max(H-r,r);
        b.transform(mat4::translate({0,-.05f,0})).color(rgb(green)).cylinder({0,0,0},r,body,12,false);
        b.transform(mat4::translate({0,body-.05f,0})).color(rgb(green)).sphere({0,0,0},r,6,12);
        if (p.ribs) for (int k=0;k<10;++k) {
            const float a=float(k)*6.2831853f/10;
            b.transform(mat4::translate({std::cos(a)*r*.96f,-.05f,std::sin(a)*r*.96f})).color(rgb(green*.72f))
                .cylinder({0,0,0},r*.07f,body,4,false);
        }
        if (p.layer=="canopy") for (int k=0;k<3;++k) {
            const float yaw=float(k)*golden+.4f, y=H*(.38f+.12f*float(k)), out=crown*.32f;
            const float3 base{0,y,0};
            b.transform(orient(base,yaw,1.5708f)).color(rgb(green)).cylinder({0,0,0},r*.62f,out,10,false);
            const float3 elbow=base+along(yaw,1.5708f,out);
            const float up=H*(.28f-.05f*float(k));
            b.transform(mat4::translate(elbow)).color(rgb(green)).cylinder({0,-r*.5f,0},r*.62f,up+r*.5f,10,false)
                .sphere({0,up,0},r*.62f,5,10);
        }
        b.transform(mat4::translate({0,body+r*.8f,0})).color(rgb(flower)).sphere({0,0,0},r*.3f,4,8);
    } else if (p.habit=="rosette") {
        // Leaves from one base: thick tapering cones for a succulent, flat blades for a herb.
        const int n=int(std::clamp<I>(p.leaves,5,24));
        const bool fleshy=p.leaf=="fleshy";
        for (int k=0;k<n;++k) {
            const float yaw=float(k)*golden, f=float(k)/float(n);
            const float tilt=fleshy ? leafAngle*(.55f+.6f*f) : leafAngle, len=leaf*(1.f-.35f*(1-f));
            b.transform(orient({0,0,0},yaw,tilt)).color(rgb(tone(green,k)));
            if (fleshy) b.cone({0,0,0},leafW*.5f,len,6);
            else blade(b,len,leafW,len*.1f);
        }
        b.transform({}).color(rgb(flower)).sphere({0,fleshy ? leaf*.2f : leaf*.35f,0},leafW*(fleshy ? .5f : .45f),5,8);
    } else if (p.habit=="tuft") {
        // A clump of narrow blades leaning out at the plan's angle.
        const int n=int(std::clamp<I>(p.leaves,6,32));
        for (int k=0;k<n;++k) {
            const float yaw=float(k)*golden, f=unit(hash(std::uint64_t(k),11));
            b.transform(orient({std::cos(yaw)*crown*.12f*f,0,std::sin(yaw)*crown*.12f*f},yaw,leafAngle*(.4f+.8f*f)))
                .color(rgb(tone(green,k)));
            blade(b,leaf*(.6f+.4f*unit(hash(std::uint64_t(k),12))),std::max(leafW,.004f)*1.6f,leaf*.15f);
        }
    } else if (p.habit=="cushion") {
        // A low dome of tiny shoots.
        b.transform(mat4::scale({1,std::max(H*2.f/crown,.15f),1})).color(rgb(green)).sphere({0,0,0},crown*.5f,6,14);
        for (int k=0;k<7;++k) {
            const float a=float(k)*golden, d=crown*.28f;
            b.transform(mat4::translate({std::cos(a)*d,0,std::sin(a)*d})*mat4::scale({1,std::max(H*2.4f/crown,.2f),1}))
                .color(rgb(tone(green,k))).sphere({0,0,0},crown*.22f,5,10);
        }
    } else {
        // Frond: flexible stalks from a holdfast, blades along them, gas floats under the blades.
        const int stalks=int(std::clamp<I>(p.stems,1,6));
        for (int s=0;s<stalks;++s) {
            const float yaw=float(s)*golden;
            float3 at{0,0,0};
            const int segs=6;
            for (int k=0;k<segs;++k) {
                const float tilt=.18f*std::sin(float(k)*1.3f+float(s)), len=H/float(segs);
                b.transform(orient(at,yaw,tilt)).color(rgb(bark)).cylinder({0,0,0},stem*.5f,len,5,false);
                const float3 next=at+along(yaw,tilt,len);
                b.transform(orient(next,yaw+float(k)*1.7f,leafAngle)).color(rgb(tone(green,k+s*9)));
                blade(b,leaf*.6f,leafW,leaf*.2f);
                if (p.floats) b.transform(mat4::translate(next)).color(rgb(green*1.2f)).sphere({0,0,0},std::max(stem*1.6f,.02f),4,6);
                at=next;
            }
        }
    }
    return splitPlant(dev,b,rgb(bark),rgb(flower));
}

void release(gfx::Device& dev,render::Mesh& m) {
    if (m.vb.valid()) dev.destroyBuffer(m.vb);
    if (m.ib.valid()) dev.destroyBuffer(m.ib);
    m={};
}

int envInt(const char* name,int def) {
    const char* v=std::getenv(name);
    return v && *v ? std::atoi(v) : def;
}

struct App {
    render::Renderer3D renderer;
    render::Prisma prisma;
    bool prismaOk=false;
    gfx::Device* dev=nullptr;
    ei::InputFlow input;
    std::unique_ptr<platform::InputFlowAdapter> adapter;
    pj::Value request;
    I gravity=0;              // 0: the preset's own gravity
    int planet=-1;            // P: index in the exoplanet catalogue
    int seed=0;
    bool waiting=false;
    std::optional<std::string> reply;
    std::unique_ptr<Herd> herd;
    SmallLife small;   // its map points into the herd's atlas: released before the herd goes
    SmallLife::Budget smallBudget;
    // The herd heard (SceneSound.h): the planet's voice bank, alarms, chases, births, steps and wings.
    // GENESIS_SCENE_SOUND=0: silent.
    audio::AudioEngine sound;
    std::vector<genesis::voice::Kit> kits;
    std::unique_ptr<SceneSound> ears;
    std::map<std::uint64_t,audio::VoiceId> held;
    render::Mesh terrain, sea, tree;
    std::vector<PlantMeshes> plants;    // one set per layer of the planet's plant plans
    // Wind, growth and seasons of those plans (PlantLife.h), in the scene's biome.
    std::vector<genesis::plantplan::Plan> lifePlans;
    genesis::plantlife::Air air;
    genesis::plantlife::Calendar calendar;
    std::vector<genesis::plantlife::Calendar> calendars;   // per atlas biome (biome map)
    double clock=0;                       // seconds of scene time: wind and growth
    CreatureMeshes deer, hunter;
    CritterMeshes flyer, swimmer, crawler;   // the planet's other plans (Critters.h)
    int focus=0;                              // kFocus: what the camera follows
    // Baked bodies (Creatures.h): breeds of this world, their GLBs once loaded, node matrices per draw.
    std::unique_ptr<Bakery> bakery;
    std::vector<Breed> breeds;
    std::map<std::string,std::unique_ptr<BakedBody>> bodies;
    std::vector<std::vector<render::mat4>> scratch;
    std::size_t scratchUsed=0;
    std::unique_ptr<render::Model> glb;
    float glbScale=1, glbYaw=0;   // the external model carries its own legs; it is drawn static
    render::Camera cam;
    float3 follow{0,0,0};
    double acc=0, idle=0, drag=0;
    bool dragging=false;
    float lastX=0, lastY=0;
    I nextReport=150;
    std::string recordDir;    // GENESIS_SCENE_RECORD: every frame to a PPM
    // Day, night and seasons of the scene's biome (Biome.h): the herd's atlas, or one of the scene's
    // own when the herd has no biomes (GENESIS_SCENE_BIOMES=0, an old reply).
    std::optional<genesis::biome::Atlas> ownAtlas;
    const genesis::biome::Atlas* atlas=nullptr;
    int home=-1, terrainMonth=-1;
    bool wasMigrating=false, flockWasMigrating=false;
    double dayClock=380, yearClock=250;   // permille of the day and of the year
    render::Lighting base;                 // the star's light before the time of day
    genesis::sky::Air airSky;              // the planet's air (src/Sky.h)
    bp::Environment skyEnv;
    float skyLatitude=45;
    double lastSky=-1;
    int recordFrames=0, recorded=0, recordPending=0;

    void forget(const char* key) {
        auto& o=request.obj;
        o.erase(std::remove_if(o.begin(),o.end(),[&](const pj::Member& m) { return m.first==key; }),o.end());
    }

    void ask() {
        pj::Value r=request;
        if (gravity>0) r.set("gravityMilliG",pj::Value::number(gravity));
        const std::string args=pj::dump(r);
        std::printf("genesis.world %s\n",args.c_str());
        waiting=true;
        plugins::call("genesis","world",args,[this](const plugins::Result& res) {
            waiting=false;
            if (!res.ok) { std::fprintf(stderr,"genesis.world failed: %s\n",res.error.c_str()); return; }
            reply=res.data;
        });
        plugins::pump();
    }

    void build(const std::string& data) {
        Spec spec;
        try { spec=readWorld(data); }
        catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return; }
        release(*dev,terrain); release(*dev,sea); release(*dev,tree); releasePlants(); releaseMeshes(*dev,deer); releaseMeshes(*dev,hunter);
        releaseCritter(*dev,flyer); releaseCritter(*dev,swimmer); releaseCritter(*dev,crawler); releaseBodies();
        // Biomes on the map (Landscape.h): GENESIS_SCENE_BIOMES=0 keeps one climate everywhere.
        Place where;
        where.biomes=envInt("GENESIS_SCENE_BIOMES",1)!=0;
        if (const char* lat=std::getenv("GENESIS_SCENE_LATITUDE"); lat && *lat) { where.hasLatitude=true; where.latitudeTenths=std::atoi(lat); }
        where.biome=envInt("GENESIS_SCENE_BIOME",-1);
        small.release(*dev);
        herd=std::make_unique<Herd>(spec,"genesis-scene-"+std::to_string(seed),where);
        place(spec);
        herd->setClock(I(yearClock),I(dayClock));
        loadVoices(spec);
        bake(spec);
        gravity=spec.gravityMilliG;
        terrainMonth=genesis::landscape::month(I(yearClock));
        settle(spec);
        terrain=terrainMesh(*dev,*herd,terrainMonth,bedLight());
        sea=seaMesh(*dev,herd->seaLevel());
        if (!spec.planned && spec.trees) tree=treeMesh(*dev,spec);
        if (!herd->flora().empty()) {
            for (const auto& f:herd->flora()) {
                plants.push_back(plantMesh(*dev,f.plant));
                const auto& p=f.plant;
                std::printf("plant biome=%s layer=%s habit=%s leaf=%s height=%.2fm cover=%lld\n",
                    genesis::biome::name(herd->atlas()->biomes[std::size_t(f.biome)].kind),p.layer.c_str(),p.habit.c_str(),
                    p.leaf.c_str(),double(p.heightMm)*.001,(long long)p.coverPermille);
            }
        } else for (const auto& p:spec.plants) plants.push_back(plantMesh(*dev,p));
        if (herd->flora().empty()) for (const auto& p:spec.plants)
            std::printf("plant layer=%s habit=%s stem=%s leaf=%s height=%.2fm crown=%.2fm cover=%lld\n",p.layer.c_str(),
                p.habit.c_str(),p.stem.c_str(),p.leaf.c_str(),double(p.heightMm)*.001,double(p.crownMm)*.001,
                (long long)p.coverPermille);
        deer=buildPrimitiveDeer(*dev,spec.anatomy);
        if (spec.predator) hunter=buildPrimitiveDeer(*dev,spec.predatorAnatomy);
        flyer=buildCritter(*dev,spec.plan(bp::Niche::flyer));
        swimmer=buildCritter(*dev,spec.plan(bp::Niche::swimmer));
        crawler=buildCritter(*dev,spec.plan(bp::Niche::crawler));
        for (auto n:bp::niches) {
            const auto& b=herd->behavior(n);
            std::printf("behavior %-8s %-6s count=%lld cruise=%.2fm/s sprint=%.2fm/s sense=%.1fm activity=%lld\n",bp::name(n),
                behavior::name(b.tactic),(long long)(n==bp::Niche::grazer ? herdCapacity(spec) : n==bp::Niche::predator ? hunters() : herd->count(n)),
                double(b.cruiseMmS)*.001,double(b.sprintMmS)*.001,double(b.senseMm)*.001,(long long)b.activityPermille);
        }
        // Walk cycles under this planet's gravity; the herd advances Pose.phase by the solved stride.
        const double g=double(spec.gravityMilliG)/1000.;
        solveGait(deer,g);
        herd->setStride(float(deer.gait.stride),float(deer.gait.speed));
        if (spec.predator) { solveGait(hunter,g); herd->setHunterStride(float(hunter.gait.stride)); }
        std::printf("gait pattern=%s stride=%.2fm cycle=%.2fs speed=%.2fm/s reachLimited=%d\n",deer.gait.pattern.c_str(),
            deer.gait.stride,deer.gait.cycle,deer.gait.speed,int(deer.gait.reachLimited));
        if (glb) {
            // Match the primitive deer's height; a model that is long along Z is turned to face +X.
            const float lx=glb->boundsMax.x-glb->boundsMin.x, lz=glb->boundsMax.z-glb->boundsMin.z;
            glbScale=deer.height/std::max(glb->boundsMax.y-glb->boundsMin.y,1e-3f);
            glbYaw=lz>lx ? 1.5707963f : 0.f;
        }
        I trees=0;
        herd->world().each<Tree>([&](Entity,Tree&) { ++trees; });
        std::printf("world preset=%s status=%s grazers=%lld herd=%lld trees=%lld gravity=%lld temp=%lldC light=%lld "
            "walk=%.2f m/s seed=%d\n",spec.preset.c_str(),spec.status.c_str(),(long long)spec.grazers,
            (long long)herdCapacity(spec),(long long)trees,(long long)spec.gravityMilliG,(long long)spec.temperatureC,
            (long long)spec.lightPermille,herd->walkSpeed(),seed);
        if (pj::Value doc; pj::parse(data,doc) && doc.find("exoplanet")) {
            const auto& x=doc["exoplanet"];
            std::string where;
            for (const auto& h:x["habitats"].arr) where+=(where.empty() ? "" : ",")+h.str();
            std::printf("planet %s: %s, %s, conditions allow %s, %.0f C, %.0f Pa, star %.0f K, habitats %s, %s\n",x["name"].str().c_str(),
                x["surface"].str().c_str(),x["climate"].str().c_str(),x["stage"].str().c_str(),x["surfaceC"].num(),
                x["pressurePa"].num(),x["starTemperatureK"].num(),where.empty() ? "none" : where.c_str(),
                doc["simulated"].boolean() ? "simulated" : "from plans");
        }
        adopt();
        const int warm=envInt("GENESIS_SCENE_WARMUP",900);
        for (int i=0;i<warm;++i) herd->tick();
        nextReport=(herd->stats().ticks/150+1)*150;
        report();
        light(spec);
        base=renderer.lighting;
        sky(0);
        // Start the camera on the herd (or GENESIS_SCENE_FOCUS), framed for that body size.
        if (!members(focus)) focus=0;
        aim(focus);
        follow=centroid();
        cam.target=follow;
    }

    // The swarms of the biomes on the map, reefs and the water's light on the bed (SmallLife.h).
    // GENESIS_SCENE_SMALL=0: none.
    void settle(const Spec& spec) {
        namespace drop=genesis::backdrop;
        small.release(*dev);
        if (!herd->map() || !spec.grazerLiving || !envInt("GENESIS_SCENE_SMALL",1)) return;
        const I half=I(Herd::kArena*1000.f);
        const auto mm=[this](I x,I z) { return I(std::lround(herd->heightAt(float(x)*.001f,float(z)*.001f)*1000.f)); };
        small.halfM=Herd::kArena+10.f;
        small.setup(*dev,drop::Backdrop(*herd->atlas(),*herd->map(),drop::basin(herd->map()->layout().seaHeightMm,half,3000,mm)),
                    [this](float x,float z) { return surface(x,z); });
        smallBudget.dwellers=0;   // no deep zones in a pond: the bodies of their swimmers are genesis_wild's
        // What a day brings to the home biome, for the log.
        const auto f=genesis::micro::field(*herd->atlas(),herd->atlas()->biomes[std::size_t(herd->homeBiome())]);
        for (const auto& w:f.swarms)
            std::printf("swarm %-12s %s, %lld per 100 m2, months %d+%d\n",genesis::micro::name(w.kind),genesis::micro::name(w.hours),
                (long long)w.perHundredM2,w.fromMonth,w.months);
    }
    std::function<float3(float,float,float)> bedLight() {
        if (!small.ready()) return {};
        return [this](float x,float z,float y) { return small.bed(x,z,y); };
    }

    // Ask the bakery for every breed of this world; with GENESIS_SCENE_BAKE_WAIT, block until done.
    void bake(const Spec& spec) {
        if (!bakery) return;
        bakery->clear();
        breeds=genesis::scene::breeds(spec,"genesis-scene-"+std::to_string(seed));
        for (const auto& b:breeds) bakery->want(b);
        if (envInt("GENESIS_SCENE_BAKE_WAIT",0)) {
            const auto t0=std::chrono::steady_clock::now();
            while (bakery->busy()) std::this_thread::sleep_for(std::chrono::milliseconds(200));
            std::printf("bakes settled in %.1f s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count());
        }
    }

    const Breed* breed(bp::Niche n,int line=0) const {
        for (const auto& b:breeds) if (b.niche==n && b.line==line) return &b;
        return nullptr;
    }
    const BakedBody* body(bp::Niche n,int line=0) const {
        const auto* b=breed(n,line);
        if (!b) return nullptr;
        const auto it=bodies.find(b->key);
        return it==bodies.end() ? nullptr : it->second.get();
    }
    // A grazer line whose bake failed borrows the other line's body (its genes then vary that body),
    // so the herd stays one kind of creature instead of mixing meshes and primitives.
    int grazerLine(int line) const {
        if (body(bp::Niche::grazer,line)) return line;
        for (const auto& b:breeds) if (b.niche==bp::Niche::grazer && body(bp::Niche::grazer,b.line)) return b.line;
        return line;
    }

    // Load breeds whose bake finished; the gait of a baked walker replaces the primitive's stride and speed.
    void adopt() {
        if (!bakery || !herd) return;
        for (const auto& b:breeds) {
            if (bodies.count(b.key) || bakery->state(b.key)!=Bakery::State::ready) continue;
            auto loaded=loadBody(*dev,bakery->glb(b.key));
            if (!loaded) { bodies[b.key]=nullptr; continue; }
            std::printf("creature %s line %d: %d faces, gait %s stride %.2fm speed %.2fm/s\n",bp::name(b.niche),b.line,
                loaded->faces,loaded->walk>=0 ? loaded->pattern.c_str() : "none",loaded->stride,loaded->speed);
            if (b.niche==bp::Niche::grazer && (b.line==0 || !body(bp::Niche::grazer,0)) && loaded->walk>=0) herd->setStride(loaded->stride,loaded->speed);
            if (b.niche==bp::Niche::predator && loaded->walk>=0) herd->setHunterStride(loaded->stride);
            bodies[b.key]=std::move(loaded);
        }
        for (auto it=bodies.begin();it!=bodies.end();) it=it->second ? std::next(it) : bodies.erase(it);
    }

    // Each baked grazer walks with its line's stride, scaled by its own legs and size, so its feet keep
    // their footfalls: Herd advances the phase by distance / (Pose.stride * Creature.scale * growth).
    void strides() {
        herd->world().each<Creature,Pose>([&](Entity,Creature& c,Pose& p) {
            const int f=grazerLine(int(c.founder));
            const auto* b=body(bp::Niche::grazer,f);
            const auto* line=breed(bp::Niche::grazer,f);
            if (!b || !line || b->walk<0) return;
            const auto l=look(c.genes,line->genes,herd->spec().plan(bp::Niche::grazer).color);
            p.stride=b->stride*l.legs*l.scale*jitter(c)/std::max(c.scale,1e-3f);
        });
        if (const auto* b=body(bp::Niche::crawler); b && b->walk>=0)
            herd->world().each<Critter,Pose>([&](Entity,Critter& c,Pose& p) { if (c.niche==bp::Niche::crawler) p.stride=b->stride; });
    }
    // The individual's size jitter of Herd::sync (Creature.scale over its gene scale).
    static float jitter(const Creature& c) { return c.scale/std::max(sizeScale(c.genes),1e-3f); }

    std::vector<render::mat4>& nodes() {
        if (scratchUsed==scratch.size()) scratch.emplace_back();
        return scratch[scratchUsed++];
    }

    void releaseBodies() {
        for (auto& [k,b]:bodies) releaseBody(*dev,b);
        bodies.clear();
    }

    void releasePlants() {
        for (auto& m:plants) { release(*dev,m.wood); release(*dev,m.leaves); release(*dev,m.bloom); }
        plants.clear();
    }

    void report() {
        const auto& s=herd->stats();
        const auto g=herd->meanGenes();
        I asleep=0, away=0, lying=0, roosting=0;
        herd->world().each<Creature>([&](Entity,Creature& c) { asleep+=c.resting; away+=c.away; });
        herd->world().each<Hunter>([&](Entity,Hunter& k) { lying+=k.resting; });
        herd->world().each<Critter>([&](Entity,Critter& c) { roosting+=c.niche==bp::Niche::flyer && c.mode==Mode::perched; });
        std::printf("t=%.0fs windows=%lld alive=%lld spawned=%lld removed=%lld genes size=%d limbs=%d armor=%d hue=%d "
            "asleep=%lld away=%lld hunters-lying=%lld flyers-down=%lld day=%.0f year=%.0f\n",
            double(s.ticks)*Herd::kDt,(long long)s.windows,(long long)s.alive,(long long)s.spawned,(long long)s.removed,
            g[eco::size],g[eco::limbs],g[eco::armor],g[eco::hue],(long long)asleep,(long long)away,(long long)lying,(long long)roosting,
            dayClock,yearClock);
        if (anim.count) std::printf("clips: %s\n",anim.summary().c_str());
        std::fflush(stdout);
    }

    void light(const Spec& s) {
        auto& l=renderer.lighting;
        l=render::Lighting{};
        l.sunDir={.5f,.9f,.3f};
        float light=float(s.lightPermille);
        // The star's colour and the planet's air (src/Sky.h, Atmosphere.h), not the preset's name.
        airSky=genesis::sky::air(s.environment,s.cloudDeckPa);
        skyEnv=s.environment;
        const float red=std::clamp(float(s.redPermille-500)/500.f,-1.f,1.f);
        if (red>0) l.sunDir=mix(l.sunDir,{.7f,.45f,.2f},red);
        if (s.locked) {
            // Tidally locked: the herd lives in the day-side ring the planet allows
            // (BodyPlan.h lockedSite), and the sun stands still at that ring's height.
            const auto site=genesis::bodyplan::lockedSite(s.lightPermille,s.temperatureC,s.oceanPermille,s.rainMm);
            const float up=std::clamp(float(site-280)/3720.f,.05f,1.f), across=std::sqrt(1.f-up*up);
            l.sunDir={across*.95f,up,across*.31f};
            light=float(s.lightPermille*site/1000);
        }
        atmosphere::light(l,airSky,l.sunDir,skyOn());   // a low sun shines through more air: warmer, dimmer
        l.sunIntensity=1.05f*std::clamp(light/1000.f,.55f,1.35f);
        l.fogDensity*=1.67f*float(envInt("GENESIS_SCENE_FOG",1000))/1000.f;   // permille of the planet's haze
        skyLatitude=45;
        setSky();
    }
    // PRISMA's physical sky of the planet (GENESIS_SCENE_SKY=0/1). The arena is small and seen from
    // above, so most of the background lies below the horizon: on by default only where the engine
    // draws the ground there (groundAlbedo, AIVERSE PR 591), else the fog-coloured background.
    static bool skyOn() {
#if defined(GENESIS_SKY_PLANET)
        return envInt("GENESIS_SCENE_SKY",1)!=0;
#else
        return envInt("GENESIS_SCENE_SKY",0)!=0;
#endif
    }
    void setSky() {
        if (!prismaOk) return;
        auto ps=atmosphere::settings(airSky,skyEnv,skyLatitude);
        ps.enabled=ps.enabled && skyOn();   // off under an overcast glow (Atmosphere.h)
        prisma.setPhysicalSky(ps);
    }

    // The scene's biome: the planet's atlas, then the biome the herd stands in.
    void place(const Spec& s) {
        namespace gb=genesis::biome;
        lifePlans=genesis::plantplan::flora(s.environment);
        air=genesis::plantlife::air(s.environment);
        home=-1;
        if (herd->atlas()) { atlas=herd->atlas(); home=herd->homeBiome(); }
        else {
            gb::Planet p;
            p.env=s.environment;
            ownAtlas=gb::atlas(p);
            atlas=&*ownAtlas;
            if (const char* lat=std::getenv("GENESIS_SCENE_LATITUDE"); lat && *lat) home=gb::biomeAt(*atlas,std::atoi(lat),200);
            for (const auto& b:atlas->biomes)
                if (home<0 && !gb::marine(b.kind) && b.animals[std::size_t(bp::Niche::grazer)].present) home=b.id;
            if (home<0) home=gb::biomeAt(*atlas,0,200);
        }
        if (home<0) return;
        const auto& b=atlas->biomes[std::size_t(home)];
        skyLatitude=float(b.latMeanTenths)*.1f;   // stars and moon turn about this pole
        setSky();
        calendar=genesis::plantlife::calendar(b);
        // Every biome's own calendar for the plants of the biome map.
        calendars.clear();
        for (const auto& c:atlas->biomes) calendars.push_back(genesis::plantlife::calendar(c));
        dayClock=envInt("GENESIS_SCENE_TIME",380);
        yearClock=envInt("GENESIS_SCENE_SEASON",b.hemisphere<0 ? 750 : 250);
        std::printf("biome %s zone=%s lat=%.1f T=%.1fC (%.1f..%.1f) rain=%lldmm npp=%lldg/m2 day=%lldh year=%lld days\n",
            gb::name(b.kind),b.zone,double(b.latMeanTenths)*.1,double(b.meanMilliC)*.001,double(b.coldMilliC)*.001,
            double(b.warmMilliC)*.001,(long long)b.rainYearMm,(long long)b.nppGm2,(long long)atlas->planet.dayHours,
            (long long)atlas->climate.yearDays);
        for (const auto& a:b.animals)
            if (a.present) std::printf("biome animal %-8s density=%.3f/km2 activity=%s\n",bp::name(a.niche),
                double(a.densityMilli)*.001,a.activity);
        if (const auto* map=herd->map()) {
            // The map's mosaic: share of the drawn land in each biome.
            std::map<int,int> share;
            int all=0;
            for (float z=-Herd::kArena;z<=Herd::kArena;z+=4.f) for (float x=-Herd::kArena;x<=Herd::kArena;x+=4.f) { ++share[herd->biomeAt(x,z)]; ++all; }
            for (const auto& [b,n]:share) if (b>=0) std::printf("map biome %-18s %3d%% of the map\n",gb::name(atlas->biomes[std::size_t(b)].kind),n*100/all);
            std::printf("map layout lat=%.1f at z=0, %.2f deg per 100 m north (-Z), relief x%lld from %lld m\n",
                double(map->layout().originLatTenths)*.1,double(map->layout().tenthsPerKm)*.01,
                (long long)map->layout().planetMetresPerMetre,(long long)map->layout().baseElevationM);
            if (const auto* r=herd->route()) std::printf("migration grazers %s -> %s months %d..%d %lld km %s\n",gb::name(atlas->biomes[std::size_t(r->from)].kind),
                gb::name(atlas->biomes[std::size_t(r->to)].kind),r->leave,r->back,(long long)r->distanceKm,herd->routeOffMap() ? "(off the map)" : "(on the map)");
            if (const auto* r=herd->flockRoute()) std::printf("migration flyers %s -> %s months %d..%d %lld km\n",gb::name(atlas->biomes[std::size_t(r->from)].kind),
                gb::name(atlas->biomes[std::size_t(r->to)].kind),r->leave,r->back,(long long)r->distanceKm);
        }
    }

    // The sun over the biome now: direction, colour and strength; night falls to a dim blue.
    void sky(double dt) {
        namespace gb=genesis::biome;
        if (!atlas || home<0 || atlas->climate.locked) return;
        const double day=std::max(envInt("GENESIS_SCENE_DAY_SECONDS",180),1);
        const double year=std::max(envInt("GENESIS_SCENE_YEAR_SECONDS",1440),1);
        dayClock=std::fmod(dayClock+dt*1000./day,1000.);
        yearClock=std::fmod(yearClock+dt*1000./year,1000.);
        if (herd) {
            herd->setClock(I(yearClock),I(dayClock));
            if (herd->migrating()!=wasMigrating) {
                wasMigrating=herd->migrating();
                std::printf("herd %s\n",wasMigrating ? "leaves for its lean-season range" : "returns home");
            }
            if (herd->flockMigrating()!=flockWasMigrating) {
                flockWasMigrating=herd->flockMigrating();
                std::printf("flock %s\n",flockWasMigrating ? "migrates" : "returns");
            }
            // A new month: the ground's season (snow, dry cover) is redrawn.
            const int month=genesis::landscape::month(I(yearClock));
            if (herd->map() && month!=terrainMonth) {
                terrainMonth=month;
                release(*dev,terrain);
                terrain=terrainMesh(*dev,*herd,month,bedLight());
            }
        }
        const int here=herd && herd->atlas() ? herd->hereBiome() : home;
        const auto m=gb::moment(*atlas,here,I(yearClock),I(dayClock));
        auto& l=renderer.lighting;
        l=base;
        const float el=float(m.sunElevationTenths)*.1f*3.14159265f/180.f, az=float(m.sunAzimuthTenths)*.1f*3.14159265f/180.f;
        const float up=std::sin(el);
        // Scene north is -Z, east +X. Below the horizon the light comes from the moon-lit sky above.
        const float3 dir{std::sin(az)*std::cos(el),std::max(up,.12f),-std::cos(az)*std::cos(el)};
        l.sunDir=dir;
        const float dayLight=std::clamp((up+.1f)/.35f,0.f,1.f);          // civil twilight to full day
        // The planet's air at this sun height (Atmosphere.h): a low sun crosses more air, so it
        // reddens and the sky and fog take the colours PRISMA's sky shows.
        render::Lighting lit=base;
        atmosphere::light(lit,airSky,dir,skyOn());
        l.sunColor=lit.sunColor;
        const float3 night{.10f,.13f,.24f};   // moonlit: dark but readable in a game
        l.skyColor=mix(night,lit.skyColor,dayLight);
        l.groundColor=mix(night*.5f,lit.groundColor,dayLight);
        l.fogColor=mix(night,lit.fogColor,dayLight);
        l.sunIntensity=base.sunIntensity*std::max(dayLight*std::clamp(up*1.6f+.25f,.25f,1.f),.16f);
        if (dayClock<lastSky) std::printf("day ends: season month=%d temperature=%.1fC daylight=%lld permille growth=%lld permille\n",
            m.month,double(m.temperatureMilliC)*.001,(long long)m.daylightPermille,(long long)m.growthPermille);
        lastSky=dayClock;
    }

    // Centre of the larger grazing group (the two patches lie ~45 m apart, their mean is empty land).
    // Centre of the densest group: the individual with most neighbours within 12 m, averaged with them.
    std::vector<float3> positions(int f) {
        std::vector<float3> at;
        if (f==0) herd->world().each<Creature,Motion>([&](Entity,Creature&,Motion& m) { at.push_back({m.x,m.y,m.z}); });
        else if (f==1) herd->world().each<Hunter,Motion>([&](Entity,Hunter&,Motion& m) { at.push_back({m.x,m.y,m.z}); });
        else {
            const bp::Niche n=f==2 ? bp::Niche::flyer : f==3 ? bp::Niche::swimmer : bp::Niche::crawler;
            // Flyers: the ones in the air (perched ones would pull the camera into the meadow).
            herd->world().each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
                if (c.niche==n && (n!=bp::Niche::flyer || c.mode==Mode::cruise)) at.push_back({m.x,m.y,m.z});
            });
        }
        return at;
    }
    I hunters() { I n=0; herd->world().each<Hunter>([&](Entity,Hunter&) { ++n; }); return n; }
    std::size_t members(int f) { return herd ? positions(f).size() : 0; }

    // Camera distance for the body size of the followed niche (a beetle needs a close-up).
    void aim(int f) {
        const auto& s=herd->spec();
        const float L=f==0 ? float(s.anatomy.trunkMm)*.001f : f==1 ? float(s.predatorAnatomy.trunkMm)*.001f
            : float(s.plan(f==2 ? bp::Niche::flyer : f==3 ? bp::Niche::swimmer : bp::Niche::crawler).lengthMm)*.001f;
        cam.minDistance=std::clamp(L*3.f,.04f,4.f);
        cam.distance=f<2 ? float(envInt("GENESIS_SCENE_DISTANCE",26)) : f==2 ? 12.f : std::max(L*14.f,cam.minDistance);
        cam.zNear=std::clamp(cam.distance*.02f,.002f,.5f);
        cam.pitch=f==2 ? .3f : f==3 ? .9f : f==4 ? .6f : .5f;   // flyers: level with the flock, above the canopy
        if (f<2) if (const char* pitch=std::getenv("GENESIS_SCENE_PITCH"); pitch && *pitch) cam.pitch=float(std::atof(pitch));
        std::printf("focus=%s members=%zu distance=%.2fm\n",kFocus[f],members(f),cam.distance);
    }

    float3 centroid() {
        std::vector<float3> at=positions(focus);
        if (at.empty()) {
            const auto a=herd->patches()[0];
            return {a.first,herd->heightAt(a.first,a.second),a.second};
        }
        // Crawlers: always the same one (their groups are metres apart, a centroid sits between them).
        // ECS iteration order changes with births and deaths, so pick it by index.
        if (focus==4) {
            float3 one=at.front();
            herd->world().each<Critter,Motion>([&](Entity,Critter& c,Motion& m) {
                if (c.niche==bp::Niche::crawler && c.index==0) one={m.x,m.y,m.z};
            });
            return one;
        }
        const float r2=focus==2 ? 900.f : 144.f;
        std::size_t best=0, most=0;
        for (std::size_t i=0;i<at.size();++i) {
            std::size_t n=0;
            for (const auto& q:at) n+=(q.x-at[i].x)*(q.x-at[i].x)+(q.z-at[i].z)*(q.z-at[i].z)<r2;
            if (n>most) { most=n; best=i; }
        }
        float3 sum{0,0,0};
        for (const auto& q:at)
            if ((q.x-at[best].x)*(q.x-at[best].x)+(q.z-at[best].z)*(q.z-at[best].z)<r2) sum=sum+q;
        return sum*(1.f/float(most));
    }

    void controls() {
        auto press=[&](const char* name,platform::Key k) {
            input.defineAction({name,ei::ValueType::Boolean});
            return std::pair<std::string,platform::Key>{name,k};
        };
        input.defineAction({"Orbit",ei::ValueType::Axis2D});
        input.defineAction({"Look",ei::ValueType::Axis2D});
        input.defineAction({"Drag",ei::ValueType::Boolean});
        input.defineAction({"Zoom",ei::ValueType::Axis1D});
        ei::MappingContext c{"Scene"};
        using K=platform::Key;
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Right)});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Left)},{ei::Modifier::negate()});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Up)},{ei::Modifier::swapXY()});
        c.bind("Orbit",{ei::Device::Keyboard,int(K::Down)},{ei::Modifier::swapXY(),ei::Modifier::negate()});
        c.bind("Look",{ei::Device::MouseAxis,0});
        c.bind("Look",{ei::Device::MouseAxis,1},{ei::Modifier::swapXY()});
        c.bind("Drag",{ei::Device::MouseButton,0});
        c.bind("Zoom",{ei::Device::MouseWheel,1});
        c.bind("Zoom",{ei::Device::Keyboard,int(K::Equal)},{ei::Modifier::scale(.15f)});
        c.bind("Zoom",{ei::Device::Keyboard,int(K::Minus)},{ei::Modifier::scale(-.15f)});
        const K digits[6]={K::Num1,K::Num2,K::Num3,K::Num4,K::Num5,K::Num6};
        for (int i=0;i<6;++i) {
            const auto [name,key]=press(kPresets[i],digits[i]);
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        }
        for (const auto& [name,key]:{press("Planet",K::P),press("Seed",K::N),press("Lighter",K::G),press("Heavier",K::H),press("Focus",K::F)})
            c.bind(name,{ei::Device::Keyboard,int(key)},{},{ei::Trigger::pressed()});
        input.registerContext(std::move(c));
        input.activateContext("Scene",0);
        adapter=std::make_unique<platform::InputFlowAdapter>(input);
    }

    void event(const platform::Event& e) {
        // Without pointer lock the platform reports positions only; feed the drag as mouse-axis deltas.
        if (e.type==platform::EventType::MouseMove && e.deltaX==0 && e.deltaY==0) {
            if (dragging) {
                input.addDelta({ei::Device::MouseAxis,0},e.x-lastX);
                input.addDelta({ei::Device::MouseAxis,1},e.y-lastY);
            }
            lastX=e.x; lastY=e.y;
        }
        if (e.type==platform::EventType::MouseDown && e.button==0) { dragging=true; lastX=e.x; lastY=e.y; }
        if (e.type==platform::EventType::MouseUp && e.button==0) dragging=false;
        adapter->onEvent(e);
    }

    void update(float dt) {
        bool touched=false;
        for (const auto& e:input.update(dt)) {
            if (e.phase!=ei::Phase::Triggered) continue;
            for (int i=0;i<6;++i) if (e.action==kPresets[i] && !waiting) {
                // Keep the designer brief (creatures, style, seed), swap only the planet.
                request.set("preset",pj::Value::string(kPresets[i]));
                forget("planet");
                gravity=0;
                ask();
            }
            if (e.action=="Planet" && !waiting) {
                // The next real planet: its catalogue values through the exoplanet model.
                const auto& list=genesis::exoplanet::entries;
                planet=(planet+1)%int(list.size());
                forget("preset");
                forget("exoplanet");
                request.set("planet",pj::Value::string(list[std::size_t(planet)].id));
                gravity=0;
                ask();
            }
            if (e.action=="Seed" && herd) { ++seed; build(lastReply); }
            if (e.action=="Focus" && herd) {
                for (int k=1;k<=5;++k) if (members((focus+k)%5)) { focus=(focus+k)%5; break; }
                aim(focus);
                touched=true;
            }
            if ((e.action=="Lighter" || e.action=="Heavier") && herd && !waiting) {
                gravity=std::clamp<I>(gravity+(e.action=="Heavier" ? 200 : -200),200,5000);
                ask();
            }
        }
        if (const auto* o=input.state("Orbit"); o && o->active) {
            cam.yaw+=o->value.x*1.4f*dt; cam.pitch+=o->value.y*.9f*dt; touched=true;
        }
        if (const auto* d=input.state("Drag"); d && d->active)
            if (const auto* l=input.state("Look"); l && l->active) {
                cam.yaw-=l->value.x*.006f; cam.pitch+=l->value.y*.004f; touched=true;
            }
        if (const auto* z=input.state("Zoom"); z && z->active) { cam.distance*=std::pow(.9f,z->value.x); touched=true; }
        cam.pitch=std::clamp(cam.pitch,.08f,1.45f);
        cam.distance=std::clamp(cam.distance,cam.minDistance,cam.maxDistance);
        if (herd) {
            // Lift the camera when the orbit would dip below a hill.
            const float3 eye=cam.eye();
            if (eye.y<herd->heightAt(eye.x,eye.z)+std::min(2.f,cam.distance*.3f)) cam.pitch=std::min(cam.pitch+1.5f*dt,1.45f);
        }
        idle=touched ? 0 : idle+dt;
        if (idle>3) cam.yaw+=.06f*dt;
    }

    std::string lastReply;

    void record(gfx::Device& d) {
        if (recorded>=recordFrames) { platform::requestQuit(); return; }
        char name[32];
        std::snprintf(name,sizeof name,"/f%05d.ppm",recorded++);
        ++recordPending;
        d.captureNextFrame([this,path=recordDir+name](int w,int h,std::vector<uint8_t> px) {
            --recordPending;
            if (w<=0 || px.size()<std::size_t(w)*std::size_t(h)*4) return;
            // The capture is top-down RGBA; a binary PPM is top-down RGB.
            std::ofstream out(path,std::ios::binary);
            out<<"P6\n"<<w<<" "<<h<<"\n255\n";
            std::vector<char> row(std::size_t(w)*3);
            for (int y=0;y<h;++y) {
                const uint8_t* src=&px[std::size_t(y)*std::size_t(w)*4];
                for (int x=0;x<w;++x) for (int k=0;k<3;++k) row[std::size_t(x)*3+std::size_t(k)]=char(src[x*4+k]);
                out.write(row.data(),std::streamsize(row.size()));
            }
        });
    }

    void loadVoices(const Spec& spec) {
        for (const auto& [id,v]:held) sound.stop(v,.1f);
        held.clear();
        ears.reset();
        if (envInt("GENESIS_SCENE_SOUND",1)==0) return;
        if (!sound.running()) sound.init();
        kits=wildKits(spec);
        std::string error;
        try {
            if (!sound.loadBank(Json::parse(wildBank(spec)),[](const std::string&,std::string&) { return false; },&error)) {
                std::fprintf(stderr,"sound: %s\n",error.c_str());
                return;
            }
        } catch (const std::exception& e) { std::fprintf(stderr,"sound: %s\n",e.what()); return; }
        ears=std::make_unique<SceneSound>();
        std::printf("sound: %zu animal sounds of this planet%s\n",sound.soundCount(),sound.deviceOpen() ? "" : " (no audio device: silent)");
    }
    // Calls of this frame's alarms, chases and births; steps and wings in time with the gait.
    void hear() {
        if (!ears) return;
        const float3 eye=cam.eye();
        sound.setListener(eye.x,eye.z,cam.yaw,30);
        const auto out=ears->update(*herd,kits,eye.x,eye.z);
        auto play=[&](const Cue& c,float y) {
            audio::PlayParams p;
            p.pitch=c.pitch; p.positional=true;
            p.x=c.x; p.z=c.z; p.y=y;
            sound.play(c.sound,p);
        };
        for (const auto& c:out.calls) play(c,herd->heightAt(c.x,c.z)+1);
        for (const auto& c:out.motion.plays) play(c,c.y+.3f);
        for (const auto id:out.motion.stop)
            if (const auto v=held.find(id); v!=held.end()) { sound.stop(v->second,.2f); held.erase(v); }
        for (const auto& l:out.motion.start) {
            audio::PlayParams p;
            p.pitch=l.pitch; p.positional=true; p.loop=1;
            p.x=l.x; p.z=l.z; p.y=l.y+.3f;
            held[l.animal]=sound.play(l.sound,p);
        }
        for (const auto& l:out.motion.move)
            if (const auto v=held.find(l.animal); v!=held.end()) sound.setVoicePosition(v->second,l.x,l.y+.3f,l.z);
    }

    void frame(gfx::Device& d,double dt) {
        if (reply) { lastReply=*reply; reply.reset(); build(lastReply); }
        // Recording: one capture in flight at a time (the device keeps one request); the world holds
        // still until it lands, so every written frame is exactly 1/30 s after the previous one.
        if (!recordDir.empty() && herd) { if (recordPending>0) dt=0; else { dt=1./30.; record(d); } }
        update(float(dt));
        if (herd) {
            adopt();
            strides();
            acc+=dt;
            int steps=0;
            while (acc>=Herd::kDt && steps<8) { herd->tick(); acc-=Herd::kDt; ++steps; }
            if (steps==8) acc=0;
            hear();
            if (herd->stats().ticks>=nextReport) { report(); nextReport+=150; }
            sky(dt);
            clock+=dt;
            const float3 c=centroid();
            const float k=1.f-std::exp(-float(dt)*1.5f);
            follow=follow+(c-follow)*k;
            cam.target=follow+float3{0,focus<2 ? 1.f : 0.f,0};
        }
        renderer.beginScene(cam,d.framebufferWidth(),d.framebufferHeight());
        if (herd) { anim.tick(std::min(float(dt),.25f)); draw(); }
        gfx::PassDesc p;
        const auto& f=renderer.lighting.fogColor;
        p.clearColor[0]=f.x; p.clearColor[1]=f.y; p.clearColor[2]=f.z;
        if (prismaOk) { renderer.render(p,&prisma); renderer.resolvePrisma(); }
        else renderer.render(p);
    }

    // The planet's plan of a drawn plant layer, for wind, growth and season.
    const genesis::plantplan::Plan* lifePlan(int layer) const {
        if (!herd->flora().empty()) {
            // The biome map: the plan of the plant's own biome and layer.
            if (layer<0 || std::size_t(layer)>=herd->flora().size() || !herd->map()) return nullptr;
            const auto& f=herd->flora()[std::size_t(layer)];
            for (auto l:{genesis::plantplan::Layer::canopy,genesis::plantplan::Layer::shrub,genesis::plantplan::Layer::ground,genesis::plantplan::Layer::aquatic})
                if (f.plant.layer==genesis::plantplan::name(l)) return herd->map()->plant(f.biome,l);
            return nullptr;
        }
        const auto& sp=herd->spec().plants;
        if (layer<0 || std::size_t(layer)>=sp.size()) return nullptr;
        for (const auto& p:lifePlans) if (sp[std::size_t(layer)].layer==genesis::plantplan::name(p.layer)) return &p;
        return nullptr;
    }

    // One plant: bent about its base by the wind, sized by its age, foliage tinted by the season,
    // fluttering about the crown's centre, flowers fading in, snow whitening the crown.
    void drawPlant(const Tree& t) {
        using render::mat4;
        namespace gl=genesis::plantlife;
        const auto& m=plants[std::size_t(t.layer)];
        const auto* plan=lifePlan(t.layer);
        const std::uint64_t seed=std::uint64_t(std::int64_t(t.x*1000))*73856093ULL^std::uint64_t(std::int64_t(t.z*1000))*19349663ULL;
        float size=1, down=0, cross=0, flutter=0;
        gl::Phase ph;
        if (plan) {
            const auto sw=gl::sway(*plan,air);
            const auto b=gl::bend(sw,air,I(clock*1000.),I(t.x*1000),I(t.z*1000),seed);
            down=float(b.downMrad)*.001f; cross=float(b.crossMrad)*.001f; flutter=float(b.flutterMrad)*.001f;
            const auto g=gl::growth(*plan,herd->spec().environment);
            const I year=atlas ? std::max<I>(atlas->climate.yearDays,1) : 365;
            const I day=I(std::floor(clock/std::max(envInt("GENESIS_SCENE_YEAR_SECONDS",1440),1)*double(year)))+I(yearClock*double(year)/1000.);
            size=float(gl::sizePermille(g,gl::ageDays(g,seed,day+I(envInt("GENESIS_SCENE_GROWTH_DAYS",0)))))*.001f;
            if (atlas && home>=0) ph=gl::phase(*plan,calendarOf(t.layer),I(yearClock));
        }
        // Wind toward the azimuth: rotate the bend into that frame (+X east, -Z north).
        const float az=float(air.directionTenths)*.1f*3.14159265f/180.f, phi=1.5707963f-az;
        const mat4 bendM=mat4::rotateY(phi)*mat4::rotateZ(-down)*mat4::rotateX(cross)*mat4::rotateY(-phi);
        const float k=t.scale*size;
        const mat4 root=mat4::translate({t.x,t.y,t.z})*bendM*mat4::rotateY(t.yaw)*mat4::scale({k,k,k});
        if (m.wood.ib.valid()) renderer.drawMesh(m.wood,root,{1,1,1,1});
        const float leaf=float(ph.leafPermille)*.001f;
        if (m.leaves.ib.valid() && leaf>.04f) {
            // Thinning crown: shrink it about its centre while the leaves go.
            const float c=m.crownY, thin=.35f+.65f*leaf;
            const mat4 crown=mat4::translate({0,c,0})*mat4::rotateX(flutter)*mat4::rotateZ(flutter*.6f)*mat4::scale({thin,thin,thin})*mat4::translate({0,-c,0});
            renderer.drawMesh(m.leaves,root*crown,foliage(t.layer,ph));
        }
        const float bloom=float(ph.bloomPermille)*.001f;
        if (m.bloom.ib.valid() && bloom>.05f) renderer.drawMesh(m.bloom,root,{1,1,1,std::clamp(bloom*1.4f,0.f,1.f)});
    }

    // Season colour over the plan's own foliage colour, blossom on branched crowns, then snow.
    // Vertex colours hold the plan's colour as display (gamma) values and the tint multiplies them
    // as they are, so the tint is the change in display space.
    // The season calendar of a drawn layer: its own biome's on the biome map, else the scene's.
    const genesis::plantlife::Calendar& calendarOf(int layer) const {
        if (!herd->flora().empty() && layer>=0 && std::size_t(layer)<herd->flora().size()) {
            const int b=herd->flora()[std::size_t(layer)].biome;
            if (b>=0 && std::size_t(b)<calendars.size()) return calendars[std::size_t(b)];
        }
        return calendar;
    }

    float4 foliage(int layer,const genesis::plantlife::Phase& ph) const {
        const auto& p=herd->flora().empty() ? herd->spec().plants[std::size_t(layer)] : herd->flora()[std::size_t(layer)].plant;
        const auto* plan=lifePlan(layer);
        if (!plan) return {1,1,1,1};
        const auto shown=[](const std::array<I,3>& c) {
            return float3{std::pow(float(c[0])*.001f,1/2.2f),std::pow(float(c[1])*.001f,1/2.2f),std::pow(float(c[2])*.001f,1/2.2f)};
        };
        float3 c=shown(ph.color);
        if (p.habit=="branched" && ph.bloomPermille>0)
            c=mix(c,mix(shown(ph.bloomColor),float3{1,1,1},.2f),float(ph.bloomPermille)*.001f*.85f);
        c=mix(c,float3{.92f,.94f,.97f},float(ph.crownSnowPermille)*.001f*.8f);
        const float3 base=shown(plan->leafColor);
        const auto ratio=[](float now,float was) { return std::clamp(now/std::max(was,.03f),0.f,6.f); };
        return {ratio(c.x,base.x),ratio(c.y,base.y),ratio(c.z,base.z),1};
    }

    // The terrain carries the ground layer's summer colour; the season dries or greens it and
    // snow whitens it (ratio over the display colour terrainMesh used).
    float4 groundTint() const {
        namespace gl=genesis::plantlife;
        const auto& s=herd->spec();
        if (!s.planned || !atlas || home<0) return {1,1,1,1};
        if (herd->map()) return {1,1,1,1};   // the biome map draws its own season into the terrain every month
        const auto* g=s.plant("ground");
        int layer=-1;
        for (std::size_t i=0;i<s.plants.size();++i) if (&s.plants[i]==g) layer=int(i);
        const auto* plan=layer>=0 ? lifePlan(layer) : nullptr;
        const float3 soil=climate(s,{.52f,.45f,.36f});
        const float cover=g ? std::clamp(float(g->coverPermille)/1000.f,0.f,1.f) : 0.f;
        gl::Phase ph;
        if (plan) ph=gl::phase(*plan,calendar,I(yearClock));
        else {
            // No ground plants: snow only.
            const auto pos=I(yearClock)*gl::months/1000;
            ph.snowPermille=calendar.snowPermille[std::size_t(std::clamp<I>(pos,0,gl::months-1))];
        }
        float3 base=soil, now=soil;
        if (g) {
            base=mix(soil,display(g->leafColor,.9f),cover);
            std::array<float,3> season=g->leafColor;
            if (plan) for (int k=0;k<3;++k)
                season[std::size_t(k)]*=float(ph.color[std::size_t(k)])/float(std::max<I>(plan->leafColor[std::size_t(k)],10));
            now=mix(soil,display(season,.9f),cover);
        }
        const float3 want=mix(now,{.8f,.82f,.86f},float(ph.snowPermille)*.001f*.92f), b=base;
        const auto ratio=[](float a,float d) { return std::clamp(a/std::max(d,.02f),0.f,8.f); };
        return {ratio(want.x,b.x),ratio(want.y,b.y),ratio(want.z,b.z),1};
    }

    void drawCreature(const CreatureMeshes& c,const BodyPose& pose,const render::mat4& root,float4 coat) {
        renderer.drawMesh(c.body,root*pose.body,coat);
        for (const auto& l:pose.legs) {
            renderer.drawMesh(l.hind ? c.thighHind : c.thigh,root*l.thigh,coat);
            renderer.drawMesh(l.hind ? c.shinHind : c.shin,root*l.shin,coat);
        }
    }

    // Height of the drawn terrain: terrainMesh's 1 m grid, split along the same diagonal.
    float surface(float x,float z) {
        const float ext=Herd::kArena+10.f, u=x+ext, v=z+ext;
        const float i=std::floor(u), j=std::floor(v), fu=u-i, fv=v-j;
        const float x0=-ext+i, z0=-ext+j;
        const float a=herd->heightAt(x0,z0), b=herd->heightAt(x0+1,z0), c=herd->heightAt(x0,z0+1), d=herd->heightAt(x0+1,z0+1);
        // Triangles (a,c,b) and (b,c,d): the diagonal runs from b (1,0) to c (0,1).
        return fu+fv<=1.f ? a+(b-a)*fu+(c-a)*fv : d+(c-d)*(1.f-fu)+(b-d)*(1.f-fv);
    }

    // Behaviour-driven clip choice for the real bodies (src/Animate.h), keyed by entity.
    Animator anim;
    static std::uint64_t key(Entity e) { return std::uint64_t(e.index)|std::uint64_t(e.gen)<<32; }
    float cruiseOf(bp::Niche n) const { return std::max(float(herd->behavior(n).cruiseMmS)*.001f,.05f); }

    void draw() {
        using render::mat4;
        scratchUsed=0;
        renderer.drawMesh(terrain,{},groundTint(),render::kDrawStatic);
        herd->world().each<Tree>([&](Entity,Tree& t) {
            if (plants.empty()) {
                renderer.drawMesh(tree,mat4::translate({t.x,t.y,t.z})*mat4::rotateY(t.yaw)*mat4::scale({t.scale,t.scale,t.scale}),{1,1,1,1});
                return;
            }
            drawPlant(t);
        });
        herd->world().each<Creature,Motion,Pose>([&](Entity e,Creature& c,Motion& mo,Pose& p) {
            if (c.away) return;   // migrated off the map
            // Coat colour and proportions come from this individual's ecosystem genes.
            const auto rgb=coatRgb(c.genes);
            const float4 coat{rgb[0],rgb[1],rgb[2],1};
            const float k=c.scale*c.growth;
            // Asleep: lying down, the body lowered onto folded legs (no lying clip yet).
            Motion m=mo;
            if (c.resting) m.y-=float(herd->spec().anatomy.legMm)*.001f*k*.55f;
            const mat4 root=mat4::translate({m.x,m.y,m.z})*mat4::rotateY(-m.heading)*mat4::scale({k,k,k});
            if (glb) {
                render::ModelDraw d;
                d.model=glb.get();
                d.world=root*mat4::rotateY(glbYaw)*mat4::translate({0,-glb->boundsMin.y*glbScale,0})*mat4::scale({glbScale,glbScale,glbScale});
                renderer.drawModel(d);
                return;
            }
            if (const auto* b=body(bp::Niche::grazer,grazerLine(int(c.founder)))) {
                // The line's baked body; this individual's genes scale it, stretch its legs and tint its coat.
                auto l=look(c.genes,breed(bp::Niche::grazer,grazerLine(int(c.founder)))->genes,herd->spec().plan(bp::Niche::grazer).color);
                l.scale*=jitter(c)*c.growth;
                // Clip by behaviour (src/Animate.h): gait by speed, Fear while the alarm runs, Idle asleep.
                const auto a=anim.choose(*b,key(e),c.resting ? 0.f : m.speed,m.heading,m.y,animate::Medium::ground,
                                         c.alarm>0 ? animate::Mood::fear : animate::Mood::calm,cruiseOf(bp::Niche::grazer)*l.scale,l.scale);
                drawBody(renderer,*b,mat4::translate({m.x,m.y,m.z})*mat4::rotateY(-m.heading),a,l,Anchor::ground,nodes());
                return;
            }
            // Gait clips at Pose.phase; longer or shorter legs (limbs gene) lift the body.
            drawCreature(deer,poseLegs(p,deer,c.legScale),root,coat);
        });
        if (herd->spec().predator) herd->world().each<Hunter,Motion,Pose>([&](Entity e,Hunter& k,Motion& m,Pose& p) {
            if (k.away) return;
            const float lie=k.resting ? float(herd->spec().predatorAnatomy.legMm)*.001f*.5f : 0.f;
            const mat4 at=mat4::translate({m.x,m.y-lie,m.z})*mat4::rotateY(-m.heading);
            if (const auto* b=body(bp::Niche::predator)) {
                // Threat while it stalks or chases a grazer (a stalking hunter that stops shows it), Idle at rest.
                const bool hunting=k.state==Hunt::stalk || k.state==Hunt::chase;
                const auto a=anim.choose(*b,key(e),k.resting ? 0.f : m.speed,m.heading,m.y-lie,animate::Medium::ground,
                                         hunting ? animate::Mood::threat : animate::Mood::calm,cruiseOf(bp::Niche::predator));
                drawBody(renderer,*b,at,a,{},Anchor::ground,nodes());
                return;
            }
            const float4 coat{.16f,.14f,.13f,1};
            drawCreature(hunter,poseLegs(p,hunter),at,coat);
        });
        // Flyers, swimmers and crawlers in the colour of their plan.
        const auto& s=herd->spec();
        const float4 tints[5]={{},{},planColor(s.plan(bp::Niche::flyer).color),planColor(s.plan(bp::Niche::crawler).color),
                               planColor(s.plan(bp::Niche::swimmer).color)};
        herd->world().each<Critter,Motion,Pose>([&](Entity e,Critter& c,Motion& m,Pose& p) {
            if (c.away) return;   // migrated off the map
            // A centimetre beetle stands on the drawn 1 m terrain grid, not on the exact noise below it.
            Motion at=m;
            if (c.niche!=bp::Niche::flyer && c.niche!=bp::Niche::swimmer) at.y=surface(m.x,m.z);
            if (const auto* b=body(c.niche)) {
                Look l;
                l.scale=c.scale;
                mat4 root=mat4::translate({at.x,at.y,at.z})*mat4::rotateY(-at.heading);
                // Swimmers swim, flyers fly unless perched, crawlers walk; fleeing ones show Fear when they stop.
                const bool perched=c.mode==Mode::perched || c.mode==Mode::pause;
                const auto medium=c.niche==bp::Niche::swimmer ? animate::Medium::water
                                : c.niche==bp::Niche::flyer && !perched ? animate::Medium::air : animate::Medium::ground;
                const auto a=anim.choose(*b,key(e),at.speed,at.heading,at.y,medium,
                                         c.mode==Mode::flee ? animate::Mood::fear : animate::Mood::calm,cruiseOf(c.niche)*l.scale,l.scale);
                // A body baked without swim clips still wags its tail by turning the root.
                if (c.niche==bp::Niche::swimmer && b->anim.swim<0 && b->anim.slither<0)
                    root=root*mat4::rotateY(std::sin(6.2831853f*p.phase)*.12f);
                drawBody(renderer,*b,root,a,l,c.niche==bp::Niche::crawler ? Anchor::ground : Anchor::centre,nodes());
                return;
            }
            const auto& mesh=c.niche==bp::Niche::flyer ? flyer : c.niche==bp::Niche::swimmer ? swimmer : crawler;
            drawCritter(renderer,mesh,c,at,p,tints[std::size_t(c.niche)]);
        });
        if (small.ready()) {
            const float focal=float(dev->framebufferHeight())*.5f/std::tan(cam.fovY*.5f);
            const I hours=herd->atlas()->planet.dayHours*10;
            // The camera orbits its subject: the swarms gather where it looks.
            float3 at=cam.eye();
            if (cam.distance<40.f) at=follow+(at-follow)*.5f;
            smallBudget.moteM=std::max(26.f,cam.distance);
            small.draw(renderer,*dev,at,focal,smallBudget,genesis::landscape::month(I(yearClock)),I(dayClock*double(hours)/1000.),clock);
        }
        renderer.drawMesh(sea,{},{.16f,.34f,.5f,.72f},render::kDrawTransparent|render::kDrawNoCastShadow);
    }

    void init(gfx::Device& d) {
        dev=&d;
        renderer.init(d);
        renderer.setShadowQuality(render::ShadowQuality::Medium);
        // PRISMA: HDR resolve with a light bloom and grade; plain render() if it does not come up.
        if (prisma.init(d)) {
            std::vector<std::string> issues;
            prisma.configure(Json::parse(R"({"hdr":"on","effects":[{"type":"bloom","intensity":0.15},)"
                R"({"type":"colorGrade","saturation":1.05},{"type":"fxaa"}]})"),Json(),&issues);
            for (const auto& i:issues) std::fprintf(stderr,"prisma: %s\n",i.c_str());
            prismaOk=true;
        }
        std::printf("prisma=%s\n",prismaOk ? (prisma.active() ? "active" : "inactive") : "off");
        if (const char* f=std::getenv("GENESIS_SCENE_FOCUS"))
            for (int i=0;i<5;++i) if (std::string(f)==kFocus[i]) focus=i;
        cam.distance=float(envInt("GENESIS_SCENE_DISTANCE",26)); cam.pitch=.5f; cam.yaw=.7f; cam.minDistance=4; cam.maxDistance=180; cam.zFar=1500;
        if (const char* path=std::getenv("GENESIS_SCENE_GLB"); path && *path) {
            try {
                const std::filesystem::path f(path);
                // Plain file reader relative to the model's folder (no project content root here).
                const auto dir=f.parent_path();
                auto reader=[dir](const std::string& name,std::string& out) {
                    std::ifstream in(dir/name,std::ios::binary);
                    if (!in) return false;
                    out.assign(std::istreambuf_iterator<char>(in),{});
                    return true;
                };
                glb=render::loadModel(f.filename().string(),reader);
                render::uploadModel(d,*glb);
            } catch (const std::exception& e) { std::fprintf(stderr,"GENESIS_SCENE_GLB: %s\n",e.what()); glb.reset(); }
        }
        if (const char* dir=std::getenv("GENESIS_SCENE_RECORD"); dir && *dir) {
            recordDir=dir;
            std::filesystem::create_directories(recordDir);
            recordFrames=std::max(envInt("GENESIS_SCENE_RECORD_FRAMES",300),1);
        }
        if (envInt("GENESIS_SCENE_BAKE",1)) {
            const char* cache=std::getenv("GENESIS_SCENE_CACHE");
            const char* home=std::getenv("HOME");
            const std::filesystem::path dir=cache && *cache ? std::filesystem::path(cache)
                : std::filesystem::path(home ? home : ".")/".cache"/"genesis-build"/"creatures";
            const char* baker=std::getenv("GENESIS_SCENE_BAKER");
            std::string bin=baker && *baker ? baker : GENESIS_BAKER;
            if (std::filesystem::exists(bin)) {
                // Two bakes at a time leave cores for the window; each is single-threaded.
                bakery=std::make_unique<Bakery>(dir,bin,2,envInt("GENESIS_SCENE_BAKE_TIMEOUT",300));
                std::printf("creature cache %s\n",dir.string().c_str());
            } else std::fprintf(stderr,"no creature baker at %s: primitive bodies only\n",bin.c_str());
        }
        anim.count=envInt("GENESIS_ANIM_LOG",0)!=0;   // print the clips drawn with each report
        controls();
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        ask();
    }

    void shutdown() {
        if (dev) {
            release(*dev,terrain); release(*dev,sea); release(*dev,tree); releasePlants(); releaseMeshes(*dev,deer); releaseMeshes(*dev,hunter);
            releaseCritter(*dev,flyer); releaseCritter(*dev,swimmer); releaseCritter(*dev,crawler);
            bakery.reset();
            small.release(*dev);
            releaseBodies();
            if (glb) render::releaseModel(*dev,*glb);
        }
        if (prismaOk) prisma.shutdown();
        renderer.shutdown();
    }
};
} // namespace

int aiverseMain(int argc,char** argv) {
    static App app;
    const std::string text=argc>1 ? argv[1] :
        R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
    std::string error;
    if (!pj::parse(text,app.request,&error) || !app.request.isObject()) {
        std::fprintf(stderr,"usage: genesis_scene [request-json]   (%s)\n",error.c_str());
        return 2;
    }
    // GENESIS_SCENE_PLANET=id or GENESIS_SCENE_EXOPLANET=<json or file> (PlanetRequest.h).
    if (!planetFromEnv(app.request)) return 2;
    platform::AppConfig config;
    config.title="GENESIS — living world";
    config.width=1280; config.height=720;
    platform::AppCallbacks cb;
    cb.init=[](gfx::Device& d) { app.init(d); };
    cb.frame=[](gfx::Device& d,double dt) { app.frame(d,dt); };
    cb.event=[](const platform::Event& e) { if (app.adapter) app.event(e); };
    cb.shutdown=[] { app.shutdown(); };
    return platform::run(config,cb);
}

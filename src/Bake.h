// Bake one creature of the demo scene: morphospace/1 vector -> C++ mesher -> skin, UV, materials,
// gait clips -> GLB bytes, plus a small JSON sidecar the scene reads (gait stride and speed, leg
// joints, ground height). Renderer-free; the scene runs it out of process (genesis_bake, Bake.cpp),
// so a mesher crash or a slow plan never takes the window down.
//
// The mesher is not yet robust on every plan (docs/morph-runtime.md): at some resolutions the
// remeshed surface keeps a folded sliver whose corner normal faces away from the face, and the UV
// stage rejects it. A bake therefore walks a ladder of resolutions and, before giving up on a rung,
// relaxes the vertices of folded faces toward their neighbours (a few microns on a deer).
#pragma once
#include "MorphExport.h"
#include "MorphGait.h"
#include "MorphMotion.h"
#include "MorphEmotion.h"
#include "MorphHumanoid.h"
#include "MorphLoft.h"
#include "MorphBlend.h"
#include "MorphAnatomy.h"
#include "MorphLod.h"
#include "MorphCrown.h"
#include "MorphTubes.h"
#include "MorphUsd.h"
#include "MorphLabel.h"
#include "MorphRepair.h"
#include "MorphUv.h"
#include "MorphCoat.h"
#include "MorphFace.h"
#include "MorphFur.h"
#include "MorphMeasure.h"
#include <optional>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace aiverse::genesis::scene::bake {
namespace mo = aiverse::genesis::morph;

// Leaf size relative to the local feature size (MeshOptions::resolution). The scene views creatures
// from metres away, so it starts coarser than the Q1 default (0.6): 3-4x faster, same silhouette.
inline const std::vector<double>& ladder() {
    static const std::vector<double> rungs{1.0,1.2,.8,1.4,.9,1.6,.7,1.1,.5};
    return rungs;
}

// What the mechanics check (Mechanics.h) cannot see on the mesh: the planet and the animal's plan.
struct Judge {
    mechanics::World world;
    double massKg=0;          // of the plan, 0 = unknown
    bool endotherm=true, water=false, hydrostatic=false, exoskeleton=false;
    double furM=0;            // coat depth, 0 = as drawn
};
inline Judge judge(const bodyplan::Plan& p,const bodyplan::Environment& e) {
    Judge j;
    j.world=mechanics::world(e);
    j.massKg=double(p.massMg)*1e-6;
    j.endotherm=p.thermo==bodyplan::Thermo::endotherm;
    j.water=p.niche==bodyplan::Niche::swimmer;
    j.hydrostatic=p.skeleton==bodyplan::Skeleton::hydro;
    j.exoskeleton=p.skeleton==bodyplan::Skeleton::exo;
    if (p.hibernates) j.world.winterC=j.world.meanC;   // sleeps through the winter in a shelter
    return j;
}

struct Options {
    std::uint32_t seed=7;     // plan seed (part jitter, texture tiles)
    double gravity=1;         // g, for the gait solver
    bool walk=true;           // solve and embed Walk / WalkRootMotion / Idle when the plan has walking legs
    int start=0;              // first rung of the ladder (a retry after a crash starts further down)
    std::string progress;     // file that gets the rung being tried (a crash leaves it behind)
    // Engine export (genesis_export, docs/export.md); the scene leaves these at their defaults.
    bool tubes=false;         // per-part tubes (MorphTubes.h) instead of the SDF mesher: plants, fallback
    bool loft=false;          // lofted body (MorphLoft.h): chained axes, feather vanes; flyers and the player
    bool crown=false;         // with tubes, plants: leaf clumps where true-size leaves leave the crown bare (MorphCrown.h)
    bool lods=false;          // two coarser levels in the GLB (MorphLod.h, extras aiverseLods), unless fur brings its own
    bool anatomy=false;       // game anatomy (MorphAnatomy.h): thighs and a neck that flows from the chest
    bool blend=false;         // blended body (MorphBlend.h): one filleted skin in a fraction of a second, thin organs lofted
    bool manoeuvres=false;    // with motion: also Soar / Hover / Dive / Bank... (MorphMotion.h)
    bool gaits=false;         // also the gait ladder (Run, Trot...) and its transitions
    std::vector<gait::Pose> poses;   // also one held-posture clip per pose (gait::Options::poses)
    bool armSwing=false;      // humanoid plans: swing the arms in the walking clips (MorphHumanoid.h)
    bool face=false;          // humanoid plans: curled fingers in every clip, face clips Blink/Talk/Smile/Frown/Surprise
    bool motion=false;        // also Swim / Slither / Flap / Glide / Snap / Sway (MorphMotion.h)
    bool skinned=true;        // false: static mesh, no skeleton or clips
    std::string name;         // non-empty: named nodes, bones, materials; origin on the ground
    mo::glbd::J extras;       // scene extras of the GLB
    bool usd=false;           // also build the USD layer and textures (needs name)
    // Everything the live scene picks from by behaviour (src/Animate.h): the gait ladder and its
    // transitions, Jump/Climb/Dig/Paddle, the manoeuvres of swimmers and flyers, Fear/Threat/Curious.
    bool live=false;
    double maxCrouch=.08;                // gait::Options::maxCrouch (the player walks upright)
    std::optional<mo::CoatLook> coat;   // the `coat` reply: painted pattern and cover tiles
    // Faces on one shared skin (MorphFace.h): blendshapes, a mouth that opens onto a cavity, face
    // weights in Fear / Threat / Curious and, on a humanoid, in Talk / Smile / Frown / Surprise.
    bool faces=false;
    // Fur shells and feather cards grown from the coat (MorphFur.h, needs coat or hair), with LODs.
    bool fur=false;
    std::optional<mo::CoatLook> hair;   // the fur look when there is no coat reply (the player's hair)
    mo::FurOptions furOptions;
    std::optional<Judge> judge;         // measure the finished body and check that it can live (Mechanics.h)
};

struct Result {
    std::string glb;
    double resolution=0;
    int faces=0, vertices=0, repaired=0, rung=0;
    int stripped=0;               // folded faces cut out (see bakeAt)
    int missing=0;                // plan parts the mesher left without faces (too thin at this resolution)
    bool walking=false;
    double stride=0, speed=0, cycle=0, hip=0, ground=0;   // gait (metres, seconds); hip and ground: Morphospace y
    std::string pattern;
    std::vector<int> legNodes;    // GLB node of the first joint of every walking leg
    double meshMs=0, exportMs=0;
    std::vector<std::string> failures;   // one line per rejected rung
    std::vector<std::string> clips;      // clip names in the GLB
    std::vector<std::pair<std::string,double>> gaits;   // ladder (name, m/s), Walk first (Options::live)
    int bones=0;
    std::vector<int> lodFaces;           // faces of each coarser level (Options::lods)
    int targets=0, shellFaces=0, cards=0;   // blendshapes, fur shell faces, feather cards
    double lift=0;                       // origin offset applied for an engine export (metres)
    mo::UsdFiles usd;                    // Options::usd
    std::optional<mechanics::Body> body;       // Options::judge: what the mesh measures
    std::optional<mechanics::Report> mechanics;   // and whether that body can live on its planet
};

using mo::folded;
using mo::unfold;
using mo::undegenerate;
using mo::strip;

// Place of a resolution on the ladder.
inline int rungOf(double resolution) {
    const auto& l=ladder();
    return int(std::find(l.begin(),l.end(),resolution)-l.begin());
}

inline Result bakeAt(const mo::Plan& plan,const Options& o,double resolution) {
    using clock=std::chrono::steady_clock;
    const auto t0=clock::now();
    mo::PartMeshOptions po;
    po.mesh.resolution=resolution;
    // Coarser than the Q1 defaults of PartMeshOptions (mesh .3, remesh .35, ~40 s on a predator):
    // the scene sees creatures from metres away. meshBody skips the remesher when contouring left
    // defects (an issue, not an error), so such a body still bakes, unremeshed.
    po.remesh.alpha=.8;
    mo::PartMesh pm;
    mo::CrownInfo crown;
    if (o.blend) {
        mo::BlendOptions b;
        if (o.anatomy) { b.flesh=mo::muscles(plan); b.sheets=true; }
        if (!b.flesh.empty()) b.cells=120;   // a muzzle and a hock need a finer grid than a tube
        if (resolution!=ladder().front()) b.cells=int(std::lround(b.cells*(1-.09*rungOf(resolution))));   // another grid opens a fold
        auto t=mo::meshBlend(plan,b);
        pm.positions=std::move(t.positions); pm.faces=std::move(t.faces); pm.faceParts=std::move(t.owners);
    } else if (o.loft) {
        auto t=mo::meshLoft(plan);
        pm.positions=std::move(t.positions); pm.faces=std::move(t.faces); pm.faceParts=std::move(t.owners);
    } else if (o.tubes) {
        auto t=mo::meshTubes(plan,plan.parts.at(0).plant ? mo::plantTubes() : mo::TubeOptions{});
        if (o.crown && plan.parts.at(0).plant) crown=mo::addCrown(plan,t,o.seed);
        pm.positions=std::move(t.positions); pm.faces=std::move(t.faces); pm.faceParts=std::move(t.owners);
    } else pm=mo::meshPlan(plan,po);
    int missing=0;
    for (const auto& issue:pm.issues) missing+=issue.find("has no patch")!=std::string::npos;
    const auto t1=clock::now();
    if (o.faces && o.skinned) mo::refineFace(plan,pm.positions,pm.faces,pm.faceParts);
    if (undegenerate(pm)<0) mo::fail("zero-area faces remain after relaxing");
    mo::Surface surface=mo::makeSurface(plan,pm.positions,pm.faces,pm.faceParts);
    Result r;
    r.resolution=resolution;
    r.missing=missing;
    r.repaired=unfold(surface);
    // Last resort: a fold that relaxing cannot open is cut out (a few faces, a pinhole nobody sees
    // from metres away), then the rest is relaxed again. More than 0.5 % of the faces: give up.
    for (int round=0;r.repaired<0 && round<4;++round) {
        const std::size_t before=pm.faces.size();
        r.stripped+=strip(pm,surface);
        if (r.stripped*200>int(before)) break;
        surface=mo::makeSurface(plan,pm.positions,pm.faces,pm.faceParts);
        r.repaired=unfold(surface);
    }
    if (r.repaired<0) mo::fail("folded faces remain after relaxing");
    // Crown clumps: their own shade on the leaf colour (vertices kept in order by the steps above).
    if (!crown.tint.empty() && surface.positions.size()>=std::size_t(crown.firstVertex)+crown.tint.size())
        for (std::size_t i=0;i<crown.tint.size();++i)
            for (int k=0;k<3;++k) {
                auto& c=surface.colors[std::size_t(crown.firstVertex)+i][std::size_t(k)];
                c=std::clamp(c*crown.tint[i][std::size_t(k)],0.,1.);
            }
    if (o.coat) mo::paintCoat(plan,surface,*o.coat,o.seed);
    if (o.faces && o.skinned) mo::addMouthBag(plan,surface);
    if (o.faces && o.skinned) mo::paintMouth(plan,surface);
    std::vector<int> comb;   // hair lies along the body, down the legs
    if (o.coat) for (const auto& p:plan.parts) comb.push_back(p.role=="limb" || p.role=="digit" ? 1 : 2);
    surface=mo::unwrap(surface,comb);
    mo::Skin skin=mo::bindSkin(plan,surface);
    mo::Materials pbr=o.coat ? mo::buildCoatMaterials(plan,surface,o.seed,*o.coat) : mo::buildMaterials(plan,surface,o.seed);
    std::vector<mo::MorphTarget> targets;
    if (o.faces && o.skinned) targets=mo::faceTargets(plan,surface);
    std::vector<mo::AnimClip> clips;
    std::vector<int> walking;
    std::vector<mo::AnimClip> postures;   // emotion poses held by the legs (Options::live; other poses are clips)
    if (o.walk && o.skinned)
        if (auto binding=mo::bindGait(plan,skin)) {
            gait::Options g;
            g.gravity=std::clamp(o.gravity,.1,5.);
            g.gaits=o.gaits;
            g.poses=o.poses;
            g.maxCrouch=o.maxCrouch;
            if (o.live) {
                g.gaits=true;
                g.actions=true;
                g.poses=mo::emotionPoses();
            }
            const auto solved=gait::solve(binding->rig,g);
            for (std::size_t i=0;i<solved.clips.size();++i)
                (o.live && i+g.poses.size()>=solved.clips.size() ? postures : clips).push_back(mo::toAnim(solved.clips[i],*binding));
            for (const auto& gt:solved.gaits) r.gaits.push_back({gt.name,gt.speed});
            r.walking=true;
            r.stride=solved.stride; r.speed=solved.speed; r.cycle=solved.cycle; r.pattern=solved.pattern;
            r.hip=solved.hipHeight;
            for (const auto& leg:binding->rig.legs) r.legNodes.push_back(binding->bones[std::size_t(leg.front())]+1);
            walking=binding->legParts;
        }
    if ((o.motion || o.live) && o.skinned) {
        mo::MotionOptions mopt;
        mopt.manoeuvres=o.live || o.manoeuvres;
        auto extra=mo::motionClips(plan,skin,mopt,walking);
        clips.insert(clips.end(),extra.begin(),extra.end());
    }
    if (o.live && o.skinned)
        for (auto c:mo::emotionClips(plan,skin,walking)) {
            for (const auto& p:postures) if (p.name==c.name) c=mo::mergeClips(p,c);
            clips.push_back(std::move(c));
        }
    if (o.armSwing) mo::armSwing(plan,skin,clips);
    if (o.face) {
        mo::curlFingers(plan,skin,clips);
        // With blendshapes the expressions move the whole face skin; Blink stays on the eye bones.
        const auto skinFace=mo::faceExpressionClips(targets);
        for (auto& c:mo::faceClips(plan,skin))
            if (skinFace.empty() || c.name=="Blink") clips.push_back(std::move(c));
        for (auto c:skinFace) clips.push_back(std::move(c));
    }
    mo::emotionFaces(targets,clips);
    if (o.judge && !plan.parts.at(0).plant) {
        mo::MeasureOptions mopt;
        mopt.insulation=o.judge->furM>0 ? o.judge->furM : o.coat ? o.coat->lengthM : 0;
        auto b=mo::measureBody(plan,surface,skin,clips,walking,mopt);
        b.plannedMass=o.judge->massKg;
        b.endotherm=o.judge->endotherm;
        b.hydrostatic=o.judge->hydrostatic;
        b.exoskeleton|=o.judge->exoskeleton;
        if (o.judge->water) b.medium=mechanics::Medium::water, b.wings=mechanics::Wings::none;
        r.mechanics=mechanics::check(b,o.judge->world);
        r.body=std::move(b);
    }
    mo::tuckLegs(plan,skin,clips,walking);   // flyers fold their walking legs in flight clips
    mo::GlbAsset asset;
    // Fur and feathers last: they copy the skin, the blendshape offsets and the coat colours.
    // Without a coat reply: the plan's own cover, hair about 1.2 % of the body's length.
    std::optional<mo::CoatLook> planLook;
    if (o.fur && !o.coat && !o.hair) {
        double lo[3]={INFINITY,INFINITY,INFINITY}, hi[3]={-INFINITY,-INFINITY,-INFINITY};
        for (const auto& p:surface.positions) for (int k=0;k<3;++k) lo[k]=std::min(lo[k],p[std::size_t(k)]), hi[k]=std::max(hi[k],p[std::size_t(k)]);
        mo::CoatLook k;
        k.cover=plan.parts.at(0).cover;
        k.lengthM=std::clamp(.012*std::max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]}),.003,.05);
        k.featureM=k.cover=="feathers" ? .4*k.lengthM : .001;
        planLook=k;
    }
    const mo::CoatLook* look=o.coat ? &*o.coat : o.hair ? &*o.hair : planLook ? &*planLook : nullptr;
    if (o.fur && look && o.skinned && !o.usd) {
        auto fo=o.furOptions;
        if (o.faces) fo.bare=mo::mouthMask(plan,surface);
        auto grown=mo::growCoat(plan,surface,skin,pbr,targets,*look,o.seed,fo);
        r.shellFaces=grown.shellFaces; r.cards=grown.cards;
        asset.lods=std::move(grown.lods);
    }
    if (o.lods && asset.lods.empty())
        for (const auto& [ratio,pixels]:{std::pair{.3,220.},std::pair{.1,70.}}) {
            const auto level=mo::simplify(surface,ratio,2/pixels);   // pieces under ~2 px go
            mo::GlbLod l;
            l.maxPixels=pixels;
            l.indices=level.indices;
            for (int f:level.faces) l.faceMaterials.push_back(pbr.faceMaterials[std::size_t(f)]);
            r.lodFaces.push_back(int(level.faces.size()));
            asset.lods.push_back(std::move(l));
        }
    r.targets=int(targets.size());
    asset.targets=std::move(targets);
    double ground=INFINITY;
    for (const auto& p:surface.positions) ground=std::min(ground,p[1]);
    r.ground=ground;
    if (!o.name.empty()) {
        r.lift=mo::groundOrigin(surface,skin,clips);
        r.ground=0; r.hip+=r.lift;
        asset.name=o.name;
        asset.boneNames=mo::boneNames(plan,skin);
        asset.generator="AIVERSE GENESIS genesis_export";
        asset.extras=o.extras;
    }
    asset.skinned=o.skinned;
    if (!o.skinned) clips.clear();
    for (const auto& c:clips) r.clips.push_back(c.name);
    r.bones=o.skinned ? int(skin.bones.size()) : 0;
    r.glb=mo::writeGlb(surface,skin,pbr,clips,asset);
    if (o.usd && !o.name.empty()) r.usd=mo::writeUsda(o.name,surface,skin,pbr,clips,asset.boneNames,plan,o.skinned);
    r.faces=int(surface.faces());
    // A body is hundreds of faces at least; a handful means the mesher lost the plan (thin flyers).
    if (r.faces<400) mo::fail("only "+std::to_string(r.faces)+" faces");
    r.vertices=int(surface.positions.size());
    r.meshMs=std::chrono::duration<double,std::milli>(t1-t0).count();
    r.exportMs=std::chrono::duration<double,std::milli>(clock::now()-t1).count();
    return r;
}

// Throws std::runtime_error when every rung from o.start on fails.
inline Result bake(const std::string& vector,const Options& o) {
    const auto built=mo::buildPlan(mo::parseTraits(vector),o.seed);
    const auto plan=o.anatomy ? mo::fleshOut(built) : built;
    std::vector<std::string> failures;
    Result best;
    const auto& rungs=ladder();
    // Tubes do not depend on the resolution: one rung. A blended body has its own grid per rung.
    const std::size_t end=o.blend ? std::min(rungs.size(),std::size_t(std::max(o.start,0))+4) : o.tubes || o.loft ? std::min(rungs.size(),std::size_t(std::max(o.start,0))+1) : rungs.size();
    for (std::size_t k=std::size_t(std::max(o.start,0));k<end;++k) {
        if (!o.progress.empty()) std::ofstream(o.progress)<<k<<"\n";
        try {
            Result r=bakeAt(plan,o,rungs[k]);
            r.rung=int(k);
            // A blended body that only closed by cutting faces out may close whole on the next grid.
            const bool cut=o.blend && r.stripped>0;
            if (r.missing==0 && !cut) { r.failures=failures; return r; }
            // Parts lost (thin legs, horns): keep looking for a rung that keeps them, remember the best.
            char line[96];
            std::snprintf(line,sizeof line,cut && r.missing==0 ? "resolution %.2f: %d folded faces cut out" : "resolution %.2f: %d parts without faces",rungs[k],
                          cut && r.missing==0 ? r.stripped : r.missing);
            failures.push_back(line);
            if (best.glb.empty() || std::pair(r.missing,r.stripped)<std::pair(best.missing,best.stripped)) best=std::move(r);
        } catch (const std::exception& e) {
            char line[64];
            std::snprintf(line,sizeof line,"resolution %.2f: ",rungs[k]);
            failures.push_back(line+std::string(e.what()));
        }
    }
    if (!best.glb.empty()) { best.failures=failures; return best; }
    std::string all="no rung of the ladder meshed this plan";
    for (const auto& f:failures) all+="\n  "+f;
    throw std::runtime_error(all);
}

// The player figure (MorphHumanoid.h): lofted, Walk / Run / Idle with the transitions, arm swing, a
// held Crouch. Milliseconds: the scenes build it in process at start.
inline Result bakeHumanoid(const mo::HumanoidLook& look,Options o={}) {
    o.loft=true; o.walk=true; o.gaits=true; o.armSwing=true; o.face=true; o.maxCrouch=.03;
    o.faces=true;   // blendshape face on one skin (MorphFace.h)
    if (o.fur && !o.hair) {
        // Hair shells on the hair cap and brows (cover "fur" in humanoidPlan), about 4 cm long.
        mo::CoatLook h;
        h.cover="fur"; h.lengthM=.04; h.featureM=.0012;
        o.hair=h;
    }
    gait::Pose crouch;
    crouch.name="Crouch"; crouch.drop=.26; crouch.pitch=0; crouch.period=3;
    o.poses={crouch};
    Result r=bakeAt(mo::humanoidPlan(look),o,1);
    return r;
}

// The sidecar the scene reads next to the GLB.
inline std::string meta(const Result& r) {
    char head[768];
    std::snprintf(head,sizeof head,"{\"version\":\"genesis-bake/10\",\"resolution\":%.3f,\"faces\":%d,\"vertices\":%d,"
        "\"repaired\":%d,\"stripped\":%d,\"missing\":%d,\"walking\":%s,\"pattern\":\"%s\",\"stride\":%.6f,\"speed\":%.6f,\"cycle\":%.6f,\"hip\":%.6f,"
        "\"ground\":%.6f,\"meshMs\":%.1f,\"exportMs\":%.1f,\"legNodes\":[",r.resolution,r.faces,r.vertices,r.repaired,r.stripped,r.missing,
        r.walking ? "true" : "false",r.pattern.c_str(),r.stride,r.speed,r.cycle,r.hip,r.ground,r.meshMs,r.exportMs);
    std::string s=head;
    for (std::size_t i=0;i<r.legNodes.size();++i) s+=(i ? "," : "")+std::to_string(r.legNodes[i]);
    s+="],\"gaits\":[";
    for (std::size_t i=0;i<r.gaits.size();++i) {
        char g[96];
        std::snprintf(g,sizeof g,"%s{\"name\":\"%s\",\"speed\":%.6f}",i ? "," : "",r.gaits[i].first.c_str(),r.gaits[i].second);
        s+=g;
    }
    s+="]}";
    return s;
}
} // namespace aiverse::genesis::scene::bake

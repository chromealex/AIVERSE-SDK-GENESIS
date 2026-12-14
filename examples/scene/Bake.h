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
#include "MorphTubes.h"
#include "MorphUsd.h"
#include "MorphLabel.h"
#include "MorphUv.h"
#include "MorphCoat.h"
#include "MorphFace.h"
#include "MorphFur.h"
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

struct Options {
    std::uint32_t seed=7;     // plan seed (part jitter, texture tiles)
    double gravity=1;         // g, for the gait solver
    bool walk=true;           // solve and embed Walk / WalkRootMotion / Idle when the plan has walking legs
    int start=0;              // first rung of the ladder (a retry after a crash starts further down)
    std::string progress;     // file that gets the rung being tried (a crash leaves it behind)
    // Engine export (genesis_export, docs/export.md); the scene leaves these at their defaults.
    bool tubes=false;         // per-part tubes (MorphTubes.h) instead of the SDF mesher: plants, fallback
    bool loft=false;          // lofted body (MorphLoft.h): chained axes, feather vanes; flyers and the player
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
    int targets=0, shellFaces=0, cards=0;   // blendshapes, fur shell faces, feather cards
    double lift=0;                       // origin offset applied for an engine export (metres)
    mo::UsdFiles usd;                    // Options::usd
};

// Vertices of faces whose angle-weighted corner normal points away from the face (or nearly so).
inline std::vector<char> folded(const mo::Surface& s,double margin) {
    std::vector<char> bad(s.positions.size(),0);
    for (std::size_t i=0;i<s.indices.size();i+=3) {
        const int a=s.indices[i], b=s.indices[i+1], c=s.indices[i+2];
        const auto n=mo::cross(mo::sub(s.positions[b],s.positions[a]),mo::sub(s.positions[c],s.positions[a]));
        const double len=std::sqrt(mo::dot(n,n));
        bool fold=!(len>0);
        if (!fold) for (int v:{a,b,c}) fold|=mo::dot(s.normals[v],n)/len<=margin;
        if (fold) bad[a]=bad[b]=bad[c]=1;
    }
    return bad;
}

// Move the vertices of folded faces (and their ring) to the mean of their neighbours until no corner
// normal faces backward. Returns the number of passes, or -1 when the folds do not go away.
inline int unfold(mo::Surface& s,int passes=40) {
    std::vector<std::vector<int>> ring(s.positions.size());
    for (std::size_t i=0;i<s.indices.size();i+=3)
        for (int k=0;k<3;++k) {
            const int a=s.indices[i+k], b=s.indices[i+(k+1)%3];
            ring[a].push_back(b); ring[b].push_back(a);
        }
    double step=.5;   // fraction of the way to the ring mean
    for (int pass=0;pass<passes;++pass) {
        auto bad=folded(s,.02);
        bool any=false;
        for (char x:bad) any|=x!=0;
        if (!any) return pass;
        // Grow the region by one ring so the fold is smoothed out, not pushed next door.
        auto grow=bad;
        for (std::size_t v=0;v<bad.size();++v) if (bad[v]) for (int w:ring[v]) grow[std::size_t(w)]=1;
        auto next=s.positions;
        for (std::size_t v=0;v<grow.size();++v) {
            if (!grow[v] || ring[v].empty()) continue;
            mo::Vec3 m{0,0,0};
            for (int w:ring[v]) m=mo::add(m,s.positions[std::size_t(w)]);
            const double k=1./double(ring[v].size());
            const auto& p=s.positions[v];
            next[v]=mo::f32(mo::Vec3{p[0]+(m[0]*k-p[0])*step,p[1]+(m[1]*k-p[1])*step,p[2]+(m[2]*k-p[2])*step});
        }
        // A step that flattens a thin fan into a zero-area face is taken back and halved.
        try {
            auto normals=mo::angleNormals(next,s.indices);
            s.positions=std::move(next);
            s.normals=std::move(normals);
        } catch (const std::exception&) {
            step*=.5;
            if (step<.02) return -1;
        }
    }
    for (char x:folded(s,0)) if (x) return -1;
    return passes;
}

// Faces that collapse to zero area once positions are rounded to float32 (the export precision):
// angleNormals rejects them. Relax their vertices toward the ring mean until every face has area.
inline int undegenerate(mo::PartMesh& pm,int passes=12) {
    std::vector<std::vector<int>> ring(pm.positions.size());
    for (const auto& f:pm.faces) for (int k=0;k<3;++k) { ring[std::size_t(f[k])].push_back(f[(k+1)%3]); ring[std::size_t(f[(k+1)%3])].push_back(f[k]); }
    for (int pass=0;pass<passes;++pass) {
        std::vector<char> bad(pm.positions.size(),0);
        bool any=false;
        for (const auto& f:pm.faces) {
            const auto a=mo::f32(pm.positions[std::size_t(f[0])]), b=mo::f32(pm.positions[std::size_t(f[1])]), c=mo::f32(pm.positions[std::size_t(f[2])]);
            const auto n=mo::cross(mo::sub(b,a),mo::sub(c,a));
            if (mo::dot(n,n)>0) continue;
            for (int v:f) bad[std::size_t(v)]=1;
            any=true;
        }
        if (!any) return pass;
        auto next=pm.positions;
        for (std::size_t v=0;v<bad.size();++v) {
            if (!bad[v] || ring[v].empty()) continue;
            mo::Vec3 m{0,0,0};
            for (int w:ring[v]) m=mo::add(m,pm.positions[std::size_t(w)]);
            const double k=1./double(ring[v].size());
            next[v]=mo::Vec3{m[0]*k,m[1]*k,m[2]*k};
        }
        pm.positions=std::move(next);
    }
    return -1;
}

// Remove the faces that are still folded on `s` (built from pm in the same vertex order) and the
// vertices no face uses any more. Returns the number of faces removed.
inline int strip(mo::PartMesh& pm,const mo::Surface& s) {
    std::vector<char> drop(pm.faces.size(),0);
    int n=0;
    for (std::size_t f=0;f<pm.faces.size();++f) {
        const auto& t=pm.faces[f];
        const auto nrm=mo::cross(mo::sub(s.positions[std::size_t(t[1])],s.positions[std::size_t(t[0])]),
                                 mo::sub(s.positions[std::size_t(t[2])],s.positions[std::size_t(t[0])]));
        const double len=std::sqrt(mo::dot(nrm,nrm));
        bool fold=!(len>0);
        if (!fold) for (int v:t) fold|=mo::dot(s.normals[std::size_t(v)],nrm)/len<=0;
        if (fold) { drop[f]=1; ++n; }
    }
    std::vector<int> remap(pm.positions.size(),-1);
    mo::PartMesh out;
    for (std::size_t f=0;f<pm.faces.size();++f) {
        if (drop[f]) continue;
        std::array<int,3> t{};
        for (int k=0;k<3;++k) {
            int& m=remap[std::size_t(pm.faces[f][std::size_t(k)])];
            if (m<0) { m=int(out.positions.size()); out.positions.push_back(pm.positions[std::size_t(pm.faces[f][std::size_t(k)])]); }
            t[std::size_t(k)]=m;
        }
        out.faces.push_back(t);
        out.faceParts.push_back(pm.faceParts[f]);
    }
    pm.positions=std::move(out.positions);
    pm.faces=std::move(out.faces);
    pm.faceParts=std::move(out.faceParts);
    return n;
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
    if (o.loft) {
        auto t=mo::meshLoft(plan);
        pm.positions=std::move(t.positions); pm.faces=std::move(t.faces); pm.faceParts=std::move(t.owners);
    } else if (o.tubes) {
        auto t=mo::meshTubes(plan,plan.parts.at(0).plant ? mo::plantTubes() : mo::TubeOptions{});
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
    if (o.coat) mo::paintCoat(plan,surface,*o.coat,o.seed);
    if (o.faces && o.skinned) mo::addMouthBag(plan,surface);
    if (o.faces && o.skinned) mo::paintMouth(plan,surface);
    surface=mo::unwrap(surface);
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
    const auto plan=mo::buildPlan(mo::parseTraits(vector),o.seed);
    std::vector<std::string> failures;
    Result best;
    const auto& rungs=ladder();
    // Tubes do not depend on the resolution: one rung.
    const std::size_t end=o.tubes || o.loft ? std::min(rungs.size(),std::size_t(std::max(o.start,0))+1) : rungs.size();
    for (std::size_t k=std::size_t(std::max(o.start,0));k<end;++k) {
        if (!o.progress.empty()) std::ofstream(o.progress)<<k<<"\n";
        try {
            Result r=bakeAt(plan,o,rungs[k]);
            r.rung=int(k);
            if (r.missing==0) { r.failures=failures; return r; }
            // Parts lost (thin legs, horns): keep looking for a rung that keeps them, remember the best.
            char line[96];
            std::snprintf(line,sizeof line,"resolution %.2f: %d parts without faces",rungs[k],r.missing);
            failures.push_back(line);
            if (best.glb.empty() || r.missing<best.missing) best=std::move(r);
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
    std::snprintf(head,sizeof head,"{\"version\":\"genesis-bake/4\",\"resolution\":%.3f,\"faces\":%d,\"vertices\":%d,"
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

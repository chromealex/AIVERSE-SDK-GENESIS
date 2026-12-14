// Creature bodies of the demo scene: mesh construction and leg posing.
//
// INTEGRATION POINTS. Both functions are placeholders that other work replaces without touching Scene.cpp:
// - buildPrimitiveDeer: replace with the C++ mesher (ROADMAP stage 1 item 3) — same Anatomy in, Mesh/Model out.
// - poseLegs: skeleton + gait (ROADMAP stage 1 item 4). The primitive deer gets a 13-bone rig (body, and
//   hip/knee/hoof per leg); gait::solve (src/Gait.h) bakes its Walk and Idle clips once per species, and
//   poseLegs samples them at Pose.phase and runs forward kinematics. A skinned mesh from the C++ mesher
//   takes the same rig and clips; only the drawing of segments changes.
//
// Body frame: metres, +X forward (Motion.heading 0), +Y up, origin on the ground below the trunk centre.
// Meshes carry neutral vertex colours; Scene.cpp tints them from each individual's genes.
#pragma once
#include "Herd.h"
#include "engine/render/Renderer3D.h"
#include <array>
#include <cmath>

namespace aiverse::genesis::scene {
using render::float3;
using render::float4;

struct CreatureMeshes {
    render::Mesh body;     // trunk, neck, head, ears, tail, horns
    render::Mesh thigh;    // hip -> knee, in the hip bone's rest frame
    render::Mesh shin;     // knee -> hoof, in the knee bone's rest frame
    render::Mesh thighHind, shinHind;   // the same with the knee behind the hip
    gait::Rig rig;         // bone 0 = body; then hip, knee, hoof per leg (FL, FR, HL, HR)
    gait::Result gait;     // Walk, WalkRootMotion, Idle clips for this rig
    float legLength=.8f;   // metres
    float3 hip{.45f,.8f,.14f};   // |x| front/back, y height, |z| half track of the four hips
    float trunk=1.2f;      // trunk length, for the camera and an external model's scale
    float height=1.6f;     // top of the head above the ground
};

namespace body {
inline float m(I mm) { return float(mm)*.001f; }
// Ellipsoid with exact normals (MeshBuilder::sphere under a non-uniform scale bends its normals).
inline void ellipsoid(render::MeshBuilder& b,float3 c,float3 r,uint32_t col,const render::mat4& xf={},int rings=10,int seg=16) {
    const uint32_t base=uint32_t(b.vertexCount());
    for (int i=0;i<=rings;++i) {
        const float v=3.14159265f*float(i)/float(rings), sv=std::sin(v), cv=std::cos(v);
        for (int j=0;j<=seg;++j) {
            const float u=6.2831853f*float(j)/float(seg);
            const float3 n0{sv*std::cos(u),cv,sv*std::sin(u)};
            const float3 p=xf.transformPoint(c+float3{n0.x*r.x,n0.y*r.y,n0.z*r.z});
            const float4 n4=xf*float4{n0.x/r.x,n0.y/r.y,n0.z/r.z,0};
            b.addVertex(p,render::normalize({n4.x,n4.y,n4.z}),col);
        }
    }
    for (int i=0;i<rings;++i) for (int j=0;j<seg;++j) {
        const uint32_t a=base+uint32_t(i*(seg+1)+j), d=a+uint32_t(seg+1);
        b.addTriangle(a,a+1,d); b.addTriangle(a+1,d+1,d);
    }
}
} // namespace body

// A deer from primitives: ellipsoid trunk trunkMm x depthMm x widthMm on legMm legs, a neck cylinder
// tilted forward, an ellipsoid head, ears from earPermille, a tail, and horns when hornPermille > 0.
inline CreatureMeshes buildPrimitiveDeer(gfx::Device& dev,const Anatomy& a) {
    using namespace render;
    using body::m;
    CreatureMeshes out;
    const float trunk=std::max(m(a.trunkMm),.2f), depth=std::max(m(a.depthMm),.1f), width=std::max(m(a.widthMm),.08f);
    const float leg=std::max(m(a.legMm),.1f), neck=std::max(m(a.neckMm),.05f), head=std::max(m(a.headMm),.06f);
    const float tail=m(a.tailMm), horn=float(a.hornPermille)/1000.f, ear=float(a.earPermille)/1000.f;
    const float cy=leg+depth*.42f;   // trunk centre: legs tuck slightly into the belly
    const uint32_t coat=rgba(235,235,235), belly=rgba(250,246,240), dark=rgba(70,62,56), hornCol=rgba(205,190,160);
    MeshBuilder b;
    body::ellipsoid(b,{0,cy,0},{trunk*.5f,depth*.5f,width*.5f},coat);
    body::ellipsoid(b,{0,cy-depth*.12f,0},{trunk*.42f,depth*.42f,width*.44f},belly);
    // Neck: from the front shoulder, tilted 35 degrees forward of vertical.
    const float3 shoulder{trunk*.38f,cy+depth*.18f,0};
    const float tilt=-.6f;
    b.color(coat).transform(mat4::translate(shoulder)*mat4::rotateZ(tilt)).cylinder({0,0,0},width*.27f,neck,12,true,width*.18f);
    b.transform({});
    const float3 top=shoulder+float3{std::sin(-tilt)*neck,std::cos(tilt)*neck,0};
    // Head: snout points forward and a little down.
    const float3 hc=top+float3{head*.32f,head*.08f,0};
    body::ellipsoid(b,hc,{head*.55f,head*.28f,head*.25f},coat,mat4::translate(hc)*mat4::rotateZ(-.35f)*mat4::translate(-hc));
    body::ellipsoid(b,hc+float3{head*.5f,-head*.14f,0},{head*.12f,head*.1f,head*.12f},dark);   // muzzle
    const float earLen=head*(.25f+.5f*ear);
    for (float s:{-1.f,1.f}) {
        const float3 ec=top+float3{-head*.02f,head*.28f,s*head*.2f};
        body::ellipsoid(b,ec,{earLen*.22f,earLen*.5f,earLen*.12f},coat,
            mat4::translate(ec)*mat4::rotateX(s*.6f)*mat4::translate(-ec),6,8);
        body::ellipsoid(b,hc+float3{head*.18f,head*.1f,s*head*.2f},{head*.06f,head*.06f,head*.04f},rgba(25,22,20),{},5,8);   // eyes
    }
    if (horn>0) {
        // Two antler tines per side, length from hornPermille.
        const float len=head*(.6f+2.2f*horn), r=head*.05f;
        b.color(hornCol);
        for (float s:{-1.f,1.f}) {
            const float3 base=top+float3{head*.05f,head*.3f,s*head*.12f};
            b.transform(mat4::translate(base)*mat4::rotateX(s*.45f)*mat4::rotateZ(.25f)).cylinder({0,0,0},r,len,8,true,r*.4f);
            b.transform(mat4::translate(base+float3{-len*.1f,len*.55f,s*len*.25f})*mat4::rotateX(s*.2f)*mat4::rotateZ(-.5f))
                .cylinder({0,0,0},r*.7f,len*.45f,6,true,r*.3f);
        }
        b.transform({});
    }
    if (tail>0) {
        const float3 tb{-trunk*.48f,cy+depth*.2f,0};
        b.color(coat).transform(mat4::translate(tb)*mat4::rotateZ(2.4f)).cylinder({0,0,0},width*.08f,tail,8,true,width*.03f);
        b.transform({});
    }
    out.body=b.upload(dev);
    out.legLength=leg;
    out.hip={trunk*.34f,leg,width*.28f};
    out.rig=deerRig(a);
    const float knee=leg*kKneeForward;
    // Segments built along their rest direction (+X forward, -Y down).
    const float r=width*.11f;
    auto segment=[&](float dx,float len,float r0,float r1,bool hoof) {
        MeshBuilder l;
        const mat4 tilt=mat4::rotateZ(std::atan2(dx,len));   // (0,-1) -> (dx,-len) direction
        l.color(coat).transform(tilt).cylinder({0,-len,0},r1,len,10,true,r0);
        if (hoof) l.color(dark).transform(tilt).cylinder({0,-len-leg*.05f,0},r1*1.1f,leg*.06f,10,true,r1);
        return l.upload(dev);
    };
    out.thigh=segment(knee,leg*.5f,r,r*.7f,false);
    out.shin=segment(-knee,leg*.5f,r*.7f,r*.5f,true);
    out.thighHind=segment(-knee,leg*.5f,r,r*.7f,false);
    out.shinHind=segment(knee,leg*.5f,r*.7f,r*.5f,true);
    out.gait=gait::solve(out.rig,gait::Options{});
    out.trunk=trunk;
    out.height=top.y+head*.4f+(horn>0 ? head*(.6f+2.2f*horn) : 0.f);
    return out;
}

inline void releaseMeshes(gfx::Device& dev,CreatureMeshes& c) {
    for (auto* mesh:{&c.body,&c.thigh,&c.shin,&c.thighHind,&c.shinHind}) {
        if (mesh->vb.valid()) dev.destroyBuffer(mesh->vb);
        if (mesh->ib.valid()) dev.destroyBuffer(mesh->ib);
        *mesh={};
    }
}

// Solve the gait for this body under the planet's gravity (Earth g = 1). Call once per species.
inline void solveGait(CreatureMeshes& c,double gravityG) {
    gait::Options o;
    o.gravity=std::clamp(gravityG,.1,5.);
    c.gait=gait::solve(c.rig,o);
}

// Posed segments in the body frame (metres, before the creature's own scale).
struct LegPose { render::mat4 thigh, shin; bool hind=false; };
struct BodyPose {
    render::mat4 body;                // trunk, neck, head: bob and sway of the body bone
    std::array<LegPose,4> legs;
};

namespace body {
inline render::quat key(const gait::Rotation& r) {
    return render::qnormalize({float(r[0])*1e-6f,float(r[1])*1e-6f,float(r[2])*1e-6f,float(r[3])*1e-6f});
}
inline const gait::Clip* clip(const gait::Result& g,const char* name) {
    for (const auto& c:g.clips) if (c.name==name) return &c;
    return nullptr;
}
} // namespace body

// Sample Walk (or Idle when standing) at Pose.phase and run forward kinematics. `legScale`
// stretches every leg bone (the individual's limbs gene); hips stay on the trunk.
inline BodyPose poseLegs(const Pose& p,const CreatureMeshes& c,float legScale=1) {
    using render::quat; using render::mat4;
    const auto& rig=c.rig;
    const auto* clip=body::clip(c.gait,p.walking ? "Walk" : "Idle");
    const std::size_t n=rig.bones.size();
    std::vector<quat> local(n), world(n);
    std::vector<float3> offset(n), pos(n);
    for (std::size_t b=0;b<n;++b) {
        const auto& r=rig.bones[b].rest;
        const int parent=rig.bones[b].parent;
        float3 o{float(r.x),float(r.y),float(r.z)};
        if (parent>=0) { const auto& q=rig.bones[std::size_t(parent)].rest; o=o-float3{float(q.x),float(q.y),float(q.z)}; }
        offset[b]=o;
    }
    if (clip && clip->timesUs.size()>1) {
        const std::size_t frames=clip->timesUs.size()-1;
        const float f=std::fmod(std::max(p.phase,0.f),1.f)*float(frames);
        const std::size_t k=std::min(std::size_t(f),frames-1);
        const float t=f-float(k);
        for (const auto& [b,keys]:clip->rotations) local[std::size_t(b)]=render::nlerp(body::key(keys[k]),body::key(keys[k+1]),t);
        for (const auto& [b,keys]:clip->translations) {
            const auto& a=keys[k]; const auto& z=keys[k+1];
            offset[std::size_t(b)]={float(a[0]+(z[0]-a[0])*t)*1e-6f,float(a[1]+(z[1]-a[1])*t)*1e-6f,float(a[2]+(z[2]-a[2])*t)*1e-6f};
        }
    }
    for (std::size_t b=0;b<n;++b) {
        const int parent=rig.bones[b].parent;
        float3 o=offset[b];
        // The body bone carries the leg length; leg bones below the hip scale with the limbs gene.
        if (parent<0) o.y+=(legScale-1.f)*c.legLength;
        else if (rig.bones[std::size_t(parent)].parent>=0) o=o*legScale;
        world[b]=parent<0 ? local[b] : world[std::size_t(parent)]*local[b];
        pos[b]=parent<0 ? o : pos[std::size_t(parent)]+world[std::size_t(parent)].rotate(o);
    }
    BodyPose out;
    const auto& rest=rig.bones[0].rest;
    out.body=mat4::translate(pos[0]-float3{float(rest.x),float(rest.y),float(rest.z)})*mat4::rotate(world[0]);
    const float s=legScale;
    for (std::size_t i=0;i<rig.legs.size() && i<4;++i) {
        const auto hip=std::size_t(rig.legs[i][0]), knee=std::size_t(rig.legs[i][1]);
        out.legs[i].hind=rig.bones[hip].rest.x<0;   // draw with thighHind/shinHind
        out.legs[i].thigh=mat4::translate(pos[hip])*mat4::rotate(world[hip])*mat4::scale({s,s,s});
        out.legs[i].shin=mat4::translate(pos[knee])*mat4::rotate(world[knee])*mat4::scale({s,s,s});
    }
    return out;
}
} // namespace aiverse::genesis::scene

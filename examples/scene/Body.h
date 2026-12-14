// Creature bodies of the demo scene: mesh construction and leg posing.
//
// INTEGRATION POINTS. Both functions are placeholders that other work replaces without touching Scene.cpp:
// - buildPrimitiveDeer: replace with the C++ mesher (ROADMAP stage 1 item 3) — same Anatomy in, Mesh/Model out.
// - poseLegs: replace with skeleton+gait (ROADMAP stage 1 item 4): read Pose, write bone matrices.
//
// Body frame: metres, +X forward (Motion.heading 0), +Y up, origin on the ground below the trunk centre.
// Meshes carry neutral vertex colours; Scene.cpp tints them per founder lineage.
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
    render::Mesh leg;      // one leg, hip at the origin, hoof at -legLength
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
    // Leg: thigh taper to a dark hoof; hip at the origin.
    MeshBuilder l;
    const float r=width*.11f;
    l.color(coat).cylinder({0,-leg*.92f,0},r*.55f,leg*.92f,10,true,r);
    l.color(dark).cylinder({0,-leg,0},r*.6f,leg*.08f,10,true,r*.55f);
    out.leg=l.upload(dev);
    out.legLength=leg;
    out.hip={trunk*.34f,leg,width*.28f};
    out.trunk=trunk;
    out.height=top.y+head*.4f+(horn>0 ? head*(.6f+2.2f*horn) : 0.f);
    return out;
}

inline void releaseMeshes(gfx::Device& dev,CreatureMeshes& c) {
    for (auto* mesh:{&c.body,&c.leg}) {
        if (mesh->vb.valid()) dev.destroyBuffer(mesh->vb);
        if (mesh->ib.valid()) dev.destroyBuffer(mesh->ib);
        *mesh={};
    }
}

// Leg transforms in the body frame, order front-left, front-right, hind-left, hind-right.
// Diagonal pairs (FL+HR, FR+HL) swing in opposite phase: a trot-like walk. Amplitude 0 when standing.
inline std::array<render::mat4,4> poseLegs(const Pose& p,const CreatureMeshes& c) {
    std::array<render::mat4,4> legs;
    const float amp=p.walking ? .42f : 0.f;
    const float xs[4]={1,1,-1,-1}, zs[4]={1,-1,1,-1}, off[4]={0,.5f,.5f,0};
    for (int i=0;i<4;++i) {
        const float swing=amp*std::sin(6.2831853f*(p.phase+off[i]));
        legs[std::size_t(i)]=render::mat4::translate({xs[i]*c.hip.x,c.hip.y,zs[i]*c.hip.z})*render::mat4::rotateZ(swing);
    }
    return legs;
}
} // namespace aiverse::genesis::scene

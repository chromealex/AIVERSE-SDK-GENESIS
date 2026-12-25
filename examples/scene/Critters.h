// Primitive bodies for the flyer, swimmer and crawler plans of the planet (src/BodyPlan.h), and
// their animation from Critter + Pose (Herd.h). Same role as buildPrimitiveDeer in Body.h: a
// placeholder until the C++ mesher draws the plans; the mesher replaces build*, the draw keeps
// the wing angle, tail beat and leg swing that the behaviour model computes.
//
// Body frame: metres, +X forward, +Y up, origin at the body centre (flyers, swimmers) or on the
// ground below it (crawlers). Meshes carry neutral colours; Scene.cpp tints them with the plan colour.
#pragma once
#include "Body.h"
#include "Herd.h"
#include "engine/render/Renderer3D.h"
#include <cmath>

namespace aiverse::genesis::scene {

struct CritterMeshes {
    render::Mesh body;      // trunk, head, tail / beak / antennae
    render::Mesh wing;      // one wing from its root along +Z (flyers)
    render::Mesh fin;       // tail fin, hinged at its front edge (swimmers)
    render::Mesh leg;       // one leg from the hip down and out along +Z (crawlers)
    float length=.2f, width=.05f, depth=.05f, leg_=.01f, wingLength=0;
    int legPairs=0, wingPairs=0;
    bool built=false;
};

inline float4 planColor(const std::array<I,3>& rgb) {
    // Linear thousandths to a display tint, brightened a little so dark coats still read on screen.
    const auto c=[](I x) { return std::clamp(std::sqrt(float(x)/1000.f)*1.05f,.05f,1.f); };
    return {c(rgb[0]),c(rgb[1]),c(rgb[2]),1};
}

inline void releaseCritter(gfx::Device& dev,CritterMeshes& c) {
    for (auto* mesh:{&c.body,&c.wing,&c.fin,&c.leg}) {
        if (mesh->vb.valid()) dev.destroyBuffer(mesh->vb);
        if (mesh->ib.valid()) dev.destroyBuffer(mesh->ib);
        *mesh={};
    }
    c.built=false;
}

inline CritterMeshes buildCritter(gfx::Device& dev,const bodyplan::Plan& p) {
    using namespace render;
    using body::m;
    CritterMeshes out;
    if (!p.viable) return out;
    const float L=std::max(m(p.lengthMm),.002f), W=std::max(m(p.widthMm),L*.1f), D=std::max(m(p.depthMm),L*.1f);
    const float head=std::max(m(p.headMm),L*.15f);
    const uint32_t coat=rgba(235,235,235), dark=rgba(40,36,32), pale=rgba(250,246,236);
    out.length=L; out.width=W; out.depth=D;
    out.legPairs=p.legPairs; out.wingPairs=p.wingPairs;
    MeshBuilder b;
    switch (p.niche) {
        case bodyplan::Niche::flyer: {
            body::ellipsoid(b,{0,0,0},{L*.5f,D*.5f,W*.5f},coat);
            const float3 hc{L*.45f,D*.25f,0};
            body::ellipsoid(b,hc,{head*.45f,head*.38f,head*.36f},coat);
            for (float s:{-1.f,1.f}) body::ellipsoid(b,hc+float3{head*.18f,head*.1f,s*head*.3f},{head*.08f,head*.08f,head*.05f},dark,{},5,8);
            if (p.beak) b.color(rgba(225,180,80)).transform(mat4::translate(hc+float3{head*.35f,0,0})*mat4::rotateZ(-1.5707963f))
                .cone({0,0,0},head*.14f,head*.5f,8);
            b.transform({});
            if (p.antennae) for (float s:{-1.f,1.f})
                b.color(dark).transform(mat4::translate(hc+float3{head*.2f,head*.2f,s*head*.15f})*mat4::rotateX(s*.5f)*mat4::rotateZ(-.7f))
                    .cylinder({0,0,0},L*.01f,std::max(m(p.antennaMm),L*.2f),5,true);
            b.transform({});
            const float tail=std::max(m(p.tailMm),L*.2f);
            b.color(coat).quad({-L*.4f,0,-W*.4f},{-L*.4f,0,W*.4f},{-L*.4f-tail,0,W*.9f},{-L*.4f-tail,0,-W*.9f});
            b.color(coat).quad({-L*.4f-tail,0,-W*.9f},{-L*.4f-tail,0,W*.9f},{-L*.4f,0,W*.4f},{-L*.4f,0,-W*.4f});
            out.body=b.upload(dev);
            // Wing: a tapered plate, thin box so it shows from both sides.
            const float span=std::max(m(p.wingMm),L*.5f), chord=span*.35f;
            out.wingLength=span;
            MeshBuilder w;
            w.color(coat).box({0,0,span*.5f},{chord,std::max(span*.02f,.0005f),span});
            w.color(pale).box({0,0,span*.85f},{chord*.6f,std::max(span*.025f,.0005f),span*.3f});
            out.wing=w.upload(dev);
            break;
        }
        case bodyplan::Niche::swimmer: {
            body::ellipsoid(b,{0,0,0},{L*.5f,D*.5f,W*.5f},coat,{},10,18);
            body::ellipsoid(b,{0,-D*.12f,0},{L*.42f,D*.38f,W*.44f},pale);
            for (float s:{-1.f,1.f}) {
                body::ellipsoid(b,{L*.34f,D*.08f,s*W*.36f},{L*.03f,L*.03f,L*.015f},dark,{},5,8);
                if (p.finPairs>0)
                    b.color(coat).transform(mat4::translate({L*.15f,-D*.2f,s*W*.4f})*mat4::rotateX(s*.8f))
                        .box({0,0,0},{L*.14f,L*.01f,L*.12f});
            }
            b.transform({});
            b.color(coat).box({0,D*.5f,0},{L*.22f,D*.35f,L*.01f});   // dorsal fin
            out.body=b.upload(dev);
            MeshBuilder f;
            f.color(coat).box({-L*.12f,0,0},{L*.24f,D*.9f,std::max(L*.012f,.001f)});
            out.fin=f.upload(dev);
            break;
        }
        default: {   // crawler
            const float leg=std::max(m(p.legMm),L*.2f);
            out.leg_=leg;
            const float cy=leg*.45f+D*.35f;
            body::ellipsoid(b,{0,cy,0},{L*.5f,D*.42f,W*.5f},coat);
            const float3 hc{L*.48f,cy,0};
            body::ellipsoid(b,hc,{head*.4f,head*.3f,head*.35f},coat);
            for (float s:{-1.f,1.f}) body::ellipsoid(b,hc+float3{head*.2f,head*.1f,s*head*.25f},{head*.1f,head*.1f,head*.08f},dark,{},5,8);
            if (p.antennae) for (float s:{-1.f,1.f})
                b.color(dark).transform(mat4::translate(hc+float3{head*.3f,head*.15f,s*head*.15f})*mat4::rotateX(s*.6f)*mat4::rotateZ(-.9f))
                    .cylinder({0,0,0},L*.012f,std::max(m(p.antennaMm),L*.3f),5,true);
            b.transform({});
            if (p.tailMm>0) b.color(coat).transform(mat4::translate({-L*.48f,cy,0})*mat4::rotateZ(1.75f))
                .cylinder({0,0,0},W*.15f,m(p.tailMm),8,true,W*.03f);
            b.transform({});
            out.body=b.upload(dev);
            // Leg: out along +Z from the hip, then down to the ground (a knee at half the reach).
            MeshBuilder l;
            const float r=std::max(m(p.legWidthMm),L*.02f)*.5f;
            l.color(dark).transform(mat4::rotateX(1.1f)).cylinder({0,0,0},r,leg*.6f,6,true,r*.8f);
            l.transform(mat4::translate({0,std::cos(1.1f)*leg*.6f,std::sin(1.1f)*leg*.6f})*mat4::rotateX(2.7f))
                .cylinder({0,0,0},r*.8f,leg*.75f,6,true,r*.4f);
            out.leg=l.upload(dev);
            break;
        }
    }
    out.built=true;
    return out;
}

// Draw one flyer, swimmer or crawler at its Motion, animated from its Critter and Pose.
inline void drawCritter(render::Renderer3D& r,const CritterMeshes& c,const Critter& k,const Motion& m,const Pose& p,float4 tint) {
    using render::mat4;
    if (!c.built) return;
    const float s=k.scale;
    const float pitch=k.niche==bodyplan::Niche::flyer && k.mode==Mode::takeoff ? .35f : 0.f;
    const mat4 root=mat4::translate({m.x,m.y,m.z})*mat4::rotateY(-m.heading)*mat4::scale({s,s,s})*mat4::rotateZ(pitch);
    switch (k.niche) {
        case bodyplan::Niche::flyer: {
            const float lift=k.mode==Mode::perched ? c.depth*.5f+c.length*.15f : 0.f;   // stand on short legs
            const mat4 body=root*mat4::translate({0,lift,0});
            r.drawMesh(c.body,body,tint);
            const int pairs=std::max(c.wingPairs,1);
            for (int pair=0;pair<pairs;++pair) {
                const float x=pairs>1 ? c.length*(pair ? -.12f : .12f) : c.length*.08f;
                for (float side:{-1.f,1.f}) {
                    // Folded along the body when perched, otherwise the wing angle of the beat.
                    const mat4 flip=side>0 ? mat4{} : mat4::rotateY(3.14159265f);   // mirror without flipping triangles
                    mat4 w;
                    if (k.wing<-.5f) w=mat4::translate({x-c.length*.1f,c.depth*.25f,side*c.width*.45f})*mat4::rotateY(-side*1.35f)*
                                       flip*mat4::scale({.5f,1,.55f});
                    else w=mat4::translate({x,c.depth*.2f,side*c.width*.4f})*mat4::rotateX(-side*k.wing)*flip;
                    r.drawMesh(c.wing,body*w,tint);
                }
            }
            break;
        }
        case bodyplan::Niche::swimmer: {
            const float beat=std::sin(6.2831853f*p.phase);
            const mat4 body=root*mat4::rotateY(beat*.08f);
            r.drawMesh(c.body,body,tint);
            r.drawMesh(c.fin,body*mat4::translate({-c.length*.48f,0,0})*mat4::rotateY(beat*.45f),tint);
            break;
        }
        default: {
            r.drawMesh(c.body,root,tint);
            const int pairs=std::max(c.legPairs,1);
            const float hipY=c.leg_*.4f;
            for (int i=0;i<pairs;++i) {
                const float x=pairs>1 ? c.length*(.3f-.6f*float(i)/float(pairs-1)) : 0.f;
                for (float side:{-1.f,1.f}) {
                    // Alternating tripods: neighbours and opposite legs swing in antiphase.
                    const float ph=p.phase+((i+(side>0 ? 1 : 0))%2 ? .5f : 0.f);
                    const float swing=p.walking ? .45f*std::sin(6.2831853f*ph) : 0.f;
                    const mat4 flip=side>0 ? mat4{} : mat4::rotateY(3.14159265f);
                    const mat4 leg=mat4::translate({x,hipY,side*c.width*.4f})*mat4::rotateY(swing)*flip;
                    r.drawMesh(c.leg,root*leg,tint);
                }
            }
            break;
        }
    }
}
} // namespace aiverse::genesis::scene

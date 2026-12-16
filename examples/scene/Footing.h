#pragma once
// GPU-TWIN: exempt — sparse presentation adapter for close CPU poses only.
// Baked crowd draws and the living world's movement do not depend on these poses.
#include "Creatures.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::scene::footing {
using render::float3;
using render::mat4;
using Matrices=std::vector<mat4>;
using Height=std::function<float(float,float)>;

inline float3 point(const Matrices& w,int node) { return w[node].transformPoint({}); }

struct Leg {
    int a,b,c,tip;
    float restY,height;
    float3 bend,rest;
    std::array<float3,9> sole{};
    bool hasSole=false;
};
struct Rig {
    std::array<Leg,4> legs{};
    bool ready=false;
};

// The two exporters skin the bottom of each foot rigidly to its tip.
// Keep a small lower hull in joint space before GPU upload discards the CPU mesh.
// A rig without rigid sole vertices retains the joint-only fallback.
inline void soles(const render::Model& m,Rig& rig) {
    constexpr float slopes[][2]={{0,0},{.4f,0},{-.4f,0},{0,.4f},{0,-.4f},
                                 {.28f,.28f},{.28f,-.28f},{-.28f,.28f},{-.28f,-.28f}};
    std::array<std::array<float,9>,4> scores;
    for (auto& row:scores) row.fill(1e30f);
    for (const auto& node:m.nodes) if (node.skin>=0 && node.mesh>=0) {
        const auto& skin=m.skins[node.skin];
        for (const auto& prim:m.meshes[node.mesh].primitives) {
            if (prim.jointPalette.empty()) continue;
            for (unsigned j=0;j<prim.indexCount;++j) {
                const auto& v=m.vertices[m.indices[prim.firstIndex+j]];
                if (v.weights[0]!=255 || v.joints[0]>=prim.jointPalette.size()) continue;
                const auto joint=prim.jointPalette[v.joints[0]];
                if (joint>=skin.joints.size() || joint>=skin.inverseBind.size()) continue;
                for (int i=0;i<4;++i) {
                    auto& leg=rig.legs[i];
                    if (skin.joints[joint]!=leg.tip || v.pos.y>leg.restY+.10f*leg.height) continue;
                    for (int s=0;s<9;++s) {
                        const float score=v.pos.y+slopes[s][0]*v.pos.x+slopes[s][1]*v.pos.z;
                        if (score>=scores[i][s]) continue;
                        scores[i][s]=score;
                        leg.sole[s]=skin.inverseBind[joint].transformPoint(v.pos);
                        leg.hasSole=true;
                    }
                }
            }
        }
    }
}

// Trace one fixed material point for slip, minimum clearance over the probes for height.
inline float3 contactPoint(const Leg& leg,const mat4& tip,const Height& ground) {
    auto p=tip.transformPoint(leg.sole[0]);
    float gap=1e30f;
    for (auto v:leg.sole) {
        const auto q=tip.transformPoint(v);
        gap=std::min(gap,q.y-ground(q.x,q.z));
    }
    return {p.x,gap,p.z};
}

inline bool supported(const BakedBody& b,int clip) {
    if (clip<0) return false;
    if (clip==b.idle || clip==b.walk) return true;
    for (const auto& gait:b.anim.gaits) if (gait.clip==clip) return true;
    for (const auto& link:b.anim.links) if (link.clip==clip) return true;
    return false;
}

// Both exporters produce single, unbranched chains. The native four joints
// bend at the last two links. In world.py the last two links track hoof roll,
// so solve the upper pair and retain the sampled orientation below it.
inline Rig inspect(const BakedBody& body) {
    Rig rig;
    if (body.walk<0) return {};
    const auto& m=*body.model;
    auto roots=body.legNodes;
    const bool native=body.heading!=0;
    if (!native) {
        for (int i=0;i<int(m.nodes.size());++i) {
            const auto& name=m.nodes[i].name;
            if (name.ends_with("_hip") || name.ends_with("_shoulder")) roots.push_back(i);
        }
    }
    if (roots.size()!=4) return {};
    render::Pose pose;
    Matrices w;
    render::bindPose(m,pose);
    render::worldMatrices(m,pose,w);
    for (int i=0;i<4;++i) {
        int chain[5]{};
        int n=roots[i];
        for (int j=0;j<(native?4:5);++j) {
            if (n<0 || n>=int(m.nodes.size())) return {};
            chain[j]=n;
            const auto& children=m.nodes[n].children;
            if (children.size()>1) return {};
            n=children.empty() ? -1 : children.front();
        }
        if (n!=-1 || (!native && !m.nodes[chain[4]].name.ends_with("_hoof"))) return {};
        for (int j=0;j<i;++j) if (roots[j]==roots[i]) return {};
        auto& l=rig.legs[i];
        const int start=native?1:0;
        l.a=chain[start]; l.b=chain[start+1]; l.c=chain[start+2]; l.tip=chain[native?3:4];
        l.restY=point(w,l.tip).y;
        l.rest=mat4::rotateY(body.heading).transformPoint(point(w,l.tip)-float3{body.centreX,body.ground,body.centreZ});
        l.height=point(w,chain[0]).y-l.restY;
        const auto axis=normalize(point(w,l.c)-point(w,l.a));
        const auto upper=point(w,l.b)-point(w,l.a);
        const auto bend=upper-axis*dot(upper,axis);
        if (!(l.height>.001f && length(bend)>1e-5f)) return {};
        l.bend=normalize(bend);
    }
    soles(m,rig);
    rig.ready=true;
    return rig;
}

struct Contact {
    float3 anchor{},offset{};
    render::quat rotation{};
    bool planted=false, releasing=false;
};

// Signed curvature from successive scene transforms. A paused redraw must
// preserve the same arc. A stationary pivot or teleport has no usable stride.
struct Turn {
    float3 last{},forward{};
    float curvature=0;
    float update(const mat4& root,float height) {
        const auto p=root.transformPoint({});
        const float3 f{root.at(0,0),0,root.at(2,0)};
        const float distance=std::hypot(p.x-last.x,p.z-last.z);
        const bool straight=f.x==forward.x && f.z==forward.z;
        if (distance==0 && straight) return curvature;
        const float sine=forward.x*f.z-forward.z*f.x;
        const float cosine=dot(forward,f);
        curvature=!straight && distance>.0001f*height && distance<height && cosine>.7f
            ? std::atan2(sine,cosine)/distance : 0.f;
        forward=f;
        last=p;
        return curvature;
    }
};

// The inner foot follows a smaller radius. Project its forward excursion
// about mid-stance onto that arc, including the lateral motion of a long body.
// Shape the swing and where the foot lands, never drag a planted foot.
inline float3 landing(const Leg& leg,float3 tip,float bend) {
    const auto centre=leg.rest;
    if (bend*centre.z<=0) return {};
    const float s=tip.x-centre.x;
    const float theta=std::clamp(s*bend,-.55f,.55f);
    // The inside track travels (radius - half width) / radius of the
    // centre distance. Leave at least 35% for very tight turns.
    const float sn=std::sin(theta), half=std::sin(.5f*theta);
    const float arc=s*(1-std::min(.65f,bend*centre.z));
    const float sinc=std::abs(theta)<1e-4f ? 1.f : sn/theta;
    const float dx=arc*sinc-s;
    const float dz=centre.x*sn+(std::abs(theta)<1e-4f ? 0.f : arc*2*half*half/theta);
    // Keep the foot on its side and reserve reach for terrain correction.
    const float width=std::abs(centre.z);
    const float3 offset{dx,0,std::clamp(dz,-.8f*width,.8f*width)};
    return offset*std::min(1.f,.30f*leg.height/std::max(length(offset),1.e-6f));
}

struct Stride {
    Turn turn;
    std::array<Contact,4> feet{};
    std::uint64_t frame=0;
};

inline mat4 placement(const BakedBody& b,const mat4& root,float scale) {
    return root*mat4::scale({scale,scale,scale})*mat4::rotateY(b.heading)*
           mat4::translate({-b.centreX,-b.ground,-b.centreZ});
}

inline float smooth(float u) {
    u=std::clamp(u,0.f,1.f);
    return u*u*(3-2*u);
}

// Interpolate the actual two triangles of each metre square in Land's near ring.
template<class H> float surface(const H& h,float x,float z) {
    const float i=std::floor(x), j=std::floor(z), u=x-i, v=z-j;
    if (u+v<=1) return (1-u-v)*h(i,j)+u*h(i+1,j)+v*h(i,j+1);
    return (u+v-1)*h(i+1,j+1)+(1-u)*h(i,j+1)+(1-v)*h(i+1,j);
}

// Measure in the world frame. Fade the correction, including pitch and roll,
// over the last quarter of the LOD threshold before the switch to baked poses.
inline mat4 plant(const BakedBody& b,const Rig& rig,Stride& state,const Height& ground,
                  const mat4& root,float scale,float weight,render::Pose& pose,Matrices& w,bool adaptive=true) {
    if (!rig.ready || !ground || weight<=0 || !(scale>0)) return root;
    render::worldMatrices(*b.model,pose,w);
    const auto p=root.transformPoint({});
    const float span=std::max(.1f,rig.legs[0].height*scale*.65f);
    const float dx=ground(p.x+span,p.z)-ground(p.x-span,p.z);
    const float dz=ground(p.x,p.z+span)-ground(p.x,p.z-span);
    const float slope=std::hypot(dx,dz);
    const float angle=std::min(.55f,std::atan2(slope,2*span))*weight;
    const mat4 tilted=mat4::translate(p)*mat4::rotate(render::quat::axisAngle({-dz,0,dx},angle))*
                      mat4::translate(p*(-1.f))*root;
    const auto model=placement(b,tilted,scale);
    const float curvature=adaptive ? state.turn.update(root,rig.legs[0].height*scale)*scale : 0.f;
    const auto local=placement(b,mat4{},1);
    std::array<float3,4> targets;
    std::array<render::quat,4> turns{};
    float drop=0;
    for (int i=0;i<4;++i) {
        const auto& l=rig.legs[i];
        auto& foot=state.feet[i];
        const auto tip=point(w,l.tip);
        const auto raw=model.transformPoint(tip);
        const float h=l.height*scale;
        const auto step=landing(l,local.transformPoint(tip),curvature);
        auto shift=tilted.transformDir(step*scale);
        shift.y=0;
        const float lift=std::max(0.f,tip.y-l.restY)*scale;
        // Only a supported foot owns an anchor. Bound the reach on a turn or
        // teleport. Release the last correction through the rising swing.
        const auto sampled=render::rotationOf(model*w[l.tip]);
        if (lift<=.004f*h) {
            if (!foot.planted || length(raw-foot.anchor)>h) {
                foot.anchor=raw+shift;
                foot.rotation=sampled;
            }
            foot.planted=true;
            foot.releasing=true;
            foot.offset=foot.anchor-raw;
            foot.offset.y=0;
            const float distance=length(foot.offset);
            if (distance>.32f*h) {
                foot.offset=foot.offset*(.32f*h/distance);
                foot.anchor=raw+foot.offset;
                foot.offset=foot.anchor-raw;   // identical rounding when the same frame is drawn again
            }
        } else {
            foot.planted=false;
            if (lift>=.06f*h) { foot.offset={}; foot.releasing=false; }
        }
        const float lock=foot.releasing ? weight*(1-smooth((lift/h-.004f)/.056f)) : 0.f;
        auto goal=raw+foot.offset*lock+shift*(weight-lock);
        float y=ground(goal.x,goal.z)+(l.restY-b.ground)*scale+lift;
        if (l.hasSole) {
            // Hold the foot's world orientation through stance. Limit twist to
            // 30 degrees on a tight turn and blend it out during toe-off.
            const float twist=2*std::acos(std::min(1.f,std::abs(dot(sampled,foot.rotation))));
            const auto rotation=slerp(sampled,foot.rotation,lock*std::min(1.f,.524f/std::max(twist,1.e-6f)));
            turns[i]=render::quat{-sampled.x,-sampled.y,-sampled.z,sampled.w}*rotation;
            y=-1e30f;
            for (auto local:l.sole) {
                const auto r=rotation.rotate(local)*scale;
                y=std::max(y,ground(goal.x+r.x,goal.z+r.z)-r.y+lift);
            }
        }
        goal.y+=weight*std::clamp(y-raw.y,-.25f*h,.25f*h);
        targets[i]=goal;
        // Lower the shared root just enough to avoid stretching a planted leg.
        const auto a=point(w,l.a), knee=point(w,l.b), c=point(w,l.c);
        const float reach=(length(a-knee)+length(c-knee))*scale;
        const auto d=model.transformPoint(a)-model.transformPoint(c)+raw-goal;
        const float down=std::sqrt(std::max(0.f,reach*reach-d.x*d.x-d.z*d.z));
        drop=std::max(drop,std::min(d.y-down,.12f*h*weight));
    }
    const auto result=mat4::translate({0,-drop,0})*tilted;
    const auto toLocal=placement(b,result,scale).inverse();
    for (int i=0;i<4;++i) {
        const auto& l=rig.legs[i];
        const auto delta=toLocal.transformPoint(targets[i])-point(w,l.tip);
        if (length(delta)<1e-6f) continue;
        const auto a=point(w,l.a), c=point(w,l.c);
        const auto axis=normalize(c-a), upper=point(w,l.b)-a;
        auto bend=upper-axis*dot(axis,upper);
        if (length(bend)<1e-4f) bend=l.bend;
        const auto orientation=render::rotationOf(w[l.c]);
        render::solveTwoBoneIK(*b.model,pose,w,l.a,l.b,l.c,c+delta,a+normalize(bend));
        const auto q=render::rotationOf(w[l.b]);
        pose[l.c].r=render::qnormalize(render::quat{-q.x,-q.y,-q.z,q.w}*orientation);
    }
    for (int i=0;i<4;++i) {
        auto& rotation=pose[rig.legs[i].tip].r;
        rotation=qnormalize(rotation*turns[i]);
    }
    // drawPosed refreshes all descendants after the orientation restores.
    return result;
}
} // namespace aiverse::genesis::scene::footing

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
    static constexpr int baseProbes=9,probes=25;
    std::array<float3,probes> sole{};
    int baseCount=0,count=0;
    bool hasSole=false;
};
// Walking legs of one body: a pair up to four pairs.
constexpr int kMaxLegs=8;
struct Legs {
    std::array<Leg,kMaxLegs> all{};
    int count=0;
    Leg& operator[](std::size_t i) { return all[i]; }
    const Leg& operator[](std::size_t i) const { return all[i]; }
    Leg* begin() { return all.data(); }
    Leg* end() { return all.data()+count; }
    const Leg* begin() const { return all.data(); }
    const Leg* end() const { return all.data()+count; }
};
struct Rig {
    Legs legs;
    float maxRoll=.23f;
    int walkToTrot=-1;
    bool ready=false;
};

// The two exporters skin the bottom of each foot rigidly to its tip.
// Keep a small lower hull in joint space before GPU upload discards the CPU mesh.
// A rig without rigid sole vertices retains the joint-only fallback.
inline void soles(const render::Model& m,Rig& rig) {
    constexpr float slopes[][2]={{0,0},{.4f,0},{-.4f,0},{0,.4f},{0,-.4f},
                                 {.28f,.28f},{.28f,-.28f},{-.28f,.28f},{-.28f,-.28f},
                                 {.18f,0},{-.18f,0},{0,.18f},{0,-.18f},
                                 {.13f,.13f},{.13f,-.13f},{-.13f,.13f},{-.13f,-.13f},
                                 {.70f,0},{-.70f,0},{0,.70f},{0,-.70f},
                                 {.50f,.50f},{.50f,-.50f},{-.50f,.50f},{-.50f,-.50f}};
    static_assert(std::size(slopes)==Leg::probes);
    std::array<std::array<float,Leg::probes>,kMaxLegs> scores;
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
                for (int i=0;i<rig.legs.count;++i) {
                    auto& leg=rig.legs[i];
                    if (skin.joints[joint]!=leg.tip || v.pos.y>leg.restY+.10f*leg.height) continue;
                    for (int s=0;s<Leg::probes;++s) {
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
    // Many directions select the same vertex. Compact once at load time,
    // before each probe would incur several terrain height samples per pose.
    for (auto& l:rig.legs) if (l.hasSole) {
        for (int j=0;j<Leg::probes;++j) {
            const auto v=l.sole[j];
            bool known=false;
            for (int i=0;i<l.count;++i)
                if (length(v-l.sole[i])<1.e-6f) { known=true; break; }
            if (!known) l.sole[l.count++]=v;
            if (j+1==Leg::baseProbes) l.baseCount=l.count;
        }
    }
}

// Trace one fixed material point for slip, minimum clearance over the probes for height.
inline float3 contactPoint(const Leg& leg,const mat4& tip,const Height& ground) {
    auto p=tip.transformPoint(leg.sole[0]);
    float gap=1e30f;
    for (int i=0;i<leg.count;++i) {
        const auto q=tip.transformPoint(leg.sole[i]);
        gap=std::min(gap,q.y-ground(q.x,q.z));
    }
    return {p.x,gap,p.z};
}

inline bool supported(const BakedBody& b,int clip) {
    if (clip<0) return false;
    if (clip==b.idle || clip==b.walk || clip==b.anim.climb) return true;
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
    if (roots.size()<2 || roots.size()>kMaxLegs || roots.size()%2) return {};
    rig.legs.count=int(roots.size());
    render::Pose pose;
    Matrices w;
    render::bindPose(m,pose);
    render::worldMatrices(m,pose,w);
    for (int i=0;i<rig.legs.count;++i) {
        int chain[5]{};
        int n=roots[i], links=0;
        // A native leg has four joints, five when the hip stands off the body on a stub of its own.
        for (int j=0;j<5 && !(native && j==4 && n<0);++j) {
            ++links;
            if (n<0 || n>=int(m.nodes.size())) return {};
            chain[j]=n;
            const auto& children=m.nodes[n].children;
            if (children.size()>1) return {};
            n=children.empty() ? -1 : children.front();
        }
        if (n!=-1 || (!native && !m.nodes[chain[4]].name.ends_with("_hoof"))) return {};
        for (int j=0;j<i;++j) if (roots[j]==roots[i]) return {};
        auto& l=rig.legs[i];
        const int start=native ? links-3 : 0;
        l.a=chain[start]; l.b=chain[start+1]; l.c=chain[start+2]; l.tip=chain[links-1];
        l.restY=point(w,l.tip).y;
        l.rest=mat4::rotateY(body.heading).transformPoint(point(w,l.tip)-float3{body.centreX,body.ground,body.centreZ});
        l.height=point(w,chain[0]).y-l.restY;
        // A wide stance raises the outside hip faster. Keep the extra
        // vertical travel below 7% of leg height even on a tight turn.
        rig.maxRoll=std::min(rig.maxRoll,.07f*l.height/std::max(.001f,std::abs(l.rest.z)));
        const auto axis=normalize(point(w,l.c)-point(w,l.a));
        const auto upper=point(w,l.b)-point(w,l.a);
        auto bend=upper-axis*dot(upper,axis);
        // A leg drawn straight bends up and away from the body.
        if (length(bend)<=1e-5f) {
            const float3 out{0,1,l.rest.z<0 ? -1.f : 1.f};
            const auto side=mat4::rotateY(-body.heading).transformDir(out);
            bend=side-axis*dot(side,axis);
        }
        if (!(l.height>.001f && length(bend)>1e-5f)) return {};
        l.bend=normalize(bend);
    }
    for (const auto& link:body.anim.links) {
        const auto& g=body.anim.gaits;
        if (std::size_t(link.from)<g.size() && std::size_t(link.to)<g.size() &&
            g[link.from].clip==body.walk && g[link.to].name=="Trot") rig.walkToTrot=link.clip;
    }
    soles(m,rig);
    rig.ready=true;
    return rig;
}

// Speed (m/s, scale 1) at which the feet on the ground travel back under the body in a clip. It
// can be half what the body's proportions suggest where the legs do not reach a full stride.
inline float stanceSpeed(const BakedBody& b,const Rig& rig,int clip) {
    if (!rig.ready || clip<0) return 0;
    constexpr int samples=48;
    const float duration=b.anim.duration(clip);
    std::vector<float> steps;
    std::array<float3,kMaxLegs> last{};
    std::array<bool,kMaxLegs> down{};
    render::Pose pose;
    Matrices w;
    for (int k=0;k<samples;++k) {
        genesis::animate::Sample at;
        at.clipA=clip;
        at.timeA=duration*float(k)/samples;
        poseBody(b,at,pose);
        render::worldMatrices(*b.model,pose,w);
        for (int i=0;i<rig.legs.count;++i) {
            const auto& l=rig.legs[i];
            const auto tip=point(w,l.tip);
            const bool contact=tip.y-l.restY<=.004f*l.height;
            if (contact && down[i]) steps.push_back(std::hypot(tip.x-last[i].x,tip.z-last[i].z));
            last[i]=tip;
            down[i]=contact;
        }
    }
    if (steps.empty() || !(duration>0)) return 0;
    std::nth_element(steps.begin(),steps.begin()+steps.size()/2,steps.end());
    return steps[steps.size()/2]*samples/duration;
}
// The Climb clip plays at the pace its own feet keep.
inline void fitClimb(BakedBody& b,const Rig& rig) {
    if (const float v=stanceSpeed(b,rig,b.anim.climb); v>0) b.anim.climbSpeed=v;
}

struct Contact {
    float3 anchor{},offset{};
    render::quat rotation{};
    bool planted=false, releasing=false;
    float transfer=0;
    float3 last{},lead{};
};

struct Motion {
    float speed=0,dt=0,gravityG=1;
    bool outer=true,lean=true,walk=false,conform=false,diagonal=false,transition=false;
    bool climbing=false;   // the Climb clip: the body follows slopes far steeper than a walk takes
    // Capture the last small settling motion at touchdown.
    float contact() const { return transition ? .009f : .004f; }
    void support(const BakedBody& b,const Rig& rig,const genesis::animate::Sample& a,bool recovery,bool terrain) {
        conform=terrain;
        transition=terrain && rig.walkToTrot>=0 && a.clipA==rig.walkToTrot;
        walk=recovery && rig.legs.count==4 && a.clipB<0 && (a.clipA==b.walk || transition);
        diagonal=transition && a.timeA>=b.anim.duration(b.walk);
    }
};

// Signed curvature from successive scene transforms. A paused redraw must
// preserve the same arc. A stationary pivot or teleport has no usable stride.
struct Turn {
    float3 last{},forward{};
    float curvature=0,bank=0,applied=0;
    float update(const mat4& root,float height) {
        const auto p=root.transformPoint({});
        const float3 f{root.at(0,0),0,root.at(2,0)};
        const float distance=std::hypot(p.x-last.x,p.z-last.z);
        const bool straight=f.x==forward.x && f.z==forward.z;
        if (distance==0 && straight) return curvature;
        const float sine=forward.x*f.z-forward.z*f.x;
        const float cosine=dot(forward,f);
        if (distance>=height || cosine<=.7f) bank=0;
        curvature=!straight && distance>.0001f*height && distance<height && cosine>.7f
            ? std::atan2(sine,cosine)/distance : 0.f;
        forward=f;
        last=p;
        return curvature;
    }
    // Lateral acceleration is v² / radius. Blend the gravity-relative
    // balance angle so a change of heading does not snap the torso upright.
    float roll(const Motion& motion,float limit) {
        if (!motion.lean) return bank=0;
        if (motion.dt<=0) return bank;
        const float lateral=curvature*motion.speed*motion.speed;
        const float target=std::clamp(.45f*std::atan2(lateral,9.81f*std::max(.1f,motion.gravityG)),-limit,limit);
        bank+=(target-bank)*(1.f-std::exp(-motion.dt/.11f));
        return bank;
    }
};

// The outer foot follows a larger radius. Project each foot's forward excursion
// about mid-stance onto that arc, including the lateral motion of a long body.
// Shape the swing and where the foot lands, never drag a planted foot.
inline float3 landing(const Leg& leg,float3 tip,float bend,bool outer=true) {
    const auto centre=leg.rest;
    if (bend==0 || (!outer && bend*centre.z<0)) return {};
    const float s=tip.x-centre.x;
    const float theta=std::clamp(s*bend,-.55f,.55f);
    // Scale by (radius +/- half width) / radius. Leave at least 35%
    // inside and limit extension outside to reserve reach for the slope.
    const float sn=std::sin(theta), half=std::sin(.5f*theta);
    const float arc=s*(1-std::clamp(bend*centre.z,-.45f,.65f));
    const float sinc=std::abs(theta)<1e-4f ? 1.f : sn/theta;
    const float dx=arc*sinc-s;
    const float dz=centre.x*sn+(std::abs(theta)<1e-4f ? 0.f : arc*2*half*half/theta);
    // Keep the foot on its side and reserve reach for terrain correction.
    const float width=std::abs(centre.z);
    const float3 offset{dx,0,std::clamp(dz,-.8f*width,.8f*width)};
    const float reserve=centre.z*bend<0 ? .14f : .30f;
    return offset*std::min(1.f,reserve*leg.height/std::max(length(offset),1.e-6f));
}

struct Stride {
    Turn turn;
    std::array<Contact,kMaxLegs> feet{};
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

// Estimate which anchor will hit the travel limit first. During the
// walk cycle keep two other supports. During the shift to diagonal
// support allow one transfer from a pair, never from a lone foot.
inline int recoveryLeg(const Rig& rig,Stride& state,const mat4& model,const Matrices& w,
                       Motion motion,float scale,float duration) {
    int supports=0,next=-1;
    bool busy=false;
    float urgency=0;
    // Look ahead by one and a half transfers: another foot may have to finish first.
    if (!motion.walk || motion.dt<=0 || motion.dt>=duration*.95f) return -1;
    for (int i=0;i<rig.legs.count;++i) {
        const auto& l=rig.legs[i];
        const float h=l.height*scale;
        const auto tip=point(w,l.tip), raw=model.transformPoint(tip);
        auto& foot=state.feet[i];
        const auto drift=raw-foot.last;
        if (foot.transfer>0 && foot.transfer+motion.dt/duration<.95f) { busy=true; continue; }
        if (tip.y>l.restY+motion.contact()*l.height) continue;
        ++supports;
        const auto d=raw-foot.anchor;
        const float dist=std::hypot(d.x,d.z);
        if (!foot.planted || dist>=h || dist<.10f*h || d.x*drift.x+d.z*drift.z<=0) continue;
        const float rate=(d.x*drift.x+d.z*drift.z)/(dist*motion.dt);
        const float risk=(dist+rate*duration*1.5f)/h;
        if (risk>.30f && risk>urgency) { urgency=risk; next=i; }
    }
    return supports>=(motion.diagonal ? 2 : 3) && !busy ? next : -1;
}

// Fit a plane through the rest positions of the feet in the terrain frame.
// Limit height at ledges and fall back to the central gradient for a
// degenerate footprint or a control capture.
inline mat4 terrainFrame(const Rig& rig,const Height& ground,const mat4& root,float scale,float weight,bool conform,float limit=.55f) {
    const auto p=root.transformPoint({});
    const float h=rig.legs[0].height*scale;
    float dx=0,dz=0,rise=0,base=1;
    if (conform) {
        float3 samples[kMaxLegs],mean{};
        for (int i=0;i<rig.legs.count;++i) {
            auto& v=samples[i];
            v=root.transformDir(rig.legs[i].rest*scale);
            v.y=ground(p.x+v.x,p.z+v.z)-p.y;
            mean=mean+v*(1.f/float(rig.legs.count));
        }
        float xx=0,xz=0,zz=0,xy=0,zy=0;
        for (int i=0;i<rig.legs.count;++i) {
            const auto v=samples[i]-mean;
            xx+=v.x*v.x; zz+=v.z*v.z; xz+=v.x*v.z;
            xy+=v.x*v.y; zy+=v.z*v.y;
        }
        const float det=xx*zz-xz*xz;
        if (det>1.e-5f*xx*zz) {
            dx=(xy*zz-zy*xz)/det;
            dz=(zy*xx-xy*xz)/det;
            rise=std::clamp(mean.y-dx*mean.x-dz*mean.z,-.22f*h,.22f*h)*weight;
        } else conform=false;
    }
    if (!conform) {
        const float span=std::max(.1f,h*.65f);
        base=2*span;
        dx=ground(p.x+span,p.z)-ground(p.x-span,p.z);
        dz=ground(p.x,p.z+span)-ground(p.x,p.z-span);
    }
    // Two legs balance over the feet: the body leans into a slope only a little.
    if (rig.legs.count==2 && limit<1) weight*=.3f;
    const float angle=std::min(limit,std::atan2(std::hypot(dx,dz),base))*weight;
    return mat4::translate(p+float3{0,rise,0})*mat4::rotate(render::quat::axisAngle({-dz,0,dx},angle))*
           mat4::translate(p*(-1.f))*root;
}

// Measure in the world frame. Fade the correction, including pitch and roll,
// over the last quarter of the LOD threshold before the switch to baked poses.
inline mat4 plant(const BakedBody& b,const Rig& rig,Stride& state,const Height& ground,
                  const mat4& root,float scale,float weight,render::Pose& pose,Matrices& w,bool adaptive=true,Motion motion={}) {
    if (!rig.ready || !ground || weight<=0 || !(scale>0)) return root;
    render::worldMatrices(*b.model,pose,w);
    const auto tilted=terrainFrame(rig,ground,root,scale,weight,motion.conform,motion.climbing ? 1.2f : .55f);
    const float height=rig.legs[0].height*scale;
    const float curvature=state.turn.update(root,height)*scale;
    const float roll=weight*state.turn.roll(motion,rig.maxRoll);
    // Keep the track on the terrain independent of the roll. Rotate the
    // body around its local forward axis, then solve back to the same soles.
    state.turn.applied=roll;
    const auto banked=roll==0 ? tilted : tilted*mat4::translate({0,height,0})*
                      mat4::rotateX(roll)*mat4::translate({0,-height,0});
    const auto model=placement(b,tilted,scale);
    const auto body=roll==0 ? model : placement(b,banked,scale);
    const float sinRoll=std::sin(roll);
    // At a shuffle the clip runs at least at half rate. Reserve anchor
    // travel for a change of heading during the long stance. Match the
    // size-dependent gait speed used by Animator::choose.
    const float walk=b.speed*std::sqrt(std::max(scale,.001f));
    const float extension=smooth(motion.speed/std::max(.001f,walk));
    const auto local=placement(b,mat4{},1);
    std::array<float3,kMaxLegs> targets;
    std::array<render::quat,kMaxLegs> turns{};
    float drop=0;
    const float duration=std::clamp(.10f*b.cycle*std::sqrt(scale),.05f,.085f);
    const int next=recoveryLeg(rig,state,model,w,motion,scale,duration);
    for (int i=0;i<rig.legs.count;++i) {
        const auto& l=rig.legs[i];
        auto& foot=state.feet[i];
        const auto tip=point(w,l.tip);
        const auto raw=model.transformPoint(tip);
        const float h=l.height*scale;
        auto step=adaptive ? landing(l,local.transformPoint(tip),curvature,motion.outer) : float3{};
        if (curvature*l.rest.z<0) step=step*extension;
        auto shift=tilted.transformDir(step*scale);
        shift.y=0;
        float lift=std::max(0.f,tip.y-l.restY)*scale;
        // Only a supported foot owns an anchor. Bound the reach on a turn or
        // teleport. Release the last correction through the rising swing.
        const auto sampled=render::rotationOf(model*w[l.tip]);
        if (foot.transfer>0 && length(raw-foot.anchor)>h) foot.transfer=0;
        // Carry the foot ahead of its old anchor. The next frame may
        // already be turning the other way, so keep the launch direction.
        if (i==next && std::abs(curvature)*l.height>.01f) {
            foot.transfer=motion.dt/duration;
            foot.lead=raw-foot.anchor;
            foot.lead.y=0;
            foot.lead=normalize(foot.lead)*(.14f*h);
        } else if (foot.transfer>0 && motion.dt>0) {
            foot.transfer+=motion.dt/duration;
            if (foot.transfer>=.95f) {
                foot.transfer=0;
                // The walk clip may already be in swing. In that case
                // resume its arc, including on paused redraws.
                if (lift<=motion.contact()*h) shift=foot.lead;
            }
        }
        if (foot.transfer>0) {
            foot.planted=false;
            foot.releasing=false;
            const float u=foot.transfer;
            const auto prior=foot.anchor-raw;
            shift=prior+(foot.lead-prior)*smooth(u);
            shift.y=0;
            lift=std::max(lift,.08f*h*4*u*(1-u));
        } else if (lift<=motion.contact()*h) {
            if (!foot.planted || length(raw-foot.anchor)>h) {
                foot.anchor=raw+shift;
                foot.rotation=sampled;
            }
            foot.planted=true;
            foot.releasing=true;
            foot.offset=foot.anchor-raw;
            foot.offset.y=0;
            const float distance=length(foot.offset);
            // Re-clamping a rounded world anchor on paused redraws can
            // walk it by a few ULPs even when the input pose is identical.
            const bool repeat=motion.dt<=0 && raw.x==foot.last.x && raw.z==foot.last.z;
            if (distance>.32f*h && !repeat) {
                foot.offset=foot.offset*(.32f*h/distance);
                foot.anchor=raw+foot.offset;
                foot.offset=foot.anchor-raw;   // identical rounding when the same frame is drawn again
            }
        } else {
            foot.planted=false;
            if (lift>=.06f*h || (motion.conform && length(raw-foot.anchor)>h)) {
                foot.offset={};
                foot.releasing=false;
            } else if (motion.conform && foot.releasing) {
                // Release around the last ground position, not a moving joint.
                foot.offset=foot.anchor-raw;
                foot.offset.y=0;
                foot.offset=foot.offset*std::min(1.f,.32f*h/std::max(1.e-6f,length(foot.offset)));
            }
        }
        foot.last=raw;
        if (motion.conform && foot.planted) lift=0;
        const float lock=foot.releasing ? weight*(1-smooth((lift/h-motion.contact())/(.06f-motion.contact()))) : 0.f;
        auto goal=raw+foot.offset*lock+shift*(weight-lock);
        float y=ground(goal.x,goal.z)+(l.restY-b.ground)*scale+lift;
        if (l.hasSole) {
            // The clip rolls the foot with the leg, by up to 95 degrees over
            // a walking stance in a turn. A held sole must outlast that roll,
            // or it starts to turn on the ground before the foot lifts.
            const float twist=2*std::acos(std::min(1.f,std::abs(dot(sampled,foot.rotation))));
            const float twistLimit=motion.walk ? 1.8f : 1.05f;
            const auto rotation=slerp(sampled,foot.rotation,lock*std::min(1.f,twistLimit/std::max(twist,1.e-6f)));
            const auto rolled=roll==0 ? sampled : render::rotationOf(body*w[l.tip]);
            turns[i]=render::quat{-rolled.x,-rolled.y,-rolled.z,rolled.w}*rotation;
            y=-1e30f;
            for (int j=0;j<(motion.conform ? l.count : l.baseCount);++j) {
                const auto local=l.sole[j];
                const auto r=rotation.rotate(local)*scale;
                y=std::max(y,ground(goal.x+r.x,goal.z+r.z)-r.y+lift);
            }
        }
        const float travel=motion.conform ? .42f*h : .25f*h;
        goal.y+=weight*std::clamp(y-raw.y,-travel,travel);
        targets[i]=goal;
        // Lower the shared root just enough to avoid stretching a planted leg.
        const auto a=point(w,l.a), knee=point(w,l.b), c=point(w,l.c);
        const float reach=(length(a-knee)+length(c-knee))*scale;
        const auto d=body.transformPoint(a)-body.transformPoint(c)+body.transformPoint(tip)-goal;
        const float down=std::sqrt(std::max(0.f,reach*reach-d.x*d.x-d.z*d.z));
        // Allow the outside hip to rise by at most 7% of leg height.
        // Settle the torso only if a leg needs this extra clearance.
        const float rise=std::max(0.f,-sinRoll*l.rest.z*scale);
        drop=std::max(drop,std::min(d.y-down,(motion.conform ? .22f : .12f)*h*weight+rise));
    }
    const auto result=mat4::translate({0,-drop,0})*banked;
    const auto toLocal=placement(b,result,scale).inverse();
    for (int i=0;i<rig.legs.count;++i) {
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
    for (int i=0;i<rig.legs.count;++i) {
        auto& rotation=pose[rig.legs[i].tip].r;
        rotation=qnormalize(rotation*turns[i]);
    }
    // drawPosed refreshes all descendants after the orientation restores.
    return result;
}
} // namespace aiverse::genesis::scene::footing

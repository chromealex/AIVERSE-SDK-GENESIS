// Sample the exported clips and measure the final joint matrices, never IK targets.
#include "Slalom.h"
#include "Traverse.h"
using namespace aiverse;
using namespace genesis::scene;
using namespace footing;

namespace {
// The turns below last this many times the original 0.65 s and 0.4 s: their sharpest moment is the
// fastest turn the living world lets a body of this size make on Earth (Traverse.h, turnRate).
float pace(const BakedBody& b) {
    genesis::traverse::Body t;
    t.turnMilliRadS=genesis::traverse::turnLimit(1000,std::int64_t(std::lround(b.hip*1000)));
    return b.hip>0 ? std::max(1.f,3.93f/genesis::traverse::turnRate(t,1)) : 1.f;
}

struct Samples {
    float3 last{};
    double travel=0, gap=0;
    int pairs=0, frames=0;
    bool planted=false;
    void add(bool stance,float3 p,float error) {
        if (stance && planted) {
            travel+=std::hypot(p.x-last.x,p.z-last.z);
            ++pairs;
        }
        if (stance) { gap+=std::abs(error); ++frames; }
        last=p; planted=stance;
    }
};

// The Climb clip up a slope (`climb`), else Walk or Idle.
bool run(const BakedBody& b,const Rig& rig,float grade,float crossSlope,float scale,bool idle,bool climb=false) {
    const auto surfaceY=[=](float x,float z) { return x*grade+z*crossSlope; };
    // Climbing covers its clip's distance along the slope; root motion here is horizontal.
    const float rate=climb ? 1.f : .5f, along=std::cos(std::atan(grade));
    const float speed=climb ? b.anim.climbSpeed*along*scale : idle ? 0.f : b.speed*.34f*scale;
    const float dt=(climb ? b.anim.duration(b.anim.climb) : b.cycle)/(rate*48);
    Stride state;
    Samples before[kMaxLegs], after[kMaxLegs];
    footing::Motion motion;
    motion.climbing=climb;
    motion.conform=climb || rig.legs.count!=4;
    int lifts=0;
    for (int k=0;k<=192;++k) {
        const float x=k*speed*dt;
        const auto root=mat4::translate({x,surfaceY(x,0),0});
        genesis::animate::Sample sample;
        sample.clipA=climb ? b.anim.climb : idle ? b.idle : b.walk;
        sample.timeA=std::fmod(k*dt*rate,b.anim.duration(sample.clipA));
        render::Pose pose;
        poseBody(b,sample,pose);
        Matrices original,solved;
        render::worldMatrices(*b.model,pose,original);
        auto adjusted=plant(b,rig,state,surfaceY,root,scale,1,pose,solved,true,motion);
        render::worldMatrices(*b.model,pose,solved);
        for (int i=0;i<rig.legs.count;++i) {
            const auto& l=rig.legs[i];
            const auto tip=point(original,l.tip);
            const auto raw=placement(b,root,scale).transformPoint(tip);
            const auto final=placement(b,adjusted,scale).transformPoint(point(solved,l.tip));
            const float sole=(l.restY-b.ground)*scale;
            const bool contact=tip.y-l.restY<=.004f*l.height;
            auto clearance=[&](const mat4& model,const Matrices& w,float3 p) {
                if (!l.hasSole) return p.y-surfaceY(p.x,p.z)-sole;
                return contactPoint(l,model*w[l.tip],surfaceY).y;
            };
            before[i].add(contact,raw,clearance(placement(b,root,scale),original,raw));
            after[i].add(contact,final,clearance(placement(b,adjusted,scale),solved,final));
            if (!std::isfinite(length(final))) return false;
            if (tip.y-l.restY>.08f*l.height && final.y-surfaceY(final.x,final.z)-sole>.04f*l.height*scale) ++lifts;
            for (int n : {l.b,l.c}) {
                const int parent=b.model->nodes[n].parent;
                auto bone=[&](const Matrices& w){return length(point(w,n)-point(w,parent));};
                if (std::abs(bone(original)-bone(solved))>1.e-4f) return false;
            }
        }
    }
    double v0=0,v1=0,e0=0,e1=0;
    int count=0,pairs=0;
    for (int i=0;i<rig.legs.count;++i) {
        count+=before[i].frames; pairs+=before[i].pairs;
        v0+=before[i].travel; v1+=after[i].travel;
        e0+=before[i].gap; e1+=after[i].gap;
    }
    if (pairs<200) return false;
    std::printf("%s grade %+.2f/%+.2f n=%d slip %.3f -> %.3f mm/sample gap %.3f -> %.3f mm lifts %d\n",
                climb?"Climb":idle?"Idle":"Walk",grade,crossSlope,pairs,1000*v0/pairs,1000*v1/pairs,1000*e0/count,1000*e1/count,lifts);
    return (idle ? v1/pairs<1e-4 : lifts>20 && v1<v0*.25) && e1/count<.005*std::max(1.f,rig.legs[0].height*scale);
}
// LOD boundary, broken metadata, repeated paused draws and a jump between tiles.
bool boundaries(BakedBody& b,const Rig& rig) {
    const auto roots=b.legNodes;
    b.legNodes.assign(roots.size(),-1);
    const bool invalid=inspect(b).ready;
    b.legNodes=roots;
    if (invalid) return false;
    const auto height=[](float x,float z) { return x*z; };
    if (std::abs(surface(height,-.25f,.5f)+.25f)>1.e-6f ||
        std::abs(surface(height,.75f,.5f)-.25f)>1.e-6f) return false;
    const Height ground=[](float x,float z) { return .12f*x+.05f*z; };
    Stride state;
    auto sample=[&](Stride& track,float x,float weight) {
        const auto root=mat4::translate({x,ground(x,0),0})*mat4::rotateY(.7f);
        render::Pose pose;
        poseBody(b,{b.walk},pose);
        Matrices w;
        const auto result=plant(b,rig,track,ground,root,1,weight,pose,w);
        render::worldMatrices(*b.model,pose,w);
        std::array<float3,kMaxLegs> tips{};
        for (int i=0;i<rig.legs.count;++i)
            tips[i]=placement(b,result,1).transformPoint(point(w,rig.legs[i].tip));
        return tips;
    };
    sample(state,0,0);
    for (const auto& foot:state.feet) if (foot.planted) return false;
    const auto once=sample(state,0,1), twice=sample(state,0,1);
    Stride fresh;
    const auto moved=sample(state,10,1), clean=sample(fresh,10,1);
    for (int i=0;i<rig.legs.count;++i)
        if (!(length(once[i]-twice[i])<1.e-5f && length(moved[i]-clean[i])<1.e-5f)) return false;
    return true;
}

// Rebuild skinning from indexed LOD0 vertices, including mixed weights.
// Track the same piece of sole across frames, not whichever vertex is lowest now.
struct Sole {
    struct Vertex {
        render::float3 bind;
        std::array<int,4> joint{};
        std::array<float,4> weight{};
    };
    std::vector<Vertex> vertices;
    int marker=0;
    Samples stats[4];
    float penetration=0;

    float measure(int pass,const Matrices& palette,const mat4& model,const Height& ground,bool stance) {
        float gap=1.e6f;
        float3 tracked{};
        for (int i=0;i<int(vertices.size());++i) {
            const auto& v=vertices[i];
            float3 p{};
            for (int k=0;k<4;++k) if (v.weight[k])
                p=p+palette[v.joint[k]].transformPoint(v.bind)*v.weight[k];
            const auto q=model.transformPoint(p);
            if (i==marker) tracked=q;
            gap=std::min(gap,q.y-ground(q.x,q.z));
        }
        if (pass==1) penetration=std::max(penetration,-gap);
        stats[pass].add(stance,tracked,gap);
        return gap;
    }
};

using Soles=std::array<Sole,4>;
Soles collect(const render::Model& m,const Rig& rig) {
    Soles soles;
    if (m.skins.size()!=1) return {};
    const auto& skin=m.skins.front();
    std::vector<bool> used(m.vertices.size());
    for (const auto& node:m.nodes) if (node.skin==0 && node.mesh>=0)
        for (const auto& prim:m.meshes[node.mesh].primitives) {
            for (unsigned j=0;j<prim.indexCount;++j) {
                const auto ix=m.indices[prim.firstIndex+j];
                if (used[ix]) continue;
                used[ix]=true;
                const auto& v=m.vertices[ix];
                Sole::Vertex point{v.pos};
                int best=0;
                for (int k=0;k<4;++k) if (v.weights[k]) {
                    point.joint[k]=prim.jointPalette.at(v.joints[k]);
                    point.weight[k]=v.weights[k]/255.f;
                    if (v.weights[k]>v.weights[best]) best=k;
                }
                for (int i=0;i<4;++i) {
                    const auto& leg=rig.legs[i];
                    const int driver=skin.joints.at(point.joint[best]);
                    if ((driver!=leg.tip && driver!=m.nodes[leg.tip].parent) ||
                        v.pos.y>leg.restY+.10f*leg.height) continue;
                    auto& s=soles[i];
                    if (s.vertices.empty() || point.bind.y<s.vertices[s.marker].bind.y) s.marker=int(s.vertices.size());
                    s.vertices.push_back(point);
                }
            }
        }
    return soles;
}

// Both forward axes and a range of body scales. Use an arc that crosses
// the yaw wrap, then pause, reverse the turn, pivot and teleport.
bool bankChecks() {
    auto angle=[](float curvature,float speed,float gravity,int hz) {
        Turn turn;
        turn.curvature=curvature;
        for (int i=0;i<hz/2;++i) turn.roll({speed,1.f/hz,gravity},.23f);
        return turn.bank;
    };
    const float a=angle(1,2,1,60);
    if (!(a>angle(1,1,1,60) && a>angle(.5f,2,1,60) && a>angle(1,2,2,60))) return false;
    if (std::abs(a+angle(-1,2,1,60))>1.e-6f || std::abs(angle(1,2,1,30)-angle(1,2,1,120))>1.e-5f)
        return false;
    for (bool stop:{false,true}) {
        Turn turn;
        turn.curvature=1;
        const float peak=turn.roll({4,.2f},.12f);
        if (!(peak>0 && peak<=.12f) || turn.roll({4,0},.12f)!=peak) return false;
        if (!stop) turn.curvature=0;
        for (int i=0;i<60;++i) turn.roll({stop ? 0.f : 4.f,1.f/60},.12f);
        if (std::abs(turn.bank)>.0001f) return false;
    }
    Turn jump;
    jump.update(mat4{},1);
    jump.curvature=1;
    jump.roll({4,.1f},.23f);
    jump.update(mat4::translate({10,0,0}),1);
    return jump.bank==0 && jump.curvature==0;
}

bool arcChecks(const Rig& rig) {
    for (float scale:{.4f,1.f,2.f}) {
        Turn turn;
        auto move=[&](float x,float yaw) {
            return turn.update(mat4::translate({x*scale,0,0})*mat4::rotateY(-yaw),scale)*scale;
        };
        if (move(0,3.10f)!=0) return false;
        const float k=move(-.1f,3.20f);
        if (std::abs(k-1)>.001f || move(-.1f,3.20f)!=k) return false;
        if (std::abs(move(-.2f,3.10f)+1)>.001f) return false;
        if (move(-.2f,3.2f)!=0 || move(-5,3.3f)!=0 || move(-5.1f,3.3f)!=0) return false;
    }
    for (const auto& leg:rig.legs) {
        const float sign=leg.rest.z>0 ? 1.f : -1.f;
        for (float fraction:{-.3f,.3f}) {
            const float s=fraction*leg.height;
            const auto tip=leg.rest+float3{s,0,0};
            const auto offset=landing(leg,tip,sign);
            if (!(offset.x*s<0 && std::abs(offset.x)<std::abs(s) && offset.y==0)) return false;
            const auto longer=landing(leg,tip,-sign);
            if (!(longer.x*s>0 && longer.y==0 && length(longer)<=.141f*leg.height && (tip.z+longer.z)*sign>0)) return false;
            if (length(landing(leg,tip,-sign,false))!=0 || length(landing(leg,tip,0))!=0) return false;
            const auto tight=landing(leg,tip,sign*100.f);
            if (!(length(tight)<=.301f*leg.height && (tip.z+tight.z)*sign>0)) return false;
        }
    }
    return true;
}

struct Side {
    int pairs=0;
    double travel[3]{};
    double mean(int pass) const { return 1000*travel[pass]/std::max(1,pairs); }
};

bool corner(const BakedBody& b,const Rig& rig,Soles soles,int clip,float from,float to,bool transition,int direction) {
    for (const auto& s:soles) if (s.vertices.empty()) { std::puts("no sole vertices"); return false; }
    const auto& m=*b.model;
    const float slow=pace(b);
    const auto& skin=m.skins.front();
    const float duration=b.anim.duration(clip);
    const int frames=int(std::ceil((transition ? duration : 4*duration)*60));
    const float dt=(transition ? duration : 4*duration)/frames;
    const Height ground=[direction](float x,float z) { return .19f*x-.12f*direction*z; };
    Side inside,outside;
    render::Pose bind;
    Matrices rest;
    render::bindPose(m,bind);
    render::worldMatrices(m,bind,rest);
    const auto model=placement(b,mat4{},1);
    float x=0,z=0;
    Stride state,reference,fixed;
    float peak=0,prev=0,jump=0;
    int air=0;
    for (int k=0;k<=frames;++k) {
        const float u=float(k)/frames;
        const float t=k*dt-frames*dt*.5f;
        const float yaw=direction*1.57079633f*smooth(t/(.65f*slow)+.5f);
        const float speed=from+(to-from)*smooth((u-.25f)*2);
        if (k) { x+=speed*dt*std::cos(yaw); z+=speed*dt*std::sin(yaw); }
        const auto root=mat4::translate({x,ground(x,z),z})*mat4::rotateY(-yaw);
        render::Pose pose;
        genesis::animate::Sample a;
        a.clipA=clip;
        a.timeA=transition ? std::min(duration,k*dt) : std::fmod(k*dt,duration);
        poseBody(b,a,pose);
        Matrices raw,w,palette(skin.joints.size());
        render::worldMatrices(m,pose,raw);
        // Keep the existing IK, sole and reach limits in the control run.
        auto fixedPose=pose;
        Matrices straight;
        const auto fixedRoot=plant(b,rig,fixed,ground,root,1,1,fixedPose,straight,false);
        render::worldMatrices(m,fixedPose,straight);
        auto controlPose=pose;
        Matrices control;
        const auto oldRoot=plant(b,rig,reference,ground,root,1,1,controlPose,control,true,{speed,dt,1,false,false});
        render::worldMatrices(m,controlPose,control);
        const auto result=plant(b,rig,state,ground,root,1,1,pose,w,true,{speed,dt});
        const float lean=state.turn.applied;
        const float side=dot(normalize(result.transformDir({0,1,0})),normalize(oldRoot.transformDir({0,0,1})));
        if (std::abs(std::sin(lean)-side)>.0001f || lean*direction<-.0001f) return false;
        jump=std::max(jump,std::abs(lean-prev));
        prev=lean;
        peak=std::max(peak,lean*direction);
        render::worldMatrices(m,pose,w);
        bool support=false;
        for (const auto& leg:rig.legs) {
            for (int node:{leg.b,leg.c}) {
                const int parent=m.nodes[node].parent;
                auto bone=[&](const Matrices& s){ return length(point(s,node)-point(s,parent)); };
                if (std::abs(bone(raw)-bone(w))>1.e-4f) return false;
            }
        }
        const Matrices* samples[]={&raw,&w,&control,&straight};
        const mat4 roots[]={root,result,oldRoot,fixedRoot};
        for (int pass=0;pass<4;++pass) {
            const auto& matrices=*samples[pass];
            for (std::size_t j=0;j<palette.size();++j)
                palette[j]=render::modelSkinJointMatrix(skin,j,matrices);
            const auto placementM=placement(b,roots[pass],1);
            for (int i=0;i<4;++i) {
                const auto& leg=rig.legs[i];
                const bool stance=point(raw,leg.tip).y<=leg.restY+.004f*leg.height;
                support|=stance;
                auto& stats=soles[i].stats[pass];
                const auto prior=stats.travel;
                const bool pair=stats.planted && stance && std::abs(t-.5f*dt)<=.325f*slow;
                soles[i].measure(pass,palette,placementM,ground,stance);
                if (pair && pass!=0) {
                    const auto restTip=model.transformPoint(point(rest,leg.tip));
                    auto& side=direction*restTip.z>0 ? inside : outside;
                    // Fixed stride, inside only, then both arcs with bank.
                    side.travel[3-pass]+=stats.travel-prior;
                    if (pass==1) ++side.pairs;
                }
            }
        }
        if (!support) ++air;
    }
    int pairs=0, contacts=0;
    double slip[2]{},gap[2]{};
    float depth=0;
    for (const auto& s:soles) {
        pairs+=s.stats[0].pairs;
        contacts+=s.stats[0].frames;
        depth=std::max(depth,s.penetration);
        for (int p=0;p<2;++p) { slip[p]+=s.stats[p].travel; gap[p]+=s.stats[p].gap; }
    }
    std::printf("lean %.3f end %.3f jump %.3f\n",peak*57.29578f,state.turn.applied*57.29578f,jump*57.29578f);
    if (!(peak>.001f && peak<=rig.maxRoll+.0001f && jump<.035f)) return false;
    std::printf("fixed %s %+d inner %.3f outer %.3f\n",m.clips[clip].name.c_str(),direction,
                inside.mean(0),outside.mean(0));
    std::printf("turn %s %+d inner %d %.3f %.3f outer %d %.3f %.3f\n",
        m.clips[clip].name.c_str(),direction,inside.pairs,inside.mean(1),inside.mean(2),
        outside.pairs,outside.mean(1),outside.mean(2));
    if (!inside.pairs || !outside.pairs || pairs<10 || !supported(b,clip)) return false;
    // Some strides finish before the turn begins. Require improvement for
    // trot and bound both sides for all other phases, in mm per sample.
    for (int stage:{1,2})
        if (inside.mean(stage)>inside.mean(stage-1)+.05 || outside.mean(stage)>outside.mean(stage-1)+.05)
            return false;
    // Where the feet barely slide there is nothing left to improve.
    if (m.clips[clip].name=="Trot" &&
        (inside.mean(1)>std::max(1.5,.85*inside.mean(0)) || outside.mean(2)>std::max(1.5,.85*outside.mean(1)))) return false;
    if (m.clips[clip].name=="Gallop" && !air) return false;
    std::printf("%s pairs %d air %d slip %.3f -> %.3f gap %.3f -> %.3f maxDepth %.3f mm\n",
        m.clips[clip].name.c_str(),pairs,air,1000*slip[0]/pairs,1000*slip[1]/pairs,
        1000*gap[0]/contacts,1000*gap[1]/contacts,1000*depth);
    return gap[1]/contacts<.001 && depth<.003f && slip[1]<.7*slip[0];
}

// Redrawing the same frame must preserve contact and the swing arc.
bool repeatPose(const BakedBody& b,const Rig& rig,Stride frozen,const Height& ground,const mat4& root,
                render::Pose pose,footing::Motion motion,const mat4& model,const Matrices& w) {
    motion.dt=0;
    Matrices again;
    const auto held=plant(b,rig,frozen,ground,root,1,1,pose,again,true,motion);
    render::worldMatrices(*b.model,pose,again);
    const auto same=placement(b,held,1);
    for (const auto& leg:rig.legs)
        if (length(contactPoint(leg,same*again[leg.tip],ground)-
                   contactPoint(leg,model*w[leg.tip],ground))>1.e-6f)
            return false;
    return true;
}

// Compare actual skinned soles with and without the extra walking step.
bool walkTurn(const BakedBody& b,const Rig& rig,Soles soles,int direction,bool reverse,int hz) {
    const auto& m=*b.model;
    const float slow=pace(b);
    const auto& skin=m.skins.front();
    const float duration=b.anim.duration(b.walk);
    const int frames=int(std::ceil(4*duration*hz));
    const float dt=4*duration/frames;
    const Height ground=[direction](float x,float z) { return .19f*x-.12f*direction*z; };
    Stride tracks[2];
    Samples contacts[2][4];
    int pairs[2][2]{}, minFeet=4,lifts=0;
    double slip[2][2]{};
    float x=0,z=0,peak=0,back=0,depth=0,high=0;
    float maxOutside=0;
    Matrices w,palette(skin.joints.size());
    for (int k=0;k<=frames;++k) {
        const float t=k*dt-frames*dt*.5f;
        const float yaw=direction*(reverse ? slalomYaw(t/slow)
                                           : 1.57079633f*smooth(t/(.65f*slow)+.5f));
        if (k) { x+=b.speed*dt*std::cos(yaw); z+=b.speed*dt*std::sin(yaw); }
        const auto root=mat4::translate({x,ground(x,z),z})*mat4::rotateY(-yaw);
        render::Pose pose;
        genesis::animate::Sample a;
        a.clipA=b.walk;
        a.timeA=std::fmod(k*dt,duration);
        poseBody(b,a,pose);
        for (int pass=0;pass<2;++pass) {
            auto adjusted=pose;
            auto& track=tracks[pass];
            footing::Motion motion{b.speed,dt};
            motion.support(b,rig,a,pass!=0,true);
            const auto body=plant(b,rig,track,ground,root,1,1,adjusted,w,true,motion);
            render::worldMatrices(m,adjusted,w);
            for (std::size_t j=0;j<palette.size();++j)
                palette[j]=render::modelSkinJointMatrix(skin,j,w);
            const auto model=placement(b,body,1);
            int feet=0,transfers=0;
            const float mid=t-.5f*dt;
            for (int i=0;i<4;++i) {
                auto& s=soles[i];
                // Contact timing changes, so measure clearance from vertices
                // for both passes, independently of the solver's stance flag.
                const float gap=s.measure(pass,palette,model,ground,false);
                if (!std::isfinite(gap) || !std::isfinite(length(s.stats[pass].last))) return false;
                const auto& leg=rig.legs[i];
                const bool stance=gap<=.001f;
                feet+=stance;
                if (pass) {
                    if (track.feet[i].transfer>0) {
                        ++transfers;
                        ++lifts;
                    }
                    depth=std::max(depth,-gap);
                    if (track.feet[i].planted) high=std::max(high,gap);
                }
                auto& sample=contacts[pass][i];
                if (std::abs(mid)<=(reverse ? .4f : .325f)*slow && stance && sample.planted) {
                    // A foot can switch sides during a single contact.
                    const int outside=leg.rest.z*direction*(reverse && mid>0 ? -1 : 1)<0;
                    const auto d=s.stats[pass].last-sample.last;
                    const float travel=1000*std::hypot(d.x,d.z);
                    if (pass && outside) maxOutside=std::max(maxOutside,travel);
                    if (pass && travel>3.f) {
                        std::printf("sliding foot %d at %d Hz, frame %d: %.3f mm\n",i,hz,k,travel);
                        return false;
                    }
                    slip[pass][outside]+=travel;
                    ++pairs[pass][outside];
                }
                sample.add(stance,s.stats[pass].last,gap);
            }
            if (pass) {
                if (transfers>1) return false;
                if (!repeatPose(b,rig,track,ground,root,pose,motion,model,w)) return false;
                minFeet=std::min(minFeet,feet);
                peak=std::max(peak,direction*track.turn.applied);
                back=std::max(back,-direction*track.turn.applied);
            }
        }
    }
    std::printf("curve %d %d %d feet %d liftFrames %d depth %.3f gap %.3f",hz,reverse,direction,minFeet,lifts,1000*depth,1000*high);
    for (int side:{0,1}) for (int j:{0,1})
        std::printf(" %d %.6f",pairs[j][side],slip[j][side]/std::max(1,pairs[j][side]));
    std::printf(" maxOutside %.4f\n",maxOutside);
    if (!lifts || minFeet<2 || depth>.001f || high>.01f || peak<.01f || (reverse && back<.01f)) return false;
    if (maxOutside>2.f) return false;
    for (int side:{0,1}) {
        // Keep at least 60% of the control's pairs on each side and limit
        // motion of the marker to half a millimetre per grounded sample.
        if (!pairs[0][side] || pairs[1][side]<.60*pairs[0][side] ||
            slip[1][side]>.50*pairs[1][side] ||
            slip[1][side]*pairs[0][side]>slip[0][side]*pairs[1][side]) return false;
    }
    return true;
}

struct Passage {
    int pairs=0,contacts=0,air=0;
    double slip=0,gap=0;
    float high=0,depth=0,spike=0;
    Samples soles[4];
    void report() const {
        std::printf(" %d %.5f %d %.5f %.3f %.3f %.3f %d",pairs,slip/std::max(1,pairs),
            contacts,gap/std::max(1,contacts),high,depth,spike,air);
    }
};

// Align the change of heading with either the entry into the link or
// the middle of its speed change, using the scene's own animation clock.
bool passage(const BakedBody& b,const Rig& rig,Soles soles,int direction,int hz,int route) {
    using namespace genesis::animate;
    const auto& g=b.anim.gaits;
    if (g.size()<2 || g[0].clip!=b.walk || g[1].name!="Trot") return true;
    const int link=b.model->findClip("WalkToTrot");
    if (link<0 || link!=rig.walkToTrot) return false;
    const auto& m=*b.model;
    const float slow=pace(b);
    const auto& skin=m.skins.front();
    const float dt=1.f/hz;
    const float middle=.5f*(b.anim.duration(link)+g[0].duration-g[1].duration);
    auto speedAt=[&](float t) {
        return g[0].speed+(g[1].speed-g[0].speed)*smooth((t-.55f)/.48f);
    };
    float centre=-1;
    Animator clock;
    for (int k=0;k<4*hz;++k) {
        clock.tick(k ? dt : 0);
        const auto a=clock.choose(b,7,speedAt(k*dt),0,0,Medium::ground,Mood::calm,b.speed);
        if (a.clipA==link && (route==0 || a.timeA>=middle)) { centre=k*dt; break; }
    }
    if (centre<0) return false;
    const Height ground=[=](float x,float z) {
        return surface([=](float u,float v) {
            v*=direction;
            const float grade=.13f*u-.08f*v;
            return route==0 ? grade : grade+.09f*std::sin(2.2f*u+.7f*v)+.06f*std::cos(2.8f*v-.6f*u);
        },x,z);
    };
    Animator animator;
    Stride tracks[2];
    Passage stats[2];
    float x=.31f,z=.52f*direction;
    Matrices w,palette(skin.joints.size());
    int last=b.walk;
    for (int k=0;k<5*hz;++k) {
        const float t=k*dt, local=t-centre;
        const float yaw=direction*(route==0 ? 1.57079633f*smooth(local/(.65f*slow)+.5f) :
                                   route==1 ? slalomYaw(local/slow) : 0.f);
        const float speed=speedAt(t);
        if (k) { x+=speed*dt*std::cos(yaw); z+=speed*dt*std::sin(yaw); }
        const float y=ground(x,z);
        animator.tick(k ? dt : 0);
        const auto a=animator.choose(b,7,speed,yaw,y,Medium::ground,Mood::calm,b.speed);
        if (a.clipA!=last) {
            if (a.clipA!=(last==b.walk ? link : g[1].clip)) return false;
            last=a.clipA;
        }
        const auto root=mat4::translate({x,y,z})*mat4::rotateY(-yaw);
        render::Pose pose;
        poseBody(b,a,pose);
        for (int j=0;j<2;++j) {
            auto adjusted=pose;
            auto& track=tracks[j];
            auto& s=stats[j];
            footing::Motion motion{speed,dt};
            motion.support(b,rig,a,true,j!=0);
            const auto body=plant(b,rig,track,ground,root,1,1,adjusted,w,true,motion);
            render::worldMatrices(m,adjusted,w);
            for (std::size_t n=0;n<palette.size();++n)
                palette[n]=render::modelSkinJointMatrix(skin,n,w);
            const auto model=placement(b,body,1);
            if (j && !repeatPose(b,rig,track,ground,root,pose,motion,model,w)) return false;
            int feet=0,transfers=0;
            for (int i=0;i<4;++i) {
                transfers+=track.feet[i].transfer>0;
                const float gap=1000*soles[i].measure(j,palette,model,ground,false);
                const auto p=soles[i].stats[j].last;
                if (!std::isfinite(gap) || !std::isfinite(length(p))) return false;
                const bool stance=gap<=1;
                feet+=stance;
                s.depth=std::max(s.depth,-gap);
                if (track.feet[i].planted) {
                    s.high=std::max(s.high,gap);
                    s.gap+=std::abs(gap);
                    ++s.contacts;
                }
                auto& prior=s.soles[i];
                if (stance && prior.planted && std::abs(local-.5f*dt)<=.4f*slow) {
                    const float travel=1000*std::hypot(p.x-prior.last.x,p.z-prior.last.z);
                    s.slip+=travel;
                    s.spike=std::max(s.spike,travel);
                    ++s.pairs;
                }
                prior.add(stance,p,gap);
            }
            if (transfers>1) return false;
            if (!feet) ++s.air;
        }
        if (last==g[1].clip && local>.8f*slow) break;
    }
    std::printf("passage %d %d %d",route,direction,hz);
    for (const auto& s:stats) s.report();
    std::puts("");
    const auto& old=stats[0];
    const auto& s=stats[1];
    // Test each rig and direction independently. Count contacts from
    // rendered geometry so that lifting every foot cannot mask sliding.
    return last==g[1].clip && old.pairs>0 && s.pairs>=.75*old.pairs &&
           s.slip<=.55*s.pairs && s.spike<5 && !s.air &&
           s.contacts>0 && s.gap<.25*s.contacts && s.high<3 && s.depth<2.5f*std::max(1.f,rig.legs[0].height);
}

bool corners(const BakedBody& b,const Rig& rig) {
    const auto soles=collect(*b.model,rig);
    bool ok=true;
    for (int direction:{-1,1}) {
        for (int hz:{30,60}) for (int route:{0,1,2}) ok&=passage(b,rig,soles,direction,hz,route);
        for (int hz:{30,60}) for (bool reverse:{false,true})
            ok&=walkTurn(b,rig,soles,direction,reverse,hz);
        for (const auto& g:b.anim.gaits)
            ok&=corner(b,rig,soles,g.clip,g.speed,g.speed,false,direction);
        for (const auto& link:b.anim.links)
            ok&=corner(b,rig,soles,link.clip,b.anim.gaits[link.from].speed,b.anim.gaits[link.to].speed,true,direction);
    }
    return ok;
}

// The normal scene clock should cover the distance baked into a link, even
// during a sudden sprint. Test both directions, including duplicate draws.
bool timing(const BakedBody& b) {
    using namespace genesis::animate;
    for (const auto& link:b.anim.links) {
        const auto& from=b.anim.gaits[link.from];
        const auto& to=b.anim.gaits[link.to];
        const float speed=link.from<link.to ? to.speed*1.25f : from.speed*.55f;
        const float expected=from.duration*from.speed+to.duration*to.speed+
            (link.duration-from.duration-to.duration)*(from.speed+to.speed)*.5f;
        constexpr float dt=1.f/120;
        Animator animator;
        auto sample=[&](float t,float v) {
            animator.tick(t);
            return animator.choose(b,7,v,0,0,Medium::ground,Mood::calm,b.speed);
        };
        if (sample(0,from.speed).clipA!=from.clip) return false;
        int frames=0;
        for (int k=0;k<2000;++k) {
            const auto pose=sample(dt,speed);
            const auto duplicate=sample(0,speed);
            if (duplicate.clipA!=pose.clipA || duplicate.timeA!=pose.timeA) return false;
            if (pose.clipA==link.clip) ++frames;
            else if (frames) {
                if (pose.clipA!=to.clip) return false;
                break;
            }
        }
        const float error=std::abs(frames*dt*speed-expected);
        if (!frames || error>speed*dt*2) {
            std::printf("link %d distance %.4f expected %.4f\n",link.clip,frames*dt*speed,expected);
            return false;
        }
    }
    return true;
}
}

int aiverseMain(int argc,char** argv) {
    if (argc<2) return 2;
    if (!bankChecks()) { std::puts("bank check failed"); return 1; }
    bool ok=true;
    for (int i=1;i<argc;++i) {
        auto body=readBody(argv[i]);
        if (!body) return 2;
        const auto rig=inspect(*body);
        std::printf("body %d %s ready %d\n",i,body->heading==0?"world":"native",int(rig.ready));
        if (!rig.ready || body->idle<0 || !(body->cycle>0)) return 2;
        for (auto& l:rig.legs) if (!l.hasSole) { std::puts("no rigid sole"); return 2; }
        if (supported(*body,body->anim.jump) || supported(*body,body->model->findClip("WalkRootMotion"))) return 2;
        body->anim.setActions(1,body->hip,body->speed);
        fitClimb(*body,rig);
        if (rig.legs.count!=4) {
            // Two, six or eight legs: planted walk, idle and climb. Turning steps are the quadrupeds' own.
            ok&=run(*body,rig,0,0,1,false);
            ok&=run(*body,rig,.25f,-.12f,1,false);
            ok&=run(*body,rig,-.20f,.1f,.8f,false);
            ok&=run(*body,rig,.15f,.2f,1.1f,true);
            if (body->anim.climb>=0) ok&=run(*body,rig,.8f,0,1,false,true);
            if (!boundaries(*body,rig)) { std::puts("boundary check failed"); ok=false; }
            continue;
        }
        if (!timing(*body)) { std::puts("timing failed"); ok=false; }
        if (!arcChecks(rig)) { std::puts("arc check failed"); ok=false; }
        ok&=corners(*body,rig);
        auto fallback=rig;
        for (auto& l:fallback.legs) l.hasSole=false;
        ok&=run(*body,fallback,.25f,-.12f,1,false);
        if (!boundaries(*body,rig)) { std::puts("boundary check failed"); ok=false; }
        ok&=run(*body,rig,0,0,1,false);
        ok&=run(*body,rig,.25f,-.12f,1,false);
        ok&=run(*body,rig,-.20f,.1f,.8f,false);
        ok&=run(*body,rig,.15f,.2f,1.1f,true);
        if (body->anim.climb>=0) ok&=run(*body,rig,.8f,0,1,false,true) && run(*body,rig,1.3f,0,1,false,true);
    }
    return ok?0:1;
}

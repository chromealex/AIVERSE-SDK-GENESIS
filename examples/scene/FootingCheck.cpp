// Sample the exported clips and measure the final joint matrices, never IK targets.
#include "Footing.h"
using namespace aiverse;
using namespace genesis::scene;
using namespace footing;

namespace {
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

bool run(const BakedBody& b,const Rig& rig,float grade,float crossSlope,float scale,bool idle) {
    const auto surfaceY=[=](float x,float z) { return x*grade+z*crossSlope; };
    const float rate=.5f, speed=idle ? 0.f : b.speed*.34f*scale;
    const float dt=b.cycle/(rate*48);
    Stride state;
    Samples before[4], after[4];
    int lifts=0;
    for (int k=0;k<=192;++k) {
        const float x=k*speed*dt;
        const auto root=mat4::translate({x,surfaceY(x,0),0});
        genesis::animate::Sample sample;
        sample.clipA=idle ? b.idle : b.walk;
        sample.timeA=std::fmod(k*dt*rate,b.anim.duration(sample.clipA));
        render::Pose pose;
        poseBody(b,sample,pose);
        Matrices original,solved;
        render::worldMatrices(*b.model,pose,original);
        auto adjusted=plant(b,rig,state,surfaceY,root,scale,1,pose,solved);
        render::worldMatrices(*b.model,pose,solved);
        for (int i=0;i<4;++i) {
            const auto& l=rig.legs[i];
            const auto tip=point(original,l.tip);
            const auto raw=placement(b,root,scale).transformPoint(tip);
            const auto final=placement(b,adjusted,scale).transformPoint(point(solved,l.tip));
            const float sole=(l.restY-b.ground)*scale;
            const bool contact=tip.y-l.restY<=.004f*l.height;
            before[i].add(contact,raw,raw.y-surfaceY(raw.x,raw.z)-sole);
            after[i].add(contact,final,final.y-surfaceY(final.x,final.z)-sole);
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
    for (int i=0;i<4;++i) {
        count+=before[i].frames; pairs+=before[i].pairs;
        v0+=before[i].travel; v1+=after[i].travel;
        e0+=before[i].gap; e1+=after[i].gap;
    }
    if (pairs<200) return false;
    std::printf("%s grade %+.2f/%+.2f n=%d slip %.3f -> %.3f mm/sample gap %.3f -> %.3f mm lifts %d\n",
                idle?"Idle":"Walk",grade,crossSlope,pairs,1000*v0/pairs,1000*v1/pairs,1000*e0/count,1000*e1/count,lifts);
    return (idle ? v1/pairs<1e-4 : lifts>20 && v1<v0*.25) && e1/count<.005;
}
// LOD boundary, broken metadata, repeated paused draws and a jump between tiles.
bool boundaries(BakedBody& b,const Rig& rig) {
    const auto roots=b.legNodes;
    b.legNodes={-1,-1,-1,-1};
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
        std::array<float3,4> tips;
        for (int i=0;i<4;++i)
            tips[i]=placement(b,result,1).transformPoint(point(w,rig.legs[i].tip));
        return tips;
    };
    sample(state,0,0);
    for (const auto& foot:state.feet) if (foot.planted) return false;
    const auto once=sample(state,0,1), twice=sample(state,0,1);
    Stride fresh;
    const auto moved=sample(state,10,1), clean=sample(fresh,10,1);
    for (int i=0;i<4;++i)
        if (!(length(once[i]-twice[i])<1.e-5f && length(moved[i]-clean[i])<1.e-5f)) return false;
    return true;
}
}

int aiverseMain(int argc,char** argv) {
    if (argc<2) return 2;
    bool ok=true;
    for (int i=1;i<argc;++i) {
        auto body=readBody(argv[i]);
        if (!body) return 2;
        const auto rig=inspect(*body);
        std::printf("body %d %s ready %d\n",i,body->heading==0?"world":"native",int(rig.ready));
        if (!rig.ready || body->idle<0 || !(body->cycle>0)) return 2;
        if (!boundaries(*body,rig)) { std::puts("boundary check failed"); ok=false; }
        ok&=run(*body,rig,0,0,1,false);
        ok&=run(*body,rig,.25f,-.12f,1,false);
        ok&=run(*body,rig,-.20f,.1f,.8f,false);
        ok&=run(*body,rig,.15f,.2f,1.1f,true);
    }
    return ok?0:1;
}

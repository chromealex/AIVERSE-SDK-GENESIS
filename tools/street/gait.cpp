// Takes captured walks to the skeleton of tools/street/people.py with the engine's MotionWeave (engine/render/BvhWalkCycle.h) and prints how well they
// stand on the ground (WalkLoopQuality.h). Needs the engine and its render library; the files are SSS_TT.bvh of the CMU database (see NOTICE).
//
//   g++ -std=c++20 -O2 -I$AIVERSE_ROOT tools/street/gait.cpp -o gait ENGINE_LIBRARIES
//
//   gait SKELETON OUT walk.bvh...      SKELETON: 21 lines of "name parent x y z", metres, x ahead, y left, z up
//   OUT: a line "clip NAME keys seconds stride", then for every key (32 a cycle) and bone a turn x y z w and, for the pelvis, its place without the travel
#include "engine/render/BvhWalkCycle.h"
#include "engine/render/WalkLoopQuality.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
using namespace aiverse; using namespace aiverse::render;
int main(int argc, char** argv) {
    if (argc<4) return 1; Model m; { Node root; root.name="root"; m.nodes.push_back(root); } std::vector<float3> at; std::ifstream in(argv[1]);
    for (std::string name; in>>name;) { int parent; float x, y, z; in>>parent>>x>>y>>z; Node n; n.name=name; n.parent=parent+1; const float3 p{y,z,x}; n.t=parent<0 ? p : p-at[std::size_t(parent)]; at.push_back(p); m.nodes[std::size_t(n.parent)].children.push_back(int(m.nodes.size())); m.nodes.push_back(n); }
    if (m.nodes.size()!=22) return 1; m.finalize(); m.boundsMin={-.5f,0,-.5f}; m.boundsMax={.5f,at[4].y+.2f,.5f}; std::ofstream out(argv[2]);
    enum { Pelvis=1, Spine, Chest, Neck, Head, Clavicle, Upper=8, Fore=10, Hand=12, Thigh=14, Shin=16, Foot=18, Toe=20 };
    std::vector<BvhRetargetBone> bones; const auto add=[&](const std::string& s, int t, const std::string& aim="", int to=-1, bool sides=false) { BvhRetargetBone b; b.source=s; b.target=t; b.sourceAim=aim; b.targetAim=to; if (sides) { b.sourceSideL=t==Pelvis ? "LeftUpLeg" : "LeftArm"; b.sourceSideR=t==Pelvis ? "RightUpLeg" : "RightArm"; b.targetSideL=t==Pelvis ? Thigh : Upper; b.targetSideR=b.targetSideL+1; } bones.push_back(b); };
    add("Hips",Pelvis,"Spine1",Chest,true); add("LowerBack",Spine,"Spine1",Chest); add("Spine1",Chest,"Neck",Neck,true); add("Neck",Neck,"Head",Head); add("Head",Head); std::array<BvhWalkLeg,2> legs;
    for (int s=0;s<2;++s) { const std::string p=s ? "Right" : "Left"; add(p+"Shoulder",Clavicle+s,p+"Arm",Upper+s); add(p+"Arm",Upper+s,p+"ForeArm",Fore+s); add(p+"ForeArm",Fore+s,p+"Hand",Hand+s); add(p+"Hand",Hand+s); add(p+"UpLeg",Thigh+s,p+"Leg",Shin+s); add(p+"Leg",Shin+s,p+"Foot",Foot+s); add(p+"Foot",Foot+s,p+"ToeBase",Toe+s); add(p+"ToeBase",Toe+s); legs[std::size_t(s)]={Thigh+s,Shin+s,Foot+s,Toe+s,p+"Foot",p+"ToeBase"}; }
    for (int i=3;i<argc;++i) try {
        std::ifstream f(argv[i],std::ios::binary); const auto motion=parseBvhMotion(std::string(std::istreambuf_iterator<char>(f),{})); BvhWalkCycleOptions o; o.trunkBase=Spine; o.trunkTop=Chest; o.neckBase=Neck; o.head=Head; o.meanRelative={Clavicle,Clavicle+1};
        const auto c=retargetBvhWalkCycle(motion,m,0,Pelvis,bones,legs,o); WalkLoopQualityOptions w; w.toeNode=c.toeNode; w.toeLocal=c.toeLocal; const auto q=measureWalkLoop(m,c.clip,legs,c.stance,c.keyTime,w);
        std::string name=argv[i]; name=name.substr(name.rfind('/')+1); name=name.substr(0,name.find('.')); std::printf("%s seconds %.2f stride %.2f speed %.2f seam %.2f",name.c_str(),c.clip.duration,c.strideLength,c.speed,c.loopMismatch); for (const auto& l:q.legs) std::printf(" | planted %.2f slip %.3f m/s drift %.3f skate %.3f sinks %.3f",l.plantedFraction,l.plantedSpeedMean,l.plantedDrift,l.skateDistance,l.penetration); std::printf("\n");
        constexpr int N=32; out<<"clip "<<name<<" "<<N<<" "<<c.clip.duration<<" "<<c.strideLength<<"\n"; Pose pose; for (int k=0;k<N;++k) { bindPose(m,pose); sampleClip(c.clip,c.clip.duration*k/N,pose); for (int b=1;b<22;++b) { const auto r=b==1 ? pose[0].r*pose[1].r : pose[std::size_t(b)].r; out<<r.z<<" "<<r.x<<" "<<r.y<<" "<<r.w<<" "; } const float3 p=pose[0].t+pose[0].r.rotate(pose[1].t); out<<p.z-c.strideLength*k/N<<" "<<p.x<<" "<<p.y<<"\n"; }
    } catch (const std::exception& e) { std::printf("%s: %s\n",argv[i],e.what()); }
}

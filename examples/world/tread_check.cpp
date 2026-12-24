// Feet of the walking bodies on hilly ground, measured on the soles of the models themselves: they neither slide nor hang nor sink,
// neighbouring legs are not in the air together while a body stands, and the trunk stays over them.
//   tread_check [--raw] TABLE.json FOLDER [TABLE.json FOLDER ...]      every "file" of a table that has legs, at its "speed"
//   tread_check [--raw] BODY.glb SPEED                                  one body, .glb or .glb.gz
// Then the same at the run that Moves.h makes from the walk, and lying down.
// --raw: the clips alone, without Tread.h, to see what it does.
#include "../planet/Json.h"
#include "Moves.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "third_party/stb/stb_image.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

using namespace genesis; using namespace genesis::world; using namespace aiverse::render; using planet::Vec;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("  FAIL %s\n",what.c_str()); } }
std::string slurp(const std::string& path) { std::ifstream in(path,std::ios::binary); std::stringstream s; s<<in.rdbuf(); return s.str(); }
std::string body(const std::string& path) {
    std::string z=slurp(path); if (z.size()<18 || std::uint8_t(z[0])!=0x1f) return z;
    std::size_t at=10; const int flags=z[3]; if (flags&4) at+=2+std::uint8_t(z[at])+256*std::uint8_t(z[at+1]); for (int f:{8,16}) if (flags&f) { while (z[at]) ++at; ++at; } if (flags&2) at+=2;
    int n=0; char* p=stbi_zlib_decode_noheader_malloc(z.data()+at,int(z.size()-at-8),&n); std::string out(p ? p : "",p ? std::size_t(n) : 0); std::free(p); return out;
}
/// Bones, clips and the skin of the finest mesh: what the engine's loader gives, without pictures.
struct Read { Model m; struct Point { float3 at; int joint[4]; float weight[4]; }; std::vector<Point> points; };
bool read(const std::string& glb, Read& r) {
    if (glb.size()<28 || glb.compare(0,4,"glTF")) return false;
    std::uint32_t n; std::memcpy(&n,glb.data()+12,4); const planet::Json j(std::string_view(glb).substr(20,n)); const char* bin=glb.data()+28+n;
    const auto id=[](int i) { return std::to_string(i); };
    const auto numbers=[&](int a) { const auto p="accessors."+id(a)+"."; const auto v="bufferViews."+id(int(j.number(p+"bufferView")))+"."; const std::string type=j.word(p+"type"); const int kind=int(j.number(p+"componentType")), wide=type=="SCALAR" ? 1 : type=="VEC2" ? 2 : type=="VEC3" ? 3 : type=="VEC4" ? 4 : 16, size=kind==5126 || kind==5125 ? 4 : kind==5123 ? 2 : 1, count=int(j.number(p+"count")), step=int(j.number(v+"byteStride",size*wide));
        const char* from=bin+std::size_t(j.number(v+"byteOffset")+j.number(p+"byteOffset")); const bool share=j.yes(p+"normalized"); std::vector<float> out; out.reserve(std::size_t(count)*wide);
        for (int i=0;i<count;++i) for (int c=0;c<wide;++c) { const char* q=from+std::size_t(i)*step+c*size; if (kind==5126) { float f; std::memcpy(&f,q,4); out.push_back(f); } else if (kind==5125) { std::uint32_t u; std::memcpy(&u,q,4); out.push_back(float(u)); } else if (kind==5123) { std::uint16_t u; std::memcpy(&u,q,2); out.push_back(share ? u/65535.f : u); } else out.push_back(share ? std::uint8_t(*q)/255.f : std::uint8_t(*q)); }
        return out; };
    auto& m=r.m; int nodes=0; while (j.has("nodes."+id(nodes)+".name")) ++nodes; m.nodes.resize(std::size_t(nodes)); int skinned=-1;
    for (int i=0;i<nodes;++i) { const auto p="nodes."+id(i)+"."; auto& q=m.nodes[std::size_t(i)]; q.name=j.word(p+"name"); const auto f=[&](const char* k, int c, float other) { return float(j.number(p+k+"."+id(c),other)); };
        q.t={f("translation",0,0),f("translation",1,0),f("translation",2,0)}; q.r={f("rotation",0,0),f("rotation",1,0),f("rotation",2,0),f("rotation",3,1)}; q.s={f("scale",0,1),f("scale",1,1),f("scale",2,1)};
        for (int c=0;j.has(p+"children."+id(c));++c) { const int k=int(j.number(p+"children."+id(c))); q.children.push_back(k); m.nodes[std::size_t(k)].parent=i; } if (j.has(p+"mesh") && skinned<0) skinned=int(j.number(p+"mesh")); }
    for (int i=0;i<nodes;++i) if (m.nodes[std::size_t(i)].parent<0) m.order.push_back(i);
    for (std::size_t i=0;i<m.order.size();++i) for (int c:m.nodes[std::size_t(m.order[i])].children) m.order.push_back(c);
    Skin s; for (int i=0;j.has("skins.0.joints."+id(i));++i) s.joints.push_back(int(j.number("skins.0.joints."+id(i))));
    const auto back=numbers(int(j.number("skins.0.inverseBindMatrices"))); for (std::size_t i=0;i<s.joints.size();++i) { mat4 b; for (int c=0;c<4;++c) for (int k=0;k<4;++k) b.at(k,c)=back[i*16+std::size_t(c*4+k)]; s.inverseBind.push_back(b); } m.skins.push_back(s);
    for (int a=0;j.has("animations."+id(a)+".name");++a) { const auto p="animations."+id(a)+"."; AnimClip clip; clip.name=j.word(p+"name");
        for (int c=0;j.has(p+"channels."+id(c)+".sampler");++c) { const auto q=p+"channels."+id(c)+"."; const auto w=p+"samplers."+j.word(q+"sampler")+"."; AnimChannel ch; ch.node=int(j.number(q+"target.node")); const auto path=j.word(q+"target.path"); ch.path=path=="translation" ? AnimChannel::Translation : path=="scale" ? AnimChannel::Scale : AnimChannel::Rotation; ch.comps=path=="rotation" ? 4 : 3;
            ch.times=numbers(int(j.number(w+"input"))); ch.values=numbers(int(j.number(w+"output"))); if (!ch.times.empty()) clip.duration=std::max(clip.duration,ch.times.back()); clip.channels.push_back(std::move(ch)); }
        m.clips.push_back(std::move(clip)); }
    for (int k=0;j.has("meshes."+id(skinned)+".primitives."+id(k)+".indices");++k) { const auto p="meshes."+id(skinned)+".primitives."+id(k)+".attributes."; if (!j.has(p+"JOINTS_0")) continue; const auto at=numbers(int(j.number(p+"POSITION"))), jo=numbers(int(j.number(p+"JOINTS_0"))), we=numbers(int(j.number(p+"WEIGHTS_0")));
        for (std::size_t i=0;i*3<at.size();++i) { Read::Point q; q.at={at[i*3],at[i*3+1],at[i*3+2]}; for (std::size_t c=0;c<4;++c) { q.joint[c]=int(jo[i*4+c]); q.weight[c]=we[i*4+c]; } r.points.push_back(q); } }
    return !m.nodes.empty() && !s.joints.empty();
}

constexpr double R=6371000;
/// Hills of a few metres with bumps of a hand underfoot; the size of the bumps goes with the size of the body.
struct Hills { double leg=1; double at(Vec d) const { const double x=d.x*R, y=d.y*R; return 100+.16*x+.05*y+leg*(.22*std::sin(x*.35/leg)*std::cos(y*.29/leg)+.04*std::sin(x*2.3/leg+1)*std::sin(y*2.7/leg)); }
    Vec point(Vec d) const { d=planet::normalize(d); return d*(R+at(d)); }
    bool operator()(Vec d, double& h, Vec* up) const { h=at(d); if (up) { const double e=.01*leg; const Vec a=point(d+Vec{e/R,0,0})-point(d-Vec{e/R,0,0}), b=point(d+Vec{0,e/R,0})-point(d-Vec{0,e/R,0}); *up=planet::normalize(planet::cross(a,b)); if (planet::dot(*up,d)<0) *up=*up*-1.; } return true; } };

void run(std::string name, const std::string& path, double speed, bool raw, bool race=false) {
    Read r; if (!read(body(path),r)) { check(false,name+": cannot be read"); return; } auto& m=r.m;
    Pose rest; for (const auto& n:m.nodes) { NodePose p; p.t=n.t; p.r=n.r; p.s=n.s; rest.push_back(p); }
    int walk=-1, idle=-1; for (int i=0;i<int(m.clips.size());++i) { if (m.clips[std::size_t(i)].name=="Walk") walk=i; if (m.clips[std::size_t(i)].name=="Idle") idle=i; }
    Tread::Rig rig; for (int i=0;i<int(m.nodes.size());++i) Tread::leg(m,i,rig); if (!rig.any() || walk<0) return;
    const auto skin=[&](const auto& take) { for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>0) take(p.at,p.joint[c],double(p.weight[c])); };
    double top=0; for (const auto& p:r.points) top=std::max(top,double(p.at.y)); Tread::measure(m,rest,&m.clips[std::size_t(walk)],speed,top,skin,rig);
    if (race) {
        std::vector<mat4> at; worldMatrices(m,rest,at); std::vector<quat> own; for (const auto& a:at) own.push_back(rotationOf(a)); const double pace=speed; auto v=Moves::make(m,rest,own,rig,walk,speed,skin); if (rig.legs.size()<2) return; check(v.clip>=0,name+": no run"); if (v.clip<0) return; walk=v.clip; speed=v.speed; rig=v.rig; name+=" runs";
        check(speed>pace*1.4 && speed<pace*7,name+": at "+std::to_string(speed)+" m/s after a walk of "+std::to_string(pace));
        if (v.lies()) { std::vector<mat4> w; worldMatrices(m,v.down,w); double high=0; std::vector<double> ys; for (const auto& p:r.points) { float3 q{}; for (int c=0;c<4;++c) if (p.weight[c]>0) q=q+modelSkinJointMatrix(m.skins[0],std::size_t(p.joint[c]),w).transformPoint(p.at)*p.weight[c]; ys.push_back(q.y); high=std::max(high,double(q.y)); } std::sort(ys.begin(),ys.end());
            check(ys[ys.size()/20]>-.18*top && ys[ys.size()/20]<.08*top && high<top*.97,name+": it does not lie on the ground, "+std::to_string(ys[ys.size()/20]/top)+" "+std::to_string(high/top)); }
    }
    if (std::getenv("TREAD_LEGS")) for (const auto& l:rig.legs) { std::printf("  %-8s tip %.3f %.3f %.3f base %.3f air %.2f ",m.nodes[std::size_t(l.foot)].name.c_str(),l.at.x,l.at.y,l.at.z,l.base,l.air); for (bool on:l.stands) std::printf("%c",on ? '#' : '.'); std::printf("\n"); }
    // A foot that is to come down at a given place: the body is led so that it does (World::lead).
    if (!race && rig.legs.size()==4) for (const bool left:{true,false}) {      // a body is led at a walk
        const auto pose=[&](double ph)->const Pose& { static Pose p; p=rest; const auto& c=m.clips[std::size_t(walk)]; aiverse::render::sampleClip(c,float((ph-std::floor(ph))*c.duration),p); return p; }; const auto f=Tread::fall(m,rig,left,false,pose);
        check(f.leg>=0 && (f.left>0)==left && f.fore>0,name+": no forefoot on that side"); if (f.leg<0) continue;
        const Vec up{0,0,1}, way{0,1,0}, flank=planet::cross(up,way); const double stride=speed*m.clips[std::size_t(walk)].duration, at=3; Tread::State st; Pose now; std::vector<mat4> w; Vec first{}; double stood=-1; bool was=true;
        for (double t=0;t<at+.4*m.clips[std::size_t(walk)].duration;t+=1/60.) { const double walked=(t-at)*speed; const Vec dir=planet::normalize(up+(way*(walked-f.fore)-flank*f.left)*(1/R)); now=pose(f.phase+walked/stride+64); worldMatrices(m,now,w); Tread::Body b{dir,planet::cross(dir,way),way,R,1,0,0,0};
            Tread::tread(m,rig,st,b,1,f.phase+walked/stride+64,t,[](Vec, double& h, Vec* n) { h=0; if (n) *n=Vec{0,0,1}; return true; },now,w); const auto& s=st.legs[std::size_t(f.leg)]; if (s.down && !was && std::fabs(t-at)<std::fabs(stood-at)) { stood=t; first=s.hold; } was=s.down; }
        check(std::fabs(stood-at)<.05,name+": the foot does not stand at the time asked for"); check(planet::length(first-up*R)<.06*rig.legs[0].reach,name+": nor at the place");
        // The ground gives way under it by a print's depth: it goes down with it and is not lifted again.
        st={}; int up_=0; for (double t=0;t<at+.45*m.clips[std::size_t(walk)].duration;t+=1/60.) { const double walked=(t-at)*speed; const Vec dir=planet::normalize(up+(way*(walked-f.fore)-flank*f.left)*(1/R)); now=pose(f.phase+walked/stride+64); worldMatrices(m,now,w); Tread::Body b{dir,planet::cross(dir,way),way,R,1,0,0,0};
            const double soft=.045*rig.legs[0].reach/1.3; Tread::tread(m,rig,st,b,1,f.phase+walked/stride+64,t,[&](Vec, double& h, Vec* n) { h=-soft*std::clamp((t-at)*6,0.,1.); if (n) *n=Vec{0,0,1}; return true; },now,w); if (t>at+.05) up_+=st.legs[std::size_t(f.leg)].own; }
        check(up_==0,name+": the foot comes up again out of its print");
    }
    // The foot: what hangs on its bones alone.
    std::vector<std::vector<const Read::Point*>> soles; double leg=0;
    for (const auto& l:rig.legs) { leg=std::max(leg,l.reach); std::set<int> own; std::vector<int> todo{l.foot}; while (!todo.empty()) { const int n=todo.back(); todo.pop_back(); own.insert(n); for (int c:m.nodes[std::size_t(n)].children) todo.push_back(c); }
        std::vector<const Read::Point*> all; for (const auto& p:r.points) { float w=0; for (int c=0;c<4;++c) if (own.contains(m.skins[0].joints[std::size_t(p.joint[c])])) w+=p.weight[c]; if (w>.97f) { all.push_back(&p); } }
        soles.push_back(all); check(!all.empty(),name+": a foot without a sole"); }
    const Hills hills{leg}; const auto& clip=m.clips[std::size_t(walk)]; const double stride=speed*clip.duration, turn=std::min(.55,.5*speed/leg), dt=1/60.;
    Vec dir{0,0,1}; double yaw=.4, phase=0, blend=1, going=0, slip=0, hang=0, sink=0, jump=0, spent=0, stretch=0, air=0, still=0; int frames=0, planted=0, downs=0, pairs=0; bool walks=false; Tread::State st; Pose now, then; std::vector<mat4> w; std::vector<std::vector<Vec>> before; std::vector<char> was; std::vector<double> gaps, slips; Tread::Body b; Vec root{};
    const double legTime=std::max(6.0,clip.duration*4.0);
    for (double t=0;t<legTime*4;t+=dt,++frames) {       // walks, stands, walks in a curve, stands
        const int part=int(t/legTime); const bool goes=part%2==0; if (goes!=walks) { walks=goes; blend=0; } blend=std::min(1.0,blend+dt/.8); const double e=blend*blend*(3-2*blend); going=walks ? e : 1-e;
        if (part==2) yaw+=turn*dt*going; const Vec east=planet::normalize(planet::cross({0,1,0},dir)), north=planet::cross(dir,east), way=north*std::cos(yaw)+east*std::sin(yaw); dir=planet::normalize(dir+way*(speed*going*dt/R)); phase+=speed*going*dt/stride;
        now=then=rest; sampleClip(clip,float((phase-std::floor(phase))*clip.duration),now); if (idle>=0) { const auto& c=m.clips[std::size_t(idle)]; sampleClip(c,float(std::fmod(t,double(c.duration))),then); }
        for (std::size_t i=0;i<now.size();++i) { now[i].t=then[i].t+(now[i].t-then[i].t)*float(going); now[i].r=nlerp(then[i].r,now[i].r,float(going)); }
        worldMatrices(m,now,w); const Vec E=planet::normalize(planet::cross({0,1,0},dir)), N=planet::cross(dir,E), W=N*std::cos(yaw)+E*std::sin(yaw); b.up=dir; b.way=W; b.flank=planet::cross(dir,W); b.radius=R; b.size=1; if (frames==0 || raw) b.height=hills.at(dir);
        const auto start=std::chrono::steady_clock::now(); Tread::Axes ax=raw ? Tread::axes(b) : Tread::tread(m,rig,st,b,going,phase,10+t,hills,now,w); spent+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        if (raw) { st.legs.resize(rig.legs.size()); for (std::size_t i=0;i<rig.legs.size();++i) st.legs[i].down=going<.15 || rig.legs[i].down(phase); }
        std::vector<mat4> bones; for (std::size_t i=0;i<m.skins[0].joints.size();++i) bones.push_back(modelSkinJointMatrix(m.skins[0],i,w));
        std::vector<std::vector<Vec>> feet(rig.legs.size()); std::vector<char> down; const std::size_t n=rig.legs.size();
        for (std::size_t i=0;i<n;++i) { double low=1e9; for (const auto* p:soles[i]) { float3 q{}; for (int c=0;c<4;++c) if (p->weight[c]>0) q=q+bones[std::size_t(p->joint[c])].transformPoint(p->at)*p->weight[c];
                const Vec at=ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); const double gap=planet::length(at)-R-hills.at(planet::normalize(at)); low=std::min(low,gap); feet[i].push_back(at); }
            const auto& l=rig.legs[i]; double least=1e9; if (t>1) for (std::size_t k=0;k<feet[i].size();++k) least=std::min(least,planet::length(feet[i][k]-before[i][k])); down.push_back(st.legs[i].down); stretch=std::max(stretch,planet::length(Tread::point(w[std::size_t(l.c)])-Tread::point(w[std::size_t(l.a)]))/l.reach);
            if (t>1 && down[i]) { ++planted; gaps.push_back(low/leg); if (was[i]) slips.push_back(least/leg); }
            if (t>1) { jump=std::max(jump,least/leg); air+=!down[i]; downs+=1; if (!down[i] && !st.legs[(i+1)%n].down && going<.02 && n>2) ++pairs; } }
        if (t>1) still=std::max(still,planet::length(ax.root-root)-speed*going*dt); root=ax.root; before=feet; was=down;
    }
    if (!raw) {     // finer ground arrives under a standing body: it is up there at once, not wading in it
        const double lift=.6*leg, was=b.height; const auto raised=[&](Vec d, double& h, Vec* up) { const bool there=hills(d,h,up); h+=lift; return there; };
        for (int i=1;i<=10;++i) { now=rest; worldMatrices(m,now,w); Tread::tread(m,rig,st,b,0,phase,10+legTime*4+i*dt,raised,now,w); }
        check(std::fabs(b.height-was-lift)<.12*leg,name+": the body stays in ground that was drawn anew");
    }
    std::sort(gaps.begin(),gaps.end()); std::sort(slips.begin(),slips.end()); const auto part=[](const std::vector<double>& v, double p) { return v.empty() ? 0 : v[std::size_t(p*double(v.size()-1))]; };
    slip=part(slips,.99); hang=part(gaps,.99); sink=part(gaps,.01);
    std::printf("%-46s %2zu legs %5.2f m  slip %.4f  hang %+.4f  sink %+.4f  jump %.3f  stretch %.3f  in the air %.2f  body %.4f  %.1f us\n",name.c_str(),rig.legs.size(),leg,slip,hang,sink,jump,stretch,air/std::max(1,downs),still/leg,spent/frames);
    if (raw) return;
    check(slip<(race ? .008 : .004),name+": feet slide"); check(hang<(race ? .035 : .03),name+": feet hang"); check(sink>-.03,name+": feet sink"); check(jump<.12+speed*dt*6/leg,name+": a foot jumps"); check(pairs==0,name+": neighbouring legs are in the air at rest"); check(still/leg<(race ? .04 : .02),name+": the trunk jumps"); check(planted>0,name+": nobody stands");
}
}

int main(int argc, char** argv) {
    std::vector<std::string> a(argv+1,argv+argc); const bool raw=!a.empty() && a[0]=="--raw"; if (raw) a.erase(a.begin()); int seen=0;
    for (std::size_t i=0;i+1<a.size();i+=2) {
        if (a[i].find(".glb")!=std::string::npos) { ++seen; run(a[i],a[i],std::stod(a[i+1]),raw); run(a[i],a[i],std::stod(a[i+1]),raw,true); continue; }
        const std::string table=slurp(a[i]); std::set<std::string> done;      // by the text: looks carry their own files and speeds
        for (std::size_t at=0;(at=table.find("\"file\":\"",at))!=std::string::npos;) { at+=8; const std::string name=table.substr(at,table.find('"',at)-at); const auto s=table.find("\"speed\":",at), next=table.find("\"file\":\"",at); if (s>next || !done.insert(name).second) continue; ++seen; for (bool race:{false,true}) run(name,a[i+1]+"/"+name+".glb.gz",std::strtod(table.c_str()+s+8,nullptr),raw,race); }
    }
    check(seen>0,"nobody was looked at"); std::printf("%s\n",bad ? "FAILED" : "ok"); return bad ? 1 : 0;
}

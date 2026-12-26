// Bodies without legs on hilly ground, measured on the joints and the skin of the models themselves: every part goes along its own length and never
// aside, the belly lies on the ground, who halts lies still, the body keeps its length and goes round a stone.
//   crawl_check [--raw] TABLE.json FOLDER [TABLE.json FOLDER ...]      every "file" of a table that crawls, at its "speed"
// --raw: the clip alone, without Crawl.h, to see what it does.
#include "BodyFile.h"
#include "Crawl.h"
#include <cstdio>
#include <set>

using namespace genesis; using namespace genesis::world; using namespace aiverse::render; using planet::Vec; using namespace bodyfile;

namespace {
int bad=0, seen=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("  FAIL %s\n",what.c_str()); } }
double part(std::vector<double> v, double p) { if (v.empty()) return 0; std::sort(v.begin(),v.end()); return v[std::size_t(p*double(v.size()-1))]; }

void run(const std::string& name, const std::string& path, double speed, bool raw) {
    Read r; if (!read(body(path),r)) { check(false,name+": cannot be read"); return; } auto& m=r.m;
    Pose rest; for (const auto& n:m.nodes) { NodePose p; p.t=n.t; p.r=n.r; p.s=n.s; rest.push_back(p); }
    int walk=-1, idle=-1; for (int i=0;i<int(m.clips.size());++i) { if (m.clips[std::size_t(i)].name=="Walk") walk=i; if (m.clips[std::size_t(i)].name=="Idle") idle=i; } if (walk<0) return;
    Tread::Rig legs; for (int i=0;i<int(m.nodes.size());++i) Tread::leg(m,i,legs);
    const auto skin=[&](const auto& take) { for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>0) take(p.at,p.joint[c],double(p.weight[c])); };
    const auto& clip=m.clips[std::size_t(walk)]; const double stride=speed*clip.duration; const auto rig=Crawl::make(m,rest,&clip,stride,legs,skin); if (!rig.any()) return; ++seen;
    const std::size_t n=rig.joints.size(); const double L=rig.length, thick=rig.joints[rig.neck/2].high, dt=1/60.;
    // The underside of every joint that lies on the ground.
    std::vector<std::vector<const Read::Point*>> belly(rig.neck); for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>.5f) for (std::size_t i=0;i<rig.neck;++i) if (m.skins[0].joints[std::size_t(p.joint[c])]==rig.joints[i].node && p.at.y<rig.joints[i].low+.25*rig.joints[i].high) belly[i].push_back(&p);
    const Hills hills{L*.35}; const double leg=std::max(5.,1.6*L/speed);
    for (const bool stone:{false,true}) { if (stone && raw) break;
        Vec dir{0,0,1}; double yaw=.4, phase=0, blend=1; Crawl::State st; std::vector<mat4> w; std::vector<double> aside, still, hang, sink, keeps; double swing=0, near=1e9, jump=0, off=0; int turns=0, frames=0; std::vector<Vec> before, led; bool walks=true;
        const Vec E0=planet::normalize(planet::cross({0,1,0},dir)), N0=planet::cross(dir,E0), W0=N0*std::cos(yaw)+E0*std::sin(yaw); const double big=.13*L; const Vec rock=hills.point(dir+(W0*(1.35*L))*(1/R));
        const auto solid=[&](Vec from, Vec to, double far) { if (!stone) return -1.; const Vec o=from-rock; const double b=planet::dot(o,to), c=planet::dot(o,o)-big*big, q=b*b-c; if (q<0) return -1.; const double t=-b-std::sqrt(q); return t>0 && t<far ? t : -1.; };
        for (double t=0;t<leg*(stone ? 2 : 4);t+=dt,++frames) { const int stage=stone ? 0 : int(t/leg); const bool goes=stage%2==0; if (goes!=walks) { walks=goes; blend=0; } blend=std::min(1.,blend+dt/.8); const double e=blend*blend*(3-2*blend), going=walks ? e : 1-e;
            if (stage==2) yaw+=std::min(.55,1.6*speed/L)*dt*going; const auto way_=[&] { const Vec e_=planet::normalize(planet::cross({0,1,0},dir)); return planet::cross(dir,e_)*std::cos(yaw)+e_*std::sin(yaw); }; dir=planet::normalize(dir+way_()*(speed*going*dt/R)); phase+=speed*going*dt/stride;
            Pose now=rest, then=rest; sampleClip(clip,float((phase-std::floor(phase))*clip.duration),now); if (idle>=0) sampleClip(m.clips[std::size_t(idle)],float(std::fmod(t,double(m.clips[std::size_t(idle)].duration))),then); for (std::size_t i=0;i<now.size();++i) { now[i].t=then[i].t+(now[i].t-then[i].t)*float(going); now[i].r=nlerp(then[i].r,now[i].r,float(going)); }
            worldMatrices(m,now,w); const Vec W=way_(); double h0=0, h1=0; hills(planet::normalize(dir+W*(.28*L/R)),h0,nullptr); hills(planet::normalize(dir-W*(.28*L/R)),h1,nullptr); Tread::Body b{dir,planet::cross(dir,W),W,R,1,(h0+h1)/2,(h0-h1)/(.56*L),0}; const auto ax=Tread::axes(b);
            if (!raw) Crawl::crawl(m,rig,st,b,ax,going,5,10+t,hills,solid,rest,now,w);
            const auto out=[&](Vec q) { return ax.root+ax.side*q.x+ax.up*q.y+ax.fore*q.z; }; std::vector<Vec> at, fore; for (const auto& j:rig.joints) { const mat4& a=w[std::size_t(j.node)]; at.push_back(out(Tread::point(a))); }
            for (std::size_t i=0;i<n;++i) { const Vec d=i ? at[std::min(i+1,n-1)]-at[i-1] : (at[1]-at[0])*3.-(at[2]-at[1]); fore.push_back(planet::normalize(d-dir*planet::dot(d,dir))); }
            // Aside of where it points halfway between two pictures: a small one that is quick turns by a good part of a bend in one of them.
            if (t>1) { for (std::size_t i=0;i<rig.neck;++i) { Vec d=at[i]-before[i]; d=d-dir*planet::dot(d,dir); const double gone=planet::length(d); jump=std::max(jump,gone/(speed*dt)); if (going>.98) { const Vec on=planet::normalize(led[i]+fore[i]); aside.push_back(planet::length(d-on*planet::dot(d,on))/(speed*dt)); } if (going<.001) still.push_back(gone/L); }
                for (std::size_t i=0;i+1<rig.neck;++i) keeps.push_back(std::fabs(planet::length(at[i+1]-at[i])/std::hypot(rig.joints[i].gap,rig.joints[i+1].high-rig.joints[i].high)-1));
                if (frames%6==0) { std::vector<mat4> bones; for (std::size_t i=0;i<m.skins[0].joints.size();++i) bones.push_back(modelSkinJointMatrix(m.skins[0],i,w)); for (const auto& v:belly) { double low=1e9; for (const auto* p:v) { float3 q{}; for (int c=0;c<4;++c) if (p->weight[c]>0) q=q+bones[std::size_t(p->joint[c])].transformPoint(p->at)*p->weight[c]; const Vec o=out({q.x,q.y,q.z}); low=std::min(low,planet::length(o)-R-hills.at(planet::normalize(o))); } if (low<1e8) { hang.push_back(low/thick); sink.push_back(-low/thick); } } }
                if (stone) for (const auto& p:at) near=std::min(near,planet::length(p-rock)-big); }
            // Bends of the body: how often it crosses the line from its tail to its head.
            if (t>1 && stage==0 && !stone) { const Vec line=planet::normalize(at[rig.neck-1]-at[0]), side=planet::normalize(planet::cross(dir,line)); int c=0; double last=0; for (std::size_t i=1;i<rig.neck;++i) { const Vec d=at[i]-at[i-1]; const double s=planet::dot(d,side); if (s*last<0) ++c; if (s!=0) last=s; swing=std::max(swing,std::fabs(planet::dot(at[i]-at[0],side))/L); } turns=std::max(turns,c); }
            off=std::max(off,planet::length(at[n/2]-hills.point(dir))/L); before=at; led=fore; }
        if (stone) { std::printf("%-34s a stone of %.2f m: %+.2f m off it\n",name.c_str(),big*2,near-rig.joints[rig.neck/2].wide); check(near>rig.joints[rig.neck/2].wide*.6,name+": it goes through a stone"); continue; }
        std::printf("%-34s %5.2f m, %.2f m/s  aside %.3f  at rest %.5f  hang %+.3f  sink %+.3f  length %.3f  bends %d of %.3f  jump %.2f  off %.2f\n",name.c_str(),L,speed,part(aside,.99),part(still,.999),part(hang,.99),part(sink,.99),part(keeps,.99),turns,swing,jump,off);
        if (raw) continue;
        check(part(aside,.99)<.10,name+": it slides aside"); check(part(still,.999)<4e-4,name+": it slides at rest"); check(part(hang,.99)<.35,name+": the belly hangs"); check(part(sink,.99)<.45,name+": the belly sinks"); check(part(keeps,.99)<.08,name+": it stretches"); check(turns>=2 && swing>(L>12 ? .03 : .06),name+": no waves"); check(jump<2.6,name+": it leaps"); check(off<.6,name+": it is not where the herd takes it to be");
    }
}
}

int main(int argc, char** argv) {
    std::vector<std::string> a(argv+1,argv+argc); const bool raw=!a.empty() && a[0]=="--raw"; if (raw) a.erase(a.begin());
    for (std::size_t i=0;i+1<a.size();i+=2) { const std::string table=slurp(a[i]); std::set<std::string> done;
        for (std::size_t at=0;(at=table.find("\"file\":\"",at))!=std::string::npos;) { at+=8; const std::string name=table.substr(at,table.find('"',at)-at); const auto s=table.find("\"speed\":",at); if (s==std::string::npos || !done.insert(name).second) continue; run(name,a[i+1]+"/"+name+".glb.gz",std::strtod(table.c_str()+s+8,nullptr),raw); } }
    check(seen>0,"nobody crawls"); std::printf("%d bodies, %s\n",seen,bad ? "FAILED" : "ok"); return bad ? 1 : 0;
}

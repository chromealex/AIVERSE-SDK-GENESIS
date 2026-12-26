// Feet of the walking bodies on hilly ground, measured on the soles of the models themselves: they neither slide nor hang nor sink,
// neighbouring legs are not in the air together while a body stands, and the trunk stays over them.
//   tread_check [--raw] TABLE.json FOLDER [TABLE.json FOLDER ...]      every "file" of a table that has legs, at its "speed"
//   tread_check [--raw] BODY.glb SPEED                                  one body, .glb or .glb.gz
// Then the same at the run that Moves.h makes from the walk, and lying down.
// Sixty pictures a second, or sixteen a step for those that step oftener than four times a second: a leg of three centimetres takes thirty steps a second, and no film of sixty pictures shows where its feet stand.
// --raw: the clips alone, without Tread.h, to see what it does. --stones: ground strewn with stones as high as a step, which the feet come down on (Rocks.h).
#include "BodyFile.h"
#include "Habits.h"
#include "Moves.h"
#include "../planet/Tracks.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

using namespace genesis; using namespace genesis::world; using namespace aiverse::render; using planet::Vec; using namespace bodyfile;

namespace {
int bad=0; bool strewn=false;
/// The hills, and where they are strewn the tops of small stones on them.
struct Ground : Hills { double step=0;
    double at(Vec d) const { const double h=Hills::at(d); if (!strewn) return h; const double gap=.55*leg, x=d.x*R/gap, y=d.y*R/gap; double top=0;
        for (int j=int(std::floor(y))-1;j<=int(std::floor(y))+1;++j) for (int i=int(std::floor(x))-1;i<=int(std::floor(x))+1;++i) { const auto dice=[&](unsigned k) { unsigned v=unsigned(i)*73856093u^unsigned(j)*19349663u^k*83492791u; v=(v^v>>15)*0x2c1b3c6du; v=(v^v>>12)*0x297a2d39u; return (v^v>>15)/4294967296.; };
            if (dice(1)>.3) continue; const Vec foot=planet::normalize(Vec{(i+dice(2))*gap/R,(j+dice(3))*gap/R,1}); const double tall=step*(.15+.85*dice(4)); top=std::max(top,Boulder::over({{foot*(R+h),tall*(1+.5*dice(5)),tall}},d,R+h)); }
        return h+top; }
    bool operator()(Vec d, double& h, Vec* up) const { Hills::operator()(d,h,up); h=at(d); return true; } };
/// Level ground that takes the prints of heavy feet, and how it lies at a point: on the wall of a print it is steep.
struct Trail { struct Ball final : planet::Surface { double radius() const override { return R; } double height(Vec,double) const override { return 0; } double sea() const override { return -1e30; } void fill(const planet::Tile&, int, double*, planet::Cover*) const override {} };
    std::unique_ptr<planet::Surface> ground=planet::Tracks::bare(std::make_unique<Ball>()); double grain=.012; planet::Tracks& tracks() { return static_cast<planet::Tracks&>(*ground); }
    double at(Vec d) const { return ground->height(planet::normalize(d),grain); }
    bool operator()(Vec d, double& h, Vec* up) const { h=at(d); if (up) { const double e=grain/R; const Vec a=planet::normalize(planet::cross({0,1,0},d)), b=planet::cross(d,a); *up=planet::normalize(d-a*((at(d+a*e)-at(d-a*e))/(2*grain))-b*((at(d+b*e)-at(d-b*e))/(2*grain))); } return true; } };
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("  FAIL %s\n",what.c_str()); } }
void run(std::string name, const std::string& path, double speed, bool raw, bool race=false) {
    Read r; if (!read(body(path),r)) { check(false,name+": cannot be read"); return; } auto& m=r.m;
    Pose rest; for (const auto& n:m.nodes) { NodePose p; p.t=n.t; p.r=n.r; p.s=n.s; rest.push_back(p); }
    int walk=-1, idle=-1; for (int i=0;i<int(m.clips.size());++i) { if (m.clips[std::size_t(i)].name=="Walk") walk=i; if (m.clips[std::size_t(i)].name=="Idle") idle=i; }
    Tread::Rig rig; for (int i=0;i<int(m.nodes.size());++i) Tread::leg(m,i,rig); if (!rig.any() || walk<0) return;
    const auto skin=[&](const auto& take) { for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>0) take(p.at,p.joint[c],double(p.weight[c])); };
    double top=0; for (const auto& p:r.points) top=std::max(top,double(p.at.y)); Tread::measure(m,rest,&m.clips[std::size_t(walk)],speed,top,skin,rig); if (!rig.any()) return;      // it crawls, and what looked like a leg drags behind
    const double picture=std::min(1/60.,double(m.clips[std::size_t(walk)].duration)/16);
    if (race) {
        std::vector<mat4> at; worldMatrices(m,rest,at); std::vector<quat> own; for (const auto& a:at) own.push_back(rotationOf(a)); const double pace=speed; auto v=Moves::make(m,rest,own,rig,walk,speed,skin); if (rig.legs.size()<2 || rig.ends()) return; check(v.clip>=0,name+": no run"); if (v.clip<0) return; walk=v.clip; speed=v.speed; rig=v.rig; name+=" runs";
        check(speed>pace*1.4 && speed<pace*7,name+": at "+std::to_string(speed)+" m/s after a walk of "+std::to_string(pace));
        if (v.lies()) { std::vector<mat4> w; worldMatrices(m,v.down,w); double high=0; std::vector<double> ys; for (const auto& p:r.points) { float3 q{}; for (int c=0;c<4;++c) if (p.weight[c]>0) q=q+modelSkinJointMatrix(m.skins[0],std::size_t(p.joint[c]),w).transformPoint(p.at)*p.weight[c]; ys.push_back(q.y); high=std::max(high,double(q.y)); } std::sort(ys.begin(),ys.end());
            check(ys[ys.size()/20]>-.18*top && ys[ys.size()/33]<.08*top && high<top*.97,name+": it does not lie on the ground, "+std::to_string(ys[ys.size()/20]/top)+" "+std::to_string(high/top)); }
    }
    if (std::getenv("TREAD_LEGS")) for (const auto& l:rig.legs) { std::printf("  %-8s tip %.3f %.3f %.3f base %.3f air %.2f ",m.nodes[std::size_t(l.foot)].name.c_str(),l.at.x,l.at.y,l.at.z,l.base,l.air); for (bool on:l.stands) std::printf("%c",on ? '#' : '.'); std::printf("\n"); }
    // A foot that is to come down at a given place: the body is led so that it does (World::lead).
    if (!race && rig.legs.size()==4) for (const bool left:{true,false}) {      // a body is led at a walk
        const auto pose=[&](double ph)->const Pose& { static Pose p; p=rest; const auto& c=m.clips[std::size_t(walk)]; aiverse::render::sampleClip(c,float((ph-std::floor(ph))*c.duration),p); return p; }; const auto f=Tread::fall(m,rig,left,false,pose);
        const bool stilts=rig.ends(); if (stilts && (f.leg<0 || (f.left>0)!=left || f.fore<=0)) continue;      // a body that grew may have all its feet on one side of its middle
        check(f.leg>=0 && (f.left>0)==left && f.fore>0,name+": no forefoot on that side"); if (f.leg<0) continue;
        const Vec up{0,0,1}, way{0,1,0}, flank=planet::cross(up,way); const double stride=speed*m.clips[std::size_t(walk)].duration, at=3; Tread::State st; Pose now; std::vector<mat4> w; Vec first{}; double stood=-1; bool was=true;
        for (double t=0;t<at+.4*m.clips[std::size_t(walk)].duration;t+=picture) { const double walked=(t-at)*speed; const Vec dir=planet::normalize(up+(way*(walked-f.fore)-flank*f.left)*(1/R)); now=pose(f.phase+walked/stride+64); worldMatrices(m,now,w); Tread::Body b{dir,planet::cross(dir,way),way,R,1,0,0,0};
            Tread::tread(m,rig,st,b,1,f.phase+walked/stride+64,t,[](Vec, double& h, Vec* n) { h=0; if (n) *n=Vec{0,0,1}; return true; },now,w); const auto& s=st.legs[std::size_t(f.leg)]; if (s.down && !was && std::fabs(t-at)<std::fabs(stood-at)) { stood=t; first=s.hold; } was=s.down; }
        check(std::fabs(stood-at)<.05,name+": the foot does not stand at the time asked for"); check(planet::length(first-up*R)<.06*rig.legs[0].reach,name+": nor at the place");
        // The ground gives way under it by a print's depth: it goes down with it and is not lifted again.
        st={}; int up_=0; for (double t=0;t<at+.45*m.clips[std::size_t(walk)].duration;t+=picture) { const double walked=(t-at)*speed; const Vec dir=planet::normalize(up+(way*(walked-f.fore)-flank*f.left)*(1/R)); now=pose(f.phase+walked/stride+64); worldMatrices(m,now,w); Tread::Body b{dir,planet::cross(dir,way),way,R,1,0,0,0};
            const double soft=.045*rig.legs[0].reach/1.3; Tread::tread(m,rig,st,b,1,f.phase+walked/stride+64,t,[&](Vec, double& h, Vec* n) { h=-soft*std::clamp((t-at)*6,0.,1.); if (n) *n=Vec{0,0,1}; return true; },now,w); if (t>at+.05) up_+=st.legs[std::size_t(f.leg)].own; }
        check(up_==0,name+": the foot comes up again out of its print");
        // It walks in prints of its own, the hind foot on that of the fore one (World::lead): every sole lies level, no deeper than the print and not over it.
        if (stilts || !left) continue; double most=0, deep=0, over=0; const double tall=rig.legs[0].reach, size=tall/1.36; Trail trail; trail.grain=.012*size; struct Due { Vec at; double t; bool hind; int side; }; std::vector<Due> dues; const double cycle=m.clips[std::size_t(walk)].duration;
        for (const bool hind:{false,true}) for (const bool side:{false,true}) { const auto g=Tread::fall(m,rig,side,hind,pose); if (g.leg<0) continue; for (int i=-2;i<=3;++i) { const double t=(g.phase-f.phase+i)*cycle; dues.push_back({planet::normalize(up+(way*(speed*t+g.fore+g.ahead-f.fore-planet::Tracks::sole(hind).middle*size)+flank*(g.left+g.aside-f.left))*(1/R)),at+t,hind,side ? 1 : -1}); } }
        st={}; double high=0, slope=0, lean=0; for (double t=std::max(0.,at-2*cycle);t<at+2*cycle;t+=picture) { std::erase_if(dues,[&](const Due& d) { if (t<d.t-.03) return false; trail.tracks().paw(d.at,0,d.hind,d.side,size); return true; }); const double walked=(t-at)*speed; const Vec dir=planet::normalize(up+(way*(walked-f.fore)-flank*f.left)*(1/R)); now=pose(f.phase+walked/stride+64); worldMatrices(m,now,w);
            Tread::Body b{dir,planet::cross(dir,way),way,R,1,high,slope,lean}; const auto ax=Tread::tread(m,rig,st,b,1,f.phase+walked/stride+64,t,trail,now,w); high=b.height; slope=b.slope; lean=b.lean; if (t<at-cycle) continue;
            for (std::size_t i=0;i<rig.legs.size();++i) { const auto& s=st.legs[i]; const auto& l=rig.legs[i]; if (!s.down || t-s.stood<.15*cycle || !l.down(f.phase+walked/stride+.03)) continue; most=std::max(most,std::acos(std::min(1.,planet::dot(s.lies,b.up)))*180/planet::kPi); double low=1e9, floor=1e9; for (const auto& e:l.edge) { const float3 q=w[std::size_t(l.foot)].transformPoint(e); const Vec p=ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); low=std::min(low,planet::length(p)-R); floor=std::min(floor,trail.at(p)); } deep=std::max(deep,(floor-low)/tall); over=std::max(over,(low-floor)/tall); } }
        if (std::getenv("TREAD_PRINTS")) std::printf("  in its prints: turned %.1f degrees, deeper by %.3f, over them by %.3f of a leg\n",most,deep,over);
        check(most<12,name+": a sole does not lie level in its print, "+std::to_string(most)+" degrees"); check(deep<.03,name+": a foot goes deeper than its print, "+std::to_string(deep)); check(over<.04,name+": a foot hangs over its print, "+std::to_string(over));
    }
    // The foot: what hangs on its bones alone.
    std::vector<std::vector<const Read::Point*>> soles, unders; double leg=0;      // unders: what touches the ground, as Tread.h takes it, also where the foot shares it with the leg
    for (const auto& l:rig.legs) { leg=std::max(leg,l.reach); std::set<int> own; std::vector<int> todo{l.foot}; while (!todo.empty()) { const int n=todo.back(); todo.pop_back(); own.insert(n); for (int c:m.nodes[std::size_t(n)].children) todo.push_back(c); }
        std::vector<const Read::Point*> all, most, half; for (const auto& p:r.points) { float w=0; for (int c=0;c<4;++c) if (own.contains(m.skins[0].joints[std::size_t(p.joint[c])])) w+=p.weight[c]; if (w>.97f) all.push_back(&p); else { if (w>.85f) most.push_back(&p); if (w>=.5f) half.push_back(&p); } }
        if (all.empty()) all=most;      // the skin of a small foot goes over into that of the leg, no place of it is its own alone
        soles.push_back(all); unders.push_back(half); check(!all.empty(),name+": a foot without a sole"); }
    const Ground hills{{leg},Habits::step(top)}; const auto& clip=m.clips[std::size_t(walk)]; const double stride=speed*clip.duration, turn=std::min(.55,.5*speed/leg), dt=race ? 1/60. : picture;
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
        for (std::size_t i=0;i<n;++i) { if (soles[i].empty()) { feet[i]={}; down.push_back(st.legs[i].down); continue; } double low=1e9; const auto place=[&](const Read::Point& p, double& gap) { float3 q{}; for (int c=0;c<4;++c) if (p.weight[c]>0) q=q+bones[std::size_t(p.joint[c])].transformPoint(p.at)*p.weight[c];
                const Vec at=ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); gap=planet::length(at)-R-hills.at(planet::normalize(at)); return at; };
            for (const auto* p:soles[i]) { double gap=0; feet[i].push_back(place(*p,gap)); low=std::min(low,gap); } for (const auto* p:unders[i]) { double gap=0; place(*p,gap); low=std::min(low,gap); }
            const auto& l=rig.legs[i]; double least=1e9; if (t>1) for (std::size_t k=0;k<feet[i].size();++k) least=std::min(least,planet::length(feet[i][k]-before[i][k])); down.push_back(st.legs[i].down); stretch=std::max(stretch,planet::length(Tread::point(w[std::size_t(l.c)])-Tread::point(w[std::size_t(l.a)]))/l.reach);
            if (t>1 && down[i]) { ++planted; gaps.push_back(low/leg); if (was[i]) slips.push_back(least/leg); }
            if (t>1) { jump=std::max(jump,least/leg); air+=!down[i]; downs+=1; if (!down[i] && !st.legs[(i+1)%n].down && going<.02 && n>2) ++pairs; } }
        if (t>1) still=std::max(still,planet::length(ax.root-root)-speed*going*dt); root=ax.root; before=feet; was=down;
    }
    if (!raw) {     // four pictures a second, and a film that is wound: the body is far on in the next one, and whoever stands there stands on the ground, or on the edge of a stone, half of the sole beside it
        double high=-1e9; const Vec from=b.up, way=b.way; for (int i=1;i<=24;++i) { const double gone=i<=12 ? speed*i*.25 : speed*3+i*7.3*leg, ph=phase+gone/stride, at=10+legTime*4+(i<=12 ? i*.25 : 3+(i-12)*dt); now=rest; sampleClip(clip,float((ph-std::floor(ph))*clip.duration),now); worldMatrices(m,now,w);
            b.up=planet::normalize(from+way*(gone/R)); Tread::Axes ax=Tread::tread(m,rig,st,b,1,ph,at,hills,now,w); for (std::size_t k=0;k<rig.legs.size();++k) if (st.legs[k].down) { double low=1e9; for (const auto& e:rig.legs[k].edge) { const float3 q=w[std::size_t(rig.legs[k].foot)].transformPoint(e); const Vec p=ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); low=std::min(low,(planet::length(p)-R-hills.at(planet::normalize(p)))/leg); } if (low<1e8) high=std::max(high,low); } }
        check(high<(strewn ? .15 : .10),name+": feet hang after a leap, "+std::to_string(high)); b.up=from; st={};
        for (int i=0;i<3;++i) { now=rest; worldMatrices(m,now,w); Tread::tread(m,rig,st,b,0,phase,10+legTime*4-dt*(3-i),hills,now,w); }
    }
    if (!raw) {     // finer ground arrives under a standing body: it is up there at once, not wading in it
        const double lift=.6*leg, was=b.height; const auto raised=[&](Vec d, double& h, Vec* up) { const bool there=hills(d,h,up); h+=lift; return there; };
        for (int i=1;i<=int(std::lround(1/(6*dt)));++i) { now=rest; worldMatrices(m,now,w); Tread::tread(m,rig,st,b,0,phase,10+legTime*4+i*dt,raised,now,w); }
        check(std::fabs(b.height-was-lift)<.12*leg,name+": the body stays in ground that was drawn anew");
    }
    if (!raw && !strewn && !race && rig.legs.size()==4 && !rig.ends()) {     // it wheels round on the spot, as fast as a body of its size can and slower where short legs stand far apart: the feet go a longer way round and reach less, and goes on standing: the soles stay where they are and do not turn on the ground, two legs side by side are never in the air, no foot is left behind
        double wide=0; for (const auto& l:rig.legs) wide=std::max(wide,double(std::hypot(l.at.x,l.at.z))); const double reach=std::min(1.,1.1*leg/wide), most=1.15*std::sqrt(1.55/leg)*reach*reach, whole=2.4, round=1/60.*std::min(1.,std::sqrt(leg/1.55)); Tread::State s; Tread::Body c=b; Vec way=b.way, last[4][2]; std::array<bool,4> on{}; double w_=0, gone=0, slide=0, behind=0, far=0; int steps=0, both=0; const Vec dir=b.up;
        for (double t=0;t<std::max(14*std::sqrt(leg/1.55),1.5*whole/most+2*std::sqrt(leg/1.55));t+=round) { const bool turns=t>.5*std::sqrt(leg/1.55) && gone<whole; const double left=whole-gone; w_+=std::clamp((turns ? std::min(most,std::sqrt(2*most*left)) : 0)-w_,-2.2*most*most*round/1.15,2.2*most*most*round/1.15); w_=std::max(0.,w_); const double by=w_*round; gone+=by; way=planet::normalize(way*std::cos(by)+planet::cross(dir,way)*std::sin(by));
            now=rest; worldMatrices(m,now,w); c.up=dir; c.way=way; c.flank=planet::cross(dir,way); const auto still_=w; const Tread::Axes ax=Tread::tread(m,rig,s,c,0,0,40+t,hills,now,w);
            for (std::size_t i=0;i<4;++i) { const auto& l=rig.legs[i]; const auto spot=[&](const float3& e) { const float3 q=w[std::size_t(l.foot)].transformPoint(e); return ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); }; const Vec p[2]{spot(l.tip),spot(l.edge[0])};
                const bool down=s.legs[i].down; if (down && on[i] && t>.2) for (int k=0;k<2;++k) slide=std::max(slide,planet::length(p[k]-last[i][k])/leg); if (!down && on[i]) ++steps; if (!down && !s.legs[(i+1)%4].down) ++both; last[i][0]=p[0]; last[i][1]=p[1]; on[i]=down;
                far=std::max(far,planet::length(Tread::point(w[std::size_t(l.c)])-Tread::point(w[std::size_t(l.a)]))/l.reach); const float3 q=still_[std::size_t(l.foot)].transformPoint(l.tip); const Vec at=ax.root+ax.side*double(q.x)+ax.fore*double(q.z), d=s.legs[i].hold-at; behind=std::max(behind,planet::length(d-dir*planet::dot(d,dir))/leg); } }
        std::printf("%-46s wheels at %.0f degrees a second: %d steps, slide %.4f, behind %.2f, stretch %.3f\n",name.c_str(),most*180/planet::kPi,steps,slide,behind,far);
        check(gone>.98*whole,name+": it does not come round"); check(steps>=8,name+": it turns without stepping"); check(both==0,name+": legs side by side are in the air as it turns"); check(slide<.02,name+": soles slide or turn on the ground as it turns, "+std::to_string(slide)); check(behind<.62,name+": a foot is left behind in the turn, "+std::to_string(behind));
    }
    if (!raw && !race) {     // it stands and puts its weight from these legs on those (src/Standing.h): the trunk goes, the soles stay
        const double kg=70*std::pow(leg/.9,3), whole=3*aiverse::genesis::standing::shifts(kg), tick=std::max(1/60.,whole/2400); Tread::State s; Tread::Body c=b; std::vector<Vec> last(rig.legs.size()); double slide=0, low=1e9, high=-1e9, taut=0; int lifts=0;
        for (double t=0;t<whole;t+=tick) { now=rest; worldMatrices(m,now,w); const auto y=aiverse::genesis::standing::sway(kg,leg,9.81,t,7); if (t>1) { low=std::min(low,y.side); high=std::max(high,y.side); } c.sway={y.side,y.up,y.fore}; const Tread::Axes ax=Tread::tread(m,rig,s,c,0,0,40+t,hills,now,w);
            for (std::size_t i=0;i<rig.legs.size();++i) { const auto& l=rig.legs[i]; const float3 q=w[std::size_t(l.foot)].transformPoint(l.tip); const Vec p=ax.root+ax.side*double(q.x)+ax.up*double(q.y)+ax.fore*double(q.z); if (t>1) { if (s.legs[i].down) slide=std::max(slide,planet::length(p-last[i])/leg); else ++lifts; } last[i]=p; taut=std::max(taut,planet::length(Tread::point(w[std::size_t(l.c)])-Tread::point(w[std::size_t(l.a)]))/l.reach); } }
        std::printf("%-46s stands, the weight goes %.3f of the leg over in %.0f s: slide %.4f, lifts %d, stretch %.3f\n",name.c_str(),(high-low)/leg,whole,slide,lifts,taut);
        check(high-low>.02*leg,name+": it stands like a post"); check(slide<.004,name+": soles slide as it shifts its weight, "+std::to_string(slide)); check(lifts==0,name+": it steps as it shifts its weight");
    }
    std::sort(gaps.begin(),gaps.end()); std::sort(slips.begin(),slips.end()); const auto part=[](const std::vector<double>& v, double p) { return v.empty() ? 0 : v[std::size_t(p*double(v.size()-1))]; };
    slip=part(slips,.99); hang=part(gaps,.99); sink=part(gaps,.01);
    std::printf("%-46s %2zu legs %5.2f m  slip %.4f  hang %+.4f  sink %+.4f  jump %.3f  stretch %.3f  in the air %.2f  body %.4f  %.1f us\n",name.c_str(),rig.legs.size(),leg,slip,hang,sink,jump,stretch,air/std::max(1,downs),still/leg,spent/frames);
    if (raw) return;
    if (strewn) {      // a foot that has just come down still settles on its stone, so the bounds are wider
        check(slip<.016,name+": feet slide on stones"); check(jump<.2+speed*dt*6/leg,name+": a foot jumps on stones"); check(still/leg<.06,name+": the trunk jumps on stones"); return; }
    check(slip<(race ? .008 : .004),name+": feet slide"); check(hang<(race ? .035 : .03),name+": feet hang"); check(sink>-.03,name+": feet sink"); check(jump<.12+speed*dt*6/leg,name+": a foot jumps"); check(pairs==0,name+": neighbouring legs are in the air at rest"); check(still/leg<(race ? .04 : .02),name+": the trunk jumps"); check(planted>0,name+": nobody stands");
}
}

int main(int argc, char** argv) {
    std::vector<std::string> a(argv+1,argv+argc); strewn=!a.empty() && a[0]=="--stones"; if (strewn) a.erase(a.begin()); const bool raw=!a.empty() && a[0]=="--raw"; if (raw) a.erase(a.begin()); int seen=0;
    for (std::size_t i=0;i+1<a.size();i+=2) {
        if (a[i].find(".glb")!=std::string::npos) { ++seen; run(a[i],a[i],std::stod(a[i+1]),raw); run(a[i],a[i],std::stod(a[i+1]),raw,true); continue; }
        const std::string table=slurp(a[i]); std::set<std::string> done;      // by the text: looks carry their own files and speeds
        for (std::size_t at=0;(at=table.find("\"file\":\"",at))!=std::string::npos;) { at+=8; const std::string name=table.substr(at,table.find('"',at)-at); const auto s=table.find("\"speed\":",at), next=table.find("\"file\":\"",at); if (s>next || !done.insert(name).second) continue; ++seen; for (bool race:{false,true}) run(name,a[i+1]+"/"+name+".glb.gz",std::strtod(table.c_str()+s+8,nullptr),raw,race); }
    }
    check(seen>0,"nobody was looked at"); std::printf("%s\n",bad ? "FAILED" : "ok"); return bad ? 1 : 0;
}

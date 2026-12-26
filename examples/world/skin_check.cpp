// The skin of animals in motion: does a hole open, does a part leave the body, is the skin torn, folded or drawn out? Every clip of every model,
// the run and the pose of lying that Moves.h makes, and a walk over hills with Tread.h, where the ground bends the legs further than the clip does.
//   skin_check [--all] [--show FOLDER] TABLE.json FOLDER [TABLE.json FOLDER ...]      every "file" of a table
//   skin_check [--all] [--show FOLDER] BODY.glb SPEED
// --all: a line for every model, also for those without a fault. --show FOLDER, after it: a picture of the largest hole of each.
//
// Holes are looked for as an eye finds them: the body is drawn from eight sides, and where the nearest surface shows its back one looks into it.
// What does so at rest already (the inside of a mouth) is its look, not a hole; locks of hair and feathers, single leaves with two sides, are left out. That needs nothing known of how a model is made.
#include "BodyFile.h"
#include "Moves.h"
#include "Guard.h"
#include <atomic>
#include <cstdio>
#include <map>
#include <set>
#include <thread>

using namespace genesis; using namespace genesis::world; using namespace genesis::world::bodyfile;

namespace {
struct V { double x=0, y=0, z=0; V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; } V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; } V operator*(double k) const { return {x*k,y*k,z*k}; } };
double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; } double len(V a) { return std::sqrt(dot(a,a)); }

/// The worst of one kind of fault, and where it was seen.
struct Worst { double much=0; std::string where; void take(double q, const std::string& w) { if (q>much) { much=q; where=w; } } };
struct Found { std::string name, error; int points=0, faces=0, parts=0, leaves=0, poses=0; double rest=0; Worst hole, parted, slip, tuft, stretch, fold; };

class Hide {
public:
    Hide(const Read& r, Found& o) : r_(r), o_(o) {
        const std::size_t n=r.points.size(); at0_.resize(n); for (std::size_t i=0;i<n;++i) at0_[i]={r.points[i].at.x,r.points[i].at.y,r.points[i].at.z};
        V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (V p:at0_) { lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)}; hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)}; } size_=len(hi-lo);
        // Points at one place are one point of the skin, whatever their pictures; weights that differ there tear it.
        const double grid=size_*2e-5; std::map<std::array<long long,3>,int> known; one_.resize(n); for (std::size_t i=0;i<n;++i) one_[i]=int(i); for (int f:r.faces) { const auto i=std::size_t(f); const auto k=[&](double v) { return std::llround(v/grid); }; one_[i]=known.try_emplace({k(at0_[i].x),k(at0_[i].y),k(at0_[i].z)},f).first->second; }
        faces_=r.faces; for (std::size_t f=0;f+2<faces_.size();f+=3) { const int a=faces_[f], b=faces_[f+1], c=faces_[f+2]; area_+=len(cross(at0_[std::size_t(b)]-at0_[std::size_t(a)],at0_[std::size_t(c)]-at0_[std::size_t(a)]))*.5; }
        // Parts: what hangs together. A part that touches a larger one has a place there it belongs to.
        std::vector<char> used(n,0); for (int i:faces_) used[std::size_t(i)]=1; std::vector<int> up(n); for (std::size_t i=0;i<n;++i) up[i]=int(i); const auto root=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]=up[std::size_t(up[std::size_t(i)])]; return i; }; for (std::size_t i=0;i<n;++i) up[std::size_t(root(int(i)))]=root(one_[i]); for (std::size_t f=0;f+2<faces_.size();f+=3) for (int e=1;e<3;++e) up[std::size_t(root(faces_[f+std::size_t(e)]))]=root(faces_[f]);
        std::map<int,std::vector<int>> parts; for (std::size_t i=0;i<n;++i) if (one_[i]==int(i) && used[i]) parts[root(int(i))].push_back(int(i)); std::vector<std::vector<int>> all; for (auto& [k,v]:parts) all.push_back(v); std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.size()>b.size(); }); 
        // A leaf: a small part with an open edge. Each belongs to the skin, not to the leaf beside it.
        std::map<int,int> faces, open; { std::map<std::pair<int,int>,int> edges; for (std::size_t f=0;f+2<faces_.size();f+=3) { ++faces[root(faces_[f])]; for (int e=0;e<3;++e) { const int a=one_[std::size_t(faces_[f+std::size_t(e)])], b=one_[std::size_t(faces_[f+std::size_t((e+1)%3)])]; ++edges[{std::min(a,b),std::max(a,b)}]; } } for (const auto& [e,k]:edges) if (k==1) ++open[root(e.first)]; } leaf_.assign(faces_.size()/3,0); const auto thin=[&](int i) { return faces[root(i)]<=60 && open[root(i)]>0; };
        for (std::size_t f=0;f+2<faces_.size();f+=3) if (thin(faces_[f])) { leaf_[f/3]=1; ++o.leaves; } std::stable_partition(all.begin(),all.end(),[&](const auto& v) { return !thin(v[0]); }); std::size_t solid=0; for (const auto& v:all) solid+=!thin(v[0]); o.parts=int(solid);
        const auto bone=[&](int i) { const auto& q=r.points[std::size_t(i)]; int b=0; for (int c=1;c<4;++c) if (q.weight[c]>q.weight[b]) b=c; return q.joint[b]; }; // a claw belongs to its own foot, not to the one beside it
        const auto& joints=r.m.skins[0].joints; std::vector<int> over(joints.size(),-1); for (std::size_t i=0;i<joints.size();++i) for (int p=r.m.nodes[std::size_t(joints[i])].parent;p>=0 && over[i]<0;p=r.m.nodes[std::size_t(p)].parent) if (const auto at=std::find(joints.begin(),joints.end(),p);at!=joints.end()) over[i]=int(at-joints.begin());
        const auto kin=[&](int a, int b) { return a==b || over[std::size_t(a)]==b || (over[std::size_t(a)]>=0 && over[std::size_t(over[std::size_t(a)])]==b); };
        for (std::size_t k=1;k<all.size();++k) {
            // What has its root in the body itself belongs there, and not to the wing before it that lies as near.
            int rooted=0; for (int i:all[k]) for (int j:all[0]) { const V d=at0_[std::size_t(i)]-at0_[std::size_t(j)]; if (dot(d,d)<size_*size_*1.6e-5) { ++rooted; break; } } const bool own=k<solid && rooted>=6; double least=1e9; std::vector<std::pair<double,std::array<int,2>>> tries; const std::size_t step=std::max<std::size_t>(1,all[k].size()/(k<solid ? 160 : 4));
            // First what hangs on its own bone or on the two that carry it: a toe may lie across the toes of the other foot, and belongs to its own. A limb that swings is judged where its joint is: where it comes out of the body wanders over the skin.
            std::map<int,int> on; for (int i:all[k]) ++on[bone(i)]; const auto pivot=[&](int j) { while (over[std::size_t(j)]>=0 && on.contains(over[std::size_t(j)]) && on[over[std::size_t(j)]]*20>int(all[k].size())) j=over[std::size_t(j)]; const mat4& b=r.m.skins[0].inverseBind[std::size_t(j)]; V p; double* o[3]{&p.x,&p.y,&p.z}; for (int c=0;c<3;++c) for (int h=0;h<3;++h) *o[c]-=double(b.at(h,c))*b.at(h,3); return p; };
            // Of two places as near it takes the one on its own bone: the upper end of a sleeve lies against the ribs and goes with the arm.
            for (std::size_t i=0;i<all[k].size();i+=step) { double best=1e9; int to=-1; for (std::size_t q=0;q<solid;++q) if (q!=k) for (int j:all[q]) if (kin(bone(all[k][i]),bone(j))) { const V d=at0_[std::size_t(all[k][i])]-at0_[std::size_t(j)]; if (const double l=dot(d,d)*(bone(all[k][i])==bone(j) ? 1 : 4);l<best) { best=l; to=j; } } if (to>=0) { tries.push_back({std::sqrt(best)+len(at0_[std::size_t(all[k][i])]-pivot(bone(all[k][i]))),{all[k][i],to}}); least=std::min(least,std::sqrt(best)); } }
            if (least>size_*.02) { least=1e9; tries.clear(); for (std::size_t i=0;i<all[k].size();i+=step) { double best=1e9; int to=-1; for (std::size_t q=0;q<(own ? 1 : std::min(k,solid));++q) for (int j:all[q]) { const V d=at0_[std::size_t(all[k][i])]-at0_[std::size_t(j)]; const double l=dot(d,d)*(bone(all[k][i])==bone(j) ? 1 : 4); if (l<best) { best=l; to=j; } } tries.push_back({std::sqrt(best),{all[k][i],to}}); least=std::min(least,std::sqrt(best)); } }
            std::sort(tries.begin(),tries.end()); if (least>size_*.02) continue; auto& to=k<solid ? pairs_ : tufts_; to.emplace_back(); for (std::size_t i=0;i<tries.size() && i<6;++i) to.back().push_back(tries[i].second); }
        rest_=look(at0_); o.rest=*std::max_element(rest_.begin(),rest_.end());
    }
    void pose(const std::vector<mat4>& bones, const std::string& where) {
        const std::size_t n=r_.points.size(); std::vector<V> p(n), nn(n); for (std::size_t i=0;i<n;++i) { const auto& q=r_.points[i]; for (int c=0;c<4;++c) if (q.weight[c]>0) { const mat4& m=bones[std::size_t(q.joint[c])]; const float3 a=m.transformPoint(q.at), z=m.transformPoint({0,0,0}), b=m.transformPoint(r_.normals[i]); p[i]=p[i]+V{a.x,a.y,a.z}*q.weight[c]; nn[i]=nn[i]+V{b.x-z.x,b.y-z.y,b.z-z.z}*q.weight[c]; } }
        ++o_.poses; const auto place=[&](int i) { char t[64]; std::snprintf(t,sizeof t," at %.2f %.2f %.2f",at0_[std::size_t(i)].x,at0_[std::size_t(i)].y,at0_[std::size_t(i)].z); return where+t; };
        for (std::size_t i=0;i<n;++i) if (const double d=len(p[i]-p[std::size_t(one_[i])])/size_;d>o_.parted.much) o_.parted.take(d,place(int(i)));
        // A claw may swing past the thigh beside it and a wing past the wing behind it: a part has left the body only where most of its places have.
        const auto left=[&](const std::vector<std::vector<std::array<int,2>>>& parts, Worst& o) { for (const auto& part:parts) { std::vector<std::pair<double,int>> far; for (const auto& [a,b]:part) far.push_back({std::fabs(len(p[std::size_t(a)]-p[std::size_t(b)])-len(at0_[std::size_t(a)]-at0_[std::size_t(b)]))/size_,a}); std::sort(far.begin(),far.end()); const auto [d,a]=far[(far.size()-1)/3]; if (d>o.much) o.take(d,place(a)); } };
        left(pairs_,o_.slip); left(tufts_,o_.tuft);
        double folded=0, most=0, drawn=0, skin=0, wide=0; int at=0, thin=0; for (std::size_t f=0;f+2<faces_.size();f+=3) { if (leaf_[f/3]) continue; const int* q=&faces_[f]; const auto P=[&](int e) { return p[std::size_t(q[e%3])]; }; const V g=cross(P(1)-P(0),P(2)-P(0)); if (dot(g,nn[std::size_t(q[0])]+nn[std::size_t(q[1])]+nn[std::size_t(q[2])])<0) { folded+=len(g)*.5; if (len(g)>most) { most=len(g); at=q[0]; } }
            double far=0; for (int e=0;e<3;++e) { const double was=len(at0_[std::size_t(q[e])]-at0_[std::size_t(q[(e+1)%3])]), is=len(P(e)-P(e+1)); if (is>size_*.0015) far=std::max(far,is/std::max(was,1e-12)); } skin+=len(g); if (far>4) { drawn+=len(g); if (len(g)>wide) { wide=len(g); thin=q[0]; } } }
        if (drawn/skin>o_.stretch.much) o_.stretch.take(drawn/skin,place(thin));
        if (folded/area_>o_.fold.much) o_.fold.take(folded/area_,place(at));
        const auto seen=look(p); for (int s=0;s<kSides;++s) if (const double d=seen[std::size_t(s)]-rest_[std::size_t(s)];d>o_.hole.much) { o_.hole.take(d,where+", side "+std::to_string(s)); worst_=p; side_=s; }
    }
    /// The pose with the largest hole as a picture: the skin grey, its back red.
    void show(const std::string& path) const { if (worst_.empty()) return; std::vector<std::uint8_t> px; int wide=0; look(worst_,side_,&px,&wide); std::ofstream f(path,std::ios::binary); f<<"P6\n"<<wide<<" "<<wide<<"\n255\n"; f.write(reinterpret_cast<const char*>(px.data()),std::streamsize(px.size())); }
private:
    std::vector<V> worst_; int side_=0;
    static constexpr int kSides=8;
    const Read& r_; Found& o_; std::vector<V> at0_; std::vector<int> one_, faces_; std::vector<std::vector<std::array<int,2>>> pairs_, tufts_; std::vector<char> leaf_; std::vector<double> rest_; double size_=1, area_=0;
    /// Share of the body, seen from every side, where one looks at the back of its skin. Lone points beside an edge do not count.
    std::vector<double> look(const std::vector<V>& p, int only=-1, std::vector<std::uint8_t>* picture=nullptr, int* wide=nullptr) const {
        std::vector<double> o; const int kWide=picture ? 800 : 224; if (wide) *wide=kWide; V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (V q:p) { lo={std::min(lo.x,q.x),std::min(lo.y,q.y),std::min(lo.z,q.z)}; hi={std::max(hi.x,q.x),std::max(hi.y,q.y),std::max(hi.z,q.z)}; } const V mid=(lo+hi)*.5; double far=0;      // the middle of the box: that of the points moves the picture when a lid or a claw gets more of them
        for (V q:p) far=std::max(far,len(q-mid));
        for (int s=0;s<kSides;++s) { if (only>=0 && s!=only) continue; const double yaw=s<6 ? s*3.14159265/3 : 1.1+s, pitch=s<6 ? .12 : s==6 ? 1.1 : -1.0; const V to{std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)}, side{std::cos(yaw),0,-std::sin(yaw)}, up=cross(to,side); const double k=kWide*.5/far;
            std::vector<float> deep(std::size_t(kWide*kWide),-1e9f), hind=deep, fore=deep; std::vector<char> back(deep.size(),0); std::vector<std::uint8_t> light(picture ? deep.size() : 0); std::vector<std::array<double,3>> q(p.size()); for (std::size_t i=0;i<p.size();++i) { const V d=p[i]-mid; q[i]={dot(d,side)*k+kWide*.5,dot(d,up)*k+kWide*.5,dot(d,to)}; }
            for (std::size_t f=0;f+2<faces_.size();f+=3) { if (leaf_[f/3]) continue; const auto &a=q[std::size_t(faces_[f])], &b=q[std::size_t(faces_[f+1])], &c=q[std::size_t(faces_[f+2])]; const double all=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1]); if (std::fabs(all)<1e-9) continue; const int x0=std::max(0,int(std::floor(std::min({a[0],b[0],c[0]})))), x1=std::min(kWide-1,int(std::max({a[0],b[0],c[0]}))), y0=std::max(0,int(std::floor(std::min({a[1],b[1],c[1]})))), y1=std::min(kWide-1,int(std::max({a[1],b[1],c[1]})));
                for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const double X=x+.5, Y=y+.5, u=((X-a[0])*(c[1]-a[1])-(c[0]-a[0])*(Y-a[1]))/all, v=((b[0]-a[0])*(Y-a[1])-(X-a[0])*(b[1]-a[1]))/all; if (u<0 || v<0 || u+v>1) continue; const float z=float(a[2]*(1-u-v)+b[2]*u+c[2]*v); const auto i=std::size_t(y*kWide+x); (all<0 ? hind : fore)[i]=std::max((all<0 ? hind : fore)[i],z); if (z>deep[i]) { deep[i]=z; if (picture) { const V g=cross(p[std::size_t(faces_[f+1])]-p[std::size_t(faces_[f])],p[std::size_t(faces_[f+2])]-p[std::size_t(faces_[f])]); light[i]=std::uint8_t(90+110*std::fabs(dot(g,to))/std::max(len(g),1e-12)); } } } }
            for (std::size_t i=0;i<deep.size();++i) back[i]=hind[i]>fore[i]+float(size_)*2e-4f;      // a leaf with two sides in one place shows its face
            int body=0, holes=0; for (int y=1;y+1<kWide;++y) for (int x=1;x+1<kWide;++x) { const auto i=std::size_t(y*kWide+x); if (deep[i]<-1e8f) continue; ++body; if (back[i] && back[i-1]+back[i+1]+back[i-kWide]+back[i+kWide]>1) ++holes; } o.push_back(double(holes)/std::max(1,body)); if (picture) for (int y=kWide-1;y>=0;--y) for (int x=0;x<kWide;++x) { const auto i=std::size_t(y*kWide+x); const std::uint8_t c=deep[i]<-1e8f ? 30 : light[i]; picture->push_back(back[i] ? 255 : c); picture->push_back(back[i] ? 0 : c); picture->push_back(back[i] ? 0 : c); } }
        return o; }
};

Found run(const std::string& name, const std::string& path, double speed, const std::string& show) {
    Found o; o.name=name; Read r; if (!read(body(path),r) || r.faces.empty() || r.normals.size()!=r.points.size()) { o.error="cannot be read"; return o; } auto& m=r.m; o.points=int(r.points.size()); o.faces=int(r.faces.size()/3); Hide hide(r,o); struct Last { const Hide& h; const Found& o; const std::string& to; ~Last() { if (!to.empty() && o.hole.much>0) h.show(to+"/"+o.name.substr(o.name.find_last_of('/')+1)+".ppm"); } } last{hide,o,show};
    Pose rest; for (const auto& n:m.nodes) { NodePose p; p.t=n.t; p.r=n.r; p.s=n.s; rest.push_back(p); } std::vector<mat4> w; const auto bones=[&] { std::vector<mat4> all; for (std::size_t i=0;i<m.skins[0].joints.size();++i) all.push_back(modelSkinJointMatrix(m.skins[0],i,w)); return all; };
    int walk=-1; for (int c=0;c<int(m.clips.size());++c) { const auto& clip=m.clips[std::size_t(c)]; if (clip.name=="Walk") walk=c; const int n=12; for (int i=0;i<n;++i) { Pose p=rest; sampleClip(clip,clip.duration*float(i)/n,p); worldMatrices(m,p,w); hide.pose(bones(),clip.name+" "+std::to_string(i*100/n)+" %"); } }
    if (walk<0) return o; Tread::Rig rig; for (int i=0;i<int(m.nodes.size());++i) Tread::leg(m,i,rig); if (!rig.any()) return o; double top=0; for (const auto& p:r.points) top=std::max(top,double(p.at.y)); const AnimClip clip=m.clips[std::size_t(walk)];
    Tread::measure(m,rest,&clip,speed,top,[&](const auto& take) { for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>0) take(p.at,p.joint[c],double(p.weight[c])); },rig); double leg=0; for (const auto& l:rig.legs) leg=std::max(leg,l.reach); const Hills hills{leg}; const double stride=speed*clip.duration, turn=std::min(.55,.5*speed/leg);
    // At a run and lying down, as Moves.h makes them from the walk.
    { std::vector<mat4> at; worldMatrices(m,rest,at); std::vector<quat> own; for (const auto& q:at) own.push_back(rotationOf(q)); const auto v=Moves::make(m,rest,own,rig,walk,speed,[&](const auto& take) { for (const auto& p:r.points) for (int c=0;c<4;++c) if (p.weight[c]>0) take(p.at,p.joint[c],double(p.weight[c])); });
        if (v.clip>=0) { const auto& fast=m.clips[std::size_t(v.clip)]; for (int i=0;i<12;++i) { Pose p=rest; sampleClip(fast,fast.duration*float(i)/12,p); worldMatrices(m,p,w); hide.pose(bones(),"run "+std::to_string(i*100/12)+" %"); } }
        if (v.lies()) { worldMatrices(m,v.down,w); hide.pose(bones(),"lying"); }
        // An armed one in danger: drawn into its shell, or curled up with its quills on end.
        if (const auto g=Guard::find(m,rest);g.any()) for (float much:{.5f,1.f}) { Pose p=v.lies() ? v.down : rest; g.pose(p,[&](int n, quat q) { const quat o=own[std::size_t(n)]; auto& t=p[std::size_t(n)].r; t=qnormalize(t*quat{-o.x,-o.y,-o.z,o.w}*q*o); },much,0); worldMatrices(m,p,w); hide.pose(bones(),much<1 ? "on guard by half" : "on guard"); } }
    // Up a slope, then round in a curve, then down it, and to a stand.
    Vec dir{0,0,1}; double yaw=.4, phase=0; Tread::State st; Tread::Body b; const double time=clip.duration*6, dt=std::max(1/60.,time/600); int frame=0; for (double t=0;t<time;t+=dt,++frame) { const double going=t>time*.8 ? 0 : 1; if (t>time*.3 && going>0) yaw+=turn*dt; const Vec east=planet::normalize(planet::cross({0,1,0},dir)), north=planet::cross(dir,east), way=north*std::cos(yaw)+east*std::sin(yaw); dir=planet::normalize(dir+way*(speed*going*dt/R)); phase+=speed*going*dt/stride;
        Pose p=rest; sampleClip(clip,float((phase-std::floor(phase))*clip.duration),p); worldMatrices(m,p,w); const Vec E=planet::normalize(planet::cross({0,1,0},dir)), N=planet::cross(dir,E), W=N*std::cos(yaw)+E*std::sin(yaw); b.up=dir; b.way=W; b.flank=planet::cross(dir,W); b.radius=R; b.size=1; if (!frame) b.height=hills.at(dir); Tread::tread(m,rig,st,b,going,phase,10+t,hills,p,w); if (frame%30==17) hide.pose(bones(),"on hills "+std::to_string(int(t/time*100))+" %"); }
    return o;
}
}

int main(int argc, char** argv) {
    std::vector<std::string> a(argv+1,argv+argc); const bool all=!a.empty() && a[0]=="--all"; if (all) a.erase(a.begin()); std::string show; if (a.size()>1 && a[0]=="--show") { show=a[1]; a.erase(a.begin(),a.begin()+2); } struct Job { std::string name, path; double speed; }; std::vector<Job> jobs;
    for (std::size_t i=0;i+1<a.size();i+=2) { if (a[i].find(".glb")!=std::string::npos) { jobs.push_back({a[i],a[i],std::stod(a[i+1])}); continue; } const std::string table=slurp(a[i]); std::set<std::string> done;
        for (std::size_t at=0;(at=table.find("\"file\":\"",at))!=std::string::npos;) { at+=8; const std::string name=table.substr(at,table.find('"',at)-at); const auto s=table.find("\"speed\":",at), next=table.find("\"file\":\"",at); if (!done.insert(name).second) continue; jobs.push_back({name,a[i+1]+"/"+name+".glb.gz",s<next ? std::strtod(table.c_str()+s+8,nullptr) : 1.}); } }
    std::vector<Found> found(jobs.size()); std::atomic<std::size_t> next{0}; std::vector<std::thread> hands; for (unsigned h=0;h<std::max(1u,std::thread::hardware_concurrency());++h) hands.emplace_back([&] { for (std::size_t i;(i=next++)<jobs.size();) found[i]=run(jobs[i].name,jobs[i].path,jobs[i].speed,show); }); for (auto& h:hands) h.join();
    int bad=0; for (const auto& q:found) { std::string faults; const auto check=[&](const Worst& w, double most, const char* what) { if (w.much>most) { char t[200]; std::snprintf(t,sizeof t,"\n      %s %.2f %% (%s)",what,w.much*100,w.where.c_str()); faults+=t; } };
        check(q.hole,q.hole.where.rfind("run",0)==0 ? .005 : .004,"a hole, seen on");      // a run bends the legs under the belly: slivers of a fold there are no hole
        check(q.parted,.003,"the skin parts by"); check(q.slip,.04,"a part leaves the body by"); check(q.tuft,.12,"hair leaves the body by"); check(q.stretch,.02,"the skin is drawn out fourfold on"); check(q.fold,.08,"the skin is turned inside out on"); if (!q.error.empty()) faults+="\n      "+q.error; bad+=!faults.empty();
        if (all || !faults.empty()) std::printf("%s %-44s %6d triangles %3d parts %5d leaves %3d poses  hole %.2f %%  parts %.3f %%  slips %.2f %%  drawn out %.2f %%  folded %.2f %%%s\n",faults.empty() ? "    " : "FAIL",q.name.c_str(),q.faces,q.parts,q.leaves,q.poses,q.hole.much*100,q.parted.much*100,q.slip.much*100,q.stretch.much*100,q.fold.much*100,faults.c_str()); }
    std::printf("%zu animals, %d with a fault\n",found.size(),bad); return bad!=0 || found.empty();
}

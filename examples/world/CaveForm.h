#pragma once
// The caves under the towers of earth (SpireForm.h, docs/film-planets.md, M6-117): their form, the daylight that falls down the shafts, where the flock hangs by day and
// the blind grubs that glow on the walls. From numbers alone, without a video card: Worker.cpp works them out once (grow()), CaveLayer.h draws them, Caves.h leads the camera.
// Metres; x east, y north, z up, zero on the ground in the middle of the towers. The idea is of the film, the form is ours.
#include "SpireForm.h"
#include <cstring>

namespace genesis::world::cave {
using spire::dice; using spire::noise;

struct P3 { float x=0, y=0, z=0; };
inline P3 operator+(P3 a, P3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline P3 operator-(P3 a, P3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline P3 operator*(P3 a, float k) { return {a.x*k,a.y*k,a.z*k}; }
inline float dot(P3 a, P3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline float length(P3 a) { return std::sqrt(dot(a,a)); }
inline P3 unit(P3 a) { return a*(1/std::max(length(a),1e-9f)); }
inline float ease(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3-2*t); }

struct Room { float x, y, floor, wide, deep, up; };        // middle, height of the floor, half its size to the east and to the north, height of the vault over the floor
struct Leg { P3 a, b; float r; };                           // a passage
struct Pillar { float x, y, r; int room; };
/// A shaft under a tower: its axis at the ground, half its width there, where it ends in the vault, the ground below it, its tower.
struct Shaft { float x, y, r, out, floor; int tower; };

inline constexpr float kTop=12;             // the inside picture ends here, in the dark of a shaft; higher up it is the tower of the scene outside
inline constexpr float kLow[3]={-66,-46,-62}, kHigh[3]={69,69,14};
/// 0: the great hall under the highest towers, 1, 2: halls under two other groups, 3: the nest, deep down.
inline constexpr Room kRooms[]{{0,0,-31,25,21,20},{51,31,-27,15,13,14},{-48,48,-35,16,13,16},{6,-29,-55,17,13,13}};

class Field {
public:
    explicit Field(std::uint32_t seed=7) : seed_(seed), towers_(spire::towers(seed)) {
        const auto run=[&](std::initializer_list<P3> at, float r) { const P3* a=at.begin(); for (std::size_t i=0;i+1<at.size();++i) legs_.push_back({a[i],a[i+1],r}); };
        run({{17,6,-28.6f},{26,17,-24},{36,20,-26},{45,28,-24.6f}},2.9f); run({{-15,10,-28.4f},{-23,23,-32},{-33,29,-30.5f},{-42,42,-32.4f}},3.1f);
        run({{12,-12,-28.8f},{20,-17,-33},{24,-27,-39},{17,-35,-45.5f},{8,-31,-52.4f}},2.7f); run({{-36,50,-32.6f},{-22,58,-28},{-2,56,-24},{20,50,-23},{42,38,-24.4f}},2.2f);
        for (std::size_t i=0;i<towers_.size();++i) { const auto& t=towers_[i]; if (t.tall<9) continue; const auto a=t.axis(0);
            for (int k=0;k<3;++k) { const auto& q=kRooms[k]; if (std::hypot((a[0]-q.x)/q.wide,(a[1]-q.y)/q.deep)>.72f) continue; bool alone=true; for (const auto& s:shafts_) alone&=std::hypot(s.x-a[0],s.y-a[1])>s.r+t.mouth()+1.1f; if (alone && shafts_.size()<kShafts) shafts_.push_back({a[0],a[1],std::clamp(t.mouth(),1.05f,1.6f),-1,q.floor,int(i)}); break; } }
        const auto alone=[&](const Pillar& p) {
            for (const auto& s:shafts_) if (std::hypot(s.x-p.x,s.y-p.y)<s.r+p.r+2.6f) return false;
            for (const auto& o:pillars_) if (std::hypot(o.x-p.x,o.y-p.y)<6) return false;
            for (const auto& l:legs_) for (const P3& e:{l.a,l.b}) if (std::hypot(e.x-p.x,e.y-p.y)<p.r+4.2f) return false;
            return true; };
        std::uint32_t n=0; const auto draw=[&] { return dice(seed+5,n++); };
        for (int k=0;k<4;++k) { const auto& q=kRooms[k]; int left=k ? 2 : 6; for (int tries=0;tries<60 && left;++tries) { const float a=draw()*2*spire::kPi, d=.42f+.38f*draw(), r=(k ? .7f : .9f)+.7f*draw(); const Pillar p{q.x+std::cos(a)*d*q.wide,q.y+std::sin(a)*d*q.deep,r,k}; if (alone(p)) { pillars_.push_back(p); --left; } } }
        // Where each shaft ends in the vault, and the ground under it: walked down in the finished field.
        for (auto& s:shafts_) { float z=-2; while (z>-60 && air({s.x+s.r*2.2f+.8f,s.y,z})<0 && air({s.x-s.r*2.2f-.8f,s.y,z})<0) z-=.25f; s.out=z; z-=3; while (z>-60 && air({s.x,s.y,z})>.15f) z-=.2f; s.floor=z; }
    }
    static constexpr std::size_t kShafts=24;
    const std::vector<spire::Tower>& towers() const { return towers_; }
    const std::vector<Shaft>& shafts() const { return shafts_; }
    const std::vector<Pillar>& pillars() const { return pillars_; }
    const std::vector<Leg>& legs() const { return legs_; }
    /// Metres to the nearest wall as the large forms have it, below zero in the rock. cap: the shafts end at kTop.
    float raw(P3 p, bool cap=false) const {
        float d=-1e3f; for (const auto& q:kRooms) d=join(d,hall(q,p),2.2f);
        for (const auto& l:legs_) { const P3 e=l.b-l.a, a=p-l.a; const float t=std::clamp(dot(a,e)/dot(e,e),0.f,1.f), way=l.a.z+e.z*t; const float r=l.r*(1+.22f*std::sin(p.x*.31f+p.y*.27f)); d=join(d,least(r-length(a-e*t),p.z-(way-.62f*r),.9f),1.6f); }
        for (const auto& s:shafts_) { const float in=reach(s,p,cap); if (in>-6) d=join(d,in,.7f); }
        return d;
    }
    /// The same with everything on it.
    float air(P3 p, bool cap=false) const { const float d=raw(p,cap); return std::fabs(d)>3 ? d : d+rough(p); }
    /// Lumps, beds and pits; calmer on the ground and in the shafts, whose walls the flock has worn smooth.
    float rough(P3 p) const {
        float low=1; for (const auto& q:kRooms) if (std::hypot((p.x-q.x)/q.wide,(p.y-q.y)/q.deep)<1.1f) low=std::min(low,.30f+.70f*ease((p.z-q.floor-.5f)/2.4f)); if (p.z>-9) low=std::min(low,.30f+.70f*ease((-p.z-3)/6));
        const float bed=std::sin(p.z*2.3f+3.4f*noise(p.x*.14f,p.y*.14f,p.z*.2f)); return low*(1.05f*noise(p.x*.17f,p.y*.17f,p.z*.13f)+.55f*noise(p.x*.43f+9,p.y*.43f,p.z*.27f)+.20f*noise(p.x*1.05f,p.y*1.05f+5,p.z*.8f)+.13f*bed);
    }
private:
    static float join(float a, float b, float k) { const float h=std::max(k-std::fabs(a-b),0.f)/k; return std::max(a,b)+h*h*k*.25f; }
    static float least(float a, float b, float k) { return -join(-a,-b,k); }
    /// A shaft: as wide as the mouth of its tower, wider the deeper, bent a little.
    float reach(const Shaft& s, P3 p, bool cap) const {
        const float deep=std::max(-p.z-1,0.f), r=s.r*(1+.05f*deep)+.10f*std::sin(p.z*.9f+s.x); if (p.z<s.floor+4) return -9; const float bend=std::min(deep,12.f)*.05f; const auto a=p.z>0 ? towers_[std::size_t(s.tower)].axis(p.z) : std::array<float,2>{s.x+bend*std::sin(p.z*.35f),s.y+bend*std::cos(p.z*.3f)};
        float d=r-std::hypot(p.x-a[0],p.y-a[1]); if (cap) d=std::min(d,std::min(kTop,towers_[std::size_t(s.tower)].tall-1)-p.z); return d;
    }
    float hall(const Room& q, P3 p) const {
        const float X=p.x-q.x, Y=p.y-q.y, far=std::hypot(X/q.wide,Y/q.deep); if (far>1.5f || p.z>q.floor+q.up+6) return -std::max((far-1)*std::min(q.wide,q.deep),p.z-q.floor-q.up);
        const float rz=.66f*q.up, mid=q.floor+.34f*q.up, z=std::max(p.z-mid,0.f), a=X/q.wide, b=Y/q.deep, c=z/rz, k0=std::max(std::sqrt(a*a+b*b+c*c),1e-3f), k1=std::sqrt(a*a/(q.wide*q.wide)+b*b/(q.deep*q.deep)+c*c/(rz*rz)); float d=std::min(k0*(1-k0)/std::max(k1,1e-5f),12.f); if (k0<.5f) d=std::max(d,.4f*std::min(rz,q.deep));
        // Earth that fell down the shafts lies in heaps under them.
        float heap=0; for (const auto& s:shafts_) if (const float r=std::hypot(p.x-s.x,p.y-s.y);r<7) heap=std::max(heap,(.05f+.95f*s.r*s.r)*std::exp(-r*r/(3.5f+4.5f*s.r))*(1+.35f*noise(p.x*.5f,p.y*.5f,s.x))); d=least(d,p.z-q.floor-heap,1.8f);
        const int own=int(&q-kRooms); for (const auto& s:pillars_) if (s.room==own) { const float u=(p.z-q.floor)/(q.up*.8f)*2-1; d=least(d,std::hypot(p.x-s.x,p.y-s.y)-s.r*(1+1.25f*u*u),1.7f); }
        // What the damp of old times left: cones that hang from the vault.
        const float roof=1-a*a-b*b; if (roof>.06f && p.z>q.floor+.3f*q.up) { const float cell=3.3f, i=std::floor(p.x/cell), j=std::floor(p.y/cell), top=mid+rz*std::sqrt(roof);
            for (int v=-1;v<=1;++v) for (int u=-1;u<=1;++u) { const std::uint32_t n=std::uint32_t(int(i)+u+500)*911u+std::uint32_t(int(j)+v+500)*37u; const float pick=dice(seed_+77,n*4); if (pick>.62f) continue; const float cx=(i+u+.2f+.6f*dice(seed_+77,n*4+1))*cell, cy=(j+v+.2f+.6f*dice(seed_+77,n*4+2))*cell, tall=1.2f+4.6f*dice(seed_+77,n*4+3)*dice(seed_+78,n), up=p.z-(top-tall); bool free=true; for (const auto& s:shafts_) free&=std::hypot(cx-s.x,cy-s.y)>s.r*2+1.4f; if (!free) continue;
                const float w=up>0 ? .10f+.26f*tall*std::pow(std::min(up/tall,1.3f),1.7f) : .10f, r=std::hypot(p.x-cx,p.y-cy); d=least(d,up>0 ? (r-w)*.9f : std::hypot(r-std::min(r,.1f),up),.5f); } }
        return d;
    }
    std::uint32_t seed_; std::vector<spire::Tower> towers_; std::vector<Shaft> shafts_; std::vector<Pillar> pillars_; std::vector<Leg> legs_;
};

/// n: the normal, and how open the place is; from: where most of its light comes from, and the light of day; more: light of the grubs, thrown back light of day, a colour of its own, what it is.
struct Point { float at[3]; std::uint8_t n[4], from[4], more[4]; };
static_assert(sizeof(Point)==24);
enum Kind { Wall, Shaft_=128, Sky=255 };
struct Roost { P3 at; std::int32_t shaft; };       // where one hangs, and the shaft it leaves by
struct Grub { P3 at; float size; };
struct Cave { std::vector<Point> points; std::vector<std::uint32_t> index; std::vector<Roost> roosts; std::vector<Grub> grubs; std::vector<Shaft> shafts; };
inline constexpr int kRoosts=9000, kNest=-2;        // kNest instead of a shaft: hangs in the nest and leaves through the passage
inline constexpr float kDayMost=2, kGrubMost=1.5f;       // of the bytes above, which hold square roots

/// step: metres between the corners of the net.
inline Cave carve(const Field& f, float step, std::uint32_t seed=7) {
    Cave c; c.shafts=f.shafts(); const int nx=int((kHigh[0]-kLow[0])/step)+2, ny=int((kHigh[1]-kLow[1])/step)+2, nz=int((kHigh[2]-kLow[2])/step)+2; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); };
    std::vector<std::int8_t> grid(std::size_t(nx)*std::size_t(ny)*std::size_t(nz)); constexpr float kUnit=16; const auto at=[&](int i, int j, int k) { return P3{kLow[0]+i*step,kLow[1]+j*step,kLow[2]+k*step}; };
    // Blocks far from every wall are filled in one go; the rest corner by corner.
    constexpr int B=8; for (int k=0;k<nz;k+=B) for (int j=0;j<ny;j+=B) for (int i=0;i<nx;i+=B) {
        const float half=(B-1)*step*.5f, mid=f.raw(at(i,j,k)+P3{half,half,half},true); const bool far=std::fabs(mid)>half*1.7321f*1.35f+2.4f; const auto flat=std::int8_t(std::clamp(mid*kUnit,-127.f,127.f));
        for (int w=k;w<std::min(k+B,nz);++w) for (int v=j;v<std::min(j+B,ny);++v) for (int u=i;u<std::min(i+B,nx);++u) grid[id(u,v,w)]=far ? flat : std::int8_t(std::clamp(std::round(f.air(at(u,v,w),true)*kUnit),-127.f,127.f)); }
    const auto free=[&](P3 p) { const int i=int((p.x-kLow[0])/step+.5f), j=int((p.y-kLow[1])/step+.5f), k=int((p.z-kLow[2])/step+.5f); return i<0 || j<0 || k<0 || i>=nx || j>=ny || k>=nz ? -8.f : grid[id(i,j,k)]/kUnit; };
    const auto sees=[&](P3 a, P3 b, float from=.7f, float to=.5f) { const P3 d=b-a; const float l=length(d); for (float t=from;t<l-to;) { const float r=free(a+d*(t/l)); if (r<-.02f) return false; t+=std::max(r*.9f,step*.8f); } return true; };

    // The net: one corner in every cell the wall goes through, in the middle of where it cuts the edges.
    std::vector<std::int32_t> last(std::size_t(nx*ny),-1), now(last.size(),-1); std::vector<P3> place, normal;
    for (int k=0;k+1<nz;++k) { std::fill(now.begin(),now.end(),-1);
        for (int j=0;j+1<ny;++j) for (int i=0;i+1<nx;++i) {
            float v[8]; int in=0; for (int q=0;q<8;++q) { v[q]=float(grid[id(i+(q&1),j+(q>>1&1),k+(q>>2))])+.5f; in+=v[q]>0; } if (!in || in==8) continue;
            P3 sum{}; int cuts=0; for (int q=0;q<8;++q) for (int b=1;b<8;b<<=1) if (!(q&b) && (v[q]>0)!=(v[q|b]>0)) { const float t=v[q]/(v[q]-v[q|b]); P3 e{float(q&1),float(q>>1&1),float(q>>2)}; (b==1 ? e.x : b==2 ? e.y : e.z)=t; sum=sum+e; ++cuts; }
            now[std::size_t(j*nx+i)]=std::int32_t(place.size()); place.push_back(at(i,j,k)+sum*(step/cuts));
        }
        for (int j=1;j+1<ny;++j) for (int i=1;i+1<nx;++i) { const bool here=grid[id(i,j,k)]>=0; const auto quad=[&](std::int32_t a, std::int32_t b, std::int32_t d, std::int32_t e, bool turn) { if (a<0 || b<0 || d<0 || e<0) return; const auto A=std::uint32_t(a), B2=std::uint32_t(b), D=std::uint32_t(d), E=std::uint32_t(e); if (turn) c.index.insert(c.index.end(),{A,B2,D,A,D,E}); else c.index.insert(c.index.end(),{A,D,B2,A,E,D}); }; const auto N=[&](int u, int v) { return now[std::size_t(v*nx+u)]; }; const auto L=[&](int u, int v) { return last[std::size_t(v*nx+u)]; };
            if (here!=(grid[id(i,j,k+1)]>=0)) quad(N(i-1,j-1),N(i,j-1),N(i,j),N(i-1,j),!here);
            if (k>0 && here!=(grid[id(i+1,j,k)]>=0)) quad(L(i,j-1),L(i,j),N(i,j),N(i,j-1),!here);
            if (k>0 && here!=(grid[id(i,j+1,k)]>=0)) quad(L(i-1,j),N(i-1,j),N(i,j),L(i,j),!here); }
        last.swap(now); }
    const std::size_t count=place.size(); normal.resize(count); for (std::size_t q=0;q<count;++q) { const P3 p=place[q]; const float e=.12f; normal[q]=unit({f.air(p+P3{e,0,0},true)-f.air(p-P3{e,0,0},true),f.air(p+P3{0,e,0},true)-f.air(p-P3{0,e,0},true),f.air(p+P3{0,0,e},true)-f.air(p-P3{0,0,e},true)}); }

    const auto shaftOf=[&](P3 p) { for (std::size_t s=0;s<c.shafts.size();++s) { const auto& q=c.shafts[s]; if (p.z>q.out+.4f && std::hypot(p.x-q.x,p.y-q.y)<q.r*(1+.05f*std::max(-p.z,0.f))+1.7f) return int(s); } return -1; };
    // Light of day: down each shaft it comes nearly upright, lies on the ground as a spot and is thrown back from there.
    std::vector<float> day(count), back(count), glow(count,0.f), open(count); std::vector<P3> from(count); std::vector<int> own(count);
    for (std::size_t q=0;q<count;++q) { const P3 p=place[q], n=normal[q]; own[q]=shaftOf(p); float s=0, w=0; for (const float r:{.6f,1.3f,2.6f}) { s+=std::clamp(free(p+n*r)/r,0.f,1.f); w+=1; } open[q]=s/w; P3 way=n*.02f; float D=0, R=0;
        if (own[q]>=0) { const auto& t=c.shafts[std::size_t(own[q])]; D=.60f*std::exp(-(kTop-p.z)/11)*std::min(t.r,1.3f); way=way+P3{0,0,D}; }
        else for (const auto& t:c.shafts) { const P3 E{t.x,t.y,t.out+.6f}, e=E-p; const float l=length(e); if (l>44) continue; const float down=e.z/l, power=170*t.r*t.r*(.5f+.5f*ease((f.towers()[std::size_t(t.tower)].tall-8)/18));
            if (down>.5f) { const float k=power*std::pow(down,18.f)*std::max(dot(n,e)/l,0.f)/(l*l+3); if (k>.004f && sees(p+n*.35f,E)) { D+=k; way=way+e*(k/l); } }
            const P3 F{t.x,t.y,t.floor+1.1f}, g=F-p; const float m=length(g); if (m>34) continue; const float k=power*.062f*std::max(-g.z/m+.30f,.05f)*std::max(dot(n,g)/m+.12f,0.f)/(m*m+9); if (k>.002f && sees(p+n*.35f,F,.7f,.9f)) { R+=k; way=way+g*(k/m); } }
        day[q]=D; back[q]=R; from[q]=way; }

    // Grubs that glow, in clusters where it is dark.
    std::vector<P3> hearts; for (std::uint32_t t=0;t<6000 && hearts.size()<96;++t) { const std::size_t q=std::size_t(dice(seed+3,t)*float(count-1)); const P3 p=place[q], n=normal[q]; if (own[q]>=0 || day[q]+back[q]>.10f || n.z>.55f || open[q]<.35f) continue; const bool low=p.z<-44, wayside=[&] { for (const auto& l:f.legs()) if (length(p-l.a)<9 || length(p-l.b)<9) return true; return false; }(); if (!low && !wayside && dice(seed+4,t)>.35f) continue; bool alone=true; for (const P3& h:hearts) alone&=length(h-p)>(low ? 4.f : 5.5f); if (alone) hearts.push_back(p+n*.25f); }
    for (std::size_t q=0;q<count;++q) for (std::size_t h=0;h<hearts.size();++h) { const P3 e=hearts[h]-place[q]; const float l=length(e); if (l>11) continue; if (l<1.5f && dice(seed+6,std::uint32_t(q))<.62f*std::exp(-l*l*.9f)*std::min(step*step*4,1.f)) { const float s=dice(seed+7,std::uint32_t(q)); c.grubs.push_back({place[q]+normal[q]*.05f,.05f+.10f*s*s}); }
            const float k=1.15f*std::max((dot(normal[q],e)/std::max(l,.05f)+.25f)/1.25f,0.f)/(l*l+.55f); if (k>.003f && (l<1.6f || sees(place[q]+normal[q]*.3f,hearts[h],.5f,.4f))) { glow[q]+=k; from[q]=from[q]+e*(k*.7f/std::max(l,.05f)); } }

    // The flock hangs from the vaults, in bunches, near the shafts it leaves by; the nest is full of it.
    { std::vector<std::pair<float,std::uint32_t>> ends; float sum=0; std::vector<std::int32_t> by(count,-1);
      for (std::size_t q=0;q<count;++q) { const P3 p=place[q]; if (normal[q].z>-.30f || own[q]>=0 || day[q]>.25f || open[q]<.3f) continue; float best=1e9f; if (p.z<-41) { by[q]=kNest; best=6; } else for (std::size_t s=0;s<c.shafts.size();++s) { const auto& t=c.shafts[s]; const P3 to{t.x,t.y,t.out-2.5f}; const float l=length(to-p); if (l<best && l<26 && sees(p-P3{0,0,1.3f},to,.4f,.4f)) { best=l; by[q]=std::int32_t(s); } } if (by[q]==-1) continue;
          const float bunch=noise(p.x*.36f+3,p.y*.36f,p.z*.2f); if (bunch<-.02f) continue; sum+=std::min((bunch+.06f)*6,1.f)*std::exp(-best/16); ends.push_back({sum,std::uint32_t(q)}); }
      if (!ends.empty()) for (int i=0;i<kRoosts;++i) { const auto e=std::lower_bound(ends.begin(),ends.end(),std::pair<float,std::uint32_t>{dice(seed+8,std::uint32_t(i)*3)*sum,0}); const auto q=std::size_t((e==ends.end() ? ends.back() : *e).second); const P3 n=normal[q]; P3 u=unit(P3{n.y,-n.x,.01f}), v{n.y*u.z-n.z*u.y,n.z*u.x-n.x*u.z,n.x*u.y-n.y*u.x}; const float a=(dice(seed+8,std::uint32_t(i)*3+1)-.5f)*step*1.3f, b=(dice(seed+8,std::uint32_t(i)*3+2)-.5f)*step*1.3f; c.roosts.push_back({place[q]+u*a+v*b,by[q]}); } }

    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255)); }; const auto root=[&](float v, float most) { return byte(std::sqrt(std::max(v,0.f)/most)); }; c.points.reserve(count);
    for (std::size_t q=0;q<count;++q) { const P3 p=place[q], n=normal[q], w=unit(from[q]); const bool sky=own[q]>=0 && n.z<-.5f && p.z>std::min(kTop,f.towers()[std::size_t(c.shafts[std::size_t(own[q])].tower)].tall-1)-step*1.2f;
        c.points.push_back({{p.x,p.y,p.z},{byte(n.x*.5f+.5f),byte(n.y*.5f+.5f),byte(n.z*.5f+.5f),byte(open[q])},{byte(w.x*.5f+.5f),byte(w.y*.5f+.5f),byte(w.z*.5f+.5f),root(day[q],kDayMost)},{root(glow[q],kGrubMost),root(back[q],kDayMost),byte(.5f+.5f*noise(p.x*.11f,p.y*.11f,p.z*.11f)),std::uint8_t(sky ? Sky : own[q]>=0 ? Shaft_ : Wall)}}); }
    return c;
}

/// As bytes from the worker to the page: five counts, then the lists one after another.
inline void pack(const Cave& c, std::vector<std::uint8_t>& out) {
    const std::uint32_t n[5]{std::uint32_t(c.points.size()),std::uint32_t(c.index.size()),std::uint32_t(c.roosts.size()),std::uint32_t(c.grubs.size()),std::uint32_t(c.shafts.size())}; const auto put=[&](const void* p, std::size_t size) { if (!size) return; const std::size_t at=out.size(); out.resize(at+size); std::memcpy(out.data()+at,p,size); };
    put(n,sizeof n); put(c.points.data(),c.points.size()*sizeof(Point)); put(c.index.data(),c.index.size()*4); put(c.roosts.data(),c.roosts.size()*sizeof(Roost)); put(c.grubs.data(),c.grubs.size()*sizeof(Grub)); put(c.shafts.data(),c.shafts.size()*sizeof(Shaft));
}
inline bool unpack(const std::uint8_t* p, std::size_t size, Cave& c) {
    std::uint32_t n[5]; if (size<sizeof n) return false; std::memcpy(n,p,sizeof n); const std::size_t all=sizeof n+n[0]*sizeof(Point)+std::size_t(n[1])*4+n[2]*sizeof(Roost)+n[3]*sizeof(Grub)+n[4]*sizeof(Shaft); if (all!=size) return false; p+=sizeof n;
    const auto get=[&](auto& list, std::size_t count) { list.resize(count); const std::size_t s=count*sizeof(list[0]); if (s) std::memcpy(static_cast<void*>(list.data()),p,s); p+=s; }; get(c.points,n[0]); get(c.index,n[1]); get(c.roosts,n[2]); get(c.grubs,n[3]); get(c.shafts,n[4]); return true;
}

} // namespace genesis::world::cave

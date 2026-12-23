#pragma once
// Sand and mud that rise from the bed when somebody swims low over it. Only numbers, no renderer: SiltPass.h draws them as a volume.
//
//   Silt silt(3000);
//   silt.swimmer(eye, look, radius, dt, bed);                 // what the diver stirs: the nearer to the bed and the faster, the more
//   silt.stir({...});                               // what somebody else does: a fish that takes off, a touch of a wreck
//   silt.step(dt, sea);                             // Sea: heights of the bed, the current, the surge of the waves
//   silt.pack(box, cells);                          // density and the way it has come, on a lattice for a 3D texture
//
// Matter is carried by grains that stand for clouds of it and by whirls: rings and rolls shed by a stroke, each with its own spin, which carry
// the grains, one another, and die away. The field of a whirl has no sources, so clouds curl and stretch and do not just swell. Sand falls
// out in seconds, mud hangs for minutes and drifts off.
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <functional>
#include <vector>

namespace genesis::world {

/// What lies on the bed: shares 0..1; the rest is sand.
struct SiltBed { double height=0, rock=0, mud=0; };

class Silt {
public:
    using Vec=planet::Vec;
    struct V { float x=0, y=0, z=0; };                                  // metres east, up and north of origin()
    struct Grain { V at, way, went; float age=0, life=1, mass=0, size=.1f, fall=0, floor=-1e9f, kind=0; };      // went: from where it rose; kind: 0 sand, 1 mud, 2 rust
    struct Whirl { V at, spin; float core=.2f, age=0; };                // spin: axis times circulation, m2/s
    struct Sea { std::function<double(Vec)> bed; Vec current{}; double surge=0, seconds=0; };       // height of the bed over the still sea in a direction; metres a second
    /// A stir: place and push in the body's axes, metres and metres a second; amount: 1 is a strong stroke of a fin over mud.
    struct Stir { Vec at, push; double amount=1, size=.15; int kind=0; };

    explicit Silt(int most=3000) : most_(most), heavy_(3000.f/float(most)) { grains_.reserve(std::size_t(most)); }
    bool empty() const { return grains_.empty(); }
    const std::vector<Grain>& grains() const { return grains_; }
    const std::vector<Whirl>& whirls() const { return whirls_; }
    Vec origin() const { return origin_; }
    std::array<Vec,3> axes() const { return {east_,up_,north_}; }
    void clear() { grains_.clear(); whirls_.clear(); known_=false; }

    /// The diver: called every frame. look: where the eyes go; radius: of the still sea; bed: what lies under a direction.
    /// What is stirred is a wake: it rises under the swimmer and behind, never before the eyes, whichever way one swims.
    void swimmer(Vec eye, Vec look, double radius, double dt, const std::function<SiltBed(Vec)>& bed) {
        home(eye); const V here=in(eye);
        if (!known_ || dt<=0) { last_=here; known_=dt>0; return; }
        const V v=mul(sub(here,last_),float(1/dt)); last_=here;
        if (len(v)>25) { speed_={}; return; }                           // carried off, not swum
        const float k=float(1-std::exp(-dt*6)); speed_=add(speed_,mul(sub(v,speed_),k));
        const double pace=std::hypot(double(speed_.x),double(speed_.z)), sink=std::max(0.f,-speed_.y); if (len(speed_)<.05f) return;
        const Vec up=planet::normalize(eye), flat=look-up*planet::dot(look,up); if (planet::length(flat)>.05) ahead_=dir(flat*(1/planet::length(flat)));
        const Vec front=planet::normalize(out(ahead_)-up*planet::dot(out(ahead_),up)), along=pace>.05 ? planet::normalize(out(speed_)-up*planet::dot(out(speed_),up)) : front, side=planet::cross(along,up);
        const double strong=std::min(pace,3.);
        stroke_+=dt*(.75+.35*strong);
        const auto behind=[&](Vec d, double least) { return d-front*std::max(planet::dot(d,front)+least,0.); };      // a way or a place moved back until it lies behind the eyes
        const auto spot=[&](Vec from, double force, Vec push, double size) {
            const Vec at=eye+behind(from,kBack); const SiltBed b=bed(planet::normalize(at)); const double gap=std::max(planet::length(eye)-radius-b.height,.3);
            const double near=std::exp(-std::max(gap-.4,0.)/.5)*(1-.94*b.rock); if (near*force<.01) return;
            Stir s; s.at=planet::normalize(at)*(radius+b.height+.03); s.push=behind(push,0); s.amount=near*force*dt; s.size=size; s.kind=b.mud>luck() ? 1 : 0; stir(s);
        };
        // Fins: they beat in turn, a metre and a half behind the eye, and throw the water back and down; it comes up again on both sides.
        const double beat=std::sin(stroke_*2*planet::kPi), left=beat>0 ? 1 : -1, hard=std::fabs(beat);
        spot(along*-1.45+side*(.22*left),2.6*std::min(pace,4.)*(.35+hard),along*(-.25*strong)+side*(left*(.25+.15*strong))+up*(.20+.11*strong),.20);
        // The body draws water after it: thin wisps to both sides of the way.
        const double arm=std::sin(stroke_*2*planet::kPi*.5+1), hand=arm>0 ? 1 : -1;
        spot(along*(-.9-.5*luck())+side*((.45+.6*luck())*hand),1.0*std::min(pace,4.)*std::pow(std::fabs(arm),2.),side*(hand*(.18+.10*strong))+up*(.12+.07*strong),.17);
        // Down onto the bed or up from it: what is under one goes out to the sides and back.
        const double heave=std::max(sink,.6*std::max(0.f,speed_.y));
        if (heave>.25) { const double a=luck()*2*planet::kPi, r=.3+.5*luck(); const Vec o=front*std::cos(a)+planet::cross(front,up)*std::sin(a); spot(o*r,3*std::min(heave,3.),o*(.4*std::min(heave,2.)+.2)+up*.18,.18); }
        // Whirls: a roll under each stroke of a fin.
        const double gap=std::max(planet::length(eye)-radius-bed(up).height,.3), near=std::exp(-std::max(gap-.4,0.)/.8);
        if ((beat>0)!=(beat_>0) && pace*near>.08) {
            const Vec at=eye+behind(along*(-1.5)+side*(.25*left),kBack+.3)-up*(gap*.55); const double g=.16*strong*near;
            whirl(at,side*g+along*(left*g*.7),.22); whirl(at+side*(.35*left)+up*.1,along*(left*g*.8)+up*(left*g*.5),.18);
        }
        beat_=beat;
    }
    /// amount: what one call brings; small ones add up.
    void stir(const Stir& s) {
        if (planet::length(origin_)<1) home(s.at);
        owed_+=s.amount*(s.kind==0 ? 190 : 110)*most_/3000.; const int n=std::min(int(owed_),60); owed_-=n;
        const V at=in(s.at), push=dir(s.push);
        for (int i=0;i<n;++i) {
            Grain g; const float a=float(luck()*6.2832), r=float(std::sqrt(luck())*s.size), up=float(luck());
            g.at={at.x+std::cos(a)*r,at.y+up*float(s.size)*.35f,at.z+std::sin(a)*r}; g.floor=at.y;
            const float hard=float(.45+.8*luck()); g.way={push.x*hard+std::cos(a)*.10f,push.y*hard*(.5f+up),push.z*hard+std::sin(a)*.10f};
            const double d=luck();
            // Sizes of grains: fine sand falls 1 to 6 cm a second and what is as fine as mud stays; mud falls a millimetre a second and less.
            if (s.kind==0) { g.fall=float(d<.3 ? .002+.004*luck() : .012+.05*luck()); g.life=float(d<.3 ? 14+16*luck() : 7+7*luck()); g.mass=d<.3 ? .55f : 1.f; }
            else { g.fall=float(.0004+.0022*luck()); g.life=float(28+45*luck()); g.mass=s.kind==2 ? .8f : 1.15f; }
            g.kind=float(s.kind); g.size=float(.07+.07*luck()); g.mass*=heavy_;      // fewer grains, each stands for more
            if (int(grains_.size())<most_) grains_.push_back(g); else { grains_[next_]=g; next_=(next_+1)%grains_.size(); }      // the oldest places first
        }
    }
    void whirl(Vec at, Vec spin, double core) { Whirl w; w.at=in(at); w.spin=dir(spin); w.core=float(core); if (whirls_.size()<48) whirls_.push_back(w); else { whirls_[turn_]=w; turn_=(turn_+1)%48; } }

    void step(double dt, const Sea& sea, double radius) {
        if (grains_.empty() && whirls_.empty()) return;
        const float t=float(std::min(dt,.1)); const V flow=dir(sea.current); const float sway=float(sea.surge*std::cos(sea.seconds*.9)); ++tick_;
        const auto pull=[&](const V& p, const Whirl* self) {
            V u{}; for (const auto& w:whirls_) { if (&w==self) continue; const V d=sub(p,w.at); const float q=dot(d,d); if (q>9) continue; const float c=w.core*w.core+q, k=.0796f*4/(c*std::sqrt(c))*fade(w.age/6); u=add(u,mul(cross(w.spin,d),k)); }
            return u; };
        std::array<V,48> move; for (std::size_t i=0;i<whirls_.size();++i) move[i]=pull(whirls_[i].at,&whirls_[i]);
        for (std::size_t i=0;i<whirls_.size();++i) { auto& w=whirls_[i]; const V& m=move[i]; w.at=add(w.at,mul(add(m,flow),t)); w.age+=t; w.core+=.05f*t; w.spin=mul(w.spin,std::exp(-t*.42f)); }
        std::erase_if(whirls_,[](const Whirl& w) { return w.age>6; }); if (turn_>=whirls_.size()) turn_=0;
        const float time=float(std::fmod(sea.seconds,1000));
        for (std::size_t i=0;i<grains_.size();++i) {
            Grain& g=grains_[i]; g.age+=t;
            if ((g.floor<-1e8f || (i+tick_)%10==0) && sea.bed) g.floor=float(height(g.at,radius,sea));
            V u=pull(g.at,nullptr); const float lively=.075f*std::exp(-g.age*.22f)+.010f, up=g.at.y-g.floor, low=std::clamp(up/.35f,0.f,1.f);
            const V c=curl(g.at,time); u=add(u,mul(c,lively));
            // Water stands still at the bed and slides along it.
            u.x+=(flow.x+sway*east2_)*(.35f+.65f*low); u.z+=(flow.z+sway*north2_)*(.35f+.65f*low); u.y+=flow.y; if (u.y<0) u.y*=low;
            g.way=mul(g.way,std::exp(-t*1.5f));
            const V s=mul(add(u,g.way),t); g.at=add(g.at,s); g.went=add(g.went,add(mul(s,.5f),mul(flow,.5f*t)));      // half of its own way: with all of it a cloud that rose from one place would be one long thread g.at.y-=g.fall*t; g.went.y-=g.fall*t*.5f;
            const float least=g.floor+g.size*.3f; if (g.at.y<least) { g.at.y=least; g.way.y=std::fabs(g.way.y)*.2f; if (g.fall>.01f && g.age>1.2f) g.life=std::min(g.life,g.age+1.6f); }      // the sand lies down again
            g.size=std::min(std::sqrt(g.size*g.size+2*t*(.0085f*std::exp(-g.age*.12f)+.0012f)),.95f);
        }
        std::erase_if(grains_,[](const Grain& g) { return g.age>=g.life; }); if (next_>=grains_.size()) next_=0;
    }

    /// The lattice: its corner in metres from origin(), the side of a cell, how many.
    struct Box { V corner; float cell=.15f; int nx=80, ny=28, nz=80; };
    /// rgb: the way the matter has come times its density, a: density, 1 is a cloud one just sees through at a metre; half floats, four a cell. Returns the share of mud and of rust
    /// in what is there, w: none.
    std::array<float,3> pack(const Box& b, std::vector<std::uint16_t>& to) {
        const std::size_t n=std::size_t(b.nx)*std::size_t(b.ny)*std::size_t(b.nz); field_.assign(n*4,0.f); float all=0, mud=0, rust=0;
        for (const Grain& g:grains_) {
            const float r=std::max(g.size*1.7f,b.cell*1.25f), x=(g.at.x-b.corner.x)/b.cell-.5f, y=(g.at.y-b.corner.y)/b.cell-.5f, z=(g.at.z-b.corner.z)/b.cell-.5f, q=r/b.cell;
            const int x0=std::max(0,int(std::ceil(x-q))), x1=std::min(b.nx-1,int(std::floor(x+q))), y0=std::max(0,int(std::ceil(y-q))), y1=std::min(b.ny-1,int(std::floor(y+q))), z0=std::max(0,int(std::ceil(z-q))), z1=std::min(b.nz-1,int(std::floor(z+q)));
            if (x0>x1 || y0>y1 || z0>z1) continue;
            const float m=g.mass*std::min(g.age/.25f,1.f)*fade((g.age/g.life-.35f)/.65f)*.0095f/(r*r*r); all+=m; mud+=g.kind==1 ? m : 0; rust+=g.kind==2 ? m : 0;
            for (int k=z0;k<=z1;++k) for (int j=y0;j<=y1;++j) { const float a=1-((float(k)-z)*(float(k)-z)+(float(j)-y)*(float(j)-y))/(q*q); if (a<=0) continue; float* o=&field_[(std::size_t(k)*std::size_t(b.ny)+std::size_t(j))*std::size_t(b.nx)*4];
                for (int i=x0;i<=x1;++i) { const float e=a-(float(i)-x)*(float(i)-x)/(q*q); if (e<=0) continue; const float w=m*e*e; float* p=o+i*4; p[0]+=g.went.x*w; p[1]+=g.went.y*w; p[2]+=g.went.z*w; p[3]+=w; } }
        }
        to.resize(n*4); for (std::size_t i=0;i<n*4;++i) to[i]=field_[i]==0 ? 0 : half(field_[i]);
        return all>0 ? std::array{mud/all,rust/all,1.f} : std::array{0.f,0.f,0.f};
    }
    V in(Vec p) const { return dir(p-origin_); }
    static std::uint16_t half(float f) {
        std::uint32_t u; static_assert(sizeof u==sizeof f); std::memcpy(&u,&f,4); const std::uint32_t s=u>>16&0x8000u; const int e=int(u>>23&255)-112;
        return std::uint16_t(e<=0 ? s : e>30 ? s|0x7bffu : s|std::uint32_t(e)<<10|(u>>13&1023u));
    }

private:
    static constexpr double kBack=.45;                                  // no cloud is born nearer to the front than this behind the eyes, m
    int most_; float heavy_=1; std::size_t next_=0, turn_=0, tick_=0; std::vector<Grain> grains_; std::vector<Whirl> whirls_; std::vector<float> field_;
    Vec origin_{}, east_, up_, north_; V last_{}, speed_{}, ahead_{0,0,1}; bool known_=false; double stroke_=0, beat_=0, owed_=0; std::uint32_t seed_=12345; float east2_=.93f, north2_=.37f;

    double luck() { seed_=seed_*1664525u+1013904223u; return (seed_>>8)/16777216.; }
    void home(Vec eye) {
        if (planet::length(origin_)>1 && planet::length(eye-origin_)<400) return;
        clear(); origin_=eye; up_=planet::normalize(eye); east_=planet::normalize(std::fabs(up_.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up_)); north_=planet::cross(up_,east_);
    }
    V dir(Vec d) const { return {float(planet::dot(d,east_)),float(planet::dot(d,up_)),float(planet::dot(d,north_))}; }
    Vec out(V d) const { return east_*double(d.x)+up_*double(d.y)+north_*double(d.z); }
    double height(const V& p, double radius, const Sea& sea) const { const Vec q=origin_+out(p), d=planet::normalize(q); return p.y+(radius+sea.bed(d)-planet::length(q)); }
    static V add(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; } static V sub(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; } static V mul(V a, float k) { return {a.x*k,a.y*k,a.z*k}; }
    static float dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } static float len(V a) { return std::sqrt(dot(a,a)); } static V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
    static float fade(float x) { x=std::clamp(1-x,0.f,1.f); return x*x*(3-2*x); }
    // Small motions without sources: waves across their own direction.
    static V curl(const V& p, float t) {
        static constexpr float k[6][7]={{2.1f,.9f,-1.3f,.4f,-.9f,.02f,1.1f},{-1.2f,1.7f,2.4f,.9f,.3f,.24f,-.8f},{3.7f,-2.2f,1.9f,-.3f,.6f,1.28f,1.7f},{-4.6f,-1.4f,3.1f,.5f,-.8f,.38f,-2.1f},{1.1f,5.2f,-4.7f,.86f,.3f,.53f,2.6f},{6.3f,2.9f,5.1f,-.5f,.72f,.21f,-3.0f}};
        V u{}; for (const auto& w:k) { const float q=std::cos(p.x*w[0]+p.y*w[1]+p.z*w[2]+t*w[6]*.35f); const V a=cross({w[0],w[1],w[2]},{w[3],w[4],w[5]}); const float n=q/std::max(len(a),.1f); u=add(u,mul(a,n)); }
        return u;
    }
};
} // namespace genesis::world

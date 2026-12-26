#pragma once
// How a body without legs goes: a snake. It does not swing about its middle, it follows its own head. The head draws a track over the ground, a wave
// to both sides of its way, and every joint behind it lies on that track: each part of the body passes where the head has passed and nothing slides
// aside. The track stays on the planet, so on the ground the wave stands still while the body flows through it, and whoever halts lies in its bends.
//  - the height is that of the ground under each joint; the front, raised at rest, comes down to the ground on the way;
//  - before a stone the head turns aside, and the body goes round it after the head;
//  - how long and how wide the wave is, is measured on the clip Walk: src/Creature.h makes it flatter for giants, which crawl almost straight.
// No renderer: Herd.h draws, crawl_check.cpp measures. Metres of the planet are doubles, the model's own axes are side, up, fore.
#include "Tread.h"
#include <string>

namespace genesis::world {

class Crawl {
public:
    using Vec=planet::Vec; using Pose=aiverse::render::Pose; using mat4=aiverse::render::mat4; using quat=aiverse::render::quat; using float3=aiverse::render::float3;
    /// Three axes as columns.
    struct Turn { Vec x{1,0,0}, y{0,1,0}, z{0,0,1};
        Vec operator*(Vec v) const { return x*v.x+y*v.y+z*v.z; }
        Turn operator*(const Turn& o) const { return {*this*o.x,*this*o.y,*this*o.z}; }
        Turn back() const { return {{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}}; } };
    /// A joint of the chain from the tail to the head. gap: metres to the next one; high: over the ground at rest, low: of the skin under it; still: its axes at rest, seen from the way the body runs there.
    struct Joint { int node=0; double gap=0, high=0, low=0, wide=0; Turn way, own; };
    /// neck: the first joint of the raised front; wave, swing: metres of one wave along the way and to either side of it; front: from the middle of the body to the head; rest: nodes that hang on the chain, parents first.
    struct Rig { std::vector<Joint> joints; std::size_t neck=0; double wave=1, swing=0, front=0, length=1; std::vector<int> rest; int root=-1; bool any() const { return !joints.empty(); } };
    struct Spot { Vec at; double high=0, asked=-1e9; Vec normal; };      // on the sphere of the radius; metres over it; of the ground there
    /// nose, way: where the head is without its wave, and where it goes; gone: metres it has crawled.
    struct State { std::vector<Vec> track; std::vector<Spot> spots; Vec nose, way, last; double gone=0, since=0, at=-1e9, low=0; int aside=1; };

    /// A body with a spine and no feet, whose walk is a wave. stride: metres it goes in one cycle of the clip. skin: as for Tread::measure.
    template<class Skin> static Rig make(const aiverse::render::Model& m, const Pose& rest, const aiverse::render::AnimClip* walk, double stride, const Tread::Rig& legs, const Skin& skin) {
        Rig r; if (!walk || legs.any()) return r; std::vector<int> chain; int spine=0;
        const auto named=[&](int n, const char* p) { return m.nodes[std::size_t(n)].name.rfind(p,0)==0; };
        int head=-1; bool bare=false; for (int i=0;i<int(m.nodes.size());++i) { if (m.nodes[std::size_t(i)].name=="head") head=i; if (named(i,"wing")) return r; }
        if (head<0) for (int i=0;i<int(m.nodes.size());++i) if (named(i,"spine")) { bool last=true; bare=true; for (int c:m.nodes[std::size_t(i)].children) last&=!named(c,"spine"); if (last) head=i; }      // no head apart from the trunk: its front end leads
        for (int n=head;n>=0;n=m.nodes[std::size_t(n)].parent) { if (n!=head && !named(n,"neck") && !named(n,"spine")) { r.root=n; break; } chain.push_back(n); spine+=named(n,"spine"); }
        const bool grown=spine<6; if (grown && chain.size()<8) return r; std::reverse(chain.begin(),chain.end());
        std::vector<mat4> still; aiverse::render::worldMatrices(m,rest,still); const std::size_t n=chain.size(); r.joints.resize(n); r.neck=n; std::vector<int> of(m.nodes.size(),-1); std::vector<Vec> at;
        for (std::size_t i=0;i<n;++i) { of[std::size_t(chain[i])]=int(i); r.joints[i].node=chain[i]; r.joints[i].low=1e9; at.push_back(Tread::point(still[std::size_t(chain[i])])); if (r.neck==n && !grown && named(chain[i],"neck")) r.neck=i; }
        for (std::size_t i=0;i<n;++i) { auto& j=r.joints[i]; j.high=at[i].y; if (i+1<n) { j.gap=std::hypot(at[i+1].x-at[i].x,at[i+1].z-at[i].z); r.length+=j.gap; }
            const Vec way=at[std::min(i+1,n-1)]-at[i ? i-1 : 0]; j.way=i+1==n ? Turn{} : frame(way,{0,1,0}); const quat q=aiverse::render::rotationOf(still[std::size_t(chain[i])]); j.own=turn(q); }
        r.length-=1; r.front=at.back().z;
        skin([&](float3 p, int joint, double share) { const int i=of[std::size_t(m.skins[0].joints[std::size_t(joint)])]; if (i<0 || share<.5) return; auto& j=r.joints[std::size_t(i)]; j.low=std::min(j.low,double(p.y)); j.wide=std::max(j.wide,std::fabs(double(p.x))); });
        for (auto& j:r.joints) if (j.low>1e8) j.low=0;
        if (grown) for (std::size_t i=n/3;i<n && r.neck==n;++i) if (r.joints[i].low>r.joints[i].wide) r.neck=i;      // a grown trunk calls all of itself a neck: its front is what stands off the ground by more than half its width
        if (bare) for (std::size_t i=n/3;i<n && r.neck==n;++i) if (r.joints[i].wide<=0) r.neck=i-1;      // no head apart: the joints with no skin of their own lie inside it, and the one before them carries it
        r.neck=std::min(r.neck,n-1);      // and the head is always carried, the belly ends before it
        for (int k=0;k<3;++k) { double was=r.joints[0].low; for (std::size_t i=1;i+1<n;++i) { const double own=r.joints[i].low; r.joints[i].low=was*.25+own*.5+r.joints[i+1].low*.25; was=own; } }      // a scale that stands out is no reason to lift the belly
        // The wave of its own walk: as long as the way of one cycle, as wide as the joints swing.
        r.wave=std::max({stride,.2*r.length,10*r.length/double(n-1)});      // of fewer than ten joints it is a broken line, not a bend
        for (int k=0;k<24;++k) { Pose p=rest; std::vector<mat4> w; aiverse::render::sampleClip(*walk,walk->duration*float(k)/24,p); aiverse::render::worldMatrices(m,p,w); for (std::size_t i=0;i<r.neck;++i) r.swing=std::max(r.swing,std::fabs(double(w[std::size_t(chain[i])].at(0,3)))); }
        // GIVEN(chain-bend): a joint of the model stands for several vertebrae and bends by up to 29 degrees; by the joints of the trunk itself.
        const double k=2*planet::kPi/r.wave; r.swing=std::min({r.swing*r.wave/std::max(stride,1e-9),.14*r.wave,.5/(k*k*r.length/double(n-1))});
        std::vector<int> all{chain[0]}; for (std::size_t i=0;i<all.size();++i) { if (of[std::size_t(all[i])]<0) r.rest.push_back(all[i]); for (int c:m.nodes[std::size_t(all[i])].children) all.push_back(c); }
        return r;
    }

    /// One picture. going: how much of the pose is the walk, 0..1; id: gives every body waves of its own. ground: as for Tread::tread.
    /// solid(from, way, far): metres to a stone on a straight line, below 0 when there is none. pose: what the clips leave; only its front counts, and only
    /// while the body rests. world goes out with every joint on its place in the axes ax.
    template<class Ground, class Solid> static void crawl(const aiverse::render::Model& m, const Rig& rig, State& st, const Tread::Body& body, const Tread::Axes& ax, double going, std::uint32_t id, double now, const Ground& ground, const Solid& solid, const Pose& rest, const Pose& pose, std::vector<mat4>& world) {
        const double size=body.size, L=rig.length*size, R=body.radius; const Vec here=body.up*R, aim=here+body.way*(rig.front*size*.96); const std::size_t n=rig.joints.size();
        double dt=now-st.at; const double step=planet::length(here-st.last); const bool fresh=st.track.empty() || dt<0 || step>L*.5 || (dt>.5 && step>L*.05); dt=std::clamp(dt,0.,.1); st.at=now; st.last=here;
        const Of of{rig,size,L/kFine,double(id%89)*.73};
        if (fresh) { st={}; st.at=now; st.last=here; st.low=going; st.way=body.way; st.nose=planet::normalize(aim-body.way*(L*1.25))*R; st.gone=of.chance*rig.wave; go(of,st,L*1.25,[&] { return 0.; }); }
        else if (step>1e-7) {
            // The head keeps pace with the body as the rules move it, and comes back to its line by a bend no tighter than its own wave.
            const double off=planet::dot(aim-st.nose,body.way), way=step*std::clamp(1+2*off/L,.35,1.35); double shy=0; bool asked=false;
            go(of,st,way,[&] { if (!asked) { asked=true; shy=shies(rig,st,body,L,size,ground,solid); } const Vec to=aim+body.way*(L*.3)-st.nose, side=planet::cross(planet::normalize(st.nose),st.way); return shy!=0 ? shy : std::clamp(std::atan2(planet::dot(to,side),planet::dot(to,st.way))*4,-kBend,kBend); });
        }
        st.low+=(going-st.low)*(1-std::exp(-dt*3.5));

        // ---- where each joint lies: back along the track from the head, as far along it from the next one as the bones are long
        st.spots.resize(n); const Vec front=waves(of,st); std::size_t at=st.track.size();
        for (std::size_t i=n;i-->0;) { Spot& s=st.spots[i]; Vec p=front;
            if (i+1<n) { const Vec from=st.spots[i+1].at; const auto &a=rig.joints[i], &b=rig.joints[i+1]; const bool lies=i+1<rig.neck;      // the front goes up and down and moves nothing behind it
                const double lift=lies ? (b.high-b.low-a.high+a.low)*size : 0, rise=st.spots[i+1].high-s.high+lift, whole=(lies ? std::hypot(a.gap,b.high-a.high) : a.gap)*size, gap=s.asked<0 ? a.gap*size : std::sqrt(std::max(whole*whole-rise*rise,whole*whole*.4));
                // A bone is straight: it spans the bend of the track, so it is laid from joint to joint and not along the way.
                double had=0; p=from; while (at>0) { const double d=planet::length(st.track[at-1]-from); if (d>gap) break; had=d; p=st.track[--at]; }
                if (at>0) { const double d=planet::length(st.track[at-1]-from); p=p+(st.track[at-1]-p)*((gap-had)/std::max(d-had,1e-9)); } else { const Vec on=p-from; const double l=planet::length(on); if (l>1e-9) p=from+on*(gap/l); } }
            if (planet::length(p-s.at)>.0003*L || now-s.asked>kAgain || s.asked<0) { double h=0; Vec k=body.up; if (ground(planet::normalize(p),h,&k)) { s.high=h; s.normal=k; } else if (s.asked<0) { s.high=body.height; s.normal=body.up; } s.asked=now; }
            s.at=p; }

        // ---- and how it is turned there
        std::vector<Vec>& place=places(n); for (std::size_t i=0;i<n;++i) { const auto& j=rig.joints[i]; const Spot& s=st.spots[i]; place[i]=Tread::inside(ax,planet::normalize(s.at)*(R+s.high)+body.up*((j.high-j.low*(i<rig.neck ? 1 : kDown*st.low))*size),size); }
        const auto in=[&](Vec v) { return Vec{planet::dot(v,ax.side),planet::dot(v,ax.up),planet::dot(v,ax.fore)}; };
        Turn more; Vec was, now_;       // more: what the front does beside crawling, summed from its first joint on
        for (std::size_t i=0;i<n;++i) { const auto& j=rig.joints[i]; const Vec up=in(i<rig.neck ? st.spots[i].normal : planet::normalize(st.spots[i].normal*st.low+body.up*(1.001-st.low)));
            Vec way=place[std::min(i+1,n-1)]-place[i ? i-1 : 0]; if (i+1==n) { way.y=0; way=planet::normalize(way)*.45+planet::normalize(in(st.way))*.55; way=way-up*planet::dot(way,up); }      // the head looks where it goes, it does not wag
            const Turn lies=frame(way,up)*j.way.back(); const Vec p=i<rig.neck || i==0 ? place[i] : now_+more*(place[i]-was); was=place[i]; now_=p; Turn t=more*lies;
            if (i>=rig.neck) { const auto &a=rest[std::size_t(j.node)].r, &b=pose[std::size_t(j.node)].r; const quat d=aiverse::render::nlerp({0,0,0,1},aiverse::render::qnormalize(quat{-a.x,-a.y,-a.z,a.w}*b),float(1-st.low)); t=t*(j.own*turn(d)*j.own.back()); more=t*lies.back(); }
            const Turn w=t*j.own; mat4& o=world[std::size_t(j.node)]; const Vec c[4]{w.x,w.y,w.z,p}; for (int k=0;k<4;++k) { o.m[k*4]=float(c[k].x); o.m[k*4+1]=float(c[k].y); o.m[k*4+2]=float(c[k].z); } }
        for (int i:rig.rest) { const auto& p=pose[std::size_t(i)]; world[std::size_t(i)]=world[std::size_t(m.nodes[std::size_t(i)].parent)]*mat4::trs(p.t,p.r,p.s); }
    }
    /// Metres from the middle of the planet, on the ground under a joint.
    static Vec under(const State& st, std::size_t i, double radius) { const auto& s=st.spots[i]; return planet::normalize(s.at)*(radius+s.high); }

private:
    static constexpr double kFine=240, kKept=2.5, kBend=3.2, kAgain=.15, kDown=.9;      // pieces of the track in a body's length; lengths of it that are kept; the tightest bend of the way, in bodies' lengths; seconds; how far the front comes down on the way
    struct Of { const Rig& rig; double size, piece, chance; };
    static Turn turn(quat q) { const auto a=q.rotate({1,0,0}), b=q.rotate({0,1,0}), c=q.rotate({0,0,1}); return {{a.x,a.y,a.z},{b.x,b.y,b.z},{c.x,c.y,c.z}}; }
    static Turn frame(Vec way, Vec up) { const Vec z=planet::normalize(way), x=planet::normalize(planet::cross(up,z)); return {x,planet::cross(z,x),z}; }
    static std::vector<Vec>& places(std::size_t n) { static thread_local std::vector<Vec> v; v.resize(n); return v; }
    /// A sine with rounder crests: a body bends evenly, not at one joint.
    static double round(double a) { return std::sin(a)+.03*std::sin(3*a); }
    /// The head on its wave: depends on nothing but the metres crawled, so the track never moves. No two bends are quite alike.
    static Vec waves(const Of& o, const State& st) {
        const double k=2*planet::kPi/(o.rig.wave*o.size), s=st.gone*k, out=o.rig.swing*o.size*(1+.16*std::sin(s*.53+o.chance*2))*round(s+.35*std::sin(s*.37+o.chance)); const Vec side=planet::cross(planet::normalize(st.nose),st.way); return st.nose+side*out;
    }
    /// The nose goes on by so many metres. bend(): how much it turns, in turns of a body's length.
    template<class Bend> static void go(const Of& o, State& st, double way, const Bend& bend) {
        const double L=o.piece*kFine, R=planet::length(st.nose);
        while (way>1e-9) { const double d=std::min(way,o.piece-st.since), a=bend()*d/L; way-=d; Vec up=planet::normalize(st.nose); const Vec side=planet::cross(up,st.way); st.way=st.way*std::cos(a)+side*std::sin(a); st.nose=planet::normalize(st.nose+st.way*d)*R; up=planet::normalize(st.nose); st.way=planet::normalize(st.way-up*planet::dot(st.way,up)); st.gone+=d; st.since+=d;
            if (st.since>=o.piece-1e-9) { st.since=0; st.track.push_back(waves(o,st)); if (st.track.size()>std::size_t(kFine*kKept*1.3)) st.track.erase(st.track.begin(),st.track.end()-std::ptrdiff_t(kFine*kKept)); } }
    }
    /// Feelers along both sides of its way and one in the middle: the nearer the stone, the sharper it turns to the free side; 0: nothing there.
    template<class Ground, class Solid> static double shies(const Rig& rig, State& st, const Tread::Body& body, double L, double size, const Ground& ground, const Solid& solid) {
        const double far=.42*L, R=body.radius, wide=(rig.swing+rig.joints[rig.neck/2].wide)*size*1.15, over=std::max(.6*rig.joints[rig.neck/2].high*size,std::min(.02,.02*L)); const Vec side=planet::cross(planet::normalize(st.nose),st.way); double d[3];
        for (int i=0;i<3;++i) { const Vec a=st.nose+side*(wide*(i-1)), b=a+st.way*far; double h=body.height, g=body.height; ground(planet::normalize(a),h,nullptr); ground(planet::normalize(b),g,nullptr); const Vec from=planet::normalize(a)*(R+h+over), to=planet::normalize(b)*(R+g+over); const double t=solid(from,planet::normalize(to-from),far); d[i]=t>0 && t<far ? t : far; }
        const double least=std::min({d[0],d[1],d[2]}); if (least>=far) return 0; if (std::fabs(d[0]-d[2])>.02*far) st.aside=d[0]<d[2] ? 1 : -1;
        return st.aside*kBend*1.5*(1-.6*least/far);
    }
};

} // namespace genesis::world

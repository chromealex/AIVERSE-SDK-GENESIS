#pragma once
// Feet of walking bodies on uneven ground, for any number of legs. The clip gives the gait; this keeps it on the ground there is:
//  - a foot that is down holds its place on the planet while the body moves, turns or comes to rest over it, and lies along the ground;
//  - a foot whose place has fallen too far behind takes a step of its own, never beside a leg that is in the air already;
//  - the trunk takes its height and its lean from the ground under all feet, and sinks when a leg would not reach.
// No renderer: Herd.h draws, tread_check.cpp measures. Metres of the planet are doubles, the model's own axes are side, up, fore.
#include "../planet/Tile.h"
#include "engine/render/Animation.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

namespace genesis::world {

class Tread {
public:
    using Vec=planet::Vec; using Pose=aiverse::render::Pose; using mat4=aiverse::render::mat4; using quat=aiverse::render::quat; using float3=aiverse::render::float3;
    /// hip, knee and the bone the two reach with; the foot is that bone or one below it.
    /// tip: the place of the sole the leg stands on, in the axes of the foot's bone; at: where it is in the model at rest; edge: the outermost
    /// points of the sole; low, base: height of the lowest of them at rest and while it stands in the walk; stands: when that is, over one cycle.
    /// straight: how far a leg is stretched at the most, a share of its bones; a people like us stands on straight knees.
    /// hurries: it stands for less than half a cycle, as in a run.
    struct Leg { int a=-1, b=-1, c=-1, foot=-1; float3 tip, at; double low=0, base=0, reach=0, air=.2, wide=0; std::vector<int> below; std::vector<float3> edge; std::array<bool,32> stands{}; bool hurries() const { return std::count(stands.begin(),stands.end(),true)<16; } bool down(double phase) const { return stands[std::size_t((phase-std::floor(phase))*32)&31]; } };
    static constexpr double kStands=.72;        // the belly over the ground, as a share of the bones of a leg
    struct Rig { std::vector<Leg> legs; double top=1, straight=.97; bool any() const { return !legs.empty(); } };
    struct Step { Vec hold, off, normal, lies; double high=0, asked=-1, s=0, sink=0, gave=-1e9, stood=-1e9; bool down=true, own=false, over=false; };     // over: farther than the leg reaches; hold: metres from the middle of the planet, on the ground; off: how far the foot is from where the clip wants it; sink: metres it has still to go down into a print that was made under it
    struct State { std::vector<Step> legs; Vec from; double at=-1e9, rise=0, slope=0, lean=0, sag=0; };
    /// Where the body is: the unit way up, east of the heading, the heading, metres. height, slope and lean are given and taken.
    struct Body { Vec up, flank, way; double radius=1, size=1, height=0, slope=0, lean=0; };
    struct Axes { Vec side, up, fore, root; };

    static Vec point(const mat4& m) { return {m.at(0,3),m.at(1,3),m.at(2,3)}; }
    static Axes axes(const Body& b) {
        const Vec up=planet::normalize(b.up-b.way*b.slope-b.flank*b.lean), fore=planet::normalize(b.way-up*planet::dot(b.way,up)); return {planet::cross(up,fore),up,fore,b.up*(b.radius+b.height)};
    }

    /// Adds the leg that ends in this node, if it is a foot: hoof, toe or mtoe on a chain down from humerus, femur or mfemur.
    static void leg(const aiverse::render::Model& m, int node, Rig& rig) {
        const auto starts=[&](int i, std::initializer_list<const char*> names) { for (const char* p:names) if (m.nodes[std::size_t(i)].name.rfind(p,0)==0) return true; return false; };
        if (!starts(node,{"hoof","toe","mtoe"})) return;
        std::vector<int> up{node}; bool whole=false; for (int p=m.nodes[std::size_t(node)].parent;p>=0 && !whole;p=m.nodes[std::size_t(p)].parent) { up.push_back(p); whole=starts(p,{"humerus","femur","mfemur"}); }
        if (!whole || up.size()<3) return; const auto e=up.size(); Leg l; l.foot=node; l.a=up[e-1]; l.b=up[e-2]; l.c=up[e-3]; rig.legs.push_back(l);
    }
    /// Lengths, order round the body, and from the walk itself which place of each sole stands still on the ground, and when. A hoof rolls over
    /// its tip, a pad stands on its middle: nothing but the clip knows. speed: metres a second at which the clip belongs.
    /// skin(take): calls take(place at rest, joint of the skin, share) for every vertex of the finest mesh and each of its joints.
    template<class Skin> static void measure(const aiverse::render::Model& m, const Pose& rest, const aiverse::render::AnimClip* walk, double speed, double top, const Skin& skin, Rig& rig) {
        rig.top=top; std::vector<mat4> still; aiverse::render::worldMatrices(m,rest,still); const auto span=[&](int x, int y) { return planet::length(point(still[std::size_t(x)])-point(still[std::size_t(y)])); };
        std::vector<std::vector<float3>> soles(rig.legs.size()); std::vector<int> owner(m.nodes.size(),-1);
        for (std::size_t i=0;i<rig.legs.size();++i) { auto& l=rig.legs[i]; l.reach=span(l.a,l.b)+span(l.b,l.c); l.below.clear(); gather(m,l.c,l.below); std::vector<int> own; gather(m,l.foot,own); for (int n:own) owner[std::size_t(n)]=int(i); }
        skin([&](float3 at, int joint, double share) { if (share<.5) return; const int i=owner[std::size_t(m.skins[0].joints[std::size_t(joint)])]; if (i>=0) soles[std::size_t(i)].push_back(at); });
        std::vector<std::vector<mat4>> steps; if (walk) for (int i=0;i<32;++i) { Pose p=rest; aiverse::render::sampleClip(*walk,walk->duration*(float(i)+.5f)/32,p); steps.emplace_back(); aiverse::render::worldMatrices(m,p,steps.back()); }
        const double way=walk ? speed*walk->duration/32 : 0;
        for (std::size_t j=0;j<rig.legs.size();++j) { auto& l=rig.legs[j]; auto& sole=soles[j]; const mat4 in=still[std::size_t(l.foot)].inverse(); l.tip={0,0,0}; l.stands.fill(true);
            float low=1e9f; for (const auto& p:sole) low=std::min(low,p.y); const auto whole=sole; std::erase_if(sole,[&](const float3& p) { return p.y>low+.05*top; });      // a rolling foot leaves the ground with its toe, which may curve up
            l.low=l.base=sole.empty() ? 0 : low; l.edge.clear();
            for (int k=0;k<17 && !sole.empty();++k) { const double a=k*planet::kPi/4, w=k==16 ? 0 : k<8 ? .35 : 1.5; const float3 d{float(w*std::cos(a)),-1,float(w*std::sin(a))}; const float3 e=in.transformPoint(*std::max_element(whole.begin(),whole.end(),[&](const float3& p, const float3& q) { return aiverse::render::dot(p,d)<aiverse::render::dot(q,d); }));
                if (std::none_of(l.edge.begin(),l.edge.end(),[&](const float3& o) { return aiverse::render::length(o-e)<1e-5f; })) l.edge.push_back(e); }
            for (const auto& p:sole) for (const auto& q:{std::cref(sole.front()),std::cref(sole[sole.size()/2])}) l.wide=std::max(l.wide,.5*std::hypot(double(p.x-q.get().x),double(p.z-q.get().z)));      // half of the print
            // Some two dozen places of the sole, its middle among them.
            float3 middle{}; for (const auto& p:sole) middle=middle+p*(1.f/float(sole.size())); std::vector<float3> tries; if (!sole.empty()) { tries.push_back({middle.x,low,middle.z}); for (std::size_t i=0;i<sole.size();i+=std::max<std::size_t>(1,sole.size()/40)) tries.push_back(sole[i]); }
            double best=1e9; for (const auto& at:tries) { const float3 tip=in.transformPoint(at); if (steps.empty()) { l.tip=tip; break; }
                std::array<Vec,32> path; std::array<bool,32> on{}; double floor=1e9, slip=0; int n=0; for (int i=0;i<32;++i) { const float3 q=steps[std::size_t(i)][std::size_t(l.foot)].transformPoint(tip); path[std::size_t(i)]={q.x,q.y,q.z}; }
                std::array<double,32> heights; for (int i=0;i<32;++i) heights[std::size_t(i)]=path[std::size_t(i)].y; std::sort(heights.begin(),heights.end()); floor=heights[8];      // more than a quarter of a cycle every foot stands
                for (std::size_t i=0;i<32;++i) { const Vec d=path[(i+1)&31]-path[i]; const double off=std::hypot(d.x,d.z+way); on[i]=off<.35*way && std::fabs(path[i].y-floor)<.02*top; if (on[i]) { ++n; slip+=off+std::fabs(d.y); } }
                const double score=n ? (slip/n/way+.02)/double(n)+.02*double(planet::length(Vec{at.x-middle.x,0,at.z-middle.z}))/l.reach/32 : 1e8; if (score<best) { best=score; l.tip=tip; l.stands=on; } }
            { double sum=0; int n=0; for (std::size_t i=0;i<steps.size();++i) if (l.stands[i] && !l.edge.empty()) { double least=1e9; for (const auto& e:l.edge) least=std::min(least,double(steps[i][std::size_t(l.foot)].transformPoint(e).y)); sum+=least; ++n; } if (n) l.base=sum/n; }
            if (best<1e7) { const auto on=l.stands; int n=0; for (std::size_t i=0;i<32;++i) { l.stands[i]=on[i] || on[(i+31)&31] || (on[(i+30)&31] && on[(i+1)&31]); n+=!l.stands[i]; } l.air=std::max(.08,double(walk->duration)*n/32); } else l.stands.fill(true);
            l.at=still[std::size_t(l.foot)].transformPoint(l.tip); }
        double x=0, z=0; for (const auto& l:rig.legs) { x+=l.at.x; z+=l.at.z; } if (!rig.legs.empty()) { x/=double(rig.legs.size()); z/=double(rig.legs.size()); }
        std::sort(rig.legs.begin(),rig.legs.end(),[&](const Leg& p, const Leg& q) { return std::atan2(p.at.x-x,p.at.z-z)<std::atan2(q.at.x-x,q.at.z-z); });
    }

    /// One picture. going: how much of the pose is the walk, 0..1; phase: of its clip, in cycles. ground(direction, metres over the radius, normal or null): false where none is loaded.
    /// The pose and its matrices come in as the clips leave them, and go out with the feet on the ground; the body's height and lean likewise.
    template<class Ground> static Axes tread(const aiverse::render::Model& m, const Rig& rig, State& st, Body& body, double going, double phase, double now, const Ground& ground, Pose& pose, std::vector<mat4>& world) {
        const std::size_t n=rig.legs.size(); double dt=now-st.at; const Vec here=body.up*body.radius; double limb=0; for (const auto& l:rig.legs) limb+=l.reach*body.size/double(std::max<std::size_t>(n,1));
        // A body that comes a good part of a leg farther in one picture, on a slow computer or in a film that is wound, stands there as the clip has it: its feet cannot be drawn after it.
        const bool fresh=st.legs.size()!=n || dt>.5 || dt<0 || planet::length(here-st.from)>(dt>.1 ? kLeap : kFar)*limb; dt=std::clamp(dt,0.0,.1); st.at=now;
        if (fresh) { st={}; st.at=now; st.legs.resize(n); st.rise=body.height; st.slope=body.slope; st.lean=body.lean; } st.from=here; body.height=st.rise; body.slope=st.slope; body.lean=st.lean;
        const double size=body.size, top=rig.top*size; Axes ax=axes(body);
        const auto want=[&](std::size_t i) { const Vec p=sole(world,rig.legs[i]); return ax.root+ax.side*(p.x*size)+ax.fore*(p.z*size); };
        const auto ask=[&](Step& s) { double h=0; Vec k=body.up; if (!ground(planet::normalize(s.hold),h,&k)) return false; s.high=h; s.normal=k; s.asked=now; s.hold=planet::normalize(s.hold)*(body.radius+h); return true; };
        const auto flat=[&](Vec v) { return v-body.up*planet::dot(v,body.up); };
        // A foot first seen where it stands may stand in its own print, on the rim of it: its slope is that of the ground round the print.
        const auto bed=[&](Step& s, const Leg& l) { double r=0; for (const auto& e:l.edge) r=std::max(r,double(std::hypot(e.x-l.tip.x,e.y-l.tip.y,e.z-l.tip.z))); r*=1.7*size; if (r<=0) return;
            const auto off=[&](const Vec& way, double& h) { return ground(planet::normalize(s.hold+way*r),h,static_cast<Vec*>(nullptr)); }; double e=0, w=0, n=0, z=0;
            if (off(ax.side,e) && off(ax.side*-1,w) && off(ax.fore,n) && off(ax.fore*-1,z)) s.normal=planet::normalize(body.up-flat(ax.side)*((e-w)/(2*r))-flat(ax.fore)*((n-z)/(2*r))); };

        // ---- where each foot is
        bool anew=fresh; int flying=0; for (const auto& s:st.legs) flying+=!s.down;
        std::vector<double>& far=scratch(n); double worst=0; std::size_t late=n;
        for (std::size_t i=0;i<n;++i) { Step& s=st.legs[i]; const Vec t=want(i); if (fresh) { s.hold=t; s.lies=s.normal=body.up; if (ask(s)) bed(s,rig.legs[i]); else s.hold=planet::normalize(t)*(body.radius+body.height); s.lies=s.normal; if (going>.15 && !rig.legs[i].down(phase)) { s.down=false; s.s=1; } }
            const double reach=rig.legs[i].reach*size; far[i]=s.down ? planet::length(flat(s.hold-t))/reach : 0; if (s.down && s.over && going>.5 && now-s.gave>kGiven && (reach<.3 || now-s.stood>.09*std::sqrt(reach) || rig.legs[i].hurries())) far[i]=std::max(far[i],kLate*1.6);
            // Who stands sets the feet back under the body, one leg after another; who walks waits for the clip as long as the leg can reach.
            const bool beside=!st.legs[(i+1)%n].down || !st.legs[(i+n-1)%n].down; const double bound=going>.5 ? kLate : kStray;
            if (far[i]>bound && far[i]>worst && (far[i]>kLate*1.5 || (!beside && flying<int(std::max<std::size_t>(1,n/3))))) { worst=far[i]; late=i; } }
        for (std::size_t i=0;i<n;++i) { Step& s=st.legs[i]; const Leg& l=rig.legs[i]; const Vec t=want(i); const bool lifted=going>.15 && !l.down(phase);
            if (s.down && (lifted || i==late)) { s.down=false; s.own=!lifted; s.s=0; s.off=flat(s.hold-t); }
            if (!s.down) {
                const double span=s.own ? std::clamp(.42*std::sqrt(l.reach*size),.16,.9) : l.air/std::max(std::sqrt(size),.3)*.8; const double was=s.s; s.s=std::min(1.0,s.s+dt/span);
                const double a=1-ease(was), b=1-ease(s.s); s.off=a>1e-6 ? s.off*(b/a) : Vec{}; const Vec from=s.hold; const double under=s.high; const bool known=s.asked>=0; s.hold=t+s.off;
                // A foot in the air over the edge of a stone does not leap up on it: what is steeper than any slope it makes up for within a few pictures.
                if (ask(s) && known) { const double rose=s.high-under, slope=kSteep*planet::length(flat(s.hold-from)); s.sink-=rose-std::clamp(rose,-slope,slope); }
                if (s.own ? s.s>=1 : !lifted) { s.down=true; s.own=false; s.stood=now; }
            // It keeps the slope it came down on: the ground now has its own print in it, and the rim of that would turn the foot over.
            } else if (now-s.asked>kAgain) { const double was=s.high; const Vec lay=s.normal; if (ask(s)) { if (std::fabs(s.high-was)>.03*top) anew=true; else { s.normal=lay; s.sink+=was-s.high; if (was-s.high>.008*top) s.gave=now; } } }
            s.sink*=std::exp(-dt*(s.down ? 16 : 13)); if (std::fabs(s.sink)<1e-5*top) s.sink=0;
            const Vec k=s.down ? s.normal : body.up; s.lies=planet::normalize(s.lies+(k-s.lies)*(1-std::exp(-dt*14)));
        }

        // Finer ground was drawn under feet that stand: all of them and the trunk go there at once.
        if (anew && !fresh) for (std::size_t i=0;i<n;++i) if (Step& s=st.legs[i]; s.down && ask(s)) bed(s,rig.legs[i]);

        // ---- the trunk: a plane through the ground under all feet, with a little pull to the level
        if (n>=3) {
            double reach=0; for (const auto& l:rig.legs) reach+=l.reach*size;       // light bodies stay upright across a slope and bend the upper legs; pillars of two metres do not bend, the trunk goes over with the ground
            double uu=0, vv=0, uv=0, u1=0, v1=0, z1=0, uz=0, vz=0; const double k=1/double(n);
            for (const auto& s:st.legs) { const Vec d=s.hold-ax.root; const double u=planet::dot(d,body.way), v=planet::dot(d,body.flank), z=planet::length(s.hold)-body.radius; u1+=u*k; v1+=v*k; z1+=z*k; uu+=u*u*k; vv+=v*v*k; uv+=u*v*k; uz+=u*z*k; vz+=v*z*k; }
            uu-=u1*u1; vv-=v1*v1; uv-=u1*v1; uz-=u1*z1; vz-=v1*z1; const double pull=.05*(uu+vv)+1e-6; uu+=pull; vv+=pull; const double det=uu*vv-uv*uv;
            const double slope=std::clamp((uz*vv-vz*uv)/det,-.6,.6), lean=std::clamp((vz*uu-uz*uv)/det,-.6,.6)*(n>4 ? 1 : kUpright+(1-kUpright)*std::clamp(reach/double(n)-1,0.,.9)), height=z1-slope*u1-lean*v1, e=anew ? 1 : 1-std::exp(-dt*7);
            st.slope+=(slope-st.slope)*e; st.lean+=(lean-st.lean)*e; st.rise+=(height-st.rise)*e;
        } else { double z=0; for (const auto& s:st.legs) z+=planet::length(s.hold)-body.radius; if (n) st.rise+=(z/double(n)-st.rise)*(anew ? 1 : 1-std::exp(-dt*9)); }
        body.slope=st.slope; body.lean=st.lean; body.height=st.rise; ax=axes(body);

        // ---- the goals, and how far the trunk has to come down for the longest of them
        std::vector<Goal>& goals=aims(n); double base=0; for (const auto& l:rig.legs) base+=(l.low+(l.base-l.low)*going)/double(n); ax.root=ax.root-ax.up*(base*size);
        const auto aim=[&](std::size_t i) { const Step& s=st.legs[i]; const Leg& l=rig.legs[i]; Goal& g=goals[i]; const mat4 &foot=world[std::size_t(l.foot)], &c=world[std::size_t(l.c)];
            const double up=s.down ? 0 : (s.own ? std::sin(planet::kPi*s.s)*.13*l.reach : 0)+std::max(0.,lowest(foot,l)-l.base); const Vec on=inside(ax,s.hold+body.up*(up*size+s.sink),size);
            // The foot keeps the turn the clip gave it, laid along the ground, and turns about the place it stands on.
            const Vec k=s.lies; const float3 lies=aiverse::render::normalize(float3{float(planet::dot(k,ax.side)),float(planet::dot(k,ax.up)),float(planet::dot(k,ax.fore))}), q=aiverse::render::cross({0,1,0},lies); const quat laid=aiverse::render::qnormalize(quat{q.x,q.y,q.z,1+lies.y});
            g.shank=aiverse::render::rotationOf(c); g.foot=laid*aiverse::render::rotationOf(foot); const float3 arm=g.foot.rotate(l.tip); float deep=0; for (const auto& e:l.edge) deep=std::min(deep,aiverse::render::dot(g.foot.rotate(e)-arm,lies));      // the lowest edge touches the ground, not the place it turns about
            const Vec ankle=on-Vec{arm.x,arm.y,arm.z}-Vec{lies.x,lies.y,lies.z}*double(deep); g.to=ankle-(point(foot)-point(c)); };
        double sag=0;
        for (std::size_t i=0;i<n;++i) { aim(i); const Leg& l=rig.legs[i]; const Vec c=goals[i].to, hip=point(world[std::size_t(l.a)]); const double r=l.reach*rig.straight, x=c.x-hip.x, z=c.z-hip.z;
            if (st.legs[i].down) sag=std::max(sag,hip.y-c.y-std::sqrt(std::max(0.0,r*r-x*x-z*z))); }
        sag=std::min(sag,kSag*rig.top)*size; st.sag+=fresh ? sag-st.sag : std::max((sag-st.sag)*(1-std::exp(-dt*(sag>st.sag ? 11 : 4))),-.4*dt*rig.top*size);      // up again no faster than a heavy body is lifted
        ax.root=ax.root-ax.up*st.sag;

        // ---- the legs
        for (std::size_t i=0;i<n;++i) { aim(i); const Leg& l=rig.legs[i]; const Goal& g=goals[i]; const Vec hip=point(world[std::size_t(l.a)]), knee=point(world[std::size_t(l.b)]), end=point(world[std::size_t(l.c)]), pole=knee+(knee-(hip+end)*.5)*4;
            aiverse::render::solveTwoBoneIK(m,pose,world,l.a,l.b,l.c,narrow(g.to),narrow(pole));
            st.legs[i].over=planet::length(g.to-hip)>l.reach*1.004;
            turn(m,pose,world,l.b,l.c,l.foot==l.c ? g.foot : g.shank,l.below); if (l.foot!=l.c) turn(m,pose,world,m.nodes[std::size_t(l.foot)].parent,l.foot,g.foot,l.below);
        }
        return ax;
    }
    /// Metres of the body's own axes, before its size.
    static Vec inside(const Axes& a, Vec p, double size) { const Vec d=p-a.root; return Vec{planet::dot(d,a.side),planet::dot(d,a.up),planet::dot(d,a.fore)}*(1/size); }

    /// Where a forefoot comes down in the walk: phase of the clip, metres to the left and ahead of the middle of the body, before its size. leg -1: it has none.
    struct Fall { int leg=-1; double phase=0, left=0, fore=0, aside=0, ahead=0; };      // aside, ahead: from there to the middle of the sole
    template<class Act> static Fall fall(const aiverse::render::Model& m, const Rig& rig, bool left, bool hind, const Act& act) {
        Fall o; std::vector<mat4> w; double far=0;
        for (std::size_t i=0;i<rig.legs.size();++i) { const auto& at=rig.legs[i].at; if ((at.x>0)==left && (o.leg<0 || (hind ? at.z<far : at.z>far))) { o.leg=int(i); far=at.z; } }
        if (o.leg<0) return o; const Leg& l=rig.legs[std::size_t(o.leg)];
        for (int i=0;i<32;++i) if (l.stands[std::size_t(i)] && !l.stands[std::size_t((i+31)%32)]) o.phase=i/32.;
        aiverse::render::worldMatrices(m,act(o.phase),w); const Vec p=sole(w,l); o.left=p.x; o.fore=p.z;
        aiverse::render::worldMatrices(m,act(o.phase+.2),w); const Vec q=sole(w,l); double x0=1e9, x1=-1e9, z0=1e9, z1=-1e9; for (const auto& e:l.edge) { const float3 k=w[std::size_t(l.foot)].transformPoint(e); x0=std::min(x0,double(k.x)); x1=std::max(x1,double(k.x)); z0=std::min(z0,double(k.z)); z1=std::max(z1,double(k.z)); }
        if (!l.edge.empty()) { o.aside=(x0+x1)/2-q.x; o.ahead=(z0+z1)/2-q.z; } return o;
    }

    /// Sets the turn of a bone in the model's axes and refreshes what hangs on it.
    static void turn(const aiverse::render::Model& m, Pose& pose, std::vector<mat4>& world, int parent, int node, quat q, const std::vector<int>& below) {
        const quat r=aiverse::render::rotationOf(world[std::size_t(parent)]); pose[std::size_t(node)].r=aiverse::render::qnormalize(quat{-r.x,-r.y,-r.z,r.w}*q);
        for (int i:below) { const auto& p=pose[std::size_t(i)]; world[std::size_t(i)]=world[std::size_t(m.nodes[std::size_t(i)].parent)]*mat4::trs(p.t,p.r,p.s); }
    }

private:
    static double lowest(const mat4& foot, const Leg& l) { double y=1e9; for (const auto& e:l.edge) y=std::min(y,double(foot.transformPoint(e).y)); return l.edge.empty() ? double(foot.transformPoint(l.tip).y) : y; }
    struct Goal { Vec to; quat shank, foot; };
    static Vec sole(const std::vector<mat4>& w, const Leg& l) { const float3 p=w[std::size_t(l.foot)].transformPoint(l.tip); return {p.x,p.y,p.z}; }
    static std::vector<Goal>& aims(std::size_t n) { static thread_local std::vector<Goal> v; v.resize(n); return v; }
    static constexpr double kLeap=.2, kFar=4;      // of a leg: between two pictures more than a tenth of a second apart, between any two
    static constexpr double kGiven=.9;      // seconds a leg may be too short after the ground gave way under it: the foot goes down, it does not step anew
    static constexpr double kSteep=.7;            // no slope that anybody walks on
    static constexpr double kStray=.10, kLate=.42, kAgain=.12, kSag=.22, kUpright=.5;   // shares of a leg; seconds; of the height; of the slope to the side that the trunk of a light four-legged body takes
    static double ease(double s) { return s*s*(3-2*s); }
    static float3 narrow(Vec v) { return {float(v.x),float(v.y),float(v.z)}; }
    static std::vector<double>& scratch(std::size_t n) { static thread_local std::vector<double> v; v.assign(n,0); return v; }
    static void gather(const aiverse::render::Model& m, int node, std::vector<int>& out) { out.push_back(node); for (int c:m.nodes[std::size_t(node)].children) gather(m,c,out); }     // parents first
};

} // namespace genesis::world

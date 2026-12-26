#pragma once
// Feet of walking bodies on uneven ground, for any number of legs. The clip gives the gait; this keeps it on the ground there is:
//  - a foot that is down holds its place on the planet while the body moves, turns or comes to rest over it, and lies along the ground;
//  - a foot whose place has fallen too far behind takes a step of its own, never beside a leg that is in the air already;
//  - a body that turns sets its feet ahead of the turn, so that each stands under it half way through; on the spot a quick one lifts them by diagonals;
//  - the trunk takes its height and its lean from the ground under all feet, and sinks when a leg would not reach;
//  - a leg of one bone cannot bend: it meets the ground by going out to the side or in, and the trunk goes over it as over a stilt.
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
    /// hip, knee and the bone the two reach with; the foot is that bone or one below it. bones: 3 for three and more; with two the second one stands on its
    /// end and is b, c and foot; with one the whole leg is all four.
    /// tip: the place of the sole the leg stands on, in the axes of the foot's bone; at: where it is in the model at rest; edge: the outermost
    /// points of the sole; low, base: height of the lowest of them at rest and while it stands in the walk; stands: when that is, over one cycle.
    /// straight: how far a leg is stretched at the most, a share of its bones; a people like us stands on straight knees.
    /// hurries: it stands for less than half a cycle, as in a run.
    /// toes: what hangs on the end of such a leg, each with its far end in its own axes. heel: how high the end of a leg without a foot of its own stands over the ground its toes lie on.
    struct Leg { int a=-1, b=-1, c=-1, foot=-1, bones=3; struct Toe { int node=-1; float3 end; }; std::vector<Toe> toes; double heel=0; float3 tip, at; double low=0, base=0, reach=0, air=.2, wide=0; std::vector<int> below; std::vector<float3> edge; std::array<bool,32> stands{}; bool stiff() const { return bones==1; } bool ends() const { return bones<3; } bool hurries() const { return std::count(stands.begin(),stands.end(),true)<16; } bool down(double phase) const { return stands[std::size_t((phase-std::floor(phase))*32)&31]; } };
    static constexpr double kStands=.72;        // the belly over the ground, as a share of the bones of a leg
    struct Rig { std::vector<Leg> legs; double top=1, straight=.97; bool any() const { return !legs.empty(); } bool ends() const { return std::any_of(legs.begin(),legs.end(),[](const Leg& l) { return l.ends(); }); } };      // ends: some leg has no foot of its own to lay on the ground
    struct Step { Vec hold, off, normal, lies; double high=0, asked=-1, s=0, sink=0, twist=0, gave=-1e9, stood=-1e9; bool down=true, own=false, over=false, seeks=false; int edge=-1; Vec mark; struct Lie { double high=0; Vec at; }; std::vector<Lie> lie; };     // over: farther than the leg reaches; twist: radians the foot is turned from where the clip has it, for a sole that stands does not turn with the body; seeks: a stilt that should stand by now and has not met the ground, the trunk comes down for it; edge, mark: the lowest edge of a stilt that stands and its place, it rolls over that one; lie: height of the ground under the end of each toe, and where it was asked for; hold: metres from the middle of the planet, on the ground; off: how far the foot is from where the clip wants it; sink: metres it has still to go down into a print that was made under it
    struct State { std::vector<Step> legs; Vec from, faced; double at=-1e9, turns=0, rise=0, slope=0, lean=0, sag=0, over[3]{}; };      // faced, turns: the heading of the last picture and radians a second about the way up; over: how far the trunk stands off that plane on its stilts: down in metres of the body, down for a metre ahead, down for a metre to the side
    /// Where the body is: the unit way up, east of the heading, the heading, metres. height, slope and lean are given and taken.
    struct Body { Vec up, flank, way; double radius=1, size=1, height=0, slope=0, lean=0; Vec sway{}; };      // sway: metres to its side, up and forward by which the trunk goes over feet that stay (src/Standing.h)
    struct Axes { Vec side, up, fore, root; };

    static Vec point(const mat4& m) { return {m.at(0,3),m.at(1,3),m.at(2,3)}; }
    static Axes axes(const Body& b) {
        const Vec up=planet::normalize(b.up-b.way*b.slope-b.flank*b.lean), fore=planet::normalize(b.way-up*planet::dot(b.way,up)); return {planet::cross(up,fore),up,fore,b.up*(b.radius+b.height)};
    }

    /// Adds the leg that ends in this node, if it is a foot: hoof, toe or mtoe on a chain down from humerus, femur or mfemur, or a peg, which is a leg of one bone.
    static void leg(const aiverse::render::Model& m, int node, Rig& rig) {
        const auto starts=[&](int i, std::initializer_list<const char*> names) { for (const char* p:names) if (m.nodes[std::size_t(i)].name.rfind(p,0)==0) return true; return false; };
        if (starts(node,{"peg"})) { Leg l; l.a=l.b=l.c=l.foot=node; l.bones=1; rig.legs.push_back(l); return; }
        if (!starts(node,{"hoof","toe","mtoe"})) return;
        std::vector<int> up{node}; bool whole=false; for (int p=m.nodes[std::size_t(node)].parent;p>=0 && !whole;p=m.nodes[std::size_t(p)].parent) { up.push_back(p); whole=starts(p,{"humerus","femur","mfemur"}); }
        if (!whole || up.size()<2) return; const auto e=up.size(); Leg l; l.foot=node; l.a=up[e-1]; l.b=up[e-2]; l.c=e>2 ? up[e-3] : node; l.bones=int(std::min<std::size_t>(e,3)); rig.legs.push_back(l);
    }
    /// Lengths, order round the body, and from the walk itself which place of each sole stands still on the ground, and when. A hoof rolls over
    /// its tip, a pad stands on its middle: nothing but the clip knows. speed: metres a second at which the clip belongs.
    /// skin(take): calls take(place at rest, joint of the skin, share) for every vertex of the finest mesh and each of its joints.
    template<class Skin> static void measure(const aiverse::render::Model& m, const Pose& rest, const aiverse::render::AnimClip* walk, double speed, double top, const Skin& skin, Rig& rig) {
        rig.top=top; std::vector<mat4> still; aiverse::render::worldMatrices(m,rest,still); const auto span=[&](int x, int y) { return planet::length(point(still[std::size_t(x)])-point(still[std::size_t(y)])); };
        std::vector<std::vector<float3>> soles(rig.legs.size()); std::vector<std::vector<char>> firm(rig.legs.size()); std::vector<int> owner(m.nodes.size(),-1);
        for (std::size_t i=0;i<rig.legs.size();++i) { auto& l=rig.legs[i]; l.reach=span(l.a,l.b)+span(l.b,l.c); l.below.clear(); gather(m,l.ends() ? l.a : l.c,l.below); std::vector<int> own; gather(m,l.foot,own); for (int n:own) owner[std::size_t(n)]=int(i); }
        std::vector<float> floor(rig.legs.size(),1e9f); for (auto& l:rig.legs) if (l.ends()) { l.toes.clear(); for (int c:m.nodes[std::size_t(l.foot)].children) l.toes.push_back({c,{}}); }
        std::vector<float3> under(m.nodes.size(),{0,1e9f,0});      // the lowest skin on every bone that is in no foot
        double mx=0, mz=0, all=0; skin([&](float3 at, int joint, double share) { mx+=at.x*share; mz+=at.z*share; all+=share; if (share<.5) return; const int node=m.skins[0].joints[std::size_t(joint)], i=owner[std::size_t(node)]; if (i<0) { if (auto& u=under[std::size_t(node)]; at.y<u.y) u=at; return; } floor[std::size_t(i)]=std::min(floor[std::size_t(i)],at.y); if (!rig.legs[std::size_t(i)].ends() || node==rig.legs[std::size_t(i)].foot) { soles[std::size_t(i)].push_back(at); firm[std::size_t(i)].push_back(share>.9); } else for (auto& t:rig.legs[std::size_t(i)].toes) if (t.node==node) { const float3 e=still[std::size_t(node)].inverse().transformPoint(at); if (aiverse::render::length(e)>aiverse::render::length(t.end)) t.end=e; } });
        std::vector<std::vector<mat4>> steps; if (walk) for (int i=0;i<32;++i) { Pose p=rest; aiverse::render::sampleClip(*walk,walk->duration*(float(i)+.5f)/32,p); steps.emplace_back(); aiverse::render::worldMatrices(m,p,steps.back()); }
        const double way=walk ? speed*walk->duration/32 : 0;
        double belly=0, rests=1e9; /* the lowest of all; that of all but the tail, which may drag behind who walks */ if (!steps.empty()) for (std::size_t k=0;k<under.size();++k) if (under[k].y<1e8f) { const float3 own=still[k].inverse().transformPoint(under[k]); double sum=0; for (const auto& w:steps) sum+=double(w[k].transformPoint(own).y); belly=std::min(belly,sum/32); if (m.nodes[k].name.rfind("tail",0)!=0) rests=std::min(rests,sum/32); }      // how low the rest of the body lies on its way
        std::vector<char> idle(rig.legs.size(),0), hung(rig.legs.size(),0); for (std::size_t j=0;j<rig.legs.size();++j) { auto& l=rig.legs[j]; auto& sole=soles[j]; const mat4 in=still[std::size_t(l.foot)].inverse(); l.tip={0,0,0}; l.stands.fill(true);
            float low=1e9f; for (const auto& p:sole) low=std::min(low,p.y); auto whole=sole; std::vector<float3> own; /* what does not go along with the toes */ if (!l.toes.empty()) for (std::size_t i=0;i<sole.size();++i) if (firm[j][i] && sole[i].y<=low+.05*top) own.push_back(sole[i]); std::erase_if(sole,[&](const float3& p) { return p.y>low+.05*top; });      // a rolling foot leaves the ground with its toe, which may curve up
            l.low=l.base=sole.empty() ? 0 : low; l.edge.clear(); if (l.ends()) { whole=sole; l.heel=sole.empty() ? 0 : double(low-floor[j]); l.reach=std::max(1e-6,point(still[std::size_t(l.a)]).y-double(low)); }      // the flesh of such a foot goes up to the knee or the hip; its length is known when the place it stands on is
            for (int k=0;k<17 && !sole.empty();++k) { const double a=k*planet::kPi/4, w=k==16 ? 0 : k<8 ? .35 : 1.5; const float3 d{float(w*std::cos(a)),-1,float(w*std::sin(a))}; const float3 e=in.transformPoint(*std::max_element(whole.begin(),whole.end(),[&](const float3& p, const float3& q) { return aiverse::render::dot(p,d)<aiverse::render::dot(q,d); }));
                if (std::none_of(l.edge.begin(),l.edge.end(),[&](const float3& o) { return aiverse::render::length(o-e)<1e-5f; })) l.edge.push_back(e); }
            for (const auto& p:sole) for (const auto& q:{std::cref(sole.front()),std::cref(sole[sole.size()/2])}) l.wide=std::max(l.wide,.5*std::hypot(double(p.x-q.get().x),double(p.z-q.get().z)));      // half of the print
            // Some two dozen places of the sole, its middle among them.
            float3 middle{}; for (const auto& p:sole) middle=middle+p*(1.f/float(sole.size())); std::vector<float3> tries; if (!own.empty()) { sole=own; middle={}; for (const auto& p:sole) middle=middle+p*(1.f/float(sole.size())); low=std::min_element(sole.begin(),sole.end(),[](const float3& p, const float3& q) { return p.y<q.y; })->y; } if (!sole.empty()) { tries.push_back({middle.x,low,middle.z}); for (std::size_t i=0;i<sole.size();i+=std::max<std::size_t>(1,sole.size()/40)) tries.push_back(sole[i]); }
            double best=1e9; for (const auto& at:tries) { const float3 tip=in.transformPoint(at); if (steps.empty()) { l.tip=tip; break; }
                std::array<Vec,32> path; std::array<bool,32> on{}; double floor=1e9, slip=0; int n=0; for (int i=0;i<32;++i) { const float3 q=steps[std::size_t(i)][std::size_t(l.foot)].transformPoint(tip); path[std::size_t(i)]={q.x,q.y,q.z}; }
                std::array<double,32> heights; for (int i=0;i<32;++i) heights[std::size_t(i)]=path[std::size_t(i)].y; std::sort(heights.begin(),heights.end()); floor=heights[8];      // more than a quarter of a cycle every foot stands
                for (std::size_t i=0;i<32;++i) { const Vec d=path[(i+1)&31]-path[i]; const double off=std::hypot(d.x,d.z+way); on[i]=off<.35*way && std::fabs(path[i].y-floor)<.02*top; if (on[i]) { ++n; slip+=off+std::fabs(d.y); } }
                const double score=n ? (slip/n/way+.02)/double(n)+.02*double(planet::length(Vec{at.x-middle.x,0,at.z-middle.z}))/l.reach/32 : 1e8; if (score<best) { best=score; l.tip=tip; l.stands=on; } }
            { double sum=0; int n=0; for (std::size_t i=0;i<steps.size();++i) if (l.stands[i] && !l.edge.empty()) { double least=1e9; for (const auto& e:l.edge) least=std::min(least,double(steps[i][std::size_t(l.foot)].transformPoint(e).y)); sum+=least; ++n; } if (n) l.base=sum/n; }
            idle[j]=best>1e7 || std::count(l.stands.begin(),l.stands.end(),true)<4 || l.base-l.low>.03*top; hung[j]=!steps.empty() && l.base-belly>std::max(.5*l.reach,.03*top);
            if (best<1e7) { const auto on=l.stands; int n=0; for (std::size_t i=0;i<32;++i) { l.stands[i]=on[i] || on[(i+31)&31] || (on[(i+30)&31] && on[(i+1)&31]); n+=!l.stands[i]; } l.air=std::max(.004,double(walk->duration)*n/32); } else l.stands.fill(true);
            l.at=still[std::size_t(l.foot)].transformPoint(l.tip); if (l.ends()) l.reach=(l.stiff() ? 0 : span(l.a,l.b))+planet::length(Vec{l.at.x,l.at.y,l.at.z}-point(still[std::size_t(l.b)])); }
        // A leg that never comes to stand in the walk is no leg to walk on: it is carried, or drags behind a body that crawls.
        // Nor is one that hangs higher over the ground the trunk lies on than half its length: that body goes on its belly.
        const bool none=!steps.empty() && std::all_of(idle.begin(),idle.end(),[](char c) { return c!=0; });
        std::erase_if(rig.legs,[&](const Leg& l) { if (none || hung[std::size_t(&l-rig.legs.data())]) return true; if (steps.empty() || (!l.ends() && rig.legs.size()>1)) return false; return idle[std::size_t(&l-rig.legs.data())]!=0; });
        // One foot or two do not hold up a body whose trunk or arms lie on the ground all the way, nor one whose middle is not over them, nor one they touch the ground under for less than a third of the time: the trunk carries it, and the feet trail along.
        if (!rig.legs.empty() && rig.legs.size()<3) { double base=1e9, reach=0, wide=0; int on=0; for (const auto& l:rig.legs) { on+=int(std::count(l.stands.begin(),l.stands.end(),true)); base=std::min(base,l.base); reach=std::max(reach,l.reach); wide=std::max(wide,l.wide); }
            const auto &a=rig.legs.front().at, &b=rig.legs.back().at; const double x=all>0 ? mx/all : 0, z=all>0 ? mz/all : 0, dx=b.x-a.x, dz=b.z-a.z, l2=dx*dx+dz*dz, t=l2>0 ? std::clamp(((x-a.x)*dx+(z-a.z)*dz)/l2,0.,1.) : 0, off=std::hypot(a.x+t*dx-x,a.z+t*dz-z);
            if (rests-base<.01*top || off>wide+.5*reach || (!steps.empty() && on<10)) rig.legs.clear(); }
        double x=0, z=0; for (const auto& l:rig.legs) { x+=l.at.x; z+=l.at.z; } if (!rig.legs.empty()) { x/=double(rig.legs.size()); z/=double(rig.legs.size()); }
        std::sort(rig.legs.begin(),rig.legs.end(),[&](const Leg& p, const Leg& q) { return std::atan2(p.at.x-x,p.at.z-z)<std::atan2(q.at.x-x,q.at.z-z); });
    }

    /// One picture. going: how much of the pose is the walk, 0..1; phase: of its clip, in cycles. ground(direction, metres over the radius, normal or null): false where none is loaded.
    /// The pose and its matrices come in as the clips leave them, and go out with the feet on the ground; the body's height and lean likewise.
    template<class Ground> static Axes tread(const aiverse::render::Model& m, const Rig& rig, State& st, Body& body, double going, double phase, double now, const Ground& ground, Pose& pose, std::vector<mat4>& world) {
        const std::size_t n=rig.legs.size(); double dt=now-st.at; const Vec here=body.up*body.radius; double limb=0; for (const auto& l:rig.legs) limb+=l.reach*body.size/double(std::max<std::size_t>(n,1));
        // A body that comes a good part of a leg farther in one picture, on a slow computer or in a film that is wound, stands there as the clip has it: its feet cannot be drawn after it.
        const bool fresh=st.legs.size()!=n || dt>.5 || dt<0 || planet::length(here-st.from)>(dt>.1 ? kLeap : kFar)*limb; dt=std::clamp(dt,0.0,.1); st.at=now;
        if (fresh) { st={}; st.at=now; st.legs.resize(n); st.rise=body.height; st.slope=body.slope; st.lean=body.lean; } st.from=here;
        const double haste=1/std::sqrt(std::max(limb,1e-3)/1.5), falls=std::cbrt(std::max(1.,haste));      // a small body does everything quicker: over a time that goes as the root of its legs they fall the length of a leg; falls: a trunk on two legs evens out the hills by a little less
        const double turned=fresh ? 0 : std::atan2(planet::dot(planet::cross(st.faced,body.way),body.up),planet::dot(st.faced,body.way)); st.faced=body.way; if (dt>1e-4) st.turns+=(std::clamp(turned/dt,-kWheels*haste,kWheels*haste)-st.turns)*(1-std::exp(-dt*12*haste));
        // Whether that is quick for a body of its size.
        const double wheels=std::clamp((std::fabs(st.turns)/haste-.15)/.3,0.,1.)*(1-std::clamp(going,0.,1.)); body.height=st.rise; body.slope=st.slope; body.lean=st.lean;
        const double size=body.size, top=rig.top*size; Axes ax=axes(body);
        double base=0; for (const auto& l:rig.legs) base+=(l.low-l.heel+(l.base-l.low)*going)/double(n);      // where the ground is in the pose
        // Half of the turn it makes while a foot stands, radians: by so much the foot is set down ahead of its place.
        // Who wheels round steps quicker, the more so where short legs stand far out: their feet have a longer way round and reach less of it.
        double out=0; for (const auto& l:rig.legs) out=std::max(out,double(std::hypot(l.at.x,l.at.z))/std::max(double(l.reach),1e-6)-1); out=std::clamp(out,0.,1.);
        const auto spanOf=[&](std::size_t i) { return std::clamp(.42*std::sqrt(rig.legs[i].reach*size),.16-.1*wheels,.9)*(1-(.3+.45*out)*wheels); };
        const auto ahead=[&](std::size_t i) { if (std::fabs(st.turns)<.02) return 0.; return std::clamp(st.turns*spanOf(i)*.6,-.3,.3)*(1-std::clamp(going,0.,1.)); };      // who walks has the clip for that
        ax=stilts(ax,st,size); const auto want=[&](std::size_t i) { const Leg& l=rig.legs[i]; Vec p=sole(world,l);
            // A leg that cannot bend comes down where its length meets the ground, on the side the clip has it.
            if (const Step& s=st.legs[i]; l.stiff() && s.asked>=0) { const Vec hip=point(world[std::size_t(l.a)]); p=planted(l,p,hip,hip.y-(planet::dot(ax.root+ax.up*((hip.y-base-l.heel-rolls(world,l,within(ax,s.lies)))*size),body.up)-body.radius-s.high)/size+(s.down || s.seeks ? 0 : std::max(0.,p.y-l.base)),n>2 ? kWide+(kOut-kWide)*std::clamp(going,0.,1.) : kOut); }
            const double on=ahead(i); const Vec at=ax.side*(p.x*size)+ax.fore*(p.z*size), aside=planet::cross(body.up,at)*on; return ax.root+at+aside; };
        const auto ask=[&](Step& s) { double h=0; Vec k=body.up; if (!ground(planet::normalize(s.hold),h,&k)) return false; s.high=h; s.normal=k; s.asked=now; s.hold=planet::normalize(s.hold)*(body.radius+h); return true; };
        const auto flat=[&](Vec v) { return v-body.up*planet::dot(v,body.up); };
        // A foot stands in its own print, on the rim of it or on a clod: its slope is that of the ground round the print.
        const auto bed=[&](Step& s, const Leg& l) { double r=0; for (const auto& e:l.edge) r=std::max(r,double(std::hypot(e.x-l.tip.x,e.y-l.tip.y,e.z-l.tip.z))); r*=1.7*size; if (r<=0) return;
            const auto off=[&](const Vec& way, double& h) { return ground(planet::normalize(s.hold+way*r),h,static_cast<Vec*>(nullptr)); }; double e=0, w=0, n=0, z=0;
            if (off(ax.side,e) && off(ax.side*-1,w) && off(ax.fore,n) && off(ax.fore*-1,z)) s.normal=planet::normalize(body.up-flat(ax.side)*((e-w)/(2*r))-flat(ax.fore)*((n-z)/(2*r))); };

        // ---- where each foot is
        bool anew=fresh; int flying=0; double begun=0; for (const auto& s:st.legs) if (!s.down) { ++flying; begun=std::max(begun,s.s); }
        std::vector<double>& far=scratch(n); double worst=0; std::size_t late=n;
        for (std::size_t i=0;i<n;++i) { Step& s=st.legs[i]; const Vec t=want(i); if (fresh) { s.hold=t; s.lies=s.normal=body.up; if (ask(s)) bed(s,rig.legs[i]); else s.hold=planet::normalize(t)*(body.radius+body.height); s.lies=s.normal; if (going>.15 && !rig.legs[i].down(phase)) { s.down=false; s.s=1; } }
            const double reach=rig.legs[i].reach*size; far[i]=s.down ? planet::length(flat(s.hold-t))/reach : 0; if (s.down && s.over && !rig.legs[i].stiff() && going>.5 && now-s.gave>kGiven && (reach<.3 || now-s.stood>.09*std::sqrt(reach) || rig.legs[i].hurries())) far[i]=std::max(far[i],kLate*1.6);
            // Who stands sets the feet back under the body, one leg after another; who walks waits for the clip as long as the leg can reach.
            const bool beside=!st.legs[(i+1)%n].down || !st.legs[(i+n-1)%n].down; const double bound=going>.5 ? kLate : kStray;
            if (far[i]>bound && far[i]>worst && (far[i]-std::fabs(ahead(i))*planet::length(flat(t-ax.root))/reach>kLate*(1.5+.7*wheels) || (!beside && flying<int(std::max<std::size_t>(1,wheels>.3 && begun<.3 ? n/2 : n/3))))) { worst=far[i]; late=i; } }
        // The other end of the diagonal goes along, also with a foot that left the ground just before the turn became a quick one.
        std::size_t first=late; if (late==n && flying==1 && begun<.5) for (std::size_t i=0;i<n;++i) if (!st.legs[i].down && st.legs[i].own) first=i;
        const std::size_t with=wheels>.1 && n==4 && first<n ? (first+2)%4 : n; const bool both=with<n && st.legs[with].down && far[with]>.2*kStray && st.legs[(first+1)%4].down && st.legs[(first+3)%4].down;
        for (std::size_t i=0;i<n;++i) { Step& s=st.legs[i]; const Leg& l=rig.legs[i]; const Vec t=want(i); const bool lifted=going>.15 && !l.down(phase);
            if (s.down && (lifted || i==late || (both && i==with))) { s.down=false; s.own=!lifted; s.s=0; s.off=flat(s.hold-t); }
            if (!s.down) {
                const double span=s.own ? spanOf(i) : l.air/std::max(std::sqrt(size),.3)*.8; const double was=s.s; s.s=std::min(1.0,s.s+dt/span);
                const double a=1-ease(was), b=1-ease(s.s); s.off=a>1e-6 ? s.off*(b/a) : Vec{}; const double led=ahead(i); s.twist=led+(a>1e-6 ? (s.twist-turned-led)*(b/a) : 0); const Vec from=s.hold; const double under=s.high; const bool known=s.asked>=0; s.hold=t+s.off;
                // A foot in the air over the edge of a stone does not leap up on it: what is steeper than any slope it makes up for within a few pictures.
                if (ask(s) && known) { const double rose=s.high-under, slope=kSteep*planet::length(flat(s.hold-from)); s.sink-=rose-std::clamp(rose,-slope,slope); }
                if (s.own ? s.s>=1 : !lifted) { bool meets=true; if (l.stiff()) { if (!s.seeks) s.stood=now; s.seeks=true; for (int k=0;k<4;++k) { s.hold=want(i); if (!ask(s)) break; } meets=planet::length(inside(ax,s.hold,size)-point(world[std::size_t(l.a)])+Vec{0,base+l.heel+rolls(world,l,within(ax,s.lies)),0})<l.reach*(1+.6*kGirdle) || now-s.stood>std::min(kSeeks,.35*l.air); } if (meets) { s.down=true; s.own=s.seeks=false; s.stood=now; } } else s.seeks=false;
                if (s.own || s.s>.5) bed(s,l);      // it lies along the ground under all of its sole: the wall of a print or a clod under one point of it would turn it on its edge
            // It keeps the slope it came down on: the ground now has its own print in it, and the rim of that would turn the foot over.
            } else { s.twist=std::clamp(s.twist-turned,-kTwist,kTwist); if (now-s.asked>kAgain) { const double was=s.high; const Vec lay=s.normal; if (ask(s)) { if (std::fabs(s.high-was)>.03*top) anew=true; else { s.normal=lay; s.sink+=was-s.high; if (was-s.high>.008*top) s.gave=now; } } } }
            const double quick=std::max(1.,.18/(l.air*std::sqrt(size)));      // small ones step many times a second: the foot has to lie on the slope before it leaves it
            s.sink*=std::exp(-dt*(s.down ? 16 : 13)*quick); if (std::fabs(s.sink)<1e-5*top) s.sink=0;
            const Vec k=s.down ? s.normal : planet::normalize(body.up+(s.normal-body.up)*(s.own ? 0 : std::clamp(2*s.s-1,0.,1.))); s.lies=planet::normalize(s.lies+(k-s.lies)*(1-std::exp(-dt*14*quick)));
        }

        // Finer ground was drawn under feet that stand: all of them and the trunk go there at once.
        if (anew && !fresh) for (std::size_t i=0;i<n;++i) if (Step& s=st.legs[i]; s.down && ask(s)) bed(s,rig.legs[i]);

        // ---- the trunk: a plane through the ground under all feet, with a little pull to the level
        // Legs that bend take up what the trunk is late by; on stilts it has to follow the ground at once.
        const bool stilts_=std::any_of(rig.legs.begin(),rig.legs.end(),[](const Leg& l) { return l.stiff(); });
        if (n>=3) {
            double reach=0; for (const auto& l:rig.legs) reach+=l.reach*size;       // light bodies stay upright across a slope and bend the upper legs; pillars of two metres do not bend, the trunk goes over with the ground
            double uu=0, vv=0, uv=0, u1=0, v1=0, z1=0, uz=0, vz=0; const double k=1/double(n);
            for (const auto& s:st.legs) { const Vec d=s.hold-ax.root; const double u=planet::dot(d,body.way), v=planet::dot(d,body.flank), z=planet::length(s.hold)-body.radius; u1+=u*k; v1+=v*k; z1+=z*k; uu+=u*u*k; vv+=v*v*k; uv+=u*v*k; uz+=u*z*k; vz+=v*z*k; }
            uu-=u1*u1; vv-=v1*v1; uv-=u1*v1; uz-=u1*z1; vz-=v1*z1; const double pull=.05*(uu+vv)+1e-6; uu+=pull; vv+=pull; const double det=uu*vv-uv*uv;
            const double slope=std::clamp((uz*vv-vz*uv)/det,-.6,.6), lean=std::clamp((vz*uu-uz*uv)/det,-.6,.6)*(n>4 || rig.ends() ? 1 : kUpright+(1-kUpright)*std::clamp(reach/double(n)-1,0.,.9)), height=z1-slope*u1-lean*v1, e=anew ? 1 : 1-std::exp(-dt*7*(stilts_ ? std::max(1.,haste) : 1));
            st.slope+=(slope-st.slope)*e; st.lean+=(lean-st.lean)*e; st.rise+=(height-st.rise)*e;
        } else { double z=0; for (const auto& s:st.legs) z+=planet::length(s.hold)-body.radius; if (n) st.rise+=(z/double(n)-st.rise)*(anew ? 1 : 1-std::exp(-dt*9*falls));
            // Two feet farther apart than half their legs are long cannot make up for a slope by bending: the trunk goes over with it.
            if (n==2) { const Vec d=st.legs[1].hold-st.legs[0].hold; const double u=planet::dot(d,body.way), v=planet::dot(d,body.flank), l2=u*u+v*v, much=std::clamp(std::sqrt(l2)/limb-.5,0.,1.); if (much>0) { const double k=much*(planet::length(st.legs[1].hold)-planet::length(st.legs[0].hold))/l2, e=anew ? 1 : 1-std::exp(-dt*9*falls); st.slope+=(std::clamp(k*u,-.6,.6)-st.slope)*e; st.lean+=(std::clamp(k*v,-.6,.6)-st.lean)*e; } } }
        body.slope=st.slope; body.lean=st.lean; body.height=st.rise; ax=axes(body);

        // ---- the goals, and how far the trunk has to come down for the longest of them
        std::vector<Goal>& goals=aims(n); ax.root=ax.root-ax.up*(base*size);
        // The weight goes over on legs that bend. A thick end without an ankle tips on its rim as the leg leans: the wider it is, the less it lets the body over.
        if (double over=stilts_ ? 0 : 1-std::clamp(going,0.,1.); over>0 && (body.sway.x || body.sway.y || body.sway.z)) { double wide=0; for (const auto& l:rig.legs) if (l.ends()) for (const auto& e:l.edge) wide=std::max(wide,double(std::hypot(e.x-l.tip.x,e.z-l.tip.z))/std::max(double(l.reach),1e-6)); over*=std::clamp((.44-wide)/.24,0.,1.); ax.root=ax.root+(ax.side*body.sway.x+ax.up*body.sway.y+ax.fore*body.sway.z)*over; }
        const auto aim=[&](std::size_t i) { const Step& s=st.legs[i]; const Leg& l=rig.legs[i]; Goal& g=goals[i]; if (l.ends()) { const Vec p=inside(ax,s.hold+body.up*((s.down || s.seeks ? 0 : (s.own ? std::sin(planet::kPi*s.s)*.13*l.reach : 0)+std::max(0.,lowest(world[std::size_t(l.foot)],l)-l.base))*size+s.sink),size); g.to=p+Vec{0,l.heel,0}; return; }
            const mat4 &foot=world[std::size_t(l.foot)], &c=world[std::size_t(l.c)];
            const double up=s.down ? 0 : (s.own ? std::sin(planet::kPi*s.s)*.13*l.reach : 0)+std::max(0.,lowest(foot,l)-l.base); const Vec on=inside(ax,s.hold+body.up*(up*size+s.sink),size);
            // The foot keeps the turn the clip gave it, laid along the ground, and turns about the place it stands on.
            const Vec k=s.lies; const float3 lies=aiverse::render::normalize(float3{float(planet::dot(k,ax.side)),float(planet::dot(k,ax.up)),float(planet::dot(k,ax.fore))}), q=aiverse::render::cross({0,1,0},lies); const quat laid=aiverse::render::qnormalize(quat{q.x,q.y,q.z,1+lies.y});
            g.shank=aiverse::render::rotationOf(c); g.foot=laid*quat::axisAngle({0,1,0},float(s.twist))*aiverse::render::rotationOf(foot); const float3 arm=g.foot.rotate(l.tip); float deep=0; for (const auto& e:l.edge) deep=std::min(deep,aiverse::render::dot(g.foot.rotate(e)-arm,lies));      // the lowest edge touches the ground, not the place it turns about
            const Vec ankle=on-Vec{arm.x,arm.y,arm.z}-Vec{lies.x,lies.y,lies.z}*double(deep); g.to=ankle-(point(foot)-point(c)); };
        double sag=0; { const Axes plane=ax; vault(rig,st,dt,fresh,world,ax,plane,size,aim,goals); }
        for (std::size_t i=0;i<n;++i) { aim(i); const Leg& l=rig.legs[i]; const Vec c=goals[i].to, hip=point(world[std::size_t(l.a)]); const double r=l.reach*rig.straight, x=c.x-hip.x, z=c.z-hip.z;
            if (st.legs[i].down && !l.stiff()) sag=std::max(sag,hip.y-c.y-std::sqrt(std::max(0.0,r*r-x*x-z*z))); }
        sag=std::min(sag,kSag*rig.top)*size; st.sag+=fresh ? sag-st.sag : std::clamp((sag-st.sag)*(1-std::exp(-dt*(sag>st.sag ? 11*(n<3 ? std::sqrt(std::max(1.,haste)) : 1) : 4))),-.4*dt*rig.top*size,kDips*(n<3 ? std::sqrt(std::max(1.,haste)) : 1)*dt*limb);      // up again no faster than a heavy body is lifted
        ax.root=ax.root-ax.up*st.sag;

        // ---- the legs
        for (std::size_t i=0;i<n;++i) { aim(i); const Leg& l=rig.legs[i]; if (l.ends()) { st.legs[i].over=planet::length(goals[i].to-point(world[std::size_t(l.a)]))>l.reach*(l.stiff() ? 1.03 : 1.004); const Vec k=st.legs[i].lies; const float3 lies=aiverse::render::normalize(float3{float(planet::dot(k,ax.side)),float(planet::dot(k,ax.up)),float(planet::dot(k,ax.fore))}), q=aiverse::render::cross({0,1,0},lies); const quat laid=aiverse::render::qnormalize(quat{q.x,q.y,q.z,1+lies.y});
                auto& toes=turns(l.toes.size()); for (std::size_t t=0;t<toes.size();++t) toes[t]=laid*aiverse::render::rotationOf(world[std::size_t(l.toes[t].node)]); stand(m,pose,world,l,goals[i].to,within(ax,st.legs[i].lies));
                // A thick end rolls over the ground: its lowest edge keeps its place and the leg goes along, by as much as its girth asks for.
                if (Step& s=st.legs[i]; !l.edge.empty()) { const auto place=[&](int e) { const float3 p=world[std::size_t(l.foot)].transformPoint(l.edge[std::size_t(e)]); return ax.root+ax.side*(p.x*size)+ax.up*(p.y*size)+ax.fore*(p.z*size); }; const auto lowest=[&] { int e=0; double least=1e30; for (int q=0;q<int(l.edge.size());++q) if (const double y=planet::dot(place(q)-ax.root,s.lies); y<least) { least=y; e=q; } return e; };
                    if (!s.down) s.edge=-1; else { if (s.edge>=0) for (int round=0;round<3;++round) { const Vec off=flat(s.mark-place(s.edge)); if (planet::length(off)<1e-4*l.reach*size) break; if (planet::length(off)<.1*l.reach*size) { s.hold=planet::normalize(s.hold+off)*(body.radius+s.high); goals[i].to=goals[i].to+within(ax,off)*(1/size); stand(m,pose,world,l,goals[i].to,within(ax,s.lies)); } } s.edge=lowest(); s.mark=place(s.edge); } }
                // The toes lie on the ground each for itself, as the clip spreads them.
                Step& s=st.legs[i]; const bool look=s.down && (s.asked==now || s.lie.size()!=toes.size()); if (look) s.lie.assign(toes.size(),{}); for (std::size_t t=0;t<toes.size();++t) { const int node=l.toes[t].node; turn(m,pose,world,l.foot,node,toes[t],l.below); if (!s.down) continue;
                    // Twice, for the end comes down on other ground than it hung over.
                    for (int round=0;round<2;++round) { const Vec from=point(world[std::size_t(node)]); const float3 p=world[std::size_t(node)].transformPoint(l.toes[t].end); const Vec end{p.x,p.y,p.z}, there=ax.root+ax.side*(end.x*size)+ax.up*(end.y*size)+ax.fore*(end.z*size); if (look || planet::length(there-s.lie[t].at)>.02*l.reach*size) { double h=0; s.lie[t]={ground(planet::normalize(there),h,nullptr) ? h : planet::length(there)-body.radius,there}; }
                        const Vec up=within(ax,body.up), arm=end-from; const double over=(planet::length(there)-body.radius-s.lie[t].high)/size, whole=planet::length(arm), rise=std::clamp(planet::dot(arm,up)-over,-.98*whole,.98*whole); const Vec out=arm-up*planet::dot(arm,up); if (planet::length(out)<1e-6*whole) break; swing(m,pose,world,node,arm,planet::normalize(out)*std::sqrt(whole*whole-rise*rise)+up*rise,l.below); } }
                continue; }      // the toes stay on the ground as the clip has them
            const Goal& g=goals[i]; const Vec hip=point(world[std::size_t(l.a)]), knee=point(world[std::size_t(l.b)]), end=point(world[std::size_t(l.c)]), pole=knee+(knee-(hip+end)*.5)*4;
            aiverse::render::solveTwoBoneIK(m,pose,world,l.a,l.b,l.c,narrow(g.to),narrow(pole));
            st.legs[i].over=planet::length(g.to-hip)>l.reach*1.004;
            turn(m,pose,world,l.b,l.c,l.foot==l.c ? g.foot : g.shank,l.below); if (l.foot!=l.c) turn(m,pose,world,m.nodes[std::size_t(l.foot)].parent,l.foot,g.foot,l.below);
        }
        return ax;
    }
    /// Turns a bone the shortest way so that what lies in one direction from it comes to lie in another.
    static void swing(const aiverse::render::Model& m, Pose& pose, std::vector<mat4>& world, int node, Vec from, Vec goal, const std::vector<int>& below) {
        const float3 a=aiverse::render::normalize(narrow(from)), b=aiverse::render::normalize(narrow(goal)), q=aiverse::render::cross(a,b); const float d=aiverse::render::dot(a,b); if (d<-.9999f) return; turn(m,pose,world,m.nodes[std::size_t(node)].parent,node,aiverse::render::qnormalize(quat{q.x,q.y,q.z,1+d})*aiverse::render::rotationOf(world[std::size_t(node)]),below);
    }
    /// Brings the end of a leg without a foot of its own to a place in the model's axes: the hip turns, and the knee where there is one, the way it bends already.
    static void stand(const aiverse::render::Model& m, Pose& pose, std::vector<mat4>& world, const Leg& l, Vec to, Vec up) {
        // What its length still lacks or has too much is taken up in the girdle: the blade slides over the ribs, the hip sinks into the flesh.
        const Vec hip=point(world[std::size_t(l.a)]); const float3 hangs=pose[std::size_t(l.a)].t; const quat girdle=aiverse::render::rotationOf(world[std::size_t(m.nodes[std::size_t(l.a)].parent)]);
        double was=1e9; for (int round=0;round<6;++round) { Vec goal=to; const double by=rolls(world,l,up); if (std::fabs(by-was)<1e-3*l.reach) break; was=by; goal.y+=by;      // a thick end meets the ground with another edge as it turns
            if (l.stiff()) { const Vec way=goal-hip; const double far=planet::length(way), more=std::clamp(far-l.reach,-kGirdle*l.reach,kGirdle*l.reach); if (far>1e-9) pose[std::size_t(l.a)].t=hangs+quat{-girdle.x,-girdle.y,-girdle.z,girdle.w}.rotate(narrow(way*(more/far))); turn(m,pose,world,m.nodes[std::size_t(l.a)].parent,l.a,aiverse::render::rotationOf(world[std::size_t(l.a)]),l.below); }      // the lowest edge touches the ground, not the place it turns about
            if (!l.stiff()) { const Vec knee=point(world[std::size_t(l.b)]); const double x=planet::length(knee-hip), y=planet::length(sole(world,l)-knee); const Vec way=goal-hip; const double d=std::clamp(planet::length(way),std::fabs(x-y)*1.001+1e-9,(x+y)*.9999); const Vec u=planet::normalize(way); Vec side=(knee-hip)-u*planet::dot(knee-hip,u); if (planet::length(side)<1e-6*x) side=Vec{0,0,1}-u*u.z; side=planet::normalize(side); const double along=(x*x-y*y+d*d)/(2*d); swing(m,pose,world,l.a,knee-hip,u*along+side*std::sqrt(std::max(0.,x*x-along*along)),l.below); }
            const Vec from=point(world[std::size_t(l.b)]); swing(m,pose,world,l.b,sole(world,l)-from,goal-from,l.below); }
    }
    struct Goal { Vec to; quat shank, foot; };
    // GIVEN(stilt-out): a straight leg that finds the ground low is set out by .06 of its length at most in the walk, the trunk comes down for the rest; one of several legs that stand still by .3. Near upright a hand's breadth of ground would send the foot a third of the leg aside, and it leapt there within a picture; by the joint of the hip.
    static constexpr double kOut=.06, kWide=.3;
    /// Where a leg of one bone meets the ground that lies at this height: farther out or in, on the side it has it.
    static Vec planted(const Leg& l, Vec p, Vec hip, double ground, double most) { const double x=p.x-hip.x, z=p.z-hip.z, far=std::hypot(x,z), fall=hip.y-ground, out=std::sqrt(std::max(0.,l.reach*l.reach-fall*fall)); if (far>1e-9) { const double k=std::clamp(out,far*.5,far+most*l.reach)/far; p.x=hip.x+x*k; p.z=hip.z+z*k; } return p; }
    /// How far the place a round end turns about is over its lowest edge; below 0: that place is the middle of a hollow sole and the edge does not reach down to it.
    static double rolls(const std::vector<mat4>& world, const Leg& l, Vec up) { const mat4& foot=world[std::size_t(l.foot)]; const Vec tip=sole(world,l); double deep=l.edge.empty() ? 0 : -1e9; for (const auto& e:l.edge) { const float3 p=foot.transformPoint(e); deep=std::max(deep,planet::dot(tip-Vec{p.x,p.y,p.z},up)); } return deep/std::max(up.y,.5); }
    static Vec within(const Axes& a, Vec v) { return {planet::dot(v,a.side),planet::dot(v,a.up),planet::dot(v,a.fore)}; }
    /// The axes of a trunk that stands off the plane of the ground on its stilts.
    static Axes stilts(const Axes& a, const State& st, double size) { if (!st.over[0] && !st.over[1] && !st.over[2]) return a; const Vec up=planet::normalize(a.up+a.fore*st.over[1]+a.side*st.over[2]), fore=planet::normalize(a.fore-up*planet::dot(a.fore,up)); return {planet::cross(up,fore),up,fore,a.root-a.up*(st.over[0]*size)}; }
    /// Legs that cannot bend carry the trunk over them: its height, its slope and its lean are those at which the lengths of all that stand come out best, with a little pull to the plane of the ground.
    template<class Aim> static void vault(const Rig& rig, State& st, double dt, bool fresh, const std::vector<mat4>& world, Axes& ax, const Axes& flat, double size, const Aim& aim, const std::vector<Goal>& goals) {
        const std::size_t n=rig.legs.size(); if (std::none_of(rig.legs.begin(),rig.legs.end(),[](const Leg& l) { return l.stiff(); })) return; double x2=0, z2=0; for (const auto& l:rig.legs) { const Vec hip=point(world[std::size_t(l.a)]); const double least=.1*l.reach*l.reach; x2+=std::max({double(l.at.x)*l.at.x,hip.x*hip.x,least}); z2+=std::max({double(l.at.z)*l.at.z,hip.z*hip.z,least}); }      // legs in one line, or close under the body, do not tell how it leans: it stays level
        double k[3]{st.over[0],st.over[1],st.over[2]};
        for (int round=0;round<3;++round) { State t; std::copy(k,k+3,t.over); ax=stilts(flat,t,size); double a[3][4]{{kLevel*double(n),0,0,-kLevel*double(n)*k[0]},{0,kLevel*z2+1e-12,0,-kLevel*z2*k[1]},{0,0,kLevel*x2+1e-12,-kLevel*x2*k[2]}};
            for (std::size_t i=0;i<n;++i) { const Leg& l=rig.legs[i]; if (!(st.legs[i].down || st.legs[i].seeks) || !l.stiff()) continue; aim(i); const Vec c=goals[i].to, hip=point(world[std::size_t(l.a)]); const double x=c.x-hip.x, z=c.z-hip.z, over=hip.y-c.y-rolls(world,l,within(ax,st.legs[i].lies))-std::sqrt(std::max(0.,l.reach*l.reach-x*x-z*z)), row[3]{1,c.z,c.x}; for (int p=0;p<3;++p) { for (int q=0;q<3;++q) a[p][q]+=row[p]*row[q]; a[p][3]+=row[p]*over; } }
            for (int p=0;p<3;++p) for (int q=0;q<3;++q) if (q!=p) { const double f=a[q][p]/a[p][p]; for (int r=p;r<4;++r) a[q][r]-=f*a[p][r]; }
            for (int p=0;p<3;++p) k[p]+=a[p][3]/a[p][p]; k[0]=std::clamp(k[0],-kSag*rig.top,kSag*rig.top); k[1]=std::clamp(k[1],-.4,.4); k[2]=std::clamp(k[2],-.4,.4); }
        double limb=0; for (const auto& l:rig.legs) limb+=l.reach*size/double(n); const double e=fresh ? 1 : 1-std::exp(-dt*kVault*std::max(1.,std::sqrt(1/std::max(limb,1e-3)))); const double most=fresh ? 1e9 : kDrops*std::max(1.,std::sqrt(1.5/std::max(limb,1e-3)))*dt*limb/size; st.over[0]+=std::clamp((k[0]-st.over[0])*e,-most,most); for (int p=1;p<3;++p) st.over[p]+=(k[p]-st.over[p])*e; ax=stilts(flat,st,size);      // short legs step oftener, as pendulums of their length swing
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
        aiverse::render::worldMatrices(m,act(o.phase),w); Vec p=sole(w,l); if (l.stiff()) { double base=0; for (const auto& k:rig.legs) base+=(k.base-k.heel)/double(rig.legs.size()); p=planted(l,p,point(w[std::size_t(l.a)]),base+l.heel+rolls(w,l,{0,1,0}),kOut); } o.left=p.x; o.fore=p.z;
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
    static Vec sole(const std::vector<mat4>& w, const Leg& l) { const float3 p=w[std::size_t(l.foot)].transformPoint(l.tip); return {p.x,p.y,p.z}; }
    static std::vector<Goal>& aims(std::size_t n) { static thread_local std::vector<Goal> v; v.resize(n); return v; }
    static constexpr double kLeap=.2, kFar=4;      // of a leg: between two pictures more than a tenth of a second apart, between any two
    static constexpr double kGiven=.9;      // seconds a leg may be too short after the ground gave way under it: the foot goes down, it does not step anew
    // GIVEN(dips): lengths of a leg a second by which a trunk goes down at most for a foot that is out of reach; a fifth of a free fall for a leg of 8 cm; by the push of the legs that stand.
    static constexpr double kDips=3.3;
    static constexpr double kWheels=4, kTwist=.6;      // radians a second no body with legs of a metre and a half turns faster than; radians an ankle gives
    static constexpr double kSteep=.7;            // no slope that anybody walks on
    static constexpr double kStray=.10, kLate=.42, kAgain=.12, kSag=.22, kUpright=.5;   // shares of a leg; seconds; of the height; of the slope to the side that the trunk of a light four-legged body takes
    // GIVEN(girdle): share of its length by which a leg of one bone moves in its girdle. In walking cats and dogs the sliding blade gives a good part of the step; here it is a guess, to be taken from the body when it has girdles of its own.
    static constexpr double kSeeks=.1, kGirdle=.08, kLevel=.1, kVault=6, kDrops=.8;      // kLevel: pull of the plane against one leg; kVault: per second; kDrops: legs a second the trunk of a body with legs of a metre and a half goes up or down at most
    static std::vector<quat>& turns(std::size_t n) { static thread_local std::vector<quat> v; v.resize(n); return v; }
    static double ease(double s) { return s*s*(3-2*s); }
    static float3 narrow(Vec v) { return {float(v.x),float(v.y),float(v.z)}; }
    static std::vector<double>& scratch(std::size_t n) { static thread_local std::vector<double> v; v.assign(n,0); return v; }
    static void gather(const aiverse::render::Model& m, int node, std::vector<int>& out) { out.push_back(node); for (int c:m.nodes[std::size_t(node)].children) gather(m,c,out); }     // parents first
};

} // namespace genesis::world

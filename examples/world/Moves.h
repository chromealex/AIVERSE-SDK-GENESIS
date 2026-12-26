#pragma once
// More to do for a body whose file knows only how to walk: its run, and how it lies down. Both are made from the bones and the walk when the
// model is loaded, so every animal with legs has them, whoever made it.
//  - The run: a model that brings a clip "Run" keeps it (src/Creature.h reckons it from weight and gravity). Else every leg takes the turns of its own walk in another time, less of the cycle on the ground and a longer reach, and the soles go
//    along the ground at one speed. Light bodies on four legs gallop, short-legged ones trot, pillars keep their walk and only hurry, two legs
//    run by turns, many legs keep their order.
//  - Lying: the legs of a four-legged body are folded under it, a beast with paws stretches the fore ones out.
// No renderer: Herd.h plays them, moves_check.cpp measures. The body's own axes: x side, y up, z fore, metres.
#include "Tread.h"
#include <string>

namespace genesis::world {

struct Moves {
    using Pose=aiverse::render::Pose; using mat4=aiverse::render::mat4; using quat=aiverse::render::quat; using float3=aiverse::render::float3; using Vec=planet::Vec;
    enum class Gait { None, Gallop, Trot, Hurry, Two, Many };

    int clip=-1;                    // of the run in the model, -1: this body cannot
    Gait gait=Gait::None;
    double speed=0, stride=1;       // metres a second at which the feet keep still, metres in one cycle
    Tread::Rig rig;                 // as the walk's, with the times and soles of the run
    Pose down; double drop=0;       // the pose of lying, how far the whole body has come down in it; empty: it does not lie
    bool lies() const { return !down.empty(); }

    static constexpr int kKeys=32;

    /// own: turns of the bones at rest in the model's axes. skin: as for Tread::measure.
    template<class Skin> static Moves make(aiverse::render::Model& m, const Pose& rest, const std::vector<quat>& own, const Tread::Rig& walks, int walk, double pace, const Skin& skin) {
        Moves o; if (walk<0 || !walks.any() || walks.legs.size()<2 || walks.ends() || pace<=0) return o;      // legs of one or two bones have nothing to gather and to fold: such a body only hurries its walk
        o.runs(m,rest,own,walks,walk,pace,skin); if (o.gait!=Gait::Hurry || std::any_of(m.nodes.begin(),m.nodes.end(),[](const auto& q) { return q.name=="shell"; })) o.fold(m,rest,own,walks,skin); return o;      // who stands on pillars sleeps on its feet, but for one with a shell to lie on
    }

private:
    static quat back(const quat& q) { return {-q.x,-q.y,-q.z,q.w}; }
    static quat pitch(double a) { return quat::axisAngle({1,0,0},float(a)); }
    /// Turns a bone about an axis of the model at rest; what hangs on it goes along, so turns add up down a limb.
    static void turn(const std::vector<quat>& own, Pose& p, int n, quat q) { const quat g=own[std::size_t(n)]; auto& r=p[std::size_t(n)].r; r=aiverse::render::qnormalize(r*back(g)*q*g); }
    static bool starts(const std::string& s, const char* p) { return s.rfind(p,0)==0; }

    template<class Skin> void runs(aiverse::render::Model& m, const Pose& rest, const std::vector<quat>& own, const Tread::Rig& walks, int walk, double pace, const Skin& skin) {
        const auto& from=m.clips[std::size_t(walk)]; const double time=from.duration; const std::size_t n=walks.legs.size(); if (time<=0) return;
        std::vector<mat4> still; aiverse::render::worldMatrices(m,rest,still);
        double reach=0, front=-1e9, rear=1e9, tallest=0; for (const auto& l:walks.legs) { reach+=l.reach/double(n); front=std::max(front,double(l.at.z)); rear=std::min(rear,double(l.at.z)); tallest=std::max(tallest,double(still[std::size_t(l.a)].at(1,3))); }
        const double between=front-rear, thick=girth(m,walks,still,skin)/reach;
        gait=n==2 ? Gait::Two : n!=4 ? Gait::Many : thick>.13 && reach>1 ? Gait::Hurry : tallest/std::max(between,1e-3)<.72 ? Gait::Trot : Gait::Gallop;
        if (brought(m,rest,walks,skin)) return;
        const double duty=gait==Gait::Gallop ? .31 : gait==Gait::Trot ? .42 : gait==Gait::Two ? .40 : gait==Gait::Hurry ? .52 : .50, wide=gait==Gait::Hurry ? 1.08 : gait==Gait::Many ? 1.12 : 1.28;
        // The walk of each leg: when it comes down, for how long, how long its way on the ground is.
        struct Of { double lands=0, stays=.6, sweep=0, middle=0, begins=0, high=1; std::vector<char> mine; }; std::vector<Of> legs(n);
        for (std::size_t i=0;i<n;++i) { const auto& l=walks.legs[i]; auto& o=legs[i]; int on=0, best=0, at=0; for (int k=0;k<32;++k) { on+=l.stands[std::size_t(k)]; int run=0; while (run<32 && l.stands[std::size_t((k+run)&31)]) ++run; if (run>best) { best=run; at=k; } }
            if (best<4 || best>=32) return; o.lands=at/32.; o.stays=best/32.; o.high=still[std::size_t(l.a)].at(1,3); o.sweep=std::min(pace*o.stays*time*wide,std::max(l.reach*1.15,o.high*.78)); double z=0; int many=0;
            for (int k=0;k<best;++k) { Pose p=rest; std::vector<mat4> w; aiverse::render::sampleClip(from,float((std::fmod(at+k+.5,32))/32*time),p); aiverse::render::worldMatrices(m,p,w); z+=w[std::size_t(l.foot)].transformPoint(l.tip).z; ++many; } o.middle=z/many;
            // What moves with this leg alone: all below its top, and the blade it hangs on.
            o.mine.assign(m.nodes.size(),0); int top=l.a; for (int p=m.nodes[std::size_t(top)].parent;p>=0;p=m.nodes[std::size_t(p)].parent) { int feet=0; for (const auto& q:walks.legs) for (int a=q.foot;a>=0;a=m.nodes[std::size_t(a)].parent) if (a==p) { ++feet; break; } if (feet>1 || starts(m.nodes[std::size_t(p)].name,"pelvis")) break; top=p; }
            std::vector<int> all{top}; while (!all.empty()) { const int a=all.back(); all.pop_back(); o.mine[std::size_t(a)]=1; for (int c:m.nodes[std::size_t(a)].children) all.push_back(c); } }
        double sweep=0; for (const auto& o:legs) sweep+=o.sweep/double(n); for (auto& o:legs) o.sweep=sweep;      // one speed for all feet
        const double cycle=std::max(std::min(.2,time*.6),time*(gait==Gait::Hurry ? .62 : gait==Gait::Many ? .55 : gait==Gait::Trot ? .5 : .47));
        stride=sweep/duty; speed=stride/cycle;
        for (std::size_t i=0;i<n;++i) { const auto& l=walks.legs[i]; const bool fore=l.at.z>(front+rear)/2, right=l.at.x<0; auto& o=legs[i];
            o.begins=gait==Gait::Gallop ? (fore ? .50 : .0)+(right ? .13 : 0) : gait==Gait::Trot ? (fore==right ? .5 : 0) : gait==Gait::Two ? (right ? .5 : 0) : o.lands; }

        // One key after another: the trunk, then each leg in its own time, then its sole on its way.
        const int root=trunk(m,walks); std::vector<int> neck, spine, moved; for (int i=0;i<int(m.nodes.size());++i) { const auto& s=m.nodes[std::size_t(i)].name; if (starts(s,"neck")) neck.push_back(i); else if (starts(s,"spine") || starts(s,"chest")) spine.push_back(i); }
        aiverse::render::AnimClip out; out.name="Run"; out.duration=float(cycle); std::vector<Pose> keys;
        const double base=[&] { double b=0; for (const auto& l:walks.legs) b+=l.base/double(n); return b; }();
        for (int k=0;k<kKeys;++k) {
            const double ph=double(k)/kKeys, round=2*planet::kPi*ph; Pose p=rest; std::vector<Pose> legs_; for (std::size_t i=0;i<n;++i) { const auto& o=legs[i]; const double u=frac(ph-o.begins), w=u<duty ? o.stays*u/duty : o.stays+(1-o.stays)*(u-duty)/(1-duty); Pose q=rest; aiverse::render::sampleClip(from,float(frac(o.lands+w)*time),q); for (std::size_t j=0;j<p.size();++j) if (o.mine[j]) p[j]=q[j]; }
            if (gait==Gait::Hurry || gait==Gait::Many) { Pose q=rest; aiverse::render::sampleClip(from,float(ph*time),q); for (std::size_t j=0;j<p.size();++j) if (std::none_of(legs.begin(),legs.end(),[&](const Of& o) { return o.mine[j]; })) p[j]=q[j]; }
            double rise=0;
            if (gait==Gait::Gallop) {      // the hind legs throw it up and forward, the fore ones catch it: it rocks once in a cycle, the back bends and stretches
                const double rock=.075*std::sin(round-.35), bend=.10*std::cos(round-.6); turn(own,p,root,pitch(rock)); for (int s:spine) turn(own,p,s,pitch(bend/double(spine.size())));
                rise=reach*(-.05+.035*std::sin(round*1-2.4)); for (std::size_t i=0;i<neck.size();++i) turn(own,p,neck[i],pitch((.24-rock*1.3-bend+.07*std::sin(round-1.2))/double(neck.size())));
            } else if (gait==Gait::Trot || gait==Gait::Two) { rise=reach*(-.05+.03*std::sin(2*round+(gait==Gait::Two ? -2.5 : -2.6))); if (gait==Gait::Trot) for (int i:neck) turn(own,p,i,pitch(.12/double(neck.size()))); }
            else rise=reach*(gait==Gait::Hurry ? -.015 : -.02);
            p[std::size_t(root)].t=p[std::size_t(root)].t+lifted(m,still,root,rise);
            std::vector<mat4> w; aiverse::render::worldMatrices(m,p,w);
            for (std::size_t i=0;i<n;++i) { const auto& l=walks.legs[i]; const auto& o=legs[i]; const double u=frac(ph-o.begins); const mat4 foot=w[std::size_t(l.foot)], shank=w[std::size_t(l.c)]; const float3 tip=foot.transformPoint(l.tip); double z, y=base+l.at.y-l.low;
                if (u<duty) z=o.middle+sweep*(.5-u/duty); else { const double s=(u-duty)/(1-duty), v=-sweep/duty*(1-duty), s2=s*s, s3=s2*s; z=o.middle+(2*s3-3*s2+1)*-sweep*.5+(s3-2*s2+s)*v+(-2*s3+3*s2)*sweep*.5+(s3-s2)*v; const double up=std::sin(planet::kPi*std::pow(s,.85)); y+=l.reach*(gait==Gait::Hurry ? .09 : gait==Gait::Many ? .10 : std::min(.20,.26*o.high/l.reach))*up*up; }
                z=std::clamp(z,o.middle-sweep*.72,o.middle+sweep*.72);
                const quat keep=aiverse::render::rotationOf(foot), hold=aiverse::render::rotationOf(shank); const float3 c{shank.at(0,3),shank.at(1,3),shank.at(2,3)}, hip{w[std::size_t(l.a)].at(0,3),w[std::size_t(l.a)].at(1,3),w[std::size_t(l.a)].at(2,3)}, knee{w[std::size_t(l.b)].at(0,3),w[std::size_t(l.b)].at(1,3),w[std::size_t(l.b)].at(2,3)};
                const float3 to=c+(float3{l.at.x*float(gait==Gait::Two ? .75 : .92),float(y),float(z)}-tip), pole=knee+(knee-(hip+c)*.5f)*4.f;
                aiverse::render::solveTwoBoneIK(m,p,w,l.a,l.b,l.c,to,pole); Tread::turn(m,p,w,l.b,l.c,hold,l.below); if (l.foot!=l.c) Tread::turn(m,p,w,m.nodes[std::size_t(l.foot)].parent,l.foot,keep,l.below); }
            keys.push_back(p);
        }
        for (std::size_t j=0;j<rest.size();++j) { bool turns=false, goes=false; for (const auto& p:keys) { const auto &a=p[j].r, &b=keys[0][j].r, &c=rest[j].r; turns|=std::fabs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)<1-1e-7f || std::fabs(a.x*c.x+a.y*c.y+a.z*c.z+a.w*c.w)<1-1e-7f; goes|=aiverse::render::length(p[j].t-rest[j].t)>1e-6f; }
            for (int what=0;what<2;++what) { if (!(what ? goes : turns)) continue; aiverse::render::AnimChannel c; c.node=int(j); c.path=what ? aiverse::render::AnimChannel::Translation : aiverse::render::AnimChannel::Rotation; c.comps=what ? 3 : 4; quat last=keys[0][j].r;
                for (int k=0;k<=kKeys;++k) { const auto& p=keys[std::size_t(k%kKeys)][j]; c.times.push_back(float(cycle*k/kKeys)); if (what) { for (float v:{p.t.x,p.t.y,p.t.z}) c.values.push_back(v); } else { quat q=p.r; if (q.x*last.x+q.y*last.y+q.z*last.z+q.w*last.w<0) q={-q.x,-q.y,-q.z,-q.w}; last=q; for (float v:{q.x,q.y,q.z,q.w}) c.values.push_back(v); } }
                out.channels.push_back(std::move(c)); } }
        rig=walks; clip=int(m.clips.size()); m.clips.push_back(std::move(out));
        for (std::size_t i=0;i<n;++i) { auto& l=rig.legs[i]; const auto& o=legs[i]; for (int k=0;k<32;++k) l.stands[std::size_t(k)]=frac((k+.5)/32-o.begins)<duty; l.air=cycle*(1-duty);
            double low=0; int many=0; for (int k=0;k<kKeys;++k) if (l.stands[std::size_t(k)]) { std::vector<mat4> w; aiverse::render::worldMatrices(m,keys[std::size_t(k)],w); double y=1e9; for (const auto& e:l.edge) y=std::min(y,double(w[std::size_t(l.foot)].transformPoint(e).y)); if (y<1e8) { low+=y; ++many; } } if (many) l.base=low/many; }      // no need to measure: it was made so
    }

    /// The run that came with the model. Its speed is that at which feet which are down go backwards.
    template<class Skin> bool brought(const aiverse::render::Model& m, const Pose& rest, const Tread::Rig& walks, const Skin& skin) {
        int at=-1; for (int i=0;i<int(m.clips.size());++i) if (m.clips[std::size_t(i)].name=="Run") at=i; if (at<0) return false; const auto& c=m.clips[std::size_t(at)]; if (c.duration<=0) return false;
        constexpr int N=96; const double dt=c.duration/N; std::vector<std::vector<mat4>> steps(N); for (int k=0;k<N;++k) { Pose p=rest; aiverse::render::sampleClip(c,float((k+.5)*dt),p); aiverse::render::worldMatrices(m,p,steps[std::size_t(k)]); }
        const auto goes=[&](const Tread::Leg& l) { std::vector<Vec> p; for (const auto& w:steps) { const float3 q=w[std::size_t(l.foot)].transformPoint(l.tip); p.push_back({q.x,q.y,q.z}); } return p; };
        std::vector<double> back; for (const auto& l:walks.legs) { const auto p=goes(l); double low=1e9; for (const Vec& q:p) low=std::min(low,q.y); for (std::size_t k=0;k<N;++k) { const Vec& q=p[(k+1)%N]; if (p[k].y<low+.012*walks.top && q.y<low+.012*walks.top && q.z<p[k].z) back.push_back((p[k].z-q.z)/dt); } }
        if (back.size()<8) return false; std::nth_element(back.begin(),back.begin()+std::ptrdiff_t(back.size()/2),back.end()); speed=back[back.size()/2]; stride=speed*c.duration; rig=walks; Tread::measure(m,rest,&c,speed,walks.top,skin,rig); if (rig.legs.size()!=walks.legs.size()) { rig={}; speed=0; stride=1; return false; } clip=at;
        for (auto& l:rig.legs) { const auto p=goes(l); double low=1e9; for (const Vec& q:p) low=std::min(low,q.y); int n=0, many=0; double sum=0; for (std::size_t i=0;i<32;++i) { const std::size_t k=i*3+1; const Vec& q=p[k]; const double by=(p[k-1].z-p[k+1].z)/(2*dt); l.stands[i]=q.y<low+.02*walks.top && by>.6*speed; n+=!l.stands[i]; if (!l.stands[i] || l.edge.empty()) continue; double y=1e9; for (const auto& e:l.edge) y=std::min(y,double(steps[k][std::size_t(l.foot)].transformPoint(e).y)); sum+=y; ++many; } if (many) l.base=sum/many; l.air=std::max(.004,double(c.duration)*n/32); }      // a run is quick: the foot is let go when it leaves, not a moment after
        return true;
    }

    template<class Skin> void fold(const aiverse::render::Model& m, const Pose& rest, const std::vector<quat>& own, const Tread::Rig& walks, const Skin& skin) {
        if (walks.legs.size()!=4) return; std::vector<mat4> still; aiverse::render::worldMatrices(m,rest,still); const auto at=[&](int i) { return Tread::point(still[std::size_t(i)]); };
        double front=-1e9, rear=1e9; for (const auto& l:walks.legs) { front=std::max(front,double(l.at.z)); rear=std::min(rear,double(l.at.z)); }
        // Four legs in a ring have neither a fore pair nor a hind pair to fold: two of them stand half way. Bent as those of a horse they would pull the skin of the trunk along.
        for (const auto& l:walks.legs) if (std::fabs(double(l.at.z)-(front+rear)/2)<.2*(front-rear)) return;
        Pose p=rest;
        for (const auto& l:walks.legs) { const bool fore=l.at.z>(front+rear)/2; std::vector<int> chain; for (int a=l.foot;a>=0;a=m.nodes[std::size_t(a)].parent) { chain.push_back(a); if (a==l.a) break; } std::reverse(chain.begin(),chain.end()); if (chain.size()<3) return;
            const double upper=planet::length(at(chain[2])-at(chain[1])), low=chain.size()>3 ? planet::length(at(chain[3])-at(chain[2])) : 0; const bool paws=low<upper*.55;
            // y and z of every part, from the top down.
            static constexpr double kFore[4][2]{{-.62,-.78},{-.10,1},{-.10,-1},{0,-1}}, kPaws[4][2]{{-.80,-.60},{-.06,1},{-.04,1},{0,1}}, kHind[4][2]{{-.42,.90},{-.30,-.95},{-.05,1},{0,1}};
            const auto& to=fore ? (paws ? kPaws : kFore) : kHind; double sum=0;
            for (std::size_t i=0;i+1<chain.size() && i<4;++i) { const Vec d=at(chain[i+1])-at(chain[i]); double a=std::atan2(to[i][0],to[i][1])-std::atan2(d.y,d.z); a=-a; a=std::remainder(a-sum,2*planet::kPi);
                // A joint opens and shuts, it does not go round.
                turn(own,p,chain[i],pitch(a)); sum+=a; }
            turn(own,p,chain.back(),pitch((fore && !paws ? planet::kPi*.86 : 0)-sum)); }
        std::vector<mat4> w; aiverse::render::worldMatrices(m,p,w); const auto& s=m.skins[0]; std::vector<mat4> bones; for (std::size_t i=0;i<s.joints.size();++i) bones.push_back(aiverse::render::modelSkinJointMatrix(s,i,w));
        // It comes down until the trunk rests on the ground; what is folded under it may press in a little.
        std::vector<float> trunk, limbs; std::vector<char> limb(m.nodes.size(),0); for (const auto& l:walks.legs) { std::vector<int> all{l.a}; while (!all.empty()) { const int a=all.back(); all.pop_back(); limb[std::size_t(a)]=1; for (int c:m.nodes[std::size_t(a)].children) all.push_back(c); } }
        skin([&](float3 v, int joint, double share) { if (share<.5) return; const float y=bones[std::size_t(joint)].transformPoint(v).y; const int n=s.joints[std::size_t(joint)]; if (!starts(m.nodes[std::size_t(n)].name,"tail") && !starts(m.nodes[std::size_t(n)].name,"nose")) (limb[std::size_t(n)] ? limbs : trunk).push_back(y); });
        if (trunk.size()<20 || limbs.size()<20) return; const auto part=[](std::vector<float>& v, double q) { const auto i=v.begin()+std::ptrdiff_t(q*double(v.size()-1)); std::nth_element(v.begin(),i,v.end()); return double(*i); };
        const double belly=part(trunk,.02), legs=part(limbs,.03); drop=std::min(belly,legs+.17*walks.top); if (drop<walks.top*.08) { drop=0; return; }
        // The tail that hung down is laid out behind, its end on the ground; a trunk (of an animal with one) before it. Else it would lie on the tip of its trunk.
        for (const char* what:{"tail","nose"}) { const bool nose=what[0]=='n'; int tail=-1; for (int i=0;i<int(m.nodes.size()) && tail<0;++i) if (starts(m.nodes[std::size_t(i)].name,what)) tail=i;
        if (tail>=0) { const Vec base=at(tail); Vec end=base; double far=0; skin([&](float3 v, int joint, double share) { if (share<.5 || !starts(m.nodes[std::size_t(s.joints[std::size_t(joint)])].name,what)) return; const Vec q{v.x,v.y,v.z}; if (const double l=planet::length(q-base);l>far) { far=l; end=q; } });
            const double high=double(w[std::size_t(tail)].at(1,3))-drop, sink=std::clamp((high-.02*walks.top)/std::max(far,1e-6),0.,.98), now=std::asin(std::clamp((base.y-end.y)/std::max(far,1e-6),-1.,1.)); if (far>0 && (nose || end.z<base.z) && now>std::asin(sink)) turn(own,p,tail,pitch((now-std::asin(sink))*(nose ? -1 : 1))); } }
        const int root=Moves::trunk(m,walks); p[std::size_t(root)].t=p[std::size_t(root)].t+lifted(m,still,root,-drop); down=std::move(p);
    }

    static double frac(double v) { return v-std::floor(v); }
    /// The bone that carries everything with legs.
    static int trunk(const aiverse::render::Model& m, const Tread::Rig& r) {
        for (int a=m.nodes[std::size_t(r.legs[0].a)].parent, best=-1;;a=m.nodes[std::size_t(a)].parent) { if (a<0) return best<0 ? r.legs[0].a : best; bool all=true; for (const auto& l:r.legs) { bool on=false; for (int q=l.foot;q>=0;q=m.nodes[std::size_t(q)].parent) on|=q==a; all&=on; } if (all) return a; best=a; }
    }
    /// A way up of the model in the axes of the bone's parent.
    static float3 lifted(const aiverse::render::Model& m, const std::vector<mat4>& still, int node, double up) { const int p=m.nodes[std::size_t(node)].parent; const float3 v{0,float(up),0}; if (p<0) return v; return back(aiverse::render::rotationOf(still[std::size_t(p)])).rotate(v); }
    /// Mean thickness of the lower legs.
    template<class Skin> static double girth(const aiverse::render::Model& m, const Tread::Rig& r, const std::vector<mat4>& still, const Skin& skin) {
        std::vector<double> sum(r.legs.size(),0); std::vector<int> n(r.legs.size(),0);
        skin([&](float3 v, int joint, double share) { if (share<.6) return; const int node=m.skins[0].joints[std::size_t(joint)]; for (std::size_t i=0;i<r.legs.size();++i) if (node==r.legs[i].b || node==r.legs[i].c) { const Vec a=Tread::point(still[std::size_t(node)]), b=Tread::point(still[std::size_t(node==r.legs[i].b ? r.legs[i].c : r.legs[i].foot)]); if (planet::length(b-a)<1e-4) continue; const Vec d=planet::normalize(b-a), q=Vec{v.x,v.y,v.z}-a; sum[i]+=planet::length(q-d*planet::dot(q,d)); ++n[i]; } });
        double t=0; int k=0; for (std::size_t i=0;i<sum.size();++i) if (n[i]) { t+=2*sum[i]/n[i]; ++k; } return k ? t/k : 0;
    }
};

} // namespace genesis::world

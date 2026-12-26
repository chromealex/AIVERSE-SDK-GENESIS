#pragma once
// GENESIS, a moving body for whoever draws it: the turn of every joint through one beat of a step, a wing, a tail or a crawl. Reads what Locomotion.h found.
//
//   auto f=locomotion::exact(body); auto m=locomotion::step(body,f,world,locomotion::stroll(f,world));      // a walk; or step(body,f,world,speed), fly, swim, crawl, climb
//   locomotion::place(body,m,seconds,joints);                                        // where every rod is at that moment
//
// Feet that carry stay where they were put; joints follow by inverse kinematics within the limits they grew with, all of them a little rather than one a lot.
// A turn is of the body at rest: first `bend` round Rod::axis, then `swing` round Rod::up, then `twist` along the rod, and all that hangs on it goes along.
#include "Locomotion.h"

namespace aiverse::genesis::locomotion {

struct Turn { double bend=0, swing=0, twist=0; };
/// One beat, over and over. key[k][i]: rod i at the moment k/kKeys of the beat. root, pitch: the whole body from its place at rest, about its centre of mass (pitch: rad, nose up).
inline constexpr int kKeys=48;
struct Motion { double seconds=1, speed=0; std::vector<std::vector<Turn>> key; std::vector<V> root; std::vector<double> pitch; double miss=0; bool can=false; Gait gait; };      // miss: farthest a carrying foot is from where it should be, m; gait: of a step, as drawn: feet come down and leave on a key
struct Placed { V a, b; std::array<V,3> turn{V{1,0,0},V{0,1,0},V{0,0,1}}; };      // turn: columns of the rotation from rest

namespace detail {
using Mat=std::array<V,3>;
inline V by(const Mat& m, V v) { return m[0]*v.x+m[1]*v.y+m[2]*v.z; }
inline Mat about(V n, double q) { const double c=std::cos(q), s=std::sin(q); const auto one=[&](V e) { return e*c+soma::cross(n,e)*s+n*(soma::dot(n,e)*(1-c)); }; return {one({1,0,0}),one({0,1,0}),one({0,0,1})}; }
inline Mat times(const Mat& a, const Mat& b) { return {by(a,b[0]),by(a,b[1]),by(a,b[2])}; }
inline Mat turned(const soma::Rod& r, const Turn& t) { Mat m=about(soma::unit(r.axis),t.bend); if (t.swing!=0) m=times(m,about(r.up,t.swing)); if (t.twist!=0) m=times(m,about(soma::unit(r.b-r.a),t.twist)); return m; }
inline void hang(const Body& b, const std::vector<Turn>& t, std::vector<Placed>& out, int from=1) { for (int i=from;i<int(b.rods.size());++i) { const auto& r=b.rods[std::size_t(i)]; const auto& p=out[std::size_t(r.parent)]; auto& o=out[std::size_t(i)]; o.a=p.a+by(p.turn,r.a-b.rods[std::size_t(r.parent)].a); o.turn=times(p.turn,turned(r,t[std::size_t(i)])); o.b=o.a+by(o.turn,r.b-r.a); } }
inline void whole(const Body& b, V root, double pitch, const std::vector<Turn>& t, std::vector<Placed>& out) { out.resize(b.rods.size()); V c; for (const auto& r:b.rods) c=c+r.centre*(r.mass/b.mass); auto& o=out[0]; o.turn=about({1,0,0},-pitch); o.a=c+root+by(o.turn,b.rods[0].a-c); o.b=o.a+by(o.turn,b.rods[0].b-b.rods[0].a); hang(b,t,out); }
struct Limb { std::vector<int> rods, toes; V foot; double h=0; };      // root to tip; toes: all that lie on the ground
/// A toe on the ground lies as it lay at rest however the shin leans, as far as its joint lets it; past that the heel comes up.
inline void level(const soma::Rod& r, const Placed& on, Turn& t) { const V n=by(on.turn,soma::unit(r.axis)), rest=soma::unit(r.b-r.a), now=by(on.turn,rest), u=now-n*soma::dot(now,n), v=rest-n*soma::dot(rest,n); if (soma::len(u)<1e-3 || soma::len(v)<1e-3) return; t={std::clamp(std::atan2(soma::dot(n,soma::cross(u,v)),soma::dot(u,v)),r.low,r.high),0,0}; }
inline std::vector<Limb> limbs(const Body& b, const Frame& f) { std::vector<Limb> l; for (int k=0;k<f.legs+f.spare;++k) { Limb m; const int root=f.leg[std::size_t(k)].root; double w=0; int tip=root; for (const auto& t:b.ground) if (trunkOf(b,t.rod)==root) { const double a=std::max(t.area,1e-12); m.foot=m.foot+t.at*a; w+=a; tip=std::max(tip,t.rod); if (b.rods[std::size_t(t.rod)].order>1 && std::find(m.toes.begin(),m.toes.end(),t.rod)==m.toes.end()) m.toes.push_back(t.rod); } m.foot=m.foot*(1/w); for (int r=tip;;r=b.rods[std::size_t(r)].parent) { m.rods.insert(m.rods.begin(),r); if (r==root) break; } m.h=f.leg[std::size_t(k)].h; l.push_back(m); } return l; }
/// Turns the joints of one limb until its foot is at `to`. Least squares with damping, so a leg that cannot reach stretches towards it and does not flap.
inline double reach(const Body& b, const Limb& l, V to, std::vector<Turn>& t, std::vector<Placed>& at) {
    bool flat=false; const auto chain=[&] { for (int i:l.rods) { const auto& r=b.rods[std::size_t(i)]; const auto& p=at[std::size_t(r.parent)]; if (r.order>1) { auto& u=t[std::size_t(i)]; level(r,p,u); flat=u.bend>r.low+1e-6 && u.bend<r.high-1e-6; } auto& o=at[std::size_t(i)]; o.a=p.a+by(p.turn,r.a-b.rods[std::size_t(r.parent)].a); o.turn=times(p.turn,turned(r,t[std::size_t(i)])); o.b=o.a+by(o.turn,r.b-r.a); } const int e=l.rods.back(); return at[std::size_t(e)].a+by(at[std::size_t(e)].turn,l.foot-b.rods[std::size_t(e)].a); };
    // a foot that falls short does so in height, where its flesh gives, and not along the ground, where it would slide
    const auto far=[](V e) { e.y*=.25; return e; }; V foot=chain(); double miss=soma::len(far(to-foot)), soft=1e-4; std::vector<Turn> kept(l.rods.size());
    for (int go=0;go<40 && miss>1e-4*l.h;++go) { std::vector<V> J; std::vector<double> ease; std::vector<double*> q; std::vector<std::pair<double,double>> lim;
        for (int i:l.rods) { const auto& r=b.rods[std::size_t(i)]; if (r.order>1) continue; const auto& p=at[std::size_t(r.parent)]; auto& u=t[std::size_t(i)]; const V arm=(flat ? at[std::size_t(l.rods.back())].a : foot)-at[std::size_t(i)].a; const Mat first=times(p.turn,about(soma::unit(r.axis),u.bend)); const auto add=[&](V n,double& x,double lo,double hi) { if (hi-lo<1e-6) return; const V j=soma::cross(n,arm); const V e=to-foot; const double d=soma::dot(j,e); if ((x>=hi-1e-9 && d>0) || (x<=lo+1e-9 && d<0)) return; J.push_back(j); ease.push_back(1); q.push_back(&x); lim.push_back({lo,hi}); };
            add(by(p.turn,soma::unit(r.axis)),u.bend,r.low,r.high); add(by(first,r.up),u.swing,-r.swing,r.swing); add(by(times(first,about(r.up,u.swing)),soma::unit(r.b-r.a)),u.twist,-r.twist,r.twist); }
        if (J.empty()) break; V e=to-foot; const double most=.35*l.h; if (soma::len(e)>most) e=e*(most/soma::len(e)); e=far(e); double A[3][3]={}; for (std::size_t i=0;i<J.size();++i) { const V& j=J[i]; const double v[3]={j.x,.25*j.y,j.z};
            for (int x=0;x<3;++x) for (int y=0;y<3;++y) A[x][y]+=ease[i]*v[x]*v[y]; } const double damp=soft*(A[0][0]+A[1][1]+A[2][2])+1e-18; for (int x=0;x<3;++x) A[x][x]+=damp;
        const V c0{A[0][0],A[1][0],A[2][0]}, c1{A[0][1],A[1][1],A[2][1]}, c2{A[0][2],A[1][2],A[2][2]}; const double det=soma::dot(c0,soma::cross(c1,c2)); if (!(std::fabs(det)>0)) break; const V y{soma::dot(e,soma::cross(c1,c2))/det,soma::dot(c0,soma::cross(e,c2))/det,soma::dot(c0,soma::cross(c1,e))/det};
        for (std::size_t i=0;i<kept.size();++i) kept[i]=t[std::size_t(l.rods[i])]; for (std::size_t i=0;i<J.size();++i) *q[i]=std::clamp(*q[i]+std::clamp(ease[i]*soma::dot(far(J[i]),y),-.5,.5),lim[i].first,lim[i].second); foot=chain(); const double now=soma::len(far(to-foot)); if (now<miss) { if (now>miss*.999 && soft>1) break; miss=now; soft=std::max(soft*.2,1e-4); continue; } for (std::size_t i=0;i<kept.size();++i) t[std::size_t(l.rods[i])]=kept[i]; foot=chain(); soft*=10; if (soft>1e3) break; }      // a turn that does not help is taken back and tried smaller
    for (int i:l.toes) level(b.rods[std::size_t(i)],at[std::size_t(b.rods[std::size_t(i)].parent)],t[std::size_t(i)]);
    return soma::len(to-foot); }
/// The joints of the back that lengthen the step.
struct Spine { std::vector<int> rods; double room=0; int rear=0; Spine(const Body& b, const Frame& f) { for (int k=0;k<f.legs;++k) rear=std::max(rear,f.leg[std::size_t(k)].pair); for (int i=1;i<int(b.rods.size());++i) { const auto& r=b.rods[std::size_t(i)]; if (r.order==0 && std::fabs(r.axis.x)>.5) { rods.push_back(i); room+=.5*(r.high-r.low); } } }
    void bend(const Body& b, double lean, std::vector<Turn>& now) const { for (int r:rods) { const auto& rod=b.rods[std::size_t(r)]; now[std::size_t(r)].bend=std::clamp(-2*lean*std::copysign(.5*(rod.high-rod.low)/room,rod.axis.x),rod.low,rod.high); } } };
inline Motion still(const Body& b, double seconds, double speed) { Motion m; m.seconds=seconds; m.speed=speed; m.key.assign(kKeys,std::vector<Turn>(b.rods.size())); m.root.assign(kKeys,{}); m.pitch.assign(kKeys,0); m.can=true; return m; }
}

/// frame(), with the reach of the feet tried on the joints themselves: for the exact reckoning and the scene. A foot goes to and fro over flat ground, three hundredths of the leg up or down are left to the flesh of it.
inline Frame exact(const Body& b) { Frame f=frame(b); f.legs+=f.spare; f.spare=0; const auto limbs=detail::limbs(b,f); std::vector<Turn> now(b.rods.size()); std::vector<Placed> at; detail::whole(b,{},0,now,at);
    for (int k=0;k<f.legs;++k) { Leg& g=f.leg[std::size_t(k)]; g.z-=g.set; g.set=0; const auto& l=limbs[std::size_t(k)]; const auto far=[&](double in,double way) { for (int side:{1,-1}) { auto t=now; const auto ok=[&](double z) { auto u=t; if (detail::reach(b,l,l.foot+V{-std::copysign(in,g.x),0,side*z},u,at)>.025*g.h) return false; t=u; return true; }; double to=0; while (to<way && ok(to+way/8)) to+=way/8; if (to<way) { double step=way/16; for (int i=0;i<4;++i,step*=.5) if (ok(to+step)) to+=step; way=to; } } return way; };
        const double straight=far(0,.7*g.h+.3*std::fabs(g.x)), narrow=g.lean>0 ? far(g.lean,straight) : 0; if (narrow<.8*straight) g.lean=0; g.reach=g.lean>0 ? narrow : straight; }
    stand(f);
    // The back helps as far as the legs still find the ground with it, gathered and stretched out
    const detail::Spine back(b,f); const auto carrying=detail::limbs(b,f); const auto fits=[&](double lean) { double reach=1e30, low=1e30; for (int k=0;k<f.legs;++k) { reach=std::min(reach,f.leg[std::size_t(k)].reach); low=std::min(low,f.leg[std::size_t(k)].h); } for (int side:{1,-1}) { auto t=now; back.bend(b,side*lean,t); detail::whole(b,{},0,t,at); for (int k=0;k<f.legs;++k) { const Leg& g=f.leg[std::size_t(k)]; const double to=side*(g.pair==back.rear ? 1 : -1)*(reach+lean*low); if (detail::reach(b,carrying[std::size_t(k)],carrying[std::size_t(k)].foot+V{0,0,g.set+to},t,at)>.03*g.h) return false; } } return true; };
    while (f.spine>.02 && !fits(f.spine)) f.spine*=.7; if (f.spine<=.02) f.spine=0; return f; }

/// A body that stood up: the same one with the pose it carries itself in for a rest. turn: of every rod, from the rest it grew in.
struct Poise { Body body; std::vector<detail::Mat> turn; double pitch=0, up=0; bool even=false; };
/// The pose with the trunk turned by `pitch` and legs drawn under the hips and stretched by a share `up`. Joints keep what they have left of their range.
inline bool rises(const Body& b, const Frame& f, double pitch, double up, Poise& out) {
    std::vector<Turn> now(b.rods.size()); std::vector<Placed> at; detail::whole(b,{},pitch,now,at); const auto limbs=detail::limbs(b,f); V c; for (const auto& r:b.rods) c=c+r.centre*(r.mass/b.mass); const int n=f.legs+f.spare; std::vector<V> to(static_cast<std::size_t>(n)); double mid=0, rise=1e30, low=1e30;
    for (int k=0;k<n;++k) low=std::min(low,limbs[std::size_t(k)].foot.y);
    // GIVEN(under): legs drawn in keep .15 of the way they stood out, as in Paces.h; by the room between them.
    for (int k=0;k<n;++k) { const auto& l=limbs[std::size_t(k)]; const V was=b.rods[std::size_t(f.leg[std::size_t(k)].root)].a, hip=at[std::size_t(f.leg[std::size_t(k)].root)].a; const double keep=1-.85*up; to[std::size_t(k)]={hip.x+(l.foot.x-was.x)*keep,l.foot.y,hip.z+(l.foot.z-was.z)*keep}; mid+=to[std::size_t(k)].z/n; }
    const auto foot=[&](int k) { double l=0; for (int i:limbs[std::size_t(k)].toes) l=std::max(l,soma::len(b.rods[std::size_t(i)].b-b.rods[std::size_t(i)].a)); return std::max(.5*l,f.leg[std::size_t(k)].sole); };
    for (int k=0;k<n && up>0;++k) for (int j=0;j<k;++j) { const Leg &g=f.leg[std::size_t(k)], &q=f.leg[std::size_t(j)]; if (std::fabs(to[std::size_t(k)].x-to[std::size_t(j)].x)<1.2*(g.thick+q.thick) && std::fabs(to[std::size_t(k)].z-to[std::size_t(j)].z)<foot(k)+foot(j)) return false; }      // two feet do not stand on one spot
    const double by=std::clamp(c.z-mid,-.35*f.height,.35*f.height); for (int k=0;k<n;++k) { V& p=to[std::size_t(k)]; if (up>0 || pitch!=0) p.z+=by; const V hip=at[std::size_t(f.leg[std::size_t(k)].root)].a; const auto& l=limbs[std::size_t(k)]; double len=0; V heel; for (int i:l.rods) { const auto& q=b.rods[std::size_t(i)]; if (q.order<2) { len+=.97*soma::len(q.b-q.a); heel=q.b-l.foot; } } const double aside=std::hypot(p.x+heel.x-hip.x,p.z+heel.z-hip.z), tall=len>aside ? std::sqrt(len*len-aside*aside) : 0; rise=std::min(rise,tall-(hip.y-p.y-heel.y)); }      // toes lie, so the leg ends at the heel
    rise=rise<0 ? rise : rise*up; if (n<1) return false; detail::whole(b,{0,rise,0},pitch,now,at); for (int k=0;k<n;++k) if (detail::reach(b,limbs[std::size_t(k)],to[std::size_t(k)],now,at)>.04*f.leg[std::size_t(k)].h) return false;
    detail::hang(b,now,at); out.body=b; out.turn.clear(); out.pitch=pitch; out.up=up; V m; for (std::size_t i=0;i<b.rods.size();++i) { auto& r=out.body.rods[i]; const auto& q=b.rods[i]; const auto& p=at[i]; const auto& u=now[i]; r.a=p.a; r.b=p.b; r.side=detail::by(p.turn,q.side); r.up=detail::by(p.turn,q.up); r.axis=detail::by(p.turn,q.axis); r.centre=p.a+detail::by(p.turn,q.centre-q.a); r.low-=u.bend; r.high-=u.bend; r.swing=std::max(0.,q.swing-std::fabs(u.swing)); r.twist=std::max(0.,q.twist-std::fabs(u.twist)); out.turn.push_back(p.turn); m=m+r.centre*(r.mass/b.mass); }
    for (auto& t:out.body.ground) { const auto r=std::size_t(t.rod); t.at=at[r].a+detail::by(at[r].turn,t.at-b.rods[r].a); } out.body.centre=m; return true; }
inline Poise asGrown(const Body& b) { Poise p; p.body=b; p.turn.assign(b.rods.size(),detail::Mat{V{1,0,0},V{0,1,0},V{0,0,1}}); return p; }
/// How it carries itself. Legs may be bent as they grew or drawn in and stretched, by thirds; at each of these the trunk leans as the balance and the legs ask, no more; and of all of them it keeps the one in which a metre of its walk costs least. Who cannot walk in any stands as its legs hold most. A body grows in one pose and nobody asks it there what standing costs.
// GIVEN(walks-down): a foot is down for .65 of a walk while the lean is chosen, as in man; the walk itself finds its own.
inline Poise poised(const Body& b, const World& w) {
    double slow=0, all=0; for (const auto& t:b.ground) if (const int root=detail::trunkOf(b,t.rod);b.rods[std::size_t(root)].order>0) for (const auto& m:b.muscles) if (detail::trunkOf(b,m.joint)==root) { slow+=m.slow*m.kg; all+=m.kg; } const double needs=ease(.65,all>0 ? slow/all : .5);
    Poise best=asGrown(b); const Frame f=frame(b); double least=1e300, most=-1; if (f.legs+f.spare<2) return best;
    for (double up:{0.,1./3,2./3,1.}) { Poise here; Frame at; double has=0; for (double pitch:{0.,.12,-.12,.24,-.24,.4,-.4,.6,-.6}) { Poise p; if (up==0 && pitch==0) p=asGrown(b); else if (!rises(b,f,pitch,up,p)) continue; const Frame e=exact(p.body); if (e.legs<2 || !e.even) continue; p.even=true; const double now=std::min(1.,holds(e,w)/needs)*(1-.4*std::fabs(pitch)); if (now>has*1.05) { has=now; here=p; at=e; } }
        if (has<=0) continue; const Gait g=stroll(at,w); const double cost=g.can ? g.cost+std::max(at.restW,0.)/(at.mass*g.speed) : 1e299; if (cost<least*.98 || (cost>=1e299 && least>=1e299 && has>most)) { least=std::min(least,cost); most=has; best=here; } }
    return best; }

/// The step of a gait as turns of the joints. held: water or a wall carries the body, so it does not rise and fall.
inline Motion step(const Body& b, const Frame& f, const World& w, Gait g, bool held=false) {
    Motion m=detail::still(b,1,g.speed); if (f.legs<1 || g.speed<=0) { m.can=false; return m; } m.can=g.can || held; const double grid=.5*kKeys; g.duty=std::clamp(std::round(g.duty*grid),1.,grid-1)/grid; for (auto& p:g.phase) { p=std::round(p*grid)/grid; p-=std::floor(p); } Trace tr; price<kKeys*2>(f,w,g,&tr); m.gait=g;      // feet come down and leave on every other key, so whoever keeps half of the keys sees no sliding either
    if (held) for (auto* a:{&tr.up,&tr.along,&tr.pitch}) std::fill(a->begin(),a->end(),0.); m.seconds=1/g.beat; const auto limbs=detail::limbs(b,f); std::vector<Placed> at; const detail::Spine back(b,f);
    std::vector<Turn> now(b.rods.size()); V c; for (const auto& r:b.rods) c=c+r.centre*(r.mass/b.mass);
    double low=0, h=1e30; for (const auto& l:limbs) h=std::min(h,l.h);      // a body that would lift its feet off the ground goes lower on bent legs, if they do bend
    // and if that is not enough, legs too stiff or short to follow the body hold it still
    Motion best; double deep=0, calm=1; for (int round=0;round<10;++round) { if (round>1) { if (m.miss<best.miss || round==2) { best=m; deep=low; } if (best.miss<2e-3*h || round==9) break; if (round<6) low=std::min(m.miss>best.miss ? .5*(low+deep) : low+1.3*m.miss,.2*h); else if (best.miss<.02*h) break; else { low=deep; calm=round==6 ? .5 : round==7 ? .2 : 0; } } m.miss=0; for (int k=0;k<kKeys;++k) { const double when=double(k)/kKeys; const auto i=std::size_t((2*k+2*kKeys-1)%(2*kKeys)), j=std::size_t(2*k); m.root[std::size_t(k)]={0,.5*calm*(tr.up[i]+tr.up[j])-low,.5*calm*(tr.along[i]+tr.along[j])}; m.pitch[std::size_t(k)]=.5*calm*(tr.pitch[i]+tr.pitch[j]);
        if (const double lean=reached(f,g).back; lean>0) { double fore=0, n=0; for (int q=0;q<f.legs;++q) if (f.leg[std::size_t(q)].pair==back.rear) { fore+=foot(f,g,q,when).along; ++n; } back.bend(b,lean*std::clamp(2*fore/n/reached(f,g).way,-1.,1.),now); }
        detail::whole(b,m.root[std::size_t(k)],m.pitch[std::size_t(k)],now,at);
        for (int q=0;q<f.legs;++q) { const auto& l=limbs[std::size_t(q)]; const Foot p=foot(f,g,q,when); const double x=l.foot.x-c.x, in=std::copysign(f.leg[std::size_t(q)].lean*g.lean,x); const V to{-in,p.up,p.along+f.leg[std::size_t(q)].set}; double miss=detail::reach(b,l,l.foot+to,now,at); if (p.down && miss>.03*l.h) { auto anew=now; for (int i:l.rods) anew[std::size_t(i)]={}; double z=0; for (int i=1;i<=4;++i) z=detail::reach(b,l,l.foot+to*(i/4.),anew,at); if (z<.5*miss) { now=anew; miss=z; } }      // caught at the end of a joint on the way: once more from rest
            if (p.down) m.miss=std::max(m.miss,miss); }
        for (int q=f.legs;q<f.legs+f.spare;++q) { const auto& l=limbs[std::size_t(q)]; detail::reach(b,l,l.foot+V{0,.35*l.h-low,0},now,at); }
        m.key[std::size_t(k)]=now; } }
    if (best.miss<m.miss) m=best; if (!held && m.miss>.1*h) m.can=false; return m; }
inline Motion step(const Body& b, const Frame& f, const World& w, double speed) { return step(b,f,w,search(f,w,speed)); }

/// A leap on the spot, over and over: it lets itself down on its legs, pushes till they are where they stand at rest, flies as its weight says, gives way under the landing as deep as it had crouched, and stands up.
// GIVEN(leap-share): for pleasure it leaps with seven tenths of the speed its legs can give it, crouches by a quarter of its hip height, draws its feet up by a tenth of it and stands for a third of a second's fall between two leaps; by its mood and the fatigue of its legs.
inline Motion leap(const Body& b, const Frame& f, const World& w, const Leap& can) {
    const double v=.7*can.off; Motion m=detail::still(b,1,0); m.can=can.can && f.legs>1 && v>0; if (!m.can) return m; const auto limbs=detail::limbs(b,f); double h=1e30; for (const auto& l:limbs) h=std::min(h,l.h);
    // As deep as the joints let every foot stay where it stands.
    std::vector<Turn> now(b.rods.size()); std::vector<Placed> at; const auto stays=[&](double low, bool keep) { auto t=now; detail::whole(b,{0,-low,0},0,t,at); double miss=0; for (const auto& l:limbs) miss=std::max(miss,detail::reach(b,l,l.foot,t,at)); if (keep) now=t; return miss<.03*h; }; double deep=.25*h; while (deep>.04*h && !stays(deep,false)) deep*=.8; if (deep<=.04*h) { m.can=false; return m; }
    const double sinks=2.2*std::sqrt(2*deep/w.g), push=2*deep/v, flies=2*v/w.g, rests=.33*std::sqrt(2*h/w.g)+.1; const double ends[]{sinks,sinks+push,sinks+push+flies,sinks+2*push+flies,2*sinks+2*push+flies}; m.seconds=ends[4]+rests;
    for (int k=0;k<kKeys;++k) { const double t=m.seconds*k/kKeys; double y=0, tuck=0; const auto ease=[](double x) { return x*x*(3-2*x); };
        if (t<ends[0]) y=-deep*ease(t/sinks); else if (t<ends[1]) { const double x=(t-ends[0])/push; y=-deep*(1-x*x); } else if (t<ends[2]) { const double x=t-ends[1]; y=v*x-.5*w.g*x*x; tuck=.1*h*std::sin(kPi*x/flies); } else if (t<ends[3]) { const double x=1-(t-ends[2])/push; y=-deep*(1-x*x); } else if (t<ends[4]) y=-deep*(1-ease((t-ends[3])/sinks));
        const bool up=t>=ends[1] && t<ends[2]; m.root[std::size_t(k)]={0,y,0}; detail::whole(b,m.root[std::size_t(k)],0,now,at); for (const auto& l:limbs) { const double miss=detail::reach(b,l,l.foot+V{0,up ? y+tuck : 0,0},now,at); if (!up) m.miss=std::max(m.miss,miss); } m.key[std::size_t(k)]=now; }
    return m; }

/// Wings, or fins that beat like them: down and up through what the joint and the speed ask for, turned to the air on the way; the outer joints fold as the wing goes up.
// GIVEN(wing-turn): the wing turns by a third of a radian and its outer joints fold by half of what they can; by the flow round the wing.
inline Motion flap(const Body& b, const Frame& f, double speed, bool water) {
    const Paddle& p=water ? f.fin : f.wing; const double sweep=std::min(p.sweep,1.2), beat=std::max(speed*(water ? .3 : .25)/std::max(p.span*std::sin(sweep),1e-9),.05); Motion m=detail::still(b,1/beat,speed); if (p.area<=0 || sweep<=0) { m.can=false; return m; }
    for (const auto& s:b.membranes) { if (s.rods.empty()) continue; const int root=detail::trunkOf(b,s.rods[0]); const auto& r=b.rods[std::size_t(root)]; if (r.order<1) continue; V tip=r.b; for (int i:s.rods) if (soma::len(b.rods[std::size_t(i)].b-r.a)>soma::len(tip-r.a)) tip=b.rods[std::size_t(i)].b; const double lift=soma::cross(soma::unit(r.axis),tip-r.a).y, turn=soma::cross(r.up,tip-r.a).y; const bool main=std::fabs(lift)*(r.high-r.low)*.5>=std::fabs(turn)*r.swing; const double nose=soma::cross(soma::unit(r.b-r.a),V{0,0,1}).y;
        for (int k=0;k<kKeys;++k) { const double at=2*kPi*k/kKeys, up=std::cos(at), rising=std::sin(at)<0 ? -std::sin(at) : 0; auto& t=m.key[std::size_t(k)]; Turn& u=t[std::size_t(root)]; if (main) { const double mid=.5*(r.high+r.low); u.bend=std::clamp(mid+std::copysign(sweep,lift)*up,r.low,r.high); } else u.swing=std::clamp(std::copysign(sweep,turn)*up,-r.swing,r.swing); u.twist=std::clamp(-std::copysign(.33,nose)*std::sin(at),-r.twist,r.twist);
            for (int i=root+1;i<int(b.rods.size());++i) if (detail::trunkOf(b,i)==root) { const auto& o=b.rods[std::size_t(i)]; t[std::size_t(i)].bend=.5*rising*(std::fabs(o.high)>std::fabs(o.low) ? o.high : o.low); } } }
    return m; }

// GIVEN(snake-wave): a crawling body goes across its way by up to 41 degrees, and its joints bend by half of what they can: the stiffer the trunk, the longer the wave; by the push sideways that a ground gives.
inline constexpr double kSteep=.88;
/// A wave down the body: from side to side, or up and down if the trunk bends better so. growing: small at the head and wide at the tail (swimming), or even (crawling).
inline Motion wave(const Body& b, const Frame& f, double speed, bool growing) {
    double side=0, up=0, length=0; std::vector<int> t; for (int i=0;i<int(b.rods.size());++i) if (b.rods[std::size_t(i)].order==0) { const auto& r=b.rods[std::size_t(i)]; length+=soma::len(r.b-r.a); if (i) { t.push_back(i); side+=r.swing; up+=.5*(r.high-r.low); } } const bool flat=side>=up; const double room=flat ? side : up, waveLength=growing ? length : length*std::clamp(2*kPi*kSteep/(.5*std::max(f.bend,1e-9)),.3,.7), amp=growing ? std::min(.1*f.length,f.bend*f.length/6) : kSteep*waveLength/(2*kPi), beat=growing ? .3*speed/std::max(2*amp,1e-9) : speed/std::max(waveLength,1e-9);
    Motion m=detail::still(b,1/std::max(beat,1e-6),speed); if (t.empty() || room<=0 || beat<=0) { m.can=false; return m; }
    const bool back=b.rods[0].b.z<b.rods[0].a.z;      // the trunk may be built from the head or from the tail
    for (int k=0;k<kKeys;++k) { double s=soma::len(b.rods[0].b-b.rods[0].a); for (int i:t) { const auto& r=b.rods[std::size_t(i)]; const double l=soma::len(r.b-r.a), x=back ? s/length : 1-s/length, wide=growing ? .2+.8*x*x : 1, k1=2*kPi/waveLength, bend=amp*wide*k1*k1*l*std::sin(2*kPi*(double(k)/kKeys-x*length/waveLength)); s+=l; Turn& u=m.key[std::size_t(k)][std::size_t(i)]; if (flat) u.swing=std::clamp(bend,-r.swing,r.swing); else u.bend=std::clamp(bend,r.low,r.high); } }
    return m; }

inline Motion fly(const Body& b, const Frame& f, double speed) { return flap(b,f,speed,false); }
inline Motion crawl(const Body& b, const Frame& f, double speed) { return wave(b,f,speed,false); }
/// By fins or by the bend of the body, whichever sweeps more water, as Locomotion.h reckons it; one that has neither treads water with its legs.
inline Motion swim(const Body& b, const Frame& f, const World& w, double speed) { const double amp=std::min(.1*f.length,f.bend*f.length/6), tail=2*amp*std::max(f.thickness,f.fin.area>0 ? std::sqrt(f.fin.area) : 0.), fins=f.fin.area>0 ? f.fin.span*f.fin.span*std::sin(std::min(f.fin.sweep,1.5))*.5 : 0; double legs=0; for (int k=0;k<f.legs;++k) legs+=f.leg[std::size_t(k)].reach*std::sqrt(std::max(f.leg[std::size_t(k)].pad,1e-12)); if (legs>std::max(tail,fins)) { Gait g; g.speed=speed; g.duty=.5; g.step=.9; follow(f,order(f),g,.5,.5); return step(b,f,w,g,true); } return tail>=fins ? wave(b,f,speed,true) : flap(b,f,speed,true); }
// GIVEN(climb-order): feet across from each other hold in turns, a little longer than they move; by a search on a wall.
inline Motion climb(const Body& b, const Frame& f, const World& w, double speed) { Gait g; g.speed=speed; g.duty=.6; g.step=.8; follow(f,order(f),g,.5,.5); return step(b,f,w,g,true); }      // whether it can at all: quick()

/// Where the rods are `seconds` into the motion, between its keys.
inline void place(const Body& b, const Motion& m, double seconds, std::vector<Placed>& out) {
    double at=seconds/m.seconds*kKeys; at-=std::floor(at/kKeys)*kKeys; const int i=std::min(int(at),kKeys-1), j=(i+1)%kKeys; const double u=at-i; const auto& p=m.key[std::size_t(i)]; const auto& q=m.key[std::size_t(j)]; std::vector<Turn> t(p.size()); for (std::size_t r=0;r<t.size();++r) t[r]={p[r].bend+(q[r].bend-p[r].bend)*u,p[r].swing+(q[r].swing-p[r].swing)*u,p[r].twist+(q[r].twist-p[r].twist)*u};
    detail::whole(b,m.root[std::size_t(i)]*(1-u)+m.root[std::size_t(j)]*u,m.pitch[std::size_t(i)]*(1-u)+m.pitch[std::size_t(j)]*u,t,out); }
} // namespace aiverse::genesis::locomotion

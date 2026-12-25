#pragma once
// GENESIS, a moving body for whoever draws it: the turn of every joint through one beat of a step, a wing, a tail or a crawl. Reads what Locomotion.h found.
//
//   auto f=locomotion::frame(body); auto m=locomotion::step(body,f,world,speed);      // or fly, swim, crawl, climb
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
struct Limb { std::vector<int> rods; V foot; double h=0; };      // root to tip
inline std::vector<Limb> limbs(const Body& b, const Frame& f) { std::vector<Limb> l; for (int k=0;k<f.legs;++k) { Limb m; const int root=f.leg[std::size_t(k)].root; double w=0; int tip=root; for (const auto& t:b.ground) if (trunkOf(b,t.rod)==root) { const double a=std::max(t.area,1e-12); m.foot=m.foot+t.at*a; w+=a; tip=std::max(tip,t.rod); } m.foot=m.foot*(1/w); for (int r=tip;;r=b.rods[std::size_t(r)].parent) { m.rods.insert(m.rods.begin(),r); if (r==root) break; } m.h=f.leg[std::size_t(k)].h; l.push_back(m); } return l; }
/// Turns the joints of one limb until its foot is at `to`. Least squares with damping, so a leg that cannot reach stretches towards it and does not flap.
inline double reach(const Body& b, const Limb& l, V to, std::vector<Turn>& t, std::vector<Placed>& at) {
    const auto chain=[&] { for (int i:l.rods) { const auto& r=b.rods[std::size_t(i)]; const auto& p=at[std::size_t(r.parent)]; auto& o=at[std::size_t(i)]; o.a=p.a+by(p.turn,r.a-b.rods[std::size_t(r.parent)].a); o.turn=times(p.turn,turned(r,t[std::size_t(i)])); o.b=o.a+by(o.turn,r.b-r.a); } const int e=l.rods.back(); return at[std::size_t(e)].a+by(at[std::size_t(e)].turn,l.foot-b.rods[std::size_t(e)].a); };
    V foot=chain(); double miss=soma::len(to-foot);
    for (int go=0;go<24 && miss>2e-4*l.h;++go) { std::vector<V> J; std::vector<double*> q; std::vector<std::pair<double,double>> lim;
        for (int i:l.rods) { const auto& r=b.rods[std::size_t(i)]; const auto& p=at[std::size_t(r.parent)]; auto& u=t[std::size_t(i)]; const V arm=foot-at[std::size_t(i)].a; const Mat first=times(p.turn,about(soma::unit(r.axis),u.bend)); const auto add=[&](V n,double& x,double lo,double hi) { if (hi-lo<1e-6) return; const V j=soma::cross(n,arm); const V e=to-foot; const double d=soma::dot(j,e); if ((x>=hi-1e-9 && d>0) || (x<=lo+1e-9 && d<0)) return; J.push_back(j); q.push_back(&x); lim.push_back({lo,hi}); };
            add(by(p.turn,soma::unit(r.axis)),u.bend,r.low,r.high); add(by(first,r.up),u.swing,-r.swing,r.swing); add(by(times(first,about(r.up,u.swing)),soma::unit(r.b-r.a)),u.twist,-r.twist,r.twist); }
        if (J.empty()) break; V e=to-foot; const double most=.35*l.h; if (soma::len(e)>most) e=e*(most/soma::len(e)); double A[3][3]={}; for (const V& j:J) { const double v[3]={j.x,j.y,j.z}; for (int x=0;x<3;++x) for (int y=0;y<3;++y) A[x][y]+=v[x]*v[y]; } const double damp=1e-4*(A[0][0]+A[1][1]+A[2][2])+1e-18; for (int x=0;x<3;++x) A[x][x]+=damp;
        const V c0{A[0][0],A[1][0],A[2][0]}, c1{A[0][1],A[1][1],A[2][1]}, c2{A[0][2],A[1][2],A[2][2]}; const double det=soma::dot(c0,soma::cross(c1,c2)); if (!(std::fabs(det)>0)) break; const V y{soma::dot(e,soma::cross(c1,c2))/det,soma::dot(c0,soma::cross(e,c2))/det,soma::dot(c0,soma::cross(c1,e))/det};
        for (std::size_t i=0;i<J.size();++i) *q[i]=std::clamp(*q[i]+std::clamp(soma::dot(J[i],y),-.5,.5),lim[i].first,lim[i].second); foot=chain(); miss=soma::len(to-foot); }
    return miss; }
inline Motion still(const Body& b, double seconds, double speed) { Motion m; m.seconds=seconds; m.speed=speed; m.key.assign(kKeys,std::vector<Turn>(b.rods.size())); m.root.assign(kKeys,{}); m.pitch.assign(kKeys,0); m.can=true; return m; }
}

/// The step of a gait as turns of the joints. held: water or a wall carries the body, so it does not rise and fall.
inline Motion step(const Body& b, const Frame& f, const World& w, Gait g, bool held=false) {
    Motion m=detail::still(b,1,g.speed); if (f.legs<1 || g.speed<=0) { m.can=false; return m; } m.can=g.can || held; g.duty=std::clamp(std::round(g.duty*kKeys),1.,kKeys-1.)/kKeys; for (auto& p:g.phase) { p=std::round(p*kKeys)/kKeys; p-=std::floor(p); } Trace tr; price<kKeys*2>(f,w,g,&tr); m.gait=g;      // feet come down and leave on a key, or between two keys they would slide
    if (held) for (auto* a:{&tr.up,&tr.along,&tr.pitch}) std::fill(a->begin(),a->end(),0.); m.seconds=1/g.beat; const auto limbs=detail::limbs(b,f); std::vector<Placed> at; std::vector<int> back; double room=0; int rear=0; for (int k=0;k<f.legs;++k) rear=std::max(rear,f.leg[std::size_t(k)].pair); if (g.back>0 && f.spine>0) for (int i=1;i<int(b.rods.size());++i) { const auto& r=b.rods[std::size_t(i)]; if (r.order==0 && std::fabs(r.axis.x)>.5) { back.push_back(i); room+=.5*(r.high-r.low); } }
    std::vector<Turn> now(b.rods.size()); V c; for (const auto& r:b.rods) c=c+r.centre*(r.mass/b.mass);
    double low=0, h=1e30; for (const auto& l:limbs) h=std::min(h,l.h);      // a body that would lift its feet off the ground goes lower on bent legs
    for (int round=0;round<5;++round) { if (round>1) { if (m.miss<2e-3*h || low>.2*h) break; low+=1.3*m.miss; } m.miss=0; for (int k=0;k<kKeys;++k) { const double when=double(k)/kKeys; const auto i=std::size_t((2*k+2*kKeys-1)%(2*kKeys)), j=std::size_t(2*k); m.root[std::size_t(k)]={0,.5*(tr.up[i]+tr.up[j])-low,.5*(tr.along[i]+tr.along[j])}; m.pitch[std::size_t(k)]=.5*(tr.pitch[i]+tr.pitch[j]);
        if (!back.empty()) { double fore=0, n=0; for (int q=0;q<f.legs;++q) if (f.leg[std::size_t(q)].pair==rear) { fore+=foot(f,g,q,when).along; ++n; } double way=1e-9; for (int q=0;q<f.legs;++q) way=std::max(way,std::fabs(foot(f,g,q,g.phase[std::size_t(q)]).along)); const double lean=f.spine*g.back*std::clamp(fore/n/way,-1.,1.); for (int r:back) { const auto& rod=b.rods[std::size_t(r)]; now[std::size_t(r)].bend=std::clamp(-2*lean*std::copysign(.5*(rod.high-rod.low)/room,rod.axis.x),rod.low,rod.high); } }
        detail::whole(b,m.root[std::size_t(k)],m.pitch[std::size_t(k)],now,at);
        for (int q=0;q<f.legs;++q) { const auto& l=limbs[std::size_t(q)]; const Foot p=foot(f,g,q,when); const double x=l.foot.x-c.x, in=std::copysign(f.leg[std::size_t(q)].lean*g.lean,x); const double miss=detail::reach(b,l,l.foot+V{-in,p.up,p.along},now,at); if (p.down) m.miss=std::max(m.miss,miss); }
        m.key[std::size_t(k)]=now; } }
    return m; }
inline Motion step(const Body& b, const Frame& f, const World& w, double speed) { return step(b,f,w,search(f,w,speed)); }

/// Wings, or fins that beat like them: down and up through what the joint and the speed ask for, turned to the air on the way; the outer joints fold as the wing goes up.
// GIVEN(wing-turn): the wing turns by a third of a radian and its outer joints fold by half of what they can; by the flow round the wing.
inline Motion flap(const Body& b, const Frame& f, double speed, bool water) {
    const Paddle& p=water ? f.fin : f.wing; const double sweep=std::min(p.sweep,1.2), beat=std::max(speed*(water ? .3 : .25)/std::max(p.span*std::sin(sweep),1e-9),.05); Motion m=detail::still(b,1/beat,speed); if (p.area<=0 || sweep<=0) { m.can=false; return m; }
    for (const auto& s:b.membranes) { if (s.rods.empty()) continue; const int root=detail::trunkOf(b,s.rods[0]); const auto& r=b.rods[std::size_t(root)]; if (r.order<1) continue; V tip=r.b; for (int i:s.rods) if (soma::len(b.rods[std::size_t(i)].b-r.a)>soma::len(tip-r.a)) tip=b.rods[std::size_t(i)].b; const double lift=soma::cross(soma::unit(r.axis),tip-r.a).y, turn=soma::cross(r.up,tip-r.a).y; const bool main=std::fabs(lift)*(r.high-r.low)*.5>=std::fabs(turn)*r.swing; const double nose=soma::cross(soma::unit(r.b-r.a),V{0,0,1}).y;
        for (int k=0;k<kKeys;++k) { const double at=2*kPi*k/kKeys, up=std::cos(at), rising=std::sin(at)<0 ? -std::sin(at) : 0; auto& t=m.key[std::size_t(k)]; Turn& u=t[std::size_t(root)]; if (main) { const double mid=.5*(r.high+r.low); u.bend=std::clamp(mid+std::copysign(sweep,lift)*up,r.low,r.high); } else u.swing=std::clamp(std::copysign(sweep,turn)*up,-r.swing,r.swing); u.twist=std::clamp(-std::copysign(.33,nose)*std::sin(at),-r.twist,r.twist);
            for (int i=root+1;i<int(b.rods.size());++i) if (detail::trunkOf(b,i)==root) { const auto& o=b.rods[std::size_t(i)]; t[std::size_t(i)].bend=.5*rising*(std::fabs(o.high)>std::fabs(o.low) ? o.high : o.low); } } }
    return m; }

/// A wave down the body: from side to side, or up and down if the trunk bends better so. growing: small at the head and wide at the tail (swimming), or even (crawling).
inline Motion wave(const Body& b, const Frame& f, double speed, bool growing) {
    double side=0, up=0, length=0; std::vector<int> t; for (int i=0;i<int(b.rods.size());++i) if (b.rods[std::size_t(i)].order==0) { const auto& r=b.rods[std::size_t(i)]; length+=soma::len(r.b-r.a); if (i) { t.push_back(i); side+=r.swing; up+=.5*(r.high-r.low); } } const bool flat=side>=up; const double room=flat ? side : up, amp=growing ? std::min(.1*f.length,f.bend*f.length/6) : .06*f.length, waveLength=growing ? length : .3*length, beat=growing ? .3*speed/std::max(2*amp,1e-9) : speed/std::max(waveLength,1e-9);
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

// Joints for limbs that grew without them. A body out of Flesh.h may stand on limbs of one straight piece, or on limbs of several that stand in one line: enough for the numbers
// Descent.h judges by, but such a leg cannot be lifted over a stone nor give way under a blow. Here a limb gets as many links as it needs, bends at rest as far as its muscle holds,
// its flesh gathers where the work is, and its root goes as deep into the trunk as it is thick. The weight of the body, its tissues and the places of its feet stay as they were.
//
//   auto body=descent::body(world,place,genome); skeleton::jointed(body,place_);
//
// How many links. To swing past the other leg a foot must come up, so the limb must fold; two links of like length fold up whole, and no other pair does. A joint of bone in flesh turns
// 2.5 radians. In a shell the edges of the tube meet sooner, at 1.5, so the same fold takes two joints. A limb without anything hard bends everywhere: there the links are only
// steps of one curve, one for every three radii.
//
// How far bent. A straight leg needs no muscle at the knee, a bent one gives way softly. The knee stands off the line from hip to foot as far as the muscle above it can hold at a run,
// when each foot carries two and a half times what it does at rest. Muscle goes by the square of a length and weight by the cube: so the small crouch and the heavy stand on
// columns [Biewener 1989, Science 245:45]. Nothing says so here, it comes out.
#pragma once
#include "DetMath.h"
#include "Skeleton.h"
#include "Soma.h"
#include <algorithm>
#include <vector>

namespace aiverse::genesis::skeleton {

inline constexpr double kTurnBone=2.5, kTurnShell=1.5;       // GIVEN(limb-turns): radians a joint turns, by the knees of mammals and of insects and crabs
inline constexpr double kLimbPull=3e5;                       // Pa, muscle, as in Descent.h, which made these bodies
inline constexpr double kRunLoad=2.5;                        // GIVEN(limb-run): how many times its share of the weight a foot carries at a run
inline constexpr double kLeastBow=.05, kMostBow=.28;          // GIVEN(limb-bow): the knee stands off the line by this share of the length at least, so that it folds the right way, and at most, beyond which thigh and shank lie on each other

/// How many links serve a limb: hold, what holds it up; length, thick: m.
inline int links(Hold hold, double length, double thick) {
    if (hold==Hold::fluid) return std::clamp(int(length/(3*std::max(thick,1e-9))+.5),4,8);
    const double fold=2.1, turn=hold==Hold::shell ? kTurnShell : kTurnBone; int joints=1; while (joints*turn<fold) ++joints; return 1+joints; }      // GIVEN(limb-fold): 2.1 radians bring a foot up to half of its way

/// What was done to a body.
struct Jointed { int split=0, bowed=0, sunk=0; };       // limbs cut into links, limbs bent at rest, roots moved into the trunk

namespace detail {
/// Limbs of a body: rods of order 1 of one chain, root first.
struct Line { int chain=0, seat=-1, n=0; std::vector<int> rods; bool bears=false, winged=false, soft=false, shell=false; double length=0, area=0, muscle=0, mass=0; };
inline double girth(double wide, double high) { return std::sqrt(wide*high); }
/// Turns the axes of a rod so that they stand square on it again.
inline void squared(soma::Rod& r) {
    const soma::V way=soma::unit(r.b-r.a); soma::V s=r.side-way*soma::dot(r.side,way); if (soma::len(s)<.05) s=soma::cross(r.up,way); if (soma::len(s)<.05) s=soma::cross(soma::V{0,0,1},way); if (soma::len(s)<.05) s=soma::cross(soma::V{1,0,0},way);
    const bool right=soma::dot(soma::cross(way,r.side),r.up)>=0; r.side=soma::unit(s); r.up=soma::cross(way,r.side)*(right ? 1 : -1); r.centre=(r.a+r.b)*.5; }
}

/// Gives the limbs of a body their joints. p: gravity and what lies round it. Limbs with a membrane keep their links, for the membrane hangs on them.
inline Jointed jointed(soma::Body& b, const Place& p) {
    using soma::V; using soma::len; using soma::unit; using soma::dot; using soma::cross; using detail::Line; Jointed done; if (b.rods.empty()) return done;
    const int N=int(b.rods.size()); std::vector<Line> lines; const auto rod=[&](int i)->soma::Rod& { return b.rods[std::size_t(i)]; };
    for (int i=0;i<N;++i) { const auto& r=rod(i); if (r.order!=1) continue; auto l=std::find_if(lines.begin(),lines.end(),[&](const Line& q) { return q.chain==r.chain; }); if (l==lines.end()) { lines.push_back({}); l=lines.end()-1; l->chain=r.chain; l->seat=r.parent; } l->rods.push_back(i); const double far=len(r.b-r.a); l->length+=far; l->area+=far*.5*(r.wideA*r.highA+r.wideB*r.highB); l->muscle+=r.kg[soma::muscle]; l->mass+=r.mass; }
    int feet=0; double front=1e18, rear=-1e18; V ahead=b.mouth.look; ahead.y=0; ahead=len(ahead)<.2 ? V{0,0,1} : unit(ahead);
    for (auto& l:lines) { const auto& r=rod(l.rods[0]); l.area/=std::max(l.length,1e-12); l.soft=r.hardR<=0; l.shell=!l.soft && r.shell>.5; for (const auto& t:b.ground) l.bears|=rod(t.rod).chain==l.chain && rod(t.rod).order>0; feet+=l.bears; if (l.bears) { const double z=dot(r.a,ahead); front=std::min(front,z); rear=std::max(rear,z); }
        for (const auto& m:b.membranes) for (int i:m.rods) l.winged|=rod(i).chain==l.chain;
        l.n=int(l.rods.size()); if (l.n==1 && !l.winged && l.seat>=0) l.n=links(l.soft ? Hold::fluid : l.shell ? Hold::shell : Hold::bone,l.length,std::sqrt(l.area)); }
    for (int cap=8;cap>0;--cap) { int all=N; for (auto& l:lines) { if (l.rods.size()==1) l.n=std::min(l.n,cap); all+=l.n-int(l.rods.size()); } if (all<=soma::kMostRods) break; }
    const V centre=b.centre; const double each=b.mass*weighs(p)/std::max(1,feet);
    // ---- where everything goes: rods of the trunk and ends keep their order, a cut limb puts its links in place of its one rod
    const std::size_t N_=std::size_t(N); std::vector<int> first(N_), last(N_); { std::vector<int> n(N_,1); for (const auto& l:lines) if (l.rods.size()==1) n[std::size_t(l.rods[0])]=l.n; int at=0; for (int i=0;i<N;++i) { first[std::size_t(i)]=at; at+=n[std::size_t(i)]; last[std::size_t(i)]=at-1; } }
    std::vector<soma::Rod> rods; std::vector<soma::Coat> coats; for (int i=0;i<N;++i) for (int j=first[std::size_t(i)];j<=last[std::size_t(i)];++j) { auto r=rod(i); const int k=j-first[std::size_t(i)]; r.parent=k ? j-1 : r.parent<0 ? -1 : last[std::size_t(r.parent)]; if (r.twin>=0) { const int t=r.twin; r.twin=last[std::size_t(t)]-first[std::size_t(t)]==last[std::size_t(i)]-first[std::size_t(i)] ? first[std::size_t(t)]+k : -1; } r.link+=k; if (k) r.at=1; rods.push_back(r); coats.push_back(b.coats[std::size_t(i)]); }
    { for (const auto& l:lines) if (l.rods.size()==1 && l.n>1) for (int i=0;i<N;++i) if (rod(i).chain==l.chain && rod(i).order==2) for (int j=first[std::size_t(i)];j<=last[std::size_t(i)];++j) rods[std::size_t(j)].link+=l.n-1; }
    const auto old=std::move(b.rods); b.rods=std::move(rods); b.coats=std::move(coats); std::vector<char> moved(b.rods.size(),0); std::vector<double> shares(old.size(),1);
    for (const auto& l:lines) {
        if (l.winged || l.seat<0) continue; const bool cut=l.rods.size()==1 && l.n>1; std::vector<int> at; for (int i:l.rods) for (int j=first[std::size_t(i)];j<=last[std::size_t(i)];++j) at.push_back(j); const std::size_t n=at.size();
        std::vector<V> P(n+1); if (cut) { const V a=old[std::size_t(l.rods[0])].a, e=old[std::size_t(l.rods[0])].b; for (std::size_t j=0;j<=n;++j) P[j]=a+(e-a)*(double(j)/double(n)); } else { for (std::size_t j=0;j<n;++j) P[j]=rod(at[j]).a; P[n]=rod(at[n-1]).b; }
        // ---- the root lies in the trunk as deep as it is thick: what sticks in the skin alone tears out of it, and shows a gap
        const double thick=std::sqrt(l.area)*1.2; { const auto& s=b.rods[std::size_t(at[0])].parent>=0 ? rod(rod(at[0]).parent) : rod(0); const V way=s.b-s.a; const double t=std::clamp(dot(P[0]-s.a,way)/std::max(dot(way,way),1e-30),0.,1.); const V q=s.a+way*t, out=P[0]-q; const double d=len(out); if (d>1e-9) { const V u=out*(1/d); const double x=dot(u,s.side)*(s.wideA+(s.wideB-s.wideA)*t), y=dot(u,s.up)*(s.highA+(s.highB-s.highA)*t), deep=std::max(.25*d,std::sqrt(x*x+y*y)-thick); if (deep<d) { P[0]=q+u*deep; ++done.sunk; if (cut) { const V e=P[n]; for (std::size_t j=1;j<n;++j) P[j]=P[0]+(e-P[0])*(double(j)/double(n)); } } } }
        // ---- bent at rest
        double path=0; for (std::size_t j=0;j<n;++j) path+=len(P[j+1]-P[j]); const V chord=P[n]-P[0]; const double far=len(chord); if (far<1e-9) continue; const V along=chord*(1/far); V flat=chord; flat.y=0; const bool low=len(flat)>.5*std::fabs(chord.y);
        V to=low ? V{0,1,0} : ahead*(rear-front>.15*b.length && dot(P[0],ahead)>dot(centre,ahead) ? -1. : 1.); to=to-along*dot(to,along); bool bows=n>1 && !(l.soft && l.bears) && (cut || (l.bears && path<1.02*far)) && len(to)>1e-6;       // a knee of a hind leg points ahead, an elbow of a fore leg back, so that both fold under the trunk; of a leg that sprawls upwards. A soft leg is a column
        if (bows) { to=unit(to); double h=.10; if (l.bears) { double sum=0; for (std::size_t j=0;j<n;++j) sum+=double(n-j); const double muscle=cut ? l.muscle*double(n)/sum : rod(at[0]).kg[soma::muscle], area=muscle/(kFlesh*(cut ? far/double(n) : len(P[1]-P[0]))); h=kLimbPull*area*.8*std::sqrt(l.area)*(l.shell ? .8 : 1)/(kRunLoad*std::max(each,1e-30))/far; h=std::clamp(h,kLeastBow,kMostBow); }
            double gone=0; std::vector<double> t(n+1); for (std::size_t j=0;j<n;++j) { t[j]=gone/path; gone+=len(P[j+1]-P[j]); } t[n]=1; for (std::size_t j=1;j<n;++j) P[j]=P[0]+chord*t[j]+to*(h*far*dmath::sin(soma::kPi*t[j])); ++done.bowed; }
        // ---- flesh. What bends a joint lies in the link before it, so the first link carries most of it; what is hard and what feeds it goes by length alone
        double now=0; for (std::size_t j=0;j<n;++j) now+=len(P[j+1]-P[j]);
        if (cut) { ++done.split; const auto& from=old[std::size_t(l.rods[0])]; const double lean=std::sqrt(from.wideA/from.highA), share=from.kg[soma::muscle]/from.mass, thin=l.length/now, core=std::sqrt(std::min(1.,thin)); double sum=0; for (std::size_t j=0;j<n;++j) sum+=(l.soft ? 1. : double(n-j))*len(P[j+1]-P[j]); std::vector<double> r(n);
            for (std::size_t j=0;j<n;++j) { auto& q=rod(at[j]); const double L=len(P[j+1]-P[j]), bulk=(l.soft ? 1. : double(n-j))*L/sum, rest=L/now; q.mass=0; for (int k=0;k<soma::tissueCount;++k) { q.kg[std::size_t(k)]=from.kg[std::size_t(k)]*(k==soma::muscle ? bulk : rest); q.mass+=q.kg[std::size_t(k)]; } q.hardR=from.hardR*core; q.hardT=from.hardT*core; r[j]=std::max(std::sqrt(l.area*l.length*(share*bulk+(1-share)*rest)/L),1.08*q.hardR); if (j+1==n) shares[std::size_t(l.rods[0])]=bulk; }
            const double tip=std::min(detail::girth(from.wideB,from.highB),r[n-1]); for (std::size_t j=0;j<n;++j) { auto& q=rod(at[j]); const double a=j ? std::sqrt(r[j-1]*r[j]) : 1.2*r[0], e=j+1<n ? std::sqrt(r[j]*r[j+1]) : tip; q.wideA=a*lean; q.highA=a/lean; q.wideB=e*lean; q.highB=e/lean; q.skin=std::min(q.skin,.3*r[j]); q.fat=std::min(q.fat,.3*r[j]); } }
        for (std::size_t j=0;j<n;++j) { auto& q=rod(at[j]); q.a=P[j]; q.b=P[j+1]; detail::squared(q); const double L=len(q.b-q.a), w=.5*(q.wideA+q.wideB), h=.5*(q.highA+q.highB); q.inertia={q.mass*(h*h/4+L*L/12),q.mass*(w*w/4+L*L/12),q.mass*(w*w+h*h)/4}; moved[std::size_t(at[j])]=1;
            if (j && (cut || bows)) { const V u=unit(P[j]-P[j-1]), v=unit(P[j+1]-P[j]), k=cross(u,v); const double s=len(k), bent=dmath::atan2(s,dot(u,v)), turn=l.shell ? kTurnShell : kTurnBone; q.axis=s>1e-3 ? k*(1/s) : len(to)>1e-6 ? unit(cross(along,to))*-1 : q.side; q.low=-bent; q.high=std::max(.2,turn-bent); q.swing=q.twist=0; if (l.soft) { q.low=-1.5; q.high=1.5; q.swing=1.5; q.twist=.3; } else if (l.shell) q.swing=.1; }
            else if (!j) { q.axis=unit(q.axis-unit(q.b-q.a)*dot(q.axis,unit(q.b-q.a))); } } }
    // ---- whatever hung on the old rods
    const auto end=[&](int i) { return i<0 ? i : last[std::size_t(i)]; }; for (auto& m:b.muscles) { const auto& r=old[std::size_t(m.joint)]; const bool toe=r.order==2 && m.from>=0; const double part=toe ? shares[std::size_t(m.from)] : 1; m.area*=part; m.kg*=part; m.force*=part; m.tendonArea*=part; m.belly*=std::sqrt(part); m.from=end(m.from); m.to=first[std::size_t(m.to)]; m.joint=first[std::size_t(m.joint)]; }
    for (auto& q:b.senses) q.rod=end(q.rod); for (auto& q:b.ground) q.rod=end(q.rod); b.mouth.rod=end(b.mouth.rod); for (auto& m:b.membranes) for (int& i:m.rods) i=end(i);
    const auto laid=[&](soma::Muscle& m) { const auto &u=rod(m.from), &r=rod(m.joint); const V way=unit(r.b-r.a); V n=cross(r.axis,way); if (len(n)<1e-6) n=r.up; n=unit(n)*m.sign; m.start=u.a+(u.b-u.a)*(r.order==1 && r.link==0 ? .5 : .3)+n*m.lever; m.end=r.a+way*(.2*len(r.b-r.a))+n*m.lever; const double far=len(m.end-m.start); m.fibre=std::min(m.kg/(kFlesh*std::max(m.area,1e-30)),.9*far); m.tendon=far-m.fibre; m.belly=std::sqrt(m.kg/(kFlesh*std::max(m.fibre,1e-12)*soma::kPi)); };
    for (auto& m:b.muscles) if (m.from>=0 && (moved[std::size_t(m.joint)] || moved[std::size_t(m.from)])) laid(m);
    // Two muscles against each other at every new joint: what holds the leg up gets two thirds, as in Flesh.h.
    for (const auto& l:lines) if (l.rods.size()==1 && l.n>1 && !l.winged && l.seat>=0) { const int a=first[std::size_t(l.rods[0])]; const V tip=rod(a+l.n-1).b; for (int j=1;j<l.n;++j) { const auto &u=rod(a+j-1), &r=rod(a+j); const double kg=u.kg[soma::muscle], area=kg/(kFlesh*len(u.b-u.a)), lever=.8*detail::girth(r.wideA,r.highA)*(l.soft ? .5 : l.shell ? .8 : 1), holds=l.bears && dot(r.axis,cross(tip-r.a,V{0,1,0}))>0 ? -1 : l.bears && !l.soft ? -1 : 1; if (kg<=0) continue;
        for (int s=0;s<2;++s) { soma::Muscle m; const double part=s ? .35 : .65; m.from=a+j-1; m.to=m.joint=a+j; m.sign=s ? -holds : holds; m.kg=kg*part; m.area=area*part; m.force=kLimbPull*m.area; m.tendonArea=m.force/3e7; m.lever=lever; m.slow=!s && l.bears ? .7 : .4; laid(m); b.muscles.push_back(m); } } }
    b.centre={}; for (const auto& r:b.rods) b.centre=b.centre+r.centre*(r.mass/b.mass);
    return done; }

} // namespace aiverse::genesis::skeleton

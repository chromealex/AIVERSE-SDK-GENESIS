// GENESIS: a head out of the front of a trunk. An embryo grows its trunk in slices, and none of them alone is long enough to hold a jaw; what bites is bone, and bone round a mouth
// is one piece as far back as the jaw reaches. So the slices from the mouth to the hinge become one rod: the skull. How long it is follows from how wide the mouth opens.
//
//   face::skull(body);      // before integument::form(body), after everything that asks for the slices
//
// A mouth without anything hard to close on food stays a ring in the skin, and nobody gets a snout for the looks of it.
#pragma once
#include "Soma.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace aiverse::genesis::face {
using soma::V;

// GIVEN(gape): jaws open by sixty degrees, between a human's 40-50 and a dog's 65 or more; so the way from the hinge to the lips is as long as the mouth opens. No skull is longer than half of its trunk.
inline constexpr double kGape=60;

/// A limb with its muscles, senses, sheets and soles to another place.
template <class In> inline void shift(soma::Body& b, const In& in, V move) {
    for (std::size_t i=0;i<b.rods.size();++i) if (in(int(i))) { auto& q=b.rods[i]; q.a=q.a+move; q.b=q.b+move; q.centre=q.centre+move; } for (auto& m:b.muscles) { if (in(m.from)) m.start=m.start+move; if (in(m.to)) m.end=m.end+move; } for (auto& q:b.senses) if (in(q.rod)) q.at=q.at+move; for (auto& m:b.membranes) if (std::any_of(m.rods.begin(),m.rods.end(),in)) { for (auto& q:m.edge) q=q+move; for (auto& q:m.rim) q=q+move; } for (auto& t:b.ground) if (in(t.rod)) t.at=t.at+move; }

/// Returns how long the skull is, m; 0: there is none to make.
inline double skull(soma::Body& b) {
    if (b.rods.empty() || b.mouth.jaws<=0 || b.fold>1 || b.mouth.rod!=0) return 0; const auto& r=b.rods[0]; if (soma::len(b.mouth.at-r.a)>soma::len(b.mouth.at-r.b)) return 0;
    const auto girth=[](const soma::Rod& q) { return .25*(q.wideA+q.wideB+q.highA+q.highB); }; std::vector<int> way{0}; double all=soma::len(r.b-r.a);
    for (;;) { int next=-1; for (int i=way.back()+1;i<int(b.rods.size());++i) { const auto& q=b.rods[std::size_t(i)]; if (q.parent==way.back() && q.order==0 && (next<0 || girth(q)>girth(b.rods[std::size_t(next)]))) next=i; } if (next<0) break; way.push_back(next); all+=soma::len(b.rods[std::size_t(next)].b-b.rods[std::size_t(next)].a); }
    const double half=kGape/360*soma::kPi, want=std::min(b.mouth.gape/(2*std::sin(half)),.5*all); double far=0; std::size_t n=0; const auto bears=[&](int slice) { return std::any_of(b.rods.begin(),b.rods.end(),[&](const soma::Rod& q) { return q.order==1 && q.link==0 && q.parent==slice && std::any_of(b.ground.begin(),b.ground.end(),[&](const soma::Touch& t) { return b.rods[std::size_t(t.rod)].chain==q.chain; }); }); };
    while (n<way.size() && far<want && !bears(way[n])) { const auto& q=b.rods[std::size_t(way[n])]; far+=soma::len(q.b-q.a); ++n; } if (n<1 || far<.6*want || n>=way.size()) return 0;      // a body that stands round its mouth has no room for a jaw there

    // Everything that hung on a slice hangs on the skull, at the same place in space.
    std::vector<int> to(b.rods.size(),-1); for (std::size_t i=0;i<n;++i) to[std::size_t(way[i])]=0; auto one=b.rods[0]; one.b=b.rods[std::size_t(way[n-1])].b; one.wideB=b.rods[std::size_t(way[n-1])].wideB; one.highB=b.rods[std::size_t(way[n-1])].highB;
    one.kg.fill(0); one.mass=0; one.centre={}; one.inertia={}; for (std::size_t i=0;i<n;++i) { const auto& q=b.rods[std::size_t(way[i])]; for (std::size_t k=0;k<q.kg.size();++k) one.kg[k]+=q.kg[k]; one.mass+=q.mass; one.centre=one.centre+q.centre*q.mass; } one.centre=one.centre*(1/std::max(one.mass,1e-30));
    for (std::size_t i=0;i<n;++i) { const auto& q=b.rods[std::size_t(way[i])]; const V d=q.centre-one.centre; const double off=soma::dot(d,d)*q.mass; one.inertia[0]+=q.inertia[0]+off; one.inertia[1]+=q.inertia[1]+off; one.inertia[2]+=q.inertia[2]; }
    // The girth between its ends is that of the slices, so a brain behind narrow jaws still shows: the ends take what the middle asks for, by volume.
    { double volume=0; for (std::size_t i=0;i<n;++i) { const auto& q=b.rods[std::size_t(way[i])]; const double l=soma::len(q.b-q.a); volume+=l*(q.wideA*q.highA+q.wideB*q.highB)*.5; } const double l=std::max(soma::len(one.b-one.a),1e-12), now=l*(one.wideA*one.highA+one.wideB*one.highB)*.5, k=std::clamp(std::sqrt(volume/std::max(now,1e-30)),.7,2.); one.wideA*=k; one.wideB*=k; one.highA*=k; one.highB*=k; }
    { const V d=soma::unit(one.b-one.a); one.side=soma::unit(one.side-d*soma::dot(one.side,d)); one.up=soma::unit(one.up-d*soma::dot(one.up,d)-one.side*soma::dot(one.up,one.side)); }
    std::vector<soma::Rod> rods{one}; std::vector<soma::Coat> coats{b.coats[0]}; for (std::size_t i=1;i<b.rods.size();++i) if (to[i]<0) { to[i]=int(rods.size()); rods.push_back(b.rods[i]); coats.push_back(b.coats[i]); }
    const V d=one.b-one.a; const double l2=std::max(soma::dot(d,d),1e-30); for (std::size_t i=1;i<rods.size();++i) { auto& q=rods[i]; const int was=q.parent; if (was>=0) { q.parent=to[std::size_t(was)]; if (q.parent==0) q.at=std::clamp(soma::dot(q.a-one.a,d)/l2,0.,1.); } if (q.twin>=0) q.twin=to[std::size_t(q.twin)]; } b.rods=std::move(rods); b.coats=std::move(coats);
    std::erase_if(b.muscles,[&](soma::Muscle& m) { m.from=to[std::size_t(m.from)]; m.to=to[std::size_t(m.to)]; m.joint=to[std::size_t(m.joint)]; return m.from==m.to; }); for (auto& q:b.senses) q.rod=to[std::size_t(q.rod)]; for (auto& q:b.ground) q.rod=to[std::size_t(q.rod)]; for (auto& m:b.membranes) for (int& i:m.rods) i=to[std::size_t(i)]; 
    // A jaw needs its sides free. What grew beside the mouth and does not stand grows behind the hinge, at the first slice of the neck.
    const int neck=to[std::size_t(way[n])]; const V root=b.rods[0].b, along=soma::unit(root-b.rods[0].a); for (std::size_t k=0;k<b.rods.size();++k) { auto& r=b.rods[k]; if (r.order!=1 || r.link!=0 || r.parent!=0) continue; const int chain=r.chain; const auto in=[&](int i) { return i>=0 && b.rods[std::size_t(i)].chain==chain; }; const double back=soma::dot(root-r.a,along)+.5*std::max(r.wideA,r.highA); r.parent=neck; r.at=0; if (back>0) shift(b,in,along*back); }
    return far; }


/// Holds the head up. Who feeds itself with its hands need not hang its mouth over the food, so the neck turns the face from where the trunk points towards what the hands do: a little below the horizon.
// GIVEN(neck): it turns by sixty degrees at most, as a human's does backwards; and looks 15 degrees down, as people do at a table.
inline void lift(soma::Body& b) {
    if (b.rods.size()<2 || b.mouth.rod!=0) return; auto& r=b.rods[0]; const V look=soma::unit(r.a-r.b); const double flat=std::sqrt(look.x*look.x+look.z*look.z), rise=std::atan2(look.y,flat), turn=std::clamp(-15*soma::kPi/180-rise,-kGape*soma::kPi/180,kGape*soma::kPi/180); if (std::fabs(turn)<.05) return;
    const V ahead=flat>.05 ? V{look.x/flat,0,look.z/flat} : V{0,0,1}, k=soma::cross(ahead,V{0,1,0}), hinge=r.b; const double c=dmath::cos(turn), s=dmath::sin(turn); const auto way=[&](V x) { return x*c+soma::cross(k,x)*s+k*(soma::dot(k,x)*(1-c)); }; const auto spot=[&](V x) { return hinge+way(x-hinge); };
    std::vector<char> own(b.rods.size(),0); own[0]=1; for (std::size_t i=1;i<b.rods.size();++i) own[i]=b.rods[i].parent>=0 && b.rods[i].order>0 && own[std::size_t(b.rods[i].parent)]; const auto in=[&](int i) { return i>=0 && own[std::size_t(i)]; };
    for (std::size_t i=0;i<b.rods.size();++i) if (own[i]) { auto& q=b.rods[i]; q.a=spot(q.a); q.b=spot(q.b); q.centre=spot(q.centre); q.side=way(q.side); q.up=way(q.up); q.axis=way(q.axis); } for (auto& m:b.muscles) { if (in(m.from)) m.start=spot(m.start); if (in(m.to)) m.end=spot(m.end); }
    for (auto& q:b.senses) if (in(q.rod)) { q.at=spot(q.at); q.look=way(q.look); } b.mouth.at=spot(b.mouth.at); b.mouth.look=soma::unit(b.rods[0].a-b.rods[0].b); }

/// Whether a place lies in the flesh of any rod but `own`.
inline bool covered(const soma::Body& b, V p, int own) {
    for (std::size_t i=0;i<b.rods.size();++i) { if (int(i)==own) continue; const auto& r=b.rods[i]; const V way=r.b-r.a; const double f=std::clamp(soma::dot(p-r.a,way)/std::max(soma::dot(way,way),1e-30),0.,1.); const V off=p-(r.a+way*f); if (soma::len(off)<.9*std::min(r.wideA+(r.wideB-r.wideA)*f,r.highA+(r.highB-r.highA)*f)) return true; } return false; }

/// How well a body sees what it does: what lies before its mouth, what every hand holds, and the way ahead. Each is worth as much as the best eye that has it in view is wide, for the wider an eye the finer it sees;
/// flesh over an eye or on the way blinds it. An eye takes less than half of the girth it sits on (GIVEN(room)) and turns by 75 degrees; big: the radius that would pay.
inline double room(const soma::Rod& r) { return .45*.5*std::min(r.wideA+r.wideB,r.highA+r.highB); }
inline double views(const soma::Body& b, const std::vector<int>& hands, double big) {
    const V ahead=soma::unit(b.rods[0].a-b.rods[0].b); const double size=std::max(b.height,b.length); std::vector<V> marks{b.mouth.at+ahead*(2*std::max(b.mouth.wide,room(b.rods[0]))),b.mouth.at+V{ahead.x,0,ahead.z}*(2*size)}; for (int chain:hands) { const soma::Rod* last=nullptr; for (const auto& r:b.rods) if (r.chain==chain && r.order==1) last=&r; if (last) marks.push_back(last->b+soma::unit(last->b-last->a)*(3*last->wideB)); }
    double all=0; for (const V to:marks) { double best=0; for (const auto& q:b.senses) { if (q.what!=soma::Feels::light || q.radius<=0) continue; const double wide=std::min(big,room(b.rods[std::size_t(q.rod)])); if (wide<=best) continue; const V way=to-q.at; const double far=soma::len(way); if (far<1e-9 || soma::dot(way,q.look)<.26*far) continue; const V out=q.at+q.look*wide; if (covered(b,out,q.rod)) continue; bool shut=false; for (int k=1;k<14 && !shut;++k) shut=covered(b,out+(to-out)*(k/14.),-1); if (!shut) best=wide; } all+=best; }
    return all; }

/// Whether nothing of the body stands before an eye: neither where it looks nor to its sides, as an arm grown beside it would. Share of nine ways, 0..1.
inline double open(const soma::Body& b, const soma::Sense& q, double wide) {
    const V n=soma::unit(q.look), x=soma::unit(soma::cross(std::fabs(n.y)<.9 ? V{0,1,0} : V{1,0,0},n)), y=soma::cross(n,x); int free=0; for (int k=0;k<9;++k) { const V way=soma::unit(n+(k ? x*(.7*dmath::cos(k*soma::kPi/4))+y*(.7*dmath::sin(k*soma::kPi/4)) : V{})); bool shut=false; for (int j=1;j<=8 && !shut;++j) shut=covered(b,q.at+way*(wide*j),-1); free+=!shut; } return free/9.; }

/// The eyes go where the mouth and the hands are led from: onto the skull, as many as there were. aside: Senses.h, 0: both look ahead, 1: each to its side, by what hunters and what the food are worth to it.
/// The first pair does the near work; every next one sits further back and watches the sides, and an odd one looks out of the brow.
// GIVEN(seat): behind the lips, at six tenths of the way to the hinge, forty degrees off the crown; a pair that looks aside turns by 75 degrees, as a hare's does.
inline void eyes(soma::Body& b, const std::vector<int>& hands, double aside, double big) {
    std::vector<int> all; for (int i=0;i<int(b.senses.size());++i) if (b.senses[std::size_t(i)].what==soma::Feels::light && b.senses[std::size_t(i)].radius>0) all.push_back(i); if (all.empty() || b.rods.empty()) return; const auto grew=b.senses;
    const auto& r=b.rods[0]; const V d=r.b-r.a, ahead=soma::unit(d)*-1, raw=V{0,1,0}-ahead*ahead.y; const V up=soma::len(raw)>.2 ? soma::unit(raw) : r.up, side=soma::cross(up,ahead); constexpr double deg=soma::kPi/180;
    const auto put=[&](soma::Sense& q, double back, double turn, double out) { const V n=up*dmath::cos(turn*deg)+side*dmath::sin(turn*deg); const double w=r.wideA+(r.wideB-r.wideA)*back, h=r.highA+(r.highB-r.highA)*back, x=soma::dot(n,r.side)/w, y=soma::dot(n,r.up)/h; q.rod=0; q.at=r.a+d*back+n*(1/std::sqrt(std::max(x*x+y*y,1e-30))); for (int k=0;k<40 && covered(b,q.at,0);++k) q.at=q.at+n*(.1*std::min(w,h)); q.look=soma::unit(ahead*dmath::cos(out*deg)+side*dmath::sin(out*deg)+n*.15); q.twin=-1; };
    // Each pair looks for the place on the skull with the freest view, nearest to where it would sit on a bare one: an arm that grew beside the cheek must not stand before it.
    const std::size_t pairs=all.size()/2; const double wide=std::min(big,room(r)); std::vector<std::pair<double,double>> set; for (std::size_t k=0;k<pairs;++k) { auto &p=b.senses[std::size_t(all[2*k])], &q=b.senses[std::size_t(all[2*k+1])]; const double x=double(k)/double(std::max<std::size_t>(pairs,2)), back0=std::min(.92,.6+.35*x), turn0=40+20*aside+60*x, out=std::min(150.,75*aside+110*x);
        double top=-1, back=back0, turn=turn0; const auto look=[&](double out_) { for (double u:{back0,.45,.3,.8}) for (double v:{turn0,45.,30.,20.}) { bool near=false; for (const auto& [f,g]:set) near|=std::fabs(f-u)*soma::len(d)<1.6*wide && std::fabs(g-v)*deg*.5*(r.wideA+r.wideB)<1.6*wide; if (near) continue; put(p,u,v,out_); put(q,u,-v,-out_); const double free=std::min(open(b,p,wide),open(b,q,wide)); if (free>top+.11) { top=free; back=u; turn=v; } } return out_; };
        double at=look(out); if (top<.6) { const double was=top; const double ahead_=look(.4*out); if (top>was) at=ahead_; } put(p,back,turn,at); put(q,back,-turn,-at); p.twin=all[2*k+1]; q.twin=all[2*k]; set.push_back({back,turn}); }
    if (all.size()%2) put(b.senses[std::size_t(all.back())],.7,0,0);
    auto old=b; old.senses=grew; const auto sees=[&](const soma::Body& o) { double free=0; for (int i:all) { const auto& q=o.senses[std::size_t(i)]; const double w=std::min(big,room(o.rods[std::size_t(q.rod)])); free=std::max(free,w*open(o,q,w)); } return views(o,hands,big)+free; }; if (sees(old)>sees(b)) b.senses=grew; }      // a small skull between thick shoulders sees nothing: there they stay where they grew

} // namespace aiverse::genesis::face

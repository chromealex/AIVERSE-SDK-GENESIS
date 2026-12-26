#pragma once
// GENESIS integument: the skin of a body nobody has drawn beforehand. It is given bones, muscles and organs, however many and however joined, and
// makes of them the same creature::Body the scene already knows (Creature.h): one closed skin, eyes, claws, wings, bones with clips, pictures.
//
//   integument::Form f=...;                          // from the model of descent, or from IntegumentTrial.h
//   creature::Body b=integument::make(f);            // skin, bones, clips
//   creature::Skin s=integument::paint(b,1024);      // IntegumentSkin.h: colour, normals, roughness; then creature::glb(b)
//
// The flesh is a distance: every bone with what is soft round it is a cone, every muscle a spindle between its two ends. Bones that go on in one
// line are a chain; a chain melts only into the one it grows from. So two legs side by side stay two legs, however close they stand.
// Nothing here asks what plan a body has. Metres; x to the left, y up, z forward; the ground is y = 0.
#include "Creature.h"
#include <cmath>
#include <map>
#include <queue>
#include <stdexcept>
#include <unordered_map>

namespace aiverse::genesis::integument {
using creature::V; using creature::Q; using creature::dot; using creature::cross; using creature::len; using creature::unit; using creature::mix; using creature::smooth; using creature::kPi;
using creature::Body; using creature::Sheet; using creature::Point; using creature::Clip; using creature::Cover; using creature::Marks;

/// A bone at rest with what is soft round it but for the muscles: fat, bowels, skin. ra, rb: half the width at its two ends; flat: height against width; up: which way the height goes.
/// stands: the body stands on its far end. belly, shaft, knob, end: girth against the straight cone at three tenths, at three quarters, at the joint it begins with and at its far end (IntegumentLimbs.h).
struct Bone { int parent=-1; V a, b; double ra=.05, rb=.05, flat=1; V up{0,1,0}; bool stands=false; std::string name; double belly=1, shaft=1, knob=1, end=1; };
/// From one bone to another, thickest in the middle: r metres there.
struct Muscle { int from=0, to=0; V a, b; double r=.02; };
struct Eye { int bone=0; V at, look{0,0,1}; double r=.02; };
/// A mouth at the far end of a bone (lips and a jaw, Jaw.h), or, `ring`, a round one in the skin at a place.
struct Mouth { int bone=-1; bool bites=false, beak=false, ring=false; V at, look{0,0,1}; double wide=.05; };
/// What is hard and stands out: a claw, a horn, a spike, a nail. way: where it goes, bend: how it turns on its way.
struct Horn { int bone=0; V at, way{0,1,0}, bend; double length=.05, thick=.01; bool claw=false; };
/// Armour over a part of a bone: middle direction, half the angle it covers, thickness.
struct Plate { int bone=0; V out{0,1,0}; double wide=1, thick=.02; int bands=3; };
/// Skin stretched between limbs: the last bones of the limbs that hold it, in order; from each the way is followed back to the trunk.
struct Web { std::vector<int> rays; double thick=.004; };
/// Skin that hangs on bones along one side and is free along the other: points opposite one another, and the bone each pair goes with.
struct Sail { std::vector<V> edge, rim; std::vector<int> bones; double thick=.002; };
/// A movement reckoned elsewhere from weight and muscles (LocomotionPose.h through IntegumentSoma.h): the turn of every bone against the one it hangs on, and the way of the first. Walk, Fly, Glide, Swim; for what is not told here a plain rule stands in.
struct Told { std::string name; double seconds=1; std::vector<std::vector<creature::Q>> turns; std::vector<V> root; };      // turns[bone][key], creature::kKeys of them

struct Form {
    std::vector<Bone> bones; std::vector<Muscle> muscles; std::vector<Eye> eyes; Mouth mouth; std::vector<Horn> horns; std::vector<Plate> plates; std::vector<Web> webs; std::vector<Sail> sails; std::vector<Told> told;
    creature::Genome look;      // cover, marks, colours, pupils, gloss, seed; its measures are filled in here
    double speed=1; bool flies=false;
    double ground=-1e30;        // height of the ground it rests on; below everything if on none
};

/// Of a joint in the scene: it keeps the number of a bone in a byte and has room for 64, one of them the jaw (examples/world/Herd.h).
inline constexpr int kJoints=62;

namespace detail {
inline constexpr int kMesh=-9, kWeb=-8;      // as in CreatureSkin.h
using creature::Cone;
/// How far a place is from a cone with an oval section, below 0 inside. As creature::detail::toCone, but in the middle it is as deep as the oval is thin, whichever way one comes from there.
inline double toCone(const Cone& c, V p, double* along=nullptr) {
    const V ab=c.b-c.a, ap=p-c.a; const double l=std::max(dot(ab,ab),1e-18), t=std::clamp(dot(ap,ab)/l,0.,1.), r=mix(c.ra,c.rb,t); if (along) *along=t; const V off=ap-ab*t; const double d=len(off); if (std::fabs(c.flat-1)<.02) return d-r;
    const double y=dot(off,c.up), side=std::sqrt(std::max(0.,d*d-y*y)), q=std::hypot(side/r,y/(r*c.flat)); return q>1 ? (q-1)*d/q : q<1e-6 ? -r*std::min(1.,c.flat) : (q-1)*mix(r*std::min(1.,c.flat),d/q,q*q);
}


/// Bones that follow one another without a branch.
struct Chain { V from; double thick=.01, broad=.01, apart=0, melt=0, blend=0; std::vector<int> bones; int of=-1, at=-1; double join=.01; std::vector<double> way; double length=0; };      // broad: the larger half axis of its root, thick: across it; of: the chain it grows from; at: the bone there; way: metres from its root to every bone

inline double middle(const Bone& b) { return std::min(1.,b.flat)*.5*(b.ra+b.rb); }

inline std::vector<Chain> chains(const Form& f, std::vector<int>& chainOf) {
    const int n=int(f.bones.size()); std::vector<std::vector<int>> kids(std::size_t(n)+1); for (int i=0;i<n;++i) { const int p=f.bones[std::size_t(i)].parent; if (p>=i || p<-1) throw std::invalid_argument("a bone comes after the one it hangs on"); if (p<0 && i) throw std::invalid_argument("one bone has no parent, the first"); kids[std::size_t(p+1)].push_back(i); }
    std::vector<Chain> out; chainOf.assign(std::size_t(n),-1);
    for (int i=0;i<n;++i) { if (chainOf[std::size_t(i)]>=0) continue; Chain c; c.at=f.bones[std::size_t(i)].parent; c.of=c.at<0 ? -1 : chainOf[std::size_t(c.at)]; const int own=int(out.size());
        for (int b=i;b>=0;) { c.bones.push_back(b); chainOf[std::size_t(b)]=own; const Bone& q=f.bones[std::size_t(b)]; const V d=unit(q.b-q.a); int next=-1; double best=0;
            for (int k:kids[std::size_t(b)+1]) { const Bone& o=f.bones[std::size_t(k)]; const double turn=dot(d,unit(o.b-o.a)), like=std::min(o.ra,q.rb)/std::max({o.ra,q.rb,1e-9}); if (len(o.a-q.b)>.6*std::max(q.rb,o.ra) || turn<-.35 || like<.4) continue; const double s=like*(1.5+turn); if (s>best) { best=s; next=k; } } b=next; }
        double s=0; for (int b:c.bones) { c.way.push_back(s); s+=len(f.bones[std::size_t(b)].b-f.bones[std::size_t(b)].a); } c.length=s;
        if (c.of>=0) { const Bone &r=f.bones[std::size_t(i)], &p=f.bones[std::size_t(c.at)]; c.join=1.25*std::min(r.ra*std::min(1.,r.flat),.9*std::max(p.ra,p.rb)); } out.push_back(std::move(c)); }
    return out;
}

/// The whole body as one distance.
class Flesh {
public:
    struct Piece { Cone cone; double small=0, melt=0, reach=0; V mid; int chain=0, bone=0; };      // small: the least half width, what the mesh has to follow; melt: over how much it goes into those of its own chain
    std::vector<Piece> pieces; std::vector<Chain> chain; std::vector<int> chainOf; std::vector<int> all; double melt=0, least=1e9, wide_=0;

    explicit Flesh(const Form& f) {
        chain=chains(f,chainOf); if (chain.size()>std::size_t(kChains)) throw std::invalid_argument("more limbs than a skin can hold"); const auto add=[&](V a, V b, double ra, double rb, double flat, V up, int bone, int own, double k) { Piece p; const double steep=.7*len(b-a); if (ra>rb) rb=std::max(rb,ra-steep); else ra=std::max(ra,rb-steep); p.cone.a=a; p.cone.b=b;      // a stump that tapers faster is no cone: its distance would jump
            p.cone.ra=ra; p.cone.rb=rb; p.cone.flat=flat; const V d=unit(b-a); V u=up-d*dot(up,d); if (len(u)<.1) u=std::fabs(d.z)<.9 ? V{0,0,1}-d*d.z : V{0,1,0}-d*d.y; p.cone.up=unit(u); p.cone.bone=bone; p.cone.chain=own; p.bone=bone; p.chain=own; p.small=std::max(1e-5,std::min(ra,rb)*.5+.5*std::max(ra,rb))*std::min(1.,flat); p.melt=k; p.mid=(a+b)*.5; p.reach=len(b-a)*.5+std::max(ra,rb)*std::max(1.,flat); pieces.push_back(p); };
        std::vector<std::vector<int>> of(chain.size()); for (int i=0;i<int(f.muscles.size());++i) { const auto& m=f.muscles[std::size_t(i)]; const int a=chainOf.at(std::size_t(m.from)), b=chainOf.at(std::size_t(m.to)); of[std::size_t(std::max(a,b))].push_back(i); }      // a muscle belongs to the limb it moves
        for (std::size_t c=0;c<chain.size();++c) {
            for (int i:chain[c].bones) { const Bone& b=f.bones[std::size_t(i)]; const double k=.55*std::min(b.ra,b.rb)*std::min(1.,b.flat); if (b.belly==1 && b.shaft==1 && b.knob==1 && b.end==1) { add(b.a,b.b,b.ra,b.rb,b.flat,b.up,i,int(c),k); continue; }
                const double at[4]{0,.32,.76,1}, by[4]{b.knob,b.belly,b.shaft,b.end}; for (int q=0;q<3;++q) add(mix(b.a,b.b,at[q]),mix(b.a,b.b,at[q+1]),mix(b.ra,b.rb,at[q])*by[q],mix(b.ra,b.rb,at[q+1])*by[q+1],b.flat,b.up,i,int(c),k*std::min(by[q],by[q+1])); }
            for (int i:of[c]) { const auto& m=f.muscles[std::size_t(i)]; const V d=m.b-m.a, p=m.a+d*.30, q=m.a+d*.62; const auto near=[&](V x) { const Bone &u=f.bones[std::size_t(m.from)], &w=f.bones[std::size_t(m.to)]; const auto far=[&](const Bone& b) { const V e=b.b-b.a; return len(x-b.a-e*std::clamp(dot(x-b.a,e)/std::max(dot(e,e),1e-12),0.,1.)); }; return far(u)<=far(w) ? m.from : m.to; };
                const double k=.55*m.r; add(m.a,p,m.r*.30,m.r*.92,1,{0,1,0},near(mix(m.a,p,.5)),int(c),k); add(p,q,m.r*.92,m.r*.86,1,{0,1,0},near(mix(p,q,.5)),int(c),k); add(q,m.b,m.r*.86,m.r*.24,1,{0,1,0},near(mix(q,m.b,.5)),int(c),k); } }
        for (auto& c:chain) { const Bone &r=f.bones[std::size_t(c.bones[0])]; c.from=r.a; c.thick=std::max(r.ra,1e-9); c.broad=c.thick*std::max(1.,r.flat); double w=0; for (int i:c.bones) w+=.5*(f.bones[std::size_t(i)].ra+f.bones[std::size_t(i)].rb)*std::min(1.,f.bones[std::size_t(i)].flat); c.apart=c.of>=0 && c.length<2.5*c.thick ? 0 : .34*w/double(c.bones.size()); c.melt=std::max(c.melt,c.of>=0 ? c.join : 0); if (c.of>=0) chain[std::size_t(c.of)].melt=std::max(chain[std::size_t(c.of)].melt,c.join); }      // a stump is a swelling and no limb
        for (const auto& c:chain) { wide_=std::max(wide_,c.apart); if (c.of>=0) melt=std::max(melt,c.join); } for (int i=0;i<int(pieces.size());++i) { all.push_back(i); { auto& c=chain[std::size_t(pieces[std::size_t(i)].chain)]; c.blend=std::max(c.blend,pieces[std::size_t(i)].melt); } melt=std::max(melt,pieces[std::size_t(i)].melt); least=std::min(least,pieces[std::size_t(i)].small); } parts();
        // A limb begins where it comes out of the other's flesh, not where its first joint lies in it.
        for (auto& c:chain) { if (c.of<0) continue; std::vector<int> under; for (int i:all) if (pieces[std::size_t(i)].chain==c.of) under.push_back(i); double gone=0; bool out=false; for (std::size_t j=0;j<c.bones.size() && !out;++j) { const Bone& b=f.bones[std::size_t(c.bones[j])]; const double l=len(b.b-b.a); for (int k=0;k<=8 && !out;++k) { const V x=mix(b.a,b.b,k/8.); double d=1e9; for (int i:under) d=std::min(d,toCone(pieces[std::size_t(i)].cone,x)); if (d>0 || gone+l*k/8>.6*c.length) { c.from=x; out=true; } } gone+=l; } }
    }
    static constexpr int kChains=256;
    static double blend(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return h*h*k*.25; }
    /// of: numbers of the pieces that may matter there, in the order of the list. Below 0 inside.
    double at(V p, const std::vector<int>& of) const { double f=body(p,of); if (ring.wide>0) f-=lips(p); for (const auto& q:sockets) { const V d=p-q.at; const double h=dot(d,q.out), in=std::min({q.wide*.92-len(d-q.out*h),h-q.wide*.28,q.wide*2.2-h}); if (in>f) f=in; } return f; }
    /// A round mouth in the skin: the ring of muscle stands up around it as lips, and the middle goes in. How much the skin rises there, metres.
    struct Ring { V at, out; double wide=0; } ring; std::vector<Ring> sockets;      // sockets: no skin goes across an eye, whatever limb or fold lies there; only what would hide it is taken away, for the faces of a hole behind the ball nobody would see
    double lips(V p) const { const V d=p-ring.at; const double up=dot(d,ring.out)/ring.wide; if (std::fabs(up)>1) return 0; const double r=len(d-ring.out*dot(d,ring.out))/ring.wide; if (r>.9) return 0; return ring.wide*(.13*std::exp(-std::pow((r-.36)/.14,2.))-.36*smooth(.24,.03,r))*smooth(1.,.6,std::fabs(up)); }
    double body(V p, const std::vector<int>& of) const {
        double own[kChains], sum[kChains]; int here[kChains], n=0;      // here: the chains that have a piece in the list
        const auto known=[&](int c) { for (int i=0;i<n;++i) if (here[i]==c) return true; return false; };
        for (int i:of) { const Piece& q=pieces[std::size_t(i)]; const int c=q.chain; if (!n || here[n-1]!=c) { here[n++]=c; own[c]=1e9; sum[c]=0; } double& o=own[c]; const V m=p-q.mid; const double far=o+q.reach+q.melt; if (o<1e8 && far>0 && dot(m,m)>=far*far) continue; const double d=toCone(q.cone,p); o=o>1e8 ? d : std::min(o,d)-blend(o,d,q.melt); }      // the pieces of a chain lie side by side in the list
        for (int i=0;i<n;++i) { const int c=here[i], up=chain[std::size_t(c)].of; if (up>=0 && std::fabs(own[c])<1e8 && known(up)) { const double b=blend(own[up],own[c],chain[std::size_t(c)].join); sum[up]+=b*b; } } double f=1e9, d1=1e8; for (int i=0;i<n;++i) { f=std::min(f,own[here[i]]-std::sqrt(sum[here[i]])); d1=std::min(d1,own[here[i]]); }      // limbs of one trunk melt into it, not into each other
        // Limbs stay apart however close they lie, or the skin would grow together there and tear in the first step: along the middle between two of them goes a slit,
        // but for the place where one leaves the other.
        if (f>4*melt) return f; int close[kChains], k=0; for (int i=0;i<n;++i) if (.5*(wide_-(own[here[i]]-d1))>f) close[k++]=here[i];
        for (int i=0;i<k;++i) for (int j=i+1;j<k;++j) { const int a=close[i], b=close[j]; const double off=own[a]+own[b]-2*d1; if (.5*(std::min(chain[std::size_t(a)].apart,chain[std::size_t(b)].apart)-off)>f) f=std::max(f,.5*(gap(p,a,b)-off)); } return f;
    }
    /// How wide the slit between two chains is there, metres; below 0 near the joint of one with the other, where there is none.
    double gap(V p, int a, int b) const { const auto &x=chain[std::size_t(a)], &y=chain[std::size_t(b)]; const std::size_t n=chain.size(); const auto far=[&](int c) { return len(p-chain[std::size_t(c)].from)/chain[std::size_t(c)].broad; }; const int u=part_[std::size_t(a)*n+std::size_t(b)], w=part_[std::size_t(b)*n+std::size_t(a)];
        const double q=u<0 && w<0 ? 1e9 : u<0 ? far(w)-2.6 : w<0 ? far(u)-2.6 : std::max(far(u),far(w))-1.4; return std::min(x.apart,y.apart)*std::min(1.,q/.8); }      // two limbs are one only where both begin: the end of one may lie at the root of the next
    /// Where the way of one chain leaves that of the other: a finger leaves the trunk where its arm does and not at the wrist, which may lie against the trunk.
    std::vector<int> part_; void parts() { const std::size_t n=chain.size(); part_.assign(n*n,-1); std::vector<char> up(n); for (std::size_t b=0;b<n;++b) { std::fill(up.begin(),up.end(),0); for (int c=int(b);c>=0;c=chain[std::size_t(c)].of) up[std::size_t(c)]=1; for (std::size_t a=0;a<n;++a) { int last=-1; for (int c=int(a);c>=0 && !up[std::size_t(c)];c=chain[std::size_t(c)].of) last=c; part_[a*n+b]=last; } } }
    double at(V p) const { return at(p,all); }
    V slope(V p, double e, const std::vector<int>& of) const { const V a{e,-e,-e}, b{-e,-e,e}, c{-e,e,-e}, d{e,e,e}; return unit(a*at(p+a,of)+b*at(p+b,of)+c*at(p+c,of)+d*at(p+d,of)); }
    V slope(V p, double e) const { return slope(p,e,all); }
    /// Those that can matter within `r` of a place.
    void near(V p, double r, const std::vector<int>& from, std::vector<int>& to) const {
        double d[1024], own[128], best=1e9; const std::size_t n=std::min<std::size_t>(from.size(),1024); for (std::size_t c=0;c<std::min<std::size_t>(chain.size(),128);++c) own[c]=1e9; for (std::size_t i=0;i<n;++i) { const auto& q=pieces[std::size_t(from[i])]; d[i]=toCone(q.cone,p); best=std::min(best,d[i]); if (q.chain<128) own[q.chain]=std::min(own[q.chain],d[i]); }
        to.clear(); for (std::size_t i=0;i<n;++i) { const auto& q=pieces[std::size_t(from[i])]; if (q.chain<128 && own[q.chain]<=best+4*r+std::max(chain[std::size_t(q.chain)].melt,chain[std::size_t(q.chain)].apart)*1.5 && d[i]<=own[q.chain]+4*r+chain[std::size_t(q.chain)].blend*2) to.push_back(from[i]); } }
    /// The nearest piece; share: how far along its cone.
    int nearest(V p, const std::vector<int>& of) const { double best=1e9; int own=0; for (int i:of) if (const double d=toCone(pieces[std::size_t(i)].cone,p);d<best) { best=d; own=i; } return own; }
    /// Moves a place onto the skin.
    V lay(V p, double e, int times, const std::vector<int>& of) const { for (int i=0;i<times;++i) { const double d=at(p,of); if (std::fabs(d)<e*.01) break; p=p-slope(p,e,of)*(d*.92); } return p; }
    V lay(V p, double e, int times=8) const { return lay(p,e,times,all); }
};

struct Mesh { std::vector<V> at, normal; std::vector<std::array<int,3>> faces; std::vector<int> piece; };
struct Focus { V at; double r=0, cell=0; };      // near an eye the mesh is finer than the head asks for

/// The surface as triangles: a tree of cubes, small where the body is thin, one point in every cube the skin goes through and one face on every edge it crosses.
/// Cubes of different size meet without a gap, because a face belongs to the smallest cube on its edge.
class Mesher {
public:
    /// all: the pieces to give a skin to, in their order; cell: of a cube against the half width of what goes through it; crowd: how much smaller where limbs nearly touch.
    Mesher(const Flesh& flesh, const std::vector<Focus>& focus, double cell, double crowd, const std::vector<int>& all) : f_(flesh), all_(all), focus_(focus), cell_(cell), crowd_(crowd) { for (const auto& p:flesh.pieces) round_=std::max(round_,.17*std::max(p.cone.ra,p.cone.rb)*std::min(1.,p.cone.flat)); }
    Mesh make() {
        V lo{1e9,1e9,1e9}, hi=lo*-1; for (const auto& p:f_.pieces) for (int k=0;k<2;++k) { const V x=k ? p.cone.b : p.cone.a; const double r=(k ? p.cone.rb : p.cone.ra)*std::max(1.,p.cone.flat)*1.35; lo={std::min(lo.x,x.x-r),std::min(lo.y,x.y-r),std::min(lo.z,x.z-r)}; hi={std::max(hi.x,x.x+r),std::max(hi.y,x.y+r),std::max(hi.z,x.z+r)}; }
        side_=std::max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z})*1.03; from_=(lo+hi)*.5-V{side_,side_,side_}*.5; unit_=side_/kSteps; Mesh m;
        for (int i=0;i<3;++i) { cubes_.clear(); lists_.clear(); points_.clear(); faces_.clear(); corner_.clear(); m={}; cubes_.push_back({}); cubes_[0].size=kSteps; build(0,all_,0); cube(0); m.faces=std::move(faces_); for (const auto& p:points_) m.at.push_back(p.sum*(1./p.n)); if (part(m)) break; sure_*=2; }      // a hole: some cube was left out too early
        const auto e=[&](std::size_t i) { return double(cubes_[std::size_t(points_[i].cube)].size)*unit_*.1; };
        std::vector<std::vector<int>> by(m.at.size()); for (const auto& t:m.faces) for (int k=0;k<3;++k) { by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+1)%3)]); by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+2)%3)]); }
        const auto of=[&](std::size_t i) -> const std::vector<int>& { return lists_[std::size_t(cubes_[std::size_t(points_[i].cube)].list)]; };
        std::vector<V> way(m.at.size()), to(m.at.size()); const auto down=[&](std::size_t i) { m.at[i]=m.at[i]-way[i]*std::clamp(f_.at(m.at[i],of(i)),-20*e(i),20*e(i)); };
        for (std::size_t i=0;i<m.at.size();++i) { way[i]=f_.slope(m.at[i],e(i)*2,of(i)); down(i); down(i); }
        for (int round=0;round<5;++round) { for (std::size_t i=0;i<m.at.size();++i) { V s; for (int k:by[i]) s=s+m.at[std::size_t(k)]; to[i]=by[i].empty() ? m.at[i] : mix(m.at[i],s*(1./double(by[i].size())),.6); if (round>2) continue; const V d=to[i]-m.at[i]; to[i]=m.at[i]+d-way[i]*(dot(d,way[i])*.9); } m.at.swap(to); if (round==2 || round==4) for (std::size_t i=0;i<m.at.size();++i) way[i]=f_.slope(m.at[i],e(i)*2,of(i)); for (std::size_t i=0;i<m.at.size();++i) down(i); }
        for (std::size_t i=0;i<m.at.size();++i) m.at[i]=f_.lay(m.at[i],e(i),2,of(i));
        for (int round=0;round<6;++round) { std::vector<char> bad(m.at.size(),0); bool any=false; for (const auto& t:m.faces) { const V &a=m.at[std::size_t(t[0])], &b=m.at[std::size_t(t[1])], &c=m.at[std::size_t(t[2])], n=cross(b-a,c-a); if (dot(n,way[std::size_t(t[0])]+way[std::size_t(t[1])]+way[std::size_t(t[2])])<=.2*len(n)) { any=true; for (int v:t) bad[std::size_t(v)]=1; } } if (!any) break; to=m.at; for (std::size_t i=0;i<m.at.size();++i) if (bad[i] && !by[i].empty()) { V s, n; for (int k:by[i]) { s=s+m.at[std::size_t(k)]; n=n+way[std::size_t(k)]; } to[i]=mix(m.at[i],s*(1./double(by[i].size())),.7); if (len(n)>1e-9) way[i]=unit(way[i]+n*(1./double(by[i].size()))); } m.at.swap(to); }      // in a tight crease a face may have turned over: there evenness goes before exactness
        for (std::size_t i=0;i<m.at.size();++i) { m.normal.push_back(way[i]); m.piece.push_back(f_.nearest(m.at[i],of(i))); }
        return m;
    }
private:
    static constexpr int kSteps=1<<12;
    struct Cube { int x=0, y=0, z=0, size=0, first=-1, list=-1, point=-1; };      // first: of its eight; list: of the pieces near it, -1: the skin does not come here
    struct Dot { V sum; int n=0, cube=0; };
    const Flesh& f_; const std::vector<int>& all_; const std::vector<Focus>& focus_; double cell_, crowd_, round_=0, side_=1, unit_=1, sure_=3; V from_; std::vector<Cube> cubes_; std::vector<std::vector<int>> lists_; std::vector<Dot> points_; std::vector<std::array<int,3>> faces_; std::unordered_map<std::uint64_t,float> corner_;      // round_: no cube of the skin is larger, so that the trunk stays round beside many thin limbs

    V place(int x, int y, int z) const { return from_+V{double(x),double(y),double(z)}*unit_; }
    void build(int c, const std::vector<int>& of, int depth) {
        const Cube q=cubes_[std::size_t(c)]; const double s=q.size*unit_, r=s*.8661; const V mid=place(q.x,q.y,q.z)+V{s,s,s}*.5; std::vector<int> own; f_.near(mid,r,of,own); const double d=f_.at(mid,own); if (std::fabs(d)>r*(depth<4 ? sure_*1.6 : sure_)) return;
        double want=side_*.045; int kin=-1; bool many=false;
        for (int i:own) { const auto& p=f_.pieces[std::size_t(i)]; const double x=toCone(p.cone,mid); if (x>r*1.1) continue; double t; toCone(p.cone,mid,&t); const double w=std::max(mix(p.cone.ra,p.cone.rb,t),.3*std::max(p.cone.ra,p.cone.rb))*std::min(1.,p.cone.flat); if (x>-w*1.05) want=std::min({want,w*cell_,round_}); if (std::fabs(x)>r) continue; if (kin<0) kin=p.chain; else if (kin!=p.chain && f_.chain[std::size_t(p.chain)].of!=kin && f_.chain[std::size_t(kin)].of!=p.chain) many=true; }
        for (const auto& e:focus_) if (len(mid-e.at)<e.r+r) want=std::min(want,e.cell); if (many) want*=crowd_;      // two limbs that nearly touch: a cube may not hold the skin of both
        if (kin>=0) { double near_[2]{1e9,1e9}; int who[2]{-1,-1}; for (int i:own) { const auto& p=f_.pieces[std::size_t(i)]; const double x=toCone(p.cone,mid); if (p.chain==who[0]) near_[0]=std::min(near_[0],x); else if (x<near_[0]) { near_[1]=near_[0]; who[1]=who[0]; near_[0]=x; who[0]=p.chain; } else if (x<near_[1]) { near_[1]=x; who[1]=p.chain; } } if (who[1]>=0 && near_[0]<r && near_[1]-near_[0]<2*r) if (const double g=f_.gap(mid,who[0],who[1]);g>0) want=std::min(want,std::max(g*.6,want*crowd_*.9)); }
        want=std::max(want,side_*.0011); if (s<=want*1.42 || q.size<=1) { cubes_[std::size_t(c)].list=int(lists_.size()); lists_.push_back(std::move(own)); return; }
        const int first=int(cubes_.size()), h=q.size/2; cubes_[std::size_t(c)].first=first; for (int k=0;k<8;++k) { Cube o; o.x=q.x+(k&1)*h; o.y=q.y+(k>>1&1)*h; o.z=q.z+(k>>2)*h; o.size=h; cubes_.push_back(o); } for (int k=0;k<8;++k) build(first+k,own,depth+1);
    }
    /// Where the skin of two places went through one cube they share its point: every one gets a point of its own, so that each edge has two faces.
    bool part(Mesh& m) {
        std::vector<std::pair<std::uint64_t,int>> edges; edges.reserve(m.faces.size()*3); for (std::size_t i=0;i<m.faces.size();++i) for (int k=0;k<3;++k) { const auto a=std::uint64_t(m.faces[i][std::size_t(k)]), b=std::uint64_t(m.faces[i][std::size_t((k+1)%3)]); edges.push_back({std::min(a,b)<<32|std::max(a,b),int(i*3)+k}); } std::sort(edges.begin(),edges.end());
        std::vector<int> over(m.faces.size()*3,-1); const auto tip=[&](int h) { return m.faces[std::size_t(h/3)][std::size_t((h%3+2)%3)]; };
        for (std::size_t i=0;i<edges.size();) { std::size_t j=i; while (j<edges.size() && edges[j].first==edges[i].first) ++j; if (j-i==2) { over[std::size_t(edges[i].second)]=edges[i+1].second; over[std::size_t(edges[i+1].second)]=edges[i].second; }
            else { const V a=m.at[std::size_t(edges[i].first>>32)], b=m.at[std::size_t(edges[i].first&0xffffffffu)], d=unit(b-a), x=unit(cross(std::fabs(d.y)<.9 ? V{0,1,0} : V{0,0,1},d)), y=cross(d,x); struct Leaf { double turn; int half; bool on; }; std::vector<Leaf> all; for (std::size_t k=i;k<j;++k) { const int h=edges[k].second; const V o=m.at[std::size_t(tip(h))]-a; all.push_back({std::atan2(dot(o,y),dot(o,x)),h,std::uint64_t(m.faces[std::size_t(h/3)][std::size_t(h%3)])==(edges[i].first>>32)}); }
                for (auto& l:all) if (l.on && over[std::size_t(l.half)]<0) { double best=1e9; int own=-1; for (const auto& o:all) if (!o.on && over[std::size_t(o.half)]<0) { double q=l.turn-o.turn; if (q<=0) q+=2*kPi; if (q<best) { best=q; own=o.half; } } if (own>=0) { over[std::size_t(l.half)]=own; over[std::size_t(own)]=l.half; } } } i=j; }
        std::vector<int> of(m.faces.size()*3,-1); std::vector<char> had(m.at.size(),0); for (std::size_t s=0;s<of.size();++s) { if (of[s]>=0) continue; const int v=m.faces[s/3][s%3]; int own=v; if (had[std::size_t(v)]) { own=int(m.at.size()); m.at.push_back(m.at[std::size_t(v)]); points_.push_back(points_[std::size_t(v)]); } else had[std::size_t(v)]=1; std::vector<int> go{int(s)};
            while (!go.empty()) { const int h=go.back(); go.pop_back(); if (of[std::size_t(h)]>=0) continue; of[std::size_t(h)]=own; const int f=h/3*3; if (const int o=over[std::size_t(h)];o>=0) go.push_back(o/3*3+(o%3+1)%3); if (const int o=over[std::size_t(f+(h%3+2)%3)];o>=0) go.push_back(o); } }
        for (std::size_t s=0;s<of.size();++s) m.faces[s/3][s%3]=of[s]; return std::find(over.begin(),over.end(),-1)==over.end();
    }
    bool leaf(int c) const { return cubes_[std::size_t(c)].first<0; }
    int kid(int c, int d, int a, int b, int w) const { return leaf(c) ? c : cubes_[std::size_t(c)].first+(a<<d)+(b<<((d+1)%3))+(w<<((d+2)%3)); }      // a: which half along d, b and w: along the next two
    void cube(int c) {
        if (leaf(c)) return; const int f=cubes_[std::size_t(c)].first; for (int k=0;k<8;++k) cube(f+k);
        for (int d=0;d<3;++d) { for (int k=0;k<4;++k) wall(kid(c,d,0,k&1,k>>1),kid(c,d,1,k&1,k>>1),d); for (int t=0;t<2;++t) edge({kid(c,d,t,0,0),kid(c,d,t,1,0),kid(c,d,t,0,1),kid(c,d,t,1,1)},d); }
    }
    bool empty(int c) const { return leaf(c) && cubes_[std::size_t(c)].list<0; }
    void wall(int a, int b, int d) {
        if ((leaf(a) && leaf(b)) || empty(a) || empty(b)) return; for (int k=0;k<4;++k) wall(kid(a,d,1,k&1,k>>1),kid(b,d,0,k&1,k>>1),d);
        for (int turn=1;turn<3;++turn) { const int e=(d+turn)%3; for (int t=0;t<2;++t) { std::array<int,4> n; for (int k=0;k<4;++k) { const int u=k&1, w=k>>1, s=turn==2 ? u : w, o=turn==2 ? w : u;      // of the edge e the next two axes are e+1 and e+2; d is one of them
                    const int c=s ? b : a; if (leaf(c)) { n[std::size_t(k)]=c; continue; } int bit[3]; bit[e]=t; bit[d]=1-s; bit[3-e-d]=o; n[std::size_t(k)]=cubes_[std::size_t(c)].first+bit[0]+2*bit[1]+4*bit[2]; } edge(n,e); } }
    }
    void edge(std::array<int,4> n, int d) {
        for (int c:n) if (empty(c)) return;
        if (!leaf(n[0]) || !leaf(n[1]) || !leaf(n[2]) || !leaf(n[3])) { for (int t=0;t<2;++t) { std::array<int,4> m; for (int k=0;k<4;++k) m[std::size_t(k)]=kid(n[std::size_t(k)],d,t,1-(k&1),1-(k>>1)); edge(m,d); } return; }
        int s=0; for (int k=1;k<4;++k) if (cubes_[std::size_t(n[std::size_t(k)])].size<cubes_[std::size_t(n[std::size_t(s)])].size) s=k; const Cube& q=cubes_[std::size_t(n[std::size_t(s)])]; int a[3]{q.x,q.y,q.z}; if (!(s&1)) a[(d+1)%3]+=q.size; if (!(s>>1)) a[(d+2)%3]+=q.size; int b[3]{a[0],a[1],a[2]}; b[d]+=q.size;
        const auto& of=lists_[std::size_t(q.list)]; const double u=value(a,of), w=value(b,of); if ((u<0)==(w<0)) return; const V x=mix(place(a[0],a[1],a[2]),place(b[0],b[1],b[2]),u/(u-w)); int p[4]; for (int k=0;k<4;++k) { Cube& c=cubes_[std::size_t(n[std::size_t(k)])]; if (c.point<0) { c.point=int(points_.size()); points_.push_back({{},0,n[std::size_t(k)]}); } p[k]=c.point; }
        for (int k=0;k<4;++k) { bool had=false; for (int j=0;j<k;++j) had|=p[j]==p[k]; if (!had) { auto& o=points_[std::size_t(p[k])]; o.sum=o.sum+x; ++o.n; } }
        const auto face=[&](int i, int j, int k) { if (i==j || j==k || i==k) return; if (u<0) faces_.push_back({i,j,k}); else faces_.push_back({i,k,j}); }; face(p[0],p[1],p[3]); face(p[0],p[3],p[2]);
    }
    double value(const int* a, const std::vector<int>& of) { const auto key=std::uint64_t(a[0])<<42|std::uint64_t(a[1])<<21|std::uint64_t(a[2]); const auto [i,fresh]=corner_.try_emplace(key,0.f); if (fresh) { double v=f_.at(place(a[0],a[1],a[2]),of); if (std::fabs(v)<1e-9) v=1e-9; i->second=float(v); } return i->second; }
};

/// Limbs that lie on one another at rest, closer than any mesh can follow, come out of it with one skin. Here it is cut between them, and each side is closed for itself,
/// so that they part when they move. How many faces were cut.
inline constexpr int kChip=24;      // faces: what is cut off and smaller than this is a splinter
inline int sever(Mesh& m, const Flesh& flesh) {
    const auto chain=[&](int v) { const auto& p=flesh.pieces[std::size_t(m.piece[std::size_t(v)])]; return flesh.chainOf[std::size_t(p.bone)]==p.chain ? p.chain : -1; };      // a muscle that goes from one to the other holds them together
    std::vector<char> whole(flesh.chain.size(),0);      // chains that would come off their parent
    const auto strange=[&](int a, int b) { const int x=chain(a), y=chain(b); if (x==y || x<0 || y<0 || (whole[std::size_t(x)] && flesh.chain[std::size_t(x)].of==y) || (whole[std::size_t(y)] && flesh.chain[std::size_t(y)].of==x)) return false; const double least=std::min(flesh.chain[std::size_t(x)].apart,flesh.chain[std::size_t(y)].apart); return least>0 && flesh.gap((m.at[std::size_t(a)]+m.at[std::size_t(b)])*.5,x,y)>.5*least; };
    // Nothing may come off: a finger that lies along the hand is cut from its neighbours, and stays with the hand.
    std::vector<int> set(m.at.size()); const auto head=[&](int i) { while (set[std::size_t(i)]!=i) i=set[std::size_t(i)]=set[std::size_t(set[std::size_t(i)])]; return i; }; std::vector<char> gone(m.faces.size(),0); int cut=0;
    for (int round=0;round<6;++round) {
        cut=0; for (std::size_t i=0;i<set.size();++i) set[i]=int(i); for (std::size_t f=0;f<m.faces.size();++f) { const auto& t=m.faces[f]; gone[f]=strange(t[0],t[1]) || strange(t[1],t[2]) || strange(t[2],t[0]); if (gone[f]) { ++cut; continue; } set[std::size_t(head(t[0]))]=head(t[1]); set[std::size_t(head(t[1]))]=head(t[2]); } if (!cut) return 0;
        std::map<int,std::map<int,int>> count; std::map<int,int> size; for (std::size_t f=0;f<m.faces.size();++f) if (!gone[f]) { const int c=head(m.faces[f][0]); ++size[c]; ++count[c][flesh.pieces[std::size_t(m.piece[std::size_t(m.faces[f][0])])].chain]; } int main=-1; for (const auto& [c,n]:size) if (main<0 || n>size[main]) main=c;
        bool again=false; for (const auto& [c,n]:size) { if (c==main) continue; if (n<kChip) { for (std::size_t f=0;f<m.faces.size();++f) if (!gone[f] && head(m.faces[f][0])==c) gone[f]=2; continue; } int own=-1, most=0; for (const auto& [q,k]:count[c]) if (k>most) { most=k; own=q; } while (own>=0 && whole[std::size_t(own)]) own=flesh.chain[std::size_t(own)].of; if (own>=0 && flesh.chain[std::size_t(own)].of>=0) { whole[std::size_t(own)]=1; again=true; } }
        if (!again) break; }
    { std::size_t k=0; for (std::size_t f=0;f<m.faces.size();++f) if (!gone[f]) m.faces[k++]=std::array<int,3>(m.faces[f]); m.faces.resize(k); }
    const auto name=[](int a, int b) { return std::uint64_t(std::uint32_t(a))<<32|std::uint32_t(b); }; std::unordered_map<std::uint64_t,int> half; half.reserve(m.faces.size()*4); for (std::size_t f=0;f<m.faces.size();++f) for (int k=0;k<3;++k) half[name(m.faces[f][std::size_t(k)],m.faces[f][std::size_t((k+1)%3)])]=int(f*3)+k;
    // A point at which two pieces of skin only touch becomes two.
    std::vector<int> up(m.faces.size()*3); for (std::size_t i=0;i<up.size();++i) up[i]=int(i); const auto top=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]=up[std::size_t(up[std::size_t(i)])]; return i; }; const auto next=[](int h) { return h/3*3+(h%3+1)%3; };
    for (const auto& [key,h]:half) { const auto o=half.find(key<<32|key>>32); if (o==half.end()) continue; up[std::size_t(top(h))]=top(next(o->second)); up[std::size_t(top(next(h)))]=top(o->second); }
    const std::size_t was_=m.at.size(); std::vector<int> as(up.size(),-1); std::vector<char> had(m.at.size(),0); for (std::size_t h=0;h<up.size();++h) { const int t=top(int(h)); int& v=as[std::size_t(t)]; if (v<0) { const int was=m.faces[h/3][h%3]; if (!had[std::size_t(was)]) { had[std::size_t(was)]=1; v=was; } else { v=int(m.at.size()); m.at.push_back(V(m.at[std::size_t(was)])); m.normal.push_back(V(m.normal[std::size_t(was)])); m.piece.push_back(int(m.piece[std::size_t(was)])); } } }
    for (std::size_t h=0;h<up.size();++h) m.faces[h/3][h%3]=as[std::size_t(top(int(h)))];
    { std::vector<V> to(m.at.size()); std::vector<int> n(m.at.size(),0); for (const auto& t:m.faces) { const V c=(m.at[std::size_t(t[0])]+m.at[std::size_t(t[1])]+m.at[std::size_t(t[2])])*(1/3.); for (int v:t) { to[std::size_t(v)]=to[std::size_t(v)]+c; ++n[std::size_t(v)]; } } for (std::size_t v=was_;v<m.at.size();++v) if (n[v]) m.at[v]=mix(m.at[v],to[v]*(1./n[v]),.2); }      // and they no longer lie on one another
    half.clear(); for (const auto& t:m.faces) for (int k=0;k<3;++k) half[name(t[std::size_t(k)],t[std::size_t((k+1)%3)])]=1; std::unordered_map<int,int> rim; for (const auto& t:m.faces) for (int k=0;k<3;++k) { const int a=t[std::size_t(k)], b=t[std::size_t((k+1)%3)]; if (!half.contains(name(b,a))) rim[a]=b; }
    std::vector<int> starts; for (const auto& [a,b]:rim) starts.push_back(a); std::sort(starts.begin(),starts.end());      // the same body, the same skin, whatever the order of the table
    for (int start:starts) { if (!rim.contains(start)) continue; std::vector<int> loop; for (int v=start;;) { const auto i=rim.find(v); if (i==rim.end()) break; loop.push_back(v); const int to=i->second; rim.erase(i); v=to; } const int n=int(loop.size()); if (n<3) continue;
        // Corner after corner is closed, the narrowest first, and last what would join two limbs: only at their root nothing else is left.
        std::vector<int> prev(static_cast<std::size_t>(n)), foll(static_cast<std::size_t>(n)), age(std::size_t(n),0); for (int i=0;i<n;++i) { prev[std::size_t(i)]=(i+n-1)%n; foll[std::size_t(i)]=(i+1)%n; } struct Corner { double cost; int at, age; bool operator<(const Corner& o) const { return cost!=o.cost ? cost>o.cost : at>o.at; } }; std::priority_queue<Corner> open;
        const auto push=[&](int i) { const int a=loop[std::size_t(prev[std::size_t(i)])], b=loop[std::size_t(foll[std::size_t(i)])]; double c=len(m.at[std::size_t(a)]-m.at[std::size_t(b)]); if (strange(a,b)) c=c*1e3+1; if (half.contains(name(a,b)) || half.contains(name(b,a))) c=c*1e3+1e3; open.push({c,i,++age[std::size_t(i)]}); }; for (int i=0;i<n;++i) push(i);
        for (int left=n;left>=3 && !open.empty();) { const Corner c=open.top(); open.pop(); const auto i=std::size_t(c.at); if (c.age!=age[i]) continue; const int p=prev[i], q=foll[i], a=loop[std::size_t(p)], b=loop[std::size_t(q)]; m.faces.push_back({b,loop[i],a}); half[name(a,b)]=1; age[i]=-1; foll[std::size_t(p)]=q; prev[std::size_t(q)]=p; if (--left<3) break; push(p); push(q); } }
    return cut;
}

/// Fewer faces on the same points: edges are drawn together where that moves the skin least (Garland and Heckbert 1997). Limbs stay whole, however thin.
inline std::vector<std::array<int,3>> fewer(const std::vector<V>& at, const std::vector<V>& normal, std::vector<std::array<int,3>> faces, int want) {
    struct Form10 { double a[10]{}; void add(V n, double d, double w) { const double v[4]{n.x,n.y,n.z,d}; int k=0; for (int i=0;i<4;++i) for (int j=i;j<4;++j) a[k++]+=w*v[i]*v[j]; } void add(const Form10& o) { for (int i=0;i<10;++i) a[i]+=o.a[i]; } double of(V p) const { return a[0]*p.x*p.x+2*a[1]*p.x*p.y+2*a[2]*p.x*p.z+2*a[3]*p.x+a[4]*p.y*p.y+2*a[5]*p.y*p.z+2*a[6]*p.y+a[7]*p.z*p.z+2*a[8]*p.z+a[9]; } };
    const std::size_t n=at.size(); std::vector<Form10> form(n); std::vector<std::vector<int>> of(n); std::vector<int> when(n,0); std::vector<char> gone(faces.size(),0); int left=int(faces.size());
    for (std::size_t i=0;i<faces.size();++i) { const auto& t=faces[i]; const V c=cross(at[std::size_t(t[1])]-at[std::size_t(t[0])],at[std::size_t(t[2])]-at[std::size_t(t[0])]); const double area=len(c); for (int v:t) of[std::size_t(v)].push_back(int(i)); if (area<=0) continue; const V u=c*(1/area); for (int v:t) form[std::size_t(v)].add(u,-dot(u,at[std::size_t(t[0])]),area); }
    struct Try { double cost; int from, to, a, b; bool operator<(const Try& o) const { return cost!=o.cost ? cost>o.cost : from!=o.from ? from>o.from : to>o.to; } }; std::priority_queue<Try> line;
    const auto offer=[&](int a, int b) { for (int k=0;k<2;++k) { const int x=k ? b : a, y=k ? a : b; Form10 q=form[std::size_t(x)]; q.add(form[std::size_t(y)]); const V d=at[std::size_t(x)]-at[std::size_t(y)]; line.push({std::max(0.,q.of(at[std::size_t(y)]))+1e-3*dot(d,d)*dot(d,d),x,y,when[std::size_t(x)],when[std::size_t(y)]}); } };
    for (const auto& t:faces) for (int k=0;k<3;++k) if (t[std::size_t(k)]<t[std::size_t((k+1)%3)]) offer(t[std::size_t(k)],t[std::size_t((k+1)%3)]);
    std::vector<int> x, y; const auto round=[&](int v, std::vector<int>& o) { o.clear(); for (int f:of[std::size_t(v)]) if (!gone[std::size_t(f)]) for (int w:faces[std::size_t(f)]) if (w!=v && std::find(o.begin(),o.end(),w)==o.end()) o.push_back(w); };
    while (left>want && !line.empty()) { const Try q=line.top(); line.pop(); if (when[std::size_t(q.from)]!=q.a || when[std::size_t(q.to)]!=q.b) continue; round(q.from,x); round(q.to,y); if (std::find(x.begin(),x.end(),q.to)==x.end()) continue; int both=0; for (int v:x) both+=std::find(y.begin(),y.end(),v)!=y.end(); if (both!=2 || y.size()<=3 || x.size()<3) continue; bool bad=false;
        for (int f:of[std::size_t(q.from)]) { if (gone[std::size_t(f)]) continue; auto t=faces[std::size_t(f)]; if (std::find(t.begin(),t.end(),q.to)!=t.end()) continue; const auto turn=[&] { return cross(at[std::size_t(t[1])]-at[std::size_t(t[0])],at[std::size_t(t[2])]-at[std::size_t(t[0])]); }; const V was=turn(); for (int& v:t) if (v==q.from) v=q.to; const V now=turn(); const auto out=[&](V n) { return dot(n,normal[std::size_t(t[0])]+normal[std::size_t(t[1])]+normal[std::size_t(t[2])]); }; if (dot(was,now)<=.15*len(was)*len(now) || (out(now)<=.3*len(now) && out(was)>0)) { bad=true; break; } } if (bad) continue;
        for (int f:of[std::size_t(q.from)]) { if (gone[std::size_t(f)]) continue; auto& t=faces[std::size_t(f)]; if (std::find(t.begin(),t.end(),q.to)!=t.end()) { gone[std::size_t(f)]=1; --left; continue; } for (int& v:t) if (v==q.from) v=q.to; of[std::size_t(q.to)].push_back(f); }
        form[std::size_t(q.to)].add(form[std::size_t(q.from)]); when[std::size_t(q.from)]=-1; of[std::size_t(q.from)].clear(); ++when[std::size_t(q.to)]; std::erase_if(of[std::size_t(q.to)],[&](int f) { return gone[std::size_t(f)]!=0; }); round(q.to,y); for (int v:y) offer(q.to,v); }
    std::vector<std::array<int,3>> out; for (std::size_t i=0;i<faces.size();++i) if (!gone[i]) out.push_back(faces[i]); return out;
}

/// Where a piece of skin lies in the pictures. A chain has a sheet of its own, unrolled round its bones, and a round lid over each free end.
/// Which of a pair of limbs it is does not matter to the picture: the two share it, mirrored.
struct Chart { int chain=0, kind=0, like=-1; double long_=0, round=0, s0=1e9, s1=-1e9, wide=1; double x=0, y=0, w=0, h=0; };      // kind: 0 round the bones, 1 the far end, 2 the near end, 3 a patch of skin that would lie on another in the picture, seen from in front; like: the one whose place it shares; s0, s1: from where to where along the chain, metres; wide: turns round it, a little over 1 where faces go over the seam
struct Spot { double s=0, c=1, z=0; };      // metres along, and the angle as its cosine and sine; on a lid two metres across
/// A corner of the mesh: a point of the skin in one chart.
struct Corner { int point=0, chart=0; double s=0, turn=0; };
struct Cut { std::vector<Corner> corners; std::vector<std::array<int,3>> faces; };      // one copy of the mesh

/// The way of a chain and the axes to unroll it by.
struct Run {
    std::vector<V> a, along, up, side; std::vector<double> way, long_; double first=1, last=1; bool free=false;
    Run(const Form& f, const Chain& c) {
        free=c.of<0; V u; for (std::size_t i=0;i<c.bones.size();++i) { const Bone& b=f.bones[std::size_t(c.bones[i])]; const V d=unit(b.b-b.a); if (!i) u=std::fabs(d.y)<.8 ? V{0,1,0} : V{0,0,1}; else if (const V x=cross(along.back(),d);len(x)>1e-9) { const Q q=creature::between(along.back(),d); const V w{q.x,q.y,q.z}; u=u+cross(w,cross(w,u)+u*q.w)*2; } u=unit(u-d*dot(u,d)); a.push_back(b.a); along.push_back(d); up.push_back(u); side.push_back(cross(d,u)*(f.bones[std::size_t(c.bones[0])].a.x<-1e-6 ? -1. : 1.)); way.push_back(c.way[i]); long_.push_back(len(b.b-b.a)); if (!i) first=end[0]=b.ra; last=end[1]=b.rb; for (int e:{0,1}) if (const double x=e ? b.rb : b.ra;x>R) { R=x; heart=e ? b.b : b.a; at_=way.back()+(e ? long_.back() : 0); } }
        const double all=way.back()+long_.back(); const auto along_=[&](double w) { std::size_t i=a.size()-1; while (i && way[i]>w) --i; return a[i]+along[i]*std::clamp(w-way[i],0.,long_[i]); };
        for (int far:{0,1}) if ((far ? all-at_ : at_)<.8*R) { V d=heart-along_(std::clamp(at_+(far ? -R : R),0.,all)); if (len(d)<.05*R) d=far ? along.back() : along[0]*-1.; round[far]=true; pole[far]=unit(d); } }
    /// The fattest place of a chain is a ball: near an end the skin over it is a half of that ball and no tube.
    V heart, pole[2]; double end[2]{0,0}, R=0, at_=0; bool round[2]{false,false};
    bool half(V p, bool far) const { return round[far] && len(p-heart)<1.2*R && dot(p-heart,pole[far])>(round[!far] ? 0 : -.05*R); }
    /// high: how far over the round end a place is, radians, 1.57 at its middle; below 0 over the near end.
    Spot at(V p, double& high, int* bone=nullptr) const {
        // Round a bend every bone has its say by how near it is: outside, where the nearest place on the bones stands still, the picture goes on evenly.
        double all=0, s=0, c=0, z=0, best=1e18; high=0; for (std::size_t i=0;i<a.size();++i) { const V q=p-a[i]; const double t=dot(q,along[i]), k=std::clamp(t,0.,long_[i]); const V off=q-along[i]*t; const double y=dot(off,up[i]), x=dot(off,side[i]), r=std::max(std::hypot(y,x),1e-9), d2=r*r+(t-k)*(t-k); double w=1/(d2*d2), at=std::clamp(t,-r,long_[i]+r), over=0;
            if (i+1==a.size() && t>long_[i]) { over=std::atan2(t-long_[i],r); at=long_[i]+std::hypot(t-long_[i],r)*over; } else if (!i && t<0) { over=std::atan2(t,r); at=std::hypot(t,r)*over; } if (d2<best) { best=d2; high=over; if (bone) *bone=int(i); } if (all>0 && w<all*1e-3) continue; if (w>all*1e3) { all=s=c=z=0; } all+=w; s+=w*(way[i]+at); c+=w*y/r; z+=w*x/r; }
        const double l=std::max(std::hypot(c,z),1e-12); return {s/all,c/l,z/l}; }
    /// How freely the picture may give way there: at a joint fully, in the middle of a long bone hardly.
    double bend(V p) const { double q=1e9; for (std::size_t i=0;i<a.size();++i) q=std::min(q,len(p-a[i])/std::max(first,1e-9)); (void)long_; return mix(.8,.06,smooth(1.2,2.6,q)); }
    Spot lid(V p, bool far) const { if (round[far]) { const V d=pole[far], o=unit(p-heart), y=unit((std::fabs(d.y)<.8 ? V{0,1,0} : V{0,0,1})-d*(std::fabs(d.y)<.8 ? d.y : d.z)), x=cross(d,y); const double h=std::clamp(dot(o,d),-1.,1.), w=std::acos(h)*R/std::max(std::sqrt(1-h*h),1e-6); return {dot(o,y)*w,dot(o,x)*w,0}; }
        const std::size_t i=far ? a.size()-1 : 0; const V off=p-a[i]-along[i]*(far ? long_[i] : 0); return {dot(off,up[i]),dot(off,side[i]),0}; }
};

/// Gives every face a chart and every point its place in it; the same for the coarse copies, whose points are those of the fine one.
class Atlas {
public:
    std::vector<Chart> charts;
    Atlas(const Form& f, const Flesh& flesh, const Mesh& m) : m_(m) {
        for (std::size_t c=0;c<flesh.chain.size();++c) {      // where it grows much thinner or thicker, a neck after a chest, it goes on in a sheet of its own, or half of the picture would be spent on the neck
            runs_.emplace_back(f,flesh.chain[c]); start_.push_back(int(charts.size())); part_.push_back({}); const auto add=[&](int kind) { Chart q; q.chain=int(c); q.kind=kind; charts.push_back(q); }; add(0); double sum=0, long_=0; int n=0; for (int i:flesh.chain[c].bones) { const Bone& b=f.bones[std::size_t(i)]; const double r=.5*(b.ra+b.rb), l=len(b.b-b.a); if (long_>0 && std::fabs(std::log(r*long_/std::max(sum,1e-12)))>.5 && long_>1.5*r) { add(0); ++n; sum=long_=0; } sum+=r*l; long_+=l; part_.back().push_back(n); } add(1); add(2); }
        for (std::size_t c=0;c<runs_.size();++c) for (std::size_t o=0;o<c;++o) { const auto &x=runs_[c], &y=runs_[o]; if (x.a.size()!=y.a.size() || std::fabs(x.a[0].x)<1e-6 || charts[std::size_t(start_[o])].like>=0) continue; bool same=true; for (std::size_t i=0;i<x.a.size() && same;++i) same=len(x.a[i]-V{-y.a[i].x,y.a[i].y,y.a[i].z})<1e-3*x.long_[i]+1e-6 && std::fabs(x.long_[i]-y.long_[i])<1e-3*x.long_[i]; if (same && part_[c]==part_[o]) { for (int k=0;k<part_[c].back()+3;++k) charts[std::size_t(start_[c]+k)].like=start_[o]+k; break; } }
        const std::size_t n=m.at.size(); own_.resize(n); for (std::size_t i=0;i<n;++i) { const int c=flesh.pieces[std::size_t(m.piece[i])].chain; double top=-1e9; for (int q=c, step=0;q>=0 && step<3;q=flesh.chain[std::size_t(q)].of, ++step) {      // the sheet the skin lies flattest on: its own chain's, or above the first joint of a limb that of the trunk
                double high; int b=0; const Run& r=runs_[std::size_t(q)]; r.at(m.at[i],high,&b); const auto& p=part_[std::size_t(q)]; const V d=r.along[std::size_t(b)]; const double lies=dot(m.normal[i],d), round=std::sqrt(std::max(0.,1-lies*lies))*(dot(m.normal[i],m.at[i]-r.a[std::size_t(b)]-d*dot(m.at[i]-r.a[std::size_t(b)],d))<0 ? -1 : 1); const auto say=[&](double much, int k) { much-=step*.45; if (much>top) { top=much; own_[i]=start_[std::size_t(q)]+k; } };
                say(round+.15-(high<-.2 && !r.free ? 1.2*smooth(.2,.6,-high) : 0),p[std::size_t(b)]);
                // The end of an egg lies round its bones and not beyond them, but it faces along them all the same.
                const auto faces=[&](bool far) { const std::size_t e=far ? r.a.size()-1 : 0; const V D=r.along[e]*(far ? 1. : -1.), o=m.at[i]-r.a[e]-r.along[e]*(far ? r.long_[e] : 0.); const double t=dot(o,D), wide=len(o-D*t), to=dot(m.normal[i],D); return wide<3*(r.free ? r.R : r.end[far]) && t>-std::min(1.2*wide,.5*(r.way.back()+r.long_.back())) && to>.7 ? to : -1.; };      // skin at the root of a bent limb may face the way its foot points and is no end of it for that
                const double tip=std::max(faces(true),high>.35 ? lies : -1.), butt=r.free || step ? std::max(faces(false),high<-.35 ? -lies : -1.) : -1; for (int far:{0,1}) if ((r.free || (far && !step)) && r.half(m.at[i],far!=0)) say(1.2,p.back()+(far ? 1 : 2)); if (tip>-1) say(tip,p.back()+1); if (butt>-1) say(butt,p.back()+2); } }
        // Single faces go with those round them.
        { std::vector<std::vector<int>> by(n); for (const auto& t:m.faces) for (int k=0;k<3;++k) by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+1)%3)]); std::vector<int> to=own_; for (int round=0;round<4;++round) { for (std::size_t i=0;i<n;++i) { int most=0, who=own_[i], same=0; for (int v:by[i]) same+=own_[std::size_t(v)]==own_[i]; for (int v:by[i]) { int k=0; for (int w:by[i]) k+=own_[std::size_t(w)]==own_[std::size_t(v)]; if (k>most) { most=k; who=own_[std::size_t(v)]; } } to[i]=most>same+1 ? who : own_[i]; } own_.swap(to); } }
        // Where the bones bend the nearest one changes at once; evened out along the skin the picture bends with it.
        std::vector<std::vector<int>> in(charts.size()); for (const auto& t:m.faces) { const int c=chart(t); if (charts[std::size_t(c)].kind==0) for (int v:t) in[std::size_t(c)].push_back(v); } std::vector<std::vector<int>> by(n); for (const auto& t:m.faces) for (int k=0;k<3;++k) by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+1)%3)]);
        std::vector<int> mark(n,-1); for (std::size_t c=0;c<in.size();++c) { auto& v=in[c]; std::sort(v.begin(),v.end()); v.erase(std::unique(v.begin(),v.end()),v.end()); if (v.empty()) continue; std::vector<Spot> now, next; for (std::size_t i=0;i<v.size();++i) { mark[std::size_t(v[i])]=int(i); now.push_back(fresh(int(c),v[i])); } next=now;
            std::vector<float> much; for (int i:v) much.push_back(float(runs_[std::size_t(charts[c].chain)].bend(m.at[std::size_t(i)])));
            for (int round=0;round<40;++round) { for (std::size_t i=0;i<v.size();++i) { Spot s; int k=0; for (int w:by[std::size_t(v[i])]) if (const int q=mark[std::size_t(w)];q>=0) { const auto& o=now[std::size_t(q)]; s.s+=o.s; s.c+=o.c; s.z+=o.z; ++k; } if (k<3) continue; s.c-=1; const double l=std::hypot(s.c,s.z); if (l<.3*k) continue; const Spot& o=now[i]; Spot& x=next[i]; const double e=much[i]; x.s=mix(o.s,s.s/k,e); x.c=o.c*(1-e)+s.c/l*e; x.z=o.z*(1-e)+s.z/l*e; const double g=std::max(std::hypot(x.c,x.z),1e-9); x.c/=g; x.z/=g; } now.swap(next); }
            for (std::size_t i=0;i<v.size();++i) { spot_.emplace(key(int(c),v[i]),now[i]); mark[std::size_t(v[i])]=-1; } }
        even(m); { std::vector<char> foot(f.bones.size(),0), keep(n,0); for (std::size_t b=0;b<foot.size();++b) { const int up=f.bones[b].parent; foot[b]=f.bones[b].stands || (up>=0 && foot[std::size_t(up)]); } for (std::size_t i=0;i<n;++i) keep[i]=foot[std::size_t(flesh.pieces[std::size_t(m.piece[i])].bone)]; patches(m,keep); } way_.clear(); even(m);
    }
    /// Round a shoulder with folds the way out from the bones meets the skin more than once, and two places of the body would share one of the picture; and where it faces along the bones a wide piece of it gets hardly any. Such skin gets a patch of its own.
    void patches(const Mesh& m, const std::vector<char>& keep) {      // keep: feet, whose points the scene takes for the place they stand on (Tread.h), a seam's twice
        constexpr int side=256, most=12; const std::size_t n=m.at.size(); std::vector<std::vector<int>> by(n); for (const auto& t:m.faces) for (int k=0;k<3;++k) { by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+1)%3)]); by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+2)%3)]); }
        std::vector<double> area(m.faces.size()); double whole=0; for (std::size_t i=0;i<area.size();++i) { const auto& t=m.faces[i]; whole+=area[i]=.5*len(cross(m.at[std::size_t(t[1])]-m.at[std::size_t(t[0])],m.at[std::size_t(t[2])]-m.at[std::size_t(t[0])])); }
        for (int round=0;round<6;++round) {
            std::vector<std::vector<int>> of(charts.size()); for (std::size_t i=0;i<m.faces.size();++i) of[std::size_t(chart(m.faces[i]))].push_back(int(i)); std::vector<char> lost(n,0); bool any=false;
            for (std::size_t c=0;c<of.size();++c) {
                auto& own=of[c]; if (own.size()<8) continue; struct Flat { double x[3], y[3], turn; }; std::vector<Flat> flat(m.faces.size()>0 ? own.size() : 0); double x0=1e18, x1=-1e18, y0=1e18, y1=-1e18, sum=0;
                for (std::size_t i=0;i<own.size();++i) { Flat& q=flat[i]; for (int k=0;k<3;++k) { const Spot o=spot(int(c),m.faces[std::size_t(own[i])][std::size_t(k)]); q.x[k]=o.s; const double a=std::atan2(o.z,o.c)/(2*kPi); q.y[k]=charts[c].kind ? o.c : a-std::floor(a); }
                    if (!charts[c].kind) { const double top=std::max({q.y[0],q.y[1],q.y[2]}); for (double& y:q.y) if (y<top-.5) y+=1; } for (int k=0;k<3;++k) { x0=std::min(x0,q.x[k]); x1=std::max(x1,q.x[k]); y0=std::min(y0,q.y[k]); y1=std::max(y1,q.y[k]); }
                    q.turn=(q.x[1]-q.x[0])*(q.y[2]-q.y[0])-(q.x[2]-q.x[0])*(q.y[1]-q.y[0]); sum+=q.turn>0 ? area[std::size_t(own[i])] : -area[std::size_t(own[i])]; }
                const double kx=side/std::max(x1-x0,1e-12), ky=side/std::max(y1-y0,1e-12); std::vector<int> order(own.size()), cell(std::size_t(side)*side,-1); for (std::size_t i=0;i<order.size();++i) order[i]=int(i);
                const auto back=[&](int i) { return (flat[std::size_t(i)].turn>0)!=(sum>0); }; std::stable_sort(order.begin(),order.end(),[&](int a, int b) { return back(a)<back(b); });      // what lies the right way round comes first
                if (!charts[c].kind) { double all=0, got=0; for (std::size_t i=0;i<own.size();++i) { all+=area[std::size_t(own[i])]; got+=std::fabs(flat[i].turn); } for (std::size_t i=0;i<own.size();++i) if (std::fabs(flat[i].turn)*all<.15*area[std::size_t(own[i])]*got) for (int v:m.faces[std::size_t(own[i])]) { lost[std::size_t(v)]=1; any=true; } }
                const auto mid=[&](int i) { const auto& t=m.faces[std::size_t(own[std::size_t(i)])]; return (m.at[std::size_t(t[0])]+m.at[std::size_t(t[1])]+m.at[std::size_t(t[2])])*(1/3.); };
                for (int i:order) { const Flat& q=flat[std::size_t(i)]; const auto at=[&](double x, double y) { return std::size_t(std::clamp(int((y-y0)*ky),0,side-1))*side+std::size_t(std::clamp(int((x-x0)*kx),0,side-1)); };
                    const double wide=std::max({q.x[0],q.x[1],q.x[2]})-std::min({q.x[0],q.x[1],q.x[2]}), high=std::max({q.y[0],q.y[1],q.y[2]})-std::min({q.y[0],q.y[1],q.y[2]}); const int k=std::clamp(int(std::ceil(std::max(wide*kx,high*ky)*1.5)),1,48); const V here=mid(i); int met=0, seen=0;
                    for (int a=0;a<k;++a) for (int b=0;a+b<k;++b) { const double u=(a+1/3.)/k, v=(b+1/3.)/k, w=1-u-v; int& o=cell[at(q.x[0]*w+q.x[1]*u+q.x[2]*v,q.y[0]*w+q.y[1]*u+q.y[2]*v)]; ++seen; if (o<0) o=i; else if (o!=i && len(mid(o)-here)>2.5*(std::sqrt(area[std::size_t(own[std::size_t(o)])])+std::sqrt(area[std::size_t(own[std::size_t(i)])]))+.004*std::sqrt(whole)) ++met; }
                    if (met*2>seen) for (int v:m.faces[std::size_t(own[std::size_t(i)])]) { lost[std::size_t(v)]=1; any=true; } }
            }
            if (!any) break; { auto more=lost; for (std::size_t i=0;i<n;++i) if (lost[i]) for (int v:by[i]) more[std::size_t(v)]=1; lost.swap(more); for (std::size_t i=0;i<n;++i) if (keep[i]) lost[i]=0; }
            // Together as far as they are joined and look about the same way.
            std::vector<double> share(n,0); for (std::size_t i=0;i<area.size();++i) for (int v:m.faces[i]) share[std::size_t(v)]+=area[i]/3; bool made=false;
            for (int k=0;k<most;++k) {
                std::vector<int> best; double top=0; std::vector<char> had(n,0); for (std::size_t i=0;i<n;++i) { if (!lost[i] || had[i]) continue; std::vector<int> all{int(i)}; had[i]=1; double sum=0; for (std::size_t q=0;q<all.size();++q) { sum+=share[std::size_t(all[q])]; for (int v:by[std::size_t(all[q])]) if (lost[std::size_t(v)] && !had[std::size_t(v)] && own_[std::size_t(v)]>=0) { had[std::size_t(v)]=1; all.push_back(v); } } if (sum>top) { top=sum; best=std::move(all); } }
                if (best.empty() || top<2e-4*whole) break;
                // Grown from the place that looks most the way they all do, over all it can reach without lying on itself.
                V d; for (int v:best) d=d+m.normal[std::size_t(v)]*share[std::size_t(v)]; if (len(d)<.3*top) d=m.normal[std::size_t(best[0])]; d=unit(d); int seed=best[0]; for (int v:best) if (dot(m.normal[std::size_t(v)],d)>dot(m.normal[std::size_t(seed)],d)) seed=v; if (dot(m.normal[std::size_t(seed)],d)<.8) d=m.normal[std::size_t(seed)];
                const V ex=unit(cross(std::fabs(d.y)<.9 ? V{0,1,0} : V{0,0,1},d)), ey=cross(d,ex); const double step=std::sqrt(top/double(best.size()))*1.2; std::map<std::pair<int,int>,int> there; std::vector<int> in{seed}; std::vector<char> tried(n,0); tried[std::size_t(seed)]=1; V o; double w=0; std::vector<char> mine(n,0); for (int v:best) mine[std::size_t(v)]=1;
                const auto cell=[&](int v) { return std::pair{int(std::floor(dot(m.at[std::size_t(v)],ex)/step)),int(std::floor(dot(m.at[std::size_t(v)],ey)/step))}; }; there[cell(seed)]=seed;
                for (std::size_t q=0;q<in.size();++q) { o=o+m.at[std::size_t(in[q])]*share[std::size_t(in[q])]; w+=share[std::size_t(in[q])]; for (int v:by[std::size_t(in[q])]) { if (!mine[std::size_t(v)] || tried[std::size_t(v)]) continue; tried[std::size_t(v)]=1; if (dot(m.normal[std::size_t(v)],d)<.3) continue; const auto c=cell(v); bool free=true; for (int x=-1;x<=1 && free;++x) for (int y=-1;y<=1 && free;++y) if (const auto f=there.find({c.first+x,c.second+y});f!=there.end()) free=std::fabs(dot(m.at[std::size_t(f->second)]-m.at[std::size_t(v)],d))<step*6; if (!free) continue; there.try_emplace(c,v); in.push_back(v); } }
                if (in.empty()) break; Patch p; p.first=int(charts.size()); p.at=o*(1/std::max(w,1e-18)); p.x=ex; p.y=ey; Chart q; q.chain=charts[std::size_t(own_[std::size_t(in[0])])].chain; q.kind=3; charts.push_back(q); patch_.push_back(p); for (int v:in) { own_[std::size_t(v)]=p.first; lost[std::size_t(v)]=0; } made=true;
            }
            if (!made) break;
        }
    }
    /// On a round body the skin runs further than the bones under it, and the picture would be drawn out there: along its sheet it goes by the length of the skin.
    void even(const Mesh& m) {
        constexpr int bins=48; std::vector<double> lo(charts.size(),1e18), hi(charts.size(),-1e18); std::vector<int> of; for (const auto& t:m.faces) { const int c=chart(t); const auto& q=charts[std::size_t(c)]; of.push_back(q.kind ? -1 : q.like>=0 ? q.like : c); if (!q.kind) for (int v:t) { const double s=spot(c,v).s; const auto k=std::size_t(of.back()); lo[k]=std::min(lo[k],s); hi[k]=std::max(hi[k],s); } }
        std::vector<std::vector<double>> area(charts.size(),std::vector<double>(bins,0)), rise=area; for (std::size_t f=0;f<of.size();++f) { if (of[f]<0) continue; const auto k=std::size_t(of[f]); if (hi[k]-lo[k]<1e-9) continue; const auto& t=m.faces[f]; const int c=chart(t); double s[3]; for (int i=0;i<3;++i) s[i]=spot(c,t[std::size_t(i)]).s;
            const V a=m.at[std::size_t(t[1])]-m.at[std::size_t(t[0])], b=m.at[std::size_t(t[2])]-m.at[std::size_t(t[0])], n=cross(a,b); const double w=len(n); if (w<1e-18) continue; const V u=n*(1/w), g=(cross(b,u)*(s[1]-s[0])+cross(u,a)*(s[2]-s[0]))*(1/w); const auto at=std::size_t(std::clamp(int(((s[0]+s[1]+s[2])/3-lo[k])/(hi[k]-lo[k])*bins),0,bins-1)); area[k][at]+=w; rise[k][at]+=w*std::min(len(g),2.); }
        std::vector<std::vector<double>> way(charts.size()); for (std::size_t k=0;k<charts.size();++k) { if (hi[k]-lo[k]<1e-9) continue; auto& o=way[k]; const double step=(hi[k]-lo[k])/bins; std::vector<double> far(bins,1); for (int i=0;i<bins;++i) { double a=0, g=0; for (int j=std::max(0,i-2);j<=std::min(bins-1,i+2);++j) { a+=area[k][std::size_t(j)]; g+=rise[k][std::size_t(j)]; } far[std::size_t(i)]=a>0 ? std::clamp(a/std::max(g,1e-18),.6,8.) : 1; } o.push_back(lo[k]); for (int i=0;i<bins;++i) o.push_back(o.back()+far[std::size_t(i)]*step); }
        lo_=std::move(lo); hi_=std::move(hi); way_=std::move(way);
    }
    Cut cut(const std::vector<std::array<int,3>>& faces) {
        Cut o; std::unordered_map<std::uint64_t,int> had; for (const auto& t:faces) { const int c=chart(t); Chart& q=charts[std::size_t(c)]; Corner k[3]; for (int i=0;i<3;++i) { const Spot s=spot(c,t[std::size_t(i)]); k[i].point=t[std::size_t(i)]; k[i].chart=c; if (q.kind) { k[i].s=s.s; k[i].turn=s.c; } else { k[i].s=s.s; const double a=std::atan2(s.z,s.c)/(2*kPi); k[i].turn=a-std::floor(a); } }
            if (!q.kind) { const double most=std::max({k[0].turn,k[1].turn,k[2].turn}); for (auto& x:k) if (x.turn<most-.5) x.turn+=1; }
            std::array<int,3> f{}; for (int i=0;i<3;++i) { const auto id=key(c,k[i].point)*2+(!q.kind && k[i].turn>=1 ? 1u : 0u); const auto [at,fresh_]=had.try_emplace(id,int(o.corners.size())); if (fresh_) o.corners.push_back(k[i]); f[std::size_t(i)]=at->second; } o.faces.push_back(f); }
        return o; }
    /// How large each chart is, from the fine copy; the coarse ones keep inside it but for a hair.
    void size(const std::vector<const Cut*>& all) {
        std::vector<double> area(charts.size(),0); std::vector<std::vector<double>> turns(charts.size()); std::vector<std::vector<std::pair<double,double>>> ways(charts.size()); bool first=true; for (const Cut* o:all) { for (const auto& k:o->corners) { Chart& q=charts[std::size_t(k.chart)]; if (!q.kind) { if (first) turns[std::size_t(k.chart)].push_back(k.turn); } else q.round=std::max(q.round,2*std::fabs(k.turn)); } if (first) for (const auto& t:o->faces) { const auto c=std::size_t(o->corners[std::size_t(t[0])].chart); const double w=.5*len(cross(m_.at[std::size_t(o->corners[std::size_t(t[1])].point)]-m_.at[std::size_t(o->corners[std::size_t(t[0])].point)],m_.at[std::size_t(o->corners[std::size_t(t[2])].point)]-m_.at[std::size_t(o->corners[std::size_t(t[0])].point)])); area[c]+=w; for (int v:t) ways[c].push_back({o->corners[std::size_t(v)].s,w/3}); } first=false; }
        for (std::size_t c=0;c<charts.size();++c) if (auto& t=turns[c];!t.empty()) { const std::size_t k=t.size()*995/1000; std::nth_element(t.begin(),t.begin()+std::ptrdiff_t(k),t.end()); charts[c].wide=std::clamp(t[k],1.02,1.25); }      // the few faces round a pole that reach further are squeezed
        for (std::size_t c=0;c<charts.size();++c) if (auto& t=ways[c];!t.empty()) { std::sort(t.begin(),t.end()); double sum=0; std::size_t i=0, j=t.size()-1; while (i<j && (sum+=t[i].second)<.004*area[c]) ++i; sum=0; while (j>i && (sum+=t[j].second)<.004*area[c]) --j; const double a=t[i].first, b=t[j].first, more=charts[c].kind==3 ? 1e18 : (b-a)*.05; charts[c].s0=std::max(t.front().first,a-more); charts[c].s1=std::min(t.back().first,b+more); }      // so are tongues that run far out of the sheet
        for (std::size_t c=0;c<charts.size();++c) { auto& q=charts[c]; if (q.like<0) continue; auto& w=charts[std::size_t(q.like)]; w.s0=std::min(w.s0,q.s0); w.s1=std::max(w.s1,q.s1); w.wide=std::max(w.wide,q.wide); w.round=std::max(w.round,q.round); area[std::size_t(q.like)]=std::max(area[std::size_t(q.like)],area[c]); }
        for (std::size_t c=0;c<charts.size();++c) { auto& q=charts[c]; if (q.like>=0) continue; if (q.s1<=q.s0) { q.long_=0; continue; } q.long_=std::max(q.s1-q.s0,.05*std::sqrt(area[c])); if (!q.kind) q.round=q.wide*area[c]/q.long_*1.1; } for (auto& q:charts) if (q.like>=0) { const auto& w=charts[std::size_t(q.like)]; q.s0=w.s0; q.s1=w.s1; q.long_=w.long_; q.round=w.round; q.wide=w.wide; } }
    /// Place in its chart, 0..1 both ways: v across, u along.
    void place(const Corner& k, float& u, float& v) const { const Chart& q=charts[std::size_t(k.chart)]; u=float(std::clamp((k.s-q.s0)/std::max(q.s1-q.s0,1e-9),0.,1.)); v=float(std::clamp(q.kind ? .5+k.turn/std::max(q.round,1e-9) : k.turn/q.wide,0.,1.)); }      // a tongue that runs out of the sheet takes the colour of its edge, not that of the next sheet
private:
    const Mesh& m_; std::vector<Run> runs_; std::vector<int> own_, start_; std::vector<std::vector<int>> part_;      // start_: the first chart of a chain; part_: of each of its bones, in which of its sheets
     std::unordered_map<std::uint64_t,Spot> spot_; std::vector<double> lo_, hi_; std::vector<std::vector<double>> way_;      // way_: from lo_ to hi_ along a sheet in equal steps, the length of the skin
    std::uint64_t key(int c, int v) const { return std::uint64_t(c)*m_.at.size()+std::uint64_t(v); }
    struct Patch { int first=0; V at, x, y; }; std::vector<Patch> patch_;      // the frames of the charts of kind 3
    Spot fresh(int c, int v) const { const Chart& q=charts[std::size_t(c)]; if (q.kind==3) { const Patch& p=patch_[std::size_t(c-patch_[0].first)]; const V d=m_.at[std::size_t(v)]-p.at; return {dot(d,p.x),dot(d,p.y),0}; } const Run& r=runs_[std::size_t(q.chain)]; double high; return q.kind ? r.lid(m_.at[std::size_t(v)],q.kind==1) : r.at(m_.at[std::size_t(v)],high); }
    Spot spot(int c, int v) const { const auto i=spot_.find(key(c,v)); Spot o=i==spot_.end() ? fresh(c,v) : i->second; if (way_.empty() || charts[std::size_t(c)].kind) return o; const int l=charts[std::size_t(c)].like; const auto k=std::size_t(l>=0 ? l : c); const auto& w=way_[k]; if (w.empty()) return o; const double t=(o.s-lo_[k])/(hi_[k]-lo_[k])*double(w.size()-1); const int j=std::clamp(int(std::floor(t)),0,int(w.size())-2); o.s=mix(w[std::size_t(j)],w[std::size_t(j+1)],t-j); return o; }
    int chart(const std::array<int,3>& t) const { const int a=own_[std::size_t(t[0])], b=own_[std::size_t(t[1])], c=own_[std::size_t(t[2])]; if (a==b && b==c) return a; { const auto &x=charts[std::size_t(a)], &y=charts[std::size_t(b)], &z=charts[std::size_t(c)]; const Run& r=runs_[std::size_t(x.chain)]; if (r.round[0] && r.round[1] && x.kind && y.kind && z.kind && x.chain==y.chain && x.chain==z.chain) return a==b || a==c ? a : b; }      // two halves of a ball meet
        const auto flat=[&](int x) { const auto& q=charts[std::size_t(x)]; return q.kind==1 ? x-1 : q.kind==2 ? start_[std::size_t(q.chain)] : x; }; const int x=flat(a), y=flat(b), z=flat(c); return x==y || x==z ? x : y==z ? y : std::max({x,y,z}); }      // over the rim of a lid the sheet round the bones goes on
};
} // namespace detail

/// A body with what its pictures need to know.
struct Made {
    Body body; std::vector<detail::Chart> charts; std::vector<detail::Cut> cuts; std::vector<V> broad; std::vector<float> limb, face;      // of every point of the fine mesh: its normal evened out over the neighbourhood, how much it is limb and not trunk, how much it belongs to the head
    std::vector<int> joint; Mouth mouth;      // joint: of a bone of the form in the scene; the least ones share that of their parent
};

namespace detail {
struct Maker {
    const Form& f; Flesh flesh; Made made; Body& body; creature::Genome g; creature::detail::Maker tools; std::vector<int> limbOf, legs; std::vector<char> trunk; std::vector<creature::detail::Maker::Ball> eyes; double S=1; int head=-1; Mouth mouth;      // limbOf: of a chain, 1 if it is a limb
    explicit Maker(const Form& form) : f(form), flesh(form), body(made.body), g(measured(form,flesh)), tools(g) { S=std::cbrt(g.trunk*g.wide*g.deep); if (!f.mouth.ring && f.mouth.bone>=0) head=f.mouth.bone;
        // A mouth all round opens where the skin is, not where the bone ends: a rod is round at its end, and muscles lie over it.
        mouth=f.mouth; if (mouth.ring && mouth.bone>=0) { const V d=unit(mouth.look); const double far=3*std::max(f.bones[std::size_t(mouth.bone)].ra,f.bones[std::size_t(mouth.bone)].rb); double in=0, out=0; while (out<far && flesh.at(mouth.at+d*out)<0) { in=out; out+=far*.05; } if (out<far) { for (int i=0;i<20;++i) { const double m=.5*(in+out); (flesh.at(mouth.at+d*m)<0 ? in : out)=m; } mouth.at=mouth.at+d*in; mouth.look=flesh.slope(mouth.at,mouth.wide*.5); flesh.ring={mouth.at,mouth.look,mouth.wide}; } } }

    static creature::Genome measured(const Form& f, const Flesh& flesh) {
        creature::Genome g=f.look; double bulk=0, wide=0, hip=0, thick=0; int n=0; for (const auto& p:flesh.pieces) if (!p.chain) wide=std::max(wide,2*std::max(p.cone.ra,p.cone.rb)); for (const auto& b:f.bones) { bulk+=kPi*len(b.b-b.a)*b.flat*(b.ra*b.ra+b.ra*b.rb+b.rb*b.rb)/3; if (!b.stands) continue; const int c=flesh.chainOf[std::size_t(&b-f.bones.data())]; const Bone& top=f.bones[std::size_t(flesh.chain[std::size_t(c)].bones[0])]; hip+=top.a.y; thick+=.5*(top.ra+top.rb); ++n; }
        g.plan=creature::Plan::walker; g.trunk=std::max(flesh.chain[0].length,1e-4); g.wide=wide; g.deep=1.25*bulk/(g.trunk*wide); g.hip=n ? hip/n : 0; g.thick=n ? thick/n : wide*.2; g.legs=std::max(1,n/2); g.eyes=int(f.eyes.size()); g.eye=0; for (const auto& e:f.eyes) g.eye=std::max(g.eye,e.r); g.speed=f.speed; g.horn=creature::Horn::none; g.head=creature::Head::trunk; g.guise=0;
        if (f.mouth.bone>=0 && !f.mouth.ring) { const Bone& b=f.bones[std::size_t(f.mouth.bone)]; g.skull=(len(b.b-b.a)+b.rb*b.flat)/1.06; g.head=f.mouth.bites ? creature::Head::maw : f.mouth.beak ? creature::Head::beak : creature::Head::snout; } else g.skull=std::cbrt(bulk)*.3; return g;
    }

    // ---- bones of the scene
    void joints() {
        const int n=int(f.bones.size()); const auto chainOf=[&](int b) { return flesh.chainOf[std::size_t(b)]; }; trunk.assign(std::size_t(n),0); std::vector<char> bears(std::size_t(n),0), way(std::size_t(n),0);
        for (int i=0;i<n;++i) if (f.bones[std::size_t(i)].stands) { legs.push_back(i); for (int b=i;b>=0;b=f.bones[std::size_t(b)].parent) bears[std::size_t(b)]=1; } if (head>=0) for (int b=head;b>=0;b=f.bones[std::size_t(b)].parent) way[std::size_t(b)]=1;
        for (int b:flesh.chain[0].bones) trunk[std::size_t(b)]=1; for (int b=0;b<n;++b) if (way[std::size_t(b)]) trunk[std::size_t(b)]=1; std::erase_if(legs,[&](int l) { return trunk[std::size_t(l)]!=0; });      // what lies on its trunk or on the stalk of its head has no leg there
        limbOf.assign(flesh.chain.size(),0); for (std::size_t c=1;c<flesh.chain.size();++c) { const auto& q=flesh.chain[c]; const Bone& r=f.bones[std::size_t(q.bones[0])]; const bool tail=trunk[std::size_t(q.at)] && !bears[std::size_t(q.bones[0])] && std::fabs(r.a.x)<S*.02 && r.b.z<r.a.z; limbOf[c]=!trunk[std::size_t(q.bones[0])] && !tail; }
        // Too many of them: the shortest of those nothing hangs on go first.
        made.joint.resize(std::size_t(n)); std::vector<char> kept(std::size_t(n),1); std::vector<int> kids(std::size_t(n),0); for (const auto& b:f.bones) if (b.parent>=0) ++kids[std::size_t(b.parent)]; int left=n+1; while (left>kJoints) { int least=-1; for (int i=1;i<n;++i) if (kept[std::size_t(i)] && !kids[std::size_t(i)] && i!=head && !f.bones[std::size_t(i)].stands && (least<0 || len(f.bones[std::size_t(i)].b-f.bones[std::size_t(i)].a)<len(f.bones[std::size_t(least)].b-f.bones[std::size_t(least)].a))) least=i; // A body of nothing but trunk and legs: two short neighbours in a row bend as one, those that bear nothing first.
            for (const bool any:{false,true}) if (least<0) for (int i=1;i<n;++i) if (const auto& q=f.bones[std::size_t(i)];kept[std::size_t(i)] && i!=head && !q.stands && (any || !bears[std::size_t(i)]) && (least<0 || len(q.b-q.a)<len(f.bones[std::size_t(least)].b-f.bones[std::size_t(least)].a))) least=i;
            if (least<0) throw std::invalid_argument("more bones than the scene can bend"); kept[std::size_t(least)]=0; int up=f.bones[std::size_t(least)].parent; while (!kept[std::size_t(up)]) up=f.bones[std::size_t(up)].parent; kids[std::size_t(up)]+=kids[std::size_t(least)]-1; --left; }
        int last=0; for (int i=0;i<n;++i) if (trunk[std::size_t(i)]) for (std::size_t c=1;c<flesh.chain.size();++c) if (flesh.chain[c].at==i && limbOf[c]) last=std::max(last,i); std::vector<std::string> name(static_cast<std::size_t>(n)); int spine=0, neck=0, tails=0, arms=0;
        for (int i=0;i<n;++i) if (trunk[std::size_t(i)]) name[std::size_t(i)]=i==head ? "head" : !i ? "pelvis" : i>last && head>=0 ? "neck"+std::to_string(neck++) : "spine"+std::to_string(++spine);
        for (std::size_t l=0;l<legs.size();++l) { std::vector<int> all; for (int b=legs[l];b>=0 && !trunk[std::size_t(b)];b=f.bones[std::size_t(b)].parent) all.push_back(b); std::reverse(all.begin(),all.end()); for (std::size_t k=0;k<all.size();++k) if (auto& q=name[std::size_t(all[k])];q.empty()) q=(all.size()==1 ? "peg" : k+1==all.size() ? "toe" : !k ? "femur" : k==1 ? "tibia" : k==2 ? "cannon" : "shank"+std::to_string(k)+"_")+std::to_string(l); }
        for (std::size_t c=1;c<flesh.chain.size();++c) for (int b:flesh.chain[c].bones) if (auto& q=name[std::size_t(b)];q.empty()) q=limbOf[c] ? (trunk[std::size_t(flesh.chain[c].at)] && !bears[std::size_t(flesh.chain[c].bones[0])] ? "arm" : "digit")+std::to_string(arms++) : "tail"+std::to_string(tails++);
        // The trunk first: settle() may hang a limb on any part of it, and what bears comes before what is borne.
        body.bones.push_back({"root",-1,{0,0,0}}); for (const bool of:{true,false}) for (int i=0;i<n;++i) if (bool(trunk[std::size_t(i)])==of) { const Bone& b=f.bones[std::size_t(i)]; const int up=b.parent<0 ? 0 : made.joint[std::size_t(b.parent)]; if (!kept[std::size_t(i)]) { made.joint[std::size_t(i)]=up; continue; } made.joint[std::size_t(i)]=int(body.bones.size()); body.bones.push_back({name[std::size_t(i)],up,b.a}); }
    }

    // ---- skin
    /// Which bones a place of the skin goes with. Every point starts with the bone it is nearest to; then that is spread along the skin, never through the air, so a leg does not take hold of the other one.
    /// Toes that start at one place are cut from each other, and one of them may lose the foot with it. Its root goes with the skin it stands in: with that of the largest piece near by, less and less away from it.
    void join(const Mesh& m, const std::vector<std::vector<int>>& by, const std::vector<double>& thick, std::vector<float>& w, std::size_t J, std::size_t sleeved) const {
        const std::size_t n=m.at.size(); std::vector<int> of(n,-1); std::vector<std::vector<int>> parts; for (std::size_t i=0;i<n;++i) if (of[i]<0 && !by[i].empty()) { of[i]=int(parts.size()); parts.push_back({int(i)}); for (std::size_t k=0;k<parts.back().size();++k) for (int v:by[std::size_t(parts.back()[k])]) if (of[std::size_t(v)]<0) { of[std::size_t(v)]=of[i]; parts.back().push_back(v); } }
        std::sort(parts.begin(),parts.end(),[](const auto& a, const auto& b) { return a.size()!=b.size() ? a.size()>b.size() : a[0]<b[0]; }); std::vector<int> larger; const std::vector<float> was=w;
        const auto kin=[&](int a, int b) { const int p=f.bones[std::size_t(a)].parent, q=f.bones[std::size_t(b)].parent; return a==b || p==b || q==a || (p>=0 && p==q); }; const auto bone=[&](int i) { return flesh.pieces[std::size_t(m.piece[std::size_t(i)])].bone; };      // a foot may touch the other one at rest and yet not be of it
        for (std::size_t p=0;p<parts.size();++p) { if (p && std::size_t(parts[p][0])<sleeved) { std::vector<std::pair<double,int>> to; double least=1e36; for (int i:parts[p]) { double best=1e36; int at=-1; for (int v:larger) if (kin(bone(i),bone(v))) { const V d=m.at[std::size_t(i)]-m.at[std::size_t(v)]; if (const double l=dot(d,d);l<best) { best=l; at=v; } } to.push_back({std::sqrt(best),at}); least=std::min(least,to.back().first); }
                for (std::size_t k=0;k<to.size();++k) { const auto i=std::size_t(parts[p][k]); const double with=1-smooth(.35,1.5,(to[k].first-least)/std::max(thick[i],1e-18)); if (with<=0 || to[k].second<0 || least>2*thick[i]) continue; for (std::size_t j=0;j<J;++j) w[i*J+j]=float(mix(double(was[i*J+j]),double(w[std::size_t(to[k].second)*J+j]),with)); } }
            larger.insert(larger.end(),parts[p].begin(),parts[p].end()); }
    }
    static constexpr double kFelt=3;
    /// A foot smaller than the leg is thick has all its skin in common with it, and none of it would stay where the foot stands. What is lowest of it goes with the foot alone, less and less upwards.
    void soles(const Mesh& m, std::vector<float>& w, std::size_t J) const {
        const std::size_t n=m.at.size();
        for (std::size_t b=0;b<f.bones.size();++b) {
            if (!f.bones[b].stands) continue;
            std::vector<char> foot(f.bones.size(),0), turns(J,0);
            for (std::size_t i=0;i<f.bones.size();++i) for (int k=int(i);k>=0;k=f.bones[std::size_t(k)].parent) if (k==int(b)) { foot[i]=1; turns[std::size_t(made.joint[i])]=1; break; }
            const auto own=[&](std::size_t i) { double s=0; for (std::size_t j=0;j<J;++j) if (turns[j]) s+=double(w[i*J+j]); return s; };
            std::vector<std::size_t> skin;
            for (std::size_t i=0;i<n;++i) if (foot[std::size_t(flesh.pieces[std::size_t(m.piece[i])].bone)]) skin.push_back(i);
            if (skin.empty()) { const Bone& q=f.bones[b]; const int limb=limbOf[std::size_t(flesh.chainOf[b])]; for (std::size_t i=0;i<n;++i) if (limbOf[std::size_t(flesh.chainOf[std::size_t(flesh.pieces[std::size_t(m.piece[i])].bone)])]==limb && len(m.at[i]-q.b)<1.5*q.rb) skin.push_back(i); }
            double low=1e36, high=-1e36; for (std::size_t i:skin) { low=std::min(low,m.at[i].y); high=std::max(high,m.at[i].y); }
            // It is what lies on the ground that counts: a toe may have skin of its own on top and none below.
            double least=1; for (std::size_t i:skin) if (m.at[i].y<=low+kLies*(high-low)) least=std::min(least,own(i));
            if (least>kOwn) continue;
            for (std::size_t i:skin) {
                const double with=1-smooth(.25,1.,(m.at[i].y-low)/std::max(high-low,1e-18));
                for (std::size_t j=0;j<J;++j) w[i*J+j]=float(mix(double(w[i*J+j]),j==std::size_t(made.joint[b]) ? 1. : 0.,with));
            }
        }
    }
    static constexpr double kOwn=.97, kLies=.1;
    /// sleeved: from this point on the skins of limbs that have one of their own: they begin inside what they grow from, turn there round their joint and need no share of it.
    void weigh(const Mesh& m, std::size_t sleeved, std::vector<std::array<std::pair<int,float>,4>>& out) {
        const std::size_t n=m.at.size(), J=body.bones.size(); std::vector<std::vector<int>> by(n); for (const auto& t:m.faces) for (int k=0;k<3;++k) by[std::size_t(t[std::size_t(k)])].push_back(t[std::size_t((k+1)%3)]); std::vector<float> w(n*J,0); std::vector<char> held(n,0); made.limb.assign(n,0);
        for (std::size_t i=0;i<n;++i) { const auto& p=flesh.pieces[std::size_t(m.piece[i])]; int b=p.bone; for (const auto& e:eyes) if (len(m.at[i]-e.at)<e.r*2.2) { b=e.bone; held[i]=1; } w[i*J+std::size_t(made.joint[std::size_t(b)])]=1; made.limb[i]=float(limbOf[std::size_t(flesh.chainOf[std::size_t(b)])]); }
        // How far a joint is felt along the skin goes by how thick the limb is there, not by how fine the mesh is: w-(kFelt*thick)^2*laplace(w)=w0, solved from place to place.
        std::vector<double> thick(n); for (std::size_t i=0;i<n;++i) { const Bone& b=f.bones[std::size_t(flesh.pieces[std::size_t(m.piece[i])].bone)]; thick[i]=.5*(b.ra+b.rb)*std::min(1.,b.flat); }
        std::vector<std::vector<float>> pull(n); for (std::size_t i=0;i<n;++i) { double all=1; for (int v:by[i]) { const V d=m.at[i]-m.at[std::size_t(v)]; const double far=kFelt*std::min(thick[i],thick[std::size_t(v)]), k=std::min(40.,4*far*far/std::max(dot(d,d)*double(by[i].size()),1e-30)); pull[i].push_back(float(k)); all+=k; } pull[i].push_back(1); for (float& k:pull[i]) k=float(k/all); }
        const std::vector<float> first=w; for (int round=0;round<40;++round) for (std::size_t s=0;s<n;++s) { const std::size_t i=round%2 ? n-1-s : s; const auto& q=by[i]; if (q.empty() || held[i]) continue; float* o=&w[i*J]; const float* a=&first[i*J]; const float own=pull[i].back(); for (std::size_t j=0;j<J;++j) o[j]=a[j]*own; for (std::size_t e=0;e<q.size();++e) { const float* c=&w[std::size_t(q[e])*J]; const float x=pull[i][e]; for (std::size_t j=0;j<J;++j) o[j]+=c[j]*x; } }
        std::vector<float> limb=made.limb; for (int round=0;round<18;++round) { for (std::size_t i=0;i<n;++i) { const auto& q=by[i]; if (q.empty()) continue; float s=0; for (int k:q) s+=made.limb[std::size_t(k)]; limb[i]=made.limb[i]*.4f+.6f*s/float(q.size()); } made.limb.swap(limb); }
        join(m,by,thick,w,J,sleeved);
        soles(m,w,J);
        out.resize(n); made.face.assign(n,0); for (std::size_t i=0;i<n;++i) { std::array<std::pair<int,float>,4> best{}; for (std::size_t j=0;j<J;++j) { const float v=w[i*J+j]; for (std::size_t k=0;k<4;++k) if (v>best[k].second) { for (std::size_t q=3;q>k;--q) best[q]=best[q-1]; best[k]={int(j),v}; break; } } float s=0; for (auto& b:best) s+=b.second; for (auto& b:best) b.second/=std::max(s,1e-9f); out[i]=best; if (head>=0) made.face[i]=w[i*J+std::size_t(made.joint[std::size_t(head)])]; }
        made.broad=m.normal; std::vector<V> to(n); for (int round=0;round<8;++round) { for (std::size_t i=0;i<n;++i) { V s=made.broad[i]; for (int k:by[i]) s=s+made.broad[std::size_t(k)]*.8; to[i]=unit(s); } made.broad.swap(to); }
    }
    void gaze() {
        for (const auto& e:f.eyes) { creature::detail::Maker::Ball b{e.at,e.r,e.bone,unit(e.look)}; const bool coat=g.cover==Cover::fur || g.cover==Cover::feathers; for (int i=0;i<16;++i) { const double d=flesh.at(b.at)+e.r*(coat ? .42 : .16); b.at=b.at-flesh.slope(b.at,e.r*.2)*(d*.8); } b.look=unit(flesh.slope(b.at,e.r*.5)*.6+b.look*.6); eyes.push_back(b); body.eyes.push_back(b.at); }
        body.eye=g.eye;
    }
    void lids() {
        namespace eye=creature::eye; if (g.cover==Cover::chitin) return; const bool eats=creature::pupilOf(g)==eye::Pupil::slit, coat=g.cover==Cover::fur || g.cover==Cover::feathers;
        for (const auto& e:eyes) { const V side=unit(cross(std::fabs(e.look.y)<.9 ? V{0,1,0} : V{0,0,1},e.look)), up=cross(e.look,side); eye::Opening o; o.front=side.z>0 ? 1 : -1; if (eats) { o.stern=.62; o.up=.80; o.down=.60; }
            creature::detail::Thin t; t.what=0; t.kind=210; const int n=24; const auto out=[&](V p, double least) { for (int k=0;k<6;++k) { const double d=flesh.at(p)-least; if (d>=0) break; p=p-flesh.slope(p,e.r*.2)*(d*.9); } return p; }; const auto onto=[&](V p, double at) { for (int k=0;k<8;++k) p=p-flesh.slope(p,e.r*.2)*((flesh.at(p)-at)*.9); return p; };
            std::vector<std::vector<V>> plain;      // where the lid would lie on even skin
            for (int i=-2;i<eye::kLidRows;++i) { std::vector<V> r, even; for (int j=0;j<=n;++j) { const double c=-2*kPi*(j%n)/n; const auto q=eye::lid(std::max(i,0),c,o); V p=e.at+(side*q[0]+up*q[1]+e.look*q[2])*e.r; even.push_back(p); if (i<0) { const V d=side*std::cos(c)+up*std::sin(c); const double over=std::max(0.,flesh.at(p)/e.r); p=onto(p+d*(e.r*((i<-1 ? .70 : .30)*(coat ? .55 : 1.)+over*(i<-1 ? 1.5 : .8))),e.r*(i<-1 ? (coat ? -.95 : -.25) : coat ? -.28 : .01)); } else if (i<6) p=out(p,e.r*(i<1 ? .07 : .05)); r.push_back(p); } plain.push_back(even); t.rows.push_back(r); t.weights.push_back({{made.joint[std::size_t(e.bone)],1.}}); }
            // Between two eyes, or an eye and a limb, neighbours of one row find different skin and the lid would be torn into points: a fold has a stiffness and goes round evenly.
            for (std::size_t i=0;i<8 && i<t.rows.size();++i) { std::vector<V> d; for (int j=0;j<n;++j) { V w=t.rows[i][std::size_t(j)]-plain[i][std::size_t(j)]; const double l=len(w), most=e.r*(i<1 ? 1.3 : i<2 ? .8 : .5); d.push_back(l>most ? w*(most/l) : w); }
                double torn=0; for (int j=0;j<n;++j) torn=std::max(torn,len(d[std::size_t(j)]-d[std::size_t((j+1)%n)])); for (int k=0;k<8 && torn>e.r*.22;++k) { auto was=d; torn=0; for (int j=0;j<n;++j) d[std::size_t(j)]=was[std::size_t(j)]*.5+(was[std::size_t((j+1)%n)]+was[std::size_t((j+n-1)%n)])*.25; for (int j=0;j<n;++j) torn=std::max(torn,len(d[std::size_t(j)]-d[std::size_t((j+1)%n)])); }
                for (int j=0;j<=n;++j) t.rows[i][std::size_t(j)]=plain[i][std::size_t(j)]+d[std::size_t(j%n)]; }
            tools.thin.push_back(std::move(t)); }
    }
    V onto(V p, double e) const { return flesh.lay(p,e,12); }
    void hard() {
        for (const auto& h:f.horns) { const std::size_t from=tools.thin.size(); tools.horn(h.claw ? h.at : onto(h.at,h.thick*.3),h.way,h.bend*(1),h.length,h.thick,made.joint[std::size_t(h.bone)]); for (std::size_t i=from;i<tools.thin.size();++i) if (h.claw) { tools.thin[i].kind=300; if (h.at.y>0) for (auto& row:tools.thin[i].rows) { double under=0; for (const V& p:row) under=std::min(under,p.y); for (V& p:row) p.y-=under; } } }      // a claw lies on the ground and not in it
        if (f.mouth.ring && f.mouth.bites) { const V d=unit(f.mouth.look), x=unit(cross(std::fabs(d.y)<.9 ? V{0,1,0} : V{0,0,1},d)), y=cross(d,x); const int n=11; for (int i=0;i<n;++i) { const double a=2*kPi*i/n; const V o=x*std::cos(a)+y*std::sin(a); tools.horn(onto(mouth.at+o*(f.mouth.wide*.20),f.mouth.wide*.05),d-o*.5,d*.4-o,f.mouth.wide*.20,f.mouth.wide*.055,made.joint[std::size_t(f.mouth.bone)],9); } }
        for (const auto& p:f.plates) {      // bands of armour, one over the next
            creature::detail::Thin t; t.what=3; const Bone& b=f.bones[std::size_t(p.bone)]; const V d=unit(b.b-b.a); const V out=unit(p.out-d*dot(p.out,d)), side=cross(d,out); const int n=(f.plates.size()>8 ? 4 : 8)*p.bands, m=f.plates.size()>8 ? 10 : 16; for (int i=0;i<=n;++i) { const double q=double(i)/n, band=std::fmod(q*p.bands,1.), lift=p.thick*(.35+.65*(i==n ? 0 : 1-band)); const V c=mix(b.a,b.b,mix(-.04,1.04,q)); std::vector<V> over, under;
                for (int j=0;j<=m;++j) { const double a=mix(-p.wide,p.wide,double(j)/m)*(1-.10*band); const V w=out*std::cos(a)+side*std::sin(a); double r=0; for (int k=0;k<30;++k) { const double e=flesh.at(c+w*r); if (e>-1e-4) break; r+=std::max(-e*.9,2e-4); } r=std::min(r,1.5*std::max(b.ra,b.rb)*std::max(1.,b.flat)); const double edge=std::pow(std::sin(kPi*double(j)/m),.4); over.push_back(c+w*(r+lift*(.30+.70*edge))); under.push_back(c+w*(r-p.thick*.5)); } std::vector<V> shut=under; for (int j=m-1;j>=0;--j) { over.push_back(under[std::size_t(j)]); shut.push_back(under[std::size_t(j)]); } const auto lay=[&](const std::vector<V>& x) { t.rows.push_back(x); t.weights.push_back({{made.joint[std::size_t(p.bone)],1.}}); }; if (!i) lay(shut); lay(over); if (i==n) lay(shut); }
            tools.thin.push_back(std::move(t)); }
        for (const auto& w:f.webs) web(w);
        for (const auto& w:f.sails) sail(w);
    }
    /// Skin between the ways of two limbs from the bone they have in common to their ends, bow by bow.
    void web(const Web& w) {
        if (w.rays.size()<2) return; std::vector<std::vector<int>> up; for (int r:w.rays) { std::vector<int> o; for (int b=r;b>=0;b=f.bones[std::size_t(b)].parent) o.push_back(b); std::reverse(o.begin(),o.end()); up.push_back(o); } std::size_t same=0; while (std::all_of(up.begin(),up.end(),[&](const auto& o) { return same<o.size() && o[same]==up[0][same]; })) ++same;
        struct Way { std::vector<V> at; std::vector<int> bone; std::vector<double> far; }; std::vector<Way> ways; for (const auto& o:up) { Way y; if (same>=o.size()) { const Bone& b=f.bones[std::size_t(o.back())]; y.at={b.b,b.a}; y.bone={o.back(),o.back()}; } else { const Bone& r=f.bones[std::size_t(o[same])]; y.at.push_back(r.a); y.bone.push_back(o[same]); for (std::size_t i=same;i<o.size();++i) { y.at.push_back(f.bones[std::size_t(o[i])].b); y.bone.push_back(o[i]); } } y.far={0}; for (std::size_t i=1;i<y.at.size();++i) y.far.push_back(y.far.back()+len(y.at[i]-y.at[i-1])); ways.push_back(std::move(y)); }
        const auto at=[&](const Way& y, double q, std::vector<std::pair<int,double>>& by, double share) { const double d=q*y.far.back(); std::size_t i=0; while (i+2<y.far.size() && y.far[i+1]<d) ++i; const double t=std::clamp((d-y.far[i])/std::max(y.far[i+1]-y.far[i],1e-9),0.,1.); const double near=.18*std::min(y.far[i+1]-y.far[i],i+2<y.far.size() ? y.far[i+2]-y.far[i+1] : 1e9), back=i ? .18*std::min(y.far[i+1]-y.far[i],y.far[i]-y.far[i-1]) : 0;      // round a joint the skin goes with both bones
            const double on_=i+2<y.far.size() ? .5*(1-smooth(0.,1.,(y.far[i+1]-d)/std::max(near,1e-12))) : 0, off=i ? .5*(1-smooth(0.,1.,(d-y.far[i])/std::max(back,1e-12))) : 0; by.push_back({made.joint[std::size_t(y.bone[i+1])],share*(1-on_-off)}); if (on_>0) by.push_back({made.joint[std::size_t(y.bone[i+2])],share*on_}); if (off>0) by.push_back({made.joint[std::size_t(y.bone[i])],share*off}); return mix(y.at[i],y.at[i+1],t); };
        const int bows=int(ways.size())-1, each=std::max(4,26/bows), n=bows*each, m=16; Sheet s; s.what=1; s.limb=kWeb; s.rows=n+1; s.cols=2*m+1; s.points.resize(std::size_t(s.rows*s.cols)); g.fingers=bows; std::vector<V> flat(std::size_t((n+1)*(m+1))); std::vector<std::vector<std::pair<int,double>>> on(flat.size()); double long_=0, round=0;
        for (int i=0;i<=n;++i) { const int k=std::min(i/each,bows-1); const double q=double(i)/each-k, bow=std::sin(kPi*q); for (int j=0;j<=m;++j) { const double c=std::pow(double(j)/m,.85)*(1-.17*bow); auto& by=on[std::size_t(i*(m+1)+j)]; const V a=at(ways[std::size_t(k)],c,by,1-q), b=at(ways[std::size_t(k+1)],c,by,q); flat[std::size_t(i*(m+1)+j)]=mix(a,b,q); } }
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) { const auto p=[&](int a, int c) { return flat[std::size_t(std::clamp(a,0,n)*(m+1)+std::clamp(c,0,m))]; }; V d=cross(p(i+1,j)-p(i-1,j),p(i,j+1)-p(i,j-1)); d=len(d)>1e-12 ? unit(d) : V{0,1,0}; const double edge=j==m || !j || !i || i==n ? 0 : 1; if (i) long_=std::max(long_,len(p(i,m)-p(0,m))); round=std::max(round,2*len(p(i,m)-p(i,0)));
            for (int face=0;face<2;++face) { const int col=face ? 2*m-j : j; Point& o=s.points[std::size_t(i*s.cols+col)]; const double sign=face ? -1 : 1; o.p=p(i,j)+d*(sign*w.thick*.5*edge); o.n=d*sign; o.u=float(i)/float(n); o.v=float(col)/float(2*m); const auto& by=on[std::size_t(i*(m+1)+j)]; int k=0; for (const auto& [b,x]:by) { if (x<=0) continue; int had=-1; for (int q=0;q<k;++q) if (o.joint[q]==b) had=q; if (had>=0) o.weight[had]+=float(x); else if (k<4) { o.joint[k]=std::uint8_t(b); o.weight[k++]=float(x); } } } }
        s.long_=long_; s.round=round; webs.push_back(std::move(s));
    }
    void sail(const Sail& w) {
        const int from=int(w.edge.size())-1; if (from<1 || w.rim.size()!=w.edge.size() || w.bones.size()!=w.edge.size()) return; const double fine=std::clamp(std::sqrt(6./double(f.sails.size())),.35,1.); const int n=std::max(from+1,int(std::clamp(from*4,14,28)*std::max(fine,.75))), m=std::max(4,int(12*fine*fine)); Sheet s;      // many sheets share the faces of six
        s.what=1; s.limb=kWeb; s.rows=n+1; s.cols=2*m+1; s.points.resize(std::size_t(s.rows*s.cols)); g.fingers=std::max(g.fingers,from); std::vector<V> flat(std::size_t((n+1)*(m+1))); std::vector<double> way{0}; for (int i=1;i<=from;++i) way.push_back(way.back()+std::max(1e-9,len(w.edge[std::size_t(i)]-w.edge[std::size_t(i-1)])+len(w.rim[std::size_t(i)]-w.rim[std::size_t(i-1)])));
        // Which bone the edge lies on, all along it.
        std::vector<int> all; for (int b:w.bones) { all.push_back(b); if (const int up=f.bones[std::size_t(b)].parent;up>=0 && !trunk[std::size_t(up)]) all.push_back(up); } constexpr int kFine=96; std::array<int,kFine+1> lies{}; for (int i=0;i<=kFine;++i) { const double d=way.back()*i/kFine; int g_=0; while (g_+1<from && way[std::size_t(g_+1)]<d) ++g_; const V at=mix(w.edge[std::size_t(g_)],w.edge[std::size_t(g_+1)],std::clamp((d-way[std::size_t(g_)])/(way[std::size_t(g_+1)]-way[std::size_t(g_)]),0.,1.)); double best=1e18; for (int b:all) { const Bone& q=f.bones[std::size_t(b)]; const V l=q.b-q.a; const double far=len(at-q.a-l*std::clamp(dot(at-q.a,l)/std::max(dot(l,l),1e-18),0.,1.)); if (far<best) { best=far; lies[std::size_t(i)]=made.joint[std::size_t(b)]; } } }
        const auto owner=[&](double d) { return lies[std::size_t(std::clamp(int(std::lround(d/way.back()*kFine)),0,kFine))]; };
        const auto where=[&](int i, int& k) { const double d=way.back()*i/n; k=0; while (k+1<from && way[std::size_t(k+1)]<d) ++k; return std::clamp((d-way[std::size_t(k)])/(way[std::size_t(k+1)]-way[std::size_t(k)]),0.,1.); };
        // A living sheet has no corners: its breadth goes over evenly from bone to bone and rounds off to both ends, and the whole keeps its area.
        std::vector<V> foot(std::size_t(n+1)), broad(foot), even(foot); for (int i=0;i<=n;++i) { int k; const double q=where(i,k); foot[std::size_t(i)]=mix(w.edge[std::size_t(k)],w.edge[std::size_t(k+1)],q); broad[std::size_t(i)]=mix(w.rim[std::size_t(k)],w.rim[std::size_t(k+1)],q)-foot[std::size_t(i)]; }
        { double was=0, now=0; const int wide=std::max(1,int(std::lround(.14*n))); for (int i=0;i<=n;++i) { V sum; double all=0; for (int z=-wide;z<=wide;++z) { const double c=1-std::abs(z)/(wide+1.); sum=sum+broad[std::size_t(std::clamp(i+z,0,n))]*c; all+=c; } const double t=double(i)/n, a=std::clamp((t-.62)/.38,0.,1.), b=std::clamp((.16-t)/.16,0.,1.); even[std::size_t(i)]=sum*((1./all)*std::max(.22,std::sqrt(std::max(0.,1-a*a)))*(1-.45*b*b)); was+=len(broad[std::size_t(i)]); now+=len(even[std::size_t(i)]); } for (V& v:even) v=v*std::min(1.25,was/std::max(now,1e-18)); }
        for (int i=0;i<=n;++i) { const V a=foot[std::size_t(i)], b=a+even[std::size_t(i)]; for (int j=0;j<=m;++j) flat[std::size_t(i*(m+1)+j)]=mix(a,b,double(j)/m); }
        for (int i=0;i<=n;++i) for (int j=0;j<=m;++j) { const auto p=[&](int a, int c) { return flat[std::size_t(std::clamp(a,0,n)*(m+1)+std::clamp(c,0,m))]; }; V d=cross(p(i+1,j)-p(i-1,j),p(i,j+1)-p(i,j-1)); d=len(d)>1e-15 ? unit(d) : V{0,1,0}; int k; where(i,k); const double edge=j==m || !i || i==n ? 0 : 1; s.long_=std::max(s.long_==1 ? 0. : s.long_,len(p(i,m)-p(0,m))); s.round=std::max(s.round==1 ? 0. : s.round,2*len(p(i,m)-p(i,0)));
            // The further from the bones, the more of them a place goes with: a broad fin would fold over itself if each strip of it followed one bone alone.
            Point hang; { std::map<int,double> by; const double wide=std::max(2.8*len(p(i,j)-p(i,0)),.12*way.back()/from), here=way.back()*i/n; for (int z=-6;z<=6;++z) by[owner(here+wide*z/6)]+=(1-std::abs(z)/7.)/7.;      // the seven shares above make one
                std::vector<std::pair<double,int>> most; for (const auto& [b,x]:by) most.push_back({x,b}); std::sort(most.rbegin(),most.rend()); if (most.size()>4) most.resize(4); double sum=0; for (const auto& x:most) sum+=x.first; for (std::size_t z=0;z<most.size();++z) { hang.joint[z]=std::uint8_t(most[z].second); hang.weight[z]=float(most[z].first/sum); } }
            for (int face=0;face<2;++face) { const int col=face ? 2*m-j : j; Point& o=s.points[std::size_t(i*s.cols+col)]; const double sign=face ? -1 : 1; o.p=p(i,j)+d*(sign*w.thick*.5*edge); o.n=d*sign; o.u=float(i)/float(n); o.v=float(col)/float(2*m); for (int z=0;z<4;++z) { o.joint[z]=hang.joint[z]; o.weight[z]=hang.weight[z]; } } }
        if (s.long_>0 && s.round>0) webs.push_back(std::move(s));
    }
    std::vector<Sheet> webs;

    // ---- movements
    static V turned(V v, Q q) { const V u{q.x,q.y,q.z}; return v+cross(u,cross(u,v)+v*q.w)*2.; }
    /// A foot goes back along the ground while it bears and forward through the air; the joints above follow, each a little (cyclic descent). Whoever reckons real gaits puts its own clips in place of these.
    double pace=0;      // at which its feet go, m/s
    void walk() {
        const std::size_t n=legs.size(); if (!n) return; std::vector<std::vector<int>> way; std::vector<double> phase; std::vector<std::vector<V>> sole; for (int l:legs) { std::vector<char> own(body.bones.size(),0); for (std::size_t i=0;i<f.bones.size();++i) for (int b=int(i);b>=0;b=f.bones[std::size_t(b)].parent) if (b==l) own[std::size_t(made.joint[i])]=1; std::vector<V> o; for (const auto& sheet:body.copies[0]) for (const auto& q:sheet.points) if (own[q.joint[0]] && q.weight[0]>.5f) o.push_back(q.p); sole.push_back(std::move(o)); }
        // How far a foot has to rise so that nothing of it goes into the ground when it rolls.
        const auto roll=[&](std::size_t l, double a) { const V at=f.bones[std::size_t(legs[l])].a; double low=1e9, was=1e9; for (const V& q:sole[l]) { low=std::min(low,at.y+(q.y-at.y)*std::cos(a)-(q.z-at.z)*std::sin(a)); was=std::min(was,q.y); } return sole[l].empty() ? 0. : std::max(0.,std::max(was,0.)-low); };
         double hip=1e9, gap=1e9; for (int l:legs) { std::vector<int> o; for (int b=l;b>=0 && !trunk[std::size_t(b)];b=f.bones[std::size_t(b)].parent) o.push_back(b); std::reverse(o.begin(),o.end()); hip=std::min(hip,f.bones[std::size_t(o[0])].a.y); way.push_back(o); }
        V mid; for (int l:legs) mid=mid+f.bones[std::size_t(l)].a*(1./double(n)); std::vector<int> left, right, odd; for (std::size_t i=0;i<n;++i) { const double x=f.bones[std::size_t(legs[i])].a.x; (x>S*.02 ? left : x<-S*.02 ? right : odd).push_back(int(i)); } const auto byZ=[&](int a, int b) { return f.bones[std::size_t(legs[std::size_t(a)])].a.z<f.bones[std::size_t(legs[std::size_t(b)])].a.z; }; phase.assign(n,0);
        const bool pairs=left.size()==right.size() && odd.size()<=1 && [&] { std::sort(left.begin(),left.end(),byZ); std::sort(right.begin(),right.end(),byZ); for (std::size_t i=0;i<left.size();++i) if (std::fabs(f.bones[std::size_t(legs[std::size_t(left[i])])].a.z-f.bones[std::size_t(legs[std::size_t(right[i])])].a.z)>S*.05) return false; return true; }();
        if (pairs) { const std::size_t p=left.size(); const double lag=odd.empty() ? p==2 ? .25 : p>2 ? .5+.5/double(p)*.35 : 0 : 0; for (std::size_t i=0;i<p;++i) { phase[std::size_t(left[i])]=lag*double(i); phase[std::size_t(right[i])]=lag*double(i)+(odd.empty() ? .5 : 1/3.); } for (int i:odd) phase[std::size_t(i)]=2/3.; for (std::size_t i=1;i<p;++i) gap=std::min(gap,f.bones[std::size_t(legs[std::size_t(left[i])])].a.z-f.bones[std::size_t(legs[std::size_t(left[i-1])])].a.z); }
        else { std::vector<std::pair<double,int>> round; for (std::size_t i=0;i<n;++i) { const V a=f.bones[std::size_t(legs[i])].a-mid; round.push_back({std::atan2(a.x,a.z),int(i)}); } std::sort(round.begin(),round.end()); for (std::size_t i=0;i<n;++i) phase[std::size_t(round[i].second)]=std::fmod(double(i)*(n/2)/double(n),1.); }
        const double duty=n<=2 ? .60 : n==3 ? .70 : n==4 ? .66 : .60, wish=std::min(hip*(f.flies ? .5 : pairs ? .62 : .42),gap*.80); double crouch=0, reach=wish; for (int turn=0;turn<2;++turn) for (std::size_t l=0;l<n;++l) { const auto& o=way[l]; const Bone& foot=f.bones[std::size_t(legs[l])]; const bool peg=foot.a.y-foot.b.y>.5*len(foot.b-foot.a); const V end=peg ? foot.b : foot.a, top=f.bones[std::size_t(o[0])].a, d=end-top; double L=0; V x=top; for (std::size_t j=1;j<o.size();++j) { L+=len(f.bones[std::size_t(o[j])].a-x); x=f.bones[std::size_t(o[j])].a; } if (peg) L+=len(foot.b-x); L*=.975; const double h=std::fabs(d.y), z=std::fabs(d.z);      // a leg that stands straight bends a little, and steps no further than it is long
            if (!turn) crouch=std::max(crouch,std::min(.12*hip,h-std::sqrt(std::max(0.,L*L-d.x*d.x-(z+.5*wish)*(z+.5*wish))))); else reach=std::min(reach,2*std::max(.05*hip,std::sqrt(std::max(0.,L*L-d.x*d.x-(h-crouch)*(h-crouch)))-z)); }
        pace=std::max(std::min(f.speed,std::sqrt(hip*(f.flies ? 4 : 40))),1e-3); const double seconds=reach/duty/pace; Clip c=tools_clip("Walk",seconds);
        for (int k=0;k<creature::kKeys;++k) { const double t=double(k)/creature::kKeys; const V down{0,-crouch-hip*.012*(pairs ? 1-std::cos(4*kPi*t) : 0),0}; c.root[std::size_t(k)]=down;
            for (std::size_t l=0;l<n;++l) { const auto& o=way[l]; const double p=std::fmod(t+phase[l]+2,1.), s=p<duty ? p/duty : (p-duty)/(1-duty); const bool on=p<duty; const double z=(on ? .5-s : -.5+s*s*(3-2*s))*reach, tip=on ? .24*smooth(.75,1.,s) : .24*(1-smooth(.1,.6,s)), lift=(on ? 0 : std::sin(kPi*s)*hip*.13); const Bone& foot=f.bones[std::size_t(legs[l])]; const bool peg=foot.a.y-foot.b.y>.5*len(foot.b-foot.a);      // a foot, or a leg that ends in a point
                const V to=(peg ? foot.b+V{0,lift,z} : foot.a+V{0,lift+roll(l,tip),z})-down;
                std::vector<V> x; for (int b:o) x.push_back(f.bones[std::size_t(b)].a); if (peg) x.push_back(foot.b); std::vector<Q> whole(x.size()); const std::size_t end=x.size()-1;
                // A leg that stands straight could give way to either side: its first joint goes forward, the next one back.
                if (crouch>0 && end>1) for (std::size_t j=0;j<end;++j) { double L=0; for (std::size_t i=1;i<=end;++i) L+=len(x[i]-x[i-1]); if (!j && len(x[end]-x[0])<.93*L) break; const Q q=creature::about({1,0,0},!j ? -.22 : j==1 ? .44 : -.30); for (std::size_t i=j+1;i<=end;++i) x[i]=x[j]+turned(x[i]-x[j],q); for (std::size_t i=j;i<end;++i) whole[i]=q*whole[i]; if (j==2) break; }
                for (int round=0;round<40 && len(x[end]-to)>hip*1e-5;++round) for (std::size_t j=0;j<end;++j) { const double much=round<30 ? .5 : 1; Q q=creature::between(x[end]-x[j],to-x[j]); q=Q{q.x*much,q.y*much,q.z*much,1+much*(q.w-1)}; const double h=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); q={q.x/h,q.y/h,q.z/h,q.w/h}; for (std::size_t i=j+1;i<=end;++i) x[i]=x[j]+turned(x[i]-x[j],q); for (std::size_t i=j;i<end;++i) whole[i]=q*whole[i]; }
                if (!peg) whole[end]=creature::about({1,0,0},tip); Q before; for (std::size_t j=0;j<o.size();++j) { c.turns[std::size_t(made.joint[std::size_t(o[j])])][std::size_t(k)]=creature::back(before)*whole[j]; before=whole[j]; } } }
        sway(c,1); body.clips.push_back(c);
    }
    Clip tools_clip(const char* name, double seconds) const { Clip c; c.name=name; c.seconds=seconds; c.turns.assign(body.bones.size(),std::vector<Q>(creature::kKeys)); c.root.assign(creature::kKeys,{}); return c; }
    /// What bears nothing swings along: tails, necks, arms.
    void sway(Clip& c, double much) const { int tail=0, neck=0; const auto way=[&](std::size_t i, V axis, double a, double lag, double turns=1) { creature::detail::Maker::sway(c,int(i),axis,a*much,lag,turns); }; for (std::size_t i=0;i<body.bones.size();++i) { const auto& n=body.bones[i].name; if (n.rfind("tail",0)==0) { way(i,{0,1,0},.06+.02*tail,tail*.7); ++tail; } else if (n.rfind("neck",0)==0) { way(i,{1,0,0},.03,neck*.5,2); ++neck; }
            else if (n.rfind("arm",0)==0 && f.webs.empty()) { const bool top=n.size()>3 && body.bones[std::size_t(body.bones[i].parent)].name.rfind("arm",0)!=0; way(i,{1,0,0},top ? .22 : .05,body.bones[i].at.x>0 ? 1.5 : 1.5+kPi); } } }
    void rest() { Clip c=tools_clip("Idle",5.5); sway(c,.5); body.clips.push_back(c);
        if (legs.empty() && !f.flies) {      // no legs: a wave runs down the trunk
            const auto& o=flesh.chain[0]; const double L=o.length, k=2*kPi/(L*.6); Clip w=tools_clip("Walk",L*.6/std::max(f.speed,1e-3)); double was[creature::kKeys]{}; const bool fore=f.bones[0].a.z<f.bones[std::size_t(o.bones.back())].b.z; for (std::size_t i=0;i<o.bones.size();++i) for (int q=0;q<creature::kKeys;++q) { const double at=o.way[i]*(fore ? 1 : -1), a=.42*std::cos(k*at+2*kPi*q/creature::kKeys)*(o.bones[i]==head ? .4 : 1); w.turns[std::size_t(made.joint[std::size_t(o.bones[i])])][std::size_t(q)]=creature::about({0,1,0},a-was[q]); was[q]=a; } body.clips.insert(body.clips.begin(),w); }
        if (f.flies) for (const char* name:{"Fly","Glide"}) { const bool glide=name[0]=='G'; double span=0; for (const auto& b:f.bones) span=std::max(span,std::fabs(b.b.x)); Clip w=tools_clip(name,glide ? 4 : std::clamp(.42*std::sqrt(span*2),.12,2.2)); std::vector<char> done(f.bones.size(),0); for (const auto& e:f.webs) for (int r:e.rays) { std::vector<int> o; for (int b=r;b>=0 && !trunk[std::size_t(b)];b=f.bones[std::size_t(b)].parent) o.push_back(b); std::reverse(o.begin(),o.end()); for (std::size_t j=0;j<o.size();++j) if (!done[std::size_t(o[j])]) { done[std::size_t(o[j])]=1; creature::detail::Maker::sway(w,made.joint[std::size_t(o[j])],{0,0,1},(f.bones[std::size_t(o[j])].b.x>0 ? 1 : -1)*(glide ? .03 : j ? .30/double(j) : .55),double(j)*.6); } } if (!glide) for (int k=0;k<creature::kKeys;++k) w.root[std::size_t(k)]={0,-.05*span*std::sin(2*kPi*k/creature::kKeys+.6),0}; body.clips.push_back(w); }
    }

    void tell() {
        for (const auto& t:f.told) { if (t.turns.size()!=f.bones.size() || t.root.size()!=std::size_t(creature::kKeys)) continue; Clip c=tools_clip(t.name.c_str(),t.seconds); c.root=t.root; std::vector<char> done(body.bones.size(),0);
            for (std::size_t i=0;i<f.bones.size();++i) { const auto j=std::size_t(made.joint[i]); if (done[j] || (f.bones[i].parent>=0 && made.joint[std::size_t(f.bones[i].parent)]==int(j))) continue; done[j]=1; c.turns[j]=t.turns[i]; } bool had=false; for (auto& o:body.clips) if (o.name==c.name) { o=c; had=true; } if (!had) body.clips.push_back(c); } }

    /// An arm may have its joint at the axis of the trunk. What of it lies in the flesh of the trunk cannot swing there: it stands still, and the arm turns where it comes out of the skin, and goes with that part of the trunk whose skin it is.
    void settle(const std::vector<char>& lone) {
        if (!f.webs.empty()) return; std::vector<std::vector<int>> of(flesh.chain.size()); for (int i:flesh.all) of[std::size_t(flesh.pieces[std::size_t(i)].chain)].push_back(i); std::vector<char> still(body.bones.size(),0); std::vector<std::pair<int,int>> hang;
        for (std::size_t c=1;c<flesh.chain.size();++c) { const auto& o=flesh.chain[c]; if (!lone[c] || o.of<0 || !limbOf[c] || !trunk[std::size_t(f.bones[std::size_t(o.bones[0])].parent)]) continue; bool bears=false; for (std::size_t i=0;i<f.bones.size();++i) if (f.bones[i].stands) for (int b=int(i);b>=0;b=f.bones[std::size_t(b)].parent) bears|=b==o.bones[0]; if (bears) continue;
            for (int b:o.bones) { const V root=f.bones[std::size_t(b)].a, tip=f.bones[std::size_t(b)].b; const int j=made.joint[std::size_t(b)]; const auto& on=of[std::size_t(o.of)]; if (flesh.at(root,on)>0) break;
                if (flesh.at(tip,on)>0) { double in=0, out=1; for (int i=0;i<20;++i) { const double t=.5*(in+out); (flesh.at(mix(root,tip,t),on)<0 ? in : out)=t; } if (b==o.bones[0] || made.joint[std::size_t(f.bones[std::size_t(b)].parent)]!=j) { const V place=mix(root,tip,in); body.bones[std::size_t(j)].at=place; hang.push_back({j,made.joint[std::size_t(flesh.pieces[std::size_t(flesh.nearest(place,on))].bone)]}); } break; }
                bool next=false; for (const auto& q:body.bones) next|=q.parent==j; if (!next) break; still[std::size_t(j)]=1; } }
        for (auto& c:body.clips) for (std::size_t j=0;j<body.bones.size();++j) if (still[j]) { for (std::size_t q=j+1;q<body.bones.size();++q) if (body.bones[q].parent==int(j)) for (std::size_t k=0;k<c.turns[j].size();++k) c.turns[q][k]=c.turns[j][k]*c.turns[q][k]; for (auto& t:c.turns[j]) t={}; }
        for (const auto& [j,up]:hang) if (up<j) body.bones[std::size_t(j)].parent=up;
    }

    /// How many faces a chain asks of the tree of cubes.
    double asks(std::size_t c) const { double s=0; for (int i:flesh.chain[c].bones) { const Bone& b=f.bones[std::size_t(i)]; s+=2*kPi*len(b.b-b.a)/std::max(.5*(b.ra+b.rb)*std::min(1.,b.flat),1e-12)/(.44*.44)*4.5; } return s; }
    /// Limbs that get their skin along the bones and not from the cubes. There are bodies with so many long thin limbs that the cubes would have to be coarser than a leg is thick, and pieces of legs would be missing;
    /// and there are toes that lie across the toes of the other foot at rest: cut from one skin, one of them would lose its root to the other.
    std::vector<char> alone(double most) const {
        const std::size_t n=flesh.chain.size(); std::vector<std::vector<int>> of(n); for (int i:flesh.all) of[std::size_t(flesh.pieces[std::size_t(i)].chain)].push_back(i);
        const auto through=[&](std::size_t a, std::size_t b) { const double least=std::min(flesh.chain[a].apart,flesh.chain[b].apart); if (least<=0 || flesh.chain[a].of==int(b) || flesh.chain[b].of==int(a)) return false; for (int i:of[a]) { const auto& p=flesh.pieces[std::size_t(i)]; for (int k:of[b]) { const auto& q=flesh.pieces[std::size_t(k)]; if (len(p.mid-q.mid)>p.reach+q.reach) continue; for (int t=0;t<=12;++t) { const V x=mix(p.cone.a,p.cone.b,t/12.); if (toCone(q.cone,x)<kTouch*p.small && flesh.gap(x,int(a),int(b))>.9*least) return true; } } } return false; };
        std::vector<char> out(n,0), stays(n,0); stays[0]=1; const auto keep=[&](int bone) { if (bone>=0) for (int c=flesh.chainOf[std::size_t(bone)];c>=0;c=flesh.chain[std::size_t(c)].of) stays[std::size_t(c)]=1; }; for (const auto& e:f.eyes) keep(e.bone); keep(f.mouth.bone); keep(head); for (const auto& p:f.plates) keep(p.bone); for (std::size_t c=0;c<n;++c) if (trunk[std::size_t(flesh.chain[c].bones[0])]) keep(flesh.chain[c].bones[0]);
        const auto lift=[&](std::size_t c) { out[c]=1; for (std::size_t k=c+1;k<n;++k) if (flesh.chain[k].of>=0 && out[std::size_t(flesh.chain[k].of)]) out[k]=1; };      // and all that grows from it
        // A limb rooted deep in the flesh of a trunk much thicker than itself: cut from one skin, it would take a piece of the flank with it at every swing.
        for (std::size_t c=1;c<n;++c) { const auto& q=flesh.chain[c]; if (!stays[c] && !out[c] && q.thick<kBuried*flesh.chain[std::size_t(q.of)].thick && flesh.at(f.bones[std::size_t(q.bones[0])].a,of[std::size_t(q.of)])<-1.5*q.thick) lift(c); }
        for (std::size_t c=1;c<n;++c) if (!stays[c] && !out[c] && flesh.chain[c].thick<kSlim*flesh.chain[std::size_t(flesh.chain[c].of)].thick) for (std::size_t o=0;o<n && !out[c];++o) if (o!=c && !out[o] && (through(c,o) || through(o,c))) lift(c);
        for (;;) { double all=0, best=0; std::size_t at=0; for (std::size_t c=0;c<n;++c) { if (out[c]) continue; const double a=asks(c); all+=a; const double own=a/std::max(flesh.chain[c].length,1e-12); if (!stays[c] && own>best) { best=own; at=c; } } if (all<most*kCrowd || !at) return out; lift(at); }      // the thinnest first
    }
    static constexpr double kSlim=.2;
    static constexpr double kBuried=.5;
    static constexpr double kTouch=.3;      // of its half width: how near the middle of one limb comes to the skin of the other
    static constexpr double kCrowd=2.2;      // above it the cubes grow past three quarters of half a limb
    /// The skin of such a limb: rings round its bones, closer at the joints, and a round end.
    void sleeve(std::size_t c, Mesh& m) const {
        std::vector<int> own; for (int i:flesh.all) if (flesh.pieces[std::size_t(i)].chain==int(c)) own.push_back(i); const auto& bones=flesh.chain[c].bones; constexpr int k=10; std::vector<int> before; V u;
        const auto put=[&](V p, V out, const Bone& b) { const double e=.1*std::min(b.ra,b.rb)*std::min(1.,b.flat); p=flesh.lay(p,e,4,own); m.at.push_back(p); const V n=flesh.slope(p,e,own); m.normal.push_back(dot(n,out)>-.2 ? n : out); m.piece.push_back(flesh.nearest(p,own)); return int(m.at.size())-1; };
        const auto ring=[&](V at, V d, const Bone& b, double half) { u=unit(u-d*dot(u,d)); const V w=cross(d,u); std::vector<int> now; for (int i=0;i<k;++i) { const double a=2*kPi*i/k; const V out=u*std::cos(a)+w*std::sin(a); const V up=unit(b.up-d*dot(b.up,d)); const double y=dot(out,up); now.push_back(put(at+out*(half/std::sqrt(std::max(1-y*y+y*y/(b.flat*b.flat),1e-9))),out,b)); } if (!before.empty()) for (int i=0;i<k;++i) { const int o=(i+1)%k; m.faces.push_back({before[std::size_t(i)],before[std::size_t(o)],now[std::size_t(i)]}); m.faces.push_back({now[std::size_t(i)],before[std::size_t(o)],now[std::size_t(o)]}); } before=now; };
        for (std::size_t j=0;j<bones.size();++j) { const Bone& b=f.bones[std::size_t(bones[j])]; const double l=std::max(len(b.b-b.a),1e-12); const V d=unit(b.b-b.a); if (!j) { u=std::fabs(d.y)<.8 ? V{0,1,0} : V{0,0,1}; }
            const auto thick=[&](double t) { return mix(b.ra,b.rb,t); }; const double near_=std::min(.3,1.2*std::max(b.ra,b.rb)/l); const int steps=int(std::clamp(l*(1-2*near_)/(5*std::max(.5*(b.ra+b.rb),1e-12)),1.,6.));
            V from=d; if (j) from=unit(d+unit(f.bones[std::size_t(bones[j-1])].b-f.bones[std::size_t(bones[j-1])].a)); if (!j) { ring(b.a,d,b,b.ra*.6); const V tip=b.a-d*(b.ra*.3); const int p=put(tip,d*-1,b); for (int i=0;i<k;++i) m.faces.push_back({p,before[std::size_t((i+1)%k)],before[std::size_t(i)]}); } else ring(mix(f.bones[std::size_t(bones[j-1])].b,b.a,.5),from,b,b.ra);
            for (int i=0;i<=steps;++i) { const double t=near_+(1-2*near_)*i/steps; ring(b.a+d*(l*t),d,b,thick(t)); }
            if (j+1==bones.size()) { const double e=b.rb*std::min(1.,b.flat); ring(b.b,d,b,b.rb); ring(b.b+d*(e*.6),d,b,b.rb*.8); ring(b.b+d*(e*.9),d,b,b.rb*.44); const int p=put(b.b+d*e,d,b); for (int i=0;i<k;++i) m.faces.push_back({before[std::size_t(i)],before[std::size_t((i+1)%k)],p}); } }
    }

    // ---- all together
    static constexpr int kNear=21000, kAll=29500;      // faces close by: of the skin, and of it with sheets, claws, eyes and lids
    Made make(double detail_) {
        joints(); gaze();
        { std::vector<Flesh::Ring> dug; for (const auto& e:eyes) { const V d=unit(e.look), x=unit(cross(std::fabs(d.y)<.9 ? V{0,1,0} : V{0,0,1},d)), y=cross(d,x); bool under=false; for (int i=0;i<9 && !under;++i) { const double a=2*kPi*i/8, t=i<8 ? .8 : 0; under=flesh.at(e.at+(d*std::cos(t)+(x*std::cos(a)+y*std::sin(a))*std::sin(t))*e.r)<0; } if (under) dug.push_back({e.at,d,e.r}); } flesh.sockets=std::move(dug); }      // only where something does lie over it
        std::vector<Focus> focus; for (const auto& e:eyes) focus.push_back({e.at,e.r*2.2,e.r*.42}); if (f.mouth.ring) focus.push_back({mouth.at,f.mouth.wide*.75,f.mouth.wide*.085});
        // What does not belong to the skin comes to it, and all of it together stays within what the scene draws of an animal.
        double more=0; for (const auto& w:f.sails) more+=48*std::clamp(4.*double(w.edge.size()),12.,28.)*std::min(1.,6./double(f.sails.size())); more+=1100.*double(eyes.size())+120.*double(f.horns.size()); const int most=int(std::clamp(kAll-more,.5*kNear,double(kNear))*std::min(1.,detail_/1.5)); const auto lone=alone(most); Mesh sleeves; double guess=0; std::vector<int> cubes; std::size_t limbs=0; for (std::size_t c=0;c<lone.size();++c) if (lone[c]) sleeve(c,sleeves); else { guess+=asks(c); ++limbs; } for (int i:flesh.all) if (!lone[std::size_t(flesh.pieces[std::size_t(i)].chain)]) cubes.push_back(i);
        const int left=std::max(most/3,most-int(sleeves.faces.size())); const double much=std::max(smooth(8.,20.,double(limbs)),smooth(1.,4.,guess/(left*3.2))), cell=.44*std::max(1.,std::sqrt(guess/(left*mix(3.2,.8,much))));
        // Many thin limbs side by side ask for a million faces between them: there the cubes stay larger, and what grows together is cut (sever).
        const double crowd=mix(.45,1.1,much); Mesh m=Mesher(flesh,focus,cell,crowd,cubes).make(); if (const double have=double(m.faces.size());have>left*mix(5.,7.,much) || have<left*.6) m=Mesher(flesh,focus,cell*std::max(.12,std::sqrt(have/left/(have<left ? 1.5 : 3))),crowd,cubes).make(); sever(m,flesh); crumbs(m); if (int(m.faces.size())>left) { m.faces=fewer(m.at,m.normal,std::move(m.faces),left); crumbs(m); } lies(m);
        prune(m); const std::size_t sleeved=m.at.size(); { const int n=int(m.at.size()); m.at.insert(m.at.end(),sleeves.at.begin(),sleeves.at.end()); m.normal.insert(m.normal.end(),sleeves.normal.begin(),sleeves.normal.end()); m.piece.insert(m.piece.end(),sleeves.piece.begin(),sleeves.piece.end()); for (auto t:sleeves.faces) { for (int& v:t) v+=n; m.faces.push_back(t); } }
        std::vector<std::array<std::pair<int,float>,4>> hung; weigh(m,sleeved,hung); std::vector<float> open; const double wide=S*.22; for (std::size_t i=0;i<m.at.size();++i) { const V p=m.at[i], n=m.normal[i]; open.push_back(float(std::clamp(.5+.5*std::min(flesh.at(p+n*wide)/wide,flesh.at(p+n*wide*.4)/(wide*.4)),.25,1.))); }
        // Scutes and folds large enough for the mesh; the finer ones are in the pictures.
        std::vector<double> edge(m.at.size(),0); for (const auto& t:m.faces) for (int k=0;k<3;++k) edge[std::size_t(t[std::size_t(k)])]=std::max(edge[std::size_t(t[std::size_t(k)])],len(m.at[std::size_t(t[std::size_t(k)])]-m.at[std::size_t(t[std::size_t((k+1)%3)])])); const creature::detail::Relief relief(g,S); std::vector<V> at=m.at; for (std::size_t i=0;i<at.size();++i) { double calm=1; for (const auto& e:eyes) calm=std::min(calm,smooth(1.7,3.4,len(at[i]-e.at)/e.r)); if (f.mouth.beak) calm*=1-made.face[i]; for (const auto& q:f.plates) { const Bone& b=f.bones[std::size_t(q.bone)]; const V d=b.b-b.a, w=at[i]-b.a; const double t=dot(w,d)/std::max(dot(d,d),1e-12); const V o=w-d*t; if (t>-.15 && t<1.15 && dot(unit(o),unit(q.out-d*(dot(q.out,d)/std::max(dot(d,d),1e-12))))>std::cos(std::min(q.wide*1.05,3.1))) calm=0; } float gap, who; at[i]=at[i]+m.normal[i]*(calm*(1-.85*made.limb[i])*relief.at(m.at[i],m.normal[i],float(edge[i]),gap,who)); if (!f.flies && !legs.empty() && at[i].y>-S*.04) at[i].y=std::max(at[i].y,S*.002); }
        std::vector<std::vector<std::array<int,3>>> copies{m.faces}; for (int want:{3000,1000,300}) copies.push_back(fewer(m.at,m.normal,copies.back(),want));
        Atlas atlas(f,flesh,m); std::vector<Cut> cuts; for (const auto& c:copies) cuts.push_back(atlas.cut(c)); std::vector<const Cut*> all; for (const auto& c:cuts) all.push_back(&c); atlas.size(all);
        // Lips, nostrils: where the pictures and the jaw look for them.
        if (head>=0) { const Bone& b=f.bones[std::size_t(head)]; const V d=unit(b.b-b.a), u=unit(V{0,1,0}-d*d.y); body.headAt=b.a; body.mouth=b.a+d*(.7*g.skull)-u*(.12*g.skull); if (g.cover!=Cover::chitin && !f.mouth.beak) for (int side:{1,-1}) body.nostrils.push_back(onto(b.b+d*(b.rb*.55)+u*(b.rb*.45)+V{side*b.rb*.55,0,0},g.skull*.02)); } else { body.headAt={0,1e6,0}; body.mouth=mouth.at; }
        flesh.sockets.clear(); lids(); hard(); std::size_t claws=0; for (const auto& t:tools.thin) claws+=t.kind==300;
        for (int l=0;l<creature::kCopies;++l) { std::vector<Sheet> o; Sheet s; s.what=0; s.limb=kMesh; for (const auto& k:cuts[std::size_t(l)].corners) { const auto i=std::size_t(k.point); Point p; p.p=at[i]; p.n=m.normal[i]; p.open=open[i]; atlas.place(k,p.u,p.v); for (int q=0;q<4;++q) { p.joint[q]=std::uint8_t(hung[i][std::size_t(q)].first); p.weight[q]=hung[i][std::size_t(q)].second; } s.points.push_back(p); } s.faces=cuts[std::size_t(l)].faces; o.push_back(std::move(s));
            for (const auto& w:webs) { o.push_back(l ? coarser(w,l==1 ? 2 : l==2 ? 3 : 6,l==1 ? 2 : l==2 ? 4 : 8) : w); sides(o.back()); }
            for (const auto& t:tools.thin) { const bool claw=t.kind==300; if (l==3 && t.what!=3) continue; if (l==2 && t.kind>=200) continue; const int R=int(t.rows.size())-0, C=int(t.rows[0].size())-1; const double k=l==0 ? claw && claws>16 ? .5 : 1 : l==1 ? .5 : l==2 ? .3 : .2; o.push_back(tools.plain(t,l || claw ? std::max(claw ? 4 : 3,int(R*k)) : R,l || (claw && claws>16) ? std::max(4,int(C*std::max(k,.4))/2*2) : C)); if (t.kind>=200) o.back().limb=t.kind; if (t.kind==210) { o.back().long_*=2.2; o.back().round*=2.2; } if (claw) { o.back().long_*=1.8; o.back().round*=1.8; } if (t.what!=3 && t.kind!=210) creature::detail::Weld::whole(o.back()); }
            if (l<3) for (const auto& e:eyes) { auto q=e; q.bone=made.joint[std::size_t(e.bone)]; o.push_back(tools.ball(q,l==0 ? (eyes.size()>8 ? 14 : 20) : l==1 ? 12 : 8,l==0 ? 1 : 2)); } body.copies.push_back(std::move(o)); }
        walk(); rest(); tell(); settle(lone); V lo{1e9,1e9,1e9}, hi=lo*-1; for (const auto& s:body.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
        body.length=hi.z-lo.z; body.tall=hi.y-std::min(lo.y,0.); body.wide=hi.x-lo.x; body.speed=pace>0 && f.told.empty() ? pace : f.speed; body.size=S; body.genome=g; body.grown=true; made.charts=atlas.charts; made.cuts=std::move(cuts); made.mouth=mouth; return std::move(made);
    }
    /// Both sides of a thin skin are cut into the same triangles: cut the other way round, one side would show through the other as soon as the skin bends.
    static void sides(Sheet& s) { for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const int q=i*s.cols+j, w=q+s.cols; if (j<(s.cols-1)/2) { s.faces.push_back({q,w,q+1}); s.faces.push_back({q+1,w,w+1}); } else { s.faces.push_back({q,w,w+1}); s.faces.push_back({q,w+1,q+1}); } } }
    static Sheet coarser(const Sheet& s, int r, int c) { Sheet o=s; o.points.clear(); std::vector<int> R, C; for (int i=0;i<s.rows-1;i+=r) R.push_back(i); R.push_back(s.rows-1); const int half=(s.cols-1)/2; for (int j=0;j<half;j+=c) C.push_back(j); C.push_back(half); for (int k=int(C.size())-2;k>=0;--k) C.push_back(s.cols-1-C[std::size_t(k)]); o.rows=int(R.size()); o.cols=int(C.size()); for (int i:R) for (int j:C) o.points.push_back(s.points[std::size_t(i*s.cols+j)]); return o; }
    /// Points no face has any more are left out.
    /// Flesh that would go into the ground a body rests on lies flat on it: the round end of a trunk that stands upright, a belly.
    void lies(Mesh& m) const { for (std::size_t i=0;i<m.at.size();++i) if (V& p=m.at[i]; p.y<f.ground) { p.y=f.ground; m.normal[i]=V{0,-1,0}; } }
    /// What the cut between limbs that touch leaves over: closed bits shorter than their limb is thick.
    void crumbs(Mesh& m) const {
        std::vector<int> up(m.at.size()); for (std::size_t i=0;i<up.size();++i) up[i]=int(i); const auto root=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]=up[std::size_t(up[std::size_t(i)])]; return std::size_t(i); }; for (const auto& t:m.faces) for (int k=1;k<3;++k) up[root(t[0])]=int(root(t[std::size_t(k)]));
        struct Bit { V lo{1e36,1e36,1e36}, hi{-1e36,-1e36,-1e36}; double thick=1e36; int faces=0; }; std::map<std::size_t,Bit> all; for (const auto& t:m.faces) ++all[root(t[0])].faces; for (const auto& t:m.faces) for (int v:t) { Bit& o=all[root(v)]; const V p=m.at[std::size_t(v)]; o.lo={std::min(o.lo.x,p.x),std::min(o.lo.y,p.y),std::min(o.lo.z,p.z)}; o.hi={std::max(o.hi.x,p.x),std::max(o.hi.y,p.y),std::max(o.hi.z,p.z)}; const Bone& b=f.bones[std::size_t(flesh.pieces[std::size_t(m.piece[std::size_t(v)])].bone)]; o.thick=std::min(o.thick,b.ra+b.rb); }
        if (all.size()>1) std::erase_if(m.faces,[&](const auto& t) { const Bit& o=all[root(t[0])]; return o.faces<10 || len(o.hi-o.lo)<o.thick; });      // of fewer faces nothing round can be made
    }
    static void prune(Mesh& m) { std::vector<int> to(m.at.size(),-1); Mesh o; for (auto& t:m.faces) for (int& v:t) { int& q=to[std::size_t(v)]; if (q<0) { q=int(o.at.size()); o.at.push_back(m.at[std::size_t(v)]); o.normal.push_back(m.normal[std::size_t(v)]); o.piece.push_back(m.piece[std::size_t(v)]); } v=q; } o.faces=std::move(m.faces); m=std::move(o); }
};
} // namespace detail

/// detail: as creature::make(), 1.5 for a desktop, 1 for a phone.
inline Made make(const Form& f, double detail=1.5) { return detail::Maker(f).make(detail); }

} // namespace aiverse::genesis::integument

#pragma once
// GENESIS: what a body that grew (Soma.h) can show of what it feels, and the movements it shows it with. Nobody told these bodies apart before: there is no arm, neck or tail here by name.
// What bears weight stays where it stands; what lies beyond it towards the brain is turned to look, threaten or hide, what lies behind it is wagged or tucked in, and limbs that carry nothing speak.
//
//   signals::Body s=signals::bodyOf(body,site,senses,{...});  Manner m=signals::manner(s);      // Signals.h: with what each feeling is shown
//   for (const auto& q:moodsoma::moods(body,m)) ...                                             // where every rod is, key by key; IntegumentSoma.h makes clips of them
//
// All turns stay within the limits the joints grew with; a crouch goes as deep as the legs still hold their feet where they were and no part of the trunk meets the ground.
#include "LocomotionPose.h"
#include "Signals.h"

#include <array>
#include <string>
#include <vector>

namespace aiverse::genesis::signals {
/// What a body does not tell of itself. hands: chains of the limbs that hold; foe: weight of who hunts it against its own; hears: it has something to call with.
struct Ways { std::vector<int> hands; double band=1, foe=0; bool voice=true; };
/// A body that grew, as Signals.h asks for it.
inline Body bodyOf(const soma::Body& b, senses::Site at, const senses::Senses& feels, const Ways& ways={}) {
    using soma::len; Body o; o.site=at; o.sense=feels; o.share=senses::shares(feels); const auto wide=[](const soma::Rod& r) { return .25*(r.wideA+r.wideB+r.highA+r.highB); };
    int head=b.mouth.rod; for (std::size_t i=0;i<b.rods.size();++i) if (b.rods[i].kg[soma::nerve]>b.rods[std::size_t(head)].kg[soma::nerve]) head=int(i); const auto& h=b.rods[std::size_t(head)]; const auto& coat=b.coats[std::size_t(head)];
    o.tall=std::max(b.height,b.length); o.kg=b.mass; o.head=std::max(2*wide(h),std::min(len(h.b-h.a),4*wide(h))); o.speed=std::max({b.life.run,b.life.walk,b.life.swim,b.life.fly,.05}); o.warm=b.life.warm>.5; o.soft=!b.stuff.chitin && coat.cover!=soma::Cover::plates && coat.cover!=soma::Cover::scales && coat.cover!=soma::Cover::feathers && b.mouth.wide>0;
    std::vector<char> stands(b.rods.size(),0), flies(b.rods.size(),0); for (const auto& t:b.ground) stands[std::size_t(t.rod)]=1; for (std::size_t i=b.rods.size();i-->1;) if (stands[i]) stands[std::size_t(b.rods[i].parent)]=1;
    // Skin stretched on limbs of who flies is a wing; on the trunk it is a crest, and one that is not needed for swimming can be laid down and raised.
    for (const auto& w:b.membranes) { double out=0; for (std::size_t i=0;i<w.edge.size() && i<w.rim.size();++i) out=std::max(out,len(w.rim[i]-w.edge[i])); bool limb=false; double span=0; for (int r:w.rods) { limb|=b.rods[std::size_t(r)].order>0; flies[std::size_t(r)]=1; if (b.rods[std::size_t(r)].order>0) span+=len(b.rods[std::size_t(r)].b-b.rods[std::size_t(r)].a); } if (limb) o.wings=std::max(o.wings,span); else o.crest=std::max(o.crest,out); }
    // Hair stands up by itself on who has hair: a collar as deep as it is long.
    for (std::size_t i=0;i<b.rods.size();++i) if (!b.rods[i].order && (b.coats[i].cover==soma::Cover::fur || b.coats[i].cover==soma::Cover::feathers)) o.ruff=std::max(o.ruff,b.coats[i].length);
    double thickest=0; for (const auto& r:b.rods) if (!r.order) thickest=std::max(thickest,wide(r)); double back=0;
    for (std::size_t i=0;i<b.rods.size();++i) { const auto& r=b.rods[i]; if (r.order!=1 || r.link!=0 || stands[i] || flies[i]) continue; double l=0; bool bone=false, holds=false; for (const auto& q:b.rods) if (q.chain==r.chain) { l+=len(q.b-q.a); bone|=q.hardT>0; } holds=std::find(ways.hands.begin(),ways.hands.end(),r.chain)!=ways.hands.end();
        double hard=0, kg=0; for (const auto& q:b.rods) if (q.chain==r.chain) { hard+=q.kg[soma::hard]; kg+=q.mass; } if (hard>.8*kg) { o.horns=std::max(o.horns,l); continue; } if (bone || holds) o.arms=std::max(o.arms,l); if (!bone || holds) { o.feelers=std::max(o.feelers,bone ? 0. : l); o.grips=true; } }
    for (const auto& q:b.senses) { const auto& r=b.rods[std::size_t(q.rod)]; if (q.what==soma::Feels::sound && r.order>1) o.ears=std::max(o.ears,len(r.b-r.a)); if (q.what==soma::Feels::field && at.water) o.field=.5*o.tall; }
    // The trunk behind the last leg.
    { double rear=0; bool any=false; const double way=(h.a+h.b).z*.5>=b.centre.z ? 1 : -1; for (const auto& t:b.ground) { const double z=way*t.at.z; rear=any ? std::min(rear,z) : z; any=true; } for (std::size_t i=0;i<b.rods.size();++i) if (!b.rods[i].order && any && int(i)!=head && wide(b.rods[i])<.75*thickest) for (const auto& p:{b.rods[i].a,b.rods[i].b}) back=std::max(back,rear-way*p.z); o.tail=back; }
    // A mouth that bites strikes as well: half of what it opens, as far as it is worth more than its owner's food needs.
    if (b.mouth.jaws>0 && b.mouth.bite>0) o.teeth=.22*b.mouth.gape*std::min(1.,b.mouth.bite/(3*b.mass*9.8*std::pow(std::max(b.mass,1e-3)/60,-1/3.)));
    if (b.stuff.chitin) for (int c:ways.hands) for (const auto& r:b.rods) if (r.chain==c) o.claws=std::max(o.claws,.3*len(r.b-r.a)); double shut=0, all=0; for (std::size_t i=0;i<b.rods.size();++i) if (!b.rods[i].order) { const double kg=b.rods[i].mass; all+=kg; if (b.coats[i].cover==soma::Cover::plates) shut+=kg*b.coats[i].share; } if (all>0 && shut>.4*all) o.shell=.1*o.tall;
    int eyes=0; double off=0, big=0; for (const auto& q:b.senses) if (q.what==soma::Feels::light && q.radius>0) { ++eyes; big=std::max(big,q.radius); off+=std::acos(std::clamp(soma::unit(q.look).z,-1.,1.)); } o.eyes=eyes; o.off=eyes>1 ? off/eyes : 0; o.ring=b.fold>1 && eyes>2; o.sense.eye=eyes ? std::max(big,o.sense.eye) : 0; o.voice=ways.voice; o.band=std::max(1.,ways.band); o.foe=ways.foe; return o;
}
} // namespace aiverse::genesis::signals

namespace aiverse::genesis::moodsoma {
using locomotion::Placed; using locomotion::Turn; using soma::V;
inline constexpr int kKeys=24;      // creature::kKeys
enum Which : unsigned { kGreet=1, kThreat=2, kFear=4, kPlay=8, kRest=16, kAll=31 };
struct Mood { std::string name; double seconds=1; std::array<std::vector<Placed>,kKeys> at; double miss=0, under=0; };      // m: how far a foot that bears is from its place, and how far the lowest of the body is below where it is lowest at rest

namespace detail {
using locomotion::detail::Mat; using locomotion::detail::by; using locomotion::detail::times; using locomotion::detail::about;
inline double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline Mat back(const Mat& m) { return {V{m[0].x,m[1].x,m[2].x},V{m[0].y,m[1].y,m[2].y},V{m[0].z,m[1].z,m[2].z}}; }
/// One joint on the way from what stands to what is turned; sign: -1 where the way goes up the tree, so that the joint has to turn the other way.
struct Joint { int rod=0; double sign=1; };
struct Free { locomotion::detail::Limb limb; double side=0, long_=0; };

struct Pose {
    const soma::Body& b; std::vector<locomotion::detail::Limb> legs; std::vector<Free> arms; std::vector<Joint> front, rear, ears; int hold=0, head=0; bool lies=true; double leg=0, fore=1, drop=0, H=1, floor=0; std::vector<Turn> t; std::vector<Placed> at; std::vector<V> rest;

    explicit Pose(const soma::Body& body, bool solid=true) : b(body), t(body.rods.size()), at(body.rods.size()) {
        const std::size_t n=b.rods.size(); H=std::max(b.height,b.length); const auto f=locomotion::frame(b); legs=locomotion::detail::limbs(b,f); leg=1e30; for (const auto& l:legs) leg=std::min(leg,l.h); if (legs.empty()) leg=0;
        // What holds the rest: the rod of the trunk most legs hang on, or the heaviest.
        std::vector<int> hangs(n,0); for (const auto& l:legs) ++hangs[std::size_t(b.rods[std::size_t(l.rods[0])].parent)]; for (std::size_t i=0;i<n;++i) if (!b.rods[i].order && (hangs[i]>hangs[std::size_t(hold)] || (hangs[i]==hangs[std::size_t(hold)] && b.rods[i].mass>b.rods[std::size_t(hold)].mass))) hold=int(i);
        head=b.mouth.rod; for (std::size_t i=0;i<n;++i) if (b.rods[i].kg[soma::nerve]>b.rods[std::size_t(head)].kg[soma::nerve]) head=int(i);
        if (b.rods[std::size_t(head)].centre.z<b.rods[std::size_t(hold)].centre.z-.1*H) fore=-1;      // a head that grew on the hind end nods the other way
        std::vector<char> onWay(n,0); front=way(hold,head,onWay);
        // legs that hang on the way to the head are not lifted by it: only what lies beyond the last of them turns
        { std::size_t from=0; int on=hold; for (std::size_t i=0;i<front.size();++i) { on=front[i].sign>0 ? front[i].rod : b.rods[std::size_t(front[i].rod)].parent; if (hangs[std::size_t(on)]) from=i+1; } front.erase(front.begin(),front.begin()+std::ptrdiff_t(from)); }
        // The end of the trunk that is farthest from the brain and bears nothing.
        { int end=-1; double far=0; for (std::size_t i=0;i<n;++i) if (!b.rods[i].order && !onWay[i] && int(i)!=hold) { const double d=soma::len(b.rods[i].b-b.rods[std::size_t(head)].b); if (d>far) { far=d; end=int(i); } } if (end>=0) { std::vector<char> w(n,0); rear=way(hold,end,w); std::size_t from=0; for (std::size_t i=0;i<rear.size();++i) { const int on=rear[i].sign>0 ? rear[i].rod : b.rods[std::size_t(rear[i].rod)].parent; if (hangs[std::size_t(on)] || onWay[std::size_t(on)]) from=i+1; } rear.erase(rear.begin(),rear.begin()+std::ptrdiff_t(from)); } }
        std::vector<char> busy(n,0); for (const auto& l:legs) for (int r:l.rods) busy[std::size_t(r)]=1; for (const auto& m:b.membranes) for (int r:m.rods) busy[std::size_t(r)]=1; for (std::size_t i=0;i<n;++i) if (onWay[i]) busy[i]=1; for (const auto& q:b.senses) if (q.what==soma::Feels::sound && b.rods[std::size_t(q.rod)].order>1) { ears.push_back({q.rod,1}); busy[std::size_t(q.rod)]=1; }
        for (std::size_t i=0;i<n;++i) { const auto& r=b.rods[i]; if (r.order!=1 || r.link!=0 || busy[i] || b.rods[std::size_t(r.parent)].order) continue; Free a; int tip=int(i); a.limb.rods.push_back(tip); for (std::size_t k=i+1;k<n;++k) if (b.rods[k].chain==r.chain && b.rods[k].parent==tip) { tip=int(k); a.limb.rods.push_back(tip); } a.limb.foot=b.rods[std::size_t(tip)].b; for (int k:a.limb.rods) a.long_+=soma::len(b.rods[std::size_t(k)].b-b.rods[std::size_t(k)].a); a.limb.h=a.long_; a.side=std::fabs(r.a.x+r.b.x)<.02*H ? 0 : r.a.x+r.b.x>0 ? 1 : -1; if (a.long_>.08*H) arms.push_back(a); }
        // How low the trunk can go before its flesh lies on the ground.
        drop=1e30; for (const auto& r:b.rods) if (!r.order) drop=std::min({drop,r.a.y-std::max(r.wideA,r.highA),r.b.y-std::max(r.wideB,r.highB)}); double ground=0; if (!b.ground.empty()) { ground=1e30; for (const auto& g:b.ground) ground=std::min(ground,g.at.y); } drop=legs.empty() ? 0 : std::max(0.,.92*(drop-ground)); lies=solid; floor=1e30; for (const auto& r:b.rods) floor=std::min({floor,r.a.y-.5*(r.wideA+r.highA),r.b.y-.5*(r.wideB+r.highB)}); begin();
    }
    std::vector<Joint> way(int from, int to, std::vector<char>& on) const {
        std::vector<int> up, down; for (int i=from;i>=0;i=b.rods[std::size_t(i)].parent) up.push_back(i); for (int i=to;i>=0;i=b.rods[std::size_t(i)].parent) down.push_back(i); while (up.size()>1 && down.size()>1 && up[up.size()-2]==down[down.size()-2]) { up.pop_back(); down.pop_back(); }
        std::vector<Joint> o; for (std::size_t i=0;i+1<up.size();++i) o.push_back({up[i],-1}); for (std::size_t i=down.size()-1;i-->0;) o.push_back({down[i],1}); for (int i:up) on[std::size_t(i)]=1; for (int i:down) on[std::size_t(i)]=1; return o; }
    /// How much deeper than at rest its lowest flesh is.
    double under(const std::vector<Placed>& q) const { double low=0; for (std::size_t i=0;i<q.size();++i) { const auto& r=b.rods[i]; low=std::max({low,floor-(q[i].a.y-.5*(r.wideA+r.highA)),floor-(q[i].b.y-.5*(r.wideB+r.highB))}); } return low; }
    void begin() { std::fill(t.begin(),t.end(),Turn{}); }
    /// Turns the far side of these joints by `much` about an axis of the body at rest, each as much as it has room. Gives what it came to.
    double turn(const std::vector<Joint>& j, V axis, double much) {
        if (j.empty() || much==0) return 0; struct Way { double* x; double lo, hi, part; }; std::vector<Way> w; double room=0;
        for (const auto& q:j) { const auto& r=b.rods[std::size_t(q.rod)]; auto& u=t[std::size_t(q.rod)]; const double go=q.sign*much; const std::array<std::pair<V,int>,3> own{{{soma::unit(r.axis),0},{r.up,1},{soma::unit(r.b-r.a),2}}}; int best=0; for (int i=1;i<3;++i) if (std::fabs(soma::dot(own[std::size_t(i)].first,axis))>std::fabs(soma::dot(own[std::size_t(best)].first,axis))) best=i;
            const double d=soma::dot(own[std::size_t(best)].first,axis); Way a{best==0 ? &u.bend : best==1 ? &u.swing : &u.twist,best==0 ? r.low : best==1 ? -r.swing : -r.twist,best==0 ? r.high : best==1 ? r.swing : r.twist,d}; const double left=go*d>0 ? a.hi-*a.x : *a.x-a.lo; if (left<=1e-6) continue; a.part=std::copysign(left,go*d); room+=left*std::fabs(d); w.push_back(a); }
        if (room<=0) return 0; const double k=std::min(.9,std::fabs(much)/room); for (auto& a:w) *a.x=std::clamp(*a.x+k*a.part,a.lo,a.hi); return k*room; }
    /// Where everything is with these turns, what holds the rest being where it was but for `shift` and `lean` (nose down, about the middle of the feet) and `yaw`.
    void place(V shift, double lean, double yaw=0) {
        V pivot; if (legs.empty()) pivot=b.rods[std::size_t(hold)].centre; else { for (const auto& l:legs) pivot=pivot+l.foot*(1./double(legs.size())); pivot.y=b.rods[std::size_t(hold)].a.y; } const Mat want=times(about({0,1,0},yaw),about({1,0,0},lean));
        auto& o=at[0]; o.a=b.rods[0].a; o.b=b.rods[0].b; o.turn=Mat{V{1,0,0},V{0,1,0},V{0,0,1}}; locomotion::detail::hang(b,t,at); const Placed is=at[std::size_t(hold)]; const V to=pivot+shift+by(want,b.rods[std::size_t(hold)].a-pivot); const Mat go=times(want,back(is.turn)); for (auto& p:at) { p.a=to+by(go,p.a-is.a); p.b=to+by(go,p.b-is.a); p.turn=times(go,p.turn); } }
    /// The feet back to where they stood. Farthest miss, m.
    double feet(V off={}) { double miss=0; for (std::size_t i=0;i<legs.size();++i) { const V to=legs[i].foot+off; double m=locomotion::detail::reach(b,legs[i],to,t,at); if (m>.03*legs[i].h) { auto was=t; for (int r:legs[i].rods) t[std::size_t(r)]={}; const double again=locomotion::detail::reach(b,legs[i],to,t,at); if (again<m) m=again; else t=was; } miss=std::max(miss,m); } return miss; }
    V shoulder(const Free& a) const { const auto& r=b.rods[std::size_t(a.limb.rods[0])]; const auto& p=at[std::size_t(r.parent)]; return p.a+by(p.turn,r.a-b.rods[std::size_t(r.parent)].a); }
    /// A free limb goes from where it is held at rest to d, in its own lengths from the shoulder (out, up, on), as far as `much` says; all of it stays above the ground.
    void arm(const Free& a, V d, double much) { const int root=a.limb.rods[0], tip=a.limb.rods.back(); const auto& on=at[std::size_t(b.rods[std::size_t(root)].parent)]; const V held=on.a+by(on.turn,a.limb.foot-b.rods[std::size_t(b.rods[std::size_t(root)].parent)].a); V to=held*(1-much)+(shoulder(a)+V{a.side*d.x,d.y,d.z}*a.long_)*much;
        if (lies) to.y=std::max(to.y,floor+.01*H+.5*b.rods[std::size_t(tip)].highB); for (int go=0;go<4;++go) { locomotion::detail::reach(b,a.limb,to,t,at); if (!lies) break; double low=0; for (int i:a.limb.rods) { const auto& r=b.rods[std::size_t(i)]; low=std::max({low,floor-(at[std::size_t(i)].b.y-.5*(r.wideB+r.highB))}); } if (low<.01*H) break; to.y+=1.5*low; } }
    /// All of it once more from the joints.
    void done(std::vector<Placed>& out) { const Placed was=at[std::size_t(hold)]; auto& o=at[0]; o.a=b.rods[0].a; o.b=b.rods[0].b; o.turn=Mat{V{1,0,0},V{0,1,0},V{0,0,1}}; locomotion::detail::hang(b,t,at); const Placed is=at[std::size_t(hold)]; const Mat go=times(was.turn,back(is.turn)); for (auto& p:at) { const V a=was.a+by(go,p.a-is.a), e=was.a+by(go,p.b-is.a); p.a=a; p.b=e; p.turn=times(go,p.turn); } out=at; }
};
} // namespace detail

/// Greet, Threat, Fear, Play, Rest, as this body does them, as far as its joints, its feet and the ground let it. ground: something solid is under it; false for who swims. which: of these.
inline std::vector<Mood> moods(const soma::Body& b, const Manner& m, bool ground=true, unsigned which=kAll) {
    using namespace manners; using detail::smooth; std::vector<Mood> out; if (!m.known || b.rods.empty()) return out; detail::Pose p(b,ground); const double pi=3.14159265358979; const V X{1,0,0}, Y{0,1,0}; const bool stands=!p.legs.empty(), round=b.fold>1; const double low=std::min(.45*p.leg,p.drop), all=std::min(.85*p.leg,p.drop);
    // The front: how: lean of what lies beyond the legs (nose down), yaw (to its left); then the tail, the ears; then where the free limbs go.
    struct Now { double down=0, lean=0, yaw=0, body=0, tail=0, lift=0, ears=0, side=0; double reach=0; V arm; double open=0; double hop=0; };
    const auto mood=[&](const char* name, double seconds, auto&& how) {
        Mood best; double least=1e30; for (double much:{1.,.65,.4,.2,0.}) for (double dip:{1.,.6,.3,0.}) { if (dip<1 && stands && best.miss>=.03*p.leg && best.under<=.02*p.H) break; Mood o; o.name=name; o.seconds=seconds; for (int k=0;k<kKeys;++k) { Now n=how(2*pi*k/kKeys,-1); n.lean*=n.lean>0 ? dip : 1; n.yaw*=std::max(.5,dip); n.lift*=dip; p.begin(); p.turn(p.front,X*p.fore,n.lean); p.turn(p.front,Y,round ? 0 : n.yaw); p.turn(p.rear,Y,n.tail); p.turn(p.rear,X*p.fore,n.lift); p.turn(p.ears,X,n.ears); p.place({n.side*.012*p.H*much,(-n.down+n.hop)*much,0},n.body*much);
                    { const double miss=p.feet({0,n.hop*much,0}); if (!(n.hop>0)) o.miss=std::max(o.miss,miss); } for (std::size_t i=0;i<p.arms.size();++i) { Now a=how(2*pi*k/kKeys,int(i)); a.reach*=dip; if (a.reach>0) p.arm(p.arms[i],a.arm,a.reach); } p.done(o.at[std::size_t(k)]); if (p.lies) { const double low=p.under(o.at[std::size_t(k)]); o.under=std::max(o.under,low); if (!stands && low>0) for (auto& q:o.at[std::size_t(k)]) { q.a.y+=low; q.b.y+=low; } } }
            double jump=0; for (int k=0;k<kKeys;++k) for (std::size_t i=0;i<b.rods.size();++i) jump=std::max(jump,soma::len(o.at[std::size_t((k+1)%kKeys)][i].b-o.at[std::size_t(k)][i].b));      // an elbow that snaps through between two keys
            const double cost=std::max(0.,jump/p.H-.3)+(stands ? std::max(0.,o.miss/p.leg-.03) : 0)+std::max(0.,o.under/p.H-.02); if (cost<least) { least=cost; best=std::move(o); } if (least<=0) break; } out.push_back(std::move(best)); };
    const auto blend=[](V a, V c, double v) { return a*(1-v)+c*v; }; const auto speaks=[&](manners::Mood q, Part part) { return .35+.65*m.use(q,part); }; using MM=manners::Mood;

    if (which&kGreet) mood("Greet",2.8,[&](double t, int i) { const double q=t/(2*pi), e=smooth(.02,.28,q)*smooth(.98,.74,q); Now n; const double nod=e*std::sin(3*t); n.lean=.10*e+.05*nod; V to{.40,-.20,.60}; double v=m.strike==Strike::Arms || i%2==0 ? e : 0;
        switch (m.meet) { case Meet::Sniff: n.lean=.55*e+.05*e*std::sin(6*t); n.down=.10*low*e; n.body=.05*e; to={.25,-.80,-.10}; break; case Meet::Touch: n.lean=.16*e; to={.05,-.12+.05*std::sin(2*t),.92}; v=e; break; case Meet::Call: n.lean=-.50*e-.05*nod; to={.45,-.55,.35}; break; case Meet::Beside: n.yaw=.60*e; v=0; break; default: if (m.strike==Strike::Horns) { n.lean=-.35*e; n.yaw=.45*e; } else if (m.strike==Strike::Teeth) n.lean=.28*e+.04*nod; }      // the weapon out of sight
        n.ears=.25*e; n.tail=.25*speaks(MM::Greet,Part::Tail)*std::sin(3*t)*e; n.reach=v; n.arm=to; return n; });
    if (which&kThreat) mood("Threat",2.2,[&](double t, int i) { const double beat=.5+.5*std::sin(2*t); Now n; n.side=std::sin(t); const bool lowers=m.strike==Strike::Horns || m.strike==Strike::Teeth; n.down=lowers ? .18*low : 0; n.body=lowers ? .06 : -.10; n.lean=m.strike==Strike::Horns ? .60+.10*beat : m.strike==Strike::Teeth ? .22+.06*beat : -.28-.06*beat; n.yaw=.06*std::sin(t); n.ears=m.strike==Strike::Teeth ? -.55 : .30; n.lift=.55*speaks(MM::Anger,Part::Tail); n.tail=.12*std::sin(t); n.reach=1; n.arm=i<2 ? V{.62,.30+.16*beat,.42} : V{.85,.10*double(i/2)+.08*std::sin(t+i),.15}; return n; });
    if (which&kFear) mood("Fear",3,[&](double t, int i) { const double shake=std::sin(6*t); Now n; n.side=.25*shake; n.down=low; n.lean=.42+.012*shake; n.yaw=m.draws ? 0 : -.7*m.shy+.10*std::sin(t); if (!stands || p.drop<.05*p.H) { n.yaw=-.9+.05*shake; n.tail=.9; }      // who cannot sink any lower coils up
        n.ears=-.6; n.lift=-.60; n.reach=1; n.arm=V{i<2 ? -.08 : .15,-.12,.40}; return n; });
    // To play is to do more than there is need for, and to say that it is not meant: the front low and the hind end up where there are four legs or more, leaps where there are two.
    if (which&kPlay) mood("Play",1.7,[&](double t, int i) { Now n; const double up=std::max(0.,std::sin(2*t)); const bool bows=p.legs.size()>2 && !round; if (bows) { n.body=.17*(1-.5*up); n.down=.35*low; n.lean=-.25; } else { n.hop=stands ? .16*p.leg*up : 0; n.down=.30*low*(1-up); n.lean=.12*(1-up); } n.yaw=.38*std::sin(t+.8); n.ears=.15; n.tail=.55*std::sin(3*t); n.lift=.30; n.side=std::sin(t); n.reach=1; const double v=.5+.5*std::sin(2*t+i*2.2); n.arm=blend({.60,-.35,.35},{.62,.35,.38},v); return n; });
    const bool watch=m.repose==Repose::Watch, cold=m.repose==Repose::Curled, hot=m.repose==Repose::Spread; if (which&kRest) mood("Rest",watch ? 8 : 7.4,[&](double t, int) { const double breath=std::sin(2*t); Now n; if (watch) { n.lean=-.12; n.yaw=.70*std::sin(t); n.ears=.20*std::sin(3*t); } else { n.down=all-.012*p.H*std::max(0.,breath); n.lean=(cold ? .50 : .22)+.012*breath; n.yaw=cold ? 1.1 : hot ? 0 : .15*std::sin(t); n.tail=cold ? 1.1 : 0; n.ears=-.2; } n.reach=1; n.arm=cold ? V{.02,-.50,.35} : hot ? V{.75,-.60,.25} : V{.28,-.62,.45}; return n; });
    return out;
}
} // namespace aiverse::genesis::moodsoma

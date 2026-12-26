#pragma once
// GENESIS: a body that grew and lived through descent (Soma.h) as the bones, muscles and organs the scene draws (Integument.h), with the movements its weight
// and muscles pay for (Locomotion.h, LocomotionPose.h). Nothing is added that the body does not have: what is only guessed at is said where it is done.
#include "Integument.h"
#include "IntegumentLimbs.h"
#include "Skeleton.h"
#include "LocomotionPose.h"
#include "SkeletonHead.h"
#include "Plumage.h"

namespace aiverse::genesis::integument {

namespace detail {
inline V vec(soma::V v) { return {v.x,v.y,v.z}; }
/// The same body with its centre of mass over the middle of the scene's axes: it grew from its front end backwards, and turned about its nose. Who has no legs follows its head, and keeps it there.
inline soma::Body centred(soma::Body b) {
    bool legs=false; for (const auto& t:b.ground) legs|=b.rods[std::size_t(t.rod)].order>0; if (!legs) return b; const soma::V off{b.centre.x,0,b.centre.z}; const auto to=[&](soma::V& v) { v=v-off; };
    for (auto& r:b.rods) { to(r.a); to(r.b); to(r.centre); } for (auto& m:b.muscles) { to(m.start); to(m.end); } for (auto& w:b.membranes) { for (auto& p:w.edge) to(p); for (auto& p:w.rim) to(p); }
    for (auto& t:b.ground) to(t.at); for (auto& e:b.senses) to(e.at); to(b.mouth.at); to(b.centre); return b;
}

struct Reader {
    const soma::Body& b; Form f; std::vector<std::vector<int>> of; std::vector<int> parent; std::vector<char> turned, finger; double pull=9.81;      // of: the bones of a rod, from its a to its b; turned: runs from b to a, for the tree starts at the other end of the trunk
    explicit Reader(const soma::Body& body) : b(body), of(body.rods.size()), parent(body.rods.size()), turned(body.rods.size(),0), finger(limbs::fingers(body)) {}

    double thick(const soma::Rod& r) const { return .25*(r.wideA+r.wideB+r.highA+r.highB); }
    /// The scene wants the tree to start behind and the head to be an end of it: if the mouth is where the first rod begins, the trunk is read from its other end.
    void root() {
        for (std::size_t i=0;i<parent.size();++i) parent[i]=b.rods[i].parent; const auto& r=b.rods[0]; const V m=vec(b.mouth.at); if (b.mouth.rod!=0 || len(m-vec(r.a))>len(m-vec(r.b))) return;
        std::vector<int> way{0}; for (;;) { int next=-1; for (std::size_t i=std::size_t(way.back())+1;i<b.rods.size();++i) if (b.rods[i].parent==way.back() && b.rods[i].order==0 && (next<0 || thick(b.rods[i])>thick(b.rods[std::size_t(next)]))) next=int(i); if (next<0) break; way.push_back(next); }
        for (std::size_t i=0;i<way.size();++i) { turned[std::size_t(way[i])]=1; parent[std::size_t(way[i])]=i+1<way.size() ? way[i+1] : -1; } }
    void bones() {
        // Rods without hard parts bend along their whole length and get several bones, as far as the scene has room.
        const std::size_t n=b.rods.size(); std::vector<int> parts(n,1); int all=int(n); for (std::size_t i=0;i<n;++i) { const auto& r=b.rods[i]; if (r.hardT<=0 && r.hardR<=0) parts[i]=std::clamp(int(soma::len(r.b-r.a)/(3*std::max(thick(r),1e-12))),1,4); else if (finger[i]) parts[i]=limbs::kLinks; all+=parts[i]-1; } while (all>kJoints-2) { std::size_t most=0; for (std::size_t i=1;i<n;++i) if (parts[i]>parts[most]) most=i; if (parts[most]<2) break; --parts[most]; --all; }
        std::vector<int> order; std::vector<char> done(n,0); while (order.size()<n) { const std::size_t before=order.size(); for (std::size_t i=0;i<n;++i) if (!done[i] && (parent[i]<0 || done[std::size_t(parent[i])])) { done[i]=1; order.push_back(int(i)); } if (order.size()==before) throw std::invalid_argument("rods in a ring"); }
        std::vector<double> swell(n,0); for (const auto& m:b.muscles) swell[std::size_t(m.to)]+=m.belly;
        for (int i:order) { const auto& r=b.rods[std::size_t(i)]; const bool back=turned[std::size_t(i)]!=0; const V a=vec(back ? r.b : r.a), e=vec(back ? r.a : r.b); const double wa=back ? r.wideB : r.wideA, we=back ? r.wideA : r.wideB, ha=back ? r.highB : r.highA, he=back ? r.highA : r.highB, lean=swell[std::size_t(i)]>0 ? .94 : 1;      // its girth holds the muscles already: a little less, and their bellies show
            int up=-1; if (const int p=parent[std::size_t(i)];p>=0) { double best=1e18; for (int k:of[std::size_t(p)]) { const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double t=std::clamp(dot(a-q.a,d)/std::max(dot(d,d),1e-18),0.,1.), far=len(a-q.a-d*t); if (far<best-1e-12) { best=far; up=k; } } }
            const int k=parts[std::size_t(i)]; const bool bends=finger[std::size_t(i)] && k==limbs::kLinks; std::array<V,limbs::kLinks+1> way; if (bends) { const auto& p=b.rods[std::size_t(r.parent)]; way=limbs::bent(a,e,vec(p.b-p.a)); } else finger[std::size_t(i)]=0;
            for (int j=0;j<k;++j) { const double x=bends ? limbs::kAt[j] : double(j)/k, y=bends ? limbs::kAt[j+1] : double(j+1)/k; Bone o; o.parent=up; o.a=bends ? way[std::size_t(j)] : mix(a,e,x); o.b=bends ? way[std::size_t(j)+1] : mix(a,e,y); o.ra=lean*(wa+(we-wa)*x); o.rb=lean*(wa+(we-wa)*y); o.flat=std::clamp((ha+he)/std::max(wa+we,1e-12),.3,3.); o.up=vec(r.up); { const double least=.003*b.length/std::min(1.,o.flat); o.ra=std::max(o.ra,least); o.rb=std::max(o.rb,least); } up=int(f.bones.size());      // nothing is drawn thinner than the skin has room for
                f.bones.push_back(o); of[std::size_t(i)].push_back(up); } }
        for (auto& o:of) if (o.size()>1 && turned[std::size_t(&o-of.data())]) std::reverse(o.begin(),o.end()); }
    int nearest(int rod, V p) const { int own=of[std::size_t(rod)][0]; double best=1e18; for (int k:of[std::size_t(rod)]) { const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double far=len(p-q.a-d*std::clamp(dot(p-q.a,d)/std::max(dot(d,d),1e-18),0.,1.)); if (far<best) { best=far; own=k; } } return own; }
    int limb(int rod) const { while (parent[std::size_t(rod)]>=0 && b.rods[std::size_t(rod)].order>0 && b.rods[std::size_t(parent[std::size_t(rod)])].order>0) rod=parent[std::size_t(rod)]; return rod; }

    void organs() {
        for (const auto& m:b.muscles) { const V a=vec(m.start), e=vec(m.end); if (m.belly<=0 || len(e-a)<m.belly) continue; const double least=std::min(thick(b.rods[std::size_t(m.from)]),thick(b.rods[std::size_t(m.to)])); f.muscles.push_back({nearest(m.from,a),nearest(m.to,e),a,e,std::min(m.belly,1.2*least)}); }
        for (const auto& s:b.senses) if (s.what==soma::Feels::light && s.radius>0) f.eyes.push_back({nearest(s.rod,vec(s.at)),vec(s.at),unit(vec(s.look)),s.radius});
        // The mouth: lips and a jaw where the head goes on in the way it looks and something closes on it, a ring otherwise.
        const auto& m=b.mouth; const V at=vec(m.at), look=unit(vec(m.look)); f.mouth.bone=nearest(m.rod,at); const Bone& h=f.bones[std::size_t(f.mouth.bone)]; bool end=true; for (const auto& q:f.bones) end&=q.parent!=f.mouth.bone || len(q.a-h.b)>h.rb*1.5; const double wide=m.wide>0 ? .5*m.wide : h.rb*.5;
        f.mouth.ring=!(m.jaws>0 && b.fold<2 && std::max(std::fabs(h.a.x),std::fabs(h.b.x))<.05*std::max(h.ra,h.rb) && end && dot(unit(h.b-h.a),look)>.5 && len(h.b-h.a)>h.rb*.8); f.mouth.at=at; f.mouth.look=look; f.mouth.wide=f.mouth.ring ? std::min(wide,.7*std::max(h.ra,h.rb)) : wide; f.mouth.bites=m.jaws>0 && m.bite>25*std::pow(b.mass,.6); f.mouth.beak=!f.mouth.ring && b.coats[std::size_t(m.rod)].cover==soma::Cover::feathers;      // 25: between those who crop and those who tear, by the bite of living beasts of a size
        if (!b.ground.empty()) { f.ground=1e30; for (const auto& t:b.ground) f.ground=std::min(f.ground,double(t.at.y)); }
        // Where it stands: the bone all that touches of one limb hangs on.
        std::vector<std::vector<int>> by(b.rods.size()); for (const auto& t:b.ground) if (b.rods[std::size_t(t.rod)].order>0) by[std::size_t(limb(t.rod))].push_back(nearest(t.rod,vec(t.at)));
        for (auto& l:by) { if (l.empty()) continue; int own=l[0]; const auto above=[&](int up, int k) { for (;k>=0;k=f.bones[std::size_t(k)].parent) if (k==up) return true; return false; }; for (int k:l) while (own>=0 && !above(own,k)) own=f.bones[std::size_t(own)].parent; if (own>=0) f.bones[std::size_t(own)].stands=true; }
        // The end of a rod is round: the flesh stands on the ground with that and not with its middle.
        for (const auto& t:b.ground) { Bone& q=f.bones[std::size_t(nearest(t.rod,vec(t.at)))]; if (b.rods[std::size_t(t.rod)].order==0 || len(q.b-vec(t.at))>len(q.a-vec(t.at))) continue; const V d=q.b-q.a; const double l=len(d), under=q.b.y-q.rb-t.at.y; if (under<0 && d.y<-.3*l) { q.b=q.b-d*std::min(.45,-under/std::max(-d.y,1e-12)); } }
        // A claw grows out of the flesh where the rod now ends, forward of it, and its tip rests on the ground.
        for (const auto& t:b.ground) if (t.grip==1) { const auto& r=b.rods[std::size_t(t.rod)]; const double w=.5*(r.wideB+r.highB); const int k=nearest(t.rod,vec(r.b)); const Bone& q=f.bones[std::size_t(k)]; const V way=unit(vec(r.b-r.a)); const V flat{way.x,0,way.z}; V d=unit(len(flat)>.2 ? flat : V{0,0,1}); const V root=q.b+d*(q.rb*.55)-V{0,q.rb*.25,0}; const double l=w*2.2, fall=std::clamp((root.y-t.at.y)/l,0.,.8); d=unit(d*std::sqrt(1-fall*fall)-V{0,fall,0}); f.horns.push_back({k,root,d,{0,-w*.3,0},l,w*.48,true}); }
        for (std::size_t i=0;i<b.rods.size();++i) { const auto& c=b.coats[i]; const auto& r=b.rods[i]; if (c.cover!=soma::Cover::plates || c.share<=.02 || c.share>.9 || c.thick<=0 || thick(r)<.01*b.length) continue;      // hard all round: that is the skin itself, and thin limbs show it in the picture alone
            for (int k:of[i]) { const Bone& q=f.bones[std::size_t(k)]; f.plates.push_back({k,vec(c.facing),std::clamp(c.share,.05,.98)*kPi,std::min(c.thick,.4*thick(r)),std::clamp(skeleton::slabsAlong(len(q.b-q.a),std::max(thick(r),1e-12),1.2),1,6)}); } }
        for (const auto& w:b.membranes) { if (w.edge.size()<2 || w.edge.size()!=w.rim.size() || w.rods.empty()) continue; Sail s; s.thick=std::max(w.thick,1e-3*b.length); for (std::size_t i=0;i<w.edge.size();++i) { s.edge.push_back(vec(w.edge[i])); s.rim.push_back(vec(w.rim[i])); int own=0; double best=1e18; for (int rod:w.rods) { const int k=nearest(rod,s.edge.back()); const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double far=len(s.edge.back()-q.a-d*std::clamp(dot(s.edge.back()-q.a,d)/std::max(dot(d,d),1e-18),0.,1.)); if (far<best) { best=far; own=k; } } s.bones.push_back(own); }
            if (w.feathered && b.life.fly>0) { double all=0, span=0; for (const auto& o:b.membranes) all+=o.area; for (std::size_t i=1;i<w.edge.size();++i) span+=soma::len(w.edge[i]-w.edge[i-1]); const auto q=plumage::wing({b.mass,all,span,w.area/std::max(span,1e-12),pull}); s.vanes=q.vanes; s.slot=q.slot; s.covered=q.covered; }
            f.sails.push_back(std::move(s)); }
        rudder();
    }
    /// The feathers of the tail: who flies on feathers grows them where the trunk ends, if it has a front and a back.
    void rudder() {
        if (b.life.fly<=0 || b.fold>1 || b.coats[0].cover!=soma::Cover::feathers) return; double all=0, span=0; V mid; int n=0; for (const auto& w:b.membranes) if (w.feathered) { all+=w.area; for (std::size_t i=0;i<w.edge.size();++i) { if (i) span+=soma::len(w.edge[i]-w.edge[i-1]); mid=mid+vec((w.edge[i]+w.rim[i])*.5); ++n; } } if (n<2 || !(span>0)) return;
        const Bone& q=f.bones[0]; const V back=unit(q.a-q.b), up=unit(q.up-back*dot(q.up,back)), side=cross(up,back); const double wide=q.ra*1.3, chord=all/span, arm=dot(q.a-mid*(1./n),back); if (arm<.3*chord) return; const auto t=plumage::fan(all,chord,arm,wide); if (t.longM<.004 || t.longM<.05*b.length) return;
        const auto v=plumage::wing({b.mass,all,t.areaM2/t.longM,t.longM,pull}); Sail s; s.fan=true; s.vanes=std::max(6,v.vanes+(v.vanes&1)); s.covered=.25; s.thick=std::max(3e-4*b.length,2e-5); constexpr int parts=6; for (int i=0;i<=parts;++i) { const double x=2.*i/parts-1, a=x*t.half; const V e=q.a-back*(.5*q.ra)+side*(.5*wide*x); s.edge.push_back(e); s.rim.push_back(e+(back*std::cos(a)+side*std::sin(a))*(t.longM+.5*q.ra)); s.bones.push_back(0); } f.sails.push_back(std::move(s)); }

    void looks() {
        auto& g=f.look; g.seed=b.seed; std::array<double,5> by{}; double hair=0, furred=0; for (std::size_t i=0;i<b.rods.size();++i) { const auto& r=b.rods[i]; const double skin=thick(r)*soma::len(r.b-r.a); by[std::size_t(b.coats[i].cover)]+=skin; if (b.coats[i].cover==soma::Cover::fur || b.coats[i].cover==soma::Cover::feathers) { hair+=skin*b.coats[i].length; furred+=skin; } }
        const auto most=soma::Cover(std::max_element(by.begin(),by.end())-by.begin()); double shell=0; for (const auto& r:b.rods) shell+=r.shell/double(b.rods.size()); const bool crust=b.stuff.chitin && shell>.5; switch (most) { case soma::Cover::fur: g.cover=Cover::fur; break; case soma::Cover::feathers: g.cover=b.life.fly>0 ? Cover::feathers : Cover::fur; break;      // GIVEN(loose): who does not fly keeps no hooks between the barbs, and the feather falls apart into threads, as on a kiwi, an emu and a cassowary [McGowan 1989]
            case soma::Cover::scales: g.cover=Cover::scales; break; case soma::Cover::plates: g.cover=crust ? Cover::chitin : Cover::scales; break; case soma::Cover::bare: g.cover=crust ? Cover::chitin : Cover::skin; break; }
        if (g.cover==Cover::fur) g.shag=hair/std::max(furred,1e-18); else if (g.cover==Cover::feathers) g.plume=.45*hair/std::max(furred,1e-18); const auto rgb=[](const std::array<double,3>& c) { return V{c[0],c[1],c[2]}; }; g.base=rgb(b.colour); g.mark=rgb(b.colour2); const double grey=.3*g.base.x+.6*g.base.y+.1*g.base.z; g.belly=creature::mix(g.base,V{1.05,1,.9}*std::min(.55,grey*2+.08),.6); g.accent=creature::mix(g.base*1.5,V{.45,.20,.07},.5); g.contrast=std::clamp(b.pattern,0.,1.);      // paler below: light from above and a pale belly even out, which hides a body [Thayer 1909; Allen et al. 2012]; the kind of marks is not in the body and goes by its number
        static constexpr Marks marks[]{Marks::stripes,Marks::spots,Marks::saddle,Marks::net,Marks::rings}; g.marks=b.pattern<.05 ? Marks::plain : marks[(b.seed>>9)%5]; g.wrinkle=std::clamp(.25+.12*std::log10(std::max(b.mass,1e-6)),.1,.8); g.gloss=b.life.water>.5 ? .45 : g.cover==Cover::chitin ? .5 : .68; 
        if (b.cloaked) { g.mark=rgb(b.colour2); g.belly=rgb(b.belly); g.accent=rgb(b.sign); g.sign=b.signShare; g.gloss=b.gloss; g.iris=rgb(b.iris); g.claw=rgb(b.horn); g.lip=rgb(b.lip); g.facing=rgb(b.face); g.faceShare=b.faceShare; g.faceBare=b.faceBare; g.muzzle=std::max(f.mouth.wide,1e-6); g.grain=std::max(b.grain,.02*b.length); static constexpr Marks told[]{Marks::plain,Marks::stripes,Marks::spots,Marks::saddle,Marks::net}; g.marks=told[std::clamp(b.marks,0,4)]; }      // Cloak.h
        g.hunts=f.mouth.bites; g.eyes=int(f.eyes.size()); f.speed=std::max({b.life.walk,.02*std::sqrt(9.81*std::max(b.length,1e-6))}); f.flies=b.life.fly>0;
    }
    static creature::Q of_(const std::array<soma::V,3>& m) {      // columns to a turn
        const double a=m[0].x, b2=m[1].y, c=m[2].z, t=a+b2+c; creature::Q q; if (t>0) { const double s=std::sqrt(t+1)*2; q={(m[1].z-m[2].y)/s,(m[2].x-m[0].z)/s,(m[0].y-m[1].x)/s,s/4}; } else if (a>b2 && a>c) { const double s=std::sqrt(1+a-b2-c)*2; q={s/4,(m[1].x+m[0].y)/s,(m[2].x+m[0].z)/s,(m[1].z-m[2].y)/s}; } else if (b2>c) { const double s=std::sqrt(1+b2-a-c)*2; q={(m[1].x+m[0].y)/s,s/4,(m[2].y+m[1].z)/s,(m[2].x-m[0].z)/s}; } else { const double s=std::sqrt(1+c-a-b2)*2; q={(m[2].x+m[0].z)/s,(m[2].y+m[1].z)/s,s/4,(m[0].y-m[1].x)/s}; }
        const double l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); return {q.x/l,q.y/l,q.z/l,q.w/l}; }
    static creature::Q between_(creature::Q a, creature::Q b, double t) { const double s=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0 ? -1 : 1; creature::Q q{mix(a.x,s*b.x,t),mix(a.y,s*b.y,t),mix(a.z,s*b.z,t),mix(a.w,s*b.w,t)}; const double l=std::max(1e-12,std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w)); return {q.x/l,q.y/l,q.z/l,q.w/l}; }
    /// A movement of the rods as one of the bones: a rod of several bones turns over all of them.
    void tell(const char* name, const locomotion::Motion& m, const locomotion::Poise* pose=nullptr) {      // pose: the one the motion starts from, if not the one it grew in
        if (!m.can || !(m.seconds>0) || !std::isfinite(m.seconds)) return; Told t; t.name=name; t.seconds=m.seconds; t.turns.assign(f.bones.size(),std::vector<creature::Q>(creature::kKeys)); t.root.assign(creature::kKeys,{}); std::vector<int> rod(f.bones.size(),0), part(f.bones.size(),0); for (std::size_t i=0;i<of.size();++i) { auto o=of[i]; if (turned[i]) std::reverse(o.begin(),o.end()); for (std::size_t j=0;j<o.size();++j) { rod[std::size_t(o[j])]=int(i); part[std::size_t(o[j])]=int(j)+1; } }
        std::vector<locomotion::Placed> at; for (int k=0;k<creature::kKeys;++k) { locomotion::place(pose ? pose->body : b,m,m.seconds*k/creature::kKeys,at); if (pose) for (std::size_t i=0;i<at.size();++i) at[i].turn=locomotion::detail::times(at[i].turn,pose->turn[i]); std::vector<creature::Q> whole(f.bones.size()); const auto K=std::size_t(k); for (std::size_t i=0;i<whole.size();++i) { const int r=rod[i], up=f.bones[i].parent; const creature::Q own=of_(at[std::size_t(r)].turn); const int n=int(of[std::size_t(r)].size()); const int from=parent[std::size_t(r)]; whole[i]=from<0 || n==1 ? own : between_(of_(at[std::size_t(from)].turn),own,double(part[i])/n); t.turns[i][K]=up<0 ? whole[i] : creature::back(whole[std::size_t(up)])*whole[i]; }
            const int r=rod[0]; t.root[K]=vec(turned[std::size_t(r)] ? at[std::size_t(r)].b : at[std::size_t(r)].a)-f.bones[0].a; }
        f.told.push_back(std::move(t)); }
    void moves(const locomotion::World& w, bool leaps) {
        namespace lo=locomotion; const soma::Body strong=lo::fibred(b); const lo::Poise up=lo::poised(strong,w); const lo::Frame q=lo::exact(strong), p=lo::exact(up.body); const auto way=lo::quick(q,w); const bool wet=b.life.water>.5; bool goes=false; const auto say=[&](const char* name, const lo::Motion& m, double speed, bool main, const lo::Poise* pose=nullptr) { if (!m.can || speed<=0) return; if (main && !goes) { goes=true; f.speed=speed; tell("Walk",m,pose); } if (std::string_view(name)!="Walk") tell(name,m,pose); };
        if (const auto g=lo::stroll(p,w);p.even && g.can && g.speed>0) { say("Walk",lo::step(up.body,p,w,g),g.speed,!wet,&up); if (!wet) if (const auto fast=lo::run(p,w,g);fast.can) say("Run",lo::step(up.body,p,w,fast),fast.speed,false,&up); } if (leaps && p.even && !wet) if (const auto m=lo::leap(up.body,p,w,lo::leaps(p,w));m.can) tell("Leap",m,&up); if (way.swim.can && way.swim.speed>0) say("Swim",lo::swim(b,q,w,way.swim.speed),way.swim.speed,wet); if (way.crawl.can && way.crawl.speed>0) say("Walk",lo::crawl(b,q,way.crawl.speed),way.crawl.speed,true);
        if (way.fly.can && way.fly.speed>0) { f.flies=true; auto m=lo::fly(b,q,way.fly.speed); if (m.can) { tell("Fly",m); for (auto& k:m.key) k=m.key[0]; for (auto& r:m.root) r={}; m.seconds=4; } }
    }
};
} // namespace detail

/// What the scene draws of a grown body, with its gait where it has legs that carry it. leaps: with a leap on the spot as well, for those who play.
inline Form form(const soma::Body& grown, const locomotion::World& w={}, bool leaps=false) { if (const auto e=soma::wrong(grown);!e.empty()) throw std::invalid_argument("body: "+e); const auto b=detail::centred(grown); detail::Reader r(b); r.pull=w.g; r.root(); r.bones(); r.organs(); skeleton::headed(r.f,b); limbs::shape(r.f,b,r.of,r.finger); r.looks(); r.moves(w,leaps); return std::move(r.f); }

} // namespace aiverse::genesis::integument

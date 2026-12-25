#pragma once
// GENESIS: a body that grew and lived through descent (Soma.h) as the bones, muscles and organs the scene draws (Integument.h), with the gait its weight and
// muscles pay for (Locomotion.h). Nothing is added that the body does not have: what is only guessed at is said where it is done.
#include "Integument.h"
#include "Locomotion.h"

namespace aiverse::genesis::integument {

namespace detail {
inline V vec(soma::V v) { return {v.x,v.y,v.z}; }

struct Reader {
    const soma::Body& b; Form f; std::vector<std::vector<int>> of; std::vector<int> parent; std::vector<char> turned;      // of: the bones of a rod, from its a to its b; turned: runs from b to a, for the tree starts at the other end of the trunk
    explicit Reader(const soma::Body& body) : b(body), of(body.rods.size()), parent(body.rods.size()), turned(body.rods.size(),0) {}

    double thick(const soma::Rod& r) const { return .25*(r.wideA+r.wideB+r.highA+r.highB); }
    /// The scene wants the tree to start behind and the head to be an end of it: if the mouth is where the first rod begins, the trunk is read from its other end.
    void root() {
        for (std::size_t i=0;i<parent.size();++i) parent[i]=b.rods[i].parent; const auto& r=b.rods[0]; const V m=vec(b.mouth.at); if (b.mouth.rod!=0 || len(m-vec(r.a))>len(m-vec(r.b))) return;
        std::vector<int> way{0}; for (;;) { int next=-1; for (std::size_t i=std::size_t(way.back())+1;i<b.rods.size();++i) if (b.rods[i].parent==way.back() && b.rods[i].order==0 && (next<0 || thick(b.rods[i])>thick(b.rods[std::size_t(next)]))) next=int(i); if (next<0) break; way.push_back(next); }
        for (std::size_t i=0;i<way.size();++i) { turned[std::size_t(way[i])]=1; parent[std::size_t(way[i])]=i+1<way.size() ? way[i+1] : -1; } }
    void bones() {
        // Rods without hard parts bend along their whole length and get several bones, as far as the scene has room.
        const std::size_t n=b.rods.size(); std::vector<int> parts(n,1); int all=int(n); for (std::size_t i=0;i<n;++i) { const auto& r=b.rods[i]; if (r.hardT<=0 && r.hardR<=0) parts[i]=std::clamp(int(soma::len(r.b-r.a)/(3*std::max(thick(r),1e-12))),1,4); all+=parts[i]-1; } while (all>kJoints-2) { std::size_t most=0; for (std::size_t i=1;i<n;++i) if (parts[i]>parts[most]) most=i; if (parts[most]<2) break; --parts[most]; --all; }
        std::vector<int> order; std::vector<char> done(n,0); while (order.size()<n) { const std::size_t before=order.size(); for (std::size_t i=0;i<n;++i) if (!done[i] && (parent[i]<0 || done[std::size_t(parent[i])])) { done[i]=1; order.push_back(int(i)); } if (order.size()==before) throw std::invalid_argument("rods in a ring"); }
        std::vector<double> swell(n,0); for (const auto& m:b.muscles) swell[std::size_t(m.to)]+=m.belly;
        for (int i:order) { const auto& r=b.rods[std::size_t(i)]; const bool back=turned[std::size_t(i)]!=0; const V a=vec(back ? r.b : r.a), e=vec(back ? r.a : r.b); const double wa=back ? r.wideB : r.wideA, we=back ? r.wideA : r.wideB, ha=back ? r.highB : r.highA, he=back ? r.highA : r.highB, lean=swell[std::size_t(i)]>0 ? .94 : 1;      // its girth holds the muscles already: a little less, and their bellies show
            int up=-1; if (const int p=parent[std::size_t(i)];p>=0) { double best=1e18; for (int k:of[std::size_t(p)]) { const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double t=std::clamp(dot(a-q.a,d)/std::max(dot(d,d),1e-18),0.,1.), far=len(a-q.a-d*t); if (far<best-1e-12) { best=far; up=k; } } }
            const int k=parts[std::size_t(i)]; for (int j=0;j<k;++j) { Bone o; o.parent=up; o.a=mix(a,e,double(j)/k); o.b=mix(a,e,double(j+1)/k); const double x=double(j)/k, y=double(j+1)/k; o.ra=lean*(wa+(we-wa)*x); o.rb=lean*(wa+(we-wa)*y); o.flat=std::clamp((ha+he)/std::max(wa+we,1e-12),.3,3.); o.up=vec(r.up); up=int(f.bones.size()); f.bones.push_back(o); of[std::size_t(i)].push_back(up); } }
        for (auto& o:of) if (o.size()>1 && turned[std::size_t(&o-of.data())]) std::reverse(o.begin(),o.end()); }
    int nearest(int rod, V p) const { int own=of[std::size_t(rod)][0]; double best=1e18; for (int k:of[std::size_t(rod)]) { const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double far=len(p-q.a-d*std::clamp(dot(p-q.a,d)/std::max(dot(d,d),1e-18),0.,1.)); if (far<best) { best=far; own=k; } } return own; }
    int limb(int rod) const { while (parent[std::size_t(rod)]>=0 && b.rods[std::size_t(rod)].order>0 && b.rods[std::size_t(parent[std::size_t(rod)])].order>0) rod=parent[std::size_t(rod)]; return rod; }

    void organs() {
        for (const auto& m:b.muscles) { const V a=vec(m.start), e=vec(m.end); if (m.belly<=0 || len(e-a)<m.belly) continue; const double least=std::min(thick(b.rods[std::size_t(m.from)]),thick(b.rods[std::size_t(m.to)])); f.muscles.push_back({nearest(m.from,a),nearest(m.to,e),a,e,std::min(m.belly,1.2*least)}); }
        for (const auto& s:b.senses) if (s.what==soma::Feels::light && s.radius>0) f.eyes.push_back({nearest(s.rod,vec(s.at)),vec(s.at),unit(vec(s.look)),s.radius});
        // The mouth: lips and a jaw where the head goes on in the way it looks and something closes on it, a ring otherwise.
        const auto& m=b.mouth; const V at=vec(m.at), look=unit(vec(m.look)); f.mouth.bone=nearest(m.rod,at); const Bone& h=f.bones[std::size_t(f.mouth.bone)]; bool end=true; for (const auto& q:f.bones) end&=q.parent!=f.mouth.bone || len(q.a-h.b)>h.rb*1.5; const double wide=m.wide>0 ? .5*m.wide : h.rb*.5;
        f.mouth.ring=!(m.jaws>0 && b.fold<2 && b.mirror && end && dot(unit(h.b-h.a),look)>.5 && len(h.b-h.a)>h.rb*.8); f.mouth.at=at; f.mouth.look=look; f.mouth.wide=f.mouth.ring ? std::min(wide,.7*std::max(h.ra,h.rb)) : wide; f.mouth.bites=m.jaws>0 && m.bite>25*std::pow(b.mass,.6); f.mouth.beak=!f.mouth.ring && b.coats[std::size_t(m.rod)].cover==soma::Cover::feathers;      // 25: between those who crop and those who tear, by the bite of living beasts of a size
        // Where it stands: the bone all that touches of one limb hangs on.
        std::vector<std::vector<int>> by(b.rods.size()); for (const auto& t:b.ground) if (b.rods[std::size_t(t.rod)].order>0) by[std::size_t(limb(t.rod))].push_back(nearest(t.rod,vec(t.at)));
        for (auto& l:by) { if (l.empty()) continue; int own=l[0]; const auto above=[&](int up, int k) { for (;k>=0;k=f.bones[std::size_t(k)].parent) if (k==up) return true; return false; }; for (int k:l) while (own>=0 && !above(own,k)) own=f.bones[std::size_t(own)].parent; if (own>=0) f.bones[std::size_t(own)].stands=true; }
        for (const auto& t:b.ground) if (t.grip==1) { const auto& r=b.rods[std::size_t(t.rod)]; const double w=.5*(r.wideB+r.highB); V d=unit(vec(r.b-r.a)); d=unit(V{d.x,std::max(d.y,-.6),d.z}+V{0,0,d.y<-.8 ? .5 : 0.}); f.horns.push_back({nearest(t.rod,vec(r.b)),vec(r.b)+d*(w*.1),d,{0,-w*.8,0},w*2.2,w*.48,true}); }
        for (std::size_t i=0;i<b.rods.size();++i) { const auto& c=b.coats[i]; const auto& r=b.rods[i]; if (c.cover!=soma::Cover::plates || c.share<=.02 || c.thick<=0) continue; for (int k:of[i]) { const Bone& q=f.bones[std::size_t(k)]; f.plates.push_back({k,vec(c.facing),std::clamp(c.share,.05,.98)*kPi,std::min(c.thick,.4*thick(r)),std::clamp(int(len(q.b-q.a)/std::max(thick(r),1e-12)*1.5),1,4)}); } }
        for (const auto& w:b.membranes) { if (w.edge.size()<2 || w.edge.size()!=w.rim.size() || w.rods.empty()) continue; Sail s; s.thick=std::max(w.thick,1e-3*b.length); for (std::size_t i=0;i<w.edge.size();++i) { s.edge.push_back(vec(w.edge[i])); s.rim.push_back(vec(w.rim[i])); int own=0; double best=1e18; for (int rod:w.rods) { const int k=nearest(rod,s.edge.back()); const Bone& q=f.bones[std::size_t(k)]; const V d=q.b-q.a; const double far=len(s.edge.back()-q.a-d*std::clamp(dot(s.edge.back()-q.a,d)/std::max(dot(d,d),1e-18),0.,1.)); if (far<best) { best=far; own=k; } } s.bones.push_back(own); } f.sails.push_back(std::move(s)); }
    }
    void looks() {
        auto& g=f.look; g.seed=b.seed; std::array<double,5> by{}; double hair=0, furred=0; for (std::size_t i=0;i<b.rods.size();++i) { const auto& r=b.rods[i]; const double skin=thick(r)*soma::len(r.b-r.a); by[std::size_t(b.coats[i].cover)]+=skin; if (b.coats[i].cover==soma::Cover::fur) { hair+=skin*b.coats[i].length; furred+=skin; } }
        const auto most=soma::Cover(std::max_element(by.begin(),by.end())-by.begin()); double shell=0; for (const auto& r:b.rods) shell+=r.shell/double(b.rods.size()); const bool crust=b.stuff.chitin && shell>.5; switch (most) { case soma::Cover::fur: g.cover=Cover::fur; break; case soma::Cover::feathers: g.cover=Cover::feathers; break; case soma::Cover::scales: g.cover=Cover::scales; break; case soma::Cover::plates: g.cover=crust ? Cover::chitin : Cover::scales; break; case soma::Cover::bare: g.cover=crust ? Cover::chitin : Cover::skin; break; }
        if (g.cover==Cover::fur) g.shag=hair/std::max(furred,1e-18); const auto rgb=[](const std::array<double,3>& c) { return V{c[0],c[1],c[2]}; }; g.base=rgb(b.colour); g.mark=rgb(b.colour2); const double grey=.3*g.base.x+.6*g.base.y+.1*g.base.z; g.belly=creature::mix(g.base,V{1.05,1,.9}*std::min(.55,grey*2+.08),.6); g.accent=creature::mix(g.base*1.5,V{.45,.20,.07},.5); g.contrast=std::clamp(b.pattern,0.,1.);      // paler below: light from above and a pale belly even out, which hides a body [Thayer 1909; Allen et al. 2012]; the kind of marks is not in the body and goes by its number
        static constexpr Marks marks[]{Marks::stripes,Marks::spots,Marks::saddle,Marks::net,Marks::rings}; g.marks=b.pattern<.05 ? Marks::plain : marks[(b.seed>>9)%5]; g.wrinkle=std::clamp(.25+.12*std::log10(std::max(b.mass,1e-6)),.1,.8); g.gloss=b.life.water>.5 ? .45 : g.cover==Cover::chitin ? .5 : .68; g.hunts=f.mouth.bites; g.eyes=int(f.eyes.size()); f.speed=std::max({b.life.walk,.02*std::sqrt(9.81*std::max(b.length,1e-6))}); f.flies=b.life.fly>0;
    }
    /// The gait its legs pay for on this world, key by key.
    void gait(const locomotion::World& w) {
        namespace lo=locomotion; const lo::Frame q=lo::frame(b); if (q.legs<1) return; const auto way=lo::quick(q,w); if (!way.step.can || way.step.speed<=0) return; lo::Gait g=lo::search(q,w,way.step.speed); if (!g.can || g.beat<=0) return; lo::Trace t; lo::price<64>(q,w,g,&t); if (t.up.size()<64) return; f.speed=g.speed; auto& s=f.steps; s.seconds=1/g.beat;
        const auto among=[](const std::vector<double>& v, double at) { const double x=at*double(v.size()); const std::size_t i=std::size_t(x)%v.size(); return v[i]+(v[(i+1)%v.size()]-v[i])*(x-std::floor(x)); }; for (int k=0;k<creature::kKeys;++k) { const double at=double(k)/creature::kKeys; s.rise[std::size_t(k)]=among(t.up,at); s.ahead[std::size_t(k)]=among(t.along,at); s.pitch[std::size_t(k)]=among(t.pitch,at); }
        for (int l=0;l<q.legs;++l) { const int root=q.leg[std::size_t(l)].root; Steps::Foot o; o.bone=-1; for (std::size_t i=0;i<f.bones.size();++i) if (f.bones[i].stands) for (int k=int(i);k>=0;k=f.bones[std::size_t(k)].parent) if (root>=0 && std::find(of[std::size_t(root)].begin(),of[std::size_t(root)].end(),k)!=of[std::size_t(root)].end()) { o.bone=int(i); break; } if (o.bone<0) continue; for (int k=0;k<creature::kKeys;++k) { const auto p=lo::foot(q,g,l,double(k)/creature::kKeys); o.along[std::size_t(k)]=p.along; o.up[std::size_t(k)]=p.up; o.down[std::size_t(k)]=p.down; } s.feet.push_back(o); }
    }
};
} // namespace detail

/// What the scene draws of a grown body, with its gait where it has legs that carry it.
inline Form form(const soma::Body& b, const locomotion::World& w={}) { if (const auto e=soma::wrong(b);!e.empty()) throw std::invalid_argument("body: "+e); detail::Reader r(b); r.root(); r.bones(); r.organs(); r.looks(); r.gait(w); return std::move(r.f); }

} // namespace aiverse::genesis::integument

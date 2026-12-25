#pragma once
// What a body has that nobody on Earth has together: a chimney of breath over every rib (Genome::pipes), soft arms round the mouth (feelers), broad
// leaves that eat light (fans), a row of small eyes down the flank (ocelli), a bladder under the throat that speaks (sac). Strange.h says which planet
// has which and why; Creature.h calls gaze() before the eyes sink into the skin and strange() among the other ornaments; CreatureSkin.h paints them.
// Kinds of the sheets: 201 a chimney, 202 a leaf.
#include <vector>

namespace aiverse::genesis::creature::detail {

/// The eyes of the flank, and the bladder: before the flesh is closed over them.
template<class M> void gaze(M& m) {
    const Genome& g=m.g; if (g.plan!=Plan::walker || g.guise) return;
    for (int i=0;i<g.ocelli;++i) { const double f=mix(.16,.90,g.ocelli>1 ? double(i)/(g.ocelli-1) : .5); for (int side:{1,-1}) m.eyes.push_back({m.top(f,side*g.wide*.40)-V{0,g.deep*.10,0},g.eye*.5,m.boneOf(f)}); }
}
template<class M> void bladder(M& m) {
    const Genome& g=m.g; if (g.sac<=0 || g.plan!=Plan::walker || g.guise) return; const double s=g.skull, r=s*g.sac; const V at=m.body.headAt+V{0,-s*.20-r*.55,s*.10};
    Chain c; c.bare=true; c.join=s*.16; c.nodes={{at+V{0,0,-r*.30},r*.92,r*.92,m.head},{at+V{0,-r*.05,r*.30},r*.86,r*.86,m.head}}; m.chains.push_back(c); m.body.sac=at; m.body.sacWide=r;
}

template<class M> void strange(M& m) {
    const Genome& g=m.g; if (g.plan!=Plan::walker || g.guise) return; const double s=g.skull, T=g.trunk;
    // Tubes with a lip, open to a dark inside; the tallest over the lungs.
    for (int i=0;i<g.pipes;++i) { const double f=g.pipes>1 ? mix(.14,.90,double(i)/(g.pipes-1)) : .6, side=g.pipes>3 ? (i%2 ? 1 : -1)*g.wide*.13 : 0, L=g.pipe*(.55+.45*std::sin(kPi*std::clamp(.15+.75*f,0.,1.)))*(i%2 ? .86 : 1), R=std::min(L*.17,T*.055);
        Thin t; t.what=2; t.kind=201; V p=m.top(f,side)-V{0,L*.10,0}, d=unit(V{side/g.wide*1.2,1,-.30}); const V bend{0,.10,-.35}; std::vector<std::pair<V,V>> line; const int n=9;
        const auto ring=[&](V at, V way, double r) { const V x=unit(cross(way,V{0,0,1})), y=cross(x,way); std::vector<V> o; for (int j=0;j<=10;++j) { const double a=-2*kPi*j/10; o.push_back(at+x*(std::cos(a)*r)+y*(std::sin(a)*r)); } t.rows.push_back(std::move(o)); t.weights.push_back({{m.boneOf(f),1.}}); };
        for (int k=0;k<=n;++k) { const double q=double(k)/n; ring(p,d,R*(1.55*std::exp(-q*7)+.80-.10*q+.45*smooth(.80,1.,q))); line.push_back({p,d}); if (k<n) { p=p+d*(L/n); d=unit(d+bend*(1./n)); } }
        for (int k=0;k<4;++k) { const auto& [at,way]=line[std::size_t(n-k)]; ring(at-way*(R*(k ? 0 : .02)),way,R*(k==0 ? .95 : .62-.06*k)); }
        m.thin.push_back(std::move(t)); }
    // Arms that taste: in a half circle under the lips, longer to the sides.
    if (g.feelers>0) { const V M0=m.body.mouth; const auto onto=[&](V p) { for (int i=0;i<12;++i) p=p-m.flesh.slope(p,s*.01)*(m.flesh.at(p)*.9); return p; };
        for (int i=0;i<g.feelers;++i) { const double a=g.feelers>1 ? mix(-1.25,1.25,double(i)/(g.feelers-1)) : 0, L=g.feeler*(.72+.28*std::fabs(std::sin(a))); const V out{std::sin(a),-std::cos(a)*.6,0}, p=onto(M0+out*(s*.16)+V{0,-s*.05,s*.04}), way=unit(out*.8+V{0,-.25,.75}), bend{-std::sin(a)*.5,-1.1,.75};
            std::vector<int> own; int up=m.head; V q=p, d=way; for (int j=0;j<2;++j) { up=m.bone("feeler"+std::to_string(i)+std::to_string(j),q,up); own.push_back(up); for (int k=0;k<5;++k) { q=q+d*(L/10); d=unit(d+bend*.1); } } m.whips.push_back(own); m.cord(p,way,bend,L,s*(g.coat>0 ? .125 : .050),own,g.coat>0 ? .15 : .75); } }      // those of the cold are thick, or they would freeze
    // Leaves in pairs, spread to the light like those of a palm, with a rib and a drip tip.
    for (int i=0;i<g.fans;++i) for (int side:{1,-1}) { const double f=mix(.12,.86,g.fans>1 ? double(i)/(g.fans-1) : .5), L=g.fan*(.70+.30*std::sin(kPi*(.15+.7*f))), w=L*.30; Thin t; t.what=1; t.kind=202; V p=m.top(f,side*g.wide*.16)-V{0,L*.05,0}, d=unit(V{side*.62,1,-.35}); const V bend{side*.75,-.75,-.25}; const int n=12;
        for (int k=0;k<=n;++k) { const double q=double(k)/n, half=w*(q<.12 ? .16+q*2 : std::pow(std::sin(kPi*std::min(.985,.12+q*.88)),.75)); const V x=unit(cross(d,V{side*1.,0,0})), up=unit(cross(x,d)); t.rows.push_back(M::lens(p+x*half,p-x*half,up.y<0 ? up*-1 : up,L*.022*(1-q*.7)+.001,-half*.22,6)); t.weights.push_back({{m.boneOf(f),1.}}); if (k<n) { p=p+d*(L/n); d=unit(d+bend*(1./n)); } }
        m.thin.push_back(std::move(t)); }
}
} // namespace aiverse::genesis::creature::detail

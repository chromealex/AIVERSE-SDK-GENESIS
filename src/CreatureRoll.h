#pragma once
// Bodies that roll. A wheel of flesh cannot turn on an axle for ever: the vessels that feed it would twist off. So nobody here has one. What life can do
// is what it does on the Earth or could: the whole animal is the wheel (a desert spider and some caterpillars roll away so), the wind rolls a light
// ball of rods (as it does a dry bush), or a beast holds something round and dead in its paws and rides on that.
//
//   1 hoop    a long low back under plates; nose to tail it closes to a ring, plates outside, legs and head inside. The plates are cut from one cylinder
//             about the middle of that ring, so the wheel is round, and lies as scales over one another when the body is straight.
//   2 ball    a small body in the middle of a round cage of springy rods.
//   3 rider   two hard nuts between its paws, one before it and one behind; the middle legs push.
//
// Bones that turn are called hub (the whole body) and wheel0, wheel1; the clip Curl goes from the straight body (its first key) to the closed one (its
// middle key) and back, and lifts the root so that the lowest point stays on the ground. How far they turn is no clip: whoever moves the animal turns them by the way it
// has come (examples/world/Rolling.h), or they would slip.
#include <string>

namespace aiverse::genesis::creature::rolling {
inline constexpr int kRing=12;      // joints of the ring

/// The measures of a hoop. The joints stand on a circle of radius `joint`, the plates end at `outer`; the straight back has its joints `high` over the ground.
struct Hoop { double piece, joint, chord, top, outer, high;
    explicit Hoop(const Genome& g) : piece(g.trunk/kRing), joint(piece/(2*std::sin(kPi/kRing))), chord(joint*std::cos(kPi/kRing)), top(g.deep*.62), outer(chord+top), high(g.hip) {} };
/// How far a wheel of this body is from its middle to the ground, metres; 0: it has none.
inline double radius(const Genome& g) { return g.roll==1 ? Hoop(g).outer : g.roll==2 ? g.hip : g.roll==3 ? g.wheel : 0; }

template<class M> void eyes(M& m, V at, double wide, double r, int bone) { for (int side:{1,-1}) m.eyes.push_back({at+V{side*wide,0,0},r,bone}); }

template<class Chain, class Thin, class M> void hoop(M& m) {
    const Genome& g=m.g; const Hoop h(g); const double W=g.wide*.5, D=g.deep, T=g.trunk, s=g.skull; m.chains.emplace_back();
    m.bone("root",{0,0,0},-1); const int hub=m.bone("hub",{0,h.high-h.joint,0},0); int own[kRing];
    for (int i=kRing/2;i<kRing;++i) own[i]=m.bone("ring"+std::to_string(i),{0,h.high,(i-kRing/2)*h.piece},i==kRing/2 ? hub : own[i-1]);
    for (int i=kRing/2-1;i>=0;--i) own[i]=m.bone("ring"+std::to_string(i),{0,h.high,(i+1-kRing/2)*h.piece},i==kRing/2-1 ? hub : own[i+1]);
    m.trunkBone=own[kRing/2]; m.spine={own[2],own[kRing/2],own[kRing-2]};
    // The soft body under the plates, from the tail to the muzzle.
    Chain c; c.spine=true; const double y=h.high+D*.04; c.nodes.push_back({{0,y,-T*.5-T*.015},W*.22,D*.14,own[0]});
    for (int i=0;i<kRing;++i) { const double f=(i+.5)/kRing, k=.80+.20*std::sin(kPi*std::clamp(f*.96+.04,0.,1.)); c.nodes.push_back({{0,y,-T*.5+f*T},W*.88*k,D*.42*k,own[i]}); }
    const V p{0,y-D*.06,T*.5}; const int neck=m.bone("neck0",p,own[kRing-1]); m.necks.push_back(neck); const V q=p+V{0,-s*.04,s*.22}; m.head=m.bone("head",q,neck); m.body.headAt=q; m.body.mouth=q+V{0,-s*.12,s*.6};
    c.nodes.push_back({q,s*.30,s*.28,neck}); c.nodes.push_back({q+V{0,s*.03,s*.30},s*.33,s*.29,m.head}); c.nodes.push_back({q+V{0,-s*.05,s*.66},s*.20,s*.18,m.head}); c.nodes.push_back({q+V{0,-s*.09,s*.88},s*.09,s*.08,m.head});
    m.chains[0]=c; eyes(m,q+V{0,s*.12,s*.42},s*.25,g.eye,m.head);
    static constexpr double place[]{1.5,4.,7.5,10.2}; const int n=std::clamp(g.legs,3,4);
    for (int i=0;i<n;++i) { const double at=n==4 ? place[i] : 1.8+i*4.1; const int k=std::min(kRing-1,int(at)); for (int side:{1,-1}) { const V hip{side*W*.60,h.high-D*.12,-T*.5+at*h.piece}, to{side*W*.86,0,hip.z}; m.leg(hip,to,V{0,0,i*2>=n ? -1. : 1.},g.thick,own[k],(side>0 ? 0. : .5)+i*.17); } }
    // A plate for every joint. In the ring the open part of each lies on the cylinder; its front edge goes under the next one.
    const double half=kPi/kRing*1.42; for (int i=0;i<kRing;++i) { Thin t; t.what=3; const int rows=12, cols=16; const double mid=-T*.5+(i+.5)*h.piece;
        for (int row=-1;row<=rows+1;++row) { const int r=std::clamp(row,0,rows); const double u=double(r)/rows, a=mix(-half,half,u), sunk=D*(.13*smooth(.80,1.,u)+.05*smooth(.10,0.,u)); std::vector<V> outer, inner;
            for (int j=0;j<=cols;++j) { const double b=mix(-1.72,1.72,double(j)/cols), sn=std::sin(b), cs=std::cos(b), x=std::copysign(std::pow(std::fabs(sn),.55),sn)*W, up=cs>0 ? std::pow(cs,.50)*h.top : cs*D*.9; const double thick=D*(.02+.07*std::max(0.,cs)); const auto put=[&](double x, double y) { const double R=h.chord+y; return V{x,h.high-h.chord+R*std::cos(a),mid+R*std::sin(a)}; };
                outer.push_back(put(x,up-sunk)); inner.push_back(put(x*.94,up-sunk-thick)); }
            // An arch, closed all round and at both ends along its own thickness: in the ring one looks at its rims from the side.
            std::vector<V> o=row==r ? outer : inner; for (int j=cols;j>=0;--j) o.push_back(inner[std::size_t(j)]); o.push_back(o.front()); std::reverse(o.begin(),o.end()); t.rows.push_back(o); t.weights.push_back({{own[i],1.}}); }
        m.thin.push_back(std::move(t)); }
}

template<class Chain, class Thin, class M> void ball(M& m) {
    const Genome& g=m.g; const double R=g.hip, r=g.wide*.5; m.chains.emplace_back(); m.bone("root",{0,0,0},-1); const int hub=m.bone("hub",{0,R,0},0); m.head=m.trunkBone=hub; m.spine={hub}; const V o{0,R,0}; m.body.headAt=o; m.body.mouth=o;
    Chain c; c.spine=true; for (int i=0;i<=6;++i) { const double a=kPi*(i+.35)/6.7, k=r*std::sin(a); c.nodes.push_back({o+V{0,0,-r*std::cos(a)*1.05},std::max(k,r*.1),std::max(k,r*.1),hub}); } m.chains[0]=c;
    for (int i=0;i<g.eyes;++i) { const double a=2*kPi*(i+.5)/g.eyes; m.eyes.push_back({o+V{std::cos(a)*r*.9,std::sin(a)*r*.9,(i%2 ? .3 : -.3)*r},g.eye,hub}); }
    // Rods leave the body all round, bend over at the outside and run along the ball, each its own way; a twig or two on each. All of them end on one sphere: it rolls on them.
    const int n=std::max(12,g.fingers); const auto turned=[](V v, V axis, double a) { const double k=std::cos(a); return v*k+cross(axis,v)*std::sin(a)+axis*(dot(axis,v)*(1-k)); };
    struct Way { V from, axis; double bend, begin, thick; };
    const auto along=[&](const Way& w, double u) { return o+turned(w.from,w.axis,w.bend*u*u)*mix(w.begin,R-w.thick*.4,smooth(0,.62,u)); };
    const auto rod=[&](const Way& w) { Thin t; t.what=2; const int rows=14; for (int i=0;i<=rows;++i) { const double u=double(i)/rows; const V p=along(w,u), d=unit(along(w,u+.02)-along(w,u-.02)), x=unit(cross(d,w.axis)), y=cross(d,x); const double k=w.thick*(1-.72*u); std::vector<V> ring; for (int j=0;j<=6;++j) { const double a=-2*kPi*j/6; ring.push_back(p+x*(std::cos(a)*k)+y*(std::sin(a)*k)); } t.rows.push_back(ring); t.weights.push_back({{hub,1.}}); } m.thin.push_back(std::move(t)); };
    for (int i=0;i<n;++i) { const double z=1-2*(i+.5)/n, a=i*2.399963, k=std::sqrt(1-z*z); const V d{std::cos(a)*k,z,std::sin(a)*k}, any=unit(V{m.dice.in(-1,1),m.dice.in(-1,1),m.dice.in(-1,1)}); const Way stem{d,unit(cross(d,any)),m.dice.in(.9,1.7),r*.8,g.thick}; rod(stem);
        for (int j=0;j<2;++j) { const V p=along(stem,j ? .42 : .30)-o, way=unit(p); rod({way,unit(turned(stem.axis,way,j ? 1.1 : -1.0)),stem.bend*m.dice.in(.6,1.),len(p),g.thick*.6}); } }
}

template<class Chain, class Thin, class M> void rider(M& m) {
    const Genome& g=m.g; const double R=g.wheel, T=g.trunk, w=g.wheelWide*.5, base=g.wheelBase*.5; m.chains.emplace_back(); { Chain c=m.backbone(g.hip+g.deep*.10,g.hip+g.deep*.10+g.slope*g.hip); m.chains[0]=c; }
    // The limbs that hold: from shoulder and haunch round the nut to the dimple in the middle of its side, where it turns in the paw.
    for (int end=0;end<2;++end) { const double way=end ? 1 : -1; const int wheel=m.bone("wheel"+std::to_string(end),{0,R,way*base},0), from=m.spine[end ? 2 : 0];
        for (int side:{1,-1}) { const std::string n=std::string(end ? "fore" : "rear")+(side>0 ? "_l" : "_r"); const double t=g.thick*1.05; const V a{side*g.wide*.36,g.hip+(end ? g.slope*g.hip : 0),way*T*.36}, e{side*(w+t*.42),R,way*base}, k=mix(a,e,.52)+V{side*(w*.55+t*.5),g.deep*.10,way*R*.02}; const int upper=m.bone(n+"0",a,from), lower=m.bone(n+"1",k,upper);
            Chain c; c.join=t*1.3; c.nodes={{a,t*1.15,t*1.35,upper},{mix(a,k,.45),t*.95,t*1.1,upper},{k,t*.66,t*.72,lower},{mix(k,e,.4),t*.62,t*.70,lower},{mix(k,e,.85),t*.46,t*.50,lower},{e,t*.62,t*.62,lower},{e+V{0,-t*.35,0},t*.38,t*.38,lower}}; m.chains.push_back(c);
            for (int i=-1;i<=1;++i) { Thin f; f.what=2; const double L=std::min(R*.52,t*2.6), a0=i*.75; const V d{0,-std::cos(a0),std::sin(a0)*way}; for (int j=0;j<=7;++j) { const double u=j/7., q=t*(.24-.17*u); const V p=e+d*(L*u)+V{side*(t*.30*std::sin(kPi*u)-t*.52*u),0,0}, x{1,0,0}, y=unit(cross(d,x)); std::vector<V> o; for (int b=0;b<=6;++b) { const double r=-2*kPi*b/6; o.push_back(p+x*(std::cos(r)*q)+y*(std::sin(r)*q)); } f.rows.push_back(o); f.weights.push_back({{lower,1.}}); } m.thin.push_back(std::move(f)); } }
        // The nut: a drum with round shoulders, seams in its shell, a dimple on either side.
        Thin t; t.what=9; const int rows=22, cols=48; for (int i=0;i<=rows;++i) { const double q=mix(-1.,1.,double(i)/rows), f=std::copysign(1-std::pow(1-std::fabs(q),1.6),q); double x=f*w, r=R*std::pow(1-std::pow(std::fabs(f),3.2),.42); if (i==0 || i==rows) { x*=.80; r=R*.02; } else if (i==1 || i==rows-1) { x=std::copysign(w*.985,q); r=R*.34; }
            std::vector<V> o; for (int j=0;j<=cols;++j) { const double a=-2*kPi*j/cols, seam=std::pow(std::fabs(std::cos(a*2.5+end)),24.); const double k=r*(1-.055*seam); o.push_back({x,R+std::cos(a)*k,way*base+std::sin(a)*k}); } t.rows.push_back(o); t.weights.push_back({{wheel,1.}}); } m.thin.push_back(std::move(t)); }
    // The legs that push stand beside the body, between the nuts.
    for (int side:{1,-1}) m.leg({side*g.wide*.40,g.hip,-T*.02},{side*(g.wide*.5+g.hip*.16),0,T*.01},unit(V{side*.35,.1,.9}),g.thick,m.spine[1],side*.25+.25);
}

template<class Chain, class Thin, class M> void body(M& m) { if (m.g.roll==1) hoop<Chain,Thin>(m); else if (m.g.roll==2) ball<Chain,Thin>(m); else rider<Chain,Thin>(m); }

/// Where a place of the resting body is when the bones are turned as in key k of a clip, without the root's own way.
template<class M> std::vector<std::pair<Q,V>> pose(const M& m, const Clip& c, int k) {
    std::vector<std::pair<Q,V>> o; const auto& b=m.body.bones; for (std::size_t i=0;i<b.size();++i) { if (b[i].parent<0) { o.push_back({c.turns[i][std::size_t(k)],b[i].at}); continue; } const auto& [q,at]=o[std::size_t(b[i].parent)]; const V u{q.x,q.y,q.z}, v=b[i].at-b[std::size_t(b[i].parent)].at; o.push_back({q*c.turns[i][std::size_t(k)],at+v+cross(u,cross(u,v)+v*q.w)*2.}); } return o; }

/// From the straight body to the one that rolls and back: key 0 and key kKeys/2.
template<class M> void curl(M& m) {
    const Genome& g=m.g; if (g.roll!=1 && g.roll!=3) return; Clip c=m.clip("Curl",2); const V x{1,0,0}; const auto bone=[&](const std::string& n) { for (std::size_t i=0;i<m.body.bones.size();++i) if (m.body.bones[i].name==n) return i; return std::size_t(0); };
    for (int k=0;k<kKeys;++k) { const double f=1-std::fabs(k-kKeys/2)/(kKeys/2.); const auto turn=[&](std::size_t b, double a) { c.turns[b][std::size_t(k)]=about(x,a*f); };
        if (g.roll==3) { for (const auto& l:m.legs) { turn(std::size_t(l.a),-.75); turn(std::size_t(l.b),1.35); turn(std::size_t(l.c),-.55); turn(std::size_t(l.foot),.5); } continue; }
        for (int i=0;i<kRing;++i) turn(bone("ring"+std::to_string(i)),(i>=kRing/2 ? 1 : -1)*(i==kRing/2 || i==kRing/2-1 ? 1 : 2)*kPi/kRing);
        const double late=smooth(.45,1.,f)/std::max(f,1e-9); turn(bone("neck0"),.75*late); turn(std::size_t(m.head),.95*late); const double tuck=std::min(1.,f*1.6)/std::max(f,1e-9); for (const auto& l:m.legs) { const double way=m.body.bones[std::size_t(l.b)].at.z<m.body.bones[std::size_t(l.a)].at.z ? 1 : -1; turn(std::size_t(l.a),way*1.10*tuck); turn(std::size_t(l.b),-way*2.35*tuck); turn(std::size_t(l.c),way*.9*tuck); turn(std::size_t(l.foot),way*.5*tuck); } }
    if (g.roll==1) for (int k=0;k<kKeys;++k) { const auto at=pose(m,c,k); double low=1e9; const auto take=[&](int b, V p) { const auto& [q,o]=at[std::size_t(b)]; const V u{q.x,q.y,q.z}, v=p-m.body.bones[std::size_t(b)].at; low=std::min(low,(o+v+cross(u,cross(u,v)+v*q.w)*2.).y); };
        for (const auto& t:m.thin) if (t.what==3) for (std::size_t r=0;r<t.rows.size();++r) for (const auto& p:t.rows[r]) take(t.weights[r][0].first,p); if (k!=kKeys/2) { for (const auto& l:m.legs) take(l.foot,m.body.bones[std::size_t(l.foot)].at-V{0,l.thick*.5,0}); for (const auto& q:m.chains) for (const auto& n:q.nodes) { const auto& [turn,o]=at[std::size_t(n.bone)]; const V u{turn.x,turn.y,turn.z}, v=n.at-m.body.bones[std::size_t(n.bone)].at; if (q.foot<0 || n.at.y>g.thick) low=std::min(low,(o+v+cross(u,cross(u,v)+v*turn.w)*2.).y-n.deep*(q.foot<0 ? 1 : .6)); } }
        c.root[std::size_t(k)]={0,-low,0}; }
    m.body.clips.push_back(c);
}
} // namespace aiverse::genesis::creature::rolling

#pragma once
// A house cut into the ground (docs/digging.md): an open court with rooms in its walls, a stair along the wall down from the rim, a basin in the middle that gathers the rain, a low
// ring of the soil that came out round it. Built where src/Dig.h finds that it pays: in dry land with a hard year and ground that stands. The ground itself is opened by
// planet/Delve.h with the same outline, a little wider, and its edge lies hidden under the ring. No renderer. Axes as in AbodeForm.h: the stair begins at +x, z 0 is the
// ground round the court.
// A trial for the eye: its form is given here, not found by the people. It goes when the search over matter alone builds in the ground too (src/Mass.h).
//   sunken(way, land, style, a, deep, look)      a: metres from the middle to the wall, look: 0..2, of the outline too (Delve::rim)
//   hood(way, land, style, wide, seed)           the way down of a family whose rooms open to the court of its kin: a small hump with a door
#include "AbodeHomes.h"
#include "../planet/Delve.h"

namespace genesis::world::abode {

inline void joined(Mesh& m, const Mesh& o) { m.settle(); const auto from=std::uint32_t(m.points.size()); m.points.insert(m.points.end(),o.points.begin(),o.points.end()); m.light.insert(m.light.end(),o.light.begin(),o.light.end()); for (auto i:o.index) m.index.push_back(from+i); m.settle(); }
inline void moved(Mesh& m, double up) { m.settle(); for (auto& p:m.points) p.z+=float(up); m.low.z+=up; m.high.z+=up; }

inline Form sunken(Manner way, const Land& l, const Style& s, double a, double deep, int look) {
    Form f, bank; const Hues h=hues(l,s); const double u=s.unit, D=deep, turn=std::min(1.7*D/(a*.86),4.1), left=2*kPi-turn; const Rgb wall=mix(bodyOf(way,h),times(l.soil,1.5),.45), trim=mix(h.glaze,wall,.25); const Stuff stuff=skinOf(way); const auto rim=[&](double q) { return planet::Delve::rim(a,look,q); };
    const auto gap=[](double q) { q=std::remainder(q,2*kPi); return soft(.42,.20,std::fabs(q)); };
    for (int far=0;far<2;++far) { const Build b{far ? f.far : f.near,!far,u,a,s,h,unsigned(look)*17+5,l.leaf}; Mesh& m=b.m; m.lit(1,0,.3,.6);
        // The wall as the spade left it: beds of the ground run round it, some hold and some have crumbled back.
        const auto W=[&](double q, double t) { const double z=t*(D+.02), w=.035*std::sin(z*5.3/u+1.3*look+.8*std::sin(3*q))+.03*std::sin(11*q+z*2)*std::sin(z*3.1)+.02*std::sin(23*q-z*7); return ring(-q,rim(-q)-.16*(1-t)*u*.6+w*u,t<=0 ? -1 : z); }; skin(m,b.n(72,18),b.n(20,4),W,2*kPi*a/(1.4*u),D/(1.4*u),tone(wall,.1),stuff);
        skin(m,b.n(48,14),b.n(6,1),[&](double q, double t) { return ring(q,(rim(q)+.05)*(1-t)+.01,.02+.03*std::sin(5*q+t*9)*t*(1-t)); },8,4,tone(times(wall,.82),.1),stuff);
        // The stair goes round against the clock and leaves the rest of the wall to the rooms.
        const int steps=b.fine ? std::max(6,int(std::ceil(D/(.21*u)))) : 6; const double wide=.42*u; for (int i=0;i<steps;++i) { const double q=turn*(i+.5)/steps, z=D*(1-(i+1.)/(steps+1)), half=turn/steps*rim(q)*.5+.07*u; const V o=ring(q,rim(q)-wide+.05*u,z/2-.06); m.block(o,{half,wide,z/2+.06},tone(times(wall,.92+.12*b.q(300+unsigned(i))),.1),as(stuff),ring(q+kPi/2,1),ring(q,-1),b.fine ? .035*u : 0); }
        const int rooms=left*a>7.5*u ? 3 : 2; for (int i=0;i<rooms;++i) { const double q=turn+left*(i+.55)/(rooms+.1); door(b,W,-q,i%2 ? h.second : trim,kGlaze,wall,stuff,i==1 ? 1.08 : .92); if (b.fine && D>1.55*s.door) gate(b,W,-(q+.76*s.door/a),level(W,-q,s.door*1.22),.13*u,trim,kGlaze,.1+.8*b.q(40+unsigned(i))); }
        // The basin: the floor falls to it.
        const double c=std::min(.26*a,.85*u); m.turned({0,0,-.05},{0,0,1},{{c*1.28,0},{c*1.24,.20*u},{c*1.12,.27*u},{c,.24*u},{c*.97,.10*u}},b.n(22,8),tone(trim,.6),as(kGlaze)); { const auto o=m.point({0,0,.11*u},{0,0,1},{.02,.03,.03,.9},as(kPool),0,0); std::uint32_t last=0; const int n=b.n(20,8); for (int i=0;i<=n;++i) { const auto q=m.point(ring(2*kPi*i/n,c*.985,.11*u),{0,0,1},{.02,.03,.03,.9},as(kPool),1,0); if (i) m.index.insert(m.index.end(),{o,last,q}); last=q; } }
        if (b.fine) for (int i=0;i<4;++i) { const double q=turn+left*(i+.05)/4+.2, r=(.10+.07*b.q(60+unsigned(i)))*u; const V o=ring(q,rim(q)-.34*u); m.turned(o,{0,0,1},{{r*.55,0},{r,r*.9},{r*.95,r*1.6},{r*.42,r*2.3},{r*.52,r*2.6}},10,tone(i%2 ? h.second : h.wall,.4),as(i%2 ? kGlaze : kClay)); }
        { auto until=m.index.size(); for (const auto& e:b.eyes) cut(b,e,until); if (!far) for (const auto& e:b.eyes) f.panes.push_back({e.p,e.r}); }
        // The ring: what was dug lies round the court and keeps the rain of the field out of it; it goes under the soil outside, and is low where the stair begins.
        const Build g{far ? bank.far : bank.near,!far,u,a,s,h,unsigned(look)*17+6,l.leaf}; Mesh& k=g.m; k.lit(1,0,.3,.6); const auto R=[&](double q, double t) { const double low=1-.80*gap(q), e=1-t, r=rim(q)-.02*u+(.02+1.55*e)*std::max(u,.8), top=(.40+.07*std::sin(3*q+look)+.03*std::sin(8*q))*u*low; const double z=t>=1 ? top*.78 : top*(1-std::pow(std::max(e-.22,0.)/.78,1.7)*1.0)-std::max(e-.80,0.)*2.2-.22*top*std::pow(std::max(.22-e,0.)/.22,2.); return ring(q,r,t<=0 ? -.6 : z); };
        skin(k,g.n(72,18),g.n(12,3),R,2*kPi*a/(1.4*u),2,tone(times(wall,.95),.1),stuff); if (g.fine) for (int i=0;i<2;++i) skin(k,60,4,[&](double q, double t) { const double e=2*kPi*t; const double at=.30+(2*kPi-.60)*q/(2*kPi); const V p=R(at,1); return V{p.x,p.y,p.z}+ring(at,.10*u+.13*u*i+.055*u*std::cos(e),.03*u+.05*u*std::sin(e)); },40,1,tone(i ? h.second : trim,.7),kGlaze);
        const int horns=way==Manner::Mound || way==Manner::Carved || way==Manner::Reef ? 2 : 1; for (int i=0;i<horns;++i) { const double q=turn+left*(i+.62)/(horns+.2); const V o=ring(q,rim(q)+.70*u,.22*u); ears(k,o,1.15*u,2,q,h,g.fine); }
    }
    for (Form* o:{&f,&bank}) { for (Mesh* m:{&o->near,&o->far}) m->settle(); settleDown(*o,u,.6,unsigned(look)+3); } sky(f,u); sky(bank,u); for (Mesh* m:{&f.near,&f.far}) moved(*m,-D); for (auto& p:f.panes) p.first.z-=D; const double r0=rim(0); bank.doors={{{r0+1.5*u,0,.06},{1,0,0}}}; root(bank,u,unsigned(look)*31+7,l.rock); joined(f.near,bank.near); joined(f.far,bank.far);
    f.doors={{{r0+.9*u,0,.10*u},{1,0,0}}}; f.smoke={ring(turn+left*.5,rim(turn+left*.5)+.7*u,1.6*u)}; f.high=1.5*u; f.until=95; return f;
}
/// The way down to rooms that lie under it.
inline Form hood(Manner way, const Land& l, const Style& s, double wide, unsigned seed) {
    Form f; const Hues h=hues(l,s); const double u=s.unit, R=wide*.5, H=s.door*1.30; const Rgb wall=mix(bodyOf(way,h),times(l.soil,1.5),.45); const Stuff stuff=skinOf(way);
    for (int far=0;far<2;++far) { const Build b{far ? f.far : f.near,!far,u,R,s,h,seed,l.leaf}; Mesh& m=b.m; m.lit(1,0,.3,.6); const auto P=[&](double a, double t) { const double c=std::cos(a), r=R*std::sqrt(std::max(1-t*t,0.))+.015, back=c<0 ? 1+.85*c*c*(1-t) : 1.; return V{r*c*back,r*std::sin(a)*(1+.05*std::sin(3*a+seed)),t<=0 ? -1 : H*t}; }; skin(m,b.n(32,10),b.n(14,5),P,6,2,tone(wall,.1),stuff); door(b,P,0,b.q(1)<.5 ? h.glaze : h.second,kGlaze,wall,stuff); if (b.q(2)<.6) ears(m,{-R*.35,0,H*.80},.9*u,2,b.q(3)*6.3,h,b.fine); auto until=m.index.size(); for (const auto& e:b.eyes) cut(b,e,until); if (!far) f.doors=b.doors; }
    for (Mesh* m:{&f.near,&f.far}) m->settle(); settleDown(f,u,1,seed); sky(f,u); f.high=H*1.3; f.smoke={{-R*.35,0,H*1.5}}; f.walls={{{0,0,H*.4},{R*.8,0,H*.4}}}; f.until=120; return f;
}
} // namespace genesis::world::abode

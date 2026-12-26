#pragma once
// Bodies to try the skin on (Integument.h) while the model of descent grows its own, and for the checks after that: with two, three, four, five, six and
// eight limbs, with hands, wings and none at all. Put together by hand from bones and muscles; no kind of any planet.
#include "Integument.h"

namespace aiverse::genesis::integument::trial {

struct Maker {
    Form f; explicit Maker(std::uint64_t seed) { f.look.seed=seed; }
    int bone(int parent, V a, V b, double ra, double rb, double flat=1, const char* name="") { Bone o; o.parent=parent; o.a=a; o.b=b; o.ra=ra; o.rb=rb; o.flat=flat; o.name=name; f.bones.push_back(o); return int(f.bones.size())-1; }
    /// Bones one after another through `at`, r: half the width at each of these places.
    std::vector<int> line(int parent, const std::vector<V>& at, const std::vector<double>& r, double flat=1) { std::vector<int> o; for (std::size_t i=0;i+1<at.size();++i) o.push_back(parent=bone(parent,at[i],at[i+1],r[i],r[i+1],flat)); return o; }
    void muscle(int from, int to, V a, V b, double r) { f.muscles.push_back({from,to,a,b,r}); }
    /// What bends and stretches a limb: a pair over every joint, swellings fore and aft; much: their size against the bone's own flesh. ahead: the side the first joint bends away from.
    void flesh(const std::vector<int>& limb, V ahead, double much) {
        for (std::size_t i=0;i<limb.size();++i) { const Bone b=f.bones[std::size_t(limb[i])]; const V d=b.b-b.a, out=unit(ahead-d*(dot(ahead,d)/std::max(dot(d,d),1e-12))); const double r=.5*(b.ra+b.rb), k=much*(i ? .8 : 1.); if (i+1<limb.size()+(limb.size()==1)) for (int s:{1,-1}) { const V o=out*(s*r*.62); muscle(limb[i],limb[std::min(i+1,limb.size()-1)],b.a+o*.5+d*(s>0 ? .02 : .08),b.b+o*.35+d*.06,r*k*(s>0 ? 1. : .86)); } }
    }
    /// Toes or fingers at the end of a bone, spread in the plane of `across`; joints: bones in each.
    void fingers(int hand, int n, V way, V across, double length, double r, double spread, int joints, bool claws, V palm, bool thumb=false) {
        const V at=f.bones[std::size_t(hand)].b; for (int i=0;i<n;++i) { const double q=n>1 ? 2.*i/(n-1)-1 : 0; const bool side=thumb && !i; V d=unit(way+across*(q*(side ? spread*2.2 : spread))), p=at+across*(q*f.bones[std::size_t(hand)].rb*(side ? .9 : .78))-d*(side ? length*.35 : length*.05); double k=side ? .68 : 1-.14*q*q; int up=hand; std::vector<V> x{p}; std::vector<double> w{r}; for (int j=0;j<joints;++j) { p=p+d*(length*k*(j ? .72-.1*j : 1.)/(1+.62*(joints-1))); d=unit(d+palm*(.22)); x.push_back(p); w.push_back(r*(1-.16*(j+1))); }
            const auto o=line(up,x,w,.92); if (claws) f.horns.push_back({o.back(),p+d*(r*.10),unit(d+palm*-.15),palm*.9,r*2.6,r*.50,true}); else f.horns.push_back({o.back(),p+palm*(-r*.40)-d*(r*.35),d,palm*.25,r*1.0,r*.52,true}); }
    }
    static V flip(V v) { return {-v.x,v.y,v.z}; }
    /// The same limb on the other side: bones, muscles and horns that came after these counts.
    void mirror(std::size_t bones, std::size_t muscles, std::size_t horns) {
        const int from=int(bones), n=int(f.bones.size()), shift=n-from; const auto to=[&](int b) { return b>=from ? b+shift : b; };
        for (int i=from;i<n;++i) { Bone b=f.bones[std::size_t(i)]; b.parent=to(b.parent); b.a=flip(b.a); b.b=flip(b.b); b.up=flip(b.up); f.bones.push_back(b); } for (std::size_t i=muscles, e=f.muscles.size();i<e;++i) { Muscle m=f.muscles[i]; m.from=to(m.from); m.to=to(m.to); m.a=flip(m.a); m.b=flip(m.b); f.muscles.push_back(m); }
        for (std::size_t i=horns, e=f.horns.size();i<e;++i) { Horn h=f.horns[i]; h.bone=to(h.bone); h.at=flip(h.at); h.way=flip(h.way); h.bend=flip(h.bend); f.horns.push_back(h); } }
    void eyes(int head, V at, V look, double r) { f.eyes.push_back({head,at,look,r}); f.eyes.push_back({head,flip(at),flip(look),r}); }
    void colours(Cover c, Marks m, V base, V belly, V mark, V accent) { auto& g=f.look; g.cover=c; g.marks=m; g.base=base; g.belly=belly; g.mark=mark; g.accent=accent; }
};

/// A leg that goes down from `hip`: thigh, shank, a middle foot and toes. back: how far the knee and the heel stand out.
inline void leg(Maker& m, int trunk, V hip, V foot, double r, double bend, int toes, bool claws, double much) {
    const std::size_t b=m.f.bones.size(), u=m.f.muscles.size(), h=m.f.horns.size(); const double L=len(hip-foot); const V k=mix(hip,foot,.43)+V{0,0,L*bend}, c=mix(hip,foot,.78)-V{0,0,L*bend*.75}, e=foot+V{0,r*.42,0};
    const auto o=m.line(trunk,{hip,k,c,e},{r*1.18,r*.78,r*.46,r*.52}); const int f=m.bone(o.back(),e,e+V{0,-r*.10,r*.75},r*.54,r*.50,.70); m.f.bones[std::size_t(f)].stands=true; m.flesh({o[0],o[1],o[2]},{0,0,1},much);
    const V up=m.f.bones[std::size_t(trunk)].a+(m.f.bones[std::size_t(trunk)].b-m.f.bones[std::size_t(trunk)].a)*.5; m.muscle(trunk,o[0],mix(hip,up,.55)+V{0,r*.5,0},mix(hip,k,.62)+V{hip.x>0 ? r*.35 : -r*.35,0,0},r*.95*much/.6);
    m.fingers(f,toes,{0,-.16,1},{1,0,0},r*1.05,r*.27,.42,2,claws,{0,-.4,0}); m.mirror(b,u,h);
}
/// An arm that ends in a hand.
inline void arm(Maker& m, int trunk, V shoulder, V elbow, V wrist, double r, int fingers, bool claws, double much) {
    const std::size_t b=m.f.bones.size(), u=m.f.muscles.size(), h=m.f.horns.size(); const V d=unit(wrist-elbow); const auto o=m.line(trunk,{shoulder,elbow,wrist},{r*1.1,r*.74,r*.50}); const V across=unit(cross(d,V{1,.2,0})), palm=unit(cross(d,across)); const int f=m.bone(o.back(),wrist,wrist+d*(r*1.5),r*.52,r*.74,.55); m.f.bones[std::size_t(f)].up=palm; m.flesh(o,{0,0,1},much);
    const V c=m.f.bones[std::size_t(trunk)].b; m.muscle(trunk,o[0],mix(shoulder,c,.6)+V{0,-r*.3,r*.6},mix(shoulder,elbow,.45),r*.9*much/.6); m.muscle(trunk,o[0],mix(shoulder,c,.35)+V{0,r*.5,-r*.4},mix(shoulder,elbow,.5),r*.85*much/.6);
    m.fingers(f,fingers,d,across,r*3.0,r*.225,.20,3,claws,palm*(palm.x*shoulder.x>0 ? -1. : 1.),true); m.mirror(b,u,h);
}

/// Two legs, two arms with hands, upright: a body that thinks with its hands.
inline Form upright() {
    Maker m(11); m.colours(Cover::skin,Marks::saddle,{.20,.17,.20},{.42,.33,.30},{.07,.06,.10},{.45,.20,.12}); auto& f=m.f; f.look.wrinkle=.5;
    const auto t=m.line(-1,{{0,.98,-.02},{0,1.14,.0},{0,1.32,.005},{0,1.47,-.015}},{.150,.135,.170,.120},.72); const auto n=m.line(t.back(),{{0,1.47,-.015},{0,1.56,.0},{0,1.64,.02}},{.075,.058,.062},1); const int h=m.bone(n.back(),{0,1.69,.03},{0,1.665,.17},.098,.052,1.12); const int skull=m.bone(h,{0,1.72,.05},{0,1.765,-.045},.090,.088,1.05); (void)skull;
    leg(m,t[0],{.092,.94,-.01},{.105,0,.0},.082,.035,4,false,.5); arm(m,t[2],{.175,1.43,-.01},{.255,1.17,-.05},{.265,.95,.07},.052,5,false,.55);
    for (int s:{1,-1}) { m.muscle(t[1],t[2],{s*.05,1.10,.09},{s*.055,1.42,.085},.050); m.muscle(t[0],t[2],{s*.05,1.0,-.085},{s*.075,1.42,-.075},.052); m.muscle(t[2],n[0],{s*.07,1.44,-.03},{s*.025,1.60,.0},.030); }
    f.mouth.bone=h; m.eyes(h,{.050,1.712,.115},{.35,.05,1},.0175); f.speed=1.3; return f;
}
/// Four legs, scales, a tail, horns.
inline Form four() {
    Maker m(23); m.colours(Cover::scales,Marks::stripes,{.23,.20,.09},{.52,.45,.28},{.06,.055,.03},{.55,.22,.05}); auto& f=m.f; f.look.hunts=true;
    const auto t=m.line(-1,{{0,.86,-.62},{0,.90,-.22},{0,.89,.22},{0,.95,.56}},{.190,.215,.250,.170},1.15); const auto n=m.line(t.back(),{{0,1.0,.56},{0,1.14,.76},{0,1.26,.94}},{.135,.105,.095},1.15); const int h=m.bone(n.back(),{0,1.29,1.0},{0,1.20,1.37},.118,.070,.95); m.line(t[0],{{0,.85,-.62},{0,.80,-.98},{0,.70,-1.32},{0,.60,-1.66},{0,.55,-1.98}},{.140,.095,.062,.036,.012},1.05);
    leg(m,t[0],{.150,.80,-.56},{.19,0,-.58},.105,.10,4,true,.62); leg(m,t[2],{.165,.78,.44},{.19,0,.46},.095,-.075,4,true,.60); for (int s:{1,-1}) { m.muscle(t[0],t[2],{s*.09,1.02,-.5},{s*.10,1.08,.4},.085); m.muscle(n[0],h,{s*.05,1.10,.62},{s*.055,1.31,1.03},.050); }
    f.mouth.bone=h; f.mouth.bites=true; m.eyes(h,{.090,1.325,1.13},{.9,.25,.55},.026); for (int s:{1,-1}) f.horns.push_back({h,{s*.055,1.39,1.03},{s*.35,1,-.5},{s*.1,-.1,-1.1},.26,.026}); for (int i=0;i<9;++i) { const double q=i/8.; f.horns.push_back({q<.4 ? t[2] : q<.7 ? t[1] : t[0],{0,1.13+.08*std::sin(kPi*q),.48-1.0*q},{0,1,-.5},{0,0,-.5},.085+.05*std::sin(kPi*q),.020}); } f.speed=1.4; return f;
}
/// Six limbs: four to walk on, two with hands; fur.
inline Form six() {
    Maker m(37); m.colours(Cover::fur,Marks::plain,{.20,.10,.045},{.48,.36,.22},{.05,.03,.02},{.5,.3,.1}); auto& f=m.f; f.look.wool=.5;
    const auto t=m.line(-1,{{0,.82,-.55},{0,.86,-.20},{0,.85,.16},{0,.98,.40},{0,1.22,.50},{0,1.42,.50}},{.190,.205,.215,.185,.170,.110},1.0); const auto n=m.line(t.back(),{{0,1.42,.50},{0,1.53,.54}},{.080,.075}); const int h=m.bone(n.back(),{0,1.60,.56},{0,1.55,.80},.115,.060,1.05); m.line(t[0],{{0,.88,-.62},{0,.92,-.85},{0,.86,-1.08},{0,.76,-1.28}},{.075,.060,.052,.035});
    leg(m,t[0],{.135,.76,-.50},{.16,0,-.52},.090,.10,3,false,.60); leg(m,t[2],{.145,.74,.26},{.16,0,.27},.082,-.07,3,false,.58); arm(m,t[4],{.165,1.36,.50},{.255,1.10,.46},{.245,.93,.66},.050,4,false,.55);
    for (int s:{1,-1}) { m.muscle(t[0],t[2],{s*.08,.98,-.45},{s*.09,1.0,.2},.080); m.muscle(t[3],t[4],{s*.07,1.0,.52},{s*.075,1.34,.60},.062); }
    f.mouth.bone=h; m.eyes(h,{.080,1.645,.69},{.7,.1,.8},.023); f.speed=1.2; return f;
}
/// Five legs all round, eyes all round, a mouth below. Nothing is left or right of it.
inline Form five() {
    Maker m(41); m.colours(Cover::skin,Marks::rings,{.08,.16,.17},{.30,.36,.30},{.02,.05,.07},{.60,.32,.06}); auto& f=m.f; const int t=m.bone(-1,{0,.62,0},{0,1.02,0},.235,.165,1); m.bone(t,{0,1.02,0},{0,1.14,0},.150,.085,1);
    for (int i=0;i<5;++i) { const double a=kPi/2+2*kPi*i/5; const V d{std::cos(a),0,std::sin(a)}, s{-d.z,0,d.x}; const V hip=d*.17+V{0,.70,0}, k=d*.50+V{0,.92,0}, c=d*.66+V{0,.42,0}, e=d*.74+V{0,.045,0}; const auto o=m.line(t,{hip,k,c,e},{.100,.068,.045,.036}); const int foot=m.bone(o.back(),e,e+d*.07+V{0,-.008,0},.040,.036,.75); f.bones[std::size_t(foot)].stands=true; m.flesh(o,d*-.3+V{0,1,0},.62); m.muscle(t,o[0],V{0,.92,0}+d*.12,mix(hip,k,.7)+V{0,.04,0},.060); m.fingers(foot,3,d+V{0,-.1,0},s,.085,.018,.5,2,true,{0,-.4,0});
        const double b=a+kPi/5; const V q{std::cos(b),0,std::sin(b)}; f.eyes.push_back({t+1,q*.13+V{0,1.05,0},unit(q+V{0,.25,0}),.024}); }
    f.mouth.bone=t; f.mouth.ring=true; f.mouth.bites=true; f.mouth.at={0,.40,0}; f.mouth.look={0,-1,0}; f.mouth.wide=.07; f.speed=.8; return f;
}
/// Eight legs in a hard skin, two arms before them, armour over the back.
inline Form eight() {
    Maker m(53); m.colours(Cover::chitin,Marks::saddle,{.13,.055,.030},{.34,.21,.12},{.03,.015,.012},{.55,.25,.05}); auto& f=m.f; const auto t=m.line(-1,{{0,.30,-.34},{0,.32,-.05},{0,.31,.22},{0,.30,.36}},{.130,.150,.125,.075},.72); const int h=m.bone(t.back(),{0,.30,.37},{0,.285,.50},.082,.050,.8);
    for (int i=0;i<4;++i) { const std::size_t b=f.bones.size(), u=f.muscles.size(), q=f.horns.size(); const double z=.20-.15*i, y=.9-.6*i; const V d=unit(V{1,0,y*.75}); const V hip=V{.10,.29,z}, k=hip+d*.20+V{0,.20,0}, c=k+d*.16+V{0,-.22,0}, e=V{c.x+d.x*.07,.012,c.z+d.z*.07}; const auto o=m.line(t[i<2 ? 2 : i<3 ? 1 : 0],{hip,k,c,e},{.036,.026,.018,.007}); f.bones[std::size_t(o.back())].stands=true; m.flesh({o[0],o[1]},{0,1,0},.45); m.mirror(b,u,q); }
    { const std::size_t b=f.bones.size(), u=f.muscles.size(), q=f.horns.size(); const auto o=m.line(t[2],{{.07,.28,.32},{.17,.34,.48},{.13,.26,.66}},{.030,.034,.040}); f.horns.push_back({o.back(),{.14,.265,.67},{.3,0,1},{-1.0,0,.1},.13,.026}); f.horns.push_back({o.back(),{.12,.25,.67},{-.35,0,1},{.9,0,.1},.11,.020}); m.flesh(o,{0,1,0},.5); m.mirror(b,u,q); }
    f.plates.push_back({t[0],{0,1,0},1.25,.016,3}); f.plates.push_back({t[1],{0,1,0},1.30,.018,2}); f.plates.push_back({t[2],{0,1,0},1.15,.015,2}); f.mouth.bone=h; f.mouth.bites=true; m.eyes(h,{.050,.335,.43},{.5,.5,1},.016); m.eyes(h,{.024,.345,.46},{.2,.6,1},.010); f.speed=.7; return f;
}
/// Three legs: one behind, two before; feathers.
inline Form three() {
    Maker m(67); m.colours(Cover::feathers,Marks::spots,{.10,.13,.20},{.50,.46,.38},{.03,.03,.06},{.70,.28,.04}); auto& f=m.f; const auto t=m.line(-1,{{0,.92,-.30},{0,.96,.0},{0,1.0,.28}},{.150,.195,.140},1.1); const auto n=m.line(t.back(),{{0,1.06,.28},{0,1.24,.38},{0,1.43,.42}},{.085,.062,.058}); const int h=m.bone(n.back(),{0,1.49,.44},{0,1.44,.70},.078,.026,1.0);
    leg(m,t[1],{.110,.88,.12},{.15,0,.14},.080,-.08,3,true,.6); { const V hip{0,.86,-.24}, foot{0,0,-.40}; const double r=.092; const auto o=m.line(t[0],{hip,{0,.52,-.18},{0,.20,-.46},{0,.04,-.40}},{r*1.2,r*.8,r*.48,r*.5}); const int e=m.bone(o.back(),{0,.04,-.40},{0,.03,-.33},r*.52,r*.5,.7); f.bones[std::size_t(e)].stands=true; m.flesh(o,{0,0,1},.6); m.fingers(e,3,{0,-.12,1},{1,0,0},.10,r*.26,.45,2,true,{0,-.4,0}); (void)foot; }
    f.mouth.bone=h; f.mouth.beak=true; m.eyes(h,{.062,1.515,.52},{.95,.1,.3},.020); f.speed=1.1; return f;
}
/// No legs: a long body, two arms near the head.
inline Form crawler() {
    Maker m(71); m.colours(Cover::scales,Marks::net,{.16,.19,.07},{.50,.47,.26},{.035,.04,.02},{.4,.1,.03}); auto& f=m.f; std::vector<V> x; std::vector<double> r; for (int i=0;i<=14;++i) { const double q=i/14.; x.push_back({0,.105*std::sin(kPi*std::pow(.04+.90*q,.55)*.98)+.012,-1.6+2.5*q}); r.push_back(.018+.10*std::pow(std::sin(kPi*std::min(.97,.06+q*.90)),.8)); } const auto t=m.line(-1,x,r,.92); const V e=x.back(); const int h=m.bone(t.back(),e+V{0,.01,.03},e+V{0,-.01,.27},.082,.052,.75);
    arm(m,t[11],{.085,.12,.42},{.22,.17,.44},{.24,.05,.58},.032,4,true,.5); f.mouth.bone=h; f.mouth.bites=true; m.eyes(h,{.062,e.y+.055,e.z+.12},{.8,.4,.5},.016); f.speed=.6; return f;
}
/// Two legs and two arms that are wings: skin between four long fingers.
inline Form winged() {
    Maker m(83); m.colours(Cover::fur,Marks::saddle,{.17,.11,.07},{.44,.32,.20},{.05,.03,.025},{.50,.18,.08}); auto& f=m.f; f.look.wool=.3; const auto t=m.line(-1,{{0,.40,-.18},{0,.46,.0},{0,.53,.17}},{.075,.095,.080},1.05); const auto n=m.line(t.back(),{{0,.55,.17},{0,.62,.25}},{.050,.045}); const int h=m.bone(n.back(),{0,.655,.27},{0,.63,.42},.055,.026,1.0); leg(m,t[0],{.055,.37,-.15},{.075,0,-.10},.036,.09,4,true,.6);
    const std::size_t b=f.bones.size(), u=f.muscles.size(), q=f.horns.size(); const auto o=m.line(t[1],{{.075,.56,.13},{.27,.62,.02},{.52,.72,.16}},{.036,.022,.014}); m.flesh(o,{0,1,0},.6); m.muscle(t[1],o[0],{.03,.44,.14},{.19,.58,.06},.050); std::vector<int> rays; const V w{.52,.72,.16}; const V ends[4]{{1.18,.86,.10},{1.12,.76,-.24},{.90,.62,-.44},{.58,.46,-.46}}; for (const V& e:ends) { const auto r=m.line(o.back(),{w,mix(w,e,.45)+V{0,.03,0},e},{.010,.007,.003}); rays.push_back(r.back()); } m.mirror(b,u,q);
    const int shift=(int(f.bones.size())-int(b))/2; std::vector<int> other; for (int r:rays) other.push_back(r+shift); rays.push_back(t[0]); other.push_back(t[0]); f.webs.push_back({rays,.003}); f.webs.push_back({other,.003}); f.mouth.bone=h; f.mouth.bites=true; m.eyes(h,{.040,.675,.345},{.8,.2,.6},.013); f.speed=9; f.flies=true; return f;
}
struct Named { const char* name; Form (*make)(); };
inline constexpr Named kAll[]{{"upright",upright},{"four",four},{"six",six},{"five",five},{"eight",eight},{"three",three},{"crawler",crawler},{"winged",winged}};
} // namespace aiverse::genesis::integument::trial

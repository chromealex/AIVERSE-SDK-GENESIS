#pragma once
// GENESIS creature, its legs and arms: muscles and sinews under the skin, and what a limb ends in.
//
// A limb is a run of cones with a skin round it (Creature.h). Here it gets what makes a leg of it: the muscles that move it, the sinew that stands off behind the
// shin and ends on the heel bone, knuckles at the sides of a joint. And a foot by the way of life:
//
//   paw      hunters under fur and small soft-footed beasts: four toes on pads, hooked claws
//   talon    scaled and feathered ones: three long toes in joints, a fourth one behind on those who hunt on two legs
//   (whoever digs has a paw or a talon too, whatever it eats: the claws of CreatureTools.h grow out of toes, not of a hoof)
//   splayed  legs to the sides: five thin toes of unequal length
//   cloven, whole   grazers that run on firm ground: two hooves or one, on a slope of the pastern; broad and spread where the ground gives
//   stout    short legs under armour: broad toes with blunt nails
//   column   who weighs tons: a round cushion with nails on its front edge
//   bare     upright ones: a long sole, toes with nails
//
// A digit is a sheet of its own, but its skin and the skin of the limb rise to meet each other before they touch, so there is a web between two toes and no seam.
// Everything is in thicknesses of the leg, so it holds for a mouse and for a giant. Included by Creature.h; no files, no renderer.

namespace aiverse::genesis::creature {

enum class Foot { paw, talon, splayed, cloven, whole, stout, column, bare, point };

inline Foot footOf(const Genome& g) {
    if (g.cover==Cover::chitin) return Foot::point; if (g.plan==Plan::upright) return Foot::bare; if (g.pillar>=.7) return Foot::column; if (g.spade>0) return g.cover==Cover::fur || g.cover==Cover::skin ? Foot::paw : Foot::talon;
    const bool eats=g.hunts || g.head==Head::maw || g.head==Head::jaw || g.fangs>0, soft=g.cover==Cover::fur || g.cover==Cover::skin;
    if (eats) return soft ? Foot::paw : Foot::talon; if (g.pillar>=.5 || g.shield>0) return Foot::stout; if (g.sprawl>.38) return Foot::splayed; if (g.cover==Cover::feathers || (g.legs==1 && g.plan==Plan::walker)) return Foot::talon;
    if (g.plan==Plan::radial) return soft ? Foot::paw : Foot::talon; if (g.hip<.32) return Foot::paw; return g.soft<.5 && (g.seed>>9)%3==0 ? Foot::whole : Foot::cloven;
}

namespace detail::limb {

/// A run of nodes that grows out of a limb: a toe, a finger. tip: 0 nothing, 1 a hooked claw, 2 a flat nail, 3 a blunt one.
struct Digit { int limb=0, bone=0, leg=-1, tip=1, what=0, kind=200; std::vector<Node> path; double claw=0, broad=0; V up{0,1,0}; };

/// Muscles and sinews of a leg from hip over knee and hock to the foot. bend: which way the knee goes; most: how deep a thigh may be before it meets the next one.
template<class M> void muscles(M& m, int own, V hip, V k, V h, V to, V bend, double t, double most, int a, int b, int c, bool front) {
    const Genome& g=m.g; const double p=g.pillar, lean=(1-.72*p)*(g.plan==Plan::upright ? .55 : 1.12)*std::clamp(len(to-hip)/(t*4.6),.42,1.); const V down=unit(to-hip); V B=bend-down*dot(bend,down); if (len(B)<1e-6) return; B=unit(B); const V side=unit(cross(down,B)); const double room=std::min(1.,most/(t*1.5));
    if (len(to-hip)<t*(3.3+1.2*p)) return;      // a stump has no room for them: they would only fold its skin
    const auto lump=[&](std::vector<Node> n, double join) { Chain q; q.bare=true; q.of=own; q.join=t*join; q.nodes=std::move(n); m.chains.push_back(std::move(q)); };
    const double R=t*lean; const auto at=[&](V p0, double ahead, double out=0) { return p0+B*(ahead*t*lean)+side*(out*t); };
    if (!front) {
        lump({{at(mix(hip,k,.18),.42*room),R*.52,R*.52,a},{at(mix(hip,k,.55),.44*room),R*.46,R*.46,a},{at(mix(hip,k,.92),.30),R*.22,R*.22,a}},.55);                              // what straightens the knee
        lump({{at(mix(hip,k,.20),-.62*room),R*.56,R*.56,a},{at(mix(hip,k,.62),-.60*room),R*.40,R*.40,a},{at(mix(k,h,.12),-.40),R*.20,R*.20,b}},.60);                             // what bends it
        lump({{at(k,.42),R*.27,R*.27,b},{at(mix(k,h,.10),.36),R*.18,R*.18,b}},.30);                                                                                            // the kneecap
        lump({{at(mix(k,h,.02),-.36),R*.34,R*.34,b},{at(mix(k,h,.24),-.50),R*.38,R*.38,b},{at(mix(k,h,.50),-.44),R*.20,R*.20,b}},.40);                                            // the calf
        lump({{at(mix(k,h,.46),-.45),R*.15,R*.15,b},{at(mix(k,h,.80),-.50),R*.105,R*.105,b},{at(h,-.56),R*.17,R*.17,c},{at(mix(h,to,.16),-.42),R*.13,R*.13,c}},.16);              // its sinew, and the heel bone
    } else {
        lump({{at(mix(hip,k,.10),.50*room),R*.56,R*.56,a},{at(mix(hip,k,.55),.52*room),R*.42,R*.42,a},{at(k,.40),R*.22,R*.22,b}},.55);                                         // behind the upper arm, to the elbow
        lump({{at(mix(hip,k,.12),-.40*room),R*.46,R*.46,a},{at(mix(hip,k,.62),-.40*room),R*.36,R*.36,a},{at(mix(k,h,.08),-.24),R*.20,R*.20,b}},.55);
        lump({{at(mix(k,h,.05),-.18),R*.40,R*.40,b},{at(mix(k,h,.28),-.24),R*.34,R*.34,b},{at(mix(k,h,.62),-.16),R*.18,R*.18,b}},.45);
        lump({{at(mix(k,h,.12),.30),R*.30,R*.30,b},{at(mix(k,h,.40),.30),R*.22,R*.22,b},{at(mix(k,h,.90),.30),R*.12,R*.12,b},{at(h,.40),R*.15,R*.15,c}},.35);
        lump({{at(h,-.20),R*.30,R*.30,c},{at(mix(h,to,.14),-.14),R*.24,R*.24,c}},.25);
    }
    for (double e:{1.,-1.}) lump({{at(mix(k,h,.97),-.04,e*.30*lean),R*.20,R*.20,c},{at(mix(h,to,.10),-.02,e*.24*lean),R*.14,R*.14,c}},.22);      // knuckles of the hock
}

/// The end of a leg, from the middle of its last long bone: the nodes of its skin, down to the ground.
inline std::vector<Node> sole(Foot kind, V h, V to, V ahead, double t, double m, int c, int f) {
    const double flat=std::clamp((h.y-to.y)/(t*.62),.5,1.); const auto at=[&](double y, double a) { return to+V{0,t*y*flat,0}+ahead*(t*a); };
    if (flat<.8) return {{at(.40,.08),t*mix(.50,.80,m),t*mix(.44,.62,m),f},{at(.24,.30),t*mix(.54,.77,m),t*.27,f},{at(.17,.50),t*mix(.40,.52,m),t*.165,f}};      // the ankle of a stump is lower than its foot is thick
    switch (kind) {
    case Foot::column: return {{mix(h,to,.45),t*.68,t*.70,c},{mix(h,to,.76),t*.74,t*.76,c},{at(.55,.02),t*.80,t*.82,f},{at(.22,.05),t*.90,t*.92,f},{at(.03,.06),t*.86,t*.88,f}};
    case Foot::cloven: case Foot::whole: return {{mix(h,to,.45),t*.27,t*.33,c},{mix(h,to,.70),t*.31,t*.36,c},{at(.90,-.04),t*.38,t*.41,f},{at(.72,.0),t*.355,t*.38,f},{at(.52,.07),t*.30,t*.32,f},{at(.28,.16),t*.26,t*.29,f},{at(.06,.22),t*.25,t*.27,f}};
    case Foot::talon: case Foot::splayed: return {{mix(h,to,.45),t*mix(.30,.60,m),t*mix(.36,.62,m),c},{mix(h,to,.80),t*mix(.34,.62,m),t*mix(.38,.64,m),c},{at(.38,.02),t*mix(.43,.64,m),t*mix(.38,.52,m),f},{at(.21,.20),t*mix(.40,.62,m),t*.25,f},{at(.14,.40),t*.26,t*.14,f}};
    default: return {{mix(h,to,.45),t*mix(.31,.64,m),t*mix(.37,.66,m),c},{mix(h,to,.80),t*mix(.37,.70,m),t*mix(.41,.72,m),c},{at(.42,.06),t*mix(.50,.80,m),t*mix(.43,.62,m),f},{at(.27,.28),t*mix(.56,.78,m),t*.29,f},{at(.18,.46),t*mix(.44,.54,m),t*.17,f}};
    }
}

/// A hoof from the edge of the hair down its wall and under its sole. in: -1 or 1 for the half of a cloven one that lies to that side of the gap, 0 for a whole one.
inline Thin hoof(V mid, V ahead, V across, double half, double fore, double rear, double high, double lean, int in, double gap, int bone) {
    Thin o; o.what=2; o.kind=205; struct R { double y, k; }; static constexpr R rows[]{{1.10,.30},{1.08,.52},{1.03,.70},{.93,.78},{.70,.86},{.40,.94},{.12,1.01},{.035,.95},{.0,.80},{.05,.45},{.08,.08}};
    for (const auto& r:rows) { std::vector<V> v; const V c=mid+ahead*(lean*(1-r.y)); for (int j=0;j<=20;++j) { const double a=-2*kPi*(j%20)/20, s=std::sin(a), q=std::cos(a); const auto blunt=[](double x) { return x<0 ? -std::pow(-x,.86) : std::pow(x,.86); }; double x=blunt(q)*half*r.k; const double z=blunt(s)*(s>0 ? fore : rear)*r.k;
            if (in) x=in*std::max(x*in,-(half-gap)*(r.k>.6 ? 1 : r.k)+gap*.6*smooth(.2,1,s)); v.push_back(c+across*x+ahead*z+V{0,r.y*high*(s>0 ? 1 : mix(1,.72,-s*smooth(.3,1.,r.y))),0}); } o.rows.push_back(std::move(v)); o.weights.push_back({{bone,1.}}); }
    return o;
}

/// Kind 300; what is seen near by alone (spurs, the small claws behind a hoof) is 301.
/// A claw: a flattened hook with a ridge on its back. floor: how low it may go.
inline Thin claw(V at, V way, V up, double L, double r, double hook, int bone, double floor) {
    Thin o; o.what=2; o.kind=300; way=unit(way); const V across=unit(cross(up,way)); V p=at; const int n=7;
    for (int i=0;i<=n;++i) { const double u=double(i)/n, k=r*std::pow(std::max(0.,1-u*.985),.72); const V top=unit(cross(way,across)); std::vector<V> v; for (int j=0;j<=8;++j) { const double a=-2*kPi*(j%8)/8, s=std::sin(a), q=std::cos(a); V x=p+across*(q*k*(s>0 ? .62 : .74)*(1-.25*std::max(0.,s)))+top*(s*k*(s>0 ? 1.12 : .72)); x.y=std::max(x.y,floor); v.push_back(x); } o.rows.push_back(std::move(v)); o.weights.push_back({{bone,1.}}); p=p+way*(L/n); way=unit(way-top*(hook/n)); }
    return o;
}

/// A nail that lies on the skin: from its root to its free edge. onto(place): the skin nearest to it.
template<class Onto> Thin nail(V root, V edge, V across, V out, double half, double lift, double round, int bone, Onto onto) {
    Thin o; o.what=2; o.kind=300; const int n=4, m=5; for (int i=0;i<=n;++i) { const double u=double(i)/n, w=half*(i ? std::pow(std::sin(kPi*mix(.20,.62,u)),.5) : .55); std::vector<V> top, low; for (int j=0;j<=m;++j) { const double q=2.*j/m-1; const V x=mix(root,edge,u)+across*(q*w)-out*(round*q*q)+out*lift, s=onto(x); const double dome=std::sqrt(std::max(0.,1-q*q*.96)); const V away=unit(out+across*(q*.55)); top.push_back(s+away*(lift*(.25+.75*dome)*(i ? 1 : -.4)*(i==n ? .55 : 1))); low.push_back(s-away*(lift*(i ? .9 : 2.6))); }
        std::vector<V> v=low; for (int j=m;j>=0;--j) v.push_back(top[std::size_t(j)]); v.push_back(v.front()); o.rows.push_back(std::move(v)); o.weights.push_back({{bone,1.}}); }
    return o;
}

/// The web between two toes of those who walk on what gives way: as far as `far` of their length, drawn in between them.
inline Thin web(const std::vector<Node>& a, const std::vector<Node>& b, double far, double thin, int bone) {
    Thin o; o.what=0; o.kind=204; double w, h; const double A=double(a.size()-1), B=double(b.size()-1); const V root=mix(a.front().at,b.front().at,.5);
    for (int i=0;i<=6;++i) { const double u=far*i/6; const V p=catmull(a,u*A,w,h), q=catmull(b,u*B,w,h); std::vector<V> top, low; for (int j=0;j<=6;++j) { const double x=j/6.; V at=mix(p,q,x); at=mix(at,root,.30*std::sin(kPi*x)*u); at.y=std::max(at.y*mix(.95,.45,std::sin(kPi*x)),thin*2.5); const V up{0,thin*(i==6 ? .3 : 1),0}; top.push_back(at+up); low.push_back(at-up); }
        std::vector<V> v=low; for (int j=6;j>=0;--j) v.push_back(top[std::size_t(j)]); v.push_back(v.front()); o.rows.push_back(std::move(v)); o.weights.push_back({{bone,1.}}); }
    return o;
}

/// A finger or a toe along a bend, with its joints: n of them.
inline std::vector<Node> bent(V at, V way, V bend, double L, double r, int bone, int joints) {
    std::vector<Node> o; way=unit(way); const int n=joints*3+1; V p=at-way*(r*1.1); L+=r*1.1; for (int i=0;i<=n;++i) { const double u=double(i)/n, s=u*(joints+.35), near=std::fabs(s-std::round(s)), k=r*mix(1.04,.80,u)*(1+.13*std::exp(-near*near*40)); o.push_back({p,k,k*.94,bone}); p=p+way*(L/n); way=unit(way+bend*(1./n)); } return o; }

/// The muscles of an arm: the round of the shoulder, the upper arm, the lower one that thins to the wrist.
template<class M> void arm(M& m, int own, V sh, V el, V wr, double t, int a, int b) {
    const V up=unit(el-sh), low=unit(wr-el); V in=low-up*dot(low,up); if (len(in)<1e-6) in={0,0,1}; in=unit(in); const V side=unit(cross(up,in));
    const auto lump=[&](std::vector<Node> n, double join) { Chain q; q.bare=true; q.of=own; q.join=t*join; q.nodes=std::move(n); m.chains.push_back(std::move(q)); };
    lump({{sh+up*(t*.2)-in*(t*.1),t*1.10,t*1.10,a},{mix(sh,el,.36),t*.62,t*.62,a}},.7); lump({{mix(sh,el,.32)+in*(t*.34),t*.56,t*.56,a},{mix(sh,el,.72)+in*(t*.30),t*.42,t*.42,a}},.5); lump({{mix(sh,el,.30)-in*(t*.34),t*.52,t*.52,a},{el-in*(t*.42),t*.26,t*.26,b}},.5);
    for (double e:{1.,-1.}) lump({{mix(el,wr,.06)+side*(e*t*.24),t*.44,t*.44,b},{mix(el,wr,.34)+side*(e*t*.22),t*.46,t*.46,b},{mix(el,wr,.74)+side*(e*t*.12),t*.26,t*.26,b}},.45);
}

/// The fingers of upright ones: a row of them with their joints, and a thumb across. grip: how far they close about what the hand holds.
template<class M> void hands(M& m) {
    const Genome& g=m.g; for (std::size_t n=0;n<m.hands.size();++n) { const auto& h=m.hands[n]; const double z=h.size, grip=g.guise && n==1 && g.guise!=4 && g.guise!=2 ? 3.2 : .9; const V side=unit(cross(h.way,h.palm)); const int many=g.guise ? 3 : 4;
        const auto finger=[&](V at, V way, V bend, double L, double r, int joints) { Digit d; d.limb=h.limb; d.bone=h.bone; d.up=h.palm*-1; d.tip=g.guise ? 0 : 2; if (g.guise) { d.what=2; d.kind=0; } d.path=bent(at,way,bend,L,r,h.bone,joints); m.fingers.push_back(std::move(d)); };
        for (int k=0;k<many;++k) { const double f=2.*k/(many-1)-1; finger(h.at+side*(f*z*(g.guise ? .22 : .27))-h.way*(z*(.12+.06*f*f)),h.way+side*(f*.20),h.palm*grip,z*(g.guise ? 1.08 : .92-.12*f*f-.05*f),z*(g.guise ? .125 : .098),3); }
        finger(h.at-side*(z*.30)-h.way*(z*.40),h.palm*.7-side*.6+h.way*.4,h.way*(grip>2 ? 1.4 : .5),z*.70,z*(g.guise ? .12 : .108),2); } }

/// What each leg of a body stands on, and the fingers of its hands.
template<class M> void feet(M& m) {
    const Genome& g=m.g; const Foot kind=footOf(g); std::vector<Digit> all; hands(m); if ((g.plan==Plan::walker || g.plan==Plan::radial || g.plan==Plan::upright) && kind!=Foot::point)
    for (std::size_t i=0;i<m.legs.size();++i) { const auto& l=m.legs[i]; const std::size_t first=all.size(); const V foot=m.body.bones[std::size_t(l.foot)].at, A=l.ahead, X=unit(cross(V{0,1,0},A)); const double t=l.thick, stub=std::clamp(.20*g.hip/t,.45,1.), soft=1+.22*g.soft; const double inner=foot.x>0 ? -1 : 1;      // a leg little longer than it is thick has short toes: long ones hang over every hollow
        const double room=(std::fabs(foot.x)/t*.94-.30)/.72, grip=g.plan==Plan::radial ? stub : std::min(std::clamp(.108*g.hip/t,.36,1.),std::clamp(room,.40,1.));      // long toes need more leg over them, and may not reach under the other foot
        const auto at=[&](double a, double x, double y) { return V{foot.x,0,foot.z}+A*(a*t)+X*(x*t)+V{0,y*t,0}; }; const auto toe=[&](std::vector<Node> path, int tip, double claw, double broad) { Digit d; d.limb=l.limb; d.bone=l.foot; d.leg=int(i); d.tip=tip; d.path=std::move(path); d.claw=claw*t; d.broad=broad*t; all.push_back(std::move(d)); };
        const auto run=[&](double a0, double x0, double turn, std::initializer_list<std::array<double,3>> steps, double L, double r) { std::vector<Node> v; for (const auto& s:steps) v.push_back({at(a0+s[0]*L*std::cos(turn),x0+s[0]*L*std::sin(turn),s[1]),s[2]*r*t,s[2]*r*t*.96,l.foot}); return v; };
        switch (kind) {
        case Foot::paw: { const int n=(g.seed>>13)%4==0 && g.hunts ? 5 : 4; for (int k=0;k<n;++k) { const double f=2.*k/(n-1)-1, mid=1-f*f; toe(run(-.02+.05*mid,f*.22*soft,f*.42*soft,{{0,.30,.84},{.42,.385,1.04},{.62,.30,.94},{.84,.185,1.0},{1.,.15,.90}},(.88+.14*mid)*stub*std::clamp(g.hip/t/4.7,.68,1.),n==5 ? .150 : .170),1,(g.hunts ? .40 : .28)*stub,.085); } } break;
        case Foot::talon: { const double fine=g.pillar>.2 || g.legs>1 ? 1 : .86; for (int k=0;k<3;++k) { const double f=k-1., L=(1.42-.26*std::fabs(f))*grip; toe(run(.06,f*.20,f*.47*soft,{{0,.30,1.10},{.20,.235,.92},{.34,.19,1.02},{.47,.160,.80},{.60,.165,.90},{.73,.130,.70},{.87,.135,.76},{1.,.115,.60}},L,.185*fine),1,(g.hunts || g.fangs>0 ? .52 : .34)*grip,.105*fine); }
            if (g.legs==1 && g.plan==Plan::walker) toe({{at(-.10,inner*.22,.52),t*.15,t*.15,l.foot},{at(-.10-.24*grip,inner*.36,.38),t*.12,t*.12,l.foot},{at(-.10-.46*grip,inner*.44,.20),t*.115,t*.11,l.foot},{at(-.10-.56*grip,inner*.48,.13),t*.08,t*.08,l.foot}},1,.24*grip,.075); } break;
        case Foot::splayed: { static constexpr double turn[]{-.95,-.42,.0,.40,.92}, L[]{.62,.92,1.12,1.20,.74}; for (int k=0;k<5;++k) toe(run(.04,turn[k]*.22,turn[k]*-inner,{{0,.27,1.15},{.25,.215,.95},{.42,.16,1.02},{.60,.125,.78},{.80,.115,.82},{1.,.09,.60}},L[k]*1.15*stub,.135),1,.26*stub,.070); } break;
        case Foot::stout: { const int n=g.legs>2 || g.pillar<.3 ? 3 : 4; for (int k=0;k<n;++k) { const double f=2.*k/(n-1)-1, mid=1-f*f; toe(run(.16+.12*mid,f*.46*std::clamp(stub*1.5,.70,1.),f*.42*std::clamp(stub*1.5,.70,1.),{{0,.30,1.10},{.45,.27,1.05},{.80,.21,1.0},{1.,.19,.86}},.52*std::max(stub,.38),n==4 ? .215 : .25),3,.20,n==4 ? .19 : .22); } } break;
        case Foot::bare: if (g.guise) { for (int k=-1;k<=1;++k) { toe(bent(at(.62-.12*std::abs(k),k*.36,.25),A+X*(k*.16)+V{0,-.05,0},{0,-.25,0},t*.62,t*.165,l.foot,2),0,0,0); all.back().what=2; all.back().kind=0; } } else { for (int k=0;k<5;++k) { const double f=k/2.-1, big=k==0 ? 1.45 : 1-.06*k; const double x=-inner*f*.36; toe(run(.50-.05*k,x*.95,x*.18,{{0,.20,1.05},{.45,.185,1.0},{.80,.13,1.02},{1.,.12,.92}},.42-.045*k,.105*big),2,.0,.075*big); } } break;
        case Foot::cloven: case Foot::whole: {
            const bool one=kind==Foot::whole; const double k=(g.soft>.4 ? 1.16 : 1)*std::clamp(stub*1.4-.25,.55,1.); if (one) m.thin.push_back(hoof(at(.24,0,0),A,X,t*.50*k,t*.56*k,t*.44*k,t*.50*k,t*.26*k,0,0,l.foot));
            else for (int e:{1,-1}) { const double open=.05+.06*g.soft, turn=e*(.05+.16*g.soft); const V a=unit(A+X*turn), x=unit(cross(V{0,1,0},a)); m.thin.push_back(hoof(at(.22,e*(.235*k+open*.5),0),a,x,t*.25*k,t*.58*k,t*.40*k,t*.46*k,t*.24*k,e,t*open*.2,l.foot)); }
            if (one) toe({{at(-.03,0,.86),t*.36,t*.40,l.foot},{at(.07,0,.66),t*.35,t*.37,l.foot},{at(.15,0,.50),t*.40*k,t*.39,l.foot},{at(.20,0,.40),t*.37*k,t*.32,l.foot}},0,0,0);      // the pastern, down into the edge of the horn
            else for (double e:{1.,-1.}) toe({{at(-.04,e*.12,.86),t*.25,t*.30,l.foot},{at(.05,e*.18,.66),t*.225,t*.28,l.foot},{at(.13,e*.235*k,.48),t*.215*k,t*.28,l.foot},{at(.18,e*.25*k,.38),t*.19*k,t*.24,l.foot}},0,0,0);
            if (!one) for (double e:{1.,-1.}) { m.thin.push_back(claw(at(-.27,e*.17,.62),V{0,-1,0}-A*.35+X*(e*.18),A*-1,t*.26,t*.10,-.4,l.foot,0)); m.thin.back().kind=301; } } break;
        case Foot::column: if (!m.rough_) { const int n=g.hip>3 ? 5 : 4; const Flesh& f=m.part(l.limb); const auto onto=[&](V p) { for (int q=0;q<8;++q) p=p-f.slope(p,t*.01)*(f.core(p)*.9); return p; }; for (int k=0;k<n;++k) { const double a=(2.*k/(n-1)-1)*1.02, w=n==5 ? .15 : .185; const V d=unit(A*std::cos(a)+X*std::sin(a)), s=unit(cross(V{0,1,0},d)); const double tall=.42-.07*std::fabs(a); m.thin.push_back(nail(at(.06,0,tall)+d*(t*.92),at(.06,0,.055)+d*(t*.95),s,d,t*w,t*.085,t*.02,l.foot,onto)); m.thin.back().sits=l.limb; } } break;
        case Foot::point: break; }
        if ((kind==Foot::talon || kind==Foot::splayed) && g.soft>.4) for (std::size_t k=first;k+1<all.size() && k<first+(kind==Foot::talon ? 2 : 4);++k) m.thin.push_back(web(all[k].path,all[k+1].path,mix(.55,.92,smooth(.4,.75,g.soft)),t*.018,l.foot)); }
    for (const auto& d:m.fingers) all.push_back(d);
    if (kind==Foot::point && g.plan==Plan::walker) for (const auto& l:m.legs) {      // shell: a hook of two at the end, and spurs down the shin
        const auto& B=m.body.bones; const V K=B[std::size_t(l.b)].at, H=B[std::size_t(l.c)].at, F=B[std::size_t(l.foot)].at; const double t=l.thick; const V A=l.ahead, X=unit(cross(V{0,1,0},A)), shin=unit(H-K), back_=unit(cross(shin,X))*(dot(cross(shin,X),A)>0 ? -1. : 1.);
        for (double e:{1.,-1.}) m.thin.push_back(claw(V{F.x,t*.22,F.z}+A*(t*.02),A+X*(e*.55)+V{0,.10,0},{0,1,0},t*.62,t*.115,.75,l.foot,t*.004));
        for (int k=0;k<5;++k) { const double u=.18+.17*k, e=k%2 ? 1 : -1; const V p=mix(K,H,u); m.thin.push_back(claw(p+back_*(t*.25)+X*(e*t*.13),back_+shin*.55+X*(e*.45),back_*-1,t*(1.05-.105*k),t*.105,.25,l.b,-1e9)); m.thin.back().kind=301; } }

    // Whoever asks for the size alone needs no skin on the toes: only how far they reach (measure() of Creature.h, for hundreds of kinds at once).
    if (m.rough_) { for (const auto& d:all) { Thin t; for (const auto& n:d.path) { const double floor=d.leg>=0 ? 0 : -1e9; t.rows.push_back({{n.at.x-n.wide,std::max(floor,n.at.y-n.deep),n.at.z-n.wide},{n.at.x+n.wide,n.at.y+n.deep,n.at.z+n.wide}}); } m.thin.push_back(std::move(t)); } return; }
    // The digits as bodies of their own; then the skin of each and that of its limb are told of one another.
    std::vector<int> met; for (auto& d:all) { m.digits_.emplace_back(); Flesh& f=m.digits_.back(); M::cones(f,d.path,0,0); f.join={1e-3}; f.bound(); double r=0; for (const auto& n:d.path) r=std::max(r,n.wide); f.fillet=r*.95; f.touch={&m.part(d.limb)}; met.push_back(int(m.digits_.size())-1); }
    for (std::size_t i=0;i<all.size();++i) { Flesh& own=m.part_(all[i].limb); own.fillet=m.digits_[std::size_t(met[i])].fillet; own.touch.push_back(&m.digits_[std::size_t(met[i])]); }
    for (std::size_t i=0;i<all.size();++i) { const Digit& d=all[i]; const Flesh& f=m.digits_[std::size_t(met[i])]; Thin t; t.what=d.what; t.kind=d.kind; t.on=met[i]; const double last=double(d.path.size()-1); double w, h; V side=unit(cross(d.up,d.path.back().at-d.path.front().at)); if (len(cross(d.up,d.path.back().at-d.path.front().at))<1e-9) side={1,0,0};
        const double thick=d.leg>=0 ? m.legs[std::size_t(d.leg)].thick : 0; const auto put=[&](V c, V way, double part) { const V s=unit(side-way*dot(side,way)), u=cross(way,s); std::vector<V> v; for (int j=0;j<12;++j) { const double a=-2*kPi*j/12; V x=c+s*(std::cos(a)*w*part)+u*(std::sin(a)*h*part); const double e=w*.04; for (int q=0;q<5;++q) x=x-f.slope(x,e)*(f.at(x)*.92);
                if (d.leg>=0) { const double low=-.25*thick, top=.07*thick, floor=.012*thick; if (x.y<top) { const double q=std::max(0.,(x.y-low)/(top-low)); x.y=floor+(top-floor)*q*q; } x.y+=m.arch(m.legs[std::size_t(d.leg)],x)*(1-smooth(0,.6*thick,x.y)); } v.push_back(x); } v.push_back(v.front()); t.rows.push_back(std::move(v)); t.weights.push_back({{d.bone,1.}}); };
        const int n=std::max(10,int(d.path.size()-1)*3/2); const auto tangent=[&](double q) { double a, b; return unit(catmull(d.path,std::min(q+.05,last),a,b)-catmull(d.path,std::max(q-.05,0.),a,b)); }; for (int k=0;k<=n;++k) { const double q=last*k/n; const V c=catmull(d.path,q,w,h); put(c,tangent(q),1); }
        const V tip=catmull(d.path,last,w,h), way=tangent(last); for (double a:{.42,.85,1.22,1.50}) put(tip+way*(std::sin(a)*w),way,std::cos(a));
        m.thin.push_back(std::move(t)); const double lift=d.leg>=0 ? m.arch(m.legs[std::size_t(d.leg)],tip) : 0, floor=d.leg>=0 ? thick*.006+lift : -1e9; const V up=unit(d.up-way*dot(d.up,way)), tall=V{0,lift,0};
        if (d.tip==1) m.thin.push_back(claw(tip+up*(h*.30)-way*(w*.15)+tall,way+up*.34,up,d.claw+w*.9,std::max(d.broad,w*.5),1.35,d.bone,floor));
        else if (d.tip>=2) { const V across=unit(cross(up,way)); const double half=d.tip==3 ? w*.92 : w*.74; const auto onto=[&](V p) { for (int q=0;q<6;++q) p=p-f.slope(p,w*.04)*(f.core(p)*.9); return p; }; auto e=nail(tip-way*(w*(d.tip==3 ? .55 : .75))+up*h,tip+way*(w*(d.tip==3 ? 1.02 : .82))+up*(h*(d.tip==3 ? .05 : .35)),across,unit(up+way*(d.tip==3 ? .8 : .35)),half,w*(d.tip==3 ? .24 : .10),w*.35,d.bone,onto); if (lift>0) for (auto& r:e.rows) for (auto& p:r) p.y+=lift; if (d.what==2) e.kind=0; m.thin.push_back(std::move(e)); } }
}


/// What holds a wing: the arm along its front edge with elbow and wrist, and from the wrist long fingers through the skin, or quills that stand apart at the end.
/// many: one of three pairs or more, each drawn with fewer rows, or the wings alone would weigh as much as a body.
/// front(s), rear(s): its edges at a share of its length; own(s): the bones there.
template<class Front, class Rear, class Own> void wing(std::vector<Thin>& out, bool quills, int fingers, double chord, V up, Front front, Rear rear, Own own, bool many=false) {
    const auto tube=[&](auto place, auto thick, auto share, int rows, int cols, int kind) { Thin t; t.what=0; t.kind=kind; for (int i=0;i<=rows;++i) { const double u=double(i)/rows; const V p=place(u), d=unit(place(std::min(1.,u+.02))-place(std::max(0.,u-.02))), a=unit(cross(up,d)), b=cross(d,a); const double r=thick(u)*(i==rows ? .15 : 1); std::vector<V> v; for (int j=0;j<=cols;++j) { const double q=-2*kPi*(j%cols)/cols; v.push_back(p+a*(std::cos(q)*r)+b*(std::sin(q)*r)); } t.rows.push_back(std::move(v)); t.weights.push_back(own(share(u))); } out.push_back(std::move(t)); };
    const auto bump=[](double u, double at, double wide) { return std::exp(-std::pow((u-at)/wide,2.)); }; const double end=quills ? .72 : .985; const auto line=[&](double u) { const double s=u*end; return front(s)-V{0,0,chord*(.055*(1-s)+.10*bump(s,.24,.12))}; };
    tube(line,[&](double u) { const double s=u*end; return chord*((quills ? .070 : .062)*std::pow(1-u,.8)+.010+.018*bump(s,.24,.035)+.020*bump(s,.47,.035)+.022*bump(s,.10,.09)); },[&](double u) { return u*end; },many ? 16 : 24,8,201);
    if (!quills) { const double wrist=.47; for (int f=1;f<fingers;++f) { const double s=double(f)/fingers, from=std::min(wrist,.24+.55*s); const V a=line(from/end), b=rear(s), knee=mix(a,b,.40)+(front(s)-rear(s))*.10; tube([&](double u) { const double k=u*.94; return mix(mix(a,knee,k),mix(knee,b,k),k); },[&](double u) { return chord*(.017*(1-.72*u)+.007*bump(u,.42,.05)); },[&](double u) { return mix(from,s,u); },12,6,202); }
        Thin c=claw(line(wrist/end),V{0,0,1}+up*.35,up,chord*.16,chord*.026,1.2,0,-1e9); for (auto& w:c.weights) w=own(wrist); out.push_back(std::move(c)); }
    else { const V along=unit(front(1)-front(0)); for (int k=0;k<9;++k) { const double q=k/8., s=mix(.64,.965,q), L=len(front(s)-rear(s))*mix(.90,.55,q)+chord*(.06+.62*std::sin(kPi*(.05+.60*q)))*std::min(1.,.06+1.5*q), wide=std::max(chord*.070,len(front(1)-front(0))*.405/8*.78); const V way=unit(V{0,0,-1}*(1-.80*q)+along*(.18+.92*q)), side=unit(cross(up,way)); V p=front(s)-V{0,0,chord*.10*(1-q)}+up*(chord*(.004*k)); Thin t; t.what=1; t.kind=203;
            const int rows=many ? 5 : 8; for (int i=0;i<=rows;++i) { const double u=double(i)/rows, w=wide*std::pow(std::sin(kPi*mix(.16,.985,u)),.45)*mix(1,.80,u); std::vector<V> v; const V c=p+way*(L*u)+up*(L*.07*u*u); for (int j=0;j<=6;++j) { const double a=2*kPi*(j%6)/6; v.push_back(c+side*(std::cos(a)*w)+up*(std::sin(a)*chord*.006*(1-.6*u))); } t.rows.push_back(std::move(v)); t.weights.push_back(own(s)); } out.push_back(std::move(t)); } }
}

} // namespace detail::limb
} // namespace aiverse::genesis::creature

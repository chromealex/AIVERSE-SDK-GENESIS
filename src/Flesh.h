#pragma once
// GENESIS, the full body of a kind. Descent.h judges bodies as bare numbers, tens of thousands of them; here one of them gets everything the others read (Soma.h):
// tissues, joints, muscles, skin, eyes, a mouth, and it is put on its feet. Nothing new is decided here but what is marked GIVEN.
//
//   auto d=descent::Descent(descent::world(environment),seed); d.run(100000);
//   const soma::Tree tree=descent::tree(d);                 // the living kinds with all their forebears
//   const soma::Body body=descent::body(d,tree.kinds[k].number);
#include "Descent.h"

namespace aiverse::genesis::descent {
namespace detail {
inline V turned(V v, V k, double c, double s) { return v*c+soma::cross(k,v)*s+k*(soma::dot(k,v)*(1-c)); }
/// How far a rod reaches to one side of its middle line in the direction n.
inline double reaches(const Bit& b, V n) { const double x=soma::dot(n,b.side)*b.w, y=soma::dot(n,b.up)*b.h; return std::sqrt(x*x+y*y); }
inline double lowest(const Bit& b) { return std::min(b.a.y,b.b.y)-reaches(b,{0,1,0}); }
/// Turns a whole limb about its root.
inline void lean(Small& o, const embryo::Limb& l, V k, double c, double s) { const V root=o.bits[std::size_t(l.first)].a; for (int i=l.first;i<l.first+l.links+l.ends;++i) { auto& q=o.bits[std::size_t(i)]; q.a=root+turned(q.a-root,k,c,s); q.b=root+turned(q.b-root,k,c,s); q.side=turned(q.side,k,c,s); q.up=turned(q.up,k,c,s); q.way=turned(q.way,k,c,s); } }
/// Turns a limb out from its root until nothing of it is below `y`. Both of a pair turn alike.
inline void raise(Small& o, const soma::V& ahead, const embryo::Limb& l, double y) {
    const int end=l.first+l.links+l.ends; const V root=o.bits[std::size_t(l.first)].a, tip=o.bits[std::size_t(l.first+l.links-1)].b; const auto low=[&](V k, double f) { const double c=dmath::cos(f), s=dmath::sin(f); double m=1e18; for (int i=l.first;i<end;++i) { Bit b=o.bits[std::size_t(i)]; b.a=root+turned(b.a-root,k,c,s); b.b=root+turned(b.b-root,k,c,s); b.side=turned(b.side,k,c,s); b.up=turned(b.up,k,c,s); m=std::min(m,lowest(b)); } return m; };
    V out=tip-root; out.y=0; if (soma::len(out)<.05*l.length) { const auto& seat=o.bits[std::size_t(l.row)]; out=root-(seat.a+seat.b)*.5; out.y=0; } if (soma::len(out)<1e-6*l.length) out=ahead; out.y=0; if (soma::len(out)<1e-9) out={0,0,1}; out=soma::unit(out);
    const V k=soma::unit(soma::cross({0,-1,0},out)); const double now=low(k,0); if (now>=y-1e-9) return;      // from straight down towards out
    double a=0, b=0; while (b<2.6 && low(k,b)<y) { a=b; b+=.1; } for (int i=0;i<24;++i) { const double m=.5*(a+b); (low(k,m)<y ? a : b)=m; }
    lean(o,l,k,dmath::cos(b),dmath::sin(b)); }
}

/// The full body of a genome that lives in a place.
inline soma::Body body(const World& world, int where, const Genome& genome) {
    using namespace detail; const Place& p=world.places[std::size_t(where)]; const Whole G(genome); auto kept=std::make_unique<Small>(); Small& o=*kept; embryo::grow(genome,G,o); const Trait t=judge(world,p,o,G); soma::Body B; B.rods.resize(std::size_t(o.n)); B.coats.resize(std::size_t(o.n)); B.stuff.chitin=G.chitin; B.stuff.mineral=G.chitin ? "calcite" : "apatite";
    const V ahead=o.bits[0].way*-1; const auto foot=[&](int i) { return (t.steps>>i&1)!=0; };
    // ---- on its feet, or on its belly; who floats keeps the shape it grew in
    double floor=1e18, reach=1e18; for (int i=0;i<o.trunk;++i) floor=std::min(floor,lowest(o.bits[std::size_t(i)]));
    if (p.realm!=Realm::open) {
        for (int i=0;i<o.limbCount;++i) if (foot(i) && o.limbs[std::size_t(i)].ends) { const auto& l=o.limbs[std::size_t(i)]; const Bit last=o.bits[std::size_t(l.first+l.links-1)]; V f=ahead; f.y=0; if (o.fold>1 || soma::len(f)<.3) { f=last.b-o.centre; f.y=0; } f=soma::len(f)<1e-9 ? V{0,0,1} : soma::unit(f); const V side=soma::cross({0,1,0},f);      // the ends of a foot lie flat, spread as they grew
            for (int e=0;e<l.ends;++e) { auto& b=o.bits[std::size_t(l.first+l.links+e)]; const double q=(e/(l.ends-1.)-.5)*1.3; const bool same=soma::dot(last.side,side)>=0; b.way=f*dmath::cos(q)+side*(dmath::sin(q)*(same ? 1 : -1)); b.a=last.b; b.b=b.a+b.way*b.L; b.up={0,1,0}; b.side=soma::cross(b.up,b.way); } }
        const auto bottom=[&](const embryo::Limb& l) { double m=1e18; for (int j=0;j<l.links+l.ends;++j) m=std::min(m,lowest(o.bits[std::size_t(l.first+j)])); return m; };
        for (int turn=0;turn<4;++turn) { if (t.stands) { V mean; double n=0; for (int i=0;i<o.limbCount;++i) if (foot(i)) { const auto& l=o.limbs[std::size_t(i)]; mean=mean+o.bits[std::size_t(l.first+l.links-1)].b; ++n; }      // legs lean until the feet stand round the middle of the weight
            V off=o.centre-mean*(1/n); off.y=0; const double far=soma::len(off); if (far>1e-9) for (int i=0;i<o.limbCount;++i) if (foot(i)) { const auto& l=o.limbs[std::size_t(i)]; const V root=o.bits[std::size_t(l.first)].a; const double h=std::max(root.y-o.bits[std::size_t(l.first+l.links-1)].b.y,1e-9), a=std::min(.6,far/h); lean(o,l,soma::unit(soma::cross({0,-1,0},off)),dmath::cos(a),dmath::sin(a)); } }
        if (t.stands) { reach=1e18; for (int i=0;i<o.limbCount;++i) if (foot(i)) reach=std::min(reach,floor-bottom(o.limbs[std::size_t(i)])); reach=std::max(reach,0.); } else reach=0;
        for (int i=0;i<o.limbCount;++i) raise(o,ahead,o.limbs[std::size_t(i)],floor-reach); } }
    else reach=0;
    { double y=1e18; for (int i=0;i<o.n;++i) y=std::min(y,lowest(o.bits[std::size_t(i)])); if (p.realm!=Realm::open) y=std::min(y,floor-reach); for (int i=0;i<o.n;++i) { o.bits[std::size_t(i)].a.y-=y; o.bits[std::size_t(i)].b.y-=y; } }
    // ---- rods
    const double R=std::sqrt(o.area/(4*kPi)), skin=1e-5+.004*R+2e-4*G.seal; const int headRow=o.eyeCount ? o.eyes[0].row : 0; double grey=t.brainKg;
    for (int i=0;i<o.n;++i) {
        const auto& b=o.bits[std::size_t(i)]; auto& r=B.rods[std::size_t(i)]; r.parent=b.parent; r.chain=b.chain; r.link=b.link; r.order=b.order; r.twin=b.twin; r.a=b.a; r.b=b.b; r.side=b.side; r.up=b.up; const bool trunk=i<o.trunk, root=!trunk && b.link==0; r.at=root ? .5 : 1; if (!i) r.at=0;
        const auto* before=trunk ? (i ? &o.bits[std::size_t(i-1)] : nullptr) : root ? nullptr : &o.bits[std::size_t(b.parent)]; const auto* after=i+1<o.n && o.bits[std::size_t(i+1)].parent==i && o.bits[std::size_t(i+1)].chain==b.chain && b.order<2 && o.bits[std::size_t(i+1)].order==b.order ? &o.bits[std::size_t(i+1)] : nullptr;
        const double open=trunk ? .85 : 1.15, shut=trunk ? .75 : .8; r.wideA=before && b.order<2 ? .5*(before->w+b.w) : b.w*open; r.highA=before && b.order<2 ? .5*(before->h+b.h) : b.h*open; r.wideB=after ? .5*(after->w+b.w) : b.w*shut; r.highB=after ? .5*(after->h+b.h) : b.h*shut;
        const double rad=radius(b), whole=b.kg; const bool stiffened=b.q>.01; r.kg[soma::hard]=stiffened ? b.hardKg : 0; r.kg[soma::muscle]=b.muscleKg; r.kg[soma::fat]=b.fatKg; double rest=std::max(0.,whole-r.kg[soma::hard]-b.muscleKg-b.fatKg); r.skin=std::min(skin,.3*rad); r.fat=rad*(1-std::sqrt(std::max(0.,1-b.fat)));
        if (i==headRow) { const double n=std::min(grey,.6*rest); r.kg[soma::nerve]=n; rest-=n; } const double hide=trunk ? std::min(rest*.5,2*kPi*rad*b.L*r.skin*embryo::kFleshKg) : rest; r.kg[soma::soft]=hide; r.kg[soma::organ]=rest-hide; r.mass=0; for (double v:r.kg) r.mass+=v;
        r.centre=(b.a+b.b)*.5; r.inertia={r.mass*(b.h*b.h/4+b.L*b.L/12),r.mass*(b.w*b.w/4+b.L*b.L/12),r.mass*(b.w*b.w+b.h*b.h)/4};
        if (stiffened) { r.shell=b.shell; r.hardR=b.ro*rad; r.hardT=(b.ro-b.ri)*rad; r.mineral=b.mineral; r.stiff=stiff(b.mineral,G.chitin); r.strong=strong(b.mineral,G.chitin); r.dense=embryo::denseHard(b.mineral); } else r.bendPa=.5*kPull*b.muscle;
        // GIVEN(joints): how far joints turn: a trunk .35 a joint and .12 inside a shell, a root one radian to both sides, further links until the flesh meets; by the shape the ends grow into.
        if (trunk) { const double k=stiffened && b.shell>.5 ? .12 : stiffened ? .35 : .6; r.axis=b.side; r.low=-k; r.high=k; r.swing=k; r.twist=.3*k; }
        else if (b.order==2) { r.axis=b.side; r.low=-.3; r.high=1.5; r.swing=.2; }
        else if (root) { r.axis=b.side; r.low=-1.1; r.high=1.1; r.swing=stiffened && b.shell>.5 ? .5 : .9; r.twist=stiffened && b.shell>.5 ? .4 : .7; }
        else { const V turn=soma::cross(o.bits[std::size_t(b.parent)].way,b.way); const double s=soma::len(turn), bent=dmath::atan2(s,soma::dot(o.bits[std::size_t(b.parent)].way,b.way)); if (s>.1) { r.axis=turn*(1/s); r.low=-bent; r.high=std::max(.2,2.5-bent); } else { r.axis=b.side; r.low=-.15; r.high=2.3; } if (!stiffened) { r.low=-1.5; r.high=1.5; r.swing=1.5; r.twist=.3; } }
        auto& c=B.coats[std::size_t(i)]; const double hair=G.coat*std::min(.05,.4*R); if (stiffened && b.shell>.5) { c.cover=soma::Cover::plates; c.share=1; c.thick=r.hardT; c.facing=b.up; } else if (G.coat>.03) { c.cover=t.fly>0 && G.warm>.2 ? soma::Cover::feathers : soma::Cover::fur; c.length=hair*(trunk ? 1 : .6); c.density=25*G.coat+2; c.share=1; } else if (G.seal>.3 && !B.stuff.chitin) { c.cover=soma::Cover::scales; c.thick=2e-4*G.seal; c.share=1; } }
    for (const auto& r:B.rods) { B.mass+=r.mass; B.centre=B.centre+r.centre*r.mass; } B.centre=B.centre*(1/B.mass);
    // ---- muscles: two against each other at every joint of a limb, four round every joint of the trunk
    const auto pull=[&](int from, int joint, V axis, double sign, double area, double kg, double arm, bool holds) {
        const auto &u=B.rods[std::size_t(from)], &r=B.rods[std::size_t(joint)]; if (area<=0 || kg<=0) return; const V way=soma::unit(r.b-r.a), n=soma::unit(soma::cross(axis,way))*sign; soma::Muscle m; m.from=from; m.to=joint; m.joint=joint; m.sign=sign; m.area=area; m.kg=kg; m.fibre=kg/(embryo::kMuscleKg*area); m.force=kPull*area; m.lever=arm; m.slow=t.fly>0 && r.order==1 && r.link==0 && o.bits[std::size_t(joint)].sheet>0 ? .1 : holds ? .7 : .4;
        m.start=u.a+(u.b-u.a)*(r.order==1 && r.link==0 ? .5 : .3)+n*arm; m.end=r.a+way*(.2*soma::len(r.b-r.a))+n*arm; const double far=soma::len(m.end-m.start); m.fibre=std::min(m.fibre,.9*far); m.tendon=far-m.fibre; m.tendonArea=m.force/3e7; m.belly=std::sqrt(kg/(embryo::kMuscleKg*m.fibre*kPi)); B.muscles.push_back(m); };
    std::array<double,20> left{}; for (int i=0;i<o.trunk;++i) left[std::size_t(i)]=o.bits[std::size_t(i)].muscleKg;
    for (int k=0;k<o.limbCount;++k) { const auto& l=o.limbs[std::size_t(k)]; const auto& seat=o.bits[std::size_t(l.row)]; const V end=o.bits[std::size_t(l.first+l.links-1)].b; int mates=0; for (int q=0;q<o.limbCount;++q) mates+=o.limbs[std::size_t(q)].row==l.row;
        for (int j=0;j<l.links;++j) { const int i=l.first+j; const auto& b=o.bits[std::size_t(i)]; const auto& r=B.rods[std::size_t(i)]; const int from=j ? i-1 : l.row; const double area=j ? o.bits[std::size_t(from)].muscle*kPi*o.bits[std::size_t(from)].w*o.bits[std::size_t(from)].h : rootArea(b,seat); double kg=j ? o.bits[std::size_t(from)].muscleKg : rootKg(b,seat,mates,o.trunk); if (!j) { const int n=seats(b,o.trunk), from0=std::clamp(l.row-n/2,0,o.trunk-n); double has=0; for (int q=0;q<n;++q) has+=std::max(0.,left[std::size_t(from0+q)]); kg=std::min(kg,.9*has); for (int q=0;q<n;++q) left[std::size_t(from0+q)]-=kg*std::max(0.,left[std::size_t(from0+q)])/std::max(has,1e-30); }
            const double up=soma::dot(r.axis,soma::cross(end-b.a,{0,1,0})), holds=foot(k) ? (up>0 ? -1 : 1) : 1; pull(from,i,r.axis,holds,area*kBearing,kg*kBearing,lever(b),foot(k)); pull(from,i,r.axis,-holds,area*(1-kBearing),kg*(1-kBearing),lever(b),false); }
        const Bit& last=o.bits[std::size_t(l.first+l.links-1)]; for (int e=0;e<l.ends;++e) { const int i=l.first+l.links+e; const auto& b=o.bits[std::size_t(i)]; const double area=last.muscle*kPi*last.w*last.h/l.ends, kg=last.muscleKg/l.ends; const double sign=foot(k) && soma::dot(B.rods[std::size_t(i)].axis,soma::cross(b.way,{0,1,0}))>0 ? -1 : 1; pull(l.first+l.links-1,i,B.rods[std::size_t(i)].axis,sign,area*kBearing,kg*kBearing,lever(b),foot(k)); pull(l.first+l.links-1,i,B.rods[std::size_t(i)].axis,-sign,area*(1-kBearing),kg*(1-kBearing),lever(b),false); } }
    for (int i=1;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; const double kg=std::max(0.,.5*(left[std::size_t(i-1)]*(i==1 ? 2 : 1)+left[std::size_t(i)]*(i==o.trunk-1 ? 2 : 1))), area=kg/(embryo::kMuscleKg*b.L), k=b.q>.01 && b.shell>.5 ? .6 : .7; for (int s=-1;s<2;s+=2) { pull(i-1,i,b.side,s,area*.25,kg*.25,k*b.h,true); pull(i-1,i,b.up,s,area*.25,kg*.25,k*b.w,false); } }
    // ---- skin between
    for (int k=0;k<o.limbCount;++k) { const auto& l=o.limbs[std::size_t(k)]; soma::Membrane m; const auto close=[&] { if (m.rods.size()) B.membranes.push_back(m); m=soma::Membrane{}; };
        for (int j=0;j<l.links;++j) { const int i=l.first+j; const auto& b=o.bits[std::size_t(i)]; if (b.sheet<=1e-6*l.length) { close(); continue; } const bool on=j+1<l.links && o.bits[std::size_t(i+1)].sheet>1e-6*l.length; if (m.rods.empty()) { m.edge.push_back(b.a); m.rim.push_back(b.a-b.up*b.sheet); } m.rods.push_back(i); m.edge.push_back(b.b); m.rim.push_back(b.b-(on ? soma::unit(b.up+o.bits[std::size_t(i+1)].up)*(.5*(b.sheet+o.bits[std::size_t(i+1)].sheet)) : b.up*b.sheet)); m.area+=b.sheet*b.L; m.thick=std::max(m.thick,embryo::sheetThick(b.L+b.sheet)); m.feathered=B.coats[std::size_t(i)].cover==soma::Cover::feathers; } close(); }
    // ---- senses, mouth, ground
    for (int i=0;i<o.eyeCount;++i) { const auto& e=o.eyes[std::size_t(i)]; const auto& b=o.bits[std::size_t(e.row)]; const double c=dmath::cos(e.angle), s=dmath::sin(e.angle); const V out=soma::unit(b.up*(c*b.h)+b.side*(s*b.w)); soma::Sense q; q.what=soma::Feels::light; q.rod=e.row; q.at=(b.a+b.b)*.5+b.up*(c*b.h)+b.side*(s*b.w); q.look=soma::unit(out+ahead*.5); q.radius=e.radius; q.cone=1.3; q.finest=std::max(1.22*5e-7/std::max(e.radius,1e-9),2e-6/std::max(1.6*e.radius,1e-9)); q.twin=e.twin; B.senses.push_back(q); }      // the smallest angle: waves at a pupil as wide as the radius, or cells 2 um apart
    B.mouth.rod=0; B.mouth.at=o.bits[0].a; B.mouth.look=ahead; B.mouth.wide=t.mouth; B.mouth.gape=t.mouth*(.5+.5*t.hardMouth); B.mouth.bite=t.bite; B.mouth.jaws=o.bits[0].q>.01 && t.hardMouth>.05 ? (o.fold>1 ? o.fold : 2) : 0;
    { soma::Sense q; q.what=soma::Feels::scent; q.rod=0; q.at=B.mouth.at; q.look=ahead; q.radius=.3*t.mouth; q.cone=kPi; B.senses.push_back(q); }
    for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; if (foot(i)) continue; const int j=l.first+l.links-1; const auto& b=o.bits[std::size_t(j)]; if (soma::len(o.bits[std::size_t(l.first)].a-o.bits[0].a)<l.length) B.mouth.helpers.push_back(b.chain); soma::Sense q; q.what=soma::Feels::touch; q.rod=j; q.at=b.b; q.look=b.way; q.radius=radius(b); q.cone=kPi; B.senses.push_back(q); }
    if (p.realm!=Realm::open) {
        for (int i=0;i<o.limbCount;++i) if (foot(i)) { const auto& l=o.limbs[std::size_t(i)]; const int j=l.first+l.links-1; const auto& e=o.bits[std::size_t(j)]; const int grip=e.q>.05 && e.shell>.5 ? 1 : 0; for (int q=0;q<l.ends;++q) { const auto& b=o.bits[std::size_t(j+1+q)]; const V m=b.a+b.way*detail::presses(b,e,l.ends,t.kg*world.g/std::max(1,t.feet)); B.ground.push_back({j+1+q,{m.x,0,m.z},1.4*b.w*b.L,grip}); } if (!l.ends) B.ground.push_back({j,{e.b.x,0,e.b.z},.8*kPi*e.w*e.h,grip}); }
        if (!t.stands) for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; if (lowest(b)>.15*radius(b)) continue; const V m=b.a.y<b.b.y-.1*b.L ? b.a : b.b.y<b.a.y-.1*b.L ? b.b : (b.a+b.b)*.5; B.ground.push_back({i,{m.x,0,m.z},b.w*b.L,0}); } }
    // ---- the whole
    { V lo{1e18,1e18,1e18}, hi{-1e18,-1e18,-1e18}; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; for (const V q:{b.a,b.b}) { const double x=reaches(b,{1,0,0}), y=reaches(b,{0,1,0}), z=reaches(b,{0,0,1}); lo={std::min(lo.x,q.x-x),std::min(lo.y,q.y-y),std::min(lo.z,q.z-z)}; hi={std::max(hi.x,q.x+x),std::max(hi.y,q.y+y),std::max(hi.z,q.z+z)}; } } B.width=hi.x-lo.x; B.height=hi.y-lo.y; B.length=hi.z-lo.z; }
    B.mirror=o.mirror; B.fold=o.fold;
    // GIVEN(colours): brown to black by melanin, yellow to red by what is eaten, paler below; by eyes, light and hiding places.
    { const double hue=genome.whole(embryo::gHue), pale=genome.whole(embryo::gPale), warm=std::max(0.,hue), dark=std::max(0.,-hue); const std::array<double,3> skin_{.42,.30,.20}, black{.03,.025,.02}, red{.60,.20,.04}; for (std::size_t i=0;i<3;++i) { const double c=skin_[i]*(1-warm-dark*.9)+red[i]*warm+black[i]*dark*.9; B.colour[i]=c; B.colour2[i]=pale>0 ? c+(.75-c)*.8*pale : c*(1+.8*pale); } B.pattern=std::max(0.,genome.whole(embryo::gMarks)); }
    auto& L=B.life; L.water=wet(p.realm) ? 1 : p.realm==Realm::shore ? .5 : 0; L.warm=std::min(1.,G.warm*1.6); L.bodyC=t.C; L.restW=t.restW; L.fieldW=t.needW; L.walk=t.walk; L.run=t.run; L.swim=t.swim; L.fly=t.fly; L.oxygenW=t.oxygenW; L.costJkgm=t.cost; L.brainKg=t.brainKg; L.youngKg=std::min(t.young,.5*t.kg); L.spanY=1/std::max(t.deaths,1e-9); L.matureY=t.tissue*t.kg/(t.restW*3.156e7); L.young=t.restW*3.156e7/(1.3*t.tissue*L.youngKg); return B; }      // as if it put as much into flesh as it burns at rest

/// A kind by its number, living or gone; nothing if there is none.
inline const Kin* kin(const Descent& d, int number) { for (const auto& k:d.living) if (k.number==number) return &k; for (const auto& k:d.gone) if (k.number==number) return &k; return nullptr; }
inline soma::Body body(const Descent& d, const Kin& k) { auto b=body(d.world,k.place,k.genome); b.species=k.number; b.parent=k.parent; b.bornMy=k.born; for (std::size_t i=0;i<k.diet.size();++i) b.life.diet[i]=k.diet[i]; b.life.perKm2=k.gone<0 ? k.many*1e6 : 0; b.life.spanY=1/(k.trait.deaths+k.hunted); return b; }
inline soma::Body body(const Descent& d, int number) { const Kin* k=kin(d,number); return k ? body(d,*k) : soma::Body{}; }

/// The living kinds and every forebear they had, first ones first.
inline soma::Tree tree(const Descent& d, std::uint64_t seed=0) {
    soma::Tree t; t.seed=seed; t.ageMy=d.ageMy; std::vector<const Kin*> all(std::size_t(d.numbers),nullptr); for (const auto& k:d.gone) all[std::size_t(k.number)]=&k; for (const auto& k:d.living) all[std::size_t(k.number)]=&k; std::vector<bool> wanted(all.size()); for (const auto& k:d.living) for (int n=k.number;n>=0 && !wanted[std::size_t(n)];n=all[std::size_t(n)] ? all[std::size_t(n)]->parent : -1) wanted[std::size_t(n)]=true;
    auto o=std::make_unique<Small>(); for (std::size_t n=0;n<all.size();++n) { if (!wanted[n] || !all[n]) continue; const Kin& k=*all[n]; const Trait& q=k.trait; const Whole G(k.genome); embryo::grow(k.genome,G,*o); soma::Kind s; s.number=int(n); s.parent=k.parent; s.bornMy=k.born; s.goneMy=k.gone; s.alive=k.gone<0; s.mass=q.kg; s.perKm2=s.alive ? k.many*1e6 : 0; s.meat=k.diet[flesh]; s.chitin=G.chitin;
        const Realm r=d.world.places[std::size_t(k.place)].realm; s.realm=q.fly>0 ? Realm::air : r==Realm::ground && q.climbs>.5 && k.diet[leaves]+k.diet[seeds]>.6 && d.world.places[std::size_t(k.place)].tall>5 ? Realm::crowns : r;
        auto& L=s.life; for (std::size_t i=0;i<k.diet.size();++i) L.diet[i]=k.diet[i]; L.water=wet(r) ? 1 : r==Realm::shore ? .5 : 0; L.warm=std::min(1.,G.warm*1.6); L.bodyC=q.C; L.restW=q.restW; L.fieldW=q.needW; L.walk=q.walk; L.run=q.run; L.swim=q.swim; L.fly=q.fly; L.oxygenW=q.oxygenW; L.costJkgm=q.cost; L.brainKg=q.brainKg; L.youngKg=std::min(q.young,.5*q.kg); L.spanY=1/(q.deaths+k.hunted); L.matureY=q.tissue*q.kg/(q.restW*3.156e7); L.young=q.restW*3.156e7/(1.3*q.tissue*L.youngKg); L.perKm2=s.perKm2;
        double hard=0, out=0, floor=1e18; for (int i=0;i<o->n;++i) { const auto& b=o->bits[std::size_t(i)]; hard+=b.hardKg; out+=b.hardKg*b.shell; if (i<o->trunk) floor=std::min(floor,detail::lowest(b)); } s.hard=hard/o->kg; s.shell=hard>0 ? out/hard : 0; s.eyes=o->eyeCount; s.mirror=o->mirror; s.fold=o->fold; for (int i=0;i<o->eyeCount;++i) { const auto& e=o->eyes[std::size_t(i)]; const auto& b=o->bits[std::size_t(e.row)]; s.pupil=std::max(s.pupil,e.radius); s.seenY=std::max(s.seenY,(b.a.y+b.b.y)*.5-floor+q.height); }
        s.headKg=std::max(q.brainKg,std::min(.04*q.kg,.25*q.restW/(11*std::min(1.,std::max(q.pace,.05)/4.1))));       // a quarter more than it burns at rest, spent on nerves of 11 W/kg; no more than a 25th of the body
        for (int i=0;i<o->limbCount;++i) { const auto& l=o->limbs[std::size_t(i)]; const auto &b=o->bits[std::size_t(l.first)], &e=o->bits[std::size_t(l.first+l.links-1)]; soma::Limb m; m.chain=b.chain; m.bears=(q.steps>>i&1)!=0; m.length=l.length; m.reach=std::max(0.,l.length-soma::len(b.a-o->bits[0].a)); m.tips=std::max(1,l.ends); m.bends=b.q<=.01 && e.q<=.01; m.grip=kPull*e.muscle*kPi*e.w*e.h*.3; s.limbs.push_back(m); }       // a third of the pull reaches what is held
        s.genome=embryo::text(k.genome); t.kinds.push_back(std::move(s)); }
    return t; }

} // namespace aiverse::genesis::descent

#pragma once
#include "Skeleton.h"
// GENESIS, a people in a shell: limbs of hard tubes with a joint at each end, rings round the body that slide one under the next, a cap over the crown, claws with teeth. Which
// planets raise them, and why: Minds.h. Here is how such a body is put together, and that part is GIVEN, not reckoned:
//   the rings     each covers the front of the ring behind it, so the body can bend; the back is thicker where the genome has a shell
//   the limbs     a tube to a segment, flared where the next one goes in and cut away on the inside of the joint; what shows there is the soft skin
//   the spines    along the outside of the limbs, and by the people along the flanks or the back
// Included by MindBody.h.

namespace aiverse::genesis::creature::hominid {

/// How many rings the body has, and how many rows of points one of them takes.
/// As many as the bend of the back asks for (Skeleton.h): a long body that turns much has more of them.
inline int ringsOf(const Form& w) { const double S=std::min(w.wide,w.deep), L=w.axis ? w.length+.5*(1-w.clear) : .7*(1-w.clear); return std::clamp(skeleton::rings(L,S,w.axis ? 2.2 : 1.),4,14); }
inline constexpr int kRingRows=7;

/// How far the shell stands off the skin of the trunk, at a place along it and an angle: 0 behind (or above).
inline double Strangers::mail_(double t, double a) const {
    if (!mailed) return 0; const double q=(t-ringFrom_)/std::max(ringTo_-ringFrom_,1e-6), S=std::min(W,D); if (q<=0 || q>=1) return 0; const double band=std::fmod(q*ringsOf(w),1.), back_=smooth(-.05,.75,std::cos(a)), under=smooth(-.35,-.9,std::cos(a));
    return S*(.040+.075*std::pow(1-band,1.3))*(1+.9*w.shell*back_)*mix(1,.55,under); }

/// A thorn, a little bent.
inline void Strangers::thorn(V p, V way, V to, double L, double r, int own) {
    Thin t; t.what=0; t.kind=kMail+7; way=unit(way); for (const auto& e:{std::array{-.12,1.25},{.03,1.},{.30,.66},{.62,.34},{.88,.14},{1.,.03}}) { const V c=p+way*(L*e[0])+to*(L*.22*e[0]*std::fabs(e[0])), x=unit(cross(way,std::fabs(way.y)<.9 ? V{0,1,0} : V{1,0,0})), y=cross(x,way); std::vector<V> o; for (int j=0;j<=8;++j) { const double b=-2*kPi*j/8; o.push_back(c+(x*std::cos(b)+y*std::sin(b))*(r*e[1])); } t.rows.push_back(o); t.weights.push_back({{own,1.}}); } thin.push_back(std::move(t)); }

/// One hard tube round a segment of a limb. k: its radius at the near end, in the middle and at the far end; notch: how far the inside of each end is cut away; rings: grooves across it.
inline void Strangers::pipe(V a, V b, V out, int own, int kind, std::array<double,3> k, double from, double to, std::array<double,2> notch, int rings, double deep) {
    const V way=unit(b-a), x=unit(out-way*dot(out,way)), y=cross(way,x); const double L=len(b-a); const auto radius=[&](double v) { return v<.45 ? mix(k[0],k[1],smooth(0,.45,v)) : mix(k[1],k[2],smooth(.45,1,v)); }; Thin t; t.what=0; t.kind=kind; constexpr int m=20;
    std::vector<std::array<double,2>> rows{{0,.66},{0,.95},{.015,1.06},{.045,1.05},{.085,.98}}; const int n=9; for (int i=1;i<n;++i) { const double v=mix(.085,.88,double(i)/n); rows.push_back({v,1+(rings ? .07*std::sin(v*2*kPi*rings) : 0)}); } for (const auto& e:{std::array{.88,1.},{.925,1.06},{.96,1.15},{.985,1.18},{1.,1.13},{1.,.70}}) rows.push_back(e);
    if (kind==kMail+8) { rows.resize(rows.size()-6); for (const auto& e:{std::array{.90,.98},{.96,.86},{1.,.62},{1.02,.30},{1.02,.05}}) rows.push_back(e); }      // the palm of a claw is closed
    for (const auto& e:rows) { std::vector<V> o; for (int j=0;j<=m;++j) { const double an=-2*kPi*j/m, cx=std::cos(an), in=smooth(.1,-.9,cx), z=mix(from+notch[0]*in,to-notch[1]*in,e[0]), keel=1+.16*std::pow(std::max(0.,cx),7.)*smooth(0,.12,e[0]); o.push_back(a+way*(L*z)+(x*cx+y*(std::sin(an)*deep))*(radius(z)*e[1]*keel)); } t.rows.push_back(o); t.weights.push_back({{own,1.}}); } thin.push_back(std::move(t)); }

/// The shell as a whole.
inline void Strangers::mail() {
    Dice d(g.seed^0x5c4e11); const Flesh& on=part(0); const double S=std::min(W,D); const int rings=ringsOf(w); const int spiny=d.pick(3); const double sharp=d.in(.55,1.25);      // spiny: 0 only the limbs, 1 the flanks too, 2 the ridge of the back
    // ---- the rings round the body
    ringFrom_=.035; ringTo_=std::max(along(at(neck_).y),along(mix(at(neck_).y,mid.y-.62*s*w.high,.85)))+(w.axis ? .02 : .0); { Thin t; t.what=0; t.kind=kMail; constexpr int m=48; static constexpr double at_[kRingRows]{.001,.05,.17,.38,.62,.84,.985}; std::vector<V> last; std::vector<char> held(m+1,0); const auto row=[&](double k, double sunk) { std::vector<V> o; const V onward=unit(frame_(std::min(1.,k+.01)).at-frame_(std::max(0.,k-.01)).at); bool any=false; for (int j=0;j<=m;++j) { const double a=2*kPi*(j%m)/m; o.push_back(round_(on,k,a,sunk<0 ? sunk : mail_(k,a))); held[std::size_t(j)]=!last.empty() && dot(o.back()-last[std::size_t(j)],onward)<0; if (held[std::size_t(j)]) { any=true; o.back()=last[std::size_t(j)]; } } for (int z=0;any && z<8;++z) { const auto p=o; for (int j=0;j<=m;++j) if (held[std::size_t(j)] || held[std::size_t((j+1)%m)] || held[std::size_t((j+m-1)%m)]) o[std::size_t(j)]=(p[std::size_t((j+m-1)%m)]+p[std::size_t(j)]*2+p[std::size_t((j+1)%m)])*.25; } last=o;      // where the body bows sharply the rings would run back over one another: they wait in the fold
            t.rows.push_back(o); t.weights.push_back({{boneAt(k),1.}}); };
        row(ringFrom_,-.05*S); for (int i=0;i<rings;++i) for (double q:at_) row(mix(ringFrom_,ringTo_,(i+q)/rings),0); row(ringTo_,-.05*S); blend(t); thin.push_back(std::move(t));
        if (spiny && w.shell<.999) for (int i=0;i<rings;++i) for (int o:{1,-1}) { if (spiny==2 && o<0) continue; const double k=mix(ringFrom_,ringTo_,(i+.10)/rings), a=spiny==2 ? 0 : o*1.28, L=S*.30*sharp*std::sin(kPi*mix(.12,.90,(i+.5)/rings)); const V p=round_(on,k,a,mail_(k,a)*.8), n=on.slope(p,S*.1), rear=w.axis ? unit(frame_(std::max(0.,k-.04)).at-frame_(k).at) : V{0,-.4,-.4}; thorn(p,n+rear*.55,rear,L,L*.24,boneAt(k)); } }
    // ---- the cap: from the nape over the crown to the brow, clear of whatever sees, hears or speaks
    if (!w.ring && w.drums==0) { const V c=unit(V{0,.35,-1}), u=unit(V{0,1,.35}), x{1,0,0}; constexpr int m=48; const auto put=[&](double a, double q, double off) { V p=mid+(c*std::cos(q)+(u*std::cos(a)+x*std::sin(a))*std::sin(q))*(.55*s); for (int i=0;i<10;++i) p=p-on.slope(p,s*.03)*((on.at(p)-off)*.9); return p; };
        std::vector<double> far; for (int j=0;j<m;++j) { const double a=2*kPi*j/m, k=std::cos(a); double q=k>0 ? mix(1.42,1.92,k*k) : mix(1.42,.95,k*k); for (;q>.5;q-=.05) { const V p=put(a,q,0); bool free=true; for (const auto& e:eyes) free=free && len(p-e.at)>e.r*1.75; if (f.own.mouth>0) free=free && len(p-body.mouth)>.34*s; if (free) break; } far.push_back(q); }
        auto near=far; for (int j=0;j<m;++j) for (int k=-2;k<=2;++k) near[std::size_t(j)]=std::min(near[std::size_t(j)],far[std::size_t((j+k+m)%m)]); for (int k=0;k<3;++k) { auto o=near; for (int j=0;j<m;++j) near[std::size_t(j)]=std::min(near[std::size_t(j)],(o[std::size_t((j+1)%m)]+2*o[std::size_t(j)]+o[std::size_t((j+m-1)%m)])/4); }
        Thin t; t.what=0; t.kind=kMail+1; const auto row=[&](double q, double off, double lobe_) { std::vector<V> o; for (int j=0;j<=m;++j) { const double a=2*kPi*(j%m)/m, ridge=.030*s*std::pow(std::fabs(std::cos(a*2.5)),6.)*smooth(.15,.5,q)*(off>0 ? 1 : 0); o.push_back(put(a,near[std::size_t(j%m)]*q*(1+lobe_*std::fabs(std::sin(a*6))),off+ridge)); } t.rows.push_back(o); t.weights.push_back({{head,1.}}); };
        for (int i=0;i<=11;++i) row(mix(.03,.94,i/11.),.050*s,0); row(.98,.066*s,.02); row(1.,.052*s,.04); row(1.,-.03*s,.03); thin.push_back(std::move(t)); capped_=true; }
    // ---- the jaws: a pair of small hooks under the mouth that close from the sides
    if (f.own.mouth>0 && !w.ring) for (int o:{1,-1}) { V p=body.mouth+V{o*(f.own.mouth*.40+.09)*s,-.155*s,-.02*s}; for (int i=0;i<12;++i) p=p-on.slope(p,s*.03)*(on.at(p)*.9); Thin t; t.what=0; t.kind=kMail+9; constexpr int n=12; const V out=on.slope(p,s*.04); V c=p-out*(.03*s), way=unit(out*.6+V{o*.35,-.75,0}); for (int i=0;i<=n;++i) { const double q=double(i)/n, R=.050*s*std::pow(1-q*.92,.75)*(1+.25*std::exp(-std::pow((q-.3)/.18,2.))); const V x=unit(cross(way,V{0,0,1})), y=cross(x,way); std::vector<V> ring; for (int j=0;j<=10;++j) { const double b=-2*kPi*j/10; ring.push_back(c+x*(std::cos(b)*R)+y*(std::sin(b)*R*.7)); } t.rows.push_back(ring); t.weights.push_back({{head,1.}}); c=c+way*(.017*s); way=unit(way+V{-o*.17,-.03,-.01}); } thin.push_back(std::move(t)); }
    // ---- the legs. All of them share their pictures.
    const auto thorns=[&](V a, V b, V out, double r0, double r1, int n, double L, int own) { const V way=unit(b-a), x=unit(out-way*dot(out,way)); for (int i=0;i<n;++i) { const double q=mix(.22,.86,n>1 ? double(i)/(n-1) : 1.); thorn(mix(a,b,q)+x*(mix(r0,r1,q)*1.02),x+way*.75,way,L*mix(1,.65,q),L*.20,own); } };
    const int many=d.pick(3)+2; for (const auto& l:legs) { const V hip=at(l.a), knee=at(l.b), ankle=at(l.c), tip=at(l.foot); const double t=l.thick; const V up=unit(l.ahead+V{0,1.1,0}); pipe(hip,knee,up,l.a,kMail+2,{1.16*t,1.00*t,1.02*t},.12,.985,{.02,.20},0,1.08); pipe(knee,ankle,l.ahead,l.b,kMail+3,{.82*t,.86*t,.50*t},-.05,.985,{.20,.05},0,1.08); pipe(ankle,tip-V{0,.004*H,0},l.ahead,l.c,kMail+4,{.44*t,.34*t,.14*t},-.04,1.0,{.05,0},3,1.);
        const V x=unit(up-unit(knee-hip)*dot(up,unit(knee-hip))); thorn(mix(hip,knee,.94)+x*(1.10*t),x+unit(knee-hip)*.7,l.ahead,t*.95*sharp,t*.24,l.a); thorns(knee,ankle,l.ahead,.84*t,.56*t,many,t*.62*sharp,l.b); }
    // ---- the arms
    if (w.armKind==1 || w.armKind==3) for (int i=0;i<w.arms;++i) { const Side& e=side[i]; const double r=w.armThick*H; const V back_=unit(V{e.sign*1.,.35,-.35}), way=unit(e.el-e.sh); double q=0; while (q<.86 && on.at(mix(e.sh,e.el,q))<.15*r) q+=.02; const V leaves=mix(e.sh,e.el,q); pipe(leaves-way*(1.7*r),leaves+way*(1.0*r),back_,e.arm,kMail+5,{std::min(2.05*r,r+.036*H),std::min(2.*r,r+.034*H),std::min(1.62*r,r+.022*H)},0,1,{0,.10},0,1.06); pipe(e.sh,e.el,back_,e.arm,kMail+5,{1.50*r,1.24*r,1.10*r},.04,.985,{.02,.22},0,1.06); pipe(e.el,e.wr,back_,e.elbow,kMail+6,{.92*r,1.10*r,.80*r},-.04,.96,{.20,.06},0,1.10); thorns(e.sh,e.el,back_,1.1*r,1.05*r,1,r*.95*sharp,e.arm); thorns(e.el,e.wr,back_,1.05*r,.95*r,many-1,r*.60*sharp,e.elbow);
        if (w.armKind==3) { const V end=e.wr+e.way*(reach_*.125); pipe(e.wr,end,unit(back_-e.way*dot(back_,e.way)),e.hand,kMail+8,{.90*r,1.45*r,1.15*r},.0,1.,{.04,.0},0,1.10); } } }

/// The skin of it: horn in fine lines of growth, with warts, a pale rim, and the marks of the people.
inline Dot mailStain(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    const Genome& g=b.genome; const Face& f=g.face; const Form& m=f.form; const Stand& w=f.own; const double H=g.trunk; const std::uint32_t seed=std::uint32_t(g.seed); Dot o; const int part_=s.limb-kMail; const auto soft=[&](double k, std::uint32_t i) { return double(detail::noise(float(P.x/H*k),float(P.y/H*k),float(P.z/H*k),seed+i)); };
    const double under=part_ && part_!=9 ? 0 : smooth(.0,-.7,N.y); const V deep=mix(g.base,g.mark,.55), pale=mix(g.belly,f.horn,.30); double rim=0, seam=0, grow_=0;
    if (part_==0) { const double R=kRingRows*ringsOf(m)+1, at_=(u*R-1)/kRingRows, band=at_-std::floor(at_); rim=smooth(.20,.06,band); seam=smooth(.80,.98,band); grow_=std::sin(band*30+2*mid)*smooth(.75,.2,band); }
    else if (part_==1) { rim=smooth(.80,.88,u)*smooth(.99,.93,u); grow_=std::sin(u*46+2*mid); }
    else if (part_!=7 && part_!=9) { rim=smooth(.80,.88,u)*smooth(1.,.95,u); seam=std::max(smooth(.10,.03,u),smooth(.965,.99,u)); grow_=.5*std::sin(u*60+3*mid); }
    V C=mix(deep,g.base,std::clamp(.45+.9*soft(3.2,81)+.35*soft(9,82),0.,1.)); C=mix(C,pale,.62*under); C=C*(1+.12*big+.07*mid+.05*fine);
    // Marks: rows of blots, each with a dark ring; how large and how many by the people.
    float c1=0, c2=0, who=0; const float cell=float(H*mix(.045,.085,std::clamp(w.spot*8,0.,1.))); detail::cells(float(std::fabs(P.x))/cell,float(P.y)/cell,float(P.z)/cell,seed+83,c1,c2,who); if (part_!=7 && w.spots>0 && who>(part_ ? .74f : .66f)) { C=mix(C,g.mark*.6,.75*smooth(.42,.36,c1)); C=mix(C,g.accent*1.1,.85*smooth(.30,.24,c1+.05*mid)); }
    if (w.bands>0 && part_>1 && part_!=7) C=mix(C,g.mark,.7*w.bands*smooth(.25,.6,std::sin(u*17+mid)));
    if (w.saddle>0 && !part_) C=mix(C,g.mark,.75*w.saddle*smooth(.25,.75,N.y+.3*mid)); if (w.veins>0 || w.core>0) { const double vein=smooth(.05,.012,std::fabs(soft(7,87))); C=mix(C,g.accent,.5*vein*(1-under)); }
    // Warts, larger on the back.
    float a1=0, a2=0, a3=0; const float grain=float(H*.012); detail::cells(float(P.x)/grain,float(P.y)/grain,float(P.z)/grain,seed+85,a1,a2,a3); const double wart=part_==7 ? 0 : smooth(.42,.12,a1)*(a3>.45f ? 1 : .25)*(1-under)*(1-seam); C=mix(C,pale,.34*wart);
    C=mix(C,mix(pale,g.accent,.25),.72*rim); C=C*(1-.55*seam)*(1+.05*grow_);
    if (part_==7) C=mix(mix(C,pale,.35),f.horn*.35,smooth(.35,.95,u)); if (part_==4) C=mix(C,f.horn*.35,smooth(.45,.95,u)); if (part_==8) C=mix(C,g.accent,.35*smooth(.15,.7,u)); if (part_==9) C=mix(mix(C,pale,.3),f.horn*.35,smooth(.45,.95,u));
    o.high=float(1.5*wart+.45*grow_+1.1*rim)+.25f*fine; o.rough=float(.34+.10*seam+.08*wart+.04*mid); if (g.guise==Elder) C=mix(C,V{.42,.41,.38},.30); else if (g.guise==Child) C=mix(C,g.belly,.28);
    const double k=std::max({C.x,C.y,C.z}); if (k>.82) C=C*(.82/k); o.colour=C; return o; }

} // namespace aiverse::genesis::creature::hominid

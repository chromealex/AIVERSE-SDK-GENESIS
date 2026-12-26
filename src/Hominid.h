#pragma once
// GENESIS, a people that thinks: a beast of its planet that rose on two legs, with free hands and a large head. What gives it to a planet is Kindred.h.
//
// Three kinds of descent, told apart from afar. Furred, of dry or cold land: a short muzzle, ears as large as the head, a coat and a brush of a tail. Crested, of
// warm and wet land: bare patterned skin, a wreath of fronds swept back from the brow, a long heavy tail. Plumed, where gravity is weak: tall and light, a round face
// with a small beak, tufts over the eyes, a collar of feathers. All of them walk on their toes, as the beasts they come from.
// It is made by the same means as every other creature (Creature.h): cones melted into one flesh, sheets of skin laid on it, bones, clips. Its own are the head,
// which is carved as one shape in shares of its height, hands, feet, ears, fronds and feathers, the clothes and tools (Garb.h), and the clips of work.
// The origin of the head's axes lies between chin and crown: x to the left, y up, z ahead.
// Included by Creature.h.

namespace aiverse::genesis::creature::hominid {

/// The number of a sheet light goes through: a wing of thin skin (HoverBody.h).
inline constexpr int kMembrane=267;
using detail::Thin; using detail::Leg; using detail::Chain; using detail::Node; using detail::Flesh;

enum Guise { Man=10, Woman, Elder, Child };
enum Kin { Furred, Crested, Plumed, Hived, Upright, Strange };      // Hived: many bodies of one mind (docs/hive.md): soft and pale, in a shell of the stuff its city is grown from. Upright: not a beast that rose but one shaped by standing; UprightBody.h

inline double melt(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return std::min(a,b)-h*h*k*.25; }
inline double carve(double a, double b, double k) { return -melt(-a,b,k); }
inline double egg(V p, V c, V r) { const V q=p-c; const double k0=std::sqrt(q.x*q.x/(r.x*r.x)+q.y*q.y/(r.y*r.y)+q.z*q.z/(r.z*r.z)), k1=std::sqrt(q.x*q.x/(r.x*r.x*r.x*r.x)+q.y*q.y/(r.y*r.y*r.y*r.y)+q.z*q.z/(r.z*r.z*r.z*r.z)); return k1<1e-9 ? -std::min({r.x,r.y,r.z}) : k0*(k0-1)/k1; }
inline double rod(V p, V a, V b, double ra, double rb) { const V ab=b-a; const double t=std::clamp(dot(p-a,ab)/std::max(dot(ab,ab),1e-12),0.,1.); return len(p-a-ab*t)-mix(ra,rb,t); }

/// Where an eye sits, on the left side, and where it looks.
struct Gaze { V at, look; };
inline Gaze gaze(const Face& f) { if (f.kin==Upright) return {f.own.eye,unit(f.own.look)}; switch (f.kin) { case Furred: return {{.180*f.broad,.030,.10},unit(V{.30,.02,1})}; case Crested: return {{.150*f.broad,.050,.02},unit(V{.72,.05,1})}; case Hived: return {{.150*f.broad,.030,.10},unit(V{.62,.02,1})}; default: return {{.158*f.broad,.020,.10},unit(V{.16,-.02,1})}; } }
/// The mouth's line: its height at a distance ahead, and where it ends. It climbs towards the cheeks, so the face at rest is a friendly one.
inline double mouthAt(const Face& f, double z) { return f.kin==Furred ? -.232+.085*std::pow(std::clamp((.50+.18*f.muzzle-z)/.30,0.,1.),1.6) : -.185+.150*std::pow(std::clamp((.44+.09*f.muzzle-z)/.42,0.,1.),1.15); }
inline double mouthEnd(const Face& f) { return f.kin==Furred ? .235+.12*f.muzzle : .080; }

inline double standing(const Face& f, V p); inline double wildHead(const Stand& u, V p);
/// The middle of a lobe of the skull, x heads out to the side o; from the middle of the head, in heads.
inline V lobeWay(const Stand& u, int o, double x) { return {o*x,.150+u.skew*.26*o*x+(.10+.22*u.lobes)*std::max(0.,x-.18),-.085-.05*u.back-.10*x}; }
/// The head as a distance in shares of its height.
inline double head(const Face& f, V p) {
    if (f.kin==Upright) return f.own.wild.on() ? wildHead(f.own,p) : standing(f,p);
    const V q{std::fabs(p.x),p.y,p.z}; const double b=f.broad, M=.18*f.muzzle; double d;
    if (f.kin==Furred) {
        d=egg(p,{0,.095,-.060},{.350*b,.330,.385});                                          // the skull, and round cheeks
        d=melt(d,egg(q,{.185*b,-.095,.100},{.170,.165,.190}),.12);
        d=melt(d,rod(p,{0,-.100,.180},{0,-.160,.455+M},.172,.096),.12);                     // the muzzle, its bridge, the pads of the lips
        d=melt(d,rod(p,{0,.075,.270},{0,-.080,.505+M},.088,.050),.08);
        d=melt(d,rod(q,{.046,-.172,.425+M},{.080,-.180,.330+M},.060,.062),.045);
        d=melt(d,rod(p,{0,-.260,.100},{0,-.283,.385+M*.9},.115,.052),.060);                 // the lower jaw
        d=melt(d,rod(q,{.100,.135,.270},{.250*b,.140,.120},.034,.030),.070);                // brows
        d=carve(d,egg(q,{.195*b,.030,.400},{.100,.080,.085}),.080);
        d=melt(d,egg(p,{0,-.088,.555+M},{.060,.043,.036}),.020); d=carve(d,egg(q,{.030,-.092,.592+M},{.012,.010,.012}),.010);      // the nose
    } else if (f.kin==Crested) {
        d=egg(p,{0,.050,-.090},{.275*b,.295,.430});
        d=melt(d,rod(p,{0,.165,-.200},{0,.320,-.520},.210,.090),.16);                       // the crown runs back
        d=melt(d,egg(p,{0,-.105,.200},{.215*b,.150,.255+M*.5}),.12);
        d=melt(d,egg(p,{0,-.215,.130},{.180*b,.095,.265+M*.4}),.070);
        d=melt(d,rod(q,{.130,.180,.225},{.265*b,.170,-.040},.044,.040),.070);
        d=carve(d,egg(q,{.300*b,.050,.200},{.085,.080,.110}),.080);
        d=carve(d,egg(q,{.060,-.045,.445+M*.5},{.017,.009,.022}),.014);
    // GIVEN(hived): the head, crest and shell of a people made a hive by hand, drawn after pictures; to be replaced by what the model of bodies gives.
    } else if (f.kin==Hived) {
        d=egg(p,{0,.070,-.160},{.285*b,.235,.480});                                          // long and low, a wedge that ends in feelers
        d=melt(d,rod(p,{0,.000,.150},{0,-.220,.330},.190,.105),.16);
        d=melt(d,rod(q,{.075,.130,.255},{.290*b,.165,-.160},.045,.060),.070);               // the brow, over a row of eyes on each side
        d=carve(d,egg(q,{.225*b,.030,.215},{.085,.062,.130}),.070);
        
    } else {
        d=egg(p,{0,.050,-.030},{.355*b,.360,.360});
        d=melt(d,egg(q,{.150*b,-.010,.185},{.205,.235,.130}),.060);                          // two saucers of the face, a ridge between them
        d=melt(d,rod(p,{0,.220,.270},{0,.000,.330},.045,.050),.060);
        d=carve(d,egg(q,{.165*b,.010,.400},{.120,.130,.105}),.090);
    }
    if (f.kin!=Plumed && f.kin!=Hived) { const double groove=std::max({std::fabs(p.y-mouthAt(f,p.z))-.003,mouthEnd(f)-p.z,-(d+.011)}); d=carve(d,groove,.010); if (f.kin==Furred) d=carve(d,std::max({q.x-.003,-(d+.009),.40+M-p.z,p.y+.10,mouthAt(f,p.z)-p.y}),.010); }
    return d;
}

struct Maker : detail::Maker {
    const Face& f; const double H, s; V mid; struct Side { int arm=-1, elbow=-1, hand=-1, near=-1, far=-1; V sh, el, wr, way, palm; double sign=1; }; Side side[4]; std::vector<int> tails_, wings_; std::vector<V> ways_; std::vector<std::array<int,2>> feet_; int pole_=-1, neck_=-1, tool[4]{-1,-1,-1,-1}; double girth;
    explicit Maker(const Genome& q):detail::Maker(q),f(q.face),H(q.trunk),s(q.skull),girth(q.wide) {}
    int neck() const { return neck_; }
    V local(V p) const { return (p-mid)*(1/s); }

    // ---- one that stands as we do: UprightBody.h
    static constexpr double kHold=.52; void wildFlesh(); void apeEar(int o); void wildPoses(); void moods(); void paws(); double crouch() const; std::pair<V,Q> posed(const Clip& c, int k, int b) const; void reach(Clip& c, int k, int i, V to, V pole, V way, V palm) const; void knuckled(V at, V way, V bend, V down, double L, double r, std::vector<int> own, int kind, double slim, double knob, double disc);      // WildBody.h
    void raise(); void parts(); void hover(); void flap(int o); void hang(Clip& c); void fronds(); void tresses(); void lobe(int o); void also(); bool foot_(int c) const { for (const auto& k:feet_) if (k[1]==c) return true; return false; }
    void eyeballs() { const auto z=gaze(f); for (int i:{1,-1}) { double t=0; for (int k=0;k<60;++k) { const double e=creature::hominid::head(f,z.at+z.look*t); if (e>-1e-4) break; t+=std::max(-e*.8,1e-3); } const V p=z.at+z.look*t, look{i*z.look.x,z.look.y,z.look.z}; eyes.push_back({mid+V{i*p.x,p.y,p.z}*s-look*(g.eye*(.46+(f.kin==Upright ? .30*f.own.deep : 0))),g.eye,head}); ways_.push_back(look); }
        if (f.kin==Upright && f.own.eyes>2) for (int i:{1,-1}) { if (f.own.eyes==3 && i<0) break; const V from=f.own.more, way=unit(f.own.wide); double t=0; for (int k=0;k<60;++k) { const double e=creature::hominid::head(f,from+way*t); if (e>-1e-4) break; t+=std::max(-e*.8,1e-3); } const V p=from+way*t, look{i*way.x,way.y,way.z}; const double r=g.eye*f.own.few; eyes.push_back({mid+V{i*p.x,p.y,p.z}*s-look*(r*.46),r,head}); ways_.push_back(look); } }

    // ---- flesh
    void frame() {
        if (f.kin==Upright) { raise(); eyeballs(); hood(tool); return; }
        const bool child=g.guise==Child, woman=g.guise==Woman, old=g.guise==Elder, fur=f.kin==Furred, hive=f.kin==Hived, bare=f.kin==Crested || hive, bird=f.kin==Plumed; const double leg_=g.hip, chin=H-s-f.neck*H, C=(chin-leg_)/.345, h=H*(child ? .94 : 1), B=girth*(fur ? 1.10 : bare ? .92 : 1.06), W=B*(woman ? .92 : 1), stoop_=old ? .018*H : 0;
        const auto y=[&](double t) { return leg_+(t-.520)*C; };
        bone("root",{0,0,0},-1); const int pelvis=bone("pelvis",{0,y(.545),0},0), middle=bone("spine1",{0,y(.615),-.004*H},pelvis), chest=bone("chest",{0,y(.700),-.006*H},middle); spine={pelvis,middle,chest}; trunkBone=middle;
        mid={0,H-s*.5,(hive ? .070 : fur ? .030 : bare ? .046 : .030)*H+stoop_*1.5}; const int nk=neck_=bone("neck0",{0,y(.838),-.014*H+stoop_*.6},chest); necks.push_back(nk); int up=nk; const V base=body.bones[std::size_t(nk)].at, joint=mid+V{0,-.30,-.13}*s; if (f.neck>.03) { up=bone("neck1",mix(base,joint,.5)-V{0,0,.006*H},nk); necks.push_back(up); } head=bone("head",joint,up);
        body.headAt=mid; body.mouth=mid+V{0,-.2,.45}*s;
        const auto n=[&](double t, double z, double w, double d, int b) { return Node{{0,y(t),z*H},w*h,d*h,b}; }; Chain c; c.spine=true;
        if (hive) c.nodes={n(.468,-.006,.026,.030,pelvis),n(.490,-.008,.052*B,.046*B,pelvis),n(.530,-.010,.066*B,.056*B,pelvis),n(.580,-.006,.050*B,.046*B,pelvis),n(.625,.000,.040*W,.040*B,middle),n(.680,.004,.058*W,.062*B,middle),n(.735,.006,.080*W,.082*B,chest),n(.785,.000,.080*W,.076*B,chest),n(.815,-.006,.060*W,.056*B,chest),n(.835,-.010,.040*W,.042*B,chest)}; else c.nodes={n(.468,-.006,.030,.034,pelvis),n(.486,-.008,.056*B,.050*B,pelvis),n(.530,-.008,.076*B,.062*B,pelvis),n(.580,-.003,.075*B,.062*B,pelvis),n(.630,.002,.072*W,.060*B,middle),n(.685,.003,.076*W,.066*B,middle),n(.735,.002,.082*W,.070*B,chest),n(.780,-.004,.076*W,.062*B,chest),n(.812,-.010,.058*W,.048*B,chest),n(.832,-.013,.042*W,.040*B,chest)};
        const double nw=(fur ? .037 : bare ? .0270 : .0330)*(.7+.3*girth)*h; const V low=base+V{0,.012*H,.002*H}; for (double t:{0.,.30,.65}) c.nodes.push_back({mix(low,joint,t)-V{0,0,.006*H*std::sin(kPi*t)},nw*mix(1.12,.96,t),nw*mix(1.16,1.02,t),t<.4 ? nk : up}); c.nodes.push_back({joint+V{0,s*.05,0},nw*.96,nw*1.02,head}); c.nodes.push_back({mid+V{0,.02,-.08}*s,s*.17,s*.20,head}); c.nodes.push_back({mid+V{0,.22,-.06}*s,s*.12,s*.14,head}); chains.push_back(c);
        const auto lump=[&](V a, V b, double ra, double rb, double join, int bone_) { Chain q; q.bare=true; q.join=join*H; q.nodes={{a,ra*h,ra*h,bone_},{b,rb*h,rb*h,bone_}}; chains.push_back(q); };
        for (int i:{1,-1}) { const double o=i; lump({o*.010*H,y(.850),-.020*H},{o*.066*H*W,y(.803),-.012*H},.020*W,.016*W,.034,chest); lump({o*.006*H,y(.845),-.002*H},{o*.040*H*W,y(.795),.022*H},.015*W,.012*W,.034,chest); }
        // Legs of one who walks on its toes: the knee ahead, the heel high behind.
        const double heel=f.heel, slim=bird ? .72 : hive ? 1.02 : bare ? .92 : 1; for (int i:{1,-1}) { const double o=i, L=leg_/.520, t=g.thick/.052, X=.047*H*B; const auto p=[&](double x, double yy, double z) { return V{o*(X+x*H),yy*L,z*H}; }; const std::string k=std::to_string(legs.size());
            const V hip=p(.002,.520,-.002), knee=p(.004,.305,.040), ankle=p(.000,heel,-.050), ball{o*(X+(bird ? .010 : .004)*H),.017*H*f.foot,.018*H}; const int a=bone("femur"+k,hip,pelvis), b=bone("tibia"+k,knee,a), q=bone("cannon"+k,ankle,b), e=bone("toe"+k,ball,q); const auto at=[&](V x, double w, double d, int bone_) { return Node{x,w*h*t,d*h*t,bone_}; };
            Chain c2; c2.join=.030*H; c2.nodes={at(p(.000,.548,-.004),.044,.056,a),at(p(.005,.465,.010),.048,.060,a),at(p(.006,.385,.028),.0385*mix(1,slim,.6),.047*mix(1,slim,.6),a),at(p(.004,.310,.038),.0270*slim,.0315*slim,a),at(mix(knee,ankle,.20),.0255*slim,.0310*slim,b),at(mix(knee,ankle,.45)-V{0,0,.004*H},.0225*slim,.0290*slim,b),at(mix(knee,ankle,.78),.0148*slim,.0185*slim,b),at(ankle,.0138*slim,.0172*slim,q),at(mix(ankle,ball,.40),.0128*slim,.0140*slim,q),at(mix(ankle,ball,.78),.0148*slim,.0135*slim,q),{ball,.0205*h*f.foot,.0135*h*f.foot,q},{ball+V{0,-.004*H,.014*H},.0190*h*f.foot,.0100*h*f.foot,e}};
            chains.push_back(c2); Leg l; l.a=a; l.b=b; l.c=q; l.foot=e; l.phase=i>0 ? 0 : .5; l.thick=g.thick; legs.push_back(l); }
        // Arms: a little away from the body, the palm to the thigh.
        for (int i:{0,1}) { Side& m=side[i]; const double o=m.sign=i ? -1 : 1, A=g.arm, t=(fur ? 1.06 : .92)*mix(1,W,.6); m.sh={o*(.086*H*W+.004*H),y(.795),-.010*H}; m.el=m.sh+unit(V{o*.20,-1,-.08})*(A*.43); m.wr=m.el+unit(V{o*.10,-1,.22})*(A*.37); m.way=unit(V{o*.03,-1,.10}); m.palm=unit(V{-o,0,.10}); const V end=m.wr+m.way*(A*.100); const std::string k=std::string("0")+(i ? "r" : "l");
            const int a=m.arm=bone("arm"+k+"0",m.sh,chest), b=m.elbow=bone("arm"+k+"1",m.el,a), w=m.hand=bone("arm"+k+"2",m.wr,b); arms.push_back({a,b,w}); const double n1=A*(bird ? .180 : .150);
            m.near=bone("grip"+k+"0",end,w); m.far=bone("grip"+k+"1",end+m.way*(n1*.42),m.near); hands.push_back({end,m.way,m.palm,n1,w});
            Chain c2; c2.join=.030*H; const double hx=f.hand; c2.nodes={{m.sh+V{-o*.020*H,.002*H,0},.026*h*t,.030*h*t,chest},{m.sh+V{o*.002*H,-.012*H,0},.0290*h*t,.0325*h*t,a},{mix(m.sh,m.el,.42),.0225*h*t,.0260*h*t,a},{mix(m.sh,m.el,.86),.0170*h*t,.0195*h*t,a},{mix(m.el,m.wr,.08),.0180*h*t,.0200*h*t,b},{mix(m.el,m.wr,.32),.0190*h*t,.0220*h*t,b},{mix(m.el,m.wr,.74),.0145*h*t,.0165*h*t,b},{m.wr,.0118*h*hx,.0160*h*hx,w},{mix(m.wr,end,.55),.0128*h*hx,.0220*h*hx,w},{end,.0100*h*hx,.0225*h*hx,w}}; chains.push_back(c2); }
        // A tail, but for the plumed, who have a fan of feathers.
        if (!bird) { const double T=f.tail*H, r=(fur ? 1. : 1.05)*B; std::vector<V> way; const V from{0,y(.520),-.046*H}; if (hive) way={{0,0,0},{0,-.10,-.16},{0,-.24,-.32},{0,-.42,-.46},{0,-.62,-.56},{0,-.80,-.60},{0,-.96,-.58}}; else if (fur) way={{0,0,0},{0,-.13,-.12},{0,-.34,-.24},{0,-.52,-.38},{0,-.58,-.58},{0,-.50,-.78},{0,-.38,-.92}}; else way={{0,0,0},{0,-.17,-.13},{0,-.38,-.24},{0,-.56,-.38},{0,-.67,-.56},{0,-.71,-.75},{0,-.70,-.93}}; static constexpr double sac[]{.030,.046,.060,.064,.054,.036,.010}, brush[]{.020,.021,.030,.040,.043,.032,.008}, whip[]{.046,.038,.030,.0225,.016,.010,.004}; Chain q; q.join=.030*H; int last=pelvis;
            for (std::size_t i=0;i<way.size();++i) { const V at=from+way[i]*T; if (i && i+1<way.size()) { last=bone("tail"+std::to_string(tails_.size()),from+way[i-1]*T,last); tails_.push_back(last); } const double w=(hive ? sac[i] : fur ? brush[i] : whip[i])*r*h; q.nodes.push_back({at,w,w,last}); } chains.push_back(q); }
        eyeballs();
        if (hive) { const auto one=eyes; for (std::size_t e=0;e<one.size();++e) { const double o=e ? -1 : 1; for (int k:{1,2}) { const V look=unit(k==1 ? V{.86,.12,.52} : V{1,.30,-.05}); V p=V{.150*f.broad,.030,.10}+V{.045*k,.030*k,-.115*k}; for (int i=0;i<60;++i) { const double d=creature::hominid::head(f,p); if (d>-1e-4) break; p=p+look*std::max(-d*.8,1e-3); } const double r=g.eye*(k==1 ? .74 : .55); eyes.push_back({mid+V{o*p.x,p.y,p.z}*s-V{o*look.x,look.y,look.z}*(r*.40),r,head}); ways_.push_back({o*look.x,look.y,look.z}); } } }
        hood(tool);
    }
    void hood(int* t) { const V r=side[1].wr+side[1].way*(g.arm*.09), l=side[0].wr+side[0].way*(g.arm*.09); t[0]=bone("tool_dig",r,side[1].hand); t[1]=bone("tool_hit",r,side[1].hand); t[2]=bone("tool_load",{0,body.bones[std::size_t(spine[2])].at.y,.18*H},spine[2]); t[3]=bone("tool_work",l,side[0].hand); }

    // ---- skin of the trunk with the head on it: level rings up to the throat, then a fan of looks out of the middle of the head, closer together on the face; the seam is behind
    /// How far out of the middle of the head a look starts where the skull is drawn out: into the lobe or the crest, so that its tip gets as many points as the face.
    static V inner(const Stand& u, V d) { V o; if (u.lobes>0) o=o+(lobeWay(u,d.x>0 ? 1 : -1,.25+.30*u.lobes)-V{0,-.02,.05})*smooth(.20,.95,std::fabs(d.x)); if (u.ridge>0) o=o+V{0,.12+.12*u.ridge,-.10-.05*u.ridge}*smooth(.25,.95,d.y); return o; }
    Sheet trunk(int low, int high, int cols) {
        const int rows=low+high, cap=std::max(1,low/8); Sheet t; t.rows=rows; t.cols=cols+1; t.limb=-1; t.points.resize(std::size_t(rows*(cols+1))); own_.assign(t.points.size(),{}); raw_.resize(chains.size()); const double fine=scale()*2e-3; const Flesh& own=part(0);
        const V nape=body.bones[std::size_t(neck_)].at, joint=body.bones[std::size_t(head)].at, heart=mid+V{0,-.02,.05}*s; const double y0=body.bones[1].at.y-.075*H, y1=mid.y-.43*s; const auto axis=[&](double y) { return V{0,y,y<nape.y ? mix(-.004*H,nape.z,smooth(nape.y-.10*H,nape.y,y)) : mix(nape.z,joint.z,std::clamp((y-nape.y)/(joint.y-nape.y),0.,1.))}; };
        const auto ray=[&](V c, V d) { double r=0; for (int i=0;i<80;++i) { const double e=own.at(c+d*r); if (e>-fine*.05) break; r+=std::max(-e*.85,fine*.05); } return c+d*r; };
        for (int i=0;i<rows;++i) { const double k=double(i-low+1)/(rows-low), w=k+.24*std::sin(2*kPi*k)/(2*kPi), rise=mix(-1.10,kPi/2,w); const V c=i<cap ? axis(y0+.030*H) : axis(mix(y0+.030*H,y1,double(i-cap)/(low-cap))); const double up=i<cap ? -kPi/2*(1-double(i)/cap) : 0, face=i<low ? smooth(y1-.05*H,y1,c.y)*.8 : 1, dense=mix(.10,f.kin==Upright ? .60-.24*std::max(.5,f.own.fangs) : .60,face);
            for (int j=0;j<=cols;++j) { const std::size_t at=std::size_t(i*(cols+1)+j); Point& o=t.points[at]; if (j==cols) { o=t.points[std::size_t(i*(cols+1))]; o.v=1; own_[at]=own_[std::size_t(i*(cols+1))]; continue; }
                const double q=2*kPi*j/cols, a=kPi+q+dense*std::sin(q); const V flat{-std::sin(a),0,std::cos(a)}; V d=flat*std::cos(up)+V{0,std::sin(up),0}, from=c;
                if (i>=low) { const double m=smooth(0,.30,k); from=mix(axis(y1),heart,m); d=unit(mix(axis(y1)+flat*(.18*s),heart+flat*(.42*s*std::cos(rise))+V{0,.42*s*std::sin(rise),0},smooth(0,.22,k))-from); if (f.kin==Upright) from=from+inner(f.own,d)*(s*m); }
                else { const double tilt=.75*smooth(.55,-.05,d.z)*std::exp(-std::pow((c.y-nape.y)/(.040*H),2.)); if (tilt>.01) { d=unit(d+V{0,tilt,0}); from.y-=tilt*.050*H; } }
                V x=ray(from,d); own_[at]=x; if (i<low) lay(flesh,x,fine,6); skin(o,x,fine,0,1); o.u=float(i)/float(rows-1); o.v=float(j)/float(cols); } }
        t.long_=.36*H*(f.kin==Upright ? 1+1.3*f.own.sip : 1)+s*3.0; t.round=s*(f.kin==Upright ? 4.3+std::max(.2*f.own.fangs,1.1*f.own.sip) : 3.6); return t;
    }

    // ---- hands, feet, ears, fronds, feathers
    /// A finger or a toe: a tube whose rows hang on the bones given, one after the other; slim: how thin its end is, claw: the last part is one.
    void digit(V at, V way, V bend, double L, double r, std::vector<int> own, int kind, double slim=.80) {
        Thin t; t.what=0; t.kind=kind; way=unit(way); const bool sunk=f.kin==Upright; const double root=r*(sunk ? 2.5 : 1.4); V p=at-way*root; const double all=L+root; const int n=sunk ? 14 : 12;      // the root of an upright one is a round knuckle sunk in the palm
        for (int i=0;i<=n;++i) { const double q=double(i)/n, pad=.10*std::exp(-std::pow((q-.46)/.07,2.))+.14*std::exp(-std::pow((q-.74)/.09,2.)), k=r*(mix(1.04,slim,q)+pad)*(q<.84 ? 1 : sunk ? std::max(.12,std::sqrt(std::max(0.,1-std::pow((q-.84)/.16,2.2)))) : mix(1,.12,std::pow((q-.84)/.16,1.3)))*(sunk && q<.15 ? mix(.45,1.06,std::sqrt(q/.15)) : 1); const V x=unit(cross(way,std::fabs(way.z)<.9 ? V{0,0,1} : V{0,1,0})), y=cross(x,way); std::vector<V> o; for (int j=0;j<=10;++j) { const double a=-2*kPi*j/10; o.push_back(p+x*(std::cos(a)*k)+y*(std::sin(a)*k)); } t.rows.push_back(o);
            if (own.size()<2) t.weights.push_back({{own[0],1.}}); else { const double w=q*3.05; const int a=q<.10 ? 0 : w<1.4 ? 1 : 2, b=std::min(a+1,2); const double m=a==0 ? smooth(.0,.10,q) : a==1 ? smooth(1.1,1.4,w) : 0; if (a==b || m<=0) t.weights.push_back({{own[std::size_t(a)],1.}}); else t.weights.push_back({{own[std::size_t(a)],1-m},{own[std::size_t(b)],m}}); }
            p=p+way*(all/n); way=unit(way+bend*(1./n)); }
        thin.push_back(std::move(t)); }
    /// A flat blade along a way that bends: a feather, a frond. up: the way its face looks; hollow: how much its sides rise.
    void blade(V p, V way, V up, V bend, double L, double wide, double thick, int kind, std::vector<std::pair<int,double>> own, double blunt=.6, double hollow=.12) {
        Thin t; t.what=0; t.kind=kind; way=unit(way); const int n=12, m=6; for (int i=0;i<=n;++i) { const double q=double(i)/n, w=wide*std::pow(std::sin(kPi*std::pow(mix(.06,.985,q),blunt)),.8), h=std::max(thick*(1-.75*q),wide*.012); const V x=unit(cross(way,up)), z=cross(x,way); std::vector<V> o; for (int j=0;j<=2*m;++j) { const double a=-2*kPi*j/(2*m), c=std::cos(a); o.push_back(p+x*(c*w)+z*(std::sin(a)*h+w*hollow*c*c)); } t.rows.push_back(o); t.weights.push_back(own); p=p+way*(L/n); way=unit(way+bend*(1./n)); }
        thin.push_back(std::move(t)); }
    void limbs() {
        if (f.kin==Upright) { parts(); return; }
        const bool fur=f.kin==Furred, bird=f.kin==Plumed; Dice d(g.seed^0x5ea7);
        for (int i:{0,1}) { const Side& m=side[i]; const auto& h=hands[std::size_t(i)]; const V across=unit(cross(m.way,m.palm)); const int n=std::max(2,f.fingers-1); const double wide=.0205*H*f.hand*(g.guise==Child ? .94 : 1), r=std::min(wide/n*1.05,.0080*H);      // the first finger is the one ahead
            const V ahead=across.z>0 ? across : across*-1; for (int k=0;k<n;++k) { const double q=n>1 ? 1-2.*k/(n-1) : 0; digit(h.at+ahead*(q*(wide-r*.4))-m.way*(h.size*.05*q*q),m.way+ahead*(q*.05),m.palm*.42,h.size*(1-.22*q*q),r,{m.hand,m.near,m.far},230,bird ? .62 : .86); }
            digit(m.wr+m.way*(g.arm*.038)+ahead*(wide*.62)+m.palm*(.004*H),m.way*.78+ahead*.62+m.palm*.30,m.way*.42,h.size*.78,r*1.08,{m.hand},230,bird ? .62 : .86); }
        for (const auto& l:legs) { const V b=body.bones[std::size_t(l.foot)].at; const double o=b.x>0 ? 1 : -1, F=f.foot, r=(fur ? .0098 : bird ? .0068 : .0082)*H*F, L=(fur ? .036 : bird ? .066 : .050)*H*F; const int n=fur ? 4 : 3; for (int k=0;k<n;++k) { const double q=2.*k/(n-1)-1; digit({b.x+q*.0145*H*F,r*1.06,b.z+(.016-.005*q*q)*H*F},{q*(fur ? .16 : .42),-.01,1},{0,-.08,0},L*(1-.16*q*q),r,{l.foot},232,.80); } if (!fur) digit({b.x-o*.004*H,r*1.06,b.z-.006*H},{-o*.30,-.02,-1},{0,-.10,0},L*.55,r*.92,{l.foot},232,.74); }
        const int chest=spine[2]; if (f.kin==Hived) { shell(); return; }
        if (fur) for (int o:{1,-1}) ear(o);
        else if (f.kin==Crested) {      // fronds: from the brow over the crown to the nape, the longest in the middle
            const int n=5; for (int o:{1,-1}) { const int e=bone(o>0 ? "ear_l" : "ear_r",mid+V{o*.16,.24,-.18}*s,head); ears.push_back(e); for (int k=0;k<n;++k) { const double q=double(k)/(n-1), a=mix(.10,1.25,q); V p=mid+V{o*std::sin(a)*.24*f.broad,.10+std::cos(a)*.24,-.16-.10*(1-q)}*s; for (int i=0;i<10;++i) p=p-flesh.slope(p,s*.02)*((flesh.at(p)+s*.035)*.9); const V way=unit(V{o*mix(.10,.62,q),mix(.62,-.02,q),-1}); blade(p,way,unit(V{o*std::sin(a),std::cos(a),.35}),{o*.10,mix(-.75,-.30,q),-.1},s*(1.20-.42*std::fabs(q-.35))*g.ears/s*d.in(.94,1.06),s*.075,s*.030,241,{{head,.35},{e,.65}},.72,.02); } }
            blade(mid+V{0,.355,-.22}*s,{0,.42,-1},{0,1,.4},{0,-.55,-.1},g.ears*1.18,s*.080,s*.032,241,{{head,1.}},.72,.02);
        } else {
            beak(); for (int o:{1,-1}) { const int e=bone(o>0 ? "ear_l" : "ear_r",mid+V{o*.20,.30,.02}*s,head); ears.push_back(e); for (int k=0;k<4;++k) { V p=mid+V{o*(.15+.045*k),.31-.035*k,.09-.045*k}*s; for (int i=0;i<10;++i) p=p-flesh.slope(p,s*.02)*((flesh.at(p)+s*.02)*.9); blade(p,V{o*(.42+.16*k),1-.10*k,-.42-.16*k},unit(V{o*.3,.4,1}),{o*.30,-.25,-.55},g.ears*(1-.17*k)*d.in(.95,1.05),s*.062,s*.008,242,{{e,1.}},.8,.10); } }
            // The collar: rings of feathers, each lying over the one below.
            const V nape=body.bones[std::size_t(neck_)].at; for (int ring=0;ring<6;++ring) { const int n=ring<4 ? 22 : 16; const double u=ring/3., high=std::max(0.,u-1)*1.5; for (int k=0;k<n;++k) { const double a=2*kPi*(k+.5*(ring%2))/n, r=mix(.075,.034,u)*H; V p=nape+V{std::sin(a)*r,(mix(-.045,.050,std::min(u,1.))+.042*high)*H,std::cos(a)*r}; if (ring>3) { p.x=std::sin(a)*.036*H; p.z=mix(nape.z,body.bones[std::size_t(head)].at.z,.35+.3*high)+std::cos(a)*.036*H; } for (int i=0;i<10;++i) p=p-flesh.slope(p,s*.02)*((flesh.at(p)-.001*H)*.9); const V nn=flesh.slope(p,s*.03), down=unit(V{0,-1,0}-nn*dot(V{0,-1,0},nn)); blade(p,down+nn*mix(.34,.52,u),nn,{nn.x*-.3,-.35,nn.z*-.3},(.092-.026*std::max(0.,u-1))*H*d.in(.88,1.1),.0165*H,.0014*H,242,ring<2 ? std::vector<std::pair<int,double>>{{chest,1.}} : std::vector<std::pair<int,double>>{{neck_,.6},{chest,.4}},.95,.10); } }
            for (int i:{0,1}) { const Side& m=side[i]; for (int k=0;k<9;++k) { const double q=k/8.; const V along=unit(m.wr-m.el), at=mix(m.el,m.wr,mix(-.02,.90,q)); V p=at+V{m.sign*.004*H,0,-.012*H}; for (int j=0;j<8;++j) p=p-flesh.slope(p,s*.02)*((flesh.at(p)+.002*H)*.9); blade(p,along*.80+V{m.sign*.12,0,-.75},V{m.sign,0,.1},along*.30,(.150-.075*q)*H*d.in(.94,1.06),.0135*H,.0012*H,242,{{m.elbow,1.}},.95,.06); } }
            const V rump{0,body.bones[std::size_t(spine[0])].at.y-.004*H,-.050*H}; const int e=bone("tail0",rump,spine[0]); tails_.push_back(e); for (int k=0;k<9;++k) { const double q=(k-4)/4.; blade(rump+V{q*.018*H,-.004*H*std::fabs(q),0},V{q*.32,-.95,-.62},unit(V{q*.2,.55,-1}),{0,-.15,-.10},(f.tail-.06*q*q)*H,.0185*H,.0014*H,242,{{e,1.}},.98,.04); }
        }
    }
    /// A plate of shell: broad to its end, which is round or drawn to a point, a keel along its middle. point: 0..1.
    void tile(V p, V way, V up, V bend, double L, double wide, double thick, std::vector<std::pair<int,double>> own, double wrap, double point) {
        Thin t; t.what=0; t.kind=243; way=unit(way); const int n=14, m=8; for (int i=0;i<=n;++i) { const double q=double(i)/n, e=std::clamp((q-.60)/.40,0.,1.), w=wide*(.80+.20*std::sin(kPi*std::min(q*1.25,1.)))*(.55+.45*std::sqrt(std::min(q*6,1.)))*mix(std::sqrt(std::max(1-e*e*.995,0.)),1-.93*e,point), h=thick*(1-.45*q); const V x=unit(cross(way,up)), z=cross(x,way); std::vector<V> o; for (int j=0;j<=2*m;++j) { const double a=-2*kPi*j/(2*m), c=std::cos(a); o.push_back(p+x*(c*w)+z*(std::sin(a)*h+wide*wrap*c*c*(w/wide)*(w/wide)+(std::sin(a)>0 ? .05*wide*std::exp(-c*c*30) : 0))); } t.rows.push_back(o); t.weights.push_back(own); p=p+way*(L/n); way=unit(way+bend*(1./n)); }
        thin.push_back(std::move(t)); }
    /// What a body of the hive wears is alive: plates of one tissue with its city, over a soft body, each lying over the next. Small arms at the breast hand on food and light.
    void shell() {
        const int chest=spine[2], loins=spine[0]; Dice d(g.seed^0x51e11); const auto sit=[&](V p, double off) { for (int i=0;i<12;++i) p=p-flesh.slope(p,s*.03)*((flesh.at(p)-off)*.9); return p; };
        const auto plate=[&](V p, V way, V out, double L, double wide, std::vector<std::pair<int,double>> own, double lift=.10, double wrap=-.55, double blunt=.25) { p=sit(p,.001*H); const V n=flesh.slope(p,s*.05); (void)out; way=unit(way-n*dot(way,n)); tile(p-way*(L*.08),way+n*lift,n,n*(-lift*1.9),L*d.in(.95,1.05),wide,.0085*H,std::move(own),wrap,blunt); };
        const double Yp=at(loins).y, Yc=at(chest).y, Yn=at(neck_).y;
        const bool valved=g.guise!=Child;      // within an outer shell the body stays soft: plates are left only where it leans, strikes and kneels
        if (!valved) for (int k=0;k<7;++k) { const double q=k/6., y=mix(Yp+.015*H,Yn-.004*H,q); const int b=q<.25 ? loins : q<.5 ? spine[1] : chest; plate({0,y+.030*H,-.10*H},{0,-1,-.1},{0,0,-1},.125*H,(.060+.050*std::sin(kPi*std::min(q*1.05,1.)*.62))*H*girth,{{b,1.}},.17,-.62,.20); }
        for (int o:{1,-1}) { const Side& m=side[o>0 ? 0 : 1]; for (int k=0;k<(valved ? 2 : 3);++k) plate(m.sh+V{o*(.004+.010*k)*H,(.034-.022*k)*H,-.004*H},V{o*(.75-.12*k),-.55-.25*k,0},{},(.125-.014*k)*H,(.074-.008*k)*H,{{m.arm,.35+.22*k},{chest,.65-.22*k}},.24,-.62,.30);
            const auto along=[&](V a, V b, double q0, double L, double w, int bone_, V out) { plate(mix(a,b,q0)+out*(.03*H),b-a,out,L,w,{{bone_,1.}},.13,-.85,.35); };
            if (!valved) along(m.sh,m.el,.36,.120*H,.036*H,m.arm,unit(V{o*1.,0,-.35})); for (int k=0;k<(valved ? 1 : 3);++k) along(m.el,m.wr,-.04+.26*k,(.115-.012*k)*H,(.0335-.0045*k)*H,m.elbow,unit(V{o*1.,0,-.45})); plate(m.wr+V{o*.02*H,0,0},m.way,{},.056*H,.025*H,{{m.hand,1.}},.05,-.6,.3);
            const Leg& l=legs[o>0 ? 0 : 1]; const V hp=at(l.a), kn=at(l.b), an=at(l.c), ft=at(l.foot); for (int k=0;k<(valved ? 1 : 3);++k) along(hp,kn,.04+.27*k,(.135-.012*k)*H,(.050-.007*k)*H,l.a,unit(V{o*.75,0,.8})); along(kn,an,-.12,.100*H,.036*H,l.b,{0,0,1}); if (!valved) along(kn,an,.24,.125*H,.033*H,l.b,unit(V{o*.3,0,1})); along(an,ft,.02,.130*H,.0235*H,l.c,unit(V{o*.2,0,1}));
            for (int k=0;k<(valved ? 2 : 4);++k) if (o>0) plate({0,mix(Yc+.045*H,Yc-.108*H,k/3.),.12*H},{0,-1,.05},{},(k<3 ? .092 : .048)*H,(valved ? .044-.010*k : .066-.009*k)*H*girth,{{k<3 ? chest : spine[1],1.}},.10,-.50,.35);
            if (!valved) for (int k=0;k<4;++k) plate({o*.062*H,mix(Yc+.010*H,Yc-.090*H,k/3.),.020*H},{o*.05,-1,.30},{},(k<3 ? .085 : .046)*H,(.040-.004*k)*H,{{k<2 ? chest : spine[1],1.}},.12,-.45,.4);
            // The arms at the breast.
            const V root{o*.040*H,Yc-.030*H,.074*H}, el=root+V{o*.030,-.050,.052}*H; const int a=bone(o>0 ? "feed_l" : "feed_r",root,chest); fed_.push_back(a); digit(root,el-root,{0,0,0},len(el-root)*1.02,.0072*H,{a},244,.80); const V to=unit(V{-o*.42,.34,.80}); digit(el-to*(.004*H),to,{0,-.30,0},.082*H,.0062*H,{a},244,.55); const V w=el+to*(.074*H); for (int k:{1,-1}) digit(w,to+V{k*.34,-.30*k*o,0},V{-k*.5,-.6,0},.030*H,.0030*H,{a},244,.5); }
        for (std::size_t i=0;i+1<tails_.size()+1 && i<5;++i) { const V p=at(tails_[std::min(i,tails_.size()-1)]), e=i+1<tails_.size() ? at(tails_[i+1]) : p+V{0,-.06,-.004}*H; const V way=unit(e-p), out=unit(V{0,.45,-1}); plate(mix(p,e,i ? .0 : .15)+out*(.09*H),way,out,(.150-.010*double(i))*H,(.082-.006*std::fabs(double(i)-1.6))*H,{{tails_[std::min(i,tails_.size()-1)],1.}},.17,-.72,.2); }
        // The crest: what it speaks with. A sheet of wet skin in three lobes, ridged in rings; along the ridges sit the lights that the others read from afar, so it is broad, held high and never covered.
        {   const double c=g.ears/s; Thin t; t.what=0; t.kind=247; const int n=48, m=15; for (int i=0;i<=n;++i) { const double e=2.*i/n-1, a=e*1.80, b=std::fabs(a), lobes=1-.34*std::exp(-std::pow((b-.50)/.12,2.))-.12*std::exp(-std::pow((b-1.20)/.09,2.)), far=(b<.50 ? .80 : .78+.34*std::exp(-std::pow((b-1.05)/.40,2.)))*(.30+.70*smooth(1.80,1.40,b))*lobes*c, ends=std::sqrt(std::max(0.,1-std::pow(std::fabs(e),24.))); std::vector<V> o;
                for (int j=0;j<=2*m;++j) { const bool under=j<m; const double q=under ? double(j)/m : double(2*m-j)/m, r=.16+far*q, rim=std::sqrt(std::max(0.,1-std::pow(q,8.)))*ends, h=(.085*(1-q)*(1-q)+.013)*rim, ripple=.006*std::sin(q*70+2*b)*smooth(.12,.3,q)*rim, tilt=.62+.16*q; const V face{0,std::sin(tilt),std::cos(tilt)}, along{0,std::cos(tilt),-std::sin(tilt)};      // it stands up behind the brow, its face to those ahead
                    const double hollow=.15*q*q*std::sin(b)*std::sin(b)-.10*q*q+.022*std::sin(a*9)*q*q; o.push_back(mid+(V{std::sin(a)*r*1.12,.10+.10*std::fabs(std::sin(a))*q,-.10}+along*(std::cos(a)*r)+face*(hollow+(under ? -h : h+ripple)))*s); }
                t.rows.push_back(o); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t));
            const auto cap=[&](V p, V way, double L, double w, double lift, double wrap) { plate(mid+p*s,way,{},L*s,w*s,{{head,1.}},lift,wrap,.55); };   for (int o:{1,-1}) cap({o*.24,-.10,.20},{o*.05,-1,.10},.30,.11,.08,-.4); }
        // The outer shell of those who keep and speak: two valves at the back that shut round the soft body in dry wind and open at rest. Alive too: cells along the rim, vessels within.
        if (g.guise!=Child) for (int o:{1,-1}) { const V hinge{0,Yc+.02*H,-.095*H}; const int b=bone(o>0 ? "valve_l" : "valve_r",hinge,chest); valves_.push_back(b); Thin t; t.what=0; t.kind=248; const int n=22, m=14; const double top=Yn+.075*H, low=(g.guise==Man ? .40 : .20)*H; for (int i=0;i<=n;++i) { const double q=.5-.5*std::cos(kPi*i/n), y=mix(top,low,q), R=(.150+.030*std::sin(kPi*std::min(q*1.5,1.))-.035*q)*H*girth, wide=(1.95*std::pow(std::sin(kPi*mix(.004,.99,std::pow(q,.80))),.60))*(1+.05*std::sin(q*21)), shut=std::sqrt(std::max(0.,1-std::pow(std::fabs(2*q-1),9.))); std::vector<V> r;
                const double back=smooth(Yp+.02*H,Yp+.07*H,y)*smooth(Yn-.005*H,Yn-.05*H,y); const double inward=back>0 ? back*(sit({o*.004*H,y,-.10*H},-.003*H).z+std::cos(.03)*R*.92+.012*H) : 0;
                for (int j=0;j<=2*m;++j) { const bool in=j && j<m; const double f=double(j%m)/m, e=std::pow(j==2*m ? (o>0 ? 1 : 0) : (j<m)==(o>0) ? 1-f : f,1.5), a=.03+e*wide, thin_=mix(1,.25,back*smooth(.12,.03,e)), lip=smooth(.80,.94,e)+smooth(.10,.0,q)+smooth(.93,1.,q), th=(.0055+.0075*std::min(lip,1.))*H*shut*std::sqrt(std::max(0.,1-std::pow(e,14.)))*thin_, bump=(in ? .0045*std::sin(e*17)*std::sin(q*38)*smooth(.55,.85,e) : .0040*std::sin(q*44+3*e))*H*shut*(1-std::pow(e,10.))*thin_, k0=R*(1+.07*smooth(.25,.7,e)), k1=(in ? -th : th)+bump, k=k0+k1, across=k0+k1*mix(1,smooth(.25,.50,e),back); r.push_back({o*std::sin(a)*across,y,-std::cos(a)*k*.92-.012*H+inward*smooth(.32,.05,e)}); }      // it grows from the skin along the spine
                t.rows.push_back(r); t.weights.push_back({{b,1.}}); } thin.push_back(std::move(t)); }
        const int f1=bone("feelers",mid+V{0,-.22,.33}*s,head); fed_.push_back(f1); for (int k=0;k<6;++k) { const double q=(k-2.5)/2.5; digit(mid+V{q*.085,-.265+.03*q*q,.345-.06*q*q}*s,{q*.35,-1,.22},{-q*.2,.1,.35},s*(.34-.12*std::fabs(q)),s*.021,{f1},245,.45); }
        // What it carries: a lump of sealed comb.
        { Thin t; t.what=0; t.kind=246; const V o=at(tool[2])+V{0,-.050*H,.030*H}; for (int i=0;i<=14;++i) { const double e=-kPi/2+kPi*i/14, r=std::pow(std::max(std::cos(e),0.),.55); std::vector<V> ring; for (int j=0;j<=20;++j) { const double a=-2*kPi*j/20, w=1+.07*std::cos(3*a+e*2)+.05*std::sin(2*a-e*3); ring.push_back(o+V{std::cos(a)*r*.112*w,std::sin(e)*.085*(1+.06*std::cos(a*2)),std::sin(a)*r*.080*w}*H); } t.rows.push_back(ring); t.weights.push_back({{tool[2],1.}}); } thin.push_back(std::move(t)); }
    }
    std::vector<int> fed_, valves_;
    void beak() { for (int part:{0,1}) { Thin t; t.what=0; t.kind=233; const int n=12; V p=mid+(part ? V{0,-.120,.290} : V{0,-.010,.285})*s, way=unit(part ? V{0,-.30,1} : V{0,-.42,1}); const double L=s*(part ? .135 : .245); for (int i=0;i<=n;++i) { const double q=double(i)/n, w=s*(part ? .046 : .064)*std::pow(1-q*q*.985,.62), h=s*(part ? .026 : .070)*std::pow(1-q*.96,.75); const V x{1,0,0}, y=cross(way,x)*1.; std::vector<V> o; for (int j=0;j<=14;++j) { const double a=-2*kPi*j/14; o.push_back(p+x*(std::cos(a)*w)+y*(std::sin(a)*h)); } t.rows.push_back(o); t.weights.push_back({{head,1.}}); p=p+way*(L/n); way=unit(way+V{0,part ? -.05 : -.135,0}); } thin.push_back(std::move(t)); } }
    /// A large ear, hollow in front, that turns to what it hears.
    void ear(int o) {
        const double E=g.ears; const V p=mid+V{o*.205*f.broad,.275,-.050}*s; const int e=bone(o>0 ? "ear_l" : "ear_r",p,head); ears.push_back(e); Thin t; t.what=0; t.kind=240; V way=unit(V{o*.42,1,-.16}), m=p-way*(s*.05); const int n=16, k=11;
        for (int i=0;i<=n;++i) { const double q=double(i)/n, w=E*.245*std::pow(std::sin(kPi*std::pow(mix(.16,.992,q),.80)),.82)+s*.002; const V front=unit(V{o*.34,.06,1}-way*dot(V{o*.34,.06,1},way)), x=unit(cross(way,front)); std::vector<V> r; for (int j=0;j<=2*k;++j) { const double b=-2*kPi*j/(2*k), c=std::cos(b), z=std::sin(b), deep=.46*(1-.35*q); r.push_back(m+x*(c*w)+front*(w*(deep*c*c-(z>0 ? .02 : .10)*(1-c*c)*1.0-.20))); } t.rows.push_back(r); t.weights.push_back({{e,1.}}); m=m+way*((E+s*.05)/n); way=unit(way+V{o*.012,0,-.010}); }
        thin.push_back(std::move(t));
    }

    // ---- how it moves: every hand and foot is led to a place, the joints between follow
    static V turned(V v, Q q) { const V u{q.x,q.y,q.z}; return v+cross(u,cross(u,v)+v*q.w)*2.; }
    V at(int b) const { return body.bones[std::size_t(b)].at; }
    static Q full(V w0, V p0, V w1, V p1) { const Q a=between(w0,w1); V p=turned(p0,a); p=unit(p-w1*dot(p,w1)); const V q=unit(p1-w1*dot(p1,w1)); const double c=std::clamp(dot(p,q),-1.,1.), e=std::acos(c)*(dot(cross(p,q),w1)<0 ? -1 : 1); return about(w1,e)*a; }
    /// Puts the wrist of a hand to a place, given in the axes of the chest at rest; the elbow goes to the pole; the hand points along way, its palm faces palm.
    void hand(Clip& c, int k, int i, V to, V pole, V way, V palm) const {
        const Side& m=side[i]; const double a=len(m.el-m.sh), b=len(m.wr-m.el); V d=to-m.sh; const double L=std::clamp(len(d),std::fabs(a-b)*1.05,(a+b)*.996); d=unit(d); pole=unit(pole-d*dot(pole,d)); const double x=(a*a+L*L-b*b)/(2*a*L); const V el=m.sh+d*(a*x)+pole*(a*std::sqrt(std::max(0.,1-x*x))), wr=m.sh+d*L; const Q q1=between(m.el-m.sh,el-m.sh), q2=between(m.wr-m.el,wr-el), q3=full(m.way,m.palm,unit(way),unit(palm));
        c.turns[std::size_t(m.arm)][std::size_t(k)]=q1; c.turns[std::size_t(m.elbow)][std::size_t(k)]=back(q1)*q2; c.turns[std::size_t(m.hand)][std::size_t(k)]=back(q2)*q3; }
    void curl(Clip& c, int i, double a, double b) const { const Side& m=side[i]; const V x=unit(cross(m.way,m.palm)); for (int k=0;k<kKeys;++k) { c.turns[std::size_t(m.near)][std::size_t(k)]=about(x,a); c.turns[std::size_t(m.far)][std::size_t(k)]=about(x,b); } }
    void foot(Clip& c, int k, const Leg& l, V to, double roll, V pole) const {
        const V P=c.root[std::size_t(k)], Hp=at(l.a), K=at(l.b), C=at(l.c), F=at(l.foot); const V f1=to-P; const Q bend=about({1,0,0},roll); const V ankle=f1-turned(F-C,bend); const double a=len(K-Hp), b=len(C-K); V d=ankle-Hp; const double L=std::clamp(len(d),std::fabs(a-b)*1.02,(a+b)*.999); d=unit(d); pole=unit(pole-d*dot(pole,d)); const double x=(a*a+L*L-b*b)/(2*a*L); const V knee=Hp+d*(a*x)+pole*(a*std::sqrt(std::max(0.,1-x*x))), end=Hp+d*L;
        const Q q1=between(K-Hp,knee-Hp), q2=between(C-K,end-knee); c.turns[std::size_t(l.a)][std::size_t(k)]=q1; c.turns[std::size_t(l.b)][std::size_t(k)]=back(q1)*q2; c.turns[std::size_t(l.c)][std::size_t(k)]=back(q2)*bend; c.turns[std::size_t(l.foot)][std::size_t(k)]=back(bend); }
    void put(Clip& c, int b, V axis, double a) const { for (int k=0;k<kKeys;++k) c.turns[std::size_t(b)][std::size_t(k)]=c.turns[std::size_t(b)][std::size_t(k)]*about(axis,a); }
    void lean(Clip& c, int k, int b, double pitch, double yaw=0) const { c.turns[std::size_t(b)][std::size_t(k)]=about({0,1,0},yaw)*about({1,0,0},pitch); }
    void show(Clip& c, int which) const { if (!valves_.empty()) { const std::string_view n=c.name; const double open=n=="Idle" ? .95 : n=="Talk" ? 1.20 : n=="Sit" ? 1.05 : n=="Work" || n=="Dig" ? .55 : n=="Build" ? .80 : n=="Greet" || n=="Threat" ? 1.30 : n=="Play" || n=="Rest" ? .95 : .16; for (std::size_t i=0;i<valves_.size();++i) { sway(c,valves_[i],{0,1,0},.035,double(i)*.4); put(c,valves_[i],{0,1,0},(i ? -1 : 1)*open); } } for (std::size_t i=0;i<fed_.size();++i) sway(c,fed_[i],i%3==2 ? V{0,0,1} : V{1,0,0},i%3==2 ? .10 : .16,double(i)*1.7,1+int(i%2)); c.size.assign(body.bones.size(),1); for (int i=0;i<4;++i) c.size[std::size_t(tool[i])]=i==which ? 1 : .001; }
    /// Both feet where they stand, for clips that do not walk. wide, ahead: how far the left one stands out and before the right one, in metres.
    void stand(Clip& c, double wide=0, double ahead=0) const { const double low=f.kin==Upright ? crouch() : 0; for (int k=0;k<kKeys;++k) { if (low>0) c.root[std::size_t(k)].y-=low; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,F+V{o*(wide+low*.28),0,o*ahead},0,{o*(low>0 ? .62 : .12),0,1}); } } }

    /// The tail sways by itself in every clip; up: how far it is lifted out of the way, of who sits.
    void wag(Clip& c, double amp, double up=0) const { for (std::size_t i=0;i<tails_.size();++i) { sway(c,tails_[i],{0,1,0},amp,double(i)*.8); if (up!=0) put(c,tails_[i],{1,0,0},i ? up*.30 : up); } }
    void stride(const char* name, bool load) {
        // How long a foot is down, how far it goes and how the body rises over it: Paces.h. Where borrowed legs would not carry such a one, as we walk.
        // GIVEN(build): as heavy for the height as we are, 13 kg times its cube in metres; by the flesh of the body.
        paces::Stand who; who.kg=13*H*H*H; who.trunk=.30*H; who.g=g.gravity; for (const auto& l:legs) { const V h=at(l.a), f=at(l.foot); who.legs.push_back({{h.x,h.y,h.z},{f.x,0,f.z},h.y*.45}); } const paces::Pace p=paces::walks(who,g.speed);
        const double duty=p.can ? std::clamp(std::round(p.duty*kKeys)/kKeys,.5,.75) : .60, reach=p.can ? p.way*duty/p.duty : g.hip*.60, seconds=p.can ? p.seconds : g.hip*.60/duty/g.speed; Clip c=clip(name,seconds); const double deep=f.kin==Upright ? crouch()*.62 : 0, sink=g.hip*(load ? .030 : .022)+deep, bob=g.hip*.020;
        const auto rolls=[](double q, bool down) { return down ? -.16*smooth(.14,.0,q)+.62*std::pow(smooth(.55,1.,q),1.3) : .62*(1-smooth(.0,.45,q))-.16*smooth(.6,1.,q); };
        std::vector<double> rise(kKeys); if (p.can) { double most=-1e9, low=0; for (int k=0;k<kKeys;++k) { const double u=(double(k)/kKeys+p.phase[0]+legs[0].phase+2)*paces::Pace::kKeys; rise[std::size_t(k)]=p.up[std::size_t(int(u)%paces::Pace::kKeys)]; most=std::max(most,rise[std::size_t(k)]); } for (double& y:rise) y-=most;
            for (int k=0;k<kKeys;++k) for (const auto& l:legs) { const double r=std::fmod(double(k)/kKeys+l.phase+2,1.), q=r/duty; if (r>duty) continue; const V h=at(l.a), C=at(l.c), F=at(l.foot), e=F+V{0,0,(.5-q)*reach}-turned(F-C,about({1,0,0},rolls(q,true))); const double all=.998*(len(at(l.b)-h)+len(C-at(l.b))), aside=(e.x-h.x)*(e.x-h.x)+(e.z-h.z)*(e.z-h.z); low=std::max(low,h.y+rise[std::size_t(k)]-e.y-std::sqrt(std::max(0.,all*all-aside))); }
            low=std::max(std::min(low,.10*g.hip)+(load ? .008*g.hip : 0),deep); for (double& y:rise) y-=low; }
        for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys; c.root[std::size_t(k)]={g.wide*0+.010*H*std::sin(2*kPi*t),p.can ? rise[std::size_t(k)] : -sink-bob*std::cos(4*kPi*t),0};
            for (const auto& l:legs) { const double r=std::fmod(t+l.phase+2,1.), q=r<duty ? r/duty : (r-duty)/(1-duty); const bool down=r<duty; const double z=(down ? .5-q : -.5+q*q*(3-2*q))*reach, lift=down ? 0 : std::sin(kPi*q)*g.hip*.055, roll=rolls(q,down); foot(c,k,l,at(l.foot)+V{0,lift+std::max(0.,-roll)*0,z},roll,{0,0,1}); }
            const double w=std::sin(2*kPi*t+.5*kPi); lean(c,k,spine[1],load ? -.05 : .03,-.05*w); lean(c,k,spine[2],load ? -.05 : .02,-.09*w); lean(c,k,necks[0],0,.08*w); lean(c,k,head,-.04+.012*std::cos(4*kPi*t),.05*w); }
        if (!load) { for (int i:{0,1}) { const double lag=(i ? 1 : -1)*.5*kPi+.15; sway(c,side[i].arm,{1,0,0},.36,-lag); put(c,side[i].arm,{0,0,1},-side[i].sign*.06); for (int k=0;k<kKeys;++k) c.turns[std::size_t(side[i].elbow)][std::size_t(k)]=about({1,0,0},-.22-.16*std::sin(2*kPi*k/kKeys+lag)); curl(c,i,.42,.40); } show(c,-1); }
        else { for (int i:{0,1}) { const double o=side[i].sign; for (int k=0;k<kKeys;++k) hand(c,k,i,{o*.082*H,at(spine[1]).y+.030*H,.205*H},{o*.8,-1,-.4},unit(V{-o*.55,-.25,.8}),unit(V{-o*.45,.9,.0})); curl(c,i,.45,.35); } show(c,2); }
        wag(c,.10); body.clips.push_back(c); }
    /// How one who stands as we do stands idle: arms down, a hand on the belt, hands together before or behind; the weight on one leg.
    void poise(Clip& c) const {
        const double side_=g.seed>>11&1 ? 1 : -1, B=g.wide*f.own.shoulder; const int way=g.arms>1 && f.own.pose!=3 ? 0 : f.own.pose, one=side_>0 ? 0 : 1; const V waist=at(spine[1]);
        for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={(.016*side_+.006*std::sin(t))*H,-.004*H,0}; lean(c,k,spine[0],0,.05*side_); lean(c,k,spine[2],.012*std::sin(2*t),-.06*side_+.02*std::sin(t)); lean(c,k,head,.02*std::sin(2*t+1)+(way==2 ? .05 : way==3 ? -.05 : 0),-.10*side_+.16*std::sin(t-.4)); }
        put(c,spine[2],{0,0,1},.035*side_); put(c,head,{0,0,1},-.030*side_); stand(c,.004*H,(way==2 ? .006 : .024)*H*side_);
        const auto clear=[&](V p, V to, double by) { for (int i=0;i<30 && flesh.at(p)<by;++i) p=p+to*(.005*H); return p; };
        for (int i:{0,1}) { const double o=side[i].sign; const bool rests=way==0 || (way==1 && i!=one); if (rests) { put(c,side[i].arm,{0,0,1},-o*.05); sway(c,side[i].arm,{1,0,0},.020,.8,2); put(c,side[i].elbow,{1,0,0},i==one ? -.10 : -.24); curl(c,i,.10,.12); continue; }
            const V to=way==1 ? clear({o*.085*H*B,waist.y-.004*H,.030*H},unit(V{o,0,.2}),.030*H) : way==2 ? clear({o*(i==one ? .036 : .024)*H,waist.y-(i==one ? .030 : .042)*H,.05*H},{0,0,1},(i==one ? .046 : .032)*H) : clear({o*.026*H,waist.y-(i==one ? .046 : .034)*H,-.04*H},{0,0,-1},(i==one ? .046 : .032)*H);
            for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; const V p=to+V{0,.0025*H*std::sin(2*t),0}; if (way==1) hand(c,k,i,p,{o*.62,.0,-1.},unit(V{-o*.45,-.45,.75}),unit(V{-o,.1,-.35})); else if (way==2) hand(c,k,i,p,{o*.70,-.7,-.75},unit(V{-o*.92,-.34,.10}),unit(V{0,.1,-1})); else hand(c,k,i,p,{o*.70,-.4,-.9},unit(V{-o*.85,-.50,-.05}),unit(V{0,.1,i==one ? 1. : 1.})); }
            curl(c,i,way==1 ? .35 : .30,way==1 ? .30 : .32); } }
    void rest() { Clip c=clip("Idle",6); if (f.kin==Upright) { poise(c); show(c,-1); wag(c,.07); body.clips.push_back(c); return; } for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={.012*H*std::sin(t),-.0015*H,0}; lean(c,k,spine[2],.012*std::sin(2*t),.02*std::sin(t)); lean(c,k,head,.03*std::sin(2*t+1),.22*std::sin(t-.4)); } stand(c,.004*H,.008*H); for (int i:{0,1}) { put(c,side[i].arm,{0,0,1},-side[i].sign*.05); sway(c,side[i].arm,{1,0,0},.020,.8,2); put(c,side[i].elbow,{1,0,0},-.10); curl(c,i,.26,.30); } show(c,-1); wag(c,.07); body.clips.push_back(c); }
    void talk() { Clip c=clip("Talk",4.8); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={.008*H*std::sin(t),-.006*H,0}; lean(c,k,spine[2],.03+.02*std::sin(2*t),.07*std::sin(t)); lean(c,k,head,.05*std::sin(3*t),.10*std::sin(2*t+.6));
            const double y=at(spine[2]).y; hand(c,k,1,{-(.10+.05*std::sin(2*t))*H,y+(-.005+.050*std::sin(t)+.022*std::sin(3*t))*H,(.200+.025*std::sin(2*t+1))*H},{-1,-.8,-.4},unit(V{.10+.35*std::sin(2*t),.55+.3*std::sin(t),.75}),unit(V{.55,.60+.5*std::sin(2*t+.5),-.25})); hand(c,k,0,{(.085+.025*std::sin(t+1))*H,y+(-.055+.028*std::sin(2*t+2))*H,(.185+.020*std::sin(t))*H},{1,-.8,-.4},unit(V{-.35,.12+.2*std::sin(2*t+2),.9}),unit(V{-.45,.85,-.1})); } stand(c,.010*H,.016*H); curl(c,0,.22,.25); curl(c,1,.18,.22); show(c,-1); body.clips.push_back(c); }
    /// Turns the earth with a stick: thrust, lean on it, heave.
    void dig() { Clip c=clip("Dig",2.4); for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, down=smooth(.0,.22,t)*smooth(.95,.62,t), heave=smooth(.30,.55,t)*smooth(.95,.70,t); c.root[std::size_t(k)]={0,-(.045+.035*down)*H,-.02*H}; lean(c,k,spine[1],.20+.10*down-.05*heave,-.10); lean(c,k,spine[2],.24+.12*down-.06*heave,-.10); lean(c,k,head,-.02,.10);
            const V axis=unit(V{.10,-1,.24-.22*heave}), grip{-.020*H,at(spine[1]).y+(.030-.085*down+.02*heave)*H,(.230-.02*heave)*H}; const V high=grip+V{.012*H,.125*H,-.035*H}; hand(c,k,1,grip-V{.02*H,0,.03*H},{-1,-.5,-.6},unit(V{.75,-.15,.65}),unit(V{.45,.1,-.8})); hand(c,k,0,high-V{-.02*H,0,.02*H},{1,-.3,-.5},unit(V{-.75,-.05,.65}),unit(V{-.45,.1,-.8})); c.turns[std::size_t(tool[0])][std::size_t(k)]=back(full(side[1].way,side[1].palm,unit(V{.75,-.15,.65}),unit(V{.45,.1,-.8})))*between({0,-1,0},axis); } stand(c,.022*H,.060*H); curl(c,0,1.05,1.15); curl(c,1,1.05,1.15); show(c,0); body.clips.push_back(c); }
    /// Strikes with a hammer of stone at what stands before it.
    void build() { Clip c=clip("Build",1.5); for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, up=t<.62 ? smooth(.0,.55,t) : smooth(.76,.62,t); c.root[std::size_t(k)]={0,-.022*H,0}; lean(c,k,spine[1],.10-.07*up,.05+.10*up); lean(c,k,spine[2],.14-.12*up,.06+.14*up); lean(c,k,head,.10,-.08-.16*up); const V way=unit(V{.25,mix(-.20,.75,up),mix(.95,.35,up)}), palm=unit(V{.9,0,-.25}); const double y=at(spine[2]).y; hand(c,k,1,{-(.060+.050*up)*H,y+mix(-.045,.115,up)*H,mix(.225,.14,up)*H},{-1,-.4,-.4},way,palm); hand(c,k,0,{.045*H,y-.055*H,.215*H},{1,-.7,-.3},unit(V{-.55,.15,.8}),unit(V{-.6,-.6,.2})); }
        stand(c,.018*H,.040*H); curl(c,1,1.15,1.25); curl(c,0,.7,.7); show(c,1); wag(c,.06); body.clips.push_back(c); }
    /// Long shanks and slender hips: such a one sits with its feet farther out and squats less deep, or its thighs fold back against the belly.
    bool lank() const { return f.kin!=Furred; }
    /// Sits on the ground, knees up, hands to the fire.
    void sit() { Clip c=clip("Sit",6); const double low=at(spine[0]).y-.070*H; for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={0,-low,-.06*H}; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,{o*.070*H,F.y,(lank() ? .32 : .245)*H},0,{o*.34,1,.25}); } lean(c,k,spine[0],0); lean(c,k,spine[1],.16); lean(c,k,spine[2],.18+.012*std::sin(2*t)); lean(c,k,necks[0],-.10); lean(c,k,head,-.12+.03*std::sin(t),.20*std::sin(t+.5)); const double y=at(spine[1]).y; for (int i:{0,1}) { const double o=side[i].sign; hand(c,k,i,{o*(.068+.006*std::sin(2*t))*H,y+(.040+.006*std::sin(t+i))*H,.232*H},{o*1.2,-.7,-.2},unit(V{-o*.35,-.10,.9}),unit(V{-o*.15,-.75,.55})); } } curl(c,0,.18,.20); curl(c,1,.18,.20); show(c,-1); wag(c,.05,.62); body.clips.push_back(c); }
    /// Kneels low over a thing it makes, a stone in one hand, the other strikes.
    void work() { Clip c=clip("Work",1.8); const double low=at(spine[0]).y-(lank() ? (f.kin==Crested ? .22 : .16) : .105)*H; for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, hit=.5+.5*std::cos(4*kPi*t); c.root[std::size_t(k)]={0,-low,-.05*H}; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,{o*(lank() ? .05 : .080)*H,F.y,(lank() ? .08 : .165)*H},0,{o*(lank() ? .25 : .55),1,.3}); } lean(c,k,spine[1],.28); lean(c,k,spine[2],.26-.03*hit); lean(c,k,necks[0],.10); lean(c,k,head,.16); const double y=at(spine[1]).y; hand(c,k,0,{.040*H,y+.010*H,.215*H},{1,-.6,-.3},unit(V{-.7,.05,.7}),unit(V{-.2,.95,.1})); hand(c,k,1,{-.052*H,y+(.035+.075*hit)*H,(.215-.02*hit)*H},{-1.2,-.3,-.3},unit(V{.70,-.35+.3*hit,.65}),unit(V{.45,-.80,.1})); } curl(c,0,.75,.70); curl(c,1,.95,1.0); show(c,3); wag(c,.05,.62); body.clips.push_back(c); }

    Body make(bool whole) {
        frame(); cones(); flesh.more=[this](V p, double d) { const V q=local(p); if (dot(q,q)>1.3) return d; const double e=creature::hominid::head(f,q)*s; return melt(d,e,.045*s); }; flesh.alone=[this](V p, double& d) { const V q=local(p); if (q.y<(f.kin==Upright && f.own.hood>0 ? .2 : .05) || dot(q,q)>.42) return false; d=creature::hominid::head(f,q)*s; return true; }; (void)part(0); for (const auto& k:feet_) { std::vector<Cone> both; for (const auto& c:flesh.cones) if (c.chain==k[0] || c.chain==k[1]) both.push_back(c); for (int i:k) { auto& p=parts_[std::size_t(i)]; std::erase_if(p.cones,[&](const Cone& c) { return c.chain==k[0] || c.chain==k[1]; }); if (i==k[1]) p.cones.clear(); p.cones.insert(p.cones.end(),both.begin(),both.end()); p.bound(); } } for (auto& p:parts_) { p.more=flesh.more; p.alone=flesh.alone; }
        for (std::size_t i=0;i<eyes.size();++i) { body.eyes.push_back(eyes[i].at); eyes[i].look=ways_[i]; }
        limbs(); lids();
        static constexpr int rows[kCopies][3]{{46,76,64},{26,40,34},{16,20,20},{9,9,10}}, limb[kCopies][2]{{40,18},{22,12},{13,8},{8,5}}; static constexpr double fine[kCopies]{1,.6,.36,.2};
        // A face with teeth and folds on it asks for more points; a phone does without.
        for (int l=whole ? 0 : kCopies-1;l<kCopies;++l) { std::vector<Sheet> all; { const double more=f.kin==Upright && !l && detail_>1 ? (f.own.sip>0 ? 1.70 : 1.45) : 1; all.push_back(trunk(int(rows[l][0]*(f.own.sip>0 && !l ? 1.4 : 1)),int(rows[l][1]*more),int(rows[l][2]*more/2)*2)); } for (std::size_t c=1;c<chains.size();++c) if (!chains[c].bare && !foot_(int(c))) all.push_back(wrap(int(c),limb[l][0],limb[l][1])); weld(all); for (const auto& k:feet_) { all.push_back(wrap(k[1],std::max(6,limb[l][0]/2),limb[l][1])); detail::Weld::whole(all.back()); }
            int hair=0; for (const auto& t:thin) { if (l==3 && (t.kind==210 || t.kind==232 || t.kind==233)) continue; if (l>=2 && t.kind==210) continue; if (t.kind==263 && l && (l==3 || (hair++)%(l==1 ? 2 : 5))) continue; if (l>=2 && (t.kind==264 || t.kind==266)) continue; const int R=int(t.rows.size()), C=int(t.rows[0].size())-1; all.push_back(plain(t,l==0 ? R : std::max(3,int(R*fine[l])),l==0 ? C : std::max(4,int((t.kind==210 ? std::min(C,24) : C)*fine[l])/2*2))); if (t.kind==210 || t.kind==247) { all.back().long_*=2.2; all.back().round*=2.2; } if (t.kind==261) { all.back().long_*=1.9; all.back().round*=1.7; } if (t.kind==234 && f.own.sip>0) { all.back().long_*=1.35; all.back().round*=1.35; } if (t.kind==267) { all.back().long_*=.80; all.back().round*=.80; } if (t.kind==248 && f.kin==Upright) { all.back().long_*=1.35; all.back().round*=1.7; } all.back().limb=t.kind; if (t.kind==210) for (auto& p:all.back().points) { p.n=unit(mix(flesh.slope(p.p,s*.01),p.n,smooth(.14,.34,p.u))); const double open=scale()*.22; p.open=float(std::clamp(.5+.5*std::min(flesh.at(p.p+p.n*open)/open,flesh.at(p.p+p.n*open*.4)/(open*.4)),f.kin==Upright ? .78 : .25,1.)); } if (t.kind!=210) detail::Weld::whole(all.back()); }
            if (l<3) for (const auto& e:eyes) all.push_back(ball(e,l==0 ? 20 : l==1 ? 12 : 8,l==0 ? 1 : 2)); body.copies.push_back(std::move(all)); }
        stride("Walk",false); rest(); work(); stride("Carry",true); dig(); build(); sit(); talk(); moods(); also(); if (f.kin==Upright && f.own.wild.on()) wildPoses();
        body.length=.30*H; body.tall=H; body.wide=.5*H; body.speed=g.speed; body.size=scale(); body.eye=g.eye; body.genome=g; return body;
    }
};

/// The skin at a place of the body at rest: coat, bare skin or plumage with the marks of the kind. big, mid, fine: noise of three sizes.
struct Dot { V colour; float rough=.5f, high=0, open=1; double glow=0; };
inline Dot tan(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine);
inline Dot wildTan(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine);
inline Dot stain(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine);
inline Dot dye(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    if (b.genome.face.kin==Upright && b.genome.face.own.wild.on()) return wildTan(b,P,N,s,u,v,big,mid,fine); if (b.genome.face.kin==Upright) return tan(b,P,N,s,u,v,big,mid,fine); if (b.genome.face.kin==Strange) return stain(b,P,N,s,u,v,big,mid,fine);
    const Genome& g=b.genome; const Face& f=g.face; const double S=g.skull, H=g.trunk; const V q=(P-b.headAt)*(1/S); const double x=std::fabs(q.x), M=.18*f.muzzle; Dot o; const bool body_=s.limb<200, on=s.limb<0 && q.y>-.50 && dot(q,q)<1.1, limb=s.limb>0 && body_; const bool fur=f.kin==Furred, bare=f.kin==Crested, bird=f.kin==Plumed;
    double eye=9; for (const V& y:b.eyes) eye=std::min(eye,len(P-y)/g.eye); const auto bell=[](double d, double w) { return std::exp(-d*d/(w*w)); };
    const float grain=detail::flat(float(v*s.round/H*520),float(u*s.long_/H*70),7u), grain2=detail::flat(float(v*s.round/H*150),float(u*s.long_/H*26),9u);
    // Ahead and below it is pale.
    const double pale=on ? 0 : smooth(-.05,.75,N.z)*(s.limb<0 ? 1 : 0)+(limb ? .35*smooth(.2,-.7,N.y) : 0); V C=mix(g.base,g.belly,std::clamp(pale+.10*mid,0.,1.)*(bird ? .6 : .85)); C=C*(1+.12*big+.06*mid);
    const auto line=[&](double y0, double width) { return smooth(width+.003,width-.001,std::fabs(q.y-y0)); };
    if (s.limb==210 && f.kin==Hived) { C=mix(g.base,g.mark*1.4,.55+.4*smooth(.4,.9,u)); o.rough=.36f; o.colour=C; return o; }
    if (s.limb==210) { C=mix(bird ? g.belly : g.base,g.mark,fur ? .30 : bird ? .10 : .15); C=mix(C,g.mark*.45,smooth(fur ? .30 : .55,.85,u)); C=C*(1+.10*grain); o.high=grain*.6f*float(1-u); o.rough=float(mix(.72,.34,smooth(.6,.95,u))); o.colour=C; return o; }
    if (s.limb==230 || s.limb==232) { const bool foot=s.limb==232; C=fur ? mix(g.mark,g.base,foot ? .35 : .15) : bird ? f.horn : mix(g.base,g.mark,.35); const double ring=bell(u-.46,.03)+bell(u-.70,.03); C=C*(1-.18*ring+.08*fine); if (f.kin==Hived) C=mix(g.belly*.8,g.mark,smooth(.25,.7,u)); if (!fur && !bird) C=mix(C,g.accent,.25*smooth(.5,.8,u)); const double claw=smooth(.83,.87,u); C=mix(C,V{.035,.028,.024},claw); o.rough=float(mix(fur ? .72 : .52,.28,claw)); o.high=float(-1.6*ring+(bird ? 1.4*std::sin(u*70) : 0)); o.colour=C; return o; }
    if (s.limb==233) { C=mix(f.horn*.75,f.horn*.28,smooth(.25,.95,u)); o.rough=.30f; o.high=grain*.4f; o.colour=C; return o; }
    if (s.limb==240) { const double in=smooth(-.05,.45,N.z), rim=smooth(.80,1.,u); C=mix(g.base,mix(f.blood,g.belly,.45),.85*in); C=mix(C,g.mark,.85*smooth(.72,.94,u+.05*fine)*(1-.4*in)); C=C*(1+.16*grain*(1-.5*in)); o.rough=in>.4 && rim<.5 ? .62f : .86f; o.high=grain*1.6f; o.open=float(1-.45*in*smooth(.6,.05,u)); o.colour=C; return o; }
    if (s.limb==241) { C=mix(g.base,g.accent,smooth(.10,.62,u)); C=mix(C,g.mark,.75*smooth(.30,.55,std::sin(u*26+1.2*mid))*smooth(.15,.3,u)*(1-smooth(.80,.95,u))*.6); C=C*(1+.10*fine); o.rough=.42f; o.high=fine*1.2f; o.colour=C; return o; }
    if (s.limb==242) { const double c=std::fabs(std::fmod(v*2+.5,1.)-.5)*2, bar=std::sin(u*17+.8*big); C=mix(g.base,g.belly,.45*smooth(.1,.0,u)); C=mix(C,g.mark,.78*smooth(.25,.55,bar)); C=mix(C,g.accent,.80*smooth(.80,.88,u)); C=mix(C,g.belly,.55*smooth(.96,1.,c)); const float barb=detail::flat(float((v*2-1)*6),float(u*150+c*22),5u); C=C*(1+.16*barb); o.rough=.70f; o.high=barb*1.3f; o.colour=C; return o; }
    if (f.kin==Hived) {
        const V light{.50,.36,.95}; const float slow=detail::flat(float(P.x/H*11+P.z/H*7),float(P.y/H*13),21u);
        if (s.limb==243) {      // shell: lines of growth, a pale worn edge, a film that turns with the light
            const double c=std::fabs(std::cos(2*kPi*v)), line=detail::flat(float(u*17+1.2*slow+1.1*c*c),float(g.seed%97),41u)*.5+.5; C=mix(g.mark,g.accent,.22*smooth(.2,.8,u+.3*slow)); C=mix(C,g.mark*1.9+V{.012,.010,.004},.5*smooth(.1,.7,mid+.5*slow)); C=C*(.84+.30*line+.14*fine); C=mix(C,f.horn,std::clamp(.80*smooth(.86,.99,u)+.55*smooth(.80,.98,c)+.30*smooth(.35,.8,mid)*u,0.,1.)); const float pits=detail::flat(float(v*s.round/H*120),float(u*s.long_/H*120),33u); o.high=float(1.7*line+.8*pits+1.1*slow); o.rough=float(.30+.12*line+.22*smooth(.82,.99,u)); if (P.y>b.headAt.y-.35*S) { const double w=3.1*slow+7*q.z+4*x+.8*mid; const V film{.5+.5*std::sin(w),.5+.5*std::sin(w+2.1),.5+.5*std::sin(w+4.2)}; C=C*.55+V{film.x*.10,film.y*.085,film.z*.12}*(.5+.5*smooth(-.2,.8,mid+slow)); o.rough=float(.10+.08*line); o.high*=.45f; } o.colour=C; return o; }
        if (s.limb==247) {      // the crest: rings of ridges, vessels that run out to the rim, lights between them
            const bool top=v>.5; const double turn_=u; u=top ? 2-2*v : 2*v; v=turn_*.5; const double ring_=std::sin(u*70), run=std::fabs(detail::flat(float(v*64),float(u*4+2*slow),51u)), vein=smooth(.10,.0,run)*(1-.4*u), w=5*u+3.4*slow+2*mid; const V film{.5+.5*std::sin(w),.5+.5*std::sin(w+2.1),.5+.5*std::sin(w+4.2)};
            C=top ? mix(V{.060,.052,.060},V{.115,.075,.060},smooth(-.3,.6,slow+.4*mid)) : mix(g.belly*.75,g.base,.4+.4*u); C=C*(.80+.28*ring_)+V{film.x*.016,film.y*.017,film.z*.030}*(top ? 1. : .5); C=mix(C,mix(f.blood*.35,V{.05,.06,.16},.5),.55*vein); C=mix(C,g.belly*.8,.55*smooth(.955,1.,u));
            const double col=v*2*44, cx=col-std::floor(col)-.5, rw=u*70/(2*kPi)-.75, cy=rw-std::floor(rw)-.5; const double lamp=top && u>.42 && u<.95 ? smooth(.30,.10,std::hypot(cx*1.1,cy))*(detail::flat(float(std::floor(col))*.73f,float(std::floor(rw))*1.31f,61u)>.10f ? 1 : 0) : 0; C=mix(C,V{.62,.50,1.},.80*lamp); o.glow=float(.85*lamp); o.high=float(1.5*ring_*(1-.5*lamp)+1.1*vein+.5*fine); o.rough=float(.13+.06*std::fabs(ring_)+.05*lamp); o.colour=C; return o; }
        if (s.limb==248) {      // the outer shell: bark without, wet and full of vessels within, a row of cells along the rim
            const bool left=P.x>0; const double e=left ? (v<.5 ? 1-2*v : 2*v-1) : (v<.5 ? 2*v : 2-2*v); const bool in=v<.5; float a=0, b2=0, w=0; const float k2=float(H*(in ? .013 : .017)); detail::cells(float(P.x)/k2,float(P.y)/k2,float(P.z)/k2,91u,a,b2,w); const double net2=smooth(.02,.16,b2-a), rim=smooth(.86,.97,e);
            if (in) { const double run=std::fabs(detail::flat(float(e*7+2.2*slow),float(u*13+1.6*mid),71u)), run2=std::fabs(detail::flat(float(e*22+3*slow),float(u*40),73u)), vein=std::max(smooth(.085,.0,run),.6*smooth(.08,.0,run2)), blister=smooth(.60,.72,e)*smooth(.93,.86,e)*smooth(.10,.30,std::sin(u*62+2*slow)); C=mix(V{.40,.32,.33},V{.29,.20,.23},smooth(-.4,.5,slow+.5*mid)); C=mix(C,V{.075,.030,.060},.75*vein); C=mix(C,V{.16,.17,.27},.80*blister); C=mix(C,f.horn*.8,.6*rim); o.high=float(1.8*blister-1.0*vein+.5*mid); o.rough=float(mix(.24,.12,blister)+.3*rim); o.glow=float(.10*blister); }
            else { C=mix(g.mark*1.2,V{.105,.080,.070},smooth(-.3,.6,slow+.6*mid)); C=C*(.55+.50*net2+.10*fine); C=mix(C,f.horn*.8,.65*rim+.25*smooth(.5,.9,w)*smooth(.2,.7,mid)); o.high=float(2.2*net2+1.2*slow+.5*fine); o.rough=float(.42+.18*rim); }
            o.colour=C; return o; }
        if (s.limb==246) { float a=0, e=0, w=0; const float k=float(H*.019); detail::cells(float(P.x)/k,float(P.y)/k,float(P.z)/k,77u,a,e,w); const double rim=smooth(.16,.05,e-a); C=mix(mix(V{.42,.21,.070},V{.24,.095,.030},w),V{.52,.36,.17},rim); o.high=float(3.2*rim); o.rough=float(mix(.32,.60,rim)); o.colour=C; o.glow=float(.35*(1-rim)*(w>.6 ? 1 : 0)); return o; }
        if (s.limb==244) { C=mix(g.belly*.9,g.mark,.55*smooth(.05,.0,u)+.5*smooth(.80,1.,u)); C=C*(1+.10*fine); o.rough=.42f; o.colour=C; return o; }
        if (s.limb==245) { C=mix(g.belly,g.accent,.6*smooth(.3,1.,u)); o.high=float(1.2*std::sin(u*60)); o.rough=.34f; o.colour=C; return o; }
        float a=0, e=0, w=0; const float k=float(H*(on ? .0036 : .0050)); detail::cells(float(P.x)/k,float(P.y)/k*.55f,float(P.z)/k,std::uint32_t(g.seed)+9,a,e,w); const double net=std::min(1.f,(e-a)*2.4f), back_=smooth(.4,-.4,N.z);
        C=mix(g.belly,g.base,std::clamp(.55*back_+.35*big+.25*mid,0.,1.)); C=mix(C,f.blood,.20*smooth(.2,.7,mid+.4*slow)); C=C*(.84+.18*net); { const double sheen=smooth(-.5,.6,big+.6*slow); C=V{C.x*mix(.40,.66,sheen),C.y*mix(.47,.58,sheen),C.z*mix(.66,.46,sheen)}; }      // slate where the skin is thick, bronze where the blood shows through
        o.high=float(1.1*net+.45*std::sin(P.y/H*260+9*slow+2.5*mid)*(on ? .2 : .8)); o.rough=float(.24+.08*net); { const double run=std::fabs(detail::flat(float(P.x/H*34+2*slow),float((P.y+P.z*.6)/H*26+1.5*mid),81u)), run2=on ? std::fabs(detail::flat(float(q.x*5.5+1.2*slow),float(q.y*3.2+q.z*2.4),87u)) : 1., vein=std::max(smooth(.075,.0,run),on ? smooth(.10,.0,run2)*smooth(-.02,.12,q.y) : 0.); C=mix(C,V{.050,.042,.095},.50*vein); o.high+=float(1.6*vein); if (limb) { const float cord=detail::flat(float(v*17),float(u*2.6),83u); o.high+=2.0f*cord; C=C*(1+.16*cord); } }
        const double neck_=smooth(-.36,-.50,q.y)*smooth(-1.10,-.80,q.y)*smooth(-.15,.45,N.z)*(s.limb<0 ? 1 : 0), cell_=smooth(.42,.16,a)*neck_; C=mix(C,light*.62,.75*neck_*(.35+.65*smooth(.42,.16,a))); o.glow=float(std::clamp(.55*neck_+.45*cell_,0.,1.));
        if (on) { C=mix(C,g.mark*1.6,.75*smooth(1.7,1.1,eye)); C=mix(C,g.mark*1.3,.55*smooth(.13,.24,q.y)); o.rough=float(mix(o.rough,.34,smooth(1.7,1.1,eye))); }
        else if (limb) C=mix(C,g.mark*1.7,.45*smooth(.80,1.,u)); o.colour=C; return o; }
    if (fur) {
        const double back_=smooth(.35,-.55,N.z); if (f.marks>0 && s.limb<200 && !on) C=mix(C,g.mark,f.marks*.55*back_*smooth(.35,.70,std::sin(P.y/H*70+3*big+1.4*mid))); 
        if (limb) { const bool tail=P.z<-.075*H && std::fabs(P.x)<.045*H, arm=std::fabs(P.x)>.085*H && P.y>.30*H; const double sock=tail ? 0 : arm ? smooth(.55,.80,u+.05*mid) : smooth(.24,.13,P.y/H+.02*mid); C=mix(C,g.mark,.85*sock); if (tail) C=mix(C,g.belly,smooth(.78,.90,u+.05*mid)); if (tail) C=mix(C,g.mark,.8*smooth(.62,.72,u+.05*mid)*(1-smooth(.78,.90,u+.05*mid))); }
        o.rough=.90f; if (on) {
            const double front=smooth(.02,.16,q.z); C=mix(C,g.belly,smooth(.02,-.10,q.y-.35*std::max(0.,x-.10)+.04*mid)*front); C=mix(C,g.belly,.85*bell(std::hypot(x-.115,(q.y-.170)*1.3),.050)*front); C=mix(C,g.belly,.8*smooth(-.18,-.30,q.y));
            const double trail=smooth(.055,.030,std::fabs(q.y-.045-.38*(x-.20)+.015*mid))*smooth(.19,.24,x)*smooth(.42,.30,x)*smooth(-.10,.05,q.z), tear=smooth(.030,.012,std::fabs(x-.150+.30*(q.y+.02)))*smooth(.02,-.03,q.y)*smooth(-.17,-.10,q.y)*smooth(.18,.26,q.z); C=mix(C,g.mark,.88*std::max(trail,tear));
            o.rough=q.z>.13 && q.y<.16 ? .74f : q.z>.05 ? .80f : .90f; }
        C=C*(1+.13*grain+.10*grain2); o.high=grain*1.5f+grain2*1.3f;
        if (on) { const double nose=smooth(1.12,.98,std::sqrt(std::pow(x/.062,2.)+std::pow((q.y+.088)/.045,2.)))*smooth(.50+M,.53+M,q.z); C=mix(C,V{.022,.018,.018}*(1+.2*fine),nose); o.rough=float(mix(o.rough,.30,nose)); o.high*=float(1-nose); }
    } else if (bare) {
        float d1=0, d2=0, who=0; const float k=float(H*.030); detail::cells(float(std::fabs(P.x))/k,float(P.y)/k*.8f,float(P.z)/k,std::uint32_t(g.seed)+3,d1,d2,who); const double back_=on ? smooth(.05,-.35,q.z)+.5*smooth(.05,.25,q.y) : smooth(.45,-.35,N.z); const double dot_=smooth(.40,.28,d1+.06*mid)*(who>.25f ? 1 : 0); C=mix(C,g.mark,.62*dot_*std::clamp(back_,0.,1.)*f.marks); C=mix(C,g.accent,.55*smooth(.20,.10,d1)*(who>.55f ? 1 : 0)*std::clamp(back_,0.,1.)*f.marks);
        float e1=0, e2=0, w2=0; const float m=float(H*.0042); detail::cells(float(P.x)/m,float(P.y)/m,float(P.z)/m,std::uint32_t(g.seed)+9,e1,e2,w2); o.high=1.5f*std::min(1.f,(e2-e1)*2.4f); C=C*(.93+.10*std::min(1.f,(e2-e1)*3)); o.rough=.44f+.05f*mid;
        if (on) { const double low=smooth(.0,-.12,q.y+.06*mid); C=mix(C,g.belly,.85*low); C=mix(C,g.accent,.80*smooth(.026,.012,std::fabs(q.y-.050+.16*(q.z-.10)-.02*std::sin(q.z*9)))*smooth(.16,.02,q.z)*smooth(-.42,-.30,q.z)); C=mix(C,g.accent,.55*bell(std::hypot(x*1.4,q.y-.17),.055)*smooth(.1,.2,q.z)); C=mix(C,f.blood,.22*low*smooth(.30,.42,q.z)); }
    } else {
        // Feathers lie like tiles, every row half a step on.
        const bool shank=limb && P.y<.27*H && std::fabs(P.x)<.10*H, palm=limb && u>.86 && std::fabs(P.x)>.09*H; const double W=.0150*H, across=std::max(6.,std::round(s.round/W)), ru=u*s.long_/(W*1.15); const double row=std::floor(ru), shift=std::fmod(row+1000,2.)*.5, cx=v*across-shift, ux=cx-std::floor(cx+.5), uy=ru-row; const double edge=std::sqrt(ux*ux*3.4+(1-uy)*(1-uy)*1.0);
        if (shank || palm) { C=f.horn*(.75+.10*fine); o.high=float(1.8*std::fabs(std::sin(u*s.long_/H*330))); o.rough=.50f; }
        else { const double rim=smooth(.62,.98,edge); C=mix(C,g.mark,(on ? .22 : .50)*rim*(1-.5*pale)); C=C*(1+.10*grain); C=C*(1-.22*smooth(1.0,1.12,edge)); o.high=float(2.6*(1-rim))+grain*.6f; o.rough=.72f; }
        if (on) { const double r=std::hypot((x-.155)/.215,(q.y+.005)/.265), disc=smooth(1.04,.94,r)*smooth(.0,.10,q.z), ray_=std::sin(std::atan2(q.y-.02,x-.155)*34); C=mix(C,g.belly*(1+.07*ray_),.95*disc); C=mix(C,g.mark,.88*smooth(.16,.05,std::fabs(r-1.02))*smooth(.0,.10,q.z)); C=mix(C,g.accent,.60*smooth(.030,.012,x)*smooth(.02,.10,q.y)*smooth(.34,.24,q.y)*smooth(.1,.2,q.z)); const float strand=detail::flat(float(std::atan2(q.y-.02,x-.155)*22),float(r*7),11u); C=C*(1+.16*strand*disc); o.high=float(mix(o.high,strand*1.8f,disc)); o.rough=float(mix(o.rough,.80,disc)); }
    }
    if (on) { C=mix(C,g.mark*.45,(bird ? .35 : .75)*smooth(1.50,1.15,eye)); o.rough=float(mix(o.rough,.5,smooth(1.6,1.2,eye)));
        if (!bird) { const double L=mouthAt(f,q.z), e=mouthEnd(f), lip=smooth(e-.01,e+.03,q.z); C=mix(C,g.mark*.30,.90*line(L,.0060)*lip); if (fur) C=mix(C,g.mark*.35,.8*smooth(.0065,.002,x)*smooth(-.10,-.12,q.y)*smooth(L-.004,L+.002,q.y)*smooth(.38+M,.44+M,q.z)); if (bare) for (double i:{1.,-1.}) C=mix(C,g.mark*.2,.9*smooth(1.2,.7,std::hypot((x-.060)/.018,(q.y+.045)/.011))*smooth(.36,.42,q.z)*(i>0 ? 1 : 0)); } }
    if (g.guise==Elder && !bare) C=mix(C,V{.50,.49,.47},on ? .55*smooth(.05,.3,q.z) : .22);
    // Under the wrap no coat grows: it would come through the cloth.
    if (body_ && f.hem>0 && P.y>f.hem*H && P.y<f.waist*H && std::fabs(P.x)<.115*H && P.z>-.105*H) { o.rough=std::min(o.rough,.74f); }
    { const double k=std::max({C.x,C.y,C.z}); if (k>.82) C=C*(.82/k); } o.colour=C; return o;
}

} // namespace aiverse::genesis::creature::hominid

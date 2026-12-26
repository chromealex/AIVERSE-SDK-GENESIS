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
using detail::Thin; using detail::Leg; using detail::Chain; using detail::Node; using detail::Flesh;

enum Guise { Man=10, Woman, Elder, Child };
enum Kin { Furred, Crested, Plumed, Upright, Strange };       // Upright: not a beast that rose but one shaped by standing; UprightBody.h

inline double melt(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return std::min(a,b)-h*h*k*.25; }
inline double carve(double a, double b, double k) { return -melt(-a,b,k); }
inline double egg(V p, V c, V r) { const V q=p-c; const double k0=std::sqrt(q.x*q.x/(r.x*r.x)+q.y*q.y/(r.y*r.y)+q.z*q.z/(r.z*r.z)), k1=std::sqrt(q.x*q.x/(r.x*r.x*r.x*r.x)+q.y*q.y/(r.y*r.y*r.y*r.y)+q.z*q.z/(r.z*r.z*r.z*r.z)); return k1<1e-9 ? -std::min({r.x,r.y,r.z}) : k0*(k0-1)/k1; }
inline double rod(V p, V a, V b, double ra, double rb) { const V ab=b-a; const double t=std::clamp(dot(p-a,ab)/std::max(dot(ab,ab),1e-12),0.,1.); return len(p-a-ab*t)-mix(ra,rb,t); }

/// Where an eye sits, on the left side, and where it looks.
struct Gaze { V at, look; };
inline Gaze gaze(const Face& f) { if (f.kin==Upright) return {f.own.eye,unit(f.own.look)}; switch (f.kin) { case Furred: return {{.180*f.broad,.030,.10},unit(V{.30,.02,1})}; case Crested: return {{.150*f.broad,.050,.02},unit(V{.72,.05,1})}; default: return {{.158*f.broad,.020,.10},unit(V{.16,-.02,1})}; } }
/// The mouth's line: its height at a distance ahead, and where it ends. It climbs towards the cheeks, so the face at rest is a friendly one.
inline double mouthAt(const Face& f, double z) { return f.kin==Furred ? -.232+.085*std::pow(std::clamp((.50+.18*f.muzzle-z)/.30,0.,1.),1.6) : -.185+.150*std::pow(std::clamp((.44+.09*f.muzzle-z)/.42,0.,1.),1.15); }
inline double mouthEnd(const Face& f) { return f.kin==Furred ? .235+.12*f.muzzle : .080; }

inline double standing(const Face& f, V p);
/// The middle of a lobe of the skull, x heads out to the side o; from the middle of the head, in heads.
inline V lobeWay(const Stand& u, int o, double x) { return {o*x,.150+u.skew*.26*o*x+(.10+.22*u.lobes)*std::max(0.,x-.18),-.085-.05*u.back-.10*x}; }
/// The head as a distance in shares of its height.
inline double head(const Face& f, V p) {
    if (f.kin==Upright) return standing(f,p);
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
    } else {
        d=egg(p,{0,.050,-.030},{.355*b,.360,.360});
        d=melt(d,egg(q,{.150*b,-.010,.185},{.205,.235,.130}),.060);                          // two saucers of the face, a ridge between them
        d=melt(d,rod(p,{0,.220,.270},{0,.000,.330},.045,.050),.060);
        d=carve(d,egg(q,{.165*b,.010,.400},{.120,.130,.105}),.090);
    }
    if (f.kin!=Plumed) { const double groove=std::max({std::fabs(p.y-mouthAt(f,p.z))-.003,mouthEnd(f)-p.z,-(d+.011)}); d=carve(d,groove,.010); if (f.kin==Furred) d=carve(d,std::max({q.x-.003,-(d+.009),.40+M-p.z,p.y+.10,mouthAt(f,p.z)-p.y}),.010); }
    return d;
}

struct Maker : detail::Maker {
    const Face& f; const double H, s; V mid; struct Side { int arm=-1, elbow=-1, hand=-1, near=-1, far=-1; V sh, el, wr, way, palm; double sign=1; }; Side side[4]; std::vector<int> tails_, wings_; std::vector<V> ways_; std::vector<std::array<int,2>> feet_; int neck_=-1, tool[4]{-1,-1,-1,-1}; double girth;
    explicit Maker(const Genome& q):detail::Maker(q),f(q.face),H(q.trunk),s(q.skull),girth(q.wide) {}
    int neck() const { return neck_; }
    V local(V p) const { return (p-mid)*(1/s); }

    // ---- one that stands as we do: UprightBody.h
    void raise(); void parts(); void fronds(); void tresses(); void lobe(int o); void also(); bool foot_(int c) const { for (const auto& k:feet_) if (k[1]==c) return true; return false; }
    void eyeballs() { const auto z=gaze(f); for (int i:{1,-1}) { double t=0; for (int k=0;k<60;++k) { const double e=creature::hominid::head(f,z.at+z.look*t); if (e>-1e-4) break; t+=std::max(-e*.8,1e-3); } const V p=z.at+z.look*t, look{i*z.look.x,z.look.y,z.look.z}; eyes.push_back({mid+V{i*p.x,p.y,p.z}*s-look*(g.eye*(.46+(f.kin==Upright ? .30*f.own.deep : 0))),g.eye,head}); ways_.push_back(look); }
        if (f.kin==Upright && f.own.eyes>2) for (int i:{1,-1}) { if (f.own.eyes==3 && i<0) break; const V from=f.own.more, way=unit(f.own.wide); double t=0; for (int k=0;k<60;++k) { const double e=creature::hominid::head(f,from+way*t); if (e>-1e-4) break; t+=std::max(-e*.8,1e-3); } const V p=from+way*t, look{i*way.x,way.y,way.z}; const double r=g.eye*f.own.few; eyes.push_back({mid+V{i*p.x,p.y,p.z}*s-look*(r*.46),r,head}); ways_.push_back(look); } }

    // ---- flesh
    void frame() {
        if (f.kin==Upright) { raise(); eyeballs(); hood(tool); return; }
        const bool child=g.guise==Child, woman=g.guise==Woman, old=g.guise==Elder, fur=f.kin==Furred, bare=f.kin==Crested, bird=f.kin==Plumed; const double leg_=g.hip, chin=H-s-f.neck*H, C=(chin-leg_)/.345, h=H*(child ? .94 : 1), B=girth*(fur ? 1.10 : bare ? .92 : 1.06), W=B*(woman ? .92 : 1), stoop_=old ? .018*H : 0;
        const auto y=[&](double t) { return leg_+(t-.520)*C; };
        bone("root",{0,0,0},-1); const int pelvis=bone("pelvis",{0,y(.545),0},0), middle=bone("spine1",{0,y(.615),-.004*H},pelvis), chest=bone("chest",{0,y(.700),-.006*H},middle); spine={pelvis,middle,chest}; trunkBone=middle;
        mid={0,H-s*.5,(fur ? .030 : bare ? .046 : .030)*H+stoop_*1.5}; const int nk=neck_=bone("neck0",{0,y(.838),-.014*H+stoop_*.6},chest); necks.push_back(nk); int up=nk; const V base=body.bones[std::size_t(nk)].at, joint=mid+V{0,-.30,-.13}*s; if (f.neck>.03) { up=bone("neck1",mix(base,joint,.5)-V{0,0,.006*H},nk); necks.push_back(up); } head=bone("head",joint,up);
        body.headAt=mid; body.mouth=mid+V{0,-.2,.45}*s;
        const auto n=[&](double t, double z, double w, double d, int b) { return Node{{0,y(t),z*H},w*h,d*h,b}; }; Chain c; c.spine=true;
        c.nodes={n(.468,-.006,.030,.034,pelvis),n(.486,-.008,.056*B,.050*B,pelvis),n(.530,-.008,.076*B,.062*B,pelvis),n(.580,-.003,.075*B,.062*B,pelvis),n(.630,.002,.072*W,.060*B,middle),n(.685,.003,.076*W,.066*B,middle),n(.735,.002,.082*W,.070*B,chest),n(.780,-.004,.076*W,.062*B,chest),n(.812,-.010,.058*W,.048*B,chest),n(.832,-.013,.042*W,.040*B,chest)};
        const double nw=(fur ? .037 : bare ? .0270 : .0330)*(.7+.3*girth)*h; const V low=base+V{0,.012*H,.002*H}; for (double t:{0.,.30,.65}) c.nodes.push_back({mix(low,joint,t)-V{0,0,.006*H*std::sin(kPi*t)},nw*mix(1.12,.96,t),nw*mix(1.16,1.02,t),t<.4 ? nk : up}); c.nodes.push_back({joint+V{0,s*.05,0},nw*.96,nw*1.02,head}); c.nodes.push_back({mid+V{0,.02,-.08}*s,s*.17,s*.20,head}); c.nodes.push_back({mid+V{0,.22,-.06}*s,s*.12,s*.14,head}); chains.push_back(c);
        const auto lump=[&](V a, V b, double ra, double rb, double join, int bone_) { Chain q; q.bare=true; q.join=join*H; q.nodes={{a,ra*h,ra*h,bone_},{b,rb*h,rb*h,bone_}}; chains.push_back(q); };
        for (int i:{1,-1}) { const double o=i; lump({o*.010*H,y(.850),-.020*H},{o*.066*H*W,y(.803),-.012*H},.020*W,.016*W,.034,chest); lump({o*.006*H,y(.845),-.002*H},{o*.040*H*W,y(.795),.022*H},.015*W,.012*W,.034,chest); }
        // Legs of one who walks on its toes: the knee ahead, the heel high behind.
        const double heel=f.heel, slim=bird ? .72 : bare ? .92 : 1; for (int i:{1,-1}) { const double o=i, L=leg_/.520, t=g.thick/.052, X=.047*H*B; const auto p=[&](double x, double yy, double z) { return V{o*(X+x*H),yy*L,z*H}; }; const std::string k=std::to_string(legs.size());
            const V hip=p(.002,.520,-.002), knee=p(.004,.305,.040), ankle=p(.000,heel,-.050), ball{o*(X+(bird ? .010 : .004)*H),.017*H*f.foot,.018*H}; const int a=bone("femur"+k,hip,pelvis), b=bone("tibia"+k,knee,a), q=bone("cannon"+k,ankle,b), e=bone("toe"+k,ball,q); const auto at=[&](V x, double w, double d, int bone_) { return Node{x,w*h*t,d*h*t,bone_}; };
            Chain c2; c2.join=.030*H; c2.nodes={at(p(.000,.548,-.004),.044,.056,a),at(p(.005,.465,.010),.048,.060,a),at(p(.006,.385,.028),.0385*mix(1,slim,.6),.047*mix(1,slim,.6),a),at(p(.004,.310,.038),.0270*slim,.0315*slim,a),at(mix(knee,ankle,.20),.0255*slim,.0310*slim,b),at(mix(knee,ankle,.45)-V{0,0,.004*H},.0225*slim,.0290*slim,b),at(mix(knee,ankle,.78),.0148*slim,.0185*slim,b),at(ankle,.0138*slim,.0172*slim,q),at(mix(ankle,ball,.40),.0128*slim,.0140*slim,q),at(mix(ankle,ball,.78),.0148*slim,.0135*slim,q),{ball,.0205*h*f.foot,.0135*h*f.foot,q},{ball+V{0,-.004*H,.014*H},.0190*h*f.foot,.0100*h*f.foot,e}};
            chains.push_back(c2); Leg l; l.a=a; l.b=b; l.c=q; l.foot=e; l.phase=i>0 ? 0 : .5; l.thick=g.thick; legs.push_back(l); }
        // Arms: a little away from the body, the palm to the thigh.
        for (int i:{0,1}) { Side& m=side[i]; const double o=m.sign=i ? -1 : 1, A=g.arm, t=(fur ? 1.06 : .92)*mix(1,W,.6); m.sh={o*(.086*H*W+.004*H),y(.795),-.010*H}; m.el=m.sh+unit(V{o*.20,-1,-.08})*(A*.43); m.wr=m.el+unit(V{o*.10,-1,.22})*(A*.37); m.way=unit(V{o*.03,-1,.10}); m.palm=unit(V{-o,0,.10}); const V end=m.wr+m.way*(A*.100); const std::string k=std::string("0")+(i ? "r" : "l");
            const int a=m.arm=bone("arm"+k+"0",m.sh,chest), b=m.elbow=bone("arm"+k+"1",m.el,a), w=m.hand=bone("arm"+k+"2",m.wr,b); arms.push_back({a,b,w}); const double n1=A*(bird ? .180 : .150);
            m.near=bone("grip"+k+"0",end,w); m.far=bone("grip"+k+"1",end+m.way*(n1*.42),m.near); hands.push_back({end,m.way,m.palm,n1,w});
            Chain c2; c2.join=.030*H; const double hx=f.hand; c2.nodes={{m.sh+V{-o*.020*H,.002*H,0},.026*h*t,.030*h*t,chest},{m.sh+V{o*.002*H,-.012*H,0},.0290*h*t,.0325*h*t,a},{mix(m.sh,m.el,.42),.0225*h*t,.0260*h*t,a},{mix(m.sh,m.el,.86),.0170*h*t,.0195*h*t,a},{mix(m.el,m.wr,.08),.0180*h*t,.0200*h*t,b},{mix(m.el,m.wr,.32),.0190*h*t,.0220*h*t,b},{mix(m.el,m.wr,.74),.0145*h*t,.0165*h*t,b},{m.wr,.0118*h*hx,.0160*h*hx,w},{mix(m.wr,end,.55),.0128*h*hx,.0220*h*hx,w},{end,.0100*h*hx,.0225*h*hx,w}}; chains.push_back(c2); }
        // A tail, but for the plumed, who have a fan of feathers.
        if (!bird) { const double T=f.tail*H, r=(fur ? 1. : 1.05)*B; std::vector<V> way; const V from{0,y(.520),-.046*H}; if (fur) way={{0,0,0},{0,-.13,-.12},{0,-.34,-.24},{0,-.52,-.38},{0,-.58,-.58},{0,-.50,-.78},{0,-.38,-.92}}; else way={{0,0,0},{0,-.17,-.13},{0,-.38,-.24},{0,-.56,-.38},{0,-.67,-.56},{0,-.71,-.75},{0,-.70,-.93}}; static constexpr double brush[]{.020,.021,.030,.040,.043,.032,.008}, whip[]{.046,.038,.030,.0225,.016,.010,.004}; Chain q; q.join=.030*H; int last=pelvis;
            for (std::size_t i=0;i<way.size();++i) { const V at=from+way[i]*T; if (i && i+1<way.size()) { last=bone("tail"+std::to_string(tails_.size()),from+way[i-1]*T,last); tails_.push_back(last); } const double w=(fur ? brush[i] : whip[i])*r*h; q.nodes.push_back({at,w,w,last}); } chains.push_back(q); }
        eyeballs();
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
        t.long_=.36*H+s*3.0; t.round=s*(f.kin==Upright ? 4.3+.2*f.own.fangs : 3.6); return t;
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
        const int chest=spine[2];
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
    void show(Clip& c, int which) const { c.size.assign(body.bones.size(),1); for (int i=0;i<4;++i) c.size[std::size_t(tool[i])]=i==which ? 1 : .001; }
    /// Both feet where they stand, for clips that do not walk. wide, ahead: how far the left one stands out and before the right one, in metres.
    void stand(Clip& c, double wide=0, double ahead=0) const { for (int k=0;k<kKeys;++k) for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,F+V{o*wide,0,o*ahead},0,{o*.12,0,1}); } }

    /// The tail sways by itself in every clip; up: how far it is lifted out of the way, of who sits.
    void wag(Clip& c, double amp, double up=0) const { for (std::size_t i=0;i<tails_.size();++i) { sway(c,tails_[i],{0,1,0},amp,double(i)*.8); if (up!=0) put(c,tails_[i],{1,0,0},i ? up*.30 : up); } }
    void stride(const char* name, bool load) {
        const double duty=.60, reach=g.hip*.60, seconds=g.hip*.60/duty/g.speed; Clip c=clip(name,seconds); const double sink=g.hip*(load ? .030 : .022), bob=g.hip*.020;
        for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys; c.root[std::size_t(k)]={g.wide*0+.010*H*std::sin(2*kPi*t),-sink-bob*std::cos(4*kPi*t),0};
            for (const auto& l:legs) { const double p=std::fmod(t+l.phase+2,1.), q=p<duty ? p/duty : (p-duty)/(1-duty); const bool down=p<duty; const double z=(down ? .5-q : -.5+q*q*(3-2*q))*reach, lift=down ? 0 : std::sin(kPi*q)*g.hip*.055, roll=down ? -.16*smooth(.14,.0,q)+.62*std::pow(smooth(.55,1.,q),1.3) : .62*(1-smooth(.0,.45,q))-.16*smooth(.6,1.,q); foot(c,k,l,at(l.foot)+V{0,lift+std::max(0.,-roll)*0,z},roll,{0,0,1}); }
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
        for (int l=whole ? 0 : kCopies-1;l<kCopies;++l) { std::vector<Sheet> all; { const double more=f.kin==Upright && !l && detail_>1 ? 1.45 : 1; all.push_back(trunk(rows[l][0],int(rows[l][1]*more),int(rows[l][2]*more/2)*2)); } for (std::size_t c=1;c<chains.size();++c) if (!chains[c].bare && !foot_(int(c))) all.push_back(wrap(int(c),limb[l][0],limb[l][1])); weld(all); for (const auto& k:feet_) { all.push_back(wrap(k[1],std::max(6,limb[l][0]/2),limb[l][1])); detail::Weld::whole(all.back()); }
            for (const auto& t:thin) { if (l==3 && (t.kind==210 || t.kind==232 || t.kind==233)) continue; if (l>=2 && t.kind==210) continue; const int R=int(t.rows.size()), C=int(t.rows[0].size())-1; all.push_back(plain(t,l==0 ? R : std::max(3,int(R*fine[l])),l==0 ? C : std::max(4,int((t.kind==210 ? std::min(C,24) : C)*fine[l])/2*2))); if (t.kind==210) { all.back().long_*=2.2; all.back().round*=2.2; } if (t.kind==248) { all.back().long_*=1.35; all.back().round*=1.7; } all.back().limb=t.kind; if (t.kind==210) for (auto& p:all.back().points) { p.n=unit(mix(flesh.slope(p.p,s*.01),p.n,smooth(.14,.34,p.u))); const double open=scale()*.22; p.open=float(std::clamp(.5+.5*std::min(flesh.at(p.p+p.n*open)/open,flesh.at(p.p+p.n*open*.4)/(open*.4)),f.kin==Upright ? .78 : .25,1.)); } if (t.kind!=210) detail::Weld::whole(all.back()); }
            if (l<3) for (const auto& e:eyes) all.push_back(ball(e,l==0 ? 20 : l==1 ? 12 : 8,l==0 ? 1 : 2)); body.copies.push_back(std::move(all)); }
        stride("Walk",false); rest(); work(); stride("Carry",true); dig(); build(); sit(); talk(); also();
        body.length=.30*H; body.tall=H; body.wide=.5*H; body.speed=g.speed; body.size=scale(); body.eye=g.eye; body.genome=g; return body;
    }
};

/// The skin at a place of the body at rest: coat, bare skin or plumage with the marks of the kind. big, mid, fine: noise of three sizes.
struct Dot { V colour; float rough=.5f, high=0, open=1; double glow=0; };
inline Dot tan(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine);
inline Dot stain(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine);
inline Dot dye(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    if (b.genome.face.kin==Upright) return tan(b,P,N,s,u,v,big,mid,fine); if (b.genome.face.kin==Strange) return stain(b,P,N,s,u,v,big,mid,fine);
    const Genome& g=b.genome; const Face& f=g.face; const double S=g.skull, H=g.trunk; const V q=(P-b.headAt)*(1/S); const double x=std::fabs(q.x), M=.18*f.muzzle; Dot o; const bool body_=s.limb<200, on=s.limb<0 && q.y>-.50 && dot(q,q)<1.1, limb=s.limb>0 && body_; const bool fur=f.kin==Furred, bare=f.kin==Crested, bird=f.kin==Plumed;
    double eye=9; for (const V& y:b.eyes) eye=std::min(eye,len(P-y)/g.eye); const auto bell=[](double d, double w) { return std::exp(-d*d/(w*w)); };
    const float grain=detail::flat(float(v*s.round/H*520),float(u*s.long_/H*70),7u), grain2=detail::flat(float(v*s.round/H*150),float(u*s.long_/H*26),9u);
    // Ahead and below it is pale.
    const double pale=on ? 0 : smooth(-.05,.75,N.z)*(s.limb<0 ? 1 : 0)+(limb ? .35*smooth(.2,-.7,N.y) : 0); V C=mix(g.base,g.belly,std::clamp(pale+.10*mid,0.,1.)*(bird ? .6 : .85)); C=C*(1+.12*big+.06*mid);
    const auto line=[&](double y0, double width) { return smooth(width+.003,width-.001,std::fabs(q.y-y0)); };
    if (s.limb==210) { C=mix(bird ? g.belly : g.base,g.mark,fur ? .30 : bird ? .10 : .15); C=mix(C,g.mark*.45,smooth(fur ? .30 : .55,.85,u)); C=C*(1+.10*grain); o.high=grain*.6f*float(1-u); o.rough=float(mix(.72,.34,smooth(.6,.95,u))); o.colour=C; return o; }
    if (s.limb==230 || s.limb==232) { const bool foot=s.limb==232; C=fur ? mix(g.mark,g.base,foot ? .35 : .15) : bird ? f.horn : mix(g.base,g.mark,.35); const double ring=bell(u-.46,.03)+bell(u-.70,.03); C=C*(1-.18*ring+.08*fine); if (!fur && !bird) C=mix(C,g.accent,.25*smooth(.5,.8,u)); const double claw=smooth(.83,.87,u); C=mix(C,V{.035,.028,.024},claw); o.rough=float(mix(fur ? .72 : .52,.28,claw)); o.high=float(-1.6*ring+(bird ? 1.4*std::sin(u*70) : 0)); o.colour=C; return o; }
    if (s.limb==233) { C=mix(f.horn*.75,f.horn*.28,smooth(.25,.95,u)); o.rough=.30f; o.high=grain*.4f; o.colour=C; return o; }
    if (s.limb==240) { const double in=smooth(-.05,.45,N.z), rim=smooth(.80,1.,u); C=mix(g.base,mix(f.blood,g.belly,.45),.85*in); C=mix(C,g.mark,.85*smooth(.72,.94,u+.05*fine)*(1-.4*in)); C=C*(1+.16*grain*(1-.5*in)); o.rough=in>.4 && rim<.5 ? .62f : .86f; o.high=grain*1.6f; o.open=float(1-.45*in*smooth(.6,.05,u)); o.colour=C; return o; }
    if (s.limb==241) { C=mix(g.base,g.accent,smooth(.10,.62,u)); C=mix(C,g.mark,.75*smooth(.30,.55,std::sin(u*26+1.2*mid))*smooth(.15,.3,u)*(1-smooth(.80,.95,u))*.6); C=C*(1+.10*fine); o.rough=.42f; o.high=fine*1.2f; o.colour=C; return o; }
    if (s.limb==242) { const double c=std::fabs(std::fmod(v*2+.5,1.)-.5)*2, bar=std::sin(u*17+.8*big); C=mix(g.base,g.belly,.45*smooth(.1,.0,u)); C=mix(C,g.mark,.78*smooth(.25,.55,bar)); C=mix(C,g.accent,.80*smooth(.80,.88,u)); C=mix(C,g.belly,.55*smooth(.96,1.,c)); const float barb=detail::flat(float((v*2-1)*6),float(u*150+c*22),5u); C=C*(1+.16*barb); o.rough=.70f; o.high=barb*1.3f; o.colour=C; return o; }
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

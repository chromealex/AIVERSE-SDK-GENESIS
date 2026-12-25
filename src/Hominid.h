#pragma once
// GENESIS, a body like ours: upright on two legs, with hands that are free, a large head and a bare face. What gives it to a planet is People.h.
//
// It is made by the same means as every other creature (Creature.h): cones melted into one flesh, sheets of skin laid on it, bones, clips. Its own are the head,
// which is carved as one shape in shares of its height, the hands, the hair, the clothes and the tools, and the clips of work.
// The origin of the head's axes lies between chin and crown: x to the left, y up, z ahead, the eyes at y=0.
// Included by Creature.h.

namespace aiverse::genesis::creature::hominid {
using detail::Thin; using detail::Leg; using detail::Chain; using detail::Node; using detail::Flesh;

enum Guise { Man=10, Woman, Elder, Child };
enum Hair { Cropped, Mane, Knot, Braids, Crest };

inline double melt(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return std::min(a,b)-h*h*k*.25; }
inline double carve(double a, double b, double k) { return -melt(-a,b,k); }
inline double egg(V p, V c, V r) { const V q=p-c; const double k0=std::sqrt(q.x*q.x/(r.x*r.x)+q.y*q.y/(r.y*r.y)+q.z*q.z/(r.z*r.z)), k1=std::sqrt(q.x*q.x/(r.x*r.x*r.x*r.x)+q.y*q.y/(r.y*r.y*r.y*r.y)+q.z*q.z/(r.z*r.z*r.z*r.z)); return k1<1e-9 ? -std::min({r.x,r.y,r.z}) : k0*(k0-1)/k1; }
inline double rod(V p, V a, V b, double ra, double rb) { const V ab=b-a; const double t=std::clamp(dot(p-a,ab)/std::max(dot(ab,ab),1e-12),0.,1.); return len(p-a-ab*t)-mix(ra,rb,t); }

/// Where hair grows on the head: 0 on the face, 1 on the scalp. q: in shares of the head.
inline double scalp(const Face& f, V q) {
    const double a=std::fabs(std::atan2(q.x,q.z+.08))/kPi, line=a<.42 ? mix(.315+.02*f.crown,.13,smooth(.16,.40,a)) : a<.56 ? mix(.13,.10,smooth(.42,.56,a)) : mix(.10,-.27,smooth(.56,.72,a));
    double on=smooth(-.022,.022,q.y-line-.012*std::sin(a*55)); if (f.hair==Crest) on*=smooth(.17,.10,std::fabs(q.x)); return on; }
/// The mouth's line, y at a distance from the middle.
inline double mouthLine(const Face& f, double x) { return -.314-.010*f.lips+.16*x*x; }

/// The head as a distance in shares of its height.
inline double head(const Face& f, V p) {
    const double x=std::fabs(p.x); const V q{x,p.y,p.z}; const double m=f.muzzle;
    double d=egg(p,{0,.135,-.045},{.330*f.broad,.365,.425});                                                  // the skull
    d=melt(d,egg(p,{0,-.12,.130},{.270*f.broad,.33,.255}),.14);                                                // the face
    d=melt(d,rod(q,{.205*f.broad,-.17,.02},{.055*f.jaw,-.415,.250+m*.4},.080*f.jaw,.066*f.jaw),.13);          // the jaw
    d=melt(d,egg(q,{.024*f.jaw,-.432,.300+m*.35},{.062*f.jaw,.056,.062}),.07);                                 // the chin
    d=melt(d,egg(q,{.195*f.broad,-.080,.235},{.075,.042*f.cheek,.080}),.10); d=melt(d,egg(q,{.150*f.broad,-.215,.205},{.090,.110,.110}),.10);                                   // cheekbones
    d=melt(d,rod(q,{.030,.088,.352+.03*f.brow},{.215*f.broad,.080,.250},.030+.022*f.brow,.026+.010*f.brow),.075);  // the brow
    d=carve(d,egg(q,{.140,.000,.428},{.090,.056,.080}),.060);                                                  // hollows of the eyes
    d=melt(d,egg(p,{0,-.295,.292+m},{.125+.02*f.jaw,.105,.085+m*.5}),.10);                                     // what carries the lips
    const double L=f.nose, w=f.nostril;                                                                        // the nose: bridge, tip, wings
    d=melt(d,rod(p,{0,.050,.345},{0,-.150-.012*L,.376+.046*L+m*.55},.026+.004*w,.036+.006*w),.050);
    d=melt(d,egg(q,{0,-.168-.010*L,.388+.050*L+m*.6},{.038*w,.036,.040}),.030); d=melt(d,egg(p,{0,-.165,.350+m*.6},{.050*w,.062,.055}),.030); d=melt(d,egg(q,{.046*w,-.186,.372+.016*L+m*.6},{.026*w,.026,.036}),.024);
    d=melt(d,rod(p,{0,-.176-.010*L,.384+.044*L+m*.6},{0,-.240,.345+m},.022*w,.026*w),.026); d=melt(d,rod(q,{.044*w,-.194,.364+.016*L+m*.6},{.046*w,-.222,.335+m},.017*w,.016*w),.020);      // its underside slopes back to the lip
    d=carve(d,egg(q,{.024*w,-.224,.392+.022*L+m*.7},{.011*w,.012,.013}),.010);
    d=carve(d,egg(p,{0,-.245,.402+m},{.012,.030,.016}),.018);                                                  // the groove under it
    { const double l=mouthLine(f,x), k=f.lips*.85, front=.362+m-1.05*x*x*(1+m*3); const double wide=.112; const double in=smooth(wide+.010,wide-.045,x);      // lips
      if (in>0) { d=melt(d,egg({x,p.y,p.z},{x,l+.022*k-.006*std::exp(-x*x/.0006),front},{1,.019*k*in+.002,.019*k*in+.002}),.018); d=melt(d,egg({x,p.y,p.z},{x,l-.024*k,front-.006},{1,.023*k*in+.002,.021*k*in+.002}),.018); }
      d=carve(d,egg({x,p.y,p.z},{x,l,front+.020},{1,.0045,.014*smooth(wide+.012,wide-.02,x)+.001}),.008); }
    if (f.ridge>0) d=melt(d,rod(p,{0,.13,.36},{0,.47,.10},.012+.020*f.ridge,.012+.026*f.ridge),.05);            // a ridge over the crown, as their hunting forebears had
    if (const double h=f.thick;h>0) d-=h*scalp(f,p)*(f.hair==Crest ? 1.9 : 1)*(.55+.45*smooth(-.1,.4,p.y));
    return d;
}

struct Maker : detail::Maker {
    const Face& f; const double H, s; V mid; struct Side { int arm=-1, elbow=-1, hand=-1, near=-1, far=-1; V sh, el, wr, way, palm; double sign=1; }; Side side[2]; std::vector<std::array<int,2>> feet_; int neck_=-1, tool[4]{-1,-1,-1,-1}; double girth;
    explicit Maker(const Genome& q):detail::Maker(q),f(q.face),H(q.trunk),s(q.skull),girth(q.wide) {}
    bool foot_(int c) const { for (const auto& k:feet_) if (k[1]==c) return true; return false; }
    int neck() const { return neck_; }
    V local(V p) const { return (p-mid)*(1/s); }

    // ---- flesh
    void frame() {
        const bool child=g.guise==Child, woman=g.guise==Woman, old=g.guise==Elder; const double B=girth, leg_=g.hip, chin=H-s, C=(chin-leg_)/.345;      // C: the trunk between hips and chin, in the lengths of a grown body
        const auto y=[&](double t) { return leg_+(t-.520)*C; }; const double h=H*(child ? .94 : 1), W=B*(woman ? .93 : child ? 1 : 1.09), hips=B*(woman ? 1.08 : .97), waist=B*(woman ? .92 : child ? 1.08 : 1), stoop_=old ? .020*H : 0;
        bone("root",{0,0,0},-1); const int pelvis=bone("pelvis",{0,y(.545),0},0), middle=bone("spine1",{0,y(.615),-.004*H},pelvis), chest=bone("chest",{0,y(.700),-.006*H},middle); spine={pelvis,middle,chest}; trunkBone=middle;
        const int nk=neck_=bone("neck0",{0,y(.838),-.014*H+stoop_*.6},chest); necks.push_back(nk); const V joint{0,chin+s*.20,-.002*H+stoop_}; head=bone("head",joint,nk);
        mid={0,chin+s*.5,.012*H+stoop_*1.35}; body.headAt=mid; body.mouth=mid+V{0,mouthLine(f,0),.37+f.muzzle}*s;
        const auto n=[&](double t, double z, double w, double d, int b) { return Node{{0,y(t),z*H},w*h,d*h,b}; }; Chain c; c.spine=true;
        c.nodes={n(.462,-.004,.030,.034,pelvis),n(.480,-.006,.068*hips,.054*B,pelvis),n(.520,-.008,.091*hips,.063*B,pelvis),n(.565,-.004,.086*hips,.056*waist,pelvis),n(.612,.000,.073*waist,.050*waist,middle),n(.660,.001,.079*W,.056*W,middle),n(.715,-.001,.094*W,.063*W,chest),n(.765,-.007,.100*W,.060*W,chest),n(.803,-.013,.082*W,.046*W,chest),n(.828,-.016,.052*W,.037*W,chest)};
        const double nw=.0305*(.75+.25*B)*h*(woman ? .9 : child ? .95 : 1.14); c.nodes.push_back({{0,mix(y(.838),chin,.35),-.011*H+stoop_*.6},nw,nw*1.10,nk}); c.nodes.push_back({{0,chin+s*.10,-.004*H+stoop_},nw*.98,nw*1.08,nk}); c.nodes.push_back({mid+V{0,-s*.12,-s*.10},s*.18,s*.20,head}); c.nodes.push_back({mid+V{0,s*.20,-s*.06},s*.22,s*.28,head}); c.nodes.push_back({mid+V{0,s*.34,-s*.06},s*.12,s*.14,head}); chains.push_back(c);
        const auto lump=[&](V a, V b, double ra, double rb, double join, int bone_) { Chain q; q.bare=true; q.join=join*H; q.nodes={{a,ra*h,ra*h,bone_},{b,rb*h,rb*h,bone_}}; chains.push_back(q); };
        for (int i:{1,-1}) { const double o=i; 
            lump({o*.045*H*hips,y(.500),-.038*H},{o*.050*H*hips,y(.525),-.030*H},.040*B,.034*B,.045,pelvis);                                     // seat
            if (woman) lump({o*.041*H,y(.722),.040*H},{o*.043*H,y(.712),.052*H*B},.026*B,.020*B,.022,chest); else if (!child) lump({o*.030*H,y(.738),.030*H},{o*.066*H*W,y(.752),.024*H},.030*W,.026*W,.030,chest);
            lump({o*.040*H,y(.770),-.040*H},{o*.058*H,y(.715),-.036*H},.026*W,.018*W,.040,chest);                                             // shoulder blades
            lump({o*.010*H,y(.852),-.020*H},{o*.074*H*W,y(.809),-.013*H},(woman || child ? .017 : .022)*W,(woman || child ? .013 : .017)*W,.030,chest); lump({o*.006*H,y(.850),-.002*H},{o*.050*H*W,y(.806),.018*H},.014*W,.009*W,.030,chest); }
        // Legs: the calf swells behind the shin, the heel is a ball of its own.
        for (int i:{1,-1}) { const double o=i, L=leg_/.520, t=g.thick/.052, X=.050*H*mix(1,hips,.8); const auto p=[&](double x, double yy, double z) { return V{o*(X+x*H),yy*L,z*H}; }; const std::string k=std::to_string(legs.size());
            const V hip=p(.002,.520,-.002), knee=p(.001,.283,.010), ankle=p(-.004,.046,-.010), ball{o*(X+.004*H),.016*H*f.foot,.062*H*f.foot}; const int a=bone("femur"+k,hip,pelvis), b=bone("tibia"+k,knee,a), q=bone("cannon"+k,ankle,b), e=bone("toe"+k,ball,q);
            Chain c2; c2.join=.030*H; const double F=f.foot; c2.nodes={{p(.000,.545,-.004),.046*h*t,.056*h*t,a},{p(.004,.465,.001),.049*h*t,.056*h*t,a},{p(.004,.380,.008),.041*h*t,.047*h*t,a},{p(.002,.305,.011),.0305*h*t,.034*h*t,a},{p(.001,.268,.008),.028*h*t,.031*h*t,b},{p(.003,.205,-.006),.0295*h*t,.036*h*t,b},{p(.000,.135,-.007),.0215*h*t,.026*h*t,b},{p(-.003,.075,-.010),.0155*h,.0185*h,b},{p(-.004,.048,-.010),.0160*h,.0195*h,q},{p(-.004,.030,-.006),.0150*h,.0190*h,q}};
            chains.push_back(c2); Chain c3; c3.join=.016*H; const double x0=ankle.x; c3.nodes={{{x0,.0165*H,-.034*H*F},.0120*h*F,.0120*h,q},{{x0,.0185*H,-.022*H*F},.0165*h*F,.0165*h,q},{{x0+o*.001*H,.0230*H,.000},.0175*h*F,.0215*h,q},{{x0+o*.003*H,.0225*H,.022*H*F},.0185*h*F,.0205*h,q},{{ball.x,.0165*H,.046*H*F},.0220*h*F,.0150*h,q},{{ball.x,.0120*H,.068*H*F},.0235*h*F,.0108*h,e},{{ball.x,.0100*H,.074*H*F},.0215*h*F,.0088*h,e}}; feet_.push_back({int(chains.size())-1,int(chains.size())}); chains.push_back(c3); Leg l; l.a=a; l.b=b; l.c=q; l.foot=e; l.phase=i>0 ? 0 : .5; l.thick=g.thick; legs.push_back(l); }
        // Arms: a little away from the body, the palm to the thigh.
        for (int i:{0,1}) { Side& m=side[i]; const double o=m.sign=i ? -1 : 1, A=g.arm, t=W; m.sh={o*(.099*H*W+.004*H),y(.806),-.012*H}; m.el=m.sh+unit(V{o*.20,-1,-.03})*(A*.44); m.wr=m.el+unit(V{o*.13,-1,.16})*(A*.36); m.way=unit(V{o*.03,-1,.10}); m.palm=unit(V{-o,0,.10}); const V end=m.wr+m.way*(A*.105); const std::string k=std::string("0")+(i ? "r" : "l");
            const int a=m.arm=bone("arm"+k+"0",m.sh,chest), b=m.elbow=bone("arm"+k+"1",m.el,a), w=m.hand=bone("arm"+k+"2",m.wr,b); arms.push_back({a,b,w}); const double n1=A*.168/std::max(1.,f.fingers>4 ? 1. : .96);
            m.near=bone("grip"+k+"0",end,w); m.far=bone("grip"+k+"1",end+m.way*(n1*.42),m.near); hands.push_back({end,m.way,m.palm,n1,w});
            Chain c2; c2.join=.030*H; const double hx=f.hand; c2.nodes={{m.sh+V{-o*.020*H,.004*H,0},.026*h*t,.028*h*t,chest},{m.sh+V{o*.004*H,-.012*H,0},.0300*h*t,.0325*h*t,a},{mix(m.sh,m.el,.42),.0240*h*t,.0270*h*t,a},{mix(m.sh,m.el,.86),.0185*h*t,.0205*h*t,a},{mix(m.el,m.wr,.08),.0195*h*t,.0210*h*t,b},{mix(m.el,m.wr,.30),.0200*h*t,.0230*h*t,b},{mix(m.el,m.wr,.72),.0145*h*t,.0165*h*t,b},{m.wr,.0112*h*hx,.0158*h*hx,w},{mix(m.wr,end,.55),.0118*h*hx,.0225*h*hx,w},{end,.0092*h*hx,.0235*h*hx,w}}; chains.push_back(c2); }
        for (int i:{1,-1}) { double z=.20; for (int k=0;k<60;++k) { const double e=creature::hominid::head(f,{.140,.004,z}); if (e>-1e-4) break; z+=std::max(-e*.8,1e-3); } eyes.push_back({mid+V{i*.140,.004,z}*s-V{0,0,g.eye*.44},g.eye,head}); }
        hood(tool);
    }
    void hood(int* t) { const V r=side[1].wr+side[1].way*(g.arm*.09), l=side[0].wr+side[0].way*(g.arm*.09); t[0]=bone("tool_dig",r,side[1].hand); t[1]=bone("tool_hit",r,side[1].hand); t[2]=bone("tool_load",{0,body.bones[std::size_t(spine[2])].at.y,.18*H},spine[2]); t[3]=bone("tool_work",l,side[0].hand); }

    // ---- skin of the trunk with the head on it: level rings, closer together on the face, their seam behind
    Sheet trunk(int low, int high, int cols) {
        const int rows=low+high; Sheet t; t.rows=rows; t.cols=cols+1; t.limb=-1; t.points.resize(std::size_t(rows*(cols+1))); own_.assign(t.points.size(),{}); raw_.resize(chains.size()); const double fine=scale()*2e-3; const Flesh& own=part(0);
        const double y0=body.bones[1].at.y-.075*H, chin=mid.y-s*.5, y1=chin-s*.10, y2=mid.y+s*.14; const auto axis=[&](double y) { const double k=smooth(y1-.05*H,chin+.12*s,y); return V{0,y,mix(-.008*H,mid.z-s*.06,k)}; };
        const double slope_=mix(body.bones[std::size_t(spine[2])].at.y,body.bones[std::size_t(neck_)].at.y,1.0); const int cap=std::max(1,low/8), dome=std::max(2,high/4);
        const auto ray=[&](V c, V d) { double r=0; for (int i=0;i<70;++i) { const double e=own.at(c+d*r); if (e>-fine*.05) break; r+=std::max(-e*.85,fine*.05); } return c+d*r; };
        for (int i=0;i<rows;++i) { V c; double up=0, under=0; if (i<cap) { c=axis(y0+.030*H); up=-kPi/2*(1-double(i)/cap); } else if (i<low) c=axis(mix(y0+.030*H,y1,double(i-cap)/(low-cap))); else if (i<rows-dome) { const double q=double(i-low)/(rows-dome-low), all=y2-y1; c=axis(y1+all*(q+.30*std::sin(2*kPi*q)/(2*kPi))); under=.30*std::exp(-std::pow((c.y-(mid.y-.215*s))/(.055*s),2.))+.55*std::exp(-std::pow((c.y-(mid.y-.52*s))/(.07*s),2.)); } else { c=axis(y2); up=kPi/2*double(i-(rows-dome))/(dome-1); }
            const double face=smooth(y1-.04*H,chin+.05*s,c.y), dense=mix(.12,.62,face);
            for (int j=0;j<=cols;++j) { const std::size_t at=std::size_t(i*(cols+1)+j); Point& o=t.points[at]; if (j==cols) { o=t.points[std::size_t(i*(cols+1))]; o.v=1; own_[at]=own_[std::size_t(i*(cols+1))]; continue; }
                const double q=2*kPi*j/cols, a=kPi+q+dense*std::sin(q); V d{-std::sin(a)*std::cos(up),std::sin(up),std::cos(a)*std::cos(up)}; V from=c; { const double k=.85*smooth(.55,-.05,d.z)*std::exp(-std::pow((c.y-slope_)/(.040*H),2.)); if (k>.01) { d=unit(d+V{0,k,0}); from.y-=k*.050*H; } } if (under>0 && d.z>0) { const double k=under*std::pow(d.z,c.y<mid.y-.4*s ? 1.5 : 6.); d=unit(d+V{0,k,0}); from.y-=k*(c.y<mid.y-.4*s ? .36 : .43)*s; } V x=ray(from,d); own_[at]=x; if (i<low) lay(flesh,x,fine,6); skin(o,x,fine,0,1); o.u=float(i)/float(rows-1); o.v=float(j)/float(cols); } }
        t.long_=.36*H+s*2.6; t.round=s*3.4; return t;
    }

    // ---- hands, feet, ears, hair
    /// A finger or a toe: a tube whose rows hang on the bones given, one after the other; its nail is painted.
    void digit(V at, V way, V bend, double L, double r, std::vector<int> own, int kind) {
        Thin t; t.what=0; t.kind=kind; way=unit(way); V p=at-way*(r*1.4); const double all=L+r*1.4; const int n=12;
        for (int i=0;i<=n;++i) { const double q=double(i)/n, knuckle=.10*std::exp(-std::pow((q-.46)/.07,2.))+.06*std::exp(-std::pow((q-.74)/.06,2.)), k=r*(1.04-.14*q+knuckle)*std::sqrt(std::max(.01,1-std::pow(q,10.))); const V x=unit(cross(way,std::fabs(way.z)<.9 ? V{0,0,1} : V{0,1,0})), y=cross(x,way); std::vector<V> o; for (int j=0;j<=10;++j) { const double a=-2*kPi*j/10; o.push_back(p+x*(std::cos(a)*k)+y*(std::sin(a)*k)); } t.rows.push_back(o);
            if (own.size()<2) t.weights.push_back({{own[0],1.}}); else { const double w=q*3.05; const int a=q<.10 ? 0 : w<1.4 ? 1 : 2, b=std::min(a+1,2); const double m=a==0 ? smooth(.0,.10,q) : a==1 ? smooth(1.1,1.4,w) : 0; if (a==b || m<=0) t.weights.push_back({{own[std::size_t(a)],1.}}); else t.weights.push_back({{own[std::size_t(a)],1-m},{own[std::size_t(b)],m}}); }
            p=p+way*(all/n); way=unit(way+bend*(1./n)); }
        thin.push_back(std::move(t)); }
    void limbs() {
        for (int i:{0,1}) { const Side& m=side[i]; const auto& h=hands[std::size_t(i)]; const V across=unit(cross(m.way,m.palm))*(m.sign); const int n=f.fingers-1; const double wide=.0205*H*f.hand*(g.guise==Child ? .94 : 1), r=wide/n*1.08;      // the first finger is the one ahead
            const V ahead=across.z>0 ? across : across*-1; for (int k=0;k<n;++k) { const double q=n>1 ? 1-2.*k/(n-1) : 0, long_=h.size*(1-.13*std::pow(q-.12,2.)*2.2-(k==n-1 ? .10 : 0)); digit(h.at+ahead*(q*(wide-r*.2))-m.way*(h.size*.07*q*q),m.way+ahead*(q*.012),m.palm*.42,long_,r*.92,{m.hand,m.near,m.far},230); }
            digit(m.wr+m.way*(g.arm*.040)+ahead*(wide*.62)+m.palm*(.004*H),m.way*.78+ahead*.62+m.palm*.30,m.way*.42,h.size*.80,r*1.06,{m.hand},231); }
        for (const auto& l:legs) { const V b=body.bones[std::size_t(l.foot)].at; const double o=b.x>0 ? 1 : -1, F=f.foot, wide=.0205*H*F; const int n=std::min(5,f.fingers); for (int k=0;k<n;++k) { const double q=2.*k/(n-1)-1, big=k==0 ? 1.45 : 1-.06*k, r=wide/n*.86*(k==0 ? 1.35 : .95); digit({b.x+o*q*(wide-r*.6),r*1.05,b.z+(.016-.0045*(q+1)*(q+1))*H*F},{o*q*.06,-.02,1},{0,-.10,0},.026*H*F*(big>1.2 ? 1.15 : big),r,{l.foot},232); } }
        for (int o:{1,-1}) ear(o); strands();
    }
    /// An ear stands off the head, hollow in front; the further its forebears heard, the longer and more pointed it is.
    void ear(int o) {
        const double E=g.ears; const V p=mid+V{o*(.318*f.broad),-.075,-.055}*s; const int e=bone(o>0 ? "ear_l" : "ear_r",mid+V{o*.31,-.02,-.05}*s,head); ears.push_back(e);
        Thin t; t.what=0; t.kind=240; V way=unit(V{o*(.16+.50*f.point),1,-.20-.35*f.point}); const V out=unit(V{o*.62,.02,.42-.2}); V m=p; const int n=14;
        for (int i=0;i<=n;++i) { const double q=double(i)/n, w=E*mix(.29,.21,f.point)*std::pow(std::sin(kPi*std::pow(std::min(.985,.07+q*mix(.93,.925,f.point)),mix(1.05,.72,f.point))),mix(.62,.86,f.point))+.0008; const V front=unit(V{o*.30,.0,1}-way*dot(V{o*.30,.0,1},way)), side_=unit(cross(way,front)*double(o)); (void)out; std::vector<V> r; const int k=9;
            for (int j=0;j<=2*k;++j) { const double b=2*kPi*j/(2*k), x=std::cos(b), z=std::sin(b), rim=std::exp(-std::pow((std::fabs(x)-.86)/.16,2.)), cup=w*(.30*x*x-.12)+(z>0 ? w*.16*rim : 0); r.push_back(m+front*(x*w)+side_*(-cup*-1.*1.0+(z>0 ? .05 : -.07)*w*std::fabs(z)*1.6+w*.20)); } t.rows.push_back(r); t.weights.push_back({{e,1.}}); m=m+way*(E/n); way=unit(way+V{-o*.02,0,-.012*(1-f.point)}); }
        thin.push_back(std::move(t));
    }
    /// Hair that hangs: ropes of it from the scalp down over the shoulders, a knot, plaits, a beard.
    void strands() {
        const int chest=spine[2]; Dice d(g.seed^0x4a17); const auto rope=[&](V root, V way, V fall, double L, double r0, double flat, double off, bool plait, bool beard=false) {
            Thin t; t.what=6; t.kind=beard ? 1 : 0; V p=root; for (int i=0;i<12;++i) p=p-flesh.slope(p,s*.01)*((flesh.at(p)+r0*.6)*.9); way=unit(way); const int n=16; const double drop=body.bones[std::size_t(chest)].at.y; (void)drop;
            for (int i=0;i<=n;++i) { const double q=double(i)/n; const V nn=flesh.slope(p,s*.02), x=unit(cross(way,nn)), y=cross(x,way); const double r=r0*std::pow(std::max(.02,1-q*q*.94),.6)*(plait ? 1+.20*std::fabs(std::sin(q*kPi*L/(r0*3.4))) : 1+.05*std::sin(q*9)); std::vector<V> o; for (int j=0;j<=10;++j) { const double a=-2*kPi*j/10; o.push_back(p+x*(std::cos(a)*r)+y*(std::sin(a)*r*flat)); } t.rows.push_back(o);
                const double k=smooth(body.bones[std::size_t(neck_)].at.y+s*.35,body.bones[std::size_t(neck_)].at.y-s*.15,p.y); t.weights.push_back(beard ? std::vector<std::pair<int,double>>{{head,1.}} : std::vector<std::pair<int,double>>{{head,1-k},{chest,k}}); way=unit(way+fall*(1.6/n)); p=p+way*(L/n); const double e=flesh.at(p), least=off*r+.002*H; if (e<least) p=p+flesh.slope(p,s*.02)*(least-e); }
            thin.push_back(std::move(t)); };
        const auto at=[&](double a, double y) { return mid+V{std::sin(a)*.36,y,-.05-std::cos(a)*.44}*s; };      // a: from the back of the head
        // Loose hair: one curtain from the crown, thick, parted at the brow, in locks that end each for itself.
        if (f.hair==Mane) { const int n=36, rows=18; const double A=1.95; std::vector<std::vector<V>> out(rows+1,std::vector<V>(std::size_t(n+1))), in=out; std::vector<double> fall(rows+1,0);
            for (int j=0;j<=n;++j) { const double a=mix(-A,A,double(j)/n), lock=std::sin(j*1.9+std::sin(j*.7)*2), rim=smooth(0,.12,std::min(double(j)/n,1-double(j)/n)), L=s*(.62+f.length*(1-.30*std::pow(std::fabs(a)/A,3.)))*(1+.05*lock+.05*std::sin(j*5.1)); V p=mid+V{std::sin(a)*.05,.46,.06-std::cos(a)*.07}*s, way=unit(V{std::sin(a),-.10,-std::cos(a)*.9+.02});
                for (int i=0;i<=rows;++i) { const double q=double(i)/rows, off=i ? s*(.022+.050*smooth(0,.35,q)+.016*lock*smooth(.2,.6,q))*mix(.35,1,rim) : -.02*s; for (int k=0;k<4;++k) { const double e=flesh.at(p)-off; if (p.y>mid.y-.12*s || e<0) p=p-flesh.slope(p,s*.02)*(e*.8); } const V nn=flesh.slope(p,s*.05); out[std::size_t(i)][std::size_t(j)]=p; in[std::size_t(i)][std::size_t(j)]=p-nn*(off*.75*(1-.7*q)); fall[std::size_t(i)]+=p.y/(n+1); const double low=smooth(mid.y+.05*s,mid.y-.20*s,p.y); way=unit(way-nn*(dot(way,nn)*(1-low))+V{0,-.45-.8*low,0}); p=p+way*(L/rows); } }
            Thin t; t.what=6; t.kind=2; for (int i=0;i<=rows;++i) { std::vector<V> o; for (int j=0;j<=n;++j) o.push_back(out[std::size_t(i)][std::size_t(j)]); for (int j=n;j>=0;--j) o.push_back(in[std::size_t(i)][std::size_t(j)]); o.push_back(o[0]); if (o.size()%2==0) o.push_back(o[0]); t.rows.push_back(o); const double y=body.bones[std::size_t(neck_)].at.y, k=smooth(y+s*.30,y-s*.35,fall[std::size_t(i)])*.8; t.weights.push_back({{head,1-k},{chest,k}}); } thin.push_back(std::move(t)); }
        else if (f.hair==Braids) { const int n=11; for (int i=0;i<n;++i) { const double a=mix(-1.55,1.55,(i+.5)/n); rope(at(a,.02+.10*std::cos(a)),V{std::sin(a)*.5,-1,-std::cos(a)*.35},{0,-1.2,0},s*f.length*d.in(.85,1.15),s*.036,1,.4,true); } }
        else if (f.hair==Knot) { Thin t; t.what=6; t.kind=0; const V c=mid+V{0,.40,-.36}*s; const V up=unit(V{0,.62,-.78}), x{1,0,0}, y=cross(up,x); for (int i=0;i<=10;++i) { const double q=double(i)/10, a=kPi*mix(.05,.97,q), r=s*.135*std::sin(a)*(1+.05*std::sin(q*20)); std::vector<V> o; for (int j=0;j<=12;++j) { const double b=-2*kPi*j/12; o.push_back(c+up*(-std::cos(a)*s*.12)+x*(std::cos(b)*r)+y*(std::sin(b)*r)); } t.rows.push_back(o); t.weights.push_back({{head,1.}}); } thin.push_back(std::move(t)); }
        else if (f.hair==Crest) { const int n=11; for (int i=0;i<n;++i) { const double a=mix(1.05,-1.25,double(i)/(n-1)); const V o{0,std::cos(a)*.44+.10,std::sin(a)*.42-.04}; rope(mid+o*s,V{0,std::cos(a),std::sin(a)-.7},{0,-.5,-.9},s*f.length*.34*(1+.4*std::sin(kPi*i/(n-1.))),s*.060,.8,.2,false); } }
        if (f.beard>0) for (int i=0;i<9;++i) { const double a=mix(-1.,1.,i/8.); rope(mid+V{a*.17,-.36-.07*(1-a*a),.29-.17*a*a+f.muzzle*.5}*s,V{a*.25,-1,.30},{0,-.8,-.25},s*f.beard*(1-.45*a*a)*d.in(.85,1.1),s*.044,.7,.0,false,true); }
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

    void stride(const char* name, bool load) {
        const double duty=.60, reach=g.hip*.60, seconds=g.hip*.60/duty/g.speed; Clip c=clip(name,seconds); const double sink=g.hip*(load ? .030 : .022), bob=g.hip*.020;
        for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys; c.root[std::size_t(k)]={g.wide*0+.010*H*std::sin(2*kPi*t),-sink-bob*std::cos(4*kPi*t),0};
            for (const auto& l:legs) { const double p=std::fmod(t+l.phase+2,1.), q=p<duty ? p/duty : (p-duty)/(1-duty); const bool down=p<duty; const double z=(down ? .5-q : -.5+q*q*(3-2*q))*reach, lift=down ? 0 : std::sin(kPi*q)*g.hip*.055, roll=down ? -.16*smooth(.14,.0,q)+.62*std::pow(smooth(.55,1.,q),1.3) : .62*(1-smooth(.0,.45,q))-.16*smooth(.6,1.,q); foot(c,k,l,at(l.foot)+V{0,lift+std::max(0.,-roll)*0,z},roll,{0,0,1}); }
            const double w=std::sin(2*kPi*t+.5*kPi); lean(c,k,spine[1],load ? -.05 : .03,-.05*w); lean(c,k,spine[2],load ? -.05 : .02,-.09*w); lean(c,k,necks[0],0,.08*w); lean(c,k,head,-.04+.012*std::cos(4*kPi*t),.05*w); }
        if (!load) { for (int i:{0,1}) { const double lag=(i ? 1 : -1)*.5*kPi+.15; sway(c,side[i].arm,{1,0,0},.36,-lag); put(c,side[i].arm,{0,0,1},-side[i].sign*.06); for (int k=0;k<kKeys;++k) c.turns[std::size_t(side[i].elbow)][std::size_t(k)]=about({1,0,0},-.22-.16*std::sin(2*kPi*k/kKeys+lag)); curl(c,i,.42,.40); } show(c,-1); }
        else { for (int i:{0,1}) { const double o=side[i].sign; for (int k=0;k<kKeys;++k) hand(c,k,i,{o*.082*H,at(spine[1]).y+.030*H,.205*H},{o*.8,-1,-.4},unit(V{-o*.55,-.25,.8}),unit(V{-o*.45,.9,.0})); curl(c,i,.45,.35); } show(c,2); }
        body.clips.push_back(c); }
    void rest() { Clip c=clip("Idle",6); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={.012*H*std::sin(t),-.0015*H,0}; lean(c,k,spine[2],.012*std::sin(2*t),.02*std::sin(t)); lean(c,k,head,.03*std::sin(2*t+1),.22*std::sin(t-.4)); } stand(c,.004*H,.008*H); for (int i:{0,1}) { put(c,side[i].arm,{0,0,1},-side[i].sign*.05); sway(c,side[i].arm,{1,0,0},.020,.8,2); put(c,side[i].elbow,{1,0,0},-.10); curl(c,i,.26,.30); } show(c,-1); body.clips.push_back(c); }
    void talk() { Clip c=clip("Talk",4.8); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={.008*H*std::sin(t),-.006*H,0}; lean(c,k,spine[2],.03+.02*std::sin(2*t),.07*std::sin(t)); lean(c,k,head,.05*std::sin(3*t),.10*std::sin(2*t+.6));
            const double y=at(spine[2]).y; hand(c,k,1,{-(.10+.05*std::sin(2*t))*H,y+(-.005+.050*std::sin(t)+.022*std::sin(3*t))*H,(.200+.025*std::sin(2*t+1))*H},{-1,-.8,-.4},unit(V{.10+.35*std::sin(2*t),.55+.3*std::sin(t),.75}),unit(V{.55,.60+.5*std::sin(2*t+.5),-.25})); hand(c,k,0,{(.085+.025*std::sin(t+1))*H,y+(-.055+.028*std::sin(2*t+2))*H,(.185+.020*std::sin(t))*H},{1,-.8,-.4},unit(V{-.35,.12+.2*std::sin(2*t+2),.9}),unit(V{-.45,.85,-.1})); } stand(c,.010*H,.016*H); curl(c,0,.22,.25); curl(c,1,.18,.22); show(c,-1); body.clips.push_back(c); }
    /// Turns the earth with a stick: thrust, lean on it, heave.
    void dig() { Clip c=clip("Dig",2.4); for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, down=smooth(.0,.22,t)*smooth(.95,.62,t), heave=smooth(.30,.55,t)*smooth(.95,.70,t); c.root[std::size_t(k)]={0,-(.045+.035*down)*H,-.02*H}; lean(c,k,spine[1],.20+.10*down-.05*heave,-.10); lean(c,k,spine[2],.24+.12*down-.06*heave,-.10); lean(c,k,head,-.02,.10);
            const V axis=unit(V{.10,-1,.24-.22*heave}), grip{-.020*H,at(spine[1]).y+(.030-.085*down+.02*heave)*H,(.230-.02*heave)*H}; const V high=grip+V{.012*H,.125*H,-.035*H}; hand(c,k,1,grip-V{.02*H,0,.03*H},{-1,-.5,-.6},unit(V{.75,-.15,.65}),unit(V{.45,.1,-.8})); hand(c,k,0,high-V{-.02*H,0,.02*H},{1,-.3,-.5},unit(V{-.75,-.05,.65}),unit(V{-.45,.1,-.8})); c.turns[std::size_t(tool[0])][std::size_t(k)]=back(full(side[1].way,side[1].palm,unit(V{.75,-.15,.65}),unit(V{.45,.1,-.8})))*between({0,-1,0},axis); } stand(c,.022*H,.060*H); curl(c,0,1.05,1.15); curl(c,1,1.05,1.15); show(c,0); body.clips.push_back(c); }
    /// Strikes with a hammer of stone at what stands before it.
    void build() { Clip c=clip("Build",1.5); for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, up=t<.62 ? smooth(.0,.55,t) : smooth(.76,.62,t); c.root[std::size_t(k)]={0,-.022*H,0}; lean(c,k,spine[1],.10-.07*up,.05+.10*up); lean(c,k,spine[2],.14-.12*up,.06+.14*up); lean(c,k,head,.10,-.08-.16*up); const V way=unit(V{.25,mix(-.20,.75,up),mix(.95,.35,up)}), palm=unit(V{.9,0,-.25}); const double y=at(spine[2]).y; hand(c,k,1,{-(.060+.050*up)*H,y+mix(-.045,.115,up)*H,mix(.225,.085,up)*H},{-1,-.4,-.4},way,palm); hand(c,k,0,{.045*H,y-.055*H,.215*H},{1,-.7,-.3},unit(V{-.55,.15,.8}),unit(V{-.6,-.6,.2})); }
        stand(c,.018*H,.040*H); curl(c,1,1.15,1.25); curl(c,0,.7,.7); show(c,1); body.clips.push_back(c); }
    /// Sits on the ground, knees up, hands to the fire.
    void sit() { Clip c=clip("Sit",6); const double low=at(spine[0]).y-.070*H; for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={0,-low,-.06*H}; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,{o*.070*H,F.y,.245*H},0,{o*.34,1,.25}); } lean(c,k,spine[0],0); lean(c,k,spine[1],.16); lean(c,k,spine[2],.18+.012*std::sin(2*t)); lean(c,k,necks[0],-.10); lean(c,k,head,-.12+.03*std::sin(t),.20*std::sin(t+.5)); const double y=at(spine[1]).y; for (int i:{0,1}) { const double o=side[i].sign; hand(c,k,i,{o*(.068+.006*std::sin(2*t))*H,y+(.040+.006*std::sin(t+i))*H,.232*H},{o*1.2,-.7,-.2},unit(V{-o*.35,-.10,.9}),unit(V{-o*.15,-.75,.55})); } } curl(c,0,.18,.20); curl(c,1,.18,.20); show(c,-1); body.clips.push_back(c); }
    /// Kneels low over a thing it makes, a stone in one hand, the other strikes.
    void work() { Clip c=clip("Work",1.8); const double low=at(spine[0]).y-.105*H; for (int k=0;k<kKeys;++k) { const double t=double(k)/kKeys, hit=.5+.5*std::cos(4*kPi*t); c.root[std::size_t(k)]={0,-low,-.05*H}; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,{o*.080*H,F.y,.165*H},0,{o*.55,1,.3}); } lean(c,k,spine[1],.28); lean(c,k,spine[2],.26-.03*hit); lean(c,k,necks[0],.10); lean(c,k,head,.16); const double y=at(spine[1]).y; hand(c,k,0,{.040*H,y+.010*H,.215*H},{1,-.6,-.3},unit(V{-.7,.05,.7}),unit(V{-.2,.95,.1})); hand(c,k,1,{-.052*H,y+(.035+.075*hit)*H,(.215-.02*hit)*H},{-1.2,-.3,-.3},unit(V{.70,-.35+.3*hit,.65}),unit(V{.45,-.80,.1})); } curl(c,0,.75,.70); curl(c,1,.95,1.0); show(c,3); body.clips.push_back(c); }

    Body make(bool whole) {
        frame(); cones(); flesh.more=[this](V p, double d) { const V q=local(p); if (dot(q,q)>1.3) return d; const double e=creature::hominid::head(f,q)*s; return melt(d,e,.045*s); }; flesh.alone=[this](V p, double& d) { const V q=local(p); if (q.y<.02 || dot(q,q)>.36) return false; d=creature::hominid::head(f,q)*s; return true; }; (void)part(0); for (const auto& k:feet_) { std::vector<Cone> both; for (const auto& c:flesh.cones) if (c.chain==k[0] || c.chain==k[1]) both.push_back(c); for (int i:k) { auto& p=parts_[std::size_t(i)]; std::erase_if(p.cones,[&](const Cone& c) { return c.chain==k[0] || c.chain==k[1]; }); if (i==k[1]) p.cones.clear(); p.cones.insert(p.cones.end(),both.begin(),both.end()); p.bound(); } } for (auto& p:parts_) { p.more=flesh.more; p.alone=flesh.alone; }
        for (auto& e:eyes) { body.eyes.push_back(e.at); const double o=e.at.x>0 ? 1 : -1; e.look=unit(V{o*.10,-.02,1}); }
        limbs(); lids();
        static constexpr int rows[kCopies][3]{{46,76,64},{26,40,34},{16,20,20},{9,9,10}}, limb[kCopies][2]{{40,18},{22,12},{13,8},{8,5}}; static constexpr double fine[kCopies]{1,.6,.36,.2};
        for (int l=whole ? 0 : kCopies-1;l<kCopies;++l) { std::vector<Sheet> all; all.push_back(trunk(rows[l][0],rows[l][1],rows[l][2])); for (std::size_t c=1;c<chains.size();++c) if (!chains[c].bare && !foot_(int(c))) all.push_back(wrap(int(c),limb[l][0],limb[l][1])); weld(all); for (const auto& k:feet_) { all.push_back(wrap(k[1],std::max(6,limb[l][0]/2),limb[l][1])); detail::Weld::whole(all.back()); }             for (auto& q:all) for (auto& p:q.points) { const double t=.010*H; if (p.p.y<t) { const double u=std::max(0.,p.p.y/t+.6)/1.6; p.p.y=t*(.10+.90*u*u); } }
            for (const auto& t:thin) { if (l==3 && t.kind>=200 && t.kind<240) { if (t.kind!=230) continue; } if (l>=2 && t.kind==210) continue; const int R=int(t.rows.size()), C=int(t.rows[0].size())-1; all.push_back(plain(t,l==0 ? R : std::max(3,int(R*fine[l])),l==0 ? C : std::max(4,int(C*fine[l])/2*2))); if (t.kind==210) { all.back().long_*=2.2; all.back().round*=2.2; } if (t.what==6) all.back().limb=100+t.kind; else all.back().limb=t.kind; if (t.kind==210) for (auto& p:all.back().points) { p.n=unit(mix(flesh.slope(p.p,s*.01),p.n,smooth(.14,.34,p.u))); const double open=scale()*.22; p.open=float(std::clamp(.5+.5*std::min(flesh.at(p.p+p.n*open)/open,flesh.at(p.p+p.n*open*.4)/(open*.4)),.25,1.)); } if (t.kind!=210 && !(t.what==6 && t.kind==2)) detail::Weld::whole(all.back()); }
            if (l<3) for (const auto& e:eyes) all.push_back(ball(e,l==0 ? 20 : l==1 ? 12 : 8,l==0 ? 1 : 2)); body.copies.push_back(std::move(all)); }
        stride("Walk",false); rest(); work(); stride("Carry",true); dig(); build(); sit(); talk();
        body.length=.30*H; body.tall=H; body.wide=.5*H; body.speed=g.speed; body.size=scale(); body.eye=g.eye; body.genome=g; return body;
    }
};

/// The skin at a place of the body at rest: bare, darker where the sun falls, hair on the head and over the eyes. c: what the painter has so far.
struct Dot { V colour; float rough=.5f, high=0, open=1; };
inline Dot dye(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    const Genome& g=b.genome; const Face& f=g.face; const double S=g.skull, H=g.trunk; const V q=(P-b.headAt)*(1/S); const double x=std::fabs(q.x); Dot o;
    V C=mix(g.base,g.belly,.45*smooth(.35,-.6,N.y)+.10); C=C*(1+.10*big+.07*mid+.05*fine); o.rough=.50f+.05f*mid; const bool face=q.y>-.62 && x<.5 && std::fabs(q.z)<.62 && s.limb<200; const V blood=mix(g.belly,f.blood,.55), hair=f.dye;
    if (s.what==6) { const float n=s.limb==102 ? 4.f : 1.f, a=detail::flat(float(v)*46*n,float(u*5),7u), c=detail::flat(float(v)*17*n,float(u*3),9u); C=(hair+V{.006,.005,.004})*(1+.55*a+.35*c)*(.75+.45*u); o.rough=.74f; o.high=a*2.2f+c*2.f; o.colour=C; return o; }
    if (s.limb==240) { const double in=smooth(.05,.5,N.z); C=mix(C,blood,.45*in+.20*smooth(.7,1.,u)); o.open=float(1-.45*in); o.colour=C; return o; }
    if (s.limb>=230 && s.limb<=232) { C=mix(g.base,g.belly,.35); C=mix(C,blood,.25*smooth(.55,.95,u)); const double ring=std::exp(-std::pow((u-.50)/.025,2.))+std::exp(-std::pow((u-.77)/.022,2.)); C=C*(1-.16*ring); o.high=float(-1.4*ring);
        const double side_=s.limb==232 ? std::fabs(v-.25) : std::fabs(v-.0)<.5 ? std::fabs(v) : std::fabs(v-1); const double nail=smooth(.80,.83,u)*smooth(1.0,.975,u)*smooth(.13,.10,side_); C=mix(C,mix(blood,V{.62,.52,.44},.5)*.9,nail); o.rough=float(mix(.52,.30,nail)); o.colour=C; return o; }
    // Marks of its forebears run over the back, the shoulders and up the brow, and leave the face, the palms and the belly free.
    if (f.marks>0) { const double back_=smooth(.25,-.45,N.z), band=std::sin(P.y/H*62+5*big+std::fabs(P.x)/H*26+1.2*mid), on=smooth(.25,.60,band)*back_*smooth(.30,.40,P.y/H)*smooth(.90,.84,P.y/H); C=mix(C,g.mark,f.marks*.75*on); if (face) { const double l=std::fabs(x-.060-.10*std::max(0.,q.y-.10)); C=mix(C,g.mark,f.marks*.7*smooth(.018,.008,l+.006*mid)*smooth(.13,.17,q.y)*smooth(.42,.30,q.y)*smooth(.1,.2,q.z)); } }
    if (s.limb<200 && s.limb>-9) { const double low=.40*H+.012*H*std::sin(std::atan2(P.x,P.z)*3), top=.60*H; const double on=smooth(low,low+.004*H,P.y)*smooth(top,top-.004*H,P.y); if (std::fabs(P.x)<.118*H*std::max(1.,g.wide) && on>0) { const double thread=std::sin(P.y/H*2600)*std::sin(std::atan2(P.z,P.x)*260); C=mix(C,V{.10,.075,.050}*(1+.18*thread+.2*mid),on); o.rough=float(mix(o.rough,.9,on)); } }      // breeches under the wrap
    if (P.y<.020*H) { C=mix(C,blood*.75,.6); o.rough=.62f; }
    if (face) {
        const double front=smooth(.05,.22,q.z), L=mouthLine(f,x);
        C=mix(C,blood,front*(.13*std::exp(-(std::pow((x-.20)/.085,2.)+std::pow((q.y+.13)/.075,2.)))+.28*std::exp(-(std::pow(x/.06,2.)+std::pow((q.y+.17)/.05,2.)))+.12*std::exp(-(x*x+std::pow((q.y+.44)/.05,2.))/.02)));
        { const double k=f.lips, wide=.114, in=smooth(wide,wide-.012,x), up=L+(.036*k)*std::pow(std::max(0.,1-x*x/(wide*wide)),.6)*(1-.28*std::exp(-x*x/.0005)), low=L-(.044*k)*std::pow(std::max(0.,1-x*x/(wide*wide)),.55), lip=in*smooth(.006,-.004,q.y-up)*smooth(-.006,.004,q.y-low)*smooth(.2,.26,q.z); C=mix(C,f.lip*(1+.10*fine),.80*lip); o.rough=float(mix(o.rough,.36,lip)); const double slit=smooth(.0075,.0025,std::fabs(q.y-L))*smooth(wide+.006,wide-.006,x)*smooth(.2,.26,q.z); C=mix(C,f.lip*.10,.92*slit); }
        { const double w=f.nostril, d=std::hypot((x-.024*w)/(.016*w),(q.y+.212)/.013); C=mix(C,g.mark*.12,smooth(1.15,.6,d)*smooth(.3,.36,q.z)*smooth(.25,-.2,N.y)); }
        double e=9; for (const V& y:b.eyes) e=std::min(e,len(P-y)/g.eye); C=mix(C,mix(g.mark,blood,.4)*.8,.45*smooth(2.1,1.2,e)); if (s.limb==210) C=mix(C,g.mark*.25,.75*smooth(.80,.97,u)*(v<.5 ? 1 : .55));      // lashes stand for a dark rim
        { const double t=std::clamp((x-.045)/.185,0.,1.), y=.092+.030*f.brow*0+.036*std::sin(t*2.5)-.018*t, thick=(.019-.011*t)*(.75+.5*f.brow), on=smooth(thick+.006,thick-.004,std::fabs(q.y-y)+.004*fine)*smooth(.036,.055,x)*smooth(.245,.215,x)*smooth(.1,.2,q.z); C=mix(C,hair*(.8+.35*fine),.88*on); o.high+=float(on*fine*1.5); }
        if (f.beard>0) { const double jaw=smooth(-.20,-.30,q.y+.30*(x-.06)*(x>.06 ? -.9 : 0))*smooth(.055,.085,std::hypot(x*.50,(q.y-L)*1.15)+.006*fine)*smooth(-.05,.06,q.z)*smooth(-.60,-.50,q.y); C=mix(C,hair*(.8+.4*fine),.85*jaw); }
        const double on=scalp(f,q); if (on>0) { const float a=detail::flat(float(v*260),float(u*26),11u), c=detail::flat(float(v*90),float(u*12),12u); C=mix(C,hair*(.85+.42*a+.22*c),on); o.rough=float(mix(o.rough,.66,on)); o.high+=float(on*(a*2+c*2)); } }
    { const double k=std::max({C.x,C.y,C.z}); if (k>.82) C=C*(.82/k); } o.colour=C; return o;
}

} // namespace aiverse::genesis::creature::hominid

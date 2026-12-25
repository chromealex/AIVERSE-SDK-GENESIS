#pragma once
// What an invented people wears where there is no air: a suit cut on its own body (src/Hominid.h: Wearer keeps the joints of it) and made the way that people makes everything
// (Manner). A tail has a sheath of its own, long ears have cases, whoever walks on the toes has boots for that. Nothing is taken from ours. Drawn by MoonBase.h.
//   Cast   shells of baked enamel over bellows, steel at their rims, a glass before the face; the cases of the ears gather light and send word
//   Grown  scales of living crust, one over another; pods on the back that breathe for their wearer; a clear skin before the face
//   Spun   no metal and no glass: bands of thread wound so tight that they stand in for air, a hood with a pane of film, a ruff that sheds heat
//   Blown  the shells of Cast, clear and thick as ice
// Metres. Of a piece: x to the right, y forward, z up or along the bone. A piece starts at its joint.
#include "MoonBaseForm.h"
#include <sstream>
#include <string>

namespace genesis::world::lunar {

/// Whom it is cut on. The joints as the body has them at rest: x to its left, y up, z ahead; those of the left side.
struct Wearer {
    enum At { Pelvis, Chest, Neck, Nape, Head, Hip, Knee, Heel, Toe, Shoulder, Elbow, Wrist, Grip, Ear, Tail, Joints=19 };
    int kin=0, fingers=5; double tall=1.45, skull=.26, ears=.264, girth=.92, eye=.028; V coat{.33,.19,.06}; bool tail=true;      // kin: hominid::Kin
    std::array<V,Joints> at{{{0,.68,0},{0,.92,-.01},{0,1.13,-.02},{0,1.24,.01},{0,1.32,.04},{.07,.64,0},{.08,.37,.06},{.07,.14,-.07},{.08,.03,.03},{.13,1.07,-.01},{.18,.83,-.03},{.20,.63,.01},{.20,.57,.02},{.05,1.39,.03},{0,.64,-.07},{0,.55,-.15},{0,.42,-.22},{0,.30,-.31},{0,.26,-.45}}};
    static double far(V a, V b) { const V d=b-a; return std::sqrt(dot(d,d)); }
    double bone(At a, At b) const { return far(at[a],at[b]); }
    /// In one line of text: kin, fingers, tall, skull, ears, girth, eye, coat, then the joints.
    std::string packed() const { std::ostringstream o; o.precision(3); o<<kin<<' '<<fingers<<' '<<tall<<' '<<skull<<' '<<ears<<' '<<girth<<' '<<eye<<' '<<coat.x<<' '<<coat.y<<' '<<coat.z; const auto cm=[](double q) { return std::lround(q*1000); }; for (const auto& p:at) o<<' '<<cm(p.x)<<' '<<cm(p.y)<<' '<<cm(p.z); return o.str(); }
    static Wearer of(const std::string& text) { Wearer w; if (text.empty()) return w; std::istringstream i(text); Wearer q; i>>q.kin>>q.fingers>>q.tall>>q.skull>>q.ears>>q.girth>>q.eye>>q.coat.x>>q.coat.y>>q.coat.z; for (auto& p:q.at) { i>>p.x>>p.y>>p.z; p=p*.001; } if (!i || q.tall<.3 || q.tall>6) return w; q.tail=q.bone(Tail,At(Tail+4))>.15; return q; }
};

/// Colours of one wearer: the shells, the bands that tell people apart from afar, what bends, rims.
struct Dress { Colour hull, band, soft, rim, light; V coat; };
inline Dress dress(Manner k, const Hue& h, const rocket::Taste& t, const Wearer& w, unsigned who) {
    Dress d; const Colour marks[]{{.035,.115,.135,.7},{.42,.25,.050,.7},{.060,.045,.040,.7},{.05,.13,.075,.7}}; d.band=marks[who%4]; d.light=h.light; d.coat=w.coat; d.rim={.46,.43,.39,.72};
    switch (k) { case Manner::Cast: d.hull=who%3==0 ? Colour{.40,.36,.30,.72} : who%3==1 ? Colour{.215,.080,.040,.72} : Colour{.29,.195,.095,.72}; d.soft={.060,.050,.045,.35}; break;
        case Manner::Grown: d.hull=who%2 ? Colour{.105,.072,.050,.5} : Colour{.060,.078,.050,.5}; d.soft={.052,.034,.034,.45}; d.rim={.13,.105,.070,.4}; d.band=who%2 ? Colour{.045,.16,.125,.5} : Colour{.19,.085,.035,.5}; break;
        case Manner::Spun: d.hull=who%2 ? Colour{.50,.46,.42,.3} : Colour{.40,.39,.45,.3}; d.soft={.17,.12,.20,.3}; d.rim={.10,.085,.12,.5}; break;
        case Manner::Blown: d.hull={.52,.64,.72,.95}; d.soft={.16,.20,.24,.4}; break; }
    return d;
}

struct Tailor {
    Manner k; Wearer w; Dress d; Fine f; unsigned who=0;
    double ease_() const { return w.tall*.010; }                                             // how loose it sits
    double limb(double share) const { return w.tall*share*std::sqrt(w.girth)+ease_(); }      // radius of a limb with the suit on it
    static double bell(double a, double b, double t) { return hamlet::ease(a,b,t); }
    Stuff hard() const { return k==Manner::Grown ? kCrust : k==Manner::Spun ? kCord : kPlate; }

    /// Bellows: rings of what bends, along z from a to b.
    void bellows(Mesh& m, double a, double b, double r0, double r1, int rings, double dust, V flat={1,1,0}) const { m.lit(.72,0,dust,.3); coat(m,f(22,7),f(rings*6,3),[&](double u, double t) { const double q=2*kPi*u, r=(r0+(r1-r0)*t)*(.90+.10*std::pow(std::fabs(std::sin(kPi*rings*t)),.55)); return V{r*std::cos(q)*flat.x,r*std::sin(q)*flat.y,a+(b-a)*t}; },[&](double u, double t, V) { return Dab{d.soft,kSuit,u*2*kPi*r0,a+(b-a)*t,.55+.45*std::fabs(std::sin(kPi*rings*t))}; }); dusty(m,dust); }
    /// Dust lies on what coat() has just laid: `coat` sets the light of its own points, so it is written after.
    static void dusty(Mesh& m, double dust, std::size_t from=0) { m.settle(); for (std::size_t i=from;i<m.light.size();++i) m.light[i][2]=std::max(m.light[i][2],std::uint8_t(std::clamp(dust,0.,1.)*255)); }
    /// One limb from its joint to the next, l long, r0 thick at its root and r1 at its end; swell: how much it bulges on the way.
    Mesh sleeve(double l, double r0, double r1, double swell, double dust, int part) const {
        Mesh m; m.lit(1,0,.3,.3); const auto r=[&](double t) { return (r0+(r1-r0)*t)*(1+swell*std::sin(kPi*std::pow(std::clamp(t,0.,1.),.75))); }; ball(m,{0,0,0},{r0*.97,r0*.97,r0*.97},f(16,6),d.soft,kSuit);
        if (k==Manner::Cast || k==Manner::Blown) {
            bellows(m,-.01*l,.22*l,r0*.98,r(.2)*.98,3,dust); bellows(m,.80*l,1.0*l,r(.8)*.98,r1*.98,3,dust); const double a=.13, b=.86; const auto line=[&](double t) { return a+(b-a)*t; };
            coat(m,f(30,8),f(26,5),[&](double u, double t) { const double q=2*kPi*u, s=line(t), lip=std::pow(std::fabs(2*t-1),9), ridge=.055*std::exp(-std::pow((q-kPi/2)/.30,2))*std::sin(kPi*t), e=r(s)*(1.13-.10*lip+ridge)+.004; return V{e*std::cos(q),e*std::sin(q),l*s-(part%2 ? .05*l*std::sin(q)*bell(.7,1,t) : 0)}; },[&](double u, double t, V) { const double s=line(t); const bool band=part!=3 && s>.60 && s<.70; return Dab{band ? d.band : d.hull,kPlate,u*2*kPi*r0,s*l,1}; });
            for (double t:{0.,1.}) { const double s=line(t), e=r(s)*1.045+.004; if (f.d) coat(m,24,6,[&](double u, double v) { const double q=2*kPi*u, c=2*kPi*v, e2=e+.0055*std::cos(c); return V{e2*std::cos(q),e2*std::sin(q),l*s+.0065*std::sin(c)-(part%2 && t>.5 ? .05*l*std::sin(q) : 0)}; },[&](double u, double v, V) { return Dab{d.rim,kMetal,u,v}; }); }
        } else if (k==Manner::Spun) {      // two windings that cross and a cord laid over them
            const double turns=std::max(5.,std::round(l/.030)); coat(m,f(34,8),f(int(turns*7),4),[&](double u, double t) { const double q=2*kPi*u, e=r(t)*(1.02+.030*std::pow(std::fabs(std::cos(kPi*(turns*t+u))),.7)+.022*std::pow(std::fabs(std::cos(kPi*(turns*.6*t-2*u))),.8)); return V{e*std::cos(q),e*std::sin(q),l*t}; },[&](double u, double t, V) { const double n=turns*t+u, g=n-std::floor(n); return Dab{t>.42 && t<.52 ? d.band : d.hull*(.86+.14*std::sin(6.283*g)),kCord,u*2*kPi*r0,t*l,.62+.38*std::fabs(std::cos(kPi*n))}; });
            if (f.d) for (int s:{-1,1}) tube(m,[&](double t) { const double q=s*2*kPi*t*1.5+.6; return V{r(t)*1.075*std::cos(q),r(t)*1.075*std::sin(q),l*(.03+.94*t)}; },[&](double) { return w.tall*.0032; },6,60,d.rim,kThread);
        } else {      // scales, each row over the next one
            const int rows=std::max(4,int(std::round(l/.055))), round=part==3 ? 6 : 7; bellows(m,-.02*l,l,r0*.93,r1*.95,rows,dust); coat(m,f(round*8,9),f(rows*9,5),[&](double u, double t) { const double q=2*kPi*u, n=t*rows, row=std::min(std::floor(n),rows-1.), g=n-row, c=std::fmod(u*round+.5*std::fmod(row,2),1.), edge=.30*std::pow(std::fabs(2*c-1),2.2), out=(.03+.16*std::pow(g,1.4))*(1-.55*std::pow(std::fabs(2*c-1),4)); const double e=r(t)*(1+out); return V{e*std::cos(q),e*std::sin(q),l*(row+g*(1.16-edge))/rows*.985}; },[&](double u, double t, V) { const double n=t*rows, g=n-std::floor(n); return Dab{hamlet::Colour{double(d.hull.r*(1.25-.65*g)),double(d.hull.g*(1.25-.65*g)),double(d.hull.b*(1.25-.65*g)),d.hull.gloss},kCrust,u*2*kPi*r0,t*l,.45+.55*g,.0}; });
        }
        dusty(m,dust); return m;
    }
    /// The hand: as many fingers as its wearer has, one of them against the others, half bent. z along the hand, its back to y.
    Mesh glove() const {
        Mesh m; const double l=w.bone(Wearer::Wrist,Wearer::Grip)*1.05, r=limb(.0175), g=w.tall*.0075+.0025; const int n=std::max(2,w.fingers-1); m.lit(1,0,.3,.3); if (k!=Manner::Spun) m.turned({0,0,-.012},{0,0,1},{{r*1.22,0},{r*1.34,.006},{r*1.34,.020},{r*1.12,.026}},f(20,7),k==Manner::Grown ? d.hull : d.rim,as(k==Manner::Grown ? kCrust : kMetal));
        coat(m,f(18,6),f(10,4),[&](double u, double t) { const double q=2*kPi*u, e=std::sin(kPi*(.18+.72*t)); return V{r*(1.02+.42*t)*e*std::cos(q)*1.12,r*.74*e*std::sin(q),l*(1.25*t)}; },[&](double u, double t, V) { return Dab{d.soft,kSuit,u*.1,t*l}; });
        if (k!=Manner::Spun) coat(m,f(12,5),f(8,3),[&](double u, double t) { return V{r*1.15*(2*u-1)*(1-.25*t*t),r*.86*(1-.55*std::pow(2*u-1,2))+.003,l*(.10+.95*t)}; },[&](double u, double t, V) { return Dab{d.hull,hard(),u*.05,t*.06}; });
        const auto finger=[&](V a, V way, V in, double long_) { tube(m,[=](double t) { return a+way*(long_*t)+in*(long_*.62*t*t); },[=](double t) { return g*(1.18-.28*t)*(t>.93 ? std::sqrt(std::max(1-std::pow((t-.93)/.07,2),.02)) : 1)*(1-.10*std::exp(-std::pow((t-.5)/.05,2))); },f(9,4),f(12,3),d.soft,kSuit); ball(m,a+way*long_*.97+in*(long_*.585),{g*.96,g*.96,g*.96},f(8,4),k==Manner::Spun ? d.rim : d.band*.7,kSuit); };
        for (int i=0;i<n;++i) { const double s=n>1 ? 2.*i/(n-1)-1 : 0; finger({r*1.02*s,0,l*(1.12-.10*s*s)},unit({.16*s,0,1}),{0,-1,0},w.tall*(.044-.006*s*s)); } finger({r*1.05,-.1*r,l*.45},unit({.85,-.25,.62}),{-.5,-.4,.3},w.tall*.034); return m;
    }
    /// The boot of one who walks on the toes: y ahead, z up, the ball of the foot at 0. Wide, for it stands on dust.
    Mesh boot() const {
        Mesh m; m.lit(1,0,.3,.3); const double l=w.tall*.082, b=w.tall*.036, high=w.tall*.034; const auto shape=[&](double u, double t, double out) { const double q=2*kPi*u, y=-1+2*t, e=std::pow(std::max(1-std::pow(std::fabs(y),2.6),0.),.45), c=std::cos(q), s=std::sin(q), z=s>0 ? s*high*(1.15-.55*t)*1.25 : s*.55*high; return V{(b+out)*e*(1+.16*t)*(std::copysign(std::pow(std::fabs(c),.75),c)),l*(y*1.02+.36)+out*y,z*e*(s>0 ? 1 : .6)+high*.30}; };
        coat(m,f(30,9),f(24,7),[&](double u, double t) { return shape(u,t,0); },[&](double u, double t, V) { return Dab{k==Manner::Grown ? d.hull : d.soft,k==Manner::Grown ? kCrust : k==Manner::Spun ? kCord : kSuit,u*.3,t*.2}; });
        // a sole with ribs, and a guard over the toes
        const int ribs=f(9,3); for (int i=0;i<ribs;++i) { const double y=l*(-.60+1.86*i/std::max(ribs-1,1)), e=std::sqrt(std::max(1-std::pow((y/l-.36)/1.06,2),.06)); m.block({0,y,-.006+.004},{b*1.07*e,l*.075,.010},d.soft*.8,as(kSuit),{1,0,0},{0,1,0},.003); }
        if (k!=Manner::Spun) coat(m,f(20,7),f(10,4),[&](double u, double t) { const V p=shape(.03+.44*u,.56+.42*t,.004); return p+V{0,0,.004}; },[&](double u, double t, V) { return Dab{t<.18 ? d.band : d.hull,hard(),u*.1,t*.1}; }); else for (int i=0;i<f(5,2);++i) { const double t=.40+.10*i; tube(m,[&,t](double u) { return shape(.0+.5*u,t,.002)+V{0,0,.002}; },[&](double) { return .0036; },6,f(20,6),d.band,kThread); }
        dusty(m,.80); return m;
    }
    /// The trunk, its pelvis at 0, up to the neck; what keeps its wearer alive on the back.
    Mesh trunk() const {
        using W=Wearer; Mesh m; m.lit(1,0,.3,.3); const auto own=[&](W::At i) { const V p=w.at[std::size_t(i)]-w.at[W::Pelvis]; return V{-p.x,p.z,p.y}; }; const double top=own(W::Neck).z+w.tall*.012, chest=own(W::Chest).z, wide=std::fabs(own(W::Shoulder).x)+w.tall*.004, hips=std::fabs(own(W::Hip).x)+limb(.044), low=own(W::Hip).z-limb(.036), waist=std::min(wide,hips)*.80, neck=w.skull*.34+ease_();
        const auto half=[&](double z) { const double t=(z-low)/(top-low), a=bell(0,.10,t), c=(chest-low)/(top-low); return (hips+(waist-hips)*bell(.10,c*.75,t)+(wide*1.06-waist)*bell(c*.75,c*1.28,t)+(neck-wide*1.06)*bell(.80,1.0,t))*(.55+.45*a); }; const auto deep=[&](double z) { const double t=(z-low)/(top-low); return .80-.10*bell(.0,.4,t)+.18*bell(.5,.72,t)+.10*bell(.85,1,t); }; const auto lean=[&](double z) { return own(W::Chest).y*bell(0,chest,z)+(own(W::Neck).y-own(W::Chest).y)*bell(chest,top,z); };
        const auto skin=[&](double u, double z, double out) { const double q=2*kPi*u, r=half(z)+out; const double c=std::cos(q), s=std::sin(q); return V{r*std::copysign(std::pow(std::fabs(c),.86),c),lean(z)+r*deep(z)*s,z}; };
        coat(m,f(48,12),f(60,8),[&](double u, double t) { const double z=low+(top-low)*t; return skin(u,z,.004*std::pow(std::fabs(std::sin(kPi*t*(k==Manner::Spun ? 24 : 11))),.6)); },[&](double u, double t, V) { return Dab{k==Manner::Spun ? (t>.30 && t<.36 ? d.band : d.hull) : d.soft,k==Manner::Spun ? kCord : kSuit,u*hips*6,t*(top-low),.65}; });
        const double height=top-low; m.lit(1,0,.3,.3);
        if (k==Manner::Cast || k==Manner::Blown) {      // two shells of the chest that meet along a seam, a girdle, plates on the hips; round vessels on the back
            const auto shell=[&](double z0, double z1, double out, bool band) { coat(m,f(56,14),f(20,6),[&](double u, double t) { const double z=z0+(z1-z0)*t, lip=std::pow(std::fabs(2*t-1),8), seam=.0045*std::exp(-std::pow(std::sin(2*kPi*u)/.035,2)); return skin(u,z,out*(1-.75*lip)-seam); },[&](double u, double t, V) { return Dab{band && t>.62 && t<.76 ? d.band : d.hull,kPlate,u*wide*6,(z0+(z1-z0)*t),1}; }); }; shell(chest-.10*height,top-.10*height,.015,true); shell(low+.10*height,low+.30*height,.014,false);
            const double back=lean(chest)-half(chest)*deep(chest), r=w.tall*.052; for (int s:{-1,1}) { ball(m,{s*r*1.02,back-r*.72,chest+r*.55},{r,r*.96,r*1.45},f(24,8),d.hull*.92,kPlate); m.turned({s*r*1.02,back-r*.72,chest+r*.60},{0,0,1},{{r*1.02,-.010},{r*1.05,-.004},{r*1.05,.004},{r*1.02,.010}},f(24,8),d.rim,as(kMetal)); m.pipe({s*r*1.02,back-r*.72,chest+r*1.85},{s*neck*.72,lean(top)-neck*.55,top-.006},w.tall*.0068,d.soft,as(kSuit),f(9,5)); m.turned({s*r*1.02,back-r*.72,chest+r*1.88},{0,0,1},{{r*.30,-.012},{r*.34,0},{r*.24,.012},{0,.014}},f(14,6),d.rim,as(kMetal)); }
            ball(m,{0,back-r*.45,chest-r*1.25},{r*1.35,r*.62,r*.52},f(22,8),d.soft,kSuit); m.lit(1,1,.2,.2); for (int s:{-1,1}) ball(m,{s*wide*.60,lean(chest)+half(chest+.06*height)*deep(chest)*.80,chest+.10*height},{w.tall*.010,w.tall*.007,w.tall*.010},f(10,5),d.light,kLamp,1); m.lit(1,0,.3,.3);
        } else if (k==Manner::Spun) {      // long flasks of hard-wound thread in a net, a ruff of ribbons that sheds heat, a girdle of cords
            const double back=lean(chest)-half(chest)*deep(chest), r=w.tall*.030, l=w.tall*.125; for (int i=-1;i<=1;++i) { const V o{i*r*1.75,back-r*(i ? .75 : 1.15),chest-.02*height+(i ? 0 : r)}; coat(m,f(22,7),f(60,8),[&](double u, double t) { const double q=2*kPi*u, a=-1+2*t, e=r*std::pow(std::max(1-std::pow(std::fabs(a),4),0.),.5)*(1+.02*std::cos(2*kPi*(18*t+u))); return o+V{e*std::cos(q),e*std::sin(q),a*l*.78}; },[&](double u, double t, V) { return Dab{i ? d.soft : d.band,kCord,u*.2,t*l*2}; }); }
            for (int i=0;i<f(7,3);++i) { const double z=chest-.02*height-l*.62+l*1.24*i/f(6,2); tube(m,[&,z](double t) { const double q=kPi+kPi*t; return V{r*3.0*std::cos(q),back-r*.4+r*1.95*std::sin(q),z+.004*std::sin(t*25)}; },[&](double) { return .0030; },5,f(24,6),d.rim,kThread); }
            const int n=f(17,7); for (int i=0;i<n;++i) { const double a=kPi*(1.02+.96*(i+.5)/n), l2=w.tall*(.115+.035*dice(who,unsigned(i))); const V o{std::cos(a),std::sin(a),0}, y{-o.y,o.x,0}; coat(m,2,f(8,3),[&](double u, double t) { return V{0,lean(top),top-.018}+o*(neck*.92+l2*.82*t)+y*((u-.5)*w.tall*.026*std::sin(kPi*std::min(t*.86+.10,1.)))+V{0,0,l2*(.70*t-.34*t*t)-.003*std::cos((u-.5)*6)}; },[&](double u, double t, V) { return Dab{t>.72 ? d.band : d.hull*(.8+.3*t),kCord,u*.05,t*l2}; }); }
            for (int i=0;i<3;++i) tube(m,[&,i](double t) { return skin(t,low+height*(.30+.018*i),.006); },[&](double) { return .0048; },6,f(48,12),i==1 ? d.band : d.rim,kThread);
        } else {      // a breastplate of three crusts, pods on the back that glow faintly
            for (int i=0;i<4;++i) { const double z0=low+height*(.10+.165*i), z1=z0+height*.235; coat(m,f(48,12),f(14,4),[&](double u, double t) { const double c=std::fabs(std::sin(kPi*u*7+i*1.57)), g=t; const double z=z1+(z0-z1)*g-.035*height*(1-std::pow(1-c,2))*g+.02*height*g; return skin(u,std::clamp(z,low+.03*height,top-.09*height),.006+.022*std::pow(g,1.3)); },[&](double u, double t, V) { return Dab{hamlet::Colour{double(d.hull.r*(1.3-.6*t)),double(d.hull.g*(1.3-.6*t)),double(d.hull.b*(1.3-.6*t)),d.hull.gloss},kCrust,u*wide*6,t*.1,.5+.5*t}; }); }
            const double back=lean(chest)-half(chest)*deep(chest), r=w.tall*.040; for (int i=0;i<7;++i) { const int row=i/2, s=i&1 ? 1 : -1; const double q=r*(1.05-.13*row); ball(m,{i==6 ? 0 : s*q*.92,back-q*.55,chest+.12*height-row*r*1.38},{q,q*.95,q*1.05},f(20,7),i%3 ? d.soft*1.4 : d.band,kCrust,.35); } for (int s:{-1,1}) tube(m,[&](double t) { return V{s*r*(1-.2*t),back-r*(.6-.8*t),chest+.14*height+(top-chest-.14*height)*t}; },[&](double t) { return w.tall*.010*(1-.2*t); },f(10,5),f(18,4),d.soft,kCrust,7,.12);
        }
        // the neck bends too, up into the helm; the ring the head sits in
        { const double up=own(W::Head).z-w.skull*.42; const V from{0,lean(top),top-.02}, to{0,own(W::Head).y,up}; tube(m,[&](double t) { return from+(to-from)*t; },[&](double t) { return neck*(1.02+.10*t); },f(30,9),f(30,5),d.soft,k==Manner::Grown ? kCrust : k==Manner::Spun ? kCord : kSuit,4,.09); }
        const V ring{0,lean(top),top-.010}; if (k==Manner::Spun) for (int i=0;i<3;++i) tube(m,[&](double t) { const double q=2*kPi*t; return ring+V{(neck+.010-.003*i)*std::cos(q),(neck+.010)*std::sin(q),.009*i}; },[&](double) { return .0058; },6,f(36,10),i==1 ? d.band : d.rim,kThread); else m.turned(ring,{0,0,1},{{neck*1.02,-.012},{neck*1.16+.006,-.008},{neck*1.18+.008,.006},{neck*1.08+.004,.016},{neck*.95,.018}},f(40,12),d.rim,as(k==Manner::Grown ? kCrust : kMetal));
        dusty(m,.18); return m;
    }
    /// What the head is in, the middle of the head at 0. The clear part knows whose face to show: uv is the size of the head and its kin, the colour that of its coat.
    Mesh helm() const {
        Mesh m; m.lit(1,0,.3,.3); const double s=w.skull; const bool furred=w.kin==0, crested=w.kin==1; const V half{s*(furred ? .60 : .56),s*(furred ? .66 : crested ? .74 : .64),s*.66}, o{0,s*(furred ? .10 : crested ? .16 : .04),s*.02}; const double open=k==Manner::Spun ? .72 : k==Manner::Grown ? .80 : .98, tip=.10;      // open: how far round the front is clear, rad; tip: how much it looks up
        // An egg about the axis ahead: t from the front to the back.
        const auto egg=[&](double u, double t, double out) { const double a=kPi*t, q=2*kPi*u, e=std::sin(a), c=std::cos(a), back=c<0 ? 1+(k==Manner::Cast ? .12 : .30)*c*c : 1; const V p{(half.x+out)*e*std::cos(q),(half.y+out)*c*back,(half.z+out)*e*std::sin(q)*(std::sin(q)<0 ? .94 : 1)}; const V r{p.x,p.y*std::cos(tip)-p.z*std::sin(tip),p.y*std::sin(tip)+p.z*std::cos(tip)}; return o+r+V{0,0,k==Manner::Spun ? s*.30*std::pow(std::max(-c,0.),2) : 0}; }; const double edge=open/kPi*1.30;
        m.lit(1,.6,.0,.3); { const auto from=m.points.size(); coat(m,f(48,14),f(26,8),[&](double u, double t) { return egg(u,t*edge,-.004); },[&](double, double, V) { return Dab{Colour{double(d.coat.x),double(d.coat.y),double(d.coat.z),double(k==Manner::Cast ? .9 : k==Manner::Blown ? 1. : k==Manner::Spun ? .5 : .2)},kVisor,s,double(w.kin)+w.eye/s*.99,1,.6}; }); m.settle(); for (auto i=from;i<m.light.size();++i) m.light[i][2]=0; }
        m.lit(1,0,.3,.3); const auto from=m.points.size();
        if (k==Manner::Cast || k==Manner::Blown) {
            coat(m,f(48,14),f(30,8),[&](double u, double t) { return egg(u,edge+(1-edge)*t,.008*(1-std::pow(1-std::min(t*9,1.),2))); },[&](double u, double t, V p) { return Dab{std::fabs(p.x)<s*.055 && p.z>0 ? d.band : d.hull,kPlate,u*s*3,t*s*2}; });
            coat(m,f(56,16),8,[&](double u, double t) { const double c=2*kPi*t; const V p=egg(u,edge+.012*std::sin(c),.004+.0075*std::cos(c)); return p; },[&](double u, double t, V) { return Dab{d.rim,kMetal,u,t}; });
            m.lit(1,1,.2,.2); for (int g:{-1,1}) { const V p=egg(g>0 ? .06 : .44,edge+.05,.010); m.lit(1,0,.3,.3); m.turned(p,{0,1,0},{{s*.075,-.03},{s*.085,.0},{s*.080,.012},{s*.062,.014}},f(16,6),d.rim,as(kMetal)); m.lit(1,1,.2,.2); ball(m,p+V{0,.010,0},{s*.060,s*.030,s*.060},f(12,5),d.light,kLamp,1); } m.lit(1,0,.3,.3);
        } else if (k==Manner::Spun) {
            coat(m,f(48,12),f(150,14),[&](double u, double t) { const double n=26*t+u; return egg(u,edge+(1-edge)*t,.006+.0050*std::pow(std::fabs(std::cos(kPi*n)),.7)); },[&](double u, double t, V p) { return Dab{t>.10 && t<.17 ? d.band : d.hull,kCord,u*s*3,t*s*2,.6+.4*std::fabs(std::cos(kPi*(26*t+u)))}; }); for (int i=0;i<3;++i) tube(m,[&,i](double t) { return egg(t,edge+.010*i-.006,.007); },[&](double) { return .0050; },6,f(56,14),i==1 ? d.band : d.rim,kThread);
            if (f.d) for (int i=0;i<5;++i) { const double q=kPi*(.1+.2*i); tube(m,[&,q](double t) { const double a=(2*t-1); const double u=(a<0 ? q+kPi : q)/(2*kPi); return egg(u-std::floor(u),std::fabs(a)*edge,-.001); },[&](double) { return .0014; },4,30,d.rim,kThread); }
        } else {
            for (int layer=0;layer<4;++layer) coat(m,f(48,12),f(16,5),[&](double u, double t) { const double a=edge+(1-edge)*layer/4., b=a+(1-edge)*.34, c=std::fabs(std::sin(kPi*(u*5+layer*.5))); return egg(u,std::min(a+(b-a)*t*(.72+.28*c),1.),.004+.020*std::pow(t,1.2)); },[&](double u, double t, V) { return Dab{hamlet::Colour{double(d.hull.r*(1.3-.6*t)),double(d.hull.g*(1.3-.6*t)),double(d.hull.b*(1.3-.6*t)),d.hull.gloss},kCrust,u*s*3,t*s*.5,.5+.5*t}; });
        }
        // What stands out of the head has a case of its own.
        if (furred) for (int g:{-1,1}) { const V foot{g*s*.26,-s*.06,s*.52}, way=unit({g*.30,-.20,1}), out=unit(V{g*.55,.84,0}-way*dot(V{g*.55,.84,0},way)), side=cross(way,out); const double l=w.ears*1.16, r=w.ears*.235; const auto at=[&](double u, double t, double in) { const double a=(u-.5)*2*2.05, e=(r-in)*(.42+.80*std::sin(kPi*std::pow(t,.72)*.90))*(1-.62*std::pow(t,5)); return foot+way*(l*t-.02)-out*(e*std::cos(a)*.80-r*.30)+side*(e*std::sin(a))+out*(l*.10*t*t); };
            const bool grown=k==Manner::Grown; coat(m,f(26,8),f(30,8),[&](double u, double t) { return at(u,t,0); },[&](double u, double t, V) { return Dab{t>.80 ? d.band : d.hull,hard(),u*r*4,t*l}; }); coat(m,f(26,8),f(30,8),[&](double u, double t) { return at(1-u,t,.008); },[&](double u, double t, V) { return Dab{grown ? d.soft : Colour{.72,.62,.40,.85},grown ? kCrust : kMetal,u*r*4,t*l,.6}; }); tube(m,[&](double t) { const double q=2*t; return q<1 ? at(0,1-q,.004) : at(1,q-1,.004); },[&](double) { return .0048; },6,f(60,14),d.rim,k==Manner::Spun ? kThread : kMetal); m.turned(foot-way*.022,way,{{r*.70,0},{r*.74,.010},{r*.60,.026},{r*.42,.032}},f(20,7),d.soft,as(kSuit)); }
        if (crested) for (int i=0;i<5;++i) { const double a=(i-2)*.42; const V foot{s*.40*std::sin(a),-s*.10,s*.60*std::cos(a)}, way=unit({.9*std::sin(a),-1.25,.85*std::cos(a)}); const double l=w.ears*(1.05-.12*std::abs(i-2)), r=s*.085; const V side=unit(cross(way,V{std::sin(a),0,std::cos(a)})), up=cross(side,way); coat(m,f(16,6),f(26,7),[&](double u, double t) { const double q=2*kPi*u, e=r*std::pow(std::max(1-t,0.),.55)*(1+.10*std::fabs(std::sin(kPi*t*6))); return foot+way*(l*t)+up*(-.26*l*t*t+e*.62*std::sin(q))+side*(e*std::cos(q)); },[&](double u, double t, V) { return Dab{t>.72 ? d.band : d.hull,hard(),u*r*6,t*l}; }); }
        dusty(m,.10,from); return m;
    }
    /// One ring of the sheath of a tail, n from the root.
    Mesh tail(int n) const { const double l=w.bone(Wearer::At(Wearer::Tail+n),Wearer::At(Wearer::Tail+n+1)), brush=w.kin==0 ? 1 : 0, r=[&](int i) { return brush ? w.tall*(.028+.020*std::sin(kPi*std::min((i+.4)/4.6,1.)))+ease_() : w.tall*(.052-.0088*i)+ease_(); }(n), r1=brush ? w.tall*(.028+.020*std::sin(kPi*std::min((n+1.4)/4.6,1.)))+ease_() : w.tall*(.052-.0088*(n+1))+ease_(); Mesh m=sleeve(l*1.04,r,r1,.05,.22,3); if (n==3) { ball(m,{0,0,l*1.03},{r1*1.05,r1*1.05,r1*1.5},f(20,7),k==Manner::Spun ? d.band : d.hull,hard()); m.lit(1,1,.2,.2); ball(m,{0,0,l*1.03+r1*1.42},{r1*.26,r1*.26,r1*.26},f(9,5),d.light,kLamp,1); m.lit(1,0,.3,.3); } return m; }

    enum Piece { Trunk, Helm, Thigh, Shin, Shank, Boot, Upper, Fore, Glove, Tail, Pieces=13 };
    Mesh piece(int p) const {
        using W=Wearer; switch (p) { case Trunk: return trunk(); case Helm: return helm(); case Thigh: return sleeve(w.bone(W::Hip,W::Knee),limb(.043),limb(.029),.10,.25,1); case Shin: return sleeve(w.bone(W::Knee,W::Heel),limb(.030),limb(.019),.14,.45,0); case Shank: return sleeve(w.bone(W::Heel,W::Toe),limb(.020),limb(.018),.04,.70,3); case Boot: return boot();
            case Upper: return sleeve(w.bone(W::Shoulder,W::Elbow),limb(.027),limb(.020),.08,.12,1); case Fore: return sleeve(w.bone(W::Elbow,W::Wrist),limb(.021),limb(.0155),.12,.20,0); case Glove: return glove(); default: return tail(p-Tail); }
    }
};

/// Where every piece is at one moment of a walk, over the ground at 0, going to +y.
struct Put { int piece=0; V o, x{1,0,0}, y{0,1,0}, z{0,0,1}; };
/// A joint between a and b, a bone of length p and one of length q, bent towards `to`.
inline V bent(V a, V b, double p, double q, V to) { const V d=b-a; const double l=std::clamp(std::sqrt(dot(d,d)),1e-4,(p+q)*.9995), x=(p*p-q*q+l*l)/(2*l); const V e=unit(d), n=unit(to-e*dot(to,e)); return a+e*x+n*std::sqrt(std::max(p*p-x*x,0.)); }
/// l: where in the leap; beat: seconds of the walk in radians, two leaps a turn. Both legs push, long low leaps, the arms and the tail keep the balance.
inline std::vector<Put> pose(const Wearer& w, const ln::Leap& l, double beat) {
    using W=Wearer; std::vector<Put> o; const auto rest=[&](int i, int s=0) { const V p=w.at[std::size_t(i)]; return V{s*p.x,p.z,p.y}; }; const auto along=[&](int piece, V a, V to, V hint) { Put q; q.piece=piece; q.o=a; q.z=unit(to-a); q.y=unit(hint-q.z*dot(hint,q.z)); q.x=cross(q.y,q.z); o.push_back(q); }; const auto turned=[](V v, double a) { return V{v.x,v.y*std::cos(a)-v.z*std::sin(a),v.y*std::sin(a)+v.z*std::cos(a)}; };
    const double air=l.share>=0 ? l.share : 0, low=l.share<0 ? std::sin(kPi*(1+l.share)) : 0, high=rest(W::Hip).z, up=std::max(l.up,0.); const V z=unit({0,.13+.17*low-.05*std::sin(kPi*air),1}), x{1,0,0}, y=cross(z,x), hips{0,0,rest(W::Pelvis).z*(1-.13*low)+up}; const auto in=[&](V v) { v=v-rest(W::Pelvis); return hips+x*v.x+y*v.y+z*v.z; }; o.push_back({Tailor::Trunk,hips,x,y,z});
    { const double nod=.05*std::sin(beat), turn=.10*std::sin(beat*.5); const V hz=unit({0,.03+nod*.4,1}), hx=unit({std::cos(turn),std::sin(turn),0}), hy=cross(hz,hx), v=rest(W::Head)-rest(W::Nape); o.push_back({Tailor::Helm,in(rest(W::Nape))+hx*v.x+hy*v.y+hz*v.z,hx,hy,hz}); }
    for (int s:{-1,1}) { const bool lead=(s>0)==(l.step==0); const double down=1+l.share, way=l.share<0 ? (lead ? -.08-.22*down : .32-.58*down) : lead ? -.30+.62*hamlet::ease(.1,1,air) : -.26+.18*air, lift=l.share<0 ? 0 : (lead ? .20 : .13)*std::sin(kPi*air), roll=l.share<0 ? (lead ? -.45*down : -.10-.324*down) : (lead ? -.10-.35*(1-air) : -.60*std::sin(kPi*std::min(air+.25,1.)));
        const V toe0=rest(W::Toe,s), hip=in(rest(W::Hip,s)), shank=turned(rest(W::Heel,s)-toe0,roll); V toe{toe0.x*1.12,toe0.y+way*high*1.5,toe0.z+up+lift*high}; V heel=toe+shank; const double a=w.bone(W::Hip,W::Knee), b=w.bone(W::Knee,W::Heel); if (const V d=heel-hip; std::sqrt(dot(d,d))>(a+b)*.995) { heel=hip+unit(d)*((a+b)*.995); toe=heel-shank; } const V knee=bent(hip,heel,a,b,{0,1,.1});
        along(Tailor::Thigh,hip,knee,{0,1,.3}); along(Tailor::Shin,knee,heel,{0,1,0}); along(Tailor::Shank,heel,toe,{0,1,.4}); { Put q; q.piece=Tailor::Boot; q.o=toe-V{0,0,toe0.z}; const double droop=l.share<0 ? 0 : roll*.7; q.y=turned({0,1,0},droop); q.z=turned({0,0,1},droop); q.x=x; o.push_back(q); }
        const V sh=in(rest(W::Shoulder,s)); const double p=w.bone(W::Shoulder,W::Elbow), q=w.bone(W::Elbow,W::Wrist), reach=p+q, swing=(lead ? -1 : 1)*std::sin(kPi*(air-.3)); const V hand=sh-z*(reach*(.84-.12*low))+x*(s*reach*(.24+.16*air))+y*(reach*(.22+.36*swing)), elbow=bent(sh,hand,p,q,V{s*.45,-1,0}); along(Tailor::Upper,sh,elbow,{0,-1,.2}); along(Tailor::Fore,elbow,hand,{double(s),.3,0}); along(Tailor::Glove,elbow+unit(hand-elbow)*q,hand+unit(hand-elbow)+V{-s*.25,.1,0},{double(s),.35,0}); }
    if (w.tail) { V at=in(rest(W::Tail))-y*(w.tall*.018); for (int i=0;i<4;++i) { const V d=rest(W::Tail+i+1)-rest(W::Tail+i); const double long_=std::sqrt(dot(d,d)), rise=-.42-.16*std::sin(beat-.7*i)-.10*i; V to=turned(unit(d),rise); to.x+=.14*std::sin(beat*.5-.8*i); to=unit(to); along(Tailor::Tail+i,at,at+to,{0,-.3,1}); at=at+to*long_; } }
    return o;
}

/// Puts one mesh into another: its own axes there and where its 0 goes.
inline void join(Mesh& to, Mesh from, V o, V x, V y, V z) {
    to.settle(); from.settle(); const auto base=std::uint32_t(to.points.size()); for (std::size_t i=0;i<from.points.size();++i) { auto p=from.points[i]; const V q=o+x*p.x+y*p.y+z*p.z, n{p.n[0]/127.5-1,p.n[1]/127.5-1,p.n[2]/127.5-1}, k=unit(x*n.x+y*n.y+z*n.z); p.x=float(q.x); p.y=float(q.y); p.z=float(q.z); for (int j=0;j<3;++j) p.n[j]=std::uint8_t(std::lround(std::clamp((j==0 ? k.x : j==1 ? k.y : k.z)*127.5+127.5,0.,255.))); to.point(q,k,Colour{},camp::Stuff(p.n[3]),p.u,p.v); to.points.back()=p; to.light.push_back(from.light[i]); } for (auto i:from.index) to.index.push_back(base+i);
}

/// Somebody whole in one mesh, for afar.
inline Mesh whole(const Tailor& t) { Mesh m; for (const auto& q:pose(t.w,ln::Leap{0,-1,0,0},0)) join(m,t.piece(q.piece),q.o,q.x,q.y,q.z); return m; }

} // namespace genesis::world::lunar

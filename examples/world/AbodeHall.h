#pragma once
// The heart of a hive (AbodeHive.h, docs/hive.md): one hall under a vault of ribs and stretched skin, large enough for weather. From the vault hangs a quarter that grew downwards, slab under
// slab to a point, with landings that stand out of it like thorns; along both walls run tiers of racks where small craft hang; spires stand in the haze. Metres, z over the ground; no renderer.
// Its air is Air.h's: aCave says that the eye is inside.
#include "AbodeHive.h"
#if __has_include("SkiffForm.h")
#include "SkiffForm.h"
#endif

namespace genesis::world::abode {

inline constexpr double kHallX=640, kHallY=440, kHallZ=540;      // half its length, half its width, its height
/// How far inside the hall a place is: 0 out of it, 1 well inside.
inline double hallDepth(double x, double y, double z) { if (z<-5) return 0; const double d=std::sqrt(x*x/(kHallX*kHallX)+y*y/(kHallY*kHallY)+z*z/(kHallZ*kHallZ)); return soft(1.,.93,d); }
/// A place of the vault: a round it from +x, t from the foot 0 to the crown 1; out: how far from it, as a share.
inline V vault(double a, double t, double out=1) { const double f=t*kPi/2, c=std::pow(std::max(std::cos(f),0.),.62), s=std::pow(std::max(std::sin(f),0.),.92); return {kHallX*out*c*std::cos(a),kHallY*out*c*std::sin(a),kHallZ*out*s-3}; }
/// A light of its own, small: seen from far, round whatever it hangs on.
inline void ember(Mesh& m, V at, double r, const Rgb& c, bool ball=false) { m.lit(1,1,.2,.2); const Colour k=tone(c,.9); if (ball) { skin(m,10,6,[=](double a, double t) { return at+ring(a,r*std::sin(kPi*t)+1e-5)+V{0,0,-r*std::cos(kPi*t)}; },1,1,k,kGlow); m.lit(1,0,.3,.4); return; } const V p[6]{{r,0,0},{0,r,0},{-r,0,0},{0,-r,0},{0,0,r},{0,0,-r}}; std::uint32_t i[6]; for (int j=0;j<6;++j) i[j]=m.point(at+p[j],unit(p[j]),k,as(kGlow),0,0); for (int j=0;j<4;++j) { m.index.insert(m.index.end(),{i[j],i[(j+1)%4],i[4]}); m.index.insert(m.index.end(),{i[(j+1)%4],i[j],i[5]}); } m.lit(1,0,.3,.4); }
/// A small craft at rest: a flat shell with a keel and drawn-out sides, its back towards `up`. L: its length.
inline void craftAt(Mesh& m, V at, double turn, double L, unsigned seed, const Hide& h, const Rgb& sign, bool fine) {
    const V X{std::cos(turn),std::sin(turn),0}, Y{-std::sin(turn),std::cos(turn),0}, Z{0,0,1}; const double w=L*(.62+.10*chance(seed,1)); const auto P=[=](double a, double t) { const double c=std::cos(a), s=std::sin(a), x=(t-.42)*L, body=std::pow(std::max(std::sin(kPi*std::pow(t,.72)),0.),.8); const double wing=std::exp(-std::pow((t-.62)/.20,2.))*std::pow(std::fabs(c),5.), y=c*L*(.115*body+.001)+(c>0 ? 1 : -1)*w*.40*wing; return at+X*(x-std::fabs(y)*.32)+Y*y+Z*(s*L*(s>0 ? .085 : .055)*body*(1-.75*wing)-wing*L*.07); };
    limb(m,fine ? 26 : 10,fine ? 22 : 8,[=](double t) { return at+X*((t-.42)*L); },[](double, double) { return .01; },0,.001,1,1,tone(h.plate,.6),kChitin); skin(m,fine ? 28 : 12,fine ? 24 : 9,P,L*1.6,L,tone(mix(h.plate,h.pale,.12),.75),kChitin); if (fine) for (int e:{-1,1}) ember(m,at+X*(-L*.36)+Y*(e*L*.05),.16,sign); ember(m,at+X*(L*.40)+Z*(L*.03),.12,{1.,.62,.28});
}
/// The hanging quarter: slabs of shell laid one under the other round a core of comb, each jagged in its own way, narrower down to a point.
inline void hanging(Mesh& m, V top, double R, double H, unsigned seed, const Hide& h, bool fine) {
    const auto q=[&](unsigned i) { return chance(seed*977ull,i); }; const int n=fine ? 58 : 26; const auto wide=[=](double u) { return R*(.05+.95*std::pow(1-u,1.35))*(1+.10*std::sin(u*23+seed)); };
    limb(m,fine ? 40 : 12,fine ? 60 : 12,[=](double t) { return top+V{0,0,-H*.97*t}; },[=](double a, double t) { return wide(t)*.80*(1+.05*std::cos(5*a+t*9)); },0,1,2*kPi*R*.4,H,tone(h.comb,.35),kComb);
    for (int i=0;i<n;++i) { const double u=(i+.4*q(unsigned(i)))/n, r=wide(u), z=-H*u, th=H/n*(.35+.55*q(unsigned(100+i))), off=r*.10, dx=(q(unsigned(200+i))-.5)*2*off, dy=(q(unsigned(300+i))-.5)*2*off; const int teeth=9+int(q(unsigned(400+i))*9); const double spin=q(unsigned(500+i))*6.283;
        const auto edge=[=](double a) { const double g=(a+spin)/(2*kPi)*teeth, f=g-std::floor(g); const auto one=[=](double k) { return chance(seed*31+unsigned(i),unsigned(int(k+teeth*4)%teeth)); }; const double b=std::floor(g), v=mix(Rgb{one(b),0,0},Rgb{one(b+1),0,0},soft(.80,1.,f))[0]; return r*(.80+.34*v); };
        const auto P=[=](double a, double t) { static constexpr double rr[]{.55,.97,1.,.985,.60}, zz[]{.55,.30,0,-.45,-.80}; const double k=t*4; const int j=std::min(int(k),3); const double f=k-j, e=edge(a); return top+V{dx,dy,z}+ring(a,e*(rr[j]+(rr[j+1]-rr[j])*f))+V{0,0,th*(zz[j]+(zz[j+1]-zz[j])*f)+(1-.5*u)*3*std::sin(2*a+i)}; };
        skin(m,fine ? 110 : 22,fine ? 8 : 4,P,2*kPi*r,r*.5+th,tone(mix(h.plate,h.pale,.05+.20*q(unsigned(600+i))),.6),kChitin);
        const int lamps=int((fine ? .13 : .05)*r*(.4+1.2*q(unsigned(700+i)))); for (int k=0;k<lamps;++k) { const double a=q(unsigned(2000+i*97+k))*6.283, d=q(unsigned(9000+i*97+k)); ember(m,P(a,.5+.12*d)+ring(a,.3),.32+.5*d*d,d>.86 ? Rgb{.55,.85,1.} : Rgb{1.,.70,.36}); } }
    for (int i=0;i<(fine ? 26 : 14);++i) { const double u=.05+.88*q(unsigned(1200+i)), a=q(unsigned(1230+i))*6.283, r=wide(u), L=r*.35+45+95*std::pow(q(unsigned(1260+i)),2.); const V o=top+V{0,0,-H*u}+ring(a,r*.75); const V d=unit(ring(a,1)+V{0,0,.10*(q(unsigned(1290+i))-.35)}); const double g=3.2+4.5*q(unsigned(1320+i)); limb(m,fine ? 14 : 6,fine ? 26 : 5,[=](double t) { return o+d*(L*t+r*.25*t); },[=](double e, double t) { const double s=t*8-std::floor(t*8); return g*(1.02-t)*(1+.18*(1-s)*std::min(s*7,1.))*(1+.35*std::cos(2*e)); },0,1,20,L,tone(mix(h.plate,h.pale,.2),.6),kChitin); ember(m,o+d*(L+r*.25),.5,{1.,.74,.42}); }
    strand(m,top+V{0,0,-H*.95},top+V{0,0,-H*1.12},0,R*.03,.15,tone(h.plate,.6),kChitin,fine ? 10 : 3,8); ember(m,top+V{0,0,-H*1.12},.9,{1.,.74,.42});
}
/// Height of the floor of the hall, r: 0..1 to the rim of its apron. Over the floors of the ways where they meet, under them further out, so that no two lie in one plane.
inline double hallFloor(double r) { return .9+.4*soft(.60,.66,r)-2.6*soft(.88,.94,r); }
/// Where the racks run, and where craft hang on them or go about the hall: metres of the hall, turn of the nose from +x.
struct Rack { V a, b; unsigned seed; }; struct Berth { V at; double turn; bool held; };
inline constexpr double kSpur=15;
inline std::vector<Rack> racks() { std::vector<Rack> o; for (int g:{-1,1}) for (int j=0;j<4;++j) { const double z=52+58*j, y=g*(300-14*j), x=400-34*j; o.push_back({{x*g,y,z},{-x*g,y,z},unsigned(40+j*2+(g>0))}); } return o; }      // each runs so that its side looks into the hall
inline std::vector<Berth> berths() {
    std::vector<Berth> o; for (const auto& r:racks()) { const V d=r.b-r.a; const double L=std::sqrt(dot(d,d)); const V T=d*(1/L), S=unit(cross({0,0,1},T)); const int n=int(L/44); for (int i=0;i<n;++i) if (chance(r.seed,unsigned(i))>.14 && chance(r.seed,unsigned(i+60))<.62) o.push_back({r.a+T*(L*(i+.5)/n)+S*(kSpur-.6),std::atan2(-S.y,-S.x),true}); }
    for (int i=0;i<14;++i) { const double a=i*2.4, d=120+210*chance(97,unsigned(i)); o.push_back({{d*1.4*std::cos(a),d*.62*std::sin(a),90+190*chance(98,unsigned(i))},a*1.7,false}); } return o;
}
/// A rack: two rails with a lattice between them, gallows under it, a craft on each.
inline void rack(Mesh& m, V a, V b, unsigned seed, const Hide& h, const Rgb& sign, bool fine) {
    const V d=b-a; const double L=std::sqrt(dot(d,d)); const V T=d*(1/L), S=unit(cross({0,0,1},T)); const Colour k=tone(mix(h.plate,h.pale,.35),.55); for (int e:{-1,1}) strand(m,a+S*(e*4.),b+S*(e*4.),0,1.1,1.1,k,kChitin,fine ? 30 : 4,fine ? 8 : 4); strand(m,a+V{0,0,6},b+V{0,0,6},0,.8,.8,k,kChitin,fine ? 30 : 4,fine ? 8 : 4);
    const int n=int(L/(fine ? 9 : 27)); for (int i=0;i<n;++i) { const V p=a+T*(L*i/n), q=a+T*(L*(i+1)/n), up{0,0,6}; for (int e:{-1,1}) { const V s=S*(e*4.); strand(m,(i%2 ? p+s : p+up),(i%2 ? q+up : q+s),.6,.42,.42,k,kChitin,fine ? 4 : 1,fine ? 5 : 3); } if (i%3==0) ember(m,p+S*4.6,.22,sign); }
    const int craft=int(L/44); for (int i=0;i<craft;++i) if (chance(seed,unsigned(i))>.14) { const V p=a+T*(L*(i+.5)/craft); strand(m,p,p+S*kSpur,.6,1.5,.55,k,kChitin,fine ? 8 : 2,fine ? 8 : 4); strand(m,p-V{0,0,5},p+S*(kSpur*.6),0,.8,.4,k,kChitin,fine ? 5 : 1,fine ? 6 : 3); }      // the spur a craft takes hold of with its mouth: berths()
}
/// The cabin of a small craft, for one who lies in it: +x ahead, its floor at z=0. Ribs and shell round an open front, plates that show signs of light (kSign), warm beads one touches.
inline Form hiveCabin(const Land& l, const Style& s, int only=-1) {
    Form f; const Hide h=hide(l,s); f.high=3; f.until=60; for (int far=0;far<2;++far) { if (only>=0 && far!=only) continue; Mesh& m=far ? f.far : f.near; const bool fine=!far; const auto n=[&](int a, int b) { return fine ? a : b; }; m.lit(1,0,.1,.4); const Colour shell=tone(times(h.plate,.55),.7), rim=tone(mix(h.plate,h.pale,.10),.7);
        const auto pad=[&](V at, V half, double tilt) { const double c=std::cos(tilt), q=std::sin(tilt); skin(m,n(64,12),n(26,6),[=](double a, double t) { const double b=kPi*t, e=std::pow(std::sin(b),.45), x=std::copysign(std::pow(std::fabs(std::cos(a)),.45),std::cos(a))*e, y=std::copysign(std::pow(std::fabs(std::sin(a)),.45),std::sin(a))*e, z=-std::copysign(std::pow(std::fabs(std::cos(b)),.5),std::cos(b)); const double bump=1+.030*std::sin(y*9+at.y*5)*std::cos(x*7); const V p{half.x*x*bump,half.y*y,half.z*z*bump}; return at+V{p.x*c+p.z*q,p.y,-p.x*q+p.z*c}; },30,8,shell,kChitin); };
        // A plate of signs: at its middle, u to the right of who looks, v up.
        const auto sign=[&](V at, V u, V v, double w, double hh) { const V N=unit(cross(u,v)); m.lit(1,1,0,.2); std::uint32_t i[4]; int k=0; for (double b:{-1.,1.}) for (double a:{-1.,1.}) i[k++]=m.point(at+u*(a*w)+v*(b*hh),N,tone({.10,.42,1.},.9),as(kSign),a*w*10+at.y*7,b*hh*10+at.z*3); m.index.insert(m.index.end(),{i[0],i[1],i[3],i[0],i[3],i[2]}); m.lit(1,0,.1,.4);
            const V c[4]{at-u*w-v*hh,at+u*w-v*hh,at+u*w+v*hh,at-u*w+v*hh}; for (int e=0;e<4;++e) { const V a=c[e], b=c[(e+1)%4]; limb(m,n(8,4),n(10,2),[=](double t) { return a+(b-a)*t+N*.004; },[=](double, double t) { return .016+.006*std::sin(t*kPi); },0,1,3,6,rim,kChitin); } };
        pad({1.12,0,.28},{.34,1.30,.34},-.12); pad({.70,0,.46},{.13,1.08,.07},0); pad({1.00,0,1.86},{.42,1.35,.19},.20); for (int g:{-1,1}) pad({.55,g*1.18,.42},{.62,.26,.34},-.05);
        const V U{0,-1,0}, low=unit(V{.45,0,.9}), high=unit(V{-.35,0,.95}); sign({.80,.62,.74},unit(V{.25,-1,0}),low,.30,.15); sign({.84,0,.74},U,low,.24,.13); sign({.80,-.62,.74},unit(V{-.25,-1,0}),low,.30,.15); sign({.66,0,1.80},U,high,.46,.13); sign({.62,.84,1.80},U,high,.25,.09); sign({.62,-.84,1.80},U,high,.25,.09);
        for (int i=0;i<44;++i) { const double y=-1.0+2.0*chance(17,unsigned(i)), x=.60+.055*(i%3); ember(m,{x,y,.545},.011+.006*chance(18,unsigned(i)),i%7 ? Rgb{1.,.50,.16} : Rgb{.3,.75,1.},true); }
        for (int g:{-1,1}) for (int i=0;i<3;++i) { const V a{1.12-.42*i,g*(.84+.22*i),.45}, b{.92-.40*i,g*(.72+.26*i),1.86}; limb(m,n(18,6),n(44,8),[=](double t) { return a+(b-a)*t+V{.10,g*.20,0}*std::sin(kPi*t); },[=](double q, double t) { const double e=t*9-std::floor(t*9); return (.050+.03*std::pow(std::fabs(2*t-1),3.))*(1+.10*(1-e)*std::min(e*8,1.)+.14*std::cos(2*q)); },0,1,5,14,shell,kChitin); }
        skin(m,n(40,8),n(20,4),[=](double a, double t) { return V{-1.9+2.75*t,1.42*std::cos(a),1.05+1.12*std::sin(a)*(std::sin(a)>0 ? 1 : .95)}; },60,20,shell,kChitin,-.85,kPi+.85); skin(m,n(30,6),n(14,3),[=](double a, double t) { return V{-1.9+3*t,1.42*std::cos(a),.02+.35*std::pow(std::cos(a),4.)}; },30,20,shell,kChitin,0,kPi);
        m.settle(); }
    return f;
}
/// A craft of the town, its mouth at the middle, nose to +x: that of src/Skiff.h where the ships are here, else a plain one. held: at a berth, its fins along the body.
inline Form hiveCraft(const Land& l, const Style& s, bool held, int only=-1) {
    Form f; f.high=6; f.until=held ? 70 : 90; const Hide h=hide(l,s); for (int far=0;far<2;++far) { if (only>=0 && far!=only) continue; Mesh& m=far ? f.far : f.near; m.lit(1,0,.3,.4);
#if __has_include("SkiffForm.h")
        namespace sk=aiverse::genesis::skiff; static const auto craft=sk::design({9.80665*l.gravity,1.3,.029},{90,2.1,3000,true},{.seats=1,.span=14}); const auto c=[](const Rgb& k, double g) { return camp::Colour{k[0],k[1],k[2],g}; };
        rocket::Taste t=rocket::Taste::of(17,int(rocket::Craft::Grown)); t.hull=c(mix(h.plate,h.pale,.5),.7); t.second=c(h.skin,.5); t.accent=c(h.pale,.5); t.glow=c({.62,.50,1.},1); const auto q=rocket::skiff(t,craft,2.1,1,held ? .1 : .3,held ? 1 : 0,far!=0);
        const auto from=m.points.size(); m.points=q.points; m.index=q.index; m.low=q.low; m.high=q.high; (void)from; for (auto& p:m.points) { const auto k=rocket::Stuff(p.n[3]); p.n[3]=std::uint8_t(k==rocket::kLamp ? kGlow : k==rocket::kSail || k==rocket::kVeil ? kMembrane : k==rocket::kGlass ? kPane : k==rocket::kWeave || k==rocket::kDark ? kMembrane : kChitin); }
#else
        craftAt(m,{-7,0,0},0,14,held ? 5 : 9,h,{.62,.50,1.},!far);
#endif
        m.settle(); }
    sky(f,4); return f;
}
// GIVEN(hive): the shape of the hall, its racks and spires; to be replaced by what the model grows (src/Accrete.h).
/// part: 6 the shell and the floor, 11 what hangs, 12 racks and craft, 13 the spires within: each a form of its own, or making them would hold a picture up for half a second.
inline Form hiveHall(const Land& l, const Style& s, int part=6, int only=-1) {
    Form f; const Hide h=hide(l,s); const Rgb cold{.50,.86,1.}; f.high=kHallZ*1.4; f.until=part==6 ? 1200 : 500; for (int far=0;far<2;++far) { if (only>=0 && far!=only) continue; Mesh& m=far ? f.far : f.near; const bool fine=!far; const auto n=[&](int a, int b) { return fine ? a : b; }; m.lit(1,0,.3,.4);
        if (part==6) {
        // The shell over it, in courses that lie like the plates of a back, spires on it, the ways in open at both ends.
        const auto shell=[](double a, double t, double out) { const double g=t*17+.35*std::sin(3*a), e=g-std::floor(g); return vault(a,t,out*(1+.016*(1-e)*std::min(e*9,1.)+.006*std::cos(24*a))); };
        const auto gate=[](double a) { const double e=std::fabs(std::sin(a)); return .20*soft(.16,.0,e); }; for (int side:{0,1}) skin(m,n(260,40),n(120,16),[&](double a, double t) { const double g=gate(a); return shell(a,g+(1-g)*t,side ? 1 : 1.022); },3000,900,tone(mix(h.plate,h.pale,side ? .08 : .20),.6),kChitin);
        const int ribs=n(34,18); for (int i=0;i<ribs;++i) { const double a=2*kPi*(i+.5)/ribs; if (gate(a)>0) continue; limb(m,n(16,6),n(80,12),[=](double t) { return vault(a+.05*std::sin(t*6+i),t*.99,.985); },[=](double e, double t) { const double q=t*30-std::floor(t*30); return (13-8.5*t)*(1+.12*(1-q)*std::min(q*8,1.)+.12*std::cos(2*e)); },0,1,60,900,tone(mix(h.plate,h.pale,.2),.6),kChitin);
            if (i%2==0) { const double b=2*kPi*(i+1.5)/ribs; m.lit(1,1,.2,.2); web(m,[=](double t) { return vault(a,t,.982); },[=](double t) { return vault(b,t,.982); },.16,.62,-8,V{-std::cos(a),-std::sin(a),0},tone({.022,.215,.235},.5),n(14,3),n(26,5)); m.lit(1,0,.3,.4); } }
        for (int i=0;i<n(46,20);++i) { const double a=i*2.39996, t=.18+.75*chance(77,unsigned(i)); const V p=vault(a,t,1.05), u=unit(V{p.x*.5,p.y*.8,p.z*1.2+60}); const double L=70+260*std::pow(chance(78,unsigned(i)),2.)*(.4+t), R=10+16*chance(79,unsigned(i)); armoured(m,[=](double e) { return p+u*(L*e); },[=](double e) { return R*(.03+.35*std::sqrt(std::max(1-e,0.))+.62*std::pow(1-e,1.5)); },L,n(16,5),300+unsigned(i),h,false,1.2); }
        for (int g:{-1,1}) for (int i=0;i<5;++i) { const double y0=-100+40*i; skin(m,n(14,4),n(18,4),[=](double a, double t) { const double u=a/(2*kPi); return V{g*(kHallX*.955-6*std::fabs(i-2.)+3*std::sin(kPi*u)),y0+41*u+2*std::sin(t*9+i),4+200*t+5*std::sin(kPi*u)}; },40,200,tone(h.skin,.4),kMembrane); }      // curtains of skin in the ways in
        // Seen from the city: windows of skin between the ribs, lit from within, and arms from the ground that hold the vault, lights on their backs.
        for (int i=0;i<ribs;++i) { const double a=2*kPi*(i+.5)/ribs, b=2*kPi*(i+1.5)/ribs; if (gate(a)>0 || gate(b)>0 || i%3==2) continue; const double t0=.14+.05*(i%2), t1=.52+.22*chance(71,unsigned(i)); m.lit(1,1,.2,.2); const int panes=n(9,4); for (int k=0;k<panes;++k) { if (chance(72,unsigned(i*16+k))<.16) continue; const double lo=t0+(t1-t0)*(k+.06)/panes, hi=t0+(t1-t0)*(k+.90)/panes, open=.70+.28*chance(73,unsigned(i*16+k)); skin(m,n(16,8),n(4,2),[=](double e, double u) { const double r=1-u, w=std::cos(e), z=std::sin(e), mid=(a+b)*.5; return vault(mid+(b-a)*.44*open*w*r*(1-.25*z*z),(lo+hi)*.5+(hi-lo)*.5*z*r,1.036+.014*(1-r*r)); },60,20,tone(times({.026,.15,.17},.45+.75*chance(74,unsigned(i*16+k))),.5),kMembrane); } m.lit(1,0,.3,.4); }
        for (int i=0;i<10;++i) { const double a=2*kPi*(i+.5)/10; if (gate(a)>0) continue; const double top=.80+.10*(i%2); const auto c=[=](double t) { const V p=vault(a+.30*t*t,t*top,1.30-.21*std::pow(t,.6)); return p; }; limb(m,n(20,6),n(96,14),c,[=](double e, double t) { const double q=t*26-std::floor(t*26); return (25*std::pow(1-t*.93,.8)+16*std::exp(-t*12))*(1+.12*(1-q)*std::min(q*8,1.)+.10*std::cos(2*e)); },0,1,120,1000,tone(mix(h.plate,h.pale,.26),.6),kChitin); for (int k=0;k<n(18,9);++k) { const double t=(k+1.)/n(19,10); const V p=c(t), u=unit(V{p.x*.6,p.y*.9,p.z}); ember(m,p+u*(26*std::pow(1-t*.93,.8)+2),n(1,2)*1.0,cold); } }
        }
        // What grew downwards.
        if (part==11) {
        hanging(m,{90,40,kHallZ*.985},185,395,5,h,fine); hanging(m,{-330,-120,kHallZ*.88},105,250,9,h,fine); hanging(m,{400,-150,kHallZ*.82},90,210,13,h,fine);
        }
        // Tiers of racks along the walls, held by the ribs of the piers.
        if (part==12) for (int g:{-1,1}) for (int j=0;j<4;++j) { const double z=52+58*j, y=g*(300-14*j), x=400-34*j; rack(m,{x*g,y,z},{-x*g,y,z},unsigned(40+j*2+(g>0)),h,cold,fine); if (j<3) for (int i=0;i<7;++i) { const double q=(i/3.-1)*(x-20); strand(m,{q,y,z},{q*.96,y-g*14,z+58},0,2.6,2.2,tone(mix(h.plate,h.pale,.25),.55),kChitin,n(8,2),n(8,4)); } else for (int i=0;i<7;++i) { const double q=(i/3.-1)*(x-20); strand(m,{q,y,z},vault(std::atan2(y*1.45,q),.52,.98),18,3.,4.,tone(mix(h.plate,h.pale,.25),.55),kChitin,n(12,3),n(8,4)); }
            if (!j) for (int i=0;i<7;++i) { const double q=(i/3.-1)*(x-20); strand(m,{q,y+g*18,-3},{q,y,z},0,5.5,2.8,tone(mix(h.plate,h.pale,.2),.55),kChitin,n(12,3),n(10,5)); } }
        // Spires that stand in the haze.
        if (part==13) for (int i=0;i<16;++i) { const int g=i%2 ? 1 : -1; const double x=-520+68*i+30*chance(91,unsigned(i)), y=g*(95+125*chance(92,unsigned(i))), H=120+190*chance(93,unsigned(i)), R=13+13*chance(94,unsigned(i)); if (std::hypot((x-90)/190,(y-40)/150)<1 && H>120) continue; const auto c=[=](double t) { return V{x+8*std::sin(t*3+i),y,H*t-3}; }; const auto r=[=](double t) { return R*(.02+.30*std::sqrt(std::max(1-t,0.))+.68*std::pow(1-t,1.3)+.24*std::exp(-std::pow((t-.55)/.08,2.))); }; armoured(m,c,r,H,n(26,8),60+unsigned(i),h,fine,1.2); for (int k=0;k<n(30,12);++k) { const double t=.12+.8*chance(95,unsigned(i*40+k)), a=k*2.4; ember(m,c(t)+ring(a,r(t)*1.09+.2),.30+.25*chance(96,unsigned(i*40+k)),k%4 ? cold : Rgb{1.,.72,.40}); } }
        if (part==6) {
        // The floor, smooth from feet, lamps along the way, an apron outside.
        skin(m,n(200,40),n(60,8),[=](double a, double t) { return V{1130*t*std::cos(a),940*t*std::sin(a),hallFloor(t)}; },1,1,tone(h.floor,.1),kTrod); skin(m,n(80,20),2,[=](double a, double t) { return V{1130*std::cos(a),940*std::sin(a),-1.3-90*t}; },3600,90,tone(h.plate,.4),kChitin);
        m.lit(1,1,.2,.2); const auto thread=[&](const auto& c, double L, unsigned key) { const int k=int(L/16); for (int i=0;i<k;++i) { const double t0=(i+.1)/k, t1=(i+.45+.4*chance(key,unsigned(i)))/k; std::uint32_t last=0; for (int e=0;e<=n(5,1);++e) { const double t=t0+(t1-t0)*e/n(5,1), w=fine ? .6*std::sin(kPi*(e+.35)/5.7) : 1.5; const V p=c(t), d=unit(c(t+.001)-c(t-.001)), y{-d.y,d.x,0}; const auto q=m.point(p-y*w,{0,0,1},tone({.62,.50,1.},.9),as(kGlow),0,0); m.point(p+y*w,{0,0,1},tone({.62,.50,1.},.9),as(kGlow),0,1); if (e) m.face(last,last+1,q+1,q); last=q; } } };
        for (int i=0;i<3;++i) thread([=](double t) { const double a=t*2*kPi+.02*std::sin(t*60+i), r=.74+.11*i; return V{1130*r*std::cos(a),940*r*std::sin(a),std::max(hallFloor(r),.9)+.25}; },5600,unsigned(500+i)); for (int i=0;i<18;++i) thread([=](double t) { const double a=2*kPi*(i+.5)/18+.05*std::sin(t*5+i), r=.70+.29*t; return V{1130*r*std::cos(a),940*r*std::sin(a),std::max(hallFloor(r),.9)+.25}; },300,unsigned(520+i)); m.lit(1,0,.3,.4);
        for (int g:{-1,1}) for (int i=0;i<44;++i) { const V p{-600+28.*i,g*26.,.4}; strand(m,p,p+V{0,-g*3.,8},0,.9,.3,tone(mix(h.plate,h.pale,.3),.6),kChitin,n(8,2),n(8,4)); ember(m,p+V{0,-g*3.1,8.2},.20,i%3 ? cold : Rgb{1.,.70,.36}); }
        }
        m.settle(); }
    return f;
}
} // namespace genesis::world::abode

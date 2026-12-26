#pragma once
// The body of a ship whose form src/Shipform.h has grown: nothing is drawn here that is not in it. Rooms, tanks and engines are the bodies it placed, bars are
// as thick as their load, sheets hang between the corners it held out. The stuff of the craft gives the skin: how a wall is put together out of pieces follows
// from how thick it is and what holds it. Metres; +z is the way it is pushed.
//
//   const Mesh m=rocket::grown(taste, form, folkTall, part);      // part: 0 all, 1 without the sheets that follow the star, 2 these alone about their pin
#include "../../src/Shipform.h"
#include "RocketForm.h"

namespace genesis::world::rocket {
namespace shape=aiverse::genesis::shipform; using Hull=shape::Form;

namespace grown_ {
inline V as3(shape::V v) { return {v.x,v.y,v.z}; }
/// A wall of pieces: cushions tied through where it is woven or alive and blown tight, blocks with joints where it is cast. a: metres round, k: metres along.
struct Wall { double piece=2, high=.1; bool tied=true; };
inline Wall wall(const Taste& t, const shape::Body& b) {
    const bool hard=t.craft==Craft::Cast || t.craft==Craft::Carved || t.craft==Craft::Frozen; Wall w; w.tied=!hard;
    // Cast: a block is as large as two tonnes; tied: as far from thread to thread as the wall is thick, or it would swell into a ball.
    if (hard) { w.piece=b.skin>0 ? std::clamp(std::sqrt(2000/(2600*b.skin)),.8,4.) : 3; w.high=b.skin>0 ? .10 : .03; } else { w.piece=b.skin>0 ? std::clamp(b.skin*1.6,1.1,4.) : std::clamp(b.r*.7,1.,5.); w.high=w.piece*(b.skin>0 ? .17 : .06); } return w;
}
inline bool hard(const Taste& t) { return t.craft==Craft::Cast || t.craft==Craft::Carved || t.craft==Craft::Frozen || t.craft==Craft::Built; }
/// Where light comes in follows from what the wall is. A wall of plates is cut as little as it can be: narrow slits, deep in their frames, upright where the pull is least. A living or a woven wall lets light through itself where it is thin: patches with veins over them, or whole lengths of film between its cords.
/// on: a place of the wall by turn and height, and the way out there; high: metres that one takes along the wall; round: m about it.
template<class On> void light(Mesh& m, const Taste& t, On on, int count, double at, double high, double round, double folk, bool far, unsigned seed) {
    const Colour warm=mix(t.glow,t.hull,.25); const auto patch=[&](double a, double k, double wa, double wk, double lift, Colour c, Stuff s, double lit, bool pointed) { const int n=far ? 8 : 20, rows=far ? 2 : 5; V p, d; on(a,k,p,d); const auto base=std::uint32_t(m.points.size()); m.lit(1,lit,0,0); m.point(p+d*lift,d,c,camp::Stuff(s),0,0);
            for (int j=1;j<=rows;++j) for (int i=0;i<n;++i) { const double w=2*kPi*i/n, r=double(j)/rows, x=std::cos(w), y=std::sin(w), narrow=pointed ? 1-.45*y*y : 1; V q, e; on(a+wa*r*x*narrow/std::max(round,.1),k+wk*r*y,q,e); m.point(q+e*lift,e,j==rows ? mix(c,t.second,.4) : c,camp::Stuff(s),r*x*wa,r*y*wk); }
            for (int i=0;i<n;++i) { const auto u=std::uint32_t(i), v=std::uint32_t((i+1)%n); m.face(base,base+1+u,base+1+v,base); for (int j=0;j+1<rows;++j) { const auto b=base+1+std::uint32_t(j*n); m.face(b+u,b+u+std::uint32_t(n),b+v+std::uint32_t(n),b+v); } } };
    const auto line=[&](double a0, double k0, double a1, double k1, double r, double lift, Colour c) { const int n=far ? 3 : 8; for (int i=0;i<n;++i) { V p, d, q, e; const double u=double(i)/n, v=double(i+1)/n; on(a0+(a1-a0)*u,k0+(k1-k0)*u,p,d); on(a0+(a1-a0)*v,k0+(k1-k0)*v,q,e); m.pipe(p+d*lift,q+e*lift,r,c,as(t.stuff()),far ? 4 : 6); } };
    if (hard(t)) { const double w=folk*.035, h=std::min(high*.42,folk*.34); for (int i=0;i<count;++i) { const double a=(i+.5)/count; patch(a,at,w*2.6,h*1.12,.030,mix(t.second,Colour{.02,.02,.02,.3},.55),kDark,0,false); patch(a,at,w,h,.036,dice(seed+unsigned(i),83)<.85 ? t.glow : warm,kLamp,0,false); for (double g:{-1.,1.}) line(a+g*w*2.4/round,at-h,a+g*w*2.4/round,at+h,folk*.018,.03,t.second); } return; }
    if (t.craft==Craft::Spun) { const int bays=std::max(5,count*2); for (int i=0;i<bays;++i) { const double a=(i+.5)/bays, w=round/bays*.36; if (i%3==2) continue; patch(a,at,w,high*.44,.020,mix(warm,t.hull,.35),kSail,.0,true); patch(a,at,w*.55,high*.30,.026,t.glow,kLamp,0,true); line(a-w*.9/round,at-high*.3,a+w*.9/round,at+high*.3,.010,.035,t.accent); line(a+w*.9/round,at-high*.3,a-w*.9/round,at+high*.3,.010,.035,t.accent); } return; }
    for (int i=0;i<count*3;++i) { const double a=fold(i*.618034+dice(seed,5)), k=at+high*.62*(fold(i*.754878+.3)-.5), r=folk*(.05+.11*dice(seed+unsigned(i),6)); patch(a,k,r*1.25,r*1.05,.014,mix(t.second,t.accent,.4),t.stuff(),0,false); patch(a,k,r,r*.8,.022,mix(t.glow,t.hull,.15+.4*dice(seed+unsigned(i),7)),kLamp,0,false); for (int v=0;v<3;++v) { const double w=2*kPi*(v/3.+dice(seed+unsigned(i),8)); line(a-r*std::cos(w)/round,k-r*.8*std::sin(w),a+r*std::cos(w+2.6)/round,k+r*.8*std::sin(w+2.6),r*.045,.026,t.second); } }
}
inline void body(Mesh& m, const Taste& t, const shape::Body& b, double folk, bool far) {
    using K=shape::P; const V z=as3(b.axis), at=as3(b.at); V x, y; frame(z,x,y); const double R=b.r+b.skin, L=2*b.half+2*R, belly=2*kPi*R; const auto w=wall(t,b); const double line=b.half*2+kPi*R; const int around=std::max(5,int(std::lround(belly/w.piece))), along=std::max(3,int(std::lround(line/w.piece)));
    const int cols=std::clamp(around*(far ? 2 : 5),24,220), rows=std::clamp(along*(far ? 2 : 5),14,200); const double phase=dice(t.seed+unsigned(b.kind)*7u,5);
    // k runs along the line from pole to pole, evenly in metres.
    const auto on=[&](double k, double& r, double& h, double& tilt) { const double s=k*line, q=kPi*R/2; if (s<q) { const double a=s/R; r=R*std::sin(a); h=-b.half-R*std::cos(a); tilt=-std::cos(a); } else if (s<q+2*b.half) { r=R; h=s-q-b.half; tilt=0; } else { const double a=(s-q-2*b.half)/R; r=R*std::cos(a); h=b.half+R*std::sin(a); tilt=std::sin(a); } r=std::max(r,1e-4); };
    const auto place=[&](double a, double k) { double r, h, tilt; on(std::clamp(k,0.,1.),r,h,tilt); const double v=k*along, u=a*around+(int(std::floor(v))%2 ? .5 : 0), p=fold(u), q=fold(v), edge=std::min(1.,r/(R*.35)); const double cushion=w.tied ? std::sqrt(std::max(0.,std::sin(kPi*p)*std::sin(kPi*q))) : std::min(1.,std::min({p,1-p,q,1-q})*12); const double e=w.high*(cushion*edge-.5), c=2*kPi*a; const V n=(x*std::cos(c)+y*std::sin(c))*std::sqrt(std::max(0.,1-tilt*tilt))+z*tilt; return at+(x*std::cos(c)+y*std::sin(c))*r+z*h+n*e; };
    m.lit(1,0,.04,0); hide(m,cols,rows,0,place,[&](double a, double k) { const double v=k*along, u=a*around+(int(std::floor(v))%2 ? .5 : 0); const double one=dice(t.seed+unsigned(int(std::floor(u))%around*131+int(v)*17+int(b.kind)),7), seam=std::min({fold(u),1-fold(u),fold(v),1-fold(v)}); Colour c=mix(t.hull,t.second,.10+.25*one+(b.kind==K::Tank ? .25 : b.kind==K::Hold ? .4 : 0)); return seam<.06 ? mix(c,t.accent,.35) : c; },t.stuff(),belly,line);
    // Where folk live they look out: the wall is thinnest there, so a window is a pit as deep as the wall. As few as one for every two rooms; how, light() tells by the stuff of the wall.
    if (b.kind==K::Home) { const int n=std::clamp(int(belly*line/90),6,60), belts=std::clamp(int(line*.64/(folk*3.2)),1,5); for (int j=0;j<belts;++j) { const double mid=(.18+.64*(j+.5)/belts)*line, room=std::min(.64*line/belts,folk*1.9); light(m,t,[&](double u, double k, V& p, V& d) { double r, h, tilt; const double q=std::clamp((mid+k)/line,.02,.98), c=2*kPi*u; on(q,r,h,tilt); d=(x*std::cos(c)+y*std::sin(c))*std::sqrt(std::max(0.,1-tilt*tilt))+z*tilt; p=at+(x*std::cos(c)+y*std::sin(c))*r+z*h+d*(w.high*.45); },std::max(3,n/(belts*(hard(t) ? 1 : 3))),0,room,belly,folk,far,t.seed+unsigned(j*31+int(b.at.x*7+b.at.y*3))); } }
    (void)L;
}
/// What drives: a body, and at its end the grid out of which what is charged flies, as wide as the body lets it be.
inline void engine(Mesh& m, const Taste& t, const shape::Body& b, bool far) {
    body(m,t,b,1,far); const V z=as3(b.axis), foot=as3(b.at)-z*(b.half+b.r*.55); const double r=b.r; m.lit(.9,0,.2,0); m.turned(foot,z*-1.,{{r*.80,-r*.1},{r*1.02,r*.45},{r*1.06,r*.75},{r*.98,r*.78},{r*.90,r*.55},{r*.86,r*.42}},far ? 20 : 40,t.second,as(kBurnt)); m.lit(1,0,0,0); m.turned(foot-z*(r*.42),z*-1.,{{r*.88,0},{0,r*.02}},far ? 20 : 40,Colour{.42,.62,1,1},as(kLamp)); if (!far) for (int i=0;i<9;++i) { V x, y; frame(z,x,y); const double q=(i-4)/4.6, l=std::sqrt(std::max(0.,1-q*q))*r*.86; cord(m,foot-z*(r*.46)+x*(q*r*.88)-y*l,foot-z*(r*.46)+x*(q*r*.88)+y*l,r*.022,t.second,kBurnt); }
}
/// What drives a ship between stars: nuclei burn in the middle of a cage of coils and nothing touches them. What feeds it stands above, the coils widen behind.
inline void throat(Mesh& m, const Taste& t, const shape::Body& b, bool far) {
    const V z=as3(b.axis), at=as3(b.at); V x, y; frame(z,x,y); const double r=b.r, top=b.half+r, low=-top, mid=top*.30; const int n=far ? 20 : 44, rings=far ? 4 : 6; m.lit(1,0,.05,0); m.turned(at,z,{{r*.62,mid-r*.1},{r*.70,mid+r*.1},{r*.66,mid+(top-mid)*.55},{r*.40,top-r*.12},{0,top}},n,t.hull,as(t.stuff()));
    const auto wide=[&](double k) { return r*(.40+.56*std::pow(k,1.4)); }; for (int i=0;i<rings;++i) { const double k=double(i)/(rings-1), q=wide(k), h=mid+(low-mid)*k*.96, w=r*(.10-.03*k); std::vector<std::array<double,2>> ring; for (int s=0;s<=10;++s) { const double a=2*kPi*s/10; ring.push_back({q+w*std::cos(a),h+w*std::sin(a)}); } m.lit(.95,0,.1,0); m.turned(at,z,ring,n,i%2 ? t.second : t.accent,as(t.stuff())); }
    for (int i=0;i<5;++i) { const double a=2*kPi*(i+.5)/5; const V d=x*std::cos(a)+y*std::sin(a); limb(m,t,[&](double k) { return at+d*(wide(k)+r*.10)+z*(mid+(low-mid)*k*.96); },[&](double k) { return r*(.055-.025*k); },d,far ? 5 : 10,6,.2); }
    m.lit(1,0,0,0); m.turned(at+z*(mid-r*.12),z*-1.,{{r*.36,0},{r*.22,r*.10},{0,r*.14}},n,Colour{.55,.50,1,1},as(kLamp));
}
/// An eye: a tube with its glass deep inside, dark before it, or an ear: a dish with what listens on three stays before it.
inline void eye(Mesh& m, const Taste& t, const shape::Body& b, bool dish, bool far) {
    const V z=as3(b.axis)*-1., at=as3(b.at); const double r=b.r, h=b.half; V x, y; frame(z,x,y); const int n=far ? 24 : 56; m.lit(1,0,.02,0);
    if (dish) { for (int g:{0,1}) hide(m,n,8,0,[&](double a, double k) { if (g) a=-a; const double w=2*kPi*a, q=r*k*(1+.12*(section(t,a,1,1)-1)); return at+z*(q*q/r*.40-r*.30-(g ? 0 : r*.02))+x*(q*std::cos(w))+y*(q*std::sin(w)); },[&](double a, double k) { return g ? paint(t,a,k,2) : mix(t.second,t.accent,k*.5); },t.stuff(),r*6,r); const V focus=at+z*(r*.62); for (int i=0;i<3;++i) { const double w=2*kPi*i/3; cord(m,at+z*(r*.02)+(x*std::cos(w)+y*std::sin(w))*(r*.88),focus,r*.018,t.second,t.stuff()); } m.turned(focus,z,{{r*.10,-r*.06},{r*.12,0},{r*.08,r*.12},{0,r*.14}},16,t.accent,as(t.stuff())); m.turned(at-z*(r*.34),z*-1.,{{r*.26,-r*.04},{r*.24,r*.16},{0,r*.24}},20,t.second,as(t.stuff())); return; }
    m.turned(at,z,{{0,-h-r*.8},{r*.7,-h-r*.7},{r*.98,-h-r*.3},{r*1.0,h*.2},{r*1.03,h+r*.95},{r*.95,h+r},{r*.93,h}},n,t.hull,as(t.stuff())); m.lit(.35,0,0,0); m.turned(at,z,{{r*.93,h+r*.5},{r*.90,-h*.4}},n,Colour{.02,.02,.025,.2},as(kDark)); m.lit(1,0,0,0); m.turned(at+z*(-h*.4),z,{{r*.90,0},{r*.5,-r*.05},{0,-r*.07}},n,Colour{.10,.14,.22,1},as(kGlass)); m.lit(1,0,0,0); for (double q:{-.55,.10,.75}) m.turned(at+z*(h*q),z,{{r*1.02,-r*.05},{r*1.07,-r*.03},{r*1.07,r*.03},{r*1.02,r*.05}},n,q>0 ? t.accent : t.second,as(t.stuff()));
}
/// A craft that goes down: three feet are the fewest that stand, and they reach out as far as its middle is high.
inline void lander(Mesh& m, const Taste& t, const shape::Body& b, double folk, bool far) {
    body(m,t,b,folk,far); const V z=as3(b.axis); V x, y; frame(z,x,y); const V foot=as3(b.at)-z*(b.half+b.r*1.25); for (int i=0;i<3;++i) { const double a=2*kPi*i/3; const V d=x*std::cos(a)+y*std::sin(a), tip=foot+d*(b.r*1.35); for (double s:{-1.,1.}) { const double e=a+s*.55; cord(m,as3(b.at)-z*(b.half*.4)+(x*std::cos(e)+y*std::sin(e))*(b.r*.96),tip,b.r*.045,t.second,t.stuff()); } m.turned(tip-z*(b.r*.04),z,{{b.r*.2,0},{b.r*.17,b.r*.05},{0,b.r*.1}},12,t.accent,as(t.stuff())); }
    m.lit(.8,0,.3,0); m.turned(as3(b.at)-z*(b.half+b.r*.9),z*-1.,{{b.r*.2,0},{b.r*.34,b.r*.3},{b.r*.31,b.r*.3},{b.r*.12,0}},20,t.second,as(kBurnt)); m.lit(1,0,0,0);
}
/// A bar as thick as its load makes it: what is pulled is a cord, what is pressed is widest in the middle, for there it would bend.
/// least: from far away a rod is drawn this wide at least, or it would be a row of dots.
inline void bar(Mesh& m, const Taste& t, const shape::Bar& b, bool far, double least) {
    const V p=as3(b.a), q=as3(b.b), d=q-p; const double l=std::sqrt(dot(d,d)); if (l<.05) return; if (b.group==3) { limb(m,t,[&](double k) { return p+d*k; },[&](double) { return b.r; },std::fabs(d.z)>.9*l ? V{1,0,0} : V{0,0,1},std::clamp(int(l/1.5),8,40),16,.0); return; }
    if (!b.pressed) { m.lit(1,.5,0,0);      // .5: never thinner than a point of the picture
         cord(m,p,q,std::max({b.r,l*.00035+std::min(.02,l*.005),least*.6}),mix(t.second,t.accent,.3),t.craft==Craft::Spun ? kWeave : t.stuff()); return; }
    m.lit(1,0,0,0); const double r=std::max({b.r,std::min(.05,l*.008),least}); const V z=d*(1/l); V x, y; frame(z,x,y); const auto thick=[&](double k) { return r*(.45+.60*std::sin(kPi*std::clamp(k,0.,1.))); };
    if (t.craft==Craft::Grown || t.craft==Craft::Reef || r<.22 || l<r*24 || far) { const int rows=r<.22 ? 5 : 12, cols=r<.22 ? 7 : 11; hide(m,cols,rows,0,[&](double a, double k) { const double w=2*kPi*a, root=t.craft==Craft::Grown || t.craft==Craft::Reef ? 1+1.3*std::exp(-std::min(k,1-k)*l/(r*3)) : 1; return p+d*k+(x*std::cos(w)+y*std::sin(w))*(thick(k)*root); },[&](double a, double k) { return paint(t,a,k,3); },t.stuff(),2*kPi*r,l); return; }
    // A long one is a cage: three rods and what keeps them apart.
    const int bays=std::clamp(int(l/(r*5)),5,26); const auto rod=[&](int i, double k) { const double a=2*kPi*i/3; return p+d*k+(x*std::cos(a)+y*std::sin(a))*thick(k); }; const double thin=std::max(r*.075,.02); m.lit(1,.5,0,0); for (int j=0;j<bays;++j) for (int i=0;i<3;++i) { const double k=double(j)/bays, e=double(j+1)/bays; m.pipe(rod(i,k),rod(i,e),thin,t.second,as(t.stuff()),5); m.pipe(rod(i,k),rod((i+1)%3,j%2 ? k : e),thin*.6,mix(t.second,t.accent,.4),as(t.stuff()),4); }
}
/// A sheet between its corners, its hem drawn in between them by its own pull. bright: the side to the star.
inline void sheet(Mesh& m, const Taste& t, const shape::Sheet& s, V face, bool cool, int fine) {
    const int n=int(s.rim.size()); if (n<3) return; V mid; for (const auto& p:s.rim) mid=mid+as3(p)*(1./n); face=unit(face); double r=0; for (const auto& p:s.rim) { const V d=as3(p)-mid; r=std::max(r,std::sqrt(dot(d,d))); } const bool alive=t.craft==Craft::Grown || t.craft==Craft::Reef; const Colour lit=cool ? mix({.05,.05,.055,.4},t.hull,.15) : alive ? mix({.050,.135,.062,.6},t.glow,.05) : t.craft==Craft::Spun ? mix({.085,.080,.17,.8},t.hull,.12) : mix({.045,.085,.19,.92},t.accent,.05), back=mix(t.hull,t.second,.4);
    for (int i=0;i<n;++i) { const V a=as3(s.rim[std::size_t(i)])-mid, b=as3(s.rim[std::size_t((i+1)%n)])-mid, edge=b-a; const double len=std::sqrt(dot(edge,edge)); const V in=unit(((a+b)*.5)*-1.); const auto P=[&](double u, double v) { return mid+(a+edge*v+in*(len*s.sag*4*v*(1-v)*.5))*u+face*(cool ? 0 : r*.012*(u*u+.5*std::sin(v*kPi)*u*(1-u))); };
        for (int g:{1,-1}) { m.lit(1,1,0,0);      // 1: seen from its own side alone, for the two lie closer than the depth of a picture tells apart
             const auto base=std::uint32_t(m.points.size()); for (int j=0;j<=fine;++j) for (int k=0;k<=fine;++k) { const double u=double(j)/fine, v=double(k)/fine, U=std::max(u,.03); V d=unit(cross(P(U+.01,v)-P(U-.01,v),P(U,std::min(v+.01,1.))-P(U,std::max(v-.01,0.)))); if (dot(d,face)<0) d=d*-1.; m.point(P(u,v)-face*(g<0 ? .03 : 0),d*double(g),mix(g>0 || cool ? lit : back,t.accent,g>0 ? .0 : .1*u),camp::Stuff((g>0 && !cool) ? kSail : cool ? kDark+0 : t.stuff()),u*r,v*len); }
            const bool turn=dot(cross(a,b),face)>0; for (int j=0;j<fine;++j) for (int k=0;k<fine;++k) { const auto q=base+std::uint32_t(j*(fine+1)+k), w=std::uint32_t(fine)+1; if ((g>0)==turn) m.face(q,q+w,q+w+1,q+1); else m.face(q,q+1,q+w+1,q+w); } }
        const double hem=std::max(len*.0011,std::min(.03,len*.006)); const int steps=std::max(4,fine); m.lit(1,.5,0,0); for (int k=0;k<steps;++k) cord(m,P(1,double(k)/steps),P(1,double(k+1)/steps),hem,mix(t.second,t.accent,.5),alive ? t.stuff() : kWeave);
        // What feeds a living one runs to its corners and splits on the way; a round one has veins of its own among the bars.
        if (alive && n<12) for (int c=0;c<3;++c) { const double v=(c+.0)/3; for (int k=0;k<4;++k) cord(m,P(.03+k*.24,v*(k ? 1 : .6)),P(.03+(k+1)*.24,v),hem*(2.6-.5*k),t.second,t.stuff()); } }
}
} // namespace grown_

inline double span(const Hull& f) { return shape::span(f); }
/// part: 0 all of it, 1 all but the sheets, 2 the sheets, 3 what of 1 stays still, 4 what of it goes round with the home.
inline Mesh grown(const Taste& t, const Hull& all, double folk, int part=0, bool far=false) {
    Hull f=all; if (part>=3) { const bool round=part==4; std::erase_if(f.bodies,[&](const auto& b) { return b.turns!=round; }); std::erase_if(f.bars,[&](const auto& b) { return b.group!=2 && (b.group==1 || (b.group==3 && b.pressed))!=round; }); if (round) f.fins.clear(); part=1; }
    const double least=far ? shape::span(all)*.0011 : 0;
    using namespace grown_; using K=shape::P; Mesh m;
    if (part!=2) { for (const auto& b:f.bodies) if (b.kind==K::Engine) engine(m,t,b,far); else if (b.kind==K::Lander) lander(m,t,b,folk,far); else if (b.kind==K::Truss) throat(m,t,b,far); else if (b.kind==K::Barrel || b.kind==K::Coil) eye(m,t,b,b.kind==K::Coil,far); else body(m,t,b,folk,far); for (const auto& s:f.fins) sheet(m,t,s,as3(s.face),true,far ? 2 : 6); }
    const auto shift=[&](shape::V v) { if (!part) v.z+=f.boom; return v; }; if (part!=1) for (auto s:f.sheets) { for (auto& p:s.rim) p=shift(p); sheet(m,t,s,{0,0,1},false,far ? 4 : 10); }
    for (auto b:f.bars) { if ((b.group==2 && part==1) || (b.group!=2 && part==2)) continue; if (b.group==2) { b.a=shift(b.a); b.b=shift(b.b); } bar(m,t,b,far,least); } if (part!=1) for (auto b:shape::hub(f)) { b.a=shift(b.a); b.b=shift(b.b); bar(m,t,b,far,least); } return m;
}
/// A ship that is put together in orbit, `share` of it there already: first the bars that hold it, from the middle outwards, then what hangs in them, the great bodies first,
/// then what sheds heat, and last the sheets on their booms, for before the engines are there nothing drinks their current. next: which body comes with the next load, -1: none.
struct Raised { Hull form; int next=-1; };
inline Raised raised(const Hull& f, double share) {
    Raised o; o.form=f; auto& q=o.form; const auto far=[](const shape::Bar& b) { const V m{(b.a.x+b.b.x)/2,(b.a.y+b.b.y)/2,(b.a.z+b.b.z)/2}; return dot(m,m); }; const auto part=[&](double a, double b, std::size_t n) { return std::size_t(std::lround(std::clamp((share-a)/(b-a),0.,1.)*double(n))); };
    std::vector<shape::Bar> still, sails; for (const auto& b:f.bars) (b.group==2 ? sails : still).push_back(b); std::stable_sort(still.begin(),still.end(),[&](const auto& a, const auto& b) { return far(a)<far(b); }); std::stable_sort(sails.begin(),sails.end(),[&](const auto& a, const auto& b) { return far(a)<far(b); });
    std::stable_sort(q.bodies.begin(),q.bodies.end(),[](const auto& a, const auto& b) { return a.mass>b.mass; }); const auto bodies=part(.22,.74,q.bodies.size()); if (bodies<q.bodies.size() && share>.2) { o.next=0; std::swap(q.bodies[0],q.bodies[bodies]); auto next=q.bodies[0]; std::rotate(q.bodies.begin(),q.bodies.begin()+1,q.bodies.begin()+std::ptrdiff_t(bodies)+1); q.bodies.resize(bodies); q.bodies.push_back(next); o.next=int(bodies); } else q.bodies.resize(bodies);
    still.resize(part(-.02,.26,still.size())); q.fins.resize(part(.70,.82,q.fins.size())); sails.resize(part(.80,.90,sails.size())); q.sheets.resize(part(.88,1,q.sheets.size())); q.bars=std::move(still); q.bars.insert(q.bars.end(),sails.begin(),sails.end()); return o;
}
/// The same as a mesh: what comes next waits beside it on lines, and small craft of its people hold it. No hub before the sheets are there.
inline Mesh raising(const Taste& t, const Hull& f, double folk, double share) {
    auto q=raised(f,share); const double R=shape::span(f); if (q.next>=0) { auto& b=q.form.bodies[std::size_t(q.next)]; V out{b.at.x,b.at.y,0}; out=dot(out,out)>1 ? unit(out) : V{0,1,0}; const double away=b.r*2+7; b.at.x+=out.x*away; b.at.y+=out.y*away; }
    Mesh m=share>.9 ? grown(t,q.form,folk) : [&] { auto g=q.form; g.sheets.clear(); return grown(t,g,folk,1); }(); if (share>.8 && share<=.9) for (const auto& b:q.form.bars) if (b.group==2) { auto c=b; c.a.z+=f.boom; c.b.z+=f.boom; grown_::bar(m,t,c,false,0); }
    const auto craft=[&](V at, V to, int k) { const V z=unit(to-at); V x, y; frame(z,x,y); const double r=folk*.75; m.lit(1,0,.1,0); body(m,t,{at-z*r*1.6,z,r*3.2,r,1,kPod,k,24,18}); eyes(m,t,{at-z*r*1.6,z,r*3.2,r,1,kPod,k,24,18},6,1,.62,.8,r*.2); for (int i=0;i<4;++i) { const double a=kPi/4+i*kPi/2; const V e=x*std::cos(a)+y*std::sin(a); limb(m,t,[&](double s) { return at+z*(r*1.1+r*2.4*s)+e*(r*(.5+1.1*std::sin(kPi*s*.8))); },[&](double s) { return r*.13*(1.3-.8*s); },cross(z,e),12,8,.3); } m.lit(1,0,0,0); m.turned(at+z*(r*1.62),z,{{r*.22,0},{0,r*.1}},9,t.glow,as(kLamp)); };
    if (q.next>=0) { const auto& b=q.form.bodies[std::size_t(q.next)]; const V c=grown_::as3(b.at), in=unit(V{-c.x,-c.y,0}+V{0,0,.001}), a=unit(cross(in,V{0,0,1})); for (int g:{-1,1}) { const V w=c+V{0,0,g*b.half*.6}; craft(w+a*(g*(b.r+folk*2.6)),w,g+2); cord(m,w+in*b.r,w+in*(b.r+6+b.r),.05,t.accent,kWeave); } }
    int k=0; for (const auto& b:q.form.bars) { if (b.group || k>=5) continue; if (dice(t.seed,unsigned(1700+&b-q.form.bars.data()))<.12) { const V c=(grown_::as3(b.a)+grown_::as3(b.b))*.5; const V out=unit(V{c.x,c.y,R*.05}); craft(c+out*(folk*3.4),c,k++); } } return m;
}
} // namespace genesis::world::rocket

#pragma once
// The parts a working machine is put together of, each with the small ones that hold it, cool it, let it turn and keep hands out of it (docs/labour.md, docs/fittings.md). How large those are comes
// from src/Fittings.h; here they only get a shape. Whoever calls gives places and sizes that src/LabourForm.h has found. Metres, z up; the stuffs are those of Wares.h.
//
//   Shape s{mesh, then, trim::bodyOf(frame), ink};   s.bar(a, b, .1, .2, .1, .2, s.k.body, s.k.bo);   s.shell(...);   s.wheel(...);
#include "CraftForm.h"

namespace genesis::world::works {
namespace lb=aiverse::genesis::labour; namespace trim=aiverse::genesis::trim; namespace goods=aiverse::genesis::goods; using wain::V; using wain::Colour; using ware::Mesh; using camp::cross; using camp::dot; using camp::unit; using camp::operator+; using camp::operator-; using camp::operator*; using hamlet::operator*;
using lb::Make; using hamlet::Stuff; constexpr double kTurn=2*planet::kPi;

/// Colours and stuffs of one machine.
struct Ink { Colour body, edge, rope, screw, dark{.030,.029,.028,.3}, stone{.30,.28,.25,.1}, load{.50,.38,.16,.1}, weave{.40,.33,.22,.1}, hot{1,.24,.04,1}, soil{.27,.19,.13,.05}; Stuff bo{}, ed{}, ro{}, sc{}, dk{}, st{}, lo{}, we{}, ho{}; int made=0, screws=0; bool metal=false; double flat=.6, bears=5e7; };
/// What iron looks like bare, as it leaves the hammer; the other stuffs as wain::hueOf has them.
inline Colour bare(int make) { return make==int(Make::Iron) ? Colour{.43,.42,.41,.85} : wain::hueOf(make,{.3,.3,.3,.4}); }
/// coat: of the people whose machine it is, a. of 0: they leave it bare. Iron gets one where the air holds water, or it is eaten within years.
inline Ink ink(Make body, Make edge, const goods::Then& t, Colour coat={0,0,0,0}) {
    Ink k; k.made=int(body); k.body=bare(int(body)); k.edge=bare(int(edge)); k.rope=wain::hueOf(int(Make::Thread),{.5,.5,.4,.3}); k.bo=ware::made(body); k.ed=ware::made(edge); const bool spun=t.of(Make::Thread).price>0; k.ro=ware::made(spun ? Make::Thread : Make::Hide); if (!spun) k.rope=wain::hueOf(int(Make::Hide),{}); k.we=k.ro;
    k.screws=t.of(Make::Iron).price>0 ? int(Make::Iron) : t.of(Make::Light).price>0 ? int(Make::Light) : t.of(Make::Copper).price>0 ? int(Make::Copper) : int(Make::Timber); k.screw=bare(k.screws); k.sc=ware::made(k.screws); k.dk=ware::made(ware::kSole); k.st=ware::made(Make::Flint); k.lo=ware::made(Make::Reed); k.ho=ware::made(ware::kGlows);
    k.metal=body==Make::Iron || body==Make::Copper || body==Make::Light; k.flat=aiverse::genesis::cart::flatOf(body); k.bears=std::max(t.of(body).pa,1e6)/trim::kSafe; if (coat.r+coat.g+coat.b>0 && body==Make::Iron && t.state.ground.rainMm>120 && t.state.ground.air>.01) { k.body=coat*1.25; k.bo=ware::made(ware::kPainted); } return k;
}

struct Shape {
    Mesh& m; const goods::Then& t; trim::Body who; Ink k; ware::Built spare{}; double air=1.2;
    static constexpr double kPi=planet::kPi;
    /// Everything made from now on: how dirty it lies, how much hands and work have worn it.
    void worn(double dirt, double rubbed) { m.lit(1,0,dirt,rubbed); }
    bool pegs() const { return k.screws==int(Make::Timber); }

    // ----- what everything is made of --------------------------------------------------------------------------------------------------------------------------
    /// A bar of any section between two places; `line`: its corners round the middle, y to its left and z up, in halves of its width and depth; `flats`: which corners its two ends are shut with.
    void drawn(V a, V b, double wa, double da, double wb, double db, Colour c, Stuff s, V up, const std::vector<std::array<double,2>>& line, const std::vector<std::array<int,4>>& flats) {
        const V x=unit(b-a), y=unit(cross(up,x)), z=cross(x,y); const int n=int(line.size()); const auto P=[&](int e, int i) { const auto& q=line[std::size_t(i%n)]; return (e ? b : a)+y*((e ? wb : wa)/2*q[0])+z*((e ? db : da)/2*q[1]); };
        m.settle(); for (int i=0;i<n;++i) { m.quad(P(0,i),P(0,i+1),P(1,i+1),P(1,i),c,s); const auto &q0=line[std::size_t(i)], &q1=line[std::size_t((i+1)%n)]; if (n==8 && std::fabs(q0[0]-q1[0])>1e-6 && std::fabs(q0[1]-q1[1])>1e-6) { m.settle(); for (std::size_t j=m.light.size()>=4 ? m.light.size()-4 : 0;j<m.light.size();++j) m.light[j][3]=std::uint8_t(std::min(255,m.light[j][3]+120)); } }      // a broken edge is where all rubs
        for (const auto& f:flats) { m.quad(P(0,f[3]),P(0,f[2]),P(0,f[1]),P(0,f[0]),c,s); m.quad(P(1,f[0]),P(1,f[1]),P(1,f[2]),P(1,f[3]),c,s); }
    }
    /// A bar, deeper at one end than at the other; up: the way its depth goes. Its edges are broken, as those of all that is made by hand or drawn through a die.
    void bar(V a, V b, double wa, double da, double wb, double db, Colour c, Stuff s, V up={0,0,1}) {
        const double cut=std::clamp(.0035/std::max(std::min({wa,wb,da,db}),1e-4)*2,.03,.22), u=1-cut*std::min(1.,std::min(wa,da)/std::max(wa,1e-6)), v=1-cut*std::min(1.,std::min(wa,da)/std::max(da,1e-6));
        drawn(a,b,wa,da,wb,db,c,s,up,{{1,-v},{1,v},{u,1},{-u,1},{-1,v},{-1,-v},{-u,-1},{u,-1}},{{0,1,2,7},{7,2,3,6},{6,3,4,5}});
    }
    /// Heads of bolts, or pegs, in a row or a field on a face.
    void heads(V at, V out, V along, V over, int n, int rows, double apart, double wide, double r) { ware::Shop shop{spare,t}; for (int i=0;i<n;++i) for (int j=0;j<rows;++j) head(at+along*(apart*(i-(n-1)*.5))+over*(wide*(rows>1 ? j/double(rows-1)-.5 : 0)),out,r); }
    void head(V at, V out, double r) { if (pegs()) m.turned(at-out*(r*.2),out,{{r,0},{r*.9,r*.7},{0,r*.8}},7,k.screw,k.sc); else { m.turned(at,out,{{r*1.5,0},{r*1.5,r*.18},{r*1.05,r*.2}},12,k.screw,k.sc); m.turned(at,out,{{r,0},{r,r*.8},{r*.86,r*.95},{0,r*.95}},6,k.screw,k.sc); } }
    /// How large a bolt has to be of which so many hold what a bar of this section bears.
    double bolt(double wide, double deep, int many) const { const double newton=k.bears*.35*wide*deep*.25; return std::clamp(std::sqrt(4*newton/many/(kPi*.6*std::max(t.stuff[std::size_t(k.screws)].pa,1e6)/trim::kSafe))/2,.0035,.017); }
    /// A beam that is bent: what is drawn or rolled has its stuff where the bending pulls, at its upper and lower side, and stiffening leaves between them; what has grown is full.
    void beam(V a, V b, double wa, double da, double wb, double db, Colour c, V up={0,0,1}, bool held=true) {
        const V d=b-a, x=unit(d), y=unit(cross(up,x)), z=cross(x,y); const double L=std::sqrt(dot(d,d)), w=std::min(wa,wb), h=std::min(da,db); const bool open=k.metal && h>.085 && w>.035;
        if (open) { const double f=1-2*std::clamp(.0045/h+.05,.06,.16), g=std::clamp(.005/w+.05,.10,.3); drawn(a,b,wa,da,wb,db,c,k.bo,up,{{1,-1},{1,-f},{g,-f},{g,f},{1,f},{1,1},{-1,1},{-1,f},{-g,f},{-g,-f},{-1,-f},{-1,-1}},{{0,1,10,11},{2,3,8,9},{4,5,6,7}});
            const int ribs=std::min(14,int(L/std::max(3.2*h,.35))); for (int i=1;i<=ribs;++i) { const double u=double(i)/(ribs+1); const V at=a+d*u; const double hh=(da+(db-da)*u)/2*f, ww=(wa+(wb-wa)*u)/2; for (int s:{-1,1}) m.block(at+y*(s*ww*(1+g)*.5),{.0035,ww*(1-g)*.48,hh},c,k.bo,x,y,.001); } }
        else bar(a,b,wa,da,wb,db,c,k.bo,up);
        if (held && L>.25 && h>.03) ends(a,b,wa,da,wb,db,c,up);
    }
    /// How the two ends of a bar are held, by what it is of: a plate with bolts, pegs and a lashing, a sleeve that is glued on; what has grown thickens.
    void ends(V a, V b, double wa, double da, double wb, double db, Colour c, V up={0,0,1}) {
        const V d=b-a, x=unit(d), y=unit(cross(up,x)), z=cross(x,y); const double L=std::sqrt(dot(d,d)); const auto how=trim::joint(t,Make(k.made),std::clamp(std::min(wa,wb)*.12,.002,.012),2e5).how;
        for (int e=0;e<2;++e) { const double w=e ? wb : wa, h=e ? db : da, in=std::min(.62*h+.02,L*.22); const V at=(e ? b : a)+x*((e ? -1 : 1)*in);
            if (how==trim::Join::Rivet || how==trim::Join::Weld) { const double r=bolt(w,h,4), th=std::clamp(h*.05,.004,.012); for (int s:{-1,1}) { m.block(at+y*(s*(w/2+th/2)),{std::min(h*.6,L*.2),th/2,h*.40},c*.96,k.bo,x,y,.002); heads(at+y*(s*(w/2+th)),y*double(s),x,z,2,2,std::min(h*.62,L*.2),h*.46,r); } }
            else if (how==trim::Join::Peg || how==trim::Join::Stitch) { const double r=std::clamp(std::min(w,h)*.10,.005,.016); if (!pegs()) { for (int s:{-1,1}) { m.block(at+y*(s*(w/2+.002)),{std::min(h*.62,L*.2),.002,h*.22},k.screw,k.sc,x,y,.001); heads(at+y*(s*(w/2+.004)),y*double(s),x,z,2,1,std::min(h*.7,L*.2),0,r*.8); } } else { for (int s:{-1,1}) heads(at+y*(s*w/2),y*double(s),x,z,2,1,std::min(h*.5,L*.15),0,r);
                    const double rr=.005; for (int q=0;q<6;++q) { const V o=at+x*((e ? -1 : 1)*(.4*h+q*rr*1.9)); const V p[4]{o+y*(w/2+rr*.6)+z*(h/2+rr*.6),o-y*(w/2+rr*.6)+z*(h/2+rr*.6),o-y*(w/2+rr*.6)-z*(h/2+rr*.6),o+y*(w/2+rr*.6)-z*(h/2+rr*.6)}; for (int i=0;i<4;++i) m.pipe(p[i],p[(i+1)%4],rr,k.rope*(.85+.05*(q%3)),k.ro,6); } } }
            else if (how==trim::Join::Bond) { const V o=(e ? b : a), q=o+x*((e ? -1 : 1)*std::min(1.5*h,L*.25)); bar(o,q,w*1.10+.003,h*1.08+.003,w*1.05+.002,h*1.04+.002,c*1.15,k.bo,up); }
            else { const V o=(e ? b : a), q=o+x*((e ? -1 : 1)*std::min(1.4*h,L*.25)); bar(o,q,w*1.35,h*1.30,w*1.01,h*1.01,c*.95,k.bo,up); } }
    }
    void rope(V a, V b, double r, double sag, Colour c, Stuff s) { constexpr int N=14; std::vector<V> p; for (int i=0;i<=N;++i) { const double u=double(i)/N; V q=a*(1-u)+b*u; q.z-=sag*4*u*(1-u); p.push_back(q); } tube(p,r,c,s,8); }
    /// A round tube along points, bent without a break.
    void tube(const std::vector<V>& way, double r, Colour c, Stuff s, int sides=10, double broad=1) {
        if (way.size()<2) return; const int n=int(way.size())-1; const auto base=std::uint32_t(m.points.size()); double l=0; for (int j=0;j<=n;++j) { const V p=way[std::size_t(j)], d=unit(way[std::size_t(std::min(j+1,n))]-way[std::size_t(std::max(j-1,0))]), y=unit(dot(m.lead,m.lead)>0 && std::fabs(dot(m.lead,d))<.97 ? cross(m.lead,d) : std::fabs(d.z)<.97 ? cross(V{0,0,1},d) : V{0,1,0}), z=cross(d,y); if (j) { const V e=p-way[std::size_t(j-1)]; l+=std::sqrt(dot(e,e)); } for (int i=0;i<=sides;++i) { const double a=kTurn*i/sides; m.point(p+y*(r*broad*std::cos(a))+z*(r*std::sin(a)),unit(y*(std::cos(a)/broad)+z*std::sin(a)),c,camp::Stuff(s),a*r,l); } }
        for (int j=0;j<n;++j) for (int i=0;i<sides;++i) { const auto a=base+std::uint32_t(j*(sides+1)+i); m.face(a,a+1,a+std::uint32_t(sides)+2,a+std::uint32_t(sides)+1); }
        for (int e=0;e<2;++e) { const V p=way[std::size_t(e ? n : 0)], d=unit(e ? way[std::size_t(n)]-way[std::size_t(n-1)] : way[0]-way[1]); const auto o=m.point(p,d,c,camp::Stuff(s),0,0); std::uint32_t last=0; for (int i=0;i<=sides;++i) { const auto& q=m.points[base+std::uint32_t(e ? n*(sides+1)+i : i)]; const auto j=m.point({q.x,q.y,q.z},d,c,camp::Stuff(s),0,0); if (i) m.index.insert(m.index.end(),{o,e ? last : j,e ? j : last}); last=j; } }
    }
    static std::vector<V> bent(std::vector<V> p, double r, int n=6) { std::vector<V> o{p.front()}; for (std::size_t i=1;i+1<p.size();++i) { const V a=p[i-1]-p[i], b=p[i+1]-p[i]; const double q=std::min({r,std::sqrt(dot(a,a))*.48,std::sqrt(dot(b,b))*.48}); const V s=p[i]+unit(a)*q, e=p[i]+unit(b)*q; for (int k=0;k<=n;++k) { const double u=double(k)/n; o.push_back(s*((1-u)*(1-u))+p[i]*(2*u*(1-u))+e*(u*u)); } } o.push_back(p.back()); return o; }

    // ----- what turns ---------------------------------------------------------------------------------------------------------------------------------------------
    void disc(V at, V axis, double r, double w, Colour c, Stuff s, int sides=40) { const double e=std::min({.004,w*.2,r*.2}); m.turned(at,axis,{{0,-w/2},{r-e,-w/2},{r,-w/2+e},{r,w/2-e},{r-e,w/2},{0,w/2}},sides,c,s); }
    /// Bolts in a ring on the face of what turns; turn: how far it has.
    void ring(V at, V axis, double r, double bolt_, double turn, int n=0) { const V x=unit(cross(std::fabs(axis.z)<.9 ? V{0,0,1} : V{1,0,0},axis)), y=cross(axis,x); if (!n) n=std::clamp(int(kTurn*r/(bolt_*7)),3,16); for (int i=0;i<n;++i) { const double a=turn+kTurn*i/n; head(at+x*(r*std::cos(a))+y*(r*std::sin(a)),axis,bolt_); } }
    /// A wheel pulled on to an axle: a rim, arms as many as were found or a full disc, a hub with its bolts; what goes over soft ground has bars across it. Turned about y.
    void wheel(V at, double r, double w, double rim, double hub, double spoke, int spokes, double turn, Colour c, bool grips) {
        const V Y{0,1,0}; worn(.8,.25); m.turned(at,Y,{{r-rim,-w/2},{r-rim*.25,-w/2},{r,-w*.42},{r,w*.42},{r-rim*.25,w/2},{r-rim,w/2},{r-rim*1.1,w*.40},{r-rim*1.1,-w*.40},{r-rim,-w/2}},72,c,k.bo); const double web=std::max(w*.09,.008);
        if (grips) { const int n=std::clamp(int(kTurn*r/.17),12,48); const double high=std::clamp(.035*r,.010,.035); for (int i=0;i<n;++i) { const double a=turn+kTurn*(i+.5)/n; const V d{std::cos(a),0,std::sin(a)}, f{-std::sin(a),0,std::cos(a)}; bar(at+d*(r+high*.45)-Y*(w*.46)-f*(w*.10),at+d*(r+high*.45)+Y*(w*.46)+f*(w*.10),high*1.1,high,high*1.1,high,c*.9,k.bo,d); } }
        worn(.55,.1); if (!spokes) { m.turned(at,Y,{{hub*.9,-web},{r-rim*.9,-web},{r-rim*.9,web},{hub*.9,web}},56,c*.95,k.bo); const int n=std::clamp(int(kTurn*(r+hub)/2/.22),5,14); for (int i=0;i<n;++i) { const double a=turn+kTurn*i/n; const V d{std::cos(a),0,std::sin(a)}; for (int s:{-1,1}) bar(at+d*(hub*1.05)+Y*(s*(web+.012)),at+d*(r-rim)+Y*(s*(web+.006)),.008,.026,.008,.012,c*.9,k.bo,Y); } }
        for (int i=0;i<spokes;++i) { const double a=turn+kTurn*i/spokes; const V d{std::cos(a),0,std::sin(a)}; bar(at+d*(hub*.8),at+d*(r-rim*.8),w*.45,spoke*2.4,w*.35,spoke*1.7,c*.95,k.bo,Y); }
        worn(.5,.4); const double bw=w*1.14, br=std::clamp(hub*.11,.004,.012); m.turned(at,Y,{{0,-bw/2},{hub*.93,-bw/2},{hub,-bw/2+.006},{hub,bw/2-.006},{hub*.93,bw/2},{0,bw/2}},36,c*.8,k.bo); for (int s:{-1,1}) { ring(at+Y*(s*bw/2),Y*double(s),hub*.68,br,turn); m.turned(at+Y*(s*bw/2),Y*double(s),{{hub*.42,0},{hub*.42,.018},{hub*.34,.03},{0,.034}},24,k.screw,k.sc); }
    }
    /// Where an axle runs: a housing in two halves, held down by two bolts, with a nipple for its grease; foot: the way to what it stands on.
    void bearing(V at, V axis, double axle, double newton, Colour c, V foot={0,0,-1}, double down=0) {
        const double r=1.75*axle+.008, l=std::clamp(trim::bearing(newton,axle),1.2*axle,3*axle+.02); const V f=unit(foot), side=unit(cross(axis,f)); worn(.7,.15); m.turned(at-axis*(l/2),axis,{{axle*1.02,0},{r*.82,0},{r,l*.12},{r,l*.88},{r*.82,l},{axle*1.02,l}},28,c,k.bo); const double h=std::max(down,r*1.05); m.block(at+f*(h*.5),{l*.42,r*.86,h*.5},c,k.bo,axis,side,.004); m.block(at+f*(h-.006),{l*.5,r*1.75,.007},c*.95,k.bo,axis,side,.002); for (int s:{-1,1}) head(at+f*(h-.013)+side*(s*r*1.38),f*-1.,std::clamp(axle*.22,.004,.012)); for (int s:{-1,1}) head(at-f*(r*.45)+side*(s*r*.93),f*-1.,std::clamp(axle*.18,.0035,.010)); if (!pegs()) m.turned(at-f*(r*.97),f*-1.,{{.005,0},{.005,.010},{.003,.012},{.004,.018},{0,.02}},8,k.screw,k.sc);
    }
    /// What keeps hands off something that turns fast: a cage of wire round the upper side of it, held at the ends. pace: m/s of its rim.
    void guard(V at, double r, double w, double pace, double foot=-1) {
        if (pace<.5*kTurn || k.screws==int(Make::Timber)) return; const V Y{0,1,0}; const double R=r+.03+who.gripM, wire=.004; const int hoops=std::clamp(int(w/(2.2*who.gripM))+2,2,7), cross_=std::clamp(int(kPi*1.15*R/(5*who.gripM)),5,22); worn(.35,.1); const auto P=[&](double u, double y) { const double a=-.24+(kPi+.48)*u; return at+V{R*std::cos(a),y,R*std::sin(a)}; };
        for (int h=0;h<hoops;++h) { std::vector<V> p; for (int i=0;i<=22;++i) p.push_back(P(i/22.,(w+.05)*(h/double(hoops-1)-.5))); tube(p,h==0 || h==hoops-1 ? wire*1.7 : wire,k.screw,k.sc,6); } for (int i=0;i<=cross_;++i) m.pipe(P(double(i)/cross_,-(w+.05)/2),P(double(i)/cross_,(w+.05)/2),wire,k.screw,k.sc,6);
        for (int s:{-1,1}) for (double u:{0.,1.}) { const V p=P(u,s*(w+.05)/2); if (foot>=0) m.pipe(p,{p.x,p.y,foot},wire*1.7,k.screw,k.sc,6); }
        for (int s:{-1,1}) { for (int e=1;e<4;++e) { std::vector<V> p; for (int i=0;i<=18;++i) { const double a=-.24+(kPi+.48)*i/18; p.push_back(at+V{R*e/4*std::cos(a),s*(w+.05)/2,R*e/4*std::sin(a)}); } tube(p,wire*.8,k.screw,k.sc,5); } for (int i=0;i<=6;++i) { const double a=-.24+(kPi+.48)*i/6; m.pipe(at+V{R*.25*std::cos(a),s*(w+.05)/2,R*.25*std::sin(a)},at+V{R*std::cos(a),s*(w+.05)/2,R*std::sin(a)},wire*.8,k.screw,k.sc,5); } }
    }

    // ----- what is shut in ----------------------------------------------------------------------------------------------------------------------------------------
    /// A housing of sheets: how far its corners are drawn in follows from its stuff. Its sheets are as large as two can lift, they meet in seams, ribs stand where it would drum, one side opens for whoever mends it, and slits let its heat out.
    void shell(V at, double l, double w, double h, Colour c, double watts=0) {
        const double p=2.4+10*k.flat*k.flat, thick=std::clamp(.004*std::cbrt(l*w*h),.0012,.006); const auto pw=[&](double v) { return std::copysign(std::pow(std::fabs(v),2/p),v); }; const auto P=[&](double u, double v, double out=0) { const double a=kTurn*u, b=kPi*(v-.5); return V{at.x+(l/2+out)*pw(std::cos(b))*pw(std::cos(a)),at.y+(w/2+out)*pw(std::cos(b))*pw(std::sin(a)),at.z+h/2+(h/2+out)*pw(std::sin(b))}; };
        const auto N=[&](V q) { const auto e=[&](double v, double r) { v=std::clamp(v/r,-1.,1.); return std::copysign(std::pow(std::fabs(v),p-1),v)/r; }; return unit({e(q.x-at.x,l/2),e(q.y-at.y,w/2),e(q.z-at.z-h/2,h/2)}); };
        const auto even=[&](double u) { const double q=u*4, i=std::floor(q); double f=q-i; f=.5+.5*std::copysign(std::pow(std::fabs(2*f-1),.62),2*f-1); return (i+f)/4; };      // points crowd where it bends
        worn(.5,.1); constexpr int A=80, B=36; const auto base=std::uint32_t(m.points.size()); for (int j=0;j<=B;++j) for (int i=0;i<=A;++i) { const V q=P(even(double(i)/A+.125)-.125,j/double(B)); m.point(q,N(q),c,camp::Stuff(k.bo),q.x+q.y,q.z); } for (int j=0;j<B;++j) for (int i=0;i<A;++i) { const auto q=base+std::uint32_t(j*(A+1)+i); m.face(q,q+1,q+A+2,q+A+1); }
        // A line laid on it across its length, a finger wide: the lap of two sheets with what holds them, or a rib.
        const auto over=[&](double x, double lap, double high, const trim::Joint* j) { const double cx=std::clamp((x-at.x)/(l/2),-.98,.98), in=std::pow(1-std::pow(std::fabs(cx),p),1/p); const auto Q=[&](double a, double out) { return V{0,(w/2*in+out)*pw(std::cos(a)),(h/2*in+out)*pw(std::sin(a))}; }; m.sheet(72,2,[&](double u, double v) { const V q=Q(-kPi*.02+kPi*1.04*u,high*(v>.2 && v<.8 ? 1 : .1)); return V{x+(.5-v)*lap,at.y+q.y,at.z+h/2+q.z}; },c*.97,k.bo);
            if (j && (j->how==trim::Join::Rivet || j->how==trim::Join::Peg)) { const double round=kPi*(w+h)/4*in*1.1; const int n=std::min(60,int(round/std::max(j->pitchM,.03))); for (int i=1;i<n;++i) { const double a=kPi*even(double(i)/n*.5)*2; const V q=Q(a,high), e=Q(a+.01,high)-Q(a-.01,high); m.turned({x,at.y+q.y,at.z+h/2+q.z},unit(V{0,e.z,-e.y}),{{j->acrossM*.95,0},{j->acrossM*.8,j->acrossM*.35},{0,j->acrossM*.6}},7,c,k.bo); } } };
        const auto lay=trim::sheet(t,Make(k.made),thick,who); const auto j=trim::joint(t,Make(k.made),thick,3000); const int cuts=std::clamp(int(std::ceil(l/std::max(lay.longM,.3))),1,6); for (int i=1;i<cuts;++i) over(at.x+l*(double(i)/cuts-.5),std::clamp(j.lapM,.02,.05),.0025,&j); const double far=trim::hoops(t,Make(k.made),thick,900); const int ribs=std::clamp(int(l/far),0,7); for (int i=0;i<ribs;++i) { const double x=at.x+l*((i+.5)/ribs-.5); bool free=true; for (int e=1;e<cuts;++e) free&=std::fabs(x-at.x-l*(double(e)/cuts-.5))>.06; if (free && std::fabs(x-at.x)<l*.42) over(x,.028,.010,nullptr); }
        // The door on its left, and slits for as much air as takes its heat along.
        const double dw=std::min(.62*l,.9*who.reachM), dh=std::min(.55*h,.6*who.reachM), y=at.y+w/2; for (int s:{1,-1}) { const V o{at.x-(s>0 ? .05 : 0)*l,s>0 ? y : at.y-w/2,at.z+h*.52}, X{1,0,0}, Z{0,0,1}, n{0,double(s),0};
            if (s>0) { m.block(o+n*.004,{dw/2,.006,dh/2},c*1.04,k.bo,X,n,.004); std::vector<V> q; const double cr=.03; for (const V e:{V{-1,0,-1},V{1,0,-1},V{1,0,1},V{-1,0,1},V{-1,0,-1},V{1,0,-1}}) q.push_back(o+n*.008+X*(e.x*(dw/2-.012))+Z*(e.z*(dh/2-.012))); auto r=bent(q,cr); tube(r,.0045,c*.8,k.bo,6); const auto hang=trim::hinge(t,k.screws,dw*dh*thick*t.stuff[std::size_t(k.made)].dense,dw,dh,9.8,300); for (int i=0;i<hang.many;++i) { const V a=o+n*.012+X*(-dw/2)+Z*(dh*(hang.many==2 ? .56*i-.28 : .36*i-.36)); m.pipe(a-Z*.03,a+Z*.03,.007,k.screw,k.sc,10); m.block(a+X*.025-n*.003,{.024,.002,.02},k.screw,k.sc,X,n,.001); head(a+X*.032,n,.0035); } worn(.3,1); const double g=std::clamp(who.gripM,.008,.03); const V a=o+n*.008+X*(dw/2-.05); tube(bent({a-Z*(2.6*g),a-Z*(2.6*g)+n*(1.9*g),a+Z*(2.6*g)+n*(1.9*g),a+Z*(2.6*g)},g),g*.42,k.screw,k.sc,10); worn(.5,.1); }
            else if (watts>0) { const int n_=std::clamp(int(h*.5/.035),4,12); for (int i=0;i<n_;++i) { const V a=o+Z*((i-(n_-1)*.5)*.034); m.block(a+n*.006,{dw*.42,.003,.013},c*.9,k.bo,X,unit(n+Z*.8),.001); m.block(a+n*.0006-Z*.004,{dw*.42,.001,.010},k.dark*.4,k.dk,X,n,0); } } }
        for (int s:{-1,1}) for (int e:{-1,1}) { const V f{at.x+e*l*.36,at.y+s*w*.42,at.z+.012}; m.block(f,{.045,.035,.016},c*.85,k.bo,{1,0,0},{0,1,0},.003); head(f+V{0,s*.014,.016},{0,0,1},.007); }
        if (!pegs() && l>.5) { worn(.3,.6); const V a{at.x,at.y,at.z+h}; tube(bent({a-V{.045,0,.012},a+V{-.045,0,.045},a+V{.045,0,.045},a+V{.045,0,-.012}},.04),.008,k.screw,k.sc,10); worn(.5,.1); }      // it is lifted by this
    }
    /// A vessel for what drives it: a round one, straps round it, a mouth with its lid, a tap and a pipe.
    void vessel(V a, V axis, double r, double l, Colour c, bool lies) {
        worn(.5,.12); std::vector<std::array<double,2>> line; for (int e=0;e<=9;++e) line.push_back({r*std::sin(kPi/2*e/9),r*.6*(1-std::cos(kPi/2*e/9))}); for (int e=9;e>=0;--e) line.push_back({r*std::sin(kPi/2*e/9),l-r*.6*(1-std::cos(kPi/2*e/9))}); m.turned(a,axis,line,48,c,k.bo); for (double u:{.24,.76}) { m.turned(a+axis*(l*u-.018),axis,{{r*1.002,0},{r*1.002+.006,.002},{r*1.002+.006,.034},{r*1.002,.036}},48,k.screw,k.sc); }
        const auto j=trim::joint(t,Make(k.made),.003,2e4); for (double u:{.10,.5,.90}) if (j.how==trim::Join::Weld || k.metal) m.turned(a+axis*(l*u-.006),axis,{{r*1.001,0},{r+.004,.003},{r+.004,.009},{r*1.001,.012}},48,c*.85,k.bo);
        const V up=lies ? V{0,0,1} : axis, m0=lies ? a+axis*(l*.38)+up*(r*.99) : a+axis*(l*.995); worn(.3,.8); m.turned(m0,up,{{.05,-.01},{.05,.018},{.058,.02},{.058,.045},{.05,.052},{0,.055}},20,k.screw,k.sc); ring(m0+up*.0,up,.075,.0045,0,6);
    }
    /// Sheets that stand in the wind and give heat away: as many as it takes.
    void fins(V at, double l, double w, double h, double coolM2) { if (coolM2<=.05) return; const int n=std::clamp(int(std::ceil(coolM2/(2*h*l))),6,44); w=std::min(w,n*.045); worn(.7,0); for (int s=0;s<n;++s) m.block({at.x,at.y+w*((s+.5)/n-.5),at.z},{l/2,.0014,h/2},k.dark*3,k.metal ? k.bo : k.sc,{1,0,0},{0,1,0},0); const int pipes=std::clamp(int(h/.12),2,7); for (int i=0;i<pipes;++i) for (double x:{-.25,.25}) m.pipe({at.x+x*l,at.y-w/2-.02,at.z+h*((i+.5)/pipes-.5)},{at.x+x*l,at.y+w/2+.02,at.z+h*((i+.5)/pipes-.5)},.009,wain::hueOf(int(Make::Copper),k.dark),ware::made(Make::Copper),8); for (int e:{-1,1}) { m.block({at.x,at.y,at.z+e*h/2},{l/2+.006,w/2+.02,.014},k.body*.85,k.bo,{1,0,0},{0,1,0},.004); m.block({at.x,at.y+e*(w/2+.02),at.z},{l/2+.006,.012,h/2},k.body*.85,k.bo,{1,0,0},{0,1,0},.004); } }
    /// A drum that turns something: as large as its turning asks, with fins for its heat, and the wire that feeds it.
    void motor(V at, V out, double watts, double turnsS, V from) { const auto d=trim::drive(t,watts,turnsS,air,2); ware::Shop shop{spare,t}; const auto p=spare.solid.points.size(), i0=spare.solid.index.size(); spare.solid.lit(1,0,.6,.1); shop.drive(d,at,out,k.screws); spare.solid.settle(); m.settle(); const auto to=std::uint32_t(m.points.size()); m.points.insert(m.points.end(),spare.solid.points.begin()+std::ptrdiff_t(p),spare.solid.points.end()); m.light.insert(m.light.end(),spare.solid.light.begin()+std::ptrdiff_t(p),spare.solid.light.end()); for (std::size_t q=i0;q<spare.solid.index.size();++q) m.index.push_back(spare.solid.index[q]-std::uint32_t(p)+to); cable(at+out*(d.longM*.5)+V{0,0,d.acrossM*.5},from,watts,.10); }
    void cable(V a, V b, double watts, double sag) { worn(.6,.1); const V c=(a+b)*.5-V{0,0,sag}; std::vector<V> p; for (int i=0;i<=18;++i) { const double u=i/18.; p.push_back(a*((1-u)*(1-u))+c*(2*u*(1-u))+b*(u*u)); } tube(p,std::max(trim::cable(watts),.004)*1.8,k.dark,k.dk,8); for (const V q:{a,b}) m.turned(q-V{0,0,.012},{0,0,1},{{0,0},{.016,0},{.016,.024},{0,.026}},10,k.screw,k.sc); }
    /// Where somebody sits: by their body, looking along `look` (1 or -1 of x); before them what they steer by, within their reach. Gives the place of the sitting bones over `at`.
    double seat(V at, double look, double g, double wide) {
        const auto s=trim::seat(t,who,g,k.made,wide); const double w=s.wide/2, d=s.deep/2, hi=s.high; const auto X=[&](double x) { return at.x+look*x; }; const V hip{X(-d*.85),at.y,at.z+hi-.01}, top{X(-d*.85-std::sin(s.lean)*s.back),at.y,at.z+hi+std::cos(s.lean)*s.back}; worn(.4,.3);
        for (int e:{-1,1}) { const V y{0,e*w,0}; tube(bent({V{X(d),at.y,at.z}+y,V{X(d*1.05),at.y,at.z+hi}+y,hip+y,top+y},.09,8),std::max(s.tubeM,.007),k.body*.85,k.bo,10); m.pipe(hip+y,V{X(-d*.5),at.y,at.z}+y,std::max(s.tubeM,.007),k.body*.85,k.bo,10); for (const V f:{V{X(d),at.y,at.z}+y,V{X(-d*.5),at.y,at.z}+y}) { m.block(f+V{0,0,.004},{.03,.025,.004},k.body*.8,k.bo,{1,0,0},{0,1,0},.001); head(f+V{.017,0,.008},{0,0,1},.0045); } }
        for (const V q:{V{X(d*.95),at.y,at.z+hi},hip,top}) m.pipe(q-V{0,w,0},q+V{0,w,0},std::max(s.tubeM,.007)*.9,k.body*.85,k.bo,10); worn(.4,.7);
        m.sheet(24,34,[&](double u, double v) { const double y=(look>0 ? 1-2*u : 2*u-1)*w, sag=1-std::pow(std::fabs(2*u-1),2.4); V q; if (v<.45) { const double e=v/.45; const V f{X(d*.95),at.y,at.z+hi+.008}; q=f+(hip-f)*e; q.z-=.03*sag*std::sin(kPi*std::min(e*1.1,1.)); } else { const double e=(v-.45)/.55; q=hip+(top-hip)*e; q.x-=look*.03*sag*std::sin(kPi*std::min(1.,.12+e)); } q.y=at.y+y; return q; },k.weave,k.we);
        // They sit with their legs before them, as on the ground, so there is a board for the feet as high as the seat.
        worn(.8,.7); const double from=.24*who.tallM, to=.50*who.tallM, plate=.004; m.block({X((from+to)/2),at.y,at.z+hi-plate},{(to-from)/2,w*.95,plate},k.body*.8,k.bo,{1,0,0},{0,1,0},.001); for (int i=0;i<7;++i) m.block({X(from+(to-from)*(i+.5)/7),at.y,at.z+hi+.0015},{.004,w*.90,.0025},k.body*.75,k.bo,{1,0,0},{0,1,0},.0008); worn(.6,.2);
        for (int e:{-1,1}) { const V y{0,e*w*.85,0}; m.pipe(V{X(d),at.y,at.z+.05}+y,V{X(to-.03),at.y,at.z+hi-.012}+y,std::max(s.tubeM,.007),k.body*.85,k.bo,10); m.pipe(V{X(from),at.y,at.z+hi-.012}+y,V{X(to-.02),at.y,at.z+hi-.012}+y,std::max(s.tubeM,.007)*.8,k.body*.85,k.bo,10); }
        const double reach=.72*who.reachM, g_=std::clamp(who.gripM,.006,.03); for (int e:{-1,1}) { const V foot{X(reach*.95),at.y+e*w*.72,at.z+.02}, grip{X(reach*.80),at.y+e*w*.62,at.z+hi+.20*who.tallM}; worn(.5,.3); m.turned(foot-V{0,0,.02},{0,0,1},{{.035,0},{.035,.01},{.022,.03},{.020,.05},{0,.055}},18,k.dark,k.dk); m.pipe(foot,grip,std::max(g_*.4,.006),k.screw,k.sc,10); worn(.2,1); m.turned(grip-unit(grip-foot)*(g_*1.5),unit(grip-foot),{{g_*.5,0},{g_*.8,g_*.4},{g_*.9,g_*2},{g_*.65,g_*3.4},{g_*.3,g_*4},{0,g_*4.1}},16,k.dark*1.3,k.dk); }
        return hi;
    }
};
} // namespace genesis::world::works

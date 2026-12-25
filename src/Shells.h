#pragma once
// GENESIS, houses of one skin. Nobody told Rooms.h or Hollows.h that a wall ends where a roof begins, but both have a wall and a cover, so that is what they find. Here there
// is neither: a house is shoots, hollow or not. A shoot goes from the ground or from another shoot along a line that may bend and curl, and has at every place on it a
// width, a thickness and a stuff. Where the width is nothing it is a rod; where it is wide it is a room; where it is still open at its end there is a mouth.
// All hollows are taken out of all matter, so shoots that meet share their inside. Nothing here is called a dome, a vase, a cap, a horn or a snail.
//
//   auto s=shells::site(cells_site);                          // adds what hands can hang and see through; s.body.flies: comes in from the air
//   const auto all=shells::find(s,shells::block(s),seed);     // the best house of every look that pays, best first
//   shells::Form f(s,all[0].plan);  f.at(x,y,z,stuff)         // metres to the matter, below 0 inside, for a scene;  f.part(x,y,z): what of the house is there
//   shells::mass(s,all[0].plan,seed)                          // in cells (Mass.h)
//
// What a house is worth says cells::judge(), as for all others, and the weather that cells do not see (weathered()): rain that washes earth away, air that goes
// through it by wind and warmth, beasts that do not reach a high threshold.
//
// The search keeps the best of every look side by side (how slender, how much wider above than at the foot, open above or shut, leaning or upright, one shoot or more), and
// changes any of them into any other. So it answers two questions: what is best, and what being different costs. Which of the good ones they take is for their taste.
//
// Rough: cells a fifth of a body; stairs are ledges that go round outside, a cell high. No engine, no files. The same numbers give the same thing.
#include "Cells.h"

namespace aiverse::genesis::shells {
using cells::Block; using cells::Fields; using cells::Site; using cells::Stuff; using cells::Verdict; using fabric::Kind; using shelter::kPi;

inline constexpr int kRings=6, kShoots=5, kGaps=7;
/// Lengths in metres. on: the shoot it comes out of, -1 the ground; from: how far along that, 0..1; x, y: its foot on the ground. yaw: which way it leans, lean: from upright at the foot, bend: how much more
/// of it at the end, curl: how far it turns about the upright on its way, all in radians. wide: half the width inside, evenly along it, less than nothing: a rod. flat: how much narrower across the way it leans.
struct Shoot { int on=-1; double from=.5, x=0, y=0, yaw=0, lean=0, bend=0, curl=0, longM=3, flat=1; std::array<double,kRings> wide{1.5,1.5,1.5,1.2,.7,-.1}; double thick=.3, thin=.3; int folds=0; double fold=0; int stuff=0, upper=0; double turns=1.1; };      // thick, thin: at the foot and at the end; folds: how many run along it, fold: how deep, share of the width; stuff: up to `turns` of the way, from there on `upper`; both numbers in Site::have
/// A way through the skin of a shoot: at `up` metres over the ground or, up<0, at its floor; to which side; half as wide, half as high; in: what hangs or stands in it, 0 nothing.
struct Gap { int of=0; double up=-1, yaw=0, r=.4, high=.7; int in=0; };
/// What one stands on where the foot is no floor, and the ledge that leads up to it outside.
struct Deck { int of=0; double z=0; int stuff=0; bool ledge=false; double way=1; };
struct Plan { std::vector<Shoot> shoots; std::vector<Gap> gaps; std::vector<Deck> decks; };
enum class Part : std::uint8_t { None, Wall, Upper, Rim, Rod, Floor, Ledge, Fitted };

struct Ring { double x=0, y=0, z=0, r=0, t=0, ax=0, ay=0, az=1; };
/// The matter of a plan as a distance.
struct Form {
    static constexpr int kSteps=15; const Site* site; Plan plan; std::vector<std::array<Ring,kSteps+1>> line; std::vector<double> gapZ; struct Stem { double x=0, y=0, r=0, top=0; }; std::vector<Stem> stems; double loft=0; std::array<double,6> box{1e9,1e9,0,-1e9,-1e9,0}; double soft=.18;
    Form(const Site& s, Plan p) : site(&s), plan(std::move(p)) {
        soft=.1*s.body.heightM; for (const auto& q:plan.shoots) { std::array<Ring,kSteps+1> o; Ring at; if (q.on>=0 && q.on<int(line.size())) { at=on(q.on,q.from); at.r=0; } else { at.x=q.x; at.y=q.y; } const double step=q.longM/kSteps;
            double px=0, py=0, pz=0; for (int k=0;k<=kSteps;++k) { const double u=double(k)/kSteps, a=q.lean+q.bend*u, w=q.yaw+q.curl*u; double dx=dmath::sin(a)*dmath::cos(w), dy=dmath::sin(a)*dmath::sin(w), dz=dmath::cos(a);
                // No skin bends about a point that lies within it: the wider it is there, the less it turns with every step.
                if (k) { const double e=1./kSteps, R=std::max({width(q,u+e),width(q,u),width(q,u-e),width(q,u-2*e),0.})*(1+q.fold)*2/(1+q.flat)+std::max(q.thick,q.thin), most=std::min(1.,.7*step/R), away=std::sqrt((dx-px)*(dx-px)+(dy-py)*(dy-py)+(dz-pz)*(dz-pz)); if (away>most) { const double f=most/away; dx=px+(dx-px)*f; dy=py+(dy-py)*f; dz=pz+(dz-pz)*f; const double l=std::sqrt(dx*dx+dy*dy+dz*dz); dx/=l; dy/=l; dz/=l; } }
                px=dx; py=dy; pz=dz; if (k) { at.x+=dx*step; at.y+=dy*step; at.z+=dz*step; } at.ax=dx; at.ay=dy; at.az=dz;
                at.r=width(q,u); at.t=q.thick+(q.thin-q.thick)*u; o[std::size_t(k)]=at; const double R=std::max(at.r,0.)*(1+q.fold)+at.t; box[0]=std::min(box[0],at.x-R); box[1]=std::min(box[1],at.y-R); box[3]=std::max(box[3],at.x+R); box[4]=std::max(box[4],at.y+R); box[5]=std::max(box[5],at.z+R); }
            line.push_back(o); }
        for (const auto& g:plan.gaps) gapZ.push_back(g.up>=0 ? g.up : floorOf(g.of)+.9*g.high); }
    Ring on(int i, double u) const { const auto& l=line[std::size_t(i)]; const double v=std::clamp(u,0.,1.)*kSteps; const int k=std::min(kSteps-1,int(v)); const double f=v-k; const Ring &a=l[std::size_t(k)], &b=l[std::size_t(k+1)]; Ring o=a; o.x+=(b.x-a.x)*f; o.y+=(b.y-a.y)*f; o.z+=(b.z-a.z)*f; o.r+=(b.r-a.r)*f; o.t+=(b.t-a.t)*f; return o; }
    /// Where one stands in it: on the deck, or where it stands on the ground, or where its hollow begins.
    double floorOf(int i) const { for (const auto& d:plan.decks) if (d.of==i) return d.z; const auto& l=line[std::size_t(std::min(i,int(line.size())-1))]; for (int k=0;k<=kSteps;++k) if (l[std::size_t(k)].r>.15) return k ? std::max(0.,l[std::size_t(k)].z) : std::max(0.,l[0].z-(plan.shoots[std::size_t(i)].on>=0 ? l[0].r*.6 : 0)); return 0; }
    struct Near { double out=1e9, in=1e9, u=0, r=0; };
    /// Half the width inside at that part of the way: a smooth line through the rings.
    static double width(const Shoot& q, double u) { const double v=std::clamp(u,0.,1.)*(kRings-1); const int i=std::min(kRings-2,int(v)); const double f=v-i; const auto W=[&](int j) { return q.wide[std::size_t(std::clamp(j,0,kRings-1))]; }; const double a0=W(i-1), a1=W(i), a2=W(i+1), a3=W(i+2); return std::clamp(a1+.5*f*(a2-a0+f*(2*a0-5*a1+4*a2-a3+f*(3*(a1-a2)+a3-a0))),std::min(a1,a2)-.1,std::max(a1,a2)+.1); }
    /// To the outside of a shoot and to its hollow. u: how far along it is: there where the plane across the line goes through the place, so that the skin runs on without a seam.
    Near near(int i, double x, double y, double z) const {
        const auto& l=line[std::size_t(i)]; const auto& q=plan.shoots[std::size_t(i)]; const auto over=[&](const Ring& a) { return (x-a.x)*a.ax+(y-a.y)*a.ay+(z-a.z)*a.az; }; Near o; double was=over(l[0]);
        const auto look=[&](int k, double f, double past) {
            const Ring &a=l[std::size_t(k)], &b=l[std::size_t(k+1)]; const double u=(k+f)/kSteps, r=width(q,u), t=a.t+(b.t-a.t)*f, w=q.yaw+q.curl*u, cs=dmath::cos(w), sn=dmath::sin(w), dx=x-a.x-(b.x-a.x)*f, dy=y-a.y-(b.y-a.y)*f, dz=z-a.z-(b.z-a.z)*f, ax=a.ax+(b.ax-a.ax)*f, ay=a.ay+(b.ay-a.ay)*f, az=a.az+(b.az-a.az)*f;
            // Across the line: side is level, up goes the way it leans.
            const double side=dy*cs-dx*sn, tilt=ax*cs+ay*sn, up=(dx*cs+dy*sn)*az-dz*tilt; const double across=std::sqrt(up*up+side*side/(q.flat*q.flat))*(q.flat<1 ? (1+q.flat)/2 : 1); double R=r; if (q.folds>1 && r>0) R*=1+q.fold*dmath::cos(q.folds*dmath::atan2(side,up));
            const double far=1./kSteps, slope=(width(q,u+far)-width(q,u-far))/((std::min(1.,u+far)-std::max(0.,u-far))*q.longM), true_=1/std::sqrt(1+std::min(slope*slope,400.)); const bool last=past>=0 && k==kSteps-1, foot=past>=0 && !last; double out=(across-std::max(R,0.))*true_-t, in=r>.05 ? (across-R)*true_ : across+.5;
            // At an end that is still wide it is cut straight: a mouth. A foot goes a little into the ground.
            if (past>=0) { out=std::max(out,past-(last ? (r>.05 ? 0 : .5*t) : q.on<0 ? .3 : t)); in=std::max(in,past-(r<=.05 ? 0 : last ? .6 : q.on<0 ? 0 : .5*r)); } const double d=std::max(out,-in); if (o.out>1e8 || d<std::max(o.out,-o.in)) { o.u=u; o.r=r; } o.out=std::min(o.out,out); o.in=std::min(o.in,in); };
        if (was<0) look(0,0,-was); for (int k=0;k<kSteps;++k) { const double next=over(l[std::size_t(k+1)]); if (was>=0 && next<=0) look(k,was-next>1e-9 ? was/(was-next) : 0,-1); if (k==kSteps-1 && next>0) look(k,1,next); was=next; } return o; }
    struct Skin { double x=0, y=0, z=0, nx=1, ny=0, nz=0, thick=0; bool found=false; };
    /// The place outside on a shoot at a height, seen from its middle to that side, which way the skin looks there and how thick it is; for whoever makes openings.
    Skin skin(int of, double yaw, double up) const { Skin o; Gap g; g.of=of; const Ring m=middle(g,up); const double cs=dmath::cos(yaw), sn=dmath::sin(yaw); const auto d=[&](double r) { const auto n=near(of,m.x+cs*r,m.y+sn*r,up); return n; }; double r=0; while (r<m.r+3 && d(r).in<0) r+=.05; const double from=r; while (r<m.r+4 && d(r).out<0) r+=.02; o.found=from>0 && r>from; o.x=m.x+cs*r; o.y=m.y+sn*r; o.z=up; const double e=.03; const auto at_=[&](double X, double Y, double Z) { return near(of,X,Y,Z).out; }; o.nx=at_(o.x+e,o.y,up)-at_(o.x-e,o.y,up); o.ny=at_(o.x,o.y+e,up)-at_(o.x,o.y-e,up); o.nz=at_(o.x,o.y,up+e)-at_(o.x,o.y,up-e); const double all=std::max(1e-9,std::sqrt(o.nx*o.nx+o.ny*o.ny+o.nz*o.nz)); o.nx/=all; o.ny/=all; o.nz/=all; o.thick=(r-from)*std::fabs(o.nx*cs+o.ny*sn); return o; }
    static double join(double a, double b, double k) { const double h=std::max(k-std::fabs(a-b),0.)/k; return std::min(a,b)-h*h*k*.25; }
    /// Nothing lies in the hollow but decks; what is let in there. room<0: inside.
    double at(double x, double y, double z, int& stuff, Part* part=nullptr, double* young=nullptr) const {
        double out=1e9, in=1e9, least=1e9; int who=0; Near best; for (int i=0;i<int(line.size());++i) { const auto n=near(i,x,y,z); out=join(out,n.out,soft); in=join(in,n.in,soft); const double d=std::max(n.out,-n.in); if (d<least) { least=d; who=i; best=n; } }
        double d=std::max(out,-in); const auto& q=plan.shoots[std::size_t(who)]; stuff=best.u>q.turns ? q.upper : q.stuff; if (part) *part=best.r<.05 ? Part::Rod : best.u>q.turns ? Part::Upper : Part::Wall; if (young) *young=best.u;
        for (const auto& k:plan.decks) { const double lies=std::max({in-.12,z-k.z,k.z-site->body.heightM/4.5-z}); if (lies<d) { d=lies; stuff=k.stuff; if (part) *part=Part::Floor; } }
        double pane=1e9; for (std::size_t g=0;g<plan.gaps.size();++g) { const auto& a=plan.gaps[g]; const auto c=middle(a,gapZ[g]); const double cs=dmath::cos(a.yaw), sn=dmath::sin(a.yaw), dx=x-c.x, dy=y-c.y, go=dx*cs+dy*sn; if (go<-.1) continue; const double u=(dy*cs-dx*sn)/a.r, v=(z-gapZ[g])/a.high, hole=std::max((std::sqrt(u*u+v*v)-1)*std::min(a.r,a.high),go-c.r); if (part && hole>0 && hole<.12 && d<.1) *part=Part::Rim; if (hole<0 && a.in && d<.02) { stuff=a.in; if (part) *part=Part::Fitted; pane=std::min(pane,std::max(hole,d)); } d=std::max(d,-hole); }
        d=std::min(d,pane); for (const auto& k:plan.decks) if (k.ledge) { const double l=ledge(k,x,y,z); if (l<d) { d=l; stuff=k.stuff; if (part) *part=Part::Ledge; } } return d; }
    double at(double x, double y, double z, Kind& k) const { int s=0; const double d=at(x,y,z,s); k=s>0 ? site->have[std::size_t(s-1)].kind : Kind::Cob; return d; }
    Part part(double x, double y, double z, double* young=nullptr) const { int s=0; Part p=Part::None; at(x,y,z,s,&p,young); return p; }
    double room(double x, double y, double z) const { double in=1e9; for (int i=0;i<int(line.size());++i) in=std::min(in,near(i,x,y,z).in); return in; }
    /// The middle of the shoot at that height, r: how far a gap reaches from there.
    Ring middle(const Gap& g, double z) const { const auto& l=line[std::size_t(std::min(g.of,int(line.size())-1))]; int best=0; double d=1e9; for (int k=0;k<=kSteps;++k) { const double e=std::fabs(l[std::size_t(k)].z-z)-(l[std::size_t(k)].r>.15 ? 1 : 0); if (e<d) { d=e; best=k; } } Ring o=l[std::size_t(best)]; o.r=std::max(o.r,0.)*1.5+o.t+.8; return o; }
    /// Steps that go round the shoot from the ground to the first way in at its floor.
    double ledge(const Deck& k, double x, double y, double z) const {
        double yaw=0; for (const auto& g:plan.gaps) if (g.of==k.of && g.up<0) { yaw=g.yaw; break; } const double c=site->body.heightM/4.5, rise=.62; if (z>k.z+c || z<-.1) return 1e9; Gap g; g.of=k.of; const Ring m=middle(g,std::clamp(z,0.,k.z)); const double dx=x-m.x, dy=y-m.y, r=std::sqrt(dx*dx+dy*dy); double R=0; { const auto& l=line[std::size_t(k.of)]; for (const auto& e:l) if (e.z<=k.z+.2) R=std::max(R,std::max(e.r,0.)+e.t); } const double wide=std::max(.5,1.35*site->body.wideM); if (r<R-.3 || r>R+wide+.6) return 1e9;
        double w=(dmath::atan2(dy,dx)-yaw)*(k.way<0 ? -1 : 1); w-=2*kPi*std::floor(w/(2*kPi)); const double run=w*(R+.5*wide), top=k.z-rise*std::max(0.,run-wide), d=std::max({R-.15-r,r-R-wide,z-top,top-1.4*c-z}); return top<-.1 ? 1e9 : d; }
};

/// What the ends of a plan have to be for these bodies; nothing about looks.
struct Limits { double tall, door, least; bool air; int kinds; std::vector<int> solid, hung, clear; };
inline Limits limits(const Site& s) { Limits l; const auto& B=s.body; l.tall=B.heightM; l.door=std::max(.55*B.wideM,.12*B.heightM)*1.5; l.air=B.flies; l.kinds=cells::plain(s.have); l.least=B.heightM/4.5;
    for (int i=0;i<int(s.have.size());++i) { const auto& m=s.have[std::size_t(i)]; if (m.own) continue; if (i<l.kinds && m.tight && !m.clear && m.leaks<.1) l.solid.push_back(i+1); if (i<l.kinds && m.clear) l.clear.push_back(i+1); if (m.moves && !m.in) l.hung.push_back(i+1); } return l; }
inline Site site(Site s) { s.slips=true; if (s.body.wideM<=0) s.body.wideM=.27*s.body.heightM; return s; }
/// Untouched ground, high enough for what may come.
inline Block block(const Site& s, double fine=1) { const double c=s.body.heightM/4.5; const int wide=s.plotWide>0 ? std::max(12,int(std::max(s.plotWide,s.plotDeep)/c)+4) : std::clamp(int(std::sqrt(s.people*s.body.lie())*2.6/c)+8,22,32); return cells::ground(s,wide/2*2,std::clamp(wide,24,30),2,fine); }

/// The plan in cells. A cell is filled where its middle lies in the skin.
inline Block laid(const Site& s, const Block& bare, const Plan& p) {
    Block b=bare; const Form f(s,p); const double c=b.c, hx=b.nx*c/2, hy=b.ny*c/2, by=s.body.wideM*1.35+1; const int x0=std::max(1,int((f.box[0]-by+hx)/c)), x1=std::min(b.nx-2,int((f.box[3]+by+hx)/c)), y0=std::max(1,int((f.box[1]-by+hy)/c)), y1=std::min(b.ny-2,int((f.box[4]+by+hy)/c)), top=std::min(b.nz-2,b.ground+int(f.box[5]/c)+1);
    static thread_local std::vector<float> far; static thread_local std::vector<std::uint8_t> of; far.assign(std::size_t(b.size()),1e9f); of.assign(std::size_t(b.size()),0);
    for (int z=b.ground;z<=top;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { if (!cells::owns(s,b,x,y)) continue; int k=0; const double d=f.at((x+.5)*c-hx,(y+.5)*c-hy,(z-b.ground+.5)*c,k); const auto i=std::size_t(b.at(x,y,z)); if (k<=0) continue; far[i]=float(d); of[i]=std::uint8_t(k); if (d<.02*c) b.s[i]=of[i]; }
    // Cells hold on to one another by their sides: where two of four touch by an edge only, the one that lies nearer to the skin is filled as well.
    const int sheet=b.nx*b.ny, ways[3][2]{{1,b.nx},{1,sheet},{b.nx,sheet}}; for (int z=b.ground;z<top;++z) for (int y=y0;y<y1;++y) for (int x=x0;x<x1;++x) for (const auto& w:ways) { const int i=b.at(x,y,z), q[4]{i,i+w[0]+w[1],i+w[0],i+w[1]}; const auto is=[&](int k) { return b.s[std::size_t(q[k])]!=0; }; if (is(0)!=is(1) || is(2)!=is(3) || is(0)==is(2)) continue; const int from=is(0) ? 2 : 0; const int k=far[std::size_t(q[from])]<=far[std::size_t(q[from+1])] ? q[from] : q[from+1]; if (far[std::size_t(k)]<.75*c) b.s[std::size_t(k)]=of[std::size_t(k)]; }
    return b; }

/// How much air goes through a house, m3 a second: one room with openings at several heights. Warm air weighs less, so it presses out above and in below; wind presses in where it comes from, sucks at the sides, behind
/// and above, and blows harder the higher one goes. The pressure within is the one at which as much goes out as comes in. This is what moves the air of a termite hill and of a burrow with one end on a mound.
struct Hole { double z=0, m2=0; int side=0; };      // side: 0..3 towards +x, -x, +y, -y; 4 up
inline double breath(const shelter::Place& p, const std::vector<Hole>& holes, double warmer) {
    if (holes.empty()) return 0; const double rho=p.airDense, lift=rho*p.gravity*warmer/(273+p.warmC+warmer); double all=0; for (int wind=0;wind<4;++wind) { double lo=1e9, hi=-1e9; const auto press=[&](const Hole& h) { const double v=p.windMps*dmath::pow(std::clamp(h.z,.5,40.)/10,.2), Cp=h.side==4 ? -.6 : h.side==wind ? .6 : h.side==(wind^1) ? -.3 : -.5; return lift*h.z-.5*rho*v*v*Cp; };      // how much the air within pushes outwards there, but for the pressure within
        for (const auto& h:holes) { const double q=press(h); lo=std::min(lo,q); hi=std::max(hi,q); } double out=0; for (int k=0;k<24;++k) { const double mid=(lo+hi)/2; double sum=0; out=0; for (const auto& h:holes) { const double q=press(h)-mid, go=.6*h.m2*std::sqrt(2*std::fabs(q)/rho); sum+=q>0 ? go : -go; if (q>0) out+=go; } (sum>0 ? lo : hi)=mid; } all+=out/4; } return all; }

/// Weather that lies outside what judge() asks, hours a year for the whole house; for any block of cells, whoever filled it, with the fields judge() left. wash: rain that falls slanting takes earth from what nothing shelters, and
/// somebody smears it on again; fresh: air that goes through takes smoke, breath and heat along; high: beasts that wait about the house do not come up where nothing leads up, and damp earth is not under them.
struct Weathered { double wash=0, fresh=0, high=0, airM3s=0, mouthM=0; double all() const { return fresh+high-wash; }      /* mouthM: how high the highest opening is */ };
// GIVEN(wash): a metre of rain across a wall takes three millimetres of bare earth, and it is smeared on again three times over at the hours of the earth itself; by the stuff and its clay.
// GIVEN(airing): a year at an open fire costs a head 120 hours of health and close air 30; half of the first is gone at fifty litres of air a second, half of the other at ten for each head; by what the fire gives off and by Plague.h.
// GIVEN(above): of what beasts cost about a house, six tenths go where the floor lies two bodies over the ground, a quarter if a ledge leads up; damp ground costs 26 hours of fever a year (Grove.h); by the beasts themselves.
inline Weathered weathered(const Site& s, const Block& b, const Verdict& v, const Fields& f, bool ledge) {
    Weathered o; const auto& p=s.place; const double c=b.c, face=c*c; const auto in=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<b.nx && y<b.ny && z<b.nz; }; const auto air=[&](int x, int y, int z) { return !in(x,y,z) || !b.s[std::size_t(b.at(x,y,z))]; };
    static thread_local std::vector<int> roof; roof.assign(std::size_t(b.nx*b.ny),-1); int top=b.ground; for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) for (int z=b.nz-1;z>=b.ground;--z) if (!air(x,y,z)) { roof[std::size_t(y*b.nx+x)]=z; top=std::max(top,z); break; }
    // Rain comes with the wind: so far sideways for each metre down.
    const double fall=6.5*std::sqrt(p.gravity/9.81*1.22/std::max(.05,p.airDense)), lean=std::clamp(p.windMps*1.6/std::max(.5,fall),.05,3.); double hours=0;
    for (int z=b.ground;z<=top;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int k=b.s[std::size_t(b.at(x,y,z))]; if (!k) continue; const auto& m=s.have[std::size_t(k-1)]; if ((m.kind!=Kind::Cob && m.kind!=Kind::Turf) || m.piece[0]>0) continue; double wet=roof[std::size_t(y*b.nx+x)]==z; for (int d=0;d<4;++d) { const int X=(d==0)-(d==1), Y=(d==2)-(d==3); if (!air(x+X,y+Y,z)) continue; bool open=true; for (int n=0;z+n<=top && open;++n) open=air(x+X*(1+int(n*lean)),y+Y*(1+int(n*lean)),z+n); if (open) wet+=.25*std::min(lean,1.5); } hours+=wet*face*m.dense/m.fill*m.hours; }
    o.wash=p.rainMm/1000*hours*.003*3; if (f.floor.empty() || f.open.empty() || v.sleepers<=0) return o;
    // From the floor through all that is hollow; where it ends in the open there is a hole. What hands put aside by day is one too.
    static thread_local std::vector<std::uint8_t> seen; static thread_local std::vector<int> row; seen.assign(std::size_t(b.size()),0); row.clear(); std::vector<Hole> holes; double low=1e9; int floor=0; const auto goes=[&](int i) { const int k=b.s[std::size_t(i)]; return !k ? 1. : s.have[std::size_t(k-1)].tight ? s.have[std::size_t(k-1)].airs : .7; };
    for (int z=1;z<=top;++z) for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { const int i=b.at(x,y,z); if (f.floor[std::size_t(i)] && !b.s[std::size_t(i)] && f.open[std::size_t(i)]<.5) { low=std::min(low,(z-b.ground)*c); ++floor; if (!seen[std::size_t(i)]) { seen[std::size_t(i)]=1; row.push_back(i); } } }
    if (!floor) return o; const int sheet=b.nx*b.ny; std::vector<double> let; let.assign(std::size_t(5*(b.nz+1)),0); for (std::size_t q=0;q<row.size();++q) { const int i=row[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; for (int d=0;d<6;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3), Z=z+(d==4)-(d==5); if (!in(X,Y,Z)) continue; const int j=b.at(X,Y,Z); if (seen[std::size_t(j)]) continue; const double by=goes(j); if (by<=.01) continue; if (b.s[std::size_t(j)] ? by>.5 : f.open[std::size_t(j)]<.6) { seen[std::size_t(j)]=1; row.push_back(j); } else if (d<5) let[std::size_t(5*Z+d)]+=by*face; } }
    for (int z=0;z<b.nz;++z) for (int d=0;d<5;++d) if (const double m2=let[std::size_t(5*z+d)];m2>0) { holes.push_back({(z-b.ground+.5)*c,m2,d}); o.mouthM=std::max(o.mouthM,holes.back().z); }
    const double hand=std::min(s.time.hand,3.), hot=.5*cells::ramp(24,40,p.warmC+.7*p.seasonC+.5*p.dayC); o.airM3s=breath(p,holes,4); const double a=o.airM3s, each=a/std::max(1.,v.sleepers), blows=std::min(1.5,a/std::max(face,std::sqrt(floor*face)*s.body.heightM)); o.fresh=v.sleepers*hand*((s.body.fire ? 120*a/(a+.05) : 0)+30*each/(each+.01)+(s.time.cools>=shelter::kNone ? 900./17*.7*blows*hot : 0));
    if (low>.9*std::min(2.4,2*s.body.heightM)) o.high=v.sleepers*(p.beasts*(s.body.fire ? .6 : 1)*.004*s.body.lifeYears*.5*shelter::kHours*.35*(s.time.people>400 ? .35 : 1)*(ledge ? .25 : .6)+26*cells::ramp(300,1800,p.rainMm)*std::min(s.time.hand,4.));
    return o; }

/// What a house looks like from outside, out of its matter and not out of its plan: 0 as wide as high or lower, up to 3 a needle; 0 widest at the foot, 1 swollen, 2 on a stem; whether it is open above; whether it leans; how many tops.
// GIVEN(looks): where one look ends and the next begins; by what their eyes tell apart.
struct Look { int slim=0, swells=0, open=0, leans=0, tops=0; int number() const { return slim+4*(swells+3*(open+2*(leans+2*tops))); } }; inline constexpr int kLooks=4*3*2*2*3;
inline Look look(const Block& b) {
    Look o; const auto own=[&](int x, int y, int z) { return b.s[std::size_t(b.at(x,y,z))]!=0; }; std::vector<double> area(std::size_t(b.nz),0), mx=area, my=area; int high=b.ground, x0=b.nx, x1=0, y0=b.ny, y1=0; std::vector<int> top(std::size_t(b.nx*b.ny),0);
    for (int z=b.ground;z<b.nz;++z) for (int y=0;y<b.ny;++y) { int a=b.nx, e=-1; for (int x=0;x<b.nx;++x) if (own(x,y,z)) { a=std::min(a,x); e=x; top[std::size_t(y*b.nx+x)]=z-b.ground+1; } if (e<a) continue; high=z; x0=std::min(x0,a); x1=std::max(x1,e); y0=std::min(y0,y); y1=std::max(y1,y); const auto Z=std::size_t(z); area[Z]+=e-a+1; mx[Z]+=(e-a+1)*(a+e)*.5; my[Z]+=(e-a+1)*double(y); }
    if (x1<x0) return o; const int H=high-b.ground+1; double most=0; for (double a:area) most=std::max(most,a); const double wide=std::sqrt(most*4/kPi), q=H/std::max(1.,wide); o.slim=q<.75 ? 0 : q<1.3 ? 1 : q<2.2 ? 2 : 3;
    const auto G=std::size_t(b.ground); const double foot=std::max(1.,std::min({area[G],area[G+1],H>4 ? area[G+2] : 1e9})); o.swells=most/foot<1.35 ? 0 : most/foot<3 ? 1 : 2; const auto up=std::size_t(b.ground+H*3/4); if (area[up]>0) o.leans=std::hypot(mx[up]/area[up]-mx[G]/std::max(1.,area[G]),my[up]/area[up]-my[G]/std::max(1.,area[G]))>.22*wide;
    // Tops: places higher than all within a fifth of the width, and higher than half of it all. Open: hollow that sees the sky, with matter on four sides.
    const int R=std::max(2,int(wide*.2)); int tops=0, mouth=0; for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { const int h=top[std::size_t(y*b.nx+x)]; if (h>H/2) { bool best=true; for (int v=-R;v<=R && best;++v) for (int u=-R;u<=R && best;++u) { const int X=x+u, Y=y+v; if (X<0 || Y<0 || X>=b.nx || Y>=b.ny || (!u && !v)) continue; const int g=top[std::size_t(Y*b.nx+X)]; best=g<h || (g==h && (Y>y || (Y==y && X>x))); } tops+=best; }
        int ring=0; for (int d=0;d<4;++d) for (int n=1;n<b.nx;++n) { const int X=x+n*((d==0)-(d==1)), Y=y+n*((d==2)-(d==3)); if (X<0 || Y<0 || X>=b.nx || Y>=b.ny) break; if (top[std::size_t(Y*b.nx+X)]>h+3) { ++ring; break; } } mouth+=ring==4 && h<=1; }
    o.open=mouth>0; o.tops=std::clamp(tops-1,0,2); return o; }

struct Kept { Plan plan; Verdict verdict; Weathered weather; Look look; double worth=-1e18; Block block; };
struct Finder {
    struct One { Kept kept; Fields fields; double mark=-1e18; }; const Site site; const Block bare; const Limits lim; seek::Dice d; int trials, k=0, solved=0; double scale=1, best=0, airs=1; std::vector<std::unique_ptr<One>> near_, good;      // airs: what fresh air counts, 0: nothing, to see what it does to the shape
    Finder(const Site& s, const Block& b, std::uint64_t seed, int n) : site(s), bare(b), lim(limits(s)), d(seek::dice(seed^0x5e11ull)), trials(n), near_(kLooks), good(kLooks) {}
    int any(const std::vector<int>& of) { return of.empty() ? 0 : of[std::size_t(d.pick(int(of.size())))]; }
    int closes() { const double q=d.roll(); return q<.2 ? 0 : q<.65 && !lim.clear.empty() ? any(lim.clear) : any(lim.hung); }
    /// Widths along a shoot: each like the one before it, more or less; none of them knows what it is for.
    void widths(Shoot& q, double size) { double w=size*dmath::exp(d.bell()*.35); const int rod=d.roll()<.35 ? 1+d.pick(3) : 0; for (int i=0;i<kRings;++i) { q.wide[std::size_t(i)]=i<rod ? -.1 : std::clamp(w,-.1,bare.nx*bare.c*.45); w*=dmath::exp(d.bell()*.4); if (d.roll()<.12) w=size*dmath::exp(d.bell()*.8); } if (d.roll()<.7) { q.wide[kRings-1]=-.1; if (d.roll()<.5) q.wide[kRings-2]*=.6; } }
    Shoot shoot(double size) { Shoot q; const double T=lim.tall; q.yaw=d.roll()*2*kPi; q.lean=std::fabs(d.bell())*.25*(d.roll()<.6); q.bend=d.bell()*.8*(d.roll()<.5); q.curl=d.bell()*3*(d.roll()<.35); q.longM=T*dmath::exp(.2+1.3*d.roll()); widths(q,size); q.thick=lim.least*(1+.8*d.roll()); q.thin=lim.least*(.9+.3*d.roll()); q.flat=d.roll()<.6 ? 1 : .5+.5*d.roll(); if (d.roll()<.25) { q.folds=2+d.pick(9); q.fold=.05+.2*d.roll(); } q.stuff=any(lim.solid); q.upper=d.roll()<.5 ? q.stuff : any(lim.solid); q.turns=q.upper==q.stuff ? 1.1 : d.roll(); return q; }
    /// A floor where the hollow begins over the ground, and a way up to it for who has no wings.
    void settle(Plan& p) { std::erase_if(p.decks,[&](const Deck& k) { return k.of>=int(p.shoots.size()); }); std::erase_if(p.gaps,[&](const Gap& g) { return g.of>=int(p.shoots.size()); }); for (int i=0;i<int(p.shoots.size());++i) { if (p.shoots[std::size_t(i)].on>=i) p.shoots[std::size_t(i)].on=i-1; } if (lim.air) for (auto& k:p.decks) k.ledge=false; }
    void floor(Plan& p, int i) { Form f(site,p); const auto& l=f.line[std::size_t(i)]; double z=0, most=0; for (const auto& e:l) most=std::max(most,e.r); for (const auto& e:l) if (e.r>.6*most) { z=e.z; break; } if (z<.4*lim.tall) return; std::erase_if(p.decks,[&](const Deck& k) { return k.of==i; }); p.decks.push_back({i,z,p.shoots[std::size_t(i)].stuff,!lim.air && d.roll()<.85,d.roll()<.5 ? 1. : -1.}); }
    Plan fresh() { Plan p; const double size=std::sqrt(std::max(1,site.people)*site.body.lie()/kPi)*(.6+.8*d.roll()); auto q=shoot(size); q.x=q.y=0; p.shoots.push_back(q); floor(p,0); p.gaps.push_back({0,-1,d.roll()*2*kPi,lim.door*(.8+.5*d.roll()),lim.tall*(.35+.25*d.roll()),d.roll()<.7 ? any(lim.hung) : 0}); for (int n=d.pick(3);n>0;--n) p.gaps.push_back(window(p)); return p; }
    Gap window(const Plan& p) { Gap g; g.of=d.pick(int(p.shoots.size())); g.yaw=d.roll()*2*kPi; g.r=.12*lim.tall*(1+1.5*d.roll()); g.high=g.r*(.8+d.roll()); const auto& q=p.shoots[std::size_t(g.of)]; g.up=lim.tall*.6+d.roll()*q.longM*.8; g.in=closes(); return g; }
    Plan changed(Plan p) {
        const int times=d.roll()<.35 ? 2 : 1; for (int t=0;t<times;++t) { const int i=d.pick(int(p.shoots.size())); auto& q=p.shoots[std::size_t(i)]; const double g=dmath::exp(d.bell()*.18); switch (d.pick(20)) {
            case 0: case 1: { const int r=d.pick(kRings); auto& w=q.wide[std::size_t(r)]; w=w<=.05 ? (d.roll()<.5 ? .4+d.roll() : -.1) : d.roll()<.12 ? -.1 : w*dmath::exp(d.bell()*.35); break; } case 2: for (auto& w:q.wide) if (w>0) w*=g; break; case 3: q.longM*=g; break; case 4: { auto was=q.wide; const int by=d.roll()<.5 ? 1 : -1; for (int r=0;r<kRings;++r) q.wide[std::size_t(r)]=was[std::size_t(std::clamp(r+by,0,kRings-1))]; break; }
            case 5: q.lean=std::clamp(q.lean+d.bell()*.2,-1.4,1.4); break; case 6: q.bend=std::clamp(q.bend+d.bell()*.4,-3.,3.); break; case 7: q.curl=std::clamp(q.curl+d.bell(),-9.,9.); break; case 8: q.thick=std::clamp(q.thick*g*dmath::exp(d.bell()*.15),.8*lim.least,5*lim.least); break; case 9: q.thin=std::clamp(q.thin*g,.8*lim.least,3*lim.least); break;
            case 10: if (d.roll()<.5) q.stuff=any(lim.solid); else { q.upper=any(lim.solid); q.turns=d.roll(); } for (auto& k:p.decks) if (k.of==i) k.stuff=q.stuff; break; case 11: if (d.roll()<.5) q.turns=std::clamp(q.turns+d.bell()*.2,0.,1.1); else { q.folds=d.roll()<.3 ? 0 : 2+d.pick(9); q.fold=.05+.25*d.roll(); } break; case 12: q.flat=std::clamp(q.flat+d.bell()*.15,.4,1.); q.yaw+=d.bell()*.5; break;
            case 13: { if (int(p.shoots.size())>=kShoots) break; Shoot o=d.roll()<.5 ? q : shoot(std::max(.4,q.wide[1])); if (d.roll()<.5) { const double a=d.roll()*2*kPi, far=(std::max(.3,q.wide[0])+std::max(.3,o.wide[0]))*(.6+.4*d.roll()); o.on=-1; const double x=q.on<0 ? q.x : 0, y=q.on<0 ? q.y : 0; o.x=x+far*dmath::cos(a); o.y=y+far*dmath::sin(a); const double e=dmath::exp(d.bell()*.3); for (auto& w:o.wide) if (w>0) w*=e; o.longM*=e; } else { o.on=i; o.from=d.roll(); o.lean=.3+d.roll(); o.yaw=d.roll()*2*kPi; o.longM*=.5+.3*d.roll(); for (auto& w:o.wide) if (w>0) w*=.6; } p.shoots.push_back(o); break; }
            case 14: if (p.shoots.size()>1) { const int j=1+d.pick(int(p.shoots.size())-1); p.shoots.erase(p.shoots.begin()+j); for (auto& o:p.shoots) if (o.on==j) o.on=0; else if (o.on>j) --o.on; std::erase_if(p.gaps,[&](const Gap& a) { return a.of==j; }); std::erase_if(p.decks,[&](const Deck& a) { return a.of==j; }); for (auto& a:p.gaps) a.of-=a.of>j; for (auto& a:p.decks) a.of-=a.of>j; } break;
            case 15: if (p.gaps.size()<kGaps && d.roll()<.6) p.gaps.push_back(window(p)); else if (p.gaps.size()>1) p.gaps.erase(p.gaps.begin()+d.pick(int(p.gaps.size()))); break; case 16: if (!p.gaps.empty()) { auto& a=p.gaps[std::size_t(d.pick(int(p.gaps.size())))]; if (d.roll()<.4) a.in=closes(); else if (d.roll()<.5) a.yaw+=d.bell()*.7; else { a.r=std::clamp(a.r*dmath::exp(d.bell()*.3),.08*lim.tall,1.5*lim.tall); a.high=std::clamp(a.high*dmath::exp(d.bell()*.3),.08*lim.tall,1.2*lim.tall); if (a.up>=0) a.up+=d.bell()*.4*lim.tall; } } break;
            case 17: if (!p.decks.empty() && d.roll()<.6) { auto& k=p.decks[std::size_t(d.pick(int(p.decks.size())))]; if (d.roll()<.2 && !lim.air) k.ledge=!k.ledge; else k.z=std::max(.3*lim.tall,k.z+d.bell()*.4*lim.tall); } else floor(p,i); break; case 18: if (q.on<0) { q.x+=d.bell()*.5; q.y+=d.bell()*.5; } else q.from=std::clamp(q.from+d.bell()*.2,0.,1.); break;
            default: if (d.roll()<.5) { widths(q,std::max(.4,*std::max_element(q.wide.begin(),q.wide.end()))); floor(p,i); } else { double a=0; for (const auto& o:p.shoots) a=std::max(a,o.longM); const double e=dmath::exp(d.bell()*.15); for (auto& o:p.shoots) { o.x*=e; o.y*=e; o.longM*=e; for (auto& w:o.wide) if (w>0) w*=e; } for (auto& k:p.decks) k.z*=e; } } }
        settle(p); return p; }
    double weigh(Kept& o, Fields& f, int turns, bool bears) const { bool ledge=false; for (const auto& k:o.plan.decks) ledge=ledge || k.ledge; o.verdict=cells::judge(site,o.block,f,turns,bears); o.weather=weathered(site,o.block,o.verdict,f,ledge); o.weather.fresh*=airs; return o.worth=o.verdict.net+o.weather.all()*std::max(0.,1-o.verdict.waits/std::max(site.time.stay,.003)); }
    One* parent() { One* a=nullptr; const bool sound=d.roll()<.5; for (int t=0;t<3;++t) { auto& all=sound ? good : near_; for (int go=0;go<40;++go) { auto& q=all[std::size_t(d.pick(kLooks))]; if (!q) continue; if (!a || q->mark>a->mark) a=q.get(); break; } } return a; }
    /// Goes on for n trials; true when all are done.
    bool step(int n) {
        for (;n-->0 && k<trials;++k) { const double at=double(k)/trials; const One* from=k<trials/12 ? nullptr : parent(); auto t=std::make_unique<One>(); t->kept.plan=from ? changed(from->kept.plan) : fresh(); if (from) { t->fields=from->fields; if (from->kept.plan.shoots.empty()) continue; }
            auto& o=t->kept; o.block=laid(site,bare,o.plan); if (o.block.s==bare.s || (from && o.block.s==from->kept.block.s)) continue; const double net=weigh(o,t->fields,24,false); scale=std::max(scale,o.verdict.gives/60); if (o.verdict.sleepers<=0) continue; o.look=look(o.block); const auto N=std::size_t(o.look.number()); const double hard=scale*(.3+6*at*at), loose=.5*o.verdict.loose*hard; const auto old=[&](const std::unique_ptr<One>& q) { return q ? q->mark : -1e18; };
            const bool maybe=!good[N] || net>old(good[N]); if (!maybe && net-loose<=old(near_[N])) continue; ++solved; double worst=0; const double over=cells::detail::stands(site,o.block,t->fields,40,worst,maybe ? 40. : 12.); o.verdict.over=over; o.verdict.worst=worst;
            if (over<=0 && o.verdict.loose<=0 && maybe) { t->mark=net; best=std::max(best,net); auto two=std::make_unique<One>(*t); near_[N]=std::move(two); good[N]=std::move(t); continue; }
            const double mark=net-loose-.35*hard*over; if (mark>old(near_[N])) { t->mark=mark; near_[N]=std::move(t); } }
        return k>=trials; }
    /// The best of every look, looked at again from nothing; best first.
    std::vector<Kept> found(double least=.25) const { std::vector<Kept> o; for (const auto& q:good) if (q && q->mark>least*best) { Kept a=q->kept; Fields f; weigh(a,f,400,true); if (a.verdict.over<=0 && a.verdict.loose<=0 && a.worth>0) o.push_back(std::move(a)); } std::stable_sort(o.begin(),o.end(),[](const Kept& a, const Kept& b) { return a.worth>b.worth; }); return o; }
};
/// What has no reason goes: every part and every bend is left out once, and stays out if the house stands, and is worth as much, but for a thousandth; if it no longer looks as it did it has to be worth no less.
inline Kept plain(const Finder& f, Kept k) {
    Fields was; f.weigh(k,was,200,true); double floor=k.worth*.999; const auto tried=[&](Plan p) { Kept t; t.plan=std::move(p); t.block=laid(f.site,f.bare,t.plan); if (t.block.s==k.block.s) { k.plan=std::move(t.plan); return; } t.look=look(t.block); Fields g=was; f.weigh(t,g,60,false); if (t.worth<(t.look.number()==k.look.number() ? floor : std::max(floor,k.worth)) || t.verdict.loose>0) return; double worst=0; if (cells::detail::stands(f.site,t.block,g,200,worst)>0) return; t.verdict.worst=worst; floor=std::max(floor,t.worth*.999); k=std::move(t); was=std::move(g); };
    for (int i=int(k.plan.gaps.size())-1;i>=0;--i) { auto p=k.plan; p.gaps.erase(p.gaps.begin()+i); tried(std::move(p)); } for (int i=int(k.plan.decks.size())-1;i>=0;--i) { auto p=k.plan; p.decks.erase(p.decks.begin()+i); tried(std::move(p)); }
    for (int i=int(k.plan.shoots.size())-1;i>=0;--i) { const auto I=std::size_t(i); const auto one=[&](auto&& change) { auto p=k.plan; change(p.shoots[I]); tried(std::move(p)); }; one([](Shoot& q) { q.fold=0; q.folds=0; }); one([](Shoot& q) { q.curl=0; }); one([](Shoot& q) { q.bend=0; }); one([](Shoot& q) { q.lean=0; }); one([](Shoot& q) { q.flat=1; }); one([](Shoot& q) { q.upper=q.stuff; q.turns=1.1; });
        for (int n=0;n<6;++n) one([](Shoot& q) { q.longM*=.94; if (q.wide[kRings-1]<=.05 && q.wide[kRings-2]<=.05) for (int r=kRings-1;r>0;--r) q.wide[std::size_t(r)]=q.wide[std::size_t(r-1)]>.05 ? q.wide[std::size_t(r)] : q.wide[std::size_t(r-1)]; }); for (int n=0;n<4;++n) { one([](Shoot& q) { q.thick*=.88; }); one([](Shoot& q) { q.thin*=.88; }); } }
    return k; }
/// Several beginnings that know nothing of each other, then the best of every look of each: where all of them come to the same, there is a reason. n: at most so many, best first, but no two of one look and beginning.
inline std::vector<Kept> find(const Site& s, const Block& b, std::uint64_t seed, int trials=4000, int begins=4, std::size_t n=24) {
    std::vector<Kept> all; for (int k=0;k<begins;++k) { Finder f(s,b,seed*31+std::uint64_t(k),trials/begins); while (!f.step(200)) {} auto got=f.found(); if (got.size()>n/std::size_t(begins)) got.resize(n/std::size_t(begins)); for (auto& q:got) { auto t=plain(f,std::move(q)); Fields g; f.weigh(t,g,400,true); if (t.verdict.over<=0 && t.verdict.loose<=0 && t.worth>0) all.push_back(std::move(t)); } }
    std::stable_sort(all.begin(),all.end(),[](const Kept& x, const Kept& y) { return x.worth>y.worth; }); return all; }
/// The same in cells half as large, asked again whether it stands and what it is worth; a sheet that a coarse cell made look stiffer than it is gets thicker, up to three times by a fifth. false: it does not hold.
struct Fine { Site site; Kept kept; };
inline bool closer(const Site& s, const Kept& k, Fine& o, double fine=2) {
    o.site=s; const double c=s.body.heightM/4.5; o.site.have=cells::finer(s.have,c,fine); const auto bare=block(s,fine); const Finder f(o.site,bare,1,0); o.kept=k; for (int n=0;n<4;++n) { auto& t=o.kept; t.block=laid(o.site,bare,t.plan); Fields g; f.weigh(t,g,500,true); if (t.verdict.over<=0 && t.verdict.loose<=0 && t.worth>0) return true; for (auto& q:t.plan.shoots) { q.thick*=1.2; q.thin*=1.2; } } return false; }
/// What lies there, for a scene and for whoever compares ways to build.
inline ::genesis::world::mass::Mass mass(const Fine& f, std::uint32_t seed) { return cells::mass(f.site,f.kept.block,seed,1); }
/// Several houses to choose from, each in fine cells and standing there, no two that look alike; one of them is the best. trials: 4000 take about a minute on one core. more: stuffs that are not in the site: none, but for the finer cells their numbers are others (Fine::site).
struct Offer { const char* way="shell"; ::genesis::world::mass::Mass mass; std::vector<Stuff> more; double worth=0; Fine fine; };
inline std::vector<Offer> offers(const Site& from, std::uint64_t seed, int trials=4000, std::size_t n=8) { const auto s=site(from); std::vector<Offer> o; std::vector<int> had; double best=0; for (const auto& k:find(s,block(s),seed,trials)) { if (o.size()>=n) break; const int look_=k.look.number(); if (std::find(had.begin(),had.end(),look_)!=had.end()) continue; Offer a; if (!closer(s,k,a.fine) || a.fine.kept.worth<.6*best) continue; a.worth=a.fine.kept.worth; best=std::max(best,a.worth); a.mass=mass(a.fine,std::uint32_t(seed)); had.push_back(look_); o.push_back(std::move(a)); } std::stable_sort(o.begin(),o.end(),[](const Offer& a, const Offer& b) { return a.worth>b.worth; }); return o; }
} // namespace aiverse::genesis::shells

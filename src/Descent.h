#pragma once
// GENESIS, descent: which bodies stay. A planet gives places, food and physics; the first animal is a drop of flesh without limbs, bones or eyes; children differ a
// little from their parents (Embryo.h); who leaves more grown children than die takes the place. Every kind but the first has a forebear, so all of a planet are kin.
//
//   const auto world=descent::world(environment);          // bodyplan::Environment, the planet as the rest of the model knows it
//   auto d=descent::Descent(world,seed); d.run(30000);      // tries that many children; a second or so
//   const auto tree=d.tree(); const auto body=descent::body(d,number);
//
// What a body can do is reckoned from its rods and never from a name:
//   stands   the feet are the ends of whatever reaches lower than the trunk; the middle of the mass must lie over them; the moments at every joint against the
//            muscle beside it, the stress in the hard parts against their strength
//   walks    the harder the muscles can push, the shorter a foot may stay down (Weyand et al. 2000); the cost is the force over the time it is needed (Kram & Taylor 1990)
//   swims    drag of the skin and of the form against what pushes water, body or sheets of skin
//   flies    induced, parasite and profile power (Pennycuick 2008) against the muscle at the roots of the sheets
//   eats     what it reaches and finds, no more than its gut works through (Demment & Van Soest 1985)
//   breathes through the skin as far as that goes, then with gills in water or lungs in air
//   leaves   grown children in a lifetime: food above need, over the flesh of a child, times those who live to grow up. Deaths: McCoy & Gillooly 2008, those eaten,
//            those broken, those dried out
// Kinds share the food of a place and eat one another; a child that lives from something else than its parent founds a kind of its own (adaptive dynamics: Geritz et al. 1998).
#include "BodyPlan.h"
#include "Embryo.h"
#include <memory>

namespace aiverse::genesis::descent {
using embryo::Bit; using embryo::Genome; using embryo::Small; using embryo::Whole; using embryo::power; using embryo::kPi; using soma::Realm; using soma::V;

// ---- The planet ---------------------------------------------------------------------------------------------------------------------------------------
// GIVEN(foods): seven sorts of food with what they hold, how much of it a gut that suits them keeps and how long it takes; by the plants of the planet (PlantPlan.h).
enum Food : int { motes, film, soil, grass, leaves, seeds, flesh, foods };      // motes: what floats; film: slime and weed on rock; soil: what is dead in the ground
struct Fare { double joule, kept, days, stock, suits, tough; };                    // J/kg wet; share kept; days in the gut at 37 degrees; J/m2 when nobody eats (motes: J/m3); which gut suits it, -1 meat .. 1 leaves; how much it asks of hard mouths
inline constexpr Fare kFare[foods]{{3e6,.70,.3,3e3,-.4,0},{2e6,.50,.6,1.5e5,.3,.2},{8e5,.30,.6,3e5,.35,0},{4e6,.50,2.2,2e6,.9,.8},{5e6,.45,2.2,2e6,.75,.6},{1.2e7,.80,.7,3e4,.1,.5},{6e6,.85,.5,0,-.8,.4}};

struct Place { Realm realm=Realm::open; const char* name=""; double share=0, C=15, light=1, depth=0, dry=0, tall=0, current=0; std::array<double,foods> gives{}; int belt=0; };      // share of the planet; light: of an Earth noon; depth: m of water; dry 0..1; tall: m, of what grows; gives: W/m2 that grow back and can be eaten
struct World { double g=9.81, air=1.2, airMu=1.8e-5, oxygen=.21, light=1; std::vector<Place> places; };       // oxygen: atm
inline bool wet(Realm r) { return r==Realm::open || r==Realm::bed; }

/// The places of a planet. Growth on land after Lieth's Miami model, in the sea 140 g of carbon a m2 and year at our light (Field et al. 1998); a tenth to a half of it is eaten.
inline World belt(const bodyplan::Environment& e, double warmer, double part, int number);
/// Three belts of the planet: hot, mild and cold; a tidally locked or airless one has the same three round its day side.
inline World world(const bodyplan::Environment& e) {
    World w=belt(e,8,.50,0); for (const auto& p:belt(e,-3,.35,1).places) w.places.push_back(p); for (const auto& p:belt(e,-22,.15,2).places) w.places.push_back(p); return w; }
inline World belt(const bodyplan::Environment& e, double warmer, double part, int number) {
    World w; const double T=double(e.temperature_C)+warmer, K=T+273.15, sea=double(e.ocean_permille)/1000, rain=double(e.rain_mm); w.g=9.80665*double(e.gravity_mg)/1000; w.air=double(e.pressure_Pa)*double(e.molar_mg)*1e-6/(8.314*K); w.airMu=1.8e-5*std::sqrt(K/288); w.oxygen=double(e.pressure_Pa)/101325*double(e.oxygen_permille)/1000; w.light=double(e.light_permille)/1000;
    const double lit=w.light/(w.light+.3)*1.3, warm=3000/(1+dmath::exp(1.315-.119*T)), wetness=3000*(1-dmath::exp(-.000664*rain)), land=std::min(warm,wetness)*lit*1.8e4/3.156e7, water=.17*lit*std::clamp((T+4)/12,.15,1.2);      // W/m2
    const double open=1-sea, dry=std::clamp(1-rain/1500,0.,1.), woods=std::clamp((rain-500)/1200,0.,.75)*std::clamp((T+2)/8,0.,1.), sterile=std::clamp((350-rain)/350,.05,.9);
    const auto put=[&](Realm r, const char* n, double share, double C, double light, double depth, double dryness, double tall, double current, std::array<double,foods> gives) { if (share>.001) w.places.push_back({r,n,share*part,C,light,depth,dryness,tall,current,gives,number}); };
    const double cool=std::max(T,-1.);
    if (sea>.02) {
        put(Realm::open,"open water",sea*.92,cool,w.light*.5,30,0,0,.05,{water*.5,0,0,0,0,0,0});
        put(Realm::bed,"shallow bed",sea*.08,cool,w.light*.3,8,0,.3,.10,{water*1.0,water*1.2,water*.8,water*.3,0,0,0});
        put(Realm::bed,"deep bed",sea*.6,std::min(cool,4.),1e-9,3000,0,0,.03,{water*.012,0,water*.03,0,0,0,0});
        put(Realm::shore,"shore",std::min(.03,sea*open*.2+.004),T,w.light,.3,.1,.5,.15,{water*.6,water*1.0+land*.1,land*.2,land*.15,0,0,0}); }
    if (open>.005) {
        put(Realm::ground,"woods",open*woods*(1-sterile),T,w.light*.05,0,dry*.5,25*std::sqrt(9.81/std::max(w.g,1.)),0,{0,land*.02,land*.12,land*.03,land*.08,land*.03,0});
        put(Realm::ground,"open land",open*(1-woods)*(1-sterile),T,w.light,0,dry,.5,0,{0,land*.005,land*.10,land*.22,land*.02,land*.03,0});
        put(Realm::ground,"barrens",open*sterile,T,w.light,0,std::max(dry,.8),.2,0,{0,land*.004,land*.03,land*.05,land*.01,land*.02,0}); }
    return w; }

// ---- What a body can do in a place ---------------------------------------------------------------------------------------------------------------------
inline constexpr double kPull=3e5;          // Pa, muscle
inline constexpr double kWork=.22;          // share of food energy that muscle turns into work
/// Speed of life against 20 degrees: .65 eV (Gillooly et al. 2001); above some 43 degrees flesh comes apart.
inline double pace(double C) { if (C<-1) return 1e-3; const double K=C+273.15; return dmath::exp(7543.*(1/293.15-1/K))/(1+dmath::exp((C-43)*.7)); }
/// Hard stuff by its mineral: antler 9 GPa, femur 20 GPa (Currey et al.); cuticle 9 GPa, 70 to 100 MPa.
inline double strong(double mineral, bool chitin) { return chitin ? 9e7+2e7*mineral : 3e7+3.2e8*mineral*(1-.45*mineral); }
inline double stiff(double mineral, bool chitin) { return chitin ? 9e9*(.6+.8*mineral) : 5e8+2.9e10*power(mineral,2.2)*1.6; }

struct Trait {
    double kg=0, C=15, pace=1, restW=0, needW=0, oxygenW=0, area=0, gutKg=0, brainKg=0;
    double height=0, walk=0, run=0, swim=0, fly=0, go=0, best=0, cost=0, load=1, stress=0, break_=0; int feet=0; bool stands=false;      // height: from the ground to the roots of its legs; go: speed of its days; best: its fastest; cost: J/kg/m; load: share of the muscle that standing takes; stress: standing, share of the strength
    double sight=0, near=0, bite=0, tough=0, mouth=0, hardMouth=0, reach=0, filter=0, length=0, climbs=0, turn=1;       // sight: radius of the pupil, m; near: m it notices without eyes; bite: N; tough: N to get through; filter: m2 that catches motes
    double deaths=0, young=0, youngLeast=0, tissue=7e6, roam=0; std::array<double,foods> finds{}, gut{}, keeps{};       // deaths: a year, without hunters; finds: W it comes upon at full stock; gut: W its gut takes; keeps: share kept
};

namespace detail {
struct Foot { V at; int limb=0; double clear=0; };
inline double radius(const Bit& b) { return std::sqrt(b.w*b.h); }
/// Section modulus of the hard tube, m3.
inline double bends(const Bit& b) { const double r=radius(b), a=b.ro*r, i=b.ri*r; return a>0 ? kPi*(a*a*a*a-i*i*i*i)/(4*a) : 0; }
}

/// Everything about a body in a place that does not depend on who else lives there.
inline Trait judge(const World& w, const Place& p, const Small& o, const Whole& G) {
    using namespace detail; Trait t; t.kg=o.kg; t.area=o.area; t.roam=G.roam; const bool under=wet(p.realm), shore=p.realm==Realm::shore; const double M=o.kg;
    double muscle=0, organs=0, hard=0, armour=0, outside=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; muscle+=b.muscleKg; hard+=b.hardKg; outside+=b.hardKg*b.shell; if (i<o.trunk) { organs+=b.kg*std::max(0.,1-b.q-b.muscle-b.fat); if (b.q>0) { const double th=(b.ro-b.ri)*radius(b); armour+=b.shell*th*th*strong(b.mineral,G.chitin)*2/o.trunk; } } }
    const double R=std::sqrt(o.area/(4*kPi)); t.length=std::max({o.L,o.high-o.low,o.wide}); t.tough=armour+2e6*(1e-5+.02*R)*R*.5;
    // ---- warmth
    t.C=p.C; const double skin=1e-5+.004*R+2e-4*G.seal; double fat=0; for (int i=0;i<o.n;++i) fat+=o.bits[std::size_t(i)].fatKg; fat/=920*o.area; const double hair=G.coat*std::min(.05,.4*R);
    if (G.warm>0) t.C=p.C+(37-p.C)*std::min(1.,G.warm*1.6);
    t.pace=pace(t.C); const double M75=power(M,.75); t.restW=.18*M75*t.pace*(1+3.6*G.warm); const double shut=(under || shore ? .004 : .10+hair/.04)+fat/.2+skin/.4; const double lost=std::max(0.,(t.C-p.C)*o.area/shut); 
    t.brainKg=.06*M75*G.brain; double eyes=0; for (int i=0;i<o.eyeCount;++i) { const double r=o.eyes[std::size_t(i)].radius; eyes+=4.2*r*r*r*1050; t.sight=std::max(t.sight,r*.5); }
    // ---- breath
    const double through=8.3e-4*w.oxygen/skin*(1-.9*G.seal)*(under ? .5 : 1)*(o.area-1.6*o.sheets)*(1-.8*std::min(1.,outside/(hard+1e-30))*(armour>0)), organ=G.breath*M; const bool top=!under || p.depth<100;
    t.oxygenW=through+organ*w.oxygen/.21*(1500*G.lung*(under ? (top ? .7 : 0) : 1)+500*(1-G.lung)*(under ? 1 : shore ? .5 : .03));
    // ---- standing: whose ends reach below the trunk
    double floor=1e18; for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; floor=std::min(floor,std::min(b.a.y,b.b.y)-std::fabs(b.up.y)*b.h); }
    const double dense=M/std::max(1e-30,[&] { double v=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; v+=kPi*b.w*b.h*b.L; } return v; }()), g=w.g*(under ? std::max(.02,1-1025/dense) : shore ? .7 : 1); Foot feet[Small::kLimbs]; int n=0; double most=0, bears=0, rootAt=0, farAt=0, oars=0;       // bears: share of the weight taken off the belly by legs that cannot hold it all; oars: what pushes at the sides, of the force it takes to slide
   
    for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; const double c=floor-(e.b.y-radius(e)*.5); if (c>0) { feet[n++]={e.b,i,c}; most=std::max(most,c); } else if (e.b.y<o.centre.y) { const auto& b=o.bits[std::size_t(l.first)]; oars+=kPull*b.muscle*kPi*b.w*b.h*radius(b)*.6/l.length/(.35*M*g); }
        const auto& b=o.bits[std::size_t(l.first)]; double own=0; for (int j=0;j<l.links+l.ends;++j) own+=o.bits[std::size_t(l.first+j)].kg; const double bent=own*(under ? .1*w.g+2 : w.g*3)*l.length*.5, holds=b.q>.01 ? bends(b)*strong(b.mineral,G.chitin) : .2*kPull*radius(b)*b.w*b.h; const double slack=bent/std::max(holds,1e-30); t.break_+=std::min(5.,slack*slack); }      // each carries itself, and three times that when it moves
    int m=0; for (int i=0;i<n;++i) if (feet[i].clear>.6*most) feet[m++]=feet[i]; n=m; 
    if (n>0) {
        double height=1e18, root=0, z0=1e18, z1=-1e18, x0=1e18, x1=-1e18, sole=0; for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; height=std::min(height,feet[i].clear); root+=(o.bits[std::size_t(l.first)].a.y-feet[i].at.y)/n; z0=std::min(z0,feet[i].at.z); z1=std::max(z1,feet[i].at.z); x0=std::min(x0,feet[i].at.x); x1=std::max(x1,feet[i].at.x); sole=std::max(sole,radius(e)+(l.ends ? .45*e.L : 0)+std::fabs(e.way.z)*e.L*.5); }
        const bool over=o.centre.z>z0-sole && o.centre.z<z1+sole && o.centre.x>x0-sole && o.centre.x<x1+sole; const double each=M*g/n; double load=0, stress=0, longest=0;
        for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; longest+=l.length/n; const auto& seat=o.bits[std::size_t(l.row)];
            for (int j=0;j<l.links;++j) { const auto& b=o.bits[std::size_t(l.first+j)]; const auto& up=j ? o.bits[std::size_t(l.first+j-1)] : seat; const double dx=feet[i].at.x-b.a.x, dz=feet[i].at.z-b.a.z, arm=std::max(std::sqrt(dx*dx+dz*dz),.12*root);
                const double room=j ? up.muscle*kPi*up.w*up.h : std::min(3*kPi*b.w*b.h,.35*power(seat.muscleKg*3/1060,2./3)); const double lever=radius(b)*(b.q>.01 ? .8*(b.shell>.5 ? .8 : 1) : .4), has=kPull*room*lever; load=std::max(load,each*arm/std::max(has,1e-30));
                const double r=radius(b), across=std::sqrt(b.way.x*b.way.x+b.way.z*b.way.z), pull=each*arm/std::max(r,1e-9); if (b.q>.01) stress=std::max(stress,((each+pull)/(b.q*kPi*b.w*b.h)+each*across*b.L*.5/std::max(bends(b),1e-30))/strong(b.mineral,G.chitin)); else stress=std::max(stress,(each/(kPi*b.w*b.h)+each*across*b.L*.5/(kPi*r*r*r*.25))/(.5*kPull*b.muscle)); } }
        t.load=load; t.stress=stress; t.feet=n; t.stands=over && load<.45 && stress<.3; bears=t.stands ? 0 : std::min({1.,.45/std::max(load,1e-9),.3/std::max(stress,1e-9)})*(over ? .9 : .5); rootAt=root; farAt=longest;
        if (t.stands) { t.height=std::max(height,1e-6); const double swing=.3*std::sqrt(root)*std::sqrt(std::clamp(9.81/w.g,.5,2.)), quick=std::sqrt(std::min(1.,.35+.65*std::min(t.pace/4.1,1.))); const double duty=std::clamp(std::max(kPi/2*load/quick,kPi/2*stress*2),.18,.95);
            const double by=root*(1-duty)/(duty*swing), snap=6*quick*1.5*.4*longest/o.limbs[std::size_t(feet[0].limb)].links/std::max(radius(o.bits[std::size_t(o.limbs[std::size_t(feet[0].limb)].first)])*.8,1e-9)*root; t.run=std::min(by,snap*4); t.walk=std::min(.5*std::sqrt(w.g*root),.5*t.run); t.cost=.183*g/(.5*(root+longest))*(.6+1.5*load); if (n<3) t.break_+=.02; } }
    double girth=0; for (int i=0;i<o.trunk;++i) girth+=o.bits[std::size_t(i)].w/o.trunk;
    double flex=0; for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; flex+=(1.25-1./o.trunk)*(1-std::min(1.,b.q*5)*b.shell)/o.trunk; } const double trunkMuscle=[&] { double k=0; for (int i=0;i<o.trunk;++i) k+=o.bits[std::size_t(i)].muscleKg; return k; }(), quick=t.pace/4.1;
    if (!t.stands && p.realm!=Realm::open) { // on its belly
        const double c=.35*g/kWork/std::max(flex,.05)*(1+.5/std::sqrt(o.L));       // a slug 900 J/kg/m (Denny 1980), a snake of 100 g 23, and 170 where it must climb in folds (Walton et al. 1990)
        t.run=std::min(.18*std::sqrt(w.g*o.L),std::min(150.,60/std::sqrt(o.L))*quick*trunkMuscle/M*flex/(.35*g)); t.walk=.4*t.run; t.cost=c; t.stress=0; const double pushed=1+std::min(1.5,oars); t.run*=pushed; t.walk*=pushed; if (bears>0) { t.run+=bears*1.2*std::sqrt(w.g*rootAt*std::max(.1,quick)); t.walk+=bears*.4*std::sqrt(w.g*rootAt); t.cost=c*(1-bears)+bears*1.6*.183*g/(.5*(rootAt+farAt)); } double thick=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; thick+=b.kg*2*radius(b)/M; } const double heavy=1050*g*thick/1e4; t.break_+=heavy*heavy*heavy; const double tall=(o.high-o.low)/std::max(1e-9,std::min(2*girth,o.L*std::fabs(o.bits[std::size_t(o.trunk/2)].way.z)+(o.high-o.low)*.2)); if (tall>1.3) { t.walk*=.3; t.break_+=.3*(tall-1.3); } }       // its own weight on its lungs and vessels
    // ---- swimming; beats of a tail a second: Wardle 1975
    if (under || shore) { const double rho=1025, mu=1.2e-3, front=kPi*[&] { double a=0; for (int i=0;i<o.trunk;++i) a=std::max(a,o.bits[std::size_t(i)].w*o.bits[std::size_t(i)].h); return a; }(), d=2*std::sqrt(front/kPi), len=std::max(o.L,d); double push=flex*o.L*[&] { double a=0; for (int i=0;i<o.trunk;++i) a+=o.bits[std::size_t(i)].h*2/o.trunk; return a; }()*.3, drags=0, arms=0;
        for (int i=o.trunk;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; const double flat=b.sheet*b.L+b.L*b.w; push+=flat*std::min(1.,b.muscle*3); drags+=b.L*2*std::min(b.w,b.h)*.15; arms+=b.muscleKg; }
        const double f=d/len, form=1+1.5*power(f,1.5)+7*f*f*f; double v=.3*len; const double beat=6*power(len,-.7)*quick, burst=std::min(250*quick,57*beat)*(trunkMuscle*flex+arms); const auto cda=[&](double s) { const double Re=std::max(1e-6,rho*s*len/mu); return (Re<5e5 ? 1.33/std::sqrt(Re)+8/Re : .074*power(Re,-.2))*form*o.area+drags; }; double eta=.5; 
        for (int k=0;k<6;++k) { const double a=cda(v); eta=1.2/(1+std::sqrt(1+a/std::max(push,1e-30))); v=.5*v+.5*power(burst*eta/(.5*rho*a),1./3); } v=std::min(v,1.*len*beat); t.swim=v*(shore ? .5 : 1);
        double cruise=std::min(.5*v,power(t.restW*kWork*eta/(.5*rho*cda(.3*v)),1./3)); cruise=std::max(cruise,.05*v); const double c=.5*rho*cda(cruise)*cruise*cruise/(eta*kWork*M)+(p.realm==Realm::open ? .3*std::fabs(1-1025/dense)*9.8/std::max(kWork,1e-9)*.02/std::max(cruise,1e-3) : 0);
        double side=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; side+=b.L*(b.h*2+b.sheet); } t.turn=std::min(1.,.4+.3*side*.25/std::max(front,1e-30)*.5);
        if (p.realm==Realm::open || t.swim*.5>t.walk) { if (p.realm==Realm::open || cruise/c>t.walk/std::max(t.cost,1e-9)) { t.go=cruise; t.cost=c; } } t.best=std::max(t.swim,t.run); if (p.realm==Realm::open) { t.run=0; t.walk=0; t.best=t.swim; } }
    if (t.go==0) t.go=t.walk; t.best=std::max(t.best,t.run);
    // ---- flight: sheets on both sides
    if (!under) { double S=0, span=0, z=0, power_=0, root=1e30; int pairs=0; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; if (l.twin<0) continue; double s=0, out=0; for (int j=0;j<l.links;++j) { const auto& b=o.bits[std::size_t(l.first+j)]; s+=b.sheet*b.L*std::fabs(b.way.x); out=std::max(out,std::fabs(b.b.x)); power_+=b.muscleKg*(b.sheet>0); } if (s<=0) continue; const auto& b=o.bits[std::size_t(l.first)]; S+=s; span=std::max(span,2*out); z+=b.a.z*s; power_+=.3*o.bits[std::size_t(l.row)].muscleKg; root=std::min(root,bends(b)*strong(b.mineral,G.chitin)); ++pairs; }
        if (S>0) { z/=S; const double W=M*w.g, rho=w.air; double front=0; for (int i=0;i<o.trunk;++i) front=std::max(front,kPi*o.bits[std::size_t(i)].w*o.bits[std::size_t(i)].h); front+=.1*S*0; const double A=1.1*W*W/(2*rho*kPi*span*span/4), B=.5*rho*front*.15, vmp=power(A/(3*B),.25), stall=std::sqrt(2*W/(rho*S*(M<.001 ? 3 : 1.8))), v=std::max(vmp,stall); const auto ideal=[&](double s) { return A/s+B*s*s*s; }; const double P=ideal(v)+8.4/(span*span/S)*ideal(vmp), beat=power(M,3./8)*std::sqrt(w.g)*power(span,-23./24)*power(S,-1./3)*power(rho,-3./8), gives=power_*quick*std::min(200.,57*beat);
            if (gives>P*1.15 && std::fabs(z-o.centre.z)<.25*o.L+.3*S/std::max(span,1e-9) && W*.5*span*.25*2<root) { t.fly=v*std::min(2.,power(gives/P,1./3)); const double c=P/(kWork*M*v); t.go=.5*v; t.cost=c*1.3; t.best=std::max(t.best,t.fly); } } }
    // ---- its day
    const double tissueW=t.restW+t.brainKg*11*std::min(1.,t.pace/4.1)+eyes*5+outside*2e7*1.5/3.156e7; double spare=std::max(0.,t.oxygenW-tissueW); const double wants=t.cost*M*t.go; if (wants>.7*spare) t.go*=.7*spare/std::max(wants,1e-30); if (wants>9*t.restW) t.go=std::min(t.go,9*t.restW/(t.cost*M)); const double moves=t.cost*M*t.go*G.roam*.5; t.needW=std::max(tissueW+moves,lost)+1e-30; if (t.oxygenW<tissueW) t.break_+=20*(tissueW/std::max(t.oxygenW,1e-30)-1);
    if (t.stress>0) { const double k=t.stress*3; t.break_+=2*k*k*k*k; } if (!under && !shore) { t.break_+=(.02+p.dry)*(1-.95*G.seal)*2*o.area/std::max(M,1e-30); const double storm=.5*w.air*400*o.sheets*.15/(M*w.g); t.break_+=.5*storm*storm; }       // a tenth of its water a day through a bare square metre a kilogram; sheets catch the wind even when folded
    if (!under && !shore && t.C>p.C+1) { const double sheds=o.area*(40+10*(t.C-p.C)/std::max(shut,.05)*.1); if (t.needW>sheds) t.break_+=2*(t.needW/sheds-1); }
    t.deaths=.04+.30*power(M,-.25)*std::min(t.pace/2,2.)+t.break_;        // droughts, storms and floods ask nobody for its size
    // ---- its food
    const auto& head=o.bits[0]; const double r=G.mouth*radius(head); t.mouth=r; t.hardMouth=std::min(1.,head.q*8*(.3+.7*head.mineral/.72)); double hands=0, comb=0, longest=0, broad=0; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; const auto& b=o.bits[std::size_t(l.first)]; const double from=soma::len(b.a-o.bits[0].a); if (from<l.length) { hands+=kPull*b.muscle*kPi*b.w*b.h*.15; longest=std::max(longest,l.length-from); broad=std::max(broad,(l.length-from)*std::min(1.,12*radius(b)/l.length)); t.hardMouth=std::min(1.,t.hardMouth+b.q); } for (int j=0;j<l.links+l.ends;++j) { const auto& q=o.bits[std::size_t(l.first+j)]; comb+=(q.L*2*q.w*.01/(.01+q.w)+.5*q.sheet*q.L)*(from<l.length ? 1 : .2); } }
    t.bite=(kPull*head.muscle*kPi*head.w*head.h*.3)*(.1+.9*t.hardMouth)+hands*t.hardMouth; t.near=.7*t.length+longest+3*power(M,.25)*G.brain*(under ? .3 : 1); t.filter=kPi*r*r+comb*.3; t.reach=longest;
    if (!under && !shore && t.feet>=4 && t.stands) t.climbs=.8/(1+(M/15)*(M/15)); if (t.fly>0) t.climbs=1; if (!under && !t.stands && flex>.5) t.climbs=.4/(1+(M/3)*(M/3));
    t.gutKg=std::min(G.gut*M,.8*organs); const double pipe=o.L/(2*girth), flows=.4+.6*pipe/(.6+pipe);       // a long gut keeps food in order, a round one stirs new into old: Penry & Jumars 1987
    const double top_=(o.high-floor)+t.height+.3*o.L*flex+longest, busy=G.roam*.5;
    const double sees=std::min(std::min(under ? 15. : 300.,.02*t.sight/6e-7*.1)*std::min(1.,p.light*20),200.);
    for (int k=0;k<flesh;++k) { const auto& f=kFare[k]; if (p.gives[std::size_t(k)]<=0) continue; const double apart=(G.tune-f.suits)/.45, suits=1/(1+apart*apart); t.keeps[std::size_t(k)]=f.kept*flows*(.15+.85*suits); double finds; const double chews=1-f.tough*(1-t.hardMouth);
        if (k==motes) finds=t.filter*(under || shore ? std::max(p.current,t.go*G.roam) : 0)*f.stock*.6; else { double wide=2*r+.4*broad, access=1; if (k==leaves) { access=std::max(t.climbs,std::clamp(top_/std::max(p.tall,1e-3),.02,1.)); } if (k==seeds) { wide+=.15*sees+.1*t.near; access=.4+.6*t.climbs; } if (p.realm==Realm::open) access=0; finds=wide*t.go*busy*f.stock*access*chews; }
        const double gut=t.gutKg*f.joule/(f.days*86400*4.1/std::max(t.pace,1e-6)); t.finds[std::size_t(k)]=finds; t.gut[std::size_t(k)]=gut; }
    { const auto& f=kFare[flesh]; const double apart=(G.tune-f.suits)/.45; t.keeps[flesh]=f.kept*flows*(.15+.85/(1+apart*apart)); t.gut[flesh]=t.gutKg*f.joule/(f.days*86400*4.1/std::max(t.pace,1e-6)); t.near+=sees; }       // flesh: here only what the gut takes; what it finds depends on the others
    t.young=std::max(G.young*M,1e-9); t.youngLeast=under ? 2e-9 : shore ? 1e-7 : 2e-5*(.2+p.dry); t.tissue=7e6+1.2e7*hard/M; return t; }

/// What goes down of a food at a stock of 0..1, W.
inline double eats(const Trait& t, int food, double stock) { const double f=t.finds[std::size_t(food)]*stock, g=t.gut[std::size_t(food)]; return f>0 ? f*g/(f+g) : 0; }

// GIVEN(hides): nine in ten that a hunter comes near are not noticed or get away before the chase; by colours, burrows and nights.
/// How well one hunts another, m2 a second.
inline double hunts(const Trait& a, const Trait& b) {
    const double size=b.kg/a.kg; if (size>6 || size<1e-6) return 0; const double s=size*size*size, v=b.best*b.turn/std::max(a.best*a.turn,1e-9), v2=v*v, k=b.tough/std::max(a.bite,1e-12);
    const double meets=.2*(std::min(a.near,40*b.length)+.5*b.length)*(a.go*a.roam*.5+b.go*b.roam*.5+1e-3*a.reach); return meets*size/(size+.01)*(1/(1+s))*(1/(1+v2*v2))*(1/(1+k*k)); }

// ---- Descent ------------------------------------------------------------------------------------------------------------------------------------------
struct Kin { int number=0, parent=-1, place=0; double born=0, gone=-1; Genome genome; Trait trait; double many=0; double worth=0; std::array<double,foods> diet{}; double hunted=0, full=0; };       // many: a m2 of its place; worth: ln of grown children each leaves

class Descent {
public:
    static constexpr int kMost=160;
    World world; std::vector<Kin> living, gone; std::vector<std::array<double,foods>> stock; embryo::Dice dice; long tries=0; double ageMy=0; int numbers=0; double myPerTry=.02;
    explicit Descent(World w, std::uint64_t seed) : world(std::move(w)), dice(seed) {
        stock.resize(world.places.size()); for (auto& s:stock) s.fill(1);
        // GIVEN(first): the first animal: half a gram of flesh with a mouth, a gut and some muscle; by cells that stay together.
        if (world.places.empty()) return;
        Kin k; k.genome.g[embryo::gMass]=-49; k.genome.g[embryo::gRoam]=40; k.genome.g[embryo::gYoung]=-40; k.genome.g[embryo::gTune]=-20; k.genome.g[embryo::gGut]=20; k.number=numbers++; int best=-1; double top=-1e9;
        for (int i=0;i<int(world.places.size());++i) { k.place=i; k.trait=reckon(k.genome,i); k.many=1; const double v=leaves(k.trait,i,k.diet,nullptr)+(wet(world.places[std::size_t(i)].realm) ? 100 : 0); if (v>top) { top=v; best=i; } }
        k.place=best; k.trait=reckon(k.genome,best); k.many=1e-3; living.push_back(k); }

    Trait reckon(const Genome& g, int place) { const Whole w(g); embryo::grow(g,w,*small_); return judge(world,world.places[std::size_t(place)],*small_,w); }

    /// ln of the grown children one leaves among those who live there now; what it lives from goes into `diet`.
    double leaves(const Trait& t, int place, std::array<double,foods>& diet, double* eaten, int self=-1, double* full=nullptr) const {
        const auto& s=stock[std::size_t(place)]; double take[foods]{}, sum=0; double prey=0, killed=0;
        for (const auto& k:living) if (k.place==place && k.number!=self) { const double a=hunts(t,k.trait); prey+=a*k.many*k.trait.kg*kFare[flesh].joule; const double h=hunts(k.trait,t); if (h>0) killed+=h*k.many*k.diet[flesh]*k.full; }
        for (int k=0;k<flesh;++k) take[k]=eats(t,k,s[std::size_t(k)])*t.keeps[std::size_t(k)]; const double gut=t.gut[flesh]; if (full) *full=gut/(prey+gut+1e-30); take[flesh]=gut>0 ? prey*gut/(prey+gut)*t.keeps[flesh] : 0;
        double all=0; for (double v:take) all=std::max(all,v); if (all<=0) { diet.fill(0); return -20; } for (int k=0;k<foods;++k) { const double q=take[k]/all; diet[std::size_t(k)]=q*q*q; sum+=diet[std::size_t(k)]; } double gains=0; for (int k=0;k<foods;++k) { diet[std::size_t(k)]/=sum; gains+=diet[std::size_t(k)]*take[k]; }
        const double yearly=killed*3.156e7; if (eaten) *eaten=yearly; const double spare=gains-t.needW, dies=t.deaths+yearly; if (spare<=0) return std::max(-20.,-3+2*spare/t.needW); 
        const double S=std::min(spare,3*t.restW)*3.156e7, grow=t.tissue*t.kg/S, child=std::min(t.young,.5*t.kg), born=S/(1.3*t.tissue*child)*(child/(child+t.youngLeast)); return dmath::log(std::max(1e-30,.5*born/dies))-dies*grow*dmath::log(t.kg/child); }

    /// Numbers follow food: a step for everybody.
    void settle(double rate=.5) {
        for (auto& k:living) { double e=0; k.worth=leaves(k.trait,k.place,k.diet,&e,k.number,&k.full); k.hunted=e; }
        for (auto& k:living) k.many*=dmath::exp(std::clamp(k.worth*rate*.5,-.3,.3));
        for (std::size_t p=0;p<world.places.size();++p) for (int f=0;f<flesh;++f) { const double gives=world.places[p].gives[std::size_t(f)]; if (gives<=0) continue; double taken=0; for (const auto& k:living) if (k.place==int(p)) taken+=k.many*eats(k.trait,f,stock[p][std::size_t(f)])*k.diet[std::size_t(f)]; auto& s=stock[p][std::size_t(f)]; s=std::clamp(s+(gives*(1-s)-taken)/(gives+taken/s)*.3,1e-6,1.); }
        for (std::size_t i=0;i<living.size();) { auto& k=living[i]; if (k.many*k.trait.kg<1e-9 || k.many*world.places[std::size_t(k.place)].share*5e14<500) { k.gone=ageMy; gone.push_back(k); living.erase(living.begin()+long(i)); if (living.empty()) return; } else ++i; } }

    void run(long children) { for (long i=0;i<children && !living.empty();++i) { step(); if (i%4==0) settle(); } }

    /// One child tries its luck.
    void step() {
        ++tries; ageMy+=myPerTry; const int from=dice.pick(int(living.size())); const Kin of=living[std::size_t(from)]; const auto genome=embryo::child(of.genome,dice); if (genome==of.genome) return; int place=of.place; if (dice.roll()<.12) place=dice.pick(int(world.places.size())); if (!near(of.place,place)) place=of.place;
        Kin k; k.genome=genome; k.place=place; k.trait=reckon(genome,place); double e=0; k.worth=leaves(k.trait,place,k.diet,&e,of.number,&k.full); if (k.worth<=-19) return; const bool same=place==of.place; double like=0, a=0, b=0; std::array<double,foods> diet{}; const double was=leaves(of.trait,of.place,diet,nullptr,of.number); for (int f=0;f<foods;++f) { like+=k.diet[std::size_t(f)]*diet[std::size_t(f)]; a+=k.diet[std::size_t(f)]*k.diet[std::size_t(f)]; b+=diet[std::size_t(f)]*diet[std::size_t(f)]; }
        like/=std::sqrt(a*b)+1e-30; const double size=std::fabs(dmath::log(k.trait.kg/of.trait.kg)); const bool own=!same || like<.7 || size>1.6;
        if (own && k.worth>.05) { k.number=numbers++; k.parent=of.number; k.born=ageMy; k.many=std::min(of.many*.02,1e-3/k.trait.kg); if (int(living.size())>=kMost) drop(); living.push_back(k); return; }
        if (same && k.worth>was-.002*dice.roll()) { auto& o=living[std::size_t(from)]; k.number=of.number; k.parent=of.parent; k.born=of.born; k.many=of.many*of.trait.kg/k.trait.kg; o=k; } }

private:
    std::shared_ptr<Small> small_=std::make_shared<Small>();
    void drop() { std::size_t w=0; for (std::size_t i=1;i<living.size();++i) if (living[i].many*living[i].trait.kg<living[w].many*living[w].trait.kg) w=i; living[w].gone=ageMy; gone.push_back(living[w]); living.erase(living.begin()+long(w)); }
    bool near(int a, int b) const { if (a==b) return true; const auto x=world.places[std::size_t(a)].realm, y=world.places[std::size_t(b)].realm; const int far=std::abs(world.places[std::size_t(a)].belt-world.places[std::size_t(b)].belt); if (far>1) return false; if (x==y) return true; if (far) return false; const auto step=[](Realm r) { return r==Realm::open ? 0 : r==Realm::bed ? 1 : r==Realm::shore ? 2 : 3; }; return std::abs(step(x)-step(y))==1; }
};

} // namespace aiverse::genesis::descent

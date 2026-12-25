// How bodies move (src/Locomotion.h) against living animals. Bodies are put together from measured mass, hip height and price of running
// [Pontzer 2007: J Exp Biol 210, 1752, table 1], levers of legs and the muscle a newton asks for [Biewener 1989, 1990; Kram & Taylor 1990];
// what comes out (price, speed, gait) was measured by others and is not put in.
#include "Locomotion.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
namespace lo=aiverse::genesis::locomotion; namespace so=aiverse::genesis::soma; using so::V;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #test); } while(false)
namespace {
constexpr double kPi=so::kPi;
struct Beast { const char* name; double kg, hip, cost; int legs; bool warm; };
constexpr Beast kBeasts[]={{"rat",.21,.049,19.5,4,true},{"guinea fowl",1.3,.203,8.37,2,true},{"cat",3.9,.22,8.04,4,true},{"turkey",5.3,.358,6.19,2,true},{"otter",11.1,.261,7.84,4,true},{"rhea",19.9,.82,4.22,2,true},{"goat",23,.429,5,4,true},{"emu",40.1,.816,3.56,2,true},{"ostrich",103,1.19,2.21,2,true},{"horse",431,1.24,2.41,4,true},{"elephant",1542,1.68,1.8,4,true},{"painted quail",.04,.052,24.12,2,true},{"bobwhite",.13,.1,21.07,2,true},{"mink",.87,.075,14.87,4,true},{"platypus",1.4,.078,13.74,4,true},{"cockroach",.00418,.022,62.31,6,false},{"lizard",.008,.033,40.2,4,false},{"iguana",.051,.048,27.74,4,false},{"skink",.47,.06,18.51,4,false}};

so::Rod rod(int parent,V a,V b,double r,double kg,double muscle,int order,bool chitin=false) { so::Rod q; q.parent=parent; q.a=a; q.b=b; q.order=order; const V d=so::unit(b-a); q.side=std::fabs(d.x)<.9 ? so::unit(so::cross({0,1,0},std::fabs(d.y)<.99 ? d : V{0,0,1})) : V{0,0,1}; if (std::fabs(so::dot(q.side,d))>1e-9) q.side=so::unit(q.side-d*so::dot(q.side,d)); q.up=so::unit(so::cross(d,q.side)); q.wideA=q.wideB=q.highA=q.highB=r; q.mass=kg; q.kg[so::muscle]=kg*muscle; q.kg[so::soft]=kg*(1-muscle); q.centre=(a+b)*.5; const double l=so::len(b-a); q.inertia={kg*(l*l/12+r*r/4),kg*(l*l/12+r*r/4),kg*r*r/2}; q.hardR=.45*r; q.hardT=.2*r; q.stiff=18e9; q.strong=chitin ? 72e6 : 200e6; q.dense=2000; q.low=-1; q.high=1; return q; }
/// Trunk with legs that zigzag; the bend of the leg follows from the measured levers.
so::Body beast(double kg,double hip,int legs,bool warm) { so::Body b; b.life.warm=warm; b.life.bodyC=warm ? 38 : 30; b.life.restW=(warm ? 3.4 : .35)*std::pow(kg,.75); b.life.oxygenW=(warm ? 40 : 4)*std::pow(kg,.85); const double r=.5*std::cbrt(kg*.8/(1050*kPi*.75)), l=6*r*.5; const double legKg=kg*(legs==2 ? .2 : legs==4 ? .08 : .04), body=kg-legKg*legs; b.rods.push_back(rod(-1,{0,hip,-l},{0,hip,l},r,body,.25,0));
    const double lever=.1*hip, gain=std::min(1.2,.27*std::pow(kg,.26)), R=std::min(lever/gain,.75*hip), active=.28, fibre=active*lever/R/2; const int rows=std::max(1,(legs+1)/2);
    for (int i=0;i<legs;++i) { const double s=i%2 ? -1 : 1, z=rows==1 ? 0 : l*.9*(1-2.*(i/2)/(rows-1)), x=s*r*.6; const V p[4]={{x,hip,z},{x,hip*.55,z+R},{x,hip*.2,z-R},{x,0,z}}; int parent=0; const double part[3]={.65,.25,.1}; for (int k=0;k<3;++k) { const double long_=so::len(p[k+1]-p[k]), kgk=legKg*part[k]; auto q=rod(parent,p[k],p[k+1],std::sqrt(kgk/(1050*kPi*long_)),kgk,k==2 ? .1 : .6,1,kg<.005); q.chain=i+1; q.link=k; q.axis={1,0,0}; b.rods.push_back(q); parent=int(b.rods.size())-1;
            const double m=legKg*(k==0 ? .25 : k==1 ? .35 : .3), F=m/(1060*fibre)*250e3; for (double sign:{1.,-1.}) { so::Muscle u; u.joint=parent; u.from=q.parent; u.to=parent; u.kg=m/2; u.fibre=fibre; u.force=F; u.lever=k==0 ? 1.5*lever : lever; u.sign=sign; u.slow=.5; if (k) { u.tendon=hip*.5; u.tendonArea=2.5*kg*9.81/(legs==2 ? 1 : 2)*R/lever/45e6; } b.muscles.push_back(u); } }
        b.ground.push_back({parent,p[3],1e-2*hip*hip,1}); }
    b.coats.resize(b.rods.size()); for (const auto& q:b.rods) b.mass+=q.mass; b.length=2*l; b.height=hip+r; return b; }

void close(so::Body& b) { b.coats.resize(b.rods.size()); b.mass=0; for (const auto& q:b.rods) b.mass+=q.mass; }
/// A bird: a small two-legged beast with wings on it and a fifth of its weight in the muscle that beats them.
so::Body bird(double kg,double span,double area) { auto b=beast(kg*.8,.25*std::cbrt(kg),2,true); const double y=b.rods[0].a.y; for (double s:{1.,-1.}) { auto q=rod(0,{s*.02*span,y,0},{s*span/2,y,0},.012*span,kg*.1,.8,1); q.axis={0,0,1}; q.low=-1.1; q.high=1.1; b.rods.push_back(q); const int r=int(b.rods.size())-1; so::Muscle u; u.to=r; u.joint=r; u.kg=kg*.1; u.fibre=.04*span; u.force=u.kg/(1060*u.fibre)*250e3; u.lever=.02*span; u.slow=.2; b.muscles.push_back(u); so::Membrane m; m.rods={r}; m.edge={q.a,q.b}; m.rim={q.a-V{0,0,area/span},q.b-V{0,0,area/span}}; m.area=area/2; m.feathered=true; b.membranes.push_back(m); } b.life.bodyC=41; b.life.oxygenW=150*std::pow(kg,.8); close(b); return b; }
/// A long body that bends: fish or snake. slim: length over width; meat: share of muscle.
so::Body worm(double kg,double slim,double meat,bool land) { so::Body b; const double r=std::cbrt(kg/(1000*kPi*2*slim)), l=2*r*slim; const int n=land ? 40 : 12; b.length=l; for (int i=0;i<n;++i) { auto q=rod(i-1,{0,r,l/2-l*i/n},{0,r,l/2-l*(i+1)/n},r,kg/n,meat,0); q.swing=land ? .25 : .12; q.low=-.05; q.high=.05; b.rods.push_back(q); if (i) { so::Muscle u; u.from=i-1; u.to=i; u.joint=i; u.kg=kg*meat/(n-1); u.fibre=l/n; u.force=u.kg/(1060*u.fibre)*250e3; u.lever=.6*r; u.slow=.3; b.muscles.push_back(u); } } if (land) for (int i=0;i<n;++i) b.ground.push_back({i,{0,0,b.rods[std::size_t(i)].centre.z},r*l/n,0}); b.life.bodyC=land ? 30 : 15; b.life.restW=(land ? .35 : .27)*std::pow(kg,.8); b.life.oxygenW=(land ? 3 : 1.5)*std::pow(kg,.85); close(b); return b; }

bool within(double x,double want,double times) { return x>0 && x<want*times && x>want/times; }
struct Bird { const char* name; double kg,span,area; bool flies; };
constexpr Bird kBirds[]={{"starling",.085,.36,.0202,true},{"pigeon",.4,.65,.065,true},{"mallard",1.1,.89,.1,true},{"swan",10,2.3,.65,true},{"ostrich with wings",100,2,.9,false}};

void running() {      // price and gait on the ground
    double tops=0,sum=0,off=0,sx=0,sy=0,sxx=0,sxy=0; const int n=int(std::size(kBeasts)); const lo::World earth;
    for (const auto& k:kBeasts) { const auto b=beast(k.kg,k.hip,k.legs,k.warm); CHECK(so::wrong(b).empty()); const auto f=lo::frame(b); const auto m=lo::quick(f,earth); CHECK(m.stands && m.step.can); const double v=1.2*std::sqrt(9.81*k.hip); const auto g=lo::search(f,earth,v); CHECK(g.can);
        const double hirt=25.5/3.6*std::pow(k.kg,.26)*(1-std::exp(-22*std::pow(k.kg,-.6)));      // [Hirt et al. 2017: Nat Ecol Evol 1, 1116, supplement, table 4]
        std::printf("%-14s %9.4f kg  %.2f m/s %-5s %6.2f J/kgm, measured %6.2f   top %5.2f m/s, by size %5.2f\n",k.name,k.kg,v,lo::name(f,g),g.cost,k.cost,m.step.top,hirt); CHECK(within(g.cost,k.cost,2.2)); tops+=std::log(m.step.top/hirt)/n; CHECK(within(m.step.top,hirt,2.3));
        const double e=std::log(g.cost/k.cost),x=std::log(k.kg),y=std::log(g.cost); sum+=e; off+=e*e; sx+=x; sy+=y; sxx+=x*x; sxy+=x*y; }
    const double ratio=std::exp(sum/n), spread=std::exp(std::sqrt(off/n-sum*sum/n/n)), slope=(n*sxy-sx*sy)/(n*sxx-sx*sx); std::printf("price of running: %.2f of the measured, spread x%.2f, falls with mass as %.3f (measured in these -.26)\n",ratio,spread,slope); std::printf("greatest speed: %.2f of what their size says\n",std::exp(tops)); CHECK(within(std::exp(tops),1,1.5)); CHECK(within(ratio,1,1.1)); CHECK(spread<1.5); CHECK(slope<-.15 && slope>-.35);
}
void gaits() {        // which gait at which speed
    const lo::World earth; const auto horse=lo::frame(beast(431,1.24,4,true)); const auto at=[&](const lo::Frame& f,double fr) { return lo::search(f,earth,fr*std::sqrt(9.81*f.leg[0].h)); };
    const auto slow=at(horse,.2), fast=at(horse,1.5); std::printf("horse: %s with %.0f %% of the time on a foot, then %s with %.0f %%\n",lo::name(horse,slow),slow.duty*100,lo::name(horse,fast),fast.duty*100); CHECK(slow.duty>.55 && fast.duty<.45);
    { auto t=slow; lo::Trace a,b; lo::price<64>(horse,earth,t,&a); t=fast; lo::price<64>(horse,earth,t,&b); CHECK(a.least>=2); CHECK(b.least==0); double w=0; for (const auto& p:a.push) for (int k=0;k<4;++k) w+=p[std::size_t(k)]/64; CHECK(within(w,horse.mass*9.81,1.001)); }
    // Man in weakened gravity turned to a run at 1.98 m/s on the Earth and at .97 m/s at a tenth [Kram et al. 1997: J Exp Biol 200, 821]
    const auto man=lo::frame(beast(70,.89,2,true)); double before=1e9; for (double g:{1.,.6,.4,.1}) { lo::World w; w.g=9.81*g; double turn=0; for (double v=.4;v<3 && turn==0;v+=.05) if (lo::search(man,w,v).duty<.5) turn=v; std::printf("man at %.1f g runs from %.2f m/s, Froude %.2f\n",g,turn,turn*turn/w.g/.89); CHECK(turn>0 && turn<before); before=turn; if (g==1) CHECK(within(turn,1.98,1.25)); if (g==.1) CHECK(within(turn,.97,1.8)); }
}
void others() {       // water, air, trunks, bellies
    const lo::World earth; lo::World moon; moon.g=1.62; moon.air=moon.water=false;
    for (const auto& k:kBirds) { const auto b=bird(k.kg,k.span,k.area); CHECK(so::wrong(b).empty()); const auto m=lo::quick(b,earth); const double P=m.fly.cost*m.fly.speed*b.mass+b.life.restW, met=64.64*std::pow(b.mass,.782), U=15.9*std::pow(b.mass,.13);      // [Rayner 1990, in Ward et al. 2001: J Exp Biol 204, 3311]; [Alerstam et al. 2007: PLoS Biol 5, e197]
        std::printf("%-18s flies: %s %s  %.1f m/s, by size %.1f; %.1f W, by size %.1f\n",k.name,m.fly.can ? "yes" : "no",m.fly.why,m.fly.speed,U,P,met); CHECK(m.fly.can==k.flies); if (k.flies) { CHECK(within(m.fly.speed,U,1.5)); CHECK(within(P,met,2.5)); } CHECK(!lo::quick(b,moon).fly.can); }
    for (double kg:{.1,1.,10.}) { const auto b=worm(kg,5.5,.55,false); const auto m=lo::quick(b,earth); const double P=m.swim.cost*m.swim.speed*kg+b.life.restW; std::printf("fish %5.1f kg swims %.2f m/s, at most %.2f; %.2f W, measured about %.1f\n",kg,m.swim.speed,m.swim.top,P,kg); CHECK(m.swim.can && !m.step.can && !m.fly.can && !m.climb.can); CHECK(within(P,kg,5)); }      // [Videler 1993: a fish at its best speed burns as many watts as it has kilograms]
    { const auto m=lo::quick(worm(.1,45,.5,true),earth); std::printf("snake crawls: %.1f J/kgm, measured 23; at most %.2f m/s\n",m.crawl.cost,m.crawl.top); CHECK(m.crawl.can && !m.step.can && within(m.crawl.cost,23,1.5)); }      // [Walton et al. 1990: Science 249, 524]
    for (const auto& [kg,want]:{std::pair{.16,131.6},{.47,110.5},{1.38,109.1}}) { const auto m=lo::quick(beast(kg,.12*std::cbrt(kg),4,true),earth); std::printf("climber %.2f kg: %.0f J/kgm, measured %.0f\n",kg,m.climb.cost,want); CHECK(m.climb.can && within(m.climb.cost,want,3)); }      // [Hanna & Schmitt 2011]
}
void limits() {       // what cannot be
    lo::World w; const auto cat=beast(3.9,.22,4,true); CHECK(lo::quick(cat,w).stands); w.g=9.81*40; CHECK(!lo::quick(cat,w).stands); w=lo::World{}; auto lame=cat; lame.muscles.clear(); CHECK(!lo::quick(lame,w).step.can);
    auto off=lo::frame(cat); for (int k=0;k<off.legs;++k) off.leg[std::size_t(k)].share=k<2 ? 1.5 : -.5; CHECK(!lo::quick(off,w).stands);
    std::uint64_t seed=7; const auto r=[&] { seed=seed*6364136223846793005ull+1442695040888963407ull; return double(seed>>40)/double(1<<24); };
    for (int i=0;i<4000;++i) { const auto f=lo::frame(beast(std::pow(10,r()*9-5),.02+r()*r()*3,1+int(r()*24),r()>.5)); lo::World p; p.g=.1+r()*40; p.airDense=r()*60; const auto m=lo::quick(f,p); for (const auto* y:{&m.step,&m.swim,&m.fly,&m.glide,&m.climb,&m.crawl}) CHECK(std::isfinite(y->speed) && std::isfinite(y->cost) && std::isfinite(y->top) && y->cost>=0 && y->speed>=0); }
}
void pace() { const auto b=beast(23,.429,4,true); const lo::World w; double s=0; const auto now=[] { return std::chrono::steady_clock::now(); }; const auto us=[](auto d) { return std::chrono::duration<double,std::micro>(d).count(); }; auto t=now(); for (int i=0;i<2000;++i) s+=lo::frame(b).mass; const double a=us(now()-t)/2000; const auto f=lo::frame(b); t=now(); for (int i=0;i<2000;++i) s+=lo::quick(f,w).step.cost; const double q=us(now()-t)/2000; t=now(); for (int i=0;i<20;++i) s+=lo::search(f,w,2).cost; std::printf("frame %.1f us, quick %.1f us, search %.2f ms%s\n",a,q,us(now()-t)/20000,s>0 ? "" : " "); }
}
int main() { try { running(); gaits(); others(); limits(); pace(); return 0; } catch (const std::exception& e) { std::fprintf(stderr,"locomotion: %s\n",e.what()); return 1; } }

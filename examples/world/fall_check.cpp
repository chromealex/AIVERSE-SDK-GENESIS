// The fall into a black hole against what is known in closed form, and the camera as a hand would drive it.
//   c++ -std=c++20 -O2 -I. examples/world/fall_check.cpp -o fall_check && ./fall_check
#include "Fall.h"
#include <cstdio>
#include <string>

using namespace genesis::world;

namespace {
int bad=0;
void near(const std::string& what, double a, double b, double part) { if(!(std::fabs(a-b)<=part*std::max(std::fabs(b),1e-12))) { ++bad; std::printf("FAIL %s: %.9g, must be %.9g\n",what.c_str(),a,b); } }
void must(bool yes, const std::string& what) { if(!yes) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
using genesis::planet::kPi;
constexpr double kSgrA=4.30e6*fall::kSun, kM87=6.5e9*fall::kSun, dt=1/60.;
const double none[2]{0,0};
Fall over(double mass, double r, bool hang) {
    Fall f; const double m=fall::seconds(mass)*fall::kLight; f.start(3,2*m,Vec{0,0,1}*(r*m),course::axes(course::looking({0,0,1},{0,1,0})),none,hang); return f;
}
/// Light that comes straight down, by the clock of free fall: T + this is the time it left.
double sent(double r) { const double x=std::sqrt(r/2); return 4*(x*x/2-x+std::log1p(x)); }
double turned(const View& a, const View& b) { return std::acos(course::clamp((dot(a.axes.x,b.axes.x)+dot(a.axes.y,b.axes.y)+dot(a.axes.z,b.axes.z)-1)/2,-1,1))*180/kPi; }
}

int main() {
    // The numbers of the page: horizon to centre, 4GM/3c3 from rest at infinity and pi GM/c3 at the very most.
    near("Sagittarius A*",fall::left(2,1)*fall::seconds(kSgrA),4/3.*fall::seconds(kSgrA),1e-4);
    near("Sagittarius A*, s",fall::left(2,1)*fall::seconds(kSgrA),28.24,2e-3); near("M87*, hours",fall::left(2,1)*fall::seconds(kM87)/3600,11.86,2e-3);
    near("the longest life inside",fall::left(2,0),kPi,1e-3);
    // The stretch by the time left does not know the mass: 4/9 t2.
    for(double mass:{10*fall::kSun,kSgrA,kM87}) { const double u=fall::seconds(mass), t=.05, r=std::cbrt(4.5*t*t/(u*u)); near("stretch",fall::tide(r,u),4/(9*t*t),1e-9); }
    { const Fall s=over(kSgrA,10,true), star=over(10*fall::kSun,1000,true); must(s.person()<2 && s.craft()<2,"Sagittarius A* lets a craft in whole"); must(star.craft()>2 && star.person()>star.craft(),"a hole of ten suns does not"); }

    // From far away in free fall, in true time.
    { Fall f=over(kSgrA,30,false); bool in=false; double wall=0, page=0, own=0, sky=0, r0=0, own0=0, far0=0, earth0=0, sum=0, last=0, fast=0, stop=0, most=0; View was=f.view(); std::string slow;
      while(f.step(dt) && page<600) {
          page+=dt; const View v=f.view(); near("the far clock against the light of Hole.h",f.rate(),hole::Eye(f.r(),f.v()).look(kPi).shift,1e-6); must(std::isfinite(length(v.eye)+f.v()+f.rate()+f.felt()+f.left()),"a number"); most=std::max(most,turned(was,v)); was=v;
          if(f.r()>2) { near("the Earth's pace over the horizon",f.pace(),f.rate()+(fall::river(f.r())*std::cosh(std::atanh(f.v()))-std::sinh(std::atanh(f.v())))/(1-2/f.r()),1e-6); must(f.pace()>=1,"the Earth is never behind"); fast=std::max(fast,f.pace()); }
          if(r0 && f.r()>2.01) { near("falling from far away",f.pace(),1/(1-2/f.r()),2e-3); sum+=f.pace()*(f.own()-last); near("time on the Earth",f.earth()-earth0,sum,.02); } last=f.own();
          if(!r0 && f.r()<5 && std::fabs(f.v())<1e-3) { r0=f.r(); own0=f.own(); far0=f.far(); earth0=f.earth(); }
          if(in) must(f.earth()==stop && f.pace()==0,"no time of the Earth inside");
          if(!in && f.inside()) { in=true; stop=f.earth(); must(fast>50,"the Earth races at the horizon: "+std::to_string(fast)); must(stop>f.far(),"more has passed than is seen"); wall=page; own=f.own(); sky=f.left(); near("seen from the horizon the far clock goes at half pace",f.rate(),.5,.02); near("tempo",f.tempo(),1,1e-6); must(!f.hang(),"no hanging inside"); }
          if(f.dark()<1 && in) wall+=0;
          if(f.dark()>=1 && !slow.size()) { slow="end"; near("horizon to centre, s",f.own()-own,sky,.01); near("in true time",page-wall,28.2,.01);
              near("own time of the fall",f.own()-own0,std::sqrt(2)/3*(std::pow(r0,1.5)-std::pow(f.r(),1.5))*fall::seconds(kSgrA),2e-3);
              near("the far clock",f.far()-far0,f.own()-own0+(sent(f.r())-sent(r0))*fall::seconds(kSgrA),2e-3); std::printf("from 30 M: %.0f s to the horizon, %.1f s inside\n",wall,page-wall); }
      }
      must(in && !f.on(),"comes to the end"); must(page<200,"comes in time: "+std::to_string(page)); must(most<2.5,"the head turns by "+std::to_string(most)); }

    // The head levels itself: the hole ends up straight below, also when the fall begins with a turned and tilted view.
    for(double roll:{0.,1.,-2.4,3.1}) { Fall f; const double m=fall::seconds(kSgrA)*fall::kLight; const Vec z=course::unit({.2,.1,1}); f.start(3,2*m,Vec{0,0,1}*(20*m),course::axes(course::looking(z,{std::sin(roll),std::cos(roll),0})),none,false);
      while(f.r()>.5) f.step(dt);
      const View v=f.view(); must(std::fabs(length(v.axes.x)-1)+std::fabs(dot(v.axes.x,v.axes.z))+std::fabs(dot(v.axes.y,v.axes.z))<1e-9,"square axes"); must(std::fabs(v.axes.x.z)<.02 && v.axes.y.z>.5,"the head is level: "+std::to_string(v.axes.x.z)); }

    // Two frames a second show the same fall in the same time.
    { double page[2]{}; for(int k=0;k<2;++k) { Fall f=over(kSgrA,30,false); const double d=k ? .5 : dt; while(f.dark()<1) { f.step(d); page[k]+=d; } } near("a slow page",page[1],page[0],.02); }

    // Hanging: the rate, the weight, down to the closest place and up again, and let go from rest: a cycloid.
    { Fall f=over(kSgrA,6,true); f.push(1e-9); for(int i=0;i<60;++i) f.step(dt); near("stands",f.r(),6,1e-9); near("rate",f.rate(),1/std::sqrt(1-2/6.),1e-9); near("clocks",f.far()/f.own(),1/std::sqrt(1-2/6.),1e-9); near("pace",f.pace(),f.rate(),1e-9); near("the Earth",f.earth(),f.far(),1e-9);
      near("v",f.v(),std::sqrt(2/6.),1e-9); near("weight",f.felt(),fall::kLight/fall::seconds(kSgrA)/(36*std::sqrt(1-2/6.)),1e-9); must(f.left()<0,"does not fall");
      double t=0; for(;t<90 && f.r()>Fall::kClosest;t+=dt) { f.push(1); f.step(dt); } must(f.r()==Fall::kClosest,"down to the edge"); std::printf("from 6 M to the edge in %.0f s, clock %.1f times\n",t,f.rate()); for(int i=0;i<90;++i) f.step(dt); near("rate at the edge",f.rate(),Fall::kFast,1e-6); near("pace at the edge",f.pace(),Fall::kFast,1e-6); near("tempo at the edge",f.tempo(),1,.05);
      { const double own=f.own(), earth=f.earth(); for(int i=0;i<60;++i) f.step(dt); near("a second at the edge, ten minutes on the Earth",(f.earth()-earth)/(f.own()-own),600,1e-6); near("v",f.v(),std::sqrt(2/f.r()),1e-9); must(f.v()<.999999,"in the reach of Hole.h"); }
      for(t=0;t<60 && f.r()<5;t+=dt) { f.push(-1); f.step(dt); } must(f.r()>=5,"up again"); std::printf("back to 5 M in %.0f s\n",t); for(int i=0;i<120;++i) f.step(dt);
      const double r=f.r(), own=f.own(); f.release(); must(!f.hanging(),"let go"); near("energy",fall::energy(f.r(),std::atanh(f.v())),std::sqrt(1-2/r),1e-9);
      near("left",f.left()>0 ? f.left() : fall::left(r,std::sqrt(1-2/r))*fall::seconds(kSgrA),kPi*std::sqrt(r*r*r/8)*fall::seconds(kSgrA),2e-3);
      while(f.dark()<1) f.step(dt);
      near("a fall from rest",f.own()-own,kPi*std::sqrt(r*r*r/8)*fall::seconds(kSgrA),2e-3); }

    // The button alone brings to the edge, from an orbit and from a fall; a push stops it.
    for(double r:{8.,30.,60.}) { Fall f=over(kSgrA,r,true); double t=0; for(;t<90 && f.r()>Fall::kClosest;t+=dt) { f.step(dt); } must(f.r()==Fall::kClosest && t<45,"to the edge by itself"); std::printf("from %.0f M let down to the edge in %.0f s\n",r,t); f.step(dt); must(!f.sinking(),"stands");
      for(int i=0;i<240;++i) f.step(dt); const double sky=kPi-hole::Eye(f.r(),f.v()).edge(); near("the sky in the picture",2*sky/f.fov(),.4,.02); must(dot(f.view().axes.z,course::unit(f.view().eye))<-.99999,"the sky is in the middle"); must(f.zoom()>20,"through a lens");
      f.look(1,0); for(int i=0;i<240;++i) f.step(dt); near("a drag puts the lens back",f.zoom(),1,.01); }
    { Fall f=over(kSgrA,12,false); while(f.r()>2.6) f.step(dt); f.hang(); for(int i=0;i<1800;++i) f.step(dt); near("caught and let down",f.pace(),Fall::kFast,1e-6); }
    { Fall f=over(kSgrA,8,true); for(int i=0;i<120;++i) f.step(dt); f.push(-1); f.step(dt); must(!f.sinking(),"the hand is first"); for(int i=0;i<120;++i) f.step(dt); const double r0=f.r(); for(int i=0;i<60;++i) f.step(dt); near("and it stays",f.r(),r0,1e-3); }

    // Braking on the way down. Inside a push outwards buys a little time, never more than pi GM/c3 in all, and nothing leads back.
    { Fall f=over(kSgrA,12,false); while(f.r()>2.6) f.step(dt); must(f.hang(),"may brake"); double t=0; for(;t<20 && !f.hanging();t+=dt) f.step(dt); must(f.hanging() && f.r()>2,"brakes at "+std::to_string(f.r())); std::printf("braked from 2.6 M to rest at %.2f M in %.1f s\n",f.r(),t); }
    { Fall f=over(kSgrA,12,false); while(!f.inside()) f.step(dt); const double own=f.own(); double last=f.r(); while(f.dark()<1) { f.push(-1); f.step(dt); must(f.r()<=last,"no way back"); last=f.r(); } std::printf("engine against the fall inside: %.1f s\n",f.own()-own); must(f.own()-own<kPi*fall::seconds(kSgrA),"the engine does not save"); }

    // Every hole is watched at a human pace.
    for(double mass:{5*fall::kSun,9.6*fall::kSun,1e5*fall::kSun,kSgrA,1e8*fall::kSun,kM87,6.6e10*fall::kSun}) for(double r:{8.,60.}) {
        Fall f=over(mass,r,false); double page=0, inside=0; for(;page<600 && f.dark()<1;page+=dt) { f.step(dt); if(f.inside()) inside+=dt; }
        must(page<160 && inside>10 && inside<90,"pace of "+std::to_string(mass/fall::kSun)+" suns: "+std::to_string(page)+" s, inside "+std::to_string(inside)); }
    std::printf(bad ? "%d wrong\n" : "the fall is right\n",bad); return bad!=0;
}

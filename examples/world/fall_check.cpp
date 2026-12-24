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
const Kerr still;       // without spin
double left(double r, double e) { return still.left(r-2,e,0); }
double energy(double r, double n) { return still.energy(r-2,n); }
double river(double r) { return std::sqrt(2/r); }
double tide(double r) { return still.tide(r-2); }
Fall over(double mass, double r, bool hang, bool known=true, double spin=0, double cos=0) {
    Fall f; f.spin(spin,cos); f.known(known); const double m=fall::seconds(mass)*fall::kLight; f.start(3,2*m,Vec{0,0,1}*(r*m),course::axes(course::looking({0,0,1},{0,1,0})),none,hang); return f;
}
/// Light that comes straight down, by the clock of free fall: T + this is the time it left.
double sent(double r) { const double x=std::sqrt(r/2); return 4*(x*x/2-x+std::log1p(x)); }
double turned(const View& a, const View& b) { return std::acos(course::clamp((dot(a.axes.x,b.axes.x)+dot(a.axes.y,b.axes.y)+dot(a.axes.z,b.axes.z)-1)/2,-1,1))*180/kPi; }
}

int main() {
    // The numbers of the page: horizon to centre, 4GM/3c3 from rest at infinity and pi GM/c3 at the very most.
    near("Sagittarius A*",left(2,1)*fall::seconds(kSgrA),4/3.*fall::seconds(kSgrA),1e-4);
    near("Sagittarius A*, s",left(2,1)*fall::seconds(kSgrA),28.24,2e-3); near("M87*, hours",left(2,1)*fall::seconds(kM87)/3600,11.86,2e-3);
    near("the longest life inside",left(2,0),kPi,1e-3);
    // The stretch by the time left does not know the mass: 4/9 t2.
    for(double mass:{10*fall::kSun,kSgrA,kM87}) { const double u=fall::seconds(mass), t=.05, r=std::cbrt(4.5*t*t/(u*u)); near("stretch",tide(r)/(u*u),4/(9*t*t),1e-9); }
    { const Fall s=over(kSgrA,10,true), star=over(10*fall::kSun,1000,true); must(s.person()<2 && s.craft()<2,"Sagittarius A* lets a craft in whole"); must(star.craft()>2 && star.person()>star.craft(),"a hole of ten suns does not"); }

    // From far away in free fall, in true time.
    { Fall f=over(kSgrA,30,false); bool in=false; double wall=0, page=0, own=0, start=0, real=0, sky=0, r0=0, own0=0, far0=0, earth0=0, sum=0, last=0, fast=0, stop=0, most=0; View was=f.view(); std::string slow;
      while(f.step(dt) && page<600) {
          page+=dt; const View v=f.view(); near("the far clock against the light of Hole.h",f.rate(),hole::Eye(f.r(),f.v()).look(kPi).shift,1e-6); must(std::isfinite(length(v.eye)+f.v()+f.rate()+f.felt()+f.left()),"a number"); most=std::max(most,turned(was,v)); was=v;
          if(f.r()>2) { near("the Earth's pace over the horizon",f.pace(),f.rate()+(river(f.r())*std::cosh(std::atanh(f.v()))-std::sinh(std::atanh(f.v())))/(1-2/f.r()),1e-6); must(f.pace()>=1,"the Earth is never behind"); fast=std::max(fast,f.pace()); }
          if(r0 && f.r()>2.01) { near("falling from far away",f.pace(),1/(1-2/f.r()),2e-3); sum+=f.pace()*(f.own()-last); near("time on the Earth",f.earth()-earth0,sum,.02); } last=f.own();
          if(!r0 && f.running() && std::fabs(f.v())<1e-3) { r0=f.r(); own0=f.own(); far0=f.far(); earth0=f.earth(); }
          if(!f.running()) start=page; if(f.dark()<1) { real+=dt*f.tempo(); near("the clock counts the way itself",f.own(),real,5e-3); }
          if(in) must(f.earth()==stop && f.pace()==0,"no time of the Earth inside");
          if(!in && f.inside()) { in=true; stop=f.earth(); must(fast>50,"the Earth races at the horizon: "+std::to_string(fast)); must(stop>f.far(),"more has passed than is seen"); wall=page; own=f.own(); sky=f.left(); near("seen from the horizon the far clock goes at half pace",f.rate(),.5,.02); near("tempo",f.tempo(),1,1e-6); must(!f.hang(),"no hanging inside"); }
          if(f.dark()<1 && in) wall+=0;
          if(f.dark()>=1 && !slow.size()) { slow="end"; near("horizon to centre, s",f.own()-own,sky,.01); near("in true time",page-wall,28.2,.01);
              near("own time of the fall",f.own()-own0,std::sqrt(2)/3*(std::pow(r0,1.5)-std::pow(f.r(),1.5))*fall::seconds(kSgrA),2e-3);
              near("the far clock",f.far()-far0,f.own()-own0+(sent(f.r())-sent(r0))*fall::seconds(kSgrA),2e-3); must(start<25,"the way in: "+std::to_string(start)); std::printf("from 30 M: clocks start after %.0f s, %.0f s to the horizon, %.0f s passed on the Earth, %.1f s inside\n",start,wall,stop,page-wall); }
      }
      must(in && !f.on(),"comes to the end"); must(page<200,"comes in time: "+std::to_string(page)); must(most<2.5,"the head turns by "+std::to_string(most)); }

    // The head levels itself: the hole ends up straight below, also when the fall begins with a turned and tilted view.
    for(double roll:{0.,1.,-2.4,3.1}) { Fall f; f.known(true); const double m=fall::seconds(kSgrA)*fall::kLight; const Vec z=course::unit({.2,.1,1}); f.start(3,2*m,Vec{0,0,1}*(20*m),course::axes(course::looking(z,{std::sin(roll),std::cos(roll),0})),none,false);
      while(f.r()>.5) f.step(dt);
      const View v=f.view(); must(std::fabs(length(v.axes.x)-1)+std::fabs(dot(v.axes.x,v.axes.z))+std::fabs(dot(v.axes.y,v.axes.z))<1e-9,"square axes"); must(std::fabs(v.axes.x.z)<.02 && v.axes.y.z>.5,"the head is level: "+std::to_string(v.axes.x.z)); }

    // Two frames a second show the same fall in the same time.
    { double page[2]{}; for(int k=0;k<2;++k) { Fall f=over(kSgrA,30,false); const double d=k ? .5 : dt; while(f.dark()<1) { f.step(d); page[k]+=d; } } near("a slow page",page[1],page[0],.02); }

    // Hanging: the rate, the weight, down to the closest place and up again, and let go from rest: a cycloid.
    { Fall f=over(kSgrA,6,true); f.push(1e-9); for(int i=0;i<60;++i) f.step(dt); near("stands",f.r(),6,1e-9); near("rate",f.rate(),1/std::sqrt(1-2/6.),1e-9); near("clocks",f.far()/f.own(),1/std::sqrt(1-2/6.),1e-9); near("pace",f.pace(),f.rate(),1e-9); near("the Earth",f.earth(),f.far(),1e-9);
      near("v",f.v(),std::sqrt(2/6.),1e-9); near("weight",f.felt(),fall::kLight/fall::seconds(kSgrA)/(36*std::sqrt(1-2/6.)),1e-9); must(f.left()<0,"does not fall");
      f.push(-1); f.step(dt); must(!f.running() && f.own()>1,"moving does not stop the clocks"); while(f.r()<5 && f.r()>4) f.step(dt); for(int i=0;i<300;++i) f.step(dt);
      const double r=2.8; f=over(kSgrA,r,true); f.push(1e-9); for(int i=0;i<200;++i) f.step(dt); const double own=f.own(); near("stands low",f.r(),r,1e-9); f.release(); must(!f.hanging(),"let go"); near("energy",energy(f.r(),std::atanh(f.v())),std::sqrt(1-2/r),1e-9);
      near("left",f.left()>0 ? f.left() : left(r,std::sqrt(1-2/r))*fall::seconds(kSgrA),kPi*std::sqrt(r*r*r/8)*fall::seconds(kSgrA),2e-3);
      while(f.dark()<1) f.step(dt);
      near("a fall from rest",f.own()-own,kPi*std::sqrt(r*r*r/8)*fall::seconds(kSgrA),2e-3); }

    // The button alone lets it down to where ten years of the Earth pass in a second, from an orbit and from a fall, for a hole of any mass.
    for(double mass:{9.6*fall::kSun,kSgrA,kM87}) for(double r:{8.,30.,60.}) { Fall f=over(mass,r,true); double t=0, start=0, sum=0, own=0; bool bad=false;
      for(;t<120 && (f.sinking() || !f.running());t+=dt) { f.step(dt); if(!f.running()) start=t; { sum+=f.pace()*(f.own()-own); bad|=std::fabs(f.earth()-sum)>.03*sum+1; } own=f.own(); }
      must(t<60,"to the edge by itself: "+std::to_string(t)); must(!bad,"time on the Earth adds up"); std::printf("%.3g suns, from %.0f M: clocks after %.0f s, at the edge after %.0f s, %.2f years on the Earth, %.3g m over the horizon\n",mass/fall::kSun,r,start,t,f.earth()/Fall::kYear,f.height());
      for(int i=0;i<300;++i) f.step(dt); near("ten years a second",f.pace(),Fall::kRest,1e-3); near("seen the same",f.rate(),f.pace(),1e-9); near("true time",f.tempo(),1,1e-3); near("height",f.height(),4*f.metres()/f.pace(),1e-9); near("weight at the edge",f.felt()/(fall::kLight/fall::seconds(mass)),f.pace()/4,1e-9);
      const double own0=f.own(), earth0=f.earth(); for(int i=0;i<600;++i) f.step(dt); near("ten seconds, a hundred years",(f.earth()-earth0)/Fall::kYear,100,2e-3); near("ten seconds",f.own()-own0,10,2e-3);
      must(f.seenV()<.999999 && std::fabs(f.seenR()/Fall::kClosest-1)<1e-9,"in the reach of Hole.h"); const double sky=kPi-hole::Eye(f.seenR(),f.seenV()).edge(); near("the sky in the picture",2*sky/f.fov(),1.5,.02); must(dot(f.view().axes.z,course::unit(f.view().eye))<-.99999,"the sky is in the middle");
      f.look(1,0); for(int i=0;i<240;++i) f.step(dt); near("a drag puts the lens back",f.zoom(),1,.01);
      for(int i=0;i<600;++i) { f.push(1); f.step(dt); } must(f.pace()<=Fall::kDeepest*1.001 && f.pace()>Fall::kDeepest*.9,"a hand goes lower"); f.push(-1); for(t=0;t<90 && f.r()<2.5;t+=dt) { f.push(-1); f.step(dt); } must(f.r()>=2.5,"and up again"); }
    { Fall f=over(kSgrA,12,false); while(f.r()>2.6) f.step(dt); f.hang(); for(int i=0;i<3600;++i) f.step(dt); near("caught and let down",f.pace(),Fall::kRest,1e-3);
      f.release(); must(f.inside() && !f.hanging(),"let go beside the horizon it is inside at once"); near("from rest at the horizon",energy(f.r(),std::atanh(f.v())),0,1); const double own=f.own(); while(f.dark()<1) f.step(dt); near("and lives longest",f.own()-own,kPi*fall::seconds(kSgrA),5e-3); }
    { Fall f=over(kSgrA,8,true); for(int i=0;i<120;++i) f.step(dt); f.push(-1); f.step(dt); must(!f.sinking(),"the hand is first"); for(int i=0;i<200;++i) f.step(dt); const double r0=f.r(); for(int i=0;i<60;++i) f.step(dt); near("and it stays",f.r(),r0,1e-3); }

    // The whole way by one button: to the edge, a stand of 17 s, centuries, and in; the traveller's clock never starts anew and the sky fills the picture until then.
    for(double mass:{9.6*fall::kSun,kSgrA,kM87}) { const double m=fall::seconds(mass)*fall::kLight; Fall f; f.tour(3,2*m,Vec{0,0,1}*(30*m),course::axes(course::looking({0,0,1},{0,1,0})),none);
      double t=0, stood=0, came=0, own=0, earth=0, in=0, size=9; bool ran=false; while(f.dark()<1 && t<200) { f.step(dt); t+=dt; if(f.wait()>=0) stood+=dt; else if(!f.inside()) came=f.own(); if(ran && f.running()) must(f.own()>=own,"the clock goes on"); ran=f.running(); own=f.own();
        const double sky=kPi-hole::Eye(f.seenR(),f.seenV()).edge(); if(!f.inside()) { earth=f.earth()/Fall::kYear; if(f.wait()>=0) must(sky>2.2 && f.zoom()<1.01,"the sky is open while it stands: "+std::to_string(sky)); } else { in+=dt; must(sky<=size*1.001,"then closes: "+std::to_string(in)+" "+std::to_string(sky/size)); if(in>dt*1.5) must(sky>size*.9,"without a jump: "+std::to_string(sky/size)); } size=sky; }
      near("stands, s",stood,Fall::kHold,.01); near("closes, s",in,Fall::kShut,.02); must(earth>150,"centuries: "+std::to_string(earth)); must(size<.005,"to a point: "+std::to_string(size)); std::printf("%.3g suns, the whole way %.0f s, %.4g s by his clock before the stand, %.0f years on the Earth\n",mass/fall::kSun,t,came,earth); }
    { Fall f; const double m=fall::seconds(kSgrA)*fall::kLight; f.tour(3,2*m,Vec{0,0,1}*(8*m),course::axes(course::looking({0,0,1},{0,1,0})),none); while(f.wait()<0) f.step(dt); must(f.hang(),"stay"); for(int i=0;i<3600;++i) f.step(dt); must(f.hanging(),"stays for good"); }

    // Inside, as drawn: the circle of the sky only shrinks, without a jump, before the eyes whatever the hand did, down to a point and dark.
    for(double mass:{9.6*fall::kSun,kSgrA,kM87}) for(bool edge:{false,true}) { Fall f=over(mass,edge ? 8 : 20,edge,false); if(edge) { for(int i=0;i<3600;++i) f.step(dt); f.release(); }
      double was=0, t=0; bool in=false; while(f.dark()<1 && t<200) { t+=dt; if(!in) f.look(3,1); f.step(dt); const double sky=kPi-hole::Eye(f.seenR(),f.seenV()).edge(); if(in) { must(sky<=was+1e-9 && was-sky<.03,"the sky closes evenly: "+std::to_string(was-sky)); if(f.dark()==0 && sky<.35) must(dot(f.view().axes.z,course::unit(f.view().eye))<-.99,"before the eyes"); } if(f.inside() && !in) { in=true; t=0; } was=sky; if(in) f.look(3,1); }
      near("s to close",t,Fall::kShut,.02); must(was<.005,"into a point: "+std::to_string(was)); must(std::isfinite(length(f.view().eye)),"a number"); int n=0; while(f.step(dt) && n<600) ++n; must(!f.on(),"over"); }

    // Braking on the way down. Inside a push outwards buys a little time, never more than pi GM/c3 in all, and nothing leads back.
    { Fall f=over(kSgrA,12,false); while(f.r()>2.6) f.step(dt); must(f.hang(),"may brake"); double t=0; for(;t<20 && !f.hanging();t+=dt) f.step(dt); must(f.hanging() && f.r()>2,"brakes at "+std::to_string(f.r())); std::printf("braked from 2.6 M to rest at %.2f M in %.1f s\n",f.r(),t); }
    { Fall f=over(kSgrA,12,false); while(!f.inside()) f.step(dt); const double own=f.own(); double last=f.r(); while(f.dark()<1) { f.push(-1); f.step(dt); must(f.r()<=last,"no way back"); last=f.r(); } std::printf("engine against the fall inside: %.1f s\n",f.own()-own); must(f.own()-own<kPi*fall::seconds(kSgrA),"the engine does not save"); }

    // Kerr.h against what is known in closed form.
    for(double a:{0.,.12,.5,.9,.9985,1-1.3e-14}) for(double c:{0.,.35,.8,1.}) { const Kerr k(a,c); const std::string at=" at spin "+std::to_string(a)+", cosine "+std::to_string(c);
        near("the horizon"+at,k.rim,1+std::sqrt(1-a*a),1e-7); near("the river there"+at,k.river(0),1,1e-12);
        for(double y:{.02,.7,5.,300.}) { const double r=k.rim+y, h=1e-5*r, S=r*r+a*a*c*c;
            near("river and lapse"+at,k.river(y)*k.river(y)+k.lapse(y)*k.lapse(y),1,1e-12); near("free fall from far away, sqrt(2r(r2+a2))/S"+at,k.gain(y)*k.river(y),std::sqrt(2*r*(r*r+a*a))/S,1e-12);
            // the lapse by the metric itself: g_tt - g_tf2/g_ff
            if(c<1) { const double s2=1-c*c, D=r*r-2*r+a*a, gtt=-(1-2*r/S), gtf=-2*a*r*s2/S, gff=(r*r+a*a+2*a*a*r*s2/S)*s2; near("the metric"+at,k.lapse(y)*k.lapse(y),gtf*gtf/gff-gtt,1e-6); near("drag"+at,k.drag(y),-gtf/gff,1e-9); must(D>0,"outside"); }
            if(y>.1) { near("slope"+at,k.slope(y),(k.river(y+h)-k.river(y-h))/(2*h),1e-6); near("pull"+at,k.pull(y),std::log(k.lapse(y+h)/k.lapse(y-h))/(2*h)*std::sqrt(k.D(y)/k.S(y)),1e-6); }
            near("place by its pace"+at,k.at(k.lapse(y)),y,1e-9); near("who hangs"+at,std::tanh(k.still(y)),k.river(y),1e-12);
            double sum=0; for(int i=0;i<2000;++i) { const double x=y*(1+.03*(i+.5)/2000); sum+=std::sqrt(k.A(x))/k.D(x)*y*.03/2000; } near("light is late"+at,k.late(y,y*1.03),sum,1e-5); }
        if(a<.99) near("height beside the horizon"+at,k.height(k.at(1e-6))*k.surface(),1e-6,1e-5); }
    { const Kerr k(.9); near("stretch at the equator",k.tide(1),(2+3*.81/std::pow(k.rim+1,2))/std::pow(k.rim+1,3),1e-12); near("on the axis",Kerr(.9,1).tide(1),2*(std::pow(k.rim+1,3)-3*(k.rim+1)*.81)/std::pow(std::pow(k.rim+1,2)+.81,3),1e-12); near("stretch without spin",Kerr(0,.4).tide(1),2/27.,1e-12);
      near("the last steady orbit without spin",Kerr(0).steady(),6,1e-12); near("of spin .9",k.steady(),2.32088,1e-5); near("of .998",Kerr(.998).steady(),1.23697,1e-4); near("a planet on an orbit of 6 M",Kerr(0).orbit(6),std::sqrt(2),1e-12); }
    // Interstellar: an hour on Miller's planet is seven years. Thorne's spin is 1.3e-14 short of the greatest one.
    { const Kerr k(1-1.3e-14); const double hour=k.orbit(k.steady())*3600/Fall::kYear; near("an hour at the last steady orbit, years",hour,7,.03); std::printf("Gargantua: orbit at %.6f M, an hour there is %.2f years\n",k.steady(),hour); }

    // Holes that turn: the whole way, from the equator and from over the pole.
    for(double a:{.12,.68,.9,.9985,1-1.3e-14}) for(double c:{0.,.2,1.}) for(double mass:{9.6*fall::kSun,kSgrA,1e8*fall::kSun}) { if(c!=.2 && mass!=kSgrA) continue; const std::string at=" at spin "+std::to_string(a)+", cosine "+std::to_string(c)+", suns "+std::to_string(mass/fall::kSun);
        Fall f; f.spin(a,c); const double m=fall::seconds(mass)*fall::kLight; f.tour(3,2*m,Vec{0,0,1}*(30*m),course::axes(course::looking({0,0,1},{0,1,0})),none);
        double t=0, sum=0, own=0, last=0, r=f.r(), q=f.seenR(), stood=0, size=9; while(f.dark()<1 && t<200) { f.step(dt); t+=dt; const bool out=!f.inside(); if(out) { sum+=f.pace()*(f.own()-own); must(f.pace()>=1,"the Earth is never behind"+at); near("time on the Earth adds up"+at,f.earth(),sum,.03); last=f.earth(); must(f.seenR()>=Fall::kClosest*(1-1e-12) && f.seenR()<=q*(1+1e-9),"the picture comes nearer"+at); if(f.wait()>=0) { stood+=dt; near("ten years a second"+at,f.pace(),Fall::kRest,1e-3); if(stood>2.5) near("a second is a second"+at,f.tempo(),1,.06); }
                near("the light of the picture"+at,hole::Eye(f.seenR(),f.v()).look(kPi).shift,f.rate(),f.pace()>300 ? 1e9 : 1e-5); } own=f.own(); must(f.r()<=r*(1+1e-9),"only down"+at); r=f.r(); q=f.seenR(); const double sky=kPi-f.shadow(); if(f.wait()>=0) must(sky>1.9 && f.zoom()<1.01,"open sky at the edge"+at+": "+std::to_string(sky)); if(f.shut()) { must(sky<=size*1.002 && sky>size*.88,"closes evenly"+at+": "+std::to_string(sky/size)); if(sky<.35) must(dot(f.view().axes.z,course::unit(f.view().eye))<-.98,"before the eyes"+at); } size=sky; must(std::isfinite(f.r()+f.felt()+f.tide()+f.height()+f.left()),"a number"+at); }
        must(size<.01,"to a point"+at+": "+std::to_string(size)); near("stands, s"+at,stood,Fall::kHold,.01); must(last/Fall::kYear>150 && (last/Fall::kYear<260 || a>.999),"centuries"+at+": "+std::to_string(last/Fall::kYear)); must(t<90,"comes in time"+at+": "+std::to_string(t)); }
    // Free fall keeps its energy and takes the time of the closed form, down to the inner horizon.
    for(double a:{0.,.5,.9}) for(double c:{0.,.5,1.}) { const Kerr k(a,c); Fall f=over(kSgrA,12,false,true,a,c); while(f.r()>4) f.step(dt); const double y0=f.r()-k.rim, own=f.own(); must(std::fabs(f.v())<.01,"falls as from far away"); while(f.r()>k.rim+.3) { f.step(dt); near("energy",k.energy(f.r()-k.rim,std::atanh(f.v())),1,1e-3); }
      const double u=fall::seconds(kSgrA); near("time of the fall at spin "+std::to_string(a),f.own()-own,(k.left(y0,1,k.rim-k.d)-k.left(f.r()-k.rim,1,k.rim-k.d))*u,3e-3); while(!f.inside()) f.step(dt); const double in=f.own(); while(f.dark()<1) f.step(dt); std::printf("spin %.2f, cosine %.1f: horizon at %.3f M, %.1f s inside Sagittarius A*\n",a,c,k.rim,f.own()-in); near("inside, s",f.own()-in,k.left(0,1,k.rim-k.d)*u,.08); }

    // Every hole is watched at a human pace.
    for(double mass:{5*fall::kSun,9.6*fall::kSun,1e5*fall::kSun,kSgrA,1e8*fall::kSun,kM87,6.6e10*fall::kSun}) for(double r:{8.,60.}) {
        Fall f=over(mass,r,false); double page=0, inside=0; for(;page<600 && f.dark()<1;page+=dt) { f.step(dt); if(f.inside()) inside+=dt; }
        must(page<160 && inside>10 && inside<90,"pace of "+std::to_string(mass/fall::kSun)+" suns: "+std::to_string(page)+" s, inside "+std::to_string(inside)); }
    std::printf(bad ? "%d wrong\n" : "the fall is right\n",bad); return bad!=0;
}

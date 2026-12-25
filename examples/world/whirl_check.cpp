// Whirlpools (planet/Vortices.h, Whirl.h) without a renderer: the shape follows from the speed, nothing jumps, the water of the shader stands where the
// numbers say, and a diver is drawn in and down but can get away.
#include "Dive.h"
#include "Whirl.h"
#include <cstdio>
#include <string>

using namespace genesis;
using planet::Vec; using planet::Vortex2D;
static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAILED %s (%g, %g)\n",what,a,b); } }

int main() {
    const double g=9.81;
    // Saltstraumen is told to be some five metres deep: that follows from its speed.
    for (const auto& p:planet::earthVortices()) {
        const Vortex2D v(p,g); check(v.pit()>1 && v.pit()<6.5,p.id.c_str(),v.pit()); check(std::fabs(p.lat)<90 && std::fabs(p.lon)<180,"place"); check(v.pit()<p.core*1.6,"no steeper than water can stand",v.pit(),p.core);
        const Vortex2D low(p,g,3); check(low.pit()<=3*.55+1e-9,"not through the bed",low.pit());
    }
    const planet::VortexPlace place{"t",10,20,12,6,1,60}; const Vortex2D v(place,g); double most=0;
    // At the rim of the core the water runs as fast as is told, and its surface stands as steep as v^2/(g r).
    { auto one=v.at(0); for (int i=1;i<Vortex2D::kMost;++i) one[std::size_t(i)].core=0; one[0].east=one[0].north=0; one[0].head=36/g;
      const auto f=Vortex2D::flow(one,12,0,0); check(std::fabs(f.north-6)<1e-6 && f.east<0,"speed at the rim, against the clock and inwards",f.north,f.east);
      for (double r=2;r<100;r+=3.7) { const auto w=Vortex2D::flow(one,r,0,0); const double slope=(Vortex2D::height(one,r+.01,0)-Vortex2D::height(one,r-.01,0))/.02; check(std::fabs(slope-w.north*w.north/(g*r))<.02*slope+1e-6,"slope of the pit",slope,w.north*w.north/(g*r)); }
      check(std::fabs(Vortex2D::height(one,0,0)+planet::kPi/2*36/g)<1e-9,"depth of the pit"); check(Vortex2D::flow(one,0,0,20).up<-1,"it sinks in the middle"); check(std::fabs(Vortex2D::flow(one,0,0,0).up)<1e-9,"not through the surface"); }
    // Hours of it: nothing jumps, neither where it is born nor where it ends.
    for (double t=0;t<20000;t+=9.7) {
        const auto a=v.at(t), b=v.at(t+.02); for (int i=0;i<25;++i) { const double x=(i%5-2)*31., y=(i/5-2)*31., d=std::fabs(Vortex2D::height(a,x,y)-Vortex2D::height(b,x,y)); most=std::max(most,d); }
        for (int i=1;i<Vortex2D::kMost;++i) check(b[std::size_t(i)].core<place.core*.45 && b[std::size_t(i)].head<=a[0].head,"the small ones are small");
    }
    check(most<.05,"no jump",most);
    // The eye goes down with the water near by, not from far above and not through the bed; and there is a way back.
    for (const double pit:{-5.,-600.}) { const double core=pit<-100 ? 700 : 12, bed=pit/.55; double was=-1e9;
        for (double h=bed;h<core*5;h+=core*.013) { const double at=Vortex2D::eye(pit,core,bed,h); check(at>was,"in order",h,at); was=at; check(at>=bed-1e-9,"over the bed",at,bed); check(std::fabs(Vortex2D::set(pit,core,bed,at)-h)<1e-6*core,"back",h,Vortex2D::set(pit,core,bed,at)); }
        check(std::fabs(Vortex2D::eye(pit,core,bed,0)-pit)<1e-9,"on the water"); check(std::fabs(Vortex2D::eye(pit,core,bed,bed)-bed)<1e-9,"on the bed"); check(Vortex2D::eye(pit,core,bed,core*4)==core*4,"from above"); }

    // On a ball: the numbers of the shader, by its own formula, against heightAt().
    world::Whirl w; const double R=6371000; w.run(500); w.set(0,R,place,g,1e9); w.run(1); const Vec eye=planet::normalize(w.up*R+w.east*30+w.north*-22)*(R+3); const double drop=-w.heightAt(planet::normalize(eye));
    world::CloudAir::Block b{}; w.pack(b,eye+planet::normalize(eye)*drop,drop);
    for (int i=0;i<40;++i) {
        const Vec d=planet::normalize(w.up*R+w.east*(i%8*9.-31)+w.north*(i/8*13.-25)), p=d*R-eye-planet::normalize(eye)*drop; double h=0;
        for (int k=0;k<4;++k) { const auto& q=b.whirl[k]; if (q.w<=0) continue; const double s=planet::length(p-Vec{q.x,q.y,q.z})/q.w; if (s<16) { const double e=std::clamp((s-10)/6,0.,1.); h-=b.whirl[4+k].x*(planet::kPi/2-std::atan(s*s))*(1-e*e*(3-2*e)); } }
        check(std::fabs(h-w.heightAt(d))<2e-3,"shader and numbers agree",h,w.heightAt(d));
    }
    const std::string sink=world::Whirl::kSink; check(sink.find("1.5707963-atan(q*q)")!=std::string::npos && sink.find("smoothstep(10.,16.,q)")!=std::string::npos,"the formula of the shader is the one above");
    w.pack(b,w.up*(R+9e5),0); check(b.whirl[0].w==0,"from space it is not asked for");

    // A diver beside it who does nothing goes round, in and down to the bed; with the fast key he gets away.
    for (const bool flees:{false,true}) {
        world::Dive dive; const Vec at=planet::normalize(w.up*R+w.east*26); dive.start(0,at,-3,90*planet::kPi/180,0,true,-60); double turned=0, last=0; const double dt=1/30.;
        for (int i=0;i<30*90;++i) {
            w.run(dt); if (flees && i>60) dive.stroke(1,0,0,true);
            dive.carry(w.flowAt(dive.direction(),std::max(-dive.height(),0.))); dive.step(dt,R,[](Vec) { return -60.; });
            const double a=std::atan2(planet::dot(dive.direction(),w.north),planet::dot(dive.direction(),w.east)); turned+=std::remainder(a-last,2*planet::kPi); last=a; check(dive.height()>-60,"over the bed",dive.height());
        }
        if (flees) check(w.away(dive.direction())>150,"away with the fast key",w.away(dive.direction()));
        else { check(turned>6,"round",turned); check(w.away(dive.direction())<14,"in",w.away(dive.direction())); check(dive.height()<-40,"down",dive.height()); }
    }
    std::printf(bad ? "%d faults\n" : "whirlpools: all well\n",bad); return bad!=0;
}

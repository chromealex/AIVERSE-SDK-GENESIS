// The numbers of Neutron.h against the known ones and against the plain way of the ray in Hole.h.
#include "Neutron.h"
#include <cstdio>
namespace n=genesis::world::neutron;
namespace hole=genesis::world::hole;
static int bad=0;
static void near(const char* what, double a, double b, double off) { if (!(std::fabs(a-b)<=off)) { std::printf("%s: %.9g, not %.9g\n",what,a,b); ++bad; } }
/// The ray followed step by step from the surface out to r.
static double followed(double R, double r, double mu) {
    const double b=n::widest(R)*std::sqrt(1-mu*mu), h=1e-5; double u=1/R, du=-std::sqrt(std::max(1/(b*b)-u*u+2*u*u*u,0.)), angle=0;
    for (;;) {
        const auto f=[](double x) { return x*(3*x-1); }; const double k1=f(u), l1=du, k2=f(u+h/2*l1), l2=du+h/2*k1, k3=f(u+h/2*l2), l3=du+h/2*k2, k4=f(u+h*l3), l4=du+h*k3;
        const double next=u+h/6*(l1+2*l2+2*l3+l4); if (next<=1/r) return angle+h*(u-1/r)/(u-next);
        u=next; du+=h/6*(k1+2*k2+2*k3+k4); angle+=h;
    }
}
int main() {
    const double R=12/(1.476625*1.4);
    for (double r:{R*1.001,R*1.1,R*3,R*1e4}) for (double mu:{.02,.3,.7,.95}) { const double want=followed(R,r,mu); near("arc",n::arc(R,r,mu),want,want*.004+2e-5); }
    near("arc over flat ground",n::arc(R,R*(1+1e-4),std::cos(.5))*R/std::sqrt(1-2/R),R*1e-4*std::tan(.5)/(1-2/R),R*1e-4*.02);       // height by the ruler, not by the radius
    near("share seen",n::shown(R),.79,.04);             // 1.4 suns, 12 km: about four fifths instead of a half
    near("disc from far away",n::edge(R,1e6)*1e6,n::widest(R),1e-3);
    near("disc from the ground",n::edge(R,R*(1+1e-9)),n::kPi/2,1e-3);
    // The hole's own ray that grazes the surface arrives from the same side as the sum of the two halves.
    { const double r=50, a=n::edge(R,r)*1.0001; const hole::Eye eye(r,hole::hover(r)); near("the sky at the rim",eye.look(a).turn,n::arc(R,r,0,2048)+n::arc(R,1e9,0,2048),.03); }
    near("fades",n::fades(R),.8092,1e-3); near("cylinder of the Crab, km",n::cylinder(.0337)/1e3,1608,2); near("fastest equator",n::equator(12e3,.00139595482),.18,.002);
    near("beam of the first pulsar",n::beam(1.3373)*180/n::kPi,3,1e-9); near("beam at 0.25 s",n::beam(.25)*180/n::kPi,4.9,1e-9);
    near("slow star far away",n::slower(8.7,1e7,12e3),1,0); near("Crab far away",n::slower(.0337,1e7,12e3),207.7,.1);
    if (!std::isinf(n::slower(8.7,.36,12e3)) || !std::isinf(n::slower(.0337,450,12e3))) { std::puts("the star turns under an eye that stands on it"); ++bad; }
    for (double h=501;h<1e6;h*=1.02) { const double k=n::slower(8.7,h,12e3)/n::slower(8.7,h*1.02,12e3); if (k<1-1e-12) { std::printf("the turn does not calm down evenly at %.0f m\n",h); ++bad; break; } }
    near("pull",n::pull(1.4,12e3)/9.80665,1.626e11,2e9);
    if (!bad) std::puts("neutron star: all right"); return bad!=0;
}

// The craft of a town (src/Skiff.h): the physics it stands on, and that the choice follows the place.
#include "../src/Skiff.h"
#include <cstdio>
using namespace aiverse::genesis::skiff;
static int bad=0; static void want(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"skiff: %s\n",what); ++bad; } }
int main() {
    const Folk grown{90,2.1,3000,true}, made{70,1.8,3000,false}; const Task town; Task load; load.seats=1; load.cargo=12000; load.way=40000; load.span=40; load.hang=300; load.wash=30; load.trips=1500;
    const auto a=design({9.81,1.2,.029},grown,town), b=design({9.81,1.2,.029},grown,load); want(a.can && b.can,"both fly in air like ours"); want(a.span<=town.span && b.span<=load.span,"they fit their berths");
    // A bag carries its weight: volume times (air - hydrogen), an ellipsoid 2.2 times as long as wide.
    want(b.lift==Lift::Bag,"a load goes in a bag"); const double r=b.span/2, V=4./3*kPi*r*r*r*2.2; want(std::fabs(V*1.2*(1-.002016/.029)/b.mass-1)<.02,"the bag carries what it weighs");
    // An ideal disc: P = W^1.5 / sqrt(2 rho A), with the loss beside it.
    const auto d=weigh({9.81,1.2,.029},made,town,Lift::Discs,4,2,20); const double W=d.mass*9.81, A=4*kPi; want(std::fabs(d.power/(W*std::sqrt(W/(2*1.2*A))/.72)-1)<.01,"discs blow as an ideal disc does"); want(std::fabs(d.wash-2*std::sqrt(W/(2.4*A)))<.05,"the wind under it");
    // Without air nothing of this flies; thin air asks for a wider bag; the same numbers give the same craft.
    want(!design({9.81,.002,.029},grown,town).can,"no air, no craft"); want(design({9.81,.6,.029},grown,town).span>a.span,"thin air, wide bag"); want(design({9.81,1.2,.029},grown,town).trip==a.trip,"the same again");
    for (const auto& x:a.rivals) want(x.can ? x.times>=1 : *x.why!=0,"every other way costs more or has a reason");
    if (!bad) std::puts("skiff: all is well");
    return bad!=0;
}

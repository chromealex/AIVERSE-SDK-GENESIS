// The macro lens (examples/world/MacroLens.h) without a device: when it comes in, what it leaves sharp, which side melts.
// A picture through it: LENS=1 genesis_stones_check.
#include "MacroLens.h"
#include <cstdio>
using L=genesis::world::MacroLens;

static int bad=0;
static void check(bool ok, const char* what) { if(!ok) { std::printf("failed: %s\n",what); ++bad; } }

int main() {
    check(L::share(L::kFrom)==0 && L::share(1.7)==0 && L::share(1e9)==0,"nothing at the height of a person's eyes and above");
    check(L::share(L::kFull)==1 && L::share(.002)==1,"all of it at the ground");
    double was=1; for(double d=.2;d<2;d*=1.02) { const double k=L::share(d); check(k<=was && was-k<.04,"it goes without a step"); was=k; }
    for(const double focus:{.008,.09,.6}) {
        check(L::blur(focus,focus,0)==0,"the middle is sharp");
        // Straight down on level ground: a band across the picture, the same above and below.
        double top=0, foot=0; for(double y=0;y<=1;y+=.001) { if(L::blur(focus,focus,y)==0) top=y; if(L::blur(focus,focus,-y)==0) foot=y; }
        check(top>.18 && top<.35 && foot>.18 && foot<.35,"a fifth to a third of the half is sharp");
        check(L::blur(focus,focus,1)>.5 && L::blur(focus,focus,-1)<-.5,"the edges are melted, one side as near, the other as far");
        // Looking ahead at a slant, the ground runs away upwards: the band is narrower, not wider.
        check(L::blur(focus*1.25,focus,.2)>L::blur(focus,focus,.2) && L::blur(focus*.8,focus,-.2)<L::blur(focus,focus,-.2),"the tilt does not work against the slope");
        check(L::blur(1e9,focus,.5)==1 && L::blur(focus*.1,focus,-.5)==-1,"the sky and a blade before the glass are melted whole");
    }
    if(!bad) std::puts("macro lens: fine");
    return bad!=0;
}

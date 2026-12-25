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
    // Over level ground at any tilt of the look: from above nothing has changed, and the flatter it gets the wider the sharp band and the less melted the foot,
    // without a step on the way. `half`: of the height of the view, as the camera has it.
    const double half=std::tan(.31), high=.03; double band=0, foot=2, before=-1;
    for(double tilt=0;tilt<=1.5;tilt+=.01) {
        const double down=std::cos(tilt), slant=L::slant(down,half), focus=high/down;
        const auto ground=[&](double y) { const double k=down-std::sin(tilt)*half*y; return k>1e-6 ? high/k : 1e9; };
        double low=0; for(double y=0;y<=1;y+=.002) if(L::blur(ground(-y),focus,-y,slant,half,high)==0) low=y; else break;
        const double edge=std::fabs(L::blur(ground(-1),focus,-1,slant,half,high));
        if(tilt==0) { check(L::blur(ground(-.7),focus,-.7,slant,half,high)==L::blur(ground(-.7),focus,-.7) && slant==0,"from above it is the lens it was"); band=low; }
        check(low>band-.03,"no narrower a sharp band than from above"); check(edge<foot+.03,"the foot melts no more than from above"); if(before>=0) check(std::fabs(edge-before)<.05,"no step between two tilts");
        if(tilt>1.3) { check(low>.33,"along the ground a third of the lower half is sharp"); check(edge<.4,"and its foot is melted by less than half"); check(L::blur(ground(-1),focus,-1)==-1,"where one plane of focus melted it whole");
            check(L::blur(focus,focus,-.3,slant,half,high)==0,"a stone that stands up there is sharp as well"); check(L::blur(1e9,focus,.6,slant,half,high)==1,"what is far behind still melts"); }
        // Ground that falls away before the eye: the middle is five times as far, what is at hand stays as sharp.
        if(tilt>1.3) check(std::fabs(L::blur(ground(-1),focus*5,-1,slant,half,high))<.4 && L::blur(ground(-.3),focus*5,-.3,slant,half,high)==0,"with the middle far off the foreground is no softer");
        if(tilt==0) foot=edge; before=edge;
    }
    if(!bad) std::puts("macro lens: fine");
    return bad!=0;
}

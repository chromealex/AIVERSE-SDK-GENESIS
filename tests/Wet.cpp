// Dew, drops and how they dry: src/Wet.h. wet [v]: prints everything. Bounds are what has been measured outdoors, not answers of the model:
// dew comes at 0.02 to 0.07 mm an hour and 0.1 to 0.5 mm a clear night (Garratt & Segal 1988, Boundary-Layer Meteorology 45, 209; Monteith 1957);
// leaves dry in a quarter of an hour to an hour of sun and stay wet for hours under a closed sky.
#include "../src/Wet.h"
#include <cstdio>

using namespace aiverse::genesis;
static int bad=0; static bool loud=false;
static void within(const char* what, double v, double a, double b) { const bool ok=v>=a && v<=b; bad+=!ok; if (!ok || loud) std::printf("%s%s: %.4g (%g to %g)\n",ok ? "" : "FAIL ",what,v,a,b); }
static double dries(const wet::Thing& t, const wet::Air& a) { wet::Film f{t.holdsMm,0}; double h=0; while (f.water>.02*t.holdsMm && h<48) wet::step(f,t,a,1/60.), h+=1/60.; return h; }

int main(int argc, char**) {
    loud=argc>1; using namespace wet;
    const Air night{.airC=12,.dewC=11.2,.windMps=2,.groundC=16}, noon{.airC=24,.dewC=11,.windMps=3,.sunWm2=800,.cover=.1,.groundC=26};
    within("dew on a leaf, clear night, mm/h",-trade(kLeaf,night).mmh,.02,.07); within("the leaf under the air, K",night.airC-trade(kLeaf,night).thingC,.4,4);
    { Film f; for (int i=0;i<8;++i) step(f,Thing{9,.03,.5},night,1); within("of a night, mm",f.water,.1,.5); }
    { auto a=night; a.cover=1; within("under a closed sky",-trade(kLeaf,a).mmh,-1,.006); a=night; a.dewC=3; within("dry air",-trade(kLeaf,a).mmh,-1,0); a=night; a.windMps=9; within("in a wind there is less",trade(kLeaf,a).mmh-trade(kLeaf,night).mmh,.002,1); }
    within("a stone stays dry",-trade(kStone,night).mmh,-1,0); within("an animal too",-trade(kHair,night).mmh,-1,0); within("a roof gets some",-trade(kRoof,night).mmh,.005,.06);
    within("a wet leaf dries in the sun, h",dries(kLeaf,noon),.15,1.1); { auto a=noon; a.sunWm2=60; a.cover=1; a.airC=12; a.dewC=11; a.windMps=1; within("on a grey damp day",dries(kLeaf,a),3,40); }
    within("soil after rain, sun",dries(kSoil,noon),1,8); within("a coat, sun",dries(kHair,noon),.3,3); { auto a=noon; a.sunWm2=0; within("wind alone dries slower",dries(kLeaf,a)/dries(kLeaf,noon),1.3,9); }
    { Film f; Air a{.airC=12,.dewC=11,.windMps=3,.rainMmh=5,.cover=1}; step(f,kLeaf,a,1/60.); within("a minute of rain",covers(f.water),.6,.95); step(f,kLeaf,a,2); within("and no more than it holds",f.water,kLeaf.holdsMm*.99,kLeaf.holdsMm*1.01); }
    { Film f; Air a{.airC=-3,.dewC=-3.5,.windMps=1.5,.groundC=-1}; step(f,kLeaf,a,8); within("white frost, mm",f.rime,.03,.5); within("no drops",f.water,0,0); a={.airC=4,.dewC=0,.windMps=2,.sunWm2=300}; step(f,kLeaf,a,.25); within("melts in the sun",f.rime,0,.01); }
    { Film f; Air a{.airC=33,.dewC=2,.windMps=3,.groundC=36}; step(f,kLeaf,a,10); within("no dew in the desert",f.water+f.rime,0,0); }
    { Film f; Air a{.airC=5,.dewC=5,.windMps=.8,.fogG=.3,.cover=1,.groundC=6}; step(f,kLeaf,a,3); within("fog wets",f.water,.02,.2); }
    std::puts(bad ? "wet: FAILED" : "wet: all held"); return bad!=0;
}

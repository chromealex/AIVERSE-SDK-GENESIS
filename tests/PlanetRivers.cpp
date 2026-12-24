// Running water of invented planets (examples/planet/Rivers.h): a river has no two places alike, never breaks off on a coarser mesh, its ground has no
// steps, many arms part and join, boulders stand far apart in it.
#include "../examples/planet/Rivers.h"
#include <iostream>
#include <string>
#include <vector>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok && ++bad<40) std::cout<<"FAILED "<<what<<": "<<got<<"\n"; }
/// The ground across a river that runs straight along x, or its many arms.
double ground(bool many, double x, double y, double half, std::uint32_t s, double step) { return (many ? Rivers::arms(x,y,half,1,s,step) : Rivers::stream({y,0,1,0},x,y,half,1,s,step,half>55 ? 1 : 0)).height; }
}

int main() {
    for (const bool many:{false,true}) for (const double half:{30.,60.,175.}) for (const std::uint32_t s:{7u,4711u,3000000019u}) {
        if (many!=(half>100)) continue;
        const std::string name=(many ? "arms " : "stream ")+std::to_string(int(half))+" m, "+std::to_string(s);
        // Sections across it: how much water, in how many arms, how deep.
        std::vector<double> wide, middle; int most=0, least=99; double deep=0;
        for (double x=0;x<half*60;x+=half*.7) {
            double w=0, m=0; int arms=0; bool was=false;
            for (double y=-half*1.9;y<half*1.9;y+=.25) { const double h=ground(many,x,y,half,s,.25); const bool wet=h<0; if (wet) { w+=.25; m+=y*.25; arms+=!was; deep=std::min(deep,h); } was=wet; }
            check(w>0,name+": water all the way, at",x); check(w<half*2.2,name+": it stays in its bed",w); wide.push_back(w); middle.push_back(m/std::max(w,.1)); most=std::max(most,arms); least=std::min(least,arms);
        }
        const auto spread=[](const std::vector<double>& v, double& mean) { mean=0; for (double q:v) mean+=q/double(v.size()); double o=0; for (double q:v) o+=(q-mean)*(q-mean)/double(v.size()); return std::sqrt(o); };
        double mean=0, at=0; const double uneven=spread(wide,mean), sway=spread(middle,at);
        check(uneven/mean>.12,name+": it swells and narrows",uneven/mean); check(sway>half*(many ? .05 : .12),name+": it swings in its bed",sway/half); check(deep<-.4 && deep>-7,name+": as deep as such a river is",deep);
        if (many) { check(most>=4,name+": many arms",most); check(least<=3 && most>least+1,name+": they part and join",least); }
        // The same river on a mesh that hardly holds it: a thread, no beads.
        for (const double step:many ? std::vector<double>{4,16,40} : std::vector<double>{half*.2,half,half*3}) for (double x=0;x<half*30;x+=step) {
            bool wet=false; for (double y=-half*2-step;y<half*2+step && !wet;y+=step*.5) wet=ground(many,x,y,half,s,step)<0; check(wet,name+": no gap on a mesh of "+std::to_string(int(step))+" m, at",x); }
        // No step in the ground but banks: 2 cm on, never more than a wall of 60 degrees, on any line.
        double wall=0; for (double y=-half*.93;y<half;y+=half*.31) { double was=ground(many,0,y,half,s,.05); for (double x=.02;x<240;x+=.02) { const double h=ground(many,x,y,half,s,.05); wall=std::max(wall,std::fabs(h-was)); was=h; } }
        check(wall<.036,name+": no steps in the bed",wall);
    }
    // Boulders: few, none larger than a flood leaves, most of them small.
    int all=0, large=0; for (int j=0;j<200;++j) for (int i=0;i<200;++i) if (Rivers::Rock o;Rivers::rock(i,j,5,o)) { ++all; large+=o.r>.6; check(o.r>=.28 && o.r<1.1,"a boulder's size",o.r); }
    const double share=all/(40000*Rivers::kRock*Rivers::kRock)*1e4; check(share>8 && share<20,"boulders on a hectare",share); check(large*4<all,"most of them are small",double(large)/all);
    if (!bad) std::cout<<"planet rivers: ok\n";
    return bad!=0;
}

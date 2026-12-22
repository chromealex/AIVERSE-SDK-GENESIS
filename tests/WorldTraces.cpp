// The searched areas, strips and finds of examples/world/traces.txt open, and their sheet of outlines holds what the lines say (examples/world/Traces.h).
#include "examples/world/Traces.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using genesis::world::Trace;

static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("failed: %s\n",what); ++bad; } }

int main(int, char** argv) {
    std::ifstream in(argv[1],std::ios::binary); const std::string text((std::istreambuf_iterator<char>(in)),{}); std::vector<Trace> all;
    check(Trace::read(text,all) && all.size()==8,"eight places");
    for (const auto& t:all) {
        std::size_t dots=0; for (const auto& d:t.dots) dots+=d.at.size();
        if (t.id=="mh370" || t.id=="challenger" || t.id=="columbia") check(dots>10,"finds"); else check(!t.paths.empty(),"an outline"); for (const auto& p:t.paths) check(t.colour[p.channel][0]+t.colour[p.channel][1]+t.colour[p.channel][2]>0,"a colour for every channel");
        if (t.paths.empty()) continue;
        const auto s=t.sheet(256); check(s.width>8 && s.height>8 && std::max(s.width,s.height)<=257 && s.cells.size()==std::size_t(s.width)*s.height*4,"size of a sheet");
    }
    // A square with a square hole on the equator, a line above it, broken files.
    std::vector<Trace> q; check(Trace::read("a colour 0 1 1 1 .5\na area 0 0 0 10 0 10 10 0 10\na area 0 4 4 6 4 6 6 4 6\na line 1 0 12 10 12\n",q) && q.size()==1,"a small file"); if (q.size()!=1) return 1;
    const auto s=q[0].sheet(256); const auto at=[&](double lon, double lat, int c) { const int x=int((lon-s.west)*s.squeeze/s.step), y=int((lat-s.south)/s.step); return int(s.cells[(std::size_t(y)*s.width+x)*4+c]); };
    check(at(2,2,0)>200 && at(5,5,0)<60 && at(5,11,0)<60 && at(9.9,5,0)>127 && at(10.1,5,0)<128,"inside, the hole and outside");
    check(std::abs(at(5,12,1)-127)<8 && at(5,5,1)==0,"a line has no inside");
    for (const char* t:{"a area 0 0 0 1 1\n","a area 4 0 0 1 1 2 0\n","a dots 3 1 1 1 200 0\n","a dots 3 1 1\n","a what\n",""}) check(!Trace::read(t,q),t);
    if (!bad) std::puts("traces: fine");
    return bad!=0;
}

// What stands round an ear (Hearing.h) on lands whose shape is known: a plain, a cliff over the sea, a canyon, a ridge, a room.
#include "Hearing.h"
#include <cstdio>
using namespace genesis; using planet::Vec; using namespace world::hearing;
static int failed=0;
static void must(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n",what); ++failed; } }
int main() {
    constexpr double R=6.371e6; const Vec up{1,0,0}, north=compass(up,0), east=compass(up,2);
    // shape: the height of the land by metres to the north and to the east; the sea stands at the radius.
    const auto land=[&](auto shape) { return Land{[=](Vec d, double& h, double& sea) { h=shape(planet::dot(d,north)*R,planet::dot(d,east)*R); sea=h<0 ? -h : -1; return true; },nullptr}; };
    const auto eye=[&](double h) { return up*(R+h); };
    { const auto l=land([](double,double) { return 5.; }); const auto r=round(l,eye(7),R); bool none=true; for (const auto& w:r.ways) none=none && w.wall<0 && w.hill<0 && w.water<0; must(none && std::fabs(r.over-2)<.01 && r.roof<0 && r.brink==0,"a plain is bare"); must(between(l,eye(7),up*(R+7)+north*500,R).over==0,"nothing in the way over a plain"); }
    { const auto l=land([](double n, double) { return n>60 ? -20. : 100.; }); const auto r=round(l,eye(102),R); must(r.ways[0].water>60 && r.ways[0].water<130 && r.ways[4].water<0,"the sea lies to the north"); must(std::fabs(r.brink-102)<.1,"and a hundred metres down"); }
    { const auto l=land([](double, double e) { return std::fabs(e)>150 ? 300. : 0.1; }); const auto r=round(l,eye(2),R); must(r.ways[2].hill>90 && r.ways[2].hill<210 && r.ways[6].hill>90 && r.ways[2].high>250,"the walls of a canyon"); must(r.ways[0].hill<0 && r.ways[4].hill<0,"it is open along its length"); }
    { const auto l=land([](double n, double) { return 1+80*std::exp(-(n-300)*(n-300)/5000); }); const double over=between(l,eye(3),up*(R+3)+north*600,R).over; must(over>10 && over<35,"a ridge of eighty metres half way"); must(between(l,eye(3),up*(R+3)-north*600,R).over==0,"none on the other side"); must(between(l,eye(3),up*(R+400)+north*600,R).over==0,"what flies high is not hidden"); }
    { auto l=land([](double,double) { return 1.; }); l.solid=[&](Vec, Vec way, double) { return planet::dot(way,up)>.9 ? 3. : 4.; }; const auto r=round(l,eye(2.7),R); must(r.roof==3 && r.ways[3].wall==4,"a room has walls and a roof"); must(between(l,eye(2.7),up*(R+2.7)+east*50,R).wall==4,"a house in the way"); }
    { must(std::fabs(car(13.9,false)-68)<.5 && car(0,false)>50 && car(25,false)-car(12.5,false)>8 && car(13.9,true)>car(13.9,false)+8,"cars by their speed and weight"); Streets s; s.add(north*200,68); const double one=s.loud(); s.add(north*200,68); must(std::fabs(s.loud()-one-3)<.05 && one>28 && one<40,"two cars are three decibels louder than one"); s.add(east*2000,68); must(planet::dot(s.at(),north)>190 && s.at().x==0,"the near ones say where"); }
    std::printf("hearing: %d faults\n",failed); return failed!=0;
}

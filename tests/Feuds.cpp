// Villages of one land against one another, where nobody rules (src/Among.h, feud): how many are killed by others in a year, against peoples who were counted.
// The rates are those of Keeley 1996, Gat 2006 and Knauft 1987, as Our World in Data has them; how they lived, the rain, the warmth and how many there were on a square kilometre are written down here from memory, before the model was run on any of them.
// Agreed before the run: right is a middle one within a factor of three, three in five of them within a factor of four, and that the more warlike half of them comes out more warlike.
#include "../src/Phenomena.h"
#include "../src/Decline.h"
#include "../src/Among.h"
#include "Peoples.h"
// The one run on peoples not seen before: the middle one 547 against 450, 12 of 27 within a factor of four, the more warlike one named 179 times of 288; so two of the three were right. Blood, guards that stand only while they are worth it and rulers who live off barns came after that, and these peoples were seen by then.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace aiverse::genesis;
namespace {
constexpr int W=int(society::Eats::mixed), M=int(society::Eats::meat), H=int(society::Eats::herds), F=int(society::Eats::fields);
/// folk: on a square kilometre; living, fine: skills, as in tests/Raids.cpp; river: share of the land that water is led to; killed: of a hundred thousand in a year.
struct People { const char* name; double rain, warm, km2, folk, living, fine, hand; int eats; double river, killed; };
const People kPeoples[]={
    {"Kato, 1840s",2000,12,600,1.8,1,1.2,1.3,W,0,1450},
    {"Dani of the Grand Valley",2000,19,350,140,2,1.3,1.5,F,0,1000},
    {"Piegan",350,5,1.2e5,.04,1,1.8,1.5,W,0,1000},
    {"Dinka, 1928",900,27,1e5,5,2,1.5,1.4,H,0,970},
    {"Fiji, 1860s",2500,26,1.8e4,8,2,1.8,1.7,F,0,870},
    {"Chippewa of Minnesota, 1825-1832",650,4,8e4,.05,1,1.5,1.4,W,0,750},
    {"Telefolmin, 1939-1950",4000,19,1e3,4,2,1.3,1.4,F,0,740},
    {"Hewa",4000,22,1.6e3,1,2,1.3,1.4,F,0,731},
    {"Buin",3500,26,1e3,10,2,1.5,1.5,F,0,710},
    {"Mtetwa, 1806-1814",900,19,1e4,8,2,2,1.7,H,0,590},
    {"Goilala",3000,17,1.5e3,5,2,1.3,1.4,F,0,550},
    {"Dugum Dani, 1961",2000,19,50,150,2,1.3,1.5,F,0,480},
    {"Manga, 1949-1956",3000,17,300,15,2,1.3,1.4,F,0,460},
    {"Modoc",400,8,1e4,.1,1,1.3,1.3,W,0,450},
    {"Auyana, 1924-1949",2200,19,200,20,2,1.3,1.5,F,0,420},
    {"Murngin",1200,27,4e4,.05,1,1.2,1.2,W,0,330},
    {"Tauade, 1900-1946",3000,16,1e3,8,2,1.3,1.4,F,0,320},
    {"Mae Enga, 1900-1950",2700,15,800,100,2,1.3,1.5,F,0,320},
    {"Yanomama, 1938-1958",2300,26,8e4,.2,2,1.2,1.3,F,0,290},
    {"Yurok",1800,12,1.9e3,1.6,1,1.5,1.4,W,0,240},
    {"Mohave, 1840s",100,23,1e4,.4,2,1.4,1.4,F,.02,230},
    {"Gebusi, 1940-1982",4000,26,200,2.6,2,1.2,1.3,F,0,200},
    {"Tiwi, 1893-1903",1600,27,8e3,.25,1,1.1,1.2,W,0,160},
    {"Boko Dani, 1937-1962",2500,18,300,25,2,1.3,1.4,F,0,140},
    {"Inuit of the central Arctic",200,-12,5e5,.01,1,2,1.4,M,0,100},
    {"!Kung, 1920-1955",400,20,3e4,.1,1,1.1,1.2,W,0,42},
    {"Andamanese",3000,27,6e3,.8,1,1.1,1.2,W,0,20},
};
double killed(const People& q) {
    auto home=larder::with(peoples::all()[3].home); among::Met met; among::Lands l(home,1,&met); l.borders.clear(); l.open.clear(); l.area.fill(q.km2*1e6); double sum=0; int n=0;
    for (int k=0;k<60;++k) { among::Asked in; in.year=k*5.; in.dt=5; in.kg={1e-4,0,0,0,0,0,0}; auto& s=in.lands[0]; s.people=s.eats=q.folk*q.km2; s.hand=q.hand; s.idle=std::max(1-.9/q.hand,.02); s.warmC=q.warm; s.rain=q.rain; s.wet=society::ramp(150,700,q.rain); s.river=q.river; s.living=q.eats; s.level.fill(q.fine); s.level[std::size_t(weigh::Skill::Living)]=q.living; l.step(in); if (k>=20) { sum+=met.rows.back().feuds; ++n; } }
    return sum/n*1e5;
}
}
int main() {
    std::vector<double> says, was; int near_=0, right=0, pairs=0; for (const auto& q:kPeoples) { const double k=killed(q); std::printf("%-34s %6.0f  counted %5.0f\n",q.name,k,q.killed); says.push_back(k); was.push_back(q.killed); near_+=k<=4*q.killed && k>=q.killed/4; }
    for (std::size_t i=0;i<says.size();++i) for (std::size_t j=0;j<i;++j) if (was[i]!=was[j] && says[i]!=says[j]) { ++pairs; right+=(was[i]>was[j])==(says[i]>says[j]); }
    const auto middle=[](std::vector<double> v) { std::sort(v.begin(),v.end()); return v[v.size()/2]; }; const double a=middle(says), b=middle(was); std::printf("the middle one %.0f, counted %.0f; within a factor of four %d of %zu; of two the more warlike one is named %d times of %d\n",a,b,near_,says.size(),right,pairs); int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s\n",what); } };
    need(a<3*b && a>b/3,"the middle one"); need(right*2>pairs,"who is more warlike"); need(near_>=17,"within a factor of four"); std::puts(bad ? "feuds: FAILED" : "feuds: ok"); return bad!=0;
}

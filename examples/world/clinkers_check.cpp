// The small folk of Clinkers.h without a picture: they stay at their places, keep to their ways, never leap, walk as far as their steps carry them.
#include "Clinkers.h"
#include <cstdio>
#include <map>

using namespace genesis::world; using genesis::planet::cross; using genesis::planet::dot; using genesis::planet::length; using genesis::planet::normalize;
static int bad=0;
static void must(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main() {
    Clinkers folk; Clinkers::Site s; s.body=3; s.radius=5.2e6; s.up=normalize(Vec{.4,.5,.7}); s.x=normalize(cross(Vec{0,1,0},s.up)); s.y=cross(s.up,s.x);
    Clinkers::Crew crew; crew.posts={{5,2,30},{-4,1,200},{1,1,0,false},{0,-3,90,true,6.5}}; crew.rounds={{{{0,0},{10,0},{10,8}}},{{{-3,-3},{-9,-4}}}}; folk.add(s,crew);
    const Vec eye=s.up*(s.radius+3); const auto level=[](Vec) { return 120.; }; const auto run=[&](std::array<int,2> beasts, double dt) -> const std::vector<Beast>& { return folk.step(3,eye,dt,beasts,level); };
    must(run({-1,-1},.02).empty() && folk.near(),"before the models have come nobody is shown, but they are asked for",double(folk.near()));
    must(folk.step(2,eye,.02,{1,2},level).empty(),"other bodies are empty",0); must(folk.step(3,s.x*s.radius,.02,{1,2},level).empty() && !folk.near(),"far away nobody",0);
    { int kinds=0; for (const auto& b:run({7,-1},.02)) kinds+=b.kind!=7; must(!kinds,"with one model here all wear it",kinds); }
    std::map<std::uint32_t,Beast> was; std::map<std::uint32_t,Vec> first; std::map<std::uint32_t,int> deeds; double leap=0, spin=0, slide=0, strayed=0, walked=0, deck=0, heading=0; int coats=0; const double dt=1/60.;
    for (int i=0;i<60*240;++i) for (const auto& b:run({1,2},dt)) { const Vec at=b.dir*s.radius; deeds[b.id]|=1<<int(b.act); coats|=1<<b.kind;
        if (!first.count(b.id)) first[b.id]=at;
        const double x=dot(at-s.up*s.radius,s.x), y=dot(at-s.up*s.radius,s.y);
        if (b.id%256<4) strayed=std::max(strayed,length(at-first[b.id]));
        if (b.id%256==0) heading=std::max(heading,std::fabs(dot(s.x*std::cos(genesis::planet::kPi/6)+s.y*std::sin(genesis::planet::kPi/6),normalize(cross(Vec{0,1,0},b.dir))*std::sin(b.heading)+cross(b.dir,normalize(cross(Vec{0,1,0},b.dir)))*std::cos(b.heading))-1));
        if (b.id%256==3) deck=std::max(deck,std::fabs(b.high-126.5));
        if (b.id%256==4) strayed=std::max(strayed,std::min(std::hypot(std::max({0.,-x,x-10}),y),std::hypot(x-10,std::max({0.,-y,y-8})))-.02);
        if (was.count(b.id)) { const auto& o=was[b.id]; const double step=length(at-o.dir*s.radius); walked+=step; leap=std::max(leap,step); spin=std::max(spin,std::fabs(std::remainder(b.heading-o.heading,2*genesis::planet::kPi))); if (step>.005) slide=std::max(slide,std::fabs(step/((b.phase-o.phase)*Clinkers::kPace*.5*b.size)-1)); } was[b.id]=b; }
    must(was.size()==6,"all of the crew",double(was.size())); must(coats==6,"both cloths are worn",coats); must(leap<.012,"metres in a sixtieth of a second",leap); must(spin<.05,"radians in a sixtieth",spin); must(slide<.02,"steps against the way made",slide); must(strayed<.05,"metres off the place or the way",strayed); must(walked>60,"metres walked by two in four minutes",walked); must(deck<1e-9,"height of the deck",deck); must(heading<1e-6,"faces where he is told to",heading);
    { const int all=1<<int(Deed::Work)|1<<int(Deed::Look); int lazy=0, idle=0; for (const auto& [id,d]:deeds) { if (id%256<2) lazy+=(d&all)!=all; if (id%256==2) idle+=(d&1<<int(Deed::Work))!=0; if (id%256>3) lazy+=!(d&1<<int(Deed::Walk)); } must(!lazy,"who neither works, looks round nor walks as he should",lazy); must(!idle,"the resting one works",idle); }
    { Clinkers two; two.add(s,{{},{{{{0,0},{6,0}}},{{{6,.1},{0,.1}}},{{{3,-3},{3,3}}}}}); double least=1e9; int far=0; for (int i=0;i<60*180;++i) { const auto& l=two.step(3,eye,dt,{1,2},level); for (std::size_t a=0;a<l.size();++a) for (std::size_t b=0;b<a;++b) least=std::min(least,length(l[a].dir-l[b].dir)*s.radius); for (const auto& b:l) far+=b.act==Deed::Walk; } must(least>.4,"metres between those whose ways cross",least); must(far>3000,"and they still walk",far); }
    folk.add(s,{{{0,0,0}},{}}); must(run({1,2},.02).size()==1,"a crew told again takes the place of the old",double(run({1,2},.02).size()));
    return bad!=0;
}

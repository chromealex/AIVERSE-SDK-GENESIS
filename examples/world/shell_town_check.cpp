// Our town of ShellTown.h without a picture: whole forms, light far forms, a free street, houses that do not stand in each other, feet on the floor of planet/Basin.h, and what it weighs.
#include "ShellTown.h"
#include <cstdio>

using namespace genesis::world; using genesis::planet::Basin;
static int bad=0;
static void must(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main(int argc, char**) {
    const auto s=shelltown::town(); std::vector<int> used(s.forms.size()); std::size_t bytes=0, far=0; double odd=0, wrong=0, index=0, deep=0, heavy=0;
    for (const auto& o:s.stands) { if (o.form<0 || o.form>=int(s.forms.size())) { must(false,"a stand of no form",o.form); return 1; } ++used[std::size_t(o.form)]; const auto& f=s.forms[std::size_t(o.form)]; far+=(f.far.index.empty() ? f.near : f.far).triangles(); }
    for (std::size_t k=0;k<s.forms.size();++k) { const auto& f=s.forms[k]; if (!used[k] || f.near.index.empty()) must(false,"an empty or idle form",double(k)); if (!f.far.index.empty()) heavy=std::max(heavy,double(f.far.triangles())/double(f.near.triangles())); if (f.near.low.z>.12) must(false,"hangs over the ground",f.near.low.z); std::size_t own=0;
        for (const auto* m:{&f.near,&f.far}) { own+=m->points.size()*sizeof(hamlet::Point)+m->index.size()*4; for (const auto& p:m->points) odd+=!(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)); for (const auto i:m->index) wrong+=i>=m->points.size(); index+=double(m->index.size()); if (k<shelltown::kHouses) deep=std::min(deep,m->low.z); }
        bytes+=own; if (argc>1) std::printf("form %zu: near %zu, far %zu, %.2f MB, %d stands\n",k,f.near.triangles(),f.far.triangles(),double(own)/1e6,used[k]); }
    must(odd==0,"points that are no numbers",odd); must(wrong==0,"corners of no point",wrong); must(heavy<.34,"a far form beside its near one",heavy); must(deep<-1.5,"walls go down into the ground",deep); must(bytes<24e6,"bytes",double(bytes)); must(far<2'500'000,"triangles of all far forms",double(far));
    int houses=0, street=0, close=0; double off=0, steep=0; for (std::size_t i=0;i<s.stands.size();++i) { const auto& o=s.stands[i]; off=std::max(off,std::fabs(o.z-Basin::lie(o.x,o.y))); must(std::hypot(o.x,o.y)<1500 || (std::fabs(o.z)<30 && o.form>=shelltown::kStall),"inside the bowl",std::hypot(o.x,o.y)); if (o.form>=shelltown::kHouses) continue; ++houses;
        const double x=o.x-shelltown::kFortX, y=o.y-shelltown::kFortY, c=std::cos(shelltown::kWay), q=std::sin(shelltown::kWay), half=shelltown::breadth(o.form)*o.scale; street+=x*c+y*q>0 && std::fabs(y*c-x*q)<half+4; steep=std::max(steep,std::hypot(Basin::lie(o.x+5,o.y)-Basin::lie(o.x-5,o.y),Basin::lie(o.x,o.y+5)-Basin::lie(o.x,o.y-5))/10);
        for (std::size_t j=0;j<i;++j) if (s.stands[j].form<shelltown::kHouses) close+=std::hypot(o.x-s.stands[j].x,o.y-s.stands[j].y)<(half+shelltown::breadth(s.stands[j].form)*s.stands[j].scale)*.72; }
    must(off<1e-9,"feet off the floor",off); must(steep<.075,"the slope under a house",steep); must(houses>420,"houses",houses); must(!street,"houses in the street",street); must(close==0,"houses in each other",close); return bad!=0;
}

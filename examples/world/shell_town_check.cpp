// Our town of ShellTown.h without a picture: closed sizes, faces the right way out, houses that do not stand in each other, a free street, a light load.
#include "Camp.h"
#include "ShellTown.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what, double got=0) { if (!ok) { std::fprintf(stderr,"town: %s (%g)\n",what,got); std::exit(1); } }

int main() {
    std::size_t bytes=0; std::vector<std::size_t> faces; std::vector<camp::V> low, high;
    for (int k=0;k<shelltown::kKinds;++k) { const auto m=shelltown::form(k); bytes+=m.index.size()*4+m.points.size()*sizeof(camp::Point); faces.push_back(m.index.size()/3); low.push_back(m.low); high.push_back(m.high); std::size_t turned=0;
        must(!m.index.empty() && m.low.z<=.1 && m.low.z>-1 && m.high.z<70,"stands on the ground",m.low.z);
        for (std::size_t i=0;i<m.index.size();i+=3) { camp::V p[3], n{}; for (std::size_t q=0;q<3;++q) { must(m.index[i+q]<m.points.size(),"index"); const auto& a=m.points[m.index[i+q]]; p[q]={a.x,a.y,a.z}; n=n+camp::V{a.n[0]/127.5-1,a.n[1]/127.5-1,a.n[2]/127.5-1}; }
            const auto c=camp::cross(p[1]-p[0],p[2]-p[0]); const double size=std::sqrt(camp::dot(c,c)); turned+=size>1e-6 && camp::dot(c,n)<-.05*size; }
        must(turned*50<m.index.size()/3+50,"faces inside out",double(turned)); }
    must(bytes<9000000,"bytes",double(bytes)); must(high[shelltown::kFort].z>45 && high[shelltown::kTall].z>12,"heights",high[shelltown::kFort].z);
    const auto s=shelltown::plan(0); must(s.size()>450 && s.size()<800,"how many things",double(s.size())); double drawn=0; int houses=0, close=0; const double way=-.55;
    for (std::size_t i=0;i<s.size();++i) { drawn+=double(faces[std::size_t(s[i].kind)]); must(std::hypot(s[i].x,s[i].y)<1400,"inside the bowl",std::hypot(s[i].x,s[i].y)); if (int(s[i].kind)>shelltown::kPair) continue; ++houses;
        const double x=s[i].x-shelltown::kFortX, y=s[i].y-shelltown::kFortY, off=std::fabs(y*std::cos(way)-x*std::sin(way)); must(off>12 || x*std::cos(way)+y*std::sin(way)<0,"a house in the street",off);
        for (std::size_t j=0;j<i;++j) if (int(s[j].kind)<=shelltown::kPair && std::hypot(s[i].x-s[j].x,s[i].y-s[j].y)<11) ++close; }
    must(houses>300,"houses",houses); must(close==0,"houses in each other",close); must(drawn<4e6,"faces of the whole town",drawn);
    const auto t=shelltown::plan(90); must(std::fabs(t[0].x+s[0].y)<1e-6 && std::fabs(t[0].y-s[0].x)<1e-6,"turns as the bowl does");
    std::printf("%zu things, %d houses, %.1f MB of forms, %.2f million triangles if all are drawn\n",s.size(),houses,bytes/1e6,drawn/1e6);
}

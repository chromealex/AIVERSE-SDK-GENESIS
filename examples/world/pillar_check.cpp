// The pillar of Pillar.h without a picture: closed to the light from every side, thin enough for three shadows, its foot under the ground.
#include "Pillar.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"pillar: %s\n",what); std::exit(1); } }

int main() {
    for (double tall:{8.,14.}) {
        const auto m=Pillar::form(tall); const auto v=[&](std::uint32_t i) { const auto& p=m.points[i]; return camp::V{p.x,p.y,p.z}; }; int turned=0; double volume=0;
        for (std::size_t i=0;i<m.index.size();i+=3) {
            for (int q=0;q<3;++q) must(m.index[i+std::size_t(q)]<m.points.size(),"index");
            const auto a=v(m.index[i]), n=camp::cross(v(m.index[i+1])-a,v(m.index[i+2])-a); volume+=camp::dot(a,camp::cross(v(m.index[i+1]),v(m.index[i+2])))/6;
            const auto& p=m.points[m.index[i]]; const camp::V told{p.n[0]/127.5-1,p.n[1]/127.5-1,p.n[2]/127.5-1}; if (std::sqrt(camp::dot(n,n))>1e-7) turned+=camp::dot(n,told)<0;
        }
        must(turned==0,"a face looks inside"); const double wide=std::max(m.high.x-m.low.x,m.high.y-m.low.y);
        must(volume>.4*wide*wide*tall*.5 && volume<wide*wide*(tall+Pillar::kDeep),"closed"); must(m.high.z>tall-.01 && m.high.z<tall*1.08 && m.low.z<-.5,"as high as asked, its foot in the ground");
        // Two suns 11 degrees apart: their shadows part where the way between their middles is wider than the pillar, and that must be in the nearer half of them.
        must(wide/(2*std::tan(5.5*genesis::planet::kPi/180))<tall*.65,"too thick for two shadows of the far pair");
        std::printf("%.0f m: %zu triangles, %.2f m wide, %.1f m3\n",tall,m.index.size()/3,wide,volume);
    }
}

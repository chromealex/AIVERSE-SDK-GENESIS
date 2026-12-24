// Vaults of rime (examples/planet/Vaults.h): closed bodies with an underside, room under them, wells that lead through, no wider than ice bears.
#include "../examples/planet/Vaults.h"
#include <cstdio>
#include <map>

using namespace genesis::planet;
namespace { int failures=0; void check(bool ok, const char* what, double value) { if (!ok) { ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what,value); } } }

int main() {
    check(std::fabs(VaultShape::widest(.64)-278)<3,"widest span at 0.64 g, metres",VaultShape::widest(.64));
    std::size_t points=0;
    for (std::uint32_t seed=1;seed<=4;++seed) {
        VaultNumbers n; n.seed=seed; n.span=std::min(180.+seed*30,VaultShape::widest(.64)); n.rise=n.span*.4; n.wells=int(seed)+1; const VaultShape v(n);
        check(v.stress(.64)<=.5e6*1.001,"pressure at the crown, Pa",v.stress(.64));
        std::array<int,3> from, to; const double step=3; v.box(step,from,to); const auto m=meshIceberg(v,step,from,to); points+=m.points.size();
        check(m.points.size()>20000,"points of the mesh",double(m.points.size()));
        std::map<std::pair<std::uint32_t,std::uint32_t>,int> edges; for (std::size_t i=0;i<m.index.size();i+=3) for (int k=0;k<3;++k) { const auto a=m.index[i+std::size_t(k)], b=m.index[i+std::size_t((k+1)%3)]; edges[{std::min(a,b),std::max(a,b)}]+=a<b ? 1 : -1; }
        int open=0; for (const auto& e:edges) open+=e.second!=0; check(open==0,"the mesh is closed, open edges",open);
        int down=0; for (const auto& p:m.points) down+=p.normal[1]<-.5f && p.place[1]>n.rise*.5; check(down>1000,"it has an underside, points",down);
        // One goes right through under it, from mouth to mouth.
        double room=1e9; for (double z=-n.length/2-20;z<n.length/2+20;z+=2) { double best=-1e9; for (double x=-n.span*.5;x<=n.span*.5;x+=4) if (v.hit({x,n.rise*.2,z},{0,1,0},400)>0 || std::fabs(z)>n.length*.45) best=std::max(best,v.at({x,n.rise*.2,z},1)); room=std::min(room,best); }
        check(room>n.span*.10,"room beside the camera all the way under it, metres",room);
        for (int i=0;i<v.wells();++i) {      // down the well, keeping to its middle, to the ground
            const auto w=v.well(i); double least=1e9; Vec p{w[0],v.top()+20,w[1]};
            for (;p.y>3;p.y-=.5) { double best=-1e9; Vec to_=p; for (int a=-2;a<=2;++a) for (int b=-2;b<=2;++b) { const Vec q=p+Vec{a*.4,0,b*.4}; if (const double f=v.at(q);f>best && std::hypot(q.x-w[0],q.z-w[1])<w[2]*.55) { best=f; to_=q; } } p=to_; least=std::min(least,best); }
            check(least>w[2]*.2,"a well is open all the way, metres to its wall",least);
int ice=0; for (int k=0;k<24;++k) ice+=v.hit({w[0]+w[2]*3*std::cos(k*.2618),v.top()+20,w[1]+w[2]*3*std::sin(k*.2618)},{0,-1,0},v.top()+10)>0;
            check(ice>=20,"ice stands round it, of 24 looks down",ice);
        }
        const double roof=v.hit({n.span*.12,n.rise*.3,n.length*.013*seed},{0,1,0},400); check(roof<0 || (roof>n.rise*.2 && roof<n.rise),"a camera going up meets the roof, metres",roof);
    }
    VaultNumbers whole; whole.wells=whole.cracks=0; const VaultShape v(whole); const double roof=v.hit({0,20,0},{0,1,0},400);
    check(roof>whole.rise*.5 && roof<whole.rise,"without wells the roof is whole, metres",roof);
    if (failures) return 1;
    std::printf("vaults: %zu points, widest at 0.64 g %.0f m\n",points,VaultShape::widest(.64));
}

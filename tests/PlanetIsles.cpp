// The floating islands of examples/planet/Isles.h: closed bodies, twice the same, none touches another, trees stand on them, streams leave them at the edge.
#include "../examples/planet/Isles.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>

using namespace genesis::planet;
static void must(bool ok, const char* what, double got=0) { if (!ok) { std::fprintf(stderr,"isles: %s (%g)\n",what,got); std::exit(1); } }

int main(int argc, char** argv) {
    const IslePlace place{5.38,-59.49,120,1076,7}; const auto isles=islesOver(place), again=islesOver(place); must(isles.size()>=30 && isles.size()<=90,"how many",double(isles.size())); must(isles.size()==again.size() && isles.back().seed==again.back().seed && isles.back().up==again.back().up,"twice the same");
    std::vector<IsleShape> s; for (const auto& i:isles) s.emplace_back(i.seed,i.radius);
    for (std::size_t i=0;i<isles.size();++i) { must(isles[i].up+s[i].bottom()>40,"over the wood of the valley",isles[i].up+s[i].bottom()); for (std::size_t j=0;j<i;++j) { const bool beside=std::hypot(isles[i].along-isles[j].along,isles[i].across-isles[j].across)>s[i].reach()+s[j].reach(), over=isles[i].up+s[i].bottom()>isles[j].up+s[j].top() || isles[j].up+s[j].bottom()>isles[i].up+s[i].top(); must(beside || over,"two islands touch",double(i*1000+j)); } }
    Wood w=Wood::of(38,13,"branched","broad",false,0); double slow=0; std::size_t heavy=0;
    for (std::size_t i=0;i<isles.size();++i) for (int level=0;level<(isles[i].radius>250 || i==9 ? kIsleLevels : 1);++level) {
        const auto t0=std::chrono::steady_clock::now(); std::vector<std::uint8_t> bytes; growIsle(isleTile(isles[i],level),bytes); slow=std::max(slow,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); heavy=std::max(heavy,bytes.size());
        IsleMesh m; must(m.read(bytes.data(),bytes.size()),"bytes"); must(m.index.size()>600,"a mesh",double(m.index.size()));
        std::map<std::pair<std::uint32_t,std::uint32_t>,int> edges; double low=1e9, high=-1e9, far=0, volume=0; for (std::size_t k=0;k<m.index.size();k+=3) { const std::uint32_t q[3]={m.index[k],m.index[k+1],m.index[k+2]}; must(q[0]<m.points.size() && q[1]<m.points.size() && q[2]<m.points.size(),"index"); if (m.points[q[0]].look[3]) continue; Vec v[3]; for (int e=0;e<3;++e) { const auto& p=m.points[q[e]].place; v[e]={p[0],p[1],p[2]}; if (level==0) { const auto a=q[e], b=q[(e+1)%3]; edges[{std::min(a,b),std::max(a,b)}]+=a<b ? 1 : -1; } low=std::min(low,double(p[1])); high=std::max(high,double(p[1])); far=std::max(far,std::hypot(double(p[0]),double(p[2]))); } volume+=dot(v[0],cross(v[1],v[2]))/6; }
        for (const auto& [e,n]:edges) must(n==0,"closed");
        must(volume>std::pow(isles[i].radius,3)*.4,"faces look out",volume); must(low>s[i].bottom() && high<s[i].top() && far<s[i].reach(),"inside its bounds",far/s[i].reach());
        if (level) continue;
        must(m.roof.size()==std::size_t(IsleShape::kRoof*IsleShape::kRoof),"roof");
        const auto g=isleGrove(s[i],m.roof,isleFrame(place,isles[i],5721000),w,{26,1,-1}); if (isles[i].radius>120) must(g.trees.size()>80,"a wood",double(g.trees.size()));
        const auto f=isleFrame(place,isles[i],5721000); for (std::size_t k=0;k<g.trees.size();k+=17) { const Vec at=f.in(g.middle+Vec{g.trees[k].x,g.trees[k].y,g.trees[k].z}); const double h=s[i].ground(at.x,at.z); must(std::fabs(h-at.y)<isles[i].radius*.05+2,"a tree stands on the back",h-at.y); }
        for (int k=0;k<s[i].falls();++k) { const double c=std::cos(s[i].fall(k)), t=std::sin(s[i].fall(k)); double last=0; for (double r=0;r<s[i].reach();r+=2) if (!std::isnan(isleRoof(m.roof,s[i].reach(),c*r,t*r))) last=r; must(last>isles[i].radius*.5,"a stream has a lip",last); }
    }
    std::printf("%zu islands, slowest mesh %.2f s, largest %.1f MB\n",isles.size(),slow,heavy/1e6);
    if (argc>1) for (std::size_t i:{std::size_t(3),std::size_t(9)}) for (int level:{0,2}) { char name[300]; std::snprintf(name,sizeof name,"%s/isle%zu-%d.obj",argv[1],i,level); FILE* o=std::fopen(name,"w"); const auto m=isleMesh(s[i],level); for (const auto& p:m.points) std::fprintf(o,"v %g %g %g\n",p.place[0],p.place[1],p.place[2]); for (std::size_t k=0;k<m.index.size();k+=3) std::fprintf(o,"f %u %u %u\n",m.index[k]+1,m.index[k+1]+1,m.index[k+2]+1); std::fclose(o); }
}

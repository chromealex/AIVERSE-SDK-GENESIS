// The floating islands of examples/planet/Isles.h and the wide land of mountains, pillars and arches of IsleLand.h: closed bodies, twice the same, none touches
// another, trees stand on them, streams leave them at the edge; the land thins out without an edge and hundreds of rocks share few forms.
#include "../examples/planet/IsleLand.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>

using namespace genesis::planet;
static void must(bool ok, const char* what, double got=0) { if (!ok) { std::fprintf(stderr,"isles: %s (%g)\n",what,got); std::exit(1); } }

int main(int argc, char** argv) {
    const IslePlace place{5.38,-59.49,120,1076,7}; const auto isles=islesOver(place), again=islesOver(place); must(isles.size()>=30 && isles.size()<=90,"how many",double(isles.size())); must(isles.size()==again.size() && isles.back().seed==again.back().seed && isles.back().up==again.back().up,"twice the same");
    std::vector<IsleShape> s; for (const auto& i:isles) s.emplace_back(i.seed,i.radius,i.rock);
    for (std::size_t i=0;i<isles.size();++i) { must(isles[i].up+s[i].bottom()>40,"over the wood of the valley",isles[i].up+s[i].bottom()); for (std::size_t j=0;j<i;++j) { const bool beside=std::hypot(isles[i].along-isles[j].along,isles[i].across-isles[j].across)>s[i].reach()+s[j].reach(), over=isles[i].up+s[i].bottom()>isles[j].up+s[j].top() || isles[j].up+s[j].bottom()>isles[i].up+s[i].top(); must(beside || over,"two islands touch",double(i*1000+j)); } }
    Wood w=Wood::of(38,13,"branched","broad",false,0); double slow=0; std::size_t heavy=0;
    for (std::size_t i=0;i<isles.size();++i) for (int level=0;level<(isles[i].radius>250 || i==9 || i==1 ? kIsleLevels : 1);++level) {
        const auto t0=std::chrono::steady_clock::now(); std::vector<std::uint8_t> bytes; growIsle(isleTile(isles[i],level),bytes); slow=std::max(slow,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); heavy=std::max(heavy,bytes.size());
        IsleMesh m; must(m.read(bytes.data(),bytes.size()),"bytes"); must(m.index.size()>300,"a mesh",double(m.index.size()));
        std::map<std::pair<std::uint32_t,std::uint32_t>,int> edges; double low=1e9, high=-1e9, far=0, volume=0; for (std::size_t k=0;k<m.index.size();k+=3) { const std::uint32_t q[3]={m.index[k],m.index[k+1],m.index[k+2]}; must(q[0]<m.points.size() && q[1]<m.points.size() && q[2]<m.points.size(),"index"); if (m.points[q[0]].look[3]) continue; Vec v[3]; for (int e=0;e<3;++e) { const auto& p=m.points[q[e]].place; v[e]={p[0],p[1],p[2]}; if (level==0) { const auto a=q[e], b=q[(e+1)%3]; edges[{std::min(a,b),std::max(a,b)}]+=a<b ? 1 : -1; } low=std::min(low,double(p[1])); high=std::max(high,double(p[1])); far=std::max(far,std::hypot(double(p[0]),double(p[2]))); } volume+=dot(v[0],cross(v[1],v[2]))/6; }
        for (const auto& [e,n]:edges) must(n==0,"closed");
        must(volume>std::pow(isles[i].radius,3)*.4,"faces look out",volume); must(low>s[i].bottom() && high<s[i].top() && far<s[i].reach(),"inside its bounds",far/s[i].reach());
        if (level) continue;
        must(m.roof.size()==std::size_t(IsleShape::kRoof*IsleShape::kRoof),"roof");
        const auto g=isleGrove(s[i],m.roof,m.ledge,isleFrame(place,isles[i],5721000),w,{26,1,-1}); if (isles[i].radius>120) must(g.trees.size()>80,"a wood",double(g.trees.size()));
        const auto f=isleFrame(place,isles[i],5721000); for (std::size_t k=0;k<g.trees.size();k+=17) { const Vec at=f.in(g.middle+Vec{g.trees[k].x,g.trees[k].y,g.trees[k].z}); const double h=s[i].ground(at.x,at.z); if (!(std::fabs(h-at.y)<isles[i].radius*.05+2)) { must(std::fabs(double(s[i].solid(Vec3<Real>{Real(float(at.x)),Real(float(at.y+.6)),Real(float(at.z))},s[i].thick()/40)[0]))<isles[i].radius*.05+2,"a bush stands on its ledge",at.y); continue; } must(std::fabs(h-at.y)<isles[i].radius*.05+2,"a tree stands on the back",h-at.y); }
        for (int k=0;k<s[i].falls();++k) { const double c=std::cos(s[i].fall(k)), t=std::sin(s[i].fall(k)); double last=0; for (double r=0;r<s[i].reach();r+=2) if (!std::isnan(isleRoof(m.roof,s[i].reach(),s[i].across(),c*r,t*r))) last=r; must(last>isles[i].radius*(isles[i].rock==Rock::Mount ? .38 : .5),"a stream has a lip",last); }
    }
    // The wide land over ground that rolls: cells answer alone, nothing hangs in the ground, pillars and arches stand in it.
    {
        IslePlace wide{14.8018,-40.2992,94,1753,7,130}; const double R=5721000; const IsleLand land(wide,R); const int level=isleCellLevel(R); const Vec middle=direction(wide.lat,wide.lon); Tile mid; double best=9;
        for (int f=0;f<6;++f) { Tile t{f,0,0,0}; while (t.level<level) { Tile next; double near=9; for (int q=0;q<4;++q) { const Tile c{f,t.level+1,t.x*2+(q&1),t.y*2+(q>>1)}; if (const double d=length(c.at(.5,.5)-middle); d<near) { near=d; next=c; } } t=next; } if (const double d=length(t.at(.5,.5)-middle); d<best) { best=d; mid=t; } }
        IsleGround g; g.h.resize(IsleGround::kSide*IsleGround::kSide); for (std::size_t k=0;k<g.h.size();++k) g.h[k]=float(1500+400*std::sin(double(k%IsleGround::kSide)*.2)*std::cos(double(k/IsleGround::kSide)*.15));
        std::map<std::array<int,3>,int> forms; int kinds[4]{}, inner=0, outer=0, bare=0; for (int y=-22;y<=22;++y) for (int x=-22;x<=22;++x) { Tile t=mid; t.x+=x; t.y+=y; const auto a=land.stands(t,g), b=land.stands(t,g); must(a.size()==b.size(),"a cell twice the same"); const int far=std::max(std::abs(x),std::abs(y)); (far<8 ? inner : far>16 ? outer : bare)+=int(!a.empty()); if (length(t.at(.5,.5)-middle)*R>wide.wide*1350+9000) must(a.empty(),"the land ends");
            for (const auto& q:a) { ++kinds[int(q.of.rock)]; ++forms[{int(q.of.rock),int(q.of.seed),int(q.of.radius)}]; const double from=length(q.frame.at)-R; if (q.of.rock==Rock::Mount || q.of.rock==Rock::Back) must(q.room>30,"over the ground",q.room); else must(from+IsleShape(q.of.seed,q.of.radius,q.of.rock).bottom()<1900,"a foot in the ground",from); } }
        must(inner>160 && outer<inner,"thins out",outer); for (int k:kinds) must(k>50,"every kind of rock",k); must(forms.size()<190,"few forms",double(forms.size())); std::printf("wide land: %d %d %d %d rocks of %zu forms\n",kinds[0],kinds[1],kinds[2],kinds[3],forms.size());
        int turn=0; for (const auto& [k,n]:forms) if ((k[0]>1 || k[2]>250) && ++turn%3==0) { const Isle i{std::uint32_t(k[1]),double(k[2]),0,0,0,Rock(k[0])}; const IsleShape q(i.seed,i.radius,i.rock); std::vector<std::uint8_t> bytes; growIsle(isleTile(i,1),bytes); IsleMesh m; must(m.read(bytes.data(),bytes.size()) && m.index.size()>300,"a form has a mesh"); for (const auto& p:m.points) must(p.place[1]>q.bottom() && p.place[1]<q.top() && std::hypot(p.place[0],p.place[2])<q.reach() && std::fabs(p.place[2])<q.across(),"a form inside its bounds",p.place[1]); }
        // Creepers between two neighbours reach both.
        const Isle a{40001,150,0,0,0,Rock::Mount}, b{47920,110,0,0,0,Rock::Mount}; const IsleShape sa(a.seed,a.radius,a.rock), sb(b.seed,b.radius,b.rock); const Vec up=middle; const auto fa=isleFrame(up,isleWay(up,0),R+2500), fb=isleFrame(normalize(up*R+isleWay(up,1)*420),isleWay(up,2),R+2450); const auto ropes=isleRopes(sa,fa,sb,fb,5); must(ropes.index.size()>500,"creepers",double(ropes.index.size()));
    }
    must(heavy<12500000,"light enough",double(heavy)); std::printf("%zu islands, slowest mesh %.2f s, largest %.1f MB\n",isles.size(),slow,heavy/1e6);
    if (argc>1) for (std::size_t i:{std::size_t(3),std::size_t(9)}) for (int level:{0,2}) { char name[300]; std::snprintf(name,sizeof name,"%s/isle%zu-%d.obj",argv[1],i,level); FILE* o=std::fopen(name,"w"); const auto m=isleMesh(s[i],level); for (const auto& p:m.points) std::fprintf(o,"v %g %g %g\n",p.place[0],p.place[1],p.place[2]); for (std::size_t k=0;k<m.index.size();k+=3) std::fprintf(o,"f %u %u %u\n",m.index[k]+1,m.index[k+1]+1,m.index[k+2]+1); std::fclose(o); }
}

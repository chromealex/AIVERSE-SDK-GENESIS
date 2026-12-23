// Volcanoes of the sea floor (examples/planet/Volcanoes.h under Seabed.h): summits at their measured depth, tiles that meet, one bed for
// both ways to ask, detail that only grows; and what stands on them (VentPlaces.h) stands on the bed,
// the warm springs of the Lost City at the tips of its towers.
#include "../examples/planet/VentPlaces.h"
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const std::string& what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what.c_str(),value);
}
/// A sea floor 4 km down with a slow swell, one continent far from every volcano of the list.
std::unique_ptr<Surface> land(double level=-4000) {
    Look l;
    l.radiusM=6371000; l.pressurePa=101325; l.rainMm=800; l.seed=7; l.sea=true; l.earth=true;
    Fields f;
    f.width=256;
    f.height.resize(256*128); f.life.resize(128*64*3); f.ground.resize(128*64*3);
    for (int y=0;y<128;++y) for (int x=0;x<256;++x) f.height[std::size_t(y*256+x)]=float(level+(level<-1000 ? 200 : 20)*std::sin(x*2*kPi/64)*std::cos(y*kPi/32)+(y>118 ? 4600 : 0));
    for (std::size_t i=0;i<f.ground.size();i+=3) f.ground[i+1]=128;
    return std::make_unique<Ground>(l,std::move(f),128);
}
Tile tileAt(Vec d,int level) {
    double a=0, b=0;
    const int face=faceOf(d,a,b);
    const double q=std::ldexp(1.,level-1);
    return {face,level,std::int32_t(std::floor((a+1)*q)),std::int32_t(std::floor((b+1)*q))};
}
constexpr int n=64, row=n+3;
std::vector<double> bake(const Surface& s,Tile t) { std::vector<double> h(row*row); std::vector<Cover> c(row*row); s.fill(t,n,h.data(),c.data()); return h; }
double at(const std::vector<double>& h,int i,int j) { return h[std::size_t((j+1)*row+i+1)]; }
} // namespace

int main() {
    Seabed::Model m;
    m.seed=7; m.coldC=-2; m.hotC=30; m.width=128;
    m.warmth.assign(128*64,200); m.ice.assign(128*64,0);
    const Seabed bed(std::make_unique<Volcanoes>(land(),std::span<const Volcano>(kEarthVolcanoes)),std::move(m));
    const auto& all=*bed.volcanoes();
    std::set<std::string> names;
    for (std::size_t i=0;i<all.size();++i) {
        const Volcano& v=all[i];
        const std::string id=v.id;
        check(names.insert(id).second,id+": twice in the list",0);
        // The highest place: the rim of a crater, else the middle.
        double top=-1e9;
        const double reach=std::max(v.rim*std::max(v.oval,1.)*1.4,v.wide*.08);
        for (int k=0;k<1500;++k) { const double r=reach*std::sqrt(k/1500.), a=k*2.39996; top=std::max(top,bed.height(all.at(i,r*std::cos(a),r*std::sin(a)),4)); }
        check(std::fabs(-top-v.top)<std::max(60.,v.top*.05),id+": the summit is at its depth, off by, m",-top-v.top);
        check(top<-1,id+": nothing rises above the sea",top);
        for (const int level:{10,14,18}) {
            const Tile t=tileAt(all.at(i,v.fireEast+30,v.fireNorth+20),level);
            const auto one=bake(bed,t);
            if (t.x+1<(1<<level)) {
                const auto next=bake(bed,{t.face,level,t.x+1,t.y});
                double off=0;
                for (int j=0;j<=n;++j) off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j)));
                check(off==0,id+": neighbours meet, level "+std::to_string(level),off);
            }
        }
        // Closer only adds detail: what a coarse mesh shows stays within its own step.
        for (const double step:{8.,64.}) { const Vec d=all.at(i,v.wide*.3,v.wide*.2); const double off=std::fabs(bed.height(d,step)-bed.height(d,step/2)); check(off<step*.8,id+": a finer mesh moves the ground, in steps",off/step); }
        // Every mouth and spring is found by exactly the tile it lies in, and stands on the bed.
        const bool still=v.fire==Volcano::None && v.smoke==Volcano::Clear && v.bed==Volcano::Ashes;       // boulders with life on them, nothing burns
        const int want=(v.fire!=Volcano::None)+(v.smoke!=Volcano::Clear)+still;
        int found=0;
        std::set<std::pair<int,int>> seen;
        for (const auto& e:{std::pair{v.fireEast,v.fireNorth},std::pair{v.smokeEast,v.smokeNorth}}) {
            const Tile t=tileAt(all.at(i,e.first,e.second),ventLevel(bed.radius()));
            if (!seen.insert({t.x,t.y}).second) continue;
            std::vector<std::uint8_t> out, again;
            growVents(bed,t,out); growVents(bed,t,again);
            check(out==again,id+": the same every time",0);
            for (std::size_t p=0;p<out.size();) {
                VentCluster c; std::memcpy(&c,out.data()+p,sizeof c); p+=sizeof c;
                const Vec mid{c.at[0],c.at[1],c.at[2]};
                const bool own=length(mid-all.at(i,0,0)*bed.radius())<v.wide+9000;
                found+=own;
                check(c.count>0 && c.count<=512,id+": things of a cluster",c.count);
                for (int k=0;k<c.count;++k) {
                    VentThing q; std::memcpy(&q,out.data()+p,sizeof q); p+=sizeof q;
                    const Vec w=mid+Vec{q.at[0],q.at[1],q.at[2]};
                    const double off=length(w)-bed.radius()-bed.height(normalize(w),.05);
                    if (own && v.smoke==Volcano::Carbonate && q.kind==VentThing::Seep) check(off>15 && off<61,id+": a mouth at the tip of a tower, m over the bed",off);       // the towers are models of Wrecks.h; its animals sit on the bed
                    else check(std::fabs(off)<.05,id+": stands on the bed, m off",off);
                    check(q.size>0 && q.size<=60,id+": size",q.size);
                }
            }
        }
        check(found==want,id+": clusters",found);
    }
    const auto drawn=Volcanoes::imagine(*land(),5,60);
    check(drawn.size()>20,"a computed planet has volcanoes",double(drawn.size()));
    {   // Land below the level of the sea: as the land made it on the dry side, a bed on the other, and tiles meet across.
        Seabed::Model low; low.width=128; low.warmth.assign(128*64,200); low.ice.assign(128*64,0);
        Seabed sunk(land(-80),std::move(low)); sunk.drained([](Vec d) { return d.x>0; });
        const Vec dry=direction(10,5), wet=direction(10,175); const double step=8;
        check(dry.x>0 && wet.x<0,"the two sides",dry.x);
        for (const int level:{12,16}) {
            const Tile a=tileAt(dry,level), b=tileAt(wet,level); std::vector<double> h(row*row), g(row*row); std::vector<Cover> c(row*row), e(row*row);
            const auto same=[&](Tile t) { sunk.fill(t,n,h.data(),c.data()); sunk.land().fill(t,n,g.data(),e.data()); int k=0; for (std::size_t i=0;i<c.size();++i) k+=h[i]==g[i] && std::memcmp(&c[i],&e[i],sizeof(Cover))==0; return double(k)/double(c.size()); };
            check(same(a)==1,"no bed on sunken land, share as the land, level "+std::to_string(level),same(a)); check(same(b)<.1,"a bed under water, share as the land, level "+std::to_string(level),same(b));
        }
        check(sunk.height(dry,step)==sunk.land().height(dry,step),"the height of sunken land",sunk.height(dry,step));
        for (int k=-3;k<3;++k) { const Tile t=tileAt(direction(10,90+k*.01),14); const auto one=bake(sunk,t), next=bake(sunk,{t.face,14,t.x+1,t.y}); double off=0; for (int j=0;j<=n;++j) off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j))); check(off==0,"tiles meet where the sea ends",off); }
    }
    if (!failures) std::printf("%zu volcanoes, %zu imagined\n",all.size(),drawn.size());
    return failures ? 1 : 0;
}

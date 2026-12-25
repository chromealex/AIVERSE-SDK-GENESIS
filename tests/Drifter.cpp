// The floaters (examples/planet/Drifter.h, examples/world/DrifterBody.h): who lives where, that nothing of their life jumps, that no two of a herd touch, that they dive not deeper than told
// and have the water for it; and whole bodies: normals of unit length, indices inside, a size as told.
#include "../examples/world/DrifterBody.h"
#include <cstdio>

using namespace genesis; using planet::Drifter; using planet::Vec; using world::DrifterBody;
static int bad=0;
static void check(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::fprintf(stderr,"drifter: %s (%g)\n",what,got); } }

int main() {
    Drifter::Kind k, same; check(!Drifter::of({9.8,-1,1},k) && !Drifter::of({9.8,50,1},k),"nobody in a frozen or a hot sea");
    Drifter::Kind cold, hot, light, heavy; Drifter::of({9.8,2,5},cold); Drifter::of({9.8,30,5},hot); Drifter::of({3,12,5},light); Drifter::of({20,12,5},heavy); check(cold.radius>hot.radius,"larger in cold seas"); check(light.rise>heavy.rise,"lower over the water where things weigh more");
    const double R=6.2e6; int homes=0, bare=0;
    for (std::uint32_t seed=1;seed<40;++seed) for (double g:{3.,9.8,20.}) {
        check(Drifter::of({g,12,seed},k) && Drifter::of({g,12,seed},same),"it lives there"); check(k.radius==same.radius && k.glow==same.glow,"the same for the same planet"); check(k.radius>20 && k.radius<55,"radius",k.radius); check(k.deep>=12 && k.deep<=24,"a shallow dive",k.deep); check(k.room()>k.rise+k.deep+k.keel+k.radius*k.arms*.95,"water for its arms",k.room());
        const planet::Tile cell{int(seed%6),Drifter::level(R),int(seed*31%512),int(seed*17%512)}; const auto herd=Drifter::herd(k,cell,R); check(herd.size()>=2 && herd.size()<=6,"a herd",double(herd.size())); (Drifter::chance(cell,k.seed)<Drifter::share(.8,0) ? homes : bare)++;
        // Through one round of each: no two skirts touch, and nothing jumps.
        const auto at=[&](const Drifter::One& o, const Drifter::Pose& p) { const Vec e=planet::normalize(planet::cross(Vec{0,1,0},o.up)), n=planet::cross(o.up,e); return o.up*R+e*p.east+n*p.north; };
        std::vector<Drifter::Pose> was; for (const auto& o:herd) was.push_back(Drifter::pose(k,o,100)); std::vector<double> deepest(herd.size()), least(herd.size(),1e9);
        for (double t=100.25;t<760;t+=.25) for (std::size_t i=0;i<herd.size();++i) {
            const auto p=Drifter::pose(k,herd[i],t); const auto& q=was[i]; check(std::fabs(p.sink-q.sink)<.75,"it neither falls nor leaps",p.sink-q.sink); check(std::fabs(p.open-q.open)<.05,"the skirt moves gently",p.open-q.open); check(std::fabs(p.stroke-q.stroke)<.05 && p.stroke>=q.stroke,"strokes",p.stroke-q.stroke); check(std::fabs(p.wet-q.wet)<=1 && p.wet>=0 && p.wet<=1,"wet",p.wet);
            deepest[i]=std::max(deepest[i],p.sink); least[i]=std::min(least[i],p.sink); was[i]=p;
            if (std::fmod(t,5)<.01) for (std::size_t j=0;j<i;++j) { const double gap=planet::length(at(herd[i],p)-at(herd[j],Drifter::pose(k,herd[j],t)))-k.radius*k.skirt*(herd[i].size+herd[j].size); check(gap>0,"room between two skirts",gap); } }
        for (std::size_t i=0;i<herd.size();++i) { const double down=deepest[i]-k.rise*herd[i].size; check(down>k.deep*.9 && down<k.deep*1.1+2,"it goes down once a round, and shallow",down); check(least[i]>-k.rise*.45,"it does not jump out of the water",least[i]); }
    }
    check(homes>0 && bare>0,"herds in some cells only",homes); check(Drifter::share(1,.5)==0,"nobody under ice"); check(Drifter::share(1,0)>Drifter::share(0,0),"more where plankton is");
    for (std::uint32_t seed:{1u,4u,9u}) { Drifter::of({9.8,12,seed},k); std::size_t last=1u<<30; for (int level=0;level<3;++level) {
        const auto b=DrifterBody::make(k,level); const std::size_t bytes=b.points.size()*sizeof(world::DrifterPoint)+b.index.size()*4; check(b.index.size()%3==0 && !b.index.empty(),"triangles"); check(b.index.size()/3<(level==0 ? 120000u : level==1 ? 40000u : 4000u),"few enough triangles",double(b.index.size()/3)); check(bytes<last,"lighter from afar",double(bytes)); last=bytes;
        bool inside=true, unit=true, sane=true; for (auto i:b.index) inside&=i<b.points.size(); for (const auto& p:b.points) { const double n=std::hypot(p.normal[0],p.normal[1],p.normal[2]); unit&=std::fabs(n-1)<.01; sane&=std::isfinite(p.at[0]+p.at[1]+p.at[2]) && p.at[1]<k.rise*1.35 && std::hypot(p.at[0],p.at[2])<k.radius*k.skirt*1.35; }
        // Seen from below it is closed: the bell meets the lower face of the skirt all round, hides the stone, and the lip of the stone ends between the two faces.
        double gap=0, bare_=1e9, lip=1e9;
        for (const auto& p:b.points) { const int part=int(p.own[0]); const double r=std::hypot(p.at[0],p.at[2]), a=std::atan2(p.at[0],p.at[2]), q=r/DrifterBody::rim(k,a); if (part==DrifterBody::Stone && q<1) bare_=std::min(bare_,p.at[1]-DrifterBody::bell(k,a,q)); if (part==DrifterBody::Mantle && p.own[2]<=1) lip=std::min(lip,p.at[1]+.16*k.rise+k.radius*.104);
            if (part==DrifterBody::Skirt && p.own[2]==0 && p.own[3]<0) gap=std::max(gap,std::fabs(p.at[1]-DrifterBody::bell(k,a,1))); }
        check(gap<.02,"no gap between the bell and the skirt",gap); check(bare_>0,"the bell hides the stone from below",bare_); check(lip>0,"the lip does not come through the skirt",lip);
        check(inside,"indices inside"); check(unit,"unit normals"); check(sane,"a body of its size"); std::printf("seed %u level %d: %zu triangles, %.1f MB\n",seed,level,b.index.size()/3,bytes/1e6); } check(DrifterBody::top(k,0,0)>k.rise*.5 && DrifterBody::top(k,k.radius*2,0)<-1e8,"the height of its crown",DrifterBody::top(k,0,0)); }
    if (!bad) std::puts("drifters ok"); return bad ? 1 : 0;
}

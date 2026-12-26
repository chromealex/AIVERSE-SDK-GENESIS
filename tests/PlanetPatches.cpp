// The patches of the Earth's ground (examples/planet/Patches.h): they change their own place only, without a step at its edge, tiles and single heights
// agree, and the city leaves the ruins alone.
#include "../examples/planet/EarthPatches.h"
#include "../examples/planet/Seabed.h"
#include "../examples/planet/Sinkhole.h"
#include "../examples/planet/Town.h"
#include "../examples/planet/Vortices.h"
#include <cstdio>

using namespace genesis;
using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok, const char* what, double value) { if (!ok) { ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what,value); } }

struct Plain final : Surface {
    double radius() const override { return 6371000; }
    double sea() const override { return 0; }
    double warmth(Vec) const override { return 15; }
    double height(Vec d, double) const override { return 40+30*std::sin(d.x*9000)*std::cos(d.z*7000); }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { height[j*(n+3)+i]=this->height(normalize(tile.at(double(i-1)/n,double(j-1)/n)),1); if (cover) { Cover c; c.trees=200; c.color[0]=c.color[1]=c.color[2]=90; cover[j*(n+3)+i]=c; } }
    }
};
Vec from(double lat, double lon, double east, double north) { const double k=6371000*kPi/180; return direction(lat+north/k,lon+east/(k*std::cos(lat*kPi/180))); }
/// The tile of a level whose middle is nearest to a direction.
Tile above(Vec d, int level) {
    Tile best{}; double most=-2;
    for (int f=0;f<6;++f) {
        Tile w{f,0,0,0}; while (w.level<level) { Tile next=w; double b=-2; for (int e=0;e<4;++e) { const Tile v{f,w.level+1,w.x*2+(e&1),w.y*2+(e>>1)}; if (const double g=dot(normalize(v.at(.5,.5)),d); g>b) { b=g; next=v; } } w=next; }
        if (const double g=dot(normalize(w.at(.5,.5)),d); g>most) { most=g; best=w; }
    }
    return best;
}

} // namespace

int main() {
    const Corner square[]{{0,0},{10,0},{10,10},{0,10}}; check(std::fabs(beyond(square,5,5)+5)<1e-9 && std::fabs(beyond(square,13,14)-5)<1e-9 && std::fabs(beyond(square,5,-2)-2)<1e-9,"distance to an outline",beyond(square,13,14));
    const Plain plain; Patches land(std::make_unique<Plain>(),earthPatches());

    // Elsewhere nothing changes, and a walk over the edge of a patch has no step.
    for (int k=0;k<500;++k) { const Vec d=normalize({std::sin(k*1.7),std::cos(k*2.3),std::sin(k*.9+1)}); check(std::fabs(land.height(d,1)-plain.height(d,1))<1e-6,"far from the places",land.height(d,1)); }
    for (const auto& r:town::kRuins) for (double a=0;a<6.28;a+=.37) { double last=1e9; for (double s=0;s<2200;s+=1) { const double h=land.height(from(r.lat,r.lon,s*std::cos(a),s*std::sin(a)),1); if (last<1e8) check(std::fabs(h-last)<1.2,"a step in the ground",h-last); last=h; } }

    // The Great Blue Hole: as wide and as deep as measured, a reef under the water round it, no land left and no step where the lagoon ends.
    { const auto hole=[&](double x, double y) { return land.height(from(17.31528,-87.53444,x,y),1); }; check(std::fabs(hole(0,0)+124)<4,"depth of the Great Blue Hole",hole(0,0)); double wide=0;
      for (double a=0;a<6.28;a+=.05) { double last=1e9; for (double s=0;s<2400;s+=1) { const double h=hole(s*std::cos(a),s*std::sin(a)); if (h<-20) wide=std::max(wide,s); if (s<1500) check(h<-.3,"land in the lagoon",h); if (s>260 && last<1e8) check(std::fabs(h-last)<1.2,"a step round the Great Blue Hole",h-last); last=h; } } check(std::fabs(wide-159)<9,"radius of the Great Blue Hole",wide); }
    // The way into a flooded hall of an own planet (Sinkhole.h): a bank that light reaches with a hole one can swim down, whatever bed there was; a step the camera and the mesh can follow; past the bank the sea is as it was.
    struct Sea final : Surface { double bed; explicit Sea(double b) : bed(b) {} double radius() const override { return 6371000; } double sea() const override { return 0; } double warmth(Vec) const override { return 15; } double height(Vec d, double) const override { return bed+5*std::sin(d.x*90000); }
        void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { h[j*(n+3)+i]=height(normalize(t.at(double(i-1)/n,double(j-1)/n)),1); if (c) c[j*(n+3)+i]=Cover{}; } } };
    for (const double bed:{-52.,-75.,-140.,-900.}) for (std::uint32_t seed=1;seed<6;++seed) { const Sea was(bed); const auto now=Sinkhole::over(std::make_unique<Sea>(bed),.469,125.226,seed); const Sinkhole one(.469,125.226,was.height(direction(.469,125.226),30),seed); const double top=one.top(), far=one.reach;
        for (double a=0;a<6.28;a+=.1) { double last=1e9; for (double s=0;s<far+40;s+=.5) { const Vec d=from(.469,125.226,s*std::cos(a),s*std::sin(a)); const double h=now->height(d,1); if (s<2) check(h<top-33,"the hole is deep",h); if (s>32 && s<60) check(std::fabs(h-top)<3,"the bank is level",h-top); if (s>far+1) check(std::fabs(h-was.height(d,1))<1e-9,"past the bank nothing changes",h); check(h<-7,"no land comes up",h); if (last<1e8) check(std::fabs(h-last)<(s<14 ? 9 : 2.6),"a step at the hole",h-last); last=h; } } }
    // Under the bed's own reefs and colours it is still there: pale round the hole, dark in it, and as deep.
    { Seabed::Model m; Seabed bed(Sinkhole::over(std::make_unique<Sea>(-55),.469,125.226,3),m); bed.stills({{direction(.469,125.226),Sinkhole::kFlat,Sinkhole::kFlat*2,Sinkhole::dress(.469,125.226,6371000,3)}}); double pale=0, dark=1; int n=0;
      const Tile t=above(direction(.469,125.226),16); std::vector<double> h(51*51); std::vector<Cover> c(h.size()); bed.fill(t,48,h.data(),c.data()); for (int j=0;j<51;++j) for (int i=0;i<51;++i) { double x, y; Sinkhole(.469,125.226,-55,3).flat(normalize(t.at((i-1)/48.,(j-1)/48.)),6371000,x,y); const double r=std::hypot(x,y), v=c[std::size_t(j*51+i)].color[1]/255.; if (r<4) { dark=std::min(dark,v); check(h[std::size_t(j*51+i)]<-30,"depth of the throat in a tile",h[std::size_t(j*51+i)]); } if (r>34 && r<70) { pale+=v; ++n; } }
      check(n>50 && pale/n>.6 && dark<.2,"a dark hole in a pale bank",dark); }
    for (const double bed:{-55.,-117.,-200.}) { const auto now=WeedBank::over(std::make_unique<Sea>(bed),1.77,-169.68,4); for (double a=0;a<6.28;a+=.2) { double last=1e9; for (double s=0;s<500;s+=1) { const Vec d=from(1.77,-169.68,s*std::cos(a),s*std::sin(a)); const double h=now->height(d,1); if (s<30) check(std::fabs(h+WeedBank::kTop)<4,"weed stands where light comes to",h); check(h<-30,"no weed bank comes up too high",h); if (last<1e8) check(std::fabs(h-last)<2.6,"a step at the weed bank",h-last); last=h; } } }
    check(Sinkhole::over(std::make_unique<Sea>(-9),.469,125.226,1)->under()==nullptr,"no bank in a shallow sea",0);
    // The straits with whirlpools: open and deep where the whirlpool is and round it, never higher than the ground was, no step, no wall steeper than rock.
    for (const auto& v:earthVortices()) { const auto at=[&](double x, double y) { return land.height(from(v.lat,v.lon,x,y),1); }; check(at(0,0)<-v.speed*v.speed/9.81*kPi/2/.55,"water enough for the pit",at(0,0));
        for (double a=0;a<6.28;a+=.1) { double last=at(0,0); for (double s=0;s<9000;s+=2) { const double x=s*std::cos(a), y=s*std::sin(a), h=at(x,y); if (s<v.core*5) check(h<-3,"land in the whirlpool",h); if (last<1e8) check(std::fabs(h-last)<8,"a step in the strait",h-last); last=h; check(h<=plain.height(from(v.lat,v.lon,x,y),1)+1e-9,"nothing grows",h); } } }

    // The hills the sea bed grows by itself leave the measured floor of the hole alone; one height and a tile agree on it.
    { Seabed::Model m; m.reefY=.5; Seabed bed(std::make_unique<Patches>(std::make_unique<Plain>(),earthPatches()),m); bed.stills({{BlueHolePatch().at(),125,BlueHolePatch::kRadius}});
      const Vec d=from(17.31528,-87.53444,0,0); check(std::fabs(bed.height(d,1)+124)<4,"depth of the hole under the sea bed",bed.height(d,1));
      const Tile t=above(d,16); std::vector<double> h(19*19); bed.fill(t,16,h.data(),nullptr); double low=0; for (double v:h) low=std::min(low,v); check(low<-119 && low>-129,"depth of the hole in a tile",low); }

    // A tile has the heights that are asked one by one, and the ruins are bare of trees.
    const auto& r=town::kRuins[0]; const Vec mid=direction(r.lat,r.lon); Tile t{}; bool found=false; for (int f=0;f<6 && !found;++f) { const int n=1<<14; for (int s=0;s<2 && !found;++s) { int x=n/2, y=n/2, span=n/2; t={f,14,0,0}; for (int q=0;q<30;++q) { double best=9; int bx=x, by=y; for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const int u=std::clamp(x+i*span,0,n-1), v=std::clamp(y+j*span,0,n-1); const double e=length(normalize(Tile{f,14,u,v}.at(.5,.5))-mid); if (e<best) { best=e; bx=u; by=v; } } x=bx; y=by; span=std::max(span/2,1); } t={f,14,x,y}; found=length(normalize(t.at(.5,.5))-mid)*6371000<900; } }
    check(found,"the tile of the ruins",0); constexpr int n=32; std::vector<double> h((n+3)*(n+3)); std::vector<Cover> c(h.size()); land.fill(t,n,h.data(),c.data()); int bare=0;
    for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const std::size_t k=std::size_t(j*(n+3)+i); const Vec d=normalize(t.at(double(i-1)/n,double(j-1)/n)); check(std::fabs(h[k]-land.height(d,t.side(6371000)/n))<1e-6,"a tile and a single height",h[k]); bare+=c[k].trees==0; } check(bare>50,"no trees in the ruins",bare);

    // The city keeps off the ruins.
    const double k=16384; town::Cell cell; cell.z=14; cell.x=std::uint32_t((r.lon+180)/360*k); cell.y=std::uint32_t((.5-std::log(std::tan(kPi/4+r.lat*kPi/360))/(2*kPi))*k); cell.lat=r.lat; cell.lon=r.lon; cell.metres=6371000*2*kPi/k*std::cos(r.lat*kPi/180);
    const auto at=[&](double east2, double north) { const double w=6371000*kPi/180, la=r.lat+north/w, lo=r.lon+east2/(w*std::cos(r.lat*kPi/180)); return town::Point{std::int32_t(((lo+180)/360*k-cell.x)*town::kUnit),std::int32_t(((.5-std::log(std::tan(kPi/4+la*kPi/360))/(2*kPi))*k-cell.y)*town::kUnit)}; };
    const auto house=[&](double x, double y) { town::House_ q; q.rings={{at(x,y),at(x+9,y),at(x+9,y+9),at(x,y+9)}}; cell.houses.push_back(q); }; house(20,20); house(-60,40); const auto before=cell.houses.size(); town::finish(cell); check(before==2 && cell.houses.empty(),"houses of the map in the ruins",double(cell.houses.size()));
    // Felled forests: the measured areas, tops away from the blast, the thickest first, and nothing at other places.
    double area=0; for (int i=0;i<720;++i) { const double q=felled::tunguska(i*.5); area+=q*q/2*(kPi/360)/1e6; } check(std::fabs(area-2150)<110,"square kilometres felled at the Tunguska",area);
    const auto logs=[&](Vec d) {
        std::vector<std::uint8_t> out; felled::grow(plain,above(d,felled::level(6371000)),out); double head[4]; std::memcpy(head,out.data(),sizeof head);
        std::vector<Log> list(static_cast<std::size_t>(head[3])); if (!list.empty()) std::memcpy(list.data(),out.data()+sizeof head,list.size()*sizeof(Log)); return list;
    };
    const Vec slope=from(felled::kHelens.lat,felled::kHelens.lon,1500,11000), away=normalize(slope-direction(felled::kHelens.lat,felled::kHelens.lon)); const auto down=logs(slope); check(down.size()>40 && down.size()<=std::size_t(felled::kLogs),"trunks on a tile",double(down.size()));
    double along=0; float thick=9; for (const auto& l:down) { const Vec v=normalize({double(l.top[0]-l.foot[0]),double(l.top[1]-l.foot[1]),double(l.top[2]-l.foot[2])}); along+=dot(v,away)/double(down.size()); check(l.radius<=thick,"the thickest first",l.radius); thick=l.radius; } check(along>.8,"tops away from the mountain",along);
    check(logs(from(48.85,2.35,0,0)).empty() && logs(from(felled::kHelens.lat,felled::kHelens.lon,0,-12000)).empty(),"no trunks in Paris nor behind the mountain",0);
    if (!failures) std::puts("patches of the ground: ok");
    return failures!=0;
}

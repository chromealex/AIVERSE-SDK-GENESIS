// The patches of the Earth's ground (examples/planet/Patches.h): they change their own place only, without a step at its edge, tiles and single heights
// agree, and the city leaves the ruins alone.
#include "../examples/planet/EarthPatches.h"
#include "../examples/planet/Town.h"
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

} // namespace

int main() {
    const Corner square[]{{0,0},{10,0},{10,10},{0,10}}; check(std::fabs(beyond(square,5,5)+5)<1e-9 && std::fabs(beyond(square,13,14)-5)<1e-9 && std::fabs(beyond(square,5,-2)-2)<1e-9,"distance to an outline",beyond(square,13,14));
    const Plain plain; Patches land(std::make_unique<Plain>(),earthPatches());

    // Elsewhere nothing changes, and a walk over the edge of a patch has no step.
    for (int k=0;k<500;++k) { const Vec d=normalize({std::sin(k*1.7),std::cos(k*2.3),std::sin(k*.9+1)}); check(std::fabs(land.height(d,1)-plain.height(d,1))<1e-6,"far from the places",land.height(d,1)); }
    for (const auto& r:town::kRuins) for (double a=0;a<6.28;a+=.37) { double last=1e9; for (double s=0;s<2200;s+=1) { const double h=land.height(from(r.lat,r.lon,s*std::cos(a),s*std::sin(a)),1); if (last<1e8) check(std::fabs(h-last)<1.2,"a step in the ground",h-last); last=h; } }

    // A tile has the heights that are asked one by one, and the ruins are bare of trees.
    const auto& r=town::kRuins[0]; const Vec mid=direction(r.lat,r.lon); Tile t{}; bool found=false; for (int f=0;f<6 && !found;++f) { const int n=1<<14; for (int s=0;s<2 && !found;++s) { int x=n/2, y=n/2, span=n/2; t={f,14,0,0}; for (int q=0;q<30;++q) { double best=9; int bx=x, by=y; for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const int u=std::clamp(x+i*span,0,n-1), v=std::clamp(y+j*span,0,n-1); const double e=length(normalize(Tile{f,14,u,v}.at(.5,.5))-mid); if (e<best) { best=e; bx=u; by=v; } } x=bx; y=by; span=std::max(span/2,1); } t={f,14,x,y}; found=length(normalize(t.at(.5,.5))-mid)*6371000<900; } }
    check(found,"the tile of the ruins",0); constexpr int n=32; std::vector<double> h((n+3)*(n+3)); std::vector<Cover> c(h.size()); land.fill(t,n,h.data(),c.data()); int bare=0;
    for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const std::size_t k=std::size_t(j*(n+3)+i); const Vec d=normalize(t.at(double(i-1)/n,double(j-1)/n)); check(std::fabs(h[k]-land.height(d,t.side(6371000)/n))<1e-6,"a tile and a single height",h[k]); bare+=c[k].trees==0; } check(bare>50,"no trees in the ruins",bare);

    // The city keeps off the ruins.
    const double k=16384; town::Cell cell; cell.z=14; cell.x=std::uint32_t((r.lon+180)/360*k); cell.y=std::uint32_t((.5-std::log(std::tan(kPi/4+r.lat*kPi/360))/(2*kPi))*k); cell.lat=r.lat; cell.lon=r.lon; cell.metres=6371000*2*kPi/k*std::cos(r.lat*kPi/180);
    const auto at=[&](double east2, double north) { const double w=6371000*kPi/180, la=r.lat+north/w, lo=r.lon+east2/(w*std::cos(r.lat*kPi/180)); return town::Point{std::int32_t(((lo+180)/360*k-cell.x)*town::kUnit),std::int32_t(((.5-std::log(std::tan(kPi/4+la*kPi/360))/(2*kPi))*k-cell.y)*town::kUnit)}; };
    const auto house=[&](double x, double y) { town::House_ q; q.rings={{at(x,y),at(x+9,y),at(x+9,y+9),at(x,y+9)}}; cell.houses.push_back(q); }; house(20,20); house(-60,40); const auto before=cell.houses.size(); town::finish(cell); check(before==2 && cell.houses.empty(),"houses of the map in the ruins",double(cell.houses.size()));
    if (!failures) std::puts("patches of the ground: ok");
    return failures!=0;
}

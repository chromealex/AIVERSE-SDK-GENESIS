// Blades of ice (examples/planet/Blades.h): tiles meet, a finer mesh keeps the shape, rows run from east to west and stay as low as asked,
// and nothing changes where the sun never stands high.
#include "../examples/planet/Blades.h"
#include <cstdio>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok, const char* what, double value) { if (!ok) { ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what,value); } }
struct Ball final : Surface {
    double radius() const override { return 4.7e6; }
    double height(Vec, double) const override { return 100; }
    double sea() const override { return -1e30; }
    void fill(const Tile&, int n, double* h, Cover* c) const override { for (int i=0;i<(n+3)*(n+3);++i) { h[i]=100; c[i]={}; c[i].rock=255; } }
};
} // namespace

int main() {
    constexpr double kApart=1500, kTall=560;
    const Blades blades(std::make_unique<Ball>(),kApart,kTall,7);
    const double R=blades.radius(); constexpr int n=32, w=n+3;
    std::vector<double> a(w*w), b(w*w); std::vector<Cover> ca(w*w), cb(w*w);
    double most=0, least=1e9, high=0, seam=0, apart=0; int under=0, all=0; std::uint8_t snow=0, ice=0;
    for (int k=0;k<400;++k) {       // tiles all over the planet, 112 m a step
        const int level=11, side=1<<level; const Tile t{k%6,level,(k*1973+31)%(side-1),(k*887+7)%side}, east{t.face,level,t.x+1,t.y};
        blades.fill(t,n,a.data(),ca.data()); blades.fill(east,n,b.data(),cb.data());
        for (int j=0;j<w;++j) { seam=std::max(seam,std::fabs(a[std::size_t(j*w+n+1)]-b[std::size_t(j*w+1)])); }
        const Vec d=t.at(.5,.5); std::array<Vec,8> q; q.fill(d); std::array<double,8> h; blades.heights(q,t.side(R)/n,h);
        apart=std::max(apart,std::fabs(h[0]-a[std::size_t((n/2+1)*w+n/2+1)]));
        for (int i=0;i<w*w;++i) { const double up=a[std::size_t(i)]-100, y=std::fabs(t.at(double(i%w-1)/n,double(i/w-1)/n).y); most=std::max(most,up); least=std::min(least,up); if (y>.87) high=std::max(high,std::fabs(up));
            ++all; if (up>1) { ++under; snow=std::max(snow,ca[std::size_t(i)].snow); ice=std::max(ice,ca[std::size_t(i)].ice); } }
    }
    check(seam==0,"tiles meet, metres",seam);
    check(apart<1e-6,"the camera stands on what is drawn, metres",apart);
    check(most>kTall*.6 && most<kTall*1.2,"the largest are as tall as asked, metres",most);
    check(least>-1e-9,"nothing is dug, metres",least);
    check(high==0,"none near the poles, metres",high);
    check(under>all/20 && under<all*4/5,"fields with open ground between, share",double(under)/all);
    check(snow>180 && ice>180,"snow on crests and clear ice in hollows",std::min(snow,ice));
    // Going north one crosses rows, going east one follows them.
    double north=0, along=0; int places=0;
    for (int k=0;k<4000 && places<60;++k) {
        const double lat=std::fmod(k*7.31,60)-30, lon=std::fmod(k*41.7,360), s=400/R*180/kPi; const Vec d=direction(lat,lon);
        if (blades.height(d,20)<130) continue;
        ++places;
        const auto line=[&](double y, double x) { double low=1e9, top=-1e9; for (int i=-10;i<=10;++i) { const double h=blades.height(direction(lat+y*i*.1*s*2,lon+x*i*.1*s*2),20); low=std::min(low,h); top=std::max(top,h); } return top-low; };
        north+=line(1,0); along+=line(0,1);
    }
    check(places==60,"places among blades",places);
    check(north>along*1.3,"rows run from east to west, ratio",north/along);
    if (failures) return 1;
    std::printf("blades: up to %.0f m, %.0f %% of the planet, across/along %.2f\n",most,100.*under/all,north/along);
}

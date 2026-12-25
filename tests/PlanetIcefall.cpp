// The icefall in a valley (examples/planet/Icefall.h): tiles meet, the camera stands on what is drawn, cracks lie on the fall and not on calm ice.
#include "../examples/planet/Icefall.h"
#include <cstdio>
using namespace genesis::planet;
namespace {
constexpr double R=5.8e6, kTall=430;
struct Flat final : Surface {
    double radius() const override { return R; }
    double sea() const override { return -1e18; }
    double height(Vec, double) const override { return 100; }
    void fill(const Tile&, int n, double* h, Cover* c) const override { for (int i=0;i<(n+3)*(n+3);++i) { h[i]=100; c[i]={}; c[i].rock=255; } }
};
int bad=0;
void check(bool ok, const char* what, double v) { std::printf("%s %s: %g\n",ok ? "ok  " : "FAIL",what,v); if (!ok) ++bad; }
Tile tileAt(Vec d, int level) { double a, b; const int f=faceOf(d,a,b); const double s=std::ldexp(1.,level); return {f,level,std::int32_t((a+1)*.5*s),std::int32_t((b+1)*.5*s)}; }
}
int main() {
    const Icefall ice(std::make_unique<Flat>(),-45.37,-159.53,152,kTall,7);
    constexpr int n=64, w=n+3; std::vector<double> a(w*w), b(w*w); std::vector<Cover> ca(w*w), cb(w*w); double seam=0, apart=0;
    for (double x : {-100.,60.,700.,1900.,6000.}) for (int level : {13,16,20}) {
        const Tile t=tileAt(ice.place(x,40),level); Tile e=t; ++e.x; if (e.x>=(1<<level)) continue;
        ice.fill(t,n,a.data(),ca.data()); ice.fill(e,n,b.data(),cb.data());
        for (int j=0;j<w;++j) seam=std::max(seam,std::fabs(a[std::size_t(j*w+n+1)]-b[std::size_t(j*w+1)]));
        std::array<Vec,8> q; q.fill(t.at(.5,.5)); std::array<double,8> h; const double step=t.side(R)/n; ice.heights(q,step,h);
        apart=std::max({apart,std::fabs(h[0]-a[std::size_t((n/2+1)*w+n/2+1)]),std::fabs(h[3]-ice.height(q[0],step))});
    }
    check(seam==0,"tiles meet, metres",seam);
    check(apart<1e-6,"the camera stands on what is drawn, metres",apart);
    // Along the middle of the valley: how much the ice climbs, and how rough each part is over two metres.
    const auto rough=[&](double from, double to) { double s=0; int k=0; for (double y=-600;y<=600;y+=150) for (double x=from;x<to;x+=2,++k) s+=std::fabs(ice.height(ice.place(x+2,y),1)-ice.height(ice.place(x,y),1)); return s/k; };
    const double fall=rough(1300,2500), calm=rough(4500,5700); check(fall>2*calm,"the fall is torn, the ice above it is not, times",fall/calm);
    const double up=ice.height(ice.place(4000,0),200)-ice.height(ice.place(700,0),200); check(up>kTall*.8 && up<kTall*1.8,"climb over the step, metres",up);
    double least=1e9, side=0; for (double x=-390;x<15900;x+=37) for (double y=-2000;y<=2000;y+=53) least=std::min(least,ice.height(ice.place(x,y),5));
    for (double x=-390;x<4000;x+=50) side=std::max(side,std::fabs(ice.height(ice.place(x,3000),5)-100));
    check(least>=100,"nothing is dug under the bed, metres",least-100); check(side==0,"none outside the valley, metres",side);
    return bad ? 1 : 0;
}

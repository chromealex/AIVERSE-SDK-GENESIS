// The planting rules of examples/planet/Wood.h: no rows, the same trees from every tile, bare places stay bare.
#include "../examples/planet/Wood.h"
#include <cstdio>
#include <limits>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::printf("FAIL %s (%g)\n",what,value); ++bad; } }

struct Ball : Surface {
    std::uint8_t trees=255;
    double radius() const override { return 6.371e6; }
    double height(Vec d, double) const override { return 40*std::sin(d.x*9000)*std::cos(d.z*7000); }
    double sea() const override { return -std::numeric_limits<double>::infinity(); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); if (c) { *c={}; c->trees=trees; ++c; } }
    }
};

int main() {
    Ball ball; Wood wood; wood.crownM=14; wood.kinds=3; wood.shares[0]=1; wood.shares[1]=.2; wood.shares[2]=.14;
    const int level=woodLevel(ball.radius(),wood);
    const Tile big{4,level-2,(1<<(level-2))/2+7,(1<<(level-2))/3};
    const Grove far=plant(ball,big,wood,false);
    std::vector<Vec> all; std::size_t grown=0, half=0; double kinds[3]{};
    for (int k=0;k<16;++k) {
        const Grove g=plant(ball,{4,level,big.x*4+k%4,big.y*4+k/4},wood,true);
        for (const Tree& t:g.trees) {
            check(t.a<t.keep,"a tree stands only where its number is below the density");
            if (t.age<0) continue;
            ++grown; half+=woodStays(t.a); ++kinds[int(t.kind)]; all.push_back(g.middle+Vec{t.x,t.y,t.z});
        }
    }
    const double side=big.side(ball.radius()), hoped=side*side/(wood.crownM*wood.crownM*.96);
    check(std::fabs(double(grown)/hoped-.93)<.12,"trees to a hectare",double(grown)/hoped);
    check(half==far.trees.size(),"far tiles hold the same trees as near ones",double(half)-double(far.trees.size()));
    double off=0; int lost=0;
    for (const Tree& t:far.trees) {
        const Vec p=far.middle+Vec{t.x,t.y,t.z}; double best=1e9;
        for (const Vec& q:all) best=std::min(best,length(p*(1/length(p))-q*(1/length(q)))*ball.radius());
        off=std::max(off,best); lost+=best>.05;
    }
    check(lost==0,"a far tree stands on the place of the near one, metres off",off);
    check(kinds[1]>.05*double(grown) && kinds[2]>.05*double(grown),"three kinds grow");

    // Rows would show as a peak in the spectrum of the places at the waves of the lattice.
    const Tile middle{4,level-2,big.x,big.y}; const double cells=std::round(ball.radius()*kPi/2/(wood.crownM*.98));
    for (int kx=0;kx<=2;++kx) for (int ky=-2;ky<=2;++ky) if (kx || ky) {
        double c=0, s=0;
        for (const Vec& p:all) { double a, b; faceOf(p,a,b); const double f=2*kPi*cells/2*(kx*(a+1)+ky*(b+1)); c+=std::cos(f); s+=std::sin(f); }
        const double peak=std::hypot(c,s)/double(all.size());               // 1: a planted row, 1/sqrt(n): chance
        check(peak<.05,"no rows: a wave of the lattice in the places",peak);
    }
    double nearest=1e9;
    for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<i;++j) nearest=std::min(nearest,length(all[i]-all[j]));
    check(nearest>.15*wood.crownM,"two trunks keep apart",nearest);
    ball.trees=0; check(plant(ball,middle,wood,true).trees.empty(),"no trees where the density is nought");

    const Vec d=direction(48,11); WoodSite site{.8,300,.1,0,20};
    double least=1, most=0, mean=0; const int n=400;
    for (int i=0;i<n;++i) { const double k=woodShare(direction(48,11+i*.002),ball.radius(),wood,site,10); least=std::min(least,k); most=std::max(most,k); mean+=k/n; }
    check(least<.25 && most>.8,"groves and clearings",most-least); check(mean>.45 && mean<.95,"a wooded land is mostly wood",mean);
    const double melted=woodShare(d,ball.radius(),wood,site,1e5); check(std::fabs(melted-mean)<.2,"from orbit the mean of the groves is left",melted-mean);
    WoodSite x=site; x.aboveSeaM=1; check(woodShare(d,ball.radius(),wood,x,10)==0,"no trees in the surf");
    x=site; x.warmC=1; check(woodShare(d,ball.radius(),wood,x,10)<.01,"no trees where summer is cold");
    x=site; x.steep=1.2; check(woodShare(d,ball.radius(),wood,x,10)<.05,"no trees on a cliff");
    std::printf("%zu trees, %.2f of the hoped, nearest %.1f m, mean density %.2f\n",all.size(),double(grown)/hoped,nearest,mean);
    return bad ? 1 : 0;
}

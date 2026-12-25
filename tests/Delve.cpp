// The ground that a people has opened (examples/planet/Delve.h), over a smooth toy world: a mesh and a camera see the same ground, a pit meets the meadow without a step, a ramp can be walked,
// an old pit is shallower, and the land under it is told as it was.
#include "../examples/planet/Delve.h"
#include <cstdio>
#include <cstdlib>
using namespace genesis::planet;
#define REQUIRE(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
struct Toy : Surface {
    double radius() const override { return 3e6; } double sea() const override { return 0; }
    double height(Vec d, double) const override { return 200+40*std::sin(d.x*9000); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { const auto k=std::size_t((j+1)*(n+3)+i+1); h[k]=height(t.at(double(i)/n,double(j)/n),0); c[k]=Cover{}; c[k].grass=200; for (auto& q:c[k].color) q=120; } }
};
int main() {
    auto s=Delve::bare(std::make_unique<Toy>()); REQUIRE(Delve::of(s.get()) && !Delve::of(s.get())->any()); const auto* once=s.get(); s=Delve::bare(std::move(s)); REQUIRE(s.get()==once);      // one of them is enough
    const Tile tile{2,18,140000,120000}; Work pit; pit.at=normalize(tile.at(.5,.5)); pit.heading=.7; pit.along=18; pit.across=15; pit.deep=6; pit.bench=1.5; pit.side=.9; pit.grade=.26;
    const double before=s->height(pit.at,.1); Delve::of(s.get())->dig(std::array{pit}); REQUIRE(std::fabs(s->height(pit.at,.1)-before+6)<.6); REQUIRE(Delve::untouched(*s).height(pit.at,.1)==before);
    // What a mesh is given is what height() answers for that mesh, and the grass is gone from what is open.
    constexpr int n=32; std::vector<double> h((n+3)*(n+3)); std::vector<Cover> c(h.size()); s->fill(tile,n,h.data(),c.data()); const double step=tile.side(3e6)/n; int open=0; for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) { const auto k=std::size_t((j+1)*(n+3)+i+1); const Vec d=tile.at(double(i)/n,double(j)/n); REQUIRE(std::fabs(h[k]-s->height(d,step))<1e-6); open+=c[k].grass<20; } REQUIRE(open>0);
    std::array<Vec,8> many; for (int i=0;i<8;++i) many[std::size_t(i)]=tile.at(.3+.05*i,.45); std::array<double,8> eight; s->heights(many,.1,eight); for (std::size_t i=0;i<8;++i) REQUIRE(std::fabs(eight[i]-s->height(many[i],.1))<1e-9);
    // From the grass inwards nothing begins with a wall higher than a bench, and beyond the rim the land is whole.
    for (const std::uint32_t seed:{1u,2u,7u,40u}) { Work w=pit; w.seed=seed; for (int k=0;k<48;++k) { const double a=k*kPi/24; double was=0; for (double r=w.along*1.6;r>0;r-=.1) { const double y=Delve::shape(w,r*std::cos(a),r*std::sin(a),0); REQUIRE(y<=1e-9 && y>-w.deep-.8 && std::fabs(y-was)<.9); was=y; } }
        double top=0; for (double u=Delve::mouth(w)+1.5;u>Delve::mouth(w)-w.deep/w.grade;u-=.5) { const double y=Delve::shape(w,u,Delve::bend(w,u),0); REQUIRE(std::fabs(y-top)<.5); top=y; } REQUIRE(top<-.85*w.deep);      // the ramp goes down in one even slope
        Work old=w; old.old=1; REQUIRE(Delve::volume(old)<.8*Delve::volume(w)); Work heap=w; heap.kind=Work::Heap; heap.deep=4; heap.side=.5; REQUIRE(Delve::shape(heap,0,0,0)>3 && Delve::shape(heap,60,0,0)==0); }
    // A coarse mesh sees a hollow of about the same size, not single benches.
    double fine=0, coarse=0; for (double u=-30;u<30;u+=.5) for (double v=-30;v<30;v+=.5) { fine+=Delve::shape(pit,u,v,.05); coarse+=Delve::shape(pit,u,v,6); } std::printf("volume of a pit: %.0f m3, seen by a mesh of 6 m: %.0f m3\n",-fine/4,-coarse/4); REQUIRE(coarse/fine>.7 && coarse/fine<1.3);
    Delve::of(s.get())->dig({}); REQUIRE(s->height(pit.at,.1)==before); std::puts("delve: ok"); return 0;
}

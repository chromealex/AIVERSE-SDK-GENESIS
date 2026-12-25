// The ground that a people has opened (examples/planet/Delve.h), over a smooth toy world: a mesh and a camera see the same ground, a pit meets the meadow without a step, a ramp can be walked,
// an old pit is shallower, and the land under it is told as it was.
#include "../examples/planet/Delve.h"
#include "../examples/world/Openings.h"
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
    // What a people dug under something it built of matter: a room of 3 by 2 m, 1.2 deep, with a way in; a hollow under whole ground stays out of sight.
    { namespace mass=genesis::world::mass; mass::Mass m; m.make(.2,-3,-2,-2,30,20,20); const auto fill=[&](double x0, double x1, double y0, double y1, double z0, double z1, mass::Cell c) { for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.x(i)>x0 && m.x(i)<x1 && m.y(j)>y0 && m.y(j)<y1 && m.z(k)>z0 && m.z(k)<z1) m.cells[m.at(i,j,k)]=c; };
      fill(-1.5,1.5,-1,1,-1.2,0,{0,1,0}); fill(-1.7,1.7,-1.2,1.2,0,.2,{3,255,1}); fill(-2.8,-2,-1,1,-1.4,-.8,{0,1,0}); struct Town { Vec up; std::vector<mass::Mass> masses; struct W { double x,y,turn,from,to; int mass; }; std::vector<W> works; } town{pit.at,{m},{{12,5,.6,0,100,0},{-20,0,0,50,100,0}}};
      const auto w=genesis::world::openings(Delve::untouched(*s),town,10); REQUIRE(w.size()==1 && w[0].deep>1.2 && w[0].deep<1.45); const auto& q=w[0]; REQUIRE(Delve::shape(q,0,0,0)<-1.2 && Delve::shape(q,1.4,.9,0)<-1.2 && Delve::shape(q,2.2,0,0)>-.05 && Delve::shape(q,-2.4,0,0)==0);
      Delve::of(s.get())->dig(w); const auto at=[&](double e, double n) { const Vec x=normalize(cross(Vec{0,1,0},pit.at)), y=cross(pit.at,x); return s->height(normalize(pit.at*3e6+x*e+y*n),.1); }; const double level=q.level; REQUIRE(std::fabs(at(12,5)-level+q.deep)<.02); REQUIRE(std::fabs(at(12+2.6*std::cos(.6),5+2.6*std::sin(.6))-level)<.01);      // level at the wall, whole ten metres away
      double was=at(12,5+9); for (double r=9;r>3.2;r-=.1) { const double y=at(12,5+r); REQUIRE(std::fabs(y-was)<.12); was=y; } REQUIRE(s->swept(q.at,.1)); }
    // A way for water: from a cut two metres deep over a bank to a hollow with a shaft. The water in it is one even slope, the bed never lies over it, and beside it the land is as it was.
    { Work w; w.kind=Work::Ditch; w.seed=5; w.at=pit.at; w.heading=0; w.grid=5; w.along=70; w.across=10; w.side=.6; w.deep=2; const auto land=[&](double u, double v) { const Vec e=normalize(cross(Vec{0,1,0},w.at)), n=cross(w.at,e); return normalize(w.at*3e6+n*u-e*v); }; const auto bare=[&](double u) { return Delve::untouched(*s).height(land(u,0),.1); }; w.level=bare(-60)-2; const double bank=bare(20)+.6-w.level;
      const auto put=[&](int i, double u, double bed, int form) { w.way_(i,{std::int16_t(u*20),0,std::int16_t(std::lround(bed*100)),40,std::uint8_t(form)}); }; put(0,-60,0,6); put(1,-20,std::max(0.,bare(-20)-.4-w.level),6); put(2,20,bank-.4,6); put(3,40,bank-.4,6+64); put(4,60,bank-.4,6+64+128); Delve::of(s.get())->dig(std::array{w}); const auto at=[&](double u, double v) { return s->height(land(u,v),.1); };
      REQUIRE(std::fabs(at(-60,0)-w.level)<.1 && std::fabs(at(-60,9)-Delve::untouched(*s).height(land(-60,9),.1))<.02); REQUIRE(std::fabs(at(20,0)-w.level-bank+.4)<.1 && at(20,.9)>w.level+bank); double was=at(20,-9); for (double v=-9;v<9;v+=.05) { const double y=at(20,v); REQUIRE(std::fabs(y-was)<.12); was=y; } REQUIRE(std::fabs(at(50,0)-bare(50))<.05 && at(60,0)<bare(60)-1.5 && at(60,1.5)>Delve::untouched(*s).height(land(60,1.5),.1)+.2); REQUIRE(at(0,12)==Delve::untouched(*s).height(land(0,12),.1));
      const Tile near{2,23,140000*32+16,120000*32+16}; const double fine=near.side(3e6)/n; s->fill(near,n,h.data(),c.data()); for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) { const auto k=std::size_t((j+1)*(n+3)+i+1); if (c[k].lake<=127) REQUIRE(std::fabs(h[k]-s->height(near.at(double(i)/n,double(j)/n),fine))<1e-6); }
      if (const char* file=std::getenv("DITCH")) { std::FILE* f=std::fopen(file,"wb"); constexpr int W=1300, H=260; std::fprintf(f,"P5 %d %d 255\n",W,H); for (int j=0;j<H;++j) for (int i=0;i<W;++i) { const double u=i*.1-65, v=j*.1-13, y=at(u,v), light=(at(u+.1,v)-y)*3+(at(u,v+.1)-y)*4; std::fputc(int(std::clamp(130-160*light,0.,255.)),f); } std::fclose(f); } }
    Delve::of(s.get())->dig({}); REQUIRE(s->height(pit.at,.1)==before); std::puts("delve: ok"); return 0;
}

// Trials and errors that know nothing of their subject (src/Seek.h) on a hill range whose top is known, and a body of cells (src/Elastic.h) against a handbook.
//   c++ -std=c++20 -O2 -Isrc tests/Seek.cpp -o seek && ./seek
#include "Elastic.h"
#include "Seek.h"
#include <cstdio>

using namespace aiverse::genesis;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
/// Many tops, the highest at (3,-2) with 10. Left of x=-4 all looks 3 higher than it is, and nothing there holds.
struct Hills { struct Shape { double x=0, y=0; }; Shape now{9,9}, trial; int dear=0;
    static double high(const Shape& s) { const double x=s.x-3, y=s.y+2; return 10-.1*(x*x+y*y)-2*(2-dmath::cos(4*x)-dmath::cos(4*y))/2; } static double seen(const Shape& s) { return high(s)+(s.x<-4 ? 3 : 0); }
    bool change(seek::Dice& d, double at) { trial=now; trial.x+=d.bell()*(2-1.8*at); trial.y+=d.bell()*(2-1.8*at); return true; } double hope(double) { return seen(trial)+.5; } double weigh(double, double) { ++dear; return seen(trial); } double mark(double) const { return seen(now); } double heat(double at) const { return 2*(1-at)*(1-at)+.01; }
    void take() { now=trial; } bool good(double& w) const { w=seen(now); return true; } Shape shape() const { return now; } void back(const Shape& s) { now=s; } double slack() const { return 1; } bool prove(Shape& s, double& w) const { w=high(s); return s.x>=-4; } };
}
int main() {
    int found=0; for (int seed=1;seed<=10;++seed) { std::vector<Hills> h(8); seek::Race<Hills> r(h,std::uint64_t(seed),2000,.1,-1e9); while (!r.step(100)) {} auto& q=r.lead(); if (q.any() && q.best()>9.9) ++found; if (q.any()) check(q.shape().x>=-4,"given out though it does not hold",q.shape().x); check(q.weighed<q.tried,"the dear look at every trial",q.weighed,q.tried);
        std::vector<Hills> g(8); seek::Race<Hills> o(g,std::uint64_t(seed),2000,.1,-1e9); while (!o.step(1000000)) {} check(o.lead().best()==q.best() && o.ahead==r.ahead,"the size of the steps matters",o.lead().best(),q.best()); }
    check(found>=8,"the highest top",found);
    // A beam held at one end, a load on the other: w=F L^3/(3 E I)+F L/(5/6 G A).
    elastic::Solid b; const int L=20, H=4; b.shape(L,H,H); const double E=1e9; for (int z=0;z<H;++z) for (int y=0;y<H;++y) for (int x=0;x<L;++x) b.stiff[b.cell(x,y,z)]=float(E); for (int z=0;z<=H;++z) for (int y=0;y<=H;++y) b.held[b.node(0,y,z)]=1; b.ready();
    auto F=b.field(), u=b.field(); const double f=1000; for (int y=0;y<=H;++y) for (int z=0;z<=H;++z) F[b.node(L,y,z)+2*b.nodes]=float(-f/((H+1)*(H+1))); const int turns=b.solve(F,u,2000,1e-5); const double I=H*H*H*H/12., want=f*L*L*L/(3*E*I)+f*L/(5./6*E/2.4*H*H), is=-u[b.node(L,2,2)+2*b.nodes]; check(is>want*.9 && is<want*1.1,"bend of a beam",is,want);
    // Stress at its upper side in the middle of its length: M/W, less what a brick does not see within half its side.
    double top=0; b.strains(u,u,[&](std::size_t at, const elastic::Strains& s, const elastic::Strains&) { if (at!=b.cell(8,1,H-1)) return; elastic::Four t[6]; s.stress(2,elastic::four(1),t); top=double(t[0][2])*E; }); const double M=f*(L-10.5), pull=M*(H/2.)/I; check(top>pull*.85 && top<pull*1.1,"stress of a beam",top,pull);
    auto again=u; const int few=b.solve(F,again,2000,1e-3); check(few<turns/4,"what is known is reckoned again",few,turns);
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}

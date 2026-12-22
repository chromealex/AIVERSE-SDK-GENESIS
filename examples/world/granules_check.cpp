// Granulation of Granules.h without rendering: cells of the promised size that change in the promised time and never blow up.
#include "Granules.h"
#include <cstdio>

using genesis::world::Granules;

static double together(const std::vector<float>& a, const std::vector<float>& b) {
    double ab=0, aa=0, bb=0; for (std::size_t i=0;i<a.size();++i) { ab+=double(a[i])*b[i]; aa+=double(a[i])*a[i]; bb+=double(b[i])*b[i]; }
    return ab/std::sqrt(aa*bb);
}
int main() {
    constexpr int N=Granules::kSide; int bad=0;
    const auto check=[&](bool ok, const char* what, double v) { std::printf("%s %s: %.3f\n",ok ? "ok  " : "FAIL",what,v); bad+=!ok; };
    Granules g; g.step(g.unripe()); check(g.unripe()==0 && g.share()==1,"ripe",g.share());
    const auto first=g.field(); int tops=0; float most=0;
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) {
        const auto at=[&](int i, int j) { return first[std::size_t(((y+j)&(N-1))*N+((x+i)&(N-1)))]; };
        bool top=true; for (int j=-3;j<=3 && top;++j) for (int i=-3;i<=3;++i) if ((i || j) && at(i,j)<=at(0,0)) { top=false; break; }
        tops+=top; most=std::max(most,std::fabs(at(0,0)));
    }
    const double cell=N*double(Granules::kStep)/std::sqrt(tops*.866); check(std::fabs(cell/Granules::kCell-1)<.12,"distance between cells",cell);
    check(most>3 && most<40,"height",most);
    const int life=int(Granules::kLife/Granules::kTime);
    g.step(life/8); const double soon=together(first,g.field()); check(soon>.9,"alike after an eighth of the life",soon);
    g.step(life-life/8); const double later=together(first,g.field()); check(later>.15 && later<.6,"alike after the life",later);
    g.step(life*2); const double old=together(first,g.field()); check(old<.3,"alike after three lives",old);
    std::vector<std::uint8_t> p(std::size_t(N)*N*4); g.pack(p.data()); double heat=0; for (std::size_t i=2;i<p.size();i+=4) heat+=p[i]/255.; heat/=N*N; check(heat>.45 && heat<.62,"mean heat",heat);
    Granules a, b; a.step(300); b.step(100); b.step(200); check(a.field()==b.field(),"the same whatever the pace of frames",1);
    return bad ? 1 : 0;
}

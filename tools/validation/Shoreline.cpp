// Calibrates the cosmic shoreline of Exoplanet.h on the bodies whose air we
// know (src/ExoplanetShoreline.h) and checks it by leaving each body out:
// fit on the others, predict the one left out.
//
//   genesis_shoreline [--no-lava] [--no-saturation] [--xray-history] [--melt-shield N]
//
// --xray-history: anchor the hosts' lifetime XUV dose on their measured X-ray;
// --melt-shield N: air dissolved in a magma ocean per unit in the air (0 = off).
#include "ExoplanetShoreline.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc,char** argv) {
    namespace s=aiverse::genesis::exoplanet::shoreline;
    bool lava=true, sat=true, history=false;
    double shield=-1;
    for (int i=1;i<argc;++i) {
        if (!std::strcmp(argv[i],"--no-lava")) lava=false;
        if (!std::strcmp(argv[i],"--no-saturation")) sat=false;
        if (!std::strcmp(argv[i],"--xray-history")) history=true;
        if (!std::strcmp(argv[i],"--melt-shield") && i+1<argc) shield=std::atof(argv[++i]);
    }
    auto b=s::bodies();
    for (auto& x : b) {
        x.input.xrayHistory=history;
        if (shield>=0) x.input.meltShield=shield;
    }
    const auto g=s::evaluate(b,sat);
    const auto all=s::best(g,b,-1,lava);
    std::printf("fit on all%s%s: scale %.4g, velocity exponent %.3g, saturation exponent %.3g: %d outside, %.3g dex\n",
                lava ? "" : " (no lava worlds)",sat ? "" : " (saturation fixed)",g.scales[all.i],g.exponents[all.j],g.sats[all.l],all.wrong,all.margin);
    std::printf("smallest room inside a band: %.3g dex\n",all.room);
    double r[3][2]={{1e9,0},{1e9,0},{1e9,0}};
    for (size_t i=0;i<g.scales.size();++i) for (size_t j=0;j<g.exponents.size();++j) for (size_t l=0;l<g.sats.size();++l)
        if (s::score(g,b,i,j,l,-1,lava).wrong==all.wrong) {
            const double v[3]={g.scales[i],g.exponents[j],g.sats[l]};
            for (int q=0;q<3;++q) { r[q][0]=std::min(r[q][0],v[q]); r[q][1]=std::max(r[q][1],v[q]); }
        }
    std::printf("as few outside for scale %.3g..%.3g, velocity exponent %.3g..%.3g, saturation exponent %.3g..%.3g\n",
                r[0][0],r[0][1],r[1][0],r[1][1],r[2][0],r[2][1]);
    // The old line: s 4.2, n 4, q 2 (set on Mars), when on the grid.
    s::Fit old;
    for (size_t i=0;i<g.scales.size();++i) if (std::fabs(g.scales[i]-4.2)<std::fabs(g.scales[old.i]-4.2)) old.i=i;
    for (size_t j=0;j<g.exponents.size();++j) if (g.exponents[j]==4) old.j=j;
    for (size_t l=0;l<g.sats.size();++l) if (g.sats[l]==2) old.l=l;
    int right=0, n=0;
    std::printf("\n| body | known, bar | fitted without it | there, bar | old, bar | held out |\n|---|---|---|---|---|---|\n");
    for (size_t k=0;k<b.size();++k) {
        if (b[k].lava && !lava) continue;
        const auto f=s::best(g,b,int(k),lava);
        const double pa=g.pa(f.i,f.j,f.l,k);
        const bool ok=s::inside(b[k],pa);
        right+=ok; ++n;
        std::printf("| %s | %.3g..%.3g | %.3g, %.3g, %.3g | %.3g | %.3g | %s |\n",b[k].name.c_str(),b[k].lo/1e5,b[k].hi/1e5,
                    g.scales[f.i],g.exponents[f.j],g.sats[f.l],pa/1e5,g.pa(old.i,old.j,old.l,k)/1e5,ok ? "right" : "WRONG");
    }
    std::printf("\nleave-one-out: %d of %d right\n",right,n);
}

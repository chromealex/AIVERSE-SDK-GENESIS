// Prints the GENESIS column (src/ExoplanetColumn.h) for one air as JSON: its
// temperature and vapour profile and its outgoing longwave radiation. The
// line-by-line reference (tools/validation/pyrads_reference.py) reads the
// profile and recomputes the emission of the same air from HITRAN lines, so the
// comparison is of radiative transfer alone.
//
//   genesis_column <surfaceK> <co2Pa> <backgroundPa> <wet 0..1> [g m/s2] [skinK]
#include "ExoplanetColumn.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char** argv) {
    namespace col=aiverse::genesis::exoplanet::column;
    if (argc<5) { std::fprintf(stderr,"usage: genesis_column surfaceK co2Pa backgroundPa wet [g] [skinK]\n"); return 2; }
    col::Air a;
    a.surfaceK=std::atof(argv[1]); a.co2Pa=std::atof(argv[2]); a.backgroundPa=std::atof(argv[3]); a.wet=std::atof(argv[4]);
    if (argc>5) a.g=std::atof(argv[5]);
    const double skin=argc>6 ? std::atof(argv[6]) : 200;
    const auto p=col::profile(a,skin);
    const auto r=col::olr(a,skin);
    std::printf("{\"surfaceK\":%.17g,\"co2Pa\":%.17g,\"backgroundPa\":%.17g,\"wet\":%.17g,\"g\":%.17g,\"skinK\":%.17g,\"olr\":%.17g,\"md\":%.17g,\n",
                a.surfaceK,a.co2Pa,a.backgroundPa,a.wet,a.g,skin,r.olr,p.md);
    std::printf("\"levels\":[");
    for (size_t i=0;i<p.lev.size();++i) std::printf("%s[%.17g,%.17g]",i?",":"",p.lev[i],p.T[i]);
    std::printf("],\n\"layers\":[");
    for (size_t i=0;i<p.layer.size();++i) {
        const auto& L=p.layer[i];
        std::printf("%s{\"pm\":%.17g,\"tm\":%.17g,\"ev\":%.17g,\"dm\":%.17g,\"uv\":%.17g,\"uc\":%.17g}",i?",":"",L.pm,L.tm,L.ev,L.dm,L.uv,L.uc);
    }
    std::printf("]}\n");
}

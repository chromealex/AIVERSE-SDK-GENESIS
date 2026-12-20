// GPU-TWIN: exempt — offline asset validation.
// Build genesis_lunar_materials in the flight build tree. From the SDK root run
// "$BUILD_ROOT/genesis_lunar_materials" docs/lunar
#include "CraftTextures.h"

#include <cstdio>

int main(int argc,char** argv) {
    using namespace lunar::craft::tex;
    if (argc!=2) {
        std::fprintf(stderr,"Expected a lunar data directory\n");
        return 2;
    }
    foilDir=std::filesystem::path(argv[1])/"craft"/"foil";
    for (auto channel:{Colour,Normal,MetalRough}) {
        if (shared(0,channel).name!=shared(7,channel).name) {
            std::fprintf(stderr,"Duplicated insulation maps\n");
            return 1;
        }
    }
    for (int finish=0;finish<7;++finish) {
        const auto maps=make(finish);
        const int width=finish==0 ? 2048 : 512;
        for (const auto* i:{&maps.colour,&maps.normal,&maps.mr}) {
            if (i->width!=width || i->height!=width || i->rgba.size()!=size_t(width)*width*4) {
                std::fprintf(stderr,"Wrong dimensions for finish %d\n",finish);
                return 1;
            }
        }
        if (finish==0 && maps.colour.name!="Blanket colour with folds") {
            std::fprintf(stderr,"Missing folded insulation source\n");
            return 1;
        }
        if (finish==2) {
            const auto directory=foilDir;
            foilDir.clear();
            const auto fallback=white();
            foilDir=directory;
            if (maps.colour.name!="Enamel colour" || maps.colour.rgba==fallback.colour.rgba ||
                maps.mr.rgba==fallback.mr.rgba || maps.normal.rgba==fallback.normal.rgba) {
                std::fprintf(stderr,"Enamel source missing or inactive\n");
                return 1;
            }
        }
        int lo=255,hi=0;
        for (size_t j=1;j<maps.mr.rgba.size();j+=4) {
            lo=std::min(lo,int(maps.mr.rgba[j]));
            hi=std::max(hi,int(maps.mr.rgba[j]));
        }
        std::printf("%s %d roughness %d..%d\n",maps.colour.name.c_str(),width,lo,hi);
        if (hi-lo<12 || hi>=255 || lo<=0) return 1;
    }
}

// GPU-TWIN: exempt — one-time texture loading.
//
// Optional photographic foil maps (CC0, see NOTICE): when docs/lunar/craft/foil
// holds foil_color/normal/rough(/metal).png they replace the procedural
// crumpled-foil maps. The colour map is only used for its luminance; the gold
// or silver tint is applied by the material so one set serves both blanket colours.
#pragma once
#include "engine/render/Model.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <cmath>
#include <string>
#include <vector>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"

namespace lunar::craft::tex {
namespace r=aiverse::render;

inline std::filesystem::path foilDir;   // set by the host; empty: procedural foil

namespace detail_load {
struct Raw {
    int w=0,h=0;
    std::unique_ptr<stbi_uc[],decltype(&stbi_image_free)> px{nullptr,stbi_image_free};
};
inline bool read(const std::filesystem::path& path,Raw& out,int channels) {
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if (!in) return false;
    const auto len=in.tellg();
    if (len<=0 || len>64*1024*1024) return false;
    std::vector<uint8_t> bytes(static_cast<size_t>(len));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char*>(bytes.data()),len)) return false;
    int n=0;
    out.px.reset(stbi_load_from_memory(bytes.data(),int(len),&out.w,&out.h,&n,channels));
    return bool(out.px);
}
} // namespace detail_load

// Bake both finishes from one crinkle field. Release each decoded source
// before loading another and keep scalar channels at one byte per sample.
inline bool loadFoil(r::Image& colour,r::Image& normal,r::Image& mr) {
    using namespace detail_load;
    if (foilDir.empty()) return false;
    Raw src;
    if (!read(foilDir/"foil_color.png",src,1)) return false;
    const int w=src.w,h=src.h;
    const size_t count=size_t(w)*h;
    colour.name="Blanket colour";
    normal.name="Foil normal"; mr.name="Foil metal-rough";
    for (auto* i:{&colour,&normal,&mr}) { i->width=w; i->height=h; }
    colour.rgba.resize(count*4,255);
    // A generated reflection mask restores the angular facets visible at a
    // distance. Fold normals still carry the directional response to sunlight.
    Raw folds;
    const bool facets=read(foilDir/"folds.png",folds,1);
    if (facets) colour.name="Blanket colour with folds";
    // Tape laps every 72 cm, narrow crimped edges and riveted retaining tabs.
    auto edge=[](int x,int width) {
        const float u=2.f*x/width;
        return std::abs(u-std::round(u));
    };
    for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
        const size_t k=size_t(j)*w+i;
        const float u=edge(i,w),v=edge(j,h);
        const float seam=std::min(u,v);
        const float lap=std::clamp((.031f-seam)*320.f,0.f,1.f);
        const float rim=std::max(0.f,1-std::abs(seam-.031f)*110.f);
        const float tab=std::min(u,v)<.014f && edge(6*(u<v?j:i),u<v?h:w)<.034f ? 1.f : 0.f;
        float base=.69f+.30f*(src.px[k]/255.f);
        if (facets) {
            const size_t index=size_t(j*folds.h/h)*folds.w+i*folds.w/w;
            const float reflection=folds.px[index]/255.f;
            base=.08f*base+.14f+.94f*reflection;
        }
        const float l=std::lerp(base,.85f,lap)-.55f*rim-.56f*tab;
        const auto c=uint8_t(std::lround(255*std::clamp(l,0.f,1.f)));
        colour.rgba[k*4]=colour.rgba[k*4+1]=colour.rgba[k*4+2]=c;
    }
    folds.px.reset();
    auto next=[&](const char* name,int channels) {
        src.px.reset();
        return read(foilDir/name,src,channels) && src.w==w && src.h==h;
    };
    if (!next("foil_rough.png",1)) return false;
    mr.rgba.resize(count*4,255);
    for (size_t k=0;k<count;++k) mr.rgba[k*4+1]=uint8_t(36+src.px[k]*6/10);
    if (next("foil_metal.png",1))
        for (size_t k=0;k<count;++k) mr.rgba[k*4+2]=src.px[k];
    if (!next("foil_normal.png",4)) return false;
    normal.rgba.assign(src.px.get(),src.px.get()+count*4);
    // Keep fine crinkles without turning broad surfaces into dark blotches.
    for (size_t i=0;i<count;++i) {
        auto* n=&normal.rgba[4*i];
        const float x=(n[0]-127.5f)*.45f,y=(n[1]-127.5f)*.45f;
        n[0]=uint8_t(128+x); n[1]=uint8_t(128+y);
        n[2]=uint8_t(127.5f+std::sqrt(127.5f*127.5f-x*x-y*y));
    }
    return true;
}
} // namespace lunar::craft::tex

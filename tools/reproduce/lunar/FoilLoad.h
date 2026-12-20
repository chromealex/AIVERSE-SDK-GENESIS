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
    // Use the unused MR red channel as temporary fold height so that the
    // normal and roughness maps agree without allocating a fourth image.
    mr.rgba.resize(count*4,255);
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
            mr.rgba[k*4]=folds.px[index];
            base=.14f*(src.px[k]/255.f)+.20f+.94f*reflection;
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
    for (size_t k=0;k<count;++k) {
        const float fold=mr.rgba[k*4]/255.f;
        mr.rgba[k*4+1]=uint8_t(std::lround(255*(.09f+.07f*(1-fold))+.52f*src.px[k]));
        mr.rgba[k*4+2]=190;
    }
    if (next("foil_metal.png",1))
        for (size_t k=0;k<count;++k)
            mr.rgba[k*4+2]=uint8_t(std::lround(255*.48f+.43f*src.px[k]));
    if (!next("foil_normal.png",4)) return false;
    normal.rgba.resize(count*4,255);
    // Folds vary over a few millimetres. Differentiate in increasing UV,
    // combining the slopes with scan microdetail before renormalising.
    const int du=std::max(1,w/512),dv=std::max(1,h/512);
    auto fold=[&](int i,int j) {
        return mr.rgba[4*(size_t((j+h)%h)*w+(i+w)%w)]/255.f;
    };
    for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
        const size_t k=4*(size_t(j)*w+i);
        const float x=(src.px[k]/127.5f-1)*.92f+1.24f*(fold(i-du,j)-fold(i+du,j));
        const float y=(src.px[k+1]/127.5f-1)*.92f+1.24f*(fold(i,j-dv)-fold(i,j+dv));
        const float inv=127.5f/std::sqrt(1+x*x+y*y);
        normal.rgba[k]=uint8_t(std::lround(127.5f+x*inv));
        normal.rgba[k+1]=uint8_t(std::lround(127.5f+y*inv));
        normal.rgba[k+2]=uint8_t(std::lround(127.5f+inv));
    }
    for (size_t k=0;k<count;++k) mr.rgba[k*4]=255;
    return true;
}
} // namespace lunar::craft::tex

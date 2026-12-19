// GPU-TWIN: exempt — one-time texture loading.
//
// Optional photographic foil maps (CC0, see NOTICE): when docs/lunar/craft/foil
// holds foil_color/normal/rough(/metal).png they replace the procedural
// crumpled-foil maps. The colour map is only used for its luminance; the gold
// or silver tint is applied here so one set serves both blanket colours.
#pragma once
#include "engine/render/Model.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"

namespace lunar::craft::tex {
namespace r=aiverse::render;

inline std::filesystem::path foilDir;   // set by the host; empty: procedural foil

namespace detail_load {
struct Raw { int w=0,h=0; std::vector<uint8_t> px; };
inline bool read(const std::filesystem::path& p,Raw& out) {
    std::ifstream in(p,std::ios::binary);
    if (!in) return false;
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    int w=0,h=0,n=0;
    auto* px=stbi_load_from_memory(bytes.data(),int(bytes.size()),&w,&h,&n,4);
    if (!px) return false;
    out.w=w; out.h=h; out.px.assign(px,px+size_t(w)*h*4);
    stbi_image_free(px);
    return true;
}
} // namespace detail_load

// Returns false when the maps are absent. `gold` tints the colour map.
inline bool loadFoil(bool gold,r::Image& colour,r::Image& normal,r::Image& mr) {
    using namespace detail_load;
    if (foilDir.empty()) return false;
    Raw c,n,ro,me;
    if (!read(foilDir/"foil_color.png",c) || !read(foilDir/"foil_normal.png",n) || !read(foilDir/"foil_rough.png",ro)) return false;
    const bool hasMetal=read(foilDir/"foil_metal.png",me);
    if (c.w!=n.w || c.w!=ro.w || c.h!=n.h || c.h!=ro.h) return false;
    colour.name=gold ? "Kapton foil colour" : "Mylar foil colour";
    normal.name="Foil normal"; mr.name="Foil metal-rough";
    for (auto* i:{&colour,&normal,&mr}) { i->width=c.w; i->height=c.h; i->rgba.clear(); i->rgba.reserve(size_t(c.w)*c.h*4); }
    for (size_t k=0;k<size_t(c.w)*c.h;++k) {
        const float lum=(.3f*c.px[k*4]+.59f*c.px[k*4+1]+.11f*c.px[k*4+2])/255.f;
        // Nearly flat amber: the folds come from the normals, not from painted shade.
        const float s=.78f+.35f*lum;
        auto b=[](float v) { return uint8_t(std::lround(255*std::clamp(v,0.f,1.f))); };
        if (gold) colour.rgba.insert(colour.rgba.end(),{b(.88f*s),b(.60f*s),b(.19f*s),255});
        else colour.rgba.insert(colour.rgba.end(),{b(.80f*s),b(.80f*s),b(.82f*s),255});
        normal.rgba.insert(normal.rgba.end(),{n.px[k*4],n.px[k*4+1],n.px[k*4+2],255});
        const uint8_t metal=hasMetal && me.w==c.w ? me.px[k*4] : 255;
        mr.rgba.insert(mr.rgba.end(),{255,uint8_t(std::min<int>(255,int(ro.px[k*4])*8/10)),uint8_t(metal),255});
    }
    return true;
}
} // namespace lunar::craft::tex

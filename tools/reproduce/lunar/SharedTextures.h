// GPU-TWIN: exempt — texture ownership, no simulation.
//
// One GPU copy of every generated texture that several models use: the foil
// and paint maps of the craft, the regolith normal and pigment maps and the breccia maps.
// A model carries an empty image with the map's name; upload() makes the maps
// on first use and lends their handles to the model. The library outlives
// the models and owns the textures, so releasing a model keeps them.
#pragma once
#include "engine/render/Model.h"
#include "LunarChart.h"
#include <cstdio>
#include <cstdlib>

#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lunar::shared {
namespace r=aiverse::render;
namespace gfx=aiverse::gfx;

class Library {
    struct Set { std::function<std::vector<r::Image>()> make; std::vector<r::Image> images; };
    std::map<std::string,Set> sets;
    std::mutex lock;   // models are prepared on worker threads
    static constexpr const char* scheme="shared:";
public:
    static Library& get() { static Library library; return library; }
    // An image without pixels that stands for map `index` of the set `key`.
    template<class Make>
    r::Image reference(const std::string& key,size_t index,Make&& make) {
        std::lock_guard<std::mutex> guard(lock);
        auto& set=sets[key];
        if (!set.make) set.make=std::forward<Make>(make);
        r::Image image;
        image.name=scheme+std::to_string(index)+":"+key;
        return image;
    }
    // Main thread only. Replaces r::uploadModel for models with references.
    bool upload(gfx::Device& dev,r::Model& model) {
        for (auto& image:model.images) {
            if (image.tex.valid()) continue;
            if (image.name.rfind(scheme,0)!=0) {
                // Imported spacecraft decals have their own UVs and may
                // include alpha. Never reinterpret a non-base texture.
                const size_t index=size_t(&image-model.images.data());
                const bool base=std::any_of(model.materials.begin(),model.materials.end(),
                    [&](const auto& m){return m.baseTex==int(index);});
                if (base && image.width>0 && image.height>0 && image.rgba.size()==size_t(image.width)*image.height*4 &&
                    !image.compressed && !terrain::detail::uploadChart(dev,image,false,true)) return false;
                continue;
            }
            const size_t from=std::char_traits<char>::length(scheme),colon=image.name.find(':',from);
            const size_t index=size_t(std::stoul(image.name.substr(from,colon-from)));
            std::lock_guard<std::mutex> guard(lock);
            const auto at=sets.find(image.name.substr(colon+1));
            if (at==sets.end()) return false;
            auto& set=at->second;
            if (set.images.empty()) {
                const char* rgba=std::getenv("GENESIS_LUNAR_AGGREGATE_RGBA");
                const bool aggregate=at->first=="aggregate" && !(rgba && std::string_view(rgba)=="1");
                if (aggregate) set.images.resize(1);
                else set.images=set.make();
                for (size_t slot=0;slot<set.images.size();++slot) {
                    auto& map=set.images[slot];
                    // The aggregate drives analytic grains with an ordinary
                    // tangent-space normal map, not a derived height field.
                    // Keep the control path available for pixel comparisons.
                    const bool craft=at->first.starts_with("craft finish ");
                    if (aggregate) {
                        auto generate=[&] {
                            auto maps=set.make();
                            if (maps.size()!=1) return false;
                            map=std::move(maps.front());
                            map.repeat=true;
                            return true;
                        };
                        if (!terrain::detail::cachedChart(dev,map,"aggregate-v2",4096,true,false,
                                                         false,generate,true)) { set.images.clear(); return false; }
                        std::printf("Lunar aggregate: %dx%d compressed=%d normalXY=%d\n",
                            map.width,map.height,int(map.gpuCompressed),int(map.gpuNormalXY));
                    } else if (craft || at->first=="breccia" || at->first=="surface pigment") {
                        bool alpha=false;
                        for (size_t k=3;k<map.rgba.size();k+=4)
                            if (map.rgba[k]!=255) { alpha=true; break; }
                        if (!terrain::detail::uploadChart(dev,map,slot==1,alpha,slot==2)) return false;
                        std::printf("Lunar material: %s %dx%d compressed=%d normalXY=%d\n",
                            map.name.c_str(),map.width,map.height,int(map.gpuCompressed),int(map.gpuNormalXY));
                    } else {
                        if (!r::uploadStandaloneImage(dev,map)) return false;
                        std::vector<uint8_t>{}.swap(map.rgba);
                    }
                }
            }
            if (index>=set.images.size()) return false;
            image=set.images[index];
            image.borrowedTexture=true;
        }
        return r::uploadModel(dev,model);
    }
    // Called after the last spacecraft borrower is released on return
    // to Copernicus. Keep the aggregate and breccia library resident.
    void releaseCraft(gfx::Device& dev) {
        std::lock_guard<std::mutex> guard(lock);
        for (auto it=sets.begin();it!=sets.end();) {
            if (!it->first.starts_with("craft finish ")) { ++it; continue; }
            for (auto& map:it->second.images)
                if (map.tex.valid()) dev.destroyTexture(map.tex);
            it=sets.erase(it);
        }
    }
    // After every model that borrows from the library is released.
    void shutdown(gfx::Device& dev) {
        std::lock_guard<std::mutex> guard(lock);
        for (auto& [key,set]:sets)
            for (auto& map:set.images) if (map.tex.valid()) dev.destroyTexture(map.tex);
        sets.clear();
    }
};
} // namespace lunar::shared

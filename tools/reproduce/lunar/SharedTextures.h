// GPU-TWIN: exempt — texture ownership, no simulation.
//
// One GPU copy of every generated texture that several models use: the foil
// and paint maps of the craft, the regolith normal map and the breccia maps.
// A model carries an empty image with the map's name; upload() makes the maps
// on first use and lends their handles to the model. The library outlives
// the models and owns the textures, so releasing a model keeps them.
#pragma once
#include "engine/render/Model.h"

#include <functional>
#include <map>
#include <mutex>
#include <string>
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
            if (image.tex.valid() || image.name.rfind(scheme,0)!=0) continue;
            const size_t from=std::char_traits<char>::length(scheme),colon=image.name.find(':',from);
            const size_t index=size_t(std::stoul(image.name.substr(from,colon-from)));
            std::lock_guard<std::mutex> guard(lock);
            const auto at=sets.find(image.name.substr(colon+1));
            if (at==sets.end()) return false;
            auto& set=at->second;
            if (set.images.empty()) {
                set.images=set.make();
                for (auto& map:set.images) {
                    if (!r::uploadStandaloneImage(dev,map)) return false;
                    std::vector<uint8_t>{}.swap(map.rgba);
                }
            }
            if (index>=set.images.size()) return false;
            image=set.images[index];
            image.borrowedTexture=true;
        }
        return r::uploadModel(dev,model);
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

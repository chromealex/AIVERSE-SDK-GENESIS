#pragma once
// Pictures packed for the cards of phones: ETC2 with eight bits of alpha, a quarter of the memory. tools/world/etc.py makes the files, a worker
// opens them, and they reach the card without ever being unpacked in the engine's heap, which never gets smaller.
//
//   bytes of a picture: all levels of a square, from `side` to one texel
//   EtcStack: layers of two arrays (look and form) that come one by one. The engine cannot write into a packed texture, so both arrays are made anew
//   from what is here, at most every second and a half, and once more when all have come; the bytes go then.
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace genesis::world {

inline bool etcFits(const aiverse::gfx::Device& dev) { return dev.supports(aiverse::gfx::PixelFormat::ETC2_RGBA8); }
inline std::size_t etcLevel(int n) { const std::size_t b=std::size_t(std::max(n,1)+3)/4; return b*b*16; }
inline std::size_t etcSize(int side) { std::size_t all=0; for (int n=side;n;n/=2) all+=etcLevel(n); return all; }

/// One picture with its levels; no texture if the bytes are not one. BC7 has squares of the same size.
inline aiverse::gfx::TextureHandle etcPicture(aiverse::gfx::Device& dev, int side, const std::uint8_t* bytes, std::size_t size, bool repeat, const char* label, aiverse::gfx::PixelFormat format=aiverse::gfx::PixelFormat::ETC2_RGBA8) {
    if (side<1 || size!=etcSize(side)) return {};
    std::vector<const void*> at; std::vector<std::size_t> sizes; for (int n=side;n;n/=2) { at.push_back(bytes); sizes.push_back(etcLevel(n)); bytes+=etcLevel(n); }
    aiverse::gfx::TextureDesc d; d.width=d.height=side; d.format=format; d.repeat=repeat; d.levelCount=d.mipLevels=int(at.size()); d.levelData=at.data(); d.levelSize=sizes.data(); d.label=label; return dev.createTexture(d);
}

/// Binds one of a pair of arrays: through its view and sampler, and a packed one as it is, for the engine's WebGL makes no view of a packed texture.
inline void etcBind(aiverse::gfx::Device& dev, int slot, aiverse::gfx::TextureHandle sheet, aiverse::gfx::TextureViewHandle view, aiverse::gfx::SamplerHandle sampler) { if (view.valid()) dev.bindTextureView(slot,view,sampler); else dev.setTexture(slot,sheet); }

class EtcStack {
public:
    /// Forgets what came; the textures are the owner's.
    void start(int side, int layers) { side_=side; part_.assign(std::size_t(layers),{}); fresh_=false; }
    void stop() { part_.clear(); part_.shrink_to_fit(); fresh_=false; }
    bool on() const { return !part_.empty(); }
    /// Look, then form.
    bool put(int layer, const std::uint8_t* bytes, std::size_t size) {
        if (layer<0 || layer>=int(part_.size()) || size!=2*etcSize(side_)) return false;
        part_[std::size_t(layer)].assign(bytes,bytes+size); fresh_=true; return true;
    }
    bool due(double now, bool whole) const { return fresh_ && (whole || now-built_>1.5); }
    /// Both arrays anew; a layer that has not come is black. Views of the arrays before are the owner's to destroy first.
    bool build(aiverse::gfx::Device& dev, double now, aiverse::gfx::TextureHandle* sheet, const char* label) {
        namespace gfx=aiverse::gfx; built_=now; fresh_=false; int levels=0; for (int n=side_;n;n/=2) ++levels;
        std::vector<std::uint8_t> all(etcSize(side_)*part_.size());
        for (int i=0;i<2;++i) {
            std::vector<const void*> at; std::vector<std::size_t> sizes; std::size_t from=std::size_t(i)*etcSize(side_), to=0;
            for (int n=side_;n;n/=2) {
                const std::size_t b=etcLevel(n); at.push_back(all.data()+to); sizes.push_back(b*part_.size());
                for (const auto& p:part_) { if (p.empty()) std::memset(all.data()+to,0,b); else std::memcpy(all.data()+to,p.data()+from,b); to+=b; }
                from+=b;
            }
            gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture2DArray; d.width=d.height=side_; d.arrayLayers=int(part_.size()); d.format=gfx::PixelFormat::ETC2_RGBA8; d.repeat=true; d.levelCount=d.mipLevels=levels; d.levelData=at.data(); d.levelSize=sizes.data(); d.label=label;
            const auto t=dev.createTexture(d); if (!t.valid()) return false;
            if (sheet[i].valid()) dev.destroyTexture(sheet[i]); sheet[i]=t;
        }
        return true;
    }
private:
    int side_=0; bool fresh_=false; double built_=-1e9; std::vector<std::vector<std::uint8_t>> part_;
};

}

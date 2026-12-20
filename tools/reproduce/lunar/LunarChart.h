// GPU-TWIN: exempt — presentation asset import using the engine BC encoder.
#pragma once
#include "engine/render/Model.h"
#include "engine/render/TextureBcEncode.h"
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

namespace lunar::terrain::detail {
namespace r=aiverse::render;
namespace gfx=aiverse::gfx;

// Tile the input on block boundaries so the engine's bounded encoder handles
// full orbital charts. Generate each mip across the whole chart before tiling.
inline std::vector<uint8_t> chartBlocks(std::span<const uint8_t> pixels,int w,int h,
                                        r::bc_encode::Format format) {
    namespace bc=r::bc_encode;
    if (w<=0 || h<=0 || pixels.size()!=size_t(w)*h*4) throw std::invalid_argument("invalid lunar chart");
    const int stride=((w+3)/4)*bc::bytes(format);
    std::vector<uint8_t> blocks(size_t(stride)*((h+3)/4));
    std::vector<uint8_t> tile;
    for (int y=0;y<h;y+=1024) for (int x=0;x<w;x+=1024) {
        const int tw=std::min(w-x,1024),th=std::min(h-y,1024);
        tile.resize(size_t(tw)*th*4);
        for (int j=0;j<th;++j)
            std::copy_n(pixels.data()+4*(size_t(y+j)*w+x),tw*4,tile.data()+4*j*tw);
        const auto encoded=bc::encodeLevel(tile,tw,th,format);
        const int row=((tw+3)/4)*bc::bytes(format);
        for (int j=0;j<(th+3)/4;++j)
            std::copy_n(encoded.data()+j*row,row,blocks.data()+size_t(y/4+j)*stride+(x/4)*bc::bytes(format));
    }
    return blocks;
}

inline void encodeChart(r::Image& image,bool normal,bool alpha,bool linear) {
    namespace bc=r::bc_encode;
    const auto format=normal ? bc::Format::BC5 : alpha ? bc::Format::BC3 : bc::Format::BC1;
    auto& c=*(image.compressed=std::make_shared<r::CompressedImage>());
    c.width=image.width;
    c.height=image.height;
    c.format=normal ? r::BlockFormat::BC5 : alpha ? r::BlockFormat::BC3 : r::BlockFormat::BC1;
    if (normal) image.name+="_normal_bc5.dds"; // Model.cpp normal XY contract
    int w=c.width,h=c.height;
    std::vector<uint8_t> mip;
    std::span<const uint8_t> pixels=image.rgba;
    for (;;) {
        c.levels.push_back(chartBlocks(pixels,w,h,format));
        if (w==1 && h==1) break;
        mip=bc::nextMip(pixels,w,h,!normal && !linear,normal);
        pixels=mip;
        w=std::max(1,w/2); h=std::max(1,h/2);
    }
}

inline bool uploadChart(gfx::Device& dev,r::Image& image,bool normal,bool alpha=false,bool linear=false) {
    namespace bc=r::bc_encode;
    const auto pf=normal ? gfx::PixelFormat::BC5 : alpha ? gfx::PixelFormat::BC3 : gfx::PixelFormat::BC1;
    if (dev.supports(pf) && !image.compressed) encodeChart(image,normal,alpha,linear);
    if (!r::uploadStandaloneImage(dev,image)) return false;
    image.compressed.reset();
    std::vector<uint8_t>().swap(image.rgba);
    return true;
}

// Fixed slots, one per authored field or basin variant. No allocation sizes
// come from the file. The largest possible payload is a 4096² BC5 mip chain.
namespace chart_cache {
namespace fs=std::filesystem;
constexpr int maxSide=4096;
constexpr uint64_t maxBytes=24ull<<20;
constexpr uint64_t seed=14695981039346656037ull;
inline uint64_t mix(uint64_t hash,const void* bytes,size_t size) {
    const auto* p=static_cast<const uint8_t*>(bytes);
    for (size_t i=0;i<size;++i) hash=(hash^p[i])*1099511628211ull;
    return hash;
}

inline bool signature(const fs::path& source,int side,r::BlockFormat fmt,bool relief,uint64_t& key) {
    // Bump when changing the filters, scale selection or engine encoder.
    constexpr std::string_view version="genesis-chart-bc-1";
    key=mix(seed,version.data(),version.size());
    const auto name=source.filename().string();
    key=mix(key,name.data(),name.size());
    key=mix(key,&side,sizeof(side));
    key=mix(key,&fmt,sizeof(fmt));
    key=mix(key,&relief,sizeof(relief));
    std::ifstream input(source,std::ios::binary);
    if (!input) return false;
    std::array<char,32768> buf;
    while (input.read(buf.data(),buf.size()) || input.gcount())
        key=mix(key,buf.data(),size_t(input.gcount()));
    return input.eof() && !input.bad();
}

inline bool read(std::istream& in,uint64_t key,int side,r::BlockFormat fmt,r::CompressedImage& out) {
    uint64_t stored=0;
    if (side<1 || side>maxSide || !in.read(reinterpret_cast<char*>(&stored),sizeof(stored)) || stored!=key)
        return false;
    r::CompressedImage decoded;
    decoded.width=decoded.height=side;
    decoded.format=fmt;
    uint64_t checksum=key;
    for (int n=side;;n/=2) {
        const size_t blocks=(n+3)/4;
        auto& payload=decoded.levels.emplace_back(blocks*blocks*(fmt==r::BlockFormat::BC1 ? 8:16));
        if (!in.read(reinterpret_cast<char*>(payload.data()),std::streamsize(payload.size()))) return false;
        checksum=mix(checksum,payload.data(),payload.size());
        if (n==1) break;
    }
    if (!in.read(reinterpret_cast<char*>(&stored),sizeof(stored)) || checksum!=stored ||
        in.peek()!=EOF || in.bad()) return false;
    out=std::move(decoded);
    return true;
}

inline bool write(std::ostream& out,uint64_t key,const r::CompressedImage& data) {
    uint64_t checksum=key;
    out.write(reinterpret_cast<const char*>(&key),sizeof(key));
    for (const auto& payload:data.levels) {
        checksum=mix(checksum,payload.data(),payload.size());
        out.write(reinterpret_cast<const char*>(payload.data()),std::streamsize(payload.size()));
    }
    return bool(out.write(reinterpret_cast<const char*>(&checksum),sizeof(checksum)));
}

inline void publish(const fs::path& slot,uint64_t key,const r::CompressedImage& data) {
    std::error_code ec;
    fs::create_directories(slot.parent_path(),ec);
    auto staging=slot;
    staging+=".building";
    if (ec || !fs::create_directory(staging,ec)) return; // a concurrent writer wins
    const auto tmp=staging/"payload";
    std::ofstream out(tmp,std::ios::binary);
    const bool ready=out && write(out,key,data);
    out.close();
    if (ready && out) fs::rename(tmp,slot,ec);
    if (!ready || !out || ec) fs::remove(tmp,ec);
    fs::remove(staging,ec);
}
} // namespace chart_cache

template<class Load>
bool cachedChart(gfx::Device& dev,r::Image& image,const std::filesystem::path& source,
                 int side,bool normal,bool basin,bool relief,Load load,bool procedural=false) {
    namespace fs=std::filesystem;
    const auto* cache=std::getenv("GENESIS_LUNAR_CACHE");
    const auto pf=normal ? gfx::PixelFormat::BC5 : basin ? gfx::PixelFormat::BC3 : gfx::PixelFormat::BC1;
    const auto fmt=normal ? r::BlockFormat::BC5 : basin ? r::BlockFormat::BC3 : r::BlockFormat::BC1;
    // Procedural inputs supply a versioned generator name rather than a JPEG.
    uint64_t key=0;
    const auto name=source.filename().string();
    if (procedural) key=chart_cache::mix(chart_cache::seed,name.data(),name.size());
    if (!cache || !*cache || side<1 || side>chart_cache::maxSide || !dev.supports(pf) ||
        (!procedural && !chart_cache::signature(source,side,fmt,relief,key)))
        return load() && uploadChart(dev,image,normal,basin);

    const auto slot=fs::path(cache)/"charts"/(name+(basin && side==1024 ? ".far.bc":".bc"));
    std::error_code ec;
    if (fs::is_regular_file(fs::symlink_status(slot,ec)) && fs::file_size(slot,ec)<=chart_cache::maxBytes && !ec) {
        std::ifstream input(slot,std::ios::binary);
        auto decoded=std::make_shared<r::CompressedImage>();
        if (input && chart_cache::read(input,key,side,fmt,*decoded)) {
            image.width=image.height=side;
            image.name=name+(normal ? "_normal_bc5.dds":"");
            image.repeat=procedural;
            image.compressed=std::move(decoded);
            if (uploadChart(dev,image,normal,basin)) return true;
            image={};
        }
    }
    if (!load()) return false;
    if (image.width==side && image.height==side) {
        encodeChart(image,normal,basin,false);
        chart_cache::publish(slot,key,*image.compressed);
    }
    return uploadChart(dev,image,normal,basin);
}
} // namespace lunar::terrain::detail

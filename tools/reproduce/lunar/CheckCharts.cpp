// cmake --build "$BUILD_ROOT" --target genesis_lunar_charts
// "$BUILD_ROOT/genesis_lunar_charts"
#include "Terrain.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
namespace chart=lunar::terrain::detail;
namespace bc=aiverse::render::bc_encode;

auto fixture(int w,int h) {
    std::vector<uint8_t> pixels(size_t(w)*h*4);
    // Non-periodic over 1024-pixel tile boundaries, including alpha.
    uint32_t state=934513;
    for (auto& sample:pixels) {
        state=state*1664525u+1013904223u;
        sample=uint8_t(state>>24);
    }
    return pixels;
}

void filter(int w,int h,int radius) {
    const auto src=fixture(w,h);
    aiverse::render::Image image;
    image.width=w;
    image.height=h;
    image.rgba=src;
    chart::highPass(image,radius);
    auto expected=src;
    for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
        const size_t p=4*size_t(j*w+i);
        for (int c=0;c<2;++c) {
            int sum=0,count=0;
            for (int y=std::max(0,j-radius);y<=std::min(j+radius,h-1);++y)
                for (int x=std::max(0,i-radius);x<=std::min(i+radius,w-1);++x) {
                    sum+=src[4*size_t(y*w+x)+c];
                    ++count;
                }
            const double value=128+src[p+c]-double(sum)/count;
            expected[p+c]=uint8_t(std::clamp(std::lround(value),0L,255L));
        }
        const double x=expected[p]/127.5-1,y=expected[p+1]/127.5-1;
        expected[p+2]=uint8_t(std::lround(127.5+127.5*std::sqrt(std::max(0.,1-x*x-y*y))));
    }
    if (image.rgba!=expected) throw std::runtime_error("highPass differs from clipped box reference");
}

void blocks(int w,int h) {
    const auto pixels=fixture(w,h);
    for (auto fmt:{bc::Format::BC1,bc::Format::BC3,bc::Format::BC5}) {
        const auto actual=chart::chartBlocks(pixels,w,h,fmt);
        // The engine caps encodeLevel at 1024 per axis. Independently
        // encode each clipped edge block in global row-major order.
        size_t offset=0;
        for (int y=0;y<h;y+=4) for (int x=0;x<w;x+=4) {
            const int dx=std::min(4,w-x),dy=std::min(4,h-y);
            std::array<uint8_t,64> tile{};
            for (int j=0;j<dy;++j)
                std::copy_n(pixels.data()+4*((y+j)*w+x),4*dx,tile.data()+4*j*dx);
            const auto block=bc::encodeLevel(std::span<const uint8_t>(tile.data(),size_t(4*dx*dy)),dx,dy,fmt);
            if (offset+block.size()>actual.size() || !std::equal(block.begin(),block.end(),actual.begin()+offset))
                throw std::runtime_error("chartBlocks mismatch in row-major BC payload");
            offset+=block.size();
        }
        if (offset!=actual.size()) throw std::runtime_error("unexpected BC payload length");
    }
}
void cache() {
    namespace cc=chart::chart_cache;
    for (auto format:{bc::Format::BC1,bc::Format::BC3,bc::Format::BC5}) {
        aiverse::render::Image source;
        source.width=source.height=9;
        source.rgba=fixture(9,9);
        chart::encodeChart(source,format==bc::Format::BC5,format==bc::Format::BC3,false);
        const auto& encoded=*source.compressed;
        std::ostringstream stream;
        if (!cc::write(stream,77,encoded)) throw std::runtime_error("cache serialization failed");
        const auto bytes=stream.str();
        auto check=[&](const std::string& data,uint64_t key,int side,bool good=false) {
            std::istringstream input(data);
            aiverse::render::CompressedImage got;
            if (cc::read(input,key,side,encoded.format,got)!=good ||
                (good && (got.width!=side || got.height!=side || got.format!=encoded.format ||
                          got.levels!=encoded.levels)) || (!good && !got.levels.empty()))
                throw std::runtime_error("cache validation failed");
        };
        check(bytes,77,9,true);
        check(bytes,78,9);
        check(bytes,77,cc::maxSide+1);
        check(bytes.substr(0,bytes.size()-1),77,9);
        check(bytes+"x",77,9);
        auto damaged=bytes;
        damaged[sizeof(uint64_t)]^=1;
        check(damaged,77,9);
    }
}
// Select the CPU reference and the streaming layout directly. Neither
// path reads the flight host's environment switch or uploads GPU resources.
void fragments() {
    namespace r=aiverse::render;
    lunar::regolith::Patch reference,split;
    if (!reference.prepare() || !split.prepare(true) || !reference.fragments.empty() ||
        split.fragments.empty() || split.stones.size()!=reference.stones.size() ||
        split.model->vertices.size()>=reference.model->vertices.size())
        throw std::runtime_error("invalid deferred fragment layout");
    size_t cursor=0;
    auto compare=[&](const r::Model& part) {
        // ModelVertex is a packed 60-byte shader record. Include the ground
        // vertex colours so any difference in contact shading also fails.
        for (const auto index:part.indices) {
            const auto& expected=reference.model->vertices.at(reference.model->indices.at(cursor++));
            if (std::memcmp(&part.vertices.at(index),&expected,sizeof(r::ModelVertex))!=0)
                throw std::runtime_error("fragment triangle or chart changed");
        }
    };
    compare(*split.model);
    size_t next=split.fragments.front().begin;
    for (auto& batch:split.fragments) {
        if (batch.mesh || batch.begin!=next || batch.end<=next || batch.end>split.stones.size())
            throw std::runtime_error("bad fragment range or unexpected residency");
        float maxDiameter=0;
        for (;next<batch.end;++next) {
            const auto& f=split.stones[next];
            if (!split.detailed(f)) throw std::runtime_error("ordinary stone deferred");
            maxDiameter=std::max(maxDiameter,f.diameter);
        }
        if (maxDiameter!=batch.largest) throw std::runtime_error("wrong projected diameter bound");
        const auto start=cursor;
        for (int attempt=0;attempt<2;++attempt) {
            cursor=start;
            if (!split.buildFragments(batch)) throw std::runtime_error("fragment build failed");
            compare(*batch.mesh);
            batch.mesh.reset();
        }
    }
    if (cursor!=reference.model->indices.size() || next!=split.stones.size())
        throw std::runtime_error("incomplete fragment stream");
    std::printf("Lunar fragments: %zu batches, %zu indexed vertices identical on both builds\n",
                split.fragments.size(),cursor);
}
} // namespace

int aiverseMain(int,char**) {
    try {
        for (auto [w,h]:{std::pair{1,1},{1,17},{23,1},{5,3},{13,13},{31,27},{1025,7}})
            for (int radius:{0,1,6}) filter(w,h,radius);
        for (auto [w,h]:{std::pair{1,1},{3,5},{1024,4},{2051,7},{5,1027},{1025,1031}})
            blocks(w,h);
        try {
            chart::chartBlocks(fixture(3,3),3,4,bc::Format::BC1);
            throw std::runtime_error("short RGBA image accepted");
        } catch (const std::invalid_argument&) {}
        cache();
        fragments();
        std::puts("Lunar charts passed: 3 cache round trips, 15 rejected entries, 21 box filters, 18 BC layouts, truncated image rejected");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Lunar charts failed: %s\n",e.what());
        return 1;
    }
}

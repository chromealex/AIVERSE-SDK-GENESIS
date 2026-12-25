// GPU-TWIN: exempt — IndexedDB transport for the engine STRATA selection
// and immutable GLES index residency APIs. Not a second hierarchy builder.
#pragma once
#include "engine/render/StrataPortableRender.h"
#include "engine/render/StrataCooked.h"
#include <emscripten.h>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <span>
#include <vector>

namespace lunar::flight {
namespace ws = aiverse::render::strata;

struct WebIndexPages {
    using Word=uint32_t;
    static constexpr Word invalid=ws::invalidNode;
    static constexpr Word magic=0x53545031;
    static constexpr size_t extraBytes=48u<<20;
    static Word checksum(std::span<const Word> data) {
        Word h=2166136261u;
        for (auto v:data) h=(h^v)*16777619u;
        return h;
    }

    // One disk record contains all direct children of one node. Root
    // payload is inseparable from the hierarchy. No source geometry or
    // backend handles are persisted. Worker and canvas share one WASM ABI.
    static void publish(const ws::ModelAsset& source,const ws::CookKey& key) {
        if (source.primitives.size()!=1 || !source.skipped.empty()) return;
        const auto& p=source.primitives.front();
        const auto& g=p.geometry;
        const Word count=Word(g.nodes.size());
        std::vector<Word> words{magic,Word(key.signature),Word(key.signature>>32),
            p.material,count,Word(g.roots.size()),Word(g.seamCertified),Word(source.sourceSeamsCertified)};
        std::vector<Word> payload,offsets(count+1),address(count);
        auto push=[&](Word id) {
            const auto& n=g.nodes[id];
            address[id]=Word(payload.size());
            const auto start=g.indices.begin()+n.firstIndex;
            payload.insert(payload.end(),start,start+n.indexCount);
        };
        for (auto r:g.roots) push(r);
        for (Word i=0;i<count;++i) {
            offsets[i]=Word(payload.size());
            const auto& n=g.nodes[i];
            for (Word j=0;j<n.childCount;++j) push(n.firstChild+j);
        }
        offsets.back()=Word(payload.size());
        for (Word i=0;i<count;++i) {
            const auto& n=g.nodes[i];
            words.insert(words.end(),{n.firstChild,n.childCount,address[i],n.indexCount,
                std::bit_cast<Word>(n.geometricError),checksum(std::span(payload).subspan(
                    offsets[i],offsets[i+1]-offsets[i]))});
            for (float v:g.bounds[i].min) words.push_back(std::bit_cast<Word>(v));
            for (float v:g.bounds[i].max) words.push_back(std::bit_cast<Word>(v));
        }
        words.insert(words.end(),offsets.begin(),offsets.end());
        words.insert(words.end(),g.roots.begin(),g.roots.end());
        words.insert(words.end(),payload.begin(),payload.begin()+offsets.front());
        words.push_back(checksum(words));
        EM_ASM({
            Module['savePages'](HEAPU32.slice($0>>>2,($0>>>2)+$1),
                                HEAPU32.subarray($2>>>2,($2>>>2)+$3),
                                HEAPU32.subarray($4>>>2,($4>>>2)+$5));
        },words.data(),words.size(),payload.data(),payload.size(),offsets.data(),offsets.size());
    }

    std::vector<Word> offsets,hashes,parent,order;
    std::vector<Word> previous,expires;
    std::vector<uint8_t> have,want,published;
    std::vector<ws::IndexDemand> demands;
    size_t budget=0;
    Word ceiling=0,repacks=0;
    double nextRepack=0;
    bool deferred=false;
    std::vector<ws::IndexDemand> loaded;
    std::vector<uint8_t> next;

    bool load(std::span<const Word> data,const ws::CookKey& key,ws::ModelAsset& asset) {
        if (data.size()<10 || data[0]!=magic || data[1]!=Word(key.signature) ||
            data[2]!=Word(key.signature>>32) || data.back()!=checksum(data.first(data.size()-1))) return false;
        const Word count=data[4],roots=data[5];
        if (!count || count>1000000 || !roots || roots>count || data.size()<10+count*13+roots)
            return false;
        auto& p=asset.primitives.emplace_back();
        p.material=data[3];
        auto& g=p.geometry;
        g.seamCertified=data[6]!=0;
        asset.sourceSeamsCertified=data[7]!=0;
        g.nodes.resize(count); g.bounds.resize(count); hashes.resize(count);
        expires.resize(count); parent.assign(count,invalid); have.resize(count); want.resize(count); published.resize(count);
        size_t at=8;
        auto scalar=[&]{ return std::bit_cast<float>(data[at++]); };
        for (Word i=0;i<count;++i) {
            auto& n=g.nodes[i];
            n.firstChild=data[at++]; n.childCount=data[at++];
            n.firstIndex=data[at++]; n.indexCount=data[at++];
            n.geometricError=scalar(); hashes[i]=data[at++];
            n.materialGroup=p.material; n.resident=true;
            for (float& x:g.bounds[i].min) x=scalar();
            for (float& x:g.bounds[i].max) x=scalar();
            if (n.childCount && (n.firstChild>=count || n.childCount>count-n.firstChild)) return false;
            for (Word j=0;j<n.childCount;++j) parent[n.firstChild+j]=i;
        }
        offsets.assign(data.begin()+at,data.begin()+at+count+1); at+=count+1;
        g.roots.assign(data.begin()+at,data.begin()+at+roots); at+=roots;
        if (offsets.back()>48000000 || at+offsets.front()+1!=data.size() ||
            !std::is_sorted(offsets.begin(),offsets.end()) || !ws::validate(g.nodes,g.roots)) return false;
        Word cursor=0;
        auto spanValid=[&](Word id) {
            const auto& n=g.nodes[id];
            if (n.firstIndex!=cursor || n.indexCount>offsets.back()-cursor) return false;
            cursor+=n.indexCount;
            return true;
        };
        for (auto root:g.roots) if (!spanValid(root)) return false;
        for (Word i=0;i<count;++i) {
            if (cursor!=offsets[i]) return false;
            const auto& n=g.nodes[i];
            for (Word j=0;j<n.childCount;++j) if (!spanValid(n.firstChild+j)) return false;
        }
        if (cursor!=offsets.back()) return false;
        // GLES repacks from the immutable logical offsets. Reserve the
        // address space, but populate only pinned roots and requested sibling
        // pages. Unloaded entries are never submitted to updateResidency.
        g.indices.resize(cursor);
        std::copy_n(data.begin()+at,offsets.front(),g.indices.begin());
        budget=std::min(cursor*sizeof(Word),offsets.front()*sizeof(Word)+extraBytes);
        ceiling=Word(key.vertexCount);
        return true;
    }

    bool request(unsigned tag) {
        // The engine has already tested these paths against the view and
        // projected error. Request parents first, in complete sibling groups.
        std::vector<Word> path,missing;
        size_t bytes=0,unavailable=0;
        bool rootsComplete=true;
        const Word epoch=Word(emscripten_get_now()/250.);
        for (const auto& demand:demands) {
            path.clear();
            for (Word p=parent[demand.node];p!=invalid && !want[p];p=parent[p]) path.push_back(p);
            for (auto it=path.rbegin();it!=path.rend();++it) {
                const Word p=*it;
                const size_t cost=(offsets[p+1]-offsets[p])*sizeof(Word);
                if (bytes+cost>extraBytes) {
                    rootsComplete=false;
                    break;
                }
                bytes+=cost;
                want[p]=1;
                order.push_back(p);
                expires[p]=epoch+3;
                if (!published[p]) {
                    unavailable+=cost;
                    if (parent[p]==invalid) rootsComplete=false;
                }
                if (!have[p]) missing.push_back(p);
            }
        }
        EM_ASM({
            Module['demandPages']($0,HEAPU32.subarray($1>>>2,($1>>>2)+$2));
        },tag,missing.data(),missing.size());
        // Preserve the last visible paths for two full quarter-second
        // intervals. Quantized expiry batches GLES repacks on the way out.
        // Never displace a newly visible path or keep an orphan child.
        const bool covered=rootsComplete && unavailable*50<=bytes;
        for (Word p:previous) {
            if (want[p] || !published[p] || epoch>=expires[p] ||
                (parent[p]!=invalid && !want[parent[p]])) continue;
            const size_t cost=(offsets[p+1]-offsets[p])*sizeof(Word);
            if (bytes+cost>extraBytes) continue;
            bytes+=cost;
            order.push_back(p);
            want[p]=1;
        }
        return covered;
    }

    // Only at the next submission boundary, before any draws. A missing
    // ancestor suppresses its entire branch until the complete path arrives.
    bool commit(unsigned tag,ws::Asset& g,ws::PortableSource& stream,std::string& why) {
        if (order.empty()) EM_ASM({Module['demandPages']($0,[]);},tag);
        for (Word i=0;i<have.size();++i) if (have[i] && !want[i] && !published[i]) {
            std::fill(g.indices.begin()+offsets[i],g.indices.begin()+offsets[i+1],0u);
            have[i]=0;
        }
        loaded.clear();
        next.assign(have.size(),0);
        Word resident=0;
        for (Word p:order) {
            auto data=std::span(g.indices).subspan(offsets[p],offsets[p+1]-offsets[p]);
            if (!have[p] && EM_ASM_INT({
                const page=Module['takePage']($0,$1,$3);
                if (!page) return 0;
                HEAPU32.set(page,$2>>>2);
                return 1;
            },tag,p,data.data(),data.size())) {
                if (checksum(data)!=hashes[p] ||
                    std::any_of(data.begin(),data.end(),[&](Word i){return i>=ceiling;})) {
                    why="invalid index page";
                    return false;
                }
                have[p]=1;
            }
            if (!have[p]) continue;
            ++resident;
            if (parent[p]!=invalid && !next[parent[p]]) continue;
            next[p]=1;
            loaded.push_back({0,g.nodes[p].firstChild,2.f});
        }
        // GLES replaces the entire immutable index buffer on each change.
        // Batch arriving pages and camera changes, keeping the previous GPU
        // cut or the original mesh visible between submission boundaries.
        // Preserve the published CPU spans until the GPU selection changes:
        // the GLES compact draw can still reference them between repacks.
        deferred=next!=published;
        if (deferred && emscripten_get_now()>=nextRepack) {
            deferred=false;
            if (!stream.updateResidency(loaded,&why)) return false;
            published.swap(next);
            ++repacks;
            nextRepack=emscripten_get_now()+200.;
        }
        const auto* stats=stream.residencyStats();
        EM_ASM({
            Module['reportPages']($0,$1,$2,$3,$4,$5,$6);
        },tag,resident,stats->residentNodes,Word(stats->activeBytes),Word(stats->budgetBytes),
          Word(stats->pinnedRootBytes),repacks);
        demands.clear();
        previous.swap(order);
        order.clear();
        std::fill(want.begin(),want.end(),0);
        return true;
    }
};
}

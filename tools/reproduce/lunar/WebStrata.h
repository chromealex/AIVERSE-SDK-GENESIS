// GPU-TWIN: exempt — static mesh transfer and AIVERSE STRATA host lifecycle.
#pragma once
#include "engine/render/StrataPortableRender.h"
#include "WebIndexPages.h"
#include "WebBudget.h"
#include "engine/render/Renderer3D.h"
#include <emscripten.h>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>

namespace lunar::flight {


// Both endpoints use the very same WASM module. Only immutable source data
// crosses the worker boundary. No GL handles, draw state or pointers travel.
extern "C" EMSCRIPTEN_KEEPALIVE void lunarCook(unsigned tag,unsigned nv,unsigned ni,unsigned nm,unsigned material) {
    namespace r=aiverse::render;
    if (!nv || nv>2000000 || !ni || ni>12000000 || nm>32 || material>=nm) return;
    r::Model model;
    model.vertices.resize(nv);
    model.indices.resize(ni);
    EM_ASM({
        HEAPU8.set(Module['job'].v,$0);
        HEAPU8.set(Module['job'].i,$1);
        Module['job']=null;
    },model.vertices.data(),model.indices.data());
    model.materials.resize(nm);
    model.nodes.emplace_back().mesh=0;
    auto& p=model.meshes.emplace_back().primitives.emplace_back();
    p.indexCount=ni; p.vertexCount=nv; p.material=material;
    model.finalize();
    ws::prepareStrataOnlySource(model);
    ws::SceneStaging staging;
    staging.setAllowPreparedRootLods(true);
    if (!staging.stage("moon",model)) {
        for (auto& s:staging.warnings()) std::fprintf(stderr,"Lunar STRATA %s\n",s.c_str());
        return;
    }
    (void)tag;
    WebIndexPages::publish(*staging.find("moon"),ws::cookKey(model,{},true,false));
}

class WebStrata {
    using Model=aiverse::render::Model;
    using Device=aiverse::gfx::Device;
    struct Cut {
        Model* source=nullptr;
        unsigned tag=0;
        std::string name;
        ws::CookKey key;
        ws::ModelAsset asset;
        ws::PortableSource stream;
        ws::PortableLodHistory history;
        WebIndexPages pages;
        Model alias;
        bool ready=false,retained=true;
        // PortableSource's compact mode is non-streaming only. The web
        // source has one material and one fixed VB. Gather exactly the
        // published STRATA frontier from the verified CPU page spans.
        // Never mutate the residency sidecar or invent a second LOD cut.
        aiverse::gfx::BufferHandle compact{};
        std::vector<uint32_t> selection;
        uint32_t words=0;
        bool pack(Device& dev) {
            namespace gfx=aiverse::gfx;
            auto& prims=alias.meshes.front().primitives;
            if (prims.empty()) return false;
            const auto& picks=stream.debugSelection();
            const auto& g=asset.primitives.front().geometry;
            const bool reuse=compact.valid() && selection.size()==picks.size() &&
                std::equal(selection.begin(),selection.end(),picks.begin(),
                    [](uint32_t a,const auto& b){return a==b.node;});
            if (!reuse) {
                size_t count=0;
                for (auto& p:prims) count+=p.indexCount;
                if (!count || count>pages.budget/sizeof(uint32_t)) return false;
                std::vector<uint32_t> indices;
                indices.reserve(count);
                for (const auto& pick:picks) {
                    const auto& n=g.nodes[pick.node];
                    const auto parent=pages.parent[pick.node];
                    if (parent!=WebIndexPages::invalid && !pages.have[parent]) return false;
                    auto start=g.indices.begin()+n.firstIndex;
                    indices.insert(indices.end(),start,start+n.indexCount);
                }
                if (indices.size()!=count) return false;
                gfx::BufferDesc desc{};
                desc.type=gfx::BufferType::Index;
                desc.usage=gfx::Usage::Immutable;
                desc.size=count*sizeof(uint32_t);
                desc.data=indices.data();
                desc.label="Lunar STRATA selected indices";
                const auto next=dev.createBuffer(desc);
                if (!next.valid()) return false;
                // The scene gate waits for the preceding submission before
                // allowing geometry replacement, including on retarget.
                if (compact.valid()) dev.destroyBuffer(compact);
                compact=next;
                words=uint32_t(count);
                selection.clear();
                for (auto& pick:picks) selection.push_back(pick.node);
            }
            auto& p=prims.front();
            p.firstIndex=0;
            p.indexCount=words;
            p.meshletRange={};
            for (auto& part:prims) {
                p.boundsMin.x=std::min(p.boundsMin.x,part.boundsMin.x);
                p.boundsMin.y=std::min(p.boundsMin.y,part.boundsMin.y);
                p.boundsMin.z=std::min(p.boundsMin.z,part.boundsMin.z);
                p.boundsMax.x=std::max(p.boundsMax.x,part.boundsMax.x);
                p.boundsMax.y=std::max(p.boundsMax.y,part.boundsMax.y);
                p.boundsMax.z=std::max(p.boundsMax.z,part.boundsMax.z);
            }
            prims.resize(1);
            alias.ib=compact;
            alias.gpuFirstIndex=0;
            alias.geometryPoolPage=nullptr;
            return true;
        }
        void clear(Device& dev) {
            if (compact.valid()) dev.destroyBuffer(compact);
            compact={};
            stream.shutdown(dev);
        }
    };
    Device* device=nullptr;
    unsigned serial=0;
    std::vector<std::unique_ptr<Cut>> cuts;
    std::vector<ws::PortablePassView> passes;
    void receive() {
        const unsigned tag=EM_ASM_INT({return Module['strataResult']?.tag || 0;});
        if (!tag) return;
        auto found=std::find_if(cuts.begin(),cuts.end(),[&](auto& c){return c->tag==tag;});
        if (found==cuts.end()) { EM_ASM({Module['strataResult']=null;}); return; }
        auto& cut=**found;
        std::vector<uint32_t> bytes(EM_ASM_INT({return Module['strataResult'].data.length;}));
        EM_ASM({
            HEAPU32.set(Module['strataResult'].data,$0>>>2);
            Module['strataResult']=null;
        },bytes.data());
        std::string why;
        cut.stream.setDebugCaptureEnabled(true);
        cut.stream.setMergeAdjacentClusters(true);
        if (!cut.pages.load(bytes,cut.key,cut.asset) ||
            !cut.stream.stage(*device,*cut.source,cut.asset,&why,cut.pages.budget)) {
            std::fprintf(stderr,"Lunar STRATA %s fallback: %s\n",cut.name.c_str(),why.c_str());
            EM_ASM({Module['faultPages']($0,UTF8ToString($1));},tag,why.c_str());
            return;
        }
        cut.ready=true;
        std::printf("Lunar STRATA %s ready\n",cut.name.c_str());
    }
public:
    int minDepth=-1,maxDepth=-1;
    unsigned ranges=0,uploads=0;
    bool changed=false;
    bool wake() const {
        if (EM_ASM_INT({
            const wake=Module['strataWake'] || Module['strataResult'];
            Module['strataWake']=false;
            return wake?1:0;
        })) return true;
        for (auto& c:cuts) if (c->ready && c->pages.deferred &&
            emscripten_get_now()>=c->pages.nextRepack) return true;
        return false;
    }
    bool upload(Device& dev,Model& m,const std::string& name) {
        device=&dev;
        // The phone meshes already match the view density. Skip the worker,
        // its second WASM heap and the page cache, and free the CPU copy.
        if (WebBudget::phone())
            return aiverse::render::uploadModel(dev,m,false,true,false,true);
#ifdef AIVERSE_WITH_WEBGPU
        // This engine revision only stages the portable indexed route
        // on Metal, Vulkan, GLES3 and GL33. Do not start a doomed worker.
        if (dev.info().backend==aiverse::gfx::Backend::WebGPU)
            return aiverse::render::uploadModel(dev,m);
#endif
        if (m.meshes.size()!=1 || m.meshes[0].primitives.size()!=1 || m.nodes.size()!=1)
            return aiverse::render::uploadModel(dev,m);
        const auto& p=m.meshes[0].primitives[0];
        ws::prepareStrataOnlySource(m);
        auto& cut=*cuts.emplace_back(std::make_unique<Cut>());
        cut.source=&m; cut.tag=++serial; cut.name=name;
        cut.key=ws::cookKey(m,{},true,false);
        char key[48];
        std::snprintf(key,sizeof(key),"v1-%016llx",static_cast<unsigned long long>(cut.key.signature));
        // Keep only the original vertex/index arrays until the cache
        // lookup resolves. Snapshot always reads the current WASM heap
        // after any memory growth. release() cancels before freeing them.
        if (!aiverse::render::uploadModel(dev,m,false,true,true)) return false;
        EM_ASM({
            if (Module['cookStrata']) Module['cookStrata']({
                key:UTF8ToString($8),name:UTF8ToString($9),tag:$0,nv:$1,ni:$2,nm:$3,material:$4,
                snapshot:()=>({v:HEAPU8.slice($5,$5+$1*$6),i:HEAPU8.slice($7,$7+$2*4)})
            });
        },cut.tag,m.vertices.size(),m.indices.size(),m.materials.size(),p.material,
          m.vertices.data(),sizeof(aiverse::render::ModelVertex),m.indices.data(),key,name.c_str());
        return true;
    }
    bool active(const Model& m) const {
        return std::any_of(cuts.begin(),cuts.end(),[&](auto& c){return c->source==&m && c->ready;});
    }
    void begin(const aiverse::render::Camera3D& camera,int w,int h) {
        minDepth=maxDepth=-1;
        ranges=0; changed=false;
        if (!device) return;
        for (auto& item:cuts) if (item->retained && !EM_ASM_INT({
            return Module['strataNeedsSource']?.($0) ? 1 : 0;
        },item->tag)) {
            std::vector<aiverse::render::ModelVertex>{}.swap(item->source->vertices);
            std::vector<uint32_t>{}.swap(item->source->indices);
            item->retained=false;
        }
        receive();
        for (auto& item:cuts) {
            auto& c=*item;
            std::string why;
            if (c.ready && !c.pages.commit(c.tag,c.asset.primitives.front().geometry,c.stream,why)) {
                c.clear(*device);
                c.ready=false;
                EM_ASM({Module['faultPages']($0,UTF8ToString($1));},c.tag,why.c_str());
            }
        }
        const bool z=device->info().clipDepthZeroToOne;
        passes={{camera.proj(float(w)/h,z)*camera.view(),w,h,z,.24f}};
    }
    // Called after beginScene, once the engine has fitted its jitter-free
    // light frustum. One common cut keeps off-camera ridges at shadow-map
    // resolution in both residency demands and the compact draw.
    void includeSun(const aiverse::render::Renderer3D& renderer) {
        const int size=renderer.shadowMapSize();
        if (device && size>0 && renderer.shadowQuality()!=aiverse::render::ShadowQuality::Off)
            passes.push_back({renderer.lightViewProj(),size,size,device->info().clipDepthZeroToOne,1.f});
    }
    void select(aiverse::render::ModelDraw& draw) {
        for (auto& item:cuts) {
            auto& c=*item;
            if (draw.model!=c.source || !c.ready) continue;
            // Use original geometry until the first refinement and at
            // least 98% of requested page bytes are resident. STRATA keeps
            // the prior complete ancestor for every remaining sibling set.
            if (!c.stream.collectResidencyDemands(draw.world,passes,false,c.pages.demands,&c.history,.12f) ||
                !c.pages.request(c.tag)) return;
            if (!c.stream.prepareModel(draw.world,passes,false,c.alias,nullptr,&c.history,.12f,nullptr)) return;
            const auto d=ws::summarizeSelectionDepth(*c.stream.debugAsset(),c.stream.debugSelection());
            if (!d.clusters) return;
            ranges+=c.alias.meshes.front().primitives.size();
            const auto prior=c.compact;
            if (!c.pack(*device)) return;
            if (prior!=c.compact) { ++uploads; changed=true; }
            draw.model=&c.alias;
            minDepth=minDepth<0 ? int(d.minDepth) : std::min(minDepth,int(d.minDepth));
            maxDepth=std::max(maxDepth,int(d.maxDepth));
            return;
        }
    }
    void release(Device& dev,Model& m) {
        for (auto it=cuts.begin();it!=cuts.end();++it) if ((*it)->source==&m) {
            EM_ASM({Module['cancelStrata']?.($0);},(*it)->tag);
            (*it)->clear(dev);
            cuts.erase(it);
            return;
        }
    }
    void shutdown(Device& dev) {
        EM_ASM({Module['stopStrata']?.();});
        for (auto& c:cuts) c->clear(dev);
        cuts.clear();
    }
};
}

#pragma once
// Trees made in Blender (tools/blender/trees.py -> kit/trees.glb): grown skeletons with sprays of modelled
// leaves, for Terra's forest (Terra.h). Terra keeps doing what it did: placement, sizes, tiers by distance,
// season tint, wind, far cards baked from the near tree. Only the tree itself is another mesh, stretched to
// the height and crown Terra's own tree has, so a plan's proportions hold.
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>

namespace aiverse::genesis::scene::trees {

class Grove {
public:
    static const Grove& get() { static const Grove one; return one; }
    static constexpr int levels=3;
    bool ready() const { return glb_!=nullptr; }
    int variants(const std::string& kind) const {
        int n=0;
        while (meshes_.count(kind+"."+std::to_string(n)+".0")) ++n;
        return n;
    }

    // Puts tree `kind`.`variant` into a freshly built prototype (material 0 bark, 1 leaves) in place of its mesh.
    // The leaves are grey: their colour comes from the season's tint.
    bool replace(render::Model& m,const std::string& kind,int variant) const {
        if (!glb_ || m.materials.size()<2 || m.vertices.empty() || !variants(kind)) return false;
        variant%=variants(kind);
        float height=0, reach=0;
        for (const auto& v:m.vertices) height=std::max(height,v.pos.y), reach=std::max(reach,std::hypot(v.pos.x,v.pos.z));
        const auto& whole=glb_->meshes[std::size_t(meshes_.at(kind+"."+std::to_string(variant)+".0"))];
        float ownHeight=0, ownReach=0;
        for (const auto& p:whole.primitives) for (std::uint32_t i=p.firstVertex;i<p.firstVertex+p.vertexCount;++i) {
            const auto& at=glb_->vertices[i].pos;
            ownHeight=std::max(ownHeight,at.y); ownReach=std::max(ownReach,std::hypot(at.x,at.z));
        }
        const float across=reach/ownReach, up=height/ownHeight, leafSize=std::cbrt(across*across*up);
        m.vertices.clear(); m.indices.clear(); m.meshes.clear(); m.nodes.clear();
        m.materials.resize(2);
        for (int level=0;level<levels;++level) {
            render::MeshDef mesh;
            mesh.name=kind+" LOD"+std::to_string(level);
            for (const auto& p:glb_->meshes[std::size_t(meshes_.at(kind+"."+std::to_string(variant)+"."+std::to_string(level)))].primitives) {
                const bool leaf=glb_->materials[std::size_t(p.material)].name.rfind("leaves",0)==0;
                render::Primitive prim;
                prim.material=leaf ? 1 : 0;
                prim.firstVertex=std::uint32_t(m.vertices.size()); prim.vertexCount=p.vertexCount;
                prim.firstIndex=std::uint32_t(m.indices.size()); prim.indexCount=p.indexCount;
                for (std::uint32_t i=p.firstVertex;i<p.firstVertex+p.vertexCount;++i) {
                    auto v=glb_->vertices[i];
                    if (leaf) {   // a card moves with the crown and keeps its shape
                        const std::uint32_t q=p.firstVertex+(i-p.firstVertex)/4*4;
                        render::float3 c{};
                        for (std::uint32_t k=0;k<4;++k) c=c+glb_->vertices[q+k].pos*.25f;
                        const auto off=(v.pos-c)*leafSize;
                        v.pos=render::float3{c.x*across,c.y*up,c.z*across}+off;
                    } else {
                        v.nrm=render::normalize(render::float3{v.nrm.x/across,v.nrm.y/up,v.nrm.z/across});
                        v.pos={v.pos.x*across,v.pos.y*up,v.pos.z*across};
                    }
                    // Weight for the wind in alpha (the engine moves a vertex by its square): the crown's top and rim most.
                    const float far=std::clamp(std::hypot(v.pos.x,v.pos.z)/reach,0.f,1.f);
                    const float weight=leaf ? .30f+.35f*std::clamp(v.pos.y/height,0.f,1.f)*far : 0.f;
                    v.color=(v.color&0x00ffffffu)|(std::uint32_t(std::lround(weight*255.f))<<24);
                    m.vertices.push_back(v);
                }
                for (std::uint32_t i=p.firstIndex;i<p.firstIndex+p.indexCount;++i) m.indices.push_back(glb_->indices[i]-p.firstVertex+prim.firstVertex);
                mesh.primitives.push_back(prim);
            }
            m.meshes.push_back(std::move(mesh));
        }
        m.meshes[0].lods={{1,260.f},{2,110.f}};   // Terra picks the tier by distance; these are the renderer's fallback
        render::Node node; node.name="tree"; node.mesh=0;
        m.nodes.push_back(std::move(node));
        auto& leaf=m.materials[1];
        leaf.baseTex=int(m.images.size()); m.images.push_back(leaves_);
        leaf.normalTex=int(m.images.size()); m.images.push_back(relief_);
        leaf.mrTex=leaf.occlusionTex=-1;
        leaf.roughness=.72f; leaf.metallic=0;
        leaf.alpha=render::AlphaMode::Mask; leaf.alphaCutoff=.38f; leaf.doubleSided=true;
        render::generateTangents(m.vertices,m.indices,0,std::uint32_t(m.indices.size()));
        m.finalize();
        return true;
    }

private:
    Grove() {
        std::filesystem::path dir;
#ifdef GENESIS_KIT_PATH
        dir=GENESIS_KIT_PATH;
#endif
        if (const char* e=std::getenv("GENESIS_KIT_DIR")) dir=e;
        if (const char* e=std::getenv("GENESIS_WILD_BLENDER_TREES"); e && *e=='0') return;
        const auto read=[&](const std::string& file,std::string& bytes) {
            std::ifstream f(dir/file,std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(f),{});
            return !bytes.empty();
        };
        std::string glb, a, b;
        if (dir.empty() || !read("trees.glb",glb) || !read("trees_leaves.png",a) || !read("trees_relief.jpg",b) ||
            !render::decodeImage(a,leaves_) || !render::decodeImage(b,relief_)) {
            std::fprintf(stderr,"trees: no trees.glb with its pictures, growing Terra's own trees\n");
            return;
        }
        leaves_.name="trees/leaves"; relief_.name="trees/relief";
        leaves_.repeat=relief_.repeat=false;
        try { glb_=render::loadModel("trees.glb",read); }
        catch (const std::exception& e) { std::fprintf(stderr,"trees: trees.glb: %s\n",e.what()); return; }
        for (std::size_t i=0;i<glb_->meshes.size();++i) meshes_[glb_->meshes[i].name]=int(i);
    }
    std::unique_ptr<render::Model> glb_;
    render::Image leaves_, relief_;
    std::map<std::string,int> meshes_;
};

} // namespace aiverse::genesis::scene::trees

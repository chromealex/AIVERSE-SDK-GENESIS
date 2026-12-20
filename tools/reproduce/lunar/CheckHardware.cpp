// Run from the SDK root after configuring the native flight build.
// cmake --build "$BUILD_ROOT" --target genesis_lunar_hardware
// "$BUILD_ROOT/genesis_lunar_hardware" docs/lunar/craft/lm.glb
#include "Craft.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
namespace c=lunar::craft;
namespace r=aiverse::render;

void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void audit(const r::Model& model,size_t start,const char* label) {
    size_t vertices=0,indices=0;
    float error=0;
    const auto& parts=model.meshes.at(0).primitives;
    for (size_t i=start;i<parts.size();++i) {
        const auto& p=parts[i];
        require(p.material>=0 && size_t(p.material)<model.materials.size(),"missing material");
        require(p.indexCount && p.indexCount%3==0,"invalid triangle count");
        require(size_t(p.firstIndex)+p.indexCount<=model.indices.size(),"index buffer range");
        require(size_t(p.firstVertex)+p.vertexCount<=model.vertices.size(),"vertex buffer range");
        for (size_t k=0;k<p.indexCount;++k) {
            const size_t index=model.indices[p.firstIndex+k];
            require(index>=p.firstVertex && index-p.firstVertex<p.vertexCount,"index outside primitive");
        }
        for (size_t k=0;k<p.vertexCount;++k) {
            const auto& v=model.vertices[p.firstVertex+k];
            const auto t=v.tangent;
            const auto n=v.nrm;
            require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y) && std::isfinite(v.pos.z) &&
                    std::isfinite(v.uv.x) && std::isfinite(v.uv.y),"non-finite vertex");
            require(std::abs(t.w)==1 && std::abs(t.x*t.x+t.y*t.y+t.z*t.z-1)<1e-4f &&
                    std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1)<1e-4f,"invalid tangent frame");
            const float dot=std::abs(n.x*t.x+n.y*t.y+n.z*t.z);
            require(dot<1e-4f,"tangent not perpendicular");
            error=std::max(error,dot);
        }
        vertices+=p.vertexCount;
        indices+=p.indexCount;
    }
    const size_t bytes=vertices*sizeof(r::ModelVertex)+indices*sizeof(uint32_t);
    require(indices>0 && bytes<=2*1024*1024,"empty hardware or over 2 MiB of mesh data");
    std::printf("%s: %zu triangles, %zu vertices, %zu bytes, max |N.T| %.3g\n",
                label,indices/3,vertices,bytes,error);
}
}

int aiverseMain(int argc,char** argv) {
    try {
        require(argc==2,"pass docs/lunar/craft/lm.glb");
        auto read=[](const std::string& path,std::string& out) {
            std::ifstream file(path,std::ios::binary);
            if (!file) return false;
            out.assign(std::istreambuf_iterator<char>(file),{});
            return true;
        };
        std::vector<std::string> warnings;
        auto model=r::loadModel(argv[1],read,&warnings);
        require(model && model->meshes.size()==1,"cannot load single-mesh NASA descent stage");
        const auto first=model->meshes.front().primitives.size();
        c::texturize(*model);
        audit(*model,first,"LM added hardware");
        const auto begin=model->meshes.front().primitives.at(first).firstVertex;
        bool feet=false,ladder=false,lip=false,shield=false;
        for (size_t i=begin;i<model->vertices.size();++i) {
            const auto p=model->vertices[i].pos;
            const float radius=std::hypot(p.x,p.z);
            feet|=p.y<.03f && radius>4;
            ladder|=p.z>3.9f && std::abs(p.x-.184f)<.01f && std::abs(p.y-.81f)<.05f;
            lip|=std::abs(radius-.72f)<.01f && std::abs(p.y-.445f)<.01f;
            shield|=radius<.3f && p.y>3.5f;
        }
        require(feet && ladder && lip && shield,"missing descent fitting or deck");
        auto reflector=c::build(c::Kind::Lrrr);
        audit(*reflector,0,"Apollo 11 reflector");
        audit(*c::build(c::Kind::ChangeLander),0,"Chang'e lander");
        audit(*c::build(c::Kind::Surveyor),0,"Surveyor");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Lunar hardware check failed: %s\n",e.what());
        return 1;
    }
}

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

void checkFoil(const r::Model& m) {
    using namespace lunar::blanket;
    const auto& body=m.meshes.front().primitives.front();
    require(body.vertexCount>=vertexCount && body.indexCount>=indexCount,"missing blanket");
    const unsigned start=body.firstVertex+body.vertexCount-vertexCount;
    auto vertex=[&](unsigned side,unsigned i,unsigned j)->const r::ModelVertex& {
        return m.vertices.at(start+side*stride*stride+j*stride+i);
    };
    float peak=0;
    for (unsigned side=0;side<8;++side) {
        const auto origin=vertex(side,0,0).pos;
        const auto out=r::normalize(r::cross(vertex(side,cells,0).pos-origin,{0,1,0}));
        require(out.x*origin.x+out.z*origin.z>2,"inward blanket");
        unsigned neighbour=0;
        for (;neighbour<8;++neighbour) {
            const auto p=vertex(neighbour,cells,0).pos;
            if (p.x==origin.x && p.z==origin.z) break;
        }
        require(neighbour<8 && neighbour!=side,"missing adjoining blanket");
        float maxHeight=0;
        for (unsigned j=0;j<=cells;++j) {
            auto a=vertex(side,0,j).pos,b=vertex(neighbour,cells,j).pos;
            require(a.x==b.x && a.y==b.y && a.z==b.z,"open vertical seam");
            for (unsigned i=0;i<=cells;++i) {
                const auto& v=vertex(side,i,j);
                if (i<cells && j<cells) {
                    const auto& right=vertex(side,i+1,j);
                    const auto& top=vertex(side,i,j+1);
                    const float u=right.uv.x-v.uv.x,w=right.uv.y-v.uv.y;
                    const float s=top.uv.x-v.uv.x,t=top.uv.y-v.uv.y;
                    const auto dx=right.pos-v.pos;
                    const float area=std::hypot(dx.x,dx.z)*(top.pos.y-v.pos.y);
                    const float density=(u*t-w*s)/area;
                    require(density>2 && density<4.2f,"fold chart flipped or wrong texel density");
                    const auto du=dx*t-(top.pos-v.pos)*w;
                    const auto tangent=v.tangent;
                    require(du.x*tangent.x+du.y*tangent.y+du.z*tangent.z>0,
                            "blanket chart points against tangent");
                }
                const auto n=v.nrm;
                const auto t=v.tangent;
                const auto d=v.pos-origin;
                const float h=d.x*out.x+d.z*out.z;
                require(h>-.00001f && h<.075f,"displacement outside blanket");
                if (!j || j==cells) require(std::abs(h)<1e-5f,"open horizontal seam");
                maxHeight=std::max(maxHeight,h);
                require(std::abs(n.x*t.x+n.y*t.y+n.z*t.z)<1e-4f && t.w==1 &&
                        std::abs(n.x*n.x+n.y*n.y+n.z*n.z-1)<1e-4f &&
                        std::abs(t.x*t.x+t.y*t.y+t.z*t.z-1)<1e-4f &&
                        n.x*out.x+n.z*out.z>.1f,"invalid blanket frame");
            }
        }
        require(maxHeight>.03f,"flat blanket");
        peak=std::max(peak,maxHeight);
    }
    std::printf("LM insulation: 8 sealed panels, %u triangles, peak %.1f mm\n",indexCount/3,peak*1000);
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
        const auto count=model->indices.size();
        {
            auto direct=r::loadModel(argv[1],read,&warnings);
            require(direct && lunar::pleatLander(*direct),"direct web blanket application failed");
            checkFoil(*direct);
            require(!lunar::pleatLander(*direct),"duplicate blanket");
        }
        c::texturize(*model);
        checkFoil(*model);
        const auto& primitives=model->meshes.front().primitives;
        for (const auto& prim:primitives) {
            const auto& mat=model->materials.at(prim.material);
            for (int slot:{mat.baseTex,mat.normalTex,mat.mrTex})
                require(slot>=0 && size_t(slot)<model->images.size(),"missing LM PBR map");
        }
        std::printf("LM PBR coverage: %zu textured primitives\n",primitives.size());
        // Verify all remaining source triangles and replacement panel indices
        // after chart-seam splitting and before the added hardware.
        const auto boundary=model->meshes.front().primitives.at(first).firstVertex;
        size_t used=0;
        std::vector<bool> referenced(boundary);
        for (size_t i=0;i<first;++i) {
            const auto& p=model->meshes.front().primitives[i];
            require(size_t(p.firstVertex)+p.vertexCount<=boundary,"body crosses hardware");
            for (size_t j=0;j<p.indexCount;++j) {
                const auto k=model->indices.at(p.firstIndex+j);
                require(k>=p.firstVertex && k-p.firstVertex<p.vertexCount,"body index outside chart");
                referenced.at(k)=true;
            }
            used+=p.indexCount;
        }
        require(used==count-48+lunar::blanket::indexCount && std::all_of(referenced.begin(),referenced.end(),[](bool v){return v;}),
                "lost body triangles or orphan vertices");
        const auto bytes=model->vertices.size()*sizeof(r::ModelVertex)+model->indices.size()*sizeof(uint32_t);
        require(bytes<=6*1024*1024,"LM exceeds 6 MiB mesh budget");
        std::printf("LM: %zu vertices %zu mesh bytes\n",model->vertices.size(),bytes);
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

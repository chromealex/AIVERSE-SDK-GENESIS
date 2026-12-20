// GPU-TWIN: exempt — offline asset conversion for the static web bundle.
// Dump the native builder's attributes without booting a renderer or a device.
#include "Craft.h"
#include <bit>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
using namespace lunar::craft;

template<class T>
void put(std::ofstream& out,const T& value) {
    out.write(reinterpret_cast<const char*>(&value),sizeof(value));
}

std::ofstream stream(const fs::path& path) {
    std::ofstream out;
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out.open(path,std::ios::binary);
    return out;
}

void emit(const fs::path& dir,const char* name,void (*make)(Builder&)) {
    Kind kind{};
    if (!parse(name,kind) || kind==Kind::Lm) throw std::runtime_error("unknown spacecraft family");
    Builder builder;
    make(builder);
    r::Model model;
    model.meshes.emplace_back();
    builder.append(model,name);
    auto out=stream(dir/(std::string(name)+".mesh"));
    const auto& parts=model.meshes.front().primitives;
    put(out,uint32_t(parts.size()));
    for (const auto& p:parts) {
        const auto& mat=model.materials.at(p.material);
        // Foil and Mylar deliberately share the same texture set. Preserve
        // their separate linear tints as provided by Builder::append.
        const auto& key=model.images.at(mat.baseTex).name;
        const auto finish=uint32_t(std::stoul(key.substr(key.rfind(' ')+1)));
        put(out,finish);
        put(out,p.vertexCount);
        put(out,p.indexCount);
        const auto c=mat.baseColor;
        put(out,std::array<float,4>{c.x,c.y,c.z,c.w});
        for (uint32_t j=0;j<p.vertexCount;++j) {
            const auto& v=model.vertices.at(p.firstVertex+j);
            put(out,std::array<float,12>{v.pos.x,v.pos.y,v.pos.z,v.nrm.x,v.nrm.y,v.nrm.z,
                v.tangent.x,v.tangent.y,v.tangent.z,v.tangent.w,v.uv.x,v.uv.y});
        }
        for (uint32_t j=0;j<p.indexCount;++j)
            put(out,uint32_t(model.indices.at(p.firstIndex+j)-p.firstVertex));
    }
    out.close();
}
}

int main(int argc,char** argv) {
    static_assert(std::endian::native==std::endian::little && sizeof(float)==4);
    if (argc!=3) return 2;
    const fs::path dir(argv[1]);
    tex::foilDir=fs::path(argv[2]);
    for (int finish=Foil;finish<Mylar;++finish) {
        auto maps=tex::make(finish);
        auto out=stream(dir/(std::to_string(finish)+".maps"));
        for (const auto* im:{&maps.colour,&maps.normal,&maps.mr}) {
            if (im->rgba.size()!=size_t(im->width)*im->height*4) return 3;
            put(out,uint32_t(im->width));
            put(out,uint32_t(im->height));
            out.write(reinterpret_cast<const char*>(im->rgba.data()),im->rgba.size());
        }
        out.close();
    }
    emit(dir,"lrv",detail::lrv);
    emit(dir,"alsep",detail::alsep);
    emit(dir,"pse",detail::pse);
    emit(dir,"lrrr",detail::lrrr);
    emit(dir,"sep",detail::sep);
    emit(dir,"lunokhod",detail::lunokhod);
    emit(dir,"surveyor",detail::surveyor);
    emit(dir,"luna_return",detail::lunaReturn);
    emit(dir,"luna_rover",detail::lunaRover);
    emit(dir,"change_lander",detail::changeLander);
    emit(dir,"change_return",detail::changeReturn);
    emit(dir,"yutu",detail::yutu);
    emit(dir,"vikram",detail::vikram);
    emit(dir,"slim",detail::slim);
    emit(dir,"nova_c",detail::novaC);
    emit(dir,"blue_ghost",detail::blueGhost);
}

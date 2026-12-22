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
    if (std::string(name)!="impact" && (!parse(name,kind) || kind==Kind::Lm)) throw std::runtime_error("unknown spacecraft family");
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
    // Illustrative wreckage, not a reconstruction of any particular vehicle.
    emit(dir,"impact",[](Builder& b) {
        b.place(r::mat4::translate({-2.18f,0,-.52f}));
        b.tube(Grey,{-.27f,.116f,-.09f},{.08f,.116f,.05f},.12f,.12f,11,false);
        b.tube(Silver,{.065f,.116f,.044f},{.09f,.116f,.054f},.12f,.12f,11,false);
        b.place(r::mat4::translate({1.33f,0,-2.36f})*r::mat4::rotateY(.34f));
        b.rod(Dark,{-.33f,.008f,.17f},{.26f,.01f,.29f},.012f);
        b.rod(Silver,{.26f,.01f,.29f},{.42f,.035f,.17f},.011f);
        b.place(r::mat4::translate({.34f,0,2.52f}));
        b.quad(Silver,{.21f,-.003f,-.19f},{.41f,.022f,-.31f},{.43f,.095f,-.11f},{.26f,.064f,-.06f});
        b.tri(Grey,{.26f,.064f,-.06f},{.43f,.095f,-.11f},{.32f,-.003f,.07f});
        b.place(r::mat4::translate({2.72f,0,.79f}));
        b.box(Dark,{-.15f,.017f,-.37f},{.08f,.02f,.049f});
        b.box(Silver,{-.15f,.04f,-.37f},{.052f,.004f,.029f});
        b.place(r::mat4::translate({-1.6f,0,1.58f}));
        b.tri(Silver,{-.4f,-.002f,.08f},{-.46f,.04f,.19f},{-.51f,-.002f,.16f});
        for(int i=0;i<13;++i) {
            const float a=2.4f*i,radius=2.22f+.081f*((7*i)%13),size=.018f+.005f*(i%6);
            b.place(r::mat4::translate({radius*std::cos(a),0,radius*std::sin(a)})*r::mat4::rotateY(3.2f*a));
            b.tri(i%3?Grey:Silver,{-size,-.004f,0},{size*.4f,size*.77f,size},{size,-.004f,0});
        }
        b.reset();
    });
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
    emit(dir,"pragyan",detail::pragyan);
}

#pragma once
// A finished body as one .glb that a game, Blender, Unity or Unreal opens as it is: meshes at several distances, one skin,
// clips, pictures inside. The generated animals (src/Wildlife.h) go out through it.
//
// Coarser copies are meshes that no node shows; the engine finds them in extras.aiverseLods of the first one, as in
// src/MorphGlb.h, and other programs see the finest only. Metres, y up, faces +Z.
#include "Png.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::gameglb {

struct Material {
    std::string name;
    std::array<float,4> color{1,1,1,1};     // linear, times the picture
    float roughness=1;
    int base=-1, normal=-1, orm=-1, emissive=-1;   // pictures; orm: occlusion, roughness, metal
    std::array<float,3> emissiveFactor{0,0,0};
    float cutoff=0;                         // above 0: holes where the picture's alpha is under it
    bool doubleSided=false;
};
// Triangles of one material. Empty joints: not skinned. Empty tints: none.
struct Part {
    int material=0;
    std::vector<float> positions, normals, uvs, weights;
    std::vector<std::uint8_t> joints, tints;
    std::vector<std::uint32_t> index;
};
struct Level { std::vector<Part> parts; float maxPixels=0; };   // drawn below so many pixels of height; the first: always
struct Bone { std::string name; int parent=-1; std::array<float,3> at{}; };   // at: in the body's frame
struct Track { int bone=0; enum Path { rotation, translation, scale } path=rotation; std::vector<float> keys; };
struct Clip { std::string name; std::vector<float> times; std::vector<Track> tracks; };
struct Asset {
    std::string name="body";
    std::vector<std::string> pictures;      // PNG bytes
    std::vector<Material> materials;
    std::vector<Level> levels;              // finest first
    std::vector<Bone> bones;                // parents before children
    std::vector<Clip> clips;
};

inline std::string write(const Asset& a) {
    std::string bin, views, accessors;
    int nv=0, na=0;
    const auto num=[](double v) { char t[32]; std::snprintf(t,sizeof t,"%.9g",std::isfinite(v) ? v : 0.); return std::string(t); };
    const auto list=[&](const auto& v) { std::string s; for (double x:v) s+=(s.empty() ? "" : ",")+num(x); return "["+s+"]"; };
    const auto text=[](const std::string& s) { std::string o="\""; for (char c:s) { if (c=='"' || c=='\\') o+='\\'; if ((unsigned char)c>=32) o+=c; } return o+"\""; };
    const auto view=[&](const void* p,std::size_t bytes,int target) {
        while (bin.size()%4) bin.push_back('\0');
        views+=(nv ? ",{" : "{")+std::string("\"buffer\":0,\"byteOffset\":")+std::to_string(bin.size())+",\"byteLength\":"+std::to_string(bytes)+
               (target ? ",\"target\":"+std::to_string(target) : "")+"}";
        bin.append(static_cast<const char*>(p),bytes);
        return nv++;
    };
    const auto accessor=[&](int v,int type,std::size_t count,const char* kind,const std::string& more="") {
        accessors+=(na ? ",{" : "{")+std::string("\"bufferView\":")+std::to_string(v)+",\"componentType\":"+std::to_string(type)+",\"count\":"+
                   std::to_string(count)+",\"type\":\""+kind+"\""+more+"}";
        return na++;
    };
    const auto floats=[&](const std::vector<float>& v,std::size_t wide,const char* kind,int target,bool bounds=false) {
        std::string more;
        if (bounds) {
            std::vector<float> lo(wide,1e30f), hi(wide,-1e30f);
            for (std::size_t i=0;i<v.size();++i) { lo[i%wide]=std::min(lo[i%wide],v[i]); hi[i%wide]=std::max(hi[i%wide],v[i]); }
            more=",\"min\":"+list(lo)+",\"max\":"+list(hi);
        }
        return accessor(view(v.data(),v.size()*4,target),5126,v.size()/wide,kind,more);
    };
    const bool skinned=!a.bones.empty();
    std::string meshes, lods;
    for (std::size_t l=0;l<a.levels.size();++l) {
        std::string prims;
        for (const auto& p:a.levels[l].parts) {
            if (p.index.empty()) continue;
            // One after another: in one expression every compiler would lay them out in an order of its own.
            std::string at="\"POSITION\":"+std::to_string(floats(p.positions,3,"VEC3",34962,true));
            at+=",\"NORMAL\":"+std::to_string(floats(p.normals,3,"VEC3",34962));
            at+=",\"TEXCOORD_0\":"+std::to_string(floats(p.uvs,2,"VEC2",34962));
            if (skinned) {
                at+=",\"JOINTS_0\":"+std::to_string(accessor(view(p.joints.data(),p.joints.size(),34962),5121,p.joints.size()/4,"VEC4"));
                at+=",\"WEIGHTS_0\":"+std::to_string(floats(p.weights,4,"VEC4",34962));
            }
            if (!p.tints.empty()) at+=",\"COLOR_0\":"+std::to_string(accessor(view(p.tints.data(),p.tints.size(),34962),5121,p.tints.size()/4,"VEC4",",\"normalized\":true"));
            const int index=accessor(view(p.index.data(),p.index.size()*4,34963),5125,p.index.size(),"SCALAR");
            prims+=(prims.empty() ? "" : ",")+std::string("{\"attributes\":{")+at+"},\"indices\":"+std::to_string(index)+",\"material\":"+std::to_string(p.material)+"}";
        }
        if (prims.empty()) throw std::runtime_error("glb: a level without triangles");
        if (l) lods+=(l>1 ? "," : "")+std::string("{\"mesh\":")+std::to_string(l)+",\"maxPixels\":"+num(a.levels[l].maxPixels)+"}";
        meshes+=(l ? ",{" : "{")+std::string("\"name\":")+text(l ? a.name+"_lod"+std::to_string(l) : a.name)+",\"primitives\":["+prims+"]"+(l ? "}" : "@");
    }
    if (a.levels.empty()) throw std::runtime_error("glb: no mesh");
    meshes.replace(meshes.find('@'),1,lods.empty() ? "}" : ",\"extras\":{\"aiverseLods\":["+lods+"]}}");

    std::string nodes="{\"name\":"+text(a.name)+",\"mesh\":0"+(skinned ? ",\"skin\":0}" : "}"), joints, scene="0", skins, animations;
    std::vector<float> inverse;
    for (std::size_t i=0;i<a.bones.size();++i) {
        const auto& b=a.bones[i];
        auto at=b.at;
        if (b.parent>=0) for (std::size_t k=0;k<3;++k) at[k]-=a.bones[std::size_t(b.parent)].at[k];
        else scene+=","+std::to_string(i+1);
        std::string kids;
        for (std::size_t k=0;k<a.bones.size();++k) if (a.bones[k].parent==int(i)) kids+=(kids.empty() ? "" : ",")+std::to_string(k+1);
        nodes+=",{\"name\":"+text(b.name)+",\"translation\":"+list(at)+(kids.empty() ? "" : ",\"children\":["+kids+"]")+"}";
        joints+=(i ? "," : "")+std::to_string(i+1);
        for (float v:{1.f,0.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,0.f,1.f,0.f,-b.at[0],-b.at[1],-b.at[2],1.f}) inverse.push_back(v);
    }
    if (skinned) skins=",\"skins\":[{\"joints\":["+joints+"],\"inverseBindMatrices\":"+std::to_string(floats(inverse,16,"MAT4",0))+",\"skeleton\":1}]";
    for (const auto& c:a.clips) {
        std::string samplers, channels;
        int n=0;
        const int clock=floats(c.times,1,"SCALAR",0,true);
        for (const auto& t:c.tracks) {
            const std::size_t wide=t.path==Track::rotation ? 4 : 3;
            if (t.keys.size()!=wide*c.times.size()) throw std::runtime_error("glb: keys of "+c.name);
            samplers+=(n ? "," : "")+std::string("{\"input\":")+std::to_string(clock)+",\"output\":"+std::to_string(floats(t.keys,wide,wide==4 ? "VEC4" : "VEC3",0))+"}";
            channels+=(n ? "," : "")+std::string("{\"sampler\":")+std::to_string(n)+",\"target\":{\"node\":"+std::to_string(t.bone+1)+",\"path\":\""+
                      (t.path==Track::rotation ? "rotation" : t.path==Track::scale ? "scale" : "translation")+"\"}}";
            ++n;
        }
        if (n) animations+=(animations.empty() ? "" : ",")+std::string("{\"name\":")+text(c.name)+",\"samplers\":["+samplers+"],\"channels\":["+channels+"]}";
    }
    std::string images, textures, materials;
    for (std::size_t i=0;i<a.pictures.size();++i) {
        images+=(i ? "," : "")+std::string("{\"mimeType\":\"image/png\",\"bufferView\":")+std::to_string(view(a.pictures[i].data(),a.pictures[i].size(),0))+"}";
        textures+=(i ? "," : "")+std::string("{\"source\":")+std::to_string(i)+",\"sampler\":0}";
    }
    for (const auto& m:a.materials) {
        const auto picture=[&](const char* key,int i) { return i<0 ? std::string() : ",\""+std::string(key)+"\":{\"index\":"+std::to_string(i)+"}"; };
        materials+=(materials.empty() ? "" : ",")+std::string("{\"name\":")+text(m.name)+",\"pbrMetallicRoughness\":{\"baseColorFactor\":"+list(m.color)+
            ",\"metallicFactor\":0,\"roughnessFactor\":"+num(m.roughness)+picture("baseColorTexture",m.base)+picture("metallicRoughnessTexture",m.orm)+"}"+
            picture("normalTexture",m.normal)+picture("occlusionTexture",m.orm)+picture("emissiveTexture",m.emissive)+
            (m.emissive>=0 ? ",\"emissiveFactor\":"+list(m.emissiveFactor) : "")+(m.cutoff>0 ? ",\"alphaMode\":\"MASK\",\"alphaCutoff\":"+num(m.cutoff) : "")+
            (m.doubleSided ? ",\"doubleSided\":true}" : "}");
    }
    while (bin.size()%4) bin.push_back('\0');
    std::string json="{\"asset\":{\"version\":\"2.0\",\"generator\":\"AIVERSE GENESIS\"},\"scene\":0,\"scenes\":[{\"nodes\":["+scene+"]}],\"nodes\":["+nodes+
        "],\"meshes\":["+meshes+"]"+skins+(animations.empty() ? "" : ",\"animations\":["+animations+"]")+",\"materials\":["+materials+"]"+
        (images.empty() ? "" : ",\"images\":["+images+"],\"textures\":["+textures+"],\"samplers\":[{\"magFilter\":9729,\"minFilter\":9987,\"wrapS\":10497,\"wrapT\":10497}]")+
        ",\"bufferViews\":["+views+"],\"accessors\":["+accessors+"],\"buffers\":[{\"byteLength\":"+std::to_string(bin.size())+"}]}";
    while (json.size()%4) json.push_back(' ');
    std::string out;
    const auto u32=[&](std::uint32_t v) { for (int k=0;k<32;k+=8) out.push_back(char(v>>k&255)); };
    u32(0x46546c67u); u32(2); u32(std::uint32_t(28+json.size()+bin.size()));
    u32(std::uint32_t(json.size())); u32(0x4e4f534au); out+=json;
    u32(std::uint32_t(bin.size())); u32(0x004e4942u); out+=bin;
    return out;
}
} // namespace aiverse::genesis::gameglb

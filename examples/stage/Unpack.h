#pragma once
// The site keeps its models small: geometry packed by gltfpack (EXT_meshopt_compression), pictures in WebP. The engine's
// loader reads neither, so a file is opened here into a plain GLB before it goes there. Pictures are decoded by the browser.
#include "engine/data/Json.h"
#include "meshoptimizer.h"
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace genesis::stage {
using aiverse::Json;

/// A picture as the engine's reader takes it without another decoder: an uncompressed TGA, rows from the top.
inline std::string tga(const std::uint8_t* rgba, int w, int h) {
    std::string o(18+std::size_t(w)*std::size_t(h)*4,'\0'); auto* p=reinterpret_cast<std::uint8_t*>(o.data());
    p[2]=2; p[12]=std::uint8_t(w); p[13]=std::uint8_t(w>>8); p[14]=std::uint8_t(h); p[15]=std::uint8_t(h>>8); p[16]=32; p[17]=0x28; p+=18;
    for (std::size_t i=0,n=std::size_t(w)*std::size_t(h);i<n;++i,p+=4,rgba+=4) { p[0]=rgba[2]; p[1]=rgba[1]; p[2]=rgba[0]; p[3]=rgba[3]; }
    return o;
}

/// Leaves every third of many cut-out layers (shells of fur): a phone neither draws nor unpacks the rest.
inline void thinLayers(Json& doc) {
    const Json materials=doc["materials"]; const auto layer=[&](const Json& p) { const auto m=p.getInt("material",-1); return m>=0 && std::size_t(m)<materials.size() && materials.items()[std::size_t(m)].getStr("alphaMode")=="MASK"; };
    if (Json* meshes=doc.find("meshes")) for (Json& mesh:meshes->itemsMut()) if (Json* parts=mesh.find("primitives")) {
        auto& all=parts->itemsMut(); int n=0; for (const Json& p:all) n+=layer(p); if (n<=4) continue;
        int i=0; std::erase_if(all,[&](const Json& p) { return layer(p) && i++%3!=1; });
    }
}

/// Opens `glb`. Its WebP pictures become outer files "picture<N>.tga", N counted as in the file. False: `why` says what is wrong.
inline bool unpack(const std::string& glb, std::string& out, std::string& why, bool thin=false) {
    const auto u32=[&](std::size_t at) { std::uint32_t v=0; std::memcpy(&v,glb.data()+at,4); return std::size_t(v); };
    if (glb.size()<28 || glb.compare(0,4,"glTF")!=0) { why="not a GLB"; return false; }
    const std::size_t head=u32(12), body=20+head+8; if (body>glb.size()) { why="a GLB cut short"; return false; }
    Json doc=Json::parse(glb.substr(20,head)); if (thin) thinLayers(doc); std::string data; const auto* bin=reinterpret_cast<const unsigned char*>(glb.data()+body); const std::size_t have=glb.size()-body;
    if (Json* views=doc.find("bufferViews")) for (Json& v:views->itemsMut()) {
        while (data.size()%16) data+='\0'; const std::size_t start=data.size();
        const Json packed=v["extensions"]["EXT_meshopt_compression"]; const Json& at=packed.isObject() ? packed : v;
        const std::size_t from=std::size_t(at.getInt("byteOffset")), size=std::size_t(at.getInt("byteLength")); if (from+size>have) { why="a piece outside the file"; return false; }
        if (packed.isObject()) {
            const std::size_t count=std::size_t(packed.getInt("count")), stride=std::size_t(packed.getInt("byteStride")); if (!count || !stride || stride>256 || count>(1u<<26)) { why="wrong sizes of a packed piece"; return false; }
            data.resize(start+count*stride); void* to=data.data()+start; const std::string mode=packed.getStr("mode"), filter=packed.getStr("filter","NONE");
            const int bad=mode=="ATTRIBUTES" ? meshopt_decodeVertexBuffer(to,count,stride,bin+from,size) : mode=="TRIANGLES" ? meshopt_decodeIndexBuffer(to,count,stride,bin+from,size) : mode=="INDICES" ? meshopt_decodeIndexSequence(to,count,stride,bin+from,size) : -9;
            if (bad) { why="cannot open a packed piece, "+mode; return false; }
            if (filter=="OCTAHEDRAL") meshopt_decodeFilterOct(to,count,stride); else if (filter=="QUATERNION") meshopt_decodeFilterQuat(to,count,stride); else if (filter=="EXPONENTIAL") meshopt_decodeFilterExp(to,count,stride); else if (filter!="NONE") { why="unknown filter "+filter; return false; }
            v.erase("extensions");
        } else data.append(glb,body+from,size);
        v.set("buffer",Json::number(std::int64_t(0))); v.set("byteOffset",Json::number(std::int64_t(start))); v.set("byteLength",Json::number(std::int64_t(data.size()-start)));
    }
    if (Json* images=doc.find("images")) for (std::size_t i=0;i<images->size();++i) if (images->at(i).getStr("mimeType")=="image/webp") { Json one=Json::object(); one.set("uri",Json::string("picture"+std::to_string(i)+".tga")); images->at(i)=one; }
    if (Json* textures=doc.find("textures")) for (Json& t:textures->itemsMut()) { const Json w=t["extensions"]["EXT_texture_webp"]; if (w.isObject()) { t.set("source",w["source"]); t.erase("extensions"); } }
    for (const char* k:{"extensionsUsed","extensionsRequired"}) if (Json* list=doc.find(k)) { auto& a=list->itemsMut(); std::erase_if(a,[](const Json& e) { return e.str()=="EXT_meshopt_compression" || e.str()=="EXT_texture_webp"; }); if (a.empty()) doc.erase(k); }
    while (data.size()%4) data+='\0';
    Json buffer=Json::object(); buffer.set("byteLength",Json::number(std::int64_t(data.size()))); Json buffers=Json::array(); buffers.push(buffer); doc.set("buffers",buffers);
    std::string text=doc.dump(-1); while (text.size()%4) text+=' ';
    out.clear(); const auto put=[&](std::size_t v) { const std::uint32_t x=std::uint32_t(v); out.append(reinterpret_cast<const char*>(&x),4); };
    out="glTF"; put(2); put(28+text.size()+data.size()); put(text.size()); put(0x4E4F534A); out+=text; put(data.size()); put(0x004E4942); out+=data;
    return true;
}
} // namespace genesis::stage

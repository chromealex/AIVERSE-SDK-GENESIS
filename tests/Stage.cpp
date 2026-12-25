// The stage of single models (examples/stage) opens the GLB files the site publishes: geometry packed by gltfpack, WebP pictures.
#include "../examples/stage/Unpack.h"
#include <cmath>
#include <cstdio>
using namespace genesis::stage;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d %s\n",__FILE__,__LINE__,#x); ++failed; } } while (0)

static std::string glb(std::string text, std::string data) {
    while (text.size()%4) text+=' ';
    while (data.size()%4) data+='\0';
    std::string o="glTF"; const auto put=[&](std::size_t v) { const auto x=std::uint32_t(v); o.append(reinterpret_cast<const char*>(&x),4); };
    put(2); put(28+text.size()+data.size()); put(text.size()); put(0x4E4F534A); o+=text; put(data.size()); put(0x004E4942); return o+data;
}
int main() {
    // 100 points of 8 bytes, 98 triangles and 16 normals squeezed onto an octahedron, as gltfpack writes them.
    std::vector<std::uint16_t> points; for (int i=0;i<100;++i) for (int v:{i*7,i*i,1000-i,0}) points.push_back(std::uint16_t(v));
    std::vector<std::uint16_t> index; for (int i=0;i<98;++i) for (int k:{0,1,2}) index.push_back(std::uint16_t(i+k));
    std::vector<float> normals; for (int i=0;i<16;++i) { const float a=float(i)*.4f, h=float(i)/16; normals.insert(normals.end(),{std::cos(a)*std::sqrt(1-h*h),h,std::sin(a)*std::sqrt(1-h*h),0}); }
    std::vector<std::int8_t> octs(64); meshopt_encodeFilterOct(octs.data(),16,4,8,normals.data());
    std::string data, views; const auto add=[&](std::vector<unsigned char> b, std::size_t n, int count, int stride, const char* mode, const char* filter) {
        while (data.size()%4) data+='\0';
        views+=(views.empty() ? "" : ",")+std::string(R"({"buffer":1,"byteLength":)")+std::to_string(count*stride)+R"(,"extensions":{"EXT_meshopt_compression":{"buffer":0,"byteOffset":)"+std::to_string(data.size())+R"(,"byteLength":)"+std::to_string(n)+R"(,"byteStride":)"+std::to_string(stride)+R"(,"count":)"+std::to_string(count)+R"(,"mode":")"+mode+R"(","filter":")"+filter+"\"}}}";
        data.append(reinterpret_cast<const char*>(b.data()),n); };
    std::vector<unsigned char> b(meshopt_encodeVertexBufferBound(100,8)); std::size_t n=meshopt_encodeVertexBuffer(b.data(),b.size(),points.data(),100,8); add(b,n,100,8,"ATTRIBUTES","NONE");
    b.resize(meshopt_encodeIndexBufferBound(index.size(),100)); std::vector<unsigned> wide(index.begin(),index.end()); n=meshopt_encodeIndexBuffer(b.data(),b.size(),wide.data(),wide.size()); add(b,n,int(index.size()),2,"TRIANGLES","NONE");
    b.resize(meshopt_encodeVertexBufferBound(16,4)); n=meshopt_encodeVertexBuffer(b.data(),b.size(),octs.data(),16,4); add(b,n,16,4,"ATTRIBUTES","OCTAHEDRAL");
    const std::size_t picture=data.size(); data+="RIFFpicture"; views+=R"(,{"buffer":0,"byteOffset":)"+std::to_string(picture)+R"(,"byteLength":11})";
    const std::string text=R"({"asset":{"version":"2.0"},"extensionsUsed":["EXT_meshopt_compression","EXT_texture_webp","KHR_mesh_quantization"],"extensionsRequired":["EXT_meshopt_compression"],"bufferViews":[)"+views+R"(],"buffers":[{"byteLength":1},{"byteLength":2}],"images":[{"bufferView":3,"mimeType":"image/webp"}],"textures":[{"extensions":{"EXT_texture_webp":{"source":0}}}]})";
    std::string out, why; CHECK(unpack(glb(text,data),out,why)); if (!why.empty()) std::printf("%s\n",why.c_str());
    std::uint32_t head=0, all=0; std::memcpy(&head,out.data()+12,4); std::memcpy(&all,out.data()+8,4); CHECK(all==out.size()); Json d=Json::parse(out.substr(20,head)); const char* bin=out.data()+28+head;
    const auto at=[&](int i) { return bin+d["bufferViews"].items()[std::size_t(i)].getInt("byteOffset"); };
    CHECK(!std::memcmp(at(0),points.data(),800)); CHECK(!d["bufferViews"].items()[0]["extensions"].isObject());
    // A triangle may start at another corner, its side stays.
    std::vector<std::uint16_t> got(index.size()); std::memcpy(got.data(),at(1),got.size()*2); bool same=true;
    for (std::size_t t=0;t<got.size();t+=3) { bool one=false; for (int r=0;r<3;++r) one|=got[t]==index[t+std::size_t(r)] && got[t+1]==index[t+std::size_t((r+1)%3)] && got[t+2]==index[t+std::size_t((r+2)%3)]; same&=one; } CHECK(same);
    for (int i=0;i<16;++i) for (int k=0;k<3;++k) CHECK(std::fabs(float(reinterpret_cast<const std::int8_t*>(at(2))[i*4+k])/127-normals[std::size_t(i*4+k)])<.03f);
    CHECK(d["images"].items()[0].getStr("uri")=="picture0.tga"); CHECK(d["textures"].items()[0].getInt("source",-1)==0); CHECK(!d.find("extensionsRequired")); CHECK(d["extensionsUsed"].size()==1);
    // Broken files are refused, not read past their end.
    CHECK(!unpack("glTF",out,why)); CHECK(!unpack(glb(text,data.substr(0,200)),out,why)); std::string bad=data; bad[0]=0; CHECK(!unpack(glb(text,bad),out,why));
    const std::uint8_t dots[8]{1,2,3,4,5,6,7,8}; const std::string t=tga(dots,2,1); CHECK(t.size()==26 && t[18]==3 && t[20]==1 && t[21]==4 && t[17]==0x28);
    // A phone keeps the skin and every third shell of fur.
    std::string shells=R"({"materials":[{},{"alphaMode":"MASK"}],"meshes":[{"primitives":[{"material":0})"; for (int i=0;i<10;++i) shells+=R"(,{"material":1,"indices":)"+std::to_string(i)+"}";
    Json fur=Json::parse(shells+"]}]}"); thinLayers(fur); const Json left=fur["meshes"].items()[0]["primitives"]; CHECK(left.size()==4 && left.items()[0].getInt("material",-1)==0 && left.items()[1].getInt("indices")==1 && left.items()[3].getInt("indices")==7);
    if (!failed) std::printf("stage: packed models open\n");
    return failed ? 1 : 0;
}

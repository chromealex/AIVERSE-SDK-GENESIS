// What the animals cost the processor in one picture, without a window or a video card: the rules (Fauna.h), then poses, feet and the list of draws (Herd.h).
//   world_herd_pace [--limit K] fauna.json BODY FOLDER [COUNT ...]
// FOLDER: examples/world/animals. COUNT animals of every walking kind of BODY stand and walk round the eye from five metres to a kilometre and a half,
// thicker near it; a step of the clock is 1/30 s. --limit K: fails when the poses of COUNT animals make more than K matrices of whole skeletons a picture,
// a number that does not hang on the machine.
#include "FaunaTable.h"
#include "BodyFile.h"
#include "Herd.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; using gw::Vec;

/// Takes every call and draws nothing.
struct Idle final : gfx::Device {
    gfx::DeviceInfo about; std::string none; std::uint32_t last=0; long draws=0, bytes=0;
    const gfx::DeviceInfo& info() const override { return about; }
    bool supports(gfx::PixelFormat f) const override { return f!=gfx::PixelFormat::BC7; }
    gfx::BufferHandle createBuffer(const gfx::BufferDesc&) override { return {++last}; }
    void updateBuffer(gfx::BufferHandle, const void*, std::size_t, std::size_t) override {}
    void destroyBuffer(gfx::BufferHandle) override {}
    gfx::TextureHandle createTexture(const gfx::TextureDesc&) override { return {++last}; }
    void updateTexture(gfx::TextureHandle, int, int, int, int h, const void*, int pitch) override { bytes+=long(h)*pitch; }
    void destroyTexture(gfx::TextureHandle) override {}
    gfx::ShaderHandle createShader(const gfx::ShaderDesc&) override { return {++last}; }
    void destroyShader(gfx::ShaderHandle) override {}
    gfx::PipelineHandle createPipeline(const gfx::PipelineDesc&) override { return {++last}; }
    void destroyPipeline(gfx::PipelineHandle) override {}
    const std::string& lastError() const override { return none; }
    void beginFrame(int, int) override {} void endFrame() override {} void beginPass(const gfx::PassDesc&) override {} void endPass() override {}
    bool beginRenderTargets(const gfx::RenderTargetPassDesc&) override { return true; }
    void setViewport(const gfx::Rect&) override {} void setScissor(const gfx::Rect&) override {} void setPipeline(gfx::PipelineHandle) override {}
    void setVertexBuffer(gfx::BufferHandle, std::size_t) override {} void setIndexBuffer(gfx::BufferHandle, std::size_t) override {} void setTexture(int, gfx::TextureHandle) override {} void setUniforms(int, const void*, std::size_t) override {}
    void draw(std::uint32_t, std::uint32_t) override { ++draws; } void drawIndexed(std::uint32_t, std::uint32_t, std::int32_t, std::uint32_t) override { ++draws; }
};

int main(int argc, char** argv) {
    double limit=0; std::vector<std::string> a; for (int i=1;i<argc;++i) if (std::string(argv[i])=="--limit" && i+1<argc) limit=std::atof(argv[++i]); else a.push_back(argv[i]);
    if (a.size()<3) { std::fprintf(stderr,"world_herd_pace [--limit K] fauna.json BODY FOLDER [COUNT ...]\n"); return 2; }
    const std::string text=gw::bodyfile::slurp(a[0]); const gp::Json table(text); const auto kinds=gw::faunaKinds(table,a[1]); const double R=6371000;
    std::vector<int> counts; for (std::size_t i=3;i<a.size();++i) counts.push_back(std::atoi(a[i].c_str())); if (counts.empty()) counts={50,150,400};
    long asked=0; const auto ground=[&](Vec d, double& h, Vec* n) { ++asked; const double x=d.y*R, y=d.z*R; h=100+1.6*std::sin(x*.035)*std::cos(y*.03)+.25*std::sin(x*.21+1)*std::sin(y*.17);
        if (n) { const double p=1.6*.035*std::cos(x*.035)*std::cos(y*.03)+.25*.21*std::cos(x*.21+1)*std::sin(y*.17), q=-1.6*.03*std::sin(x*.035)*std::sin(y*.03)+.25*.17*std::sin(x*.21+1)*std::cos(y*.17); *n=gp::normalize(d-Vec{0,1,0}*p-Vec{0,0,1}*q); } return true; };
    Idle dev; gw::Herd herd(gw::Herd::Air{0,[](int) { return std::string(); },[](gfx::Device&, int) {},false},[] {},"",[&](int, Vec d, double& h) { return ground(d,h,nullptr); });
    herd.floor=[&](const gw::Frame&) { return [&](Vec d, double& h, Vec* n) { return ground(d,h,n); }; }; if (!herd.init(dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
    struct One { int kind; double length, stride, speed; }; std::vector<One> all; const std::vector<std::uint8_t> grey(16*16*4,128);
    for (std::size_t i=0;i<kinds.size();++i) { if (kinds[i].flies() || kinds[i].rooted()) continue; const std::string name=table.word("planets."+a[1]+".kinds."+std::to_string(i)+".file"); const int k=herd.kind(dev,name,gw::bodyfile::body(a[2]+"/"+name+".glb.gz"),kinds[i].speed);
        if (k<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; } for (int t=0;t<3;++t) herd.picture(dev,k,t,16,16,grey.data()); all.push_back({k,kinds[i].length,herd.stride(k),kinds[i].speed}); }
    if (all.empty()) { std::fprintf(stderr,"nobody walks there\n"); return 1; }
    const Vec up=gp::direction(0,0), east{0,0,-1}, north{0,1,0}; double floor; ground(up,floor,nullptr); int bad=0; double now=0;
    std::printf("%zu kinds\n%8s %8s %8s %10s %10s %10s %8s\n",all.size(),"animals","rows","ms","worst ms","poses","ground","draws");
    for (const int count:counts) {
        std::vector<gw::Beast> list; std::vector<double> times; std::uint32_t d=12345; const auto roll=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; }; std::vector<double> x, y, v;
        for (int i=0;i<count;++i) { const auto& k=all[std::size_t(i)%all.size()]; const double r=5*std::pow(300.,std::pow((i+.5)/count,.6)), w=(roll()-.5)*1.1; gw::Beast b; b.id=std::uint32_t(count*1000+i+1); b.kind=k.kind; b.heading=roll()*6.28; b.led=true; b.act=b.was=i%2 ? gw::Deed::Walk : i%4 ? gw::Deed::Look : gw::Deed::Graze; x.push_back(r*std::sin(w)); y.push_back(r*std::cos(w)); v.push_back(b.act==gw::Deed::Walk ? k.speed : 0); list.push_back(b); }
        long poses=0, draws=0, calls=0; const int warm=60, frames=240;
        for (int n=0;n<warm+frames;++n) {
            now+=1/30.; for (std::size_t i=0;i<list.size();++i) { auto& b=list[i]; const auto& k=all[i%all.size()]; x[i]+=std::sin(b.heading)*v[i]/30; y[i]+=std::cos(b.heading)*v[i]/30; b.phase+=v[i]/30/k.stride; b.dir=gp::normalize(up*R+east*x[i]+north*y[i]); }
            gw::Frame f; f.body=3; f.width=1600; f.height=900; f.seconds=now; f.dt=1/30.f; f.radius=R; f.eye=up*(R+floor+4); f.altitude=4; f.pixels=1e6; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=.62f;
            herd.show(3,list); herd.tend(dev,1/30.); const long p0=herd.posed(), g0=asked, d0=dev.draws; const auto t=std::chrono::steady_clock::now();
            herd.prepare(dev,f); herd.shadow(dev,f); herd.opaque(dev,f);
            if (n<warm) continue; times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()); poses+=herd.posed()-p0; calls+=asked-g0; draws+=dev.draws-d0;
        }
        std::sort(times.begin(),times.end()); const double each=double(poses)/frames; std::printf("%8d %8d %8.2f %10.2f %10.0f %10.0f %8.0f\n",count,herd.drawn(),times[times.size()/2],times[times.size()*98/100],each,double(calls)/frames,double(draws)/frames);
        if (limit>0 && each>limit) { ++bad; std::printf("  FAIL %d animals: %.0f poses a picture, the limit is %.0f\n",count,each,limit); }
    }
    return bad;
}
// What the animals cost the processor in one picture, without a window or a video card: the rules (Fauna.h), then poses, feet and the list of draws (Herd.h).
//   world_herd_pace [--limit K] [--bare] [--near] fauna.json BODY FOLDER [COUNT ...]
// FOLDER: examples/world/animals. COUNT animals of every walking kind of BODY stand and walk round the eye from five metres to a kilometre and a half,
// thicker near it; a step of the clock is 1/30 s. --limit K: fails when the poses of COUNT animals make more than K matrices of whole skeletons a picture,
// a number that does not hang on the machine. Their hides are rough, so fur (Pelt.h) grows on whoever has it, and the count begins when all of it has grown; --bare: smooth hides, no fur.
// --near: all of them stand from eight to forty metres off. systems.json#PLANET in place of BODY's table: the woolly beasts of a made planet (herd_pace_made.cpp), nine of them near.
#include "FaunaTable.h"
#include "BodyFile.h"
#include "Herd.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "herd_pace.h"

namespace gw=genesis::world; namespace gp=genesis::planet; namespace gfx=aiverse::gfx; using gw::Vec;

/// Takes every call and draws nothing.
struct Idle final : gfx::Device {
    gfx::DeviceInfo about; std::string none; std::uint32_t last=0, fur=0; long draws=0, furs=0, faces=0, hairs=0, bytes=0; bool hairy=false;      // fur: the pipeline of locks; furs, hairs: its draws and triangles
    const gfx::DeviceInfo& info() const override { return about; }
    bool supports(gfx::PixelFormat f) const override { return f!=gfx::PixelFormat::BC7; }
    gfx::BufferHandle createBuffer(const gfx::BufferDesc&) override { return {++last}; }
    void updateBuffer(gfx::BufferHandle, const void*, std::size_t, std::size_t) override {}
    void destroyBuffer(gfx::BufferHandle) override {}
    gfx::TextureHandle createTexture(const gfx::TextureDesc&) override { return {++last}; }
    void updateTexture(gfx::TextureHandle, int, int, int, int h, const void*, int pitch) override { bytes+=long(h)*pitch; }
    void destroyTexture(gfx::TextureHandle) override {}
    gfx::ShaderHandle createShader(const gfx::ShaderDesc&) override { return {++last}; }
    void destroyShader(gfx::ShaderHandle) override {}
    gfx::PipelineHandle createPipeline(const gfx::PipelineDesc& d) override { ++last; if (std::string(d.label ? d.label : "")=="herd fur") fur=last; return {last}; }
    void destroyPipeline(gfx::PipelineHandle) override {}
    const std::string& lastError() const override { return none; }
    void beginFrame(int, int) override {} void endFrame() override {} void beginPass(const gfx::PassDesc&) override {} void endPass() override {}
    bool beginRenderTargets(const gfx::RenderTargetPassDesc&) override { return true; }
    void setViewport(const gfx::Rect&) override {} void setScissor(const gfx::Rect&) override {} void setPipeline(gfx::PipelineHandle p) override { hairy=p.id==fur; }
    void setVertexBuffer(gfx::BufferHandle, std::size_t) override {} void setIndexBuffer(gfx::BufferHandle, std::size_t) override {} void setTexture(int, gfx::TextureHandle) override {} void setUniforms(int, const void*, std::size_t) override {}
    void draw(std::uint32_t, std::uint32_t) override { ++draws; }
    void drawIndexed(std::uint32_t n, std::uint32_t, std::int32_t, std::uint32_t copies) override { ++draws; faces+=long(n/3)*std::max(1u,copies); if (hairy) { ++furs; hairs+=long(n/3)*std::max(1u,copies); } }
};

int main(int argc, char** argv) {
    double limit=0; bool bare=false, near=false; std::vector<std::string> a;
    for (int i=1;i<argc;++i) { const std::string w=argv[i]; if (w=="--limit" && i+1<argc) limit=std::atof(argv[++i]); else if (w=="--bare") bare=true; else if (w=="--near") near=true; else a.push_back(w); }
    if (a.size()<3) { std::fprintf(stderr,"world_herd_pace [--limit K] [--bare] [--near] fauna.json BODY FOLDER [COUNT ...]\n"); return 2; }
    const double R=6371000; const bool made=a[0].find("systems.json")!=std::string::npos;
    std::vector<int> counts; for (std::size_t i=3;i<a.size();++i) counts.push_back(std::atoi(a[i].c_str())); if (counts.empty()) counts=made ? std::vector<int>{1,9} : std::vector<int>{50,150,400};
    long asked=0; const auto ground=[&](Vec d, double& h, Vec* n) { ++asked; const double x=d.y*R, y=d.z*R; h=100+1.6*std::sin(x*.035)*std::cos(y*.03)+.25*std::sin(x*.21+1)*std::sin(y*.17);
        if (n) { const double p=1.6*.035*std::cos(x*.035)*std::cos(y*.03)+.25*.21*std::cos(x*.21+1)*std::sin(y*.17), q=-1.6*.03*std::sin(x*.035)*std::sin(y*.03)+.25*.17*std::sin(x*.21+1)*std::cos(y*.17); *n=gp::normalize(d-Vec{0,1,0}*p-Vec{0,0,1}*q); } return true; };
    Idle dev; gw::Herd herd(gw::Herd::Air{0,[](int) { return std::string(); },[](gfx::Device&, int) {},false},[] {},"",[&](int, Vec d, double& h) { return ground(d,h,nullptr); });
    herd.floor=[&](const gw::Frame&) { return [&](Vec d, double& h, Vec* n) { return ground(d,h,n); }; }; if (!herd.init(dev)) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return 1; }
    struct One { int kind; double length, stride, speed; }; std::vector<One> all; const std::vector<std::uint8_t> hide(16*16*4,bare ? 128 : 230);      // roughness: hair grows from 200 up (Herd::kFurry)
    const auto take=[&](const std::string& name, const std::string& glb, double length, double speed) { const int k=herd.kind(dev,name,glb,speed); if (k<0) { std::fprintf(stderr,"%s\n",herd.error().c_str()); return false; }
        for (int t=0;t<3;++t) herd.picture(dev,k,t,16,16,hide.data()); all.push_back({k,length,herd.stride(k),speed}); return true; };
    if (made) { for (const auto& b:woolly(a[0],a[1])) if (!take(b.name,b.glb,b.length,b.speed)) return 1; }
    else { const std::string text=gw::bodyfile::slurp(a[0]); const gp::Json table(text); const auto kinds=gw::faunaKinds(table,a[1]);
        for (std::size_t i=0;i<kinds.size();++i) { if (kinds[i].flies() || kinds[i].rooted()) continue; const std::string name=table.word("planets."+a[1]+".kinds."+std::to_string(i)+".file");
            if (!take(name,gw::bodyfile::body(a[2]+"/"+name+".glb.gz"),kinds[i].length,kinds[i].speed)) return 1; } }
    if (all.empty()) { std::fprintf(stderr,"nobody walks there\n"); return 1; }
    const Vec up=gp::direction(0,0), east{0,0,-1}, north{0,1,0}; double floor; ground(up,floor,nullptr); int bad=0; double now=0;
    std::printf("%zu kinds\n%8s %8s %8s %10s %10s %10s %8s %8s %8s %8s\n",all.size(),"animals","rows","ms","worst ms","poses","ground","draws","of fur","k faces","of fur");
    for (const int count:counts) {
        std::vector<gw::Beast> list; std::vector<double> times; std::uint32_t d=12345; const auto roll=[&] { d=d*1664525u+1013904223u; return double(d>>8)/16777216.; }; std::vector<double> x, y, v;
        for (int i=0;i<count;++i) { const auto& k=all[std::size_t(i)%all.size()]; const double r=near ? 8+32*(i+.5)/count : 5*std::pow(300.,std::pow((i+.5)/count,.6)), w=(roll()-.5)*(near ? .9 : 1.1); gw::Beast b; b.id=std::uint32_t(count*1000+i+1); b.kind=k.kind; b.heading=roll()*6.28; b.led=true; b.act=b.was=i%2 ? gw::Deed::Walk : i%4 ? gw::Deed::Look : gw::Deed::Graze; x.push_back(r*std::sin(w)); y.push_back(r*std::cos(w)); v.push_back(b.act==gw::Deed::Walk ? k.speed : 0); list.push_back(b); }
        long poses=0, draws=0, calls=0, furs=0, faces=0, hairs=0; int warm=60; const int frames=240;
        for (int n=0;n<warm+frames;++n) {
            now+=1/30.; for (std::size_t i=0;i<list.size();++i) { auto& b=list[i]; const auto& k=all[i%all.size()]; x[i]+=std::sin(b.heading)*v[i]/30; y[i]+=std::cos(b.heading)*v[i]/30; b.phase+=v[i]/30/k.stride; b.dir=gp::normalize(up*R+east*x[i]+north*y[i]); }
            gw::Frame f; f.body=3; f.width=1600; f.height=900; f.seconds=now; f.dt=1/30.f; f.radius=R; f.eye=up*(R+floor+4); f.altitude=4; f.pixels=1e6; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; f.camera.setPose({0,0,0},{0,0,0,1}); f.camera.fovY=.62f;
            herd.show(3,list); herd.tend(dev,1/30.); if (n==warm-1 && warm<3000 && herd.busy()) ++warm;      // until all the fur has grown
            const long p0=herd.posed(), g0=asked, d0=dev.draws, u0=dev.furs, c0=dev.faces, h0=dev.hairs; const auto t=std::chrono::steady_clock::now();
            herd.prepare(dev,f); herd.shadow(dev,f); herd.opaque(dev,f);
            if (n<warm) continue; times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()); poses+=herd.posed()-p0; calls+=asked-g0; draws+=dev.draws-d0; furs+=dev.furs-u0; faces+=dev.faces-c0; hairs+=dev.hairs-h0;
        }
        std::sort(times.begin(),times.end()); const double each=double(poses)/frames; std::printf("%8d %8d %8.2f %10.2f %10.0f %10.0f %8.0f %8.0f %8.0f %8.0f\n",count,herd.drawn(),times[times.size()/2],times[times.size()*98/100],each,double(calls)/frames,double(draws)/frames,double(furs)/frames,double(faces)/frames/1000,double(hairs)/frames/1000);
        if (limit>0 && each>limit) { ++bad; std::printf("  FAIL %d animals: %.0f poses a picture, the limit is %.0f\n",count,each,limit); }
    }
    return bad;
}

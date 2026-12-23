// Stills of the history of the Universe on a headless GLES 3 context: Cosmos.h alone, without the engine's renderer.
//   node cosmos_check.mjs 28 36 64g | cosmos_check WEB RELIC DISC GALAXIES WxH OUT        a line of numbers for each still, OUT-<name>.jpg
// OUT's fellows from the environment: WORLDS, PAST (cosmos/worlds.webp, past.webp) and PHOTO (earth-half.jpg), as png or jpg.
// WEB: cosmos/web.bin unpacked; RELIC, DISC: cosmos/relic.webp and site/galaxy.webp saved as png or jpg; GALAXIES: galaxies/galaxies.bin. A name with
// a colon turns and brings nearer: 64:yaw:pitch:zoom. PHONE=1: as a phone draws it. Prints the time of a frame, here that of a software driver.
#include "Cosmos.h"
#include "Galaxies.h"
#include <chrono>
#include <EGL/egl.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#define STB_IMAGE_IMPLEMENTATION
#include "third_party/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write/stb_image_write.h"

namespace gw=genesis::world;
namespace gfx=aiverse::gfx;

static bool context() {
    const EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint n=0; EGLConfig c{};
    if(d==EGL_NO_DISPLAY || !eglInitialize(d,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_ES_API)) return false;
    const EGLint want[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    if(!eglChooseConfig(d,want,&c,1,&n) || n!=1) return false;
    const EGLint size[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE}, version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    const auto s=eglCreatePbufferSurface(d,c,size); const auto x=eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    return s!=EGL_NO_SURFACE && x!=EGL_NO_CONTEXT && eglMakeCurrent(d,s,s,x);
}

int main(int argc, char** argv) {
    if(argc<7) return 2;
    if(!context()) { std::fprintf(stderr,"no GLES 3 context\n"); return 77; }
    auto dev=gfx::createGLDevice(gfx::Backend::GLES3); int W=1280, H=720; std::sscanf(argv[5],"%dx%d",&W,&H); const std::string out=argv[6];
    const auto bytes=[](const char* f) { std::ifstream in(f,std::ios::binary); return std::string{std::istreambuf_iterator<char>(in),{}}; };
    gw::Cosmos cosmos; if(!cosmos.init(*dev,std::getenv("PHONE") ? gw::CosmosQuality::phone() : gw::CosmosQuality{})) { std::fprintf(stderr,"%s\n",cosmos.error().c_str()); return 1; }
    const auto web=bytes(argv[1]); if(!cosmos.web(*dev,reinterpret_cast<const std::uint8_t*>(web.data()),web.size())) std::fprintf(stderr,"no web\n");
    for(int k=0;k<2;++k) { int w=0, h=0, n=0; if(auto* p=stbi_load(argv[2+k],&w,&h,&n,4)) { cosmos.picture(*dev,k ? gw::Cosmos::Disc : gw::Cosmos::Relic,w,h,p); stbi_image_free(p); } else std::fprintf(stderr,"no %s\n",argv[2+k]); }
    for(const char* name:{"WORLDS","PHOTO","PAST"}) if(const char* f=std::getenv(name)) { int w=0, h=0, n=0; if(auto* p=stbi_load(f,&w,&h,&n,4)) { if(name[1]=='A') cosmos.past(*dev,w,h,p); else cosmos.picture(*dev,name[0]=='W' ? gw::Cosmos::Worlds : gw::Cosmos::Photo,w,h,p); stbi_image_free(p); } else std::fprintf(stderr,"no %s\n",f); }
    const auto rows=bytes(argv[4]); const auto near=gw::Galaxies::places(reinterpret_cast<const std::uint8_t*>(rows.data()),rows.size()); cosmos.around(*dev,near.data(),int(near.size()/4));
    gfx::TextureDesc t; t.width=W; t.height=H; t.renderTarget=true; cosmos.screen=dev->createTexture(t); std::string line, name; bool all=true; double yaw=0, pitch=0, zoom=1;
    while(std::getline(std::cin,line)) {
        std::istringstream in(line); auto& n=cosmos.now; in>>name>>n.gyr>>n.a>>n.kelvin>>n.growth>>n.fog>>n.relic>>n.web>>n.galaxy>>n.cloud>>n.measured>>n.early>>cosmos.far>>cosmos.farGalaxy>>yaw>>pitch>>zoom>>n.bang>>n.slide>>n.near>>n.stars>>n.sky>>n.lead>>n.solar; for(double& v:cosmos.system) in>>v; if(!in) return 2;
        cosmos.turn(yaw,pitch); cosmos.zoom(zoom); const auto begun=std::chrono::steady_clock::now(); bool saved=false; dev->beginFrame(W,H); cosmos.frame(*dev,W,H,.001);
        dev->captureTexture(cosmos.screen,[&](int w,int h,std::vector<std::uint8_t> o) { for(std::size_t i=3;i<o.size();i+=4) o[i]=255; saved=w>0 && stbi_write_jpg((out+"-"+name+".jpg").c_str(),w,h,4,o.data(),90); }); dev->endFrame();
        std::printf("%s: %.4g Gyr, across %.4g, sun %.2f %.2f %.2f, %.0f ms %s\n",name.c_str(),n.gyr,cosmos.across(),cosmos.sun().x,cosmos.sun().y,cosmos.sun().strength,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count(),std::string(dev->lastError()).c_str());
        cosmos.turn(-yaw,-pitch); cosmos.zoom(1/zoom); all=all && saved;
    }
    return all ? 0 : 1;
}

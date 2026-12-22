// Small pictures of planets for the pages around the viewer (examples/catalog/view.js), drawn by the engine: its RHI and nothing else.
// The page owns the canvas and calls draw(); there is no loop here.
#include "Look.h"
#include "Volume.h"
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <memory>

namespace gfx=aiverse::gfx;
using genesis::world::Look;

static std::unique_ptr<gfx::Device> device;
static genesis::world::Program program;

extern "C" {
/// canvas: a CSS selector. 0: no WebGL 2 here or the shader did not build.
EMSCRIPTEN_KEEPALIVE int pictures_open(const char* canvas) {
    EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a);
    a.majorVersion=2; a.minorVersion=0; a.alpha=EM_TRUE; a.premultipliedAlpha=EM_TRUE; a.depth=EM_FALSE; a.antialias=EM_FALSE;
    a.preserveDrawingBuffer=EM_TRUE;    // the page copies the picture out after the call
    const auto context=emscripten_webgl_create_context(canvas,&a);
    if (context<=0 || emscripten_webgl_make_context_current(context)!=EMSCRIPTEN_RESULT_SUCCESS) return 0;
    device=gfx::createGLDevice(gfx::Backend::GLES3);
    if (device && program.init(*device,"planet picture",{genesis::world::kLookGlsl,0,1,{gfx::PixelFormat::RGBA8}})) return 1;
    emscripten_log(EM_LOG_ERROR,"planet picture: %s",device ? program.error().c_str() : "no device"); return 0;
}
/// Clears the canvas, width x height pixels, and draws `count` planets into cells of `cell` pixels, row by row from the top left.
EMSCRIPTEN_KEEPALIVE void pictures_draw(const Look* looks, int count, int cell, int width, int height) {
    if (!device || cell<=0 || width<cell) return;
    const int row=width/cell;
    device->beginFrame(width,height);
    gfx::PassDesc p; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=p.clearColor[3]=0; p.clearDepthEnabled=false; p.requireLinkedPrograms=true;
    device->beginPass(p); program.use(*device);
    for (int i=0;i<count;++i) {
        device->setViewport({(i%row)*cell,(i/row)*cell,cell,cell});
        device->setUniforms(0,looks+i,sizeof(Look)); device->draw(3);
    }
    device->endPass(); device->endFrame();
}
}
int main() { return 0; }

/// The library looks for a program; this module only answers calls.
int aiverseMain(int, char**) { return 0; }

// One model on a small canvas of a page, drawn by AIVERSE. stage.js owns the page's side: canvas, hands, clock, files.
#include "Field.h"
#include "Microbes.h"
#include "Plain.h"
#include "Unpack.h"
#include "engine/render/Animation.h"
#include <cstdlib>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <map>

using namespace genesis::stage;

EM_JS_DEPS(stage,"$specialHTMLTargets");
EM_JS(void,stage_canvas,(),{specialHTMLTargets["!stage"]=Module["stage"];});

namespace {
struct Body { std::unique_ptr<render::Model> model, marked; std::string plain; int clip=-1; float scale=1, ground=0; float3 at{}; std::vector<render::mat4> world; };
struct Stage {
    std::unique_ptr<gfx::Device> dev; render::Renderer3D r; EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context=0;
    std::map<int,Image> pictures; std::map<std::string,Body> bodies; std::string shown, error; std::unique_ptr<Field> field; std::unique_ptr<Floor> floor; std::unique_ptr<Plain> plain; float floorAt[4]{};
    bool phone=false, alpha=true, marks=false; float back[3]{}; float bounds[6]{};
} S;

float3 root(float3 c) { return {std::sqrt(c.x),std::sqrt(c.y),std::sqrt(c.z)}; }
std::unique_ptr<render::Model> open(const std::string& plain) {
    std::vector<std::string> warnings; auto m=render::loadGltf("body.glb",plain,[](const std::string& path, std::string& out) {
        const auto at=path.find("picture"); if (at==std::string::npos) return false; const auto i=S.pictures.find(std::atoi(path.c_str()+at+7)); if (i==S.pictures.end()) return false; out=tga(i->second.rgba.data(),i->second.width,i->second.height); return true; },&warnings);
    if (m) m->batching.autoLod=false; return m;
}
bool put(const char* key, std::unique_ptr<render::Model> m) { if (m && S.plain) m->batching.allowGeometryPool=false; if (!m || !render::uploadModel(*S.dev,*m,false)) { S.error=std::string(key)+": the model did not go to the video card"; return false; } auto& b=S.bodies[key]; if (b.model) render::releaseModel(*S.dev,*b.model); b.model=std::move(m); return true; }
void draw(Body& b, float turn, float time) {
    auto& m=S.marks && b.marked ? *b.marked : *b.model; render::ModelDraw d; d.model=&m; const float c=std::cos(turn)*b.scale, s=std::sin(turn)*b.scale; auto& w=d.world; w.at(0,0)=c; w.at(0,2)=s; w.at(1,1)=b.scale; w.at(2,0)=-s; w.at(2,2)=c; w.at(0,3)=b.at.x; w.at(1,3)=b.at.y-b.ground*b.scale; w.at(2,3)=b.at.z;
    if (b.clip>=0) { const auto& clip=m.clips[std::size_t(b.clip)]; render::Pose p; render::bindPose(m,p); render::sampleClip(clip,clip.duration>0 ? std::fmod(time,clip.duration) : 0,p); render::worldMatrices(m,p,b.world); d.nodeWorld=&b.world; }
    if (S.plain) S.plain->add(m,d.world,d.nodeWorld); else S.r.drawModel(d);
}
} // namespace

int aiverseMain(int, char**) { return 0; }

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* stage_error() { return S.error.c_str(); }
/// alpha: the page shows through. shadows: 0 none, 1 light, 2 fine.
EMSCRIPTEN_KEEPALIVE int stage_open(int phone, int alpha, int shadows) {
    stage_canvas(); EmscriptenWebGLContextAttributes a; emscripten_webgl_init_context_attributes(&a); a.majorVersion=2; a.depth=true; a.antialias=true; a.alpha=alpha; a.premultipliedAlpha=true;
    S.context=emscripten_webgl_create_context("!stage",&a); if (S.context<=0) { S.error="no WebGL 2"; return 0; } emscripten_webgl_make_context_current(S.context);
    S.phone=phone; S.alpha=alpha; S.dev=gfx::createGLDevice(gfx::Backend::GLES3);
    // Programs are built behind the page: what waits for one is left out of the picture, and stage.js draws again until none is waited for. Direct3D builds that of a model for half a minute.
    if (S.dev) S.dev->setDeferredShaderBuild(true);
    if (!S.dev || !S.r.init(*S.dev)) { S.error="the engine did not start"; return 0; }
    S.r.setShadowQuality(shadows==2 ? render::ShadowQuality::High : shadows ? render::ShadowQuality::Low : render::ShadowQuality::Off); S.r.setMaterialQuality(phone ? render::MaterialQuality::Low : render::MaterialQuality::High);
    if (phone) { S.plain=std::make_unique<Plain>(); if (!S.plain->init(*S.dev)) { S.error=S.plain->error(); return 0; } }
    auto& l=S.r.lighting; l.srgbModels=true; l.tonemap=false; l.fogDensity=0; l.sunDir=normalize({3,6,4}); l.sunColor={1,1,1}; l.sunIntensity=.7f; l.skyColor=root(lit(0xe8f0ff)*.54f); l.groundColor=root(lit(0x6b5a45)*.54f);
    return 1;
}
/// A decoded picture: of the model that comes next, by its number in the file, or of the plain.
EMSCRIPTEN_KEEPALIVE void stage_picture(int n, const std::uint8_t* rgba, int w, int h) { Image i; i.width=w; i.height=h; i.rgba.assign(rgba,rgba+std::size_t(w)*std::size_t(h)*4); S.pictures[n]=std::move(i); }
/// clips: names in the order of wish, "Walk|Swim". ground: height of the soles in the model.
EMSCRIPTEN_KEEPALIVE int stage_load(const char* key, const char* bytes, int size, const char* clips, float ground, int keep) {
    std::string plain; if (!unpack(std::string(bytes,std::size_t(size)),plain,S.error,S.phone)) return 0; std::unique_ptr<render::Model> m;
    try { m=open(plain); } catch (const std::exception& e) { S.error=e.what(); }
    if (!m) return 0; const auto lo=m->boundsMin, hi=m->boundsMax; S.bounds[0]=lo.x; S.bounds[1]=lo.y; S.bounds[2]=lo.z; S.bounds[3]=hi.x; S.bounds[4]=hi.y; S.bounds[5]=hi.z;
    int clip=m->clips.empty() ? -1 : 0; for (std::string_view all=clips;!all.empty();) { const auto n=all.find('|'); if (const int c=m->findClip(std::string(all.substr(0,n))); c>=0) { clip=c; break; } if (n==all.npos) break; all.remove_prefix(n+1); }
    if (!put(key,std::move(m))) return 0; auto& b=S.bodies[key]; b.clip=clip; b.ground=ground; if (keep) b.plain=std::move(plain); if (!keep) S.pictures.clear(); return 1;
}
EMSCRIPTEN_KEEPALIVE const float* stage_bounds() { return S.bounds; }
EMSCRIPTEN_KEEPALIVE void stage_show(const char* key, float scale) { S.shown=key; S.bodies[key].scale=scale; }
/// Colours every part of the body by "part=rrggbb;...", "*" for the rest: joints are named after the parts (body_3, limb0_L_2).
EMSCRIPTEN_KEEPALIVE int stage_paint(int on, const char* colours) {
    S.marks=on; auto& b=S.bodies[S.shown]; if (!on || b.marked || b.plain.empty()) return 1; std::unique_ptr<render::Model> m; try { m=open(b.plain); } catch (const std::exception& e) { S.error=e.what(); } if (!m) return 0;
    std::map<std::string,std::uint32_t> by; for (std::string_view all=colours;!all.empty();) { const auto n=all.find(';'); const auto one=all.substr(0,n); const auto e=one.find('='); if (e!=one.npos) { const float3 c=lit(std::uint32_t(std::strtoul(std::string(one.substr(e+1)).c_str(),nullptr,16))); const auto q=[](float x) { return std::uint32_t(x*255+.5f); }; by[std::string(one.substr(0,e))]=q(c.x)|q(c.y)<<8|q(c.z)<<16|255u<<24; } if (n==all.npos) break; all.remove_prefix(n+1); }
    const auto colour=[&](const std::string& name) { std::size_t n=0; while (n<name.size() && name[n]>='a' && name[n]<='z') ++n; const auto i=by.find(name.substr(0,n)); return i==by.end() ? by["*"] : i->second; };
    for (auto& a:m->materials) { Material p; p.name=a.name; p.roughness=.8f; p.doubleSided=true; a=p; }
    const auto* skin=m->skins.empty() ? nullptr : &m->skins[0]; for (auto& mesh:m->meshes) for (auto& p:mesh.primitives) for (std::uint32_t i=0;i<p.vertexCount;++i) { auto& v=m->vertices[p.firstVertex+i]; if (!skin || p.jointPalette.empty()) { v.color=by["*"]; continue; }
        int k=0; for (int j=1;j<4;++j) if (v.weights[j]>v.weights[k]) k=j; const std::size_t j=v.joints[k]<p.jointPalette.size() ? p.jointPalette[v.joints[k]] : 0; v.color=j<skin->joints.size() ? colour(m->nodes[std::size_t(skin->joints[j])].name) : by["*"]; }
    if (S.plain) m->batching.allowGeometryPool=false; if (!render::uploadModel(*S.dev,*m,false)) return 0; b.marked=std::move(m); b.plain.clear(); S.pictures.clear(); return 1;
}
EMSCRIPTEN_KEEPALIVE int stage_microbes(const char* look, int close) {
    const Palette pal=paletteOf(look); const bool cellsShown=close || pal.dark; const float fine=S.phone ? .45f : 1; if (!put("microbes",cellsShown ? cells(pal,fine) : mat(pal,fine))) return 0; S.shown="microbes";
    auto& l=S.r.lighting; l.tonemap=true; l.sunDir=kSun; l.sunColor=root(lit(0xfff3e0)); l.sunIntensity=.8f; l.skyColor=root({.54f,.55f,.56f}); l.groundColor=root({.26f,.25f,.24f}); l.shadowSoftness=cellsShown ? .8f : .12f;
    const float k=!cellsShown ? 7.5f : pal.dark ? 24.f : 36.f; S.r.setShadowBounds({-k,cellsShown ? -k*.7f : -5.3f,-k},{k,cellsShown ? k*.7f : 1.2f,k});
    if (cellsShown) { const float3 c=lit(pal.dark ? 0x101614 : 0x0e1a17); l.fogColor=root(c); l.fogDensity=pal.dark ? .012f : .011f; S.back[0]=float((pal.dark ? 0x10 : 0x0e))/255; S.back[1]=float(pal.dark ? 0x16 : 0x1a)/255; S.back[2]=float(pal.dark ? 0x14 : 0x17)/255; S.alpha=false; }
    return pal.dark ? 2 : cellsShown ? 1 : 0x10;
}
/// The plain; pictures 0..2 are its soil, 3..5 the rock of its stones.
EMSCRIPTEN_KEEPALIVE int stage_field(float poleX, float poleZ) {
    const Image soil[3]{S.pictures[0],S.pictures[1],S.pictures[2]}; S.field=std::make_unique<Field>(); if (!S.field->init(*S.dev,soil,S.phone)) { S.error=S.field->error(); return 0; }
    auto stones=Field::things(S.phone ? 18 : 42); for (int i=0;i<3;++i) { Image p=S.pictures[3+i]; p.name="rock"+std::to_string(i); stones->images.push_back(std::move(p)); } auto& m=stones->materials[0]; m.baseTex=0; m.normalTex=1; m.mrTex=2; m.metallic=0;
    if (S.phone) { stones->images.resize(1); m.normalTex=m.mrTex=-1; } else for (auto& p:stones->meshes[0].primitives) render::generateTangents(stones->vertices,stones->indices,p.firstIndex,p.indexCount);
    S.pictures.clear(); if (!put("stones",std::move(stones)) || !put("pole",Field::pole())) return 0; S.bodies["pole"].at={poleX,0,poleZ};
    S.field->light(S.r.lighting); S.r.lighting.tonemap=true; S.r.setShadowBounds({-4.5f,-.2f,-3},{4.5f,3.5f,3}); return 1;
}
/// Light of a portrait: sky colour rrggbb, a floor that shows the shadow alone under a body `size` wide with its middle at x, y, z.
EMSCRIPTEN_KEEPALIVE int stage_portrait(int sky, float x, float floor, float z, float y, float size) {
    if (!S.floor) { S.floor=std::make_unique<Floor>(); if (!S.floor->init(*S.dev)) { S.error=S.dev->lastError(); return 0; } }
    S.floorAt[0]=x; S.floorAt[1]=floor; S.floorAt[2]=z; S.floorAt[3]=size*1.2f; auto& l=S.r.lighting; l.sunDir=normalize({2,4,3}); l.sunIntensity=.764f; l.skyColor=root(lit(std::uint32_t(sky))*.51f); l.groundColor=root(lit(0x6b5a45)*.51f); l.shadowSoftness=size*.004f;
    S.r.setShadowPrecision(std::max(size*.02f,.01f),std::clamp(size*.1f,.01f,100.f),std::clamp(size*.1f,.01f,100.f),1.f,3.f); S.r.setShadowBounds({x-size*1.2f,floor-size*.01f,z-size*1.2f},{x+size*1.2f,y+size*.6f,z+size*1.2f}); return 1;
}
/// Length of the clip that plays, seconds, and whether it is the resting one.
EMSCRIPTEN_KEEPALIVE float stage_clip(const char* key) { auto& b=S.bodies[key]; if (!b.model || b.clip<0) return 0; const auto& c=b.model->clips[std::size_t(b.clip)]; return c.name=="Idle" ? -c.duration : c.duration; }
EMSCRIPTEN_KEEPALIVE void stage_pole(float x, float z) { S.bodies["pole"].at={x,0,z}; }
EMSCRIPTEN_KEEPALIVE void stage_draw(int w, int h, float ex, float ey, float ez, float tx, float ty, float tz, float fov, float zNear, float zFar, float shiftX, float shiftY, float turn, float time) {
    emscripten_webgl_make_context_current(S.context); const float3 eye{ex,ey,ez}, to{tx,ty,tz}, d=eye-to; render::Camera c; c.target=to; c.distance=length(d); c.pitch=std::asin(std::clamp(d.y/c.distance,-1.f,1.f)); c.yaw=std::atan2(d.x,d.z); c.fovY=fov; c.zNear=zNear; c.zFar=zFar; c.lensShift={shiftX,shiftY};
    S.dev->beginFrame(w,h); S.r.beginScene(c,w,h);
    if (S.plain) S.plain->begin();
    if (S.field) { draw(S.bodies["stones"],0,0); draw(S.bodies["pole"],0,0); }
    if (const auto i=S.bodies.find(S.shown);i!=S.bodies.end() && i->second.model) draw(i->second,turn,time);
    // Near things first: what they cover is not coloured twice.
    if (S.plain) S.plain->draw(S.r);
    if (S.field) S.field->draw(*S.dev,S.r);
    if (S.floor) S.floor->draw(S.r,{S.floorAt[0],S.floorAt[1],S.floorAt[2]},S.floorAt[3]);
    gfx::PassDesc p; for (int i=0;i<3;++i) p.clearColor[i]=S.back[i]; p.clearColor[3]=S.alpha ? 0.f : 1.f; S.r.render(p); S.dev->endPass(); S.dev->endFrame();
    if (!S.r.modelError().empty()) S.error=S.r.modelError();
}
EMSCRIPTEN_KEEPALIVE void stage_close() {
    if (!S.dev) return; emscripten_webgl_make_context_current(S.context); for (auto& [k,b]:S.bodies) for (auto* m:{&b.model,&b.marked}) if (*m) render::releaseModel(*S.dev,**m); S.bodies.clear(); if (S.field) S.field->shutdown(*S.dev); S.field.reset(); if (S.plain) S.plain->shutdown(*S.dev); S.plain.reset(); if (S.floor) S.floor->shutdown(*S.dev); S.floor.reset(); S.r.shutdown(); S.dev.reset(); emscripten_webgl_destroy_context(S.context);
}
}

#pragma once
// Animals of the world viewer, drawn by AIVERSE: the skin and bones of tools/blender/beasts.py through the engine's glTF loader and
// animation code, feet on the ground that is drawn (Tread.h), light, shadow and haze of the scene. Who stands where is not decided here:
// show() takes the list every frame, from the walk or from the rules of a planet's fauna.
//   tools/world/herd.mjs makes the files: meshes near, middle, far and mark, the last one for animals of a few pixels.
// Nobody appears before the eye: an animal grows out of less than a pixel in the distance, or waits until nobody looks at its place.
// Copies change by a mask of noise over a third of a second.
// Memory: pictures are packed as BC7 where the card knows it, a few squares a frame, and a model nobody has been near for kIdle seconds
// gives back its pictures and meshes; its number stays, alive() is false, and the page fetches the file again when it is needed.
// Close up the hide itself is drawn from numbers (Hide.h): hairs, leather, scales, feathers.
// Fur (Pelt.h) grows on the fine part by itself, a few hundred locks a frame, once the picture of roughness has told where the skin is bare.
#include "Bc7.h"
#include "Beast.h"
#include "Crawl.h"
#include "Grain.h"
#include "Habits.h"
#include "Hide.h"
#include "Hold.h"
#include "../../src/CreatureEye.h"
#include "../../src/Grime.h"
#include "Jaw.h"
#include "Room.h"
#include "Moves.h"
#include "Guard.h"
#include "Pelt.h"
#include "Stature.h"
#include "Rolling.h"
#include "Tail.h"
#include "Prints.h"
#include "Tread.h"
#include "Trample.h"
#include "Volume.h"
#include "engine/render/Animation.h"
#include "engine/render/Model.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <chrono>
#include <deque>
#include <functional>
#include <unordered_map>

namespace genesis::world {
using aiverse::render::mat4;

class Herd final : public Layer {
public:
    struct Air { int textures=0; std::function<std::string(int)> glsl; std::function<void(gfx::Device&,int)> bind; bool phone=false; };
    /// air: as for the sea; sunFrame: Renderer3D::bindCustomSunFrame; shadowGlsl: sunShade(); height: ground over the radius at a direction.
    Herd(Air air, std::function<void()> sunFrame, std::string shadowGlsl, std::function<bool(int,Vec,double&)> height)
        : air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)), height_(std::move(height)) {}
    const char* name() const override { return "herd"; }
    /// The ground as it is drawn in this frame, with its normal: feet stand on it. Without one they stand on height().
    std::function<std::function<bool(Vec,double&,Vec*)>(const Frame&)> floor;
    /// Metres along a straight line to a stone or whatever else lies there and is no animal, below 0: nothing. Who crawls goes round it.
    std::function<double(int body, Vec from, Vec way, double far)> solid;
    /// Told of every foot that stands and every trunk near the eye, so that grass and flowers give way.
    Trample* trample=nullptr;
    /// Told of every foot in the snow; snow(direction): how much of it lies there, 0..1. On deep snow a body stands as deep as its prints are.
    Prints* prints=nullptr; std::function<double(Vec)> snow; std::function<planet::Bed(Vec)> bed; Prints::Weather fades; std::uint32_t carved=0; double pull=9.81;      // bed: what else lies there; weather: what fills them; carved: whose prints are pressed into the ground itself (planet/Tracks.h); pull: of the planet, m/s2
    /// The ground under the animals, metres over the radius.
    bool level(int body, Vec d, double& h) const { return height_(body,d,h); }
    /// Stones and trunks round a place, metres from the middle of the body: Layer::stands. Feet come down on the small ones.
    std::function<void(int, Vec, double, double, std::vector<Boulder>&)> stones;
    /// What washes and soils them besides the ground of their herd (Beast::dirt): pull, m/s2, rain a year, mm, and how wet the ground is now, 0 .. 1.
    struct Weather { double g=9.81, rainMm=600, wet=0; bool dirt=true; Dirt land; } weather;      // land: for whoever has no herd and no ground of its own told, residents above all
    float3 bounce{.30f,.24f,.15f};                               // the light of the ground on bellies and legs: grass and dry earth; snow is white (World.cpp)
    /// Locks of fur on bodies of no plan (src/Integument.h); those of beasts that have a name always grow. Off until a real card has said what they cost: close by they cost much more than the skin. Once asked for they grow on what is loaded after that.
    void shag(bool on) { shaggy_=on; if (on) shags_=true; }
    double breeze=1;                                            // how much the wind takes hair along against that of a usual day, as in Grass.h
    float4 life{};                                              // the light living things of this body give at night, as in the air's block (Layer.h aLife)

    /// Adds a model, speed in metres a second at which its clip Walk keeps the feet still. -1: broken.
    int kind(gfx::Device& dev, const std::string& name, const std::string& glb, double speed) {
        try {
            auto k=std::make_unique<Kind>(); k->name=name; std::vector<std::string> warnings;
            k->model=aiverse::render::loadGltf(name+".glb",glb,[](const std::string&, std::string&) { return false; },&warnings);
            k->style=peltOf(name); if (k->style.locks<=0) for (const auto& m:k->model->materials) if (const auto own=peltIn(m.name);own.locks>0) k->style=own;
            for (const auto& m:k->model->materials) dyeIn(m.name,k->dye) || wardrobe::read(m.name,k->closet);
            k->hide=k->style.locks>0 ? Hide::hair(k->style.width) : Hide::of(name); for (const auto& m:k->model->materials) if (const auto own=Hide::in(m.name);own.kind) { k->hide=own; k->grown=m.name.ends_with(" grown"); } else if (m.name=="hide bare") k->hide={};
            if (air_.phone) { k->style.locks/=4; k->style.width*=1.7f; k->style.length*=1.2f; }
            if (prepare(dev,*k,speed)) { kinds_.push_back(std::move(k)); return int(kinds_.size())-1; }
            error_=name+": "+std::string(dev.lastError()); release(dev,*k);
        } catch (const std::exception& e) { error_=e.what(); }
        std::erase_if(jobs_,[&](const Job& j) { return j.kind>=int(kinds_.size()); }); return -1;
    }
    /// A picture of a model that came without them: 0 colour, 1 normals, 2 roughness.
    bool picture(gfx::Device& dev, int kind, int which, int w, int h, const std::uint8_t* rgba) {
        if (!alive(kind) || which<0 || which>2) return false; auto& t=kinds_[std::size_t(kind)]->tex[which]; if (t.valid()) return true;
        return dress(dev,*kinds_[std::size_t(kind)],kind,which,w,h,rgba);
    }
    /// The fine part of a model that is here in its light form again: what kind() was given the first time.
    bool sharpen(gfx::Device& dev, int kind, const std::string& glb) {
        if (!alive(kind)) return false; Kind& k=*kinds_[std::size_t(kind)]; if (k.vb.valid()) return true;
        try {
            std::vector<std::string> warnings; auto m=aiverse::render::loadGltf("again.glb",glb,[](const std::string&, std::string&) { return false; },&warnings);
            join(*m); Jaw::make(*m,k.name); comb(*m,k,shags_); lie(*m,k); blades(*m); return cut(dev,*m,0,kFine,k,k.vb,k.ib) && pictures(dev,*m,k,kind);
        } catch (const std::exception& e) { error_=e.what(); return false; }
    }
    /// Kinds that are in the picture at a size where the light form no longer does: the page brings the fine part again.
    std::vector<int> blurred() { std::vector<int> v; for (std::size_t i=0;i<kinds_.size();++i) { Kind& k=*kinds_[i]; if (k.gone || !k.light || k.vb.valid() || k.unseen>1 || k.asked>0) continue; k.asked=kAgain; v.push_back(int(i)); } return v; }
    /// Kinds here with their fine part, and all that are here.
    std::pair<int,int> kept() const { int fine=0, all=0; for (const auto& k:kinds_) if (!k->gone) { ++all; fine+=k->vb.valid(); } return {fine,all}; }
    bool alive(int kind) const { return kind>=0 && kind<int(kinds_.size()) && !kinds_[std::size_t(kind)]->gone; }
    /// Somebody of it is near or on the way: the model stays.
    void need(int kind) { if (alive(kind)) kinds_[std::size_t(kind)]->unused=0; }
    /// How many pictures wait to be packed, four megabytes each till then.
    int jobs() const { return int(jobs_.size()); }
    /// Pictures are still being packed: the page has to go on drawing.
    bool busy() const { if (!jobs_.empty()) return true; for (const auto& k:kinds_) if ((k->pelt && !k->bald.empty()) || k->furred<k->locks()) return true; return false; }
    /// Once a frame, whoever is shown. Returns the models that have just been given back.
    std::vector<int> tend(gfx::Device& dev, double dt) {
        const auto start=std::chrono::steady_clock::now(); const auto spent=[&] { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(); };
        if (alive(held_)) { Kind& k=*kinds_[std::size_t(held_)]; k.unused=k.unseen=0; }
        // Slow frames are few: a phone gives them a share, not a time, or the queue grows with every kind that comes.
        while (!jobs_.empty() && spent()<(alive(held_) ? std::max(kPackMs,std::min(dt,.1)*300) : air_.phone ? std::max(kPackMs,std::min(dt,.5)*60) : kPackMs)) { Job& j=jobs_.front(); const int w=std::min(kSquare,j.w-j.x), h=std::min(kSquare,j.h-j.y); square_.resize(std::size_t(w)*h*4);
            for (int y=0;y<h;++y) std::memcpy(square_.data()+std::size_t(y)*w*4,j.rgba.data()+(std::size_t(j.y+y)*j.w+j.x)*4,std::size_t(w)*4);
            j.to.add(j.x,j.y,w,h,square_.data()); if ((j.x+=kSquare)>=j.w) { j.x=0; j.y+=kSquare; } if (j.y<j.h) continue;
            auto& t=kinds_[std::size_t(j.kind)]->tex[j.which]; t=j.to.texture(dev,"herd"); 
            if (!t.valid()) { gfx::TextureDesc d; d.width=j.w; d.height=j.h; d.mipmaps=true; d.repeat=false; d.data=j.rgba.data(); t=dev.createTexture(d); }
            jobs_.pop_front(); }
        for (auto& each:kinds_) { Kind& k=*each; if (k.furred<k.locks()) k.furred=std::min(k.locks(),k.furred+std::max(1,int(double(k.style.locks)*std::min(dt,.1)/.8)));
            // The pictures being packed do not hold it up.
            for (bool first=true;k.pelt && !k.bald.empty() && (first || spent()<kPackMs);first=false) { const auto bare=[&](float u, float v) { const auto at=[](float t, int n) { return std::size_t(std::clamp(int((t-std::floor(t))*float(n)),0,n-1)); }; return k.bald[at(v,k.baldH)*std::size_t(k.baldW)+at(u,k.baldW)]<kFurry; };
                const bool all=k.pelt->grow(200,bare); auto& v=k.pelt->vertices; const std::size_t row=std::size_t(k.style.points()), pack=std::size_t(Pelt::kPack)*row; const bool done=all || (air_.phone && std::size_t(k.locks())+v.size()/row>=std::size_t(kNearLocks/4));      // a phone never draws more
                while (v.size()>=pack || (done && !v.empty())) { const std::size_t n=std::min(pack,v.size()); gfx::BufferDesc b; b.size=n*sizeof(v[0]); b.data=v.data(); k.fur.push_back({dev.createBuffer(b),int(n)/k.style.points()}); v.erase(v.begin(),v.begin()+std::ptrdiff_t(n)); }
                if (done) { k.pelt.reset(); drain(k.bald); } } }
        // Out of the picture only the light form stays: the far copies of the body and small pictures.
        for (std::size_t i=0;i<kinds_.size();++i) { Kind& k=*kinds_[i]; if (k.gone) continue; const double t=std::min(dt,.5); k.asked=std::max(0.0,k.asked-t); k.unseen+=t;
            if (!k.light || k.unseen<(k.close ? kTurned : kUnseen)) continue; k.close=false; if (!k.vb.valid() && !k.tex[0].valid()) continue;
            coarse(dev,k); std::erase_if(jobs_,[&](const Job& j) { return j.kind==int(i); }); for (auto& [id,p]:places_) if (p.kind==int(i)) { p.level=std::max(p.level,kFine); p.turn=0; } }
        std::vector<int> left;
        for (std::size_t i=0;i<kinds_.size();++i) { Kind& k=*kinds_[i]; if (k.gone || (k.unused+=std::min(dt,.5))<kIdle) continue; release(dev,k); left.push_back(int(i)); }
        if (!left.empty()) { std::erase_if(jobs_,[&](const Job& j) { return kinds_[std::size_t(j.kind)]->gone; }); std::erase_if(all_,[&](const Beast& b) { return kinds_[std::size_t(b.kind)]->gone; });
            std::erase_if(places_,[&](const auto& p) { return kinds_[std::size_t(p.second.kind)]->gone; }); }      // who comes back comes as a newcomer, not before the eye
        return left;
    }
    /// The camera was put here at once and the ground itself is still coming: animals may come with it.
    void settling(bool on) { settling_=on; }
    /// Where a foot of this kind comes down in its walk (Tread::Fall).
    Tread::Fall fall(int kind, bool left, bool hind) const { const Kind& k=*kinds_[std::size_t(kind)]; Pose p; return Tread::fall(*k.model,k.rig,left,hind,[&](double phase)->const Pose& { Beast b; b.phase=phase; act(k,b,Deed::Walk,0,p); return p; }); }
    /// A foot of an animal that was drawn: metres from the middle of the planet, the way the ground faces there, whether it stands. False: not drawn yet.
    bool footing(std::uint32_t id, int leg, Vec& at, Vec& normal, bool& down) const { const auto i=places_.find(id); if (i==places_.end() || leg<0 || std::size_t(leg)>=i->second.tread.legs.size()) return false; const auto& s=i->second.tread.legs[std::size_t(leg)]; at=s.hold; normal=s.lies; down=s.down; return true; }
    /// This kind stays whole, though nobody of it is in the picture yet, and its pictures come sooner; -1: none. sharp(): all of it is here.
    void hold(int kind) { held_=kind; }
    bool sharp(int kind) const { if (!dressed(kind)) return false; const auto& k=*kinds_[std::size_t(kind)]; return k.vb.valid() && k.tex[0].valid() && k.tex[1].valid() && k.tex[2].valid(); }
    bool dressed(int kind) const { return alive(kind) && kinds_[std::size_t(kind)]->dressed(); }
    double speed(int kind) const { return kinds_[std::size_t(kind)]->speed; }
    double stride(int kind) const { return kinds_[std::size_t(kind)]->stride; }
    /// The run made for it (Moves.h): metres a second, 0 when it has none, and metres in one cycle.
    double runs(int kind) const { const auto& k=*kinds_[std::size_t(kind)]; const auto& v=k.moves; return k.as==Rolling::As::Hoop ? Rolling::kPush : k.as==Rolling::As::Rider ? k.speed*2.2 : v.clip<0 ? 0 : v.speed; }
    double runStride(int kind) const { const auto& v=kinds_[std::size_t(kind)]->moves; return v.clip<0 ? stride(kind) : v.stride; }
    /// How it gets about: 0 on its feet, 1 on its belly, for it has none, 2 rolling, 3 it hangs in the air by its gas or its veil, without wings.
    int gait(int kind) const { if (!alive(kind)) return 0; const Kind& k=*kinds_[std::size_t(kind)]; if (k.crawl.any()) return 1; if (k.as==Rolling::As::Ball || k.as==Rolling::As::Rider) return 2; for (const auto& n:k.model->nodes) if (n.name.rfind("wing",0)==0) return 0; return k.fly>=0 || k.glide>=0 ? 3 : 0; }
    int gaitOf(std::uint32_t id) const { for (const auto& b:all_) if (b.id==id) return gait(b.kind)==0 && b.curl>.5f && kinds_[std::size_t(b.kind)]->as==Rolling::As::Hoop ? 2 : gait(b.kind); return 0; }
    bool guards(int kind) const { return kinds_[std::size_t(kind)]->guard.any(); }
    bool mouthed(int kind) const { return kinds_[std::size_t(kind)]->jaw.node>=0; }
    /// What a body of it takes of the ground, in all its poses.
    const Room& room(int kind) const { return kinds_[std::size_t(kind)]->room; }
    bool lies(int kind) const { return kinds_[std::size_t(kind)]->moves.lies(); }
    double long_(int kind) const { return kinds_[std::size_t(kind)]->length; }
    double tall(int kind) const { return kinds_[std::size_t(kind)]->top; }
    /// The animals of one body for the next frame; up to kMost of them, half as many on a phone, nearest first.
    void show(int body, std::vector<Beast> all) { body_=body; all_=std::move(all); std::erase_if(all_,[&](const Beast& b) { return !alive(b.kind); }); for (const auto& b:all_) need(b.kind); }
    int drawn() const { return int(rows_); }
    /// Skeletons put together since the start, for herd_pace.cpp.
    long posed() const { return posed_; }
    /// One of them is large in the picture: the corners under it, where the sky does not reach, are worth a pass of their own.
    bool fills() const { return fills_ && rows_>0; }
    int body() const { return body_; }
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        using gfx::PixelFormat;
        gfx::TextureDesc t; t.width=kWide; t.height=kMost; t.format=PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="herd bones"; bones_=dev.createTexture(t);
        t={}; t.width=4; t.height=kMost; t.format=PixelFormat::RGBA16F; t.filter=gfx::Filter::Nearest; t.renderTarget=true; t.label="herd light"; light_=dev.createTexture(t);
        const int n=air_.textures;
        if (!lightDraw_.init(dev,"herd light",{air_.glsl(0)+"uniform highp sampler2D tex"+std::to_string(n)+";\n#define BONES tex"+std::to_string(n)+kLight,n+1,3})) { error_=lightDraw_.error(); return false; }
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock;
        vs_=head+kVertex; fs_=head+(air_.phone ? "#define HIDE_LAYERS 2\n" : "#define HIDE_LAYERS 4\n")+Hide::kGlsl+aiverse::genesis::creature::eye::kGlsl+Jaw::kFlesh+kLifeTone+kTorchGlsl+"float cloudLit(vec3 p,float lit){ return lit; }      // the clouds are in the light of the animal, see kLight\n"+shade_+kFragment; cast_=std::string(kBlock)+kCast;
        gfx::ShaderDesc s; s.glslVertex=vs_.c_str(); s.glslFragment=fs_.c_str(); s.textureSlots=16; s.uniformSlots=7; s.label="herd"; skinShader_=dev.createShader(s);
        s={}; s.glslVertex=cast_.c_str(); s.glslFragment="void main(){}"; s.textureSlots=6; s.uniformSlots=1; s.label="herd shadow"; castShader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=skinShader_; p.stride=sizeof(aiverse::render::ModelVertex); p.attrCount=7; p.indexType=gfx::IndexType::UInt32; p.label="herd";
        using gfx::VertexFormat; using V=aiverse::render::ModelVertex;
        p.attrs[0]={0,VertexFormat::Float3,offsetof(V,pos)}; p.attrs[1]={1,VertexFormat::Float3,offsetof(V,nrm)}; p.attrs[2]={2,VertexFormat::Float2,offsetof(V,uv)}; p.attrs[3]={3,VertexFormat::Float4,offsetof(V,tangent)};
        p.attrs[4]={4,VertexFormat::UByte4N,offsetof(V,color)}; p.attrs[5]={5,VertexFormat::UByte4,offsetof(V,joints)}; p.attrs[6]={6,VertexFormat::UByte4N,offsetof(V,weights)};
        skinPipe_=dev.createPipeline(p); const gfx::PipelineDesc furry=p; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="herd wings"; wingPipe_=dev.createPipeline(p); p=furry; p.cull=gfx::CullMode::None; hairPipe_=dev.createPipeline(p);
        p.shader=castShader_; p.depthOnly=true; p.depthBiasConstant=1; p.depthBiasSlope=1.5f; castPipe_=dev.createPipeline(p);
        using F=Pelt::Vertex; p=furry; p.shader=skinShader_; p.stride=sizeof(F); p.cull=gfx::CullMode::None; p.label="herd fur";
        p.attrs[0]={0,VertexFormat::Float3,offsetof(F,pos)}; p.attrs[1]={1,VertexFormat::Float3,offsetof(F,nrm)}; p.attrs[2]={2,VertexFormat::Float2,offsetof(F,uv)}; p.attrs[3]={3,VertexFormat::UByte4N,offsetof(F,side)};
        p.attrs[4]={4,VertexFormat::UByte4N,offsetof(F,color)}; p.attrs[5]={5,VertexFormat::UByte4,offsetof(F,joints)}; p.attrs[6]={6,VertexFormat::UByte4N,offsetof(F,weights)}; furPipe_=dev.createPipeline(p);
        const auto faces=Pelt::faces(Pelt::kPack); gfx::BufferDesc lock; lock.type=gfx::BufferType::Index; lock.size=faces.size()*4; lock.data=faces.data(); furIb_=dev.createBuffer(lock);
        const auto long_=Pelt::longFaces(Pelt::kPack); lock.size=long_.size()*4; lock.data=long_.data(); longIb_=dev.createBuffer(lock);
        if (!bones_.valid() || !light_.valid() || !skinPipe_.valid() || !hairPipe_.valid() || !castPipe_.valid() || !furPipe_.valid() || !wingPipe_.valid() || !furIb_.valid() || !longIb_.valid()) { error_="herd: "+std::string(dev.lastError()); return false; }
        rowsData_.resize(std::size_t(kWide)*kMost*4);
        return true;
    }

    /// Animals take the light of all suns together, with the shadows of the first.
    bool suns(gfx::Device& dev) override { const int n=air_.textures; dev.waitIdle(); lightDraw_.shutdown(dev); lightDraw_={}; return lightDraw_.init(dev,"herd light",{air_.glsl(0)+"uniform highp sampler2D tex"+std::to_string(n)+";\n#define BONES tex"+std::to_string(n)+kLight,n+1,3}); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        radius_=f.radius;
        if (trample) trample->step(f.body,f.seconds);
        if (prints) prints->step(f.body,f.seconds,fades);
        rows_=0; stand_.clear(); float large=0; for (auto& k:kinds_) for (auto& l:k->levels) { l.count=0; l.open=0; l.large=0; }
        if (all_.empty() || kinds_.empty()) return;
        drawn_=floor ? floor(f) : nullptr;
        // Which are in sight or may throw a shadow into it, and how detailed.
        struct Seen { int beast, level; float far, fade; }; std::vector<Seen> seen; seen.reserve(all_.size());
        const mat4 view=f.camera.view(); const float th=std::tan(f.camera.fovY*.5f), wide=th*float(f.width)/float(f.height), pixel=2*th/float(f.height);
        for (std::size_t i=0;i<all_.size();++i) {
            const Beast& b=all_[i]; Kind& k=*kinds_[std::size_t(b.kind)]; if (!k.dressed()) continue; const float r=float(k.reach*b.size/f.unit);
            auto& p=place(b,f); const float3 at=f.toScene(b.dir*(f.radius+p.height+b.lift+k.top*b.size*.5)), c=view.transformPoint(at); const float d=length(at);
            const float px=r/std::max(d,r)/pixel;
            const bool looked=c.z<r && std::fabs(c.x)<-c.z*wide*1.05f+r && std::fabs(c.y)<-c.z*th*1.05f+r;
            if (!p.on) { if (looked && px>kEntry && !settling_ && !b.led && !b.rooted) continue;      // what is rooted has nowhere to come from: it takes shape where it stands
                p.on=true; p.shown=looked && px>kTiny && !b.led ? 0.f : 1.f; p.level=std::max(copy(px,-1),k.finest()); }
            p.shown=std::min(1.f,p.shown+float(f.dt)*2);
            if (looked) large=std::max(large,px*2/float(f.height)); if (px>kSharp && !k.close) k.close=px>kBeside; if (looked && px>kSharp) k.unseen=0;
            const int want=std::max(copy(px,p.level),k.finest()); if (p.turn>0) p.turn=std::max(0.f,p.turn-float(f.dt)*3); else if (want!=p.level) { p.before=p.level; p.level=want; p.turn=px>kTiny ? 1.f : 0.f; }
            if (c.z>r*3 || std::fabs(c.x)>-c.z*wide*1.15f+r*4 || std::fabs(c.y)>-c.z*th*1.3f+r*4) { p.turn=0; continue; }
            const float faint=std::clamp((px-least_)/(least_*1.6f),0.f,1.f)*p.shown; if (faint<=0) continue;
            seen.push_back({int(i),p.level,d,p.turn>0 ? std::max(1-p.turn,.001f) : faint}); if (p.turn>0) seen.push_back({int(i),p.before,d,-std::max(1-p.turn,.001f)});
        }
        fills_=large>(fills_ ? .22f : .28f);
        // Too many for the texture, or for a phone: the smallest fade, a little sooner every frame.
        const std::size_t most=std::size_t(air_.phone ? kMost/2 : kMost);
        least_=std::clamp(least_*(seen.size()>most*9/10 ? 1.03f : seen.size()<most*7/10 ? .99f : 1.f),kFaint,12.f);
        // Locks close by cost by what they cover: where a picture takes too long there are fewer, and they come back when it has time again.
        if (shaggy_ && f.dt>0) thrift_=std::clamp(thrift_*(f.dt>.036 ? .98f : f.dt<.022 ? 1.01f : 1.f),.25f,1.f);
        std::sort(seen.begin(),seen.end(),[](const Seen& a, const Seen& b) { return a.far<b.far; });
        if (seen.size()>most) seen.resize(most);
        // One draw takes neighbouring rows: sorted by kind and copy.
        std::stable_sort(seen.begin(),seen.end(),[&](const Seen& a, const Seen& b) { const int x=all_[std::size_t(a.beast)].kind*kCopies+a.level, y=all_[std::size_t(b.beast)].kind*kCopies+b.level; return x<y; });
        for (const auto& s:seen) {
            const Beast& b=all_[std::size_t(s.beast)]; Kind& k=*kinds_[std::size_t(b.kind)]; auto& l=k.levels[std::size_t(s.level)];
            if (!l.count++) l.first=int(rows_); l.large=std::max(l.large,float(k.reach*b.size/f.unit/(pixel*std::max(double(s.far),1e-9)))); if (b.gape>.02f && k.jaw.length*b.size/f.unit>kMouth*pixel*s.far) l.open=l.count;      // the near ones come first
            stand_.push_back({b.dir*(f.radius+place(b,f).height+b.lift+k.top*b.size*.5),b.open<.06f ? 0. : double(k.reach*b.size)});      // who is deep in a room throws none
            float* row=rowsData_.data()+std::size_t(rows_)*kWide*4; pose(k,b,f,s.level,row); row[7]=s.fade; ++rows_;
            if (b.id==watched_ && s.level<kCopies-1) keep(k,row,f);
        }
        if (prints) { for (const auto& b:all_) printed(b,f); prints->send(dev); }
        if (!rows_) return;
        dev.updateTexture(bones_,0,0,kWide,int(rows_),rowsData_.data(),kWide*16);
        if (openTargets(dev,{light_},false,true)) {
            struct { float unit[4]; } u{{float(f.unit),0,0,0}};
            lightDraw_.use(dev); air_.bind(dev,0); dev.setTexture(air_.textures,bones_); dev.setUniforms(0,&u,sizeof u); dev.draw(3); dev.endPass();
        }
        // Places of animals that are gone.
        if (places_.size()>all_.size()*2+64) { for (auto i=places_.begin();i!=places_.end();) i=i->second.seen<f.seconds-5 ? places_.erase(i) : std::next(i); }
    }
    /// The wheel comes to an animal under the pointer, not to the ground far behind it.
    double solidHit(int body, Vec eye, Vec dir, double far) const override { return struck(body,eye,dir,far).way; }
    struct Struck { double way=-1; std::uint32_t id=0; };
    /// The first animal on a ray. Its trunk is taken as a ball drawn out along its back, wider by `slack` radians: a finger is not as sharp as a mouse.
    Struck struck(int body, Vec eye, Vec dir, double far, double slack=0) const {
        Struck o; if (body!=body_) return o; double best=far;
        for (const auto& b:all_) {
            const auto i=places_.find(b.id); if (b.rooted || i==places_.end() || i->second.asked<0) continue;
            const Kind& k=*kinds_[std::size_t(b.kind)]; const Vec e=east(b.dir), n=cross(b.dir,e), way=n*std::cos(b.heading)+e*std::sin(b.heading), side=cross(b.dir,way);
            const Vec o_=eye-middle(b,i->second.height); const double m=dot(o_,dir), more=slack*std::max(-m,0.), out=k.reach*b.size+more; if (dot(o_,o_)-m*m>out*out || -m>best+out) continue;
            const double x=.46*k.length*b.size+more, y=.42*k.top*b.size+more, z=.28*std::min(k.length,k.top)*b.size+more; const Vec p{dot(o_,way)/x,dot(o_,b.dir)/y,dot(o_,side)/z}, d{dot(dir,way)/x,dot(dir,b.dir)/y,dot(dir,side)/z};
            const double A=dot(d,d), B=dot(p,d), C=dot(p,p)-1, q=B*B-A*C; if (C<=0 || q<0) continue;
            const double t=(-B-std::sqrt(q))/A; if (t>1e-4 && t<best) { best=t; o={t,b.id}; }
        }
        return o;
    }
    /// The middle of one animal of the last picture and a ball round it, metres in the axes of the body. False: it is not there.
    bool where(std::uint32_t id, Vec& at, double& radius) const {
        const auto i=places_.find(id); if (i==places_.end() || i->second.asked<0) return false;
        for (const auto& b:all_) if (b.id==id) { const Kind& k=*kinds_[std::size_t(b.kind)]; at=middle(b,i->second.height); radius=.5*std::hypot(k.length,k.top)*b.size; return true; }
        return false;
    }
    /// The one the camera goes along with, 0: nobody. Its skin is kept as it was drawn last, for the three below; metres in the axes of the body.
    void watch(std::uint32_t id) { if (id!=watched_) { watched_=id; skin_.clear(); lines_.clear(); gripped_=false; } }
    /// Holds the first spot of it on a ray, or, where the ray goes past, the nearest one to the eye. False: it is not drawn, or too far to have its fine part.
    bool grab(Vec eye, Vec dir) { if (!skinned()) return false; const float3 from=seen_.toScene(eye), to=seen_.toSceneAxis(dir); if (!flesh_->cast(skin_,from,to,grip_)) flesh_->nearest(skin_,from,&grip_); return gripped_=true; }
    bool grabbed(Vec& at) { if (!gripped_ || !skinned()) return false; at=inBody(flesh_->at(skin_,grip_)); return true; }
    /// The nearest spot of its skin to an eye, the way out of the body there and how far it is; below zero: the eye is inside.
    bool beside(Vec eye, Vec& at, Vec& out, double& metres) { if (!skinned()) return false; const auto n=flesh_->nearest(skin_,seen_.toScene(eye)); at=inBody(n.at); out=normalize(seen_.toBodyAxis(n.out)); metres=double(n.metres)*seen_.unit; return true; }
    /// How far its coat stands off the skin, metres; which way it looks, radians from north to east.
    double coat(std::uint32_t id) const { for (const auto& b:all_) if (b.id==id) { const Kind& k=*kinds_[std::size_t(b.kind)]; return k.style.locks>0 ? .3*std::max(double(k.style.length),double(k.style.hang)*.5)*k.style.lift*b.size : 0; } return 0; }
    double heading(std::uint32_t id) const { for (const auto& b:all_) if (b.id==id) return b.heading; return NAN; }
    /// Its picture from the side added to what is told of it already, and what it has on: `off`, the pieces that are left at home (src/Wardrobe.h).
    void drawn(std::uint32_t id, Told& out) const { for (const auto& b:all_) if (b.id==id) { const auto& s=kinds_[std::size_t(b.kind)]->side; out.side(s,s.wide()*b.size,s.tall()*b.size); if (const auto i=places_.find(id); b.need.on && kinds_[std::size_t(b.kind)]->closet.any && i!=places_.end()) { const auto& w=i->second.worn; out.number("off",w.off).number("lasts",w.lasts).number("airC",b.need.airC).number("rain",b.need.rain).number("means",b.need.means).number("toil",b.need.work); } return; } }
    /// An animal from its side, as its model stands, metres; empty: it is not here.
    void side(std::uint32_t id, Told& out) const { for (const auto& b:all_) if (b.id==id) { const auto& s=kinds_[std::size_t(b.kind)]->side; out=Told("side"); out.side(s,s.wide()*b.size,s.tall()*b.size); return; } }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_ && trample) for (const auto& t:trample->told()) out.changed.push_back({t.at,t.radius}); movers(f,out.moving); }
    void movers(const Frame& f, std::vector<Casts::Ball>& out) const override { if (f.body==body_ && rows_) out.insert(out.end(),stand_.begin(),stand_.end()); }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !rows_ || !f.column.moves()) return;
        Uniform u=uniform(f); std::memcpy(u.clip,f.sunClip.m,sizeof u.clip);
        dev.setPipeline(castPipe_); dev.setTexture(4,bones_); draw(dev,u,[](const Part& p) { return p.look<5; },false,&f);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !rows_) return;
        Uniform u=uniform(f);
        for (int two=0;two<2;++two) {
            dev.setPipeline(two ? hairPipe_ : skinPipe_); sunFrame_(); dev.setTexture(4,bones_); dev.setTexture(5,light_);
            draw(dev,u,[&](const Part& p) { return p.look!=6 && p.two==(two==1); },true);
        }
        bool set=false;
        for (const auto& k:kinds_) for (int level=0;level<kFine;++level) { const Level& l=k->levels[level]; if (!l.count || k->fur.empty()) continue;
            // Every animal beside the eye has its whole coat, a herd shares what one coat costs.
            int left=worn(*k,level); if (left<=0) continue;
            if (!set) { set=true; dev.setPipeline(furPipe_); sunFrame_(); dev.setTexture(4,bones_); dev.setTexture(5,light_); }
            for (int i=0;i<3;++i) dev.setTexture(1+i,k->tex[i].valid() ? k->tex[i] : k->small[i]);
            u.misc[0]=float(l.first); u.misc[1]=3; u.misc[2]=.8f; for (float& c:u.color) c=1; u.color[3]=k->style.low*6; u.to[3]=float(k->top);      // the height of the hips: snow stays on the back
             u.hide[0]=float(k->hide.kind); { // Fewer locks are broader ones, so that no skin shows between them; the wind takes the tips.
                const float broad=std::clamp(std::sqrt(float(k->style.locks)/float(left)),1.f,k->grown ? 1.5f : 2.6f); u.hide[1]=std::max(3.f,k->style.width/std::max(k->hide.size,1e-5f)*.62f); u.fur[0]=k->style.width*(broad-1); u.fur[1]=float(std::fmod(f.seconds,3600.)); u.fur[2]=(k->style.hang>0 ? .055f*k->style.hang : .05f*k->style.length)*float(std::clamp(breeze,.15,3.)); u.fur[3]=k->style.hang; }
            dev.setUniforms(0,&u,sizeof u); dev.setIndexBuffer(k->style.hang>0 ? longIb_ : furIb_);
            for (const auto& p:k->fur) { if (left<=0) break; const int n=std::min(left,p.locks); dev.setVertexBuffer(p.vb); dev.drawIndexed(std::uint32_t(n*(k->style.hang>0 ? Pelt::kLongIndices : Pelt::kIndices)),0,0,std::uint32_t(l.count)); left-=n; } }
    }
    /// Wings of skin so thin that one sees through them.
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !rows_ || std::none_of(kinds_.begin(),kinds_.end(),[](const auto& k) { return std::any_of(std::begin(k->levels),std::end(k->levels),[](const Level& l) { return l.count && std::any_of(l.parts.begin(),l.parts.end(),[](const Part& p) { return p.look==6; }); }); })) return;
        dev.setPipeline(wingPipe_); sunFrame_(); dev.setTexture(4,bones_); dev.setTexture(5,light_); draw(dev,uniform(f),[](const Part& p) { return p.look==6; },true);
    }
    double ready() const override { return 1; }
    void shutdown(gfx::Device& dev) override {
        for (auto& k:kinds_) release(dev,*k);
        flesh_=nullptr; kinds_.clear(); jobs_.clear(); for (auto* t:{&bones_,&light_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        for (auto* b:{&furIb_,&longIb_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&skinPipe_,&hairPipe_,&castPipe_,&furPipe_,&wingPipe_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&skinShader_,&castShader_}) if (s->valid()) { dev.destroyShader(*s); *s={}; }
        lightDraw_.shutdown(dev);
    }
private:
    using Pose=aiverse::render::Pose; using quat=aiverse::render::quat;
    std::vector<Casts::Ball> stand_;        // around every animal of this frame
    static constexpr int kMost=768, kCopies=4, kBeats=16, kJoints=64, kHead=15, kWide=kHead+kJoints*3;
    static constexpr double kIdle=30, kPackMs=3, kUnseen=5, kTurned=20, kAgain=15;      // seconds: nobody near; out of the picture; the same beside the eye, for whoever looks round; until the page is asked once more
    static constexpr int kSquare=128; static constexpr double kTreads=30;      // metres from the eye to which grass shows who went there
    static constexpr float kTiny=2.5f, kEntry=6, kFaint=.8f;        // pixels of half the body: nobody notices it come; so small it may still take shape in the eye, slowly; it is gone
    struct Sight { Vec eye, turn[3]; double unit=1; float3 toScene(Vec at) const { return toSceneAxis((at-eye)*(1/unit)); } float3 toSceneAxis(Vec v) const { return {float(planet::dot(turn[0],v)),float(planet::dot(turn[1],v)),float(planet::dot(turn[2],v))}; } Vec toBodyAxis(float3 v) const { return turn[0]*double(v.x)+turn[1]*double(v.y)+turn[2]*double(v.z); } } seen_;
    struct Kind; std::uint32_t watched_=0; const Flesh* flesh_=nullptr; std::vector<float> lines_; std::vector<float3> skin_; Flesh::Grip grip_; bool gripped_=false, laid_=false;
    /// The bones of the watched one as they went to the picture; its skin is reckoned when somebody asks.
    void keep(const Kind& k, const float* row, const Frame& f) { if (!k.flesh.any()) { flesh_=nullptr; return; } if (flesh_!=&k.flesh) gripped_=false; flesh_=&k.flesh; lines_.assign(row+kHead*4,row+kWide*4); seen_.eye=f.eye; for (int i=0;i<3;++i) seen_.turn[i]=f.turn[i]; seen_.unit=f.unit; laid_=false; }
    bool skinned() { if (!watched_ || !flesh_ || !flesh_->any() || lines_.empty()) return false; if (!laid_) { flesh_->pose(lines_.data(),skin_); laid_=true; } return true; }
    Vec inBody(float3 v) const { return seen_.eye+seen_.toBodyAxis(v)*seen_.unit; }
    bool fills_=false; int held_=-1; long posed_=0;
    static constexpr float kSharp=30, kBeside=210; static constexpr float kShaggy=.5f; static constexpr int kFine=2, kSmall=256, kFurry=200, kNearLocks=42000, kHerdLocks=28000;      // pixels of half the body from which the fine part is wanted; copies that belong to it; side of the small pictures; roughness of a hide with hair; locks of fur in all animals of one copy together
    static constexpr float kMouth=6;      // pixels: lips longer than that can be looked between
    /// The copy for a size in pixels; `now` stays a little longer, so that nothing flickers at a border.
    static int copy(float px, int now) { static constexpr float edge[kCopies-1]{210,60,15}; int l=0; while (l<kCopies-1 && px<=edge[l]*(now<0 ? 1.f : now<=l ? .9f : 1.1f)) ++l; return l; }
    struct Part { std::uint32_t first=0, count=0; int look=0; bool two=false, slab=false; float color[4]{1,1,1,1}; float rough=.8f; };    // look: 0 skin, 1 hair, 2 eye, 4 what shines by itself, 5 the inside of a mouth, 6 a wing that light goes through (3 is a lock of fur); slab: broad locks that stand for a coat where it has not grown (src/CreatureWool.h); they go on throwing its shadow
    struct Level { std::vector<Part> parts; int first=0, count=0, open=0; float large=0; };      // large: pixels of half the largest body; open: as many of the first ones as have an open mouth large enough to look into
    struct Kind {
        std::string name; std::unique_ptr<aiverse::render::Model> model; Jaw jaw; Room room;
        gfx::BufferHandle vb, ib, farVb, farIb; gfx::TextureHandle tex[3], small[3];      // the fine part comes and goes, the light one stays while anybody is near
        bool light=false, close=false; double unseen=0, asked=0; Outline side;
        int finest() const { return vb.valid() ? 0 : kFine; }
        Level levels[kCopies]; Tread::Rig rig; std::vector<Prints::Foot> feet; double leg=0, heft=0; Crawl::Rig crawl; Moves moves; Guard guard; std::vector<int> neck, nose, tail, ears; Tail swing; std::vector<std::vector<int>> stalks; float3 across{0,0,1}; int head=-1, back=-1, walk=-1, fly=-1, glide=-1, idle=-1, work=-1, curl=-1; int busy[10]{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}; int trade(Deed d) const { return d>=Deed::Carry ? busy[int(d)-int(Deed::Carry)] : -1; }
        Rolling::As as=Rolling::As::None; std::vector<int> wheels; double wheel=0, base=0;      // bones that turn as it rolls, metres from their middle to the ground, half the way between the first and the last of them
        std::vector<mat4> beats[kDeeds][kBeats];     // bones of the smallest copy, made once for every deed
        bool dressed() const { return small[0].valid() && small[1].valid() && small[2].valid(); }
        Flesh flesh;      // the fine part as numbers, of the kind the camera goes along with (Hold.h); it comes and goes with its buffers
        Hide hide; bool clad=false, combed=false, grown=false;      // combed: the colours of the skin hold which way its coat lies; grown: a body of no plan (src/Integument.h)
        Dye dye; wardrobe::Wardrobe closet; Pelt::Style style; std::unique_ptr<Pelt> pelt; std::vector<std::uint8_t> bald; int baldW=0, baldH=0, furred=0; struct Pack { gfx::BufferHandle vb; int locks; }; std::vector<Pack> fur;      // fur grows, then its buffers stay as long as the fine part
        int locks() const { int n=0; for (const auto& p:fur) n+=p.locks; return n; }
        Stature stature; float face[4]{};       // face: the middle of the head at rest and half its height, 0: it has none that can be told
        Pose rest; std::vector<quat> own;       // turn of every node's axes at rest, to bend it about the axes of the model
        double speed=1, stride=1, top=1, length=1, reach=1, unused=0; float bend=0; bool gone=false;
    };
    struct Job { int kind, which, w, h; std::vector<std::uint8_t> rgba; Bc7 to; int x=0, y=0; };
    struct Place { int kind=0; Vec dir; double height=0, slope=0, lean=0, heading=1e9, seen=0, asked=-1; bool on=false; std::vector<Boulder> pebbles; Vec pebbled; double pebbledAt=-1e9; int level=0, before=0; float turn=0, shown=1; double soft=0; planet::Bed bed; Tread::State tread; Crawl::State crawl; std::vector<Vec> bowed; double bowedAt=-1; Vec tips, tipsGo, backAt; double tipsAt=-1, white=-1, whiteAt=0; wardrobe::Need need; wardrobe::Worn worn; aiverse::genesis::grime::Coat grime; double soiledAt=-1e9; };      // tips: where the ends of long hair are, metres from where they hang at rest, and how fast they go there
    struct Uniform { float clip[16]; float to[4], misc[4], color[4], bounce[4]; float4 torch[4], life; float hide[4]; float fur[4]{}; float head[4]{}; };

    static bool packs(const gfx::Device& dev, int w, int h) { return w>=512 && h>=512 && w%4==0 && h%4==0 && Bc7::fits(dev); }
    void pack(int kind, int which, int w, int h, const std::uint8_t* rgba) { jobs_.push_back({kind,which,w,h,{rgba,rgba+std::size_t(w)*h*4},Bc7(w,h)}); }
    bool dress(gfx::Device& dev, Kind& k, int kind, int which, int w, int h, const std::uint8_t* rgba) {
        auto& t=k.tex[which]; if (t.valid()) return true;
        if (which==2 && k.pelt) { k.baldW=w; k.baldH=h; k.bald.resize(std::size_t(w)*h); for (std::size_t i=0;i<k.bald.size();++i) k.bald[i]=rgba[i*4+1]; }
        if (!k.small[which].valid()) k.small[which]=shrunk(dev,w,h,rgba);
        if (packs(dev,w,h)) { pack(kind,which,w,h,rgba); return true; }
        gfx::TextureDesc d; d.width=w; d.height=h; d.mipmaps=true; d.repeat=false; d.data=rgba; t=dev.createTexture(d); return t.valid();
    }
    static void coarse(gfx::Device& dev, Kind& k) {
        for (auto* b:{&k.vb,&k.ib}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto& t:k.tex) if (t.valid()) { dev.destroyTexture(t); t={}; }
        for (auto& p:k.fur) dev.destroyBuffer(p.vb); drain(k.fur); k.furred=0; k.pelt.reset(); drain(k.bald); k.flesh.clear();
    }
    static gfx::TextureHandle shrunk(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        const int n=std::max(1,(std::max(w,h)+kSmall-1)/kSmall), W=std::max(1,w/n), H=std::max(1,h/n); std::vector<std::uint8_t> out(std::size_t(W)*H*4);
        std::vector<std::uint32_t> sum(std::size_t(W)*4);       // row by row, as the texels lie: a skin of 2048 x 2048 took a quarter of a second the other way
        for (int y=0;y<H;++y) {
            const int rows=std::min(n,h-y*n); std::fill(sum.begin(),sum.end(),0u);
            for (int j=0;j<rows;++j) { const auto* p=rgba+std::size_t(y*n+j)*std::size_t(w)*4; auto* s=sum.data(); for (int x=0;x<W;++x,s+=4) for (int i=std::min(n,w-x*n);i>0;--i,p+=4) { s[0]+=p[0]; s[1]+=p[1]; s[2]+=p[2]; s[3]+=p[3]; } }
            for (int x=0;x<W;++x) for (int c=0;c<4;++c) out[(std::size_t(y)*W+x)*4+c]=std::uint8_t(sum[std::size_t(x)*4+c]/std::uint32_t(rows*std::min(n,w-x*n)));
        }
        gfx::TextureDesc d; d.width=W; d.height=H; d.mipmaps=true; d.repeat=false; d.data=out.data(); return dev.createTexture(d);
    }
    /// Palettes of the parts become bones of the skin, so that one row of the texture serves all of them.
    static void join(aiverse::render::Model& m) {
        for (std::size_t level=0;level<std::size_t(kCopies) && level<m.meshes.size();++level) for (const auto& p:m.meshes[level].primitives) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v)
            for (int j=0;j<4;++j) if (auto& x=m.vertices[v];std::size_t(x.joints[j])<p.jointPalette.size()) x.joints[j]=std::uint8_t(p.jointPalette[x.joints[j]]);
    }
    /// Which way the coat lies goes into the colours of the skin, where no body needs them for itself.
    static void lie(aiverse::render::Model& m, Kind& k) {
        k.clad=false; if (!m.meshes.empty()) for (const auto& p:m.meshes[0].primitives) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount && !k.clad;v+=3) k.clad=(m.vertices[v].color>>24)<=253-wardrobe::kNumbers;
        k.combed=false; if (!k.hide.kind || k.hide.kind==Hide::shell || m.meshes.empty() || m.skins.empty()) return; const auto skin=[&](const auto& p) { return m.materials[std::size_t(p.material)].name=="skin"; };
        for (int l=0;l<kFine && l<int(m.meshes.size());++l) for (const auto& p:m.meshes[std::size_t(l)].primitives) if (skin(p)) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) if ((m.vertices[v].color&0xffffffu)!=0xffffffu) return;
        const auto bones=lies(m,k); if (bones.empty()) return; k.combed=true;
        // How much of the sun comes through a grown body there, 1 where it is thinnest: red light goes some 6 mm into flesh before a third of it is left. It is told by how much shorter than 1 the way of the coat is, for the shader needs only its direction.
        const auto thin=[&](const aiverse::render::ModelVertex& x) { if (!k.grown || x.joints[0]>=bones.size()) return 0.f; const auto& b=bones[x.joints[0]]; const float3 d=x.pos-b.at; const float along=aiverse::render::dot(d,b.axis), r=aiverse::render::length(d-b.axis*along); return std::exp(-r/.006f); };
        for (int l=0;l<kFine && l<int(m.meshes.size());++l) for (const auto& p:m.meshes[std::size_t(l)].primitives) if (skin(p)) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { auto& x=m.vertices[v]; float3 d{0,0,0}; for (int i=0;i<4;++i) if (x.joints[i]<bones.size()) d=d+bones[x.joints[i]].lie*(x.weights[i]/255.f);
            const float n=aiverse::render::length(d); d=(n>1e-4f ? d*(1/n) : float3{0,-.4f,-.9f})*(1-.5f*thin(x)); const auto byte=[](float q) { return std::uint32_t(std::clamp(q*.5f+.5f,0.f,1.f)*254+.5f); }; x.color=0xff000000u|byte(d.z)<<16|byte(d.y)<<8|byte(d.x); }
    }
    /// Blades of a mane, a tail, plumes: rows of two points. Where across the blade a point is, how far along it and how wide it is there (m) stand in place of its tangent; width 0: not a blade.
    static void blades(aiverse::render::Model& m) {
        for (int l=0;l<kFine && l<int(m.meshes.size());++l) for (const auto& p:m.meshes[std::size_t(l)].primitives) if (m.materials[std::size_t(p.material)].name=="hair") {
            const std::uint32_t n=p.vertexCount; std::vector<std::uint32_t> root(n), least(n,n), most(n,0), count(n,0); for (std::uint32_t i=0;i<n;++i) root[i]=i; const auto find=[&](std::uint32_t i) { while (root[i]!=i) i=root[i]=root[root[i]]; return i; };
            for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { const auto at=[&](int k) { return find(m.indices[p.firstIndex+i+std::uint32_t(k)]-p.firstVertex); }; root[at(1)]=at(0); root[at(2)]=at(0); }
            for (std::uint32_t i=0;i<n;++i) { const auto r=find(i); least[r]=std::min(least[r],i); most[r]=std::max(most[r],i); ++count[r]; m.vertices[p.firstVertex+i].tangent={0,0,0,1}; }
            for (std::uint32_t r=0;r<n;++r) { const std::uint32_t c=count[r]; if (c<4 || c>24 || c%2 || most[r]-least[r]+1!=c) continue; auto* v=&m.vertices[p.firstVertex+least[r]]; bool swap=false; float wide=0; for (std::uint32_t i=0;i<c;i+=2) wide=std::max(wide,aiverse::render::length(v[i].pos-v[i+1].pos)); if (wide>.12f) continue;
                for (std::uint32_t i=0;i<c;i+=2) { if (i) { const float3 a=v[i].pos-v[i-2].pos, b=v[i+1].pos-v[i-2].pos; if (aiverse::render::dot(a,a)>aiverse::render::dot(b,b)) swap=!swap; } for (std::uint32_t k=0;k<2;++k) v[i+k].tangent={float((k==1)!=swap),float(i/2)/float(c/2-1),wide,1}; } } }
    }
    static float3 snout(const aiverse::render::Model& m, const Kind& k) {
        const auto& s=m.skins[0]; float3 muzzle{0,0,-1e9f};
        for (const auto& p:m.meshes[0].primitives) if (m.materials[std::size_t(p.material)].name=="skin") for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) if (const auto& x=m.vertices[v];s.joints[x.joints[0]]==k.head && x.weights[0]>200 && x.pos.z>muzzle.z) muzzle=x.pos;
        return muzzle;
    }
    static std::vector<Pelt::Bone> lies(const aiverse::render::Model& m, const Kind& k) {
        if (k.grown) return along(m,k); std::vector<Pelt::Bone> bones; if (k.head<0) return bones; const auto& s=m.skins[0]; const float3 muzzle=snout(m,k);
        std::vector<mat4> w; aiverse::render::worldMatrices(m,k.rest,w); const auto at=[&](int n) { const auto& q=w[std::size_t(n)]; return float3{q.at(0,3),q.at(1,3),q.at(2,3)}; };
        float hips=1e9f, shoulders=-1e9f; for (int j:s.joints) { const auto& name=m.nodes[std::size_t(j)].name; if (name.rfind("femur",0)==0) hips=std::min(hips,at(j).z); if (name.rfind("scapula",0)==0 || name.rfind("humerus",0)==0) shoulders=std::max(shoulders,at(j).z); } if (hips>shoulders) { hips=0; shoulders=.01f; }
        for (int j:s.joints) { bones.push_back(peltBone(m.nodes[std::size_t(j)].name,at(j),at(k.head),muzzle)); if (k.style.hang<=0) continue;
            float3 next; const float3* there=nullptr; for (int c:s.joints) if (m.nodes[std::size_t(c)].parent==j) { next=at(c); there=&next; } if (const int up=m.nodes[std::size_t(j)].parent;!there && up>=0) { next=at(j)*2.f-at(up); there=&next; } bones.back()=peltHang(m.nodes[std::size_t(j)].name,bones.back(),there,k.style.mane,std::clamp((at(j).z-hips)/std::max(shoulders-hips,.01f),0.f,1.f)); }
        return bones;
    }
    /// The same for a body of no plan, whatever its bones are called: hair lies away from where the body feeds and moves, so back along the trunk and out to the end of every limb, and hangs a little by its weight.
    /// On a thin finger it is as short as the finger is thin: longer hair would not let it hold anything.
    static std::vector<Pelt::Bone> along(const aiverse::render::Model& m, const Kind& k) {
        const auto& s=m.skins[0]; const std::size_t n=s.joints.size(); std::vector<mat4> w; aiverse::render::worldMatrices(m,k.rest,w); const auto at=[&](int j) { const auto& q=w[std::size_t(j)]; return float3{q.at(0,3),q.at(1,3),q.at(2,3)}; };
        std::vector<float3> to(n), sum(n); std::vector<float> far(n,0), many(n,0); std::vector<Pelt::Bone> bones(n);
        for (const auto& p:m.meshes[0].primitives) if (m.materials[std::size_t(p.material)].name=="skin") for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { const auto& x=m.vertices[v]; const auto j=std::size_t(x.joints[0]); if (j>=n || x.weights[0]<128) continue; sum[j]=sum[j]+x.pos; many[j]+=1; }
        const auto trunk=[&](std::size_t j) { const auto& q=m.nodes[std::size_t(s.joints[j])].name; return q=="root" || q=="pelvis" || q=="head" || q.rfind("spine",0)==0 || q.rfind("neck",0)==0; };
        for (std::size_t j=0;j<n;++j) { const float3 own=at(s.joints[j]); float3 next=many[j]>0 ? sum[j]*(1/many[j]) : own; float best=0; for (std::size_t c=0;c<n;++c) if (m.nodes[std::size_t(s.joints[c])].parent==s.joints[j] && trunk(c)==trunk(j) && many[c]>0) { const float3 q=at(s.joints[c]); if (const float l=aiverse::render::length(q-own);l>best) { best=l; next=q; } }
            to[j]=next-own; const float l=aiverse::render::length(to[j]); to[j]=l>1e-7f ? to[j]*(1/l) : float3{0,-1,0}; }
        std::fill(many.begin(),many.end(),0.f); for (const auto& p:m.meshes[0].primitives) if (m.materials[std::size_t(p.material)].name=="skin") for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { const auto& x=m.vertices[v]; const auto j=std::size_t(x.joints[0]); if (j>=n || x.weights[0]<128) continue; const float3 d=x.pos-at(s.joints[j]); far[j]+=aiverse::render::length(d-to[j]*aiverse::render::dot(d,to[j])); many[j]+=1; }
        for (std::size_t j=0;j<n;++j) { auto& b=bones[j]; b.at=at(s.joints[j]); b.axis=to[j]; b.lie=to[j]*(trunk(j) ? -1.f : 1.f)+float3{0,-.35f,0}; const float round=many[j]>0 ? far[j]/many[j] : 0; b.part=k.style.length>0 ? std::clamp(.8f*round/k.style.length,.12f,1.f) : 1; b.hang=.85f*b.part; }
        return bones;
    }
    /// The skin and the bones a coat grows on. After join() and before the model is given back.
    static void comb(const aiverse::render::Model& m, Kind& k, bool shags) {
        if (k.style.locks<=0 || m.meshes.empty() || (k.head<0 && !k.grown)) return; if (k.grown && !shags) { k.style.locks=0; return; }
        std::vector<Pelt::Vertex> skin; std::vector<std::uint32_t> faces; struct Box { float3 lo, hi; }; std::vector<Box> eyes;
        for (const auto& p:m.meshes[0].primitives) { const auto& what=m.materials[std::size_t(p.material)].name;
            if (what=="eye") {      // every eye by itself, there may be a row of small ones down the flank: what hangs together by its faces, then what lies in one place
                std::vector<std::uint32_t> of(p.vertexCount); for (std::uint32_t v=0;v<p.vertexCount;++v) of[v]=v; const auto root=[&](std::uint32_t v) { while (of[v]!=v) v=of[v]=of[of[v]]; return v; };
                for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { const auto at=[&](std::uint32_t q) { return root(m.indices[p.firstIndex+i+q]-p.firstVertex); }; of[at(1)]=at(0); of[at(2)]=at(0); }
                std::vector<int> box(p.vertexCount,-1); for (std::uint32_t v=0;v<p.vertexCount;++v) { const float3 q=m.vertices[p.firstVertex+v].pos; int& b=box[root(v)]; if (b<0) { b=int(eyes.size()); eyes.push_back({q,q}); } else eyes[std::size_t(b)]={min3(eyes[std::size_t(b)].lo,q),max3(eyes[std::size_t(b)].hi,q)}; } }
            if (what!="skin") continue; const auto base=std::uint32_t(skin.size()); for (std::uint32_t i=0;i<p.indexCount;++i) faces.push_back(m.indices[p.firstIndex+i]-p.firstVertex+base);
            for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { const auto& x=m.vertices[v]; Pelt::Vertex q; q.pos=x.pos; q.nrm=x.nrm; q.uv=x.uv; for (int i=0;i<4;++i) { q.joints[i]=x.joints[i]; q.weights[i]=x.weights[i]; } if (const int a=int(x.color>>24);a>13 && a<254 && k.closet.any) { const int n=(253-a)%wardrobe::kNumbers; if (n<=wardrobe::Sleeve) q.color=std::uint32_t(250-(n==wardrobe::Sleeve ? 0 : n))<<24|0xffffffu; } else if (a==wardrobe::kFoot && k.closet.any) q.color=244u<<24|0xffffffu; skin.push_back(q); } }
        if (skin.empty()) return; if (k.grown && k.style.hang<=0) {      // so many locks have to hide the skin between them, whatever its area: twice over, and half as many broader ones do it as a beast that has a name wears; it lies closer than its coat
            k.style.locks/=2; double area=0; for (std::size_t i=0;i+2<faces.size();i+=3) { const float3 a=skin[faces[i]].pos; area+=.5*double(aiverse::render::length(aiverse::render::cross(skin[faces[i+1]].pos-a,skin[faces[i+2]].pos-a))); }
            const float asks=float(2*area/(double(k.style.locks)*double(k.style.length)*.6)); if (asks>k.style.length*(k.style.locks<5000 ? 6 : 2)) { k.style.locks=0; return; }      // a short coat on a large body: its locks would be specks, and Hide.h draws the hairs
            k.style.width=std::clamp(asks,k.style.width,std::max(k.style.width,k.style.length*.60f)); k.style.lift=.5f; }
        const auto meet=[](const Box& a, const Box& b) { return a.lo.x<=b.hi.x && b.lo.x<=a.hi.x && a.lo.y<=b.hi.y && b.lo.y<=a.hi.y && a.lo.z<=b.hi.z && b.lo.z<=a.hi.z; };
        for (bool more=true;more;) { more=false; for (std::size_t i=0;i<eyes.size();++i) for (std::size_t j=i+1;j<eyes.size();) if (meet(eyes[i],eyes[j])) { eyes[i]={min3(eyes[i].lo,eyes[j].lo),max3(eyes[i].hi,eyes[j].hi)}; eyes[j]=eyes.back(); eyes.pop_back(); more=true; } else ++j; }
        std::vector<Pelt::Ball> balls; for (const auto& e:eyes) balls.push_back({(e.lo+e.hi)*.5f,(e.hi.y-e.lo.y)*.5f});
        Pelt::Ball face; if (k.style.hang>0 && k.head>=0) { std::vector<mat4> w; aiverse::render::worldMatrices(m,k.rest,w); const auto& h=w[std::size_t(k.head)]; face.at=snout(m,k); face.r=aiverse::render::length(face.at-float3{h.at(0,3),h.at(1,3),h.at(2,3)}); }
        k.pelt=std::make_unique<Pelt>(k.style,std::move(skin),std::move(faces),lies(m,k),std::move(balls),face);
    }
    /// Copies from..to of the body in buffers of their own.
    static bool cut(gfx::Device& dev, const aiverse::render::Model& m, int from, int to, Kind& k, gfx::BufferHandle& vb, gfx::BufferHandle& ib) {
        std::vector<aiverse::render::ModelVertex> vertices; std::vector<std::uint32_t> indices;
        for (int level=from;level<to && level<int(m.meshes.size());++level) { auto& parts=k.levels[level].parts; parts.clear();
            if (!level) k.flesh.clear();
            for (const auto& p:m.meshes[std::size_t(level)].primitives) {
                const auto& mat=m.materials[std::size_t(p.material)]; Part part; part.first=std::uint32_t(indices.size()); part.count=p.indexCount; part.two=mat.doubleSided; part.look=mat.name=="hair" ? 1 : mat.name=="eye" ? 2 : mat.name=="glow" ? 4 : mat.name=="mouth" ? 5 : mat.name=="wing" ? 6 : 0; part.slab=mat.name.rfind("coat ",0)==0; part.rough=mat.roughness;
                part.color[0]=mat.baseColor.x; part.color[1]=mat.baseColor.y; part.color[2]=mat.baseColor.z; parts.push_back(part);
                const std::uint32_t base=std::uint32_t(vertices.size()); for (std::uint32_t i=0;i<p.indexCount;++i) indices.push_back(m.indices[p.firstIndex+i]-p.firstVertex+base);
                if (!level) { std::vector<std::uint32_t> own; own.reserve(p.indexCount); for (std::uint32_t i=0;i<p.indexCount;++i) own.push_back(m.indices[p.firstIndex+i]-p.firstVertex); k.flesh.add(m.vertices.data()+p.firstVertex,p.vertexCount,own.data(),own.size(),!part.two && !part.slab && part.look!=1); }
                vertices.insert(vertices.end(),m.vertices.begin()+p.firstVertex,m.vertices.begin()+p.firstVertex+p.vertexCount); if (!part.look || part.look==6) grain(vertices,indices,part.first,part.count); } }
        if (indices.empty()) return true;
        gfx::BufferDesc b; b.size=vertices.size()*sizeof(vertices[0]); b.data=vertices.data(); vb=dev.createBuffer(b);
        b={}; b.type=gfx::BufferType::Index; b.size=indices.size()*4; b.data=indices.data(); ib=dev.createBuffer(b); return vb.valid() && ib.valid();
    }
    /// The pictures that lie in the file of a model itself.
    bool pictures(gfx::Device& dev, const aiverse::render::Model& m, Kind& k, int kind) {
        for (const auto& mat:m.materials) if (mat.name=="skin") { const int of[3]={mat.baseTex,mat.normalTex,mat.mrTex};
            for (int i=0;i<3;++i) if (of[i]>=0) { const auto& im=m.images[std::size_t(of[i])]; if (!dress(dev,k,kind,i,im.width,im.height,im.sharedRgba ? im.sharedRgba->data() : im.rgba.data())) return false; } }
        return true;
    }
    static void release(gfx::Device& dev, Kind& k) {
        coarse(dev,k); for (auto* b:{&k.farVb,&k.farIb}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto& t:k.small) if (t.valid()) { dev.destroyTexture(t); t={}; }
        k.gone=true; k.model.reset(); k.rest={}; drain(k.own); k.rig={}; k.crawl={}; k.moves={}; drain(k.stalks); for (auto& l:k.levels) l={}; for (auto& deed:k.beats) for (auto& b:deed) b={};
    }
    bool prepare(gfx::Device& dev, Kind& k, double speed) {
        auto& m=*k.model; if (m.skins.empty() || m.skins[0].joints.size()>std::size_t(kJoints)) { error_="needs one skin of up to 64 bones"; return false; }
        join(m); k.jaw=Jaw::make(m,k.name); aiverse::render::bindPose(m,k.rest); std::vector<mat4> world; aiverse::render::worldMatrices(m,k.rest,world);
        for (const auto& w:world) k.own.push_back(aiverse::render::rotationOf(w));
        const auto at=[&](int n) { const auto& w=world[std::size_t(n)]; return float3{w.at(0,3),w.at(1,3),w.at(2,3)}; };
        const auto starts=[](const std::string& s, const char* p) { return s.rfind(p,0)==0; };
        for (int i=0;i<int(m.nodes.size());++i) {
            const auto& n=m.nodes[std::size_t(i)].name;
            if (starts(n,"neck")) k.neck.push_back(i); else if (starts(n,"nose")) k.nose.push_back(i); else if (starts(n,"tail")) k.tail.push_back(i); else if (starts(n,"ear")) k.ears.push_back(i); else if (n=="head") k.head=i; else if (n=="chest" || (n=="spine1" && k.back<0)) k.back=i;
            Tread::leg(m,i,k.rig); if (starts(n,"grip")) k.rig.straight=.994;
            if (const auto& s=m.nodes[std::size_t(i)].name; s.rfind("stalk",0)==0) { const auto n=std::size_t(std::atoi(s.c_str()+5)); if (n<32) { if (k.stalks.size()<=n) k.stalks.resize(n+1); k.stalks[n].push_back(i); } }
        }
        for (int i=0;i<int(m.clips.size());++i) { const auto& n=m.clips[std::size_t(i)].name; if (n=="Walk") k.walk=i; if (n=="Fly") k.fly=i; if (n=="Glide") k.glide=i; if (n=="Idle") k.idle=i; if (n=="Work") k.work=i; if (n=="Curl") k.curl=i; for (const auto& [d,s]:{std::pair{Deed::Carry,"Carry"},{Deed::Dig,"Dig"},{Deed::Build,"Build"},{Deed::Sit,"Sit"},{Deed::Talk,"Talk"},{Deed::Greet,"Greet"},{Deed::Threat,"Threat"},{Deed::Fear,"Fear"},{Deed::Play,"Play"},{Deed::Rest,"Rest"}}) if (n==s) k.busy[int(d)-int(Deed::Carry)]=i; }
        for (int i=0;i<int(m.nodes.size());++i) if (const auto& n=m.nodes[std::size_t(i)].name;n=="hub" || starts(n,"wheel")) { k.wheels.push_back(i); k.as=n!="hub" ? Rolling::As::Rider : k.curl>=0 ? Rolling::As::Hoop : Rolling::As::Ball; }
        if (k.as!=Rolling::As::None) { std::vector<mat4> w=world; if (k.as==Rolling::As::Hoop) { Pose p=k.rest; aiverse::render::sampleClip(m.clips[std::size_t(k.curl)],m.clips[std::size_t(k.curl)].duration*.5f,p); aiverse::render::worldMatrices(m,p,w); } k.wheel=w[std::size_t(k.wheels[0])].at(1,3); for (int n:k.wheels) k.base=std::max(k.base,std::fabs(double(at(n).z))); }
        if (!k.tail.empty()) {      // it swings to the sides, whichever way it points: about the axis across it, never about its own length
            const float3 way=at(k.tail.back())-at(m.nodes[std::size_t(k.tail[0])].parent>=0 && k.tail.size()<2 ? m.nodes[std::size_t(k.tail[0])].parent : k.tail[0]);
            if (const auto s=Tail::across({way.x,way.y,way.z});s.any) { k.across={float(s.axis[0]),float(s.axis[1]),float(s.axis[2])}; k.swing.heavy=s.level; } k.swing.length=double(aiverse::render::length(way))*double(k.tail.size()+1)/double(k.tail.size()); }
        k.stature=Stature::make(m,k.rest); k.speed=speed; k.stride=k.walk>=0 ? std::max(.05,speed*double(m.clips[std::size_t(k.walk)].duration)) : 1;

        float3 lo{1e9f,1e9f,1e9f}, hi{-1e9f,-1e9f,-1e9f}, muzzle{0,0,-1e9f};
        for (std::size_t level=0;level<std::size_t(kCopies) && level<m.meshes.size();++level) for (const auto& p:m.meshes[level].primitives)
            for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { const auto& x=m.vertices[v];
                lo={std::min(lo.x,x.pos.x),std::min(lo.y,x.pos.y),std::min(lo.z,x.pos.z)}; hi={std::max(hi.x,x.pos.x),std::max(hi.y,x.pos.y),std::max(hi.z,x.pos.z)};
                if (k.head>=0 && m.skins[0].joints[x.joints[0]]==k.head && x.weights[0]>200 && x.pos.z>muzzle.z) muzzle=x.pos; }
        if (k.stature.any()) {      // the skull, by the skin that goes with its bone alone; what is worn there does not count
            float3 a{1e9f,1e9f,1e9f}, b{-1e9f,-1e9f,-1e9f}; for (const auto& p:m.meshes[0].primitives) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) { const auto& x=m.vertices[v]; if (x.weights[0]<=200 || m.skins[0].joints[x.joints[0]]!=k.stature.head() || (x.color>>24)<255) continue; a={std::min(a.x,x.pos.x),std::min(a.y,x.pos.y),std::min(a.z,x.pos.z)}; b={std::max(b.x,x.pos.x),std::max(b.y,x.pos.y),std::max(b.z,x.pos.z)}; }
            if (b.y>a.y) { k.face[0]=.5f*(a.x+b.x); k.face[1]=.5f*(a.y+b.y); k.face[2]=.5f*(a.z+b.z); k.face[3]=.5f*(b.y-a.y); } }
        k.top=hi.y; k.length=hi.z-lo.z; k.reach=.5*double(aiverse::render::length(hi-lo));
        const auto skin=[&](const auto& take) {
            for (const auto& p:m.meshes[0].primitives) for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) for (int j=0;j<4;++j) if (const auto& x=m.vertices[v];x.weights[j]) take(x.pos,x.joints[j],x.weights[j]/255.); };
        Tread::measure(m,k.rest,k.walk>=0 ? &m.clips[std::size_t(k.walk)] : nullptr,speed,k.top,skin,k.rig); if (k.as==Rolling::As::None) { k.moves=Moves::make(m,k.rest,k.own,k.rig,k.walk,speed,skin); k.guard=Guard::find(m,k.rest); k.crawl=Crawl::make(m,k.rest,k.walk>=0 ? &m.clips[std::size_t(k.walk)] : nullptr,k.stride,k.rig,skin); } soles(k,world);
        // Its weight: the room its skin holds, as heavy as water.
        k.heft=0; for (const auto& p:m.meshes[0].primitives) for (std::uint32_t i=0;i+2<p.indexCount;i+=3) { const auto on=[&](std::uint32_t q) { return m.vertices[m.indices[p.firstIndex+i+q]].pos; }; k.heft+=1000*double(aiverse::render::dot(on(0),aiverse::render::cross(on(1),on(2))))/6; } k.heft=std::fabs(k.heft);
        // How far the neck bends for the muzzle to touch the grass. A trunk does the work instead of a neck.
        if (k.head>=0 && !k.neck.empty() && k.nose.empty() && muzzle.z>-1e8f) {
            const float3 off=muzzle-at(k.head); float a=0, b=2.2f;
            const auto low=[&](float bend) { Pose p=k.rest; stoop(k,p,bend); std::vector<mat4> w; aiverse::render::worldMatrices(m,p,w); const quat r=aiverse::render::rotationOf(w[std::size_t(k.head)])*back(k.own[std::size_t(k.head)]); const float3 v=r.rotate(off); return w[std::size_t(k.head)].at(1,3)+v.y; };
            if (low(b)<k.top*.02) { for (int i=0;i<18;++i) { const float c=(a+b)/2; (low(c)>k.top*.012 ? a : b)=c; } k.bend=b; }
        }
        if (!m.meshes.empty()) { std::vector<std::uint32_t> all; for (const auto& p:m.meshes[std::min<std::size_t>(kFine,m.meshes.size()-1)].primitives) all.insert(all.end(),m.indices.begin()+p.firstIndex,m.indices.begin()+p.firstIndex+p.indexCount); k.side=Outline::of(all.size(),[&](std::size_t i) { const auto& q=m.vertices[all[i]].pos; return std::array<double,2>{q.z,q.y}; }); }
        measure(k);
        // A model without far copies of its own stays whole.
        comb(m,k,shags_); lie(m,k); blades(m); k.light=m.meshes.size()>std::size_t(kFine); if (!cut(dev,m,0,kFine,k,k.vb,k.ib) || (k.light && !cut(dev,m,kFine,kCopies,k,k.farVb,k.farIb)) || !k.vb.valid()) return false;
        for (int l=1;l<kCopies;++l) if (k.levels[l].parts.empty()) k.levels[l]=k.levels[l-1];
        if (!pictures(dev,m,k,int(kinds_.size()))) return false;      // the number this model is about to get
        drain(m.images); drain(m.vertices); drain(m.indices);      // ={} would keep the room they took
        return true;
    }

    void measure(Kind& k) const {
        const auto& m=*k.model; const std::size_t level=std::min<std::size_t>(kFine,m.meshes.size()-1); const auto& skin=m.skins[0]; std::vector<std::array<float,2>> calm, swung; std::vector<mat4> world; std::vector<mat4> bones(skin.joints.size()); Pose p; Room r; r.low=1e9f; r.high=-1e9f;
        const bool rooted=k.walk<0 && k.fly<0 && k.glide<0 && k.wheels.empty(), flies=k.fly>=0 || k.glide>=0; const float tallest=rooted ? std::max(3.f,float(k.top)*.3f) : 1e9f;      // under a crown one walks
        const auto pose=[&](Deed d, float t, double phase, float gape, float butts, bool wide) {
            Beast b; b.phase=phase; b.butts=butts; b.id=std::uint32_t(t*7); act(k,b,d,t,p); if (gape>0) gapes(k,gape,p); aiverse::render::worldMatrices(m,p,world); for (std::size_t j=0;j<bones.size();++j) bones[j]=aiverse::render::modelSkinJointMatrix(skin,j,world);
            for (const auto& q:m.meshes[level].primitives) for (std::uint32_t v=q.firstVertex;v<q.firstVertex+q.vertexCount;++v) { const auto& x=m.vertices[v]; float3 a{0,0,0}; for (int i=0;i<4;++i) if (x.weights[i]) a=a+bones[x.joints[i]].transformPoint(x.pos)*(x.weights[i]/255.f); if (a.y>tallest) continue;
                if (d==Deed::Spar) { r.fore=std::max(r.fore,a.z); if (butts>.99f) r.butt=std::max(r.butt,a.z); } (wide ? swung : calm).push_back({a.x,a.z}); if (flies) { r.low=std::min(r.low,a.y); r.high=std::max(r.high,a.y); } } };
        if (flies) for (int i=0;i<6;++i) { if (k.fly>=0) pose(Deed::Fly,m.clips[std::size_t(k.fly)].duration*i/6.f,0,0,1,false); if (k.glide>=0) pose(Deed::Glide,float(i),0,0,1,false); }
        else if (rooted || k.as==Rolling::As::Ball) pose(Deed::Stand,0,0,0,1,false);
        else { for (int i=0;i<4;++i) { pose(Deed::Walk,float(i),i*.25,0,1,false); pose(Deed::Graze,float(i)*1.7f,0,0,1,false); pose(Deed::Alert,float(i)*1.4f,0,1,1,false); pose(Deed::Shake,.33f*float(i)/4,0,0,1,false); pose(Deed::Look,float(i)*6.8f,0,0,1,true); pose(Deed::Groom,float(i)*1.3f,0,0,1,true); }
            if (k.moves.lies()) for (int i=0;i<3;++i) pose(Deed::Lie,float(i)*3,0,0,1,false); if (k.guard.any()) pose(Deed::Guard,0,0,0,1,false); if (k.moves.clip>=0) for (int i=0;i<4;++i) pose(Deed::Run,float(i),i*.25,0,1,false); for (int i=0;i<8;++i) for (float u:{0.f,.5f,1.f}) pose(Deed::Spar,float(i)*.31f,0,u>.9f ? .4f : 1.f,u,false); }
        Room::lay(r.calm,calm); swung.insert(swung.end(),calm.begin(),calm.end()); Room::lay(r.swung,swung); r.open=!k.stalks.empty(); r.wheel=float(k.wheel); r.known=true; k.room=r;
    }

    /// Turns a bone about an axis of the model as it stands at rest.
    static void turn(const Kind& k, Pose& p, int n, quat q) { const quat g=k.own[std::size_t(n)]; auto& r=p[std::size_t(n)].r; r=aiverse::render::qnormalize(r*back(g)*q*g); }
    static quat back(const quat& q) { return {-q.x,-q.y,-q.z,q.w}; }
    static quat pitch(float a) { return quat::axisAngle({1,0,0},a); }
    static quat yaw(float a) { return quat::axisAngle({0,1,0},a); }
    static void stoop(const Kind& k, Pose& p, float bend) {
        static constexpr float share[4]{.52f,.26f,.22f,0}; for (std::size_t i=0;i<k.neck.size() && i<3;++i) turn(k,p,k.neck[i],pitch(bend*share[i]));
        if (k.head>=0) turn(k,p,k.head,pitch(-bend*.18f));
    }
    static bool low(Deed d) { return d==Deed::Lie || d==Deed::Guard; }
    /// The body in one deed, `t` seconds of its own life.
    void act(const Kind& k, const Beast& b, Deed d, float t, Pose& p) const {
        const auto& m=*k.model; p=k.rest; if (k.as==Rolling::As::Hoop && d==Deed::Run) { curls(k,b,1,p); return; } const bool steps=strides(d), lies=low(d) && k.moves.lies(); if (lies) p=k.moves.down; const int own=k.trade(d), clip=own>=0 ? own : d==Deed::Run && k.moves.clip>=0 ? k.moves.clip : steps ? k.walk : d==Deed::Fly ? (k.fly>=0 ? k.fly : k.idle) : d==Deed::Glide ? (k.glide>=0 ? k.glide : k.idle) : lies ? -1 : d==Deed::Work && k.work>=0 ? k.work : k.idle;
        if (clip>=0) { const auto& c=m.clips[std::size_t(clip)]; const double ph=steps ? b.phase : t/std::max(.05,double(c.duration))+b.id*.37; aiverse::render::sampleClip(c,float((ph-std::floor(ph))*double(c.duration)),p); }
        if (k.as==Rolling::As::Ball || k.as==Rolling::As::Rider) curls(k,b,b.curl,p); if (k.as==Rolling::As::Ball) return;
        const float s=float(b.id%97)*.61f, slow=std::sin(t*.37f+s), quick=std::sin(t*2.3f+s);
        if (d==Deed::Graze && k.bend>0) { stoop(k,p,k.bend+.03f*quick); for (int n:k.neck) turn(k,p,n,yaw(.09f*slow)); }
        // On the go it does not reach quite down, and never bends as far as for one tuft.
        if (d==Deed::Forage && k.bend>0) { stoop(k,p,k.bend*.86f+.05f*quick); for (int n:k.neck) turn(k,p,n,yaw(.12f*slow)); }
        const float each=k.neck.empty() ? 0 : 1.f/float(k.neck.size());
        if (d==Deed::Alert) for (int n:k.neck) turn(k,p,n,pitch(-.20f*each)*yaw(.10f*each*std::sin(t*1.1f+s)));
        if (d==Deed::Guard) k.guard.pose(p,[&](int n, quat q) { turn(k,p,n,q); },1,t+s);
        if (d==Deed::Shake) { const float w=std::sin(t*19.f+s); for (int n:k.neck) turn(k,p,n,quat::axisAngle({0,0,1},.34f*each*w)*yaw(.20f*each*w)*pitch(.18f*each)); if (k.head>=0) turn(k,p,k.head,quat::axisAngle({0,0,1},.16f*w)); }
        if (d==Deed::Groom && k.neck.size()>1) { const float side=b.id%2 ? 1.f : -1.f; for (int n:k.neck) turn(k,p,n,yaw(side*(1.75f+.05f*quick)*each)*pitch(.45f*each)); if (k.head>=0) turn(k,p,k.head,yaw(side*.45f)*pitch(.25f+.10f*std::sin(t*9.f+s))); }
        // The horns down against the other's; thrown up and shaken to roar.
        if (d==Deed::Spar) { const float low=std::clamp(b.butts,0.f,1.f); if (k.bend>0) stoop(k,p,k.bend*.42f*low); for (int n:k.neck) turn(k,p,n,pitch(-.30f*each*(1-low))*yaw(each*(.16f*low*std::sin(t*2.6f+float(b.id&1)*3.f)+.12f*(1-low)*std::sin(t*5.3f+s)))); }
        if (lies && d==Deed::Lie) for (int n:k.neck) turn(k,p,n,yaw(.35f*each*slow)*pitch(.10f*each));
        if (d==Deed::Look) { const float side=std::sin(t*.23f+s*1.7f); const float a=.55f*std::clamp(side*2.2f,-1.f,1.f); for (int n:k.neck) turn(k,p,n,yaw(a/float(k.neck.size()))); if (!k.neck.empty()) turn(k,p,k.neck[0],pitch(-.12f)); }
        if (d==Deed::Stand) for (int n:k.neck) turn(k,p,n,yaw(.05f*slow));
        // The head goes to what it looks at: the neck does most, the head the rest; eyes on stalks leave a quarter of it to the neck.
        if (b.gaze!=0 || b.nod!=0) { const float g=b.stalks && !k.stalks.empty() ? .25f*b.gaze : b.gaze; for (int n:k.neck) turn(k,p,n,yaw(.45f*each*g)*pitch(.4f*each*b.nod)); if (k.head>=0) turn(k,p,k.head,yaw((k.neck.empty() ? .9f : .55f)*g)*pitch(.6f*b.nod)); if (b.stalks) for (const auto& s:k.stalks) for (std::size_t i=0;i<s.size() && i<2;++i) turn(k,p,s[i],yaw(.35f*b.gaze)); }
        const float reach=d==Deed::Graze ? 1.f : .25f;
        for (std::size_t i=0;i<k.nose.size();++i) { turn(k,p,k.nose[i],pitch((.05f*quick+(i>1 ? .16f*reach*std::sin(t*.9f+s) : 0)))); turn(k,p,k.nose[i],quat::axisAngle({0,0,1},.06f*std::sin(t*.8f+s-float(i)*.6f))); }
        for (std::size_t i=0;i<k.tail.size();++i) if (const double a=k.swing.turn(b.id,t,i,k.tail.size());a!=0) turn(k,p,k.tail[i],quat::axisAngle(k.across,float(a)*(steps ? .4f : lies ? 0.f : 1.f)));      // the walk moves it by itself
        // An ear now and then.
        for (std::size_t i=0;i<k.ears.size();++i) { const float w=std::max(0.f,std::sin(t*.7f+s*3+float(i)*2.1f)-.86f)*7; turn(k,p,k.ears[i],yaw((i%2 ? -.3f : .3f)*w*std::sin(t*14.f))); }
    }
    /// The neck and head go round to what it looks at, the joint of the skull by most; in a turn the shoulders go first and the tail lies along the curve behind.
    static void regards(const Kind& k, const Beast& b, Pose& p) {
        const float n=float(k.neck.size()), head=k.head<0 ? 0.f : k.neck.empty() ? 1.f : .4f; if (k.back>=0 && !k.neck.empty()) turn(k,p,k.back,yaw(b.bend*.35f));
        for (int i:k.neck) turn(k,p,i,yaw((1-head)*(b.look-b.bend*.35f)/n)*pitch(-(1-head)*b.raise/n)); if (k.head>=0) turn(k,p,k.head,yaw(head*(b.look-b.bend*.35f))*pitch(-head*b.raise));
        for (int i:k.tail) turn(k,p,i,yaw(-b.bend/float(k.tail.size())));      // a yaw to the left carries what hangs behind to the right
    }
    /// The body as it rolls (Rolling.h): closed as far as `curl` says, its wheels turned by the way it has come.
    static void curls(const Kind& k, const Beast& b, float share, Pose& p) {
        if (k.curl>=0 && b.curl>0 && share>0) { const auto& c=k.model->clips[std::size_t(k.curl)]; Pose q=k.rest; aiverse::render::sampleClip(c,(k.as==Rolling::As::Hoop ? b.curl : 1.f)*c.duration*.5f,q); if (k.as==Rolling::As::Hoop) p=q; else for (const auto& l:k.rig.legs) for (int n:{l.a,l.b,l.c,l.foot}) p[std::size_t(n)].r=aiverse::render::nlerp(p[std::size_t(n)].r,q[std::size_t(n)].r,share); }
        for (int n:k.wheels) turn(k,p,n,pitch(float(Rolling::turn(k.wheel,b.rolled))));
    }
    /// How far the lids are shut: a wink of a fifth of a second every few seconds, each animal at its own time.
    static float blinks(std::uint32_t id, double t) { const double every=3.6+double(id*7u%13u)*.41, x=std::fmod(t+double(id%97u)*1.37,every)/.24; return x<1 ? float(std::sin(3.14159265358979*x)) : 0.f; }
    /// The lower jaw goes down and the skull a little up, as in everybody who roars.
    static void gapes(const Kind& k, float open, Pose& p) {
        if (k.jaw.node<0 || k.head<0) return; turn(k,p,k.head,pitch(-.22f*k.jaw.wide*open)); turn(k,p,k.jaw.node,pitch(k.jaw.wide*open));
    }
    Vec middle(const Beast& b, double height) const { return b.dir*(radius_+height+b.lift+kinds_[std::size_t(b.kind)]->top*b.size*.58); }
    Vec east(Vec dir) const { Vec e=cross({0,1,0},dir); return length(e)>1e-9 ? normalize(e) : Vec{1,0,0}; }
    /// The ground under an animal; asked again only while it moves or finer tiles may have come.
    Place& place(const Beast& b, const Frame& f) {
        auto& p=places_[b.id]; p.seen=f.seconds; p.kind=b.kind;
        // The ground in the picture changes with the camera. Who flies does not stand on it and must not leap with it.
        if (b.flies) { p.height=b.high-b.lift; p.slope=p.lean=0; p.dir=b.dir; p.heading=b.heading; p.asked=f.seconds; return p; }
        const bool tiny=p.on && p.level==kCopies-1; const double most=tiny ? .5 : .01;       // far away a step is less than a pixel
        if (length(b.dir-p.dir)*f.radius<most && std::fabs(p.heading-b.heading)<most && f.seconds-p.asked<(tiny ? 1.5 : .5)) return p;
        const Vec e=east(b.dir), n=cross(b.dir,e), way=n*std::cos(b.heading)+e*std::sin(b.heading); const Kind& own=*kinds_[std::size_t(b.kind)]; const double half=(own.as==Rolling::As::Rider ? own.base : own.as==Rolling::As::Ball || b.curl>.5f ? own.wheel*.35 : own.length*.28)*b.size;
        double front=0, back=0; p.soft=soft(b,f,p.bed); const auto under=[&](Vec d, double& h) { const bool there=(drawn_ && drawn_(normalize(d),h,nullptr)) || height_(f.body,normalize(d),h); h-=p.soft; return there; };
        const bool a=under(b.dir+way*(half/f.radius),front), c=under(b.dir-way*(half/f.radius),back);
        // What stands on one foot is asked about on all four sides, or it hangs over a slope that falls to its side.
        const Vec flank=cross(b.dir,way); double left=front, right=back; if (b.rooted) { under(b.dir+flank*(half/f.radius),left); under(b.dir-flank*(half/f.radius),right); }
        const auto fall=[&](double x, double y) { return b.rooted && !b.low ? 0 : std::clamp((x-y)/(2*half),-.6,.6); };
        const double h=b.rooted && !b.low ? std::min({front,back,left,right}) : (front+back)/2, s=fall(front,back), l=b.low ? fall(left,right) : 0, k=p.asked<0 || std::fabs(h-p.height)>.1*kinds_[std::size_t(b.kind)]->top*b.size ? 1 : std::min(1.0,double(f.dt)*8+(f.seconds-p.asked)*.5);
        if (a && c && f.seconds-p.tread.at>.2) { p.height+=(h-p.height)*(length(b.dir-p.dir)*f.radius>.01 && !tiny ? 1 : k); p.slope+=(s-p.slope)*k; p.lean+=(l-p.lean)*k; }
        p.dir=b.dir; p.heading=b.heading; p.asked=f.seconds; return p;
    }
    const std::vector<mat4>& beat(Kind& k, const Beast& b, float t) {
        Deed d=b.blend<.5f ? b.was : b.act; const bool wheel=k.as==Rolling::As::Ball || (k.as==Rolling::As::Hoop && d==Deed::Run && b.curl>.5f); if (k.as!=Rolling::As::None && d==Deed::Run && !wheel) d=k.as==Rolling::As::Hoop ? Deed::Stand : Deed::Walk; const int clip=d==Deed::Fly ? (k.fly>=0 ? k.fly : k.idle) : d==Deed::Glide ? (k.glide>=0 ? k.glide : k.idle) : d==Deed::Work ? k.work : k.trade(d);      // folk on wings hang in the air when idle
        const double ph=wheel ? b.rolled/Rolling::round(k.wheel) : strides(d) ? b.phase : clip>=0 ? t/std::max(.05,double(k.model->clips[std::size_t(clip)].duration))+b.id*.37 : b.id*.0625; const int i=std::min(kBeats-1,int((ph-std::floor(ph))*kBeats));
        auto& out=k.beats[int(d)][i]; if (!out.empty()) return out;
        Beast q; q.id=std::uint32_t(i); q.phase=(i+.5)/kBeats; q.curl=wheel ? 1.f : 0.f; q.rolled=wheel ? q.phase*Rolling::round(k.wheel) : q.phase*k.stride; const float at=clip>=0 ? float(((i+.5)/kBeats-std::fmod(i*.37,1.0)+1)*double(k.model->clips[std::size_t(clip)].duration)) : float(i)*1.7f;
        act(k,q,d,at,then_); std::vector<mat4> w; aiverse::render::worldMatrices(*k.model,then_,w);
        const auto& skin=k.model->skins[0]; for (std::size_t j=0;j<skin.joints.size();++j) out.push_back(aiverse::render::modelSkinJointMatrix(skin,j,w)); return out;
    }
    /// How deep this foot of it goes into what lies there, by its own weight and that of the planet: into the snow, or into the ground where no snow is.
    double sinks(const Kind& k, const Prints::Foot& t, double size, const planet::Bed& on) const {
        const double newtons=planet::Soil::load(k.heft*size*size*size,pull,int(k.feet.size()),t.down), wide=t.wide*size, length=t.length*size, white=std::clamp((on.snow-.45)/.4,0.,1.);
        const double ground=white<1 ? std::min({on.sinks(newtons,planet::kPi*wide*length,std::min(wide,length)),k.leg*size*.4,.4}) : 0; return white>0 ? ground+(Prints::depth(newtons,wide,length,k.leg*size)-ground)*white : ground;
    }
    planet::Bed lies(Vec dir) const { planet::Bed o; if (bed) o=bed(dir); if (snow) o.snow=std::max(o.snow,snow(dir)); return o; }
    /// Metres that it sinks into the ground where it is, and what that is. Where little snow lies the shader shows patches: there it stands on the ground.
    double soft(const Beast& b, const Frame& f, planet::Bed& on) const {
        on={}; if (!prints || b.id==carved || b.rooted || b.flies || length(b.dir*(f.radius)-f.eye*(f.radius/length(f.eye)))>Prints::kFar*1.3) return 0;
        const Kind& k=*kinds_[std::size_t(b.kind)]; if (k.feet.empty()) return 0; on=lies(b.dir); double least=1e9; for (const auto& t:k.feet) least=std::min(least,sinks(k,t,b.size,on)); return least;
    }
    /// What it leaves behind: under feet that are drawn one by one exactly where they stand, otherwise along its way by the times of its walk.
    void printed(const Beast& b, const Frame& f) {
        if (b.id==carved || b.rooted || b.flies || b.lift>0 || b.act==Deed::Fly || b.act==Deed::Glide || length(b.dir*f.radius-f.eye*(f.radius/length(f.eye)))>Prints::kFar) return;
        const auto i=places_.find(b.id); const Kind& k=*kinds_[std::size_t(b.kind)]; if (i==places_.end() || k.feet.empty()) return; const Place& p=i->second; if (!p.bed.known && p.bed.snow<=0) return;      // no ground is loaded yet: its trail waits for it
        const Vec e=east(b.dir), n=cross(b.dir,e), way=n*std::cos(b.heading)+e*std::sin(b.heading), side=cross(b.dir,way); const double size=b.size;
        const bool white=p.bed.snow>.45; const auto left=[&](const Prints::Foot& t, const planet::Bed& on) { const double d=sinks(k,t,size,on); return on.snow>.45 ? d : on.keeps(d,std::min(t.wide,t.length)*size); };
        const Prints::Foot* heavy=&k.feet[0]; double most=0; for (const auto& t:k.feet) if (const double d=left(t,p.bed); d>most) { most=d; heavy=&t; }
        const bool told=k.rig.any() && p.tread.at==f.seconds && p.tread.legs.size()==k.rig.legs.size(); const double runs=white ? 0 : p.bed.runs();
        if (told && most>0) for (std::size_t j=0;j<k.feet.size();++j) if (const auto& s=p.tread.legs[j]; s.down) { const auto& t=k.feet[j]; const auto& at=k.rig.legs[j].at; prints->add(normalize(s.hold+(side*(t.aside-double(at.x))+way*(t.ahead-double(at.z)))*size),way,f.radius,t.length*size*Prints::kLoose,t.wide*size*Prints::kLoose,left(t,p.bed),runs,white); }
        prints->walk(b.id,b.dir,way,f.radius,size,b.phase,std::max(.05,(b.act==Deed::Run && k.moves.clip>=0 ? k.moves.stride : k.stride))*size,most,told,k.feet,[&](Vec d) { return left(*heavy,lies(d))/most; },runs,white);
    }
    /// The soles at rest, and when each stands in the walk. A body without legs draws a furrow: a print as wide as itself, over and over.
    static void soles(Kind& k, const std::vector<mat4>& still) {
        k.feet.clear(); k.leg=0;
        for (const auto& l:k.rig.legs) {
            double x0=1e9, x1=-1e9, z0=1e9, z1=-1e9; for (const auto& e:l.edge) { const float3 q=still[std::size_t(l.foot)].transformPoint(e); x0=std::min(x0,double(q.x)); x1=std::max(x1,double(q.x)); z0=std::min(z0,double(q.z)); z1=std::max(z1,double(q.z)); }
            if (l.edge.empty()) { x0=double(l.at.x)-l.wide; x1=double(l.at.x)+l.wide; z0=double(l.at.z)-l.wide; z1=double(l.at.z)+l.wide; }
            Prints::Foot t; t.aside=(x0+x1)/2; t.ahead=(z0+z1)/2; t.wide=std::max(.004,(x1-x0)/2); t.length=std::max(.004,(z1-z0)/2);
            double c=0, s=0; for (int i=0;i<32;++i) if (l.stands[std::size_t(i)]) { const double a=(i+.5)*planet::kPi/16; c+=std::cos(a); s+=std::sin(a); } t.phase=std::atan2(s,c)/(2*planet::kPi); t.down=std::count(l.stands.begin(),l.stands.end(),true)/32.; k.feet.push_back(t); k.leg+=l.reach/double(k.rig.legs.size());
        }
        if (k.feet.empty() && k.walk>=0) { const double r=.4*std::min(k.top,k.length), n=std::clamp(std::ceil(k.stride/(r*.9)),1.,24.); k.leg=r*2; for (int i=0;i<int(n);++i) k.feet.push_back({0,0,r,r*1.5,i/n}); }
    }
    /// Its feet and its trunk, for whatever grows under them. A body without legs, and one that rests, lies on the ground with all it has.
    void tramples(const Kind& k, const Beast& b, const Place& p, double radius, Vec way, double rests) {
        const double size=b.size, tall=k.top*size, weight=std::clamp(tall/.5,.2,1.); const Vec at=b.dir*(radius+p.height);
        if (k.crawl.any()) {       // the head draws the furrow, the body lies in it
            const auto& c=k.crawl; const std::size_t n=std::min(c.joints.size(),p.crawl.spots.size()); if (n<4) return; const auto on=[&](std::size_t i) { return Crawl::under(p.crawl,i,radius); };
            const double r=std::max(.02,c.joints[n/2].wide*size); trample->foot(std::uint64_t(b.id)<<8,on(c.neck),planet::normalize(on(c.neck)-on(c.neck-1)),r*1.2,weight);
            for (std::size_t i=1;i+1<n;i+=2) { const Vec d=on(i+1)-on(i-1); trample->trunk(on(i),planet::normalize(d),planet::length(d)*.5,std::max(.01,c.joints[i].wide*size),.01,2*r); } return; }
        if (!k.rig.any()) { const double r=std::max(.03,.5*std::min(k.top,k.length)*size); trample->foot(std::uint64_t(b.id)<<8,at,way,r,weight); trample->trunk(at,way,k.length*size*.4,r,.02,tall); return; }
        double x=0, lo=1e9, hi=-1e9, hip=1e9; for (const auto& l:k.rig.legs) { x=std::max(x,std::fabs(double(l.at.x))); lo=std::min(lo,double(l.at.z)); hi=std::max(hi,double(l.at.z)); hip=std::min(hip,l.reach*Tread::kStands); }
        for (std::size_t i=0;i<k.rig.legs.size() && i<p.tread.legs.size();++i) if (const auto& s=p.tread.legs[i]; s.down) trample->foot(std::uint64_t(b.id)<<8|i,s.hold,way,std::max(.03,k.rig.legs[i].wide*size),weight);
        trample->trunk(at+way*((lo+hi)*.5*size),way,((hi-lo)*.5+k.top*.12)*size,std::max(x,.1*k.top)*size,std::max(.02,hip*size*(1-rests)),tall);
    }
    /// A rooted plant whose stalks have bones of their own (stalk0_0, stalk0_1 ... up each of them) gives way under whoever walks through it,
    /// every stalk by itself; its leaves, on the root, are pressed flat.
    void bow(const Kind& k, const Beast& b, Place& p, const Frame& f, const Tread::Axes& ax, std::vector<mat4>& world) const {
        const double size=b.size, dt=p.bowedAt<0 ? 0 : std::clamp(f.seconds-p.bowedAt,0.,.1); p.bowedAt=f.seconds; p.bowed.resize(k.stalks.size()+1); const bool any=trample->any(f.body);
        const auto out=[&](Vec v) { return ax.root+(ax.side*v.x+ax.up*v.y+ax.fore*v.z)*size; }; const auto in=[&](Vec v) { return Vec{dot(v,ax.side),0,dot(v,ax.fore)}; };
        // Down with the body, up again more slowly.
        const auto ease=[&](Vec& now, Vec to) { now=now+(to-now)*(1-std::exp(-dt*(length(to)>length(now) ? 14 : 2.2))); if (length(now)<1e-3 && length(to)<1e-3) now={}; };
        for (std::size_t i=0;i<=k.stalks.size();++i) {
            Vec& lean=p.bowed[i]; const bool leaves=i==k.stalks.size(); if (!any && length(lean)<=0) continue;
            const Vec mid=leaves || k.stalks[i].empty() ? Vec{} : Tread::point(world[std::size_t(k.stalks[i][k.stalks[i].size()/2])]);
            const double high=leaves ? .3 : k.stalks[i].empty() ? 0 : Tread::point(world[std::size_t(k.stalks[i].back())]).y*1.3;
            ease(lean,any && high>0 ? in(trample->press(out({mid.x,0,mid.z}),high*size,.3*size)) : Vec{}); if (length(lean)<1e-3) continue;
            if (leaves) { if (k.model->nodes[0].name!="root") continue; const float low=float(1-.75*std::min(length(lean)/Trample::kFlat,1.)); for (int c=0;c<4;++c) world[0].m[c*4+1]*=low; continue; }
            for (const int n:k.stalks[i]) { auto& m=world[std::size_t(n)]; const Vec at=Tread::point(m); Vec to=at;
                for (int c=0;c<3;++c) { Vec turn{m.m[c*4],m.m[c*4+1],m.m[c*4+2]}; to=Trample::bend(at,{0,1,0},lean,high,0,0,&turn); m.m[c*4]=float(turn.x); m.m[c*4+1]=float(turn.y); m.m[c*4+2]=float(turn.z); }
                m.m[12]=float(to.x); m.m[13]=float(to.y); m.m[14]=float(to.z); }
        }
    }
    /// Large in the picture though only its light form is here, until the page brings the fine part: it stands on its feet like the others.
    static bool near(const Kind& k, const Beast& b, const Place& p, const Frame& f) { if (k.vb.valid() || p.level==kCopies-1) return false; const double far=planet::length(b.dir*(f.radius+p.height)-f.eye), pixel=2*std::tan(double(f.camera.fovY)*.5)/double(f.height); return k.reach*b.size>far*pixel*kSharp; }
    /// The ends of long hair stay behind when the trunk goes and swing on when it stops: a pendulum hung on the back, as long as two thirds of the hair.
    Vec swing(const Kind& k, Place& p, const Vec& root, const Vec& side, const Vec& up, const Vec& fore, double size, const Frame& f, double hangs) {
        const float3 o=k.back>=0 ? float3{world_[std::size_t(k.back)].at(0,3),world_[std::size_t(k.back)].at(1,3),world_[std::size_t(k.back)].at(2,3)} : float3{0,0,0}; const Vec now=root+(side*o.x+up*o.y+fore*o.z)*size;
        const double dt=f.seconds-p.tipsAt; if (dt==0) return p.tips; const Vec moved=now-p.backAt; const double L=hangs*size; p.backAt=now; p.tipsAt=f.seconds;
        if (p.tipsAt-dt<0 || dt<0 || dt>.25 || length(moved)>1.5) { p.tips=p.tipsGo={}; return p.tips; }
        const double w=std::clamp(std::sqrt(9.8/std::max(L*.67,.01)),4.,14.); const int n=std::max(1,int(std::ceil(dt/.012))); const double h=dt/n; const Vec go=moved*(1/dt);
        for (int i=0;i<n;++i) { p.tips=p.tips-moved*(1./n); p.tipsGo=p.tipsGo+(p.tips*(-w*w)-(p.tipsGo-go*.72)*(.7*w))*h; p.tips=p.tips+p.tipsGo*h; }
        const double far=length(p.tips), most=.30*L; if (far>most) p.tips=p.tips*(most/far); return p.tips;
    }
    /// The coat of the season, 0..1: found by the snow about it when it is first seen, afterwards it turns slowly and not at every patch it walks over.
    static double whitens(Place& p, double snow, double now) {
        const double t=std::clamp((snow-.25)/.45,0.,1.), want=t*t*(3-2*t), step=.02*std::clamp(now-p.whiteAt,0.,1.); p.whiteAt=now; return p.white=p.white<0 ? want : p.white+std::clamp(want-p.white,-step,step);
    }
    void pose(Kind& k, const Beast& b, const Frame& f, int level, float* out) {
        const auto& m=*k.model; const float t=float(std::fmod(f.seconds,4096.0)), blend=std::clamp(b.blend,0.f,1.f); const bool mark=level==kCopies-1 && !k.crawl.any();
        // Who lies has its feet nowhere: it stands on them as it did before or will after, and is laid down from there.
        const float eased=blend*blend*(3-2*blend), rests=!k.moves.lies() ? 0 : (low(b.act) ? eased : 0)+(low(b.was) ? 1-eased : 0);
        const Deed is=rests>0 && low(b.act) ? (low(b.was) ? Deed::Stand : b.was) : b.act, had=rests>0 && low(b.was) ? is : b.was;
        if (!mark) { ++posed_; act(k,b,is,t,now_); }
        if (!mark && blend<1 && had!=is) { act(k,b,had,t,then_); const float w=eased; for (std::size_t i=0;i<now_.size();++i) { now_[i].t=then_[i].t+(now_[i].t-then_[i].t)*w; now_[i].r=aiverse::render::nlerp(then_[i].r,now_[i].r,w); } }
        if (!mark && (b.look!=0 || b.raise!=0 || b.bend!=0)) regards(k,b,now_);
        if (!mark && b.gape>0) gapes(k,b.gape,now_); const bool own=b.self.on && k.stature.any() && !k.crawl.any() && !mark; if (own) k.stature.joints(b.self,now_);
        if (!mark) aiverse::render::worldMatrices(m,now_,world_);
        Place& p=place(b,f); const Vec e=east(b.dir), n=cross(b.dir,e), way=n*std::cos(b.heading)+e*std::sin(b.heading); const double size=b.size;
        // The trunk lies along the slope, the legs stand on what is under each of them.
        Tread::Body body{b.dir,cross(b.dir,way),way,f.radius,size,p.height+b.lift,p.slope,p.lean}; Tread::Axes ax=Tread::axes(body);
        if ((level<kFine || near(k,b,p,f)) && k.rig.any() && k.as!=Rolling::As::Rider && !(k.as==Rolling::As::Hoop && (is==Deed::Run || had==Deed::Run)) && b.lift<=0 && b.act!=Deed::Fly && b.act!=Deed::Glide) {
            const double w=eased, going=(strides(is) ? w : 0)+(strides(had) ? 1-w : 0), races=(is==Deed::Run ? w : 0)+(had==Deed::Run ? 1-w : 0);
            // Small stones it steps on, not through; round the others it goes (Habits.h).
            if (stones && !b.led) { const Vec at=b.dir*(f.radius+p.height); if (f.seconds-p.pebbledAt>.5 || f.seconds<p.pebbledAt || length(at-p.pebbled)>.3*k.reach*size) { p.pebbledAt=f.seconds-(p.pebbledAt<0 ? (b.id%16)/32. : 0); p.pebbled=at; p.pebbles.clear(); stones(f.body,at,1.5*k.reach*size,std::max(.02,.02*k.top*size),p.pebbles); const double step=Habits::step(k.top)*size; std::erase_if(p.pebbles,[&](const Boulder& q) { return q.tall>step; }); } }
            ax=Tread::tread(m,races>.5 && k.moves.clip>=0 ? k.moves.rig : k.rig,p.tread,body,going,b.phase,f.seconds,[&](Vec d, double& h, Vec* up) { if (!(drawn_ && drawn_(d,h,up)) && !height_(f.body,d,h)) return false; const double rise=Boulder::over(p.pebbles,d,f.radius+h); h+=rise>0 ? rise : -p.soft; return true; },now_,world_);
            p.height=body.height; p.slope=body.slope; p.lean=body.lean;
        }
        if (k.crawl.any()) {
            const double going=(strides(is) ? eased : 0)+(strides(had) ? 1-eased : 0);
            Crawl::crawl(m,k.crawl,p.crawl,body,ax,going,b.id,f.seconds,[&](Vec d, double& h, Vec* up) { return (drawn_ && drawn_(d,h,up)) || height_(f.body,d,h); },[&](Vec from, Vec to, double far) { return solid && level<kFine ? solid(f.body,from,to,far) : -1.; },k.rest,now_,world_);
        }
        if (trample && level<kFine && planet::length(b.dir*(f.radius+p.height)-f.eye)<kTreads+k.reach*size && !b.rooted && !b.flies && b.lift<=0 && b.act!=Deed::Fly && b.act!=Deed::Glide) tramples(k,b,p,f.radius,way,rests);
        if (b.rooted && !mark && !k.stalks.empty() && trample) bow(k,b,p,f,ax,world_);
        if (!mark && rests>0) { act(k,b,low(b.act) ? b.act : b.was,t,then_); if (own) k.stature.joints(b.self,then_); for (std::size_t i=0;i<now_.size();++i) { now_[i].t=now_[i].t+(then_[i].t-now_[i].t)*rests; now_[i].r=aiverse::render::nlerp(now_[i].r,then_[i].r,rests); } aiverse::render::worldMatrices(m,now_,world_); }
        const Vec &side=ax.side, &up=ax.up, &fore=ax.fore, &root=ax.root;
        const float3 X=f.toSceneAxis(side), Y=f.toSceneAxis(up), Z=f.toSceneAxis(fore), at=f.toScene(root); const float s=float(size/f.unit);
        const float3 middle=f.toScene(root+b.dir*(k.top*size*.5));
        out[0]=middle.x; out[1]=middle.y; out[2]=middle.z; out[3]=mark ? 0 : blinks(b.id,f.seconds); for (int i=0;i<3;++i) out[4+i]=b.tint[i]; out[7]=0;
        { const float3 l=f.toScene(root+side*b.lamp.x+up*b.lamp.y+fore*b.lamp.z); out[8]=l.x; out[9]=l.y; out[10]=l.z; out[11]=b.open; for (int i=0;i<3;++i) out[12+i]=b.glow[i]; out[15]=mark ? 0 : b.gape; }
        for (int i=16;i<24;++i) out[i]=0;
        for (int i=24;i<60;++i) out[i]=0;
        if (const auto& s=b.self;s.on) { for (int i=0;i<4;++i) out[24+i]=s.face[std::size_t(i)]; out[28]=s.face[4]; out[29]=s.face[5]; out[30]=float(s.scars)+float((b.id*2654435761u)>>12)/1048577.f; out[31]=s.mark; const double pale=k.stature.grown() && k.hide.kind==Hide::fur ? s.grey : 0; const auto c=aiverse::genesis::selves::through(s.dark-.5*pale,s.second-.15*pale); /* white hairs all over whoever has a coat all over: they hold no pigment */ for (std::size_t i=0;i<3;++i) out[32+i]=float(c[i]); out[35]=1; if (k.style.locks>0) out[20]=s.grey; }
        else if (k.style.locks>0 && !b.rooted) { const Paint c=paintOf(k.dye,b.size); for (int i=0;i<3;++i) out[4+i]*=c.tint[i]; out[20]=c.grey; out[21]=c.bleach; out[22]=c.winter>0 && snow ? c.winter*float(whitens(p,snow(b.dir),f.seconds)) : 0; out[23]=c.wool; }
        if ((k.style.hang>0 || k.clad) && level<kFine) { const Vec o=swing(k,p,root,side,up,fore,size,f,k.style.hang>0 ? double(k.style.hang) : .40*k.top); const float3 g=f.toSceneAxis(o); out[16]=float(g.x/f.unit); out[17]=float(g.y/f.unit); out[18]=float(g.z/f.unit); out[19]=.25f+.75f*float((b.id*2654435761u)>>24)/255; }      // the last: how much dirt it has picked up
        if (b.need.on && k.closet.any) {      // chosen once, when they go out
            if (!(p.need==b.need)) { p.need=b.need; p.worn=wardrobe::dress(k.closet,b.need); } const auto& w=p.worn; out[36]=float(w.off); out[37]=1; out[38]=w.worn; out[39]=w.dirt; for (std::size_t i=0;i<4;++i) out[40+i]=w.hem[i]; for (std::size_t i=0;i<wardrobe::kRoles;++i) out[44+i]=wardrobe::packed(w.tint[i]); if (k.closet.sleeve.on) { out[50]=w.sleeve; out[51]=wardrobe::pointed(k.closet.sleeve.up); } }
        else if (k.closet.of[wardrobe::Boots].on) { out[37]=1; for (std::size_t i=0;i<wardrobe::kRoles;++i) out[44+i]=wardrobe::packed({1,1,1}); for (int i=40;i<44;++i) out[i]=-1e3f; }
        if (const auto& g=k.closet.of[wardrobe::Boots];g.on) { std::array<float,3> c=g.made; if (b.need.on) for (std::size_t i=0;i<3;++i) c[i]*=p.worn.tint[wardrobe::Boots][i]; out[37]=1+wardrobe::packed(c); }      // the colour of a boot, for the foot in it
        if (const Dirt& d=b.dirt.known ? b.dirt : weather.land; weather.dirt && d.known && !b.rooted) soil(k,b,d,p,size,f.seconds,out);
        const auto& skin=m.skins[0]; const std::vector<mat4>* bones=mark ? &beat(k,b,t) : nullptr;
        for (std::size_t j=0;j<skin.joints.size();++j) {
            const mat4 bare=mark ? (*bones)[j] : aiverse::render::modelSkinJointMatrix(skin,j,world_), q=own ? k.stature.flesh(b.self,std::size_t(skin.joints[j]),bare) : bare; float* o=out+(kHead+int(j)*3)*4;
            for (int c=0;c<4;++c) { const float x=q.at(0,c)*s, y=q.at(1,c)*s, z=q.at(2,c)*s; const float3 v=X*x+Y*y+Z*z+(c==3 ? at : float3{0,0,0}); o[c]=v.x; o[4+c]=v.y; o[8+c]=v.z; }
        }
    }
    /// What clings to it (src/Grime.h), in the measure of the body at rest: dust at the feet, how fast it thins upwards, dust on the back, the colour of that ground; mud, how high it reaches, dust on the side it lies on.
    void soil(const Kind& k, const Beast& b, const Dirt& d, Place& p, double size, double now, float* out) const {
        namespace G=aiverse::genesis::grime; if (now-p.soiledAt>2 || now<p.soiledAt) { p.soiledAt=now; G::Body q; q.id=b.id; q.kg=k.room.mass()*size*size*size; q.legs=std::max(k.leg,k.top*.1)*size; double under=0; for (const auto& t:k.feet) under+=3.14159*t.wide*t.length; q.area=std::max(under*size*size,1e-6); q.walk=k.speed*size; q.run=k.moves.speed*size; q.flies=b.flies; q.hair=k.style.hang>0 ? k.style.hang*size : k.style.locks>0 || k.hide.kind==Hide::fur ? .02*size : k.hide.kind==Hide::feathers ? .015 : 0; q.lies=k.room.known; q.washes=b.self.on; q.rolls=!q.washes;
            p.grime=G::coat(q,{weather.g,weather.rainMm,double(d.sand),weather.wet,double(d.shore),double(d.grass),double(d.snow),d.seed}); }
        const auto& c=p.grime; if (c.clean()) return; const auto byte=[](float x) { return std::floor(std::sqrt(std::clamp(x,0.f,1.f))*255+.5f); };
        float* o=out+52; o[0]=float(-std::log(1-std::min(c.feet,.997))); o[1]=float(size/c.high); o[2]=float(c.back); o[3]=byte(d.rgb[0])*65536+byte(d.rgb[1])*256+byte(d.rgb[2]); o[4]=float(c.mud); o[5]=float(c.mire/size); o[6]=float(c.under); o[7]=float((b.id*2654435761u)>>12)/1048577.f; out[19]=0; }
    /// Locks every animal of this copy wears: beside the eye the whole coat, a herd shares what one coat costs.
    int worn(const Kind& k, int level) const {
        const int n=k.levels[level].count; if (level>=kFine || !n || k.fur.empty() || (k.grown && !shaggy_)) return 0; const bool hangs=k.style.hang>kShaggy;      // a coat this long hides broad locks that have to be made up for: a herd keeps more of it
        const int whole=k.grown && !hangs ? std::min(k.furred,int(k.levels[level].large*(air_.phone ? 4 : 8)*thrift_)) : k.furred;      // the coat of a grown body is even all over, and locks finer than the picture can tell are not worth drawing
        return level ? air_.phone ? hangs ? std::min(k.furred/2,kHerdLocks/5/n) : 0 : std::min(k.furred/(hangs ? 4 : 6),kHerdLocks/n) : std::min(whole,(air_.phone ? kNearLocks/4 : kNearLocks)/n);
    }
    bool dressedInFur(const Kind& k, int level) const { return k.style.hang>0 && !k.pelt && k.furred>=k.locks() && worn(k,level)>0; }
    Uniform uniform(const Frame& f) const {
        Uniform u{}; const float sun=std::max(f.sun.y,0.f); u.to[0]=f.sun.x; u.to[1]=f.sun.y; u.to[2]=f.sun.z; u.bounce[0]=bounce.x; u.bounce[1]=bounce.y; u.bounce[2]=bounce.z; u.bounce[3]=sun; f.torch.pack(u.torch,[](float3 v) { return v; }); u.misc[3]=float(f.unit); u.life=life; u.fur[1]=float(std::fmod(f.seconds,3600.)); return u;
    }
    /// The rows of one copy that throw a shadow into the map that is drawn now: they lie by distance (prepare()), so the ends that miss it fall away. stand_ has a ball for every row.
    std::pair<int,int> thrown(const Level& l, const Frame& f) const {
        int a=l.first, b=l.first+l.count; const auto& c=f.column; if (c.half>1e299 || c.lamp) return {a,l.count};
        const auto in=[&](int i) { const auto& s=stand_[std::size_t(i)]; return s.radius>c.texel*.75 && c.meets(s.at-f.eye,s.radius); };
        while (a<b && !in(a)) ++a; while (b>a && !in(b-1)) --b; return {a,b-a};
    }
    /// cast: only what throws a shadow into the map of this frame.
    template<class Pick> void draw(gfx::Device& dev, Uniform u, const Pick& pick, bool lit, const Frame* cast=nullptr) const {
        for (const auto& k:kinds_) { int bound=0;
            for (const auto& l:k->levels) if (const int part=k->light && &l-k->levels>=kFine ? 2 : 1;l.count && (part==2 || k->vb.valid())) if (const auto [first,count]=cast ? thrown(l,*cast) : std::pair{l.first,l.count};count) for (const auto& p:l.parts) { if (!pick(p) || (p.look==5 && !l.open) || (p.slab && lit && dressedInFur(*k,int(&l-k->levels)))) continue;
                if (bound!=part) { if (!bound && lit) for (int i=0;i<3;++i) dev.setTexture(1+i,k->tex[i].valid() ? k->tex[i] : k->small[i]); bound=part; dev.setVertexBuffer(part==2 ? k->farVb : k->vb); dev.setIndexBuffer(part==2 ? k->farIb : k->ib); }
                u.misc[0]=float(first); u.misc[1]=float(p.look); u.misc[2]=p.rough; u.to[3]=float(k->top); for (int i=0;i<4;++i) u.color[i]=p.color[i]; u.hide[0]=part==2 || p.look==2 || p.look==5 ? 0.f : float(k->hide.kind); u.hide[1]=p.look==5 ? float(k->jaw.length)*.045f : p.look ? k->hide.kind==Hide::feathers ? .0005f : .0002f : k->hide.size; u.hide[3]=k->hide.smooth; for (int i=0;i<4;++i) u.head[i]=k->face[i]; u.fur[2]=k->clad ? .030f*float(std::clamp(breeze,.15,3.)) : 0; u.hide[2]=k->combed && part==1 && !p.look;
                dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(p.count,p.first,0,std::uint32_t(p.look==5 ? l.open : count)); } }
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 h_clip; vec4 aTo; vec4 h_misc; vec4 h_color; vec4 h_bounce; vec4 aTorch,aTorchAt,aTorchTo,aTorchSpot; vec4 aLife; vec4 h_hide; vec4 h_fur; vec4 h_head; };\n";
#define GENESIS_HERD_SKIN R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec3 a_nrm; layout(location=2) in vec2 a_uv; layout(location=3) in vec4 a_tan; layout(location=4) in vec4 a_col; layout(location=5) in vec4 a_joint; layout(location=6) in vec4 a_weight;
uniform highp sampler2D tex4;
// Everybody has a face of its own: the same head, wider here and longer there, by a few parts in a hundred. Smooth in space, so eyes, lids and hair go with the skin.
vec3 faced(int row,vec3 p){ if(h_head.w<=0.0||texelFetch(tex4,ivec2(8,row),0).w<0.5) return p; vec3 q=(p-h_head.xyz)/h_head.w; float w=(1.0-smoothstep(1.3,2.1,length(q)))*smoothstep(-1.5,-0.75,q.y); if(w<=0.0) return p;
  vec4 a=texelFetch(tex4,ivec2(6,row),0), b=texelFetch(tex4,ivec2(7,row),0); float low=smoothstep(0.15,-0.6,q.y), fore=smoothstep(0.0,0.8,q.z), brow=(q.y-0.35)/0.24, mid=q.x/0.35;
  vec3 d=vec3(q.x*(a.x*low+a.y*smoothstep(0.05,0.55,q.y)),q.y*a.z-fore*b.y*exp(-mid*mid)*0.8,fore*(low*a.w*1.2+b.x*exp(-brow*brow))); return p+d*w*h_head.w; }
void bones(int row,out vec4 x,out vec4 y,out vec4 z){ vec4 w=a_weight/max(dot(a_weight,vec4(1.0)),1e-4); x=y=z=vec4(0.0);
  for(int i=0;i<4;i++){ if(w[i]<=0.0) continue; int c=15+int(a_joint[i]+0.5)*3; x+=w[i]*texelFetch(tex4,ivec2(c,row),0); y+=w[i]*texelFetch(tex4,ivec2(c+1,row),0); z+=w[i]*texelFetch(tex4,ivec2(c+2,row),0); } }
// What is worn has two numbers in the alpha of its points (src/Wardrobe.h): which piece it is and how loose it hangs. x: the piece, -1 for skin; y: 0...1.
vec2 worn(){ float a=floor(a_col.a*255.0+0.5); if(h_misc.y>0.5||a>253.5||a<13.5) return vec2(-1.0,0.0); a=253.0-a; float n=mod(a,16.0); return vec2(n,(a-n)/224.0); }
// What the foot is in a boot and out of it: 1 toes, 2 the rest, 0 no foot.
float footed(){ float a=floor(a_col.a*255.0+0.5); return h_misc.y>0.5||a>2.5?0.0:a; }
vec3 unpacked(float c){ vec3 q=vec3(floor(c/65536.0),floor(mod(c,65536.0)/256.0),mod(c,256.0))/255.0; return q*q*4.0; }
// One of them may have it off.
bool off(int row,float n){ return n>=0.0&&mod(floor(texelFetch(tex4,ivec2(9,row),0).x/exp2(n)),2.0)>0.5; }
// Of a sleeve: the way up its arm, and how far up that a point is.
vec3 armward(int row,vec3 p){ float c=texelFetch(tex4,ivec2(12,row),0).w; vec3 d=vec3(floor(c/65536.0),floor(mod(c,65536.0)/256.0),mod(c,256.0))/127.0-1.0; return vec3(p.x<0.0?-d.x:d.x,d.yz); }
float hem(int row,float n){ if(abs(n-6.0)<0.5) return texelFetch(tex4,ivec2(9,row),0).y<0.5||texelFetch(tex4,ivec2(12,row),0).w<0.5?-1e3:texelFetch(tex4,ivec2(12,row),0).z; float i=n>7.5?n-8.0:n; return i<0.0||i>3.5||texelFetch(tex4,ivec2(9,row),0).y<0.5?-1e3:texelFetch(tex4,ivec2(10,row),0)[int(i)]; }
// Cloth stays behind when its wearer goes, swings on when they stop and flaps in the wind; never into the body. How loose it hangs there is the alpha of the vertex.
vec3 swung(int row,vec3 x,vec3 y,vec3 z){ float t=worn().y; if(t<0.006) return vec3(0.0); mat3 m=transpose(mat3(x,y,z)); vec3 r=vec3(a_pos.x,0.0,a_pos.z); r/=max(length(r),1e-4); vec3 R=m*r, S=m*vec3(r.z,0.0,-r.x); float k=max(length(R),1e-9), w=h_fur.y, e=float(row)*1.7, a=atan(r.x,r.z);
  vec3 q=R*(0.55+0.45*sin(w*2.6+a*2.0+e-a_pos.y*5.0)+0.30*sin(w*6.1-a*5.0+e-a_pos.y*9.0))+S*(0.55*sin(w*1.7+e+a)+0.30*sin(w*4.3+a*3.0-a_pos.y*7.0)); vec3 d=q*h_fur.z+texelFetch(tex4,ivec2(4,row),0).xyz; R/=k; d-=R*min(dot(d,R),0.0)*0.92; return d*t; }
)"
    static constexpr const char* kVertex=GENESIS_HERD_SKIN R"(
uniform highp sampler2D tex5;
out vec4 g_pos; out vec4 g_nrm; out vec4 v_tan; out vec4 g_uv; flat out vec4 v_haze; flat out vec4 v_left; flat out vec4 v_sun; flat out vec4 v_sky; flat out vec4 v_lamp; out vec4 g_col; out vec3 v_rest; out vec4 v_own; out vec4 g_lay; out vec3 v_way; flat out vec4 v_self;
#define v_pos g_pos.xyz
#define v_nrm g_nrm.xyz
#define v_uv g_uv.xyz
#define v_col g_col.rgb
#define v_lay g_lay.xyz
// Dirt of the ground it lives on (src/Grime.h) goes in the fourth numbers: how much dust lies here, how deep in the mire this point stood, the colour of that ground.
void soiled(int row){ vec4 a=texelFetch(tex4,ivec2(13,row),0), b=texelFetch(tex4,ivec2(14,row),0); float h=max(a_pos.y,0.0), n=a_nrm.y; g_pos.w=1.0-exp(-a.x*exp(-h*a.y))*(1.0-a.z*smoothstep(-0.9,0.8,n))*(1.0-b.z*smoothstep(0.1,-0.7,n));
  g_nrm.w=b.x>0.0?b.x*clamp((b.y-h)/max(0.6*b.y,0.01)+0.35*sin(a_pos.x*9.0/aTo.w+b.w*40.0)*sin(a_pos.z*7.0/aTo.w+b.w*90.0),-1.0,1.0):-1.0; g_uv.w=floor(a.w/65536.0)/255.0; g_col.w=floor(mod(a.w,65536.0)/256.0)/255.0; g_lay.w=mod(a.w,256.0)/255.0; }
void main(){
  int row=int(h_misc.x+0.5)+gl_InstanceID; vec4 x,y,z; bones(row,x,y,z); vec4 p=vec4(faced(row,a_pos),1.0); v_pos=vec3(dot(x,p),dot(y,p),dot(z,p)); if(h_misc.y<0.5) v_pos+=swung(row,x.xyz,y.xyz,z.xyz);
  mat3 m=transpose(mat3(x.xyz,y.xyz,z.xyz)); v_nrm=m*a_nrm; v_tan=vec4(m*a_tan.xyz,a_tan.w); v_uv=vec3(a_uv,0.0);
  v_haze.rgb=texelFetch(tex5,ivec2(0,row),0).rgb; vec4 room=texelFetch(tex4,ivec2(2,row),0); v_lamp=vec4(texelFetch(tex4,ivec2(3,row),0).rgb,room.w);      // the lamp of a room stands in the fourth numbers
  v_left=vec4(texelFetch(tex5,ivec2(1,row),0).rgb,room.x); v_sun=vec4(texelFetch(tex5,ivec2(2,row),0).rgb*room.w,room.y); v_sky=vec4(texelFetch(tex5,ivec2(3,row),0).rgb*room.w,room.z);
  vec4 own=texelFetch(tex4,ivec2(1,row),0); v_haze.a=own.a; vec4 skin=texelFetch(tex4,ivec2(8,row),0); vec2 on=worn(); bool bare=false; vec4 dressed=texelFetch(tex4,ivec2(9,row),0); if(h_misc.y>2.5&&h_misc.y<3.5&&dressed.y>0.5){ float a=floor(a_col.a*255.0+0.5); if(a>244.5&&a<250.5) on.x=250.0-a; bare=a>243.5&&a<244.5&&!off(row,5.0); }      // hair of a skin that is worn goes with it, and that of a foot is in the boot
  bool cloth=on.x>=0.0; if(cloth&&dressed.y>0.5){ own.rgb=vec3(1.0); if(on.x<6.5){ int i=on.x>5.5?0:int(on.x+0.5); float c=texelFetch(tex4,ivec2(11+i/4,row),0)[i-i/4*4]; own.rgb=unpacked(c); } } if(skin.w>0.5&&!cloth) own.rgb=h_misc.y>1.5&&h_misc.y<2.5?vec3(1.0):skin.rgb; v_self=vec4(0.0,texelFetch(tex4,ivec2(7,row),0).zw,0.0); if(h_misc.y>0.5||cloth||skin.w<0.5) v_self=vec4(0.0); bool lock=h_misc.y>2.5&&h_misc.y<3.5, combed=h_hide.z>0.5, blade=h_misc.y>0.5&&h_misc.y<1.5; v_col=(lock?a_col.rrr:combed?vec3(1.0):a_col.rgb)*own.rgb*h_color.rgb;
  { vec4 coat=texelFetch(tex4,ivec2(5,row),0); if(cloth) coat=vec4(0.0); float t=lock?a_col.b:0.6, high=0.55+0.45*a_nrm.y; v_uv.z=clamp(max(coat.x*(0.6+0.4*high+0.3*t),coat.z)+coat.y*t*t*high+(lock?coat.w*(1.0-t)*(1.0-t):0.0),0.0,0.95); v_col*=mix(vec3(1.0),1.0/max(own.rgb,vec3(0.05)),v_uv.z); }      // white hair in this place: of age, of winter, faded tips, wool at the roots
  if(lock){ vec4 hung=texelFetch(tex4,ivec2(4,row),0); vec3 out_=m*(a_tan.xyz*2.0-1.0); float t=a_col.b; v_pos+=out_*((a_col.g*2.0-1.0)*a_tan.w*h_fur.x);
    if(t>0.05){ float w=h_fur.y, e=float(row)*1.7, a=dot(a_pos,vec3(2.1,1.3,1.7)); vec3 q=(m*vec3(1.0,0.0,0.4))*(sin(w*1.5+a+e)+0.45*sin(w*3.7+a*2.3+e))+(m*vec3(0.0,0.35,0.0))*sin(w*2.3+a*1.6+e); v_pos+=(q*h_fur.z+hung.xyz)*(t*t*a_col.a); }
    float mud=hung.w*(1.0-0.8*texelFetch(tex5,ivec2(3,row),0).a)*smoothstep(1.35,0.25,a_pos.y/max(h_color.a,1e-3)+0.30*sin(a_pos.z*7.0/max(h_color.a,0.05)+3.0*sin(a_pos.x*9.0/max(h_color.a,0.05))))*(0.35+0.65*t); v_col*=mix(vec3(1.0),vec3(0.52,0.43,0.33),mud); }      // dirt from below, in patches, most at the tips
  v_self.x=texelFetch(tex4,ivec2(0,row),0).w; bool shod=footed()>0.5&&dressed.y>0.5&&!off(row,5.0); if(shod) v_self=vec4(-2.0,-1e3,dressed.y-1.0,dressed.w); else if(cloth&&dressed.y>0.5) v_self=vec4(-1.0,hem(row,on.x),on.x<6.5?dressed.z:0.0,dressed.w); v_rest=a_pos; if(cloth&&abs(on.x-6.0)<0.5&&v_self.y>-1e2) v_rest.y=dot(armward(row,a_pos),a_pos); v_own=vec4(a_nrm,0.0); if(lock){ float up=smoothstep(0.05,0.8,v_nrm.y/max(length(v_nrm),1e-9))*smoothstep(1.3,1.7,a_pos.y/max(h_color.a,1e-3)); v_own.w=texelFetch(tex5,ivec2(3,row),0).a*up; v_tan.w=texelFetch(tex5,ivec2(2,row),0).a; } v_lay=lock?vec3(a_col.gb,a_col.r):blade?a_tan.xyz:combed?a_col.rgb*(255.0/127.0)-1.0:vec3(0.0,-0.45,-0.9); v_way=m*v_lay;
  soiled(row); gl_Position=u_viewProj*vec4(place(v_pos),1.0);
  if(h_misc.y>4.5&&h_misc.y<5.5&&texelFetch(tex4,ivec2(3,row),0).a<0.02) gl_Position=vec4(2.0,2.0,2.0,1.0);      // nothing of a shut mouth shows
  if(off(row,on.x)||bare||(shod&&footed()<1.5)) gl_Position=vec4(2.0,2.0,2.0,1.0);
  if(h_misc.y>3.5&&h_misc.y<4.5){ vec4 q=u_viewProj*vec4(place(v_pos*(1.0-min(0.0022,0.012/(length(v_pos)*h_misc.w)))),1.0); gl_Position.z=q.z/q.w*gl_Position.w; } }      // what shines lies up to a centimetre nearer than it is, less close by: in the light copies the head round it is coarser
)";
    static constexpr const char* kCast=GENESIS_HERD_SKIN R"(
void main(){ int row=int(h_misc.x+0.5)+gl_InstanceID; float fade=texelFetch(tex4,ivec2(1,row),0).a; if((fade>0.0 ? fade<0.5 : fade<=-0.5)||texelFetch(tex4,ivec2(2,row),0).w<0.0599){      // who is deep in a room throws no shadow of the sun
    gl_Position=vec4(2.0,2.0,2.0,1.0); return; }
  float n=worn().x; if(off(row,n)||(footed()>0.5&&footed()<1.5&&texelFetch(tex4,ivec2(9,row),0).y>0.5&&!off(row,5.0))){ gl_Position=vec4(2.0,2.0,2.0,1.0); return; } vec4 x,y,z; bones(row,x,y,z); vec4 p=vec4(faced(row,a_pos),1.0); float least=hem(row,n); if(abs(n-6.0)<0.5){ if(least>-1e2){ vec3 up=armward(row,a_pos); p.xyz+=up*max(least-dot(up,a_pos),0.0); } } else p.y=max(p.y,least); vec3 at=vec3(dot(x,p),dot(y,p),dot(z,p)); if(h_misc.y<0.5) at+=swung(row,x.xyz,y.xyz,z.xyz); gl_Position=h_clip*vec4(at,1.0); }
)";
#undef GENESIS_HERD_SKIN
    static constexpr const char* kFragment=R"(
uniform mediump sampler2D tex1; uniform mediump sampler2D tex2; uniform mediump sampler2D tex3;
in vec4 g_pos; in vec4 g_nrm; in vec4 v_tan; in vec4 g_uv; flat in vec4 v_haze; flat in vec4 v_left; flat in vec4 v_sun; flat in vec4 v_sky; flat in vec4 v_lamp; in vec4 g_col; in vec3 v_rest; in vec4 v_own; in vec4 g_lay; in vec3 v_way; flat in vec4 v_self;
#define v_pos g_pos.xyz
#define v_nrm g_nrm.xyz
#define v_uv g_uv.xyz
#define v_col g_col.rgb
#define v_lay g_lay.xyz
#define v_wink v_self.x
#define v_up vec3(0.0,1.0,0.0)
#define v_side v_own.y
const vec3 kWhite=vec3(0.66,0.635,0.58);      // a hair without pigment
#define v_fade v_haze.a
layout(location=0) out vec4 o_color;
// Cloth that somebody has worn for long (v_self: -1, where its hem ends, how worn, how dirty): the edge of what is cut off or tucked up, frayed; patches; dirt from below.
float edgeOf(vec3 q){ float a=atan(q.x,q.z); return v_self.y+0.0035*h_head.y*(sin(a*7.0+v_self.w*40.0)+0.6*sin(a*17.0+1.3))*(0.6+2.4*v_self.z); }
void aged(inout vec3 base,inout float rough,float px){ float tall=max(h_head.y+h_head.w,0.05), side=atan(v_rest.x,v_rest.z), n=sin(side*3.0+v_rest.y/tall*19.0)*sin(side*7.0-v_rest.y/tall*31.0+1.7);
  if(v_self.z>0.02&&px<0.012*tall){ vec2 g=vec2(side*1.9099,v_rest.y/tall*13.0), c=floor(g), f=g-c; vec4 h=fract(sin(vec4(dot(c,vec2(127.1,311.7)),dot(c,vec2(269.5,183.3)),dot(c,vec2(419.2,371.9)),dot(c,vec2(71.7,97.3)))+v_self.w*61.0)*43758.5453); vec2 d=abs(f-vec2(0.35)-0.3*h.yz)-vec2(0.17,0.20)-0.10*h.wy; float in_=max(d.x,d.y), w=max(px/tall*13.0,0.01);
    if(h.x<v_self.z*0.62){ float on=1.0-smoothstep(-w,w,in_); base=mix(base,mix(base,vec3(dot(base,vec3(0.3,0.6,0.1))),0.5)*(0.62+0.95*h.w),on); base*=1.0-0.45*(1.0-smoothstep(w*0.5,w*1.5+0.02,abs(in_+0.02))); rough=mix(rough,0.92,on); } }
  float mud=v_self.w*(1.0-smoothstep(0.05,0.46,v_rest.y/tall+0.07*n)); base=mix(base,base*vec3(0.42,0.35,0.27)+vec3(0.030,0.021,0.013),0.85*mud); if(v_self.y>-1e2) base*=0.72+0.28*smoothstep(0.0,0.012*tall,v_rest.y-edgeOf(v_rest)); }
// What is one's own on the skin: spots that the colour of the people does not tell of, and scars, a line each, paler and smoother than what is round it. In the measure of the body at rest.
void lived(inout vec3 base,inout float rough,float px){ float tall=max(h_head.y+h_head.w,0.05), seed=fract(v_self.y); vec3 q=v_rest/tall;
  float k=seed*61.0, n=sin(dot(q,vec3(31.0,17.0,9.0))+k+2.0*sin(dot(q,vec3(-9.0,23.0,27.0))+k*1.7))*sin(dot(q,vec3(-13.0,29.0,19.0))+k*2.3+1.6*sin(dot(q,vec3(21.0,-7.0,33.0))+k*0.6)); base*=exp(-v_self.z*1.8*smoothstep(0.15,0.75,n)); base*=1.0+v_self.z*0.8*smoothstep(-0.2,-0.8,n);
  int count=int(v_self.y); if(count<1||px>0.004*tall) return; float a=atan(q.x,q.z), r=length(q.xz);
  for(int i=0;i<count&&i<6;i++){ vec4 h=fract(sin(vec4(1.0,2.0,3.0,4.0)*(seed*97.0+float(i)*13.7)+vec4(0.3,1.1,2.9,4.7))*vec4(4375.85,7531.21,2917.73,9173.37)); float turn=a-6.2831853*h.x; turn-=6.2831853*floor(turn/6.2831853+0.5); vec2 d=vec2(turn*r,q.y-mix(0.38,0.97,h.y)); if(abs(turn)>1.2) continue;
    float way=3.14159*h.z, c=cos(way), s=sin(way), half_=mix(0.010,0.030,h.w); d=vec2(c*d.x+s*d.y,c*d.y-s*d.x); d.y+=d.x*d.x*9.0*(h.x-0.5); float wide=0.0016*sqrt(max(1.0-d.x*d.x/(half_*half_),0.0)), soft=max(px/tall,0.0005), on=(1.0-smoothstep(wide,wide+soft,abs(d.y)))*step(abs(d.x),half_); base=mix(base,base*vec3(1.30,1.12,1.06)+vec3(0.045,0.030,0.028),on*0.75); rough=mix(rough,0.36,on*0.6); } }
float blots(vec3 q){ vec3 c=floor(q), f=q-c; f=f*f*(3.0-2.0*f); ivec3 i=ivec3(c); vec4 a=vec4(hideDice(i).x,hideDice(i+ivec3(1,0,0)).x,hideDice(i+ivec3(0,1,0)).x,hideDice(i+ivec3(1,1,0)).x), b=vec4(hideDice(i+ivec3(0,0,1)).x,hideDice(i+ivec3(1,0,1)).x,hideDice(i+ivec3(0,1,1)).x,hideDice(i+ivec3(1,1,1)).x); a=mix(a,b,f.z); a.xy=mix(a.xy,a.zw,f.y); return mix(a.x,a.y,f.x); }
// Dust fills the hollows of a hide and the ends of its hair; mud is a crust with an edge, darker while it is damp, cracked and pale once dry.
void grimed(inout vec3 base,inout float rough,inout float ao,inout float film,float px,float tip){ float tall=aTo.w; vec3 q=v_rest/tall, soil=vec3(g_uv.w,g_col.w,g_lay.w); soil*=soil;
  float n=blots(q*4.5), m=px<0.05*tall?blots(q*23.0+5.0):0.5; n=0.82*n+0.18*m;
  float dust=clamp((g_pos.w*(0.62+0.5*(1.0-ao)+0.4*(tip-0.5))+(n-0.5)*0.55*g_pos.w)*(1.0-0.85*film),0.0,0.92);      // a skin that is never dry washes itself
  base=mix(base,soil*(0.92+0.16*n),dust); rough=mix(rough,0.95,dust); film*=1.0-dust;
  float fine=px<0.02*tall?0.5+0.5*sin(dot(q,vec3(83.0,61.0,97.0))+3.0*n)*sin(dot(q,vec3(-71.0,103.0,57.0))+4.0*n):0.5, mud=smoothstep(0.02,0.30,g_nrm.w+0.35*(n-0.5)+0.25*(fine-0.5)+0.2*(tip-0.5)); if(mud>0.0){ base=mix(base,soil*mix(0.50,0.74,fine*n+0.3),mud*0.94); rough=mix(rough,0.90,mud); film*=1.0-mud; ao*=1.0-0.25*mud*(1.0-fine); } }
void main(){
  if(abs(v_fade)<0.999){ float grain=fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(0.06711056,0.00583715)))); if(v_fade>0.0 ? grain>=v_fade : grain<-v_fade) discard; }
  if(v_self.x<-0.5&&v_self.y>-1e2&&v_rest.y<edgeOf(v_rest)) discard;      // above the hem of whoever has it shorter
  vec3 N=normalize(v_nrm), V=-normalize(v_pos), L=aTo.xyz, base=v_col; int look=int(h_misc.y+0.5);
  if(look==4){ o_color=vec4(rtsEncodeScene(v_col*(1.3+1.9*max(1.0-v_lamp.w,smoothstep(0.06,-0.06,dot(v_up,L))))*v_left.rgb+v_haze.rgb),1.0); return; }      // a light of its own, seen by day too
  if(look==5 ? dot(N,V)<0.0 : !gl_FrontFacing && look!=3) N=-N; vec3 flatN=N; float ao=1.0, rough=h_misc.z, own=0.0, film=0.0, flesh=0.0, thin=0.0, px=max(length(dFdx(v_rest)),length(dFdy(v_rest)))*0.75; vec2 over=fwidth(v_lay.xy); vec3 dx=dFdx(v_pos), dy=dFdy(v_pos); vec2 dl=vec2(dFdx(v_lay.x),dFdy(v_lay.x));
  bool live=look==2&&v_uv.x>2.0;      // an eye of CreatureEye.h: its place on the ball lies in the coordinates of the picture, with the pupil and the colour of the lids packed over it
  if(live){ float kind=floor((v_uv.x+2.0)*0.25), lid=floor((v_uv.y+2.0)*0.25); vec2 q=v_uv.xy-4.0*vec2(kind,lid), qx=dFdx(q), qy=dFdy(q); vec3 S=normalize(v_tan.xyz), M=N-S*dot(N,S), p=vec3(q,sqrt(max(1.0-dot(q,q),1e-4))), F=normalize(M*p.z+cross(S,M)*q.y), U=cross(F,S); mat3 eye=mat3(S,U,F);
    EyeDot e=eyeAt(p,V*eye,L*eye,v_col,kind-1.0,max(length(qx),length(qy))); float shut=smoothstep(0.03,-0.03,min(mix(0.95,-0.12,v_wink)-q.y,q.y-mix(-0.95,-0.12,v_wink)))*step(0.01,v_wink); vec3 hide=vec3(floor(lid/64.0),floor(mod(lid,64.0)/8.0),mod(lid,8.0))/7.0;
    base=mix(e.color,hide*hide*0.8,shut); N=normalize(mix(eye*e.normal,flatN,shut)); ao=mix(e.open,0.8,shut); rough=mix(e.rough,0.5,shut); }
  bool wet=look==5&&v_uv.x<2.5; if(look==5){ float a=v_uv.y, what=v_uv.x; vec3 q=v_rest*(1.0/max(h_hide.y,1e-4));      // the inside of a mouth: flesh under spittle, the enamel of teeth
    if(what<0.75||(what>1.5&&what<2.5)){ float k=1.0-smoothstep(0.15,0.7,px/max(h_hide.y,1e-4)); vec2 m=fleshIn(base,q,a,what); vec3 e=vec3(dFdx(m.x),dFdy(m.x),0.0)*h_hide.y*k; vec3 r1=cross(dy,N), r2=cross(N,dx); float det=dot(dx,r1); N=normalize(abs(det)*N-sign(det)*(e.x*r1+e.y*r2)/max(h_misc.w,1e-9)); rough=m.y; ao=what>0.5&&what<1.0?0.8:mix(0.35,1.0,smoothstep(-0.30,0.45,a)); }
    else if(what<1.5){ rough=0.24; ao=0.55+0.45*smoothstep(0.0,0.5,a); base*=(0.82+0.30*eyeNoise(vec2((q.x+q.z)*5.0,a*2.0)))*mix(vec3(0.62,0.46,0.30),vec3(1.0),smoothstep(0.02,0.40,a+0.25*eyeNoise(q.xz*2.0)-0.1)); } else rough=0.45; }
  if(look==0||look==6){
    vec3 t=v_tan.xyz-N*dot(v_tan.xyz,N); if(dot(t,t)>1e-9){ t=normalize(t); vec3 b=cross(N,t)*v_tan.w, q=texture(tex2,v_uv.xy).xyz*2.0-1.0; N=normalize(t*q.x+b*q.y+N*max(q.z,0.1)); }
    vec3 c=texture(tex1,v_uv.xy).rgb, o=texture(tex3,v_uv.xy).rgb; base*=mix(pow(c,vec3(2.2)),kWhite,v_uv.z); ao=o.r; rough=clamp(o.g,0.3,1.0); own=o.b; if(v_self.x<-1.5){ float g=dot(base,vec3(0.3,0.6,0.1)), c=v_self.z; vec3 q=vec3(floor(c/65536.0),floor(mod(c,65536.0)/256.0),mod(c,256.0))/255.0; base=q*q*4.0*(0.5+0.35*smoothstep(0.02,0.5,g)); if(v_rest.y<0.0085*h_head.y) base*=0.4; rough=0.46; } else if(v_self.x<-0.5) aged(base,rough,px); else if(v_self.y>0.0) lived(base,rough,px); film=1.0-smoothstep(0.24,0.34,o.g);      // smoother than any dry hide: water lies on it
    int kind=int(h_hide.x+0.5); float size=h_hide.y; if(kind==1 && o.g<0.77){ kind=2; size*=8.0; } if(kind==4 && o.g<0.645){ kind=2; size*=0.09; } if(o.g<h_hide.w) kind=0;      // a nose between the hair, bare legs of a bird: leather; a tusk, a claw: smooth
    if(kind>0 && px<(kind==1?size*8.0:size*0.4)){ vec3 n=normalize(v_own.xyz), t0=v_lay-n*dot(v_lay,n), w0=v_way-flatN*dot(v_way,flatN); if(dot(t0,t0)>1e-6 && dot(w0,w0)>1e-9){ t0=normalize(t0); w0=normalize(w0); vec3 w1=cross(flatN,w0);
      Hide h=hideAt(kind,size,v_rest,n,t0,vec3(dot(V,w0),dot(V,w1),dot(V,flatN)),px); h.slope*=mix(0.6,1.0,smoothstep(0.30,0.60,o.g)); base*=h.tone; ao*=h.open; N=normalize(N-w0*h.slope.x-w1*h.slope.y); rough=clamp(rough+h.rough,0.3,1.0); } }
    if(look==0&&kind==2&&h_hide.z>0.5){ flesh=1.0; thin=clamp((1.0-length(v_lay))*2.0-0.03,0.0,1.0); } }      // bare skin: light goes into it and comes out beside, and through where it is thin
  else if(look==3){ base*=mix(pow(texture(tex1,v_uv.xy).rgb,vec3(2.2)),kWhite,v_uv.z); ao=texture(tex3,v_uv.xy).r; }      // a lock of fur has the colour of the hide at its root
  if(look==3?over.x<0.27:look==1&&h_hide.x>0.5&&v_lay.z>0.001&&over.x<0.13){ float n=look==3?h_hide.y:max(3.0,v_lay.z/h_hide.y); vec2 h=hideLock(v_lay.xy*vec2(2.0,1.0)-vec2(1.0,0.0),fract(sin(look==3?dot(v_uv.xy,vec2(127.1,311.7)):floor(v_lay.z*4e6)*0.7)*437.585),n,over.x*n); if(h.x<0.0) discard; if(look==3) h.x*=mix(1.0,inversesqrt(max(v_lay.z,0.2)),1.0-smoothstep(0.02,0.12,over.x)); base*=h.x; vec3 side=cross(dy,N)*dl.x+cross(N,dx)*dl.y; if(dot(side,side)>0.0) N=normalize(N+normalize(side)*h.y); }
  if((g_pos.w>0.01||g_nrm.w>-0.5)&&(look<2||look==3)) grimed(base,rough,ao,film,px,look==3?v_lay.y:0.5);
  // A lock is a bundle of hairs: which way they run, rain that sticks them together, snow and rime that stay on their upper side.
  float lies=0.0; vec3 hairs=vec3(0.0); if(look==3){ hairs=cross(dy,N)*dFdx(v_lay.y)+cross(N,dx)*dFdy(v_lay.y); lies=dot(hairs,hairs); hairs=lies>0.0?hairs*inversesqrt(lies):vec3(0.0); lies=lies>0.0?1.0:0.0; float wet=v_tan.w; base*=1.0-0.45*wet; rough=mix(rough,0.42,wet);
    float dice=fract(sin(dot(v_uv.xy,vec2(269.5,183.3)))*437.585), white=clamp(v_own.w*(1.0-0.6*wet)*(0.5+0.9*dice)*(0.35+0.9*v_lay.y),0.0,0.85); base=mix(base,vec3(0.78,0.81,0.85),white); ao*=mix(1.0,mix(0.52,1.0,smoothstep(0.0,0.8,v_lay.y)),step(1e-4,h_fur.w)); }
  float nl=dot(N,L), nv=max(dot(N,V),0.03), shade=sunShade(v_pos+L*((h_fur.w*0.34+thin*0.02)/h_misc.w),flatN);      // the broad locks under a hanging coat throw its shadow on the ground, not on itself
  // A coat scatters light a little past the edge of the shadow and glows along its outline.
  float soft=live?0.25:wet?0.35:look==2?0.0:mix(0.12,0.30,film), lit=max((nl+soft)/(1.0+soft),0.0)*smoothstep(-0.25,0.1,dot(flatN,L)); lit*=lit>0.0?1.0/(1.0+soft):0.0;
  float along=dot(hairs,L), round_=sqrt(max(1.0-along*along,0.0)); if(lies>0.0) lit=mix(lit,round_*smoothstep(-0.35,0.55,dot(flatN,L)),0.45);
  // In flesh light goes farther the less of it is taken up, so each colour runs past the edge of the shadow by its own share of the skin's colour, whatever pigment or blood makes that.
  vec3 lit3=vec3(lit); if(flesh>0.0){ vec3 far=base/max(max(base.r,base.g),max(base.b,1e-3)); far=far*far*0.32+0.03; float nl2=mix(nl,dot(flatN,L),0.35); lit3=max((vec3(nl2)+far)/(1.0+far),vec3(0.0))/(1.0+far); lit3+=far*thin*(max(-dot(flatN,L),0.0)*1.6+1.5*pow(max(-dot(V,L),0.0),4.0)); }
  vec3 H=normalize(V+L); float nh=max(dot(N,H),0.0), a=rough*rough, a2=a*a, d=nh*nh*(a2-1.0)+1.0, l=max(nl,0.0), f0=look==2||wet?0.03:0.02, f=f0+(1.0-f0)*pow(1.0-max(dot(H,V),0.0),5.0);
  float spec=f*a2/(d*d*4.0*max(l*nv+0.5*a*(l+nv),1e-3))*l;
  float through=0.0; if(lies>0.0){ vec3 h1=normalize(hairs+flatN*0.10); float s=dot(h1,H), t=dot(hairs,H); float gloss=mix(26.0,90.0,v_tan.w), edge_=smoothstep(-0.2,0.4,dot(flatN,L)); spec=(0.035+0.10*v_tan.w)*pow(max(1.0-s*s,0.0),gloss)*edge_*0.5+0.02*pow(max(1.0-t*t,0.0),9.0)*edge_*0.5;
    through=pow(max(0.25-0.75*dot(V,L),0.0),2.0)*smoothstep(0.15,0.9,v_lay.y)*pow(1.0-abs(dot(flatN,V)),1.5)*(1.0-0.5*v_tan.w)*2.4; }      // against the sun the ends of the hair light up
  float up=dot(N,v_up)*0.5+0.5, edge=pow(1.0-nv,4.0)*(look==2?0.0:0.10);
  vec3 bounce=h_bounce.rgb*(v_sun.rgb*h_bounce.w*0.75+v_sky.rgb), round=mix(bounce,v_sky.rgb,smoothstep(0.0,1.0,up))*ao;
  if(wet) round=mix(round,dot(round,vec3(0.3,0.5,0.2))*(v_uv.x>0.5&&v_uv.x<1.5?vec3(1.35,0.95,0.80):vec3(1.75,0.88,0.76)),0.92);      // in a mouth what the sky sends comes back from flesh, not from the sky
  vec3 R=reflect(-V,N), mirror=mix(bounce,v_sky.rgb,smoothstep(-0.2,0.3,R.y))*(f0+(max(1.0-rough,f0)-f0)*pow(1.0-nv,5.0))*mix(1.0,0.5,rough)*ao*(wet?0.5:1.0);
  if(live) mirror=mix(bounce*0.6,v_sky.rgb*(1.0+1.2*smoothstep(0.1,0.9,R.y)),smoothstep(-0.04,0.08,R.y))*(0.035+0.75*pow(1.0-nv,5.0))*3.14159*ao*(1.0-0.7*smoothstep(0.3,0.5,rough));      // the wet film shows the sky and the edge of the ground sharply
  vec3 c=base*(v_sun.rgb*lit3*shade*mix(1.0,ao,0.4)+round)+edge*(v_sky.rgb+v_sun.rgb*0.3*shade)*sqrt(max(base,vec3(0.0)))+v_sun.rgb*(spec*shade+through*sqrt(max(base,vec3(0.0)))*shade)+mirror;
  // A film of water over a skin: the sun small and sharp in it, the sky and the edge of the ground; what goes into the thin hide comes out past the edge of the shadow, bluer than it went in.
  if(film>0.0){ float g2=0.0144, e2=nh*nh*(g2-1.0)+1.0, f1=0.03+0.97*pow(1.0-max(dot(H,V),0.0),5.0), f2=0.03+0.62*pow(1.0-nv,5.0); c+=film*(v_sun.rgb*shade*l*f1*g2/(e2*e2*4.0*max(l*nv+0.06*(l+nv),1e-3))*0.55+mix(bounce*0.5,v_sky.rgb*(1.0+1.1*smoothstep(0.1,0.9,R.y)),smoothstep(-0.05,0.10,R.y))*f2*3.14159*ao*0.55+sqrt(max(base,vec3(0.0)))*vec3(0.035,0.040,0.085)*v_sun.rgb*(smoothstep(-0.45,0.15,nl)-smoothstep(0.15,0.75,nl))); }
  // What glows of itself on a body: the blue of the third picture says how much, its own colour whether it is nearer to the sea's blue or to the green of fungi.
  if(aLife.x>0.0 && look==0){ float dark=aLife.x*(1.0-smoothstep(-0.16,0.05,dot(v_up,L))*aLife.y)*(1.0-aLife.w); c+=dark*(lifeTone(clamp(0.42+1.6*(base.g-base.b)/max(base.g+base.b,1e-3),0.0,1.0))*own*own*(2.6+0.4*sin(aLife.z*0.7+v_side))+base*vec3(0.05,0.35,0.42)*0.8*ao); }
  if(aLife.x<=0.0 && look==0 && own>0.0){ float dusk=1.0-smoothstep(-0.10,0.16,dot(v_up,L)); c+=base*vec3(1.25,0.95,0.55)*own*own*dusk*(3.2+0.25*sin(v_pos.x*3.0)); }      // lamps and windows of a village
  if(v_lamp.r+v_lamp.g+v_lamp.b>0.0){ vec3 to=(vec3(v_left.w,v_sun.w,v_sky.w)-v_pos)*h_misc.w; float far=dot(to,to); to*=inversesqrt(max(far,1e-6)); c+=base*v_lamp.rgb*(max(dot(N,to)*0.88+0.12,0.0)*mix(1.0,ao,0.4)/max(far,0.25)+0.055*ao); float wetly=1.0-smoothstep(0.12,0.55,rough); if(wetly>0.0) c+=v_lamp.rgb*wetly*ao*0.9*pow(max(dot(N,normalize(to+V)),0.0),mix(24.0,160.0,wetly))/max(far,0.25); }      // the lamp of a room, and what its walls give back
  if(aTorch.x>0.0) c+=base*torchOn(v_pos,N,flatN,h_misc.w)*ao;
  if(look==6){      // a wing: the sun comes through it, and its two faces lie so near each other that they colour what they mirror
    vec3 film=0.78+0.22*cos(6.2831853*(nv*1.7+own*1.3+dot(v_rest,vec3(1.1,2.3,0.7))/max(h_color.a,0.3)+vec3(0.0,0.33,0.67))); c+=base*v_sun.rgb*max(-nl,0.0)*0.8*shade;
    c=c*own+film*(v_sun.rgb*spec*shade*1.2+mirror*2.0+v_sky.rgb*pow(1.0-nv,3.0)*0.5)*(1.0-own); o_color=vec4(rtsEncodeScene(c*v_left.rgb+v_haze.rgb*own),own); return; }
  o_color=vec4(rtsEncodeScene(c*v_left.rgb+v_haze.rgb),1.0);
}
)";
    // Four texels for every animal: haze before it, what the air leaves, light of the sun and how wet it is, light of the sky and how white with snow.
    static constexpr const char* kLight=R"(
in vec2 vUv; layout(location=0) out vec4 o; layout(std140) uniform U0 { vec4 l_unit; };
void main(){ ivec2 q=ivec2(gl_FragCoord.xy); vec3 p=texelFetch(BONES,ivec2(0,q.y),0).xyz*l_unit.x, up=normalize(p+aEye.xyz), L, T; float r=length(p+aEye.xyz), mu=dot(up,aTo.xyz);
  if(q.x<2){ airThrough(normalize(p),length(p),L,T); o=vec4(q.x==0?L:T,1.0); }
  else { vec2 open=cloudOpen(p); vec3 sun=airSunAt(max(r,aSize.x),mu)*smoothstep(-0.02,0.05,mu);      // half of what comes scattered from the clouds has no direction: it reaches into the shade of a crown, see cloudLit()
    if(q.x==2) o=vec4(sun*(open.x+open.y*0.5)*0.31830989,aFall.y);
    // The sky's light is the blue of the clear air alone; clouds and the ground around give back light of no colour, most of all under a cloud and a low star, or pale legs come out blue.
    else { vec3 s=airSky(mu); float shut=max(1.0-open.x,0.6*(1.0-smoothstep(0.05,0.35,mu))); o=vec4((mix(s,vec3(dot(s,vec3(0.2126,0.7152,0.0722))),0.35+0.4*clamp(shut,0.0,1.0))+sun*open.y*0.5*max(mu,0.0))*0.31830989,clamp(max(aFall.z,aSeason.x*0.45),0.0,1.0)); } } }
)";
    Air air_; std::function<void()> sunFrame_; std::string shade_, vs_, fs_, cast_, error_; std::function<bool(int,Vec,double&)> height_; std::function<bool(Vec,double&,Vec*)> drawn_;
    bool shaggy_=false, shags_=false; float thrift_=1;      // shag(); what part of the locks is drawn
    std::vector<std::unique_ptr<Kind>> kinds_; std::vector<Beast> all_; int body_=-1; double radius_=1; std::uint32_t rows_=0; bool settling_=false; float least_=kFaint;
    std::unordered_map<std::uint32_t,Place> places_; Pose now_, then_; std::vector<mat4> world_; std::vector<float> rowsData_;
    std::deque<Job> jobs_; std::vector<std::uint8_t> square_;
    gfx::TextureHandle bones_, light_; Program lightDraw_; gfx::ShaderHandle skinShader_, castShader_; gfx::PipelineHandle skinPipe_, hairPipe_, castPipe_, furPipe_, wingPipe_; gfx::BufferHandle furIb_, longIb_;
};

} // namespace genesis::world

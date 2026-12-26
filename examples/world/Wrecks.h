#pragma once
// Places of known disasters and what is left of them on the sea floor: a layer of the world viewer. The data and the models are those
// of examples/places (docs/places.md), one set for the site and for this scene.
//
//   places    add() reads earth.json. marks() says where they stand in the picture; the page draws them and the cards
//   depths    deeps() are the measured ones: Seabed::deeps() lays the bed there, not where a map of two kilometres has it
//   wrecks    hulls in true size at their place, depth and heading. They go into the sheet of the ground, so the sea treats them as a part
//             of its bed: water in front of them, daylight from above, the lamp of Undersea.h
//   finish    rust, paint, planks, mud and growth are painted by the shader from the place on the hull; a model has no pictures
//
//   grown     rusticles, fallen flakes and clods: a hull only says where each stands, the shapes are one set for all (wreck/rusticles.bin).
//             Every one is drawn as finely as it is near, so what one swims up to is round and porous and the file of a hull stays small
//
//   twins     every model has a light one of some hundreds of kilobytes (tools/places/light.py). It is asked for first and shown until the
//             whole one is there; the whole one is asked for near the eye only and given back when the eye has long gone away
//
//   wrecks.askModel=[](const std::string& name, bool whole) {...};      later  wrecks.model(dev, name, whole, bytes, size);
//
// Add it before the sea. Water thin enough to see a whole ship is Sea::thin().
#include "../../tools/macro/EngineGlsl.h"
#include "../planet/Json.h"
#include "../planet/Seabed.h"
#include "CloudAir.h"
#include "Ice.h"
#include "Lamp.h"
#include "Mud.h"
#include "Volume.h"
#include "Sea.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace genesis::world {

class Wrecks final : public Layer {
public:
    struct Hooks {
        /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h, textures from slot 0) and
        /// float wreckShade(vec3 place, vec3 normal): 1 in the sun. bind() sets its textures and blocks; U0 is ours.
        std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind;
    };
    struct Part { std::string model; Vec up, side, bow; double eye[3]{}, look[3]{}, near=0, rust=1, growth=1; };      // axes: port, up, bow in the body's
    struct Place { std::string id, name, kind; Vec at; double depth=0; int rank=0; std::vector<Part> parts; };

    explicit Wrecks(Hooks h) : h_(std::move(h)) {}
    std::function<void(const std::string&, bool)> askModel; std::function<void()> gone;       // gone: hulls and surfaces are given back, the page has to bring them anew
    const char* name() const override { return "wrecks"; }
    const std::string& error() const { return error_; }
    /// The host wants the normal of the ground in groundMarks while under water (Undersea::normals).
    void normals(bool on) { normals_=on; }
    /// Metres the water lets one see; hulls farther than that are not drawn.
    void sight(double metres) { sight_=metres; }

    /// The file of examples/places of one body; level: of its sea over the radius.
    void add(int body, double radius, double level, std::string_view text) {
        const planet::Json j(text);
        body_=body; bed_=radius+level; places_.clear();
        for (int i=0;;++i) {
            const std::string p="places."+std::to_string(i)+".";
            if (!j.has(p+"id")) break;
            Place q; q.id=j.word(p+"id"); q.name=j.word(p+"name"); q.kind=j.word(p+"kind"); q.rank=int(j.number(p+"rank")); q.depth=j.number(p+"depthM");
            const double lat=j.number(p+"at.lat"), lon=j.number(p+"at.lon"); q.at=planet::direction(lat,lon);
            for (int k=0;;++k) {
                const std::string s=p+"parts."+std::to_string(k)+".";
                if (!j.has(s+"heading")) break;
                Part a; a.model=j.word(s+"model"); if (a.model.empty()) continue;           // another layer draws that one
                a.up=planet::direction(j.number(s+"lat",lat),j.number(s+"lon",lon));
                const Vec east=planet::normalize(std::fabs(a.up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},a.up)), north=planet::cross(a.up,east);
                const double h=j.number(s+"heading")*planet::kPi/180;
                a.bow=north*std::cos(h)+east*std::sin(h); a.side=planet::cross(a.up,a.bow);
                a.rust=j.number(s+"rust",1);                                                // how far rust has come, 1 as on the Titanic
                a.growth=j.number(s+"growth",1);                                            // how much the sea has settled on it, 1 after decades
                for (int c=0;c<3;++c) { a.eye[c]=j.number(s+"eye."+std::to_string(c)); a.look[c]=j.number(s+"look."+std::to_string(c)); }
                a.near=j.number(s+"near");                                                  // light.py: so much of the way from eye to look and the lamp reaches it
                q.parts.push_back(std::move(a));
            }
            places_.push_back(std::move(q));
        }
    }
    int body() const { return body_; }      // -1: no file yet
    const std::vector<Place>& places() const { return places_; }
    std::vector<planet::Seabed::Deep> deeps() const {
        std::vector<planet::Seabed::Deep> d; for (const auto& p:places_) if (!p.parts.empty()) d.push_back({p.at,p.depth}); return d;
    }
    /// Where a diver looks at a part from, metres from the body's centre. False when there is nothing to dive to.
    /// `dark`: with nothing but the searchlight one comes nearer along the line of sight, as far as the file says; the model need not be there yet.
    bool view(const std::string& id, int part, Vec& eye, Vec& look, bool dark=false) {
        const Part* found=find(id,part); if (!found) return false;
        const Part& a=*found; Vec o; for (const auto& p:places_) if (p.id==id) o=a.up*(bed_-p.depth);
        eye=o+a.side*a.eye[0]+a.up*a.eye[1]+a.bow*a.eye[2]; look=o+a.side*a.look[0]+a.up*a.look[1]+a.bow*a.look[2];
        if (dark) eye=eye+(look-eye)*a.near;
        chosen_=a.model; ask(chosen_,false); return true;
    }
    /// How far the loading of a part is: -1 lost, 0 on its way, 1 the light twin stands there, 2 the whole model.
    int state(const std::string& id, int part) const {
        const Part* a=find(id,part); if (!a) return -1;
        const auto l=hulls_.find(a->model), w=whole_.find(a->model);
        if (w!=whole_.end() && w->second.state==Hull::Ready) return 2;
        if (l!=hulls_.end() && l->second.state==Hull::Ready) return 1;
        return l!=hulls_.end() && l->second.state==Hull::Lost && w!=whole_.end() && w->second.state==Hull::Lost ? -1 : 0;
    }
    /// Once more after a failure.
    void again(const std::string& id, int part) {
        const Part* a=find(id,part); if (!a) return;
        for (auto* all:{&hulls_,&whole_}) if (const auto h=all->find(a->model); h!=all->end() && h->second.state==Hull::Lost) all->erase(h);
        ask(a->model,false);
    }
    /// The highest point of the hulls round a place over the bed there, metres; 0 where nothing stands. For a way that leads over them.
    double top(int body, Vec d, double round) const {
        double best=0; if (body!=body_) return best;
        for (const auto& p:places_) for (const auto& a:p.parts) {
            const auto h=hulls_.find(a.model); if (h==hulls_.end() || h->second.state!=Hull::Ready) continue;
            const Vec r=(d-a.up)*(bed_-p.depth); const double x=planet::dot(r,a.side), z=planet::dot(r,a.bow), far=h->second.radius+round; if (x*x+z*z>far*far) continue;
            for (const auto& q:h->second.skin) if ((q[0]-x)*(q[0]-x)+(q[2]-z)*(q[2]-z)<round*round) best=std::max(best,double(q[1]));
        }
        return best;
    }
    /// Places in the picture: x and y in shares of it from the upper left corner, metres to them. Those behind the body are left out.
    struct Mark { int place; float x, y; double distance; };
    std::vector<Mark> marks(const Frame& f) const {
        std::vector<Mark> o; if (f.body!=body_) return o;
        const auto view=f.camera.view(); const double t=std::tan(double(f.camera.fovY)*.5), wide=double(f.width)/f.height, R=bed_*.9985;
        for (std::size_t i=0;i<places_.size();++i) {
            const Vec at=places_[i].at*bed_, to=at-f.eye; const double d=planet::length(to); const Vec u=to*(1/std::max(d,1e-9));
            const double b=planet::dot(f.eye,u), q=b*b-(planet::dot(f.eye,f.eye)-R*R);
            if (q>0 && -b-std::sqrt(q)>0 && -b-std::sqrt(q)<d*.9999) continue;
            const auto c=view.transformPoint(f.toSceneAxis(u)); if (c.z>=-1e-4f) continue;
            const float x=float(.5+.5*(c.x/(-c.z*t*wide)+f.camera.lensShift.x)), y=float(.5-.5*(c.y/(-c.z*t)+f.camera.lensShift.y));
            if (x>=0 && x<=1 && y>=0 && y<=1) o.push_back({int(i),x,y,d});
        }
        return o;
    }

    /// A model came: a GLB of tools/places, or its light twin. False when it is broken.
    bool model(gfx::Device& dev, const std::string& name, bool whole, const std::uint8_t* bytes, std::size_t size) {
        Hull h; std::vector<Point> points; std::vector<std::uint32_t> index; auto& all=whole ? whole_ : hulls_;
        h.state=read(bytes,size,points,index,h) ? Hull::Ready : Hull::Lost;
        // What the lamps, the swimmer and the way over it need to know of a hull is taken from the light one: it is always there, and quickly read.
        const auto light=hulls_.find(name); const bool base=!whole || light==hulls_.end() || light->second.state!=Hull::Ready;
        if (h.state==Hull::Ready && base) thin(points,index,h); if (!base) h.skin.clear();
        if (h.state==Hull::Ready) {
            gfx::BufferDesc b; b.size=points.size()*sizeof(Point); b.data=points.data(); b.label="wreck"; h.points=dev.createBuffer(b);
            b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); h.index=dev.createBuffer(b); h.count=std::uint32_t(index.size());
        }
        held_=std::max(now_,1e-3); shown_.clear(); free(dev,all[name]); auto& to=all[name]; to=std::move(h);
        if (to.state!=Hull::Ready && !whole) ask(name,true);          // no twin: the whole one at once
        return to.state==Hull::Ready;
    }
    /// For a check without a video card: triangles of a model, 0 when it does not open; the length of its hull in metres.
    static std::size_t count(const std::uint8_t* bytes, std::size_t size, double& length) {
        Hull h; std::vector<Point> p; std::vector<std::uint32_t> i; if (!read(bytes,size,p,i,h)) return 0;
        float lo=1e9f, hi=-1e9f; for (const auto& q:p) { lo=std::min(lo,q.at[2]); hi=std::max(hi,q.at[2]); }
        length=hi-lo; return i.size()/3;
    }
    /// The shapes of what grows on hulls: rusticles.bin of examples/world/wreck, once.
    bool shapes(gfx::Device& dev, const std::uint8_t* b, std::size_t size) {
        std::uint32_t head[4]{}; if (size<16) return false; std::memcpy(head,b,16);
        const std::size_t vertices=16+std::size_t(head[1])*24, index=vertices+std::size_t(head[2])*16;
        if (head[0]!=0x54535552 || head[1]>256 || size!=index+std::size_t(head[3])*4) return false;
        levels_.resize(std::size_t(head[1])*3); std::memcpy(levels_.data(),b+16,levels_.size()*8);
        for (const auto& l:levels_) if (std::size_t(l.first)+l.count>head[3]) { levels_.clear(); return false; }
        gfx::BufferDesc d; d.size=std::size_t(head[2])*16; d.data=b+vertices; d.label="rusticles"; shapePoints_=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=std::size_t(head[3])*4; d.data=b+index; shapeIndex_=dev.createBuffer(d);
        return shapePoints_.valid() && shapeIndex_.valid();
    }
    /// How finely things that grow are drawn: 1 on a desktop, less on a phone.
    void fineness(double k) { fine_=k; }
    /// Metres to the part of a hull the eye looks at, drawn halfway to the nearest one in the picture, for the lamps under water (Stage::ahead).
    double ahead(const Frame& f) const {
        double best=1e9, near=1e9; if (f.body!=body_) return best;
        const Vec look=Lens::of(f).z*-1;
        for (const auto& s:shown_) {
            const Vec r=f.eye-s.at; const double p[3]={planet::dot(r,s.part->side),planet::dot(r,s.part->up),planet::dot(r,s.part->bow)}, d[3]={planet::dot(look,s.part->side),planet::dot(look,s.part->up),planet::dot(look,s.part->bow)};
            for (const auto& q:s.base->skin) { const double x=q[0]-p[0], y=q[1]-p[1], z=q[2]-p[2], along=x*d[0]+y*d[1]+z*d[2]; const double far=x*x+y*y+z*z; if (along<=.1 || along*along<.78*far) continue; near=std::min(near,far); if (along<best && along*along>.955*far) best=along; }
        }
        return near>1e8 ? 1e9 : best>1e8 ? std::sqrt(near)*1.5 : std::sqrt(best*std::sqrt(near));
    }
    /// Hulls near a place for the light that goes from surface to surface (Stage::solids): cells of half a metre are fine enough for it.
    void solids(Vec place, double reach, Solids& out) const {
        for (const auto& s:shown_) {
            const Vec r=s.at-place; const auto& a=*s.part; std::uint32_t paint[6]; for (int k=0;k<6;++k) paint[k]=out.paint(kBare[k]);
            const auto put=[&](const std::array<float,3>& q) { const Vec v=r+a.side*double(q[0])+a.up*double(q[1])+a.bow*double(q[2]); return aiverse::render::float3{float(v.x),float(v.y),float(v.z)}; };
            const double c[3]={-planet::dot(r,a.side),-planet::dot(r,a.up),-planet::dot(r,a.bow)};
            for (const auto& t:s.base->coarse) {
                if (!s.base->near(t,c,reach)) continue;
                out.add(put(s.base->corners[t[0]]),put(s.base->corners[t[1]]),put(s.base->corners[t[2]]),paint[t[3]]);
            }
        }
    }
    void lost(const std::string& name, bool whole) { (whole ? whole_ : hulls_)[name].state=Hull::Lost; if (!whole) ask(name,true); }

    bool init(gfx::Device& dev) override {
        const std::string vs=std::string(kPlaceGlsl)+kBlock+kVertex, look=std::string(kBlock)+kNoiseGlsl+kFinish, lit=h_.glsl+skins(h_.textures,3,false)+look+kLit, mud="#define WRECK_MUD 1\n"+(CloudAir::lean ? "uniform sampler2D tex2;\n#define MUD_SHEET tex2\n"+std::string(kMudPaintGlsl) : std::string(kMudGlsl)), bed=CloudAir::lean ? std::string() : mud, sheet=skins(0,1,false), close=skins(0,1,true), rest=look+kSheet, cast=std::string(kNoiseGlsl)+kCast;
        const auto make=[&](const std::string& f, int textures, int blocks, const char* label, int kind, bool grown=false) {
            const std::string v=(kind==2 ? "#define WRECK_CAST\n" : "")+(grown ? "#define WRECK_GROWN\nuniform highp sampler2D tex"+std::to_string(textures-1)+";\n#define PLACES tex"+std::to_string(textures-1)+"\n" : std::string())+vs;      // the sun's map is flat: no place() there
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc p; p.shader=dev.createShader(s); if (!p.shader.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return gfx::PipelineHandle{}; } shaders_.push_back(p.shader);
            p.stride=sizeof(Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label=label; p.attrCount=3;
            p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,16}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,20};
            if (grown) { p.stride=16; p.attrCount=2; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; }
            if (kind==1) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind==2) { p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(p); if (!h.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return h; };
        const int own=CloudAir::lean ? 3 : 2;       // the marks of the bed: painted on a phone (Mud.h)
        if (CloudAir::lean) { const auto paint=paintMud(); gfx::TextureDesc t; t.width=t.height=kMudSide; t.repeat=t.mipmaps=true; t.data=paint.data(); t.label="mud at the wrecks"; mud_=dev.createTexture(t); }
        lit_=make(lit,h_.textures+2,4,"wrecks",0); bare_=make(sheet+mud+rest,own,2,"wrecks sheet",1); near_=make(close+mud+rest,own,2,"wrecks close",1); cast_=make(cast,0,1,"wrecks shadow",2);
        grownLit_=make(lit,h_.textures+3,4,"rusticles",0,true); grownBare_=make(sheet+bed+rest,3,2,"rusticles sheet",1,true); grownNear_=make(close+bed+rest,3,2,"rusticles close",1,true); grownCast_=make(cast,1,1,"rusticles shadow",2,true);
        sheets(dev,1);
        return lit_.valid() && bare_.valid() && near_.valid() && cast_.valid() && form_.valid() && look_.valid() && grownLit_.valid() && grownBare_.valid() && grownNear_.valid() && grownCast_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override { forget(dev,f.seconds); if (f.body==body_) { choose(f); grow(dev,f); } }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override {
        if (f.body!=body_) return;
        choose(f); grow(dev,f);         // this pass comes before prepare()
        draw(dev,f,bare_,clip,0);
    }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && f.column.still()) draw(dev,f,cast_,f.sunClip,-1); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body==body_) draw(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),1);
    }
    /// To the points of the hulls that are drawn, not to the boxes around them: one swims between a funnel and a mast.
    double nearest(int body, Vec eye, double) override {
        double best=1e300; if (body!=body_) return best;
        for (const auto& s:shown_) {
            const Vec r=eye-s.at; const double p[3]={planet::dot(r,s.part->side),planet::dot(r,s.part->up),planet::dot(r,s.part->bow)};
            for (const auto& q:s.base->skin) { const double x=p[0]-q[0], y=p[1]-q[1], z=p[2]-q[2]; best=std::min(best,x*x+y*y+z*z); }
        }
        return best<1e299 ? std::max(std::sqrt(best)*.7,.05) : best;
    }
    bool roams(int body) const override { return body==body_ && !shown_.empty(); }
    int host() const override { return body_; }
    double ready() const override { return wanted_ ? double(wanted_-waiting_)/wanted_ : 1; }
    /// The surfaces: skin.json of examples/world/wreck once, then both pictures of each, 1024 x 2048 RGBA8 straight alpha as they are in the files.
    std::vector<std::string> skins(const std::string& text) {
        const planet::Json j(text); std::vector<std::string> names{"curtain","crust","paint","planks","litter","frost","lime","serpent"}; static_assert(kSkins==8);
        for (std::size_t i=0;i<names.size();++i) {
            const auto p=names[i]+"."; const auto n=[&](const std::string& k, double other=0) { return float(j.number(p+k,other)); }; const auto at=[&](const char* k, int c) { return n("packed."+std::string(k)+"."+std::to_string(c)); };
            const auto four=[&](const char* k) { return float4{at(k,0),at(k,1),at(k,2),at(k,3)}; };
            skin_.form[i]={1/n("metres",1),n("deep"),n("steep",1),0}; skin_.mean[i]={n("mean.0",.2),n("mean.1",.2),n("mean.2",.2),0};
            const float grains=n("packed.grains"); int nodes=0; while (nodes<3 && j.has(p+"packed.surface."+std::to_string(nodes)+".0")) ++nodes;
            skin_.a[i]={at("scales",0),at("scales",1),at("grain",0),grains}; skin_.b[i]=four("detail"); skin_.g[i]=four("grain"); skin_.s[i]={at("shape",0),at("shape",1),at("pigment",0),at("pigment",1)}; skin_.t[i]={at("pigment",2),.9f,float(nodes),0};
            for (int k=0;k<4;++k) skin_.k[i][k]=std::uint32_t(j.number(p+"packed.keys."+std::to_string(k)));
            for (int l=0;l<nodes;++l) { const auto v=[&](int c) { return n("packed.surface."+std::to_string(l)+"."+std::to_string(c)); }; auto* to=&skin_.l[(i*3+std::size_t(l))*3]; to[0]={v(0)+8*v(7),v(1),v(2),v(3)}; to[1]={v(4),v(5),v(6),v(8)}; to[2].x=v(9); }
            skin_.l[i*9+2].y=n("grit.0"); skin_.l[i*9+2].z=float(macro::kBlock/std::round(macro::kBlock/std::max(double(n("grit.1",.004)),1e-4)));
        }
        return names;
    }
    /// `side`: of the largest level in the pictures. The small ones come first; the levels they lack are drawn from their largest, smoothly.
    bool skin(gfx::Device& dev, int i, const std::uint8_t* form, const std::uint8_t* look, int side=kSide) {
        if (i<0 || i>=kSkins || side<1 || side>kSide) return false; bool good=true;
        if (side<kSide && skin_.form[i].w>0) return true;      // the fine ones are there already
        if (side_<kSide && !sheets(dev,kSide)) return false;
        for (int level=0,size=kSide;size>0;++level,size/=2) for (int k=0;k<2;++k) {
            const std::uint8_t* from=k ? look : form; std::vector<std::uint8_t> wide;
            gfx::TextureUploadDesc d; d.mipLevel=level; d.arrayLayer=i; d.width=d.height=size;
            if (size>side) { wide=widen(from,side,size); d.rowPitchBytes=size*4; d.data=wide.data(); } else { d.rowPitchBytes=side*4; d.data=from+std::size_t(2*side-2*size)*side*4; }
            good=dev.updateTextureRegion(k ? look_ : form_,d) && good;
        }
        skin_.form[i].w=good; return good;
    }
    /// A tile of side x side drawn larger, its edges meeting each other.
    static std::vector<std::uint8_t> widen(const std::uint8_t* from, int side, int size) {
        std::vector<std::uint8_t> o(std::size_t(size)*size*4); const int times=size/side;
        for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
            const int u=(2*x+1)*128/times-128, v=(2*y+1)*128/times-128, a=(u>>8)&(side-1), b=(v>>8)&(side-1), p=u&255, q=v&255, a1=(a+1)&(side-1), b1=(b+1)&(side-1);
            for (int c=0;c<4;++c) { const auto at=[&](int i, int j) { return int(from[(std::size_t(j)*side+i)*4+c]); };
                o[(std::size_t(y)*size+x)*4+c]=std::uint8_t(((at(a,b)*(256-p)+at(a1,b)*p)*(256-q)+(at(a,b1)*(256-p)+at(a1,b1)*p)*q+32768)>>16); }
        }
        return o;
    }
    static constexpr int kSkins=8, kSide=1024;      // the last three are those of the Lost City
    /// Hulls, their surfaces: a hundred and fifty megabytes nobody sees from elsewhere.
    void rest(gfx::Device& dev, int body) override { if (body==body_ && held_>0) release(dev); }
    int hulls() const { return int(shown_.size()); }
    void shutdown(gfx::Device& dev) override {
        for (auto* all:{&hulls_,&whole_}) { for (auto& [n,h]:*all) free(dev,h); all->clear(); }
        shown_.clear();
        for (auto* t:{&form_,&look_,&grownAt_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; }
        for (auto* b:{&shapePoints_,&shapeIndex_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&lit_,&bare_,&near_,&cast_,&grownLit_,&grownBare_,&grownNear_,&grownCast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear();
    }

private:
    /// The surfaces, 56 MB: a texel of each until the first wreck is asked for.
    bool sheets(gfx::Device& dev, int side) {
        for (auto* t:{&form_,&look_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; }
        gfx::TextureDesc d; d.width=d.height=side; d.repeat=true; d.dimension=gfx::TextureDimension::Texture2DArray; d.arrayLayers=kSkins; d.mipLevels=side>1 ? 11 : 1; d.mipmaps=side>1;
        d.label="wreck forms"; form_=dev.createTexture(d); d.label="wreck looks"; look_=dev.createTexture(d);
        side_=side; if (side>1) held_=std::max(now_,1e-3); return form_.valid() && look_.valid();
    }
    int side_=0; double now_=0, held_=0;        // held_: when a place was last within reach or something came, 0 when nothing is held
    void release(gfx::Device& dev) {
        shown_.clear(); held_=0; seen_.clear(); for (auto* all:{&hulls_,&whole_}) { for (auto& [n,h]:*all) free(dev,h); all->clear(); }
        if (side_>1) sheets(dev,1); for (auto& s:skin_.form) s.w=0; if (gone) gone();
    }
    static constexpr double kAsk=2e4, kDrawn=2500, kWhole=260;      // metres: a model is asked for, a hull is drawn at all, the whole one is worth its megabytes
    struct Point { float at[3], rise; std::uint8_t normal[4], tint[4]; };      // tint.w: 0 sound, 1 eaten away
    //      // rise: metres above the keel along the plates of a hull, 0 elsewhere; normal.w: number of the finish
    struct Grown { float at[3]; std::int16_t axes[9]; std::uint8_t shape, finish, tint[3], none; };        // one that hangs or lies: place, its axes with their lengths in 1/8192 m
    static_assert(sizeof(Grown)==36);
    /// Metres it is seen by.
    static double extent(const Grown& g) {
        double size=0; for (int k=0;k<9;k+=3) size=std::max(size,(std::abs(g.axes[k])+std::abs(g.axes[k+1])+std::abs(g.axes[k+2]))/8192.);
        return g.shape>=30 && g.shape<37 ? size*.45 : size;                     // a stream is long but thin
    }
    struct Level { std::uint32_t first, count; };
    struct Heap { std::size_t hull; std::uint32_t level, first, count; };                       // so many of one shape in the texture of places
    static constexpr int kRow=256, kRows=192;
    struct Hull { enum State { Asked, Ready, Lost } state=Asked; gfx::BufferHandle points, index; std::uint32_t count=0; double radius=1; std::vector<std::array<float,3>> skin, corners; std::vector<std::array<std::uint32_t,4>> coarse; std::vector<Grown> grown;      // coarse: three corners and the paint of kBare
        /// Does the box of a coarse triangle come within reach of a place? A deck is a few triangles tens of metres long, its corners say nothing.
        bool near(const std::array<std::uint32_t,4>& t, const double* p, double reach) const {
            for (std::size_t c=0;c<3;++c) { const auto [a,b]=std::minmax({corners[t[0]][c],corners[t[1]][c],corners[t[2]][c]}); if (a>p[c]+reach || b<p[c]-reach) return false; }
            return true;
        } };
    struct Shown { const Place* place; const Part* part; const Hull* hull; const Hull* base; Vec at; };      // hull: what is drawn, base: the one that knows its shape
    inline static const aiverse::render::float3 kBare[6]{{.17f,.115f,.075f},{.24f,.13f,.065f},{.20f,.17f,.13f},{.33f,.29f,.22f},{.58f,.54f,.45f},{.08f,.08f,.065f}};      // steel under rust, hanging rust, planks, mud, lime, serpentinite: what they throw back on the whole
    // Corners that share a cell become one; what falls together is dropped.
    static void thin(const std::vector<Point>& points, const std::vector<std::uint32_t>& index, Hull& h) {
        constexpr float cell=.5f; std::unordered_map<std::uint64_t,std::uint32_t> cells; std::vector<std::uint32_t> of(points.size());
        const auto key=[&](const float* p) { std::uint64_t k=0; for (int c=0;c<3;++c) k=k<<21|(std::uint64_t(std::int64_t(std::floor(p[c]/cell))+(1<<20))&0x1fffff); return k; };
        std::vector<int> n;
        for (std::size_t i=0;i<points.size();++i) {
            const auto [at,fresh]=cells.try_emplace(key(points[i].at),std::uint32_t(h.corners.size())); if (fresh) { h.corners.push_back({0,0,0}); n.push_back(0); }
            of[i]=at->second; ++n[of[i]]; for (std::size_t c=0;c<3;++c) h.corners[of[i]][c]+=points[i].at[c];
        }
        for (std::size_t i=0;i<n.size();++i) for (auto& v:h.corners[i]) v/=float(n[i]);
        std::unordered_set<std::uint64_t> seen;
        for (std::size_t i=0;i+2<index.size();i+=3) {
            std::uint32_t a[3]={of[index[i]],of[index[i+1]],of[index[i+2]]}; if (a[0]==a[1] || a[1]==a[2] || a[0]==a[2]) continue;
            const int fin=points[index[i]].normal[3]; if (fin==16) continue;
            std::uint32_t b[3]={a[0],a[1],a[2]}; std::sort(b,b+3); if (!seen.insert((std::uint64_t(b[0])<<42)^(std::uint64_t(b[1])<<21)^b[2]).second) continue;
            const bool lies=points[index[i]].normal[1]>210 && fin!=19 && fin!=21;       // silt lies on whatever looks up
            h.coarse.push_back({a[0],a[1],a[2],fin==31 ? 5u : fin>=30 ? 4u : fin==20 || lies ? 3u : fin==12 || fin==13 ? 2u : fin==19 || fin==21 ? 1u : 0u});
        }
    }
    struct Uniforms { float clip[16]; float4 x, y, z, at, how, turn[3], place; };

    struct alignas(16) Skin { float4 form[8], mean[8], a[8], b[8], g[8], s[8], t[8]; std::uint32_t k[8][4]; float4 l[72]; };
    /// The program with the grains of the engine is long: only for a hull one could touch.
    static bool closeBy(const Shown& s, Vec eye) {
        const Vec r=eye-s.at; const double p[3]={planet::dot(r,s.part->side),planet::dot(r,s.part->up),planet::dot(r,s.part->bow)};
        for (const auto& q:s.base->skin) { const double x=p[0]-q[0], y=p[1]-q[1], z=p[2]-q[2]; if (x*x+y*y+z*z<36) return true; }
        return false;
    }
    static std::string skins(int texture, int block, bool close) {
        const auto t=[&](int i) { return "tex"+std::to_string(texture+i); };
        return "uniform highp sampler2DArray "+t(0)+";\nuniform highp sampler2DArray "+t(1)+";\n#define SK_FORM "+t(0)+"\n#define SK_LOOK "+t(1)+"\nlayout(std140) uniform U"+std::to_string(block)+
            " { vec4 skForm[8]; vec4 skMean[8]; vec4 uMcA[8]; vec4 uMcB[8]; vec4 uMcG[8]; vec4 uMcS[8]; vec4 uMcT[8]; uvec4 uMcK[8]; vec4 uMcL[72]; };\n"+(close ? "#define WRECK_NEAR 1\n#define MC_POPULATIONS 3\n"+macro::engineGlsl(true)+kMacroSkin : std::string());
    }
    inline static const std::string kMacroSkin=
#include "MacroSkin.inc"
    ;
    static void free(gfx::Device& dev, Hull& h) { if (h.points.valid()) dev.destroyBuffer(h.points); if (h.index.valid()) dev.destroyBuffer(h.index); h.points={}; h.index={}; }
    const Part* find(const std::string& id, int part) const {
        for (const auto& p:places_) if (p.id==id) return part>=0 && std::size_t(part)<p.parts.size() ? &p.parts[std::size_t(part)] : nullptr;
        return nullptr;
    }
    Hull* ask(const std::string& name, bool whole) {
        auto& all=whole ? whole_ : hulls_; const bool fresh=all.try_emplace(name).second;
        if (fresh && askModel) askModel(name,whole);
        return &all[name];       // the answer may have come at once
    }
    void choose(const Frame& f) {
        shown_.clear(); wanted_=waiting_=0;
        if (planet::length(f.eye)-bed_>kAsk) return;
        const Vec look=Lens::of(f).z*-1; struct Near { double d; const Place* place; const Part* part; Vec at; }; std::vector<Near> all;
        for (const auto& p:places_) for (const auto& a:p.parts) {
            if (std::any_of(p.parts.data(),&a,[&](const Part& b) { return b.model==a.model && planet::length(b.up-a.up)==0; })) continue;        // one more look at the same thing
            const Vec at=a.up*(bed_-p.depth); const double d=planet::length(at-f.eye); if (d<=kAsk) all.push_back({d,&p,&a,at});
        }
        if (!all.empty()) held_=f.seconds;
        std::sort(all.begin(),all.end(),[&](const Near& a, const Near& b) { return (a.part->model==chosen_)!=(b.part->model==chosen_) ? a.part->model==chosen_ : a.d<b.d; });      // the one a diver goes to first
        int coming=0; for (const auto& [n,h]:whole_) coming+=h.state==Hull::Asked;
        for (const auto& n:all) {
            const Hull* l=ask(n.part->model,false); ++wanted_; waiting_+=l->state==Hull::Asked && !drawn(n.part->model);
            if (l->state==Hull::Asked) continue;
            // The whole one: near the eye, one after another, the nearest first.
            if (n.d-l->radius<kWhole && (coming==0 || whole_.count(n.part->model))) { const Hull* w=ask(n.part->model,true); coming+=w->state==Hull::Asked; seen_[n.part->model]=f.seconds; }
        }
        for (const auto& n:all) {
            const Hull* h=drawn(n.part->model); if (!h) continue; const auto l=hulls_.find(n.part->model);
            const Hull* base=l!=hulls_.end() && l->second.state==Hull::Ready ? &l->second : h; const Vec to=n.at-f.eye;
            if (n.d>kDrawn || n.d-base->radius>sight_ || planet::dot(to,look)<-base->radius) continue;
            shown_.push_back({n.place,n.part,h,base,n.at});
        }
        std::sort(shown_.begin(),shown_.end(),[&](const Shown& a, const Shown& b) { return planet::length(a.at-f.eye)<planet::length(b.at-f.eye); });
    }
    /// What there is of a model: the whole one, the light one, nothing yet.
    const Hull* drawn(const std::string& name) const {
        for (const auto* all:{&whole_,&hulls_}) if (const auto h=all->find(name); h!=all->end() && h->second.state==Hull::Ready) return &h->second;
        return nullptr;
    }
    /// Whole models the eye left half a minute ago are given back, all of them when the body itself is behind.
    void forget(gfx::Device& dev, double now) {
        now_=now; if (held_>0 && now-held_>30) release(dev);
        for (auto h=whole_.begin();h!=whole_.end();) if (h->second.state==Hull::Ready && now-seen_[h->first]>30) { shown_.clear(); free(dev,h->second); h=whole_.erase(h); } else ++h;
    }
    /// Sorts what grows near the eye by shape and by how finely it is drawn, and sends the places to the card. Only when the eye has moved.
    void grow(gfx::Device& dev, const Frame& f) {
        if (levels_.empty()) return;
        const Vec look=Lens::of(f).z*-1; std::size_t all=0; for (const auto& s:shown_) all+=s.hull->grown.size();
        if (all==sortedAll_ && planet::length(f.eye-sortedEye_)<.05 && planet::dot(look,sortedLook_)>.9998) return;
        sortedAll_=all; sortedEye_=f.eye; sortedLook_=look; heaps_.clear(); rows_.clear();
        std::vector<std::vector<const Grown*>> bins(levels_.size());
        // How many of its own sizes away a thing is still drawn: less where so many stand about that the sheet of places cannot hold them.
        double reach=320*fine_;
        for (int k=0;k<12;++k) {
            std::size_t near=0;
            for (const auto& s:shown_) { const Vec r=f.eye-s.at; const double e[3]={planet::dot(r,s.part->side),planet::dot(r,s.part->up),planet::dot(r,s.part->bow)};
                for (const auto& g:s.hull->grown) { const double d=std::hypot(g.at[0]-e[0],g.at[1]-e[1],g.at[2]-e[2]); near+=d<=extent(g)*reach; } }
            if (near<=std::size_t(kRow*kRows)) break;
            reach*=.75;
        }
        for (std::size_t h=0;h<shown_.size();++h) {
            const auto& s=shown_[h]; const Vec r=f.eye-s.at; const auto own=[&](Vec v) { return std::array<double,3>{planet::dot(v,s.part->side),planet::dot(v,s.part->up),planet::dot(v,s.part->bow)}; };
            const auto e=own(r), l=own(look); for (auto& b:bins) b.clear();
            for (const auto& g:s.hull->grown) {
                if (g.finish!=20 && s.part->rust<1 && ((&g-s.hull->grown.data())*2654435761u&0xffffffu)/16777216.>s.part->rust) continue;
                const double x=g.at[0]-e[0], y=g.at[1]-e[1], z=g.at[2]-e[2], d=std::sqrt(x*x+y*y+z*z), size=extent(g);
                if (d>size*reach || x*l[0]+y*l[1]+z*l[2]<-size) continue;
                bins[std::size_t(g.shape)*3+(d<size*9*fine_ ? 0 : d<size*45*fine_ ? 1 : 2)].push_back(&g);
            }
            for (std::size_t b=0;b<bins.size();++b) {
                const std::size_t room=std::size_t(kRow*kRows)-rows_.size()/16, n=std::min(bins[b].size(),room); if (!n) continue;
                heaps_.push_back({h,std::uint32_t(b),std::uint32_t(rows_.size()/16),std::uint32_t(n)});
                for (std::size_t i=0;i<n;++i) {
                    const Grown& g=*bins[b][i]; const float k=1/8192.f, t=1/255.f; const auto* a=g.axes;
                    rows_.insert(rows_.end(),{g.at[0],g.at[1],g.at[2],float(g.finish),a[0]*k,a[1]*k,a[2]*k,g.tint[0]*t,a[3]*k,a[4]*k,a[5]*k,g.tint[1]*t,a[6]*k,a[7]*k,a[8]*k,g.tint[2]*t});
                }
            }
        }
        if (rows_.empty()) return;
        const int rows=int((rows_.size()/16+kRow-1)/kRow); rows_.resize(std::size_t(rows)*kRow*16);
        if (!grownAt_.valid()) { gfx::TextureDesc d; d.width=kRow*4; d.height=kRows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="rusticle places"; grownAt_=dev.createTexture(d); }
        gfx::TextureUploadDesc u; u.width=kRow*4; u.height=rows; u.rowPitchBytes=kRow*64; u.slicePitchBytes=u.rowPitchBytes*rows; u.data=rows_.data(); dev.updateTextureRegion(grownAt_,u);
    }
    void draw(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, int kind) const {      // -1 a shadow, 0 the sheet, 1 with light
        if (shown_.empty() || !pipe.valid()) return;
        const auto on=[&](gfx::PipelineHandle h) { dev.setPipeline(h); if (kind<0) return; if (kind>0 && h_.bind) h_.bind(dev,f);
            const int t=kind>0 ? h_.textures : 0; dev.setTexture(t,form_); dev.setTexture(t+1,look_); if (!kind && mud_.valid()) dev.setTexture(2,mud_); dev.setUniforms(kind>0 ? 3 : 1,&skin_,sizeof(skin_)); };
        on(pipe);
        const auto rise=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); };
        const auto place=[&](const Shown& s, float first) {
            Uniforms u{}; std::copy(clip.m,clip.m+16,u.clip);
            const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
            u.x=axis(s.part->side,f.unit); u.y=axis(s.part->up,2*std::tan(double(f.camera.fovY)*.5)/f.height); u.z=axis(s.part->bow,(normals_ ? 1 : -1)*(1+s.part->rust)); u.at=axis(s.at-f.eye,-s.place->depth);
            // Mud settles on what looks up, less where currents run; life needs light and what falls from it.
            const double z=s.place->depth; u.how={float(.85-.10*rise(100,1500,z)),float((1-rise(60,420,z))*s.part->growth),float(std::min(1-.78*std::exp(-z*.018),.6)),first};
            const double far=rise(80,900,z), red=rise(4800,5900,z), shell[3]={.33,.28,.20}, mud[3]={.265,.215,.155}, clay[3]={.235,.165,.115};      // what has settled is the bed around it (Seabed.h)
            for (int c=0;c<3;++c) u.turn[c]=pack(f.turn[c],shell[c]+(mud[c]+(clay[c]-mud[c])*red-shell[c])*far);
            { const auto p=iceAt(f); u.place={p.x,p.y,p.z,0}; }
            dev.setUniforms(0,&u,sizeof(u)); };
        for (const auto& s:shown_) {
            if (!kind) on(closeBy(s,f.eye) ? near_ : bare_);
            place(s,0); dev.setVertexBuffer(s.hull->points); dev.setIndexBuffer(s.hull->index); dev.drawIndexed(s.hull->count);
        }
        if (heaps_.empty()) return;
        std::size_t hull=~std::size_t(0);
        for (const auto& h:heaps_) {
            if (h.hull>=shown_.size()) continue;
            const auto& s=shown_[h.hull];
            if (h.hull!=hull) { hull=h.hull; on(kind<0 ? grownCast_ : kind>0 ? grownLit_ : closeBy(s,f.eye) ? grownNear_ : grownBare_); dev.setTexture(kind<0 ? 0 : (kind>0 ? h_.textures : 0)+2,grownAt_); dev.setVertexBuffer(shapePoints_); dev.setIndexBuffer(shapeIndex_); }
            place(s,float(h.first)); const Level& l=levels_[h.level]; dev.drawIndexed(l.count,l.first,0,h.count);
        }
    }

    // What glTF needs here and no more: meshes under scaled and moved nodes, normalised or plain numbers.
    static bool read(const std::uint8_t* b, std::size_t size, std::vector<Point>& points, std::vector<std::uint32_t>& index, Hull& hull) {
        const auto word=[&](std::size_t at) { std::uint32_t v=0; if (at+4<=size) std::memcpy(&v,b+at,4); return std::size_t(v); };
        if (size<28 || word(0)!=0x46546C67) return false;
        const std::size_t text=word(12), bin=28+text;
        if (text>size || bin>size) return false;
        const planet::Json j(std::string_view(reinterpret_cast<const char*>(b)+20,text));
        struct Array { const std::uint8_t* from=nullptr; std::size_t count=0, step=0, bytes=0; int type=0, wide=0; bool scaled=false;
            double at(std::size_t i, int c) const {
                const auto* p=from+i*step+std::size_t(c)*bytes; const auto as=[&](auto v) { std::memcpy(&v,p,sizeof(v)); return double(v); };
                switch (type) { case 5120: return as(std::int8_t())/(scaled ? 127 : 1); case 5121: return as(std::uint8_t())/(scaled ? 255 : 1); case 5122: return as(std::int16_t())/(scaled ? 32767 : 1);
                    case 5123: return as(std::uint16_t())/(scaled ? 65535 : 1); case 5125: return as(std::uint32_t()); default: return as(float()); } } };
        const auto array=[&](const std::string& number) {
            Array a; if (number.empty()) return a;
            const std::string p="accessors."+number+".", v="bufferViews."+j.word(p+"bufferView")+"."; const auto kind=j.word(p+"type");
            a.type=int(j.number(p+"componentType")); a.wide=kind=="SCALAR" ? 1 : kind=="VEC3" ? 3 : 4; a.bytes=a.type<5122 ? 1 : a.type<5124 ? 2 : 4; a.scaled=j.yes(p+"normalized");
            a.count=std::size_t(j.number(p+"count")); a.step=std::size_t(j.number(v+"byteStride",double(a.bytes*std::size_t(a.wide))));
            const std::size_t at=bin+std::size_t(j.number(v+"byteOffset"))+std::size_t(j.number(p+"byteOffset"));
            if (!a.count || at+(a.count-1)*a.step+a.bytes*std::size_t(a.wide)>size) a.count=0; else a.from=b+at;
            return a; };
        const auto byte=[](double v) { return std::uint8_t(std::clamp(std::lround(v),0L,255L)); };
        for (int n=0;j.has("nodes."+std::to_string(n)+".mesh");++n) {
            const std::string node="nodes."+std::to_string(n)+".", mesh="meshes."+j.word(node+"mesh")+".primitives.";
            double s[3], t[3]; for (int c=0;c<3;++c) { s[c]=j.number(node+"scale."+std::to_string(c),1); t[c]=j.number(node+"translation."+std::to_string(c)); }
            for (int k=0;j.has(mesh+std::to_string(k)+".indices");++k) {
                const std::string p=mesh+std::to_string(k)+".", m="materials."+j.word(p+"material")+".extras.";
                const Array at=array(j.word(p+"attributes.POSITION")), up=array(j.word(p+"attributes.NORMAL")), ix=array(j.word(p+"indices"));
                if (!at.count || up.count!=at.count || !ix.count) return false;
                const auto first=std::uint32_t(points.size()); const std::uint8_t finish=byte(j.number(m+"finish")); std::uint8_t tint[3]; for (int c=0;c<3;++c) tint[c]=byte(std::sqrt(j.number(m+"tint."+std::to_string(c),.1))*255);
                points.reserve(points.size()+at.count); index.reserve(index.size()+ix.count); const std::size_t every=std::clamp<std::size_t>(at.count/1500,3,41);
                for (std::size_t i=0;i<at.count;++i) {
                    Point q; double r=0, v[3], l=0;
                    for (int c=0;c<3;++c) { q.at[c]=float(at.at(i,c)*s[c]+t[c]); r+=double(q.at[c])*q.at[c]; v[c]=up.at(i,c)/s[c]; l+=v[c]*v[c]; }
                    for (int c=0;c<3;++c) { q.normal[c]=byte(v[c]/std::sqrt(std::max(l,1e-12))*127+128); q.tint[c]=tint[c]; }
                    q.rise=at.step>=8 && at.type==5122 ? float(at.at(i,3)*s[0]) : 0; q.normal[3]=finish; q.tint[3]=up.step>=4 && up.type==5120 ? byte(up.at(i,3)*255) : 0; hull.radius=std::max(hull.radius,std::sqrt(r));
                    if (i%every==0 && q.at[1]>.6f) hull.skin.push_back({q.at[0],q.at[1],q.at[2]});
                    points.push_back(q);
                }
                for (std::size_t i=0;i<ix.count;++i) { const double v=ix.at(i,0); if (v>=double(at.count)) return false; index.push_back(first+std::uint32_t(v)); }
            }
        }
        for (std::size_t at=bin+word(12+8+text);at+8<=size;at+=8+word(at)) if (word(at+4)==0x574F5247 && at+8+word(at)<=size) {       // GROW
            hull.grown.resize(word(at)/sizeof(Grown)); std::memcpy(hull.grown.data(),b+at+8,hull.grown.size()*sizeof(Grown)); break; }
        return !index.empty();
    }

    Hooks h_; int body_=-1; double bed_=6371000, sight_=900; bool normals_=false;
    std::vector<Place> places_; std::map<std::string,Hull> hulls_, whole_; std::map<std::string,double> seen_; std::string chosen_; std::vector<Shown> shown_; int wanted_=0, waiting_=0;      // hulls_: the light ones
    gfx::PipelineHandle lit_, bare_, near_, cast_; gfx::TextureHandle form_, look_, mud_; Skin skin_{}; gfx::PipelineHandle grownLit_, grownBare_, grownNear_, grownCast_; gfx::TextureHandle grownAt_; gfx::BufferHandle shapePoints_, shapeIndex_;
    std::vector<Level> levels_; std::vector<Heap> heaps_; std::vector<float> rows_; std::size_t sortedAll_=~std::size_t(0); Vec sortedEye_{}, sortedLook_{}; double fine_=1; std::vector<gfx::ShaderHandle> shaders_; std::string error_;

    // x.w: metres in a unit; y.w: a pixel at one metre; z.w: the sheet takes normals, turned by wTurn into the axes of the body; at.w: height of the bed over the sea; how: mud, growth, share of the daylight that water sends from all sides; wPlace: the eye on the lattice of seaMud()
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 wClip; vec4 wX,wY,wZ,wAt,wHow,wTurn[3],wPlace; };\n";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 aAt; layout(location=1) in vec4 aNormal; out vec3 vAt,vNormal,vPos; out vec4 vTint; out float vRise,vWorn;
#ifdef WRECK_GROWN
void main(){ int i=int(wHow.w+.5)+gl_InstanceID, w=textureSize(PLACES,0).x/4; ivec2 q=ivec2(i%w*4,i/w); vec4 at=texelFetch(PLACES,q,0), a=texelFetch(PLACES,q+ivec2(1,0),0), b=texelFetch(PLACES,q+ivec2(2,0),0), c=texelFetch(PLACES,q+ivec2(3,0),0);
  vec3 p=aAt.xyz, n=(aNormal.xyz*255.-128.)/127.; vAt=at.xyz+a.xyz*p.x+b.xyz*p.y+c.xyz*p.z; vRise=0.; vWorn=at.w>19.5&&at.w<20.5&&dot(b.xyz,b.xyz)<.12*dot(a.xyz,a.xyz)?.85*smoothstep(.45,1.,length(p.xz)):0.;      // silt thins out to nothing at its edge
   vec3 t=vec3(a.w,b.w,c.w); vTint=vec4(t*t,at.w);
  vNormal=normalize(a.xyz*(n.x/max(dot(a.xyz,a.xyz),1e-8))+b.xyz*(n.y/max(dot(b.xyz,b.xyz),1e-8))+c.xyz*(n.z/max(dot(c.xyz,c.xyz),1e-8)))*(dot(cross(a.xyz,b.xyz),c.xyz)<0.?-1.:1.);
#else
layout(location=2) in vec4 aTint;
void main(){ vAt=aAt.xyz; vRise=aAt.w; vWorn=aTint.w; vNormal=(aNormal.xyz*255.-128.)/127.; vTint=vec4(aTint.rgb*aTint.rgb,aNormal.w*255.);
#endif
  vPos=wAt.xyz+wX.xyz*vAt.x+wY.xyz*vAt.y+wZ.xyz*vAt.z;
#ifdef WRECK_CAST
  gl_Position=wClip*vec4(vPos/wX.w,1.);
#else
  gl_Position=wClip*vec4(place(vPos/wX.w),1.);
#endif
}
)";
    // What the sea does to steel, paint and wood: rust in layers and in runs down the sides, mud on whatever looks up, a skin of life where
    // there is light and food. The numbers of the finishes are those of tools/places/wrecks.py; examples/places/places.js paints the same.
    static constexpr const char* kFinish=R"(
in vec3 vAt,vNormal,vPos; in vec4 vTint; in float vRise,vWorn;
float nz(vec3 p,uint s){ return noisy(ivec3(0),p,s); }
float fb(vec3 p,uint s,float foot){ float a=0.,w=.55,f=1.; for(int i=0;i<5;i++){ float k=smoothstep(.7,.2,f*foot); if(k<=0.) break; a+=w*k*nz(p*f+float(i)*7.3,s+uint(i)); w*=.55; f*=2.13; } return a; }
vec3 bump(vec3 n,vec3 p,float f,float amount,float foot,uint s){ float w=amount*smoothstep(.45,.12,f*foot); if(w<=0.) return n; vec3 q=p*f+17.; const float e=.08; float c=nz(q,s); vec3 g=vec3(nz(q+vec3(e,0.,0.),s)-c,nz(q+vec3(0.,e,0.),s)-c,nz(q+vec3(0.,0.,e),s)-c)/e; return normalize(n-(g-n*dot(g,n))*w); }
// Plates of a riveted hull: strakes 1.83 m high that lie over each other in turn, nine metres long, frames showing through where the steel has
// thinned, two rows of rivets along every seam. x: shade of the plate, y: how close a seam is, z: metres under the seam above.
vec3 plates(inout vec3 n,float foot){
  float h=1.83, r=vRise/h, row=floor(r), fy=r-row, outer=mod(row,2.), b=vAt.z/9.1+row*.37, col=floor(b), fz=b-col; vec3 T=normalize(vec3(1e-4,0.,1.)-n*n.z), B=normalize(cross(n,T)); if(B.y<0.) B=-B;
  float tone=nz(vec3(row*1.7+.3,col*2.3+.6,.5),71u), w=max(.02,foot*.7), low=fy*h, high=(1.-fy)*h, side=min(fz,1.-fz)*9.1, near=min(low,high);
  float step_=exp(-pow(near/w,2.))*min(1.,.02/foot); n=normalize(n+B*((outer>.5?1.:-1.)*(high<low?1.:-1.)*step_*.45)+T*(tone*.05)+B*(nz(vec3(col*3.1,row*2.7,.2),72u)*.05));
  float frame=vAt.z/.91; n=normalize(n+T*sin(6.2832*frame)*.075*smoothstep(.6,.2,foot)*(.5+nz(vec3(vAt.z*.12,row,3.),73u)));
  float seam=max(smoothstep(w*2.,0.,near-.01),smoothstep(w*2.,0.,side-.01)*.8)*clamp(.035/foot,.12,1.);
  float k=smoothstep(.030,.010,foot); if(k>0.) { vec2 q=near<side?vec2(vAt.z,near):vec2(vRise,side); float line=q.y<.115?.075:.155; vec2 c=vec2((fract(q.x/.10+(line>.1?.5:0.))-.5)*.10,q.y-line); float d=length(c)/.024;
    if(d<1.) { vec3 X=near<side?T:B, Y=near<side?(high<low?-B:B):(fz<.5?T:-T); n=normalize(n+(X*c.x+Y*c.y)/.024*.9*k); } else seam=max(seam,k*.35*smoothstep(1.7,1.,d)); }
  return vec3(tone,seam,high); }
// The surfaces of tools/places/skin.py. Two copies of a sheet, one mirrored, change places in patches, so that no repeat shows.
void skCopy(int i,vec2 uv,vec2 gx,vec2 gy,float turn,float w,inout vec4 f,inout vec4 l){ float k=skForm[i].x; vec2 m=vec2(turn,1.); vec4 a=textureGrad(SK_FORM,vec3(uv*m*k+(turn<0.?vec2(.37,.61):vec2(0.)),float(i)),gx*m*k,gy*m*k), b=textureGrad(SK_LOOK,vec3(uv*m*k+(turn<0.?vec2(.37,.61):vec2(0.)),float(i)),gx*m*k,gy*m*k); a.xy=(a.xy*2.-1.)*skForm[i].z*m; f+=a*w; l+=vec4(b.rgb*b.rgb,b.a)*w; }
// p in metres, N the normal of the shape. s: slope of the surface in the axes of the model; hao: height 0..1, openness.
void skin(int i,vec3 p,vec3 N,vec3 px,vec3 py,out vec3 s,out vec2 hao,out vec4 look){
  s=vec3(0.); hao=vec2(.5,1.); look=vec4(skMean[i].rgb,.9); if(skForm[i].w<.5) return; vec3 a=pow(abs(N)*.3+abs(normalize(cross(px,py)+N*1e-12))*.7,vec3(6.)); a/=a.x+a.y+a.z; vec4 L=vec4(0.);      // by the face, not by the smoothed normal: that one smears the sheet over edges
  vec2 H=vec2(0.); float sum=0.;
  for(int k=0;k<3;k++){ float w=k==0?a.x:k==1?a.y:a.z; if(w<.12) continue; bool lie=i==3&&k!=1;      // boards run along the ship, on a side too
    vec2 u=k==0?vec2(p.z,-p.y):k==1?p.xz:vec2(p.x,-p.y), gx=k==0?vec2(px.z,-px.y):k==1?px.xz:vec2(px.x,-px.y), gy=k==0?vec2(py.z,-py.y):k==1?py.xz:vec2(py.x,-py.y); if(lie){ u=u.yx; gx=gx.yx; gy=gy.yx; }
    float m=smoothstep(-.10,.10,nz(vec3(u*.75,float(i)*3.7),91u)); vec4 f=vec4(0.), l=vec4(0.); if(m<.99) skCopy(i,u,gx,gy,1.,1.-m,f,l); if(m>.01) skCopy(i,u,gx,gy,-1.,m,f,l);
    if(lie) f.xy=f.yx; s+=w*(k==0?vec3(0.,-f.y,f.x):k==1?vec3(f.x,0.,f.y):vec3(f.x,-f.y,0.)); H+=w*f.zw; L+=w*l; sum+=w; }
  s/=sum; hao=H/sum; look=L/sum;
  if(i==4){ float f=smoothstep(-.22,.30,nz(p*.37,92u)+.6*nz(p*1.3,93u)); look.rgb=mix(mix(look.rgb,skMean[i].rgb*1.12,.75),look.rgb,f); s*=mix(.4,1.,f); hao.y=mix(1.,hao.y,mix(.3,1.,f)); } }
#ifdef WRECK_NEAR
void grains(int i,vec3 p,vec3 px,vec3 py,vec3 toward,inout vec3 alb,inout vec3 n){ vec3 a=abs(n); int k=a.y>=a.x&&a.y>=a.z?1:a.x>=a.z?0:2; float pix=max(length(px),length(py)), much=1.-smoothstep(.0012,.0034,pix); if(much<=0.) return;
  vec2 u=k==0?p.zy:k==1?p.xz:p.xy, gx=k==0?px.zy:k==1?px.xz:px.xy, gy=k==0?py.zy:k==1?py.xz:py.xy; vec2 b=floor(u/8.); vec3 X=k==0?vec3(0.,0.,1.):vec3(1.,0.,0.), Y=k==1?vec3(0.,0.,1.):vec3(0.,1.,0.), Z=vec3(k==0,k==1,k==2); if(dot(n,Z)<0.) Z=-Z;
  mat3 R=mat3(X,Y,Z); vec3 h=n*R, c=alb; h.z=max(h.z,.05); h=normalize(h); vec3 t=toward*R; t.z=max(t.z,.08); t=normalize(t); float rough=.9, lit=1.; macroSkin(i,ivec2(b),u-b*8.,gx,gy,1.,t,normalize(t+vec3(-.25,.35,.1)),c,h,rough,lit); n=normalize(mix(n,R*h,much)); alb=mix(alb,c*mix(.55,1.,lit),much); }
#endif
// Lime of the Lost City and the rock under it (tools/places/lost_city.py). Young lime is snow white and stands up in fingers; with age it
// turns grey and brown, knobby and pitted. vWorn, or the tint of what is grown, is its age; on rock it is how much lime has run over it.
int limeSurface(int fin,float foot,vec3 px,vec3 py,inout vec3 alb,inout vec3 n){
  vec3 p=vAt, G=n; float up=n.y, mid=fb(p*.8,23u,foot*.8), fine=fb(p*5.,37u,foot*5.), age=fin==32?sqrt(vTint.r):vWorn, m; int A, B; vec3 q=p, qx=px, qy=py;
  if(fin==32){ q=p*1.7; qx*=1.7; qy*=1.7; }
  if(fin==31){ A=7; B=6; m=smoothstep(.40,.72,age+.30*mid+.16*fine+.25*up-.12); }
  else { A=5; B=6; m=smoothstep(.20,.52,age+.22*mid+.10*fine); }
  vec3 s=vec3(0.),sb; vec2 h=vec2(.5,1.),hb; vec4 l=vec4(0.),lb;
  if(m<.98) skin(A,q,G,qx,qy,s,h,l);
  if(m>.02){ skin(B,q,G,qx,qy,sb,hb,lb); float w=m<.98?smoothstep(-.16,.16,(m-.5)*1.5+(hb.x-h.x)*.6*(1.-abs(2.*m-1.))):1.; s=mix(s,sb,w); h=mix(h,hb,w); l=mix(l,lb,w); m=w; } else m=0.;
  alb=l.rgb;
  if(fin!=31||m>.3){ float old=fin==31?.75:smoothstep(.35,1.05,age+.30*mid);                                          // whole faces are browner than their neighbours
    float y=dot(alb,vec3(.3,.59,.11)); alb=mix(alb,y*vec3(1.02,.80,.50),old*.55*(fin==31?m:1.)); alb*=mix(1.,.62,old*(fin==31?m:1.));
    float ochre=smoothstep(.10,.75,nz(p*vec3(.75,.42,.75)+13.,83u)+.55*fine+.35*mid+.5*(.6-h.y)-.12*up)*(fin==31?.3*m:.6); alb=mix(alb,y*vec3(.88,.62,.27),ochre);      // microbes and old seams stain it
    alb*=.52*(1.+.30*mid+.16*fine); }                                    // a camera set for the rock around it would burn white lime out
  else alb*=.75+.6*smoothstep(-.4,.4,mid);
  vec3 dust=vec3(wTurn[0].w,wTurn[1].w,wTurn[2].w)*1.25; alb=mix(alb,dust*(1.+.2*fine),smoothstep(.62,.97,up+.25*mid+.12*fine)*(fin==31?.62:.35*smoothstep(.3,.8,age)));
  alb*=mix(.16,1.,h.y*h.y); n=normalize(n-(s-G*dot(s,G))*1.25);
  return m>.5?B:A; }
// Where the mud that a hull has thrown up runs out into the bed around it: what lies on it thins out in patches, and under it is the bed itself,
// of its colour and with its marks, so that no line shows where the one cuts the other.
void toBed(vec3 p,vec3 G,vec3 px,vec3 py,float mid,float fine,inout vec3 alb,inout vec3 n){
  float own=smoothstep(.10,.75,p.y+.40*mid+.16*fine); if(own>=1.) return; vec3 c=vec3(wTurn[0].w,wTurn[1].w,wTurn[2].w)*(1.+.10*mid+.05*fine), g=normalize(mix(vec3(0.,1.,0.),G,.35+.65*own));
#ifdef WRECK_MUD
  { mat3 T=mat3(wTurn[0].xyz,wTurn[1].xyz,wTurn[2].xyz)*mat3(wX.xyz,wY.xyz,wZ.xyz); vec3 b=T*g; seaMud(wPlace.xyz+mat3(wTurn[0].xyz,wTurn[1].xyz,wTurn[2].xyz)*vPos,T*G,max(length(px),length(py)),-(wAt.w+p.y),0.,c,b); g=normalize(b*T); }
#endif
  alb=mix(c,alb,own); n=normalize(mix(g,n,own)); }
void wreckSurface(out vec3 alb,out vec3 n,out float gloss){
  n=normalize(vNormal); if(!gl_FrontFacing) n=-n; vec3 p=vAt, G=n; int fin=int(vTint.w+.5); bool fresh=fin==21, pale=fin==23; if(fresh||pale) fin=19; float foot=length(vPos)*wY.w, up=n.y; alb=vTint.rgb; gloss=0.; vec3 px=dFdx(p), py=dFdy(p);
  int A; vec2 h=vec2(.5,1.); float broad=0.,mid=0.,fine=0.;
  if(fin>=30) A=limeSurface(fin,foot,px,py,alb,n); else {
  float rim=0.; if(vWorn>.02){ float e=vWorn*1.5-.75-(nz(p*1.1,95u)*.55+nz(p*3.7,96u)*.36+nz(p*13.,97u)*.20*smoothstep(.1,.02,foot)); if(e>0.) discard; rim=fin==20?0.:smoothstep(-.16,0.,e); }
  vec3 bed=vec3(wTurn[0].w,wTurn[1].w,wTurn[2].w)*.80/max(skMean[4].rgb,vec3(.2)); float rusty=abs(wZ.w)-1.;
  broad=fb(p*.13,11u,foot*.13); mid=fb(p*.9,23u,foot*.9); fine=fb(p*6.,37u,foot*6.);
  if(fin==16){ alb=vec3(.0025); return; }
  if(fin==22){ alb=vTint.rgb*(.8+.35*fine); return; }
  if(fin==14){ alb=mix(alb*.55,alb*.30,smoothstep(-.1,.4,mid))*(1.+.4*fine); gloss=.5; n=bump(n,p,9.,.10,foot,4u); }
  vec3 pl=vec3(0.,0.,9.); if(vRise>.05&&(fin==10||fin==11)) pl=plates(n,foot);
  if(pl.z<8.){ float hollow=.5+.5*nz(vec3(vRise*.55,p.z*.4,3.),71u), a=6.2832*p.z/.91; vec3 T=normalize(cross(G,vec3(0.,1.,0.))+vec3(1e-4)); n=normalize(n+T*sin(a)*.11*hollow*sign(T.z)+vec3(0.,1.,0.)*nz(vec3(vRise*.8,p.z*.8,9.),72u)*.16); }
  // Which surface lies here, and which lies on it.
  bool wood=fin==12||fin==13, steel=fin==10||fin==11||fin==17||fin==15; int B=-1; A=wood?3:fin==20?4:1; float w=0., kept=0., stain=0.;
  float hang=1.-smoothstep(.45,.9,abs(up)), drape=hang*smoothstep(-.12,.16,broad*.8+.75*mid+.62*exp(-pl.z*1.6)-.66+.22*nz(vec3(p.x*1.3,p.y*.25,p.z*1.3),84u));
  if(steel){ B=0; w=drape*min(rusty*1.4,1.); if(fin==11){ float worn=smoothstep(-.10,.26,(rusty-1.)*.45+mid*.8+fine*.35+broad*.7-.06+.35*pl.y+.30*exp(-pl.z*2.));
    kept=1.-smoothstep(.70,1.15,rusty);                                      // paint that has held: small pits in flocks and thin runs of rust below them, no blotches
    if(kept>0.){ float flock=.55*mid+.45*broad+(rusty-.3)*.35, pits=fb(p*vec3(4.7,3.4,4.7),88u,foot*4.7)*.8+.55*fb(p*17.,89u,foot*17.)+1.3*flock-.37+.25*pl.y;
      stain=hang*smoothstep(-.05,.45,fb(p*vec3(4.3,.24,4.3),90u,foot*4.3)*1.1+.6*flock-.02+.25*exp(-pl.z*1.5)); worn=mix(worn,smoothstep(-.04,.10,max(pits,stain*1.2-1.05)),kept); } if(worn<.5){ A=2; B=1; w=worn; } else if(drape<.02){ A=2; B=1; w=worn; } } }
  float mud=(fin==20||fin==19?0.:wHow.x*(1.+clamp(vRise,-1.,0.)))*smoothstep(.50,.95,n.y+.35*mid+.12*fine-(wood?.55*smoothstep(-.2,.3,broad+.7*mid):0.)); if(mud>.02&&mud>w*.5){ B=4; w=mud; }
  vec3 s,sb; vec2 hb; vec4 l,lb; vec3 q=fin==19?p*2.3:p; float qk=fin==19?2.3:1.; skin(A,q,G,px*qk,py*qk,s,h,l); if(A==2&&kept>0.){ float whole=kept*.85*(1.-l.a); l.rgb=mix(l.rgb,skMean[2].rgb,whole); l.a=mix(l.a,1.,whole); } if(A==2) l.rgb=mix(l.rgb,l.rgb*vTint.rgb*2.2*(1.+.25*pl.x),l.a);
  if(B>=0&&w>.02){ skin(B,p,G,px,py,sb,hb,lb); float m=smoothstep(-.18,.18,(w-.5)*1.5+(hb.x-h.x)*.6*(1.-abs(2.*w-1.))); s=mix(s,sb,m); h=mix(h,hb,m); l=mix(l,lb,m); A=m>.5?B:A; w=m; } else w=0.;
  if(A==4) l.rgb*=bed; if(fin!=14){ alb=l.rgb;
    // Whole walls differ: some still dark steel, some pale with silt, a few bright with fresh rust.
    if(fin!=20&&!wood){ float y=dot(alb,vec3(.3,.59,.11)); alb=mix(alb,vec3(y)*(fin==19?vec3(1.04,1.,.88):vec3(.93,1.,.93)),.30+.45*smoothstep(-.35,.45,broad+.3*mid)); alb*=mix(.42,1.12,smoothstep(-.45,.40,.8*broad+.6*mid)); alb=mix(alb,alb*vec3(1.9,.92,.45),smoothstep(.28,.55,(rusty-1.)*.3+nz(p*vec3(.55,.22,.55)+31.,83u)+.35*fine)*.75*(B==4?1.-w:1.)); }
    if(steel){ float bare=hang*(1.-w)*min(rusty,1.); alb*=mix(vec3(1.),vec3(.62,.47,.37),bare); s*=1.-.55*bare; }                 // bare plates between the runs are nearly black
    if(fin==19){ float y=dot(alb,vec3(.3,.59,.11)); alb=pale?mix(y*vec3(1.14,1.13,.88)*1.6,y*vec3(1.30,.95,.64),smoothstep(-.24,.16,nz(p*vec3(3.4,1.1,3.4),64u)+.45*fine)*.9):mix(alb*.95,y*mix(vec3(2.6,.72,.17),vec3(2.45,.95,.24),smoothstep(-.25,.3,nz(p*2.1,68u)+.3*fine)),fresh?mix(.40,.96,smoothstep(-.30,.12,nz(p*3.3,67u)+.3*fine)):.06+.40*smoothstep(.05,.45,nz(p*1.3,64u)+.4*broad)); alb*=.72+.5*smoothstep(-.4,.4,nz(p*vec3(5.,1.1,5.),66u)); if(fresh) alb=mix(alb*1.6,y*vec3(1.5,1.55,1.3)*1.4,smoothstep(.55,.9,up+.5*nz(p*7.,65u))*.8); }
    if(fin==15){ alb=mix(mix(alb,vec3(.21,.12,.05)*(.6+.9*fine)*mix(.45,1.,h.y),.7),alb*vec3(.75,1.10,.92),smoothstep(0.,.4,nz(p*4.3,69u)+.3*fine)*.7); s*=.28; }
    if(kept>0.) alb=mix(alb,alb*vec3(1.02,.76,.40),stain*kept*.75);
    if(fin==17) alb*=.85; if(fin==13) alb*=vTint.rgb*vec3(7.6,12.9,23.5);      // timber takes the paint of the ship
    alb*=(1.+.25*pl.x*(1.-w))*(1.-.55*pl.y*(1.-w*.6)); alb*=mix(.30,1.,h.y); n=normalize(n-(s-G*dot(s,G))); alb=mix(alb,alb*vec3(1.5,.72,.42),rim*.8); }
  }
#ifdef WRECK_NEAR
  // Grains of every surface in one place: the compiler of Direct3D writes out each call of a function as long as this in full.
  if(skForm[A].w>.5) { vec3 v=-normalize(vPos); grains(A,p,px,py,vec3(dot(v,wX.xyz),dot(v,wY.xyz),dot(v,wZ.xyz)),alb,n); }
#endif
  if(fin<30&&fin!=20){ float g=wHow.y*smoothstep(.02,.30,mid*.7+fine*.4+broad*.6+.12); vec3 life=mix(vec3(.20,.17,.10),vec3(.30,.13,.09),smoothstep(-.1,.3,nz(p*1.7,61u))); life=mix(life,vec3(.42,.38,.30),smoothstep(.18,.42,nz(p*4.1,62u))); alb=mix(alb,life*(1.+.8*fine)*mix(.4,1.,h.y),g*.8); }
  if(fin==20) toBed(p,G,px,py,mid,fine,alb,n);
  alb=max(alb,vec3(.002)); }
)";
    // Light falls through what is eaten away: the same edge as in wreckSurface(), without its finest teeth.
    static constexpr const char* kCast=R"(
in vec3 vAt; in float vWorn;
float nz(vec3 p,uint s){ return noisy(ivec3(0),p,s); }
void main(){ if(vWorn>.5&&vWorn*1.5-.75>nz(vAt*1.1,95u)*.55+nz(vAt*3.7,96u)*.36) discard; }
)";
    static constexpr const char* kSheet=R"(
layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks;
void main(){ vec3 c,n; float g; wreckSurface(c,n,g); o=vec4(c,wAt.w+vAt.y); vec3 N=wX.xyz*n.x+wY.xyz*n.y+wZ.xyz*n.z; N=wTurn[0].xyz*N.x+wTurn[1].xyz*N.y+wTurn[2].xyz*N.z; oMarks=wZ.w>.5?vec4(N*.5+.5,1.):vec4(0.); }
)";
    static constexpr const char* kLit=R"(
layout(location=0) out vec4 o;
void main(){ vec3 c,n; float g; wreckSurface(c,n,g); vec3 G=normalize(vNormal); if(!gl_FrontFacing) G=-G; G=wX.xyz*G.x+wY.xyz*G.y+wZ.xyz*G.z; vec3 N=wX.xyz*n.x+wY.xyz*n.y+wZ.xyz*n.z, up=wY.xyz, S=aTo.xyz; float mu=dot(up,S), ao=mix(.45,1.,vTint.w>19.5?1.:smoothstep(-.5,2.5,vAt.y));
  vec3 all=airSunAt(aSize.x,mu), E=all*(1.-wHow.z)*(dot(G,S)>-.1?wreckShade(vPos,G):0.); vec3 L=c*(E*max(dot(N,S),0.)+all*max(mu,0.)*wHow.z*(.55+.45*dot(N,up))*ao+airSky(mu)*(.6+.4*dot(N,up))*ao)*.3183; if(g>0.) L+=g*E*pow(max(dot(N,normalize(S-normalize(vPos))),0.),36.)*.02;
  o=vec4(rtsEncodeScene(L),1.); }
)";
};

} // namespace genesis::world

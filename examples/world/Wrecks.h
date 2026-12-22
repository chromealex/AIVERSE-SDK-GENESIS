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
//   wrecks.askModel=[](const std::string& name) {...};      later  wrecks.model(dev, name, bytes, size);     models/<name>.glb, whole
//
// Add it before the sea. Water thin enough to see a whole ship is Sea::thin().
#include "../planet/Json.h"
#include "../planet/Seabed.h"
#include "Volume.h"
#include "Waves.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace genesis::world {

class Wrecks final : public Layer {
public:
    struct Hooks {
        /// GLSL that knows the air in the axes of the scene (airGlsl of Air.h, textures from slot 0) and
        /// float wreckShade(vec3 place, vec3 normal): 1 in the sun. bind() sets its textures and blocks; U0 is ours.
        std::string glsl; int textures=0; std::function<void(gfx::Device&, const Frame&)> bind;
    };
    struct Part { std::string model; Vec up, side, bow; double eye[3]{}, look[3]{}; };      // axes: port, up, bow in the body's
    struct Place { std::string id, name, kind; Vec at; double depth=0; int rank=0; std::vector<Part> parts; };

    explicit Wrecks(Hooks h) : h_(std::move(h)) {}
    std::function<void(const std::string&)> askModel;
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
                for (int c=0;c<3;++c) { a.eye[c]=j.number(s+"eye."+std::to_string(c)); a.look[c]=j.number(s+"look."+std::to_string(c)); }
                q.parts.push_back(std::move(a));
            }
            places_.push_back(std::move(q));
        }
    }
    const std::vector<Place>& places() const { return places_; }
    std::vector<planet::Seabed::Deep> deeps() const {
        std::vector<planet::Seabed::Deep> d; for (const auto& p:places_) if (!p.parts.empty()) d.push_back({p.at,p.depth}); return d;
    }
    /// Where a diver looks at a part from, metres from the body's centre. False when there is nothing to dive to.
    bool view(const std::string& id, int part, Vec& eye, Vec& look) {
        for (const auto& p:places_) if (p.id==id) {
            if (part<0 || std::size_t(part)>=p.parts.size()) return false;
            const Part& a=p.parts[std::size_t(part)]; const Vec o=a.up*(bed_-p.depth);
            eye=o+a.side*a.eye[0]+a.up*a.eye[1]+a.bow*a.eye[2]; look=o+a.side*a.look[0]+a.up*a.look[1]+a.bow*a.look[2];
            ask(a.model); return true;
        }
        return false;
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

    /// A model came: a GLB of tools/places/wrecks.py. False when it is broken.
    bool model(gfx::Device& dev, const std::string& name, const std::uint8_t* bytes, std::size_t size) {
        Hull h; std::vector<Point> points; std::vector<std::uint32_t> index;
        h.state=read(bytes,size,points,index,h) ? Hull::Ready : Hull::Lost;
        if (h.state==Hull::Ready) {
            gfx::BufferDesc b; b.size=points.size()*sizeof(Point); b.data=points.data(); b.label="wreck"; h.points=dev.createBuffer(b);
            b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); h.index=dev.createBuffer(b); h.count=std::uint32_t(index.size());
        }
        free(dev,hulls_[name]); hulls_[name]=std::move(h);
        return hulls_[name].state==Hull::Ready;
    }
    /// For a check without a video card: triangles of a model, 0 when it does not open; the length of its hull in metres.
    static std::size_t count(const std::uint8_t* bytes, std::size_t size, double& length) {
        Hull h; std::vector<Point> p; std::vector<std::uint32_t> i; if (!read(bytes,size,p,i,h)) return 0;
        float lo=1e9f, hi=-1e9f; for (const auto& q:p) { lo=std::min(lo,q.at[2]); hi=std::max(hi,q.at[2]); }
        length=hi-lo; return i.size()/3;
    }
    /// How bright the lamps of the diver should be (Undersea::torch) so many metres from a hull: full from afar, never a white spot on the plates.
    static double torch(double metres) { return std::clamp(metres*metres*.12,.8,8.); }
    void lost(const std::string& name) { hulls_[name].state=Hull::Lost; }

    bool init(gfx::Device& dev) override {
        const std::string vs=std::string(kPlaceGlsl)+kBlock+kVertex, look=std::string(kBlock)+kNoiseGlsl+kFinish, lit=h_.glsl+look+kLit, sheet=look+kSheet;
        const auto make=[&](const std::string& f, int textures, int blocks, const char* label, int kind) {
            const std::string v=(kind==2 ? "#define WRECK_CAST\n" : "")+vs;      // the sun's map is flat: no place() there
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=textures; s.uniformSlots=blocks; s.label=label;
            gfx::PipelineDesc p; p.shader=dev.createShader(s); if (!p.shader.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return gfx::PipelineHandle{}; } shaders_.push_back(p.shader);
            p.stride=sizeof(Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label=label; p.attrCount=3;
            p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,16}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,20};
            if (kind==1) { p.colorFormat=gfx::PixelFormat::RGBA16F; p.colorAttachmentCount=2; p.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            if (kind==2) { p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(p); if (!h.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return h; };
        lit_=make(lit,h_.textures,3,"wrecks",0); bare_=make(sheet,0,1,"wrecks sheet",1); cast_=make("void main() {}\n",0,1,"wrecks shadow",2);
        return lit_.valid() && bare_.valid() && cast_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override { if (f.body==body_) choose(f); }
    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override {
        if (f.body!=body_) return;
        choose(f);              // this pass comes before prepare()
        draw(dev,f,bare_,clip,false);
    }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_) draw(dev,f,cast_,f.sunClip,false); }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body==body_) draw(dev,f,lit_,f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(),true);
    }
    /// To the points of the hulls that are drawn, not to the boxes around them: one swims between a funnel and a mast.
    double nearest(int body, Vec eye, double) override {
        double best=1e300; if (body!=body_) return best;
        for (const auto& s:shown_) {
            const Vec r=eye-s.at; const double p[3]={planet::dot(r,s.part->side),planet::dot(r,s.part->up),planet::dot(r,s.part->bow)};
            for (const auto& q:s.hull->skin) { const double x=p[0]-q[0], y=p[1]-q[1], z=p[2]-q[2]; best=std::min(best,x*x+y*y+z*z); }
        }
        return best<1e299 ? std::max(std::sqrt(best)*.7,.05) : best;
    }
    bool roams(int body) const override { return body==body_ && !shown_.empty(); }
    double ready() const override { return wanted_ ? double(wanted_-waiting_)/wanted_ : 1; }
    int hulls() const { return int(shown_.size()); }
    void shutdown(gfx::Device& dev) override {
        for (auto& [n,h]:hulls_) free(dev,h);
        hulls_.clear(); shown_.clear();
        for (auto* p:{&lit_,&bare_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear();
    }

private:
    static constexpr double kAsk=2e4, kDrawn=2500;      // metres: a model is asked for, a hull is drawn at all
    struct Point { float at[3], rise; std::uint8_t normal[4], tint[4]; };      // rise: metres above the keel along the plates of a hull, 0 elsewhere; normal.w: number of the finish
    struct Hull { enum State { Asked, Ready, Lost } state=Asked; gfx::BufferHandle points, index; std::uint32_t count=0; double radius=1; std::vector<std::array<float,3>> skin; };
    struct Shown { const Place* place; const Part* part; const Hull* hull; Vec at; };
    struct Uniforms { float clip[16]; float4 x, y, z, at, how, turn[3]; };

    static void free(gfx::Device& dev, Hull& h) { if (h.points.valid()) dev.destroyBuffer(h.points); if (h.index.valid()) dev.destroyBuffer(h.index); h.points={}; h.index={}; }
    Hull* ask(const std::string& name) {
        const auto [i,fresh]=hulls_.try_emplace(name);
        if (fresh && askModel) askModel(name);
        return &hulls_[name];       // the answer may have come at once
    }
    void choose(const Frame& f) {
        shown_.clear(); wanted_=waiting_=0;
        if (planet::length(f.eye)-bed_>kAsk) return;
        const Vec look=Lens::of(f).z*-1;
        for (const auto& p:places_) for (const auto& a:p.parts) {
            const Vec at=a.up*(bed_-p.depth), to=at-f.eye; const double d=planet::length(to);
            if (d>kAsk) continue;
            const Hull* h=ask(a.model); ++wanted_; waiting_+=h->state==Hull::Asked;
            if (h->state!=Hull::Ready || d>kDrawn || d-h->radius>sight_ || planet::dot(to,look)<-h->radius) continue;
            shown_.push_back({&p,&a,h,at});
        }
        std::sort(shown_.begin(),shown_.end(),[&](const Shown& a, const Shown& b) { return planet::length(a.at-f.eye)<planet::length(b.at-f.eye); });
    }
    void draw(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, bool lit) const {
        if (shown_.empty() || !pipe.valid()) return;
        dev.setPipeline(pipe); if (lit && h_.bind) h_.bind(dev,f);
        const auto rise=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); };
        for (const auto& s:shown_) {
            Uniforms u{}; std::copy(clip.m,clip.m+16,u.clip);
            const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
            u.x=axis(s.part->side,f.unit); u.y=axis(s.part->up,2*std::tan(double(f.camera.fovY)*.5)/f.height); u.z=axis(s.part->bow,normals_ ? 1 : 0); u.at=axis(s.at-f.eye,-s.place->depth);
            // Mud settles on what looks up, less where currents run; life needs light and what falls from it.
            const double z=s.place->depth; u.how={float(.85-.10*rise(100,1500,z)),float(1-rise(60,420,z)),float(std::min(1-.78*std::exp(-z*.018),.6)),0};
            for (int c=0;c<3;++c) u.turn[c]=pack(f.turn[c]);
            dev.setUniforms(0,&u,sizeof(u)); dev.setVertexBuffer(s.hull->points); dev.setIndexBuffer(s.hull->index); dev.drawIndexed(s.hull->count);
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
                const auto first=std::uint32_t(points.size()); const double finish=j.number(m+"finish");
                for (std::size_t i=0;i<at.count;++i) {
                    Point q; double r=0, v[3], l=0;
                    for (int c=0;c<3;++c) { q.at[c]=float(at.at(i,c)*s[c]+t[c]); r+=double(q.at[c])*q.at[c]; v[c]=up.at(i,c)/s[c]; l+=v[c]*v[c]; }
                    for (int c=0;c<3;++c) { q.normal[c]=byte(v[c]/std::sqrt(std::max(l,1e-12))*127+128); q.tint[c]=byte(std::sqrt(j.number(m+"tint."+std::to_string(c),.1))*255); }
                    q.rise=at.step>=8 && at.type==5122 ? float(at.at(i,3)*s[0]) : 0; q.normal[3]=byte(finish); q.tint[3]=255; hull.radius=std::max(hull.radius,std::sqrt(r));
                    if (i%41==0 && q.at[1]>.6f) hull.skin.push_back({q.at[0],q.at[1],q.at[2]});
                    points.push_back(q);
                }
                for (std::size_t i=0;i<ix.count;++i) { const double v=ix.at(i,0); if (v>=double(at.count)) return false; index.push_back(first+std::uint32_t(v)); }
            }
        }
        return !index.empty();
    }

    Hooks h_; int body_=-1; double bed_=6371000, sight_=900; bool normals_=false;
    std::vector<Place> places_; std::map<std::string,Hull> hulls_; std::vector<Shown> shown_; int wanted_=0, waiting_=0;
    gfx::PipelineHandle lit_, bare_, cast_; std::vector<gfx::ShaderHandle> shaders_; std::string error_;

    // x.w: metres in a unit; y.w: a pixel at one metre; z.w: the sheet takes normals, turned by wTurn into the axes of the body; at.w: height of the bed over the sea; how: mud, growth, share of the daylight that water sends from all sides
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 wClip; vec4 wX,wY,wZ,wAt,wHow,wTurn[3]; };\n";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 aAt; layout(location=1) in vec4 aNormal; layout(location=2) in vec4 aTint; out vec3 vAt,vNormal,vPos; out vec4 vTint; out float vRise;
void main(){ vAt=aAt.xyz; vRise=aAt.w; vNormal=(aNormal.xyz*255.-128.)/127.; vTint=vec4(aTint.rgb*aTint.rgb,aNormal.w*255.); vPos=wAt.xyz+wX.xyz*aAt.x+wY.xyz*aAt.y+wZ.xyz*aAt.z;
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
in vec3 vAt,vNormal,vPos; in vec4 vTint; in float vRise;
float nz(vec3 p,uint s){ return noisy(ivec3(0),p,s); }
float fb(vec3 p,uint s,float foot){ float a=0.,w=.55,f=1.; for(int i=0;i<5;i++){ float k=smoothstep(.7,.2,f*foot); if(k<=0.) break; a+=w*k*nz(p*f+float(i)*7.3,s+uint(i)); w*=.55; f*=2.13; } return a; }
vec3 bump(vec3 n,vec3 p,float f,float amount,float foot,uint s){ float w=amount*smoothstep(.45,.12,f*foot); if(w<=0.) return n; vec3 q=p*f+17.; const float e=.08; float c=nz(q,s); vec3 g=vec3(nz(q+vec3(e,0.,0.),s)-c,nz(q+vec3(0.,e,0.),s)-c,nz(q+vec3(0.,0.,e),s)-c)/e; return normalize(n-(g-n*dot(g,n))*w); }
// Plates of a riveted hull: strakes 1.83 m high that lie over each other in turn, nine metres long, frames showing through where the steel has
// thinned, two rows of rivets along every seam. x: shade of the plate, y: how close a seam is, z: metres under the seam above.
vec3 plates(inout vec3 n,float foot){
  float h=1.83, r=vRise/h, row=floor(r), fy=r-row, outer=mod(row,2.), b=vAt.z/9.1+row*.37, col=floor(b), fz=b-col; vec3 T=normalize(vec3(0.,0.,1.)-n*n.z), B=normalize(cross(n,T)); if(B.y<0.) B=-B;
  float tone=nz(vec3(row*1.7+.3,col*2.3+.6,.5),71u), w=max(.02,foot*.7), low=fy*h, high=(1.-fy)*h, side=min(fz,1.-fz)*9.1, near=min(low,high);
  float step_=exp(-pow(near/w,2.))*min(1.,.02/foot); n=normalize(n+B*((outer>.5?1.:-1.)*(high<low?1.:-1.)*step_*.45)+T*(tone*.05)+B*(nz(vec3(col*3.1,row*2.7,.2),72u)*.05));
  float frame=vAt.z/.91; n=normalize(n+T*sin(6.2832*frame)*.075*smoothstep(.6,.2,foot)*(.5+nz(vec3(vAt.z*.12,row,3.),73u)));
  float seam=max(smoothstep(w*2.,0.,near-.01),smoothstep(w*2.,0.,side-.01)*.8)*clamp(.035/foot,.12,1.);
  float k=smoothstep(.030,.010,foot); if(k>0.) { vec2 q=near<side?vec2(vAt.z,near):vec2(vRise,side); float line=q.y<.115?.075:.155; vec2 c=vec2((fract(q.x/.10+(line>.1?.5:0.))-.5)*.10,q.y-line); float d=length(c)/.024;
    if(d<1.) { vec3 X=near<side?T:B, Y=near<side?(high<low?-B:B):(fz<.5?T:-T); n=normalize(n+(X*c.x+Y*c.y)/.024*.9*k); } else seam=max(seam,k*.35*smoothstep(1.7,1.,d)); }
  return vec3(tone,seam,high); }
void wreckSurface(out vec3 alb,out vec3 n,out float gloss){
  n=normalize(vNormal); if(!gl_FrontFacing) n=-n; vec3 p=vAt; int fin=int(vTint.w+.5); float foot=length(vPos)*wY.w, up=n.y; alb=vTint.rgb; gloss=0.;
  float broad=fb(p*.13,11u,foot*.13), mid=fb(p*.9,23u,foot*.9), fine=fb(p*6.,37u,foot*6.), runs=fb(p*vec3(1.7,.16,1.7),41u,foot*1.7)*(1.-abs(up));
  vec3 pl=vec3(0.,0.,9.); if(vRise>.05&&(fin==10||fin==11)) pl=plates(n,foot);
  // Curtains of rusticles: ribs that hang from the seams, thick in places and gone in others.
  float hang=1.-smoothstep(.5,.95,abs(up)), thick=hang*smoothstep(-.25,.25,broad+.6*mid+.35*exp(-pl.z*1.3)-.12), rib=0.; vec3 c=p*vec3(5.5,.42,5.5)+mid*.6; if(thick>0.&&foot<.12) { rib=1.-abs(nz(c,81u))*2.2; float e=.10, g=(1.-abs(nz(c+vec3(0.,0.,e),81u))*2.2-rib)/e, gx=(1.-abs(nz(c+vec3(e,0.,0.),81u))*2.2-rib)/e, m=smoothstep(.12,.03,foot)*thick; vec3 q=vec3(gx,0.,g); n=normalize(n-(q-n*dot(q,n))*.34*m); }
  vec3 rust=mix(vec3(.034,.022,.017),vec3(.118,.064,.036),smoothstep(-.45,.5,mid+.6*broad)); rust=mix(rust,vec3(.245,.135,.066),smoothstep(.12,.6,runs+.5*fine)*.65); rust=mix(rust,vec3(.024,.017,.015),smoothstep(.12,.5,-runs-.35*fine)*.7);
  rust=mix(rust,vec3(.235,.185,.125),smoothstep(.02,.45,nz(p*vec3(.7,.35,.7)+9.,82u)+.4*fine)*.5); rust=mix(rust,mix(vec3(.050,.026,.016),vec3(.235,.128,.060),clamp(rib,0.,1.)),thick*.6); rust*=(1.+.55*fine)*(1.+.35*pl.x)*(1.-.62*pl.y);
  if(fin==10||fin==17){ alb=rust*(fin==17?.72:1.); n=bump(n,p,1.6,.20,foot,3u); n=bump(n,p*vec3(1.,.35,1.),7.,.22,foot,4u); n=bump(n,p,26.,.20,foot,5u); }
  else if(fin==11){ float worn=smoothstep(-.05,.22,mid*.8+runs*.8+fine*.45+broad*.5-.10+.45*pl.y+.25*exp(-pl.z*2.)); alb=mix(alb*(.78+.5*fine+.25*runs),rust,worn*.92); n=bump(n,p,5.,.10+.16*worn,foot,4u); n=bump(n,p,26.,.05+.16*worn,foot,5u); }
  else if(fin==12){ float b=p.x/.13, l=abs(fract(b)-.5), k=smoothstep(.5,.15,fwidth(b)); alb=mix(vec3(.105,.075,.050),vec3(.17,.13,.09),.5+.6*nz(vec3(floor(b)*3.1,p.y*.2,p.z*.35),51u))*(1.+.5*fine); alb*=1.-.75*k*smoothstep(.40,.47,l); alb=mix(alb,rust*.8,smoothstep(.18,.40,mid)); n=bump(n,p*vec3(1.,1.,.15),18.,.20,foot,6u); }
  else if(fin==13){ alb=mix(vec3(.085,.052,.028),vec3(.20,.135,.075),.5+.55*mid+.35*nz(p*vec3(9.,9.,.5),52u))*(1.+.4*fine); n=bump(n,p*vec3(1.,1.,.12),14.,.18,foot,6u); }
  else if(fin==14){ alb=mix(alb*.55,alb*.30,smoothstep(-.1,.4,mid))*(1.+.4*fine); gloss=.5; n=bump(n,p,9.,.10,foot,4u); }
  else if(fin==15){ alb=mix(vec3(.060,.092,.072),vec3(.16,.115,.055),smoothstep(-.2,.3,mid+fine*.5)); alb=mix(alb,rust,smoothstep(.0,.3,runs+.4*fine)*.7); gloss=.2; }
  else if(fin==16){ alb=vec3(.0025); }
  else if(fin==18){ alb=vec3(.10,.075,.05)*(1.+.6*fine); }
  else if(fin==19){ alb=mix(vec3(.050,.026,.016),vec3(.225,.118,.054),smoothstep(-.4,.45,nz(p*vec3(7.,1.3,7.),83u)+.5*fine)); n=bump(n,p*vec3(1.,.5,1.),17.,.30,foot,5u); }
  else if(fin==20){ alb=vTint.rgb*(1.+.2*fine+.15*mid); n=bump(n,p,2.3,.16,foot,7u); n=bump(n,p,11.,.12,foot,8u); }
  if(fin!=16&&fin!=20){ float g=wHow.y*smoothstep(.02,.30,mid*.7+fine*.4+broad*.6+.12); vec3 life=mix(vec3(.20,.17,.10),vec3(.30,.13,.09),smoothstep(-.1,.3,nz(p*1.7,61u))); life=mix(life,vec3(.42,.38,.30),smoothstep(.18,.42,nz(p*4.1,62u))); alb=mix(alb,life*(1.+.8*fine),g*.8);
    float s=wHow.x*smoothstep(.42,.93,n.y+.30*mid+.16*fine-(fin==12?.75:.45)*smoothstep(-.12,.22,broad+.8*mid+.3*fine)); alb=mix(alb,vec3(.235,.200,.150)*(1.+.25*fine),s*.88); gloss*=1.-s; }
  alb=max(alb,vec3(.002)); }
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

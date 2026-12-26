#pragma once
// Life of the streets for Cities.h: cars, people, furniture, signs, wires. Models and pictures are made by tools/street, who stands where is
// decided by examples/planet/Street.h in the workers; what moves is moved here. Light, shadow and haze are the scene's own: nothing is baked.
//
//   models(dev, bytes, size)            town/street/things.bin: 'GST2', tools/street/pack.py
//   picture(dev, i, side, rgba)         town/street/<i>.webp: look and form, one over the other
//   begin(); add(stand, centre) ...; draw(dev, f, Pass)     the same list three times: shadow, opaque, glass
#include "Etc.h"
#include "TownLight.h"
#include "../planet/Drivers.h"
#include "Ground.h"
#include "Volume.h"
#include <array>
#include <cstring>
#include <functional>
#include <vector>

namespace genesis::world {

class Street {
public:
    static constexpr int kPictures=town::kStreetPictures, kDetails=4, kLot=128;
    enum Pass { Cast, Solid, Clear, Under, Sparks }; static constexpr int kBeams=12;
    int side=1024;                                  // of a picture; 512 on a phone
    bool packed=false;                              // pictures come as Etc.h says
    double seconds=0;
    /// The ground as this frame draws it, a height over the radius along a direction; Ground::Floor. Without it everybody stands where the worker put them.
    std::function<bool(Vec, double&, Vec*)> floor;

    const std::string& error() const { return error_; }
    bool ready() const { return points_.valid(); }
    bool lacks(int i) const { return !(has_>>i&1); }

    bool init(gfx::Device& dev, const std::string& shared) {
        const auto fail=[&](const char* what) { error_=std::string(what)+": "+dev.lastError(); return false; };
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+TownLight::glsl(6,7)+shared+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kShadowGlsl+shared+kBlock+kFragment, c=std::string(kBlock)+kCast,
            g=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock+kUnderVertex, h=std::string(AIVERSE_GLSL_FRAME)+kUnder, q=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock+kSparkVertex, w=std::string(AIVERSE_GLSL_FRAME)+kSpark;
        gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=5; d.textureSlots=8; d.label="Street"; shader_=dev.createShader(d); if (!shader_.valid()) return fail("street");
        d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.uniformSlots=1; d.textureSlots=0; d.label="Street, shadow"; castShader_=dev.createShader(d); if (!castShader_.valid()) return fail("street: shadow");
        d.glslVertex=g.c_str(); d.glslFragment=h.c_str(); d.uniformSlots=2; d.label="Street, under things"; underShader_=dev.createShader(d); if (!underShader_.valid()) return fail("street: under things");
        d.glslVertex=q.c_str(); d.glslFragment=w.c_str(); d.label="Street, lamps of cars"; sparkShader_=dev.createShader(d); if (!sparkShader_.valid()) return fail("street: lamps of cars");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=20; p.indexType=gfx::IndexType::UInt16; p.attrCount=5; p.label="Street";
        for (int i=0;i<5;++i) p.attrs[i]={std::uint32_t(i),i==3 ? gfx::VertexFormat::UByte4N : gfx::VertexFormat::UByte4,std::uint32_t(4*i)};
        pipe_=dev.createPipeline(p); p.cull=gfx::CullMode::None; openPipe_=dev.createPipeline(p); p.cull=gfx::CullMode::Back; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; clearPipe_=dev.createPipeline(p);
        p.shader=castShader_; p.blend=gfx::BlendMode::Opaque; p.depthWrite=true; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; castPipe_=dev.createPipeline(p);
        gfx::PipelineDesc u; u.shader=underShader_; u.indexType=gfx::IndexType::UInt16; u.cull=gfx::CullMode::None; u.blend=gfx::BlendMode::Premultiplied; u.depthWrite=false; u.stride=4; u.attrs[0]={0,gfx::VertexFormat::UByte4,0}; u.attrCount=1; u.label="Street, under things"; underPipe_=dev.createPipeline(u); u.shader=sparkShader_; u.label="Street, lamps of cars"; sparkPipe_=dev.createPipeline(u);
        if (!pipe_.valid() || !openPipe_.valid() || !clearPipe_.valid() || !castPipe_.valid() || !underPipe_.valid() || !sparkPipe_.valid()) return fail("street: pipelines");
        const std::uint8_t corner[16]={0,0,0,0,1,0,0,0,0,1,0,0,1,1,0,0}; const std::uint16_t two[6]={0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=sizeof corner; b.data=corner; quad_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=sizeof two; b.data=two; quadIndex_=dev.createBuffer(b);
        return quad_.valid() && quadIndex_.valid();
    }
    bool models(gfx::Device& dev, const std::uint8_t* p, std::size_t size) {
        if (points_.valid()) return true;
        std::uint32_t n=0; if (size<8 || std::memcmp(p,"GST2",4)) return false; std::memcpy(&n,p+4,4); if (n!=town::kThings || size<8+n*44u) return false;
        const auto* h=p+8; const auto* d=h+n*44; std::vector<std::uint8_t> points, index; kinds_.assign(n,{});
        for (std::uint32_t i=0;i<n;++i,h+=44) { auto& k=kinds_[i]; std::memcpy(k.size,h,12); for (int l=0;l<kDetails;++l) { std::uint32_t c[2]; std::memcpy(c,h+12+8*l,8); const std::size_t a=c[0]*std::size_t(20), b=(c[1]*std::size_t(2)+3)&~std::size_t(3); if (std::size_t(p+size-d)<a+b) return false;
            k.part[l]={std::uint32_t(index.size()/2),c[1],std::int32_t(points.size()/20)}; points.insert(points.end(),d,d+a); index.insert(index.end(),d+a,d+a+b); d+=a+b; } }
        gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=points.size(); q.data=points.data(); points_=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.size=index.size(); q.data=index.data(); index_=dev.createBuffer(q);
        return points_.valid() && index_.valid();
    }
    /// rgba: side x side of look, then of form.
    bool picture(gfx::Device& dev, int layer, const std::uint8_t* rgba, std::size_t size) {
        if (layer<0 || layer>=kPictures) return false;
        if (packed) {
            if (!stack_.on()) stack_.start(side,kPictures);
            if (!stack_.put(layer,rgba,size)) return false;
            has_|=1u<<layer; const bool all=has_==(1u<<kPictures)-1; if (!stack_.due(seconds,all)) return true;
            gfx::TextureHandle t[2]{look_,form_}; const bool good=stack_.build(dev,seconds,t,"street, packed"); look_=t[0]; form_=t[1];
            if (all) stack_.stop(); if (!good) error_="street: pictures"; return good;
        }
        if (size!=std::size_t(side)*std::size_t(side)*8) return false;
        if (!look_.valid()) {
            int levels=1; while (side>>levels) ++levels;
            gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture2DArray; t.width=t.height=side; t.arrayLayers=kPictures; t.mipLevels=levels; t.label="street, look"; look_=dev.createTexture(t); t.label="street, form"; form_=dev.createTexture(t);
            gfx::TextureViewDesc v; v.dimension=t.dimension; v.mipLevelCount=levels; v.arrayLayerCount=kPictures; view_[0]=dev.createTextureView(look_,v); view_[1]=dev.createTextureView(form_,v);
            gfx::SamplerDesc s; s.maxAnisotropy=8; sampler_=dev.createSampler(s);
        }
        for (int i=0;i<2;++i) {
            const std::size_t half=size/2; std::vector<std::uint8_t> a(rgba+std::size_t(i)*half,rgba+std::size_t(i+1)*half);
            for (int level=0, n=side;n;++level,n/=2) {
                gfx::TextureUploadDesc u; u.mipLevel=level; u.arrayLayer=layer; u.width=u.height=n; u.rowPitchBytes=n*4; u.data=a.data(); if (!dev.updateTextureRegion(i ? form_ : look_,u)) { error_="street: pictures"; return false; }
                if (n==1) break; const auto m=std::size_t(n), q=m/2; std::vector<std::uint8_t> b(q*q*4); for (std::size_t y=0;y<q;++y) for (std::size_t x=0;x<q;++x) for (std::size_t c=0;c<4;++c) b[(y*q+x)*4+c]=std::uint8_t((a[(2*y*m+2*x)*4+c]+a[(2*y*m+2*x+1)*4+c]+a[((2*y+1)*m+2*x)*4+c]+a[((2*y+1)*m+2*x+1)*4+c]+2)/4); a=std::move(b);
            }
        }
        has_|=1u<<layer; return true;
    }

    /// The pictures of names for the boards of the shops (layer 10), for the shader of the houses.
    bool named() const { return has_>>10&1; }
    void names(gfx::Device& dev, int slot, gfx::TextureHandle other) const { if (look_.valid()) etcBind(dev,slot,look_,view_[0],sampler_); else dev.setTexture(slot,other); }

    struct Eye {
        const Frame& f; aiverse::render::mat4 v; float th, as, k; double zoom;
        explicit Eye(const Frame& frame) : f(frame), v(frame.camera.view()), th(std::tan(frame.camera.fovY*.5f)*1.15f), as(float(frame.width)/float(frame.height)), k(float(1/frame.unit)), zoom(.45/std::tan(frame.camera.fovY*.5)) {}
    };
    /// What is in sight, once a frame. heap: by kind and detail.
    void begin(const Frame& f) { const auto up=f.toSceneAxis(planet::normalize(f.eye)); dusk_=std::clamp((.05f-(up.x*f.sun.x+up.y*f.sun.y+up.z*f.sun.z))/.12f,0.f,1.f); dusk_*=dusk_*(3-2*dusk_); if (heap_.size()!=kinds_.size()) heap_.resize(kinds_.size()); for (auto& k:heap_) for (auto& l:k) l.clear(); for (auto& l:cast_) l.clear(); cast_.resize(kinds_.size()); under_.clear(); sparks_.clear(); beams_.clear(); }
    void add(const Frame& f, Vec centre, const std::vector<town::Stand>& stands) {
        const Eye e(f); const Vec c=centre-f.eye;
        for (const auto& s:stands) if (s.kind<kinds_.size()) one(e,c+Vec{s.at[0],s.at[1],s.at[2]},Vec{s.ahead[0]/127.,s.ahead[1]/127.,s.ahead[2]/127.},Vec{s.up[0]/127.,s.up[1]/127.,s.up[2]/127.},s.kind,s.paint,std::uint8_t(s.up[3]),std::uint8_t(s.ahead[3]),0);
    }
    /// Somebody's shoes on the ground.
    void tread(const float* at, const float* ahead, const float* up, float size) { if (ready()) under_.push_back({-1,{{at[0],at[1],at[2],.34f},{ahead[0],ahead[1],ahead[2],size},{up[0],up[1],up[2],.24f},{0,0,0,.95f}}}); }
    /// Who moves: the cars of town::Drivers, each on its wheels on the ground that is drawn, on a bridge on its deck.
    void drive(const Frame& f, const town::Drivers& all) {
        const Eye e(f); all.each([&](const town::Drivers::Pose& p) { const auto paint=coat(p.name,p.body,p.kit); one(e,p.at-f.eye,p.ahead,p.up,p.body,paint.data(),std::uint8_t(p.name>>9),p.kit,p.roll,1|p.lights<<1|(p.deck ? kDeck : 0)); });
    }
    /// The nearest cars shine for true: `car` takes place and direction of their lamps for carLight() of Cities.h, two rows each. The others get
    /// a pool on the road. Once a frame after everybody has been added.
    void shine(float4* car, int most) {
        std::sort(beams_.begin(),beams_.end(),[](const Beam& a, const Beam& b) { return a.far<b.far; });
        for (std::size_t i=0;i<std::size_t(most);++i) { if (i>=beams_.size() || beams_[i].far>150) { car[2*i]=car[2*i+1]={0,0,0,0}; continue; } const auto& b=beams_[i]; car[2*i]={b.at[0],b.at[1],b.at[2],b.brake ? 2.f : 1.f}; car[2*i+1]={b.ahead[0],b.ahead[1],b.ahead[2],b.length}; }
        for (std::size_t i=0;i<beams_.size();++i) if (beams_[i].under>=0 && (i>=std::size_t(most) || beams_[i].far>150)) under_[std::size_t(beams_[i].under)].one.more[2]+=32;
    }
    /// Sets a thing on the ground that is drawn. points: 1 the middle, 2 both ends, 4 the wheels. ahead and top follow the slope.
    void seat(const Frame& f, Vec& e, Vec& ahead, Vec& top, double length, double wide, int points) const {
        if (!floor) return; const auto on=[&](Vec p, Vec& o) { const Vec d=planet::normalize(f.eye+p); double h=0; if (!floor(d,h,nullptr)) return false; o=d*(f.radius+h)-f.eye; return true; };
        if (points==1) { on(e,e); return; } const Vec fore=planet::normalize(ahead), left=planet::normalize(planet::cross(top,fore)); Vec a, b, c, d; const Vec x=fore*(length*(points==2 ? .5 : .30)), y=left*(wide*.42);
        if (points==2) { if (!on(e+x,a) || !on(e-x,b)) return; e=(a+b)*.5; ahead=planet::normalize(a-b); top=planet::normalize(planet::cross(ahead,left)); return; }
        // Ground out of sight is not drawn: a wheel there stands on the slope under the others, or a car would drop at the edge of the picture.
        const Vec want[4]{e+x+y,e+x-y,e-x+y,e-x-y}; Vec* const got[4]{&a,&b,&c,&d}; bool has[4]; int one=-1; for (int i=0;i<4;++i) if ((has[i]=on(want[i],*got[i]))) one=i; if (one<0) return;
        if (!has[0] || !has[1] || !has[2] || !has[3]) { double h=0; Vec n; floor(planet::normalize(f.eye+want[one]),h,&n); for (int i=0;i<4;++i) if (!has[i]) { const Vec up=planet::normalize(f.eye+want[i]); *got[i]=want[i]+up*(planet::dot(*got[one]-want[i],n)/std::max(planet::dot(up,n),.2)); } }
        e=(a+b+c+d)*.25; ahead=planet::normalize(a+b-c-d); top=planet::normalize(planet::cross(ahead,planet::normalize(a+c-b-d)));
    }
    /// The check of the wheels: how far each wheel of the cars in sight is from the ground that is drawn; cars on bridges left out. After drive().
    struct Gaps { int wheels=0, over=0; double sum=0, worst=0; };            // metres; over: more than 2 cm
    Gaps gaps(const Frame& f, const town::Drivers& all) const {
        Gaps o; if (!floor) return o; std::vector<Vec> decks; all.each([&](const town::Drivers::Pose& p) { if (p.deck) decks.push_back(p.at-f.eye); });
        const auto back=[&](const float* v) { return f.turn[0]*double(v[0])+f.turn[1]*double(v[1])+f.turn[2]*double(v[2]); };
        for (std::size_t k=0;k<town::Lamp && k<heap_.size();++k) for (const auto& l:heap_[k]) for (const auto& c:l) {
            const Vec e=back(c.at)*f.unit, fore=back(c.ahead), up=back(c.up), side=planet::cross(up,fore); if (std::any_of(decks.begin(),decks.end(),[&](Vec d) { return planet::length(d-e)<2.5; })) continue;
            for (const int i:{-1,1}) for (const int j:{-1,1}) { const Vec p=f.eye+e+fore*(kinds_[k].size[0]*.30*i)+side*(kinds_[k].size[1]*.42*j); double h=0; if (!floor(planet::normalize(p),h,nullptr)) continue; const double g=std::fabs(planet::length(p)-f.radius-h); ++o.wheels; o.over+=g>.02; o.sum+=g; o.worst=std::max(o.worst,g); }
        }
        return o;
    }
    static std::array<std::uint8_t,3> coat(std::uint32_t s, int kind, int kit) {
        static constexpr std::uint8_t kPaint[12][3]{{222,222,219},{206,207,206},{18,19,21},{28,29,32},{36,38,41},{92,96,102},{120,124,128},{160,163,166},{30,46,80},{98,22,34},{60,104,146},{84,72,54}};
        const float white=town::chance(s^0x6b); const auto* p=kPaint[kind==town::Bus || (kind>=town::Van && white<.7f) ? 0 : int(town::chance(s^0x33)*12)]; std::array<std::uint8_t,3> o{p[0],p[1],p[2]};
        if (kind==town::Bus) { static constexpr std::uint8_t kBus[town::kKits][3]{{214,170,40},{86,150,120},{36,84,160},{216,216,212},{206,200,180},{168,24,26},{214,160,30},{60,120,170}}; o={kBus[kit&7][0],kBus[kit&7][1],kBus[kit&7][2]}; }
        for (auto& v:o) { const float x=v/255.f, l=x<=.04045f ? x/12.92f : std::pow((x+.055f)/1.055f,2.4f); v=std::uint8_t(std::lround(std::sqrt(std::clamp(l,.004f,.8f))*255)); } return o; }
    std::size_t sparks() const { return sparks_.size(); }
    std::size_t triangles() const { std::size_t n=0; for (std::size_t i=0;i<heap_.size();++i) for (int l=0;l<kDetails;++l) n+=heap_[i][std::size_t(l)].size()*kinds_[i].part[l].count/3; return n; }

    /// shared: the block of Cities.h in slot 3; bind: the sun's frame and the air from slot 1.
    template <class Bind> void draw(gfx::Device& dev, const Frame& f, Pass pass, const void* shared, std::size_t sharedSize, Bind&& bind) {
        if (!points_.valid() || heap_.empty()) return;
        Block b{}; std::memcpy(b.clip,f.sunClip.m,sizeof b.clip); b.more={float(f.unit),float(2*std::tan(f.camera.fovY*.5)/f.height),pass==Clear ? 1.f : 0.f,has_==(1u<<kPictures)-1 ? 1.f : 0.f};
        if (pass==Under) {
            if (under_.empty()) return; b.more.z=dusk_; dev.setPipeline(underPipe_); bind(); dev.setVertexBuffer(quad_); dev.setIndexBuffer(quadIndex_);
            for (std::size_t at=0;at<under_.size();at+=kLot) { const auto n=std::min<std::size_t>(kLot,under_.size()-at); for (std::size_t i=0;i<n;++i) { b.one[i]=under_[at+i].one; if (under_[at+i].kind<0) continue; const auto& s=kinds_[std::size_t(under_[at+i].kind)].size; b.one[i].at[3]=s[0]; b.one[i].up[3]=std::min(s[1],s[2]*1.6f); b.one[i].more[3]=std::min(1.f,s[2]/.9f); } dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(6,0,0,std::uint32_t(n)); }
            return;
        }
        if (pass==Sparks) {
            if (sparks_.empty()) return; b.more.z=float(1/std::tan(f.camera.fovY*.5)); b.more.w=float(f.width)/float(f.height); dev.setPipeline(sparkPipe_); bind(); dev.setVertexBuffer(quad_); dev.setIndexBuffer(quadIndex_);
            for (std::size_t at=0;at<sparks_.size();at+=kLot) { const auto n=std::min<std::size_t>(kLot,sparks_.size()-at); std::copy_n(sparks_.begin()+std::ptrdiff_t(at),n,b.one); dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(6,0,0,std::uint32_t(n)); }
            return;
        }
        if (pass!=Cast && !look_.valid()) return;
        const auto use=[&](gfx::PipelineHandle p) { dev.setPipeline(p); if (pass!=Cast) { bind(); for (int i=0;i<2;++i) if (const auto t=i ? form_ : look_; t.valid()) etcBind(dev,4+i,t,view_[i],sampler_); dev.setUniforms(3,shared,sharedSize); } };
        use(pass==Cast ? castPipe_ : pass==Clear ? clearPipe_ : pipe_); bool open=false;
        dev.setVertexBuffer(points_); dev.setIndexBuffer(index_);
        const auto lot=[&](std::size_t kind, int l, std::size_t n) { if (!n) return; dev.setUniforms(0,&b,sizeof b); const auto& m=kinds_[kind].part[l]; if (m.count) dev.drawIndexed(m.count,m.first,m.base,std::uint32_t(n)); };
        for (std::size_t i=0;i<kinds_.size();++i) for (int l=0;l<(pass==Clear ? 1 : kDetails);++l) {
            if (pass==Clear && !clear(i)) continue; std::size_t n=0;
            // Through the clear windows of a near car one sees the inner side of its body.
            if (const bool in=pass==Solid && clear(i) && l==0 && !heap_[i][0].empty(); in!=open) { open=in; use(in ? openPipe_ : pipe_); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); }
            if (pass==Cast) { const auto& s=kinds_[i].size; const double far=std::max({s[0],s[1],s[2]})*1.2+1+(int(i)==town::Wire ? 70 : 0); for (const auto& c:cast_[i]) if (c.detail==l && f.falls(c.one.at,far)) { b.one[n++]=c.one; if (n==kLot) lot(i,l,n), n=0; } }
            else for (const auto& o:heap_[i][std::size_t(l)]) { b.one[n++]=o; if (n==kLot) lot(i,l,n), n=0; }
            lot(i,l,n);
        }
    }
    /// The pictures go, lacks() asks for them again; the models are small.
    void rest(gfx::Device& dev) {
        for (auto& v:view_) if (v.valid()) { dev.destroyTextureView(v); v={}; } for (auto* t:{&look_,&form_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        if (sampler_.valid()) { dev.destroySampler(sampler_); sampler_={}; } has_=0; stack_.stop();
    }
    void shutdown(gfx::Device& dev) {
        for (auto* b:{&points_,&index_,&quad_,&quadIndex_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&pipe_,&openPipe_,&clearPipe_,&castPipe_,&underPipe_,&sparkPipe_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&shader_,&castShader_,&underShader_,&sparkShader_}) if (s->valid()) { dev.destroyShader(*s); *s={}; }
        rest(dev); kinds_.clear(); heap_.clear();
    }
private:
    static constexpr int kDeck=64;
    /// roll: metres a car has gone, for its wheels; rides: 1 under way, its lamps are on after dark, 2 it brakes, 4 and 8 it turns right or left, kDeck on a bridge. The lights of a signal follow the same clock as the cars.
    void one(const Eye& eye, Vec e, Vec ahead, Vec top, int kind, const std::uint8_t* paint, int seed, int kit, double roll, int rides=0) {
        const auto& f=eye.f; const auto& v=eye.v; const auto& m=kinds_[std::size_t(kind)]; const double far=std::sqrt(planet::dot(e,e)), size=std::max({m.size[0],m.size[1],m.size[2]}), ends=std::min(60+size*95,460.)*std::max(eye.zoom,.6);
        const double grown=1-std::clamp((far-ends)/(ends*.15),0.,1.); if (grown<=0) return;
        const bool wire=kind==town::Wire; const float span=wire ? paint[0]*.25f : 0;
        const auto o0=f.toSceneAxis(e); const float z=-(v.at(2,0)*o0.x+v.at(2,1)*o0.y+v.at(2,2)*o0.z), x=std::fabs(v.at(0,0)*o0.x+v.at(0,1)*o0.y+v.at(0,2)*o0.z), y=std::fabs(v.at(1,0)*o0.x+v.at(1,1)*o0.y+v.at(1,2)*o0.z), reach=float(size)*1.2f+1+span+(rides ? 22 : 0);
        const bool seen=z>-reach && x<z*eye.th*eye.as+reach*1.4f && y<z*eye.th+reach*1.4f, flat=kind==town::Manhole || kind==town::Grate || kind==town::TreeGrate, casts=!flat && far<90+size*8 && z>-40; if (!seen && !casts) return;
        if (!(rides&kDeck) && !wire) seat(f,e,ahead,top,m.size[0],m.size[1],kind<town::Lamp || flat ? 4 : 1); const auto o=f.toSceneAxis(e); rides&=15;
        const auto a=f.toSceneAxis(planet::normalize(ahead)), u=f.toSceneAxis(planet::normalize(top)); const double near=far/std::max(eye.zoom,.5)/std::clamp(size/4.,.35,2.); const int l=near<15 ? 0 : near<48 ? 1 : near<130 ? 2 : 3;
        float tint=float(paint[0]|paint[1]<<8|paint[2]<<16); if (kind==town::Signal || kind==town::SignalArm) { double t=std::fmod(seconds-(seed&1)*32.,64.); if (t<0) t+=64; tint=t<25 ? 3 : t<28 ? 2 : t<62.5 ? 1 : 1+256; }       // green, amber, red, red with amber
        One q{{o.x*eye.k,o.y*eye.k,o.z*eye.k,tint},{a.x,a.y,a.z,float(grown)},{u.x,u.y,u.z,float(kind)},{float(seed&255),float(kit),(l==0 ? 1.f : 0.f)+2.f*float(rides),float(std::fmod(roll,500.))}};
        int under=-1; if (seen) { heap_[std::size_t(kind)][std::size_t(l)].push_back(q); if ((far<70 && !flat && !wire && m.size[2]<4) || rides) under=int(under_.size()), under_.push_back({kind,q}); }
        if (rides && dusk_>0) {        // what the eye sees of its lamps: strong into the beam, a little from everywhere else
            const Vec up=planet::normalize(top), fore=planet::normalize(ahead), left=planet::cross(up,fore), look=e*(-1/std::max(far,1e-3)); const double half=m.size[0]*.5, wide=m.size[1]*.34, into=planet::dot(look,fore), over=std::max(planet::dot(look,up),0.); const bool pair=far<170;
            if (seen) for (const int side:{1,-1}) { const double c=into*side; if (c<-.25) continue; const double strong=side>0 ? .10+.16*over+.9*std::pow(std::max(c,0.),5.) : (.16+.10*over+.30*std::max(c,0.))*(rides&2 ? 2.6 : 1);
                for (int k=pair ? -1 : 0;k<=(pair ? 1 : 0);k+=2) { const Vec p=e+fore*(side>0 ? half-.10 : .22-half)+left*(k*wide)+up*(side>0 ? .68 : .80); const auto w=f.toSceneAxis(p); const float g=float(strong*(pair ? 1 : 1.5)*grown*dusk_); sparks_.push_back({{w.x*eye.k,w.y*eye.k,w.z*eye.k,side>0 ? .10f : .09f},{side>0 ? g : g,side>0 ? g*.90f : g*.045f,side>0 ? g*.74f : g*.02f,0},{0,0,0,0},{0,0,0,0}}); if (!pair) break; } }
            const auto w=f.toSceneAxis(e+fore*half+up*.68); if (z>-60) beams_.push_back({far,{w.x,w.y,w.z},{a.x,a.y,a.z},m.size[0],bool(rides&2),under}); }
        if (casts) cast_[std::size_t(kind)].push_back({std::min(l+1,3),q});
    }
    struct Part { std::uint32_t first=0, count=0; std::int32_t base=0; };
    struct Kind { float size[3]{}; Part part[kDetails]; };
    struct One { float at[4], ahead[4], up[4], more[4]; };           // more: seed, country, whether the glass is clear, share of the sky it hides
    struct Block { float clip[16]; float4 more; One one[kLot]; };
    struct Beam { double far; float at[3], ahead[3], length; bool brake; int under; }; struct Casts { int detail; One one; }; struct Below { int kind; One one; };
    static bool clear(std::size_t kind) { return kind<town::kThings && town::kGlazed[kind]; }
    std::vector<Kind> kinds_; std::vector<std::array<std::vector<One>,kDetails>> heap_; std::vector<std::vector<Casts>> cast_; std::vector<Below> under_; std::vector<One> sparks_; std::vector<Beam> beams_; float dusk_=0;
    gfx::BufferHandle points_, index_, quad_, quadIndex_; gfx::ShaderHandle shader_, castShader_, underShader_, sparkShader_; gfx::PipelineHandle pipe_, openPipe_, clearPipe_, castPipe_, underPipe_, sparkPipe_;
    EtcStack stack_; gfx::TextureHandle look_, form_; gfx::TextureViewHandle view_[2]; gfx::SamplerHandle sampler_; std::uint32_t has_=0; std::string error_;

    static constexpr const char* kBlock=R"(
struct One { vec4 at, ahead, up, more; };
layout(std140) uniform U0 { mat4 cClip; vec4 cMore; One cOne[128]; };
vec3 set(One c,vec3 p){ return p.x*c.ahead.xyz+p.y*cross(c.up.xyz,c.ahead.xyz)+p.z*c.up.xyz; }
float two(float lo,float hi){ float v=lo+hi*256.; return v-65536.*step(32768.,v); }
// A plate is as long and as high as the country has them; a wire as long as its span.
vec3 metres(One c,vec4 a,vec4 b,vec4 uv){ vec3 v=vec3(two(a.x,a.y),two(a.z,a.w),two(b.x,b.y))*.001; vec2 t=vec2(uv.x+uv.y*256.,uv.z+uv.w*256.)/65535.;
  if(c.up.w>32.5&&c.up.w<33.5){ float span=mod(c.at.w,256.)*.25; v.z-=(1.-4.*v.x*v.x)*span*span*.0011; v.x*=span; }
  if(b.z>4.5&&b.z<5.5&&t.y>.01&&c.up.w<7.5){ float x=t.x*16.-8., r=t.y, a=-c.more.w/r; vec2 d=vec2(v.x-x,v.z-r); v.x=x+d.x*cos(a)-d.y*sin(a); v.z=r+d.x*sin(a)+d.y*cos(a); }
  if(b.z>9.5&&b.z<10.5&&c.more.y>2.5&&c.more.y<4.5){ float s=sign(v.x); v.y+=(t.x-.5)*s*.21; v.z-=(t.y-.5)*.045; }
  return v; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_made; layout(location=4) in vec4 a_uv;
void main(){ One c=cOne[gl_InstanceID]; gl_Position=cClip*vec4(c.at.xyz+set(c,metres(c,a_at,a_made,a_uv)*c.ahead.w)/cMore.x,1.); }
)";
    static constexpr const char* kUnderVertex=R"(
layout(location=0) in vec4 a_at; out vec2 v_at; flat out vec4 v_size; flat out vec2 v_night;
void main(){ One c=cOne[gl_InstanceID]; vec2 half2=vec2(c.at.w,c.up.w)*.5; vec2 side=a_at.xy*2.-1.; v_at=side*(half2+.45); v_night=vec2(c.more.z>31.5?cMore.z:0.,24.); if(v_night.x>0.) v_at=vec2(side.x>0.?half2.x+24.:v_at.x-2.5,side.y*7.); v_size=vec4(half2,c.more.w,c.ahead.w); vec3 p=c.at.xyz+set(c,vec3(v_at,.03))/cMore.x; gl_Position=u_viewProj*vec4(place(p*.9995),1.); }
)";
    // The sky that a thing takes from the ground beneath and beside it, and what the lamps of a car on its way lay on the road ahead.
    static constexpr const char* kUnder=R"(
in vec2 v_at; flat in vec4 v_size; flat in vec2 v_night; layout(location=0) out vec4 o_color;
void main(){ vec2 q=abs(v_at)-v_size.xy*.92; float d=length(max(q,0.))+min(max(q.x,q.y),0.); float dark=.62*v_size.z*v_size.w*(1.-smoothstep(-.35,.42,d)); vec3 beam=vec3(0.);
  if(v_night.x>0.){ float x=v_at.x-v_size.x; if(x>0.) for(int i=0;i<2;++i){ float y=v_at.y-(i<1?-.68:.68)*v_size.y/.9, w=.34*x+.35; beam+=vec3(1.,.92,.78)*smoothstep(.3,4.5,x)*exp(-x/6.5-y*y/(w*w)); } beam*=.16*v_night.x*v_size.w*(1.-smoothstep(v_night.y*.6,v_night.y,x)); float back=-v_at.x-v_size.x; if(back>-.2) beam+=vec3(1.,.05,.02)*.05*v_night.x*exp(-back*1.1-v_at.y*v_at.y*.8); }
  o_color=vec4(rtsEncodeScene(beam),dark); }
)";
    // A lamp as the eye sees it: a hot middle no smaller than a pixel, a halo about it. Adds light, hides nothing.
    static constexpr const char* kSparkVertex=R"(
layout(location=0) in vec4 a_at; out vec2 v_at; flat out vec4 v_glow;
void main(){ One c=cOne[gl_InstanceID]; float far=max(length(c.at.xyz)*cMore.x,.5), least=far*cMore.y*1.25, core=max(c.at.w,least), wide=core+min(.10+far*.004,.9)+least; v_at=(a_at.xy*2.-1.)*wide/core; v_glow=vec4(c.ahead.xyz*mix(1.,pow(c.at.w/core,.55),.75),wide/core);
  gl_Position=u_viewProj*vec4(place(c.at.xyz*(1.-min(.25/far,.2))),1.); gl_Position.xy+=(a_at.xy*2.-1.)*wide*cMore.z/far*vec2(1./cMore.w,1.)*gl_Position.w; }
)";
    static constexpr const char* kSpark=R"(
in vec2 v_at; flat in vec4 v_glow; layout(location=0) out vec4 o_color;
void main(){ float d=length(v_at), rim=1.-smoothstep(v_glow.w*.55,v_glow.w,d); o_color=vec4(rtsEncodeScene(v_glow.rgb*(5.*exp(-d*d*1.6)+.35/(1.+d*d))*rim),0.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_made; layout(location=2) in vec4 a_n; layout(location=3) in vec4 a_color; layout(location=4) in vec4 a_uv;
out vec3 v_pos; out vec3 v_n; out vec3 v_at; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_color; out vec2 v_uv; flat out vec4 v_paint; flat out vec4 v_more; flat out vec4 v_what; flat out vec3 v_x; flat out vec3 v_y; out vec2 v_town; out vec4 v_back;
void main(){ One c=cOne[gl_InstanceID]; vec3 m=metres(c,a_at,a_made,a_uv); vec2 e=vec2(two(a_n.x,a_n.y),two(a_n.z,a_n.w))/32767.; vec3 n=vec3(e,1.-abs(e.x)-abs(e.y)); if(n.z<0.) n.xy=(1.-abs(n.yx))*mix(vec2(-1.),vec2(1.),step(0.,n.xy));
  v_at=m; v_n=set(c,normalize(n)); v_uv=vec2(a_uv.x+a_uv.y*256.,a_uv.z+a_uv.w*256.)/65535.; v_color=a_color; v_what=vec4(a_made.z,a_made.w,c.up.w,c.ahead.w); v_more=c.more; v_x=c.ahead.xyz; v_y=cross(c.up.xyz,c.ahead.xyz);
  float k=c.at.w; v_paint=vec4(mod(k,256.),mod(floor(k/256.),256.),floor(k/65536.),0.)/255.; v_pos=c.at.xyz+set(c,m*c.ahead.w)/cMore.x; float dist=length(v_pos)*cMore.x, mu=dot(sUp.xyz,aTo.xyz);
  v_sun=airSunAt(max(length(v_pos*cMore.x+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(v_pos),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(v_pos),1.);
  { vec3 q=townAt(v_pos*cMore.x), w=townWay(v_n); v_town=vec2(1.); v_back=vec4(0.); float k=townKnown(q); if(k>0.){ v_town=mix(vec2(1.),vec2(townFree(q+vec3(0.,.3,0.),townWay(aTo.xyz),.5,200.),townSky(q,vec3(0.,1.,0.),.5)),k); v_back=townBounce(q,w); v_back.rgb+=townLamps(q,w)*v_back.a; } } }
)";
    static constexpr const char* kFragment=R"(
uniform highp sampler2DArray tex4; uniform highp sampler2DArray tex5;
in vec3 v_pos; in vec3 v_n; in vec3 v_at; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_color; in vec2 v_uv; flat in vec4 v_paint; flat in vec4 v_more; flat in vec4 v_what; flat in vec3 v_x; flat in vec3 v_y; in vec2 v_town; in vec4 v_back;
layout(location=0) out vec4 o_color;
// What stands around a street, as polished things show it: houses with rows of windows up to a broken skyline, the sky over them, the road below.
float gNight=0.;
vec3 around(vec3 re,vec3 up,vec3 sky,vec3 low,float sunUp,float blur){
  float h=dot(re,up); vec3 side=re-up*h; vec3 e=normalize(cross(vec3(.31,.2,.93),up)); vec2 a=vec2(dot(side,e),dot(side,cross(up,e))); vec2 way=a/max(length(a),1e-3); float turn=atan(way.y,way.x)*2.546;       // sixteen houses around
  float id=floor(turn), top=.20+.34*hash(vec2(id,3.7)); vec3 wall=mix(vec3(.42,.38,.32),vec3(.30,.27,.25),hash(vec2(id,9.1)))*(sky*.42+low*.7);
  vec2 w=vec2(fract(turn)*6.,h*22.); vec2 g=abs(fract(w)-.5); float soft=.06+blur; float pane=(1.-smoothstep(.22-soft,.22+soft,g.x))*(1.-smoothstep(.30-soft,.30+soft,g.y))*step(.02,h); wall*=1.-.72*pane*(1.-min(blur*2.,1.));
  // After dark: windows with somebody at home, a lamp by every second house.
  if(gNight>0.){ wall+=gNight*pane*step(.60,hash(vec2(id*7.+floor(w.x),floor(w.y))))*mix(vec3(1.,.58,.24),vec3(1.,.86,.66),hash(vec2(id,floor(w.y))))*.55*(1.-min(blur*2.,1.)); vec2 l=vec2((fract(turn*.5)-.5)*1.6,h-.24); float d2=dot(l,l), wide2=.0006+blur*blur*.25; low+=gNight*vec3(1.,.70,.40)*.05; wall+=gNight*vec3(1.,.70,.40)*(.0045/(wide2+d2)*exp(-d2*18.)+.035); }
  vec3 air=sky*mix(1.45,.85,clamp(h,0.,1.)); if(gNight>0.) air+=gNight*vec3(1.,.70,.40)*.0045/(.0006+blur*blur*.25+dot(vec2((fract(turn*.5)-.5)*1.6,h-.24),vec2((fract(turn*.5)-.5)*1.6,h-.24)))*exp(-max(h-.24,0.)*9.); vec3 c=mix(wall,air,smoothstep(top-.01-blur*.5,top+.01+blur*.5,h)); return mix(low*.75,c,smoothstep(-.02-blur,.03+blur,h)); }
void main(){
  float made=floor(v_what.x+.5), layer=floor(v_what.y+.5), kind=floor(v_what.z+.5), seed=v_more.x/255., dist=length(v_pos)*cMore.x, foot=dist*cMore.y;
  vec3 up=sUp.xyz, v=-normalize(v_pos), n=normalize(v_n), color=v_color.rgb*v_color.rgb, glow=vec3(0.); float rough=v_color.a, metal=0., coat=0., lamp=0., mu=dot(up,aTo.xyz), night=nightAt(mu)*sMore.x, clear=1.; gNight=night;
  bool pass=cMore.z>.5, shell=made>.5&&made<3.5; vec3 paint=v_paint.rgb*v_paint.rgb;
  if(shell){
    bool inside=dot(n,v)<-.2; vec4 look=texture(tex4,vec3(v_uv,layer)), form=texture(tex5,vec3(v_uv,layer)); bool glass=form.a<.5&&mod(v_more.z,2.)>.5;
    if(pass!=glass) discard; if(pass&&inside) discard;
    if(inside){ n=-n; color=vec3(.03,.031,.033); rough=.9; }
    else {
      vec2 d=(form.rg-.5)*1.4*(1.-smoothstep(.02,.05,foot)); vec3 U=made<2.5?v_x:v_y*sign(v_at.y), V=made>1.5&&made<2.5?v_y*sign(v_at.y):up; n=normalize(n-U*d.x-V*d.y);
      coat=look.a; color=mix(look.rgb*look.rgb,paint,coat); rough=form.b<.70?form.b/.68:.05; lamp=form.b<.70?0.:(form.b-.70)/.28; if(form.a<.5) { color=vec3(.012,.013,.014); rough=.03; }
      // Dust of the road: from the sills up, behind the wheels, in every corner; none on glass that is wiped.
      float dirt=seed*seed, low2=smoothstep(.95,.18,v_at.z); float spot=grain(vec2(v_at.x*9.+seed*50.,v_at.z*14.+v_at.y*3.),4096.); float dust=clamp(low2*low2*(.25+1.1*dirt)*(.45+.9*spot)+.10*dirt*n.y,0.,.85)*step(.5,form.a);
      color=mix(color,vec3(.17,.15,.125),dust); coat*=1.-dust; rough=mix(rough,.85,dust*.9); }
  } else {
    if(made>3.5&&made<4.5){ if(!pass&&mod(v_more.z,2.)>.5) discard; if(!pass) color=vec3(.02); rough=min(rough,.06); } else if(pass) discard;
    if(made>4.5&&made<5.5){ if(v_color.r>.3) metal=.55; else color*=.9+.3*hash(vec2(floor(atan(n.y,n.x)*9.),1.)); color=mix(color,vec3(.12,.105,.088),.35*seed); }
    if(made>5.5&&made<6.5){ if(rough>.95){ color=paint; coat=1.; rough=.25; } else metal=step(.1,color.g); }
    if(made>6.5&&made<7.5) lamp=.8; if(made>7.5&&made<8.5){ lamp=.6; }
    if(made>9.5&&made<11.5){ float l=layer; vec2 uv=v_uv; if(made<10.5){ float row=min(v_more.y,7.)*8.+floor(seed*7.99); uv=vec2((mod(row,4.)+clamp(v_uv.x,.01,.99))*.25,(floor(row*.25)+clamp(v_uv.y,.03,.97))/16.); l=8.; } else { float cells=floor(v_color.r*255.+.5); if(cells>1.5){ float tile=floor(v_paint.r*255.+.5); vec2 at=vec2(mod(tile,cells),floor(tile/cells)); uv=(at+clamp(v_uv,.01,.99))/cells; } } vec4 t=texture(tex4,vec3(uv,l)); color=t.rgb*t.rgb; rough=.35; glow=color*step(.5,v_color.a)*step(10.5,made)*night*1.6; if(t.a<.5) discard; }
    if(made>14.5&&made<15.5) { float which=floor(v_uv.x*8.+.5), state=floor(v_paint.r*255.+.5), amber=v_paint.g; float on=which<.5?night:which<1.5?step(state,1.5):which<2.5?step(1.5,state)*step(state,2.5)+step(.002,amber):which<3.5?step(2.5,state):which<4.5?step(1.5,state):step(state,1.5);
      glow=color*(which<.5?4.5*vec3(1.,.80,.55)*on:vec3(on*(.35*v_sky.g+.55*night+.02)*7.)); if(which>.5) color*=.05; }       // a lens without its lamp is dark glass
    if(kind>24.5&&kind<26.5) color*=1.4;       // iron that wheels have polished
    if(made>10.5&&made<11.5&&dot(n,v)<0.){ color=vec3(.30); glow=vec3(0.); }
    if(dot(n,v)<0.) n=-n;
  }
  if(aSeason.x>0.&&lamp<=0.&&!pass){ float lies=clamp(aSeason.x*(shell?.75:1.3)*smoothstep(.55,.9,dot(n,up)),0.,1.); color=snowed(color,n,up,shell?.55:1.); coat*=1.-lies; metal*=1.-lies; rough=mix(rough,.9,lies); }
  float nl=max(dot(n,aTo.xyz),0.), shade=sunShade(v_pos,n)*v_town.x, high=clamp(v_at.z,0.,3.), nu=dot(n,up);
  float open=mix(.42,1.,smoothstep(.0,.9,high+max(nu,0.)*.6)); if(made>11.5&&made<12.5) open*=.30; open*=v_town.y;
  vec3 low=v_sky*.16+v_sun*max(mu,0.)*.10; low=mix(low,v_back.rgb,v_back.a); vec3 day=v_sun*nl*smoothstep(-.02,.04,mu)*shade+v_sky*open*(.52+.48*nu)*.92+low*mix((1.-nu)*.6*open,1.,v_back.a); day+=vec3(1.,.66,.36)*night*.10*open*(1.-v_back.a);
  day+=vec3(1.,.68,.38)*night*(.10+.26*max(nu,0.)+.12*max(dot(n,normalize(v_y*sign(v_at.y+.001)+up*.8)),0.))*mix(open,1.,.4)*(1.-v_back.a)+torchOn(v_pos,n,n,cMore.x);       // the lamps of the street stand over it and at its sides
  if(night>0.) day+=carLight(v_pos*cMore.x,n)*night;
  float nv=max(dot(n,v),0.02); vec3 re=reflect(-v,n), h2=normalize(v+aTo.xyz); float nh=max(dot(n,h2),0.), fd=pow(1.-max(dot(h2,v),0.),5.), fe=pow(1.-nv,5.);
  float r=clamp(rough,.03,1.), a2=pow(max(r,.045),4.), k=nh*nh*(a2-1.)+1., spec=a2/(k*k*3.14159*4.*max(nl,.1))*nl*shade*step(0.,mu);
  vec3 f0=mix(vec3(.04),color,metal), env=around(re,up,v_sky,low,mu,r*.6)*mix(1.,.35,r)*open;
  vec3 c=color*(1.-metal)*day+(f0+(1.-f0)*fd)*v_sun*3.14159*min(spec,40.)+(f0+(max(vec3(1.-r),f0)-f0)*fe)*env*(1.-r*.75);
  if(coat>.01){ float a3=.00012, k3=nh*nh*(a3-1.)+1.; float s3=min(a3/(k3*k3*4.*max(nl,.1)),160.)*nl*shade; vec3 flake=color*pow(nh,24.)*v_sun*nl*shade*.9; c+=coat*((.04+.96*fe)*around(re,up,v_sky,low,mu,.03)*mix(open,1.,.6)+(.04+.96*fd)*v_sun*s3+flake); }
  if(lamp>0.){ vec4 bits=step(vec4(.5),mod(floor(v_more.z*vec4(.5,.25,.125,.0625)),2.)); float most=max(color.r,max(color.g,color.b)), least=min(color.r,min(color.g,color.b)); bool car=shell&&kind<7.5, front=v_at.x>0.;
    if(car&&front&&least>most*.6) glow+=vec3(1.,.93,.80)*lamp*(bits.x*(night*(2.5+26.*pow(max(dot(v,v_x),0.),5.))+.30*(1.-night)*v_sky.g)+.03*v_sky.g);        // low beam; by day the light of the day
    else if(car&&!front&&color.r>most*.99&&color.g<color.r*.5) glow+=vec3(1.,.028,.012)*lamp*(bits.x*night*1.7+bits.y*(4.5*night+1.6*v_sky.g)+.03*v_sky.g);
    else glow+=color*lamp*(night*2.2*(car?bits.x:1.)+.06);
    if(car&&(v_at.y>0.?bits.w:bits.z)>.5&&abs(v_at.y)>.45&&(!front||least>most*.6)&&fract(sMore.y*1.45+seed)<.52) glow=mix(glow,vec3(1.,.36,.02)*(5.*night+2.2*v_sky.g),step(.62,abs(v_at.y))*step(.4,lamp)); }
  if(pass){ float f=.04+.96*fe; vec3 e=around(re,up,v_sky,low,mu,.01); vec3 hot=v_sun*(.04+.96*fd)*min(.00006/pow(nh*nh*(.00006-1.)+1.,2.)*.25/max(nl,.1),300.)*nl*shade; vec3 g=e*min(f*1.25,1.)+hot; float a=clamp(.38+f*.62,0.,1.); a=made>3.5?clamp(.10+f*.8,0.,1.):a; o_color=vec4(rtsEncodeScene((g+vec3(.004,.005,.005)*v_sky)*v_left+v_haze*a),a); return; }
  o_color=vec4(rtsEncodeScene((c+glow)*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world

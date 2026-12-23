#pragma once
// The belts of small bodies: every known asteroid as dull dust from afar, single stones around the eye from near.
// One for the whole frame, like the sky, so the viewer calls it by itself:
//
//   belt.init(dev); belt.piece(dev, bytes, count, low, step, epoch);     // orbits-N.bin of examples/solar/small, unpacked
//   each frame:  unit from away(); belt.look(eye from the Sun, body, eye from it, radius, scene, unit, date, camera, width, height)
//   main pass, after the opaque ground:  belt.stones(dev, camera, w, h);  after the sky:  belt.dust(dev, camera, w, h)
//
// The dust is measured: a point stands where its asteroid is now. The stones are drawn: real neighbours are about a million
// kilometres apart, nobody would ever see two at once. thick() says when they are in sight, and the page must say so too.
// They keep their places around the body the eye flies with; a stone has its place, size, shape and turn from its cell.
#include "Blocks.h"
#include "Layer.h"
#include "Volume.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace genesis::world {

class Belt {
public:
    static constexpr double kAu=1.495978707e11;

    bool init(gfx::Device& dev) {
        const auto b=dev.info().backend;
        if ((b!=gfx::Backend::GLES3 && b!=gfx::Backend::GL33) || !dev.supports(gfx::PixelFormat::RGBA32F)) { error_="belt: this backend cannot draw it yet"; return false; }
        const std::string head=std::string(kPlaceGlsl)+blocks::kNoise+blocks::kShape+kBlock+kSurface;
        stoneShader_=shader(dev,"belt stones",head+kStoneV,head+kStoneF,1,1); dustShader_=shader(dev,"belt dust",std::string(kPlaceGlsl)+kDustBlock+kDustV,kDustF,2,1);
        if (!stoneShader_.valid() || !dustShader_.valid()) return false;
        gfx::PipelineDesc p; p.shader=stoneShader_; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrCount=1; p.stride=12; p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::Back; p.label="belt stones"; stonePipe_=dev.createPipeline(p);
        p={}; p.shader=dustShader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="belt dust"; dustPipe_=dev.createPipeline(p);
        const auto m=blocks::balls({6,5,4,3,2,1,0}); for (int i=0;i<kLods;++i) mesh_[i]=m.ranges[std::size_t(i)];
        gfx::BufferDesc d; d.type=gfx::BufferType::Index; d.size=m.index.size()*4; d.data=m.index.data(); d.label="belt triangles"; index_=dev.createBuffer(d);
        d.type=gfx::BufferType::Vertex; d.size=m.dirs.size()*4; d.data=m.dirs.data(); d.label="belt directions"; dirs_=dev.createBuffer(d);
        ok_=stonePipe_.valid() && dustPipe_.valid() && index_.valid() && dirs_.valid(); if (!ok_) error_="belt: "+dev.lastError();
        return ok_;
    }
    const std::string& error() const { return error_; }

    /// Bytes of orbits-N.bin, unpacked: n of every column of small.json.
    bool piece(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size, double low, double step, double epoch) {
        const std::size_t n=size/16; if (!ok_ || !n) return false;
        const auto u16=[&](std::size_t at) { return float(bytes[at]|bytes[at+1]<<8); };
        Piece p; p.count=std::uint32_t(n); const int rows=int((n+kDustWide-1)/kDustWide); std::vector<float> a(std::size_t(rows)*kDustWide*4), b(a.size());
        for (std::size_t i=0;i<n;++i) {
            std::uint32_t x; std::memcpy(&x,bytes+i*4,4); const double au=low*std::exp(step*x); const auto w=[&](std::size_t k) { return u16(n*4+(k*n+i)*2); };
            a[i*4]=float(au); a[i*4+1]=w(0)/65535; a[i*4+2]=w(1)/65535*float(planet::kPi); a[i*4+3]=w(2)/65536*6.2831853f;
            b[i*4]=w(3)/65536*6.2831853f; b[i*4+1]=w(4)/65536*6.2831853f; b[i*4+2]=float(bytes[n*14+i]&63); b[i*4+3]=float(bytes[n*15+i])/8;
        }
        gfx::TextureDesc t; t.width=kDustWide; t.height=rows; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="belt orbits"; t.data=a.data(); p.shape=dev.createTexture(t); t.data=b.data(); p.place=dev.createTexture(t);
        if (!p.shape.valid() || !p.place.valid()) return false;
        epoch_=epoch; pieces_.push_back(p); return true;
    }
    /// The orbits take 50 MB, so the page brings them only when they are to be seen.
    /// all: how many asteroids there will be; have(), want(): so many are here, so many the picture needs.
    void expect(double all) { all_=all; }
    double have() const { double n=0; for (const auto& p:pieces_) n+=p.count; return n; }
    double want() const { return want_; }
    /// Every frame, before dust(), with the seconds of the world: half a minute out of sight, and they go.
    void rest(gfx::Device& dev, double seconds) {
        if (want_>0 || seconds<seen_) seen_=seconds;
        want_=0; if (seconds-seen_<30 || all_<=0) return;
        for (auto& p:pieces_) { dev.destroyTexture(p.shape); dev.destroyTexture(p.place); }
        pieces_.clear();
    }

    /// How thick the belts are at a place, 0..1; metres from the Sun, axes of space.
    double thick(Vec sun) const {
        const double z=planet::dot(sun,ecliptic_[2])/kAu, x=planet::dot(sun,ecliptic_[0])/kAu, y=planet::dot(sun,ecliptic_[1])/kAu, r=std::hypot(x,y);
        const auto band=[&](double a, double b, double high) { return soft(a-.12*a,a,r)*(1-soft(b,b+.12*b,r))*std::exp(-z*z/(2*high*high)); };
        return std::max(band(2.1,3.35,.45),band(39,48,5.));
    }
    /// The gap to the nearest stone, metres: the scene takes its unit from it. As of the last look().
    double away() const { return away_; }
    /// The largest stone in the picture, seen from the eye; its radius, 0 when there is none.
    double largest(Vec& at) const { double best=0, a=0; for (const auto& l:lists_) for (const Stone& s:l) if (const double k=s.a/planet::length(s.at);k>best) { best=k; a=s.a; at=s.at; } return a; }
    double shown() const { return shown_; }     // 0..1: stones that are not real are in sight, the page says so
    int count() const { return count_; }

    /// eye: from the Sun, axes of space. body: the eye flies with it, own: the eye from its centre, radius: its size.
    void look(gfx::Device& dev, Vec eye, int body, Vec own, double radius, const Vec scene[3], double unit, double date, const aiverse::render::Camera& c, int width, int height) {
        for (int i=0;i<3;++i) scene_[i]=scene[i];
        eye_=eye; unit_=unit; date_=date; const double th=std::tan(c.fovY*.5), wide=th*width/std::max(height,1), tall=th*(1+std::fabs(c.lensShift.y)), side=wide*(1+std::fabs(c.lensShift.x)); pixel_=2*th/std::max(height,1); away_=1e30; count_=0;
        for (auto& l:lists_) l.clear();
        // Away from a body on its own road through the belt the stones are gone: they belong to its neighbourhood.
        const double far=planet::length(own), most=thick(eye-own)*(1-soft(2e9,8e9,far)); shown_=most;
        if (!ok_ || most<.02 || radius>6e5) { shown_=0; return; }
        const auto m=c.view(); Vec cam[3]; for (int i=0;i<3;++i) cam[i]=scene[0]*double(m.at(i,0))+scene[1]*double(m.at(i,1))+scene[2]*double(m.at(i,2));
        const double kx=std::sqrt(1+side*side), ky=std::sqrt(1+tall*tall);
        for (int k=0;k<kKinds;++k) {
            const double A=kLargest*std::pow(.5,k), cell=A*kApart, end=cell*kCells;
            // Each size has a lattice of its own place, or all their walls meet and a seam runs through the field.
            const Vec shift{cell*(.13+.37*k),cell*(.29+.23*k),cell*(.41+.31*k)}, q=(own+shift)*(1/cell);
            // The stones of the cells around stay the same until the eye enters the next cell: a tenth of the work of a frame.
            Cells& near=cells_[std::size_t(k)]; const Key key{std::int64_t(std::floor(q.x)),std::int64_t(std::floor(q.y)),std::int64_t(std::floor(q.z)),body,int(std::ceil(most*.4*65536)),radius};
            if (!(near.key==key)) { near.key=key; gather(near.stones,k,A,cell,shift,key); }
            for (const auto& [at,a,h]:near.stones) {
                const Vec p=at-own; const double d=planet::length(p), gap=d-a*1.25;
                if (gap<a*.4) continue;
                if (d>end) continue;
                away_=std::min(away_,gap); const double px=a/d/pixel_, fz=-planet::dot(cam[2],p), room=a*1.4;
                if (fz<-room || std::fabs(planet::dot(cam[0],p))-side*fz>room*kx || std::fabs(planet::dot(cam[1],p))-tall*fz>room*ky) continue;
                lists_[px>420 ? 0 : px>160 ? 1 : px>60 ? 2 : px>22 ? 3 : px>8 ? 4 : px>3 ? 5 : 6].push_back({p,a,h*0x9E3779B1u^h>>9,float(soft(.4,1.2,px)*(1-soft(.65,1,d/end)))});
            }
        }
        upload(dev);
    }

    /// sun: towards it, scene axes; light: its colour, linear. Inside the main pass, depth written.
    void stones(gfx::Device& dev, const aiverse::render::Camera& c, int w, int h, float3 sun, float3 light) {
        if (!count_) return;
        Block b{}; put(b.clip,c.proj(float(w)/float(h),dev.info().clipDepthZeroToOne)*c.view()); b.sun={sun.x,sun.y,sun.z,float(pixel_)}; b.light={light.x,light.y,light.z,float(date_-std::floor(date_/4096)*4096)};
        dev.setPipeline(stonePipe_); dev.setVertexBuffer(dirs_); dev.setIndexBuffer(index_); dev.setTexture(0,table_[at_]);      // one block only: the second slot keeps the engine's frame of the sun
        std::uint32_t first=0; for (int i=0;i<kLods;++i) { const auto n=std::uint32_t(lists_[std::size_t(i)].size()); if (n) { b.first[0]=std::int32_t(first); dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(mesh_[i].count,mesh_[i].first,0,n); } first+=n; }
    }
    /// After the sky, over it. strength: 0 hides it.
    void dust(gfx::Device& dev, const aiverse::render::Camera& c, int w, int h, float strength=1) {
        if (strength<=0) return;
        const double all=all_>0 ? all_ : have(), soon=strength*1.3+.05, room=pixels(); want_=std::min(room,all*std::min(1.,.04+4*soon*soon));
        if (pieces_.empty()) return;
        const double clear=strength, full=std::min(have(),all*std::min(1.,.04+4*clear*clear)); double left=std::min(full,room);
        strength*=float(std::clamp(std::pow(full/std::max(left,1.),.7),1.,4.5)); strength*=float(std::clamp(std::pow(1.6e6/all,.7),1.,4.5));     // a phone draws a part of them, the haze stays as bright
        Dust u{}; put(u.clip,c.proj(float(w)/float(h),dev.info().clipDepthZeroToOne)*c.view());
        for (int i=0;i<3;++i) { const Vec e=ecliptic_[i]; u.turn[i]={float(planet::dot(scene_[0],e)),float(planet::dot(scene_[1],e)),float(planet::dot(scene_[2],e)),0}; }
        const Vec e{planet::dot(eye_,ecliptic_[0])/kAu,planet::dot(eye_,ecliptic_[1])/kAu,planet::dot(eye_,ecliptic_[2])/kAu};
        u.eye={float(e.x),float(e.y),float(e.z),float(kAu/unit_)}; u.more={float(date_-epoch_),float(w)/float(h),2.f/float(h)*std::max(1.f,float(h)/1080.f),strength};
        dev.setPipeline(dustPipe_); dev.setUniforms(0,&u,sizeof u);
        // The brightest come first. Where the dust is a breath in a dark sky, the rest of it can not be told apart.
        for (const auto& p:pieces_) { if (left<1) break; dev.setTexture(0,p.shape); dev.setTexture(1,p.place); dev.draw(std::uint32_t(std::min(left,double(p.count)))*3); left-=p.count; }
    }
    void shutdown(gfx::Device& dev) {
        for (auto& p:pieces_) { dev.destroyTexture(p.shape); dev.destroyTexture(p.place); }
        for (auto& t:table_) if (t.valid()) dev.destroyTexture(t);
        for (auto* p:{&stonePipe_,&dustPipe_}) if (p->valid()) dev.destroyPipeline(*p);
        for (auto* s:{&stoneShader_,&dustShader_}) if (s->valid()) dev.destroyShader(*s);
        for (auto* b:{&index_,&dirs_}) if (b->valid()) dev.destroyBuffer(*b);
        *this=Belt{};
    }

private:
    /// As many points as the belt has pixels in the picture. Seen from the way to another star all of them, a million, fell into a few
    /// pixels, one over another, and the flight stood at six pictures a second there.
    double pixels() const {
        const double d=planet::length(eye_)/kAu, r=3.4; if (d<r*1.5 || pixel_<=0) return 1e12;
        const double wide=r/d/pixel_; return std::max(3000.,1.6*wide*wide);
    }
    // Ten sizes, each half the one before: from 24 km across the radius down to 50 m. A cell is kApart largest radii wide.
    static constexpr int kKinds=10, kLods=7, kWide=256, kDustWide=1024;
    static constexpr double kLargest=24000, kApart=40, kCells=12;
    struct Piece { gfx::TextureHandle shape, place; std::uint32_t count=0; };
    struct Stone { Vec at; double a; std::uint32_t id; float light; };
    struct Rock { Vec at; double a; std::uint32_t h; };
    struct Key { std::int64_t x=0, y=0, z=0; int body=-1, most=-1; double radius=0; bool operator==(const Key&) const = default; };
    struct Cells { Key key; std::vector<Rock> stones; };
    struct Block { float clip[16]; float4 sun, light; std::int32_t first[4]; };
    struct Dust { float clip[16]; float4 turn[3], eye, more; };

    static constexpr Vec ecliptic_[3]={{1,0,0},{0,.9174821,.3977772},{0,-.3977772,.9174821}};     // of J2000, in space
    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.0,1.0); return t*t*(3-2*t); }
    static void put(float* to, const aiverse::render::mat4& m) { for (int c=0;c<4;++c) for (int r=0;r<4;++r) to[c*4+r]=m.at(r,c); }
    gfx::ShaderHandle shader(gfx::Device& dev, const char* name, const std::string& v, const std::string& f, int textures, int uniforms) {
        gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=uniforms; d.label=name; const auto s=dev.createShader(d); if (!s.valid()) error_=std::string(name)+": "+dev.lastError(); return s;
    }
    static void gather(std::vector<Rock>& to, int k, double A, double cell, Vec shift, const Key& key) {
        to.clear(); constexpr std::int64_t n=std::int64_t(kCells);
        for (std::int64_t z=-n;z<=n;++z) for (std::int64_t y=-n;y<=n;++y) for (std::int64_t x=-n;x<=n;++x) {
            if (double(x*x+y*y+z*z)>(double(n)+1)*(double(n)+1)) continue;
            const std::uint32_t h=blocks::hash(std::uint32_t(key.x+x),std::uint32_t(key.y+y),std::uint32_t(key.z+z),std::uint32_t(500+k+key.body*32));
            if (int(h&0xffffu)>=key.most) continue;
            std::uint32_t s=h*0x9E3779B1u; s^=s>>15; const auto r=[&] { s=s*0x85EBCA77u+0x2F6E2B1u; return double((s^(s>>16))&0xffffu)/65536; };
            const double u0=r(), u1=r(), u2=r(); const Vec at=Vec{double(key.x+x)+u0,double(key.y+y)+u1,double(key.z+z)+u2}*cell-shift; const double a=A*(.5+.5*r());
            // Room for the body the eye came to, and nothing larger than it close by.
            const double from=planet::length(at); if (from<key.radius*3+a*4 || (a>key.radius*.6 && from<a*40)) continue;
            to.push_back({at,a,h});
        }
    }
    void upload(gfx::Device& dev) {
        std::size_t n=0; for (const auto& l:lists_) n+=l.size();
        count_=int(n); if (!n) return;
        const int rows=int((n+kWide-1)/kWide); data_.assign(std::size_t(rows)*kWide*8,0); float* v=data_.data();
        // Scene units from here on: a stone is placed by the eye, so floats are enough.
        for (const auto& l:lists_) for (const Stone& s:l) { const Vec p=s.at*(1/unit_); const float q[8]{float(planet::dot(scene_[0],p)),float(planet::dot(scene_[1],p)),float(planet::dot(scene_[2],p)),float(s.a/unit_),float(s.id&0xffffu),float(s.id>>16),s.light,float(s.a)}; std::copy(q,q+8,v); v+=8; }
        at_=(at_+1)%3; auto& t=table_[at_];
        if (high_[at_]<rows) { if (t.valid()) dev.destroyTexture(t); gfx::TextureDesc d; d.width=kWide*2; d.height=high_[at_]=std::max(16,rows*3/2); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="belt stones"; const std::vector<float> none(std::size_t(d.height)*kWide*8); d.data=none.data(); t=dev.createTexture(d); }
        if (!t.valid()) { count_=0; return; }
        dev.updateTexture(t,0,0,kWide*2,rows,data_.data(),kWide*2*16);
    }

    bool ok_=false; std::string error_;
    gfx::ShaderHandle stoneShader_, dustShader_; gfx::PipelineHandle stonePipe_, dustPipe_; gfx::BufferHandle index_, dirs_;
    blocks::Range mesh_[kLods]{};
    double all_=0, want_=0, seen_=0;
    std::vector<Piece> pieces_; std::array<std::vector<Stone>,kLods> lists_; std::vector<float> data_; std::array<Cells,kKinds> cells_;
    gfx::TextureHandle table_[3]; int high_[3]{}, at_=0, count_=0;
    Vec scene_[3]{{1,0,0},{0,1,0},{0,0,1}}, eye_;
    double unit_=1, date_=0, epoch_=0, pixel_=1e-3, away_=1e30, shown_=0;

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 uClip; vec4 uSun; vec4 uLight; ivec4 uFirst; };\n";    // uSun.w: angle of a pixel; uLight.w: days
    // Broken rock beaten round by craters, under a coat of its own dust.
    static constexpr const char* kSurface=R"(
mat3 turnOf(uint id,float days){ vec3 k=grad(hash(ivec3(int(id&0xffffu),int(id>>16),5),61u)); float h=r01(hash(ivec3(int(id&0xffffu),int(id>>16),6),62u)), a=6.2831853*fract(h+days*24./mix(4.,30.,fract(h*17.3))), s=sin(a), c=cos(a), o=1.-c; return mat3(c+k.x*k.x*o,k.y*k.x*o+k.z*s,k.z*k.x*o-k.y*s,k.x*k.y*o-k.z*s,c+k.y*k.y*o,k.z*k.y*o+k.x*s,k.x*k.z*o+k.y*s,k.y*k.z*o-k.x*s,c+k.z*k.z*o); }
// Depth of the craters along d, their slope. finest: a share of the radius that a pixel can tell.
float craters(vec3 d,uint id,float finest,inout vec3 slope,out float fresh){ float sum=0.; fresh=0.; float f=1.35; vec3 off=vec3(id>>3&127u,id>>10&127u,id>>17&127u);
  for(int o=0;o<8;o++){ float w=smoothstep(finest*1.2,finest*3.5,.3/f); if(w<=0.) break; vec3 x=d*f+off; x+=noised(x*2.3,uint(120+o)).yzw*.035+noised(x*6.1,uint(130+o)).yzw*.010; vec3 i=floor(x-.5);
    for(int n=0;n<8;n++){ vec3 c=i+vec3(n&1,n>>1&1,n>>2); uint h=hash(ivec3(c),uint(140+o)); if((h&255u)>150u) continue; vec3 e=x-c-.5-(vec3(h>>8&255u,h>>16&255u,h>>24&255u)/255.-.5)*.55; float R=.16+.27*pow(float(h*7919u>>20&1023u)/1023.,2.), l=length(e)/R; if(l>=1.7) continue;
      float age=float(h*31u>>12&255u)/255., deep=(.05+.24*age*age)*R/f, k,g, rim=.08+.16*age; if(l<1.){ k=(1.+rim)*l*l-1.; g=2.*(1.+rim)*l; float e2=mix(.7,.93,age); if(k<-e2){ k=-e2; g=0.; } } else { float t=(1.7-l)/.7; k=rim*t*t*t; g=-4.29*rim*t*t; } 
      sum+=k*deep*w; slope+=e/max(l*R,1e-4)*(g*deep/R*f*w); fresh+=(l<1.?1.:0.)*smoothstep(.8,1.,age)*w; } f*=1.93; }
  return sum; }
float form(vec3 d,uint id,float finest,out vec3 slope,out vec3 hollow){ float fresh; vec4 h=hull(d,id), q=relief(d,id,1e4,finest*1e4,slope); q.x*=.62; slope*=.62; float lump=noised(d*.9+vec3(id&31u),88u).x; float r=h.w*(1.+q.x+.30*lump); slope+=noised(d*.9+vec3(id&31u),88u).yzw*.27; vec3 s2=vec3(0.); r+=craters(d,id,finest,s2,fresh); slope+=s2; hollow=vec3(q.y,q.z,fresh); return r; }
)";
    static constexpr const char* kStoneV=R"(
layout(location=0) in vec3 aDir; uniform highp sampler2D tex0;
out vec3 vDir,vAt; flat out uint vId; flat out vec3 vMore;
void main(){ int n=uFirst.x+gl_InstanceID; ivec2 i=ivec2(n%256*2,n/256); vec4 a=texelFetch(tex0,i,0), k=texelFetch(tex0,i+ivec2(1,0),0); uint id=uint(k.x)|uint(k.y)<<16; vec3 s,c;
  float r=form(aDir,id,max(length(a.xyz)*uSun.w/a.w,.03),s,c); vec3 p=a.xyz+turnOf(id,uLight.w)*aDir*r*a.w; vDir=aDir; vAt=p; vId=id; vMore=vec3(k.z,a.w,k.w); gl_Position=uClip*vec4(place(p),1.); }
)";
    static constexpr const char* kStoneF=R"(
in vec3 vDir,vAt; flat in uint vId; flat in vec3 vMore; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vDir), v=normalize(-vAt), slope, c; float t=length(vAt), finest=t*uSun.w/vMore.y; mat3 M=turnOf(vId,uLight.w); vec3 S=uSun.xyz*M; float r=form(d,vId,finest,slope,c); vec4 h=hull(d,vId);
  vec3 N=normalize(h.xyz-(slope-h.xyz*dot(slope,h.xyz))); float ns=dot(N,S), nv=max(dot(N,v*M),.02);
  // Does the stone itself stand in the light: a short walk towards the star over its larger shapes.
  float lit=smoothstep(-.02,.05,ns); if(lit>0.&&finest<.05){ vec3 p=d*r, s2,c2; float w=.035; for(int i=0;i<7;i++){ vec3 q=p+S*w+N*.012; float l=length(q); if(l>1.45) break; float g=l-form(q/l,vId,max(finest*2.,.05),s2,c2); lit=min(lit,smoothstep(-.022,.012,g)); if(lit<=0.) break; w*=1.55; } }
  // Dark carbon and paler stone, a little warm; fresh craters are paler, hollows hold fine dust.
  float u=r01(vId*7919u), a=mix(.10,.30,u*u); vec3 rock=mix(vec3(1.02,1.,.97),vec3(1.16,.98,.80),r01(vId*31u))*a; float spot=noised(d*2.3+vec3(vId&63u),71u).x+.5*noised(d*7.+vec3(vId&31u),72u).x; rock*=1.+.30*spot+.35*clamp(c.z,0.,1.)+.25*c.x; float fine=1.-smoothstep(.0008,.004,finest); if(fine>0.) rock*=1.+.22*fine*noised(d*260.,73u).x;
  // Powder shines evenly over the whole disk, without the dark edge of a chalk ball.
  float mu=max(ns,0.), disk=mix(mu,2.*mu/(mu+nv),.55), g=max(dot(v*M,S),0.); vec3 L=rock*(disk*lit*(.8+.45*g*g*g*g)+.006);
  o=vec4(rtsEncodeScene(L*uLight.rgb*vMore.x*1.7),1.); }
)";
    static constexpr const char* kDustBlock="layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3]; vec4 uEye; vec4 uMore; };\n";    // eye in AU, scene units in one; days, aspect, half a pixel, strength
    static constexpr const char* kDustV=R"(
uniform highp sampler2D tex0; uniform highp sampler2D tex1; out vec2 vQ; out vec3 vC;
void main(){ int n=gl_VertexID/3, k=gl_VertexID%3; ivec2 at=ivec2(n&1023,n>>10); vec4 a=texelFetch(tex0,at,0), b=texelFetch(tex1,at,0);
  float A=a.x, e=a.y, T=uMore.x, m=.01720209895/(A*sqrt(A)), M=mod(b.y+mod(m*T,6.2831853)+3.1415927,6.2831853)-3.1415927, E=e<.8?M+e*sin(M):(M<0.?-3.:3.); for(int i=0;i<6;i++) E-=(E-e*sin(E)-M)/(1.-e*cos(E));
  float x=A*(cos(E)-e), y=A*sqrt(1.-e*e)*sin(E), w=b.x, cw=cos(w), sw=sin(w), P=x*cw-y*sw, Q=x*sw+y*cw, ci=cos(a.z), cn=cos(a.w), sn=sin(a.w); vec3 s=vec3(P*cn-Q*ci*sn,P*sn+Q*ci*cn,Q*sin(a.z)), p=s-uEye.xyz; float d=length(p), sun=length(s);
  // Size by the true brightness; from near they drown one by one, for a stone a million kilometres off is no brighter than a faint star.
  float km=1.329e3/.35*pow(10.,-b.w*.2), light=clamp(.10+.13*log(max(km,.3)/.3)/2.3,.05,.42)*smoothstep(.012,.12,d)*uMore.w*clamp(3.2/d,.32,1.)*mix(.35,1.,smoothstep(.0,.6,abs(uEye.z)+max(length(uEye.xy)-4.,0.)));
  vec3 q3=(uTurn[0].xyz*p.x+uTurn[1].xyz*p.y+uTurn[2].xyz*p.z)*uEye.w; vec4 c=uClip*vec4(place(q3),1.); vec2 q=vec2(k==1?3.46:k==2?-3.46:0.,k==0?4.:-2.)*.5; float size=1.15+.5*smoothstep(20.,300.,km); if(light<.002) c=vec4(0.,0.,-2.,1.);
  gl_Position=vec4(c.xy+q*size*uMore.z*vec2(1./uMore.y,1.)*c.w,c.zw); vQ=q; vC=mix(vec3(.62,.55,.47),vec3(.60,.47,.40),smoothstep(3.,20.,sun))*light*.075; }
)";
    static constexpr const char* kDustF="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float k=1.-smoothstep(.35,1.,length(vQ)); if(k<=0.) discard; o=vec4(rtsEncodeScene(vC*k),0.); }\n";
};

} // namespace genesis::world

#pragma once
// Trees at arm's length and closer, for Forest.h. Beside the eye every card of the crown gives way to the leaves and stems it
// is a picture of, each at its own place, with veins, cells, gloss, dust and dry tips; the bark becomes a relief of its
// kind down to single fibres. Leaves: the engine's Terra, as tools/plants/near.cpp wrote them behind the meshes of KIND.bin.
// Nothing here is a picture: outlines are vertices, the skin is worked out in the shader and is sharp at any distance.
//
//   Closeup c; c.init(device, head, light);                                    // GLSL of Forest.h: its constants, its light
//   Closeup::Leaves l; c.load(device, bytes, size, l);                         // the tail of a model
//   c.begin(); c.card(...); c.rind(...); c.upload(device); c.draw(device, runs)  // what stands within kLeaves and kRind metres
#include "Volume.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Closeup {
public:
    using float4=aiverse::render::float4;
    static constexpr int kNeedle=2;                                          // Leaves::kind of spruce, pine and their like
    static constexpr float kFine=.75f;                                      // metres to which leaves have all their vertices
    static constexpr int kRow=512;                                          // texels in a row of a data texture
    /// Bark by its name in plants.json.
    enum Rind { Palm, Oak, Pine, Spruce, Birch, Plane, Stalk, Baobab, Fibre, Rib };
    static int rindOf(const std::string& picture) {
        const std::pair<const char*,int> names[]={{"palm",Palm},{"pine",Pine},{"spruce",Spruce},{"birch",Birch},{"plane",Plane},{"baobab",Baobab},{"smooth",Baobab},{"redwood",Fibre},{"column",Rib}};
        for (const auto& [n,k]:names) if (picture.find(n)!=std::string::npos) return k;
        return Oak;
    }
    /// What the four pictures of an atlas show.
    struct Leaves {
        std::vector<float4> kept; gfx::TextureHandle data; struct Sprig { int blades=0, bladeAt=0, stems=0, stemAt=0; } sprig[4]; int kind=0; float card=0, longest=0; std::size_t bytes=0;      // `bytes`: what load() read
        bool valid() const { return data.valid(); }
    };
    /// A card as it stands: middle of its bottom edge, its width, its height, how far its sides hang; metres from the eye.
    struct Card { float4 at, across, along, hang, foot, more, look, bow[3]; };      // w: phase, sway below, sway above, tint, number of the tree; more: height of the tree, both ends of the card as shares of it, light; look: lamps, hue, -1 where the picture is mirrored; bow: from the middle line to the stalk at 0, .35 and .7 of the height
    struct Corner { float4 at, normal, round; };                            // at.w: share of the tree's height; normal.w: radius, m; round: cos, sin of the place round the stem, metres along it
    struct Face { Corner corner[3]; float4 foot, more; };                   // foot.w: number of the tree; more: its height, tint, light, 0
    struct Run { const Leaves* leaves=nullptr; int cell=0, first=0, count=0; bool fine=false; int seen=0; };      // the first `seen` are drawn

    bool init(gfx::Device& dev, const std::string& head, const std::string& light, std::string& error) {
        for (const auto& [rows,cols]:{std::pair{44,3},{9,1},{1,3}}) grid(dev,rows,cols*2);      // a leaf close by, a leaf, a stem
        for (const int n:{12,4}) wedge(dev,n);
        // Needles: a card has thousands, at 36 triangles each a crown had 17 million. Their rows stand where the outline turns: at the foot and the tip.
        strip(dev,{0,.08f,.3f,.65f,.9f,1},2); strip(dev,{0,.12f,.85f,1},1);
        return program(dev,leaf_,"leaves close up",head+kData+kLeafVs,light+kSkin+kLeafFs,error) &&
               program(dev,stem_,"stems close up",head+kData+kStemVs,light+kSkin+kStemFs,error) &&
               program(dev,rind_,"bark close up",head+kNoise+kRindSkin+kRind+kRindVs,light+kSkin+kRindSkin+kRind+kRindLit+kRindFs,error) &&
               program(dev,own_,"bark of its own close up",head+kNoise+kBarkPlace+kOwnVs,light+kSkin+kOwnBark+kOwnFs,error);
    }
    static bool load(gfx::Device& dev, const std::uint8_t* b, std::size_t size, Leaves& out) {
        const std::size_t head=4+64+256; if (size<head || std::memcmp(b,"NEAR",4)) return false;
        const auto f32=[&](std::size_t at) { float v; std::memcpy(&v,b+at,4); return v; }; const auto u32=[&](std::size_t at) { std::uint32_t v; std::memcpy(&v,b+at,4); return v; }; const auto u16=[&](std::size_t at) { std::uint16_t v; std::memcpy(&v,b+at,2); return v; };
        const auto s16=[&](std::size_t at) { return float(std::int16_t(u16(at)))/16384.f; }; const auto s8=[&](std::size_t at) { return float(std::int8_t(b[at]))/127.f; };
        std::vector<float4> t; for (std::size_t i=0;i<4;++i) t.push_back({f32(4+i*16),f32(8+i*16),f32(12+i*16),f32(16+i*16)});
        for (std::size_t i=0;i<128;++i) t.push_back({u16(68+i*2)/65535.f,0,0,0});
        out.card=t[0].x*.01f; out.kind=int(t[1].z); std::size_t at=head;
        for (auto& s:out.sprig) {
            if (at+8>size) return false;
            s.blades=int(u32(at)); s.stems=int(u32(at+4)); at+=8; if (at+std::size_t(s.blades)*18+std::size_t(s.stems)*24>size) return false;
            s.bladeAt=int(t.size());
            for (int i=0;i<s.blades;++i, at+=18) {
                t.push_back({s16(at),s16(at+2),s16(at+4),b[at+12]*.01f}); t.push_back({s8(at+6),s8(at+7),s8(at+8),float(b[at+13]+256*b[at+14])}); t.push_back({s8(at+9),s8(at+10),s8(at+11),float(b[at+15]+256*(b[at+16]+256*b[at+17]))});
                out.longest=std::max(out.longest,b[at+12]*.01f*(t[0].y+t[0].w)*.01f);
            }
            s.stemAt=int(t.size());
            for (int i=0;i<s.stems;++i, at+=24) {
                t.push_back({s16(at),s16(at+2),s16(at+4),u16(at+18)*1e-5f}); t.push_back({s16(at+6),s16(at+8),s16(at+10),u16(at+20)*1e-5f});
                t.push_back({s8(at+12),s8(at+13),s8(at+14),float(b[at+22])}); t.push_back({s8(at+15),s8(at+16),s8(at+17),0});
            }
        }
        out.bytes=at; out.kept=t; const int rows=int((t.size()+kRow-1)/kRow); t.resize(std::size_t(rows)*kRow); out.data=table(dev,rows,t.data(),"leaves close up"); return out.data.valid();
    }

    void begin() { texels_.clear(); runs_.clear(); faceAt_[0]=faceAt_[1]=0; faces_[0].clear(); faces_[1].clear(); }
    /// Cards of one species and one cell: `seen` of them that the picture may show, near ones first, then the others for nearest().
    void cards(const Leaves& l, int cell, const std::vector<Card>& all, bool fine, int seen) {
        if (all.empty()) return; runs_.push_back({&l,cell,int(texels_.size()),int(all.size()),fine,seen}); put(all.data(),sizeof(Card)/sizeof(float4)*all.size());
    }
    void face(const Face& f, bool fine) { faces_[fine ? 0 : 1].push_back(f); }
    std::size_t faces() const { return faces_[0].size()+faces_[1].size(); }
    void upload(gfx::Device& dev) {
        for (int i=0;i<2;++i) { faceAt_[i]=int(texels_.size()); put(faces_[i].data(),sizeof(Face)/sizeof(float4)*faces_[i].size()); }
        const int rows=int((texels_.size()+kRow-1)/kRow); if (!rows) return;
        if (rows>room_) { drop(dev,sheet_); room_=std::max(rows*3/2,16); sheet_=table(dev,room_,nullptr,"plants close up"); }
        texels_.resize(std::size_t(rows)*kRow); dev.updateTexture(sheet_,0,0,kRow,rows,texels_.data(),kRow*int(sizeof(float4)));
    }
    bool any() const { return !texels_.empty(); }
    using Vec=planet::Vec;
    /// From the origin to the line a b.
    static double away(Vec a, Vec b) { const Vec d=b-a; const double q=planet::dot(d,d); return planet::length(a+d*std::clamp(q>0 ? -planet::dot(a,d)/q : 0.,0.,1.)); }
    /// From the origin to a triangle.
    static double away(Vec a, Vec b, Vec c) {
        double d=std::min({away(a,b),away(b,c),away(c,a)}); const Vec u=b-a, v=c-a, n=planet::cross(u,v); const double q=planet::dot(n,n); if (q<=0) return d;
        const Vec o=n*(planet::dot(a,n)/q)-a; const double x=planet::dot(planet::cross(o,v),n)/q, y=planet::dot(planet::cross(u,o),n)/q; return x>=0 && y>=0 && x+y<=1 ? std::min(d,std::fabs(planet::dot(a,n))/std::sqrt(q)) : d;
    }
    /// Metres to the nearest leaf, stem or bark of upload(), a little less rather than more. eye: from the eye of then to that of now; centre: the eye of then
    /// from the middle of the body; both in its axes. Leaves go where stand() and breeze() of the shaders put them.
    double nearest(Vec eye, Vec centre, double seconds) const {
        double best=1e300; const double T=std::fmod(seconds,4096.); const auto v3=[](const float4& q) { return Vec{q.x,q.y,q.z}; };
        const auto gust=[&](Vec foot, double a, double H) { const Vec up=planet::normalize(foot+centre), e=planet::normalize(std::fabs(up.y)<.99 ? Vec{up.z,0,-up.x} : Vec{1,0,0}), f=planet::cross(up,e), x=e*std::cos(a*39.7)+f*std::sin(a*39.7);
            return x*((std::sin(T*.9+planet::dot(foot+centre,x)*.05)*.6+std::sin(T*.37+a*9)*.5)*.5*H*.014); };
        for (const auto& r:runs_) for (int c=0;c<r.count;++c) {
            const float4* h=&texels_[std::size_t(r.first+c*10)]; const Vec X=v3(h[1]), Y=v3(h[2]), hang=v3(h[3]); const double wide=planet::length(X), tall=planet::length(Y), flutter=std::max({h[1].w,h[2].w,0.f})*.026;
            const Vec bend=gust(v3(h[4]),h[4].w,h[5].x), at=v3(h[0])-eye, bow[3]={v3(h[7]),v3(h[8]),v3(h[9])}; const double loose=std::max({planet::length(bow[0]),planet::length(bow[1]),planet::length(bow[2])})*1.5+planet::length(hang)+planet::length(bend)+flutter;
            if (away(at,at+Y)-std::max(wide,tall)*.8-loose>best) continue;
            const Vec Z=planet::normalize(planet::cross(X,Y))*(tall*h[6].z); const auto& L=*r.leaves; const auto& s=L.sprig[r.cell]; const float4 &h0=L.kept[0], &h2=L.kept[2];
            const auto stand=[&](Vec p) { const double y=std::clamp(p.y,0.,.75)/.7, high=std::lerp(double(h[5].y),double(h[5].z),std::clamp(p.y,0.,1.)); return bow[0]*((1-y)*(1-2*y))+bow[1]*(4*y*(1-y))+bow[2]*(y*(2*y-1))+at+X*p.x+Y*p.y+Z*p.z+hang*std::min(std::fabs(p.x)*2,1.)+bend*(high*high); };
            for (int i=0;i<s.blades;++i) { const float4* k=&L.kept[std::size_t(s.bladeAt+i*3)]; const Vec y=planet::normalize(v3(k[1])), z=planet::normalize(v3(k[2])-y*planet::dot(v3(k[2]),y)); const double size=k[0].w/h0.x, length=h0.y*size, curl=h2.z*(.35+1.3*std::fmod(k[1].w,256.f)/255)*1.9;
                Vec p=stand(v3(k[0])); if (planet::length(p)-(length+h0.w*size)*std::max(tall,wide)*1.3-loose>best) continue;
                for (const double t:{.25,.5,.75,1.}) { const double a=curl*t; const Vec q=stand(v3(k[0])+y*((curl>1e-3 ? length*std::sin(a)/curl : length*t)+h0.w*size)+z*(curl>1e-3 ? -length*(1-std::cos(a))/curl : 0.)); best=std::min(best,away(p,q)-h0.z*size*.6*std::max(tall,wide)-flutter); p=q; } }
            for (int i=0;i<s.stems;++i) { const float4* k=&L.kept[std::size_t(s.stemAt+i*4)]; best=std::min(best,away(stand(v3(k[0])),stand(v3(k[1])))-std::max(k[0].w,k[1].w)*std::max(tall,wide)-flutter); }
        }
        // Bark: its triangles, with room for the roundness and the relief.
        for (int i=0;i<2;++i) for (std::size_t n=0;n<faces_[i].size();++n) { const Face& f=faces_[i][n]; const Vec bend=gust(v3(f.foot),f.foot.w,f.more.x); Vec p[3]; double thick=0; for (int k=0;k<3;++k) { const auto& c=f.corner[k]; p[k]=v3(c.at)-eye+bend*double(c.at.w*c.at.w); thick=std::max(thick,double(c.normal.w)); }
            const Vec m=(p[0]+p[1]+p[2])*(1/3.); if (planet::length(m)-planet::length(p[0]-m)*2-thick>best) continue;
            double d=std::min({away(p[0],p[1]),away(p[1],p[2]),away(p[2],p[0])}); const Vec u=p[1]-p[0], v=p[2]-p[0], c=planet::cross(u,v); const double q=planet::dot(c,c);
            if (q>0) { const Vec o=c*(planet::dot(p[0],c)/q)-p[0]; const double a=planet::dot(planet::cross(o,v),c)/q, b=planet::dot(planet::cross(u,o),c)/q; if (a>=0 && b>=0 && a+b<=1) d=std::min(d,std::fabs(planet::dot(p[0],c))/std::sqrt(q)); }
            best=std::min(best,d-.12*thick-.004); }
        return std::max(best,0.);
    }
    /// `ready` binds the caller's light for a pipeline that was just set. reach: metres to which leaves and bark come, `form` as Forest.h has it.
    template<class Ready> void drawLeaves(gfx::Device& dev, const Ready& ready, float reach, float needles) const {
        for (const bool stems:{false,true}) {
            bool set=false; const gfx::TextureHandle* data=nullptr;
            for (const auto& r:runs_) {
                const auto& s=r.leaves->sprig[r.cell]; const int n=stems ? s.stems : s.blades; if (!n || !r.seen) continue;
                if (!set) { dev.setPipeline((stems ? stem_ : leaf_).pipe); ready(); dev.setTexture(4,sheet_); set=true; }
                if (data!=&r.leaves->data) { data=&r.leaves->data; dev.setTexture(1,*data); }
                const float4 u[3]={{float(r.first),float(n),float(stems ? s.stemAt : s.bladeAt),r.leaves->kind==kNeedle ? needles : reach},{float(r.leaves->kind),r.leaves->card*100,0,0},{0,0,0,0}};
                dev.setUniforms(0,u,sizeof u); const bool needle=r.leaves->kind==kNeedle; draw(dev,stems ? 2 : needle ? r.fine ? 5 : 6 : r.fine ? 0 : 1,r.seen*n);
            }
        }
    }
    template<class Ready> void drawRind(gfx::Device& dev, const Ready& ready, int first, int count, bool fine, int kind, float4 form, float reach) const {
        if (count<1) return; dev.setPipeline(rind_.pipe); ready(); dev.setTexture(4,sheet_);
        const float4 u[3]={{float(faceAt_[fine ? 0 : 1]+first*int(sizeof(Face)/sizeof(float4))),float(kind),form.w,reach},form,{0,0,0,0}};
        dev.setUniforms(0,u,sizeof u); draw(dev,fine ? 3 : 4,count);
    }
    /// Bark of a plant that brought pictures of it (src/FloraFile.h): Corner::round holds the place in them. look: metres of a tile, depth of the relief in metres, living light; skin: the block U3 of kOwnBark.
    template<class Ready> void drawOwn(gfx::Device& dev, const Ready& ready, int first, int count, bool fine, gfx::TextureHandle colour, gfx::TextureHandle relief, float4 look, const float4 (&skin)[2], float reach) const {
        if (count<1) return; dev.setPipeline(own_.pipe); ready(); dev.setTexture(4,sheet_); dev.setTexture(1,colour); dev.setTexture(2,relief); dev.setUniforms(3,skin,sizeof skin);
        const float4 u[3]={{float(faceAt_[fine ? 0 : 1]+first*int(sizeof(Face)/sizeof(float4))),0,0,reach},look,{0,0,0,0}};
        dev.setUniforms(0,u,sizeof u); draw(dev,fine ? 3 : 4,count);
    }
    void shutdown(gfx::Device& dev) {
        for (auto& g:grids_) { if (g.vertices.valid()) dev.destroyBuffer(g.vertices); if (g.indices.valid()) dev.destroyBuffer(g.indices); }
        grids_.clear(); for (auto* s:{&leaf_,&stem_,&rind_,&own_}) { if (s->pipe.valid()) dev.destroyPipeline(s->pipe); if (s->shader.valid()) dev.destroyShader(s->shader); *s={}; }
        drop(dev,sheet_); room_=0;
    }

private:
    struct Shader { gfx::ShaderHandle shader; gfx::PipelineHandle pipe; };
    struct Grid { gfx::BufferHandle vertices, indices; std::uint32_t count=0; };
    static gfx::TextureHandle table(gfx::Device& dev, int rows, const void* what, const char* label) {
        gfx::TextureDesc d; d.width=kRow; d.height=rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=what; d.label=label; return dev.createTexture(d);
    }
    void put(const void* what, std::size_t n) { const auto* t=static_cast<const float4*>(what); texels_.insert(texels_.end(),t,t+n); }
    static bool program(gfx::Device& dev, Shader& s, const char* label, const std::string& vs, const std::string& fs, std::string& error) {
        gfx::ShaderDesc d; d.glslVertex=vs.c_str(); d.glslFragment=fs.c_str(); d.textureSlots=16; d.uniformSlots=7; d.label=label; s.shader=dev.createShader(d);
        gfx::PipelineDesc p; p.stride=8; p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.attrCount=1; p.attrs[0]={0,gfx::VertexFormat::Float2,0}; p.shader=s.shader; p.label=label;
        if (s.shader.valid()) s.pipe=dev.createPipeline(p);
        if (!s.pipe.valid()) error=std::string(label)+": "+dev.lastError();
        return s.pipe.valid();
    }
    void keep(gfx::Device& dev, const std::vector<float>& v, const std::vector<std::uint16_t>& ix) {
        Grid g; g.count=std::uint32_t(ix.size()); gfx::BufferDesc d; d.label="close up"; d.size=v.size()*4; d.data=v.data(); g.vertices=dev.createBuffer(d); d.type=gfx::BufferType::Index; d.size=ix.size()*2; d.data=ix.data(); g.indices=dev.createBuffer(d); grids_.push_back(g);
    }
    void grid(gfx::Device& dev, int rows, int cols) { std::vector<float> at; for (int i=0;i<=rows;++i) at.push_back(float(i)/float(rows)); strip(dev,at,cols); }
    void strip(gfx::Device& dev, const std::vector<float>& at, int cols) {  // 0..1 along, -1..1 across
        std::vector<float> v; std::vector<std::uint16_t> ix; const int w=cols+1, rows=int(at.size())-1;
        for (const float t:at) for (int k=0;k<=cols;++k) { v.push_back(t); v.push_back(float(k)/float(cols)*2-1); }
        for (int i=0;i<rows;++i) for (int k=0;k<cols;++k) for (const int q:{0,1,w,1,w+1,w}) ix.push_back(std::uint16_t(i*w+k+q));
        keep(dev,v,ix);
    }
    void wedge(gfx::Device& dev, int n) {                                   // a triangle: shares of its second and third corner
        std::vector<float> v; std::vector<std::uint16_t> ix; const auto at=[&](int i, int k) { return std::uint16_t(i*(i+1)/2+k); };
        for (int i=0;i<=n;++i) for (int k=0;k<=i;++k) { v.push_back(float(i-k)/float(n)); v.push_back(float(k)/float(n)); }
        for (int i=0;i<n;++i) for (int k=0;k<=i;++k) { for (const auto q:{at(i,k),at(i+1,k),at(i+1,k+1)}) ix.push_back(q); if (k<i) for (const auto q:{at(i,k),at(i+1,k+1),at(i,k+1)}) ix.push_back(q); }
        keep(dev,v,ix);
    }
    void draw(gfx::Device& dev, int g, int count) const { const Grid& m=grids_[std::size_t(g)]; dev.setVertexBuffer(m.vertices); dev.setIndexBuffer(m.indices); dev.drawIndexed(m.count,0,0,std::uint32_t(count)); }

    std::vector<Grid> grids_; Shader leaf_, stem_, rind_, own_; std::vector<float4> texels_; std::vector<Run> runs_; std::vector<Face> faces_[2]; int faceAt_[2]{}; gfx::TextureHandle sheet_; int room_=0;

    // ---- shaders ---------------------------------------------------------------------------------------------------------
public:
    /// Noise that does not depend on the machine: dice, fuzz.
    static constexpr const char* kNoise=R"(
uint mixed(uint h){ h^=h>>15u; h*=0x2c1b3c6du; h^=h>>12u; h*=0x297a2d39u; h^=h>>15u; return h; }
float dice(ivec2 p,int s){ return float(mixed(uint(p.x)*0x9E3779B1u^uint(p.y)*0x85EBCA77u^uint(s)*0xC2B2AE3Du)>>8u)/16777216.; }
float dice(ivec3 p,int s){ return dice(p.xy,p.z*31+s); }
float fuzz(vec2 p,int s){ vec2 f=floor(p), u=p-f; ivec2 i=ivec2(f); u*=u*(3.-2.*u); return mix(mix(dice(i,s),dice(i+ivec2(1,0),s),u.x),mix(dice(i+ivec2(0,1),s),dice(i+ivec2(1,1),s),u.x),u.y); }
float fuzz(vec3 p,int s){ vec3 f=floor(p), u=p-f; ivec3 i=ivec3(f); u*=u*(3.-2.*u); ivec2 e=ivec2(0,1);
  return mix(mix(mix(dice(i,s),dice(i+e.yxx,s),u.x),mix(dice(i+e.xyx,s),dice(i+e.yyx,s),u.x),u.y),mix(mix(dice(i+e.xxy,s),dice(i+e.yxy,s),u.x),mix(dice(i+e.xyy,s),dice(i+e.yyy,s),u.x),u.y),u.z); }
)";
    /// What the vertices of such a bark need as well: which places of the picture lie where, and its height.
    static constexpr const char* kBarkPlace=R"(
layout(std140) uniform U3 { vec4 o_rind,o_moss; };     // metres of a tile, depth of the relief in metres, moss, lichen; colour of the moss
vec2 barkPlace(float i){ return fract(vec2(.7548777,.5698403)*i+vec2(.13,.71)); }
float barkPart(vec3 P){ return fuzz(P*vec3(1.7,1.1,1.7)/o_rind.x+3.7,41)*9.+(fuzz(P*vec3(9.,5.,9.)/o_rind.x,42)-.5)*.35; }
// The height alone, for vertices.
float barkHigh(sampler2D R,vec2 uv,vec3 P,float span){ float n=barkPart(P), i=floor(n), f=n-i, k=floor(span), g=smoothstep(.35,.65,span-k), h=0.; for(int j=0;j<2;j++){ float w=j==0?1.-g:g; if(w<=0.) continue; vec2 t=uv*vec2(exp2(k+float(j)),1.); float p=textureLod(R,t+barkPlace(i),1.5).b, q=textureLod(R,t+barkPlace(i+1.),1.5).b; h+=w*mix(p,q,smoothstep(.40,.60,f+(q-p)*.45)); } return h; }
)";
    /// The bark of a plant with pictures of its own, for every distance: after kNoise. No tile of it is seen twice: two places of the picture, which ones the noise says, meet
    /// where the bark is low; where a stem widens the picture is laid twice as often round it (FloraFile.h counts how much). Moss and crusts of lichen belong to the whole
    /// stem: moss where water stays, on what faces up, on the side turned from the sun's way, near the ground. P: metres in the tree's own axes, y up.
    static inline const std::string kOwnBark=std::string(kBarkPlace)+R"(
struct Bark { vec3 alb; vec2 tilt; float high,rough,pit,moss,crust; };
void barkTile(sampler2D C,sampler2D R,vec2 uv,vec2 dx,vec2 dy,float n,out vec3 c,out vec4 r,out float mean){
  float i=floor(n), f=n-i; vec2 a=uv+barkPlace(i), b=uv+barkPlace(i+1.); vec4 p=textureGrad(R,a,dx,dy), q=textureGrad(R,b,dx,dy); float w=smoothstep(.40,.60,f+(q.b-p.b)*.45);
  r=mix(p,q,w); c=mix(textureGrad(C,a,dx,dy).rgb,textureGrad(C,b,dx,dy).rgb,w); mean=mix(textureLod(R,a,5.).b,textureLod(R,b,5.).b,w); }
// span: doublings, away: metres from the eye, up and side: how far it faces the sky and the shaded side.
Bark barkOf(sampler2D C,sampler2D R,vec2 uv,vec3 P,float span,float away,float up,float side){
  Bark o; float n=barkPart(P), k=floor(span), f=smoothstep(.35,.65,span-k), mean; vec2 dx=dFdx(uv), dy=dFdy(uv), s=vec2(exp2(k),1.); vec3 c; vec4 r;
  if(f<.999) barkTile(C,R,uv*s,dx*s,dy*s,n,c,r,mean);
  if(f>.001){ vec2 t=s*vec2(2.,1.); vec3 c2; vec4 r2; float m2; barkTile(C,R,uv*t,dx*t,dy*t,n,c2,r2,m2); if(f<.999){ float w=smoothstep(.3,.7,f+(r2.b-r.b)*.4); c=mix(c,c2,w); r=mix(r,r2,w); mean=mix(mean,m2,w); } else { c=c2; r=r2; mean=m2; } s=t; }
  o.tilt=r.xy*2.00787-1.00787; o.high=r.b; o.rough=r.a; o.pit=clamp((mean-r.b)*2.4,-.6,1.); o.alb=c*(c*(c*.305306+.682171)+.012523);
  // The same bark once more, five times finer: what the cracks and ridges are themselves made of.
  float fine=1.-smoothstep(2.,9.,away); if(fine>0.){ vec2 e=vec2(5.,4.); vec4 d=textureGrad(R,uv*s*e+.37,dx*s*e,dy*s*e); vec2 q=d.xy*2.00787-1.00787; o.tilt+=q*.60*fine; o.high+=(d.b-mean)*.16*fine; o.alb*=1.+(d.b-mean)*1.5*fine; o.pit+=max(mean-d.b,0.)*.8*fine; }
  o.alb*=.82+.36*fuzz(P*.9+vec3(1.3,7.1,4.4),43);      // no stem is of one colour from foot to crown
  float a=fuzz(P*2.1,44), b=fuzz(P*6.7+5.,45), wet=exp(-max(P.y,0.)*.4);
  o.moss=o_rind.z>0.?smoothstep(.0,.16,a*.62+b*.22+(fuzz(P*23.,46)-.5)*.16+.62*o_rind.z+.42*up+.24*side+.16*wet+.30*o.pit-.99):0.;
  if(o.moss>0.){ float g=away<9.?fuzz(P*160.,47)*.6+fuzz(P*370.,48)*.4:.5, dry=smoothstep(.45,.75,fuzz(P*1.3+9.,49)); vec3 m=o_moss.rgb*mix(.45,1.55,g)*(.75+.5*b); m=mix(m,vec3(.135,.120,.035)*(.5+g),dry*.35); o.alb=mix(o.alb,m,o.moss); o.rough=mix(o.rough,.98,o.moss); o.tilt*=1.-.75*o.moss; o.pit=mix(o.pit,.55-g,o.moss); }
  float l=a*.0+fuzz(P*3.3+20.,51)*.5+fuzz(P*9.1+31.,52)*.32+fuzz(P*27.,53)*.18, edge=.70-.13*o_rind.w; o.crust=o_rind.w>0.?smoothstep(edge,edge+.022,l)*(1.-o.moss)*(1.-smoothstep(.1,.5,o.pit)):0.;
  if(o.crust>0.){ float h=fuzz(P*2.3+3.,54); vec3 e=mix(vec3(.20,.225,.175),vec3(.27,.225,.095),smoothstep(.60,.72,h))*(.75+.5*o.high); o.alb=mix(o.alb,e,o.crust*.62); o.rough=mix(o.rough,.95,o.crust); }
  return o; }
// What a leaf is made of between the veins of its picture, where a texel is larger than a pixel: q in texels. The net of small veins, the cells between them; high: how far it stands out, 0..1.
float leafNet(vec2 p,int s){ ivec2 c=ivec2(floor(p)); float a=9., b=9.; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){ ivec2 q=c+ivec2(i,j); vec2 d=vec2(q)+.12+.76*vec2(dice(q,s),dice(q,s+7))-p; float l=dot(d,d); if(l<a){ b=a; a=l; } else b=min(b,l); } return sqrt(b)-sqrt(a); }
void leafLens(vec2 q,float px,out float vein,out float high,out float mott){ float big=1.-smoothstep(.35,1.1,px), small=1.-smoothstep(.10,.32,px); vec2 w=q+(vec2(fuzz(q*.7,61),fuzz(q*.7+9.,61))-.5)*1.1;
  float a=big>0.?leafNet(w*.36,62):.3, b=small>0.?leafNet(w*1.25,63):.3; vein=(1.-smoothstep(.01,.13+.3*px,a))*big+.55*(1.-smoothstep(.01,.15+px,b))*small; float cells=small>0.?fuzz(q*9.,64)-.5:0.; high=(smoothstep(0.,.45,a)-.6)*big+.42*(smoothstep(0.,.5,b)-.6)*small+.16*cells*(1.-smoothstep(.02,.07,px)); mott=(fuzz(q*.33,65)-.5)*.8+(fuzz(q*1.9,66)-.5)*.5*big+cells*.5*small; }
vec3 barkShade(vec3 up){ vec3 s=vec3(0.,up.y<0.?-1.:1.,0.); s-=up*dot(s,up); return s/max(length(s),.05); }      // the sun goes by on the other side
)";
private:
    // The common part of the vertex shaders: the sheet of this frame, the wind of kModelVs in Forest.h.
    static inline const std::string kData=std::string(R"(
layout(location=0) in vec2 a_at; uniform highp sampler2D tex1,tex4;
vec4 near(int i){ return texelFetch(tex4,ivec2(i%512,i/512),0); }
vec4 kept(int i){ return texelFetch(tex1,ivec2(i%512,i/512),0); }
vec3 breeze(vec3 b,vec3 up,vec3 x,float a,float H,float y,float ph,float sway,float leaf){ float T=w_turn[2].w, gust=(sin(T*.9+dot(b+w_eye.xyz,x)*.05)*.6+sin(T*.37+a*9.)*.5)*.5, flut=sin(T*(3.1+ph*4.)+ph*60.+a*30.);
  return x*gust*H*.014*y*y+(x*flut+up*flut*.6)*max(sway,0.)*.022*leaf; }
struct Held { vec3 at,X,Y,Z,hang,foot; vec4 more,look; vec3 bow[3]; float ph,a,tint; vec2 sway; };
Held held(int i){ vec4 A=near(i), B=near(i+1), C=near(i+2), D=near(i+3), F=near(i+4); Held h; h.at=A.xyz; h.ph=A.w; h.X=B.xyz; h.sway=vec2(B.w,C.w); h.Y=C.xyz; h.hang=D.xyz; h.tint=D.w; h.foot=F.xyz; h.a=F.w; h.more=near(i+5); h.look=near(i+6); h.Z=normalize(cross(h.X,h.Y))*length(h.Y)*h.look.z; for(int k=0;k<3;k++) h.bow[k]=near(i+7+k).xyz; return h; }
// From the picture's square to the place: p in shares of the card, x from its middle.
vec3 stand(Held h,vec3 p){ float y=clamp(p.y,0.,.75)/.7; return h.bow[0]*(1.-y)*(1.-2.*y)+h.bow[1]*4.*y*(1.-y)+h.bow[2]*y*(2.*y-1.)+h.at+h.X*p.x+h.Y*p.y+h.Z*p.z+h.hang*min(abs(p.x)*2.,1.); }
vec3 blown(Held h,vec3 up,float y,vec3 q){ vec3 x,z; axes(up,h.a,x,z); return q+breeze(h.foot,up,x,h.a,h.more.x,mix(h.more.y,h.more.z,y),h.ph,mix(h.sway.x,h.sway.y,y),1.); }
#define SHOW { vec3 s=toScene(vP); gl_Position=w_clip*vec4(place(s),1.); }
)");
    // The blade of leafPoint() in TerraWeaveLeafForm.h. Head: card, length, width, stalk (cm); veins, their rise, kind, hand; hair, gloss, curl, fold; green stems, teeth, their depth, lobes.
    static constexpr const char* kLeafVs=R"(
out vec3 vP; out vec3 vN; out vec3 vUp; out vec3 vTint; out vec4 vU; out vec2 vAo; flat out vec4 vLeaf; flat out ivec2 vNo;
vec4 h0,h1,h2,h3;
float halfWide(float t){ float x=clamp(t,0.,1.)*127.; int i=min(int(x),126); return .5*mix(kept(4+i).x,kept(5+i).x,x-float(i)); }
vec3 point(float t,float side,float size,vec4 r){ float half_=halfWide(t), x=side*half_, L=h0.y, W=h0.z, bend=h2.z*(.35+1.3*r.x), twist=(r.y-.5)*.8;
  float forward=h1.w>0.?.07*side*side*W*half_:h3.w>0.?.05*abs(side)*half_*2.*W:0., wave=.035*W*sin(t*9.+6.28*r.z)*side*side, a=bend*t*1.9;
  float y=bend>1e-3?L*sin(a)/(bend*1.9):L*t, z=bend>1e-3?-L*(1.-cos(a))/(bend*1.9):0., lift=abs(x)*W*h2.w*(.5+r.w)+wave+x*W*twist*t;
  if(h1.z<.5||h1.z>2.5) lift+=.012*W*sin(t*31.+r.x*40.)*side*side;   // no edge lies flat
  return vec3(x*W*(1.-.12*abs(h2.w)),y+forward+lift*sin(a)+h0.w,z+lift*cos(a))*size; }
void main(){
  int i=gl_InstanceID, n=int(d_form.y), c=i/n, k=int(d_form.z)+(i%n)*3; Held h=held(int(d_form.x)+c*10); h0=kept(0); h1=kept(1); h2=kept(2); h3=kept(3);
  vec4 A=kept(k), B=kept(k+1), C=kept(k+2); vec4 r=vec4(mod(B.w,256.),floor(B.w/256.),mod(C.w,256.),mod(floor(C.w/256.),256.))/255.; vec2 own=vec2(floor(C.w/65536.)/255.,fract(h.ph*57.+float(i%n)*.6180339));
  vec3 y=normalize(B.xyz), z=normalize(C.xyz-y*dot(C.xyz,y)), x=cross(y,z); mat3 M=mat3(x,y,z); float t=a_at.x, s=a_at.y, e=.006;
  // Leaves of one picture are leaves of many cards: every card bends them a little its own way.
  float turn=(own.y-.5)*.24; M=M*mat3(cos(turn),0.,-sin(turn),0.,1.,0.,sin(turn),0.,cos(turn));
  vec3 p=point(t,s,A.w,r)/h0.x, dt=(point(min(t+e,1.),s*.98,A.w,r)-point(max(t-e,0.),s*.98,A.w,r)), ds=(point(t*.98+.01,min(s+.02,1.),A.w,r)-point(t*.98+.01,max(s-.02,-1.),A.w,r));
  vec3 q=A.xyz+M*p, N=normalize(M*cross(ds,dt)); vec3 up=normalize(h.foot+w_eye.xyz);
  vP=blown(h,up,clamp(q.y,0.,1.),stand(h,q)); vN=normalize(normalize(h.X)*N.x+normalize(h.Y)*N.y+normalize(h.Z)*N.z); vUp=up;
  float half_=halfWide(t); vU=vec4(t,s*half_,half_,A.w); vLeaf=vec4(own,r.x,h1.z); vNo=ivec2(i%n+c*977,int(own.x*255.)+int(h.ph*1000.)*256);
  vTint=toned(h.tint*(.86+.28*fract(h.ph*31.7))*(.88+.24*own.y),h.look.y); vAo=vec2(h.more.w,h.look.x);
  { vec3 b=h.foot; LIGHT(vP,up); } SHOW }
)";
    static constexpr const char* kStemVs=R"(
out vec3 vP; out vec3 vN; out vec3 vD; out vec3 vUp; out vec3 vTint; out vec4 vU; out vec2 vAo; flat out vec2 vKind;
void main(){
  int i=gl_InstanceID, n=int(d_form.y), c=i/n, k=int(d_form.z)+(i%n)*4; Held h=held(int(d_form.x)+c*10); vec4 h0=kept(0), h3=kept(3);
  vec4 A=kept(k), B=kept(k+1), C=kept(k+2), D=kept(k+3); vec3 a=normalize(C.xyz), b1=normalize(D.xyz); float t=a_at.x, w=a_at.y*3.14159265;
  vec3 d=normalize(mix(a,b1,t)), x=normalize(cross(d,abs(a.z)<.9?vec3(0.,0.,1.):vec3(1.,0.,0.))), y=cross(d,x), N=x*cos(w)+y*sin(w); float r=mix(A.w,B.w,t);
  vec3 q=mix(A.xyz,B.xyz,t)+N*r; vec3 up=normalize(h.foot+w_eye.xyz); vP=blown(h,up,clamp(q.y,0.,1.),stand(h,q)); mat3 F=mat3(normalize(h.X),normalize(h.Y),normalize(h.Z)); vN=F*N; vD=F*d; vUp=up;
  float cm=length(h.Y)*100.; vU=vec4(cos(w)*r*cm,sin(w)*r*cm,(q.y*17.+t*0.)*cm/17.+q.x*cm*.7,r*cm); vKind=vec2(h3.x,C.w); vTint=toned(h.tint,h.look.y); vAo=vec2(h.more.w,h.look.x);
  { vec3 b=h.foot; LIGHT(vP,up); } SHOW }
)";
    // The light of a leaf and of bark, as kModelFs has it, for a skin worked out at the pixel.
public:
    static constexpr const char* kGloss=R"(
// The normal of a surface raised by h metres.
vec3 raised(vec3 N,float h){ vec3 dx=dFdx(vP), dy=dFdy(vP), r1=cross(dy,N), r2=cross(N,dx); float det=dot(dx,r1), hx=dFdx(h), hy=dFdy(h); vec3 g=sign(det)*(hx*r1+hy*r2); float lim=2.2*abs(det)/max(length(g),1e-20); return normalize(abs(det)*N-g*min(lim,1.)); }
float seen(float size,float px){ return 1.-smoothstep(.14,.42,px/size); }      // details smaller than two pixels go
float shine(vec3 N,vec3 V,float rough){ vec3 h=normalize(V+w_sun.xyz); float a=rough*rough, nh=max(dot(N,h),0.), nl=max(dot(N,w_sun.xyz),0.), nv=max(dot(N,V),.05), d=nh*nh*(a*a-1.)+1., k=(rough+1.)*(rough+1.)*.125; return a*a/(d*d)*(.04+.96*pow(1.-max(dot(V,h),0.),5.))*nl/(4.*(nl*(1.-k)+k)*(nv*(1.-k)+k)); }
vec3 mirrored(vec3 N,vec3 V,vec3 up,float rough){ vec3 R=reflect(-V,N); float f=.04+(max(1.-rough,.04)-.04)*pow(1.-max(dot(N,V),0.),5.); return vSky*mix(.18,1.,smoothstep(-.25,.35,dot(R,up)))*f; }
float cell(vec2 p,int s,out float id){ ivec2 c=ivec2(floor(p)); float a=9., b=9.; ivec2 w=c; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){ ivec2 q=c+ivec2(i,j); vec2 d=vec2(q)+.15+.7*vec2(dice(q,s),dice(q,s+7))-p; float l=dot(d,d); if(l<a){ b=a; a=l; w=q; } else b=min(b,l); } id=dice(w,s+13); return sqrt(b)-sqrt(a); }
)";
    static inline const std::string kSkin=std::string(kNoise)+"in vec3 vP; in vec3 vN; in vec3 vUp; in vec3 vTint; in vec2 vAo;\n"+kGloss;
private:
    static constexpr const char* kLeafFs=R"(
in vec4 vU; flat in vec4 vLeaf; flat in ivec2 vNo; uniform highp sampler2D tex1;
void main(){
  float d=length(vP); fade(clamp((d_form.w-d)/(d_form.w*.22),0.,.9999)); if(d>d_form.w) discard;
  vec4 h0=texelFetch(tex1,ivec2(0),0), h1=texelFetch(tex1,ivec2(1,0),0), h2=texelFetch(tex1,ivec2(2,0),0), h3=texelFetch(tex1,ivec2(3,0),0);
  int kind=int(vLeaf.w+.5), s=vNo.y; float t=vU.x, size=vU.w, L=h0.y*10.*size, W=h0.z*10.*size, half_=max(vU.z,.02)*W, xm=vU.y*W, ym=t*L, side=abs(xm), edge=clamp(side/half_,0.,1.);
  float px=max(length(fwidth(vec2(xm,ym))),1e-4), age=vLeaf.x, own=vLeaf.y;      // everything in millimetres
  vec3 V=normalize(-vP), up=normalize(vUp), G=normalize(vN); bool under=dot(G,V)<0.; vec3 N0=under?-G:G; float away=under?-1.:1.;
  float cloud=fuzz(vec2(xm,ym)*.12,s)-.5, mott=fuzz(vec2(xm,ym)*.7,s+1)-.5, high=0., shade, pass, dry, rough=.74-.34*h2.y+.12*h2.x;
  if(kind==1||kind==2){
    // Parallel veins: thick ones a millimetre apart, thin ones between, short bars across; long cells in rows; the midrib is a keel below.
    float gap=kind==2?W/4.:clamp(W/(h1.x*2.6),.32,1.5), u=xm/gap+.12*fuzz(vec2(xm*.4,ym*.02),s+2), v1=abs(fract(u)-.5)*2., rib=smoothstep(.62,1.,v1)*seen(gap,px), fine=smoothstep(.35,1.,abs(fract(u*4.)-.5)*2.)*seen(gap*.25,px);
    float row=floor(u*4.), bar=ym/(gap*2.1)+dice(ivec2(int(row),3),s)*9., rung=smoothstep(.93,1.,1.-abs(fract(bar)-.5)*2.)*step(.35,dice(ivec2(int(row),int(floor(bar))),s))*seen(gap*.2,px);
    float mid=exp(-side*side/(kind==2?W*W*.02:max(W*W*.0011,.1))), fibre=fuzz(vec2(xm*14.,ym*.5),s+3)-.5, streak=fuzz(vec2(xm*1.7,ym*.035),s+4)-.5, tone=.92+.16*age;
    float cells=(fuzz(vec2(xm*34.,ym*7.),s+5)-.5)*seen(.03,px), pores=smoothstep(.55,.95,fuzz(vec2(u*4.*3.14,ym*22.),s+6))*(1.-fine)*seen(.045,px);
    fibre*=seen(.07,px);
    high=.10*rib*gap+.034*fine*gap-.012*rung+.010*fibre+.004*cells-.006*pores; high+=(under?1.:-.45)*mid*(kind==2?W*.05:min(W*.022,.9)); shade=tone*(.575+.13*rib+.055*fine+.13*mid*(under?1.3:1.)+.16*streak+.07*fibre+.08*cells+.10*cloud-.07*pores+.05*rung);
    pass=.66-.20*rib-.06*fine-.05*rung-.45*mid+.12*streak+.06*cells;
    if(kind==2){ float rows=exp(-pow((edge-.5)*7.,2.))*(.5+.5*cos(ym*26.)*seen(.12,px)); shade+=.10*rows; pass=.12; }
    // It dries from the tip and along the edge, never evenly; splits run between the veins.
    float die=smoothstep(.72,1.,t+.40*(age-(kind==2?1.02:.78))+.10*(fuzz(vec2(floor(u),ym*.03),s+8)-.5)), brim=smoothstep(.99-.22*age*age*age,1.06,edge+.20*(fuzz(vec2(ym*.045,xm*.2),s+9)-.55)+.07*(fuzz(vec2(ym*.6,4.),s+9)-.5))*smoothstep(.45,.7,age)*.8, scar=smoothstep(.78,.92,fuzz(vec2(u*.8,ym*.10),s+10)+.16*(fuzz(vec2(xm*2.,ym*.9),s+17)-.5))*smoothstep(.5,.75,fuzz(vec2(ym*.012,1.),s+12))*smoothstep(.5,.8,age)*.8;
    dry=max(max(die,brim*.85),scar);
    if(kind==1){ float v=floor(u*.5)+.5, ends=.82+.20*dice(ivec2(int(v),4),s+11); if(t>ends&&age>.3&&abs(u*.5-v)>.5-(t-ends)*1.6) discard; }      // the wind splits it from the tip, between two veins
  } else if(kind==3){
    // A pinna: two rows of leaflets on a stalk, every one with a midrib and a skin of its own.
    float T=t*1.1, n=h3.y, side_=sign(vU.y); vec2 p=vec2(vU.y*.42,T); float g=1./n, j=clamp(floor(p.y/g-abs(p.x)*.35/g),0.,n-1.), c=(j+.8)*g; vec2 dir=normalize(vec2(1.,.35)); vec2 q=vec2(abs(p.x),p.y-c); float a=dot(q,dir), b=dot(q,vec2(-dir.y,dir.x)), len=min(g*2.1,.205)*(.7+.5*sin(3.14*c)), wide=g*.40;
    float e=clamp(a/len,0.,1.), w=wide*pow(max(sin(3.14159*pow(e,.85)),0.),.45), stalk=step(abs(p.x),.0065)*step(p.y,1.); if(stalk<.5&&(a<0.||a>len||abs(b)>w)) discard;
    int id=s+int(j)*17+int(side_+1.)*301; float r=dice(ivec2(id,1),5); xm=b*L; ym=a*L; edge=abs(b)/max(w,1e-4); float mid=exp(-pow(b/(wide*.10),2.)), v=abs(fract((ym-abs(xm)*1.1)/(len*L*.16))-.5)*2., vein=smoothstep(.80,1.,v)*seen(len*L*.05,px), cid, cl=cell(vec2(xm,ym)*18.,id,cid);
    high=stalk>.5?.03*cos(p.x*240.):-.05*mid-.012*vein+.004*min(cl*3.,1.)*seen(.05,px)-.05*edge*edge*edge; shade=stalk>.5?.55:.60+.16*mid+.06*vein+.10*(r-.5)+.04*(cid-.5)*seen(.05,px); pass=stalk>.5?.1:.62-.35*mid-.12*vein; dry=smoothstep(.90,.96,r+.1*age)*(1.-stalk); G=normalize(G+(r-.5)*.8*normalize(dFdx(vP)));
    N0=dot(G,V)<0.?-G:G;
  } else {
    // A net: midrib, side veins bending to the tip, rungs between them, two sizes of meshes, cells.
    if(h3.y>0.&&edge>1.-h3.z*2.*fract(t*h3.y)*smoothstep(0.,.12,t)) discard;
    float reach=ym, off=side; if(h1.w>0.) for(int i=0;i<2;i++){ vec2 tip=(i==0?vec2(.50,.49):vec2(.27,.12))*vec2(W,L); float l=length(tip), a=(side*tip.x+ym*tip.y)/l, b=abs(side*tip.y-ym*tip.x)/l; if(a>0.&&b<off){ reach=a; off=b; } }
    float n=max(h1.x,1.), run=off*h1.y*(1.+.35*edge*edge), wob=1.8*(fuzz(vec2(off*.16,reach*.05),s+2)-.5), g=(reach-run+wob)/L*(n+.6)-.35+(xm<0.?.25:0.), k=floor(g+.5), gap=L/(n+.6)/sqrt(1.+h1.y*h1.y), d2=abs(g-k)*gap;
    float w1=max(L*.0052*(1.05-.85*(h1.w>0.?reach/L:t)),.12), w2=max(L*.0024*(1.-.65*edge),.06), v1=exp(-off*off/(w1*w1)), v2=k>=0.&&k<n+.5?exp(-d2*d2/(w2*w2)):0.;
    float rg=L*.034, al=(side*1.25+3.3*(fuzz(vec2(xm,ym)*.3,s+3)-.5)+k*1.7)/rg, rung=abs(fract(al)-.5)*rg, v3=exp(-rung*rung/.0256)*.8*seen(.35,px), bend=fuzz(vec2(xm,ym)*.8,s+4)*.9, id;
    float v4=0., v5=0., skin=.33; if(px<.5) v4=(1.-smoothstep(0.,.16,cell(vec2(xm*.55+bend,ym*.55),s+5,id)))*seen(.3,px); if(px<.15) v5=(1.-smoothstep(0.,.2,cell(vec2(xm*1.9,ym*1.9+bend),s+6,id)))*seen(.12,px); if(px<.03) skin=mix(.33,min(cell(vec2(xm,ym)*16.,s+7,id),.6),seen(.05,px));
    float quilt=(1.-exp(-d2*d2/(gap*gap*.05)))*(1.-v1), hairs=smoothstep(.72,.95,fuzz(vec2(xm*3.+ym*1.2,ym*14.-xm*5.),s+8))*h2.x*seen(.08,px);
    high=.34*quilt-away*(.30*v1+.20*v2+.055*v3+.035*v4+.012*v5)+.012*skin+.03*hairs; if(under) high-=.68*quilt;
    shade=(.92+.16*age)*(.585+.24*v1+.13*v2+.045*v3+.03*v4+.015*v5+.10*cloud+.05*mott-.035*(1.-quilt)+.05*hairs+.06*(skin-.33)); pass=.66-.46*v1-.30*v2-.13*v3-.10*v4-.05*v5+.10*cloud;
    float old=dice(ivec2(s,9),1), margin=smoothstep(1.55-.5*old*old,1.8-.5*old*old,edge+.55*fuzz(vec2(xm,ym)*.25,s+10)), spots=smoothstep(.82,.90,fuzz(vec2(xm,ym)*.55,s+11)*.85+.15*fuzz(vec2(xm,ym)*2.4,s+18))*smoothstep(.62,.9,old); dry=max(margin,spots);
    if(margin>.97&&fuzz(vec2(xm,ym)*.4,s+12)>.66) discard;       // eaten and broken edges
  }
  vec3 N=raised(N0,high*.001); float mu=dot(up,w_sun.xyz), ao=.2+.8*clamp(vAo.x,0.,1.), sh=sunShade(toScene(vP+w_sun.xyz*.35*(.25+1.5*fract(own*7.3))),toScene(normalize(N0+w_sun.xyz*.6))/w_turn[0].w);
  float dust=(under?0.:1.)*smoothstep(.15,1.05,fuzz(vec2(xm*.09,ym*.022),s+13)*.45+.35*fuzz(vec2(xm,ym)*2.3,s+14)*seen(.4,px)+.25*exp(-side*.35))*.30*(.4+.6*max(dot(N0,up),0.)), here=smoothstep(.95,.35,d/d_form.w); dust*=here; dry*=.35+.65*here;
  float q=shade/.62; q=mix(q,q*q,.6); vec3 green=greens()*vTint*(.18+.80*q)*mix(vec3(1.),vec3(1.25,1.1,.7),fract(own*57.)*.35)+.0015; if(under) green=mix(green,vec3(dot(green,vec3(.3,.6,.1)))*vec3(1.02,1.12,.80),.25)*1.18;
  float bright=dot(greens(),vec3(.3,.6,.1)); vec3 straw=mix(vec3(.40,.27,.12),vec3(.20,.115,.05),smoothstep(.35,.75,fuzz(vec2(xm*.6,ym*.06),s+15)))*(.55+.65*shade); vec3 yellow=green*vec3(2.3,1.55,.75);
  vec3 alb=mix(green,yellow,smoothstep(.02,.35,dry)); alb=mix(alb,straw,smoothstep(.3,.75,dry)); alb=mix(alb,vec3(.30,.215,.14),dust); pass*=1.-.45*dry; pass*=1.-.6*dust; rough=clamp(rough+.22*dry+.35*dust+.10*(fuzz(vec2(xm,ym)*2.2,s+16)-.5)+(under?.16:0.),.2,.98);
  float nl=dot(N,w_sun.xyz), k=max(nl,0.)*.80, back=(max(-nl,0.)*.55+.05+pow(max(dot(-V,w_sun.xyz),0.),4.)*.45)*pass*1.5; vec3 through=alb*mix(vec3(1.35,1.30,.42),vec3(1.2,.95,.55),dry);
  vec3 L_=alb*(vSun*k*sh*mix(.55,1.,ao)+skyOn(N,up,ao)+bounce(mu,ao)*1.15+vec3(1.,.62,.32)*vAo.y*4.*(.62-.38*dot(N,up))*mix(.35,1.,ao))+through*(vSun*back*sh*mix(.4,1.,ao)+skyOn(-N,up,ao)*.35*pass);
  L_+=vSun*sh*shine(N,V,rough)*ao*mix(.45,.9,here)+mirrored(N,V,up,rough)*ao*.35;
  float dark=1.8*lifeDark(mu); if(dark>0.) L_+=dark*(lifeTone(.12+.55*fract(own*3.7+age))*(.9*lifeDots(vec2(xm,ym)/11.+own*7.,1.,.34)+.10*clamp((shade-.55)*4.,0.,1.))+alb*lifeTone(.35)*.7*ao);
  put(L_); }
)";
    static constexpr const char* kStemFs=R"(
in vec3 vD; in vec4 vU; flat in vec2 vKind;
void main(){ float d=length(vP); fade(clamp((d_form.w-d)/(d_form.w*.22),0.,.9999)); if(d>d_form.w) discard;
  vec3 V=normalize(-vP), up=normalize(vUp), G=normalize(vN); vec3 q=vU.xyz; float px=length(fwidth(q)), r=vU.w; if(dot(G,V)<0.) G=-G;       // centimetres
  float green=vKind.x, fibre=(fuzz(vec3(q.xy*22.,q.z*.7),3)-.5)*seen(.045,px), grain_=(fuzz(q*38.,5)-.5)*seen(.026,px), broad=fuzz(vec3(q.xy*2.5,q.z*.35),7)-.5, dots=smoothstep(.70,.78,fuzz(vec3(q.xy*9.,q.z*5.),9))*seen(.12,px);
  vec3 N=raised(G,(.012*fibre+.004*grain_+(green>.5?0.:.010*dots))*.01*min(1.,r*6.)); float mu=dot(up,w_sun.xyz), ao=.2+.8*clamp(vAo.x,0.,1.), nl=dot(N,w_sun.xyz), sh=sunShade(toScene(vP+w_sun.xyz*.08),toScene(G)/w_turn[0].w);
  vec3 stalk=mix(greens()*vTint*1.55*vec3(1.25,1.08,.7),vec3(.34,.24,.10),smoothstep(.05,.42,broad+.18))*(1.+.9*fibre), twig=w_bark.rgb*(.62+.9*fibre+.5*broad+.5*grain_)*mix(1.,1.5,dots); vec3 alb=vKind.y>.5?vec3(.38,.34,.27)*(.8+.6*broad):green>.5?stalk:r<.11?mix(twig,greens()*vTint*1.2,.45):twig;
  float rough=green>.5?.42:.72; put(alb*(vSun*max(nl,0.)*sh*mix(.55,1.,ao)+skyOn(N,up,ao)+bounce(mu,ao)+vec3(1.,.62,.32)*vAo.y*(.62-.38*dot(N,up)))+vSun*sh*shine(N,V,rough)*ao+mirrored(N,V,up,rough)*ao*.7); }
)";
    // Bark: metres round the stem and along it, no seam anywhere. Returns the height in mm; look: brightness, colour, lichen, cavity.
public:
    // How large what makes each kind of bark is, cm, and the mean of its look: brightness (of its square), colour, lichen, cavity. In the order of the kinds below. What a skin has for a colour from that; tint: of the tree.
    static constexpr const char* kRindSkin=R"(
const float kRindSize[10]=float[10](5.,3.5,5.,1.8,3.,9.,1.,10.,6.,9.);
const vec4 kRindMean[10]=vec4[10](vec4(.602,.111,.061,.94),vec4(.447,.178,.061,.52),vec4(.490,.42,.061,.70),vec4(.518,.10,.061,.80),vec4(.700,.079,0.,.97),vec4(.615,.186,.061,.96),vec4(.621,.211,0.,1.),vec4(.764,.052,.025,.95),vec4(.605,.21,.061,.80),vec4(.484,-.131,0.,.82));
vec3 rindSkin(int kind,vec4 k,vec3 q,float R,vec3 tint){
  float b=mix(.62,clamp(k.x,.08,1.),mix(.6,1.,min(1.,R*9.))); vec3 alb=young(barked(w_bark.rgb*(.30+2.7*b*b*.62)*tint),tint*(.6+.65*b),R);
  alb*=kind==2?mix(vec3(.86,.95,1.05),vec3(1.55,.86,.50),clamp(k.y,0.,1.)):kind==5?mix(vec3(1.),k.y>0.?vec3(.78,.86,.62):vec3(1.25,1.22,1.),min(abs(k.y),1.)):kind==4?mix(vec3(1.),vec3(1.18,.90,.68),k.y):mix(vec3(1.),vec3(1.22,.92,.66),clamp(k.y,-.3,1.));
  if(kind==6) alb=mix(greens()*tint*vec3(1.75,1.55,1.05)*b*1.6,vec3(.26,.17,.085)*b*1.6,k.y*.7);
  if(kind==0) alb=mix(alb,vec3(dot(alb,vec3(.33)))*vec3(1.08,1.02,.92),.45);
  if(kind==7) alb=mix(alb,vec3(dot(alb,vec3(.33)))*vec3(1.08,1.,.93),.5);
  return k.z>0.?mix(alb,mix(vec3(.30,.33,.27),vec3(.42,.33,.10),smoothstep(.62,.70,fuzz(q*9.,31)))*(.55+.8*b),min(k.z,1.)*.8):alb; }
)";
    static constexpr const char* kRind=R"(
// The noise of bark: as fuzz(), stirred once instead of twice. Much of a frame is made of it.
uint stir(uint h){ h=(h^h>>15u)*0x2c1b3c6du; return h^h>>14u; }
uvec4 stir(uvec4 h){ h=(h^h>>15u)*0x2c1b3c6du; return h^h>>14u; }
float haze(vec3 p,int s){ vec3 f=floor(p), u=p-f; ivec3 i=ivec3(f); u*=u*(3.-2.*u); uvec2 x=uvec2(ivec2(i.x,i.x+1))*0x9E3779B1u, y=uvec2(ivec2(i.y,i.y+1))*0x85EBCA77u, z=uvec2(ivec2(i.z,i.z+1)*31+s)*0xC2B2AE3Du; uvec4 h=x.xyxy^y.xxyy;
  vec4 a=mix(vec4(stir(h^z.x)>>8u),vec4(stir(h^z.y)>>8u),u.z); vec2 b=mix(a.xy,a.zw,u.y); return mix(b.x,b.y,u.x)/16777216.; }
float bit(vec3 p,int s,float w){ return w>0.?(haze(p,s)-.5)*w:0.; }
float many(vec3 p,int s){ return haze(p,s)*.55+haze(p*2.13+7.,s+1)*.29+haze(p*4.41+3.,s+2)*.16; }
float some(vec3 p,int s,float w){ return w>0.?(many(p,s)-.5)*w:0.; }
float ridged(vec3 p,int s){ return 1.-abs(haze(p,s)*2.-1.); }
// Plates between cracks: distance to the crack, number of the plate.
vec2 plates(vec3 p,int s){ ivec3 c=ivec3(floor(p)), w=c; float a=9., b=9.; for(int k=-1;k<=1;k++) for(int j=-1;j<=1;j++){ uint row=uint(c.y+j)*0x85EBCA77u^uint((c.z+k)*31+s)*0xC2B2AE3Du; for(int i=-1;i<=1;i++){ ivec3 q=c+ivec3(i,j,k); uint h=stir(uint(q.x)*0x9E3779B1u^row); vec3 d=vec3(q)+.12+.76*vec3(h&1023u,h>>10u&1023u,h>>20u&1023u)/1023.-p; float l=dot(d,d); if(l<a){ b=a; a=l; w=q; } else b=min(b,l); } } return vec2(sqrt(b)-sqrt(a),dice(w,s+13)); }
#define SEEN(x) (1.-smoothstep(.22,.6,px*100./(x)))
#ifdef PLAIN
// For a phone, whose near bark has the relief below: one field drawn out along or across the stem and a finer one, dark where it crosses its middle. The same mean, the same lichen, no repeat.
// How fine across and along, 1/cm; how much lighter and darker, how high, mm.
const vec4 kPlain[10]=vec4[10](vec4(.05,.33,.22,3.),vec4(.40,.075,.40,9.),vec4(.26,.14,.40,7.),vec4(.55,.48,.26,2.),vec4(.12,.55,.22,.5),vec4(.11,.08,.30,2.),vec4(2.,.05,.20,.3),vec4(.05,.16,.14,7.),vec4(.15,.014,.38,14.),vec4(.4,.05,.20,1.));
float rind(int kind,vec3 q,float R,float px,out vec4 look){
  vec4 f=kPlain[kind]; vec3 c=q*100.*f.xxy; float fine=1.-smoothstep(.2,.6,px*100.*max(f.x,f.y)*2.6), n=haze(c,1), v=abs(n*2.-1.), w=fine>0.?abs(haze(c*2.6+7.,2)*2.-1.):.34, t=mix(min(v,w+.25),v,.3)-.27, big=smoothstep(.02,.16,R); vec4 m=kRindMean[kind];
  if(kind==4) t=.10-1.5*smoothstep(.70,.76,n); else if(kind==5) t=smoothstep(.46,.54,n)-.5;      // dashes of a birch, maps of a plane
  look=vec4(m.x+f.z*t,m.y,0.,min(1.,m.w+f.z*1.2*t)); return f.w*big*t; }
#else
float rind(int kind,vec3 q,float R,float px,out vec4 look){
  float h=0., big=smoothstep(.02,.16,R); look=vec4(.62,0.,0.,1.); vec3 c=q*100.;      // centimetres
  if(kind==0){
    // A palm: scars of fallen fronds, every one a ledge that runs round the stem and dips under the old stalk; fibres and cracks along.
    float warp=1.7*(haze(vec3(c.xy*.045,c.z*.06),1)-.5)*2.+.55*(haze(vec3(c.xy*.21,c.z*.10),2)-.5)*2.+.16*(haze(vec3(c.xy*1.3,c.z*.2),3)-.5)*2., s=(c.z+warp)/6.2, n=floor(s), f=s-n, own=dice(ivec2(int(n),3),4), at=.16+.62*own;
    s=f<at?f/at:(f-at)/(1.-at); int ring=int(n)*2+(f<at?0:1); float len=6.2*(f<at?at:1.-at), up=s*len, down=(1.-s)*len;      // cm over the lower scar, under the next
    float ledge=smoothstep(0.,.28,up)*exp(-down*.30)*.0+exp(-up*.55)*3.2*smoothstep(0.,.10,up), lip=exp(-pow((up-.32)/.22,2.))*1.2, under_=exp(-down*down/.02)*-1.7;
    float strands=bit(vec3(c.xy*7.5,c.z*.33+float(ring)*3.),5,SEEN(.13)), fine=bit(vec3(c.xy*26.,c.z*1.1),6,SEEN(.038)), torn=smoothstep(.0,.9,up)*(1.-smoothstep(.9,1.8,up));
    float gap_=haze(vec3(c.xy*.95,c.z*.055+float(ring)*.35),7), crack=smoothstep(.055,.0,abs(gap_-.5))*smoothstep(.45,.62,haze(vec3(c.xy*.33,c.z*.13),8))*SEEN(.25), pits=smoothstep(.72,.80,haze(vec3(c.xy*3.3,c.z*1.7),9))*exp(-pow((up-.55)/.32,2.))*SEEN(.3), swell=many(vec3(c.xy*.16,c.z*.12),10)-.5;
    h=ledge+lip+under_+strands*(1.1+1.6*torn)+fine*.42-crack*3.6-pits*1.5+swell*3.;
    float old=haze(vec3(c.xy*.12,c.z*.10),11), grime=haze(vec3(c.xy*.6,c.z*.22),12);
    look.x=.60+.12*(old-.5)+.30*strands+.22*fine+.10*(grime-.5)-.30*crack-.22*exp(-down*down/.05)-.20*pits+.07*exp(-up*.8)+.10*(dice(ivec2(ring,1),6)-.5); look.y=.35*(grime-.4)+.3*exp(-up*1.2); look.w=1.-.65*crack-.55*exp(-down*down/.03)-.4*pits;
  } else if(kind==1){
    // An oak: long ridges that part and join again, deep furrows, the ridges broken across.
    float n1=SEEN(1.1), n2=SEEN(.9); vec3 w=c+vec3(haze(c*vec3(.34,.34,.11),1)-.5,haze(c*vec3(.34,.34,.11)+9.,1)-.5,0.)*4.4+vec3(bit(c*vec3(1.4,1.4,.5),11,n1),bit(c*vec3(1.4,1.4,.5)+9.,11,n1),0.)*.9; vec2 k=plates(vec3(w.xy*.36,w.z*.062),2), k2=n2>0.?mix(vec2(.3,.5),plates(vec3(w.xy*.95,w.z*.30)+7.,3),n2):vec2(.3,.5);
    float f=1.-smoothstep(.03,.42,k.x), g=(1.-smoothstep(.0,.20,k2.x))*(1.-f), deep=max(f,g*.42), scale=some(vec3(c.xy*1.7,c.z*.55),5,SEEN(.7)), fine=bit(vec3(c.xy*9.,c.z*2.2),6,SEEN(.11)), dust=bit(c*24.,7,SEEN(.042)), leaf_=n2>0.?many(vec3(c.xy*1.9,c.z*.5)+k2.y*9.,8)*6.:0., flake=(floor(leaf_)+smoothstep(.8,1.,fract(leaf_)))/6.*n2;
    h=big*(-13.*f*f-3.*g+2.2*(k2.y-.5)+3.5*flake)+2.4*scale*mix(.4,1.,big)+.9*fine+.28*dust; look.x=.68-.40*f-.16*g+.22*scale+.20*fine+.15*dust+.10*(k2.y-.5); look.y=.3*(scale+.1)+.25*f+.3*(k2.y-.5); look.w=1.-.75*f*big-.3*g;
  } else if(kind==2){
    // A pine: thick plates of thin leaves of bark, orange where they have come off.
    float n1=SEEN(.9); vec3 w=c+(vec2(haze(c*.33,1),haze(c*.33+5.,1))-.5).xxy*2.6; vec2 k=plates(vec3(w.xy*.24,w.z*.115),2); float crack=1.-smoothstep(.0,.24,k.x), lay=n1>0.?many(vec3(c.xy*.55,c.z*.33)+k.y*30.,3):.5, step_=floor(lay*9.)+smoothstep(.75,1.,fract(lay*9.)), rim=smoothstep(.70,.98,fract(lay*9.))*SEEN(.35), fine=bit(vec3(c.xy*7.,c.z*4.),4,SEEN(.14)), dust=bit(c*26.,5,SEEN(.038));
    h=big*(-9.*crack*crack+step_*.75*n1)+.6*fine+.22*dust+1.4*(k.y-.5)*big; look.x=.62-.42*crack+.05*(fract(step_*.37)-.5)*2.*n1+.16*fine+.13*dust+.12*(k.y-.5)-.10*rim; look.y=.75*mix(.5,fract(step_*.618),n1)+.2*(k.y-.5)+.5*crack; look.w=1.-.75*crack*big-.2*rim;
  } else if(kind==3){
    // A spruce: small round scales that lift at one side.
    vec2 k=plates(vec3(c.xy*.62,c.z*.52),1); float crack=1.-smoothstep(0.,.22,k.x), curl=smoothstep(0.,.55,k.x), fine=bit(vec3(c.xy*8.,c.z*5.),2,SEEN(.12)), dust=bit(c*27.,3,SEEN(.037)), broad=many(c*.12,4)-.5;
    h=mix(.45,1.,big)*(-2.6*crack+1.3*(k.y-.5)+.9*(1.-curl)*(1.-crack))+.45*fine+.18*dust+4.*broad*big; look.x=.60-.30*crack+.20*(k.y-.5)+.17*fine+.13*dust+.18*broad; look.y=.5*(k.y-.3); look.w=1.-.6*crack;
  } else if(kind==4){
    // A birch: white paper, dark dashes across, thin curls; black rifts on old wood.
    float w=(haze(c*vec3(.2,.2,.5),1)-.5)*1.6; vec3 p=vec3(c.xy*.42,(c.z+w)*3.3); float row=floor(p.z), at=fract(p.z), long_=haze(vec3(p.xy,row*7.3),2), dash=smoothstep(.70,.76,long_)*smoothstep(.36,.18,abs(at-.5))*SEEN(.22), peel=haze(vec3(c.xy*.13,(c.z+w)*.8),3), edge_=smoothstep(.035,.0,abs(peel-.60))*SEEN(.3), paper=bit(vec3(c.xy*.8,c.z*16.),4,SEEN(.062)), dust=bit(c*30.,5,SEEN(.033));
    float rift=big*smoothstep(.62,.74,many(vec3(c.xy*.085,c.z*.035),6)), rough_=many(vec3(c.xy*1.1,c.z*.7),7)-.5, z_=(c.z+w*1.6)*.34, scar=big*smoothstep(.70,.77,haze(vec3(c.xy*.17,floor(z_)*5.3),8))*smoothstep(.36,.14,abs(fract(z_)-.5+.3*(haze(c*.5,9)-.5)))*SEEN(1.6); h=.8*scar+.5*dash+.55*edge_+.10*paper+.06*dust+.35*smoothstep(.58,.62,peel)+rift*(5.*rough_-2.); look.x=.74-.36*scar-.40*dash*(1.-scar)+.10*edge_+.07*paper+.05*dust+.06*(peel-.5); look.x=mix(look.x,.30+.5*rough_,rift); look.y=.4*smoothstep(.60,.70,peel)*(1.-rift); look.w=1.-.35*rift;
  } else if(kind==6){
    // The stalk of a palm leaf: fine ribs, wax, brown scurf where it is old.
    float rib=bit(vec3(c.xy*9.,c.z*.12),1,SEEN(.11)), fine=bit(vec3(c.xy*32.,c.z*1.3),2,SEEN(.031)), scurf=smoothstep(.58,.74,haze(vec3(c.xy*11.,c.z*5.),3)*.45+.22*haze(vec3(c.xy*3.,c.z*1.2),3)+.4*haze(vec3(c.xy*.5,c.z*.09),4)), wide=many(vec3(c.xy*.4,c.z*.05),5)-.5;
    h=.30*rib+.05*fine+.12*scurf+.8*wide; look.x=.62+.28*rib+.12*fine+.25*wide; look.y=clamp(scurf+smoothstep(.62,.8,many(vec3(c.xy*.2,c.z*.03),6)),0.,1.);
  } else if(kind==7){
    // A baobab: a smooth skin that sags in folds round the trunk, dented, with corky pores and healed scars.
    vec3 w=c+vec3(0.,0.,(haze(c*.042,1)-.5)*28.); float place_=haze(c*.022,3), here_=smoothstep(.35,.65,place_), fold=here_>0.?ridged(vec3(w.xy*.022,w.z*.11),4):0., deep_=here_>0.?here_*smoothstep(.40,.62,haze(vec3(w.xy*.06,w.z*.04),14)):0., tuck=deep_>0.?deep_*pow(smoothstep(.66,1.,ridged(vec3(w.xy*.040,w.z*.17)+9.,5)),2.):0., dent=haze(c*vec3(.030,.030,.018),6)*.62+haze(c*vec3(.070,.070,.042)+7.,7)*.38-.5;
    float skin=some(vec3(w.xy*.8,w.z*1.5),7,SEEN(.8)), n3=SEEN(.3), line_=n3>0.?smoothstep(.80,1.,ridged(vec3(c.xy*1.9,c.z*2.6),8))*n3:0., fine=bit(c*7.,9,SEEN(.14)), dust=bit(c*25.,10,SEEN(.04)), n5=SEEN(.5), pore=n5>0.?smoothstep(.79,.85,haze(vec3(c.xy*1.1,c.z*1.9),11))*n5:0., scar=place_>.5?smoothstep(.5,.56,place_)*smoothstep(.72,.77,haze(vec3(c.xy*.12,c.z*.07),12)):0.;
    h=big*(34.*dent+9.*fold*here_-9.*tuck)+1.8*skin-.22*line_+.35*fine+.13*dust+.9*pore+scar*(2.5+3.*skin); look.x=.80+.10*skin+.06*dent-.17*tuck-.08*line_+.07*fine+.06*dust-.12*pore-.10*scar; look.y=.35*(place_-.45)+.25*scar+.2*tuck; look.w=1.-.5*tuck-.12*line_;
  } else if(kind==8){
    // A conifer giant: soft red fibre in long strips, deep furrows that part and meet.
    vec3 w=c+vec3(haze(c*vec3(.05,.05,.012),1)-.5,haze(c*vec3(.05,.05,.012)+9.,1)-.5,0.)*14.; float cut_=haze(vec3(w.xy*.13,w.z*.011),2)-.5, f=exp(-cut_*cut_/.0030), less=haze(vec3(w.xy*.42,w.z*.035),3)-.5, g=exp(-less*less/.0016)*(1.-f);
    float strand=bit(vec3(w.xy*1.9,w.z*.07),4,SEEN(.5)), hair=bit(vec3(c.xy*9.,c.z*.45),5,SEEN(.11)), dust=bit(vec3(c.xy*26.,c.z*3.),6,SEEN(.038)), loose=smoothstep(.63,.72,haze(vec3(w.xy*.9,w.z*.05),7))*SEEN(.5);
    h=big*(-26.*f-7.*g)+3.2*strand+1.1*hair+.25*dust+2.2*loose; look.x=.64-.40*f-.18*g+.22*strand+.24*hair+.12*dust+.10*loose; look.y=.5*strand+.35*(1.-f)*haze(c*.06,8)+.25*loose; look.w=1.-.8*f*big-.4*g;
  } else if(kind==9){
    // A green stem with ribs: cushions of short spines along each edge, wax between them.
    float a=atan(q.y,q.x)*1.90986, n=floor(a+.5), e=a-n, z=c.z/3.5+.5*mod(n,2.), k=fract(z)-.5, wool=exp(-(e*e/.010+k*k/.050))*SEEN(1.5), pale=bit(vec3(c.xy*13.,c.z*9.),2,SEEN(.08)), skin=bit(vec3(c.xy*24.,c.z*24.),3,SEEN(.042)), scar=smoothstep(.72,.80,haze(c*vec3(.5,.5,.35),4))*SEEN(1.);
    h=R*1000.*.10*(pow(.5+.5*cos(e*6.2831853),.8)-.6)+wool*(2.6+3.*pale)+.10*skin+.6*scar; look.x=.42+.16*cos(e*6.2831853)+.38*wool+.3*pale*wool+.07*skin+.12*scar; look.y=.3*wool-.15; look.w=1.-.35*(.5-.5*cos(e*6.2831853));
  } else {
    // A plane: plates fall and leave pale and olive maps, each a sheet lower than the last.
    vec3 w=c*vec3(.105,.105,.075); w+=(vec3(haze(w*3.,1),haze(w*3.+4.,1),haze(w*3.+8.,1))-.5)*.55; float a=many(w,2), b=many(w*1.7+11.,5), one=smoothstep(.50,.508,a), two=smoothstep(.53,.538,b), rim=max(smoothstep(.02,.0,abs(a-.504)),smoothstep(.02,.0,abs(b-.534)))*SEEN(.25), fine=bit(c*5.,6,SEEN(.2)), dust=bit(c*22.,7,SEEN(.045)), pore=smoothstep(.77,.83,haze(c*2.6,8))*SEEN(.3);
    h=1.6*one+1.2*two+.3*fine+.12*dust+.35*pore+3.*(many(c*.05,9)-.5); look.x=.80-.24*one-.16*two+.07*fine+.06*dust-.10*pore-.14*rim; look.y=.6*two-.5*(1.-one)*(1.-two)+.1; look.w=1.-.3*rim;
  }
  return h; }
#endif
// The same at any distance: what a pixel cannot show any more goes over into its mean, so the bark far away has the colour of the bark within reach, and what is still seen of it lies where it lay.
float g_keep;
float bark(int kind,vec3 q,float R,float px,out vec4 look){
  vec3 c=q*100.; float size=kind==9?R*100.:kRindSize[kind], h=0.; look=kRindMean[kind]; look.w=mix(1.,look.w,smoothstep(.02,.16,R)); g_keep=(1.-smoothstep(.08,.32,px*100./size))*smoothstep(2.,6.,R/px);      // a limb a few pixels wide shows no pattern
  if(g_keep>0.){ vec4 near_; h=rind(kind,q,R,px,near_)*g_keep; look=vec4(mix(look.xy,near_.xy,g_keep),look.z,mix(look.w,near_.w,g_keep)); }
  look.x*=1.+.20*(haze(q*vec3(2.3,2.3,.9)+5.,35)-.5)*smoothstep(.03,.12,R)*(1.-smoothstep(.2,.5,px));
  // Lichen: grey and mustard crusts with a paler rim, on the older wood.
  float crusts=1.-smoothstep(.9,2.8,px*100.), old=smoothstep(.03,.09,R); look.z*=old*(1.-crusts); if(kind==4||kind==6||kind==9||R<.03||crusts<=0.) return h;
#ifdef PLAIN
  vec3 ls=vec3(c.xy*.21,c.z*.17)+40.; float ll=haze(ls,20)*.55; if(ll<.29) return h; ll+=haze(ls*2.13+7.,21)*.29; if(ll<.50) return h; ll+=haze(ls*4.41+3.,22)*.16;
  float spot=smoothstep(kind==7?.68:.645,kind==7?.72:.69,ll)*old*crusts; look.z+=spot*.75; return h+spot*.5; }
#else
  float torn=SEEN(.9); vec3 lp=c+vec3(bit(c*1.1,24,torn),bit(c*1.1+9.,24,torn),bit(c*1.1+5.,24,torn))*2.4, lq=vec3(lp.xy*.21,lp.z*.17)+40.; float l=haze(lq,20)*.55; if(l<.29) return h;      // most places have none
  l+=haze(lq*2.13+7.,21)*.29; if(l<.44) return h;
  l+=haze(lq*4.41+3.,22)*.16+.10*bit(c*2.7,21,SEEN(.4))+.05*bit(c*8.,22,SEEN(.12)); if(l<.64) return h;
  float crust=smoothstep(.655,.685,l)*old*smoothstep(.25,.5,haze(c*4.,25)+.6*(l-.6)*6.)*crusts, warts=bit(c*6.5,23,SEEN(.15)); if(kind==7) crust*=smoothstep(.70,.74,l);
  h+=crust*(.5+.9*warts); look.z+=crust*(.75+.5*warts); return h; }
#endif
)";
    // The light on bark, for the relief within reach and for the models beyond it (kModelFs). q: metres round the stem and along it; coarse: how much larger than it is a pixel counts;
    // open: how much sky; lamp: of a street; a: the number of the tree.
    static constexpr const char* kRindLit=R"(
vec3 barkLit(int kind,vec3 q,float R,float coarse,vec3 G,vec3 up,float open,float lamp,float a,out vec3 N,out vec3 alb,out float ao){
  float away=length(vP), far=smoothstep(8.,40.,away), px=length(vec2(length(dFdx(vP)),length(dFdy(vP))))*.75*coarse; vec3 V=vP/-away; vec4 k; float h=bark(kind,q,R,px,k)*min(1.,R*9.); N=raised(G,h*.001);
  float mu=dot(up,w_sun.xyz), nl=dot(N,w_sun.xyz), sh=nl>0.?sunShade(toScene(vP),toScene(G)/w_turn[0].w)*mix(1.,smoothstep(.15,.75,k.w+nl*.4),.7):0.;      // the side away from the sun asks no shadow map
  ao=(.2+.8*clamp(open,0.,1.))*mix(1.,k.w,.85);
  float dust=smoothstep(.1,.8,dot(N,up))*.55+.22*smoothstep(.55,.2,k.w); alb=white(mix(rindSkin(kind,k,q,R,vTint),vec3(.30,.215,.14),clamp(dust,0.,.6)*(kind==4?.4:.8)),N,up,.7);
  float rough=kind==6?.42:.86; vec3 L=alb*(vSun*max(nl,0.)*sh*mix(mix(.55,1.,ao),mix(.3,1.,smoothstep(.4,.8,open)),far)+skyOn(N,up,ao)+bounce(mu,ao)*1.3+vec3(1.,.62,.32)*lamp*.5*(.62-.38*dot(N,up))*mix(.35,1.,ao))+vSun*sh*shine(N,V,rough)*ao+mirrored(N,V,up,rough)*ao*.5;
  // Threads of light in the cracks, most of them near the root. What is lit so lights the leaves around.
  float dark=1.8*lifeDark(mu); if(dark>0.){ float low=exp(-max(q.z,0.)*.35), veins=mix(.12,smoothstep(.12,.55,1.-k.w),g_keep)*smoothstep(.42,.62,fuzz(q*vec3(3.,3.,1.1)+11.,33));
    L+=dark*mix(lifeTone(.80+.2*fuzz(q*9.,31))*veins*(.22+1.5*low)+alb*lifeTone(.4)*.7,lifeOf(a)*(lifeTone(.80+.2*fract(a*5.3))*veins*(.25+1.9*low)+alb*lifeTone(.12+.55*fract(a*23.7))*.9),far); }
  return L; }
)";
private:
    static constexpr const char* kRindVs=R"(
layout(location=0) in vec2 a_at; uniform highp sampler2D tex4;
out vec3 vP; out vec3 vN; out vec3 vUp; out vec3 vTint; out vec4 vU; out vec2 vAo;
vec4 near(int i){ return texelFetch(tex4,ivec2(i%512,i/512),0); }
void main(){
  int i=int(d_form.x)+gl_InstanceID*11; vec3 k=vec3(1.-a_at.x-a_at.y,a_at); vec4 P0=near(i), N0=near(i+1), U0=near(i+2), P1=near(i+3), N1=near(i+4), U1=near(i+5), P2=near(i+6), N2=near(i+7), U2=near(i+8), F=near(i+9), M=near(i+10);
  vec4 P=P0*k.x+P1*k.y+P2*k.z, U=U0*k.x+U1*k.y+U2*k.z; vec3 N=normalize(N0.xyz*k.x+N1.xyz*k.y+N2.xyz*k.z); float R=N0.w*k.x+N1.w*k.y+N2.w*k.z;
  // A round stem, not a prism: each corner's own plane pulls the point out.
  vec3 q=P.xyz; q+=(N0.xyz*dot(P0.xyz-q,N0.xyz)*k.x+N1.xyz*dot(P1.xyz-q,N1.xyz)*k.y+N2.xyz*dot(P2.xyz-q,N2.xyz)*k.z)*.75;
  vec3 up=normalize(F.xyz+w_eye.xyz), x, z; axes(up,F.w,x,z); float d=length(q), in_=smoothstep(0.,.35,1.-d/d_form.w); vec4 look; vec3 c=vec3(normalize(U.xy+1e-6)*R,U.z);
  float h=bark(int(d_form.y),c,R,.004,look); q+=N*(h*.001*min(1.,R*9.)*in_);
  float T=w_turn[2].w, gust=(sin(T*.9+dot(F.xyz+w_eye.xyz,x)*.05)*.6+sin(T*.37+F.w*9.)*.5)*.5; q+=x*gust*M.x*.014*P.w*P.w;
  vP=q; vN=N; vUp=up; vU=vec4(U.xy,U.z,R); vTint=toned(M.y,d_form.z); vAo=vec2(U.w,M.z*lamps(up,max(dot(vP-F.xyz,up),0.))); { vec3 b=F.xyz; LIGHT(vP,up); } vec3 s=toScene(vP); gl_Position=w_clip*vec4(place(s),1.); }
)";
    // Bark with pictures of its own: their relief stands out as vertices, and where a texel grows larger than a pixel fibres, grains and pores go on inside it,
    // laid in the plane of the picture. Their lattices repeat with the tile, so there is no seam round a trunk.
    static constexpr const char* kOwnVs=R"(
layout(location=0) in vec2 a_at; uniform highp sampler2D tex2,tex4;
out vec3 vP; out vec3 vN; out vec3 vUp; out vec3 vTint; out vec4 vU; out vec2 vAo; out vec3 vL;
vec4 near(int i){ return texelFetch(tex4,ivec2(i%512,i/512),0); }
void main(){
  int i=int(d_form.x)+gl_InstanceID*11; vec3 k=vec3(1.-a_at.x-a_at.y,a_at); vec4 P0=near(i), N0=near(i+1), U0=near(i+2), P1=near(i+3), N1=near(i+4), U1=near(i+5), P2=near(i+6), N2=near(i+7), U2=near(i+8), F=near(i+9), M=near(i+10);
  vec4 P=P0*k.x+P1*k.y+P2*k.z, U=U0*k.x+U1*k.y+U2*k.z; vec3 N=normalize(N0.xyz*k.x+N1.xyz*k.y+N2.xyz*k.z); float R=N0.w*k.x+N1.w*k.y+N2.w*k.z, H=M.x;
  vec3 up=normalize(F.xyz+w_eye.xyz), x, z, q=P.xyz; axes(up,F.w,x,z); vL=vec3(dot(q-F.xyz,x),dot(q-F.xyz,up),dot(q-F.xyz,z));
  q+=(N0.xyz*dot(P0.xyz-q,N0.xyz)*k.x+N1.xyz*dot(P1.xyz-q,N1.xyz)*k.y+N2.xyz*dot(P2.xyz-q,N2.xyz)*k.z)*.75;
  float d=length(q), in_=smoothstep(0.,.35,1.-d/d_form.w), deep=min(d_view.y,R*.2);
  q+=N*((barkHigh(tex2,U.xy,vL,U.z)-.6)*deep*in_);
  float T=w_turn[2].w, gust=(sin(T*.9+dot(F.xyz+w_eye.xyz,x)*.05)*.6+sin(T*.37+F.w*9.)*.5)*.5; q+=x*gust*H*.014*P.w*P.w;
  vP=q; vN=N; vUp=up; vU=vec4(U.xy,deep,U.z); vTint=vec3(M.y); vAo=vec2(U.w,F.w); { vec3 b=F.xyz; LIGHT(vP,up); } vec3 s=toScene(vP); gl_Position=w_clip*vec4(place(s),1.); }
)";
    static constexpr const char* kOwnFs=R"(
in vec4 vU; in vec3 vL; uniform sampler2D tex1,tex2;
// Noise with n cells a tile.
float woven(vec2 uv,vec2 n,int s){ vec2 p=uv*n, f=floor(p), u=p-f; ivec2 m=ivec2(n), a=ivec2(mod(f,n)), b=ivec2((a.x+1)%m.x,(a.y+1)%m.y); u*=u*(3.-2.*u); return mix(mix(dice(a,s),dice(ivec2(b.x,a.y),s),u.x),mix(dice(ivec2(a.x,b.y),s),dice(b,s),u.x),u.y); }
vec3 framed(vec3 N,vec2 uv,vec2 m){ vec3 a=dFdx(vP), b=dFdy(vP); vec2 c=dFdx(uv), d=dFdy(uv); vec3 e=cross(b,N), f=cross(N,a), T=e*c.x+f*d.x, B=e*c.y+f*d.y; float k=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-30)); return normalize(T*(k*m.x)-B*(k*m.y)+N*sqrt(max(.05,1.-dot(m,m)))); }
void main(){ float d=length(vP); fade(clamp((d_form.w-d)/(d_form.w*.22),0.,.9999)); if(d>d_form.w) discard; vec3 V=normalize(-vP), up=normalize(vUp), G=normalize(vN); if(dot(G,V)<-.2) G=-G;
  vec2 uv=vU.xy; Bark b=barkOf(tex1,tex2,uv,vL,vU.w,d,dot(G,up),dot(G,barkShade(up))); vec3 alb=b.alb; float cm=max(d_view.x*100.,1.), px=length(vec2(length(dFdx(vP)),length(dFdy(vP))))*75., bare_=1.-b.moss;      // centimetres
  #define FINE(n,k) (1.-smoothstep(.22,.6,px*(n)/cm))*k
  vec2 a=ceil(vec2(cm*3.4,cm*.42)), h=ceil(vec2(cm*8.,cm*2.6)), e=ceil(vec2(cm*24.)); vec2 bent=uv+(vec2(woven(uv,ceil(vec2(cm*1.7,cm*.8)),13),woven(uv,ceil(vec2(cm*1.3,cm*1.1)),15))-.5)*vec2(.8,1.1)/cm;     // bent, or the cells of the noise show as squares
  float strand=(woven(bent,a,3)-.5)*FINE(a.x,1.), hair=(woven(bent,h,5)-.5)*FINE(h.x,1.), grain_=(woven(uv,e,7)-.5)*FINE(e.x,1.), flake=woven(bent,ceil(vec2(cm*1.1,cm*.55)),9), step_=(smoothstep(0.,.13,abs(flake-.5))-.75)*FINE(cm*5.,1.), pore=smoothstep(.76,.90,woven(bent,ceil(vec2(cm*2.2,cm*1.5)),11))*FINE(cm*2.2,1.), rich=clamp(vU.z/.012,.12,1.);
  float cushion=b.moss>0.?b.moss*(fuzz(vL*150.,47)*1.4*FINE(cm*1.5,1.)+fuzz(vL*420.,48)*.6*FINE(cm*4.2,1.)):0.;      // stems of moss, a few millimetres high
  vec3 N=raised(framed(G,uv,b.tilt),((rich*(1.5*strand+.75*step_)+.55*hair*(.4+.6*rich)+.16*grain_-.7*pore*rich)*bare_+cushion*1.6+b.crust*(.5+.5*hair))*.001);
  alb*=vTint*clamp(1.+(.55*strand*rich+.40*hair+.34*grain_+.22*step_*rich-.35*pore*rich)*bare_,.3,1.8); alb=white(alb,N,up,.7);
  float hole=clamp(b.pit,0.,1.)*mix(.35,1.,rich), mu=dot(up,w_sun.xyz), ao=(.2+.8*clamp(vAo.x,0.,1.))*(1.-.68*hole), nl=dot(N,w_sun.xyz), sh=sunShade(toScene(vP),toScene(G)/w_turn[0].w)*(1.-.75*hole), rough=clamp(b.rough+.15*hair,.3,1.);
  float dark=1.8*ownDark(mu,d_view.z); vec3 own=vec3(0.); if(dark>0.) own=lifeOf(vAo.y)*dark*(lifeTone(.80+.2*fract(vAo.y*5.3))*smoothstep(.55,.15,b.high)*(.25+1.9*exp(-max(vL.y,0.)*.35))+alb*lifeTone(.4)*.7);
  put(alb*(vSun*max(nl,0.)*sh*mix(.55,1.,ao)+skyOn(N,up,ao)+bounce(mu,ao)*1.3)+vSun*sh*shine(N,V,rough)*ao+mirrored(N,V,up,rough)*ao*.35+own); }
)";
    static constexpr const char* kRindFs=R"(
in vec4 vU;
void main(){ float d=length(vP); fade(clamp((d_form.w-d)/(d_form.w*.22),0.,.9999)); if(d>d_form.w) discard; vec3 G=normalize(vN), N, alb; if(dot(G,normalize(-vP))<-.2) G=-G; float ao;
  put(barkLit(int(d_form.y+.5),vec3(normalize(vU.xy)*vU.w,vU.z),vU.w,1.,G,normalize(vUp),vAo.x,vAo.y,0.,N,alb,ao)); }
)";
};

} // namespace genesis::world

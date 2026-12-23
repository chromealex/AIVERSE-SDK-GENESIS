#pragma once
// What a disaster left on the map and not at one point: ground or sea bed that was searched, a strip where debris fell, a line, single finds.
// One place at a time, the one whose card is open (world_trace). Data: traces.txt, written by tools/places/traces.py. docs/places.md, "Следы".
//
// Areas and lines are one sheet laid on the ground, with the distance to every outline in a texture: sharp from orbit and from a kilometre alike.
// It is a drawing on the map and not a thing: nothing hides it but the round of the Earth, and near the ground it is gone.
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

/// One line of traces.txt after the name of its place: `area CHANNEL lon lat lon lat …` a ring, rings of one channel are taken even and odd;
/// `line CHANNEL lon lat …`; `dots SIZE R G B lon lat …`; `colour CHANNEL R G B FILL`. Channels 0..3, a later one lies above.
struct Trace {
    struct Path { int channel=0; bool closed=false; std::vector<std::array<double,2>> at; };
    struct Dots { float size=3, colour[3]{1,1,1}; std::vector<std::array<double,2>> at; };
    std::string id; std::vector<Path> paths; std::vector<Dots> dots; float colour[4][4]{};   // rgb linear, share of the fill
    double west=1e9, east=-1e9, south=1e9, north=-1e9;                                      // of the paths

    static bool read(std::string_view text, std::vector<Trace>& all) {
        std::istringstream in{std::string(text)}; std::string line; all.clear();
        while (std::getline(in,line)) {
            std::istringstream s(line); std::string id, kind; if (!(s>>id) || id[0]=='#') continue;
            if (!(s>>kind)) return false;
            if (all.empty() || all.back().id!=id) all.push_back({.id=id});
            auto& t=all.back(); const auto points=[&](auto& to) { double a, b; while (s>>a>>b) { if (std::fabs(a)>180 || std::fabs(b)>89) return false; to.push_back({a,b}); } return s.eof(); };
            if (kind=="area" || kind=="line") {
                Path p; p.closed=kind=="area"; if (!(s>>p.channel) || p.channel<0 || p.channel>3 || !points(p.at) || p.at.size()<(p.closed ? 3u : 2u)) return false;
                for (const auto& q:p.at) { t.west=std::min(t.west,q[0]); t.east=std::max(t.east,q[0]); t.south=std::min(t.south,q[1]); t.north=std::max(t.north,q[1]); }
                t.paths.push_back(std::move(p));
            } else if (kind=="dots") { Dots d; if (!(s>>d.size>>d.colour[0]>>d.colour[1]>>d.colour[2]) || !points(d.at) || d.at.empty()) return false; t.dots.push_back(std::move(d)); }
            else if (kind=="colour") { int c=-1; if (!(s>>c) || c<0 || c>3) return false; for (float& v:t.colour[c]) if (!(s>>v)) return false; }
            else return false;
        }
        return !all.empty();
    }

    /// The sheet: four signed distances to outlines, .5 on the outline, more inside, `reach` cells wide each way. Rows from the south.
    struct Sheet { int width=0, height=0; double west=0, south=0, step=0, squeeze=1; std::vector<std::uint8_t> cells; };
    static constexpr double kReach=16;
    Sheet sheet(int side) const {
        Sheet o; if (paths.empty()) return o;
        o.squeeze=std::cos((south+north)*.5*planet::kPi/180); const double w=(east-west)*o.squeeze, h=north-south, edge=std::max(w,h)*.03+1e-4;
        o.step=(std::max(w,h)+2*edge)/side; o.width=std::max(4,int(std::ceil((w+2*edge)/o.step))); o.height=std::max(4,int(std::ceil((h+2*edge)/o.step))); o.west=west-edge/o.squeeze; o.south=south-edge;
        const std::size_t n=std::size_t(o.width)*std::size_t(o.height); std::vector<float> far(n*4,float(kReach)); std::vector<std::uint8_t> in(n*4,0);
        const auto X=[&](double lon) { return (lon-o.west)*o.squeeze/o.step-.5; }; const auto Y=[&](double lat) { return (lat-o.south)/o.step-.5; };
        for (const auto& p:paths) {
            const std::size_t m=p.at.size(), c=std::size_t(p.channel);
            for (std::size_t i=0;i+(p.closed ? 0 : 1)<m;++i) {
                const auto &a=p.at[i], &b=p.at[(i+1)%m]; const double ax=X(a[0]), ay=Y(a[1]), dx=X(b[0])-ax, dy=Y(b[1])-ay, q=dx*dx+dy*dy;
                const int x0=std::max(0,int(std::min(ax,ax+dx)-kReach)), x1=std::min(o.width-1,int(std::max(ax,ax+dx)+kReach)+1), y0=std::max(0,int(std::min(ay,ay+dy)-kReach)), y1=std::min(o.height-1,int(std::max(ay,ay+dy)+kReach)+1);
                for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
                    const double t=q>0 ? std::clamp(((x-ax)*dx+(y-ay)*dy)/q,0.,1.) : 0; float& f=far[(std::size_t(y)*o.width+x)*4+c]; f=std::min(f,float(std::hypot(x-ax-t*dx,y-ay-t*dy)));
                }
                if (p.closed) for (int y=std::max(0,int(std::ceil(std::min(ay,ay+dy))));y<o.height && y<std::max(ay,ay+dy);++y)
                    for (int x=std::max(0,int(std::ceil(ax+(y-ay)/dy*dx)));x<o.width;++x) in[(std::size_t(y)*o.width+x)*4+c]^=1;
            }
        }
        o.cells.resize(n*4); for (std::size_t i=0;i<n*4;++i) o.cells[i]=std::uint8_t(std::lround(std::clamp(127.5+(in[i] ? 1 : -1)*far[i]/kReach*127.5,0.,255.)));
        return o;
    }
};

class Traces final : public Layer {
public:
    using Height=std::function<double(Vec direction)>;       // of the ground over the radius, m; NaN while nobody knows
    Traces(Height h, std::function<const Air*(int)> air, int side=1024) : height_(std::move(h)), air_(std::move(air)), side_(side) {}
    const char* name() const override { return "traces"; }
    void body(int b) { body_=b; }
    bool file(gfx::Device&, const std::uint8_t* b, std::size_t n) override { std::vector<Trace> all; if (!Trace::read({reinterpret_cast<const char*>(b),n},all)) return false; all_=std::move(all); made_=-1; return true; }
    /// The place whose card is open; an unknown or empty name: none. True when it has something here.
    bool choose(const std::string& id) { chosen_=-1; for (std::size_t i=0;i<all_.size();++i) if (all_[i].id==id) chosen_=int(i); return chosen_>=0; }
    bool shown() const { return drawn_; }

    bool init(gfx::Device& dev) override {
        const std::string air=std::string(AIVERSE_GLSL_FRAME)+kBlock+airGlsl(4);
        const auto make=[&](gfx::ShaderHandle& s, gfx::PipelineHandle& p, const char* v, const char* f, const char* label) {
            const std::string a=air+kPlaceGlsl+v, b=air+f; gfx::ShaderDesc d; d.glslVertex=a.c_str(); d.glslFragment=b.c_str(); d.uniformSlots=3; d.textureSlots=7; d.label=label; s=dev.createShader(d); if (!s.valid()) return false;
            gfx::PipelineDesc q; q.shader=s; q.stride=8; q.indexType=gfx::IndexType::UInt16; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthTest=q.depthWrite=false; q.attrs[0]={0,gfx::VertexFormat::Float2,0}; q.attrCount=1; q.label=label;
            p=dev.createPipeline(q); return p.valid(); };
        if (!make(sheetShader_,sheetPipe_,kSheetVertex,kSheetFragment,"traces, sheet") || !make(dotShader_,dotPipe_,kDotVertex,kDotFragment,"traces, finds")) return false;
        std::vector<float> v; std::vector<std::uint16_t> x;
        for (int j=0;j<=kGrid;++j) for (int i=0;i<=kGrid;++i) { v.push_back(float(i)); v.push_back(float(j)); }
        for (int j=0;j<kGrid;++j) for (int i=0;i<kGrid;++i) { const int a=j*(kGrid+1)+i; for (int k:{a,a+1,a+kGrid+1,a+kGrid+1,a+1,a+kGrid+2}) x.push_back(std::uint16_t(k)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="traces"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=x.size()*2; b.data=x.data(); index_=dev.createBuffer(b);
        gfx::TextureDesc t; t.width=kGrid+1; t.height=kGrid+1; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="traces, where"; where_=dev.createTexture(t);
        return points_.valid() && index_.valid() && where_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        drawn_=false; if (chosen_<0 || f.pixels<60) return;
        fade_=float(std::clamp((f.altitude-1500)/4500,0.,1.)); if (fade_<=0) return;
        const auto& t=all_[std::size_t(chosen_)];
        if (made_!=chosen_) {
            made_=chosen_; if (sheet_.valid()) { dev.destroyTexture(sheet_); sheet_={}; }
            map_=t.sheet(side_); if (map_.width) { gfx::TextureDesc d; d.width=map_.width; d.height=map_.height; d.data=map_.cells.data(); d.filter=gfx::Filter::Linear; d.label="traces, outlines"; sheet_=dev.createTexture(d); }
            map_.cells.clear(); map_.cells.shrink_to_fit(); ups_.clear();
            for (int j=0;j<=kGrid && map_.width;++j) for (int i=0;i<=kGrid;++i) ups_.push_back({planet::direction(map_.south+map_.step*map_.height*j/kGrid,map_.west+map_.step*map_.width*i/kGrid/map_.squeeze),0});
            finds_.clear(); for (std::size_t k=0;k<t.dots.size();++k) for (const auto& p:t.dots[k].at) finds_.push_back({planet::direction(p[1],p[0]),0,int(k)}); next_=0;
        }
        // Heights come as the ground loads: a part of the points asks again in every frame.
        const std::size_t all=ups_.size()+finds_.size();
        for (std::size_t k=0;k<std::min<std::size_t>(all,600);++k,next_=(next_+1)%all) { auto& u=next_<ups_.size() ? ups_[next_] : finds_[next_-ups_.size()]; const double h=height_(u.up); if (std::isfinite(h)) u.high=std::max(h,0.); }
        const auto put=[&](const Spot& s, float w) { const auto p=f.toScene(s.up*(f.radius+s.high)); return std::array<float,4>{p.x,p.y,p.z,w}; };
        if (sheet_.valid()) { std::vector<std::array<float,4>> v; v.reserve(ups_.size()); for (const auto& u:ups_) v.push_back(put(u,0)); dev.updateTexture(where_,0,0,kGrid+1,kGrid+1,v.data(),(kGrid+1)*16); }
        if (!finds_.empty()) {
            const int rows=int((finds_.size()*2+kRow-1)/kRow); std::vector<std::array<float,4>> v(std::size_t(rows)*kRow);
            for (std::size_t i=0;i<finds_.size();++i) { const auto& d=t.dots[std::size_t(finds_[i].kind)]; v[2*i]=put(finds_[i],d.size); v[2*i+1]={d.colour[0],d.colour[1],d.colour[2],0}; }
            if (rows>rows_) { if (dots_.valid()) dev.destroyTexture(dots_); gfx::TextureDesc d; d.width=kRow; d.height=rows; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="traces, finds"; dots_=dev.createTexture(d); rows_=rows; }
            dev.updateTexture(dots_,0,0,kRow,rows,v.data(),kRow*16);
        }
        block_.view[0]=float(f.unit); block_.view[1]=fade_; block_.view[2]=float(f.width); block_.view[3]=float(f.height); std::memcpy(block_.colour,t.colour,sizeof block_.colour);
        block_.size[0]=float(map_.width); block_.size[1]=float(map_.height); block_.size[2]=float(std::clamp(f.height/900.,1.,3.)); drawn_=true;
    }
    void submit(aiverse::render::Renderer3D& r, const Frame&) override { renderer_=&r; }
    void blend(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ && drawn_ ? air_(f.body) : nullptr; if (!a || !a->sheets || !renderer_) return;
        const auto draw=[&](gfx::PipelineHandle p, gfx::TextureHandle one, gfx::TextureHandle two, int index, std::size_t n) {
            dev.setPipeline(p); bindSun(*renderer_); a->bind(dev,4); dev.setTexture(1,one); if (two.valid()) dev.setTexture(2,two); dev.setVertexBuffer(points_,0); dev.setIndexBuffer(index_); dev.setUniforms(0,&block_,sizeof block_); dev.drawIndexed(std::uint32_t(index),0,0,std::uint32_t(n)); };
        if (sheet_.valid()) draw(sheetPipe_,where_,sheet_,kGrid*kGrid*6,1);
        if (!finds_.empty()) draw(dotPipe_,dots_,{},6,finds_.size());
    }
    void shutdown(gfx::Device& dev) override {
        for (auto* t:{&where_,&sheet_,&dots_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; }
        for (auto* b:{&points_,&index_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&sheetPipe_,&dotPipe_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&sheetShader_,&dotShader_}) if (s->valid()) { dev.destroyShader(*s); *s={}; }
        made_=-1; rows_=0;
    }

private:
    static constexpr int kGrid=96, kRow=256;
    struct Spot { Vec up; double high=0; int kind=0; };
    struct Block { float view[4], size[4], colour[4][4]; };      // unit, fade, picture; cells of the sheet, pixels of a line; colours
    Height height_; std::function<const Air*(int)> air_; int side_, body_=-1, chosen_=-1, made_=-1, rows_=0; std::vector<Trace> all_; Trace::Sheet map_; std::vector<Spot> ups_, finds_; std::size_t next_=0;
    gfx::ShaderHandle sheetShader_, dotShader_; gfx::PipelineHandle sheetPipe_, dotPipe_; gfx::BufferHandle points_, index_; gfx::TextureHandle where_, sheet_, dots_;
    aiverse::render::Renderer3D* renderer_=nullptr; Block block_{}; float fade_=0; bool drawn_=false;

    static constexpr const char* kBlock="\nlayout(std140) uniform U0 { vec4 t_view; vec4 t_size; vec4 t_colour[4]; };\n";
    // t_up: how far the ground there is turned to the eye; the far side of the Earth has it below zero.
    static constexpr const char* kSheetVertex=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec2 a_spot; out vec2 v_cell; out float v_seen; out float v_day;
void main() {
    vec3 p=texelFetch(tex1,ivec2(a_spot),0).xyz,far=p*t_view.x,up=normalize(far+aEye.xyz); v_cell=a_spot/96.0; v_seen=dot(up,-normalize(p)); v_day=smoothstep(-0.12,0.25,dot(up,aTo.xyz));
    gl_Position=u_viewProj*vec4(place(p),1.0);
}
)";
    static constexpr const char* kSheetFragment=R"(
uniform mediump sampler2D tex2;
in vec2 v_cell; in float v_seen; in float v_day; layout(location=0) out vec4 o_color;
void main() {
    if(v_seen<=0.0) discard;
    vec4 s=(texture(tex2,v_cell)*255.0-127.5)*(16.0/127.5); vec2 c=v_cell*t_size.xy; float cell=max(length(vec2(length(dFdx(c)),length(dFdy(c))))*0.7071,1e-5);    // cells in a pixel
    vec3 sum=vec3(0.0); float a=0.0;
    for(int i=0;i<4;++i) {
        float d=s[i]/cell,line=clamp(t_size.z*0.8+0.5-abs(d),0.0,1.0)*step(abs(s[i]),15.0),in1=clamp(d+0.5,0.0,1.0),w=max(line*0.92,in1*t_colour[i].w)*step(0.001,dot(t_colour[i],vec4(1.0)));
        sum=mix(sum,t_colour[i].rgb,w); a=mix(a,1.0,w);
    }
    a*=t_view.y*smoothstep(0.0,0.06,v_seen); if(a<0.004) discard;
    o_color=vec4(rtsEncodeScene(sum/max(a/max(t_view.y*smoothstep(0.0,0.06,v_seen),1e-3),1e-3)*mix(0.18,0.62,v_day))*a,a);
}
)";
    static constexpr const char* kDotVertex=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec2 a_spot; out vec2 v_spot; flat out vec3 v_colour; flat out float v_seen; flat out float v_pixels;
void main() {
    ivec2 t=ivec2((gl_InstanceID*2)&255,(gl_InstanceID*2)>>8); vec4 at=texelFetch(tex1,t,0); v_colour=texelFetch(tex1,t+ivec2(1,0),0).rgb;
    vec3 up=normalize(at.xyz*t_view.x+aEye.xyz); v_seen=smoothstep(0.0,0.08,dot(up,-normalize(at.xyz))); v_pixels=at.w*t_size.z+1.5; v_spot=(a_spot*2.0-1.0)*v_pixels;
    gl_Position=u_viewProj*vec4(place(at.xyz),1.0); gl_Position.xy+=v_spot*2.0/t_view.zw*gl_Position.w; if(v_seen<=0.0) gl_Position=vec4(2.0,2.0,2.0,1.0);
}
)";
    static constexpr const char* kDotFragment=R"(
in vec2 v_spot; flat in vec3 v_colour; flat in float v_seen; flat in float v_pixels; layout(location=0) out vec4 o_color;
void main() {
    float r=length(v_spot),R=v_pixels-1.0,a=clamp(R-r+0.5,0.0,1.0),core=R>3.5?clamp(R-1.4*t_size.z-r+0.5,0.0,1.0):1.0; a*=t_view.y*v_seen; if(a<0.004) discard;     // a large one has a dark rim
    o_color=vec4(rtsEncodeScene(mix(vec3(0.01),v_colour*0.75,core))*a,a);
}
)";
};

} // namespace genesis::world

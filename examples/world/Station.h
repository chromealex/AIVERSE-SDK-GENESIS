#pragma once
// A layer of the world viewer: an armoured ball as large as a small moon, with a trench round its equator, a narrow one over its poles and a dish. The
// Death Star of "Star Wars" stands in the scene as this (docs/film-planets.md). Every form is counted here from numbers: no model and no picture is loaded.
//
// The ball is a few sheets, each finest under the eye: the armour, the floor and the walls of each trench, the rim and the bowl of the dish. A sheet has
// two coordinates in metres: `a` round its axis and `b` across. They are cut into bands kBand wide, and each band into whole squares of the same size, so a
// place has one square all round the ball. Everything finer belongs to a square: plates, seams and lamps drawn by the shader, blocks that stand on it as
// bodies near the eye. heightAt() counts the same blocks, so the camera, the page and the picture agree.
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace genesis::world {

/// Metres and degrees. The first trench lies on the equator, the second goes through the poles, a quarter of a turn from the dish.
struct StationSpec {
    double radius=80000;
    double half=1500, deep=1900;            // of the great trench: half its width, its depth
    double narrow=45, low=70;               // of the one over the poles
    double lat=31, lon=0, dish=13.5;        // middle of the dish and its radius seen from the middle of the ball
    double rim=160, bowl=5200;              // step at its edge, depth of the bowl below that
};

class Station final : public Layer {
public:
    static constexpr double kBand=3200;
    static constexpr int kLevels=4;                                                     // of blocks, each four times smaller than the one before
    static double cell(int level) { return 200/std::pow(4.,level); }

    /// sun: puts the maps of the sun into their slot, bindSun() of Shade.h.
    Station(std::function<void()> sun, std::function<const Air*(int)> air, bool phone=false) : sun_(std::move(sun)), air_(std::move(air)), phone_(phone) {}
    const char* name() const override { return "station"; }
    void set(int body, const StationSpec& s) {
        body_=body; spec_=s; const double R=s.radius, turn=planet::kPi/180, a=s.dish*turn; dish_=planet::direction(s.lat,s.lon); run_=planet::direction(0,s.lon);
        top_[0]=std::sqrt(R*R-s.half*s.half); top_[1]=std::sqrt(R*R-s.narrow*s.narrow); foot_=planet::kPi/2-a;
    }
    int body() const { return body_; }
    const StationSpec& spec() const { return spec_; }
    const std::string& error() const { return error_; }

    /// Metres of what stands there over the ball, below zero in a trench and in the dish. Blocks count as long as they are as large as a hand.
    double heightAt(Vec up) const {
        const double R=spec_.radius, x=up.y, y=planet::dot(up,run_), z=planet::dot(up,dish_), wide=std::sqrt(1-std::min(x*x,1.)), thin=std::sqrt(1-std::min(y*y,1.));
        if (const double r=(top_[0]-spec_.deep)/std::max(wide,1e-3); std::fabs(x*r)<spec_.half) return r+tall(kFloor,up,x*r)-R;
        if (const double r=(top_[1]-spec_.low)/std::max(thin,1e-3); std::fabs(y*r)<spec_.narrow) return r+tall(kFloor2,up,y*r)-R;
        if (const double phi=std::asin(std::clamp(z,-1.,1.)); phi>foot_) return sink(phi)+tall(kBowl,up,phi*R);
        return tall(kArmour,up,std::asin(std::clamp(x,-1.,1.))*R);
    }
    /// Metres to the wall of the trench the eye is in; far, when it is in none.
    double nearest(int body, Vec eye, double) override {
        if (body!=body_) return 1e300;
        const double x=eye.y, y=planet::dot(eye,run_), r=planet::length(eye); double best=1e300;
        if (std::fabs(x)<spec_.half && r<spec_.radius) best=std::min(best,spec_.half-std::fabs(x));
        if (std::fabs(y)<spec_.narrow && r<spec_.radius) best=std::min(best,spec_.narrow-std::fabs(y));
        return std::max(best,.05);
    }
    /// The camera goes round walls and blocks: along the ray in steps that grow with the way to what is under it.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1;
        double t=0, last=0;
        for (int i=0;i<160 && t<far;++i) {
            const Vec p=eye+dir*t; const double r=planet::length(p), over=r-spec_.radius-heightAt(p*(1/r));
            if (over<0) { double a=last, b=t; for (int k=0;k<18;++k) { const double m=(a+b)*.5; const Vec q=eye+dir*m; const double s=planet::length(q); (s-spec_.radius-heightAt(q*(1/s))<0 ? b : a)=m; } return a; }
            last=t; t+=std::clamp(over*.5,.25,400.);
        }
        return -1;
    }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+kBlock+kPlaceGlsl+kForm, air=airGlsl(4);
        const auto make=[&](const std::string& v, const std::string& f, bool cast, bool box, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=cast ? 0 : 7; s.uniformSlots=cast ? 1 : 3; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,box ? gfx::VertexFormat::Float4 : gfx::VertexFormat::Float2,0}; d.attrCount=1; d.stride=box ? 16 : 8;
            if (cast) { d.depthOnly=true; d.depthBiasConstant=2; d.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        const std::string paint=std::string(AIVERSE_GLSL_FRAME)+kBlock+air+kShadowGlsl+kPaint, bare=std::string(kBlock)+kForm;
        sheet_=make(head+kSheet,paint,false,false,"station");
        blocks_=make(head+kBoxes+"void main(){ vec4 at; vec3 n,ta,tb,p=block(n,ta,tb,at); vP=p; vN=n; vTa=ta; vTb=tb; vAt=at; gl_Position=sClip*vec4(place(p/sT.w),1.); }\n",paint,false,true,"station, blocks");
        cast_=make(bare+kBoxes+"void main(){ vec4 at; vec3 n,ta,tb,p=block(n,ta,tb,at); gl_Position=sClip*vec4(p/sT.w,1.); }\n","void main(){}\n",true,true,"station, shadows");
        const int nx=phone_ ? 96 : 176, ny=phone_ ? 64 : 112; std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny;++j) for (int i=0;i<=nx;++i) { v.push_back(float(i)*2/nx-1); v.push_back(float(j)*2/ny-1); }
        for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const int a=j*(nx+1)+i; for (int q:{a,a+1,a+nx+2,a,a+nx+2,a+nx+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="station"; mesh_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); order_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        // A block without its lower side: x and y -1..1, z 0..1, the side.
        v.clear(); k.clear();
        const auto side=[&](int s) { const auto at=std::uint16_t(v.size()/4); for (int q=0;q<4;++q) { const float g=q==1 || q==2 ? 1.f : -1.f, h=q>1 ? 1.f : 0.f; const float p[5][3]={{g,h*2-1,1},{1,g,h},{-1,-g,h},{-g,1,h},{g,-1,h}}; v.insert(v.end(),{p[s][0],p[s][1],p[s][2],float(s)}); } for (int q:{0,1,2,0,2,3}) k.push_back(std::uint16_t(at+q)); };
        for (int s=0;s<5;++s) side(s);
        b.type=gfx::BufferType::Vertex; b.size=v.size()*4; b.data=v.data(); box_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); boxOrder_=dev.createBuffer(b);
        return sheet_.valid() && blocks_.valid() && cast_.valid() && mesh_.valid() && order_.valid() && box_.valid() && boxOrder_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        parts_.clear(); if (f.pixels<3) return;
        const double r=planet::length(f.eye), R=spec_.radius; const Vec poles[3]={{0,1,0},run_,dish_};
        Uniforms u{}; for (int i=0;i<3;++i) { const auto q=f.toSceneAxis(poles[i]); u.cut[i]={q.x,q.y,q.z,float(planet::dot(f.eye,poles[i]))}; }
        u.gap={float(spec_.half),float(spec_.narrow),float(R*std::sin(foot_)),float(spec_.low)}; u.look={float(2*std::tan(double(f.camera.fovY)*.5)/f.height),float(f.seconds-std::floor(f.seconds/3600)*3600),float(R),0};
        for (int s=0;s<kSheets;++s) {
            if (r>R*1.5 && (s==kWall2 || s==kWall2b || s==kFloor2)) { if (R/r*f.height<200) continue; }
            const Form g=form(s); const Vec k=poles[g.axis]; const Vec x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0);
            const double xe=planet::dot(f.eye,k), ce=planet::dot(f.eye,x0), se=planet::dot(f.eye,e0), turn=std::atan2(se,ce), wide=std::hypot(ce,se); const Vec radial=x0*std::cos(turn)+e0*std::sin(turn), way=planet::cross(k,radial);
            Part p; p.sheet=s; p.at=turn; p.u=u; auto& q=p.u; q.look.w=float(turn);
            const auto axis=[&](Vec v, double w) { const auto a=f.toSceneAxis(v); return float4{a.x,a.y,a.z,float(w)}; };
            q.t=axis(way,f.unit); q.k=axis(k,0); q.r=axis(radial,0);
            double be;                                                                                                          // the eye over the sheet, as near as the sheet goes
            if (g.ball) {
                const double phi=std::atan2(xe,wide); be=std::clamp(phi*R,g.lo,g.hi); const double at=be/R;
                q.form={0,float(at),float(R),g.sunk ? 1.f : 0.f}; q.line={float(R*std::sin(at)-xe),float(R*std::cos(at)-wide),float(foot_),float(spec_.rim)}; q.slope={0,0,0,float(spec_.bowl)};
            } else {
                const double over=(xe-g.x)*g.dx+(wide-g.rho)*g.dr; be=std::clamp(over,g.lo,g.hi);
                q.form={1,g.sign,float(R),0}; q.line={float(g.x+be*g.dx-xe),float(g.rho+be*g.dr-wide),float(g.rho+be*g.dr),0}; q.slope={float(g.dx),float(g.dr),0,0};
            }
            const double off=length3(q.line.x,q.line.y), sharp=std::clamp(1.9-std::log10(std::max(off,1.)/R*20)*.6,1.,3.);
            q.span={float(g.lo-be),float(g.hi-be),float(std::min(sharp,2.6)),float(sharp)};
            const int jb=int(std::floor(be/kBand)), first=int(std::floor(g.lo/kBand)); q.band={float(be-jb*kBand),float(jb),float(first),float(s)};
            const int last=std::min(int(std::floor((g.hi-1e-6)/kBand)),first+kMost-1);
            for (int j=first;j<=last;++j) { const double n=squares(s,j), a=turn/(2*planet::kPi)*n, i=std::floor(a); q.bands[j-first]={float(n*kBand/(2*planet::kPi)),float((a-i)*kBand),float(i<0 ? i+n : i),float(n)}; }
            p.off=off; parts_.push_back(p);
        }
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || parts_.empty()) return;
        for (int l=0;l<kLevels;++l) if (cell(l)>f.column.texel*4) for (auto& p:parts_) crowd(dev,p,l,cast_,f.sunClip,nullptr);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(body_) : nullptr; if (!a || !a->sheets || parts_.empty() ) return;
        const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view();
        for (int l=0;l<kLevels;++l) for (auto& p:parts_) crowd(dev,p,l,blocks_,clip,a);
        dev.setPipeline(sheet_); sun_(); a->bind(dev,4); dev.setVertexBuffer(mesh_,0); dev.setIndexBuffer(order_);
        for (auto& p:parts_) { std::copy(clip.m,clip.m+16,p.u.clip); dev.setUniforms(0,&p.u,sizeof p.u); dev.drawIndexed(count_); }
    }
    bool drawn() const { return !parts_.empty(); }
    bool roams(int body) const override { return body==body_; }        // nearest() is asked: a wall may be closer than the floor
    int host() const override { return body_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&sheet_,&blocks_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&mesh_,&order_,&box_,&boxOrder_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    enum Sheet { kArmour, kFloor, kWall, kWallb, kFloor2, kWall2, kWall2b, kRim, kBowl, kSheets };
    static constexpr int kMost=80;
    // A sheet: either the ball itself, b along its meridian, or straight across: a point of the plane through the axis (x along it, rho from it) and the way b goes.
    struct Form { int axis; bool ball; bool sunk; double lo, hi, x, rho, dx, dr; float sign; };
    Form form(int s) const {
        const double R=spec_.radius, q=planet::kPi/2*R;
        switch (s) {
            case kArmour: return {0,true,false,-q,q,0,0,0,0,1};
            case kFloor: return {0,false,false,-spec_.half,spec_.half,0,top_[0]-spec_.deep,1,0,1};
            case kWall: return {0,false,false,0,spec_.deep,spec_.half,top_[0],0,-1,-1};
            case kWallb: return {0,false,false,0,spec_.deep,-spec_.half,top_[0],0,-1,1};
            case kFloor2: return {1,false,false,-spec_.narrow,spec_.narrow,0,top_[1]-spec_.low,1,0,1};
            case kWall2: return {1,false,false,0,spec_.low,spec_.narrow,top_[1],0,-1,-1};
            case kWall2b: return {1,false,false,0,spec_.low,-spec_.narrow,top_[1],0,-1,1};
            case kRim: return {2,false,false,0,spec_.rim,R*std::sin(foot_),R*std::cos(foot_),-std::sin(foot_),-std::cos(foot_),1};
            default: return {2,true,true,foot_*R,q,0,0,0,0,1};
        }
    }
    /// Whole squares in a band.
    double squares(int s, int j) const {
        const double R=spec_.radius, around=2*planet::kPi/kBand;
        if (s==kArmour || s==kBowl) return std::max(std::round(around*R*std::cos((j+.5)*kBand/R)),1.);
        return std::round(around*(s==kRim ? R*std::cos(foot_) : top_[s>=kFloor2]-(s>=kFloor2 ? spec_.low : spec_.deep)));
    }
    /// The bowl below the ball at an angle over the plane of the dish; bowl() of kForm.
    double sink(double phi) const { const double t=(planet::kPi/2-phi)/(planet::kPi/2-foot_); return -spec_.rim-spec_.bowl*(1-t*t); }

    // ---- blocks. The same as in kBoxes, digit for digit: whole numbers first, then shares of a square that floats keep exactly.
    static std::uint32_t mix(std::uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
    static std::uint32_t seed(int s, int level, int column, int band, int i, int j) { return mix(mix(std::uint32_t(column)*73856093u^std::uint32_t(band+4096)*19349663u^std::uint32_t(s*8+level)*83492791u)+std::uint32_t(i)*2654435761u+std::uint32_t(j)*40503u); }
    struct Block { double a, b, wide, long_, high; };                                  // middle in the square, half sizes, height; metres
    /// False: nothing stands on that square.
    static bool block(std::uint32_t h, double c, int s, Block& out) {
        const auto part=[&](int k) { return double(mix(h+std::uint32_t(k)*0x9e3779b9u)>>16)/65536; };
        if (part(0)>.62) return false;
        out.wide=c*(.10+.33*part(1)); out.long_=c*(.10+.33*part(2)); const double t=part(3); out.high=c*(.03+.22*t*t*t+(part(4)>.985 ? .30 : 0));
        if (s!=kArmour && s!=kFloor && s!=kBowl) out.high=std::min(out.high,s>=kFloor2 && s<=kWall2b ? 9. : 60.);
        out.a=out.wide+(c-2*out.wide)*part(5); out.b=out.long_+(c-2*out.long_)*part(6); return true;
    }
    double tall(int s, Vec up, double b) const {
        const Form g=form(s); const Vec poles[3]={{0,1,0},run_,dish_}, k=poles[g.axis], x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0);
        const int j=int(std::floor(b/kBand)); const double n=squares(s,j); double a=std::atan2(planet::dot(up,e0),planet::dot(up,x0))/(2*planet::kPi)*n; if (a<0) a+=n;
        const int column=int(std::floor(a)); const double u=(a-column)*kBand, v=b-j*kBand; double best=0;
        for (int l=0;l<kLevels;++l) {
            const double c=cell(l); if (s!=kArmour && s!=kFloor && s!=kBowl && c>spec_.narrow) continue;
            const int i=int(std::floor(u/c)), m=int(std::floor(v/c)); Block q; if (!block(seed(s,l,column,j,i,m),c,s,q) || std::fabs(u-i*c-q.a)>q.wide || std::fabs(v-m*c-q.b)>q.long_) continue;
            if (!stands(s,up,b-(v-m*c-q.b),q,g)) continue;
            best=std::max(best,q.high);
        }
        return best;
    }
    /// No block hangs over an edge.
    bool stands(int s, Vec up, double b, const Block& q, const Form& g) const {
        const double R=spec_.radius, w=std::hypot(q.wide,q.long_); if (b-q.long_<g.lo || b+q.long_>g.hi) return false;
        if (s==kArmour) return std::fabs(up.y)*R>spec_.half+w*2 && std::fabs(planet::dot(up,run_))*R>spec_.narrow+w*2 && planet::dot(up,dish_)*R<R*std::sin(foot_)-w*2;
        if (s>=kFloor2 && s<=kWall2b) return std::fabs(up.y)*R>spec_.half+w*2;
        return true;
    }

    struct Uniforms { float clip[16]; float4 t, k, r, form, line, slope, span, band, box, cut[3], gap, look, bands[kMost]; };
    struct Part { int sheet=0; double at=0, off=0; Uniforms u; };
    static double length3(double a, double b) { return std::hypot(a,b); }
    /// Blocks of one size round the eye.
    void crowd(gfx::Device& dev, Part& p, int level, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air) {
        const double c=cell(level); const int n=phone_ ? 20 : 34; const double reach=c*(n-1);
        if (p.off>reach || p.sheet==kRim || (p.sheet>=kFloor2 && p.sheet<=kWall2b && c>spec_.narrow)) return;
        dev.setPipeline(pipe); if (air) { sun_(); air->bind(dev,4); } dev.setVertexBuffer(box_,0); dev.setIndexBuffer(boxOrder_);
        std::copy(clip.m,clip.m+16,p.u.clip); p.u.box={float(c),float(n),float(level),float(reach)}; dev.setUniforms(0,&p.u,sizeof p.u); dev.drawIndexed(30,0,0,std::uint32_t(4*n*n));
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; bool phone_; int body_=-1; StationSpec spec_; Vec dish_{0,0,1}, run_{1,0,0}; double top_[2]{1,1}, foot_=1; std::string error_;
    std::vector<Part> parts_; gfx::PipelineHandle sheet_, blocks_, cast_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle mesh_, order_, box_, boxOrder_; std::uint32_t count_=0;

    // sT, sK, sR: round the axis, along it, away from it at the eye, axes of the scene; sT.w: metres in its unit. sForm: 0 the ball (the angle under the eye, its
    // radius, is it the bowl) or 1 straight across (which side is out). sLine: from the eye to the sheet along the axis and away from it, then the edge of
    // the dish and its step, or how far from the axis the sheet is. sSlope: the way b goes; depth of the bowl. sSpan: ends of b from the eye, how fine under it.
    // sBand: b of the eye in its band, the band, the first of sBands, the sheet. sBands: metres in a radian, the eye in its square, the square, how many.
    // sCut: axes of the trenches and of the dish, the eye along them. sGap: half widths, the edge of the dish, depth of the narrow one. sLook: a pixel at a metre, seconds, radius, the eye round the axis.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sT,sK,sR,sForm,sLine,sSlope,sSpan,sBand,sBox,sCut[3],sGap,sLook,sBands[80]; };\n";
    // A point of the sheet from the eye, metres: without big numbers, by half angles.
    static constexpr const char* kForm=R"(
vec3 sheet(float db,float dl,out vec3 ta,out vec3 tb,out vec3 n){
  float s2=sin(dl*.5); s2*=2.*s2; vec3 rad=sR.xyz*cos(dl)+sT.xyz*sin(dl); ta=sT.xyz*cos(dl)-sR.xyz*sin(dl); float x,rho,r;
  if(sForm.x<.5){ float dp=db/sForm.z, p=sForm.y+dp, k=2.*sForm.z*sin(dp*.5), m=sForm.y+dp*.5, h=0., g=0.; if(sForm.w>.5){ float a=1.5707963-sLine.z, t=(1.5707963-p)/a; h=-sLine.w-sSlope.w*(1.-t*t); g=-2.*sSlope.w*t/(a*sForm.z); }
    x=sLine.x+k*cos(m)+h*sin(p); r=sLine.y-k*sin(m)+h*cos(p); rho=(sForm.z+h)*cos(p); vec3 up=sK.xyz*sin(p)+rad*cos(p), al=sK.xyz*cos(p)-rad*sin(p); n=normalize(up-al*g); tb=normalize(al+up*g); }
  else { x=sLine.x+db*sSlope.x; r=sLine.y+db*sSlope.y; rho=sLine.z+db*sSlope.y; tb=sK.xyz*sSlope.x+rad*sSlope.y; n=(sK.xyz*-sSlope.y+rad*sSlope.x)*sForm.y; }
  return sK.xyz*x+sR.xyz*(r-rho*s2)+sT.xyz*(rho*sin(dl));
}
)";
    static constexpr const char* kSheet=R"(
layout(location=0) in vec2 aAt; out vec3 vP,vN,vTa,vTb; out vec4 vAt;
void main(){
  float db=(aAt.y<0.?-sSpan.x:sSpan.y)*sign(aAt.y)*pow(abs(aAt.y),sSpan.z), dl=3.14159265*sign(aAt.x)*pow(abs(aAt.x),sSpan.w);
  vP=sheet(db,dl,vTa,vTb,vN); vAt=vec4(dl,db,-1.,0.); gl_Position=sClip*vec4(place(vP/sT.w),1.); }
)";
    static constexpr const char* kBoxes=R"(
layout(location=0) in vec4 aBox;
out vec3 vP,vN,vTa,vTb; out vec4 vAt;
uint sMix(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
float sPart(uint h,int k){ return float(sMix(h+uint(k)*0x9e3779b9u)>>16)/65536.; }
vec3 block(out vec3 n,out vec3 ta,out vec3 tb,out vec4 at){
  n=ta=tb=vec3(0.,1.,0.); at=vec4(0.); vec3 none=vec3(0.,0.,1e9); int w=int(sBox.y)*2; float c=sBox.x; int s=int(sBand.w+.5);
  int j=int(floor(sBand.x/c))+gl_InstanceID/w-w/2; float per=3200./c; int J=int(floor(float(j)/per)), band=J+int(sBand.y), row=j-J*int(per), of=band-int(sBand.z); if(of<0||of>=80) return none;
  vec4 B=sBands[of]; if(B.w<1.) return none; int i=int(floor(B.y/c))+gl_InstanceID%w-w/2, I=int(floor(float(i)/per)), column=int(mod(float(I)+B.z,B.w)+.5), col=i-I*int(per); if(column>=int(B.w+.5)) column=0;
  uint h=sMix(sMix(uint(column)*73856093u^uint(band+4096)*19349663u^uint(s*8+int(sBox.z+.5))*83492791u)+uint(col)*2654435761u+uint(row)*40503u);
  if(sPart(h,0)>.62) return none; vec3 q=vec3(.10+.33*sPart(h,1),.10+.33*sPart(h,2),0.); float t=sPart(h,3); q.z=.03+.22*t*t*t+(sPart(h,4)>.985?.30:0.); q*=c; if(s!=0&&s!=1&&s!=8) q.z=min(q.z,s>=4&&s<=6?9.:60.);
  float a=(float(i)*c-B.y)+q.x+(c-2.*q.x)*sPart(h,5), b=(float(j)*c-sBand.x)+q.y+(c-2.*q.y)*sPart(h,6); if(b-q.y<sSpan.x||b+q.y>sSpan.y||abs(a)>3.*B.x) return none;
  vec3 up,p=sheet(b,a/B.x,ta,tb,up); float d=length(p), grow=1.-smoothstep(.7,.98,d/sBox.w), R=sLook.z, wide=length(q.xy)*2.; if(grow<=0.) return none;
  if(s==0&&(abs(dot(p,sCut[0].xyz)+sCut[0].w)<sGap.x+wide||abs(dot(p,sCut[1].xyz)+sCut[1].w)<sGap.y+wide||dot(p,sCut[2].xyz)+sCut[2].w>sGap.z-wide)) return none;
  if(s>=4&&s<=6&&abs(dot(p,sCut[0].xyz)+sCut[0].w)<sGap.x+wide) return none;
  q.z*=grow; vec3 e=aBox.xyz*q; p+=ta*e.x+tb*e.y+up*(e.z-(1.-aBox.z)*.02*c); float seedling=float(h&1023u)+1.; int f=int(aBox.w+.5);
  if(f==0){ n=up; at=vec4(e.x+q.x,e.y+q.y,seedling,0.); }
  else if(f<3){ n=f==1?ta:-ta; ta=tb; tb=up; at=vec4(e.y+q.y,e.z,seedling+1100.*float(f),1.); }
  else { n=f==3?tb:-tb; tb=up; at=vec4(e.x+q.x,e.z,seedling+1100.*float(f),1.); }
  at.w+=2.*float(int(sBox.z+.5)); return p;
}
)";
    // Plates in plates: a square is cut into sixteen, each of them again, down to what a pixel sees. What is smaller only makes the armour rougher.
    static constexpr const char* kPaint=R"(
in vec3 vP,vN,vTa,vTb; in vec4 vAt; layout(location=0) out vec4 o;
uint sMix(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
float sPart(uint h,int k){ return float(sMix(h+uint(k)*0x9e3779b9u)>>16)/65536.; }
void main(){
  int s=int(sBand.w+.5); float R0=sLook.z; vec3 X=vec3(dot(vP,sCut[0].xyz)+sCut[0].w,dot(vP,sCut[1].xyz)+sCut[1].w,dot(vP,sCut[2].xyz)+sCut[2].w); bool boxy=vAt.z>0.;
  if(!boxy){ if(s==0&&(abs(X.x)<sGap.x||abs(X.y)<sGap.y||X.z>sGap.z)) discard; if(s>=4&&s<=6&&abs(X.x)<sGap.x) discard;
    if((s==2||s==3)&&abs(X.y)<sGap.y&&vAt.y-sSpan.x<sGap.w) discard; }
  float dist=length(vP); vec3 d=vP/dist, V=-d, N0=normalize(vN), up=normalize(vP+aEye.xyz), S=aTo.xyz; float nv=abs(dot(N0,V)), px=dist*sLook.x/sqrt(max(nv,.03));
  // Where on the sheet: the square and the place in it.
  uint seed; vec2 p; float size;
  if(boxy){ seed=sMix(uint(vAt.z+.5)*2654435761u); size=sBox.x*.5; p=vAt.xy/size; }
  else { float b=vAt.y+sBand.x, j=floor(b/3200.); int band=int(j+sBand.y+(j<0.?-.5:.5)); vec4 B=sBands[clamp(band-int(sBand.z),0,79)]; float a=vAt.x*B.x+B.y, i=floor(a/3200.), column=mod(i+B.z,B.w);
    seed=sMix(uint(int(column+.5))*73856093u^uint(band+4096)*19349663u^uint(s*8+7)*83492791u); size=3200.; p=vec2(a-i*3200.,b-j*3200.)/size; }
  bool level_=s==1||s==4?!boxy||dot(vN,normalize(vP+aEye.xyz))>.7:boxy&&dot(vN,normalize(vP+aEye.xyz))>.7;      // floors and roofs have few lamps, walls many
  float tint=0., seam=0.;
  // The ball as a whole: quarters of armour of another age, in rings round the axis and in broad steps along them, and bare rings where the plating is thin.
  if(!boxy&&s==0){ float y=X.x/R0, ring=floor(asin(clamp(y,-1.,1.))*21.), lon=atan(dot(vP+aEye.xyz,sT.xyz),dot(vP+aEye.xyz,sR.xyz))+sLook.w; float step_=floor(fract(lon*.159154943)*(9.+floor(8.*sPart(uint(int(ring)+64),1)))), edge=abs(fract(asin(clamp(y,-1.,1.))*21.)-.5)*2.;
    uint h=sMix(uint(int(ring)+64)*73856093u^uint(int(step_)+64)*19349663u); tint+=(sPart(h,2)-.5)*.34+(sPart(uint(int(ring)+64),3)-.5)*.16; seam=smoothstep(.94-px*21./R0,.985,edge)*.45; } vec2 bend=vec2(0.); vec3 lamp=vec3(0.); float rough=.0;
  for(int l=0;l<9;l++){
    float seen=1.-smoothstep(.12,.45,px/size); if(seen<=0.) break;
    vec2 c=floor(p), q=p-c; uint h=sMix(seed+uint(int(c.x))*2654435761u+uint(int(c.y))*40503u);
    // One plate in the square, its edges on eighths of it, and the seams between squares.
    vec2 lo=floor(vec2(sPart(h,0),sPart(h,1))*4.)*.125, hi=1.-floor(vec2(sPart(h,2),sPart(h,3))*4.)*.125; vec2 e=min(q-lo,hi-q)*size; float m=min(e.x,e.y), soft=max(px*.75,size*.002), in_=smoothstep(-soft,soft,m), rise=sPart(h,4)-.35;
    tint+=(sPart(h,5)-.5)*in_*seen*(l<2?.26:.42); tint+=(sPart(h,6)-.5)*.16*seen;
    float ridge=max(size*.010,px*1.2), on=(1.-smoothstep(ridge*.5,ridge,abs(m)))*min(size*.010/px,1.)*seen; vec2 way=e.x<e.y?vec2(q.x-lo.x<hi.x-q.x?-1.:1.,0.):vec2(0.,q.y-lo.y<hi.y-q.y?-1.:1.); bend+=way*on*sign(rise)*.8;
    vec2 g=min(q,1.-q)*size; float line=size*.004; seam=max(seam,(1.-smoothstep(line,line+px*1.2,min(g.x,g.y)))*min(line*2./px,1.)*seen*.7);
    // Lamps: a port or a row of them. From afar a point of light that never gets smaller than a pixel, then one of many that melt together.
    if(sPart(h,7)>(level_?.955:l<2?.80:.86)){ vec2 at=vec2(.2)+.6*vec2(sPart(h,8),sPart(h,9)), half_=size>9.?vec2(min(size*.004,1.6),min(size*.002,.8)):vec2(.12,.05)*min(size,3.); if(sPart(h,10)>.5) half_=half_.yx; float row=sPart(h,11)>.6?3.:0.;
      vec2 z=(q-at)*size; vec2 step_=half_*5.; if(row>0.) { if(half_.x>half_.y) z.x-=clamp(round(z.x/step_.x),-row,row)*step_.x; else z.y-=clamp(round(z.y/step_.y),-row,row)*step_.y; }
      vec2 r=max(half_,vec2(px*.55)), k=1.-smoothstep(r,r+px*.6,abs(z)); lamp+=mix(vec3(1.,.80,.52),vec3(.75,.88,1.),step(.7,sPart(h,12)))*(k.x*k.y*seen*(.35+.65*min(sqrt(half_.x*half_.y)/(px*.55),1.))); }
    seed=h; p=q*4.; size*=.25; }
  // The dish: the mouth of the main beam in its middle, eight smaller ones round it, a ring and a groove from each to the middle.
  float mouth=0.; if(s==8&&!boxy){ vec3 P=normalize(vP+aEye.xyz), K=sCut[2].xyz, u0=normalize(sCut[1].xyz-K*dot(sCut[1].xyz,K)), v0=cross(K,u0); vec2 w=vec2(dot(P,u0),dot(P,v0))*R0; float r=length(w), e=max(px,12.), turn=atan(w.y,w.x)*1.27323954, one=(turn-floor(turn+.5))/1.27323954;
    vec2 near=vec2(cos(one),sin(one))*r-vec2(12500.,0.); float hole=max(1.-smoothstep(1500.-e,1500.+e,r),1.-smoothstep(700.-e,700.+e,length(near))), rim=max(smoothstep(2300.+e,2300.-e,r),smoothstep(1050.+e,1050.-e,length(near)))-hole;
    seam=max(seam,max(1.-smoothstep(90.,90.+e,abs(r*sin(one)))*1.,1.-smoothstep(110.,110.+e,abs(r-12500.)))*.55*step(1500.,r)*step(700.,length(near))*step(r,12600.)); mouth=hole; tint+=rim*.35; }
  vec3 N=normalize(N0+normalize(vTa)*bend.x+normalize(vTb)*bend.y);
  // The sun: the ball itself, the walls of the trenches and the edge of the dish count as forms, blocks throw theirs into the maps.
  float R=R0, r=length(vP+aEye.xyz), hang=sqrt(max(2.*(r-R)/R,0.)), sun=smoothstep(-.004,.004,dot(up,S)+hang), open=1.;
  if(s>=1&&s<=6){ int k=s>=4?1:0; vec3 K=sCut[k].xyz, P=vP+aEye.xyz, side=P-K*dot(P,K); float rho=length(side), W=k==0?sGap.x:sGap.y, depth=sqrt(R*R-W*W)-rho, sr=dot(S,side/rho), sk=dot(S,K), x=dot(P,K); depth=max(depth,0.); float t=depth/max(sr,1e-4), miss=W-abs(x+sk*t); sun*=sr<=0.?1.-smoothstep(0.,.5,depth):smoothstep(-.004*t-.05,.004*t+.05,miss);
    open=s==1||s==4?mix(1.,.45,clamp(depth/(2.*W),0.,1.)):.55-.25*clamp(depth/(2.*W),0.,1.); }
  if(s>=7){ vec3 P=vP+aEye.xyz; float b=dot(P,S), t=-b+sqrt(max(b*b+R*R-dot(P,P),0.)), z=dot(P+S*t,sCut[2].xyz)-sGap.z; sun*=smoothstep(-90.,90.,z); open=.8; }
  float ns=dot(N,S); if(ns>0.&&sun>0.) sun*=sunMaps(vP/sT.w,N0,1.);
  float a=clamp(.30*(1.+tint),.05,.6)*(1.-.75*seam)*(s>=1&&s<=6?.82:1.); vec3 base=a*vec3(.97,1.,1.03); vec3 E=aSun.rgb;
  vec3 H=normalize(V+S); float sh=pow(max(dot(N,H),0.),18.)*.035; vec3 L=(base*.3183*max(ns,0.)+sh*max(ns,0.))*E*sun;
  // What the lit plates round about throw into the dark, and the stars.
  L+=base*E*(.0016+.020*open*max(dot(up,S),0.)*(1.-.5*max(ns,0.)*sun)); L+=base*torchLight(vP,N);
  L+=lamp*dot(E,vec3(.3333))*(.010+.030*(1.-sun*step(0.,ns)));
  if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=vec3(0.);
  L*=1.-.93*mouth; o=vec4(rtsEncodeScene(L),1.); }
)";
};

} // namespace genesis::world

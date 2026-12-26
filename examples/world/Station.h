#pragma once
// A layer of the world viewer: an armoured ball as large as a small moon, with a trench round its equator, a narrow one over its poles and a dish. The
// Death Star of "Star Wars" stands in the scene as this (docs/film-planets.md). Every form is counted here from numbers: no model and no picture is loaded.
//
// The ball is a few sheets, each finest under the eye: the armour, the floor and the walls of each trench, the rim and the bowl of the dish. A sheet has
// two coordinates in metres: `a` round its axis and `b` across. They are cut into bands kBand wide, and each band into whole squares of the same size, so a
// place has one square all round the ball. Blocks stand on them as bodies near the eye, small ones on
// the roofs of large ones; heightAt() counts the same blocks, so the camera, the page and the picture agree. What is wider than a square, the zones between
// bright parallels and the tall panels in them, is drawn by the shader from latitude and longitude.
#include "Metal.h"
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "engine/render/Shaders.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

namespace genesis::world {

/// Metres and degrees. The first trench lies on the equator, the second goes through the poles, a quarter of a turn from the dish.
struct StationSpec {
    double radius=80000;
    double half=700, deep=1000;             // of the great trench: half its width, its depth
    double narrow=37.5, low=75;             // of the one over the poles
    double lat=24.5, lon=0, dish=17.08;     // middle of the dish and its radius seen from the middle of the ball: 47 km across, measured on a picture of the film; reference books say 35
    double rim=160, bowl=6600;              // step at its edge, depth of the bowl below its flat ring
    struct Bay { double lon=20, high=22, wide=30, lat=0; }; Bay bays[4];      // openings one can fly into (Deck.h): longitude, height, half the width; three in the floor of the great trench, the exhaust port in that of the narrow one
    double back=24;                         // from the sill of the port to the wall across the narrow trench, which ends there
};

class Station final : public Layer {
public:
    static constexpr double kBand=3200;
    static constexpr int kLevels=6, kFine=7;                                             // of blocks, each four times smaller than the one before; the last one, plates as high as a finger, is only seen
    static double cell(int level) { return 800/std::pow(4.,level); }

    /// sun: puts the maps of the sun into their slot, bindSun() of Shade.h.
    Station(std::function<void()> sun, std::function<const Air*(int)> air, bool phone=false) : sun_(std::move(sun)), air_(std::move(air)), phone_(phone) {}
    const char* name() const override { return "station"; }
    void set(int body, const StationSpec& s) {
        body_=body; spec_=s; const double R=s.radius, turn=planet::kPi/180, a=s.dish*turn; dish_=planet::direction(s.lat,s.lon); run_=planet::direction(0,s.lon); for (int i=0;i<4;++i) bays_[i]=planet::direction(s.bays[i].lat,s.bays[i].lon);
        top_[0]=std::sqrt(R*R-s.half*s.half); top_[1]=std::sqrt(R*R-s.narrow*s.narrow); foot_=planet::kPi/2-a;
        const double b=s.bays[3].lat*turn+s.back/(top_[1]-s.low); end_=Vec{0,1,0}*std::cos(b)-planet::direction(0,s.bays[3].lon)*std::sin(b); fit(b);
    }
    int body() const { return body_; }
    const StationSpec& spec() const { return spec_; }
    const std::string& error() const { return error_; }

    /// Metres of what stands there over the ball, below zero in a trench and in the dish. Blocks count as long as they are as large as a hand.
    double heightAt(Vec up) const {
        const double R=spec_.radius, x=up.y, y=planet::dot(up,run_), z=planet::dot(up,dish_), wide=std::sqrt(1-std::min(x*x,1.)), thin=std::sqrt(1-std::min(y*y,1.));
        if (const double r=(top_[0]-spec_.deep)/std::max(wide,1e-3); std::fabs(x*r)<spec_.half) return r+tall(kFloor,up,x*r)-R;
        if (const double r=(top_[1]-spec_.low)/std::max(thin,1e-3); std::fabs(y*r)<spec_.narrow && planet::dot(up,end_)<0) return r+tall(kFloor2,up,y*r)-R;
        if (const double phi=std::asin(std::clamp(z,-1.,1.)); phi>foot_) return sink(phi);
        return tall(kArmour,up,std::asin(std::clamp(x,-1.,1.))*R);
    }
    /// Metres to the nearest thing of it: a block, a gun, the wall of a trench, the plain armour; below zero in it.
    double nearest(int body, Vec eye, double) override {
        if (body!=body_) return 1e300;
        const double over=planet::length(eye)-spec_.radius; return over>spec_.radius ? over : std::max(gap(eye),.004);
    }
    /// The same for the camera, with the way out of it. Every face counts, those of the blocks on the walls of the trenches too. Never more than there is; a
    /// block farther than two of its squares is left out: it is lower than one, so there may be a quarter less room than told.
    double gap(Vec eye, Vec* out=nullptr) const {
        const double R=spec_.radius, r=planet::length(eye); const Vec up=eye*(1/r), poles[3]={{0,1,0},run_,dish_}; double at[3], best=r-R; Vec way=up;
        for (int k=0;k<3;++k) at[k]=planet::dot(eye,poles[k]);
        if (best>4000) { if (out) *out=way; return best-250; }
        // The ball and what is cut out of it: in a cut one is as deep in the open as its floor and its sides are far.
        const auto open=[&](double d, Vec n) { if (d>best) { best=d; way=n; } };
        for (int k=0;k<2;++k) {
            const double half=k ? spec_.narrow : spec_.half, side=half-std::fabs(at[k]), rho=std::sqrt(std::max(r*r-at[k]*at[k],1.)), high=rho-top_[k]+(k ? spec_.low : spec_.deep), shut=k ? -planet::dot(eye,end_)-kFront : 1e9; if (side<0 || shut<0) continue;
            const Vec wall=poles[k]*(at[k]>0 ? -1. : 1.); if (shut<side && shut<high) open(shut,end_*-1); else if (side<high) open(side,wall); else open(high,(eye-poles[k]*at[k])*(1/rho));
        }
        if (const double phi=std::asin(std::clamp(at[2]/r,-1.,1.)), side=(phi-foot_)*r;side>0) {
            const Vec rim=planet::normalize(poles[2]-up*(at[2]/r)); const double e=1e-4, slope=(sink(std::min(phi+e,planet::kPi/2))-sink(std::max(phi-e,foot_)))/(2*e*r), high=(r-R-sink(phi))/std::sqrt(1+slope*slope);
            if (side<high) open(side,rim); else open(high,planet::normalize(up-rim*slope));
        }
        if (best>0) {
            for (int s:{int(kArmour),int(kFloor),int(kWall),int(kWallb),int(kFloor2),int(kWall2),int(kWall2b)}) beside(s,eye,up,at,best,way);
            guns(eye,at,best,way); fits(eye,best,way);
        }
        if (out) *out=way;
        return best;
    }
    /// The camera goes round walls and blocks: along the ray in steps as long as there is room.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_) return -1;
        double t=0;
        for (int i=0;i<600 && t<far;++i) { const Vec p=eye+dir*t; if (planet::length(p)>spec_.radius*3 && planet::dot(p,dir)>0) return -1; const double d=gap(p); if (d<.002+t*2e-6) return i ? t : -1; t+=std::max(d*.8,.002); }
        return -1;
    }
    /// From one place to another without going through anything: along what is in the way, `wide` from it. Where it ends.
    Vec pass(Vec from, Vec to, double wide) const {
        Vec p=from, n; for (int i=0;i<12;++i) { const double d=gap(p,&n); if (d>=wide) break; p=p+n*(wide-d+.0005); }          // put out of what it is in
        Vec left=to-from; const double whole=planet::length(left); double gone=0;
        for (int i=0;i<160;++i) {
            const double l=planet::length(left); if (l<1e-6 || gone>whole) break;
            const double d=gap(p,&n)-wide; if (d*.75>=l) return p+left;
            const double in=planet::dot(left,n);
            if (d>.0015 && (in>=0 || d>-in*.02)) { const double s=std::min(std::max(d*.8,.001),l); p=p+left*(s/l); left=left*(1-s/l); gone+=s; continue; }
            // Beside a face: what leads into it is gone, and it slides a little off it, or it would creep.
            if (in<0) left=left-n*in;
            const double on=planet::length(left); double high=std::clamp(on*.1,.002,8.); for (int k=0;k<6 && high>.002;++k) { if (gap(p+n*high)>=wide+high*.45) break; high*=.5; }
            p=p+n*std::max(high-std::max(d,0.),0.); if (in>=0) { const double s=std::min(on,.002+on*.01); p=p+left*(s/std::max(on,1e-9)); left=left*(1-s/std::max(on,1e-9)); gone+=s; }
        }
        for (int i=0;i<6;++i) { const double d=gap(p,&n); if (d>=wide*.9) break; p=p+n*(wide-d); }
        return p;
    }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+kBlock+kPlaceGlsl+kForm, air=airGlsl(4);
        const auto make=[&](const std::string& v, const std::string& f, bool cast, bool box, const char* label) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=cast ? 0 : 7; s.uniformSlots=cast ? 1 : 3; s.label=label;
            gfx::PipelineDesc d; d.shader=dev.createShader(s); if (!d.shader.valid()) { error_=std::string(label)+": "+dev.lastError(); return gfx::PipelineHandle{}; } shaders_.push_back(d.shader);
            d.indexType=gfx::IndexType::UInt16; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,box ? gfx::VertexFormat::Float4 : gfx::VertexFormat::Float2,0}; d.attrCount=1; d.stride=box ? 16 : 8;
            if (cast) { d.depthOnly=true; d.depthBiasConstant=2; d.depthBiasSlope=2.5f; }
            const auto h=dev.createPipeline(d); if (!h.valid()) error_=std::string(label)+": "+dev.lastError(); return h; };
        const std::string paint=std::string(AIVERSE_GLSL_FRAME)+kBlock+air+kShadowGlsl+kMetalGlsl+kPaint, bare=std::string(kBlock)+kForm;
        sheet_=make(head+kSheet,paint,false,false,"station");
        blocks_=make(head+kBoxes+"void main(){ vec4 at; vec3 n,ta,tb,p=block(n,ta,tb,at); vP=p; vN=n; vTa=ta; vTb=tb; vAt=at; gl_Position=sClip*vec4(place(p/sT.w),1.); }\n",paint,false,true,"station, blocks");
        cast_=make(bare+kBoxes+"void main(){ vec4 at; vec3 n,ta,tb,p=block(n,ta,tb,at); gl_Position=sClip*vec4(p/sT.w,1.); }\n","void main(){}\n",true,true,"station, shadows");
        guns_=make(head+kGuns+"void main(){ vec4 at; vec3 n,ta,tb,p=gun(n,ta,tb,at); vP=p; vN=n; vTa=ta; vTb=tb; vAt=at; gl_Position=sClip*vec4(place(p/sT.w),1.); }\n",paint,false,true,"station, guns");
        gunsCast_=make(bare+kGuns+"void main(){ vec4 at; vec3 n,ta,tb,p=gun(n,ta,tb,at); gl_Position=sClip*vec4(p/sT.w,1.); }\n","void main(){}\n",true,true,"station, shadows of guns");
        fittings_=make(head+kFit+"void main(){ vec4 at; vec3 n,ta,tb,p=fit(n,ta,tb,at); vP=p; vN=n; vTa=ta; vTb=tb; vAt=at; gl_Position=sClip*vec4(place(p/sT.w),1.); }\n",paint,false,true,"station, fittings");
        fitsCast_=make(bare+kFit+"void main(){ vec4 at; vec3 n,ta,tb,p=fit(n,ta,tb,at); gl_Position=sClip*vec4(p/sT.w,1.); }\n","void main(){}\n",true,true,"station, shadows of fittings");
        const int nx=phone_ ? 96 : 176, ny=phone_ ? 64 : 112; std::vector<float> v; std::vector<std::uint16_t> k;
        for (int j=0;j<=ny;++j) for (int i=0;i<=nx;++i) { v.push_back(float(i)*2/nx-1); v.push_back(float(j)*2/ny-1); }
        for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const int a=j*(nx+1)+i; for (int q:{a,a+1,a+nx+2,a,a+nx+2,a+nx+1}) k.push_back(std::uint16_t(q)); }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="station"; mesh_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); order_=dev.createBuffer(b); count_=std::uint32_t(k.size());
        // A block without its lower side: x and y -1..1, z 0..1, the side.
        v.clear(); k.clear();
        const auto side=[&](int s) { const auto at=std::uint16_t(v.size()/4); for (int q=0;q<4;++q) { const float g=q==1 || q==2 ? 1.f : -1.f, h=q>1 ? 1.f : 0.f; const float p[5][3]={{g,h*2-1,1},{1,g,h},{-1,-g,h},{-g,1,h},{g,-1,h}}; v.insert(v.end(),{p[s][0],p[s][1],p[s][2],float(s)}); } for (int q:{0,1,2,0,2,3}) k.push_back(std::uint16_t(at+q)); };
        for (int s=0;s<5;++s) side(s);
        b.type=gfx::BufferType::Vertex; b.size=v.size()*4; b.data=v.data(); box_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); boxOrder_=dev.createBuffer(b);
        // A gun tower, metres: a foot that narrows upwards, a head and two barrels that look up along the trench. x along it, y across, z up; the side.
        v.clear(); k.clear();
        const auto hull=[&](float x0, float x1, float y, float z0, float z1, float narrow, float lift, float mid) {
            for (int s=0;s<5;++s) { const auto at=std::uint16_t(v.size()/4); for (int q=0;q<4;++q) { const float g=q==1 || q==2 ? 1.f : -1.f, h=q>1 ? 1.f : 0.f; const float p[5][3]={{g,h*2-1,1},{1,g,h},{-1,-g,h},{-g,1,h},{g,-1,h}};
                const float w=1-(1-narrow)*p[s][2], x=(x0+x1)*.5f+(x1-x0)*.5f*p[s][0]*w; v.insert(v.end(),{x,mid+y*p[s][1]*w,z0+(z1-z0)*p[s][2]+lift*(x-x0),float(s)}); } for (int q:{0,1,2,0,2,3}) k.push_back(std::uint16_t(at+q)); } };
        hull(-4.5f,4.5f,4.5f,0,11,.62f,0,0); hull(-3.6f,3.6f,3.4f,11,12,1,0,0); hull(-2.6f,2.6f,2.7f,12,15.2f,.8f,0,0); hull(2,10.5f,.32f,13.2f,13.9f,1,.32f,1.2f); hull(2,10.5f,.32f,13.2f,13.9f,1,.32f,-1.2f);
        b.type=gfx::BufferType::Vertex; b.size=v.size()*4; b.data=v.data(); gun_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); gunOrder_=dev.createBuffer(b); gunCount_=std::uint32_t(k.size());
        v.clear(); k.clear(); shapes(v,k); b.type=gfx::BufferType::Vertex; b.size=v.size()*4; b.data=v.data(); fit_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); fitOrder_=dev.createBuffer(b);
        return sheet_.valid() && blocks_.valid() && cast_.valid() && mesh_.valid() && order_.valid() && box_.valid() && boxOrder_.valid() && guns_.valid() && gunsCast_.valid() && gun_.valid() && gunOrder_.valid() && fittings_.valid() && fitsCast_.valid() && fit_.valid() && fitOrder_.valid();
    }

    void prepare(gfx::Device&, const Frame& f) override {
        if (f.body!=body_) return;
        parts_.clear(); if (f.pixels<3) return;
        const double r=planet::length(f.eye), R=spec_.radius; const Vec poles[3]={{0,1,0},run_,dish_};
        Uniforms u{}; for (int i=0;i<3;++i) { const auto q=f.toSceneAxis(poles[i]); u.cut[i]={q.x,q.y,q.z,float(planet::dot(f.eye,poles[i]))}; }
        u.gap={float(spec_.half),float(spec_.narrow),float(R*std::sin(foot_)),float(spec_.low)}; u.look={float(2*std::tan(double(f.camera.fovY)*.5)/f.height),float(f.seconds-std::floor(f.seconds/3600)*3600),float(R),0}; { const auto q=f.toSceneAxis(end_); u.end={q.x,q.y,q.z,float(planet::dot(f.eye,end_))}; }
        for (int i=0;i<4;++i) { const double foot=i<3 ? top_[0]-spec_.deep : top_[1]-spec_.low; const Vec at=bays_[i]*foot-f.eye; const auto x=f.toSceneAxis(planet::normalize(at)); const double l=planet::length(at); u.bay[i]={float(x.x*l),float(x.y*l),float(x.z*l),planet::dot(f.eye,bays_[i])<foot+.5 ? 1.f : 0.f}; u.door[i]={float(spec_.bays[i].wide),float(spec_.bays[i].high),float(clearing(i)),0}; }      // 1: seen from the hangar, through the opening
        { const Vec at=hole()-f.eye; const auto x=f.toSceneAxis(planet::normalize(at)); const double l=planet::length(at); u.door[3]={float(x.x*l),float(x.y*l),float(x.z*l),float(clearing(3))}; }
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
                q.form={0,float(at),float(R),g.sunk ? 1.f : 0.f}; q.line={float(R*std::sin(at)-xe),float(R*std::cos(at)-wide),float(foot_),float(spec_.rim)}; q.slope={0,0,0,float(g.sunk ? spec_.bowl : 0)};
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
        if (f.body!=body_ || parts_.empty() || f.column.moving) return;
        for (int l=0;l<(phone_ ? kLevels : kFine);++l) if (cell(l)>f.column.texel*4) for (auto& p:parts_) crowd(dev,p,l,cast_,f.sunClip,nullptr);
        if (f.column.texel<6) { towers(dev,gunsCast_,f.sunClip,nullptr); fittings(dev,f,fitsCast_,f.sunClip,nullptr); }
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const Air* a=f.body==body_ ? air_(body_) : nullptr; if (!a || !a->sheets || parts_.empty() ) return;
        const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view();
        for (int l=0;l<(phone_ ? kLevels : kFine);++l) for (auto& p:parts_) crowd(dev,p,l,blocks_,clip,a);
        towers(dev,guns_,clip,a); fittings(dev,f,fittings_,clip,a);
        dev.setPipeline(sheet_); sun_(); a->bind(dev,4); dev.setVertexBuffer(mesh_,0); dev.setIndexBuffer(order_);
        for (auto& p:parts_) { std::copy(clip.m,clip.m+16,p.u.clip); dev.setUniforms(0,&p.u,sizeof p.u); dev.drawIndexed(count_); }
    }
    bool drawn() const { return !parts_.empty(); }
    bool roams(int body) const override { return body==body_; }        // nearest() is asked: a wall may be closer than the floor
    int host() const override { return body_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* p:{&sheet_,&blocks_,&cast_,&guns_,&gunsCast_,&fittings_,&fitsCast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto s:shaders_) dev.destroyShader(s);
        shaders_.clear(); for (auto* b:{&mesh_,&order_,&box_,&boxOrder_,&gun_,&gunOrder_,&fit_,&fitOrder_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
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
    /// Ground of the dish below the ball at an angle over the plane of the equator of its axis; dish() of kForm. A flat ring, a groove, a deep bowl and a round
    /// plate in the middle of it.
    static constexpr double kRing=.88, kPlate=.235;
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    double sink(double phi) const {
        const double a=planet::kPi/2-foot_, th=planet::kPi/2-phi, t=th/a, u=t/kRing, on=1-smooth(kPlate-.004,kPlate+.004,t), v=t/kPlate, q=kPlate/kRing;
        const double deep=(.03+.97*(1-u*u))*(1-on)+(.97*(1-q*q)-.02-.05*(1-v*v))*on;
        return spec_.radius*(std::cos(a)/std::cos(th)-1)-spec_.rim-spec_.bowl*deep*(1-smooth(kRing-.004,kRing+.004,t));
    }

    // ---- blocks. The same as in kBoxes, digit for digit: whole numbers first, then shares of a square that floats keep exactly.
    static std::uint32_t mix(std::uint32_t h) { h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
    static std::uint32_t seed(int s, int level, int column, int band, int i, int j) { return mix(mix(std::uint32_t(column)*73856093u^std::uint32_t(band+4096)*19349663u^std::uint32_t(s*8+level)*83492791u)+std::uint32_t(i)*2654435761u+std::uint32_t(j)*40503u); }
    struct Block { double a, b, wide, long_, high; };                                  // middle in the square, half sizes, height; metres
    /// How likely something stands on a square of a level: small ones gather in some squares of the next larger kind and leave others smooth.
    static double busy(int s, int level, int column, int band, int i, int j) {
        if (level<2) return s>=kFloor && s<=kWall2b && s!=kWall && s!=kWallb ? .88 : .72;
        if (level<(s==kArmour ? 3 : 4)) return .92;
        return mix(seed(s,level-1,column,band,i>>2,j>>2)+7*0x9e3779b9u)>>16<19661 ? .30 : .90;
    }
    /// False: nothing stands on that square. The edges of the four larger kinds lie on quarters of the square, which are squares of the next kind: a small one
    /// is on a roof or beside it, never over its edge.
    static bool block(std::uint32_t h, double c, int level, int s, double busy, Block& out) {
        const auto part=[&](int k) { return double(mix(h+std::uint32_t(k)*0x9e3779b9u)>>16)/65536; };
        const bool thin=s>=kFloor2 && s<=kWall2b, wall=thin && s!=kFloor2; if (part(0)>busy) return false;
        const auto cut=[&](int k) { const double q=part(k); return level<2 ? std::floor(q*3)*.25 : std::floor(q*q*3)*.25; };      // larger ones are cut more, smaller ones lie side by side with a groove between
        double a0=cut(1), a1=1-cut(2), b0=cut(5), b1=1-cut(6); const double kind=part(4), t=part(3), u=t*t*t;
        if (a1<=a0) a1=a0+.25;
        if (b1<=b0) b1=b0+.25;
        if (thin && !wall && level==2) {} else if (level==2 && !wall) { if (kind<.17) { b0=0; b1=1; a1=a0+.25; } else if (kind<.34) { a0=0; a1=1; b1=b0+.25; } }      // long bars and what lies between them
        else if (level==1 && s==kArmour) { if (kind<.20) { b0=0; b1=1; a1=a0+.25; } else if (kind<.36) { a0=0; a1=1; b1=b0+.25; } }                  // runs of conduits, two hundred metres each
        else if (wall && level==2) { if (kind<.45) { b0=0; b1=1; a1=a0+.25; } else if (kind<.6) { a0=0; a1=1; b1=b0+.25; } }                    // pillars and ledges
        else if (level>=3) { if (kind<.16) { b0=0; b1=1; a1=a0+.25; } else if (kind<.32) { a0=0; a1=1; b1=b0+.25; } }                          // pipes and rails
        if (level==kFine-1) { a0=.08+a0*.8; a1=.08+a1*.8; b0=.08+b0*.8; b1=.08+b1*.8; }
        out.wide=c*((a1-a0)*.5-.015); out.long_=c*((b1-b0)*.5-.015); out.a=c*(a0+a1)*.5; out.b=c*(b0+b1)*.5;
        out.high=c*(level==0 ? .012+.05*t*t : level==1 ? .015+.03*t+.13*u*u : (level<4 ? (s==kArmour ? .015+.08*t*t+.44*u*u : .03+.05*t+.24*u*u) : level<6 ? (thin ? .05+.16*t+.45*u : .10+.26*t+.60*u) : .03+.10*t+.20*u)*(thin && !wall && level==3 ? 1.8 : 1)); if (!thin && level && level<5 && kind>.985) out.high+=c*.3;
        if (thin) out.high=std::min(out.high,wall ? (level==2 ? 6. : 3.) : level==2 ? 4.5 : 9.); else if (s!=kArmour && s!=kFloor && s!=kBowl) out.high=std::min(out.high,60.);
        return true;
    }
    /// The place of a sheet at `b` across it and an angle round its axis, and its axes there.
    void lay(int s, const Form& g, double b, double turn, Vec& p, Vec& ta, Vec& tb, Vec& up) const {
        const Vec poles[3]={{0,1,0},run_,dish_}, k=poles[g.axis], x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0), rad=x0*std::cos(turn)+e0*std::sin(turn); ta=e0*std::cos(turn)-x0*std::sin(turn); (void)s;
        if (g.ball) { const double a=b/spec_.radius; up=k*std::sin(a)+rad*std::cos(a); tb=k*std::cos(a)-rad*std::sin(a); p=up*spec_.radius; }
        else { p=k*(g.x+b*g.dx)+rad*(g.rho+b*g.dr); tb=k*g.dx+rad*g.dr; up=(k*-g.dr+rad*g.dx)*g.sign; }
    }
    /// A box on a sheet, open below: nearer than what is known?
    static void box(Vec d, Vec ta, Vec tb, Vec up, double a0, double a1, double b0, double b1, double z0, double z1, double& best, Vec& way) {
        const double a=planet::dot(d,ta)-(a0+a1)*.5, b=planet::dot(d,tb)-(b0+b1)*.5, z=planet::dot(d,up), x=std::fabs(a)-(a1-a0)*.5, y=std::fabs(b)-(b1-b0)*.5, t=std::max(z-z1,z0-z);
        const Vec na=ta*(a<0 ? -1. : 1.), nb=tb*(b<0 ? -1. : 1.), nz=up*(z>(z0+z1)*.5 ? 1. : -1.);
        if (x<=0 && y<=0 && t<=0) { const double in=std::max({x,y,t}); if (in<best) { best=in; way=in==x ? na : in==y ? nb : nz; } return; }
        const double u=std::max(x,0.), v=std::max(y,0.), w=std::max(t,0.), l=std::sqrt(u*u+v*v+w*w); if (l<best) { best=l; way=l>1e-9 ? (na*u+nb*v+nz*w)*(1/l) : nz; }
    }
    /// Blocks of a sheet round the eye.
    void beside(int s, Vec eye, Vec up, const double (&at)[3], double& best, Vec& way) const {
        const Form g=form(s); const double x=at[g.axis], r=planet::length(eye), rho=std::sqrt(std::max(r*r-x*x,1.)); double b, high;
        if (g.ball) { b=std::asin(std::clamp(x/r,-1.,1.))*spec_.radius; high=r-spec_.radius; } else { b=(x-g.x)*g.dx+(rho-g.rho)*g.dr; high=(-(x-g.x)*g.dr+(rho-g.rho)*g.dx)*g.sign; }
        if (high>best+200 || high<-best-60 || b<g.lo-best || b>g.hi+best) return;
        const Vec poles[3]={{0,1,0},run_,dish_}, k=poles[g.axis], x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0); double turn=std::atan2(planet::dot(up,e0),planet::dot(up,x0)); if (turn<0) turn+=2*planet::kPi;
        const bool thin=s>=kFloor2 && s<=kWall2b;
        for (int l=0;l<kLevels;++l) {
            const double c=cell(l), most=std::min(best,c*2); if (thin && c>2*spec_.narrow) continue;
            const int per=int(std::lround(kBand/c)), j1=int(std::floor((std::min(b+most,g.hi))/c));
            for (int jj=int(std::floor((std::max(b-most,g.lo))/c));jj<=j1;++jj) {
                const int j=int(std::floor(double(jj)/per)), m=jj-j*per; const double n=squares(s,j), whole=n*kBand, here=turn/(2*planet::kPi)*whole, one=whole/(2*planet::kPi*std::max(g.ball ? r*std::cos(b/spec_.radius) : rho,1.)), wide=most*one*1.02;
                const int i1=int(std::floor((here+wide)/c)); if (i1-(here-wide)/c>64) continue;
                for (int ii=int(std::floor((here-wide)/c));ii<=i1;++ii) {
                    int column=int(std::floor(double(ii)/per)); const int i=ii-column*per; const int N=int(n); column=((column%N)+N)%N;
                    Block q; if (!block(seed(s,l,column,j,i,m),c,l,s,busy(s,l,column,j,i,m),q)) continue;
                    if (std::fabs(ii*c+q.a-here)>(best*1.02+q.wide+1)*one || std::fabs(jj*c+q.b-b)>best*1.02+q.long_+1) continue;
                    const double u=i*c+q.a, v=m*c+q.b, bq=j*kBand+v; Vec p,ta,tb,n_; lay(s,g,bq,(column*kBand+u)/whole*2*planet::kPi,p,ta,tb,n_); const Vec d=eye-p;
                    if (const double x_=std::fabs(planet::dot(d,ta))-q.wide, y_=std::fabs(planet::dot(d,tb))-q.long_;x_>best || y_>best) continue;
                    if (!stands(s,p*(1/planet::length(p)),bq,q,g)) continue;
                    double u0=u, v0=v; const double base=l ? under(s,g,column,j,u0,v0,l-1) : 0; box(d,ta,tb,n_,-q.wide,q.wide,-q.long_,q.long_,-60,base+q.high,best,way);
                }
            }
        }
    }
    /// How high it is there: blocks of one kind on another, from this one up. `tops`: their roofs are flat and the ball is not, so at its edge a wide one is higher.
    double under(int s, const Form& g, int column, int j, double u, double v, int level, bool tops=false) const {
        double high[kLevels]{}, more[kLevels]{}; const double whole=squares(s,j)*kBand, u0=u, v0=v; bool any=false;
        for (int l=level;l>=0;--l) {
            const double c=cell(l); if (c>2*spec_.narrow && s>=kFloor2 && s<=kWall2b) continue;
            const int i=int(std::floor(u/c)), m=int(std::floor(v/c)); Block q; if (!block(seed(s,l,column,j,i,m),c,l,s,busy(s,l,column,j,i,m),q) || std::fabs(u-i*c-q.a)>q.wide || std::fabs(v-m*c-q.b)>q.long_) continue;
            Vec p,ta,tb,n; const double a=i*c+q.a, b=m*c+q.b; lay(s,g,j*kBand+b,(column*kBand+a)/whole*2*planet::kPi,p,ta,tb,n); if (!stands(s,p*(1/planet::length(p)),j*kBand+b,q,g)) continue;
            any=true; high[l]=q.high; more[l]=((u0-a)*(u0-a)+(g.ball ? (v0-b)*(v0-b) : 0))/(2*spec_.radius); u=a; v=b;
        }
        double sum=0, best=0; if (any) for (int l=0;l<=level;++l) { sum+=high[l]; if (high[l]>0) best=std::max(best,sum+(tops ? more[l] : 0)); }
        return tops ? best : sum;
    }
    /// The gun towers of kGuns.
    void guns(Vec eye, const double (&at)[3], double& best, Vec& way) const {
        const Form g=form(kFloor2); const double r=planet::length(eye), rho=std::sqrt(std::max(r*r-at[1]*at[1],1.)); if (std::fabs(at[1])>spec_.narrow+30+best || std::fabs(rho-top_[1])>best+120) return;
        const Vec k=run_, x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0); const double n=std::round(2*planet::kPi*spec_.radius/250), foot=g.rho, step=2*planet::kPi*foot/n; double turn=std::atan2(planet::dot(eye,e0),planet::dot(eye,x0)); if (turn<0) turn+=2*planet::kPi;
        const int here=int(std::floor(turn*foot/step));
        for (int q=-1;q<=1;++q) for (int two=0;two<2;++two) {
            const int i=int(std::fmod(here+q+n,n)); const std::uint32_t h=mix(std::uint32_t(i)*2654435761u+std::uint32_t(two)*40503u); const auto part=[&](int k_) { return double(mix(h+std::uint32_t(k_)*0x9e3779b9u)>>16)/65536; };
            const double side=part(0)<.5 ? -1 : 1, look=part(2)<.5 ? -1 : 1, big=two ? 1.35 : 1; Vec p,ta,tb,up; lay(kFloor2,g,side*(two ? spec_.narrow-8 : spec_.narrow+9),(i+.15+.7*part(1))*step/foot,p,ta,tb,up);
            if (std::fabs(p.y)<spec_.half+60 || planet::dot(p,end_)>-30) continue;
            if (!two) p=p+up*spec_.low;
            const Vec d=(eye-p)*(1/big); ta=ta*look; double b=best/big; Vec w=way; box(d,ta,tb,up,-4.5,4.5,-4.5,4.5,-3,12,b,w); box(d,ta,tb,up,-2.6,2.6,-2.7,2.7,0,15.2,b,w); box(d,ta,tb,up,2,10.5,-1.55,1.55,13.2,16.7,b,w); if (b*big<best) { best=b*big; way=w; }
        }
    }
    // ---- what stands there in few pieces: the eight emitters round the bowl, projectors of the tractor beams, the wall that ends the narrow trench with the main port
    // in it. The film gives no plan of the projectors: their places and size are chosen here.
    enum Shape { kEmitter, kProjector, kShut, kMain, kCover, kShapes };
    static constexpr double kFront=2.4;                 // what the wall across the trench carries stands out so far
    struct Fit { int shape; Vec p, up, ta; double wide, high; };
    void fit(double b) {
        fits_.clear(); const double R=spec_.radius, a=planet::kPi/2-foot_, th=a*.79; const Vec e1=planet::normalize(planet::cross(run_,dish_)), e2=planet::cross(dish_,e1);
        for (int i=0;i<8;++i) { const double z=i*planet::kPi/4; const Vec q=dish_*std::cos(th)+(e1*std::cos(z)+e2*std::sin(z))*std::sin(th), p=q*(R+sink(planet::kPi/2-th)), up=planet::normalize(dish_*(R+9000)-p); fits_.push_back({kEmitter,p,up,planet::normalize(planet::cross(up,dish_)),640,580}); }
        const double lon[]={17,17,28,28,64,118,165,212,262,318}; for (int i=0;i<10;++i) { const double y=(i%2 ? -1 : 1)*(spec_.half+130)/R; const Vec h=planet::direction(0,lon[i]), up=planet::normalize(h+Vec{0,y,0}); fits_.push_back({kProjector,up*R,up,planet::normalize(planet::cross(Vec{0,1,0},up)),72,190}); }
        const double foot=top_[1]-spec_.low; const Vec o=planet::direction(0,spec_.bays[3].lon);
        for (int i=0;i<2;++i) { const Vec up=(Vec{0,1,0}*std::sin(b)+o*std::cos(b))*(i ? -1. : 1.); fits_.push_back({kShut,up*foot,up,planet::normalize(planet::cross(end_*-1,up)),60,0}); fits_.push_back({i ? kCover : kMain,up*foot,up,planet::normalize(planet::cross(end_*-1,up)),60,0}); }
    }
    void fits(Vec eye, double& best, Vec& way) const {
        for (const Fit& f:fits_) if (f.high>0) {
            const Vec d=eye-f.p; const double z=planet::dot(d,f.up), rho=std::sqrt(std::max(planet::dot(d,d)-z*z,1e-12)), x=rho-f.wide, t=z-f.high; if (x>best || t>best) continue; const Vec out=(d-f.up*z)*(1/rho);
            if (x<=0 && t<=0) { const double in=std::max(x,t); if (in<best) { best=in; way=in==x ? out : f.up; } continue; }
            const double u=std::max(x,0.), w=std::max(t,0.), l=std::sqrt(u*u+w*w); if (l<best) { best=l; way=(out*u+f.up*w)*(1/std::max(l,1e-9)); }
        }
    }
    /// Metres, x along the wall, y out of it, z up; the last number is the way the face looks: 64ths of a turn round z and, after the point, its rise.
    void shapes(std::vector<float>& v, std::vector<std::uint16_t>& k) {
        std::uint32_t from=0; const auto done=[&](Shape s) { shape_[s].from=from; shape_[s].count=std::uint32_t(k.size())-from; from=std::uint32_t(k.size()); };
        const auto face=[&](std::array<Vec,4> p, Vec n) { const auto at=std::uint16_t(v.size()/4); const double turn=std::atan2(n.y,n.x)/(2*planet::kPi)*64, rise=std::asin(std::clamp(n.z,-1.,1.))/planet::kPi; const float w=float((int(std::lround(turn))+64)%64)+float(.5+rise*.96); for (Vec q:p) v.insert(v.end(),{float(q.x),float(q.y),float(q.z),w}); for (int q:{0,1,2,0,2,3}) k.push_back(std::uint16_t(at+q)); };
        // Turned round z, or round the axis of the main port when `wall` is above zero: there the height goes out of the wall.
        const auto lathe=[&](std::initializer_list<std::array<double,2>> line, int n, double wall=0) {
            const auto put=[&](double r, double a, double h) { return wall>0 ? Vec{r*std::cos(a),h,wall+r*std::sin(a)} : Vec{r*std::cos(a),r*std::sin(a),h}; };
            for (auto q=line.begin();q+1!=line.end();++q) { const double r0=(*q)[0], h0=(*q)[1], r1=q[1][0], h1=q[1][1], l=std::max(std::hypot(r1-r0,h1-h0),1e-9), nr=(h1-h0)/l, nh=(r0-r1)/l;
                for (int i=0;i<n;++i) { const double a=2*planet::kPi*i/n, b=2*planet::kPi*(i+1)/n, m=(a+b)*.5; const Vec e=put(nr,m,nh); face({put(r0,a,h0),put(r0,b,h0),put(r1,b,h1),put(r1,a,h1)},wall>0 ? e-Vec{0,0,wall} : e); } } };
        const auto box=[&](double x0, double x1, double y0, double y1, double z0, double z1) {
            face({Vec{x0,y1,z0},Vec{x1,y1,z0},Vec{x1,y1,z1},Vec{x0,y1,z1}},{0,1,0}); face({Vec{x0,y0,z0},Vec{x0,y1,z0},Vec{x0,y1,z1},Vec{x0,y0,z1}},{-1,0,0}); face({Vec{x1,y0,z0},Vec{x1,y1,z0},Vec{x1,y1,z1},Vec{x1,y0,z1}},{1,0,0});
            face({Vec{x0,y0,z1},Vec{x1,y0,z1},Vec{x1,y1,z1},Vec{x0,y1,z1}},{0,0,1}); face({Vec{x0,y0,z0},Vec{x1,y0,z0},Vec{x1,y1,z0},Vec{x0,y1,z0}},{0,0,-1}); };
        lathe({{640,-700},{640,110},{590,170},{590,240},{520,300},{520,470},{560,500},{560,580},{440,580},{420,430},{210,380},{190,470},{0,490}},phone_ ? 16 : 28); done(kEmitter);
        lathe({{72,-30},{72,14},{58,26},{58,40},{34,58},{34,66},{38,66},{38,72},{31,72},{30,84},{34,84},{34,90},{28,90},{27,112},{38,124},{38,138},{30,144},{44,160},{70,184},{72,190},{67,188},{40,164},{12,156},{9,186},{0,188}},phone_ ? 16 : 40);
        for (int i=0;i<4;++i) { const double s=i&1 ? 1 : -1, a=s>0 ? 20 : -66, b=s>0 ? 66 : -20; if (i<2) { box(a,b,-3,3,0,92); box(a*.9,b*.9,-6,6,0,34); } else { box(-3,3,a,b,0,92); box(-6,6,a*.9,b*.9,0,34); } } done(kProjector);
        const double half=spec_.narrow, low=spec_.low, z=44, r=20.5;
        {   // the wall with a round hole in it
            std::vector<double> turn; for (int i=0;i<48;++i) turn.push_back(2*planet::kPi*i/48); for (double x:{-half,half}) for (double y:{-1-z,low+.4-z}) { double a=std::atan2(y,x); turn.push_back(a<0 ? a+2*planet::kPi : a); } std::sort(turn.begin(),turn.end()); turn.push_back(turn[0]+2*planet::kPi);
            const auto far=[&](double a) { const double c=std::cos(a), s=std::sin(a), l=std::min(half/std::max(std::fabs(c),1e-9),(s>0 ? low+.4-z : 1+z)/std::max(std::fabs(s),1e-9)); return Vec{c*l,0,z+s*l}; }; const auto near=[&](double a) { return Vec{r*std::cos(a),0,z+r*std::sin(a)}; };
            for (std::size_t i=0;i+1<turn.size();++i) if (turn[i+1]-turn[i]>1e-6) face({near(turn[i]),near(turn[i+1]),far(turn[i+1]),far(turn[i])},{0,1,0});
        }
        for (double s:{-1.,1.}) { box(std::min(s*36.9,s*33.4),std::max(s*36.9,s*33.4),-.5,2.3,-1,low); box(std::min(s*29.6,s*28.2),std::max(s*29.6,s*28.2),-.5,1.5,-1,low); }
        box(-half,half,-3,1.2,low-2.6,low+.9); box(-half,half,-.5,1.9,12.6,14.4); box(-half,half,-.5,1.1,16,16.7); box(-half,half,-.5,1.0,1.1,1.8);
        // Small things of many sizes all over it, but not on the rim of the port.
        std::uint32_t h=77; const auto luck=[&] { h=mix(h*2654435761u+1); return double(h>>16)/65536; }; const int many=phone_ ? 160 : 620;
        for (int i=0;i<many;++i) { const double big=i<60 ? 5.5 : i<240 ? 2.4 : 1.1, x=(luck()-.5)*2*(half-1), y=1+luck()*(low-5), w=big*(.12+.38*luck()), l=big*(.12+.38*luck()), out=std::min(big*(.10+.30*luck()),2.3); if (std::hypot(std::max(std::fabs(x)-w,0.),std::max(std::fabs(y-z)-l,0.))<25.4 || std::fabs(x)+w>half-.2 || y+l>low-2.8) continue; box(x-w,x+w,-.3,out,y-l,y+l); }
        done(kShut);
        lathe({{25.2,-.2},{25.2,1.7},{24.8,2.3},{23.7,2.3},{23.4,1.2},{22.5,1.2},{22.2,1.9},{21.2,1.9},{20.5,1.2},{20.5,-14}},56,z); lathe({{20.5,-14},{0,-14}},56,z); lathe({{7.4,-1.8},{7.4,-.5},{6.4,-.5},{6.4,-1.8}},40,z); lathe({{2.6,-1.6},{2.2,-.6},{0,-.6}},24,z);
        for (int i=0;i<24;++i) { const double a=2*planet::kPi*i/24, c=std::cos(a), s=std::sin(a), w=.26; const auto at=[&](double q, double e, double y) { return Vec{q*c-e*s,y,z+q*s+e*c}; }; const double q0=i%2 ? 7.2 : 2.2; face({at(q0,-w,-.7),at(20.6,-w,-.7),at(20.6,w,-.7),at(q0,w,-.7)},{0,1,0}); for (double e:{-w,w}) face({at(q0,e,-.7),at(20.6,e,-.7),at(20.6,e,-2),at(q0,e,-2)},{e<0 ? s : -s,0,e<0 ? -c : c}); }
        lathe({{14.1,-1.7},{14.1,-.62},{13.4,-.62},{13.4,-1.7}},48,z);
        for (double s:{-1.,1.}) { box(s*26-.9,s*26+.9,-.2,1.5,59.2,60.8); }
        done(kMain); lathe({{20.7,-.3},{20.7,.3},{0,.3}},48,z); done(kCover);
    }
    void fittings(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air) {
        if (parts_.empty()) return;
        const double pixel=2*std::tan(double(f.camera.fovY)*.5)/f.height;
        for (int s=0;s<kShapes;++s) {
            auto u=parts_[0].u; int n=0; const auto axis=[&](Vec v, double w) { const auto a=f.toSceneAxis(v); return float4{a.x,a.y,a.z,float(w)}; };
            for (const Fit& q:fits_) { const Vec at=q.p-f.eye; const double far=planet::length(at); if (q.shape!=s || q.wide<far*pixel*.6 || (!air && far>q.wide*400) || (s!=kEmitter && planet::dot(f.eye,q.p)<planet::dot(q.p,q.p)*.97 && far>30000)) continue; const auto x=f.toSceneAxis(at*(1/far)); u.bands[n*3]={float(x.x*far),float(x.y*far),float(x.z*far),1}; u.bands[n*3+1]=axis(q.up,0); u.bands[n*3+2]=axis(q.ta,0); ++n; }
            if (!n) continue;
            std::copy(clip.m,clip.m+16,u.clip); u.box={s==kEmitter ? 800.f : s==kProjector ? 50.f : 12.5f,0,float(s),0}; u.band.w=9;
            dev.setPipeline(pipe); if (air) { sun_(); air->bind(dev,4); } dev.setVertexBuffer(fit_,0); dev.setIndexBuffer(fitOrder_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(shape_[s].count,shape_[s].from,0,std::uint32_t(n));
        }
    }
    double tall(int s, Vec up, double b) const {
        if (s==kBowl || s==kRim) return 0;
        const Form g=form(s); const Vec poles[3]={{0,1,0},run_,dish_}, k=poles[g.axis], x0=planet::normalize(planet::cross(std::fabs(k.y)>.9 ? Vec{0,0,1} : Vec{0,1,0},k)), e0=planet::cross(k,x0);
        const int j=int(std::floor(b/kBand)); const double n=squares(s,j); double a=std::atan2(planet::dot(up,e0),planet::dot(up,x0))/(2*planet::kPi)*n; if (a<0) a+=n;
        const int column=int(std::floor(a)); return under(s,g,column,j,(a-column)*kBand,b-j*kBand,kLevels-1,true);
    }
    /// No block stands so near to an opening, metres from the middle of its sill.
    double clearing(int i) const { return i<3 ? std::hypot(spec_.bays[i].wide,spec_.bays[i].high)+43 : 32; }      // the Sun stands low at the port: what is 9 m high throws its shadow 28 m far
    static constexpr double kRimmed=2.3, kLow=9;    // the smallest parts come up to the rim of the port, those as high as a man stay so far that they throw no shadow into it
    /// Middle of the round hole: its lowest point is the place of the opening.
    Vec hole() const { const Vec n=bays_[3]; return n*(top_[1]-spec_.low)+planet::normalize(Vec{0,1,0}-n*n.y); }
    /// No block hangs over an edge.
    bool stands(int s, Vec up, double b, const Block& q, const Form& g) const {
        const double R=spec_.radius, w=std::hypot(q.wide,q.long_); if (b-q.long_<g.lo || b+q.long_>g.hi) return false;
        if (s==kArmour) return std::fabs(up.y)*R>spec_.half+w*2 && (std::fabs(planet::dot(up,run_))*R>spec_.narrow+w*2 || planet::dot(up,end_)*R>w*2) && planet::dot(up,dish_)*R<R*std::sin(foot_)-w*2;
        if (s==kFloor) { const double r=top_[0]-spec_.deep; const Vec at=up*(r/std::max(std::hypot(up.x,up.z),1e-3)); for (int i=0;i<3;++i) if (planet::length(at-bays_[i]*r)<=clearing(i)+w*2) return false; return true; }
        if (s>=kFloor2 && s<=kWall2b && planet::dot(up,end_)*R>-w*2) return false;
        if (s==kFloor2) { const double r=top_[1]-spec_.low; const Vec at=up*(r/std::max(std::sqrt(1-std::min(planet::dot(up,run_)*planet::dot(up,run_),1.)),1e-3)); if (planet::length(at-hole())<=(w<.7 ? kRimmed+w : w<2.4 ? kLow+w : clearing(3)+w*2)) return false; }
        // Nothing on the upper hand of the walls beside the port: its shadow would lie across the opening.
        if ((s==kWall2 || s==kWall2b) && b-q.long_<12 && planet::length(up*(R-b)-bays_[3]*(top_[1]-spec_.low))<130) return false;
        if (s>=kFloor2 && s<=kWall2b) return std::fabs(up.y)*R>spec_.half+w*2;
        return true;
    }

    struct Uniforms { float clip[16]; float4 t, k, r, form, line, slope, span, band, box, cut[3], gap, look, end, bay[4], door[4], bands[kMost]; };
    struct Part { int sheet=0; double at=0, off=0; Uniforms u; };
    static double length3(double a, double b) { return std::hypot(a,b); }
    /// Blocks of one size round the eye.
    void crowd(gfx::Device& dev, Part& p, int level, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air) {
        const double c=cell(level); const int n=phone_ ? 20 : level==4 || level==5 ? 48 : 34; const double reach=c*(n-1);
        if (p.off>reach || p.sheet>=kRim || (p.sheet>=kFloor2 && p.sheet<=kWall2b && c>2*spec_.narrow)) return;
        dev.setPipeline(pipe); if (air) { sun_(); air->bind(dev,4); } dev.setVertexBuffer(box_,0); dev.setIndexBuffer(boxOrder_);
        std::copy(clip.m,clip.m+16,p.u.clip); p.u.box={float(c),float(n),float(level),float(reach)}; dev.setUniforms(0,&p.u,sizeof p.u); dev.drawIndexed(30,0,0,std::uint32_t(4*n*n));
    }

    /// Gun towers along the narrow trench: one of a pair on its edge, the other on its floor by the wall.
    void towers(gfx::Device& dev, gfx::PipelineHandle pipe, const aiverse::render::mat4& clip, const Air* air) {
        for (auto& p:parts_) if (p.sheet==kFloor2 && p.off<7000) {
            const double n=std::round(2*planet::kPi*spec_.radius/250), a=p.at/(2*planet::kPi)*n, i=std::floor(a), step=2*planet::kPi*(top_[1]-spec_.low)/n; auto u=p.u; const int many=phone_ ? 16 : 36;
            std::copy(clip.m,clip.m+16,u.clip); u.box={12.5f,float(many),float((a-i)*step),float(i<0 ? i+n : i)}; u.slope.z=float(step); u.slope.w=float(n);
            dev.setPipeline(pipe); if (air) { sun_(); air->bind(dev,4); } dev.setVertexBuffer(gun_,0); dev.setIndexBuffer(gunOrder_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(gunCount_,0,0,std::uint32_t(4*many));
        }
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; bool phone_; int body_=-1; StationSpec spec_; Vec dish_{0,0,1}, run_{1,0,0}, end_{0,1,0}, bays_[4]; double top_[2]{1,1}, foot_=1; std::string error_;
    std::vector<Part> parts_; gfx::PipelineHandle sheet_, blocks_, cast_, guns_, gunsCast_; std::vector<gfx::ShaderHandle> shaders_; gfx::BufferHandle mesh_, order_, box_, boxOrder_, gun_, gunOrder_, fit_, fitOrder_; std::uint32_t count_=0, gunCount_=0; gfx::PipelineHandle fittings_, fitsCast_;
    std::vector<Fit> fits_; struct { std::uint32_t from=0, count=0; } shape_[kShapes];

    // sT, sK, sR: round the axis, along it, away from it at the eye, axes of the scene; sT.w: metres in its unit. sForm: 0 the ball (the angle under the eye, its
    // radius, is it the bowl) or 1 straight across (which side is out). sLine: from the eye to the sheet along the axis and away from it, then the edge of
    // the dish and its step, or how far from the axis the sheet is. sSlope: the way b goes; depth of the bowl. sSpan: ends of b from the eye, how fine under it.
    // sBand: b of the eye in its band, the band, the first of sBands, the sheet. sBands: metres in a radian, the eye in its square, the square, how many.
    // sCut: axes of the trenches and of the dish, the eye along them. sGap: half widths, the edge of the dish, depth of the narrow one. sLook: a pixel at a metre, seconds, radius, the eye round the axis.
    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 sClip; vec4 sT,sK,sR,sForm,sLine,sSlope,sSpan,sBand,sBox,sCut[3],sGap,sLook,sEnd,sBay[4],sDoor[4],sBands[80]; };\n";
    // A point of the sheet from the eye, metres: without big numbers, by half angles.
    static constexpr const char* kForm=R"(
float dish(float th){ float a=1.5707963-sLine.z, t=th/a, u=t/.88, on=1.-smoothstep(.231,.239,t), v=t/.235, deep=mix(.03+.97*(1.-u*u),.97*.928687-.02-.05*(1.-v*v),on);
  return sForm.z*(cos(a)/cos(th)-1.)-sLine.w-sSlope.w*deep*(1.-smoothstep(.876,.884,t)); }
vec3 sheet(float db,float dl,out vec3 ta,out vec3 tb,out vec3 n){
  float s2=sin(dl*.5); s2*=2.*s2; vec3 rad=sR.xyz*cos(dl)+sT.xyz*sin(dl); ta=sT.xyz*cos(dl)-sR.xyz*sin(dl); float x,rho,r;
  if(sForm.x<.5){ float dp=db/sForm.z, p=sForm.y+dp, k=2.*sForm.z*sin(dp*.5), m=sForm.y+dp*.5, h=0., g=0.; if(sForm.w>.5){ h=dish(1.5707963-p); g=-(dish(1.5707963-p+2e-4)-dish(1.5707963-p-2e-4))/(4e-4*sForm.z); }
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
vec4 B; int band;
// One block: the square it stands on (counted from the eye), its half sizes and height, its middle. Station::block() and stands().
bool one(int s,int lev,float c,ivec2 at,out vec3 q,out vec2 m,out uint h){
  float per=3200./c; int row=at.y-int(floor(float(at.y)/per))*int(per), I=int(floor(float(at.x)/per)), column=int(mod(float(I)+B.z,B.w)+.5), col=at.x-I*int(per); if(column>=int(B.w+.5)) column=0;
  h=sMix(sMix(uint(column)*73856093u^uint(band+4096)*19349663u^uint(s*8+lev)*83492791u)+uint(col)*2654435761u+uint(row)*40503u);
  bool thin=s>=4&&s<=6, wall=thin&&s!=4; q=vec3(0.); m=vec2(0.);
  float busy=lev<2?(thin||s==1?.88:.72):.92; if(lev>=4||lev==3&&s==0){ uint g=sMix(sMix(uint(column)*73856093u^uint(band+4096)*19349663u^uint(s*8+lev-1)*83492791u)+uint(col>>2)*2654435761u+uint(row>>2)*40503u); busy=sPart(g,7)<.30?.30:.90; } if(sPart(h,0)>busy) return false;
  vec4 cut=vec4(sPart(h,1),sPart(h,2),sPart(h,5),sPart(h,6)); cut=floor((lev<2?cut:cut*cut)*3.)*.25; float a0=cut.x, a1=1.-cut.y, b0=cut.z, b1=1.-cut.w, kind=sPart(h,4), t=sPart(h,3), u=t*t*t;
  if(a1<=a0) a1=a0+.25; if(b1<=b0) b1=b0+.25;
  if(!wall&&lev==2){ if(!thin&&kind<.17){ b0=0.; b1=1.; a1=a0+.25; } else if(!thin&&kind<.34){ a0=0.; a1=1.; b1=b0+.25; } }
  else if(lev==1&&s==0){ if(kind<.20){ b0=0.; b1=1.; a1=a0+.25; } else if(kind<.36){ a0=0.; a1=1.; b1=b0+.25; } }
  else if(wall&&lev==2){ if(kind<.45){ b0=0.; b1=1.; a1=a0+.25; } else if(kind<.6){ a0=0.; a1=1.; b1=b0+.25; } }
  else if(lev>=3){ if(kind<.16){ b0=0.; b1=1.; a1=a0+.25; } else if(kind<.32){ a0=0.; a1=1.; b1=b0+.25; } }
  if(lev==6){ a0=.08+a0*.8; a1=.08+a1*.8; b0=.08+b0*.8; b1=.08+b1*.8; }
  q=vec3(vec2(a1-a0,b1-b0)*.5-.015,lev==0?.012+.05*t*t:lev==1?.015+.03*t+.13*u*u:(lev<4?(s==0?.015+.08*t*t+.44*u*u:.03+.05*t+.24*u*u):lev<6?(thin?.05+.16*t+.45*u:.10+.26*t+.60*u):.03+.10*t+.20*u)*(s==4&&lev==3?1.8:1.))*c; if(!thin&&lev>0&&lev<5&&kind>.985) q.z+=c*.3; if(thin) q.z=min(q.z,wall?(lev==2?6.:3.):lev==2?4.5:9.); else if(s!=0&&s!=1&&s!=8) q.z=min(q.z,60.);
  m=vec2((float(at.x)+(a0+a1)*.5)*c-B.y,(float(at.y)+(b0+b1)*.5)*c-sBand.x); if(m.y-q.y<sSpan.x||m.y+q.y>sSpan.y) return false; return true; }
bool stands(int s,vec3 p,vec3 q,float b){ float wide=length(q.xy)*2.; if(s==1) for(int i=0;i<3;i++) if(length(p-sBay[i].xyz)<sDoor[i].z+wide) return false;
  if(s>=4&&s<=6&&dot(p,sEnd.xyz)+sEnd.w>-wide) return false;
  if(s==4&&length(p-sDoor[3].xyz)<(wide<1.4?2.3+wide*.5:wide<4.8?9.+wide*.5:sDoor[3].w+wide)) return false;
  if((s==5||s==6)&&b-q.y-sSpan.x<12.&&length(p-sBay[3].xyz)<130.) return false;
  if(s==0&&(abs(dot(p,sCut[0].xyz)+sCut[0].w)<sGap.x+wide||(abs(dot(p,sCut[1].xyz)+sCut[1].w)<sGap.y+wide&&dot(p,sEnd.xyz)+sEnd.w<wide)||dot(p,sCut[2].xyz)+sCut[2].w>sGap.z-wide)) return false;
  return !(s>=4&&s<=6&&abs(dot(p,sCut[0].xyz)+sCut[0].w)<sGap.x+wide); }
vec3 block(out vec3 n,out vec3 ta,out vec3 tb,out vec4 at){
  n=ta=tb=vec3(0.,1.,0.); at=vec4(0.); vec3 none=vec3(0.,0.,1e9); int w=int(sBox.y)*2, lev=int(sBox.z+.5), s=int(sBand.w+.5); float c=sBox.x;
  int j=int(floor(sBand.x/c))+gl_InstanceID/w-w/2, J=int(floor(float(j)*c/3200.)), of; band=J+int(sBand.y+(sBand.y<0.?-.5:.5)); of=band-int(sBand.z+(sBand.z<0.?-.5:.5)); if(of<0||of>=80) return none;
  B=sBands[of]; if(B.w<1.) return none; vec3 q; vec2 m; uint h; if(!one(s,lev,c,ivec2(int(floor(B.y/c))+gl_InstanceID%w-w/2,j),q,m,h)||abs(m.x)>3.*B.x) return none;
  vec3 up,p=sheet(m.y,m.x/B.x,ta,tb,up); float d=length(p), grow=1.-smoothstep(.7,.98,d/sBox.w), base=0.; if(grow<=0.||!stands(s,p,q,m.y)) return none;
  vec2 o=m; for(int l=lev-1;l>=(s>=4&&s<=6?2:0);l--){ float k=800./pow(4.,float(l)); vec3 Q; vec2 M; uint H; if(one(s,l,k,ivec2(floor((o+vec2(B.y,sBand.x))/k)),Q,M,H)&&abs(o.x-M.x)<=Q.x&&abs(o.y-M.y)<=Q.y&&stands(s,p+ta*(M.x-m.x)+tb*(M.y-m.y),Q,M.y)){ base+=Q.z; o=M; } }
  q.z*=grow; base-=(1.-grow)*.05*c; vec3 e=aBox.xyz*q; p+=ta*e.x+tb*e.y+up*(base+e.z-(1.-aBox.z)*.02*c); float seedling=float(h&1023u)+1.; int f=int(aBox.w+.5);
  if(f==0){ n=up; at=vec4(e.x+q.x,e.y+q.y,seedling,0.); }
  else if(f<3){ n=f==1?ta:-ta; ta=tb; tb=up; at=vec4(e.y+q.y,e.z,seedling+1100.*float(f),1.); }
  else { n=f==3?tb:-tb; tb=up; at=vec4(e.x+q.x,e.z,seedling+1100.*float(f),1.); }
  at.w+=2.*float(lev); return p;
}
)";
    static constexpr const char* kGuns=R"(
layout(location=0) in vec4 aBox;
out vec3 vP,vN,vTa,vTb; out vec4 vAt;
uint sMix(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
float sPart(uint h,int k){ return float(sMix(h+uint(k)*0x9e3779b9u)>>16)/65536.; }
vec3 gun(out vec3 n,out vec3 ta,out vec3 tb,out vec4 at){
  int two=gl_InstanceID%2, k=gl_InstanceID/2-int(sBox.y); uint h=sMix(uint(int(mod(sBox.w+float(k),sSlope.w)+.5))*2654435761u+uint(two)*40503u); float side=sPart(h,0)<.5?-1.:1., turn=sPart(h,2)<.5?-1.:1., big=two==0?1.:1.35;
  float a=(float(k)+.15+.7*sPart(h,1))*sSlope.z-sBox.z, b=side*(two==0?sGap.y+9.:sGap.y-8.)+(sSpan.y-sGap.y); vec3 up,p=sheet(b,a/sLine.z,ta,tb,up); n=up; at=vec4(0.);
  if(abs(dot(p,sCut[0].xyz)+sCut[0].w)<sGap.x+60.||dot(p,sEnd.xyz)+sEnd.w>-30.) return vec3(0.,0.,1e9);
  if(two==0) p+=up*sGap.w; vec3 e=aBox.xyz*vec3(turn,1.,1.)*big; p+=ta*e.x+tb*e.y+up*e.z; int f=int(aBox.w+.5); at.z=float(h&1023u)+1.+1100.*float(f); at.w=5.;
  if(f==0) at.xy=e.xy+20.; else if(f<3){ n=ta*(f==1?turn:-turn); ta=tb; tb=up; at.xy=e.yz+20.; } else { n=f==3?tb:-tb; tb=up; at.xy=e.xz+20.; }
  return p; }
)";
    static constexpr const char* kFit=R"(
layout(location=0) in vec4 aBox; out vec3 vP,vN,vTa,vTb; out vec4 vAt;
vec3 fit(out vec3 n,out vec3 ta,out vec3 tb,out vec4 at){
  int i=gl_InstanceID*3; vec3 up=sBands[i+1].xyz, x=sBands[i+2].xyz, y=cross(up,x); float c=floor(aBox.w), a=c*.09817477, r=(aBox.w-c-.5)/.96*3.14159265; vec3 o=x*cos(a)+y*sin(a); n=o*cos(r)+up*sin(r); ta=y*cos(a)-x*sin(a); tb=cross(n,ta);
  vec2 q=vec2(aBox.y*cos(a)-aBox.x*sin(a),aBox.z*cos(r)-(aBox.x*cos(a)+aBox.y*sin(a))*sin(r)); at=vec4(q+3.*sBox.x,37.+13.*c+float(gl_VertexID/4%7)*31.,5.); return sBands[i].xyz+x*aBox.x+y*aBox.y+up*aBox.z; }
)";
    // From afar: zones between bright parallels, cut into tall panels of many widths, some of them into fields of small ones; at night rows of lamps. Near by a
    // square is cut into sixteen plates, each of them again, down to what a pixel sees.
    static constexpr const char* kPaint=R"(
in vec3 vP,vN,vTa,vTb; in vec4 vAt; layout(location=0) out vec4 o;
uint sMix(uint h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16); }
float sPart(uint h,int k){ return float(sMix(h+uint(k)*0x9e3779b9u)>>16)/65536.; }
uint sKey(int a,int b,int c){ return sMix(sMix(uint(a+70000)*73856093u^uint(b+4096)*19349663u)+uint(c)*83492791u); }
float zoneAt(int k,bool north){ float n[8]=float[8](4.2,19.7,29.6,43.,58.5,61.5,76.,90.), z[8]=float[8](4.2,20.5,30.,42.,57.,71.,79.,90.); return north?n[k]:z[k]; }
// Uneven panels along one line, n of them in the whole: which one, how far its nearest edge, how wide.
vec3 panel(float x,float n,int key){ float i=floor(x), f=x-i, l=.8*sPart(sKey(int(mod(i,n)),key,1),0); if(f<l){ i-=1.; f+=1.; l=.8*sPart(sKey(int(mod(i,n)),key,1),0); } float r=1.+.8*sPart(sKey(int(mod(i+1.,n)),key,1),0); return vec3(mod(i,n),min(f-l,r-f),r-l); }
float edge(float d,float w,float px){ return (1.-smoothstep(w*.5,w*.5+px,d))*min(w/px,1.); }
// Lamps in short rows: along the parallels (0) or up the meridians (1). Metres on the armour; a lamp is never smaller than a pixel.
float rows(float lat,float lon,float px,int way,float busy,float k_){
  float R=sLook.z, tall_=(way==0?.0072:.05)*k_, long_=(way==0?.05:.0072)*k_, r=floor(lat/tall_), n=max(floor(6.2831853*cos((r+.5)*tall_)/long_),1.), x=lon*.159154943*n, c=floor(x); uint h=sKey(int(mod(c,n)),int(r),(k_<1.?17:7)+way); if(sPart(h,0)>busy) return 0.;
  float along=way==0?x-c:lat/tall_-r, across=way==0?lat/tall_-r:x-c, many=18., from=floor(sPart(h,1)*10.), len=2.+floor(sPart(h,2)*sPart(h,2)*15.), i=floor(along*many); if(i<from||i>=from+len) return 0.;
  uint g=sMix(h+uint(int(i))*2654435761u); if(sPart(g,0)>.8) return 0.; vec2 d=vec2((along*many-i-.5)/many*.05,(across-.2-.6*sPart(h,3))*.0072)*R*k_; float size=clamp(px*.62,2.5,400.); vec2 k=1.-smoothstep(vec2(size*.55),vec2(size*1.15),abs(d)); float b=sPart(g,1);
  return k.x*k.y*(.22+1.9*b*b*b*b)*(.45+1.1*sPart(h,4)*sPart(h,4)); }
void main(){
  int s=int(sBand.w+.5); float R0=sLook.z; vec3 P=vP+aEye.xyz, X=vec3(dot(vP,sCut[0].xyz)+sCut[0].w,dot(vP,sCut[1].xyz)+sCut[1].w,dot(vP,sCut[2].xyz)+sCut[2].w); bool boxy=vAt.z>0.;
  float Xe=dot(vP,sEnd.xyz)+sEnd.w; int kind_=s==9?int(sBox.z+.5):-1, pl=s==9?(kind_==0?8:kind_==1?0:4):s;      // pl: whose shade it stands in
  if(!boxy){ if(s==0&&(abs(X.x)<sGap.x||(abs(X.y)<sGap.y&&Xe<0.)||X.z>sGap.z)) discard; if(s>=4&&s<=6&&(abs(X.x)<sGap.x||Xe>0.)) discard;
    if((s==2||s==3)&&Xe<0.&&abs(X.y)<sGap.y&&vAt.y-sSpan.x<sGap.w) discard; }
  float dist=length(vP); vec3 d=vP/dist, V=-d, N0=normalize(vN), up=normalize(P), S=aTo.xyz; float nv=abs(dot(N0,V)), flat_=dist*sLook.x, px=flat_/sqrt(max(nv,.03));
  float tint=0., seam=0., rough=1., home=0.; vec3 hue=vec3(.985,1.,.975); vec2 bend=vec2(0.); vec3 lamp=vec3(0.), pool=vec3(0.); const vec3 warm=vec3(1.,.86,.62), cold=vec3(.80,.91,1.);
  float lat=asin(clamp(X.x/R0,-1.,1.)), lon=atan(dot(P,sT.xyz),dot(P,sR.xyz))+sLook.w; vec2 pq=vec2(flat_/max(abs(dot(V,normalize(cross(sCut[0].xyz,up)))),.0)*0.+px,px);
  // ---- the ball: s==0, the ground and what stands on it take the same panels
  if(s==0){
    float deg=abs(lat)*57.29578, line=1e9, lo=0., hi=0.; int z=0; bool north=lat>0.; for(int k=0;k<7;k++){ float e=zoneAt(k,north); line=min(line,abs(deg-e)); if(deg>e){ lo=e; z=k+1; } } hi=zoneAt(z,north); line*=R0*.01745329;
    bool bare=z==0||z==5||z==7; int zone_=z+(north?0:20); float mid=cos((lo+hi)*.5*.01745329), round_=lon*.159154943, v=(deg-lo)/(hi-lo), far_=6.2831853*R0*mid;
    float nA=max(floor(360./9.*mid),4.), nB=floor(360./2.6*mid), nC=floor(360./.85*mid), nD=floor(360./.26*mid);
    vec3 A=panel(round_*nA,nA,zone_), B=panel(round_*nB,nB,zone_+40), C=panel(round_*nC,nC,zone_+80), D=panel(round_*nD,nD,zone_+120); float wA=far_/nA, wB=far_/nB, wC=far_/nC, wD=far_/nD;
    uint a=sKey(int(A.x),zone_,2), b=sKey(int(B.x),zone_,3), c=sKey(int(C.x),zone_,4), e=sKey(int(D.x),zone_,5); float sB=1.-smoothstep(.3,1.2,px/wB), sC=1.-smoothstep(.25,.9,px/wC), sD=1.-smoothstep(.25,.9,px/wD);
    if(bare){ tint+=.34+(sPart(a,0)-.5)*.08+(sPart(c,0)-.5)*.10*sC; seam=max(seam,edge(A.y*wA,60.,px)*.5); }
    else {
      bool field=sPart(a,0)<.55, light=sPart(b,0)<.24; tint+=(field?-.20:-.04)+(sPart(a,1)-.5)*.14;
      if(light) tint+=.40*sB; else { tint+=(sPart(b,1)-.5)*.20*sB; tint+=(sPart(c,1)<.16?.36:(sPart(c,2)-.5)*.20)*sC; tint+=(sPart(e,0)-.5)*(field?.44:.20)*sD; }
      seam=max(seam,edge(B.y*wB,70.,px)*.55); if(!light) seam=max(seam,edge(C.y*wC,34.,px)*.5*sC);
      // Some strips are cut across, at uneven heights, a few of them many times.
      if(!light){ uint q=sPart(c,3)<.5?c:b; float many=sPart(q,4)<.35?3.+floor(sPart(q,5)*4.):sPart(q,4)<.62?9.+floor(sPart(q,5)*12.):1.; if(many>1.5){ vec3 H=panel(v*many,1e4,int(sPart(q,6)*3000.)+200); float tall_=(hi-lo)*.01745329*R0/many, sH=1.-smoothstep(.3,1.,px/tall_); tint+=(sPart(sKey(int(H.x),int(q&4095u),6),0)-.5)*.26*sH; seam=max(seam,edge(H.y*tall_,40.,px)*.55*sH); } }
    }
    if(!boxy){ float bright=(z==0||z>0)?edge(line,420.,px):0.; tint=mix(tint,.50,bright*.80); seam=max(seam*(1.-bright),edge(abs(line-300.),60.,px)*.55); }
    // The hue of the paint goes from panel to panel, colder in the north; and no two lie in one plane, so where the Sun is low some are lit and others not yet.
    hue=mix(vec3(.965,1.,.84),vec3(.955,1.,1.01),clamp(.42+.95*sin(lat)+(sPart(a,9)-.5)*.25+(sPart(b,9)-.5)*.35,0.,1.)); hue=mix(hue,vec3(1.03,1.,.90),.4*step(.90,sPart(b,10))); { float off=smoothstep(3.,60.,px); bend.x+=((sPart(a,8)-.5)*.03+(sPart(b,8)-.5)*.045*sB+(sPart(c,8)-.5)*.06*sC+(sPart(e,8)-.5)*.08*sD)*off; bend.y+=(sPart(b,11)-.5)*.05*off; }
    // Where people live: whole districts of windows.
    { vec2 q=vec2(fract(round_)*46.,deg*.21+(north?0.:40.)); home=smoothstep(.56,.72,haze2(q,77)*.7+haze2(q*2.7,78)*.3)*(bare?.4:1.); }
    float where_=smoothstep(.30,.68,haze2(vec2(fract(round_)*31.,deg*.13+(north?0.:40.)),76)*.65+haze2(vec2(fract(round_)*97.,deg*.4+(north?0.:40.)),75)*.35), bands=smoothstep(.36,.62,haze2(vec2(fract(round_)*5.,deg*.62+(north?0.:40.)),73)), busy=.30*home+(.30+1.25*bands)*(.15+1.35*where_)*(.08+.34*sPart(a,3)*sPart(a,3)+.10*sPart(b,3))*(bare?.3:1.);
    if(!boxy) lamp+=mix(warm,cold,step(.20+.22*home,sPart(c,5)))*((rows(lat,lon,px,0,busy*.9,.5)+rows(lat,lon,px,1,busy*.30,.5))*mix(2.4,.95,smoothstep(60.,300.,px))+(px<45.?(rows(lat,lon,px,0,busy,.2)+rows(lat,lon,px,1,busy*.5,.2))*1.6*(1.-smoothstep(20.,45.,px)):0.));
    // rows of lamps along some of the bright parallels, in stretches
    if(!boxy&&line<700.&&deg>9.&&haze2(vec2(fract(round_)*19.,float(zone_)),79)>.52){ float n=floor(4200.*mid), x=fract(round_)*n, i=floor(x); uint h=sKey(int(i),zone_+60,9); float size=clamp(px*.55,2.5,400.); vec2 k=1.-smoothstep(vec2(size*.55),vec2(size*1.15),abs(vec2((x-i-.5)*120.,line-60.-160.*sPart(h,1)))); lamp+=warm*k.x*k.y*step(sPart(h,0),.5)*(.3+1.2*sPart(h,2)*sPart(h,2)); }
    // the edge of the great trench: a dense line of lamps on both sides
    float w=abs(X.x)-sGap.x; if(!boxy&&w<900.){ float n=3600., x=fract(round_)*n, i=floor(x); uint h=sKey(int(i),north?1:0,9); float size=clamp(px*.55,2.5,400.); vec2 k=1.-smoothstep(vec2(size*.55),vec2(size*1.15),abs(vec2((x-i-.5)*140.,w-120.-500.*sPart(h,1)*sPart(h,1)))); lamp+=warm*k.x*k.y*step(sPart(h,0),.30)*(.2+1.3*sPart(h,2)*sPart(h,2))*mix(1.,.10,smoothstep(40.,110.,px)); }
  }
  if(boxy){ uint g=sMix(uint(vAt.z+.5)%1100u); tint+=((sPart(g,3)-.5)*.56-.38*step(.84,sPart(g,8))+.20*step(sPart(g,8),.14))*(vAt.w>7.5&&vAt.w<20.?.15:1.); }      // every part has its own grey, a few are dark
  // ---- the great trench: dark, crossed by bridges, its walls full of bays and lamps
  if(s>=1&&s<=3){ float n=3600., x=fract(lon*.159154943)*n, i=floor(x), b=vAt.y+sSpan.w*0.; uint h=sKey(int(i),s,11);
    float y=s==1?X.x+sGap.x:vAt.y-sSpan.x, row=s==1?280.:200., j=floor(y/row); uint g=sKey(int(i),s*32+int(j),12); float size=clamp(px*.55,2.,400.); vec2 k=1.-smoothstep(vec2(size*.55),vec2(size*1.15),abs(vec2((x-i-.2-.6*sPart(g,1))*139.6,y-(j+.2+.6*sPart(g,2))*row))); if(!boxy) lamp+=mix(warm,cold,step(.5,sPart(g,3)))*k.x*k.y*step(sPart(g,0),mix(.35,.75,smoothstep(40.,110.,px)*(s==1?1.:0.)))*(.3+1.5*sPart(g,4)*sPart(g,4))*mix(1.,s==1&&abs(X.x)<260.?2.2*step(.40,haze2(vec2(fract(lon*.159154943)*90.,1.),74)):.05,smoothstep(40.,110.,px));      // from afar one broken line
    float m=floor(x/40.), f=(x/40.-m)*40.*139.6; uint q=sKey(int(m),0,13); if(s==1&&!boxy) tint+=.9*edge(abs(f-1500.-2500.*sPart(q,0)),120.+120.*sPart(q,1),px)*step(sPart(q,2),.7);
    tint-=.30; }
  // The opening of a hangar in the floor of the great trench (Deck.h): lit from within, a line of lamps round it; near by DeckLayer.h shows the room itself.
  float bay=0.; if(s==1&&!boxy) for(int i=0;i<3;i++){ vec3 q=vP-sBay[i].xyz; vec2 half_=sDoor[i].xy*vec2(1.,.5); if(length(q)<4000.){ vec2 b=vec2(abs(dot(q,sCut[0].xyz)-half_.y)-half_.y,abs(dot(q,cross(sCut[0].xyz,normalize(P))))-half_.x); float d=max(b.x,b.y); if(sBay[i].w>.5&&d<0.) discard; float in_=1.-smoothstep(-px,px,d); bay=max(bay,in_); lamp+=cold*edge(abs(d-1.2),.35,px)*.8+cold*in_*.55; tint-=.5*edge(abs(d-3.),2.,px); } }
  // The exhaust port: a round hole of two metres in the floor itself, a turned rim that takes the Sun as the floor does, one painted ring round it. Seen from the
  // shaft the hole is left out but for its last pixel, over which DeckLayer.h lays the edge of the room.
  vec4 ringed=vec4(0.); bool nearPort=false; if(s==4){ vec3 q=vP-sBay[3].xyz; if(length(q)<60.){ vec3 u=normalize(P), e1=sCut[1].xyz, e2=normalize(sCut[0].xyz-u*dot(u,sCut[0].xyz)); vec2 b=vec2(dot(q,e1),dot(q,e2)-1.); float r=length(b), e=max(px*.6,.002);
    if(!boxy){ if(sBay[3].w>.5&&r<1.-px) discard; nearPort=r<1.75;
      if(nearPort){ vec3 out_=(e1*b.x+e2*b.y)/max(r,.01); float slope=smoothstep(1.17-e,1.17+e,r)*(1.-smoothstep(1.27-e,1.27+e,r))*.0-(1.-smoothstep(1.10-e,1.10+e,r))*.9+smoothstep(1.24-e,1.24+e,r)*(1.-smoothstep(1.34-e,1.34+e,r))*.9; bend+=vec2(dot(out_,normalize(vTa)),dot(out_,normalize(vTb)))*slope;
        seam=max(seam,(1.-smoothstep(1.-e,1.+e,r))); seam=max(seam,.8*edge(abs(r-1.36),.03,px)); seam=max(seam,.8*edge(abs(r-1.72),.03,px)); tint+=.30*(1.-smoothstep(1.34,1.36,r)); }
      float on=(1.-smoothstep(.055-e,.055+e,abs(r-1.52)))*min(1.,.055/(e*.75)); ringed=vec4(1.,.62,.16,on); } } }
  // ---- plates, seams and small lamps of one square
  uint seed; vec2 p; float size;
  if(boxy){ seed=sMix(uint(vAt.z+.5)*2654435761u); size=sBox.x*.5; p=vAt.xy/size; }
  else { float b=vAt.y+sBand.x, j=floor(b/3200.); int band=int(j+sBand.y+(j<0.?-.5:.5)); vec4 B=sBands[clamp(band-int(sBand.z),0,79)]; float a=vAt.x*B.x+B.y, i=floor(a/3200.), column=mod(i+B.z,B.w);
    seed=sMix(uint(int(column+.5))*73856093u^uint(band+4096)*19349663u^uint(s*8+7)*83492791u); size=3200.; p=vec2(a-i*3200.,b-j*3200.)/size; }
  bool side_=boxy&&mod(floor(vAt.w+.5),2.)>.5, dish_=s==7||s==8, level_=!boxy&&(s==0||s==1||s==4)||boxy&&dot(vN,up)>.7;      // floors and roofs have few lamps, walls many
  // Far off, where no body stands for a plate any more, it still throws its shadow: toward the Sun it is looked up whether the plate is in the way.
  float thrown=0.; vec2 lean=vec2(dot(S,normalize(vTa)),dot(S,normalize(vTb)))/max(dot(S,N0),.12);
  float thin=pl>=4&&pl<=6?1.:0.;
  for(int l=0;l<9;l++){
    float seen=1.-smoothstep(.12,.45,px/size); if(seen<=0.) break; float big=!boxy&&size>300.?(dish_||s==0?0.:.5):1.;
    // Bodies stand there as far as crowd() lays them: relief is painted only past that, and on the sides of blocks, where none stand.
    float reach=size<4.&&size>.5?47.:33., drawn=dish_?1.:side_?.55:smoothstep(.55,.95,dist/(size*reach)); if(nearPort) drawn=0.;
    vec2 c=floor(p), q=p-c; uint h=sMix(seed+uint(int(c.x))*2654435761u+uint(int(c.y))*40503u);
    if(big>0.){
    // One plate in the square, its edges on eighths of it.
    vec2 lo=floor(vec2(sPart(h,0),sPart(h,1))*4.)*.125, hi=1.-floor(vec2(sPart(h,2),sPart(h,3))*4.)*.125; vec2 e=min(q-lo,hi-q)*size; float m=min(e.x,e.y), soft=max(px*.75,size*.002), in_=smoothstep(-soft,soft,m), rise=sPart(h,4)-.35, calm=dish_?.35:1.;
    if(!dish_&&s!=9&&rise>0.&&size>px*5.&&drawn>0.){ vec2 to=lean*size*(.02+.22*rise*rise); to*=min(1.,size*.7/max(length(to),1e-3)); vec2 w=min((q-lo)*size+to,(hi-q)*size-to); thrown=max(thrown,smoothstep(-soft,soft,min(w.x,w.y))*(1.-in_)*drawn*(side_?.6:1.)*(1.-smoothstep(.10,.2,px/size))); }
    tint+=((sPart(h,5)-.5)*in_*.44+(sPart(h,6)-.5)*.14)*seen*big*calm*mix(side_?.12:s==0&&size>100.?.34:size>40.?.16:.03,size<13.?.32:size<60.?.6:1.,drawn);
    float ridge=max(size*.010,px*1.2), on=(1.-smoothstep(ridge*.5,ridge,abs(m)))*min(size*.010/px,1.)*seen*big*calm*drawn; vec2 way=e.x<e.y?vec2(q.x-lo.x<hi.x-q.x?-1.:1.,0.):vec2(0.,q.y-lo.y<hi.y-q.y?-1.:1.); bend+=way*on*sign(rise)*(s==0&&!boxy?mix(.8,.12,smoothstep(3.,16.,px)):s==2||s==3?.45:.8);
    if(size<60.){ vec2 g=min(q,1.-q)*size; seam=max(seam,edge(min(g.x,g.y),size*.008,px)*seen*.5*calm*drawn); }
    if(!dish_&&size<900.&&sPart(h,7)>(thin>0.?.985:level_?.975:s==0?.88-.48*home*step(size,60.):.90)){ vec2 at=vec2(.2)+.6*vec2(sPart(h,8),sPart(h,9)), half_=size>9.?vec2(min(size*.004,1.6),min(size*.002,.8)):vec2(.12,.05)*min(size,3.); if(sPart(h,10)>.5) half_=half_.yx; float row=sPart(h,11)>.6?3.:0.;
      vec2 z=(q-at)*size, step_=half_*5.; if(row>0.) { if(half_.x>half_.y) z.x-=clamp(round(z.x/step_.x),-row,row)*step_.x; else z.y-=clamp(round(z.y/step_.y),-row,row)*step_.y; }
      vec2 r=max(half_,vec2(px*.55)), k=1.-smoothstep(r,r+px*.6,abs(z)); vec3 tone=mix(warm,cold,step(.7,sPart(h,12))); float near1=1.-smoothstep(.04,.16,px/min(half_.x,half_.y)); vec2 u=z/half_; float w=half_.x>half_.y?u.x:u.y, pane=abs(fract(w*2.)-.5), rim=max(abs(u.x),abs(u.y)); float glass=mix(1.,(1.-.88*smoothstep(.40,.46,pane))*(1.-.80*smoothstep(.80,.88,rim))*(.55+.35*sPart(h,13+int(floor(w*2.+2.)))+.25*(half_.x>half_.y?u.y:u.x)*.5),near1);
      lamp+=tone*(k.x*k.y*seen*.45*glass*(.10+.90*min(sqrt(half_.x*half_.y)/(px*.55),1.)));
      float reach=size*.2, far=dot(z,z), core=max(half_.x,half_.y)*1.6; core*=core; pool+=tone*(.10*seen*core/(core+far)*pow(max(1.-far/(reach*reach),0.),3.)); }
    }
    seed=h; p=q*4.; size*=.25; }
  // ---- near by: clean paint. One part shines more than another; a little dust, no stains.
  float sheen=.10, sharp=20.;
  if(!dish_&&px<4.){ float near_=1.-smoothstep(1.5,4.,px), kind=sPart(sMix(boxy?uint(vAt.z+.5)%1100u:seed),9); vec2 q=boxy?vAt.xy:vec2(vAt.x*sBands[clamp(int(sBand.y-sBand.z),0,79)].x+sBands[clamp(int(sBand.y-sBand.z),0,79)].y,vAt.y+sBand.x-floor(sBand.x/3200.)*3200.);
    // The side of a block carries what no body stands for: vents, ribs, pipes, hatches, in three sizes.
    if(side_) for(int l=0;l<3;l++){ float k=l==0?20.:l==1?6.:1.8; if(px>k*.06) continue; vec4 f=fixture(q+float(l)*k*.31,vec2(k,k*.6),px,int(vAt.z+.5)*3+l*20+101); bend+=f.xy*.8; tint+=f.w*.7; seam=max(seam,f.z*.55); }
    tint+=worn(q*.8,px*.8,s*7+9)*.10*near_; sheen=mix(.10,mix(.12,.45,kind*kind),near_); sharp=mix(20.,mix(14.,60.,kind),near_); }
)"
R"(  // ---- the dish: a flat ring, a groove, long sectors to the plate in the middle and the mouth of the beam in it
  float mouth=0., th=0., ring=0.; vec3 K=sCut[2].xyz; float edge_=1.5707963-asin(clamp(sGap.z/R0,-1.,1.));
  if(s==9) th=acos(clamp(X.z/length(P),-1.,1.));
  if(s==8){ th=acos(clamp(X.z/length(P),-1.,1.)); float t=th/edge_, r=th*R0, across=length(P-K*X.z)+1e-3; vec3 u0=normalize(sCut[1].xyz-K*dot(sCut[1].xyz,K)), v0=cross(K,u0); float turn=atan(dot(P,v0),dot(P,u0)); ring=step(.88,t);
    float g=0., n=t>.88?36.:20.; vec3 A=panel(turn*.159154943*n+n,n,t>.88?401:400), B=panel(turn*.159154943*72.+72.,72.,t>.88?403:402); uint a=sKey(int(A.x),int(ring),14), b=sKey(int(B.x),int(ring),15); float w=6.2831853*r;
    tint+=(ring>0.?.42:.16)+(sPart(a,0)-.5)*(ring>0.?.10:.16); if(t>.235){ g=edge(A.y*w/n,40.,px)*.28; { vec3 C=panel(turn*.159154943*300.+300.,300.,404); tint+=((sPart(b,4)-.5)*.10+(sPart(sKey(int(C.x),int(ring)+int(t*4.),16),0)-.5)*.10)*(1.-smoothstep(60.,240.,px)); } float from_=.24+.5*sPart(b,1), to=from_+.05+.22*sPart(b,2); if(ring<1.&&sPart(b,0)<.5) g=max(g,edge(B.y*w/72.,30.,px)*step(from_,t)*step(t,to)*.22); if(ring<1.&&sPart(b,3)<.12) tint-=.12*step(from_,t)*step(t,to); }
    float R1=edge_*R0; g=max(g,edge(abs(r-.872*R1),260.,px)*.95); g=max(g,edge(abs(r-.52*R1),40.,px)*.22); g=max(g,edge(abs(r-.243*R1),60.,px)*.5); g=max(g,edge(abs(r-.15*R1),45.,px)*.3); g=max(g,edge(abs(r-.985*R1),50.,px)*.3); seam=max(seam,g); mouth=1.-smoothstep(330.-px,330.+px,r); g=smoothstep(900.+px,900.-px,r)-mouth; tint-=g*.25;
    // the slope of its form, finer than the sheet is cut
    float s1=1.; seam=max(seam,edge(abs(t-.88)*edge_*R0,170.,px)*.9); vec3 out_=normalize(P-K*X.z), al=normalize(out_*cos(th)-K*sin(th)); float slope=0.; { float a1=edge_, u=t/.88, c0=cos(th); float plane=R0*cos(a1)*sin(th)/(c0*c0), dd=t>.88?0.:t<.235?-.10*t/(.235*.235):1.94*u/.88; slope=(plane+sSlope.w*dd/a1)/R0; } if(s1>0.) N0=normalize(normalize(P)-al*slope); }
  vec3 N=normalize(N0+(normalize(vTa)*bend.x+normalize(vTb)*bend.y)*(dish_?.4:1.));
  // The sun: the ball itself, the walls of the trenches and the edge of the dish count as forms, blocks throw theirs into the maps.
  float R=R0, r=length(P), hang=sqrt(max(2.*(r-R)/R,0.)), sun=smoothstep(-.004,.004+(s==0?.05*smoothstep(3.,60.,px):0.),dot(up,S)+hang);
  if(pl>=1&&pl<=6){ int k=pl>=4?1:0; vec3 K=sCut[k].xyz, side=P-K*dot(P,K); float rho=length(side), W=k==0?sGap.x:sGap.y, depth=sqrt(R*R-W*W)-rho, sr=dot(S,side/rho), sk=dot(S,K), x=dot(P,K); depth=max(depth,0.); float t=depth/max(sr,1e-4), miss=W-abs(x+sk*t); if(abs(x)<W+.5) sun*=sr<=0.?1.-smoothstep(0.,.5,depth):smoothstep(-.004*t-.05,.004*t+.05,miss); }
  if(pl>=7){ // out over the plane of the ring: inside the groove, or into its edge
    float e=dot(S,K), z0=sGap.z-sLine.w, t=(z0-X.z)/max(e,1e-4); vec3 Q=P+S*t; float in_=sin(edge_*.88)/sin(edge_)*sqrt(R*R-sGap.z*sGap.z), rq=length(Q-K*dot(Q,K)), soft=max(px,40.); sun=smoothstep(0.,.02,e); if(ring<1.) sun*=1.-smoothstep(in_-soft,in_+soft,rq);
    float zp=z0-sSlope.w*(.97*.928687-.02), tp=(zp-X.z)/max(e,1e-4); vec3 M=P+S*tp; if(tp>0.&&th>edge_*.24) sun*=smoothstep(edge_*.235*R0-soft,edge_*.235*R0+soft,length(M-K*dot(M,K))); }
  sun*=1.-.94*thrown;
  float ns=dot(N,S); if(ns>0.&&sun>0.&&(s<7||s==9)) sun*=sunMaps(vP/sT.w,normalize(vN),1.);
  float a=clamp(.36*(1.+tint),.05,.75)*(1.-.72*seam)*(pl>=1&&pl<=3?.70:pl>=4&&pl<=6?.72:pl==0?mix(.80,.95,smoothstep(20.,250.,px)):.95); vec3 base=a*(kind_==3?mix(1.,.16,smoothstep(3.,14.,Xe)):1.)*vec3(.915,1.,1.085)*hue; base=mix(base,ringed.rgb*.62,ringed.w); lamp+=ringed.rgb*ringed.w*.9; vec3 E=aSun.rgb;
  vec3 H=normalize(V+S); float sh=pow(max(dot(N,H),0.),sharp)*(sharp+8.)*.0119*sheen*rough; vec3 L=(base*.3183*max(ns,0.)+sh*max(ns,0.))*E*sun+base*vec3(.45,.68,1.)*E*.0042*smoothstep(90.,400.,px);      // from afar the night side is a little blue, as on the film's pictures; near by it is black
  // No air and no sky: what the Sun does not reach is black, but for the lamps and what they light round themselves.
  // Metal gives back what it faces: in a trench the other wall, where the Sun stands on it. The only light in the shade but the lamps.
  if(pl>=1&&pl<=6){ int k=pl>=4?1:0; vec3 K=sCut[k].xyz, R1=reflect(d,normalize(mix(vN,N,.6))); float W=k==0?sGap.x:sGap.y, x=dot(P,K), rk=dot(R1,K), g=rk<0.?-1.:1., tt=(W-x*g)/max(abs(rk),.02); vec3 Q=P+R1*tt, side=Q-K*dot(Q,K); float rho=length(side), depth=sqrt(R*R-W*W)-rho, face=dot(S,K)*-g, sr=dot(S,side/rho);
    float D=k==0?W*1.43:sGap.w, own_=sqrt(R*R-W*W)-length(P-K*x), low=0.;
    if(depth>D&&sr>0.){ low=1.; tt*=clamp((D-own_)/max(depth-own_,1e-3),0.,1.); Q=P+R1*tt; side=Q-K*dot(Q,K); depth=D; face=sr; }
    if(depth>0.&&face>0.&&sr>0.){ float over=depth/max(sr,1e-3)*abs(dot(S,K)), lit=low>.5?1.-smoothstep(W*.85,W,abs(dot(Q,K)+dot(S,K)/max(sr,1e-3)*D)):1.-smoothstep(W*1.8,W*2.,over); vec2 q=vec2(atan(dot(Q,sT.xyz),dot(Q,sR.xyz))*R,depth); float n=W<200.?.09:.012, tone=.35+.9*haze2(q*vec2(n,n*2.),301)*haze2(q*n*5.,302)*1.6; float f=.05+sheen*.35+.7*pow(1.-nv,4.); L+=E*.3183*.36*tone*face*lit*f*(1.-.7*seam)*vec3(.955,1.,1.045); } }
  if(kind_==0) L+=base*.3183*E*.16*sun*(.6+.4*dot(N,sCut[2].xyz));      // the bowl round them throws the light back
  // Two floods at the main port light the end of the narrow trench.
  if(thin>0.&&Xe>-170.) for(int i=0;i<2;i++){ vec3 q=sDoor[3].xyz+sCut[1].xyz*(i==0?-26.:26.)+up*60.+sEnd.xyz*20.4-vP; float dd=dot(q,q), l=sqrt(dd); L+=base*vec3(.92,1.,1.04)*dot(E,vec3(.3333))*(.05*2500./(dd+40.)*max(dot(N,q/l),0.)*pow(max(1.-dd/28900.,0.),2.)); if(l<2.2) lamp+=cold*3.; }
  L+=mix(base,vec3(.30,.33,.36)*(1.-.5*seam),.75)*pool*dot(E,vec3(.3333)); L+=base*torchLight(vP,N);
  L+=lamp*dot(E,vec3(.3333))*(.006+(thin>0.?.20:.085)*(1.-sun*step(0.,ns)));
  if(any(equal(floatBitsToUint(L)&uvec3(0x7f800000u),uvec3(0x7f800000u)))) L=vec3(0.);
  L*=1.-.93*mouth; o=vec4(rtsEncodeScene(L),1.); }
)";
};

} // namespace genesis::world

#pragma once
// Small things that go round a planet by the thousand, a point each: the satellites and the debris of the Earth, the moons of the
// giants that have no body of their own. Every point stands where its orbit has it at the date of the frame.
//
//   swarm->put(dev, body, rows, count, epoch, j2);      // eight floats a thing, see Row; several lists may belong to one body
//   swarm->show(kinds);                                 // bits of the kinds that are drawn, all by default
//   swarm->pick(frame, x, y, pixels)                    // the nearest one to a place of the picture, for its name
//
// Elements count from the equator of the body, x towards the equinox of the date for the Earth, towards Space::still().z elsewhere.
// Places come from mean elements with the turn of a flattened planet (J2): a few kilometres on the day of the elements, more later.
#include "Layer.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace genesis::world {

class Swarm final : public Layer {
public:
    int every=1;                        // of a large list a phone draws only one point in so many
    struct Row { float a, e, incline, node, periapsis, anomaly, motion, kind; };    // radii of the body; radians; radians a day; the kind and .99 of its brightness 0..1
    struct Found { int list=-1, index=-1; double altitudeKm=0, periodMin=0, inclineDeg=0; float x=0, y=0; int kind=0; };
    static constexpr int kKinds=10;     // active, starlink, navigation, geostationary, retired, rocket, debris; moons: inner, prograde, retrograde

    /// still: a direction in the turning axes of a body, given in its equator that does not turn (x, y, z of the elements).
    explicit Swarm(std::function<Vec(int,double,Vec)> still) : still_(std::move(still)) {}
    const char* name() const override { return "swarm"; }
    bool init(gfx::Device& dev) override {
        if (!dev.supports(gfx::PixelFormat::RGBA32F)) return false;
        const std::string v=std::string(kPlaceGlsl)+kVertex;
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=kFragment; s.textureSlots=1; s.uniformSlots=1; s.label="swarm"; shader_=dev.createShader(s); if (!shader_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="swarm"; pipe_=dev.createPipeline(p);
        return pipe_.valid();
    }
    /// The number of the list, for pick(); -1: broken.
    int put(gfx::Device& dev, int body, const float* rows, int count, double epoch, double j2) {
        if (count<=0 || !pipe_.valid()) return -1;
        const int lines=(count+kWide/2-1)/(kWide/2); List l; l.body=body; l.epoch=epoch; l.j2=j2; l.rows.resize(std::size_t(count)); std::memcpy(l.rows.data(),rows,std::size_t(count)*sizeof(Row));
        std::vector<Row> all(std::size_t(lines)*kWide/2); std::copy(l.rows.begin(),l.rows.end(),all.begin());
        gfx::TextureDesc t; t.width=kWide; t.height=lines; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="swarm orbits"; t.data=all.data(); l.sheet=dev.createTexture(t);
        if (!l.sheet.valid()) return -1;
        for (const auto& r:l.rows) l.reach=std::max(l.reach,double(r.a*(1+r.e)));
        lists_.push_back(std::move(l)); return int(lists_.size())-1;
    }
    /// One of them has become a body of the scene: its point goes. The texture is made anew, for this is seldom.
    void drop(gfx::Device& dev, int list, int index) {
        if (list<0 || std::size_t(list)>=lists_.size() || index<0 || std::size_t(index)>=lists_[std::size_t(list)].rows.size()) return;
        List& l=lists_[std::size_t(list)]; Row& r=l.rows[std::size_t(index)]; r.a=.01f; r.e=0;      // to the middle of the planet, under its ground
        std::vector<Row> all(std::size_t((l.rows.size()+kWide/2-1)/(kWide/2))*kWide/2); std::copy(l.rows.begin(),l.rows.end(),all.begin());
        gfx::TextureDesc t; t.width=kWide; t.height=int(all.size()/(kWide/2)); t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="swarm orbits"; t.data=all.data();
        const auto fresh=dev.createTexture(t); if (!fresh.valid()) return; dev.destroyTexture(l.sheet); l.sheet=fresh;
    }
    void show(unsigned kinds) { kinds_=kinds; }

    void blend(gfx::Device& dev, const Frame& f) override {
        const double strength=seen(f); if (strength<=0) return;
        bool begun=false;
        for (const auto& l:lists_) if (l.body==f.body) {
            struct { float clip[16]; float turn[3][4]; float eye[4], more[4], days[4], tint[kKinds][4]; } u{};
            const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,sizeof u.clip);
            for (int i=0;i<3;++i) { const Vec r=still_(f.body,f.julianDay,f.turn[i]); u.turn[i][0]=float(r.x); u.turn[i][1]=float(r.y); u.turn[i][2]=float(r.z); }
            const Vec e=still_(f.body,f.julianDay,f.eye); u.eye[0]=float(e.x/f.radius); u.eye[1]=float(e.y/f.radius); u.eye[2]=float(e.z/f.radius); u.eye[3]=float(f.radius/f.unit);
            u.more[0]=float(f.width)/float(f.height); u.more[1]=2.f/float(f.height)*std::max(1.f,float(f.height)/1000.f); u.more[2]=float(strength*std::clamp(f.height/900.,.4,1.));
            const std::size_t step=l.rows.size()>5000 ? std::size_t(every) : 1; u.more[3]=float(step); u.days[0]=float(f.julianDay-l.epoch); u.days[1]=float(l.j2);
            for (int k=0;k<kKinds;++k) for (int c=0;c<4;++c) u.tint[k][c]=c==3 && !(kinds_>>k&1) ? 0 : kTint[k][c];
            if (!begun) { dev.setPipeline(pipe_); begun=true; }
            dev.setUniforms(0,&u,sizeof u); dev.setTexture(0,l.sheet); dev.draw(std::uint32_t(l.rows.size()/step*3));
        }
    }
    /// x, y and `far`: shares of the picture, of its height for far.
    Found pick(const Frame& f, double x, double y, double far) const {
        Found best; if (seen(f)<=0) return best;
        const auto view=f.camera.view(); const double th=std::tan(f.camera.fovY*.5), asp=double(f.width)/f.height;
        Vec row[3]; for (int i=0;i<3;++i) row[i]=still_(f.body,f.julianDay,f.turn[i]); const Vec eye=still_(f.body,f.julianDay,f.eye)*(1/f.radius);
        for (std::size_t n=0;n<lists_.size();++n) if (const List& l=lists_[n];l.body==f.body) for (std::size_t i=0;i<l.rows.size();i+=l.rows.size()>5000 ? std::size_t(every) : 1) {
            const Row& r=l.rows[i]; if (r.a<.5f || !(kinds_>>int(r.kind)&1)) continue;
            const Vec at=place(r,f.julianDay-l.epoch,l.j2), d=at-eye;
            const auto c=view.transformPoint({float(planet::dot(row[0],d)),float(planet::dot(row[1],d)),float(planet::dot(row[2],d))}); if (c.z>=0) continue;
            const double px=.5+.5*(c.x/(-c.z*th*asp)+f.camera.lensShift.x), py=.5-.5*(c.y/(-c.z*th)+f.camera.lensShift.y), way=std::hypot((px-x)*asp,py-y); if (way>=far) continue;
            const double t=std::clamp(-planet::dot(eye,d)/planet::dot(d,d),0.,1.); if (planet::length(eye+d*t)<.999 && t>0 && t<1) continue;      // behind the planet
            far=way; best={int(n),int(i),(planet::length(at)-1)*f.radius/1000,2*planet::kPi/r.motion*1440,r.incline*180/planet::kPi,float(px),float(py),int(r.kind)};
        }
        return best;
    }
    /// Radii of the body.
    static Vec place(const Row& r, double days, double j2) {
        const double e=r.e, p=1-e*e, ci=std::cos(double(r.incline)), k=1.5*j2/(double(r.a)*r.a*p*p)*r.motion, N=r.node-k*ci*days, w=r.periapsis+k*(2-2.5*(1-ci*ci))*days;
        const double M=std::remainder(r.anomaly+r.motion*days,2*planet::kPi); double E=e<.8 ? M+e*std::sin(M) : std::copysign(3.,M); for (int i=0;i<8;++i) E-=(E-e*std::sin(E)-M)/(1-e*std::cos(E));
        const double X=r.a*(std::cos(E)-e), Y=r.a*std::sqrt(p)*std::sin(E), P=X*std::cos(w)-Y*std::sin(w), Q=X*std::sin(w)+Y*std::cos(w);
        return {P*std::cos(N)-Q*ci*std::sin(N),P*std::sin(N)+Q*ci*std::cos(N),Q*std::sin(double(r.incline))};
    }
    void shutdown(gfx::Device& dev) override { for (auto& l:lists_) dev.destroyTexture(l.sheet); lists_.clear(); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); }
private:
    struct List { int body=0; double epoch=0, j2=0, reach=0; gfx::TextureHandle sheet; std::vector<Row> rows; };
    static constexpr int kWide=1024;    // texels: two a thing
    static constexpr float kTint[kKinds][4]={{1,.93f,.70f,1},{.45f,.75f,1,.55f},{.55f,1,.70f,1},{1,.62f,.36f,.9f},{.72f,.72f,.80f,.5f},{.80f,.48f,.42f,.45f},{.62f,.42f,.42f,.32f},{.68f,.78f,.95f,.8f},{.50f,.75f,.85f,.7f},{.95f,.55f,.42f,.7f}};
    std::function<Vec(int,double,Vec)> still_;
    std::vector<List> lists_; unsigned kinds_=~0u;
    gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_;

    /// They belong to the view from outside: not from the ground, and not when the whole swarm is a few pixels.
    double seen(const Frame& f) const {
        double reach=0; for (const auto& l:lists_) if (l.body==f.body) reach=std::max(reach,l.reach);
        if (reach<=0) return 0;
        const auto s=[](double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); };
        return s(.06,.36,f.altitude/f.radius)*s(3,14,f.pixels*std::min(reach,40.)*.5)*(1-.6*s(20,90,f.altitude/f.radius));
    }

    static constexpr const char* kVertex=R"(
layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3]; vec4 uEye; vec4 uMore; vec4 uDays; vec4 uTint[10]; };
uniform highp sampler2D tex0; out vec2 vQ; out vec4 vC;
void main(){ int n=gl_VertexID/3*int(uMore.w), k=gl_VertexID%3; ivec2 at=ivec2((n&511)*2,n>>9); vec4 a=texelFetch(tex0,at,0), b=texelFetch(tex0,at+ivec2(1,0),0); vec4 tint=uTint[int(b.w)]; float big=fract(b.w)/.99;
  float A=a.x, e=a.y, p=1.-e*e, T=uDays.x, ci=cos(a.z), j=1.5*uDays.y/(A*A*p*p)*b.z, N=a.w-j*ci*T, w=b.x+j*(2.-2.5*(1.-ci*ci))*T;
  // Whole days and the rest apart: a float loses the turns of a month.
  float D=floor(T), M=mod(b.y+mod(mod(b.z,6.2831853)*D,6.2831853)+b.z*(T-D)+3.1415927,6.2831853)-3.1415927, E=e<.8?M+e*sin(M):(M<0.?-3.:3.); for(int i=0;i<6;i++) E-=(E-e*sin(E)-M)/(1.-e*cos(E));
  float x=A*(cos(E)-e), y=A*sqrt(p)*sin(E), P=x*cos(w)-y*sin(w), Q=x*sin(w)+y*cos(w); vec3 d=vec3(P*cos(N)-Q*ci*sin(N),P*sin(N)+Q*ci*cos(N),Q*sin(a.z))-uEye.xyz;
  vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; vec4 c=uClip*vec4(place(s),1.); if(tint.a<=0.) c=vec4(0.,0.,-2.,1.);
  vec2 q=vec2(k==1?3.46:k==2?-3.46:0.,k==0?4.:-2.)*.5; float size=.8+.55*big, by=dot(uEye.xyz,normalize(d)), over=mix(.3,1.,smoothstep(.95,1.04,sqrt(max(dot(uEye.xyz,uEye.xyz)-by*by,0.))));       // pale before the planet, or it would hide under them
  gl_Position=vec4(c.xy+q*size*uMore.y*vec2(1./uMore.x,1.)*c.w,c.zw); vQ=q; vC=vec4(tint.rgb,tint.a*(.45+.55*big)*uMore.z*over); }
)";
    static constexpr const char* kFragment="in vec2 vQ; in vec4 vC; layout(location=0) out vec4 o; void main(){ float k=(1.-smoothstep(.35,1.,length(vQ)))*vC.a; if(k<=0.) discard; o=vec4(rtsEncodeScene(vC.rgb*k*.8),k*.6); }\n";
};

} // namespace genesis::world

#pragma once
// The light between the houses of a town: how much of the sky a wall or a pavement sees, the light that comes back from the walls
// and the street, and the lamps on the walls at night. Nothing is baked. The sky comes from a map of heights of the houses around
// the eye, drawn from above; the light from surface to surface is the engine's own GI, a lattice of probes traced on the processor.
#include "Light.h"
#include "Layer.h"
#include "../planet/Town.h"
#include <chrono>
#include <map>

namespace genesis::world {

class TownLight {
public:
    static constexpr int kHeights=4, kProbes=5, kLamps=16;      // texture slots of the houses; the ground sheet has its own
    bool on=true;                       // before init(). Off: a phone, the shaders fall back to what a mean street gets
    bool shown=true;                    // the same at any time, to see and to measure what it does

    bool init(gfx::Device& dev) {
        gfx::TextureDesc d; d.width=d.height=on ? kSide : 4; d.format=gfx::PixelFormat::Depth; d.filter=gfx::Filter::Nearest; d.renderTarget=true; d.label="town heights"; heights_=dev.createTexture(d);
        gfx::TextureDesc p; p.width=2*kWide; p.height=kTall*kWide; p.format=gfx::PixelFormat::RGBA32F; p.filter=gfx::Filter::Nearest; p.label="town bounce"; probes_=dev.createTexture(p);
        goal_.assign(kCount,{}); now_=goal_; sheet_.assign(std::size_t(kCount)*2,{});
        return heights_.valid() && probes_.valid();
    }
    void shutdown(gfx::Device& dev) { drop(dev,heights_); drop(dev,probes_); squares_.clear(); scene_.reset(); }

    /// A square of houses has come (town::Mesh of detail 0): its large faces are kept for the rays. centre: metres from the body's.
    void take(std::int64_t key, Vec centre, const town::Vertex* points, std::size_t count, const std::uint32_t* index, std::size_t n) {
        if (!on) return;
        Square s; s.centre=centre; const Vec up=planet::normalize(centre);
        for (std::size_t i=0;i+2<n;i+=3) {
            const auto &a=points[index[i]], &b=points[index[i+1]], &c=points[index[i+2]]; const int kind=a.normal[3]&15; if (kind>2 && kind!=7) continue;
            const float3 p{a.at[0],a.at[1],a.at[2]}, q{b.at[0],b.at[1],b.at[2]}, r{c.at[0],c.at[1],c.at[2]}; const auto o=aiverse::render::cross(q-p,r-p); if (aiverse::render::dot(o,o)<9) continue;       // 1.5 m2
            const float glass=kind==0 ? .8f : 1.f; const auto col=[&](int k) { const float v=a.tint[k]/255.f; return std::uint8_t(std::lround(std::min(v*v*glass,1.f)*255)); };
            s.faces.push_back({p,q,r,{col(0),col(1),col(2)}});
        }
        // The ground is where the walls stand: heights on a coarse net, gaps filled from their neighbours.
        const Vec x=planet::normalize(planet::cross({0,1,0},up)), z=planet::cross(x,up); constexpr int N=24; const double cell=2*kReach/N; std::vector<double> h(N*N,0), w(N*N,0);
        for (std::size_t i=0;i<count;++i) { const Vec p{points[i].at[0],points[i].at[1],points[i].at[2]}; const int u=int(std::floor((planet::dot(p,x)+kReach)/cell)), v=int(std::floor((planet::dot(p,z)+kReach)/cell)); if (u<0 || v<0 || u>=N || v>=N) continue;
            const auto k=std::size_t(v*N+u); h[k]+=planet::dot(p,up)-(points[i].form[0]+points[i].form[1]*256)*.1; w[k]+=1; }
        for (std::size_t k=0;k<h.size();++k) if (w[k]>0) { h[k]/=w[k]; w[k]=1; }
        for (int turn=0;turn<4;++turn) { auto h2=h; auto w2=w; for (int v=0;v<N;++v) for (int u=0;u<N;++u) if (w[std::size_t(v*N+u)]==0) { double a=0, b=0; for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) if (u+i>=0 && v+j>=0 && u+i<N && v+j<N) { const auto k=std::size_t((v+j)*N+u+i); a+=h[k]*w[k]; b+=w[k]; } if (b>0) { h2[std::size_t(v*N+u)]=a/b; w2[std::size_t(v*N+u)]=1; } } h=h2; w=w2; }
        const auto at=[&](int u, int v) { const Vec p=x*((u+.5)*cell-kReach)+z*((v+.5)*cell-kReach)+up*h[std::size_t(v*N+u)]; return float3{float(p.x),float(p.y),float(p.z)}; };
        for (int v=0;v+1<N;++v) for (int u=0;u+1<N;++u) if (w[std::size_t(v*N+u)]>0 && w[std::size_t(v*N+u+1)]>0 && w[std::size_t(v*N+N+u)]>0 && w[std::size_t(v*N+N+u+1)]>0) {
            const Face f{at(u,v),at(u+1,v),at(u+1,v+1),{40,38,35}}, g{at(u,v),at(u+1,v+1),at(u,v+1),{40,38,35}}; s.faces.push_back(f); s.faces.push_back(g); }
        squares_[key]=std::move(s); dirty_=true;
    }
    void lamps(std::int64_t key, const std::vector<town::Stand>& stands) {
        const auto i=squares_.find(key); if (i==squares_.end()) return; auto& s=i->second;
        for (const auto& t:stands) if (t.kind==town::Lamp || t.kind==town::Lantern) { const Vec up=planet::normalize(s.centre); s.lamps.push_back(s.centre+Vec{t.at[0],t.at[1],t.at[2]}+up*(t.kind==town::Lamp ? 7.2 : 4.0)); }
    }
    void forget(std::int64_t key) { if (squares_.erase(key)) { if (told_.erase(key)) { all_.remove(std::uint64_t(key)+1); fresh_=true; } } }

    /// Every frame, before anything is drawn. night: 0 by day. lit: brightness of the lamps for the camera of the moment.
    void follow(gfx::Device& dev, const Frame& f, const CloudAir::Block& air, double night, double lit, bool instant) {
        near_=on && shown && f.altitude<900 && !squares_.empty(); u_.map.w=0; u_.grid.w=0; u_.size.w=0; if (!near_) { mapped_=false; return; }
        const Vec eye=f.eye;
        if (!home_ || planet::length(eye-origin_)>3000) {
            origin_=eye; y_=planet::normalize(eye); x_=planet::normalize(std::fabs(y_.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},y_)); z_=planet::cross(x_,y_);
            all_={}; told_.clear(); home_=true; at_[0]=INT32_MIN; mapped_=false; dirty_=true; now_.assign(kCount,{}); goal_=now_;
        }
        const Vec e=local(eye); const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        u_.x=axis(x_,e.x); u_.y=axis(y_,e.y); u_.z=axis(z_,e.z); u_.more={float(++frame_%64),float(night),0,0};
        // ---- the lattice: the middle a little ahead of the eye
        const auto look=f.camera.view(); const double ax=-(look.at(2,0)*u_.x.x+look.at(2,1)*u_.x.y+look.at(2,2)*u_.x.z), az=-(look.at(2,0)*u_.z.x+look.at(2,1)*u_.z.y+look.at(2,2)*u_.z.z);
        const double floor_=e.y-std::max(f.altitude,0.), ahead=kWide*kCell*.28;
        const int want[3]={int(std::lround((e.x+ax*ahead)/kCell))-kWide/2,int(std::floor((floor_-2)/kCell)),int(std::lround((e.z+az*ahead)/kCell))-kWide/2};
        const auto began=std::chrono::steady_clock::now(); const double budget=instant ? 1e9 : 1.6; const auto left=[&] { return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count()<budget; };
        if (dirty_) {       // one square a frame: its tree of boxes is built once
            dirty_=false; for (auto& [k,s]:squares_) { if (told_.count(k)) continue; if (planet::length(s.centre-eye)>600) continue; if (!left()) { dirty_=true; break; } tell(k,s); fresh_=true; if (!instant) { dirty_=true; break; } } }
        else if (frame_%64==0) for (auto& [k,s]:squares_) dirty_|=!told_.count(k) && planet::length(s.centre-eye)<=600;
        const bool far=at_[0]==INT32_MIN || std::max({std::abs(want[0]-at_[0]),std::abs(want[1]-at_[1]),std::abs(want[2]-at_[2])})>1;
        if (!told_.empty() && (far || (fresh_ && !dirty_))) {
            if (far) move(want); fresh_=false;
            scene_=std::make_shared<const aiverse::render::GiChunkedGeometrySnapshot>(all_.publish());
            cpu_.configure({float(at_[0]*kCell),float(at_[1]*kCell),float(at_[2]*kCell)},float(kCell),kWide,kTall,kWide,32,110);
            cpu_.setTraceGeometry(scene_->traceView(),++revision_); sky_={}; shone_.clear(); traced_=true;
            for (int i=0;i<kCount;++i) { const float3 p{float((at_[0]+i%kWide+.5)*kCell),float((at_[1]+i/kWide%kTall+.5)*kCell),float((at_[2]+i/(kWide*kTall)+.5)*kCell)}; float3 n, a; valid_[std::size_t(i)]=scene_->traceView().distance(p,{0,1,0},110,&n,&a)>=110; }
        }
        if (traced_) {
            const double mu=f.sun.y; const auto day=day_.at(air,true,f.sunColor,mu); const float3 to{float(u_.x.x*f.sun.x+u_.x.y*f.sun.y+u_.x.z*f.sun.z),float(u_.y.x*f.sun.x+u_.y.y*f.sun.y+u_.y.z*f.sun.z),float(u_.z.x*f.sun.x+u_.z.y*f.sun.y+u_.z.z*f.sun.z)};
            aiverse::render::GiEnvironmentLight v; v.sunDirection=aiverse::render::normalize(to); v.sunColor=day.sun; v.sunIntensity=mu>.0 ? 1.f : 0.f; v.skyColor=day.sky; v.skyIntensity=1;
            const auto differs=[](float3 a, float3 b) { const auto d=a-b; return aiverse::render::dot(d,d)>1e-3f*std::max(aiverse::render::dot(a,a),1e-6f); };
            const bool idle=!cpu_.scheduler().pending();
            if (sky_.skyIntensity==0 || ((idle || instant) && (aiverse::render::dot(v.sunDirection,sky_.sunDirection)<.9995f || differs(v.sunColor,sky_.sunColor) || differs(v.skyColor,sky_.skyColor)))) { cpu_.setEnvironment(v); sky_=v; }
            streetLamps(eye,e,night,lit,idle || instant);
            while (cpu_.scheduler().pending()) {
                done_.clear(); cpu_.update(24,{float(e.x),float(floor_+3),float(e.z)},&done_); if (done_.empty()) break;
                for (auto i:done_) { const auto& c=cpu_.coefficient(i).irradiance; auto& g=goal_[i]; g.colour={c[0].x,c[1].x,c[2].x,valid_[i] ? 1.f : 0.f}; const auto lum=[](float a, float b, float d) { return .2126f*a+.7152f*b+.0722f*d; }; const float k=1/std::max(lum(c[0].x,c[1].x,c[2].x),1e-7f); g.way={lum(c[0].y,c[1].y,c[2].y)*k,lum(c[0].z,c[1].z,c[2].z)*k,lum(c[0].w,c[1].w,c[2].w)*k,0}; }
                if (!left()) break;
            }
            if (cpu_.scheduler().pending()<std::size_t(kCount/2)) meter(f,e,to,day,instant ? 256 : 10);
            const float k=instant ? 1.f : float(1-std::exp(-std::max(f.dt,.001f)/.25f)); for (std::size_t i=0;i<now_.size();++i) { const auto mix=[&](float4& a, const float4& b) { a.x+=(b.x-a.x)*k; a.y+=(b.y-a.y)*k; a.z+=(b.z-a.z)*k; a.w+=(b.w-a.w)*k; }; mix(now_[i].colour,goal_[i].colour); mix(now_[i].way,goal_[i].way); }
            for (int i=0;i<kCount;++i) { const std::size_t x=std::size_t(i%kWide), row=std::size_t(i/kWide%kTall+kTall*(i/(kWide*kTall))); sheet_[(row*kWide+x)*2]=now_[std::size_t(i)].colour; sheet_[(row*kWide+x)*2+1]=now_[std::size_t(i)].way; }
            gfx::TextureUploadDesc t; t.width=2*kWide; t.height=kTall*kWide; t.rowPitchBytes=t.width*16; t.slicePitchBytes=t.rowPitchBytes*t.height; t.data=sheet_.data(); dev.updateTextureRegion(probes_,t);
            u_.grid={float(at_[0]*kCell),float(at_[1]*kCell),float(at_[2]*kCell),float(1/kCell)}; u_.size={float(kWide),float(kTall),float(kWide),1};
        }
        spent_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
    }
    /// The map of heights, when the eye has moved on or houses have come. draw: the houses with this matrix, scene to picture.
    void above(gfx::Device& dev, const Frame& f, std::size_t houses, const std::function<void(const Frame&)>& draw) {
        if (!near_) return;
        const Vec e=local(f.eye); const double texel=2*kHalf/kSide, floor_=e.y-std::max(f.altitude,0.);
        if (!mapped_ || std::max(std::fabs(e.x-mid_.x),std::fabs(e.z-mid_.z))>kHalf*.18 || std::fabs(floor_-mid_.y)>60 || houses!=houses_) {
            mid_={std::round(e.x/texel)*texel,floor_,std::round(e.z/texel)*texel}; houses_=houses; const double low=floor_-120, high=floor_+480;
            Frame g=f; auto& m=g.sunClip; m={}; const auto row=[&](int r, float4 a, double k, double add) { m.at(r,0)=float(a.x*k*f.unit); m.at(r,1)=float(a.y*k*f.unit); m.at(r,2)=float(a.z*k*f.unit); m.at(r,3)=float(add); };
            const bool zero=dev.info().clipDepthZeroToOne; const double s=1/(high-low);
            row(0,u_.x,1/kHalf,(e.x-mid_.x)/kHalf); row(1,u_.z,1/kHalf,(e.z-mid_.z)/kHalf); row(2,u_.y,zero ? -s : -2*s,zero ? (high-e.y)*s : (high-e.y)*2*s-1); m.at(3,0)=m.at(3,1)=m.at(3,2)=0; m.at(3,3)=1;
            gfx::RenderTargetPassDesc r; r.depth.texture=heights_; mapped_=dev.beginRenderTargets(r); if (mapped_) { draw(g); dev.endPass(); }
            low_=low; high_=high;
        }
        if (mapped_) { u_.map={float(mid_.x),float(mid_.z),float(kHalf),1}; u_.tall={float(low_),float(high_),0,0}; }
    }
    /// For the camera: light on what it looks at against a white wall in the full sun, about .45 on an open sunny square; 0: not known.
    double metered() const { return near_ && traced_ ? metered_ : 0; }
    /// Textures on two slots and the block U4.
    void bind(gfx::Device& dev, int heights, int probes) const { dev.setTexture(heights,heights_); dev.setTexture(probes,probes_); dev.setUniforms(4,&u_,sizeof u_); }
    /// Milliseconds of the last frame; probes still to be traced; faces the rays know.
    double spent() const { return spent_; }
    std::size_t waiting() const { return traced_ ? cpu_.scheduler().pending() : 0; }
    std::size_t faces() const { std::size_t n=0; for (const auto& [k,s]:squares_) if (told_.count(k)) n+=s.faces.size(); return n; }

    /// For a shader that has aTo. All places are metres from the eye along the axes of the scene.
    static std::string glsl(int heights, int probes) {
        const auto a="tex"+std::to_string(heights), b="tex"+std::to_string(probes);
        return "uniform highp sampler2D "+a+"; uniform highp sampler2D "+b+";\n#define TOWN_HEIGHTS "+a+"\n#define TOWN_PROBES "+b+"\n"+kGlsl;
    }

private:
    static constexpr int kSide=2048, kWide=20, kTall=6, kCount=kWide*kWide*kTall;
    static constexpr double kHalf=320, kCell=8, kReach=330;
    struct Face { float3 a, b, c; std::uint8_t paint[3]; };
    struct Square { Vec centre; std::vector<Face> faces; std::vector<Vec> lamps; };
    struct Probe { float4 colour{}, way{}; };       // mean light and whether it stands in the open; its direction over the mean
    struct Block { float4 x{}, y{}, z{}, map{}, tall{}, grid{}, size{}, more{}, lamp[kLamps]{}, tint{}; } u_{};
    std::map<std::int64_t,Square> squares_; std::map<std::int64_t,bool> told_;
    aiverse::render::GiChunkedGeometryBuilder all_; std::shared_ptr<const aiverse::render::GiChunkedGeometrySnapshot> scene_; aiverse::render::GiDynamicProbeReference cpu_; aiverse::render::GiEnvironmentLight sky_{};
    std::vector<Probe> goal_, now_; std::vector<float4> sheet_; std::array<bool,kCount> valid_{}; std::vector<std::uint32_t> done_; std::vector<Vec> shone_; float bright_=0;
    Daylight day_; gfx::TextureHandle heights_, probes_; Vec origin_, x_, y_, z_, mid_; double low_=0, high_=1, spent_=0; std::size_t houses_=0; std::uint64_t revision_=0; std::uint32_t frame_=0;
    int at_[3]{INT32_MIN,0,0}; bool home_=false, dirty_=false, fresh_=false, traced_=false, near_=false, mapped_=false;

    Vec local(Vec p) const { const Vec d=p-origin_; return {planet::dot(d,x_),planet::dot(d,y_),planet::dot(d,z_)}; }
    void tell(std::int64_t key, const Square& s) {
        std::vector<aiverse::render::StaticShadowGeometry::Triangle> t; std::vector<float3> paints; std::map<std::uint32_t,std::uint32_t> known; t.reserve(s.faces.size());
        const Vec c=local(s.centre); const auto put=[&](float3 p) { const Vec q{p.x,p.y,p.z}; return float3{float(planet::dot(q,x_)+c.x),float(planet::dot(q,y_)+c.y),float(planet::dot(q,z_)+c.z)}; };
        for (const auto& f:s.faces) { const std::uint32_t id=std::uint32_t(f.paint[0]>>3)<<10|std::uint32_t(f.paint[1]>>3)<<5|std::uint32_t(f.paint[2]>>3); const auto [i,is]=known.emplace(id,std::uint32_t(paints.size())); if (is) paints.push_back({f.paint[0]/255.f,f.paint[1]/255.f,f.paint[2]/255.f});
            aiverse::render::StaticShadowGeometry::Triangle q; q.a=put(f.a); q.b=put(f.b); q.c=put(f.c); q.surface=i->second; t.push_back(q); }
        told_[key]=true; if (!t.empty()) all_.replace(std::uint64_t(key)+1,std::move(t),std::move(paints));
    }
    void move(const int want[3]) {
        std::vector<Probe> a(kCount), b(kCount); const bool was=at_[0]!=INT32_MIN;
        for (int z=0;z<kWide;++z) for (int y=0;y<kTall;++y) for (int x=0;x<kWide;++x) {
            const int i=was ? std::clamp(x+want[0]-at_[0],0,kWide-1) : x, j=was ? std::clamp(y+want[1]-at_[1],0,kTall-1) : y, k=was ? std::clamp(z+want[2]-at_[2],0,kWide-1) : z;
            const auto to=std::size_t(x+kWide*(y+kTall*z)), from=std::size_t(i+kWide*(j+kTall*k)); a[to]=now_[from]; b[to]=goal_[from]; }
        now_.swap(a); goal_.swap(b); std::copy(want,want+3,at_);
    }
    // The nearest lamps light the walls in the shader; more of them send their light on through the probes.
    void streetLamps(Vec eye, Vec e, double night, double lit, bool idle) {
        for (auto& l:u_.lamp) l={}; u_.tint={1.f,.70f,.40f,float(night*lit)};
        std::vector<std::pair<double,Vec>> all; if (night>0) for (const auto& [k,s]:squares_) if (planet::length(s.centre-eye)<700) for (const auto& p:s.lamps) if (const double d=planet::length(p-eye); d<130) all.push_back({d,local(p)});
        std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); (void)e;
        for (std::size_t i=0;i<all.size() && i<std::size_t(kLamps);++i) u_.lamp[i]={float(all[i].second.x),float(all[i].second.y),float(all[i].second.z),1};
        if (all.size()>48) all.resize(48);
        const float now=float(night*lit); bool same=all.size()==shone_.size() && std::fabs(now-bright_)<=.05f*std::max(now,bright_); for (std::size_t i=0;i<all.size() && same;++i) same=planet::length(all[i].second-shone_[i])<.5;
        if (same || !idle) return;
        shone_.clear(); bright_=now; std::vector<aiverse::render::GiMovingLight> l; for (const auto& [d,p]:all) { aiverse::render::GiMovingLight q; q.key=l.size()+1; q.position={float(p.x),float(p.y),float(p.z)}; q.color={u_.tint.x,u_.tint.y,u_.tint.z}; q.intensity=std::min(now*kLampPower,10000.f); q.radius=kLampReach; q.direction={0,-1,0}; q.cosInner=.25f; q.cosOuter=-.05f; l.push_back(q); shone_.push_back(p); }
        cpu_.setLights(std::move(l));
    }
    // As a camera does it: rays into the picture, the light where they land, a slow mean.
    void meter(const Frame& f, Vec e, float3 sun, const Daylight::Light& day, int rays) {
        const auto view=f.camera.view(); const double th=std::tan(f.camera.fovY*.5), wide=th*f.width/std::max(f.height,1); const auto lum=[](float3 c) { return .2126*c.x+.7152*c.y+.0722*c.z; };
        const auto trace=scene_->traceView(); double sum=0; int n=0; const double full=std::max(lum(f.sunColor),1e-6);
        for (int i=0;i<rays;++i) {
            ++ray_; const double u=std::fmod(ray_*.754877666,1.)*2-1, v=std::fmod(ray_*.569840291,1.)*2-1; float3 s; for (int c=0;c<3;++c) (&s.x)[c]=float(view.at(0,c)*u*wide+view.at(1,c)*v*th-view.at(2,c));
            const float3 d=aiverse::render::normalize({u_.x.x*s.x+u_.x.y*s.y+u_.x.z*s.z,u_.y.x*s.x+u_.y.y*s.y+u_.y.z*s.z,u_.z.x*s.x+u_.z.y*s.y+u_.z.z*s.z}), o{float(e.x),float(e.y),float(e.z)}; float3 N, a;
            const float t=trace.distance(o,d,220,&N,&a); if (t>=220) continue; if (aiverse::render::dot(N,d)>0) N=N*-1.f; const float3 p=o+d*t+N*.05f; double l=0;
            if (const float nl=aiverse::render::dot(N,sun); nl>0 && sky_.sunIntensity>0 && trace.distance(p,sun,110)>=110) l+=lum(day.sun)*nl;
            const double z=1-2*std::fmod(ray_*.618034,1.), r=std::sqrt(std::max(0.,1-z*z)), w=ray_*2.39996; const float3 q=aiverse::render::normalize(N+float3{float(r*std::cos(w)),float(z),float(r*std::sin(w))}*.98f); if (q.y>0 && trace.distance(p,q,110)>=110) l+=lum(day.sky);
            const int x=int(std::floor((p.x+N.x*2)/kCell))-at_[0], y=int(std::floor((p.y+N.y*2)/kCell))-at_[1], k=int(std::floor((p.z+N.z*2)/kCell))-at_[2]; if (x>=0 && y>=0 && k>=0 && x<kWide && y<kTall && k<kWide) { const auto& g=goal_[std::size_t(x+kWide*(y+kTall*k))]; if (g.colour.w>.5f) l+=lum({g.colour.x,g.colour.y,g.colour.z})*std::max(0.f,1+g.way.x*N.x+g.way.y*N.y+g.way.z*N.z); }
            sum+=l/full; ++n;
        }
        if (!n) return; seen_=seen_*std::pow(.985,n)+sum; weigh_=weigh_*std::pow(.985,n)+n; metered_=seen_/weigh_;
    }
    double seen_=0, weigh_=0, metered_=0; std::uint32_t ray_=0;
    static constexpr float kLampPower=60, kLampReach=26;

    static constexpr const char* kGlsl=R"(
layout(std140) uniform U4 { vec4 wX,wY,wZ,wMap,wTall,wGrid,wSize,wMore,wLamp[16],wTint; };
// The town's own axes; the last numbers are the eye in them.
vec3 townAt(vec3 m){ return vec3(dot(wX.xyz,m)+wX.w,dot(wY.xyz,m)+wY.w,dot(wZ.xyz,m)+wZ.w); }
vec3 townWay(vec3 n){ return vec3(dot(wX.xyz,n),dot(wY.xyz,n),dot(wZ.xyz,n)); }
// How well the map knows the place: 0 far from the eye.
float townKnown(vec3 q){ vec2 e=abs(q.xz-wMap.xy)/wMap.z; return wMap.w*smoothstep(.97,.80,max(e.x,e.y)); }
float townRoof(vec2 p){ vec2 u=(p-wMap.xy)/wMap.z*.5+.5; float z=textureLod(TOWN_HEIGHTS,u,0.).r; return z>=1.?-1e4:mix(wTall.y,wTall.x,z); }
float townNoise(vec2 p){ p+=5.588238*wMore.x; return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }
// The light of an even sky on a surface among houses, 1: level ground in an open field. Six slices of the sky, in each the horizon.
float townSky(vec3 q,vec3 n,float j){ float sum=0., B=n.y; q+=n*.45; vec2 nh=n.xz;
  for(int i=0;i<6;i++){ float a=(float(i)+j)*1.0471976; vec2 d=vec2(cos(a),sin(a)); float A=dot(d,nh); if(A<=0.&&B<.02) continue;
    float rise=0., r=1.1+.9*fract(j*7.+float(i)*.618); for(int k=0;k<6;k++){ rise=max(rise,(townRoof(q.xz+d*r)-q.y)/r); r*=2.05; }
    float h=atan(rise); if(A<0.) h=max(h,atan(-A/B)); else if(B<0.) { float top=atan(A/-B); if(h>=top) continue; sum+=A*((top-h)*.5+(sin(2.*top)-sin(2.*h))*.25)+B*(cos(h)*cos(h)-cos(top)*cos(top))*.5; continue; }
    float c=cos(h); sum+=max(A*((1.5707963-h)*.5-sin(2.*h)*.25)+B*c*c*.5,0.); }
  return sum/3.; }
// Is there a house on the way in this direction: 1 free, for the sun where its own map ends and for what a pane mirrors.
float townFree(vec3 q,vec3 d,float j,float far){ float l=max(length(d.xz),1e-3), t=1.5+j*1.2, s=1.; for(int k=0;k<14;k++){ if(t>far) break; vec3 p=q+d/l*t; float over=p.y-townRoof(p.xz); s=min(s,clamp(over/(.25+t*.010)+1.,0.,1.)); if(s<=0.) return 0.; t*=1.32; t+=.4; } return s; }
// The light sent back by walls and streets, for a white surface; w: how far the probes know the place.
vec4 townBounce(vec3 q,vec3 n){ if(wGrid.w<=0.) return vec4(0.); vec3 p=(q+n*2.-wGrid.xyz)*wGrid.w-.5, size=wSize.xyz; vec3 e=min(p,size-1.-p); float known=smoothstep(-.5,1.5,min(e.x,e.z))*smoothstep(-1.,.0,e.y+.5); if(known<=0.) return vec4(0.);
  p=clamp(p,vec3(0.),size-1.001); ivec3 b=ivec3(floor(p)); vec3 f=p-vec3(b), sum=vec3(0.); float all=0.;
  for(int i=0;i<8;i++){ ivec3 o=ivec3(i&1,(i>>1)&1,i>>2), c=b+o; vec3 w3=mix(1.-f,f,vec3(o)); float w=w3.x*w3.y*w3.z; vec3 to=(vec3(c)+.5)/wGrid.w+wGrid.xyz-q; float face=dot(normalize(to),n)*.5+.5; w*=face*face+.02;
    ivec2 at=ivec2(c.x*2,c.y+int(size.y)*c.z); vec4 a=texelFetch(TOWN_PROBES,at,0); w*=a.a; if(w<=1e-5) continue; vec3 way=texelFetch(TOWN_PROBES,at+ivec2(1,0),0).xyz; sum+=a.rgb*max(1.+dot(way,n),0.)*w; all+=w; }
  return vec4(sum/max(all,1e-4),known*smoothstep(0.,.02,all)); }
// The street lamps on a wall.
vec3 townLamps(vec3 q,vec3 n){ if(wTint.w<=0.) return vec3(0.); float s=0.; for(int i=0;i<16;i++){ if(wLamp[i].w<.5) break; vec3 d=wLamp[i].xyz-q; float l2=dot(d,d); if(l2>676.) continue; vec3 l=d/sqrt(l2); float f=1.-l2/676.; s+=max(dot(l,n),0.)*f*f/(1.+l2)*clamp((l.y+.05)/.30,0.,1.); } return wTint.rgb*wTint.w*60.*s; }
)";
};

} // namespace genesis::world

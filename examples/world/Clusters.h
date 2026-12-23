#pragma once
// Clusters of stars one flies into: ten open ones star by star, all known globular ones by their measured number, density and colours. One for the
// whole frame, like the sky it stands in:
//
//   clusters.init(dev, quality);  clusters.data(dev, bytes, size);
//   clusters.hosts(space);                                            // after a body has come: which of them are clusters
//   each frame:  clusters.look(dev, worlds, view, scene, h);          // scene: rows, its axes in space
//   inside the main pass, right after Sky::draw():  clusters.draw(dev, camera, w, h, night);
//   clusters.names(view, names, w, h);                                // for the page: the seven sisters and others
//
// What a globular cluster is drawn of: light nobody can tell apart, summed exactly along every ray; its brightest stars, always the same ones; and
// around the eye, inside it, the faint ones as well. Far off all of it is one star of the sky. What is measured and what is drawn: docs/star-clusters.md.
// Data: tools/world/clusters.py.
#include "Sky.h"
#include <array>

namespace genesis::world {

struct ClusterQuality {
    int stars=36000;            // the brightest of a globular cluster
    int side=22;                // cells of faint stars around the eye, along an edge of the block
    static ClusterQuality phone() { return {9000,14}; }
};

class Clusters {
public:
    static constexpr double kPc=Sky::kPc;
    struct Cluster {
        std::string id; Vec at; double reach=1, a[3]{1,1,1}, light[3]{}, faintest=0, heat=5000, tip=0; std::uint32_t first=0, count=0, mixture=0; int body=-1;
        double suns() const { return light[0]+light[1]+light[2]; }
        /// Light of a cubic parsec, suns.
        double dense(double r) const { double s=0; for(int i=0;i<3;++i) s+=light[i]*3/(4*planet::kPi*a[i]*a[i]*a[i])*std::pow(1+r*r/(a[i]*a[i]),-2.5); return s; }
        /// Of all its light, inside r.
        double within(double r) const { double s=0; for(int i=0;i<3;++i) s+=light[i]*std::pow(r*r/(r*r+a[i]*a[i]),1.5); return s/suns(); }
        double half=1;
    };

    bool init(gfx::Device& dev, const ClusterQuality& quality={}) {
        quality_=quality; const std::string block=kBlock, star=block+kPoint;
        const auto shader=[&](const std::string& v, const std::string& f, int textures, const char* name) {
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=textures; d.uniformSlots=1; d.label=name;
            const auto h=dev.createShader(d); if(!h.valid()) error_=std::string(name)+": "+std::string(dev.lastError()); return h;
        };
        shaders_[0]=shader(star+kStarV,kStarF,1,"Cluster stars"); shaders_[1]=shader(star+kNearV,kStarF,1,"Cluster faint stars"); shaders_[2]=shader(block+kGlowV,block+kGlowF,0,"Cluster light");
        for(const auto& s:shaders_) if(!s.valid()) return false;
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=true; p.indexType=gfx::IndexType::UInt16;
        for(int i=0;i<3;++i) { p.shader=shaders_[i]; p.label="Clusters"; pipes_[i]=dev.createPipeline(p); if(!pipes_[i].valid()) { error_="Clusters"; return false; } }
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=sizeof quad; b.data=quad; b.label="Clusters"; quad_=dev.createBuffer(b);
        return quad_.valid();
    }
    const std::string& error() const { return error_; }

    /// clusters.bin as it is.
    bool data(gfx::Device& dev, const std::uint8_t* p, std::size_t size) {
        std::uint32_t n[5]{}; if(size<24 || std::memcmp(p,"CLS1",4)) return false;
        std::memcpy(n,p+4,20); if(n[2]!=kSteps || n[3]!=kMixtures || size!=24+std::size_t(n[0])*76+std::size_t(n[1])*8+std::size_t(kSteps*kMixtures)*12+std::size_t(n[4])*32) return false;
        const auto* q=p+24; const auto* stars=q+std::size_t(n[0])*76; all_.clear(); std::vector<Point> points(n[1]), far;
        for(std::uint32_t i=0;i<n[0];++i,q+=76) {
            float f[12]; std::uint32_t k[3]; std::memcpy(f,q+16,48); std::memcpy(k,q+64,12); Cluster c; const char* s=reinterpret_cast<const char*>(q);
            c.id.assign(s,strnlen(s,16)); c.at={f[0],f[1],f[2]}; c.reach=f[3]; for(int j=0;j<3;++j) { c.a[j]=f[4+j]; c.light[j]=f[7+j]; }
            c.faintest=f[10]; c.heat=f[11]; c.first=k[0]; c.count=k[1]; c.mixture=k[2]; if(std::size_t(c.first)+c.count>n[1] || c.mixture>kMixtures) return false;
            double lo=0, hi=c.reach; for(int j=0;j<30;++j) { const double m=(lo+hi)/2; (c.within(m)<.5 ? lo : hi)=m; } c.half=lo;
            for(std::uint32_t j=0;j<c.count;++j) { const auto* b=stars+(c.first+j)*std::size_t(8); std::int16_t v[3]; std::memcpy(v,b,6); const double d=c.reach/32767; points[c.first+j]={{float(v[0]*d),float(v[1]*d),float(v[2]*d),float(b[6])+b[7]/256.f}}; }
            if(c.count) c.tip=std::floor(points[c.first+std::min(c.count-1,7u)].at[3])/8-12;
            far.push_back({{f[0],f[1],f[2],pack(4.83-2.5*std::log10(c.suns()),c.heat)}}); far.push_back({{float(c.half),0,0,0}});
            all_.push_back(c);
        }
        q=stars+std::size_t(n[1])*8; for(auto& m:mixtures_) for(auto& s:m) { std::memcpy(&s.more,q,4); std::memcpy(s.colour,q+4,8); q+=12; }
        names_.clear(); for(std::uint32_t i=0;i<n[4];++i,q+=32) { float v[3]; std::uint32_t c; std::memcpy(v,q,12); std::memcpy(&c,q+12,4); const char* s=reinterpret_cast<const char*>(q+16); if(c<n[0]) names_.push_back({{v[0],v[1],v[2]},int(c),std::string(s,strnlen(s,16))}); }
        put(dev,places_,points); put(dev,dots_,far); host_=-1; return places_.valid() && dots_.valid();
    }
    bool ready() const { return dots_.valid(); }
    const std::vector<Cluster>& all() const { return all_; }
    /// Names of stars, in the order of Name::body: kFirstName and below.
    static constexpr int kFirstName=-1000;
    const std::string& named(int body) const { return names_[std::size_t(kFirstName-body)].name; }

    void hosts(const Space& space) {
        for(auto& c:all_) { c.body=-1; for(std::size_t b=0;b<space.bodies.size();++b) if(space.bodies[b].look==Body::Place && space.bodies[b].id.compare(0,16,c.id)==0) c.body=int(b); }
    }

    /// May make the stars of the cluster the camera has come to: a few milliseconds, once.
    void look(gfx::Device& dev, const Worlds& worlds, const View& view, const Vec scene[3], int height) {
        using namespace course; seen_.clear(); if(!ready()) return;
        for(int i=0;i<3;++i) scene_[i]=scene[i];
        eye_=(worlds.place(view.body)+view.eye)*(1/kPc); const double scale=height/(2*Course::kLens); int best=-1; double most=10;
        for(std::size_t i=0;i<all_.size();++i) {
            const auto& c=all_[i]; const Vec e=c.body>=0 ? view.from(worlds,c.body)*(1/kPc) : eye_-c.at; const double d=length(e), px=c.half/std::max(d,c.half*.05)*scale; if(px<kDot*height/1080.) continue;
            seen_.push_back({int(i),e,d,px}); if(c.mixture<kMixtures && px>most) { most=px; best=int(i); }
        }
        if(best>=0 && best!=host_) make(dev,best);
    }
    int host() const { return host_; }

    void draw(gfx::Device& dev, const aiverse::render::Camera& camera, int width, int height, double night=1) {
        using namespace course; if(!ready() || night<=.003) return;
        const float asp=float(width)/float(std::max(height,1)), th=std::tan(camera.fovY*.5f); const mat4 clip=camera.proj(asp,dev.info().clipDepthZeroToOne)*camera.view(), v=camera.view();
        Uniforms u{}; const Vec axis[3]{{1,0,0},{0,1,0},{0,0,1}}; for(int i=0;i<3;++i) { const auto c=clip*float4{float(dot(scene_[0],axis[i])),float(dot(scene_[1],axis[i])),float(dot(scene_[2],axis[i])),0}; u.turn[i][0]=c.x; u.turn[i][1]=c.y; u.turn[i][2]=c.z; u.turn[i][3]=c.w; }
        const double large=std::max(1.,height/1080.), px=2*th/height; dev.setIndexBuffer(quad_);
        // All of them as stars of the sky, until each opens into a patch.
        store(u.eye,eye_,float(large*2/height)); u.more[0]=float(night); u.more[2]=asp; u.more[3]=float(px*large);
        dev.setPipeline(pipes_[0]); dev.setTexture(0,dots_); u.grid[3]=2; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,std::uint32_t(all_.size()));
        const auto row=[&](int i) { return scene_[0]*double(v.m[i])+scene_[1]*double(v.m[i+4])+scene_[2]*double(v.m[i+8]); };
        const Vec r=row(0), t=row(1), b=row(2), mid=b*-1-r*((camera.lensShift.x+camera.jitter.x)*th*asp)-t*((camera.lensShift.y+camera.jitter.y)*th);
        store(u.right,r*(th*asp),0); store(u.up,t*th,0); store(u.back,mid,0);
        for(const auto& s:seen_) {
            const auto& c=all_[std::size_t(s.cluster)]; const bool globular=c.mixture<kMixtures; const double wide=s.px/large;
            store(u.eye,s.eye,float(large*2/height)); u.grid[3]=0; u.first[0]=float(c.first);
            // An eye that has got used to the crowd: the giants look alike from everywhere, close by they do not blind. Open clusters are drawn as on
            // a long photograph, the near ones less so: their bright stars are drawn by Sky.h.
            const double near=std::sqrt(s.far*s.far+c.half*c.half*.06), tip=5*std::log10(std::min(near,c.half*6.75)/10)+(globular ? -2.6 : c.tip), dim=std::clamp(1-tip,globular ? -1. : length(c.at)<500 ? -1.2 : -3.,globular ? 1.7 : 0.); u.more[1]=float(dim);
            for(int i=0;i<3;++i) { u.a[i]=float(c.a[i]); u.light[i]=float(c.light[i]*3/(4*kPi*std::pow(c.a[i],3))*std::pow(c.a[i],5)); } u.a[3]=float(std::min(c.reach,c.half*9)); u.light[3]=tint(c.heat);
            const double glow=night*smooth(kDot,kDot*2.2,wide)*mix(.12,1.,smooth(c.half*.2,c.half*2.4,s.far))*(globular ? 1 : 1-smooth(12,60,wide));
            if(glow>.003) {
                const bool inside=s.far<u.a[3]*1.3; u.first[1]=inside ? 1.f : 0.f; u.more[0]=float(glow); store(u.home,s.eye*(-1/s.far),float(s.far));
                dev.setPipeline(pipes_[2]); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,1);
            }
            u.more[0]=float(night);
            if(c.count) { u.more[0]=float(night*(globular ? smooth(10,40,wide) : smooth(kDot,kDot*2.2,wide))); if(u.more[0]>.003f) { dev.setPipeline(pipes_[0]); dev.setTexture(0,places_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,c.count); } }
            if(s.cluster!=host_ || !made_) continue;
            u.first[0]=0; u.more[0]=float(night*smooth(10,40,wide)); if(u.more[0]>.003f) { dev.setPipeline(pipes_[0]); dev.setTexture(0,crowd_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,made_); }
            // The faint ones around the eye. Cells as large as the crowd is thin; two sizes, one passes into the other.
            const double faint=rest_*c.dense(s.far), in=smooth(c.reach,c.reach*.6,s.far); if(faint*in<=1e-4) continue;
            const double level=std::log(std::cbrt(.45/faint))/std::log(1.5), low=std::floor(level); const int n=quality_.side;
            for(int i=0;i<2;++i) {
                const double cell=std::pow(1.5,low+i), part=i ? level-low : 1-(level-low); u.grid[0]=float(cell); u.grid[1]=float(n); u.grid[2]=float(low+i+64); u.more[0]=float(night*in*part); if(part<.01) continue;
                store(u.home,{std::floor(s.eye.x/cell),std::floor(s.eye.y/cell),std::floor(s.eye.z/cell)},0); u.first[2]=float(rest_);
                dev.setPipeline(pipes_[1]); dev.setTexture(0,table_); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(6,0,0,std::uint32_t(n*n*n));
            }
        }
    }

    /// Names of single stars, while the camera is with their cluster.
    void names(const View& view, std::vector<Name>& out, int width, int height) const {
        using namespace course; const double th=Course::kLens, asp=double(width)/std::max(height,1);
        for(const auto& s:seen_) {
            const auto& c=all_[std::size_t(s.cluster)]; const double k=smooth(c.reach*8,c.reach*4,s.far)*(1-view.between); if(k<=.02) continue;
            for(std::size_t i=0;i<names_.size();++i) if(names_[i].cluster==s.cluster) {
                const Vec v=names_[i].at-s.eye; const double z=-dot(v,view.axes.z); if(z<=0) continue;
                const double x=dot(v,view.axes.x)/(z*th*asp)+view.lens[0], y=dot(v,view.axes.y)/(z*th)+view.lens[1]; if(std::fabs(x)>1 || std::fabs(y)>1) continue;
                out.push_back({kFirstName-int(i),float(x*.5+.5),float(.5-y*.5),2,float(k*.8),4});
            }
        }
    }

    void shutdown(gfx::Device& dev) {
        for(auto& p:pipes_) if(p.valid()) dev.destroyPipeline(p);
        for(auto& s:shaders_) if(s.valid()) dev.destroyShader(s);
        for(const auto& t:{places_,dots_,crowd_,table_}) if(t.valid()) dev.destroyTexture(t);
        if(quad_.valid()) dev.destroyBuffer(quad_);
        *this=Clusters{};
    }

private:
    static constexpr int kSteps=64, kMixtures=3, kWide=512;
    static constexpr double kPi=planet::kPi, kDot=1.2;      // pixels of the half-light radius: smaller, and it is a star
    struct Point { float at[4]; };          // pc; (absolute magnitude + 12) * 8, its fraction the temperature: as in Sky.h
    struct Step { float more=0; std::uint8_t colour[8]{}; };
    struct Seen { int cluster; Vec eye; double far, px; };
    struct Named { Vec at; int cluster; std::string name; };
    struct Uniforms { float turn[3][4], eye[4], more[4], a[4], light[4], grid[4], first[4], right[4], up[4], back[4], home[4]; };
    ClusterQuality quality_; std::vector<Cluster> all_; std::vector<Seen> seen_; std::vector<Named> names_; Step mixtures_[kMixtures][kSteps];
    int host_=-1; std::uint32_t made_=0; double rest_=0; Vec scene_[3]{{1,0,0},{0,1,0},{0,0,1}}, eye_;
    gfx::ShaderHandle shaders_[3]; gfx::PipelineHandle pipes_[3]; gfx::BufferHandle quad_; gfx::TextureHandle places_, dots_, crowd_, table_; std::string error_;

    static void store(float* f, Vec v, float w) { f[0]=float(v.x); f[1]=float(v.y); f[2]=float(v.z); f[3]=w; }
    static float tint(double kelvin) { return float(std::clamp(std::log(kelvin/2000)/std::log(20.),0.,.996)); }
    static float pack(double magnitude, double kelvin) { return float(std::clamp(std::round((magnitude+12)*8),0.,255.))+tint(kelvin); }
    static void put(gfx::Device& dev, gfx::TextureHandle& t, std::vector<Point> all) {
        if(t.valid()) dev.destroyTexture(t);
        gfx::TextureDesc d; d.width=kWide; d.height=int((all.size()+kWide-1)/kWide); all.resize(std::size_t(d.width)*std::size_t(d.height)); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=all.data(); d.label="Clusters"; t=dev.createTexture(d);
    }
    /// Stars of a globular cluster: as many of each brightness and colour as such clusters have for their light, spread as its light is. Always the same ones.
    void make(gfx::Device& dev, int which) {
        host_=which; const auto& c=all_[std::size_t(which)]; const auto& mix=mixtures_[c.mixture]; const double each=c.suns()*1e-6;
        std::uint32_t s=2166136261u; for(const char k:c.id) s=(s^std::uint8_t(k))*16777619u; const auto rnd=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
        const auto more=[&](double m) { const double x=std::clamp((m+4)*4,0.,double(kSteps)); const int i=std::min(int(x),kSteps-1); const double a=i ? mix[i-1].more : 0; return (a+(mix[i].more-a)*(x-i))*each; };
        const auto star=[&](double n, double& m, double& hue) { int i=0; while(i<kSteps-1 && mix[i].more*each<n) ++i; const double a=i ? mix[i-1].more*each : 0, b=mix[i].more*each; m=-4+(i+std::clamp((n-a)/std::max(b-a,1e-9),0.,1.))/4; hue=mix[i].colour[int(rnd()*8)&7]/256.; };
        const auto where=[&](double within) {
            for(;;) { double pick=rnd()*c.suns(); int i=0; while(i<2 && pick>c.light[i]) pick-=c.light[i++];
                const double r=c.a[i]/std::sqrt(std::pow(std::max(rnd(),1e-9),-2/3.)-1+1e-9); if(r>within) continue;
                const double z=rnd()*2-1, a=rnd()*2*kPi, k=std::sqrt(1-z*z); return Vec{k*std::cos(a)*r,k*std::sin(a)*r,z*r}; }
        };
        std::vector<Point> out; const double known=more(c.faintest), all=more(8.99); const auto add=[&](double n, double within) { double m, hue; star(n,m,hue); const Vec p=where(within); out.push_back({{float(p.x),float(p.y),float(p.z),float(std::clamp(std::round((m+12)*8),0.,255.)+std::min(hue,.996))}}); };
        // What the crowd in the middle hides from Gaia is put there by the law.
        const int lost=std::max(0,int(known)-int(c.count)); for(int i=0;i<lost && int(out.size())<quality_.stars/2;++i) add(rnd()*known,c.half*.6);
        const double last=std::min(all,known+quality_.stars-double(out.size())); while(int(out.size())<quality_.stars && double(out.size())-lost<last-known) add(known+rnd()*(last-known),c.reach);
        made_=std::uint32_t(out.size()); if(out.empty()) out.push_back({}); put(dev,crowd_,out);
        rest_=std::max(all-last,0.)/c.suns(); std::vector<Point> t(kWide); for(int i=0;i<kWide;++i) { double m, hue; star(last+(all-last)*(i+.5)/kWide,m,hue); t[std::size_t(i)]={{float(std::round((m+12)*8)+std::min(hue,.996)),0,0,0}}; } put(dev,table_,t);
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uTurn[3],uEye,uMore,uA,uLight,uGrid,uFirst,uRight,uUp,uBack,uHome; };\n";
    // A star as Sky.h draws it, but never wider than a few pixels: here hundreds of them stand close by.
    static constexpr const char* kPoint=R"(
uniform highp sampler2D tex0;
out vec2 vQ; out vec3 vC;
vec3 tinted(float h){ float x=h*2.99573-1.05987; return min(vec3(exp(-.95*x),exp(-.75*abs(x)),exp(1.9*x)),1.); }
void point(vec3 p,float w,float show){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; float d=max(length(p),1e-6), m=floor(w)*.125-12.+5.*log(d)/2.302585-5.+uMore.y;
  float light=1.5*exp(-.56*m)*uMore.x*show*smoothstep(.0008,.004,d), size=min(1.+.3*max(2.5-m,0.),2.5);
  p/=d; vec4 c=uTurn[0]*p.x+uTurn[1]*p.y+uTurn[2]*p.z; if(light<.0018)c=vec4(0.,0.,-2.,1.);
  gl_Position=vec4(c.xy+q*2.6*size*uEye.w*vec2(1./uMore.z,1.)*c.w,c.w*.99997,c.w); vQ=q*2.6; float h=fract(w); vC=pow(tinted(h),vec3(h<.354?1.8:1.))*min(light,1.7); }
)";
    // Single stars, or whole clusters as stars: two texels each, the second the half-light radius.
    static constexpr const char* kStarV=R"(
void main(){ bool whole=uGrid.w>1.; int i=whole?gl_InstanceID*2:gl_InstanceID+int(uFirst.x); vec4 a=texelFetch(tex0,ivec2(i&511,i>>9),0); vec3 p=a.xyz-uEye.xyz; float show=1.;
  if(whole){ float r=texelFetch(tex0,ivec2((i+1)&511,(i+1)>>9),0).x/(max(length(p),1e-3)*uMore.w); show=1.-smoothstep(1.2,2.6,r); }
  point(p,a.w,show); }
)";
    // One star a cell, or none: chance by the density of the place, everything by the number of the cell, so whoever comes back finds the same.
    static constexpr const char* kNearV=R"(
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; }
float part(uint x){ return float(x>>8)/16777216.; }
void main(){ int n=int(uGrid.y), i=gl_InstanceID; vec3 cell=uHome.xyz+vec3(i%n,(i/n)%n,i/(n*n))-floor(uGrid.y*.5); ivec3 k=ivec3(cell);
  uint h=mixed(uint(k.x)*73856093u^mixed(uint(k.y)*19349663u^mixed(uint(k.z)*83492791u+uint(uGrid.z)*977u))); vec3 r; r.x=part(h); h=mixed(h+1u); r.y=part(h); h=mixed(h+1u); r.z=part(h); h=mixed(h+1u); float chance=part(h); h=mixed(h+1u);
  vec3 at=(cell+r)*uGrid.x, p=at-uEye.xyz; float q=dot(at,at), some=0.; vec3 s=1.+q/(uA.xyz*uA.xyz), e=uLight.xyz/(uA.xyz*uA.xyz*uA.xyz*uA.xyz*uA.xyz); some=dot(e,1./(s*s*sqrt(s)));
  float show=chance<some*uFirst.z*uGrid.x*uGrid.x*uGrid.x?1.:0., edge=uGrid.y*.5*uGrid.x; show*=1.-smoothstep(.62,.95,length(p)/edge);
  point(p,texelFetch(tex0,ivec2(int(part(h)*512.),0),0).x,show); }
)";
    static constexpr const char* kStarF=R"(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o;
void main(){ float r=dot(vQ,vQ); o=vec4(rtsEncodeScene(vC*exp(-r*1.15)*smoothstep(6.8,4.,r)),0.); }
)";
    static constexpr const char* kGlowV=R"(
out vec3 vD;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; if(uFirst.y>.5){ vD=uRight.xyz*q.x+uUp.xyz*q.y+uBack.xyz; gl_Position=vec4(q,.99997,1.); return; }
  vec3 f=uHome.xyz, r=normalize(cross(f,abs(f.z)<.95?vec3(0.,0.,1.):vec3(1.,0.,0.))), u=cross(r,f); float R=uA.w/uHome.w; vD=f+(r*q.x+u*q.y)*R*1.08; vec4 c=uTurn[0]*vD.x+uTurn[1]*vD.y+uTurn[2]*vD.z; gl_Position=vec4(c.xy,c.w*.99997,c.w); }
)";
    // Light of a Plummer sphere, (r*r+a*a)^-2.5 a volume, along a ray from the eye on: exact, so there are no steps and nothing swims on the way in.
    static constexpr const char* kGlowF=R"(
in vec3 vD; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vD), e=uEye.xyz, x=cross(e,d); float m=dot(e,d), b=dot(x,x), sum=0.; vec3 K=b+uA.xyz*uA.xyz, w=m*m+K, F=m*(2.*m*m+3.*K)/(3.*K*K*w*sqrt(w)); F=max(2./(3.*K*K)-F,0.);
  sum=dot(F,uLight.xyz)*smoothstep(1.,.55,sqrt(b)/uA.w);
  // The eye answers to a power of light, for a patch as for a star.
  float h=uLight.w*2.99573-1.05987; vec3 t=min(vec3(exp(-1.4*h),exp(-abs(h)),exp(2.6*h)),1.); float l=3.6e-4*pow(sum,.75)*exp(-.55*uMore.y); l=1.-exp(-l); o=vec4(rtsEncodeScene(t*l*uMore.x*.8),0.); }
)";
};

}

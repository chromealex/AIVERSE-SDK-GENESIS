#pragma once
// The history of the Universe, a scene of its own beside the common one: glowing fog, the relic light, the web of matter that gathers, galaxies that
// light up in it, one galaxy that grows from pieces, and the cloud the Sun came from. While it is on nothing else is drawn.
//
//   cosmos.init(dev, quality);  cosmos.web(dev, bytes, size);  cosmos.picture(dev, Cosmos::Relic, w, h, rgba);  cosmos.around(dev, places, count);
//   cosmos.now = ...;                                         // the moment, from cosmos.js, which knows how space grew
//   each frame:  cosmos.turn(dx,dy); cosmos.zoom(k);  cosmos.frame(dev, w, h, dt);      // targets of its own, the last pass goes to the screen
//   cosmos.sun()                                              // where the Sun is in the picture, for the page
//
// Lengths: the web in boxes of web.bin that grow with space, the galaxy in kiloparsecs. What is measured, computed and drawn: docs/cosmos.md.
#include "Layer.h"
#include "engine/render/Math3D.h"
#include <array>
#include <cstring>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct CosmosQuality {
    int tracers=160000, galaxies=7000, stars=26000, sparks=14000;     // of the web, of the files; around the growing galaxy; of the blast
    int fog=24, disc=26, cloud=36, blast=30;                                // steps along a ray
    int soft=2;                                         // fog and glow are drawn so many times smaller
    double scale=1;                                     // of the sides of the picture
    static CosmosQuality phone() { CosmosQuality q; q.tracers=45000; q.galaxies=3000; q.stars=7000; q.sparks=4000; q.fog=12; q.cloud=16; q.disc=12; q.blast=16; q.soft=3; q.scale=.7; return q; }
};

class Cosmos {
public:
    /// The moment. Weights 0..1 say which of the pictures stand in it.
    struct Now {
        double gyr=0;               // since the beginning, billions of years
        double a=1e-9;              // scale factor, 1 today
        double kelvin=1e10;         // of the relic light
        double growth=0;            // of the waves in matter by the linear law, 1 today
        double fog=1;               // how thick the plasma is
        double relic=0;             // how bright the light it left
        double web=0, galaxy=0, cloud=0;
        double measured=0;          // the real neighbours take the place of the computed web
        double early=0;             // before anything is known: nothing but light
        double bang=99;             // seconds of the film since the flash of the point, below 0 before it; from 7 on nothing is left of it
    } now;
    enum Picture { Relic, Disc };
    struct Mark { float x=0, y=0, strength=0; };

    bool init(gfx::Device& dev, const CosmosQuality& q={}) {
        q_=q; const std::string b=kBlock, steps="#define FOG "+std::to_string(q.fog)+"\n#define CLOUD "+std::to_string(q.cloud)+"\n#define BLAST "+std::to_string(q.blast)+"\n#define DISC "+std::to_string(q.disc)+"\n", noise=kNoise;
        const auto golden=[](double g) { return std::to_string(std::uint32_t(std::llround((g-std::floor(g))*4294967296.)))+"u"; }; constexpr double g=1.2207440846057596;
        const std::string even="const uvec3 G=uvec3("+golden(1/g)+","+golden(1/(g*g))+","+golden(1/(g*g*g))+");\n";
        struct Made { Part part; std::string v, f; int textures; gfx::BlendMode blend; bool indexed; const char* name; } all[]{
            {Fog,b+kRay,b+steps+noise+kFogF,2,gfx::BlendMode::Opaque,false,"cosmos fog"},
            {Blast,b+kRay,b+steps+noise+kSwell+kBlastF,2,gfx::BlendMode::Premultiplied,false,"cosmos blast"},
            {Sparks,b+kSwell+kSparksV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos sparks"},
            {Web,b+even+kWebV,b+kDotF,2,gfx::BlendMode::Premultiplied,true,"cosmos web"},
            {Lights,b+kLightsV,b+kLightsF,1,gfx::BlendMode::Premultiplied,true,"cosmos galaxies"},
            {Near,b+kNearV,b+kLightsF,1,gfx::BlendMode::Premultiplied,true,"cosmos neighbours"},
            {Host,b+kRay,b+steps+noise+kHostF,2,gfx::BlendMode::Premultiplied,false,"cosmos galaxy"},
            {Stars,b+kStarsV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos stars"},
            {Lift,kFull,kLiftF,1,gfx::BlendMode::Opaque,false,"cosmos lift"},
            {Blur,std::string(b)+kFull,b+kBlurF,1,gfx::BlendMode::Opaque,false,"cosmos blur"},
            {Film,std::string(b)+kFull,b+kFilmF,2,gfx::BlendMode::Opaque,false,"cosmos film"}};
        for(const auto& m:all) {
            gfx::ShaderDesc s; s.glslVertex=m.v.c_str(); s.glslFragment=m.f.c_str(); s.textureSlots=m.textures; s.uniformSlots=1; s.label=m.name; s.linearTarget=m.part!=Film; shaders_[m.part]=dev.createShader(s);      // made for the targets of 16 bits at once, else the engine builds a second program at the first draw
            if(!shaders_[m.part].valid()) { error_=std::string(m.name)+": "+std::string(dev.lastError()); return false; }
            gfx::PipelineDesc p; p.shader=shaders_[m.part]; p.indexType=m.indexed ? gfx::IndexType::UInt16 : gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=m.blend; p.depthTest=p.depthWrite=false; p.label=m.name; if(m.part!=Film) p.colorFormat=gfx::PixelFormat::RGBA16F;
            pipes_[m.part]=dev.createPipeline(p); if(!pipes_[m.part].valid()) { error_=m.name; return false; }
        }
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=sizeof quad; i.data=quad; i.label="cosmos"; quad_=dev.createBuffer(i);
        std::vector<std::uint8_t> grain(64*64*64); std::uint32_t s=20261223; for(auto& v:grain) { s^=s<<13; s^=s>>17; s^=s<<5; v=std::uint8_t(s>>24); }
        gfx::TextureDesc n; n.dimension=gfx::TextureDimension::Texture3D; n.width=n.height=n.depth=64; n.format=gfx::PixelFormat::R8; n.repeat=true; n.data=grain.data(); n.label="cosmos noise"; noise_=dev.createTexture(n);
        const std::uint32_t grey=0xff808080, black=0xff000000; pictures_[Relic]=texture(dev,1,1,gfx::PixelFormat::RGBA8,&grey,"relic light"); pictures_[Disc]=texture(dev,1,1,gfx::PixelFormat::RGBA8,&black,"our Galaxy");
        on_=quad_.valid() && noise_.valid(); return on_;
    }
    const std::string& error() const { return error_; }
    bool on() const { return on_; }

    /// web.bin of tools/world/cosmos.py, unpacked.
    bool web(gfx::Device& dev, const std::uint8_t* p, std::size_t size) {
        std::uint32_t n[3]{}; if(size<24 || std::memcmp(p,"CSM1",4)) return false; std::memcpy(n,p+4,12); std::memcpy(size_,p+16,8); const std::size_t T=n[0], M=n[1], K=n[2]; if(K<2 || K>kKeys || size!=24+8*K+4*T*K+8*M+3*M*K) return false;
        std::memcpy(at_.data(),p+24,4*K); std::memcpy(grown_.data(),p+24+4*K,4*K); keys_=int(K); const std::uint8_t* q=p+24+8*K; tracers_=std::uint32_t(std::min<std::size_t>(T,std::size_t(q_.tracers))); const float unit=size_[1]/127;
        const int H=int((tracers_+kWide-1)/kWide); std::vector<std::int8_t> sum(4*std::size_t(tracers_)); std::vector<float> row(4*std::size_t(kWide)*std::size_t(H));
        for(std::size_t k=0;k<K;++k) {
            for(std::size_t c=0;c<4;++c) for(std::size_t i=0;i<tracers_;++i) { auto& v=sum[4*i+c]; v=std::int8_t(std::uint8_t(v)+q[T*c+i]); row[4*i+c]=c<3 ? v*unit : v/16.f; }
            q+=4*T; steps_[k]=texture(dev,kWide,H,gfx::PixelFormat::RGBA32F,row.data(),"cosmos web");
        }
        const std::uint8_t *born=q+6*M, *light=q+7*M, *moves=q+8*M; const auto G=std::min<std::size_t>(M,std::size_t(q_.galaxies)); const int R=int((G+127)/128); std::vector<float> g(4*128*std::size_t(R)*K); std::vector<std::int8_t> way(3*M);
        places_.assign(G*K,{}); lights_.resize(G);
        for(std::size_t k=0;k<K;++k) for(std::size_t i=0;i<G;++i) {
            float* o=&g[4*(128*std::size_t(R)*k+i)]; for(std::size_t c=0;c<3;++c) { std::uint16_t v; std::memcpy(&v,q+2*(M*c+i),2); auto& w=way[3*i+c]; w=std::int8_t(std::uint8_t(w)+moves[3*M*k+M*c+i]); o[c]=v/65535.f+w*unit; }
            o[3]=(k ? light[i] : born[i])/255.f; places_[G*k+i]={o[0],o[1],o[2]}; lights_[i]=light[i]/255.f;
        }
        galaxies_=std::uint32_t(G); rows_=R; if(dots_.valid()) dev.destroyTexture(dots_); dots_=texture(dev,128,int(R*K),gfx::PixelFormat::RGBA32F,g.data(),"cosmos galaxies");
        // Ours: one of middle size with some neighbours but no cluster at its door, as the Milky Way has it. The web is seen from around it.
        double best=1e9; const Vec* last=&places_[G*(K-1)]; for(std::size_t i=0;i<G;++i) { if(born[i]>70 || std::fabs(lights_[i]-.5)>.12) continue; int close=0, wide=0; for(std::size_t j=0;j<G;++j) { const double d=length(near(last[j]-last[i])); close+=d<.02; wide+=d<.1; } const double miss=std::fabs(close-3)*3+std::fabs(wide-70)*.12; if(miss<best) { best=miss; ours_=i; } }
        return dots_.valid() && steps_[K-1].valid();
    }
    void picture(gfx::Device& dev, Picture what, int w, int h, const std::uint8_t* rgba) { if(pictures_[what].valid()) dev.destroyTexture(pictures_[what]); pictures_[what]=texture(dev,w,h,gfx::PixelFormat::RGBA8,rgba,"cosmos picture",true); }
    /// The measured galaxies around us: rows of four, megaparsecs from the Sun and light 0..1.
    void around(gfx::Device& dev, const float* rows, int count) {
        if(near_.valid()) { dev.destroyTexture(near_); near_={}; } neighbours_=0; if(count<=0) return; const int H=(count+kWide-1)/kWide; std::vector<float> t(4*std::size_t(kWide)*std::size_t(H)); std::copy_n(rows,4*std::size_t(count),t.data());
        near_=texture(dev,kWide,H,gfx::PixelFormat::RGBA32F,t.data(),"cosmos neighbours"); neighbours_=std::uint32_t(count);
    }
    /// Megaparsecs across the box, as space is today.
    double box() const { return size_[0]; }

    // The camera goes round what is looked at; the wheel is kept for the web and for the galaxy apart. Pixels as shares of the height.
    void turn(double dx, double dy) { yaw_-=dx*2.6; pitch_=std::clamp(pitch_+dy*2.6,-1.5,1.5); held_=0; }
    void zoom(double k) { auto& z=now.galaxy>.5 ? closer_ : close_; z=std::clamp(z*k,now.galaxy>.5 ? .12 : .02,now.galaxy>.5 ? 4. : 1.6); held_=0; }
    /// Back to the way the film shows it.
    void settle() { close_=closer_=1; pitch_=.35; held_=99; }
    /// What the film wants: the distance, in the view's own lengths, and a slow turn. A hand on the picture stops the turn for a while.
    double far=1, farGalaxy=46, spin=.02;
    const Mark& sun() const { return sun_; }
    double across() const { return now.galaxy>.5 ? dist_*2*kLens : dist_*2*kLens*size_[0]; }       // what fits into the height: kpc in the galaxy; Mpc of today in the web

    void frame(gfx::Device& dev, int outW, int outH, double dt) {
        seconds_+=dt; held_+=dt; if(held_>4) yaw_+=spin*dt*std::min(1.,(held_-4)/3); const int w=std::max(16,int(outW*q_.scale)), h=std::max(16,int(outH*q_.scale)); targets(dev,w,h);
        const bool inside=now.galaxy>.5; dist_=inside ? farGalaxy*closer_*std::max(1.,.8*h/w) : far*close_;      // the disc fits an upright screen too
        const double cp=std::cos(pitch_), sp=std::sin(pitch_); const Vec back{cp*std::cos(yaw_),cp*std::sin(yaw_),sp}, right{-std::sin(yaw_),std::cos(yaw_),0}, up=cross(back,right);
        Block u{}; const double asp=double(w)/h; put(u.right,right,kLens*asp); put(u.up,up,kLens); put(u.back,back,double(q_.soft)); put(u.view,back*dist_,2*kLens/h);
        // Between two keys of the calculation places are mixed by the growth of the waves; before the first one the ways are only shorter.
        int k=0; while(k<keys_-2 && now.a>at_[std::size_t(k+1)]) ++k; double part=0, less=1; if(keys_) { part=(now.growth-grown_[std::size_t(k)])/(grown_[std::size_t(k+1)]-grown_[std::size_t(k)]); if(part<0) { less=std::max(0.,now.growth/grown_[0]); part=0; } part=std::min(part,1.); }
        Vec c; if(galaxies_) { const auto G=std::size_t(galaxies_); c=places_[G*std::size_t(k)+ours_]; c=c+(places_[G*std::size_t(k+1)+ours_]-c)*part; }
        put(u.focus,c,now.a); u.key[0]=float(part); u.key[1]=float(less); u.key[2]=float(k*rows_); u.key[3]=float(rows_);
        // The size of space goes on without an end; the shader takes the part that has not come round yet.
        u.fog[0]=float(std::fmod(std::log2(std::max(now.a,1e-30))+200.,4096.)); u.fog[1]=float(now.fog); u.fog[2]=float(now.relic); u.fog[3]=float(std::fmod(seconds_,4096.));
        u.show[0]=float(now.web*(1-now.galaxy)); u.show[1]=float(now.galaxy*(1-smooth(.0,.2,now.cloud))); u.show[2]=float(now.cloud); u.show[3]=float(now.early); u.more[0]=float(now.measured); u.more[1]=float(now.gyr); u.more[2]=float(size_[0]); u.more[3]=float(outH)/1080;
        body(now.kelvin*.84,u.cold); body(now.kelvin*1.12,u.hot); u.cold[3]=float(now.kelvin); galaxy(u);
        const auto run=[&](Part p, gfx::TextureHandle a={}, gfx::TextureHandle b={}) { dev.setPipeline(pipes_[p]); if(a.valid()) dev.setTexture(0,a); if(b.valid()) dev.setTexture(1,b); dev.setUniforms(0,&u,sizeof u); };
        const auto dots=[&](std::uint32_t n) { dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,n); };
        const auto into=[&](gfx::TextureHandle t) { gfx::PassDesc p; p.colorTarget=t; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev.beginPass(p); };
        const bool webby=keys_ && u.show[0]>.003, old=now.measured<.995, real=near_.valid() && now.measured>.005;
        const bool blast=now.bang<6.8; u.pass[2]=float(now.bang); u.pass[3]=float(kAfar*std::clamp(close_,.6,1.25));
        into(soft_); if(!blast || now.bang>5) { run(Fog,noise_,pictures_[Relic]); dev.draw(3); } if(blast) { run(Blast,noise_); dev.draw(3); }
        if(webby && old) {      // the haze between the threads: some of the same points, wide and faint, and the glow of gas around the first stars
            u.pass[0]=1; run(Web,steps_[std::size_t(k)],steps_[std::size_t(k+1)]); dots(tracers_/7); run(Lights,dots_); dots(galaxies_); u.pass[0]=0; }
        dev.endPass();
        into(main_); run(Lift,soft_); dev.draw(3);
        if(webby && old) { run(Web,steps_[std::size_t(k)],steps_[std::size_t(k+1)]); dots(tracers_); run(Lights,dots_); dots(galaxies_); }
        if(blast && now.bang>0) { run(Sparks); dots(std::uint32_t(q_.sparks)); }
        if(webby && real) { run(Near,near_); dots(neighbours_); }
        if(now.galaxy>.003) { run(Stars); dots(std::uint32_t(q_.stars)); run(Host,noise_,pictures_[Disc]); dev.draw(3); }
        dev.endPass();
        u.pass[1]=1; into(glow_[0]); run(Blur,main_); dev.draw(3); dev.endPass(); u.pass[1]=2; into(glow_[1]); run(Blur,glow_[0]); dev.draw(3); dev.endPass(); u.pass[1]=3; into(glow_[0]); run(Blur,glow_[1]); dev.draw(3); dev.endPass();
        gfx::PassDesc p; p.colorTarget=screen; p.clearColorEnabled=false; dev.beginPass(p); run(Film,main_,glow_[0]); dev.draw(3); dev.endPass();
    }
    gfx::TextureHandle screen;      // where the last pass goes instead of the screen, for checks

    void shutdown(gfx::Device& dev) {
        for(auto& p:pipes_) if(p.valid()) dev.destroyPipeline(p);
        for(auto& s:shaders_) if(s.valid()) dev.destroyShader(s);
        for(const auto& t:steps_) if(t.valid()) dev.destroyTexture(t);
        for(const auto& t:{noise_,pictures_[0],pictures_[1],dots_,near_,soft_,main_,glow_[0],glow_[1]}) if(t.valid()) dev.destroyTexture(t);
        if(quad_.valid()) dev.destroyBuffer(quad_);
        *this=Cosmos{};
    }

    static constexpr double kLens=.3249;        // tangent of half the height, as Course::kLens
    static constexpr double kAfar=10;           // from the camera to the point the film begins with; the size of the blast is counted in the same lengths
    static constexpr double kBirth=9.23;        // the Sun, billions of years after the beginning

private:
    enum Part { Fog, Blast, Sparks, Web, Lights, Near, Host, Stars, Lift, Blur, Film, kParts };
    static constexpr int kWide=512, kSats=8; static constexpr std::size_t kKeys=8;
    struct Block { float right[4], up[4], back[4], view[4], focus[4], key[4], fog[4], show[4], more[4], cold[4], hot[4], disc[4], form[4], pass[4], sats[kSats][4], ways[kSats][4]; };
    CosmosQuality q_; bool on_=false; std::string error_; double seconds_=0, held_=99, yaw_=.6, pitch_=.35, close_=1, closer_=1, dist_=1; Mark sun_;
    gfx::ShaderHandle shaders_[kParts]; gfx::PipelineHandle pipes_[kParts]; gfx::BufferHandle quad_; gfx::TextureHandle noise_, pictures_[2], dots_, near_, soft_, main_, glow_[2]; std::array<gfx::TextureHandle,kKeys> steps_{};
    std::array<float,kKeys> at_{}, grown_{}; float size_[2]{1,1}; int keys_=0, rows_=1, w_=0, h_=0; std::uint32_t tracers_=0, galaxies_=0, neighbours_=0; std::vector<Vec> places_; std::vector<float> lights_; std::size_t ours_=0;

    static void put(float* o, Vec v, double w) { o[0]=float(v.x); o[1]=float(v.y); o[2]=float(v.z); o[3]=float(w); }
    static Vec near(Vec v) { return {v.x-std::round(v.x),v.y-std::round(v.y),v.z-std::round(v.z)}; }
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static gfx::TextureHandle texture(gfx::Device& dev, int w, int h, gfx::PixelFormat f, const void* data, const char* name, bool levels=false) {
        gfx::TextureDesc d; d.width=w; d.height=h; d.format=f; d.filter=f==gfx::PixelFormat::RGBA32F ? gfx::Filter::Nearest : gfx::Filter::Linear; d.mipmaps=levels; d.data=data; d.label=name; return dev.createTexture(d);
    }
    void targets(gfx::Device& dev, int w, int h) {
        if(w==w_ && h==h_) return; w_=w; h_=h; for(auto* t:{&soft_,&main_,&glow_[0],&glow_[1]}) if(t->valid()) dev.destroyTexture(*t);
        const auto make=[&](int k) { gfx::TextureDesc d; d.width=std::max(1,w/k); d.height=std::max(1,h/k); d.format=gfx::PixelFormat::RGBA16F; d.renderTarget=true; d.label="cosmos"; return dev.createTexture(d); };
        soft_=make(q_.soft); main_=make(1); for(auto& g:glow_) g=make(4);
    }
    /// Colour of a black body, the brightest channel 1: Planck's law at three wavelengths, white at 6500 K.
    static void body(double K, float o[4]) {
        constexpr double um[3]{.61,.549,.468}; double v[3], top=0; for(int i=0;i<3;++i) { const auto law=[&](double T) { return 1/std::expm1(std::min(14387.77/(um[i]*T),600.)); }; v[i]=K>4e4 ? law(4e4)/law(6500) : law(std::max(K,500.))/law(6500); top=std::max(top,v[i]); }
        for(int i=0;i<3;++i) o[i]=float(v[i]/top); o[3]=0;
    }
    /// Our Galaxy at this age. The order of events is that of Belokurov & Kruijssen, Helmi and others (docs/cosmos.md); the pieces themselves are drawn.
    void galaxy(Block& u) {
        const double t=now.gyr, order=smooth(4,8.5,t), wide=17.8*(.16+.84*smooth(.3,11,t)); u.disc[0]=float(wide); u.disc[1]=float(order); u.disc[2]=float(.034+.09*(1-smooth(2,7,t))); u.disc[3]=float(-t*2.2);
        u.form[0]=float((.35+1.1*std::exp(-(t-3.5)*(t-3.5)/6)+.25*smooth(9,12,t))); u.form[1]=float(smooth(.5,5,t)); u.form[2]=float(smooth(.25,1.1,t)); u.form[3]=float(t);
        // Falls to the middle at `end`, billions of years; how large it is; the plane of its way, the first angle, how it lies.
        constexpr double sats[kSats][5]{{1.9,.8,.5,.3,1},{2.6,.7,2.1,1.2,-1},{3.8,1.35,1.1,3.9,-1},{3.1,.5,2.6,5.1,1},{5.2,.6,.9,2.2,1},{6.6,.5,1.9,.4,1},{17,.75,1.45,4.4,1},{8.4,.45,2.4,5.8,-1}};
        for(int i=0;i<kSats;++i) { const auto& s=sats[i]; u.sats[i][0]=float(s[0]); u.sats[i][1]=float(s[1]); u.sats[i][2]=float(s[4]); u.sats[i][3]=0; u.ways[i][0]=float(std::sin(s[2])*std::cos(s[3])); u.ways[i][1]=float(std::sin(s[2])*std::sin(s[3])); u.ways[i][2]=float(std::cos(s[2])); u.ways[i][3]=float(s[3]); }
        // The Sun goes round at eight kiloparsecs, far slower here than in truth.
        const double turn=-2.35-(t-kBirth)*1.1; const Vec at{8.15*std::cos(turn),8.15*std::sin(turn),0}; sun_={}; if(now.galaxy<.5 || t<kBirth-.03) return;
        const Vec back{u.back[0],u.back[1],u.back[2]}, v=at-back*dist_; const double z=-dot(v,back); if(z<=0) return; sun_.x=float(.5+.5*dot(v,{u.right[0],u.right[1],u.right[2]})/(z*u.right[3])); sun_.y=float(.5-.5*dot(v,{u.up[0],u.up[1],u.up[2]})/(z*u.up[3])); sun_.strength=float(smooth(kBirth-.03,kBirth+.1,t)*(1-now.cloud));
    }

    static constexpr const char* kBlock=R"(layout(std140) uniform U0 { vec4 uRight,uUp,uBack,uView,uFocus,uKey,uFog,uShow,uMore,uCold,uHot,uDisc,uForm,uPass,uSats[8],uWays[8]; };
vec4 seat(vec3 w){ return vec4(dot(w,uRight.xyz)/uRight.w,dot(w,uUp.xyz)/uUp.w,0.,-dot(w,uBack.xyz)); }
)";
    static constexpr const char* kFull="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
    static constexpr const char* kRay="out vec3 vD; void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=uRight.xyz*q.x*uRight.w+uUp.xyz*q.y*uUp.w-uBack.xyz; gl_Position=vec4(q,0.,1.); }\n";
    static constexpr const char* kNoise="uniform highp sampler3D tex0; uniform sampler2D tex1;\nfloat ns(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return textureLod(tex0,(i+f+.5)/64.,0.).r; }\n";

    // The fog of the first 380 thousand years from within. Space grows, so every lump comes nearer to its double size: sizes follow each other without an end.
    static constexpr const char* kFogF=R"(
in vec3 vD; layout(location=0) out vec4 o;
float lumps(vec3 p){ float base=floor(uFog.x), f=uFog.x-base, sum=0.; for(int k=0;k<6;++k){ float e=float(k)-f, w=sin(3.14159*clamp((e+1.)/6.,0.,1.)); w*=w*exp2(-e*.12); vec3 off=fract(vec3(.37,.71,.13)*(base+float(k)))*64.; float n=ns(p*exp2(e)*2.1+off+vec3(0.,0.,uFog.w*.05*float(k+1))); sum+=w*(.33-abs(n*2.-1.)*1.2); } return sum; }
// From a deep glow to white: h the colour of the light, k 0..1.
vec3 glow(vec3 h,float k){ return mix(h*h*h*.06+vec3(.012,.004,.012),pow(h,vec3(2.1))*.40,smoothstep(.05,.7,k))+(h+.2)*1.5*pow(max(k,0.),5.); }
void main(){ vec3 d=normalize(vD), c=vec3(0.);
  // The wall the light last came from, with the map of Planck: a hundred-thousandth of a difference, drawn as a tenth.
  if(uFog.z>.0005 || uFog.y>.0005){ float l=atan(d.y,d.x), b=asin(clamp(d.z,-1.,1.)); float m=textureLod(tex1,vec2(fract(.5-l/6.2831853),.5-b/3.14159265),0.).g; m=clamp((m-.5)*1.5+.5,0.,1.);
    c=glow(mix(uCold.rgb,uHot.rgb,m),.12+.72*m)*uFog.z; }
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  if(uFog.y>.002){ float T=1., t=.32; vec3 L=vec3(0.); for(int i=0;i<FOG;++i){ float s=t*.2; vec3 p=d*(t+s*j); float k=smoothstep(-.55,1.25,lumps(p)), a=1.-exp(-s*uFog.y*(.25+5.*k*k*k)); vec3 q=glow(mix(uCold.rgb,uHot.rgb,k),k)*mix(1.6,.45,smoothstep(.3,3.,t)); L+=T*a*q; T*=1.-a; t+=s; if(T<.02)break; }
    c=L+T*c; }
  if(uShow.w>.002){ float k=smoothstep(-1.1,1.35,lumps(d*.8)); c=mix(c,glow(vec3(.80,.70,1.05),k)*1.1,uShow.w); }
  // The cloud the Sun was born in: cold dust before warm light, and the light gathers in the middle.
  if(uShow.z>.002){ float T=1., t=1.9-1.1*uShow.z, hot=smoothstep(.45,1.,uShow.z); vec3 L=vec3(0.), sky=vec3(.010,.014,.030)+vec3(.05,.018,.03)*smoothstep(.45,.75,ns(d*3.+5.));
    for(int i=0;i<CLOUD;++i){ float s=3.4/float(CLOUD); vec3 p=uBack.xyz*(3.6-1.1*uShow.z)+d*(t+s*j); float r=length(p); if(r<1.7){ vec3 q=p*2.1+vec3(3.,1.,uFog.w*.015); q+=(ns(q*.9+30.)-.5)*1.3;
        float big=ns(q)*.6+ns(q*2.1+9.)*.4, n=big*.62+(1.-abs(ns(q*4.3+3.)*2.-1.))*.25+ns(q*9.1)*.13, k=smoothstep(.53,.74,n+.20*exp(-r*r*3.))*smoothstep(1.7,.8,r), a=1.-exp(-s*k*13.);
        // Light of the newborn star falls on the side that looks to it; a blue neighbour lights the rim from outside.
        vec3 b=q-normalize(p)*.42, e=q+vec3(-.25,.3,.3); float shade=exp(-5.*smoothstep(.45,.7,ns(b)*.6+ns(b*2.1+9.)*.4)), rim=exp(-6.*smoothstep(.42,.66,ns(e)*.6+ns(e*2.1+9.)*.4));
        vec3 lit=vec3(.016,.009,.008)+vec3(1.5,.62,.22)*hot*shade*.16/(r*r+.05)+vec3(.13,.24,.52)*rim*smoothstep(.3,1.4,r)*.42+vec3(.42,.10,.07)*rim*smoothstep(.6,1.5,r)*.30; L+=T*a*lit; T*=1.-a; } t+=s; }
    float s=dot(-uBack.xyz,d); L+=T*sky+(T+.6*hot*hot*hot)*vec3(1.,.8,.55)*hot*(.00022/(1.0001-s)+.02*exp(-(1.-s)*60.)); c=mix(c,L,smoothstep(.1,.42,uShow.z)); }
  o=vec4(c,1.); }
)";
    // The beginning as it is usually drawn: a point in the dark, a flash, and a ball of light that grows until the camera is inside. uPass.z: seconds since the flash.
    static constexpr const char* kSwell="float swell(float t){ return t<=0.?0.:1.7*(1.-exp(-t*2.6))+.052*t*t*t+.12*t*t; }\n";
    static constexpr const char* kBlastF=R"(
in vec3 vD; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vD), e=uBack.xyz*uPass.w, L=vec3(0.); float t=uPass.z, m=dot(-uBack.xyz,d), off=length(d+uBack.xyz*m)/max(m,1e-3), T=1.; if(m<=0.)off=9.;
  float px=uView.w*uBack.w, lit=smoothstep(-2.9,-1.7,t)*(1.+.12*sin(t*23.)*smoothstep(-1.4,-.2,t)), fall=smoothstep(-.45,-.05,t);      // the light draws together before it bursts
  if(t<.12){ float w=max(mix(.0034,.0020,fall),1.1*px), g=off/w; L+=vec3(.82,.86,1.25)*lit*(2.6*exp(-g*g)*(1.+2.*fall)+mix(.035,.012,fall)/(1.+g*g*.12)+.010*exp(-off*mix(9.,30.,fall))); }
  if(t>0.){ float R=swell(t), hot=exp(-t*1.1), in_=smoothstep(4.2,5.9,t);
    float B=dot(e,d), Q=B*B-dot(e,e)+R*R; if(Q>0.){ float q=sqrt(Q), a=max(-B-q,0.), b=-B+q; if(b>a){ float s=(b-a)/float(BLAST), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
      for(int i=0;i<BLAST;++i){ vec3 p=(e+d*(a+s*(float(i)+j)))/R; float r=length(p); if(r>1.)continue; vec3 n=p/max(r,1e-3);
        // Tongues thrown out from the middle: fine across, long outwards, and they run on with the ball.
        vec3 y=n*3.4+vec3(11.,5.,r*1.3-t*.16); float big=ns(y), k=big*.45+ns(y*2.7+n*4.)*.30+ns(n*21.+vec3(0.,0.,r*2.2-t*.3))*.25, edge=.50+.95*smoothstep(.34,.70,k); float x=r/min(edge,1.); if(x>1.)continue;
        float vein=pow(1.-abs(ns(n*7.5+vec3(3.,9.,r*1.9-t*.2))*2.-1.),7.)+.6*pow(1.-abs(ns(n*17.+vec3(8.,2.,r*2.6-t*.3))*2.-1.),6.), dens=(.10+3.2*smoothstep(.46,.70,k)*x+1.3*vein+1.6*exp(-x*x*9.))*smoothstep(1.,.78,x), A=1.-exp(-dens*s/R*(6.+8.*hot));
        vec3 heat=mix(vec3(.95,.92,1.30),mix(vec3(.42,.20,1.10),vec3(1.30,.34,.09),smoothstep(.50,.95,x+.25*(big-.5))),smoothstep(.10,.75,x)*(1.-.6*hot));
        L+=T*A*heat*(.07+.9*hot*hot+1.15*vein*(.35+.65*smoothstep(.95,.4,x))+3.4*exp(-x*x*8.)*(.35+hot)+1.0*in_); T*=1.-A; if(T<.02)break; } } }
    // The front that runs ahead of it, brightest where the eye looks along it; and the glare of the flash itself.
    float S=R*1.18+.55*t, w=.030*S, h=length(cross(e,d)); L+=T*vec3(.40,.50,1.2)*exp(-t*1.7)*.42*exp(-pow((h-S)/w,2.))*(.25+1.5*smoothstep(.35,.7,ns(normalize(e+d*m*uPass.w)*4.+t*.2)))*step(0.,m)*smoothstep(.05,.25,t);
    L+=vec3(.92,.90,1.25)*(9.*exp(-t*11.)+exp(-t*2.6)*.020/(off*off+.006+.02*t)+.10*exp(-t*1.2)*exp(-off*3.2)); }
  float gone=smoothstep(5.2,6.7,t); o=vec4(L*(1.-gone),1.-gone); }
)";
    // Sparks of the blast, each a streak along its way.
    static constexpr const char* kSparksV=R"(
out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; } float part(uint x){ return float(x>>8)/16777216.; }
vec3 ball(float a,float b){ float z=a*2.-1.; return vec3(sqrt(max(1.-z*z,0.))*vec2(cos(b*6.2831853),sin(b*6.2831853)),z); }
void main(){ uint h=mixed(uint(gl_InstanceID)+91u); vec4 a,b; for(int i=0;i<4;++i){ a[i]=part(h); h=mixed(h+1u); b[i]=part(h); h=mixed(h+1u); }
  // Two of three belong to one of ninety jets, the rest fly anywhere.
  uint g=mixed(uint(a.w*90.)+7u); vec3 n=normalize(mix(ball(part(g),part(mixed(g))),ball(a.x,a.y),b.w<.66?.07+.12*b.x:1.)); float t=uPass.z, f=.35+(b.w<.66?.75+.55*part(g+5u):.85)*pow(a.z,.8), R=swell(t)*f, was=swell(t-.05-.03*t)*f;
  vec3 w=n*R-uBack.xyz*uPass.w, v=n*was-uBack.xyz*uPass.w; float z=-dot(w,uBack.xyz), y=-dot(v,uBack.xyz), k=smoothstep(.0,.12,t)*smoothstep(5.6,3.4,t)*smoothstep(.25,1.2,min(z,y))*(.12+2.6*pow(b.y,7.));
  if(k<.003 || min(z,y)<.2){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
  vec4 A=seat(w), C=seat(v); vec2 side=vec2(uRight.w/uUp.w,1.), p=A.xy/A.w*side, q=C.xy/C.w*side, l=p-q; float len=length(l), s=max(.0035*(.5+b.z)/z/uUp.w,1.1*uView.w/uUp.w); l=len>1e-6?l/len:vec2(1.,0.); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vQ=c*2.; p=(p+q)*.5+l*c.x*(len*.5+2.*s)+vec2(-l.y,l.x)*c.y*2.*s; vC=mix(vec3(.95,.95,1.3),mix(vec3(1.35,.72,.32),vec3(.75,.60,1.35),step(.62,b.x)),smoothstep(.15,1.6,t))*k*(.9+1.6*exp(-t*1.3)); gl_Position=vec4(p/side,0.,1.); }
)";
    // Points of matter. The same place as start() of cosmos.py, in whole numbers: a float forgets the last digits of a long sequence.
    static constexpr const char* kWebV=R"(
uniform highp sampler2D tex0; uniform highp sampler2D tex1; out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; }
void main(){ int i=gl_InstanceID; ivec2 at=ivec2(i&511,i>>9); vec4 v=mix(texelFetch(tex0,at,0),texelFetch(tex1,at,0),uKey.x)*vec4(vec3(uKey.y),uKey.y);
  vec3 q=vec3(uvec3(uint(i)+1u)*G+0x80000000u)/4294967296.+(vec3(mixed(uint(i)*3u),mixed(uint(i)*3u+1u),mixed(uint(i)*3u+2u))/4294967296.-.5)/24., p=fract(q+v.xyz-uFocus.xyz+.5)-.5; float r=length(p); vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), wide=uPass.x;
  float den=v.w, warm=smoothstep(1.5,7.,den), px=uView.w*uPass.x*uBack.w+uView.w*(1.-uPass.x), size=wide>.5?.013:mix(.0011,.0007,warm), s=max(size,1.25*px*z), light=min(size*size/(s*s),1.);
  float k=uShow.x*(1.-uMore.x)*smoothstep(.5,.34,r)*smoothstep(.0,.05,z);
  vec3 c=mix(mix(vec3(.10,.17,.42),vec3(.46,.34,.80),smoothstep(-1.,3.5,den)),vec3(1.,.66,.36),warm)*(wide>.5?.012+.03*smoothstep(0.,5.,den):.16+.75*smoothstep(-1.,6.,den))*pow(light,.8);
  c*=k; if(max(c.r,c.b)<.0006 || z<.002) { gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=c; return; }
  vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.; vC=c; gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    static constexpr const char* kDotF="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float r=dot(vQ,vQ); o=vec4(vC*max(exp(-r*1.3)-.0055,0.),0.); }\n";
    // Galaxies of the web. A crest that has fallen together lights up: blue at first, and around it the neutral fog of hydrogen clears.
    static constexpr const char* kLightsV=R"(
uniform highp sampler2D tex0; out vec2 vQ; out vec3 vC; flat out vec3 vN;
void main(){ int i=gl_InstanceID, x=i&127, y=i>>7; vec4 a=texelFetch(tex0,ivec2(x,y+int(uKey.z)),0), b=texelFetch(tex0,ivec2(x,y+int(uKey.z+uKey.w)),0), one=texelFetch(tex0,ivec2(x,y),0); float light=texelFetch(tex0,ivec2(x,y+int(uKey.w)),0).w;
  vec3 p=mix(a.xyz,b.xyz,uKey.x); if(uKey.y<1.){ p=a.xyz; } p=fract(p-uFocus.xyz+.5)-.5; float r=length(p), h=fract(float(i)*.618034);
  // The very first stars stand in small clumps the calculation does not see: where the great crests are, but earlier.
  float born=one.w*mix(.42,1.,smoothstep(.12,.45,one.w)), age=uFocus.w/max(born,.02), on=smoothstep(.97,1.1,age); vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), young=smoothstep(3.2,1.,age)*smoothstep(.45,.15,uFocus.w);
  vec3 c=mix(mix(vec3(.62,.76,1.),vec3(1.,.80,.56),clamp(smoothstep(.2,.9,uFocus.w)*(.35+.9*light)-.25*h,0.,1.)),vec3(.55,.78,1.15),young); float k=uShow.x*(1.-uMore.x)*on*smoothstep(.5,.34,r)*smoothstep(0.,.03,z), px=uView.w*mix(1.,uBack.w,uPass.x), size, s;
  if(uPass.x>.5){ size=.006+.03*smoothstep(1.,2.2,age)*(.5+light); s=size; k*=.085*smoothstep(.02,.06,uFocus.w)*smoothstep(.22,.12,uFocus.w); c=vec3(.25,.42,1.); }
  else { size=mix(.0007,.0021,light*light)*(1.+.8*young)*smoothstep(.02,.3,uFocus.w+.12); s=max(size,1.1*px*z); float m=min(size*size/(s*s),1.); k*=(.5+3.*light*light+2.5*young)*pow(m,.55); }
  if(k<.002 || z<.001){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=c; vN=vec3(0.); return; }
  float th=h*6.2831853, ph=fract(h*7.13)*2.-1.; vec3 n=vec3(sqrt(1.-ph*ph)*vec2(cos(th),sin(th)),ph); vN=vec3(dot(n,uRight.xyz),dot(n,uUp.xyz),uPass.x>.5?2.:s>1.8*px*z?abs(dot(n,uBack.xyz)):2.);
  vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.4; vC=c*k; gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    // Large enough for a form it is a tilted disc with a bright middle, else a dot.
    static constexpr const char* kLightsF=R"(
in vec2 vQ; in vec3 vC; flat in vec3 vN; layout(location=0) out vec4 o;
void main(){ vec2 q=vQ; if(vN.z<1.5){ vec2 a=normalize(vN.xy+1e-5); float along=dot(q,vec2(-a.y,a.x)), over=dot(q,a)/max(vN.z,.22); float r=length(vec2(along,over)); o=vec4(vC*(exp(-r*1.9)*1.1+.9*exp(-dot(q,q)*9.))*smoothstep(2.4,1.8,length(q)),0.); return; }
  float r=dot(q,q); o=vec4(vC*max(exp(-r*1.25)-.0008,0.),0.); }
)";
    // Measured neighbours, megaparsecs from us; the catalogue thins out with distance, so the far ones fade.
    static constexpr const char* kNearV=R"(
uniform highp sampler2D tex0; out vec2 vQ; out vec3 vC; flat out vec3 vN;
void main(){ int i=gl_InstanceID; vec4 a=texelFetch(tex0,ivec2(i&511,i>>9),0); vec3 p=a.xyz/uMore.z; float r=length(p), h=fract(float(i)*.618034); vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), px=uView.w, size=mix(.0009,.0022,a.w), s=max(size,1.2*px*z), k=uShow.x*uMore.x*smoothstep(.95,.5,r)*smoothstep(0.,.03,z)*(.3+1.4*a.w)*pow(min(size*size/(s*s),1.),.5);
  if(k<.002 || z<.001){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); vN=vec3(0.); return; }
  float th=h*6.2831853, ph=fract(h*7.13)*2.-1.; vec3 n=vec3(sqrt(1.-ph*ph)*vec2(cos(th),sin(th)),ph); vN=vec3(dot(n,uRight.xyz),dot(n,uUp.xyz),s>1.8*px*z?abs(dot(n,uBack.xyz)):2.);
  vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.4; vC=mix(vec3(.66,.79,1.),vec3(1.,.80,.56),clamp(h*1.4-.2,0.,1.))*k; gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    // One galaxy, lengths in kiloparsecs, its disc in x and y. Young it is thick and in lumps, later the order of the arms comes: the picture of our Galaxy (tools/site/galaxy.py).
    static constexpr const char* kHostF=R"(
in vec3 vD; layout(location=0) out vec4 o;
float gathered(float t,float K){ return t/(K*sqrt(t*t+K)); }
void main(){ vec3 d=normalize(vD), e=uView.xyz/uDisc.x; float order=uDisc.y, H=uDisc.z*1.5; vec3 S=vec3(1.,1.,1.55), E=e*S, D=d*S; float dl=length(D); D/=dl; vec3 c=vec3(0.);
  float core=.0045, m=-dot(E,D), K=max(dot(E,E)-m*m,0.)+core, q=1.4-(K-core); if(q>0.){ float w=sqrt(q), a=max(-w,-m); if(w>a) c+=vec3(1.,.77,.52)*(gathered(w,K)-gathered(a,K))*.0042*uForm.y*smoothstep(0.,1.2,q); }
  const float R=1.05; float z=abs(d.z)<1e-5?1e-5:d.z, a=(-H-e.z)/z, b=(H-e.z)/z, t0=max(min(a,b),0.), t1=max(a,b), A=max(dot(d.xy,d.xy),1e-6), B=dot(e.xy,d.xy), Q=B*B-A*(dot(e.xy,e.xy)-R*R); t0=max(t0,(-B-sqrt(max(Q,0.)))/A); t1=min(t1,(-B+sqrt(max(Q,0.)))/A);
  if(Q>0. && t1>t0){ float s=(t1-t0)/float(DISC), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); vec3 L=vec3(0.), T=vec3(1.); float cs=cos(uDisc.w), sn=sin(uDisc.w), thin=mix(.05,.010,order);
    for(int i=0;i<DISC;++i){ vec3 p=e+d*(t0+s*(float(i)+j)); vec2 x=mat2(cs,sn,-sn,cs)*p.xy; float r=length(x), up=abs(p.z), lod=log2(max((t0+s*float(i))*uView.w*760.,1.+700.*up)); vec3 pic=textureLod(tex1,vec2(.5+.5*x.x,.5-.5*x.y),lod).rgb;
      // The higher above the disc, the wider the light of its map is spread: else every bright dot of it stands as a pole.
      // Lumps are wound up by the turning, so they are drawn in a frame that is.
      float wind=2.6*log(r+.08), c1=cos(wind), s1=sin(wind); vec3 y=vec3(mat2(c1,s1,-s1,c1)*x*5.5,uForm.w*1.3); float n=ns(y)*.55+ns(y*2.2+7.)*.3+ns(y*4.7+3.)*.15, lump=pow(smoothstep(.36,.86,n),1.6), fade=exp(-r*2.2)*smoothstep(1.02,.6,r);
      vec3 rough=(mix(vec3(.42,.40,.52),vec3(.50,.72,1.25),lump)*(.22+3.4*lump)+vec3(1.,.28,.42)*.9*smoothstep(.62,.9,ns(y*3.1+21.))*lump)*fade*uForm.x*1.5;
      vec3 l=mix(rough,pic*pic*(1.05+.4*uForm.x),order); float lum=max(l.r,max(l.g,l.b)); L+=T*l*exp(-up/thin)*.16/thin*s; T*=exp(-vec3(.75,1.,1.35)*s*exp(-up/(thin*.45))*(.45/thin)*mix(.45*smoothstep(.45,.7,ns(y*1.7+40.))*fade*3.,smoothstep(.0,.05,lum)*smoothstep(1.,.75,r),order)); }
    c=c*mix(vec3(1.),T,.5)+L*mix(1.,clamp(2.4*abs(d.z),.3,1.),order); }
  c*=uShow.y*uForm.z; o=vec4(c,min(max(c.r,max(c.g,c.b))*1.1,.92)); }
)";
    // Small galaxies that fall in, and the stars they leave: each star keeps to the way of its own but late or early, so a torn one draws out into a stream.
    static constexpr const char* kStarsV=R"(
out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; } float part(uint x){ return float(x>>8)/16777216.; }
void main(){ uint h=mixed(uint(gl_InstanceID)+17u); vec4 a,b; for(int i=0;i<4;++i){ a[i]=part(h); h=mixed(h+1u); b[i]=part(h); h=mixed(h+1u); }
  float t=uForm.w, z1=a.x*2.-1., f=a.y*6.2831853; vec3 ball=vec3(sqrt(1.-z1*z1)*vec2(cos(f),sin(f)),z1), p, c; float k; int g=gl_InstanceID&15;
  if(g<11){ int i=g<8?g:(g==8?2:g==9?2:6); vec4 s=uSats[i]; vec3 n=uWays[i].xyz, e1=normalize(cross(n,vec3(.31,.2,.93))), e2=cross(n,e1); float left=s.x-t, torn=smoothstep(2.6,-.4,left)*(i==6?0.:1.); if(i==6)torn=.55*smoothstep(7.5,11.,t);
    float lag=(a.z-.5)*torn*2.6, R=(i==6?26.:8.)+min(max(left,0.)*24.,150.)*(i==6?.12:1.), swing=t*(i==6?3.4:2.2)+lag*(1.+torn), ph=uWays[i].w+s.z*(swing*1.25+3.*torn*(a.z-.5)), r=R*(.62+.38*cos(swing*1.9+float(i)));
    p=(e1*cos(ph)+e2*sin(ph))*r+ball*pow(b.x,1.6)*s.y*(2.2+torn*4.5); c=mix(vec3(.62,.78,1.15),vec3(1.,.80,.58),clamp(torn*1.1+smoothstep(4.,9.,t)*.5-.3*b.y,0.,1.)); k=mix(1.25,.30,torn)*smoothstep(.12,.7,t)*smoothstep(190.,110.,length(p))*mix(1.,.8,smoothstep(8.,13.,t)*(i==6?0.:1.)); }
  else if(g<14){ float r=2.+42.*pow(b.x,2.6); p=ball*r*vec3(1.,1.,.8); c=vec3(1.,.82,.62); k=.32*smoothstep(1.,5.,t); }      // the halo, old stars
  else { float r=2.6*pow(b.x,1.8)*(1.+3.2*smoothstep(3.,.3,t)), w=t*(5.-.7*r); p=ball*r; p.xy=mat2(cos(w),sin(w),-sin(w),cos(w))*p.xy; c=vec3(.66,.80,1.2); k=1.*smoothstep(3.6,1.4,t)*smoothstep(.1,.3,t); }   // the first pieces
  vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), size=.014*(.6+2.2*pow(b.z,9.)), s=max(size,.8*uView.w*z); k*=uShow.y*(.30+2.4*pow(b.z,9.))*pow(min(size*size/(s*s),1.),.22)*smoothstep(1.,4.,z);
  if(k<.003 || z<.5){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=c; return; } vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.; vC=c*k; gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    static constexpr const char* kLiftF="uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o; void main(){ vec2 e=1./vec2(textureSize(tex0,0)); o=vec4(0.); for(int i=0;i<9;++i) o+=texture(tex0,vUv+vec2(i%3-1,i/3-1)*e); o/=9.; }\n";
    static constexpr const char* kBlurF=R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 e=1./vec2(textureSize(tex0,0)); vec3 c=vec3(0.); if(uPass.y<1.5){ for(int i=0;i<4;++i){ vec2 q=vec2(i&1,i>>1)*2.-1.; c+=min(texture(tex0,vUv+q*e).rgb,vec3(6.)); } o=vec4(c*.25,1.); return; }
  vec2 a=uPass.y<2.5?vec2(e.x,0.):vec2(0.,e.y); float s=0.; for(int i=-6;i<=6;++i){ float w=exp(-float(i*i)*.075); c+=w*texture(tex0,vUv+a*float(i)*1.6).rgb; s+=w; } o=vec4(c/s,1.); }
)";
    static constexpr const char* kFilmF=R"(
uniform sampler2D tex0; uniform sampler2D tex1; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 c=texture(tex0,vUv).rgb+texture(tex1,vUv).rgb*.32; vec2 q=vUv-.5; c*=1.-.5*dot(q,q); c*=1.15; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); c=pow(clamp(c,0.,1.),vec3(1./2.2)); o=vec4(c+(fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5)/255.,1.); }
)";
};

} // namespace genesis::world

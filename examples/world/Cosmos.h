#pragma once
// The history of the Universe, a scene of its own beside the common one: glowing fog, the relic light, the web of matter that gathers, galaxies that
// light up in it, one galaxy that grows from pieces, a flight into it to the cloud the Sun came from, the disc around the Sun, its planets as they gather and
// the Earth from melted rock to our day. While it is on nothing else is drawn.
//
//   cosmos.init(dev, quality);  cosmos.web(dev, bytes, size);  cosmos.picture(dev, Cosmos::Relic, w, h, rgba);
//   cosmos.now = ...;                                         // the moment, from cosmos.js, which knows how space grew
//   each frame:  cosmos.turn(dx,dy); cosmos.zoom(k);  cosmos.frame(dev, w, h, dt);      // targets of its own, the last pass goes to the screen
//   cosmos.sun()                                              // where the Sun is in the picture, for the page
//
// Lengths: the web in boxes of web.bin that grow with space, the galaxy in kiloparsecs. What is measured, computed and drawn: docs/cosmos.md.
#include "Bc7.h"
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
    int fog=24, disc=26, dust=44, cloud=36, blast=30, steps=56, boom=44, ways=80, deck=48, wake=60;            // steps along a ray; deck: clouds close by, 0: flat ones
    int field=9000, grains=9000;                        // stars that fly by on the way into the Galaxy; stones and dust that fall on a planet
    int soft=2;                                         // fog and glow are drawn so many times smaller
    double scale=1;                                     // of the sides of the picture
    static CosmosQuality phone() { CosmosQuality q; q.tracers=45000; q.galaxies=3000; q.stars=7000; q.sparks=4000; q.field=3500; q.grains=2600; q.fog=12; q.cloud=16; q.disc=12; q.dust=20; q.blast=16; q.ways=48; q.steps=36; q.boom=20; q.deck=0; q.wake=26; q.soft=3; q.scale=.7; return q; }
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
        double early=0;             // before anything is known: nothing but light
        double bang=99;             // seconds of the film since the flash of the point, below 0 before it; from 7 on nothing is left of it
        double slide=0;             // the camera looks at the place of the Sun in the Galaxy instead of its middle
        double near=2.5;            // from the camera to the cloud, in lengths of the cloud
        double stars=0, sky=0;      // stars that fly by; the sky seen from inside the Galaxy
        double lead=0;              // the film itself turns the camera, not the slow round
        double solar=0;             // the Solar System
    } now;
    /// The Solar System, numbers of system() in cosmos.js: what the camera looks at, distance, yaw, pitch, dust, hole of the disc, seconds since the Sun;
    /// places and sizes of the bodies; how whole, how hot, which map, turn; what falls on which; the Earth.
    static constexpr int kBalls=20, kSystem=9+8*kBalls+12+108; double system[kSystem]{};
    enum Picture { Relic, Disc, Worlds, Photo, kPictures };
    struct Mark { float x=0, y=0, strength=0; };

    bool init(gfx::Device& dev, const CosmosQuality& q={}) {
        q_=q; const std::string b=kBlock, steps="#define FOG "+std::to_string(q.fog)+"\n#define CLOUD "+std::to_string(q.cloud)+"\n#define BLAST "+std::to_string(q.blast)+"\n#define WAYS "+std::to_string(q.ways)+"\n#define BOOM "+std::to_string(q.boom)+"\n#define STEPS "+std::to_string(q.steps)+"\n#define DUST "+std::to_string(q.dust)+"\n#define DISC "+std::to_string(q.disc)+"\n#define DECK "+std::to_string(q.deck)+"\n#define WAKE "+std::to_string(q.wake)+"\n#define DUSTY "+std::to_string(q.wake*2/5)+"\n#define PEBBLES "+std::to_string(q.wake>40 ? 18 : 9)+"\n", noise=kNoise;
        const auto golden=[](double g) { return std::to_string(std::uint32_t(std::llround((g-std::floor(g))*4294967296.)))+"u"; }; constexpr double g=1.2207440846057596;
        const std::string even="const uvec3 G=uvec3("+golden(1/g)+","+golden(1/(g*g))+","+golden(1/(g*g*g))+");\n";
        struct Made { Part part; std::string v, f; int textures; gfx::BlendMode blend; bool indexed; const char* name; } all[]{
            {Fog,b+kRay,b+steps+noise+kSkyF+kGlow+kFogF,2,gfx::BlendMode::Opaque,false,"cosmos fog"},
            {Blast,b+kRay,b+steps+noise+kSwell+kBlastF,2,gfx::BlendMode::Premultiplied,false,"cosmos blast"},
            {White,b+kRay,b+steps+noise+kWhole+kWhiteF,1,gfx::BlendMode::Premultiplied,false,"cosmos white hole"},
            {Sparks,b+kSwell+kWhole+kSparksV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos sparks"},
            {Web,b+even+kFarV+kWebV,b+kDotF,2,gfx::BlendMode::Premultiplied,true,"cosmos web"},
            {Lights,b+kFarV+kLightsV,b+kLightsF,1,gfx::BlendMode::Premultiplied,true,"cosmos galaxies"},
            {Edge,b+kRay,b+steps+noise+kGlow+kEdgeF,2,gfx::BlendMode::Premultiplied,false,"cosmos edge of what is seen"},
            {Host,b+kRay,b+steps+noise+kHostF,2,gfx::BlendMode::Premultiplied,false,"cosmos galaxy"},
            {Field,b+kSkyF+kFieldV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos stars that fly by"},
            {Dust,b+kRay,b+steps+noise+kSkyF+kDustF,2,gfx::BlendMode::Opaque,false,"cosmos disc of the Sun"},
            {DustOver,b+kRay,b+"#define OVER\n"+steps+noise+kSkyF+kDustF,2,gfx::BlendMode::Premultiplied,false,"cosmos disc of the Sun over"},
            {Balls,b+kRay,b+noise+kHot+kClods+kBallsF,2,gfx::BlendMode::Premultiplied,false,"cosmos planets"},
            {Earth,b+kRay,b+steps+noise+kHot+kEarthF,4,gfx::BlendMode::Premultiplied,false,"cosmos Earth"},
            {Birth,b+kRay,b+steps+noise+kHot+kClods+kBirthF,2,gfx::BlendMode::Premultiplied,false,"cosmos birth of the Moon"},
            {Fall,b+kRay,b+steps+noise+kHot+kFallF,1,gfx::BlendMode::Premultiplied,false,"cosmos fall of the asteroid"},
            {Grains,b+kGrainsV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos grains"},
            {Stars,b+kStarsV,b+kDotF,0,gfx::BlendMode::Premultiplied,true,"cosmos stars"},
            {Lift,kFull,kLiftF,1,gfx::BlendMode::Opaque,false,"cosmos lift"},
            {Blur,std::string(b)+kFull,b+kBlurF,1,gfx::BlendMode::Opaque,false,"cosmos blur"},
            {Film,std::string(b)+kFull,b+kFilmF,2,gfx::BlendMode::Premultiplied,false,"cosmos film"}};
        for(const auto& m:all) {
            gfx::ShaderDesc s; s.glslVertex=m.v.c_str(); s.glslFragment=m.f.c_str(); s.textureSlots=m.textures; s.uniformSlots=1; s.label=m.name; s.linearTarget=m.part!=Film; shaders_[m.part]=dev.createShader(s);      // made for the targets of 16 bits at once, else the engine builds a second program at the first draw
            if(!shaders_[m.part].valid()) { error_=std::string(m.name)+": "+std::string(dev.lastError()); return false; }
            gfx::PipelineDesc p; p.shader=shaders_[m.part]; p.indexType=m.indexed ? gfx::IndexType::UInt16 : gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=m.blend; p.depthTest=p.depthWrite=false; p.label=m.name; if(m.part!=Film) p.colorFormat=gfx::PixelFormat::RGBA16F;
            pipes_[m.part]=dev.createPipeline(p); if(!pipes_[m.part].valid()) { error_=m.name; return false; }
        }
        const std::uint16_t quad[6]{0,1,2,2,1,3}; gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=sizeof quad; i.data=quad; i.label="cosmos"; quad_=dev.createBuffer(i);
        std::vector<std::uint8_t> grain(64*64*64); std::uint32_t s=20261223; for(auto& v:grain) { s^=s<<13; s^=s>>17; s^=s<<5; v=std::uint8_t(s>>24); }
        gfx::TextureDesc n; n.dimension=gfx::TextureDimension::Texture3D; n.width=n.height=n.depth=64; n.format=gfx::PixelFormat::R8; n.repeat=true; n.data=grain.data(); n.label="cosmos noise"; noise_=dev.createTexture(n);
        const std::uint32_t grey=0xff808080, black=0xff000000; pictures_[Relic]=texture(dev,1,1,gfx::PixelFormat::RGBA8,&grey,"relic light"); for(int k=Disc;k<kPictures;++k) pictures_[k]=texture(dev,1,1,gfx::PixelFormat::RGBA8,&black,"cosmos picture");
        past(dev,1,1,nullptr);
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
    void picture(gfx::Device& dev, Picture what, int w, int h, const std::uint8_t* rgba) { if(pictures_[what].valid()) dev.destroyTexture(pictures_[what]); const bool round=what==Worlds || what==Photo; pictures_[what]=Bc7::taken(dev,w,h,"cosmos picture",round); if(!pictures_[what].valid() && rgba) pictures_[what]=texture(dev,w,h,gfx::PixelFormat::RGBA8,rgba,"cosmos picture",true,round); }
    /// Heights of the Earth by age (past.webp): cells of w x h under each other, RGBA of which the first counts.
    void past(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        const int cell=rgba ? w/2 : 1, n=rgba ? h/cell : 1; std::vector<std::uint8_t> v(std::size_t(w)*std::size_t(cell)*std::size_t(n),64); if(rgba) for(std::size_t i=0;i<v.size();++i) v[i]=rgba[4*i];
        gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture3D; d.width=w; d.height=cell; d.depth=n; d.format=gfx::PixelFormat::R8; d.repeat=true; d.data=v.data(); d.label="Earth of the past"; if(past_.valid()) dev.destroyTexture(past_); past_=dev.createTexture(d); ages_=n;
    }
    /// Megaparsecs across the box, as space is today.
    double box() const { return size_[0]; }

    // The camera goes round what is looked at; the wheel is kept for the web and for the galaxy apart. Pixels as shares of the height.
    void turn(double dx, double dy) { homing_=false; if(now.lead>.5) { const bool given=system[111+8*kBalls]>0; side_-=dx*2.6; tip_=std::clamp(tip_+dy*2.6,given ? -1.3 : -1.5-system[5],given ? 1.3 : 1.5-system[5]); return; } yaw_-=dx*2.6; pitch_=std::clamp(pitch_+dy*2.6,-1.5,1.5); held_=0; }
    /// x, y: where the pointer is, -1..1 to the right and up; what is seen there stays there.
    void zoom(double k, double x=0, double y=0) {
        homing_=false; auto& z=now.lead>.5 ? closest_ : now.galaxy>.5 ? closer_ : close_; const double was=z; z=now.lead>.5 ? std::clamp(z*k,.3,4.) : std::clamp(z*k,now.galaxy>.5 ? .12 : .02,now.galaxy>.5 ? 4. : 1.6); if(now.lead<=.5) held_=0;
        k=z/was; double* c[]={&beside_[0],&beside_[1]}; const double p[]={x*wide_[0],y*wide_[1]}; for(int i=0;i<2;++i) *c[i]=std::clamp(p[i]-(p[i]-*c[i])/k,-kBeside,kBeside);
        if(z>1 && k>1) for(double* v:c) *v/=k*k;      // far out the middle comes back
    }
    /// Back to the way the film shows it, within a second or so.
    void settle() { homing_=true; side_=std::remainder(side_,2*planet::kPi); held_=99; }
    void home(double dt) {
        const double k=std::exp(-3.2*std::max(dt,0.)); side_*=k; tip_*=k; pitch_=.35+(pitch_-.35)*k; for(double* z:{&close_,&closer_,&closest_}) *z=std::exp(std::log(*z)*k); for(double& v:beside_) v*=k;
        if(std::fabs(side_)+std::fabs(tip_)+std::fabs(pitch_-.35)+std::fabs(close_-1)+std::fabs(closer_-1)+std::fabs(closest_-1)+std::fabs(beside_[0])+std::fabs(beside_[1])<1e-3) { side_=tip_=beside_[0]=beside_[1]=0; pitch_=.35; close_=closer_=closest_=1; homing_=false; }
    }
    /// How far the camera is from a body of the Solar System, in its sizes; which one, -1: between them.
    double off() const { return dist_; }
    /// What the film wants: the distance, in the view's own lengths, and a slow turn. A hand on the picture stops the turn for a while.
    double far=1, farGalaxy=46, spin=.02;
    const Mark& sun() const { return sun_; }
    double across() const { return dist_*2*kLens; }       // what fits into the height, kiloparsecs

    /// over: how much of what the screen shows already it covers; on the way through a planet of today it lies over the scene of the world for a while.
    /// share: of the sides of the picture, for a card that is behind (Tempo.h); the last pass stretches it over the screen.
    void frame(gfx::Device& dev, int outW, int outH, double dt, double share=1, double over=1) {
        seconds_+=dt; held_+=dt; if(homing_) home(dt); if(held_>4) yaw_+=spin*dt*std::min(1.,(held_-4)/3); const double vast=away() ? smooth(3,5,std::log2(std::max(far,1e-6))) : 0; round_=vast>0 ? round_+(held_>4 ? spin*dt : 0) : 0; const int w=std::max(16,int(outW*q_.scale*share)), h=std::max(16,int(outH*q_.scale*share)); targets(dev,w,h);
        const double tall=std::max(1.,.8*h/w); dist_=away() ? farGalaxy*closest_*tall : farGalaxy*closer_*(1+(tall-1)*(1-now.slide));      // the disc fits an upright screen too
        // The hand's own way round and the way of the film: the one goes over into the other on the way into the Galaxy.
        const double lead=std::clamp(now.lead,0.,1.), wide=system[4]+side_+round_*vast-yaw_, yaw=yaw_+(wide-std::round(wide/(2*planet::kPi))*2*planet::kPi)*lead, pitch=std::clamp(pitch_+(system[5]+tip_-pitch_)*lead,-1.55,1.55);
        const double cp=std::cos(pitch), sp=std::sin(pitch); Vec back{cp*std::cos(yaw),cp*std::sin(yaw),sp}, right{-std::sin(yaw),std::cos(yaw),0}; const double* aim=system+105+8*kBalls;
        if(aim[6]!=0) {       // beside the asteroid and by the planets of today (there below zero: so much of the way is that of the scene, whose camera stands where it stands on an upright screen, too) the film gives the camera itself, and the hand turns it from there
            const Vec b=normalize(Vec{aim[0],aim[1],aim[2]}), r=normalize(cross(Vec{aim[3],aim[4],aim[5]},b)), t=cross(b,r); const double cs=std::cos(side_), ss=std::sin(side_), ct=std::cos(tip_), st=std::sin(tip_); right=r*cs-b*ss; back=(b*cs+r*ss)*ct+t*st; }
        const Vec up=cross(back,right);
        const double turned=-2.35-(now.gyr-kBirth)*1.1; home_=Vec{8.15*std::cos(turned),8.15*std::sin(turned),0}*now.slide; const double off=system[3]*closest_*std::pow(tall,1+std::clamp(system[111+8*kBalls],-1.,0.));
        // A hand can bring the eye down to a body, not into it.
        Vec eye=Vec{system[0],system[1],system[2]}+back*off; if(side_!=0 || tip_!=0 || closest_!=1) for(int k=0;k<kBalls;++k) { const double* B=system+9+4*k; const Vec c{B[0],B[1],B[2]}, v=eye-c; const double far=length(v), least=B[3]*1.012; if(B[3]>0 && far<least && far>0) eye=c+v*(least/far); }
        Block u{}; const double asp=double(w)/h, lens=kLens*(1+(tall-1)*aim[18])*(1+(kScene/kLens-1)*std::clamp(-aim[6],0.,1.));      // where the scene of the world leads, its lens is meant, too
        wide_[0]=lens*asp; wide_[1]=lens;
        // The wheel led beside the middle: the eye keeps its place, only the look turns.
        const Vec ahead=normalize(back+right*beside_[0]+up*beside_[1]), across=normalize(right-ahead*dot(right,ahead)); put(u.right,across,lens*asp); put(u.up,cross(ahead,across),lens); put(u.back,ahead,double(q_.soft)); put(u.view,home_+back*dist_,2*lens/h); put(u.from,back*dist_,0);      // from: the eye counted from home, for next to it a float of the Galaxy's size is too coarse
        put(u.eye,eye,off); u.sky[0]=float(now.near*std::pow(closest_,lead)*(1+(tall-1)*(1-.4*smooth(.6,2.,now.near)))); u.sky[1]=float(now.stars); u.sky[2]=float(now.sky); u.sky[3]=float(now.solar);
        for(int i=0;i<4;++i) { u.sun[i]=float(system[(i==3 ? 8 : 6+i)%9]); u.fall[i]=float(system[9+8*kBalls+i]); u.world[i]=float(system[13+8*kBalls+i]); u.late[i]=float(system[17+8*kBalls+i]); for(int k=0;k<kBalls;++k) { u.ball[k][i]=float(system[9+4*k+i]); u.mood[k][i]=float(system[9+4*(kBalls+k)+i]); } }
        put(u.home,home_,1-smooth(.36,.47,13.797-now.gyr)); put(u.hit,{.317,-.871,.375},0);      // plants on land; where the asteroid struck, on the map of its day
        // The birth of a moon is counted in radii of the body it is born at, from that body: the eye close by keeps its place to the metre.
        const double* more=system+21+8*kBalls; const int host=more[16]>0 ? int(more[19]+.5) : 8; const double* H=system+9+4*host; const double size=std::max(H[3],1e-6); put(u.near,(eye-Vec{H[0],H[1],H[2]})*(1/size),size);
        for(int i=0;i<4;++i) { u.birth[i]=float(more[i]); u.theia[i]=float(more[4+i]); u.tear[i]=float(more[8+i]); u.spot[i]=float(more[12+i]); u.clods[i]=float(more[16+i]); for(int k=0;k<16;++k) u.clod[k][i]=float(more[20+4*k+i]); }
        if(aim[6]>0) { const double r=std::max(aim[10],1e-9); const Vec from_=(eye-Vec{H[0],H[1],H[2]})*(1/size); put(u.rock,(from_-Vec{aim[7],aim[8],aim[9]})*(1/r),aim[10]); }
        for(int i=0;i<4;++i) { u.point[i]=float(aim[11+i]); u.aim[i]=float(i<3 ? aim[15+i] : aim[6]); }
         u.sun[2]=float(std::log2(std::max(dist_,1e-6))); u.world[0]=float((system[13+8*kBalls]+.5)/ages_);
        // Between two keys of the calculation places are mixed by the growth of the waves; before the first one the ways are only shorter.
        int k=0; while(k<keys_-2 && now.a>at_[std::size_t(k+1)]) ++k; double part=0, less=1; if(keys_) { part=(now.growth-grown_[std::size_t(k)])/(grown_[std::size_t(k+1)]-grown_[std::size_t(k)]); if(part<0) { less=std::max(0.,now.growth/grown_[0]); part=0; } part=std::min(part,1.); }
        Vec c; if(galaxies_) { const auto G=std::size_t(galaxies_); c=places_[G*std::size_t(k)+ours_]; c=c+(places_[G*std::size_t(k+1)+ours_]-c)*part; }
        put(u.focus,c,now.a); u.key[0]=float(part); u.key[1]=float(less); u.key[2]=float(k*rows_); u.key[3]=float(rows_);
        // The size of space goes on without an end; the shader takes the part that has not come round yet.
        u.fog[0]=float(std::fmod(std::log2(std::max(now.a,1e-30))+200.,4096.)); u.fog[1]=float(now.fog); u.fog[2]=float(now.relic); u.fog[3]=float(std::fmod(seconds_,4096.));
        u.show[0]=float(now.web); u.show[1]=float(now.galaxy*smooth(.12,1.6,dist_)); u.show[2]=float(now.cloud); u.show[3]=float(now.early); u.more[1]=float(now.gyr); u.more[2]=float(size_[0]); u.more[3]=float(outH)/1080;
        body(now.kelvin*.84,u.cold); body(now.kelvin*1.12,u.hot); u.cold[3]=float(now.kelvin); galaxy(u);
        const auto run=[&](Part p, gfx::TextureHandle a={}, gfx::TextureHandle b={}, gfx::TextureHandle c={}, gfx::TextureHandle d={}) { drawn_[p]=true; dev.setPipeline(pipes_[p]); if(a.valid()) dev.setTexture(0,a); if(b.valid()) dev.setTexture(1,b); if(c.valid()) dev.setTexture(2,c); if(d.valid()) dev.setTexture(3,d); dev.setUniforms(0,&u,sizeof u); };
        const auto dots=[&](std::uint32_t n) { dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,n); };
        const auto into=[&](gfx::TextureHandle t) { gfx::PassDesc p; p.colorTarget=t; p.clearColor[0]=p.clearColor[1]=p.clearColor[2]=0; dev.beginPass(p); };
        const bool webby=keys_ && u.show[0]>.003;
        // Two pictures of one flight: the web in its boxes and the Galaxy in kiloparsecs, each with the camera in its own lengths and at the same place.
        const auto from=[&](bool web) { put(u.view,web ? back*(away() ? far*closest_*tall : far*close_) : home_+back*dist_,2*kLens/h); };
        // On the way out the Galaxy lies as its band is seen from the Earth, so the one opens into the other: its pictures are drawn with the camera turned into its own axes.
        const bool out=away(); const Vec pole{.36,-.48,.80}, middle{.80,.60,0}, third=cross(pole,middle), inner=out ? normalize(home_*-1.) : middle, side=cross(Vec{0,0,1},inner); const auto own=[&](Vec v) { return inner*dot(v,middle)+side*dot(v,third)+Vec{0,0,1}*dot(v,pole); };
        put(u.middle,inner,out ? 1 : 0); u.vast[0]=out ? 1.f : 0.f; u.vast[1]=float(kSeen/std::max(double(size_[0]),1.)); u.vast[2]=float(out ? smooth(.10,.55,far*size_[0]/kSeen) : 0); u.vast[3]=out ? float(galaxies_) : 0.f;
        const Block level=u; const auto lying=[&](bool on) { if(!out) return; float *a[]{u.right,u.up,u.back}; const float* b[]{level.right,level.up,level.back}; for(int i=0;i<3;++i) { const Vec v{b[i][0],b[i][1],b[i][2]}; put(a[i],on ? own(v) : v,b[i][3]); } if(on) put(u.view,home_+own(back)*dist_,2*kLens/h); else from(false); put(u.from,(on ? own(back) : back)*dist_,0); };
        const bool blast=now.bang<6.8; u.pass[2]=float(now.bang); u.pass[3]=float(kAfar*std::clamp(close_,.6,1.25));
        const bool solar=now.solar>.003, all=now.solar>.997 && now.cloud<.003; into(soft_); if((!blast || now.bang>5) && !all) { run(Fog,noise_,pictures_[Relic]); dev.draw(3); } if(blast) { run(Blast,noise_); dev.draw(3); }
        if(solar) { run(all ? Dust : DustOver,noise_); dev.draw(3); }
        if(webby) { from(true);      // the haze between the threads: some of the same points, wide and faint, and the glow of gas around the first stars
            u.pass[0]=1; run(Web,steps_[std::size_t(k)],steps_[std::size_t(k+1)]); dots(tracers_/7); run(Lights,dots_); dots(galaxies_); u.pass[0]=0; if(u.vast[2]>.002f) { run(Edge,noise_,pictures_[Relic]); dev.draw(3); } from(false); }
        dev.endPass();
        into(main_); run(Lift,soft_); dev.draw(3);
        if(webby) { from(true); run(Web,steps_[std::size_t(k)],steps_[std::size_t(k+1)]); dots(tracers_); run(Lights,dots_); dots(galaxies_*(out ? kTimes : 1)); from(false); }
        if(now.bang<.12) { run(White,noise_); dev.draw(3); } if(blast) { run(Sparks); dots(std::uint32_t(q_.sparks)); }
        lying(true); if(u.show[1]>.003f) { run(Stars); dots(std::uint32_t(q_.stars)); run(Host,noise_,pictures_[Disc]); dev.draw(3); }
        if(now.stars>.003 || now.sky>.003) { run(Field); dots(std::uint32_t(q_.field)); } lying(false);
        if(solar) {
            run(Balls,noise_,pictures_[Worlds]); dev.draw(3); if(system[9+4*8+3]>0) { run(system[21+8*kBalls]>-90 ? Birth : Earth,noise_,pictures_[Photo],past_,pictures_[Worlds]); dev.draw(3); }
            if(system[11+8*kBalls]>.003) { run(Grains); dots(std::uint32_t(q_.grains)); }
            // What falls on a second body: the next one is seen to gather from afar while the first is not done.
            if(const double* f=system+kSystem-4; f[2]>.003) { float kept[4]; for(int i=0;i<4;++i) { kept[i]=u.fall[i]; u.fall[i]=float(f[i]); } run(Grains); dots(std::uint32_t(q_.grains)); for(int i=0;i<4;++i) u.fall[i]=kept[i]; }
            if(aim[6]>0) { run(Fall,noise_); dev.draw(3); } }
        dev.endPass();
        // The first drawing of a program holds the page, on a Mac for .2 s to seconds, and one who winds the film came upon several at once. So each draws one point beforehand, one program a picture.
        if(warms_) for(int i=0;i<kParts;++i) { const Part p=Part(i); if(drawn_[i] || ((p==Web || p==Lights || p==Edge) && !keys_)) continue; into(glow_[1]); dev.setViewport({0,0,1,1});
            if(p==Web) run(p,steps_[0],steps_[1]); else if(p==Lights) run(p,dots_); else if(p==Fog || p==Edge) run(p,noise_,pictures_[Relic]); else if(p==Host) run(p,noise_,pictures_[Disc]); else if(p==Balls) run(p,noise_,pictures_[Worlds]); else if(p==Birth || p==Earth) run(p,noise_,pictures_[Photo],past_,pictures_[Worlds]); else run(p,noise_);
            if(p==Sparks || p==Web || p==Lights || p==Stars || p==Field || p==Grains) dots(1); else dev.draw(3); dev.endPass(); break; }
        u.pass[1]=1; into(glow_[0]); run(Blur,main_); dev.draw(3); dev.endPass(); u.pass[1]=2; into(glow_[1]); run(Blur,glow_[0]); dev.draw(3); dev.endPass(); u.pass[1]=3; into(glow_[0]); run(Blur,glow_[1]); dev.draw(3); dev.endPass();
        gfx::PassDesc p; p.colorTarget=screen; p.clearColorEnabled=false; dev.beginPass(p); u.pass[0]=float(over); run(Film,main_,glow_[0]); dev.draw(3); dev.endPass();
    }
    void warm() { warms_=true; }      // every program is built: they may draw their first point
    gfx::TextureHandle screen;      // where the last pass goes instead of the screen, for checks

    void shutdown(gfx::Device& dev) {
        for(auto& p:pipes_) if(p.valid()) dev.destroyPipeline(p);
        for(auto& s:shaders_) if(s.valid()) dev.destroyShader(s);
        for(const auto& t:steps_) if(t.valid()) dev.destroyTexture(t);
        for(const auto& t:{noise_,pictures_[0],pictures_[1],pictures_[2],pictures_[3],past_,dots_,soft_,main_,glow_[0],glow_[1]}) if(t.valid()) dev.destroyTexture(t);
        if(quad_.valid()) dev.destroyBuffer(quad_);
        *this=Cosmos{};
    }

    static constexpr double kLens=.3249;        // tangent of half the height
    static constexpr double kScene=.3202;       // that of the scene of the world, Course::kLens
    static constexpr double kBeside=1.2;        // the look goes no farther from the middle
    static constexpr double kAfar=10;           // from the camera to the point the film begins with; the size of the blast is counted in the same lengths
    static constexpr double kSeen=13866;        // megaparsecs of today the relic light has come to us from: SEEN of cosmos.js
    static constexpr std::uint32_t kTimes=8;    // so many times the galaxies of the web are drawn on the way out, in boxes farther and farther off
    /// The last flight, from the Earth to all that can be seen: outwards() of cosmos.js tells it by near 9 in our day; on the way into the Galaxy the cloud is as far for a while, nine billion years after the beginning.
    bool away() const { return now.lead>.5 && now.near>8 && now.gyr>12; }
    static constexpr double kBirth=9.23;        // the Sun, billions of years after the beginning

private:
    enum Part { Fog, Blast, White, Sparks, Web, Lights, Edge, Host, Stars, Field, Dust, DustOver, Balls, Earth, Birth, Fall, Grains, Lift, Blur, Film, kParts };
    static constexpr int kWide=512, kSats=8; static constexpr std::size_t kKeys=8;
    struct Block { float right[4], up[4], back[4], view[4], focus[4], key[4], fog[4], show[4], more[4], cold[4], hot[4], disc[4], form[4], pass[4], sats[kSats][4], ways[kSats][4], eye[4], sky[4], sun[4], fall[4], world[4], late[4], home[4], hit[4], ball[kBalls][4], mood[kBalls][4], near[4], birth[4], theia[4], tear[4], spot[4], clods[4], clod[16][4], rock[4], point[4], aim[4], from[4], middle[4], vast[4]; };
    CosmosQuality q_; std::array<bool,kParts> drawn_{}; bool warms_=false; bool on_=false, homing_=false; std::string error_; double seconds_=0, held_=99, yaw_=.6, pitch_=.35, close_=1, closer_=1, closest_=1, side_=0, tip_=0, round_=0, dist_=1, beside_[2]{0,0}, wide_[2]{kLens,kLens};      // beside_: how far from the middle of the picture the thing looked at stands, tangents
    Vec home_{0,0,0}; int ages_=1; Mark sun_;
    gfx::ShaderHandle shaders_[kParts]; gfx::PipelineHandle pipes_[kParts]; gfx::BufferHandle quad_; gfx::TextureHandle noise_, pictures_[kPictures], past_, dots_, soft_, main_, glow_[2]; std::array<gfx::TextureHandle,kKeys> steps_{};
    std::array<float,kKeys> at_{}, grown_{}; float size_[2]{1,1}; int keys_=0, rows_=1, w_=0, h_=0; std::uint32_t tracers_=0, galaxies_=0; std::vector<Vec> places_; std::vector<float> lights_; std::size_t ours_=0;

    static void put(float* o, Vec v, double w) { o[0]=float(v.x); o[1]=float(v.y); o[2]=float(v.z); o[3]=float(w); }
    static Vec near(Vec v) { return {v.x-std::round(v.x),v.y-std::round(v.y),v.z-std::round(v.z)}; }
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static gfx::TextureHandle texture(gfx::Device& dev, int w, int h, gfx::PixelFormat f, const void* data, const char* name, bool levels=false, bool round=false) {
        gfx::TextureDesc d; d.width=w; d.height=h; d.format=f; d.filter=f==gfx::PixelFormat::RGBA32F ? gfx::Filter::Nearest : gfx::Filter::Linear; d.mipmaps=levels; d.repeat=round; d.data=data; d.label=name; return dev.createTexture(d);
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
        const double turn=-2.35-(t-kBirth)*1.1; const Vec at{8.15*std::cos(turn),8.15*std::sin(turn),0}; sun_={}; if(now.galaxy<.5 || now.lead>0 || t<kBirth-.03) return;
        const Vec back{u.back[0],u.back[1],u.back[2]}, v=at-(home_+back*dist_); const double z=-dot(v,back); if(z<=0) return; sun_.x=float(.5+.5*dot(v,{u.right[0],u.right[1],u.right[2]})/(z*u.right[3])); sun_.y=float(.5-.5*dot(v,{u.up[0],u.up[1],u.up[2]})/(z*u.up[3])); sun_.strength=float(smooth(kBirth-.03,kBirth+.1,t)*(1-now.cloud));
    }

    static constexpr const char* kBlock=R"(layout(std140) uniform U0 { vec4 uRight,uUp,uBack,uView,uFocus,uKey,uFog,uShow,uMore,uCold,uHot,uDisc,uForm,uPass,uSats[8],uWays[8],uEye,uSky,uSun,uFall,uWorld,uLate,uHome,uHit,uBall[20],uMood[20],uNear,uBirth,uTheia,uTear,uSpot,uClods,uClod[16],uRock,uPoint,uAim,uFrom,uMiddle,uVast; };
vec4 seat(vec3 w){ return vec4(dot(w,uRight.xyz)/uRight.w,dot(w,uUp.xyz)/uUp.w,0.,-dot(w,uBack.xyz)); }
)";
    static constexpr const char* kFull="out vec2 vUv; void main(){ vUv=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(vUv*2.-1.,0.,1.); }\n";
    static constexpr const char* kRay="out vec3 vD; void main(){ vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.; vD=uRight.xyz*q.x*uRight.w+uUp.xyz*q.y*uUp.w-uBack.xyz; gl_Position=vec4(q,0.,1.); }\n";
    static constexpr const char* kNoise="#define NOISE\nuniform highp sampler3D tex0; uniform sampler2D tex1;\nfloat ns(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return textureLod(tex0,(i+f+.5)/64.,0.).r; }\n";

    // The sky from inside the Galaxy: its band, brighter towards the middle, with dark dust along it. The stars themselves are points of kFieldV.
    static constexpr const char* kSkyF=R"(
const vec3 kPole=vec3(.36,-.48,.80), kMiddle=vec3(.80,.60,0.);
#ifdef NOISE
vec3 milky(vec3 d){ float b=dot(d,kPole), m=max(dot(d,kMiddle),0.), wob=ns(d*3.1+4.)*.6+ns(d*8.3)*.4, wide=.13+.10*m*m; float band=exp(-pow(abs(b+.10*(wob-.5))/wide,1.6)), dust=smoothstep(.42,.66,ns(d*6.+vec3(9.,2.,5.))*.55+ns(d*15.)*.30+ns(d*33.)*.15)*exp(-b*b*160.);
  vec3 c=mix(vec3(.013,.018,.034),vec3(.034,.027,.022),m*m*m)*band*(.30+1.1*wob)*(1.+1.1*m*m*m)*(.25+.75*ns(d*21.+2.)+.65*ns(d*47.+6.)); return c*(1.-.82*dust)+vec3(.0012,.0017,.0036); }
#endif
)";
    // Stars. The first third is the sky for good. The others stand around the place the camera goes to, in cubes each half as large as the one before it, so there are always some to fly past.
    // A cube keeps its fifth of the points for as long as it is seen: on the way in the largest, faded out by then, becomes the smallest, and no star changes its place.
    static constexpr const char* kFieldV=R"(
out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; } float part(uint x){ return float(x>>8)/16777216.; }
void main(){ int i=gl_InstanceID; bool sky=i%3==0; uint h=mixed(uint(i)*7u+3u); float oct=0., f=0.;
  if(!sky){ float base=floor(uSun.z); f=uSun.z-base; oct=mod(float((i/3)%5)-base,5.); h=mixed(uint(i)*7u+3u+uint(int(base+oct)+64)*7919u); }
  vec4 a,b; for(int n=0;n<4;++n){ a[n]=part(h); h=mixed(h+1u); b[n]=part(h); h=mixed(h+1u); }
  float big=pow(b.x,sky?11.:7.), k; vec3 w; if(sky){ float z1=a.x*2.-1., p=a.y*6.2831853; vec3 d=vec3(sqrt(1.-z1*z1)*vec2(cos(p),sin(p)),z1); if(a.z<.55)d=normalize(d-kPole*dot(d,kPole)*(1.-.22*a.w)); w=uMiddle.w>.5?uMiddle.xyz*dot(d,kMiddle)+cross(vec3(0.,0.,1.),uMiddle.xyz)*dot(d,cross(kPole,kMiddle))+vec3(0.,0.,dot(d,kPole)):d; k=uSky.z*(.10+2.6*big); }
  else { float L=exp2(floor(uSun.z)+oct-.6); vec3 p=(a.xyz-.5)*2.*L; p.z*=min(1.,.32/L); w=p-uFrom.xyz; float e=oct-f; k=uSky.y*(.10+2.0*big)*smoothstep(-.6,.6,e)*smoothstep(4.,3.,e)*smoothstep(1.,.75,length(p.xy)/L); }
  float z=-dot(w,uBack.xyz); vec3 d=normalize(w);
  // The cloud stands before most of them, and its edge is not sharp.
  if(uShow.z>.01){ float g=acos(clamp(dot(d,-uBack.xyz),-1.,1.)), G=asin(min(1.45/max(uSky.x,1.46),1.)); k*=1.-uShow.z*smoothstep(1.05,.62,g/G); }
  if(k<.004||z<=0.){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
  vec3 c=mix(vec3(1.25,.78,.48),vec3(.62,.80,1.35),smoothstep(.15,.85,b.y)); float r=.62+1.5*big, wide=max(r,1.), s=uView.w*z*wide;      // a point under a pixel wide would flash and step from pixel to pixel as it moves
  vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.; vC=c*k*(r/wide); gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    // The disc the planets come from, lengths as in system() of cosmos.js: gas and dust around the young Sun, wound by its turning, with a gap where a planet has gathered.
    static constexpr const char* kDustF=R"(
in vec3 vD; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vD), e=uEye.xyz, c, L=vec3(0.); float T=1., m=-dot(e,d), h2=dot(cross(e,d),cross(e,d)), R=uBall[0].w, sun=uMood[0].x;
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uFog.w*37.), dust=uSun.x;
  if(dust>.004){ const float far=42.; float H=2.7, A=max(dot(d.xy,d.xy),1e-6), B=dot(e.xy,d.xy), Q=B*B-A*(dot(e.xy,e.xy)-far*far), z=abs(d.z)<1e-5?1e-5:d.z, a=(-H-e.z)/z, b=(H-e.z)/z, t0=max(min(a,b),0.), t1=max(a,b);
    if(Q>0.){ t0=max(t0,(-B-sqrt(Q))/A); t1=min(t1,(-B+sqrt(Q))/A); // steps crowd where the ray crosses the plane, for there the dust is
      float mid=clamp(-e.z/z,t0,t1), half_=max(mid-t0,t1-mid); float cyc=uSun.w*.045;
      if(t1>t0) for(int i=0;i<DUST;++i){ float x=(float(i)+j)/float(DUST)*2.-1., x2=x*(.12+.88*x*x), t=mid+half_*x2, s=half_*(.12+2.64*x*x)*2./float(DUST); if(t<t0||t>t1)continue; vec3 p=e+d*t; float r=length(p.xy); if(r>far||r<.8)continue; float up=p.z/(.05*r+.03);
        float slab=exp(-up*up)*smoothstep(uSun.y*.72,uSun.y*1.25,r)*smoothstep(far,far*.62,r); if(slab<.002)continue;
        for(int n=1;n<9;++n){ float w=uBall[n].w>0.?smoothstep(.05,.9,uMood[n].x):0.; float ro=length(uBall[n].xy), g=(r-ro)/(.30+.040*ro+.5*step(12.,ro)*step(ro,20.)); slab*=1.-.90*w*exp(-g*g); }
        // Two turned copies of the pattern take turns, so the inner lanes, which run faster, never wind up without an end.
        float n=0.; for(int q=0;q<2;++q){ float u=fract(cyc+.5*float(q)), an=-(u-.5)*70./pow(r+2.,1.5); vec2 y=mat2(cos(an),sin(an),-sin(an),cos(an))*p.xy; float win=2.6*log(r+1.); y=mat2(cos(win),sin(win),-sin(win),cos(win))*y; float cell=1.+.12*r; n+=(1.-abs(2.*u-1.))*(mix(ns(vec3(y*(3.2/cell),p.z*.8+float(q)*19.)),.5,smoothstep(.45,1.5,s*3.2/cell))*.6+mix(ns(vec3(y*(8./cell),3.+p.z*2.+float(q)*7.)),.5,smoothstep(.45,1.5,s*8./cell))*.4); }
        n=mix(n*.8+.2*ns(vec3(r*2.6,3.,7.)),n*.25+.75*mix(ns(vec3(log(r)*6.5,2.,3.)),.5,smoothstep(.35,1.3,s*6.5/r)),1.-.6*smoothstep(11.,16.,uSun.w)); float dens=slab*(.18+2.3*smoothstep(.34,.72,n))*4.2/(r+3.), al=1.-exp(-dens*dust*s*1.15); 
        vec3 light=mix(mix(vec3(1.45,.78,.36),vec3(.92,.50,.30),smoothstep(2.,9.,r)),vec3(.30,.30,.42),smoothstep(9.,30.,r))*(2.6/(1.+.16*r)+2.6/(1.+r*r*.3))*(.35+.65*sun)*.30; L+=T*al*light*(.40+.60*n); T*=1.-al*.85; if(T<.03)break; } } }
#ifdef OVER
  c=L;      // what is behind it, the cloud or the sky, is there already
#else
  c=L+T*milky(d);
#endif
  // The glare of the Sun, and behind a planet none.
  float off=sqrt(h2), hid=0.; if(m>0.){ for(int n=1;n<11;++n){ float r=uBall[n].w; if(r<=0.)continue; vec3 v=uBall[n].xyz-e; float w=dot(v,normalize(-e)); if(w>0.&&w<length(e)) hid=max(hid,smoothstep(1.05,.9,length(v-normalize(-e)*w)/r)); } }
  float ang=off/max(length(e),.1), lone=1.-smoothstep(9.5,15.5,log(max(length(e),1.))), near=ang*(uVast.x>.5?pow(max(length(e)/250.,1.),.33):1.);      // on the way out its glare draws together, and from the stars it is a star itself
  if(m>0.) c+=smoothstep(0.,.45,m/max(length(e),.1))*(1.-hid)*sun*vec3(1.,.80,.52)*(R*R*.16/(h2+R*R*.35)+(.0006/(near*near+.0008)*.8+.05*exp(-near*6.))*lone+(1.-lone)*.000012/(ang*ang+.000006));
#ifdef OVER
  o=vec4(c*uSky.w,(1.-T)*uSky.w); }
#else
  o=vec4(c*uSky.w,uSky.w); }
#endif
)";
    /// Melted rock and fire: dark red from .12, orange, yellow, white from 1.7.
    static constexpr const char* kHot="vec3 hotly(float x){ return vec3(1.55,.36,.055)*smoothstep(.12,.70,x)+vec3(1.05,.85,.36)*smoothstep(.55,1.15,x)+vec3(.30,.55,.75)*smoothstep(1.05,1.7,x); }\n";
    // Clods a moon comes from: lumps of melted rock with a skin, drawn into each other where they touch. Lengths in sizes of the body they go round.
    static constexpr const char* kClods=R"(
float fbm(vec3 p){ return ns(p)*.5+ns(p*2.1+7.)*.27+ns(p*4.3+3.)*.15+ns(p*8.7+11.)*.08; }
float meet(float a,float b,float k){ float h=max(k-abs(a-b),0.)/k; return min(a,b)-h*h*k*.25; }
int kin[4]; int kins=0; float reach=0.;
// Our Moon is the first clod: her own weight draws her round, lumps_ 1..0, and her skin lies as on the ball she becomes (kBallsF).
float lumps_=1.; mat3 own_=mat3(1.);
void hers(){ vec3 z=vec3(.07987,-.05990,.99500), x=normalize(cross(vec3(.12,.99,.02),z)), y=cross(z,x); float s=sin(uMood[9].w), k=cos(uMood[9].w); own_=mat3(k*x+s*y,-s*x+k*y,z); }
// Which clods the ray comes near, at most four, and where the first may begin.
float gather(vec3 e,vec3 d){ float t=1e9; kins=0; reach=0.; for(int i=0;i<16;++i){ if(float(i)>=uClods.x)break; vec4 L=uClod[i]; if(L.w<=1e-5)continue; vec3 v=e-L.xyz; float m=dot(v,d), q=dot(v,v)-m*m, r=L.w*1.32+uClods.z; if(m>0.||q>r*r)continue; float w=sqrt(r*r-q); t=min(t,-m-w); reach=max(reach,-m+w); if(kins<4)kin[kins++]=i; } return t; }
float clod(vec3 p,out float who){ float d=1e9; who=0.; for(int k=0;k<kins;++k){ int i=kin[k]; vec4 L=uClod[i]; vec3 q=p-L.xyz; float r=length(q); if(r>L.w*1.6+uClods.z*2.){ d=min(d,r-L.w*1.3); continue; } vec3 a=q/L.w; float x=.74+.52*ns(a*1.15+float(i)*7.3)+.09*ns(a*4.1+float(i)); if(i==0&&uClods.w>7.5)x=mix(1.,.74+.52*ns(a*own_*1.15)+.09*ns(a*own_*4.1),lumps_); x=r-L.w*x; if(x<d)who=float(i); d=d>1e8?x:meet(d,x,uClods.z); } return d; }
// What runs round a body from one place, up to the angle `run` by now; a second turn lies over the first, so no edge stands where it began.
float round_(float an,float run){ float s=0.; for(int i=0;i<4;++i){ float x=an+float(i)*6.2831853; s+=smoothstep(run,run-1.2,x)*smoothstep(-.1,.5,x); } return min(s,1.); }
// Dark skin with cracks that glow; `heat` 1 melted, 0 cold.
vec3 rind(vec3 b,vec3 n,vec3 l,float heat,float seed){ vec3 y=b*mix(2.6,1.35,smoothstep(.5,1.,heat))+seed*5.1; float f=fbm(y*1.7), vein=pow(1.-abs(ns(y*1.5+(ns(y*2.)-.5)*1.2)*2.-1.),7.)+.6*pow(1.-abs(ns(y*4.1+3.)*2.-1.),8.); return mix(vec3(.010,.0085,.0075),vec3(.062,.049,.041),f)*(.45+1.1*ns(y*7.))*max(dot(n,l),0.)*1.3+hotly(heat*(.10+1.05*vein+.70*smoothstep(.60,.36,f)))*(.15+.85*heat); }
)";
    // The Sun, the planets and the Moon: balls. One that gathers is rough and glows where stones strike it; whole it wears the map of today (worlds.webp).
    static constexpr const char* kBallsF=R"(
in vec3 vD; layout(location=0) out vec4 o;
vec3 hash3(float n){ return fract(sin(vec3(n,n+1.7,n+3.1)*vec3(127.1,311.7,74.7))*43758.5453); }
vec3 map(int cell,vec3 n,float lod){ vec2 u=vec2(atan(n.y,n.x)/6.2831853+.5,acos(clamp(n.z,-1.,1.))/3.14159265); float pad=exp2(lod)*.5/512.; vec3 c=textureLod(tex1,vec2(u.x,(float(cell)+clamp(u.y,pad,1.-pad))/13.),lod).rgb; return c*c*(.35+.65*c); }
// Glowing spots of blows: they flare and go out.
float blows(vec3 n,float T,float many){ float s=0.; for(int i=0;i<7;++i){ float q=T*.55+float(i)*.37, id=floor(q)+float(i)*31., a=fract(q); if(hash3(id+5.).x>many)continue; vec3 h=normalize(hash3(id)*2.-1.); float g=acos(clamp(dot(n,h),-1.,1.)); s+=exp(-g*g/(.012+.05*a))*exp(-a*4.)*2.2+exp(-pow((g-a*.55)/.05,2.))*exp(-a*6.)*.5; } return s; }
void main(){ vec3 d=normalize(vD), e=uEye.xyz; float px=uView.w, best=1e9, cover=0.; int hit=-1; vec3 at=vec3(0.);
  for(int i=0;i<20;++i){ float R=uBall[i].w; if(R<=0.||i==8)continue; vec3 v=e-uBall[i].xyz; vec3 off=cross(v,d); float m=dot(v,d), q=dot(off,off); if(m>0.||q>R*R*1.5)continue; float h=sqrt(max(q,0.)), w=px*-m, seen=i>0?smoothstep(.01,.35,R/max(w,1e-9)):1.; if(i>17) R*=.72+.56*ns((v+d*-m)/R*1.1+float(i)*3.7); float a=clamp((R-h)/w+.5,0.,1.)*seen; if(a<=0.)continue; float t=-m-sqrt(max(R*R-q,0.)); if(t<best){ best=t; hit=i; cover=a; at=v+d*t; } }
  // Clods of moons to come; those of our Moon are in kBirthF.
  float who=0.; vec3 cn=vec3(0.); if(uClods.x>0.&&uClods.w<7.5){ float R=uNear.w, t=gather(uNear.xyz,d); if(kins>0&&t*R<best){ float g=0.,w; for(int i=0;i<40;++i){ g=clod(uNear.xyz+d*t,w); if(g<px*t*.6||t>reach)break; t+=g*.85; } if(g<px*t*1.2&&t*R<best){ vec3 p=uNear.xyz+d*t; clod(p,who); vec2 E=vec2(1.,-1.)*uClod[int(who+.5)].w*.03; float w1; cn=normalize(E.xyy*clod(p+E.xyy,w1)+E.yyx*clod(p+E.yyx,w1)+E.yxy*clod(p+E.yxy,w1)+E.xxx*clod(p+E.xxx,w1)); best=t*R; hit=30; cover=1.; at=p; } } }
  // The rings of Saturn, once it stands.
  vec3 ringC=vec3(0.); float ringA=0., ringT=1e9; { float R=uBall[2].w, on=smoothstep(.62,1.,uMood[2].x); if(on>0.&&R>0.){ vec3 ax=normalize(vec3(.03,.42,.905)), v=e-uBall[2].xyz; float dn=dot(d,ax), t=-dot(v,ax)/dn; if(t>0.){ vec3 p=v+d*t; float r=length(p)/R, fine=ns(vec3(r*38.,1.,1.))*.6+ns(vec3(r*110.,5.,1.))*.4;
      float a=smoothstep(1.24,1.30,r)*smoothstep(2.28,2.24,r)*mix(.35,.95,smoothstep(1.48,1.56,r))*(1.-.92*smoothstep(1.94,1.96,r)*smoothstep(2.04,2.02,r))*(.55+.6*fine)*mix(1.,.65,smoothstep(2.03,2.06,r)); if(a>0.){ vec3 l=normalize(-uBall[2].xyz); float sh=length(cross(p,l))/R, lit=dot(p,l)<0.?smoothstep(.97,1.03,sh):1.; ringC=vec3(.95,.84,.68)*(.25+.75*fine)*lit*.62; float seed_=ns(vec3(r*13.,3.,7.))*.55+ns(p/R*3.1+vec3(uSun.w*.4))*.45; ringA=clamp(a,0.,1.)*smoothstep(seed_*1.1-.05,seed_*1.1+.35,on*1.5); ringT=t; } } } }
  // The disc the moons of a planet gather in: gas and dust, a lane is empty where a moon goes.
  vec3 discC=vec3(0.); float discA=0., discT=1e9; if(uFall.w>1.5&&uFall.w<2.5){ int f=int(uFall.x+.5); float R=uBall[f].w; vec3 ax=normalize(f==2?vec3(.03,.42,.905):vec3(.10,-.07,1.)), v=e-uBall[f].xyz; float t=-dot(v,ax)/dot(d,ax); if(t>0.&&R>0.){ vec3 p=v+d*t; float r=length(p)/R; if(r<6.&&r>1.){ float w=uSun.w*2.2/pow(r,1.5), wind=5.*log(r), cw=cos(w+wind), sw=sin(w+wind); vec3 q=vec3(cw*p.x+sw*p.y,cw*p.y-sw*p.x,0.)/R; float n=ns(vec3(q.xy*1.5,r*1.3))*.55+ns(vec3(q.xy*4.,3.+r*3.))*.45, a=smoothstep(1.05,1.5,r)*smoothstep(f==5?4.4:5.6,2.6,r)*(.25+1.1*smoothstep(.3,.75,n));
      for(int i=f==1?11:f==2?15:18;i<(f==1?15:f==2?16:20);++i) if(uBall[i].w>0.){ float g=(r-length(uBall[i].xyz-uBall[f].xyz)/R)/.30; a*=1.-.94*smoothstep(0.,.6,uMood[i].x)*exp(-g*g); }
      if(f==5){ vec3 e1=normalize(cross(vec3(.12,.99,.02),ax)), e2=cross(ax,e1); float an=mod(atan(dot(p,e2),dot(p,e1))-uBirth.z+.4,6.2831853), run=uSpot.w*3.4/pow(r,.8); a*=mix(round_(an,run),1.,smoothstep(2.2,3.6,uSpot.w)); }
      vec3 l=normalize(-uBall[f].xyz); float sh=length(cross(p,l))/R, lit=dot(p,l)<0.?smoothstep(.95,1.05,sh):1.; discC=(vec3(.62,.46,.33)*lit*.55+vec3(1.3,.48,.14)*exp(-(r-1.)*1.7)*(f==5?.2:.8))*(.5+.8*n); float seed_=ns(vec3(r*9.,3.,7.))*.5+ns(q*2.3)*.5; discA=clamp(a*(f==5?.45*uFall.z:.62*smoothstep(seed_*.75,seed_*.75+.45,uFall.z*1.2)),0.,1.)*smoothstep(.0,.06,abs(dot(d,ax))); discT=t; } } }
  // The rings of the young Sun: sharp lanes round it in the plane the planets stand in, so what is nearer than the Sun passes before it. The haze over them is kDustF.
  vec3 sunC=vec3(0.); float sunA=0., sunT=1e9; if(uSun.x>.004&&abs(d.z)>1e-4){ float t=-e.z/d.z, hole=uSun.y; vec3 p=e+d*t; float r=length(p.xy); if(t>0.&&r>hole*.9&&r<41.){ float l=log(r), fat=px*t/max(abs(d.z),.05)/r;
      float w=uSun.w*2.4/pow(r+.6,1.5)+3.*l, cw=cos(w), sw=sin(w); vec2 q=vec2(cw*p.x+sw*p.y,cw*p.y-sw*p.x)/r; float clump=ns(vec3(q*2.2,l*5.))*.6+ns(vec3(q*6.,l*11.+4.))*.4;
      float wide=ns(vec3(l*6.5,2.,3.)), mid=ns(vec3(l*23.,5.,1.)), fine=mix(ns(vec3(l*85.,1.,6.)),.5,smoothstep(.003,.012,fat)), k=wide*.45+mid*.33+fine*.22+(clump-.5)*.22;
      float a=smoothstep(hole*.97,hole*1.06,r)*smoothstep(41.,20.,r)*(.10+1.05*smoothstep(.36,.62,k)); for(int i=1;i<9;++i){ float ro=length(uBall[i].xy), g=(r-ro)/(.10+.032*ro); a*=1.-.93*(i==8?1.:smoothstep(-6.,8.,uSun.w))*exp(-g*g*g*g); }
      float edge=exp(-(r/hole-1.)*5.); vec3 lit=mix(mix(vec3(1.50,.92,.48),vec3(.95,.56,.34),smoothstep(2.5,9.,r)),vec3(.34,.33,.44),smoothstep(9.,30.,r))*(.20+2.0/(1.+r*.30))*(.35+.65*uMood[0].x)*(.45+.85*k)*.62+vec3(2.2,1.45,.75)*edge*.55*uMood[0].x;
      sunC=lit; sunA=clamp(a,0.,1.)*.9*smoothstep(0.,.05,abs(d.z))*smoothstep(0.,.25,uSun.x)*mix(1.,.30,smoothstep(11.,16.,uSun.w))*smoothstep(.4,2.,t); sunT=t; } }
  if(hit<0&&ringA<=0.&&discA<=0.&&sunA<=0.&&!(uClods.w>4.5&&uClods.w<5.5)){ o=vec4(0.); return; } vec3 c=vec3(0.); float al=cover;
  if(hit==0){ vec3 n=at/uBall[0].w; float mu=max(-dot(n,d),0.), T=uSun.w, young=uMood[0].y, g=fbm(n*9.+vec3(0.,0.,T*.10))*.6+ns(n*42.+vec3(T*.3,0.,0.))*.4, spot=smoothstep(.62,.72,ns(n*4.3+vec3(T*.02)))*.5*smoothstep(.62,.7,ns(n*13.)); float lane=pow(1.-abs(ns(n*9.+(ns(n*4.)-.5)*3.+vec3(T*.07))*2.-1.),4.);
    vec3 hot=mix(vec3(1.5,.52,.16),vec3(1.45,1.06,.62),uMood[0].x*(1.-.55*young)); c=hot*(.42+1.9*g*g*g+.45*lane*(.3+young))*(.30+.70*pow(mu,.6))*(1.-spot)*(.25+.95*uMood[0].x)*1.15;  }
  else if(hit==30){ int i=int(who+.5); vec3 l=normalize(-uBall[int(uClods.w+.5)].xyz); float sh=length(cross(at,l)), lit=dot(at,l)<0.?smoothstep(.97,1.03,sh):1.; c=rind((at-uClod[i].xyz)/uClod[i].w,cn,l*(.15+.85*lit),uClods.y,float(i)); }
  else if(hit>0){ vec4 M=uMood[hit]; vec3 C=uBall[hit].xyz, n=at/uBall[hit].w, l=normalize(-C); int cell=int(M.z+.5); bool gas=hit<=4, theia=hit==10; int host=hit<11?-1:hit<15?1:hit==15?2:hit<18?4:5;
    // Its own axes: a tilt of its own for each, then the turning.
    float tilt=hit==1?.054:hit==2?.466:hit==3?1.62:hit==4?.494:hit==5?.44:hit==9?.1:.03; vec3 z=hit==2?normalize(vec3(.03,.42,.905)):vec3(sin(tilt)*.8,-sin(tilt)*.6,cos(tilt)), x=normalize(cross(vec3(.12,.99,.02),z)), y=cross(z,x); float s=sin(M.w), k=cos(M.w); vec3 b=vec3(dot(n,x),dot(n,y),dot(n,z)); b=vec3(k*b.x+s*b.y,-s*b.x+k*b.y,b.z);
    float lod=max(log2(px*best/uBall[hit].w*163.),0.); vec3 whole; if(M.z<-4.5) whole=vec3(.21,.18,.155)*(.7+.6*ns(b*5.)); else if(M.z<-3.5) whole=vec3(.52,.44,.40)*(.65+.7*fbm(b*3.)); else if(M.z<-2.5) whole=vec3(.76,.37,.085)*(.93+.12*ns(vec3(b.xy*1.5,b.z*5.))); else if(M.z<-.5){ float w=fbm(vec3(b.xy*2.2,b.z*5.5)+ns(b*2.5+vec3(M.w))*1.1); whole=mix(vec3(.60,.45,.25),vec3(1.0,.86,.60),smoothstep(.34,.66,w))*.92; } else whole=map(cell,b,max(lod,5.5*(1.-smoothstep(.50,1.,M.x))))*(hit==9?1.5:hit==6?1.5:hit>10?1.35:1.25); if(hit==5)whole*=1.2; if(hit==7)whole*=vec3(1.03,1.10,1.45);      // the clouds of Venus are nearly white, as in the scene of today
    float rough=fbm(b*3.2+float(hit)*5.), done=theia?.75:smoothstep(gas?.35:.60,1.,M.x)*(1.-(hit>8?.92:.5)*M.y); vec3 raw; float glow=0.;
    if(gas){ float w=ns(vec3(b.xy*1.4,b.z*7.)+ns(b*3.+vec3(M.w*1.5))*1.3)*.6+ns(vec3(b.xy*3.,b.z*17.))*.4; raw=mix(vec3(.30,.17,.10),vec3(.95,.62,.38),smoothstep(.30,.68,w)); glow=M.y*M.y*.32*smoothstep(.50,.78,w); }
    else { raw=mix(vec3(.10,.085,.075),vec3(.34,.28,.23),rough); }
    // A bump where the light grazes: lumps of what has just fallen.
    vec3 nb=n; if(!gas){ float E=.02, h0=rough; vec3 g=vec3(fbm((b+vec3(E,0.,0.))*3.2+float(hit)*5.),fbm((b+vec3(0.,E,0.))*3.2+float(hit)*5.),fbm((b+vec3(0.,0.,E))*3.2+float(hit)*5.))-h0; g=vec3(k*g.x-s*g.y,s*g.x+k*g.y,g.z); nb=normalize(n-(x*g.x+y*g.y+z*g.z)/E*.16*(1.-done)*(hit==9?1.-M.y:1.)); }
    float day=max(dot(nb,l),0.);
    // Shadows: of the planet on its moon, of its moons on the planet.
    if(host>0&&hit!=17){ vec3 p=uBall[hit].xyz+at-uBall[host].xyz; if(dot(p,l)<0.) day*=smoothstep(.97,1.03,length(cross(p,l))/uBall[host].w); } if(hit==1||hit==2) for(int i=hit==1?11:15;i<(hit==1?15:16);++i) if(uBall[i].w>0.){ vec3 p=uBall[hit].xyz+at-uBall[i].xyz; if(dot(p,l)<0.) day*=1.-.92*smoothstep(1.12,.88,length(cross(p,l))/uBall[i].w); }
    float soft=smoothstep(-.12,.35,dot(n,l)); vec3 body=mix(raw,whole,done); c=body*(gas?mix(day,soft*day,.5):day)*1.0; c+=body*vec3(.010,.013,.022);
    if(!gas){ vec3 bb=b+(ns(b*4.+9.)-.5)*.35; float vein=pow(1.-abs(ns(bb*4.+float(hit))*2.-1.),14.)+.5*pow(1.-abs(ns(bb*10.+3.)*2.-1.),12.), melt=smoothstep(.62,.80,rough+.12*vein); glow=M.y*(.75*vein*(.3+smoothstep(.40,.62,rough))+.8*melt); }
    float bl=(M.y>.02&&!gas)?blows(b,uSun.w,.85)*M.y:0.; c=mix(c,vec3(0.),min(glow*.5,.7)); c+=vec3(1.7,.50,.10)*glow+vec3(2.6,1.5,.65)*bl+vec3(1.7,.50,.10)*glow*glow*.35;
    if(hit==5&&uSpot.w>0.&&uSpot.w<7.){ float t=uSpot.w, g=acos(clamp(dot(n,uSpot.xyz),-1.,1.)); c+=hotly(1.7*exp(-t*.55)*exp(-g*g/(.05+.05*t)))+vec3(2.2,1.2,.5)*exp(-pow((g-t*.8)/(.05+.06*t),2.))*exp(-t*1.4)*.8; }
    if(hit==9) c=mix(c,rind(b,nb,l*(day>0.?1.:0.),.08+.30*M.y,3.),smoothstep(.12,.55,M.y));
    float rim=pow(1.-max(-dot(n,d),0.),3.); vec3 air=hit==1?vec3(.55,.42,.30):hit==2?vec3(.60,.50,.30):hit==3?vec3(.30,.62,.70):hit==4?vec3(.18,.38,.95):hit==5?vec3(.40,.24,.14):hit==7?vec3(.85,.72,.42):hit==15?vec3(1.1,.62,.26):vec3(0.); c+=air*rim*soft*done*.40;
    // The shadow of the rings on Saturn.
    if(hit==2){ vec3 ax=vec3(.03,.42,.905); ax=normalize(ax); float dn=dot(l,ax), t=-dot(at,ax)/dn; if(t>0.){ float r=length(at+l*t)/uBall[2].w; c*=1.-.65*smoothstep(1.24,1.3,r)*smoothstep(2.28,2.24,r)*(1.-.9*smoothstep(1.94,1.96,r)*smoothstep(2.04,2.02,r))*smoothstep(.75,1.,M.x); } } }
  // The night side of a body that is but a dot is lost in the sky and in the glare of the Sun: no black speck stands there.
  if(hit>0&&hit<30) al*=1.-(1.-smoothstep(.008,.02,uBall[hit].w/best))*(1.-smoothstep(.02,.06,max(c.r,c.b)));
  if(ringA>0.){ if(hit>=0&&ringT>best){ c=c*al+ringC*ringA*(1.-al); al=al+ringA*(1.-al); } else { c=ringC*ringA+c*al*(1.-ringA); al=ringA+al*(1.-ringA); } } else c*=al;
  if(discA>0.){ if(al>0.&&discT>min(best,ringA>0.?ringT:1e9)){ c+=discC*discA*(1.-al); al+=discA*(1.-al); } else { c=discC*discA+c*(1.-discA); al=discA+al*(1.-discA); } }
  if(sunA>0.){ if(al>0.&&sunT>best){ c+=sunC*sunA*(1.-al); al+=sunA*(1.-al); } else { c=sunC*sunA+c*(1.-sunA); al=sunA+al*(1.-sunA); } }
  if(uClods.w>4.5&&uClods.w<5.5&&uSpot.w>0.&&uSpot.w<3.){ vec3 v=uNear.xyz-uSpot.xyz*1.1; float b=-dot(v,d), k=dot(v,v)-b*b; if(b>0.) c+=vec3(1.6,.95,.48)*exp(-uSpot.w*2.2)*.05/(k+.02)*exp(-k*1.5); }
  o=vec4(c*uSky.w,al*uSky.w); }
)";
    // The Earth from melted rock to the photograph of today. Land of the past: past.webp, ages under each other; its colours follow from height and latitude and are drawn.
    static constexpr const char* kEarthF=R"(
in vec3 vD; layout(location=0) out vec4 o; uniform highp sampler3D tex2; uniform sampler2D tex3;
float fbm(vec3 p){ return ns(p)*.5+ns(p*2.1+7.)*.27+ns(p*4.3+3.)*.15+ns(p*8.7+11.)*.08; }
float metres(vec2 u){ float a=(texture(tex2,vec3(u,uWorld.x)).r*255.-128.)/127.5; return sign(a)*a*a*7000.; }
vec2 flat_(vec3 n){ return vec2(atan(n.y,n.x)/6.2831853+.5,acos(clamp(n.z,-1.,1.))/3.14159265); }
vec3 rot(vec3 v,float a){ float s=sin(a),k=cos(a); return vec3(k*v.x+s*v.y,-s*v.x+k*v.y,v.z); }
// Detail for a camera close by: octaves as long as a pixel is finer than they are, -.5..5.
float foot=1.; float fine_(vec3 p,float f){ float s=0., a=.5; for(int i=0;i<6;++i){ float k=smoothstep(.55,.18,foot*f); if(k<=0.)break; s+=k*a*(ns(p)-.5); p=p*2.17+5.; f*=2.17; a*=.55; } return s; }
float sky(vec3 b,float lod){ vec2 u=flat_(b); float c=textureLod(tex3,vec2(u.x,(7.+clamp(u.y,.01,.99))/13.),lod).r, w=fbm(b*5.+vec3(uSun.w*.01)), f=fbm(b*23.+c*2.)+fine_(b*230.+w*3.,230.)*.55; w+=fine_(b*61.+7.,61.)*.10; return smoothstep(.98-.62*uWorld.z,1.42-.55*uWorld.z,c*1.15+w*.62+f*.28); }
#if DECK
// The sea close by: long swell with sharp crests under a crossing one, each octave only as long as a pixel is finer than it. .., the height of the crests in radii of the Earth.
float crest(vec3 p){ return 1.-abs(ns(p)*2.-1.); }
float swell(vec3 b,float ft){ float s=0., f=2600., a=1.; vec3 q=b; for(int i=0;i<6;++i){ float k=smoothstep(.62,.20,ft*f); if(k<=0.)break; float c=crest(q*f+vec3(float(i)*3.7)); s+=k*a*c*c; q=vec3(q.x*.80-q.y*.60,q.x*.60+q.y*.80,q.z)*vec3(1.,1.,i==0?1.45:.93); f*=2.13; a*=.52; } return s; }
// Clouds close by are bodies: heaps up to sixteen kilometres high, their tops torn, one side in the shade. p: from the middle of the Earth in its radii, turned with it.
const float TALL=.0025;
float heap(vec3 p,bool fine){ float r=length(p), h=(r-1.)/TALL; if(h<=0.||h>=1.)return 0.; vec3 b=p/r; float c=ns(b*95.+3.)*.40+ns(b*199.5+13.3)*.27+ns(b*408.5+9.3)*.26, big=smoothstep(.455,.66,c); if(big<=0.)return 0.; float puff=1.-abs(ns(b*820.+3.)*2.-1.), top=.10+.90*big*(.35+.65*puff*puff), k=big*smoothstep(0.,.07,h)*smoothstep(top,top*.45,h); if(k<=.02)return 0.;
  vec3 y=p*vec3(1.); float e=abs(ns(y*1450.)*2.-1.)*.62+abs(ns(y*3300.+5.)*2.-1.)*.28; if(fine)e+=abs(ns(y*7400.+2.)*2.-1.)*.12; else e+=.05; return clamp((k*1.25-e*(.70+.25*h))*3.2,0.,1.); }
#endif
// Where the wave of the blow has come to, an angle from the place: round the whole globe in some eight seconds of the film.
float wave(float T){ return .012+.045*T+.0045*T*T*T; }
void main(){ vec3 d=normalize(vD), C=uBall[8].xyz, l=normalize(-C); float R=uBall[8].w; vec3 v=uClods.x>0.&&uClods.w<7.5?uEye.xyz-C:uNear.xyz*R; float m=dot(v,d), h=sqrt(max(dot(v,v)-m*m,0.)), px=uView.w*max(-m,0.), a=clamp((R-h)/px+.5,0.,1.)*smoothstep(.01,.35,R/max(px,1e-9)), whole=smoothstep(.75,1.,uMood[8].x), lava=uWorld.y; if(m>0.||h>R*mix(1.12,40.,step(.004,uHit.w))){ o=vec4(0.); return; }
  // The air: a thin shell, seen from the side.
  float air=whole*smoothstep(1.,.75,lava)*.9+.1*whole; vec3 blue=mix(vec3(.95,.52,.26),mix(vec3(.62,.62,.52),vec3(.24,.50,1.15),uLate.y),smoothstep(.9,.25,lava)); vec3 q=(v+d*-m)/max(h,1e-5); float side=smoothstep(-.30,.45,dot(q,l)); vec3 c=vec3(0.); float al=a;
  float halo=exp(-max(h-R,0.)/(R*.0095))*smoothstep(0.,.22*R,-m)*air*side; vec3 out_=blue*halo*.42+vec3(1.7,.95,.45)*uHit.w*(R*R*.55/(h*h+R*R*.12));
  if(a>0.){ float t=-m-sqrt(max(R*R-h*h,0.)); vec3 n=(v+d*t)/R; vec3 z=normalize(vec3(.32,-.24,.917)), x=normalize(cross(vec3(.12,.99,.02),z)), y=cross(z,x); vec3 b=rot(vec3(dot(n,x),dot(n,y),dot(n,z)),uMood[8].w); vec2 u=flat_(b); float lat=abs(b.z), mu=max(-dot(n,d),0.), nl=dot(n,l), day=max(nl,0.), soft=smoothstep(-.10,.30,nl), lod=max(log2(px/R*163.),0.); foot=px/R/max(mu,.15);
    vec3 w3=vec3(ns(b*7.),ns(b*7.+9.),ns(b*7.+21.))-.5; vec3 bw=normalize(b+w3*.035+(vec3(ns(b*31.),ns(b*31.+5.),ns(b*31.+17.))-.5)*.012); vec2 uw=flat_(bw); float f=fbm(b*9.), fine=ns(b*60.)*.5+ns(b*130.)*.5, H=metres(uw)+(f-.5)*900.*smoothstep(.75,.95,uWorld.x)+(fine-.5)*160.+fine_(b*260.+w3*4.,260.)*560.*smoothstep(1500.,0.,abs(metres(uw)))+uLate.w; float shore=0.; if(uAim.w>0.){ float g=length(n-uPoint.xyz); shore=exp(-g*g/.012); H=mix(H,-185.+470.*(fbm(b*42.)-.5)+fine_(b*350.,350.)*330.,shore); }      // it struck a shallow sea
    float land=smoothstep(-60.,60.,H);
    vec2 E=vec2(1./512.,1./256.); vec3 east=normalize(vec3(-b.y,b.x,1e-4)), north=cross(b,east); vec2 gr=vec2(metres(uw+vec2(E.x,0.))-metres(uw-vec2(E.x,0.)),metres(uw-vec2(0.,E.y))-metres(uw+vec2(0.,E.y))); vec3 lb=rot(vec3(dot(l,x),dot(l,y),dot(l,z)),uMood[8].w); float hill=1.+clamp(-(gr.x*dot(east,lb)+gr.y*dot(north,lb))/2600.,-.5,.6)*land+(fine-.5)*.22*land;
    float plants=uHome.w, wet=smoothstep(.36,.62,fbm(b*3.3+vec3(2.,7.,1.))+.32*exp(-pow(lat/.14,2.))-.34*exp(-pow((lat-.40)/.13,2.))+.12*smoothstep(.55,.75,lat));
    if(uAim.w>0.){ float g=length(n-uPoint.xyz); wet=mix(wet,.55+.45*smoothstep(.35,.6,f),exp(-g*g/.12)*.85); }
    vec3 rock=mix(vec3(.155,.095,.062),vec3(.36,.25,.165),smoothstep(.3,.7,f))*mix(1.,.75,fine), sand=mix(rock,vec3(.56,.41,.25),.65), green=mix(vec3(.030,.062,.018),vec3(.075,.105,.035),fine)*mix(1.,.8,lat);
    vec3 ground=mix(sand,rock,smoothstep(700.,2600.,H)); ground=mix(ground,green,plants*wet*smoothstep(3800.,1200.,H)); ground=mix(ground,vec3(.80,.84,.90),smoothstep(3300.,4600.,H+lat*2200.));
    float shelf=smoothstep(-1900.,-60.,H)*mix(1.,smoothstep(-330.,-40.,H),shore); vec3 sea=mix(mix(vec3(.010,.032,.030),vec3(.0045,.018,.055),uLate.y),mix(vec3(.030,.095,.080),vec3(.018,.095,.125),uLate.y),shelf*shelf*.85);
    vec3 col=mix(sea,ground*hill,land); float froz=0.; if(uWorld.w<1.2){ float edge=lat+(fbm(b*4.1+13.)-.5)*.34-.05*(1.-land)+.05*land; froz=smoothstep(uWorld.w-.03,uWorld.w+.035,edge); vec3 snow=mix(vec3(.40,.54,.70),vec3(.80,.85,.92),smoothstep(.3,.6,f))*(.84+.16*hill); float crack=pow(1.-abs(ns(b*17.)*2.-1.),14.)*(1.-land); col=mix(col,mix(snow,vec3(.20,.36,.50),crack*.7),froz); }
    float wat=(1.-land)*(1.-froz);
    if(uLate.x>.001){ vec3 ph=textureLod(tex1,u,max(lod+1.6,0.)).rgb; ph=pow(ph,vec3(2.2))*1.12; wat=mix(wat,smoothstep(.02,.09,ph.b-ph.r)*step(ph.g,.20),uLate.x); col=mix(col,ph*mix(1.,hill,.35),uLate.x); }
    vec3 gleam=vec3(0.);
#if DECK
    // Beside the falling stone the sea has currents, banks in the shallows, swell that takes the light, the Sun broken on it, and foam.
    float brine=uAim.w>0.?wat*shore*smoothstep(.0016,.0003,foot):0.; if(brine>.01){ vec3 db=rot(vec3(dot(d,x),dot(d,y),dot(d,z)),uMood[8].w), wp=b+(vec3(ns(b*52.),ns(b*52.+7.),ns(b*52.+19.))-.5)*.022+(vec3(ns(b*170.),ns(b*170.+7.),ns(b*170.+19.))-.5)*.0075; float stream=crest(wp*130.)*.34+crest(wp*420.+4.)*.28+crest(b*1150.+vec3(ns(b*600.),ns(b*600.+3.),0.)*2.2)*.23+crest(b*3100.+vec3(ns(b*1500.),0.,ns(b*1500.+8.))*2.)*.15, bank=smoothstep(.50,.70,ns(wp*260.+31.)*.42+ns(wp*820.+5.)*.27+ns(b*2300.+2.)*.18+ns(b*6400.+6.)*.13)*smoothstep(-1500.,-150.,H);
      vec3 deep=mix(vec3(.0035,.020,.052),vec3(.007,.050,.082),smoothstep(.35,.95,stream)); deep=mix(deep,vec3(.020,.150,.165),shelf*shelf*(.30+.55*stream)); deep=mix(deep,vec3(.16,.33,.27),bank*.40*shelf); col=mix(col,deep,brine*.9);
      float ft=foot*.75, E=max(foot*1.6,.00004), w0=swell(b,ft), wx=swell(b+east*E,ft)-w0, wy=swell(b+north*E,ft)-w0, wind=.55+.9*(ns(wp*170.+3.)*.6+ns(b*900.)*.4); vec3 nw=normalize(b-(east*wx+north*wy)*wind*.000052/E); float mw=max(-dot(nw,db),.02), fr=.02+.98*pow(1.-mw,5.), up=max(dot(nw,lb),0.);
      col*=mix(1.,.62+.62*up/max(dot(b,lb),.15)*(.55+.45*w0),brine); vec3 hv=normalize(lb-db); float s1=max(dot(nw,hv),0.); gleam=(mix(vec3(.10,.20,.36),vec3(.42,.52,.62),pow(1.-mw,2.))*fr*soft*1.6+vec3(1.6,1.32,.95)*(pow(s1,90.)*.55+pow(s1,900.)*2.2)*day)*brine;
      float foam=smoothstep(.80,.93,crest(b*vec3(21000.,21000.,34000.))*(.55+.45*crest(b*7000.)))*smoothstep(.75,1.25,wind)*smoothstep(.62,.25,ft*21000.); gleam+=vec3(.62,.66,.68)*foam*day*brine*.55; }
#endif
    c=col*day*1.55+gleam; vec3 half_=normalize(l-d); float gl=max(dot(n,half_),0.); if(foot<.0004&&uAim.w>0.
#if DECK
      &&brine<.01
#endif
    ){ float swell=fine_(b*vec3(2600.,2600.,4100.)+w3*9.,3000.); c*=1.+wat*swell*.9*smoothstep(.0004,.0001,foot); gl+=swell*.018*(1.-gl); } c+=wat*day*(1.-lava)*(vec3(1.5,1.25,.95)*pow(gl,420.)*.5+vec3(.9,.85,.75)*pow(gl,40.)*.03);
)"
R"(    // Melted rock: bright cells between darker skins, the skin closes as it cools.
    if(lava>.002){ vec3 y=b*4.+vec3(0.,0.,uSun.w*.03)+w3*.9; float cell=1.-abs(ns(y)*2.-1.), cell2=1.-abs(ns(y*2.7+5.)*2.-1.), vein=pow(cell,9.)+.6*pow(cell2,10.)+.35*pow(1.-abs(ns(y*7.)*2.-1.),10.), heat=clamp(vein*(.25+.75*lava)+smoothstep(.56,.30,f+.40*(1.-lava))*lava*.9,0.,1.6)*smoothstep(0.,.12,lava);
      vec3 skin=mix(vec3(.045,.032,.028),vec3(.13,.085,.06),fine)*(.4+.6*f); float on=smoothstep(0.,.25,lava); c=mix(c,skin*day+vec3(1.55,.36,.055)*heat*(.22+.62*heat)+vec3(.9,.65,.22)*pow(heat,3.)*.14,on);
      for(int i=0;i<5;++i){ float q0=uSun.w*.42+float(i)*.41, id=floor(q0)+float(i)*17., ag=fract(q0); vec3 hh=fract(sin(vec3(id,id+1.7,id+3.1)*vec3(127.1,311.7,74.7))*43758.5453); float g=acos(clamp(dot(b,normalize(hh*2.-1.)),-1.,1.)); c+=vec3(2.8,1.6,.7)*(exp(-g*g/(.006+.03*ag))*exp(-ag*4.5)*2.+exp(-pow((g-ag*.5)/.035,2.))*exp(-ag*6.)*.45)*smoothstep(.55,.95,lava+.0); } }
    if(uWorld.z>.01){ float cl=sky(b,lod*.7), sh=sky(normalize(b+lb*.018),lod*.7+1.); 
#if DECK
      float hang=smoothstep(.30,.13,length(uNear.xyz)-1.)*step(.5,uAim.w), flat2=shore*(1.-hang), torn=step(.5,uAim.w)*smoothstep(.0011,.0003,foot); if(torn>0.&&cl>.01){ vec3 q=b+(vec3(ns(b*140.),ns(b*140.+5.),ns(b*140.+11.))-.5)*.008; float e=crest(q*210.)*.42+crest(q*470.+3.)*.28+crest(q*1050.+7.)*.18+crest(q*2300.+1.)*.12; cl=mix(cl,smoothstep(.10,.75,cl*1.55-e*1.05)*(.60+.40*e),torn); } if(hang>0.&&shore>.01){ float s2=0.; for(int i=1;i<4;++i) s2=max(s2,heap(b*(1.+TALL*.16*float(i))+lb*TALL*.45*float(i*i),false)); c*=1.-.62*s2*shore*hang; }
#else
      float flat2=shore;
#endif
      if(flat2>.01){ float shore=flat2; vec3 q1=b*95.+3., q2=q1+lb*.45; cl=max(cl,shore*smoothstep(.55,.72,fbm(q1)+fine_(b*830.,830.)*.8)); sh=max(sh,shore*smoothstep(.55,.72,fbm(q2)+fine_(b*830.+lb*2.,830.)*.8)); } c*=1.-.55*sh*(1.-cl)*(1.-lava*.7); vec3 white=mix(vec3(.92,.95,1.),vec3(.80,.62,.46),smoothstep(.1,.6,lava)); 
      // Seen whole they have bodies too: heaps on the thick of them, the side away from the Sun in the shade of what stands before it.
      vec3 body=vec3(1.); if(cl>.02&&lava<.6){ vec3 lt=lb-b*dot(b,lb), w1=(vec3(ns(b*31.),ns(b*31.+7.),ns(b*31.+17.))-.5)*.011; float k1=smoothstep(.011,.0035,foot), k2=smoothstep(.0045,.0014,foot), k3=smoothstep(.0018,.0005,foot);
        vec3 u0=b+w1, u1=u0+lt*.0045; float e0=ns(u0*47.)*.34+ns(u0*101.+3.)*.26*k1+ns(u0*223.+7.)*.22*k2+ns(u0*487.+1.)*.18*k3, e1=ns(u1*47.)*.34+ns(u1*101.+3.)*.26*k1+ns(u1*223.+7.)*.22*k2+ns(u1*487.+1.)*.18*k3;
#if DECK
        float before=sky(normalize(b+lt*.0065),lod*.7), far2=sky(normalize(b+lt*.0150),lod*.7+.6);
#else
        float before=cl, far2=cl;
#endif
        float thick=smoothstep(.25,.95,cl), lit=clamp(1.-.30*max(before-cl*.75,0.)*thick-.20*max(far2-cl*.65,0.)*thick+(e0-e1)*1.25*thick+.55*(e0-.46)*thick,.42,1.16); body=mix(vec3(.52,.62,.80)*lit,vec3(1.),smoothstep(.30,1.,lit))*mix(.86,1.,thick)*max(lit,.55); }
      c=mix(c,white*body*(soft*day*.80+.012*soft)+vec3(1.,.28,.07)*lava*.22,cl*.94); }
    float veil=0.;
    // Light of the falling stone on what lies under it.
    if(uAim.w>0.&&uLate.z<0.&&uLate.z>-6.){ float up=uPoint.w*.866, fire=smoothstep(.0175,.0070,up); if(fire>0.){ vec3 A=(uPoint.xyz-n)+uAim.xyz*uPoint.w; float k=dot(A,A); c+=vec3(1.7,.72,.24)*fire*(.35+.65*max(dot(n,A/sqrt(k)),0.))*.000009/(k+.00002)*(.35+dot(c,vec3(.6))); } }
#if DECK
    if(uAim.w>0.&&shore>.01){ float hang=smoothstep(.30,.13,length(uNear.xyz)-1.)*shore; if(hang>0.){ vec3 e1=rot(vec3(dot(v,x),dot(v,y),dot(v,z))/R,uMood[8].w), dd=rot(vec3(dot(d,x),dot(d,y),dot(d,z)),uMood[8].w), W=rot(vec3(dot(uAim.xyz,x),dot(uAim.xyz,y),dot(uAim.xyz,z)),uMood[8].w), P=rot(vec3(dot(uPoint.xyz,x),dot(uPoint.xyz,y),dot(uPoint.xyz,z)),uMood[8].w);
      float m1=dot(e1,dd), r1=1.+TALL, w1=(r1*r1-dot(e1,e1))+m1*m1, end=t/R, go=max(-m1-sqrt(max(w1,0.)),0.); go=max(go,end-.035); float s=(end-go)/float(DECK), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), A=1., fire=uLate.z<0.?smoothstep(.0175,.0070,uPoint.w*.866):0.; vec3 L=vec3(0.), stone=P+W*uPoint.w; float hz=pow(max(dot(dd,lb),0.),6.), open_=smoothstep(wave(max(uLate.z,0.))*.98,wave(max(uLate.z,0.))*1.25,length(n-uPoint.xyz)+(uLate.z<=0.?1.:0.));
      for(int i=0;i<DECK;++i){ vec3 p=e1+dd*(go+(float(i)+j)*s); float k=heap(p,true); if(k<=.01)continue; float a_=1.-exp(-k*s*3000.), h=(length(p)-1.)/TALL, sh=heap(p+lb*TALL*.09,true)*.8+heap(p+lb*TALL*.24,false)*1.3+heap(p+lb*TALL*.55,false)*1.5; float lit=exp(-sh*1.25);
        vec3 q=vec3(.80,.77,.72)*lit*(.55+.45*smoothstep(0.,.5,h))*(.9+.5*hz)*soft+vec3(.115,.165,.25)*(.40+.9*h)*soft; vec3 y=stone-p; float g=dot(y,y); q+=vec3(1.7,.72,.24)*fire*.000012/(g+.00002)*.55; L+=A*a_*q; A*=1.-a_; if(A<.02)break; }
      float al2=(1.-A)*hang*open_; c=c*(1.-al2)+L*hang*open_; } }
#endif
    // The asteroid: a ring runs over sea and clouds, the ground is open and melted, stones that fall back make the sky glow round the whole globe, and soot covers it.
    if(uAim.w>0.&&uLate.z>0.){ float T=uLate.z, g=2.*asin(clamp(length(n-uPoint.xyz)*.5,0.,1.)), gone=1.-smoothstep(10.5,15.,T), jag=fbm(b*6.+vec3(T*.05))-.5, near=fine_(b*90.,90.);
      float hole=.0045+.0115*smoothstep(0.,1.2,T), in_=smoothstep(hole*1.12,hole*.92,g+near*.004), pool=.55+1.1*ns(b*900.); vec3 pit=vec3(.045,.035,.03)*day+hotly(1.25*exp(-T*.16)*(pool*smoothstep(hole,hole*.6,g)+.9*exp(-pow((g-hole*.5)/(hole*.10),2.))));
      float ring=.012+.050*T, w=.0016+.0045*T; vec3 dust=mix(vec3(.055,.042,.033),vec3(.15,.118,.090),clamp(.5+near*1.6+jag,0.,1.))*soft; c=mix(c,dust,.92*smoothstep(ring*.92,ring*.35,g*(1.+near*.8)+jag*.02)*gone); c=mix(c,pit,in_*gone);
      // The wave: a wall of dust and vapour runs over the whole globe, others come after it, and behind them the sky is closed. Its slopes stand in the light or in the shade.
      float F=wave(T), rough=jag*.10*min(F,1.)+near*.030*min(F*2.,1.), x1=g-F+rough, wide=.008+.040*min(F,1.2), on=smoothstep(.25,1.,T), a1=atan(dot(n,normalize(cross(uPoint.xyz,vec3(.3,.2,.9)))),dot(n,cross(uPoint.xyz,normalize(cross(uPoint.xyz,vec3(.3,.2,.9)))))); vec3 out2=normalize(n-uPoint.xyz*dot(n,uPoint.xyz)+1e-5);
      float slope=0., crest=0.; for(int i=0;i<5;++i){ float z=float(i), u1=(x1+z*(.05+.17*min(F,1.3)))/(wide*(1.+.25*z)); float k=exp(-z*.33)*smoothstep(0.,.10,F-z*(.05+.17*min(F,1.3))); crest+=k*exp(-u1*u1); slope+=k*u1*exp(-u1*u1)*2.; }
      float closed=smoothstep(wide*.9,-wide*1.6,x1)*on*gone, deep=smoothstep(0.,-1.1,x1); veil=closed*mix(.93,1.,deep); float roll=fbm(b*11.+vec3(ns(b*5.+T*.05)*2.))*.6+fbm(b*37.+vec3(T*.10))*.4+near*.35, light=soft*clamp(1.+1.15*slope*dot(out2,l)+1.5*(roll-.5),.12,2.4);
      vec3 bank=mix(vec3(.330,.235,.160),vec3(.020,.0155,.0125),smoothstep(-.02,.10+.34*min(F,1.),-x1+.12*(roll-.5)))*light+vec3(.006,.005,.0045)*roll; bank*=.75+1.9*crest; c=mix(c,bank,veil*.985);
      // Before the wall the air itself is pressed: rings of white vapour with a dark trough between them run ahead over sea and clouds.
      for(int i=0;i<4;++i){ float z=float(i), u1=(x1-wide*(1.1+2.1*z)-F*.055*z)/(wide*(.42+.10*z)), k=exp(-z*.45)*on*gone*(1.-smoothstep(2.6,3.1,F)); c*=1.-.45*k*(i==0?1.:.5)*exp(-pow(u1-2.1,2.)); c=mix(c,vec3(.93,.92,.90)*soft*.85,clamp(k*exp(-u1*u1)*(i==0?1.:.55*smoothstep(.02,.16,F)*smoothstep(.36,.62,fbm(b*7.+z*5.)))*(.80+near*1.2+jag*.6),0.,.95)); }
      // What falls back makes the air glow in a belt behind the wall, seen through its rents; then it goes out.
      float belt=smoothstep(0.,-.03-.05*min(F,1.),x1)*exp(-max(-x1,0.)*(3.+4.*exp(-F*2.)))*smoothstep(1.0,2.4,T)*(1.-smoothstep(8.,10.5,T))*(.35+1.1*clamp(crest,0.,1.)), rent=smoothstep(.46,.72,fbm(b*13.+vec3(T*.12))*.7+ns(b*61.+vec3(T*.6))*.3), spark=smoothstep(.58,.80,ns(b*190.+vec3(T*2.))*.5+ns(b*520.-vec3(T*3.))*.3+ns(b*37.)*.2); c+=hotly(.20+.42*rent+.70*spark*belt)*belt*(.55*rent+.65*spark*(.25+rent));
      c+=vec3(1.5,.75,.30)*exp(-g*g/.0012)*exp(-T*.8)*.5; }
    float rim=pow(1.-mu,2.6); blue=mix(blue,vec3(.30,.19,.11),veil*.85); c=mix(c,blue*soft*.40,clamp(air*(.07+.70*rim),0.,.85)*soft*(1.-.6*veil)); c+=blue*pow(1.-mu,5.)*soft*air*.16;
    // While it gathers: dark rock and blows, as the others.
    if(whole<.999){ float r1=fbm(b*3.2), v1=pow(1.-abs(ns(b*5.)*2.-1.),6.), ht=uMood[8].y; vec3 y=mix(vec3(.10,.085,.075),vec3(.34,.28,.23),r1)*day+vec3(1.7,.5,.1)*ht*(.8*v1+.8*smoothstep(.60,.80,r1+.12*v1)); c=mix(y,c,whole); } }
  // The wall stands over the edge of the globe too, brown in the air.
  if(uAim.w>0.&&uLate.z>.3&&a<1.){ float g=acos(clamp(dot(q,uPoint.xyz),-1.,1.)), k=smoothstep(.04,-.06,g-wave(uLate.z))*(1.-smoothstep(10.5,15.,uLate.z)); out_=mix(out_,vec3(.34,.20,.11)*halo*.42,k*.9); }
  c=c*al+out_*(1.-al);
  // The Moon and Theia stand before the Earth where they are nearer.
  float open=1.; for(int i=9;i<11;++i){ float r=uBall[i].w; if(r<=0.)continue; vec3 y=uEye.xyz-uBall[i].xyz; float k=dot(y,d); if(k>m&&k<0.) open*=1.-clamp((r-sqrt(max(dot(y,y)-k*k,0.)))/(uView.w*-k)+.5,0.,1.); }
  o=vec4(c,al)*uSky.w*open; }
)";
    // The blow the Moon comes from. The Earth and the body of the size of Mars are one surface that gives way: she tears along, the ground bulges and a wave runs round to the far side; what is torn off flies on in clods.
    static constexpr const char* kBirthF=R"(
in vec3 vD; layout(location=0) out vec4 o;
float T; vec3 l;
float ground(vec3 n){ float g=acos(clamp(dot(n,uSpot.xyz),-1.,1.)), still=1.-smoothstep(12.,19.,T); if(T<0.)return 1.; float dent=smoothstep(0.,1.2,T)*(1.-smoothstep(1.8,4.2,T)), away=.25+.85*T;
  return 1.-.24*dent*exp(-g*g/.11)+still*(.11*smoothstep(0.,.5,T)*exp(-T*.40)*exp(-pow((g-away)/.17,2.))-.05*exp(-T*.45)*exp(-pow((g-away+.42)/.20,2.))+.055*sin(T*2.1)*exp(-T*.33)*(1.5*pow(dot(n,uSpot.xyz),2.)-.5)-.05*smoothstep(1.,6.,T)*n.z*n.z+.030*smoothstep(0.,.8,T)*exp(-T*.22)*(ns(n*6.+vec3(0.,0.,T*.35))-.5)*2.+.016*exp(-T*.25)*(ns(n*17.-vec3(T*.3))-.5)*2.); }
float guest(vec3 p){ vec3 q=p-uTheia.xyz; float a=dot(q,uTear.xyz), s=1.+uTear.w*(a>0.?1.25:.5); q+=uTear.xyz*a*(1./s-1.); float k=length(q), r=uTheia.w*(1.-.16*uTear.w); vec3 n=q/max(k,1e-4); return (k-r*(1.+.02*(ns(n*5.)-.5)+uTear.w*.16*(ns(n*3.3+T*.2)-.5)))*.75; }
float both(vec3 p,out vec3 w){ float r=length(p), e=r>1.45?r-1.2:(r-ground(p/r))*.85, x; w=vec3(1.,0.,0.); float d=e; if(uTheia.w>0.){ float g=guest(p), k=.015+.20*smoothstep(0.,1.4,T); d=T<-.6?min(e,g):meet(e,g,k); if(g<e)w.x=0.; w.y=smoothstep(-.02-.12*k,.02+.12*k,e-g); }
  if(kins>0){ float c=clod(p,x); w.z=clamp(.5+.5*(d-c)/.05,0.,1.); if(c<d)w.x=x; d=meet(d,c,.10*(1.-.6*smoothstep(4.,9.,T))); } return d; }
void main(){ vec3 d=normalize(vD), e=uNear.xyz; T=uBirth.x; lumps_=1.-smoothstep(9.,18.2,T); hers(); float R=uNear.w, px=uView.w; l=normalize(-uBall[8].xyz); vec3 c=vec3(0.); float al=0., best=1e9;
  // Where the ray may begin: a ball round the Earth with its bulge, one round the guest, the clods.
  float m=dot(e,d), q=dot(e,e)-m*m, t=1e9, end=0.; float B=T<0.?1.002:1.20; if(m<0.&&q<B*B){ float w=sqrt(B*B-q); t=-m-w; end=-m+w; } if(uTheia.w>0.){ vec3 v=e-uTheia.xyz; float a=dot(v,d), y=dot(v,v)-a*a, r=uTheia.w*(1.06+1.35*uTear.w); if(a<0.&&y<r*r){ float w=sqrt(r*r-y); t=min(t,-a-w); end=max(end,-a+w); } } float t2=gather(e,d); if(kins>0){ t=min(t,t2); end=max(end,reach); }
  float close=1e9; if(t<1e8){ vec3 w; float g=1.; for(int i=0;i<STEPS;++i){ g=both(e+d*t,w); close=min(close,g/(px*t)); if(g<px*t*.35||t>end)break; t+=max(g,px*t*.3); }
    if(t<=end&&g<px*t*3.){ best=t; al=1.; vec3 p=e+d*t, n; { vec2 E=vec2(1.,-1.)*max(px*t*1.2,.004); vec3 y; n=normalize(E.xyy*both(p+E.xyy,y)+E.yyx*both(p+E.yyx,y)+E.yxy*both(p+E.yxy,y)+E.xxx*both(p+E.xxx,y)); } both(p,w); float r=length(p); vec3 s=p/r; float eaten=smoothstep(1.8,5.7,T); if(w.y>0.) w.y*=smoothstep(eaten*1.35-.45,eaten*1.35+.10,fbm(s*3.7+vec3(T*.12)));      // the melt closes over the place of the blow bit by bit
       float g0=acos(clamp(dot(s,uSpot.xyz),-1.,1.)), day=max(dot(n,l),0.); if(dot(p,l)<0.)day*=mix(smoothstep(.97,1.03,length(cross(p,l))),1.,w.y);
      // The Earth: a skin of black rock with cracks before the blow; after it fire runs over it from the place of the blow, and it is an ocean of melted rock.
      { vec3 z=normalize(vec3(.32,-.24,.917)), x=normalize(cross(vec3(.12,.99,.02),z)), y=cross(z,x); vec3 v=vec3(dot(s,x),dot(s,y),dot(s,z)); float S=sin(uMood[8].w), K=cos(uMood[8].w); vec3 b=vec3(K*v.x+S*v.y,-S*v.x+K*v.y,v.z); float lava=uWorld.y; vec3 w3=vec3(ns(b*7.),ns(b*7.+9.),ns(b*7.+21.))-.5; float f=fbm(b*9.), fine=ns(b*60.)*.5+ns(b*130.)*.5;
        vec3 y3=b*4.+vec3(0.,0.,uSun.w*.03)+w3*.9; float cell=1.-abs(ns(y3)*2.-1.), cell2=1.-abs(ns(y3*2.7+5.)*2.-1.), vein=pow(cell,9.)+.6*pow(cell2,10.)+.35*pow(1.-abs(ns(y3*7.)*2.-1.),10.), heat=clamp(vein*(.25+.75*lava)+smoothstep(.56,.30,f+.40*(1.-lava))*lava*.9,0.,1.6)*smoothstep(0.,.12,lava); vec3 skin=mix(vec3(.045,.032,.028),vec3(.13,.085,.06),fine)*(.4+.6*f);
        c=skin*day+vec3(1.55,.36,.055)*heat*(.22+.62*heat)+vec3(.9,.65,.22)*pow(heat,3.)*.14;
        if(T>0.){ float front=.30+.85*T, in_=smoothstep(front+.10,front-.25,g0+(f-.5)*.5), cool=1.-smoothstep(5.,17.,T); vec3 u=b*5.+w3*1.4-uSpot.xyz*T*.10; float n1=ns(u)*.55+ns(u*2.3+4.)*.30+ns(u*5.7+1.)*.15, hot=.22+1.02*smoothstep(.30,.72,n1); hot*=.60+.40*exp(-g0*g0/.5)*exp(-T*.25)+.55*exp(-pow((g0-front+.1)/.16,2.))*exp(-T*.35); c=mix(c,hotly(hot)*.80+skin*day*.3,in_*cool); }
      }
      // The guest: grey rock, cold, with old scars; the edge that touches melts, then all of her.
      if(w.y>0.){ vec3 b=(p-uTheia.xyz)/uTheia.w; float f=fbm(b*2.6+31.), pits=0.; for(int k=0;k<2;++k){ vec3 y=b*(k==0?3.:7.)+17., c0=floor(y), a=y-c0-.5, h=fract(sin(c0*17.13+c0.yzx*61.7+c0.zxy*113.5)*4375.5)-.5; float r0=length(a-h*.5)/.30; pits+=(smoothstep(1.,.75,r0)*-.35+.35*exp(-pow((r0-1.)/.14,2.)))*(k==0?1.:.6); } vec3 cold=mix(vec3(.026,.025,.026),vec3(.112,.098,.088),smoothstep(.28,.70,f))*(.55+.9*ns(b*13.))*(1.+.45*pits)*day*1.35;
        float touch=T<-.05?0.:max(exp(-max(r-1.02,0.)/(.05+.30*max(T,0.))),smoothstep(.9,3.2,T)), n1=fbm(b*4.+vec3(T*.15)); cold=mix(cold,hotly(.18+.95*smoothstep(.32,.70,n1)+.30*touch*exp(-max(T,0.)*.8))*.72,smoothstep(.25,.75,touch*(.55+.9*n1))); 
        // Cracks run over her from the edge that touches.
        float crack=pow(1.-abs(ns(b*3.1+(ns(b*4.)-.5)*1.3)*2.-1.),9.)+.6*pow(1.-abs(ns(b*7.3+5.)*2.-1.),9.), torn=smoothstep(0.,.35,T)*smoothstep(.55+1.9*max(T,0.),.1+1.3*max(T,0.),r-1.); cold+=hotly(1.25*crack)*crack*torn*(1.-smoothstep(.8,3.6,T)); c=mix(c,cold,w.y); }
      if(w.z>0.){ int i=int(w.x+.5); vec3 y=(p-uClod[i].xyz)/max(uClod[i].w,1e-4); c=mix(c,rind(i==0?y*own_:y,n,l*(day>0.?1.:.0),uClods.y,i==0?3.:float(i)),w.z); }
      // Light of the fire on what stands about it.
      if(T>-.4){ vec3 v=uSpot.xyz*1.1+uTear.xyz*min(max(T,0.)*.4,.8)-p; float k=dot(v,v); c+=vec3(1.0,.42,.14)*max(dot(n,normalize(v)),0.)*.045/(k+.10)*smoothstep(-.4,.1,T)*exp(-max(T,0.)*.6); } } }
  // Air: a thin shell of vapour, bright over melted rock.
  float h=sqrt(max(q,0.)); if(m<0.&&al<.5){ float side=smoothstep(-.30,.45,dot((e-d*m)/h,l)); c+=vec3(.95,.52,.26)*exp(-max(h-1.,0.)/.0095)*.42*side; if(T>0.) c+=vec3(1.5,.48,.12)*exp(-max(h-1.,0.)/.10)*.30*smoothstep(0.,2.,T)*(1.-smoothstep(8.,18.,T)); }
  // The glare of the blow, and vapour that flies off along her way.
  if(T>-.05){ vec3 C=uSpot.xyz*1.12+uTear.xyz*min(max(T,0.)*.5,.9), v=e-C; float a=-dot(v,d), k=dot(v,v)-a*a; if(a>0.){ float f=smoothstep(-.05,.12,T)*exp(-3.2*max(a-best+.05,0.)); c+=vec3(1.6,.95,.48)*f*(exp(-T*1.3)*.030/(k+.010)*exp(-k*1.2)+exp(-T*.55)*.010/(k+.04)*exp(-k*2.)); vec3 y=v+d*a; float g=fbm(y*3.+vec3(T*.4))*1.3; c+=vec3(1.25,.42,.11)*f*exp(-T*.38)*exp(-k/(.05+.16*T))*smoothstep(.35,.95,g)*.8; } }
  // The disc of melt and dust about the Earth.
  { vec3 ax=normalize(vec3(.10,-.07,1.)); float t3=-dot(e,ax)/dot(d,ax); if(t3>0.&&T>.3&&uBirth.w>0.){ vec3 p=e+d*t3; float r=length(p), s=smoothstep(.3,3.,T)*uBirth.w; if(r>1.02&&r<5.){ float w=uBirth.y/pow(r,1.5)*.55, sw=sin(w+4.*log(r)), cw=cos(w+4.*log(r)); vec2 y=vec2(cw*p.x+sw*p.y,cw*p.y-sw*p.x); float n=ns(vec3(y*2.1,r*1.7))*.5+ns(vec3(y*5.3,3.+r*4.))*.3+ns(vec3(y*12.,r*9.))*.2, a=smoothstep(1.02,1.4,r)*smoothstep(mix(2.,4.7,smoothstep(1.,6.,T)),1.5,r)*(.05+1.25*smoothstep(.40,.72,n))*s;
      // It runs round from the place of the blow and closes only after some time.
      { vec3 e1=normalize(cross(vec3(.12,.99,.02),ax)), e2=cross(ax,e1); float an=mod(atan(dot(p,e2),dot(p,e1))-uBirth.z+.4,6.2831853), run=T*2.1/pow(r,.8); a*=mix(round_(an,run),1.,smoothstep(4.,6.5,T)); }
      for(int i=0;i<16;++i){ if(float(i)>=uClods.x)break; float rc=length(uClod[i].xyz), g=(r-rc)/(uClod[i].w*.8+.02); a*=1.-.6*smoothstep(5.,10.,T)*exp(-g*g)*smoothstep(.02,.1,uClod[i].w); }
      float sh=dot(p,l)<0.?smoothstep(.95,1.05,length(cross(p,l))):1., hot=(1.15-.17*r)*(1.-.62*smoothstep(3.,15.,T)); vec3 dc=vec3(.42,.31,.24)*sh*.45*(.4+n)+hotly(hot*(.35+1.0*n))*.62; a=clamp(a*.62,0.,.92)*smoothstep(0.,.05,abs(dot(d,ax))); if(t3<best){ c=dc*a+c*(1.-a); al=a+al*(1.-a); } else { c+=dc*a*(1.-al); al+=a*(1.-al); } } } }
  float open=1.; { float r=uBall[9].w; if(r>0.){ vec3 y=uEye.xyz-uBall[9].xyz; float k=dot(y,d); if(k>m*R&&k<0.) open*=1.-clamp((r-sqrt(max(dot(y,y)-k*k,0.)))/(px*-k)+.5,0.,1.); } }
  o=vec4(c,al)*uSky.w*open; }
)";
    // The asteroid itself, its trail in the air, and what stands over the place of the blow: a ball of fire and a cone of rock thrown out. Lengths in radii of the Earth, the stone in its own.
    static constexpr const char* kFallF=R"(
in vec3 vD; layout(location=0) out vec4 o;
float fbm(vec3 p){ return ns(p)*.5+ns(p*2.1+7.)*.27+ns(p*4.3+3.)*.15+ns(p*8.7+11.)*.08; }
// A stone that flies past the camera, before the great one: where it is and how large (w), in sizes of the great one from its middle; all come from behind and go the way the camera looks.
vec4 pebble(int i,float T,vec3 v,vec3 W,vec3 e1,vec3 e2){ float k=float(i); vec4 h=fract(sin(vec4(k*12.9+1.,k*78.2+2.,k*37.7+3.,k*93.9+4.))*43758.5453); float t=T+17.6-6.6*(k+.6*h.x)/float(PEBBLES), an=h.y*6.2831853, far=.32+2.7*h.z*h.z; float gone=t*(4.+9.*h.w); far*=1.+.075*max(gone-8.,0.); return vec4(v+(e1*cos(an)+e2*sin(an))*far-W*gone,(.030+.22*pow(h.x,2.5))*(.4+.6*(.32+2.7*h.z*h.z))); }
// Where the air takes hold of a small stone, over the ground in radii of the Earth, and where one of this size (of pebble()) is burnt up: the larger, the lower.
const float kAirs=.026; float ends(float w){ return mix(.0145,.0065,smoothstep(.02,.35,w)); }
mat3 roll; vec3 cell(vec3 c){ return fract(sin(vec3(dot(c,vec3(127.1,311.7,74.7)),dot(c,vec3(269.5,183.3,246.1)),dot(c,vec3(113.5,271.9,124.6))))*43758.5453); }
float bowls(vec3 p,float f){ vec3 y=p*f, i=floor(y); float s=0.; for(int k=0;k<8;++k){ vec3 c=i+floor(y-i+.5)-vec3(k&1,(k>>1)&1,k>>2), h=cell(c); float r=.22+.26*h.x, x=length(y-c-.25-.5*h.yzx)/r; s+=smoothstep(1.05,.5,x)*-.55*r+exp(-pow((x-1.08)/.18,2.))*.16*r; } return s/f; }
float stone(vec3 p,bool all){ p=roll*p; vec3 q=p*vec3(1.,1.24,1.42); float s=length(q); vec3 n=q/max(s,1e-3); float d=s-.88-.42*(ns(n*1.25+3.7)-.5)-.22*(ns(n*2.6+9.)-.5); d+=max(0.,dot(p,vec3(.3,.8,.5))-.50)*.8; d-=bowls(p,1.35)*.8+bowls(p+3.1,3.1)*.7; if(all)d-=bowls(p+7.7,7.5)*.6+.030*(ns(p*9.)-.5)+.014*(ns(p*23.)-.5)+.007*(ns(p*51.)-.5); return d*.62; }
// Small bowls and grit, for a look from near only: the slope of them is taken over a shorter way than that of the rest, whose noise has steps there.
float grit(vec3 p){ p=roll*p; float some=smoothstep(.42,.70,ns(p*2.7+5.)); return -bowls(p+1.3,11.)*.34*some-bowls(p+5.9,29.)*.30*(1.-some*.6)+.0046*(ns(p*37.)-.5)+.0027*(ns(p*83.)-.5)+.0015*(ns(p*171.)-.5); }
void main(){ vec3 d=normalize(vD), e=uNear.xyz, l=normalize(-uBall[8].xyz), P=uPoint.xyz, W=uAim.xyz, c=vec3(0.); float T=uLate.z, al=0., px=uView.w, D=uPoint.w;
  float m0=dot(e,d), q0=dot(e,e)-m0*m0, floor_=m0<0.&&q0<1.?-m0-sqrt(1.-q0):1e9;
  // How thick the air is about the stone: it glows from a hundred kilometres down.
  float up=D*.866, blaze=T<0.?smoothstep(.0175,.0070,up):0.;
  if(uRock.w>0.){ vec3 v=uRock.xyz; float hit=1e9, m=dot(v,d), q=dot(v,v)-m*m; float a=T*.55+2., b=T*.21; roll=mat3(cos(a),sin(a),0.,-sin(a),cos(a),0.,0.,0.,1.)*mat3(1.,0.,0.,0.,cos(b),sin(b),0.,-sin(b),cos(b));
    if(m<0.&&q<2.1){ float t=-m-sqrt(2.1-q), end=-m+sqrt(2.1-q), g=1.; for(int i=0;i<STEPS;++i){ g=stone(v+d*t,false); if(g<px*t*.6||t>end)break; t+=max(g,px*t*.5); } if(t<end&&g<max(px*t*3.,.010)){ hit=t; vec3 p=v+d*t; float E=max(px*t*1.3,.004), fine=smoothstep(.0040,.0016,px*t); vec2 k=vec2(1.,-1.)*E; vec3 n=normalize(k.xyy*stone(p+k.xyy,true)+k.yyx*stone(p+k.yyx,true)+k.yxy*stone(p+k.yxy,true)+k.xxx*stone(p+k.xxx,true)); if(fine>0.){ float E1=max(px*t*1.3,.0011); vec2 j=vec2(1.,-1.)*E1; n=normalize(n*.62+fine*(j.xyy*grit(p+j.xyy)+j.yyx*grit(p+j.yyx)+j.yxy*grit(p+j.yxy)+j.xxx*grit(p+j.xxx))/(4.*E1*E1)); } float day=max(dot(n,l),0.); for(int i=1;i<7;++i){ float h=.09*float(i)*float(i)*.5+.05; day*=smoothstep(-.02,.05,stone(p+n*.02+l*h,false)+.03*h); }
        vec3 y=roll*p; vec3 rock=mix(vec3(.060,.055,.050),vec3(.17,.150,.130),fbm(y*2.3))*(.75+.5*ns(y*19.)); al=1.; c=rock*(day*3.1+vec3(.030,.045,.075)*(.3+.7*max(dot(n,-P),0.)));
        float ahead=dot(n,-W); float melt=.02+.62*smoothstep(-.35,.95,ahead)+.9*(ns(y*4.)-.45)+.5*(ns(y*13.)-.5); c=mix(c,c*.35,blaze)+hotly(clamp(blaze*melt,0.,.72))*blaze*1.1; } } 
    // The small ones before it, each a lump of its own that turns: the nearest that is hit.
    if(T>-18.4&&T<-3.4){ vec3 e1=normalize(cross(W,vec3(.3,.2,.9))), e2=cross(W,e1); for(int i=0;i<PEBBLES;++i){ vec4 b=pebble(i,T,v,W,e1,e2); float high=up+dot(b.xyz,P)*uRock.w, last=ends(b.w), lit=smoothstep(kAirs,kAirs*.72,high); if(high<last)continue; b.w*=1.-.55*smoothstep(kAirs*.8,last,high); vec3 g=v-b.xyz; float mb=dot(g,d), qb=dot(g,g)-mb*mb, R=b.w; if(mb>0.||qb>R*R*1.7||-mb-R>hit)continue;
        float t=-mb-sqrt(max(R*R*1.7-qb,0.)), wa=T*(1.5+float(i&3))+float(i); mat3 M=mat3(cos(wa),sin(wa),0.,-sin(wa),cos(wa),0.,0.,0.,1.); bool on=false; vec3 y; for(int n=0;n<14;++n){ y=M*((g+d*t)/R); float s=length(y*vec3(1.,1.25,1.5)); vec3 u=y+float(i)*7.; float D_=s-.80-.55*(ns(u*1.6)-.5)-.20*(ns(u*4.1)-.5); if(D_<.02){ on=true; break; } t+=D_*R*.6; if(t>-mb+R*1.3)break; }
        if(!on||t<0.||t>hit)continue; hit=t; vec3 k=vec3(.05,0.,0.); vec3 u=y+float(i)*7.; float f0=ns(u*1.6)*.55+ns(u*4.1)*.2+ns(u*11.)*.05; vec3 n=normalize(y*vec3(1.,1.56,2.25)/max(length(y*vec3(1.,1.25,1.5)),.1)-(vec3(ns((u+k.xyy)*1.6)*.55+ns((u+k.xyy)*4.1)*.2+ns((u+k.xyy)*11.)*.05,ns((u+k.yxy)*1.6)*.55+ns((u+k.yxy)*4.1)*.2+ns((u+k.yxy)*11.)*.05,ns((u+k.yyx)*1.6)*.55+ns((u+k.yyx)*4.1)*.2+ns((u+k.yyx)*11.)*.05)-f0)/.05); n=transpose(M)*n;
        c=mix(vec3(.060,.055,.050),vec3(.17,.150,.130),ns(u*3.))*(max(dot(n,l),0.)*3.1+vec3(.030,.045,.075)*(.3+.7*max(dot(n,-P),0.)))*(1.-.6*lit)+hotly(lit*(.45+.55*smoothstep(-.4,.9,dot(n,-W))+.5*(ns(u*5.)-.5)))*lit*1.2; al=1.; }
      // Each of them burns up in the air: a head of fire, a trail up the way it came, a burst at its end, and the trail glows out there.
      for(int i=0;i<PEBBLES;++i){ vec4 b=pebble(i,T,v,W,e1,e2); float high=up+dot(b.xyz,P)*uRock.w, last=ends(b.w), past=max(last-high,0.), dies=exp(-past/.010); if(high>kAirs||dies<.02)continue; float along=uRock.w*max(dot(W,P),.2), len=(kAirs-max(high,last))/along, R=b.w, lit=smoothstep(kAirs,kAirs*.72,high); vec3 a=b.xyz+W*past/along, x=v-a; float bb=dot(d,W), dd=dot(x,d), dw=dot(x,W), y=clamp((dw-bb*dd)/max(1.-bb*bb,1e-4),0.,len), t=-dot(x-W*y,d); if(t<=0.||t>hit||t>floor_/uRock.w)continue;
        vec3 z_=x+d*t-W*y; float w=max(R*(.55+.045*y)*(1.+past*60.),px*t*1.1), n=ns(vec3(dot(z_,e1),dot(z_,e2),0.)*.9/w+vec3(float(i)*3.,0.,y*.22/R*.3-T*5.)), r=length(z_)*(.55+.95*n), hot=exp(-y*.075)*(.75+.5*n)*dies, f=exp(-r*r/(w*w)); c+=hotly(1.25*hot*lit)*f*hot*lit*1.5; float th=-dot(x,d); vec3 z=x+d*th; float q=dot(z,z)/(R*R), burst=exp(-pow(past/.0028,2.))*smoothstep(last+.004,last,high); if(th>0.) c+=(vec3(1.7,1.05,.5)*exp(-q*.35)*1.2+vec3(1.,.42,.14)*.22/(1.+q*.16))*lit*exp(-past/.0022)+vec3(1.9,1.2,.6)*burst*.75/((1.+q*.10)*(1.+q*.10));
        float sm=f*(1.-exp(-y*.35))*(1.-.6*y/max(len,.1))*lit*.34*dies; c=mix(c,vec3(.42,.36,.32)*max(dot(P,l),.12),sm*(1.-al)*.6); al+=sm*.6*(1.-al); } }
    // Dust that streams off it out in space, seen by the light of the Sun: thin, torn, longer behind it than it is wide.
    if(uAim.w>1.){ float mw=dot(v,W), dw=dot(d,W); vec3 vp=v-W*mw, dp=d-W*dw; float aa=max(dot(dp,dp),1e-5), bb=dot(vp,dp), cc=dot(vp,vp)-16., disc=bb*bb-aa*cc; if(disc>0.){ disc=sqrt(disc); float t0=(-bb-disc)/aa, t1=(-bb+disc)/aa, s0=(-1.2-mw)/dw, s1=(30.-mw)/dw; t0=max(max(t0,min(s0,s1)),0.); t1=min(min(t1,max(s0,s1)),hit);
      if(t1>t0){ vec3 e1=normalize(cross(W,vec3(.3,.2,.9))), e2=cross(W,e1); float s=(t1-t0)/float(DUSTY), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), A=1.; vec3 L=vec3(0.); float g=dot(d,l), phase=.55+.9*pow(max(g,0.),4.);
        for(int i=0;i<DUSTY;++i){ vec3 p=v+d*(t0+(float(i)+j)*s); float a=dot(p,W), r=length(p-W*a), run=a-T*2.6; vec3 u=vec3(dot(p,e1),dot(p,e2),run*.34); u.xy+=(vec2(ns(u*.7+4.),ns(u*.7+21.))-.5)*(.6+.12*max(a,0.)); float n=ns(u*1.1)*.5+ns(u*2.6+7.)*.3+ns(u*5.9+3.)*.2, rw=1.05+.42*sqrt(max(a,0.)); float de=smoothstep(1.25,.25,r/rw+(n-.5)*1.7)*smoothstep(-1.1,.4,a)*smoothstep(30.,6.,a)*smoothstep(.36,.66,n)*(uAim.w-1.); if(de<.004)continue; float a_=1.-exp(-de*s*.34); L+=A*a_*vec3(.33,.285,.235)*phase*(.55+.9*n); A*=1.-a_*.8; }
        c=L+c*A; al=1.-(1.-al)*A; } } }
    // The air before it is squeezed into a hood that shines; fire, melted rock and smoke stream off the stone and roll up behind it. Lengths in radii of the stone, along: how far behind it.
    if(blaze>0.){ float mw=dot(v,W), dw=dot(d,W); vec3 vp=v-W*mw, dp=d-W*dw; float aa=max(dot(dp,dp),1e-5), bb=dot(vp,dp), wide=4.6, cc=dot(vp,vp)-wide*wide, disc=bb*bb-aa*cc, back=min((.0245/.866-D)/uRock.w,34.); if(disc>0.&&back>0.){ disc=sqrt(disc); float t0=(-bb-disc)/aa, t1=(-bb+disc)/aa, s0=(-1.7-mw)/dw, s1=(back-mw)/dw; t0=max(max(t0,min(s0,s1)),0.); t1=min(min(t1,max(s0,s1)),floor_/uRock.w); if(al>.5)t1=min(t1,hit);
      if(t1>t0){ vec3 e1=normalize(cross(W,vec3(.3,.2,.9))), e2=cross(W,e1), L=vec3(0.); float s=(t1-t0)/float(WAKE), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), A=1., grow=smoothstep(0.,.8,blaze);
        for(int i=0;i<WAKE;++i){ vec3 p=v+d*(t0+(float(i)+j)*s); float a=dot(p,W), x=dot(p,e1), y=dot(p,e2), r=sqrt(x*x+y*y), run=a-T*11.; vec3 u=vec3(x,y,run*.42); vec3 bend=vec3(ns(u*.8+4.),ns(u*.8+21.),0.)-.5; u+=bend*(.5+.10*a); float n=ns(u*1.15)*.46+ns(u*2.5+7.)*.28+ns(u*5.3+3.)*.17+ns(u*11.+1.)*.09, f=a+1.36;
          float rs=sqrt(max(f,0.)*2.5), hood=f>0.?exp(-pow((r-rs)/(.05+.045*f),2.))*exp(-f*1.15)*.85*(.45+1.1*n)+smoothstep(rs,rs*.4,r)*exp(-f*1.9)*.35:0.;
          float rw=.92+.20*sqrt(max(a,0.))+.030*a, body=smoothstep(1.12,.50,r/rw+(n-.5)*(1.6+.03*a))*smoothstep(-.9,.3,a), tear=smoothstep(.40,.62,n), heat=1.24*exp(-max(a,0.)*.075)-.50*r/rw+(n-.5)*2.9;
          float fade=smoothstep(back,back*.45,a), de=(hood*1.3+body*(.35+1.1*tear)*fade)*grow; if(de<.004)continue; float a_=1.-exp(-de*s*.95); vec3 E=hotly(1.45-.25*f)*hood*1.25+vec3(.10,.22,.55)*hood*exp(-f*.9)*.8; vec3 q=hotly(max(heat,0.))*(.22+.70*smoothstep(.2,1.4,heat))+vec3(.075,.058,.046)*max(dot(P,l),.1)*(1.-smoothstep(.1,.6,heat)); L+=A*a_*(E/max(hood+body,.05)+q*body/max(hood+body,.05)); A*=1.-a_*(hood>body?.35:.85); if(A<.02)break; }
        c=L*.92+c*A; al=1.-(1.-al)*A; } }
      // The glare round its head.
      vec3 y=v-W*-.7; float g=dot(y,d); vec3 x=y-d*g; if(g<0.)c+=vec3(1.5,.62,.22)*blaze*(.07*exp(-dot(x,x)*.16)+.022/(1.+dot(x,x)*.12)); } }
  // The tail in the air: a line of fire that cools into smoke, from the stone up its way to where the air is too thin.
  if(T>=0.&&T<1.2){ vec3 a=P+W*max(D,0.); float top=.0185/.866, len=top-max(D,0.); if(len>0.){ vec3 v=e-a; float b=dot(d,W), dd=dot(v,d), dw=dot(v,W), k=1.-b*b, y=clamp((dw-b*dd)/max(k,1e-4),0.,len), t=-dot(v-W*y,d); vec3 x=v+d*t-W*y; float r=length(x), age=max(T,0.)+y/.00314*.001+y/len*1.4, w=.00055+.0011*age*(.6+.9*ns(vec3(y*900.,T,3.))), hot=exp(-age*1.9), f=exp(-r*r/(w*w)); if(t>0.&&t<floor_*1.002){ c+=hotly(1.5*hot)*f*hot*1.2; float sm=f*.55*(1.-hot)*exp(-max(T,0.)*.7)*smoothstep(1.2,.5,T)*(1.-y/len); c=mix(c,vec3(.55,.5,.46)*max(dot(P,l),.05),sm*(1.-al)); al+=sm*(1.-al); } } }
  if(T>0.){ float still=1.-smoothstep(5.,9.5,T), rf=.004+.021*(1.-exp(-T*.9))+.0035*T, rc=.007+.045*(1.-exp(-T*.30))+.002*T, hc=.007+.105*(1.-exp(-T*.36)), B=max(rf*2.1,rc+hc*1.15); vec3 v=e-P; float m=dot(v,d), q=dot(v,v)-m*m, A=1., cp=dot(v,v)<B*B?0.:1e9; vec3 L=vec3(0.);
    if(q<B*B&&still>0.){ float w=sqrt(B*B-q), t0=max(-m-w,0.), t1=min(-m+w,floor_), s=(t1-t0)/float(BOOM), j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
      vec3 e1=normalize(cross(P,vec3(.3,.2,.9))), e2=cross(P,e1); if(t1>t0) for(int i=0;i<BOOM;++i){ vec3 p=v+d*(t0+(float(i)+j)*s); float h=length(P+p)-1.; vec3 f=p-P*dot(p,P); float ro=length(f), an=atan(dot(f,e2),dot(f,e1)); if(h<0.)continue;
        // fire
        vec3 y=p/rf; float r=length(y-P*.42), n=fbm(y*2.1-P*T*.55+7.), ball=smoothstep(1.02,.62,r+(n-.5)*.95), heat=1.55*exp(-T*.42)*(1.15-r*.55)+(n-.5)*.7;
        // the cone of rock: thin, torn in rays, ragged at the top
        float rays=ns(vec3(cos(an)*9.,sin(an)*9.,h/hc*1.5-T*.35))*.6+ns(vec3(cos(an)*27.,sin(an)*27.,h/hc*3.-T*.5))*.4, shred=fbm(vec3(cos(an)*5.,sin(an)*5.,h/hc*2.2-T*.4)*2.3+p*60.), tall=h/hc*(1.35-1.0*rays)+(.5-shred)*.9, lean=rc+h*.80+(shred-.5)*(.004+.35*h), wide=.0016+.055*h+.0006*T, cone=exp(-pow((ro-lean)/wide,2.))*smoothstep(1.,.35,tall)*smoothstep(.25,.60,rays*.55+shred*.45)*1.9; float low=smoothstep(rc*1.35,rc*.9,ro)*exp(-h/(.0035+.0012*T))*(.4+n);
        float de=ball*2.2+cone*1.5+low*1.2; if(de<.01)continue; float a_=1.-exp(-de*s/rf*2.4), sun=.35+.65*smoothstep(-.6,.9,dot(normalize(p),l)); vec3 dirt=mix(vec3(.075,.056,.042),vec3(.24,.19,.15),clamp(shred*1.9-.45,0.,1.))*sun*(max(dot(P,l),0.)+.15)*1.5, C=mix(dirt,hotly(heat),clamp(ball*2.2/de,0.,1.)*smoothstep(.05,.45,heat)); C+=hotly(.95*exp(-T*.55)*exp(-h/(.010+.004*T)))*(cone+low)/de*1.0;
        L+=A*a_*C; A*=1.-a_; if(A<.03)break; } L*=still*(1.-.72*smoothstep(2.6,5.5,T)); float k=(1.-A)*still; c=L+c*(1.-k); al=k+al*(1.-k); }
    // The flash.
    float t=-m; if(t>0.){ float seen=smoothstep(.16,0.,t-floor_), k=q/(.00006+.0012*T); c+=seen*vec3(1.8,1.30,.78)*exp(-T*2.6)*(1.9*exp(-k*.4)+.35/(1.+k*.35)); } }
  o=vec4(c,al)*uSky.w; }
)";
    // Stones and dust that fall on the body that gathers, each a short streak; or, after the great blow, the ring the Moon comes from.
    static constexpr const char* kGrainsV=R"(
out vec2 vQ; out vec3 vC;
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; } float part(uint x){ return float(x>>8)/16777216.; }
void main(){ uint h=mixed(uint(gl_InstanceID)+517u); vec4 a,b; for(int i=0;i<4;++i){ a[i]=part(h); h=mixed(h+1u); b[i]=part(h); h=mixed(h+1u); }
  // Above 4.5: dust and grit out in space overtake the camera from behind, thicker till the great stone has come past.
  // Splinters and drops of melt the air tears off the falling stone: they stay behind it, spread and go out.
  if(uFall.w>4.5){ vec3 W=uAim.xyz, e1=normalize(cross(W,vec3(.3,.2,.9))), e2=cross(W,e1); float T=uLate.z, unit_=uRock.w*uBall[8].w, pace=2.5+7.*b.x*b.x, wide=mix(1.2,5.5,sqrt(a.y)), an=a.z*6.2831853, x=mod(a.x*34.+T*pace,34.)-9.; vec3 w[2]; vec3 off=(e1*cos(an)+e2*sin(an))*wide;
    // What comes into the air lights up as a shooting star and burns out.
    float high=uPoint.w*.866+dot(uRock.xyz+off-W*x,uPoint.xyz)*uRock.w, last=.006+.011*b.y, burn=smoothstep(.0245,.0215,high), dies=smoothstep(last,last+.003,high); for(int n=0;n<2;++n) w[n]=(off-W*(x-(n==0?0.:.016*pace+burn*(.5+1.3*b.w))))*unit_;
    float z=-dot(w[0],uBack.xyz), y=-dot(w[1],uBack.xyz), k=uFall.z*smoothstep(25.,14.,x)*step(b.z,.10+.42*uFall.z)*(.16+2.6*pow(b.w,7.))*(1.-burn)+burn*dies*step(b.z,.22)*(.8+2.6*pow(b.w,3.))*smoothstep(5.,9.,min(z,y)/unit_); vec3 q=uRock.xyz+w[0]/unit_; if(k<.004||min(z,y)<unit_*.35||dot(q,q)<1.1){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
    vec4 A=seat(w[0]), C=seat(w[1]); vec2 side=vec2(uRight.w/uUp.w,1.), P=A.xy/A.w*side, Q=C.xy/C.w*side, g=P-Q; float l=length(g), thin=.8*uView.w/uUp.w, s=unit_*(.0035+.022*pow(b.y,7.))/z/uUp.w; k*=mix(.25,1.,min(s/thin,1.)); s=clamp(s,thin,.006); k*=clamp(6.*s/(l+6.*s),.12,1.); g=l>1e-6?g/l:vec2(1.,0.); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vQ=c*2.; P=(P+Q)*.5+g*c.x*(l*.5+2.*s)+vec2(-g.y,g.x)*c.y*2.*s; vC=mix(mix(vec3(.62,.54,.45),vec3(.42,.43,.46),b.y),vec3(2.0,.95,.30),burn)*k*.8*uSky.w; gl_Position=vec4(P/side,0.,1.); return; }
  if(uFall.w>3.5){ vec3 W=uAim.xyz, e1=normalize(cross(W,vec3(.3,.2,.9))), e2=cross(W,e1); float T=uLate.z, pace=.55+1.1*b.x, life=fract(a.x+T*pace), an=a.z*6.2831853, big=pow(b.w,9.), len=(5.+22.*a.y)*(1.-.35*big), p1=0.; vec3 w[2]; float far=1.; for(int n=0;n<2;++n){ float u=clamp(life-(n==0?0.:.030+.02*b.z),0.,1.), go=u*(.35+.65*u), r=.55+.45*a.w+u*(.5+2.6*b.y*b.y)+.25*sin(u*(9.+9.*b.z)+an*3.)*u; vec3 p=W*(-.45+len*go)+(e1*cos(an+u*.8*(b.z-.5))+e2*sin(an+u*.8*(b.z-.5)))*r; w[n]=(p-uRock.xyz)*uRock.w*uBall[8].w; }
    float z=-dot(w[0],uBack.xyz), y=-dot(w[1],uBack.xyz), k=uFall.z*smoothstep(0.,.06,life)*pow(1.-life,1.4)*step(a.w*.3+b.z*.7,.75)*(.35+3.*big), unit_=uRock.w*uBall[8].w; if(k<.004||min(z,y)<unit_*.5||(gl_InstanceID&3)==3){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
    vec4 A=seat(w[0]), C=seat(w[1]); vec2 side=vec2(uRight.w/uUp.w,1.), P=A.xy/A.w*side, Q=C.xy/C.w*side, g=P-Q; float l=length(g), s=max(unit_*(.010+.022*b.y+.085*big)*(1.-.6*life)/z/uUp.w,.75*uView.w/uUp.w); g=l>1e-6?g/l:vec2(1.,0.); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vQ=c*2.; P=(P+Q)*.5+g*c.x*(l*.5+2.*s)+vec2(-g.y,g.x)*c.y*2.*s; vC=mix(vec3(1.9,1.35,.75),vec3(1.5,.36,.07),smoothstep(.05,.55,life))*k*.75*uSky.w; gl_Position=vec4(P/side,0.,1.); return; }
  int f=int(uFall.x+.5); vec4 B=uBall[f]; bool far_=uFall.w>2.5, ring=uFall.w>.5&&!far_, disc=uFall.w>1.5&&!far_; float part_=uFall.y<0.?-.16*uFall.y:mix(.16,1.,pow(uFall.y,.75)), R=ring?B.w:B.w/max(part_,1e-4)*(f<5?.9:1.), T=uSun.w; vec3 ax=normalize(f==2&&!far_?vec3(.03,.42,.905):vec3(.10,-.07,1.)), e1=normalize(cross(vec3(.12,.99,.02),ax)), e2=cross(ax,e1), p[2];
  // What falls on Jupiter and Saturn lies down in one plane, each grain in its time, and goes on as the disc and the rings are made of it.
  float laid=f<3&&!ring&&!far_?smoothstep(.40+.30*a.w,.70+.30*a.w,uFall.y):0.;
  float life=fract(a.x+T*(.10+.10*b.x)), low=B.w*.98, far=R*(3.2+6.5*a.y*a.y); float glow=1., turns=0.; for(int n=0;n<2;++n){ float dt=.028*float(n), u=life-dt*(.10+.10*b.x); if(far_){ vec3 P=uPoint.xyz, s1=normalize(cross(P,vec3(.3,.2,.9))), s2=cross(P,s1); float t0=.1+.7*a.x, g=.10+2.9*pow(a.y,1.4), all=1.6+g*2.7, x=clamp((uLate.z-t0-dt*1.5)/all,0.,1.), an=a.z*6.2831853, w=g*x; p[n]=(P*cos(w)+(s1*cos(an)+s2*sin(an))*sin(w))*(1.+(.05+.20*g*(.5+b.x))*4.*x*(1.-x))*R; if(x<=0.||x>=1.)p[n]=vec3(0.); glow=.25+exp(-x*7.)+1.6*smoothstep(.80,.97,x); continue; }
    if(ring&&!disc){ float t0=.05+1.5*a.x*a.x, t=max(uBirth.x-t0-dt*1.6,0.), full=mix(1.5,4.4,a.y), r, w, hop=1.2+2.6*b.y; bool back=a.w<.42; if(back){ r=1.+(.25+1.5*b.y*b.y)*sin(3.1416*min(t/hop,1.)); if(t>=hop||t<=0.)r=0.; w=uBirth.z+(a.z-.35)*.5+(.35+.9*b.x)*t; } else { r=1.+(full-1.)*(1.-exp(-t*(.55+.5*b.y)))*(1.+.35*exp(-t*.5)*b.x); w=uBirth.z+(a.z-.35)*.45+(uBirth.y/pow(full,1.5)*.55)+max(t-3.,0.)*(a.z-.5)*.35; if(t<=0.)r=0.; }
      float up=(b.z-.5)*(back?.9:.55*exp(-t*.12)+.10)*(r-.9)*(.3+a.w); p[n]=(e1*cos(w)+e2*sin(w))*r*R+ax*up*R; continue; } if(ring){ float r=disc?R*(1.3+(f==5?2.4:3.9)*a.y+.2*b.y):R*(1.35+3.1*a.y+.4*b.y), w=a.z*6.2831853+(T-dt)*2.6*pow(R/r,1.5)*3.; p[n]=(e1*cos(w)+e2*sin(w))*r+ax*(b.z-.5)*R*(disc?.10:.34)*(a.w*a.w); continue; }
    float r=mix(far,low,pow(clamp(u,0.,1.),1.7)), w=a.z*6.2831853+T*.25+7.5*sqrt(R/r)*(1.+.6*b.y)-dt*2., up=(b.z-.5)*r*mix(.16,1.1,pow(a.w,6.)); if(laid>0.){ float r2=B.w*(1.3+3.9*a.y+.2*b.y), w2=a.z*6.2831853+(T-dt)*2.6*pow(B.w/r2,1.5)*3.; if(n==0)turns=floor((w2-w+3.14159265)/6.2831853)*6.2831853; w+=(w2-turns-w)*laid; r=mix(r,r2,laid); up=mix(up,(b.z-.5)*B.w*.10*a.w*a.w,laid); }
    p[n]=(e1*cos(w)+e2*sin(w))*r+ax*up; }
  vec3 w=p[0]+B.xyz-uEye.xyz, v=p[1]+B.xyz-uEye.xyz; float z=-dot(w,uBack.xyz), y=-dot(v,uBack.xyz), k=uFall.z*(far_?glow*step(R*.5,length(p[1]))*step(R*.5,length(p[0])):ring?(disc?.55:1.5*step(.5,length(p[0])/R)):mix(smoothstep(0.,.12,life),.55,laid)*smoothstep(part(mixed(h+7u))*.9,part(mixed(h+7u))*.9+.12,uFall.z*1.02))*(.10+2.2*pow(b.w,7.));
  // Behind the body it is hidden, in its shadow dark.
  vec3 d=normalize(w), o=uEye.xyz-B.xyz; float m=dot(o,d), q=sqrt(max(dot(o,o)-m*m,0.)); if(q<B.w&&length(w)>-m)k=0.; vec3 l=normalize(-B.xyz); float s1=dot(p[0],l); if(s1<0.&&length(p[0]-l*s1)<B.w)k*=.12;
  if(ring&&uClods.w>7.5&&uClods.x>0.){ vec3 g=uNear.xyz-uClod[0].xyz; float n=dot(g,d); if(n<0.&&length(w)/B.w>-n&&dot(g,g)-n*n<uClod[0].w*uClod[0].w)k=0.; }
  if(k<.004||min(z,y)<R*(far_?.004:.12)){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
  vec4 A=seat(w), C=seat(v); vec2 side=vec2(uRight.w/uUp.w,1.), P=A.xy/A.w*side, Q=C.xy/C.w*side, g=P-Q; float len=length(g), s=R*.0045*(.3+1.5*b.w*b.w)/z/uUp.w, thin=.9*uView.w/uUp.w; k*=mix(.10,1.,min(s/thin,1.)); s=clamp(s,thin,.0045); g=len>1e-6?g/len:vec2(1.,0.); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vQ=c*2.; P=(P+Q)*.5+g*c.x*(len*.5+2.*s)+vec2(-g.y,g.x)*c.y*2.*s; float near=far_?clamp(glow,0.,1.):ring?(disc?.8*smoothstep(4.,1.,length(p[0])/R):1.-.75*smoothstep(4.,16.,uBirth.x)):mix(smoothstep(R*2.2,low,length(p[0])),.8*smoothstep(4.,1.,length(p[0])/B.w),laid); vC=mix(mix(vec3(1.0,.78,.55),vec3(.62,.70,.85),step(.6,b.y)),vec3(1.7,.62,.16),near)*k*uSky.w*.55*(far_?1.:smoothstep(.25,.6,z/uEye.w)); gl_Position=vec4(P/side,0.,1.); }
)";

    // The fog of the first 380 thousand years from within. Space grows, so every lump comes nearer to its double size: sizes follow each other without an end.
    /// From a deep glow to white: h the colour of the light, k 0..1.
    static constexpr const char* kGlow="vec3 glow(vec3 h,float k){ return mix(h*h*h*.06+vec3(.012,.004,.012),pow(h,vec3(2.1))*.40,smoothstep(.05,.7,k))+(h+.2)*1.5*pow(max(k,0.),5.); }\n";
    static constexpr const char* kFogF=R"(
in vec3 vD; layout(location=0) out vec4 o;
float lumps(vec3 p){ float base=floor(uFog.x), f=uFog.x-base, sum=0.; for(int k=0;k<6;++k){ float e=float(k)-f, w=sin(3.14159*clamp((e+1.)/6.,0.,1.)); w*=w*exp2(-e*.12); vec3 off=fract(vec3(.37,.71,.13)*(base+float(k)))*64.; float n=ns(p*exp2(e)*2.1+off+vec3(0.,0.,uFog.w*.05*float(k+1))); sum+=w*(.33-abs(n*2.-1.)*1.2); } return sum; }
// Inside the cloud gas falls to the middle, turns ever faster and lies down flat. Its lumps are as large as a share of the way to the middle, so there is always detail before the camera: a lump keeps its place while the camera comes, for the size goes by the place, not by the camera.
// x: how thick, y: how much light of the star gets to it. kInner: where the disc of the Sun begins, 41 of its units (CORE in cosmos.js).
const float kInner=.0186;
vec2 falling(vec3 p,float r){ float l=log2(r), flat_=smoothstep(.95,.10,r), an=-2.1*flat_*l+uFog.w*.02, sn=sin(an), cs=cos(an); vec3 y=vec3(cs*p.x+sn*p.y,cs*p.y-sn*p.x,p.z*mix(1.,1.7,flat_)), to=normalize(y)*.36; float o=floor(l), f=l-o, n=0., m=0.;
  for(int i=0;i<2;++i){ float e=o+float(i), w=i==0?1.-f:f; vec3 q=y*exp2(-e)*2.6+fract(vec3(.37,.71,.13)*(e+40.))*64.; q+=(ns(q*.9+30.)-.5)*1.1; n+=w*(ns(q)*.45+(1.-abs(ns(q*2.3+9.)*2.-1.))*.33+ns(q*5.3)*.22); m+=w*ns(q-to); }
  float even=1./sqrt(f*f+(1.-f)*(1.-f)); n=.5+(n-.5)*even; m=.5+(m-.5)*even; float up=p.z/r/mix(1.6,.27,flat_);
  return vec2(smoothstep(.47,.72,n)*exp(-up*up)*smoothstep(kInner*.35,kInner*1.1,r),exp(-4.*smoothstep(.36,.66,m))); }
void main(){ vec3 d=normalize(vD), c=vec3(0.);
  // The wall the light last came from, with the map of Planck: a hundred-thousandth of a difference, drawn as a tenth.
  if(uFog.z>.0005 || uFog.y>.0005){ float l=atan(d.y,d.x), b=asin(clamp(d.z,-1.,1.)); float m=textureLod(tex1,vec2(fract(.5-l/6.2831853),.5-b/3.14159265),0.).g; m=clamp((m-.5)*1.5+.5,0.,1.);
    c=glow(mix(uCold.rgb,uHot.rgb,m),.12+.72*m)*uFog.z; }
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  if(uFog.y>.002){ float T=1., t=.32; vec3 L=vec3(0.); for(int i=0;i<FOG;++i){ float s=t*.2; vec3 p=d*(t+s*j); float k=smoothstep(-.55,1.25,lumps(p)), a=1.-exp(-s*uFog.y*(.25+5.*k*k*k)); vec3 q=glow(mix(uCold.rgb,uHot.rgb,k),k)*mix(1.6,.45,smoothstep(.3,3.,t)); L+=T*a*q; T*=1.-a; t+=s; if(T<.02)break; }
    c=L+T*c; }
  if(uShow.w>.002){ float k=smoothstep(-1.1,1.35,lumps(d*.8)); c=mix(c,glow(vec3(.80,.70,1.05),k)*1.1,uShow.w); }
  // The cloud the Sun was born in: cold dust before warm light, and the light gathers in the middle. The camera falls through it down to the disc, a thousandfold nearer, so steps go by the distance from the middle.
  if(uShow.z>.002){ float T=1., D=uSky.x, t=max(D-1.75,0.), hot=smoothstep(3.6,.6,D), inside=smoothstep(4.5,2.2,D); vec3 L=vec3(0.), sky=milky(d)*uSky.z, eye=uBack.xyz*D; j=fract(j+uFog.w*37.);
    for(int i=0;i<CLOUD*3;++i){ vec3 p=eye+d*t; float far_=max(length(p),kInner*.35), s=min(3.5/float(CLOUD),min(.24*far_,max(.06*far_,.33*abs(p.z)))*36./float(CLOUD)); p+=d*s*j; float r0=length(p); if(r0>2.4&&dot(p,d)>0.)break; float in_=smoothstep(1.3,.6,r0);
      if(in_<1.){ float r=r0*(1.+.85*(ns(p*1.15+vec3(40.,7.,2.))-.5)+.35*(ns(p*3.1+vec3(4.,17.,2.))-.5)); if(r<1.7){ vec3 q=p*2.1+vec3(3.,1.,uFog.w*.015); q+=(ns(q*.9+30.)-.5)*1.3;
        float big=ns(q)*.6+ns(q*2.1+9.)*.4, n=big*.62+(1.-abs(ns(q*4.3+3.)*2.-1.))*.25+ns(q*9.1)*.13, k=smoothstep(.53,.74,n+.20*exp(-r*r*3.))*smoothstep(1.7,.8,r), a=1.-exp(-s*k*13.*(1.-in_)*mix(1.,smoothstep(.15,1.5,t),inside));
        // Light of the newborn star falls on the side that looks to it; a blue neighbour lights the rim from outside.
        vec3 b=q-normalize(p)*.42, e=q+vec3(-.25,.3,.3); float shade=exp(-5.*smoothstep(.45,.7,ns(b)*.6+ns(b*2.1+9.)*.4)), rim=exp(-6.*smoothstep(.42,.66,ns(e)*.6+ns(e*2.1+9.)*.4));
        vec3 lit=vec3(.016,.009,.008)+vec3(1.5,.62,.22)*hot*shade*.16/(r*r+.05)+vec3(.13,.24,.52)*rim*smoothstep(.3,1.4,r)*.42+vec3(.42,.10,.07)*rim*smoothstep(.6,1.5,r)*.30; L+=T*a*lit; T*=1.-a; } }
      if(in_>0.&&r0>kInner*.35){ vec2 g=falling(p,r0); float a=1.-exp(-s/r0*g.x*in_*mix(5.,2.6,smoothstep(.12,.6,r0))*smoothstep(.05,.9,t/r0)), out_=smoothstep(.02,.45,r0); L+=T*a*.72*(vec3(.018,.013,.014)+hot*(mix(vec3(.40,.24,.17),vec3(.62,.25,.09),smoothstep(.02,.12,r0))*mix(1.,.9,out_)*g.y*.8+vec3(.21,.175,.38)*(1.-.75*hot)*(.25+.75*g.y)*out_+vec3(.08,.07,.13)*hot*(1.-g.y)*g.x)); T*=1.-a; }
      t+=s; if(T<.02)break; }
    float s=dot(-uBack.xyz,d); L+=T*sky+(T+.6*hot*hot*hot)*(1.-uSky.w*uMood[0].x)*vec3(1.,.8,.55)*hot*(.00022/(1.0001-s)+.02*exp(-(1.-s)*60.))*step(0.,s); c=mix(c+sky,L,uShow.z); }
  else c+=milky(d)*uSky.z;
  o=vec4(c,1.); }
)";
    // The beginning as it is usually drawn: a point in the dark, a flash, and a ball of light that grows until the camera is inside. uPass.z: seconds since the flash.
    static constexpr const char* kSwell="float swell(float t){ return t<=0.?0.:1.7*(1.-exp(-t*2.6))+.052*t*t*t+.12*t*t; }\n";
    // Before it bursts the point is a white hole, a black one run backwards: no surface, only light, and all of it goes outwards. whole(): the radius of its disc on the sky.
    static constexpr const char* kWhole=R"(
float whole(float t){ return .26*mix(.05,1.,smoothstep(-6.4,-2.6,t))*(1.-.80*smoothstep(-1.1,-.15,t)); }      // at the end what flew out has gone, and only the point is left
vec3 pole(float t){ return normalize(uUp.xyz+uBack.xyz*(.25+.05*sin(t*.5))+uRight.xyz*(.30-.035*t)); }      // of the sheet of light that leaves it
)";
    // Light is bent as by a mass without spin: a ray is followed step by step, lengths in radii of the horizon, 2.598 of which are the disc seen from afar.
    // What would fall into a black hole here meets nothing but light; the sheet behind it is seen over its edge and under it, and thin rings stand at the rim.
    static constexpr const char* kWhiteF=R"(
in vec3 vD; layout(location=0) out vec4 o;
// The sheet: streaks that run outwards, stretched along their way, thrown a little to the side.
vec3 sheet(vec3 p,vec3 n,float r,float t,float gone){ vec3 e1=normalize(cross(n,vec3(.31,.2,.93))), e2=cross(n,e1); float a=atan(dot(p,e2),dot(p,e1))+1.7/sqrt(r)+t*.10, l=log(r), out_=l*2.1-t*2.6; vec2 c=vec2(cos(a),sin(a));
  float q=ns(vec3(c*5.,out_))*.55+ns(vec3(c*15.,out_*1.9+7.))*.45, thin=pow(1.-abs(ns(vec3(c*24.,out_*1.2+3.))*2.-1.),6.), wave=pow(.5+.5*cos(l*5.5-t*5.2),9.);
  float k=smoothstep(2.1,2.9,r)*smoothstep(15.5,5.,r)*smoothstep(gone,gone*1.5+.01,r)*1.25/(r+.8);
  return mix(vec3(1.9,2.1,2.5),mix(vec3(.55,.75,1.9),vec3(.75,.38,1.35),smoothstep(6.,12.,r)),smoothstep(2.,6.5,r))*k*(.12+3.6*smoothstep(.40,.72,q)+2.2*thin+1.3*wave); }
void main(){ vec3 d=normalize(vD), e=uBack.xyz*uPass.w, L=vec3(0.); float t=uPass.z, S=whole(t), lit=smoothstep(-6.9,-6.2,t), end=smoothstep(-1.5,-.35,t), px=uView.w*uPass.w, m=dot(-e,d); if(m<=0.)discard;
  vec3 near=e+d*m; float h=length(near), w=max(S,1.2*px), hole=S/2.598, x=h/w;
  // The glare, with rays of light in it that run outwards.
  vec2 v=vec2(dot(near,uRight.xyz),dot(near,uUp.xyz))/max(h,1e-5); float ray=ns(vec3(v*3.2,log(x+.2)*1.1-t*1.5))*.6+ns(vec3(v*9.,log(x+.2)*1.6-t*2.4+5.))*.4, open=smoothstep(-6.2,-3.6,t);
  L+=vec3(.50,.66,1.35)*(mix(.34,.025,open*(1.-end))/(x*x+.5)+mix(.040,.022,open*(1.-end))/(x+.5)*exp(-h*1.1))*(1.+3.*end); L+=vec3(.42,.52,1.30)*open*(1.-end)*pow(smoothstep(.40,.85,ray),1.6)*exp(-x*.28)/(.7+x*.35)*smoothstep(1.4,3.4,x)*.7;
  vec2 r2=vec2(dot(near,uRight.xyz),dot(near,uUp.xyz)); L+=vec3(.42,.58,1.25)*S*(1.+7.*end)*(exp(-abs(r2.y)/(px*1.3+.004))*exp(-abs(r2.x)*1.1)*1.6);
  float R=17., T=1.; if(S>2.2*px&&h<R*hole){ vec3 n=pole(t), p=(near-d*sqrt(max(R*R*hole*hole-h*h,0.)))/hole, y=d; float H=dot(cross(p,y),cross(p,y)), z=dot(p,n), gone=1.+end*13.; bool in_=false;
    for(int i=0;i<WAYS;++i){ float r=length(p); if(r<1.02){ in_=true; break; } if(r>R+.5)break; float s=clamp(r*.11+(r-1.5)*.04,.05,1.3); 
      vec3 half_=y-p*(1.5*H/(r*r*r*r*r))*s*.5, c=p+half_*s; float rc=length(c); vec3 was=p, y0=y; y=half_-c*(1.5*H/(rc*rc*rc*rc*rc))*s*.5; p=c;
      float z1=dot(p,n); if(z*z1<0.){ float f=z/(z-z1); vec3 g=was; for(int q=0;q<2;++q){ g=was+(y0+(half_-y0)*f)*s*f; f=clamp(f+dot(g,n)/(z-z1),0.,1.); } g=was+(y0+(half_-y0)*f)*s*f; float rg=length(g); vec3 c1=sheet(g,n,rg,t,gone)*open; L+=T*c1; T*=1.-.45*clamp(max(c1.x,c1.z)*.35,0.,1.); } z=z1; }
    if(in_)L+=T*vec3(5.4,5.8,6.6); }
  else if(h<w*1.3)L+=vec3(5.4,5.8,6.6)*smoothstep(1.15,.75,x);
  o=vec4(L*lit*(1.-smoothstep(.04,.12,t)),0.); }
)";
    static constexpr const char* kBlastF=R"(
in vec3 vD; layout(location=0) out vec4 o;
void main(){ vec3 d=normalize(vD), e=uBack.xyz*uPass.w, L=vec3(0.); float t=uPass.z, m=dot(-uBack.xyz,d), off=length(d+uBack.xyz*m)/max(m,1e-3), T=1.; if(m<=0.)off=9.;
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
  float t=uPass.z; vec3 w,v; float k; if(t<=0.){
    // Before the blast: what the white hole throws out, more of it along the sheet; it slows as it climbs and fades. Nothing ever comes back.
    vec3 n=pole(t), m=ball(a.x,a.y); m=normalize(m-n*dot(m,n)*(a.w<.6?.85:0.)); float S=whole(t), life=fract(a.z+(t+8.)*(.16+.22*b.x)), end=smoothstep(-1.5,-.5,t), far=5.+15.*b.y*b.y, back_=max(life-.022,0.); vec3 side=cross(n,m)*.35;
    w=normalize(m+side*(1.-life))*.26*(1.+far*pow(life,.62))-uBack.xyz*uPass.w; v=normalize(m+side*(1.-back_))*.26*(1.+far*pow(back_,.62))-uBack.xyz*uPass.w;
    k=smoothstep(-5.6,-3.2,t)*(.06+.94*pow(b.z,6.))*smoothstep(0.,.10,life)*pow(1.-life,1.5)*step(life,(t+7.)*.4)*(1.-end)*smoothstep(.16,.42,life)*.6; }
  uint g=mixed(uint(a.w*90.)+7u); vec3 n=normalize(mix(ball(part(g),part(mixed(g))),ball(a.x,a.y),b.w<.66?.07+.12*b.x:1.)); float f=.35+(b.w<.66?.75+.55*part(g+5u):.85)*pow(a.z,.8), R=swell(t)*f, was=swell(t-.05-.03*t)*f;
  if(t>0.){ w=n*R-uBack.xyz*uPass.w; v=n*was-uBack.xyz*uPass.w; } float z=-dot(w,uBack.xyz), y=-dot(v,uBack.xyz); if(t>0.)k=smoothstep(.0,.12,t)*smoothstep(5.6,3.4,t)*smoothstep(.25,1.2,min(z,y))*(.12+2.6*pow(b.y,7.));
  if(k<.003 || min(z,y)<.2){ gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=vec3(0.); return; }
  vec4 A=seat(w), C=seat(v); vec2 side=vec2(uRight.w/uUp.w,1.), p=A.xy/A.w*side, q=C.xy/C.w*side, l=p-q; float len=length(l), s=max((t>0.?.0035:.0022)*(.5+b.z)/z/uUp.w,1.1*uView.w/uUp.w); l=len>1e-6?l/len:vec2(1.,0.); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vQ=c*2.; p=(p+q)*.5+l*c.x*(len*.5+2.*s)+vec2(-l.y,l.x)*c.y*2.*s; vC=mix(vec3(.95,.95,1.3),mix(vec3(1.35,.72,.32),vec3(.75,.60,1.35),step(.62,b.x)),smoothstep(.15,1.6,t))*k*(.9+1.6*exp(-t*1.3)); if(t<=0.)vC=mix(vec3(.28,.50,1.45),vec3(.85,.95,1.4),b.w*b.w)*k*.62; gl_Position=vec4(p/side,0.,1.); }
)";
    // Points of matter. The same place as start() of cosmos.py, in whole numbers: a float forgets the last digits of a long sequence.
    // The web beyond its box, on the way out. Space there is like space here: farther boxes hold the same web, each turned its own way so that no pattern shows (in the three widest balls they are drawn larger than they are, up to eight times, or the threads would be finer than a pixel). The points stand in balls round our Galaxy, each twice as wide as
    // the one before; as the camera draws off, the smallest goes out and a wider one comes for it. The farther off, the younger what is seen: the galaxies turn blue, and towards the relic light there are fewer and fewer. Past it space goes on: its light has not come to us, so galaxies are drawn there faintly, as grown as ours.
    static constexpr const char* kFarV=R"(
uint mixed(uint x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^x>>16; }
float gAge=0., gWide=1., gOut=0.;
// p: a place in the box of ours, -.5..5; gives the place in the wide web, l how bright it is there. which: the number of the point.
vec3 beyond(vec3 p,uint which,out float l){ float r=length(p); l=smoothstep(.5,.34,r); if(uVast.x<.5)return p;
  float x=log2(max(length(uView.xyz),1e-6)*2.), slot=float(which&3u), o=slot+4.*floor((x+2.-slot)*.25), e=o-x, last=(which&12u)==12u?99.:floor(log2(uVast.y*2.))+1.;      // a quarter of the points goes on past the edge; o: the ball, from x-2 to x+2
  if(o<=0.){ if(o>-4.)l*=smoothstep(-2.,-1.1,e); return p; }      // our own box, till the point goes out into a wider ball
  gOut=1.; l=(o>=last?1.:smoothstep(-2.,-.4,e))*(o>last?1.:smoothstep(2.,1.1,e)); o=min(o,last); float R=.5*exp2(o), big=exp2(max(o-5.,0.)), C=R/big; uint h=mixed(which*5u+uint(o)*7919u+11u), h1=mixed(h+1u), h2=mixed(h+2u);
  vec3 n=floor((vec3(h>>8,h1>>8,h2>>8)/16777216.*2.-1.)*C+.5); if(dot(n,n)>.5){ uvec3 c=uvec3(ivec3(n)+512); uint t=mixed(c.x+c.y*1024u+c.z*1048576u); if((t&1u)>0u)p=p.yzx; if((t&2u)>0u)p=p.yxz; p*=vec3((t&4u)>0u?-1.:1.,(t&8u)>0u?-1.:1.,(t&16u)>0u?-1.:1.); } p=(p+n)*big; r=length(p);
  l*=smoothstep(R,R*.35,r); gAge=r/uVast.y; l*=(last>98.?max(smoothstep(.90,.25,gAge),.95*smoothstep(1.,1.12,gAge)):smoothstep(.90,.25,gAge))*mix(1.,.30,smoothstep(30.,300.,length(uView.xyz))); gWide=max(length(uView.xyz)*.9,1.); return p; }
vec3 aged(vec3 c){ return mix(c,vec3(.45,.70,1.25)*max(c.r,max(c.g,c.b)),smoothstep(.12,.60,gAge)*(1.-smoothstep(.95,1.05,gAge))*.85); }      // past the edge none is seen younger
)";
    // The edge of what can be seen: from there the relic light comes to us, whichever way we look, so it is a ball with us in the middle, with the map of Planck on it. The camera goes out through it.
    static constexpr const char* kEdgeF=R"(
in vec3 vD; layout(location=0) out vec4 o;
vec3 wall(vec3 n){ float l=atan(n.y,n.x), b=asin(clamp(n.z,-1.,1.)); float m=textureLod(tex1,vec2(fract(.5-l/6.2831853),.5-b/3.14159265),0.).g; m=clamp((m-.5)*1.5+.5,0.,1.); return glow(mix(vec3(1.,.42,.10),vec3(1.,.62,.27),m),.10+.74*m); }
void main(){ vec3 d=normalize(vD), e=uView.xyz/uVast.y; float m=-dot(e,d), h=length(cross(e,d)), px=uView.w*uBack.w*max(m,.05); vec3 c=vec3(0.); float in_=smoothstep(1.+px,1.-px,h); if(in_>0.){ float w=sqrt(max(1.-h*h,0.)), far=m+w, near=m-w, rim=min(1./max(w,.12),6.);
    if(far>0.) c+=wall(normalize(e+d*far))*(.016+.050*rim); if(near>0.) c+=wall(normalize(e+d*near))*(.004+.050*rim)*smoothstep(0.,.9,near); c*=in_; }
  c+=vec3(1.,.50,.18)*.10*exp(-max(h-1.,0.)*16.)*step(0.,m)*(1.-in_)*smoothstep(1.,1.6,length(e)); o=vec4(c*uVast.z,0.); }
)";
    static constexpr const char* kWebV=R"(
uniform highp sampler2D tex0; uniform highp sampler2D tex1; out vec2 vQ; out vec3 vC;
void main(){ int i=gl_InstanceID; ivec2 at=ivec2(i&511,i>>9); vec4 v=mix(texelFetch(tex0,at,0),texelFetch(tex1,at,0),uKey.x)*vec4(vec3(uKey.y),uKey.y);
  vec3 q=vec3(uvec3(uint(i)+1u)*G+0x80000000u)/4294967296.+(vec3(mixed(uint(i)*3u),mixed(uint(i)*3u+1u),mixed(uint(i)*3u+2u))/4294967296.-.5)/24., p=fract(q+v.xyz-uFocus.xyz+.5)-.5; float lit; p=beyond(p,uint(i),lit); vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), wide=uPass.x;
  float den=v.w, warm=smoothstep(1.5,7.,den), px=uView.w*uPass.x*uBack.w+uView.w*(1.-uPass.x), shut=clamp(length(uView.xyz)/.16,.06,1.), size=(wide>.5?.013:mix(.0011,.0007,warm))*shut*gWide, s=max(size,1.25*px*z), light=min(size*size/(s*s),1.);
  float k=uShow.x*lit*smoothstep(.0,uVast.x>.5?max(.05,.7*length(uView.xyz)):.05,z)*(wide>.5?shut*mix(1.,.3,smoothstep(1.,30.,gWide)):1.);      // shut: beside the Milky Way the knots are drawn no larger than galaxies, far ones, not blots before the lens
  vec3 c=mix(mix(vec3(.10,.17,.42),vec3(.46,.34,.80),smoothstep(-1.,3.5,den)),vec3(1.,.66,.36),warm)*(wide>.5?.012+.03*smoothstep(0.,5.,den):.16+.75*smoothstep(-1.,6.,den))*pow(light,.8);
  c=aged(c)*k; if(max(c.r,c.b)<.0006 || z<.002) { gl_Position=vec4(0.,0.,-2.,1.); vQ=vec2(0.); vC=c; return; }
  vQ=(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*2.; vC=c; gl_Position=seat(w+(uRight.xyz*vQ.x+uUp.xyz*vQ.y)*s); }
)";
    static constexpr const char* kDotF="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float r=dot(vQ,vQ); o=vec4(vC*max(exp(-r*1.3)-.0055,0.),0.); }\n";
    // Galaxies of the web. A crest that has fallen together lights up: blue at first, and around it the neutral fog of hydrogen clears.
    static constexpr const char* kLightsV=R"(
uniform highp sampler2D tex0; out vec2 vQ; out vec3 vC; flat out vec3 vN;
void main(){ int G=int(uVast.w), copy=G>0?gl_InstanceID/G:0, i=G>0?gl_InstanceID%G:gl_InstanceID, x=i&127, y=i>>7; vec4 a=texelFetch(tex0,ivec2(x,y+int(uKey.z)),0), b=texelFetch(tex0,ivec2(x,y+int(uKey.z+uKey.w)),0), one=texelFetch(tex0,ivec2(x,y),0); float light=texelFetch(tex0,ivec2(x,y+int(uKey.w)),0).w;
  vec3 p=mix(a.xyz,b.xyz,uKey.x); if(uKey.y<1.){ p=a.xyz; } p=fract(p-uFocus.xyz+.5)-.5; float lit, h=fract(float(i)*.618034); p=beyond(p,uint(i)*9u+uint(copy),lit); if(copy>0)lit*=gOut;      // our own box has each of them once
 
  // The very first stars stand in small clumps the calculation does not see: where the great crests are, but earlier.
  float born=one.w*mix(.42,1.,smoothstep(.12,.45,one.w)), age=uFocus.w/max(born,.02), on=smoothstep(.97,1.1,age); vec3 w=p-uView.xyz; float z=-dot(w,uBack.xyz), young=smoothstep(3.2,1.,age)*smoothstep(.45,.15,uFocus.w);
  vec3 c=mix(mix(vec3(.62,.76,1.),vec3(1.,.80,.56),clamp(smoothstep(.2,.9,uFocus.w)*(.35+.9*light)-.25*h,0.,1.)),vec3(.55,.78,1.15),young); float k=uShow.x*on*lit*smoothstep(0.,uVast.x>.5?max(.03,.5*length(uView.xyz)):.03,z), px=uView.w*mix(1.,uBack.w,uPass.x), size, s;
  if(uPass.x>.5){ size=.006+.03*smoothstep(1.,2.2,age)*(.5+light); s=size; k*=.085*smoothstep(.02,.06,uFocus.w)*smoothstep(.22,.12,uFocus.w); c=vec3(.25,.42,1.); }
  else { size=mix(.0007,.0021,light*light)*(1.+.8*young)*smoothstep(.02,.3,uFocus.w+.12)*gWide*(uVast.x>.5?mix(.35,1.,smoothstep(.006,.09,length(uView.xyz))):1.); c=aged(c); s=max(size,1.1*px*z); float m=min(size*size/(s*s),1.); k*=(.5+3.*light*light+2.5*young)*pow(m,.55); }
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
  c*=uShow.y*uForm.z*mix(.30,1.,smoothstep(.6,14.,exp2(uSun.z))); o=vec4(c,min(max(c.r,max(c.g,c.b))*1.1,.92)); }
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
void main(){ vec3 c=texture(tex0,vUv).rgb+texture(tex1,vUv).rgb*.32; vec2 q=vUv-.5; c*=1.-.5*dot(q,q); c*=1.15; c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); c=pow(clamp(c,0.,1.),vec3(1./2.2)); o=vec4(clamp(c+(fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5)/255.,0.,1.),1.)*uPass.x; }
)";
};

} // namespace genesis::world

#pragma once
// Torn low clouds in valleys: banks over the floor and rags that cling to the slopes, as after rain or at dawn. One can fly
// through them. A ray march of its own (Volume.h) under the clouds, over the height of the land around the eye, which is read
// into a small sheet: the ground there, the floor of the valley it belongs to and how high the slopes stand round it. Where there
// are no slopes there is none of it: a plain lies clear.
#include "Clouds.h"
#include <cstring>
#include <functional>
#include <limits>

namespace genesis::world {

struct MistQuality { double scale=.4; int steps=44; static MistQuality phone() { return {.25,22}; } };

class Mist final : public Layer {
public:
    struct Hooks {
        std::function<bool(int, Vec, double&)> height;      // of the land over the radius, m; false: not known yet
        Clouds* clouds=nullptr;                             // their noise, their air, their shade
    };
    explicit Mist(Hooks h, MistQuality q={}) : hooks_(std::move(h)), quality_(q) {}
    const char* name() const override { return "mist"; }
    int host() const override { return body_; }

    double want=0;              // how much of it there is to be, 0..1, set once a frame before prepare(); it comes and goes within seconds
    void instant(bool on) { instant_=on; }
    double amount() const { return have_; }
    bool drawn() const { return drawn_; }
    /// How far the land around the eye rises over its valley floors, m: without slopes there is nothing for it to lie between.
    double relief() const { return relief_; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.altitude>kHigh || !hooks_.clouds) { if (f.body==body_) { drawn_=false; body_=-1; have_=0; relief_=0; } return; }
        drawn_=false;
        if (f.body!=body_) { body_=f.body; have_=0; relief_=0; row_=0; laid_=false; }
        survey(dev,f);
        const double to=laid_ ? want*(1-ramp(kHigh*.25,kHigh,f.altitude)) : 0;
        have_=instant_ ? to : have_+(to-have_)*(1-std::exp(-double(f.dt)/2.5)); if (std::fabs(to-have_)<.002) have_=to;
        if (have_<.01) { seen_=asks_=false; forget(dev); return; }
        const CloudAir* air=hooks_.clouds->air(f.body); const auto* sky=hooks_.clouds->sky(f.body); if (!air || !sky || broken_) return;
        if (!built_) {
            built_=true; const std::string own=std::string("uniform highp sampler3D tex0; uniform sampler2D tex1,tex2;\n#define uNoise tex0\n#define uLand tex1\n#define uDepth tex2\n")+kBlock+CloudAir::glsl(3);
            if (!pass_.init(dev,own+kHooks,5,true)) broken_=true;
            Program::Desc d{std::string(kPlaceGlsl)+kNames+kLensGlsl+VolumePass::kAtGlsl+CloudAir::glsl(3)+kPlace,4+CloudAir::kTextures,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=true;
            if (!broken_ && !place_.init(dev,"mist in the picture",d)) broken_=true;
            Program::Desc k{std::string(kPlaceGlsl)+kKeep,1,1,{gfx::PixelFormat::RGBA8}}; k.behind=true; if (!broken_ && !keep_.init(dev,"what stands in the mist",k)) broken_=true;
            if (broken_) { std::fprintf(stderr,"mist: %s%s\n",pass_.error().c_str(),place_.error().c_str()); return; }
        }
        const bool a=pass_.ready(dev), b=place_.ready(dev), c=keep_.ready(dev); if (!a || !b || !c) { broken_=pass_.broken() || place_.broken() || keep_.broken(); return; }
        time_+=f.dt;
        lens_=Lens::of(f); fill(f,sky->radius);
        VolumePass::Shot s; s.lens=lens_; s.move=seen_ ? f.eye-eye_-wind_*double(f.dt) : Vec{}; s.reset=!seen_ || planet::length(s.move)>std::max(f.altitude,50.)*.6;
        s.width=std::max(2,int(std::ceil(f.width*quality_.scale))); s.height=std::max(2,int(std::ceil(f.height*quality_.scale))); s.steps=quality_.steps;
        for (int i=instant_ ? 14 : 1;i>0;--i) {
            drawn_=pass_.draw(dev,hooks_.clouds->noise(),s,[&] { dev.setTexture(1,land_); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setUniforms(1,&block_,sizeof(block_)); });
            s.move={}; s.reset=false;
        }
        eye_=f.eye; seen_=drawn_;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const CloudAir* air=hooks_.clouds ? hooks_.clouds->air(f.body) : nullptr; if (!drawn_ || f.body!=body_ || !air) return;
        // Trees and stones are not in the depth the march knows; where they stand tells the picture before this one.
        const auto put=[](Lens4& v, const Lens& l) { std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); };
        const Lens now=Lens::of(f); struct { Lens4 now, was; float4 move; } v{}; put(v.now,now); put(v.was,past_); v.move=pack(f.eye-pastEye_,past_.wide[0]>0 && met_.valid() && planet::length(f.eye-pastEye_)<std::max(f.altitude,20.)*.5 ? 1 : 0);
        place_.use(dev); dev.setTexture(0,pass_.color()); dev.setTexture(1,pass_.far()); dev.setTexture(2,f.groundDepth); air->bind(dev,3); dev.setTexture(3+CloudAir::kTextures,met_.valid() ? met_ : pass_.color()); dev.setUniforms(0,&v,sizeof(v)); dev.draw(3);
        seenBy_=now; seenEye_=f.eye; asks_=true;
    }
    /// The depth of the whole picture, after its pass has ended: kept for the next one as distances.
    void remember(gfx::Device& dev, gfx::TextureHandle depth) {
        if (!asks_) return; asks_=false; gfx::TextureInfo t{}; if (!dev.textureInfo(depth,t) || t.width<2) return;
        if (t.width!=metW_ || t.height!=metH_ || !met_.valid()) { drop(dev,met_); met_=target(dev,metW_=t.width,metH_=t.height,gfx::PixelFormat::RGBA8,false,"what stands in the mist"); }
        if (!met_.valid() || !openTargets(dev,{met_},false,false)) return;
        keep_.use(dev); dev.setTexture(0,depth); dev.setUniforms(0,seenBy_.clip,sizeof(seenBy_.clip)); dev.draw(3); dev.endPass(); past_=seenBy_; pastEye_=seenEye_;
    }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev,land_); forget(dev); laid_=seen_=false; row_=0; body_=-1; } }
    void shutdown(gfx::Device& dev) override { drop(dev,land_); forget(dev); pass_.shutdown(dev); place_.shutdown(dev); keep_.shutdown(dev); }

private:
    static constexpr int kSide=64; static constexpr double kHalf=8e3, kWide=4, kHigh=1.2e4;       // half the side of the near sheet, m; the wide one is so many times larger
    struct Block { float4 eye, band, x, y, at[3], up; };
    struct Lens4 { float lens[4]; float4 x, y, z; float clip[4]; };
    void forget(gfx::Device& dev) { drop(dev,met_); past_.wide[0]=0; }
    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static std::uint16_t halfOf(float v) { std::uint32_t b; std::memcpy(&b,&v,4); const std::uint32_t s=(b>>16)&0x8000u; const int e=int((b>>23)&255)-112; if (e<=0) return std::uint16_t(s); if (e>=31) return std::uint16_t(s|0x7bffu); return std::uint16_t(s|std::uint32_t(e)<<10|((b>>13)&1023u)); }

    // The land in two squares around the eye, some rows a frame; anew when the eye has gone a quarter of the near one, or has come down to where finer tiles are.
    void survey(gfx::Device& dev, const Frame& f) {
        const Vec up=planet::normalize(f.eye); age_+=f.dt;
        if (row_<0 && (planet::length(up-mid_)*f.radius>kHalf*.25 || age_>(relief_>0 ? 20 : 4))) row_=0;
        if (row_<0) return;
        if (row_==0) { next_=up; nx_=planet::normalize(planet::cross(std::fabs(up.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},up)); ny_=planet::cross(up,nx_); raw_.assign(kSide*kSide*2,0); }
        for (int n=instant_ ? kSide*2 : 4;n>0 && row_<kSide*2;--n,++row_) for (int i=0;i<kSide;++i) {
            const double half=(row_<kSide ? kHalf : kHalf*kWide)/f.radius, u=((i+.5)/kSide*2-1)*half, v=((row_%kSide+.5)/kSide*2-1)*half; double h=0;
            if (!hooks_.height(body_,planet::normalize(next_+nx_*u+ny_*v),h)) { row_=0; return; }
            raw_[std::size_t(row_*kSide+i)]=float(h);
        }
        if (row_<kSide*2) return;
        row_=-1; age_=0; mid_=next_; x_=nx_; y_=ny_; low_=1e9f; high_=-1e9f; double sum=0;
        // The floor: the lowest land within two kilometres, softened, so that a bank lies level across its valley and goes down with the river. The slopes: the highest within the same.
        std::vector<float> land[2], floor[2], wall[2];
        for (int k=0;k<2;++k) {
            land[k].assign(raw_.begin()+k*kSide*kSide,raw_.begin()+(k+1)*kSide*kSide); const int wide=k ? 2 : 8, soft=k ? 1 : 4;
            floor[k]=most(land[k],wide,-1); wall[k]=most(land[k],wide,1); for (int n=0;n<3;++n) floor[k]=mean(floor[k],soft); for (int n=0;n<2;++n) wall[k]=mean(wall[k],soft);
            for (const float h:floor[k]) low_=std::min(low_,h), high_=std::max(high_,h);
        }
        for (std::size_t i=0;i<land[0].size();++i) sum+=std::max(land[0][i]-floor[0][i],0.f);
        relief_=sum/double(kSide*kSide); base_=(low_+high_)*.5f;
        std::vector<std::uint16_t> t(raw_.size()*4); for (std::size_t i=0;i<raw_.size();++i) { const std::size_t k=i/(kSide*kSide), j=i%(kSide*kSide); t[i*4]=halfOf(land[k][j]-base_); t[i*4+1]=halfOf(floor[k][j]-base_); t[i*4+2]=halfOf(float(ramp(90,320,wall[k][j]-floor[k][j]))); t[i*4+3]=halfOf(1); }
        drop(dev,land_); gfx::TextureDesc d; d.width=kSide; d.height=kSide*2; d.format=gfx::PixelFormat::RGBA16F; d.data=t.data(); d.label="land under the mist"; land_=dev.createTexture(d); laid_=land_.valid();
    }
    // The least (side -1) or the greatest height in a circle of cells: a square one leaves straight edges in the fog.
    static std::vector<float> most(const std::vector<float>& a, int r, float side) {
        std::vector<float> b(a.size());
        for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) { float m=-1e9f; for (int y=std::max(0,j-r);y<=std::min(kSide-1,j+r);++y) for (int x=std::max(0,i-r);x<=std::min(kSide-1,i+r);++x) if ((x-i)*(x-i)+(y-j)*(y-j)<=r*r) m=std::max(m,a[std::size_t(y*kSide+x)]*side); b[std::size_t(j*kSide+i)]=m*side; }
        return b;
    }
    static std::vector<float> mean(const std::vector<float>& a, int r) {
        std::vector<float> b=a, c(a.size());
        for (int turn=0;turn<2;++turn) {
            const int si=turn ? kSide : 1, sj=turn ? 1 : kSide;
            for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) { float m=0; int n=0; for (int k=std::max(0,i-r);k<=std::min(kSide-1,i+r);++k,++n) m+=b[std::size_t(j*sj+k*si)]; c[std::size_t(j*sj+i*si)]=m/float(n); }
            std::swap(b,c);
        }
        return b;
    }
    void fill(const Frame& f, double radius) {
        const Vec up=planet::normalize(f.eye); auto& b=block_; const double high=planet::length(f.eye)-radius;
        wind_=planet::normalize(planet::cross(Vec{0,1,0},up)+Vec{1e-9,0,0})*1.6; way_=way_+wind_*double(f.dt);        // a slow drift, no more: the rags stay with their slope
        b.eye=pack(f.eye,high-base_); b.band={float(have_),float(radius+base_),low_-base_-30,high_-base_+660};
        b.x=pack(x_*(.5/kHalf),planet::dot(f.eye-mid_*radius,x_)*(.5/kHalf)+.5); b.y=pack(y_*(.5/kHalf),planet::dot(f.eye-mid_*radius,y_)*(.5/kHalf)+.5);
        // Rags are longer than high: the noise is squeezed along the vertical, by the height of a place and not by its way from the eye.
        const double w[3]={5200,1900,420}; const Vec q=f.eye-way_;
        for (int i=0;i<3;++i) { const auto turn=[&](double v) { v/=w[i]; return v-25*std::floor(v/25); }; b.at[i]=pack({turn(q.x),turn(q.y+time_*(i==2 ? .5 : 0)),turn(q.z)},1/w[i]); }
        b.up=pack(up,float(1/kWide));
    }

    Hooks hooks_; MistQuality quality_; VolumePass pass_; Program place_, keep_; gfx::TextureHandle land_, met_; int metW_=0, metH_=0; bool asks_=false; Lens past_, seenBy_; Vec pastEye_, seenEye_; Block block_{}; Lens lens_;
    int body_=-1, row_=0; bool laid_=false, seen_=false, drawn_=false, built_=false, broken_=false, instant_=false;
    double have_=0, relief_=0, time_=0, age_=0; float base_=0, low_=0, high_=0; Vec eye_, mid_, x_, y_, next_, nx_, ny_, wind_, way_; std::vector<float> raw_;

    // gEye: from the middle of the body, w: height over the base; gBand: how much, radius of the base, heights between which there is any.
    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 gEye,gBand,gX,gY,gAt[3],gUp; };\n";
    static constexpr const char* kHooks=R"(
float high(vec3 p){ float a=length(gEye.xyz); return gEye.w+(2.*dot(gEye.xyz,p)+dot(p,p))/(length(gEye.xyz+p)+a); }
float gDeep=0., gFree=0.;
// The sheets lie one over the other in one texture. x: the land, y: the floor, z: how much of a valley it is.
vec3 landAt(vec2 q){ vec2 e=abs(q); float far=smoothstep(.40,.48,max(e.x,e.y)); const float c=.5/64.; vec3 l=vec3(0.);
  if(far<1.) l=textureLod(uLand,vec2(clamp(q.x+.5,c,1.-c),clamp(q.y+.5,c,1.-c)*.5),0.).rgb*(1.-far);
  if(far>0.){ q*=gUp.w; l+=textureLod(uLand,vec2(clamp(q.x+.5,c,1.-c),clamp(q.y+.5,c,1.-c)*.5+.5),0.).rgb*far; } return l; }
float mist(vec3 p,float foot,bool fine){ float a=high(p); vec2 q=vec2(dot(p,gX.xyz)+gX.w,dot(p,gY.xyz)+gY.w); vec3 l=landAt(q); float g=a-l.x, v=a-l.y; gDeep=g; gFree=max(v-660.,0.); if(g<-60.||gFree>0.||l.z<=0.) return 0.;
  float there=l.z*(1.-smoothstep(7000.,30000.,length(p))); if(there<=0.) return 0.;      // thinner and more torn with the distance, no edge anywhere
  const mat3 M=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6); vec3 s=p+gUp.xyz*(a*.9);
  vec4 n=textureLod(uNoise,s*gAt[0].w+gAt[0].xyz,log2(max(foot*gAt[0].w*64.,1.))); vec4 m=textureLod(uNoise,M*(s*gAt[1].w)+gAt[1].xyz+(n.agr-.5)*.25,log2(max(foot*gAt[1].w*64.,1.)));
  v=a-landAt(q+(vec2(n.g,m.g)-.5)*.135).y;      // the edge of the floor is torn too
  // A bank over the floor of the valley, of uneven height, and what clings to the slopes over it.
  float tall=mix(20.,300.,smoothstep(.30,.70,n.a)), bank=1.-smoothstep(tall*.35,tall,v), rag=exp(-max(g,0.)/110.)*smoothstep(640.,260.,v)*smoothstep(.38,.62,n.r);
  float x=max(bank,rag)*.62+(n.a-.5)*1.1+(m.r-.5)*1.2+(m.a-.5)*.9-mix(.95,.34,gBand.x)-(1.-there)*.8;
  if(fine&&x>-.35&&foot<40.){ vec3 k=textureLod(uNoise,s*gAt[2].w+gAt[2].xyz,log2(max(foot*gAt[2].w*64.,1.))).rgb; x+=((k.g-.5)*.34+(k.b-.5)*.16)*(1.-smoothstep(12.,40.,foot)); }
  float d=smoothstep(0.,.95,x); return (d*d*.0085+d*.0003)*min(there*3.,1.)*gBand.x; }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(uDepth,0)), q=uv*n-.5; ivec2 i=ivec2(floor(q)), e=ivec2(n)-1; float z=0.; for(int k=0;k<4;k++) z=max(z,1.-texelFetch(uDepth,clamp(i+ivec2(k&1,k>>1),ivec2(0),e),0).r); return lensFar(z,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){ vec2 a=hit(gEye.xyz,d,gBand.y+gBand.w), b=hit(gEye.xyz,d,gBand.y+gBand.z); s=vec2(0.); if(a.y<=0.) return false; s=vec2(max(a.x,0.),min(a.y,31000.)); if(b.x>0.&&b.x<1e29) s.y=min(s.y,b.x); s.y=min(s.y,end); return s.y>s.x; }
float volumeStep(vec3 p,float t,float foot,float last){ float f=clamp(t*.03,9.,260.); return (last>1e-8?f:max(f*1.8,gFree*.7))*(.7+.6*fract(volumeGrain()*4.+uJit*7.)); }
vec4 volumeMatter(vec3 p,float foot){ return vec4(1.,1.,1.,mist(p,foot,true)); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ vec3 w=gEye.xyz+p, S=aTo.xyz; float r=length(w), mu=dot(w,S)/r, day=smoothstep(-.13,-.02,mu); vec2 roof=cloudOpen(p);
  float over=mist(p+w/r*70.,max(foot,60.),false)*150.; vec3 L=airSky(mu)*.3183*(.35+.65*exp(-over*.7))*mix(1.,.75,smoothstep(0.,-40.,gDeep)); if(aTorch.x>0.) L+=aTorch.rgb*torchBeam(p)*.12;
  if(day<=0.) return L; float od=0., t=0., h=25.; for(int k=0;k<3;k++){ od+=mist(p+S*(t+h*.5),max(foot,h),false)*h; t+=h; h*=2.8; }
  vec3 sun=airSun(r,max(mu,0.))*day; return L+sun*(volumeMany(od,dot(d,S))*roof.x+.06*roof.y); }
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kNames="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,oLens,oX,oY,oZ,oClip,uMove; };\nin vec2 vUv; uniform sampler2D tex0,tex1; uniform highp sampler2D tex2; layout(location=0) out vec4 o;\n";
    static constexpr const char* kKeep=R"(
layout(std140) uniform U0 { vec4 uClip; }; in vec2 vUv; uniform highp sampler2D tex0; layout(location=0) out vec4 o;
// Metres along the view: the logarithm in sixteen bits.
void main(){ float back=1.-texelFetch(tex0,ivec2(gl_FragCoord.xy),0).r, t=back<=0.?1e9:unplace(uClip.x/(back+uClip.y))*uClip.w, l=clamp((log2(max(t,.01))+7.)/32.,0.,1.)*65535.; float h=floor(l/256.); o=vec4(h/255.,floor(l-h*256.)/255.,0.,1.); }
)";
    static constexpr const char* kPlace=R"(
uniform sampler2D tex6;
float met(vec2 uv){ ivec2 z=textureSize(tex6,0); vec2 b=floor(texelFetch(tex6,clamp(ivec2(uv*vec2(z)),ivec2(0),z-1),0).rg*255.+.5); return exp2((b.x*256.+b.y)/65535.*32.-7.); }
// How far this pixel really looks: found where its point stood in the last picture. Below 0: it was not there.
float stands(vec3 d,float along){ if(uMove.w<=0.) return -1.; float t=met(vUv)/along; vec2 u=vUv; for(int i=0;i<2;i++){ vec3 p=d*min(t,1e6)+uMove.xyz; float k=-dot(p,oZ.xyz); if(k<=0.) return -1.;
    u=(vec2(dot(p,oX.xyz),dot(p,oY.xyz))/k/oLens.xy+oLens.zw)*.5+.5; if(any(lessThan(u,vec2(0.)))||any(greaterThan(u,vec2(1.)))) return -1.;
    float a=met(u); vec2 s=(u*2.-1.-oLens.zw)*oLens.xy; t=max(dot((oX.xyz*s.x+oY.xyz*s.y-oZ.xyz)*min(a,1e6)-uMove.xyz,d),.01); } return t>5e5?1e30:t; }
void main(){ vec3 d=lensRay(vUv); if(textureLod(tex0,vUv,0.).a>.9995) discard; float along=lensAlong(d), t, land=lensFar(1.-textureLod(tex2,vUv,0.).r,along), x=stands(d,along); bool before=x>0.&&x<land*.97;
  vec4 c=volumeAt(tex0,tex1,vUv,before||x<0.?land:x,t); if(c.a>.998||t<=0.) discard;
  // Of the mist before the ground so much lies nearer than x: x^3/(x^3+k*t^3), t its middle; k so that at t half of its light has been met, which in a thick one is close behind its front.
  if(before){ float T=clamp(c.a,1e-4,.9999), k=log(T)/log(.5+.5*T)-1.; vec2 q=vec2(x,min(land,1e6))/t; q*=q*q; q/=k+q; float S=pow(T,q.x/q.y); if(S>.998) discard; c=vec4(c.rgb*(1.-S)/(1.-T),S); t=min(t,x); }
  vec3 hazeL, hazeT; airHaze(d,t,hazeL,hazeT); o=vec4(rtsEncodeScene(c.rgb*hazeT+hazeL*(1.-c.a)),1.-c.a); gl_FragDepth=uMove.w>0.?0.:lensDepth(t*.9,along); }
)";
};

} // namespace genesis::world

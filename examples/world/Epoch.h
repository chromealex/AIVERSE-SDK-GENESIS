#pragma once
// A planet at another age: from the dust it grew in to the light of the dying star, whole, as seen from orbit. The look is
// that of examples/atlas/time.js, in the light and the air of the common scene; numbers and maps come from evolution.json
// through age.js. Lava, impacts, steam, the pattern of clouds and coasts are drawn by eye and not computed: the page says so.
// Where the past of the plates is known (examples/planet/drift: Earth), the ball is the bed of the ocean and every plate lies over it
// as a sheet of its own, turned about the centre: it carries its relief, forests and ice, so between two ages it moves and is not faded.
// While it stands, World draws no tiles, sea, plants, animals or craft of this body: they belong to today.
#include "Air.h"
#include <cstring>
#include <vector>

namespace genesis::world {

/// What age.js sends, in its order.
struct EpochState {
    float soil[3], grow, rock[3], melt, sand[3], steam, leaf[3], wet, herb[3], firn;    // linear colours; 0..1
    float level, over, seen, gain;          // of the sea against today's, m; sulphur deck; share of the measured colour; light against today's
    float disc, swallow, star, kelvin;      // dust; inside the star; the star's radius against today's; its heat
    float tint[3], moons;                   // light of the star, linear; do the moons stand already
    float rayleigh, rayleighHeight, mie, mieHeight, mieTint[3], ozone;                  // AirModel
};
static_assert(sizeof(EpochState)==40*4);

class Epoch final : public Layer {
public:
    static constexpr int kPlates=128;
private:
    /// clock: seconds; 1 when plates move; share of today's small relief that is left. plates: turns as x, y, z, w.
    struct Block { float turn[3][4], centre[4], sun[4], eye[4]; EpochState now; float clock[4], plates[kPlates][4]; };
public:
    /// air: textures `first`..`first`+2 and block U2 of the body. sun: slot 1 as the engine wants it.
    explicit Epoch(std::function<void(gfx::Device&, int)> air, std::function<void()> sun) : air_(std::move(air)), sun_(std::move(sun)) {}
    const char* name() const override { return "epoch"; }
    /// The nearest the camera comes, in radii over the ground: the maps know no more.
    static constexpr double kLow=.03;

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+airGlsl(6)+kBlock;
        const std::string vertex=head+kPlaceGlsl+kVertex, body=head+kPlaceGlsl+kNoise+kBody, sheet="#define PLATE\n", dust=head+kNoise+kDust;
        const auto make=[&](const std::string& v, const std::string& f, const char* label) {
            gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.textureSlots=6+CloudAir::kTextures; d.uniformSlots=3; d.label=label;
            const auto s=dev.createShader(d); if (!s.valid()) error_=std::string(label)+": "+std::string(dev.lastError()); return s; };
        body_=make(vertex,body,"epoch"); dust_=make("#define SHELL 12.0\n"+vertex,dust,"epoch dust"); plate_=make(sheet+vertex,sheet+body,"epoch plates"); if (!body_.valid() || !dust_.valid() || !plate_.valid()) return false;
        gfx::PipelineDesc p; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrCount=1; p.stride=12; p.indexType=gfx::IndexType::UInt16; p.shader=body_; p.label="epoch"; bodyPipe_=dev.createPipeline(p);
        // The sheets come first and hide the bed under them; where two of them overlap, the later one lies on top.
        p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.stride=16; p.shader=plate_; p.label="epoch plates"; platePipe_=dev.createPipeline(p); p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.stride=12;
        p.shader=dust_; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthTest=p.depthWrite=false; p.label="epoch dust"; dustPipe_=dev.createPipeline(p);
        std::vector<float> v; std::vector<std::uint16_t> k; constexpr int A=240, B=120;
        for (int j=0;j<=B;++j) for (int i=0;i<=A;++i) { const auto q=planet::direction(90-180.0*j/B,360.0*i/A-180); v.insert(v.end(),{float(q.x),float(q.y),float(q.z)}); }
        for (int j=0;j<B;++j) for (int i=0;i<A;++i) { const int a=j*(A+1)+i, b=a+A+1; for (int q:{a,b,a+1,a+1,b,b+1}) k.push_back(std::uint16_t(q)); }
        const auto buffer=[&](gfx::BufferType type, std::size_t size, const void* data) { gfx::BufferDesc b; b.type=type; b.size=size; b.data=data; return dev.createBuffer(b); };
        vb_=buffer(gfx::BufferType::Vertex,v.size()*4,v.data()); ib_=buffer(gfx::BufferType::Index,k.size()*2,k.data()); count_=std::uint32_t(k.size());
        std::vector<std::uint8_t> grain(64*64*64); std::uint32_t h=9241; for (auto& g:grain) { h=(h^h>>15)*2246822519u+0x9e3779b9u; g=std::uint8_t(h>>13); }
        gfx::TextureDesc n; n.dimension=gfx::TextureDimension::Texture3D; n.width=n.height=n.depth=64; n.format=gfx::PixelFormat::R8; n.repeat=true; n.data=grain.data(); n.label="epoch noise"; noise_=dev.createTexture(n);
        return bodyPipe_.valid() && platePipe_.valid() && dustPipe_.valid() && vb_.valid() && ib_.valid() && noise_.valid();
    }
    /// Maps, longitude by latitude: 0 heights in half floats, 1 woods, grass, ice, 2 clouds, thin clouds, sand, 3 measured colour, in alpha the tone of the ground.
    /// With moving plates 0 is the small relief alone, 1 lies in the places of today and has the heights in alpha (sheetHeight below),
    /// 2 has the ice of the seas in alpha, 4 names the plate of every place, 255: none.
    bool map(gfx::Device& dev, int which, int w, int h, const std::uint8_t* data) {
        auto& t=maps_[which]; const int bytes=which==4 ? 1 : which ? 4 : 2;
        if (t.at.valid() && t.w==w && t.h==h) { gfx::TextureUploadDesc u; u.width=w; u.height=h; u.rowPitchBytes=w*bytes; u.slicePitchBytes=w*h*bytes; u.data=data; return dev.updateTextureRegion(t.at,u); }
        if (t.at.valid()) dev.destroyTexture(t.at);
        gfx::TextureDesc d; d.width=w; d.height=h; d.format=which==4 ? gfx::PixelFormat::R8 : which ? gfx::PixelFormat::RGBA8 : gfx::PixelFormat::R16F; d.repeat=true; d.data=data; d.label="epoch map";
        t={dev.createTexture(d),w,h}; return t.at.valid();
    }
    /// Gives the maps back; nothing is drawn until all of them have come again.
    void empty(gfx::Device& dev) { for (auto& t:maps_) if (t.at.valid()) { dev.destroyTexture(t.at); t={}; } }
    /// The sheets: four floats a corner (direction of today, plate), four corners a sheet: north west, south west, north east, south east; null: the planet has none.
    bool sheets(gfx::Device& dev, const float* v, int corners) {
        if (sheet_.valid()) dev.destroyBuffer(sheet_); if (list_.valid()) dev.destroyBuffer(list_); sheet_={}; list_={}; corners_=0; if (!v || corners<=0 || corners>65535) return !v;
        std::vector<std::uint16_t> k; for (int i=0;i+3<corners;i+=4) for (int q:{0,1,2,2,1,3}) k.push_back(std::uint16_t(i+q));
        gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=std::size_t(corners)*16; b.data=v; sheet_=dev.createBuffer(b);
        b.type=gfx::BufferType::Index; b.size=k.size()*2; b.data=k.data(); list_=dev.createBuffer(b); if (!sheet_.valid() || !list_.valid()) return false; corners_=std::uint32_t(k.size()); return true;
    }
    /// Where the plates are now: turns from their places of today as x, y, z, w; fine: share of today's small relief.
    void turns(const float* q, int n, float fine) { std::memcpy(plates_,q,std::size_t(std::clamp(n,0,kPlates))*16); fine_=fine; }
    void set(int body, const EpochState& s) { body_at_=body; now_=s; }
    void off() { body_at_=-1; }
    const EpochState& now() const { return now_; }
    /// For what is laid over it (CityShell.h): heights and clouds, the noise of the clouds and their clock.
    gfx::TextureHandle map(int which) const { return maps_[which].at; }
    gfx::TextureHandle noise() const { return noise_; }
    double clock() const { return clock_; }
    bool stands() const { for (int i=0;i<(corners_ ? 5 : 4);++i) if (!maps_[i].at.valid()) return false; return true; }

    void prepare(gfx::Device&, const Frame& f) override { if (f.body==body_at_) clock_=std::fmod(clock_+std::min(double(f.dt),.1),36000.0); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_at_ && stands()) { if (corners_) draw(dev,f,platePipe_,true); draw(dev,f,bodyPipe_); } }
    void blend(gfx::Device& dev, const Frame& f) override { if (f.body==body_at_ && stands() && now_.disc+now_.swallow>.003f) draw(dev,f,dustPipe_); }
    const std::string& error() const { return error_; }

private:
    static void put(float* o, aiverse::render::float3 v, double w) { o[0]=v.x; o[1]=v.y; o[2]=v.z; o[3]=float(w); }
    void draw(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, bool sheets=false) {
        Block u{}; const auto col=[&](Vec v) { return f.toSceneAxis(v)*float(f.radius/f.unit); };
        put(u.turn[0],col({1,0,0}),0); put(u.turn[1],col({0,1,0}),0); put(u.turn[2],col({0,0,1}),0); put(u.centre,f.toScene({}),f.unit);
        const Vec s=f.toBodyAxis(f.sun), e=f.eye*(1/f.radius); put(u.sun,{float(s.x),float(s.y),float(s.z)},0); put(u.eye,{float(e.x),float(e.y),float(e.z)},f.radius);
        u.now=now_; u.clock[0]=float(clock_); u.clock[1]=corners_ ? 1.f : 0.f; u.clock[2]=fine_; std::memcpy(u.plates,plates_,sizeof plates_);
        dev.setPipeline(pipe); sun_(); dev.setUniforms(0,&u,sizeof u); air_(dev,6);
        for (int i=0;i<4;++i) dev.setTexture(i,maps_[i].at); dev.setTexture(4,noise_); dev.setTexture(5,corners_ ? maps_[4].at : maps_[1].at);
        dev.setVertexBuffer(sheets ? sheet_ : vb_); dev.setIndexBuffer(sheets ? list_ : ib_); dev.drawIndexed(sheets ? corners_ : count_);
    }
    struct Map { gfx::TextureHandle at; int w=0, h=0; };
    std::function<void(gfx::Device&, int)> air_; std::function<void()> sun_;
    gfx::ShaderHandle body_, dust_, plate_; gfx::PipelineHandle bodyPipe_, dustPipe_, platePipe_; gfx::BufferHandle vb_, ib_, sheet_, list_; gfx::TextureHandle noise_;
    Map maps_[5]; std::uint32_t count_=0, corners_=0; float plates_[kPlates][4]{}, fine_=1; int body_at_=-1; double clock_=0; EpochState now_{}; std::string error_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 {
  vec4 e_turn[3]; vec4 e_centre;            // the body's axes a radius long in the scene; metres in a unit
  vec4 e_sun; vec4 e_eye;                   // axes of the body; the eye in radii, radius in metres
  vec4 e_soil,e_rock,e_sand,e_leaf,e_herb;  // w: size, melt, steam, sea, ice over the sea
  vec4 e_a,e_b,e_tint,e_air0,e_air1;        // EpochState
  vec4 e_clock;                             // seconds, plates move, share of the small relief
  vec4 e_plates[128];
};
#define uGrow e_soil.w
#define uMelt e_rock.w
#define uSteam e_sand.w
#define uWet e_leaf.w
#define uFirn e_herb.w
#define uTime e_clock.x
uniform highp sampler2D tex0; uniform sampler2D tex1,tex2,tex3; uniform highp sampler3D tex4; uniform sampler2D tex5;
vec3 spin(vec4 q,vec3 v){ return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v); }
)";
    static constexpr const char* kVertex=R"(
#ifdef PLATE
layout(location=0) in vec4 a_corner; out vec3 v_today; flat out float v_plate;
#define a_pos a_corner.xyz
#define a_plate a_corner.w
#else
layout(location=0) in vec3 a_pos;
#endif
out vec3 v_dir; out vec3 v_pos; out vec3 v_haze; out vec3 v_left;
void main() {
  mat3 m=mat3(e_turn[0].xyz,e_turn[1].xyz,e_turn[2].xyz); vec3 a=a_pos;
#ifdef PLATE
  v_today=a_pos; v_plate=a_plate; a=spin(e_plates[int(a_plate+.5)],a_pos); v_pos=e_centre.xyz+m*a*uGrow*1.0006;
#elif defined(SHELL)
  v_pos=e_centre.xyz+m*a_pos*SHELL;
#else
  v_pos=e_centre.xyz+m*a_pos*uGrow*(1.-.0015*e_clock.y);     // the bed lies a little under the plates
#endif
  v_dir=a; vec3 seen=v_pos;
#ifndef SHELL
  seen=e_centre.xyz+m*a*uGrow;     // the air ends on the true ball, for the bed and the plates alike
#endif
  airThrough(normalize(seen),length(seen)*e_centre.w,v_haze,v_left);
  gl_Position=u_viewProj*vec4(place(v_pos),1.);
})";
    static constexpr const char* kNoise=R"(
in vec3 v_dir; in vec3 v_pos; in vec3 v_haze; in vec3 v_left;
layout(location=0) out vec4 o_color;
#ifdef PLATE
in vec3 v_today; flat in float v_plate;
#endif
const float PI=3.14159265;
float ns(vec3 p){ vec3 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return textureLod(tex4,(i+f+.5)/64.,0.).r; }
float fbm(vec3 p,int n){ float s=0.,a=.5,w=0.; for(int i=0;i<n;i++){ s+=a*ns(p); w+=a; a*=.52; p=p*2.03+vec3(17.1,3.7,9.2); } return s/w; }
float ridge(vec3 p,int n){ float s=0.,a=.5,w=0.; for(int i=0;i<n;i++){ s+=a*(1.-abs(2.*ns(p)-1.)); w+=a; a*=.5; p=p*2.07+vec3(5.3,11.7,2.9); } return s/w; }
)";
    static constexpr const char* kBody=R"(
vec2 uv(vec3 n){ return vec2(atan(-n.z,n.x)/(2.*PI)+.5,acos(clamp(n.y,-1.,1.))/PI); }
vec3 turn(vec3 v,float a){ float c=cos(a),s=sin(a); return vec3(c*v.x+s*v.z,v.y,-s*v.x+c*v.z); }
vec3 lava(float h){ return vec3(1.,.03+.32*h*h,.07*h*h*h)*(.03+1.5*h*h); }
// The maps end at the poles and go round at the back; their texture repeats both ways.
vec4 at(sampler2D t,vec2 u){ float e=.5/float(textureSize(t,0).y); return textureLod(t,vec2(u.x,clamp(u.y,e,1.-e)),0.); }
float clouds(vec3 n,out float thin){
  vec3 m=turn(n,uTime*.012); vec2 u=uv(m)+(vec2(ns(n*11.),ns(n*11.+7.))-.5)*.012,c=at(tex2,u).rg;
  vec3 w=m*7.+2.2*vec3(fbm(m*4.+uTime*.01,3),fbm(m*4.+9.,3),fbm(m*4.-uTime*.008,3)); float f=fbm(w*2.2,5);
  thin=smoothstep(.45,1.,f)*c.g*.5; float k=smoothstep(.30,.95,c.r*.92+(f-.5)*1.9*smoothstep(.02,.35,c.r));
  float s=uSteam*smoothstep(.02,.74,f*.45+.75*fbm(w*.75,4)+uSteam*.12); return max(k*(1.-uMelt),s);
}
// Heights in the alpha of the plates' map: the square root keeps the coast sharp.
#ifdef PLATE
// Two sheets that overlap are cut into different flat corners; the depth of the true ball keeps the later one on top everywhere.
void lift(vec3 n){ vec4 c=u_viewProj*vec4(place(e_centre.xyz+mat3(e_turn[0].xyz,e_turn[1].xyz,e_turn[2].xyz)*n*uGrow*(1.0008+v_plate*1e-5)),1.); gl_FragDepth=clamp(c.z/c.w*.5+.5,0.,1.); }
#endif
#ifdef PLATE
// The map of the plates knows them to a cell, 20 km: its edges would be stairs. All plates are torn by the same noise of today's places, up to a cell and a
// half (the sheets are two cells wider, age.js), and a place belongs to the plate that has the largest share of the four cells round it.
vec2 torn(vec3 p,vec2 u,float k){
  vec2 a=vec2(ns(p*60.),ns(p*60.+31.))-.5,b=vec2(ns(p*170.),ns(p*170.+31.))-.5,c=vec2(ns(p*420.),ns(p*420.+31.))-.5;
  return u+k*(1.6*a+.9*b+.5*c)/vec2(textureSize(tex5,0)); }
bool mine(vec2 u){
  ivec2 grid=textureSize(tex5,0); vec2 q=u*vec2(grid)-.5,f=fract(q); ivec2 i=ivec2(floor(q)); vec4 id,w=vec4((1.-f.x)*(1.-f.y),f.x*(1.-f.y),(1.-f.x)*f.y,f.x*f.y);
  for(int k=0;k<4;k++){ ivec2 c=i+ivec2(k&1,k>>1); id[k]=floor(texelFetch(tex5,ivec2((c.x+grid.x)%grid.x,clamp(c.y,0,grid.y-1)),0).r*255.+.5); }
  float own=dot(w,vec4(equal(id,vec4(floor(v_plate+.5))))); if(own<=0.)return false;
  for(int k=0;k<4;k++)if(dot(w,vec4(equal(id,vec4(id[k]))))>own)return false; return true; }
#endif
// Today's hills neither make sea of the land of then nor land of its sea, the same as in then.js: fine and wide heights, metres.
float held(float f,float c){ float m=.8*abs(c)+2.+8998.*smoothstep(.6,1.,e_clock.z); return c+clamp(f,-m,m); }
float code(float a){ a=a*2.-1.00392; return sign(a)*a*a*7000.; }
void main(){
  vec3 n=normalize(v_dir),rd=normalize(n*uGrow-e_eye.xyz),S0=e_sun.xyz; float R=e_eye.w,wrap=clamp(sin(aTo.w),0.,1.)*.9,mu=dot(n,S0);
  vec2 du=vec2(1./2048.,1./1024.),u=uv(n);
#ifdef PLATE
  vec3 p=normalize(v_today); vec2 w0=torn(p,uv(p),1.-e_clock.z); if(!mine(w0))discard;
#define HIGH(q) held(at(tex0,q).r*e_clock.z,code(at(tex1,q).a))
#else
  vec3 p=n; vec2 w0=u;
#define HIGH(q) (at(tex0,q).r)
#endif
  float fine=fbm(p*70.,3)-.5,rough=fbm(p*9.+3.,4)-.5;
  float hc=HIGH(w0),ca=max(.12,sqrt(max(0.,1.-p.y*p.y))); bool bed=false;
#ifdef PLATE
  lift(n); if(hc<-2600.)discard;     // the deep sea belongs to the ball under the plates
#else
  bed=e_clock.y>.5; if(bed)hc=-4300.+900.*(ridge(n*3.1,4)-.5);
#endif
  float h=hc-e_a.x+(1.-uWet)*9000.+(e_clock.y>.5?clamp(fine*160.,-.6*abs(hc)-20.,.6*abs(hc)+20.):fine*420.);
  float hx=bed?0.:(HIGH(w0+vec2(du.x,0))-HIGH(w0-vec2(du.x,0)))/(4.*PI*du.x*ca*R),hy=bed?0.:(HIGH(w0-vec2(0,du.y))-HIGH(w0+vec2(0,du.y)))/(2.*PI*du.y*R);
  vec3 e=normalize(vec3(p.z,0.,-p.x)+1e-6),no=cross(p,e);
#ifdef PLATE
  { vec4 q=e_plates[int(v_plate+.5)]; e=spin(q,e); no=spin(q,no); }
#endif
  vec3 N=normalize(n-10.*(e*hx+no*hy)+.10*(vec3(ns(n*150.),ns(n*150.+5.),ns(n*150.+11.))-.5));
  vec2 v=w0+vec2(fine,rough)*.008,vn=u+vec2(fine,rough)*.008; vec3 A=bed?vec3(0.):at(tex1,v).rgb; float sand=at(tex2,vn).b; vec4 real=at(tex3,w0);
  if(e_clock.y>.5)A.b=mix(A.b,at(tex2,vn).a,uWet>.01?smoothstep(20.,-40.,h):0.);
  float slope=clamp(length(vec2(hx,hy))*22.,0.,1.);
  vec3 alb=mix(e_soil.rgb,e_sand.rgb,sand*.85); alb=mix(alb,e_rock.rgb,clamp(slope*.8+smoothstep(2200.,5200.,hc)*.35,0.,.85)); alb*=.62+.76*at(tex3,v).a+.35*rough;
  alb=mix(alb,real.rgb*real.rgb,e_a.z);
  alb=mix(alb,e_herb.rgb*(1.2+.9*rough),clamp(A.g*1.05,0.,.88)); alb=mix(alb,e_leaf.rgb*(1.05+1.2*fine),smoothstep(.12,.62,A.r+.35*rough));
  float ice=smoothstep(.32,.62,A.b+.45*rough*smoothstep(.02,.4,A.b)+.25*fine),sea=uWet>.01?smoothstep(20.,-40.,h):0.;
  float crack=smoothstep(.93,.985,ridge(n*13.,3)); vec3 white=mix(vec3(.80,.86,.92),vec3(.42,.60,.74),max(crack*.7,.35*sea*smoothstep(.45,.75,fbm(n*21.,3))));
  float froz=max(ice,sea*uFirn*(.75+.25*step(.2,A.b)));
  vec3 deep=mix(vec3(.0035,.013,.031),vec3(.016,.080,.095),exp(min(h,0.)/300.));
  vec3 S=mix(max(alb,vec3(0.)),deep,sea); S=mix(S,white,froz); N=normalize(mix(N,n,sea*.93));
  // Light of the common scene. A star that fills the sky lights past the terminator.
  float li=max(0.,(dot(N,S0)+wrap)/(1.+wrap))*smoothstep(-.06-wrap,.10,mu),g; vec3 sh=normalize(n+S0*.012); float under=clouds(sh,g);
  vec3 sun=airSunAt(aSize.x,mix(mu,1.,wrap*.5))*(e_a.w/PI)*e_tint.rgb,sky=airSky(mu+wrap)*(e_a.w/PI)*e_tint.rgb+sun*.004;
  vec3 c=S*(sun*li*(1.-.62*under)+sky);
  vec3 hv=normalize(S0-rd); float sp=pow(max(dot(N,hv),0.),220.)*.42+pow(max(dot(N,hv),0.),50.)*.03,fr=.02+.98*pow(clamp(1.-dot(n,-rd),0.,1.),5.);
  c+=sea*(1.-froz)*(sun*li*sp*(.35+fr)+sky*fr*1.6);
  vec3 glow=vec3(0.);
  if(uMelt>.002){       // plates of crust on the melt: the hotter, the fewer
    vec3 q=n*3.1+vec3(0.,uTime*.012,0.)+.9*vec3(fbm(n*4.+uTime*.02,3),fbm(n*4.+8.,3),fbm(n*4.+15.-uTime*.015,3));
    float r=ridge(q*1.7,5),w=mix(.90,.40,uMelt),web=smoothstep(w-.06,w+.30,r+.10*fine),pool=fbm(q*1.3+4.,5),flow=fbm(q*5.+3.*pool,4);
    float hot=mix(web,clamp(.10+1.15*smoothstep(.22,.80,pool+.55*(flow-.5))*.8+.35*web,0.,1.),smoothstep(.45,1.,uMelt));
    c=mix(c,vec3(.035,.028,.026)*(sun*li+sky)*(.7+rough),smoothstep(0.,.10,uMelt)); glow=lava(hot)*smoothstep(0.,.06,uMelt)*(.55+.45*max(dot(n,-rd),0.)); c*=1.-.85*smoothstep(.3,1.,uMelt);
  }
  float thin,k=clouds(n,thin); vec3 tn=turn(n,uTime*.012); float bump=fbm(tn*15.+S0*.35,4)-fbm(tn*15.,4);
  vec3 lit=sun*(max(0.,(mu+wrap)/(1.+wrap))*(1.-2.6*bump))+sky*.6;
  c=mix(c,lit*.70,clamp(thin,0.,.5)); c=mix(c,lit*(.40+.44*k)*mix(vec3(1.),vec3(.93,.95,1.),uSteam),clamp(k*1.6,0.,.96)); glow*=1.-k*.80; glow+=vec3(1.,.25,.05)*k*uMelt*.16*fbm(n*6.,3);
  if(e_a.y>.001){       // a deck of sulphur clouds
    vec3 q=turn(n,uTime*.03*(1.+.5*(1.-n.y*n.y))); float a=atan(-q.z,q.x),y=.5+.5*cos(a+abs(n.y)*4.2),f=fbm(vec3(q.x,q.y*4.6,q.z)*2.6+1.7*fbm(q*3.1,4),5);
    vec3 deck=mix(vec3(.50,.35,.17),vec3(.92,.82,.60),smoothstep(.28,.72,f*.8+.2*y)); c=mix(c,deck*(sun*max(0.,(mu+wrap*.8+.04)/(1.04+wrap*.8))*smoothstep(-.06,.12,mu+wrap)+sky*.2),e_a.y); glow*=1.-e_a.y;
  }
  if(uGrow<.995||uMelt>.6)for(int i=0;i<5;i++){     // a body still growing: impacts flash on it
    float s=uTime*.45+float(i)*.37,cy=floor(s),ph=s-cy; vec3 d=normalize(vec3(fract(sin(cy*12.9+float(i)*4.1)*4375.5),fract(sin(cy*7.7+float(i)*9.2)*2375.1),fract(sin(cy*3.3+float(i)*6.7)*1375.7))-.5);
    float w=length(n-d)/(.03+.10*ph); glow+=vec3(1.,.62,.28)*exp(-w*w)*(1.-ph)*(1.-ph)*4.*max(e_b.x,.25);
  }
  if(aTorch.x>0.)c+=S*torchLight(v_pos*e_centre.w,normalize(mat3(e_turn[0].xyz,e_turn[1].xyz,e_turn[2].xyz)*N));
  o_color=vec4(rtsEncodeScene((c+glow)*v_left+v_haze*e_tint.rgb),1.);
})";
    // Dust of the disc the planet grows in, and the fire of a star that has taken it in; premultiplied. Drawn on the far half of a shell.
    static constexpr const char* kDust=R"(
void main(){
  mat3 m=mat3(e_turn[0].xyz,e_turn[1].xyz,e_turn[2].xyz); vec3 eye=e_eye.xyz,rd=normalize(v_pos)*m; rd=normalize(rd);
  if(dot(v_dir*12.-eye,v_dir)<0.)discard;
  float g=uGrow,b=dot(eye,rd),q=b*b-dot(eye,eye)+g*g,hit=q>0.&&b<0.?-b-sqrt(q):1e9,a=0.; vec3 l=vec3(0.);
  if(e_b.x>.003){
    vec3 N=normalize(vec3(.12,1.,.30)),A=normalize(cross(N,vec3(1.,0.,0.))),B=cross(N,A); float dn=dot(rd,N),tc=-dot(eye,N)/(abs(dn)<1e-4?1e-4:dn);
    float jog=.42+.16*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));     // the last trace of the steps
    for(int i=0;i<32;i++){
      float t=tc+((float(i)+jog)/16.-1.)*.42/max(abs(dn),.03); if(t<.3||t>40.||t>hit)continue;
      vec3 x=eye+rd*t; float y=dot(x,N),r=length(x-N*y); vec2 p=vec2(dot(x,A),dot(x,B));
      // Inner dust goes round faster; it is wound up and let go in two shares, so it never becomes a thread.
      float d=0.; for(int j=0;j<2;j++){ float s=fract(uTime/90.+float(j)*.5),w=s*90.*.35*pow(max(r,1.),-1.5),c=cos(w),z=sin(w); vec2 o=mat2(c,z,-z,c)*p; float n=atan(o.y,o.x); d+=(1.-abs(2.*s-1.))*(fbm(vec3(r*2.3,vec2(cos(n),sin(n))*1.6+y*3.),4)*.7+ns(vec3(r*9.,vec2(cos(n),sin(n))*5.))*.3); }
      d=smoothstep(.42,.78,d)*exp(-y*y*16.)*smoothstep(g*1.05,g*1.05+1.1,r)*smoothstep(11.,2.,r)*smoothstep(.5,2.5,t);
      float k=1.-exp(-d*.425*e_b.x),s=dot(x,e_sun.xyz); float dark=s<0.?smoothstep(g*.9,g*1.15,length(x-e_sun.xyz*s)):1.;     // the planet's shadow on it
      l+=(1.-a)*k*mix(vec3(.62,.40,.24),vec3(1.,.80,.58),smoothstep(-6.,7.,s))*(.10+.42*exp(-r*.45))*dark; a+=(1.-a)*k;
    }
  }
  if(e_b.y>.001){
    float f=fbm(rd*5.+vec3(0.,0.,uTime*.10)+2.*fbm(rd*3.-uTime*.06,4),5); vec3 fire=vec3(1.9,.62,.16)*(.35+1.3*f*f)+vec3(.9,.7,.4)*smoothstep(.55,.85,f);
    float k=e_b.y*(hit<1e8?.5+.2*f:.85); l=mix(l,fire,k); a=mix(a,1.,k);
  }
  if(a<.002)discard;
  o_color=vec4(rtsEncodeScene(l),a);
})";
};
} // namespace genesis::world

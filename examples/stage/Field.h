#pragma once
// A plain under a low star: sky, soil, stones and a two-metre pole. An animal of any gravity stands there (examples/site/weight.js).
#include "Shapes.h"
#include "engine/gfx/Gfx.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/Shaders.h"

namespace genesis::stage {
namespace gfx=aiverse::gfx;
using aiverse::render::Image;

/// The engine's sun shadow for shaders of our own: bindCustomSunFrame() gives U1 and tex0.
inline constexpr const char* kShade=R"(
uniform highp sampler2D tex0;
float seen(vec2 uv,float d){vec2 size=vec2(textureSize(tex0,0)),p=uv*size-.5,f=fract(p);ivec2 a=ivec2(floor(p)),top=ivec2(size)-1;vec4 s;
 for(int i=0;i<4;++i)s[i]=step(d,texelFetch(tex0,clamp(a+ivec2(i&1,i>>1),ivec2(0),top),0).r);return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y);}
float shade(vec3 p,vec3 n){if(u_quality.y<.5)return 1.;vec4 q=u_lightViewProj*vec4(p+n*u_quality.w*1.5,1.);vec3 s=vec3(q.xy*.5+.5,q.z*u_shadow.y+u_shadow.z);if(u_shadow.x>.5)s.y=1.-s.y;
 vec2 e=abs(s.xy-.5);float edge=max(e.x,e.y);if(edge>=.5||s.z>=1.)return 1.;float l=0.,t=u_shadow.w*1.6;
#ifdef LITE
 return mix(seen(s.xy,s.z),1.,smoothstep(.42,.5,edge));
#endif
 for(int i=0;i<9;++i)l+=seen(s.xy+vec2(float(i%3)-1.,float(i/3)-1.)*t,s.z);return mix(l/9.,1.,smoothstep(.42,.5,edge));}
)";

class Field {
    static constexpr const char* kNoise=R"(
layout(std140) uniform U0 { vec4 s_sun; vec4 s_low; vec4 s_top; vec4 s_star; vec4 s_soil; vec4 s_lens; };
float hs(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
float ns(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hs(i),hs(i+vec2(1,0)),f.x),mix(hs(i+vec2(0,1)),hs(i+vec2(1,1)),f.x),f.y);}
// ACES after Stephen Hill: bright sand keeps its hue.
vec4 shown(vec3 c){c=mat3(.59719,.076,.0284,.35458,.90834,.13383,.04823,.01566,.83777)*(c*1.583);c=(c*(c+.0245786)-.000090537)/(c*(.983729*c+.432951)+.238081);
 c=clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*c,0.,1.);return vec4(mix(c*12.92,1.055*pow(max(c,vec3(1e-5)),vec3(1./2.4))-.055,step(.0031308,c)),1.);}
)";
    static constexpr const char* kSkyV=R"(
out vec3 v_dir;
void main(){vec2 q=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2))*2.-1.;vec4 a=u_invViewProj*vec4(q,0.,1.);v_dir=a.xyz/a.w-u_camPos.xyz;gl_Position=vec4(q,.999999,1.);}
)";
    static constexpr const char* kSkyF=R"(
in vec3 v_dir; layout(location=0) out vec4 o_color;
float fb(vec2 p){return ns(p)*.5+ns(p*2.1+3.)*.26+ns(p*4.3+9.)*.14+ns(p*9.1)*.07+ns(p*19.)*.03;}
void main(){vec3 n=normalize(v_dir);float h=max(n.y,0.),k=max(dot(n,s_sun.xyz),0.);vec3 c=mix(s_low.rgb,s_top.rgb,pow(h,.45));
 c+=s_star.rgb*(.28*pow(k,5.)+.9*pow(k,60.)+9.*smoothstep(.99955,.9997,k));
 vec2 q=n.xz/(h+.12);float w=smoothstep(.5,.86,fb(q*vec2(.7,1.5)+4.))*smoothstep(.02,.2,h);c=mix(c,s_low.rgb*.75+s_star.rgb*(.25+.5*pow(k,3.)),w*.6);
 o_color=shown(mix(c,s_soil.rgb*.45,smoothstep(0.,-.03,n.y)));}
)";
    static constexpr const char* kLandV=R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec3 a_nrm; out vec3 v_pos; out vec3 v_nrm;
void main(){v_pos=a_pos;v_nrm=a_nrm;gl_Position=u_viewProj*vec4(a_pos,1.);}
)";
    static constexpr const char* kLandF=R"(
in vec3 v_pos; in vec3 v_nrm; layout(location=0) out vec4 o_color;
uniform mediump sampler2D tex1; uniform mediump sampler2D tex2; uniform mediump sampler2D tex3;
void main(){vec2 uv=v_pos.xz/2.4,far=uv.yx*.37+.31;
#ifdef LITE
 float slow=ns(uv*.31),two=smoothstep(.3,.7,slow),spot=.81+.5*ns(uv*.12+3.);
#else
 float two=smoothstep(.3,.7,ns(uv*.31)*.65+ns(uv*1.3+7.)*.35),spot=.72+.5*ns(uv*.12+3.)+.18*ns(uv*.9);
#endif

 vec3 c=mix(texture(tex1,uv).rgb,texture(tex1,far).rgb,two);c*=c*(c*.305306011+.682171111)+.012522878;c*=spot*vec3(1.,.89,.75);
 vec3 up=normalize(v_nrm),t=texture(tex2,uv).xyz*2.-1.;t.xy*=1.1;vec3 n=normalize(up*t.z+vec3(t.x,0.,-t.y)),orm=texture(tex3,uv).rgb,V=u_camPos.xyz-v_pos;float d=length(V);V/=d;
 float nl=max(dot(n,s_sun.xyz),0.),r=max(orm.g,.3),nh=max(dot(n,normalize(V+s_sun.xyz)),0.),a=r*r*r*r,q=nh*nh*(a-1.)+1.;
 vec3 sun=s_star.rgb*s_star.w*nl*shade(v_pos,up),low=s_soil.rgb*.45;
 vec3 around=mix(low,s_low.rgb*.42+s_top.rgb*.62,n.y*.5+.5);
 c=c*(sun+around)+sun*min(a/(q*q)*.01,1.);
 o_color=shown(mix(c,s_low.rgb,smoothstep(16.,s_lens.x,d)));}
)";
    struct Block { float sun[4], low[4], top[4], star[4], soil[4], lens[4]; } block_{};
    gfx::ShaderHandle sky_, land_; gfx::PipelineHandle skyPipe_, landPipe_; gfx::BufferHandle points_, index_; gfx::TextureHandle map_[3]; std::uint32_t count_=0; std::string error_;
public:
    static float height(float x, float z) { const float far=smooth(9,70,std::hypot(x*.7f,z)); return far*(7+5*std::sin(x*.05f+1)*std::cos(z*.06f)+2.5f*std::sin(x*.13f+z*.09f))+.03f*std::sin(x*1.1f)*std::sin(z*1.3f); }
    static float3 sun() { return normalize({-.5f,.5f,.72f}); }
    const std::string& error() const { return error_; }
    /// pictures: soil's colour, normal, occlusion with roughness.
    bool init(gfx::Device& dev, const Image (&pictures)[3], bool phone) {
        const auto put=[](float* o, float3 c, float w=0) { o[0]=c.x; o[1]=c.y; o[2]=c.z; o[3]=w; };
        put(block_.sun,sun()); put(block_.low,lit(0xedc29e)); put(block_.top,lit(0x4d6b9e)); put(block_.star,lit(0xffedd6),1.6f); put(block_.soil,lit(0x735c45)); block_.lens[0]=phone ? 90.f : 150.f;
        for (int i=0;i<3;++i) { gfx::TextureDesc t; t.width=pictures[i].width; t.height=pictures[i].height; t.repeat=true; t.mipmaps=true; t.data=pictures[i].rgba.data(); t.label="soil"; map_[i]=dev.createTexture(t); }
        std::vector<float> v; std::vector<std::uint16_t> n; const int W=phone ? 100 : 170, H=phone ? 76 : 130;
        for (int j=0;j<=H;++j) for (int i=0;i<=W;++i) { const float x=(float(i)/float(W)-.5f)*260, z=(float(j)/float(H)-.5f)*190-70, e=.4f; const float3 u=normalize({height(x-e,z)-height(x+e,z),2*e,height(x,z-e)-height(x,z+e)}); v.insert(v.end(),{x,height(x,z),z,u.x,u.y,u.z}); }
        for (int j=0;j<H;++j) for (int i=0;i<W;++i) { const auto a=std::uint16_t(j*(W+1)+i), b=std::uint16_t(a+1), c=std::uint16_t(a+W+1), d=std::uint16_t(c+1); n.insert(n.end(),{a,c,b,b,c,d}); }
        count_=std::uint32_t(n.size()); points_=dev.createBuffer({.type=gfx::BufferType::Vertex,.size=v.size()*4,.data=v.data()}); index_=dev.createBuffer({.type=gfx::BufferType::Index,.size=n.size()*2,.data=n.data()});
        const auto make=[&](const char* vs, const char* fs, const char* name, int textures) { const std::string head=std::string(phone ? "#define LITE\n" : "")+AIVERSE_GLSL_FRAME+kNoise, a=head+vs, b=head+fs; gfx::ShaderDesc s; s.glslVertex=a.c_str(); s.glslFragment=b.c_str(); s.uniformSlots=2; s.textureSlots=textures; s.label=name; const auto h=dev.createShader(s); if (!h.valid()) error_=std::string(name)+": "+dev.lastError(); return h; };
        sky_=make(kSkyV,kSkyF,"sky of the plain",0); land_=make(kLandV,(std::string(kShade)+kLandF).c_str(),"soil of the plain",4); if (!error_.empty()) return false;
        gfx::PipelineDesc p; p.shader=land_; p.stride=24; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrCount=2; p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.label="soil of the plain"; landPipe_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.shader=sky_; q.indexType=gfx::IndexType::None; q.cull=gfx::CullMode::None; q.depthWrite=false; q.label="sky of the plain"; skyPipe_=dev.createPipeline(q);
        if (!landPipe_.valid() || !skyPipe_.valid()) error_="the plain: "+std::string(dev.lastError());
        return error_.empty();
    }
    void light(aiverse::render::Lighting& l) const {
        const auto root=[](float3 c) { return float3{std::sqrt(c.x),std::sqrt(c.y),std::sqrt(c.z)}; };
        l.sunDir=sun(); l.sunIntensity=1.25f; l.sunColor=root(lit(0xffedd6)); l.skyColor=root(lit(0xedc29e)*.42f+lit(0x4d6b9e)*.5f); l.groundColor=root(lit(0x735c45)*.7f+lit(0xedc29e)*.12f); l.fogDensity=0; l.shadowSoftness=.05f;
    }
    void draw(gfx::Device& dev, aiverse::render::Renderer3D& r) {
        r.drawCustomOpaque([this,&r](gfx::Device& d) {
            d.setPipeline(landPipe_); r.bindCustomSunFrame(); d.setUniforms(0,&block_,sizeof block_); for (int i=0;i<3;++i) d.setTexture(i+1,map_[i]); d.setVertexBuffer(points_); d.setIndexBuffer(index_); d.drawIndexed(count_);
            d.setPipeline(skyPipe_); r.bindCustomSunFrame(); d.setUniforms(0,&block_,sizeof block_); d.draw(3);
        }); (void)dev;
    }
    /// Weathered boulders, half sunk, and the pole in half-metre bands beside the animal. `rock`: colour, normal, roughness.
    static std::unique_ptr<aiverse::render::Model> things(int n) {
        Heap heap; const int rock=heap.pile(1), kRound=n<30 ? 21 : 36; int seed=5; const auto rnd=[&] { seed=int(std::int64_t(seed)*16807%2147483647); return float(seed)/2147483647.f; }; const float3 tint=lit(0xebe0d1);
        for (int k=0;k<3;++k) { Shape g=ball(kRound,kRound*2/3); const float K=float(k);
            for (auto& p:g.pos) { const float3 q=p; const float a=q.x*2.1f+K*9, b=q.y*2.3f+K*4, c=q.z*1.9f+K*7; float r=1+.24f*std::sin(a+1.7f*std::sin(b))*std::cos(c)+.11f*std::sin(a*2.7f+b)*std::sin(c*2.9f)+.03f*std::sin(a*8+c*7)*std::sin(b*9);
                for (const float3 f:{float3{.8f,.5f,.3f},float3{-.6f,.7f,.5f},float3{.1f,.4f,-.9f},float3{-.7f,-.1f,-.6f},float3{.3f,.2f,.93f}}) { const float d=dot(q,f); if (d*r>.78f) r=.78f/d; } p={q.x*r*1.2f,q.y*r*.8f,q.z*r}; }
            g.normals(); const int w=kRound+1; for (int j=0;j<=kRound*2/3;++j) { const auto a=std::size_t(j*w), b=a+std::size_t(kRound); g.nrm[a]=g.nrm[b]=normalize(g.nrm[a]+g.nrm[b]); }
            for (int i=0;i<n/3;++i) { const float a=rnd()*6.28f, r1=rnd(), r2=rnd(), d=3.6f+r1*r2*26, r3=rnd(), r4=rnd(), s=.08f+r3*r4*.75f, x=std::cos(a)*d*1.2f, z=-std::fabs(std::sin(a))*d+1.2f, u=rnd()*.5f, v=rnd()*6.28f, t=rnd()*.5f;
                heap.add(rock,g,{x,height(x,z)+s*.12f,z},quat::axisAngle({1,0,0},u)*quat::axisAngle({0,1,0},v)*quat::axisAngle({0,0,1},t),{s,s,s},tint,nullptr,{2.4f,1.4f}); } }
        return heap.model("stones");
    }
    static std::unique_ptr<aiverse::render::Model> pole() {
        Heap heap; const int paint=heap.pile(.35f); const Shape rod=turned(20,1,[](float v) { return float2{.017f,v*.5f}; }); for (int k=0;k<4;++k) heap.add(paint,rod,{0,float(k)*.5f,0},{0,0,0,1},{1,1,1},lit(k%2 ? 0xe9e5da : 0xa51d16));
        heap.add(paint,ball(20,12),{0,2,0},{0,0,0,1},{.018f,.018f,.018f},lit(0x8d9196)); return heap.model("pole");
    }
    void shutdown(gfx::Device& dev) { for (auto& t:map_) if (t.valid()) dev.destroyTexture(t); for (auto* b:{&points_,&index_}) if (b->valid()) dev.destroyBuffer(*b); for (auto* p:{&skyPipe_,&landPipe_}) if (p->valid()) dev.destroyPipeline(*p); for (auto* s:{&sky_,&land_}) if (s->valid()) dev.destroyShader(*s); }
};

/// Nothing but the shadow of the model, for pictures on any page.
class Floor {
    gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_;
public:
    bool init(gfx::Device& dev) {
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+"layout(std140) uniform U0 { vec4 s_at; }; out vec3 v_pos; void main(){vec2 q=vec2(float(gl_VertexID&1),float(gl_VertexID>>1&1))*2.-1.;if(gl_VertexID>2)q=vec2(gl_VertexID==3?-1.:1.,gl_VertexID==5?-1.:1.);v_pos=s_at.xyz+vec3(q.x,0.,q.y)*s_at.w;gl_Position=u_viewProj*vec4(v_pos,1.);}\n";
        const std::string f=std::string(AIVERSE_GLSL_FRAME)+kShade+"layout(std140) uniform U0 { vec4 s_at; }; in vec3 v_pos; layout(location=0) out vec4 o_color; void main(){o_color=vec4(0.,0.,0.,length(v_pos-s_at.xyz)<s_at.w?.28*(1.-shade(v_pos,vec3(0.,1.,0.))):0.);}\n";
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=2; s.textureSlots=1; s.label="shadow alone"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Alpha; p.depthWrite=false; p.label="shadow alone"; pipe_=dev.createPipeline(p); return pipe_.valid();
    }
    void draw(aiverse::render::Renderer3D& r, float3 at, float radius) { const float4 u{at.x,at.y,at.z,radius}; r.drawCustom([this,&r,u](gfx::Device& d) { d.setPipeline(pipe_); r.bindCustomSunFrame(); d.setUniforms(0,&u,sizeof u); d.draw(6); }); }
    void shutdown(gfx::Device& dev) { if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); }
};
} // namespace genesis::stage

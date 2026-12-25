#pragma once
// A layer of the world viewer: the mouths of the places under the ground of own planets (Grotto.h) as one sees them outside: an outcrop of the planet's rock, or of old ice, with a dark
// way into it. A hall under the sea has none: one goes down into it from over the water. Made of numbers when somebody comes near, gone when he has left.
#include "Air.h"
#include "GrottoForm.h"
#include "Layer.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {

struct PorchSpec { double lat=0, lon=0, turn=0; std::uint32_t seed=1; bool ice=false; float rock[3]{.17f,.155f,.14f}, soil[3]{.24f,.18f,.12f}; };

class GrottoPorch final : public Layer {
public:
    using P3=grotto::P3;
    using Height=std::function<double(int body, Vec direction)>;        // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=6000, kReach=13;       // metres: farther away it is a few dots; no part of it is farther from its middle
    struct Corner { float at[3]; std::uint8_t n[4]; };           // the fourth: how much of the sky it sees
    struct Form { std::vector<Corner> points; std::vector<std::uint32_t> index; };
    GrottoPorch(std::function<void()> sun, std::function<const Air*(int)> air, Height height) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)) {}
    const char* name() const override { return "porches"; }
    void set(int body, const std::string& id, double radius, const std::vector<PorchSpec>& specs) {
        forget(id); for (const auto& s:specs) { One o; o.body=body; o.id=id; o.spec=s; o.radius=radius; o.z=planet::direction(s.lat,s.lon); const Vec east=planet::normalize(planet::cross(Vec{0,1,0},o.z)), north=planet::cross(o.z,east); o.y=north*std::cos(s.turn)+east*std::sin(s.turn); o.x=planet::cross(o.y,o.z); all_.push_back(std::move(o)); }
    }
    void forget(const std::string& id) { for (auto& o:all_) if (o.id==id) for (const auto b:{o.points,o.index}) if (b.valid()) spent_.push_back(b); std::erase_if(all_,[&](const One& o) { return o.id==id; }); }

    // x to the right of somebody who goes in, y ahead into the rock, z up; the mouth stands at y=0 on z=0.
    static float air(const PorchSpec& s, P3 p) {
        using grotto::noise; const float k=s.seed*.317f; const auto d=[&](std::uint32_t i, float a, float b) { return a+(b-a)*grotto::dice(s.seed*5u+11u,i); }; float rock=99;
        for (std::uint32_t i=0;i<7;++i) { const bool main=i==0; const P3 c=main ? P3{d(1,-.6f,.6f),5.2f,.4f} : P3{d(i*7+2,-7,7),d(i*7+3,2.5f,9),d(i*7+4,-.8f,.2f)}, r=main ? P3{d(5,5.2f,6.2f),5.4f,d(6,5.2f,6.6f)} : P3{d(i*7+5,2,4.2f),d(i*7+6,2,3.8f),d(i*7+7,1.6f,4.4f)}, q=p-c; const float l=std::sqrt(q.x*q.x/(r.x*r.x)+q.y*q.y/(r.y*r.y)+q.z*q.z/(r.z*r.z)), e=(l-1)*std::min({r.x,r.y,r.z}), h=std::max(1.1f-std::fabs(rock-e),0.f)/1.1f; rock=std::min(rock,e)-h*h*.275f; }
        const float bed=std::sin(p.z*(s.ice ? 1.1f : 2.3f)+3*noise(p.x*.2f+k,p.y*.2f,p.z*.2f)); rock+=1.15f*noise(p.x*.24f+k,p.y*.24f,p.z*.26f)+.42f*noise(p.x*.66f,p.y*.66f+k,p.z*.6f)+.16f*noise(p.x*1.6f,p.y*1.6f,p.z*1.4f+k)+(s.ice ? .05f : .16f)*bed;
        const float bend=.22f*p.y*std::sin(k)*.5f, a=(p.x-bend)/1.75f, b=(p.z-1.15f+.05f*p.y)/1.75f, way=(std::sqrt(a*a+b*b)-1)*1.7f+.25f*noise(p.x*.8f,p.y*.5f+k,p.z*.8f)-.35f*std::max(1.5f-p.y,0.f)*.4f; return std::max(-std::max(-rock,-99.f),-std::max(way,p.y-7.5f));
    }
    static Form form(const PorchSpec& s, float step=.34f) {
        Form o; const P3 lo{-11,-4,-3.4f}; const int nx=int(22/step), ny=int(17/step), nz=int(12/step); const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); }; const auto at=[&](int i, int j, int k) { return P3{lo.x+i*step,lo.y+j*step,lo.z+k*step}; };
        std::vector<float> v(std::size_t(nx)*std::size_t(ny)*std::size_t(nz)); for (int k=0;k<nz;++k) for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) v[id(i,j,k)]=i==0 || j==0 || i==nx-1 || j==ny-1 || k==nz-1 ? 1 : air(s,at(i,j,k)); std::vector<std::int32_t> cell(v.size(),-1);
        for (int k=0;k+1<nz;++k) for (int j=0;j+1<ny;++j) for (int i=0;i+1<nx;++i) { float c[8]; int in=0; for (int q=0;q<8;++q) { c[q]=v[id(i+(q&1),j+(q>>1&1),k+(q>>2))]; in+=c[q]>0; } if (!in || in==8) continue; P3 sum{}; int cuts=0; for (int q=0;q<8;++q) for (int b=1;b<8;b<<=1) if (!(q&b) && (c[q]>0)!=(c[q|b]>0)) { P3 e{float(q&1),float(q>>1&1),float(q>>2)}; (b==1 ? e.x : b==2 ? e.y : e.z)=c[q]/(c[q]-c[q|b]); sum=sum+e; ++cuts; }
            const P3 p=at(i,j,k)+sum*(step/cuts); const float e=.10f; const P3 n=grotto::unit({air(s,p+P3{e,0,0})-air(s,p-P3{e,0,0}),air(s,p+P3{0,e,0})-air(s,p-P3{0,e,0}),air(s,p+P3{0,0,e})-air(s,p-P3{0,0,e})}); float open=0; for (const float r:{.5f,1.2f,2.6f}) open+=std::clamp(air(s,p+(n+P3{0,0,.35f})*r)/r,0.f,1.f)/3;
            const float a=(p.x)/2.3f, b=(p.z-1.1f)/2.3f; if (p.y>.2f && a*a+b*b<1) open*=std::exp(-std::max(p.y-.4f,0.f)*.85f); const auto byte=[](float x) { return std::uint8_t(std::lround(std::clamp(x,0.f,1.f)*255)); }; cell[id(i,j,k)]=std::int32_t(o.points.size()); o.points.push_back({{p.x,p.y,p.z},{byte(n.x*.5f+.5f),byte(n.y*.5f+.5f),byte(n.z*.5f+.5f),byte(open)}}); }
        const auto quad=[&](std::int32_t a, std::int32_t b, std::int32_t c, std::int32_t d) { if (a<0 || b<0 || c<0 || d<0) return; for (const auto q:{a,b,c,a,c,d}) o.index.push_back(std::uint32_t(q)); };
        for (int k=1;k+1<nz;++k) for (int j=1;j+1<ny;++j) for (int i=1;i+1<nx;++i) { const bool here=v[id(i,j,k)]>0; if (here!=(v[id(i+1,j,k)]>0)) quad(cell[id(i,j-1,k-1)],cell[id(i,j,k-1)],cell[id(i,j,k)],cell[id(i,j-1,k)]); if (here!=(v[id(i,j+1,k)]>0)) quad(cell[id(i-1,j,k-1)],cell[id(i,j,k-1)],cell[id(i,j,k)],cell[id(i-1,j,k)]); if (here!=(v[id(i,j,k+1)]>0)) quad(cell[id(i-1,j-1,k)],cell[id(i,j-1,k)],cell[id(i,j,k)],cell[id(i-1,j,k)]); }
        // What the bends of the rock have cut off would hang in the air: only the largest piece stays.
        std::vector<std::uint32_t> root(o.points.size()), many(o.points.size()); for (std::uint32_t i=0;i<root.size();++i) root[i]=i; const auto top=[&](std::uint32_t i) { while (root[i]!=i) i=root[i]=root[root[i]]; return i; };
        for (std::size_t i=0;i+2<o.index.size();i+=3) for (const auto k:{1u,2u}) { const auto a=top(o.index[i]), b=top(o.index[i+k]); if (a!=b) root[b]=a; } for (const auto i:o.index) ++many[top(i)]; const auto main=std::uint32_t(std::max_element(many.begin(),many.end())-many.begin());
        std::vector<std::uint32_t> kept; for (std::size_t i=0;i<o.index.size();i+=3) if (top(o.index[i])==main) kept.insert(kept.end(),o.index.begin()+std::ptrdiff_t(i),o.index.begin()+std::ptrdiff_t(i)+3); o.index.swap(kept); return o;
    }

    bool init(gfx::Device& dev) override {
        const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+apart+airGlsl(4)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+apart+airGlsl(4)+kBlock+pagedShadowGlsl()+sunsShade("cAt.w")+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="porches"; shader_=dev.createShader(d); if (!shader_.valid()) return false;
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="porches, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(Corner); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="porches"; p.attrCount=2; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="porches, shadow"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); drop(dev); return init(dev); }

    void prepare(gfx::Device& dev, const Frame& f) override {
        for (const auto b:spent_) dev.destroyBuffer(b); spent_.clear(); close_=1e300; share_=1;
        for (auto& o:all_) {
            o.near=false; if (o.body!=f.body) continue; if (planet::length(f.eye-o.z*planet::length(f.eye))>kSeen || f.altitude>kSeen) { drop(dev,o); continue; }
            const double h=height_(o.body,planet::normalize(o.z*o.radius+o.y*1.2)); if (!std::isfinite(h)) { if (!o.stands) { share_=0; continue; } } else if (!o.stands || std::fabs(h-o.level)>.01) { o.level=h; o.at=o.z*(o.radius+h); o.told=false; o.stands=true; }
            o.near=true; if (!o.points.valid()) { const Form m=form(o.spec); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=m.points.size()*sizeof(Corner); b.data=m.points.data(); b.label="porch"; o.points=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=m.index.size()*4; b.data=m.index.data(); o.index=dev.createBuffer(b); o.count=std::uint32_t(m.index.size()); }
            const Vec d=f.eye-o.at; const double x=planet::dot(d,o.x), y=planet::dot(d,o.y), z=planet::dot(d,o.z); close_=std::min(close_,std::hypot(std::max(std::fabs(x)-9,0.),std::max({-1.5-y,y-12,0.}),std::max(z-7.5,0.)));
        }
    }
    void casts(const Frame& f, Casts& out) override { for (auto& o:all_) if (o.body==f.body && o.near && !o.told) { out.changed.push_back({mid(o),kReach}); o.told=true; } }
    void shadow(gfx::Device& dev, const Frame& f) override { for (auto& o:all_) if (o.body==f.body && o.near && !f.column.moving && f.column.meets(mid(o)-f.eye,kReach)) { dev.setPipeline(castPipe_); put(dev,f,o,f.sunClip); } }
    void opaque(gfx::Device& dev, const Frame& f) override { for (auto& o:all_) { if (o.body!=f.body || !o.near || f.needed(mid(o),kReach)<1) continue; const Air* a=air_(o.body); if (!a || !a->sheets) return; dev.setPipeline(pipe_); sun_(); a->bind(dev,4); put(dev,f,o,{}); } }
    double nearest(int body, Vec, double) override { return roams(body) ? std::max(close_,.15) : 1e300; }
    bool roams(int body) const override { return std::any_of(all_.begin(),all_.end(),[&](const One& o) { return o.body==body && o.near; }); }
    double ready() const override { return share_; }
    void rest(gfx::Device& dev, int body) override { for (auto& o:all_) if (o.body==body) { drop(dev,o); o.stands=o.near=false; } }
    void shutdown(gfx::Device& dev) override { for (auto& o:all_) drop(dev,o); for (const auto b:spent_) dev.destroyBuffer(b); spent_.clear(); drop(dev); }

private:
    struct One { int body=-1; std::string id; PorchSpec spec; double radius=1, level=0; Vec x, y, z, at; bool stands=false, near=false, told=false; gfx::BufferHandle points, index; std::uint32_t count=0; };
    struct Block { float right[4], ahead[4], up[4], at[4], rock[4], soil[4], clip[16]; };
    static Vec mid(const One& o) { return o.at+o.z*2+o.y*5; }
    static void drop(gfx::Device& dev, One& o) { for (auto* b:{&o.points,&o.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } o.count=0; o.told=false; }
    void drop(gfx::Device& dev) { for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }
    void put(gfx::Device& dev, const Frame& f, const One& o, const aiverse::render::mat4& clip) {
        if (!o.points.valid()) return; Block b{}; const auto set=[&](float* to, Vec v) { const auto q=f.toSceneAxis(v); to[0]=float(q.x/f.unit); to[1]=float(q.y/f.unit); to[2]=float(q.z/f.unit); }; const auto at=f.toScene(o.at); set(b.right,o.x); set(b.ahead,o.y); set(b.up,o.z); b.at[0]=at.x; b.at[1]=at.y; b.at[2]=at.z; b.at[3]=float(f.unit);
        std::copy(o.spec.rock,o.spec.rock+3,b.rock); b.rock[3]=o.spec.ice ? 1.f : 0.f; std::copy(o.spec.soil,o.spec.soil+3,b.soil); b.soil[3]=float(2*std::tan(f.camera.fovY*.5)/f.height); std::memcpy(b.clip,clip.m,sizeof b.clip); dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(o.points); dev.setIndexBuffer(o.index); dev.drawIndexed(o.count,0);
    }
    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; std::vector<One> all_; std::vector<gfx::BufferHandle> spent_; double close_=1e300, share_=1; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cRock, cSoil; mat4 cClip; };
vec3 scene(vec3 p){ return cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=cClip*vec4(scene(a_at),1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out float v_open;
void main(){ vec3 s=scene(a_at), n=a_n.xyz/127.5-1.; vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=s; v_own=a_at; v_open=a_n.w/255.; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_sun=airSun(max(length(s*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989;
  airThrough(normalize(s),length(s)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in float v_open;
layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
const mat3 TURN=mat3(.36,.48,-.80,-.80,.60,.0,.48,.64,.60);
float skin(vec3 p,float foot){ float h=.16*(speck(TURN*p*1.7)-.5), k=smoothstep(.15,.04,foot); if(k>0.) h+=k*.06*(speck(p*5.3+3.)-.5); k=smoothstep(.04,.01,foot); if(k>0.) h+=k*(.018*(speck(TURN*p*19.)-.5)+.007*(speck(p*61.)-.5)); return cRock.w>.5?h*.5:h; }
void main(){
  vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), face=normalize(v_n), p=v_own; float foot=length(v_pos)*cAt.w*cSoil.w, mu=dot(up,aTo.xyz), e=max(foot*1.5,.006), h=skin(p,foot);
  vec3 g=(vec3(skin(p+vec3(e,0,0),foot),skin(p+vec3(0,e,0),foot),skin(p+vec3(0,0,e),foot))-h)/e, n=normalize(face-(cRight.xyz*g.x+cAhead.xyz*g.y+cUp.xyz*g.z)*cAt.w);
  float a=speck(p*.9), b=speck(p*3.7+5.), bed=speck(vec3(p.xy*.15,p.z*1.7+1.5*a)), lift=dot(n,up), flat_=smoothstep(.55,.85,dot(face,up)); vec3 base=mix(cRock.rgb*.65,cRock.rgb*1.3,.2+.7*bed)*(.75+.5*b)*(1.+clamp(h*3.,-.4,.3));
  if(cRock.w>.5) base=mix(vec3(.30,.50,.62)*(.75+.4*bed),vec3(.80,.86,.90),smoothstep(.25,.75,dot(face,up)*.8+.5*(a-.5)+.25)); else { base=mix(base,cSoil.rgb*(.8+.4*b),max(flat_*.8,smoothstep(1.,.0,p.z+.8*(a-.5))*.6)); if(aSeason.x>0.) base=snowed(base,n,up,1.); }
  float open=v_open*v_open*(3.-2.*v_open), nl=max(dot(n,aTo.xyz),0.)*smoothstep(-.05,.1,dot(face,aTo.xyz)), shade=nl>0.?sunShade(v_pos,face):0.; vec3 back=cSoil.rgb*(v_sun*max(mu,0.)+v_sky);
  vec3 col=base*(v_sun*nl*shade*smoothstep(-.02,.05,mu)*min(1.,.15+open*1.6)+(v_sky*(.5+.5*lift)+back*(.5-.5*lift)*.7)*open); if(cRock.w>.5) col+=vec3(.05,.20,.30)*(v_sky+v_sun*max(mu,0.)*.35)*(1.-flat_)*(.35+.65*open)*.6;
#ifdef SUNS
  col+=base*open*moreLight(v_pos,n,face,v,.12,1.,1.);
#endif
  if(aTorch.x>0.) col+=base*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(col*v_left+v_haze),1.);
}
)";
};
} // namespace genesis::world

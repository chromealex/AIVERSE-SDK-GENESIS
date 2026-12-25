#pragma once
// The whole system at another age: how large and hot its star is, which bodies stand already or still, how wide their orbits
// are, and the disc of dust the planets grow in. Numbers come from era.js; here they are laid over today's tree of bodies and
// taken off again without a trace. One planet close up at that age is the work of Epoch.h.
//
//   era.init(dev);  era.set(space, numbers, count);  era.clear(space);          // World::setEra
//   if (era.on && !era.today) ...                                               // things of our own days are not drawn
//   era.dust(dev, camera, right, up, back, eye from the star, scene, w, h, seconds);   // main pass, after the sky
//
// The disc is drawn, not computed: its size, age and gaps are those of observed discs (Andrews 2020, ARA&A 58, 483), its clumps are not.
#include "Layer.h"
#include "Space.h"
#include "Volume.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace genesis::world {

class Era {
public:
    static constexpr int kHead=12;          // on, size, K, light x3, dust, hole AU, today, rings, mass, Gyr before now
    struct Row { double body, size, orbit; };
    bool on=false, today=true, rings=true;
    int sun=-1;                             // the star it belongs to
    double size=1, kelvin=5772, mass=1, dust_=0, hole=.05, ago=0; float light[3]{1,1,1};

    /// p: the head, then rows of three: body, size against today's (0: it is not there), orbit against today's.
    void set(Space& space, int star, const double* p, int count) {
        clear(space); if (star<0 || count<kHead || p[0]<.5) return;
        on=true; sun=star; size=p[1]; kelvin=p[2]; for (int i=0;i<3;++i) light[i]=float(p[3+i]); dust_=p[6]; hole=p[7]; today=p[8]>.5; rings=p[9]>.5; mass=p[10]; ago=p[11];
        auto keep=[&](int i) -> Body& { auto& b=space.bodies[std::size_t(i)]; kept_.push_back({i,b.radius,b.a,b.starK,b.starG,{b.light[0],b.light[1],b.light[2]}}); return b; };
        auto& s=keep(sun); s.radius*=size; s.starK=kelvin; s.starG*=mass/(size*size); std::copy_n(light,3,s.light);
        for (int k=kHead;k+2<count;k+=3) {
            const int i=int(p[k]); if (i<0 || i>=int(space.bodies.size()) || i==sun) continue;
            auto& b=keep(i); b.a*=p[k+2]; if (p[k+1]<=0) { b.radius=1; gone_.resize(std::max(gone_.size(),std::size_t(i)+1)); gone_[std::size_t(i)]=true; } else b.radius*=p[k+1];
        }
    }
    void clear(Space& space) {
        for (auto k=kept_.rbegin();k!=kept_.rend();++k) { auto& b=space.bodies[std::size_t(k->body)]; b.radius=k->radius; b.a=k->a; b.starK=k->kelvin; b.starG=k->gravity; std::copy_n(k->light,3,b.light); }
        kept_.clear(); gone_.clear(); on=false; today=rings=true; dust_=0; ago=0; sun=-1;
    }
    bool gone(int i) const { return (i>=0 && std::size_t(i)<gone_.size() && gone_[std::size_t(i)]) || std::find(eaten.begin(),eaten.end(),i)!=eaten.end(); }
    std::vector<int> eaten;                 // stars swallowed by a neighbour (World::setLives)

    bool init(gfx::Device& dev) {
        const std::string v=std::string(kBlock)+kVertex, f=std::string(kBlock)+kNoise+kFragment;
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=0; s.uniformSlots=1; s.label="disc of dust";
        shader_=dev.createShader(s); if (!shader_.valid()) { error_="disc of dust: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="disc of dust";
        pipe_=dev.createPipeline(p); return pipe_.valid();
    }
    const std::string& error() const { return error_; }
    bool dusty() const { return on && dust_>.002 && pipe_.valid(); }
    /// eye: from the star, m, axes of space. scene: rows. right, up, back: of the camera in the scene.
    void dust(gfx::Device& dev, const aiverse::render::Camera& c, aiverse::render::float3 right, aiverse::render::float3 up, aiverse::render::float3 back, Vec eye, const Vec scene[3], int w, int h, double seconds) const {
        if (!dusty()) return;
        constexpr double tilt=23.4392911*planet::kPi/180, au=1.495978707e11; const double cs=std::cos(tilt), sn=std::sin(tilt);
        const Vec ecliptic[3]{{1,0,0},{0,cs,sn},{0,-sn,cs}};
        const auto space=[&](aiverse::render::float3 v) { return scene[0]*double(v.x)+scene[1]*double(v.y)+scene[2]*double(v.z); };
        const auto put=[&](float* o, Vec v, double a, double k=1) { for (int i=0;i<3;++i) o[i]=float(planet::dot(ecliptic[i],v)*k); o[3]=float(a); };
        Block u{}; const double th=std::tan(c.fovY*.5);
        put(u.right,space(right),-c.lensShift.x-c.jitter.x); put(u.up,space(up),-c.lensShift.y-c.jitter.y); put(u.back,space(back),th*w/std::max(h,1));
        put(u.eye,eye,th,1/au); u.now[0]=float(dust_); u.now[1]=float(hole); u.now[2]=float(std::fmod(seconds,20000.)); u.now[3]=float(1/std::sqrt(std::max(planet::length(eye)/au,.05)));
        std::copy_n(light,3,u.star);
        dev.setPipeline(pipe_); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) { if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); pipe_={}; shader_={}; }

private:
    struct Kept { int body; double radius, a, kelvin, gravity; float light[3]; };
    struct Block { float right[4], up[4], back[4], eye[4], now[4], star[4]; };
    std::vector<Kept> kept_; std::vector<bool> gone_; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_; std::string error_;

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 u_right,u_up,u_back,u_eye,u_now,u_star; };\n";
    static constexpr const char* kVertex=R"(
out vec3 v_ray;
void main(){ vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.; gl_Position=vec4(p,.99999,1.);
  v_ray=u_right.xyz*(p.x+u_right.w)*u_back.w+u_up.xyz*(p.y+u_up.w)*u_eye.w-u_back.xyz; }
)";
    static constexpr const char* kNoise=R"(
in vec3 v_ray; layout(location=0) out vec4 o_color;
float h3(ivec3 q){ uvec3 v=uvec3(q)*uvec3(1597334673u,3812015801u,2798796415u); uint n=(v.x^v.y^v.z)*1597334673u; return float(n>>8)/16777216.; }
float ns(vec3 p){ vec3 f=floor(p); ivec3 i=ivec3(f); f=p-f; f=f*f*(3.-2.*f);
  return mix(mix(mix(h3(i),h3(i+ivec3(1,0,0)),f.x),mix(h3(i+ivec3(0,1,0)),h3(i+ivec3(1,1,0)),f.x),f.y),mix(mix(h3(i+ivec3(0,0,1)),h3(i+ivec3(1,0,1)),f.x),mix(h3(i+ivec3(0,1,1)),h3(i+ivec3(1,1,1)),f.x),f.y),f.z); }
float fbm(vec3 p){ return .5*ns(p)+.27*ns(p*2.03+7.1)+.15*ns(p*4.1+3.7)+.08*ns(p*8.3+1.3); }
)";
    static constexpr const char* kFragment=R"(
// Where the ray meets sheets at several heights of a flared disc; a ray along the disc meets them slowly and sees more of it.
float gap(float r,float a,float w){ float x=(r/a-1.)/w; return 1.-.92*exp(-x*x); }
void main(){
  vec3 d=normalize(v_ray), e=u_eye.xyz; float left=1.; vec3 sum=vec3(0.);
  float own=length(e), thin=1.-.86*exp(-pow(e.z/(.14*own+1e-6),2.))*(1.-smoothstep(60.,150.,own));     // from within the dust would hide everything: it is drawn thinner there
  float young=u_now.x; bool down=d.z<0.; float steep=max(abs(d.z),.035), dz=down?-steep:steep;
  for(int k=0;k<9;k++){
    float s=(down?1.:-1.)*(float(4-k))*.5, r=length(e.xy), t=0.;       // from the side the eye is on
    for(int i=0;i<3;i++){ float z=s*.045*r*pow(max(r,.05),.2); t=(z-e.z)/dz; r=clamp(length(e.xy+d.xy*t),.02,400.); }
    if(t<=0.) continue;
    vec2 q=e.xy+d.xy*t; r=length(q); if(r<u_now.y||r>160.) continue;
    float l=log(r), a=atan(q.y,q.x)-u_now.z*.05/(r*sqrt(r)+.3)-1.1*l; vec3 p=vec3(cos(a)*2.2,sin(a)*2.2,l*3.4+s*.2);
    float ring=.62+.38*sin(l*17.+2.*ns(p*.7)), clump=smoothstep(.22,.78,fbm(p*1.6+vec3(0.,0.,u_now.z*.004)));
    float col=pow(r,-.65)*(1.-smoothstep(45.,150.,r))*smoothstep(u_now.y,u_now.y*2.2,r)*mix(.35,1.5,clump*ring);
    col*=gap(r,5.2,.16)*gap(r,9.6,.13)*gap(r,19.2,.07)*gap(r,30.1,.07);
    float far=smoothstep(.12,1.6,t/max(own,.05))*thin, dense=1.-exp(-col*young*exp(-s*s*.8)*1.5*min(1./steep,9.)*far);
    // The inner rim glows by itself, farther out the dust only gives back the light of the star; a thin haze round the eye stays dim.
    vec3 warm=vec3(1.9,.62,.17)*exp(-r*2.2)*2.+u_star.rgb*mix(vec3(.95,.62,.36),vec3(.46,.40,.38),smoothstep(.5,25.,r))*(.75*pow(r+.12,-.42));
    warm*=.55+.45*clump; sum+=left*dense*warm; left*=1.-dense*.9;
  }
  if(left>.9995) discard;
  o_color=vec4(rtsEncodeScene(sum*.42),1.-left);
}
)";
};

} // namespace genesis::world

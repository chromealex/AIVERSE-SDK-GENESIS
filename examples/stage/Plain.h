#pragma once
// Models for weak phones: one texture, sun, sky and a highlight. The engine's own material at its lowest quality costs an Adreno 610
// 6-16 frames a second on a canvas of 576x432 (docs/stage.md); geometry costs it almost nothing.
#include "Shapes.h"
#include "engine/gfx/Gfx.h"
#include "engine/render/Animation.h"
#include "engine/render/Renderer3D.h"

namespace genesis::stage {
namespace gfx=aiverse::gfx;
namespace render=aiverse::render;

class Plain {
    static constexpr const char* kHead=R"(
layout(std140) uniform U0 { mat4 s_clip; mat4 s_world; vec4 s_tint; vec4 s_glow; vec4 s_look; vec4 s_sun; vec4 s_star; vec4 s_sky; vec4 s_soil; vec4 s_fog; vec4 s_eye; };
)";
    static constexpr const char* kVertex=R"(
layout(std140) uniform U1 { vec4 s_bone[240]; };
layout(location=0) in vec3 a_pos; layout(location=1) in vec3 a_nrm; layout(location=2) in vec2 a_uv; layout(location=3) in vec4 a_col; layout(location=4) in vec4 a_joint; layout(location=5) in vec4 a_weight;
out vec3 v_pos; out vec3 v_nrm; out vec2 v_uv; out vec3 v_col;
void main(){vec4 p=vec4(a_pos,1.);vec3 n=a_nrm;
 if(s_look.y>.5){vec4 x=vec4(0.),y=vec4(0.),z=vec4(0.);for(int i=0;i<4;++i){int j=int(a_joint[i]+.5)*3;x+=s_bone[j]*a_weight[i];y+=s_bone[j+1]*a_weight[i];z+=s_bone[j+2]*a_weight[i];}p=vec4(dot(x,p),dot(y,p),dot(z,p),1.);n=vec3(dot(x.xyz,n),dot(y.xyz,n),dot(z.xyz,n));}
 p=s_world*p;v_pos=p.xyz;v_nrm=mat3(s_world)*n;v_uv=a_uv;v_col=s_look.w>.5?a_col.rgb*s_tint.rgb:s_tint.rgb;gl_Position=s_clip*p;}
)";
    static constexpr const char* kPixel=R"(
in vec3 v_pos; in vec3 v_nrm; in vec2 v_uv; in vec3 v_col; layout(location=0) out vec4 o_color; uniform mediump sampler2D tex0;
void main(){vec3 c=v_col;
#ifdef CUT
 vec4 t=texture(tex0,v_uv);if(t.a<s_glow.w)discard;c*=t.rgb*(t.rgb*(t.rgb*.305306011+.682171111)+.012522878);
#else
 if(s_look.x>.5){vec3 t=texture(tex0,v_uv).rgb;c*=t*(t*(t*.305306011+.682171111)+.012522878);}
#endif
 vec3 n=normalize(v_nrm),V=s_eye.xyz-v_pos;float d=length(V);V/=d;if(!gl_FrontFacing)n=-n;
 float l=max(dot(n,s_sun.xyz),0.),h=max(dot(n,normalize(V+s_sun.xyz)),0.);
 c=c*(s_star.rgb*l+mix(s_soil.rgb,s_sky.rgb,n.y*.5+.5))+s_star.rgb*(l*s_look.z*pow(h,s_star.w))+s_glow.rgb;
 c=mix(s_fog.rgb,c,exp(-d*s_fog.w));if(s_eye.w>.5)c=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);
 c=clamp(c,0.,1.);o_color=vec4(mix(c*12.92,1.055*pow(max(c,vec3(1e-5)),vec3(1./2.4))-.055,step(.0031308,c)),s_tint.a);}
)";
    struct Block { float clip[16], world[16], tint[4], glow[4], look[4], sun[4], star[4], sky[4], soil[4], fog[4], eye[4]; };
    struct Task { const render::Model* model; const render::Primitive* part; const render::Material* material; render::mat4 world; std::vector<render::mat4> bones; };
    enum { Solid, SolidBoth, Cut, Blend, Shadow, kPipes };
    gfx::Device* dev_=nullptr; gfx::ShaderHandle solid_, cut_, cast_; gfx::PipelineHandle pipe_[kPipes]; gfx::TextureHandle white_; std::vector<Task> tasks_; std::string error_;

    void run(gfx::Device& dev, render::Renderer3D& r, bool cast, bool blend) const {
        Block u{}; const auto put=[](float* o, float3 c, float w) { o[0]=c.x; o[1]=c.y; o[2]=c.z; o[3]=w; }; const auto square=[](float3 c) { return float3{c.x*c.x,c.y*c.y,c.z*c.z}; }; const auto& l=r.lighting;
        const render::mat4 clip=cast ? r.lightViewProj() : r.viewProj(); std::memcpy(u.clip,clip.m,64); put(u.sun,normalize(l.sunDir),0); put(u.sky,square(l.skyColor),0); put(u.soil,square(l.groundColor),0); put(u.fog,square(l.fogColor),l.fogDensity); put(u.eye,r.cameraPos(),l.tonemap);
        for (const auto& t:tasks_) {
            const auto& m=*t.material; const bool clear=m.alpha==render::AlphaMode::Blend, hole=m.alpha==render::AlphaMode::Mask; if (cast ? clear || hole || !m.castShadow : clear!=blend) continue;
            const auto* image=m.baseTex>=0 ? &t.model->images[std::size_t(m.baseTex)] : nullptr; const float rough=std::clamp(m.roughness,.2f,1.f), power=std::clamp(2/(rough*rough*rough*rough)-2,1.f,160.f);
            std::memcpy(u.world,t.world.m,64); put(u.tint,{m.baseColor.x,m.baseColor.y,m.baseColor.z},clear ? m.baseColor.w : 1); put(u.glow,m.emissive,m.alphaCutoff); put(u.star,square(l.sunColor)*l.sunIntensity,power);
            u.look[0]=image && image->tex.valid(); u.look[1]=!t.bones.empty(); u.look[2]=.04f*(power+8)*.125f; u.look[3]=m.vertexColors;
            dev.setPipeline(pipe_[cast ? Shadow : clear ? Blend : hole ? Cut : m.doubleSided ? SolidBoth : Solid]); dev.setUniforms(0,&u,sizeof u);
            float bones[960]{}; for (std::size_t i=0;i<std::min<std::size_t>(t.bones.size(),80);++i) for (int row=0;row<3;++row) for (int c=0;c<4;++c) bones[i*12+std::size_t(row*4+c)]=t.bones[i].at(row,c); dev.setUniforms(1,bones,sizeof bones);
            if (!cast) dev.setTexture(0,u.look[0]>.5f ? image->tex : white_); dev.setVertexBuffer(t.model->vb); dev.setIndexBuffer(t.model->ib); dev.drawIndexed(t.part->indexCount,t.part->firstIndex);
        }
    }
public:
    const std::string& error() const { return error_; }
    bool init(gfx::Device& dev) {
        dev_=&dev; const std::uint8_t one[4]{255,255,255,255}; gfx::TextureDesc w; w.width=w.height=1; w.data=one; w.label="white"; white_=dev.createTexture(w);
        const auto make=[&](const std::string& f, int textures, const char* name) { const std::string v=std::string(kHead)+kVertex; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=2; s.textureSlots=textures; s.label=name; const auto h=dev.createShader(s); if (!h.valid()) error_=std::string(name)+": "+dev.lastError(); return h; };
        solid_=make(std::string(kHead)+kPixel,1,"plain"); cut_=make(std::string("#define CUT\n")+kHead+kPixel,1,"plain, cut out"); cast_=make("void main(){}\n",0,"plain, shadow"); if (!error_.empty()) return false;
        gfx::PipelineDesc p; p.stride=sizeof(ModelVertex); p.indexType=gfx::IndexType::UInt32; p.attrCount=6;
        p.attrs[0]={0,gfx::VertexFormat::Float3,offsetof(ModelVertex,pos)}; p.attrs[1]={1,gfx::VertexFormat::Float3,offsetof(ModelVertex,nrm)}; p.attrs[2]={2,gfx::VertexFormat::Float2,offsetof(ModelVertex,uv)};
        p.attrs[3]={3,gfx::VertexFormat::UByte4N,offsetof(ModelVertex,color)}; p.attrs[4]={4,gfx::VertexFormat::UByte4,offsetof(ModelVertex,joints)}; p.attrs[5]={5,gfx::VertexFormat::UByte4N,offsetof(ModelVertex,weights)};
        for (int i=0;i<kPipes;++i) { auto q=p; q.shader=i==Cut ? cut_ : i==Shadow ? cast_ : solid_; q.label="plain"; if (i!=Solid) q.cull=gfx::CullMode::None; if (i==Blend) { q.blend=gfx::BlendMode::Alpha; q.depthWrite=false; q.cull=gfx::CullMode::Back; } if (i==Shadow) { q.depthOnly=true; q.depthBiasConstant=2; q.depthBiasSlope=2.5f; }
            pipe_[i]=dev.createPipeline(q); if (!pipe_[i].valid()) error_=std::string("plain: ")+dev.lastError(); }
        return error_.empty();
    }
    void begin() { tasks_.clear(); }
    /// nodes: the pose in the model's space, or null for the pose of rest. Many layers of fur are thinned to every third.
    void add(const render::Model& m, const render::mat4& world, const std::vector<render::mat4>* nodes) {
        const auto& pose=nodes ? *nodes : m.bindWorld; int layers=0, layer=0; for (const auto& a:m.materials) layers+=a.alpha==render::AlphaMode::Mask;
        for (std::size_t i=0;i<m.nodes.size();++i) { const auto& n=m.nodes[i]; if (n.mesh<0) continue; for (const auto& p:m.meshes[std::size_t(n.mesh)].primitives) {
            const auto& a=m.materials[std::size_t(p.material)]; if (a.alpha==render::AlphaMode::Mask && layers>4 && layer++%3!=1) continue;
            Task t{&m,&p,&a,world,{}}; if (n.skin>=0 && !p.jointPalette.empty()) render::paletteMatrices(m,m.skins[std::size_t(n.skin)],p,pose,t.bones); else t.world=world*pose[i]; tasks_.push_back(std::move(t)); } }
    }
    void draw(render::Renderer3D& r) {
        r.drawCustomShadow([this,&r](gfx::Device& d) { run(d,r,true,false); }); r.drawCustomOpaque([this,&r](gfx::Device& d) { run(d,r,false,false); }); r.drawCustom([this,&r](gfx::Device& d) { run(d,r,false,true); });
    }
    void shutdown(gfx::Device& dev) { for (auto& p:pipe_) if (p.valid()) dev.destroyPipeline(p); for (auto* s:{&solid_,&cut_,&cast_}) if (s->valid()) dev.destroyShader(*s); if (white_.valid()) dev.destroyTexture(white_); }
};
} // namespace genesis::stage

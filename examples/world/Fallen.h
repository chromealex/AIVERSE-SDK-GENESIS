#pragma once
// Trunks that a blast laid down, on slopes and afloat: Mount St. Helens and the Tunguska. The workers say where they lie (planet/Felled.h).
// One trunk is a stick bent, split and frayed by the shader; near ones have roots and cracks, far ones three sides.
#include "../planet/Felled.h"
#include "Herd.h"
#include <map>

namespace genesis::world {

class Fallen final : public Layer {
public:
    using Air=Herd::Air;
    /// As for Grass.
    Fallen(Air air, std::function<void()> sunFrame, std::string shadowGlsl) : air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)) {}
    const char* name() const override { return "fallen"; }
    void body(int b) { body_=b; }
    /// Metres the trunks reach; how much sooner a trunk gives up its finer form.
    void quality(float reach, float near=1) { far_=reach; near_=near; }
    std::size_t logs() const { return drawn_; }

    /// The lists of what lies here, eight megabytes: made when somebody comes to a forest, given back half a minute after the eye has left.
    bool lists(gfx::Device& dev, bool on) {
        if (on==logs_.valid()) return on;
        if (!on) { for (auto& [k,p]:map_) if (p.row>=0) free_.push_back(p.row); map_.clear(); for (auto* t:{&logs_,&patches_,&list_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } return false; }
        gfx::TextureDesc t; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.width=planet::felled::kLogs*2; t.height=kPatches; t.label="fallen trunks"; logs_=dev.createTexture(t);
        t.width=kPatches; t.height=1; t.label="fallen patches"; patches_=dev.createTexture(t); t.width=kRow; t.height=kList; t.label="fallen list"; list_=dev.createTexture(t);
        return logs_.valid() && patches_.valid() && list_.valid();
    }
    bool init(gfx::Device& dev) override {
        // Points of a trunk: x along it 0..1 (roots: out from its foot), y the turn round it 0..1, z the kind: 0 the side, 1 the cut ends, 2 and more a root.
        std::vector<float> v; std::vector<std::uint16_t> x;
        const auto sheet=[&](int sides, int rings, float kind) { const int base=int(v.size()/3); for (int j=0;j<=rings;++j) for (int i=0;i<=sides;++i) { v.push_back(float(j)/rings); v.push_back(float(i)/sides); v.push_back(kind); }
            for (int j=0;j<rings;++j) for (int i=0;i<sides;++i) { const int a=base+j*(sides+1)+i; for (const int k:{a,a+1,a+sides+1,a+sides+1,a+1,a+sides+2}) x.push_back(std::uint16_t(k)); } };
        const int sides[3]{16,7,3}, rings[3]{18,5,1};
        for (int l=0;l<3;++l) { first_[l]=std::uint32_t(x.size()); sheet(sides[l],rings[l],0); if (l<2) { for (int e=0;e<2;++e) { const int c=int(v.size()/3); v.insert(v.end(),{float(e),0,-1}); for (int i=0;i<=sides[l];++i) v.insert(v.end(),{float(e),float(i)/sides[l],1}); for (int i=0;i<sides[l];++i) for (const int k:{c,c+1+i,c+2+i}) x.push_back(std::uint16_t(k)); }
            for (int k=0;k<(l ? 5 : 9);++k) sheet(l ? 3 : 6,l ? 1 : 4,float(2+k)); } count_[l]=std::uint32_t(x.size())-first_[l]; }
        gfx::BufferDesc b; b.size=v.size()*4; b.data=v.data(); b.label="fallen"; vb_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=x.size()*2; b.data=x.data(); ib_=dev.createBuffer(b);
        const std::string vs=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(4)+kPlaceGlsl+kVertex, fs=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(4)+shade_+kFragment, cast="#define GENESIS_CAST\n"+vs;
        gfx::ShaderDesc s; s.glslVertex=vs.c_str(); s.glslFragment=fs.c_str(); s.textureSlots=16; s.uniformSlots=7; s.label="fallen"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.stride=12; p.attrCount=1; p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.label="fallen"; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; pipe_=dev.createPipeline(p);
        s.glslVertex=cast.c_str(); s.glslFragment="void main(){}"; s.label="fallen shadow"; castShader_=dev.createShader(s); p.shader=castShader_; p.depthOnly=true; p.depthBiasConstant=1; p.depthBiasSlope=1.5f; castPipe_=dev.createPipeline(p);
        for (int i=kPatches-1;i>=0;--i) free_.push_back(i);
        rows_.resize(std::size_t(kRow)*kList*4); return pipe_.valid() && castPipe_.valid() && vb_.valid() && ib_.valid();
    }
    void wants(std::vector<Want>& out) override { out.insert(out.end(),missing_.begin(),missing_.end()); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_ || map_.count(key(t)) || !logs_.valid()) return;
        Patch p; p.seen=now_;
        if (size>=32) { double head[4]; std::memcpy(head,bytes,32); p.middle={head[0],head[1],head[2]}; const std::size_t n=std::min((size-32)/sizeof(planet::Log),std::size_t(planet::felled::kLogs)); p.logs.resize(n); if (n) std::memcpy(p.logs.data(),bytes+32,n*sizeof(planet::Log)); }
        if (!p.logs.empty()) { if (free_.empty()) drop(); if (free_.empty()) return; p.row=free_.back(); free_.pop_back(); dev.updateTexture(logs_,0,p.row,int(p.logs.size())*2,1,p.logs.data(),int(p.logs.size())*32); }
        map_[key(t)]=std::move(p);
    }
    void again(int body, const planet::Tile* t) override {
        if (body==body_) for (auto i=map_.begin();i!=map_.end();) { if (t && i->first!=key(*t)) { ++i; continue; } if (i->second.row>=0) free_.push_back(i->second.row); i=map_.erase(i); }
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        missing_.clear(); cast_by_.clear(); drawn_=0; now_=f.seconds; const Vec up=planet::normalize(f.eye);
        if (f.altitude>far_*.8 || !planet::felled::near(up)) { if (now_-last_>30) lists(dev,false); return; }
        last_=now_; if (!lists(dev,true)) return;
        const int level=planet::felled::level(f.radius); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.0,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), reach=int(far_/side)+1;
        std::vector<float> places(std::size_t(kPatches)*4); for (auto& l:lists_) l.clear();
        const auto view=f.camera.view(); const float th=std::tan(f.camera.fovY*.5f), wide=th*float(f.width)/float(f.height), unit=float(f.unit), pixel=2*th/float(f.height);
        for (int j=-reach;j<=reach;++j) for (int i=-reach;i<=reach;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::max(0.,planet::length(there-up)*f.radius-side*.7); if (way>far_) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) continue;
            const auto found=map_.find(key(t)); const auto c=view.transformPoint(f.toScene(found==map_.end() ? there*planet::length(f.eye) : found->second.middle)); const float r=float(side*.95/unit); const bool in=c.z<r && std::fabs(c.x)<-c.z*wide*1.05f+r*1.6f;
            if (found==map_.end()) { missing_.push_back({f.body,t,(in ? 2 : 1)/(1+way*.1)}); continue; }
            Patch& p=found->second; p.seen=now_; if (!in || p.row<0) continue; if (f.kept && way<300) cast_by_.push_back({{p.middle,side*.95+30},key(t)});
            const auto o=f.toScene(p.middle); float* to=places.data()+std::size_t(p.row)*4; to[0]=o.x; to[1]=o.y; to[2]=o.z; const Vec from=f.eye-p.middle;
            for (std::size_t n=0;n<p.logs.size();++n) { const auto& q=p.logs[n]; const float dx=(q.foot[0]+q.top[0])*.5f-float(from.x), dy=(q.foot[1]+q.top[1])*.5f-float(from.y), dz=(q.foot[2]+q.top[2])*.5f-float(from.z), d=std::max(1.f,std::sqrt(dx*dx+dy*dy+dz*dz)-6);
                if (d>far_*(.62f+.38f*float(int(q.more)%97)/97.f) || q.radius/d<pixel*.18f) continue;
                lists_[d*near_<28 ? 0 : d*near_<130 ? 1 : 2].push_back(float(p.row*planet::felled::kLogs+int(n))); }
        }
        std::size_t at=0; const std::size_t most=std::size_t(kRow)*kList*4; for (auto& l:lists_) { if (at+l.size()>most) l.resize(most-at); std::copy(l.begin(),l.end(),rows_.begin()+std::ptrdiff_t(at)); at+=l.size(); }
        drawn_=at; if (!at) return;
        dev.updateTexture(patches_,0,0,kPatches,1,places.data(),kPatches*16); dev.updateTexture(list_,0,0,kRow,std::max(1,int((at/4+kRow-1)/kRow)),rows_.data(),kRow*16);
    }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_ && f.column.texel<.5 && f.column.still()) draw(dev,f,true); }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_ && drawn_) for (const auto& [b,k]:cast_by_) if (log_.tell(k,f.eye,30.)) out.changed.push_back(b); log_.sweep(); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_) draw(dev,f,false); }
    int host() const override { return body_; }
    double ready() const override { double w=0; for (const auto& m:missing_) w+=m.weight; return missing_.empty() ? 1 : std::clamp(1-w/std::max(w+double(map_.size())*.1,1e-6),0.,.99); }
    void shutdown(gfx::Device& dev) override {
        for (auto* t:{&logs_,&patches_,&list_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } for (auto* b:{&vb_,&ib_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
        for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&castShader_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } map_.clear();
    }

private:
    std::vector<std::pair<Casts::Ball,std::uint64_t>> cast_by_; CastLog log_;
    static constexpr int kPatches=512, kRow=256, kList=128;
    struct Patch { Vec middle; int row=-1; double seen=0; std::vector<planet::Log> logs; };
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<56|std::uint64_t(std::uint32_t(t.x))<<28|std::uint32_t(t.y); }
    double last_=0;          // seconds: when the eye was last down here
    void drop() { auto old=map_.end(); for (auto i=map_.begin();i!=map_.end();++i) if (i->second.row>=0 && i->second.seen<now_-1 && (old==map_.end() || i->second.seen<old->second.seen)) old=i; if (old!=map_.end()) { free_.push_back(old->second.row); map_.erase(old); } }
    void draw(gfx::Device& dev, const Frame& f, bool cast) {
        struct { float turn[3][4], misc[4], up[4], clip[16]; } u{}; std::memcpy(u.clip,f.sunClip.m,sizeof u.clip); for (int i=0;i<3;++i) { u.turn[i][0]=float(f.turn[i].x); u.turn[i][1]=float(f.turn[i].y); u.turn[i][2]=float(f.turn[i].z); }
        dev.setPipeline(cast ? castPipe_ : pipe_); if (!cast) sunFrame_(); air_.bind(dev,4); dev.setTexture(1,logs_); dev.setTexture(2,patches_); dev.setTexture(3,list_); dev.setVertexBuffer(vb_); dev.setIndexBuffer(ib_);
        const auto up=f.toSceneAxis(planet::normalize(f.eye)); u.up[0]=up.x; u.up[1]=up.y; u.up[2]=up.z; u.misc[1]=float(1/f.unit); u.misc[2]=float(2*std::tan(f.camera.fovY*.5f)/float(f.height)); std::size_t at=0;
        for (int l=0;l<3;++l) { const auto n=lists_[l].size(); const int m=cast && l==0 ? 1 : l; if (n && (!cast || l<2 || f.column.texel>.08)) { u.misc[0]=float(at); u.misc[3]=float(l); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(count_[m],first_[m],0,std::uint32_t(n)); } at+=n; }
    }

    static constexpr const char* kVertex=R"(
layout(std140) uniform U0 { vec4 t_turn[3]; vec4 t_misc; vec4 t_up; mat4 t_clip; };
layout(location=0) in vec3 a_at;
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2D tex3;
out vec3 v_pos; out vec3 v_nrm; out vec3 v_axis; out vec4 v_wood; out vec3 v_haze; out vec3 v_left; flat out vec3 v_sun; flat out vec3 v_sky; flat out vec4 v_own;
float r01(float n){ return fract(sin(n*12.9898)*43758.5453); }
void main(){
  int i=int(t_misc.x+0.5)+gl_InstanceID, id=int(texelFetch(tex3,ivec2((i/4)%256,i/1024),0)[i%4]+0.5), row=id/512, k=(id%512)*2;
  vec4 foot=texelFetch(tex1,ivec2(k,row),0), top=texelFetch(tex1,ivec2(k+1,row),0); vec3 o=texelFetch(tex2,ivec2(row,0),0).xyz;
  vec3 d3=top.xyz-foot.xyz, A=vec3(dot(t_turn[0].xyz,d3),dot(t_turn[1].xyz,d3),dot(t_turn[2].xyz,d3)), F=vec3(dot(t_turn[0].xyz,foot.xyz),dot(t_turn[1].xyz,foot.xyz),dot(t_turn[2].xyz,foot.xyz));
  float L=length(A), own=floor(top.w), moss=fract(top.w), R=foot.w, s1=r01(own+1.3), s2=r01(own+4.1), s3=r01(own+7.7); A/=L; vec3 up=t_up.xyz, S=normalize(cross(A,up)), U=cross(S,A);
  float t=a_at.x, a=a_at.y*6.2831853, kind=a_at.z; vec3 p, n;
  if(kind<1.5){
    float thin=mix(1.0,0.42+0.2*s1,t), flare=1.0+0.55*exp(-t*L*1.7), r=R*thin*flare, knots=0.05*sin(a*3.0+t*L*1.3+own)+0.035*sin(a*5.0-t*L*2.1+own*2.0); r*=1.0+knots;
    float jag=kind>-0.5&&t>0.999?(0.5+0.5*sin(a*4.0+own))*sin(a*9.0+own*3.0)*R*1.6*step(0.35,s2):0.0;       // most tops are broken off
    vec3 out1=S*cos(a)+U*sin(a), bend=(S*(s2-0.5)+U*(s3-0.7)*0.4)*sin(t*3.1415927)*L*0.035; p=A*(t*L+jag)+bend+out1*(kind<-0.5?0.0:r); n=kind<0.5&&kind>-0.5?out1:(t<0.5?-A:A);
  } else {      // roots: a plate torn out of the ground, only some trunks have it
    float q=kind-2.0, has=step(0.45,s3), w=q*0.7+own, l=R*(2.2+2.6*r01(own+q*3.1))*has, b=w+1.1*(r01(q+own*1.7)-0.5); vec3 out1=S*cos(w)+U*sin(w), side=cross(A,out1), way=normalize(out1+side*(b-w)*t*1.4+A*(r01(q*5.0+own)-0.55)*0.9+side*0.5*sin(t*5.0+q+own)*t); float r=R*0.36*pow(1.0-t,0.65)*(0.6+0.8*r01(q*2.3+own))*has+0.006; vec3 e=normalize(cross(way,A)), g=cross(e,way); n=e*cos(a)+g*sin(a); p=A*R*0.3+out1*R*0.7+way*l*t+n*r;
  }
  v_pos=o+(F+p)*t_misc.y;
#ifdef GENESIS_CAST
  gl_Position=t_clip*vec4(v_pos,1.0);
#else
  v_nrm=n; v_axis=A; v_wood=vec4(kind>1.5?t*R*4.0:t*L,a_at.y,kind,R); v_own=vec4(own,moss,s1,L); vec3 h=(o+F*t_misc.y)/t_misc.y; float r2=length(h+aEye.xyz), mu=dot(up,aTo.xyz); airThrough(normalize(h),length(h),v_haze,v_left); v_sun=airSunAt(max(r2,aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
  gl_Position=u_viewProj*vec4(place(v_pos),1.0);
#endif
}
)";
    static constexpr const char* kFragment=R"(
layout(std140) uniform U0 { vec4 t_turn[3]; vec4 t_misc; vec4 t_up; mat4 t_clip; };
in vec3 v_pos; in vec3 v_nrm; in vec3 v_axis; in vec4 v_wood; in vec3 v_haze; in vec3 v_left; flat in vec3 v_sun; flat in vec3 v_sky; flat in vec4 v_own;
layout(location=0) out vec4 o_color;
float h21(vec2 p){ p=fract(p*vec2(123.34,456.21)); p+=dot(p,p+45.32); return fract(p.x*p.y); }
// Noise that closes round the trunk: x along it, y the turn, `many` cells round.
float ring(vec2 x,float many){ vec2 i=floor(x), f=fract(x); f=f*f*(3.0-2.0*f); float y0=mod(i.y,many), y1=mod(i.y+1.0,many); return mix(mix(h21(vec2(i.x,y0)),h21(vec2(i.x+1.0,y0)),f.x),mix(h21(vec2(i.x,y1)),h21(vec2(i.x+1.0,y1)),f.x),f.y); }
void main(){
  vec3 V=-normalize(v_pos), L=aTo.xyz, N=normalize(v_nrm), up=t_up.xyz, face=normalize(cross(dFdx(v_pos),dFdy(v_pos))); if(dot(face,V)<0.0) face=-face; if(dot(N,face)<0.0) N=-N;
  float x=v_wood.x, y=v_wood.y, dist=length(v_pos)/t_misc.y, foot=dist*t_misc.z, R=v_wood.w, own=v_own.x; vec3 q=v_pos/t_misc.y; bool cut=v_wood.z>0.5&&v_wood.z<1.5;
  // Grey weathered wood, checked along the grain; bark hangs on here and there.
  float big=ring(vec2(x*0.45+own*3.7,y*5.0),5.0), mid=ring(vec2(x*1.9+own,y*13.0+sin(x*0.7+own)*0.6),13.0), grain=foot<0.03?ring(vec2(x*3.2+own,y*61.0),61.0):0.5, fine=foot<0.006?ring(vec2(x*14.0,y*211.0),211.0):0.5;
  float w1=ring(vec2(x*1.1+own*1.3,y*19.0),19.0), crack=(1.0-smoothstep(0.0,0.075,abs(w1-0.5)))*smoothstep(0.35,0.65,big)*smoothstep(0.05,0.012,foot), bark=smoothstep(0.62,0.70,ring(vec2(x*0.6+own*7.1,y*4.0),4.0)*0.75+mid*0.25);
  vec3 c=mix(vec3(0.165,0.150,0.132),vec3(0.310,0.290,0.262),mid*0.5+big*0.5)*(0.78+0.30*v_own.z); c*=0.72+0.42*grain; c*=0.85+0.3*fine; c=mix(c,vec3(0.105,0.078,0.056)*(0.6+0.8*grain)*(0.7+0.6*fine),bark*0.85); c=mix(c,vec3(0.030,0.025,0.021),crack*0.9);
  if(cut){ c=vec3(0.30,0.245,0.18)*(0.7+0.5*h21(floor(q.xy*60.0))*step(foot,0.01)); }
  float lift=dot(N,up), green=v_own.y*smoothstep(0.35,0.8,lift*0.55+mid*0.45+big*0.25)*(0.55+0.45*v_own.y); c=mix(c,vec3(0.065,0.085,0.022)*(0.55+0.9*fine*grain*2.0),green);
  if(foot<0.02){ vec3 T=normalize(cross(v_axis,N)); float e=1.5/61.0, g2=ring(vec2(x*3.2+own,(y+e)*61.0),61.0), k2=ring(vec2(x*1.1+own*1.3,(y+e)*19.0),19.0), slope=(g2-grain)*0.55+(abs(k2-0.5)<0.075&&crack<0.4?-0.5:0.0)*0.8; N=normalize(N+T*slope*smoothstep(0.02,0.006,foot)*(cut?0.0:1.0)); }
  c=snowed(c,N,up,1.0);
  float nl=max(dot(N,L),0.0), shade=nl>0.0?sunShade(v_pos,face):0.0, low=0.5-0.5*lift; vec3 H=normalize(V+L); float spec=0.035*pow(max(dot(N,H),0.0),14.0);
  vec3 light=v_sun*nl*shade+v_sky*(0.5+0.5*lift)*0.95+(v_sky*0.16+v_sun*max(dot(up,L),0.0)*0.10)*low; vec3 o=c*light+v_sun*shade*spec*(1.0-green);
  if(aTorch.x>0.0) o+=c*(torchLight(q,N)+torchBack(q,N));
  o_color=vec4(rtsEncodeScene(o*v_left+v_haze),1.0); }
)";
    Air air_; std::function<void()> sunFrame_; std::string shade_; float far_=850, near_=1; int body_=-1; double now_=0; std::size_t drawn_=0; std::map<std::uint64_t,Patch> map_; std::vector<int> free_; std::vector<Want> missing_; std::array<std::vector<float>,3> lists_; std::vector<float> rows_;
    gfx::BufferHandle vb_, ib_; std::uint32_t first_[3]{}, count_[3]{}; gfx::TextureHandle logs_, patches_, list_; gfx::ShaderHandle shader_, castShader_; gfx::PipelineHandle pipe_, castPipe_;
};

} // namespace genesis::world

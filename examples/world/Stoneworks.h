#pragma once
// The pyramids of Giza and the Great Wall in the scene, docs/stoneworks.md. The workers lay the stones of a tile of the ground (planet/Stoneworks.h); here the
// tiles are chosen by the way to them, one level melts into the next, and the shader draws what is smaller than a stone: joints, chips, stains, sand and soil at the foot.
// No file, no picture: some megabytes of points near the place and nothing elsewhere.
#include "../planet/Stoneworks.h"
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include <array>
#include <functional>
#include <string>
#include <unordered_map>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class Stoneworks final : public Layer {
public:
    /// land: metres over the radius of the ground as it is drawn now, NaN where there is none.
    Stoneworks(std::function<void()> sun, std::function<const Air*(int)> air, std::function<double(int,Vec)> land, bool lean) : sun_(std::move(sun)), air_(std::move(air)), land_(std::move(land)), lean_(lean) {}
    const char* name() const override { return "stoneworks"; }
    void body(int b) { body_=b; }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { std::size_t n=0; for (const auto& [k,p]:map_) n+=p.bytes; return n; }
    std::size_t triangles() const { std::size_t n=0; for (const auto& d:draw_) n+=d.of->corners/3; return n; }

    bool init(gfx::Device& dev) override {
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(4)+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(4)+kBlock+pagedShadowGlsl()+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="stoneworks"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="stoneworks: "+std::string(dev.lastError()); return false; }
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.label="stoneworks, shadow"; cast_=dev.createShader(d); if (!cast_.valid()) { error_="stoneworks, shadow: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(planet::stones::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="stoneworks"; p.attrCount=4;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::Float2,16}; p.attrs[3]={3,gfx::VertexFormat::UByte4N,24};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; p.label="stoneworks, shadow"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return; draw_.clear(); open_.clear(); share_=1; close_=1e300; now_=f.seconds; const auto* air=air_(body_); if (!air || !air->sheets || f.altitude>kHigh || f.altitude<-20) { if (!map_.empty() && now_>last_+20) rest(dev,body_); return; }
        double all=0, have=0; bool any=false, melts=false; const float step=float(std::clamp(double(f.dt),.0,.1)/kMelt);
        for (auto& [k,p]:map_) p.aim=false;
        // What this distance asks for; a tile stands until all of its four can take its place.
        walk(f,true,[&](const planet::Tile& t, double way, double need) { any=true; ++all; if (const auto i=map_.find(planet::stones::code(t)); i!=map_.end()) { ++have; i->second.used=now_; } else open_.push_back({body_,t,(need>0 ? 40 : 8)/(1+way*.004)}); });
        for (auto i=map_.begin();i!=map_.end();) { auto& p=i->second; const float was=p.part; p.part=std::clamp(p.part+(p.aim ? step : -step),0.f,1.f); if (!p.met && p.aim) { p.met=true; if (calm_) p.part=1; } if (p.part>0) p.used=now_; if (p.part!=(p.aim ? 1.f : 0.f)) melts=true; if (was!=p.part && (p.part==0 || was==0)) log_.again(i->first);
            if (p.corners && p.part>0 && hangs(p,f)) melts=true;
            else if (p.corners && p.part>0) { const double d=std::max(planet::length(p.middle-f.eye)-p.radius,0.); draw_.push_back({&p,i->first,d}); close_=std::min(close_,std::max(d,.2)); }
            if (now_>p.used+(p.level>16 ? 20 : 60)) { drop(dev,p); i=map_.erase(i); } else ++i; }
        std::sort(draw_.begin(),draw_.end(),[](const Drawn& a, const Drawn& b) { return a.way<b.way; }); if (any) last_=now_; calm_=!any || map_.empty(); share_=all>0 ? have/all : 1; if (melts) share_=std::min(share_,.995);
    }
    void wants(std::vector<Want>& list) override { list.insert(list.end(),open_.begin(),open_.end()); }
    int ahead(gfx::Device&, const Frame& f, std::vector<Want>& out) override {
        if (f.body!=body_ || f.altitude>kHigh || f.altitude<-20) return 0; int all=0; walk(f,false,[&](const planet::Tile& t, double way, double) { ++all; if (const auto i=map_.find(planet::stones::code(t)); i!=map_.end()) i->second.used=std::max(i->second.used,f.seconds); else out.push_back({body_,t,30/(1+way*.004)}); }); return all;
    }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* b, std::size_t size) override {
        if (body!=body_) return; const auto key=planet::stones::code(t); if (map_.count(key)) return; Piece p; p.level=t.level; p.used=now_; planet::stones::Head h; if (size>=sizeof h) { std::memcpy(&h,b,sizeof h); if (size!=sizeof h+std::size_t(h.points)*sizeof(planet::stones::Point)+std::size_t(h.corners)*4) return;
            p.middle={h.middle[0],h.middle[1],h.middle[2]}; p.radius=h.radius; p.corners=h.corners; p.bytes=size-sizeof h; gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=std::size_t(h.points)*sizeof(planet::stones::Point); q.data=b+sizeof h; q.label="stoneworks"; p.points=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.data=b+sizeof h+q.size; q.size=std::size_t(h.corners)*4; p.index=dev.createBuffer(q); if (!p.points.valid() || !p.index.valid()) { drop(dev,p); return; } foot(p); }
        map_.emplace(key,std::move(p));
    }
    void casts(const Frame& f, Casts& out) override { if (f.body==body_) for (const auto& d:draw_) if (d.of->aim && d.way<kShade && log_.tell(d.key,f.eye,1e300,{d.of->middle,d.of->radius})) out.changed.push_back({d.of->middle,d.of->radius}); log_.sweep(&out.changed); }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty() || f.column.moving) return; dev.setPipeline(castPipe_); for (const auto& d:draw_) if (d.of->aim && d.way<kShade && f.column.meets(d.of->middle-f.eye,d.of->radius)) put(dev,f,d,f.sunClip);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || draw_.empty()) return; const Air* air=air_(body_); if (!air || !air->sheets) return; dev.setPipeline(pipe_); sun_(); air->bind(dev,4); for (const auto& d:draw_) if (f.needed(d.of->middle,d.of->radius)>=1) put(dev,f,d,{});
    }
    double nearest(int body, Vec, double) override { return body==body_ ? close_ : 1e300; }
    int host() const override { return body_; }
    double ready() const override { return share_; }

    /// Metres over the radius of the pavement of the wall or of the slope of a pyramid, if one of them lies under this place; NaN elsewhere.
    double floor(int body, Vec dir) const {
        if (body!=body_) return NAN; namespace st=planet::stones; const int i=areaOf(dir); if (i<0) return NAN; double x, y; st::flat(st::kAreas[i],dir,x,y);
        if (!i) { for (const auto& p:st::kPyramids) if (const double d=st::apart(p,x,y)+p.inset; d<0) return p.level+std::min(-d/p.run,p.high); return NAN; }
        const auto& m=lines(i); const auto n=m.at(x,y); if (n.away>12) return NAN; const auto c=st::chain(n.chain); return n.away<st::topWide(c)/2+.1 ? st::stand(c,n.t).deck : NAN;
    }
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        if (body!=body_ || areaOf(planet::normalize(eye))<0) return -1; namespace st=planet::stones; const double most=std::min(far,600.);
        const auto in=[&](double t) { const Vec p=eye+dir*t; const double r=planet::length(p), h=r-6371000; const Vec d=p*(1/r); const double top=floor(body,d); if (std::isfinite(top) && h<top-.02) return true; double x, y; const int i=areaOf(d); if (i) return false; st::flat(st::kAreas[0],d,x,y); x-=st::kSphinxX; y-=st::kSphinxY; return x>-3 && x<76 && std::fabs(y)<13 && h<st::kSphinxFloor+22 && st::sphinx({x,y,h-st::kSphinxFloor},false)<.05; };
        if (in(0)) return -1; for (double t=0, s=.4;t<most;) { const double n=std::min(t+s,most); if (in(n)) { double a=t, b=n; for (int k=0;k<8;++k) { const double m=(a+b)/2; (in(m) ? b : a)=m; } return std::max(a,1e-3); } t=n; s=std::min(s*1.04,2.); } return -1;
    }
    void rest(gfx::Device& dev, int body) override { if (body!=body_) return; for (auto& [k,p]:map_) drop(dev,p); map_.clear(); draw_.clear(); open_.clear(); calm_=true; }
    void shutdown(gfx::Device& dev) override { rest(dev,body_); for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }

private:
    static constexpr double kHigh=60000, kShade=6000, kMelt=.35, kWallSeen=15000;      // metres of height; how far shadows go; seconds one level takes to melt into another; five metres of wall are half a pixel there
    struct Piece { gfx::BufferHandle points, index; Vec middle; double radius=0, used=0, seen=-1e9; std::uint32_t corners=0; std::size_t bytes=0; int level=0; float part=0; bool aim=false, met=false, stood=false; Vec foot; double land=NAN; };      // foot, land: a place under it and the height the ground has there once it is laid to the stones
    struct Drawn { Piece* of; std::uint64_t key; double way; };
    struct Block { float right[4], ahead[4], up[4], at[4], more[4], clip[16]; };

    static int areaOf(Vec d) { for (int i=0;i<3;++i) { const auto& a=planet::stones::kAreas[i]; const Vec m=heart(i); if (planet::dot(d,m)>1-.5*std::pow(a.reach*1.02/6371000,2)) return i; } return -1; }
    static Vec heart(int i) { static const std::array<Vec,3> h{planet::direction(planet::stones::kAreas[0].lat,planet::stones::kAreas[0].lon),planet::direction(planet::stones::kAreas[1].lat,planet::stones::kAreas[1].lon),planet::direction(planet::stones::kAreas[2].lat,planet::stones::kAreas[2].lon)}; return h[std::size_t(i)]; }
    const planet::stones::WallMap& lines(int i) const { auto& m=lines_[std::size_t(i)]; if (!m) m=std::make_unique<planet::stones::WallMap>(i); return *m; }
    /// While the ground is still rough, it may lie far below the foot of the stones: near by they wait for it and do not hang in the air.
    bool hangs(Piece& p, const Frame& f) const {
        if (!std::isfinite(p.land) || !land_) return false; const double way=std::max(planet::length(p.middle-f.eye)-p.radius,0.), least=std::max(2.4,way*.015)*(p.stood ? 2 : 1); const double h=land_(body_,p.foot); const bool off=!std::isfinite(h) || h<p.land-least; p.stood=!off; return off;
    }
    void foot(Piece& p) const {
        namespace st=planet::stones; const Vec d=planet::normalize(p.middle); const int i=areaOf(d); if (i<0) return; double x, y; st::flat(st::kAreas[i],d,x,y); if (!i) { p.foot=d; p.land=st::gizaLand(x,y); return; }
        const auto n=lines(i).at(x,y); if (n.away>40) return; const auto s=st::stand(st::chain(n.chain),n.t); p.foot=st::over(st::kAreas[i],s.x,s.y); p.land=s.ground;
    }
    /// Whether a tile can hold anything, without asking a worker.
    bool holds(int area, const planet::Tile& t) const {
        if (!area) return planet::length(planet::normalize(t.at(.5,.5))-heart(0))*6371000<planet::stones::kAreas[0].reach+t.side(6371000)*.75; auto& h=held_[std::size_t(area)]; if (h.empty()) h=planet::stones::walled(area); return std::binary_search(h.begin(),h.end(),planet::stones::code(t)); }
    /// The tiles that should stand now, each with the way to it. aim: also says which of those here are drawn meanwhile.
    template<class Ask> void walk(const Frame& f, bool aim, const Ask& ask) {
        const Vec up=planet::normalize(f.eye); for (int i=0;i<3;++i) { const auto& a=planet::stones::kAreas[i]; const double off=planet::length(up-heart(i))*f.radius; if (std::hypot(std::max(off-a.reach,0.),f.altitude)>(i ? kWallSeen : kHigh)) continue;
            auto& roots=roots_[std::size_t(i)]; if (roots.empty()) { const auto m=planet::stones::tileAt(heart(i),planet::stones::kCoarse); const int n=int(a.reach/900)+2; for (int y=-n;y<=n;++y) for (int x=-n;x<=n;++x) if (planet::Tile t{m.face,m.level,m.x+x,m.y+y}; holds(i,t)) roots.push_back(t); }
            for (const auto& t:roots) node(f,i,t,aim,ask); }
    }
    /// Is everything of this tile here that would be drawn in its place?
    bool stands(int area, const planet::Tile& t) const { return !holds(area,t) || map_.count(planet::stones::code(t)); }
    template<class Ask> void node(const Frame& f, int area, const planet::Tile& t, bool aim, const Ask& ask) {
        const double side=t.side(f.radius); const auto here=map_.find(planet::stones::code(t)); const Vec mid=here!=map_.end() && here->second.corners ? here->second.middle : planet::normalize(t.at(.5,.5))*(planet::length(f.eye)-f.altitude); const double r=side*.75, way=std::max(planet::length(mid-f.eye)-r,0.); if (area && way>kWallSeen) return;
        const double need=f.needed(mid,here!=map_.end() && here->second.corners ? here->second.radius : r+60), k=lean_ ? .95 : area ? 1.7 : 1.55; ask(t,way,need); if (aim && here!=map_.end() && need>0) here->second.seen=now_;
        const bool split=t.level<planet::stones::kFine && way<side*k && (need>0 || (here!=map_.end() && here->second.seen>now_-Frame::kIdle)); planet::Tile kids[4]; bool whole=split; if (split) for (int q=0;q<4;++q) { kids[q]={t.face,t.level+1,t.x*2+(q&1),t.y*2+(q>>1)}; whole=whole && stands(area,kids[q]); }
        if (split && (!aim || whole || here==map_.end())) { for (const auto& c:kids) if (holds(area,c)) node(f,area,c,aim,ask); return; }
        if (split) for (const auto& c:kids) if (holds(area,c)) ask(c,way,need); if (aim && here!=map_.end()) here->second.aim=true;
    }
    static void drop(gfx::Device& dev, Piece& p) { for (auto* b:{&p.points,&p.index}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } p.corners=0; }
    void put(gfx::Device& dev, const Frame& f, const Drawn& d, const aiverse::render::mat4& clip) {
        Block b{}; const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; set(b.right,{1,0,0}); set(b.ahead,{0,1,0}); set(b.up,{0,0,1}); const auto o=f.toScene(d.of->middle); b.at[0]=o.x; b.at[1]=o.y; b.at[2]=o.z; b.at[3]=float(f.unit);
        // A tile that comes fills the dots of the net that the one that goes leaves.
        b.more[0]=float(2*std::tan(f.camera.fovY*.5)/f.height); b.more[1]=areaOf(planet::normalize(d.of->middle))==0 ? 0.f : 1.f; b.right[3]=d.of->aim ? 0.f : 1-d.of->part; b.ahead[3]=d.of->aim ? d.of->part : 1.f; if (b.more[1]>0) b.ahead[3]=std::min(b.ahead[3],float(std::clamp((kWallSeen-d.way)/(kWallSeen*.45),0.,1.))); std::memcpy(b.clip,clip.m,sizeof b.clip);
        dev.setUniforms(0,&b,sizeof b); dev.setVertexBuffer(d.of->points); dev.setIndexBuffer(d.of->index); dev.drawIndexed(d.of->corners,0);
    }

    std::function<void()> sun_; std::function<const Air*(int)> air_; std::function<double(int,Vec)> land_; bool lean_=false, calm_=true; int body_=-1; std::string error_; double now_=0, last_=-1e9, share_=1, close_=1e300; std::unordered_map<std::uint64_t,Piece> map_; std::vector<Drawn> draw_; std::vector<Want> open_; CastLog log_;
    mutable std::array<std::unique_ptr<planet::stones::WallMap>,3> lines_; mutable std::array<std::vector<std::uint64_t>,3> held_; std::array<std::vector<planet::Tile>,3> roots_; gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 wX, wY, wZ, wAt, wMore; mat4 wClip; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at;
void main(){ gl_Position=wClip*vec4(wAt.xyz+wX.xyz*a_at.x+wY.xyz*a_at.y+wZ.xyz*a_at.z,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec2 a_uv; layout(location=3) in vec4 a_l;
out highp vec3 v_pos; out vec3 v_n; out highp vec2 v_uv; out vec4 v_l; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; flat out float v_stuff;
void main(){ vec3 s=wAt.xyz+wX.xyz*a_at.x+wY.xyz*a_at.y+wZ.xyz*a_at.z, n=a_n.xyz/127.5-1., up=normalize(wAt.xyz*wAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
  v_pos=s; v_n=normalize(wX.xyz*n.x+wY.xyz*n.y+wZ.xyz*n.z); v_uv=a_uv; v_l=a_l; v_stuff=a_n.w;
  v_sun=airSunAt(max(length(s*wAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; v_sky=mix(v_sky,vec3(dot(v_sky,vec3(.2126,.7152,.0722))),.25); airThrough(normalize(s),length(s)*wAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    // Stuffs of planet/Stoneworks.h: 0 a block of limestone, 1 casing, 2 red granite, 3 grey brick, 4 pavement, 5 bedrock, 6 rubble, 7 courses of a pyramid from afar, 8 walls of cut stone, 9 roof tiles.
    static constexpr const char* kFragment=R"(
in highp vec3 v_pos; in vec3 v_n; in highp vec2 v_uv; in vec4 v_l; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; flat in float v_stuff;
layout(location=0) out vec4 o_color;
float d1(vec2 i){ i=mod(i,vec2(1021.,1009.)); vec3 q=fract(vec3(i.xyx)*vec3(.1031,.1030,.0973)); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float speck(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(d1(i),d1(i+vec2(1,0)),f.x),mix(d1(i+vec2(0,1)),d1(i+1.),f.x),f.y); }
float many(vec2 p){ return speck(p)*.5+speck(p*2.17+7.3)*.3+speck(p*4.9+3.1)*.2; }
float fFoot, fChina;
// A net of stones: rows `h` high with their own shift, stones about `w` wide. x: metres to the nearest joint, y: a number of the stone, z: another.
vec3 net(vec2 p,float w,float h,float loose){ p.y+=loose*.10*h*(speck(vec2(p.x*.9,p.y*.4))-.5); float r=floor(p.y/h); float x=p.x/w+.5*mod(r,2.)+loose*(d1(vec2(r,3.))-.5); float c=floor(x), cut=(d1(vec2(c,r))-.5)*.5*loose, nx=(d1(vec2(c+1.,r))-.5)*.5*loose; float f=x-c; if(f<cut){ c-=1.; nx=cut; cut=(d1(vec2(c,r))-.5)*.5*loose; f+=1.; nx+=0.; } else if(f>1.+nx){ c+=1.; cut=nx; nx=(d1(vec2(c+1.,r))-.5)*.5*loose; f-=1.; }
  float ex=min(f-cut,1.+nx-f)*w, ey=min(fract(p.y/h),1.-fract(p.y/h))*h; if(loose>0.){ float k=.05*loose; ex=length(max(vec2(k)-vec2(ex,ey),0.)); ey=k-ex; ex=ey; } return vec3(max(min(ex,ey),0.),d1(vec2(c+17.,r)),d1(vec2(c,r+31.))); }
vec3 stones(int s,vec2 p){ if(s==1) return net(p,1.35,.92,.3); if(s==2) return net(p,1.7,1.,.4); if(s==3) return net(p,.385,.105,0.); if(s==4) return net(p,.40,.40,.12); if(s==8) return fChina>.5?net(p,.86,.44,.75):net(vec2(p.x,p.y+.15*sin(p.y*4.3)),.95,.56,.6); if(s==9) return net(p,.24,8.,0.); return vec3(1.,.5,.5); }
float wide(int s){ return s==3||s==1?.006:s==4?.010:.016; }
// Height of the skin in metres over the flat of the face.
float skin(int s,vec2 p,float tone){ float near=smoothstep(.05,.012,fFoot), close=smoothstep(.007,.0016,fFoot), h=0.; vec2 q=p+tone*vec2(37.,91.);
  if(s==0||s==6||s==2){ h=.085*many(q*1.3)+near*.034*many(q*4.3)+near*.010*many(q*13.)+close*.004*speck(q*41.); h-=near*.03*smoothstep(.62,.80,speck(q*3.7+11.)); }
  else if(s==5){ p+=(tone-.5)*vec2(23.,41.); float bed=p.y*2.3+.6*speck(vec2(p.x*.12,p.y*.5)); h=.10*many(vec2(p.x*.35,bed*2.2))+near*.03*many(vec2(p.x*1.7,p.y*7.))+close*.004*speck(p*37.); }
  else if(s==7||s==10) h=0.;
  else if(s==9){ float a=fract(p.x/.24)-.5; h=.05*sqrt(max(.25-a*a,0.))*2.-.018*fract(p.y/.21); }
  else { vec3 n=stones(s,p); float w=wide(s)*(1.+v_l.a), e=smoothstep(w*.4,w*1.6+.004,n.x); h=(s==3?.006:s==4?.008:.020)*e*near*(1.+1.5*v_l.a)+near*(s==3?.003:.012)*(n.y-.5)*e+near*.007*many(p*6.1+n.y*30.)+close*.0018*speck(p*57.); if(s==8) h+=near*.020*many(p*3.1+n.z*17.)*e; }
  return h; }
void main(){
  float net_=fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715)))); if(net_<wX.w||net_>=wY.w) discard;
  int s=int(v_stuff+.5); fChina=wMore.y; vec3 up=normalize(wAt.xyz*wAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), px=dFdx(v_pos)*wAt.w, py=dFdy(v_pos)*wAt.w, face=cross(px*64.,py*64.); face=dot(face,face)>1e-20?normalize(face):n; if(dot(face,v)<0.) face=-face; if(s!=10&&dot(n,face)<0.) n=-n;
  float dist=length(v_pos)*wAt.w, foot=dist*wMore.x; fFoot=foot; float tone=v_l.b, wear=v_l.a, open=v_l.g, high=v_l.r*10.2, stand=1.-smoothstep(.45,.85,abs(dot(face,up))); vec2 p=v_uv, ux=dFdx(p), uy=dFdy(p);
  if(foot<.09){ float e=max(foot*1.1,.003), h0=skin(s,p,tone); vec2 g=vec2(skin(s,p+vec2(e,0.),tone)-h0,skin(s,p+vec2(0.,e),tone)-h0)/e; vec3 r1=cross(py,face), r2=cross(face,px); float det=dot(px,r1); if(abs(det)>1e-12){ vec3 T=(r1*ux.x+r2*uy.x)/det, B=(r1*ux.y+r2*uy.y)/det; g=clamp(g,-1.6,1.6); n=normalize(n-(T*g.x+B*g.y)*smoothstep(.09,.04,foot)); if(dot(n,v)<.02) n=normalize(n+v*(.03-dot(n,v))); } }
  float a=many(p*.16+3.), b=many(p*.83+tone*13.), c=foot<.12?many(p*4.3+tone*51.):.5, lift=dot(n,up), rough=.92; vec3 base=vec3(.4);
  float runs=many(vec2(p.x*2.3,p.y*.16))*.6+speck(vec2(p.x*7.,p.y*.4))*.4;      // what rain has drawn down a wall
  if(s==0||s==6){ base=mix(vec3(.335,.255,.165),vec3(.505,.405,.280),clamp(tone*.75+.45*(b-.35),0.,1.)); base*=.80+.42*c; base=mix(base,vec3(.30,.215,.135),smoothstep(.55,.75,b)*.5); base=mix(base,vec3(.22,.165,.11),smoothstep(.60,.74,speck(p*3.7+tone*vec2(137.,337.)+11.))*.35*smoothstep(.05,.02,foot)); if(s==0){ base*=mix(1.,.62+.38*smoothstep(.0,.16+.10*c,p.y),stand); base*=mix(1.,.80+.20*smoothstep(0.,.07,p.x),stand*smoothstep(.05,.015,foot)); } if(fChina>.5) base=mix(vec3(.17,.155,.135),vec3(.33,.305,.265),clamp(c*.7+b*.5,0.,1.)); }
  else if(s==1){ vec3 k=stones(1,p); float fade=smoothstep(.45,.12,foot); base=mix(vec3(.42,.345,.25),vec3(.56,.475,.36),.35+.5*(a-.3)+.35*(k.y-.5)*fade); base*=.88+.22*c; base=mix(base,vec3(.29,.225,.155),smoothstep(.48,.72,runs)*.45); base*=1.-.45*smoothstep(.02,.004,k.x)*smoothstep(.06,.015,foot); rough=.8; }
  else if(s==2){ float g=foot<.012?speck(p*130.):.5; base=mix(vec3(.225,.125,.090),vec3(.40,.25,.19),b*.6+.4*tone)*(.75+.5*mix(.5,g,smoothstep(.012,.002,foot))); base=mix(base,vec3(.10,.075,.06),smoothstep(.5,.75,runs)*.4*stand); if(fChina>.5) base=vec3(.30,.28,.25)*(.8+.4*c); rough=.72; }
  else if(s==5){ p+=(tone-.5)*vec2(23.,41.); float bed=p.y+.5*speck(vec2(p.x*.1,p.y*.5)), l=many(vec2(p.x*.05,bed*1.9)); base=mix(vec3(.32,.235,.145),vec3(.52,.42,.29),smoothstep(.25,.75,l)); base*=.82+.36*c; }
  else if(s==7){      // steps smaller than a pixel or little more: risers in the light of the sun, treads in that of the sky and sand on them; from afar as much of the treads as this eye sees
    float k=p.y/.72, row=floor(k), t=k-row, st=d1(vec2(floor(p.x/1.25+.37*row),row)), show=smoothstep(.34,.13,abs(ux.y)+abs(uy.y)); base=mix(vec3(.355,.275,.180),vec3(.475,.380,.262),clamp(.5+.8*(a-.45)+.5*(b-.45),0.,1.)); base*=mix(1.,.80+.40*st,show); vec3 out_=normalize(face-up*dot(face,up)); float flat_=max(dot(up,v),0.)*.785; flat_/=flat_+max(dot(out_,v),.05); n=normalize(mix(mix(out_,up,flat_),t<.62?out_+up*.10:up+out_*.15,show)); base*=mix(1.,smoothstep(0.,.16,t)*.45+.55,show); base=mix(base,vec3(.28,.21,.14),smoothstep(.55,.8,runs)*.25); open*=.92; if(abs(dot(face,up))<.25){ float far_=smoothstep(.4,1.3,foot); n=normalize(mix(out_,n,.5*show)+up*.5*far_); base*=mix(.66+.50*tone,.92,.7*far_)*(.86+.28*b); } else base*=(.76+.30*b)*(.86+.24*many(p*.38+tone*7.)); }
  else if(s==3){ vec3 k=stones(3,p); float fade=smoothstep(.09,.02,foot); base=vec3(.245,.228,.202)*(.86+.34*(b-.35)+.10*(c-.5)); base*=mix(1.,.70+.60*k.y,fade); base=mix(base,base*vec3(1.22,1.02,.84),step(.78,k.z)*fade*.8); base=mix(base,vec3(.40,.385,.345),smoothstep(.0075,.003,k.x)*smoothstep(.02,.004,foot)*(.75-.5*wear)); base=mix(base,vec3(.125,.113,.098),smoothstep(.50,.80,runs)*stand*(.22+.35*wear)); base=mix(base,vec3(.42,.40,.36),smoothstep(.66,.8,many(vec2(p.x*1.1,p.y*.5)+40.))*.35*stand); }
  else if(s==4){ vec3 k=stones(4,p); float fade=smoothstep(.10,.025,foot); base=vec3(.185,.170,.146)*(.78+.45*b)*mix(1.,.80+.40*k.y,fade); base*=1.-.45*smoothstep(.016,.004,k.x)*smoothstep(.03,.007,foot); base*=1.+.12*(a-.5); }
  else if(s==8){ vec3 k=stones(8,p); float fade=smoothstep(.16,.035,foot); vec3 lo=fChina>.5?vec3(.185,.165,.138):vec3(.33,.25,.162), hi=fChina>.5?vec3(.375,.345,.295):vec3(.49,.39,.27); base=mix(lo,hi,clamp(mix(.5,k.y,fade)*.75+.5*(b-.3),0.,1.)); base*=.84+.32*c; if(fChina>.5) base=mix(base,base*vec3(1.12,1.,.86),step(.6,k.z)*fade); base*=1.-(fChina>.5?.5:.32)*smoothstep(fChina>.5?.030:.018,.004,k.x)*smoothstep(.07,.015,foot); base=mix(base,base*.6,smoothstep(.52,.82,runs)*.38*stand); base=mix(base,vec3(.41,.385,.34)*(fChina>.5?1.:.9),smoothstep(.60,.78,many(p*vec2(.55,.32)+60.))*.30*stand); }
  else if(s==10){ base=mix(vec3(.050,.080,.018),vec3(.120,.135,.040),clamp(tone*.8+.35*(b-.5)+.3*max(-aSeason.y,0.),0.,1.))*(.75+.5*c); rough=.8; }
  else { base=vec3(.085,.088,.086)*(.8+.5*b)*(.7+.6*fract(p.x/.24)); rough=.75; }
  // Sand and soil: thick at the foot with a torn edge, on every ledge, in the lee. In China lichen, moss and grass on what nobody keeps.
  float low=smoothstep(1.,.0,(high-.2)/(.35+1.1*b)+.4*(c-.5)), lies=smoothstep(.55,.95,lift);
  if(s==10) low=lies=0.;
  if(fChina>.5&&s!=10){ vec3 soil=vec3(.175,.135,.085); base=mix(base,soil,low*.55*stand); float old=wear*wear; vec3 lichen=mix(vec3(.155,.160,.095),vec3(.32,.32,.25),speck(p*1.9)); base=mix(base,lichen,smoothstep(.52,.72,many(p*.7+9.)+.10*(c-.5))*(.12+.45*old)); float grown=lies*(s==6?smoothstep(.15,.6,wear):old)*smoothstep(.30,.56,a*.5+b*.5+.15*c); vec3 grass=mix(vec3(.075,.098,.030),vec3(.17,.15,.070),clamp(.5+.5*aSeason.y,0.,1.)*.40+.25*c); base=mix(base,grass*(.6+.8*c),grown*.92); }
  else if(s!=10){ vec3 sand=vec3(.400,.298,.188)*(.88+.24*c); base=mix(base,sand,clamp(max(low*.75,lies*(.25+.65*b)*(s==1?.3:1.)),0.,.9)*(s==7?.4:1.)); }
  base=snowed(base,n,up,1.);
  float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), nl=max(dot(n,aTo.xyz),0.)*(s==7?1.:smoothstep(-.02,.10,dot(face,aTo.xyz))), shade=nl>0.&&open>.02?sunShade(v_pos,face):0., nv=clamp(dot(n,v),.02,1.);
  if(s==10){ nl=clamp(.42+.58*dot(n,aTo.xyz),0.,1.); vec3 lit=dot(face,aTo.xyz)<0.?-face:face; shade=mix(.35,1.,sunShade(v_pos,lit)); }      // leaves let light through, both sides are bright
  if(s==7) shade*=smoothstep(-.10,.12,dot(face,aTo.xyz));
  vec3 land=fChina>.5?vec3(.11,.10,.06):vec3(.40,.30,.19), back=land*(v_sun*max(mu,0.)*day+v_sky); float crease=mix(.62,1.,smoothstep(0.,1.6,high));
  vec3 light=v_sun*nl*shade*day+open*crease*(v_sky*(.5+.5*lift)+back*(.5-.5*lift)*.8)+back*.05*(1.-open);
  vec3 h=normalize(v+aTo.xyz); float al=rough*rough, a2=al*al, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); float F=.04+.96*pow(1.-max(dot(h,v),0.),5.);
  vec3 o=base*light+v_sun*3.14159265*min(D*vis,8.)*F*nl*shade*day; if(aTorch.x>0.) o+=base*torchOn(v_pos,n,face,wAt.w);
  o_color=vec4(rtsEncodeScene(o*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world

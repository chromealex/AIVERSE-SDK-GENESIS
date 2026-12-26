#pragma once
// A layer of the world viewer: the giants of the deep (docs/leviathans.md). Who they are and how they come by says planet/Leviathan.h, their bodies LeviathanBody.h.
// Here: when one comes, the body bent along its way, its skin in the light of the water, its own lights, the living sparks it stirs up, its voice for the page.
//
// Only one is there at a time, and only for an eye deep under a deep sea: buffers and shaders are made then and given back when the sea is left.
// Add it after the sea and what is in it (Undersea.h), in whose light it is drawn.
#include "LeviathanBody.h"
#include "Undersea.h"
#include <functional>
#include <string>

namespace genesis::world {

class LeviathanLayer final : public Layer {
public:
    using Plan=planet::Leviathan::Plan; using Kind=planet::Leviathan::Kind; using Way=planet::LeviathanWay; using V3=Way::V3;
    static constexpr double kFirst=14, kRest=75;            // seconds in the deep before the first one sets out; from one to the next, at least

    /// bed: height of the ground over the middle radius of the body, NAN where nobody knows it yet.
    LeviathanLayer(Undersea& water, std::function<double(int, Vec)> bed, bool lean=false) : water_(water), bed_(std::move(bed)), lean_(lean) {}
    const char* name() const override { return "leviathans"; }
    int host() const override { return body_; }
    const std::string& error() const { return error_; }
    /// The planet with the sea and who lives in it; an empty list: nobody.
    void set(int body, double level, std::vector<Kind> kinds) { if (body!=body_) { way_.drop(); wait_=kFirst; turn_=0; } body_=body; level_=level; kinds_=std::move(kinds); if (kinds_.empty()) way_.drop(); }
    const std::vector<Kind>& kinds() const { return kinds_; }
    /// One is in the water near by: the picture does not stand still.
    bool moves() const { return shown_; }
    bool made() const { return points_.valid(); }
    void instant(bool on) { instant_=on; }

    /// Call one now: which of kinds(), -1 for whoever is next. It comes as soon as the eye is deep enough. False: nobody lives here.
    bool meet(int which=-1) { if (kinds_.empty()) return false; way_.drop(); wait_=0; asked_=which; return true; }
    /// For checks and films: the one that swims now, so many seconds on; at a stretch when the next picture is made.
    void run(double seconds) { ahead_+=seconds; }

    /// For the page: who is near, how far its skin is, where in the picture; calls counts the times it has raised its voice.
    struct Seen { bool on=false; int plan=0; double length=0, metres=0; Vec at; int calls=0; double wait=0; int state=0; };
    const Seen& seen() const { return seen_; }
    /// The middle of the one that is here and half its length; thick: half its width.
    bool where(Vec& at, double& radius, double& thick) const { if (!shown_) return false; at=middle_; radius=way_.kind().length*.5; thick=way_.kind().wide(); return true; }
    /// Where its skin is nearest to a place, and the way out of it there; fins not counted.
    bool beside(Vec from, Vec& at, Vec& out) const {
        if (!shown_) return false; double best=1e300; Vec q; for (int i=0;i+1<Way::kSpine;++i) { const Vec a=spine_[std::size_t(i)], d=spine_[std::size_t(i+1)]-a; const Vec p=a+d*std::clamp(planet::dot(from-a,d)/std::max(planet::dot(d,d),1e-9),0.,1.); if (const double l=planet::length(from-p);l<best) { best=l; q=p; } }
        out=best>1e-6 ? (from-q)*(1/best) : planet::normalize(from); at=q+out*way_.kind().wide(); return true;
    }
    /// The camera goes along with it.
    void watch(bool on) { way_.watch(on); }

    bool init(gfx::Device&) override { return true; }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        shown_=false; seen_.on=false; const double R=f.radius+level_, high=planet::length(f.eye)-R; const bool under=water_.under();
        if (!under || kinds_.empty() || broken_) { if (made() && (!under || kinds_.empty()) && (idle_+=f.dt)>20) drop(dev); if (!under) { way_.drop(); wait_=std::max(wait_,4.); } return; }
        idle_=0; const Vec up=planet::normalize(f.eye);
        // The sea about the eye laid flat: metres to the east and to the north of a point that is chosen anew for each visit.
        const auto bed=[&](double e, double n) { const double h=bed_(body_,toward(e,n)); return std::isnan(h) ? -600. : h-level_; };
        if (way_.state()==Way::Away) {
            origin_=up; east_=planet::normalize(planet::cross(std::fabs(up.y)>.9999 ? Vec{0,0,1} : Vec{0,1,0},up)); north_=planet::cross(up,east_);
            const double floor=bed_(body_,up)-level_; if (!(floor<-planet::Leviathan::kBed) || high>-planet::Leviathan::kDepth) { wait_=std::max(wait_,3.); return; }
            if ((wait_-=f.dt)>0) return;
            // One after another, so that all of them are met; which is the first is a matter of the planet.
            const int k=asked_>=0 && asked_<int(kinds_.size()) ? asked_ : turn_%int(kinds_.size()); const Vec look=f.toBodyAxis(lookOf(f)); const double head=std::atan2(planet::dot(look,east_),planet::dot(look,north_));
            const double luck=planet::Leviathan::part(std::uint32_t(turn_*7+k),91+std::uint32_t(tries_)), off=(luck-.5)*(asked_>=0 ? .5 : 1.5);
            if (!way_.call(kinds_[std::size_t(k)],{0,high,0},head+off,std::clamp(water_.sight()*2.1,150.,230.),luck,bed)) { wait_=2; if (++tries_>8) { tries_=0; ++turn_; asked_=-1; } return; }
            ++turn_; tries_=0; asked_=-1; wait_=kRest*(1+.8*luck); calls_=0; next_=2.5; heard_=ring_=flash_=0; if (k!=built_) { drop(dev); built_=k; }
        }
        if (!made() && !make(dev,way_.kind())) { broken_=true; drop(dev); return; }
        if (waits_ && !ready(dev)) return;
        const Vec o=planet::normalize(f.eye); const double c=planet::dot(o,origin_); const V3 eye{planet::dot(o,east_)*R/c,high,planet::dot(o,north_)*R/c};
        for (double t=ahead_+f.dt;t>0;t-=.5) way_.step(std::min(t,.5),eye,bed); ahead_=0; if (way_.state()==Way::Away) return;
        way_.spine(line_); const V3 s=way_.right(); Block& b=u_; b={}; const auto& k=way_.kind(); const bool bell=k.plan==planet::Leviathan::Bell;
        const Vec side=bell ? east_ : east_*s[0]+north_*s[2]; reach_=k.length*.75; middle_=place(line_[Way::kSpine/2],R); for (std::size_t i=0;i<line_.size();++i) spine_[i]=place(line_[i],R);
        for (int i=0;i<Way::kSpine;++i) {
            const auto j=std::size_t(i); const Vec at=place(line_[j],R)-f.eye; b.line[i]={float(at.x),float(at.y),float(at.z),0};
            const V3 &a=line_[std::size_t(std::max(i-1,0))], &d=line_[std::size_t(std::min(i+1,Way::kSpine-1))]; const Vec t=planet::normalize(east_*(a[0]-d[0])+origin_*(a[1]-d[1])+north_*(a[2]-d[2]));
            Vec r=bell ? side : planet::cross(t,origin_); r=planet::normalize(r-t*planet::dot(r,t)); b.side[i]={float(r.x),float(r.y),float(r.z),0};
        }
        voice(way_.clock()); const double gap=way_.gap(eye);
        b.look={float(std::fmod(way_.clock(),4096)),float(k.length),float(k.plan),float(std::fmod(way_.turns(),1024.)*6.283185307)}; const auto put=[](const std::array<float,3>& q, double w) { return float4{q[0],q[1],q[2],float(w)}; };
        // It lights up while it calls, and grows out of the haze: nothing of it is there at the first moment.
        b.skin=put(k.skin,flash_); b.belly=put(k.belly,instant_ ? 1. : planet::Leviathan::ease(way_.clock()/5)); b.glow=put(k.glow,k.fins); b.accent=put(k.accent,k.stout);
        seen_={true,int(k.plan),k.length,gap,place(line_[bell ? 2 : 4],R),calls_,0,int(way_.state())}; shown_=true;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !shown_) return;
        const auto use=[&](gfx::PipelineHandle p) { dev.setPipeline(p); water_.bind(dev,f); dev.setUniforms(4,&u_,sizeof u_); };
        use(solid_); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(count_);
        use(sparks_); dev.draw((lean_ ? 1200 : 5000)*6);
        if (clearCount_) { use(clear_); dev.setVertexBuffer(points_); dev.setIndexBuffer(clearIndex_); dev.drawIndexed(clearCount_); }
    }
    double nearest(int body, Vec, double) override { return body==body_ && shown_ ? std::max(seen_.metres,.5) : 1e300; }
    bool roams(int body) const override { return body==body_ && shown_; }
    void rest(gfx::Device& dev, int body) override { if (body==body_) { drop(dev); way_.drop(); shown_=false; } }
    void shutdown(gfx::Device& dev) override { drop(dev); }

private:
    struct Block { float4 look, skin, belly, glow, accent, line[Way::kSpine], side[Way::kSpine]; };
    Undersea& water_; std::function<double(int, Vec)> bed_; bool lean_=false, shown_=false, broken_=false, waits_=false, instant_=false;
    int body_=-1, turn_=0, tries_=0, asked_=-1, built_=-1, calls_=0; double level_=0, wait_=kFirst, idle_=0, ahead_=0, next_=0, flash_=0, reach_=1; std::vector<Kind> kinds_; Way way_; std::array<V3,Way::kSpine> line_{}; std::array<Vec,Way::kSpine> spine_{};
    Vec origin_{0,1,0}, east_{1,0,0}, north_{0,0,1}, middle_; Seen seen_; Block u_{}; std::string error_;
    gfx::BufferHandle points_, index_, clearIndex_; std::uint32_t count_=0, clearCount_=0; gfx::PipelineHandle solid_, clear_, sparks_; std::vector<gfx::ShaderHandle> shaders_;

    static aiverse::render::float3 lookOf(const Frame& f) { const auto v=f.camera.view(); return {-v.at(2,0),-v.at(2,1),-v.at(2,2)}; }
    Vec toward(double e, double n) const { const double R=radius(); return planet::normalize(origin_+east_*(e/R)+north_*(n/R)); }
    double radius() const { return radius_; }
    double radius_=6.4e6;
    Vec place(const V3& p, double R) { radius_=R; return planet::normalize(origin_+east_*(p[0]/R)+north_*(p[2]/R))*(R+p[1]); }
    /// It calls as it sets out, long before it is seen, and again beside the eye; its lights flare up with the voice.
    void voice(double clock) {
        const double dt=std::max(clock-heard_,0.); heard_=clock; next_-=dt; flash_*=std::exp(-dt/1.6);
        while (next_<=0) { ++calls_; next_+=way_.state()==Way::Rounds ? 16 : 24; ring_=1.2; }
        if (ring_>0) { ring_-=dt; flash_+=(1-flash_)*(1-std::exp(-dt/.35)); }
    }
    double ring_=0, heard_=0;

    bool ready(gfx::Device& dev) {
        using S=gfx::Device::PipelineColorWarmStatus; bool all=true; dev.setDeferredShaderBuild(true);
        for (auto p:{solid_,clear_,sparks_}) { const auto s=dev.warmPipelineColorStatus(p,gfx::PixelFormat::RGBA16F); if (s==S::Failed) { error_="leviathans: "+std::string(dev.lastError()); broken_=true; } if (s==S::Pending) all=false; }
        dev.setDeferredShaderBuild(false); if (broken_) { drop(dev); return false; } waits_=!all; return all;
    }
    bool make(gfx::Device& dev, const Kind& kind) {
        waits_=!instant_; if (waits_) dev.setDeferredShaderBuild(true); const bool good=parts(dev,kind); if (waits_) dev.setDeferredShaderBuild(false); return good;
    }
    bool parts(gfx::Device& dev, const Kind& kind) {
        const std::string head=std::string(kPlaceGlsl)+Undersea::words()+kBlock+kBend, water=water_.optics()+kBlock+(lean_ ? "#define SIZES 3\n" : "#define SIZES 6\n")+kNoise+aiverse::genesis::creature::eye::kGlsl;
        const auto shader=[&](const std::string& v, const std::string& p, const char* label) { gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=p.c_str(); d.uniformSlots=5; d.textureSlots=water_.textures(); d.label=label; const auto s=dev.createShader(d); if (s.valid()) shaders_.push_back(s); else error_=std::string(label)+": "+std::string(dev.lastError()); return s; };
        const auto body=shader(head+kVertex,water+kSkin,"giant of the deep"), spark=shader(head+kSparkVertex,water+kSpark,"giant, sparks"); if (!body.valid() || !spark.valid()) return false;
        gfx::PipelineDesc p; p.shader=body; p.stride=sizeof(LeviathanPoint); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="giant of the deep"; p.attrCount=3; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::Float3,12}; p.attrs[2]={2,gfx::VertexFormat::Float4,24};
        solid_=dev.createPipeline(p); p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="giant, clear"; clear_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.shader=spark; q.indexType=gfx::IndexType::None; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Additive; q.depthWrite=false; q.label="giant, sparks"; sparks_=dev.createPipeline(q);
        const auto b=LeviathanBody::make(kind,lean_); gfx::BufferDesc d; d.size=b.points.size()*sizeof(LeviathanPoint); d.data=b.points.data(); d.label="giant of the deep"; points_=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=b.solid.size()*4; d.data=b.solid.data(); index_=dev.createBuffer(d); count_=std::uint32_t(b.solid.size()); clearCount_=std::uint32_t(b.clear.size()); if (clearCount_) { d.size=b.clear.size()*4; d.data=b.clear.data(); clearIndex_=dev.createBuffer(d); }
        const bool good=solid_.valid() && clear_.valid() && sparks_.valid() && points_.valid() && index_.valid() && (!clearCount_ || clearIndex_.valid()); if (!good) error_="leviathans: "+std::string(dev.lastError()); return good;
    }
    void drop(gfx::Device& dev) {
        for (auto* b:{&points_,&index_,&clearIndex_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } for (auto* p:{&solid_,&clear_,&sparks_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto s:shaders_) dev.destroyShader(s); shaders_.clear(); built_=-1; idle_=0; waits_=false;
    }

    // vLook: seconds, length, plan, phase of the stroke; vSkin.w: flare of its lights; vBelly.w: how much of it is there. vLine: metres from the eye; vSide: to its right.
    static constexpr const char* kBlock="layout(std140) uniform U4 { vec4 gLook,gSkin,gBelly,gGlow,gAccent,gLine[40],gSide[40]; };\n";
    static constexpr const char* kBend=R"(
// The straight body laid along its way: the place there, turn: its right, up and back.
vec3 bent(vec3 p,out mat3 turn){
  float k=clamp(p.z/gLook.y,0.,1.)*39., over=p.z-clamp(p.z,0.,gLook.y); int i=int(min(floor(k),38.)); float f=k-float(i), f2=f*f, f3=f2*f; int h=max(i-1,0), j=i+1, l=min(i+2,39);
  vec3 a=gLine[h].xyz, b=gLine[i].xyz, c=gLine[j].xyz, d=gLine[l].xyz, at=.5*(2.*b+(c-a)*f+(2.*a-5.*b+4.*c-d)*f2+(3.*b-a-3.*c+d)*f3), go=.5*((c-a)+2.*(2.*a-5.*b+4.*c-d)*f+3.*(3.*b-a-3.*c+d)*f2);
  vec3 t=normalize(go), s=normalize(mix(gSide[i].xyz,gSide[j].xyz,f)); s=normalize(s-t*dot(s,t)); vec3 u=cross(t,s); turn=mat3(s,u,t); return at+s*p.x+u*p.y+t*over; }
vec4 onto(vec3 p){ vec3 g=p/lUnit.x; return lClip*vec4(lUnit.y>.5?place(g):g,1.); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 aAt; layout(location=1) in vec3 aN; layout(location=2) in vec4 aOwn; out vec3 vP; out vec3 vN; out vec3 vT; out vec3 vS; out vec4 vOwn; out vec3 vRest;
void main(){ vec3 p=aAt, n=aN; int part=int(aOwn.x+.5); float t=gLook.x, L=gLook.y, ph=gLook.w; bool bell=gLook.z>1.5;
  if(gLook.z<1.5&&((part==0&&aOwn.w>1.9)||(part==2&&aOwn.w<-.5))){                                                                     // the lower jaw turns about its hinge
    bool lizard=gLook.z<.5; float open=.13+.085*sin(t*.31)+(lizard?.10:.22)*gSkin.w, c=cos(open), s=sin(open); vec2 h=(lizard?vec2(.0155*gAccent.w,.183):vec2(-.0045*gAccent.w,.0655))*L, q=p.yz-h; p.yz=h+vec2(c*q.x+s*q.y,-s*q.x+c*q.y); n.yz=vec2(c*n.y+s*n.z,-s*n.y+c*n.z); }
  if(part==1){ float v=aOwn.z, u=aOwn.y; int no=int(aOwn.w+.5);
    if(no<4||no==8){ float r=u*u, w=ph*.5-float(no)*1.1, s=sign(p.x); p.y+=r*L*(no==1||(no==2&&gLook.z<.5)?.050:.028)*sin(w)*(no==8?.4:1.); p.z+=r*L*.012*cos(w)-v*0.; p.x-=s*r*L*.006*(1.+sin(w)); }        // flippers row slowly
    else if(no==6||no==7){ float w=u*46.-ph*1.7+(no==7?1.6:0.); p.x+=v*L*.0100*sin(w)*(.4+.6*v); n.x+=.5*cos(w)*v; }                                                               // the long fin runs in waves
    else if(no==5) p.x+=v*v*L*.003*sin(u*9.-ph); }
  else if(part==2){ float u=aOwn.y, q=aOwn.z*6.2832, a=max(aOwn.w,0.)*u*u*L*.030; p.x+=a*sin(t*.55+q-u*4.); p.y+=a*cos(t*.43+q*1.7-u*3.4); }
  else if(part==4){ float q=aOwn.y*6.2832, w=.35+.2*aOwn.y; p+=vec3(sin(t*w+q),.7*sin(t*w*1.3+q*2.),1.6*sin(t*w*.6+q*3.))*L*.006; p.x+=.10*sin(t*7.+q-aOwn.z*4.)*aOwn.z; }
  if(bell&&part!=4){ float beat=fract(ph/6.2831853), c=smoothstep(0.,.30,beat)*(1.-smoothstep(.34,.95,beat)), z=p.z/(L*.155);                                                          // it closes fast and opens slowly
    if(part==5||part==2){ float r=smoothstep(.15,1.05,z); p.xy*=mix(1.,1.-.26*c,min(r,1.)*(part==2?exp(-max(z-1.,0.)*.5):1.)); if(part==5) p.z+=L*.018*c*r; } }
  mat3 m; vP=bent(p,m); vN=m*n; vT=m[2]; vS=m[0]; vOwn=aOwn; vRest=aAt;
  // What is thinner than a pixel is drawn one wide, or its light would break into dots.
  if(part==2&&aOwn.w>.01){ float least=lMisc.x*length(vP)*.8; vP+=normalize(vN)*max(least-L*.0006,0.); }
  gl_Position=onto(vP); }
)";
    static constexpr const char* kNoise=R"(
float knot(ivec3 c){ uvec3 q=uvec3(c)*uvec3(1597334673u,3812015801u,2798796415u); uint h=(q.x^q.y^q.z)*1597334673u; h^=h>>15; h*=2246822519u; h^=h>>13; return float(h>>8)*1.1920929e-7-1.; }
vec4 knots(vec3 p){ vec3 i=floor(p), f=p-i, u=f*f*f*(f*(f*6.-15.)+10.), d=30.*f*f*(f*(f-2.)+1.); ivec3 c=ivec3(i);
  float a=knot(c), b=knot(c+ivec3(1,0,0)), e=knot(c+ivec3(0,1,0)), g=knot(c+ivec3(1,1,0)), h=knot(c+ivec3(0,0,1)), l=knot(c+ivec3(1,0,1)), m=knot(c+ivec3(0,1,1)), n=knot(c+1);
  float k1=b-a, k2=e-a, k3=h-a, k4=a-b-e+g, k5=a-e-h+m, k6=a-b-h+l, k7=-a+b+e-g+h-l-m+n;
  return vec4(d*vec3(k1+k4*u.y+k6*u.z+k7*u.y*u.z,k2+k5*u.z+k4*u.x+k7*u.z*u.x,k3+k6*u.x+k5*u.y+k7*u.x*u.y),a+k1*u.x+k2*u.y+k3*u.z+k4*u.x*u.y+k5*u.y*u.z+k6*u.z*u.x+k7*u.x*u.y*u.z); }
// Its own light on the way to the eye. Water takes red and green first, so far off lights turn blue; here less than in truth: the way counts as shorter, and a part of each colour goes
// as far as blue does, or no warm light would ever be seen past ten metres.
vec3 carried(vec3 c,float t){ vec3 T=exp(-uLost.rgb*t*.62); return c*mix(vec3(max(T.b,T.g)),T,.55); }
)";
    static constexpr const char* kSkin=R"(
in vec3 vP; in vec3 vN; in vec3 vT; in vec3 vS; in vec4 vOwn; in vec3 vRest;
// Rows of lights: x how bright here, y the soft shine around them.
vec2 lamps(float along,float across,float size,float t,float salt){ float c=floor(along), f=along-c-.5, k=knot(ivec3(int(c),int(salt),3))*.5+.5, k2=knot(ivec3(int(c),int(salt),8)); if(k<.10) return vec2(0.); size*=.45+.85*k*k; vec2 q=vec2(f+k2*.16,across+k2*.12)/size; float d=dot(q,q); float wave=.35+.65*pow(.5+.5*sin(t*.9-along*.23),3.); float on=(.45+.55*k)*wave; return vec2(on*smoothstep(1.,.70,d)*(.22+.95*exp(-d*3.5)),on*exp(-d*.6)*.17*smoothstep(.5,.22,abs(f))); }
void main(){
  int part=int(vOwn.x+.5); float t=length(vP), foot=t*lMisc.x, L=gLook.y, time=gLook.x, flare=1.+2.2*gSkin.w, z=vRest.z/L, plan=gLook.z; vec3 V=-vP/t, N=normalize(vN); if(dot(N,V)<0.) N=-N;
  vec3 p=vRest, base=gSkin.rgb, own=vec3(0.), g=vec3(0.); float gloss=.25, ao=1., a=vOwn.y, grain=0., l=L*.035, alpha=1.;
  if(part==0||part==1||part>=6) for(int i=0;i<SIZES;i++,l*=.36){ float w=smoothstep(1.5,4.,l/max(foot,1e-4)); if(w<=0.) break; vec4 e=knots(p*(part==0?vec3(1.,1.,.42):vec3(1.))/l+float(i)*11.); g+=e.xyz*w*(i==0?.10:.17); grain+=e.w*w*(i<2?.5:.3); }
  if(part==0){
    float k=cos(a), belly=smoothstep(-.10,-.62,k+.12*grain); ao=vOwn.z; base=mix(gSkin.rgb*(1.+.55*grain),gBelly.rgb*(1.+.25*grain),belly);
    if(plan<1.5){
      vec3 T=normalize(vT), S=normalize(vS), U=cross(T,S), D=normalize(S*sin(a)+U*k), A=normalize(S*k-U*sin(a)); bool jaw=vOwn.w>1.9, lizard=plan<.5; float hinge=lizard?.185:.066;
      float flesh=jaw?smoothstep(.10,.45,k):smoothstep(-.12,-.40,k)*(1.-smoothstep(.95,1.03,z/hinge));
      // Hide: plates like a mosaic, large on the back and in rows on the belly, each a low dome with a groove about it; dark saddles over the back.
      float head=1.-smoothstep(.92,1.3,z/hinge), fine=smoothstep(.50,.12,foot), size=mix(1.,.62,head)*mix(1.,1.35,belly); vec2 q=vec2(z*L/.92,a*7.)/mix(1.,.62,head)+knots(p/3.1).xy*.10, h1=mod(q,vec2(1.,1.732))-vec2(.5,.866), h2=mod(q-vec2(.5,.866),vec2(1.,1.732))-vec2(.5,.866), e=dot(h1,h1)<dot(h2,h2)?h1:h2, cell_=q-e;
      float id=knot(ivec3(floor(cell_*vec2(2.,1.1547)+.5),4))*.5+.5; vec2 ae=abs(e); float r=max(ae.x,dot(ae,vec2(.5,.866))), groove=smoothstep(.36,.50,r)*fine; fine*=.75+.25*size;
      float saddle=smoothstep(.25,.7,.5+.5*sin(z*(lizard?58.:150.)+3.*grain+sin(a*2.)))*smoothstep(-.35,.35,k); base*=mix(1.45,.42,saddle)*(.75+.5*id*fine); base*=1.-.65*groove; ao*=1.-.45*groove; vec3 dome=(T*e.x+A*e.y)*fine*(1.-flesh); g-=dome*2.0; gloss=.55;
      vec4 crust=knots(p/(L*.0065)); float old=smoothstep(.40,.70,crust.w+.5*knots(p/(L*.06)+5.).w)*smoothstep(.0,.8,k); base=mix(base,vec3(.20,.19,.16),old*.45); g+=crust.xyz*old*.2;
      if(flesh>0.){ float back=smoothstep(.10,.97,z/hinge), fold=.5+.5*sin(z*L*2.6+grain*2.); base=mix(base,vec3(.34,.10,.09)*(.35+.65*fold),flesh); ao*=mix(1.,mix(.70,.12,back),flesh); vec3 lump=fleshAt(p/(hinge*L)*22.,jaw?1.:0.); base*=mix(1.,lump.x,flesh); gloss=mix(gloss,1.5-lump.z,flesh); own+=vec3(1.,.20,.10)*flesh*lump.x*fold*(.012+.055*back*back*back*(.6+.4*sin(time*.42))); g+=T*cos(z*L*2.6+grain*2.)*flesh*.8; }
      // Gills on the neck: clefts cut into the hide, one behind another. The look goes down into them to where it meets a wall; combs of flesh in them, and the blood glows only at the bottom.
      float cell=.0118, no=clamp(floor((z-.236)/cell+.5),-2.,2.), x=(z-.236+.010*(k-.1)*(k-.1))/cell-no, high=(k+.02)/(.62-.05*abs(no)), open=.30*sqrt(max(1.-high*high,0.))*(.80+.20*sin(time*.42-no*.5));
      if(lizard&&!jaw&&open>.02&&abs(x)<.62){ float room=cell*L, vn=max(dot(V,D),.12), sx=dot(V,T)/vn/room, sa=dot(V,A)/vn, deep=L*.0170*open/.30, y=0., xx=x;
        if(abs(x)<open){ float step_=deep/16.; for(int i=0;i<16;i++){ if(abs(xx)>=open||y>=deep*(1.-pow(abs(xx)/open,2.5))) break; y+=step_; xx=x-sx*y; } float d=clamp(y/deep,0.,1.), comb=.5+.5*sin((a*L*.075-sa*y)*24.); base=mix(gSkin.rgb*.8,vec3(.34,.07,.06),smoothstep(.1,.5,d))*(.15+.85*comb); ao=mix(.75,.10,d); own+=mix(vec3(1.,.16,.07),gAccent.rgb,.35)*(pow(d,6.)*.34*(.35+.65*comb)+.012*d)*(.55+.45*sin(time*.42+no*.6)); N=normalize(D-T*sign(xx)*1.5*(1.-d*.6)*step(.01,abs(xx))); if(dot(N,V)<.02) N=normalize(N+V*(.05-dot(N,V))); gloss=.9; g*=.15; }
        else { float r=(abs(x)-open)/.10, lip=exp(-r*r); N=normalize(N+T*sign(x)*lip*(r-.35)*1.2); base=mix(base,gBelly.rgb*1.3,.5*lip); own+=vec3(1.,.2,.1)*exp(-r*2.2)*.010; } }
      // A few lights: along the flank under the plates, and under the jaw to draw in what it strains.
      if(lizard){ vec2 r1=lamps(z*52.,(k-.30-.05*sin(z*30.))*5.5,.24,time,1.); own+=gGlow.rgb*(r1.x*1.7+r1.y*.8)*smoothstep(.30,.34,z)*(1.-smoothstep(.93,.97,z)); if(jaw){ vec2 r3=lamps(z*110.,(k+.55)*4.,.24,time,3.); own+=gGlow.rgb*(r3.x*1.5+r3.y); } }
      else if(!jaw){
      vec2 r1=lamps(z*150.,(k-.05)*5.2,.28,time*1.7,1.), r2=lamps(z*75.+.5,(k+.72)*6.,.30,time*1.7,2.); float where_=smoothstep(.055,.075,z)*(1.-smoothstep(.97,.995,z)); own+=(gGlow.rgb*(r1.x*2.6+r1.y*1.1)+gAccent.rgb*(r2.x*1.2+r2.y*.4))*where_;
      float line=exp(-pow((k-.05)/.03,2.))*.10*where_; own+=gGlow.rgb*line; } }
  } else if(part==1){ float u=vOwn.y, v=vOwn.z; int no=int(vOwn.w+.5); bool long_=no==6||no==7; float rays=long_?abs(sin(z*L*1.6)):abs(sin((v*.6+u*.25)*34.)); base=mix(gSkin.rgb*1.25,mix(gSkin.rgb,gBelly.rgb,.5),.5*rays)*(1.+.4*grain);
    if(long_){ float edge=smoothstep(.78,1.,v); own+=gGlow.rgb*(edge*(.55+.45*sin(u*46.-gLook.w*1.7))*.9+(1.-rays)*(1.-rays)*.05*v); base*=1.-.3*edge; alpha=1.; gloss=.3; g*=.5; }
    else if(no==5){ g*=.6; own+=gGlow.rgb*smoothstep(.90,1.,v)*.20; }
    else { float tip=smoothstep(.80,.98,u); vec2 r=lamps(u*17.,(v-.13)*6.,.24,time,float(no)+5.); own+=gGlow.rgb*(r.x*1.1+r.y*.6)*smoothstep(.2,.35,u)+gGlow.rgb*tip*.10; if(no<5&&plan<.5) base=mix(base,vec3(.21,.20,.17),.5*smoothstep(.35,.7,grain+.5*smoothstep(.15,.0,v))); } }
  else if(part==7){ float u=vOwn.y, v=vOwn.z-.5, ridge=.5+.5*sin(v*26.+grain*2.); base=mix(gSkin.rgb*1.2,vec3(.23,.21,.17),.25+.6*u)*(.55+.6*ridge)*(1.+.5*grain); ao=.35+.65*smoothstep(0.,.45,u); gloss=.5; own+=gGlow.rgb*smoothstep(.72,1.,u)*.10; }
  else if(part==2&&vOwn.w<.01){ float u=vOwn.y; base=mix(vec3(.30,.10,.08),mix(vec3(.38,.30,.17),vec3(.62,.58,.47),smoothstep(.1,.7,u)),smoothstep(.04,.14,u)); ao=.35+.65*smoothstep(0.,.5,u); own+=gGlow.rgb*.02*u; g=vec3(0.); gloss=1.4; }
  else if(part==2){ float u=vOwn.y; base=gBelly.rgb; vec3 c=plan>1.5?mix(gGlow.rgb,gAccent.rgb,step(.72,vOwn.z)):gGlow.rgb; float run=pow(.5+.5*sin(u*16.-time*1.3+vOwn.z*6.),6.); own+=c*(smoothstep(.955,.975,u)*(plan>1.5?1.2:3.2)+run*(plan>1.5?.75:.25)+.12); g=vec3(0.); }
  else if(part==3){ vec2 q=vOwn.yz; float h=sqrt(max(1.-dot(q,q),1e-4)); vec3 X=-normalize(vT)*sign(vRest.x), M=normalize(vN)-X*q.x, C=cross(X,M); float d=1./max(dot(M,M),1e-4); vec3 Z=normalize((M*h+C*q.y)*d), Y=cross(Z,X);
    mat3 turn=transpose(mat3(X,Y,Z)); vec3 to=turn*V, up=turn*lUp.xyz; EyeDot e=eyeAt(vec3(q,h),to,up,gAccent.rgb*.8,1.,foot/vOwn.w); base=e.color; N=normalize(X*e.normal.x+Y*e.normal.y+Z*e.normal.z); if(dot(N,V)<0.) N=-N; ao=e.open; gloss=2.;
    own+=e.color*.34+(gGlow.rgb*.5+.2)*pow(max(dot(N,normalize(V+lUp.xyz)),0.),240.)*1.2; g=vec3(0.); }      // the bowl behind the lens keeps a little light, as eyes of the deep do
  else if(part==4){ base=mix(vec3(.10,.12,.14),vec3(.35,.38,.40),smoothstep(.2,-.6,vOwn.w)); own+=gGlow.rgb*step(.55,fract(vOwn.y*7.3))*smoothstep(.10,.0,abs(vOwn.z-.42))*1.1; gloss=.8; }
  else if(part==5){ float u=vOwn.z, ribs=pow(abs(cos(vOwn.y*12.)),18.), veins=pow(1.-abs(knots(vec3(p.xy/(L*.012),p.z/(L*.02))).w),14.)*smoothstep(.15,.6,u), rim=1.-abs(dot(N,V)); base=gSkin.rgb*2.2+gBelly.rgb*.3;
    alpha=clamp(.10+.55*pow(rim,2.2)+.22*ribs*smoothstep(.1,.4,u)+.10*veins,0.,.85)*(vOwn.w>.5?.5:1.); float ring=smoothstep(.90,.97,u), dots=lamps(vOwn.y*48./6.2832,(u-.93)*22.,.34,time*1.6,9.).x; own+=gGlow.rgb*(.10*pow(rim,2.)+.20*ribs*smoothstep(.1,.5,u)+.16*veins+.24*ring+2.4*dots); gloss=.5; }
  else { float u=vOwn.z; base=gAccent.rgb*.10+gSkin.rgb; if(u>1.){ float v=u-1.05; alpha=.62*(1.-smoothstep(.75,1.,v)); own+=mix(gAccent.rgb*.55,gGlow.rgb*.28,smoothstep(.0,.6,v))*(.55+.45*sin(vOwn.y*3.+v*30.-time*.8))*(1.-.5*v); }
    else own+=gAccent.rgb*(1.1+.5*grain+.35*sin(time*.42*3.1416))*(.55+.45*abs(dot(N,V))); }
  N=normalize(N-(g-N*dot(g,N))*.55); float near=1.-abs(dot(N,V));
  // Whatever brushes the skin lights up: a thin veil of living light along its outline, by which it is seen where no day comes. It is stronger where the body beats the water.
  float stir=.55+.45*knots(p/(L*.03)+vec3(0.,0.,-time*.25)).w; own+=gGlow.rgb*pow(near,2.8)*.15*stir*(part==4||part==5||part==3?0.:1.)*(.5+.8*lAim.w); own+=(gGlow.rgb+.12)*base*.42*(.35+.65*lAim.w)*(.35+.65*max(-dot(N,lUp.xyz),0.))*(1.+.8*grain);
  vec3 day,lamp; lit(base,N,vP,ao,gloss,day,lamp); own*=8.6*flare*(.55+.45*lAim.w); own=own/(1.+.12*own);
  float there=gBelly.w; vec3 c=seen(vP,day,lamp)+carried(own,t); vec3 behind=waterGlow(-V,t,uKd.w,uUp.xyz,daylight(uA.w,uSun.w))*eyeAt();
  if(there<.999&&ign()>there) discard;
  if(alpha<.999){ vec3 body=(day*exp(-uLost.rgb*t))*eyeAt()+lamp*exp(-uLost.rgb*t); o=vec4(seaOut(body*alpha+behind*alpha+carried(own,t)),alpha); } else o=vec4(seaOut(c),1.); }
)";
    // Sparks of living light the body leaves in the water: they hang in a sleeve about it, thicker toward the tail, and go out behind it.
    static constexpr const char* kSparkVertex=R"(
out vec2 vQ; out vec3 vC; out float vFar;
float hash(uint n){ n=(n^61u)^(n>>16); n*=9u; n^=n>>4; n*=0x27d4eb2du; n^=n>>15; return float(n>>8)*5.9604645e-8; }
void main(){ int id=gl_VertexID/6, c=gl_VertexID%6; uint n=uint(id)*7u; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); float L=gLook.y, life=5.+4.*hash(n+4u), age=fract(gLook.x/life+hash(n+5u)); uint again=uint(floor(gLook.x/life+hash(n+5u)))*131u;
  float a=hash(n+again)*6.2832, z=pow(hash(n+1u+again),.8)*1.02, r=hash(n+2u+again); bool bell=gLook.z>1.5; float wide=bell?(z<.18?.17:.10):gLook.z>.5?.034*(1.-.6*z)+.012:.10*(1.-.75*z)+.010;
  float back=age*life*.012; vec3 p=vec3(sin(a),cos(a),0.)*L*wide*(1.02+.55*r*r+.35*age); p.z=(z+back)*L; mat3 m; vec3 at=bent(p,m); float t=length(at), size=max(.035+.05*hash(n+3u),lMisc.x*t*1.1); vec3 X=normalize(cross(at,lUp.xyz)), Y=normalize(cross(X,at));
  float on=smoothstep(0.,.06,age)*pow(1.-age,2.2); vQ=q; vFar=t; vC=gGlow.rgb*on*gBelly.w*(.35+.65*hash(n+6u))*pow(.05/size,1.2)*smoothstep(1.2,4.,t); gl_Position=onto(at+(X*q.x+Y*q.y)*size*1.6); if(on<.01) gl_Position=vec4(0.,0.,2.,1.); }
)";
    static constexpr const char* kSpark="in vec2 vQ; in vec3 vC; in float vFar; void main(){ float d=dot(vQ,vQ); if(d>1.) discard; o=vec4(seaOut(carried(vC,vFar)*exp(-d*4.)*(.35+.65*lAim.w)*(1.+gSkin.w)),1.); }\n";
};

}  // namespace genesis::world

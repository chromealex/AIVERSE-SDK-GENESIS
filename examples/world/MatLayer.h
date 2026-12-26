#pragma once
// A layer of the world viewer: the living cover of the ground round a settlement (src/Mat.h, docs/mat.md). One map of it lies over whatever ground is there by its depth, as the roads of a town do (Abodes.h),
// but it has a thickness of its own: near the eye the ray goes down through it step by step, so its veins stand out, hide what is behind them and end where the cover ends.
//   auto l=std::make_unique<MatLayer>(sun, air, height, lean);  l->set(body, radius, up, sod);      Sod of Township.h; without a map nothing is drawn
#include "Air.h"
#include "Layer.h"
#include "Shade.h"
#include "Township.h"
#include "Volume.h"
#include "engine/render/Shaders.h"
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class MatLayer final : public Layer {
public:
    using Height=std::function<double(int body, Vec direction)>;      // of the ground over the radius, m; NaN while nobody knows
    static constexpr double kSeen=30000;                              // metres from the eye past which it is not drawn
    static constexpr double kFar=.5;                                  // metres of a pixel from which folds, cords and bumps have faded out
    unsigned changes=0;
    MatLayer(std::function<void()> sun, std::function<const Air*(int)> air, Height height, bool lean) : sun_(std::move(sun)), air_(std::move(air)), height_(std::move(height)), lean_(lean) {}
    const char* name() const override { return "mat"; }
    int host() const override { return body_; }
    bool roams(int body) const override { return body==body_ && !sod_.map.empty(); }
    std::size_t bytes() const { return map_.valid() ? std::size_t(side_)*side_*16/3 : 0; }
    /// The map of the roads of the same town (Abodes::laid), on the same plane: nothing grows where they tread.
    std::function<bool(gfx::TextureHandle& map, double& half, int& side)> ways;
    void set(int body, double radius, Vec up, Sod s) {
        if (body<0 || s.map.size()!=std::size_t(mat::kSide)*mat::kSide*4) { if (body_>=0) ++changes; body_=-1; sod_={}; stale_=true; return; }
        body_=body; radius_=radius; up_=planet::normalize(up); x_=planet::normalize(planet::cross(std::fabs(up_.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},up_)); y_=planet::cross(up_,x_); sod_=std::move(s); stale_=true; ++changes;
    }
    /// How much of the ground it covers at a place, 0..1. d: unit, axes of the body.
    double covers(int body, Vec d) const {
        if (body!=body_) return 0; const double u=planet::dot(d,up_); if (u<.5) return 0; const auto* p=mat::Bed::at(sod_.map,sod_.half,planet::dot(d,x_)*radius_/u,planet::dot(d,y_)*radius_/u); return p ? p[0]/255. : 0;
    }
    bool init(gfx::Device& dev) override {
        const std::string l=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(5)+kShadowGlsl+kBlock+kLensGlsl+(lean_ ? "#define STEPS 3\n#define HALVES 1\n#define THICK 3.\n#define FINE foot<.01\n#define BUMPS .012\n" : "#define STEPS 6\n#define HALVES 2\n#define THICK 1.2\n#define FINE true\n#define BUMPS 1.\n");
        const auto make=[&](Program& p, const char* name, const char* first) { return p.init(dev,name,{std::string(first)+l+kLay,8,3,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,true,false,false,true}); };
        return make(lay_,"living cover","") && make(afar_,"living cover, afar","#define AFAR\n#define SHADE_HARD\n");
    }
    bool suns(gfx::Device& dev) override { dev.waitIdle(); lay_.shutdown(dev); afar_.shutdown(dev); return init(dev); }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (stale_) { stale_=false; asked_=0; box_[0]=0; if (map_.valid()) dev.destroyTexture(map_); map_={}; if (body_>=0) { gfx::TextureDesc d; std::vector<std::uint8_t> few; side_=mat::kSide; if (lean_) { side_=mat::kSide/2; few.resize(std::size_t(side_)*side_*4); for (std::size_t j=0;j<std::size_t(side_);++j) for (std::size_t i=0;i<std::size_t(side_);++i) for (std::size_t c=0;c<4;++c) { const auto* p=sod_.map.data()+(2*j*mat::kSide+2*i)*4+c; int q=(p[0]+p[4]+p[mat::kSide*4]+p[mat::kSide*4+4]+2)/4; if (c==2) q=std::max({p[0],p[4],p[mat::kSide*4],p[mat::kSide*4+4]}); if (c==1) q=128+(q-128)/2; few[(j*std::size_t(side_)+i)*4+c]=std::uint8_t(q); } }      // a texel is twice as wide there, and the way to a vein is told in texels
            d.width=d.height=side_; d.mipmaps=true; d.data=lean_ ? few.data() : sod_.map.data(); d.label="living cover, map"; map_=dev.createTexture(d); } }
        shown_=f.body==body_ && map_.valid() && planet::length(f.eye-up_*radius_)<kSeen+sod_.half;
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || !f.groundDepth.valid()) return; const Air* a=air_(body_); if (!a || !a->sheets) return;
        Block u{}; const Lens l=Lens::of(f); const auto turned=[&](float* o, Vec v, double w) { const auto k=f.toSceneAxis(v); o[0]=k.x; o[1]=k.y; o[2]=k.z; o[3]=float(w); }; std::copy(l.wide,l.wide+4,u.lens); std::copy(l.clip,l.clip+4,u.clip); turned(u.x,l.x,0); turned(u.y,l.y,0); turned(u.z,l.z,0);
        const Vec e=f.eye-up_*radius_; turned(u.right,x_,planet::dot(e,x_)); turned(u.ahead,y_,planet::dot(e,y_)); turned(u.up,up_,planet::dot(f.eye,up_)); u.town[0]=float(sod_.half); u.town[1]=float(2*std::tan(f.camera.fovY*.5)/f.height); u.town[2]=float(sod_.deepM); u.town[3]=float(sod_.veinM);
        for (std::size_t i=0;i<3;++i) u.tint[i]=sod_.tint[i]; u.tint[3]=float(2*sod_.half/side_); gfx::TextureHandle roads=map_; double half=0; int side=1; if (ways && ways(roads,half,side)) { u.roads[0]=float(half); u.roads[1]=float(2*half/side); } else roads=map_; u.more[0]=float(std::fmod(f.seconds,3600.)); u.more[1]=float(sod_.quick); u.more[2]=float(std::clamp(planet::length(f.eye)-radius_-sod_.tideM,-1e6,1e6)); u.more[3]=float(.5/radius_);
        const gfx::Rect r=within(f,l,e); if (r.w<=0 || r.h<=0) return;      // the rest of the picture is not asked at all
        const int row=nearer(f,l,e,r,u.town[1]);      // over it a pixel is so wide that folds and cords have faded out: they are not even asked for there, the same picture by a shorter program
        for (const bool far:{true,false}) { const gfx::Rect part=far ? gfx::Rect{r.x,r.y,r.w,row-r.y} : gfx::Rect{r.x,row,r.w,r.y+r.h-row}; if (part.h<=0) continue; dev.setScissor(part); (far ? afar_ : lay_).use(dev); sun_();
            dev.setTexture(1,f.groundDepth); dev.setTexture(2,f.groundSheet); dev.setTexture(3,map_); dev.setTexture(4,roads); a->bind(dev,5); dev.setUniforms(0,&u,sizeof u); dev.draw(3); }
        dev.setScissor({});
    }
private:
    /// The box it lies in, over the plane of its map: how far it reaches, and how high and low the ground is there. Asked again now and then, since the ground grows finer; empty while some of it is not known.
    void bound() {
        double far=0; for (std::size_t j=0;j<std::size_t(mat::kSide);++j) for (std::size_t i=0;i<std::size_t(mat::kSide);++i) if (sod_.map[(j*mat::kSide+i)*4]) far=std::max({far,std::fabs(double(i)+.5-mat::kSide*.5),std::fabs(double(j)+.5-mat::kSide*.5)});
        const double r=std::min(sod_.half,far*2*sod_.half/mat::kSide+4*2*sod_.half/side_+2); constexpr int N=9; double z[N*N], lo=1e30, hi=-1e30, step=0; box_[0]=0;
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) { const double x=r*(2.*i/(N-1)-1), y=r*(2.*j/(N-1)-1); const Vec d=planet::normalize(up_*radius_+x_*x+y_*y); const double h=height_(body_,d); if (!std::isfinite(h)) return; const double at=planet::dot(d,up_)*(radius_+h)-radius_; z[j*N+i]=at; lo=std::min(lo,at); hi=std::max(hi,at); if (i) step=std::max(step,std::fabs(at-z[j*N+i-1])); if (j) step=std::max(step,std::fabs(at-z[(j-1)*N+i])); }
        box_[0]=r; box_[1]=lo-step*.5-3; box_[2]=hi+step*.5+3+sod_.deepM*2+sod_.veinM*2;      // between two places asked it may stand half a step higher
    }
    /// The first row of r, from the top, from which on a pixel of the ground may be narrower than kFar. Nothing of it stands over the top of the box, so the way down to that is the shortest there is. pixel: at a metre.
    int nearer(const Frame& f, const Lens& l, const Vec& e, const gfx::Rect& r, double pixel) const {
        const double over=planet::dot(e,up_)-box_[2]; if (!(box_[0]>0) || over<=0) return r.y; constexpr int N=32; int row=r.y;
        for (int i=0;i<=N;++i) { const int at=r.y+r.h*i/N; for (int k=0;k<5;++k) { const Vec d=l.x*((2*(r.x+r.w*k/4.)/f.width-1-l.wide[2])*l.wide[0])+l.y*((1-2.*at/f.height-l.wide[3])*l.wide[1])-l.z; const double long_=planet::length(d), c=-planet::dot(d,up_)/long_; if (c>0 && over/c*pixel/std::sqrt(c)<kFar) return row; } row=at; }
        return r.y+r.h;
    }
    /// Pixels of the picture that box can touch, from the top; the whole picture while the box is not known. e: the eye from the middle of the map at the height of the radius.
    gfx::Rect within(const Frame& f, const Lens& l, const Vec& e) {
        if (asked_--<=0) { bound(); asked_=box_[0]>0 ? 120 : 20; } const gfx::Rect all{0,0,f.width,f.height}; if (!(box_[0]>0)) return all;
        Vec c[8]; double k[8]; for (int i=0;i<8;++i) { const Vec p=x_*(i&1 ? box_[0] : -box_[0])+y_*(i&2 ? box_[0] : -box_[0])+up_*(i&4 ? box_[2] : box_[1])-e; c[i]={planet::dot(p,l.x),planet::dot(p,l.y),-planet::dot(p,l.z)}; k[i]=c[i].z; }
        constexpr double kNear=.05; double x0=1, x1=-1, y0=1, y1=-1; const auto see=[&](const Vec& p) { const double x=p.x/p.z/l.wide[0]+l.wide[2], y=p.y/p.z/l.wide[1]+l.wide[3]; x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); };
        for (int i=0;i<8;++i) { if (k[i]>=kNear) see(c[i]); for (int b=1;b<8;b<<=1) if (const int j=i|b; j!=i && (k[i]<kNear)!=(k[j]<kNear)) { Vec p=c[i]+(c[j]-c[i])*((kNear-k[i])/(k[j]-k[i])); p.z=kNear; see(p); } }
        const auto px=[](double v, int n) { return std::clamp((v*.5+.5)*n,0.,double(n)); }; const int left=int(px(x0,f.width)), right=int(std::ceil(px(x1,f.width))), top=int(px(-y1,f.height)), bottom=int(std::ceil(px(-y0,f.height)));
        return {left,top,right-left,bottom-top};
    }

    struct Block { float lens[4], x[4], y[4], z[4], clip[4], right[4], ahead[4], up[4], town[4], tint[4], more[4], roads[4]; };
    std::function<void()> sun_; std::function<const Air*(int)> air_; Height height_; bool lean_=false, stale_=false, shown_=false; int body_=-1, side_=mat::kSide; double radius_=1; Vec up_{0,1,0}, x_{1,0,0}, y_{0,0,1}; Sod sod_; double box_[3]{}; int asked_=0; gfx::TextureHandle map_{}; Program lay_, afar_;

    // uTown: half of the side of the map, a pixel at a metre, how thick 255 is, how thick a vein of 255; uTint.w: metres of a texel; uMore: seconds, how fast it lives, metres of the eye over the water beside it, half of one over the radius; uRoads: half of the side of the map of the roads, 0: none, metres of a texel of it.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uRight,uAhead,uTop,uTown,uTint,uMore,uRoads; };\nin vec2 vUv; layout(location=0) out vec4 o;\nuniform highp sampler2D tex1,tex2,tex3,tex4;\n";
    static constexpr const char* kLay=R"(
float back(ivec2 i){ return 1.-texelFetch(tex1,clamp(i,ivec2(0),textureSize(tex1,0)-1),0).r; }
float metres(ivec2 i,out vec3 p){ vec2 z=vec2(textureSize(tex1,0)); vec3 d=lensRay((vec2(i)+.5)/z); float t=lensFar(back(i),lensAlong(d)); p=d*t; return t; }
float meets(vec3 d,out vec3 n,out float near){ vec2 z=vec2(textureSize(tex1,0)), g=vUv*z-.5, f=fract(g); ivec2 b=ivec2(floor(g)); vec3 p0,p1,p2,p3; vec4 t=vec4(metres(b,p0),metres(b+ivec2(1,0),p1),metres(b+ivec2(0,1),p2),metres(b+ivec2(1,1),p3));
  float far=max(max(t.x,t.y),max(t.z,t.w)); near=min(min(t.x,t.y),min(t.z,t.w)); n=normalize(cross(p1-p0,p2-p0)); if(dot(n,d)>0.) n=-n; vec4 k=1./t; if(far>1e29||far>near*1.12+1.){ n=uTop.xyz; return near; } return 1./mix(mix(k.x,k.y,f.x),mix(k.z,k.w,f.x),f.y); }
float fade(float size,float foot){ return smoothstep(.45,.12,foot/size); }
float roll(vec2 i){ vec3 q=fract(mod(i,289.).xyx*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float soft(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(roll(i),roll(i+vec2(1,0)),f.x),mix(roll(i+vec2(0,1)),roll(i+vec2(1,1)),f.x),f.y); }
float rough3(vec2 p){ return soft(p)*.55+soft(p*2.13+7.)*.28+soft(p*4.7+3.)*.17; }
// Round cords that meet in a net, wide: of the size of a mesh; 1 on top of one.
float net(vec2 p,float wide){ vec2 i=floor(p), f=p-i; float a=9., b=9.; for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ vec2 g=vec2(float(x),float(y)), q=g+.5+.42*(vec2(roll(i+g),roll(i+g+57.))*2.-1.)-f; float d=dot(q,q); if(d<a){ b=a; a=d; } else b=min(b,d); } float q=min((sqrt(b)-sqrt(a))/wide,1.); return sqrt(1.-q*q); }
// Soft folds that run into each other, as of a wet skin that has outgrown its place.
float fold(vec2 p){ float a=2.*soft(p)-1., b=2.*soft(p*1.9+13.)-1.; a=1.04-sqrt(a*a+.012); b=1.04-sqrt(b*b+.03); return a*a*.65+b*b*.35; }
#ifdef AFAR
#define NEAR(a,b) b
#else
#define NEAR(a,b) (foot<1.?a:b)
#endif
vec4 mapAt(vec2 w,float lod){ return textureLod(tex3,w/uTown.x*.5+.5,lod); }
bool gFine=true;      // false on the way down through it: no lace, no small folds, which it would not see
float gDry=1.;      // 0 in the splash of the water, 1 above it
// Metres of the cover over the ground at a place; v: how much of that is a vein, 0..1; m: what the map says there.
// fed: how near it lies to a vein that carries much, 0..1: there it is fatter and darker.
float thick(vec2 w,float foot,float lod,out float v,out float fed,out vec4 m){
  vec2 bend=vec2(0.);
#ifndef AFAR
  if(foot<1.) bend=vec2(soft(w*.9)-.5,soft(w*.9+31.)-.5)*.5; if(gFine&&foot<.5) bend+=vec2(soft(w*3.1+9.)-.5,soft(w*3.1+77.)-.5)*.14;
#endif
  m=mapAt(w+bend,lod); float body=m.r*smoothstep(.0,.5,gDry-.35*NEAR(soft(w*.7+3.),.5)), r=m.b*uTown.w, in_=(m.g*255.-128.)/32.*uTint.w, off=max(r-in_,0.); fed=clamp(m.b*1.6,0.,1.)*exp(-off/(1.5+r*7.));
  // Feet and wheels keep the ways bare; the cover leans over their edge a little.
  if(uRoads.x>0.&&max(abs(w.x),abs(w.y))<uRoads.x*.98){ vec4 q=textureLod(tex4,w/uRoads.x*.5+.5,log2(max(foot/uRoads.y,1.))); float in_=(q.r*255.-128.)/8.*uRoads.y, worn=NEAR((soft(w*1.3+5.)-.4)*.55+(soft(w*4.1)-.5)*.2,0.); body*=smoothstep(.10+foot,-.45-foot,in_+worn)*(1.-.75*smoothstep(.55,.95,q.g)); }
  float rag=body;
#ifndef AFAR
  if(body<.55&&foot<.27) rag-=.22*(rough3(w*1.7)-.35)*smoothstep(.55,.05,body)*fade(.6,foot);
#endif
  float film=uTown.z*smoothstep(0.,.34,rag)*(.30+.70*body);      // it ends in lobes, thick down to the edge, as a drop does
  film*=1.+.7*fed; float cords=0., lace=0.;
#ifndef AFAR
  if(foot<.8) film*=1.+.65*(fold(w*.55+bend)-.35)*fade(1.3,foot); if(foot<.31){ float grown=smoothstep(.36,.58,soft(w*.21+40.)); if(grown>.02) cords=net(w*.55+bend*1.3,.03+.11*grown)*min(grown*2.,1.)*fade(.7,foot); }
  if(gFine){ if(foot<.18) film*=1.+.30*(fold(w*2.6+bend*3.)-.35)*fade(.4,foot); if(foot<.022) lace=net(w*2.4+bend*4.,.12)*fade(.05,foot); }
#endif
  film+=min(film,.12)*(.55*cords*fade(.3,foot)+.10*lace); fed=max(fed,.12*lace);
  float h=film, alive=smoothstep(.02,.10,body); v=.75*cords*alive; if(r>.004&&foot<r*6.){ float q=off/r, hump=q<1.?sqrt(max(1.-q*q,0.)):0.; hump=max(hump*1.25,.55*exp(-max(q-.75,0.)*2.2)); float knots=NEAR(1.+.22*(soft(w*1.9/max(r*6.,.2))-.5),1.); v=max(v,smoothstep(1.35,.55,q)*alive); h+=r*1.15*hump*knots*alive*fade(r*8.,foot); } return h; }
void main(){
#ifdef AFAR
  vec3 n, P; float t=metres(ivec2(vUv*vec2(textureSize(tex1,0))),P), near=t; if(t>1e29) discard; vec3 d=P/t; vec2 w=vec2(dot(P,uRight.xyz)+uRight.w,dot(P,uAhead.xyz)+uAhead.w), e=w/uTown.x; n=cross(dFdx(P),dFdy(P)); if(max(abs(e.x),abs(e.y))>.985||dot(P,uTop.xyz)+uTop.w<0.) discard;      // one look at the depth: how the ground leans is told by the pixels beside it
  n=dot(n,n)>0.?normalize(n):uTop.xyz; if(dot(n,d)>0.) n=-n; if(dot(n,uTop.xyz)<.3) n=uTop.xyz; float cosv=max(-dot(n,d),.03), foot=max(t*uTown.y/pow(cosv,.75),1.), lod=log2(max(foot/uTint.w,1.)); vec4 m=mapAt(w,lod); if(m.r<.004) discard; vec4 sheet=texture(tex2,vUv); if(sheet.a<-.05) discard;
#else
  vec3 d=lensRay(vUv), n, P; { float t0=metres(ivec2(vUv*vec2(textureSize(tex1,0))),P); if(t0>1e29) discard; vec2 w0=vec2(dot(P,uRight.xyz)+uRight.w,dot(P,uAhead.xyz)+uAhead.w); float side=uTown.x*.985+t0*uTown.y*8.; if(max(abs(w0.x),abs(w0.y))>side||mapAt(w0,max(4.,log2(max(t0*uTown.y*8./uTint.w,1.)))).r<.002) discard; }      // most of a picture has none: one look at a coarse map says so
  float near, t=meets(d,n,near); if(t>1e29) discard; P=d*t; vec2 w=vec2(dot(P,uRight.xyz)+uRight.w,dot(P,uAhead.xyz)+uAhead.w), e=w/uTown.x; if(max(abs(e.x),abs(e.y))>.985||dot(P,uTop.xyz)+uTop.w<0.) discard;
  vec4 sheet=texture(tex2,vUv); if(sheet.a<-.05) discard; float cosv=max(-dot(n,d),.03), foot=t*uTown.y/pow(cosv,.75), lod=log2(max(foot/uTint.w,1.)); vec4 m=mapAt(w,lod); float most=uTown.z*1.6+uTown.w*1.7; if(m.r<.004&&mapAt(w,lod+2.).r<.004) discard;
#endif
  gDry=clamp((uMore.z+dot(P,normalize(aEye.xyz))+dot(P,P)*uMore.w-.35)*.8,0.,2.); if(gDry<=0.) discard;
  vec3 land=clamp(sheet.rgb,0.,.8), up=normalize(P+aEye.xyz); vec3 X=uRight.xyz, Y=uAhead.xyz; float v=0., h=0., fed=0.;
  // Down through the cover from its highest top: the ground under it is flat as far as a step goes.
#ifndef AFAR
  most=uTown.z*1.9*min(m.r+.1,1.)+uTown.w*1.5*mapAt(w,max(lod,1.5)).b;
  float slab=most/max(cosv,.06), way=min(slab,t*.5); if(most>foot*THICK&&t<120.){ gFine=false; vec2 dir=vec2(dot(d,X),dot(d,Y)); float hi=0., lo=0., was=0.; bool hit=false; for(int i=0;i<STEPS;i++){ float k=float(i)/float(STEPS), s=way*(1.-k); float over=s*cosv; h=thick(w-dir*s,foot,lod,v,fed,m); if(h>=over){ lo=s; hi=i==0?s:way*(1.-(float(i)-1.)/float(STEPS)); hit=true; break; } }
    if(!hit){ lo=0.; hi=way/float(STEPS); } for(int i=0;i<HALVES;i++){ float s=.5*(lo+hi); h=thick(w-dir*s,foot,lod,v,fed,m); if(h>=s*cosv) lo=s; else hi=s; } float s=lo; w-=dir*s; t-=s; near-=s; P=d*t; }
#endif
  gFine=FINE; h=thick(w,foot,lod,v,fed,m); if(h<.0012) discard; float A=smoothstep(.0012,.0012+max(.004,foot*.02),h)*smoothstep(.985,.95,max(abs(e.x),abs(e.y)));
  float q=max(foot*.9,.006), v1,v2,f1; vec4 m1,m2; float hx=h, hy=h;
  vec2 g=vec2(0.);
#ifndef AFAR
  // Its bumps: under the feet asked for twice more, farther off told by the pixels beside it.
  vec2 wx=dFdx(w), wy=dFdy(w), dh=vec2(dFdx(h),dFdy(h)); float turn=wx.x*wy.y-wx.y*wy.x; if(abs(turn)>1e-9) g=vec2(dh.x*wy.y-dh.y*wx.y,dh.y*wx.x-dh.x*wy.x)/turn;
  if(foot<BUMPS){ hx=thick(w+vec2(q,0.),foot,lod,v1,f1,m1); hy=thick(w+vec2(0.,q),foot,lod,v2,f1,m2); g=vec2(hx-h,hy-h)/q; }
#endif
  g=clamp(g,-1.6,1.6); vec3 N=normalize(n-X*g.x-Y*g.y);
  // Fine pores and threads under the lens.
  float wet=clamp(m.a,0.,1.), dead=1.-smoothstep(.06,.24,m.a), a=NEAR(mix(.5,rough3(w*.35+11.),fade(2.2,foot)),.5), b=NEAR((foot<.5?rough3(w*2.9):.5),.5), c1=NEAR((foot<.03?soft(w*37.):.5),.5);
#ifndef AFAR
  if(foot<.02){ float k=fade(.028,foot), p0=soft(w*36.), px=soft((w+vec2(.004,0.))*36.), py=soft((w+vec2(0.,.004))*36.); N=normalize(N-(X*(px-p0)+Y*(py-p0))*.9*k*(.4+.6*dead)); }
#endif
  vec3 tint=uTint.rgb, pale=mix(vec3(dot(tint,vec3(.33))),vec3(.42,.33,.22),.62), c=tint*(.55+.55*a+.35*b); c=mix(c,tint*vec3(.62,.50,.52),smoothstep(.45,.75,NEAR(rough3(w*.12+5.),soft(w*.12+5.)*.55+.225))*.6); c*=NEAR((foot<.8?mix(1.,.72+.5*fold(w*.55+vec2(soft(w*.9),soft(w*.9+31.))*.5),fade(1.3,foot)):1.),1.); c*=mix(1.,.82+.36*c1,fade(.03,foot));
  // The young rim is pale, what has dried is a grey crust; veins shine through, darker in the middle.
  c*=1.-.55*fed; float rim=smoothstep(.20,.05,m.r)*(1.-dead); c=mix(c,pale*(.75+.4*b),rim*.55); c=mix(c,mix(land,vec3(.34,.30,.25),.55)*(.7+.5*b),dead*.85); c=mix(c,mix(tint*1.35+vec3(.05,.012,.01),vec3(.13,.040,.050),.5)*(.7+.5*b),v*.72);
#ifndef AFAR
  float beat=.5+.5*sin(uMore.x*1.1*uMore.y-m.b*9.+a*17.); c*=1.+.10*v*beat*fade(.5,foot);
#endif
  float mu=dot(up,aTo.xyz); vec3 sun=airSun(max(length(P+aEye.xyz),aSize.x),mu)*.31830989, sky=airSky(mu)*.31830989, L, T; if(!airy()) sun=aSun.rgb*.31830989; c=snowed(c,n,up,1.);
  float raw=dot(N,aTo.xyz), nl=max(raw,0.), low=clamp(h/max(uTown.z,.01),0.,1.4), shade=raw>-.3?sunShade(P/uClip.w,n):0.; float open_=mix(1.,.55+.45*low,fade(.8,foot));
  // Light goes in and comes out again beside where it fell; its wet skin throws back the sun and the sky.
  vec3 V=-d, H=normalize(V+aTo.xyz); float sink=max((raw+.35)/1.35,0.)*(1.-dead); vec3 lit=c*(sun*shade*smoothstep(-.02,.04,mu)*(nl*.78+sink*sink*.34*vec3(1.25,.85,.75))+sky*(.5+.5*dot(N,up))*open_);
  float slick=wet*(1.-dead)*smoothstep(.004,.02,h)*(.45+.55*smoothstep(.35,.60,NEAR(rough3(w*.9+21.),.5)+.25*v)), sharp=mix(28.,190.,slick*fade(.25,foot)), F=.025+.975*pow(1.-max(dot(N,V),0.),5.), far_=smoothstep(1.2,.05,foot);
  lit+=sun*3.14159*shade*slick*(sharp+2.)/25.*pow(max(dot(N,H),0.),sharp)*(.025+.975*pow(1.-max(dot(H,V),0.),5.))*nl*mix(.35,1.,far_)*2.; vec3 R=reflect(d,N); lit+=sky*3.14159*slick*F*(.35+.65*max(dot(R,up),0.))*mix(.35,.8,far_);
  if(aTorch.x>0.) lit+=c*torchLight(P,N)*.31830989;
  if(t<4000.&&aCave.x<=0.&&airy()){ airWalk(aEye.xyz,d,aTo.xyz,max(hit(aEye.xyz,d,aSize.y).x,0.),t,1,L,T); L*=aOzone.w; airMist(d,t,L,T); }      // so short a way in one step
  else airThrough(d,t,L,T);
  o=vec4(rtsEncodeScene((lit*A)*T+L*A),A); gl_FragDepth=lensDepth(near*(1.-5e-3)-.012,lensAlong(d)); }
)";
};
} // namespace genesis::world

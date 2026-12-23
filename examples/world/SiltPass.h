#pragma once
// Draws the clouds of Silt.h: a march through a 3D texture at a part of the picture, lit by the day and by the lamp, with the shadows that
// fish, wrecks and the cloud itself throw into it, and the shadow it throws on the bed. A part of Undersea.h.
//
// The lattice is coarse; the curls come from the noise of Volume.h, taken where the matter was before it was carried off, so they
// go with it, stretch and wind up and never slide over it.
#include "Lamp.h"
#include "Silt.h"

namespace genesis::world {

class SiltPass {
public:
    /// light: head of a shader in the light under water, with lampOn() and the map of the lamp; slots: textures it takes before `free`; the slots free, free+1 and free+3 are for this one.
    bool init(gfx::Device& dev, const std::string& light, int free, bool phone) {
        phone_=phone; free_=free; if (phone) { box_.nx=box_.nz=48; box_.ny=18; box_.cell=.2f; }
        gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture3D; d.width=box_.nx; d.height=box_.ny; d.depth=box_.nz; d.format=gfx::PixelFormat::RGBA16F; d.label="silt"; grid_=dev.createTexture(d);
        const std::string head=light+"uniform highp sampler3D tex"+std::to_string(free+1)+",tex"+std::to_string(free+3)+";\n#define GRID tex"+std::to_string(free+1)+"\n#define FLUFF tex"+std::to_string(free+3)+(phone ? "\n#define STEPS 14.\n#define SELF 2\n#define LOOKS 10\n" : "\n#define STEPS 40.\n#define SELF 4\n#define LOOKS 20\n")+kBlock;
        Program::Desc show{std::string(kPlaceGlsl)+kLook+kLensGlsl+VolumePass::kAtGlsl+kShow,2,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied}; show.depthTest=true;
        return grid_.valid() && noise_.init(dev,64) && march_.init(dev,"silt",{head+kMarch,free+4,6,{gfx::PixelFormat::RGBA16F,gfx::PixelFormat::RGBA16F}}) && show_.init(dev,"silt shown",show);
    }
    std::string error() const { return march_.error()+show_.error()+noise_.error(); }
    bool shown() const { return shown_; }

    /// Before the picture. glow: the sheet of the lamp's glow or a black one; bind() gives the textures and blocks of the shader's head.
    void prepare(gfx::Device& dev, const Frame& f, const Lens& lens, Silt& silt, double radius, const std::function<double(Vec)>& bed, gfx::TextureHandle glow, const std::function<void()>& bind, bool instant) {
        shown_=false; if (silt.empty()) { fresh_=true; return; }
        if (!noise_.ready() && !noise_.step(dev,instant ? 1<<20 : phone_ ? 8 : 12)) return;
        const auto [east,up,north]=silt.axes(); const Vec look=lens.z*-1, flat=look-up*planet::dot(look,up); const Silt::V eye=silt.in(f.eye);
        if (++count_%2==0 || fresh_ || instant) {        // thirty times a second is enough for the lattice
            const float c=box_.cell; const double ahead=box_.nx*c*.27; const Vec mid=f.eye+flat*ahead; const Silt::V m=silt.in(mid);
            const Vec d=planet::normalize(mid), here=planet::normalize(f.eye); const double low=std::min({bed(d)-planet::length(mid)+radius,bed(here)-planet::length(f.eye)+radius});
            const auto snap=[&](double v) { return float(std::floor(v/c)*c); }; const double floor=std::max(double(m.y)+low-.3,double(eye.y)-box_.ny*c*.6);
            box_.corner={snap(m.x-box_.nx*c*.5),snap(floor),snap(m.z-box_.nz*c*.5)};
            const auto k=silt.pack(box_,cells_); mix_=k; fresh_=false; if (k[2]<=0) { seen_=false; return; }
            gfx::TextureUploadDesc u; u.width=box_.nx; u.height=box_.ny; u.depth=box_.nz; u.rowPitchBytes=box_.nx*8; u.slicePitchBytes=u.rowPitchBytes*box_.ny; u.data=cells_.data(); seen_=dev.updateTextureRegion(grid_,u);
        }
        if (!seen_) return;
        Block b; const float c=box_.cell; b.at={box_.corner.x-eye.x,box_.corner.y-eye.y,box_.corner.z-eye.z,1/c}; b.x=pack(east,1./box_.nx); b.y=pack(up,1./box_.ny); b.z=pack(north,1./box_.nz);
        const float mud=mix_[0], rust=mix_[1], sand=1-mud-rust; b.colour={.62f*sand+.40f*mud+.50f*rust,.54f*sand+.35f*mud+.32f*rust,.41f*sand+.29f*mud+.20f*rust,1};
        const double turn=1.35; b.drift={float(eye.x-std::floor(eye.x/turn)*turn),float(eye.y-std::floor(eye.y/turn)*turn),float(eye.z-std::floor(eye.z/turn)*turn),float(1/turn)};
        const int k=phone_ ? 3 : 2, w=std::max(f.width/k,8), h=std::max(f.height/k,8);
        if (w!=w_ || h!=h_) { drop(dev,color_); drop(dev,far_); color_=target(dev,w_=w,h_=h,gfx::PixelFormat::RGBA16F,false,"silt light"); gfx::TextureDesc d; d.width=w; d.height=h; d.format=gfx::PixelFormat::RGBA16F; d.filter=gfx::Filter::Nearest; d.renderTarget=true; d.label="silt distance"; far_=dev.createTexture(d); }
        if (!openTargets(dev,{color_,far_},true,false)) return;
        march_.use(dev); bind(); dev.setTexture(free_,glow); dev.setTexture(free_+1,grid_); dev.setTexture(free_+3,noise_.body()); dev.setUniforms(5,&b,sizeof b); dev.draw(3); dev.endPass();
        std::copy(lens.wide,lens.wide+4,look_.lens); std::copy(lens.clip,lens.clip+4,look_.clip); look_.x=pack(lens.x); look_.y=pack(lens.y); look_.z=pack(lens.z); shown_=true;
    }
    /// In the picture, over the bed and whoever is behind the cloud. Leaves slots 0 and 1 and the block U0 changed.
    void draw(gfx::Device& dev) const { if (!shown_) return; show_.use(dev); dev.setTexture(0,color_); dev.setTexture(1,far_); dev.setUniforms(0,&look_,sizeof look_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { drop(dev,grid_); drop(dev,color_); drop(dev,far_); noise_.shutdown(dev); march_.shutdown(dev); show_.shutdown(dev); }

private:
    struct Block { float4 at, x, y, z, colour, drift; };
    struct Look { float lens[4]; float4 x, y, z; float clip[4]; } look_{};
    Silt::Box box_; Noise noise_; Program march_, show_; gfx::TextureHandle grid_, color_, far_; std::vector<std::uint16_t> cells_; std::array<float,3> mix_{};
    int free_=0, w_=0, h_=0; std::uint32_t count_=0; bool phone_=false, shown_=false, seen_=false, fresh_=true;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U5 { vec4 sAt,sX,sY,sZ,sColour,sDrift; };
// at: corner of the lattice from the eye along its axes, w: one over a cell; axes, w: one over their number of cells; colour of the matter; drift: the eye in a period of the noise, w: one over it
vec3 siltAxes(vec3 p){ return vec3(dot(p,sX.xyz),dot(p,sY.xyz),dot(p,sZ.xyz)); }
vec4 siltGrid(vec3 q){ vec3 u=(q-sAt.xyz)*sAt.w*vec3(sX.w,sY.w,sZ.w); if(any(lessThan(u,vec3(0.)))||any(greaterThan(u,vec3(1.)))) return vec4(0.); vec3 e=min(u,1.-u); return textureLod(GRID,u,0.)*smoothstep(0.,.06,min(e.x,e.z)); }
// Extinction per metre at a place along the axes of the lattice; foot: a pixel there.
float siltAt(vec3 q,float foot){ vec4 g=siltGrid(q); if(g.a<=.004) return 0.; vec3 n=(q+sDrift.xyz-g.rgb/g.a)*sDrift.w; float l=max(log2(foot*sDrift.w*64.),0.);
  float a=textureLod(FLUFF,n,l).r, b=textureLod(FLUFF,n*2.7+vec3(.3,.7,.1),l+1.43).r, e=textureLod(FLUFF,n*6.9+vec3(.6,.2,.8),l+2.79).r, c=a*.50+b*.32+e*.18, s=1.-exp(-g.a*.55), lo=.61-s*.30;      // billows with thin places between them; the thin edge of a cloud falls into wisps
  return min(g.a,1.5)*3.3*smoothstep(lo,lo+.26,c)*(.20+1.0*b+.6*e); }
float siltSoft(vec3 q){ return siltGrid(q).a*1.15; }
)";
    static constexpr const char* kMarch=R"(
layout(location=1) out vec4 oF; in vec2 vUv;
vec2 farPut(float t){ if(t<=0.) return vec2(-1000.,0.); float l=log2(clamp(t,1e-3,1e30)); return vec2(floor(l),fract(l)); }
// What the cloud itself takes away on the way to a light, up to `far` metres of it.
float siltShade(vec3 q,vec3 l,float far,float j){ float e=min(far,2.4), s=0.; for(int i=0;i<SELF;i++){ float a=(float(i)+j)/float(SELF); s+=siltSoft(q+l*(e*a*a+.03))*2.*(a+.06); } return s*e/float(SELF); }
void main(){ vec3 d=lensRay(vUv), D=siltAxes(d); float end=min(groundFar(vUv,d),1e4), T=1., wt=0., w=0.; o=vec4(0.,0.,0.,1.); oF=vec4(farPut(-1.),farPut(pow(min(end,13.),.4)));      // only to tell a near thing from what is behind it: along a flat bed neighbours must count
  vec3 lo=sAt.xyz, hi=lo+1./(sAt.w*vec3(sX.w,sY.w,sZ.w)), i=1./(D+step(abs(D),vec3(1e-6))*1e-6), a=(lo)*i, b=(hi)*i, mn=min(a,b), mx=max(a,b); float t0=max(max(mn.x,mn.y),max(mn.z,.06)), t1=min(min(mx.x,mx.y),min(mx.z,end));
  ivec2 cell=ivec2(gl_FragCoord.xy)%3; float j=(float((cell.x+cell.y)*2%3)*3.+float((1+cell.x*2+cell.y)%3)+.5)/9., j2=fract(j*7.31+.37), dark=lAim.w; vec3 S=vec3(0.), L=vec3(0.), up=uUp.xyz, sun=sunUnder(up), sunQ=siltAxes(sun);
  // Nine parts of a step in nine neighbours, a magic square: the picture takes the mean of just such a square, and no pattern is left.
  // First where on the way there is anything at all: the steps go there and not into clear water.
  if(t1>t0){ float e=(t1-t0)/float(LOOKS), f0=1e9, f1=-1.; for(int n=0;n<LOOKS;n++){ float t=t0+(float(n)+j2)*e; if(siltGrid(D*t).a>.004){ f0=min(f0,t-e); f1=max(f1,t+e); } } t0=max(t0,f0); t1=min(t1,f1); }
  if(t1>t0){ float len=t1-t0, was=0.; for(float n=0.;n<STEPS;n++){ float k0=n/STEPS, k1=(n+1.)/STEPS, k=(n+j)/STEPS, t=t0+len*mix(k,k*k,.55), dt=len*(mix(k1,k1*k1,.55)-mix(k0,k0*k0,.55)); vec3 p=d*t, q=D*t; float m=siltAt(q,max(t*uB.w*2.,dt*.22))*smoothstep(.06,.5,t); if(m<=0.) continue;
      float al=1.-exp(-m*dt); vec3 l, c=vec3(0.), lost=exp(-uLost.rgb*t);
      if(lLamp.w>0.){ vec3 I=lampOn(p,l); if(max(I.g,I.b)>1e-5){ float o1=siltShade(q,siltAxes(l),length(lLamp.xyz-p),j), f=dot(d,l); L+=T*al*sColour.rgb*I*lampSees(p)*(exp(-o1*1.5)*(.75+.35*f*f)+.20*exp(-o1*.35))*.19*lost; } }
      if(dark<.98){ float o2=siltShade(q,sunQ,3.,j), f=dot(d,sun); c=dayAt(p)*sColour.rgb*(exp(-o2*1.05)*(.6+.9*pow(max(f,0.),6.))+.46*exp(-o2*.3))*.40; S+=T*al*(c*lost); }
      S+=T*al*waterGlow(d,t,uKd.w,up,daylight(uA.w,uSun.w)); if(lLamp.w>0.) L+=T*al*textureLod(SKIN,vUv,0.).rgb*GLOWING*(t*t/(t*t+7.));      // the water before it shines as before
      wt+=T*al*t; w+=T*al; T*=1.-al; if(T<.01) break; } }
  // Its shadow on what is behind it.
  if(end<16.){ vec3 p=d*end, q=D*end; if(lLamp.w>0.){ vec3 l=lLamp.xyz-p; float r=length(l); T*=mix(1.,.12+.88*exp(-siltShade(q+siltAxes(l/r)*.05,siltAxes(l/r),r,j)),dark); } if(dark<.98) T*=mix(1.,.55+.45*exp(-siltShade(q,sunQ,3.,j)),(1.-dark)*smoothstep(60.,5.,uKd.w)); }
  if(any(isnan(S+L))) { o=vec4(0.,0.,0.,1.); return; } o=vec4(S*lGain.rgb+L*1.3/(1.+max(L.r*.6,L.g)*1.3),T); if(w>0.||T<.999) oF.xy=farPut(max(min(w>0.?wt/w:1e9,end*.86),.06)); }      // before the bed by more than the bed runs away in the pixels next to this one
)";
    static constexpr const char* kLook=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; }; in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler2D tex0,tex1;
)";
    static constexpr const char* kShow=R"(
void main(){ vec3 d=lensRay(vUv); vec2 z=vec2(textureSize(tex0,0)); float t, far=farGet(texelFetch(tex1,ivec2(vUv*z),0).zw); vec4 s=vec4(0.); float n=0., T=-1.;
  for(int y=-1;y<2;y++) for(int x=-1;x<2;x++){ vec4 q=volumeAt(tex0,tex1,vUv+vec2(float(x),float(y))/z,far,t); const float w=1.; s+=q*w; n+=w; T=max(T,t); } s/=n; if(s.a>.998) discard;
  gl_FragDepth=T>0.?lensDepth(T,lensAlong(d)):.9999; o=vec4(rtsEncodeScene(s.rgb),1.-s.a); }
)";
};
} // namespace genesis::world

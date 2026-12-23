#pragma once
// The beam of the searchlight in the air: fog and dust between the lamp and the ground, lit where the lamp is seen from, dark behind a stone
// or a crown. Nothing where there is no air. The spot on the ground is the work of every layer (torchLight() of Layer.h).
#include "Air.h"
#include "Shade.h"
#include "Volume.h"

namespace genesis::world {

class Beam {
public:
    static constexpr int kSlabs=5;          // along the ray, each hidden by what stands before it
    bool init(gfx::Device& dev, bool lean) {
        Program::Desc d; d.fragment=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kShadowGlsl+kPlaceGlsl+(lean ? "#define STEPS 2\n" : "#define STEPS 5\n")+kBlock+kLensGlsl+kFragment;
        d.textures=5; d.uniforms=3; d.blend=gfx::BlendMode::Premultiplied; d.depthTest=true; return draw_.init(dev,"searchlight beam",d);
    }
    const std::string& error() const { return draw_.error(); }
    /// Fog and dust near the ground scatter this share of the light in a metre. The haze of `air` is that of a clear day; over cold ground at
    /// night it lies some forty times thicker, as thick as air one sees ten kilometres through.
    static double thick(const CloudAir::Block& air, double altitude) { return std::min(double(air.lost.x)*40,4e-4)*std::exp(-std::max(altitude,0.)*.5/std::max(double(air.size.w),1.)); }

    /// Inside the main pass after everything else. f: with the camera of this pass.
    void draw(gfx::Device& dev, aiverse::render::Renderer3D& r, const Frame& f, const Air& air) {
        if (!f.torch.on() || !air.airy || !f.groundDepth.valid()) return;
        const auto& a=air.block; const double far=f.torch.reach, close=std::min(far/20.,1.), gas=std::min(double(a.ray.y)*std::exp(-std::max(f.altitude,0.)/std::max(double(a.size.z),1.)),.009/far)*close, fog=std::min(thick(a,f.altitude)+a.mist.x,.03/far)*close;      // from afar the beam must not hide its spot
        if ((gas+fog)*far<1e-4) return;
        Frame flat=f; flat.turn[0]={1,0,0}; flat.turn[1]={0,1,0}; flat.turn[2]={0,0,1};
        const Lens l=Lens::of(flat); Block b{pack(l.x),pack(l.y),pack(l.z),{l.wide[0],l.wide[1],l.wide[2],l.wide[3]},{l.clip[0],l.clip[1],l.clip[2],l.clip[3]},{},{float(gas/std::max(double(a.ray.y),1e-12)),f.torch.grey,float(kSlabs),0}};
        turn_=(turn_+1)%64; draw_.use(dev); bindSun(r); air.bind(dev,1); dev.setTexture(4,f.groundDepth);
        for (int i=0;i<kSlabs;++i) { b.how={float(fog),float(i)/kSlabs,1.f/kSlabs,float(turn_)*.618034f}; dev.setUniforms(0,&b,sizeof b); dev.draw(3); }
    }
    void shutdown(gfx::Device& dev) { draw_.shutdown(dev); }
private:
    struct Block { float4 x, y, z, wide, clip, how, gas; };
    Program draw_; int turn_=0;
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,uClip,uHow,uGas; };\n";
    static constexpr const char* kFragment=R"(
uniform highp sampler2D tex4; in vec2 vUv; layout(location=0) out vec4 o;
// The holder of a torch looks along its beam: the air glows in the spot and nowhere else, no pillar comes from the side. So the air is lit
// from the eye itself; the lamp a hand's breadth away only gives the shadows.
// uGas: share of the air itself, thick enough to be seen on Venus: it throws back more blue than red; share of light the ground gives back; pieces.
void main(){ vec3 d=lensRay(vUv), gas=aRay.rgb*uGas.x; float cone=torchCone(d), all=uHow.x+gas.g; if(cone<.004) discard;
  float along=lensAlong(d), end=min(lensFar(1.-textureLod(tex4,vUv,0.).r,along),aTorchAt.w*4.);
  // Even steps in an angle: most of them where the light is strong. The first third of the way is taken for paler than it is: nothing but fog
  // would be seen through it.
  float D=aTorchAt.w*.3, wide=atan(end/D)*uHow.z, from=atan(end/D)*uHow.y, t0=D*tan(from);
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uHow.w), sum=0.;
  for(int i=0;i<STEPS;i++){ float t=D*tan(from+wide*(float(i)+j)/float(STEPS)); sum+=torchShade(d*t/uClip.w,vec3(0.))*exp(-all*2.*t); }
  vec3 L=aTorch.rgb*((aLost.x>0.?aHaze.rgb/max(aHaze.r,max(aHaze.g,aHaze.b)):vec3(1.))*uHow.x+gas)*(cone*sum*wide/float(STEPS)*aTorchAt.w*aTorchAt.w/D*.14);
  // The picture holds roots of light, so roots must not be added: this piece gives what the root grows by, over the lit ground and the pieces behind it, each about as bright.
  vec3 under=aTorch.rgb*(uGas.y*.6*torchBeam(d*end)); float behind=uGas.z-1.-floor(uHow.y*uGas.z+.5);
  gl_FragDepth=lensDepth(max(t0,.01),along); o=vec4(rtsEncodeScene(under+L*(behind+1.))-rtsEncodeScene(under+L*behind),0.); }
)";
};

} // namespace genesis::world

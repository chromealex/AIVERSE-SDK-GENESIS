#pragma once
// Rising smoke, worked out by the engine: a record of SpectraFX's own gas solver (aiverse::spectra::volume::GasGrid) that shaders sample.
//
// SpectraFX draws its volumes with compute shaders, which WebGL 2 has not; its solver runs on the processor and so runs everywhere. A
// worker lets one jet of hot smoke rise through still water for a while and sends what it saw, frame by frame, with the end blended
// into the beginning. A jet looks alike at every height, only larger and slower, so the one record serves a mouth as wide as a finger
// and the cloud thirty metres above it: gasJet() takes the scale that fits a place and blends it with the next.
//
//   worker   growGas(out)                     about 200 steps of the solver; bytes for take()
//   layer    tape.take(dev, bytes, size);     then bind tape.texture() and put GasTape::glsl("NAME") into the shader
#include "Layer.h"
#include "engine/fx/SpectraVolumeGrid.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace genesis::world {
namespace gfx=aiverse::gfx;

struct GasRecord {
    static constexpr int kSide=48, kFrames=48, kAcross=8;               // cells of a side; moments; moments side by side in the texture
    static constexpr std::size_t kCells=std::size_t(kSide)*kSide*kSide;
    static constexpr int kTicks=2, kWarm=110, kBlend=12;                // steps between moments, before the first, moments that pass over into the start
    static constexpr float kMouth=1.7f, kFoot=2.5f;                     // cells: radius of the mouth and its height over the floor
};

/// What a worker sends: kFrames boxes of kSide^3 bytes, x fastest, y up.
inline void growGas(std::vector<std::uint8_t>& out) {
    namespace v=aiverse::spectra::volume;
    using R=GasRecord;
    constexpr float cell=.05f, half=cell*R::kSide*.5f;
    v::Config c;
    c.dimension=R::kSide; c.pressureIterations=10; c.origin={-half,0,-half}; c.cellSize=cell;
    c.buoyancy=9; c.smokeWeight=0; c.velocityDecay=.12f; c.smokeDecay=.7f; c.temperatureDecay=.35f; c.maxVelocity=12;
    v::GasGrid gas;
    out.clear();
    if (!gas.init(c)) return;
    const auto turn=[](int n) {                         // the mouth breathes and the jet swings: a few slow turns that never meet
        const float t=float(n)*v::kTick, a=t*13.f+1.6f*std::sin(t*7.1f), r=cell*(.75f+.55f*std::sin(t*11.7f)), push=1+.45f*std::sin(t*17.f+2*std::sin(t*5.f));
        std::vector<v::Source> s(3);
        s[0].position={r*std::cos(a),cell*R::kFoot,r*std::sin(a)}; s[0].radius=cell*R::kMouth; s[0].smoke=70; s[0].temperature=34; s[0].acceleration={45*std::cos(a*1.7f),100*push,45*std::sin(a*1.7f)};
        for (int k=1;k<3;++k) {                         // eddies the solver is too coarse to start by itself
            const float b=a*(k==1 ? -1.3f : .8f)+k*2.1f, y=cell*(8.f+7.f*k), q=cell*(2.2f+1.6f*k);
            s[std::size_t(k)].position={q*std::cos(b),y,q*std::sin(b)}; s[std::size_t(k)].radius=q*1.1f; s[std::size_t(k)].acceleration={-24*std::sin(b*2.3f),14*std::sin(b*3.1f),24*std::cos(b*1.9f)};
        }
        return s; };
    int n=0;
    const auto run=[&](int steps) { for (int k=0;k<steps;++k) { gas.setSources(turn(n++)); gas.step(); } };
    run(R::kWarm);
    std::vector<float> all(R::kCells*(R::kFrames+R::kBlend));
    for (int f=0;f<R::kFrames+R::kBlend;++f) { run(R::kTicks); const auto& q=gas.cells(); for (std::size_t i=0;i<R::kCells;++i) all[std::size_t(f)*R::kCells+i]=q[i].density; }
    out.resize(R::kCells*R::kFrames);
    for (int f=0;f<R::kFrames;++f) {
        const float w=f<R::kBlend ? 1-float(f+1)/(R::kBlend+1) : 0;
        for (std::size_t i=0;i<R::kCells;++i) {
            float d=all[std::size_t(f)*R::kCells+i]; if (w>0) d+=(all[std::size_t(f+R::kFrames)*R::kCells+i]-d)*w;
            out[std::size_t(f)*R::kCells+i]=std::uint8_t(std::clamp(std::sqrt(d/2.2f)*255.f+.5f,0.f,255.f));      // the root keeps the thin smoke
        }
    }
}

/// The record on the card.
class GasTape {
public:
    bool take(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) {
        using R=GasRecord; constexpr int S=R::kSide, A=R::kAcross, rows=R::kFrames/A;
        if (size!=R::kCells*R::kFrames) return false;
        std::vector<std::uint8_t> all(size);            // moments side by side: no card is asked for a long texture
        for (int f=0;f<R::kFrames;++f) for (int z=0;z<S;++z) for (int y=0;y<S;++y) std::copy_n(bytes+((std::size_t(f)*S+z)*S+y)*S,S,&all[((std::size_t(z)*rows*S+std::size_t(f/A*S+y))*A+std::size_t(f%A))*S]);
        gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture3D; d.width=S*A; d.height=S*rows; d.depth=S; d.format=gfx::PixelFormat::R8; d.data=all.data(); d.label="gas";
        shutdown(dev); map_=dev.createTexture(d); return map_.valid();
    }
    bool ready() const { return map_.valid(); }
    gfx::TextureHandle texture() const { return map_; }
    void shutdown(gfx::Device& dev) { if (map_.valid()) dev.destroyTexture(map_); map_={}; }

    /// float gasJet(vec2 side, float up, float r0, float v, float t, float luck): how much smoke, 1 inside the mouth. side and up: metres from
    /// the mouth; r0: its radius; v: speed there, m/s; t: seconds; luck: 0..1, no two jets alike. A jet is about gasWide(up,r0) wide.
    static std::string glsl(const std::string& sampler) {
        using R=GasRecord;
        return "#define GAS_MAP "+sampler+"\n#define GAS_S "+std::to_string(R::kSide)+".\n#define GAS_N "+std::to_string(R::kFrames)+"\n#define GAS_A "+std::to_string(R::kAcross)+"\n#define GAS_R "+std::to_string(R::kMouth)+"\n#define GAS_Y "+std::to_string(R::kFoot)+"\n"+kJet;
    }
private:
    gfx::TextureHandle map_;
    static constexpr const char* kJet=R"(
#define GAS_TALL 1.9
float gasWide(float up,float r0){ return r0+.17*max(up,0.); }
float gasMoment(vec3 q,int f){ f=int(mod(float(f),float(GAS_N))); vec3 a=vec3(q.xy+vec2(f%GAS_A,f/GAS_A)*GAS_S,q.z)/vec3(textureSize(GAS_MAP,0)); float d=textureLod(GAS_MAP,a,0.).r; return d*d*2.2; }
float gasAt(vec2 side,float y,float when,float turn){ float c=cos(turn), s=sin(turn); vec3 q=vec3(c*side.x-s*side.y,y,s*side.x+c*side.y)+vec3(GAS_S*.5,GAS_Y,GAS_S*.5); if(any(lessThan(q,vec3(.6)))||any(greaterThan(q,vec3(GAS_S-.6)))) return 0.;
  float f=floor(when); return mix(gasMoment(q,int(f)),gasMoment(q,int(f)+1),when-f)*smoothstep(1.,.8,length(side)/(4.+.75*y)); }
float gasJet(vec2 side,float up,float r0,float v,float t,float luck){ if(up<-r0) return 0.; float cell=r0/GAS_R, y=up/(cell*GAS_TALL), l=max(log2(max(y,.01)/10.),0.), f=floor(l), w=smoothstep(0.,1.,l-f), pace=v/(cell*GAS_TALL*2.), o=0.;
  for(int k=0;k<2;k++){ float g=k==0?1.-w:w; if(g<=0.) continue; float n=f+float(k), s=exp2(n); o+=g*pow(s,-1.2)*gasAt(side/(cell*s),y/s,mod(t*pace*pow(s,-1.33)+luck*997.+n*17.,float(GAS_N)),luck*40.+n*2.4); }
  return o; }
)";
};
} // namespace genesis::world

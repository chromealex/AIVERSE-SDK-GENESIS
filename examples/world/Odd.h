#pragma once
// Stars unlike the Sun in the common scene: what the key `odd` of a body (world.js, sun(); suns.json) says to the layers Supergiant.h, Dwarf.h,
// Pair.h and Star.h, and the light of a second star of a system while it is too small to show a disc. docs/odd-stars.md.
#include "Dwarf.h"
#include "Pair.h"
#include "Space.h"
#include "Star.h"
#include "Supergiant.h"
#include "engine/data/Json.h"

namespace genesis::world {

/// odd: {kind: "supergiant" | "dwarf", ...}; {spin, face, faceTurn}: Star.h; {mate, drop, pair: {...}, wide}: close pairs. Bodies are numbers of the same load().
struct Odd {
    static SupergiantSpec supergiant(const Body& b, const aiverse::Json& q) {
        SupergiantSpec s; s.radius=b.radius; s.kelvin=b.starK; s.mass=b.starG*b.radius*b.radius/1.32712440018e20; s.cells=int(q["cells"].toDouble(s.cells)); s.lump=q["lump"].toDouble(s.lump); s.mist=q["mist"].toDouble(s.mist);
        s.turnover=q["turnover"].toDouble(150)*86400; s.pulse=q["pulse"].toDouble(); s.period=q["period"].toDouble(1)*86400; std::copy_n(b.light,3,s.tint); s.seed=seed(b.id); return s;
    }
    static DwarfSpec dwarf(const Body& b, const aiverse::Json& q) {
        DwarfSpec s; s.radius=b.radius; s.kelvin=b.starK; s.gaps=q["gaps"].toDouble(s.gaps); s.belts=q["belts"].toDouble(s.belts); s.wind=q["wind"].toDouble(s.wind); s.ice=q["ice"].boolean(); s.seed=seed(b.id); return s;
    }
    static PairSpec pair(const Body& gains, const Body& gives, const aiverse::Json& q) {
        PairSpec s; s.radius=gains.radius; s.q=mass(gives)/mass(gains); s.disc=q["disc"].toDouble(); s.inner=q["inner"].toDouble(); s.high=q["high"].toDouble(s.high); s.hot=q["hot"].toDouble(s.hot); s.cool=q["cool"].toDouble(s.cool);
        s.spot=q["spot"].toDouble(s.spot); s.gas=q["gas"].toDouble(s.gas); s.wide=q["stream"].toDouble(s.wide); s.rich=q["rich"].toDouble(s.rich); s.seed=seed(gains.id); return s;
    }
    static double mass(const Body& b) { return b.starG*b.radius*b.radius; }     // times G, m3/s2
    static std::uint32_t seed(const std::string& id) { std::uint32_t h=7; for (char c:id) h=h*131+std::uint8_t(c); return h; }
};

/// A star that is a dot: its glare, as wide as its light is strong. One full-screen triangle each; a system has two or three.
class Sparks {
public:
    bool init(gfx::Device& dev) { return ok_=glow_.init(dev,"far star of a system",{std::string(kPlaceGlsl)+kGlow+kLensGlsl+kDot,0,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true}); }
    bool ready() const { return ok_; }
    /// f: the frame of that star. suns: its light in Suns, for the width of the glare.
    void draw(gfx::Device& dev, const Frame& f, const float* light, double suns) {
        if (!ok_) return; const Lens l=Lens::of(f); struct { float lens[4]; float4 x, y, z; float clip[4]; float4 more; } v{};
        std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z);
        const double pixel=2*l.wide[1]/f.height, far=length(f.eye), bright=std::clamp(std::log10(suns*std::pow(1.495978707e11/std::max(far,1.),2)+1e-9),-7.,3.);      // against the Sun from the Earth
        struct { float4 way, light; } s{pack(f.eye*(-1/far),far),{light[0],light[1],light[2],0}}; v.more={float(std::max(f.pixels,1.)*pixel),float(pixel*(2.2+std::max(bright+7,0.)*1.1)),float(std::clamp(.25+(bright+7)*.12,.2,1.5)),0};
        glow_.use(dev); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&s,sizeof s); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) { glow_.shutdown(dev); ok_=false; }
private:
    bool ok_=false; Program glow_;
    static constexpr const char* kGlow=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };      // uMore: radius of the disc, width of the glare, its light
layout(std140) uniform U3 { vec4 sWay,sLight; };
in vec2 vUv; layout(location=0) out vec4 o;
)";
    static constexpr const char* kDot=R"(
void main(){ vec3 d=lensRay(vUv); float a=length(cross(d,sWay.xyz)); if(dot(d,sWay.xyz)<0.||a>uMore.x+uMore.y*6.) discard;
  float disc=smoothstep(uMore.x*1.15,uMore.x*.85,a), x=max(a-uMore.x,0.)/uMore.y, k=disc*1.6+uMore.z*(.75*exp(-x*x*3.)+.10/(1.+x*x)*smoothstep(6.,3.,x));
  gl_FragDepth=min(lensDepth(sWay.w,lensAlong(d)),.99999); o=vec4(rtsEncodeScene(mix(vec3(1.),sLight.rgb,.75)*k),clamp(disc,0.,1.)); }
)";
};

} // namespace genesis::world

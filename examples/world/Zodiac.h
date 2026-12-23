#pragma once
// The zodiacal light: the glow of the dust between the planets, a cone along the ecliptic that widens towards the Sun, and the pale spot opposite it, the
// gegenschein. How bright it is comes from Dust.h, as measured; on the picture it has the scale of the Milky Way of Sky.h, so it is as hard to see as in life.
//
//   zodiac.look(eye from the Sun, scene, wanted);  after the sky, in the main pass:  zodiac.draw(dev, camera, w, h, strength);
//
// A small map of the sky, counted by the processor: the angle from the Sun, finer near it, and the angle around it from the plane of the ecliptic's pole.
// One half is enough: seen from anywhere, the sky left and right of that plane is the same. It is counted anew, a few rows a picture, when the eye has moved.
#include "Dust.h"
#include "Volume.h"
#include <array>
#include <string>

namespace genesis::world {

class Zodiac {
public:
    static constexpr double kAu=1.495978707e11, kFarthest=60;      // au: from there on the whole cloud is lost in the light of the Sun
    // The Milky Way far from its middle is some 200 S10 and .003 to .004 on the picture. Close to the Sun an eye sees nothing but the Sun: the light is held below kMost.
    static constexpr double kPicture=1.4e-5, kMost=4000;

    const std::string& error() const { return error_; }
    /// eye: from the Sun, m, axes of space. shown: nothing is made before it is to be seen.
    void look(Vec eye, const Vec scene[3], bool shown) {
        for (int i=0;i<3;++i) scene_[i]=scene[i];
        eye_=Vec{planet::dot(eye,ecliptic_[0]),planet::dot(eye,ecliptic_[1]),planet::dot(eye,ecliptic_[2])}*(1/kAu); const double r=planet::length(eye_);
        on_=shown && r<kFarthest && r>.02; if (!on_ || row_>0) return;
        if (whole_ && std::fabs(std::log(r/planet::length(of_)))<.02 && std::fabs(eye_.z/r-of_.z/planet::length(of_))<.01) return;
        next_=eye_; row_=1;
    }
    /// The map is being counted anew: the pictures have to go on.
    bool busy() const { return on_ && row_>0 && whole_; }
    /// strength: 0 under a lit sky, 1 in the dark.
    void draw(gfx::Device& dev, const aiverse::render::Camera& c, int w, int h, float strength) {
        if (!on_ || strength<=.004f || broken_) return;
        if (!program_.valid() && !init(dev)) { broken_=true; return; }
        count(dev); if (!whole_) return;
        const double r=planet::length(eye_), th=std::tan(c.fovY*.5), asp=double(w)/std::max(h,1);
        const auto m=c.view(); const auto axis=[&](int k) { const Vec s=scene_[0]*double(m.m[k])+scene_[1]*double(m.m[k+4])+scene_[2]*double(m.m[k+8]); return Vec{planet::dot(s,ecliptic_[0]),planet::dot(s,ecliptic_[1]),planet::dot(s,ecliptic_[2])}; };
        const Vec x=axis(0), y=axis(1), z=axis(2), mid=z*-1-x*((c.lensShift.x+c.jitter.x)*th*asp)-y*((c.lensShift.y+c.jitter.y)*th);
        Vec sun, side, top; frame(eye_,sun,side,top); const auto turned=[&](Vec v, double w=0) { return pack({planet::dot(v,side),planet::dot(v,top),planet::dot(v,sun)},w); };
        const struct { float4 right, up, back, more; } u{turned(x*(th*asp)),turned(y*th),turned(mid),{r<dust::kOuter ? float(-2.3*std::log(r/planet::length(of_))) : 0,float(kPicture*strength),float(kMost),float(pole_)}};
        program_.use(dev); dev.setTexture(0,map_); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    /// S10 in a direction of space now, by the map: for a check.
    double at(Vec d) const {
        if (!whole_) return 0; const Vec e{planet::dot(d,ecliptic_[0]),planet::dot(d,ecliptic_[1]),planet::dot(d,ecliptic_[2])}; Vec sun, side, top; frame(of_,sun,side,top);
        const double u=std::sqrt(std::acos(std::clamp(planet::dot(e,sun),-1.,1.))/planet::kPi)*(kWide-1), v=std::atan2(std::fabs(planet::dot(e,side)),planet::dot(e,top))/planet::kPi*(kHigh-1);
        return std::exp(cells_[std::size_t(std::lround(v)*kWide+std::lround(u))]);
    }
    void shutdown(gfx::Device& dev) { program_.shutdown(dev); if (map_.valid()) dev.destroyTexture(map_); *this=Zodiac{}; }

private:
    static constexpr int kWide=48, kHigh=33, kRows=3;
    static constexpr Vec ecliptic_[3]={{1,0,0},{0,.9174821,.3977772},{0,-.3977772,.9174821}};     // of J2000, in space
    Program program_; gfx::TextureHandle map_; std::string error_; bool on_=false, whole_=false, broken_=false;
    std::array<float,kWide*kHigh> cells_{}, coming_{}; int row_=0; double pole_=0; Vec eye_, of_, next_, scene_[3];

    static void frame(Vec eye, Vec& sun, Vec& side, Vec& top) {
        sun=planet::normalize(eye*-1); side=planet::cross({0,0,1},sun); if (planet::length(side)<1e-3) side={1,0,0}; side=planet::normalize(side); top=planet::cross(sun,side);
    }
    /// The logarithm of the light. The first map is counted at once, the next ones kRows a picture while the old one stands.
    void count(gfx::Device& dev) {
        if (row_<=0) return;
        Vec sun, side, top; frame(next_,sun,side,top); const int end=whole_ ? std::min(row_-1+kRows,kHigh) : kHigh;
        for (int j=row_-1;j<end;++j) for (int i=0;i<kWide;++i) {
            const double q=double(i)/(kWide-1), a=std::max(q*q*planet::kPi,.004), b=planet::kPi*j/(kHigh-1);
            coming_[std::size_t(j*kWide+i)]=float(std::log(std::max(dust::light(next_,sun*std::cos(a)+(top*std::cos(b)+side*std::sin(b))*std::sin(a),32),1e-3)));
        }
        row_=end+1; if (end<kHigh) return;
        row_=0; cells_=coming_; of_=next_; whole_=true; pole_=dust::light(next_,{0,0,1})*.85;
        if (map_.valid()) dev.destroyTexture(map_);
        gfx::TextureDesc t; t.width=kWide; t.height=kHigh; t.format=gfx::PixelFormat::R32F; t.filter=gfx::Filter::Nearest; t.data=cells_.data(); t.label="zodiacal light"; map_=dev.createTexture(t);
    }
    bool init(gfx::Device& dev) {
        Program::Desc d; d.fragment=kFragment; d.textures=1; d.uniforms=1; d.colors={gfx::PixelFormat::RGBA8}; d.blend=gfx::BlendMode::Premultiplied; d.depthTest=true;
        if (program_.init(dev,"zodiacal light",d)) return true; error_=program_.error(); return false;
    }
    // The even part of it, the light of the ecliptic's pole, is left out, as the Milky Way of the sky is without its own: else no night would be black.
    static constexpr const char* kFragment=R"(
uniform highp sampler2D tex0; layout(std140) uniform U0 { vec4 uRight,uUp,uBack,uMore; }; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ gl_FragDepth=.99997; vec2 q=vUv*2.-1.; vec3 d=normalize(uRight.xyz*q.x+uUp.xyz*q.y+uBack.xyz); vec2 at=vec2(sqrt(acos(clamp(d.z,-1.,1.))*.318309886),atan(abs(d.x),d.y)*.318309886)*vec2(47.,32.);
  ivec2 i=min(ivec2(at),ivec2(46,31)); vec2 f=at-vec2(i); float l=mix(mix(texelFetch(tex0,i,0).r,texelFetch(tex0,i+ivec2(1,0),0).r,f.x),mix(texelFetch(tex0,i+ivec2(0,1),0).r,texelFetch(tex0,i+ivec2(1),0).r,f.x),f.y);
  float s=exp(l+uMore.x); s=max(s-uMore.w,0.); s/=1.+s/uMore.z; if(s<.5) discard; float grain=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5; o=vec4(rtsEncodeScene(vec3(1.02,1.,.95)*s*uMore.y*(1.+grain*.06)),0.); }
)";
};

} // namespace genesis::world

#pragma once
// The light that comes from below: what the ground under the eye gives back of the light on it, linear, from the very pictures the ground is drawn with
// (docs/world-viewer.md, "Отражённый свет"). It goes into aGround of the block of the air (Layer.h), and every layer that has bellies, eaves or the lower side of a
// bough takes it from there: red soil lights them red, snow white, lava black. No renderer here; under_check.cpp.
//
//   under::Patch p; p.add(sheet.look+4*k, sheet.kind+4*k, sheet.form+4*k); p.mean();      // a corner of a tile, Ground::tone() goes between them
//   under.step(body, under::seasoned(p,season,wet), dt);                                 // smooth on the way; under.now
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace genesis::world::under {

using Tone=std::array<float,3>;
/// Grass and dry earth in the sun, where nobody knows the ground.
inline constexpr Tone kUsual{.10f,.11f,.06f};
inline constexpr Tone kSnow{.80f,.83f,.87f};
inline Tone mix(const Tone& a, const Tone& b, float k) { return {a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k,a[2]+(b[2]-a[2])*k}; }

/// The mean of some texels: linear colour, plants and lasting snow included, the shares of grass and of woods and that of lasting snow.
struct Patch {
    Tone tone{}; float grass=0, trees=0, count=0;
    void add(const std::uint8_t* look, const std::uint8_t* kind, const std::uint8_t* form) {
        for (std::size_t i=0;i<3;++i) tone[i]+=float(look[i]*look[i])/65025;
        grass+=kind[3]/255.f; trees+=form[2]/255.f; ++count; }
    void mean() { if (count<=0) return; for (float& v:tone) v/=count; grass/=count; trees/=count; count=1; }
    static Patch between(const Patch& a, const Patch& b, float k) { Patch o; o.tone=mix(a.tone,b.tone,k); o.grass=a.grass+(b.grass-a.grass)*k; o.trees=a.trees+(b.trees-a.trees)*k; o.count=1; return o; }
};

/// The ground in its season and weather, as yearOn() and wetted() of the shaders have it (Ground.h, Layer.h). season: snow, withered grass, fallen leaves, yellow ones.
inline Tone seasoned(const Patch& p, const std::array<float,4>& season, float wet) {
    const auto step=[](float a, float b, float x) { const float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3-2*t); };
    Tone c=p.tone; const float light=.3f*c[0]+.59f*c[1]+.11f*c[2], green=step(.06f,.32f,(2*c[1]-c[0]-c[2])/std::max(c[0]+c[1]+c[2],1e-3f)), trees=std::clamp(p.trees*1.3f,0.f,1.f);
    const auto to=[&](Tone t, float k) { for (float& v:t) v*=light; c=mix(c,t,std::clamp(k,0.f,1.f)); };
    to({1.62f,1.24f,.72f},green*(1-trees)*std::max(season[1],0.f)*.85f); to({2.f,1.15f,.24f},green*trees*season[3]*(1-season[2])*.8f);
    to({1.30f,1.10f,.90f},green*trees*season[2]*.8f); to({.70f,1.12f,.40f},(1-green)*std::max(-season[1],0.f)*p.grass*.7f);
    const Tone soaked{c[0]*.50f,c[1]*.52f,c[2]*.56f}; c=mix(c,soaked,std::clamp(wet,0.f,1.f));
    return mix(c,kSnow,std::clamp(season[0],0.f,1.f)*(1-.62f*trees));      // crowns stand out of the snow
}

/// What is under the eye now. Another body has its own at once; on the way over one it changes within a second.
struct Under {
    Tone now=kUsual; int body=-1;
    /// True while it still changes to be seen.
    bool step(int on, const Tone& to, double dt) {
        if (on!=body) { body=on; now=to; return false; }
        now=mix(now,to,float(1-std::exp(-std::max(dt,0.)*3))); float off=0; for (std::size_t i=0;i<3;++i) off=std::max(off,std::fabs(now[i]-to[i])); if (off<.002f) now=to; return off>=.002f; }
};

} // namespace genesis::world::under

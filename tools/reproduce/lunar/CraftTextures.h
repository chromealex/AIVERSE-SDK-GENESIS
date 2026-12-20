// GPU-TWIN: exempt — one-time cosmetic texture authoring, no simulation.
//
// Physically based surface maps for the spacecraft: base colour, tangent
// normal and metallic-roughness for each finish, combining generated enamel, foil scans and procedural detail,
// tileable at 1.44 m. They reproduce what a photograph of flight hardware
// shows: crinkled Kapton and Mylar, brushed and weathered aluminium, mottled
// white thermal paint, scuffed dark paint, anodised black and solar cells
// with their bus bars. No texture is copied from a photograph.
#pragma once
#include "engine/game/gen/GenNoise.h"
#include "FoilLoad.h"
#include "SharedTextures.h"
#include "engine/render/Model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lunar::craft::tex {
namespace r=aiverse::render;

inline constexpr float tileMetres=1.44f;
inline constexpr int size=512;

struct Maps { r::Image colour,normal,mr; };

class Field {
public:
    explicit Field(uint32_t seed):seed_(seed) {}
    // Tileable noise in texel units; ~[-1,1].
    float noise(float x,float y,float period,uint32_t s) const {
        const double k=65536./period;
        auto at=[&](float px,float py) {
            return float(aiverse::gen::gradNoise2(int64_t(px*k)+9137,int64_t(py*k)-5521,seed_+s))/65536.f;
        };
        const float u=x/size,v=y/size;
        const float su=u*u*(3-2*u),sv=v*v*(3-2*v);
        const float a=std::lerp(at(x,y),at(x-size,y),su),b=std::lerp(at(x,y-size),at(x-size,y-size),su);
        return std::lerp(a,b,sv);
    }
    float fbm(float x,float y,float period,int octaves,uint32_t s,float gain=.5f) const {
        float sum=0,amp=1,norm=0;
        for (int o=0;o<octaves;++o) {
            sum+=amp*noise(x,y,period,s+uint32_t(o)*17);
            norm+=amp; amp*=gain; period*=.5f;
        }
        return sum/norm;
    }
    float ridged(float x,float y,float period,int octaves,uint32_t s) const {
        float sum=0,amp=1,norm=0;
        for (int o=0;o<octaves;++o) {
            const float n=1-std::abs(noise(x,y,period,s+uint32_t(o)*31));
            sum+=amp*n*n; norm+=amp; amp*=.55f; period*=.5f;
        }
        return sum/norm;
    }
private:
    uint32_t seed_;
};

struct Texel { float r,g,b,height,rough,metal; };

inline uint8_t byte(float v) { return uint8_t(std::lround(255*std::clamp(v,0.f,1.f))); }

// Evaluates one finish at texel (x,y); `bump` is the normal-map relief
// in the same units for all finishes (millimetres of relief per texel scale).
template<class Fn>
Maps bake(const char* name,float normalStrength,Fn&& texel) {
    Maps m;
    m.colour.name=std::string(name)+" colour";
    m.normal.name=std::string(name)+" normal";
    m.mr.name=std::string(name)+" metal-rough";
    for (auto* i:{&m.colour,&m.normal,&m.mr}) {
        i->width=i->height=size;
        i->rgba.reserve(size_t(size)*size*4);
    }
    std::vector<Texel> t(size_t(size)*size);
    for (int j=0;j<size;++j) for (int i=0;i<size;++i) t[size_t(j)*size+i]=texel(float(i),float(j));
    auto h=[&](int i,int j) { return t[size_t((j+size)%size)*size+size_t((i+size)%size)].height; };
    for (int j=0;j<size;++j) for (int i=0;i<size;++i) {
        const auto& p=t[size_t(j)*size+i];
        m.colour.rgba.insert(m.colour.rgba.end(),{byte(p.r),byte(p.g),byte(p.b),255});
        const float dx=(h(i-1,j)-h(i+1,j))*normalStrength,dz=(h(i,j-1)-h(i,j+1))*normalStrength;
        const float l=std::sqrt(dx*dx+dz*dz+1);
        m.normal.rgba.insert(m.normal.rgba.end(),{byte(.5f+.5f*dx/l),byte(.5f+.5f*dz/l),byte(.5f+.5f/l),255});
        m.mr.rgba.insert(m.mr.rgba.end(),{255,byte(p.rough),byte(p.metal),255});
    }
    return m;
}

// Kapton / aluminised Mylar blanket, after flight photographs (Apollo 16 LM):
// a crumpled sheet is a landscape of sharp folds of many sizes. The height
// field is domain-warped ridged noise at several scales; brightness is baked
// from its slope against a fixed light, so light and dark come from fold
// tilt (no drawn seams): bright gold facing the sun, near-black amber away.
inline Maps foil() {
    {   // photographic CC0 maps when shipped
        Maps loaded;
        if (loadFoil(loaded.colour,loaded.normal,loaded.mr)) return loaded;
    }
    Field f(11);
    auto height=[&](float x,float y) {
        const float wx=x+38.f*f.noise(x,y,170,21),wy=y+38.f*f.noise(x,y,170,22);
        float h=0;
        h+=.9f*f.ridged(wx,wy,200,2,5);
        h+=.35f*f.ridged(wx*1.3f,wy*1.3f,80,3,6);
        h+=.22f*f.ridged(wx,wy,34,3,7);
        h+=.06f*f.noise(x,y,9,8);
        return h;
    };
    return bake("Blanket foil",10.f,[&](float x,float y) {
        const float h=height(x,y);
        const float e=1.5f;
        const float gx=(height(x+e,y)-height(x-e,y))/(2*e),gy=(height(x,y+e)-height(x,y-e))/(2*e);
        const float slope=(-gx*.7f-gy*.7f)*34.f;                   // facing the light: > 0
        const float lit=std::clamp(.40f+.85f*slope+.25f*(h-.5f),0.f,1.3f);
        const float peak=std::pow(std::clamp(lit,0.f,1.f),1.6f);
        Texel t{};
        t.r=t.g=t.b=.50f+.44f*peak;
        t.height=h*.6f;
        t.rough=(.20f+.35f*(1-peak));
        t.metal= .7f;
        return t;
    });
}
// Brushed, slightly weathered aluminium.
inline Maps aluminium() {
    Field f(21);
    return bake("Aluminium",1.2f,[&](float x,float y) {
        const float brush=f.noise(x,y*.04f+x*.0f,400,6)*.5f+f.noise(x*.03f,y,300,7)*.0f;
        const float streak=f.noise(x*.06f,y,31,8)+.5f*f.noise(x*.03f,y,13,9);
        const float wear=.5f+.5f*f.fbm(x,y,120,4,10);
        Texel t{};
        const float c=.60f+.07f*streak+.05f*brush-.10f*std::max(0.f,wear-.62f)*2.f;
        t.r=c; t.g=c; t.b=c*1.02f;
        t.height=.04f*streak;
        t.rough=(.34f+.14f*wear+.05f*streak);
        t.metal= .80f;
        return t;
    });
}
// Thermal paint / Teflon: mottled, faintly dirty, orange-peel relief.
inline Maps white() {
    Field f(31);
    // One generated grayscale wear mask modulates all three existing maps.
    // Fade to the continuous procedural paint along the tile perimeter.
    detail_load::Raw mask;
    if (!foilDir.empty()) detail_load::read(foilDir.parent_path()/"enamel.png",mask,1);
    return bake(mask.px ? "Enamel" : "White paint",1.6f,[&](float x,float y) {
        const float mottle=f.fbm(x,y,170,4,1);
        const float peel=f.noise(x,y,6,2)+.5f*f.noise(x,y,3,3);
        const float dirt=std::max(0.f,f.fbm(x,y,60,3,4)-.18f);
        Texel t{};
        float wear=0;
        if (mask.px) {
            const size_t k=size_t(int(y*mask.h/size))*mask.w+int(x*mask.w/size);
            const float edge=std::min({x,y,size-1-x,size-1-y});
            wear=std::clamp(edge/12.f,0.f,1.f)*std::clamp((240.f-mask.px[k])/125.f,-.10f,1.f);
        }
        const float c=.80f+.06f*mottle-.30f*dirt-.39f*wear;
        t.r=c; t.g=c*.99f; t.b=c*.96f;
        t.height=.05f*peel-.13f*wear;
        t.rough=.62f+.12f*mottle+.20f*dirt-.18f*wear;
        t.metal=.60f*std::max(0.f,wear-.28f);
        return t;
    });
}
// Scuffed dark grey paint.
inline Maps dark(const char* name,float level,float metal) {
    Field f(41);
    return bake(name,1.4f,[&](float x,float y) {
        const float scuff=std::max(0.f,f.ridged(x,y,50,3,3)-.80f)*5.f;
        const float grain=f.noise(x,y,4,2);
        Texel t{};
        const float c=level*(1+.25f*f.fbm(x,y,140,3,1)+.18f*grain)+.18f*scuff*level*3;
        t.r=c; t.g=c; t.b=c*1.04f;
        t.height=.03f*grain-.04f*scuff;
        t.rough=(.64f-.22f*scuff+.05f*grain);
        t.metal=(metal+.35f*scuff);
        return t;
    });
}
// Silicon solar cells: 8 cm cells on an 18 x 18 tile, silver bus bars and gaps.
inline Maps cells() {
    Field f(51);
    constexpr float cell=size/18.f;
    return bake("Solar cells",.8f,[&](float x,float y) {
        const float cx=std::fmod(x,cell),cy=std::fmod(y,cell);
        const int ix=int(x/cell),iy=int(y/cell);
        const float edge=std::min({cx,cy,cell-cx,cell-cy});
        const float tone=.5f+.5f*f.noise(float(ix)*cell+7,float(iy)*cell+3,cell*1.5f,2);
        Texel t{};
        if (edge<.86f) {   // frame and gap between cells
            t.r=.42f; t.g=.42f; t.b=.44f; t.height=-.4f; t.rough= .45f; t.metal= .85f;
            return t;
        }
        const float bus=std::abs(cx-cell*.33f)<.53f || std::abs(cx-cell*.66f)<.53f ? 1.f : 0.f;
        const float finger=std::fmod(cy,5.5f)<.8f ? .3f : 0.f;
        const float base=.020f+.020f*tone+.005f*f.noise(x,y,17,3);
        t.r=base*.9f+.6f*bus+.09f*finger;
        t.g=base*1.1f+.6f*bus+.09f*finger;
        t.b=base*2.1f+.6f*bus+.12f*finger;
        t.height=.15f*bus+.04f*finger;
        t.rough=(.22f+.2f*bus);
        t.metal=(.2f+.7f*bus);
        return t;
    });
}

inline Maps make(int finish) {
    switch (finish) {
        case 0: case 7: return foil();
        case 1: return aluminium();
        case 2: return white();
        case 3: return dark("Dark paint",.11f,.10f);
        case 4: return cells();
        case 5: return dark("Grey paint",.38f,.25f);
        default: return dark("Black anodise",.035f,.30f);
    }
}
// Every craft with a finish samples the same three textures.
enum Map : int { Colour,Normal,MetalRough };
inline r::Image shared(int finish,Map map) {
    if (finish==7) finish=0; // Silver and gold insulation differ only in tint.
    return lunar::shared::Library::get().reference("craft finish "+std::to_string(finish),size_t(map),[finish] {
        auto maps=make(finish);
        std::vector<r::Image> all;
        for (auto* image:{&maps.colour,&maps.normal,&maps.mr}) all.push_back(std::move(*image));
        return all;
    });
}
} // namespace lunar::craft::tex

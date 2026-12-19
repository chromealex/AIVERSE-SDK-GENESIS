// GPU-TWIN: exempt — one-time cosmetic texture authoring, no simulation.
//
// Physically based surface maps for the spacecraft: base colour, tangent
// normal and metallic-roughness for each finish, authored procedurally and
// tileable at 0.48 m. They reproduce what a photograph of flight hardware
// shows: crinkled Kapton and Mylar, brushed and weathered aluminium, mottled
// white thermal paint, scuffed dark paint, anodised black and solar cells
// with their bus bars. No texture is copied from a photograph.
#pragma once
#include "engine/game/gen/GenNoise.h"
#include "engine/render/Model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lunar::craft::tex {
namespace r=aiverse::render;

inline constexpr float tileMetres=.48f;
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
// a crumpled sheet is a patchwork of flat facets, each tilted its own way, so
// neighbouring facets differ strongly in brightness, from near-black amber to
// bright gold, and sharp creases run between them. Tileable Voronoi facets.
inline Maps foil(bool gold) {
    Field f(gold ? 11 : 12);
    constexpr int cells=6;
    const float cs=float(size)/cells;
    auto hash=[](int a,int b,uint32_t s) {
        uint32_t h=uint32_t(a)*0x9E3779B1u^uint32_t(b)*0x85EBCA77u^s*0xC2B2AE3Du;
        h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15;
        return float(h&0xFFFFFFu)/16777216.f;
    };
    return bake(gold ? "Kapton foil" : "Mylar foil",gold ? 7.f : 6.f,[&](float x,float y) {
        // Two nearest facet centres (wrapped).
        float d1=1e9f,d2=1e9f; int id1=0,id2=0; float c1x=0,c1y=0;
        const int cx=int(x/cs),cy=int(y/cs);
        for (int j=cy-1;j<=cy+1;++j) for (int i=cx-1;i<=cx+1;++i) {
            const int wi=(i%cells+cells)%cells,wj=(j%cells+cells)%cells;
            const float px=(float(i)+.15f+.7f*hash(wi,wj,1))*cs,py=(float(j)+.15f+.7f*hash(wi,wj,2))*cs;
            const float d=std::hypot(x-px,y-py);
            const int id=wj*cells+wi;
            if (d<d1) { d2=d1; id2=id1; d1=d; id1=id; c1x=px; c1y=py; }
            else if (d<d2) { d2=d; id2=id; }
        }
        (void)id2;
        const int wi=id1%cells,wj=id1/cells;
        const float tilt=hash(wi,wj,3),shadeK=hash(wi,wj,4);
        const float tx=hash(wi,wj,5)-.5f,ty=hash(wi,wj,6)-.5f;
        const float edge=std::clamp((d2-d1)/(.06f*float(size)),0.f,1.f);      // 0 on a crease
        const float crease=1-edge*edge*(3-2*edge);
        // Facet plane plus fine crumple, so no facet is flat.
        float h=.8f*(tx*(x-c1x)+ty*(y-c1y))/cs+.35f*f.ridged(x,y,48,3,7)+.12f*f.noise(x,y,11,9);
        h-=.5f*crease;
        // Bright facets catch the sun, the rest stay dark amber.
        const float lit=std::clamp(.15f+1.5f*std::pow(shadeK,1.6f)+.25f*tilt,0.f,1.4f)*(1-.55f*crease);
        const float wear=.9f+.1f*f.noise(x,y,6,12);
        Texel t{};
        if (gold) {
            const float k=lit*wear;
            t.r=std::clamp(.13f+.82f*k,0.f,1.f); t.g=std::clamp(.07f+.56f*k,0.f,1.f); t.b=std::clamp(.02f+.18f*k,0.f,1.f);
        } else { t.r=t.g=.10f+.70f*lit*wear; t.b=t.r*1.03f; }
        t.height=h*.6f;
        t.rough=255*(.22f+.30f*(1-std::min(lit,1.f))+.25f*crease);
        t.metal=255*.7f;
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
        t.rough=255*(.34f+.14f*wear+.05f*streak);
        t.metal=255*.80f;
        return t;
    });
}
// Thermal paint / Teflon: mottled, faintly dirty, orange-peel relief.
inline Maps white() {
    Field f(31);
    return bake("White paint",1.6f,[&](float x,float y) {
        const float mottle=f.fbm(x,y,170,4,1);
        const float peel=f.noise(x,y,6,2)+.5f*f.noise(x,y,3,3);
        const float dirt=std::max(0.f,f.fbm(x,y,60,3,4)-.18f);
        Texel t{};
        const float c=.80f+.06f*mottle-.30f*dirt;
        t.r=c; t.g=c*.99f; t.b=c*.96f;
        t.height=.05f*peel;
        t.rough=255*(.62f+.12f*mottle+.10f*dirt*2);
        t.metal=0;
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
        t.rough=255*(.64f-.22f*scuff+.05f*grain);
        t.metal=255*(metal+.35f*scuff);
        return t;
    });
}
// Silicon solar cells: 8 cm cells on a 6 x 6 tile, silver bus bars and gaps.
inline Maps cells() {
    Field f(51);
    constexpr float cell=size/6.f;
    return bake("Solar cells",.8f,[&](float x,float y) {
        const float cx=std::fmod(x,cell),cy=std::fmod(y,cell);
        const int ix=int(x/cell),iy=int(y/cell);
        const float edge=std::min({cx,cy,cell-cx,cell-cy});
        const float tone=.5f+.5f*f.noise(float(ix)*cell+7,float(iy)*cell+3,cell*1.5f,2);
        Texel t{};
        if (edge<2.2f) {   // frame and gap between cells
            t.r=.42f; t.g=.42f; t.b=.44f; t.height=-.4f; t.rough=255*.45f; t.metal=255*.85f;
            return t;
        }
        const float bus=std::abs(cx-cell*.33f)<1.2f || std::abs(cx-cell*.66f)<1.2f ? 1.f : 0.f;
        const float finger=std::fmod(cy,5.5f)<.8f ? .3f : 0.f;
        const float base=.020f+.020f*tone+.005f*f.noise(x,y,17,3);
        t.r=base*.9f+.6f*bus+.09f*finger;
        t.g=base*1.1f+.6f*bus+.09f*finger;
        t.b=base*2.1f+.6f*bus+.12f*finger;
        t.height=.15f*bus+.04f*finger;
        t.rough=255*(.22f+.2f*bus);
        t.metal=255*(.2f+.7f*bus);
        return t;
    });
}

inline Maps make(int finish) {
    switch (finish) {
        case 0: return foil(true);
        case 1: return aluminium();
        case 2: return white();
        case 3: return dark("Dark paint",.11f,.10f);
        case 4: return cells();
        case 5: return dark("Grey paint",.38f,.25f);
        default: return dark("Black anodise",.035f,.30f);
    }
}
} // namespace lunar::craft::tex

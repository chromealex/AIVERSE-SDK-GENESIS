#pragma once
// The colour of the shallow seas of a planet nobody has seen, out of what is known or assumed of it (docs/sea.md):
//
//   life     whatever lives on light in the water carries the colours that the plants of its land have: green, red or nearly black by the star
//   oxygen   without any, iron stays dissolved and makes the shallows green, as on the young Earth (Matsuo et al. 2025)
//   rain     washes the soil of the land into the sea, in its own colour
//
//   if (auto t=SeaTint::of(globe)) t->at(direction)       // as Murk::look() for the Earth
//
// Where it is thick and where clear is drawn by lot, from the seed.
#include "Json.h"
#include "Murk.h"
#include "Tile.h"
#include <memory>

namespace genesis::planet {

class SeaTint {
public:
    static std::unique_ptr<SeaTint> of(const Json& g) {
        if (!g.has("sea") || g.word("sea")=="none" || !g.has("make.env.13") || g.has("shallowM") || g.yes("shell") || g.word("relief")=="measured") return nullptr;
        auto t=std::unique_ptr<SeaTint>(new SeaTint); const auto env=[&](int k) { return g.number("make.env."+std::to_string(k)); }; const auto rise=[](double a, double b, double x) { const double q=std::clamp((x-a)/(b-a),0.,1.); return q*q*(3-2*q); };
        const double warm=(g.number("warmC.0")+g.number("warmC.1"))*.5, rain=g.number("rainMm"); const auto seed=g.word("seed"); for (const char c:seed) t->seed_=t->seed_*31u+std::uint32_t(c); t->radius_=g.number("radiusKm",6371);
        if (g.number("make.is.1")>0) {      // cool seas are stirred to the bottom and feed more than warm ones
            t->bloom_=.8*rise(-5,8,warm)*(1-.55*rise(18,32,warm)); const Color own{.030f,.075f,.028f}, leaf=g.color("plants.canopy.leafColor",g.color("plants.ground.leafColor",own)); const float most=std::max({leaf.r,leaf.g,leaf.b,1e-3f});
            t->leaf_={leaf.r/most*.055f,leaf.g/most*.055f,leaf.b/most*.055f};
        }
        t->iron_=env(2)<1 ? .38 : 0;
        t->silt_=rise(300,2200,rain); const Color soil=g.color("ground.soil",{.26f,.2f,.13f}); t->soil_={soil.r*.38f,soil.g*.38f,soil.b*.38f};
        return t->bloom_+t->iron_+t->silt_>.02 ? std::move(t) : nullptr;
    }
    WaterLook at(Vec d) const {
        const auto rise=[](double a, double b, double x) { const double q=std::clamp((x-a)/(b-a),0.,1.); return q*q*(3-2*q); }; const Vec p=d*radius_;
        const double wide=lot(p*(1/900.),1), mid=lot(p*(1/210.),2), fine=lot(p*(1/45.),3); const Vec q=p*(1/320.); const double mouths=lot(q+Vec{fine*.3,wide*.4,0},4)*.7+mid*.3;
        const double bloom=bloom_*rise(.38,.66,wide*.5+mid*.35+fine*.15), silt=silt_*rise(.56,.72,mouths); WaterLook o; o.known=true; o.color={.003f,.012f,.022f};
        const auto over=[&](const std::array<float,3>& c, double k) { for (std::size_t i=0;i<3;++i) o.color[i]+=float((c[i]-o.color[i])*k); };
        if (iron_>0) over({.007f,.027f,.016f},1); over(leaf_,std::min(bloom*1.25,1.)); over(soil_,silt);
        o.silt=float(silt); o.algae=float(bloom*(1-silt)); o.thick=float(std::max({silt,bloom,iron_*(1-silt)})); return o;
    }

private:
    static double dice(int x, int y, int z, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8DA6B343u^std::uint32_t(y)*0xD8163841u^std::uint32_t(z)*0xCB1AB31Fu^s*0x9E3779B9u; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return (h&0xffffff)/double(0x1000000); }
    double lot(Vec p, std::uint32_t of) const {
        const double a=std::floor(p.x), b=std::floor(p.y), c=std::floor(p.z); const auto ease=[](double t) { return t*t*(3-2*t); }; const double u=ease(p.x-a), v=ease(p.y-b), w=ease(p.z-c); double o=0;
        for (int k=0;k<8;++k) o+=dice(int(a)+(k&1),int(b)+(k>>1&1),int(c)+(k>>2),seed_+of)*(k&1 ? u : 1-u)*(k&2 ? v : 1-v)*(k&4 ? w : 1-w);
        return o;
    }
    double radius_=6371, bloom_=0, iron_=0, silt_=0; std::uint32_t seed_=7; std::array<float,3> leaf_{}, soil_{};
};
} // namespace genesis::planet

// Winter ice on still water: one flat sheet over the water plane, drawn while the season's ice
// (plantlife::Phase::iceMm, from the biome's monthly temperatures) would carry a person.
//
// The surface is a Shader Graph without textures: dark clear ice, milky patches of trapped air,
// pressure cracks at two scales, and snow the wind has drawn into streaks. The snow's share is one
// minus the base colour's alpha, so the thaw changes a uniform and compiles nothing.
//
// Limitations: a sheet is there or not (no freezing in from the shore, no floes); fresh, still
// water is assumed, so waves and salt do not delay it; the simulation still treats it as water: the
// player and the herds walk around it.
#pragma once
#include "GroundBlend.h"
#include "engine/render/Renderer3D.h"
#include <memory>

namespace aiverse::genesis::scene {

class LakeIce {
public:
    static constexpr std::int64_t kCarriesMm=50;   // ice a person can walk on (clear ice, common safety rule)

    void build(gfx::Device& dev,float level,float extent) {
        release(dev);
        render::MeshBuilder s;
        const uint32_t c=render::rgba(255,255,255);
        const uint32_t a=s.addVertex({-extent,level,-extent},{0,1,0},c), b=s.addVertex({extent,level,-extent},{0,1,0},c),
            d=s.addVertex({extent,level,extent},{0,1,0},c), e=s.addVertex({-extent,level,extent},{0,1,0},c);
        s.addTriangle(a,e,b); s.addTriangle(b,e,d);
        render::Material m;
        m.name="lake-ice"; m.metallic=0; m.roughness=.3f;
        m.shaderGraph=program();
        model_=render::modelFromParts("genesis-lake-ice",{{"sheet",&s,m,render::mat4::identity()}});
        if (model_) render::uploadModel(dev,*model_);
    }
    void release(gfx::Device& dev) { if (model_) render::releaseModel(dev,*model_); model_.reset(); }
    static bool frozen(std::int64_t iceMm) { return iceMm>=kCarriesMm; }

    // Snow in thousandths of the sheet's area.
    void draw(render::Renderer3D& r,std::int64_t snowPermille,float rise) {
        if (!model_) return;
        for (auto& m:model_->materials) m.baseColor={1,1,1,1-std::clamp(float(snowPermille)*.001f,0.f,1.f)};
        render::ModelDraw d;
        d.model=model_.get();
        d.world=render::mat4::translate({0,rise+.02f,0});   // it floats: a little above the water it replaces
        d.flags=render::kDrawNoCastShadow;
        r.drawModel(d);
    }

private:
    static std::shared_ptr<const render::graph::Program> program() {
        groundblend::GraphWriter g;
        const auto P=g.source("P","worldPosition"), I=g.source("I","input"), N=g.source("N","normal");
        const auto noise=[&](const char* id,const char* at) { return g.op(id,"gradientNoise",{g.expr((std::string(id)+"p").c_str(),{P},at)}); };
        const auto broad=noise("broad","vec4(a.x*.043+a.z*.012,a.z*.043-a.x*.012,0,0)");
        const auto streak=noise("streak","vec4(a.x*.055+a.z*.03,(a.z*.88-a.x*.47)*.24,0,0)");
        const auto small=noise("small","vec4(a.x*.9+a.z*.35,a.z*.9-a.x*.35,0,0)");
        const auto fine=noise("fine","vec4(a.x*7.1-a.z*2.2,a.z*7.1+a.x*2.2,0,0)");
        // Cracks: where a noise crosses its middle, bent by a finer one.
        const auto long1=noise("long1","vec4(a.x*.071-a.z*.031+sin(a.z*.31)*.05,a.z*.071+a.x*.031+sin(a.x*.27)*.05,0,0)");
        const auto short1=noise("short1","vec4(a.x*.29+a.z*.11+5.3,a.z*.29-a.x*.11+9.1,0,0)");
        const auto crack=g.expr("crack",{long1,short1,small},
            "max(1-smoothstep(.004,.014,abs(a.x-.5+(c.x-.5)*.02)),(1-smoothstep(.006,.022,abs(b.x-.5+(c.x-.5)*.05)))*.55)");
        const auto snow=g.expr("snow",{I,streak,small,fine},
            "smoothstep(-.10,.12,(1-a.w)*.60-.42+(b.x-.5)*1.5+(c.x-.5)*.35+(d.x-.5)*.12)*min((1-a.w)*6,1)");
        const auto ice=g.expr("ice",{broad,small,crack},
            "mix(mix(vec4(.045,.105,.135,1),vec4(.23,.34,.39,1),smoothstep(.38,.72,a.x+(b.x-.5)*.3)),vec4(.62,.71,.76,1),c.x*.75)");
        const auto colour=g.expr("colour",{ice,snow,streak,fine},
            "mix(a,vec4(.76,.79,.84,1)*(.93+(c.x-.5)*.12+(d.x-.5)*.08),b.x)*vec4(1,1,1,0)+vec4(0,0,0,1)");
        const auto normal=g.op("normalOut","normalize3",{g.expr("bent",{N,snow,small,fine},
            "a+vec4((c.x-.5)*.16+(d.x-.5)*.10,0,(.5-c.x)*.12+(d.x-.5)*.08,0)*(b.x*.8+.05)")});
        const auto rough=g.expr("rough",{snow,crack,small},"mix(.16+b.x*.3+c.x*.10,.92,a.x)");
        return g.compile({{"color",colour},{"normal",normal},{"roughness",rough}});
    }
    std::unique_ptr<render::Model> model_;
};

} // namespace aiverse::genesis::scene

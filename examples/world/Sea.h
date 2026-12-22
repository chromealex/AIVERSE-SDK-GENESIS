#pragma once
// A layer of the world viewer: the sea of a body. The sea itself is the engine's (NEREID, engine/render/NereidSea.h); this file
// tells it how the viewer keeps its depth, what the air is and where the ground lies.
//
// Needs from the frame: groundDepth, groundSheet (reflectance, height over the sea), groundMarks (r: small ice). From the host:
// the air (CloudAir's functions airSun, airSky, airHaze, airWalk, hit; block U2) and heights of the ground for the shoal.
#include "Layer.h"
#include "Volume.h"
#include "engine/render/NereidSea.h"

namespace genesis::world {

namespace nereid=aiverse::render::nereidsea;
using nereid::kNoiseGlsl;                 // for the layers drawn in this water
/// The sea of a planet. The wind follows the star's push on the air and the body's turning.
struct SeaModel {
    double radius=6371000, level=0;     // of the body, m; of the sea above it
    double gravity=9.81, pressurePa=101325;
    double windMS=7;                    // mean wind over the sea; without air there is none
    double dayHours=24; bool locked=false;
    std::uint32_t seed=1;
    nereid::SeaModel engine() const {
        nereid::SeaModel m; m.radius=radius; m.level=level; m.gravity=gravity; m.windMS=pressurePa<600 ? 0 : windMS; m.dayHours=dayHours; m.locked=locked; m.seed=seed; return m; }
};

/// What the sea takes from the air: GLSL for textures from slot `first`, and their binding.
struct SeaAir {
    int textures=0;
    std::function<std::string(int first)> glsl;
    std::function<void(gfx::Device&, int first)> bind;
};

class Sea final : public Layer {
public:
    /// Height of the ground over the radius at a unit direction, seen in steps of so many metres. May change while tiles arrive.
    using Heights=std::function<double(Vec direction, double step)>;

    Sea(SeaAir air, Heights heights, bool phone=false) : air_(std::move(air)), heights_(std::move(heights)), phone_(phone) {}
    const char* name() const override { return "sea"; }
    void instant(bool on) { sea_.instant(on); }         // everything at once, for stills
    /// The body that has a sea; `body` as in Frame.
    void set(int body, const SeaModel& m) { body_=body; model_=m; sea_.set(m.engine()); }
    bool init(gfx::Device& dev) override {
        nereid::SeaHost h;
        h.place=kPlaceGlsl; h.lamp=true; h.airTextures=air_.textures; h.bindAir=air_.bind;
        h.air=[glsl=air_.glsl](int first) { return glsl(first)+
            "vec3 seaLamp(vec3 p,vec3 n){ return 3.14159*torchLight(p,n); }\n"
            "vec3 seaLampShine(vec3 p,vec3 n,float k){ return aTorch.x>0.?torchShine(p,n,k):vec3(0.); }\n"
            "vec3 seaOut(vec3 L){ return rtsEncodeScene(L); }\n"
            "vec3 seaSky(vec3 d,vec3 s,float at){ vec3 p=vec3(0.,aSize.x+at,0.), L, T; airWalk(p,d,s,0.,max(hit(p,d,aSize.y).y,0.),24,L,T); return L+vec3(.0007,.0009,.0013)*smoothstep(.02,-.14,s.y); }\n"; };
        if (heights_) h.heights=[heights=heights_](nereid::Vec d, double step) { return heights({d.x,d.y,d.z},step); };
        if (phone_) sea_.setWaveInterval(2);             // a phone moves the water in every second frame
        return sea_.init(dev,std::move(h),phone_);
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        shown_=f.body==body_ && f.pixels>=1.5;
        if (shown_) sea_.prepare(dev,look(f));
    }
    void blend(gfx::Device& dev, const Frame& f) override { if (shown_ && f.body==body_) sea_.draw(dev,look(f)); }
    double ready() const override { return shown_ && !sea_.ready() ? .5 : 1; }
    void shutdown(gfx::Device& dev) override { sea_.shutdown(dev); }
    const std::string& error() const { return sea_.error(); }

    /// Metres the surface stands over the still sea at a place (from the body's centre); for the eye and for what floats.
    double heightAt(Vec place) const { return sea_.heightAt({place.x,place.y,place.z}); }
    /// Height of the bed over the still sea at a place, as far as the shoal knows it.
    double bed(Vec place) const { return sea_.bed({place.x,place.y,place.z}); }
    bool under() const { return sea_.under(); }

    // For whoever is drawn in the water of this sea after it (Undersea.h): see NereidSea::optics().
    std::string optics() const { return aiverse::render::portableGlsl(sea_.optics()); }      // the engine's words for textures, as GLSL has them
    int textures() const { return sea_.textures(); }
    bool shown() const { return shown_ && sea_.shown(); }
    void bind(gfx::Device& dev, const Frame& f) const { sea_.bind(dev,look(f)); }
    double depth() const { return sea_.depth(); }
    void thin(double k) { sea_.thin(k); }              // a drawing, to see a whole wreck: say so beside the picture
    double litDepth() const { return sea_.litDepth(); }
    Vec lossDown() const { const auto v=sea_.lossDown(); return {v.x,v.y,v.z}; }
    Vec lossAlong() const { const auto v=sea_.lossAlong(); return {v.x,v.y,v.z}; }
    const SeaModel& model() const { return model_; }
    int body() const { return body_; }

private:
    static nereid::SeaFrame look(const Frame& f) {
        const auto of=[](Vec v) { return nereid::Vec{v.x,v.y,v.z}; };
        const Lens lens=Lens::of(f); nereid::SeaFrame s; s.eye=of(f.eye); s.x=of(lens.x); s.y=of(lens.y); s.z=of(lens.z); std::copy(lens.wide,lens.wide+4,s.wide);
        aiverse::render::mat4 turn; const Vec body[3]={{1,0,0},{0,1,0},{0,0,1}};
        for (int c=0;c<3;++c) { const auto v=f.toSceneAxis(body[c]); turn.at(0,c)=v.x; turn.at(1,c)=v.y; turn.at(2,c)=v.z; }
        s.clip=f.camera.proj(float(f.width)/float(f.height),false)*f.camera.view()*turn;
        s.zNear=f.camera.zNear; s.zFar=f.camera.zFar; s.unit=f.unit;
        s.sun=of(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)); s.lightKey=f.sunColor.x*1e-3;
        s.seconds=f.seconds; s.width=f.width; s.height=f.height; s.depth=f.groundDepth; s.sheet=f.groundSheet; s.marks=f.groundMarks;
        return s;
    }
    SeaAir air_; Heights heights_; bool phone_=false, shown_=false; int body_=-1; SeaModel model_; nereid::NereidSea sea_;
};

} // namespace genesis::world

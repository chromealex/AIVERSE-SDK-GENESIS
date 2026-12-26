#pragma once
// Every spacecraft of every body as a layer of the world viewer: the cards of examples/craft place them, the engine's
// loader reads the models, Renderer3D draws them with its own light and shadows. docs/craft.md, "На AIVERSE".
#include "Layer.h"
#include "Light.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include <utility>
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace genesis::world {

/// A way round or past a body in its turning axes: `low` to the lowest point, `along` the motion there. e<0: a straight line.
struct Way { double lowest=0, e=0; Vec low, along; double anomaly=0; };
Vec onWay(const Way&, double anomaly);

class Craft final : public Layer {
public:
    /// Is the file there: 1 yes, 0 on its way, -1 never. Called often, must not wait. `name` is relative to examples/craft.
    using Want=std::function<int(const std::string& name)>;
    using Read=aiverse::render::FileReader;
    /// Height of the ground above the radius, m; NaN while the body has not answered.
    using Height=std::function<double(int body, Vec direction, double step)>;
    /// A direction of space (ICRF equator) in the turning axes of a body.
    using Own=std::function<Vec(int body, double julianDay, Vec)>;
    Craft(Want, Read, Height, Own);
    /// Of the level that heights of what flies are told from, over the radius: a giant is flat, and its zero is the place of 1 bar.
    std::function<double(int body, Vec direction)> level;

    /// The cards of one body, examples/craft/<body>.json. gm in m^3/s^2 shapes the flybys, 0 if unknown.
    void add(int body, double radius, double gm, const std::string& cards, bool star=false, bool airless=true);
    /// Where a working craft flies: rows of the daily feed (a km, e, inclination, node, pericentre, mean anomaly; degrees of
    /// the ICRF equator), one every `step` days. `live` is its id there. oblate: the host's flattening turns the orbit.
    struct Track { double from=0, step=1, gm=0; bool oblate=false; std::vector<std::array<double,6>> rows; };
    void track(int body, const std::string& live, Track);

    /// Every frame before light(): the air of a body and what its ground gives back, linear. The craft stand in the light of their ground.
    void under(int body, const CloudAir::Block& air, bool airy, float3 soil) { auto& u=under_[body]; u.air=air; u.airy=airy; u.soil=soil; }
    /// Once a frame, before light(): milliseconds for the light that bounces between a craft and its ground; 0: none.
    void bounce(double milliseconds) { tracing_=broken_ ? 0 : milliseconds; glows_=false; }
    /// Did a craft in orbit ask for the engine's shadow map in the last frame.
    bool shaded() { return std::exchange(shaded_,false); }
    /// That light is still on its way: the picture is not final.
    bool settling() const { return glows_ && bounce_.ready()<1; }

    struct Place { Vec at, x, y, z; double size=1, middle=0; bool stands=false, hangs=false; };  // metres; axes of the model in the body's
    /// False while the ground or the card is not there yet. `id` is the card's or the live one.
    bool place(int body, const std::string& id, double julianDay, Place&);
    /// What to mark at a body now: number of the card in the file, place in the body's axes, the orbit (null on the ground).
    /// A flyby of a planet is long over and is left out; round the Sun everything still flies.
    struct Mark { int card=0; Vec at; const Way* way=nullptr; double size=1; bool works=false; const std::string* id=nullptr, * live=nullptr; };
    void marks(int body, double julianDay, std::vector<Mark>&);
    /// Keeps the model of this one at hand from any distance: the camera is on its way. Empty lets it go.
    void aim(int body, const std::string& id);

    /// For the ground, CloudAir::Block::foot: the craft that stands nearest to the eye. Metres from the eye in axes of the scene and how wide it is; its mean height.
    void foot(int body, const Frame&, float4 out[2]);

    /// False: a model and the finishes go soon after they were last seen, for the room is needed.
    void keeps(bool yes) { keep_=yes ? 20 : 3; }
    /// Once a frame, also when no body with craft is in the picture: lets go what nobody has seen for long enough. submit() does it by itself.
    void tend(double seconds);

    const char* name() const override { return "craft"; }
    bool init(aiverse::gfx::Device&) override;
    void light(aiverse::render::Renderer3D&, const Frame&) override;
    void submit(aiverse::render::Renderer3D&, const Frame&) override;
    double nearest(int body, Vec eye, double julianDay) override;
    /// The ball round the models nearer than `within` metres to the eye: its middle, axes of the body, and its radius. Zero: none is there.
    double huddle(int body, Vec eye, double julianDay, double within, Vec& middle);
    /// Where a look meets the model of a craft: metres from `eye` along `dir`, axes of the model. Below zero: past it, NaN: no model yet.
    double touch(int body, const std::string& id, Vec eye, Vec dir);
    bool roams(int body) const override { return bodies_.contains(body); }
    double ready() const override;
    void shutdown(aiverse::gfx::Device&) override;
    std::size_t resident() const;

private:
    struct Item;
    double rise(int body, const Item& it) const;
    struct Shape {
        std::unique_ptr<aiverse::render::Model> model;
        double size=1, middle=0, wide=0, mean=0;     // wide: radius of the level disc with the spread of its skin, mean: height of that skin
        int face=2;     // the side for the Sun: axis*2, plus one for the negative way
        bool broad=false, failed=false;     // broad: the panels look forward, not up
        double seen=-1e9;
        Bounce::Triangles skin; std::vector<float3> albedos;    // metres, axes of the model
    };
    struct Item {
        int card=0; std::string id, live, model;
        double lat=0, lon=0, altitude=0, heading=0, size=3;
        bool onGround=false, passes=false, hasWay=false, settled=false, fine=false;     // fine: the ground is asked again, the eye is near
        Way way;
        Vec direction, up;
        double ground=0;
        Track track; double tracked=0;      // the day `way` was counted for
    };
    struct Body { double radius=1; bool star=false, airless=true; std::vector<Item> items; };
    struct Under { CloudAir::Block air{}; bool airy=false; float3 soil{.2f,.18f,.15f}; };
    void glow(int body, const Body&, const Item&, std::size_t index, const Shape&, const Place&, const Frame&, const Daylight::Light&);
    void fly(int body, const Body&, Item&, double julianDay);

    Item* find(int body, const std::string& id);
    bool settle(int body, const Body&, Item&, double reach);
    bool pose(int body, const Body&, Item&, const Shape*, Place&);
    Shape* shape(aiverse::gfx::Device&, const std::string& model);
    bool finishes(aiverse::gfx::Device&);
    void strip(aiverse::gfx::Device&);
    bool dress(aiverse::render::Model&, const std::string& glb, Shape&, double tilt);

    Want want_; Read read_; Height height_; Own own_;
    std::map<int,Body> bodies_;
    std::map<std::string,Shape> shapes_;
    std::vector<aiverse::render::Image> finish_;     // colour, normal, roughness and metal of every finish of kit.py
    std::vector<float3> means_;                      // of every finish: what it gives back without its metal
    std::map<int,Under> under_;
    Daylight day_; Bounce bounce_;
    double tracing_=2; std::uint64_t standing_=0; Vec stood_, east_; double since_=0; Vec foot_; bool glows_=false, broken_=false, shaded_=false;
    bool dressed_=false, loaded_=false;              // one model a frame
    int aimBody_=-1; std::string aim_;
    double now_=0, keep_=20; std::size_t waiting_=0, wanted_=0;
    aiverse::gfx::Device* device_=nullptr;
};

} // namespace genesis::world

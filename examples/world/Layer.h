#pragma once
// What the world viewer gives to everything that is drawn beside the bare ground: air, clouds, sea, forest, craft, stones.
// A layer never keeps a camera or a clock of its own and never touches the engine: only its public RHI and Renderer3D.
#include "Rocks.h"
#include "engine/gfx/Gfx.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <vector>

namespace genesis::world {

/// Empties a list and gives its memory back: `list={}` keeps all of it.
template<class T> void drain(T& list) { T().swap(list); }
using planet::Vec;

/// The searchlight, a torch in the hand: it shines from beside the eye where the camera looks. A bright middle, a wide faint rim that ends nowhere, paler with the way;
/// it does not reach the ground from orbit. Metres from the eye along the axes of the scene, the same for every body; colour zero: out.
/// The spot is round about the look, for the shape of the beam counts from the eye: from a lamp beside it the ground at one's feet would cut the cone aslant.
/// Shadows and the relief of things come from the lamp itself. Shaders take it from the block of the air (torchLight()), a layer with a block of its own from pack().
struct Torch {
    using float3=aiverse::render::float3; using float4=aiverse::render::float4;
    float3 colour{0,0,0}, at{0,0,0}, to{0,0,-1}, aim{0,0,-1};       // the light on a white wall at `reach`; the lamp and the way it looks; the middle of the spot from the eye
    float reach=1, loss=0;                                          // metres it is set for; what the air takes of it in a metre
    float3 spot{0,0,0}; float round=1, back=0, grey=.1f;            // the lit ground, which throws light at what stands around: its middle, radius, how bright it is; share of light it gives back
    bool on() const { return colour.x>0; }
    static constexpr double kNear=6000, kHalf=600, kWide=.62;       // metres: offered from here down, the light is some 60 % there; tangent of half the opening of its shadow map
    /// How bright the spot is for an eye that opens in the dark, so many metres away: paler with the height, nothing from twice kNear.
    static double pale(double r) { const double k=std::clamp(2-r/kNear,0.,1.); return std::pow(1+r*r/(kHalf*kHalf),-.75)*k*k*(3-2*k); }
    /// The same as torchCone() and torchFade() below: tangent of the angle from the middle, squared; metres from the lamp.
    static double cone(double tan2) { return .8*std::exp(-25*tan2)+.2*std::exp(-5*tan2); }
    double fade(double d) const { return 1.5*reach*reach/(d*d+.5*reach*reach)*std::exp(-loss*d); }
    /// Share of the light at a place, metres from the eye.
    double beam(float3 p) const { using namespace aiverse::render; const double c=dot(normalize(p),aim); return c>.05 ? cone(1/(c*c)-1)*fade(length(p-at)) : 0; }
    /// The four vectors aTorch, aTorchAt, aTorchTo, aTorchSpot of a shader. axis: turns a direction of the scene into the axes of that shader.
    template<class Axis> void pack(float4 out[4], const Axis& axis) const {
        const auto a=axis(at), t=axis(aim), s=axis(spot); const auto put=[](const auto& v, float w) { return float4{float(v.x),float(v.y),float(v.z),w}; };
        out[0]=put(colour,loss); out[1]=put(a,reach); out[2]=put(t,round); out[3]=put(s,back);
    }
};

/// Stars, dots and lines are as wide on the screen whatever part of its pixels is drawn (a phone draws fewer while its card is busy).
struct Dot {
    static inline double part=1;        // height of what is drawn, of that of the canvas; World sets it for each picture
    /// Pixels of a picture `height` high that a dot takes: one of the screen, more where the screen is large.
    static double size(double height) { return std::max(1.,height/part/1080)*part; }
};

/// The water round the eye. sight: metres until a diver sees nothing any more, tens in clear water, less than one in thick silt; 0: nobody measured it, the sea
/// goes by its own rule. color: of deep water seen from above, linear. silt, algae, peat: what is in it, 0..1.
struct WaterAt { double sight=0; float color[3]{0,0,0}; double silt=0, algae=0, peat=0; };

/// Everything stands in one scene at its true size and place: the Sun, planets, moons, rings, craft. A frame shows it to a
/// layer from one body. Scene floats count from the eye: scene = turn * (point - eye) / unit, +Y is up at the camera.
/// Depth reaches from millimetres to the far planets because every vertex shader ends with place() of kPlaceGlsl.
struct Frame {
    int body=0;                 // index in the scene; layers are asked once for every body large enough to matter
    Vec eye;                    // metres from the body's centre, its own turning axes
    Vec turn[3];                // rows: the scene's x, y, z in the body's axes
    double unit=1;              // metres in one scene unit, small near things
    double radius=1;            // of the body, m
    double altitude=0;          // of the eye above the ground, m; below zero under water and inside a giant
    double pixels=0;            // radius of the body on the screen
    aiverse::render::Camera camera;     // stands at the scene's zero
    aiverse::render::float3 sun{0,1,0}, sunColor{1,1,1}; // scene axes; linear, at the top of the air
    /// The other suns of this sky, where a planet goes round two or three (Suns.h). way, colour: as sun and sunColor; wide: angular radius;
    /// power: share of the light that comes through, below one behind another body; body: its number.
    struct More { aiverse::render::float3 way{0,1,0}, colour{0,0,0}; double wide=0, power=1; int body=-1; bool planet=false; };      // planet: a lit planet, no disc of a star is drawn for it
    More more[2]; int moreCount=0;
    Torch torch;
    WaterAt water;              // of the body at hand, near its surface
    double seconds=0, julianDay=0;
    float dt=0;
    int width=1, height=1;      // pixels of the scene
    /// Depth of the ground, half the size, drawn before prepare(); same projection as the camera (no jitter), warped by place().
    aiverse::gfx::TextureHandle groundDepth{};
    /// Drawn with it: rgb the ground's own linear reflectance without light, a its height over the sea in metres, the sea bed
    /// negative and dry, 60000 where there is no ground. RGBA16F, so far below a metre only near the shore.
    aiverse::gfx::TextureHandle groundSheet{};
    aiverse::gfx::TextureHandle groundMarks{};  // RGBA8: r small floating ice, g trees, on the bed of a sea silt in the water, b snow
    int groundWidth=1, groundHeight=1;
    aiverse::render::mat4 sunClip{};            // scene to the clip of the sun's shadow map, for shadow()
    /// Which of the nested maps shadow() draws into (Shade.h): a square column along the sun's rays, metres from the eye. By default it holds everything.
    struct Column {
        int level=0; double half=1e300, texel=0, cx=0, cy=0; Vec x, y;
        bool lamp=false; Vec to;        // the map of the searchlight instead: one, seen from the lamp, which looks along `to` (axes of the body)
        /// pages: a piece of the engine's virtual shadow maps, kept while it is seen and nothing in it changes: draw what stands still and
        /// tell of every change in casts(). moving: only what moves, drawn every frame over the kept piece.
        /// apart: the same for one of the nested maps that is not drawn every frame: once what stands still, and what moves in every frame over a copy of it.
        bool pages=false, moving=false, apart=false;
        bool still() const { return !moving; }
        bool moves() const { return moving || !(pages || apart); }
        bool meets(Vec p, double r) const { return half>1e299 || (std::fabs(planet::dot(x,p)-cx)<half+r && std::fabs(planet::dot(y,p)-cy)<half+r); }
    } column;
    /// The shadows of this frame are kept from one to the next: what stands near throws one, whether it is in the picture or not, as long as its tile is.
    bool kept=false;
    /// The nested maps that will be drawn this frame, known before prepare(): a layer with many bodies sorts them by map there.
    Column maps[4]; int mapCount=0;

    /// Does a thing `metres` in size at a place of the scene throw its shadow into the map that is drawn now, and is it more than a dot there?
    bool falls(const float* scene, double metres) const { return column.half>1e299 || (metres>column.texel*.75 && column.meets(toBodyAxis({scene[0],scene[1],scene[2]})*unit,metres)); }
    /// How much a ball (metres from the body's centre) is needed now: 1 in the picture or a fifth of its width beside it, .35 out of it but so near
    /// that a turn of the head shows it, 0 not at all. Fine details load where it is above 0 and go once it has been 0 for kIdle seconds and
    /// something coarser stands in their place, so a look aside and back loads nothing anew. The coarse ones never go for this reason.
    double needed(Vec at, double r) const {
        const auto c=toScene(at); const auto v=camera.view(); const double s=r/unit, x=std::fabs(v.at(0,0)*c.x+v.at(0,1)*c.y+v.at(0,2)*c.z), y=std::fabs(v.at(1,0)*c.x+v.at(1,1)*c.y+v.at(1,2)*c.z), z=-(v.at(2,0)*c.x+v.at(2,1)*c.y+v.at(2,2)*c.z);
        const double t=std::tan(camera.fovY*.5)*1.2, tx=t*width/height*(1+std::fabs(camera.lensShift.x)), ty=t*(1+std::fabs(camera.lensShift.y));
        if (z>-s && x<z*tx+s*std::sqrt(1+tx*tx) && y<z*ty+s*std::sqrt(1+ty*ty)) return 1;
        return planet::length(at-eye)-r<150 ? .35 : 0;
    }
    static constexpr double kIdle=12;

    aiverse::render::float3 toScene(Vec body) const {
        const Vec d=body-eye;
        return {float(planet::dot(turn[0],d)/unit),float(planet::dot(turn[1],d)/unit),float(planet::dot(turn[2],d)/unit)};
    }
    Vec toBodyAxis(aiverse::render::float3 v) const { return turn[0]*double(v.x)+turn[1]*double(v.y)+turn[2]*double(v.z); }
    aiverse::render::float3 toSceneAxis(Vec v) const { return {float(planet::dot(turn[0],v)),float(planet::dot(turn[1],v)),float(planet::dot(turn[2],v))}; }
};

/// Up to kPlain scene units a point keeps its place. Farther it slides along its own ray, so the picture is the same and only
/// the depth is squeezed: a logarithm of the distance. unplace() turns a distance read from the depth back into the true one.
inline constexpr float kNear=.2f, kPlain=50.f, kFar=2200.f;
inline constexpr const char* kPlaceGlsl=
    "vec3 place(vec3 p) { float d=length(p); return d>50.0 ? p*(50.0*(1.0+log(d/50.0))/d) : p; }\n"
    "float unplace(float d) { return d>50.0 ? 50.0*exp(d/50.0-1.0) : d; }\n";

/// Colours of living light, for shaders with and without the block of the air.
/// Block U2 of every shader that has the air. aSize: radius, top of the air, scale heights.
#define GENESIS_LIFE_TONE "vec3 lifeTone(float k) { return mix(mix(vec3(0.05,0.16,0.95),vec3(0.03,0.48,0.88),smoothstep(0.05,0.30,k)),vec3(0.10,0.86,0.40),smoothstep(0.55,0.92,k)); }\n"
inline constexpr const char* kLifeTone=GENESIS_LIFE_TONE;
inline constexpr const char* kAirBlock="layout(std140) uniform U2 { vec4 aSize,aRay,aHaze,aLost,aOzone,aSun,aEye,aTo,aTorch,aTorchAt,aTorchTo,aTorchSpot,aSeason,aRoofX,aRoofY,aRoof,aRoofMap,aPixel[3],aMist,aFall,aTint,aHot,aDust,aWhirl[9],aCave,aLife,aWet,aDrop,aFoot[2]; };\n"
    // The time of the year where the eye is (planet/Season.h): snow 0..1, withered grass -1..1, fallen leaves, yellow ones. snowed(): a thing of colour c under it.
    // The weather there (Rain.h). aMist: loss of light in fog or dust at the ground, 1/m, the eye over the ground, m, the height the fog thins out in, share of the
    // day under the clouds. aFall: loss of light in what falls, 1/m, how wet the ground is, fresh snow on it, metres up to the cloud. aTint: colour of the fog,
    // light of a lightning. aHot: the glow of an air so thick and hot that it is never quite dark under it. aDust: diamond dust (Crystals.h). aWhirl: whirlpools of the sea (Whirl.h). wetted(): water fills the pores of a thing, and more light stays in them.
    // aLife: the light living things give at night: its strength, how much of the star's light an eclipse leaves, seconds, how much of the dark another light
    // in the sky takes. lifeDark(): what of it is seen where the star stands at mu; lifeTone(): its colour, from the blue of the sea to the green of fungi.
    "float lifeDark(float mu) { return aLife.x<=0.0 ? 0.0 : aLife.x*(1.0-smoothstep(-0.16,0.05,mu)*aLife.y)*(1.0-aLife.w); }\n"
    GENESIS_LIFE_TONE
    "vec3 wetted(vec3 c) { return c*mix(vec3(1.0),vec3(0.50,0.52,0.56),aFall.y); }\n"
    // Out of planet/Wetness.h, nothing on a dry day. aWet: share of the leaves, of stone and roofs, of hair under water, white frost on leaves; aDrop: millimetres from drop to drop on a leaf, frost on roofs.
    // stoned(): a hard thing in the open, which water spreads over as a film; dewed(): leaves from too far to see a drop; filmed(): how rough a thing is under that film. drops(): drops on a leaf that water does not
    // spread over, up to the angle where they stand on it: .x how much of the pixel is under one, .yz the slope of their skin, millimetres over millimetres. p, px: place and width of the pixel in millimetres.
    "vec3 stoned(vec3 c,float up) { c*=mix(vec3(1.0),vec3(0.50,0.52,0.56),aWet.y*(0.35+0.65*up)); return aDrop.y>0.0 ? mix(c,vec3(0.72,0.76,0.80),0.6*aDrop.y*up) : c; }\n"
    "float filmed(float rough,float up) { return mix(rough,min(rough,0.22),aWet.y*smoothstep(0.1,0.9,up)); }\n"
    "vec3 dewed(vec3 c) { return mix(c*mix(vec3(1.0),vec3(0.80,0.82,0.82),aWet.x),vec3(0.62,0.66,0.70),0.6*aWet.w); }\n"
    "vec3 drops(vec2 p,float px,int s) { float gap=aDrop.x, k=aWet.x; if(k<=0.0) return vec3(0.0); float seen=1.0-smoothstep(0.10,0.30,px/gap); if(seen<=0.0) return vec3(0.45*k,0.0,0.0); p/=gap; vec2 f=floor(p-0.5); vec3 o=vec3(0.45*k*(1.0-seen),0.0,0.0);\n"
    "  for(int i=0;i<4;++i) { ivec2 c=ivec2(f)+ivec2(i&1,i>>1); uint h=uint(c.x)*0x9E3779B1u^uint(c.y)*0x85EBCA77u^uint(s)*0xC2B2AE3Du; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; h^=h>>15; vec4 q=vec4(uvec4(h,h>>8,h>>16,h>>24)&255u)/255.0;\n"
    "    float r=(0.16+0.36*q.w*q.w)*pow(k,0.4)*step(q.z,0.35+0.6*k); vec2 d=p-vec2(c)-0.25-0.5*q.xy; float e=length(d*vec2(1.12,0.92))/max(r,1e-4); if(e<1.0) { o.x=max(o.x,seen*(1.0-smoothstep(1.0-min(2.0*px/(gap*r),0.6),1.0,e))); o.yz=-d/max(r,1e-4)*1.25/sqrt(max(1.0-0.80*e*e,0.05))*seen; } } return o; }\n"
    "vec3 snowed(vec3 c,vec3 n,vec3 up,float share) { c=stoned(c,clamp(dot(n,up),0.0,1.0)); return aSeason.x>0.0 ? mix(c,vec3(0.80,0.83,0.87),clamp(aSeason.x*1.3*share*smoothstep(0.45,0.8,dot(n,up)),0.0,1.0)) : c; }\n";

// The searchlight, block fields aTorch, aTorchAt, aTorchTo, aTorchSpot (Torch above). p: metres from the eye, all in the axes of the block.
// torchLight(p,n): what a white wall facing n gives back, to stand beside airSun()/pi; torchShine(): its glint; torchBack(): what comes back from the lit ground,
// where no shadow of the lamp counts. With the lamp at the eye rough ground shows
// its lit faces only, and the drawn relief knows of no face that hides another: a normal that looks past the eye is bent back to it. Out: nothing but one comparison. Shadows: torchShade() of Shade.h, for shaders that have it.
inline constexpr const char* kTorchGlsl=R"(
float torchCone(vec3 p){ float c=dot(normalize(p),aTorchTo.xyz); if(c<=.05) return 0.; c=1./(c*c)-1.; return .8*exp(-25.*c)+.2*exp(-5.*c); }
float torchFade(float d2){ float r=aTorchAt.w*aTorchAt.w; return 1.5*r/(d2+.5*r)*exp(-aTorch.w*sqrt(d2)); }
float torchBeam(vec3 p){ vec3 v=aTorchAt.xyz-p; return torchCone(p)*torchFade(dot(v,v)); }
vec3 torchLight(vec3 p,vec3 n){ if(aTorch.x<=0.) return vec3(0.); vec3 v=normalize(p); n=normalize(n-v*max(dot(n,v)+.28,0.)); return aTorch.rgb*(torchBeam(p)*max(dot(n,normalize(aTorchAt.xyz-p)),0.)); }
vec3 torchBack(vec3 p,vec3 n){ if(aTorchSpot.w<=0.) return vec3(0.); vec3 v=aTorchSpot.xyz-p; float d=dot(v,v), r=aTorchTo.w*aTorchTo.w; return aTorch.rgb*(aTorchSpot.w*r/(d+r)*max(dot(n,v)*inversesqrt(d+r*.04)+.3,0.)*.77); }
vec3 torchShine(vec3 p,vec3 n,float sharp){ if(aTorch.x<=0.) return vec3(0.); vec3 v=-normalize(p), h=normalize(v+normalize(aTorchAt.xyz-p)); return aTorch.rgb*(torchBeam(p)*(.02+.98*pow(1.-max(dot(v,h),0.),5.))*(sharp+8.)*.125*pow(max(dot(n,h),0.),sharp)); }
)";

/// What a layer tells the kept pieces of the sun's shadow. Balls: metres from the body's centre, its axes.
struct Casts {
    struct Ball { Vec at; double radius; };
    std::vector<Ball> changed, moving;      // came, went or became different; moves now, with everything it can throw a shadow from
};
/// Which tiles of things have told of themselves: a tile tells again when it comes back into sight or the eye has gone `step` since,
/// for what it throws depends on how far it is.
class CastLog {
public:
    /// ball: where it stands, if sweep() is to say where something has gone.
    bool tell(std::uint64_t key, Vec eye, double step=1e300, Casts::Ball ball={}) {
        auto [i,fresh]=told_.try_emplace(key,Told{eye,ball,turn_,false}); auto& t=i->second; t.turn=turn_;
        if (!fresh && !t.again && planet::length(eye-t.eye)<=step) return false;
        t.eye=eye; t.ball=ball; t.again=false; return true;
    }
    void again(std::uint64_t key) { if (const auto i=told_.find(key); i!=told_.end()) i->second.again=true; }
    /// After all of a frame. gone: gets the balls of what has not told of itself this time: a coarse tile stood higher than the fine ones that
    /// came in its place, so its shadow lay where theirs never do.
    void sweep(std::vector<Casts::Ball>* gone=nullptr) {
        for (auto i=told_.begin();i!=told_.end();) { if (i->second.turn==turn_) { ++i; continue; } if (gone && i->second.ball.radius>0) gone->push_back(i->second.ball); i=told_.erase(i); }
        ++turn_;
    }
private:
    struct Told { Vec eye; Casts::Ball ball; unsigned turn; bool again; };
    std::unordered_map<std::uint64_t,Told> told_; unsigned turn_=0;
};

/// A tile of things a layer asks the workers for: trees, stones, houses. Heavier ones go first.
struct Want { int body=0; planet::Tile tile; double weight=0; };

/// Called in this order; each may do nothing. Colours are linear HDR through rtsEncodeScene().
class Layer {
public:
    virtual ~Layer()=default;
    virtual const char* name() const=0;
    virtual bool init(aiverse::gfx::Device&) { return true; }
    /// What this layer's file on the page holds (world.js, LAYER_FILES), once. False: broken.
    virtual bool file(aiverse::gfx::Device&, const std::uint8_t* /*bytes*/, std::size_t /*size*/) { return false; }
    /// The body is far behind: whatever only a near look needs, and can be brought again, goes. Not called while the body is in view.
    virtual void rest(aiverse::gfx::Device&, int /*body*/) {}
    virtual void prepare(aiverse::gfx::Device&, const Frame&) {}    // no pass is open: own targets, sheets, marches
    /// Before the engine begins its frame: a layer the eye is close to may set the light of the models and the box of the sun's map.
    virtual void light(aiverse::render::Renderer3D&, const Frame&) {}
    /// After prepare(): tiles still missing. The worker answers with the function of kGrow in Worker.cpp under this layer's name().
    /// Ask again every frame until give() comes: once for a tile, with no bytes where nothing grows.
    virtual void wants(std::vector<Want>&) {}
    /// The same for the end of a flight: `there` is the picture the camera will have, with the look along -z. Called in every picture of the way, after prepare(),
    /// so that what stands at the place is on its way before the camera is. What is here already is kept, nothing that is drawn now changes. Returns how many tiles
    /// the place has in all; those pushed are the ones it lacks.
    virtual int ahead(aiverse::gfx::Device&, const Frame& /*there*/, std::vector<Want>&) { return 0; }
    /// A tile that was asked for will not come: nobody needed it any more. Only a layer that remembers what it asked for has to do something.
    virtual void lost(int, const planet::Tile&) {}
    virtual void give(aiverse::gfx::Device&, int /*body*/, const planet::Tile&, const std::uint8_t* /*bytes*/, std::size_t /*size*/) {}
    /// The ground of a body has other heights now, all of it or (`tile`, one that give() brought) only there: its maps came in full after the first
    /// picture, or its measured heights after all. What was laid on the old ground is asked for once more.
    virtual void again(int /*body*/, const planet::Tile* /*tile*/) {}
    /// Models of the engine for this frame: drawModel(). Its shaders do not know place(): a model farther than kPlain units goes
    /// in squeezed towards the eye as a whole.
    virtual void submit(aiverse::render::Renderer3D&, const Frame&) {}
    /// Inside the pass of groundSheet, groundMarks and groundDepth, after the ground: what the water has to refract, such as the lower part
    /// of an iceberg. Pipelines: RGBA16F and RGBA8, depth. clip: scene to clip, for place().
    virtual void sheet(aiverse::gfx::Device&, const Frame&, const aiverse::render::mat4& /*clip*/) {}
    virtual void shadow(aiverse::gfx::Device&, const Frame&) {}     // for every map of the sun, see Frame::column
    /// After prepare(), only with Frame::kept: what changed since the last frame and what moves.
    virtual void casts(const Frame&, Casts&) {}
    /// After prepare(), every frame with shadows: balls round what moves and throws one, metres from the body's centre. shadow() draws it only where Column::moves().
    virtual void movers(const Frame&, std::vector<Casts::Ball>&) const {}
    virtual void opaque(aiverse::gfx::Device&, const Frame&) {}     // main pass, depth written
    virtual void blend(aiverse::gfx::Device&, const Frame&) {}      // main pass after all opaque, premultiplied, far to near
    /// Shaders of the opaque pass so long that their first drawing holds the picture. While the planet is looked at from afar and nothing moves the
    /// scene draws each once with nothing to see: dress() sets the k-th and its pictures, false: not possible yet.
    virtual void heavy(std::vector<aiverse::gfx::PipelineHandle>&) const {}
    /// A system with several suns has come, or is left: shaders whose light has to know of them are made anew (Suns.h). False: broken.
    virtual bool suns(aiverse::gfx::Device&) { return true; }
    virtual bool dress(aiverse::gfx::Device&, const Frame&, std::size_t /*k*/) { return false; }
    /// Metres from the eye to the nearest thing the camera may come close to: the near plane follows it as it follows the ground.
    virtual double nearest(int /*body*/, Vec /*eye*/, double /*julianDay*/) { return 1e300; }
    /// Metres from the eye, in the body's axes, to the nearest leaf, blade or stone, from where they stood in the last picture; a little less is
    /// allowed, more is not: whatever is nearer than a fifth of it the near plane cuts. Asked before prepare() for the body under the eye.
    virtual double brush(int /*body*/, Vec /*eye*/, double /*seconds*/) const { return 1e300; }
    /// Metres from the eye along `dir` to the first thing of this layer the camera may come to and must not go through, body axes; below zero: none within `far`.
    virtual double solidHit(int /*body*/, Vec /*eye*/, Vec /*dir*/, double /*far*/) const { return -1; }
    /// What of this layer an animal has to go round, within `reach` metres of a place `at` and at least `least` metres over the ground, added to the list.
    virtual void stands(int /*body*/, Vec /*at*/, double /*reach*/, double /*least*/, std::vector<Boulder>&) const {}
    /// True: submit() is called for this body also when the body itself is out of sight, its craft may not be.
    virtual bool roams(int /*body*/) const { return false; }
    /// The one body this layer belongs to, -1: any. Out of its sight the layer still holds the numbers of the last time, and nobody asks for them.
    virtual int host() const { return -1; }
    /// Share of the detail this view needs that is ready, 0..1; the page's indicator shows the least of all layers.
    virtual double ready() const { return 1; }
    virtual void shutdown(aiverse::gfx::Device&) {}
};

} // namespace genesis::world

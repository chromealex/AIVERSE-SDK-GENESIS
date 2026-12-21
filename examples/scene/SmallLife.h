// Drawing the backdrop of a place (src/Backdrop.h): swarms over the land and in the sea, the
// swimmers of the deep zones, reefs and vents, and the water as a camera below the surface sees it.
//
// Presentation only: it reads the map, the calendar and the clock and stores nothing, so a frame of
// one moment looks the same on every machine and a network session need not know about it.
//
// A midge is 2 mm long: at 10 m that is a fifth of a pixel. The eye still sees the cloud, so a mote
// is drawn at least `kMinPx` wide (beating wings `kWingPx`, a light, which glares, `kGlowPx`): a rule of display, not a
// size. Sizes in reach of the camera are the model's own.
//
// Limitations: one low-poly shape per kind of swarm; swarms react to nobody; the sea surface stays
// one flat plane, so plankton does not colour it from above.
#pragma once
#include "Backdrop.h"
#include "Living.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace aiverse::genesis::scene {

class SmallLife {
public:
    using float3=render::float3;
    using float4=render::float4;
    using mat4=render::mat4;
    struct Stats { int motes=0, lights=0, dwellers=0, stands=0; };
    // How much is drawn, by quality profile.
    struct Budget { int motes=900, dwellers=90, stands=160; float moteM=26, seaM=42; I quality=1000; };
    static constexpr float kMinPx=1.6f, kWingPx=4.f, kGlowPx=5.f, kDeepGlowPx=4.f;
    static constexpr int kPuffs=30;

    // height: the drawn ground in metres (the sea bed under water).
    void setup(gfx::Device& dev,backdrop::Backdrop drop,std::function<float(float,float)> height) {
        release(dev);
        drop_=std::move(drop);
        height_=std::move(height);
        const auto white=render::rgba(255,255,255);
        render::Material matte;
        matte.roughness=.8f;
        {   // a speck: long, low, pointed at both ends, 1 m along +X
            render::MeshBuilder b;
            b.color(white).transform(mat4::scale({.5f,.2f,.2f})).sphere({0,0,0},1,4,6);
            speck_=model(dev,"speck",b,matte);
        }
        {   // two wings of span 1 raised 45 degrees: scaling y and z turns them to any angle
            render::MeshBuilder b;
            b.color(render::rgba(60,50,45)).transform(mat4::scale({.22f,.03f,.03f})).sphere({0,0,0},1,4,6);
            b.transform({}).color(white);
            for (float s:{-1.f,1.f}) {
                const float3 r0{.12f,0,0}, r1{-.12f,0,0}, fore{.24f,.5f,.5f*s}, mid{-.02f,.42f,.42f*s}, hind{-.3f,.3f,.3f*s};
                for (const auto& t:std::array<std::array<float3,3>,3>{{{r0,fore,mid},{r0,mid,r1},{r1,mid,hind}}}) {
                    // Both faces: a wing is seen from above and below.
                    const auto n=render::normalize(render::cross(t[1]-t[0],t[2]-t[0]));
                    for (float side:{1.f,-1.f}) {
                        const auto a=b.addVertex(t[0],n*side,white), c=b.addVertex(t[1],n*side,white), d=b.addVertex(t[2],n*side,white);
                        if (side>0) b.addTriangle(a,c,d); else b.addTriangle(a,d,c);
                    }
                }
            }
            wings_=model(dev,"wings",b,matte);
        }
        {   // a branching colony 1 m tall: forks of tapering rods
            render::MeshBuilder b;
            b.color(white);
            const auto rod=[&](auto&& self,mat4 at,float len,float r,int depth) -> void {
                b.transform(at).cylinder({0,0,0},r,len,6,true,r*.7f);
                if (depth==0) { b.transform(at*mat4::translate({0,len,0})).sphere({0,0,0},r*.75f,4,6); return; }
                const int forks=depth==2 ? 6 : 4;
                for (int k=0;k<forks;++k)
                    self(self,at*mat4::translate({0,len*(.45f+.17f*float(k%4)),0})*mat4::rotateY(6.2831853f*(float(k)+.3f*float(depth))/float(forks))*mat4::rotateZ(.45f+.17f*float((k*2)%5)),
                         depth==2 ? .36f : .2f,r*.72f,depth-1);
            };
            rod(rod,{},.24f,.06f,2);
            branching_=model(dev,"coral-branching",b,matte);
        }
        {   // a massive colony: lobed domes
            render::MeshBuilder b;
            b.color(white);
            for (const auto& [x,z,r]:std::array<std::array<float,3>,4>{{{0,0,.75f},{.55f,.2f,.45f},{-.4f,.45f,.5f},{-.15f,-.55f,.42f}}})
                b.transform(mat4::translate({x,0,z})*mat4::scale({r,r*1.3f,r})).sphere({0,0,0},1,8,12);
            massive_=model(dev,"coral-massive",b,matte);
        }
        {   // a vent: leaning chimneys on a mound, 1 m tall
            render::MeshBuilder b;
            b.color(white).transform(mat4::scale({.7f,.16f,.7f})).sphere({0,0,0},1,8,18);
            for (const auto& [x,z,h,lean]:std::array<std::array<float,4>,3>{{{0,0,1.f,.04f},{.28f,.1f,.62f,-.12f},{-.2f,.22f,.75f,.1f}}})
                b.transform(mat4::translate({x,0,z})*mat4::rotateZ(lean)).cylinder({0,0,0},.13f,h,14,true,.06f);
            vent_=model(dev,"vent",b,matte);
        }
        {
            render::MeshBuilder b;
            b.color(white).sphere({0,0,0},.5f,12,18);
            render::Material smoke=matte;
            smoke.transparent=true; smoke.castShadow=false;
            puff_=model(dev,"vent-smoke",b,smoke);
        }
        ready_=drop_.valid();
    }
    void release(gfx::Device& dev) {
        for (auto* m:{&speck_,&wings_,&branching_,&massive_,&vent_,&puff_}) free(dev,*m);
        for (auto& [k,m]:lights_) free(dev,m);
        lights_.clear();
        ready_=false;
    }
    bool ready() const { return ready_; }
    float halfM=0;   // half-size of the drawn ground when it has an edge (0: none): nothing is drawn past it
    const backdrop::Backdrop& backdrop() const { return drop_; }

    I heightMm(I x,I z) const { return I(std::lround(height_(float(x)*.001f,float(z)*.001f)*1000.f)); }
    // The water's light on the bed, as a display factor for vertex colours: never quite black, so
    // the relief of the dark zone still reads.
    float3 bed(float x,float z,float y) const {
        if (!ready_) return {1,1,1};
        const I ym=I(std::lround(y*1000.f));
        return shown(drop_.water(drop_.map().biome(I(std::lround(x*1000.f)),I(std::lround(z*1000.f)),ym),drop_.seaMm()-ym));
    }

    // Below the surface: light, colour and reach of the water at the eye. False above it.
    bool underwater(render::Lighting& l,float3 eye,float sea) {
        if (!ready_ || eye.y>=sea) return false;
        const float bedY=height_(eye.x,eye.z);
        // Over a shore the biome below the eye may be land by a hand's breadth: ask at the bed.
        const auto w=drop_.water(drop_.map().biome(I(eye.x*1000.f),I(eye.z*1000.f),I(std::min(bedY,sea-.05f)*1000.f)),I((sea-eye.y)*1000.f));
        const float3 c=shown(w);
        const float light=lightAtEye_=float(w.lightPermille)*.001f;
        const float3 blue{.05f,.3f,.42f};
        // What stands on the bed already wears the colour its depth leaves (bed()): the light only dims.
        l.sunIntensity*=.12f+.7f*light;
        const float3 glow{std::max(blue.x*c.x*(.4f+light),.0015f),std::max(blue.y*c.y*(.4f+light),.007f),std::max(blue.z*c.z*(.4f+light),.016f)};
        const float even=(glow.x+glow.y+glow.z)*.33f;
        l.skyColor=glow*.8f+float3{1,1,1}*std::max(even,.05f); l.groundColor=l.skyColor*.45f;
        l.fogColor=glow;
        // Clear water shows about 30 m by day. In the dark there is no daylight to veil the view, and
        // the only things to see are lights, which carry as far.
        l.fogDensity=3.f/(light>.02f ? 14.f+18.f*light : 40.f);
        l.shadowSoftness*=4;
        return true;
    }

    // A diver's lamp at the eye where daylight has gone: a cone of a few metres. After beginScene().
    void lamp(render::Renderer3D& r,float3 eye,float3 dir) const {
        const float dark=std::clamp(1.f-lightAtEye_*4.f,0.f,1.f);
        if (!ready_ || dark<=0) return;
        render::PointLight l;
        l.pos=eye; l.dir=dir; l.radius=16;
        l.color={.85f,.95f,1};
        l.intensity=80*dark;
        l.cosInner=.93f; l.cosOuter=.74f;
        l.groundY=height_(eye.x,eye.z);
        l.priority=10; l.key=0x6c616d70;
        r.lights.add(l);
    }

    // The swimmers of the deep zones near the eye, for the caller to draw with its bodies; draw() adds
    // their lights. hourTenths as Microfauna.h `now`, t seconds.
    const std::vector<backdrop::Dweller>& dwellers(float3 eye,const Budget& q,I hourTenths,double t) {
        dwellers_.clear();
        if (!ready_ || q.dwellers<=0) return dwellers_;
        const I day=std::max<I>(drop_.atlas().planet.dayHours*10,1);
        drop_.dwellers(I(std::lround(eye.x*1000.f)),I(std::lround(eye.z*1000.f)),I(q.seaM*1000.f),((hourTenths%day)+day)%day*1000/day,
                       I(t*1000.),std::size_t(q.dwellers),[this](I x,I z) { return heightMm(x,z); },dwellers_);
        return dwellers_;
    }

    // Everything else near the eye. month as Landscape.h, focal: pixels per radian at the centre of the view.
    Stats draw(render::Renderer3D& r,gfx::Device& dev,float3 eye,float focal,const Budget& q,int month,I hourTenths,double t) {
        Stats st;
        if (!ready_) return st;
        const auto height=[this](I x,I z) { return heightMm(x,z); };
        const I ex=I(std::lround(eye.x*1000.f)), ez=I(std::lround(eye.z*1000.f)), ms=I(t*1000.);
        const float ground=height_(eye.x,eye.z), over=eye.y-std::max(ground,float(drop_.seaMm())*.001f);
        // Swarms fly within a few metres of the ground: a camera far above has none to show.
        if (over<q.moteM) drop_.motes(ex,ez,I(q.moteM*1000.f),month,hourTenths,ms,q.quality,std::size_t(q.motes),height,motes_);
        else motes_.clear();
        for (const auto& m:motes_) {
            if (outside(m.xMm,m.zMm)) continue;
            const float3 at{float(m.xMm)*.001f,float(m.yMm)*.001f,float(m.zMm)*.001f};
            const float d=std::max(render::length(at-eye),.05f), px=focal/d;
            const float size=float(m.sizeMm)*.001f;
            const float yaw=std::atan2(float(m.dzMm),float(m.dxMm));
            const mat4 place=mat4::translate(at)*mat4::rotateY(-yaw);
            render::ModelDraw o;
            o.flags=render::kDrawNoCastShadow;
            o.tint={float(m.color[0])*.001f,float(m.color[1])*.001f,float(m.color[2])*.001f,1};
            const bool winged=m.kind==micro::Kind::butterflies || m.kind==micro::Kind::moths;
            if (m.kind!=micro::Kind::seaSparkle) {   // a sparkle is only its light
                const float s=std::max(size,(winged ? kWingPx : kMinPx)/px);
                if (winged) {
                    // The model's wings stand at 45 degrees; y and z scale them to the beat's angle.
                    const float beat=std::sin(6.2831853f*(float(std::fmod(t*double(m.wingHz),1.))+float(m.salt%997)/997.f))*1.1f+.25f;
                    o.model=wings_.get();
                    o.world=place*mat4::scale({s,s*1.414f*std::sin(beat),s*1.414f*std::max(std::cos(beat),.05f)});
                } else {
                    o.model=speck_.get();
                    o.world=place*mat4::scale({s,s,s});
                }
                r.drawModel(o);
                ++st.motes;
            }
            if (m.glowPermille>0) {
                const float g=std::max(size,kGlowPx/px)*(.5f+.5f*float(m.glowPermille)*.001f);
                light(r,dev,m.glow,eye,at,g,focal,7);
                ++st.lights;
            }
        }
        // ---- the sea
        drop_.stands(ex,ez,I(q.seaM*1000.f),std::size_t(q.stands),height,stands_);
        for (const auto& s:stands_) {
            if (outside(s.xMm,s.zMm)) continue;
            const float3 at{float(s.xMm)*.001f,float(s.yMm)*.001f-.02f,float(s.zMm)*.001f};
            const float h=float(s.heightMm)*.001f;
            const float3 lit=bed(at.x,at.z,at.y);
            render::ModelDraw o;
            o.model=s.kind==backdrop::Growth::vent ? vent_.get() : s.kind==backdrop::Growth::massive ? massive_.get() : branching_.get();
            o.world=mat4::translate(at)*mat4::rotateY(float(s.yaw4096)*6.2831853f/4096.f)*mat4::scale({h,h,h});
            o.tint={float(s.color[0])*.001f*lit.x,float(s.color[1])*.001f*lit.y,float(s.color[2])*.001f*lit.z,1};
            o.flags=render::kDrawNoCastShadow;
            r.drawModel(o);
            ++st.stands;
            if (s.kind!=backdrop::Growth::vent) continue;
            // Black smoke: a column of puffs that widens and thins as it rises.
            const float sea=float(drop_.seaMm())*.001f;
            for (int k=0;k<kPuffs;++k) {
                const float life=float(std::fmod(t*.12+double(k)/kPuffs,1.)), y=at.y+h+life*2.6f;
                if (y>sea-.3f) continue;
                const float w=h*(.18f+life*.8f+.05f*std::sin(float(k)*2.4f)), sway=std::sin(float(t)*.7f+life*5.f+float(s.yaw4096))*.25f*life;
                render::ModelDraw p;
                p.model=puff_.get();
                p.world=mat4::translate({at.x+sway,y,at.z+sway*.6f})*mat4::scale({w,w*1.2f,w});
                p.tint={.05f,.05f,.055f,.16f*(1-life)};
                p.flags=render::kDrawNoCastShadow|render::kDrawTransparent;
                r.drawModel(p);
            }
        }
        for (const auto& d:dwellers_) {
            ++st.dwellers;
            if (!d.glows) continue;
            // Photophores along the flank, blue-green: what water carries farthest.
            const float L=float(drop_.column(d.biome)->layers[std::size_t(d.layer)].plan.lengthMm)*float(d.sizePermille)*1e-6f;
            const float yaw=float(d.yaw4096)*6.2831853f/4096.f;
            const float3 at{float(d.xMm)*.001f,float(d.yMm)*.001f,float(d.zMm)*.001f}, along{std::cos(yaw),0,std::sin(yaw)};
            const float px=focal/std::max(render::length(at-eye),.05f);
            // On the flank that faces the eye: at the axis the body itself would hide them.
            const float3 out=render::normalize(eye-at)*(L*.3f)+float3{0,-L*.05f,0};
            const float pulse=.75f+.25f*std::sin(float(t)*1.3f+float(d.id%628)*.01f);
            for (float k:{-.25f,.02f,.28f}) {
                light(r,dev,{90,620,1000},eye,at+along*(k*L)+out,std::max(L*.035f,kDeepGlowPx/px)*pulse,focal,10);
                ++st.lights;
            }
        }
        return st;
    }

    // A deep swimmer as an animal of the living world, for the crowd painter: species is the swimmer's
    // index there, `form` the id its zone's body hangs on (RegionalForms.h seaBiome).
    living::Instance instance(const backdrop::Dweller& d,std::size_t species,int form,float3 eye,float focal,const std::array<float,4>& lodPx) const {
        living::Instance in;
        in.id=d.id;
        in.species=std::uint16_t(species);
        in.x=float(d.xMm)*.001f; in.y=float(d.yMm)*.001f; in.z=float(d.zMm)*.001f;
        in.yaw=float(d.yaw4096)*6.2831853f/4096.f;
        in.scale=float(d.sizePermille)*.001f;
        in.speed=float(d.speedMmS)*.001f;
        in.biome=form;
        const float L=float(drop_.column(d.biome)->layers[std::size_t(d.layer)].plan.lengthMm)*.001f*in.scale;
        in.px=L*focal/std::max(render::length(float3{in.x,in.y,in.z}-eye),.05f);
        in.lod=3;
        for (int k=0;k<4;++k) if (in.px>=lodPx[std::size_t(k)]) { in.lod=std::uint8_t(k); break; }
        return in;
    }

private:
    bool outside(I x,I z) const { return halfM>0 && (std::fabs(float(x))>halfM*1000.f || std::fabs(float(z))>halfM*1000.f); }
    using ModelPtr=std::unique_ptr<render::Model>;
    static ModelPtr model(gfx::Device& dev,const char* name,const render::MeshBuilder& b,const render::Material& m) {
        auto out=render::modelFromParts(std::string("small-")+name,{{"body",&b,m,{}}});
        if (out) render::uploadModel(dev,*out);
        return out;
    }
    static void free(gfx::Device& dev,ModelPtr& m) { if (m) render::releaseModel(dev,*m); m.reset(); }
    static float3 shown(const backdrop::Water& w) {
        const float k=.07f+.93f*float(w.lightPermille)*.001f;
        // Where daylight is gone the surface shows its own colour again, for a lamp to find: the
        // dark's own light is next to none (underwater()).
        const float dark=std::clamp(1.f-float(w.lightPermille)*.005f,0.f,1.f);
        return {std::max(k*float(w.color[0])*.001f,.02f+.38f*dark),std::max(k*float(w.color[1])*.001f,.05f+.45f*dark),std::max(k*float(w.color[2])*.001f,.1f+.45f*dark)};
    }
    // One light of a glow colour: the colour is the material's emission, so each has its own model.
    void light(render::Renderer3D& r,gfx::Device& dev,const std::array<I,3>& c,float3 eye,float3 at,float size,float focal,float glarePx) {
        const float d=std::max(render::length(at-eye),.05f), px=focal/d;
        auto& m=lights_[c];
        if (!m) {
            render::MeshBuilder b;
            b.color(render::rgba(255,255,255)).sphere({0,0,0},.5f,4,6);
            render::Material g;
            g.baseColor={0,0,0,1};
            g.emissive={float(c[0])*.001f,float(c[1])*.001f,float(c[2])*.001f};
            g.emissiveStrength=5;
            g.castShadow=false;
            m=model(dev,"light",b,g);
        }
        render::ModelDraw o;
        o.model=m.get();
        o.world=mat4::translate(at)*mat4::scale({size,size,size});
        o.flags=render::kDrawNoCastShadow|render::kDrawNoReceiveShadow;
        r.drawModel(o);
        // The glare around it, which the air or water between takes as it takes everything (the halo
        // pass knows no fog).
        r.lights.addHalo(at,std::max(size*2.2f,glarePx/px),{float(c[0]),float(c[1]),float(c[2])},.9f*std::exp(-r.lighting.fogDensity*d));
    }

    backdrop::Backdrop drop_;
    std::function<float(float,float)> height_;
    ModelPtr speck_, wings_, branching_, massive_, vent_, puff_;
    std::map<std::array<I,3>,ModelPtr> lights_;
    std::vector<backdrop::Mote> motes_;
    std::vector<backdrop::Dweller> dwellers_;
    std::vector<backdrop::Stand> stands_;
    float lightAtEye_=1;   // daylight left where the last underwater() looked
    bool ready_=false;
};

} // namespace aiverse::genesis::scene

// genesis_wild: drawing the realm (src/Realm.h) — weather, fire, floods, villages and their people.
//
// Presentation only: what it draws is read from the realm each frame; nothing here feeds back.
//   sky       cloud cover, wind and haze into PRISMA's physical sky; sunlight, ambient and fog
//             follow the cloud, the visibility and the ash of an eruption
//   rain/snow streaks (rain) or flakes (snow) in a box that travels with the camera, drawn as a
//             few pre-built sheets scrolled with time and tilted by the wind
//   lightning a bright jagged bolt and a flash of light for a moment after each strike
//   fire      flames (emissive cones that flicker) and smoke on the burning cells nearest the
//             camera, dark scorch on the burnt ones
//   flood     the sea plane rises by the flood water
//   villages  huts of the people's own shelter (cone, dome or low box), hearth fire, fields,
//             granary, pen, totem and palisade; villagers as the humanoid figure or a small
//             capsule, tinted with the people's colour
#pragma once
#include "Player.h"
#include "Realm.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/PhysicalSky.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::scene {

class RealmView {
public:
    using float3=render::float3;
    using float4=render::float4;
    using mat4=render::mat4;

    void build(gfx::Device& dev,const sapience::Mind& mind) {
        release(dev);
        // Rain: 900 streaks in a 40 x 24 x 40 m box; snow: 700 flakes.
        auto sheet=[&](int n,float3 size,bool snow) {
            render::MeshBuilder b;
            b.color(render::rgba(255,255,255));
            std::uint64_t h=snow ? 0x534e4f57ULL : 0x5241494eULL;
            for (int i=0;i<n;++i) {
                h=settlement::detail::mix(h+std::uint64_t(i));
                const float x=(float(h&0xffff)/65535.f-.5f)*size.x, y=float((h>>16)&0xffff)/65535.f*size.y, z=(float((h>>32)&0xffff)/65535.f-.5f)*size.z;
                if (snow) b.box({x,y,z},{.05f,.05f,.05f});
                else b.box({x,y,z},{.03f,.7f,.03f});
            }
            return b.upload(dev);
        };
        rain_=sheet(900,{40,24,40},false);
        snow_=sheet(700,{40,24,40},true);
        render::MeshBuilder f; f.color(render::rgba(255,255,255)).cone({0,0,0},.5f,1.f,8);
        flame_=f.upload(dev);
        render::MeshBuilder s; s.color(render::rgba(255,255,255)).sphere({0,0,0},.5f,6,8);
        puff_=s.upload(dev);
        render::MeshBuilder q; q.color(render::rgba(255,255,255)).disc({0,0,0},.5f,10);
        disc_=q.upload(dev);
        render::MeshBuilder bx; bx.color(render::rgba(255,255,255)).box({0,.5f,0},{1,1,1});
        box_=bx.upload(dev);
        render::MeshBuilder cy; cy.color(render::rgba(255,255,255)).cylinder({0,0,0},.5f,1.f,10,true);
        cylinder_=cy.upload(dev);
        render::MeshBuilder bolt;
        bolt.color(render::rgba(255,255,255));
        float x=0, z=0;
        for (int k=0;k<14;++k) {
            const float y0=180.f-float(k)*13.f;
            const float nx=x+float(int(k*37%11)-5)*1.4f, nz=z+float(int(k*53%9)-4)*1.4f;
            bolt.box({(x+nx)*.5f,y0-6.5f,(z+nz)*.5f},{.35f,13.5f,.35f});
            x=nx; z=nz;
        }
        bolt_=bolt.upload(dev);
        render::MeshBuilder cap; cap.color(render::rgba(255,255,255)).cylinder({0,0,0},.22f,1.25f,10,true,.2f).sphere({0,1.5f,0},.16f,6,8);
        folkMesh_=cap.upload(dev);
        // The people's look.
        const auto& c=mind.body.color;
        skin_={float(c[0])/1000.f,float(c[1])/1000.f,float(c[2])/1000.f,1};
        if (skin_.x+skin_.y+skin_.z<.05f) skin_={.55f,.42f,.32f,1};
        shelter_=mind.culture.shelter;
        material_=mind.culture.shelterMaterial;
        built_=true;
    }
    void release(gfx::Device& dev) {
        for (auto* m:{&rain_,&snow_,&flame_,&puff_,&disc_,&box_,&cylinder_,&bolt_,&folkMesh_}) {
            if (m->vb.valid()) dev.destroyBuffer(m->vb);
            if (m->ib.valid()) dev.destroyBuffer(m->ib);
            *m={};
        }
        built_=false;
    }

    // The base lighting (as the scene set it) bent by the weather; call every frame.
    void light(render::Lighting& l,const render::Lighting& base,const weather::Now& n,float flash) const {
        l=base;
        const float light=float(n.lightPermille)*.001f;
        const float cloud=float(n.cloud)*.001f;
        // Overcast: little direct sun (soft or no shadows), the sky's light carries the scene.
        l.sunIntensity=base.sunIntensity*light*light;
        const float3 grey{.55f,.57f,.6f};
        const float k=std::clamp(cloud*.75f,0.f,.75f);
        l.skyColor=base.skyColor*(1-k)+grey*k*1.1f;
        l.groundColor=base.groundColor*(1-k*.5f);
        l.shadowSoftness=base.shadowSoftness*(1+cloud*6.f);
        l.fogColor=base.fogColor*(1-k)+grey*k;
        // Visibility to fog: 95 % hidden at the visibility distance.
        l.fogDensity=std::max(base.fogDensity,3.f/std::max(float(n.visibilityM),30.f));
        if (n.catastrophe.active && n.catastrophe.kind==history::Kind::eruption) {
            const float3 ash{.42f,.36f,.32f};
            l.fogColor=l.fogColor*.4f+ash*.6f; l.skyColor=l.skyColor*.5f+ash*.5f; l.sunColor={l.sunColor.x,l.sunColor.y*.8f,l.sunColor.z*.6f};
        }
        if (flash>0) { l.sunIntensity+=flash*2.5f; l.skyColor=l.skyColor+float3{.6f,.6f,.7f}*flash; }
    }
    // The physical sky's clouds and haze from the weather.
    void sky(render::PhysicalSkySettings& s,const render::PhysicalSkySettings& base,const weather::Now& n) const {
        s=base;
        s.coverage=std::clamp(float(n.cloud)*.001f*.9f+.05f,0.f,.98f);
        const float a=float(n.windTenths)*.1f*3.14159265f/180.f;
        const float v=float(n.windMmS)*.001f;
        s.windX=-std::sin(a)*v*3.f; s.windZ=-std::cos(a)*v*3.f;
        s.haze=base.haze+std::max(0.f,3.f/std::max(float(n.visibilityM),30.f)-.0002f)*.02f;
        if (n.catastrophe.active && n.catastrophe.kind==history::Kind::eruption) s.mieTint={.9f,.75f,.6f};
    }

    // Lightning: remember strikes for a flash.
    void strike(float x,float z,float y,double t) { bolts_.push_back({x,y,z,t}); }
    float flash(double t) const {
        float f=0;
        for (const auto& b:bolts_) if (t-b.t<.25) f=std::max(f,float(1-(t-b.t)/.25));
        return f;
    }

    struct Stats { int flames=0, smoke=0, scorch=0, huts=0, folk=0, drops=0; };

    Stats draw(render::Renderer3D& r,const realm::Realm& realm,float3 eye,double t,PlayerFigure* figure,float dt) {
        Stats st;
        if (!built_) return st;
        const auto& w=realm.world();
        const auto& n=realm.now();
        // ---- precipitation around the eye
        if (weather::wet(n.sky)) {
            const bool snow=n.sky==weather::Sky::snow || n.sky==weather::Sky::blizzard;
            const float fall=snow ? 1.2f : 9.f;
            const float a=float(n.windTenths)*.1f*3.14159265f/180.f, v=float(n.windMmS)*.001f;
            const float wx=-std::sin(a)*v, wz=-std::cos(a)*v;
            const float tilt=std::clamp(v/fall,0.f,1.2f);
            const int sheets=std::clamp(int(float(n.rainPermille)*.004f)+1,1,4);
            const float drift=float(std::fmod(t*double(fall),24.0));
            for (int k=0;k<sheets;++k) {
                const float ox=float(k%2)*13.f-6.f, oz=float(k/2)*13.f-6.f;
                for (int layer=0;layer<2;++layer) {
                    const float y=eye.y-12.f-drift+float(layer)*24.f;
                    mat4 m=mat4::translate({eye.x+ox+wx*drift*.1f,y,eye.z+oz+wz*drift*.1f});
                    if (!snow && tilt>.01f) m=m*mat4::rotateY(-std::atan2(wz,wx))*mat4::rotateZ(-tilt*.6f);
                    r.drawMesh(snow ? snow_ : rain_,m,snow ? float4{.95f,.96f,1,.85f} : float4{.78f,.82f,.9f,.55f},
                               render::kDrawTransparent|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow,0,snow ? .2f : 0.f);
                    ++st.drops;
                }
            }
        }
        // ---- lightning bolts
        bolts_.erase(std::remove_if(bolts_.begin(),bolts_.end(),[&](const Bolt& b){ return t-b.t>.4; }),bolts_.end());
        for (const auto& b:bolts_)
            r.drawMesh(bolt_,mat4::translate({b.x,b.y,b.z}),{.9f,.92f,1,1},render::kDrawUnlit|render::kDrawNoCastShadow,0,4.f);
        // ---- fire: nearest burning cells
        std::vector<std::pair<float,wildfire::Cell>> burning;
        realm.fire().eachBurning([&](const wildfire::Cell& c){
            const float x=float(realm.fire().centre(c.x))*.001f, z=float(realm.fire().centre(c.z))*.001f;
            const float d=(x-eye.x)*(x-eye.x)+(z-eye.z)*(z-eye.z);
            if (d<400.f*400.f) burning.push_back({d,c});
        });
        std::sort(burning.begin(),burning.end(),[](const auto& a,const auto& b){ return a.first<b.first; });
        if (burning.size()>360) burning.resize(360);
        const float cell=float(realm.fire().config().cellMm)*.001f;
        for (const auto& [d,c]:burning) {
            const float x=float(realm.fire().centre(c.x))*.001f, z=float(realm.fire().centre(c.z))*.001f;
            const float y=w.height(x,z);
            const std::uint64_t h=settlement::detail::mix(std::uint64_t(c.x)*31+std::uint64_t(c.z));
            const float fuel=float(c.fuel)*.001f;
            for (int k=0;k<3;++k) {
                const float ph=float((h>>(k*8))&255)/255.f*6.28f;
                const float flick=.75f+.25f*std::sin(float(t)*9.f+ph)+.1f*std::sin(float(t)*23.f+ph*2.f);
                const float hgt=(1.5f+fuel*5.f)*flick;
                const float ox=(float((h>>(k*12))&63)/63.f-.5f)*cell*.7f, oz=(float((h>>(k*12+6))&63)/63.f-.5f)*cell*.7f;
                // An orange outer flame and a short yellow core.
                r.drawMesh(flame_,mat4::translate({x+ox,y,z+oz})*mat4::scale({hgt*.45f,hgt,hgt*.45f}),{.95f,.32f+.12f*flick,.05f,.8f},
                           render::kDrawUnlit|render::kDrawTransparent|render::kDrawNoCastShadow,0,1.2f);
                r.drawMesh(flame_,mat4::translate({x+ox,y,z+oz})*mat4::scale({hgt*.25f,hgt*.55f,hgt*.25f}),{1,.8f,.3f,.9f},
                           render::kDrawUnlit|render::kDrawTransparent|render::kDrawNoCastShadow,0,1.6f);
                ++st.flames;
            }
            if (d<250.f*250.f && (h&1)==0) {
                for (int k=0;k<3;++k) {
                    const float life=float(std::fmod(t*.35+double(k)/3.+double(h&255)/255.,1.0));
                    const float s=2.f+life*7.f;
                    r.drawMesh(puff_,mat4::translate({x+life*3.f,y+3.f+life*22.f,z+life*2.f})*mat4::scale({s,s,s}),{.25f,.24f,.23f,.45f*(1-life)},
                               render::kDrawTransparent|render::kDrawNoCastShadow,0,0);
                    ++st.smoke;
                }
            }
        }
        // ---- scorch near the eye (sampled on the fire grid)
        const int span=int(90.f/cell);
        const I cx0=realm.fire().cellOf(I(eye.x*1000.f)), cz0=realm.fire().cellOf(I(eye.z*1000.f));
        for (int dz=-span;dz<=span && st.scorch<700;++dz) for (int dx=-span;dx<=span;++dx) {
            const I xm=realm.fire().centre(cx0+dx), zm=realm.fire().centre(cz0+dz);
            const float s=float(realm.fire().scorch(xm,zm,realm.ms()))*.001f;
            if (s<=.02f) continue;
            const float x=float(xm)*.001f, z=float(zm)*.001f;
            r.drawMesh(disc_,mat4::translate({x,w.height(x,z)+.08f,z})*mat4::scale({cell*1.25f,1,cell*1.25f}),{.07f,.06f,.05f,.7f*s},
                       render::kDrawTransparent|render::kDrawNoCastShadow,0,0);
            ++st.scorch;
        }
        // ---- villages
        const auto& folk=realm.people();
        // genesis_wild keeps its sun at one place in the sky: the villagers' day stays at noon.
        const float hour=.5f;
        for (const auto& v:folk.villages()) {
            if (v.abandoned) continue;
            const float vx=float(v.xMm)*.001f, vz=float(v.zMm)*.001f;
            if ((vx-eye.x)*(vx-eye.x)+(vz-eye.z)*(vz-eye.z)>700.f*700.f) continue;
            for (const auto& s:v.built) drawStructure(r,w,s,v,t,st);
            folkBuf_.clear();
            const float near=std::hypot(vx-eye.x,vz-eye.z);
            folk.folk(v.id,realm.ms(),I(hour*1000.f),near<150 ? 60 : near<350 ? 25 : 0,folkBuf_);
            for (const auto& f:folkBuf_) {
                const float y=w.height(f.x,f.z);
                const float k=f.child ? .6f : 1.f;
                const float4 tint=f.doing==settlement::Doing::attack ? float4{skin_.x*1.2f,skin_.y*.7f,skin_.z*.6f,1} : skin_;
                if (f.doing==settlement::Doing::sleep) continue;   // inside
                if (figure && figure->ready() && !f.child && std::hypot(f.x-eye.x,f.z-eye.z)<60.f) figure->draw(r,f.x,y,f.z,f.yaw,tint);
                else r.drawMesh(folkMesh_,mat4::translate({f.x,y,f.z})*mat4::rotateY(-f.yaw)*mat4::scale({k,k,k}),tint);
                ++st.folk;
            }
        }
        (void)dt;
        return st;
    }

private:
    struct Bolt { float x, y, z; double t; };
    float4 materialColour() const {
        switch (material_) {
            case sapience::Material::wood: return {.45f,.33f,.2f,1};
            case sapience::Material::fibre: return {.62f,.55f,.33f,1};
            case sapience::Material::bone: return {.85f,.82f,.72f,1};
            case sapience::Material::ice: return {.86f,.92f,.97f,1};
            case sapience::Material::clay: return {.62f,.42f,.3f,1};
            case sapience::Material::stone: return {.5f,.5f,.48f,1};
            default: return {.55f,.5f,.4f,1};
        }
    }
    void drawStructure(render::Renderer3D& r,const living::World& w,const settlement::Structure& s,const settlement::Village& v,double t,Stats& st) {
        const float x=float(s.xMm)*.001f, z=float(s.zMm)*.001f, y=w.height(x,z);
        const float wd=float(s.widthMm)*.001f, ht=float(s.heightMm)*.001f;
        const float yaw=float(s.yawMilliRad)*.001f;
        const float4 mat=materialColour();
        switch (s.kind) {
            case settlement::Build::hut: {
                using S=sapience::Shelter;
                if (shelter_==S::snowDome || shelter_==S::mudHouse || shelter_==S::pitHouse || shelter_==S::burrow || shelter_==S::rockDen)
                    r.drawMesh(puff_,mat4::translate({x,y,z})*mat4::scale({wd,ht*2.f,wd}),mat);
                else if (shelter_==S::windbreak)
                    r.drawMesh(box_,mat4::translate({x,y,z})*mat4::rotateY(-yaw)*mat4::scale({wd,ht,wd*.15f}),mat);
                else r.drawMesh(flame_,mat4::translate({x,y,z})*mat4::scale({wd,ht,wd}),mat);   // a cone of branches
                ++st.huts;
                break;
            }
            case settlement::Build::hearth: {
                r.drawMesh(cylinder_,mat4::translate({x,y,z})*mat4::scale({wd,ht,wd}),{.2f,.18f,.16f,1});
                if (v.era>=settlement::Era::fireKeeper) {
                    const float flick=.8f+.2f*std::sin(float(t)*11.f);
                    r.drawMesh(flame_,mat4::translate({x,y+ht,z})*mat4::scale({.6f*flick,1.3f*flick,.6f*flick}),{1,.55f,.12f,1},
                               render::kDrawUnlit|render::kDrawNoCastShadow,0,3.f);
                }
                break;
            }
            case settlement::Build::field:
                r.drawMesh(box_,mat4::translate({x,y-.1f,z})*mat4::rotateY(-yaw)*mat4::scale({wd,.25f,wd*.7f}),{.66f,.58f,.27f,1});
                break;
            case settlement::Build::granary:
                r.drawMesh(cylinder_,mat4::translate({x,y,z})*mat4::scale({wd,ht*.65f,wd}),mat);
                r.drawMesh(flame_,mat4::translate({x,y+ht*.65f,z})*mat4::scale({wd*1.2f,ht*.35f,wd*1.2f}),{.55f,.45f,.25f,1});
                break;
            case settlement::Build::pen:
            case settlement::Build::palisade: {
                const float R=s.kind==settlement::Build::pen ? wd*.5f : wd*.5f;
                const int posts=s.kind==settlement::Build::pen ? 16 : std::clamp(int(R*1.2f),24,140);
                const float cx=s.kind==settlement::Build::pen ? x : float(v.xMm)*.001f, cz=s.kind==settlement::Build::pen ? z : float(v.zMm)*.001f;
                for (int k=0;k<posts;++k) {
                    const float a=float(k)*6.2831853f/float(posts);
                    const float px=cx+std::cos(a)*R, pz=cz+std::sin(a)*R;
                    r.drawMesh(cylinder_,mat4::translate({px,w.height(px,pz),pz})*mat4::scale({.25f,ht,.25f}),mat);
                }
                break;
            }
            case settlement::Build::totem:
                r.drawMesh(cylinder_,mat4::translate({x,y,z})*mat4::scale({wd,ht,wd}),{.35f,.22f,.14f,1});
                r.drawMesh(puff_,mat4::translate({x,y+ht,z})*mat4::scale({wd*1.8f,wd*1.8f,wd*1.8f}),{.75f,.2f,.12f,1});
                break;
        }
    }

    render::Mesh rain_, snow_, flame_, puff_, disc_, box_, cylinder_, bolt_, folkMesh_;
    float4 skin_{.55f,.42f,.32f,1};
    sapience::Shelter shelter_=sapience::Shelter::branchHut;
    sapience::Material material_=sapience::Material::wood;
    bool built_=false;
    std::vector<Bolt> bolts_;
    std::vector<settlement::Villager> folkBuf_;
};

} // namespace aiverse::genesis::scene

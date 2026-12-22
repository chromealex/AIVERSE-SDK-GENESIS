// genesis_wild: drawing the realm (src/Realm.h) — weather, fire, floods, villages and their people.
//
// Presentation only: what it draws is read from the realm each frame; nothing here feeds back.
//   sky       cloud cover, wind and haze into PRISMA's physical sky; sunlight, ambient and fog
//             follow the cloud, the visibility and the ash of an eruption
//   dust      a dust storm (Weather.h, Mars) dims and reddens the sun, closes the view with fog of
//             the planet's own dust colour (its soil, Mineral.h) and drives grains across the ground
//   frost     (drawn by Land::frost in Crowd.h: the ground whitens under water or CO2 frost)
//   rain/snow streaks (rain) or flakes (snow) in a box that travels with the camera, drawn as a
//             few pre-built sheets scrolled with time and tilted by the wind
//   lightning a bright jagged bolt and a flash of light for a moment after each strike
//   fire      flames (emissive cones that flicker) and smoke on the burning cells nearest the
//             camera, dark scorch on the burnt ones
//   flood     the sea plane rises by the flood water
//   villages  huts of the people's own shelter (cone, dome or low box), hearth fire, fields,
//             granary, pen, totem and palisade; villagers as the humanoid figure or a small
//             capsule, tinted with the people's colour
//   culture   (src/Culture.h) workshop, kiln and forge with their fires and smoke, market stalls,
//             watchtower, stone wall, a circle of standing stones, roads between trading villages;
//             huts turn to stone with masonry; traders with packs, carts once the wheel is known,
//             warbands with spears on their way to a raid; each village has its colour (totem top,
//             market awnings, the travellers' tint)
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
                if (snow) b.box({x,y,z},size.y<20 ? float3{.02f,.02f,.02f} : float3{.05f,.05f,.05f});
                else b.box({x,y,z},{.03f,.7f,.03f});
            }
            return b.upload(dev);
        };
        rain_=sheet(900,{40,24,40},false);
        dustSheet_=sheet(2400,{40,10,40},true);   // grains of 2 cm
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
        for (auto* m:{&rain_,&snow_,&dustSheet_,&flame_,&puff_,&disc_,&box_,&cylinder_,&bolt_,&folkMesh_}) {
            if (m->vb.valid()) dev.destroyBuffer(m->vb);
            if (m->ib.valid()) dev.destroyBuffer(m->ib);
            *m={};
        }
        built_=false;
    }

    // The planet's airborne dust, as display colour (its fine soil: Surface.h / Mineral.h).
    void setDust(float3 shown) { dust_={std::pow(shown.x,2.2f),std::pow(shown.y,2.2f),std::pow(shown.z,2.2f)}; }
    // How much of a dust storm is in the air now: 0 clear, 1 the thickest (optical depth 8+ over the background).
    static float storm(const weather::Now& n) { return std::clamp(float(n.dustTauMilli-500)/7500.f,0.f,1.f); }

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
        if (const float d=storm(n); d>0) {
            // Dust scatters the sun into a red-brown glow: the direct beam fades (e^-tau) while the
            // scattered light (the weather's e^-0.3 tau in all) comes from the whole sky, which
            // takes the dust's colour, blue going first. The eye adapts: the frame dims as the
            // square root of the light, so a dark day reads as dim, not black.
            const float k=std::sqrt(d);
            const float adapted=.4f+.6f*std::sqrt(std::max(light,.02f));
            const float3 glow=dust_*1.8f*adapted;
            l.sunIntensity=base.sunIntensity*adapted*(1-.7f*k);
            l.fogColor=l.fogColor*(1-k)+glow*k; l.skyColor=l.skyColor*(1-k)+glow*k*1.4f;
            l.groundColor=l.groundColor*(1-k)+dust_*k*adapted;
            l.sunColor={l.sunColor.x,l.sunColor.y*(1-.35f*k),l.sunColor.z*(1-.6f*k)};
            l.shadowSoftness=base.shadowSoftness*(1+d*8.f);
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
        if (const float d=storm(n); d>0) {
            // More dust in the air, lifted lower and thicker; no stars through it.
            const float m=std::max({dust_.x,dust_.y,dust_.z,.01f});
            s.mieTint={dust_.x/m,dust_.y/m,dust_.z/m};
            s.mie=base.mie*(1+float(n.dustTauMilli)/2500.f);
            s.coverage=std::max(s.coverage*(1-d),.0f);
            s.starBrightness=base.starBrightness*(1-d); s.milkyWay=base.milkyWay*(1-d);
        }
    }

    // Lightning: remember strikes for a flash.
    void strike(float x,float z,float y,double t) { bolts_.push_back({x,y,z,t}); }
    float flash(double t) const {
        float f=0;
        for (const auto& b:bolts_) if (t-b.t<.25) f=std::max(f,float(1-(t-b.t)/.25));
        return f;
    }

    struct Stats { int flames=0, smoke=0, scorch=0, huts=0, folk=0, drops=0, works=0, travellers=0; };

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
        // ---- a dust storm: grains driven along the ground by the wind
        if (const float d=storm(n); d>0) {
            const float a=float(n.windTenths)*.1f*3.14159265f/180.f, v=float(n.windMmS)*.001f;
            const float wx=-std::sin(a), wz=-std::cos(a);
            const float run=float(std::fmod(t*double(v),40.0));
            const int sheets=1+int(d*3.f);
            for (int k=0;k<sheets;++k) {
                const float ox=float(k%2)*13.f-6.f, oz=float(k/2)*13.f-6.f;
                for (int layer=0;layer<2;++layer) {
                    const float along=run-20.f+float(layer)*40.f;
                    const float wobble=std::sin(float(t)*1.7f+float(k))*.6f;
                    mat4 m=mat4::translate({eye.x+ox+wx*along,eye.y-4.f+wobble,eye.z+oz+wz*along});
                    r.drawMesh(dustSheet_,m,{dust_.x*1.8f,dust_.y*1.8f,dust_.z*1.8f,.35f+.4f*d},
                               render::kDrawTransparent|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow,0,0);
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
            const auto hutMat=realm.culture().present() ? realm.culture().hutMaterial(v.id) : material_;
            for (const auto& s:v.built) drawStructure(r,w,s,v,t,st,hutMat);
            if (v.id<int(realm.culture().folk().size()))
                for (const auto& site:realm.culture().folk()[std::size_t(v.id)].sites) drawSite(r,w,site,v,t,eye,st,realm.culture().knows(v.id,culture::Tech::masonry));
            folkBuf_.clear();
            const float near=std::hypot(vx-eye.x,vz-eye.z);
            folk.folk(v.id,realm.peopleMs(),I(hour*1000.f),near<150 ? 60 : near<350 ? 25 : 0,folkBuf_);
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
        // ---- travellers between the villages
        travelBuf_.clear();
        realm.culture().travellers(folk,realm.peopleMs(),96,travelBuf_);
        for (const auto& tr:travelBuf_) {
            if ((tr.x-eye.x)*(tr.x-eye.x)+(tr.z-eye.z)*(tr.z-eye.z)>400.f*400.f) continue;
            const float y=w.height(tr.x,tr.z);
            const float4 tint=clan(tr.from);
            const float bob=std::abs(std::sin(float(t)*6.f+float(tr.id%17)))*.06f;
            const mat4 at=mat4::translate({tr.x,y+bob,tr.z})*mat4::rotateY(-tr.yaw);
            const float4 body=tr.kind==culture::TripKind::warband ? float4{skin_.x*1.15f,skin_.y*.75f,skin_.z*.65f,1} : skin_;
            if (figure && figure->ready() && std::hypot(tr.x-eye.x,tr.z-eye.z)<60.f) figure->draw(r,tr.x,y,tr.z,tr.yaw,body);
            else r.drawMesh(folkMesh_,at,body);
            switch (tr.kind) {
                case culture::TripKind::trader:
                    if (tr.loaded) r.drawMesh(box_,at*mat4::translate({0,.9f,-.3f})*mat4::scale({.45f,.5f,.3f}),goodsColour(tr.goods));
                    r.drawMesh(cylinder_,at*mat4::translate({.3f,0,.15f})*mat4::scale({.04f,1.6f,.04f}),{.4f,.3f,.2f,1});   // a staff
                    break;
                case culture::TripKind::cart:
                    // A two-wheeled cart behind the walker, in the village's colour, loaded on the way out.
                    r.drawMesh(box_,at*mat4::translate({0,.45f,-1.6f})*mat4::scale({1.1f,.45f,1.6f}),shade(tint,.8f));
                    for (float side:{-.62f,.62f}) r.drawMesh(cylinder_,at*mat4::translate({side,.45f,-1.6f})*mat4::rotateZ(1.5708f)*mat4::translate({0,-.05f,0})*mat4::scale({.9f,.1f,.9f}),{.35f,.25f,.15f,1});
                    if (tr.loaded) r.drawMesh(box_,at*mat4::translate({0,.9f,-1.6f})*mat4::scale({.9f,.35f,1.3f}),goodsColour(tr.goods));
                    break;
                case culture::TripKind::warband:
                    r.drawMesh(cylinder_,at*mat4::translate({.28f,.2f,.1f})*mat4::rotateX(.25f)*mat4::scale({.035f,2.2f,.035f}),{.35f,.27f,.18f,1});   // spear
                    r.drawMesh(flame_,at*mat4::translate({.28f,2.35f,.65f})*mat4::rotateX(.25f)*mat4::scale({.08f,.25f,.08f}),{.55f,.55f,.58f,1});
                    r.drawMesh(disc_,at*mat4::translate({-.3f,1.f,.15f})*mat4::rotateZ(1.5708f)*mat4::scale({.6f,1,.6f}),tint);   // shield
                    break;
            }
            ++st.travellers;
        }
        (void)dt;
        return st;
    }

private:
    struct Bolt { float x, y, z; double t; };
    static float4 shade(float4 c,float k) { return {c.x*k,c.y*k,c.z*k,c.w}; }
    // Each village's colour: banners, awnings, carts.
    static float4 clan(int village) {
        static const float4 c[]={{.75f,.18f,.12f,1},{.15f,.35f,.7f,1},{.85f,.65f,.15f,1},{.2f,.55f,.25f,1},{.55f,.25f,.6f,1},{.9f,.9f,.85f,1}};
        return c[std::size_t(std::max(village,0))%6];
    }
    static float4 goodsColour(culture::Good g) {
        switch (g) {
            case culture::Good::food: return {.7f,.6f,.3f,1};
            case culture::Good::hides: return {.5f,.35f,.22f,1};
            case culture::Good::fish: return {.6f,.65f,.7f,1};
            case culture::Good::tools: return {.45f,.45f,.45f,1};
            case culture::Good::pots: return {.7f,.4f,.25f,1};
            case culture::Good::metal: return {.75f,.55f,.3f,1};
        }
        return {.6f,.6f,.6f,1};
    }
    static float4 materialColour(sapience::Material m) {
        switch (m) {
            case sapience::Material::wood: return {.45f,.33f,.2f,1};
            case sapience::Material::fibre: return {.62f,.55f,.33f,1};
            case sapience::Material::bone: return {.85f,.82f,.72f,1};
            case sapience::Material::ice: return {.86f,.92f,.97f,1};
            case sapience::Material::clay: return {.62f,.42f,.3f,1};
            case sapience::Material::stone: return {.5f,.5f,.48f,1};
            default: return {.55f,.5f,.4f,1};
        }
    }
    void drawSite(render::Renderer3D& r,const living::World& w,const culture::Site& s,const settlement::Village& v,double t,float3 eye,Stats& st,bool masonry) {
        const float x=float(s.xMm)*.001f, z=float(s.zMm)*.001f, y=w.height(x,z);
        const float wd=float(s.widthMm)*.001f, ht=float(s.heightMm)*.001f;
        const float yaw=float(s.yawMilliRad)*.001f;
        const float4 stone{.55f,.54f,.5f,1}, wood{.45f,.33f,.2f,1}, clay{.62f,.42f,.3f,1};
        const mat4 at=mat4::translate({x,y,z})*mat4::rotateY(-yaw);
        auto smoke=[&](float3 p,float rate) {
            for (int k=0;k<3;++k) {
                const float life=float(std::fmod(t*rate+double(k)/3.,1.0));
                const float sz=.4f+life*1.6f;
                r.drawMesh(puff_,mat4::translate({p.x+life*.8f,p.y+life*6.f,p.z+life*.5f})*mat4::scale({sz,sz,sz}),{.3f,.3f,.3f,.4f*(1-life)},
                           render::kDrawTransparent|render::kDrawNoCastShadow,0,0);
            }
        };
        auto glow=[&](float3 p,float s0) {
            const float flick=.8f+.2f*std::sin(float(t)*13.f+x);
            r.drawMesh(flame_,mat4::translate(p)*mat4::scale({s0*flick,s0*1.6f*flick,s0*flick}),{1,.5f,.1f,1},render::kDrawUnlit|render::kDrawNoCastShadow,0,3.f);
        };
        switch (s.kind) {
            case culture::Work::workshop:     // an open shed: four posts, a roof, a work stone
                for (int k=0;k<4;++k) r.drawMesh(cylinder_,at*mat4::translate({(k%2 ? .45f : -.45f)*wd,0,(k/2 ? .3f : -.3f)*wd})*mat4::scale({.15f,ht,.15f}),wood);
                r.drawMesh(box_,at*mat4::translate({0,ht,0})*mat4::rotateX(.15f)*mat4::scale({wd*1.05f,.12f,wd*.75f}),materialColour(material_));
                r.drawMesh(box_,at*mat4::translate({0,0,0})*mat4::scale({.8f,.5f,.6f}),stone);
                break;
            case culture::Work::kiln:         // a clay dome with a smoke hole
                r.drawMesh(puff_,at*mat4::scale({wd,ht*1.4f,wd}),clay);
                glow({x+std::sin(yaw)*wd*.5f,y+.1f,z+std::cos(yaw)*wd*.5f},.25f);
                smoke({x,y+ht*.7f,z},.4f);
                break;
            case culture::Work::forge:        // a stone smithy with a chimney and a fire
                r.drawMesh(box_,at*mat4::scale({wd,ht*.7f,wd*.8f}),stone);
                r.drawMesh(box_,at*mat4::translate({0,ht*.7f,0})*mat4::rotateZ(.0f)*mat4::scale({wd*1.1f,.15f,wd*.9f}),{.3f,.25f,.2f,1});
                r.drawMesh(cylinder_,at*mat4::translate({wd*.3f,ht*.7f,0})*mat4::scale({.6f,ht*.6f,.6f}),stone);
                glow({x,y+.2f,z},.4f);
                smoke({x+wd*.3f,y+ht*1.3f,z},.55f);
                break;
            case culture::Work::market: {     // stalls under awnings in the village colour, goods on them
                const float4 c=clan(v.id);
                for (int k=0;k<4;++k) {
                    const float a=float(k)*1.5708f+yaw;
                    const float sx=x+std::cos(a)*wd*.35f, sz=z+std::sin(a)*wd*.35f, sy=w.height(sx,sz);
                    const mat4 m=mat4::translate({sx,sy,sz})*mat4::rotateY(-a);
                    r.drawMesh(box_,m*mat4::scale({2.f,.8f,1.f}),wood);
                    for (int p=0;p<2;++p) r.drawMesh(cylinder_,m*mat4::translate({p ? .9f : -.9f,0,.45f})*mat4::scale({.08f,ht,.08f}),wood);
                    r.drawMesh(box_,m*mat4::translate({0,ht,0})*mat4::rotateX(-.2f)*mat4::scale({2.3f,.06f,1.5f}),k%2 ? c : float4{.9f,.88f,.8f,1});
                    r.drawMesh(puff_,m*mat4::translate({-.4f,.95f,0})*mat4::scale({.35f,.3f,.35f}),goodsColour(culture::Good(k%6)));
                    r.drawMesh(puff_,m*mat4::translate({.4f,.95f,0})*mat4::scale({.3f,.3f,.3f}),goodsColour(culture::Good((k+3)%6)));
                }
                break;
            }
            case culture::Work::watchtower:   // posts, a platform, a roof, a banner
                for (int k=0;k<4;++k) r.drawMesh(cylinder_,at*mat4::translate({(k%2 ? .5f : -.5f)*wd,0,(k/2 ? .5f : -.5f)*wd})*mat4::scale({.2f,ht,.2f}),wood);
                r.drawMesh(box_,at*mat4::translate({0,ht*.85f,0})*mat4::scale({wd*1.3f,.2f,wd*1.3f}),wood);
                r.drawMesh(flame_,at*mat4::translate({0,ht,0})*mat4::scale({wd*1.1f,wd*.6f,wd*1.1f}),materialColour(material_));
                r.drawMesh(box_,at*mat4::translate({0,ht+wd*.6f,0})*mat4::scale({.05f,1.2f,.05f}),wood);
                r.drawMesh(box_,at*mat4::translate({.35f,ht+wd*.6f+.7f,0})*mat4::scale({.7f,.45f,.03f}),clan(v.id));
                break;
            case culture::Work::wall: {       // a ring of stone with a gate
                const float R=wd*.5f;
                const int blocks=std::clamp(int(R*6.2832f/2.f),24,260);
                for (int k=0;k<blocks;++k) {
                    if (k<2) continue;          // the gate
                    const float a=float(k)*6.2832f/float(blocks);
                    const float px=x+std::cos(a)*R, pz=z+std::sin(a)*R;
                    if ((px-eye.x)*(px-eye.x)+(pz-eye.z)*(pz-eye.z)>350.f*350.f) continue;
                    r.drawMesh(box_,mat4::translate({px,w.height(px,pz)-.3f,pz})*mat4::rotateY(-a)*mat4::scale({.9f,ht+.3f,2.1f}),
                               k%3 ? stone : shade(stone,.9f));
                }
                break;
            }
            case culture::Work::shrine:       // standing stones in a circle, a lintel pair, a hearth stone
                for (int k=0;k<10;++k) {
                    const float a=float(k)*.6283f+yaw;
                    const float px=x+std::cos(a)*wd*.5f, pz=z+std::sin(a)*wd*.5f;
                    r.drawMesh(box_,mat4::translate({px,w.height(px,pz)-.2f,pz})*mat4::rotateY(-a)*mat4::scale({.6f,ht+.2f,1.1f}),stone);
                    if (k%2==0) {
                        const float b=a+.3141f;
                        r.drawMesh(box_,mat4::translate({x+std::cos(b)*wd*.5f,w.height(px,pz)+ht,z+std::sin(b)*wd*.5f})*mat4::rotateY(-b+1.5708f)*mat4::scale({wd*.36f,.4f,.7f}),shade(stone,.92f));
                    }
                }
                r.drawMesh(box_,at*mat4::scale({1.6f,.5f,1.f}),stone);
                break;
            case culture::Work::road: {       // packed earth (stone with masonry) along the land route
                const float4 c=masonry ? float4{.52f,.5f,.46f,1} : float4{.42f,.36f,.27f,1};
                for (std::size_t q=1;q<s.path.size();++q) {
                    const float x0=float(s.path[q-1].xMm)*.001f, z0=float(s.path[q-1].zMm)*.001f;
                    const float dx=float(s.path[q].xMm)*.001f-x0, dz=float(s.path[q].zMm)*.001f-z0, len=std::hypot(dx,dz);
                    if (len<1) continue;
                    const float a=std::atan2(dx,dz);
                    const int n=int(len/3.f);
                    for (int k=0;k<n;++k) {
                        const float f=(float(k)+.5f)/float(n);
                        const float qx=x0+dx*f, qz=z0+dz*f;
                        const float away=std::hypot(qx-eye.x,qz-eye.z);
                        if (away>300.f) continue;
                        // Each slab lies on the slope (flat ones sank uphill and read as stepping stones);
                        // it stands a little prouder far away, where the ground tiles are coarser.
                        const float fx=std::sin(a), fz=std::cos(a), side=wd*.5f;
                        const float pitch=std::atan2(w.height(qx+fx*1.5f,qz+fz*1.5f)-w.height(qx-fx*1.5f,qz-fz*1.5f),3.f);
                        const float roll=std::atan2(w.height(qx+fz*side,qz-fx*side)-w.height(qx-fz*side,qz+fx*side),wd);
                        r.drawMesh(box_,mat4::translate({qx,w.height(qx,qz)-.12f+away*.0015f,qz})*mat4::rotateY(a)*mat4::rotateX(-pitch)*mat4::rotateZ(roll)*mat4::scale({wd,.2f,3.2f/std::cos(pitch)}),
                                   c,render::kDrawNoCastShadow);
                    }
                }
                break;
            }
        }
        ++st.works;
    }
    void drawStructure(render::Renderer3D& r,const living::World& w,const settlement::Structure& s,const settlement::Village& v,double t,Stats& st,
                       sapience::Material hutMaterial) {
        const float x=float(s.xMm)*.001f, z=float(s.zMm)*.001f, y=w.height(x,z);
        const float wd=float(s.widthMm)*.001f, ht=float(s.heightMm)*.001f;
        const float yaw=float(s.yawMilliRad)*.001f;
        const float4 mat=materialColour(s.kind==settlement::Build::hut ? hutMaterial : material_);
        const bool stoneHut=s.kind==settlement::Build::hut && hutMaterial!=material_;
        switch (s.kind) {
            case settlement::Build::hut: {
                using S=sapience::Shelter;
                if (stoneHut) {           // masonry: round stone walls, a thatched cone roof
                    r.drawMesh(cylinder_,mat4::translate({x,y,z})*mat4::scale({wd,ht*.55f,wd}),mat);
                    r.drawMesh(flame_,mat4::translate({x,y+ht*.55f,z})*mat4::scale({wd*1.15f,ht*.6f,wd*1.15f}),{.6f,.5f,.28f,1});
                } else if (shelter_==S::snowDome || shelter_==S::mudHouse || shelter_==S::pitHouse || shelter_==S::burrow || shelter_==S::rockDen)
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
                r.drawMesh(puff_,mat4::translate({x,y+ht,z})*mat4::scale({wd*1.8f,wd*1.8f,wd*1.8f}),clan(v.id));
                break;
        }
    }

    render::Mesh rain_, snow_, flame_, puff_, disc_, box_, cylinder_, bolt_, folkMesh_;
    float4 skin_{.55f,.42f,.32f,1};
    sapience::Shelter shelter_=sapience::Shelter::branchHut;
    sapience::Material material_=sapience::Material::wood;
    render::Mesh dustSheet_;
    float3 dust_{.35f,.2f,.11f};
    bool built_=false;
    std::vector<Bolt> bolts_;
    std::vector<settlement::Villager> folkBuf_;
    std::vector<culture::Traveller> travelBuf_;
};

} // namespace aiverse::genesis::scene

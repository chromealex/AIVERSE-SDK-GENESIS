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
//   villages  huts of the people's own shelter (Craft.h: stone, daub, snow, branches), hearth fire, fields,
//             granary, pen, totem and palisade; villagers as the body the caller draws (Person) or a
//             small capsule, tinted with the people's colour
//   culture   (src/Culture.h) workshop, kiln and forge with their fires and smoke, market stalls,
//             watchtower, stone wall, a circle of standing stones, roads between trading villages;
//             huts turn to stone with masonry; traders with packs, carts once the wheel is known,
//             warbands with spears on their way to a raid; each village has its colour (totem top,
//             market awnings, the travellers' tint)
#pragma once
#include "Craft.h"
#include "Realm.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/PhysicalSky.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace aiverse::genesis::scene {

class RealmView {
public:
    using float3=render::float3;
    using float4=render::float4;
    using mat4=render::mat4;
    using I=std::int64_t;

    // craft: the models of what they build, owned by the scene and shared with the stones of the land.
    void build(gfx::Device& dev,const sapience::Mind& mind,craft::Workshop& craft) {
        release(dev);
        craft_=&craft;
        // Rain: 900 streaks in a 40 x 24 x 40 m box; snow: 700 flakes.
        auto sheet=[&](int n,float3 size,bool snow) {
            render::MeshBuilder b;
            b.color(render::rgba(255,255,255));
            std::uint64_t h=snow ? 0x534e4f57ULL : 0x5241494eULL;
            for (int i=0;i<n;++i) {
                h=settlement::detail::mix(h+std::uint64_t(i));
                const float x=(float(h&0xffff)/65535.f-.5f)*size.x, y=float((h>>16)&0xffff)/65535.f*size.y, z=(float((h>>32)&0xffff)/65535.f-.5f)*size.z;
                if (snow) b.box({x,y,z},size.y<20 ? float3{.02f,.02f,.02f} : float3{.05f,.05f,.05f});
                else if (std::hypot(std::fabs(x+.5f)-6.5f,std::fabs(z+.5f)-6.5f)>1.6f)   // not on the lens: draw() sets the eye here
                    b.box({x,y,z},{.012f,.7f,.012f});
            }
            return b.upload(dev);
        };
        rain_=sheet(1600,{40,24,40},false);
        dustSheet_=sheet(2400,{40,10,40},true);   // grains of 2 cm
        snow_=sheet(700,{40,24,40},true);
        render::MeshBuilder f; f.color(render::rgba(255,255,255)).cone({0,0,0},.5f,1.f,8);
        flame_=f.upload(dev);
        // Soft edges come from the vertices' own alpha: a smoke puff and a tongue of flame turn to the eye
        // (faceEye), burnt ground lies flat.
        puff_=soft(false).upload(dev);
        disc_=soft(true).upload(dev);
        tongue_=tongue().upload(dev);
        render::MeshBuilder sh; sh.color(render::rgba(255,255,255)).disc({0,0,0},.5f,10);
        shield_=sh.upload(dev);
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
        for (auto* m:{&rain_,&snow_,&dustSheet_,&flame_,&tongue_,&puff_,&disc_,&shield_,&box_,&cylinder_,&bolt_,&folkMesh_}) {
            if (m->vb.valid()) dev.destroyBuffer(m->vb);
            if (m->ib.valid()) dev.destroyBuffer(m->ib);
            *m={};
        }
        for (auto& [key,g]:ground_) for (auto& c:g) if (c.model) render::releaseModel(dev,*c.model);
        ground_.clear();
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
        // The pass scatters light once: a closed deck would be black underneath where a real one is grey from light
        // scattered many times inside it. So it closes into white air instead of cloud.
        const float shut=std::clamp((s.coverage-.45f)/.35f,0.f,1.f);
        s.coverage*=1-shut;
        s.clouds=s.coverage>.02f;
        s.rayleigh=base.rayleigh*(1-.85f*shut);
        s.mie=base.mie*(1+9*shut); s.mieHeight=base.mieHeight*(1+shut);
        s.mieTint={base.mieTint[0]+(.92f-base.mieTint[0])*shut,base.mieTint[1]+(.96f-base.mieTint[1])*shut,base.mieTint[2]+(1-base.mieTint[2])*shut};
        s.sunRadiance=base.sunRadiance*(1+2*shut);
        const float a=float(n.windTenths)*.1f*3.14159265f/180.f;
        const float v=float(n.windMmS)*.001f;
        s.windX=-std::sin(a)*v*3.f; s.windZ=-std::cos(a)*v*3.f;
        s.haze=base.haze+std::max(0.f,3.f/std::max(float(n.visibilityM),30.f)-.0002f)*.02f;
        if (n.catastrophe.active && n.catastrophe.kind==history::Kind::eruption) s.mieTint={.9f,.75f,.6f};
        // No stars or moon through a closed deck.
        s.starBrightness=base.starBrightness*(1-shut); s.milkyWay=base.milkyWay*(1-shut); s.moonBrightness=base.moonBrightness*(1-shut);
        if (const float d=storm(n); d>0) {
            // More dust in the air, lifted lower and thicker; no stars through it.
            const float m=std::max({dust_.x,dust_.y,dust_.z,.01f});
            s.mieTint={dust_.x/m,dust_.y/m,dust_.z/m};
            s.mie=base.mie*(1+float(n.dustTauMilli)/2500.f);
            s.coverage=std::max(s.coverage*(1-d),.0f);
            s.starBrightness*=1-d; s.milkyWay*=1-d;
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

    // One of the people close to the eye, for the caller's own body: id is stable, yaw 0 looks along +X.
    // Return false to leave it to the capsule.
    struct Person { std::uint64_t id; float x, y, z, yaw, scale; float4 tint; };
    using DrawPerson=std::function<bool(const Person&)>;

    Stats draw(render::Renderer3D& r,const realm::Realm& realm,float3 eye,double t,const DrawPerson& person={}) {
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
            // Drops slide along the wind's slant. The slant turns about the eye's height, so that the sheets stay
            // around the eye in any wind and the fall has no jump where it starts again.
            const float slant=std::min(v/fall*.6f,1.f)/std::max(v,.01f), kx=-wx*slant, kz=-wz*slant;
            const int sheets=std::clamp(int(float(n.rainPermille)*.004f)+1,1,4);
            const float drift=float(std::fmod(t*double(fall),24.0));
            for (int k=0;k<sheets;++k) {
                const float ox=float(k%2)*13.f-6.f, oz=float(k/2)*13.f-6.f;
                for (int layer=0;layer<2;++layer) {
                    const float y=eye.y-12.f-drift+float(layer)*24.f;
                    mat4 m=mat4::translate({eye.x+ox+kx*(y-eye.y),y,eye.z+oz+kz*(y-eye.y)});
                    m.at(0,1)=kx; m.at(2,1)=kz;
                    r.drawMesh(snow ? snow_ : rain_,m,snow ? float4{.95f,.96f,1,.85f} : float4{.78f,.82f,.9f,.6f},
                               render::kDrawTransparent|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow,0,snow ? .2f : .18f);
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
            for (int k=0;k<7;++k) {
                const std::uint64_t g=settlement::detail::mix(h+std::uint64_t(k)*7919);
                const auto part=[&](int at) { return float((g>>at)&255)/255.f; };
                const float ph=part(0)*6.28f, tall=.45f+.75f*part(8);
                const float flick=.8f+.2f*std::sin(float(t)*9.f+ph)+.1f*std::sin(float(t)*23.f+ph*2.f);
                const float hgt=(1.4f+fuel*4.f)*tall*flick, wide=(.7f+fuel*1.f)*(.6f+.6f*part(16));
                const float px=x+(part(24)-.5f)*cell*1.1f, pz=z+(part(32)-.5f)*cell*1.1f;
                r.drawMesh(tongue_,mat4::translate({px,w.height(px,pz)-.1f,pz})*faceEye({px,y,pz},eye,false)*mat4::rotateZ(.14f*std::sin(float(t)*5.f+ph))*mat4::scale({wide,hgt,wide}),
                           {1,1,1,.92f},render::kDrawUnlit|render::kDrawTransparent|render::kDrawNoCastShadow,0,1.5f);
                ++st.flames;
            }
            if (d<250.f*250.f) {
                for (int k=0;k<4;++k) {
                    const float life=float(std::fmod(t*.25+double(k)/4.+double(h&255)/255.,1.0));
                    const float s=3.f+life*9.f;
                    const float3 p{x+life*5.f,y+1.5f+fuel*2.f+life*20.f,z+life*3.f};
                    r.drawMesh(puff_,mat4::translate(p)*faceEye(p,eye,true)*mat4::scale({s,s,s}),{.2f,.19f,.18f,(1-life)*std::min(life*8.f,1.f)},
                               render::kDrawTransparent|render::kDrawNoCastShadow|render::kDrawNoReceiveShadow,0,0);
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
            r.drawMesh(disc_,mat4::translate({x,w.height(x,z)+.08f,z})*mat4::scale({cell*1.9f,1,cell*1.9f}),{.07f,.06f,.05f,.8f*s},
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
            yard(r,w,v,eye);
            for (const auto& s:v.built) drawStructure(r,w,s,v,t,eye,st,hutMat);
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
                if (!person || std::hypot(f.x-eye.x,f.z-eye.z)>=60.f || !person({f.id,f.x,y,f.z,f.yaw,k,tint}))
                    r.drawMesh(folkMesh_,mat4::translate({f.x,y,f.z})*mat4::rotateY(-f.yaw)*mat4::scale({k,k,k}),tint);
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
            if (!person || std::hypot(tr.x-eye.x,tr.z-eye.z)>=60.f || !person({(1ull<<63)|std::uint64_t(tr.id),tr.x,y,tr.z,tr.yaw,1,body}))
                r.drawMesh(folkMesh_,at,body);
            switch (tr.kind) {
                case culture::TripKind::trader:
                    if (tr.loaded) craft_->draw(r,Thing::bundle,at*mat4::translate({0,.9f,-.3f})*mat4::scale({.45f,.5f,.3f}),{.tint=goodsColour(tr.goods)});
                    r.drawMesh(cylinder_,at*mat4::translate({.3f,0,.15f})*mat4::scale({.04f,1.6f,.04f}),{.4f,.3f,.2f,1});   // a staff
                    break;
                case culture::TripKind::cart:
                    // A two-wheeled cart behind the walker, loaded on the way out.
                    craft_->draw(r,Thing::cart,at*mat4::translate({0,0,-2.1f}));
                    if (tr.loaded) craft_->draw(r,Thing::bundle,at*mat4::translate({0,.65f,-2.1f})*mat4::scale({.9f,.6f,1.3f}),{.tint=goodsColour(tr.goods)});
                    break;
                case culture::TripKind::warband:
                    r.drawMesh(cylinder_,at*mat4::translate({.28f,.2f,.1f})*mat4::rotateX(.25f)*mat4::scale({.035f,2.2f,.035f}),{.35f,.27f,.18f,1});   // spear
                    r.drawMesh(flame_,at*mat4::translate({.28f,2.35f,.65f})*mat4::rotateX(.25f)*mat4::scale({.08f,.25f,.08f}),{.55f,.55f,.58f,1});
                    r.drawMesh(shield_,at*mat4::translate({-.3f,1.f,.15f})*mat4::rotateZ(1.5708f)*mat4::scale({.6f,1,.6f}),tint);   // shield
                    break;
            }
            ++st.travellers;
        }
        return st;
    }

private:
    struct Bolt { float x, y, z; double t; };
    // Turns a mesh that looks along +Z towards the eye; `pitch`: also up and down.
    static mat4 faceEye(float3 p,float3 eye,bool pitch) {
        const float x=eye.x-p.x, y=eye.y-p.y, z=eye.z-p.z;
        const mat4 turn=mat4::rotateY(std::atan2(x,z));
        return pitch ? turn*mat4::rotateX(-std::atan2(y,std::hypot(x,z))) : turn;
    }
    // A round patch 1 m across that fades out to its rim; flat: on the ground, else facing +Z.
    static render::MeshBuilder soft(bool flat) {
        render::MeshBuilder b;
        constexpr int rings=5, around=20;
        const float3 up=flat ? float3{0,1,0} : float3{0,.9f,.44f};   // smoke is lit from above
        for (int i=0;i<=rings;++i) for (int k=0;k<around;++k) {
            const float q=float(i)/float(rings), a=float(k)*6.2831853f/float(around), fade=1-q*q*(3-2*q);
            const float u=.5f*q*std::cos(a), v=.5f*q*std::sin(a);
            b.addVertex(flat ? float3{u,0,-v} : float3{u,v,0},up,render::rgbaf({1,1,1,fade}));
        }
        weave(b,rings,around);
        return b;
    }
    // A tongue of flame 1 m wide and 1 m high, facing +Z: yellow at the root, red and thin at the tip.
    static render::MeshBuilder tongue() {
        render::MeshBuilder b;
        constexpr int rows=10, cols=9;
        for (int i=0;i<=rows;++i) for (int k=0;k<cols;++k) {
            const float y=float(i)/float(rows), u=float(k)/float(cols-1)*2-1;
            const float half=.5f*std::pow(1-y,.8f)*std::min(.6f+y*2.2f,1.f), rim=1-u*u;
            const float heat=std::clamp(rim*(1.15f-y),0.f,1.f), body=rim*std::min(y*8.f,1.f)*(1-y*y);
            b.addVertex({u*half,y,0},{0,0,1},render::rgbaf({1,.2f+.62f*heat*heat,.03f+.32f*heat*heat*heat,std::min(body*1.5f,1.f)}));
        }
        for (int i=0;i<rows;++i) for (int k=0;k+1<cols;++k) {
            const auto a=std::uint32_t(i*cols+k), c=a+std::uint32_t(cols);
            b.addTriangle(a,a+1,c+1); b.addTriangle(a,c+1,c);
        }
        return b;
    }
    static void weave(render::MeshBuilder& b,int rings,int around) {
        for (int i=0;i<rings;++i) for (int k=0;k<around;++k) {
            const auto a=std::uint32_t(i*around+k), n=std::uint32_t(i*around+(k+1)%around), c=a+std::uint32_t(around), d=n+std::uint32_t(around);
            b.addTriangle(a,c,d); b.addTriangle(a,d,n);
        }
    }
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
        const mat4 at=mat4::translate({x,y,z})*mat4::rotateY(-yaw);
        auto smoke=[&](float3 p,float rate) {
            for (int k=0;k<3;++k) {
                const float life=float(std::fmod(t*rate+double(k)/3.,1.0));
                const float sz=.4f+life*1.6f;
                const float3 q{p.x+life*.8f,p.y+life*6.f,p.z+life*.5f};
                r.drawMesh(puff_,mat4::translate(q)*faceEye(q,eye,true)*mat4::scale({sz*1.4f,sz*1.4f,sz*1.4f}),{.3f,.3f,.3f,.5f*(1-life)},
                           render::kDrawTransparent|render::kDrawNoCastShadow,0,0);
            }
        };
        auto glow=[&](float3 p,float s0) {
            const float flick=.8f+.2f*std::sin(float(t)*13.f+x);
            r.drawMesh(tongue_,mat4::translate(p)*faceEye(p,eye,false)*mat4::scale({s0*flick,s0*1.8f*flick,s0*flick}),{1,1,1,1},render::kDrawUnlit|render::kDrawTransparent|render::kDrawNoCastShadow,0,2.f);
        };
        const auto facing=[&](float w0,float h0) { return at*mat4::scale({wd/w0,ht/h0,wd/w0}); };
        const auto point=[&](const mat4& m,float3 p) { return float3{m.at(0,0)*p.x+m.at(0,1)*p.y+m.at(0,2)*p.z+m.at(0,3),m.at(1,0)*p.x+m.at(1,1)*p.y+m.at(1,2)*p.z+m.at(1,3),m.at(2,0)*p.x+m.at(2,1)*p.y+m.at(2,2)*p.z+m.at(2,3)}; };
        switch (s.kind) {
            case culture::Work::workshop:     // an open shed: posts, a straw roof, a bench with pots, a work stone
                craft_->draw(r,Thing::workshop,facing(6.2f,2.3f));
                break;
            case culture::Work::kiln: {       // a clay dome with a smoke hole
                const auto m=facing(2.4f,2.f);
                craft_->draw(r,Thing::kiln,m);
                glow(point(m,{0,.1f,.95f}),.3f);
                smoke(point(m,{0,2.05f,0}),.4f);
                break;
            }
            case culture::Work::forge: {      // a stone smithy open to the front, a chimney and a fire
                const auto m=facing(4.6f,2.9f);
                craft_->draw(r,Thing::forge,m);
                glow(point(m,{-.3f,.6f,.2f}),.35f);
                smoke(point(m,{1.2f,3.7f,-1.1f}),.55f);
                break;
            }
            case culture::Work::market: {     // stalls under awnings in the village colour, goods on them
                const auto c=clan(v.id);
                for (int k=0;k<4;++k) {
                    const float a=float(k)*1.5708f+yaw;
                    const float sx=x+std::cos(a)*wd*.35f, sz=z+std::sin(a)*wd*.35f;
                    craft_->draw(r,Thing::stall,mat4::translate({sx,w.height(sx,sz),sz})*mat4::rotateY(1.5708f-a)*mat4::scale({1,ht/2.3f,1}),{.paintId=k%2 ? clanIndex(v.id) : 6,.paint=k%2 ? linear(c) : float3{.42f,.33f,.2f}});
                }
                break;
            }
            case culture::Work::watchtower:   // braced posts, a platform with rails, a ladder, a straw roof, a banner
                craft_->draw(r,Thing::watchtower,facing(3.2f,7.2f));
                r.drawMesh(cylinder_,at*mat4::translate({0,ht*1.2f,0})*mat4::scale({.05f,1.6f,.05f}),{.35f,.28f,.2f,1});
                r.drawMesh(box_,at*mat4::translate({.38f,ht*1.2f+1.05f,.05f*std::sin(float(t)*3.f)})*mat4::rotateY(.12f*std::sin(float(t)*4.f))*mat4::scale({.75f,.45f,.015f}),shade(clan(v.id),.8f));
                break;
            case culture::Work::wall: {       // a ring of stone with a gate
                const float R=wd*.5f;
                const int blocks=std::clamp(int(R*6.2832f/2.f),24,260);
                for (int k=2;k<blocks;++k) {  // two short of a ring: the gate
                    const float a=float(k)*6.2832f/float(blocks);
                    const float px=x+std::cos(a)*R, pz=z+std::sin(a)*R;
                    if ((px-eye.x)*(px-eye.x)+(pz-eye.z)*(pz-eye.z)>350.f*350.f) continue;
                    craft_->draw(r,Thing::wall,mat4::translate({px,w.height(px,pz),pz})*mat4::rotateY(-a)*mat4::scale({1,ht,k%2 ? 1.f : -1.f}),{.variant=k/2});
                }
                break;
            }
            case culture::Work::shrine:       // standing stones in a circle, a lintel over every pair, a hearth stone
                for (int k=0;k<10;++k) {
                    const float a=float(k)*.6283f+yaw;
                    const float px=x+std::cos(a)*wd*.5f, pz=z+std::sin(a)*wd*.5f;
                    craft_->draw(r,Thing::menhir,mat4::translate({px,w.height(px,pz),pz})*mat4::rotateY(-a)*mat4::scale({1,ht,1}),{.variant=k});
                    if (k%2==0) {
                        const float b=a+.3141f;
                        craft_->draw(r,Thing::lintel,mat4::translate({x+std::cos(b)*wd*.48f,w.height(px,pz)+ht,z+std::sin(b)*wd*.48f})*mat4::rotateY(-b+1.5708f)*mat4::scale({wd*.38f,1,1}));
                    }
                }
                craft_->draw(r,Thing::lintel,at*mat4::scale({1.7f,1.3f,1.5f}));
                break;
            case culture::Work::road:         // packed earth (stone with masonry) along the land route
                road(r,w,s,eye,masonry);
                break;
        }
        ++st.works;
    }
    void drawStructure(render::Renderer3D& r,const living::World& w,const settlement::Structure& s,const settlement::Village& v,double t,float3 eye,Stats& st,
                       sapience::Material hutMaterial) {
        const float x=float(s.xMm)*.001f, z=float(s.zMm)*.001f, y=w.height(x,z);
        const float wd=float(s.widthMm)*.001f, ht=float(s.heightMm)*.001f;
        const float yaw=float(s.yawMilliRad)*.001f;
        const float dx=float(v.xMm)*.001f-x, dz=float(v.zMm)*.001f-z;
        // Doors look to the hearth; each building has its own shade of the common material.
        const std::uint64_t h=settlement::detail::mix(std::uint64_t(s.xMm)*31+std::uint64_t(s.zMm));
        const float own=.97f+.13f*float(h&255)/255.f, soot=s.burnt ? .5f : 1.f;
        const float4 tint{own*soot,own*soot*(.97f+.05f*float((h>>8)&255)/255.f),own*soot*(.95f+.08f*float((h>>16)&255)/255.f),1};
        const auto facing=[&](float w0,float h0) {
            return mat4::translate({x,y,z})*mat4::rotateY(std::atan2(dx,dz)+(float((h>>24)&255)/255.f-.5f)*.5f)*mat4::scale({wd/w0,ht/h0,wd/w0});
        };
        switch (s.kind) {
            case settlement::Build::hut: {
                using S=sapience::Shelter; using M=sapience::Material;
                if (hutMaterial!=material_) craft_->draw(r,Thing::stoneHut,facing(5.f,3.5f),{.variant=int((h>>40)&15),.tint=tint});   // masonry
                else if (shelter_==S::snowDome) craft_->draw(r,Thing::snowDome,facing(5.f,2.6f),{.variant=int((h>>40)&15),.tint=tint});
                else if (shelter_==S::mudHouse || shelter_==S::pitHouse || shelter_==S::burrow || shelter_==S::rockDen)
                    craft_->draw(r,material_==M::ice ? Thing::snowDome : material_==M::stone ? Thing::stoneHut : shelter_==S::mudHouse ? Thing::daubHut : Thing::clayDome,facing(5.f,3.f),{.variant=int((h>>40)&15),.tint=tint});
                else if (shelter_==S::windbreak) craft_->draw(r,Thing::windbreak,facing(4.2f,1.8f),{.variant=int((h>>40)&15),.tint=tint});
                else craft_->draw(r,Thing::branchHut,facing(4.8f,3.3f),{.variant=int((h>>40)&15),.tint=tint});
                ++st.huts;
                break;
            }
            case settlement::Build::hearth: {
                const bool lit=v.era>=settlement::Era::fireKeeper;
                craft_->draw(r,lit ? Thing::hearth : Thing::coldHearth,mat4::translate({x,y,z})*mat4::scale({wd/1.6f,ht/.4f,wd/1.6f}));
                if (!lit) break;
                for (int k=0;k<3;++k) {
                    const float ph=float(k)*2.1f, flick=.8f+.2f*std::sin(float(t)*11.f+ph)+.08f*std::sin(float(t)*27.f+ph*3);
                    const float3 p{x+.16f*std::cos(ph),y+ht*.25f,z+.16f*std::sin(ph)};
                    r.drawMesh(tongue_,mat4::translate(p)*faceEye(p,eye,false)*mat4::rotateZ(.12f*std::sin(float(t)*7.f+ph))*mat4::scale({.6f*flick,(.8f+.25f*float(k))*flick,.6f*flick}),
                               {1,1,1,.9f},render::kDrawUnlit|render::kDrawTransparent|render::kDrawNoCastShadow,0,2.2f);
                }
                break;
            }
            case settlement::Build::field: {
                const float w0=wd, d0=wd*.7f;
                auto& chunks=ground_[key(1,s.xMm,s.zMm,0)];
                if (chunks.empty()) {
                    craft::Shape soil;
                    craft::groundPart(soil,craft::Surface::earth,craft::Workshop::ground(craft::Surface::earth)*.66f);
                    const float c=std::cos(yaw), sn=std::sin(yaw);
                    const auto height=[&](float a,float b) { return w.height(a,b); };
                    const int nu=int(w0/.9f), nv=int(d0/.1375f);
                    craft::groundGrid(soil.parts[0],nu,nv,height,[&](int i,int j) {
                        const float u=float(i)/float(nu), q=float(j)/float(nv), lx=(u-.5f)*(w0+1.2f), lz=(q-.5f)*(d0+1.2f);
                        craft::GroundPoint g;
                        g.x=x+lx*c+lz*sn; g.z=z-lx*sn+lz*c;
                        const float in=std::min((w0+1.2f)*.5f-std::fabs(lx),(d0+1.2f)*.5f-std::fabs(lz))+.7f*(craft::noise(g.x*.8f,g.z*.8f,5)-.5f);
                        const float ridge=.5f+.5f*std::cos(lz/.55f*2*craft::kPi);
                        g.alpha=craft::smooth(.05f,.8f,in); g.lift=.04f+.07f*ridge*g.alpha; g.shade=.62f+.38f*ridge;
                        g.uv={lx/2.2f,lz/2.2f};
                        return g;
                    });
                    craft::Shape grain;
                    craft::crop(grain,height,x,z,yaw,w0,d0,int(h&1023));
                    chunks.push_back({craft_->model("field",soil),{x,y,z}});
                    chunks.push_back({craft_->model("crop",grain),{x,y,z}});
                }
                lay(r,chunks,eye,400.f,s.burnt ? .22f : 1.f);
                break;
            }
            case settlement::Build::granary: craft_->draw(r,Thing::granary,facing(2.6f,3.1f),{.variant=int((h>>40)&15),.tint=tint}); break;
            case settlement::Build::pen:
            case settlement::Build::palisade: {
                // Panels of two metres on the ring, a gate every quarter of a palisade and one in a pen.
                const bool pen=s.kind==settlement::Build::pen;
                const float R=wd*.5f, cx=pen ? x : float(v.xMm)*.001f, cz=pen ? z : float(v.zMm)*.001f;
                const int panels=std::clamp(int(R*6.2832f/2.f),12,220), gate=pen ? panels : std::max(panels/4,1);
                const float along=R*6.2832f/float(panels)*.5f;
                for (int k=0;k<panels;++k) {
                    if (k%gate<(pen ? 1 : 2)) continue;
                    const float a=(float(k)+.5f)*6.2831853f/float(panels), ca=std::cos(a), sa=std::sin(a);
                    const float px=cx+ca*R, pz=cz+sa*R;
                    if ((px-eye.x)*(px-eye.x)+(pz-eye.z)*(pz-eye.z)>350.f*350.f) continue;
                    // The panel's x runs along the ring and follows the slope.
                    const float y0=w.height(px+sa*along,pz-ca*along), y1=w.height(px-sa*along,pz+ca*along);
                    mat4 lean=mat4::translate({0,0,0});
                    lean.at(1,0)=(y0-y1)*.5f/along;
                    craft_->draw(r,pen ? Thing::fence : Thing::palisade,mat4::translate({px,(y0+y1)*.5f,pz})*mat4::rotateY(1.5708f-a)*lean*mat4::scale({along,ht,1}),{.variant=k});
                }
                break;
            }
            case settlement::Build::totem:
                craft_->draw(r,Thing::totem,facing(.5f,4.f),{.paintId=clanIndex(v.id),.paint=linear(clan(v.id))});
                break;
        }
    }

    // ---- works on the ground, built once from the land's heights and kept
    using Thing=craft::Workshop::Thing;
    struct Laid { std::unique_ptr<render::Model> model; float3 at; };
    static std::uint64_t key(int kind,I a,I b,I c) {
        std::uint64_t k=std::uint64_t(kind);
        for (I v:{a,b,c}) k=settlement::detail::mix(k^std::uint64_t(v)*0x9E3779B97F4A7C15ULL);
        return k;
    }
    static int clanIndex(int village) { return std::max(village,0)%6; }
    static float3 linear(float4 c) { return {std::pow(c.x,2.2f),std::pow(c.y,2.2f),std::pow(c.z,2.2f)}; }
    // Drawn a little higher far away, where the ground's own triangles are larger.
    void lay(render::Renderer3D& r,const std::vector<Laid>& chunks,float3 eye,float reach,float light=1) {
        for (const auto& c:chunks) {
            const float away=std::hypot(c.at.x-eye.x,c.at.z-eye.z);
            if (!c.model || away>reach) continue;
            render::ModelDraw d;
            d.model=c.model.get();
            d.world=mat4::translate({0,std::min(away*.0012f,.6f),0});
            d.tint={light,light,light,1};
            d.flags=render::kDrawNoCastShadow;
            r.drawModel(d);
        }
    }
    void road(render::Renderer3D& r,const living::World& w,const culture::Site& s,float3 eye,bool masonry) {
        auto& chunks=ground_[key(masonry ? 3 : 2,s.xMm*7+s.toXMm,s.zMm*7+s.toZMm,I(s.path.size()))];
        if (chunks.empty()) {
            // Stations every metre and a half; the road wanders a little and its edge frays into the grass.
            struct Station { float x, z, sx, sz, m; };
            std::vector<Station> line;
            float run=0;
            for (std::size_t q=1;q<s.path.size();++q) {
                const float x0=float(s.path[q-1].xMm)*.001f, z0=float(s.path[q-1].zMm)*.001f;
                const float dx=float(s.path[q].xMm)*.001f-x0, dz=float(s.path[q].zMm)*.001f-z0, len=std::hypot(dx,dz);
                if (len<1) continue;
                const int n=std::max(int(len/1.5f),1);
                for (int k=0;k<n;++k) { const float f=float(k)/float(n); line.push_back({x0+dx*f,z0+dz*f,0,0,run+len*f}); }
                run+=len;
            }
            const int n=int(line.size());
            for (int i=0;i<n;++i) {      // sides from the smoothed direction, so bends do not fold
                const auto& a=line[std::size_t(std::max(i-3,0))]; const auto& b=line[std::size_t(std::min(i+3,n-1))];
                const float dx=b.x-a.x, dz=b.z-a.z, l=std::max(std::hypot(dx,dz),1e-3f);
                line[std::size_t(i)].sx=dz/l; line[std::size_t(i)].sz=-dx/l;
            }
            constexpr int kChunk=32, kAcross=10;
            const float half=float(s.widthMm)*.0005f*1.25f;
            for (int from=0;from+1<n;from+=kChunk) {
                const int rows=std::min(kChunk,n-1-from);
                craft::Shape strip;
                craft::groundPart(strip,masonry ? craft::Surface::cobble : craft::Surface::earth,craft::Workshop::ground(masonry ? craft::Surface::cobble : craft::Surface::earth));
                craft::groundGrid(strip.parts[0],kAcross,rows,[&](float a,float b) { return w.height(a,b); },[&](int i,int j) {
                    const auto& p=line[std::size_t(from+j)];
                    const float across=float(i)/kAcross*2-1, sway=(craft::noise(p.m*.07f,3,9)-.5f)*1.2f;
                    craft::GroundPoint g;
                    const float o=across*half*1.15f+sway;
                    g.x=p.x+p.sx*o; g.z=p.z+p.sz*o;
                    const float edge=1-std::fabs(across)+.5f*(craft::noise(g.x*.9f,g.z*.9f,7)-.5f);
                    const float rut=masonry ? 0 : std::exp(-std::pow((std::fabs(across)-.45f)*6.f,2.f));
                    g.alpha=craft::smooth(.02f,.42f,edge)*(masonry ? 1.f : .96f);
                    g.lift=.045f-.02f*rut; g.shade=1-.3f*rut-(masonry ? 0 : .1f*craft::noise(g.x*.3f,g.z*.3f,8));
                    g.uv={o/2.6f,p.m/2.6f};
                    return g;
                });
                const auto& c=line[std::size_t(from+rows/2)];
                chunks.push_back({craft_->model("road",strip),{c.x,w.height(c.x,c.z),c.z}});
            }
            if (chunks.empty()) chunks.push_back({});
        }
        lay(r,chunks,eye,420.f);
    }
    // Bare trodden earth between the houses: round the hearth, at every door, along the ways between.
    void yard(render::Renderer3D& r,const living::World& w,const settlement::Village& v,float3 eye) {
        auto& chunks=ground_[key(4,v.xMm,v.zMm,I(v.built.size()))];
        if (chunks.empty()) {
            std::vector<std::array<float,3>> spots;
            const float cx=float(v.xMm)*.001f, cz=float(v.zMm)*.001f;
            float reach=6;
            for (const auto& s:v.built) if (s.kind==settlement::Build::hut || s.kind==settlement::Build::granary || s.kind==settlement::Build::hearth || s.kind==settlement::Build::totem) {
                spots.push_back({float(s.xMm)*.001f,float(s.zMm)*.001f,float(s.widthMm)*.0005f+(s.kind==settlement::Build::hearth ? 3.5f : .9f)});
                reach=std::max(reach,std::hypot(spots.back()[0]-cx,spots.back()[1]-cz)+4);
            }
            reach=std::min(reach,70.f);
            const int n=std::clamp(int(reach*2/.9f),8,140);
            craft::Shape soil;
            craft::groundPart(soil,craft::Surface::earth,craft::Workshop::ground(craft::Surface::earth));
            craft::groundGrid(soil.parts[0],n,n,[&](float a,float b) { return w.height(a,b); },[&](int i,int j) {
                craft::GroundPoint g;
                g.x=cx+(float(i)/float(n)*2-1)*reach; g.z=cz+(float(j)/float(n)*2-1)*reach;
                float bare=0;
                for (const auto& p:spots) {
                    const float d=std::hypot(g.x-p[0],g.z-p[1]);
                    bare=std::max(bare,1-craft::smooth(p[2]*.8f,p[2]+1.6f,d));
                    // the way from this door to the hearth
                    const float wx=cx-p[0], wz=cz-p[1], l2=std::max(wx*wx+wz*wz,.01f), f=std::clamp(((g.x-p[0])*wx+(g.z-p[1])*wz)/l2,0.f,1.f);
                    bare=std::max(bare,(1-craft::smooth(.25f,1.3f,std::hypot(g.x-p[0]-wx*f,g.z-p[1]-wz*f)))*.85f);
                }
                g.alpha=std::clamp(bare*1.15f-.42f*craft::noise(g.x*.55f,g.z*.55f,11)-.12f*craft::noise(g.x*1.9f,g.z*1.9f,12),0.f,.94f);
                g.lift=.03f; g.shade=.8f+.2f*craft::noise(g.x*.25f,g.z*.25f,13);
                g.uv={g.x/2.6f,g.z/2.6f};
                return g;
            });
            chunks.push_back({craft_->model("yard",soil),{cx,w.height(cx,cz),cz}});
        }
        lay(r,chunks,eye,420.f);
    }

    craft::Workshop* craft_=nullptr;
    std::map<std::uint64_t,std::vector<Laid>> ground_;
    render::Mesh rain_, snow_, flame_, tongue_, puff_, disc_, shield_, box_, cylinder_, bolt_, folkMesh_;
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

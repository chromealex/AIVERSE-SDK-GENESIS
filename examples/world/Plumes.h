#pragma once
// What rises over a settlement by the hour: smoke of the hearths of those who have fire, steam where the heat of the depths works, motes of light where a people lives by
// what shines alive. No renderer: Bustle.h draws it, Dwellers.h knows who is awake.
#include "Dwellers.h"

namespace genesis::world {

/// lift: metres over the ground where it begins; much: 0..1; wide: metres across at its foot.
struct Plume { enum Sort : std::uint8_t { Smoke, Steam, Motes }; double x=0, z=0, lift=0, much=1, wide=.35; Sort sort=Smoke; std::uint32_t id=0; };

inline std::vector<Plume> plumes(const nation::Town& t, nation::Era era, const nation::Ways& ways, const kindred::Traits& folk, const Customs& customs, const Dwellers::Sky& sky, double year) {
    using K=nation::Kind; std::vector<Plume> out; const double body=std::clamp(folk.heightM/1.72,.6,1.7), cold=std::clamp((12-sky.warm)/14,0.,1.), wet=1-.6*sky.rain; const bool strong=era>=nation::Era::Driven;
    // Share of the last half hour in which one of that house is at a meal or at rest: so a fire is lit and burns down, it does not go on and off.
    const auto busy=[&](const nation::Plot& p, bool work) { double n=0; for (int i=0;i<6;++i) { const auto a=customs.aim(std::fmod(sky.hour-.11*i+24,24.),sky.day,p.id,1.6*Dwellers::dice(p.id,4)-.8); n+=work ? a==Aim::Work : a==Aim::Meal || a==Aim::Rest || a==Aim::Meet; } return n/6; };
    for (const auto& p:t.plots) {
        if (p.progress<1 || p.gone<=year) continue; const double s=std::sin(p.heading), c=std::cos(p.heading), roof=(p.storeys*2.7+1.7)*body, own=Dwellers::dice(p.id,61); const auto put=[&](double side, double back, double lift, double much, double wide, Plume::Sort sort) { if (much>.03) out.push_back({p.x+c*side-s*back,p.z-s*side-c*back,lift,std::min(much,1.),wide*body,sort,p.id}); };
        switch (p.kind) {
        case K::Hearth: if (folk.fire) put(0,0,.9*body,(.45+.55*busy(p,false))*wet,.42,Plume::Smoke); if (ways.glow==nation::Glow::Living) put(0,0,0,1,1,Plume::Motes); break;
        case K::Home: if (folk.fire && !strong && p.sleepers>0) put(p.width*.12*(own-.5),p.depth*.1,roof,(own<.8 ? .5 : .15)*std::max(busy(p,false),cold*.8)*wet,.24,Plume::Smoke); if (ways.glow==nation::Glow::Living && own<.35) put(0,-p.depth*.6,0,.7,1,Plume::Motes); break;
        case K::Smithy: if (folk.fire || ways.craft==nation::Craft::Cast) put(p.width*.25,p.depth*.2,roof,.9*busy(p,true),.45,Plume::Smoke); break;
        case K::Mill: case K::Factory: case K::Power: if (ways.force==nation::Force::Heat) put(0,0,roof+2*body,.6+.4*busy(p,true),1.1,Plume::Steam); else if (ways.craft==nation::Craft::Cast && p.kind==K::Factory) put(0,0,roof+2*body,.8*busy(p,true),.9,Plume::Smoke); break;
        case K::Field: if (ways.glow==nation::Glow::Living) put(0,0,0,.6,1,Plume::Motes); break;
        default: break; }
    }
    return out;
}

} // namespace genesis::world

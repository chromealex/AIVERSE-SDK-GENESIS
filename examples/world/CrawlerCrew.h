#pragma once
// Who of the small folk (Clinkers.h) is where at the rusty machine (CrawlerForm.h): before its open nose, where they sell, and in its rooms (CrawlerPlan.h).
// Metres of the machine: x along its nose, y to its left, z over the ground; a turn goes from x towards y. No renderer: clinkers_check.cpp reads it as well.
#include "Clinkers.h"
#include "CrawlerPlan.h"

namespace genesis::world::hamlet {

/// The lamps of a room as one light for somebody at `at`: it comes from where the lamp is that gives him the most, and is as strong at his breast as all of them together, in the units of CrawlerRooms.h.
/// It stands no further off than kFar: Herd.h gives back from the walls a share of the lamp, not of what arrives, so a strong one far away would light him from all sides.
inline Clinkers::Lamp roomLight(int room, V at) {
    constexpr double kEye=3.4/3.14159265, kFar=2.2; const V breast=at+V{0,0,.6}; const rooms::Lamp* best=nullptr; double most=0; std::array<double,3> all{0,0,0};
    for (const auto& l:rooms::light()[std::size_t(room)].lamps) { const V d=breast-l.at; const double far=std::max(dot(d,d),1.), c=std::cos(l.wide*planet::kPi/180), on=l.wide>0 ? std::clamp((dot(unit(d),unit(l.to))-c)/std::max((1-c)*.45,1e-3),0.,1.) : 1, k=l.power*kEye*on/far, sum=k*(l.hue.r+l.hue.g+l.hue.b);
        all[0]+=k*l.hue.r; all[1]+=k*l.hue.g; all[2]+=k*l.hue.b; if (sum>most) { most=sum; best=&l; } }
    Clinkers::Lamp o; o.open=room==rooms::kHall ? std::clamp(.08+(at.x+1)*.045,.03,.5) : room==rooms::kHold ? std::clamp(.04+(at.x+1)*.03,.01,.25) : 0; if (!best) return o;
    V d=best->at-breast; const double off=std::sqrt(dot(d,d)), far=std::clamp(off,1.,kFar); d=breast+d*(far/std::max(off,.01)); o.x=d.x; o.y=d.y; o.z=d.z; for (int i=0;i<3;++i) o.glow[std::size_t(i)]=all[std::size_t(i)]*far*far; return o;
}

inline Clinkers::Crew crawlerCrew() {
    using namespace rooms; Clinkers::Crew c;
    // Before the nose: some look after what is for sale, some wait and look about, two go to and fro.
    c.posts={{25.6,1.2,0,false},{26.9,-2.4,60},{28.6,4.1,200,false},{25.4,3.4,-40},{29.9,1.0,170,false},{23.9,-4.4,20},{12.3,-9.6,-80},{27.4,.4,20,false},{32.6,1.6,180,false}};
    c.rounds={{{{31.2,-3.2},{35.5,-1.0},{36.5,4.5}}},{{{30.3,6.6},{27.0,9.5},{20.5,10.0}}}};
    const auto in=[&](Room r, V at, double turn, bool busy=true) { Clinkers::Post p; p.x=at.x; p.y=at.y; p.floor=at.z; p.turn=turn; p.busy=busy; p.room=r; p.lamp=roomLight(r,at); c.posts.push_back(p); };
    in(kHold,{4.9,1.0,kDeck0},15); in(kHold,{5.6,-.9,kDeck0},-20,false); in(kHold,{-3.9,1.7,kDeck0},-30); in(kHold,{-1.0,-1.1,kDeck0},100); in(kHold,{-5.4,.2,kDeck0},10,false);
    in(kHall,{9.6,2.0,kDeck1},-160,false); in(kHall,{7.0,-1.9,kDeck1},150); in(kHall,{2.7,.9,kDeck1},25); in(kHall,{2.9,-.7,kDeck1},-10); in(kHall,{-1.0,-5.4,kGallery},60,false); in(kHall,{-3.9,1.75,kDeck1},120);
    in(kShop,{-9.6,-.25,kDeck0},92); in(kShop,{-10.4,-.35,kDeck0},75); in(kShop,{-8.6,-4.5,kDeck0},-95); in(kGears,{-14.6,-2.6,kDeck0},100);
    in(kFurnace,{-6.35,-1.0,kDeck1},150); in(kFurnace,{-9.6,-5.4,kGallery},90,false); in(kReactor,{-12.85,2.7,kDeck1},200); in(kReactor,{-14.4,-2.7,kDeck1},60);
    in(kCabins,{-2.6,.55,kDeck2},-30,false); in(kCabins,{-.75,-.7,kDeck2},140,false);
    in(kBridge,{15.35,0,kSeat+.12},0); in(kBridge,{10.95,0,kDeck3+1.82},0,false); in(kBridge,{7.1,-3.15,kDeck3},-95); in(kBridge,{9.0,1.25,kDeck3},-110); in(kBridge,{11.0,3.05,kDeck3},85); in(kBridge,{10.2,-3.1,kDeck3},-80);
    return c;
}
} // namespace genesis::world::hamlet

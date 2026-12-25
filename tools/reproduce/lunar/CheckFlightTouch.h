#pragma once
#include "FlightCamera.h"

namespace lunar::flight {
inline void verifyFlightTouch() {
    using E=platform::EventType;
    auto require=[](bool pass){ if(!pass)throw std::runtime_error("lunar gesture check"); };
    Navigation nav;
    Pilot phone(true);
    auto sample=[&](E type,int id,float x,float y) {
        platform::Event e{};
        e.type=type;
        e.touchId=id;
        e.x=x;
        e.y=y;
        phone.event(e);
    };
    auto frame=[&]{phone.update(nav,.04,false);};
    sample(E::TouchBegin,57,90,120);
    sample(E::TouchEnd,57,90,120);
    frame();
    require(phone.select && phone.lastX==90 && phone.lastY==120);
    frame();
    require(!phone.select);
    sample(E::TouchBegin,11,90,120);
    sample(E::TouchBegin,79,190,120);
    sample(E::TouchMove,11,50,120);
    sample(E::TouchMove,79,230,120);
    sample(E::TouchEnd,11,50,120);
    sample(E::TouchMove,79,255,140);
    sample(E::TouchEnd,79,255,140);
    frame();
    require(!phone.select && phone.wheel && phone.lastX==140 && nav.goal<orbitM);
    require(!nav.azimuth && !nav.tilt && !nav.east && !nav.south);
    phone.touch.hit=[](float,float){return int(FlightTouch::Closer);};
    sample(E::TouchBegin,21,30,30);
    frame();
    const double held=nav.goal;
    sample(E::FocusLost,0,0,0);
    frame();
    require(!phone.select && !phone.havePointer && nav.goal==held);
    phone.touch.hit=[](float,float){return int(FlightTouch::Astronaut);};
    sample(E::TouchBegin,31,30,30);
    sample(E::TouchEnd,31,30,30);
    frame();
    require(phone.toggleAstronaut && !phone.select && !phone.jump);
    frame();
    require(!phone.toggleAstronaut);
    phone.touch.hit=[](float,float){return int(FlightTouch::Jump);};
    sample(E::TouchBegin,32,30,30);
    frame();
    require(phone.jump && !phone.select);
    frame();
    require(!phone.jump);
    sample(E::TouchEnd,32,30,30);
    frame();
    phone.touch.hit=[](float,float){return int(FlightTouch::ResetTime);};
    sample(E::TouchBegin,33,30,30);
    sample(E::TouchEnd,33,30,30);
    frame();
    require(phone.resetClock);
    frame();
    require(!phone.resetClock);
    phone.touch.hit=nullptr;
    auto& flow=phone.touch.flow;
    const auto* context=flow.context("LunarFlight.Touch");
    require(context!=nullptr);
    for(const auto& m:context->mappings)
        if(m.action=="Pinch")require(flow.rebind(context->name,m.id,{input::Device::Touch,9,0}));
    sample(E::TouchBegin,61,90,120);
    sample(E::TouchBegin,81,190,120);
    sample(E::TouchMove,61,50,120);
    sample(E::TouchMove,81,230,120);
    frame();
    require(!phone.wheel && nav.goal==held);
    phone.cancel();
    // Half resolution: a click lands on the same pixel as a tap there.
    phone.scaleX=phone.scaleY=.5f;
    sample(E::MouseMove,0,90,120);
    require(phone.lastX==45 && phone.lastY==60);
    phone.scaleX=phone.scaleY=1;
    phone.cancel();
}
}

#pragma once
#include "engine/platform/InputFlow.h"
#include "engine/render/Math3D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace lunar::flight {
using namespace aiverse;
namespace input=lib::gameplay::inputflow;

inline constexpr std::array<double,10> stops={4200000,250000,50000,5000,200,40,4,.65,.085,.020};
inline constexpr double orbitM=stops.front(), closeM=stops.back();
inline constexpr double seconds=36.;

// Distances stay in metres. Only the presentation camera and renderer receive
// scaled floats. Both interactive motion and scripted captures share this path.
struct Navigation {
    double distance=orbitM,goal=orbitM,azimuth=0,tilt=0;
    bool cruising=false,showDetail=true;
    int siteStep=0;   // requested change of landing site, consumed by the flight

    void set(double d) {
        distance=goal=std::clamp(d,closeM,orbitM);
    }
    void advance(double dt) {
        if (cruising) {
            goal=std::max(closeM,goal*std::exp(-std::log(orbitM/closeM)*dt/seconds));
            if (goal==closeM) cruising=false;
        }
        // Exponential relaxation plus a speed limit for large bookmark jumps.
        const double change=std::log(goal/distance)*(-std::expm1(-10*dt));
        distance*=std::exp(std::clamp(change,-2.5*dt,2.5*dt));
        if (std::abs(std::log(goal/distance))<1.e-7) distance=goal;
    }
    static double blend(double d,double lo,double hi) {
        const double s=std::clamp(std::log(d/lo)/std::log(hi/lo),0.,1.);
        return s*s*(3-2*s);
    }
    render::Camera3D camera(double units) const {
        const double d=distance;
        const double close=1-blend(d,.02,4), high=blend(d,20000,3200000);
        render::Camera3D c;
        c.target={};
        c.pitch=float(std::clamp(.90+.56*high-.22*close+tilt,.54,1.52));
        c.yaw=float(.08+azimuth);
        c.fovY=float(.70-.16*close);
        c.distance=float(d*units);
        c.minDistance=c.distance*.001f;
        c.maxDistance=c.distance*100;
        c.zNear=float(.1*d*units);
        c.zFar=float(50*d*units);
        return c;
    }
};

struct Pilot {
    input::InputFlow flow;
    platform::InputFlowAdapter adapter{flow};
    bool havePointer=false;
    float lastX=0,lastY=0;
    static constexpr const char* owner="LunarFlight";

    Pilot() {
        using namespace input;
        using K=platform::Key;
        MappingContext context{owner};
        flow.defineAction({"Orbit",ValueType::Axis2D});
        flow.defineAction({"Drag",ValueType::Boolean});
        flow.defineAction({"Look",ValueType::Axis2D});
        flow.defineAction({"Dolly",ValueType::Axis1D});
        flow.defineAction({"Wheel",ValueType::Axis1D});
        context.bind("Orbit",{Device::Keyboard,int(K::Right)});
        context.bind("Orbit",{Device::Keyboard,int(K::Left)},{Modifier::negate()});
        context.bind("Orbit",{Device::Keyboard,int(K::Up)},{Modifier::swapXY()});
        context.bind("Orbit",{Device::Keyboard,int(K::Down)},{Modifier::swapXY(),Modifier::negate()});
        context.bind("Drag",{Device::MouseButton,0});
        context.bind("Look",{Device::MouseAxis,0},{},{Trigger::chord("Drag")});
        context.bind("Look",{Device::MouseAxis,1},{Modifier::swapXY()},{Trigger::chord("Drag")});
        context.bind("Wheel",{Device::MouseWheel,1});
        context.bind("Dolly",{Device::Keyboard,int(K::Equal)});
        context.bind("Dolly",{Device::Keyboard,int(K::Minus)},{Modifier::negate()});
        auto press=[&](const std::string& action,K key) {
            flow.defineAction({action,ValueType::Boolean});
            context.bind(action,{Device::Keyboard,int(key)},{},{Trigger::pressed()});
        };
        press("Reset",K::Home);
        press("Cruise",K::Space);
        press("Detail",K::M);
        press("Quit",K::Escape);
        press("NextSite",K::N);
        press("PrevSite",K::P);
        const K keys[]={K::Num1,K::Num2,K::Num3,K::Num4,K::Num5,K::Num6,K::Num7,K::Num8,K::Num9,K::Num0};
        for (size_t i=0;i<stops.size();++i) press("Stop"+std::to_string(i),keys[i]);
        flow.registerContext(std::move(context));
        flow.activateContext(owner,0);
    }
    void cancel() {
        havePointer=false;
        adapter.focusLost();
    }
    void event(platform::Event e) {
        // Normalize absolute mouse samples in unlocked windows. Only InputFlow
        // decides which button, if any, makes these deltas a camera gesture.
        using E=platform::EventType;
        if (e.type==E::FocusLost || e.type==E::QuitRequested || e.type==E::TouchCancel) {
            cancel();
            return;
        }
        if (e.type==E::MouseMove || e.type==E::MouseDown || e.type==E::MouseUp) {
            if (e.type==E::MouseMove && havePointer && !e.deltaX && !e.deltaY) {
                e.deltaX=e.x-lastX;
                e.deltaY=e.y-lastY;
            }
            lastX=e.x;
            lastY=e.y;
            havePointer=true;
        }
        adapter.onEvent(e);
    }
    bool update(Navigation& nav,double dt) {
        for (const auto& e:flow.update(float(dt))) {
            if (e.phase!=input::Phase::Triggered) continue;
            if (e.action=="Quit") return false;
            if (e.action=="Reset") { nav.goal=orbitM; nav.azimuth=nav.tilt=0; nav.cruising=false; }
            if (e.action=="Cruise") nav.cruising=!nav.cruising;
            if (e.action=="Detail") nav.showDetail=!nav.showDetail;
            if (e.action=="NextSite") ++nav.siteStep;
            if (e.action=="PrevSite") --nav.siteStep;
            if (e.action=="Orbit") {
                nav.azimuth+=e.value.x*1.35*dt;
                nav.tilt+=e.value.y*.85*dt;
            }
            if (e.action=="Look") {
                nav.azimuth-=e.value.x*.005;
                nav.tilt+=e.value.y*.004;
            }
            if (e.action=="Wheel" || e.action=="Dolly") {
                const double amount=e.value.x*(e.action=="Wheel" ? .16 : 1.65*dt);
                nav.goal=std::clamp(nav.goal*std::exp(-std::clamp(amount,-4.,4.)),closeM,orbitM);
                nav.cruising=false;
            }
            if (e.action.size()==5 && e.action.starts_with("Stop")) {
                nav.goal=stops.at(size_t(e.action[4]-'0'));
                nav.cruising=false;
            }
        }
        nav.tilt=std::clamp(nav.tilt,-.9,.9);
        nav.advance(dt);
        return true;
    }
};

inline void verifyCamera() {
    auto require=[](bool pass) { if (!pass) throw std::runtime_error("lunar camera check"); };
    Navigation nav;
    Pilot pilot;
    using E=platform::EventType;
    using K=platform::Key;
    auto key=[&](K k) {
        platform::Event e{};
        e.type=E::KeyDown;
        e.key=k;
        pilot.event(e);
        pilot.update(nav,1./60);
    };
    key(K::Equal);
    require(nav.distance<orbitM);
    pilot.cancel();
    nav={};
    pilot.update(nav,1./60);
    require(nav.goal==orbitM);
    auto* ctx=pilot.flow.context(Pilot::owner);
    require(ctx && !ctx->mappings.empty());
    require(pilot.flow.rebind(Pilot::owner,ctx->mappings.front().id,{input::Device::Keyboard,int(K::D)}));
    key(K::Right);
    require(nav.azimuth==0);
    key(K::D);
    require(nav.azimuth>0);
    pilot.cancel();
    nav={};
    platform::Event e{};
    e.type=E::MouseDown; pilot.event(e);
    e.type=E::MouseMove; e.x=20; pilot.event(e); pilot.update(nav,.01);
    require(nav.azimuth<0);
    const double yaw=nav.azimuth;
    e.type=E::FocusLost; pilot.event(e);
    e.type=E::MouseMove; e.x=60; pilot.event(e); pilot.update(nav,.01);
    require(nav.azimuth==yaw);
    nav={};
    nav.cruising=true;
    for (int i=0;i<2400;++i) {
        const auto d=nav.distance;
        nav.advance(1./60);
        const auto c=nav.camera(std::min(1.,200/nav.distance));
        require(nav.distance<=d && nav.distance>=closeM && nav.distance/d>.98 &&
                c.zNear>0 && c.zNear<c.distance && c.zFar>c.distance);
    }
    require(nav.distance==closeM);
}
} // namespace lunar::flight

#pragma once
#include "engine/platform/InputFlow.h"
#include "FlightTouch.h"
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
    bool cruising=false,showDetail=true,horizon=false;
    double east=0,south=0; // tangent-plane metres, never accumulated in renderer units
    // Web inspection feeds back last frame's metric clearance for movement.
    double moveHeight=orbitM;
    double solarOffset=0; // hours on a 24-part lunar solar day
    int siteStep=0;   // requested change of landing site, consumed by the flight

    void recenter() { east=south=0; }
    double yaw() const { return .08+azimuth+(horizon ? 1.30 : 0.); }
    void move(double right,double forward,double dt,bool globe=false) {
        if (globe) {
            // The orbital camera has a geographic frame. Below orbit, move
            // in the actual inspection view, including the horizon offset.
            const bool disk=distance>=700000. && !horizon;
            const double travel=(!disk && !horizon) ? std::min(distance,moveHeight) : distance;
            const double scale=std::min(travel,75000.)+
                825000.*blend(distance,700000.,orbitM);
            const double step=.65*scale*dt;
            const double angle=disk ? azimuth : yaw();
            const double c=std::cos(angle),s=std::sin(angle);
            east+=step*(right*c-forward*s);
            south-=step*(forward*c+right*s);
            return;
        }
        // Do not cross the entire regional map in a single orbital frame.
        const double step=.65*std::min(distance,12000.)*dt;
        const double c=std::cos(yaw()),s=std::sin(yaw());
        east+=step*(right*c-forward*s);
        south-=step*(forward*c+right*s);
    }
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
        c.yaw=float(yaw());
        c.fovY=float(.70-.16*close);
        c.distance=float(d*units);
        c.minDistance=c.distance*.001f;
        c.maxDistance=c.distance*100;
        c.zNear=float(.1*d*units);
        c.zFar=float(50*d*units);
        if (horizon) {
            c.pitch=float(std::clamp(.065+tilt,-.35,1.52));
            c.fovY=1.2f;
            c.zNear=float(.006*d*units);
        }
        return c;
    }
    // Move the entire orbit in the active landing frame. At high altitude
    // allow a wider pan, then converge on the surveyed patch on descent.
    // GPU-TWIN: exempt — one presentation camera per frame.
    template<class Height>
    void place(render::Camera3D& c,double units,bool away,Height heightAt,bool unbounded=false) {
        const double local=away ? 100. : 14.;
        const double radius=local+(12000.-local)*blend(distance,300.,30000.);
        const double reach=std::hypot(east,south);
        if (!unbounded && reach>radius) { east*=radius/reach; south*=radius/reach; }
        c.target.x+=float(east*units);
        c.target.z+=float(south*units);
        const double lift=horizon ? 1.65 : 0.;
        // A web target can travel far from the original point. Always
        // follow its actual elevation, including through a frame change.
        const double weight=unbounded ? 1. : 1-blend(distance,100.,300.);
        if (weight<=0) return;
        const auto eye=c.eye();
        const double target=heightAt(c.target.x/units,c.target.z/units)+lift;
        // A pitch correction alone can move the eye onto another slope.
        // Translate vertically instead so the sampled XZ stays exact.
        const double clearance=std::max(unbounded ? closeM : .15*distance,horizon ? 1.65 : 0.);
        const double floor=heightAt(eye.x/units,eye.z/units)+clearance-eye.y/units;
        c.target.y+=float(std::max(target*weight,floor)*units);
    }
};

struct Pilot {
    input::InputFlow flow;
    platform::InputFlowAdapter adapter{flow};
    FlightTouch touch;
    FlightTouch::ToolAt mouseHit=nullptr;
    bool toggleAstronaut=false,jump=false,toggleSound=false,resetClock=false;
    bool touchPointer=false;
    float scaleX=1,scaleY=1;
    bool havePointer=false;
    float lastX=0,lastY=0,aimX=0,aimY=0;
    bool aiming=false;
    static constexpr const char* owner="LunarFlight";

    bool dragged=false;
    bool global=false,select=false,wheel=false,resetSite=false;
    explicit Pilot(bool globe=false) : global(globe) {
        using namespace input;
        using K=platform::Key;
        MappingContext context{owner};
        flow.defineAction({"Orbit",ValueType::Axis2D});
        flow.defineAction({"Move",ValueType::Axis2D,{Modifier::normalize()}});
        flow.defineAction({"Boost",ValueType::Boolean});
        flow.defineAction({"Drag",ValueType::Boolean});
        flow.defineAction({"Look",ValueType::Axis2D});
        flow.defineAction({"Dolly",ValueType::Axis1D});
        flow.defineAction({"Wheel",ValueType::Axis1D});
        context.bind("Orbit",{Device::Keyboard,int(K::Right)});
        context.bind("Orbit",{Device::Keyboard,int(K::Left)},{Modifier::negate()});
        context.bind("Orbit",{Device::Keyboard,int(K::Up)},{Modifier::swapXY()});
        context.bind("Orbit",{Device::Keyboard,int(K::Down)},{Modifier::swapXY(),Modifier::negate()});
        context.bind("Move",{Device::Keyboard,int(K::D)});
        context.bind("Move",{Device::Keyboard,int(K::A)},{Modifier::negate()});
        context.bind("Move",{Device::Keyboard,int(K::W)},{Modifier::swapXY()});
        context.bind("Move",{Device::Keyboard,int(K::S)},{Modifier::swapXY(),Modifier::negate()});
        context.bind("Boost",{Device::Keyboard,int(K::LeftShift)});
        context.bind("Boost",{Device::Keyboard,int(K::RightShift)});
        // The chord must leave the button visible to SelectSurface on
        // release. Otherwise the first binding consumes every click.
        context.bind("Drag",{Device::MouseButton,0},{},{},!global);
        context.bind("Look",{Device::MouseAxis,0},{},{Trigger::chord("Drag")});
        context.bind("Look",{Device::MouseAxis,1},{Modifier::swapXY()},{Trigger::chord("Drag")});
        context.bind("Wheel",{Device::MouseWheel,1});
        context.bind("Dolly",{Device::Keyboard,int(K::Equal)});
        context.bind("Dolly",{Device::Keyboard,int(K::Minus)},{Modifier::negate()});
        auto press=[&](const std::string& action,K key) {
            flow.defineAction({action,ValueType::Boolean});
            context.bind(action,{Device::Keyboard,int(key)},{},{Trigger::pressed()});
        };
        press("Horizon",K::H);
        press("Reset",K::Home);
        if (!global) press("Cruise",K::Space);
        else {
            flow.defineAction({"SolarTime",ValueType::Axis1D});
            context.bind("SolarTime",{Device::Keyboard,int(K::J)},{Modifier::negate()});
            context.bind("SolarTime",{Device::Keyboard,int(K::L)});
            press("SolarReset",K::K);
            press("Astronaut",K::F);
            press("Jump",K::Space);
            flow.defineAction({"AimBeam",ValueType::Axis2D});
            context.bind("AimBeam",{Device::MouseAxis,0});
            context.bind("AimBeam",{Device::MouseAxis,1},{Modifier::swapXY()});
            flow.defineAction({"SelectSurface",ValueType::Boolean});
            context.bind("SelectSurface",{Device::MouseButton,0},{},{Trigger::released()});
        }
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
        touch.cancel();
        havePointer=dragged=aiming=touchPointer=false;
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
        if(global && (e.type==E::TouchBegin || e.type==E::TouchMove || e.type==E::TouchEnd)) {
            touch.sample(e);
            return;
        }
        if (e.type==E::MouseMove || e.type==E::MouseDown || e.type==E::MouseUp) {
            if(touchPointer) havePointer=touchPointer=false;
            if (e.type==E::MouseMove && havePointer && !e.deltaX && !e.deltaY) {
                e.deltaX=e.x-lastX/scaleX;
                e.deltaY=e.y-lastY/scaleY;
            }
            // Like a finger, the mouse reports window units, picking works in framebuffer pixels.
            lastX=e.x*scaleX;
            lastY=e.y*scaleY;
            havePointer=true;
        }
        adapter.onEvent(e);
    }
    bool update(Navigation& nav,double dt,bool boundedHorizon=true) {
        auto reset=[&] {
            resetSite=true;
            nav.goal=orbitM;
            nav.azimuth=nav.tilt=0;
            nav.cruising=nav.horizon=false;
            nav.recenter();
        };
        auto horizon=[&] {
            nav.horizon=!nav.horizon;
            nav.cruising=false;
            nav.tilt=0;
            if (nav.horizon) nav.set(16.);
        };
        select=wheel=resetSite=toggleAstronaut=jump=toggleSound=resetClock=false;
        const auto& events=flow.update(float(dt));
        const bool boost=std::any_of(events.begin(),events.end(),[](const auto& e) {
            return e.action=="Boost" && e.phase==input::Phase::Triggered;
        });
        for (const auto& e:events)
            if (e.action=="Drag" && e.phase==input::Phase::Started) dragged=false;
        for (const auto& e:events)
            if (e.action=="Look" && e.phase==input::Phase::Triggered && (e.value.x || e.value.y)) dragged=true;
        for (const auto& e:events) {
            if (e.phase!=input::Phase::Triggered) continue;
            if (e.action=="SolarTime")
                nav.solarOffset=std::remainder(nav.solarOffset+2.*dt*e.value.x,24.);
            if (e.action=="SolarReset") { resetClock=true; nav.solarOffset=0; }
            if (e.action=="AimBeam" && havePointer) {
                aiming=true;
                aimX=lastX;
                aimY=lastY;
            }
            if (e.action=="Astronaut") toggleAstronaut=true;
            if (e.action=="Jump") jump=true;
            if (e.action=="SelectSurface" && !dragged && havePointer) {
                // Both pointers use the same passive HUD geometry and command path.
                const int tool=mouseHit?mouseHit(lastX/scaleX,lastY/scaleY):FlightTouch::Scene;
                if(tool) touch.press=tool;
                else select=true;
            }
            if (e.action=="Quit") return false;
            if (e.action=="Reset") reset();
            if (e.action=="Horizon") horizon();
            if (e.action=="Move") nav.move(e.value.x,e.value.y,boost ? 5*dt : dt,global);
            if (e.action=="Cruise") { nav.horizon=false; nav.cruising=!nav.cruising; }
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
                wheel=wheel || (e.action=="Wheel" && amount!=0.);
                nav.goal=std::clamp(nav.goal*std::exp(-std::clamp(amount,-4.,4.)),closeM,orbitM);
                nav.cruising=false;
            }
            if (e.action.size()==5 && e.action.starts_with("Stop")) {
                nav.horizon=false;
                nav.goal=stops.at(size_t(e.action[4]-'0'));
                nav.cruising=false;
            }
        }
        if(global) {
            auto& t=touch;
            const int key=t.press?t.press:t.tool;
            if(t.used) {
                touchPointer=true;
                if(t.tap || t.pinch || t.lookX || t.lookY) {
                    havePointer=aiming=true;
                    lastX=aimX=(t.pinch?t.midX:t.x)*scaleX;
                    lastY=aimY=(t.pinch?t.midY:t.y)*scaleY;
                    select=t.tap;
                }
                nav.azimuth-=t.lookX*.007;
                nav.tilt+=t.lookY*.006;
                // Pinch and centroid motion come from the same contacts.
                // Keep the focus fixed during a pinch with small hand drift.
                if(std::hypot(t.panX,t.panY)>std::abs(t.pinch)*.55f)
                    nav.move(-t.panX,t.panY,.0028,true);
                else if(t.pinch) {
                    wheel=true;
                    nav.goal=std::clamp(nav.goal*std::exp(-.009*t.pinch),closeM,orbitM);
                    nav.cruising=false;
                }
            }
            const double step=t.press?std::max(.105,dt):dt;
            if(key==FlightTouch::Closer || key==FlightTouch::Farther) {
                nav.goal=std::clamp(nav.goal*std::exp((key==FlightTouch::Closer?-2.35:2.35)*step),closeM,orbitM);
                nav.cruising=false;
            }
            if(key==FlightTouch::Earlier || key==FlightTouch::Later)
                nav.solarOffset=std::remainder(nav.solarOffset+(key==FlightTouch::Earlier?-2.:2.)*step,24.);
            if(t.press==FlightTouch::ResetTime) { resetClock=true; nav.solarOffset=0; }
            if(t.press==FlightTouch::Horizon)horizon();
            if(t.press==FlightTouch::Orbit)reset();
            if(t.press==FlightTouch::Astronaut)toggleAstronaut=true;
            if(t.press==FlightTouch::Jump)jump=true;
            if(t.press==FlightTouch::Sound)toggleSound=true;
            t.flush();
        }
        nav.tilt=std::clamp(nav.tilt,global && nav.horizon ? -1.52 : -.9,.9);
        if (nav.horizon && boundedHorizon) nav.goal=std::clamp(nav.goal,2.,40.);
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
    {
        Pilot orbit(true);
        Navigation path;
        platform::Event e{};
        e.type=E::MouseDown; orbit.event(e); orbit.update(path,.02);
        e.type=E::MouseMove; e.x=20; orbit.event(e); orbit.update(path,.02);
        e.type=E::MouseUp; orbit.event(e); orbit.update(path,.02);
        require(!orbit.select);
        e.type=E::MouseDown; orbit.event(e); orbit.update(path,.02);
        e.type=E::MouseUp; orbit.event(e); orbit.update(path,.02);
        require(orbit.select);
    }
    {
        Pilot clock(true);
        Navigation path;
        platform::Event e{};
        e.type=E::KeyDown; e.key=K::L; clock.event(e);
        clock.update(path,.05,false);
        require(std::abs(path.solarOffset-.1)<1.e-6);
        clock.cancel();
        clock.update(path,.05,false);
        require(std::abs(path.solarOffset-.1)<1.e-6);
        e.key=K::J; clock.event(e);
        clock.update(path,.1,false);
        require(std::abs(path.solarOffset+.1)<1.e-6);
        e.type=E::KeyUp; clock.event(e);
        e.type=E::KeyDown; e.key=K::K; clock.event(e);
        clock.update(path,.05,false);
        require(path.solarOffset==0 && path.distance==orbitM && path.azimuth==0);
    }
    for (auto shift:{K::LeftShift,K::RightShift}) {
        Pilot walk(true);
        Navigation path;
        path.set(17); path.moveHeight=closeM;
        platform::Event e{};
        e.type=E::KeyDown; e.key=K::W; walk.event(e);
        const auto travel=[&] {
            auto start=path;
            walk.update(path,.05,false);
            return std::hypot(path.east-start.east,path.south-start.south);
        };
        const double normal=travel();
        require(normal>0.);
        e.key=shift; walk.event(e);
        require(std::abs(travel()-normal*5)<1.e-9 && std::abs(travel()-normal*5)<1.e-9);
        e.type=E::KeyUp; walk.event(e);
        require(std::abs(travel()-normal)<1.e-9);
        walk.cancel();
        require(travel()==0.);
    }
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
    require(pilot.flow.rebind(Pilot::owner,ctx->mappings.front().id,{input::Device::Keyboard,int(K::B)}));
    key(K::Right);
    require(nav.azimuth==0);
    key(K::B);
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
    // Identical platform events reach InputFlow in native and web hosts.
    key(K::H);
    require(nav.horizon && nav.distance==16);
    pilot.cancel();
    const double heading=nav.yaw();
    key(K::W);
    const double step=.65*16/60;
    require(std::abs(nav.east+step*std::sin(heading))<1e-6 &&
            std::abs(nav.south+step*std::cos(heading))<1e-6);
    nav.recenter();
    key(K::D);
    require(std::abs(std::hypot(nav.east,nav.south)-step)<1e-6);
    const auto east=nav.east,south=nav.south;
    e.type=E::FocusLost; pilot.event(e); pilot.update(nav,.1);
    require(nav.east==east && nav.south==south);
    nav.recenter();
    key(K::S);
    require(nav.east>0 && nav.south>0);
    pilot.cancel();
    nav.recenter();
    key(K::A);
    require(nav.east<0 && nav.south>0);
    pilot.cancel();
    e.type=E::MouseWheel; e.wheelY=1; pilot.event(e); pilot.update(nav,.01);
    const double zoom=nav.goal;
    require(zoom<16 && nav.distance<16);
    pilot.update(nav,.01);
    require(nav.goal==zoom); // wheel deltas are consumed only once
    e.wheelY=-2; pilot.event(e); pilot.update(nav,.01);
    require(nav.goal>16);
    auto slope=[](double x,double z){ return .6*x+.4*z; };
    nav.east=300;
    auto low=nav.camera(1);
    nav.place(low,1,true,slope);
    const auto eye=low.eye();
    require(std::hypot(nav.east,nav.south)<=100.0001 &&
            eye.y>=slope(eye.x,eye.z)+1.64);
    auto local=nav.camera(1);
    nav.place(local,1,false,slope);
    require(std::hypot(nav.east,nav.south)<=14.0001);
    pilot.cancel();
    key(K::H);
    require(!nav.horizon);
    pilot.cancel();
    key(K::H);
    require(nav.horizon);
    key(K::Home);
    require(!nav.horizon && nav.goal==orbitM && !nav.east && !nav.south);
    pilot.cancel();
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

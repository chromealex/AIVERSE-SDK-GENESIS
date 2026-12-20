#pragma once
#include "engine/platform/InputFlow.h"
#include <algorithm>
#include <cmath>

namespace lunar::flight {
// GPU-TWIN: exempt — per-event local viewport input. The platform adapter
// owns contact slots, pinch and centroid deltas. Evaluate on each sample so
// a tap between render submissions cannot vanish or turn into a mouse click.
struct FlightTouch {
    using ToolAt=int(*)(float,float);
    ToolAt hit=nullptr;
    aiverse::lib::gameplay::inputflow::InputFlow flow;
    aiverse::platform::InputFlowAdapter adapter{flow};
    enum Tool { Scene, Closer, Farther, Horizon, Orbit, Earlier, Later, ResetTime, Astronaut, Jump, Sound };
    int tool=Scene,press=Scene;
    bool primary=false,second=false,blocked=false,drag=false,tap=false,used=false;
    float x=0,y=0,originX=0,originY=0,midX=0,midY=0;
    float lookX=0,lookY=0,panX=0,panY=0,pinch=0;
    FlightTouch() {
        using namespace aiverse::lib::gameplay::inputflow;
        MappingContext c{"LunarFlight.Touch"};
        for(auto name:{"Primary","Secondary","Extra"})flow.defineAction({name,ValueType::Boolean});
        c.bind("Primary",{Device::Touch,0,0});
        c.bind("Secondary",{Device::Touch,0,1});
        c.bind("Extra",{Device::Touch,0,2});
        flow.defineAction({"OrbitTouch",ValueType::Axis2D});
        c.bind("OrbitTouch",{Device::Touch,1,0});
        c.bind("OrbitTouch",{Device::Touch,2,0},{Modifier::swapXY()});
        flow.defineAction({"PanTouch",ValueType::Axis2D});
        c.bind("PanTouch",{Device::Touch,4,0});
        c.bind("PanTouch",{Device::Touch,5,0},{Modifier::swapXY()});
        flow.defineAction({"Pinch",ValueType::Axis1D});
        c.bind("Pinch",{Device::Touch,3,0});
        flow.registerContext(std::move(c));
        flow.activateContext("LunarFlight.Touch",0);
    }
    void flush() {
        lookX=lookY=panX=panY=pinch=0;
        press=Scene;
        tap=used=false;
    }
    void cancel() {
        adapter.focusLost();
        primary=second=blocked=drag=false;
        tool=Scene;
        flush();
    }
    void sample(const aiverse::platform::Event& raw) {
        using namespace aiverse::lib::gameplay::inputflow;
        adapter.onEvent(raw);
        const auto& events=flow.update(0);
        used=true;
        for(const auto& e:events) if(e.phase==Phase::Started) {
            if(e.action=="Primary") {
                primary=true;
                originX=x=raw.x;
                originY=y=raw.y;
                blocked=second;
                drag=tap=false;
                tool=hit && !blocked ? hit(x,y) : Scene;
                if(tool)press=tool;
            }
            if(e.action=="Secondary") {
                second=blocked=true;
                midX=(x+raw.x)*.5f;
                midY=(y+raw.y)*.5f;
                tool=press=Scene;
                tap=false;
            }
            if(e.action=="Extra")blocked=true;
        }
        for(const auto& e:events) if(e.phase==Phase::Triggered) {
            if(e.action=="OrbitTouch" && primary && !blocked) {
                x+=e.value.x;
                y+=e.value.y;
                if(tool) {
                    if(hit(x,y)!=tool) {
                        tool=press=Scene;
                        blocked=true;
                    }
                    continue;
                }
                if(!drag && std::hypot(x-originX,y-originY)>6) {
                    drag=true;
                    lookX+=x-originX;
                    lookY+=y-originY;
                } else if(drag) {
                    lookX+=e.value.x;
                    lookY+=e.value.y;
                }
            }
            if(e.action=="PanTouch") {
                midX+=e.value.x;
                midY+=e.value.y;
                panX+=e.value.x;
                panY+=e.value.y;
            }
            if(e.action=="Pinch")pinch+=e.value.x;
        }
        for(const auto& e:events) if(e.phase==Phase::Completed) {
            if(e.action=="Primary") {
                tap=primary && !tool && !blocked && !drag;
                primary=false;
                tool=Scene;
            }
            if(e.action=="Secondary")second=false;
        }
    }
};
}

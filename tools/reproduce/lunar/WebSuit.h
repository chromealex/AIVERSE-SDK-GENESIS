#pragma once
#include "FlightCamera.h"

// GPU-TWIN: exempt — one viewer's InputFlow state and rigid presentation pose.
namespace lunar::flight {
struct EVA {
    bool active=false;
    double jumpTime=0,lift=0,phase=0,stride=0;
    Navigation saved;
    std::vector<aiverse::render::mat4> joints;

    void step(Navigation& nav,const Navigation& old,double dt,bool jump) {
        nav.set(1.7);
        nav.horizon=nav.cruising=false;
        const double dx=nav.east-old.east,dz=nav.south-old.south;
        const double travel=std::hypot(dx,dz),step=std::min(travel,2.1*dt);
        if(travel>0) {
            nav.east=old.east+dx*step/travel;
            nav.south=old.south+dz*step/travel;
        }
        if(jump && !jumpTime)jumpTime=.00001;
        if(jumpTime) {
            jumpTime+=dt;
            lift=std::max(0.,jumpTime*(1.15-.81*jumpTime));
            if(!lift)jumpTime=0;
        }
        phase=std::fmod(phase+step*4.85,6.283185307);
        stride=std::lerp(stride,std::min(1.,step/std::max(.0001,2.1*dt)),std::min(1.,dt*12.));
        if(stride<.001)stride=0;
    }
    void animate(const aiverse::render::Model& model) {
        using M=aiverse::render::mat4;
        joints.resize(model.nodes.size());
        for(size_t i=0;i<model.nodes.size();++i) {
            const auto& n=model.nodes[i];
            const auto& name=n.name;
            const float swing=float(stride*std::sin(phase))*(name.ends_with("L")?1.f:-1.f);
            const float bend=float(lift)*1.5f;
            float pitch=0;
            if(name.starts_with("Thigh"))pitch=-.46f*swing-bend;
            if(name.starts_with("Shin"))pitch=.62f*std::max(0.f,swing)+1.4f*bend;
            if(name.starts_with("Foot"))pitch=-.18f*swing-.4f*bend;
            if(name.starts_with("Arm"))pitch=.36f*swing-.22f-bend;
            if(name.starts_with("Forearm"))pitch=-.65f;
            auto local=M::translate(n.t)*M::rotateX(pitch);
            // The camera is inside the helmet. Suppress its inner shell.
            if(name=="Head")local=local*M::scale({.001f,.001f,.001f});
            joints[i]=n.parent<0?local:joints[n.parent]*local;
        }
    }
};
}

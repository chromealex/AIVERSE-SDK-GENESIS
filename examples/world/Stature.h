#pragma once
// Lays a self (src/Self.h) on the bones of the body its people share: limbs longer or thicker, a head as large as its age has it, a trunk full or lean. Nothing of the mesh is copied: the
// matrices of the bones, which go to the card for every one of them anyway, are other ones. A bone stretched along itself carries what hangs on it farther out, so nothing comes apart,
// and the hips rise by as much as the legs are longer, less when it sits.
#include "../../src/Self.h"
#include "engine/render/Animation.h"
#include "engine/render/Model.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace genesis::world {

class Stature {
public:
    using Self=aiverse::genesis::selves::Self; using Model=aiverse::render::Model; using Pose=aiverse::render::Pose; using mat4=aiverse::render::mat4; using float3=aiverse::render::float3;
    /// Every bone of the body by what it is. any(): the bones lie in the axes of the model, as those of made bodies do, and there are such among them as one can tell.
    static Stature make(const Model& m, const Pose& rest) {
        Stature o; std::vector<mat4> world; aiverse::render::worldMatrices(m,rest,world); const auto n=m.nodes.size(); const auto starts=[](const std::string& s, const char* p) { return s.rfind(p,0)==0; }; o.bones_.resize(n); int hips=-1, chest=-1;
        for (std::size_t i=0;i<n;++i) { for (int r=0;r<3;++r) for (int c=0;c<3;++c) if (std::fabs(world[i].at(r,c)-(r==c ? 1.f : 0.f))>1e-3f && m.nodes[i].mesh<0 && m.nodes[i].name!="mouth") return {}; const auto& s=m.nodes[i].name; auto& b=o.bones_[i]; b.parent=m.nodes[i].parent; if (b.parent>=int(i)) return {}; b.at={world[i].at(0,3),world[i].at(1,3),world[i].at(2,3)};
            const Part up=b.parent>=0 ? o.bones_[std::size_t(b.parent)].part : Other;
            b.part=s=="head" ? Head : starts(s,"ear") ? Ear : up==Head || up==Ear ? Head : starts(s,"neck") ? Neck : s=="pelvis" || s=="chest" || starts(s,"spine") ? Trunk : starts(s,"femur") || starts(s,"tibia") || starts(s,"cannon") ? Leg : starts(s,"arm") && s.back()!='2' ? Arm : Other;
            if (s=="pelvis") hips=int(i); if (s=="chest") chest=int(i); if (b.part==Leg) o.legs_=true; if (starts(s,"toe") && up==Leg) o.feet_.push_back(int(i)); if (b.part==Head && o.head_<0) o.head_=int(i); }
        if (hips<0 || chest<0) return {}; o.hips_=hips; const auto unit=[](float3 v) { const float l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); return l>1e-6f ? v*(1/l) : float3{0,1,0}; }; const float3 up=unit(o.bones_[std::size_t(chest)].at-o.bones_[std::size_t(hips)].at);
        for (std::size_t i=0;i<n;++i) { auto& b=o.bones_[i]; b.way=up; if (b.part!=Leg && b.part!=Arm && b.part!=Neck) continue; if (b.parent>=0 && o.bones_[std::size_t(b.parent)].part==b.part) b.way=o.bones_[std::size_t(b.parent)].way; for (std::size_t k=i+1;k<n;++k) if (m.nodes[k].parent==int(i)) { b.way=unit(world_(world[k])-b.at); break; } }
        o.any_=true; return o;
    }
    bool any() const { return any_; }
    int head() const { return head_; }
    /// Moves the joints of a pose; before the matrices are made of it.
    void joints(const Self& s, Pose& p) const {
        if (!any_ || p.size()<bones_.size()) return; const float stands=legs_ ? std::clamp((p[0].t.y+drop(p))/std::max(bones_[std::size_t(hips_)].at.y,1e-3f),0.f,1.f) : 0;
        for (std::size_t i=0;i<bones_.size();++i) if (bones_[i].parent>=0) p[i].t=stretched(s,std::size_t(bones_[i].parent),p[i].t); p[0].t.y+=stands*rise(s);
    }
    /// The matrix of a bone, which takes points of the mesh to where they are, with the flesh round the bone as thick and long as this one has it.
    mat4 flesh(const Self& s, std::size_t bone, mat4 m) const {
        if (!any_ || bone>=bones_.size() || bones_[bone].part==Other) return m; const float3 at=bones_[bone].at; mat4 o=m; const float3 e[3]{stretched(s,bone,{1,0,0}),stretched(s,bone,{0,1,0}),stretched(s,bone,{0,0,1})}, off=at-stretched(s,bone,at);
        for (int r=0;r<3;++r) { const float x=m.at(r,0), y=m.at(r,1), z=m.at(r,2); for (int c=0;c<3;++c) o.m[c*4+r]=x*e[c].x+y*e[c].y+z*e[c].z; o.m[12+r]=m.at(r,3)+x*off.x+y*off.y+z*off.z; } return o;
    }
private:
    enum Part { Other, Trunk, Leg, Arm, Neck, Head, Ear };
    struct Bone { Part part=Other; int parent=-1; float3 at, way{0,1,0}; };
    static float3 world_(const mat4& m) { return {m.at(0,3),m.at(1,3),m.at(2,3)}; }
    float3 stretched(const Self& s, std::size_t i, float3 v) const {
        const Bone& b=bones_[i]; float along=1, across=1; switch (b.part) { case Trunk: across=s.trunk; break; case Leg: along=s.leg; across=s.legs; break; case Arm: along=s.arm; across=s.arms; break; case Neck: along=s.neck; across=.5f*(s.trunk+s.head); break; case Head: along=across=s.head; break; case Ear: along=across=s.head*s.ear; break; case Other: return v; }
        const float t=(v.x*b.way.x+v.y*b.way.y+v.z*b.way.z)*(along-across); return v*across+b.way*t;
    }
    float drop(const Pose& p) const { float y=0; for (int i=hips_;i>0;i=bones_[std::size_t(i)].parent) y+=p[std::size_t(i)].t.y; return y; }
    /// How much higher the root stands for the feet to be where they were.
    float rise(const Self& s) const {
        if (feet_.empty()) return 0; float sum=0; for (const int f:feet_) { float y=0; for (int i=f;bones_[std::size_t(i)].parent>=0;i=bones_[std::size_t(i)].parent) { const auto up=std::size_t(bones_[std::size_t(i)].parent); const float3 own=bones_[std::size_t(i)].at-bones_[up].at; y+=stretched(s,up,own).y-own.y; } sum+=y; } return -sum/float(feet_.size());
    }
    std::vector<Bone> bones_; std::vector<int> feet_; int hips_=0, head_=-1; bool any_=false, legs_=false;
};

} // namespace genesis::world

#pragma once
// What a body does that is armed instead of fast (Deed::Guard). Its bones say how: one named "shell" carries a house to draw into, those named
// "quill" or "curl" carry stiff hairs that stand up, and with "curl" the back bends until the nose is under the belly.
// It goes over the pose of lying where the body can lie (Moves.h): the legs are under it then. No renderer.
#include "Moves.h"
#include <algorithm>

namespace genesis::world {

struct Guard {
    using Pose=aiverse::render::Pose; using quat=aiverse::render::quat; using float3=aiverse::render::float3;
    bool shell=false, curls=false; std::vector<int> neck, quills, back; std::vector<float> side; int head=-1; double lift=0;
    bool any() const { return shell || !quills.empty(); }

    static bool starts(const std::string& s, const char* p) { return s.rfind(p,0)==0; }
    static bool shelled(const aiverse::render::Model& m) { return std::any_of(m.nodes.begin(),m.nodes.end(),[](const auto& n) { return n.name=="shell"; }); }
    static Guard find(const aiverse::render::Model& m, const Pose& rest) {
        Guard g; std::vector<aiverse::render::mat4> w; aiverse::render::worldMatrices(m,rest,w);
        for (int i=0;i<int(m.nodes.size());++i) { const auto& s=m.nodes[std::size_t(i)].name; if (s=="shell") g.shell=true; else if (s=="head") g.head=i; else if (starts(s,"neck")) g.neck.push_back(i); else if (starts(s,"spine") || starts(s,"chest")) g.back.push_back(i);
            else if (starts(s,"quill") || starts(s,"curl")) { g.quills.push_back(i); g.side.push_back(w[std::size_t(i)].at(0,3)); g.curls|=s[0]=='c'; } }
        if (g.back.size()>1) g.lift=aiverse::render::length(float3{w[std::size_t(g.back.back())].at(0,3)-w[std::size_t(g.back[0])].at(0,3),w[std::size_t(g.back.back())].at(1,3)-w[std::size_t(g.back[0])].at(1,3),w[std::size_t(g.back.back())].at(2,3)-w[std::size_t(g.back[0])].at(2,3)});
        return g; }
    /// turn(bone, quat): about an axis of the model at rest. much: 0..1; t: seconds.
    template<class Turn> void pose(Pose& p, const Turn& turn, float much, float t) const {
        const auto pitch=[](float a) { return quat::axisAngle({1,0,0},a); };
        if (shell) { for (int n:neck) if (n!=neck.front()) p[std::size_t(n)].t=p[std::size_t(n)].t*(1-.80f*much); if (head>=0) p[std::size_t(head)].t=p[std::size_t(head)].t*(1-.80f*much); if (!neck.empty()) turn(neck[0],pitch(.10f*much)); if (head>=0) turn(head,pitch((.05f+.02f*std::sin(t*.9f))*much)); }
        const float shiver=.05f*std::sin(t*23.f)*std::max(0.f,std::sin(t*1.3f)); for (std::size_t i=0;i<quills.size();++i) turn(quills[i],pitch((.50f+shiver)*much));
        if (curls) { for (std::size_t i=1;i<back.size();++i) turn(back[i],pitch(.36f*much)); for (int n:neck) turn(n,pitch(.48f/float(neck.size())*much)); if (head>=0) turn(head,pitch(.30f*much)); if (!back.empty()) p[std::size_t(back[0])].t.y+=float(lift*.12)*much; }
        else if (!quills.empty()) for (int n:neck) turn(n,pitch(.30f/float(neck.size())*much));
    }
};

} // namespace genesis::world

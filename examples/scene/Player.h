// The player figure of the demo scenes: a lofted humanoid (src/MorphHumanoid.h, MorphLoft.h) with
// Walk / Run / Idle / Crouch clips, built in process at start (tens of milliseconds) and cached next
// to the creature bakes. Replaces the capsule of earlier versions.
//
// Clip choice: standing -> Idle (Crouch when crouched), moving -> Walk, faster than 1.6x the walk
// speed -> Run; a crouched move plays Walk at its own slower pace. The phase advances by distance
// over stride, so the feet keep their footfalls at any speed.
// The face blinks every 4 s and can hold an expression (expression()): blendshapes on one face skin
// (MorphFace.h), the hair is fur shells (MorphFur.h).
// Limitations: no blending between clips (a switch is a cut; the baked WalkToRun / RunToWalk
// transitions are in the GLB for engines that want them), no turning lean, the feet do not follow
// the terrain slope, and a mounted player just stands in Idle on the mount's back.
#pragma once
#include "Bake.h"
#include "Creatures.h"
#include <cmath>
#include <cstdio>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace aiverse::genesis::scene {

class PlayerFigure {
public:
    // Bake (or reuse) the figure in `dir` and load it. False when it cannot be built or loaded.
    bool load(gfx::Device& dev,const std::filesystem::path& dir,const morph::HumanoidLook& look={}) {
        // Bump the number when the figure, the loft mesher or the clips change: old files are not reused.
        char name[96];
        std::snprintf(name,sizeof name,"player-4-%.3f-%.3f.glb",look.height,look.build);
        const auto glb=dir/name;
        try {
            if (!std::filesystem::exists(glb) || !std::filesystem::exists(glb.string()+".json")) {
                std::filesystem::create_directories(dir);
                bake::Options o;
                o.fur=true;   // hair shells (MorphFur.h)
                const auto r=bake::bakeHumanoid(look,o);
                std::ofstream(glb.string()+".part",std::ios::binary)<<r.glb;
                std::ofstream(glb.string()+".json",std::ios::binary)<<bake::meta(r);
                std::filesystem::rename(glb.string()+".part",glb);
            }
        } catch (const std::exception& e) {
            std::fprintf(stderr,"player figure: %s\n",e.what());
            return false;
        }
        body_=loadBody(dev,glb);
        if (!body_) return false;
        const auto& m=*body_->model;
        run_=m.findClip("Run"); crouch_=m.findClip("Crouch");
        blink_=m.findClip("Blink");
        return true;
    }
    void release(gfx::Device& dev) { releaseBody(dev,body_); }

    // A facial expression layered over the body clip: "Smile", "Frown", "Surprise", "Talk", or "" for
    // none (the eyes still blink). Face clips move only the eyes, brows and lips (MorphHumanoid.h).
    void expression(const char* name) {
        face_=body_ && name && *name ? body_->model->findClip(name) : -1;
    }
    bool ready() const { return body_!=nullptr; }

    // Advance by one frame of movement at `speed` m/s.
    void step(float dt,float speed,bool crouched) {
        if (!body_) return;
        const auto& b=*body_;
        const float walkSpeed=std::max(b.speed,.3f);
        int clip=crouched ? (crouch_>=0 ? crouch_ : b.idle) : b.idle;
        float rate=crouched ? .35f : .25f;   // idle and crouch loops: their own slow breathing
        if (speed>.05f) {
            const bool running=!crouched && speed>1.6f*walkSpeed && run_>=0;
            clip=running ? run_ : b.walk;
            // Distance over stride; the run's stride scales with its speed (cycle time held).
            const float stride=running ? std::max(b.stride*speed/walkSpeed*.5f,b.stride) : b.stride;
            rate=speed/std::max(stride,.1f);
        }
        if (clip!=clip_) { clip_=clip; phase_=0; }
        phase_=std::fmod(phase_+dt*rate,1.f);
        faceTime_+=dt;
    }

    // Draw at the ground point (x, y, z), facing `facing` (radians, scene convention: 0 = +X).
    void draw(render::Renderer3D& r,float x,float y,float z,float facing,render::float4 tint={1,1,1,1},float scale=1) {
        if (!body_) return;
        const auto& b=*body_;
        const auto& m=*b.model;
        render::Pose pose;
        render::bindPose(m,pose);
        if (clip_>=0) {
            const auto& c=m.clips[std::size_t(clip_)];
            sampleClip(c,phase_*c.duration,pose);
        }
        // Face layer: blinking always, an expression on top (it owns the eyes while it plays).
        for (int f:{blink_,face_})
            if (f>=0) {
                const auto& c=m.clips[std::size_t(f)];
                sampleClip(c,std::fmod(faceTime_,std::max(c.duration,.01f)),pose);
            }
        render::worldMatrices(m,pose,scratch_);
        render::ModelDraw d;
        d.model=&m;
        d.nodeWorld=&scratch_;
        d.pose=&pose;   // blendshape weights: the face skin of Talk / Smile / Frown / Surprise
        // Morphospace +Z forward -> scene +X forward; feet on the ground point.
        d.world=render::mat4::translate({x,y,z})*render::mat4::rotateY(-facing)*render::mat4::rotateY(1.5707963f)*
                render::mat4::scale({scale,scale,scale})*render::mat4::translate({-b.centreX,-b.ground,-b.centreZ});
        d.tint=tint;
        r.drawModel(d);
        // Where the head is now (a suit's helmet goes around it): the first node named head.
        if (headNode_==-2) {
            headNode_=-1;
            for (std::size_t i=0;i<m.nodes.size();++i) {
                std::string n=m.nodes[i].name;
                for (auto& ch:n) ch=char(std::tolower(static_cast<unsigned char>(ch)));
                if (n.find("head")!=std::string::npos) { headNode_=int(i); break; }
            }
        }
        if (headNode_>=0 && std::size_t(headNode_)<scratch_.size()) {
            const auto w=d.world*scratch_[std::size_t(headNode_)];
            head_={w.m[12],w.m[13],w.m[14]};
        } else head_={x,y+1.55f,z};
    }
    // The head's world position after the last draw.
    render::float3 head() const { return head_; }

private:
    std::unique_ptr<BakedBody> body_;
    int run_=-1, crouch_=-1, clip_=-1, blink_=-1, face_=-1;
    float phase_=0, faceTime_=0;
    std::vector<render::mat4> scratch_;
    int headNode_=-2;   // -2: not looked up yet, -1: none
    render::float3 head_{};
};

} // namespace aiverse::genesis::scene

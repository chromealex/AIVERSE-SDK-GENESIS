// Real creature bodies for the demo scene: baked GLBs from the C++ mesher, cached on disk per breed
// (Lineage.h), baked in the background by genesis_bake child processes, drawn skinned with their
// own gait clips. Until a breed's GLB is ready (or when its bake fails) the scene keeps drawing the
// primitive body of Body.h / Critters.h, so the window never waits for the mesher.
//
// Without a baker (empty path: Android, where an app cannot spawn one) the Bakery only reads the
// cache: breeds baked on a desktop and copied over are ready, the rest keep primitive bodies.
//
// Cache: <dir>/<key>.glb and <key>.glb.json (Bake.h sidecar); <key>.failed holds the log of a bake
// that failed on every rung, so it is not retried on every launch (delete it to retry). The key
// includes the bake version, seed, gravity and the full vector: a changed plan bakes anew.
//
// GLB frame: Morphospace, +Z forward, +Y up, +X left, metres at the plan's real size. Scene body
// frame: +X forward. rotateY(+90 degrees) maps one onto the other. The world.py
// sidecar declares +X, so those bodies already face the correct direction.
#pragma once
#include "Lineage.h"
#include "Animate.h"
#include "engine/render/Animation.h"
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include "engine/platform/PluginJson.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <sstream>
#include <thread>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace aiverse::genesis::scene {

// A loaded breed: the GPU model plus what the sidecar says about its gait and legs.
struct BakedBody {
    std::unique_ptr<render::Model> model;
    int walk=-1, idle=-1;           // clip indices, -1 when the plan has no walking legs
    std::vector<int> legNodes;      // first joint of each walking leg (node index)
    float ground=0, hip=0;          // Morphospace y of the lowest vertex and of the hips
    float stride=0, speed=0, cycle=0;
    float centreX=0, centreY=0, centreZ=0;   // bind-pose bounds centre
    float length=1;                  // extent along the model's forward axis
    float heading=1.5707963f;         // rotate Morphospace +Z or world.py +X into scene +X
    std::string pattern;
    int faces=0;
    animate::Library anim;           // clips by role for the behaviour-driven choice (src/Animate.h)
};

inline std::string slurp(const std::filesystem::path& p) {
    std::ifstream in(p,std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in),{});
}

class Bakery {
public:
    enum class State { queued, baking, ready, failed };

    Bakery(std::filesystem::path dir,std::string baker,int workers,int timeoutS)
        : dir_(std::move(dir)), baker_(std::move(baker)), timeout_(timeoutS) {
        std::error_code ec;
        std::filesystem::create_directories(dir_,ec);
        if (!baker_.empty()) for (int i=0;i<std::max(workers,1);++i) threads_.emplace_back([this] { work(); });
    }
    ~Bakery() {
        { std::lock_guard<std::mutex> l(m_); stop_=true; }
        cv_.notify_all();
        for (auto& t:threads_) t.join();
    }

    const std::filesystem::path& dir() const { return dir_; }
    std::filesystem::path glb(const std::string& key) const { return dir_/(key+".glb"); }

    // Ask for a breed. A cached GLB is ready at once; otherwise the bake is queued.
    void want(const Breed& b) {
        std::lock_guard<std::mutex> l(m_);
        if (state_.count(b.key)) return;
        if (std::filesystem::exists(glb(b.key)) && std::filesystem::exists(glb(b.key).string()+".json")) { state_[b.key]=State::ready; return; }
        if (baker_.empty() || std::filesystem::exists(dir_/(b.key+".failed"))) { state_[b.key]=State::failed; return; }
        state_[b.key]=State::queued;
        jobs_.push_back(b);
        cv_.notify_one();
    }
    State state(const std::string& key) const {
        std::lock_guard<std::mutex> l(m_);
        const auto it=state_.find(key);
        return it==state_.end() ? State::failed : it->second;
    }
    bool busy() const {
        std::lock_guard<std::mutex> l(m_);
        for (const auto& [k,s]:state_) if (s==State::queued || s==State::baking) return true;
        return false;
    }
    // Drop queued jobs of an old world (running bakes finish into the cache).
    void clear() {
        std::lock_guard<std::mutex> l(m_);
        for (const auto& b:jobs_) state_.erase(b.key);
        jobs_.clear();
    }

private:
    static constexpr int kCancelled=-2;   // shutdown must not poison the on-disk cache
    // Run the baker with a wall-clock limit. Returns the exit status (-1: timeout or no process).
    int run(const std::vector<std::string>& args,const std::filesystem::path& log) {
#if defined(__ANDROID__)
        (void)args; (void)log;
        return -1;   // no child processes in an app (posix_spawn needs API 28; minSdk is 26)
#else
        std::vector<char*> argv;
        for (const auto& a:args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        posix_spawn_file_actions_t fa;
        posix_spawn_file_actions_init(&fa);
        posix_spawn_file_actions_addopen(&fa,1,"/dev/null",O_WRONLY,0);
        posix_spawn_file_actions_addopen(&fa,2,log.c_str(),O_WRONLY|O_CREAT|O_APPEND,0644);
        pid_t pid=0;
        const int rc=posix_spawn(&pid,argv[0],&fa,nullptr,argv.data(),environ);
        posix_spawn_file_actions_destroy(&fa);
        if (rc!=0) return -1;
        const auto start=std::chrono::steady_clock::now();
        for (;;) {
            int status=0;
            if (waitpid(pid,&status,WNOHANG)==pid) return WIFEXITED(status) ? WEXITSTATUS(status) : 128+WTERMSIG(status);
            bool quit;
            { std::lock_guard<std::mutex> l(m_); quit=stop_; }
            if (quit || std::chrono::steady_clock::now()-start>std::chrono::seconds(timeout_)) {
                kill(pid,SIGKILL);
                waitpid(pid,&status,0);
                return quit ? kCancelled : -1;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
#endif
    }

    void bake(const Breed& b) {
        const auto vec=dir_/(b.key+".vector.json");
        std::ofstream(vec)<<b.vector;
        const auto log=dir_/(b.key+".log");
        std::filesystem::remove(log);
        const auto out=glb(b.key);
        char gravity[32];
        std::snprintf(gravity,sizeof gravity,"%.3f",double(b.gravityMilliG)/1000.);
        // A crash (the mesher is not robust on every plan yet) loses only its rung: the baker writes
        // the rung it is on to <out>.rung, and the retry starts one further down the ladder.
        // The one-skin body (MorphBlend.h, the same that the kit and the atlas show) goes first; it has a
        // single rung, so a plan it cannot mesh falls back to the ladder of the SDF mesher.
        bool blend=!b.loft;
        for (int start=0,tries=0;tries<4;++tries) {
            std::vector<std::string> args{baker_,vec.string(),out.string(),"--seed",std::to_string(b.seed),"--gravity",gravity,
                                          "--start",std::to_string(start)};
            if (!b.walk) args.push_back("--no-walk");
            if (b.loft) args.push_back("--loft");
            if (blend) args.insert(args.end(),{"--blend","--no-lods"});   // Crowd.h makes the skinned levels
            args.push_back("--faces");                  // blendshape faces in Fear / Threat / Curious
            if (sceneFur()) args.push_back("--fur");    // fur shells / feather cards (opt-in)
            if (!b.coat.empty()) {
                const auto coat=dir_/(b.key+".coat.json");
                std::ofstream(coat)<<b.coat;
                args.push_back("--coat");
                args.push_back(coat.string());
            }
            const int rc=run(args,log);
            if (rc==kCancelled) return;
            if (rc==0 && std::filesystem::exists(out)) {
                std::lock_guard<std::mutex> l(m_);
                state_[b.key]=State::ready;
                return;
            }
            if (blend) { blend=false; start=0; --tries; continue; }
            if (rc==1 || rc==-1) break;   // every rung failed, or too slow
            const std::string rung=slurp(out.string()+".rung");
            start=(rung.empty() ? start : std::atoi(rung.c_str()))+1;
        }
        std::filesystem::copy_file(log,dir_/(b.key+".failed"),std::filesystem::copy_options::overwrite_existing);
        std::lock_guard<std::mutex> l(m_);
        state_[b.key]=State::failed;
    }

    void work() {
        for (;;) {
            Breed b;
            {
                std::unique_lock<std::mutex> l(m_);
                cv_.wait(l,[&] { return stop_ || !jobs_.empty(); });
                if (stop_) return;
                b=jobs_.front();
                jobs_.pop_front();
                state_[b.key]=State::baking;
            }
            const auto t0=std::chrono::steady_clock::now();
            std::printf("bake start %s line %d key %s\n",bodyplan::name(b.niche),b.line,b.key.c_str());
            std::fflush(stdout);
            bake(b);
            const auto outcome=state(b.key);
            const auto* label=outcome==State::ready ? "done" : outcome==State::failed ? "FAILED" : "cancelled";
            std::printf("bake %s %s line %d in %.1f s\n",label,bodyplan::name(b.niche),b.line,
                std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count());
            std::fflush(stdout);
        }
    }

    std::filesystem::path dir_;
    std::string baker_;
    int timeout_=240;
    mutable std::mutex m_;
    std::condition_variable cv_;
    std::deque<Breed> jobs_;
    std::map<std::string,State> state_;
    bool stop_=false;
    std::vector<std::thread> threads_;
};

// Load a ready breed onto the device (main thread). Null when the files do not load.
// `prepare` may change the CPU model before upload (Crowd.h adds skinned LOD index streams).
// CPU half of loading a breed: reads and parses the GLB and its sidecar and runs `prepare` on the CPU
// model (skinned LODs, animation bake). Touches no GPU device, so a loading thread may run it
// (Crowd.h BodyLoader); uploadBody() finishes on the render thread.
inline std::unique_ptr<BakedBody> readBody(const std::filesystem::path& glb,
                                           const std::function<void(render::Model&)>& prepare={}) {
    auto out=std::make_unique<BakedBody>();
    const auto dir=glb.parent_path();
    auto reader=[dir](const std::string& name,std::string& bytes) {
        bytes=slurp(dir/name);
        return !bytes.empty();
    };
    try {
        out->model=render::loadModel(glb.filename().string(),reader);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"creature %s: %s\n",glb.filename().string().c_str(),e.what());
        return nullptr;
    }
    plugins::json::Value meta;
    if (!plugins::json::parse(slurp(glb.string()+".json"),meta)) return nullptr;
    out->walk=out->model->findClip("Walk");
    out->idle=out->model->findClip("Idle");
    for (const auto& n:meta["legNodes"].arr) out->legNodes.push_back(int(n.i64()));
    out->ground=float(meta["ground"].num());
    out->hip=float(meta["hip"].num());
    out->stride=float(meta["stride"].num());
    out->speed=float(meta["speed"].num());
    out->cycle=float(meta["cycle"].num());
    out->pattern=meta["pattern"].str();
    out->faces=int(meta["faces"].i64());
    {
        std::vector<std::string> names;
        std::vector<float> durations;
        for (const auto& c:out->model->clips) { names.push_back(c.name); durations.push_back(c.duration); }
        std::vector<std::pair<std::string,float>> gaits;
        if (const auto* g=meta.find("gaits"))
            for (const auto& row:g->arr) gaits.push_back({row["name"].str(),float(row["speed"].num())});
        if (gaits.empty() && out->walk>=0) gaits.push_back({"Walk",out->speed});
        out->anim=animate::Library::from(names,durations,gaits,std::max(out->speed,.05f));
    }
    const auto& lo=out->model->boundsMin; const auto& hi=out->model->boundsMax;
    out->centreX=(lo.x+hi.x)*.5f; out->centreY=(lo.y+hi.y)*.5f; out->centreZ=(lo.z+hi.z)*.5f;
    const bool forwardX=meta["forward"].str()=="+X";
    if (forwardX) {
        if (out->walk<0 || out->idle<0 || !(out->speed>0 && out->cycle>0)) return nullptr;
        out->heading=0;
    }
    out->length=std::max(forwardX ? hi.x-lo.x : hi.z-lo.z,1e-3f);
    if (prepare) prepare(*out->model);
    render::prepareModelUpload(*out->model);
    return out;
}

// GPU half: uploads a body readBody() prepared (render thread only).
inline bool uploadBody(gfx::Device& dev,BakedBody& b) {
    return b.model && render::uploadModel(dev,*b.model);
}

inline std::unique_ptr<BakedBody> loadBody(gfx::Device& dev,const std::filesystem::path& glb,
                                           const std::function<void(render::Model&)>& prepare={}) {
    auto out=readBody(glb,prepare);
    if (out) uploadBody(dev,*out);
    return out;
}

// Pose one baked body from an animate::Sample (clip A cross-faded with B).
inline void poseBody(const BakedBody& b,const animate::Sample& a,render::Pose& pose) {
    const auto& m=*b.model;
    render::bindPose(m,pose);
    if (a.clipB>=0 && a.mix<1) sampleClip(m.clips[std::size_t(a.clipB)],a.timeB,pose);
    if (a.clipA>=0) sampleClip(m.clips[std::size_t(a.clipA)],a.timeA,pose,a.clipB>=0 ? std::max(a.mix,0.f) : 1.f);
}

inline void releaseBody(gfx::Device& dev,std::unique_ptr<BakedBody>& b) {
    if (b && b->model) render::releaseModel(dev,*b->model);
    b.reset();
}

// Clip state of many animals between frames (src/Animate.h): each one's gait, crossfade and the
// heading and height it had last frame, so turn and climb rates come from its motion. Call tick()
// once per frame, choose() for each animal drawn with a real body.
class Animator {
public:
    void tick(float dt) {
        dt_=std::max(dt,0.f);
        ++frame_;
        // Forget animals not drawn for two seconds.
        if (frame_%120==0)
            for (auto it=tracks_.begin();it!=tracks_.end();) it=frame_-it->second.frame>120 ? tracks_.erase(it) : std::next(it);
    }
    // `yaw` turns clockwise seen from above (scene heading), `cruise` is this animal's cruise speed,
    // `scale` its size against the baked body: the gait speeds grow as sqrt(scale) (equal Froude number).
    animate::Sample choose(const BakedBody& b,std::uint64_t id,float speed,float yaw,float y,animate::Medium medium,
                           animate::Mood mood,float cruise,float scale=1,
                           animate::Action action=animate::Action::none,float actionT=0) {
        const float k=1.f/std::sqrt(std::max(scale,1e-3f));
        auto& t=tracks_[id];
        animate::Input a;
        a.dt=t.frame+1==frame_ || !t.seen ? dt_ : 0.f;
        a.speed=speed*k;
        // Rung selection uses dynamic similarity, but a planted native
        // foot must move one scaled stride per cycle, even at a slow walk.
        if (b.heading!=0) a.trackSpeed=speed/std::max(scale,1e-3f);
        if (t.seen && dt_>0) {
            float dy=yaw-t.yaw;
            while (dy>3.14159265f) dy-=6.2831853f;
            while (dy<-3.14159265f) dy+=6.2831853f;
            // Smoothed over ~0.2 s: a fixed-step simulation moves the animal on some frames only.
            const float w=1.f-std::exp(-dt_/.2f);
            t.turn+=(-dy/dt_-t.turn)*w;   // the clips' left is the animal's left
            t.climb+=((y-t.y)/dt_-t.climb)*w;
            a.turn=t.turn;
            a.climb=t.climb;
        }
        a.medium=medium;
        a.mood=mood;
        a.cruise=std::max(cruise*k,.05f);
        a.action=action; a.actionT=actionT;
        t.yaw=yaw; t.y=y; t.frame=frame_; t.seen=true;
        // Gait.cpp bakes each link as one cycle of the old gait, a smoothstep
        // change of speed, then one cycle of the new gait. Match the distance
        // travelled over this frame even if the agent has already accelerated.
        // Steady gait selection and the animation clock shared by LODs stay in Animate.h.
        const auto& state=t.state;
        const auto& gaits=b.anim.gaits;
        if (state.once && medium==animate::Medium::ground && a.speed>=.15f*a.cruise &&
            std::size_t(state.gait)<gaits.size() && std::size_t(state.next)<gaits.size()) {
            const auto& from=gaits[state.gait];
            const auto& to=gaits[state.next];
            const float blend=std::max(.001f,b.anim.duration(state.clip)-from.duration-to.duration);
            auto rate=[&](float time) {
                const float u=std::clamp((time-from.duration)/blend,0.f,1.f);
                const float v=from.speed+(to.speed-from.speed)*u*u*(3-2*u);
                return std::clamp(speed/std::max(.001f,v*scale),.25f,4.5f);
            };
            a.dt*=rate(state.time+.5f*a.dt*rate(state.time));
        }
        const auto out=animate::update(b.anim,t.state,a);
        if (count && out.clipA>=0 && std::size_t(out.clipA)<b.model->clips.size()) ++counts_[b.model->clips[std::size_t(out.clipA)].name];
        return out;
    }
    // Clip indices and transition clocks are local to the active skeleton.
    bool selectRig(std::uint64_t id,int slot) {
        auto& t=tracks_[id];
        if (t.slot==slot) return false;
        t={};
        t.slot=slot;
        return true;
    }
    void clearTracks() { tracks_.clear(); }
    std::size_t tracked() const { return tracks_.size(); }
    // With `count` set, how many draws played each clip since the last call ("Walk 120, Fear 4").
    bool count=false;
    std::string summary() {
        std::string s;
        for (const auto& [name,n] : counts_) s+=(s.empty() ? "" : ", ")+name+" "+std::to_string(n);
        counts_.clear();
        return s;
    }

private:
    struct Track { animate::State state; float yaw=0, y=0, turn=0, climb=0; std::uint64_t frame=0; bool seen=false; int slot=-1; };
    std::unordered_map<std::uint64_t,Track> tracks_;
    std::map<std::string,int> counts_;
    std::uint64_t frame_=0;
    float dt_=1.f/60;
};

// Where the body stands in the scene's body frame.
enum class Anchor { ground, centre };

// Pose and draw one baked body. `phase` in [0,1) of the walk cycle, `walking` picks Walk over Idle;
// `look` is the individual's difference from its line; `root` is the scene's body frame (+X forward,
// origin on the ground or at the body centre). `scratch` keeps the node matrices for this draw.
inline void drawPosed(render::Renderer3D& r,const BakedBody& b,const render::mat4& root,render::Pose& pose,
                      const Look& look,Anchor anchor,std::vector<render::mat4>& scratch,render::float4 extraTint);
inline void drawBody(render::Renderer3D& r,const BakedBody& b,const render::mat4& root,float phase,bool walking,
                     const Look& look,Anchor anchor,std::vector<render::mat4>& scratch,render::float4 extraTint={1,1,1,1}) {
    const auto& m=*b.model;
    render::Pose pose;
    render::bindPose(m,pose);
    const int clip=walking && b.walk>=0 ? b.walk : b.idle;
    if (clip>=0) {
        const auto& c=m.clips[std::size_t(clip)];
        sampleClip(c,std::fmod(std::max(phase,0.f),1.f)*c.duration,pose);
    }
    drawPosed(r,b,root,pose,look,anchor,scratch,extraTint);
}
// The same with the clip chosen by behaviour (src/Animate.h).
inline void drawBody(render::Renderer3D& r,const BakedBody& b,const render::mat4& root,const animate::Sample& a,
                     const Look& look,Anchor anchor,std::vector<render::mat4>& scratch,render::float4 extraTint={1,1,1,1}) {
    render::Pose pose;
    poseBody(b,a,pose);
    drawPosed(r,b,root,pose,look,anchor,scratch,extraTint);
}
inline void drawPosed(render::Renderer3D& r,const BakedBody& b,const render::mat4& root,render::Pose& pose,
                      const Look& look,Anchor anchor,std::vector<render::mat4>& scratch,render::float4 extraTint) {
    using render::mat4;
    const auto& m=*b.model;
    // Longer or shorter legs (limbs gene): scale each walking leg from its hip, lift the body by the change.
    float lift=0;
    if (look.legs!=1.f) {
        for (int n:b.legNodes) if (n>=0 && std::size_t(n)<pose.size()) pose[std::size_t(n)].s=pose[std::size_t(n)].s*look.legs;
        lift=(look.legs-1.f)*(b.hip-b.ground);
    }
    render::worldMatrices(m,pose,scratch);
    const float y=anchor==Anchor::ground ? -b.ground+lift : -b.centreY;
    render::ModelDraw d;
    d.model=&m;
    d.nodeWorld=&scratch;
    d.pose=&pose;   // blendshape weights of the face clips
    d.world=root*mat4::scale({look.scale,look.scale,look.scale})*mat4::rotateY(b.heading)*
            mat4::translate({-b.centreX,y,-b.centreZ});
    d.tint={look.tint[0]*extraTint.x,look.tint[1]*extraTint.y,look.tint[2]*extraTint.z,extraTint.w};
    r.drawModel(d);
}
} // namespace aiverse::genesis::scene

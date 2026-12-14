// Real creature bodies for the demo scene: baked GLBs from the C++ mesher, cached on disk per breed
// (Lineage.h), baked in the background by genesis_bake child processes, drawn skinned with their
// own gait clips. Until a breed's GLB is ready (or when its bake fails) the scene keeps drawing the
// primitive body of Body.h / Critters.h, so the window never waits for the mesher.
//
// Cache: <dir>/<key>.glb and <key>.glb.json (Bake.h sidecar); <key>.failed holds the log of a bake
// that failed on every rung, so it is not retried on every launch (delete it to retry). The key
// includes the bake version, seed, gravity and the full vector: a changed plan bakes anew.
//
// GLB frame: Morphospace, +Z forward, +Y up, +X left, metres at the plan's real size. Scene body
// frame: +X forward. rotateY(+90 degrees) maps one onto the other.
#pragma once
#include "Lineage.h"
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
    float length=1;                  // extent along +Z
    std::string pattern;
    int faces=0;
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
        for (int i=0;i<std::max(workers,1);++i) threads_.emplace_back([this] { work(); });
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
        if (std::filesystem::exists(dir_/(b.key+".failed"))) { state_[b.key]=State::failed; return; }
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
    // Run the baker with a wall-clock limit. Returns the exit status (-1: timeout or no process).
    int run(const std::vector<std::string>& args,const std::filesystem::path& log) {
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
                return -1;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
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
        for (int start=0,tries=0;tries<4;++tries) {
            std::vector<std::string> args{baker_,vec.string(),out.string(),"--seed",std::to_string(b.seed),"--gravity",gravity,
                                          "--start",std::to_string(start)};
            if (!b.walk) args.push_back("--no-walk");
            if (b.loft) args.push_back("--loft");
            const int rc=run(args,log);
            if (rc==0 && std::filesystem::exists(out)) {
                std::lock_guard<std::mutex> l(m_);
                state_[b.key]=State::ready;
                return;
            }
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
            std::printf("bake %s %s line %d in %.1f s\n",state(b.key)==State::ready ? "done" : "FAILED",bodyplan::name(b.niche),b.line,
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
inline std::unique_ptr<BakedBody> loadBody(gfx::Device& dev,const std::filesystem::path& glb,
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
        std::fprintf(stderr,"creature %s: %s\n",glb.string().c_str(),e.what());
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
    const auto& lo=out->model->boundsMin; const auto& hi=out->model->boundsMax;
    out->centreX=(lo.x+hi.x)*.5f; out->centreY=(lo.y+hi.y)*.5f; out->centreZ=(lo.z+hi.z)*.5f;
    out->length=std::max(hi.z-lo.z,1e-3f);
    if (prepare) prepare(*out->model);
    render::uploadModel(dev,*out->model);
    return out;
}

inline void releaseBody(gfx::Device& dev,std::unique_ptr<BakedBody>& b) {
    if (b && b->model) render::releaseModel(dev,*b->model);
    b.reset();
}

// Where the body stands in the scene's body frame.
enum class Anchor { ground, centre };

// Pose and draw one baked body. `phase` in [0,1) of the walk cycle, `walking` picks Walk over Idle;
// `look` is the individual's difference from its line; `root` is the scene's body frame (+X forward,
// origin on the ground or at the body centre). `scratch` keeps the node matrices for this draw.
inline void drawBody(render::Renderer3D& r,const BakedBody& b,const render::mat4& root,float phase,bool walking,
                     const Look& look,Anchor anchor,std::vector<render::mat4>& scratch,render::float4 extraTint={1,1,1,1}) {
    using render::mat4;
    const auto& m=*b.model;
    render::Pose pose;
    render::bindPose(m,pose);
    const int clip=walking && b.walk>=0 ? b.walk : b.idle;
    if (clip>=0) {
        const auto& c=m.clips[std::size_t(clip)];
        sampleClip(c,std::fmod(std::max(phase,0.f),1.f)*c.duration,pose);
    }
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
    d.world=root*mat4::scale({look.scale,look.scale,look.scale})*mat4::rotateY(1.5707963f)*
            mat4::translate({-b.centreX,y,-b.centreZ});
    d.tint={look.tint[0]*extraTint.x,look.tint[1]*extraTint.y,look.tint[2]*extraTint.z,extraTint.w};
    r.drawModel(d);
}
} // namespace aiverse::genesis::scene

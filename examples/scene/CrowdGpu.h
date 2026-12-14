#pragma once
// GPU twin of the living world's crowd step (src/LivingCrowd.h): one thread per crowd member runs
// crowd::stepMember line for line in 32-bit integers, so the next states are bit-identical to the
// CPU's and the world may switch path on any tick. Built on the engine's portable kernel scaffolding
// (engine/spatial/GpuComputeKernel.h: one body for Metal, Vulkan GLSL 450 and GLES 3.1).
//
// The device is a dedicated compute device (never the window's render device): run() opens its own GPU
// frame and waits for it, as the engine's OrcaGpuBatch does. Buffers grow to the largest batch.
//
// CrowdCompute picks the path per tick: `cpu`, `gpu`, or `auto` (measures both, keeps the faster one,
// re-probes the other now and then; the results are identical, so a switch is invisible).
#include "LivingCrowd.h"
#include "engine/spatial/GpuComputeKernel.h"
#include <chrono>
#include <cstdio>
#include <string_view>
#include <vector>

namespace aiverse::genesis::crowdgpu {
namespace cr=living::crowd;

inline constexpr char kFunctions[]=R"S(
uint cHash(uint x){x*=0x9E3779B1u;x^=x>>16u;x*=0x85EBCA6Bu;x^=x>>13u;x*=0xC2B2AE35u;x^=x>>16u;return x;}
uint cSqrt(uint n){uint r=0u;uint b=1u<<30u;while(b>n)b>>=2u;while(b!=0u){if(n>=r+b){n-=r+b;r=(r>>1u)+b;}else r>>=1u;b>>=2u;}return r;}
int cDiv(int a,int b){return a<0?-int(uint(-a)/uint(b)):int(uint(a)/uint(b));}
int cClamp(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
)S";

// crowd::stepMember (keep in step with src/LivingCrowd.h).
inline constexpr char kBody[]=R"S(
    if(i>=p.info.x)return;
    ivec4 m=members[i];
    uint hr=uint(m.z)*3u;
    ivec4 hA=herds[hr];ivec4 hB=herds[hr+1u];ivec4 hC=herds[hr+2u];
    int base=hA.x;int count=hA.y;int spacing=hA.z;int cruise=cClamp(hA.w,0,30000);
    int graze=cClamp(hB.x,0,8000);int seedI=hB.y;int periodI=hB.z;int sprint=cClamp(hB.w,0,30000);
    int alarmX=hC.x;int alarmZ=hC.y;int alarmTick=hC.z;
    ivec4 s=stateIn[i];
    uint tick=p.info.y;
    uint seed=uint(seedI)^(uint(m.w)*0x27d4eb2du);
    uint period=uint(max(periodI,1));
    uint epoch=(tick+cHash(seed)%period)/period;
    uint g=cHash(seed^(epoch*0x165667b1u));
    int gx=((int(g&1023u)-512)*graze)>>9;
    int gz=((int((g>>10u)&1023u)-512)*graze)>>9;
    int tx=cClamp(m.x+gx-s.x,-20000,20000);int tz=cClamp(m.y+gz-s.y,-20000,20000);
    int d=int(cSqrt(uint(tx*tx)+uint(tz*tz)));
    int cap=cruise;
    int want=min(cruise/2,d);
    bool still=false;
    if(alarmTick>=0&&(alarmX|alarmZ)!=0){
        int ax=cClamp(alarmX,-30000,30000);int az=cClamp(alarmZ,-30000,30000);
        int al=max(int(cSqrt(uint(ax*ax)+uint(az*az))),1);
        int ux=cDiv(ax*1000,al);int uz=cDiv(az*1000,al);
        int px=cClamp(s.x,-40000,40000);int pz=cClamp(s.y,-40000,40000);
        int proj=cDiv(px*ux+pz*uz,1000);
        int delay=cClamp(proj+30000,0,60000)/300;
        cap=sprint;
        if(int(tick)-alarmTick<delay)still=true;
        else want=min(sprint,d*2);
    }
    int dx=0;int dz=0;
    if(still){dx=-cClamp(alarmX,-30000,30000);dz=-cClamp(alarmZ,-30000,30000);}
    else if(d>200){dx=cDiv(tx*want,d);dz=cDiv(tz*want,d);}
    int sp=cClamp(spacing,100,6000);
    for(int j=base;j<base+count;++j){
        if(uint(j)==i)continue;
        ivec4 o=stateIn[uint(j)];
        int ex=s.x-o.x;int ez=s.y-o.y;
        if(ex>=sp||ex<=-sp||ez>=sp||ez<=-sp)continue;
        uint e2=uint(ex*ex)+uint(ez*ez);
        if(e2>=uint(sp*sp))continue;
        int push=cDiv((sp-int(cSqrt(e2)))*min(cruise,15000),sp);
        if(e2==0u){dx+=uint(j)<i?push:-push;continue;}
        int e=max(int(cSqrt(e2)),1);
        dx+=cDiv(ex*push,e);dz+=cDiv(ez*push,e);
    }
    dx=cClamp(dx,-30000,30000);dz=cClamp(dz,-30000,30000);
    int vx=cClamp(s.z+((dx-s.z)>>2),-30000,30000);
    int vz=cClamp(s.w+((dz-s.w)>>2),-30000,30000);
    cap=cClamp(cap,1,30000);
    uint v2=uint(vx*vx)+uint(vz*vz);
    if(v2>uint(cap*cap)){
        int vl=max(int(cSqrt(v2)),1);
        vx=cDiv(vx*cap,vl);vz=cDiv(vz*cap,vl);
    }
    int nx=cClamp(s.x+((vx*34+512)>>10),-200000,200000);
    int nz=cClamp(s.y+((vz*34+512)>>10),-200000,200000);
    stateOut[i]=ivec4(nx,nz,vx,vz);
)S";

inline std::vector<spatial::GpuKernelSet::Source> sources() {
    const std::string params="uvec4 info;";
    const std::initializer_list<spatial::GpuKernelBinding> b{{"ivec4","members"},{"ivec4","herds"},{"ivec4","stateIn"},{"ivec4","stateOut",false}};
    return {{spatial::gpuKernelSource(true,b,params,kFunctions,kBody),spatial::gpuKernelSource(false,b,params,kFunctions,kBody),4}};
}

struct alignas(16) Params { std::array<std::uint32_t,4> info{}; };

class CrowdGpu {
public:
    static bool supported(const gfx::Device& d) { return spatial::gpuKernelSupported(d,4); }
    ~CrowdGpu() { shutdown(); }

    // One tick of every member of the batch; false when the device cannot run it (use the CPU).
    bool run(gfx::Device& d,const cr::Batch& b,std::vector<cr::State>& out) {
        const auto n=std::uint32_t(b.members.size());
        if (!n || n>spatial::kMaxGpuQueryEntries || b.state.size()!=n) return false;
        if (owner_!=&d) {
            shutdown();
            if (!supported(d) || !set_.initialize(d,sources(),"GENESIS crowd step")) return false;
            owner_=&d;
        }
        if (!reserve(d,n,std::uint32_t(b.herds.size()))) return false;
        Params p; p.info={n,b.tick,0,0};
        d.beginFrame(8,8);
        d.updateBuffer(members_,b.members.data(),b.members.size()*sizeof(cr::Member),0);
        d.updateBuffer(herds_,b.herds.data(),b.herds.size()*sizeof(cr::Herd),0);
        d.updateBuffer(in_,b.state.data(),b.state.size()*sizeof(cr::State),0);
        bool ok=set_.encode(d,0,{members_,herds_,in_,out_},&p,sizeof p,n);
        d.endFrame();
        ok=ok && d.waitForSubmittedGpuWork() && d.gpuHealthy();
        if (!ok) return false;
        out.resize(n);
        return d.readBuffer(out_,out.data(),out.size()*sizeof(cr::State));
    }
    void shutdown() {
        if (!owner_) return;
        for (auto h:{members_,herds_,in_,out_}) if (h.valid()) owner_->destroyBuffer(h);
        members_=herds_=in_=out_={};
        capacity_=herdCapacity_=0;
        set_.shutdown(*owner_);
        owner_=nullptr;
    }

private:
    bool reserve(gfx::Device& d,std::uint32_t n,std::uint32_t herds) {
        if (n<=capacity_ && herds<=herdCapacity_) return true;
        const std::uint32_t cap=std::max(n,capacity_+capacity_/2), hcap=std::max(herds,herdCapacity_+herdCapacity_/2);
        for (auto h:{members_,herds_,in_,out_}) if (h.valid()) d.destroyBuffer(h);
        auto make=[&](std::size_t bytes,bool dynamic) {
            gfx::BufferDesc bd{};
            bd.type=gfx::BufferType::Storage;
            bd.usage=dynamic ? gfx::Usage::Dynamic : gfx::Usage::Immutable;
            bd.size=std::max<std::size_t>(bytes,16);
            return d.createBuffer(bd);
        };
        members_=make(std::size_t(cap)*16,true);
        herds_=make(std::size_t(hcap)*48,true);
        in_=make(std::size_t(cap)*16,true);
        out_=make(std::size_t(cap)*16,false);
        capacity_=cap; herdCapacity_=hcap;
        return members_.valid() && herds_.valid() && in_.valid() && out_.valid();
    }
    spatial::GpuKernelSet set_;
    gfx::Device* owner_=nullptr;
    gfx::BufferHandle members_, herds_, in_, out_;
    std::uint32_t capacity_=0, herdCapacity_=0;
};

enum class Mode { cpu, gpu, automatic };
inline Mode parseMode(std::string_view s) { return s=="cpu" ? Mode::cpu : s=="gpu" ? Mode::gpu : Mode::automatic; }

// Path choice for a living::World (World::setCrowdSolver). Bit-exact twin: any tick may switch.
class CrowdCompute {
public:
    void attach(gfx::Device* d,Mode m) { device_=d && CrowdGpu::supported(*d) ? d : nullptr; mode_=m; }
    bool gpuAvailable() const { return device_!=nullptr; }
    bool lastGpu() const { return lastGpu_; }
    double cpuUs() const { return cpuUs_; }
    double gpuUs() const { return gpuUs_; }

    // The solver: true with `out` filled when the GPU ran this tick, false to let the world run the CPU step.
    bool operator()(const cr::Batch& b,std::vector<cr::State>& out) {
        ++calls_;
        lastGpu_=false;
        if (!device_ || mode_==Mode::cpu) return false;
        // Auto: start on the GPU, measure the CPU every 300th call (into a scratch vector) and stay on the faster path.
        bool useGpu=mode_==Mode::gpu || gpuUs_<=0 || gpuUs_<cpuUs_ || cpuUs_<=0;
        if (mode_==Mode::automatic && calls_%300==150) {
            const auto t0=Clock::now();
            cr::step(b,scratch_);
            ewma(cpuUs_,us(t0));
            useGpu=true;   // and measure the GPU on the same batch
        } else if (mode_==Mode::automatic && !useGpu && calls_%300==0) useGpu=true;   // re-probe the GPU
        if (!useGpu) {
            const auto t0=Clock::now();
            cr::step(b,out);
            ewma(cpuUs_,us(t0));
            return true;   // CPU answer, measured here
        }
        const auto t0=Clock::now();
        if (!gpu_.run(*device_,b,out)) { device_=nullptr; return false; }   // device refused: CPU from now on
        ewma(gpuUs_,us(t0));
        lastGpu_=true;
        return true;
    }
    void shutdown() { gpu_.shutdown(); device_=nullptr; }

private:
    using Clock=std::chrono::steady_clock;
    static double us(Clock::time_point t0) { return std::chrono::duration<double,std::micro>(Clock::now()-t0).count(); }
    static void ewma(double& a,double v) { a=a<=0 ? v : a+(v-a)*.1; }
    CrowdGpu gpu_;
    gfx::Device* device_=nullptr;
    Mode mode_=Mode::automatic;
    std::vector<cr::State> scratch_;
    double cpuUs_=0, gpuUs_=0;
    std::uint64_t calls_=0;
    bool lastGpu_=false;
};

} // namespace aiverse::genesis::crowdgpu

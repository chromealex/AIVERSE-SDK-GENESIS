// GPU-TWIN: exempt — native presentation telemetry, no simulation.
#pragma once
#include "engine/gfx/Gfx.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#if defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace lunar::flight {
class FlightProfile {
    using Clock=std::chrono::steady_clock;
    using Device=aiverse::gfx::Device;
    struct Band {
        int count=0,timed=0;
        double wall=0,maxWall=0,gpu=0;
        uint64_t footprint=0;
        unsigned minRate=4,maxRate=0;
    };
    static constexpr std::array<double,8> limits={.1,4,40,200,4000,22000,420000,1e8};
    std::array<Band,limits.size()> bands{};
    Clock::time_point begin{},last{};
    unsigned previous=0;
    int submitted=-10;
    uint64_t peak=0;
    aiverse::gfx::GpuTimingRouter::Subscriber id=0;
    void sample(Band& b) {
#if defined(__APPLE__)
        task_vm_info_data_t vm{};
        mach_msg_type_number_t n=TASK_VM_INFO_COUNT;
        if (task_info(mach_task_self(),TASK_VM_INFO,reinterpret_cast<task_info_t>(&vm),&n)==KERN_SUCCESS
            && n>=TASK_VM_INFO_REV1_COUNT) {
            b.footprint=std::max<uint64_t>(b.footprint,vm.phys_footprint);
            if (n>=TASK_VM_INFO_REV3_COUNT) peak=std::max<uint64_t>(peak,vm.ledger_phys_footprint_peak);
        }
#else
        (void)b;
#endif
    }
public:
    // Called at the next pre-render boundary. No capture request or CPU
    // pixel copy. A single terminal drain includes outstanding GPU work.
    bool advance(Device& dev,int total,int& pose,bool motion,int start) {
        auto& router=dev.gpuTimingRouter();
        const bool done=submitted==total;
        const bool drained=done && dev.waitForSubmittedGpuWork();
        const auto now=Clock::now();
        if (submitted==0) {
            id=router.subscribe();
            begin=now;
        }
        if (submitted>0) {
            auto& b=bands[previous];
            const double ms=std::chrono::duration<double,std::milli>(now-last).count();
            b.wall+=ms;
            b.maxWall=std::max(b.maxWall,ms);
            sample(b);
            if (id) {
                router.poll(dev);
                for (auto t:router.take(id)) if (t.valid && std::isfinite(t.milliseconds) && t.milliseconds>0) {
                    auto& row=bands.at(size_t(t.tag));
                    ++row.timed;
                    row.gpu+=t.milliseconds;
                }
            }
        }
        if (done) {
            int timed=0;
            double gpu=0;
            for (size_t i=0;i<bands.size();++i) {
                const auto& b=bands[i];
                if (!b.count) continue;
                timed+=b.timed;
                gpu+=b.gpu;
                std::printf("Lunar band metres=(%.3g,%.3g] frames=%d meanMs=%.3f maxMs=%.3f gpuFrames=%d gpuMs=%.3f samples=%u-%u footprint=%llu\n",
                    i?limits[i-1]:0.,limits[i],b.count,b.wall/b.count,b.maxWall,b.timed,
                    b.timed?b.gpu/b.timed:-1.,b.minRate,b.maxRate,(unsigned long long)b.footprint);
            }
            const double ms=std::chrono::duration<double,std::milli>(now-begin).count();
            std::printf("Lunar profile status=%s warmup=10 frames=%d viewport=%dx%d wallMs=%.3f fps=%.2f gpuFrames=%d gpuMs=%.3f peakBytes=%llu readback=0\n",
                drained && dev.gpuHealthy() ? "complete" : "unverified",total,
                dev.framebufferWidth(),dev.framebufferHeight(),ms,total*1000./ms,timed,
                timed?gpu/timed:-1.,(unsigned long long)peak);
            stop(dev);
            return false;
        }
        if (motion) pose=start+std::max(0,submitted);
        last=now;
        return true;
    }
    void record(Device& dev,double distance,unsigned rate) {
        if (submitted++<0) return;
        previous=unsigned(std::lower_bound(limits.begin(),limits.end(),distance)-limits.begin());
        auto& b=bands.at(previous);
        ++b.count;
        b.minRate=std::min(b.minRate,rate);
        b.maxRate=std::max(b.maxRate,rate);
        if (id) dev.gpuTimingRouter().request(dev,id,previous);
    }
    void stop(Device& dev) {
        if (id) dev.gpuTimingRouter().unsubscribe(id);
        id=0;
    }
};
}

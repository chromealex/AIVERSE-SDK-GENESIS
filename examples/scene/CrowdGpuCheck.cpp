// genesis_crowd_gpu: the GPU twin of the living world's crowd step (CrowdGpu.h) against the CPU
// reference (src/LivingCrowd.h), bit for bit. Synthetic herds with grazing, crowding and an alarm wave
// for 600 ticks on both paths and with the path flipped every few ticks; then the Earth living world
// with the GPU solver against the CPU world. Prints the time per tick of both paths.
// Exit 0 pass, 1 fail, 77 no compute device (Vulkan or Metal). AIVERSE_GFX is not used: the check opens
// its own headless device.
#include "CrowdGpu.h"
#include "Quality.h"
#include "Wild.h"
#include "engine/platform/Plugins.h"
#if defined(__APPLE__)
#include "engine/gfx/Gfx.h"
#else
#include "engine/gfx/vulkan/Vulkan.h"
#endif
#include <chrono>
#include <cstdio>

using namespace aiverse;
using namespace aiverse::genesis;
namespace cr=genesis::living::crowd;
using I=std::int64_t;

namespace {
cr::Batch synthetic(int herds,int size,std::uint32_t seed) {
    cr::Batch b;
    std::uint32_t r=seed;
    auto rnd=[&](int lo,int hi) { r=r*1664525u+1013904223u; return lo+int((r>>8)%std::uint32_t(hi-lo+1)); };
    for (int h=0;h<herds;++h) {
        cr::Herd ch;
        ch.base=std::int32_t(b.members.size()); ch.count=rnd(1,size);
        ch.spacing=rnd(300,6500); ch.cruise=rnd(50,9000); ch.sprint=rnd(1000,32000); ch.graze=rnd(0,9000);
        ch.seed=std::int32_t(r); ch.period=rnd(1,400);
        b.herds.push_back(ch);
        for (int m=0;m<ch.count;++m) {
            const std::int32_t sx=rnd(-30000,30000), sz=rnd(-30000,30000);
            b.members.push_back({sx,sz,h,m});
            cr::State st; st.px=sx+rnd(-3000,3000); st.pz=sz+rnd(-3000,3000); st.vx=rnd(-5000,5000); st.vz=rnd(-5000,5000);
            if (m && rnd(0,9)==0) st=b.state.back();   // members on one spot
            b.state.push_back(st);
        }
    }
    return b;
}

int fails=0;
#define EXPECT(c,...) do { if (!(c)) { std::printf("FAIL " __VA_ARGS__); std::printf("\n"); ++fails; } } while(false)

void alarmAt(cr::Batch& b,std::uint32_t t) {
    for (std::size_t h=0;h<b.herds.size();++h)
        if (h%3==0) { b.herds[h].alarmX=int(h*977%20000)-10000; b.herds[h].alarmZ=int(h*331%16000)-8000; b.herds[h].alarmTick=std::int32_t(t); }
}

// 600 ticks of a synthetic batch: CPU only, GPU only, flipping. Every tick's states must match.
void synthetic(gfx::Device& d,int herds,int size,std::uint32_t seed) {
    crowdgpu::CrowdGpu gpu;
    cr::Batch cpu=synthetic(herds,size,seed), onGpu=cpu, flip=cpu;
    std::vector<cr::State> a,g,f;
    double cpuUs=0, gpuUs=0;
    for (std::uint32_t t=0;t<600 && !fails;++t) {
        for (auto* b:{&cpu,&onGpu,&flip}) { b->tick=t; if (t==250) alarmAt(*b,t); }
        auto t0=std::chrono::steady_clock::now();
        cr::step(cpu,a);
        cpuUs+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();
        t0=std::chrono::steady_clock::now();
        const bool ran=gpu.run(d,onGpu,g);
        gpuUs+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count();
        EXPECT(ran,"GPU crowd step refused at tick %u",t);
        if (!ran) return;
        if ((t/7)%2) cr::step(flip,f); else EXPECT(gpu.run(d,flip,f),"GPU flip refused");
        EXPECT(a.size()==g.size() && std::equal(a.begin(),a.end(),g.begin(),[](const cr::State& x,const cr::State& y) {
            return x.px==y.px && x.pz==y.pz && x.vx==y.vx && x.vz==y.vz; }),"GPU differs from CPU at tick %u (%d herds x %d)",t,herds,size);
        EXPECT(cr::hashOf(a)==cr::hashOf(f),"flipped run differs at tick %u",t);
        cpu.state.swap(a); onGpu.state.swap(g); flip.state.swap(f);
    }
    std::printf("synthetic %d herds (%zu members): bit-identical for 600 ticks, CPU %.0f us, GPU %.0f us per tick (hash %016llx)\n",
        herds,cpu.members.size(),cpuUs/600,gpuUs/600,(unsigned long long)cr::hashOf(cpu.state));
}

std::string worldReply() {
    plugins::Result result;
    plugins::call("genesis","world",R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})",
        [&](const auto& r){ result=r; });
    plugins::pump(); plugins::pump();
    return result.ok ? result.data : std::string();
}

// The living world on the GPU twin against the CPU: the same hash after every tick.
void world(gfx::Device& d) {
    const std::string reply=worldReply();
    EXPECT(!reply.empty(),"no world reply");
    if (reply.empty()) return;
    const auto spec=scene::readWorld(reply);
    auto prof=quality::profile(quality::Tier::ultra);
    living::World cpu(quality::config(prof.sim),scene::wildSpecies(spec,{},3000),scene::wildGround(spec),21),
                  gpu(quality::config(prof.sim),scene::wildSpecies(spec,{},3000),scene::wildGround(spec),21);
    crowdgpu::CrowdCompute solver;
    solver.attach(&d,crowdgpu::Mode::gpu);
    gpu.setCrowdSolver([&](const cr::Batch& b,std::vector<cr::State>& out) { return solver(b,out); });
    living::Player p;
    for (int r=0;r<400 && p.x==0;r+=4) for (int a=0;a<16;++a) {
        const float x=float(r)*std::cos(float(a)*.39f), z=float(r)*std::sin(float(a)*.39f);
        if (cpu.height(x,z)>cpu.sea()+1) { p.x=x; p.z=z; break; }
    }
    I gpuTicks=0, members=0;
    double cpuUs=0, gpuUs=0;
    std::vector<living::Instance> va, vb;
    for (int t=0;t<900 && !fails;++t) {
        p.vx=t%300<150 ? 3.f : -1.f; p.x+=p.vx*living::World::kDt; p.y=cpu.height(p.x,p.z);
        cpu.setPlayer(p); gpu.setPlayer(p);
        cpu.step(); gpu.step();
        cpuUs+=cpu.stats().crowdUs; gpuUs+=gpu.stats().crowdUs;
        gpuTicks+=gpu.stats().crowdGpu; members=std::max(members,gpu.stats().crowdMembers);
        if (t%30==0) {
            living::View v; v.x=p.x; v.y=p.y+2; v.z=p.z; v.lodPx={0,0,0,0};
            cpu.collect(v,va); gpu.collect(v,vb);
            bool same=va.size()==vb.size();
            for (std::size_t i=0;same && i<va.size();++i) same=va[i].id==vb[i].id && va[i].x==vb[i].x && va[i].z==vb[i].z;
            EXPECT(same,"world on the GPU differs from the CPU at tick %d",t);
        }
    }
    EXPECT(gpuTicks>800,"the GPU ran only %lld crowd ticks",(long long)gpuTicks);
    std::printf("earth x3 ultra: up to %lld crowd members, %lld of 900 ticks on the GPU, identical; crowd step CPU %.0f us, GPU %.0f us\n",
        (long long)members,(long long)gpuTicks,cpuUs/900,gpuUs/900);
}
} // namespace

int aiverseMain(int,char**) {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    std::unique_ptr<gfx::Device> d;
#if defined(__APPLE__)
    d=gfx::createMetalDevice(nullptr);
#else
    std::string error;
    d=gfx::createVulkanDevice(gfx::VulkanWindow{},&error);
    if (!d) { std::printf("SKIP no Vulkan device: %s\n",error.c_str()); return 77; }
#endif
    if (!d || !crowdgpu::CrowdGpu::supported(*d)) { std::printf("SKIP no compute on this device\n"); return 77; }
    std::printf("device: %s\n",d->info().name.c_str());
    synthetic(*d,4,24,1);
    synthetic(*d,300,32,2);
    synthetic(*d,1000,24,3);
    world(*d);
    std::printf(fails ? "genesis_crowd_gpu: %d failures\n" : "genesis_crowd_gpu ok\n",fails);
    return fails ? 1 : 0;
}

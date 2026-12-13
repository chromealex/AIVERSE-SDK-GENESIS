#pragma once
#include "Core20Types.h"
#include "Core20Chemistry.h"
#include <span>

namespace aiverse::genesis::core20 {

// GPU-TWIN: exempt — dispatch only. The projected solver twin is tested separately.
// Caller owns both spans. False means no writes. On success check each optional
// independently before committing anything. The ledger never reads this output.
[[nodiscard]] inline bool diagnoseChemistryBatch(std::span<const ChemistryInput> opening,
                                                 std::span<ChemistryReply> replies) {
    if (opening.size() != replies.size()) return false;
    for (std::size_t i = 0; i < opening.size(); ++i)
        replies[i] = diagnoseChemistry(opening[i]);
    return true;
}

namespace compute {
inline void diagnose(std::span<const ChemistryInput> opening, std::span<ChemistryReply> replies) {
    if (!diagnoseChemistryBatch(opening, replies)) throw std::invalid_argument("chemistry batch size");
}
} // namespace compute
} // namespace aiverse::genesis::core20

// Optional, only for a host with a dedicated AIVERSE compute device.
// No automatic dispatch until the host has a catalogued twin and policy.
#ifdef GENESIS_CORE20_GPU
#include "engine/spatial/GpuComputeKernel.h"
#include "engine/compute/GpuFixedPoint.h"
#include "engine/core/GpuInt64.h"

namespace aiverse::genesis::core20::compute {

// Already projected inputs from C23. These have no authority over stocks.
using Projected = std::array<std::int32_t, 4>; // C, volume, alkalinity/L, temperature
using Report = std::array<std::int32_t, 8>; // valid, pH, CO2*, HCO3, CO3, residual, reserved
static_assert(sizeof(Projected) == 16 && sizeof(Report) == 32);

inline std::string carbonateSource(bool metal) {
    // Port of Carbonate.h::power and partition at the C23 temperature (zero shift).
    // Use the owner's integer scale, constants and rounding.
    static_assert(carbonate_detail::pK1 == 635200000 && carbonate_detail::pK2 == 1032900000
                  && carbonate_detail::pKw == 1399700000 && carbonate_detail::unit == 100000000);
    const auto helpers = std::string(spatial::kGpuFixedFunctions) + kGpuInt64Functions + R"S(
uvec2 power10(int exponent) {
#ifdef __METAL_VERSION__
    uint factors[27] = {
#else
    uint factors[27] = uint[27](
#endif
        2999999931u,2999999862u,2999999724u,2999999447u,2999998895u,2999997790u,2999995579u,
        2999991158u,2999982316u,2999964633u,2999929265u,2999858533u,2999717072u,2999434170u,
        2998868447u,2997737320u,2995476348u,2990959516u,2981946276u,2964001197u,2928434366u,
        2858575945u,2723818810u,2473062970u,2038680152u,1385405587u,639782880u
#ifdef __METAL_VERSION__
    };
#else
    );
#endif
    uvec2 scale=LU(3000000000u), v=scale;
    int bits=exponent%100000000;
    for(int k=0;bits!=0;++k, bits/=2)
        if((bits&1)!=0) v=lDiv(xAdd(mul32(v.x,factors[k]),L(1500000000)),scale);
    v=lDiv(xAdd(mul32(v.x,10000000u),L(1)),L(3));
    for(int k=exponent/100000000;k>0;--k) v=lDiv(xAdd(v,L(5)),L(10));
    return v;
}
uvec2 fraction10(int x) {
    return lDiv(xAdd(power10(x),L(500000)),L(1000000));
}
struct Point { uvec2 neutral; uvec2 bicarbonate; uvec2 sum; uvec2 residual; };
Point evaluateAt(int ph,uvec2 total,uvec2 alk) {
    int a=635200000-ph, b=ph-1032900000;
    int top=max(0,max(a,b));
    Point s;
    s.neutral=fraction10(top-a);
    s.bicarbonate=fraction10(top);
    uvec2 z=fraction10(top-b);
    s.sum=xAdd(xAdd(s.neutral,s.bicarbonate),z);
    uvec2 charge=lDiv(xAdd(lMul(total,xAdd(s.bicarbonate,xAdd(z,z))),uShr1(s.sum)),s.sum);
    s.residual=xSub(xAdd(lMul(xSub(charge,alk),L(1000000)),power10(1399700000-ph)),power10(ph));
    return s;
}
)S";
    return spatial::gpuKernelSource(metal, {{"ivec4","cells"}, {"ivec4","reports",false}},
        "uvec4 info;", helpers, R"S(
    if(i>=p.info.x) return;
    reports[2u*i]=ivec4(0);
    reports[2u*i+1u]=ivec4(0);
    ivec4 q=cells[i];
    if(q.x<0 || q.x>3000000 || q.y<1000 || q.y>100000000 ||
       q.z<0 || q.z>10000 || q.w!=298150) return;
    if(q.x>10*q.y) return;
    uvec2 total=lDiv(xAdd(lMul(L(q.x),L(10000000)),L(q.y/2)),L(q.y));
    uvec2 alk=L(q.z*10000);
    int lo=0, hi=1399700000;
    while(lo<hi) {
        int mid=lo+(hi-lo)/2;
        if(xNegative(evaluateAt(mid,total,alk).residual)) lo=mid+1;
        else hi=mid;
    }
    Point s=evaluateAt(lo,total,alk);
    if(xLt(L(10000000),xAbs(s.residual))) return;
    int neutral=int(lDiv(xAdd(lMul(L(q.x),s.neutral),uShr1(s.sum)),s.sum).x);
    int firstTwo=int(lDiv(xAdd(lMul(L(q.x),xAdd(s.neutral,s.bicarbonate)),uShr1(s.sum)),s.sum).x);
    int residual=(int(xAbs(s.residual).x)+5000000)/10000000;
    reports[2u*i]=ivec4(1,(lo+50000)/100000,neutral,firstTwo-neutral);
    reports[2u*i+1u]=ivec4(q.x-firstTwo,xNegative(s.residual)?-residual:residual,0,0);
)S");
}

// Create once per host compute device, destroy before the device. Synchronous.
// No partial copy on error. The caller must discard failed output and use C23.
class CarbonateTwin {
    gfx::Device& device;
    spatial::GpuKernelSet kernels;
    gfx::BufferHandle input{}, output{};
    std::size_t capacity = 0;
public:
    explicit CarbonateTwin(gfx::Device& d) : device(d) {}
    ~CarbonateTwin() {
        for (auto h : {input, output}) if (h.valid()) device.destroyBuffer(h);
        kernels.shutdown(device);
    }
    bool initialize(std::size_t count) {
        if (!count || count > spatial::kMaxGpuQueryEntries || input.valid() || output.valid()
            || !spatial::gpuKernelSupported(device, 2)) return false;
        if (!kernels.initialize(device, {{carbonateSource(true), carbonateSource(false), 2}},
                                "GENESIS C23 carbonate 298150")) return false;
        gfx::BufferDesc b{};
        b.type = gfx::BufferType::Storage;
        b.usage = gfx::Usage::Dynamic;
        b.size = count * sizeof(Projected);
        input = device.createBuffer(b);
        b.usage = gfx::Usage::Immutable;
        b.size = count * sizeof(Report);
        output = device.createBuffer(b);
        if (!input.valid() || !output.valid() || input == output) return false;
        capacity = count;
        return true;
    }
    bool run(std::span<const Projected> cells, std::span<Report> results) {
        if (!capacity || !device.gpuHealthy() || cells.size() > capacity || cells.size() != results.size()) return false;
        if (cells.empty()) return true;
        const auto n = static_cast<std::uint32_t>(cells.size());
        const std::uint32_t params[4]{n,0,0,0};
        std::vector<Report> staging(n);
        device.beginFrame(8,8);
        device.updateBuffer(input, cells.data(), cells.size_bytes(), 0);
        const bool ok = kernels.encode(device, 0, {input, output}, params, sizeof(params), n);
        device.endFrame();
        if (!device.waitForSubmittedGpuWork() || !ok || !device.gpuHealthy()
            || !device.readBuffer(output, staging.data(), results.size_bytes())) return false;
        std::copy(staging.begin(), staging.end(), results.begin());
        return true;
    }
};

} // namespace aiverse::genesis::core20::compute
#endif
